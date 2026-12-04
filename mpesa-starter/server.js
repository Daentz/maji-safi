require('dotenv').config();
const express = require('express'),
      axios = require('axios'),
      mongoose = require('mongoose'),
      cors = require('cors'),
      path = require('path');

const E = process.env, app = express();
app.use(cors());
app.use(express.json({ limit: '10mb' })); // Allows logos/banners in state sync
app.use(express.static(path.join(__dirname, 'public')));
app.use(express.static(__dirname));

// --- MONGODB CONNECTION & SCHEMAS ---
mongoose.connect(E.MONGO_URI)
  .then(() => console.log('✅ MongoDB connected'))
  .catch(err => console.error('❌ MongoDB connection error:', err.message));

// 1. Tracks individual STK Push transactions
const PaymentSchema = new mongoose.Schema({
  checkoutId: { type: String, unique: true, required: true },
  acc: String,
  amount: Number,
  paidAmount: Number,
  phone: String,
  status: { type: String, default: 'Pending' }, // Pending | Paid | Failed
  receipt: String,
  reason: String,
  via: String,
  credited: { type: Boolean, default: false }, // Prevents double-crediting
  lastQ: Number,
  created: { type: Date, default: Date.now }
});
const Payment = mongoose.model('Payment', PaymentSchema);

// 2. Stores the full Maji Safi system records (customers, bills, transactions, logs)
const StateSchema = new mongoose.Schema({
  key: { type: String, unique: true, default: 'majisafi_main' },
  data: { type: mongoose.Schema.Types.Mixed, default: {} },
  updatedAt: { type: Date, default: Date.now }
});
const SystemState = mongoose.model('SystemState', StateSchema);

// Helper: Credits the customer's balance inside MongoDB once paid
async function creditCustomerInDB(paymentDoc) {
  if (!paymentDoc || paymentDoc.credited) return;
  const stateDoc = await SystemState.findOne({ key: 'majisafi_main' });
  if (!stateDoc || !stateDoc.data || !Array.isArray(stateDoc.data.cust)) return;

  const cust = stateDoc.data.cust.find(c => c.acc === paymentDoc.acc);
  if (!cust) return;

  const paidAmt = Number(paymentDoc.paidAmount || paymentDoc.amount);
  const receipt = paymentDoc.receipt || paymentDoc.checkoutId;
  const bf = Number(cust.arr || 0);
  cust.arr = bf - paidAmt;

  const now = new Date().toLocaleString();
  stateDoc.data.tx = stateDoc.data.tx || [];
  stateDoc.data.tx.push({
    a: cust.acc,
    d: now,
    i: new Date().toISOString().slice(0, 7),
    t: `PAYMENT: KES ${paidAmt.toFixed(2)} via M-Pesa STK (${receipt}), balance KES ${cust.arr.toFixed(2)}`,
    ty: 'P',
    u: 0,
    v: paidAmt,
    m: 'M-Pesa',
    ref: receipt,
    by: 'M-Pesa STK'
  });

  stateDoc.data.pclaims = stateDoc.data.pclaims || [];
  stateDoc.data.pclaims.push({
    id: Date.now(),
    acc: cust.acc,
    name: cust.name,
    d: now,
    amt: paidAmt,
    m: 'M-Pesa STK',
    ref: receipt,
    st: 'Verified',
    by: 'M-Pesa Express',
    vDate: now,
    why: '',
    bf,
    af: cust.arr
  });

  stateDoc.markModified('data');
  await stateDoc.save();

  paymentDoc.credited = true;
  await paymentDoc.save();
}

// --- STATE SYNC ENDPOINTS FOR maji_safi_web.html ---
app.get('/api/state', async (req, res) => {
  try {
    const doc = await SystemState.findOne({ key: 'majisafi_main' });
    res.json({ ok: true, data: doc ? doc.data : null });
  } catch (err) {
    res.status(500).json({ ok: false, error: err.message });
  }
});

app.post('/api/state', async (req, res) => {
  try {
    await SystemState.findOneAndUpdate(
      { key: 'majisafi_main' },
      { data: req.body, updatedAt: new Date() },
      { upsert: true, new: true }
    );
    res.json({ ok: true });
  } catch (err) {
    res.status(500).json({ ok: false, error: err.message });
  }
});

// --- DARAJA AUTH & HELPERS ---
let tk = { v: null, exp: 0 };
async function token() {
  if (tk.v && Date.now() < tk.exp) return tk.v;
  const r = await axios.get(`${E.MPESA_BASE}/oauth/v1/generate?grant_type=client_credentials`,
    { auth: { username: E.MPESA_KEY, password: E.MPESA_SECRET } });
  tk = { v: r.data.access_token, exp: Date.now() + (Number(r.data.expires_in) - 60) * 1000 };
  return tk.v;
}

const fmt = p => {
  p = String(p).replace(/\D/g, '');
  if (p.startsWith('0')) p = '254' + p.slice(1);
  return /^254\d{9}$/.test(p) ? p : null;
};

function stamp() {
  const ts = new Date().toISOString().replace(/\D/g, '').slice(0, 14);
  return { ts, password: Buffer.from(E.MPESA_SHORTCODE + E.MPESA_PASSKEY + ts).toString('base64') };
}

// 1) Customer clicks "Pay now"
app.post('/api/stk', async (req, res) => {
  try {
    const { acc, amount } = req.body, phone = fmt(req.body.phone), amt = Math.round(Number(amount));
    if (!acc || !phone || !(amt >= 1)) {
      return res.status(400).json({ ok: false, error: 'Enter account, a valid phone and an amount of at least 1.' });
    }
    const { ts, password } = stamp();
    const r = await axios.post(`${E.MPESA_BASE}/mpesa/stkpush/v1/processrequest`, {
      BusinessShortCode: E.MPESA_SHORTCODE,
      Password: password,
      Timestamp: ts,
      TransactionType: 'CustomerPayBillOnline',
      Amount: amt,
      PartyA: phone,
      PartyB: E.MPESA_SHORTCODE,
      PhoneNumber: phone,
      CallBackURL: `${E.PUBLIC_URL}/api/stk/callback`,
      AccountReference: String(acc).slice(0, 12),
      TransactionDesc: 'Water bill'
    }, { headers: { Authorization: `Bearer ${await token()}` } });

    await Payment.create({
      checkoutId: r.data.CheckoutRequestID,
      acc,
      amount: amt,
      phone,
      status: 'Pending'
    });

    res.json({ ok: true, checkoutId: r.data.CheckoutRequestID, message: r.data.CustomerMessage });
  } catch (err) {
    res.status(500).json({ ok: false, error: err.response ? err.response.data : err.message });
  }
});

// 2) Safaricom reports the result here (must be public HTTPS)
app.post('/api/stk/callback', async (req, res) => {
  try {
    const cb = req.body.Body.stkCallback;
    console.log('Callback:', JSON.stringify(cb));
    const p = await Payment.findOne({ checkoutId: cb.CheckoutRequestID });

    if (p && p.status === 'Pending') {
      if (cb.ResultCode === 0) {
        const m = Object.fromEntries(cb.CallbackMetadata.Item.map(i => [i.Name, i.Value]));
        p.status = 'Paid';
        p.receipt = m.MpesaReceiptNumber;
        p.paidAmount = m.Amount;
        await p.save();
        await creditCustomerInDB(p);
      } else {
        p.status = 'Failed';
        p.reason = cb.ResultDesc;
        await p.save();
      }
    }
  } catch (e) {
    console.error('Bad callback', e.message);
  }
  res.json({ ResultCode: 0, ResultDesc: 'Accepted' });
});

// 3) The page polls this to see the result (with Safaricom Query fallback)
app.get('/api/payment/:id', async (req, res) => {
  try {
    const p = await Payment.findOne({ checkoutId: req.params.id });
    if (!p) return res.json({ status: 'Unknown' });

    if (p.status === 'Pending' && Date.now() - new Date(p.created).getTime() > 15000 && Date.now() - (p.lastQ || 0) > 5000) {
      p.lastQ = Date.now();
      try {
        const { ts, password } = stamp();
        const r = await axios.post(`${E.MPESA_BASE}/mpesa/stkpushquery/v1/query`,
          { BusinessShortCode: E.MPESA_SHORTCODE, Password: password, Timestamp: ts, CheckoutRequestID: req.params.id },
          { headers: { Authorization: `Bearer ${await token()}` } });

        if (String(r.data.ResultCode) === '0') {
          p.status = 'Paid';
          p.via = 'query';
          await p.save();
          await creditCustomerInDB(p);
        } else if (r.data.ResultCode !== undefined) {
          p.status = 'Failed';
          p.reason = r.data.ResultDesc;
          await p.save();
        }
      } catch (e) { /* still being processed: stay Pending */ }
      await p.save();
    }

    res.json(p);
  } catch (err) {
    res.status(500).json({ status: 'Error', error: err.message });
  }
});

app.listen(E.PORT || 3000, () => console.log('Server running on http://localhost:' + (E.PORT || 3000)));
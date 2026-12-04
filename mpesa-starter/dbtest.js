require('dotenv').config();
const mongoose = require('mongoose');
mongoose.connect(process.env.MONGODB_URI)
  .then(() => { console.log('✅ Connected to MongoDB'); return mongoose.disconnect(); })
  .catch(e => console.error('❌', e.message));

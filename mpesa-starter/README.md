# Maji Safi: M-Pesa STK Push sandbox starter

1. Install Node.js (LTS) from nodejs.org.
2. In this folder run:  npm install
3. Copy .env.example to .env and fill in the Consumer Key, Consumer Secret and Passkey
   from developer.safaricom.co.ke -> My Apps -> your app -> "Show credentials".
4. Open a SECOND terminal and start a tunnel so Safaricom can reach your computer:
      cloudflared tunnel --url http://localhost:3000
   (or: ngrok http 3000). Copy the https address it prints into PUBLIC_URL in .env.
5. In the first terminal run:  npm start
6. Open http://localhost:3000, enter any account text, the sandbox test phone number
   from the portal, an amount, and click Pay now.
7. Watch the terminal: you should see "Callback: ..." and the page shows status Paid
   with a receipt number. The result is saved in payments.json.

If the callback never arrives, the tunnel address in PUBLIC_URL is wrong or the tunnel stopped.
Restart the server after changing .env.

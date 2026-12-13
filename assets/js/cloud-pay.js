/* ============================================================
   cloud-pay.js - /cloud/pay/

   Paddle sends the buyer here with ?_ptxn=<transaction>. Paddle.js
   sees that parameter and opens its payment window by itself.
   When the payment is done, we go back to /cloud/. The credit is
   added by the webhook, never by this page.
   ============================================================ */
(function () {
  'use strict';
  var box = document.getElementById('payState');
  if (!box) return;
  function say(t, kind) { box.className = 'pub-banner ' + (kind || ''); box.textContent = t; }

  fetch('/api/cloud/config').then(function (r) { return r.json(); }).then(function (cfg) {
    if (!window.Paddle) { say('The payment window could not load. A blocker may stop it. Allow cdn.paddle.com and reload.', 'bad'); return; }
    if (!cfg.paddle_client_token) { say('Payments are not open yet.', 'warn'); return; }
    if (cfg.paddle_env === 'sandbox') window.Paddle.Environment.set('sandbox');
    window.Paddle.Initialize({
      token: cfg.paddle_client_token,
      eventCallback: function (ev) {
        if (!ev || !ev.name) return;
        if (ev.name === 'checkout.completed') {
          say('Payment received. Going back to Cloud...', 'ok');
          setTimeout(function () { location.href = '/cloud/?paid=1'; }, 1200);
        } else if (ev.name === 'checkout.closed') {
          say('The payment window was closed. Nothing was charged.', 'wait');
        }
      },
    });
    if (!new URLSearchParams(location.search).get('_ptxn')) say('Choose a pack on the Cloud page first.', 'wait');
    else say('The payment window is open.', 'wait');
  }).catch(function () { say('The payment settings could not be loaded. Try again in a minute.', 'bad'); });
})();

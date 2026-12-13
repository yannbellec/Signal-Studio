/* ============================================================
   cloud-link.js - /cloud/link/

   The desktop app opens this page with
     ?challenge=<S256 of a secret>&port=<local port>&state=<random>&device=<name>
   After the user confirms, the site gives a one-time code, sent
   back to the app on http://127.0.0.1:<port>/callback. The app
   then trades the code and its secret for a key. Someone who
   only sees the code cannot use it: they do not have the secret.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var $ = function (id) { return document.getElementById(id); };
  if (!$('lnAsk')) return;
  var q = new URLSearchParams(location.search);
  var challenge = q.get('challenge') || '';
  var port = parseInt(q.get('port') || '', 10);
  var state = (q.get('state') || '').replace(/[^A-Za-z0-9_-]/g, '').slice(0, 64);
  var device = (q.get('device') || 'this computer').replace(/[^\w .\-()]/g, '').slice(0, 60);

  function msg(t, kind) { $('lnMsg').hidden = false; $('lnMsg').className = 'pub-banner ' + (kind || ''); $('lnMsg').textContent = t; }

  if (!/^[A-Za-z0-9_-]{43}$/.test(challenge) || !(port >= 1024 && port <= 65535)) {
    msg('This page must be opened from the Signal Studio app: Cloud tab, Sign in.', 'bad');
    return;
  }
  $('lnDevice').textContent = device;
  $('lnSignIn').addEventListener('click', M.requireSignIn);

  M.onClerk(function () {
    var signed = !!M.user();
    $('lnGate').hidden = signed;
    $('lnAsk').hidden = !signed;
  });

  $('lnYes').addEventListener('click', async function () {
    $('lnYes').disabled = true;
    try {
      var r = await M.api('/cloud/link/start', { method: 'POST', body: { challenge: challenge } });
      $('lnAsk').hidden = true;
      msg('Linked. You can go back to Signal Studio.', 'ok');
      location.href = 'http://127.0.0.1:' + port + '/callback?code=' + encodeURIComponent(r.code) + '&state=' + encodeURIComponent(state);
    } catch (e) {
      $('lnYes').disabled = false;
      msg(e.message, 'bad');
    }
  });
})();

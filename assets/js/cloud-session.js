/* ============================================================
   cloud-session.js - /cloud/session/?id=<session>

   Waits until the machine is ready, then opens it in this tab.
   ?mock=<session> is the page a test machine (mock mode) opens:
   there is no real machine behind it.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var box = document.getElementById('ssState');
  if (!box) return;
  var q = new URLSearchParams(location.search);
  function say(t, kind) { box.className = 'pub-banner ' + (kind || ''); box.textContent = t; }

  if (q.get('mock')) { say('Test mode: this server has no machine provider connected, so no real machine runs behind this page.', 'warn'); return; }
  var id = q.get('id') || '';
  if (!/^[0-9a-f-]{36}$/.test(id)) { say('No machine was given. Start one from the Cloud page.', 'bad'); return; }

  var started = Date.now(), done = false;
  async function tick() {
    if (done) return;
    var s;
    try { s = (await M.api('/cloud/sessions/' + id)).session; }
    catch (e) { say(e.status === 401 ? 'Sign in to open your machine.' : e.message, 'bad'); if (e.status === 401) M.requireSignIn(); return; }
    var sec = Math.round((Date.now() - started) / 1000);
    if (s.state === 'starting') say('Preparing the machine (' + sec + ' s). This usually takes one to three minutes and is not billed.' +
      (s.wait_for ? ' Your files open once the previous machine has saved them.' : ''), 'wait');
    else if (s.state === 'running' && s.connect_url) { done = true; say('Ready. Opening...', 'ok'); location.replace(s.connect_url); return; }
    else if (s.state === 'running') say('The machine runs jobs only and has no screen.', 'ok');
    else if (s.state === 'stopping') say('This machine is saving your files and stopping.', 'wait');
    else { say(s.error || ('This machine is ' + s.state + '.'), s.state === 'failed' ? 'bad' : 'wait'); return; }
    setTimeout(tick, 3000);
  }
  var ticking = false;
  M.onClerk(function () { if (M.user()) { if (!ticking) { ticking = true; tick(); } } else { say('Sign in to open your machine.', 'wait'); M.requireSignIn(); } });
})();

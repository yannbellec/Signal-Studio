/* ============================================================
   beta.js - contributor registration

   Posts to the forum API as a structured thread, so the
   registrations land somewhere we already read instead of an
   inbox nobody checks. No new backend needed.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var form = document.getElementById('betaForm');
  if (!form || !M) return;

  var $ = function (id) { return document.getElementById(id); };

  function roles() {
    return Array.prototype.slice.call(document.querySelectorAll('#b-roles input:checked'))
      .map(function (b) { return b.value; });
  }

  function valid() {
    var ok = true;
    [['b-name', function (v) { return v.trim().length >= 2; }],
     ['b-email', function (v) { return /^[^@\s]+@[^@\s]+\.[^@\s]+$/.test(v.trim()); }]
    ].forEach(function (pair) {
      var el = $(pair[0]);
      var bad = !pair[1](el.value);
      el.closest('.pub-field').classList.toggle('invalid', bad);
      if (bad) ok = false;
    });
    var rolesBad = roles().length === 0;
    $('b-roles').closest('.pub-field').classList.toggle('invalid', rolesBad);
    if (rolesBad) ok = false;
    return ok;
  }

  $('betaGo').addEventListener('click', async function () {
    if (!valid()) {
      $('betaStatus').innerHTML = '<b style="color:#c0392b">Some required fields are missing.</b>';
      return;
    }
    var btn = $('betaGo');
    btn.disabled = true;
    $('betaStatus').textContent = 'Sending...';

    var body = [
      'Name: ' + $('b-name').value.trim(),
      'Email: ' + $('b-email').value.trim(),
      'Affiliation: ' + ($('b-aff').value.trim() || '-'),
      'GitHub: ' + ($('b-gh').value.trim() || '-'),
      'Interested in: ' + roles().join(', '),
      '',
      ($('b-data').value.trim() || '(no description given)'),
    ].join('\n');

    try {
      await M.api('/forum/posts', { method: 'POST', body: {
        title: 'contributor: ' + $('b-name').value.trim(),
        body: body,
        kind: 'message',
      }});
      $('betaStatus').innerHTML =
        '<b style="color:#2e7d32">Registered.</b> We read every one and will get back to you.';
      form.querySelectorAll('input, textarea').forEach(function (el) {
        if (el.type === 'checkbox') el.checked = false; else el.value = '';
      });
    } catch (e) {
      btn.disabled = false;
      $('betaStatus').innerHTML = e.status === 401
        ? 'Sign in first so we can reach you back. <a class="link" href="#" onclick="Clerk.openSignIn();return false">Sign in</a>'
        : '<b style="color:#c0392b">' + M.esc(e.message) + '</b>';
    }
  });
})();

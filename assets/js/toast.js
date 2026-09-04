/* ============================================================
   toast.js - transient notifications

       Toast.ok('Saved');
       Toast.error('That did not work', { detail: err.message });
       Toast.info('Copied', { timeout: 1500 });
       Toast.show({ title, detail, kind, action: { label, run } });

   Replaces alert(), which blocks the page and cannot be styled,
   and which we were using in several places.
   ============================================================ */
window.Toast = (function () {
  'use strict';

  var stack = null;

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }

  function host() {
    if (!stack) {
      stack = document.createElement('div');
      stack.className = 'toast-stack';
      // aria-live: annoncé sans voler le focus. Une notification qui
      // prend le focus interrompt ce que la personne était en train
      // de faire, ce qui est exactement l'inverse du but.
      stack.setAttribute('aria-live', 'polite');
      stack.setAttribute('aria-atomic', 'false');
      document.body.appendChild(stack);
    }
    return stack;
  }

  var ICONS = {
    ok: '<path d="M20 6 9 17l-5-5"/>',
    error: '<circle cx="12" cy="12" r="9"/><path d="M12 8v5M12 16h.01"/>',
    info: '<circle cx="12" cy="12" r="9"/><path d="M12 16v-5M12 8h.01"/>',
  };

  function show(opts) {
    opts = typeof opts === 'string' ? { title: opts } : (opts || {});
    var kind = opts.kind || 'info';
    // Une erreur reste plus longtemps : on la lit, on ne la subit pas.
    var timeout = opts.timeout != null ? opts.timeout
                : kind === 'error' ? 8000 : 4000;

    var el = document.createElement('div');
    el.className = 'toast ' + kind;
    el.setAttribute('role', kind === 'error' ? 'alert' : 'status');
    el.innerHTML =
      '<svg class="toast-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
        'stroke-width="2" stroke-linecap="round">' + (ICONS[kind] || ICONS.info) + '</svg>' +
      '<div class="toast-body">' +
        '<b>' + esc(opts.title || '') + '</b>' +
        (opts.detail ? '<span>' + esc(opts.detail) + '</span>' : '') +
      '</div>' +
      '<button class="toast-close" aria-label="Dismiss">&times;</button>';

    if (opts.action && opts.action.label) {
      var btn = document.createElement('button');
      btn.className = 'toast-action';
      btn.textContent = opts.action.label;
      btn.addEventListener('click', function () {
        try { opts.action.run(); } catch (e) {}
        dismiss();
      });
      el.querySelector('.toast-body').appendChild(btn);
    }

    var timer = null;
    function dismiss() {
      if (!el.parentNode) return;
      clearTimeout(timer);
      el.classList.add('out');
      setTimeout(function () { if (el.parentNode) el.remove(); }, 180);
    }

    el.querySelector('.toast-close').addEventListener('click', dismiss);

    // Le compte à rebours s'arrête au survol : sinon un message
    // disparaît pendant qu'on le lit.
    el.addEventListener('mouseenter', function () { clearTimeout(timer); });
    el.addEventListener('mouseleave', function () {
      if (timeout) timer = setTimeout(dismiss, 1800);
    });

    host().appendChild(el);

    // Au-delà de quatre, les plus anciennes partent.
    var all = host().querySelectorAll('.toast');
    if (all.length > 4) all[0].remove();

    if (timeout) timer = setTimeout(dismiss, timeout);
    return { dismiss: dismiss, element: el };
  }

  return {
    show: show,
    ok:    function (t, o) { return show(Object.assign({ title: t, kind: 'ok' }, o)); },
    error: function (t, o) { return show(Object.assign({ title: t, kind: 'error' }, o)); },
    info:  function (t, o) { return show(Object.assign({ title: t, kind: 'info' }, o)); },
  };
})();

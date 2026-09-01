/* ============================================================
   status.js — the status bar.

   It reports three real things and nothing else: the detected
   platform, whether the catalog API is answering, and the
   current release (filled in by releases.js).

   The catalog check is a HEAD request with a short timeout. If
   the catalog is down, the bar says so instead of letting a
   page render an empty grid with a raw fetch error in it,
   which is what used to happen.
   ============================================================ */
(function () {
  'use strict';

  var CATALOG_PING = '/api/catalog/health';
  var TIMEOUT_MS   = 4000;

  /* ---- platform label ---- */
  function platformLabel() {
    var p = window.SignalStudioReleases && window.SignalStudioReleases.platform;
    if (!p || !p.id) return 'platform unknown';
    if (p.id === 'macos')   return 'macOS' + (p.arch === 'arm64' ? ' · apple silicon' : '');
    if (p.id === 'windows') return 'Windows';
    if (p.id === 'linux')   return 'Linux';
    return 'platform unknown';
  }

  document.querySelectorAll('[data-platform-label]').forEach(function (el) {
    el.textContent = platformLabel();
  });

  /* ---- catalog health ---- */
  function withTimeout(promise, ms) {
    return new Promise(function (resolve, reject) {
      var t = setTimeout(function () { reject(new Error('timeout')); }, ms);
      promise.then(function (v) { clearTimeout(t); resolve(v); },
                   function (e) { clearTimeout(t); reject(e); });
    });
  }

  function setCatalog(state, text) {
    document.querySelectorAll('[data-catalog-status]').forEach(function (el) {
      var dot = el.querySelector('.sb-dot');
      if (dot) dot.className = 'sb-dot ' + state;
      var label = el.lastChild;
      if (label && label.nodeType === 3) label.textContent = ' ' + text;
      el.setAttribute('title', 'Catalog API: ' + text);
    });
    document.documentElement.setAttribute('data-catalog', state);
  }

  setCatalog('', 'catalog…');

  withTimeout(fetch(CATALOG_PING, { method: 'GET', cache: 'no-store' }), TIMEOUT_MS)
    .then(function (r) {
      if (!r.ok) throw new Error(String(r.status));
      return r.json().catch(function () { return {}; });
    })
    .then(function (j) {
      if (j && j.ok === false) { setCatalog('warn', 'catalog degraded'); return; }
      var n = (j && typeof j.items === 'number') ? j.items : null;
      setCatalog('ok', n === null ? 'catalog online' : 'catalog · ' + n + ' items');
    })
    .catch(function () {
      setCatalog('down', 'catalog offline');
    });
})();

/* ============================================================
   errors.js - client-side error reporting

   Sends uncaught errors and rejected promises so that a bug that
   only happens on someone else's browser is still visible to us.

   What is NOT sent: no IP is recorded, no account, no full user
   agent, no URL query string. An error report exists to be fixed,
   not to identify who hit it.
   ============================================================ */
(function () {
  'use strict';

  var RELEASE = '2026-09-03';
  var MAX = 8;                 // per page load
  var sent = 0;
  var seen = {};

  // Known noise that does not come from our code: browser
  // extensions, third party scripts, network cut while loading.
  var IGNORE = [
    /ResizeObserver loop/i,
    /^Script error\.?$/i,
    /extension:\/\//i,
    /chrome-extension/i,
    /moz-extension/i,
    /Load failed$/i,
    /NetworkError when attempting to fetch/i,
    /The operation was aborted/i,
  ];

  function ignored(msg) {
    for (var i = 0; i < IGNORE.length; i++) {
      if (IGNORE[i].test(msg)) return true;
    }
    return false;
  }

  function report(payload) {
    if (sent >= MAX) return;
    var key = payload.message + '|' + (payload.line || '');
    if (seen[key]) return;             // once per page is enough
    seen[key] = 1;
    sent++;

    var body = JSON.stringify({
      side: 'client',
      kind: payload.kind || 'error',
      message: String(payload.message || '').slice(0, 500),
      stack: String(payload.stack || '').slice(0, 4000),
      // Without the query string: it can carry a search
      // term, and an error report has no business containing it.
      page: location.pathname,
      line: payload.line,
      col: payload.col,
      release: RELEASE,
    });

    try {
      // sendBeacon survives the closing of the tab, which is
      // exactly the moment when a fatal error happens.
      if (navigator.sendBeacon) {
        navigator.sendBeacon('/api/errors', new Blob([body], { type: 'application/json' }));
      } else {
        fetch('/api/errors', {
          method: 'POST', headers: { 'content-type': 'application/json' },
          body: body, keepalive: true,
        }).catch(function () {});
      }
    } catch (e) { /* reporting an error must never cause one */ }
  }

  window.addEventListener('error', function (e) {
    var msg = e.message || (e.error && e.error.message) || 'unknown error';
    if (ignored(msg)) return;
    report({
      message: msg,
      stack: e.error && e.error.stack,
      line: e.lineno, col: e.colno,
    });
  });

  window.addEventListener('unhandledrejection', function (e) {
    var r = e.reason;
    var msg = (r && r.message) || String(r || 'unhandled rejection');
    if (ignored(msg)) return;
    report({ kind: 'rejection', message: msg, stack: r && r.stack });
  });

  // Resource that fails to load: image, stylesheet, script.
  // Silent otherwise, and often a broken path after a
  // deployment.
  window.addEventListener('error', function (e) {
    var t = e.target;
    if (!t || t === window || !t.tagName) return;
    var src = t.src || t.href;
    if (!src) return;
    if (src.indexOf(location.origin) !== 0) return;   // third party: not our business
    report({ kind: 'resource', message: t.tagName + ' failed to load: ' +
             src.replace(location.origin, '') });
  }, true);

  window.__ssReportError = function (err, context) {
    report({ kind: 'manual', message: (context ? context + ': ' : '') +
             ((err && err.message) || String(err)), stack: err && err.stack });
  };
})();

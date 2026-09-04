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
  var MAX = 8;                 // par chargement de page
  var sent = 0;
  var seen = {};

  // Bruit connu qui ne vient pas de notre code : extensions de
  // navigateur, scripts tiers, reseau coupe en plein chargement.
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
    if (seen[key]) return;             // une fois par page suffit
    seen[key] = 1;
    sent++;

    var body = JSON.stringify({
      side: 'client',
      kind: payload.kind || 'error',
      message: String(payload.message || '').slice(0, 500),
      stack: String(payload.stack || '').slice(0, 4000),
      // Sans la chaine de requete : elle peut porter un terme de
      // recherche, et un rapport d'erreur n'a pas a le contenir.
      page: location.pathname,
      line: payload.line,
      col: payload.col,
      release: RELEASE,
    });

    try {
      // sendBeacon survit a la fermeture de l'onglet, ce qui est
      // exactement le moment ou une erreur fatale se produit.
      if (navigator.sendBeacon) {
        navigator.sendBeacon('/api/errors', new Blob([body], { type: 'application/json' }));
      } else {
        fetch('/api/errors', {
          method: 'POST', headers: { 'content-type': 'application/json' },
          body: body, keepalive: true,
        }).catch(function () {});
      }
    } catch (e) { /* rapporter une erreur ne doit jamais en causer une */ }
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

  // Ressource qui ne charge pas : image, feuille de style, script.
  // Silencieux autrement, et c'est souvent un chemin cassé après un
  // déploiement.
  window.addEventListener('error', function (e) {
    var t = e.target;
    if (!t || t === window || !t.tagName) return;
    var src = t.src || t.href;
    if (!src) return;
    if (src.indexOf(location.origin) !== 0) return;   // tiers : pas notre affaire
    report({ kind: 'resource', message: t.tagName + ' failed to load: ' +
             src.replace(location.origin, '') });
  }, true);

  window.__ssReportError = function (err, context) {
    report({ kind: 'manual', message: (context ? context + ': ' : '') +
             ((err && err.message) || String(err)), stack: err && err.stack });
  };
})();

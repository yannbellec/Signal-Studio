/* ============================================================
   skeleton.js - loading placeholders

       Skeleton.tiles(el, 8);     grille du marketplace
       Skeleton.rows(el, 5);      listes
       Skeleton.article(el);      pages de contenu
       Skeleton.table(el, 6);     tableaux

   Un squelette a la forme du contenu attendu, donc la page ne
   saute pas quand les donnees arrivent. C'est la difference
   avec un spinner, qui ne dit rien de ce qui va apparaitre.
   ============================================================ */
window.Skeleton = (function () {
  'use strict';

  function repeat(n, html) {
    var out = '';
    for (var i = 0; i < n; i++) out += html;
    return out;
  }

  function tiles(el, n) {
    if (!el) return;
    el.innerHTML = '<div class="mk-grid">' + repeat(n || 8,
      '<div class="sk-tile">' +
        '<div class="sk sk-icon"></div>' +
        '<div class="sk sk-line w80"></div>' +
        '<div class="sk sk-line w60"></div>' +
        '<div style="margin-top:auto;width:100%"><div class="sk sk-line w40"></div></div>' +
      '</div>') + '</div>';
  }

  function rows(el, n) {
    if (!el) return;
    el.innerHTML = repeat(n || 5,
      '<div class="sk-row">' +
        '<div class="sk sk-avatar"></div>' +
        '<div><div class="sk sk-line w60"></div><div class="sk sk-line w40" style="margin:0"></div></div>' +
        '<div class="sk sk-line" style="margin:0"></div>' +
      '</div>');
  }

  function article(el) {
    if (!el) return;
    el.innerHTML =
      '<div class="sk sk-title"></div>' +
      '<div class="sk sk-line w100"></div>' +
      '<div class="sk sk-line w100"></div>' +
      '<div class="sk sk-line w80"></div>' +
      '<div class="sk sk-block" style="margin:20px 0"></div>' +
      '<div class="sk sk-line w100"></div>' +
      '<div class="sk sk-line w60"></div>';
  }

  function table(el, n) {
    if (!el) return;
    el.innerHTML = '<div style="border:1px solid var(--line);border-radius:3px;padding:12px">' +
      repeat(n || 6,
        '<div style="display:grid;grid-template-columns:2fr 1fr 1fr;gap:14px;padding:9px 0">' +
          '<div class="sk sk-line" style="margin:0"></div>' +
          '<div class="sk sk-line w60" style="margin:0"></div>' +
          '<div class="sk sk-line w40" style="margin:0"></div>' +
        '</div>') + '</div>';
  }

  /* Etat vide, avec la meme forme partout. Un etat vide doit dire
     pourquoi c'est vide et quoi faire, pas seulement "aucun
     resultat". */
  function empty(el, opts) {
    if (!el) return;
    opts = opts || {};
    el.innerHTML =
      '<div class="empty' + (opts.error ? ' error' : '') + '">' +
        (opts.icon !== false
          ? '<svg class="empty-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
            'stroke-width="1.5">' + (opts.error
              ? '<circle cx="12" cy="12" r="9"/><path d="M12 8v5M12 16h.01"/>'
              : '<path d="M3 7h18M3 12h18M3 17h10"/>') + '</svg>'
          : '') +
        '<b>' + (opts.title || 'Nothing here') + '</b>' +
        (opts.detail ? '<span>' + opts.detail + '</span>' : '') +
        (opts.action
          ? '<a class="btn ' + (opts.error ? 'btn-secondary' : 'btn-primary') + '" href="' +
            opts.action.href + '">' + opts.action.label + '</a>'
          : '') +
        (opts.retry
          ? '<button class="btn btn-secondary" onclick="location.reload()">Try again</button>'
          : '') +
      '</div>';
  }

  return { tiles: tiles, rows: rows, article: article, table: table, empty: empty };
})();

/* ============================================================
   marketplace-browse.js - la page de parcours

   Trois rangees : En vedette, Les plus installes, Ajoutes
   recemment. Plus un filtre par type et une recherche qui bascule
   la page en mode resultats. Tout vient de /api/catalog, donc
   rien n'est invente : une rangee vide se dit vide.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var rows = document.getElementById('mkRows');
  if (!rows) return;

  var kind = '';
  var query = '';

  function tile(it) {
    var rating = it.rating_count ? M.stars(it.rating) + ' <span style="color:var(--ink-4)">(' + it.rating_count + ')</span>' : '';
    return '<a class="mk-tile" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' +
      M.icon(it, 'mk-tile-icon') +
      '<div class="mk-tile-name">' + M.esc(it.name) + '</div>' +
      '<div class="mk-tile-pub">' + M.esc(it.display_name || it.author_name || '') + '</div>' +
      '<div class="mk-tile-meta">' +
        '<span>' + (rating || '&nbsp;') + '</span>' +
        '<span class="mk-dl">' +
          '<svg viewBox="0 0 24 24" width="11" height="11" fill="none" stroke="currentColor" stroke-width="2.2"><path d="M12 3v12m0 0-4-4m4 4 4-4M4 20h16"/></svg>' +
          M.n(it.downloads) +
        '</span>' +
      '</div>' +
      '<div style="width:100%;text-align:right"><span class="mk-free">GRATUIT</span></div>' +
    '</a>';
  }

  function row(title, items, more) {
    if (!items.length) return '';
    return '<section class="mk-row">' +
      '<div class="mk-row-head"><h2>' + M.esc(title) + '</h2>' +
      (more ? '<a href="' + more + '">View plus &rarr;</a>' : '') + '</div>' +
      '<div class="mk-grid">' + items.map(tile).join('') + '</div>' +
    '</section>';
  }

  async function load() {
    rows.innerHTML = '<div class="mk-loading">Loading du catalogue…</div>';
    try {
      var q = kind ? '?kind=' + encodeURIComponent(kind) : '?';
      var popular = await M.api('/catalog' + q + '&sort=downloads&limit=12');
      var recent  = await M.api('/catalog' + q + '&sort=recent&limit=12');

      var pop = popular.items || [];
      var rec = recent.items || [];

      if (!pop.length) {
        rows.innerHTML =
          '<div class="cat-empty">' +
            '<b>Le catalogue est encore vide.</b>' +
            '<span>Rien n\'a encore ete publie' + (kind ? ' dans cette categorie' : '') +
            '. Tu peux etre le premier.</span>' +
            '<a class="btn btn-primary" href="/publish/">Publish</a>' +
          '</div>';
        return;
      }

      // « En vedette » = les mieux notes parmi ceux qui ont des reviews,
      // sinon les plus installes. Aucune selection editoriale cachee.
      var featured = pop.filter(function (x) { return x.rating_count > 0; })
                        .sort(function (a, b) { return b.rating - a.rating; })
                        .slice(0, 6);
      if (!featured.length) featured = pop.slice(0, 6);

      rows.innerHTML =
        row('En vedette', featured) +
        row('Les plus installes', pop.slice(0, 12), '/extensions/?sort=downloads') +
        row('Ajoutes recemment', rec.slice(0, 12), '/extensions/?sort=recent');
    } catch (e) {
      rows.innerHTML =
        '<div class="cat-empty cat-err">' +
          '<b>The catalogue is not answering.</b>' +
          '<span>Ta connexion ou la notre. Rien n\'a ete perdu.</span>' +
          '<button class="btn btn-secondary" onclick="location.reload()">Try again</button>' +
        '</div>';
    }
  }

  async function search() {
    if (!query) return load();
    rows.innerHTML = '<div class="mk-loading">Recherche…</div>';
    try {
      var r = await M.api('/catalog?q=' + encodeURIComponent(query) +
                          (kind ? '&kind=' + encodeURIComponent(kind) : '') + '&limit=60');
      var items = r.items || [];
      rows.innerHTML = items.length
        ? row(items.length + ' resultat' + (items.length > 1 ? 's' : '') + ' pour « ' + query + ' »', items)
        : '<div class="cat-empty"><b>Aucun resultat pour « ' + M.esc(query) + ' ».</b>' +
          '<span>Essaie un mot plus court, ou parcours les categories.</span></div>';
    } catch (e) {
      rows.innerHTML = '<div class="cat-empty cat-err"><b>La recherche a echoue.</b></div>';
    }
  }

  document.querySelectorAll('#mkCats .mk-cat').forEach(function (b) {
    b.addEventListener('click', function () {
      document.querySelectorAll('#mkCats .mk-cat').forEach(function (x) { x.classList.remove('active'); });
      b.classList.add('active');
      kind = b.getAttribute('data-kind');
      query ? search() : load();
    });
  });

  var input = document.getElementById('mkQ');
  var timer = null;
  input.addEventListener('input', function () {
    clearTimeout(timer);
    query = input.value.trim();
    timer = setTimeout(search, 260);
  });
  document.getElementById('mkSearch').addEventListener('submit', function (e) {
    e.preventDefault(); query = input.value.trim(); search();
  });

  var pre = new URLSearchParams(location.search).get('q');
  if (pre) { input.value = pre; query = pre; search(); } else { load(); }
})();

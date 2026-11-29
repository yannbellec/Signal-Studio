/* Official instruments: link each Download button to its catalog entry (kind "instrument")
   and count the download. The static link in the page works on its own; this only adds the
   count and follows a newer file if one is published. */
(function () {
  'use strict';
  var cards = document.querySelectorAll('.oi-card[data-slug]');
  if (!cards.length || !window.fetch) return;
  fetch('/api/catalog?kind=instrument&limit=50', { headers: { accept: 'application/json' } })
    .then(function (r) { if (!r.ok) throw 0; return r.json(); })
    .then(function (j) {
      var bySlug = {};
      (j.items || []).forEach(function (it) {
        var cur = bySlug[it.slug];
        if (!cur || String(it.updated_at || '') > String(cur.updated_at || '')) bySlug[it.slug] = it;
      });
      cards.forEach(function (card) {
        var it = bySlug[card.getAttribute('data-slug')];
        var a = card.querySelector('.oi-dl');
        if (!it || !a) return;
        if (it.url) a.href = it.url;
        a.addEventListener('click', function () {
          try { fetch('/api/catalog/' + encodeURIComponent(it.id) + '/download', { method: 'POST', keepalive: true }); } catch (e) {}
        });
      });
    })
    .catch(function () { /* the static links stay */ });
})();

/* ============================================================
   publications.js - the publication list, fed from the forum.

   Authors announce a paper by opening a thread titled
   "publication: ...". Reading them from the same table means the
   list maintains itself and nobody has to remember to edit a page.
   ============================================================ */
(function () {
  'use strict';
  var box = document.getElementById('pubList');
  if (!box) return;

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function year(s) {
    var d = new Date(String(s || '').replace(' ', 'T'));
    return isNaN(d) ? '' : d.getFullYear();
  }
  function linkify(t) {
    return esc(t).replace(/(https?:\/\/[^\s<]+)/g,
      '<a class="link" href="$1" rel="noopener">$1</a>');
  }

  fetch('/api/db/posts?title=like.publication:%25&order=created_at.desc&limit=100')
    .then(function (r) { if (!r.ok) throw new Error(String(r.status)); return r.json(); })
    .then(function (rows) {
      var items = Array.isArray(rows) ? rows : [];
      if (!items.length) {
        box.innerHTML =
          '<div class="cat-empty"><b>No publications listed yet.</b>' +
          '<span>Signal Studio is new. If you have used it in work you published, ' +
          'yours would be the first.</span>' +
          '<a class="btn btn-primary" href="/community/">Tell us about it</a></div>';
        return;
      }
      box.innerHTML = items.map(function (p) {
        var title = String(p.title || '').replace(/^publication:\s*/i, '');
        return '<div class="ds-card">' +
          '<div class="ds-head"><div>' +
            '<h3 style="font-size:16px">' + esc(title) + '</h3>' +
            '<div class="ds-meta">' + esc(p.author_name || '') + ' / ' + year(p.created_at) + '</div>' +
          '</div></div>' +
          (p.body ? '<p class="small" style="margin-top:8px">' + linkify(p.body) + '</p>' : '') +
        '</div>';
      }).join('');
    })
    .catch(function () {
      box.innerHTML = '<div class="cat-empty cat-err"><b>The list is not answering.</b>' +
        '<span>Your connection or ours.</span></div>';
    });
})();

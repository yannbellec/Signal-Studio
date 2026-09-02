/* ============================================================
   org.js - an organisation's public page.
   /org/?slug=<org>
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var root = document.getElementById('orgRoot');
  if (!root || !M) return;

  var slug = new URLSearchParams(location.search).get('slug');
  if (!slug) {
    root.innerHTML = '<div class="mk-error"><b>No organisation requested.</b>' +
      '<a class="link" href="/extensions/">Back to the marketplace</a></div>';
    return;
  }

  function tile(it) {
    return '<a class="mk-tile" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' +
      M.icon(it, 'mk-tile-icon') +
      '<div class="mk-tile-name">' + M.esc(it.name) + '</div>' +
      '<div style="margin:4px 0 0"><span class="mk-kind' +
        (it.kind === 'extension' ? ' is-extension' : '') + '">' + M.esc(it.kind) + '</span></div>' +
      '<div class="mk-tile-meta"><span>' + (it.rating_count ? M.stars(it.rating) : '&nbsp;') +
      '</span><span class="mk-dl">' + M.n(it.downloads) + '</span></div></a>';
  }

  M.api('/orgs/' + encodeURIComponent(slug))
    .then(function (r) {
      var o = r.org || {};
      var members = r.members || [];
      var items = r.items || [];
      document.title = o.name + ' - Signal Studio';

      root.innerHTML =
        '<nav class="doc-crumbs"><a href="/extensions/">Marketplace</a> / Organisation</nav>' +
        '<header class="pub-hero">' +
          '<div class="pub-avatar">' + (o.avatar
            ? '<img src="' + M.esc(o.avatar) + '" alt="" />'
            : M.esc((o.name || '?').slice(0, 1).toUpperCase())) + '</div>' +
          '<div>' +
            '<h1 style="font-size:30px;font-weight:400;letter-spacing:-0.028em;margin:0 0 6px">' +
              M.esc(o.name) + (o.verified ? ' <span class="pub-verified">verified</span>' : '') + '</h1>' +
            '<div class="mk-pub">' +
              '<span>' + items.length + ' published</span>' +
              '<span>|</span><span>' + members.length +
                (members.length === 1 ? ' member' : ' members') + '</span>' +
              (o.ror ? '<span>|</span><a href="' + M.esc(o.ror) + '" rel="noopener">ROR</a>' : '') +
            '</div>' +
          '</div>' +
        '</header>' +

        (o.bio ? '<p style="max-width:72ch;color:var(--ink-2);line-height:1.68;margin-bottom:20px">' +
          M.esc(o.bio) + '</p>' : '') +
        (o.website ? '<p style="margin-bottom:26px"><a class="link" href="' + M.esc(o.website) +
          '" rel="noopener">' + M.esc(o.website) + '</a></p>' : '') +

        '<h2 style="font-size:19px;font-weight:400;margin:0 0 12px">Members</h2>' +
        '<div style="display:flex;gap:8px;flex-wrap:wrap;margin-bottom:30px">' +
          members.map(function (m) {
            return '<span class="mk-dep" style="gap:8px">' + M.esc(m.name || m.user_id) +
              ' <span class="org-role ' + M.esc(m.role) + '">' + M.esc(m.role) + '</span></span>';
          }).join('') +
        '</div>' +

        '<h2 style="font-size:19px;font-weight:400;margin:0 0 14px">Published</h2>' +
        (items.length ? '<div class="mk-grid">' + items.map(tile).join('') + '</div>'
                      : '<div class="cat-empty"><b>Nothing published yet.</b></div>');
    })
    .catch(function () {
      root.innerHTML = '<div class="mk-error"><b>That organisation could not be found.</b>' +
        '<a class="link" href="/extensions/">Back to the marketplace</a></div>';
    });
})();

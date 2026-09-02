/* ============================================================
   publisher.js - a publisher's page

   /publisher/?slug=<publisher>

   Everything one author has released, with the verified badge
   when the account has been confirmed by a moderator.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var root = document.getElementById('pubRoot');
  if (!root || !M) return;

  var slug = new URLSearchParams(location.search).get('slug');
  if (!slug) {
    root.innerHTML = '<div class="mk-error"><b>No publisher requested.</b>' +
      '<a class="link" href="/extensions/">Back to the marketplace</a></div>';
    return;
  }

  function tile(it) {
    return '<a class="mk-tile" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' +
      M.icon(it, 'mk-tile-icon') +
      '<div class="mk-tile-name">' + M.esc(it.name) +
        (it.deprecated ? ' <span class="mk-deprecated">deprecated</span>' : '') + '</div>' +
      '<div style="margin:4px 0 0"><span class="mk-kind' +
        (it.kind === 'extension' ? ' is-extension' : '') + '">' + M.esc(it.kind) + '</span></div>' +
      '<div class="mk-tile-meta">' +
        '<span>' + (it.rating_count ? M.stars(it.rating) : '&nbsp;') + '</span>' +
        '<span class="mk-dl">' + M.n(it.downloads) + '</span></div>' +
    '</a>';
  }

  M.api('/publishers/' + encodeURIComponent(slug))
    .then(function (r) {
      var p = r.publisher || {};
      var st = r.stats || {};
      var items = r.items || [];
      var name = p.display_name || slug;
      document.title = name + ' - Signal Studio';

      root.innerHTML =
        '<nav class="doc-crumbs"><a href="/extensions/">Marketplace</a> / Publisher</nav>' +
        '<header class="pub-hero">' +
          '<div class="pub-avatar">' + (p.avatar
            ? '<img src="' + M.esc(p.avatar) + '" alt="" />'
            : M.esc(name.slice(0, 1).toUpperCase())) + '</div>' +
          '<div>' +
            '<h1 style="font-size:30px;font-weight:400;letter-spacing:-0.028em;margin:0 0 6px">' +
              M.esc(name) +
              (p.verified ? ' <span class="pub-verified">verified</span>' : '') + '</h1>' +
            (p.affiliation ? '<div style="color:var(--ink-3);font-size:14px;margin-bottom:6px">' +
              M.esc(p.affiliation) + '</div>' : '') +
            '<div class="mk-pub">' +
              '<span>' + (st.items || 0) + ' published</span>' +
              '<span>|</span><span>' + M.n(st.downloads || 0) + ' installs</span>' +
              (st.rating ? '<span>|</span><span>' + M.stars(st.rating) + ' ' + st.rating + '</span>' : '') +
            '</div>' +
          '</div>' +
        '</header>' +

        (p.bio ? '<p style="max-width:72ch;color:var(--ink-2);line-height:1.68;margin-bottom:20px">' +
          M.esc(p.bio) + '</p>' : '') +

        '<div style="display:flex;gap:14px;flex-wrap:wrap;margin-bottom:34px;font-size:13.5px">' +
          (p.website ? '<a class="link" href="' + M.esc(p.website) + '" rel="noopener">Website</a>' : '') +
          (p.github ? '<a class="link" href="https://github.com/' + M.esc(p.github) + '" rel="noopener">GitHub</a>' : '') +
          (p.orcid ? '<a class="link" href="https://orcid.org/' + M.esc(p.orcid) + '" rel="noopener">ORCID ' + M.esc(p.orcid) + '</a>' : '') +
        '</div>' +

        (p.verified
          ? '<div class="beta-notice" style="margin-bottom:28px"><h4>Verified publisher</h4>' +
            '<p>A moderator has confirmed this account belongs to the person or ' +
            'organisation it claims to be' + (p.verified_note ? ': ' + M.esc(p.verified_note) : '') +
            '. Verification says nothing about the quality or the safety of what they publish.</p></div>'
          : '') +

        (items.length
          ? '<div class="mk-grid">' + items.map(tile).join('') + '</div>'
          : '<div class="cat-empty"><b>Nothing published yet.</b></div>');
    })
    .catch(function () {
      root.innerHTML = '<div class="mk-error"><b>That publisher could not be found.</b>' +
        '<a class="link" href="/extensions/">Back to the marketplace</a></div>';
    });
})();

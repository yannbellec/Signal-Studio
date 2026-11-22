/* Papers: published EEG papers whose pipeline was rebuilt with Signal Studio cards.
   Same card as the Workflows catalog (title, authors, description, reference,
   version, downloads), plus one icon per place where the paper lives: DOI,
   full text, PubMed, Google Scholar, Semantic Scholar, original code, dataset.
   Reads /api/catalog?kind=paper; the paper block comes from catalog.metadata. */
(function () {
  'use strict';

  var root = document.getElementById('papers-root');
  if (!root) return;
  var grid = root.querySelector('.pp-grid');
  var countEl = root.querySelector('.pp-count');
  var search = root.querySelector('.pp-search');
  var all = [];

  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function svg(d) {
    return '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="' + d + '" fill="currentColor"/></svg>';
  }

  var IC = {
    down: svg('M7.3 1h1.4v8.6l3-3 1 1L8 12.3 3.3 7.6l1-1 3 3zM2 13.6h12V15H2z'),
    doi: svg('M8 1.5a6.5 6.5 0 1 1 0 13 6.5 6.5 0 0 1 0-13zm0 1.3a5.2 5.2 0 1 0 0 10.4A5.2 5.2 0 0 0 8 2.8zM5 5.5h2.2a2.5 2.5 0 0 1 0 5H5zm1.3 1.2v2.6h.9a1.3 1.3 0 0 0 0-2.6z'),
    text: svg('M3 1.5h6.5L13 5v9.5H3zm1.3 1.3v10.4h7.4V5.6H8.9V2.8zM5.5 7.5h5v1.2h-5zm0 2.4h5v1.2h-5z'),
    pubmed: svg('M2 2h12v12H2zm1.3 1.3v9.4h9.4V3.3zM5 5h2.6a1.9 1.9 0 0 1 0 3.8H6.3V11H5zm1.3 1.2v1.4h1.3a.7.7 0 0 0 0-1.4z'),
    scholar: svg('M8 1.5 15 6l-7 4.5L1 6zm0 1.5L3.4 6 8 9l4.6-3zM4 8.6l1.3.8v2.3c.7.6 1.6 1 2.7 1s2-.4 2.7-1V9.4l1.3-.8v3.7C10.9 13.4 9.5 14 8 14s-2.9-.6-4-1.7z'),
    semantic: svg('M1.5 4h3l3.5 7 3.5-7h3l-5.3 9.5h-2.4zM13.6 2.5h1.4v1.4h-1.4z'),
    code: svg('M8 1.27a6.73 6.73 0 0 0-2.13 13.12c.34.06.46-.15.46-.32v-1.13c-1.87.41-2.27-.9-2.27-.9-.3-.78-.75-.98-.75-.98-.61-.42.05-.41.05-.41.68.05 1.04.7 1.04.7.6 1.03 1.58.73 1.97.56.06-.44.24-.73.43-.9-1.5-.17-3.07-.75-3.07-3.33 0-.73.26-1.33.69-1.8-.07-.17-.3-.86.07-1.79 0 0 .57-.18 1.86.69a6.4 6.4 0 0 1 3.4 0c1.3-.87 1.86-.69 1.86-.69.37.93.14 1.62.07 1.79.43.47.69 1.07.69 1.8 0 2.59-1.58 3.16-3.08 3.32.24.21.47.62.47 1.26v1.86c0 .18.12.39.47.32A6.73 6.73 0 0 0 8 1.27'),
    data: svg('M8 1.5c3 0 5.5 1 5.5 2.4v8.2c0 1.4-2.5 2.4-5.5 2.4s-5.5-1-5.5-2.4V3.9C2.5 2.5 5 1.5 8 1.5zm0 1.3c-2.6 0-4.2.8-4.2 1.1S5.4 5 8 5s4.2-.8 4.2-1.1S10.6 2.8 8 2.8zM3.8 6v2c0 .3 1.6 1.1 4.2 1.1s4.2-.8 4.2-1.1V6C11.2 6.5 9.7 6.8 8 6.8S4.8 6.5 3.8 6zm0 3.9v2.2c0 .3 1.6 1.1 4.2 1.1s4.2-.8 4.2-1.1V9.9c-1 .5-2.5.8-4.2.8s-3.2-.3-4.2-.8z'),
    cite: svg('M3 4h4v4H5.2c0 1.2.6 2 1.8 2.3l-.4 1.3C4.3 11.1 3 9.6 3 7.2zm6 0h4v4h-1.8c0 1.2.6 2 1.8 2.3l-.4 1.3c-2.3-.5-3.6-2-3.6-4.4z')
  };

  function surname(full) {
    var parts = String(full || '').trim().split(/\s+/);
    return parts.length ? parts[parts.length - 1] : '';
  }
  function citeShort(p) {
    var a = p.authors || [];
    var who = a.length === 0 ? '' : a.length === 1 ? surname(a[0])
      : a.length === 2 ? surname(a[0]) + ' & ' + surname(a[1]) : surname(a[0]) + ' et al.';
    return [who, p.year].filter(Boolean).join(' ');
  }
  function reference(p) {
    // Full reference, APA-like: Authors (Year). Title. Journal. doi
    var a = (p.authors || []).join(', ');
    return [a ? a + ' (' + (p.year || 'n.d.') + ').' : '', p.title ? p.title + '.' : '',
            p.journal ? p.journal + '.' : '', p.doi ? 'https://doi.org/' + p.doi : '']
      .filter(Boolean).join(' ');
  }
  function glyph(title) {
    var n = String(title || '?'), h = 0;
    for (var i = 0; i < n.length; i++) h = (h * 31 + n.charCodeAt(i)) % 997;
    var ab = n.replace(/[^A-Za-z0-9 ]/g, ' ').split(/\s+/).filter(Boolean)
      .map(function (w) { return w.charAt(0); }).join('').slice(0, 2).toUpperCase();
    return '<span class="glyph g' + (h % 5) + '" aria-hidden="true">' + esc(ab || 'P') + '</span>';
  }

  /* Every place the paper can be reached, one icon each. */
  function links(p, d) {
    var q = encodeURIComponent(p.doi || p.title || '');
    var out = [];
    if (p.doi) out.push(['doi', 'https://doi.org/' + p.doi, 'Publisher page (DOI ' + p.doi + ')']);
    if (p.url && (!p.doi || p.url.indexOf(p.doi) < 0)) out.push(['text', p.url, 'Full text']);
    if (q) out.push(['pubmed', 'https://pubmed.ncbi.nlm.nih.gov/?term=' + q, 'PubMed']);
    if (q) out.push(['scholar', 'https://scholar.google.com/scholar?q=' + encodeURIComponent(p.title || p.doi), 'Google Scholar']);
    if (p.title) out.push(['semantic', 'https://www.semanticscholar.org/search?q=' + encodeURIComponent(p.title), 'Semantic Scholar']);
    if (p.code_url) out.push(['code', p.code_url, 'Original code']);
    if (d && d.url) out.push(['data', d.url, 'Dataset' + (d.name ? ': ' + d.name : '')]);
    return out.map(function (l) {
      return '<a class="pp-link" href="' + esc(l[1]) + '" rel="noopener" target="_blank" title="' + esc(l[2]) +
        '" aria-label="' + esc(l[2]) + '">' + IC[l[0]] + '</a>';
    }).join('') +
      '<button type="button" class="pp-link pp-cite" title="Copy the reference" aria-label="Copy the reference">' + IC.cite + '</button>';
  }

  function render(it) {
    var m = it.metadata || {}, p = m.paper || {}, d = m.dataset || {};
    var title = p.short_title || p.title || it.name;
    return '<article class="ext cat-card pp-card" data-id="' + esc(it.id) + '">' +
      glyph(title) +
      '<div class="ext-body">' +
        '<h3 class="ext-name">' + esc(title) + '</h3>' +
        '<div class="ext-pub">' + esc(citeShort(p)) + (p.journal ? ' &middot; <i>' + esc(p.journal) + '</i>' : '') + '</div>' +
        '<div class="pp-authors">' + esc((p.authors || []).join(', ')) + '</div>' +
        ((m.summary || it.description) ? '<p class="ext-desc">' + esc(m.summary || it.description) + '</p>' : '') +
        '<p class="pp-ref" title="Reference">' + esc(reference(p)) + '</p>' +
        '<div class="pp-links">' + links(p, d) + '</div>' +
        '<div class="ext-meta">' +
          '<span title="downloads">' + IC.down + (it.downloads || 0) + '</span>' +
          '<span class="mono">v' + esc(it.version) + '</span>' +
          (p.topic ? '<span class="tag tag-cat">' + esc(p.topic) + '</span>' : '') +
        '</div>' +
        '<div class="ext-actions">' +
          '<button class="btn btn-primary btn-sm pp-dl" data-id="' + esc(it.id) + '">' + IC.down + '<span>Download .sspaper</span></button>' +
        '</div>' +
      '</div>' +
    '</article>';
  }

  function matches(it, q) {
    if (!q) return true;
    var m = it.metadata || {}, p = m.paper || {};
    return [it.name, it.summary, p.title, p.journal, p.doi, p.topic, (p.authors || []).join(' '), String(p.year || '')]
      .join(' ').toLowerCase().indexOf(q) >= 0;
  }

  function byId(id) { return all.find(function (x) { return x.id === id; }); }

  function draw() {
    var q = (search && search.value || '').trim().toLowerCase();
    var list = all.filter(function (it) { return matches(it, q); });
    countEl.textContent = list.length + (list.length === 1 ? ' PAPER' : ' PAPERS');
    if (!list.length) {
      grid.innerHTML = '<div class="cat-empty">' + (all.length ? 'No paper matches this search.' : 'No paper published yet.') + '</div>';
      return;
    }
    grid.innerHTML = list.map(render).join('');
    grid.querySelectorAll('.pp-dl').forEach(function (b) {
      b.addEventListener('click', function () {
        var it = byId(b.getAttribute('data-id'));
        if (!it) return;
        fetch('/api/catalog/' + encodeURIComponent(it.id) + '/download', { method: 'POST' }).catch(function () {});
        var a = document.createElement('a');
        a.href = it.url;
        a.download = (it.file_name || it.storage_path || it.slug + '.sspaper').split('/').pop();
        a.rel = 'noopener';
        document.body.appendChild(a); a.click(); a.remove();
      });
    });
    grid.querySelectorAll('.pp-cite').forEach(function (b) {
      b.addEventListener('click', function () {
        var card = b.closest('.pp-card');
        var it = card && byId(card.getAttribute('data-id'));
        if (!it) return;
        var text = reference((it.metadata || {}).paper || {});
        if (navigator.clipboard) navigator.clipboard.writeText(text).catch(function () {});
        b.classList.add('done');
        setTimeout(function () { b.classList.remove('done'); }, 1200);
      });
    });
  }

  grid.innerHTML = '<div class="cat-skel"></div><div class="cat-skel"></div>';
  fetch('/api/catalog?kind=paper&sort=recent&limit=200', { headers: { accept: 'application/json' } })
    .then(function (r) { return r.json(); })
    .then(function (j) {
      // One card per paper: the catalog lists every version, newest first.
      var seen = {};
      all = ((j && j.items) || []).filter(function (it) {
        if (seen[it.slug]) return false;
        seen[it.slug] = true;
        return true;
      });
      draw();
    })
    .catch(function () {
      countEl.textContent = '';
      grid.innerHTML = '<div class="cat-empty cat-err">The catalog could not be reached. Try again in a minute.</div>';
    });
  if (search) search.addEventListener('input', draw);
})();

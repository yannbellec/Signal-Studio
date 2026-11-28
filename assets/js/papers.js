/* Papers: published EEG papers whose pipeline was rebuilt with Signal Studio cards.
   Same card as the Workflows catalog (title, authors, description, reference,
   version, downloads), plus one icon per place where the paper lives: DOI,
   full text, PubMed, Google Scholar, Semantic Scholar, original code, dataset.
   The list card stays short; a click opens a window with the whole paper:
   authors, summary, citation boxes (APA, BibTeX, DOI), the pipeline step by
   step and the dataset. Reads /api/catalog?kind=paper (catalog.metadata). */
(function () {
  'use strict';
  // Several lists can use this file: the Papers page shows complete reproductions
  // (paper.reproduction == "full"); the Workflows page shows the pipelines taken from papers.
  var roots = document.querySelectorAll('#papers-root, .papers-root');
  for (var r = 0; r < roots.length; r++) initPapers(roots[r]);

  function initPapers(root) {
  var repro = (root.getAttribute('data-repro') || 'full').toLowerCase();
  var noun = root.getAttribute('data-noun') || 'paper';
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

  function firstSentence(t, n) {
    var m = String(t || '').match(/^[\s\S]*?[.!?](\s|$)/);
    var s = (m ? m[0] : String(t || '')).trim();
    return s.length > n ? s.slice(0, n - 1).replace(/\s+\S*$/, '') + '\u2026' : s;
  }
  function journalShort(j) {
    // "IEEE Transactions on Biomedical Engineering 59(4):920-928" -> the journal name only
    return String(j || '').replace(/\s+\d.*$/, '');
  }
  function statusCount(steps) {
    var c = { exact: 0, close: 0, missing: 0 };
    (steps || []).forEach(function (x) { if (c[x.status] != null) c[x.status]++; });
    return c;
  }

  /* The list keeps a short card; everything else is in the window a click opens. */
  function render(it) {
    var m = it.metadata || {}, p = m.paper || {}, d = m.dataset || {};
    var title = p.short_title || p.title || it.name;
    return '<article class="ext cat-card ppr-card" data-id="' + esc(it.id) + '" tabindex="0" aria-label="' + esc(title) + ': open the details">' +
      glyph(title) +
      '<div class="ext-body">' +
        '<h3 class="ext-name">' + esc(title) + '</h3>' +
        '<div class="ext-pub pp-one">' + esc(citeShort(p)) + (p.journal ? ' &middot; <i>' + esc(journalShort(p.journal)) + '</i>' : '') + '</div>' +
        ((m.summary || it.description) ? '<p class="ext-desc pp-brief">' + esc(firstSentence(m.summary || it.description, 110)) + '</p>' : '') +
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

  function bibtex(p) {
    var key = (surname((p.authors || [])[0]) || 'paper').toLowerCase().replace(/[^a-z]/g, '') + (p.year || '');
    var j = String(p.journal || ''), jm = j.match(/^(.*?)\s+(\d+)(?:\((\d+)\))?:(\S+)$/);
    var rows = [
      ['title', '{' + (p.title || '') + '}'],
      ['author', (p.authors || []).join(' and ')],
      ['journal', jm ? jm[1] : j],
      ['volume', jm ? jm[2] : ''],
      ['number', jm ? (jm[3] || '') : ''],
      ['pages', jm ? jm[4].replace('-', '--') : ''],
      ['year', p.year || ''],
      ['doi', p.doi || '']
    ].filter(function (r) { return r[1]; });
    return '@article{' + key + ',\n' + rows.map(function (r) { return '  ' + r[0] + ' = {' + r[1] + '}'; }).join(',\n') + '\n}';
  }

  var STATUS = { exact: 'Exact', close: 'Close', missing: 'Missing' };

  function copyBox(label, text) {
    return '<div class="ppr-snip"><div class="ppr-snip-h"><span>' + esc(label) + '</span>' +
      '<button type="button" class="ppr-copy" data-copy="' + esc(text) + '">Copy</button></div>' +
      '<pre>' + esc(text) + '</pre></div>';
  }

  function section(title, body) {
    return '<section class="ppr-sec"><h4>' + esc(title) + '</h4>' + body + '</section>';
  }

  function openDetails(it) {
    var m = it.metadata || {}, p = m.paper || {}, d = m.dataset || {}, steps = m.steps || [];
    var c = statusCount(steps);
    var doiLink = p.doi ? 'https://doi.org/' + p.doi : '';
    var body =
      '<div class="pp-links ppr-links">' + links(p, d) + '</div>' +
      section('What this pipeline does', '<p>' + esc(m.summary || it.description || '') + '</p>') +
      section('Abstract', '<p>On the publisher page' +
        (doiLink ? ': <a class="link" href="' + esc(doiLink) + '" target="_blank" rel="noopener">DOI</a> &middot; ' +
          '<a class="link" href="https://pubmed.ncbi.nlm.nih.gov/?term=' + encodeURIComponent(p.doi) + '" target="_blank" rel="noopener">PubMed</a>' : '') +
        '</p>') +
      section('Cite this paper',
        copyBox('Reference', reference(p)) + copyBox('BibTeX', bibtex(p)) + (p.doi ? copyBox('DOI', p.doi) : '')) +
      (steps.length ? section('Pipeline, step by step',
        '<p class="ppr-count">' + c.exact + ' exact &middot; ' + c.close + ' close &middot; ' + c.missing + ' missing</p>' +
        '<ol class="ppr-steps">' + steps.map(function (x) {
          return '<li><div class="ppr-step-h"><span class="ppr-n">' + esc(x.n) + '</span>' +
            '<span class="ppr-step-t">' + esc(x.paper) + '</span>' +
            '<span class="ppr-tag ppr-tag-' + esc(x.status) + '">' + esc(STATUS[x.status] || x.status) + '</span></div>' +
            '<div class="ppr-step-sub">' + (x.card ? esc(x.card.replace(/^signalstudio\./, '').replace(/_/g, ' ')) : 'no card yet') +
              (x.settings ? ' &middot; ' + esc(x.settings) : '') + (x.source ? ' &middot; ' + esc(x.source) : '') + '</div>' +
            (x.note ? '<div class="ppr-step-note">' + esc(x.note) + '</div>' : '') +
          '</li>';
        }).join('') + '</ol>') : '') +
      ((d.name || d.notes) ? section('Dataset', '<p>' +
        (d.url ? '<a class="link" href="' + esc(d.url) + '" target="_blank" rel="noopener">' + esc(d.name || d.url) + '</a>' : esc(d.name)) +
        '</p>' + (d.notes ? '<p class="ppr-muted">' + esc(d.notes) + '</p>' : '')) : '') +
      section('Details', '<dl class="ppr-dl">' +
        '<dt>Version</dt><dd>' + esc(it.version) + '</dd>' +
        '<dt>Downloads</dt><dd>' + esc(it.downloads || 0) + '</dd>' +
        (it.created_at ? '<dt>Published</dt><dd>' + esc(String(it.created_at).slice(0, 10)) + '</dd>' : '') +
        '<dt>File</dt><dd><code>' + esc(fileName(it)) + '</code></dd>' +
        '<dt>Use it</dt><dd>Drop the .sspaper on Signal Studio, or Library &rsaquo; Workflows &rsaquo; Papers.</dd>' +
      '</dl>');

    var el = document.createElement('div');
    el.className = 'cat-modal open';
    el.setAttribute('role', 'dialog'); el.setAttribute('aria-modal', 'true');
    el.setAttribute('aria-label', p.title || it.name);
    el.innerHTML =
      '<div class="cat-modal-box ppr-modal">' +
        '<button class="cat-modal-x" aria-label="Close">&times;</button>' +
        '<p class="cat-modal-label">Paper' + (p.topic ? ' &middot; ' + esc(p.topic) : '') + '</p>' +
        '<h3 class="cat-modal-title">' + esc(p.title || it.name) + '</h3>' +
        '<p class="cat-modal-sub">' + esc((p.authors || []).join(', ')) +
          '<br>' + esc([p.journal, p.year].filter(Boolean).join(', ')) + '</p>' +
        '<div class="cm-body">' + body + '</div>' +
        '<div class="cat-modal-foot"><div class="cat-modal-btns">' +
          '<button class="btn btn-secondary m-close">Close</button>' +
          '<button class="btn btn-primary m-dl">Download .sspaper</button>' +
        '</div></div>' +
      '</div>';
    document.body.appendChild(el);
    var back = document.activeElement;
    function close() { document.removeEventListener('keydown', onKey); el.remove(); if (back && back.focus) back.focus(); }
    function onKey(e) { if (e.key === 'Escape') close(); }
    document.addEventListener('keydown', onKey);
    el.querySelector('.cat-modal-x').addEventListener('click', close);
    el.querySelector('.m-close').addEventListener('click', close);
    el.addEventListener('click', function (e) { if (e.target === el) close(); });
    el.querySelectorAll('.ppr-copy').forEach(function (b) {
      b.addEventListener('click', function () {
        if (navigator.clipboard) navigator.clipboard.writeText(b.getAttribute('data-copy')).catch(function () {});
        b.textContent = 'Copied'; setTimeout(function () { b.textContent = 'Copy'; }, 1200);
      });
    });
    bindCite(el, it);
    el.querySelector('.m-dl').addEventListener('click', function () { download(it); });
    el.querySelector('.cat-modal-x').focus();
  }

  function fileName(it) { return (it.file_name || it.storage_path || it.slug + '.sspaper').split('/').pop(); }

  function download(it) {
    fetch('/api/catalog/' + encodeURIComponent(it.id) + '/download', { method: 'POST' }).catch(function () {});
    var a = document.createElement('a');
    a.href = it.url;
    a.download = fileName(it);
    a.rel = 'noopener';
    document.body.appendChild(a); a.click(); a.remove();
  }

  function bindCite(scope, fixed) {
    scope.querySelectorAll('.pp-cite').forEach(function (b) {
      b.addEventListener('click', function (e) {
        e.stopPropagation();
        var card = b.closest('.ppr-card');
        var it = fixed || (card && byId(card.getAttribute('data-id')));
        if (!it) return;
        var text = reference((it.metadata || {}).paper || {});
        if (navigator.clipboard) navigator.clipboard.writeText(text).catch(function () {});
        b.classList.add('done');
        setTimeout(function () { b.classList.remove('done'); }, 1200);
      });
    });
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
    countEl.textContent = list.length + ' ' + (noun + (list.length === 1 ? '' : 's')).toUpperCase();
    if (!list.length) {
      grid.innerHTML = '<div class="cat-empty">' + (all.length ? 'No ' + noun + ' matches this search.' : (repro === 'full'
        ? 'The first complete reproductions are being prepared. Meanwhile, the pipelines taken from papers are in <a href="/workflows/#from-papers">Workflows</a>.'
        : 'No ' + noun + ' published yet.')) + '</div>';
      return;
    }
    grid.innerHTML = list.map(render).join('');
    grid.querySelectorAll('.pp-dl').forEach(function (b) {
      b.addEventListener('click', function (e) {
        e.stopPropagation();
        var it = byId(b.getAttribute('data-id'));
        if (it) download(it);
      });
    });
    bindCite(grid, null);
    grid.querySelectorAll('.ppr-card').forEach(function (card) {
      function open(e) {
        // Links, the cite icon and the download button keep their own action.
        if (e.target.closest('a, button')) return;
        var it = byId(card.getAttribute('data-id'));
        if (it) openDetails(it);
      }
      card.addEventListener('click', open);
      card.addEventListener('keydown', function (e) {
        if ((e.key === 'Enter' || e.key === ' ') && e.target === card) { e.preventDefault(); openDetails(byId(card.getAttribute('data-id'))); }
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
        var p = ((it.metadata || {}).paper) || {};
        var full = String(p.reproduction || '').toLowerCase() === 'full';
        return repro === 'full' ? full : !full;
      });
      draw();
    })
    .catch(function () {
      countEl.textContent = '';
      grid.innerHTML = '<div class="cat-empty cat-err">The catalog could not be reached. Try again in a minute.</div>';
    });
  if (search) search.addEventListener('input', draw);
  }
})();

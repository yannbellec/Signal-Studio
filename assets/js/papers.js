/* Papers: published EEG papers whose pipeline was rebuilt with Signal Studio cards.
   Reads /api/catalog?kind=paper. The citation and the step list come from
   catalog.metadata (filled from the .sspaper file when it is published). */
(function () {
  'use strict';

  var root = document.getElementById('papers-root');
  if (!root) return;
  var grid = root.querySelector('.pp-grid');
  var countEl = root.querySelector('.pp-count');
  var search = root.querySelector('.pp-search');

  var STATUS_LABEL = { exact: 'Same as the paper', close: 'Close, see note', missing: 'Not reproduced' };
  var all = [];

  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }

  function surname(full) {
    var parts = String(full || '').trim().split(/\s+/);
    return parts.length ? parts[parts.length - 1] : '';
  }

  function citation(p) {
    var a = p.authors || [];
    var who = a.length === 0 ? '' : a.length === 1 ? surname(a[0])
      : a.length === 2 ? surname(a[0]) + ' & ' + surname(a[1]) : surname(a[0]) + ' et al.';
    return [who, p.year ? '(' + p.year + ')' : ''].filter(Boolean).join(' ');
  }

  function fileUrl(it) {
    if (!it.url) return '';
    return /^https?:\/\//i.test(it.url) ? it.url : it.url;
  }

  function counts(steps) {
    var c = { exact: 0, close: 0, missing: 0 };
    (steps || []).forEach(function (s) { if (c[s.status] != null) c[s.status]++; });
    return c;
  }

  function stepsTable(steps) {
    if (!steps || !steps.length) return '';
    return '<table class="pp-steps"><thead><tr><th>#</th><th>In the paper</th><th>In Signal Studio</th><th>Match</th></tr></thead><tbody>' +
      steps.map(function (s) {
        return '<tr class="pp-st-' + esc(s.status) + '">' +
          '<td>' + esc(s.n) + '</td>' +
          '<td>' + esc(s.paper) + (s.source ? '<div class="pp-src">' + esc(s.source) + '</div>' : '') + '</td>' +
          '<td>' + (s.card ? '<code>' + esc(String(s.card).replace(/^signalstudio\./, '')) + '</code> ' : '') +
            esc(s.settings || '') + (s.note ? '<div class="pp-note">' + esc(s.note) + '</div>' : '') + '</td>' +
          '<td><span class="pp-badge pp-b-' + esc(s.status) + '">' + esc(STATUS_LABEL[s.status] || s.status) + '</span></td>' +
          '</tr>';
      }).join('') + '</tbody></table>';
  }

  function render(it) {
    var m = it.metadata || {};
    var p = m.paper || {};
    var d = m.dataset || {};
    var c = counts(m.steps);
    var doiUrl = p.url || (p.doi ? 'https://doi.org/' + p.doi : '');
    return '<article class="pp-card" data-id="' + esc(it.id) + '">' +
      '<div class="pp-head">' +
        (p.topic ? '<span class="pp-topic">' + esc(p.topic) + '</span>' : '') +
        '<h3 class="pp-title">' + esc(p.title || it.name) + '</h3>' +
        '<div class="pp-cite">' + esc(citation(p)) + (p.journal ? ' · <i>' + esc(p.journal) + '</i>' : '') + '</div>' +
        '<div class="pp-authors">' + esc((p.authors || []).join(', ')) + '</div>' +
      '</div>' +
      '<p class="pp-summary">' + esc(m.summary || it.summary || it.description || '') + '</p>' +
      '<div class="pp-score">' +
        '<span class="pp-badge pp-b-exact">' + c.exact + ' same</span>' +
        '<span class="pp-badge pp-b-close">' + c.close + ' close</span>' +
        '<span class="pp-badge pp-b-missing">' + c.missing + ' not reproduced</span>' +
      '</div>' +
      '<div class="pp-links">' +
        (doiUrl ? '<a class="link" href="' + esc(doiUrl) + '" rel="noopener">Read the paper' + (p.doi ? ' (doi:' + esc(p.doi) + ')' : '') + '</a>' : '') +
        (p.code_url ? '<a class="link" href="' + esc(p.code_url) + '" rel="noopener">Original code</a>' : '') +
        (d.url ? '<a class="link" href="' + esc(d.url) + '" rel="noopener">Dataset' + (d.name ? ': ' + esc(d.name) : '') + '</a>' : '') +
      '</div>' +
      '<details class="pp-details"><summary>Step by step, paper vs Signal Studio</summary>' +
        stepsTable(m.steps) +
        (d.notes ? '<p class="pp-dnotes">' + esc(d.notes) + '</p>' : '') +
      '</details>' +
      '<div class="pp-foot">' +
        '<span class="pp-meta">v ' + esc(it.version) + ' · ' + esc(it.downloads || 0) + ' downloads</span>' +
        '<button class="btn btn-primary pp-dl" data-id="' + esc(it.id) + '">Download .sspaper</button>' +
      '</div>' +
      '<p class="pp-howto">In Signal Studio: open your EEG file, then <b>Workflows &gt; Papers</b> and click this paper. Or drop the file on the app.</p>' +
    '</article>';
  }

  function matches(it, q) {
    if (!q) return true;
    var m = it.metadata || {}, p = m.paper || {};
    var hay = [it.name, it.summary, p.title, p.journal, p.doi, p.topic, (p.authors || []).join(' '), String(p.year || '')]
      .join(' ').toLowerCase();
    return hay.indexOf(q) >= 0;
  }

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
        var it = all.find(function (x) { return x.id === b.getAttribute('data-id'); });
        if (!it) return;
        fetch('/api/catalog/' + encodeURIComponent(it.id) + '/download', { method: 'POST' }).catch(function () {});
        var a = document.createElement('a');
        a.href = fileUrl(it);
        a.download = (it.file_name || it.storage_path || it.slug + '.sspaper').split('/').pop();
        a.rel = 'noopener';
        document.body.appendChild(a); a.click(); a.remove();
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

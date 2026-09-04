/* ============================================================
   marketplace-browse.js - faceted browse

   Facets, four sorts, editorial collections. The facet counts
   come from the API alongside the results, so the sidebar never
   needs a second round trip and can never disagree with the list.
   ============================================================ */
(function () {
  'use strict';
  var M = window.MK;
  var rows = document.getElementById('mkRows');
  if (!rows || !M) return;

  var state = { kind: '', q: '', sort: 'downloads', category: '', tag: '', author: '', compat: '' };
  var facets = {};

  /* ---------- URL <-> state, so a filtered view is shareable ---------- */
  function readUrl() {
    var p = new URLSearchParams(location.search);
    Object.keys(state).forEach(function (k) { if (p.get(k)) state[k] = p.get(k); });
  }
  function writeUrl() {
    var p = new URLSearchParams();
    Object.keys(state).forEach(function (k) {
      if (state[k] && !(k === 'sort' && state[k] === 'downloads')) p.set(k, state[k]);
    });
    var qs = p.toString();
    history.replaceState(null, '', qs ? '?' + qs : location.pathname);
  }

  function tile(it) {
    var rating = it.rating_count
      ? M.stars(it.rating) + ' <span style="color:var(--ink-4)">(' + it.rating_count + ')</span>' : '';
    return '<a class="mk-tile" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' +
      M.icon(it, 'mk-tile-icon') +
      '<div class="mk-tile-name">' + M.esc(it.name) +
        (it.deprecated ? ' <span class="mk-deprecated">deprecated</span>' : '') + '</div>' +
      '<div class="mk-tile-pub">' + M.esc(it.display_name || it.author_name || '') + '</div>' +
      '<div style="margin:4px 0 0"><span class="mk-kind' +
        (it.kind === 'extension' ? ' is-extension' : '') + '">' + M.esc(it.kind) + '</span></div>' +
      '<div class="mk-tile-meta">' +
        '<span>' + (rating || '&nbsp;') + '</span>' +
        '<span class="mk-dl">' +
          '<svg viewBox="0 0 24 24" width="11" height="11" fill="none" stroke="currentColor" stroke-width="2.2"><path d="M12 3v12m0 0-4-4m4 4 4-4M4 20h16"/></svg>' +
          M.n(it.downloads) + '</span>' +
      '</div>' +
      '<div style="width:100%;text-align:right"><span class="mk-free">FREE</span></div>' +
    '</a>';
  }

  /* ---------- the facet sidebar ---------- */
  function facetBlock(key, title, limit) {
    var map = facets[key] || {};
    var keys = Object.keys(map).sort(function (a, b) { return map[b] - map[a] || a.localeCompare(b); });
    if (!keys.length) return '';
    var shown = keys.slice(0, limit || 8);
    var rowsHtml = shown.map(function (v) {
      var on = state[key] === v;
      return '<label><input type="radio" name="f-' + key + '"' + (on ? ' checked' : '') +
        ' data-facet="' + key + '" value="' + M.esc(v) + '" /> ' +
        '<span>' + M.esc(v) + '</span><span class="n">' + map[v] + '</span></label>';
    }).join('');
    var more = keys.length > shown.length
      ? '<button class="mk-facet-more" data-more="' + key + '">' + (keys.length - shown.length) + ' more</button>' : '';
    return '<div class="mk-facet"><h5>' + title + '</h5>' + rowsHtml + more + '</div>';
  }

  function sidebar() {
    return '<aside class="mk-facets" id="mkFacets">' +
      facetBlock('kind', 'Type', 6) +
      facetBlock('category', 'Category') +
      facetBlock('tag', 'Tags', 10) +
      facetBlock('author', 'Author') +
      '<div class="mk-facet"><h5>Compatibility</h5>' +
        '<label><input type="checkbox" id="fCompat"' + (state.compat ? ' checked' : '') +
        ' /> <span>Works with 0.9.0</span></label>' +
        '<div style="font-size:12px;color:var(--ink-4);margin-top:6px;line-height:1.5">' +
        'Hides entries that require a newer version than the current release.</div>' +
      '</div>' +
      '<div class="mk-facet"><h5>Follow</h5>' +
        '<a class="link" style="display:block;padding:3px 0" href="/api/feed.xml">RSS feed</a>' +
        '<a class="link" style="display:block;padding:3px 0" href="/api/feed.atom">Atom feed</a>' +
      '</div>' +
    '</aside>';
  }

  function activeChips() {
    var out = [];
    ['kind', 'category', 'tag', 'author'].forEach(function (k) {
      if (state[k]) out.push('<button class="mk-chip-active" data-clear="' + k + '">' +
        M.esc(state[k]) + ' &times;</button>');
    });
    if (state.q) out.push('<button class="mk-chip-active" data-clear="q">"' + M.esc(state.q) + '" &times;</button>');
    if (state.compat) out.push('<button class="mk-chip-active" data-clear="compat">compatible &times;</button>');
    return out.length ? '<div class="mk-chips">' + out.join('') + '</div>' : '';
  }

  function toolbar(n) {
    return '<div class="mk-toolbar">' +
      '<span class="mk-count">' + n + (n === 1 ? ' entry' : ' entries') + '</span>' +
      activeChips() +
      '<div class="mk-sort"><label class="mk-count" for="mkSort">Sort</label>' +
        '<select id="mkSort">' +
          ['downloads:Most installed', 'recent:Recently updated',
           'rating:Highest rated', 'name:Alphabetical'].map(function (o) {
            var v = o.split(':')[0];
            return '<option value="' + v + '"' + (state.sort === v ? ' selected' : '') + '>' +
                   o.split(':')[1] + '</option>';
          }).join('') +
        '</select></div>' +
    '</div>';
  }

  function query() {
    var p = new URLSearchParams();
    ['kind', 'q', 'sort', 'category', 'tag', 'author', 'compat'].forEach(function (k) {
      if (state[k]) p.set(k, state[k]);
    });
    p.set('limit', '120');
    return '/catalog?' + p.toString();
  }

  var filtering = false;

  async function load() {
    if (window.Skeleton) Skeleton.tiles(rows, 10);
    else rows.innerHTML = '<div class="mk-loading">Loading…</div>';
    writeUrl();
    try {
      var r = await M.api(query());
      var items = r.items || [];
      facets = r.facets || {};

      // Sans filtre ni recherche, on montre la vue editoriale.
      filtering = !!(state.q || state.category || state.tag || state.author || state.compat);

      if (!items.length) {
        rows.innerHTML = '<div class="mk-layout">' + sidebar() +
          '<div>' + toolbar(0) +
          '<div class="cat-empty"><b>Nothing matches.</b>' +
          '<span>' + (filtering ? 'Try removing a filter, or search a shorter term.'
                                : 'Nothing has been published yet. You could be the first.') + '</span>' +
          '<a class="btn btn-primary" href="/publish/">Publish</a></div></div></div>';
        bind();
        return;
      }

      var body = toolbar(items.length);

      if (!filtering && !state.kind) {
        body += await collections();
        var top = items.slice().sort(function (a, b) { return (b.downloads || 0) - (a.downloads || 0); }).slice(0, 12);
        var fresh = items.slice().sort(function (a, b) {
          return String(b.updated_at || '').localeCompare(String(a.updated_at || '')); }).slice(0, 12);
        body += row('Most installed', top) + row('Recently added', fresh);
      } else {
        body += '<div class="mk-grid">' + items.map(tile).join('') + '</div>';
      }

      rows.innerHTML = '<div class="mk-layout">' + sidebar() + '<div>' + body + '</div></div>';
      bind();
    } catch (e) {
      rows.innerHTML = '<div class="cat-empty cat-err"><b>The catalogue is not answering.</b>' +
        '<span>Your connection or ours. Nothing has been lost.</span>' +
        '<button class="btn btn-secondary" onclick="location.reload()">Try again</button></div>';
    }
  }

  function row(title, items) {
    if (!items.length) return '';
    return '<section class="mk-row"><div class="mk-row-head"><h2>' + M.esc(title) + '</h2></div>' +
      '<div class="mk-grid">' + items.map(tile).join('') + '</div></section>';
  }

  /* ---------- editorial collections ---------- */
  async function collections() {
    try {
      var r = await M.api('/collections');
      return (r.collections || []).filter(function (c) { return c.items && c.items.length; })
        .map(function (c) {
          return '<div class="mk-collection">' +
            '<h3>' + M.esc(c.title) + '</h3>' +
            (c.subtitle ? '<p>' + M.esc(c.subtitle) + '</p>' : '') +
            '<div class="mk-grid">' + c.items.map(tile).join('') + '</div>' +
          '</div>';
        }).join('');
    } catch (e) { return ''; }
  }

  /* ---------- events ---------- */
  function bind() {
    document.querySelectorAll('[data-facet]').forEach(function (el) {
      el.addEventListener('change', function () {
        state[el.getAttribute('data-facet')] = el.value;
        load();
      });
    });
    document.querySelectorAll('[data-clear]').forEach(function (el) {
      el.addEventListener('click', function () {
        var k = el.getAttribute('data-clear');
        state[k] = '';
        if (k === 'q') { var i = document.getElementById('mkQ'); if (i) i.value = ''; }
        load();
      });
    });
    document.querySelectorAll('[data-more]').forEach(function (el) {
      el.addEventListener('click', function () {
        var k = el.getAttribute('data-more');
        var box = el.parentElement;
        var map = facets[k] || {};
        box.innerHTML = '<h5>' + k + '</h5>' +
          Object.keys(map).sort(function (a, b) { return map[b] - map[a]; }).map(function (v) {
            return '<label><input type="radio" name="f-' + k + '" data-facet="' + k +
              '" value="' + M.esc(v) + '"' + (state[k] === v ? ' checked' : '') + ' /> <span>' +
              M.esc(v) + '</span><span class="n">' + map[v] + '</span></label>';
          }).join('');
        bind();
      });
    });
    var sortEl = document.getElementById('mkSort');
    if (sortEl) sortEl.addEventListener('change', function () { state.sort = sortEl.value; load(); });
    var compatEl = document.getElementById('fCompat');
    if (compatEl) compatEl.addEventListener('change', function () {
      state.compat = compatEl.checked ? '0.9.0' : ''; load();
    });
  }

  document.querySelectorAll('#mkCats .mk-cat').forEach(function (b) {
    b.addEventListener('click', function () {
      document.querySelectorAll('#mkCats .mk-cat').forEach(function (x) { x.classList.remove('active'); });
      b.classList.add('active');
      state.kind = b.getAttribute('data-kind');
      load();
    });
  });

  var input = document.getElementById('mkQ');
  var timer = null;
  if (input) {
    input.addEventListener('input', function () {
      clearTimeout(timer);
      timer = setTimeout(function () { state.q = input.value.trim(); load(); }, 280);
    });
    var form = document.getElementById('mkSearch');
    if (form) form.addEventListener('submit', function (e) {
      e.preventDefault(); state.q = input.value.trim(); load();
    });
  }

  readUrl();
  if (state.q && input) input.value = state.q;
  if (state.kind) {
    document.querySelectorAll('#mkCats .mk-cat').forEach(function (x) {
      x.classList.toggle('active', x.getAttribute('data-kind') === state.kind);
    });
  }
  load();
})();

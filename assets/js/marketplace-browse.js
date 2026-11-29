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

  var DL = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M7.3 1h1.4v8.6l3-3 1 1L8 12.3 3.3 7.6l1-1 3 3zM2 13.6h12V15H2z" fill="currentColor"/></svg>';
  var STAR = '<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M8 1.2l2 4.3 4.7.5-3.5 3.2 1 4.6L8 11.5l-4.2 2.3 1-4.6L1.3 6l4.7-.5z" fill="currentColor"/></svg>';

  /* Picture of an entry, always its own: its icon, else the figure of its paper, else the view
     of its own instrument window. Nothing is shared between entries: without one, its initials. */
  function iconSrc(it){
    if(it.icon_url) return it.icon_url;
    var k=String(it.kind||'').toLowerCase(), s=it.slug?encodeURIComponent(it.slug):'';
    if(s&&k==='paper') return '/assets/img/papers/'+s+'.png';
    if(s&&k==='instrument') return '/assets/img/instruments/icon-'+s+'.png';
    return '';
  }
  window.ssIconFail = window.ssIconFail || function (img) {
    var s = document.createElement('span'); s.textContent = img.getAttribute('data-ab') || ''; img.replaceWith(s);
  };
  function glyph(it) {
    var name = it.name || '?', h = 0;
    for (var i = 0; i < name.length; i++) h = (h * 31 + name.charCodeAt(i)) % 997;
    var ab = name.split(/\s+/).map(function (w) { return w.charAt(0); }).join('').slice(0, 2).toUpperCase();
    var src = iconSrc(it);
    if (src) {
      return '<span class="cp-glyph" style="background:transparent" aria-hidden="true"><img src="' + M.esc(src) +
        '" alt="" loading="lazy" data-ab="' + M.esc(ab) + '" onerror="ssIconFail(this)" /></span>';
    }
    return '<span class="cp-glyph cp-g' + (h % 5) + '" aria-hidden="true">' + M.esc(ab) + '</span>';
  }

  function tile(it) {
    var rating = it.rating_count
      ? '<span title="' + it.rating_count + ' ratings">' + STAR + Number(it.rating || 0).toFixed(1) + '</span>' : '';
    return '<a class="cp-ext" href="/extensions/item/?id=' + encodeURIComponent(it.id) + '">' +
      glyph(it) +
      '<div class="cp-ext-body">' +
        '<div class="cp-ext-name">' + M.esc(it.name) +
          (it.deprecated ? ' <span class="cp-tag wait">deprecated</span>' : '') + '</div>' +
        '<div class="cp-ext-pub">' + M.esc(it.display_name || it.author_name || '') + '</div>' +
        (it.summary || it.description ? '<p class="cp-ext-desc">' + M.esc(it.summary || it.description) + '</p>' : '') +
        '<div class="cp-ext-meta"><span>' + DL + M.n(it.downloads) + '</span>' + rating +
          '<span class="cp-tag">' + M.esc(it.kind) + '</span>' +
          (it.version ? '<span>v' + M.esc(it.version) + '</span>' : '') + '</div>' +
      '</div>' +
    '</a>';
  }

  /* ---------- the facet sidebar ---------- */
  function facetBlock(key, title, limit) {
    var map = facets[key] || {};
    var keys = Object.keys(map).sort(function (a, b) { return map[b] - map[a] || a.localeCompare(b); });
    if (!keys.length) return '';
    var shown = keys.slice(0, limit || 8);
    var html = shown.map(function (v) {
      return '<button type="button" class="cp-cat' + (state[key] === v ? ' on' : '') + '" data-facet="' + key +
        '" value="' + M.esc(v) + '"><span>' + M.esc(v) + '</span><span class="n">' + map[v] + '</span></button>';
    }).join('');
    var more = keys.length > shown.length
      ? '<button type="button" class="cp-cat cp-more" data-more="' + key + '">' + (keys.length - shown.length) + ' more</button>' : '';
    return '<p class="cp-side-label">' + title + '</p>' + html + more;
  }

  function sidebar() {
    return facetBlock('category', 'Category') +
      facetBlock('tag', 'Tags', 8) +
      facetBlock('author', 'Publisher') +
      '<p class="cp-side-label">Compatibility</p>' +
      '<label class="cp-chk"><input type="checkbox" id="fCompat"' + (state.compat ? ' checked' : '') +
        ' /> Works with 0.9.0</label>' +
      '<p class="cp-side-label">Follow</p>' +
      '<a class="cp-cat" href="/api/feed.xml">RSS feed</a>' +
      '<a class="cp-cat" href="/api/feed.atom">Atom feed</a>';
  }

  function activeChips() {
    var out = [];
    ['category', 'tag', 'author'].forEach(function (k) {
      if (state[k]) out.push('<button type="button" class="cp-chip" data-clear="' + k + '">' +
        M.esc(state[k]) + ' &times;</button>');
    });
    if (state.q) out.push('<button type="button" class="cp-chip" data-clear="q">"' + M.esc(state.q) + '" &times;</button>');
    if (state.compat) out.push('<button type="button" class="cp-chip" data-clear="compat">compatible &times;</button>');
    return '<span class="chips">' + out.join('') + '</span>';
  }

  function toolbar(n) {
    return '<div class="cp-bar">' +
      '<span>' + n + (n === 1 ? ' entry' : ' entries') + '</span>' +
      activeChips() +
      '<label class="cp-sel" for="mkSort">Sort' +
        '<select id="mkSort">' +
          ['downloads:Most installed', 'recent:Recently updated',
           'rating:Highest rated', 'name:Alphabetical'].map(function (o) {
            var v = o.split(':')[0];
            return '<option value="' + v + '"' + (state.sort === v ? ' selected' : '') + '>' +
                   o.split(':')[1] + '</option>';
          }).join('') +
        '</select></label>' +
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

  var side = document.getElementById('mkFacets');

  async function load() {
    rows.innerHTML = '<div class="cp-grid">' + '<div class="cp-skel"></div>'.repeat(6) + '</div>';
    writeUrl();
    try {
      var r = await M.api(query());
      var items = r.items || [];
      facets = r.facets || {};
      if (side) side.innerHTML = sidebar();

      // Sans filtre ni recherche, on montre la vue editoriale.
      filtering = !!(state.q || state.category || state.tag || state.author || state.compat);

      if (!items.length) {
        rows.innerHTML = toolbar(0) +
          '<div class="cp-empty"><b>Nothing matches.</b>' +
          '<span>' + (filtering ? 'Try removing a filter, or search a shorter term.'
                                : 'Nothing of this type has been published yet. You could be the first.') + '</span>' +
          '<a class="btn btn-primary" href="/publish/"><span>Publish</span></a></div>';
        bind();
        return;
      }

      var body = toolbar(items.length);

      if (!filtering && !state.kind && items.length > 12) {
        body += await collections();
        var top = items.slice().sort(function (a, b) { return (b.downloads || 0) - (a.downloads || 0); }).slice(0, 12);
        var fresh = items.slice().sort(function (a, b) {
          return String(b.updated_at || '').localeCompare(String(a.updated_at || '')); }).slice(0, 12);
        body += row('Most installed', top) + row('Recently added', fresh);
      } else {
        body += '<div class="cp-grid">' + items.map(tile).join('') + '</div>';
      }

      rows.innerHTML = body;
      bind();
    } catch (e) {
      rows.innerHTML = '<div class="cp-empty err"><b>The catalogue is not answering.</b>' +
        '<span>Your connection or ours. Nothing has been lost.</span>' +
        '<button type="button" class="btn btn-secondary" onclick="location.reload()"><span>Try again</span></button></div>';
    }
  }

  function row(title, items) {
    if (!items.length) return '';
    return '<section class="cp-row"><h2>' + M.esc(title) + '</h2>' +
      '<div class="cp-grid">' + items.map(tile).join('') + '</div></section>';
  }

  /* ---------- editorial collections ---------- */
  async function collections() {
    try {
      var r = await M.api('/collections');
      return (r.collections || []).filter(function (c) { return c.items && c.items.length; })
        .map(function (c) {
          return '<section class="cp-row"><h2>' + M.esc(c.title) + '</h2>' +
            (c.subtitle ? '<p>' + M.esc(c.subtitle) + '</p>' : '') +
            '<div class="cp-grid">' + c.items.map(tile).join('') + '</div></section>';
        }).join('');
    } catch (e) { return ''; }
  }

  /* ---------- events ---------- */
  function bind() {
    document.querySelectorAll('[data-facet]').forEach(function (el) {
      el.addEventListener('click', function () {
        var k = el.getAttribute('data-facet');
        state[k] = state[k] === el.value ? '' : el.value;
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
        var map = facets[k] || {};
        var html = Object.keys(map).sort(function (a, b) { return map[b] - map[a]; }).map(function (v) {
          return '<button type="button" class="cp-cat' + (state[k] === v ? ' on' : '') + '" data-facet="' + k +
            '" value="' + M.esc(v) + '"><span>' + M.esc(v) + '</span><span class="n">' + map[v] + '</span></button>';
        }).join('');
        el.insertAdjacentHTML('beforebegin', html);
        // retire les boutons deja montres en double avant celui-ci
        var seen = {};
        Array.prototype.slice.call(side.querySelectorAll('[data-facet="' + k + '"]')).forEach(function (b) {
          if (seen[b.value]) b.remove(); else seen[b.value] = 1;
        });
        el.remove();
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

  document.querySelectorAll('#mkCats .cp-cat').forEach(function (b) {
    b.addEventListener('click', function () {
      document.querySelectorAll('#mkCats .cp-cat').forEach(function (x) { x.classList.remove('on'); });
      b.classList.add('on');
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
    document.querySelectorAll('#mkCats .cp-cat').forEach(function (x) {
      x.classList.toggle('on', x.getAttribute('data-kind') === state.kind);
    });
  }
  load();
})();

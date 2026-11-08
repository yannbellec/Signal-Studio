/* ============================================================
   palette.js - the command palette, and global search

   Cmd+K, or Ctrl+K. One field over three sources:
     - documentation, from the static index the docs already load
     - the marketplace and the forum, from /api/search
     - navigation and actions, matched locally

   Documentation is searched client-side because its index is a
   static file that never changes between deployments. Sending
   that query to a worker would be slower and would cost a
   database read for something already on the machine.
   ============================================================ */
(function () {
  'use strict';

  var open = false, backdrop = null, input = null, results = null;
  var sel = 0, flat = [], docIndex = null, timer = null, reqId = 0;

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }
  function mark(text, q) {
    if (!q) return esc(text);
    var out = esc(text);
    q.split(/\s+/).filter(Boolean).forEach(function (w) {
      out = out.replace(new RegExp('(' + w.replace(/[.*+?^${}()|[\]\\]/g, '\\$&') + ')', 'ig'),
                        '<mark>$1</mark>');
    });
    return out;
  }

  /* ---------- navigation and actions, always available ---------- */
  var NAV = [
    { t: 'Download',            u: '/download/',            k: 'install get windows macos beta' },
    { t: 'Documentation',       u: '/docs/',                k: 'docs guide manual help' },
    { t: 'Marketplace',         u: '/extensions/',          k: 'cards workflows extensions browse' },
    { t: 'Publish something',   u: '/publish/',             k: 'submit upload share new' },
    { t: 'My account',          u: '/account/',             k: 'profile settings me' },
    { t: 'My publications',     u: '/account/#overview',    k: 'mine published' },
    { t: 'API tokens',          u: '/account/#tokens',      k: 'token key ci script' },
    { t: 'Forum',               u: '/community/',           k: 'discuss ask question help' },
    { t: 'Card reference',      u: '/docs/card-reference/', k: 'cards parameters ports api' },
    { t: 'Error codes',         u: '/docs/errors/',         k: 'error code ss-e problem' },
    { t: 'Keyboard shortcuts',  u: '/docs/shortcuts/',      k: 'keys hotkeys bindings' },
    { t: 'Validation dashboard',u: '/validation/',          k: 'validated reference correlation science' },
    { t: 'Benchmarks',          u: '/benchmarks/',          k: 'speed performance timing' },
    { t: 'Supported formats',   u: '/formats/',             k: 'edf bids brainvision nihon blackrock natus' },
    { t: 'Example datasets',    u: '/datasets/',            k: 'sample data try test' },
    { t: 'Changelog',           u: '/changelog/',           k: 'versions releases what changed' },
    { t: 'Version archive',     u: '/download/archive/',    k: 'old versions previous history' },
    { t: 'Roadmap',             u: '/roadmap/',             k: 'planned future proposal' },
    { t: 'How to cite',         u: '/cite/',                k: 'bibtex ris citation paper doi' },
    { t: 'Status',              u: '/status/',              k: 'uptime incidents down broken' },
    { t: 'Security',            u: '/security/',            k: 'vulnerability disclosure report' },
    { t: 'Privacy',             u: '/privacy/',             k: 'data gdpr collect' },
    { t: 'Data location',       u: '/data-location/',       k: 'where hosted hospital compliance' },
    { t: 'Accessibility',       u: '/accessibility/',       k: 'wcag a11y screen reader' },
    { t: 'Code of conduct',     u: '/conduct/',             k: 'rules behaviour moderation' },
    { t: 'Join the beta',       u: '/beta/',                k: 'contributor register help' },
    { t: 'Write an extension',  u: '/extensions/authoring/',k: 'develop panel manifest sdk' },
  ];

  function build() {
    backdrop = document.createElement('div');
    backdrop.className = 'pal-backdrop';
    backdrop.setAttribute('role', 'dialog');
    backdrop.setAttribute('aria-modal', 'true');
    backdrop.setAttribute('aria-label', 'Search and commands');
    backdrop.innerHTML =
      '<div class="pal">' +
        '<div class="pal-input-row">' +
          '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">' +
            '<circle cx="11" cy="11" r="7"/><path d="m21 21-4.3-4.3"/></svg>' +
          '<input class="pal-input" type="text" autocomplete="off" spellcheck="false" ' +
            'placeholder="Search documentation, cards, discussions…" aria-label="Search" />' +
          '<span class="pal-esc">esc</span>' +
        '</div>' +
        '<div class="pal-results" role="listbox"></div>' +
        '<div class="pal-foot">' +
          '<span><kbd>&uarr;</kbd><kbd>&darr;</kbd> move</span>' +
          '<span><kbd>&crarr;</kbd> open</span>' +
          '<span><kbd>esc</kbd> close</span>' +
        '</div>' +
      '</div>';
    document.body.appendChild(backdrop);

    input = backdrop.querySelector('.pal-input');
    results = backdrop.querySelector('.pal-results');

    backdrop.addEventListener('mousedown', function (e) {
      if (e.target === backdrop) close();
    });
    input.addEventListener('input', function () {
      clearTimeout(timer);
      timer = setTimeout(function () { search(input.value.trim()); }, 130);
    });
    input.addEventListener('keydown', keys);
  }

  function keys(e) {
    if (e.key === 'Escape') { e.preventDefault(); close(); return; }
    if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
      e.preventDefault();
      if (!flat.length) return;
      sel = e.key === 'ArrowDown'
        ? (sel + 1) % flat.length
        : (sel - 1 + flat.length) % flat.length;
      paintSelection();
      return;
    }
    if (e.key === 'Enter') {
      e.preventDefault();
      if (flat[sel]) go(flat[sel].url);
    }
  }

  function paintSelection() {
    var items = results.querySelectorAll('.pal-item');
    items.forEach(function (el, i) {
      el.classList.toggle('sel', i === sel);
      el.setAttribute('aria-selected', String(i === sel));
    });
    if (items[sel]) items[sel].scrollIntoView({ block: 'nearest' });
  }

  function go(url) { close(); location.href = url; }

  /* ---------- documentation, from the static index ---------- */
  async function docs(q) {
    if (!docIndex) {
      try {
        var r = await fetch('/assets/search-index.json');
        var all = await r.json();
        var lang = document.documentElement.lang === 'fr' ? 'fr' : 'en';
        docIndex = all.filter(function (e) { return e.l === lang; });
      } catch (e) { docIndex = []; }
    }
    var words = q.toLowerCase().split(/\s+/).filter(Boolean);
    return docIndex.map(function (e) {
      var t = e.t.toLowerCase(), b = (e.b || '').toLowerCase();
      var score = 0;
      for (var i = 0; i < words.length; i++) {
        var w = words[i];
        if (t.indexOf(w) === -1 && b.indexOf(w) === -1) return null;
        if (t === w) score += 100;
        else if (t.indexOf(w) === 0) score += 50;
        else if (t.indexOf(w) !== -1) score += 30;
        if (b.indexOf(w) !== -1) score += 4;
      }
      return { score: score, title: e.t, subtitle: e.g,
               snippet: (e.b || '').slice(0, 130), url: e.u };
    }).filter(Boolean).sort(function (a, b) { return b.score - a.score; }).slice(0, 6);
  }

  function navMatches(q) {
    var w = q.toLowerCase();
    return NAV.map(function (n) {
      var t = n.t.toLowerCase();
      var score = t === w ? 100 : t.indexOf(w) === 0 ? 60
                : t.indexOf(w) !== -1 ? 40
                : n.k.indexOf(w) !== -1 ? 20 : 0;
      return score ? { score: score, title: n.t, subtitle: n.u, url: n.u } : null;
    }).filter(Boolean).sort(function (a, b) { return b.score - a.score; }).slice(0, 5);
  }

  function render(groups, q) {
    flat = [];
    var html = '';
    groups.forEach(function (g) {
      if (!g.items.length) return;
      html += '<div class="pal-group-label">' + esc(g.label) + '</div>';
      g.items.forEach(function (it) {
        var i = flat.length;
        flat.push(it);
        html += '<a class="pal-item" role="option" href="' + esc(it.url) + '" data-i="' + i + '">' +
          '<span class="pal-icon">' + (it.icon
            ? '<img src="' + esc(it.icon) + '" alt="" />'
            : esc((it.title || '?').slice(0, 1).toUpperCase())) + '</span>' +
          '<span class="pal-body">' +
            '<span class="pal-title">' + mark(it.title, q) + '</span>' +
            (it.subtitle || it.snippet
              ? '<span class="pal-sub">' + esc(it.subtitle || '') +
                (it.subtitle && it.snippet ? ' / ' : '') +
                mark(it.snippet || '', q) + '</span>'
              : '') +
          '</span>' +
          (it.meta ? '<span class="pal-meta">' + esc(it.meta) + '</span>' : '') +
        '</a>';
      });
    });

    results.innerHTML = html || (q
      ? '<div class="pal-empty"><b>Nothing found for "' + esc(q) + '"</b>' +
        'Try a shorter term, or browse the <a class="link" href="/docs/">documentation</a>.</div>'
      : '');
    sel = 0;
    paintSelection();
    results.querySelectorAll('.pal-item').forEach(function (el) {
      el.addEventListener('mouseenter', function () {
        sel = +el.getAttribute('data-i'); paintSelection();
      });
    });
  }

  function defaults() {
    render([{ label: 'Go to', items: NAV.slice(0, 8).map(function (n) {
      return { title: n.t, subtitle: n.u, url: n.u };
    }) }], '');
  }

  async function search(q) {
    if (!q) { defaults(); return; }
    var mine = ++reqId;

    // La navigation et la doc sont locales : elles s'affichent
    // immediatement, sans attendre le reseau.
    var groups = [];
    var nav = navMatches(q);
    if (nav.length) groups.push({ label: 'Go to', items: nav });
    var d = await docs(q);
    if (mine !== reqId) return;
    if (d.length) groups.push({ label: 'Documentation', items: d });
    render(groups, q);

    // Puis le catalogue et le forum arrivent.
    try {
      var r = await fetch('/api/search?q=' + encodeURIComponent(q));
      if (mine !== reqId) return;      // une frappe plus recente a gagne
      var j = await r.json();
      (j.groups || []).forEach(function (g) { groups.push(g); });
      render(groups, q);
    } catch (e) { /* le local reste affiche */ }
  }

  function show(prefill) {
    if (!backdrop) build();
    open = true;
    document.body.style.overflow = 'hidden';
    backdrop.style.display = 'flex';
    requestAnimationFrame(function () { backdrop.classList.add('open'); });
    input.value = prefill || '';
    input.focus();
    if (prefill) search(prefill); else defaults();
  }

  function close() {
    if (!open) return;
    open = false;
    document.body.style.overflow = '';
    backdrop.classList.remove('open');
    setTimeout(function () { if (!open) backdrop.style.display = 'none'; }, 140);
  }

  document.addEventListener('keydown', function (e) {
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
      // La doc a son propre champ ; Cmd+K y reste sur ce champ plutot
      // que d'ouvrir une palette par-dessus une recherche existante.
      var docField = document.getElementById('docSearch');
      if (docField && !open) { e.preventDefault(); docField.focus(); docField.select(); return; }
      e.preventDefault();
      open ? close() : show();
      return;
    }
    // "/" ouvre aussi, sauf en train d'ecrire quelque part.
    if (e.key === '/' && !open) {
      var t = e.target;
      if (t && (t.tagName === 'INPUT' || t.tagName === 'TEXTAREA' || t.isContentEditable)) return;
      e.preventDefault();
      show();
    }
  });

  /* Le champ de recherche de l'en-tete ouvre la palette, avec ce qui
     a deja ete tape. */
  document.addEventListener('DOMContentLoaded', function () {
    document.querySelectorAll('[data-palette-input]').forEach(function (f) {
      function go(e) { if (e) e.preventDefault(); var q = f.value; f.value = ''; f.blur(); show(q); }
      f.addEventListener('focus', function () { go(); });
      f.addEventListener('input', function () { go(); });
    });
  });

  window.Palette = { open: show, close: close };
})();

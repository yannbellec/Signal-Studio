/* ============================================================
   docs-nav.js - the documentation shell

   Six behaviours, all local to the docs:
     - the glowing dot follows the current page in the rail
     - collapsible groups, remembered between pages
     - full-text search over a prebuilt index
     - version and language switchers
     - copy buttons on every code block
     - glossary terms explained on hover
     - tutorial progress, kept across visits
   ============================================================ */
(function () {
  'use strict';

  var LANG = document.documentElement.lang === 'fr' ? 'fr' : 'en';
  var T = LANG === 'fr'
    ? { copy: 'copier', copied: 'copié', results: 'résultats', none: 'Aucun résultat',
        done: 'Terminé', of: 'sur', reset: 'Réinitialiser' }
    : { copy: 'copy', copied: 'copied', results: 'results', none: 'Nothing found',
        done: 'Done', of: 'of', reset: 'Reset progress' };

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  }

  /* ========== 1. copy buttons ========== */
  document.querySelectorAll('.code-block, .code').forEach(function (block) {
    var pre = block.querySelector('pre');
    if (!pre || block.querySelector('.code-copy')) return;
    var b = document.createElement('button');
    b.className = 'code-copy';
    b.type = 'button';
    b.textContent = T.copy;
    b.addEventListener('click', function () {
      navigator.clipboard.writeText(pre.innerText).then(function () {
        b.textContent = T.copied;
        b.classList.add('done');
        setTimeout(function () { b.textContent = T.copy; b.classList.remove('done'); }, 1500);
      });
    });
    block.appendChild(b);
  });

  /* ========== 2. glossary on hover ========== */
  (function glossary() {
    var terms = document.querySelectorAll('.gloss');
    if (!terms.length) return;
    var dict = null, pop = null;

    function show(el) {
      if (!dict) return;
      var key = el.getAttribute('data-term');
      var def = dict[key];
      if (!def) return;
      if (!pop) {
        pop = document.createElement('div');
        pop.className = 'gloss-pop';
        document.body.appendChild(pop);
      }
      pop.innerHTML = '<b>' + esc(key) + '</b>' + esc(def);
      var r = el.getBoundingClientRect();
      pop.style.visibility = 'hidden';
      pop.style.display = 'block';
      var h = pop.offsetHeight, w = pop.offsetWidth;
      // au-dessus si la place manque en dessous
      var top = r.bottom + 8 + h > window.innerHeight ? r.top - h - 8 : r.bottom + 8;
      var left = Math.min(Math.max(8, r.left), window.innerWidth - w - 8);
      pop.style.top = top + 'px';
      pop.style.left = left + 'px';
      pop.style.visibility = 'visible';
    }
    function hide() { if (pop) pop.style.display = 'none'; }

    fetch('/assets/glossary.json')
      .then(function (r) { return r.json(); })
      .then(function (d) { dict = d; })
      .catch(function () {});

    terms.forEach(function (el) {
      el.addEventListener('mouseenter', function () { show(el); });
      el.addEventListener('mouseleave', hide);
      el.addEventListener('focus', function () { show(el); });
      el.addEventListener('blur', hide);
      el.setAttribute('tabindex', '0');
    });
    window.addEventListener('scroll', hide, { passive: true });
  })();

  /* ========== 3. tutorial progress ========== */
  (function tutorials() {
    var box = document.querySelector('[data-tutorial]');
    if (!box) return;
    var id = box.getAttribute('data-tutorial');
    var KEY = 'ss-tut-' + id;
    var steps = Array.prototype.slice.call(box.querySelectorAll('.tut-step'));
    var done = {};
    try { done = JSON.parse(localStorage.getItem(KEY) || '{}'); } catch (e) { done = {}; }

    var bar = document.createElement('div');
    bar.className = 'tut-progress';
    box.parentNode.insertBefore(bar, box);

    function paint() {
      var n = steps.filter(function (s) { return done[s.getAttribute('data-step')]; }).length;
      bar.innerHTML = '<span>' + n + ' ' + T.of + ' ' + steps.length + '</span>' +
        '<span class="tut-bar"><i style="width:' + Math.round(n / steps.length * 100) + '%"></i></span>' +
        (n ? '<button class="tut-check" id="tutReset">' + T.reset + '</button>' : '');
      var r = document.getElementById('tutReset');
      if (r) r.addEventListener('click', function () {
        done = {};
        try { localStorage.removeItem(KEY); } catch (e) {}
        steps.forEach(function (s) { s.classList.remove('done'); });
        paint();
      });
    }

    steps.forEach(function (s, i) {
      s.setAttribute('data-n', i + 1);
      var k = s.getAttribute('data-step');
      if (done[k]) s.classList.add('done');
      var b = document.createElement('button');
      b.className = 'tut-check';
      b.type = 'button';
      b.textContent = done[k] ? T.reset : T.done;
      b.addEventListener('click', function () {
        done[k] = !done[k];
        s.classList.toggle('done', !!done[k]);
        b.textContent = done[k] ? T.reset : T.done;
        try { localStorage.setItem(KEY, JSON.stringify(done)); } catch (e) {}
        paint();
      });
      s.appendChild(b);
    });
    paint();
  })();

  var rail = document.getElementById('docRail');
  if (!rail) return;

  /* ========== 4. the glowing dot ========== */
  var dot = rail.querySelector('.doc-rail-dot');
  var inner = rail.querySelector('.doc-rail-inner');

  function placeDot() {
    var active = rail.querySelector('a.active');
    if (!active || !dot || !inner) { if (dot) dot.classList.remove('on'); return; }
    var a = active.getBoundingClientRect(), b = inner.getBoundingClientRect();
    dot.style.top = Math.round(a.top - b.top + a.height / 2 - 4) + 'px';
    dot.classList.add('on');
  }

  /* ========== 5. collapsible groups ========== */
  var KEY = 'ss-doc-groups';
  var closed = {};
  try { closed = JSON.parse(sessionStorage.getItem(KEY) || '{}'); } catch (e) { closed = {}; }

  rail.querySelectorAll('.doc-group').forEach(function (g) {
    var gid = g.getAttribute('data-group');
    var head = g.querySelector('.doc-group-head');
    if (!head) return;
    if (closed[gid] && !g.querySelector('a.active')) g.classList.add('collapsed');
    head.setAttribute('aria-expanded', String(!g.classList.contains('collapsed')));
    head.addEventListener('click', function () {
      g.classList.toggle('collapsed');
      var isClosed = g.classList.contains('collapsed');
      head.setAttribute('aria-expanded', String(!isClosed));
      closed[gid] = isClosed;
      try { sessionStorage.setItem(KEY, JSON.stringify(closed)); } catch (e) {}
      setTimeout(placeDot, 340);
    });
  });

  /* ========== 6. full-text search ========== */
  (function search() {
    var input = document.getElementById('docSearch');
    var out = document.getElementById('docResults');
    if (!input || !out) return;

    var index = null, loading = false, sel = -1, hits = [];

    function ensure() {
      if (index || loading) return Promise.resolve();
      loading = true;
      return fetch('/assets/search-index.json')
        .then(function (r) { return r.json(); })
        .then(function (d) { index = d.filter(function (e) { return e.l === LANG; }); })
        .catch(function () { index = []; });
    }

    function score(entry, words) {
      var t = entry.t.toLowerCase(), b = (entry.b || '').toLowerCase(), g = (entry.g || '').toLowerCase();
      var s = 0;
      for (var i = 0; i < words.length; i++) {
        var w = words[i];
        if (t === w) s += 100;
        else if (t.indexOf(w) === 0) s += 50;
        else if (t.indexOf(w) !== -1) s += 30;
        if (g.indexOf(w) !== -1) s += 8;
        var n = b.split(w).length - 1;
        if (n) s += Math.min(n, 5) * 3;
        // aucun mot trouve : l'entree ne compte pas
        if (t.indexOf(w) === -1 && b.indexOf(w) === -1 && g.indexOf(w) === -1) return 0;
      }
      return s;
    }

    function snippet(body, words) {
      var low = (body || '').toLowerCase();
      var at = -1;
      for (var i = 0; i < words.length && at < 0; i++) at = low.indexOf(words[i]);
      if (at < 0) return esc((body || '').slice(0, 130));
      var from = Math.max(0, at - 45);
      var text = (from ? '…' : '') + body.slice(from, from + 150) + '…';
      var html = esc(text);
      words.forEach(function (w) {
        html = html.replace(new RegExp('(' + w.replace(/[.*+?^${}()|[\]\\]/g, '\\$&') + ')', 'ig'),
                            '<mark>$1</mark>');
      });
      return html;
    }

    function render(q) {
      if (!q) { out.hidden = true; filterRail(''); return; }
      filterRail(q);
      var words = q.toLowerCase().split(/\s+/).filter(Boolean);
      hits = (index || []).map(function (e) { return { e: e, s: score(e, words) }; })
        .filter(function (x) { return x.s > 0; })
        .sort(function (a, b) { return b.s - a.s; })
        .slice(0, 12);

      out.hidden = false;
      sel = -1;
      out.innerHTML = hits.length
        ? hits.map(function (x) {
            return '<a class="doc-result" href="' + x.e.u + '">' +
              '<div class="g">' + esc(x.e.g) + '</div>' +
              '<div class="t">' + esc(x.e.t) + '</div>' +
              '<div class="s">' + snippet(x.e.b, words) + '</div></a>';
          }).join('')
        : '<div class="doc-results-empty">' + T.none + '</div>';
    }

    /* le filtre du rail reste, en plus des resultats */
    function filterRail(q) {
      var needle = q.toLowerCase();
      rail.querySelectorAll('.doc-group').forEach(function (g) {
        var shown = 0;
        g.querySelectorAll('a').forEach(function (a) {
          var hit = !needle || a.textContent.toLowerCase().indexOf(needle) !== -1;
          a.style.display = hit ? '' : 'none';
          if (hit) shown++;
        });
        g.style.display = shown ? '' : 'none';
        if (needle) g.classList.remove('collapsed');
      });
      setTimeout(placeDot, 30);
    }

    var timer = null;
    input.addEventListener('input', function () {
      clearTimeout(timer);
      var q = input.value.trim();
      timer = setTimeout(function () { ensure().then(function () { render(q); }); }, 140);
    });

    input.addEventListener('keydown', function (e) {
      var items = out.querySelectorAll('.doc-result');
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
        e.preventDefault();
        if (!items.length) return;
        if (sel >= 0) items[sel].classList.remove('sel');
        sel = e.key === 'ArrowDown'
          ? Math.min(sel + 1, items.length - 1)
          : Math.max(sel - 1, 0);
        items[sel].classList.add('sel');
        items[sel].scrollIntoView({ block: 'nearest' });
      } else if (e.key === 'Enter' && sel >= 0 && items[sel]) {
        location.href = items[sel].getAttribute('href');
      } else if (e.key === 'Escape') {
        input.value = ''; render('');
      }
    });

    /* Ctrl/Cmd + K ouvre la recherche, comme partout ailleurs */
    document.addEventListener('keydown', function (e) {
      if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault();
        input.focus();
        input.select();
      }
    });

    document.addEventListener('click', function (e) {
      if (!out.contains(e.target) && e.target !== input) out.hidden = true;
    });
  })();

  /* ========== 7. version and language switchers ========== */
  (function switchers() {
    var v = document.getElementById('docVersion');
    var l = document.getElementById('docLang');

    if (v) {
      v.addEventListener('change', function () {
        // Une seule version est publiee. Le selecteur existe pour que
        // l'archivage des versions anterieures ne demande pas de refonte.
        if (v.value !== '0.9') {
          alert(LANG === 'fr'
            ? 'La documentation ' + v.value + " n'est pas encore publiée. La 0.9 reste affichée."
            : 'Documentation for ' + v.value + ' is not published yet. Showing 0.9.');
          v.value = '0.9';
        }
      });
    }

    if (l) {
      l.addEventListener('change', function () {
        var path = location.pathname;
        var isFr = path.indexOf('/docs/fr/') === 0;
        var next = l.value === 'fr'
          ? (isFr ? path : path.replace('/docs/', '/docs/fr/'))
          : (isFr ? path.replace('/docs/fr/', '/docs/') : path);
        location.href = next;
      });
    }
  })();

  placeDot();
  window.addEventListener('resize', placeDot, { passive: true });
  rail.addEventListener('scroll', placeDot, { passive: true });

  /* ========== 8. the right-hand table of contents follows scroll ========== */
  var toc = document.getElementById('docToc');
  if (toc && 'IntersectionObserver' in window) {
    var links = Array.prototype.slice.call(toc.querySelectorAll('a[href^="#"]'));
    var targets = links.map(function (a) { return document.querySelector(a.getAttribute('href')); })
                       .filter(Boolean);
    if (targets.length) {
      var io = new IntersectionObserver(function (entries) {
        entries.forEach(function (e) {
          if (!e.isIntersecting) return;
          links.forEach(function (x) { x.classList.remove('active'); });
          var m = toc.querySelector('a[href="#' + e.target.id + '"]');
          if (m) m.classList.add('active');
        });
      }, { rootMargin: '-70px 0px -70% 0px', threshold: 0 });
      targets.forEach(function (t) { io.observe(t); });
    }
  }
})();

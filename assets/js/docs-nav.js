/* ============================================================
   docs-nav.js — le rail de gauche

   Trois comportements :
     - le point lumineux glisse jusqu'a l'entree de la page
       courante, comme l'indicateur d'onglet de VS Code ;
     - les groupes se replient, et l'etat est retenu d'une page
       a l'autre (sessionStorage, pas de cookie) ;
     - le champ de recherche filtre les entrees en direct.
   ============================================================ */
(function () {
  'use strict';

  var rail = document.getElementById('docRail');
  if (!rail) return;

  var dot   = rail.querySelector('.doc-rail-dot');
  var inner = rail.querySelector('.doc-rail-inner');

  /* ---- le point lumineux ---- */
  function placeDot() {
    var active = rail.querySelector('a.active');
    if (!active || !dot || !inner) { if (dot) dot.classList.remove('on'); return; }
    var a = active.getBoundingClientRect();
    var b = inner.getBoundingClientRect();
    dot.style.top = Math.round(a.top - b.top + a.height / 2 - 4) + 'px';
    dot.classList.add('on');
  }

  /* ---- groupes repliables, etat retenu ---- */
  var KEY = 'ss-doc-groups';
  var closed = {};
  try { closed = JSON.parse(sessionStorage.getItem(KEY) || '{}'); } catch (e) { closed = {}; }

  rail.querySelectorAll('.doc-group').forEach(function (g) {
    var id = g.getAttribute('data-group');
    var head = g.querySelector('.doc-group-head');
    if (!head) return;

    // un groupe qui contient la page courante reste toujours ouvert
    var hasActive = !!g.querySelector('a.active');
    if (closed[id] && !hasActive) g.classList.add('collapsed');

    head.setAttribute('aria-expanded', String(!g.classList.contains('collapsed')));
    head.addEventListener('click', function () {
      g.classList.toggle('collapsed');
      var isClosed = g.classList.contains('collapsed');
      head.setAttribute('aria-expanded', String(!isClosed));
      closed[id] = isClosed;
      try { sessionStorage.setItem(KEY, JSON.stringify(closed)); } catch (e) {}
      setTimeout(placeDot, 340);
    });
  });

  /* ---- filtre ---- */
  var search = rail.querySelector('.doc-rail-search input');
  if (search) {
    search.addEventListener('input', function () {
      var q = search.value.trim().toLowerCase();
      rail.querySelectorAll('.doc-group').forEach(function (g) {
        var shown = 0;
        g.querySelectorAll('a').forEach(function (a) {
          var hit = !q || a.textContent.toLowerCase().indexOf(q) !== -1;
          a.style.display = hit ? '' : 'none';
          if (hit) shown++;
        });
        g.style.display = shown ? '' : 'none';
        if (q) g.classList.remove('collapsed');
      });
      setTimeout(placeDot, 30);
    });
  }

  /* ---- sommaire de droite : suit le defilement ---- */
  var toc = document.getElementById('docToc');
  if (toc) {
    var links = Array.prototype.slice.call(toc.querySelectorAll('a'));
    var targets = links
      .map(function (a) { return document.querySelector(a.getAttribute('href')); })
      .filter(Boolean);

    if (targets.length && 'IntersectionObserver' in window) {
      var io = new IntersectionObserver(function (entries) {
        entries.forEach(function (e) {
          if (!e.isIntersecting) return;
          links.forEach(function (l) { l.classList.remove('active'); });
          var m = toc.querySelector('a[href="#' + e.target.id + '"]');
          if (m) m.classList.add('active');
        });
      }, { rootMargin: '-70px 0px -70% 0px', threshold: 0 });
      targets.forEach(function (t) { io.observe(t); });
    }
  }

  placeDot();
  window.addEventListener('resize', placeDot, { passive: true });
  rail.addEventListener('scroll', placeDot, { passive: true });
})();

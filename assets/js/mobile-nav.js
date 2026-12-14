/* ============================================================
   mobile-nav.js - the drawer

   Below 900px the navigation links were hidden with no
   replacement, so the site had no navigation at all on a phone
   beyond the logo. This is that replacement.
   ============================================================ */
(function () {
  'use strict';

  var nav = document.querySelector('.site-header .hdr-inner, nav.topnav');
  if (!nav) return;

  var GROUPS = [
    { label: 'Product', links: [
      ['/download/', 'Download'],
      ['/software/', 'Software'],
      ['/docs/', 'Documentation'],
      ['/changelog/', 'Changelog'],
    ]},
    { label: 'Build', links: [
      ['/extensions/', 'Extensions'],
      ['/gears/', 'Gears'],
      ['/cards/', 'Cards'],
      ['/workflows/', 'Workflows'],
      ['/publish/', 'Publish'],
      ['/sdk/', 'SDK reference'],
    ]},
    { label: 'Science', links: [
      ['/validation/', 'Validation'],
      ['/benchmarks/', 'Benchmarks'],
      ['/formats/', 'Formats'],
      ['/datasets/', 'Example datasets'],
      ['/cite/', 'How to cite'],
    ]},
    { label: 'Community', links: [
      ['/community/', 'Forum'],
      ['/beta/', 'Join the beta'],
      ['/roadmap/', 'Roadmap'],
      ['/conduct/', 'Code of conduct'],
    ]},
  ];

  var backdrop = null, drawer = null, isOpen = false, lastFocus = null;

  function esc(s) {
    return String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;');
  }

  function build() {
    backdrop = document.createElement('div');
    backdrop.className = 'drawer-backdrop';
    backdrop.addEventListener('click', close);

    drawer = document.createElement('div');
    drawer.className = 'drawer';
    drawer.setAttribute('role', 'dialog');
    drawer.setAttribute('aria-modal', 'true');
    drawer.setAttribute('aria-label', 'Navigation');

    var path = location.pathname;
    drawer.innerHTML =
      '<div class="drawer-head">' +
        '<span style="font-family:var(--mono);font-size:13px">signal studio ' +
          '<span class="beta-word">beta</span></span>' +
        '<button class="drawer-close" aria-label="Close navigation">' +
          '<svg viewBox="0 0 24 24" width="17" height="17" fill="none" stroke="currentColor" ' +
          'stroke-width="2"><path d="M18 6 6 18M6 6l12 12"/></svg></button>' +
      '</div>' +
      '<button class="drawer-search" type="button" id="drawerSearch">' +
        '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">' +
          '<circle cx="11" cy="11" r="7"/><path d="m21 21-4.3-4.3"/></svg>' +
        'Search everything<span class="k">/</span></button>' +
      GROUPS.map(function (g) {
        return '<div class="drawer-group"><h5>' + esc(g.label) + '</h5>' +
          g.links.map(function (l) {
            var active = path === l[0] || (l[0] !== '/' && path.indexOf(l[0]) === 0);
            return '<a class="drawer-link' + (active ? ' active' : '') +
                   '" href="' + l[0] + '">' + esc(l[1]) + '</a>';
          }).join('') + '</div>';
      }).join('') +
      '<div class="drawer-foot">' +
        '<a class="btn btn-secondary" href="/account/">My account</a>' +
        '<a class="btn btn-primary" href="/beta/">Join the beta</a>' +
      '</div>';

    document.body.appendChild(backdrop);
    document.body.appendChild(drawer);

    drawer.querySelector('.drawer-close').addEventListener('click', close);
    drawer.querySelector('#drawerSearch').addEventListener('click', function () {
      close();
      if (window.Palette) setTimeout(window.Palette.open, 160);
    });
  }

  function open() {
    if (!drawer) build();
    lastFocus = document.activeElement;
    isOpen = true;
    document.body.style.overflow = 'hidden';
    backdrop.style.display = 'block';
    drawer.style.display = 'flex';
    requestAnimationFrame(function () {
      backdrop.classList.add('open');
      drawer.classList.add('open');
    });
    drawer.querySelector('.drawer-close').focus();
  }

  function close() {
    if (!isOpen) return;
    isOpen = false;
    document.body.style.overflow = '';
    backdrop.classList.remove('open');
    drawer.classList.remove('open');
    setTimeout(function () {
      if (!isOpen) { backdrop.style.display = 'none'; drawer.style.display = 'none'; }
    }, 240);
    // Focus returns to where it came from, otherwise it starts again at the top of the page.
    if (lastFocus && lastFocus.focus) lastFocus.focus();
  }

  // Focus stays in the drawer while it is open.
  document.addEventListener('keydown', function (e) {
    if (!isOpen) return;
    if (e.key === 'Escape') { e.preventDefault(); close(); return; }
    if (e.key !== 'Tab') return;
    var f = drawer.querySelectorAll('a[href], button:not([disabled])');
    if (!f.length) return;
    var first = f[0], last = f[f.length - 1];
    if (e.shiftKey && document.activeElement === first) { e.preventDefault(); last.focus(); }
    else if (!e.shiftKey && document.activeElement === last) { e.preventDefault(); first.focus(); }
  });

  /* the button, inserted in the bar */
  var burger = document.createElement('button');
  burger.className = 'nav-burger';
  burger.setAttribute('aria-label', 'Open navigation');
  burger.innerHTML = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
    'stroke-width="2"><path d="M4 7h16M4 12h16M4 17h16"/></svg>';
  burger.addEventListener('click', open);

  var right = nav.querySelector('.hdr-right, .nav-right, .nav-actions') || nav;
  right.appendChild(burger);
})();

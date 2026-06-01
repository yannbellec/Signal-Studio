/* ============================================================
   Signal Studio — Clerk Auth (vanilla JS, no framework)
   ============================================================ */
(function () {
  'use strict';

  var PK = 'pk_live_Y2xlcmsuZWVnLnN0dWRpbyQ';

  /* ── Inject Clerk SDK the correct way for vanilla JS ─────
     Clerk vanilla requires the script tag with data-clerk-publishable-key
     AND window.addEventListener('load', ...) — NOT script.onload        */
  var s = document.createElement('script');
  s.src = 'https://cdn.clerk.com/npm/@clerk/clerk-js@latest/dist/clerk.browser.js';
  s.setAttribute('data-clerk-publishable-key', PK);
  s.crossOrigin = 'anonymous';
  document.head.appendChild(s);

  s.addEventListener('load', function () {
    var clerk = new window.Clerk(PK);
    clerk.load().then(function () {

      /* ── Wire all sign-in buttons ────────────────────────── */
      document.querySelectorAll('[data-open-auth]').forEach(function (btn) {
        btn.addEventListener('click', function (e) {
          e.preventDefault();
          e.stopPropagation();
          clerk.openSignIn({
            afterSignInUrl:  window.location.href,
            afterSignUpUrl:  '/profile.html',
          });
        });
      });

      /* ── Reflect auth state in nav ───────────────────────── */
      updateNav(clerk.user, clerk);

      clerk.addListener(function (res) {
        updateNav(res.user, clerk);
      });

      /* ── Public API for profile.html ─────────────────────── */
      window.ClerkInstance = clerk;

    }).catch(function (err) {
      console.error('[Signal Studio] Clerk load error', err);
    });
  });

  s.addEventListener('error', function () {
    console.warn('[Signal Studio] Clerk SDK failed to load');
  });

  /* ─────────────────────────────────────────────────────────
     NAV WIDGET
  ───────────────────────────────────────────────────────── */
  function updateNav(user, clerk) {
    document.querySelectorAll('[data-open-auth]').forEach(function (btn) {
      var navRight = btn.closest('.nav-right') || btn.parentElement;
      if (!navRight) return;
      var old = navRight.querySelector('.ss-user-widget');
      if (old) old.remove();

      if (user) {
        btn.style.display = 'none';
        var widget = buildUserWidget(user, clerk);
        navRight.insertBefore(widget, btn.nextSibling);
      } else {
        btn.style.display = '';
      }
    });
  }

  var PROVIDER_ICONS = {
    google:      '<svg viewBox="0 0 16 16" fill="none" xmlns="http://www.w3.org/2000/svg"><path d="M15.68 8.18c0-.57-.05-1.11-.14-1.64H8v3.1h4.3a3.68 3.68 0 0 1-1.6 2.42v2h2.58c1.52-1.4 2.4-3.46 2.4-5.88z" fill="#4285F4"/><path d="M8 16c2.16 0 3.97-.72 5.3-1.94l-2.59-2a4.77 4.77 0 0 1-7.1-2.5H1v2.07A8 8 0 0 0 8 16z" fill="#34A853"/><path d="M3.61 9.57A4.8 4.8 0 0 1 3.36 8c0-.55.1-1.08.25-1.57V4.36H1A8 8 0 0 0 0 8c0 1.29.31 2.51.86 3.57l2.75-1.43-.0-.57z" fill="#FBBC05"/><path d="M8 3.18c1.22 0 2.31.42 3.17 1.24l2.38-2.38A8 8 0 0 0 1 4.36L3.61 6.43A4.77 4.77 0 0 1 8 3.18z" fill="#EA4335"/></svg>',
    github:      '<svg viewBox="0 0 16 16" fill="currentColor"><path d="M8 .86A7.14 7.14 0 0 0 5.74 14.8c.36.07.49-.16.49-.35v-1.2c-2 .43-2.41-.97-2.41-.97-.33-.83-.8-1.04-.8-1.04-.65-.45.05-.44.05-.44.72.05 1.1.74 1.1.74.64 1.1 1.68.78 2.09.6.07-.47.25-.79.46-.97-1.59-.18-3.26-.8-3.26-3.54 0-.78.28-1.42.74-1.92-.07-.18-.32-.91.07-1.9 0 0 .6-.19 1.98.74a6.8 6.8 0 0 1 3.6 0c1.38-.93 1.98-.74 1.98-.74.39.99.14 1.72.07 1.9.46.5.74 1.14.74 1.92 0 2.75-1.68 3.36-3.27 3.53.26.22.49.66.49 1.34v1.98c0 .19.13.42.5.35A7.14 7.14 0 0 0 8 .86"/></svg>',
    hugging_face:'<svg viewBox="0 0 16 16"><text y="13" font-size="12">🤗</text></svg>',
    discord:     '<svg viewBox="0 0 16 16" fill="#5865F2"><path d="M13.54 2.9A13.23 13.23 0 0 0 10.28 2a.05.05 0 0 0-.05.02c-.14.25-.3.58-.4.84a12.22 12.22 0 0 0-3.66 0 8.43 8.43 0 0 0-.41-.84.05.05 0 0 0-.05-.02c-1.15.2-2.26.55-3.26 1.01a.04.04 0 0 0-.02.02C.36 6.03-.22 9.07.07 12.07a.05.05 0 0 0 .02.04 13.3 13.3 0 0 0 4 2.02.05.05 0 0 0 .06-.02c.31-.42.58-.87.82-1.33a.05.05 0 0 0-.03-.07 8.74 8.74 0 0 1-1.25-.6.05.05 0 0 1 0-.08l.25-.2a.05.05 0 0 1 .05 0c2.62 1.2 5.46 1.2 8.05 0a.05.05 0 0 1 .05.01l.25.2a.05.05 0 0 1 0 .07c-.4.23-.81.44-1.25.6a.05.05 0 0 0-.03.07c.25.46.52.9.82 1.33.01.02.03.03.06.02a13.26 13.26 0 0 0 4.01-2.02.05.05 0 0 0 .02-.04c.33-3.46-.56-6.47-2.37-9.14a.04.04 0 0 0-.02-.03z"/></svg>',
    x_twitter:   '<svg viewBox="0 0 16 16" fill="currentColor"><path d="M12.16 1.5h2.2L9.54 7.18l5.7 7.32h-4.1l-3.47-4.55L3.6 14.5H1.4l5.13-5.97L1.17 1.5H5.4l3.14 4.15zm-.77 11.49h1.22L5.27 2.74H3.96z"/></svg>',
    orcid:       '<svg viewBox="0 0 16 16"><circle cx="8" cy="8" r="8" fill="#A6CE39"/><path d="M5.15 3.2c.35 0 .63.28.63.63s-.28.63-.63.63-.63-.28-.63-.63.28-.63.63-.63zm-.48 2.03h.96v6.69h-.96V5.23zm2.37 0h2.6c2.47 0 3.56 1.77 3.56 3.35 0 1.72-1.34 3.35-3.55 3.35H7.04V5.23zm.96.87v4.96h1.53c2.18 0 2.68-1.66 2.68-2.48 0-1.34-.86-2.48-2.73-2.48H7.04z" fill="white"/></svg>',
  };

  function buildUserWidget(user, clerk) {
    var name   = user.firstName || user.username || (user.primaryEmailAddress && user.primaryEmailAddress.emailAddress.split('@')[0]) || 'Account';
    var avatar = user.imageUrl;
    var email  = (user.primaryEmailAddress && user.primaryEmailAddress.emailAddress) || '';

    var w = document.createElement('div');
    w.className = 'ss-user-widget';

    // Provider chips HTML
    var providersHtml = '';
    if (user.externalAccounts && user.externalAccounts.length) {
      user.externalAccounts.forEach(function (acc) {
        var key = acc.provider;
        var icon = PROVIDER_ICONS[key] || '';
        var label = key.replace('oauth_','').replace('_',' ');
        label = label.charAt(0).toUpperCase() + label.slice(1);
        providersHtml += '<span class="ss-menu-chip">' + icon + label + '</span>';
      });
    }

    w.innerHTML =
      '<button class="ss-avatar-btn" aria-label="Account menu" aria-haspopup="true" aria-expanded="false">' +
        (avatar
          ? '<img src="' + avatar + '" alt="" class="ss-avatar-img">'
          : '<span class="ss-avatar-fallback">' + name.charAt(0).toUpperCase() + '</span>') +
      '</button>' +
      '<div class="ss-user-menu" role="menu" aria-hidden="true">' +
        '<div class="ss-user-menu-header">' +
          (avatar ? '<img src="' + avatar + '" alt="" class="ss-menu-avatar">' : '') +
          '<div class="ss-menu-info">' +
            '<span class="ss-menu-name">' + name + '</span>' +
            (email ? '<span class="ss-menu-email">' + email + '</span>' : '') +
          '</div>' +
        '</div>' +
        (providersHtml ? '<div class="ss-menu-providers">' + providersHtml + '</div>' : '') +
        '<div class="ss-user-menu-body">' +
          '<a href="profile.html" class="ss-menu-item">' +
            '<svg viewBox="0 0 16 16" fill="none"><circle cx="8" cy="5.5" r="2.5" stroke="currentColor" stroke-width="1.3"/><path d="M2.5 13c0-2.485 2.462-4.5 5.5-4.5s5.5 2.015 5.5 4.5" stroke="currentColor" stroke-width="1.3" stroke-linecap="round"/></svg>' +
            'My profile' +
          '</a>' +
          '<a href="workflows.html" class="ss-menu-item">' +
            '<svg viewBox="0 0 16 16" fill="none"><rect x="1.5" y="1.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><rect x="9.5" y="1.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><rect x="1.5" y="9.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><circle cx="12" cy="12" r="2.5" stroke="currentColor" stroke-width="1.3"/></svg>' +
            'My workflows' +
          '</a>' +
          '<a href="extensions.html" class="ss-menu-item">' +
            '<svg viewBox="0 0 16 16" fill="none"><path d="M6 2h4v2.5a2 2 0 0 1 2 2V8H9.5a2 2 0 0 0-4 0H3V6.5a2 2 0 0 1 2-2V2z" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round"/><path d="M3 9.5h2.5a2 2 0 0 0 4 0H13V12a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V9.5z" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round"/></svg>' +
            'My extensions' +
          '</a>' +
        '</div>' +
        '<div class="ss-user-menu-footer">' +
          '<button class="ss-menu-item ss-menu-signout">' +
            '<svg viewBox="0 0 16 16" fill="none"><path d="M10.5 5.5L13 8l-2.5 2.5M13 8H6m0-4.5H4a1.5 1.5 0 0 0-1.5 1.5v6A1.5 1.5 0 0 0 4 12.5h2" stroke="currentColor" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round"/></svg>' +
            'Sign out' +
          '</button>' +
        '</div>' +
      '</div>';

    // Events
    var btn  = w.querySelector('.ss-avatar-btn');
    var menu = w.querySelector('.ss-user-menu');
    var out  = w.querySelector('.ss-menu-signout');

    function close() { menu.classList.remove('open'); btn.setAttribute('aria-expanded','false'); menu.setAttribute('aria-hidden','true'); }
    function open()  { menu.classList.add('open');    btn.setAttribute('aria-expanded','true');  menu.setAttribute('aria-hidden','false'); }

    btn.addEventListener('click', function (e) {
      e.stopPropagation();
      menu.classList.contains('open') ? close() : open();
    });
    document.addEventListener('click', function (e) { if (!w.contains(e.target)) close(); });
    document.addEventListener('keydown', function (e) { if (e.key === 'Escape') close(); });
    out.addEventListener('click', function () { clerk.signOut(); });

    return w;
  }

})();

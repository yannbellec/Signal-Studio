/* Signal Studio — Clerk Auth */
(function () {
  'use strict';

  var PK = 'pk_live_Y2xlcmsuZWVnLnN0dWRpbyQ';

  /* ── Diagnostic overlay ─────────────────────────────────── */
  function showOverlay(msg, isError) {
    var existing = document.getElementById('ss-auth-overlay');
    if (existing) existing.remove();
    var el = document.createElement('div');
    el.id = 'ss-auth-overlay';
    el.style.cssText = 'position:fixed;inset:0;z-index:99999;display:flex;align-items:center;justify-content:center;background:rgba(0,0,0,0.5)';
    el.innerHTML =
      '<div style="background:#fff;border-radius:16px;padding:32px 40px;max-width:380px;text-align:center;font-family:sans-serif">' +
        '<p style="font-size:15px;color:' + (isError ? '#c0392b' : '#0d0d0c') + ';margin:0">' + msg + '</p>' +
        (isError ? '<button onclick="document.getElementById(\'ss-auth-overlay\').remove()" style="margin-top:16px;padding:8px 20px;border:1px solid #ddd;border-radius:8px;cursor:pointer;background:#f5f5f5">Close</button>' : '') +
      '</div>';
    document.body.appendChild(el);
    return el;
  }

  /* ── Attach clicks immediately ───────────────────────────── */
  function attachButtons() {
    document.querySelectorAll('[data-open-auth]').forEach(function (btn) {
      // Remove any existing listeners by cloning
      var fresh = btn.cloneNode(true);
      btn.parentNode.replaceChild(fresh, btn);

      fresh.addEventListener('click', function (e) {
        e.preventDefault();
        e.stopPropagation();

        if (window.Clerk && window.Clerk.loaded) {
          window.Clerk.openSignIn({
            afterSignInUrl: window.location.href,
            afterSignUpUrl: '/profile.html',
          });
          return;
        }

        // Clerk not ready yet — show spinner and poll
        var overlay = showOverlay('⏳ Loading…');
        var attempts = 0;
        var poll = setInterval(function () {
          attempts++;
          if (window.Clerk && window.Clerk.loaded) {
            clearInterval(poll);
            overlay.remove();
            window.Clerk.openSignIn({
              afterSignInUrl: window.location.href,
              afterSignUpUrl: '/profile.html',
            });
          }
          if (attempts > 30) {
            clearInterval(poll);
            overlay.remove();
            showOverlay(
              '❌ Authentication service failed to load.<br><br>' +
              'Please check your Clerk dashboard:<br>' +
              '• Domains → add <b>eeg.studio</b><br>' +
              '• Social connections → enable providers',
              true
            );
          }
        }, 200);
      });
    });
  }

  // Attach immediately (DOM is ready since script is at bottom of body)
  attachButtons();

  /* ── Load Clerk SDK and init ─────────────────────────────── */
  function initClerk() {
    if (!window.Clerk) return;
    // Clerk v6: must pass the UI bundle ctor so prebuilt components (openSignIn) work.
    // window.__internal_ClerkUICtor is provided by the @clerk/ui script loaded in <head>.
    window.Clerk.load({ ui: { ClerkUI: window.__internal_ClerkUICtor } })
      .then(function () {
        updateNav(window.Clerk.user);
        window.Clerk.addListener(function (res) { updateNav(res.user); });
      })
      .catch(function (err) {
        console.error('[Auth] Clerk.load error:', err);
        showOverlay('❌ ' + (err && err.message ? err.message : err), true);
      });
  }

  // The <script async> in <head> may or may not be done by now — poll for it
  var initAttempts = 0;
  var initPoll = setInterval(function () {
    initAttempts++;
    if (window.Clerk) { clearInterval(initPoll); initClerk(); }
    if (initAttempts > 100) { clearInterval(initPoll); } // give up after 10s
  }, 100);

  /* ── Nav: swap button ↔ avatar widget ────────────────────── */
  function updateNav(user) {
    document.querySelectorAll('[data-open-auth]').forEach(function (btn) {
      var navRight = btn.closest('.hdr-right, .nav-right') || btn.parentElement;
      if (!navRight) return;
      var old = navRight.querySelector('.ss-user-widget');
      if (old) old.remove();
      if (user) {
        btn.style.display = 'none';
        navRight.insertBefore(buildWidget(user), btn.nextSibling);
      } else {
        btn.style.display = '';
      }
    });
  }

  function buildWidget(user) {
    var name   = user.firstName || user.username
                 || (user.primaryEmailAddress && user.primaryEmailAddress.emailAddress.split('@')[0])
                 || 'Account';
    var email  = user.primaryEmailAddress ? user.primaryEmailAddress.emailAddress : '';
    var avatar = user.imageUrl;

    var w = document.createElement('div');
    w.className = 'ss-user-widget';
    w.innerHTML =
      '<button class="ss-avatar-btn" aria-label="Account menu">' +
        (avatar
          ? '<img src="' + avatar + '" alt="" class="ss-avatar-img">'
          : '<span class="ss-avatar-fallback">' + esc(name.charAt(0).toUpperCase()) + '</span>') +
      '</button>' +
      '<div class="ss-user-menu">' +
        '<div class="ss-user-menu-header">' +
          (avatar ? '<img src="' + avatar + '" alt="" class="ss-menu-avatar">' : '') +
          '<div class="ss-menu-info">' +
            '<span class="ss-menu-name">' + esc(name) + '</span>' +
            (email ? '<span class="ss-menu-email">' + esc(email) + '</span>' : '') +
          '</div>' +
        '</div>' +
        '<div class="ss-user-menu-body">' +
          /* ABSOLUTE paths. With relative paths, from /docs/card/band-pass/ the
             link went to /docs/card/band-pass/profile.html, which
             does not exist, and Pages sent back to the home page. The hash opens
             the right tab of the account directly. */
          '<a href="/account/#profile"    class="ss-menu-item">' + ico('user') + 'My profile</a>' +
          '<a href="/account/#workflow"   class="ss-menu-item">' + ico('grid') + 'My workflows</a>' +
          '<a href="/account/#extension"  class="ss-menu-item">' + ico('plug') + 'My extensions</a>' +
          '<a href="/account/#card"       class="ss-menu-item">' + ico('grid') + 'My cards</a>' +
          '<a href="/account/#tokens"     class="ss-menu-item">' + ico('plug') + 'API tokens</a>' +
        '</div>' +
        '<div class="ss-user-menu-footer">' +
          '<button class="ss-menu-item ss-menu-signout">' + ico('out') + 'Sign out</button>' +
        '</div>' +
      '</div>';

    var ab   = w.querySelector('.ss-avatar-btn');
    var menu = w.querySelector('.ss-user-menu');
    ab.addEventListener('click', function (e) { e.stopPropagation(); menu.classList.toggle('open'); });
    document.addEventListener('click', function (e) { if (!w.contains(e.target)) menu.classList.remove('open'); });
    document.addEventListener('keydown', function (e) { if (e.key === 'Escape') menu.classList.remove('open'); });
    w.querySelector('.ss-menu-signout').addEventListener('click', function () { window.Clerk.signOut(); });
    addModeration(w);
    return w;
  }

  /* Moderators (ADMIN_IDS on the server) get a "Moderation" item with
     the number of entries waiting, and a red dot on their avatar when
     something waits. Nobody else sees anything: /api/me says who is a
     moderator, the browser never decides it. */
  async function addModeration(w) {
    try {
      var t = await window.Clerk.session.getToken();
      var h = { authorization: 'Bearer ' + t };
      var me = await (await fetch('/api/me', { headers: h })).json();
      if (!me || !me.user || !me.user.admin) return;
      var q = await (await fetch('/api/admin/queue?state=pending', { headers: h })).json();
      var n = (q && q.counts && q.counts.pending) || 0;
      var a = document.createElement('a');
      a.href = '/admin/';
      a.className = 'ss-menu-item ss-menu-mod';
      a.innerHTML = ico('shield') + 'Moderation' +
        '<span class="ss-mod-count' + (n ? ' has' : '') + '">' + (n ? n + ' pending' : 'nothing pending') + '</span>';
      var body = w.querySelector('.ss-user-menu-body');
      body.insertBefore(a, body.firstChild);
      if (n) {
        var dot = document.createElement('span');
        dot.className = 'ss-mod-dot';
        dot.title = n + ' entr' + (n > 1 ? 'ies' : 'y') + ' waiting for review';
        w.querySelector('.ss-avatar-btn').appendChild(dot);
      }
    } catch (e) { /* no session, or the API is down: no item */ }
  }

  function esc(s) {
    return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
  }
  function ico(k) {
    return {
      user: '<svg viewBox="0 0 16 16" fill="none"><circle cx="8" cy="5.5" r="2.5" stroke="currentColor" stroke-width="1.3"/><path d="M2.5 13c0-2.5 2.46-4.5 5.5-4.5s5.5 2 5.5 4.5" stroke="currentColor" stroke-width="1.3" stroke-linecap="round"/></svg>',
      grid: '<svg viewBox="0 0 16 16" fill="none"><rect x="1.5" y="1.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><rect x="9.5" y="1.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><rect x="1.5" y="9.5" width="5" height="5" rx="1.2" stroke="currentColor" stroke-width="1.3"/><circle cx="12" cy="12" r="2.5" stroke="currentColor" stroke-width="1.3"/></svg>',
      plug: '<svg viewBox="0 0 16 16" fill="none"><path d="M6 2h4v2.5a2 2 0 0 1 2 2V8H9.5a2 2 0 0 0-4 0H3V6.5a2 2 0 0 1 2-2V2z" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round"/><path d="M3 9.5h2.5a2 2 0 0 0 4 0H13V12a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2V9.5z" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round"/></svg>',
      shield: '<svg viewBox="0 0 16 16" fill="none"><path d="M8 1.5l5 2v4c0 3.2-2.1 5.6-5 7-2.9-1.4-5-3.8-5-7v-4l5-2z" stroke="currentColor" stroke-width="1.3" stroke-linejoin="round"/><path d="M5.6 8l1.7 1.7L10.6 6.4" stroke="currentColor" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round"/></svg>',
      out:  '<svg viewBox="0 0 16 16" fill="none"><path d="M10.5 5.5L13 8l-2.5 2.5M13 8H6m0-4.5H4a1.5 1.5 0 0 0-1.5 1.5v6A1.5 1.5 0 0 0 4 12.5h2" stroke="currentColor" stroke-width="1.3" stroke-linecap="round" stroke-linejoin="round"/></svg>',
    }[k] || '';
  }

})();

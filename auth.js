/* ============================================================
   Signal Studio — sign-in modal
   Self-contained: injects modal markup on load, wires up
   open/close handlers, exposes a focus-trap-friendly dialog.
   Provider buttons fire console events; wire to OAuth flows
   server-side as needed.
   ============================================================ */
(function () {
  'use strict';

  // Order: academic-first, dev-next, universal, ML, community, social
  var PROVIDERS = [
    {
      id: 'orcid',
      label: 'ORCID',
      icon: '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M12 0C5.372 0 0 5.372 0 12s5.372 12 12 12 12-5.372 12-12S18.628 0 12 0zM7.37 4.38c.526 0 .947.432.947.947 0 .525-.421.947-.947.947-.526 0-.947-.422-.947-.947 0-.516.421-.947.947-.947zm-.722 3.04h1.444v10.04H6.648V7.42zm3.563 0h3.9c3.71 0 5.343 2.653 5.343 5.025 0 2.578-2.015 5.025-5.325 5.025h-3.918V7.42zm1.444 1.303v7.444h2.297c3.272 0 4.022-2.484 4.022-3.722 0-2.016-1.284-3.722-4.097-3.722h-2.222z"/></svg>'
    },
    {
      id: 'github',
      label: 'GitHub',
      icon: '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M12 .297c-6.63 0-12 5.373-12 12 0 5.303 3.438 9.8 8.205 11.385.6.113.82-.258.82-.577 0-.285-.01-1.04-.015-2.04-3.338.724-4.042-1.61-4.042-1.61C4.422 18.07 3.633 17.7 3.633 17.7c-1.087-.744.084-.729.084-.729 1.205.084 1.838 1.236 1.838 1.236 1.07 1.835 2.809 1.305 3.495.998.108-.776.417-1.305.76-1.605-2.665-.305-5.467-1.334-5.467-5.932 0-1.31.465-2.38 1.235-3.22-.135-.303-.54-1.523.105-3.176 0 0 1.005-.322 3.3 1.23.96-.267 1.98-.399 3-.405 1.02.006 2.04.138 3 .405 2.28-1.552 3.285-1.23 3.285-1.23.645 1.653.24 2.873.12 3.176.765.84 1.23 1.91 1.23 3.22 0 4.61-2.805 5.625-5.475 5.92.42.36.81 1.096.81 2.22 0 1.606-.015 2.896-.015 3.286 0 .315.21.69.825.57C20.565 22.092 24 17.592 24 12.297c0-6.627-5.373-12-12-12"/></svg>'
    },
    {
      id: 'google',
      label: 'Google',
      icon: '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M12.48 10.92v3.28h7.84c-.24 1.84-.85 3.19-1.79 4.13-1.14 1.15-2.93 2.4-6.05 2.4-4.83 0-8.6-3.89-8.6-8.72s3.77-8.72 8.6-8.72c2.6 0 4.5 1.03 5.91 2.35l2.31-2.31C18.75 1.44 16.13 0 12.48 0 5.87 0 .31 5.39.31 12s5.56 12 12.17 12c3.57 0 6.27-1.17 8.37-3.36 2.16-2.16 2.84-5.21 2.84-7.67 0-.76-.05-1.47-.17-2.05h-12.96z"/></svg>'
    },
    {
      id: 'huggingface',
      label: 'Hugging Face',
      icon: '<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9.5" fill="currentColor"/><circle cx="9" cy="11" r="1.3" fill="#1a1a1a"/><circle cx="15" cy="11" r="1.3" fill="#1a1a1a"/><path d="M8 14.5c.8 1.8 2.3 2.8 4 2.8s3.2-1 4-2.8" stroke="#1a1a1a" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round" fill="none"/></svg>'
    },
    {
      id: 'discord',
      label: 'Discord',
      icon: '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M20.317 4.37a19.79 19.79 0 0 0-4.885-1.515.074.074 0 0 0-.079.037c-.21.375-.445.864-.608 1.25a18.27 18.27 0 0 0-5.487 0 12.64 12.64 0 0 0-.617-1.25.077.077 0 0 0-.079-.037A19.74 19.74 0 0 0 3.677 4.37a.07.07 0 0 0-.032.027C.533 9.046-.32 13.58.099 18.058a.082.082 0 0 0 .031.057 19.9 19.9 0 0 0 5.993 3.03.078.078 0 0 0 .084-.028 14.09 14.09 0 0 0 1.226-1.994.076.076 0 0 0-.041-.106 13.1 13.1 0 0 1-1.872-.892.077.077 0 0 1-.008-.128 10.2 10.2 0 0 0 .372-.292.074.074 0 0 1 .077-.01c3.928 1.793 8.18 1.793 12.062 0a.074.074 0 0 1 .078.01c.12.099.246.198.373.292a.077.077 0 0 1-.006.127 12.3 12.3 0 0 1-1.873.892.077.077 0 0 0-.041.107c.36.698.772 1.362 1.225 1.993a.076.076 0 0 0 .084.028 19.84 19.84 0 0 0 6.002-3.03.077.077 0 0 0 .032-.054c.5-5.177-.838-9.674-3.549-13.66a.06.06 0 0 0-.031-.03zM8.02 15.33c-1.182 0-2.156-1.085-2.156-2.419 0-1.333.955-2.419 2.157-2.419 1.21 0 2.176 1.095 2.157 2.42 0 1.333-.955 2.418-2.157 2.418zm7.974 0c-1.183 0-2.157-1.085-2.157-2.419 0-1.333.955-2.419 2.157-2.419 1.21 0 2.176 1.095 2.157 2.42 0 1.333-.946 2.418-2.157 2.418z"/></svg>'
    },
    {
      id: 'x',
      label: 'X',
      icon: '<svg viewBox="0 0 24 24" fill="currentColor"><path d="M18.244 2.25h3.308l-7.227 8.26 8.502 11.24H16.17l-5.214-6.817L4.99 21.75H1.68l7.73-8.835L1.254 2.25H8.08l4.713 6.231zm-1.161 17.52h1.833L7.084 4.126H5.117z"/></svg>'
    }
  ];

  var lastFocused = null;
  var modal = null;

  function buildModal() {
    if (modal) return modal;
    modal = document.createElement('div');
    modal.className = 'auth-modal';
    modal.id = 'authModal';
    modal.setAttribute('aria-hidden', 'true');

    var providersHtml = PROVIDERS.map(function (p) {
      return '' +
        '<button class="auth-provider" data-provider="' + p.id + '" type="button">' +
          '<span class="auth-icon auth-icon-' + p.id + '">' + p.icon + '</span>' +
          '<span class="auth-label">Continue with ' + p.label + '</span>' +
          '<span class="auth-chevron" aria-hidden="true">' +
            '<svg viewBox="0 0 16 16" fill="none"><path d="M6 4l4 4-4 4" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/></svg>' +
          '</span>' +
        '</button>';
    }).join('');

    modal.innerHTML =
      '<div class="auth-backdrop" data-close></div>' +
      '<div class="auth-card" role="dialog" aria-modal="true" aria-labelledby="authTitle">' +
        '<button class="auth-close" data-close aria-label="Close dialog" type="button">' +
          '<svg viewBox="0 0 16 16" fill="none">' +
            '<path d="M4 4l8 8M12 4l-8 8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>' +
          '</svg>' +
        '</button>' +
        '<div class="auth-header">' +
          '<img src="logo.png" alt="" class="auth-logo">' +
          '<h3 id="authTitle">Sign in to Signal Studio</h3>' +
          '<p>Publish workflows, sync your work, contribute to the library.</p>' +
        '</div>' +
        '<div class="auth-providers">' + providersHtml + '</div>' +
        '<div class="auth-footer">' +
          '<p>No account needed to use Signal Studio — it runs entirely on your machine. Sign in only to publish or sync.</p>' +
          '<p class="auth-terms">By continuing you agree to our <a href="#">terms</a> and <a href="#">privacy</a>.</p>' +
        '</div>' +
      '</div>';

    document.body.appendChild(modal);
    return modal;
  }

  function open() {
    var m = buildModal();
    lastFocused = document.activeElement;
    m.classList.add('open');
    m.setAttribute('aria-hidden', 'false');
    document.body.style.overflow = 'hidden';
    requestAnimationFrame(function () {
      var first = m.querySelector('.auth-provider');
      if (first) first.focus();
    });
  }

  function close() {
    if (!modal) return;
    modal.classList.remove('open');
    modal.setAttribute('aria-hidden', 'true');
    document.body.style.overflow = '';
    if (lastFocused && typeof lastFocused.focus === 'function') {
      lastFocused.focus();
    }
  }

  function trapFocus(e) {
    if (!modal || !modal.classList.contains('open')) return;
    if (e.key !== 'Tab') return;
    var focusables = modal.querySelectorAll(
      '.auth-provider, .auth-close, .auth-footer a'
    );
    if (!focusables.length) return;
    var first = focusables[0];
    var last = focusables[focusables.length - 1];
    if (e.shiftKey && document.activeElement === first) {
      e.preventDefault();
      last.focus();
    } else if (!e.shiftKey && document.activeElement === last) {
      e.preventDefault();
      first.focus();
    }
  }

  function setup() {
    buildModal();

    // Open triggers
    document.querySelectorAll('[data-open-auth]').forEach(function (btn) {
      btn.addEventListener('click', function (e) {
        e.preventDefault();
        open();
      });
    });

    // Close triggers (backdrop + X button)
    modal.addEventListener('click', function (e) {
      if (e.target.closest('[data-close]')) close();
    });

    // ESC + Tab focus trap
    document.addEventListener('keydown', function (e) {
      if (e.key === 'Escape' && modal.classList.contains('open')) close();
      trapFocus(e);
    });

    // Provider clicks → placeholder (wire to OAuth flow in production)
    modal.querySelectorAll('.auth-provider').forEach(function (btn) {
      btn.addEventListener('click', function () {
        var provider = btn.dataset.provider;
        // In production:
        //   window.location.href = '/auth/' + provider;
        // For now: log + close.
        console.log('[Signal Studio] sign-in →', provider);
        // Visual feedback while the real redirect would happen
        btn.style.opacity = '0.6';
        btn.disabled = true;
        var label = btn.querySelector('.auth-label');
        if (label) label.textContent = 'Redirecting to ' + provider + '…';
        setTimeout(function () {
          btn.style.opacity = '';
          btn.disabled = false;
          if (label) label.textContent = 'Continue with ' + PROVIDERS.find(function (p) { return p.id === provider; }).label;
        }, 1500);
      });
    });
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', setup);
  } else {
    setup();
  }

  // Expose minimal API for programmatic use
  window.SignalStudioAuth = { open: open, close: close };
})();

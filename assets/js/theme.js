/* ============================================================
   theme.js - the theme switcher

   The choice itself is applied by a small inline script in the
   <head>, before the first paint. This file only builds the
   button and handles the click, so it can load normally.

   Three states, in a cycle: system, light, dark. "System" is the
   default and the first position, because someone who has set
   their machine to dark at sunset expects the site to follow
   without being asked.
   ============================================================ */
(function () {
  'use strict';

  var KEY = 'ss-theme';
  // "system" d'abord : le site suit le reglage clair/sombre de l'ordinateur.
  var ORDER = ['system', 'light', 'dark'];

  function stored() {
    try { return localStorage.getItem(KEY) || 'system'; } catch (e) { return 'system'; }
  }

  function apply(mode, animate) {
    var root = document.documentElement;
    if (animate) {
      root.classList.add('theme-switching');
      setTimeout(function () { root.classList.remove('theme-switching'); }, 240);
    }
    // Toujours pose, y compris pour "system" : le CSS distingue les
    // trois etats, et l'absence d'attribut vaut clair.
    // Le CSS sombre est ecrit pour data-theme="dark". "system" est
    // donc resolu ici en clair ou sombre, et le choix garde a part.
    try { localStorage.setItem(KEY, mode); } catch (e) {}
    root.setAttribute('data-theme-pref', mode);
    root.setAttribute('data-theme', effective());
    label();
  }

  function effective() {
    var m = stored();
    if (m !== 'system') return m;
    return window.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light';
  }

  function label() {
    var btn = document.querySelector('.theme-btn');
    if (!btn) return;
    var m = stored();
    var next = effective() === 'dark' ? 'light' : 'dark';
    btn.setAttribute('aria-label',
      'Theme: ' + m + (m === 'system' ? ' (' + effective() + ')' : '') +
      '. Switch to ' + next + '.');
    btn.setAttribute('title', 'Theme: ' + m);
  }

  function build() {
    var btn = document.createElement('button');
    btn.className = 'theme-btn';
    btn.type = 'button';
    btn.innerHTML =
      '<svg class="icon-light" viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
        'stroke-width="2" stroke-linecap="round" aria-hidden="true">' +
        '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4' +
        'M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg>' +
      '<svg class="icon-dark" viewBox="0 0 24 24" fill="none" stroke="currentColor" ' +
        'stroke-width="2" stroke-linecap="round" aria-hidden="true">' +
        '<path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8Z"/></svg>';

    btn.addEventListener('click', function () {
      // Always flip what is on screen. A cycle through "system" first
      // looked like a dead button when the system was already light.
      var next = effective() === 'dark' ? 'light' : 'dark';
      apply(next, true);
      if (window.Toast) {
        window.Toast.info('Theme: ' + next +
          (next === 'system' ? ' (' + effective() + ')' : ''), { timeout: 1600 });
      }
    });

    var nav = document.querySelector('.site-header .hdr-inner, nav.topnav');
    if (!nav) return;
    var host = nav.querySelector('.hdr-right, .nav-right, .nav-actions') || nav;
    // Dans l'en-tete de la maquette : un bouton icone de 48 px, juste
    // avant celui du compte.
    btn.classList.add('icon-btn');
    var before = host.querySelector('[data-open-auth]') || host.querySelector('.nav-search-btn');
    if (before && before.hasAttribute('data-open-auth')) host.insertBefore(btn, before);
    else if (before) before.after(btn); else host.appendChild(btn);
    label();
  }

  // Le système change pendant que la page est ouverte (coucher de
  // soleil, réglage automatique) : on suit, sauf choix explicite.
  window.matchMedia('(prefers-color-scheme: dark)')
    .addEventListener('change', function () { if (stored() === 'system') { document.documentElement.setAttribute('data-theme', effective()); label(); } });

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', build);
  } else {
    build();
  }

  window.Theme = { set: function (m) { apply(m, true); }, get: stored, effective: effective };
})();

/* ============================================================
   onboarding.js - the start list

   Shown on the account page and the home page for someone who
   has not done these yet. Progress is local: this is a nudge,
   not a record we keep about people.

   It disappears on its own once complete, and can be dismissed
   at any point. A checklist you cannot get rid of is nagging.
   ============================================================ */
(function () {
  'use strict';

  var KEY = 'ss-start';
  var STEPS = [
    { id: 'install', title: 'Install Signal Studio',
      desc: 'Windows for now, macOS is coming. The installer is unsigned, so Windows shows a warning on first launch.',
      href: '/download/', cta: 'Download' },
    { id: 'data', title: 'Open a recording',
      desc: 'Your own, or one of the example datasets if you would rather try it before committing your data.',
      href: '/datasets/', cta: 'Example data' },
    { id: 'pipeline', title: 'Build your first pipeline',
      desc: 'Eight guided steps from an empty canvas to a filtered, epoched recording.',
      href: '/docs/first-pipeline/', cta: 'Walkthrough' },
    { id: 'gears', title: 'Open the gears view',
      desc: 'Click into a card to see what it actually does, with every value resolved. This is the part people find most useful.',
      href: '/docs/card-anatomy/', cta: 'Read' },
    { id: 'market', title: 'Install something from the marketplace',
      desc: 'Cards and extensions published by other people. Each one shows what it does before you install it.',
      href: '/extensions/', cta: 'Browse' },
    { id: 'account', title: 'Set up your profile',
      desc: 'Needed only if you want to publish or post. The software works without an account.',
      href: '/account/#profile', cta: 'Profile' },
    { id: 'feedback', title: 'Tell us what broke',
      desc: 'This is a beta and the single most useful thing you can do. Say which version, what you did, what you expected.',
      href: '/beta/', cta: 'How to report' },
  ];

  function load() {
    try { return JSON.parse(localStorage.getItem(KEY) || '{}'); } catch (e) { return {}; }
  }
  function save(state) {
    try { localStorage.setItem(KEY, JSON.stringify(state)); } catch (e) {}
  }

  function esc(s) {
    return String(s == null ? '' : s).replace(/&/g, '&amp;').replace(/</g, '&lt;');
  }

  function mount(host) {
    if (!host) return;
    var state = load();
    if (state.dismissed) { host.remove(); return; }

    function paint() {
      var done = STEPS.filter(function (s) { return state[s.id]; }).length;

      // Terminee : elle s'efface d'elle-meme plutot que de rester en
      // permanence avec toutes les cases cochees.
      if (done === STEPS.length) {
        host.innerHTML =
          '<div class="start-card"><div class="start-head">' +
            '<h3>You are set up.</h3>' +
            '<button class="start-dismiss" id="stHide">Hide this</button>' +
          '</div></div>';
        document.getElementById('stHide').addEventListener('click', function () {
          state.dismissed = 1; save(state); host.remove();
        });
        return;
      }

      host.innerHTML =
        '<div class="start-card">' +
          '<div class="start-head">' +
            '<h3>Getting started</h3>' +
            '<span class="start-progress">' + done + ' of ' + STEPS.length + '</span>' +
            '<button class="start-dismiss" id="stHide">Hide</button>' +
          '</div>' +
          '<div class="start-bar"><i style="width:' +
            Math.round(done / STEPS.length * 100) + '%"></i></div>' +
          STEPS.map(function (s, i) {
            return '<div class="start-step' + (state[s.id] ? ' done' : '') + '" data-id="' + s.id + '">' +
              '<button class="start-tick" aria-label="Mark done" data-tick="' + s.id + '">' +
                (state[s.id] ? '&check;' : (i + 1)) + '</button>' +
              '<div><div class="start-title">' + esc(s.title) + '</div>' +
                '<div class="start-desc">' + esc(s.desc) + '</div></div>' +
              '<a class="btn btn-secondary" href="' + s.href + '">' + esc(s.cta) + '</a>' +
            '</div>';
          }).join('') +
        '</div>';

      host.querySelectorAll('[data-tick]').forEach(function (b) {
        b.addEventListener('click', function () {
          var id = b.getAttribute('data-tick');
          state[id] = !state[id];
          save(state);
          paint();
          if (window.Toast && state[id]) {
            var left = STEPS.length - STEPS.filter(function (s) { return state[s.id]; }).length;
            window.Toast.ok(left ? left + ' left' : 'All done', { timeout: 1800 });
          }
        });
      });

      document.getElementById('stHide').addEventListener('click', function () {
        state.dismissed = 1; save(state); host.remove();
      });
    }

    paint();
  }

  // Marque automatiquement l'etape correspondant a la page visitee :
  // demander a quelqu'un de cocher qu'il a lu la page qu'il est en
  // train de lire est absurde.
  (function autoTick() {
    var state = load();
    var hit = STEPS.find(function (s) {
      return s.href !== '/' && location.pathname.indexOf(s.href.split('#')[0]) === 0;
    });
    if (hit && !state[hit.id] && !state.dismissed) {
      state[hit.id] = 1;
      save(state);
    }
  })();

  document.addEventListener('DOMContentLoaded', function () {
    mount(document.getElementById('startList'));
  });
  if (document.readyState !== 'loading') {
    mount(document.getElementById('startList'));
  }

  window.Onboarding = { mount: mount, reset: function () {
    try { localStorage.removeItem(KEY); } catch (e) {}
    location.reload();
  }};
})();

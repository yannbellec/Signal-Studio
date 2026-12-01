/* ============================================================
   a11y.js - ARIA and keyboard behaviour on composite widgets

   Tabs, accordions and the documentation rail were operable with
   a mouse and announced as nothing in particular. This gives each
   of them the roles, the states and the arrow-key behaviour that
   the WAI-ARIA authoring practices describe.

   Applied at runtime rather than baked into every page: the
   markup is generated in eight different places, and one script
   that finds the patterns is easier to keep correct than eight
   templates that must each remember.
   ============================================================ */
(function () {
  'use strict';

  var uid = 0;
  function nextId(prefix) { return prefix + '-' + (++uid); }

  /* ==========================================================
     ONGLETS
     ARIA pattern: tablist / tab / tabpanel, arrow keys to change
     tab, Home and End for the ends. Only one tab is
     in the tab order; the arrow keys do the rest, which
     avoids going through ten tabs to reach the
     content.
     ========================================================== */
  function tabs(listSelector, tabSelector, panelAttr) {
    document.querySelectorAll(listSelector).forEach(function (list) {
      var items = Array.prototype.slice.call(list.querySelectorAll(tabSelector));
      if (items.length < 2) return;
      if (list.getAttribute('role') === 'tablist') return;   // already done

      list.setAttribute('role', 'tablist');

      items.forEach(function (tab, i) {
        var key = tab.getAttribute(panelAttr);
        var panel = key
          ? document.querySelector('[' + panelAttr + '="' + key + '"]:not(' + tabSelector + ')')
          : null;

        var tabId = tab.id || nextId('tab');
        tab.id = tabId;
        tab.setAttribute('role', 'tab');
        var active = tab.classList.contains('active');
        tab.setAttribute('aria-selected', String(active));
        // Only one tab reachable with Tab; the arrow keys navigate.
        tab.setAttribute('tabindex', active ? '0' : '-1');

        if (panel) {
          var panelId = panel.id || nextId('panel');
          panel.id = panelId;
          panel.setAttribute('role', 'tabpanel');
          panel.setAttribute('aria-labelledby', tabId);
          panel.setAttribute('tabindex', '0');
          tab.setAttribute('aria-controls', panelId);
        }

        tab.addEventListener('keydown', function (e) {
          var to = null;
          if (e.key === 'ArrowRight' || e.key === 'ArrowDown') to = (i + 1) % items.length;
          else if (e.key === 'ArrowLeft' || e.key === 'ArrowUp') to = (i - 1 + items.length) % items.length;
          else if (e.key === 'Home') to = 0;
          else if (e.key === 'End') to = items.length - 1;
          if (to === null) return;
          e.preventDefault();
          items[to].click();
          items[to].focus();
        });

        tab.addEventListener('click', function () {
          items.forEach(function (t) {
            var on = t === tab;
            t.setAttribute('aria-selected', String(on));
            t.setAttribute('tabindex', on ? '0' : '-1');
          });
        });
      });
    });
  }

  /* ==========================================================
     ACCORDION
     The button carries aria-expanded; the panel is hidden from
     the accessibility tree when closed, otherwise a screen
     reader reads invisible content.
     ========================================================== */
  function accordion(itemSelector, buttonSelector, panelSelector, openClass) {
    document.querySelectorAll(itemSelector).forEach(function (item) {
      var btn = item.querySelector(buttonSelector);
      var panel = item.querySelector(panelSelector);
      if (!btn || !panel || btn.hasAttribute('aria-expanded')) return;

      var panelId = panel.id || nextId('acc-panel');
      var btnId = btn.id || nextId('acc-btn');
      panel.id = panelId; btn.id = btnId;

      // A clickable <div> is neither a button nor reachable with the
      // keyboard. It is given both.
      if (btn.tagName !== 'BUTTON') {
        btn.setAttribute('role', 'button');
        if (!btn.hasAttribute('tabindex')) btn.setAttribute('tabindex', '0');
      }

      function sync() {
        var open = item.classList.contains(openClass);
        btn.setAttribute('aria-expanded', String(open));
        panel.setAttribute('aria-hidden', String(!open));
        panel.setAttribute('role', 'region');
        panel.setAttribute('aria-labelledby', btnId);
      }
      sync();

      btn.addEventListener('click', function () { setTimeout(sync, 0); });
      btn.addEventListener('keydown', function (e) {
        if (e.key === 'Enter' || e.key === ' ') {
          e.preventDefault();
          btn.click();
          setTimeout(sync, 0);
        }
      });
    });
  }

  /* ==========================================================
     RAIL DE DOCUMENTATION
     A navigation, not a list of anonymous links. Collapsible
     groups are buttons with aria-expanded, and the current
     page carries aria-current.
     ========================================================== */
  function docRail() {
    var rail = document.getElementById('docRail');
    if (!rail || rail.getAttribute('role') === 'navigation') return;

    rail.setAttribute('role', 'navigation');
    rail.setAttribute('aria-label', 'Documentation');

    rail.querySelectorAll('.doc-group').forEach(function (g) {
      var head = g.querySelector('.doc-group-head');
      var body = g.querySelector('.doc-group-body');
      if (!head || !body) return;

      var bodyId = body.id || nextId('rail-group');
      body.id = bodyId;
      head.setAttribute('aria-controls', bodyId);
      head.setAttribute('aria-expanded', String(!g.classList.contains('collapsed')));

      head.addEventListener('click', function () {
        setTimeout(function () {
          var open = !g.classList.contains('collapsed');
          head.setAttribute('aria-expanded', String(open));
          body.setAttribute('aria-hidden', String(!open));
        }, 0);
      });
    });

    var active = rail.querySelector('a.active');
    if (!active) {
      // The hub has no active class: the link is found by
      // its address rather than leaving the navigation silent.
      active = rail.querySelector('a[href="' + location.pathname + '"]');
    }
    if (active) active.setAttribute('aria-current', 'page');

    // Up and down arrows in the rail, as in a real list.
    var links = Array.prototype.slice.call(rail.querySelectorAll('a'));
    links.forEach(function (a, i) {
      a.addEventListener('keydown', function (e) {
        if (e.key !== 'ArrowDown' && e.key !== 'ArrowUp') return;
        var visible = links.filter(function (l) { return l.offsetParent !== null; });
        var pos = visible.indexOf(a);
        if (pos === -1) return;
        e.preventDefault();
        var to = e.key === 'ArrowDown'
          ? (pos + 1) % visible.length
          : (pos - 1 + visible.length) % visible.length;
        visible[to].focus();
      });
    });
  }

  /* ==========================================================
     SOMMAIRE DE PAGE
     ========================================================== */
  function toc() {
    var el = document.getElementById('docToc');
    if (!el || el.getAttribute('role')) return;
    el.setAttribute('role', 'navigation');
    el.setAttribute('aria-label', 'On this page');
  }

  /* ==========================================================
     Everything that behaves like a button must be a button
     ========================================================== */
  function fakeButtons() {
    document.querySelectorAll('[onclick]').forEach(function (el) {
      if (el.tagName === 'BUTTON' || el.tagName === 'A') return;
      if (el.hasAttribute('role')) return;
      el.setAttribute('role', 'button');
      if (!el.hasAttribute('tabindex')) el.setAttribute('tabindex', '0');
      el.addEventListener('keydown', function (e) {
        if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); el.click(); }
      });
    });
  }

  /* ==========================================================
     Announcing content changes loaded asynchronously.
     Without this, a list that fills after a search is
     silent for a screen reader.
     ========================================================== */
  function liveRegions() {
    ['#mkRows', '#accBody', '#admList', '#docResults', '#arcList',
     '.forum-list', '#stBoard', '#pubList'].forEach(function (sel) {
      var el = document.querySelector(sel);
      if (el && !el.hasAttribute('aria-live')) {
        el.setAttribute('aria-live', 'polite');
        el.setAttribute('aria-busy', 'false');
      }
    });
  }

  function run() {
    tabs('.mk-tabs', '.mk-tab', 'data-panel');
    tabs('.acc-tabs', '.acc-tab', 'data-tab');
    tabs('.cite-tabs', '.cite-tab', 'data-c');
    tabs('.adm-tabs', '.adm-tab', 'data-state');
    tabs('.md-tabs', '.md-tab', 'data-t');
    tabs('.dl-channels', '.dl-channel', 'data-ch');

    accordion('.faq-item', '.faq-head', '.faq-body', 'open');
    accordion('.accordion-item', '.accordion-head', '.accordion-body', 'open');

    docRail();
    toc();
    fakeButtons();
    liveRegions();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', run);
  } else {
    run();
  }

  // Content loaded afterwards needs the same treatment.
  var pending = null;
  new MutationObserver(function () {
    clearTimeout(pending);
    pending = setTimeout(run, 200);
  }).observe(document.body, { childList: true, subtree: true });

  window.A11y = { run: run };
})();

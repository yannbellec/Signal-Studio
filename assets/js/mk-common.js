/* ============================================================
   mk-common.js - le socle partage par le marketplace.
   Charge avant marketplace-browse, publish, admin et account.
   ============================================================ */
window.MK = (function () {
  'use strict';

  function esc(s) {
    return String(s == null ? '' : s)
      .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;');
  }

  async function headers(extra) {
    var h = Object.assign({ 'content-type': 'application/json' }, extra || {});
    try {
      if (window.Clerk && window.Clerk.session) {
        var t = await window.Clerk.session.getToken();
        if (t) h.Authorization = 'Bearer ' + t;
      }
    } catch (e) {}
    return h;
  }

  async function api(path, opts) {
    opts = opts || {};
    var init = { method: opts.method || 'GET', headers: await headers(opts.headers) };
    if (opts.body !== undefined) init.body = JSON.stringify(opts.body);
    var r = await fetch('/api' + path, init);
    var data = null;
    try { data = await r.json(); } catch (e) {}
    if (!r.ok) {
      var e2 = new Error((data && data.error) || ('erreur ' + r.status));
      e2.status = r.status;
      throw e2;
    }
    return data;
  }

  function n(x) { return (x || 0).toLocaleString('fr-FR'); }

  function size(b) {
    if (!b) return '-';
    if (b < 1024) return b + ' o';
    if (b < 1048576) return Math.round(b / 1024) + ' Ko';
    return (b / 1048576).toFixed(1) + ' Mo';
  }

  function date(s) {
    if (!s) return '-';
    var d = new Date(String(s).replace(' ', 'T'));
    return isNaN(d) ? '-' : d.toLocaleDateString('fr-FR', { day: 'numeric', month: 'short', year: 'numeric' });
  }

  function stars(rating) {
    if (!rating) return '<span style="color:var(--ink-4)">☆☆☆☆☆</span>';
    var full = Math.round(rating);
    return '<span class="mk-stars">' + '★'.repeat(full) + '☆'.repeat(5 - full) + '</span>';
  }

  function icon(item, cls) {
    if (item.icon_url) {
      return '<div class="' + cls + '"><img src="' + esc(item.icon_url) + '" alt="" loading="lazy" /></div>';
    }
    return '<div class="' + cls + '"><span class="ph">' +
           esc((item.name || '?').slice(0, 1).toUpperCase()) + '</span></div>';
  }

  /* Markdown leger. Le texte vient d'un utilisateur, donc il est
     echappe d'abord et on ne rend que ce qu'on a decide de rendre. */
  function md(src) {
    var out = esc(src || '').split(/\n{2,}/).map(function (b) {
      b = b.trim();
      if (!b) return '';
      if (/^#{1,3} /.test(b)) return '<h2>' + b.replace(/^#{1,3} /, '') + '</h2>';
      if (/^[-*] /m.test(b)) {
        return '<ul>' + b.split('\n').filter(function (l) { return /^[-*] /.test(l.trim()); })
                .map(function (l) { return '<li>' + l.trim().slice(2) + '</li>'; }).join('') + '</ul>';
      }
      if (/^\d+\. /m.test(b)) {
        return '<ol>' + b.split('\n').filter(function (l) { return /^\d+\. /.test(l.trim()); })
                .map(function (l) { return '<li>' + l.trim().replace(/^\d+\. /, '') + '</li>'; }).join('') + '</ol>';
      }
      return '<p>' + b.replace(/\n/g, '<br />') + '</p>';
    }).join('');
    return out.replace(/`([^`]+)`/g, '<code>$1</code>')
              .replace(/\*\*([^*]+)\*\*/g, '<b>$1</b>')
              .replace(/\[([^\]]+)\]\((https?:\/\/[^)]+)\)/g, '<a class="link" href="$2" rel="noopener">$1</a>');
  }

  function user() {
    return (window.Clerk && window.Clerk.user) ? window.Clerk.user : null;
  }

  // Lance fn des que Clerk est pret. Si Clerk ne charge pas (bloqueur,
  // reseau, apercu *.pages.dev ou la cle de production est refusee),
  // fn part quand meme apres 3 s en visiteur deconnecte : la page
  // s'affiche au lieu de rester sur "Loading" pour toujours.
  function onClerk(fn) {
    var waited = 0, ranSignedOut = false;
    function ready() {
      if (window.Clerk && window.Clerk.loaded) { fn(); try { window.Clerk.addListener(fn); } catch (e) {} return; }
      waited += 120;
      if (waited >= 3000 && !ranSignedOut) { ranSignedOut = true; try { fn(); } catch (e) {} }
      if (waited < 30000) setTimeout(ready, 120);
    }
    ready();
  }

  function requireSignIn() {
    if (window.Clerk && window.Clerk.openSignIn) window.Clerk.openSignIn();
  }

  function slugify(s) {
    return String(s || '').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g, '')
      .replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 64);
  }

  /* Etiquette d'etat, la meme partout : marketplace, compte, admin. */
  function badge(approved) {
    if (approved === 1)  return '<span class="mk-verified" style="color:#2e7d32;border-color:rgba(46,125,50,.3);background:rgba(46,125,50,.07)">approuve</span>';
    if (approved === -1) return '<span class="mk-verified" style="color:#a3341f;border-color:#e8c4be;background:#fdf3f1">refuse</span>';
    return '<span class="mk-verified" style="color:#7a5c14;border-color:#e8d5a3;background:#fdf6e3">en attente</span>';
  }

  return { esc: esc, api: api, headers: headers, n: n, size: size, date: date,
           stars: stars, icon: icon, md: md, user: user, onClerk: onClerk,
           requireSignIn: requireSignIn, slugify: slugify, badge: badge };
})();

/* ============================================================
   releases.js - one source of truth for "what is the current
   build and where do I get it".

   Resolution order:
     1. /api/release/latest   - Cloudflare Pages Function. Proxies
                                and caches the GitHub release feed,
                                so the browser never hits GitHub's
                                unauthenticated rate limit and the
                                page keeps working if GitHub is slow.
     2. /releases.json        - a static file committed to this repo.
                                Written by the release workflow. The
                                site is still correct with no API at all.

   The same JSON is what the desktop application reads to decide
   whether an update exists, so the site and the app can never
   disagree about which version is current.
   ============================================================ */
(function () {
  'use strict';

  // Pendant la beta publique, c'est la pre-release qui fait foi.
  var API      = '/api/release/latest?channel=beta';
  var FALLBACK = '/releases.json';

  /* ---- platform detection ---------------------------------- */
  function detectPlatform() {
    var ua = navigator.userAgent;
    var p  = (navigator.userAgentData && navigator.userAgentData.platform) || navigator.platform || '';
    var s  = (p + ' ' + ua).toLowerCase();

    if (/win/.test(s))                       return { id: 'windows', label: 'for Windows' };
    if (/mac|darwin/.test(s)) {
      // Apple Silicon reports as Intel in the UA string; the GPU
      // renderer string is the only reliable hint from a browser.
      var arch = 'universal';
      try {
        var gl  = document.createElement('canvas').getContext('webgl');
        var dbg = gl && gl.getExtension('WEBGL_debug_renderer_info');
        var r   = dbg ? String(gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL)) : '';
        if (/apple\s*m\d/i.test(r)) arch = 'arm64';
      } catch (e) { /* ignore: universal build works either way */ }
      return { id: 'macos', label: 'for macOS', arch: arch };
    }
    if (/linux|x11/.test(s) && !/android/.test(s)) return { id: 'linux', label: 'for Linux' };
    return { id: null, label: 'for your OS' };
  }

  var PLATFORM = detectPlatform();

  /* ---- fetch ----------------------------------------------- */
  function getJSON(url) {
    return fetch(url, { headers: { accept: 'application/json' } })
      .then(function (r) {
        if (!r.ok) throw new Error(url + ' -> ' + r.status);
        return r.json();
      });
  }

  // Tant qu'aucune beta n'est publiee, le canal beta repond 404 :
  // on prend alors la version stable, puis le fichier statique.
  var STABLE = '/api/release/latest?channel=stable';
  function load() {
    return getJSON(API)
      .catch(function () { return getJSON(STABLE); })
      .catch(function () { return getJSON(FALLBACK); });
  }

  /* ---- rendering ------------------------------------------- */
  function fmtSize(b) {
    if (!b && b !== 0) return '';
    if (b < 1048576) return Math.round(b / 1024) + ' KB';
    return (b / 1048576).toFixed(0) + ' MB';
  }

  function fmtDate(iso) {
    if (!iso) return '';
    var d = new Date(iso);
    if (isNaN(d)) return '';
    return d.toLocaleDateString(undefined, { year: 'numeric', month: 'short', day: 'numeric' });
  }

  function assetFor(rel, platformId) {
    var list = (rel && rel.assets) || [];
    for (var i = 0; i < list.length; i++) {
      if (list[i].platform === platformId) return list[i];
    }
    return null;
  }

  function apply(rel) {
    var version = rel.version || rel.tag || '';

    document.querySelectorAll('[data-release-version]').forEach(function (el) {
      el.textContent = version;
    });
    document.querySelectorAll('[data-app-version]').forEach(function (el) {
      el.textContent = version;
    });
    document.querySelectorAll('[data-release-date]').forEach(function (el) {
      el.textContent = fmtDate(rel.published_at);
    });
    /* Pendant la beta, la version courante est une pre-release GitHub.
       On l'affiche telle quelle plutot que de faire semblant. */
    document.querySelectorAll('[data-release-channel]').forEach(function (el) {
      el.textContent = rel.channel === 'beta' ? 'beta' : 'stable';
    });

    /* the hero button points straight at the right file */
    var mine = PLATFORM.id ? assetFor(rel, PLATFORM.id) : null;
    document.querySelectorAll('[data-dl-platform]').forEach(function (el) {
      el.textContent = PLATFORM.label;
    });
    if (mine && mine.url) {
      document.querySelectorAll('[data-dl-primary]').forEach(function (el) {
        el.setAttribute('href', mine.url);
        el.setAttribute('download', '');
      });
    }

    /* per-platform panes */
    document.querySelectorAll('[data-platform]').forEach(function (card) {
      var id = card.getAttribute('data-platform');
      var a  = assetFor(rel, id);
      var meta = card.querySelector('[data-asset-meta]');
      var link = card.querySelector('[data-asset-link]');

      if (!a) {
        if (meta) meta.textContent = 'not published for this release';
        return;
      }
      if (meta) {
        meta.textContent = [version, a.arch, fmtSize(a.size)].filter(Boolean).join(' / ');
      }
      if (link && a.url) {
        link.setAttribute('href', a.url);
        link.setAttribute('download', '');
        if (a.ext) { var sp = link.querySelector('span'); (sp || link).textContent = 'Download ' + a.ext; }
      }
      if (PLATFORM.id === id) card.setAttribute('data-detected', 'true');
    });

    /* checksums, when the page asks for them */
    document.querySelectorAll('[data-checksums]').forEach(function (box) {
      var rows = (rel.assets || []).map(function (a) {
        return '<tr><td><code>' + (a.name || '') + '</code></td>' +
               '<td class="metric">' + (a.sha256 || '-') + '</td></tr>';
      }).join('');
      box.innerHTML = '<table class="spec"><thead><tr><th>File</th><th>SHA-256</th></tr></thead><tbody>' +
                      rows + '</tbody></table>';
    });

    document.dispatchEvent(new CustomEvent('ss:release', { detail: rel }));
  }

  function fail(err) {
    document.querySelectorAll('[data-asset-meta]').forEach(function (el) {
      el.textContent = 'release feed unreachable';
    });
    document.dispatchEvent(new CustomEvent('ss:release-error', { detail: err }));
  }

  window.SignalStudioReleases = { platform: PLATFORM, load: load };

  load().then(apply).catch(fail);
})();

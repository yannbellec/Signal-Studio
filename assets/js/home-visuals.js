/* ==========================================================
   home-visuals.js - zones visuelles et onglets de code de l'accueil

   Dessine deux illustrations en SVG tant qu'il n'y a pas de vraie
   capture : la fenetre de l'application et un spectre avant/apres
   filtre. Pour mettre une capture, mets une <img> dans la <figure>
   data-visual : ce script ne touche pas une figure deja remplie.
   ========================================================== */
(function () {
  function trace(seed, w, h, amp, f, spike) {
    var x = seed * 9301 + 49297, pts = [], a = 0;
    function rnd() { x = (x * 9301 + 49297) % 233280; return x / 233280; }
    for (var i = 0; i <= w; i += 2) {
      a = a * 0.86 + (rnd() - 0.5) * amp;
      var y = h / 2 + a + Math.sin(i / f + seed) * amp * 0.35;
      if (spike && Math.abs(i - spike) < 6) y -= (6 - Math.abs(i - spike)) * amp * 0.9;
      pts.push(i + ',' + y.toFixed(1));
    }
    return pts.join(' ');
  }

  function appShot() {
    var nodes = [
      ['Load EDF', 'sub-01 · 112 ch', 14, 40], ['Notch', '60 Hz + harmonics', 14, 190],
      ['Band Pass', '1 – 40 Hz · FIR', 176, 110], ['Epoch', '−0.1 – 0.5 s', 176, 250], ['N1 N2 Peaks', '2 windows', 338, 180]
    ];
    var W = 140, H = 62, g = '';
    [[0, 1], [1, 2], [2, 3], [3, 4]].forEach(function (w) {
      var A = nodes[w[0]], B = nodes[w[1]];
      var x1 = A[2] + W, y1 = A[3] + H / 2, x2 = B[2], y2 = B[3] + H / 2, mx = (x1 + x2) / 2;
      g += '<path d="M' + x1 + ' ' + y1 + ' C' + mx + ' ' + y1 + ', ' + mx + ' ' + y2 + ', ' + x2 + ' ' + y2 + '" class="sv-wire"/>';
    });
    nodes.forEach(function (n, i) {
      var sel = i === 2;
      g += '<g transform="translate(' + n[2] + ' ' + n[3] + ')"><rect width="' + W + '" height="' + H + '" class="sv-node' + (sel ? ' sv-sel' : '') + '"/>' +
        '<rect width="' + W + '" height="20" class="sv-nodehead' + (sel ? ' sv-selhead' : '') + '"/>' +
        '<text x="10" y="14" class="sv-t1">' + n[0] + '</text><text x="10" y="44" class="sv-t2">' + n[1] + '</text>' +
        '<circle cx="0" cy="' + H / 2 + '" r="4" class="sv-port"/><circle cx="' + W + '" cy="' + H / 2 + '" r="4" class="sv-port"/></g>';
    });
    var tr = '';
    for (var c = 0; c < 8; c++) {
      tr += '<polyline points="' + trace(c + 3, 300, 34, 7, 9 + c, c % 3 === 0 ? 120 : 0) + '" transform="translate(690 ' + (78 + c * 34) + ')" class="sv-trace' + (c === 3 ? ' sv-trace-hi' : '') + '"/>' +
        '<text x="676" y="' + (98 + c * 34) + '" class="sv-ch" text-anchor="end">LA' + (c + 1) + '</text>';
    }
    var pal = ['Load EDF', 'Notch', 'Band Pass', 'High Pass', 'Bipolar Ref.', 'CAR', 'Epoch', 'Morse TF', 'N1 N2 Peaks', 'FDR'];
    var side = pal.map(function (p, i) { return '<text x="18" y="' + (92 + i * 26) + '" class="sv-side' + (i === 2 ? ' sv-side-on' : '') + '">' + p + '</text>'; }).join('');
    return '<svg class="hm-svg" viewBox="0 0 1040 420" role="img" aria-label="Signal Studio: a pipeline from an EDF recording to N1 and N2 peaks, with the band-passed traces shown live">' +
      '<rect width="1040" height="420" class="sv-bg"/>' +
      '<rect width="1040" height="34" class="sv-bar"/><text x="18" y="22" class="sv-title">Signal Studio — ccep_soz.ssp</text>' +
      '<rect y="34" width="150" height="362" class="sv-panel"/><text x="18" y="60" class="sv-label">CARDS</text>' + side +
      '<g transform="translate(160 40)">' + g + '</g>' +
      '<rect x="650" y="34" width="390" height="362" class="sv-panel"/><text x="670" y="60" class="sv-label">BAND PASS · OUTPUT</text>' + tr +
      '<line x1="810" x2="810" y1="70" y2="350" class="sv-cursor"/><text x="814" y="368" class="sv-t2">t = 24 ms</text>' +
      '<rect y="396" width="1040" height="24" class="sv-status"/><text x="18" y="412" class="sv-st">5 cards · ran in 1.8 s · validated against MNE</text></svg>';
  }

  function psdShot() {
    function pts(fn) { var s = []; for (var i = 0; i <= 100; i++) s.push((20 + i * 4.4).toFixed(1) + ',' + fn(i).toFixed(1)); return s.join(' '); }
    function raw(i) { return 52 + i * 1.15 + Math.sin(i * 1.7) * 3 - (i === 60 ? 70 : Math.abs(i - 60) === 1 ? 30 : 0); }
    function filt(i) { return i >= 1 && i <= 40 ? raw(i) : Math.min(raw(i) + 62 + (i > 40 ? (i - 40) * 0.3 : 0), 196); }
    var ticks = [0, 10, 20, 40, 60, 80, 100].map(function (f) {
      return '<line x1="' + (20 + f * 4.4) + '" x2="' + (20 + f * 4.4) + '" y1="30" y2="200" class="sv-grid"/><text x="' + (20 + f * 4.4) + '" y="216" text-anchor="middle" class="sv-t2">' + f + '</text>';
    }).join('');
    return '<svg class="hm-svg" viewBox="0 0 480 240" role="img" aria-label="Power spectrum before and after the band-pass filter: the 60 Hz line and everything outside 1 to 40 Hz is attenuated">' +
      '<rect width="480" height="240" class="sv-bg"/>' + ticks +
      '<text x="250" y="234" text-anchor="middle" class="sv-t2">frequency (Hz)</text>' +
      '<rect x="20" y="30" width="176" height="170" class="sv-band"/>' +
      '<polyline points="' + pts(raw) + '" class="sv-trace"/><polyline points="' + pts(filt) + '" class="sv-trace sv-trace-hi"/>' +
      '<text x="26" y="24" class="sv-label">PASSBAND 1 – 40 Hz</text>' +
      '<text x="330" y="44" class="sv-t2">— before</text><text x="330" y="62" class="sv-t2 sv-hi">— after</text></svg>';
  }

  var draw = { app: appShot, psd: psdShot };
  document.querySelectorAll('[data-visual]').forEach(function (fig) {
    if (fig.children.length) return;
    var fn = draw[fig.getAttribute('data-visual')];
    if (fn) fig.innerHTML = fn();
  });

  /* onglets de code : clic et fleches gauche/droite */
  var tabs = Array.prototype.slice.call(document.querySelectorAll('.hm-code-tabs [role="tab"]'));
  function select(t) {
    tabs.forEach(function (x) {
      var on = x === t;
      x.setAttribute('aria-selected', on ? 'true' : 'false');
      x.tabIndex = on ? 0 : -1;
      var panel = document.getElementById(x.getAttribute('aria-controls'));
      if (panel) panel.hidden = !on;
    });
  }
  tabs.forEach(function (t, i) {
    t.addEventListener('click', function () { select(t); });
    t.addEventListener('keydown', function (e) {
      if (e.key !== 'ArrowRight' && e.key !== 'ArrowLeft') return;
      var n = tabs[(i + (e.key === 'ArrowRight' ? 1 : tabs.length - 1)) % tabs.length];
      select(n); n.focus();
    });
  });
})();

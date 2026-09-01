/* ============================================================
   hero-signal.js — the one orchestrated moment on the site.

   Draws a short stretch of multichannel signal into the hero
   pane, once, on load. It is not a loop and it is not
   decorative: it uses the palette's data colour and the same
   event-marker convention the application uses (a vertical
   trace-coloured line at t = 0).

   Falls back silently if the canvas is absent, and does
   nothing at all under prefers-reduced-motion beyond painting
   the final frame.
   ============================================================ */
(function () {
  'use strict';

  // id propre : le hero d'origine utilise deja #signalCanvas pour sa
  // propre couche, et getElementById aurait rendu dans celle-la.
  var c = document.getElementById('appSignalCanvas');
  if (!c) return;

  var REDUCE = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  var ctx = c.getContext('2d', { alpha: true });
  if (!ctx) return;

  var PIGMENT = '#1d4ed8';
  var TRACE   = '#c0392b';

  var w = 0, h = 0, dpr = 1;
  var CHANNELS = 7;
  var series = [];

  function seedSeries(width) {
    series = [];
    var n = Math.max(220, Math.round(width / 2));
    for (var ch = 0; ch < CHANNELS; ch++) {
      var pts = new Float32Array(n);
      var p1 = Math.random() * 6.28, p2 = Math.random() * 6.28, p3 = Math.random() * 6.28;
      var last = 0;
      for (var i = 0; i < n; i++) {
        var t = i / 26;
        // a plausible-looking mixture, not real data: slow rhythm,
        // an alpha-ish component, and a little bounded noise
        var v = Math.sin(t * 0.9 + p1) * 0.42
              + Math.sin(t * 3.1 + p2) * 0.20
              + Math.sin(t * 7.7 + p3) * 0.08;
        last = last * 0.72 + (Math.random() - 0.5) * 0.09;
        pts[i] = v + last;
      }
      series.push(pts);
    }
  }

  function resize() {
    var r = c.getBoundingClientRect();
    if (!r.width || !r.height) return false;
    dpr = Math.min(window.devicePixelRatio || 1, 2);
    w = r.width; h = r.height;
    c.width = Math.round(w * dpr);
    c.height = Math.round(h * dpr);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    if (!series.length) seedSeries(w);
    return true;
  }

  function paint(progress) {
    ctx.clearRect(0, 0, w, h);

    var padX = 26, padY = 26;
    var innerW = w - padX * 2;
    var lane = (h - padY * 2) / CHANNELS;
    var amp = lane * 0.40;
    var markX = padX + innerW * 0.52;

    // event marker, drawn first so traces sit on top
    if (progress > 0.5) {
      ctx.globalAlpha = Math.min(1, (progress - 0.5) * 4) * 0.85;
      ctx.strokeStyle = TRACE;
      ctx.lineWidth = 1.4;
      ctx.beginPath();
      ctx.moveTo(markX, padY * 0.5);
      ctx.lineTo(markX, h - padY * 0.5);
      ctx.stroke();
      ctx.globalAlpha = 1;
    }

    ctx.lineWidth = 1.5;
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';

    for (var ch = 0; ch < CHANNELS; ch++) {
      var pts = series[ch];
      if (!pts) continue;
      var y0 = padY + lane * (ch + 0.5);
      var n = pts.length;
      var upTo = Math.max(2, Math.floor(n * progress));

      ctx.strokeStyle = PIGMENT;
      ctx.globalAlpha = 0.62 + 0.24 * (CHANNELS - ch) / CHANNELS;
      ctx.beginPath();
      for (var i = 0; i < upTo; i++) {
        var x = padX + (i / (n - 1)) * innerW;
        // a small deflection just after the marker, as a response would be
        var respo = 0;
        if (x > markX) {
          var d = (x - markX) / (innerW * 0.16);
          respo = Math.exp(-d * d * 0.55) * (1.35 - ch * 0.17) * Math.sin(d * 2.4);
        }
        var y = y0 - (pts[i] + respo) * amp;
        if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }
    ctx.globalAlpha = 1;
  }

  function start() {
    if (!resize()) { requestAnimationFrame(start); return; }
    if (REDUCE) { paint(1); return; }
    var t0 = performance.now(), DUR = 1500;
    (function step(now) {
      var p = Math.min((now - t0) / DUR, 1);
      paint(1 - Math.pow(1 - p, 3));
      if (p < 1) requestAnimationFrame(step);
    })(t0);
  }

  var ro = null;
  if (window.ResizeObserver) {
    ro = new ResizeObserver(function () { if (resize()) paint(1); });
    ro.observe(c);
  }
  window.addEventListener('resize', function () { if (resize()) paint(1); }, { passive: true });

  if (document.readyState === 'complete') start();
  else window.addEventListener('load', start, { once: true });
})();

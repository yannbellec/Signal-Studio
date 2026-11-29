/* Small tools inside the documentation pages. Plain DOM, no library.
   Each box is <div class="doc-tool-box" data-tool="name">. */
(function () {
  "use strict";

  function el(tag, attrs, html) {
    var e = document.createElement(tag);
    if (attrs) for (var k in attrs) e.setAttribute(k, attrs[k]);
    if (html != null) e.innerHTML = html;
    return e;
  }
  function num(v, d) { var n = parseFloat(v); return isFinite(n) ? n : d; }
  function fmt(n, d) { return (Math.round(n * Math.pow(10, d)) / Math.pow(10, d)).toString(); }

  // ------------------------------------------------------------------ filter
  var BANDS = [["delta", 1, 4], ["theta", 4, 8], ["alpha", 8, 13], ["beta", 13, 30], ["gamma", 30, 45]];
  function filterTool(box) {
    box.innerHTML =
      '<h4>What does my filter keep?</h4>' +
      '<label>High pass <input type="range" min="0" max="10" step="0.1" value="0.5" data-k="hp"> <span data-v="hp"></span> Hz</label>' +
      '<label>Low pass <input type="range" min="5" max="70" step="1" value="40" data-k="lp"> <span data-v="lp"></span> Hz</label>' +
      '<label><input type="checkbox" data-k="notch"> Notch at <select data-k="nf"><option>50</option><option>60</option></select> Hz</label>' +
      '<svg viewBox="0 0 560 124" aria-label="Frequency axis with the kept band"></svg><div class="out"></div>';
    var svg = box.querySelector("svg"), out = box.querySelector(".out");
    var X = function (f) { return 16 + f * 7.6; };
    function draw() {
      var hp = num(box.querySelector('[data-k=hp]').value, 0), lp = num(box.querySelector('[data-k=lp]').value, 40);
      var notch = box.querySelector('[data-k=notch]').checked, nf = num(box.querySelector('[data-k=nf]').value, 50);
      box.querySelector('[data-v=hp]').textContent = fmt(hp, 1);
      box.querySelector('[data-v=lp]').textContent = fmt(lp, 0);
      var s = "";
      BANDS.forEach(function (b) {
        s += '<rect x="' + X(b[1]) + '" y="58" width="' + (X(b[2]) - X(b[1])) + '" height="22" fill="var(--bg-card)" stroke="var(--line)"/>' +
             '<text x="' + (X(b[1]) + 2) + '" y="73" font-size="11" fill="var(--ink-3)">' + b[0] + '</text>';
      });
      var a = Math.min(hp, lp), z = Math.max(hp, lp);
      s += '<rect x="' + X(a) + '" y="22" width="' + Math.max(1, X(z) - X(a)) + '" height="30" fill="var(--blue-soft)" stroke="var(--blue)"/>' +
           '<text x="' + (X(a) + 4) + '" y="41" font-size="11" fill="var(--ink)">kept</text>';
      if (notch) s += '<path d="M' + X(nf) + ' 16 V86" stroke="var(--ink-2)" stroke-dasharray="3 2"/><text x="' + (X(nf) - 18) + '" y="12" font-size="11" fill="var(--ink-3)">notch</text>';
      s += '<path d="M16 86 H550" stroke="var(--line-2)"/>';
      [0, 10, 20, 30, 40, 50, 60, 70].forEach(function (f) {
        s += '<path d="M' + X(f) + ' 86 V91" stroke="var(--line-2)"/><text x="' + (X(f) - 6) + '" y="104" font-size="11" fill="var(--ink-3)">' + f + '</text>';
      });
      s += '<text x="230" y="120" font-size="11" fill="var(--ink-3)">frequency (Hz)</text>';
      svg.innerHTML = s;
      var msg = [];
      if (hp >= lp) msg.push('<span class="warn">The high pass is above the low pass: nothing is left.</span>');
      else msg.push("You keep " + fmt(hp, 1) + " to " + fmt(lp, 0) + " Hz.");
      if (hp > 0.5) msg.push('<span class="warn">Above 0.5 Hz, slow ERPs like the P3 can get smaller. Fine for ICA or rhythms.</span>');
      if (hp > 0 && hp <= 0.1) msg.push('<span class="ok">Good for ERPs.</span>');
      if (notch && nf < lp) msg.push("The notch removes " + nf + " Hz inside the band you keep.");
      if (notch && nf >= lp) msg.push('<span class="ok">Your low pass already removes ' + nf + ' Hz. You may not need the notch.</span>');
      if (!notch && lp > 48) msg.push('<span class="warn">Your band includes 50 Hz. If you see line noise, add a notch.</span>');
      out.innerHTML = msg.join("<br>");
    }
    box.addEventListener("input", draw); box.addEventListener("change", draw); draw();
  }

  // ------------------------------------------------------------------ epoch
  function epochTool(box) {
    box.innerHTML =
      '<h4>My epochs</h4>' +
      '<label>Sample rate <input type="number" value="250" data-k="sr"> Hz</label>' +
      '<label>tmin <input type="number" step="0.05" value="-0.2" data-k="t0"> s</label>' +
      '<label>tmax <input type="number" step="0.05" value="0.8" data-k="t1"> s</label><br>' +
      '<label>Baseline from <input type="number" step="0.05" value="-0.2" data-k="b0"> s</label>' +
      '<label>to <input type="number" step="0.05" value="0" data-k="b1"> s</label>' +
      '<label>Events <input type="number" value="120" data-k="n"></label><div class="out"></div>';
    var out = box.querySelector(".out");
    function v(k, d) { return num(box.querySelector("[data-k=" + k + "]").value, d); }
    function go() {
      var sr = v("sr", 250), t0 = v("t0", -0.2), t1 = v("t1", 0.8), b0 = v("b0", -0.2), b1 = v("b1", 0), n = v("n", 0);
      var m = [];
      if (t1 <= t0) { out.innerHTML = '<span class="warn">tmax must be after tmin.</span>'; return; }
      var len = t1 - t0, samples = Math.round(len * sr) + 1;
      m.push("Each epoch lasts " + fmt(len * 1000, 0) + " ms, that is " + samples + " samples.");
      if (n > 0) m.push(n + " epochs = " + fmt(n * len / 60, 1) + " minutes of data, before rejection.");
      if (b0 < t0 || b1 > t1) m.push('<span class="warn">The baseline goes outside the epoch. Keep it between tmin and tmax.</span>');
      else if (b1 > 0) m.push('<span class="warn">The baseline goes after the event. Usually it ends at 0.</span>');
      else if (b1 - b0 < 0.05) m.push('<span class="warn">This baseline is very short, it will be noisy.</span>');
      else m.push('<span class="ok">The baseline is fine: ' + fmt((b1 - b0) * 1000, 0) + ' ms before the event.</span>');
      if (t0 > -0.1) m.push("Tip: keep at least 100 to 200 ms before the event, for the baseline.");
      out.innerHTML = m.join("<br>");
    }
    box.addEventListener("input", go); go();
  }

  // ------------------------------------------------------------------ resample
  function resampleTool(box) {
    box.innerHTML =
      '<h4>Is my new sample rate safe?</h4>' +
      '<label>Now <input type="number" value="1000" data-k="a"> Hz</label>' +
      '<label>New rate <input type="number" value="250" data-k="b"> Hz</label>' +
      '<label>Highest frequency I study <input type="number" value="40" data-k="f"> Hz</label><div class="out"></div>';
    var out = box.querySelector(".out");
    function v(k, d) { return num(box.querySelector("[data-k=" + k + "]").value, d); }
    function go() {
      var a = v("a", 1000), b = v("b", 250), f = v("f", 40), m = [];
      var nyq = b / 2;
      m.push("At " + b + " Hz you can see frequencies up to " + fmt(nyq, 1) + " Hz (half the rate).");
      if (b > a) m.push('<span class="warn">The new rate is higher than the old one. That adds no information.</span>');
      if (f >= nyq) m.push('<span class="warn">Too low: your ' + f + ' Hz would be lost or folded back. Use at least ' + Math.ceil(f * 3) + ' Hz.</span>');
      else if (b < f * 3) m.push('<span class="warn">It works, but a rate of at least 3 times ' + f + ' Hz (' + Math.ceil(f * 3) + ' Hz) is safer.</span>');
      else m.push('<span class="ok">Safe. The data will be ' + fmt(a / b, 1) + ' times smaller.</span>');
      out.innerHTML = m.join("<br>");
    }
    box.addEventListener("input", go); go();
  }

  // ------------------------------------------------------------------ run order
  var RUN = [
    ["Read Events", 1, "e"], ["Event Mapper", 1, "e"], ["High Pass", 2, "n"], ["Notch", 2, "n"], ["Low Pass", 2, "n"],
    ["CAR", 2, "n"], ["ICA", 2, "n"], ["Resample", 3, "p"], ["Drop Channels", 3, "p"], ["Re-reference", 3, "p"],
    ["Epoching", 3, "p"], ["AutoReject", 3, "p"], ["Averaging", 3, "p"], ["PSD Welch", 3, "p"],
    ["Feature Extractor", 4, "m"], ["Model Fit", 4, "m"], ["Topo Monitor", 5, "v"], ["Plot Line", 5, "v"]
  ];
  var STEP = { 1: "events", 2: "native", 3: "Python", 4: "models", 5: "monitors" };
  function runTool(box) {
    var list = RUN.map(function (r, i) { return '<label><input type="checkbox" data-i="' + i + '"> ' + r[0] + '</label>'; }).join("");
    box.innerHTML = '<h4>Tick cards in the order you would place them</h4><div class="ro-list">' + list + '</div>' +
      '<div class="out"></div><ol class="ro-out"></ol>';
    var picked = [];
    var out = box.querySelector(".out"), ol = box.querySelector(".ro-out");
    box.addEventListener("change", function (e) {
      var i = +e.target.getAttribute("data-i");
      if (e.target.checked) picked.push(i); else picked = picked.filter(function (x) { return x !== i; });
      var sorted = picked.slice().sort(function (a, b) { return RUN[a][1] - RUN[b][1] || picked.indexOf(a) - picked.indexOf(b); });
      ol.innerHTML = sorted.map(function (i) { return "<li>" + RUN[i][0] + '<span class="ro-step">step ' + RUN[i][1] + ", " + STEP[RUN[i][1]] + "</span></li>"; }).join("");
      var bad = [], seenPy = null;
      picked.forEach(function (i) {
        if (RUN[i][2] === "p" && seenPy === null) seenPy = RUN[i][0];
        if (RUN[i][2] === "n" && seenPy) bad.push(RUN[i][0] + " is placed after " + seenPy);
      });
      out.innerHTML = !picked.length ? "" : (bad.length
        ? '<span class="warn">' + bad.join(". ") + '. Move it before the Python cards, or it may be skipped.</span>'
        : '<span class="ok">This order is fine. The app runs them like this:</span>');
    });
  }

  // ------------------------------------------------------------------ card finder
  function finder(box) {
    var input = box.querySelector(".doc-finder-input"), chips = box.querySelectorAll(".doc-chip");
    var table = document.querySelector(".doc-card-table"), count = box.querySelector(".doc-finder-count");
    if (!table) return;
    var rows = table.querySelectorAll("tr[data-family]"), fam = "";
    function go() {
      var words = (input.value || "").toLowerCase().split(/\s+/).filter(Boolean), shown = 0;
      rows.forEach(function (r) {
        var t = r.getAttribute("data-text"), ok = (!fam || r.getAttribute("data-family") === fam) &&
          words.every(function (w) { return t.indexOf(w) >= 0; });
        r.hidden = !ok; if (ok) shown++;
      });
      count.textContent = shown + " of " + rows.length + " cards";
    }
    chips.forEach(function (c) {
      c.addEventListener("click", function () {
        chips.forEach(function (x) { x.classList.remove("on"); }); c.classList.add("on");
        fam = c.getAttribute("data-family") || ""; go();
      });
    });
    input.addEventListener("input", go); go();
  }

  var TOOLS = { filter: filterTool, epoch: epochTool, resample: resampleTool, "run-order": runTool };
  function boot() {
    document.querySelectorAll(".doc-tool-box[data-tool]").forEach(function (b) {
      var f = TOOLS[b.getAttribute("data-tool")]; if (f) try { f(b); } catch (e) { /* a broken tool must not break the page */ }
    });
    document.querySelectorAll('.doc-finder[data-tool="card-finder"]').forEach(finder);
  }
  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", boot); else boot();
})();

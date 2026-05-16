(function () {
  const root = document.getElementById("magic-knob-root");
  if (!root) return;
  const inner = root.querySelector(".inner");
  const range = root.querySelector('input[type="range"]');
  const output = root.querySelector("output[data-value]");
  const svg = root.querySelector(".magic-svg");
  if (!inner || !range || !output) return;

  let floatValue = parseFloat(range.value) || 0;
  let applyRaf = 0;
  /** Géométrie du disque figée pendant un drag (évite getBoundingClientRect à chaque move). */
  let geo = null;

  function apply() {
    const v = Math.round(Math.max(0, Math.min(100, floatValue)));
    range.value = String(v);
    output.textContent = String(v);
    output.dataset.value = String(v);
    root.style.setProperty("--value", String(v));
  }

  function flushApply() {
    if (applyRaf !== 0) {
      cancelAnimationFrame(applyRaf);
      applyRaf = 0;
    }
    apply();
  }

  function scheduleApply() {
    if (applyRaf !== 0) return;
    applyRaf = requestAnimationFrame(function () {
      applyRaf = 0;
      apply();
    });
  }

  function setLowFx(on) {
    if (on) root.setAttribute("data-lowfx", "1");
    else root.removeAttribute("data-lowfx");
    if (svg && typeof svg.pauseAnimations === "function") {
      try {
        if (on) svg.pauseAnimations();
        else svg.unpauseAnimations();
      } catch (_e) {}
    }
  }

  function knobAngle(ev, r) {
    const cx = r.left + r.width * 0.5;
    const cy = r.top + r.height * 0.5;
    const dx = ev.clientX - cx;
    const dy = ev.clientY - cy;
    let t = Math.atan2(dx, dy);
    if (t < 0) t += Math.PI * 2;
    return t;
  }

  function valueFromPointer(ev, r) {
    return (knobAngle(ev, r) / (Math.PI * 2)) * 100;
  }

  function unwrapDelta(prev, curr) {
    let d = curr - prev;
    if (d > Math.PI) d -= Math.PI * 2;
    if (d < -Math.PI) d += Math.PI * 2;
    return d;
  }

  let active = false;
  let capId = -1;
  let lastAngle = 0;
  let downX = 0;
  let downY = 0;
  let moved = false;

  inner.addEventListener("pointerdown", function (ev) {
    if (ev.pointerType === "mouse" && ev.button !== 0) return;
    const r = inner.getBoundingClientRect();
    const cx = r.left + r.width * 0.5;
    const cy = r.top + r.height * 0.5;
    const dx = ev.clientX - cx;
    const dy = ev.clientY - cy;
    if (dx * dx + dy * dy < 9) return;

    geo = r;
    inner.setPointerCapture(ev.pointerId);
    capId = ev.pointerId;
    active = true;
    moved = false;
    downX = ev.clientX;
    downY = ev.clientY;
    lastAngle = knobAngle(ev, geo);
    floatValue = parseFloat(range.value) || 0;
    setLowFx(true);
    ev.preventDefault();
  });

  inner.addEventListener("pointermove", function (ev) {
    if (!active || ev.pointerId !== capId || !geo) return;
    const cx = geo.left + geo.width * 0.5;
    const cy = geo.top + geo.height * 0.5;
    const dx = ev.clientX - cx;
    const dy = ev.clientY - cy;
    if (dx * dx + dy * dy < 9) return;

    if (Math.abs(ev.clientX - downX) + Math.abs(ev.clientY - downY) > 3)
      moved = true;

    const a = knobAngle(ev, geo);
    const d = unwrapDelta(lastAngle, a);
    lastAngle = a;
    floatValue -= (d / (Math.PI * 2)) * 100;
    floatValue = Math.max(0, Math.min(100, floatValue));
    scheduleApply();
    ev.preventDefault();
  });

  function end(ev) {
    if (!active || ev.pointerId !== capId) return;
    active = false;
    capId = -1;
    geo = null;
    setLowFx(false);
    try {
      inner.releasePointerCapture(ev.pointerId);
    } catch (_e) {}

    if (!moved) {
      const r = inner.getBoundingClientRect();
      const cx = r.left + r.width * 0.5;
      const cy = r.top + r.height * 0.5;
      const dx = ev.clientX - cx;
      const dy = ev.clientY - cy;
      if (dx * dx + dy * dy >= 9) {
        floatValue = valueFromPointer(ev, r);
      }
    }
    flushApply();
    ev.preventDefault();
  }

  inner.addEventListener("pointerup", end);
  inner.addEventListener("pointercancel", end);
  inner.addEventListener("lostpointercapture", function () {
    active = false;
    capId = -1;
    geo = null;
    setLowFx(false);
    flushApply();
  });

  range.addEventListener("input", function () {
    floatValue = parseFloat(range.value) || 0;
    scheduleApply();
  });

  apply();
})();

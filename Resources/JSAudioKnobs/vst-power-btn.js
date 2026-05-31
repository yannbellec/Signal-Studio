/**
 * Bouton power VST 1:1 — toggle classe .on au clic.
 * @param {HTMLElement} root .vst-power-mount
 */
function initVstPowerButton(root) {
  if (!root) return;
  var btn = root.querySelector(".vst-power-btn");
  if (!btn || btn.dataset.vstPowerBound === "1") return;
  btn.dataset.vstPowerBound = "1";
  btn.addEventListener("click", function () {
    btn.classList.toggle("on");
    btn.setAttribute("aria-pressed", btn.classList.contains("on") ? "true" : "false");
  });
  btn.setAttribute("role", "switch");
  btn.setAttribute("aria-pressed", "false");
  btn.setAttribute("aria-label", "Power");
}

if (typeof window !== "undefined") {
  window.initVstPowerButton = initVstPowerButton;
}

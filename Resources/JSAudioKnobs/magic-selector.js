(function () {
  document.querySelectorAll(".ms-root").forEach(function (root) {
    var selector = root.querySelector(".selector");
    if (!selector) return;
    var knob = selector.querySelector(".knob");
    var radios = selector.querySelectorAll('input[type="radio"]');
    if (!knob) return;
    knob.addEventListener("click", function (e) {
      e.stopPropagation();
      selector.classList.toggle("active");
      if (selector.classList.contains("active")) {
        selector.style.removeProperty("--angle");
      } else {
        selector.style.setProperty("--angle", "-90deg");
        radios.forEach(function (radio, index) {
          radio.checked = index === 0;
        });
      }
    });
  });
})();

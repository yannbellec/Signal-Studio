/* Copy buttons on the citation blocks. */
(function () {
  /* Onglets des formats de citation. */
  document.querySelectorAll('.cite-tab').forEach(function (t) {
    t.addEventListener('click', function () {
      document.querySelectorAll('.cite-tab').forEach(function (x) { x.classList.remove('active'); });
      document.querySelectorAll('.cite-panel').forEach(function (x) { x.classList.remove('active'); });
      t.classList.add('active');
      var pane = document.querySelector('.cite-panel[data-c="' + t.getAttribute('data-c') + '"]');
      if (pane) pane.classList.add('active');
    });
  });

  document.querySelectorAll('[data-copy]').forEach(function (b) {
    b.addEventListener('click', function () {
      var el = document.getElementById(b.getAttribute('data-copy'));
      if (!el) return;
      navigator.clipboard.writeText(el.innerText).then(function () {
        var old = b.textContent;
        b.textContent = 'copied';
        setTimeout(function () { b.textContent = old; }, 1400);
      });
    });
  });
})();

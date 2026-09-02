/* Copy buttons on the citation blocks. */
(function () {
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

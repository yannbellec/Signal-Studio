/* ==========================================================
   shots.js - screenshot slots

   A slot is <figure class="shot" data-shot="/assets/img/shots/x.png">.
   If the file exists, it is shown. If not, the slot keeps its
   styled frame and its caption, so the page still looks finished.
   To fill a slot: put the image at that path, nothing else.

   The image is loaded off-page first (new Image), so a missing
   file never shows a broken icon and is not reported as an error.

   Add ?slots to any URL to see the file each slot expects.
   ========================================================== */
(function () {
  if (/[?&]slots\b/.test(location.search)) document.documentElement.classList.add('show-slots');

  function fill(fig) {
    var src = fig.getAttribute('data-shot');
    if (!src) return;
    var probe = new Image();
    probe.onload = function () {
      var cap = fig.querySelector('figcaption');
      var img = document.createElement('img');
      img.src = src;
      img.alt = fig.getAttribute('data-alt') || (cap ? cap.textContent : '');
      img.loading = 'lazy';
      img.decoding = 'async';
      img.width = probe.naturalWidth;
      img.height = probe.naturalHeight;
      if (fig.classList.contains('shot')) {
        fig.insertBefore(img, fig.firstChild);
      } else {
        fig.innerHTML = '';           // a drawn illustration gives way to the real capture
        fig.appendChild(img);
      }
      fig.classList.add('has-img');
    };
    probe.onerror = function () {
      if (/[?&]slots/.test(location.search)) return;   // keep it visible when slots are inspected
      fig.hidden = true;
      var band = fig.closest('.shot-band');
      if (band && !band.querySelector('[data-shot]:not([hidden]), .shot.has-img')) band.hidden = true;
      var grid = fig.parentElement;
      if (grid && grid.classList.contains('shots')) {
        var left = grid.querySelectorAll('.shot:not([hidden])').length;
        grid.classList.remove('shots-2', 'shots-3');
        if (left > 1) grid.classList.add('shots-' + left);
      }
    };
    probe.src = src;
  }

  function run() { document.querySelectorAll('[data-shot]').forEach(fill); }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', run);
  else run();
})();

/* Instrument pages: the demo video plays muted in a loop only when it is on screen and the
   reader has not asked for reduced motion; a button pauses it. Pictures open full size. */
(function () {
  'use strict';
  var reduce = window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches;
  document.querySelectorAll('video[data-demo]').forEach(function (v) {
    var btn = v.closest('figure') && v.closest('figure').querySelector('[data-toggle]');
    var userPaused = reduce;
    function label() { if (btn) btn.textContent = v.paused ? 'Play' : 'Pause'; }
    if (reduce) { v.removeAttribute('autoplay'); v.pause(); }
    if ('IntersectionObserver' in window) {
      new IntersectionObserver(function (es) {
        es.forEach(function (e) {
          if (e.isIntersecting && !userPaused) { var p = v.play(); if (p && p.catch) p.catch(function () {}); }
          else if (!e.isIntersecting) v.pause();
        });
      }, { threshold: 0.2 }).observe(v);
    }
    if (btn) btn.addEventListener('click', function () {
      if (v.paused) { userPaused = false; v.play(); } else { userPaused = true; v.pause(); }
    });
    v.addEventListener('play', label); v.addEventListener('pause', label); label();
  });

  var box = document.createElement('div');
  box.className = 'ip-lightbox';
  box.setAttribute('role', 'dialog');
  box.setAttribute('aria-label', 'Picture, full size');
  box.innerHTML = '<img alt="">';
  document.body.appendChild(box);
  var big = box.querySelector('img');
  function close() { box.classList.remove('open'); big.removeAttribute('src'); }
  box.addEventListener('click', close);
  document.addEventListener('keydown', function (e) { if (e.key === 'Escape') close(); });
  document.querySelectorAll('[data-zoom]').forEach(function (b) {
    b.addEventListener('click', function () {
      var img = b.querySelector('img');
      big.src = b.getAttribute('data-zoom'); big.alt = img ? img.alt : '';
      box.classList.add('open');
    });
  });
})();

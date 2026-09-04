/* ============================================================
   cookies.js - the consent banner

   It does not show today, because there is nothing to consent to:
   the site sets no analytics or advertising cookies. The banner
   exists so that if measurement is ever added, consent is asked
   before anything is set, rather than added afterwards in a hurry.

   To turn it on: set ANALYTICS to a loader function. Until then
   this file costs one condition and shows nothing, which is the
   correct behaviour under the ePrivacy directive: no banner is
   needed when no non-essential cookie is set.
   ============================================================ */
(function () {
  'use strict';

  var ANALYTICS = null;          // ex. function () { loadPlausible(); }
  var KEY = 'ss-consent';

  // Aucune mesure d'audience : rien a demander, donc pas de banniere.
  // Une banniere qui apparait quand il n'y a rien a consentir entraine
  // les gens a cliquer sans lire.
  if (!ANALYTICS) return;

  function stored() {
    try { return localStorage.getItem(KEY); } catch (e) { return null; }
  }
  function save(v) {
    try { localStorage.setItem(KEY, v); } catch (e) {}
  }

  var choice = stored();
  if (choice === 'yes') { ANALYTICS(); return; }
  if (choice === 'no') return;

  var bar = document.createElement('div');
  bar.className = 'cookie-bar';
  bar.setAttribute('role', 'dialog');
  bar.setAttribute('aria-label', 'Cookie choice');
  bar.innerHTML =
    '<div class="cookie-text">' +
      '<b>One question about measurement.</b> ' +
      'We would like to count page views to know which documentation is read. ' +
      'No advertising, no profiles, no sharing with anyone. ' +
      'Declining changes nothing about how the site works. ' +
      '<a class="link" href="/privacy/">What we collect</a>' +
    '</div>' +
    '<div class="cookie-acts">' +
      '<button class="btn btn-secondary" id="ckNo">Decline</button>' +
      '<button class="btn btn-primary" id="ckYes">Allow</button>' +
    '</div>';
  document.body.appendChild(bar);

  document.getElementById('ckYes').addEventListener('click', function () {
    save('yes'); bar.remove(); ANALYTICS();
  });
  document.getElementById('ckNo').addEventListener('click', function () {
    save('no'); bar.remove();
  });

  // Le premier bouton recoit le focus : une bannière qu'on ne peut
  // pas atteindre au clavier est un piège.
  document.getElementById('ckNo').focus();
})();

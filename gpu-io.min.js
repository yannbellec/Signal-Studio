<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>Signal Studio — Download</title>
<link rel="preconnect" href="https://fonts.googleapis.com" />
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin />
<link href="https://fonts.googleapis.com/css2?family=Geist:wght@300;400;500;600;700&family=Geist+Mono:wght@400;500&family=Instrument+Serif:ital@0;1&family=Newsreader:ital,wght@0,300;0,400;0,500;1,300;1,400;1,500&display=swap" rel="stylesheet" />
<link rel="stylesheet" href="styles.css" />
<script
  defer
  crossorigin="anonymous"
  src="https://clerk.eeg.studio/npm/@clerk/ui@1/dist/ui.browser.js"
  type="text/javascript"></script>
<script
  defer
  crossorigin="anonymous"
  data-clerk-publishable-key="pk_live_Y2xlcmsuZWVnLnN0dWRpbyQ"
  src="https://clerk.eeg.studio/npm/@clerk/clerk-js@6/dist/clerk.browser.js"
  type="text/javascript"></script>
</head>
<body>

<!-- ====================== NAV ====================== -->
<nav class="topnav">
  <div class="nav-inner">
    <a href="index.html" class="brand">
      <img class="brand-img" src="logo.png" alt="Signal Studio" />
      <span><b>signal studio</b> <span class="v">/ 0.9</span></span>
    </a>
    <ul class="nav-links">
      <li><a href="software.html">Software</a></li>
      <li><a href="workflows.html">Workflows</a></li>
      <li><a href="extensions.html">Extensions</a></li>
      <li><a href="forum.html">Community</a></li>
      <li><a href="#docs">Docs</a></li>
    </ul>
    <div class="nav-right">
      <a class="icon-link" title="GitHub" href="#">
        <svg viewBox="0 0 24 24" fill="currentColor"><path d="M12 1.27a11 11 0 0 0-3.48 21.46c.55.1.75-.24.75-.53v-1.85c-3.06.67-3.7-1.48-3.7-1.48-.5-1.27-1.23-1.6-1.23-1.6-1-.69.08-.67.08-.67 1.11.08 1.7 1.14 1.7 1.14.98 1.68 2.58 1.2 3.22.92.1-.72.39-1.2.7-1.48-2.44-.28-5.02-1.22-5.02-5.44 0-1.2.43-2.18 1.13-2.95-.11-.28-.49-1.4.11-2.92 0 0 .93-.3 3.05 1.13a10.4 10.4 0 0 1 5.56 0c2.12-1.43 3.05-1.13 3.05-1.13.6 1.52.22 2.64.11 2.92.7.77 1.13 1.75 1.13 2.95 0 4.23-2.58 5.16-5.03 5.43.4.34.76 1.02.76 2.06v3.04c0 .3.2.64.76.53A11 11 0 0 0 12 1.27"/></svg>
      </a>
      <a class="btn btn-secondary" href="#" data-open-auth>Sign in</a>
      <a class="btn btn-primary" href="download.html">Download</a>
    </div>
  </div>
</nav>

<!-- ====================== PAGE HERO ====================== -->
<section class="page-hero">
  <div class="page-hero-grid"></div>
  <div class="page-hero-content">
    <div class="eyebrow" style="margin-left:auto;margin-right:auto">VERSION 0.9 · MAY 2026</div>
    <h1>Get Signal Studio. <em>Free, open, local.</em></h1>
    <p>Runs entirely on your machine. No account, no telemetry, no calls home. Pick your OS, install, open. About ninety seconds to your first analysis.</p>
  </div>
</section>

<!-- ====================== PLATFORM CARDS ====================== -->
<section style="padding: 20px 0 100px">
  <div class="container">
    <div class="platform-grid reveal">

      <div class="platform-card">
        <div class="platform-icon">
          <svg viewBox="0 0 24 24" fill="currentColor"><path d="M17.5 12.5c0-2.4 2-3.6 2.1-3.6-1.2-1.7-3-2-3.6-2-1.5-.2-3 .9-3.8.9-.8 0-2-.9-3.3-.9-1.7 0-3.3 1-4.2 2.5-1.8 3.1-.5 7.7 1.3 10.2.9 1.2 1.9 2.6 3.2 2.6 1.3 0 1.7-.8 3.3-.8 1.5 0 2 .8 3.3.8 1.4 0 2.3-1.2 3.1-2.5.6-.9 1.1-1.9 1.4-3-.1 0-2.8-1-2.8-4.2zM15 4.3c.7-.8 1.2-2 1.1-3.1-1 0-2.2.7-2.9 1.5-.7.7-1.3 1.9-1.1 3 1.1.1 2.2-.6 2.9-1.4z"/></svg>
        </div>
        <h3>macOS</h3>
        <div class="ver">v0.9.2 · Universal · 184 MB</div>
        <p>Native build for Apple Silicon (M1/M2/M3/M4) and Intel Macs. Notarized, signed, ready to drag-and-drop into Applications.</p>
        <a class="btn btn-primary" href="#">
          <svg viewBox="0 0 14 14" fill="none"><path d="M7 2v8m0 0L3.5 7M7 10l3.5-3M2 12h10" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>
          Download .dmg
        </a>
        <div class="req">REQUIRES MACOS 12.0 +<br/>8 GB RAM RECOMMENDED</div>
      </div>

      <div class="platform-card">
        <div class="platform-icon">
          <svg viewBox="0 0 24 24" fill="currentColor"><path d="M3 5.2 11 4v7H3V5.2zM3 13h8v7L3 18.8V13zM12 4l9-1.4V11h-9V4zM12 13h9v8.4L12 20v-7z"/></svg>
        </div>
        <h3>Windows</h3>
        <div class="ver">v0.9.2 · x64 · 192 MB</div>
        <p>Native x64 build for Windows 10 and 11. Signed installer, Start menu shortcut, file-association handlers for all formats.</p>
        <a class="btn btn-primary" href="#">
          <svg viewBox="0 0 14 14" fill="none"><path d="M7 2v8m0 0L3.5 7M7 10l3.5-3M2 12h10" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>
          Download .msi
        </a>
        <div class="req">REQUIRES WINDOWS 10 +<br/>8 GB RAM RECOMMENDED</div>
      </div>

      <div class="platform-card">
        <div class="platform-icon">
          <svg viewBox="0 0 24 24" fill="currentColor"><path d="M12 2c-2 0-3 1.5-3 3 0 .5.1 1 .3 1.5C8 7 6.5 8.5 6 11c-.3 1.4-.7 2.6-1.5 3.5C3.5 15.7 3 16.8 3 18c0 1.5 1 2.5 2 3 .8.4 1.5.3 2.2 0 .5-.2 1-.6 1.4-1 .8.7 1.9 1 3.4 1s2.6-.3 3.4-1c.4.4.9.8 1.4 1 .7.3 1.4.4 2.2 0 1-.5 2-1.5 2-3 0-1.2-.5-2.3-1.5-3.5-.8-.9-1.2-2.1-1.5-3.5-.5-2.5-2-4-3.3-4.5.2-.5.3-1 .3-1.5 0-1.5-1-3-3-3z"/></svg>
        </div>
        <h3>Linux</h3>
        <div class="ver">v0.9.2 · AppImage · 188 MB</div>
        <p>AppImage runs on any modern distro — no install required. Also available as .deb, .rpm, and via Flatpak.</p>
        <a class="btn btn-primary" href="#">
          <svg viewBox="0 0 14 14" fill="none"><path d="M7 2v8m0 0L3.5 7M7 10l3.5-3M2 12h10" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>
          Download AppImage
        </a>
        <div class="req">.deb · .rpm · Flatpak available<br/>8 GB RAM RECOMMENDED</div>
      </div>
    </div>

    <!-- Source code strip -->
    <div class="reveal" style="margin-top:24px;padding:22px 28px;background:var(--bg-card);border:1px solid var(--line);border-radius:14px;display:flex;align-items:center;justify-content:space-between;gap:24px;flex-wrap:wrap">
      <div style="display:flex;align-items:center;gap:18px">
        <div style="width:42px;height:42px;border-radius:10px;background:var(--ink);color:#fff;display:grid;place-items:center;flex-shrink:0">
          <svg viewBox="0 0 24 24" width="22" height="22" fill="currentColor"><path d="M12 1.27a11 11 0 0 0-3.48 21.46c.55.1.75-.24.75-.53v-1.85c-3.06.67-3.7-1.48-3.7-1.48-.5-1.27-1.23-1.6-1.23-1.6-1-.69.08-.67.08-.67 1.11.08 1.7 1.14 1.7 1.14.98 1.68 2.58 1.2 3.22.92.1-.72.39-1.2.7-1.48-2.44-.28-5.02-1.22-5.02-5.44 0-1.2.43-2.18 1.13-2.95-.11-.28-.49-1.4.11-2.92 0 0 .93-.3 3.05 1.13a10.4 10.4 0 0 1 5.56 0c2.12-1.43 3.05-1.13 3.05-1.13.6 1.52.22 2.64.11 2.92.7.77 1.13 1.75 1.13 2.95 0 4.23-2.58 5.16-5.03 5.43.4.34.76 1.02.76 2.06v3.04c0 .3.2.64.76.53A11 11 0 0 0 12 1.27"/></svg>
        </div>
        <div>
          <h4 style="font-size:16px;font-weight:500;margin-bottom:4px">Or build from source</h4>
          <p style="font-size:13.5px;color:var(--ink-2);margin:0">Everything is on GitHub under the MIT license — fork it, audit it, build it your way.</p>
        </div>
      </div>
      <div style="display:flex;gap:8px;flex-wrap:wrap">
        <a class="btn btn-secondary" href="#">View on GitHub</a>
        <a class="btn btn-ghost" href="#" style="font-family:var(--mono);font-size:12px"><code>git clone …</code></a>
      </div>
    </div>
  </div>
</section>

<!-- ====================== INSTALL STEPS ====================== -->
<section class="section section-divider">
  <div class="container">
    <div class="section-head reveal">
      <div class="eyebrow" style="margin-left:auto;margin-right:auto">FIRST 90 SECONDS</div>
      <h2>From download to first plot.</h2>
      <p>Signal Studio onboards new users with a guided tour the first time it opens. These are the steps it walks you through.</p>
    </div>

    <div class="reveal" style="display:grid;grid-template-columns:repeat(4,1fr);gap:1px;background:var(--line);border:1px solid var(--line);border-radius:18px;overflow:hidden">
      <div class="pillar" style="background:var(--bg-card)">
        <div class="pillar-num" style="color:var(--blue)">STEP 01</div>
        <h3 style="font-size:17px">Install &amp; open</h3>
        <p>Drag to Applications (macOS), run the installer (Windows), or chmod the AppImage (Linux). Double-click. Signal Studio opens to the Welcome view.</p>
      </div>
      <div class="pillar" style="background:var(--bg-card)">
        <div class="pillar-num" style="color:var(--blue)">STEP 02</div>
        <h3 style="font-size:17px">Pick a template</h3>
        <p>Choose a starter workflow — ERP CORE, sleep staging, resting-state qEEG, or a blank canvas. Click "Use template" and you're in.</p>
      </div>
      <div class="pillar" style="background:var(--bg-card)">
        <div class="pillar-num" style="color:var(--blue)">STEP 03</div>
        <h3 style="font-size:17px">Drop your data</h3>
        <p>Drag any supported file onto the canvas. Signal Studio auto-detects format, channel types, and montage. The pipeline lights up green.</p>
      </div>
      <div class="pillar" style="background:var(--bg-card)">
        <div class="pillar-num" style="color:var(--blue)">STEP 04</div>
        <h3 style="font-size:17px">Run &amp; inspect</h3>
        <p>Hit Run. Every node executes, every visualization updates. Scrub through your data in any of the eight tabs. That's it.</p>
      </div>
    </div>
  </div>
</section>

<!-- ====================== SYSTEM REQUIREMENTS ====================== -->
<section class="section">
  <div class="container">
    <div class="section-head-left reveal" style="margin-bottom:40px">
      <div class="eyebrow">SYSTEM REQUIREMENTS</div>
      <h2 style="font-size:clamp(28px,3.5vw,40px)">What it needs to run smoothly.</h2>
    </div>

    <div class="reveal" style="background:var(--bg-card);border:1px solid var(--line);border-radius:16px;overflow:hidden">
      <div style="display:grid;grid-template-columns:1fr 1fr;border-bottom:1px solid var(--line);padding:18px 28px;background:var(--bg-soft);font-family:var(--mono);font-size:11px;letter-spacing:0.12em;color:var(--ink-3);text-transform:uppercase">
        <div>MINIMUM</div>
        <div style="color:var(--blue)">RECOMMENDED</div>
      </div>
      <div class="req-row">
        <div class="req-cell"><span class="req-key">OS</span><span>macOS 12 · Windows 10 · Linux glibc 2.31+</span></div>
        <div class="req-cell"><span class="req-key">OS</span><span>macOS 14 · Windows 11 · Ubuntu 24.04+</span></div>
      </div>
      <div class="req-row">
        <div class="req-cell"><span class="req-key">CPU</span><span>4-core x86_64 / ARM64</span></div>
        <div class="req-cell"><span class="req-key">CPU</span><span>8-core Apple Silicon / Ryzen / Core i7</span></div>
      </div>
      <div class="req-row">
        <div class="req-cell"><span class="req-key">RAM</span><span>4 GB free</span></div>
        <div class="req-cell"><span class="req-key">RAM</span><span>16 GB · 32 GB for multi-hour high-density</span></div>
      </div>
      <div class="req-row">
        <div class="req-cell"><span class="req-key">GPU</span><span>Integrated · Metal / Vulkan / DX12</span></div>
        <div class="req-cell"><span class="req-key">GPU</span><span>Discrete · for 256ch real-time scrubbing</span></div>
      </div>
      <div class="req-row" style="border-bottom:0">
        <div class="req-cell"><span class="req-key">DISK</span><span>500 MB install + cache</span></div>
        <div class="req-cell"><span class="req-key">DISK</span><span>NVMe SSD for out-of-core recordings</span></div>
      </div>
    </div>
  </div>
</section>

<style>
.req-row { display:grid; grid-template-columns:1fr 1fr; border-bottom:1px solid var(--line); }
.req-cell { padding:18px 28px; display:flex; align-items:center; gap:24px; font-size:14.5px; color:var(--ink); }
.req-cell:first-child { border-right:1px solid var(--line); color:var(--ink-2); background:var(--bg-soft); }
.req-key { font-family:var(--mono); font-size:11px; letter-spacing:0.12em; color:var(--ink-3); width:60px; flex-shrink:0; }
.req-cell:not(:first-child) .req-key { color:var(--blue); }
@media (max-width: 720px) {
  .req-row { grid-template-columns:1fr; }
  .req-cell:first-child { border-right:0; border-bottom:1px solid var(--line); }
}
</style>

<!-- ====================== FAQ ====================== -->
<section class="section section-divider">
  <div class="container-narrow">
    <div class="section-head-left reveal" style="margin-bottom:40px">
      <div class="eyebrow">QUESTIONS</div>
      <h2 style="font-size:clamp(28px,3.5vw,40px)">Things people ask before downloading.</h2>
    </div>

    <div class="faq-list reveal">
      <div class="faq-item">
        <div class="faq-head">
          <h4>Is it really free? What's the catch?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">Yes, really. Free forever. MIT licensed. No tiers, no commercial version, no enterprise paywall. The project is funded by donations and grants. If you find it useful and have the budget, sponsor a contributor — but you'll never be required to.</div></div>
      </div>

      <div class="faq-item">
        <div class="faq-head">
          <h4>Does it send my data anywhere?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">No. Signal Studio runs entirely on your machine. There's no telemetry, no analytics, no "anonymized usage data." It only talks to the workflow hub when you explicitly fetch or publish a workflow. Perfect for clinical environments and air-gapped lab machines.</div></div>
      </div>

      <div class="faq-item">
        <div class="faq-head">
          <h4>Can I keep using MNE-Python / EEGLAB alongside it?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">Absolutely — that's the point. Signal Studio imports and exports MNE Raw/Epochs/Evoked objects natively, and supports EEGLAB .set files round-trip. Many of the built-in nodes are thin wrappers around MNE-Python. Use whichever interface fits the task.</div></div>
      </div>

      <div class="faq-item">
        <div class="faq-head">
          <h4>How does it compare to commercial analyzers?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">Feature-wise, comparable or better for most research workflows. Where commercial tools win is FDA-cleared clinical reporting — Signal Studio is a research tool, not a medical device. For everything else, see the comparison on the Software page.</div></div>
      </div>

      <div class="faq-item">
        <div class="faq-head">
          <h4>I'm an undergrad with zero coding experience. Can I use this?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">Yes. App Mode hides the node graph and shows just the parameters. Pick a community template, drop in your file, hit run. You'll likely produce your first publication-quality ERP figure within an afternoon, no Python required.</div></div>
      </div>

      <div class="faq-item">
        <div class="faq-head">
          <h4>How do I cite Signal Studio in a paper?</h4>
          <div class="faq-toggle"><svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2 6h8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg></div>
        </div>
        <div class="faq-body"><div class="faq-body-inner">Every workflow has an auto-generated cite-as block that credits both Signal Studio and the workflow's author, with versions pinned. Copy it into your methods section verbatim. For citing Signal Studio itself, see the "Cite Signal Studio" page in the footer.</div></div>
      </div>
    </div>
  </div>
</section>

<!-- ====================== FINAL CTA ====================== -->
<section class="final-cta section-divider">
  <div class="container-narrow">
    <h2>
      Open the workspace.<br />
      <span class="serif-italic" style="color:var(--blue)">See</span> your data differently.
    </h2>
    <p>Pick your platform above, install, and you're a minute away from a working pipeline. Want a guided tour first? Watch the 4-minute walkthrough on YouTube.</p>
    <div class="final-cta-actions">
      <a class="btn btn-primary btn-lg" href="#">Watch the 4-min tour</a>
      <a class="btn btn-secondary btn-lg" href="workflows.html">Browse workflows</a>
    </div>
  </div>
</section>

<!-- ====================== FOOTER ====================== -->
<footer class="site-footer">
  <div class="footer-inner">
    <div class="footer-top">
      <div class="footer-brand">
        <h4>Research should be intuitive, accessible, inspiring, explainable.</h4>
        <p class="small">© 2026 SIGNAL STUDIO — MIT LICENSED</p>
      </div>
      <div class="footer-col">
        <h5>Software</h5>
        <ul>
          <li><a href="software.html">Features</a></li>
          <li><a href="download.html">Download</a></li>
          <li><a href="#">Changelog</a></li>
          <li><a href="#">Roadmap</a></li>
        </ul>
      </div>
      <div class="footer-col">
        <h5>Build</h5>
        <ul>
          <li><a href="workflows.html">Workflows</a></li>
          <li><a href="extensions.html">Extensions</a></li>
          <li><a href="#">SDK reference</a></li>
          <li><a href="#">API docs</a></li>
        </ul>
      </div>
      <div class="footer-col">
        <h5>Community</h5>
        <ul>
          <li><a href="#">GitHub</a></li>
          <li><a href="#">Discord</a></li>
          <li><a href="#">Forum</a></li>
          <li><a href="#">YouTube</a></li>
        </ul>
      </div>
      <div class="footer-col">
        <h5>Project</h5>
        <ul>
          <li><a href="#">About</a></li>
          <li><a href="#">Cite Signal Studio</a></li>
          <li><a href="#">Donate</a></li>
          <li><a href="#">Press kit</a></li>
        </ul>
      </div>
    </div>
    <div class="footer-bot">
      <div>OPEN SCIENCE · OPEN SOURCE · NO ADS · NO TIERS</div>
      <div><a href="#">Privacy</a> · <a href="#">Terms</a></div>
    </div>
  </div>
</footer>

<script>
(function () {
  // FAQ accordion
  document.querySelectorAll('.faq-item').forEach(item => {
    item.addEventListener('click', () => item.classList.toggle('open'));
  });
  // Reveal
  const els = document.querySelectorAll('.reveal');
  const io = new IntersectionObserver((entries) => {
    entries.forEach(e => { if (e.isIntersecting) { e.target.classList.add('in'); io.unobserve(e.target); } });
  }, { threshold: 0.12 });
  els.forEach(el => io.observe(el));
})();
</script>

<script src="auth.js"></script>
</body>
</html>

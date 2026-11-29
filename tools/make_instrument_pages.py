#!/usr/bin/env python3
"""Write one page per official instrument: instruments/<slug>/index.html.

The page skeleton (head, header, footer, scripts) is taken from software/index.html so the
instrument pages follow the rest of the site. Pictures and the demo video live in
assets/instruments/<slug>/ (demo.mp4, poster.jpg, g1..g4.jpg); they are rendered from the real
instrument code, headless, on the EEGBCI recording S001 (Signal Quality, Burst Gate) or on the
instrument's own test signal (Frequency Filter, Band Dynamics).

    python tools/make_instrument_pages.py
"""
from __future__ import annotations

import html
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
E = html.escape

COMMON_FLOW = [
    ("Put the card in the pipeline",
     "The card does the computing. It runs in the C++ engine or in MNE-Python, with or without the instrument."),
    ("Open the instrument from the card",
     "The instrument reads the recording that reaches the card, shows it, and writes every change back to the card's settings."),
    ("Save the pipeline as usual",
     "The settings live in the card, so the .sbuilder file and its results are the same on a computer without the instrument."),
]

I = [
    dict(
        slug="frequency-filter", name="Frequency Filter", file="FrequencyFilter-1.0.0.ssinstrument",
        size="11.0 MB", sha="fc1b6fc8d79579edfc08774b0a584aefdf4c0543c42510cea69e037d524c1f75",
        card="Frequency Filter", ar="1199 / 720",
        tagline="Every EEG filter on one response curve, drawn over the live spectrum of your recording.",
        caption="Live spectrum of a 32-channel test EEG while a bell band is raised and lowered.",
        lede="Build the filter by looking at the data: drag a band where the spectrum needs it, read its exact "
             "design under the cursor, and keep the phase you need for ERPs, clinical review or sleep.",
        points=[("9", "band shapes: bell, low and high shelf, low and high cut, notch, band-pass, tilt, all-pass"),
                ("4", "phase modes: zero latency, natural, linear and zero phase (forward-backward)"),
                ("27", "factory presets for ERP, clinical, sleep, rhythms, artefacts and mains")],
        feats=[
            ("g1.jpg", "The design under the cursor",
             "Point at a band and its bubble gives the filter as it is computed: family, order, phase. "
             "Bands are numbered and coloured on the curve and in the panel, so what you see is what the card runs.",
             "A bell band selected, with its filter report"),
            ("g2.jpg", "ERP filtering without distortion",
             "0.1 to 30 Hz in zero phase, the usual ERP band, from one preset. Linear and natural phase versions "
             "sit next to it, for when the timing of components matters more than causality.",
             "The ERP 0.1-30 Hz (zero-phase) preset"),
            ("g3.jpg", "Mains and its harmonics",
             "Narrow notches at 50 Hz and 100 Hz (60 and 120 Hz for the Americas). The spectrum underneath shows "
             "the line peaks going before the curve is applied.",
             "Mains 50 Hz + harmonics on the test spectrum"),
            ("g4.jpg", "Bands of the EEG on the axis",
             "Delta, theta, alpha, beta and gamma are marked along the frequency axis, so a sleep or rhythm filter "
             "can be set against the bands it is meant to keep.",
             "Sleep AASM 0.3-35 Hz with the rhythm bands shown"),
        ],
        uses=[("ERP studies", "0.1-30 Hz, zero, linear or natural phase"),
              ("Clinical review", "0.5-70 Hz with a 50 or 60 Hz notch, routine 1-35 Hz, neonatal 0.3-70 Hz"),
              ("Before ICA", "1-100 Hz high-pass for a stable decomposition"),
              ("Sleep", "AASM 0.3-35 Hz, chin EMG 10-100 Hz, spindles 11-16 Hz"),
              ("Rhythms", "delta, theta, alpha, beta and gamma band-pass"),
              ("Artefacts", "slow drift and sweat, eye blinks, muscle")],
        specs=[("Engines", "C++ and MNE/SciPy, same response"), ("Factory presets", "27")],
    ),
    dict(
        slug="band-dynamics", name="Band Dynamics", file="BandDynamics-1.0.0.ssinstrument",
        size="10.0 MB", sha="47746e98aa7ebaa6287380125e75ccab85fb6f890fabc70554a3f728f6d9c21d",
        card="Band Dynamics", ar="1200 / 779",
        tagline="Lower an artefact only when it is there, in the band where it is, and leave the rest of the EEG alone.",
        caption="Rhythm guard preset: five bands follow their own envelope while the play head runs.",
        lede="A filter removes a band for the whole recording. Band Dynamics acts on a band only while its envelope "
             "crosses a threshold: muscle bursts, blinks, a noisy floor, or a rhythm you want to bring forward.",
        points=[("6", "bands, each with its own threshold, range, ratio, knee, attack, release and look-ahead"),
                ("µV", "thresholds in microvolts, on the band envelope, compress or expand"),
                ("EOG", "side chain: a band can follow another channel, such as an EOG, to find blinks")],
        feats=[
            ("g1.jpg", "Muscle bursts, limited in the gamma band",
             "The Muscle burst limiter acts above 20 Hz only, by up to 18 dB, and only while the band envelope is above "
             "10 µV. The pink area shows how much is taken away at that moment.",
             "Muscle burst limiter, gamma band selected"),
            ("g2.jpg", "Five bands at once",
             "Rhythm guard sets one band per EEG rhythm. The expert column gives ratio, knee and look-ahead for each band.",
             "Rhythm guard (5 bands) with the expert column open"),
            ("g3.jpg", "Blinks found on the EOG",
             "The side chain lets the low band listen to an external channel. The blink suppressor lowers the delta band "
             "of the EEG (below 4 Hz, by up to 24 dB) only while the EOG shows a blink.",
             "Blink suppressor with the EOG trigger"),
            ("g4.jpg", "Measure before you set",
             "The analyzer shows the spectrum before and after, and the side chain, with its own range, resolution and speed: the threshold is set against the real level of the band.",
             "The analyzer: pre, post and side chain"),
        ],
        uses=[("Muscle", "limit bursts above 20 Hz"), ("Blinks", "lower delta while the EOG shows a blink"),
              ("Mains bursts", "50 or 60 Hz, only when it rises"), ("Slow drift", "tame delta drift"),
              ("Noise floor", "gate 13-45 Hz below a level"), ("Rhythms", "alpha emphasis, spindle highlight, theta levelling")],
        specs=[("Engines", "C++"), ("Factory presets", "11")],
    ),
    dict(
        slug="signal-quality", name="Signal Quality", file="SignalQuality-1.0.0.ssinstrument",
        size="9.1 MB", sha="db75b29aa73a57e093f5d0e303618d7e017f0de2da086a466340a07306d93735",
        card="Signal Quality", ar="1200 / 779",
        tagline="Every channel of the recording checked on one screen, before you filter, decompose or average anything.",
        caption="EEGBCI S001, 64 channels: zooming on the stretch where Fp1 goes over the ceiling.",
        lede="Signal Quality applies PREP-style rules to every channel and shows why a channel is flagged: its level "
             "over time, its spectrum, its place on the head and its neighbours.",
        points=[("7", "checks per channel: RMS, peaks, flat, clipped, deviation, neighbour correlation, mains"),
                ("3", "states: good, doubtful, bad, and the bad ones excluded downstream"),
                ("1/f", "background fitted on the median spectrum, alpha peak and exponent reported")],
        feats=[
            ("g1.jpg", "The whole recording at a glance",
             "Level over time, spectrum of every channel, head map and channel bars. On EEGBCI S001, 6 channels are bad, "
             "5 doubtful and 53 good; the peaks over 150 µV are listed with their channel.",
             "Overview of EEGBCI S001"),
            ("g2.jpg", "Why this channel",
             "Click a channel and its numbers appear: RMS, largest peak, robust z, neighbour correlation, mains share.",
             "One channel inspected"),
            ("g3.jpg", "Peaks: mark them or limit them",
             "Mark only leaves the signal untouched and lists the stretches. Clip runs a look-ahead limiter that never "
             "goes above the ceiling.",
             "Peak limiter 100 µV, zoomed on the first third"),
            ("g4.jpg", "Bad channels, out of the pipeline",
             "Marked channels are excluded for the cards that follow: average reference, CSD and the rest skip them.",
             "Bad channels marked"),
        ],
        uses=[("Research", "PREP criteria"), ("Clinical review", "strict rules"),
              ("Children", "lenient rules for movement"), ("ERP", "peak limiter 100 µV"),
              ("Electrode pops", "limiter at 500 µV"), ("Americas", "mains at 60 Hz")],
        specs=[("Engines", "C++, Python for checking only"), ("Factory presets", "9")],
    ),
    dict(
        slug="burst-gate", name="Burst Gate", file="BurstGate-1.0.0.ssinstrument",
        size="9.1 MB", sha="c21e66d09f8aeef28d81bdffb42b87a55fbfa3a553ba7fda7da5239c675661dd",
        card="Burst Gate", ar="1200 / 779",
        tagline="Find bursts of a rhythm, or artefacts, and write them as markers you can epoch on.",
        caption="EEGBCI S001R01: 13-30 Hz bursts on the mean of the channels, scrolling through the recording.",
        lede="Burst Gate is a gate for EEG: a band-pass and a Hilbert envelope, a threshold relative to the recording, "
             "and rules on duration. What opens the gate becomes an event, with its onset, duration, peak and frequency.",
        points=[("P75", "default threshold: the 75th percentile of the envelope (Tinkhauser et al., 2017)"),
                ("3", "actions: mark only, duck the signal, or keep only the bursts"),
                ("10", "presets: beta, alpha, theta bursts, spindles, blinks, muscle")],
        feats=[
            ("g1.jpg", "Beta bursts, counted",
             "50 bursts in one minute, 151 ms on average, each one listed and written as a BURST marker for epoching.",
             "Beta bursts on EEGBCI S001R01"),
            ("g2.jpg", "Keep only the alpha bursts",
             "On O1, keep only what opens the gate: the rest of the signal is faded out around the channel mean.",
             "Keep only alpha bursts, O1"),
            ("g3.jpg", "Blinks from Fp1",
             "The same gate finds blinks on a frontal channel or an EOG, and can duck them by 40 dB.",
             "Blinks from Fp1, duck"),
            ("g4.jpg", "A threshold you can trust",
             "The envelope distribution shows where the threshold cuts. When the gate is open more than 20 % of the "
             "time, the instrument says so.",
             "A low threshold, with the alert"),
        ],
        uses=[("Beta bursts", "75th percentile or times the median"), ("Sleep spindles", "11-16 Hz"),
              ("Alpha bursts", "mark or keep only"), ("Theta bursts", "4-8 Hz"),
              ("Blinks", "from an EOG or Fp1"), ("Muscle", "marked as events")],
        specs=[("Engines", "C++ and Python, same events"), ("Factory presets", "10")],
    ),
]


def skeleton() -> tuple[str, str, str]:
    src = (ROOT / "software" / "index.html").read_text(encoding="utf-8")
    head = src[: src.index("</head>")]
    header = src[src.index('<header class="site-header">'): src.index("</header>") + len("</header>")]
    tail = src[src.index("<footer class=\"site-footer\">"):]
    tail = tail.replace('<script src="/assets/js/home-visuals.js"></script>\n', "")
    return head, header, tail


def page(it: dict, others: list[dict]) -> str:
    head, header, tail = skeleton()
    s = it["slug"]
    url = f"https://eeg.studio/instruments/{s}/"
    desc = f"{it['name']} 1.0 for Signal Studio. {it['tagline']}"
    head = re.sub(r"<title>.*?</title>", f"<title>{E(it['name'])}: Signal Studio Instruments</title>", head)
    head = re.sub(r'(<meta name="description" content=")[^"]*', lambda m: m.group(1) + E(desc), head)
    head = re.sub(r'(<meta property="og:description" content=")[^"]*', lambda m: m.group(1) + E(desc), head)
    head = re.sub(r'(<meta property="og:title" content=")[^"]*', lambda m: m.group(1) + E(it["name"]), head)
    head = head.replace("https://eeg.studio/software/", url)
    head = re.sub(r'(<meta property="og:image" content=")[^"]*',
                  lambda m: m.group(1) + f"https://eeg.studio/assets/instruments/{s}/poster.jpg", head)
    head += ('<link rel="stylesheet" href="/assets/css/instruments.css" />\n'
             '<link rel="stylesheet" href="/assets/css/instrument-page.css" />\n'
             f'<link rel="preload" as="image" href="/assets/instruments/{s}/poster.jpg" />\n</head>\n')
    header = header.replace('<a href="/instruments/">', '<a href="/instruments/" class="active" aria-current="page">')
    dl = f"/api/files/instruments/{s}/1.0.0/{it['file']}"
    a = f"/assets/instruments/{s}"

    points = "".join(f'<div class="ip-point"><b>{E(n)}</b><span>{E(t)}</span></div>' for n, t in it["points"])
    feats = ""
    for k, (img, title, text, alt) in enumerate(it["feats"], 1):
        feats += (f'<div class="ip-feat"><figure><button type="button" data-zoom="{a}/{img}" aria-label="{E(alt)}, full size">'
                  f'<img src="{a}/{img}" alt="{E(alt)}" width="1200" loading="lazy" decoding="async"></button></figure>'
                  f'<div><div class="ip-num">0{k}</div><h3>{E(title)}</h3><p>{E(text)}</p></div></div>\n')
    uses = "".join(f"<li><b>{E(t)}</b><span>{E(d)}</span></li>" for t, d in it["uses"])
    flow = "".join(f"<div><h3>{E(t)}</h3><p>{E(d)}</p></div>" for t, d in COMMON_FLOW)
    specs = [("Version", "1.0.0"), ("Platform", "Windows x64"), ("Drives", f"the {it['card']} card"),
             *it["specs"], ("License", "one license per computer, checked offline, covers 1.x"),
             ("Package", f"{it['file']}, {it['size']}, signed (Ed25519) and encrypted"),
             ("SHA-256", f"<code>{it['sha']}</code>"),
             ("Needs", "Signal Studio with signed-instrument support (after 0.9.0-beta.2)")]
    spec_rows = "".join(f"<tr><th>{E(k)}</th><td>{v if k == 'SHA-256' else E(v)}</td></tr>" for k, v in specs)
    oth = "".join(f'<a class="ip-other" href="/instruments/{o["slug"]}/"><img src="/assets/instruments/{o["slug"]}/poster.jpg" '
                  f'alt="" width="1200" loading="lazy"><div><b>{E(o["name"])}</b><span>{E(o["tagline"])}</span></div></a>'
                  for o in others)

    body = f"""<body>
<a class="skip-link" href="#main">Skip to content</a>

{header}

<main id="main">
<section class="ip-hero">
  <div class="ip-hero-in">
    <div>
      <div class="ip-kicker"><a href="/instruments/">Signal Studio Instruments</a> &middot; 1.0</div>
      <h1>{E(it['name'])}</h1>
      <p class="ip-tagline">{E(it['tagline'])}</p>
      <div class="ip-cta">
        <a class="btn btn-primary btn-lg" href="{dl}" download>Download</a>
        <a class="btn btn-secondary btn-lg" href="#license">Get a license</a>
      </div>
      <p class="ip-meta">Version 1.0.0 &middot; Windows x64 &middot; {E(it['size'])}<br>One license per computer, checked offline</p>
    </div>
    <figure class="ip-screen" style="--ar:{it['ar']}">
      <video data-demo autoplay muted loop playsinline preload="metadata" poster="{a}/poster.jpg" aria-label="{E(it['caption'])}">
        <source src="{a}/demo.mp4" type="video/mp4">
      </video>
      <figcaption><span>{E(it['caption'])} Rendered by the instrument itself.</span><button type="button" data-toggle>Pause</button></figcaption>
    </figure>
  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <p class="ip-lede">{E(it['lede'])}</p>
    <div class="ip-points">{points}</div>
  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <h2 class="ip-h2">What you see, what you set</h2>
{feats}  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <h2 class="ip-h2">Made for</h2>
    <ul class="ip-uses">{uses}</ul>
  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <h2 class="ip-h2">How it fits your pipeline</h2>
    <div class="ip-flow">{flow}</div>
  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <h2 class="ip-h2">Specifications</h2>
    <table class="ip-specs"><tbody>{spec_rows}</tbody></table>
  </div>
</section>

<section class="ip-sec" id="license">
  <div class="ip-in">
    <h2 class="ip-h2">Get a license</h2>
    <div class="oi-license" style="margin-top:0">
      <div class="oi-box">
        <h3>Four steps</h3>
        <ol>
          <li><a href="{dl}" download>Download {E(it['name'])}</a> and drag the <code>.ssinstrument</code> file onto the Signal Studio window (or use File &gt; Import).</li>
          <li>Find this computer's machine code in <code>%AppData%\\Signal Studio\\machine_code.txt</code>, or run <code>"Signal Studio.exe" --machine-code</code>.</li>
          <li>Send the machine code, your name and &ldquo;{E(it['name'])}&rdquo; to <a href="mailto:licenses@eeg.studio?subject={E(it['name']).replace(' ', '%20')}%20license">licenses@eeg.studio</a>. You get back a <code>.sslicense</code> file made for that computer.</li>
          <li>Drag the <code>.sslicense</code> file onto Signal Studio. {E(it['name'])} opens from the card's visual editor.</li>
        </ol>
      </div>
      <div class="oi-box">
        <h3>How the license works</h3>
        <ul>
          <li>Checked on your computer only: no account, no server, no internet connection.</li>
          <li>Bound to the machine codes it lists. A license for several computers lists each code.</li>
          <li>Covers every 1.x version of {E(it['name'])}, and only this instrument.</li>
          <li>Without a license, the {E(it['card'])} card still runs with its normal settings panel.</li>
        </ul>
      </div>
    </div>
  </div>
</section>

<section class="ip-sec">
  <div class="ip-in">
    <h2 class="ip-h2">The other instruments</h2>
    <div class="ip-others">{oth}</div>
  </div>
</section>

<section class="final-cta section-divider">
  <div class="container-narrow">
    <h2>Try {E(it['name'])} on your own recording.</h2>
    <p>Download the package, send your machine code, and open the instrument from its card.</p>
    <div class="final-cta-actions">
      <a class="btn btn-primary btn-lg" href="{dl}" download>Download {E(it['name'])}</a>
      <a class="btn btn-secondary btn-lg" href="#license">Get a license</a>
    </div>
  </div>
</section>
</main>

"""
    tail = tail.replace("</body>", '<script src="/assets/js/instrument-page.js"></script>\n</body>')
    return head + body + tail


def main() -> None:
    for it in I:
        others = [o for o in I if o is not it]
        out = ROOT / "instruments" / it["slug"] / "index.html"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(page(it, others), encoding="utf-8", newline="\n")
        print("wrote", out.relative_to(ROOT))


if __name__ == "__main__":
    main()

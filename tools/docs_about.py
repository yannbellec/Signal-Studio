"""The "About the software" section of the documentation.

What Signal Studio is made of, the licences of every third-party component, how releases are
built, signed and checked, and exactly what the desktop app sends over the network.

The component list is docs/_data/about/components.json, a copy of the file the app itself shows
in Help > About Signal Studio (ui/src/views/about/thirdPartyComponents.json in the app
repository, written by scripts/generate_third_party_notices.py). Copy it again after each release
so the site and the app list the same components.
"""
from __future__ import annotations

import html
import json
import pathlib
from collections import Counter, OrderedDict

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA = ROOT / "docs" / "_data" / "about" / "components.json"

PAGES = [
    ("about-software",   "What Signal Studio is made of"),
    ("about-components", "Third-party components"),
    ("about-licences",   "Licences and notices"),
    ("about-releases",   "Releases, signing and checksums"),
    ("about-privacy",    "What the app sends"),
]

GROUPS = OrderedDict([
    ("Application", ("Native library", "Artwork")),
    ("Python runtime and packages", ("Python runtime", "Python package")),
    ("Interface", ("Web interface package", "Web library (vendored)")),
    ("Build and test tools", ("Build tool",)),
    ("Data used in examples", ("Data",)),
])


def _load() -> dict:
    return json.loads(DATA.read_text(encoding="utf-8"))


def esc(s: str) -> str:
    return html.escape(str(s or ""))


def link(url: str, text: str | None = None) -> str:
    if not url:
        return esc(text or "")
    shown = text if text is not None else url.replace("https://", "").replace("http://", "").rstrip("/")
    return f'<a class="link" href="{esc(url)}" rel="noopener">{esc(shown)}</a>'


def fmt(n: int) -> str:
    return f"{n:,}"


def callout(inner: str) -> str:
    return f'<div class="callout"><div>{inner}</div></div>'


def code(name: str, text: str) -> str:
    return ('<div class="code-block"><div class="code-head"><div class="code-head-left">'
            f'<span>{esc(name)}</span></div></div>'
            f'<pre class="code-body" style="margin:0">{esc(text)}</pre></div>')


# ----------------------------------------------------------------------------- pages
def page_software(d: dict) -> str:
    langs = d.get("languages", [])
    total = sum(l["lines"] for l in langs) or 1
    rows = "\n".join(
        f'  <tr><td><b>{esc(l["language"])}</b></td><td>{esc(l["role"])}</td>'
        f'<td style="text-align:right">{fmt(l["files"])}</td><td style="text-align:right">{fmt(l["lines"])}</td>'
        f'<td style="text-align:right">{100 * l["lines"] / total:.1f} %</td></tr>'
        for l in langs)
    comps = d["components"]
    shipped = [c for c in comps if c.get("shipped", True)]
    py = [c for c in comps if c["category"] == "Python package"]
    web = [c for c in comps if c["category"] == "Web interface package"]
    mne = next((c for c in comps if c["name"] == "mne"), {"version": "?"})
    juce = next((c for c in comps if c["name"] == "JUCE"), {"version": "?"})
    return f"""<p class="doc-lede">Signal Studio is one desktop application with three layers: a native
core written in C++, an interface written in TypeScript and shown in the system's web view, and
analysis cards written in Python that run in a Python interpreter shipped inside the app. This page
lists what each layer is made of. The same facts are in the app under
<b>Help &gt; About Signal Studio</b>.</p>

<h2 id="layers">The three layers</h2>
<table class="spec">
  <tr><th>Layer</th><th>Written in</th><th>Built on</th><th>Does</th></tr>
  <tr><td><b>Native core</b></td><td>C++17</td><td>JUCE {esc(juce["version"])}, HDF5, HighFive</td>
      <td>Windows and menus, file readers (EDF/BDF, BrainVision, EEGLAB, XDF, HDF5, CSV), the
      recording store and its cache, the fast C++ signal engine (filters, references, epochs),
      running the pipeline, the local assistant connection (MCP).</td></tr>
  <tr><td><b>Interface</b></td><td>TypeScript, CSS</td><td>React 19, Dockview, React Flow, Plotly,
      Monaco</td><td>The Builder canvas, card inspector, plots, Visualizer, Code tab, Preferences.
      Bundled into one HTML file and shown by WebView2 (Windows), WKWebView (macOS) or WebKitGTK
      (Linux).</td></tr>
  <tr><td><b>Analysis</b></td><td>Python 3.11</td><td>MNE-Python {esc(mne["version"])}, NumPy, SciPy,
      scikit-learn, PyTorch (CPU)</td><td>Every card that is not computed by the C++ engine: ICA,
      autoreject, PREP, ASR, time-frequency, connectivity, statistics, machine learning, figures.
      Card scripts are plain <code>.py</code> files you can read in <code>Resources/scripts</code>.</td></tr>
</table>

<h2 id="numbers">In numbers</h2>
<table class="spec">
  <tr><th>Third-party components distributed with the app</th><td>{fmt(len(shipped))}</td></tr>
  <tr><th>Python packages in the bundled interpreter</th><td>{fmt(len(py))}</td></tr>
  <tr><th>JavaScript packages behind the interface</th><td>{fmt(len(web))}</td></tr>
  <tr><th>Lines of Signal Studio's own code</th><td>{fmt(total)}</td></tr>
</table>

<h2 id="languages">Languages</h2>
<p>Lines of Signal Studio's own source, counted in the repository. Third-party code (JUCE,
vendored libraries, generated files, the built interface bundle) is not counted.</p>
<table class="spec">
  <tr><th>Language</th><th>Used for</th><th>Files</th><th>Lines</th><th>Share</th></tr>
{rows}
</table>

<h2 id="runtime">The bundled Python</h2>
<p>The app carries a complete CPython 3.11.9 with every package pinned to an exact version and
checked by SHA-256 when the runtime is built. On Windows it is the official Python.org build;
on macOS and Linux it is the relocatable build of the same version from python-build-standalone.
It is isolated from any Python, conda or virtual environment on your computer: it does not use
them and they do not see it.</p>
<p>The C++ engine and MNE-Python give the same results on the cards both can compute (filters agree
to about 1e-7 of the signal); a card's settings choose which engine runs it.</p>

<h2 id="editions">Editions</h2>
<table class="spec">
  <tr><th>Public edition</th><td>What you download. A curated set of cards that were tested end to
      end on real recordings, the Papers and Models libraries, no add-on instruments.</td></tr>
  <tr><th>Developer edition</th><td>Every card, including experimental ones, and the add-on
      instruments. Same code, built without the edition file.</td></tr>
</table>
<p>Your own cards (<a class="link" href="/docs/create/">Create your own</a>) work in both.</p>

<h2 id="platforms">Platforms</h2>
<table class="spec">
  <tr><th>Platform</th><th>Package</th><th>Requires</th></tr>
  <tr><td>Windows x64</td><td><code>.msi</code></td><td>Windows 10 or 11 (build 10240 or later),
      Microsoft Edge WebView2 runtime (part of Windows 11, installed by Edge on Windows 10),
      1.5 GB free disk space.</td></tr>
  <tr><td>macOS</td><td><code>.dmg</code></td><td>macOS 13 or later on Apple silicon (M1 or later).</td></tr>
  <tr><td>Linux x64</td><td><code>.deb</code>, <code>.tar.gz</code></td><td>Ubuntu 22.04 or newer,
      Debian 12, Fedora 38 or newer; <code>libgtk-3-0</code> and <code>libwebkit2gtk-4.1-0</code>.</td></tr>
</table>
<p>8 GB of memory is enough for typical recordings; long high-density recordings and deep-learning
cards use more.</p>
"""


def page_components(d: dict) -> str:
    comps = d["components"]
    parts = []
    toc = []
    for i, (title, cats) in enumerate(GROUPS.items()):
        rows = [c for c in comps if c["category"] in cats]
        if not rows:
            continue
        gid = f"g{i}"
        toc.append(f'<li><a class="link" href="#{gid}">{esc(title)}</a> ({fmt(len(rows))})</li>')
        body = "\n".join(
            f'  <tr><td><b>{link(c.get("url", ""), c["name"]) if c.get("url") else esc(c["name"])}</b></td>'
            f'<td>{esc(c["version"])}</td><td>{esc(c["license"])}</td>'
            f'<td>{esc(c.get("usage", ""))}'
            f'{(" <i>(" + esc(", ".join(c["platforms"])) + " only)</i>") if c.get("platforms") else ""}'
            f'{"" if c.get("shipped", True) else " <i>Not distributed with the app.</i>"}</td></tr>'
            for c in sorted(rows, key=lambda c: (c["category"], c["name"].lower())))
        parts.append(f"""<h2 id="{gid}">{esc(title)}</h2>
<table class="spec">
  <tr><th>Component</th><th>Version</th><th>Licence</th><th>Used for</th></tr>
{body}
</table>""")
    shipped = sum(1 for c in comps if c.get("shipped", True))
    return f"""<p class="doc-lede">Signal Studio is built on {fmt(shipped)} third-party components that are
distributed with it, plus the tools used to build and test it. Every one is listed below with the
exact version in the current release, its licence and its project page. The app shows the same list,
searchable, under <b>Help &gt; About Signal Studio &gt; Components</b>.</p>

<ul>
{chr(10).join(toc)}
</ul>

{callout("Versions of the Python packages are those of the Windows build. The Linux build uses the same "
         "versions unless a second version is shown. The full licence text of every component is in "
         "<code>THIRD_PARTY_NOTICES.txt</code>, installed with the app (see "
         '<a class="link" href="/docs/about-licences/">Licences and notices</a>).')}

{chr(10).join(parts)}
"""


def page_licences(d: dict) -> str:
    comps = [c for c in d["components"] if c.get("shipped", True)]
    counts = Counter(c["license"] for c in comps)
    rows = "\n".join(f"  <tr><td>{esc(k)}</td><td style=\"text-align:right\">{fmt(v)}</td></tr>"
                     for k, v in sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])))
    copyleft = [c for c in comps if any(t in c["license"] for t in ("GPL", "MPL"))]
    cl_rows = "\n".join(
        f'  <tr><td>{link(c.get("url", ""), c["name"])}</td><td>{esc(c["version"])}</td>'
        f'<td>{esc(c["license"])}</td><td>{esc(c.get("usage", ""))}</td></tr>' for c in copyleft)
    notices = [c for c in d["components"] if c.get("notice")]
    n_rows = "\n".join(f"  <tr><td>{esc(c['name'])}</td><td>{esc(c['notice'])}</td></tr>" for c in notices)
    return f"""<p class="doc-lede">Signal Studio is free software under the GNU Affero General Public
License, version 3 or later (AGPL-3.0-or-later). Its source code is public on
<a class="link" href="https://github.com/NeuraCrypt/signalstudio" rel="noopener">GitHub</a>. Each
third-party component inside it keeps its own licence.</p>

<h2 id="where">Where the licence texts are</h2>
<table class="spec">
  <tr><th>In the app</th><td>Help &gt; About Signal Studio &gt; Legal, or Help &gt; Third-Party Notices</td></tr>
  <tr><th>Windows</th><td><code>C:\\Program Files\\Signal Studio\\Resources\\legal\\</code></td></tr>
  <tr><th>macOS</th><td><code>Signal Studio.app/Contents/Resources/legal/</code></td></tr>
  <tr><th>Linux</th><td><code>/opt/signal-studio/Resources/legal/</code> and
      <code>/usr/share/doc/signal-studio/copyright</code></td></tr>
</table>
<p>The folder holds four files:</p>
<table class="spec">
  <tr><th><code>LICENSE.txt</code></th><td>The licence of Signal Studio: the project notice followed by the full text of the GNU AGPL
      v3 (also shown by the Windows installer).</td></tr>
  <tr><th><code>THIRD_PARTY_NOTICES.txt</code></th><td>Every component with its version, project page,
      copyright and the full text of its licence.</td></tr>
  <tr><th><code>PRIVACY.md</code></th><td>Every network request the app makes (<a class="link"
      href="/docs/about-privacy/">What the app sends</a>).</td></tr>
  <tr><th><code>CHANGELOG.md</code></th><td>What changed in each version.</td></tr>
</table>

<h2 id="agpl">The licence in plain words</h2>
<p>This summary helps you find your way; the licence text itself is what applies.</p>
<table class="spec">
  <tr><th>You may</th><td>Use Signal Studio for any purpose, on as many computers as you like; read and
      study its source code; change it; share copies, changed or not. Your results are yours.</td></tr>
  <tr><th>If you share it</th><td>Give the people you share it with the same freedoms: keep the licence and
      notices, and make the source code of your version available to them under the same licence.
      If you run a changed version as a service over a network, its users can ask for its source.</td></tr>
  <tr><th>No warranty</th><td>Signal Studio comes with no warranty, as the licence states.</td></tr>
  <tr><th>Research use</th><td>Signal Studio is not a medical device. It is not meant to diagnose,
      treat or prevent any disease, and its results must not be the only basis of a clinical
      decision.</td></tr>
  <tr><th>Your data</th><td>Stays on your computer. The app works offline; see
      <a class="link" href="/docs/about-privacy/">What the app sends</a>.</td></tr>
  <tr><th>Extensions</th><td>Cards, workflows and extensions from the marketplace belong to their
      authors and come with their own terms.</td></tr>
  <tr><th>Third-party components</th><td>Covered by their own licences, listed below.</td></tr>
</table>

<h2 id="count">Licences of the distributed components</h2>
<table class="spec">
  <tr><th>Licence</th><th>Components</th></tr>
{rows}
</table>
<p>Almost all are permissive licences (MIT, BSD, ISC, Apache 2.0, Zlib, PSF): they ask that the
copyright notice and licence text travel with the software, which is what
<code>THIRD_PARTY_NOTICES.txt</code> does.</p>

<h2 id="copyleft">Components under copyleft licences</h2>
<p>These licences are compatible with the GNU AGPL v3 that Signal Studio uses. The components are
distributed unmodified, as separate files that the bundled Python loads at run time; their source code
is available from their project pages.</p>
<table class="spec">
  <tr><th>Component</th><th>Version</th><th>Licence</th><th>Used for</th></tr>
{cl_rows}
</table>

<h2 id="juce">JUCE</h2>
<p>The application framework, JUCE, is dual-licensed under the AGPLv3 and the commercial JUCE licence.
Signal Studio uses JUCE under the AGPLv3, like the rest of the application. The libraries that JUCE
compiles into the app (zlib, libpng, the IJG JPEG library, HarfBuzz, SheenBidi, FLAC, Ogg Vorbis)
are listed with their own licences.</p>

<h2 id="notices">Required notices and data citations</h2>
<table class="spec">
  <tr><th>Component or data</th><th>Notice</th></tr>
{n_rows}
</table>

<h2 id="generated">How the list is made</h2>
<p>The notices are generated, not typed: a script reads the package lock of the interface, the
metadata of every package in the bundled Python, and a hand-kept list of the C++ libraries, runtimes,
vendored files and artwork, then writes <code>THIRD_PARTY_NOTICES.txt</code> and the list shown in
the app. It runs before each release and flags any licence that needs a human look (copyleft or
unknown) before the release can go out.</p>
"""


def page_releases(d: dict) -> str:
    return f"""<p class="doc-lede">Where releases come from, how versions are named, how to check that a
file is the one we published, and what to expect on first launch while the builds are not signed by
a commercial certificate.</p>

<h2 id="where">Where releases are published</h2>
<p>Every release is a GitHub release of the public repository
{link("https://github.com/NeuraCrypt/signalstudio-releases/releases", "NeuraCrypt/signalstudio-releases")}.
The <a class="link" href="/download/">download page</a> reads the same releases and offers the file
for your system. Each release carries a <code>SHA256SUMS</code> file and the notes of what changed;
the <a class="link" href="/changelog/">change log</a> collects them.</p>

<h2 id="versions">Version numbers</h2>
<table class="spec">
  <tr><th><code>0.9.0</code></th><td>A release. Major, minor, patch, following Semantic
      Versioning: a patch fixes, a minor adds, a major may change how pipelines are saved.</td></tr>
  <tr><th><code>0.9.0-beta.3</code></th><td>The third beta of 0.9.0. Betas are published as
      pre-releases and form the beta channel of the updater.</td></tr>
</table>
<p>The app shows its version in Help (bottom line of the menu) and in Help &gt; About Signal Studio,
with the build date and the source revision. Use <b>Copy</b> in the About window when you report a
problem: it copies the version, build, platform and engine in one block.</p>

<h2 id="files">Files of a release</h2>
<table class="spec">
  <tr><th>File</th><th>For</th><th>Size</th></tr>
  <tr><td><code>SignalStudio-&lt;version&gt;-windows-x64.msi</code></td><td>Windows 10 and 11, 64-bit</td><td>about 590 MB</td></tr>
  <tr><td><code>SignalStudio-&lt;version&gt;-macos-universal.dmg</code></td><td>macOS on Apple silicon</td><td>about 850 MB</td></tr>
  <tr><td><code>SignalStudio-&lt;version&gt;-linux-amd64.deb</code></td><td>Ubuntu and Debian</td><td>about 485 MB</td></tr>
  <tr><td><code>SignalStudio-&lt;version&gt;-linux-x64.tar.gz</code></td><td>Any recent x64 Linux, no installation</td><td>about 700 MB</td></tr>
  <tr><td><code>SHA256SUMS</code></td><td>Checksums of every file above</td><td>&lt; 1 KB</td></tr>
</table>
<p>The packages are large because each one carries the complete Python environment; nothing else is
downloaded at installation.</p>

<h2 id="verify">Check a download</h2>
<p>Compare the SHA-256 of the file you downloaded with the line for that file in
<code>SHA256SUMS</code>. They must be identical.</p>
{code("Windows (PowerShell)", 'Get-FileHash .\\SignalStudio-0.9.0-beta.3-windows-x64.msi -Algorithm SHA256')}
{code("macOS (Terminal)", 'shasum -a 256 SignalStudio-0.9.0-beta.3-macos-universal.dmg')}
{code("Linux", 'sha256sum -c SHA256SUMS --ignore-missing')}
<p>The updater inside the app does the same check before it runs a downloaded installer.</p>

<h2 id="signing">Signing and first launch</h2>
<table class="spec">
  <tr><th>Platform</th><th>Today</th><th>What you do the first time</th></tr>
  <tr><td>Windows</td><td>The installer is not yet signed with a commercial code-signing certificate.</td>
      <td>SmartScreen shows "Windows protected your PC": click <b>More info</b>, then <b>Run anyway</b>.</td></tr>
  <tr><td>macOS</td><td>The app is signed ad hoc: its contents are sealed, so macOS can tell it was not
      altered, but it is not yet notarized by Apple.</td>
      <td>Open the app once, close the warning, then go to <b>System Settings &gt; Privacy &amp; Security</b>
      and click <b>Open Anyway</b>. If macOS says the app "is damaged", the download is incomplete or
      altered: download it again and check its SHA-256.</td></tr>
  <tr><td>Linux</td><td>Packages are checked by <code>SHA256SUMS</code>.</td><td>Nothing.</td></tr>
</table>
{callout("Signing with a Developer ID (macOS) and an Authenticode certificate (Windows) is prepared in the "
         "build scripts and will remove these steps; the release notes will say when it happens.")}

<h2 id="install">Install, update, uninstall</h2>
<table class="spec">
  <tr><th>Windows</th><td>Run the <code>.msi</code>. It installs to <code>C:\\Program Files\\Signal Studio</code>
      and replaces any earlier version. Uninstall from <b>Settings &gt; Apps</b>.</td></tr>
  <tr><th>macOS</th><td>Open the <code>.dmg</code> and drag Signal Studio to Applications. Uninstall by
      moving it to the Trash.</td></tr>
  <tr><th>Linux</th><td><code>sudo apt install ./SignalStudio-&lt;version&gt;-linux-amd64.deb</code>, or unpack
      the <code>.tar.gz</code> and run <code>./signal-studio</code>. Uninstall with
      <code>sudo apt remove signal-studio</code>.</td></tr>
</table>
<p>Uninstalling keeps your own folders (preferences, your cards and workflows, exports), so nothing
of your work is lost. Delete them by hand to remove everything; their places are listed on
<a class="link" href="/docs/about-privacy/#files">What the app sends</a>.</p>

<h2 id="updates">Updates</h2>
<p>Once a day at most, the app asks <code>eeg.studio</code> whether a newer version exists, sending only
its own version number. When one exists, a banner offers to install it; nothing is installed without
your click. Turn the check off in <b>Help &gt; About Signal Studio &gt; Privacy</b>, or for every user of
a computer with the environment variable <code>SIGNALSTUDIO_NO_UPDATE_CHECK=1</code>.</p>
"""


def page_privacy(d: dict) -> str:
    return """<p class="doc-lede">Your recordings, pipelines and results stay on your computer. The app
has no telemetry, no usage statistics, no crash reporting and no advertising. This page lists every
request it makes, and every place it writes files. The same list ships with the app as
<code>PRIVACY.md</code> and is shown in Help &gt; About Signal Studio &gt; Privacy.</p>

<h2 id="never">What never leaves your computer</h2>
<ul>
  <li>Recordings in any format, and anything in their headers: names, dates, channel labels, events.</li>
  <li>Pipelines, card settings, results, figures and exports.</li>
  <li>File and folder paths.</li>
  <li>Which cards, views or menus you use, and how often.</li>
</ul>

<h2 id="requests">Every network request</h2>
<table class="spec">
  <tr><th>When</th><th>To</th><th>What is sent</th></tr>
  <tr><td>Once a day at most, at start-up (can be turned off)</td><td><code>eeg.studio</code></td>
      <td>The installed version number, in a request for the latest release. No identifier, no account.</td></tr>
  <tr><td>You install an update</td><td><code>eeg.studio</code>, then <code>github.com</code></td>
      <td>The download of the installer, checked against its published SHA-256 before it runs.</td></tr>
  <tr><td>You search or install from the marketplace, or install a paper</td><td><code>eeg.studio</code></td>
      <td>Your search terms and the item you chose.</td></tr>
  <tr><td>You download an OpenNeuro dataset</td><td><code>openneuro.org</code> and its file storage</td>
      <td>The dataset and the files you selected.</td></tr>
  <tr><td>A card needs a public template the first time (for example the fsaverage head model)</td>
      <td>MNE-Python data hosts (<code>osf.io</code>)</td><td>A plain download request; the file is then kept.</td></tr>
  <tr><td>You use an AI card or the AI chat with a cloud provider</td><td>The provider you configured
      (Anthropic, OpenAI or Google)</td><td>Your messages and what you choose to attach. Your API key stays
      on your computer (encrypted with your Windows account on Windows). With Ollama, nothing leaves
      your computer.</td></tr>
  <tr><td>You open a link</td><td>That website, in your browser</td><td>A normal visit.</td></tr>
</table>
<p>Any server sees the IP address a request comes from; we do not store it against anything.</p>

<h2 id="turn-off">Turning off the update check</h2>
<table class="spec">
  <tr><th>For you</th><td>Help &gt; About Signal Studio &gt; Privacy &gt; <b>Check for updates once a day</b>.</td></tr>
  <tr><th>For every user of a computer</th><td>Set the environment variable
      <code>SIGNALSTUDIO_NO_UPDATE_CHECK=1</code> (for example by group policy). The switch in the app then
      shows that the administrator turned it off.</td></tr>
</table>

<h2 id="local">Local connections</h2>
<p>The app listens on <code>127.0.0.1</code>, this computer only, for the optional AI assistant
connection (MCP). A request needs a token written in your user folder; other computers cannot
connect.</p>

<h2 id="files">Files the app writes</h2>
<table class="spec">
  <tr><th>Where</th><th>What</th></tr>
  <tr><td>Windows <code>%APPDATA%\\Signal Studio</code><br>macOS <code>~/Library/Signal Studio</code><br>
      Linux <code>~/.config/Signal Studio</code></td><td>Preferences, your cards, workflows and
      extensions, installed papers, update settings, add-on instrument licences, the MCP token.</td></tr>
  <tr><td><code>Documents/Signal Studio/exports</code></td><td>Exports, unless you choose another folder.</td></tr>
  <tr><td>The import cache folder (Preferences &gt; Import)</td><td>Fast copies of imported
      recordings, so they open again quickly.</td></tr>
</table>

<h2 id="instruments">Add-on instruments</h2>
<p>A licence for a paid add-on instrument is tied to your computer by a machine code: a one-way
SHA-512 hash of the system's device identifier, computed on your computer. You send it yourself when
you buy a licence; the app never sends it.</p>

<h2 id="website">The website</h2>
<p>The eeg.studio website and accounts have their own policy:
<a class="link" href="/privacy/">Privacy policy</a>.</p>
"""


def pages() -> dict[str, tuple[str, str]]:
    d = _load()
    titles = dict(PAGES)
    return {
        "about-software": (page_software(d), titles["about-software"]),
        "about-components": (page_components(d), titles["about-components"]),
        "about-licences": (page_licences(d), titles["about-licences"]),
        "about-releases": (page_releases(d), titles["about-releases"]),
        "about-privacy": (page_privacy(d), titles["about-privacy"]),
    }

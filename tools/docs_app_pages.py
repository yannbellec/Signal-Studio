"""The hand-written pages of the documentation, in plain words.

Written for someone who has never used the app, and maybe never processed EEG.
Rules we try to keep: short sentences, common words, one idea at a time, say what the
reader will see on the screen, say it when we are not sure or when something is missing.
"""
import html

import docs_app_svg as svg
from docs_app_cards import CARDS, FAMILIES

IMG = "/assets/img/app"


def shot(name, alt, caption, wide=True):
    return (f'<figure class="doc-fig{" wide" if wide else ""}"><picture>'
            f'<source srcset="{IMG}/{name}.avif" type="image/avif" />'
            f'<img src="{IMG}/{name}.webp" alt="{html.escape(alt)}" loading="lazy" decoding="async" />'
            f'</picture><figcaption>{caption}</figcaption></figure>')


def note(t, kind="note"):
    return f'<div class="callout {kind}"><div>{t}</div></div>'


def tool(name, **attrs):
    a = " ".join(f'data-{k}="{html.escape(str(v))}"' for k, v in attrs.items())
    return f'<div class="doc-tool-box" data-tool="{name}" {a}><noscript>This small tool needs JavaScript.</noscript></div>'


def code(name, text):
    return ('<div class="code-block"><div class="code-head"><div class="code-head-left">'
            f'<span>{html.escape(name)}</span></div></div>'
            f'<pre class="code-body" style="margin:0">{html.escape(text)}</pre></div>')


def keys(*k):
    return " + ".join(f"<kbd>{html.escape(x)}</kbd>" for x in k)


def card_link(cid, label=None):
    c = next(x for x in CARDS if x["id"] == "signalstudio." + cid)
    slug = cid.replace("_", "-")
    return f'<a class="link" href="/docs/card/{slug}/">{html.escape(label or c["name"])}</a>'


P = {}

# =========================================================================== start
P["overview"] = ("What Signal Studio is", f'''
<p class="doc-lede">Signal Studio is a program to clean and study EEG recordings. You do it with
cards on a big table, not with code. It runs on your computer, it is free, and it is still in beta.</p>

<h2 id="idea">The idea in two minutes</h2>
<p>An EEG recording is a long list of numbers, one list per electrode. Before you can say
anything about it, you have to clean it: remove slow drifts, remove the power line hum,
remove eye blinks, cut it around the moments that matter, and so on.</p>
<p>Usually people do this with scripts in MATLAB or Python. It works, but you need to know how
to code, and later it is hard to see what was done.</p>
<p>In Signal Studio each step is a <b>card</b>. You put cards on the canvas and you link them
with wires, from left to right. That chain of cards is your <b>pipeline</b>. You press
<b>Run</b> and every card does its step, in order.</p>
{shot("pipeline", "Three cards linked by wires: Band Pass, Notch and CAR", "Three cards linked together. Each card shows its settings on its face.")}

<h2 id="what">What you can do with it</h2>
<ul>
  <li>Open most EEG files (EDF, BDF, BrainVision, EEGLAB, FIF, CSV, XDF and more).</li>
  <li>Look at the raw signal, scroll it, zoom in.</li>
  <li>Filter, re-reference, remove artifacts with ICA, ASR or AutoReject.</li>
  <li>Cut epochs around events, average them, measure ERPs.</li>
  <li>Look at spectra, time-frequency maps and connectivity.</li>
  <li>Compare conditions with t-tests or cluster permutation tests.</li>
  <li>Train machine learning and deep learning models (SVM, Riemann, FBCSP, EEGNet...).</li>
  <li>Start from a ready-made workflow, or from a published paper that we rebuilt card by card.</li>
  <li>Ask an AI assistant to build or explain a pipeline for you, if you want to.</li>
</ul>

<h2 id="see">You can see what each step really did</h2>
<p>Every setting that changes the result is on the card. When a setting says "auto", the
app shows the number it really used. And the <a class="link" href="/docs/gears/">Gears</a>
tab opens a card and shows every small operation inside it.</p>

<h2 id="local">Your data stays on your computer</h2>
<p>You do not need an account. Your recordings are read and written on your own disk.
The app never uploads them. The only exception is if you choose to use a cloud AI card
and send it something: then that part goes to the AI company you picked.</p>

<h2 id="beta">It is a beta</h2>
<p>Some things are not finished, and some are surely broken in ways we did not see yet.
If something looks wrong, please tell us on <a class="link" href="/community/">the forum</a>
or on GitHub. We read everything.</p>

<h2 id="next">Where to go next</h2>
<p>First <a class="link" href="/docs/install/">install it</a>. Then take
<a class="link" href="/docs/tour/">the tour of the window</a> and follow
<a class="link" href="/docs/first-pipeline/">your first pipeline</a>. It takes about fifteen minutes.</p>
''')

P["install"] = ("Install", f'''
<p class="doc-lede">Download the file for your computer from the <a class="link" href="/download/">download
page</a>, then open it. You do not need to install Python or anything else: it is all inside.</p>

<h2 id="windows">Windows</h2>
<ol>
  <li>Download the <code>.msi</code> file.</li>
  <li>Double-click it and follow the steps.</li>
  <li>Windows may show a blue window that says it protected your PC. This is because the
  installer is not signed yet. Click <b>More info</b>, then <b>Run anyway</b>.</li>
</ol>
<p>It needs Windows 10 or 11, 64 bit. 8 GB of memory is a good minimum.</p>

<h2 id="mac">macOS</h2>
<ol>
  <li>Download the <code>.dmg</code> file and open it.</li>
  <li>Drag Signal Studio into Applications.</li>
  <li>The first time, right-click the app and choose <b>Open</b>. The app is not notarised by Apple
  yet, so a normal double-click is refused the first time.</li>
</ol>

<h2 id="linux">Linux</h2>
<p>There is a <code>.deb</code> package for Ubuntu 22.04 and newer and Debian 12, and a portable
<code>.tar.gz</code>. Linux is the least tested of the three. If it does not start, please tell us
what you see in the terminal.</p>

<h2 id="check">Check your download (optional)</h2>
<p>The download page lists a SHA-256 for each file. If you want to be sure the file is the
real one, compare it:</p>
{code("Windows (PowerShell or cmd)", "certutil -hashfile SignalStudio.msi SHA256")}
{code("macOS or Linux", "shasum -a 256 SignalStudio.dmg")}

<h2 id="where">Where your things are saved</h2>
<table class="spec">
  <tr><th>What</th><th>Where (Windows)</th></tr>
  <tr><td>Your own cards</td><td><code>%APPDATA%\\Signal Studio\\cards\\user\\</code></td></tr>
  <tr><td>Your workflows</td><td><code>%APPDATA%\\Signal Studio\\workflows\\user\\</code></td></tr>
  <tr><td>Extensions</td><td><code>%APPDATA%\\Signal Studio\\extensions\\user\\</code></td></tr>
  <tr><td>Downloaded papers</td><td><code>%APPDATA%\\Signal Studio\\papers\\user\\</code></td></tr>
  <tr><td>Exports</td><td>your <code>Documents</code> folder, unless you choose another place</td></tr>
</table>
<p>The work folder and the import cache can be changed in
<a class="link" href="/docs/preferences/">Preferences</a>.</p>

<h2 id="updates">Updates</h2>
<p>The app can tell you when a new version exists. It does not install anything without asking you.</p>

<h2 id="remove">Uninstall</h2>
<p>On Windows, use <b>Settings, Apps</b>, like any program. Your own cards and workflows stay
in the folders above, so delete them by hand if you want everything gone.</p>
''')

P["tour"] = ("A tour of the window", f'''
<p class="doc-lede">The window looks busy the first time. In fact there are only a few parts.
This page names them, so the other pages make sense.</p>

{svg.figure(svg.window_layout(), "A sketch of the main window. The real one is dark and has more icons, but the parts are the same.")}

<figure class="doc-fig wide"><img src="/assets/img/docs/window-empty.webp" alt="The real window right after start" loading="lazy" decoding="async" /><figcaption>The real window right after start, before you open anything.</figcaption></figure>

<h2 id="menus">1. The menus</h2>
<p>At the very top: <b>File</b> (open, save, import, export, preferences), <b>Edit</b> (undo,
copy, paste), <b>View</b> (grid style, channel grouping), <b>Visualizer</b> (which recording to
show), <b>Builder</b> (new card, save graph, connect Claude Desktop), <b>Window</b> and <b>Help</b>. Every item is explained on <a class="link" href="/docs/menus/">every menu, item by item</a>.</p>

<h2 id="toolbar">2. The tool bar</h2>
<p>Under the menus: the mouse tools (select, move the canvas, cut wires...), the zoom, and undo and redo.</p>

<h2 id="tabs">3. The tabs</h2>
<table class="spec">
  <tr><th>Tab</th><th>What it shows</th></tr>
  <tr><td><b>Builder</b></td><td>The canvas with your cards. This is where you spend most of your time.</td></tr>
  <tr><td><b>Gears</b></td><td>The inside of one card: every small operation and the real value it used. <a class="link" href="/docs/gears/">More</a></td></tr>
  <tr><td><b>Relation</b></td><td>A map of the files you imported and the folders they are in.</td></tr>
  <tr><td><b>Visualizer</b></td><td>The raw signal, channel by channel, like a classic EEG viewer. <a class="link" href="/docs/data-visualizer/">More</a></td></tr>
  <tr><td><b>Code</b></td><td>A code editor for your own cards. <a class="link" href="/docs/code-tab/">More</a></td></tr>
  <tr><td><b>AI</b></td><td>The chat with an AI assistant, if you placed an AI card. <a class="link" href="/docs/ai-assistants/">More</a></td></tr>
</table>
<p>You can drag a tab to put two views side by side. {keys("Ctrl", "1")}, {keys("Ctrl", "2")} and
{keys("Ctrl", "3")} jump to Builder, Gears and Visualizer.</p>

<h2 id="rail">4. The side rail and its panels</h2>
<p>The thin column of icons on the left opens a panel: Files, Cards, Market, Model Library,
Workflows, Composites, Datasets, Favorites, Help and Console. Each one is explained on
<a class="link" href="/docs/builder-panels/">the side panels</a> page, and each panel has its own page in <b>The window</b> section. {keys("Ctrl", "B")} hides or shows the panel.</p>

<h2 id="canvas">5. The canvas</h2>
<p>The big grid. Cards sit on it, linked by wires. The settings of a card are on its face,
so you change them right there. The <b>Run</b> button is at the top right of the canvas.</p>
{shot("builder", "The Builder tab with seven cards from an EEG file to a PSD", "The Builder tab: a recording on the left, then Band Pass, Notch, CAR, Read Events, Epoching and PSD Welch.")}
''')

P["first-pipeline"] = ("Your first pipeline", f'''
<p class="doc-lede">From an empty canvas to a spectrum, in eight small steps. Tick each step when it is
done. Your ticks stay if you leave the page and come back.</p>
{note("You need a recording. If you have none, open the <b>Datasets</b> panel on the left and download one of the public OpenNeuro datasets. <b>SRM Resting-State EEG</b> is a good first one.")}

<div data-tutorial="first-pipeline">
  <div class="tut-step" data-step="1">
    <h3>Open a recording</h3>
    <p>Drag your EEG file from your folder onto the canvas. Or use <b>File, Import...</b>. A green
    card with the file name appears. That card is your recording.</p>
  </div>
  <div class="tut-step" data-step="2">
    <h3>Look at it</h3>
    <p>Open the <b>Visualizer</b> tab ({keys("Ctrl", "3")}). Scroll a little. Look for channels that are flat,
    or much bigger than the others, or very slow waves. You do not need to fix anything yet, just look.</p>
  </div>
  <div class="tut-step" data-step="3">
    <h3>Add a High Pass</h3>
    <p>Go back to the Builder ({keys("Ctrl", "1")}). Open the <b>Cards</b> panel, find <b>High Pass</b>
    ({keys("Ctrl", "F")} helps) and drag it next to your recording. Drag a wire from the small dot on the right of the
    recording card to the dot on the left of High Pass. Set the cutoff to <b>0.5 Hz</b>.</p>
  </div>
  <div class="tut-step" data-step="4">
    <h3>Add a Notch</h3>
    <p>Add <b>Notch</b> after High Pass and link it. Set the cutoff to 50 Hz in Europe, Asia and Africa,
    or 60 Hz in the Americas.</p>
  </div>
  <div class="tut-step" data-step="5">
    <h3>Add a reference</h3>
    <p>Add <b>CAR</b> after Notch. It subtracts the mean of all electrodes. If your recording has only
    a few electrodes, skip this step.</p>
  </div>
  <div class="tut-step" data-step="6">
    <h3>Cut the recording into pieces</h3>
    <p>For a resting recording, add <b>Fixed-Length Epochs</b> (3 s pieces). If your recording has
    events, add <b>Read Events</b> then <b>Epoching</b> instead.</p>
  </div>
  <div class="tut-step" data-step="7">
    <h3>Add a spectrum</h3>
    <p>Add <b>PSD Welch</b> at the end. Leave the settings as they are.</p>
  </div>
  <div class="tut-step" data-step="8">
    <h3>Run, then save</h3>
    <p>Press <b>Run</b> (or {keys("Ctrl", "R")}). Wait for the cards to finish; the <b>Console</b> panel says
    what is happening. Open the PSD card to see the spectrum. You should see a bump around 10 Hz
    (alpha), stronger with eyes closed. Then save with {keys("Ctrl", "S")}. The file you save is your whole
    pipeline: you can open it again later, or send it to someone.</p>
  </div>
</div>

<h2 id="next">If it did not work</h2>
<p>Look at the <b>Console</b> panel first: it says which card stopped and why. Then see
<a class="link" href="/docs/troubleshooting/">when something goes wrong</a>.</p>
''')

P["concepts"] = ("Words you will see", f'''
<p class="doc-lede">A few words come back on every page. Here they are, in simple terms. Hover a dotted
word anywhere in these docs to see its meaning.</p>

<h2 id="recording">Recording, channel, sample</h2>
<p>A <b>recording</b> is one EEG file. It has several <b>channels</b>, usually one per electrode
(Fz, Cz, Pz...). Each channel is a long list of numbers called <b>samples</b>. The
<b>sample rate</b> says how many samples there are per second: 250 Hz means 250 numbers per second.</p>

<h2 id="event">Event</h2>
<p>A mark in time inside the recording, like "a sound was played here" or "the person pressed the
button". Events have a code (a number) or a name. They are also called triggers or markers.</p>

<h2 id="epoch">Epoch</h2>
<p>A short piece of the recording cut around one event, for example from 0.2 s before to 0.8 s after.
You usually get one epoch per event. Averaging many epochs of the same kind gives an <b>ERP</b>.</p>
{svg.figure(svg.epoch_timeline(), "One epoch. The grey part before the event is the baseline, used to set the zero.")}

<h2 id="card">Card</h2>
<p>One step of the analysis: a filter, a re-reference, an epoching, a plot... It has inputs on the
left, outputs on the right, and its settings on its face.</p>
{svg.figure(svg.card_anatomy(), "The parts of a card.")}

<h2 id="wire">Wire and port</h2>
<p>The small dots on the sides of a card are <b>ports</b>. You drag a <b>wire</b> from an output port
to an input port to say "this card gets its data from that one". Some ports only accept some kinds
of data. The app refuses a wire that does not fit, and tells you why.</p>

<h2 id="pipeline">Pipeline, graph, workflow</h2>
<p>All your cards and wires together. The app saves it as a graph file. A <b>workflow</b> is a
pipeline someone made for you, ready to place on the canvas.</p>

<h2 id="run">Run</h2>
<p>Pressing Run makes every card do its work, in the right order. The app decides the order with
a few fixed rules, explained in <a class="link" href="/docs/wf-pipeline/">how a run works</a>.</p>

<h2 id="monitor">Monitor</h2>
<p>A card that only shows something (a spectrum, a head map...). It never changes your data.</p>

<h2 id="native">Native card and Python card</h2>
<p>Some cards are written in C++ inside the app (filters, CAR, ICA): they are very fast. Others run
in the Python that comes with the app (MNE, scikit-learn, PyTorch). You do not need to care, except
for one rule about their order, explained in <a class="link" href="/docs/wf-pipeline/">how a run works</a>.</p>
''')

# =========================================================================== data
P["data-open"] = ("Open a recording", f'''
<p class="doc-lede">The easiest way: drag the file from your folder onto the canvas. That is all.</p>

<h2 id="ways">Three ways to open a file</h2>
<ol>
  <li><b>Drag and drop</b> the file on the canvas or on the Files panel.</li>
  <li><b>File, Import...</b> opens the import window, with more options.</li>
  <li><b>File, Open</b> has one entry per format (CSV, XDF, EEGLAB, BrainVision, EDF/BDF, HDF5).</li>
</ol>
<p>The app reads the file once and keeps a fast copy in its cache. The next time you open the same
file, it reuses that copy, so it opens much faster. You can turn this off in
<a class="link" href="/docs/preferences/">Preferences, Import</a>.</p>

<h2 id="pairs">Files that come in pairs</h2>
<p>Some formats are split in several files. Keep them in the same folder, with the same name:</p>
<table class="spec">
  <tr><th>Format</th><th>Open this one</th><th>It also needs</th></tr>
  <tr><td>BrainVision</td><td><code>.vhdr</code></td><td><code>.eeg</code> and <code>.vmrk</code></td></tr>
  <tr><td>EEGLAB</td><td><code>.set</code></td><td><code>.fdt</code> if the data is in a separate file</td></tr>
</table>

<h2 id="many">Many files at once</h2>
<p>You can drop a whole folder or several files. They all appear in the <b>Files</b> panel. The
pipeline runs on the selected recording, and some cards (like Cohort Collector) can run on all of them.</p>

<h2 id="unload">Close a recording</h2>
<p><b>File, Unload Current File</b>.</p>

<h2 id="relation">The Relation tab</h2>
<p>When you import many files, the <b>Relation</b> tab draws them as a map, grouped by folder. Click a
file to select it, double-click to open it.</p>
''')

FORMATS = [
    ("EDF / EDF+", ".edf", "Very common. Clinical systems, sleep, many public datasets."),
    ("BDF", ".bdf", "BioSemi. Like EDF but 24 bit."),
    ("BrainVision", ".vhdr + .eeg + .vmrk", "Brain Products. Open the .vhdr."),
    ("EEGLAB", ".set (+ .fdt)", "EEGLAB in MATLAB. Events and channel positions are read too."),
    ("MNE / Neuromag", ".fif, .fif.gz", "MNE-Python files, also Elekta / MEGIN."),
    ("XDF", ".xdf", "Lab Streaming Layer recordings."),
    ("Neuroscan", ".cnt", "Neuroscan continuous files."),
    ("Curry", ".cdt", "Compumedics Curry."),
    ("EGI", ".mff, .egi", "Magstim EGI (MFF folders)."),
    ("GDF", ".gdf", "General Data Format, used in BCI competitions."),
    ("Persyst", ".lay + .dat", "Clinical layout files."),
    ("MEF", ".mefd", "Multiscale Electrophysiology Format."),
    ("HDF5", ".h5, .hdf5", "The app's own fast format, also used for its cache."),
    ("CSV", ".csv", "A table: one column per channel. You will be asked for the sample rate."),
]
P["data-formats"] = ("File formats", '''
<p class="doc-lede">The app opens these formats. Most of them are read with MNE-Python, which comes with
the app.</p>
<table class="spec"><tr><th>Format</th><th>Files</th><th>Notes</th></tr>''' + "".join(
    f'<tr><td><b>{a}</b></td><td><code>{html.escape(b)}</code></td><td>{html.escape(c)}</td></tr>' for a, b, c in FORMATS) + '''
</table>
<h2 id="save">Formats you can save to</h2>
<p>With <b>File, Export</b> or the <a class="link" href="/docs/card/export-data/">Export Data</a> card:
CSV, EDF, EEGLAB .set and MNE .fif. Epochs can be saved as FIF. The app can also write HDF5.</p>
<h2 id="missing">Your format is missing?</h2>
<p>Tell us on the forum with the name of the system that made the file. Often MNE can read it and we
only need to add it to the list.</p>
''')

DATASETS = [
    ("UCSD PD Resting State", "BioSemi .bdf", "Resting EEG, Parkinson's patients and healthy controls."),
    ("NeuroEPO Multisession", ".edf", "Several sessions per person."),
    ("SRM Resting-State EEG", "64 channels, .edf", "A clean resting recording. Good to start with."),
    ("ToonFaces EEG", ".edf", "Faces and cartoon faces."),
    ("Film Clips Affective EEG", ".edf", "People watching film clips."),
    ("MNE Sample (Auditory)", "Neuromag .fif", "The classic MNE sample data: sounds and pictures."),
    ("EEG Meditation Study", "BioSemi .bdf", "Meditation and mind wandering."),
    ("Reward Biases Reactivation", ".edf", "A large subject. The download is big."),
]
P["data-datasets"] = ("Public datasets", '''
<p class="doc-lede">The <b>Datasets</b> panel can download real recordings from OpenNeuro, a free public
archive. You do not need your own data to learn the app.</p>
<h2 id="list">What is in the list</h2>
<table class="spec"><tr><th>Dataset</th><th>Format</th><th>About</th></tr>''' + "".join(
    f'<tr><td><b>{a}</b></td><td>{html.escape(b)}</td><td>{html.escape(c)}</td></tr>' for a, b, c in DATASETS) + '''
</table>
<h2 id="how">How to use it</h2>
<ol>
  <li>Open the <b>Datasets</b> panel from the side rail.</li>
  <li>Click a dataset to read about it. Choose one participant or the whole set.</li>
  <li>Download. The size is shown before you start. Some sets are several gigabytes.</li>
  <li>When it is done, it appears under <b>Imported</b>. Drag it on the canvas.</li>
</ol>
<p>The download folder can be changed in <a class="link" href="/docs/preferences/">Preferences, Import</a>.
Each dataset has its own license on OpenNeuro. Please cite the dataset if you publish with it.</p>
''')

P["data-visualizer"] = ("Look at the raw signal", f'''
<p class="doc-lede">The <b>Visualizer</b> tab shows your recording like a classic EEG viewer: one line per
channel, time going to the right.</p>
{shot("viz", "The Visualizer tab with 19 channels from Fp1 to O1", "The Visualizer. Each line is one electrode. Here you can see a strong alpha rhythm on every channel.", wide=False)}

<h2 id="move">Move around</h2>
<ul>
  <li>Scroll the mouse wheel to move in time. Use the scroll bar at the bottom for big jumps.</li>
  <li>Zoom with {keys("Ctrl", "+")} and {keys("Ctrl", "-")}, or with the zoom tools.</li>
  <li>Hold <kbd>Shift</kbd> and drag to pan. The speed of all this can be set in <a class="link" href="/docs/preferences/">Preferences, Navigation &amp; Zoom</a>.</li>
</ul>

<h2 id="look">What to look for</h2>
<table class="spec">
  <tr><th>You see</th><th>It is probably</th><th>Card that helps</th></tr>
  <tr><td>A flat line</td><td>A dead electrode</td><td>{card_link("manual_interpolation")} or {card_link("drop_channels")}</td></tr>
  <tr><td>Big slow waves going up and down</td><td>Drift, sweat</td><td>{card_link("high_pass")}</td></tr>
  <tr><td>A thick fuzzy line everywhere</td><td>Power line hum</td><td>{card_link("notch")}</td></tr>
  <tr><td>Big bumps on the front channels (Fp1, Fp2)</td><td>Eye blinks</td><td>{card_link("ica")}</td></tr>
  <tr><td>Fast spiky noise on side channels</td><td>Muscle (jaw, neck)</td><td>{card_link("low_pass")}, {card_link("asr")}</td></tr>
  <tr><td>A ~10 Hz wave at the back of the head</td><td>Alpha rhythm. This is brain, keep it!</td><td></td></tr>
</table>

<h2 id="view">Change how it looks</h2>
<p>The <b>View</b> menu changes the grid behind the lines and groups channels (every 2, 4, 6... channels).
The <b>Visualizer</b> menu chooses which recording is shown when several are open.</p>
''')

P["data-events"] = ("Events and markers", f'''
<p class="doc-lede">Events are the marks in time that say what happened during the recording. Most
analyses need them. Here is how to get them right.</p>

<h2 id="read">1. Read them</h2>
<p>Put {card_link("event_read")} after your recording. It reads the events stored in the file. If your
events are in a separate file (for example a .csv from your stimulus program), choose
<b>Import</b> in the card and pick that file.</p>

<h2 id="name">2. Give them names</h2>
<p>Codes like 11, 12, 21 are hard to remember. {card_link("event_mapper")} turns them into names like
"target" and "standard". You can also merge several codes into one name, or drop the ones you do not need.</p>
<p>A rule can also look at the next event. For example: "keep a target only if it is followed by a
correct-answer event between 200 and 1000 ms". This is how many ERP studies keep only correct trials.</p>

<h2 id="shift">3. Fix the delay (if you know it)</h2>
<p>Screens and sound cards are a little late. If you know the delay of your setup, put it in
{card_link("latency_shifter")} so your ERPs land at the right time.</p>

<h2 id="use">4. Use them</h2>
<p>{card_link("epoching")} cuts epochs around them. Machine learning uses them as labels with
{card_link("label_extractor")}.</p>

{note("<b>No events found?</b> Some files keep events in a special channel (often called STI, Status or Trigger). Others use annotations. Open the file in the Visualizer and look for marks. If you see none, the events may be in a separate file from your experiment.", "warn")}
''')

# =========================================================================== builder
P["builder"] = ("The canvas", f'''
<p class="doc-lede">The Builder tab is where you build your pipeline. Everything is done with the
mouse: drag cards, drag wires, change settings on the cards.</p>

<h2 id="add">Add a card</h2>
<ul>
  <li>Drag it from the <b>Cards</b> panel onto the canvas.</li>
  <li>Or click it in the panel: it lands in the middle of the view.</li>
  <li>Or use {keys("Ctrl", "F")} to search the card list by name.</li>
</ul>

<h2 id="wire">Link two cards</h2>
<p>Press on the dot on the right side of a card (an output), drag to the dot on the left of the next card
(an input), and release. A wire appears. If the two ports do not fit together, the wire is refused and a
short message says why.</p>
<p>Some cards have two inputs, <b>IN A</b> and <b>IN B</b> (for example the t-test or Concatenate Epochs).
Some machine learning cards have special ports (DATA, TARGET, MODEL). Their names are written next to the dots.</p>

<h2 id="settings">Change a setting</h2>
<p>Settings are on the face of the card. Click the small arrows to step a number, or click the number
to type it. Menus open with a click. On some cards, hovering a setting shows a short explanation.</p>

<h2 id="select">Select, move, copy, delete</h2>
<table class="spec">
  <tr><th>To</th><th>Do</th></tr>
  <tr><td>Select several cards</td><td>Drag a box around them, or {keys("Ctrl", "A")} for all</td></tr>
  <tr><td>Move</td><td>Drag the title of a card</td></tr>
  <tr><td>Copy and paste</td><td>{keys("Ctrl", "C")} then {keys("Ctrl", "V")}</td></tr>
  <tr><td>Duplicate</td><td>{keys("Ctrl", "D")}</td></tr>
  <tr><td>Delete</td><td><kbd>Delete</kbd> or <kbd>Backspace</kbd></td></tr>
  <tr><td>Undo, redo</td><td>{keys("Ctrl", "Z")}, {keys("Ctrl", "Shift", "Z")}</td></tr>
  <tr><td>See the whole pipeline</td><td>{keys("Ctrl", "0")}</td></tr>
</table>

<h2 id="menu">Right-click</h2>
<p>Right-click a card to copy, cut, duplicate or delete it, to export its figure (SVG, PNG, CSV or a
Python script), to export the card itself, to open it in the Code tab, or to pack the selected cards into a
<a class="link" href="/docs/composites/">composite</a>. On your own cards there is also
<b>Publish on eeg.studio...</b>. Right-click the empty canvas to paste or to create a new card.</p>

<h2 id="view-out">VIEW OUT, the small dot under a card</h2>
<p>Many cards have a dot at the bottom called <b>VIEW OUT</b>. Link it to a monitor card (PSD Monitor,
Topo Monitor...) to watch what comes out of that card. It does not change the pipeline.</p>
''')

P["builder-panels"] = ("The side panels", '''
<p class="doc-lede">The icons on the left of the window each open a panel. Here is what each one does.</p>
<table class="spec">
  <tr><th>Panel</th><th>What you find there</th></tr>
  <tr><td><a class="link" href="/docs/panel-files/"><b>Files</b></a></td><td>The recordings you opened. Click one to select it. Drop more files here.</td></tr>
  <tr><td><a class="link" href="/docs/panel-cards/"><b>Cards</b></a></td><td>Every card, sorted by family, with a search box. Drag a card to the canvas. Your own cards are here too.</td></tr>
  <tr><td><a class="link" href="/docs/panel-market/"><b>Market</b></a></td><td>Cards, workflows and extensions shared on eeg.studio. Download one and it is installed.</td></tr>
  <tr><td><a class="link" href="/docs/panel-model-library/"><b>Model Library</b></a></td><td>Ready-made machine learning and deep learning models (SVM, Riemann, FBCSP, xDAWN, EEGNet...). <a class="link" href="/docs/model-catalog/">List</a></td></tr>
  <tr><td><a class="link" href="/docs/panel-workflows/"><b>Workflows</b></a></td><td>Ready-made pipelines, the ones you installed, and the <b>Papers</b> tab. <a class="link" href="/docs/library-workflows/">More</a></td></tr>
  <tr><td><a class="link" href="/docs/panel-composites/"><b>Composites</b></a></td><td>Groups of cards saved as one card. <a class="link" href="/docs/composites/">More</a></td></tr>
  <tr><td><a class="link" href="/docs/panel-datasets/"><b>Datasets</b></a></td><td>Public recordings to download from OpenNeuro. <a class="link" href="/docs/data-datasets/">More</a></td></tr>
  <tr><td><a class="link" href="/docs/panel-favorites/"><b>Favorites</b></a></td><td>The cards you starred, for quick access.</td></tr>
  <tr><td><b>Help</b></td><td>A short guide for the selected card.</td></tr>
  <tr><td><a class="link" href="/docs/panel-console/"><b>Console</b></a></td><td>What the app is doing during a run, and the error messages. Look here first when something fails.</td></tr>
</table>
''')

P["wf-pipeline"] = ("How a run works", f'''
<p class="doc-lede">When you press Run, the app does not simply go from left to right. It runs the cards
in five steps, always in the same order. Knowing this saves a lot of confusion.</p>

{svg.figure(svg.run_phases(), "The five steps of a run.")}

<h2 id="why">Why steps?</h2>
<p>Native cards (filters, CAR, ICA...) work on the whole continuous signal, very fast, in C++. Python
cards (resample, epoching, rejection, spectra, statistics...) work with MNE afterwards. So the app runs all
the native cards first, then hands the result to the Python chain.</p>

<h2 id="rule">The one rule to remember</h2>
{note("<b>Put the native cards (filters, CAR, CSD, ICA) before the Python cards.</b> If you put, say, Resample or Re-reference <i>before</i> a High Pass, the High Pass may be skipped, because the native step already happened. The Console tells you when a card is skipped.", "warn")}

<h2 id="try">Try it</h2>
<p>Tick the cards you want. The tool puts them in the order the app will really run them, and warns you
if one of them is in a bad spot.</p>
{tool("run-order")}

<h2 id="branches">Branches</h2>
<p>One card can feed several others. For example, after Epoching you can have one branch to Averaging
and another to PSD Welch. Both get the same epochs.</p>
''')

P["wf-exec"] = ("Run, stop and the console", f'''
<p class="doc-lede">Press <b>Run</b> (or {keys("Ctrl", "R")}). Press <kbd>Esc</kbd> to stop.</p>

<h2 id="while">While it runs</h2>
<p>Each card lights up when it works and shows a mark when it is done. The <b>Console</b> panel writes what
happens, card by card. Some steps (ICA, AutoReject, deep learning) can take minutes on a big file.</p>

<h2 id="results">Where are the results?</h2>
<ul>
  <li>On the card itself: many cards draw a small figure on their face after the run.</li>
  <li>In monitor cards linked to <b>VIEW OUT</b>.</li>
  <li>In the Console, for numbers and reports.</li>
</ul>

<h2 id="again">Run again</h2>
<p>Change a setting and press Run again. The app reuses what it can, so a second run is often faster.</p>

<h2 id="errors">When a card fails</h2>
<p>The card turns red and the Console says why, often with the line of Python that failed. The most
common reasons are listed in <a class="link" href="/docs/troubleshooting/">when something goes wrong</a>.</p>
''')

P["gears"] = ("The Gears tab", f'''
<p class="doc-lede">Gears opens one card and shows everything that happens inside it. Each small operation
is a "gear", with the real value it used.</p>
{shot("gears", "The Gears tab open on Band Pass", "The Gears tab open on a Band Pass card.")}
<h2 id="why">Why it is useful</h2>
<p>On the card you set "transition: auto". In Gears you see what auto became, for example 413 taps.
That is the number a reviewer asks for, and the one that is usually hidden in a script.</p>
<h2 id="how">How to use it</h2>
<ol>
  <li>Select a card on the canvas, then open the Gears tab ({keys("Ctrl", "2")}). Or right-click the card.</li>
  <li>The gears are grouped in folders. Click a folder to open it.</li>
  <li>Click a gear to read its settings. <kbd>Esc</kbd> goes back.</li>
</ol>
<p>You can also browse the gears of every card on the website, without the app:
<a class="link" href="/gears/">eeg.studio/gears</a>.</p>
''')

P["code-tab"] = ("The Code tab", '''
<p class="doc-lede">The Code tab is a small code editor inside the app, for the Python of your own cards.</p>
<ul>
  <li>Open one of your cards in it to read or change its <code>run.py</code> and <code>card.json</code>.</li>
  <li>When you save a valid <code>card.json</code>, the card list reloads by itself.</li>
  <li>The <b>Test</b> button runs your card on the current recording and shows the result or the error.</li>
  <li>The look of the editor (font size, theme, tabs) is in <a class="link" href="/docs/preferences/">Preferences, Code</a>.</li>
</ul>
<p>To learn how to write a card from zero, follow <a class="link" href="/docs/create-first-card/">your first card in 5 minutes</a>.</p>
''')

P["composites"] = ("Composites", '''
<p class="doc-lede">A composite is several cards packed into one card. It keeps a big pipeline tidy, and it
lets you reuse a group of steps you like.</p>
<h2 id="make">Make one</h2>
<ol>
  <li>Select the cards you want to pack.</li>
  <li>Right-click one of them and choose <b>Pack as composite</b>, then give it a name.</li>
  <li>It is saved in the <b>Composites</b> panel. Drag it onto any canvas.</li>
</ol>
<h2 id="open">Open one</h2>
<p>Right-click a composite card and choose <b>Open composite</b> to see the cards inside and change them.</p>
''')

P["wf-share"] = ("Save, open and share", f'''
<p class="doc-lede">Your pipeline is a file. Save it, open it later, send it to a colleague.</p>
<table class="spec">
  <tr><th>To</th><th>Use</th></tr>
  <tr><td>Save the pipeline</td><td><b>File, Save Graph...</b> {keys("Ctrl", "S")}</td></tr>
  <tr><td>Save under a new name</td><td>{keys("Ctrl", "Shift", "S")}</td></tr>
  <tr><td>Open a pipeline</td><td><b>File, Open Graph...</b> {keys("Ctrl", "O")}</td></tr>
  <tr><td>Start from empty</td><td><b>File, New Graph</b> {keys("Ctrl", "N")}</td></tr>
  <tr><td>Save the pipeline with its results</td><td><b>File, Export pipeline with artifacts...</b></td></tr>
</table>

<h2 id="what">What is inside the file</h2>
<p>Every card, every setting and every wire. Not your recording: the data stays where it is. The person who
opens your pipeline puts their own recording in front of it.</p>

<h2 id="package">Share a workflow with your own cards</h2>
<p>If your pipeline uses cards you made yourself, export it as a workflow package: your cards travel with it.
See <a class="link" href="/docs/create-workflow/">make and share a workflow</a>.</p>

<h2 id="presets">Presets</h2>
<p><b>File, Save Preset...</b> and <b>Load Preset...</b> keep the display settings of a recording.</p>

<h2 id="export">Export the data</h2>
<p><b>File, Export</b> saves the recording or the processed signal (CSV, HDF5) and epochs (FIF). To save at
a precise point of the pipeline, use the {card_link("export_data")} card.</p>
''')

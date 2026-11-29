"""More pages: Preferences in detail, one page per model, the workflows one by one, the plot types.

Facts come from the app code: views/PreferencesModal.tsx and preferencesBridge.ts (settings, ranges,
defaults), data/builderModelLibrary.ts (models), Source/MainComponent*.cpp (what each workflow places).
"""
import html

from docs_app_pages import P

IMG = "/assets/img/docs"


def pic(name, cap):
    return (f'<figure class="doc-fig"><img src="{IMG}/{name}.webp" alt="{html.escape(cap)}" loading="lazy" '
            f'decoding="async" /><figcaption>{cap}</figcaption></figure>')


def table(head, rows):
    return ('<table class="spec"><tr>' + "".join(f"<th>{h}</th>" for h in head) + "</tr>" +
            "".join("<tr>" + "".join(f"<td>{c}</td>" for c in r) + "</tr>" for r in rows) + "</table>")


# =========================================================================== Preferences
P["preferences"] = ("Preferences", f'''
<p class="doc-lede"><b>File, Preferences...</b> opens the settings of the app. The icons on the left of the window
are the sections. Most people never need to change anything. This page goes through every section, in the order of
the icons.</p>
{pic("prefs-engine-general", "Compute Engine and General sections")}

<h2 id="engine">Compute Engine</h2>
<p>For the filter, reference, resample and ICA cards, the app can do the maths in two ways:</p>
{table(["Choice", "Means"], [
    ["<b>C++ (real-time, default)</b>", "The app's own fast code. Good for almost everything."],
    ["<b>MNE (Python)</b>", "Sends these cards to MNE-Python, the reference library many papers used. Slower. Use it when you must match an MNE script exactly."],
])}

<h2 id="general">General</h2>
{table(["Setting", "What it does"], [
    ["Hide pipeline bar", "Removes the thin pipeline strip from the main window. You can still do everything from the Builder."],
    ["Import cache directory", "Where the app keeps the fast copies of the files you opened (.h5). They can be big. If your main disk is small, choose a folder on another disk. Files already there are not moved."],
    ["OpenNeuro download directory", "Where the Datasets panel saves what it downloads."],
])}
<p>Each folder has <b>Browse...</b> to choose, and <b>Reset to default</b> to go back.</p>

<h2 id="import">Import</h2>
{pic("prefs-import", "Import section")}
{table(["Setting", "What it does", "Default"], [
    ["Pipeline work directory", "Where a run writes its temporary files. Put it on a big disk for long recordings.", "a folder in your system temp"],
    ["Import preset", "Fast skips some checks. Balanced keeps the main checks. Full reads the file twice to be sure. Custom lets you set each knob below.", "balanced"],
    ["Import verification", "Full re-reads the file to check it. Fast skips the Python pass. None skips both (fastest).", "fast"],
    ["Import compression level", "0 = no compression (biggest files, often slower), 9 = smallest files, slower import.", "4"],
    ["Conversion timeout", "After how many seconds an import gives up.", "600 s"],
    ["Download inactivity timeout", "An OpenNeuro download stops only after this many minutes with no progress.", "15 min"],
    ["Sample cache size", "Memory used to keep recent samples ready.", ""],
    ["Import persist mode", "auto, move or copy: what to do with the converted file.", "auto"],
    ["Reuse existing imports (dedup)", "If the same file was already imported, reuse it instead of converting again.", "on"],
    ["Streaming block size", "How many samples are read at a time.", ""],
    ["Max preload memory (GB)", "Largest file loaded fully in memory. Bigger files are read in pieces. 0 = no limit.", "4"],
    ["Reader backend", "auto, force-direct or force-hdf5. Leave on auto.", "auto"],
    ["Max channels, Max sample rate, Max samples, EDF sniff limits", "Safety limits so a broken file cannot freeze the app.", ""],
])}

<h2 id="developer">Developer mode</h2>
{pic("prefs-developer", "Developer mode section")}
<p><b>Test data</b> fills empty viewers with fake EEG (resting alpha, a P300, noise), to try the viewers without a
recording. Turn it off for real work. <b>Performance HUD</b> shows the drawing speed on screen ({"<kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd>"}).</p>

<h2 id="content">Content</h2>
{pic("prefs-content", "Content section")}
<p>Packages you installed (cards, workflows, extensions, papers), with <b>Import package...</b> to add one from a file.</p>

<h2 id="navigation">Navigation &amp; Zoom</h2>
{pic("prefs-navigation", "Navigation and Zoom section")}
{table(["Setting", "What it does", "Default"], [
    ["Pan sensitivity (Shift + drag)", "How far the view moves when you drag with Shift. 1 = slow, 16 = fast.", "1"],
    ["Pan (secondary bar button) sensitivity", "The same for the pan button of the second tool bar.", "1"],
    ["Scroll wheel zoom", "How much one notch of the wheel zooms. 1% = fine, 25% = fast.", "10%"],
    ["Secondary bar zoom step", "How much the + and - buttons zoom. 10% = gentle, 50% = strong.", "20%"],
])}

<h2 id="keyboard">Keyboard shortcuts</h2>
{pic("prefs-keyboard", "Keyboard shortcuts section")}
<p>Click a shortcut, then press the new keys. <kbd>Backspace</kbd> clears it. If two commands get the same keys, both
are highlighted. <b>Restore defaults</b> puts all shortcuts back. The default list is on
<a class="link" href="/docs/shortcuts/">keyboard shortcuts</a>.</p>

<h2 id="builder">Builder</h2>
{pic("prefs-builder", "Builder section")}
<p><b>Link style</b>: the shape of the wires between cards, Angular, Circular or Dotted. It only changes the look.</p>

<h2 id="plots">Plots</h2>
{pic("prefs-plots", "Plots section")}
<p>The default look of new plot cards. Tabs at the top choose which kind of plot you set (Global for all, or one kind).
<b>Live preview</b> shows the result while you change things. <b>Visual presets</b> give ready looks (Publication,
Dark, and several colour maps). Each card can still change its own look later.</p>
<div class="callout note"><div>For figures in a paper, prefer a colour map that stays readable in black and white
and for colour-blind readers (like Viridis), and avoid rainbow maps such as Jet.</div></div>

<h2 id="code">Code</h2>
{pic("prefs-code", "Code section")}
{table(["Setting", "Default"], [
    ["Font size (10 to 32 px)", "13"], ["Font family", "System (default)"], ["Ligatures", "off"],
    ["Theme", "Signal Studio Dark, follows the app"], ["Word wrap", "off"], ["Minimap", "off"],
])}

<h2 id="visualizer">Visualizer</h2>
{pic("prefs-visualizer", "Visualizer section")}
{table(["Setting", "What it does", "Default"], [
    ["Default amplitude", "How tall the signal is inside each channel's band when a file opens. 1.0 = 70% of the band.", "1.0"],
    ["Default time window", "How many seconds are visible when a file opens.", "10 s"],
    ["Time zoom (Ctrl + wheel)", "Zoom step in time for each wheel notch.", "0.025"],
    ["Vertical zoom (Shift + wheel)", "Step for the height of each channel's band.", "0.025"],
    ["Amplitude (Alt + wheel)", "Step for the size of the signal in its band.", "0.025"],
    ["Scroll", "How far one plain wheel notch moves in time.", "1.00"],
])}
''')

# =========================================================================== models, one page each
MODELS = [
    ("svm", "SVM (Support Vector Machine)", "Classic ML",
     "An SVM looks for the border that best separates two classes of points, with the widest gap. With an RBF kernel the border can bend.",
     "Small datasets, simple features like band power. A good first model.",
     "Feature Extractor (band power) + Label Extractor, Train / Test Split, Standard Scaler, SVM, Model Fit, Model Predict, and the result monitors.",
     "Cortes and Vapnik 1995."),
    ("riemann", "Riemannian Geometry (pyriemann)", "Classic ML",
     "Each trial becomes a covariance matrix (how channels vary together). These matrices live on a curved space; measuring distances on that space works very well for EEG.",
     "Motor imagery and other tasks where the pattern is in the power and the spatial mix.",
     "Covariance Estimator, Label Extractor, Train / Test Split, Riemann (MDM or tangent space), Model Fit, Model Predict, the Riemann manifold viewer and the result monitors.",
     "Barachant et al. 2012."),
    ("fbcsp", "FBCSP (Filter Bank CSP)", "Classic ML",
     "The signal is filtered in several bands. In each band, CSP finds spatial filters whose power differs most between the classes. The best bands and filters are kept and classified.",
     "Motor imagery (left / right hand, feet, tongue).",
     "Filter Bank Extractor, Label Extractor, Train / Test Split, FBCSP, Model Fit, Model Predict, the FBCSP selection viewer and the result monitors.",
     "Ang et al. 2012."),
    ("xdawn", "xDAWN (P300 / ERP)", "Classic ML",
     "xDAWN builds spatial filters that make the ERP stand out from the noise, then a classifier (Bayesian LDA or linear SVM) decides target or not.",
     "P300 spellers and other ERP based BCIs.",
     "xDAWN Spatial Filter, Label Extractor, Train / Test Split, xDAWN Classifier, Model Fit, Model Predict, the xDAWN ERP viewer and the result monitors.",
     "Rivet et al. 2009."),
    ("eegnet", "EEGNet (Deep Learning)", "Convolutional",
     "A small convolutional network made for EEG: a temporal filter, a spatial filter per temporal filter, then a separable filter. Few weights, so it learns from small datasets.",
     "When you have a few hundred trials and want a deep model.",
     "Epochs Tensorizer, the EEGNet layers (built from layer cards you can open), Neural Net Fit, Neural Net Predict, training history and results.",
     "Lawhern et al. 2018."),
    ("shallowconvnet", "ShallowConvNet (Deep Learning)", "Convolutional",
     "Temporal convolution, spatial convolution, square, average pooling, log: it learns something close to FBCSP, end to end.",
     "Motor imagery, as a deep version of FBCSP.", "Like EEGNet, with its own layers.", "Schirrmeister et al. 2017."),
    ("deepconvnet", "DeepConvNet (Deep Learning)", "Convolutional",
     "Several convolution and pooling blocks. More weights, so it needs more data.",
     "Larger datasets.", "Like EEGNet, with its own layers.", "Schirrmeister et al. 2017."),
    ("eeg_tcnet", "EEG-TCNet (Deep Learning)", "Sequence", "EEGNet followed by a temporal convolutional network.", "Motor imagery.", "Tensorizer, architecture card, fit, predict.", "Ingolfsson et al. 2020."),
    ("eeg_conformer", "EEG-Conformer (Deep Learning)", "Sequence", "Convolutions for local patterns, then attention for long-range ones.", "Larger datasets.", "Tensorizer, architecture card, fit, predict.", "Song et al. 2023."),
    ("tsception", "TSCeption (Deep Learning)", "Sequence", "Temporal filters at several scales and spatial filters for each hemisphere.", "Emotion and other tasks with left / right differences.", "Tensorizer, architecture card, fit, predict.", "Ding et al. 2022."),
    ("eeg_transformer", "EEG-Transformer (Deep Learning)", "Sequence", "A transformer (attention) over the time steps.", "Experiments; needs a lot of data.", "Tensorizer, architecture card, fit, predict.", ""),
    ("riemann_ae", "Riemannian Autoencoder (unsupervised)", "Specialised", "Learns to compress and rebuild covariance matrices, without labels.", "Exploring data, finding odd trials.", "Autoencoder architecture, fit, latent space explorer, reconstruction monitor.", ""),
    ("snn", "Spiking Neural Network (SNN)", "Specialised", "The signal is turned into spikes and fed to a network of spiking neurons.", "Research on brain-like computing.", "Spike encoder, SNN architecture, fit, predict, spike raster.", ""),
    ("domain_adapt", "Domain Adaptation (Transfer Learning)", "Specialised", "Trains on some people and adapts to a new person with little data.", "Cross-subject BCI.", "Domain splitter, transfer architecture, fit, domain alignment monitor.", ""),
    ("generative", "Generative EEG (GAN / Diffusion)", "Specialised", "Learns to make synthetic EEG that looks like yours.", "Data augmentation, testing.", "Generative architecture, adversarial fit, synthetic inspector.", ""),
    ("gnn", "GNN (Graph Neural Network)", "Specialised", "Treats electrodes as points of a graph linked by distance or connectivity.", "Research on network patterns.", "Graph adjacency builder, GNN architecture, fit, predict, graph viewer.", ""),
]


def model_slug(mid):
    return "model-" + mid.replace("_", "-")


for mid, title, kind, how, when, chain, ref in MODELS:
    P[model_slug(mid)] = (title, f'''
<p class="doc-lede">{html.escape(how)}</p>
<table class="spec"><tr><th>Kind</th><td>{kind}</td></tr><tr><th>Good for</th><td>{html.escape(when)}</td></tr>
{"<tr><th>Paper</th><td>" + html.escape(ref) + "</td></tr>" if ref else ""}</table>
<h2 id="place">What the Model Library places</h2>
<p>{html.escape(chain)}</p>
<h2 id="use">How to use it</h2>
<ol>
  <li>Put a recording with events on the canvas.</li>
  <li>Open the <a class="link" href="/docs/panel-model-library/">Model Library</a> and click <b>{html.escape(title)}</b>.</li>
  <li>In Label Extractor, set the event codes of your classes.</li>
  <li>Check the epoch window in Epoching (for motor imagery, often 0.5 to 2.5 s after the cue).</li>
  <li>Run. Read the score in the monitors. Compare it with chance (50% for two balanced classes).</li>
</ol>
<div class="callout warn"><div>Deep learning models need more trials and more time. A recent NVIDIA graphics card helps,
but they also run on the processor, more slowly.</div></div>
<p>See also <a class="link" href="/docs/model-train/">train well, test honestly</a>.</p>
''')

P["model-catalog"] = ("The Model Library", f'''
<p class="doc-lede">Open the <a class="link" href="/docs/panel-model-library/">Model Library</a> and click a model: the
whole chain is placed after your recording, already wired. There are {len(MODELS)} models. Each has its own page.</p>
''' + table(["Model", "Kind", "Good for"], [
    [f'<a class="link" href="/docs/{model_slug(m)}/">{html.escape(t)}</a>', k, html.escape(w)] for m, t, k, h, w, c, r in MODELS]))

# =========================================================================== workflows one by one
P["library-workflows"] = ("Ready-made workflows", '''
<p class="doc-lede">A workflow is a pipeline someone already built. Open the <a class="link" href="/docs/panel-workflows/">Workflows
panel</a>, click one, and its cards are placed after your recording.</p>
<div class="callout note"><div>Put a recording on the canvas first. If there is none, the app says
<i>place an EEG file or Dataset on the canvas first</i>.</div></div>

<h2 id="preprocess">Standard Preprocessing</h2>
<p>Places a filter, a common average reference (CAR) and an ICA. It is the usual start of most analyses. Then check the
filter's cutoffs and look at the ICA components before you trust them.</p>

<h2 id="erp">Standard ERP</h2>
<p>Places Baseline Correction, Averaging and an ERP view after your epochs. Add Read Events and Epoching before it if
they are not there yet.</p>

<h2 id="timefreq">Time-Frequency</h2>
<p>Places Morlet TFR with its view, and PSD Welch with its view: how power changes in time, and the overall spectrum.</p>

<h2 id="motor">Motor Imagery</h2>
<p>A machine learning chain for imagined movements (left and right hand). It comes with a short video in the library.
Set the event codes in Label Extractor.</p>

<h2 id="resting">Resting State</h2>
<p>Places a filter, CAR, PSD Welch and its view. For eyes open / eyes closed recordings.</p>

<h2 id="scatter">Plot Scatter 3D (ERP Sources)</h2>
<p>A chain that ends with a 3D scatter of estimated sources of an ERP.</p>

<h2 id="snn">SNN Spike Raster (Encoding QC)</h2>
<p>Turns the signal into spikes and shows them, to check the spike encoding used by spiking networks.</p>

<h2 id="papers">From papers</h2>
<p>More than sixty pipelines rebuilt from published studies, with the same steps and settings, as far as the app can do
them. They are listed on <a class="link" href="/workflows/">eeg.studio/workflows</a>. Complete reproductions (same data,
same numbers) are in the <a class="link" href="/docs/papers/">Papers</a> tab.</p>

<h2 id="installed">Installed</h2>
<p>Workflows you saved or downloaded. To make one, see <a class="link" href="/docs/create-workflow/">make and share a workflow</a>.</p>

<h2 id="after">After placing a workflow</h2>
<ol>
  <li>Look at each card. The values are good starting points, not the right values for every study.</li>
  <li>Match the event names to your file (Read Events, Event Mapper, Epoching).</li>
  <li>Run once, read the Console, then adjust.</li>
</ol>
''')

"""Hand-written pages, part 2: cards, plots, workflows, papers, models, AI, settings, help."""
import html

import docs_app_folders  # noqa: F401  (sets the app folders)
import docs_app_svg as svg
from docs_app_cards_more import M as MORE
from docs_app_cards import CARDS, FAMILIES
from docs_app_pages import P, card_link, code, keys, note, shot, tool

FAM = {f[0]: f for f in FAMILIES}


def slug(c):
    return c["id"].split(".", 1)[1].replace("_", "-")


def family_slug(fid):
    return "cards-" + fid


# =========================================================================== cards
P["cards"] = ("What a card is", f'''
<p class="doc-lede">A card is one step of your analysis. There are {len(CARDS)} cards in the free version of the
app, sorted in {len(FAMILIES)} families. You can also make your own.</p>

{svg.figure(svg.card_anatomy(), "A card. Data comes in on the left and goes out on the right.")}

<h2 id="families">The families</h2>
<p>In the Cards panel, and on these pages, the cards are sorted by what they do, more or less in the order
you would use them:</p>
<table class="spec"><tr><th>Family</th><th>What these cards do</th><th>Cards</th></tr>''' + "".join(
    f'<tr><td><a class="link" href="/docs/{family_slug(fid)}/">{html.escape(t)}</a></td><td>{html.escape(d)}</td>'
    f'<td>{sum(1 for c in CARDS if c["family"] == fid)}</td></tr>' for fid, t, d, _ in FAMILIES) + f'''</table>

<h2 id="rule">One rule for every card</h2>
<p>Everything that changes the result is shown on the card. When a value is "auto", the card or the
<a class="link" href="/docs/gears/">Gears</a> tab shows the number it really used.</p>

<h2 id="kinds">Native, Python and monitor cards</h2>
<p>Native cards run inside the app in C++, Python cards run in the Python that comes with the app, and monitor
cards only draw. This changes the order of the run, see <a class="link" href="/docs/wf-pipeline/">how a run works</a>.</p>

<h2 id="all">Every card on one page</h2>
<p>The <a class="link" href="/docs/card-reference/">card list</a> has all of them with a search box.</p>
''')


def card_reference_page():
    rows = []
    for fid, t, d, _ in FAMILIES:
        for c in [c for c in CARDS if c["family"] == fid]:
            rows.append(f'<tr data-family="{fid}" data-text="{html.escape((c["name"] + " " + c["what"] + " " + c["when"] + " " + c["tip"]).lower())}">'
                        f'<td><a class="link" href="/docs/card/{slug(c)}/">{html.escape(c["name"])}</a></td>'
                        f'<td>{html.escape(t)}</td><td>{html.escape(". ".join(c["what"].split(". ")[:2]).rstrip(".") + ".")}</td></tr>')
    chips = "".join(f'<button type="button" class="doc-chip" data-family="{fid}">{html.escape(t)}</button>'
                    for fid, t, d, _ in FAMILIES)
    return f'''<p class="doc-lede">All {len(CARDS)} cards of the free version. Type a word to filter, or click a family.</p>
<div class="doc-finder" data-tool="card-finder">
  <input type="search" class="doc-finder-input" placeholder="For example: blink, alpha, P300, reference" aria-label="Filter the cards" />
  <div class="doc-chips"><button type="button" class="doc-chip on" data-family="">All</button>{chips}</div>
  <p class="small muted doc-finder-count"></p>
</div>
<table class="spec doc-card-table"><tr><th>Card</th><th>Family</th><th>What it does</th></tr>{"".join(rows)}</table>
<p class="small muted">The list of cards and the names of their settings come from the app itself. If you see a
difference with what the app shows, the app is right, and please tell us.</p>'''


P["card-reference"] = ("All cards", card_reference_page())

for fid, t, d, kind in FAMILIES:
    cs = [c for c in CARDS if c["family"] == fid]
    body = [f'<p class="doc-lede">{html.escape(d)}</p>']
    extra = {
        "temporal": '<h2 id="try">Try it</h2><p>Move the sliders to see what a filter keeps. The grey boxes are the usual EEG bands.</p>' + tool("filter"),
        "epoching": '<h2 id="try">Try it</h2>' + svg.figure(svg.epoch_timeline(), "One epoch around one event.") + '<p>Type your numbers to see how long your epochs are, and check the baseline.</p>' + tool("epoch"),
        "spatial": '<p>Which reference to choose: with a full cap (32 channels or more), CAR is a good default. For ERPs, many papers use the mean of the two mastoids (Re-reference, list TP9,TP10). For intracranial contacts, Bipolar. For sharp local maps, CSD.</p>',
        "ml": svg.figure(svg.ml_chain(), "The usual machine learning chain. Label Extractor gives the answers, the model card gives the method.")
              + '<p>The easiest way to start is the <a class="link" href="/docs/model-catalog/">Model Library</a>: it places the whole chain for you.</p>',
        "dl": '<p>A neural network is built from layer cards, one after the other, like Lego. The Model Library can place EEGNet, ShallowConvNet or DeepConvNet already built from these layers.</p>',
        "viewers": svg.figure(svg.plot_kinds(), "Some of the figures the app draws.") + '<p>How to read each figure: <a class="link" href="/docs/plots-read/">reading the figures</a>.</p>',
        "artifacts": '<h2 id="which">Which one should I use?</h2><table class="spec"><tr><th>Your problem</th><th>Try</th></tr>'
                     '<tr><td>Eye blinks and eye movements</td><td>' + card_link("ica") + '</td></tr>'
                     '<tr><td>Short bursts of noise in a long recording</td><td>' + card_link("asr") + '</td></tr>'
                     '<tr><td>A few epochs with huge values</td><td>' + card_link("mne_threshold") + '</td></tr>'
                     '<tr><td>You do not want to pick thresholds</td><td>' + card_link("autoreject") + ' or ' + card_link("faster") + '</td></tr>'
                     '<tr><td>A big dataset to clean automatically</td><td>' + card_link("prep") + '</td></tr>'
                     '<tr><td>Very short or infant recordings</td><td>' + card_link("wavelet_threshold") + '</td></tr>'
                     '<tr><td>Reproduce an ERPLAB study exactly</td><td>' + card_link("ica_from_file") + ', ' + card_link("erplab_artifact_detection") + '</td></tr></table>'
                     + '<h2 id="try">Try it: is my new sample rate safe?</h2>' + tool("resample"),
        "ai": '<p>Read <a class="link" href="/docs/ai-assistants/">AI assistants</a> before you use one: it explains keys, permissions and privacy.</p>',
    }.get(fid, "")
    if fid == "freq":
        extra = svg.figure(svg.filter_bands(), "The usual EEG bands. The edges change a little from one paper to another.")
    body.append(extra)
    body.append('<h2 id="cards">The cards</h2>')
    for c in cs:
        body.append(f'<h3 id="{slug(c)}"><a class="link" href="/docs/card/{slug(c)}/">{html.escape(c["name"])}</a></h3>'
                    f'<p>{html.escape(c["what"])}</p>' + (f'<p class="small muted">Use it: {html.escape(c["when"])}</p>' if c["when"] else ""))
    P[family_slug(fid)] = (t, "\n".join(body))


MONITORS = set("classification_report confusion_matrix evaluation_monitor model_inspector riemann_manifold xdawn_erp fbcsp_selection topo_monitor psd_monitor plot_line plot_heatmap plot_spectrogram".split())


def card_page(c):
    fid, ft, fd, kind = FAM[c["family"]]
    rows = "".join(f'<tr><td><b>{html.escape(a)}</b></td><td>{html.escape(b)}</td><td>{html.escape(d) if d else ""}</td></tr>'
                   for a, b, d in c["settings"])
    run_step = {"events": "1, events", "native": "2, native signal (C++)", "python": "3, Python chain",
                "monitor": "5, monitors (it only shows)", "ml": "4, models", "assistant": "none, it opens a chat",
                "mixed": "2 or 3, depending on the card"}[kind]
    if c["id"] in ("signalstudio.ica", "signalstudio.car", "signalstudio.csd", "signalstudio.bipolar",
                   "signalstudio.high_pass", "signalstudio.low_pass", "signalstudio.band_pass", "signalstudio.notch"):
        run_step = "2, native signal (C++)"
    elif kind in ("mixed", "native") and c["family"] != "other":
        run_step = "3, Python chain"
    if c["id"].split(".", 1)[1] in MONITORS:
        run_step = "5, monitors (it only shows)"
    out = [f'<p class="doc-lede">{html.escape(c["what"])}</p>',
           '<table class="spec">'
           f'<tr><th>Folder in the Cards panel</th><td><a class="link" href="/docs/{family_slug(fid)}/">{html.escape(ft)}</a></td></tr>'
           f'<tr><th>Runs in step</th><td><a class="link" href="/docs/wf-pipeline/">{run_step}</a></td></tr>'
           f'<tr><th>Id</th><td><code>{html.escape(c["id"])}</code></td></tr></table>']
    if c["when"]:
        out.append(f'<h2 id="when">When to use it</h2><p>{html.escape(c["when"])}</p>')
    if rows:
        out.append('<h2 id="settings">Settings</h2><table class="spec"><tr><th>On the card</th><th>What it does</th>'
                   f'<th>Default</th></tr>{rows}</table>')
    else:
        out.append('<h2 id="settings">Settings</h2><p>This card has nothing to set, or only things you choose by wiring it.</p>')
    mo = MORE.get(c["id"])
    if mo:
        out.insert(2, f'<h2 id="how">How it works</h2><p>{html.escape(mo["how"])}</p>')
        if mo["fig"]:
            out.insert(3, f'<figure class="doc-fig wide"><img src="/assets/img/docs/figs/{mo["fig"]}.webp" alt="{html.escape(mo["fig_caption"])}" loading="lazy" decoding="async" /><figcaption>{html.escape(mo["fig_caption"])} Real data: a public recording (PhysioNet EEG Motor Movement/Imagery, subject 1), processed with MNE-Python, the library behind this card. <a class="link" href="/docs/about-figures/">How these figures are made</a>.</figcaption></figure>')
    if mo and mo["steps"]:
        out.append('<h2 id="steps">Step by step</h2><ol>' + "".join(f"<li>{html.escape(x)}</li>" for x in mo["steps"]) + '</ol>')
    if mo and mo["example"]:
        out.append(f'<h2 id="example">Example</h2><p>{html.escape(mo["example"])}</p>')
    if mo and mo["result"]:
        out.append(f'<h2 id="result">What you see after Run</h2><p>{html.escape(mo["result"])}</p>')
    if mo and mo["mistakes"]:
        out.append('<h2 id="mistakes">Common mistakes</h2><ul>' + "".join(f"<li>{html.escape(x)}</li>" for x in mo["mistakes"]) + '</ul>')
    if c["tip"]:
        out.append(note(c["tip"], "tip"))
    if c["id"] == "signalstudio.epoching":
        out.append('<h2 id="try">Try it</h2>' + tool("epoch"))
    if c["id"] in ("signalstudio.high_pass", "signalstudio.low_pass", "signalstudio.band_pass", "signalstudio.notch"):
        out.append('<h2 id="try">Try it</h2>' + tool("filter"))
    if c["id"] == "signalstudio.resample":
        out.append('<h2 id="try">Try it</h2>' + tool("resample"))
    near = [x for x in CARDS if x["family"] == c["family"] and x is not c]
    if near:
        out.append('<h2 id="related">Other cards in this family</h2><p>' +
                   ", ".join(f'<a class="link" href="/docs/card/{slug(x)}/">{html.escape(x["name"])}</a>' for x in near) + '</p>')
    return "\n".join(out)


# =========================================================================== plots
P["plots"] = ("Plots and figures", f'''
<p class="doc-lede">Many cards draw a figure on their face after a run. Monitor cards draw what comes into them.
The figures are the classic ones you find in papers, kept simple on purpose.</p>
{svg.figure(svg.plot_kinds(), "Six kinds of figures, as small sketches.")}

<h2 id="where">Where figures come from</h2>
<table class="spec">
  <tr><th>Figure</th><th>Made by</th></tr>
  <tr><td>ERP curves, with a confidence band</td><td>{card_link("averaging")}, {card_link("plot_line")}, {card_link("cohort_collector")}</td></tr>
  <tr><td>Spectrum</td><td>{card_link("psd_welch")}, {card_link("psd_multitaper")}, {card_link("psd_monitor")}</td></tr>
  <tr><td>Head map</td><td>{card_link("topo_monitor")}</td></tr>
  <tr><td>Time-frequency map</td><td>{card_link("morlet_tfr")}, {card_link("plot_spectrogram")}</td></tr>
  <tr><td>All trials as an image</td><td>{card_link("plot_heatmap")}</td></tr>
  <tr><td>Connectivity matrix and chord plot</td><td>{card_link("functional_connectivity")}</td></tr>
  <tr><td>Source on a brain</td><td>{card_link("source_estimate_loreta")}</td></tr>
  <tr><td>Model results</td><td>{card_link("confusion_matrix")}, {card_link("classification_report")}, {card_link("evaluation_monitor")}</td></tr>
</table>

<h2 id="change">Change how a figure looks</h2>
<p>Each plot card has its own small settings (channel, confidence band, invert Y...). The default look for new
plot cards (colours, lines, fonts) is in <a class="link" href="/docs/preferences/">Preferences, Plots</a>. A card can
always change its own look.</p>

<h2 id="next">Next</h2>
<p><a class="link" href="/docs/plots-read/">How to read each figure</a> and
<a class="link" href="/docs/plots-export/">how to save a figure</a>.</p>
''')

P["plots-read"] = ("Reading the figures", f'''
<p class="doc-lede">A short guide to each figure, for when you are not sure what you are looking at.</p>

<h2 id="erp">ERP curve</h2>
<p>Time goes to the right, 0 is the event. Up is positive (unless you ticked Invert Y). Each line is the average
of many epochs. The light band around it shows how sure the average is: if two bands overlap a lot, the
difference between them may be noise. Peaks are often named by sign and time, like P300 (positive, about 300 ms).</p>

<h2 id="psd">Spectrum (PSD)</h2>
<p>Frequency goes to the right, power goes up, often in dB (a log scale). EEG power always goes down with
frequency. Look for bumps on top of that slope: a bump near 10 Hz is alpha. A thin spike at 50 or 60 Hz is the
power line. If you want to separate the slope from the bumps, use {card_link("specparam")}.</p>

<h2 id="topo">Head map</h2>
<p>The head is seen from above, nose at the top. Each colour is the value at that place, filled in between
electrodes. Red and blue are usually positive and negative. The values between electrodes are guessed, so do not
read small details.</p>

<h2 id="tfr">Time-frequency map</h2>
<p>Time to the right, frequency up, colour for power. With a baseline, colours show the change from before the
event: blue means less power than before (for example alpha going down when you move), red means more.</p>

<h2 id="image">Trials image</h2>
<p>Each row is one epoch, time to the right, colour for amplitude. It shows if the effect is in every trial or
only in a few, and if some trials are broken (a row of strong colour).</p>

<h2 id="matrix">Connectivity matrix</h2>
<p>Channels on both sides. Each square is how much two channels are linked. The diagonal is a channel with itself,
ignore it.</p>

<h2 id="confusion">Confusion matrix</h2>
<p>Rows are the true classes, columns are what the model said. Big numbers on the diagonal are good. With two
balanced classes, guessing gives 50%, so 55% is not much better than chance on a small test set.</p>
''')

P["plots-export"] = ("Save a figure", '''
<p class="doc-lede">Right-click a card that shows a figure and choose <b>Export figure (SVG, PNG, CSV, Python)</b>.</p>
<table class="spec">
  <tr><th>Format</th><th>Good for</th></tr>
  <tr><td><b>SVG</b></td><td>Papers and posters. Lines stay sharp at any size, and you can edit it in Inkscape or Illustrator.</td></tr>
  <tr><td><b>PNG</b></td><td>Slides, emails, quick notes.</td></tr>
  <tr><td><b>CSV</b></td><td>The numbers behind the figure, to make your own plot or table.</td></tr>
  <tr><td><b>Python</b></td><td>A small script that redraws the figure with matplotlib. Change it as you like.</td></tr>
</table>
<p>To save the data itself rather than a figure, see <a class="link" href="/docs/wf-share/">save, open and share</a>.</p>
''')

# =========================================================================== library
P["library-workflows"] = ("Ready-made workflows", f'''
<p class="doc-lede">A workflow is a pipeline someone already built. Open the <b>Workflows</b> panel, click one,
and its cards are placed after your recording.</p>
{note("Put a recording on the canvas first. The workflow attaches itself to it.")}

<h2 id="builtin">The workflows that come with the app</h2>
<table class="spec">
  <tr><th>Workflow</th><th>What it places</th></tr>
  <tr><td><b>Standard Preprocessing</b></td><td>A filter, CAR and ICA.</td></tr>
  <tr><td><b>Standard ERP</b></td><td>Baseline Correction, Averaging and an ERP view, after your epochs.</td></tr>
  <tr><td><b>Time-Frequency</b></td><td>Morlet TFR and PSD Welch, each with its view.</td></tr>
  <tr><td><b>Motor Imagery</b></td><td>A machine learning chain for imagined left and right hand movements.</td></tr>
  <tr><td><b>Resting State</b></td><td>A filter, CAR, PSD Welch and its view.</td></tr>
</table>
<p>After placing a workflow, check the settings of each card. They are good starting values, not the right
values for every study.</p>

<h2 id="papers">From papers</h2>
<p>Under <b>From papers</b> you find pipelines rebuilt from published EEG studies: the same steps and the same
settings as the paper, as far as the app can do them. There are more than sixty, from classic preprocessing
papers (PREP, ASR, FASTER, AutoReject) to BCI (FBCSP, xDAWN, EEGNet) and spectral work. They are also listed
on <a class="link" href="/workflows/">eeg.studio/workflows</a>.</p>

<h2 id="installed">Installed</h2>
<p>Workflows you downloaded from the Market or got from a colleague show up under <b>Installed</b>.</p>

<h2 id="own">Make your own</h2>
<p>See <a class="link" href="/docs/create-workflow/">make and share a workflow</a>.</p>
''')

P["papers"] = ("Papers: reproduce a study", '''
<p class="doc-lede">A paper, in Signal Studio, is a published EEG study rebuilt inside the app: the same data,
the same steps, and the same figures, so you can check the result yourself.</p>

<h2 id="vs">Paper or workflow?</h2>
<p>We use the word <b>paper</b> only for a complete reproduction: we ran it on the real dataset of the study and
compared our numbers with theirs. When we only rebuilt the pipeline of a study, it is a <b>workflow</b>, under
Workflows, From papers.</p>

<h2 id="example">An example: ERP CORE P3</h2>
<p>ERP CORE (Kappenman et al. 2021) is a set of classic ERP experiments. For the P3 we used the shared data of the
participants, the ERPLAB filters, the shared ICA weights, the ERPLAB artifact tests and the ERPLAB measures. The app
gives the same results as ERPLAB for every participant we checked. The cards made for this
(ERPLAB Filter, ICA from File, ERPLAB Artifact Detection, ERP Measure with ERPLAB rules) are in the free version.</p>

<h2 id="use">Open a paper</h2>
<ol>
  <li>Open the <b>Workflows</b> panel and the <b>Papers</b> tab.</li>
  <li>Click a paper. If it is not on your computer yet, it is downloaded first.</li>
  <li>Read its page: what data it needs, where to download it, what you should get.</li>
  <li>Put the data on the canvas and run.</li>
</ol>
<p>You can also browse them on <a class="link" href="/papers/">eeg.studio/papers</a>, and drop a
<code>.sspaper</code> file on the app to install it.</p>

<h2 id="honest">What "reproduced" means here</h2>
<p>Each paper says which steps are exact, which are close, and which the app cannot do yet. We prefer to tell you
than to hide it. If you find a difference we did not list, please tell us.</p>
''')

MODELS = [
    ("Classic machine learning", [
        ("SVM", "Support vector machine on simple features such as band power."),
        ("Riemannian Geometry", "Works on covariance matrices (pyriemann). Strong for motor imagery."),
        ("FBCSP", "Filter Bank Common Spatial Patterns, the classic motor imagery method (Ang et al. 2012)."),
        ("xDAWN", "Spatial filter plus classifier for P300 and other ERPs (Rivet et al. 2009)."),
    ]),
    ("Convolutional networks", [
        ("EEGNet", "A small network made for EEG (Lawhern et al. 2018). Built from layer cards you can open."),
        ("ShallowConvNet", "Schirrmeister et al. 2017. Close to FBCSP, learned end to end."),
        ("DeepConvNet", "Schirrmeister et al. 2017. A deeper version."),
    ]),
    ("Sequence networks", [
        ("EEG-TCNet", "Temporal convolutions."), ("EEG-Conformer", "Convolutions plus attention."),
        ("TSCeption", "Multi-scale temporal and spatial filters."), ("EEG-Transformer", "Attention based."),
    ]),
    ("Special", [
        ("Riemannian Autoencoder", "Learns without labels."), ("Spiking Neural Network", "Spikes instead of numbers."),
        ("Domain Adaptation", "Helps a model trained on some people work on others."),
        ("Generative EEG", "GAN or diffusion, to make synthetic EEG."), ("GNN", "Graph neural network over the electrodes."),
    ]),
]

P["models"] = ("Machine learning, the idea", f'''
<p class="doc-lede">A model learns to recognise a condition from the EEG. For example: is this person imagining
moving the left hand or the right hand? You show it many examples with the answer, then you test it on new ones.</p>
{svg.figure(svg.ml_chain(), "A classic chain. The Model Library places it for you.")}
<h2 id="steps">The steps</h2>
<ol>
  <li><b>Epochs.</b> One epoch per trial, from {card_link("epoching")}.</li>
  <li><b>Answers.</b> {card_link("label_extractor")} reads the class of each epoch from its event.</li>
  <li><b>Features.</b> A few numbers per epoch, from {card_link("feature_extractor")} or {card_link("covariance_estimator")}.</li>
  <li><b>Split.</b> {card_link("train_test_split")} keeps some trials aside for the test.</li>
  <li><b>Learn.</b> {card_link("model_fit")} teaches the model on the train trials.</li>
  <li><b>Test.</b> {card_link("model_predict")} guesses the test trials. The monitors show the score.</li>
</ol>
{note("<b>Be careful with the score.</b> A model must never see the test trials while it learns. The cards take care of this inside one pipeline, but if you clean or choose features using all the trials first, the score will look better than it really is.", "warn")}
<p>Deep learning works the same way, with {card_link("epochs_tensorizer")}, layer cards and
{card_link("neural_net_fit")}. See <a class="link" href="/docs/cards-dl/">deep learning cards</a>.</p>
''')

P["model-catalog"] = ("The Model Library", '''
<p class="doc-lede">Open the <b>Model Library</b> panel and click a model: the whole chain is placed after your
recording, already wired. Then check the settings and press Run.</p>''' + "".join(
    f'<h2 id="{g.split()[0].lower()}">{html.escape(g)}</h2><table class="spec"><tr><th>Model</th><th>About</th></tr>' +
    "".join(f'<tr><td><b>{html.escape(a)}</b></td><td>{html.escape(b)}</td></tr>' for a, b in items) + '</table>'
    for g, items in MODELS) + '''
<p>FBCSP, Riemann, xDAWN, EEGNet, ShallowConvNet and DeepConvNet also have a "From papers" workflow that follows
the original paper. The deep learning models need more time and memory. A computer with a recent NVIDIA graphics
card helps, but they also run on the processor.</p>
''')

P["model-io"] = ("Model ports", f'''
<p class="doc-lede">Machine learning cards have special ports. Their names are written next to the dots.</p>
<table class="spec">
  <tr><th>Port</th><th>Carries</th></tr>
  <tr><td><b>DATA</b></td><td>The features: one row of numbers per epoch. A split gives two: X tr (train) and X te (test).</td></tr>
  <tr><td><b>TARGET</b></td><td>The answers (labels), one per epoch.</td></tr>
  <tr><td><b>MODEL</b></td><td>A model. Before Model Fit it is only a recipe; after, it is trained.</td></tr>
  <tr><td><b>VIEW</b></td><td>For monitors, to show results.</td></tr>
</table>
<p>The app refuses a wire between two ports that do not fit, for example DATA into MODEL.</p>
<h2 id="classes">Two classes or more</h2>
<p>If {card_link("label_extractor")} finds three classes or more, the model learns all of them.</p>
''')

P["model-train"] = ("Train well, test honestly", '''
<p class="doc-lede">A few habits that make your score mean something.</p>
<ul>
  <li><b>Look at the chance level.</b> With two balanced classes it is 50%. With few test trials, 60% can still be luck.</li>
  <li><b>Keep the test trials out.</b> Choose your filters, your channels and your features without looking at the test score.</li>
  <li><b>Set the random state.</b> The SVM, the split and AutoReject have a "random state". Keep it fixed so two runs give the same result.</li>
  <li><b>Across people is harder.</b> A model trained on one person often does worse on another. Domain Adaptation tries to help with this.</li>
  <li><b>Start simple.</b> Band power and an SVM, or Riemann, are quick. Try them before a deep network.</li>
</ul>
''')

# =========================================================================== ai
P["ai-assistants"] = ("AI assistants", f'''
<p class="doc-lede">You can talk to an AI that knows the app. It can explain your canvas, place and wire cards,
change settings, run the pipeline and read the results. You stay in control of what it may change.</p>
{note("This is optional. The app works fully without it.")}

<h2 id="choose">Pick an assistant</h2>
<table class="spec">
  <tr><th>Card</th><th>Runs</th><th>You need</th></tr>
  <tr><td>{card_link("ai_claude")}</td><td>In the cloud, Anthropic</td><td>An Anthropic API key</td></tr>
  <tr><td>{card_link("ai_chatgpt")}</td><td>In the cloud, OpenAI</td><td>An OpenAI API key</td></tr>
  <tr><td>{card_link("ai_gemini")}</td><td>In the cloud, Google</td><td>A Google AI Studio API key</td></tr>
  <tr><td>{card_link("ai_ollama")}</td><td>On your computer</td><td>Ollama installed, and a model downloaded</td></tr>
</table>
<p>A normal ChatGPT or Claude subscription does not work here: those companies only allow other apps to use
an API key. API use is paid by use, often a few cents per question.</p>

<h2 id="start">Start a chat</h2>
<ol>
  <li>Drag an AI card from the Cards panel (family <b>AI assistants</b>) onto the canvas. It has no wires.</li>
  <li>The <b>AI</b> tab opens on the right. Paste your key when it asks.</li>
  <li>Type your question. For example: "Explain what is on my canvas", or "Build a pipeline: band-pass 1-40 Hz,
  epochs around the events, then average".</li>
</ol>
<p>You can drop files on the chat to give them to the assistant (they are attached, not imported).</p>

<h2 id="permissions">What it may do</h2>
<table class="spec">
  <tr><th>Permission</th><th>Means</th></tr>
  <tr><td><b>Ask before changes</b></td><td>It reads freely, but asks you before it changes or runs anything. This is the default.</td></tr>
  <tr><td><b>Allow all changes</b></td><td>It acts without asking. Handy, but watch what it does.</td></tr>
  <tr><td><b>Read only</b></td><td>It can only look and explain.</td></tr>
</table>

<h2 id="keys">Your key</h2>
<p>If you tick <b>Remember</b>, the key is saved on your computer in a protected form (on Windows it is locked to your user account).
Otherwise it is forgotten when you close the app.</p>

<h2 id="privacy">Privacy</h2>
<p>With a cloud assistant, what you type, the description of your canvas, and the results it reads are sent to that
company. Your raw recording is not sent unless you attach it or ask the assistant to read it. If your data must not
leave your computer, use Ollama.</p>

<h2 id="limits">Limits</h2>
<p>An AI can be wrong, and sound sure. Check the cards it places, like you would check a student's work. Small
local models make more mistakes than big cloud ones.</p>
''')

P["ai-mcp"] = ("Use Claude Desktop", '''
<p class="doc-lede">If you use the Claude Desktop app, you can connect it to Signal Studio. Then Claude can see and
drive your canvas from its own window, through MCP (a standard way for AI apps to use tools).</p>
<ol>
  <li>In Signal Studio, open <b>Builder, Connect Claude Desktop, Show Setup...</b></li>
  <li>The window shows where Claude's config file is and the lines to add. Click <b>Copy config</b>.</li>
  <li>Open that file (create it if it does not exist), paste the lines, save.</li>
  <li>Restart Claude Desktop. In Signal Studio the dot turns green: "MCP client connected".</li>
</ol>
<p>The lines look like this (your paths will be different):</p>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>claude_desktop_config.json</span></div></div>
<pre class="code-body" style="margin:0">{
  "mcpServers": {
    "signal-studio": {
      "command": "C:\\\\Program Files\\\\Signal Studio\\\\...\\\\python.exe",
      "args": ["C:\\\\Program Files\\\\Signal Studio\\\\...\\\\scripts\\\\mcp_server\\\\server.py"]
    }
  }
}</pre></div>
<p>Keep Signal Studio open while you use it. If you already have other servers in that file, add
<code>signal-studio</code> next to them inside <code>mcpServers</code>.</p>
''')

# =========================================================================== instruments
P["instruments"] = ("Instruments and skins", f'''
<p class="doc-lede">Two different things share this page, because they look alike.</p>

<h2 id="skins">Skins</h2>
<p>A skin changes how a card looks, like a faceplate on studio gear. It never changes what the card computes.
You can find and share skins on <a class="link" href="/instruments/">eeg.studio/instruments</a>, and make your own,
see <a class="link" href="/docs/card-skins/">skinning a card</a>.</p>

<h2 id="instruments">Instruments</h2>
<p>An instrument is a card with its own panel, with knobs and a live view, made for one job (for example a frequency
filter you tune by ear, or a signal quality meter). They are made by us or by other makers and sold separately,
with a license tied to your computer.</p>
{note("Instruments are not part of the free public beta. The cards in these docs are all you need for a full analysis.")}
''')

# =========================================================================== settings
P["preferences"] = ("Preferences", f'''
<p class="doc-lede"><b>File, Preferences...</b> Most people never need to change anything here. These are the
parts you might want.</p>

<h2 id="general">General</h2>
<p>The layout of the window, and where the app keeps its import cache and the datasets you download. If your main
disk is full, move these two folders to another disk.</p>

<h2 id="engine">Compute engine</h2>
<p>For filters, reference, resampling and ICA, the app can use its own C++ code or MNE-Python. Both give the same
kind of result. C++ is faster; MNE is the reference many papers used. Choose the default here.</p>

<h2 id="builder">Builder</h2>
<p>The canvas and how wires look.</p>

<h2 id="visualizer">Visualizer and Navigation &amp; Zoom</h2>
<p>The default look of the raw signal view, and how fast the mouse wheel, <kbd>Shift</kbd> + drag and the zoom move.</p>

<h2 id="plots">Plots</h2>
<p>The default look of new plot cards. Each card can still change its own.</p>

<h2 id="import">Import</h2>
<table class="spec">
  <tr><th>Setting</th><th>What it does</th></tr>
  <tr><td>Reuse existing imports</td><td>Open a file you already imported from the cache, much faster.</td></tr>
  <tr><td>Import verification</td><td>Check the copy against the original file.</td></tr>
  <tr><td>Import compression level</td><td>Smaller cache, slower import.</td></tr>
  <tr><td>Max preload memory</td><td>How much memory a file may use before it is read in pieces.</td></tr>
  <tr><td>Max channels, max sample rate, max samples</td><td>Safety limits for strange files.</td></tr>
  <tr><td>Pipeline work directory</td><td>Where runs write their temporary files.</td></tr>
  <tr><td>Download inactivity timeout</td><td>When a stuck download gives up.</td></tr>
</table>

<h2 id="code">Code</h2>
<p>The look of the code editor in the Code tab.</p>

<h2 id="keyboard">Keyboard</h2>
<p>Change any shortcut. See the <a class="link" href="/docs/shortcuts/">list of shortcuts</a>.</p>

<h2 id="advanced">Advanced and Developer mode</h2>
<p>Tools for people who work on the app itself. You can ignore them.</p>
''')

SHORTCUTS = [
    ("File", [("Ctrl + N", "New graph (empty canvas)"), ("Ctrl + O", "Open graph"), ("Ctrl + S", "Save graph"),
              ("Ctrl + Shift + S", "Save graph as")]),
    ("Edit", [("Ctrl + Z", "Undo"), ("Ctrl + Shift + Z or Ctrl + Y", "Redo"), ("Ctrl + X", "Cut"),
              ("Ctrl + C", "Copy"), ("Ctrl + V", "Paste"), ("Ctrl + D", "Duplicate"), ("Ctrl + A", "Select all cards"),
              ("Delete or Backspace", "Delete the selected cards")]),
    ("Run", [("Ctrl + R", "Run the pipeline"), ("Esc", "Stop the run")]),
    ("View", [("Ctrl + F", "Find a card"), ("Ctrl + 0", "Fit the graph in the window"), ("Ctrl + + or Ctrl + =", "Zoom in"),
              ("Ctrl + -", "Zoom out"), ("Ctrl + B", "Show or hide the side panel"), ("Ctrl + 1", "Builder"),
              ("Ctrl + 2", "Gears"), ("Ctrl + 3", "Visualizer")]),
]
P["shortcuts"] = ("Keyboard shortcuts", '<p class="doc-lede">On macOS, use Cmd where Ctrl is written. You can change any of them in <a class="link" href="/docs/preferences/">Preferences, Keyboard</a>.</p>' + "".join(
    f'<h2 id="{g.lower()}">{g}</h2><table class="spec"><tr><th>Keys</th><th>Does</th></tr>' +
    "".join(f'<tr><td><kbd>{html.escape(k)}</kbd></td><td>{html.escape(v)}</td></tr>' for k, v in rows) + '</table>'
    for g, rows in SHORTCUTS))

# =========================================================================== help
P["troubleshooting"] = ("When something goes wrong", f'''
<p class="doc-lede">The answer is often in the <b>Console</b> panel. Open it first. Then look here.</p>

<h3>A filter seems to do nothing</h3>
<p>Is a Python card (Resample, Re-reference, Drop Channels...) placed before it? Native filters run first, so a
filter after a Python card can be skipped. Move the filters to the start. See
<a class="link" href="/docs/wf-pipeline/">how a run works</a>.</p>

<h3>Epoching gives no epochs</h3>
<p>Check that {card_link("event_read")} is before it, and that the event names in Epoching match the ones in the
file (or the names you gave in Event Mapper). Then check that tmin and tmax fit inside the recording.</p>

<h3>"Already loaded"</h3>
<p>The file is already open. Pick it in the Files panel instead of opening it again.</p>

<h3>The run is very slow</h3>
<p>ICA, AutoReject and deep learning take time. Try {card_link("resample")} to 250 Hz after the filters, or
{card_link("crop")} to a shorter part while you test your settings.</p>

<h3>Out of disk space</h3>
<p>The import cache can grow big. Move it to another disk in <a class="link" href="/docs/preferences/">Preferences,
General</a>, or clear it.</p>

<h3>Windows says the app is not safe</h3>
<p>The installer is not signed yet. Click <b>More info</b>, then <b>Run anyway</b>. You can check the file with its
SHA-256, see <a class="link" href="/docs/install/">install</a>.</p>

<h3>The app closed by itself</h3>
<p>Please tell us what you were doing, which file format, and how big it was. If it happens with any Python card,
at random, it can also be a hardware problem with the computer's memory or processor.</p>

<h3>The ICA removed too much or too little</h3>
<p>The automatic choice looks at the correlation with the eye channels. Look at the components and their ICLabel
guesses on the card, and give the numbers to remove by hand if needed.</p>

<h3>Still stuck</h3>
<p>Ask on the <a class="link" href="/community/">forum</a>. Say what you did, what you expected and what you got,
and paste the Console lines. That is enough for us to help.</p>
''')

P["recipe-erp"] = ("Recipe: a clean ERP", f'''
<p class="doc-lede">From a recording with events to an ERP you can trust. This is close to what ERP CORE does.</p>
<ol>
  <li>{card_link("high_pass")} at 0.1 Hz and {card_link("low_pass")} at 30 Hz. (Or {card_link("erplab_filter")} to match ERPLAB.)</li>
  <li>{card_link("ica")} to remove blinks.</li>
  <li>{card_link("event_read")} and {card_link("event_mapper")} to name your conditions.</li>
  <li>{card_link("reref")} to the mastoids (or keep the average).</li>
  <li>{card_link("epoching")} from -0.2 to 0.8 s, baseline -0.2 to 0 s.</li>
  <li>{card_link("mne_threshold")} with a moving window, to drop what ICA could not fix.</li>
  <li>{card_link("averaging")} per condition, and {card_link("erp_measure")} for the numbers.</li>
</ol>
<h2 id="watch">What to watch</h2>
<p>Do not high-pass above 0.1 Hz for slow ERPs like the P3: it can shrink them. Count how many epochs are left per
condition; fewer than about 30 makes a noisy ERP.</p>
''')

P["recipe-resting"] = ("Recipe: resting state", f'''
<p class="doc-lede">Eyes open or closed, no task, and you want the spectrum and the alpha power.</p>
<ol>
  <li>{card_link("high_pass")} at 1 Hz, {card_link("notch")} at 50 or 60 Hz.</li>
  <li>{card_link("car")}.</li>
  <li>{card_link("ica")} if there are many blinks (with eyes open).</li>
  <li>{card_link("fixed_length_epochs")} of 2 to 4 s, then {card_link("mne_threshold")}.</li>
  <li>{card_link("psd_welch")} for the spectrum, {card_link("band_power")} for one number per band.</li>
  <li>{card_link("specparam")} if you want to separate the alpha peak from the 1/f slope.</li>
</ol>
''')

P["recipe-motor"] = ("Recipe: motor imagery", '''
<p class="doc-lede">Imagined left versus right hand. The quickest way is the Model Library.</p>
<ol>
  <li>Put the recording on the canvas (the BCI Competition IV 2a data, or the PhysioNet EEGBCI data, are classic).</li>
  <li>In the <b>Model Library</b>, click <b>FBCSP</b> or <b>Riemannian Geometry</b>. The chain is placed.</li>
  <li>In Label Extractor, set the two event codes (for example left and right hand).</li>
  <li>Run. Look at the confusion matrix and the score.</li>
</ol>
<p>Then try EEGNet from the same library, and compare. Keep the same split so the comparison is fair.</p>
''')

P["recipe-line-noise"] = ("Recipe: power line noise", f'''
<p class="doc-lede">A sharp peak at 50 or 60 Hz (and maybe 100, 150...) in the spectrum.</p>
<ol>
  <li>Check with {card_link("psd_monitor")} on the VIEW OUT of your recording.</li>
  <li>If you low-pass at 30 or 40 Hz anyway, the low-pass already removes it. You may not need more.</li>
  <li>Otherwise add {card_link("notch")} at 50 or 60 Hz, with harmonics if the peaks repeat.</li>
  <li>Look again with the PSD Monitor.</li>
</ol>
<p>A notch also removes a little brain signal at that frequency. That is fine for most studies, but not if you study gamma.</p>
''')

P["recipe-drift"] = ("Recipe: slow drift", f'''
<p class="doc-lede">The lines slowly go up and down, often more and more over time.</p>
<ol>
  <li>{card_link("high_pass")}: 0.1 Hz for ERPs, 0.5 to 1 Hz for most other work.</li>
  <li>For short epochs only, {card_link("detrend")} is another choice.</li>
  <li>A channel that drifts much more than the others may have a bad contact: see {card_link("manual_interpolation")}.</li>
</ol>
''')


def _fig(name, cap):
    return (f'<figure class="doc-fig wide"><img src="/assets/img/docs/figs/{name}.webp" alt="{html.escape(cap)}" '
            f'loading="lazy" decoding="async" /><figcaption>{html.escape(cap)}</figcaption></figure>')


# real figures on the "reading the figures" page
_pr_t, _pr_b = P["plots-read"]
for anchor, name, cap in [
        ('<h2 id="psd">', "fig-averaging", "An ERP is the average of many epochs: grey lines are single epochs, black is their average, the blue band is its 95% confidence interval."),
        ('<h2 id="topo">', "fig-psd", "A real spectrum: power falls with frequency; the shaded zone is the alpha band."),
        ('<h2 id="image">', "fig-tfr", "A real time-frequency map: blue means less power than in the baseline. Here, 22 trials of imagined right fist."),
        ('<h2 id="confusion">', "fig-connectivity", "A real connectivity matrix (wPLI, alpha band). Only one half is drawn: the other half is the same."),
]:
    _pr_b = _pr_b.replace(anchor, _fig(name, cap) + anchor, 1)
_pr_b += _fig("fig-confusion", "A real confusion matrix: 34 of 45 imagined movements classified correctly.")
P["plots-read"] = (_pr_t, _pr_b)

P["about-figures"] = ("How the figures are made", """
<p class="doc-lede">The pictures of real EEG in these docs are made from a public recording, with the same Python
libraries that the app's cards use. Nothing is drawn by hand, and no value was changed to make a picture look nicer.</p>
<h2 id="data">The data</h2>
<p>The PhysioNet EEG Motor Movement/Imagery dataset (Schalk et al. 2004), subject 1: 64 channels at 160 Hz. Run 3
(real fist movements) for most pictures, runs 4, 8 and 12 (imagined movements) for the time-frequency map and the
confusion matrix. Anyone can download it, so anyone can check.</p>
<h2 id="how">How</h2>
<p>One script makes all of them: <a class="link" href="/assets/img/docs/figs/make_figures.py">make_figures.py</a>.
The table in <a class="link" href="/assets/img/docs/figs/README.md">README.md</a> gives, for each picture, the exact
settings: filters, windows, number of trials, what is averaged.</p>
<h2 id="check">Checked by a fresh reader</h2>
<p>Each picture was shown, alone, to a reviewer who did not know what it was meant to show, and changed until that
reviewer understood it. One picture, the time-frequency map, stays noisy: 22 trials is not much, and we did not add
statistics. Its caption says so.</p>
<h2 id="screens">Pictures of the app</h2>
<p>The pictures of menus, panels and windows are the app's real interface, shown without a recording. Some panels
say Loading because they need the internet or a recording.</p>
""")

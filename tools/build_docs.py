#!/usr/bin/env python3
"""
Documentation generator.

Produces, from data rather than by hand:
  - one page per hand-written section
  - one page per card, from docs/_data/cards.json
  - one page per error code, from docs/_data/errors.json
  - a search index consumed by the client
  - the glossary, with terms marked up for hover definitions
  - both languages, both versions

    python3 tools/build_docs.py

Everything under docs/ except _data and _source.html is generated and
can be deleted safely.
"""

import html
import json
import pathlib
import re
import shutil
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA = ROOT / "docs" / "_data"
SRC = ROOT / "docs" / "_source.html"
REPO_EDIT = "https://github.com/yannbellec/Signal-Studio/edit/main/docs"

# Versions offered in the selector. The first is the default.
VERSIONS = [
    {"id": "0.9", "label": "0.9 (current)", "current": True},
    {"id": "1.0", "label": "1.0 (in progress)", "current": False},
]

LANGS = [
    {"id": "en", "label": "English"},
    {"id": "fr", "label": "Français"},
]

# --------------------------------------------------------------------
# The tree. Each entry: slug, English title, French title, source id.
# --------------------------------------------------------------------
TREE = [
    ("Getting started", "start", [
        ("overview",       "Overview",            "Vue d'ensemble",          "overview"),
        ("install",        "Installation",        "Installation",            "install"),
        ("concepts",       "Concepts",            "Concepts",                "concepts"),
        ("first-pipeline", "Your first pipeline", "Votre premier pipeline",  None),
    ]),
    ("Cards", "cards", [
        ("cards",          "What a card is",      "Qu'est-ce qu'une card",   "cards"),
        ("card-anatomy",   "Anatomy of a card",   "Anatomie d'une card",     "card-anatomy"),
        ("card-reference", "Card reference",      "Référence des cards",     None),
        ("card-authoring", "Authoring a card",    "Écrire une card",         "card-authoring"),
        ("card-skins",     "Skinning a card",     "Habiller une card",       "card-skins"),
    ]),
    ("Workflows", "workflows", [
        ("workflows",      "The canvas",          "Le canvas",               "workflows"),
        ("wf-pipeline",    "Pipeline model",      "Modèle de pipeline",      "wf-pipeline"),
        ("wf-exec",        "Execution and caching", "Exécution et cache",    "wf-exec"),
        ("wf-share",       "Saving and sharing",  "Sauver et partager",      "wf-share"),
    ]),
    ("Models", "models", [
        ("models",         "The model layer",     "La couche modèle",        "models"),
        ("model-catalog",  "Model catalogue",     "Catalogue des modèles",   "model-catalog"),
        ("model-io",       "Inputs and outputs",  "Entrées et sorties",      "model-io"),
        ("model-train",    "Bring your own",      "Amener le vôtre",         "model-train"),
    ]),
    ("Cookbook", "cookbook", [
        ("recipe-ccep-soz",   "From stimulation to seizure onset zone", "De la stimulation à la zone de départ", None),
        ("recipe-line-noise", "Removing line noise",                    "Retirer le bruit secteur",              None),
        ("recipe-drift",      "Handling slow drift",                    "Gérer la dérive lente",                 None),
        ("recipe-tf",         "Time-frequency on long recordings",      "Temps-fréquence sur de longs enregistrements", None),
    ]),
    ("Reference", "reference", [
        ("data-formats",   "Data formats",        "Formats de données",      "data-formats"),
        ("validation",     "Validation method",   "Méthode de validation",   None),
        ("shortcuts",      "Keyboard shortcuts",  "Raccourcis clavier",      None),
        ("errors",         "Error codes",         "Codes d'erreur",          None),
        ("glossary",       "Glossary",            "Glossaire",               "glossary"),
        ("migration",      "Migration guides",    "Guides de migration",     None),
    ]),
]

GROUP_FR = {
    "Getting started": "Prise en main", "Cards": "Cards", "Workflows": "Workflows",
    "Models": "Modèles", "Cookbook": "Livre de recettes", "Reference": "Référence",
}

UI = {
    "en": {"filter": "Filter documentation…", "onpage": "On this page",
           "prev": "Previous", "next": "Next", "edit": "Edit this page on GitHub",
           "copy": "copy", "copied": "copied", "print": "Print or save as PDF",
           "version": "Version", "lang": "Language", "search": "Search the documentation",
           "results": "results", "noresult": "Nothing found", "docs": "Docs",
           "tutorial": "Tutorial", "step": "Step", "done": "Done", "reset": "Reset progress"},
    "fr": {"filter": "Filtrer la documentation…", "onpage": "Sur cette page",
           "prev": "Précédent", "next": "Suivant", "edit": "Modifier cette page sur GitHub",
           "copy": "copier", "copied": "copié", "print": "Imprimer ou enregistrer en PDF",
           "version": "Version", "lang": "Langue", "search": "Rechercher dans la documentation",
           "results": "résultats", "noresult": "Aucun résultat", "docs": "Docs",
           "tutorial": "Tutoriel", "step": "Étape", "done": "Terminé", "reset": "Réinitialiser"},
}


def load(name):
    return json.loads((DATA / name).read_text(encoding="utf-8"))


# --------------------------------------------------------------------
# Generated bodies
# --------------------------------------------------------------------
def card_reference(cards, lang):
    """One page listing every card, plus a page per card generated
    separately. Written from the manifests, never by hand."""
    by_cat = {}
    for c in cards:
        by_cat.setdefault(c["category"], []).append(c)
    if lang == "en":
        lede = ('<p class="doc-lede">Generated from the card manifests. Every port, '
                'every parameter and every default below is read from the same file '
                'the application loads, so this page cannot drift from the software.</p>')
    else:
        lede = ('<p class="doc-lede">Générée depuis les manifestes des cards. Chaque port, '
                'chaque paramètre et chaque valeur par défaut vient du fichier que '
                "l'application charge, donc cette page ne peut pas diverger du logiciel.</p>")
    out = [lede]
    for cat in sorted(by_cat):
        out.append(f'<h2 id="{cat.replace(".", "-")}">{html.escape(cat)}</h2>')
        out.append('<table class="spec"><tr><th>Card</th><th>Summary</th><th>Since</th></tr>')
        for c in sorted(by_cat[cat], key=lambda x: x["name"]):
            out.append(
                f'<tr><td><a class="link" href="/docs/{lang_prefix(lang)}card/{slug_of(c)}/">'
                f'{html.escape(c["name"])}</a></td>'
                f'<td>{html.escape(c.get("summary", ""))}</td>'
                f'<td><code>{html.escape(c.get("since", ""))}</code></td></tr>')
        out.append('</table>')
    return "\n".join(out)


def slug_of(card):
    return card["id"].split(".")[-1].replace("_", "-")


def card_page(c, lang):
    t = UI[lang]
    rows = []
    for pid, p in (c.get("params") or {}).items():
        default = p.get("default")
        default = "true" if default is True else "false" if default is False else default
        values = ", ".join(p.get("values", [])) if p.get("type") == "enum" else ""
        rows.append(
            f'<tr><td><code>{html.escape(pid)}</code></td>'
            f'<td><code>{html.escape(p.get("type", ""))}</code></td>'
            f'<td><code>{html.escape(str(default))}</code>'
            f'{" " + html.escape(p.get("unit", "")) if p.get("unit") else ""}</td>'
            f'<td>{html.escape(p.get("doc", "") or "")}'
            f'{"<br /><span class=\'small muted\'>one of: " + html.escape(values) + "</span>" if values else ""}</td></tr>')

    ports = []
    for kind, key in (("input", "inputs"), ("output", "outputs")):
        for p in c.get(key, []):
            ports.append(f'<tr><td><code>{html.escape(p["id"])}</code></td>'
                         f'<td>{kind}</td><td><code>{html.escape(p["type"])}</code></td>'
                         f'<td>{html.escape(p.get("doc", "") or "")}</td></tr>')

    val = c.get("validation")
    val_html = ""
    if val:
        val_html = (
            f'<h2 id="validation">Validation</h2>'
            f'<p>Checked against an independent implementation on a real recording.</p>'
            f'<table class="spec">'
            f'<tr><th>Reference</th><td>{html.escape(val["reference"])}</td></tr>'
            f'<tr><th>Dataset</th><td>{html.escape(val["dataset"])}</td></tr>'
            f'<tr><th>Agreement</th><td class="metric">{html.escape(val["agreement"])}</td></tr>'
            f'</table>'
            f'<p class="small muted">Confirm these figures against a current harness '
            f'run before citing them. <a class="link" href="/docs/{lang_prefix(lang)}validation/">'
            f'How validation works</a></p>')

    return f'''<p class="doc-lede">{html.escape(c.get("summary", ""))}</p>

<table class="spec">
  <tr><th>Identifier</th><td><code>{html.escape(c["id"])}</code></td></tr>
  <tr><th>Category</th><td><code>{html.escape(c["category"])}</code></td></tr>
  <tr><th>Since</th><td><code>{html.escape(c.get("since", ""))}</code></td></tr>
</table>

<h2 id="ports">Ports</h2>
<table class="spec"><tr><th>Port</th><th>Direction</th><th>Type</th><th>Notes</th></tr>
{"".join(ports)}</table>

<h2 id="parameters">Parameters</h2>
<table class="spec"><tr><th>Name</th><th>Type</th><th>Default</th><th>Meaning</th></tr>
{"".join(rows)}</table>

{val_html}

<h2 id="manifest">Manifest</h2>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>card.json</span></div></div>
<pre class="code-body" style="margin:0">{html.escape(json.dumps(
    {"id": c["id"], "name": c["name"], "category": c["category"],
     "inputs": c.get("inputs", []), "outputs": c.get("outputs", []),
     "params": c.get("params", {})}, indent=2))}</pre></div>
'''


def errors_index(errors, lang):
    intro = ('<p class="doc-lede">When the application shows a code like '
             '<code>SS-E042</code>, this is where it points. Each entry says what '
             'the code means, why it happens, and what to do.</p>'
             if lang == "en" else
             '<p class="doc-lede">Quand l\'application affiche un code comme '
             '<code>SS-E042</code>, c\'est ici qu\'il renvoie. Chaque entrée dit ce '
             'que le code signifie, pourquoi il survient, et quoi faire.</p>')
    rows = "".join(
        f'<tr><td><a class="link" href="/docs/{lang_prefix(lang)}errors/{e["code"]}/">'
        f'<code>{e["code"]}</code></a></td>'
        f'<td>{html.escape(e["title"])}</td>'
        f'<td><span class="err-sev {e["severity"]}">{e["severity"]}</span></td></tr>'
        for e in errors)
    return (intro + '<table class="spec"><tr><th>Code</th><th>Meaning</th>'
            f'<th>Level</th></tr>{rows}</table>')


def error_page(e, lang):
    lab = ("What it means", "Why it happens", "What to do") if lang == "en" else \
          ("Ce que ça veut dire", "Pourquoi ça arrive", "Quoi faire")
    return f'''<p class="doc-lede"><span class="err-sev {e["severity"]}">{e["severity"]}</span>
  {html.escape(e["title"])}</p>

<h2 id="cause">{lab[1]}</h2>
<p>{html.escape(e["cause"])}</p>

<h2 id="fix">{lab[2]}</h2>
<p>{html.escape(e["fix"])}</p>

<p class="small muted" style="margin-top:28px">Still stuck? Ask on the
  <a class="link" href="/community/">forum</a> with the code and what you were doing.</p>
'''


def glossary_page(terms, lang):
    intro = ('<p class="doc-lede">Terms used across this documentation and inside '
             'the application. Anywhere one of these appears in the docs, hovering '
             'it shows the definition.</p>' if lang == "en" else
             '<p class="doc-lede">Termes employés dans cette documentation et dans '
             "l'application. Partout où l'un d'eux apparaît, le survol affiche la "
             'définition.</p>')
    rows = "".join(
        f'<tr><td id="term-{html.escape(k.lower())}"><b>{html.escape(k)}</b></td>'
        f'<td>{html.escape(v)}</td></tr>'
        for k, v in sorted(terms.items(), key=lambda kv: kv[0].lower()))
    return intro + f'<table class="spec">{rows}</table>'


def shortcuts_page(lang):
    groups = [
        ("Canvas", [("Space then drag", "Pan the canvas"), ("Ctrl or Cmd then scroll", "Zoom"),
                    ("Ctrl/Cmd + 0", "Fit the graph to the window"), ("Delete", "Remove the selection"),
                    ("Ctrl/Cmd + D", "Duplicate the selection"), ("Ctrl/Cmd + A", "Select everything"),
                    ("Alt then drag", "Copy a card while dragging")]),
        ("File", [("Ctrl/Cmd + N", "New pipeline"), ("Ctrl/Cmd + O", "Open"),
                  ("Ctrl/Cmd + S", "Save"), ("Ctrl/Cmd + Shift + S", "Save as"),
                  ("Ctrl/Cmd + I", "Import a recording")]),
        ("Run", [("Ctrl/Cmd + R", "Run the pipeline"), ("Ctrl/Cmd + Shift + R", "Run from the selected card"),
                 ("Escape", "Stop the current run")]),
        ("Views", [("Ctrl/Cmd + 1", "Builder"), ("Ctrl/Cmd + 2", "Gears"),
                   ("Ctrl/Cmd + 3", "Visualizer"), ("Ctrl/Cmd + B", "Toggle the side panel"),
                   ("Ctrl/Cmd + F", "Find a card in the palette")]),
        ("Editing", [("Ctrl/Cmd + Z", "Undo"), ("Ctrl/Cmd + Shift + Z", "Redo"),
                     ("Ctrl/Cmd + C", "Copy"), ("Ctrl/Cmd + V", "Paste")]),
    ]
    out = ['<p class="doc-lede">On macOS, use Cmd where Ctrl is written.</p>'
           if lang == "en" else
           '<p class="doc-lede">Sur macOS, utilisez Cmd là où Ctrl est écrit.</p>']
    for title, rows in groups:
        out.append(f'<h2 id="{title.lower()}">{title}</h2>')
        out.append('<table class="spec"><tr><th>Keys</th><th>Does</th></tr>' +
                   "".join(f'<tr><td><kbd>{html.escape(k)}</kbd></td><td>{html.escape(v)}</td></tr>'
                           for k, v in rows) + '</table>')
    return "\n".join(out)


def lang_prefix(lang):
    return "" if lang == "en" else "fr/"


HAND_WRITTEN = {}


def load_hand_written():
    """Cookbook recipes, tutorials, migration guides and validation.
    Written here rather than in the source page because they did not
    exist before."""
    HAND_WRITTEN.update({
        "first-pipeline": ('''<p class="doc-lede">A guided walk from an empty canvas to a filtered,
epoched recording. Each step is checked off as you go, and the progress is kept
if you leave and come back.</p>

<div data-tutorial="first-pipeline">
  <div class="tut-step" data-step="1">
    <h3>Open a recording</h3>
    <p><b>File then Import</b>, and pick an EDF or BrainVision file. If you have
      none at hand, the Datasets panel can fetch a public one from OpenNeuro.</p>
    <p>A loader card appears on the canvas with the channel count and the
      sampling rate in its title.</p>
  </div>
  <div class="tut-step" data-step="2">
    <h3>Look at the raw signal</h3>
    <p>Click the output port of the loader card. The visualizer opens on that
      point in the graph. Scroll through a minute or two: you are looking for
      drift, flat channels and obvious line noise.</p>
  </div>
  <div class="tut-step" data-step="3">
    <h3>Add a high-pass filter</h3>
    <p>Drag <b>High Pass</b> from the palette and wire the loader into it. Set
      <code>l_freq</code> to 1 Hz. Open the gears view: the transition width
      shows as resolved, for example "auto to 413 taps".</p>
  </div>
  <div class="tut-step" data-step="4">
    <h3>Remove line noise</h3>
    <p>Add <b>Notch</b> after the high pass. Set <code>freq</code> to 50 or 60
      depending on where you are, and leave three harmonics.</p>
  </div>
  <div class="tut-step" data-step="5">
    <h3>Re-reference</h3>
    <p>Add <b>Common Average Reference</b>, or <b>Bipolar Reference</b> for
      intracranial data. Compare the visualizer before and after: shared noise
      should drop.</p>
  </div>
  <div class="tut-step" data-step="6">
    <h3>Epoch around events</h3>
    <p>Add <b>Epoch</b>. Set <code>tmin</code> to -0.5 and <code>tmax</code> to
      1.0. If the events table is empty, check the labels on the loader card.</p>
  </div>
  <div class="tut-step" data-step="7">
    <h3>Reject bad trials</h3>
    <p>Add <b>Reject by Variance</b> with the threshold at 4 standard
      deviations. Its report output tells you how many trials went and why.</p>
  </div>
  <div class="tut-step" data-step="8">
    <h3>Save the pipeline</h3>
    <p><b>Ctrl/Cmd + S</b>. The file is the analysis: archive it next to your
      data, and anyone opening it runs exactly what you ran.</p>
  </div>
</div>''', "Your first pipeline"),

        "recipe-ccep-soz": ('''<p class="doc-lede"><b>Problem.</b> You have a stimulation recording and a
clinical seizure onset zone label, and you want to know whether the evoked
responses agree with it.</p>

<h2 id="pipeline">The pipeline</h2>
<ol>
  <li><b>Bipolar Reference</b> — intracranial data, so reference against the neighbouring contact.</li>
  <li><b>Epoch</b> — tmin -0.5, tmax 1.0, around stimulation onset.</li>
  <li><b>Reject by Variance</b> — 4 standard deviations, per channel.</li>
  <li><b>Crowther Artefact Removal</b> — the stimulation pulse itself.</li>
  <li>Average by stimulation site.</li>
  <li><b>Morse Wavelet</b> — 2 to 200 Hz, 60 bins.</li>
  <li>Significance testing, then <b>FDR Correction</b> at alpha 0.05.</li>
  <li>Zone fractions and graph centrality.</li>
  <li>Compare against the clinical label.</li>
</ol>

<h2 id="watch">What to watch</h2>
<p>Run the artefact removal <i>after</i> rejection, not before: a trial dominated
by the pulse is exactly the one you want rejected, and cleaning it first hides
that.</p>
<p>The wavelet step is where the memory goes. On a high-density montage,
decimate first or process channels in groups. See <a class="link" href="/docs/errors/SS-E060/">SS-E060</a>.</p>''',
                           "From stimulation to seizure onset zone"),

        "recipe-line-noise": ('''<p class="doc-lede"><b>Problem.</b> A sharp peak at 50 or 60 Hz and its
multiples dominates the spectrum.</p>

<h2 id="pipeline">The pipeline</h2>
<ol>
  <li><b>Notch</b> — freq 50 or 60, harmonics 3, width 1 Hz.</li>
  <li>Look at the spectrum again before doing anything else.</li>
</ol>

<h2 id="watch">What to watch</h2>
<p>Do not reach for a band-stop that is wider than it needs to be. Line noise is
narrow; a wide notch takes real signal with it, and at 50 Hz that means the
lower gamma band.</p>
<p>If the peak persists after notching, the cause is usually a bad ground or a
single misbehaving channel rather than the mains. Look at channels
individually.</p>''', "Removing line noise"),

        "recipe-drift": ('''<p class="doc-lede"><b>Problem.</b> Slow drift dominates the recording, and
trial rejection removes everything.</p>

<h2 id="pipeline">The pipeline</h2>
<ol>
  <li><b>High Pass</b> — l_freq 1 Hz for most work, 0.1 Hz if you need slow components.</li>
  <li><b>Epoch</b> — after the filter, never before.</li>
  <li><b>Reject by Variance</b>.</li>
</ol>

<h2 id="watch">What to watch</h2>
<p>The order matters more than the cutoff. Rejecting trials before removing
drift means the variance you threshold on is mostly drift, which is what
produces <a class="link" href="/docs/errors/SS-E030/">SS-E030</a>.</p>
<p>A 1 Hz high pass distorts slow evoked components. If you are studying them,
use 0.1 Hz and accept a longer filter.</p>''', "Handling slow drift"),

        "recipe-tf": ('''<p class="doc-lede"><b>Problem.</b> Time-frequency decomposition on a long,
high-density recording exhausts memory or takes hours.</p>

<h2 id="pipeline">The pipeline</h2>
<ol>
  <li>Filter and epoch first, so the decomposition sees only the trials.</li>
  <li>Decimate to twice the highest frequency you care about.</li>
  <li><b>Morse Wavelet</b> — reduce <code>n_freqs</code> before reducing the range.</li>
</ol>

<h2 id="watch">What to watch</h2>
<p>The output size is trials times channels times frequencies times samples. Halving
the frequency bins halves the memory; halving the sampling rate halves it again.
Both are usually available before you need to reduce the frequency range.</p>''',
                      "Time-frequency on long recordings"),

        "migration": ('''<p class="doc-lede">What changes between versions, and what to do about it
in a pipeline you already have.</p>

<h2 id="to-0-9">Moving to 0.9</h2>
<p>0.9 is the first public beta. There is nothing to migrate from, but there is
something to know about migrating <i>away</i> from it: the pipeline file format
is not frozen yet.</p>
<ul>
  <li>Record the version you ran, from <b>Help then About</b>.</li>
  <li>Archive the pipeline file next to your data.</li>
  <li>If a later version cannot open a file, the release notes will say so and
    what to do.</li>
</ul>

<h2 id="policy">The policy from 1.0</h2>
<p>From 1.0, a pipeline saved on any 1.x version will open on any later 1.x
version. Card parameters may be added, never removed or renamed within a major
version. A card that must change incompatibly gets a new identifier and the old
one is marked deprecated, with the replacement linked from its marketplace
page.</p>''', "Migration guides"),

        "validation": ('''<p class="doc-lede">A card is accepted once its output has been compared, on a
real recording, against a reference computed separately in Python with
MNE-Python or an equivalent library. A card that merely runs, or that agrees
with an earlier version of itself, is not validated.</p>

<h2 id="principle">The principle</h2>
<p>The reference is not a specification the card has to imitate. It is the
instrument that confirms a given set of parameters produces the right
calculation. Cards stay fully adjustable; the check confirms the mathematics,
not a preferred setting.</p>

<h2 id="results">Recorded results</h2>
<table class="spec">
  <tr><th>Card</th><th>Reference</th><th>Dataset</th><th>Agreement</th></tr>
  <tr><td><code>bipolar</code></td><td>mne.set_bipolar_reference</td><td>ds004457 sub-1</td><td class="metric">r = 1.00, max delta 4.7e-9</td></tr>
  <tr><td><code>car</code></td><td>MNE average reference</td><td>P05</td><td class="metric">r = 1.00, max delta 2e-10</td></tr>
  <tr><td><code>low_pass</code></td><td>MNE FIR filter</td><td>P01</td><td class="metric">r = 0.9998</td></tr>
  <tr><td><code>high_pass</code></td><td>MNE FIR filter</td><td>P01</td><td class="metric">r = 0.9963</td></tr>
  <tr><td><code>band_pass</code></td><td>MNE FIR filter</td><td>P01</td><td class="metric">r = 0.99</td></tr>
  <tr><td><code>crowther</code></td><td>artefact-removal reference</td><td>ds004457 sub-1</td><td class="metric">max delta 1.9e-9</td></tr>
</table>
<div class="callout"><div>Confirm these figures against a current harness run
  before citing them. They are recorded per card as the harness runs.</div></div>

<h2 id="replay">Replaying the check</h2>
<p>The harness ships with the repository. It recomputes the reference from
scratch, then compares channel by channel with the card output. A disagreement
beyond tolerance fails the card, not the test.</p>''', "Validation method"),
    })


def build():
    cards = load("cards.json")
    errors = load("errors.json")
    glossary = load("glossary.json")
    load_hand_written()

    src = SRC.read_text(encoding="utf-8") if SRC.exists() else ""
    sections = extract_sections(src) if src else {}
    shell = (ROOT / "tools" / "doc_shell.html").read_text(encoding="utf-8")

    index = []
    written = 0

    for lang in ("en", "fr"):
        pref = lang_prefix(lang)
        seq = []
        for gname, gid, items in TREE:
            for slug, ten, tfr, srcid in items:
                seq.append((slug, ten if lang == "en" else tfr, srcid,
                            gname if lang == "en" else GROUP_FR[gname]))

        for i, (slug, title, srcid, group) in enumerate(seq):
            if slug == "card-reference":
                content = card_reference(cards, lang)
            elif slug == "errors":
                content = errors_index(errors, lang)
            elif slug == "glossary":
                content = glossary_page(glossary, lang)
            elif slug == "shortcuts":
                content = shortcuts_page(lang)
            elif slug in HAND_WRITTEN:
                content = HAND_WRITTEN[slug][0]
            elif srcid and srcid in sections:
                content = sections[srcid][1]
            else:
                content = "<p>This page is still to be written.</p>"

            content = re.sub(r"\s*\breveal\b", "", content)
            content = mark_glossary(content, glossary)

            prev_p = (seq[i - 1][0], seq[i - 1][1]) if i > 0 else None
            next_p = (seq[i + 1][0], seq[i + 1][1]) if i < len(seq) - 1 else None

            out = ROOT / "docs" / pref.rstrip("/") / slug / "index.html" if pref else \
                  ROOT / "docs" / slug / "index.html"
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_text(page_html(slug, title, group, content, prev_p, next_p,
                                     shell, lang, seq), encoding="utf-8")
            written += 1
            index.append({"u": f"/docs/{pref}{slug}/", "t": title, "g": group,
                          "l": lang, "b": text_of(content)[:1400]})

        # one page per card
        for c in cards:
            s = slug_of(c)
            out = ROOT / "docs" / pref.rstrip("/") / "card" / s / "index.html" if pref else \
                  ROOT / "docs" / "card" / s / "index.html"
            out.parent.mkdir(parents=True, exist_ok=True)
            body = mark_glossary(card_page(c, lang), glossary)
            out.write_text(page_html("card-reference", c["name"],
                                     "Cards" if lang == "en" else "Cards",
                                     body, None, None, shell, lang, seq,
                                     crumb_extra=c["name"]), encoding="utf-8")
            written += 1
            index.append({"u": f"/docs/{pref}card/{s}/", "t": c["name"],
                          "g": "Card reference", "l": lang,
                          "b": c.get("summary", "") + " " + text_of(body)[:900]})

        # one page per error code
        for e in errors:
            out = ROOT / "docs" / pref.rstrip("/") / "errors" / e["code"] / "index.html" if pref else \
                  ROOT / "docs" / "errors" / e["code"] / "index.html"
            out.parent.mkdir(parents=True, exist_ok=True)
            out.write_text(page_html("errors", f'{e["code"]} {e["title"]}',
                                     "Reference" if lang == "en" else "Référence",
                                     error_page(e, lang), None, None, shell, lang, seq,
                                     crumb_extra=e["code"]), encoding="utf-8")
            written += 1
            index.append({"u": f"/docs/{pref}errors/{e['code']}/",
                          "t": f'{e["code"]} {e["title"]}', "g": "Error codes",
                          "l": lang, "b": e["cause"] + " " + e["fix"]})

        # the hub
        hub = ROOT / "docs" / pref.rstrip("/") / "index.html" if pref else ROOT / "docs" / "index.html"
        hub.parent.mkdir(parents=True, exist_ok=True)
        hub.write_text(hub_html(shell, lang, seq), encoding="utf-8")
        written += 1

    (ROOT / "assets" / "search-index.json").write_text(
        json.dumps(index, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    (ROOT / "assets" / "glossary.json").write_text(
        json.dumps(glossary, ensure_ascii=False), encoding="utf-8")

    print(f"{written} pages, {len(index)} entries in the search index")
    return 0


def text_of(html_str):
    return re.sub(r"\s+", " ", re.sub(r"<[^>]+>", " ", html_str)).strip()


def mark_glossary(content, terms):
    """Wrap the first occurrence of each glossary term outside tags, so
    hovering shows its definition. First occurrence only: marking every
    one turns the page into a minefield of dotted underlines."""
    seen = set()
    parts = re.split(r"(<[^>]+>|<code>.*?</code>|<pre.*?</pre>)", content, flags=re.S)
    for i, part in enumerate(parts):
        if part.startswith("<"):
            continue
        for term in sorted(terms, key=len, reverse=True):
            if term.lower() in seen:
                continue
            pattern = r"\b" + re.escape(term) + r"\b"
            m = re.search(pattern, part)
            if m:
                seen.add(term.lower())
                parts[i] = part[:m.start()] + \
                    f'<span class="gloss" data-term="{html.escape(term)}">{m.group(0)}</span>' + \
                    part[m.end():]
                part = parts[i]
    return "".join(parts)


def extract_sections(src):
    body = src[src.index("<article"):src.index("</article>")] if "<article" in src else src
    parts = re.split(r'(<h[23] id="[^"]+"[^>]*>.*?</h[23]>)', body, flags=re.S)
    out, cur_id, cur_title, buf = {}, None, None, []
    for chunk in parts:
        m = re.match(r'<h[23] id="([^"]+)"[^>]*>(.*?)</h[23]>', chunk, re.S)
        if m:
            if cur_id:
                out[cur_id] = (cur_title, "".join(buf).strip())
            cur_id = m.group(1)
            cur_title = re.sub(r"<[^>]+>", "", m.group(2)).strip()
            buf = []
        elif cur_id:
            buf.append(chunk)
    if cur_id:
        out[cur_id] = (cur_title, "".join(buf).strip())
    return out


def rail_html(active_slug, lang, seq):
    t = UI[lang]
    pref = lang_prefix(lang)
    rows = ['<aside class="doc-rail" id="docRail">',
            '  <div class="doc-switchers">',
            f'    <select class="doc-switch" id="docVersion" aria-label="{t["version"]}">']
    for v in VERSIONS:
        rows.append(f'      <option value="{v["id"]}"{" selected" if v["current"] else ""}>{v["label"]}</option>')
    rows.append('    </select>')
    rows.append(f'    <select class="doc-switch" id="docLang" aria-label="{t["lang"]}">')
    for l in LANGS:
        rows.append(f'      <option value="{l["id"]}"{" selected" if l["id"] == lang else ""}>{l["label"]}</option>')
    rows += ['    </select>', '  </div>',
             '  <div class="doc-rail-search">',
             '    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="7"/><path d="m21 21-4.3-4.3"/></svg>',
             f'    <input type="search" id="docSearch" placeholder="{t["filter"]}" aria-label="{t["search"]}" />',
             '  </div>',
             '  <div id="docResults" class="doc-results" hidden></div>',
             '  <div class="doc-rail-inner">',
             '    <div class="doc-rail-track"></div>',
             '    <div class="doc-rail-dot"></div>']
    for gname, gid, items in TREE:
        label = gname if lang == "en" else GROUP_FR[gname]
        rows.append(f'    <div class="doc-group" data-group="{gid}">')
        rows.append('      <button class="doc-group-head" type="button" aria-expanded="true">')
        rows.append('        <svg class="chev" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><path d="m6 9 6 6 6-6"/></svg>')
        rows.append(f'        {html.escape(label)}')
        rows.append('      </button>')
        rows.append('      <div class="doc-group-body">')
        for slug, ten, tfr, _ in items:
            title = ten if lang == "en" else tfr
            cls = ' class="active"' if slug == active_slug else ""
            rows.append(f'        <a href="/docs/{pref}{slug}/"{cls}>{html.escape(title)}</a>')
        rows.append('      </div>')
        rows.append('    </div>')
    rows += ['  </div>', '</aside>']
    return "\n".join(rows)


def toc_html(content, lang):
    heads = re.findall(r'<h2 id="([^"]+)"[^>]*>(.*?)</h2>', content, re.S)
    if not heads:
        return ""
    rows = [f'<aside class="doc-toc" id="docToc">', f'  <h5>{UI[lang]["onpage"]}</h5>']
    for hid, htxt in heads:
        rows.append(f'  <a href="#{hid}">{html.escape(re.sub(r"<[^>]+>", "", htxt).strip())}</a>')
    rows += ['  <div class="doc-toc-tools">',
             f'    <button class="doc-tool" onclick="window.print()">{UI[lang]["print"]}</button>',
             '  </div>', '</aside>']
    return "\n".join(rows)


def page_html(slug, title, group, content, prev_p, next_p, shell, lang, seq, crumb_extra=None):
    t = UI[lang]
    pref = lang_prefix(lang)
    desc = text_of(content)[:155].replace('"', "'")

    pager = ['<nav class="doc-pager">']
    if prev_p:
        pager.append(f'  <a href="/docs/{pref}{prev_p[0]}/"><div class="dir">&larr; {t["prev"]}</div>'
                     f'<div class="ttl">{html.escape(prev_p[1])}</div></a>')
    else:
        pager.append("  <span></span>")
    if next_p:
        pager.append(f'  <a class="next" href="/docs/{pref}{next_p[0]}/"><div class="dir">{t["next"]} &rarr;</div>'
                     f'<div class="ttl">{html.escape(next_p[1])}</div></a>')
    else:
        pager.append("  <span></span>")
    pager.append("</nav>")

    crumbs = f'<a href="/docs/{pref}">{t["docs"]}</a> / {html.escape(group)}'
    if crumb_extra:
        crumbs += f" / {html.escape(crumb_extra)}"

    edit = f'{REPO_EDIT}/_data' if slug in ("card-reference", "errors", "glossary") else f'{REPO_EDIT}/_source.html'

    main = f'''<div class="doc-shell">
{rail_html(slug, lang, seq)}
  <main class="doc-main">
    <div class="doc-crumbs">{crumbs}</div>
    <h1>{html.escape(title)}</h1>
{content}
{chr(10).join(pager)}
    <div class="doc-foot">
      <a class="doc-tool" href="{edit}" rel="noopener">{t["edit"]}</a>
      <button class="doc-tool" onclick="window.print()">{t["print"]}</button>
    </div>
    <div data-thread="docs/{slug}"></div>
  </main>
{toc_html(content, lang)}
</div>'''

    return (shell
            .replace("{{TITLE}}", html.escape(title) + " - Signal Studio Docs")
            .replace("{{DESC}}", desc)
            .replace("{{CANON}}", f"https://eeg.studio/docs/{pref}{slug}/")
            .replace("{{BODY}}", main)
            .replace('<html lang="en">', f'<html lang="{lang}">'))


def hub_html(shell, lang, seq):
    t = UI[lang]
    pref = lang_prefix(lang)
    cards_blocks = []
    for gname, gid, items in TREE:
        label = gname if lang == "en" else GROUP_FR[gname]
        links = "\n".join(
            f'      <li><a href="/docs/{pref}{s}/">{html.escape(ten if lang == "en" else tfr)}</a></li>'
            for s, ten, tfr, _ in items)
        cards_blocks.append(f'''  <section class="doc-hub-group">
    <h2>{html.escape(label)}</h2>
    <ul>
{links}
    </ul>
  </section>''')

    lede = ("One page per component. The rail on the left follows where you are, "
            "and every page links to the next, so the documentation also reads "
            "end to end." if lang == "en" else
            "Une page par composant. Le rail de gauche suit où vous êtes, et chaque "
            "page mène à la suivante, donc la documentation se lit aussi d'un bout "
            "à l'autre.")

    body = f'''<div class="doc-shell">
{rail_html(None, lang, seq)}
  <main class="doc-main">
    <div class="doc-crumbs">{t["docs"]}</div>
    <h1>Documentation</h1>
    <p class="doc-lede">{lede}</p>
    <div class="doc-hub">
{chr(10).join(cards_blocks)}
    </div>
  </main>
</div>'''
    return (shell.replace("{{TITLE}}", "Documentation - Signal Studio")
                 .replace("{{DESC}}", lede[:155])
                 .replace("{{CANON}}", f"https://eeg.studio/docs/{pref}")
                 .replace("{{BODY}}", body)
                 .replace('<html lang="en">', f'<html lang="{lang}">'))


if __name__ == "__main__":
    sys.exit(build())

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
import sys as _sys, pathlib as _pl
_sys.path.insert(0, str(_pl.Path(__file__).resolve().parent))
from icons import icon  # noqa: E402
import docs_create  # noqa: E402
import docs_about  # noqa: E402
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
import docs_app_folders  # noqa: E402,F401  (the Cards panel folders)
import docs_app_pages  # noqa: E402
import docs_app_ui  # noqa: E402
import docs_app_pages2  # noqa: E402
import docs_app_more_pages  # noqa: E402
from docs_app_cards import CARDS as APP_CARDS, FAMILIES as APP_FAMILIES  # noqa: E402


def _t(*pairs):
    return [(slug, title, title, None) for slug, title in pairs]


TREE = [
    ("Getting started", "start", _t(
        ("overview", "What Signal Studio is"), ("install", "Install"), ("tour", "A tour of the window"),
        ("first-pipeline", "Your first pipeline"), ("concepts", "Words you will see"))),
    ("The window", "window", _t(
        ("menus", "Every menu, item by item"), ("ui-toolbar", "The tool bar"), ("ui-card-toolbar", "The card tool bar"),
        ("panel-files", "Files panel"), ("panel-cards", "Cards panel"), ("panel-market", "Market panel"),
        ("panel-model-library", "Model Library panel"), ("panel-workflows", "Workflows panel"),
        ("panel-composites", "Composites panel"), ("panel-datasets", "Datasets panel"),
        ("panel-favorites", "Favorites panel"), ("panel-console", "Console"),
        ("ui-import", "The Import window"), ("ui-export", "The Export window"),
        ("ui-event-rules", "The Event Mapper rules window"), ("ui-mcp", "The Claude Desktop window"),
        ("ui-visualizer-tools", "The Visualizer tool bar"))),
    ("Your data", "data", _t(
        ("data-open", "Open a recording"), ("data-formats", "File formats"), ("data-datasets", "Public datasets"),
        ("data-visualizer", "Look at the raw signal"), ("data-events", "Events and markers"))),
    ("The Builder", "workflows", _t(
        ("builder", "The canvas"), ("builder-panels", "The side panels"), ("wf-pipeline", "How a run works"),
        ("wf-exec", "Run, stop and the console"), ("gears", "The Gears tab"), ("code-tab", "The Code tab"),
        ("composites", "Composites"), ("wf-share", "Save, open and share"))),
    ("Cards", "cards", _t(("cards", "What a card is"), ("card-reference", "All cards"))
        + _t(*[("cards-" + f[0], f[1]) for f in APP_FAMILIES])),
    ("Plots", "plots", _t(("plots", "Plots and figures"), ("plots-read", "Reading the figures"),
                          ("plots-export", "Save a figure"))),
    ("Workflows and papers", "library", _t(("library-workflows", "Ready-made workflows"),
                                           ("papers", "Papers: reproduce a study"))),
    ("Models", "models", _t(("models", "Machine learning, the idea"), ("model-catalog", "The Model Library"),
                            ("model-io", "Model ports"), ("model-train", "Train well, test honestly"))
        + _t(*[(docs_app_more_pages.model_slug(m[0]), m[1]) for m in docs_app_more_pages.MODELS])),
    ("AI", "ai", _t(("ai-assistants", "AI assistants"), ("ai-mcp", "Use Claude Desktop"))),
    ("Create your own", "create", [(slug, title, title, None) for slug, title in docs_create.PAGES]
        + _t(("card-anatomy", "Anatomy of a card"), ("card-authoring", "Authoring a card"),
             ("card-skins", "Skinning a card"), ("instruments", "Instruments and skins"))),
    ("About the software", "app", [(slug, title, title, None) for slug, title in docs_about.PAGES]),
    ("Settings", "settings", _t(("preferences", "Preferences"), ("shortcuts", "Keyboard shortcuts"))),
    ("Help", "reference", _t(
        ("troubleshooting", "When something goes wrong"), ("recipe-erp", "Recipe: a clean ERP"),
        ("recipe-resting", "Recipe: resting state"), ("recipe-motor", "Recipe: motor imagery"),
        ("recipe-line-noise", "Recipe: power line noise"), ("recipe-drift", "Recipe: slow drift"),
        ("about-figures", "How the figures are made"), ("glossary", "Glossary"), ("errors", "Error codes"), ("validation", "Validation method"),
        ("migration", "Migration guides"))),
]

# Public text is English only: the French tree reuses the English group names.
GROUP_FR = {g[0]: g[0] for g in TREE}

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
        "overview": ("""<p class="doc-lede">Signal Studio is a workspace for analysing neural
recordings where every step of the analysis can be opened, adjusted and checked.</p>

<h2 id="idea">The idea</h2>
<p>Most analysis pipelines are scripts. A script works, but its decisions are
invisible: which window function, which transition width, whether the filter ran
before or after epoching. Those decisions change results, and they are buried in
function arguments spread across several files.</p>
<p>Here, each step is a <b>card</b> on a canvas. Every parameter that affects the
output is on the card, visible, with its resolved value. Open the gears view and
you see the operations inside.</p>

<h2 id="pipeline">A pipeline is a file</h2>
<p>Wiring cards together produces a graph, and the graph is a file you can save,
send and re-open. Handing it to a colleague hands them the analysis, not a
description of it. Archive it next to your data and the run is reproducible.</p>

<h2 id="validated">Cards are checked</h2>
<p>Every built-in card is compared against an independent implementation computed
separately in Python, on a real recording, before it is accepted. The agreement
figures are published on the <a class="link" href="/validation/">validation
dashboard</a>. A card that merely runs is not validated.</p>

<h2 id="local">It runs on your machine</h2>
<p>No account is needed to install or use it. Recordings never leave the machine;
there is no code path that uploads one. See
<a class="link" href="/data-location/">data location</a> if your institution needs
that in writing.</p>

<h2 id="next">Where to go next</h2>
<p><a class="link" href="/docs/install/">Install it</a>, then follow
<a class="link" href="/docs/first-pipeline/">your first pipeline</a>. If you would
rather read first, <a class="link" href="/docs/concepts/">concepts</a> explains the
vocabulary.</p>""", "Overview"),

        "install": ("""<p class="doc-lede">Windows, macOS and Linux. Nothing else is required: the
Python interpreter and every dependency ship inside the package.</p>

<h2 id="windows">Windows</h2>
<p>Download the <code>.msi</code> from the <a class="link" href="/download/">download page</a> and run
it. It needs Windows 10 or 11 (64-bit) and about 1.5 GB of free disk space. The installer is large
because it carries a complete Python environment; that is why you do not have to install anything
else.</p>
<div class="callout"><div><b>Windows will warn you on first launch.</b> The installer is not yet
signed with a commercial certificate, so SmartScreen shows "Windows protected your PC". Click
"More info" then "Run anyway". To be sure you have the real file, compare its SHA-256 with the
published one (<a class="link" href="/docs/about-releases/#verify">how</a>).</div></div>

<h2 id="macos">macOS</h2>
<p>Download the <code>.dmg</code>, open it and drag Signal Studio to Applications. It needs macOS 13 or
later on Apple silicon (M1 or later).</p>
<div class="callout"><div><b>macOS asks once.</b> The app is sealed but not yet notarized by Apple.
Open it, close the warning, then go to System Settings &gt; Privacy &amp; Security and click
"Open Anyway".</div></div>

<h2 id="linux">Linux</h2>
<p>Ubuntu 22.04 or newer, Debian 12, Fedora 38 or newer (x64). Install the <code>.deb</code> with
<code>sudo apt install ./SignalStudio-&lt;version&gt;-linux-amd64.deb</code>, or unpack the
<code>.tar.gz</code> anywhere and run <code>./signal-studio</code>. The system needs
<code>libgtk-3-0</code> and <code>libwebkit2gtk-4.1-0</code>, present on most desktops.</p>

<h2 id="python">You do not need Python installed</h2>
<p>A bundled environment ships with the application, isolated from anything else on your machine.
It will not conflict with your conda environments, and your environments will not be used.</p>

<h2 id="where">Where things are installed</h2>
<table class="spec">
  <tr><th></th><th>Windows</th><th>macOS</th><th>Linux</th></tr>
  <tr><th>Application</th><td><code>C:\\Program Files\\Signal Studio</code></td>
      <td><code>/Applications/Signal Studio.app</code></td><td><code>/opt/signal-studio</code></td></tr>
  <tr><th>Your cards, workflows, extensions, preferences</th><td><code>%APPDATA%\\Signal Studio</code></td>
      <td><code>~/Library/Signal Studio</code></td><td><code>~/.config/Signal Studio</code></td></tr>
  <tr><th>Exports</th><td colspan="3"><code>Documents/Signal Studio/exports</code></td></tr>
</table>

<h2 id="updates">Updates</h2>
<p>The application checks once a day and offers an update when one exists. It never installs
anything without asking. Turn the check off in Help &gt; About Signal Studio &gt; Privacy, or for every
user of a computer with the environment variable <code>SIGNALSTUDIO_NO_UPDATE_CHECK=1</code>.</p>

<h2 id="more">More</h2>
<p>Checksums, signing, uninstalling: <a class="link" href="/docs/about-releases/">Releases, signing
and checksums</a>. What the app sends: <a class="link" href="/docs/about-privacy/">What the app
sends</a>.</p>""", "Installation"),

        "concepts": ("""<p class="doc-lede">Six words that mean something specific here. Worth
five minutes before anything else.</p>

<h2 id="card">Card</h2>
<p>One processing step. A folder with a manifest declaring its ports and its
parameters, and an implementation. A band-pass filter is a card; so is an epoching
step, a feature extractor, or a plot.</p>

<h2 id="port">Port</h2>
<p>A typed connection point. Inputs accept data, outputs produce it. Types are
checked when you wire: connecting <code>Epochs</code> to a port that only takes
<code>Raw</code> is refused with
<a class="link" href="/docs/errors/SS-E010/">SS-E010</a> rather than failing
halfway through a run.</p>

<h2 id="canvas">Canvas</h2>
<p>The surface where cards are placed and wired. The arrangement is the pipeline.</p>

<h2 id="gears">Gears view</h2>
<p>Opens a single card and shows the operations inside it, with every value
resolved. Where the card says <code>transition: auto</code>, the gears view says
<code>auto to 413 taps</code>. This is the part most people find most useful, and
it is the reason the software exists.</p>

<h2 id="workflow">Workflow</h2>
<p>A saved graph. The file records which cards ran, at which versions, with which
parameters. Opening it reproduces the analysis rather than approximating it.</p>

<h2 id="resolved">Resolved values</h2>
<p>Many parameters accept "auto". Auto is convenient and invisible, which is a bad
combination in an analysis. Everywhere a value resolves, the resolved number is
shown next to the setting, so what actually ran is never a mystery.</p>""", "Concepts"),

        "cards": ("""<p class="doc-lede">A card is one processing step, and everything that
changes its output is on its face.</p>

<h2 id="rule">The rule the built-in cards follow</h2>
<div class="callout"><div>Anything that changes the result appears as a parameter. A
value hard-coded in the implementation is treated as a bug, because it is invisible
to whoever reads the pipeline later.</div></div>

<h2 id="anatomy">What a card is made of</h2>
<table class="spec">
  <tr><th>Manifest</th><td><code>card.json</code>: identity, ports, parameters. Also draws the card, so there is no separate interface to write</td></tr>
  <tr><th>Implementation</th><td>Usually <code>run.py</code>, a single function receiving a context</td></tr>
  <tr><th>Panel</th><td>Optional <code>panel.html</code> for a custom editor</td></tr>
</table>

<h2 id="where">Where they come from</h2>
<p>Built-in cards ship with the application and are validated. Community cards come
from the <a class="link" href="/extensions/">marketplace</a>, reviewed before
publication but not run through the validation harness. Your own cards live in your
user directory and appear in the palette without a build step.</p>

<h2 id="reference">Every card, listed</h2>
<p>The <a class="link" href="/docs/card-reference/">card reference</a> is generated
from the manifests, so it cannot drift from the software. Each card has a page with
its ports, its parameters, its defaults and its validation figures.</p>""", "What a card is"),

        "card-anatomy": ("""<p class="doc-lede">What is inside a card, and how the manifest
becomes the thing you see on the canvas.</p>

<h2 id="folder">The folder</h2>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>my_card/</span></div></div>
<pre class="code-body" style="margin:0">card.json      who the card is, when it runs, its settings
run.py         what it does (Python)</pre></div>
<p>Your own cards live in <code>%APPDATA%\\Signal Studio\\cards\\user\\</code>, one folder per card.</p>

<h2 id="manifest">The manifest draws the card</h2>
<p>There is no separate interface to build. A setting declared with
<code>"widget": "float"</code> renders as a number field; <code>"enum"</code> renders as a
menu; <code>"bool"</code> as a switch. Declaring it is what makes it appear. Every field
is explained in <a class="link" href="/docs/create-card-json/">card.json, line by line</a>
and <a class="link" href="/docs/create-card-settings/">Settings</a>.</p>

<h2 id="run">The implementation</h2>
<p>A <code>main(ctx)</code> function. The context <code>ctx</code> gives the settings and
the signal, and takes the result back.</p>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>run.py</span></div></div>
<pre class="code-body" style="margin:0">from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    low = ctx.float_param("low_hz", 1.0)
    high = ctx.float_param("high_hz", 40.0)
    raw = ctx.load_raw()
    raw.filter(l_freq=low, h_freq=high, verbose=False)
    ctx.save_raw(raw)
    ctx.succeed(f"kept {low:g} to {high:g} Hz")


if __name__ == "__main__":
    CardContext.run_main(main)</pre></div>
<p>The whole toolbox is on <a class="link" href="/docs/create-card-python/">run.py: the toolbox</a>.</p>

<h2 id="gears">Why the gears view matters</h2>
<p>The card face shows what you set. The gears view shows what the software
resolved from it: the filter order, the number of taps, the actual transition
width. Those are the numbers you need when a reviewer asks what you did, and they
are usually the ones nobody can find.</p>

<h2 id="phases">Execution phases</h2>
<p>Each card declares a phase, which fixes when it runs. The engine runs the phases in a
fixed order (events, then the continuous signal, then epoching and what follows), so a
filter cannot accidentally run after epoching because of where it sits on screen. Cards
you write use one of two phases: <code>signal_pre_reject</code> (the continuous signal
in, the same shape out) or <code>ml_pipeline</code> (epochs in, a feature table out).</p>""",
                         "Anatomy of a card"),

        "card-authoring": ("""<p class="doc-lede">Writing your own card takes a manifest and a
Python file. There is no build step and no compiler. The full guide, with tested examples
to download, is the <a class="link" href="/docs/create/">Create your own</a> section;
this page is the short version.</p>

<h2 id="start">Start from the template</h2>
<p>In the Builder, click the <b>+</b> next to <b>Cards</b> (or <b>Builder &gt; New Card...</b>),
type a name and click <b>Create</b>. The app writes a working signal card and opens it in
the CODE tab. Step by step: <a class="link" href="/docs/create-first-card/">Your first card in 5 minutes</a>.</p>

<h2 id="manifest">Declare everything that matters</h2>
<p>The single rule: <b>anything that changes the result goes in
<code>params</code></b>. A threshold hard-coded in your Python is invisible to
whoever opens your pipeline in a year, including you.
See <a class="link" href="/docs/create-card-settings/">Settings</a>.</p>

<h2 id="errors">Fail usefully</h2>
<p>Raise a normal Python exception. The message reaches the Console with the line of
<code>run.py</code>, so write it for someone who can act on it: which setting, which
channel, what was expected. "Invalid input" helps nobody.
See <a class="link" href="/docs/create-card-test/">Test and fix a card</a>.</p>

<h2 id="validate">Check it against something</h2>
<p>Before publishing, compare your output against a reference computed another way
on a real recording. Not against an earlier version of your own card, which only
proves it has not changed. The <a class="link" href="/docs/validation/">validation
method</a> describes how the built-in cards are checked.</p>

<h2 id="publish">Publishing</h2>
<p>Right-click the card in User Cards, then <b>Export card...</b>, and submit the file on the
<a class="link" href="/publish/">publishing page</a>. Submissions are reviewed before
appearing publicly. See <a class="link" href="/docs/create-card-share/">Share and publish a card</a>.</p>""", "Authoring a card"),

        "card-skins": ("""<p class="doc-lede">A skin replaces the editor of an existing card
without touching what it computes.</p>

<h2 id="why">What a skin is for</h2>
<p>Some cards have parameters that are easier to set on a picture than in a list: a
montage, a frequency band, a time window. A skin gives that card a custom editor
while leaving the card, its validation and its output untouched.</p>
<div class="callout"><div>A skin cannot change what a card computes. It changes how
you set the parameters, nothing else. That separation is deliberate: a visual
faceplate should never silently alter a result.</div></div>

<h2 id="declare">Declaring one</h2>
<p>A skin is a card manifest with <code>role: "skin"</code>, a
<code>targets</code> list naming the cards it applies to, and a
<code>ui.richEditor</code> block pointing at its HTML.</p>

<h2 id="install">Installing</h2>
<p>Skins install like cards, into the same user directory, and are distributed
through the marketplace under the <b>skin</b> type.</p>""", "Skinning a card"),

        "workflows": ("""<p class="doc-lede">The canvas is where cards are wired into a
pipeline. The arrangement is the analysis.</p>

<h2 id="wiring">Wiring</h2>
<p>Drag a card from the palette, then drag from an output port to an input port.
Types are checked as you connect: an incompatible pair is refused immediately
rather than at run time.</p>

<h2 id="order">Order is by phase, not by position</h2>
<p>Cards run in phase order, then in dependency order. Moving a card on screen
never changes when it runs. This avoids the failure where a pipeline works because
of where things happen to sit.</p>

<h2 id="running">Running</h2>
<p><b>Ctrl/Cmd + R</b> runs everything; <b>Ctrl/Cmd + Shift + R</b> runs from the
selected card. Results are cached per card, so changing one parameter re-runs that
card and what depends on it, not the whole graph.</p>

<h2 id="inspect">Inspecting</h2>
<p>Click any output port to open the visualiser at that point. You can look at what
enters and leaves every card, which is the fastest way to find where a pipeline
went wrong.</p>

<h2 id="shortcuts">Keyboard</h2>
<p>The full list is in <a class="link" href="/docs/shortcuts/">keyboard
shortcuts</a>.</p>""", "The canvas"),

        "wf-pipeline": ("""<p class="doc-lede">What a pipeline file contains, and why that
matters more than it sounds.</p>

<h2 id="contents">What is in the file</h2>
<table class="spec">
  <tr><th>Cards</th><td>Which ones, at which versions</td></tr>
  <tr><th>Parameters</th><td>Every value, as set, not as resolved</td></tr>
  <tr><th>Connections</th><td>The graph</td></tr>
  <tr><th>Layout</th><td>Positions on the canvas, so it looks the same when reopened</td></tr>
</table>
<p>It does not contain your data, or any path to it. A pipeline is portable
because it describes the analysis and nothing about the machine it ran on.</p>

<h2 id="versions">Card versions are recorded</h2>
<p>Opening a pipeline that uses a card you do not have gives
<a class="link" href="/docs/errors/SS-E040/">SS-E040</a> naming the card, so you can
install it. Opening one saved with a newer version of a card you do have gives
<a class="link" href="/docs/errors/SS-E041/">SS-E041</a>.</p>

<h2 id="repro">Why archive it</h2>
<p>The pipeline file is what makes a published analysis checkable. Deposit it with
your data and a reviewer can run exactly what you ran. See
<a class="link" href="/cite/">how to cite</a>.</p>

<div class="callout"><div>During the beta the file format can still change between
versions. Record the version you ran, from <b>Help then About</b>, alongside the
file.</div></div>""", "Pipeline model"),

        "wf-exec": ("""<p class="doc-lede">How a graph becomes a run, and why the second run
is faster.</p>

<h2 id="order">Ordering</h2>
<p>The engine sorts by execution phase, then topologically within each phase. A
cycle is refused with <a class="link" href="/docs/errors/SS-E011/">SS-E011</a>
rather than hanging.</p>

<h2 id="cache">Caching</h2>
<p>Each card's output is cached against a key built from its inputs and its
resolved parameters. Change one parameter and only that card and its dependants
re-run. Change nothing and nothing runs.</p>
<p>This is why a long time-frequency step costs you once rather than on every
adjustment downstream of it.</p>

<h2 id="progress">Progress and cancelling</h2>
<p>Cards report progress while they run, and <b>Escape</b> stops the current run.
Partial results already cached are kept.</p>

<h2 id="memory">When it runs out of memory</h2>
<p>The usual culprit is time-frequency output, which is trials by channels by
frequencies by samples. <a class="link" href="/docs/errors/SS-E060/">SS-E060</a>
explains what to reduce first, and
<a class="link" href="/docs/recipe-tf/">the recipe</a> works through it.</p>""",
                    "Execution and caching"),

        "wf-share": ("""<p class="doc-lede">A pipeline is a file. Sharing one is sending
it.</p>

<h2 id="save">Saving</h2>
<p><b>Ctrl/Cmd + S</b>. The file carries the graph, the parameters and the card
versions.</p>

<h2 id="colleague">Sending it to someone</h2>
<p>They open it and get your analysis. If they lack a card it names, the message
says which one and they install it from the marketplace.</p>

<h2 id="publish">Publishing it</h2>
<p>Submit it on the <a class="link" href="/publish/">publishing page</a> with type
<b>workflow</b>. Declare the cards it depends on and their minimum versions: the
entry page then shows a reproducibility block listing exactly what to install.</p>

<h2 id="paper">With a paper</h2>
<p>Deposit the file as supplementary material and name the Signal Studio version in
your methods. That combination is what lets a reader reproduce rather than
approximate. See <a class="link" href="/cite/">how to cite</a>.</p>

<h2 id="careful">Before you publish one</h2>
<div class="callout"><div>Check it for identifiers. File paths and channel names in
a saved pipeline can carry a patient identifier without you noticing.</div></div>""",
                     "Saving and sharing"),

        "models": ("""<p class="doc-lede">Models are cards that carry trained weights instead
of a fixed calculation.</p>

<h2 id="same">They are cards</h2>
<p>A model has ports, parameters and a manifest like any other card. The difference
is that its behaviour comes from a file of weights, which is versioned and
distributed with it.</p>

<h2 id="why">Why they are separate in the marketplace</h2>
<p>Weights are large, they cannot be read the way a Python file can, and their
provenance matters more. Listing them as their own type makes that visible rather
than burying a 200 MB opaque file among the filters.</p>

<h2 id="care">What to check before using one</h2>
<ul>
  <li>What it was trained on, and whether that resembles your recordings.</li>
  <li>Whether the author published the training procedure.</li>
  <li>What it does when given something outside its training distribution. Most
    models answer confidently rather than refusing.</li>
</ul>
<div class="callout"><div>A model that has not been validated on data like yours is
a hypothesis, not a measurement. That is not a reason to avoid one; it is a reason
to say so in your methods.</div></div>""", "The model layer"),

        "model-catalog": ("""<p class="doc-lede">Models published to the marketplace, and what
their pages tell you.</p>

<h2 id="browse">Browsing</h2>
<p>Filter the <a class="link" href="/extensions/">marketplace</a> by
type <b>model</b>. Each entry carries its author, its version, its size and its
checksum.</p>

<h2 id="read">What to read first</h2>
<table class="spec">
  <tr><th>Description</th><td>What it predicts, and from what</td></tr>
  <tr><th>Training data</th><td>Which recordings, how many subjects, which montage</td></tr>
  <tr><th>Compatibility</th><td>Sampling rate and channel count it expects</td></tr>
  <tr><th>Dependencies</th><td>Cards that must run before it</td></tr>
</table>

<h2 id="none">If the catalogue is empty</h2>
<p>It may well be. The project is new, and a model nobody has published is better
than a model nobody validated. Publishing yours is welcome; the
<a class="link" href="/publish/">publishing page</a> asks for the training
description precisely so that it is not optional.</p>""", "Model catalogue"),

        "model-io": ("""<p class="doc-lede">What goes into a model card and what comes
out.</p>

<h2 id="inputs">Inputs</h2>
<p>Usually <code>Epochs</code>, sometimes <code>Raw</code> or a
<code>Table</code> of features. The manifest declares which, and the type check
refuses the wrong one before anything runs.</p>

<h2 id="shape">Shape matters</h2>
<p>A model trained on 64 channels at 256 Hz will accept 128 channels at 1024 Hz
without complaining and return nonsense. Model cards should declare their expected
sampling rate and channel count as parameters, and refuse when they do not
match.</p>
<div class="callout"><div>If a model card you install does not check this, that is
worth reporting to its author. Silent acceptance of the wrong shape is the most
common way a model produces a confident wrong answer.</div></div>

<h2 id="outputs">Outputs</h2>
<table class="spec">
  <tr><th><code>Table</code></th><td>One row per trial or per channel, with the prediction and usually a confidence</td></tr>
  <tr><th><code>Matrix</code></th><td>Channel by channel, for connectivity or similarity models</td></tr>
  <tr><th><code>Epochs</code></th><td>When the model transforms rather than classifies</td></tr>
</table>

<h2 id="confidence">On confidence values</h2>
<p>A confidence is a number the model produces, not a probability that it is right.
Treat it as a ranking, not as a calibrated measure, unless the author says
otherwise and shows the calibration.</p>""", "Inputs and outputs"),

        "model-train": ("""<p class="doc-lede">Using your own trained model inside a
pipeline.</p>

<h2 id="wrap">Wrap it in a card</h2>
<p>Signal Studio does not train models. It runs them. Put your weights file
alongside a card that loads it and exposes whatever you want adjustable as
parameters.</p>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>run.py</span></div></div>
<pre class="code-body" style="margin:0">import torch
from pathlib import Path

_model = None

def run(ctx):
    global _model
    if _model is None:
        # Loaded once: the execution cache calls run() again
        # on every upstream parameter change.
        _model = torch.load(Path(__file__).parent / "weights.pt")
        _model.eval()

    x = ctx.inputs["in"].get_data()
    with torch.no_grad():
        y = _model(torch.from_numpy(x).float()).numpy()
    return { "out": ctx.table(prediction=y) }</pre></div>

<h2 id="size">Weights are large</h2>
<p>The marketplace accepts files up to 200 MB. Above that, host the weights
elsewhere and have the card download them on first use, stating clearly in the
description that it will.</p>

<h2 id="declare">Declare what it expects</h2>
<p>Sampling rate, channel count, montage, preprocessing. Then check them in
<code>run()</code> and raise a clear error when they do not match. A model that
accepts anything is a model that will be misused.</p>""", "Bring your own"),

        "data-formats": ("""<p class="doc-lede">What Signal Studio opens, and what to do when
yours is not on the list.</p>

<h2 id="matrix">The full matrix</h2>
<p>Read and write support for each format, with its real limitations, is on the
<a class="link" href="/formats/">formats page</a>. It is generated from one file, so
it cannot drift from what the loaders actually do.</p>

<h2 id="common">In short</h2>
<table class="spec">
  <tr><th>Fully supported</th><td>BIDS, EDF and EDF+, BrainVision, FIF, EEGLAB</td></tr>
  <tr><th>Read only</th><td>Nihon Kohden, Blackrock, Persyst</td></tr>
  <tr><th>Partial</th><td>Natus, and CSV which cannot carry a sampling rate</td></tr>
  <tr><th>Planned</th><td>NWB, Micromed</td></tr>
</table>

<h2 id="bids">BIDS</h2>
<p>Sidecar JSON, <code>channels.tsv</code> and <code>events.tsv</code> are read, so
event labels and channel types arrive without you declaring them. This is the
format to use if you have the choice.</p>

<h2 id="missing">If yours is missing</h2>
<p>Convert with MNE-Python, which reads more formats than any single application
does, or write a loader card. A reader is one of the simplest cards to write, and
publishing it saves the next person with the same recorder.</p>

<h2 id="csv">A note on CSV</h2>
<p>CSV can be read, but nothing in the file carries the sampling rate or the
channel layout, so you must declare both on the loader card. If you have any other
option, take it.</p>""", "Data formats"),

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
    HAND_WRITTEN.update(docs_create.pages())
    HAND_WRITTEN.update(docs_about.pages())
    # The app-wide pages, written in plain words. They replace the older drafts above.
    HAND_WRITTEN.update({k: (body, title) for k, (title, body) in docs_app_pages.P.items()})
    HAND_WRITTEN.update({k: (body, title) for k, (title, body) in docs_app_ui.U.items()})


def build():
    cards = load("cards.json")
    errors = load("errors.json")
    glossary = load("glossary.json")
    load_hand_written()
    docs_create.build_downloads()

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
            if slug in HAND_WRITTEN and slug not in ("errors", "glossary"):
                content = HAND_WRITTEN[slug][0]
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

        # one page per card (the cards of the public edition of the app)
        for c in APP_CARDS:
            s_ = c["id"].split(".", 1)[1].replace("_", "-")
            out = ROOT / "docs" / pref.rstrip("/") / "card" / s_ / "index.html" if pref else                   ROOT / "docs" / "card" / s_ / "index.html"
            out.parent.mkdir(parents=True, exist_ok=True)
            body = mark_glossary(docs_app_pages2.card_page(c), glossary)
            fam = "cards-" + c["family"]
            out.write_text(page_html(fam, c["name"], "Cards", body, None, None, shell, lang, seq,
                                     crumb_extra=c["name"]), encoding="utf-8")
            written += 1
            index.append({"u": f"/docs/{pref}card/{s_}/", "t": c["name"], "g": "Cards", "l": lang,
                          "b": c["what"] + " " + text_of(body)[:900]})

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
    parts = re.split(r"(<svg.*?</svg>|<code>.*?</code>|<pre.*?</pre>|<h[1-6][^>]*>.*?</h[1-6]>|<kbd>.*?</kbd>|<[^>]+>)", content, flags=re.S)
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
  <article class="doc-main">
    <div class="doc-crumbs">{crumbs}</div>
    <h1>{html.escape(title)}</h1>
{content}
{chr(10).join(pager)}
    <div class="doc-foot">
      <a class="doc-tool" href="{edit}" rel="noopener">{t["edit"]}</a>
      <button class="doc-tool" onclick="window.print()">{t["print"]}</button>
    </div>
    <div data-thread="docs/{slug}"></div>
  </article>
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
    <h2>{icon(gid)}{html.escape(label)}</h2>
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
  <article class="doc-main">
    <div class="doc-crumbs">{t["docs"]}</div>
    <h1>Documentation</h1>
    <p class="doc-lede">{lede}</p>
    <div class="doc-hub">
{chr(10).join(cards_blocks)}
    </div>
  </article>
</div>'''
    return (shell.replace("{{TITLE}}", "Documentation - Signal Studio")
                 .replace("{{DESC}}", lede[:155])
                 .replace("{{CANON}}", f"https://eeg.studio/docs/{pref}")
                 .replace("{{BODY}}", body)
                 .replace('<html lang="en">', f'<html lang="{lang}">'))


if __name__ == "__main__":
    sys.exit(build())

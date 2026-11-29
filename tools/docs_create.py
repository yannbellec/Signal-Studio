"""The "Create your own" section of the documentation: cards, workflows, extensions.

Every code block on these pages is read from docs/_data/create/, and the same folders are
zipped into /assets/downloads/create/ at build time. Those folders are the exact cards that
were run with scripts/ss_card_test.py (the app's own test tool), so what a reader copies
is what was tested.
"""
from __future__ import annotations

import html
import json
import pathlib
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "docs" / "_data" / "create"
DL = ROOT / "assets" / "downloads" / "create"
DL_URL = "/assets/downloads/create"

# slug, title (the French tree reuses the English title: public text is English only)
PAGES = [
    ("create",                    "Start here"),
    ("create-first-card",         "Your first card in 5 minutes"),
    ("create-card-json",          "card.json, line by line"),
    ("create-card-settings",      "Settings: the knobs on your card"),
    ("create-card-python",        "run.py: the toolbox"),
    ("create-card-recipes",       "Card recipes to copy"),
    ("create-feature-card",       "A card for Machine Learning"),
    ("create-card-no-code",       "Cards without writing code"),
    ("create-card-test",          "Test and fix a card"),
    ("create-card-share",         "Share and publish a card"),
    ("create-workflow",           "Make and share a workflow"),
    ("create-first-extension",    "Your first extension"),
    ("create-extension-reference", "Extensions: everything they can do"),
]


# ----------------------------------------------------------------------------- helpers
def read(rel: str) -> str:
    return (SRC / rel).read_text(encoding="utf-8").replace("\r\n", "\n").rstrip("\n")


def code(name: str, text: str) -> str:
    return ('<div class="code-block"><div class="code-head"><div class="code-head-left">'
            f'<span>{html.escape(name)}</span></div></div>'
            f'<pre class="code-body" style="margin:0">{html.escape(text)}</pre></div>')


def file_block(rel: str) -> str:
    return code(rel.split("/", 1)[1] if "/" in rel else rel, read(rel))


def callout(inner: str) -> str:
    return f'<div class="callout"><div>{inner}</div></div>'


def dl(folder: str, label: str) -> str:
    return (f'<p><a class="link" href="{DL_URL}/{folder}.zip" download>Download {html.escape(label)} '
            f'({folder}.zip)</a></p>')


def card_settings_table(folder: str) -> str:
    doc = json.loads(read(f"{folder}/card.json"))
    rows = []
    for p in doc.get("params", []):
        extra = []
        if "options" in p:
            extra.append("options: " + ", ".join(map(str, p["options"])))
        for k in ("min", "max", "step"):
            if k in p:
                extra.append(f"{k} {p[k]}")
        rows.append(f"<tr><td><code>{html.escape(p['key'])}</code></td><td>{html.escape(str(p.get('label', '')))}</td>"
                    f"<td><code>{html.escape(p.get('widget', 'text'))}</code></td>"
                    f"<td><code>{html.escape(json.dumps(p.get('default')))}</code></td>"
                    f"<td>{html.escape('; '.join(extra))}</td></tr>")
    return ('<table class="spec"><tr><th>key</th><th>label</th><th>widget</th><th>default</th><th>limits</th></tr>'
            + "".join(rows) + "</table>")


def build_downloads() -> None:
    """Zip every example folder: <folder>/<files>, ready for File > Import."""
    DL.mkdir(parents=True, exist_ok=True)
    for folder in sorted(p for p in SRC.iterdir() if p.is_dir()):
        out = DL / f"{folder.name}.zip"
        with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
            for f in sorted(folder.rglob("*")):
                if f.is_file() and "__pycache__" not in f.parts:
                    info = zipfile.ZipInfo(f"{folder.name}/{f.relative_to(folder).as_posix()}", (2026, 11, 29, 0, 0, 0))
                    info.compress_type = zipfile.ZIP_DEFLATED
                    z.writestr(info, f.read_bytes())


RECIPES = [
    ("clip_spikes", "Clip spikes",
     "Cuts every value above +Limit or below -Limit. The simplest card that really changes the signal: "
     "<code>np.clip</code> does all the work."),
    ("smooth", "Smooth",
     "A moving average. It shows how to turn milliseconds into samples with <code>ctx.sfreq</code> "
     "(the sampling rate), and how to work channel by channel."),
    ("mute_channel", "Mute one channel",
     "A text setting holds a channel name. <code>ctx.channel_names</code> gives the names in the same "
     "order as the rows of the signal. A wrong name stops the card with a clear message."),
    ("rectify", "Rectify",
     "A menu (<code>enum</code>) and a switch (<code>bool</code>) on the same card."),
    ("notch_scipy", "Notch with SciPy",
     "Any Python library that ships with the app works. Here SciPy designs a notch filter, and "
     "<code>filtfilt</code> runs it forward and backward so nothing is shifted in time."),
    ("spectrum_figure", "Spectrum figure",
     "A card can also <b>draw</b>. <code>ctx.write_fiche(...)</code> hands a table (here: power per channel and "
     "frequency) to the plot cards: connect a plot card after this card and press Run. The signal itself goes on "
     "unchanged, because the card never calls <code>save_signal</code>."),
    ("band_pass_mne", "Band pass with MNE",
     "<code>ctx.load_raw()</code> gives an MNE <code>Raw</code>, so every MNE method is one line away. "
     "<code>ctx.save_raw(raw)</code> hands it back."),
]


# ----------------------------------------------------------------------------- pages
def pages() -> dict[str, tuple[str, str]]:
    titles = dict(PAGES)
    P: dict[str, tuple[str, str]] = {}

    P["create"] = ("""<p class="doc-lede">You can add your own pieces to Signal Studio: new
<b>cards</b>, saved <b>workflows</b> and <b>extensions</b>. No compiler, no build, no
reading of the app's source code. This section shows how, one small step at a time,
with every file written out in full.</p>

<h2 id="three">Three things you can make</h2>
<table class="spec">
  <tr><th>You want to...</th><th>Make a...</th><th>It is...</th></tr>
  <tr><td>change the signal, or compute something new from it</td><td><b>card</b></td>
      <td>a folder with 2 files: <code>card.json</code> (its label) and <code>run.py</code> (what it does)</td></tr>
  <tr><td>save a chain of cards and give it to someone</td><td><b>workflow</b></td>
      <td>one <code>.sbuilder</code> file, made with File &gt; Save Graph</td></tr>
  <tr><td>add a whole new panel next to the canvas</td><td><b>extension</b></td>
      <td>a folder with <code>extension.json</code>, a web page and, if you like, Python scripts</td></tr>
</table>

<h2 id="picture">The picture to keep in mind</h2>
<p>Think of the canvas as a conveyor belt. The EEG recording goes in on the left. Each
card is a little machine on the belt: the signal goes in, the machine does one job, the
signal comes out and goes to the next machine.</p>
<p>A card you make is one more machine. You tell it two things:</p>
<ul>
  <li><b>who it is</b> and which knobs it has, in <code>card.json</code>;</li>
  <li><b>what it does</b> to the signal, in <code>run.py</code>, a short Python file.</li>
</ul>
<p>The app does everything else: it draws the card and its knobs, feeds it the signal
when you press Run, and passes what comes out to the next card.</p>

<h2 id="path">The path we suggest</h2>
<ol>
  <li><a class="link" href="/docs/create-first-card/">Your first card in 5 minutes</a>: the app writes it for you; you change one line.</li>
  <li><a class="link" href="/docs/create-card-recipes/">Card recipes</a>: six small cards that work, to copy and change.</li>
  <li><a class="link" href="/docs/create-card-json/">card.json</a>, <a class="link" href="/docs/create-card-settings/">settings</a> and
      <a class="link" href="/docs/create-card-python/">run.py</a> when you want to understand every line.</li>
  <li><a class="link" href="/docs/create-card-share/">Share it</a>, then
      <a class="link" href="/docs/create-workflow/">save a workflow</a> that uses it.</li>
  <li><a class="link" href="/docs/create-first-extension/">Your first extension</a> when a card is not enough.</li>
</ol>

<h2 id="downloads">Everything on these pages, ready to import</h2>
<p>Each example is a zip. Drag it onto the Signal Studio window (or use
<b>File &gt; Import...</b>) and it is installed.</p>
<ul>
  <li><a class="link" href="/assets/downloads/create/my_card.zip" download>my_card.zip</a>: the starter card</li>
  <li><a class="link" href="/assets/downloads/create/clip_spikes.zip" download>clip_spikes.zip</a>,
      <a class="link" href="/assets/downloads/create/smooth.zip" download>smooth.zip</a>,
      <a class="link" href="/assets/downloads/create/mute_channel.zip" download>mute_channel.zip</a>,
      <a class="link" href="/assets/downloads/create/rectify.zip" download>rectify.zip</a>,
      <a class="link" href="/assets/downloads/create/notch_scipy.zip" download>notch_scipy.zip</a>,
      <a class="link" href="/assets/downloads/create/band_pass_mne.zip" download>band_pass_mne.zip</a>,
      <a class="link" href="/assets/downloads/create/spectrum_figure.zip" download>spectrum_figure.zip</a>: the recipes</li>
  <li><a class="link" href="/assets/downloads/create/channel_variance.zip" download>channel_variance.zip</a>: a card for Machine Learning</li>
  <li><a class="link" href="/assets/downloads/create/hello_world.zip" download>hello_world.zip</a>: the starter extension</li>
</ul>
""" + callout("<b>What you need:</b> Signal Studio, and a text editor if you prefer one to the "
              "app's own CODE tab. You do not need to install Python: the app ships with its own, "
              "with NumPy, SciPy and MNE already inside."), titles["create"])

    P["create-first-card"] = ("""<p class="doc-lede">In five minutes you will have a card of your
own on the canvas, changing a real recording. The app writes the first version for you.
Each step is checked off as you go.</p>

<div data-tutorial="create-first-card">
  <div class="tut-step" data-step="1">
    <h3>Open the Cards panel</h3>
    <p>In the <b>BUILDER</b> tab, click the cards icon in the left rail. You see the list
      of cards, with a folder called <b>User Cards</b> at the top: that is where yours will go.</p>
  </div>
  <div class="tut-step" data-step="2">
    <h3>Ask for a new card</h3>
    <p>Click the <b>+</b> next to the word <b>Cards</b> (its tooltip says
      "New card (template)"). You can also use the menu <b>Builder &gt; New Card...</b>, or
      right-click an empty spot of the card list.</p>
  </div>
  <div class="tut-step" data-step="3">
    <h3>Give it a name</h3>
    <p>Type a name, for example <code>My Gain</code>, and click <b>Create</b>.</p>
    <p>The app writes a folder for it and opens its code in the <b>CODE</b> tab. At the top
      you see two file tabs: <code>card.json</code> and <code>run.py</code>. The card is
      already in <b>User Cards</b>.</p>
  </div>
  <div class="tut-step" data-step="4">
    <h3>Put it on the signal line</h3>
    <p>Go back to <b>BUILDER</b>. Load a recording if the canvas is empty (drag an EDF file
      onto the window, or File &gt; Import...). Drag <b>My Gain</b> from User Cards onto the
      canvas and wire it: <b>EEG card &rarr; My Gain</b>. Add any card after it if you like,
      for example a PSD.</p>
  </div>
  <div class="tut-step" data-step="5">
    <h3>Press Run</h3>
    <p>Click <b>Run</b> (top right). Your card receives the whole signal, removes the offset
      of each channel and multiplies it by the gain (1.0 at first, so the size does not change).
      Set <b>Gain</b> to 2 on the card and run again: the signal is twice as big.</p>
  </div>
  <div class="tut-step" data-step="6">
    <h3>Change what it does</h3>
    <p>Open the <b>CODE</b> tab, file <code>run.py</code>. Find step 3 and replace
      <code>data = data * gain</code> with <code>data = -data * gain</code>. The file is saved
      as you type. Press <b>Run</b> again: the signal is now upside down. You just
      programmed a card.</p>
    <p>Faster: click <b>Test</b> at the right of the CODE toolbar. The card runs once on
      the first 60 seconds of the selected recording, and one line tells you what happened.</p>
  </div>
</div>

<h2 id="file">The file the app wrote for you</h2>
<p>Here is <code>run.py</code> as the app creates it. Read the four numbered comments: that
is the whole recipe of every signal card.</p>
""" + file_block("my_card/run.py") + """
<p>What each part means, in plain words:</p>
<table class="spec">
  <tr><th>Line</th><th>Meaning</th></tr>
  <tr><td><code>import numpy as np</code></td><td>Bring in NumPy, the calculator for big tables of numbers.</td></tr>
  <tr><td><code>from signalstudio_sdk import CardContext</code></td><td>Bring in the "context": the object that talks to the app for you.</td></tr>
  <tr><td><code>def main(ctx):</code></td><td>The app calls this function when Run reaches your card. <code>ctx</code> is the context.</td></tr>
  <tr><td><code>ctx.float_param("gain", 1.0)</code></td><td>Read the knob called <code>gain</code>. If it is missing, use 1.0.</td></tr>
  <tr><td><code>ctx.load_signal()</code></td><td>Get the signal: a table with one row per channel and one column per sample, in microvolts.</td></tr>
  <tr><td><code>data.mean(axis=1, keepdims=True)</code></td><td>The average of each row (each channel). Subtracting it removes the offset.</td></tr>
  <tr><td><code>ctx.save_signal(data)</code></td><td>Give the changed signal back. It must have the same number of rows and columns.</td></tr>
  <tr><td><code>ctx.succeed("...")</code></td><td>Say "done", with a short sentence for the log.</td></tr>
  <tr><td><code>CardContext.run_main(main)</code></td><td>The last two lines start everything. Never remove them.</td></tr>
</table>
""" + dl("my_card", "this card") + callout(
        "<b>Good to know.</b> Your card runs when you press <b>Run</b>, not in the small live "
        "previews. A change to <code>run.py</code> is used at the next Run. A change to "
        "<code>card.json</code> made in the CODE tab shows on the card a second after you stop typing.") + """
<h2 id="next">Next</h2>
<p>Copy a <a class="link" href="/docs/create-card-recipes/">recipe</a>, or learn what each
line of <a class="link" href="/docs/create-card-json/">card.json</a> does.</p>
""", titles["create-first-card"])

    P["create-card-json"] = ("""<p class="doc-lede"><code>card.json</code> is the card's label.
It says what the card is called, which program to run, when to run it, and which knobs to
draw. Here is the one the app writes for you, then every line explained.</p>
""" + file_block("my_card/card.json") + """
<h2 id="lines">Line by line</h2>
<table class="spec">
  <tr><th>Field</th><th>What it means</th><th>Change it?</th></tr>
  <tr><td><code>schema_version</code></td><td>The version of this file format. Always <code>1</code>.</td><td>No</td></tr>
  <tr><td><code>id</code></td><td>The card's unique name for the computer. Starts with <code>user.</code>, then letters, digits and <code>_</code> (no spaces, no dots). Two cards cannot share an id.</td><td>Yes, once, at the start</td></tr>
  <tr><td><code>display_name</code></td><td>The name people see on the card.</td><td>Yes</td></tr>
  <tr><td><code>version</code></td><td>Three numbers, like <code>1.0.0</code>. Raise it each time you share a new version.</td><td>Yes</td></tr>
  <tr><td><code>category</code></td><td>A label used to sort cards.</td><td>Yes</td></tr>
  <tr><td><code>description</code></td><td>One or two sentences shown when someone installs the card.</td><td>Yes</td></tr>
  <tr><td><code>min_app</code> (optional)</td><td>The oldest Signal Studio version your card works with, like <code>"0.9.0"</code>. Older apps warn before installing.</td><td>If you use something new</td></tr>
  <tr><td><code>execution.kind</code></td><td>Always <code>"python"</code> for your cards.</td><td>No</td></tr>
  <tr><td><code>execution.entry</code></td><td>The Python file to run, next to <code>card.json</code>.</td><td>Rarely</td></tr>
  <tr><td><code>execution.timeout_sec</code></td><td>After this many seconds the app stops the card. 600 = 10 minutes.</td><td>If your card is slow</td></tr>
  <tr><td><code>run.phase</code></td><td><b>When</b> the card runs. See below.</td><td>Only to make another kind of card</td></tr>
  <tr><td><code>ports</code></td><td>Which plugs the card has. A signal card has a signal input and a signal output.</td><td>No</td></tr>
  <tr><td><code>params</code></td><td>The knobs. See <a class="link" href="/docs/create-card-settings/">Settings</a>.</td><td>Yes, often</td></tr>
  <tr><td><code>ui</code>, <code>license</code>, <code>author</code>, <code>marketplace</code></td><td>Reserved blocks. Fill <code>author.name</code> before you share. Leave the rest.</td><td><code>author</code> only</td></tr>
</table>

<h2 id="phase">The two kinds of card (<code>run.phase</code>)</h2>
<table class="spec">
  <tr><th><code>run.phase</code></th><th>The card gets</th><th>The card gives back</th><th>Use it for</th></tr>
  <tr><td><code>"signal_pre_reject"</code></td><td>the whole continuous signal, all channels</td><td>the same signal, changed, same size</td><td>filters, cleaning, any change of the signal</td></tr>
  <tr><td><code>"ml_pipeline"</code></td><td>the epochs made by an Epoching card</td><td>a table of numbers (features)</td><td>inputs for the Machine Learning cards. See <a class="link" href="/docs/create-feature-card/">this page</a>.</td></tr>
</table>
""" + callout("<b>Any other value means the card is placed but never runs.</b> Since version 0.9, "
              "the install window lists this kind of mistake in plain words before you click Install.") + """
<h2 id="json">JSON in 30 seconds</h2>
<ul>
  <li>Text goes between double quotes: <code>"My Card"</code>. Numbers and <code>true</code> / <code>false</code> do not.</li>
  <li>Items are separated by commas, but there is <b>no comma after the last one</b>.</li>
  <li><code>{ }</code> holds named fields, <code>[ ]</code> holds a list.</li>
</ul>
<p>If you forget a comma, the app tells you the line and column, for example
<i>card.json is not valid JSON, at line:column 12:5</i>.</p>
""", titles["create-card-json"])

    P["create-card-settings"] = ("""<p class="doc-lede">Settings are the knobs drawn on your card.
You never draw them yourself: you list them in <code>card.json</code>, and the app draws
the right control for each one.</p>

<h2 id="one">One setting</h2>
""" + code("card.json (inside \"params\": [ ... ])", json.dumps(
        {"key": "gain", "label": "Gain (x)", "widget": "float", "default": 1.0, "min": 0.0, "max": 100.0, "step": 0.1},
        indent=2)) + """
<table class="spec">
  <tr><th>Field</th><th>Meaning</th></tr>
  <tr><td><code>key</code></td><td>The name your <code>run.py</code> uses to read it. Short, no spaces.</td></tr>
  <tr><td><code>label</code></td><td>The text shown on the card. Put the unit in it: "Window (ms)".</td></tr>
  <tr><td><code>widget</code></td><td>Which control to draw (table below).</td></tr>
  <tr><td><code>default</code></td><td>The value of a brand new card.</td></tr>
  <tr><td><code>min</code>, <code>max</code>, <code>step</code></td><td>For numbers: the limits, and how much one click on the arrows adds.</td></tr>
  <tr><td><code>options</code></td><td>For a menu: the list of choices.</td></tr>
  <tr><td><code>description</code></td><td>Optional: one sentence that explains the setting. It appears when the mouse rests on the setting's name.</td></tr>
</table>

<h2 id="widgets">The controls you can ask for</h2>
<table class="spec">
  <tr><th><code>widget</code></th><th>Drawn as</th><th>Read it in run.py with</th></tr>
  <tr><td><code>float</code></td><td>a number with arrows</td><td><code>ctx.float_param("key", 1.0)</code></td></tr>
  <tr><td><code>int</code></td><td>a whole number</td><td><code>ctx.int_param("key", 3)</code></td></tr>
  <tr><td><code>bool</code></td><td>an on / off switch</td><td><code>ctx.bool_param("key", True)</code></td></tr>
  <tr><td><code>enum</code></td><td>a menu (needs <code>options</code>)</td><td><code>ctx.text_param("key", "first option")</code></td></tr>
  <tr><td><code>text</code></td><td>a text field</td><td><code>ctx.text_param("key", "")</code></td></tr>
  <tr><td><code>text_list</code></td><td>a list of words</td><td><code>ctx.param("key", [])</code></td></tr>
  <tr><td><code>browse</code></td><td>a file picker</td><td><code>ctx.text_param("key", "")</code> (a path)</td></tr>
</table>
""" + callout("<b>Why the <code>..._param</code> helpers?</b> What the user typed can arrive as "
              "<code>2</code>, <code>2.0</code> or <code>\"2\"</code>. <code>ctx.float_param</code> always "
              "gives you a real number, and stops the card with a clear sentence if someone typed letters.") + """
<h2 id="example">A card with three kinds of knobs</h2>
<p>The <b>Rectify</b> recipe has a menu and a switch:</p>
""" + card_settings_table("rectify") + file_block("rectify/card.json") + """
<h2 id="rules">The rules the install window checks</h2>
<ul>
  <li>every setting has a <code>key</code>, and no two settings share one;</li>
  <li>the <code>widget</code> is one of the names above;</li>
  <li>a menu has <code>options</code>, and its <code>default</code> is one of them;</li>
  <li>a number's <code>default</code> is a number, between <code>min</code> and <code>max</code>;</li>
  <li>a switch's <code>default</code> is <code>true</code> or <code>false</code>.</li>
</ul>
<h2 id="rule">One rule worth keeping</h2>
<p>If a value changes the result, make it a setting. A number hidden inside
<code>run.py</code> is invisible to whoever opens your pipeline next year, including you.</p>
""", titles["create-card-settings"])

    P["create-card-python"] = ("""<p class="doc-lede">Everything your <code>run.py</code> can ask the
app for goes through one object, <code>ctx</code> (the context). This page lists all of it.</p>

<h2 id="shape">The shape of every run.py</h2>
""" + code("run.py", '''from signalstudio_sdk import CardContext


def main(ctx: CardContext) -> None:
    # read settings, read the signal, change it, give it back
    ...
    ctx.succeed("one short sentence")


if __name__ == "__main__":
    CardContext.run_main(main)''') + """
<h2 id="settings">Settings</h2>
<table class="spec">
  <tr><th>Call</th><th>Gives</th></tr>
  <tr><td><code>ctx.float_param(key, default)</code></td><td>a decimal number</td></tr>
  <tr><td><code>ctx.int_param(key, default)</code></td><td>a whole number</td></tr>
  <tr><td><code>ctx.bool_param(key, default)</code></td><td><code>True</code> or <code>False</code></td></tr>
  <tr><td><code>ctx.text_param(key, default)</code></td><td>text (also the choice of a menu)</td></tr>
  <tr><td><code>ctx.param(key, default)</code></td><td>the raw value, as stored</td></tr>
  <tr><td><code>ctx.params</code></td><td>all settings, as a Python dictionary</td></tr>
</table>

<h2 id="signal">The signal (signal cards)</h2>
<table class="spec">
  <tr><th>Call</th><th>Gives / does</th></tr>
  <tr><td><code>data, meta = ctx.load_signal()</code></td><td>a NumPy table, <b>channels &times; samples</b>, in <b>microvolts</b>; <code>meta</code> has <code>sfreq</code>, <code>channel_names</code>, <code>n_channels</code>, <code>n_samples</code></td></tr>
  <tr><td><code>ctx.save_signal(data)</code></td><td>gives the table back (same shape)</td></tr>
  <tr><td><code>raw = ctx.load_raw()</code></td><td>the same signal as an MNE <code>Raw</code> (in <b>volts</b>, as MNE likes); the events become annotations</td></tr>
  <tr><td><code>ctx.save_raw(raw)</code></td><td>gives the MNE <code>Raw</code> back (same channels, same length)</td></tr>
  <tr><td><code>ctx.sfreq</code></td><td>the sampling rate in Hz</td></tr>
  <tr><td><code>ctx.channel_names</code></td><td>the channel names, in the order of the rows</td></tr>
</table>
""" + callout("<b>Same shape in, same shape out.</b> A signal card cannot remove channels, cut "
              "the recording or change the sampling rate: the next cards expect the same table. "
              "Not saving at all is allowed: the signal then passes through unchanged.") + """
<h2 id="epochs">Epochs (feature cards)</h2>
<table class="spec">
  <tr><th>Call</th><th>Gives / does</th></tr>
  <tr><td><code>epochs = ctx.load_epochs()</code></td><td>the MNE <code>Epochs</code> of the Epoching card before yours</td></tr>
  <tr><td><code>ctx.write_artifact_manifest({...})</code></td><td>tells the app where your feature table is. See <a class="link" href="/docs/create-feature-card/">A card for Machine Learning</a>.</td></tr>
  <tr><td><code>ctx.work_dir</code></td><td>a private folder for this run, to write your files in</td></tr>
</table>

<h2 id="figure">Draw a figure</h2>
<table class="spec">
  <tr><th>Call</th><th>Does</th></tr>
  <tr><td><code>ctx.write_fiche(data, dims, measure)</code></td><td>gives a table of numbers to the plot cards connected after this card. <code>dims</code> names each axis (<code>channel</code>, <code>time</code>, <code>frequency</code>, <code>epoch</code>...), with <code>labels</code> (names) or <code>values</code> (numbers); <code>measure</code> says what the numbers are, with their unit. Example: the <a class="link" href="/docs/create-card-recipes/#spectrum_figure">Spectrum figure</a> recipe.</td></tr>
</table>

<h2 id="end">Ending well</h2>
<table class="spec">
  <tr><th>Call</th><th>Meaning</th></tr>
  <tr><td><code>ctx.succeed("text")</code></td><td>all good; the text goes to the log</td></tr>
  <tr><td><code>raise ValueError("text")</code></td><td>stop with a message. The app shows it in the Console with the line of <code>run.py</code>, and the signal is left unchanged.</td></tr>
  <tr><td><code>ctx.log("text")</code></td><td>one line in the log, shown with the error if the card fails</td></tr>
</table>

<h2 id="libs">Libraries you can use</h2>
<p>The Python inside Signal Studio already has NumPy, SciPy, MNE, scikit-learn and the
standard library. Write <code>import scipy.signal</code> and it works: nothing to install.</p>
<p>Please do not use the network, start other programs or write outside
<code>ctx.work_dir</code>. A card should do one job on the data it is given.</p>
""", titles["create-card-python"])

    recipe_html = ["""<p class="doc-lede">Seven small signal cards that work. Each one was run with the
same test the app uses. Download the zip, drag it onto the Signal Studio window, and it
is in <b>User Cards</b>. Then open it in the CODE tab and make it yours.</p>
""" + callout("To open a card's code: right-click it in <b>User Cards</b>, then <b>Edit in CODE...</b>")]
    for folder, name, why in RECIPES:
        recipe_html.append(f'<h2 id="{folder}">{html.escape(name)}</h2><p>{why}</p>')
        recipe_html.append(card_settings_table(folder))
        recipe_html.append(file_block(f"{folder}/run.py"))
        recipe_html.append(dl(folder, name))
    recipe_html.append("""<h2 id="card-json">Their card.json</h2>
<p>The seven <code>card.json</code> files are the starter one with another <code>id</code>,
<code>display_name</code>, <code>description</code> and <code>params</code>. The
settings tables above show their <code>params</code>; the zips hold the complete files.</p>""")
    P["create-card-recipes"] = ("\n".join(recipe_html), titles["create-card-recipes"])

    P["create-feature-card"] = ("""<p class="doc-lede">A feature card turns epochs into a table of
numbers, one row per epoch, that the Machine Learning cards can learn from.</p>

<h2 id="where">Where it goes</h2>
<p>Put it after an <b>Epoching</b> card. Its <b>DATA</b> output goes to the data input of
a Machine Learning card (for example the classifier of a model), with the labels coming
from a <b>Label Extractor</b>.</p>
<p><b>EEG &rarr; filters &rarr; Epoching &rarr; Channel Variance &rarr; (DATA) &rarr; classifier</b></p>

<h2 id="make">Let the app write it</h2>
<p>Right-click an empty spot of the card list (or the <b>User Cards</b> folder), then
<b>New feature card (Machine Learning)...</b>. Give it a name: the app writes the two files
below, with your name in them, and lists the card in User Cards.</p>

<h2 id="files">The two files</h2>
""" + file_block("channel_variance/card.json") + """
<p>Compared with a signal card, three things change in <code>card.json</code>:</p>
<ul>
  <li><code>"phase": "ml_pipeline"</code> and <code>"requires_epochs_bundle": true</code>: the card runs after Epoching, on epochs;</li>
  <li><code>ports</code> has a <code>data_out</code> output called DATA;</li>
  <li><code>artifacts.emits</code> says that this output is a <code>data_matrix</code> (a table of numbers).</li>
</ul>
""" + file_block("channel_variance/run.py") + """
<p>Step by step: get the epochs, compute one number per channel and per epoch, save the
table as <code>X.npy</code> in the card's folder, then tell the app where it is with
<code>write_artifact_manifest</code>. The table must have one row per epoch, in the same
order as the epochs.</p>
""" + dl("channel_variance", "Channel Variance") + """
<h2 id="tip">Tip</h2>
<p>Start from the built-in <b>Feature Extractor</b> card if what you need is already
there (band power, Hjorth, statistics). Write your own when it is not.</p>
""", titles["create-feature-card"])

    P["create-card-no-code"] = ("""<p class="doc-lede">Two ways to get a working card without writing
Python yourself. Both write the same <code>card.json</code> and <code>run.py</code> you have
seen in this section, so you can open and change the result.</p>

<h2 id="mne">From an MNE function</h2>
<p>MNE is the EEG library inside Signal Studio. Many of its functions change a recording
without changing its shape: notch filter, filter, Hilbert envelope, and more.</p>
<ol>
  <li>Right-click an empty spot of the card list, then <b>New card from MNE function...</b></li>
  <li>Type the function, for example <code>mne.io.BaseRaw.notch_filter</code>, and click <b>Create</b>.</li>
  <li>A few seconds later the card is in <b>User Cards</b>. Its knobs are the real arguments
    of the function, with MNE's own defaults.</li>
</ol>
<p>Arguments that a knob cannot hold (arrays, objects) keep MNE's default. Functions that
change the number of channels or samples (crop, resample, drop channels) are refused,
because a signal card must keep the shape.</p>

<h2 id="ai">With AI</h2>
<ol>
  <li>Right-click an empty spot of the card list, then <b>Generate card with AI...</b></li>
  <li>The first time, the app asks for your Anthropic API key (it stays on your computer).</li>
  <li>Describe the card in one or two sentences, for example:
    <i>"A signal card that removes the median of each channel and clips at 200 microvolts, with the clip level as a setting."</i></li>
  <li>The draft is checked with the same rules as the install window before it is saved.
    Then open it with <b>Edit in CODE...</b> and test it.</li>
</ol>
""" + callout("<b>Check what a generator wrote</b> before you trust a result with it: run it on a "
              "recording you know, and compare with what you expect. That rule is the same for a "
              "card you wrote yourself.") + """
<p>To change an existing card with AI: right-click it in User Cards, then <b>Edit with AI...</b></p>
""", titles["create-card-no-code"])

    P["create-card-test"] = ("""<p class="doc-lede">Something does not work? This page lists what
you may see, what it means, and what to do.</p>

<h2 id="test-button">The Test button</h2>
<p>Open your card in the <b>CODE</b> tab (right-click it in User Cards, then <b>Edit in CODE...</b>)
and click <b>Test</b>, at the right of the toolbar. The card runs once, exactly as during Run,
on the first 60 seconds of the recording selected in the Builder (or on a small test signal if
none is loaded), with the settings it has on the canvas. One line comes back, for example:</p>
""" + code("CODE tab", "Test: OK on S001R03.edf, first 60 s in 0.46 s: gain x2 on 64 channels. Largest change: 680 µV.") + """
<p>On success, the line offers <b>Place on canvas</b>. A feature card is tested on the recording
cut into 1 s epochs.</p>

<h2 id="where">Where messages appear</h2>
<ul>
  <li><b>When you install</b> a card (File &gt; Import, or drag and drop): the window lists the
    problems found in <code>card.json</code>, under <i>"To fix in card.json before it can run"</i>.</li>
  <li><b>When you press Run</b>: open the <b>Console</b> (the <code>&gt;_</code> icon at the bottom
    of the left rail). A card that fails writes one line that starts with
    <code>[python card] FAILED</code>, with the error and the line of <code>run.py</code>.
    The signal then goes to the next card unchanged.</li>
</ul>

<h2 id="table">Common messages</h2>
<table class="spec">
  <tr><th>You see</th><th>It means</th><th>Do this</th></tr>
  <tr><td><i>card.json is not valid JSON, at line:column 12:5</i></td><td>A comma or a quote is missing or extra near that place.</td><td>Look at line 12. Often: a comma after the last item of a list.</td></tr>
  <tr><td><i>run.phase is "...": the card would be placed but never run</i></td><td>The phase is not one the app runs for your cards.</td><td>Use <code>"signal_pre_reject"</code> or <code>"ml_pipeline"</code>.</td></tr>
  <tr><td><i>execution.entry is run.py but there is no such file</i></td><td>The zip lacks <code>run.py</code>, or it has another name.</td><td>Put <code>run.py</code> next to <code>card.json</code>.</td></tr>
  <tr><td><i>setting "mode": default "c" is not one of the options</i></td><td>A menu's default is not in its list.</td><td>Make <code>default</code> one of the <code>options</code>.</td></tr>
  <tr><td><i>KeyError: 'gian' (run.py, line 25)</i></td><td>The code reads a setting that does not exist (here, a typo).</td><td>Use the exact <code>key</code> of <code>card.json</code>, through <code>ctx.float_param</code> and friends.</td></tr>
  <tr><td><i>signal shape (8, 1250) != input (8, 2500)</i></td><td>The card gave back a signal of another size.</td><td>Keep all channels and all samples.</td></tr>
  <tr><td><i>Setting 'gain' must be a number (got 'abc')</i></td><td>Someone typed letters in a number setting.</td><td>Type a number on the card.</td></tr>
  <tr><td><i>Python timeout</i></td><td>The card ran longer than <code>execution.timeout_sec</code>.</td><td>Raise the timeout, or make the code faster (NumPy on whole tables, not Python loops on samples).</td></tr>
  <tr><td>The card is not in User Cards after you copied its folder by hand</td><td>The app looks for new card folders when the Cards panel opens.</td><td>Close and open the Cards panel (click another icon of the left rail, then the cards icon), or import a zip instead.</td></tr>
  <tr><td><i>This card needs the Python package 'xyz', which is not in Signal Studio's Python</i></td><td>The code imports a library the app does not ship.</td><td>Use NumPy, SciPy, MNE or scikit-learn instead, or copy the few functions you need into your card's folder.</td></tr>
  <tr><td><i>this card needs Signal Studio 1.2.0 or newer</i></td><td>The card's <code>min_app</code> is newer than your app.</td><td>Update Signal Studio.</td></tr>
  <tr><td>The card runs but nothing seems to change</td><td>It is not on the signal line, or <code>save_signal</code> is never called.</td><td>Wire <b>EEG &rarr; your card &rarr; next card</b>, and check that the code reaches <code>ctx.save_signal</code>.</td></tr>
</table>

<h2 id="tool">Test a card outside the app (optional)</h2>
<p>For people who like a terminal: Signal Studio ships the tool it uses in its own tests.
It checks <code>card.json</code>, then runs the card exactly as Run does, on a small test
signal or on your recording, and tells you how much the signal changed.</p>
""" + code("Windows terminal, in the Signal Studio install folder",
           r'Resources\signalstudio_python\python.exe Resources\scripts\ss_card_test.py "%APPDATA%\Signal Studio\cards\user\my_card"'
           "\n"
           r'Resources\signalstudio_python\python.exe Resources\scripts\ss_card_test.py "%APPDATA%\Signal Studio\cards\user\my_card" --edf C:\data\rec.edf --set gain=2') + """
<p>Paths can differ with your installation; the script is <code>ss_card_test.py</code>
inside the app's <code>scripts</code> folder. You never need it to make a card: it is a
convenience.</p>
""", titles["create-card-test"])

    P["create-card-share"] = ("""<p class="doc-lede">A card is a folder, so sharing it is sending a
zip. Here is how to make the zip, how someone installs it, and how to publish it for
everyone.</p>

<h2 id="export">Export</h2>
<ol>
  <li>In <b>User Cards</b>, right-click your card, then <b>Export card...</b></li>
  <li>Choose where to save. You get <code>&lt;name&gt;-&lt;version&gt;.sscard</code> (a zip).
    If an instrument or a skin is attached to the card, you get a <code>.sspack</code> with all of them.</li>
</ol>
<p>A zip you make yourself works too: the folder with <code>card.json</code> and
<code>run.py</code> inside, zipped.</p>

<h2 id="import">Import</h2>
<p>Three ways, all the same:</p>
<ul>
  <li>drag the file onto the Signal Studio window;</li>
  <li><b>File &gt; Import...</b>;</li>
  <li><b>Preferences &gt; Content &gt; Import package...</b></li>
</ul>
<p>The window shows the card's name, version, author and description, and the problems
found in <code>card.json</code> if there are any. Click <b>Install</b>. The card appears
in <b>User Cards</b> right away. A card with the same <code>id</code> is replaced (the
window says so first).</p>

<h2 id="before">Before you share</h2>
<ul>
  <li>Fill <code>author.name</code> and a clear <code>description</code> in <code>card.json</code>.</li>
  <li>Raise <code>version</code> each time you send a new one.</li>
  <li>Run it on a recording you know, and check the result against something computed another way.</li>
  <li>Never put a patient name, a path or a password in the code or the settings.</li>
</ul>

<h2 id="publish">Publish on the marketplace</h2>
<p>In <b>User Cards</b>, right-click your card, then <b>Publish on eeg.studio...</b> The app
saves the <code>.sscard</code> in <code>Documents &rsaquo; Signal Studio &rsaquo; Publish</code> and opens the
<a class="link" href="/publish/">publishing page</a> with the type, the name and the description
already filled in. Sign in, add the file, an icon and a short readme. Submissions are reviewed before
they appear on the <a class="link" href="/extensions/">marketplace</a>. Once published,
anyone can install it from the <b>Market</b> panel inside the app.</p>
""", titles["create-card-share"])

    P["create-workflow"] = ("""<p class="doc-lede">A workflow is a chain of cards saved in one file.
Anyone who opens the file gets the same cards, wired the same way, with the same settings.</p>

<h2 id="make">Make one</h2>
<ol>
  <li>Build the chain on the canvas: <b>EEG &rarr; High Pass &rarr; Notch &rarr; Epoching</b>, for example.</li>
  <li>Set every card the way you want, and press <b>Run</b> once to check it.</li>
  <li><b>File &gt; Save Graph...</b> (Ctrl+S). Choose a name. You get a <code>.sbuilder</code> file.</li>
</ol>
<p>To open it later: <b>File &gt; Open Graph...</b> (Ctrl+O).</p>

<h2 id="library">Put it in your Workflows library</h2>
<p>Drag the <code>.sbuilder</code> file onto the Signal Studio window (or File &gt; Import...)
and click <b>Install</b>. It is now in the <b>Workflows</b> panel of the left rail, tab
<b>Installed</b>, one click away. Clicking it replaces what is on the canvas with the
saved chain.</p>

<h2 id="share">Share it</h2>
<ul>
  <li><b>Just the chain:</b> send the <code>.sbuilder</code> file.</li>
  <li><b>The chain, its results and your cards:</b> <b>File &gt; Export pipeline with artifacts...</b> makes a
    zip with the graph, what the last Run produced, and every card of yours that the chain uses.
    The person who imports it gets those cards installed too.</li>
  <li><b>On the marketplace:</b> the <a class="link" href="/publish/">publishing page</a>, type <b>workflow</b>.</li>
</ul>
""" + callout("<b>If your workflow uses a card you made</b>, the other person needs that card too. "
              "<b>Export pipeline with artifacts</b> puts it in the zip for you. With a plain "
              "<code>.sbuilder</code>, the install window names the cards that are missing; send their "
              "<code>.sscard</code> too, or make a pack (below).") + """
<h2 id="pack">A pack: cards and workflow in one file</h2>
<p>A pack is a zip with a small <code>pack.json</code> that lists what is inside. One import
installs everything.</p>
""" + code("my-pack/pack.json", json.dumps({
        "schema_version": 1,
        "id": "user.my_cleaning_pack",
        "name": "My cleaning pack",
        "version": "1.0.0",
        "author": "Your name",
        "description": "My Clip Spikes card and the workflow that uses it.",
        "items": [
            {"kind": "card", "path": "clip_spikes"},
            {"kind": "workflow", "path": "cleaning.sbuilder"},
        ],
    }, indent=2)) + code("my-pack/", "pack.json\nclip_spikes/\n    card.json\n    run.py\ncleaning.sbuilder") + """
<p>Zip the <code>my-pack</code> folder, rename the zip to <code>.sspack</code> if you like
(a <code>.zip</code> works too), and import it. Item kinds: <code>card</code>,
<code>skin</code>, <code>instrument</code>, <code>extension</code>, <code>workflow</code>,
<code>model</code>, <code>license</code>.</p>
""" + callout("<b>Check before you send.</b> A saved workflow can contain file paths and channel "
              "names. Make sure none of them names a patient.") + """
<p>More on the canvas itself: <a class="link" href="/docs/workflows/">The canvas</a> and
<a class="link" href="/docs/wf-share/">Saving and sharing</a>.</p>
""", titles["create-workflow"])

    P["create-first-extension"] = ("""<p class="doc-lede">An extension adds a panel to the left rail
of Signal Studio. Inside the panel you put a normal web page. The page can run your
Python scripts and look at the canvas. Here is the smallest one that does all of that.</p>

<h2 id="when">Card or extension?</h2>
<p>If you want to change the signal or compute something from it, make a
<a class="link" href="/docs/create-first-card/">card</a>. Make an extension when you need
a screen of your own: a browser for an online archive, a custom viewer, a tool with its
own buttons.</p>

<h2 id="files">The four files</h2>
""" + code("hello_world/", "extension.json   the label: name, panel, scripts, permissions\npanel.html       the page shown in the panel\nhello.py         a Python script the page can call\nicon.svg         the icon in the left rail") + """
<h3 id="manifest">extension.json</h3>
""" + file_block("hello_world/extension.json") + """
<table class="spec">
  <tr><th>Field</th><th>Meaning</th></tr>
  <tr><td><code>id</code></td><td>Unique name, never changes. A reversed web address is a good habit: <code>org.mylab.archive</code>.</td></tr>
  <tr><td><code>name</code>, <code>version</code>, <code>description</code>, <code>author</code></td><td>Shown in the install window and in Preferences &gt; Extensions.</td></tr>
  <tr><td><code>min_app</code></td><td>The oldest Signal Studio version it works with.</td></tr>
  <tr><td><code>permissions</code></td><td><code>graph:read</code> to look at the canvas, <code>graph:write</code> to add, wire and run cards. Leave it out if you need neither.</td></tr>
  <tr><td><code>contributes.panels</code></td><td>The panel: its title, its icon, its page.</td></tr>
  <tr><td><code>contributes.scripts</code></td><td>The Python scripts the page may call, each with an <code>id</code>.</td></tr>
</table>

<h3 id="panel">panel.html</h3>
""" + file_block("hello_world/panel.html") + """
<p>The app adds <code>window.signalStudio</code> to your page. Two calls are used here:</p>
<ul>
  <li><code>await window.signalStudio.call("hello", {name: "Ada"})</code> runs the script
    whose <code>id</code> is <code>hello</code>, sends it <code>{name: "Ada"}</code>, and waits for its answer;</li>
  <li><code>await window.signalStudio.graph.get()</code> returns the cards on the canvas.</li>
</ul>

<h3 id="script">hello.py</h3>
""" + file_block("hello_world/hello.py") + """
<p>The rule for scripts: read the request from the file named in <code>sys.argv[1]</code>,
and <b>print one JSON object</b> as the answer. <code>{"ok": false, "error": {...}}</code>
means it failed, and the page receives an error.</p>

<h2 id="install">Install and try it</h2>
<ol>
  <li><a class="link" href="/assets/downloads/create/hello_world.zip" download>Download hello_world.zip</a> (or zip your own folder).</li>
  <li>Drag it onto the Signal Studio window, or <b>File &gt; Import...</b>, and click <b>Install</b>.
    The window lists the permissions it asks for.</li>
  <li>A new icon appears in the left rail. Click it: the panel opens.</li>
  <li>Click <b>1. Ask Python to say hello</b>. You read
    <i>Hello Ada! This line was written by Python 3.11...</i></li>
  <li>Click <b>2. Count the cards on the canvas</b>.</li>
</ol>
""" + callout("<b>Changed panel.html after installing?</b> Close the panel, then in <b>Preferences "
              "&gt; Extensions</b> click <b>Disable</b> and <b>Enable</b>, and open it again. Or import "
              "the new zip: it replaces the old one.") + """
<p>Everything else an extension can do is on <a class="link" href="/docs/create-extension-reference/">the reference page</a>.</p>
""", titles["create-first-extension"])

    P["create-extension-reference"] = ("""<p class="doc-lede">Everything the page of an extension can ask
the app for, in one place.</p>

<h2 id="call">Run a Python script</h2>
""" + code("panel.html", '''const answer = await window.signalStudio.call("search", { query: "eeg", limit: 20 });''') + """
<ul>
  <li>The first argument is a script <code>id</code> from <code>contributes.scripts</code>.</li>
  <li>The second is any JSON object. The script reads it from the file <code>sys.argv[1]</code>.</li>
  <li>The script prints one JSON object; the last line that is a JSON object is the answer.</li>
  <li>The script runs with the app's own Python (NumPy, SciPy, MNE inside). Its folder is on
    the import path, so it can import other <code>.py</code> files you ship.</li>
</ul>

<h2 id="graph">Read the canvas (<code>graph:read</code>)</h2>
""" + code("panel.html", '''const g = await window.signalStudio.graph.get();
// g.cards: [{ id, cardId, name, x, y, params, inputs, outputs }]
// g.connections: [{ from: { card, port }, to: { card, port } }]

const palette = await window.signalStudio.graph.palette();
// palette.cards: every card that can be placed, with its params''') + """
<h2 id="write">Change the canvas (<code>graph:write</code>)</h2>
""" + code("panel.html", '''const { id } = await window.signalStudio.graph.addCard({ cardId: "signalstudio.notch", x: 400, y: 200 });
await window.signalStudio.graph.setParams(id, { freqs: 50 });
await window.signalStudio.graph.connect(fromId, "out", id, "in");
await window.signalStudio.graph.run();           // same as pressing Run

// Undo works: every change is one step of Ctrl+Z.
window.signalStudio.graph.on("changed", (ev) => { /* ev.graph */ });
window.signalStudio.graph.on("runProgress", (ev) => { /* ev.running, ev.message */ });''') + """
<p>Also available: <code>disconnect</code>, <code>moveCard</code>, <code>removeCard</code>,
<code>select</code>. A wrong card id or a connection the canvas would refuse comes back as
an error, with the same reason the canvas would show.</p>

<h2 id="cards">Write user cards from an extension (<code>graph:write</code>)</h2>
""" + code("panel.html", '''await window.signalStudio.cards.create({ id: "user.my_card", cardJson: "{...}", runPy: "..." });
const { contents } = await window.signalStudio.cards.read("user.my_card", "run.py");
await window.signalStudio.cards.write("user.my_card", "run.py", contents);
await window.signalStudio.cards.reload();''') + """
<p>These calls only reach your user cards folder, never anything else on the disk.</p>

<h2 id="manifest">extension.json fields</h2>
<table class="spec">
  <tr><th>Field</th><th>Needed</th><th>Meaning</th></tr>
  <tr><td><code>id</code></td><td>yes</td><td>unique, never changes</td></tr>
  <tr><td><code>name</code></td><td>yes</td><td>shown in the rail tooltip and the extensions list</td></tr>
  <tr><td><code>version</code></td><td>yes</td><td>three numbers</td></tr>
  <tr><td><code>min_app</code></td><td>no</td><td>below this app version the extension is listed as incompatible instead of loading</td></tr>
  <tr><td><code>author</code></td><td>no</td><td><code>{"name": "...", "url": "..."}</code></td></tr>
  <tr><td><code>permissions</code></td><td>no</td><td><code>graph:read</code>, <code>graph:write</code> (write includes read)</td></tr>
  <tr><td><code>contributes.panels[]</code></td><td>no</td><td><code>id</code>, <code>title</code>, <code>icon</code>, <code>entry</code>, <code>placement</code> (<code>"sideRail"</code>)</td></tr>
  <tr><td><code>contributes.scripts[]</code></td><td>no</td><td><code>id</code> and <code>entry</code> (the <code>.py</code> file)</td></tr>
</table>

<h2 id="package">Package, install, publish</h2>
<ul>
  <li>Zip the folder. <code>extension.json</code> can be at the top of the zip or inside one folder.</li>
  <li>Install: drag the zip onto the window, or File &gt; Import... It goes to
    <code>%APPDATA%\\Signal Studio\\extensions\\user\\</code> and loads without a restart.</li>
  <li>Manage: <b>Preferences &gt; Extensions</b> (enable, disable, uninstall).</li>
  <li>Publish: the <a class="link" href="/publish/">publishing page</a>, type <b>extension</b>.</li>
</ul>

<h2 id="examples">Larger examples</h2>
<p>The app's source tree has three more under <code>examples/extensions/</code>: a DANDI
Archive browser (network search from Python), a graph demo (places and wires cards) and a
chat assistant that builds pipelines.</p>
""", titles["create-extension-reference"])

    return P

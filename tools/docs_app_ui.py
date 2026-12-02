"""Pages about each part of the window: menus, side panels, windows (dialogs), Preferences.

The pictures in assets/img/docs/ are the app's own interface, rendered from the app's UI bundle
(Resources/ui/index.html) in a browser, without data. Lists of items and labels are read from the
app's code (ui/src/menus/appMenuModel.ts, views/*.tsx, preferencesBridge.ts).
"""
import html

IMG = "/assets/img/docs"


def pic(name, alt, caption, narrow=False):
    cls = "doc-fig narrow" if narrow else "doc-fig wide"
    return (f'<figure class="{cls}"><img src="{IMG}/{name}.webp" alt="{html.escape(alt)}" '
            f'loading="lazy" decoding="async" /><figcaption>{caption}</figcaption></figure>')


def kbd(*k):
    return " + ".join(f"<kbd>{html.escape(x)}</kbd>" for x in k)


def table(head, rows):
    h = "".join(f"<th>{html.escape(x)}</th>" for x in head)
    b = "".join("<tr>" + "".join(f"<td>{c}</td>" for c in r) + "</tr>" for r in rows)
    return f'<table class="spec"><tr>{h}</tr>{b}</table>'


def note(t, kind="note"):
    return f'<div class="callout {kind}"><div>{t}</div></div>'


U = {}

# ------------------------------------------------------------------ menus
U["menus"] = ("Every menu, item by item", f'''
<p class="doc-lede">The menu bar is at the top of the window: File, Edit, View, Visualizer, Builder, Window, Help.
Here is every item, with what it does. Greyed items are not available yet at that moment (for example,
you cannot export before a recording is open).</p>

<h2 id="file">File</h2>
{pic("menu-file", "The File menu open", "The File menu. The Export items stay grey until a recording is open.", True)}
{table(["Item", "What it does"], [
    ["<b>New Graph</b> " + kbd("Ctrl", "N"), "Empties the canvas, to start a new pipeline. Your recordings stay open."],
    ["<b>Open Graph...</b> " + kbd("Ctrl", "O"), "Opens a pipeline you saved before (a graph file)."],
    ["<b>Save Graph...</b> " + kbd("Ctrl", "S"), "Saves the cards, their settings and the wires to a file. Grey when the canvas is empty."],
    ["<b>Load CSV Dataset...</b>", "Opens a table where each column is a channel. The app asks for the sample rate."],
    ["<b>Load XDF Dataset (.xdf)...</b>", "Opens a Lab Streaming Layer recording."],
    ["<b>Load EEGLAB Dataset (.set)...</b>", "Opens an EEGLAB file, with its events and positions."],
    ["<b>Load EEGLAB FDT (.fdt binary)...</b>", "Opens the data part of an EEGLAB file when it is saved apart. You give the number of channels and the rate."],
    ["<b>Load BrainVision Dataset (.vhdr / .eeg)...</b>", "Opens a Brain Products recording. Keep the three files together."],
    ["<b>Load EDF/BDF Dataset (.edf/.bdf)...</b>", "Opens EDF, EDF+ and BioSemi BDF files."],
    ["<b>Load HDF5 Dataset (.h5)...</b>", "Opens the app's own fast format."],
    ["<b>Import...</b>", "Opens the Import window, a file browser that knows every format. <a class=\"link\" href=\"/docs/ui-import/\">More</a>"],
    ["<b>Export pipeline with artifacts...</b>", "Saves the pipeline together with what it produced (figures, files)."],
    ["<b>Export...</b>", "Opens the Export window. <a class=\"link\" href=\"/docs/ui-export/\">More</a>"],
    ["<b>Export Recording (CSV)...</b>", "Saves the raw recording as a CSV table."],
    ["<b>Export Pipeline Signal (CSV)...</b>", "Saves the signal as it is after the pipeline, as CSV."],
    ["<b>Export Epochs (FIF)...</b>", "Saves the epochs in MNE's FIF format."],
    ["<b>Export HDF5...</b> / <b>Export HDF5 Processed Signal...</b>", "Saves the raw or processed signal in HDF5."],
    ["<b>Save Preset...</b> / <b>Load Preset...</b>", "Saves or loads display settings for the current recording."],
    ["<b>Unload Current File</b>", "Closes the recording that is selected."],
    ["<b>Preferences...</b>", "Opens the settings of the app. <a class=\"link\" href=\"/docs/preferences/\">More</a>"],
    ["<b>Exit</b>", "Closes the app."],
])}

<h2 id="edit">Edit</h2>
{pic("menu-edit", "The Edit menu open", "The Edit menu. It works on the cards of the canvas.", True)}
{table(["Item", "What it does"], [
    ["<b>Undo</b> " + kbd("Ctrl", "Z") + " / <b>Redo</b> " + kbd("Ctrl", "Shift", "Z"), "Goes back, or forward again. The menu says what will be undone, like \"Undo Move Card\"."],
    ["<b>Cut</b>, <b>Copy</b>, <b>Paste</b>", "Moves or copies the selected cards, with their settings."],
    ["<b>Duplicate</b> " + kbd("Ctrl", "D"), "Makes a copy of the selected cards right next to them."],
    ["<b>Select All</b> " + kbd("Ctrl", "A"), "Selects every card on the canvas."],
    ["<b>Delete</b> " + kbd("Del"), "Removes the selected cards and their wires."],
])}

<h2 id="view">View</h2>
{pic("menu-view", "The View menu open", "The View menu: the grid behind the signal, and how channels are grouped.", True)}
<p><b>Grid Type</b> changes the lines drawn behind the signal in the Visualizer: None, Classic Dotted, Fine Mesh,
Technical Graph, Blueprint, Crosshairs, Retro Scanlines, Isometric Mesh, Vertical Strips, Large Blocks, Radar
Concentric. It is only about looks.</p>
<p><b>Grouping</b> puts a small gap every 2, 4, 6, 8 or 10 channels, so a long list of channels is easier to read.</p>

<h2 id="visualizer">Visualizer</h2>
{pic("menu-visualizer", "The Visualizer menu with no recording", "The Visualizer menu. With recordings open, it lists them; pick the one to show.", True)}
<p>When several recordings are open, this menu lists them. Click one to show it in the Visualizer tab.</p>

<h2 id="builder">Builder</h2>
{pic("menu-builder", "The Builder menu open", "The Builder menu.", True)}
{table(["Item", "What it does"], [
    ["<b>New Card...</b>", "Makes a new card of your own from a template. See <a class=\"link\" href=\"/docs/create-first-card/\">your first card</a>."],
    ["<b>Save Graph...</b>, <b>Open Graph...</b>", "Same as in File."],
    ["<b>Export pipeline with artifacts...</b>", "Same as in File."],
    ["<b>Connect Claude Desktop -> Show Setup...</b>", "Shows how to let the Claude Desktop app drive Signal Studio. <a class=\"link\" href=\"/docs/ai-mcp/\">More</a>"],
    ["<b>Empty</b> " + kbd("Ctrl", "N"), "Empties the canvas."],
])}

<h2 id="window">Window</h2>
{pic("menu-window", "The Window menu open", "The Window menu: which views are open, and how they are arranged.", True)}
<p>The first part lists the views (Builder, Gears, Relation, Visualizer, Code). A tick means the view is open. Click to
open or close it. <b>Reopen Closed Tab</b> brings back the last one you closed, and <b>Close Current View</b> closes the
one you are in.</p>
<p><b>Layouts</b> arrange the views on the screen:</p>
{table(["Layout", "What you get"], [
    ["Tabs", "One view at a time, with tabs at the top. The default."],
    ["Single", "One view, no tabs."],
    ["Split 2", "Two views side by side."],
    ["Split 2 + Console", "Two views and the Console below."],
    ["Split 3", "Three views side by side."],
    ["Split 3 + Console", "Three views and the Console."],
    ["Quad 2×2", "Four views in a square."],
    ["Quad 2×2 + Console", "Four views and the Console."],
])}
<p><b>Reset Layout</b> ({kbd("Ctrl", "Shift", "0")}) puts everything back as it was at the first start.
You can also drag a tab by its title to place it somewhere else.</p>

<h2 id="help">Help</h2>
{pic("menu-help", "The Help menu open", "The Help menu.", True)}
<p><b>Documentation...</b> opens these pages. <b>About Signal Studio...</b> shows the version and the licences.
The last line shows the version number.</p>
''')

# ------------------------------------------------------------------ toolbar
U["ui-toolbar"] = ("The tool bar", f'''
<p class="doc-lede">The row of small buttons under the menus. From left to right:</p>
{pic("window-empty", "The whole window with nothing open", "The window right after start: menus, tool bar, tabs, the side rail on the left, and the empty canvas.")}
{table(["Button", "What it does"], [
    ["<b>Select</b> (arrow)", "Click to select a card, drag a box to select several."],
    ["<b>Pan</b> (hand)", "Drag to move the canvas around."],
    ["<b>Wire</b> (line)", "Draw wires between ports."],
    ["<b>Cut</b> (scissors)", "Click on a wire to remove it."],
    ["<b>Link</b> (chain)", "Link cards quickly."],
    ["<b>Zoom out</b>, <b>zoom level</b>, <b>Zoom in</b>", "The number shows the zoom in %. Click it for a list, or choose <b>Fit to view</b>."],
    ["<b>Undo</b>, <b>Redo</b>", "Same as in the Edit menu."],
    ["<b>+</b>", "Add a card."],
    ["<b>Rectangle</b> (right side)", "Draw a coloured rectangle on the canvas to group cards visually and write notes. It does not change the pipeline."],
    ["<b>MCP</b>", "A small light: green when the Claude Desktop app is connected. <a class=\"link\" href=\"/docs/ai-mcp/\">More</a>"],
])}
<p>At the bottom left of the canvas, a small line of numbers (T, I, C, V, FPS) shows timing and drawing speed. You
can ignore it.</p>
''')

# ------------------------------------------------------------------ panels
U["panel-files"] = ("Files panel", f'''
<p class="doc-lede">The list of recordings you opened in this session.</p>
{pic("panel-files", "The Files panel", "The Files panel. The Import button is at the top right.")}
<ul>
  <li>Click <b>Import</b> (or drop files or folders on the panel) to open recordings.</li>
  <li>Type in the search box to find a file by name.</li>
  <li>Click a recording to select it. The Builder and the Visualizer use the selected one.</li>
  <li>The app remembers files it already converted. To force a fresh import (if the file changed on disk), use the
  button with the tooltip <i>Force a fresh import</i>.</li>
</ul>
<p>Click the green recording card on the canvas to see its details: number of channels, sample rate, duration,
montage, and a table of the markers with their counts. If the inspector says <i>ICA decomposition available</i>,
an ICA was found in the file.</p>
''')

U["panel-cards"] = ("Cards panel", f'''
<p class="doc-lede">Every card, in folders. Drag a card onto the canvas to use it.</p>
{pic("panel-cards", "The Cards panel with the Temporal Filters folder open", "The Cards panel, with Preprocessing then Temporal Filters open.", True)}
<h2 id="top">At the top</h2>
<ul>
  <li><b>+</b> makes a new card from a template. The folder button makes a new folder.</li>
  <li>The search box filters the cards by name. {kbd("Ctrl", "F")} jumps to it.</li>
  <li><b>All</b> shows every card. <b>Blueprints</b> shows only the ready-made groups. <b>3rd party</b> turns on or off
  the cards made by others (installed from the Market or by hand).</li>
</ul>
<h2 id="folders">The folders</h2>
<p>The folders follow the order of an analysis: Data &amp; Events, Preprocessing (Temporal Filters, Spatial Filters,
Artifacts), Epoching &amp; Rejection, Analysis Features (Time Domain, Frequency Domain, Spatial &amp; Source,
Connectivity), Statistics, Export, Machine Learning, Viewers, Deep Learning, AI Assistants. Your own cards appear in
their own folder. Each folder has a page in these docs: <a class="link" href="/docs/card-reference/">all cards</a>.</p>
<h2 id="star">The star</h2>
<p>Click the star next to a card to add it to <a class="link" href="/docs/panel-favorites/">Favorites</a>.</p>
<h2 id="menu">Right-click a card or a folder</h2>
{table(["Item", "What it does"], [
    ["Details", "Opens a short sheet about the card."],
    ["Edit in CODE...", "Opens the card's files in the Code tab (your own cards)."],
    ["Edit with AI... / Generate card with AI...", "Lets an AI write or change a card for you (needs an Anthropic API key)."],
    ["New card (template)... / New card from MNE function...", "Starts a new card, empty or wrapping one MNE function."],
    ["Export card...", "Saves the card as a file to share."],
    ["Install skin...", "Changes how a card looks. <a class=\"link\" href=\"/docs/card-skins/\">More</a>"],
    ["New folder at root / New subfolder / Rename... / Delete...", "Organise your own cards."],
    ["Reveal in Finder / Explorer", "Opens the folder on your disk."],
])}
''')

U["panel-market"] = ("Market panel", f'''
<p class="doc-lede">Things other people shared on eeg.studio, ready to install from inside the app.</p>
{pic("panel-market", "The Market panel", "The Market panel. It needs the internet; it shows Loading while it asks the site.")}
<ul>
  <li>The kinds at the top filter what you see: All, Cards, Workflows, Models, Extensions, Skins.</li>
  <li>Sort by Popular, Recent or Name A-Z.</li>
  <li>Click an entry to read about it, then install. Installed things go to your own folders and appear in the right panel.</li>
</ul>
<p>To share your own work, see <a class="link" href="/docs/create-card-share/">share and publish a card</a>.</p>
''')

U["panel-model-library"] = ("Model Library panel", f'''
<p class="doc-lede">Ready-made machine learning and deep learning chains. Click one and it is placed after your recording, already wired.</p>
{pic("panel-model-library", "The Model Library", "The Model Library: every model with its kind (Class ML, Convolution, Sequence, Specialised).")}
<p>On the left, filter by kind: Classic ML, Convolutional, Sequence / Transformer, Specialised DL, or <b>Installed</b> for the ones you added.
Each model is described on <a class="link" href="/docs/model-catalog/">the Model Library page</a>.</p>
''')

U["panel-workflows"] = ("Workflows panel", f'''
<p class="doc-lede">Ready-made pipelines, and the Papers tab.</p>
{pic("panel-workflows", "The Workflows library", "The Workflows library with the 7 workflows that come with the app.")}
<ul>
  <li><b>All Workflows</b>: Standard Preprocessing, Standard ERP, Time-Frequency, Motor Imagery, Resting State, Plot Scatter 3D (ERP Sources), SNN Spike Raster (Encoding QC).</li>
  <li><b>Installed</b>: the workflows you saved or downloaded.</li>
  <li><b>Papers</b>: complete reproductions of published studies. <a class="link" href="/docs/papers/">More</a></li>
  <li>The kinds on the left (Preprocess, ERP, Time-Frequency, BCI, Resting State, Plot, Spiking / SNN) filter the list.</li>
</ul>
{pic("panel-papers", "The Papers tab", "The Papers tab. With an internet connection it also lists the papers published on eeg.studio.")}
<p>Put a recording on the canvas first, then click a workflow. See <a class="link" href="/docs/library-workflows/">ready-made workflows</a>.</p>
''')

U["panel-composites"] = ("Composites panel", f'''
<p class="doc-lede">Your saved groups of cards.</p>
{pic("panel-composites", "The Composites library, empty", "The Composites library before you saved any. Save current saves the cards on the canvas as one composite.")}
<p><b>Save current</b> saves what is on the canvas. When you place a composite, you choose: one closed card (it keeps the canvas tidy),
or all its cards spread out on the canvas. See <a class="link" href="/docs/composites/">composites</a>.</p>
''')

U["panel-datasets"] = ("Datasets panel", f'''
<p class="doc-lede">Public recordings to download from OpenNeuro.</p>
{pic("panel-datasets", "The Datasets panel", "The Datasets panel, while it loads the list from OpenNeuro.")}
<p>You can search OpenNeuro, filter (All, Imported), and sort (Popular, Recent, Oldest, Last updated, Name A-Z). Click a dataset to see its
description, authors, DOI, licence, number of subjects, sessions, tasks and size. Then choose one subject or all, and download.
<a class="link" href="/docs/data-datasets/">More</a></p>
''')

U["panel-favorites"] = ("Favorites panel", f'''
<p class="doc-lede">The cards, workflows and models you starred.</p>
{pic("panel-favorites", "The Favorites panel, empty", "Empty at first: star items in other panels to add them here.")}
<p>Click a favorite to place it. Use the small cross to remove it. If a favorite is no longer installed, it shows <i>Unavailable</i>.</p>
''')

U["panel-console"] = ("Console", f'''
<p class="doc-lede">What the app is doing, line by line. Look here first when something goes wrong.</p>
{pic("panel-console", "The Console at the bottom of the window", "The Console opens at the bottom. The SHADOW tab next to it is for people who work on the app.")}
<p>During a run it says <i>Pipeline running</i>, then one line per card: started, done, skipped, or the error. Python errors
show the line that failed. You can keep the Console open next to the canvas with a <a class="link" href="/docs/menus/#window">layout</a>
that includes it.</p>
''')

# ------------------------------------------------------------------ windows
U["ui-export"] = ("The Export window", f'''
<p class="doc-lede">File, Export... opens this window. You choose what to save, in which format, which channels and which part of time.</p>
{pic("dlg-export", "The Export window", "The Export window with a 19-channel recording. The line at the bottom (Preview) sums up what will be written.")}
<h2 id="source">Source</h2>
{table(["Choice", "What is saved"], [
    ["Raw recording", "The file as it was opened."],
    ["Pipeline signal", "The continuous signal after your cards (filters, reference...)."],
    ["Epochs", "The epochs made by the pipeline."],
    ["AI results, Plot", "Coming soon."],
])}
<h2 id="format">Format</h2>
<p>Tick one or several: <b>FIF</b> (MNE), <b>EDF</b>, <b>SET</b> (EEGLAB), <b>CSV</b>, <b>BV</b> (BrainVision), <b>NPY</b> (NumPy),
<b>MAT</b> (MATLAB). <b>Format options...</b> has the details of each format (for example the separator of a CSV, or 32 or 64 bit numbers).</p>
<h2 id="channels">Channels</h2>
<p>Tick the channels to keep. <b>Select all</b> and <b>None</b> help. <b>Advanced channels</b> lets you type a list and reorder.</p>
<h2 id="time">Time window</h2>
<p>tmin and tmax in seconds. Tick <b>Crop</b> to keep only that part. <b>Advanced time</b> has more choices.</p>
<h2 id="options">Options</h2>
<ul>
  <li><b>Include events</b>: write the markers too (the number in brackets is how many).</li>
  <li><b>Include montage</b>: write the electrode positions.</li>
  <li><b>Units</b>: volts or microvolts.</li>
  <li><b>Processing...</b>: a filter, a resample or a re-reference applied only to the exported file. The window warns you when this changes the signal.</li>
  <li><b>Metadata...</b>: add information like the subject id.</li>
</ul>
<h2 id="preset">Presets</h2>
<p>At the top, give a name and <b>Save</b> to keep these choices. Pick the preset next time.</p>
''')

U["ui-import"] = ("The Import window", '''
<p class="doc-lede">File, Import... opens a file browser made for EEG files.</p>
<ul>
  <li>On the left: <b>Drives &amp; roots</b>, <b>Home</b>, <b>Recently imported</b>, and <b>Extension packages</b>.</li>
  <li>At the top: the current folder, a button to go up one folder, a button to make a new folder, and a search box.</li>
  <li>The list shows Name, Type, Size and Modified. The <b>Types</b> filter keeps only what the app can open: EDF, BDF, SET, FIF, CNT, GDF, MAT, NPY and more.</li>
  <li>Click a file to see its details on the right, then import.</li>
</ul>
<p>You can also skip this window and drop files on the canvas.</p>
''')

U["ui-mcp"] = ("The Claude Desktop window", f'''
<p class="doc-lede">Builder, Connect Claude Desktop, Show Setup... opens this small window.</p>
{pic("dlg-mcp", "The Connect Claude Desktop window", "An example. Your paths will be different: copy them from your own window.", True)}
<ol>
  <li>The dot says <i>Waiting for MCP client</i> until Claude Desktop connects.</li>
  <li><b>Config file</b> is the file to change on your computer.</li>
  <li><b>Copy config</b> copies the lines in the box. Paste them in that file, save, restart Claude Desktop.</li>
</ol>
<p>Full steps: <a class="link" href="/docs/ai-mcp/">use Claude Desktop</a>.</p>
''')

U["ui-event-rules"] = ("The Event Mapper rules window", '''
<p class="doc-lede">Open it from the Event Mapper card. It is where you say which event code becomes which name.</p>
<ul>
  <li><b>Upstream events</b> (left): the events found before this card, with a search box.</li>
  <li><b>Mapping rules</b> (middle): one line per rule. <i>Original event</i> on the left, <i>Target class</i> on the right (type a name like Left_Hand).</li>
  <li><b>Options</b>: what to do with <i>Unmapped events</i> (keep or drop), and in <b>Advanced</b>, rules that look at the next event within a time window.</li>
  <li><b>Summary</b>: how many events each name will get.</li>
</ul>
<p>If it says <i>No events found in upstream data</i>, put Read Events before the Event Mapper and run once.</p>
''')

U["ui-card-toolbar"] = ("The card tool bar", '''
<p class="doc-lede">When you select a card, a small tool bar appears near it.</p>
<table class="spec"><tr><th>Button</th><th>What it does</th></tr>
<tr><td><b>Settings</b></td><td>Shows or hides the card's settings.</td></tr>
<tr><td><b>Bypass</b></td><td>Turns the card off without removing it. The data passes through unchanged. Handy to compare with and without a step.</td></tr>
<tr><td><b>Colour</b></td><td>Changes the colour of the card's title, to organise a big pipeline.</td></tr>
<tr><td><b>Info</b></td><td>A short description of the card.</td></tr>
<tr><td><b>Docs</b></td><td>Opens the card's page in these docs.</td></tr>
<tr><td><b>Open visual editor</b></td><td>For cards with their own panel, opens it in a bigger window.</td></tr>
<tr><td><b>Delete</b></td><td>Removes the card.</td></tr></table>
''')

U["ui-visualizer-tools"] = ("The Visualizer tool bar", f'''
<p class="doc-lede">In the Visualizer tab, a second tool bar appears under the first one.</p>
<table class="spec"><tr><th>Control</th><th>What it does</th></tr>
<tr><td><b>Signal color</b></td><td>The colour of the lines.</td></tr>
<tr><td><b>Grid style</b></td><td>Same list as View, Grid Type.</td></tr>
<tr><td><b>Channel grouping</b></td><td>Same as View, Grouping.</td></tr>
<tr><td><b>Markers</b> and <b>Marker color</b></td><td>Show the events as vertical lines, and their colour.</td></tr>
<tr><td><b>Stats overlay</b></td><td>Small numbers per channel (like RMS) on top of the signal.</td></tr>
<tr><td><b>Settings</b></td><td>Background color, line Thickness, AMP (amplitude) and ZOOM V (vertical zoom).</td></tr></table>
<h2 id="mouse">Mouse and keys</h2>
<table class="spec"><tr><th>Do</th><th>Gets</th></tr>
<tr><td>Mouse wheel</td><td>Move in time</td></tr>
<tr><td>{kbd("Ctrl")} + wheel</td><td>Zoom in time</td></tr>
<tr><td>{kbd("Shift")} + wheel</td><td>Make each channel's band taller or shorter</td></tr>
<tr><td>{kbd("Alt")} + wheel</td><td>Make the signal bigger or smaller inside its band</td></tr>
<tr><td>{kbd("Shift")} + drag</td><td>Pan</td></tr></table>
<p>The speed of each is in <a class="link" href="/docs/preferences/#visualizer">Preferences, Visualizer</a>.</p>
''')

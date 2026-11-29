"""Small diagrams for the docs, drawn as inline SVG.

They are plain line drawings in the page's own colours (currentColor and the CSS tokens),
so they follow the light and dark themes. No gradients, no glow, no 3D.
"""


def _svg(view, body, label, cls="doc-fig-svg"):
    return (f'<svg class="{cls}" viewBox="{view}" role="img" aria-label="{label}" '
            f'xmlns="http://www.w3.org/2000/svg" font-family="var(--sans, system-ui)" font-size="12">'
            f'{body}</svg>')


def figure(svg, caption):
    return f'<figure class="doc-fig">{svg}<figcaption>{caption}</figcaption></figure>'


def window_layout():
    """The main window, as boxes: title bar, tool bar, side rail, panel, canvas, card inspector."""
    b = '''
<rect x="1" y="1" width="718" height="398" rx="8" class="s-frame"/>
<rect x="1" y="1" width="718" height="30" rx="8" class="s-fill"/>
<text x="14" y="21" class="s-t">File  Edit  View  Visualizer  Builder  Window  Help</text>
<rect x="1" y="31" width="718" height="34" class="s-fill2"/>
<text x="14" y="53" class="s-t">tools · zoom · undo</text><text x="210" y="53" class="s-t">BUILDER · GEARS · RELATION · VISUALIZER · CODE</text>
<rect x="630" y="74" width="64" height="22" rx="4" class="s-acc"/><text x="648" y="89" class="s-ta">Run</text>
<rect x="1" y="65" width="52" height="334" class="s-fill"/>
<g class="s-t2"><text x="9" y="88">Files</text><text x="9" y="114">Cards</text><text x="7" y="140">Market</text>
<text x="7" y="166">Models</text><text x="9" y="192">Flows</text><text x="9" y="218">Comp.</text>
<text x="9" y="244">Data</text><text x="9" y="270">Favs</text><text x="9" y="296">Help</text><text x="7" y="322">Console</text></g>
<rect x="53" y="65" width="142" height="334" class="s-fill2"/>
<text x="62" y="86" class="s-t">Side panel</text>
<text x="62" y="104" class="s-t2">the list for the</text><text x="62" y="118" class="s-t2">icon you clicked</text>
<g class="s-card"><rect x="230" y="120" width="96" height="46" rx="6"/><rect x="360" y="120" width="96" height="46" rx="6"/>
<rect x="490" y="120" width="96" height="46" rx="6"/><rect x="360" y="220" width="96" height="46" rx="6"/></g>
<text x="244" y="147" class="s-t">EEG file</text><text x="372" y="147" class="s-t">High Pass</text>
<text x="504" y="147" class="s-t">Epoching</text><text x="374" y="247" class="s-t">PSD Monitor</text>
<g class="s-wire"><path d="M326 143 H360"/><path d="M456 143 H490"/><path d="M408 166 V220"/></g>
<text x="232" y="96" class="s-t2">Canvas: cards and the wires between them</text>
<text x="222" y="330" class="s-t2">The settings are on the face of each card.</text>
<text x="222" y="346" class="s-t2">The small dot under a card (VIEW OUT) feeds a monitor.</text>
<path d="M628 400 V0" class="s-none"/>
'''
    return _svg("0 0 720 400", b, "Sketch of the main window")


def run_phases():
    steps = [("1", "Events", "Read Events, Event Mapper, Latency Shifter"),
             ("2", "Native signal", "filters, CAR, Bipolar, CSD, ICA (fast, in C++)"),
             ("3", "Python chain", "resample, re-reference, epochs, rejection, spectra, stats"),
             ("4", "Models", "features, split, fit, predict, neural nets"),
             ("5", "Monitors", "plots and views, they only read")]
    out = []
    for i, (n, t, d) in enumerate(steps):
        y = 14 + i * 58
        out.append(f'<rect x="10" y="{y}" width="600" height="44" rx="6" class="s-card"/>'
                   f'<circle cx="36" cy="{y + 22}" r="12" class="s-acc"/>'
                   f'<text x="32" y="{y + 26}" class="s-ta">{n}</text>'
                   f'<text x="62" y="{y + 20}" class="s-t">{t}</text>'
                   f'<text x="62" y="{y + 36}" class="s-t2">{d}</text>')
        if i < len(steps) - 1:
            out.append(f'<path d="M36 {y + 44} V{y + 58}" class="s-wire"/>')
    return _svg("0 0 620 304", "".join(out), "The five steps of a run, in order")


def epoch_timeline():
    b = '''
<path d="M20 70 H700" class="s-wire"/>
<g class="s-tick"><path d="M120 62 V78"/><path d="M220 62 V78"/><path d="M320 62 V78"/><path d="M420 62 V78"/><path d="M520 62 V78"/><path d="M620 62 V78"/></g>
<path d="M220 30 V110" class="s-acc-line"/>
<text x="196" y="24" class="s-t">event</text>
<rect x="120" y="84" width="500" height="22" rx="3" class="s-fill2"/>
<rect x="120" y="84" width="100" height="22" rx="3" class="s-acc-soft"/>
<text x="126" y="99" class="s-t2">baseline</text><text x="330" y="99" class="s-t2">the epoch you keep</text>
<g class="s-t2"><text x="106" y="128">-0.2 s</text><text x="212" y="128">0</text><text x="306" y="128">0.2</text>
<text x="406" y="128">0.4</text><text x="506" y="128">0.6</text><text x="606" y="128">0.8 s</text></g>
<text x="120" y="150" class="s-t2">tmin = -0.2</text><text x="560" y="150" class="s-t2">tmax = 0.8</text>
'''
    return _svg("0 0 720 160", b, "One epoch around one event, with its baseline")


def card_anatomy():
    b = '''
<rect x="200" y="30" width="240" height="140" rx="8" class="s-card"/>
<rect x="200" y="30" width="240" height="30" rx="8" class="s-fill"/>
<text x="214" y="50" class="s-t">HIGH PASS</text>
<text x="214" y="84" class="s-t2">Cutoff          0.50 Hz</text>
<text x="214" y="104" class="s-t2">Order           2</text>
<text x="214" y="124" class="s-t2">Architecture    IIR</text>
<text x="214" y="144" class="s-t2">Phase           Zero-phase</text>
<circle cx="200" cy="100" r="7" class="s-port"/><circle cx="440" cy="100" r="7" class="s-port"/>
<circle cx="440" cy="150" r="5" class="s-port2"/>
<path d="M60 100 H193" class="s-wire"/><path d="M447 100 H580" class="s-wire"/>
<text x="40" y="92" class="s-t2">from the card before</text><text x="470" y="92" class="s-t2">to the next card</text>
<text x="452" y="168" class="s-t2">view out (for a monitor)</text>
<text x="214" y="22" class="s-t2">the title</text><text x="300" y="190" class="s-t2">the settings</text>
'''
    return _svg("0 0 640 200", b, "A card: title, settings, an input on the left, outputs on the right")


def ml_chain():
    names = ["Epoching", "Feature Extractor", "Train / Test Split", "Standard Scaler", "Model Fit", "Model Predict"]
    out = []
    for i, n in enumerate(names):
        x = 10 + (i % 3) * 210
        y = 14 + (i // 3) * 80
        out.append(f'<rect x="{x}" y="{y}" width="180" height="40" rx="6" class="s-card"/>'
                   f'<text x="{x + 12}" y="{y + 25}" class="s-t">{n}</text>')
    out.append('<rect x="10" y="174" width="180" height="40" rx="6" class="s-card"/><text x="22" y="199" class="s-t">Label Extractor</text>')
    out.append('<rect x="430" y="174" width="180" height="40" rx="6" class="s-card"/><text x="442" y="199" class="s-t">SVM (the model)</text>')
    out.append('<g class="s-wire"><path d="M190 34 H220"/><path d="M400 34 H430"/><path d="M520 54 V80 M100 94 H100"/>'
               '<path d="M520 54 C520 70 100 70 100 94"/><path d="M190 114 H220"/><path d="M400 114 H430"/>'
               '<path d="M100 174 C100 150 310 160 310 54"/><path d="M520 174 V134"/></g>')
    return _svg("0 0 620 224", "".join(out), "A small machine learning pipeline")


def plot_kinds():
    """Six tiny sketches: ERP line, spectrum, head map, time-frequency, trial image, matrix."""
    def frame(x, title):
        return (f'<rect x="{x}" y="10" width="150" height="110" rx="6" class="s-card"/>'
                f'<text x="{x + 8}" y="138" class="s-t2">{title}</text>')
    o = []
    o.append(frame(10, "ERP (Plot Line)"))
    o.append('<path d="M20 70 H150" class="s-tick"/><path d="M20 70 C40 70 45 60 55 74 S70 40 85 50 S110 90 120 72 S140 66 150 68" class="s-line"/>')
    o.append(frame(170, "Spectrum (PSD)"))
    o.append('<path d="M180 30 C190 60 200 80 215 88 S230 60 238 84 S270 104 310 108" class="s-line"/>'
             '<text x="226" y="54" class="s-t2">alpha</text>')
    o.append(frame(330, "Head map (Topo)"))
    o.append('<ellipse cx="405" cy="65" rx="40" ry="46" class="s-line"/><path d="M398 19 L405 10 L412 19" class="s-line"/>'
             '<circle cx="390" cy="55" r="12" class="s-acc-soft"/><circle cx="420" cy="80" r="8" class="s-fill2"/>')
    o.append(frame(490, "Time-frequency"))
    for i in range(6):
        for j in range(5):
            cls = "s-acc-soft" if (i in (2, 3) and j in (1, 2)) else "s-fill2" if (i + j) % 3 == 0 else "s-fill"
            o.append(f'<rect x="{500 + i * 22}" y="{20 + j * 18}" width="21" height="17" class="{cls}"/>')
    o.append(frame(650, "Trials (Heatmap)"))
    for j in range(8):
        o.append(f'<path d="M660 {24 + j * 11} H790" class="{"s-line" if j % 2 else "s-tick"}"/>')
    o.append('<path d="M705 18 V112" class="s-acc-line"/>')
    o.append(frame(810, "Confusion matrix"))
    for i in range(2):
        for j in range(2):
            cls = "s-acc-soft" if i == j else "s-fill"
            o.append(f'<rect x="{835 + i * 50}" y="{22 + j * 45}" width="48" height="43" class="{cls}"/>')
    o.append('<text x="851" y="49" class="s-t">41</text><text x="901" y="94" class="s-t">37</text>'
             '<text x="903" y="49" class="s-t2">9</text><text x="851" y="94" class="s-t2">13</text>')
    return _svg("0 0 970 150", "".join(o), "Six kinds of figures the app draws")


def filter_bands():
    """The EEG bands on a frequency axis (static; the interactive one is in docs-tools.js)."""
    bands = [("delta", 1, 4), ("theta", 4, 8), ("alpha", 8, 13), ("beta", 13, 30), ("gamma", 30, 45)]
    x = lambda f: 30 + f * 13
    o = ['<path d="M30 80 H680" class="s-wire"/>']
    for n, a, b in bands:
        o.append(f'<rect x="{x(a)}" y="40" width="{x(b) - x(a)}" height="34" class="s-fill2"/>'
                 f'<text x="{x(a) + 3}" y="61" class="s-t2">{n}</text>')
    for f in (0, 10, 20, 30, 40, 50):
        o.append(f'<path d="M{x(f)} 76 V84" class="s-tick"/><text x="{x(f) - 6}" y="100" class="s-t2">{f}</text>')
    o.append(f'<path d="M{x(50)} 30 V80" class="s-acc-line"/><text x="{x(50) - 30}" y="24" class="s-t2">line noise 50 Hz</text>')
    o.append('<text x="300" y="120" class="s-t2">frequency (Hz)</text>')
    return _svg("0 0 700 130", "".join(o), "The usual EEG bands")

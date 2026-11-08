#!/usr/bin/env python3
"""
Generates the pages that carry the scientific claims.

Nothing here is written by hand at page level: the validation
dashboard, the benchmarks, the format matrix, the example datasets and
the roadmap all come from docs/_data/*.json. That is the point. A claim
you retype is a claim that drifts.

    python3 tools/build_science.py
"""

import datetime
import html
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DATA = ROOT / "docs" / "_data"
sys.path.insert(0, str(ROOT / "tools"))
from make_page import build  # noqa: E402

H2 = 'style="font-size:26px;font-weight:400;margin:44px 0 14px;letter-spacing:-0.02em"'
H2a = 'style="font-size:26px;font-weight:400;margin:0 0 14px;letter-spacing:-0.02em"'
P = 'style="max-width:72ch;color:var(--ink-2);line-height:1.68;margin-bottom:14px"'


def load(name):
    return json.loads((DATA / name).read_text(encoding="utf-8"))


def when(iso):
    if not iso:
        return "-"
    try:
        d = datetime.datetime.fromisoformat(iso.replace("Z", "+00:00"))
        return d.strftime("%d %b %Y, %H:%M UTC")
    except ValueError:
        return iso


def fmt_metric(run):
    m, v = run["metric"], run["value"]
    if m == "pearson_r":
        return f"r = {v:.4f}".rstrip("0").rstrip(".")
    if m == "max_abs_delta":
        return "0" if v == 0 else f"max |Δ| = {v:.1e}"
    if m == "latency_agreement_ms":
        return f"±{v} ms"
    if m == "trial_set_agreement":
        return "identical trial set" if v == 1.0 else f"{v:.3f}"
    return str(v)


# ====================================================================
def validation_page():
    d = load("validation.json")
    runs = d["runs"]
    passed = sum(1 for r in runs if r["status"] == "pass")
    failed = len(runs) - passed
    ok = failed == 0

    rows = []
    for r in runs:
        st = r["status"]
        cls = "pass" if st == "pass" else "fail"
        ds = (f'<a class="link" href="{html.escape(r["dataset_url"])}" rel="noopener">'
              f'{html.escape(r["dataset"])}</a>') if r.get("dataset_url") else html.escape(r["dataset"])
        rows.append(
            f'<tr><td><b>{html.escape(r["name"])}</b><br />'
            f'<code style="font-size:11px">{html.escape(r["card"])}</code></td>'
            f'<td>{html.escape(r["reference"])}'
            f'{"<br /><span class=\'small muted\'>" + html.escape(r.get("reference_version", "")) + "</span>" if r.get("reference_version") else ""}</td>'
            f'<td>{ds}'
            f'{"<br /><span class=\'small muted\'>" + str(r.get("channels", "")) + " ch</span>" if r.get("channels") else ""}</td>'
            f'<td class="metric">{fmt_metric(r)}</td>'
            f'<td><span class="val-dot {cls}"></span>{st}</td>'
            f'<td class="small muted" style="white-space:nowrap">{when(r["at"])}</td></tr>')

    return f'''<div class="val-banner {"ok" if ok else "bad"}">
  <div class="val-big">{passed}/{len(runs)}</div>
  <div>
    <b>{"All cards agree with their reference." if ok else str(failed) + " card(s) disagree with their reference."}</b>
    <div class="small">Last run {when(d["generated_at"])} on Signal Studio
      {html.escape(d["app_version"])}, harness <code>{html.escape(d["harness"])}</code>.</div>
  </div>
  <a class="btn btn-secondary" href="/api/validation.json" style="margin-left:auto;border-radius:3px">Raw JSON</a>
</div>

<p {P}>A card is accepted once its output has been compared, on a real recording,
against a reference computed separately in Python with MNE-Python or an equivalent
library. A card that merely runs, or that agrees with an earlier version of itself,
is not validated.</p>

<p {P}>This table is written by the continuous integration run, not by hand. If a
comparison starts failing, it turns red here before anyone tells you.</p>

<div class="pane" style="border:1px solid var(--line);border-radius:var(--r-md);overflow:hidden;margin:24px 0">
<table class="spec" style="border:0;border-radius:0">
  <tr><th>Card</th><th>Reference</th><th>Dataset</th><th>Agreement</th><th>Status</th><th>Last run</th></tr>
  {"".join(rows)}
</table>
</div>

<h2 id="how" {H2}>How the comparison works</h2>
<p {P}>For each card, the harness loads a real recording, runs the card through the
application engine, then computes the same quantity from scratch with the reference
library in a separate process. The two outputs are compared channel by channel.</p>
<p {P}>The tolerance is set per card, because the right answer differs. A
re-referencing operation is arithmetic and should agree to floating-point noise,
so its tolerance is 1e-6. A FIR filter depends on how the transition band is
resolved, so a correlation of 0.99 is the honest target rather than exact
equality.</p>

<h2 id="not" {H2}>What this does not tell you</h2>
<p {P}>Agreement with a reference means the arithmetic is right. It does not mean
the card is the right choice for your data, that the parameters you picked are
sensible, or that the reference itself is beyond question. Those remain your
judgement.</p>
<p {P}>It also covers built-in cards only. Cards published by other people are
reviewed before they appear in the marketplace, but they are not run through this
harness.</p>

<h2 id="replay" {H2}>Replaying it yourself</h2>
<p {P}>The harness ships with the repository. It recomputes the reference from
scratch rather than comparing against a stored result, so a change in the
reference library shows up as a disagreement rather than passing silently.</p>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>terminal</span></div></div>
<pre class="code-body" style="margin:0">python3 tools/gt.py --all --report validation.json</pre></div>
'''


def benchmarks_page():
    d = load("benchmarks.json")
    m = d["machine"]
    montages = d["montages"]
    head = "".join(f'<th>{html.escape(x["label"])}</th>' for x in montages)

    def row(entry):
        cells = []
        for x in montages:
            t = entry["times"].get(x["id"])
            cells.append(f'<td class="metric">{t:.1f} s</td>' if t is not None
                         else '<td class="small muted">-</td>')
        note = (f'<br /><span class="small muted">{html.escape(entry["note"])}</span>'
                if entry.get("note") else "")
        return (f'<tr><td><b>{html.escape(entry["name"])}</b>{note}</td>'
                + "".join(cells) + "</tr>")

    mont_rows = "".join(
        f'<tr><td>{html.escape(x["label"])}</td><td>{x["channels"]}</td>'
        f'<td>{x["sfreq"]} Hz</td><td>{x["minutes"]} min</td></tr>' for x in montages)

    return f'''<p class="doc-lede">How long each card takes, by montage size. Measured,
not estimated, on one machine, so treat these as ratios rather than promises about
your own hardware.</p>

<div class="callout"><div><b>{html.escape(m["cpu"])}</b>, {m["ram_gb"]} GB RAM,
  {html.escape(m["os"])}, Python {html.escape(m["python"])}.
  {html.escape(m["note"])}</div></div>

<h2 id="montages" {H2}>The test recordings</h2>
<table class="spec">
  <tr><th>Montage</th><th>Channels</th><th>Sampling rate</th><th>Duration</th></tr>
  {mont_rows}
</table>

<h2 id="cards" {H2}>Per card</h2>
<table class="spec">
  <tr><th>Card</th>{head}</tr>
  {"".join(row(c) for c in d["cards"])}
</table>

<h2 id="pipelines" {H2}>Complete pipelines</h2>
<table class="spec">
  <tr><th>Pipeline</th>{head}</tr>
  {"".join(row(p) for p in d["pipelines"])}
</table>

<h2 id="reading" {H2}>Reading these numbers</h2>
<p {P}>Almost everything scales linearly with channels times samples. Doubling the
channel count roughly doubles the time, and so does doubling the sampling rate.
The exception is the time-frequency decomposition, where the output is trials
times channels times frequencies times samples: reducing the number of frequency
bins buys back time and memory faster than anything else you can change.</p>
<p {P}>If a run is taking longer than these numbers suggest, the usual cause is
memory pressure rather than computation. See
<a class="link" href="/docs/errors/SS-E060/">SS-E060</a>.</p>
'''


def formats_page():
    d = load("formats.json")
    levels = d["levels"]

    def badge(v):
        return f'<span class="fmt-{v}">{html.escape(levels.get(v, v)).split(",")[0]}</span>'

    rows = "".join(
        f'<tr><td><b>{html.escape(f["name"])}</b><br />'
        f'<code style="font-size:11px">{html.escape(f["ext"])}</code></td>'
        f'<td class="small">{html.escape(f["vendor"])}</td>'
        f'<td>{badge(f["read"])}</td><td>{badge(f["write"])}</td>'
        f'<td class="small muted">{html.escape(f["since"]) if f.get("since") else "-"}</td>'
        f'<td class="small">{html.escape(f["note"])}</td></tr>'
        for f in d["formats"])

    legend = "".join(f'<tr><td>{badge(k)}</td><td class="small">{html.escape(v)}</td></tr>'
                     for k, v in levels.items())

    return f'''<p class="doc-lede">What Signal Studio can open and write, stated plainly,
including what it cannot.</p>

<table class="spec">
  <tr><th>Format</th><th>Vendor</th><th>Read</th><th>Write</th><th>Since</th><th>Notes</th></tr>
  {rows}
</table>

<h2 id="legend" {H2}>What the levels mean</h2>
<table class="spec">{legend}</table>

<h2 id="missing" {H2}>If your format is missing</h2>
<p {P}>Two routes. Convert to FIF or EDF with MNE-Python, which reads more formats
than any single application does. Or write a loader card: a reader is one of the
simplest cards to write, and publishing it means the next person with the same
recorder does not have to.</p>
<p {P}>Requests are welcome on the <a class="link" href="/roadmap/">roadmap</a>. A
request that comes with a file we are allowed to keep for testing moves much
faster than one that does not, because a reader written against a specification
alone is a reader nobody has verified.</p>
'''


def datasets_page():
    d = load("datasets.json")
    cards = "".join(f'''<div class="ds-card">
  <div class="ds-head">
    <div>
      <h3>{html.escape(x["name"])}</h3>
      <div class="ds-meta">{x["channels"]} ch / {x["sfreq"]} Hz / {x["minutes"]} min /
        {html.escape(x["format"])} / {x["size_mb"]} MB</div>
    </div>
    <span class="ds-licence">{html.escape(x["licence"])}</span>
  </div>
  <p>{html.escape(x["summary"])}</p>
  <p class="small muted">{html.escape(x["note"])}</p>
  <div class="ds-foot">
    <a class="btn btn-primary" style="border-radius:3px"
       href="/api/files/datasets/{html.escape(x["id"])}.zip" download>Download</a>
    <a class="btn btn-secondary" style="border-radius:3px"
       href="/docs/{html.escape(x["recipe"])}/">Follow the recipe</a>
    {f'<a class="link small" href="{html.escape(x["source_url"])}" rel="noopener">Original source</a>' if x.get("source_url") else f'<span class="small muted">{html.escape(x["source"])}</span>'}
  </div>
</div>''' for x in d["datasets"])

    return f'''<p class="doc-lede">{html.escape(d["note"])}</p>

<div class="beta-notice">
  <h4>Before you download</h4>
  <p>These are real recordings from real people, redistributed under the licence
    shown on each one. Keep the licence with the data if you pass it on, and cite
    the original source rather than us if you publish anything based on it.</p>
</div>

{cards}

<h2 id="using" {H2}>Using one</h2>
<p {P}>Unzip it anywhere, then <b>File / Import</b> in Signal Studio. Each dataset
is the input to a recipe in the cookbook, so you can follow along rather than
guessing what to do with it.</p>
'''


def roadmap_page():
    d = load("roadmap.json")
    cols = []
    for c in d["columns"]:
        items = [i for i in d["items"] if i["column"] == c["id"]]
        body = "".join(f'''<div class="rm-item">
  <div class="rm-id">{html.escape(i["id"])} / {html.escape(i["area"])}</div>
  <h4>{html.escape(i["title"])}</h4>
  <p>{html.escape(i.get("detail", ""))}</p>
  {f'<div class="rm-ver">shipped in {html.escape(i["version"])}</div>' if i.get("version") else ""}
</div>''' for i in items) or '<div class="small muted" style="padding:10px">Nothing here.</div>'
        cols.append(f'''<div class="rm-col">
  <div class="rm-col-head"><h3>{html.escape(c["title"])}</h3>
    <span class="rm-n">{len(items)}</span></div>
  <p class="small muted">{html.escape(c["note"])}</p>
  {body}
</div>''')

    return f'''<p class="doc-lede">What is being worked on, what is decided, and what is
still an open question. Updated {html.escape(d["updated"])}.</p>

<div class="callout"><div>{html.escape(d["policy"])}</div></div>

<div class="rm-board">{"".join(cols)}</div>

<h2 id="proposing" {H2}>Proposing something</h2>
<p {P}>Anything in <b>Considering</b> is genuinely undecided, and an argument
changes it. What helps:</p>
<ul style="max-width:72ch;color:var(--ink-2);line-height:1.68;margin:0 0 18px 20px">
  <li><b>The problem, not the feature.</b> "I cannot open Micromed files from our
    clinical system" is actionable. "Add Micromed support" is the same request with
    the useful part removed.</li>
  <li><b>What you do today instead.</b> If there is a workaround, that tells us how
    much the gap actually costs.</li>
  <li><b>How many people it affects.</b> One lab with a real need beats a hundred
    people who would find it neat.</li>
  <li><b>What you can contribute.</b> A test file, a reference implementation, or
    the willingness to test a build moves things faster than anything else.</li>
</ul>
<div class="hero-cta-row">
  <a class="btn btn-primary" href="/community/" style="border-radius:3px">Propose on the forum</a>
  <a class="btn btn-secondary" href="https://github.com/NeuraCrypt/signalstudio-releases/issues" rel="noopener" style="border-radius:3px">Open an issue</a>
</div>

<h2 id="not-here" {H2}>What is deliberately not on this list</h2>
<p {P}>Dates. This is a small project, and a date on a roadmap is a promise made
with information nobody has. Items move when something is done, and the changelog
records when it happened.</p>
'''


PAGES = [
    ("validation/index.html", "Validation dashboard",
     "Every card, its reference, its agreement and when it last ran. Generated by CI.",
     validation_page),
    ("benchmarks/index.html", "Benchmarks",
     "Execution time per card by montage size, measured on standard recordings.",
     benchmarks_page),
    ("formats/index.html", "Supported formats",
     "What Signal Studio reads and writes: BIDS, EDF, BrainVision, Nihon Kohden, Blackrock, Natus and more.",
     formats_page),
    ("datasets/index.html", "Example datasets",
     "Small, openly licensed recordings so you can try Signal Studio without your own data.",
     datasets_page),
    ("roadmap/index.html", "Roadmap",
     "What is in progress, decided, and still open. Plus how to propose something.",
     roadmap_page),
]


def main():
    for path, title, desc, fn in PAGES:
        body = f'''<div class="page-head"><div class="wrap">
  <p class="crumbs"><a href="/">Signal Studio</a> / <a href="/docs/">Docs</a> / {html.escape(title)}</p>
  <h1>{html.escape(title)}</h1>
  <p class="lede">{html.escape(desc)}</p>
</div></div>
<div class="pub-shell">
{fn()}
  <div data-thread="page/{path.split("/")[0]}"></div>
</div>'''
        build(path, title, desc, body,
              css=("marketplace", "science"), js=("discussion", "auth"), active="/docs/")
        print("wrote", path)

    # The validation JSON is served as-is, so anyone can check the table.
    (ROOT / "api").mkdir(exist_ok=True)
    (ROOT / "api" / "validation.json").write_text(
        (DATA / "validation.json").read_text(encoding="utf-8"), encoding="utf-8")
    print("wrote api/validation.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())

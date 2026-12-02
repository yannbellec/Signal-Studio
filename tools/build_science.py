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


def sci(x):
    """Relative difference as a reader expects it: 0, or 3.2e-07."""
    return "0" if x == 0 else f"{x:.1e}"


def machine_line(m):
    cpu = m.get("cpu") or m.get("cpu_vendor") or "unknown CPU"
    return (f'<b>{html.escape(cpu)}</b> ({html.escape(m.get("device") or "")}), '
            f'{m.get("physical_cpus", "?")} cores, {m.get("ram_gb", "?")} GB RAM, {html.escape(m.get("os", ""))}')


def recording_title(rec):
    if rec["kind"] == "recording":
        return html.escape(rec["source"]["name"])
    return f'Simulated 10-20 cap ({rec["channels"]} channels)'


def recording_line(rec):
    base = (f'{rec["channels"]} channels, {rec["sfreq"]:g} Hz, {rec["seconds"]:.0f} s, '
            f'mains {rec["line_freq"]:g} Hz'
            + (f', {html.escape(rec["excluded"])} marked bad' if rec.get("excluded") else ""))
    if rec["kind"] != "recording":
        return (base + '. Generated inside the application: broadband noise, a 1/f drift, 10 and 20 Hz '
                'rhythms, 50 Hz mains with its 100 Hz harmonic and a slow offset, with a fixed seed.')
    src = rec["source"]
    link = f'<a class="link" href="{html.escape(src["url"])}" rel="noopener">{html.escape(src["dataset"])}</a>'
    doi = (f', doi <a class="link" href="https://doi.org/{html.escape(src["doi"])}" rel="noopener">'
           f'{html.escape(src["doi"])}</a>') if src.get("doi") else ""
    return (f'{base}. From {link}{doi}, licence {html.escape(src.get("licence", "?"))}, '
            f'read with MNE-Python {html.escape(src.get("mne_version", "?"))} and passed to both engines '
            f'unchanged (no resampling, no filtering).')


def mne_function(case):
    call = case.get("mne_call") or {}
    return call.get("function", "-") if isinstance(call, dict) else "-"


def suite_section(t):
    if not t:
        return ""
    rows = []
    for x in t["self_checks"]:
        st = x["status"]
        cls = "pass" if st == "pass" else "fail"
        note = f' ({html.escape(x["reason"])})' if x.get("reason") else ""
        rows.append(f'<tr><td><code style="font-size:11px">{html.escape(x["name"])}</code></td>'
                    f'<td>{html.escape(x["checks"])}</td><td><span class="val-dot {cls}"></span>{html.escape(st)}{note}</td></tr>')
    for x in t["catch2"]:
        cls = "pass" if x["status"] == "pass" else "fail"
        rows.append(f'<tr><td><code style="font-size:11px">{html.escape(x["name"])}</code></td>'
                    f'<td>Catch2 unit tests, {x["test_cases"]} test cases.</td>'
                    f'<td><span class="val-dot {cls}"></span>{html.escape(x["status"])}</td></tr>')
    v = t["vitest"]
    vcls = "pass" if not v["failed"] else "fail"
    failed = "".join(f'<br /><span class="small muted">failed: {html.escape(f["file"])}</span>' for f in v["failed"])
    rows.append(f'<tr><td><code style="font-size:11px">ui (Vitest)</code></td>'
                f'<td>Unit tests of the interface code.{failed}</td>'
                f'<td><span class="val-dot {vcls}"></span>{v["passed"]} of {v["tests"]} pass</td></tr>')
    return f'''<h2 id="tests" {H2}>Every other automated test</h2>
<p {P}>Run {when(t["generated_at"])} on {html.escape(t["machine"]["os"])} ({html.escape(t["machine"]["arch"])}),
source commit <code>{html.escape(t["git_commit"][:12])}</code>. A self check passes when its program exits
with code 0. Tests that need a file or a plugin that is not part of the repository are listed as not run,
never as passed.</p>
<div class="pane" style="border:1px solid var(--line);border-radius:var(--r-md);overflow:hidden;margin:16px 0 24px">
<table class="spec" style="border:0;border-radius:0">
  <tr><th>Test</th><th>What it checks</th><th>Result</th></tr>
  {"".join(rows)}
</table>
</div>'''


# ====================================================================
def validation_page():
    d = load("validation.json")
    cases = [c for r in d["runs"] for c in r["cases"]]
    passed = sum(1 for c in cases if c["pass"])
    failed = len(cases) - passed
    ok = failed == 0

    tables = []
    for r in d["runs"]:
        rec = r["recording"]
        rows = []
        for c in r["cases"]:
            cls = "pass" if c["pass"] else "fail"
            status = "pass" if c["pass"] else html.escape(c["verdict"])
            rows.append(
                f'<tr><td><b>{html.escape(c["label"])}</b></td>'
                f'<td><code style="font-size:11px">{html.escape(mne_function(c))}</code></td>'
                f'<td class="metric">{sci(c["rel_err"])}</td>'
                f'<td class="metric">{c["correlation"]:.7f}</td>'
                f'<td class="metric">{sci(c["tolerance"])}</td>'
                f'<td><span class="val-dot {cls}"></span>{status}</td></tr>')
        tables.append(
            f'<h2 {H2}>{recording_title(rec)}</h2>\n'
            f'<p {P}>{recording_line(rec)} Run {when(r["generated_at"])}, Signal Studio '
            f'{html.escape(r["app_version"])}.</p>\n'
            '<div class="pane" style="border:1px solid var(--line);border-radius:var(--r-md);'
            'overflow:hidden;margin:16px 0 24px">\n<table class="spec" style="border:0;border-radius:0">\n'
            '  <tr><th>Card and setting</th><th>MNE-Python call</th><th>Max relative difference</th>'
            '<th>Correlation</th><th>Tolerance</th><th>Status</th></tr>\n  '
            + "".join(rows) + '\n</table>\n</div>')

    replay = "\n".join(html.escape(x) for x in d["replay"])
    head = ("Every case agrees with MNE-Python within its tolerance." if ok
            else f"{failed} case(s) disagree with MNE-Python.")
    return f'''<div class="val-banner {"ok" if ok else "bad"}">
  <div class="val-big">{passed}/{len(cases)}</div>
  <div>
    <b>{head}</b>
    <div class="small">Last run {when(d["generated_at"])} on Signal Studio
      {html.escape(d["app_version"])}. Harness: <code>{html.escape(d["harness"])}</code>.</div>
  </div>
  <a class="btn btn-secondary" href="/api/validation.json" style="margin-left:auto;border-radius:3px">Raw JSON</a>
</div>

<p {P}>Signal Studio has two engines for the same cards: its own C++ code, and
MNE-Python, which ships inside the application at a fixed version. For each case
below, the harness runs the card twice with exactly the same settings on exactly
the same data, once with each engine, and compares the two outputs sample by
sample on every channel. The MNE side calls the MNE function named in the table;
nothing is reimplemented on that side.</p>

<p {P}>The numbers on this page are copied from the harness report by a script,
not typed. Machine: {machine_line(d["machine"])}.</p>

{"".join(tables)}

<h2 id="reports" {H2}>Full reports</h2>
<p {P}>Every comparison above, with the exact MNE call, every measure, the time of
each engine and a figure of both outputs, is in an open access PDF. A second PDF
lists every other automated test of the application with its complete output,
including the ones that fail or do not run. Both may be copied freely.</p>
<ul style="max-width:72ch;line-height:1.9;margin:0 0 14px 18px">
  <li><a class="link" href="/validation/reports/signal-studio-{html.escape(d["app_version"])}-engine-parity.pdf">Engine parity report, Signal Studio {html.escape(d["app_version"])} (PDF)</a></li>
  <li><a class="link" href="/validation/reports/signal-studio-{html.escape(d["app_version"])}-test-suite.pdf">Automated test suite report, Signal Studio {html.escape(d["app_version"])} (PDF)</a></li>
</ul>

{suite_section(d.get("test_suite"))}

<h2 id="how" {H2}>How to read the columns</h2>
<p {P}><b>Max relative difference</b> is the largest absolute difference between
the two outputs, on any channel and any sample, divided by the largest absolute
value of the C++ output. The first and last 2 seconds are left out, because the
two engines pad the edges of the recording differently by design.</p>
<p {P}><b>Correlation</b> is the Pearson correlation between the two outputs over
all channels. <b>Tolerance</b> is the largest relative difference accepted:
1e-4 when both engines compute the same arithmetic (only float32 against float64
rounding can differ), 2e-2 for FIR filters, where the two kernels are designed
from the same specification and can differ by a tap. A case also fails if MNE did
not run, or if the card left the signal unchanged.</p>

<h2 id="not" {H2}>What this does not tell you</h2>
<p {P}>Agreement with MNE-Python means the C++ engine computes what MNE computes
with the same settings. It does not mean the card is the right choice for your
data, that the parameters you picked are sensible, or that MNE itself is beyond
question. Those remain your judgement.</p>
<p {P}>It covers the cards that have both engines: filters, notch, re-referencing
and current source density. Epoching, rejection, time-frequency, statistics and
models are not in this table yet. Cards published by other people are not run
through this harness.</p>

<h2 id="replay" {H2}>Replaying it yourself</h2>
<p {P}>The harness is built into the application, so it checks the code you
installed. The first command downloads the PhysioNet recording through MNE and
writes it for the harness; the next two run the comparison on it and on the
simulated cap; the last two run every other automated test and write the two PDF
reports.</p>
<div class="code-block"><div class="code-head"><div class="code-head-left"><span>terminal</span></div></div>
<pre class="code-body" style="margin:0">{replay}</pre></div>
'''


def benchmarks_page():
    d = load("benchmarks.json")
    recs = d["recordings"]
    head = "".join(f'<th>{recording_title(r)}<br /><span class="small muted">C++ / MNE</span></th>'
                   for r in recs)

    def row(entry):
        cells = []
        for i in range(len(recs)):
            a, b = entry["cpp_ms"].get(str(i)), entry["mne_ms"].get(str(i))
            if a is None:
                cells.append('<td class="small muted">-</td>')
            else:
                cells.append(f'<td class="metric">{a:.1f} ms / {b / 1000:.2f} s</td>')
        return f'<tr><td><b>{html.escape(entry["label"])}</b></td>' + "".join(cells) + "</tr>"

    rec_rows = "".join(
        f'<tr><td>{recording_title(r)}</td><td>{r["channels"]}</td>'
        f'<td>{r["sfreq"]:g} Hz</td><td>{r["seconds"]:.0f} s</td></tr>' for r in recs)

    return f'''<p class="doc-lede">How long each card takes with each engine, measured
on one machine during the validation run. Treat them as ratios rather than
promises about your own hardware.</p>

<div class="callout"><div>{machine_line(d["machine"])}. Signal Studio
  {html.escape(d["app_version"])}, measured {when(d["generated_at"])}. Wall clock,
  one run per card, no GPU.</div></div>

<h2 id="recordings" {H2}>The recordings</h2>
<table class="spec">
  <tr><th>Recording</th><th>Channels</th><th>Sampling rate</th><th>Duration</th></tr>
  {rec_rows}
</table>

<h2 id="cards" {H2}>Per card</h2>
<table class="spec">
  <tr><th>Card and setting</th>{head}</tr>
  {"".join(row(c) for c in d["cases"])}
</table>

<p {P}>The same numbers, case by case and with the outputs of both engines, are in the
<a class="link" href="/validation/reports/signal-studio-{html.escape(d["app_version"])}-engine-parity.pdf">engine parity report (PDF)</a>.</p>

<h2 id="reading" {H2}>Reading these numbers</h2>
<p {P}>The C++ time is the card itself. The MNE time includes starting the
bundled Python process and importing MNE for that card, which is most of it: the
very first MNE card of a session is slower again, because Python fills its caches.
This is why the C++ engine is the default and MNE is offered as a cross-check.</p>
<p {P}>Filters, notch and re-referencing scale linearly with channels times
samples: doubling either roughly doubles the C++ time. If a run takes much longer
than these numbers suggest, the usual cause is memory pressure rather than
computation. See <a class="link" href="/docs/errors/SS-E060/">SS-E060</a>.</p>
'''


# ====================================================================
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

    def card(x):
        doi = (f' / doi <a class="link" href="https://doi.org/{html.escape(x["doi"])}" rel="noopener">'
               f'{html.escape(x["doi"])}</a>') if x.get("doi") else ""
        return f'''<div class="ds-card">
  <div class="ds-head">
    <div>
      <h3>{html.escape(x["name"])}</h3>
      <div class="ds-meta">{x["channels"]} ch / {x["sfreq"]} Hz / {html.escape(x["format"])} /
        {html.escape(x["source"])}{doi}</div>
    </div>
    <span class="ds-licence">{html.escape(x["licence"])}</span>
  </div>
  <p>{html.escape(x["summary"])}</p>
  <p class="small muted">{html.escape(x["note"])}</p>
  <div class="ds-foot">
    <a class="btn btn-primary" style="border-radius:3px" href="{html.escape(x["download_url"])}" rel="noopener">Download one file</a>
    <a class="btn btn-secondary" style="border-radius:3px"
       href="/docs/{html.escape(x["recipe"])}/">Follow the recipe</a>
    <a class="link small" href="{html.escape(x["source_url"])}" rel="noopener">Whole dataset</a>
    <span class="small muted">{html.escape(x["file_label"])}</span>
  </div>
</div>'''

    cards = "".join(card(x) for x in d["datasets"])
    return f'''<p class="doc-lede">{html.escape(d["note"])}</p>

<div class="beta-notice">
  <h4>Before you download</h4>
  <p>These are real recordings from real people, published by their authors under
    the licence shown on each one. Keep the licence with the data if you pass it on,
    and cite the dataset with its DOI, not us, if you publish anything based on it.</p>
</div>

{cards}

<h2 id="using" {H2}>Using one</h2>
<p {P}>Save the file anywhere, then <b>File / Import</b> in Signal Studio. Each
dataset is the input to a recipe in the cookbook, so you can follow along rather
than guessing what to do with it.</p>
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
     "Each card run by the C++ engine and by MNE-Python on the same data, and how far apart they are.",
     validation_page),
    ("benchmarks/index.html", "Benchmarks",
     "Execution time per card, C++ engine and MNE engine, measured during the validation run.",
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


HOME_CASES = ["Band Pass 8-13 Hz FIR", "Low Pass 40 Hz FIR zero-phase", "High Pass 1 Hz FIR zero-phase",
              "Notch 60 Hz x1 BUT zero-phase", "CAR", "CSD spherical spline"]


def home_rows():
    """The small table on the home page: six cases of the real recording, read from the report."""
    d = load("validation.json")
    run = next((r for r in d["runs"] if r["recording"]["kind"] == "recording"), d["runs"][0])
    by = {c["label"]: c for c in run["cases"]}
    rows = ['          <div class="hm-val-row hm-val-head" role="row"><span role="columnheader">Card</span>'
            '<span role="columnheader">MNE-Python call</span><span role="columnheader">Max relative difference</span></div>']
    for label in HOME_CASES:
        c = by.get(label)
        if c is None:
            continue
        cls = "hm-ok" if c["pass"] else ""
        rows.append(f'          <div class="hm-val-row" role="row"><span role="cell">{html.escape(label)}</span>'
                    f'<span role="cell" class="mono">{html.escape(mne_function(c))}</span>'
                    f'<span role="cell" class="mono {cls}">{sci(c["rel_err"])}</span></div>')
    return "\n".join(rows)


def write_home():
    p = ROOT / "index.html"
    s = p.read_text(encoding="utf-8")
    a, b = "<!-- validation:home:start", "<!-- validation:home:end -->"
    i = s.index(a)
    i = s.index("-->", i) + 3
    j = s.index(b)
    p.write_text(s[:i] + "\n" + home_rows() + "\n          " + s[j:], encoding="utf-8")
    print("wrote index.html (validation table)")


def main():
    write_home()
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

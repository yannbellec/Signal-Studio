#!/usr/bin/env python3
"""
Builds the changelog page from the GitHub releases, marking semantic
version steps and breaking changes.

A release body may carry a line starting with `BREAKING:`, those are
lifted out and shown in their own box, because a breaking change buried
in a bullet list is a breaking change nobody read.
"""
import html
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from make_page import build  # noqa: E402

H2 = 'style="font-size:26px;font-weight:400;margin:44px 0 14px;letter-spacing:-0.02em"'
P = 'style="max-width:72ch;color:var(--ink-2);line-height:1.68;margin-bottom:14px"'


def main():
    body = f'''<div class="page-head"><div class="wrap">
  <p class="crumbs"><a href="/">Signal Studio</a> / <a href="/download/">Download</a> / Changelog</p>
  <h1>Changelog</h1>
  <p class="lede">Every release, read live from GitHub.
    Nothing here is retyped, so it cannot disagree with what is actually published.</p>
</div></div>
<div class="pub-shell">

  <div id="clList"><div class="mk-loading">Loading releases...</div></div>

  <h2 id="versioning" {H2}>How versions are numbered</h2>
  <p {P}>Semantic versioning, in the usual three parts.</p>
  <table class="spec">
    <tr><th>Part</th><th>Changes when</th><th>What it means for you</th></tr>
    <tr><td><span class="cl-semver major">major</span></td>
      <td>Something breaks on purpose</td>
      <td>A pipeline saved before may need adjusting. The release notes say exactly what and how.</td></tr>
    <tr><td><span class="cl-semver minor">minor</span></td>
      <td>Something is added</td>
      <td>Everything that worked keeps working. New cards or parameters appear.</td></tr>
    <tr><td><span class="cl-semver patch">patch</span></td>
      <td>Something is fixed</td>
      <td>Nothing changes except that a bug is gone.</td></tr>
  </table>

  <h2 id="promise" {H2}>The compatibility promise</h2>
  <p {P}>From 1.0 onward: a pipeline saved on any 1.x version opens on any later
    1.x version. Card parameters may be added, never removed or renamed within a
    major version. A card that has to change incompatibly gets a new identifier,
    and the old one is marked deprecated with its replacement linked.</p>
  <p {P}>Before 1.0, during the beta, that promise does not hold yet. The pipeline
    file format is still moving. Record the version you ran and archive your
    pipeline file next to your data. See the
    <a class="link" href="/docs/migration/">migration guides</a>.</p>

  <h2 id="breaking" {H2}>Breaking changes</h2>
  <p {P}>When a release breaks something, the note starts with
    <code>BREAKING:</code> and it is lifted into its own box above the rest of the
    notes, both here and in the update banner inside the application. A breaking
    change buried in a bullet list is a breaking change nobody read.</p>

  <div data-thread="page/changelog"></div>
</div>'''
    build("changelog/index.html", "Changelog",
          "Every Signal Studio release, its version step, and any breaking change.",
          body, css=("marketplace", "science"), js=("changelog", "discussion", "auth"), active="/download/")
    print("wrote changelog/index.html")
    return 0


if __name__ == "__main__":
    sys.exit(main())

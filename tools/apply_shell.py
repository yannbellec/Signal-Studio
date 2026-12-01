#!/usr/bin/env python3
"""
Propagate the shared shell to every page.

This is a static site with no build step, so the head, the menu
bar and the status bar exist as literal markup in thirteen
files. Keeping them in step by hand is how a site ends up with a
favicon on one page and not the others, which is exactly where
this one was: 0 of 13 pages had an icon, 0 had social tags and
1 had a meta description.

The script rewrites, per page:
  - the <head>: fonts, stylesheets, icons, canonical, Open Graph
  - the menu bar, including the active item
  - the status bar, appended before </body>

Page-specific <title> and description come from the PAGES table
below. Anything else in the body is left untouched.

    python3 tools/apply_shell.py           # rewrite in place
    python3 tools/apply_shell.py --check   # report only, exit 1 on drift
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SITE = "https://eeg.studio"

# path -> (nav key, <title>, meta description)
PAGES = {
    "index.html": (
        "", "Signal Studio — a node workspace for EEG, sEEG and iEEG",
        "Signal Studio is a desktop workspace for neural recordings. Every processing step "
        "is a card you can open, adjust and inspect, and each one is checked against an "
        "independent reference implementation."),
    "download/index.html": (
        "/download/", "Download Signal Studio",
        "Installers for macOS and Windows, published as GitHub releases with checksums. "
        "The application checks the same feed for updates."),
    "docs/index.html": (
        "/docs/", "Documentation — Signal Studio",
        "How cards, workflows and models fit together, how to author a card, and how "
        "each built-in card is validated against a reference implementation."),
    "software/index.html": (
        "/software/", "The interface — Signal Studio",
        "The builder canvas, the gears view inside a single card, and the visualizer that "
        "produces publication figures."),
    "cards/index.html": (
        "/cards/", "Cards — Signal Studio",
        "The catalogue of processing cards: filters, artefact removal, time-frequency "
        "decomposition, statistics and machine learning."),
    "workflows/index.html": (
        "/workflows/", "Workflows — Signal Studio",
        "Complete node graphs for real analyses. Download one, open it, point it at your "
        "own recording."),
    "extensions/index.html": (
        "/extensions/", "Extensions — Signal Studio",
        "Cards written by other people: specialised filters, custom classifiers, file "
        "formats and paradigm-specific views."),
    "instruments/index.html": (
        "/instruments/", "Instruments — Signal Studio",
        "Faceplates and skins for cards. Purely visual: they change how a card looks, "
        "never what it computes."),
    "community/index.html": (
        "/community/", "Community — Signal Studio",
        "Questions, pipelines and answers from people using Signal Studio on their own "
        "recordings."),
    "changelog/index.html": (
        "/changelog/", "Changelog — Signal Studio",
        "What changed in each release, and what is being worked on next."),
    "faq/index.html": (
        "/faq/", "FAQ — Signal Studio",
        "Licensing, privacy, supported formats, and how Signal Studio sits next to MNE "
        "and EEGLAB."),
    "publications/index.html": (
        "/publications/", "Publications — Signal Studio",
        "Published analyses rebuilt as card pipelines, with the datasets they were run on."),
    "account/index.html": (
        "", "Your account — Signal Studio",
        "Your published cards, workflows and models."),
}

NAV_ITEMS = [
    ("/download/", "Download"),
    ("/extensions/", "Marketplace"),
    ("/docs/", "Docs"),
    ("/cards/", "Cards"),
    ("/workflows/", "Workflows"),
    ("/instruments/", "Instruments"),
    ("/community/", "Community"),
]

CSS = ["tokens", "nav", "base", "hero", "sections", "utilities", "auth"]

GITHUB_ICON = (
    '<svg viewBox="0 0 24 24" fill="currentColor" aria-hidden="true"><path d="M12 1.27a11 11 0 0 0-3.48 '
    '21.46c.55.1.75-.24.75-.53v-1.85c-3.06.67-3.7-1.48-3.7-1.48-.5-1.27-1.23-1.6-1.23-1.6-1-.69.08-.67.08-.67 '
    '1.11.08 1.7 1.14 1.7 1.14.98 1.68 2.58 1.2 3.22.92.1-.72.39-1.2.7-1.48-2.44-.28-5.02-1.22-5.02-5.44 '
    '0-1.2.43-2.18 1.13-2.95-.11-.28-.49-1.4.11-2.92 0 0 .93-.3 3.05 1.13a10.4 10.4 0 0 1 5.56 0c2.12-1.43 '
    '3.05-1.13 3.05-1.13.6 1.52.22 2.64.11 2.92.7.77 1.13 1.75 1.13 2.95 0 4.23-2.58 5.16-5.03 5.43.4.34.76 '
    '1.02.76 2.06v3.04c0 .3.2.64.76.53A11 11 0 0 0 12 1.27"/></svg>'
)


def head_html(path, title, description, extra_css):
    canonical = SITE + "/" + (path.replace("index.html", "") if path != "index.html" else "")
    canonical = canonical.rstrip("/") + "/" if path != "index.html" else SITE + "/"
    links = "\n".join(
        f'<link rel="stylesheet" href="/assets/css/{name}.css" />' for name in CSS + extra_css
    )
    return f'''<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>{title}</title>
<meta name="description" content="{description}" />
<link rel="canonical" href="{canonical}" />

<link rel="icon" href="/assets/img/favicon.ico" sizes="any" />
<link rel="icon" type="image/png" sizes="32x32" href="/assets/img/favicon-32.png" />
<link rel="icon" type="image/png" sizes="16x16" href="/assets/img/favicon-16.png" />
<link rel="apple-touch-icon" href="/assets/img/apple-touch-icon.png" />
<meta name="theme-color" content="#23407e" />

<meta property="og:type" content="website" />
<meta property="og:site_name" content="Signal Studio" />
<meta property="og:title" content="{title}" />
<meta property="og:description" content="{description}" />
<meta property="og:url" content="{canonical}" />
<meta property="og:image" content="{SITE}/assets/img/og.png" />
<meta property="og:image:width" content="1200" />
<meta property="og:image:height" content="630" />
<meta name="twitter:card" content="summary_large_image" />

<link rel="preconnect" href="https://fonts.googleapis.com" />
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin />
<link href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;500;600&family=IBM+Plex+Sans:wght@400;500;600&display=swap" rel="stylesheet" />

{links}

<script defer crossorigin="anonymous"
  src="https://clerk.eeg.studio/npm/@clerk/ui@1/dist/ui.browser.js"></script>
<script defer crossorigin="anonymous"
  data-clerk-publishable-key="pk_live_Y2xlcmsuZWVnLnN0dWRpbyQ"
  src="https://clerk.eeg.studio/npm/@clerk/clerk-js@6/dist/clerk.browser.js"></script>
<link rel="stylesheet" href="/assets/css/carbon.css" />
'''


def nav_html(active):
    items = "\n".join(
        f'      <li><a href="{href}"{" class=\"active\"" if href == active else ""}>{label}</a></li>'
        for href, label in NAV_ITEMS
    )
    return f'''<nav class="topnav">
  <div class="nav-inner">
    <a href="/" class="brand" aria-label="Signal Studio, home">
      <img class="brand-img" src="/assets/img/logo.png" width="26" height="26" alt="" />
      <span><b>signal&nbsp;studio</b> <span class="v" data-app-version>0.9.2</span></span>
    </a>
    <ul class="nav-links">
{items}
    </ul>
    <div class="nav-right">
      <a class="icon-link" title="Source on GitHub" href="https://github.com/NeuraCrypt/signalstudio" rel="noopener">
        {GITHUB_ICON}
      </a>
      <a class="btn btn-secondary" href="#" data-open-auth>Sign in</a>
      <a class="btn btn-primary" href="/download/">Download</a>
    </div>
  </div>
</nav>'''


STATUSBAR = '''<div class="statusbar" role="status" aria-label="Site status">
  <a class="sb-item" href="/download/"><b data-release-version>0.9.2</b></a>
  <span class="sb-item sb-hide-sm" data-platform-label>detecting platform&hellip;</span>
  <span class="sb-spacer"></span>
  <a class="sb-item" href="/community/" data-catalog-status>
    <span class="sb-dot"></span> catalog
  </a>
  <a class="sb-item sb-hide-sm" href="/docs/#validation">validated vs MNE</a>
</div>'''

SHELL_SCRIPTS = '''<script src="/assets/js/releases.js"></script>
<script src="/assets/js/status.js"></script>'''


def rewrite(path: pathlib.Path, rel: str, check: bool):
    src = path.read_text(encoding="utf-8")
    original = src

    nav_key, title, description = PAGES[rel]

    extra = []
    if "catalog.css" in src:
        extra.append("catalog")
    if "publications.css" in src:
        extra.append("publications")

    # --- head ---
    src = re.sub(r"(?s)<head>.*?</head>",
                 "<head>\n" + head_html(rel, title, description, extra) + "</head>",
                 src, count=1)

    # --- menu bar ---
    src = re.sub(r'(?s)<nav class="topnav">.*?</nav>', nav_html(nav_key), src, count=1)

    # --- skip link, once ---
    if "skip-link" not in src:
        src = src.replace("<body>", '<body>\n\n<a class="skip-link" href="#main">Skip to content</a>', 1)

    # --- status bar + shell scripts, once, before </body> ---
    if 'class="statusbar"' not in src:
        src = src.replace("</body>", STATUSBAR + "\n\n" + SHELL_SCRIPTS + "\n</body>", 1)
    elif "releases.js" not in src:
        src = src.replace("</body>", SHELL_SCRIPTS + "\n</body>", 1)

    if src == original:
        return False
    if not check:
        path.write_text(src, encoding="utf-8")
    return True


def main():
    # Replaced by tools/apply_mockup.py (header and footer of the mockup).
    # This script would rewrite the <head> without the mockup.css sheet.
    print("superseded: use python3 tools/apply_mockup.py"); return 0
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()

    changed = []
    for rel in PAGES:
        p = ROOT / rel
        if not p.exists():
            print(f"missing: {rel}", file=sys.stderr)
            continue
        if rewrite(p, rel, args.check):
            changed.append(rel)

    if args.check:
        if changed:
            print("out of step with the shell:")
            for c in changed:
                print("  " + c)
            return 1
        print("every page is in step")
        return 0

    for c in changed:
        print("updated " + c)
    print(f"{len(changed)} page(s) updated")
    return 0


if __name__ == "__main__":
    sys.exit(main())

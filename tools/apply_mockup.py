#!/usr/bin/env python3
"""
Stamp the Carbon mockup header and footer on every page.

The mockup (artifact 93oYM6KJzTgLCwFzt9HdGS) has one header and one
footer. The site had five variants of each, plus a beta bar above the
menu. This script replaces all of them with the mockup markup, keeps
every link the old versions had, and marks the current section.

It also rewrites tools/doc_shell.html, the template of the generated
pages, so a rebuild produces the same header.

    python3 tools/apply_mockup.py           # rewrite in place
    python3 tools/apply_mockup.py --check   # report only, exit 1 on drift
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

# Same icons as the mockup (Carbon 16px glyphs).
I_SEARCH = ('<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M6.8 1.5a5.3 5.3 0 0 1 4.2 8.5l3.6 3.6-1 1-3.6-3.6A5.3 '
            '5.3 0 1 1 6.8 1.5zm0 1.4a3.9 3.9 0 1 0 0 7.8 3.9 3.9 0 0 0 0-7.8z" fill="currentColor"/></svg>')
I_DOWN = ('<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M7.3 1h1.4v8.6l3-3 1 1L8 12.3 3.3 7.6l1-1 3 3zM2 '
          '13.6h12V15H2z" fill="currentColor"/></svg>')
I_USER = ('<svg viewBox="0 0 16 16" aria-hidden="true"><path d="M8 2a3 3 0 1 1 0 6 3 3 0 0 1 0-6zm0 1.3a1.7 1.7 0 1 0 '
          '0 3.4 1.7 1.7 0 0 0 0-3.4zM3 14c0-2.8 2.2-4.7 5-4.7s5 1.9 5 4.7h-1.3c0-2-1.6-3.4-3.7-3.4S4.3 12 4.3 14z" '
          'fill="currentColor"/></svg>')
I_GH = ('<svg viewBox="0 0 24 24" aria-hidden="true"><path fill="currentColor" d="M12 1.27a11 11 0 0 0-3.48 21.46c.55.1.75-.24.75-.53v-1.85c-3.06.67-3.7-1.48-3.7-1.48-.5-1.27-1.23-1.6-1.23-1.6-1-.69.08-.67.08-.67 '
        '1.11.08 1.7 1.14 1.7 1.14.98 1.68 2.58 1.2 3.22.92.1-.72.39-1.2.7-1.48-2.44-.28-5.02-1.22-5.02-5.44 '
        '0-1.2.43-2.18 1.13-2.95-.11-.28-.49-1.4.11-2.92 0 0 .93-.3 3.05 1.13a10.4 10.4 0 0 1 5.56 0c2.12-1.43 '
        '3.05-1.13 3.05-1.13.6 1.52.22 2.64.11 2.92.7.77 1.13 1.75 1.13 2.95 0 4.23-2.58 5.16-5.03 5.43.4.34.76 '
        '1.02.76 2.06v3.04c0 .3.2.64.76.53A11 11 0 0 0 12 1.27"/></svg>')

# The four mockup tabs first, then the site's other sections. On a
# narrow screen the extra ones fold into the drawer (mobile-nav.js).
TABS = [
    ("/", "Overview"),
    ("/download/", "Download"),
    ("/extensions/", "Marketplace"),
    ("/docs/", "Docs"),
    ("/cards/", "Cards"),
    ("/workflows/", "Workflows"),
    ("/instruments/", "Instruments"),
    ("/community/", "Community"),
]

# Which tab is "current" for a page, by path prefix. Longest match wins.
SECTIONS = {
    "/download/": "/download/", "/beta/": "/download/", "/changelog/": "/download/",
    "/extensions/": "/extensions/", "/publish/": "/extensions/", "/publisher/": "/extensions/",
    "/org/": "/extensions/",
    "/docs/": "/docs/", "/sdk/": "/docs/", "/validation/": "/docs/", "/benchmarks/": "/docs/",
    "/formats/": "/docs/", "/datasets/": "/docs/", "/roadmap/": "/docs/", "/api/docs/": "/docs/", "/cite/": "/docs/",
    "/cards/": "/cards/", "/gears/": "/cards/", "/workflows/": "/workflows/", "/instruments/": "/instruments/",
    "/community/": "/community/",
}

GITHUB = "https://github.com/yannbellec/Signal-Studio"


def header(active):
    tabs = "\n".join(
        f'      <a href="{h}"{" class=\"active\" aria-current=\"page\"" if h == active else ""}>{l}</a>'
        for h, l in TABS)
    return f'''<header class="site-header">
  <nav class="hdr-inner" aria-label="Main">
    <a class="brand" href="/" aria-label="Signal Studio, home"><img src="/assets/img/logo.png" alt="" width="24" height="24"><span>Signal Studio</span></a>
    <div class="tabs">
{tabs}
    </div>
    <div class="hdr-right">
      <label class="search"><span class="sr">Search</span>{I_SEARCH}<input type="search" placeholder="Search docs and cards" data-palette-input autocomplete="off"></label>
      <a class="icon-btn" href="{GITHUB}" rel="noopener" aria-label="GitHub" title="GitHub">{I_GH}</a>
      <a class="icon-btn" href="#" data-open-auth aria-label="Sign in" title="Sign in">{I_USER}</a>
      <a class="btn btn-primary btn-sm" href="/download/">{I_DOWN}<span>Download</span></a>
    </div>
  </nav>
</header>'''


FOOTER = '''<footer class="site-footer"><div class="wrap foot">
  <div class="foot-brand"><img src="/assets/img/logo.png" alt="" width="20" height="20"><span>Signal Studio</span><p class="muted">The visual workspace for neural data.</p></div>
  <div><p class="side-label">Product</p><a href="/download/">Download</a><a href="/beta/">Beta</a><a href="/changelog/">Changelog</a><a href="/roadmap/">Roadmap</a><a href="/software/">The interface</a><a href="/download/archive/">Version archive</a><a href="/download/packages/">Packages and Docker</a><a href="/faq/">FAQ</a></div>
  <div><p class="side-label">Learn</p><a href="/docs/">Docs</a><a href="/docs/card-reference/">Card reference</a><a href="/validation/">Validation</a><a href="/cite/">Cite</a><a href="/sdk/">SDK reference</a><a href="/api/docs/">API docs</a><a href="/benchmarks/">Benchmarks</a><a href="/formats/">Formats</a><a href="/datasets/">Example datasets</a><a href="/publications/">Publications</a></div>
  <div><p class="side-label">Community</p><a href="/extensions/">Marketplace</a><a href="/community/">Forum</a><a href="https://github.com/NeuraCrypt/signalstudio-releases/releases" rel="noopener">GitHub</a><a href="/conduct/">Code of conduct</a><a href="/cards/">Cards</a><a href="/workflows/">Workflows</a><a href="/instruments/">Instruments</a><a href="/publish/">Publish</a><a href="https://discord.gg/ck29uvFtm" rel="noopener">Discord</a><a href="https://www.youtube.com/channel/UCVYQ4SoRJ9chwuNLHlfpEvA" rel="noopener">YouTube</a><a href="/about/">About</a><a href="/press/">Press kit</a><a href="/api/feed.xml">RSS feed</a></div>
  <div><p class="side-label">Legal</p><a href="/privacy/">Privacy</a><a href="/terms/">Terms</a><a href="/accessibility/">Accessibility</a><a href="/security/">Security</a><a href="/data-location/">Data location</a><a href="/gdpr/">GDPR</a><a href="/status/">Status</a></div>
</div><div class="wrap foot-legal muted">&copy; 2026 NeuraCrypt &middot; Open science, no ads, no trackers &middot; eeg.studio</div></footer>'''

CSS_LINK = '<link rel="stylesheet" href="/assets/css/mockup.css">'


def active_for(rel):
    url = "/" + rel.replace("\\", "/")
    url = re.sub(r"index\.html$", "", url)
    if url == "/":
        return "/"
    best = ""
    for prefix in SECTIONS:
        if url.startswith(prefix) and len(prefix) > len(best):
            best = prefix
    return SECTIONS.get(best, "")


def rewrite(src, active):
    out = src
    # beta bar: its link now lives in the footer and the drawer
    out = re.sub(r'(?s)\s*<div class="beta-bar">.*?</div>\n?', "\n", out, count=1)
    out = out.replace('<body class="has-beta-bar">', "<body>")
    out = re.sub(r'(<body class="[^"]*?)\s*has-beta-bar', r"\1", out)
    # old menu bar, or a header this script wrote before
    new_header = header(active)
    out, n = re.subn(r'(?s)<!-- =+ NAV =+ -->\s*', "", out)
    out, n = re.subn(r'(?s)<nav class="topnav[^"]*">.*?\n</nav>', new_header, out, count=1)
    if not n:
        out = re.sub(r'(?s)<header class="site-header">.*?</header>', new_header, out, count=1)
    out = re.sub(r'(?s)<footer class="site-footer">.*?</footer>', FOOTER, out, count=1)
    # the mockup stylesheet, loaded last so it wins
    out = out.replace('<link rel="stylesheet" href="/assets/css/mockup.css" />', CSS_LINK)
    if CSS_LINK not in out and "</head>" in out:
        out = out.replace("</head>", CSS_LINK + "\n</head>", 1)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    changed = []
    files = [p for p in ROOT.rglob("*.html")
             if not {"node_modules", "tests", ".git"} & set(p.parts)]
    for p in files:
        rel = p.relative_to(ROOT).as_posix()
        if rel == "docs/_source.html":
            continue
        src = p.read_text(encoding="utf-8")
        if "site-footer" not in src and "topnav" not in src and "site-header" not in src:
            continue
        # doc_shell.html is the template of /docs/: make_page.py moves the
        # "active" mark to the right tab for the other generated pages.
        active = "/docs/" if rel == "tools/doc_shell.html" else active_for(rel)
        out = rewrite(src, active)
        if out != src:
            changed.append(rel)
            if not args.check:
                p.write_text(out, encoding="utf-8")
    if args.check:
        if changed:
            print("out of step with the mockup shell:\n  " + "\n  ".join(changed))
            return 1
        print("every page has the mockup shell")
        return 0
    print(f"{len(changed)} page(s) updated")
    return 0


if __name__ == "__main__":
    sys.exit(main())

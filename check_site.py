#!/usr/bin/env python3
"""Checks that every internal link and every asset resolves to a real file."""
import re, pathlib, sys


API_PREFIX = "/api/"


# Pages whose hash selects a tab in JS rather than a document
# anchor. Looking for a matching id would make no sense.
TAB_HASH = ("/account/", "/extensions/", "/admin/")


def is_tab_hash(page_url: str) -> bool:
    return any(page_url.startswith(t) for t in TAB_HASH)


def is_api(url: str) -> bool:
    """Routes served by functions/, not by a file on disk."""
    return url.startswith(API_PREFIX)


def strip_comments(html):
    """A link in an HTML comment is not a link. Screenshot
    slots carry a commented <img> pointing to a file not yet uploaded:
    that is intended, and it must not fail the check."""
    return re.sub(r"<!--.*?-->", "", html, flags=re.S)

ROOT = pathlib.Path(".")
pages = [p for p in sorted(ROOT.rglob("*.html"))
         if "_source" not in p.name and "doc_shell" not in p.name
         and "node_modules" not in p.parts
         and "_data" not in p.parts]  # docs/_data/create: example files, not site pages

REF = re.compile(r'(?:href|src)="(/[^"#]*)(#[^"]*)?"')
ANCHOR = re.compile(r'href="(/[^"#]*)?(#[a-zA-Z0-9_-]+)"')

errors, checked = [], 0

def resolve(url: str) -> pathlib.Path | None:
    if is_api(url):
        return None
    url = url.split("?", 1)[0]  # cache-busting query (?v=3) is not part of the file path
    p = (ROOT / url.lstrip("/"))
    if url.endswith("/"):
        p = p / "index.html"
    if p.exists():
        return p
    return None

# --- 1. internal links and assets -------------------------------------------
for page in pages:
    html = strip_comments(page.read_text(encoding="utf-8"))
    rel = page.relative_to(ROOT)
    for m in REF.finditer(html):
        url = m.group(1)
        if not url or url.startswith("//") or is_api(url):
            continue
        checked += 1
        if resolve(url) is None:
            errors.append(f"[LIEN MORT]   {rel} -> {url}")

# --- 2. anchors: does the target exist in the page it points to? ----------------
for page in pages:
    html = strip_comments(page.read_text(encoding="utf-8"))
    rel = page.relative_to(ROOT)
    ids = set(re.findall(r'id="([a-zA-Z0-9_-]+)"', html))
    for m in ANCHOR.finditer(html):
        target_page, frag = m.group(1), m.group(2)[1:]
        if frag in ("", "#"):
            continue
        checked += 1
        if target_page:
            tp = resolve(target_page)
            if tp is None:
                continue  # already reported
            tids = set(re.findall(r'id="([a-zA-Z0-9_-]+)"',
                                  strip_comments(tp.read_text(encoding="utf-8"))))
            if frag not in tids:
                if is_tab_hash(target_page):
                    continue
                errors.append(f"[ANCRE MORTE] {rel} -> {target_page}#{frag}")
        else:
            if frag not in ids:
                errors.append(f"[ANCRE MORTE] {rel} -> #{frag}")

# --- 3. CSS present --------------------------------------------------------
css_needed = {"tokens.css", "nav.css", "base.css", "hero.css",
              "sections.css", "utilities.css", "auth.css"}
css_have = {p.name for p in (ROOT / "assets/css").glob("*.css")}
if css_needed - css_have:
    errors.append(f"[CSS MANQUANT] {css_needed - css_have}")

# --- 4. every page loads the 7 stylesheets ------------------------------
for page in pages:
    html = strip_comments(page.read_text(encoding="utf-8"))
    miss = [c for c in css_needed if f"/assets/css/{c}" not in html]
    if miss:
        errors.append(f"[CSS NON LIE] {page.relative_to(ROOT)} -> {sorted(miss)}")

# --- rapport ----------------------------------------------------------------
print(f"pages   : {len(pages)}")
print(f"refs    : {checked} checked")
if errors:
    print(f"\n❌ {len(errors)} problem(s):")
    for e in errors:
        print("  " + e)
    sys.exit(1)
print("\n✅ everything resolves: no dead link, no broken anchor, CSS linked everywhere")

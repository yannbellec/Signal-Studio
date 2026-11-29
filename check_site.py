#!/usr/bin/env python3
"""Vérifie que chaque lien interne et chaque asset résout vers un fichier réel."""
import re, pathlib, sys


API_PREFIX = "/api/"


# Pages dont le hash selectionne un onglet en JS plutot qu'une ancre
# de document. Chercher un id correspondant n'aurait pas de sens.
TAB_HASH = ("/account/", "/extensions/", "/admin/")


def is_tab_hash(page_url: str) -> bool:
    return any(page_url.startswith(t) for t in TAB_HASH)


def is_api(url: str) -> bool:
    """Routes servies par functions/, pas par un fichier sur le disque."""
    return url.startswith(API_PREFIX)


def strip_comments(html):
    """Un lien dans un commentaire HTML n'est pas un lien. Les emplacements
    captures portent un <img> commente vers un fichier pas encore depose :
    c'est voulu, et ca ne doit pas faire echouer la verification."""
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

# --- 1. liens et assets internes -------------------------------------------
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

# --- 2. ancres : la cible existe-t-elle dans la page visée ? ----------------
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
                continue  # déjà signalé
            tids = set(re.findall(r'id="([a-zA-Z0-9_-]+)"',
                                  strip_comments(tp.read_text(encoding="utf-8"))))
            if frag not in tids:
                if is_tab_hash(target_page):
                    continue
                errors.append(f"[ANCRE MORTE] {rel} -> {target_page}#{frag}")
        else:
            if frag not in ids:
                errors.append(f"[ANCRE MORTE] {rel} -> #{frag}")

# --- 3. CSS présents --------------------------------------------------------
css_needed = {"tokens.css", "nav.css", "base.css", "hero.css",
              "sections.css", "utilities.css", "auth.css"}
css_have = {p.name for p in (ROOT / "assets/css").glob("*.css")}
if css_needed - css_have:
    errors.append(f"[CSS MANQUANT] {css_needed - css_have}")

# --- 4. chaque page charge bien les 7 feuilles ------------------------------
for page in pages:
    html = strip_comments(page.read_text(encoding="utf-8"))
    miss = [c for c in css_needed if f"/assets/css/{c}" not in html]
    if miss:
        errors.append(f"[CSS NON LIE] {page.relative_to(ROOT)} -> {sorted(miss)}")

# --- rapport ----------------------------------------------------------------
print(f"pages   : {len(pages)}")
print(f"refs    : {checked} vérifiées")
if errors:
    print(f"\n❌ {len(errors)} problème(s) :")
    for e in errors:
        print("  " + e)
    sys.exit(1)
print("\n✅ tout résout : aucun lien mort, aucune ancre cassée, CSS lié partout")

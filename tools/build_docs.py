#!/usr/bin/env python3
"""
Genere la documentation multi-pages a partir de docs/index.html.

L'ancienne doc etait une seule page de 474 lignes avec des ancres.
Le contenu etait bon ; c'est le decoupage qui manquait. Ce script
le coupe en une page par composant, monte le rail de gauche facon
VS Code (groupes repliables + point lumineux), et ecrit la
pagination precedent/suivant.

    python3 tools/build_docs.py

Relancer apres chaque modification de docs/_source.html.
"""

import html
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "docs" / "_source.html"

# ---- l'arborescence de la doc -------------------------------
# (groupe, [(slug, titre, id d'origine dans la page source)])
TREE = [
    ("Prise en main", "start", [
        ("overview",       "Vue d'ensemble",        "overview"),
        ("install",        "Installation",          "install"),
        ("concepts",       "Concepts",              "concepts"),
    ]),
    ("Cards", "cards", [
        ("cards",          "Qu'est-ce qu'une card", "cards"),
        ("card-anatomy",   "Anatomie d'une card",   "card-anatomy"),
        ("card-catalog",   "Catalogue des cards",   "card-types"),
        ("card-authoring", "Ecrire une card",       "card-authoring"),
        ("card-skins",     "Habiller une card",     "card-skins"),
    ]),
    ("Workflows", "workflows", [
        ("workflows",      "Le canvas",             "workflows"),
        ("wf-pipeline",    "Modele de pipeline",    "wf-pipeline"),
        ("wf-exec",        "Execution et cache",    "wf-exec"),
        ("wf-share",       "Sauver et partager",    "wf-share"),
    ]),
    ("Models", "models", [
        ("models",         "La couche modele",      "models"),
        ("model-catalog",  "Catalogue des modeles", "model-catalog"),
        ("model-io",       "Entrees et sorties",    "model-io"),
        ("model-train",    "Amener le sien",        "model-train"),
    ]),
    ("Reference", "reference", [
        ("data-formats",   "Formats de donnees",    "data-formats"),
        ("validation",     "Methode de validation", None),
        ("glossary",       "Glossaire",             "glossary"),
    ]),
]

# Pages ecrites a la main, pas extraites de la source
EXTRA = {
    "validation": ("""<p class="doc-lede">Une card n'est acceptee qu'une fois sa sortie comparee, sur un
enregistrement reel, a une reference calculee separement en Python avec
MNE-Python ou une bibliotheque equivalente. Une card qui se contente de
tourner, ou qui est d'accord avec une version anterieure d'elle-meme,
n'est pas validee.</p>

<h2 id="principe">Le principe</h2>
<p>La reference n'est pas une specification que la card devrait imiter. C'est
l'instrument qui confirme qu'un jeu de parametres donne produit le bon calcul.
Les cards restent entierement reglables ; le controle porte sur les
mathematiques, pas sur un reglage prefere.</p>

<h2 id="resultats">Resultats enregistres</h2>
<table class="spec">
  <tr><th>Card</th><th>Reference</th><th>Jeu de donnees</th><th>Accord</th></tr>
  <tr><td><code>bipolar</code></td><td>mne.set_bipolar_reference</td><td>ds004457 sub-1</td><td>r = 1.00, ecart max 4.7e-9</td></tr>
  <tr><td><code>car</code></td><td>reference moyenne MNE</td><td>P05</td><td>r = 1.00, ecart max 2e-10</td></tr>
  <tr><td><code>low_pass</code></td><td>filtre FIR MNE</td><td>P01</td><td>r = 0.9998</td></tr>
  <tr><td><code>high_pass</code></td><td>filtre FIR MNE</td><td>P01</td><td>r = 0.9963</td></tr>
  <tr><td><code>band_pass</code></td><td>filtre FIR MNE</td><td>P01</td><td>r &asymp; 0.99</td></tr>
  <tr><td><code>crowther</code></td><td>reference de retrait d'artefact</td><td>ds004457 sub-1</td><td>ecart max 1.9e-9</td></tr>
</table>
<div class="callout note reveal"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="9"/><path d="M12 8h.01M11 12h1v4h1"/></svg><div>Ces chiffres viennent du harnais enregistre avec chaque card. Confirme-les contre une execution recente avant de les citer.</div></div>

<h2 id="rejouer">Rejouer le controle</h2>
<p>Le harnais est livre avec le depot. Il recalcule la reference depuis zero
puis compare, canal par canal, avec la sortie de la card. Un desaccord au-dela
de la tolerance fait echouer la card, pas le test.</p>""", "Comment une card est validee, et contre quoi."),
}


def extract_sections(src: str):
    """Coupe la source aux h2/h3 portant un id, et rend {id: (titre, html)}."""
    body = src[src.index('<article'):src.index('</article>')] if '<article' in src else src
    parts = re.split(r'(<h[23] id="[^"]+"[^>]*>.*?</h[23]>)', body, flags=re.S)
    out, cur_id, cur_title, buf = {}, None, None, []
    for chunk in parts:
        m = re.match(r'<h[23] id="([^"]+)"[^>]*>(.*?)</h[23]>', chunk, re.S)
        if m:
            if cur_id:
                out[cur_id] = (cur_title, ''.join(buf).strip())
            cur_id = m.group(1)
            cur_title = re.sub(r'<[^>]+>', '', m.group(2)).strip()
            buf = []
        elif cur_id:
            buf.append(chunk)
    if cur_id:
        out[cur_id] = (cur_title, ''.join(buf).strip())
    return out


def flat_pages():
    seq = []
    for gname, gid, items in TREE:
        for slug, title, srcid in items:
            seq.append((slug, title, srcid, gname))
    return seq


def rail_html(active_slug):
    rows = ['<aside class="doc-rail" id="docRail">',
            '  <div class="doc-rail-search">',
            '    <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="11" cy="11" r="7"/><path d="m21 21-4.3-4.3"/></svg>',
            '    <input type="search" placeholder="Filtrer la doc…" aria-label="Filtrer la documentation" />',
            '  </div>',
            '  <div class="doc-rail-inner">',
            '    <div class="doc-rail-track"></div>',
            '    <div class="doc-rail-dot"></div>']
    for gname, gid, items in TREE:
        rows.append(f'    <div class="doc-group" data-group="{gid}">')
        rows.append(f'      <button class="doc-group-head" type="button" aria-expanded="true">')
        rows.append('        <svg class="chev" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.5"><path d="m6 9 6 6 6-6"/></svg>')
        rows.append(f'        {html.escape(gname)}')
        rows.append('      </button>')
        rows.append('      <div class="doc-group-body">')
        for slug, title, srcid in items:
            cls = ' class="active"' if slug == active_slug else ''
            rows.append(f'        <a href="/docs/{slug}/"{cls}>{html.escape(title)}</a>')
        rows.append('      </div>')
        rows.append('    </div>')
    rows += ['  </div>', '</aside>']
    return '\n'.join(rows)


def toc_html(content):
    heads = re.findall(r'<h2 id="([^"]+)"[^>]*>(.*?)</h2>', content, re.S)
    if not heads:
        return ''
    rows = ['<aside class="doc-toc" id="docToc">', '  <h5>Sur cette page</h5>']
    for hid, htxt in heads:
        rows.append(f'  <a href="#{hid}">{html.escape(re.sub(r"<[^>]+>", "", htxt).strip())}</a>')
    rows.append('</aside>')
    return '\n'.join(rows)


def page_html(slug, title, group, content, prev_p, next_p, shell):
    # La classe .reveal met opacity:0 en attendant un observateur de
    # defilement qui ne tourne que sur les pages d'origine. Dans la doc
    # elle rendait tout le contenu invisible. On la retire : une page de
    # reference n'a pas besoin d'apparaitre en fondu.
    content = re.sub(r'\s*\breveal\b', '', content)
    desc = re.sub(r'<[^>]+>', '', content)[:155].strip().replace('"', "'")
    pager = ['<nav class="doc-pager">']
    if prev_p:
        pager.append(f'  <a href="/docs/{prev_p[0]}/"><div class="dir">&larr; Precedent</div><div class="ttl">{html.escape(prev_p[1])}</div></a>')
    else:
        pager.append('  <span></span>')
    if next_p:
        pager.append(f'  <a class="next" href="/docs/{next_p[0]}/"><div class="dir">Suivant &rarr;</div><div class="ttl">{html.escape(next_p[1])}</div></a>')
    else:
        pager.append('  <span></span>')
    pager.append('</nav>')

    main = f'''<div class="doc-shell">
{rail_html(slug)}
  <main class="doc-main">
    <div class="doc-crumbs"><a href="/docs/">Docs</a> &middot; {html.escape(group)}</div>
    <h1>{html.escape(title)}</h1>
{content}
{chr(10).join(pager)}
    <div data-thread="docs/{slug}"></div>
  </main>
{toc_html(content)}
</div>'''

    return (shell
            .replace('{{TITLE}}', html.escape(title) + ' — Signal Studio Docs')
            .replace('{{DESC}}', desc)
            .replace('{{CANON}}', f'https://eeg.studio/docs/{slug}/')
            .replace('{{BODY}}', main))


def main():
    if not SRC.exists():
        print(f"manque {SRC} — copie docs/index.html dedans d'abord", file=sys.stderr)
        return 1

    src = SRC.read_text(encoding='utf-8')
    sections = extract_sections(src)
    shell = (ROOT / 'tools' / 'doc_shell.html').read_text(encoding='utf-8')

    seq = flat_pages()
    written = 0
    for i, (slug, title, srcid, group) in enumerate(seq):
        if slug in EXTRA:
            content, _ = EXTRA[slug]
        elif srcid and srcid in sections:
            content = sections[srcid][1]
        else:
            print(f'  ! section absente pour {slug} (id={srcid})', file=sys.stderr)
            content = '<p>Cette page reste a ecrire.</p>'

        prev_p = (seq[i-1][0], seq[i-1][1]) if i > 0 else None
        next_p = (seq[i+1][0], seq[i+1][1]) if i < len(seq) - 1 else None

        out = ROOT / 'docs' / slug / 'index.html'
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(page_html(slug, title, group, content, prev_p, next_p, shell), encoding='utf-8')
        written += 1

    print(f'{written} pages de doc ecrites dans docs/')
    return 0


if __name__ == '__main__':
    sys.exit(main())

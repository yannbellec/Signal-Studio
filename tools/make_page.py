#!/usr/bin/env python3
"""Fabrique une page a partir du gabarit commun (nav + pied de page)."""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent

def build(path, title, desc, body, css=(), js=(), active=None):
    shell = (ROOT / 'tools' / 'doc_shell.html').read_text(encoding='utf-8')
    cur = ' class="active" aria-current="page"'
    shell = shell.replace(f'<a href="/docs/"{cur}>Docs</a>', '<a href="/docs/">Docs</a>')
    if active:
        shell = shell.replace(f'<a href="{active}">', f'<a href="{active}"{cur}>', 1)
    extra_css = '\n'.join(f'<link rel="stylesheet" href="/assets/css/{c}.css" />' for c in css)
    # avant la feuille de la maquette, qui doit rester la derniere
    mock = '<link rel="stylesheet" href="/assets/css/mockup.css" />'
    if mock in shell:
        shell = shell.replace(mock, extra_css + '\n' + mock, 1)
    else:
        shell = shell.replace('</head>', extra_css + '\n</head>')
    shell = shell.replace('<script src="/assets/js/docs-nav.js"></script>',
                          '\n'.join(f'<script src="/assets/js/{j}.js"></script>' for j in js))
    canon = 'https://eeg.studio/' + path.replace('index.html', '')
    out = (shell.replace('{{TITLE}}', title).replace('{{DESC}}', desc)
                .replace('{{CANON}}', canon).replace('{{BODY}}', body))
    p = ROOT / path
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(out, encoding='utf-8')
    return p

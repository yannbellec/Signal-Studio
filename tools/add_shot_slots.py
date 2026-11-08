#!/usr/bin/env python3
"""
Put screenshot slots on the main pages (once; it does nothing on a
page that already has them). A slot shows a styled frame until the
image exists at its path, then the image. See assets/js/shots.js and
assets/img/shots/README.md for the list of files.
"""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from icons import icon  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
S = "/assets/img/shots/"


def slot(f, ratio, cap):
    return (f'      <figure class="shot" data-shot="{S}{f}" style="--ratio:{ratio}">'
            f'<figcaption>{cap}</figcaption></figure>')


def band(ico, title, lede, slots, cls="shots-3", alt=False):
    return f'''
<!-- ====================== SCREENSHOTS ====================== -->
<section class="shot-band{' shot-band-alt' if alt else ''}">
  <div class="wrap">
    <div class="shot-band-head"><h2 class="ico-h">{icon(ico)}<span>{title}</span></h2><p>{lede}</p></div>
    <div class="shots {cls}">
{chr(10).join(slot(*s) for s in slots)}
    </div>
  </div>
</section>
'''


PAGES = {
    "index.html": ("<!-- ====================== CODE ====================== -->", band(
        "app", "See it in action", "The canvas, the gears and the plots, as they look on your screen.",
        [("nodes.png", "4/3", "A few connected cards, wired by hand"),
         ("gears.png", "4/3", "The gears tab, with every resolved value visible"),
         ("plots.png", "4/3", "The visualizer showing a finished figure")])),
    "software/index.html": ("<!-- ====================== DETAILED FEATURE PAIRS ====================== -->", band(
        "app", "Inside the interface", "Each part of the window, up close.",
        [("card-rendered.png", "4/3", "One card with its parameter panel open"),
         ("gears-band-pass.png", "4/3", "Gears for Band Pass: auto resolved to 413 taps"),
         ("inspector.png", "4/3", "Click a wire: the signal at that point, live")], alt=True)),
    "download/index.html": ('<div class="cp-band" style="background:var(--bg-soft);padding-top:64px"><div class="cp-wrap">\n  <h2 class="cp-sub" style="margin-top:0">From download to first plot</h2>', band(
        "download", "What you get", "Signal Studio right after the first launch, and the template picker.",
        [("first-launch.png", "16/10", "The Welcome view on first launch"),
         ("templates.png", "16/10", "Choosing a template: ERP CORE, sleep staging, qEEG")], cls="shots-2")),
    "cards/index.html": ("<!-- ====================== FINAL CTA ====================== -->", band(
        "cards", "Cards in the app", "What a published card looks like once installed.",
        [("card-palette.png", "4/3", "The card palette, searched by name"),
         ("card-rendered.png", "4/3", "A card with its parameter panel open"),
         ("card-output.png", "4/3", "The output of a card, opened from its wire")], alt=True)),
    "workflows/index.html": ("<!-- ====================== PUBLISH CTA ====================== -->", band(
        "workflows", "Workflows in the app", "Open a published pipeline, run it on your data, publish yours.",
        [("workflow-canvas.png", "16/10", "A published workflow opened on the canvas"),
         ("workflow-publish.png", "16/10", "Publishing a workflow from inside Signal Studio")], cls="shots-2", alt=True)),
    "extensions/index.html": ("</main>", band(
        "extensions", "Installing from the Marketplace", "Everything here installs from inside the app, in one click.",
        [("extension-install.png", "16/10", "Installing an extension from the palette"),
         ("extension-skin.png", "16/10", "A card skin applied to the canvas")], cls="shots-2", alt=True)),
    "instruments/index.html": ('<!-- ============ LIVE CATALOG: SKIN ============ -->', band(
        "instruments", "Faceplates on the canvas", "A skin changes how a card looks, never what it computes.",
        [("instrument-faceplate.png", "16/10", "A card wearing an instrument faceplate"),
         ("instrument-rack.png", "16/10", "Several skinned cards side by side")], cls="shots-2", alt=True)),
    "publish/index.html": ("</main>", band(
        "publish", "Publishing, step by step", "What the review sees, and what visitors see once it is approved.",
        [("publish-dialog.png", "16/10", "Publishing from inside the app"),
         ("publish-entry.png", "16/10", "The public page of an approved entry")], cls="shots-2", alt=True)),
}

HERO = {  # drawn illustrations that a real capture replaces
    "index.html": '<figure class="hm-frame hm-frame-hero" data-visual="app">',
    "software/index.html": '<figure class="hm-frame" data-visual="app">',
}
PSD = '<figure class="hm-frame" data-visual="psd">'


def main():
    n = 0
    for rel, (anchor, html) in PAGES.items():
        p = ROOT / rel
        s = p.read_text(encoding="utf-8")
        if "shot-band" in s:
            continue
        assert s.count(anchor) >= 1, (rel, anchor)
        s = s.replace(anchor, html + anchor, 1)
        if rel in HERO:
            s = s.replace(HERO[rel], HERO[rel][:-1] + f' data-shot="{S}builder.png" data-alt="The Signal Studio builder canvas">', 1)
        if rel == "index.html":
            s = s.replace(PSD, PSD[:-1] + f' data-shot="{S}band-pass.png" data-alt="The Band Pass card and its spectrum, before and after">', 1)
        if "/assets/js/shots.js" not in s:
            s = s.replace("</body>", '<script src="/assets/js/shots.js"></script>\n</body>', 1)
        p.write_text(s, encoding="utf-8")
        n += 1
    print(f"{n} page(s) given screenshot slots")


if __name__ == "__main__":
    main()

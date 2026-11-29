"""
Section icons, one place for every page.

Line icons on a 24 px grid, 1.5 px stroke, square ends: the same
drawing rules as the Carbon icon set the mockup uses. They take
the colour of the text around them (currentColor).

    from icons import icon
    icon("cards")  ->  '<span class="sec-ico" aria-hidden="true"><svg ...></svg></span>'
"""

_P = {
    # a square with a plus: make your own
    "data": '<ellipse cx="12" cy="5.5" rx="7" ry="2.5"/><path d="M5 5.5v13c0 1.4 3.1 2.5 7 2.5s7-1.1 7-2.5v-13M5 12c0 1.4 3.1 2.5 7 2.5s7-1.1 7-2.5"/>',
    "plots": '<path d="M4 4v16h16"/><path d="M7 15l3-4 3 2 4-6"/>',
    "library": '<rect x="4" y="4" width="4" height="16"/><rect x="10" y="4" width="4" height="16"/><path d="M16.5 5.5l3.5 14"/>',
    "ai": '<rect x="4" y="5" width="16" height="12"/><path d="M8 21l3-4M9 10h.01M15 10h.01M9 13.5c1.6 1 4.4 1 6 0"/>',
    "settings": '<circle cx="12" cy="12" r="3"/><path d="M12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.1 2.1M16.3 16.3l2.1 2.1M5.6 18.4l2.1-2.1M16.3 7.7l2.1-2.1"/>',
    "window": '<rect x="3" y="4" width="18" height="16"/><path d="M3 9h18M8 9v11"/>',
    "create": '<rect x="4" y="4" width="16" height="16"/><path d="M12 8v8M8 12h8"/>',
    # a stack of cards
    "cards": '<rect x="4" y="7" width="13" height="13"/><path d="M7 4h13v13"/>',
    # boxes linked in a chain
    "workflows": '<rect x="2.5" y="4" width="6" height="5"/><rect x="15.5" y="4" width="6" height="5"/>'
                 '<rect x="9" y="15" width="6" height="5"/><path d="M8.5 6.5h7M5.5 9v3.5h6.5V15M18.5 9v3.5H12"/>',
    # puzzle piece
    "extensions": '<path d="M4 8h4a2 2 0 1 1 4 0h4v4a2 2 0 1 1 0 4v4H4v-4a2 2 0 1 0 0-4z"/>',
    # chip with pins
    "instruments": '<rect x="6" y="6" width="12" height="12"/><path d="M9 6V3M12 6V3M15 6V3M9 21v-3M12 21v-3M15 21v-3'
                   'M6 9H3M6 12H3M6 15H3M21 9h-3M21 12h-3M21 15h-3"/><path d="M9 13l1.5-2 1.5 3 1.5-2H15"/>',
    # open book
    "docs": '<path d="M12 6c-2-1.5-5-2-8-1.5v14c3-.5 6 0 8 1.5 2-1.5 5-2 8-1.5v-14c-3-.5-6 0-8 1.5zM12 6v14"/>',
    # arrow up out of a tray
    "publish": '<path d="M12 15V4M7.5 8.5L12 4l4.5 4.5M4 14v6h16v-6"/>',
    # arrow down into a tray
    "download": '<path d="M12 4v11M7.5 10.5L12 15l4.5-4.5M4 14v6h16v-6"/>',
    # waveform through a band
    "filter": '<path d="M2 12h3l2-6 3 12 3-9 2 5 2-2h5"/>',
    # check in a shield
    "validated": '<path d="M12 2.5l8 3v6c0 5-3.4 8.6-8 10-4.6-1.4-8-5-8-10v-6z"/><path d="M8.5 12l2.5 2.5 4.5-5"/>',
    # file handed over
    "share": '<path d="M6 3h8l4 4v14H6z"/><path d="M14 3v4h4M9 13h6M12 10l3 3-3 3"/>',
    # rocket
    "start": '<path d="M14.5 4.5c2.5-1 4.5-1 5-1-.1.6 0 2.5-1 5L13 14l-3-3z"/><path d="M10 11l-3.5-.5L4 13l3.5 1M13 14l.5 3.5L11 20l-1-3.5"/>'
             '<path d="M7 17l-3 3"/><circle cx="15.5" cy="8.5" r="1"/>',
    # neural network
    "models": '<circle cx="5" cy="7" r="1.8"/><circle cx="5" cy="17" r="1.8"/><circle cx="12" cy="5" r="1.8"/>'
              '<circle cx="12" cy="12" r="1.8"/><circle cx="12" cy="19" r="1.8"/><circle cx="19" cy="12" r="1.8"/>'
              '<path d="M6.6 7.8l3.8 3.4M6.6 6.3l3.6-1M6.6 16.2l3.8-3.4M6.6 17.7l3.6 1M13.8 12h3.4M13.6 6l4 4.8M13.6 18l4-4.8"/>',
    # pan with steam (cookbook / recipes)
    "cookbook": '<path d="M3 12h15v3a5 5 0 0 1-5 5H8a5 5 0 0 1-5-5zM18 13h3"/><path d="M8 4c-1 1.5 1 2.5 0 4M12 4c-1 1.5 1 2.5 0 4"/>',
    # list with bullets
    "reference": '<path d="M9 6h11M9 12h11M9 18h11"/><rect x="4" y="5" width="2" height="2"/><rect x="4" y="11" width="2" height="2"/>'
                 '<rect x="4" y="17" width="2" height="2"/>',
    # camera / image frame
    "image": '<rect x="3" y="5" width="18" height="14"/><circle cx="8.5" cy="10" r="1.5"/><path d="M3 17l5-4 4 3 3-2 6 4"/>',
    # people
    "community": '<circle cx="9" cy="8" r="3"/><path d="M3 20c0-3.3 2.7-6 6-6s6 2.7 6 6"/><path d="M16 5.5a3 3 0 0 1 0 5.6M18 14.5c1.8.9 3 2.9 3 5.5"/>',
    # monitor with a graph
    "app": '<rect x="2.5" y="4" width="19" height="13"/><path d="M8 21h8M12 17v4M6 13l3-4 3 2 3-4 3 3"/>',
}


def svg(name, size=24):
    body = _P[name]
    return (f'<svg viewBox="0 0 24 24" width="{size}" height="{size}" fill="none" stroke="currentColor" '
            f'stroke-width="1.5" stroke-linecap="square" stroke-linejoin="miter" aria-hidden="true">{body}</svg>')


def icon(name, cls="sec-ico"):
    return f'<span class="{cls}" aria-hidden="true">{svg(name)}</span>'


NAMES = sorted(_P)

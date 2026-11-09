# gears-app

Source of the `/gears/` page: the 3D folder stack and the gears node editor.

- `src/main.jsx` the stack. Page scroll drives it; a click lays the folder flat.
- `src/Panel.jsx` the gears panel, built on React Flow (`@xyflow/react`).
- `src/layout.js` places the gears with dagre (signal line first).
- `src/Face.jsx` the front of a folder.

Data: `/assets/data/gears.json`, made from the app sources by
`python3 tools/extract_gears.py <app>/Source/Gears`.

Build (writes `/assets/js/gears/gears.js` and `gears.css`, which are committed,
because Cloudflare Pages serves the repo as is):

    cd tools/gears-app && npm ci && npm run build

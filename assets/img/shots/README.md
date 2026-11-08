# Screenshot slots

Every slot on the site is a `<figure data-shot="/assets/img/shots/NAME.png">`.
To fill one, put the image here under that exact name and deploy.
Nothing else to change: the page shows the image as soon as the file
exists, and keeps a styled frame with its caption until then.

Open any page with `?slots` at the end of the address (for example
`https://eeg.studio/?slots`) to see, on each frame, the file it expects.

| File | Page | Ratio | What to capture |
|---|---|---|---|
| `builder.png` | home, The interface | 5:2 | the builder canvas with a pipeline wired up |
| `band-pass.png` | home | 2:1 | the Band Pass card and its spectrum before / after |
| `nodes.png` | home | 4:3 | a close view of a few connected cards |
| `gears.png` | home | 4:3 | the gears tab, with resolved values visible |
| `plots.png` | home | 4:3 | the visualizer showing a finished figure |
| `card-rendered.png` | The interface, Cards | 4:3 | one card with its parameter panel open |
| `gears-band-pass.png` | The interface | 4:3 | gears for Band Pass, e.g. "auto -> 413 taps" |
| `inspector.png` | The interface | 4:3 | a wire clicked, the signal shown at that point |
| `first-launch.png` | Download | 16:10 | the Welcome view on first launch |
| `templates.png` | Download | 16:10 | the template picker |
| `card-palette.png` | Cards | 4:3 | the card palette, searched by name |
| `card-output.png` | Cards | 4:3 | a card's output opened from its wire |
| `workflow-canvas.png` | Workflows | 16:10 | a published workflow opened on the canvas |
| `workflow-publish.png` | Workflows | 16:10 | the publish dialog for a workflow |
| `extension-install.png` | Marketplace | 16:10 | installing an extension from the palette |
| `extension-skin.png` | Marketplace | 16:10 | a card skin applied on the canvas |
| `instrument-faceplate.png` | Instruments | 16:10 | a card wearing an instrument faceplate |
| `instrument-rack.png` | Instruments | 16:10 | several skinned cards side by side |
| `publish-dialog.png` | Publish | 16:10 | publishing from inside the app |
| `publish-entry.png` | Publish | 16:10 | the public page of an approved entry |

At least 1600 px wide (2400 for 16:10 and the home banner). Capture at
a whole-number zoom so the text stays crisp. PNG or a same-named WebP
both work if you change the extension in the page.

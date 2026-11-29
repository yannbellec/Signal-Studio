# Hello World extension

The smallest useful Signal Studio extension. Copy this folder, change it, zip it, import it.

| File | What it is |
|------|------------|
| `extension.json` | The label: id, name, version, the panel, the Python script, the permissions. |
| `panel.html` | The panel you see in the side rail. Plain HTML + JavaScript. |
| `hello.py` | A Python script the panel calls with `signalStudio.call("hello", {...})`. |
| `icon.svg` | The side rail icon (24 x 24). |

Install: zip the folder (or the four files inside it),
then drag the zip onto the Signal Studio window, or use File > Import.

Step-by-step guide: https://eeg.studio/docs/create-first-extension/

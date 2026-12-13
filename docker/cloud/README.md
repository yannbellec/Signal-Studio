# Signal Studio Cloud machine image

One image per flavour, both built from this folder:

| Tag | What it is |
| --- | --- |
| `signalstudio/cloud:cpu` | The app with the CPU build of PyTorch. Used by the CPU machine. |
| `signalstudio/cloud:gpu` | Same, with PyTorch built for CUDA 12.8. Used by every GPU machine. |

The workflow `.github/workflows/cloud-image.yml` builds and pushes both from
the latest Linux `.deb` of `NeuraCrypt/signalstudio-releases`.

## What runs inside

* **Selkies desktop** (from `linuxserver/baseimage-selkies`) on `127.0.0.1:3000`. Never published.
* **nginx** on `8080`, the only published port (`root/etc/nginx/conf.d/ss-guard.conf`).
* **guard** (`agent/guard.py`) checks the link signed by eeg.studio, then gives a 12 hour cookie.
* **agent** (`agent/agent.py`) says hello (billing starts), copies the cloud files into `~/Cloud`,
  reports every 30 seconds, saves changed files every 5 minutes and before stopping, and runs jobs
  through the app's command socket.
* **Signal Studio** starts once the files are in place (`root/defaults/autostart`).

## Environment set by the site when it orders a machine

| Variable | Meaning |
| --- | --- |
| `SS_SESSION_ID` | The session on eeg.studio. |
| `SS_AGENT_TOKEN` | The secret of this machine for `/api/cloud/agent/...`. |
| `SS_CONNECT_SECRET` | The key that signs the links that open the desktop. |
| `SS_API_BASE` | `https://eeg.studio/api/cloud` |
| `SS_MODE` | `desktop`, `browser` or `job`. |
| `SS_WAIT_FOR` | When switching machine: the session that must save first. |

## Tests

    python3 -m unittest discover -s docker/cloud/tests -v

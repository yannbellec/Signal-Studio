# Publishing builds, and updating installed ones

One manifest describes the current build. The site reads it, the
application reads it, and they cannot disagree because there is
only one of it.

```
   a GitHub release, with installers attached
                |
      +---------+----------+
      |                    |
 /api/release/latest   releases.json          (and, from the same data,
 Pages Function        static, in this repo     /api/release/appcast.xml
 cached 5 min          written by CI            for Sparkle/WinSparkle)
      |                    |
      `---------+----------+
                |
     the site        the desktop updater
```

The static file matters: it means the download page is still
correct with the API completely down. That is the failure mode
this whole design is trying to leave behind.

---

## First, a blocker

`github.com/NeuraCrypt/signalstudio` returns **404**, which means
it is private. Release assets on a private repository need an
`Authorization` header to download, and a plain `<a href>` in a
browser cannot send one.

**Create a second, public repository for releases**.
`NeuraCrypt/signalstudio-releases`, holding only the installers
and the manifests. The source stays private. This is the standard
arrangement and `wrangler.toml` already points at that name.

Proxying private assets through a Worker is possible, but it puts
every installer download through your Cloudflare bandwidth and
adds a token that can leak. Not worth it.

---

## Naming assets

The platform is read from the filename. Extension alone is
enough, but include the architecture so the updater can pick
precisely:

```
SignalStudio-0.9.3-windows-x64.msi
SignalStudio-0.9.3-macos-universal.dmg
```

`macos-universal` is served to both `arm64` and `x64` Macs. The
selection order is exact architecture, then universal, then
anything for that platform.

---

## Publishing a release

**Once, at setup:**

```bash
python3 tools/sign_release.py --generate-key
```

Private half -> the `SPARKLE_ED_PRIVATE_KEY` secret on the
releases repository. Public half -> compiled into the application
(see `desktop/updater/README.md`). The private key never touches
a developer machine or the server that serves the files. If the
host is compromised and the key is there too, an attacker can
serve a correctly signed malicious update.

Copy `tools/release-repo-workflows/publish-release.yml` into
`signalstudio-releases/.github/workflows/`.

**Each release:**

1. Build the installers.
2. Draft a GitHub release on the releases repo, tag `v0.9.3`,
   attach the files, publish.
3. The workflow writes `SHA256SUMS`, signs each installer,
   attaches `signatures.json`, and pings this repository.
4. `sync-release-manifest.yml` regenerates `releases.json` and
   commits it. Cloudflare Pages redeploys.

Nothing else is manual. To check before publishing:

```bash
GH_TOKEN=... python3 tools/make_manifest.py \
  --repo NeuraCrypt/signalstudio-releases --out /tmp/r.json
```

---

## What the site does with it

`assets/js/releases.js` loads the manifest, tries the API first
and the static file second, then fills in every element carrying
a data attribute:

| Attribute | Becomes |
|---|---|
| `data-release-version` | the version, in the status bar and headings |
| `data-dl-primary` | the hero button, pointed at the right file |
| `data-dl-platform` | "for macOS", "for Windows" |
| `data-platform="windows\|macos\|linux"` | a download pane |
| `data-asset-meta` | version, architecture, size |
| `data-asset-link` | the direct download link |
| `data-checksums` | the SHA-256 table |

Platform detection uses the user-agent, and for Macs also the
WebGL renderer string, since Apple Silicon reports itself as
Intel in the UA. Getting it wrong is harmless, the universal
build runs either way.

---

## What the application does with it

The application builds with `JUCE_USE_CURL=0` and has no native
HTTP call sites; everything that touches the network is a Python
child process, as `market_search.py` already is. The updater
keeps that boundary.

```
desktop/updater/update_check.py      -> one JSON object on stdout
desktop/updater/update_download.py   -> progress on stderr, result on stdout
```

Ship them beside the existing market scripts. `README.md` in that
folder has the C++ for calling them.

**Two checks before anything runs.** SHA-256 against the manifest,
which catches a truncated download; and an Ed25519 signature
against the key compiled into the application, which catches a
substituted file. The checksum alone would not, whoever can
replace the installer can replace `SHA256SUMS` next to it.

**Four behaviours worth getting right:**

- *Check quietly, ask loudly.* Once at startup, then at most
  daily. Say nothing when the check fails. An "update server
  unreachable" dialog on every launch teaches people to dismiss
  your dialogs.
- *Never update unasked.* Install now, remind me later, skip this
  version, and remember the skip.
- *Close before installing.* An installer cannot replace files
  that are still open. The script starts the installer and
  returns; the app should save and quit.
- *Never interrupt a run.* Hold the banner until the pipeline
  finishes. Losing a two-hour Morse wavelet run to an update
  prompt is not a trade anyone accepts.

---

## Sparkle and WinSparkle, if you prefer

`/api/release/appcast.xml` is generated from the same release
data. Sparkle on macOS and WinSparkle on Windows share the
appcast format and the same Ed25519 signature scheme, with the
public key embedded in the app and a signature on each enclosure
so one feed serves both, and you get native update dialogs.

The Python route is written first because WinSparkle is a DLL
with a C API and Sparkle is a Cocoa framework: taking that path
means two new platform dependencies and two new code paths in a
build that currently has neither. The scripts reuse machinery
that already exists. The appcast is there so the choice stays
open.

---

## Checklist for the first release

- [ ] `signalstudio-releases` created, **public**
- [ ] `python3 tools/sign_release.py --generate-key`
- [ ] private key -> `SPARKLE_ED_PRIVATE_KEY` on the releases repo
- [ ] public key -> the C++ constant
- [ ] `publish-release.yml` copied to the releases repo
- [ ] `SITE_REPO_TOKEN` secret set, so it can ping this repo
- [ ] a release published with a Windows and a macOS asset
- [ ] `curl https://eeg.studio/api/release/latest` returns it
- [ ] `/download/` shows real sizes and checksums
- [ ] `update_check.py --current 0.0.1` reports an update

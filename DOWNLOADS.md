# Downloads and updates

## Channels

Three: **stable**, **beta**, **nightly**. The channel is read from the
tag, not from a list kept by hand, `-nightly`, `-alpha`, `-beta`, `-rc`
in the tag decide it. Publishing to a channel is naming the tag
correctly, which is one fewer thing to forget.

A channel falls back to the more stable one when nothing has been
published to it yet, so switching to nightly on a fresh project shows
the stable build rather than an empty page.

The switcher is on `/download/`. The choice goes in the URL and in
`localStorage`, so someone on beta stays on beta between visits.

Each channel carries a note saying what it means, including that
nightly is unreviewed and should not carry an analysis that matters.

## Checksum table

On `/download/`, under the platform cards. File, size and SHA-256 with a
copy button, plus the commands for macOS, Linux and Windows. A file
without a published hash says so rather than showing a blank.

## Version archive

`/download/archive/` lists every release ever published, filterable by
channel and platform, with its files, its delta patches and a link to
its notes.

**Retention is stated on the page.** Nothing is removed; a release that
turns out to be harmful is marked rather than deleted, because someone
may have cited it and a citation resolving to nothing is worse than one
resolving to a warning. Nightlies are the exception, kept ninety days.

## Release notes

Rendered from GitHub on the download page and the changelog, with lines
starting `BREAKING:` lifted into their own box.

## Package managers

Manifests are written and ready in `packaging/manifests/`:

| File | For |
|---|---|
| `winget.yaml` | winget |
| `signal-studio.rb` | Homebrew cask |
| `chocolatey.nuspec` | Chocolatey |

**All three wait on the same thing: code signing.** Homebrew casks,
winget and Chocolatey all expect a signed binary, and they are right to.
Submitting unsigned would hand users a warning on every install and
every update, which is worse than not being listed. The page says so
rather than listing them as "coming soon" with no reason.

Linux compiles today; packaging and testing across distributions is what
has not been done. Tracked as R-010.

## Docker

`docker/Dockerfile` and pinned `requirements.txt`. The Python engine and
the card library, no desktop application, for cluster runs and batches.

Three choices worth naming:

- **Versions are pinned exactly**, matching what the validation harness
  runs against. A reproduction that resolves "latest" is not a
  reproduction.
- **It runs as a normal user**, not root. A container running as root
  writes root-owned files into your mounted volume, and you find out
  when you try to delete them.
- **Requirements are copied before the code**, so changing a card does
  not rebuild the dependency layer.

The image waits on the Linux build, since both need the same headless
engine packaging.

## Differential updates

A full installer is 486 MB. Most releases change a fraction of it, and
re-downloading everything on a hospital connection is the difference
between updating and not bothering.

**Building patches:** `tools/make_delta.py` uses bsdiff4 between two
installers and writes `SignalStudio-<from>-to-<to>-<platform>.patch`
plus a JSON carrying both SHA-256 values and the saving. It warns if the
patch saves under 30%, where serving the whole installer is simpler. The
release workflow builds them automatically against the previous release.

**Applying them:** `desktop/updater/update_delta.py` asks
`/api/release/delta?from=...&platform=...` and gets either a patch or the
full installer.

The safety order matters, and is why this is more code than it looks:

1. the cached installer's SHA-256 must match `from_sha256`
2. the patch is applied to a temporary file, never in place
3. the result's SHA-256 must match `to_sha256`
4. only then is the signature checked and the installer run

**Any failure at any step falls back to the full download.** A patch
applied to the wrong source produces a corrupt binary *silently* rather
than an error, so every assumption is verified before anything is
executed. A slow update is a nuisance; a corrupt one is a broken
machine.

This requires the machine to have kept the installer it was installed
from. When it has not, the full download happens and nothing is lost
except the saving.

## What still needs you

1. **Code signing** unblocks winget, Homebrew and Chocolatey at once.
2. **Fill the SHA-256 placeholders** in the three manifests from the
   published `SHA256SUMS`, not from a local build.
3. **The Linux build** unblocks both the Linux package and the Docker
   image.
4. **Tag nightlies with `-nightly`** if you want that channel to carry
   anything, since the channel is derived from the tag.

# Updater, wiring it into the application

The application has no native HTTP call sites. It builds with
`JUCE_USE_CURL=0`, and everything that touches the network goes
through a Python child process, the way `market_search.py` and
`market_install.py` already do. The updater follows that same
path, so nothing about the build changes.

## The two scripts

| Script | Runs | Prints |
|---|---|---|
| `update_check.py` | at startup, and from Help -> Check for updates | one JSON object on stdout |
| `update_download.py` | only after the user agrees | progress as JSON lines on stderr, a result object on stdout |

Ship both next to the existing market scripts, in the same
`Resources/scripts/` folder, so they are found by the same
resolver.

## Where the public key lives

`update_download.py` verifies an Ed25519 signature before the
installer is allowed to run. The public key is compiled into the
application; the private key exists only as a GitHub Actions
secret.

Generate the pair once:

```bash
python3 tools/sign_release.py --generate-key
```

Put the private half in the releases repository as the
`SPARKLE_ED_PRIVATE_KEY` secret. Put the public half in the C++
source, next to the version constant:

```cpp
// Update signing key. The matching private key lives only in
// GitHub Actions secrets and never touches a developer machine
// or the server that hosts the downloads.
static constexpr const char* kUpdateEdPublicKey =
    "PASTE_THE_BASE64_PUBLIC_KEY";
```

## Calling it

```cpp
// UpdateChecker.cpp, sketch, matching the existing child-process pattern.

juce::var UpdateChecker::checkNow()
{
    auto script = scriptsDir().getChildFile ("update_check.py");

    juce::StringArray args;
    args.add (pythonExecutable().getFullPathName());
    args.add (script.getFullPathName());
    args.add ("--current");
    args.add (ProjectInfo::versionString);

    juce::ChildProcess proc;
    if (! proc.start (args, juce::ChildProcess::wantStdOut))
        return {};

    // The script answers in well under a second on a good link and
    // gives up on its own after twelve. Fifteen is the outer bound.
    const auto output = proc.readAllProcessOutput();
    proc.waitForProcessToFinish (15000);

    return juce::JSON::parse (output);
}

void UpdateChecker::timerCallback()
{
    const auto result = checkNow();
    if (! result.isObject())
        return;                       // offline: say nothing, try again later

    if (! (bool) result["update"])
        return;                       // already current

    const auto latest = result["latest"].toString();
    if (latest == skippedVersion)     // the user chose "skip this version"
        return;

    showUpdateBanner (latest, result);
}
```

The download step passes what the check returned straight through,
so the checksum and the signature always come from the same feed
entry as the URL:

```cpp
juce::StringArray args;
args.add (pythonExecutable().getFullPathName());
args.add (scriptsDir().getChildFile ("update_download.py").getFullPathName());
args.add ("--url");       args.add (asset["url"].toString());
args.add ("--sha256");    args.add (asset["sha256"].toString());
args.add ("--signature"); args.add (result["signature"].toString());
args.add ("--pubkey");    args.add (kUpdateEdPublicKey);
args.add ("--launch");
```

Read stderr line by line to drive the progress bar; each line is
`{"event":"progress","read":...,"total":...,"pct":...}`.

## Behaviour worth getting right

**Check quietly, ask loudly.** Run the check once at startup, then
at most once a day. Show nothing at all when the check fails.
an "update server unreachable" dialog on every launch is how
people learn to dismiss your dialogs.

**Never update without being asked.** Show a banner naming the
version and linking the release notes. Offer three answers:
install now, remind me later, skip this version. Store the
skipped version so it stays skipped.

**Close before installing.** An installer cannot replace files
the running application still has open. `update_download.py`
starts the installer and returns; the application should save
open work and quit immediately after.

**Never interrupt a run.** If a pipeline is executing, hold the
banner until it finishes. Losing a two-hour Morse wavelet run to
an update prompt is not a trade anyone would accept.

## If you would rather use Sparkle and WinSparkle

The site also publishes an appcast at
`https://eeg.studio/api/release/appcast.xml`, in the format both
frameworks read, signed with the same key. Sparkle on macOS and
WinSparkle on Windows share the appcast format and the Ed25519
signature scheme, so that one feed serves both, and you get the
native update dialogs for free.

The reason the Python route is written first: WinSparkle is a DLL
with a C API and Sparkle is a Cocoa framework, so taking that
path means two new platform dependencies and two new code paths
in a build that currently has neither. The scripts above reuse
machinery that already exists and already works. The appcast is
there so the choice stays open.

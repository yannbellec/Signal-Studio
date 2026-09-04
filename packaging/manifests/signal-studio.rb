# Homebrew cask. Ready to submit once the .dmg is signed and
# notarised: without notarisation, Gatekeeper blocks the app on
# every install and every update, which is a worse experience than
# downloading it by hand.
cask "signal-studio" do
  version "0.9.0"
  sha256 "PUT_THE_PUBLISHED_SHA256_HERE"

  url "https://github.com/NeuraCrypt/signalstudio-releases/releases/download/v#{version}/SignalStudio-#{version}-macos-universal.dmg",
      verified: "github.com/NeuraCrypt/signalstudio-releases/"
  name "Signal Studio"
  desc "Node-based workspace for EEG, sEEG and iEEG"
  homepage "https://eeg.studio/"

  livecheck do
    url :url
    strategy :github_latest
  end

  depends_on macos: ">= :monterey"

  app "Signal Studio.app"

  # Everything the application writes, so `brew uninstall --zap`
  # actually leaves the machine clean.
  zap trash: [
    "~/Library/Application Support/Signal Studio",
    "~/Library/Preferences/studio.eeg.SignalStudio.plist",
    "~/Library/Saved Application State/studio.eeg.SignalStudio.savedState",
    "~/Library/Caches/studio.eeg.SignalStudio",
  ]
end

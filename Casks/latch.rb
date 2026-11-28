# Homebrew cask template for Latch.
# The Release workflow fills in the version and SHA-256 checksums and updates
# both `Casks/latch.rb` in this repository (usable directly as a tap) and
# `benwbooth/homebrew-tap` when configured.
cask "latch" do
  arch arm: "arm64", intel: "x86_64"

  version "0.1.2"
  sha256 arm:   "05ce6f24bfbbf0d694987b4d55909a969f89b6f0c9bae6e72e9809cdc7c3f3a1",
         intel: "028c02734bc8c9e70db2262d70fce4878606eee0c6175c564da16879c0d3b0b8"

  url "https://github.com/benwbooth/latch/releases/download/v0.1.2/Latch-#{version}-macos-#{arch}.dmg"
  name "Latch"
  desc "KeePass-compatible password manager with safe two-way cloud sync, browser autofill, and Auto-Type"
  homepage "https://github.com/benwbooth/latch"

  depends_on macos: ">= :ventura"

  app "Latch.app"
  binary "#{appdir}/Latch.app/Contents/MacOS/latch"
  binary "#{appdir}/Latch.app/Contents/MacOS/latch-cli"
  binary "#{appdir}/Latch.app/Contents/MacOS/latch-proxy"

  # Ad-hoc signed (not notarized by Apple): clear quarantine so macOS opens it cleanly.
  postflight do
    system_command "/usr/bin/xattr",
                   args: ["-dr", "com.apple.quarantine", "#{appdir}/Latch.app"]
  end

  zap trash: [
    "~/Library/Application Support/latch",
    "~/Library/Caches/latch",
    "~/Library/Preferences/io.github.benwbooth.Latch.plist",
  ]
end

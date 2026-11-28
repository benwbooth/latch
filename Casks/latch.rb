# Homebrew cask template for Latch.
# The Release workflow fills in the version and SHA-256 checksums and updates
# both `Casks/latch.rb` in this repository (usable directly as a tap) and
# `benwbooth/homebrew-tap` when configured.
cask "latch" do
  arch arm: "arm64", intel: "x86_64"

  version "0.1.1"
  sha256 arm:   "1be340c64ccd672830bf17f7edb889f867ae680a5d96ac03546ee6a1d03d83fc",
         intel: "10e54858f2cdf1b4f0f4107b5bd96365ccf5097ba099b31645fae5a6e831f249"

  url "https://github.com/benwbooth/latch/releases/download/v0.1.1/Latch-#{version}-macos-#{arch}.dmg"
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

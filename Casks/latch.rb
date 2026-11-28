# Homebrew cask template for Latch.
# The Release workflow fills in the version and SHA-256 checksums and updates
# both `Casks/latch.rb` in this repository (usable directly as a tap) and
# `benwbooth/homebrew-tap` when configured.
cask "latch" do
  arch arm: "arm64", intel: "x86_64"

  version "0.1.0"
  sha256 arm:   "707f414bd8676103c3942d32054ee2cea2f3fc2782be35fea706c4a69482635c",
         intel: "f641ac7bf92861ec2900d39af6d187ebf3675fadac4d965bef7df8af7a114a06"

  url "https://github.com/benwbooth/latch/releases/download/v0.1.0/Latch-#{version}-macos-#{arch}.dmg"
  name "Latch"
  desc "KeePass-compatible password manager with safe two-way cloud sync, browser autofill, and Auto-Type"
  homepage "https://github.com/benwbooth/latch"

  depends_on macos: ">= :ventura"

  app "Latch.app"
  binary "#{appdir}/Latch.app/Contents/MacOS/latch"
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

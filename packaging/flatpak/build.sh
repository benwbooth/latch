#!/bin/sh
# Runs inside flatpak-builder (see io.github.benwbooth.Latch.yml).
set -eu

export QMAKE="$(command -v qmake6 || command -v qmake)"
echo "Qt $("$QMAKE" -query QT_VERSION)"

cargo build --release --locked -p latch -p latch-proxy -p latch-cli

install -Dm755 target/release/latch /app/bin/latch
install -Dm755 target/release/latch-cli /app/bin/latch-cli
install -Dm755 target/release/latch-proxy /app/bin/latch-proxy
install -Dm644 packaging/linux/io.github.benwbooth.Latch.desktop /app/share/applications/io.github.benwbooth.Latch.desktop
install -Dm644 packaging/linux/io.github.benwbooth.Latch.metainfo.xml /app/share/metainfo/io.github.benwbooth.Latch.metainfo.xml
install -Dm644 icons/latch.svg /app/share/icons/hicolor/scalable/apps/io.github.benwbooth.Latch.svg
install -Dm644 packaging/icons/latch-512.png /app/share/icons/hicolor/512x512/apps/io.github.benwbooth.Latch.png
for f in icons/tray/*.svg; do
    install -Dm644 "$f" "/app/share/icons/hicolor/scalable/status/$(basename "$f")"
done
mkdir -p /app/share/latch/extension
cp -r extension/background.js extension/content.js extension/popup.* extension/options.* extension/install.html extension/manifest.json extension/icons extension/vendor /app/share/latch/extension/
if [ -d extension/dist ]; then
    cp -r extension/dist /app/share/latch/extension/
fi

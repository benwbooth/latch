#!/usr/bin/env python3
"""Build loadable Chromium and Firefox extension directories; no npm required."""
import json
from pathlib import Path
import shutil

root = Path(__file__).resolve().parent
FILES = (
    "background.js",
    "content.js",
    "popup.js",
    "popup.css",
    "popup.html",
    "options.js",
    "options.css",
    "options.html",
)

for browser in ("chromium", "firefox"):
    out = root / "dist" / browser
    if out.exists():
        shutil.rmtree(out)
    out.mkdir(parents=True)
    for filename in FILES:
        shutil.copy2(root / filename, out / filename)
    for directory in ("icons", "vendor"):
        shutil.copytree(root / directory, out / directory)
    manifest = json.loads((root / "manifest.json").read_text())
    if browser == "firefox":
        manifest.pop("key", None)
        # Firefox uses webRequestBlocking rather than Chrome's webRequestAuthProvider
        manifest["permissions"] = [
            "webRequestBlocking" if p == "webRequestAuthProvider" else p
            for p in manifest.get("permissions", [])
        ]
        manifest["background"] = {"scripts": ["vendor/nacl.min.js", "background.js"]}
        manifest["browser_specific_settings"] = {
            "gecko": {
                "id": "latch-browser@benwbooth.github.io",
                "strict_min_version": "109.0",
            }
        }
    (out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(out)

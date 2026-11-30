#!/bin/bash
# Makes a Latch.app built against Homebrew's Qt self-contained, after
# macdeployqt. The Rust build puts /opt/homebrew/lib first in the binaries'
# rpath, so without this the app loads Homebrew's Qt next to the bundled copy
# and aborts at start ("could not load the Qt platform plugin"). Every
# reference to a bundled library goes through @rpath instead, and each
# executable gets an rpath to the app's Frameworks. Release CI uses aqt's Qt
# and doesn't need it; it's for building on a Mac with Homebrew Qt.
#
#   packaging/macos/fix-bundle.sh dist/Latch.app
set -euo pipefail

app=$1
frameworks="$app/Contents/Frameworks"

# The bundled name of a library: "QtCore.framework/Versions/A/QtCore" or "libfoo.dylib".
bundled() {
    case $1 in
        *.framework/*) echo "${1##*/lib/}" | sed -E 's|^.*/([^/]+\.framework/)|\1|' ;;
        *) basename "$1" ;;
    esac
}

find "$app" -type f | while read -r file; do
    file "$file" | grep -q 'Mach-O' || continue
    changes=()
    while read -r dep; do
        case $dep in
            @executable_path/../Frameworks/*) to="@rpath/${dep#@executable_path/../Frameworks/}" ;;
            /opt/homebrew/* | /usr/local/*)
                to="@rpath/$(bundled "$dep")"
                [ -e "$frameworks/${to#@rpath/}" ] || { echo "Not bundled: $dep (in $file)" >&2; exit 1; } ;;
            *) continue ;;
        esac
        changes+=(-change "$dep" "$to")
    done < <(otool -L "$file" | tail -n +2 | awk '{print $1}')
    # Search paths on the build machine (the Rust build puts /opt/homebrew/lib
    # first, so the app would load Homebrew's Qt wherever it's installed).
    while read -r path; do
        changes+=(-delete_rpath "$path")
    done < <(otool -l "$file" | grep -A2 LC_RPATH | awk '$1 == "path" && $2 ~ /^\// {print $2}')
    # A library's own name (only used when linking, but kept tidy)
    id=$(otool -D "$file" | tail -n +2)
    case $id in
        /opt/homebrew/* | /usr/local/* | @executable_path/*) changes+=(-id "@rpath/$(bundled "$id")") ;;
    esac
    if [ ${#changes[@]} -gt 0 ]; then
        install_name_tool "${changes[@]}" "$file" 2>/dev/null
    fi
done

add_rpath() {
    otool -l "$1" | grep -A2 LC_RPATH | grep -q "path $2 " || install_name_tool -add_rpath "$2" "$1" 2>/dev/null
}
# latch-cli and latch-proxy don't link Qt.
add_rpath "$app/Contents/MacOS/latch" "@executable_path/../Frameworks"

# Nothing may still come from Homebrew or the build machine.
left=$(find "$app" -type f -exec sh -c 'file "$1" | grep -q Mach-O && { otool -L "$1" | tail -n +2; otool -l "$1" | grep -A2 LC_RPATH; } | grep -E "/opt/homebrew|/usr/local" | sed "s|^|$1: |"' _ {} \;)
if [ -n "$left" ]; then
    echo "Still linked outside the app:" >&2
    echo "$left" >&2
    exit 1
fi

codesign --force --deep --sign - "$app"
codesign --verify --deep "$app"

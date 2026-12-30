#!/bin/sh
# Draws the pages to build/preview.png with Edge, or the browser CHROME names. Fails when words are too wide for their place.
set -eu
cd "$(dirname "$0")/.."
here="$(pwd -W 2>/dev/null || pwd)"
mkdir -p build
python3 tools/preview.py build/preview.html
"${CHROME:-/c/Program Files (x86)/Microsoft/Edge/Application/msedge.exe}" --headless --disable-gpu --enable-logging=stderr --user-data-dir="$here/build/browser" \
    --window-size=2220,2000 --screenshot="$here/build/preview.png" "file:///$here/build/preview.html" > build/preview.txt 2>&1
if grep 'too wide' build/preview.txt; then exit 1; fi
echo "build/preview.png"

#!/bin/sh
# Every test that needs no game. The stock-file tests run when RYDEME_STOCK names a folder of the game's own layouts.
set -eu
cd "$(dirname "$0")"
mkdir -p build
export TMPDIR="$PWD/build"
python3 tools/make_pages.py build
names="rules_test view_test map_test layout_test app_test chime_test"
suite() { g++ -std=c++20 -O0 -Wall -Wextra -o "build/$1" "tests/$1.cpp" > "build/$1.txt" 2>&1 && "./build/$1" >> "build/$1.txt" 2>&1; }
pids=
for name in $names; do suite "$name" & pids="$pids $!"; done
failed=0
for pid in $pids; do wait "$pid" || failed=1; done
for name in $names; do
    echo "$name: $(tail -1 "build/$name.txt")"
    grep -E '^FAIL|^  tests/|error:|warning:|skipped' "build/$name.txt" || true
done
exit $failed

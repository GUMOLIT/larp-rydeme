#!/bin/sh
# Every test that needs no game. The stock-file tests run when HOTBOX_STOCK names a folder of the game's own layouts.
set -eu
cd "$(dirname "$0")"
mkdir -p build
export TMPDIR="$PWD/build"
python3 tools/make_pages.py build
newest=$(ls -t src/*.h src/rules/* tests/check.h build/pages.h build/pages_data.h | head -1)
suite() {
    if [ ! -x "build/$1" ] || [ "tests/$1.cpp" -nt "build/$1" ] || [ "$newest" -nt "build/$1" ]; then
        g++ -std=c++20 -O0 -Wall -Wextra -Wconversion -fsanitize=address,undefined -o "build/$1" "tests/$1.cpp"
    fi
    "./build/$1" > "build/$1.txt" 2>&1
}
pids=
for name in rules_test view_test layout_test app_test chime_test; do
    suite "$name" & pids="$pids $!"
done
uv run --no-project --with pytest pytest -q tests/test_pages.py > build/test_pages.txt 2>&1 & pids="$pids $!"
failed=0
for pid in $pids; do wait "$pid" || failed=1; done
for name in rules_test view_test layout_test app_test chime_test test_pages; do
    echo "$name: $(tail -1 "build/$name.txt")"
    grep -E '^FAIL|^  tests/|error:|^FAILED' "build/$name.txt" || true
done
exit $failed

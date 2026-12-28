#!/bin/sh
# Every test that needs no game. The stock-file tests run when HOTBOX_STOCK names a folder of the game's own layouts.
set -eu
cd "$(dirname "$0")"
mkdir -p build/ready-tests
export TMPDIR="$PWD/build"
python3 tools/make_pages.py build
CXX="g++ -std=c++20 -O0 -Wall -Wextra -Wconversion -fsanitize=address,undefined"
std=build/ready-tests/std.h
if [ ! -e $std.gch ]; then
    printf '#include <%s>\n' algorithm array cmath cstdint cstdio fstream functional initializer_list optional sstream string utility vector > $std
    $CXX -x c++-header -o $std.gch $std
fi
newest=$(ls -t src/*.h src/rules/* tests/*.h build/pages.h build/pages_data.h | head -1)
suite() {
    if [ ! -x "build/$1" ] || [ "tests/$1.cpp" -nt "build/$1" ] || [ "$newest" -nt "build/$1" ]; then
        $CXX -include $std -o "build/$1" "tests/$1.cpp"
    fi
    "./build/$1" > "build/$1.txt" 2>&1
}
names="rules_test handover_test map_test view_test layout_test app_test chime_test"
pids=
for name in $names; do
    suite "$name" & pids="$pids $!"
done
uv run --no-project --with pytest pytest -q tests/test_pages.py > build/test_pages.txt 2>&1 & pids="$pids $!"
failed=0
for pid in $pids; do wait "$pid" || failed=1; done
for name in $names test_pages; do
    echo "$name: $(tail -1 "build/$name.txt")"
    grep -E '^FAIL|^  tests/|error:|^FAILED' "build/$name.txt" || true
done
exit $failed

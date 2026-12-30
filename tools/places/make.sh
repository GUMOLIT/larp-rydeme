#!/bin/sh
# Makes the lists of places anew and tries them out: sh tools/places/make.sh map.csv <folder with .znv files>
# With "check" as the third word it only tries out the lists that are there.
set -eu
tools="$(cd "$(dirname "$0")" && pwd -W 2>/dev/null || pwd)"
build="$tools/../../build"
mkdir -p "$build"
CXX="g++ -std=c++20 -O2 -Wall -Wextra -static"
if [ "${3:-}" != check ]; then
    $CXX -o "$build/find_places" "$tools/find_places.cpp"
    "$build/find_places" "$1" "$2" "$tools" "$tools/../../src/rules"
fi
$CXX -o "$build/simulate" "$tools/simulate.cpp"
"$build/simulate" "$1" "$2"

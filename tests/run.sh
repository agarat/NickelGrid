#!/bin/sh
# Runs the tests on a PC. Needs g++ and Qt 5 (Widgets).
set -e
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
"$(pkg-config --variable=host_bins Qt5Core)/moc" grid_test.cc -o "$OUT/grid_test.moc"
g++ -std=c++11 -fPIC -Wall -Wextra -Istub -I../src -I"$OUT" $(pkg-config --cflags Qt5Widgets) \
    -DNICKELGRID_DIR="\"$OUT/data\"" -DNICKELGRID_SCREEN=testScreen \
    grid_test.cc ../src/cell.cc ../src/mode.cc ../src/text.cc ../src/recent.cc -o "$OUT/grid_test" $(pkg-config --libs Qt5Widgets)
QT_QPA_PLATFORM=offscreen "$OUT/grid_test"

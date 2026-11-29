#!/bin/sh
# Differential layout test of the Rice overlay structs: x86_64 vs PPC32 (qemu)
set -e
cd "$(dirname "$0")/.."
python3 tests/gen_rice_layout_test.py
INC="-I mupen64plus-video-rice/src"
g++ -std=c++11 -w $INC tests/out/rice_layout_test.cpp -o tests/out/rice_layout_x86
./tests/out/rice_layout_x86 > tests/out/rice_layout_x86.txt
powerpc-linux-gnu-g++ -std=c++11 -w -static -fsigned-char $INC tests/out/rice_layout_test.cpp -o tests/out/rice_layout_ppc
qemu-ppc ./tests/out/rice_layout_ppc > tests/out/rice_layout_ppc.txt
if diff tests/out/rice_layout_x86.txt tests/out/rice_layout_ppc.txt > tests/out/rice_layout.diff; then
  echo "IDENTICAL: $(wc -l < tests/out/rice_layout_x86.txt) field values"
else
  echo "DIFFERENT:"; head -40 tests/out/rice_layout.diff; exit 1
fi

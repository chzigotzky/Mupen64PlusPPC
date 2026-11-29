#!/bin/sh
# Builds tests/endian_test.cpp for x86_64 (little-endian) and 32-bit PowerPC
# (big-endian, run with qemu-ppc) inside the m64p-ppc32-cross container.
set -e
cd "$(dirname "$0")/.."
SRC="tests/endian_test.cpp GLideN64/src/convert.cpp"
INC="-I GLideN64/src -I mupen64plus-core/src/api"
mkdir -p tests/out
echo "== x86_64 (little-endian)"
g++ -std=c++17 -O2 -Wall $INC $SRC -o tests/out/endian_test_x86
./tests/out/endian_test_x86
echo "== powerpc 32-bit (big-endian, qemu-ppc)"
powerpc-linux-gnu-g++ -std=c++17 -O2 -Wall -mcpu=powerpc -mno-altivec -static $INC $SRC -o tests/out/endian_test_ppc
qemu-ppc ./tests/out/endian_test_ppc

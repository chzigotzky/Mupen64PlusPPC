#!/bin/sh
# Baut libmupen64plus mit dem PPC-new_dynarec (Cross, im Container m64p-ppc32-cross).
# Eigenes Objektverzeichnis, damit der Interpreter-Build unberuehrt bleibt.
#   ./docker/run-in-container.sh ... geht nicht (fester Befehl), daher:
#   docker run --rm --security-opt seccomp=unconfined -v $PWD:/src -w /src m64p-ppc32-cross tests/build-core-dynarec.sh [target]
set -e
. /src/docker/ppc32-env.sh
T=${1:-all}
make -C /src/mupen64plus-core/projects/unix HOST_CPU=ppc CROSS_COMPILE=$CROSS_COMPILE \
  TARGET_ARCH="-mcpu=powerpc -mno-altivec -mabi=no-altivec --sysroot=$SYSROOT" \
  PPC_DYNAREC=1 POSTFIX=-dynarec DEBUG=${DEBUG:-1} OPTFLAGS="-O2" \
  BUNDLED_MINIZIP=1 VULKAN=0 -j8 $T

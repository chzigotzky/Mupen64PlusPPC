#!/bin/sh
# Baut mupen64plus (core, ui-console, audio-sdl, input-sdl, rsp-hle) und GLideN64
# fuer 32-bit PowerPC Linux ohne AltiVec.
#
#  Cross (im Container):  ./build-ppc32.sh [core|rsp-hle|audio-sdl|input-sdl|ui-console|video-rice|gliden64]
#  Nativ auf PPC-Linux:   NATIVE=1 ./build-ppc32.sh
set -e
TOP=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-$TOP/install}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
if [ -z "$NATIVE" ]; then
  . "$TOP/docker/ppc32-env.sh"
  SYSFLAGS="--sysroot=$SYSROOT"
  CMAKE_TC="-DCMAKE_TOOLCHAIN_FILE=$TOP/docker/cross-ppc32.cmake"
else
  export CROSS_COMPILE=
  export PPC_CPU_FLAGS=${PPC_CPU_FLAGS:--mcpu=powerpc -mno-altivec -mabi=no-altivec}
  SYSFLAGS=
  CMAKE_TC="-DCMAKE_C_FLAGS=$PPC_CPU_FLAGS -fsigned-char -DCMAKE_CXX_FLAGS=$PPC_CPU_FLAGS -fsigned-char"
fi
MAKEARGS="HOST_CPU=ppc CROSS_COMPILE=$CROSS_COMPILE PREFIX=/usr/local DESTDIR=$OUT \
  TARGET_ARCH=$(echo $PPC_CPU_FLAGS $SYSFLAGS | sed 's/ /\\ /g') V=1 -j$JOBS \
  INSTALL_STRIP_FLAG=-s\ --strip-program=${CROSS_COMPILE}strip"
APIDIR=$TOP/mupen64plus-core/src/api
only=${1:-all}
for p in core rsp-hle audio-sdl input-sdl ui-console video-rice; do
  [ "$only" = all ] || [ "$only" = "$p" ] || continue
  [ -d "$TOP/mupen64plus-$p" ] || continue
  echo "===== mupen64plus-$p ====="
  EXTRA=
  # Rice sucht SDL ueber sdl2-config, das es im Cross-Sysroot nicht gibt
  [ "$p" = video-rice ] && EXTRA="SDL_CFLAGS=\"$(pkg-config --cflags sdl2)\" SDL_LDLIBS=\"$(pkg-config --libs sdl2)\""
  eval make -C "$TOP/mupen64plus-$p/projects/unix" $MAKEARGS APIDIR=$APIDIR BUNDLED_MINIZIP=${BUNDLED_MINIZIP:-1} $EXTRA all
  eval make -C "$TOP/mupen64plus-$p/projects/unix" $MAKEARGS APIDIR=$APIDIR BUNDLED_MINIZIP=${BUNDLED_MINIZIP:-1} $EXTRA install
done
if [ "$only" = all ] || [ "$only" = gliden64 ]; then
  echo "===== GLideN64 ====="
  B=$TOP/GLideN64/build-ppc32
  cmake -S "$TOP/GLideN64/src" -B "$B" $CMAKE_TC -DCMAKE_BUILD_TYPE=Release \
        -DMUPENPLUSAPI=ON -DUSE_SYSTEM_LIBS=ON -DNO_OSD=OFF
  cmake --build "$B" -j"$JOBS"
  mkdir -p "$OUT/usr/local/lib/mupen64plus"
  cp "$B"/plugin/Release/mupen64plus-video-GLideN64.so "$OUT/usr/local/lib/mupen64plus/"
  cp "$TOP/GLideN64/ini/GLideN64.custom.ini" "$OUT/usr/local/share/mupen64plus/" 2>/dev/null || true
fi
echo "Fertig. Ergebnis in $OUT"

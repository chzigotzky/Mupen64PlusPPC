#!/bin/sh
# Baut mupen64plus (core, ui-console, audio-sdl, input-sdl, rsp-hle), Rice, Glide64mk2 und GLideN64
# fuer 32-bit PowerPC Linux ohne AltiVec.
#
#  Cross (im Container):  ./build-ppc32.sh [core|rsp-hle|audio-sdl|input-sdl|ui-console|video-rice|video-glide64mk2|gliden64|gtk64]
#  Nativ auf PPC-Linux:   NATIVE=1 ./build-ppc32.sh        (Ergebnis in ./install/usr/local)
#                         NATIVE=1 PREFIX=/usr OUT=/ ./build-ppc32.sh   (direkt ins System, als root)
#  Optionen: PPC_CPU_FLAGS="-mcpu=e5500 -mno-altivec"  JOBS=4  OUT=<dir>  PREFIX=<prefix>
#            PPC_DYNAREC=1  (dynamischer Recompiler, Start mit --emumode 2)
set -e
TOP=$(cd "$(dirname "$0")" && pwd)
OUT=${OUT:-$TOP/install}
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 2)}
if [ -z "$NATIVE" ]; then
  . "$TOP/docker/ppc32-env.sh"
  SYSFLAGS="--sysroot=$SYSROOT"
  CMAKE_TC="-DCMAKE_TOOLCHAIN_FILE=$TOP/docker/cross-ppc32.cmake"
  BUILD_DIR=build-ppc32
  HOST=ppc
  STRIPFLAG="-s\\ --strip-program=${CROSS_COMPILE}strip"
else
  # Nativer Build auf der PPC-Maschine (z. B. Void Linux PPC, Debian ports)
  export CROSS_COMPILE=
  export PPC_CPU_FLAGS="${PPC_CPU_FLAGS--mcpu=powerpc -mno-altivec -mabi=no-altivec}"
  SYSFLAGS=
  # CMake liest die Flags beim ersten Konfigurieren aus der Umgebung
  export CFLAGS="${CFLAGS:-} $PPC_CPU_FLAGS -fsigned-char"
  export CXXFLAGS="${CXXFLAGS:-} $PPC_CPU_FLAGS -fsigned-char"
  CMAKE_TC=
  BUILD_DIR=build-native
  HOST=${HOST_CPU:-$(uname -m)}
  # 64-Bit-Kernel mit 32-Bit-System (z. B. e5500/AmigaOne X5000): uname -m meldet ppc64,
  # gebaut wird aber fuer 32-bit PowerPC
  case "$HOST" in
    ppc64|powerpc64) [ "$(getconf LONG_BIT 2>/dev/null)" = 32 ] && HOST=ppc ;;
  esac
  STRIPFLAG=-s   # auch fuer BusyBox-install (kein --strip-program)
fi
MAKEARGS="HOST_CPU=$HOST CROSS_COMPILE=$CROSS_COMPILE PREFIX=${PREFIX:-/usr/local} DESTDIR=$OUT \
  TARGET_ARCH=$(echo $PPC_CPU_FLAGS $SYSFLAGS | sed 's/ /\\ /g') V=1 -j$JOBS VULKAN=${VULKAN:-0} \
  INSTALL_STRIP_FLAG=$STRIPFLAG"
APIDIR=$TOP/mupen64plus-core/src/api
only=${1:-all}
for p in core rsp-hle audio-sdl input-sdl ui-console video-rice video-glide64mk2; do
  [ "$only" = all ] || [ "$only" = "$p" ] || continue
  [ -d "$TOP/mupen64plus-$p" ] || continue
  echo "===== mupen64plus-$p ====="
  EXTRA=
  # Rice und Glide64mk2 suchen SDL ueber sdl2-config, das es im Cross-Sysroot nicht gibt
  case "$p" in
    video-rice|video-glide64mk2) EXTRA="SDL_CFLAGS=\"$(pkg-config --cflags sdl2)\" SDL_LDLIBS=\"$(pkg-config --libs sdl2)\"" ;;
  esac
  # GlideHQ (Texturfilter, Hi-Res-Texturen) ist nicht auf Big-Endian portiert
  [ "$p" = video-glide64mk2 ] && EXTRA="$EXTRA HIRES=0 OPTFLAGS=-O3"
  # Kern komplett neu bauen, wenn sich Dynarec-Schalter oder CPU-Flags geaendert haben
  # (make erkennt geaenderte Optionen nicht; alte Objekte ohne -DDYNAREC fallen still auf den Interpreter zurueck)
  if [ "$p" = core ]; then
    STAMP="$TOP/mupen64plus-core/projects/unix/.build-config"
    CONF="PPC_DYNAREC=${PPC_DYNAREC:-0} HOST=$HOST FLAGS=$PPC_CPU_FLAGS"
    if [ "$(cat "$STAMP" 2>/dev/null)" != "$CONF" ]; then
      echo "Kern-Konfiguration geaendert ($CONF): make clean"
      make -C "$TOP/mupen64plus-core/projects/unix" clean >/dev/null 2>&1 || true
      echo "$CONF" > "$STAMP"
    fi
  fi
  eval make -C "$TOP/mupen64plus-$p/projects/unix" $MAKEARGS APIDIR=$APIDIR BUNDLED_MINIZIP=${BUNDLED_MINIZIP:-1} $EXTRA all
  eval make -C "$TOP/mupen64plus-$p/projects/unix" $MAKEARGS APIDIR=$APIDIR BUNDLED_MINIZIP=${BUNDLED_MINIZIP:-1} $EXTRA install
  if [ "$p" = core ] && [ "${PPC_DYNAREC:-0}" = 1 ]; then
    if grep -q "Init new dynarec" "$TOP/mupen64plus-core/projects/unix/libmupen64plus.so.2.0.0"; then
      echo "Kern mit dynamischem Recompiler gebaut (HOST=$HOST)."
    else
      echo "FEHLER: PPC_DYNAREC=1, aber der Kern enthaelt keinen Dynarec (HOST=$HOST, erwartet ppc)." >&2
      exit 1
    fi
  fi
done
if [ "$only" = all ] || [ "$only" = gliden64 ]; then
  echo "===== GLideN64 ====="
  B=$TOP/GLideN64/$BUILD_DIR
  cmake -S "$TOP/GLideN64/src" -B "$B" $CMAKE_TC -DCMAKE_BUILD_TYPE=Release \
        -DMUPENPLUSAPI=ON -DUSE_SYSTEM_LIBS=ON -DNO_OSD=OFF
  cmake --build "$B" -j"$JOBS"
  P=${PREFIX:-/usr/local}
  mkdir -p "$OUT$P/lib/mupen64plus" "$OUT$P/share/mupen64plus"
  cp "$B"/plugin/Release/mupen64plus-video-GLideN64.so "$OUT$P/lib/mupen64plus/"
  cp "$TOP/GLideN64/ini/GLideN64.custom.ini" "$OUT$P/share/mupen64plus/"
fi
if [ "$only" = all ] || [ "$only" = gtk64 ]; then
  echo "===== GTK64 ====="
  if ${PKG_CONFIG:-pkg-config} --exists gtk+-2.0 2>/dev/null; then
    eval make -C "$TOP/gtk64" $MAKEARGS clean all install
  elif [ "$only" = gtk64 ]; then
    echo "FEHLER: GTK2-Entwicklungsdateien fehlen (Debian: libgtk2.0-dev, Void: gtk+-devel)." >&2
    exit 1
  else
    echo "GTK64 uebersprungen: GTK2-Entwicklungsdateien fehlen (Debian: libgtk2.0-dev, Void: gtk+-devel)."
  fi
fi
echo "Fertig. Ergebnis in $OUT"

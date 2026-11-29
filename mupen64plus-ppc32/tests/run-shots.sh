#!/bin/sh
# Deterministic run: scripted input + screenshots at fixed frames, no X needed.
#   run-shots.sh x86|ppc <gfx> <outdir> <testshots> [script]
ARCH=$1; GFX=$2; OUT=$3; SHOTS=$4; export M64P_INPUT_SCRIPT="$5"
rm -rf "$OUT"; mkdir -p "$OUT" /tmp/cfg
export SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 M64P_INPUT_TRACE=1
if [ "$ARCH" = x86 ]; then P=/src/x86-install/usr; RUN=""; CORE=${CORELIB:-$P/lib/libmupen64plus.so.2}
else P=/src/install/usr/local; RUN="qemu-ppc -L /ppcroot"; CORE=${CORELIB:-$P/lib/libmupen64plus.so.2.0.0}; export GALLIUM_DRIVER=softpipe; fi
LD_LIBRARY_PATH=$P/lib timeout ${TIMEOUT:-600} $RUN $P/bin/mupen64plus --configdir /tmp/cfg --datadir $P/share/mupen64plus \
  --corelib $CORE --plugindir $P/lib/mupen64plus --gfx $GFX --audio dummy --rsp mupen64plus-rsp-hle \
  --input mupen64plus-input-script --emumode ${EMUMODE:-1} --resolution 640x480 --windowed \
  --sshotdir "$OUT" --testshots "$SHOTS" ${SAVESTATE:+--savestate $SAVESTATE} $EXTRA_ARGS /src/roms/Mario_Kart_64.z64 > "$OUT/log.txt" 2>&1
echo "rc=$? $(ls "$OUT" | grep -c png) shots"

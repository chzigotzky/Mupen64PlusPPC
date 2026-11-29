#!/bin/sh
# Drives Mario Kart 64 to the character selection under Xvfb and takes screenshots.
#   run-mk64.sh <install-prefix> <gfx-plugin> <outdir> [extra env...]
PREFIX=$1; GFX=$2; OUT=$3
mkdir -p "$OUT"; rm -f "$OUT"/*.png
export DISPLAY=:99
Xvfb :99 -screen 0 800x600x24 >/dev/null 2>&1 &
XPID=$!
sleep 2
export LIBGL_ALWAYS_SOFTWARE=1
rm -rf /tmp/cfg; mkdir -p /tmp/cfg
LD_LIBRARY_PATH=$PREFIX/lib ${EMU_WRAPPER} $PREFIX/bin/mupen64plus --configdir /tmp/cfg --datadir $PREFIX/share/mupen64plus \
  --corelib $PREFIX/lib/libmupen64plus.so.2 --plugindir $PREFIX/lib/mupen64plus \
  --gfx $GFX --audio dummy --rsp mupen64plus-rsp-hle --input mupen64plus-input-sdl \
  --emumode ${EMUMODE:-1} --resolution 640x480 --windowed /src/roms/Mario_Kart_64.z64 > "$OUT/log.txt" 2>&1 &
EPID=$!
shot() { xwd -root -silent | xwdtopnm 2>/dev/null | pnmtopng > "$OUT/$1.png" 2>/dev/null; }
press() { xdotool keydown $1; sleep 0.35; xdotool keyup $1; }
focus() { W=$(xdotool search --name "Mupen64Plus" 2>/dev/null | head -1); [ -n "$W" ] && xdotool windowfocus $W 2>/dev/null; }
T=${SCALE:-1}
sleep $((20*T)); focus; shot 01_title
press Return; sleep $((5*T)); shot 02_after_start
press Shift_L; sleep $((4*T)); shot 03_a1
press Shift_L; sleep $((4*T)); shot 04_a2
press Shift_L; sleep $((4*T)); shot 05_a3
press Shift_L; sleep $((5*T)); shot 06_a4
sleep $((3*T)); shot 07_select
press d; sleep $((3*T)); shot 08_right
echo "### PRESS A" >> "$OUT/log.txt"; press Shift_L; sleep 1; shot 10_selected_a
sleep 1; shot 11_selected_b
sleep 1; shot 12_selected_c
sleep 2; shot 13_selected_d
kill $EPID 2>/dev/null; sleep 1; kill -9 $EPID 2>/dev/null; kill $XPID 2>/dev/null
ls "$OUT"

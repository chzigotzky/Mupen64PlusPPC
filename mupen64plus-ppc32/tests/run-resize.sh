#!/bin/sh
# x86: start MK64 with Rice in a real X window (Xvfb), resize the window, report crash + backtrace
export DISPLAY=:99
Xvfb :99 -screen 0 1280x1024x24 >/dev/null 2>&1 &
sleep 2
export LIBGL_ALWAYS_SOFTWARE=1 MESA_DEBUG=1
P=/src/x86-install/usr; OUT=/src/tests/out/resize; mkdir -p $OUT /tmp/cfg
cat > /tmp/gdbcmds <<'G'
set pagination off
handle SIGPIPE nostop noprint
run
bt 25
G
( LD_LIBRARY_PATH=$P/lib gdb -batch -x /tmp/gdbcmds --args $P/bin/mupen64plus --configdir /tmp/cfg --datadir $P/share/mupen64plus \
  --corelib $P/lib/libmupen64plus.so.2 --plugindir $P/lib/mupen64plus --gfx mupen64plus-video-rice --audio dummy \
  --rsp mupen64plus-rsp-hle --input mupen64plus-input-sdl --emumode 1 --resolution 640x480 --windowed \
  /src/roms/Mario_Kart_64.z64 > $OUT/gdb.txt 2>&1 ) &
sleep ${FIRST:-6}
W=$(xdotool search --name "Mupen64Plus" | head -1); echo "window $W"
i=0
while [ $i -lt ${COUNT:-30} ] && pgrep -f bin/mupen64plus >/dev/null; do
  if [ $((i % 2)) -eq 0 ]; then xdotool windowsize $W 900 700 2>/dev/null; else xdotool windowsize $W 700 520 2>/dev/null; fi
  sleep 2; i=$((i+1))
done
echo "resizes: $i"
xwd -root -silent | xwdtopnm 2>/dev/null | pnmtopng > $OUT/after.png
pkill -INT -f bin/mupen64plus; sleep 3; pkill -9 gdb
grep -n -E "SIGSEGV|signal|^#[0-9]+|Error|Resiz" $OUT/gdb.txt | head -40

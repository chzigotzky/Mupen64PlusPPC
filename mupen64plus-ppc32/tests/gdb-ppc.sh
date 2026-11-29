#!/bin/sh
# Laeuft mupen64plus unter qemu-ppc mit gdbstub; nach WAIT Sekunden (oder bei Signal) Register/Code ausgeben.
#   docker run ... m64p-ppc-dbg tests/gdb-ppc.sh <outdir> [gdb-cmds-file]
OUT=$1; mkdir -p $OUT /tmp/cfg
export SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=softpipe
P=/src/install/usr/local
CORE=${CORELIB:-/src/mupen64plus-core/projects/unix/libmupen64plus-dynarec.so.2.0.0}
LD_LIBRARY_PATH=$P/lib qemu-ppc -g 1234 -L /ppcroot $P/bin/mupen64plus --configdir /tmp/cfg --datadir $P/share/mupen64plus \
  --corelib $CORE --plugindir $P/lib/mupen64plus --gfx ${GFX:-mupen64plus-video-rice} --audio dummy --rsp mupen64plus-rsp-hle \
  --input mupen64plus-input-script --emumode ${EMUMODE:-2} --resolution 640x480 --windowed \
  --sshotdir "$OUT" --testshots "${SHOTS:-30,90}" /src/roms/Mario_Kart_64.z64 > "$OUT/log.txt" 2>&1 &
QPID=$!
sleep 1
gdb-multiarch -batch -ex "set architecture powerpc:common" -ex "set sysroot /ppcroot" \
  -ex "set solib-search-path /src/mupen64plus-core/projects/unix:$P/lib/mupen64plus" \
  -ex "target remote :1234" ${GDBX:+-x $GDBX} -ex "handle SIGUSR1 SIGUSR2 SIGPIPE nostop noprint" \
  -ex "continue" ${GDBPOST:+-x $GDBPOST} \
  -ex "info registers" -ex "x/24i \$pc-48" -ex "bt 8" -ex "x/8wx \$r31" -ex "kill" $P/bin/mupen64plus > "$OUT/gdb.txt" 2>&1 &
GPID=$!
( sleep ${WAIT:-120}; kill -TRAP $QPID ) &
wait $GPID
kill -9 $QPID 2>/dev/null
echo done

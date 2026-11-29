#!/bin/sh
# x86_64-Core mit new_dynarec (Referenz fuer den PPC-Dynarec), Ergebnis /src/x86-dyn/libmupen64plus.so.2
set -e
rm -rf /tmp/bd && mkdir -p /tmp/bd /src/x86-dyn
cp -r /src/mupen64plus-core /tmp/bd/
rm -rf /tmp/bd/mupen64plus-core/projects/unix/_obj*
cd /tmp/bd/mupen64plus-core/projects/unix
make -j8 all NEW_DYNAREC=1 BUNDLED_MINIZIP=1 VULKAN=0 OPTFLAGS="-O2" > /tmp/bd/core.log 2>&1 || { tail -30 /tmp/bd/core.log; exit 1; }
cp libmupen64plus.so.2.0.0 /src/x86-dyn/libmupen64plus.so.2
echo built

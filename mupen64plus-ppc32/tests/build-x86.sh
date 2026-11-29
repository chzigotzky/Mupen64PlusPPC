#!/bin/sh
# Builds the patched sources for x86_64 Linux (reference runs) into /src/x86-install.
# Runs inside the m64p-x86-test image; sources are copied so the PPC objects stay untouched.
set -e
OUT=/src/x86-install
rm -rf /tmp/b && mkdir -p /tmp/b $OUT
for p in core ui-console rsp-hle input-sdl video-rice; do
  cp -r /src/mupen64plus-$p /tmp/b/
  [ $p = ui-console ] && python3 /src/tests/ui-console-savestate-at.py /tmp/b/mupen64plus-ui-console/src/main.c
  ( cd /tmp/b/mupen64plus-$p/projects/unix && make clean >/dev/null 2>&1 || true
    make -j8 all install NO_ASM=1 APIDIR=/tmp/b/mupen64plus-core/src/api PREFIX=/usr DESTDIR=$OUT \
      BUNDLED_MINIZIP=1 VULKAN=0 OPTFLAGS="-O2" > /tmp/b/$p.log 2>&1 ) || { echo "FAILED $p"; tail -20 /tmp/b/$p.log; exit 1; }
  echo "built $p"
done
cp -r /src/GLideN64 /tmp/b/ && rm -rf /tmp/b/GLideN64/build-ppc32 /tmp/b/GLideN64/build-x86
cmake -S /tmp/b/GLideN64/src -B /tmp/b/GLideN64/build-x86 -DCMAKE_BUILD_TYPE=Release -DMUPENPLUSAPI=ON -DUSE_SYSTEM_LIBS=ON > /tmp/b/gl.log 2>&1
cmake --build /tmp/b/GLideN64/build-x86 -j8 >> /tmp/b/gl.log 2>&1 || { echo "FAILED gliden64"; tail -20 /tmp/b/gl.log; exit 1; }
cp /tmp/b/GLideN64/build-x86/plugin/Release/mupen64plus-video-GLideN64.so $OUT/usr/lib/mupen64plus/
echo "built gliden64"

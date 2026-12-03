#!/bin/sh
# Builds glide64mk2 for x86_64 (reference) into /src/x86-install. Runs inside m64p-x86-test.
set -e
rm -rf /tmp/g && cp -r /src/mupen64plus-video-glide64mk2 /tmp/g && cd /tmp/g/projects/unix
make clean >/dev/null 2>&1 || true
make -j8 all install HIRES=0 OPTFLAGS=-O2 APIDIR=/src/mupen64plus-core/src/api PREFIX=/usr DESTDIR=/src/x86-install > /tmp/g.log 2>&1 || { tail -30 /tmp/g.log; exit 1; }
echo built

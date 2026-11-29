#!/bin/sh
# Differenztest x86-new_dynarec (Referenz) gegen PPC-new_dynarec unter qemu: erste Abweichung im Trace.
#   tests/diff-trace.sh [ppc-sekunden] [shots]   (NODIFFRUN=1: nur vergleichen)
cd "$(dirname "$0")/.."
SEC=${1:-120}; SHOTS=${2:-30}
if [ -z "$NODIFFRUN" ]; then
docker run --rm --security-opt seccomp=unconfined -v $PWD:/src -w /src -e EMUMODE=2 -e ND_TRACE=/src/tests/out/trace-x86.txt -e CORELIB=/src/x86-dyn/libmupen64plus.so.2 m64p-x86-test sh -c "Xvfb :1 >/dev/null 2>&1 & sleep 1; TIMEOUT=120 tests/run-shots.sh x86 mupen64plus-video-rice tests/out/dynx86 $SHOTS" >/dev/null
docker rm -f ppctr >/dev/null 2>&1
docker run -d --name ppctr --security-opt seccomp=unconfined -v $PWD:/src -w /src -e EMUMODE=2 -e ND_TRACE=/src/tests/out/trace-ppc.txt -e CORELIB=/src/mupen64plus-core/projects/unix/libmupen64plus-dynarec.so.2.0.0 m64p-ppc-run tests/run-shots.sh ppc mupen64plus-video-rice tests/out/dynppc $SHOTS >/dev/null
i=0; while [ $i -lt $SEC ] && [ "$(docker inspect -f '{{.State.Running}}' ppctr 2>/dev/null)" = true ]; do sleep 2; i=$((i+2)); done
docker kill ppctr >/dev/null 2>&1; docker rm ppctr >/dev/null 2>&1
fi
python3 - <<'PY'
import re
cc=lambda l: re.sub(r' (cc=-?\d+|count=[0-9a-f]+)','',re.sub(r'^int [0-9a-f]+','int',l))
a=[cc(l) for l in open('tests/out/trace-x86.txt').read().split('\n')]
b=[cc(l) for l in open('tests/out/trace-ppc.txt').read().split('\n')]
print("lines x86=%d ppc=%d"%(len(a),len(b)))
for i,(x,y) in enumerate(zip(a,b)):
    if x!=y:
        print("first diff at line",i+1)
        for k in range(max(0,i-3),min(i+3,len(a),len(b))):
            print(" x86:",a[k][:220]); print(" ppc:",b[k][:220])
        if x.startswith(' r0='):
            xa=dict(t.split('=') for t in x.split()); ya=dict(t.split('=') for t in y.split())
            print({k:(xa[k],ya.get(k)) for k in xa if xa[k]!=ya.get(k)})
        break
else: print("no diff")
PY
ls tests/out/dynppc

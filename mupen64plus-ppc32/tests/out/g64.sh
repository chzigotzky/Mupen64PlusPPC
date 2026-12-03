#!/bin/sh
# g64.sh x86|ppc  -> race and select states
A=$1
SAVESTATE=/src/tests/states/mk64-640-race.st /src/tests/run-shots.sh $A mupen64plus-video-glide64mk2 /src/tests/out/g64-race-$A ${S1:-20,60}
SAVESTATE=/src/tests/states/mk64-860.st /src/tests/run-shots.sh $A mupen64plus-video-glide64mk2 /src/tests/out/g64-sel-$A ${S2:-20,40}

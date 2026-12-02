#!/bin/sh
O=/src/tests/out/gtk64
export HOME=/tmp/home DISPLAY=:1 SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1
cd /src/gtk64 && make clean >/dev/null && make >/dev/null && mv gtk64 gtk64-x86 || exit 1
mkdir -p $HOME/.config/gtk64
cp $O/gtk64.conf $HOME/.config/gtk64/gtk64.conf
sed -i 's|^Video=.*|Video=mupen64plus-video-GLideN64|' $HOME/.config/gtk64/gtk64.conf
Xvfb :1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1
cp /src/gtk64/gtk64-x86 /src/x86-install/usr/bin/gtk64
shot() { xwd -root -silent | convert xwd:- $O/$1.png; }
/src/x86-install/usr/bin/gtk64 & P=$!; sleep 3
W=$(xdotool search --name '^GTK64$' | head -1); xdotool windowactivate --sync $W 2>/dev/null; xdotool windowfocus $W
xdotool key alt+h; sleep 1; xdotool key a; sleep 2; shot 13-about-logo; xdotool key Escape; sleep 1
xdotool key ctrl+s; sleep 2; xdotool key ctrl+Page_Down ctrl+Page_Down ctrl+Page_Down; sleep 1; shot 14-plugins; xdotool key Escape; sleep 1
xdotool windowfocus $W; xdotool key Down Return; sleep 20; shot 15-gliden
pkill -f "bin/mupen64plus " ; sleep 3
head -1 $HOME/.config/gtk64/last-run.log > $O/gliden-cmd.txt
cat $O/gliden-cmd.txt
kill $P

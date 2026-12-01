#!/bin/sh
O=/src/tests/out/gtk64
export HOME=/tmp/home DISPLAY=:1 SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1
mkdir -p $HOME/.config/gtk64
Xvfb :1 -screen 0 1024x768x24 >/dev/null 2>&1 & sleep 1
cp /src/gtk64/gtk64-x86 /src/x86-install/usr/bin/gtk64
# erste Start-Konfiguration: nur ROM-Verzeichnis vorgeben, Rest = automatisch erkannte Defaults
/src/x86-install/usr/bin/gtk64 & P=$!; sleep 3; kill $P; sleep 1
sed -i 's|^RomDirs=.*|RomDirs=/src/roms;|' $HOME/.config/gtk64/gtk64.conf
cp $HOME/.config/gtk64/gtk64.conf $O/gtk64.conf
shot() { xwd -root -silent | convert xwd:- $O/$1.png; }
/src/x86-install/usr/bin/gtk64 & P=$!; sleep 3
W=$(xdotool search --name '^GTK64$' | head -1); xdotool windowactivate --sync $W 2>/dev/null; xdotool windowfocus $W
shot 1-main
xdotool key ctrl+s; sleep 2; shot 2-paths
for t in 3-emulation 4-graphics 5-plugins 6-sound; do xdotool key ctrl+Page_Down; sleep 1; shot $t; done
xdotool key Escape; sleep 1
xdotool key alt+h; sleep 1; shot 7-helpmenu; xdotool key a; sleep 2; shot 8-about; xdotool key Escape; sleep 1
xdotool key alt+f; sleep 1; shot 9-filemenu; xdotool key Escape; sleep 1
# ROM starten: erste Zeile auswaehlen, Enter
xdotool windowfocus $W; xdotool key Down Return; sleep 25; shot 10-running
pkill -f "bin/mupen64plus " ; sleep 3; shot 11-after
cp $HOME/.config/gtk64/last-run.log $O/last-run.log 2>/dev/null
kill $P

#!/bin/sh
O=/src/tests/out/gtk64
export HOME=/tmp/home DISPLAY=:1
mkdir -p $HOME/.config/gtk64
Xvfb :1 -screen 0 1024x600x24 >/dev/null 2>&1 & sleep 1
G="qemu-ppc -L /ppcroot /src/install/usr/local/bin/gtk64"
$G > $O/ppc-gtk.log 2>&1 & sleep 25; pkill -f "usr/local/bin/gtk64"; sleep 1
sed -i 's|^RomDirs=.*|RomDirs=/src/roms;|' $HOME/.config/gtk64/gtk64.conf
cp $HOME/.config/gtk64/gtk64.conf $O/ppc-gtk64.conf
$G >> $O/ppc-gtk.log 2>&1 & sleep 30
shot() { xwd -root -silent | convert xwd:- -crop 760x520+0+0 $O/$1.png; }
shot ppc-1-main
xdotool key ctrl+s; sleep 15
xdotool key ctrl+Page_Down ctrl+Page_Down ctrl+Page_Down; sleep 8; shot ppc-2-plugins
xdotool key Escape; sleep 3
xdotool key Down Return; sleep 20; shot ppc-3-start
cp $HOME/.config/gtk64/last-run.log $O/ppc-last-run.log 2>/dev/null
pkill -f mupen64plus; pkill -f gtk64

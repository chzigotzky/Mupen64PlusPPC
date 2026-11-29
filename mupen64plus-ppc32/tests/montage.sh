#!/bin/sh
# montage.sh <dir> : all PNG screenshots of <dir>, half size, 4 per row -> <dir>/montage.png
D=$1; cd "$D" || exit 1
rows=""; i=0; row=""
for f in $(ls mariokart64-*.png 2>/dev/null | sort); do
  pngtopnm "$f" | pnmscale 0.4 > /tmp/m_$i.pnm; row="$row /tmp/m_$i.pnm"; i=$((i+1))
  if [ $((i % 4)) -eq 0 ]; then pnmcat -lr $row > /tmp/row_$i.pnm; rows="$rows /tmp/row_$i.pnm"; row=""; fi
done
[ -n "$row" ] && pnmcat -lr -jtop $row > /tmp/row_last.pnm && rows="$rows /tmp/row_last.pnm"
pnmcat -tb -jleft $rows | pnmtopng > montage.png

# Source it in a draft's out folder: . ../../_shared/go.sh
# b "<host action>" "<client action>" runs both sides at once and joins the pictures in v.jpg. "-" leaves a side alone, "" only looks
T="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
eval "$(pwsh -NoProfile -File "$T/config.ps1" -bash)"
SCR="$BIN/scripts"; CSCR="$CBIN/scripts"
u(){ local a=${1:-shot} p=(); shift; while [[ $1 =~ ^-?[0-9]+$ ]]; do [ ${#p[@]} = 0 ] && p=(-x $1) || p+=(-y $1); shift; done; pwsh -NoProfile -File "$T/uc.ps1" -a $a "${p[@]}" "$@"; }
b(){ local W=${WT:-3}; rm -f H.jpg C.jpg
 { [ "$1" = - ] || u ${1:-shot} -wait $W -n H; } > h.txt 2>&1 & { [ "$2" = - ] || pwsh -NoProfile -File "$T/c.ps1" ${2:-capture} -wait $W -n C; } > c.txt 2>&1 & wait
 grep -aiE "exception|throw|fenster|[0-9]+x[0-9]+" h.txt c.txt | cut -c1-200
 "$PY" -c "
from PIL import Image;import os
fs=[f for f in('H.jpg','C.jpg') if os.path.exists(f)]; im=[Image.open(f) for f in fs]; im=[i.resize((1100,round(i.height*1100/i.width))) for i in im]
o=Image.new('RGB',(1100,sum(i.height for i in im))); y=0
for i in im: o.paste(i,(0,y)); y+=i.height
o.save('v.jpg')"; }
g(){ u $1 $2 $3 -wait $4 -n H >/dev/null; }
# from the main menu: private lobby with Bente and Qing, one place free. All positions belong to a 1600 x 900 window
lobby(){ g click 204 321 3; g click 982 500 1; g click 791 814 6; g click 882 526 2; g move 1010 300 1; g click 1008 334 4; g click 791 727 3; g move 828 300 1; g click 828 334 4; g click 366 350 1; g click 791 727 3; }
# the position in the friend list of Connect differs per account: INV="x y" of the friend, INVB="x y" of the menu entry
invite(){ [ -n "$INV" ] && [ -n "$INVB" ] || { echo 'INV und INVB setzen'; return 1; }; u rclick $INV -t uc -wait 1 -n U >/dev/null; u click $INVB -t uc -wait 4 -n U >/dev/null; WT=9 b - "click 702 496" >/dev/null; WT=2 b "" "click 787 797"; }
# watch <sec>: waits in the loading screen, ends early when the host game is gone
watch(){ local t0=$SECONDS; while [ $((SECONDS-t0)) -lt $1 ]; do tasklist | grep -qi "Anno1800.exe" || { echo "HOST WEG $(date +%T)"; return 1; }; sleep 2; done; echo "laeuft noch $(date +%T)"; }
races(){ echo "-- Host"; tail -n ${1:-6} "$SCR/race.txt"; echo "-- Client"; tail -n ${1:-6} "$CSCR/race.txt"; echo "Synch-Berichte: Host $(ls "$DOCS/desync" | wc -l), Client $(ls "$CDOCS/desync" 2>/dev/null | wc -l)"; }

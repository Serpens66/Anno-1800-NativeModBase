# bash del.sh H|C <own profiles...>: deletes the first card while it is one of my test profiles, stops at anything unexpected
# Host: HX and HY are the position of the delete button of the first card
. "$(dirname "$0")/go.sh"; s=$1; shift; my=" $* "
if [ $s = C ]; then D="$CACC"; else D="$ACC"; [ -n "$HX" ] && [ -n "$HY" ] || { echo 'HX und HY setzen'; exit 1; }; fi
[ -f "$D/accountdata.a7s" ] || { echo "account in local.json pruefen: $D"; exit 1; }
for i in $*; do
  n=$(ls -t "$D" | grep -v '\.a7s$' | head -1); case "$my" in *" $n "*) ;; *) echo "STOPP: vorne liegt $n"; exit 1;; esac
  before=$(ls "$D" | grep -vx "$n")
  if [ $s = C ]; then pwsh -NoProfile -File "$T/c.ps1" click 362 190 -wait 1 -n C2 >/dev/null; pwsh -NoProfile -File "$T/c.ps1" click 702 489 -wait 2 -n C2 >/dev/null
  else g move $HX $HY 1; g click $HX $HY 1; g click 704 499 2; fi
  [ "$before" = "$(ls "$D")" ] && echo "geloescht: $n" || { echo "STOPP nach $n"; ls "$D"; exit 1; }
done

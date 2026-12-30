# bash ../tools/cycle.sh <n>, from out: from the loading screen: set sail, back to the title, new lobby, start, wait. Pictures in cyc/
. ../../_shared/go.sh; mkdir -p cyc
for i in $(seq $1); do
  WT=12 b "click 791 811" "click 787 797" >/dev/null; cp v.jpg cyc/$2$i-spiel.jpg; watch 1 || exit 1
  WT=2 b "click 1562 18" "click 1556 18" >/dev/null; WT=2 b "click 792 579" "click 789 568" >/dev/null
  WT=2 b "click 704 499" "click 702 492" >/dev/null; WT=9 b "click 704 499" "click 702 492" >/dev/null; cp v.jpg cyc/$2$i-menue.jpg; watch 1 || exit 1
  lobby; invite >/dev/null; cp v.jpg cyc/$2$i-lobby.jpg
  WT=0 b "click 791 814" - >/dev/null; echo "$2$i start $(date +%T)"; watch 65 || exit 1
  WT=0 b "" "" >/dev/null; cp v.jpg cyc/$2$i-laden.jpg
  ls "$DOCS/desync" | wc -l; echo "log $(ls -t "$DOCS/log" | head -1) crash-Zeilen $(grep -c code "$SCR/crash.txt")"
done

#!/bin/sh
# The campaign played by 1, 2 and 4 automatic players for a long time (default 30000 frames, about
# 8 minutes of game each): how far they get, falls, stars, and nothing strange in the logs.
#   tools/verifica/campagna.sh [OUT] [FRAMES]
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica/campagna}"); N=${2:-30000}
bad=0
for p in 1 2 4; do
  gira "$OUT/bot$p" "$HOST" "$CORE" "$N" "PUPAZZI_RENDERER=software PUPAZZI_RES=320 PUPAZZI_HUD=0 PUPAZZI_BOT=$p PUPAZZI_GIOCATORI=$p PUPAZZI_MAPPA=1" ""
  L="$OUT/bot$p/pupazzi_log.txt"
  n=$(traccia "$OUT/bot$p" | wc -l)
  echo "$p giocatori: $n fotogrammi, mappe completate $(grep -a -c "completata:" "$L"), mappe da capo $(grep -a -c "mappa da capo\|si ricomincia la mappa" "$L"), zone rifatte $(grep -a -c "si riparte dalla zona" "$L")"
  grep -a "completata:\|stelle della mappa\|si apre\|livello" "$L" | sed 's/^[0-9.]* *//' | cut -c1-150 | sed 's/^/    /'
  [ "$n" -eq "$N" ] || { echo "  ERRORE: si e' fermato a $n"; bad=1; }
  if grep -a -q "ERRORE" "$L"; then echo "  ERRORE nel registro: $(grep -a -m1 ERRORE "$L")"; bad=1; fi
done
[ $bad -eq 0 ] && echo "CAMPAGNA: a posto" || { echo "CAMPAGNA: ERRORE"; exit 1; }

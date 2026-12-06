#!/bin/sh
# Reference of a version: for every scenario of comune.sh the game hash and the image hash of every
# frame (software renderer; GPU renderer too where a headless OpenGL ES is available), the sound
# and the log without the times. Recorded before a change and compared after it, it shows exactly
# what changed (which scenarios, which frames).
#   tools/verifica/riferimento.sh registra DIR             (with HOST=... CORE=... of another build)
#   tools/verifica/riferimento.sh confronta DIR_PRIMA DIR_DOPO
. "$(dirname "$0")/comune.sh"
cmd=${1:-}; A=${2:-}; B=${3:-}
[ -n "$A" ] && A=$(assoluto "$A")
[ -n "$B" ] && B=$(assoluto "$B")
norm_log() {   # the log without what changes at every run: times, speeds, paths, build
  grep -a -v "traccia [0-9]" "$1" | sed -E 's/^[0-9]+\.[0-9]+ +//; s/[0-9]+([.,][0-9]+)? ?ms/N ms/g; s/[0-9]+([.,][0-9]+)? fps/N fps/g; s#/[^ ]*/##g' \
    | grep -a -v -i "build\|cpu\|batteria\|prestazioni\|stato:"
}
case $cmd in
registra)
  [ -n "$A" ] || { echo "uso: riferimento.sh registra DIR"; exit 2; }
  scenari | while IFS='|' read -r name frames envs in sav; do
    GIRA_SAV=$sav
    for r in sw gl; do
      d="$A/$name.$r"
      if [ $r = sw ]; then gira "$d" "$HOST" "$CORE" "$frames" "PUPAZZI_RENDERER=software $envs" "$in" --hashes --wav "$d/suono.wav"
      else
        case $name in bot2|umano|menu_hi) ;; *) continue ;; esac     # the GPU ones: a few are enough
        gira "$d" "$HOST" "$CORE" "$frames" "PUPAZZI_RENDERER=gpu PUPAZZI_AA=0 $envs" "$in" --gl --hashes
        grep -q "renderer hardware: si" "$d/host.txt" 2>/dev/null || { rm -rf "$d"; continue; }
      fi
      grep -a "^frame " "$d/host.txt" | awk '{print $2, $3, $4}' > "$d/immagini.txt"
      traccia "$d" > "$d/partita.txt"
      norm_log "$d/pupazzi_log.txt" > "$d/registro.txt"
      [ -f "$d/suono.wav" ] && { sha256sum < "$d/suono.wav" | cut -c1-16 > "$d/suono.txt"; rm -f "$d/suono.wav"; }
      (cd "$d/sav" 2>/dev/null && for f in *.sav; do [ -f "$f" ] && { echo "== $f"; grep -v "^tempo=\|^id=" "$f"; }; done) > "$d/salvataggi.txt"
      echo "$name.$r: $(wc -l < "$d/immagini.txt") immagini, $(wc -l < "$d/partita.txt") passi"
    done
  done ;;
confronta)
  [ -d "$A" ] && [ -d "$B" ] || { echo "uso: riferimento.sh confronta DIR_PRIMA DIR_DOPO"; exit 2; }
  for d in "$A"/*.sw "$A"/*.gl; do
    [ -d "$d" ] || continue
    n=$(basename "$d"); e="$B/$n"
    [ -d "$e" ] || { echo "$n: manca nel secondo"; continue; }
    out=""
    for f in partita immagini suono registro salvataggi; do
      [ -f "$d/$f.txt" ] || continue
      if cmp -s "$d/$f.txt" "$e/$f.txt"; then continue; fi
      case $f in
        partita|immagini)   # which frames differ, as ranges
          r=$(python3 -I - "$d/$f.txt" "$e/$f.txt" <<'PY'
import sys
a = open(sys.argv[1]).read().split('\n'); b = open(sys.argv[2]).read().split('\n')
d = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
r = []
for i in d:
    if r and i == r[-1][1] + 1: r[-1][1] = i
    else: r.append([i, i])
t = ', '.join(f'{x}-{y}' if x != y else f'{x}' for x, y in r[:6]) + (' ...' if len(r) > 6 else '')
print(f"{len(d)} ({t})" + (f", lunghezze {len(a)-1}/{len(b)-1}" if len(a) != len(b) else ""))
PY
)
          out="$out $f: $r;" ;;
        *) out="$out $f diverso;" ;;
      esac
    done
    if [ -z "$out" ]; then echo "$n: IDENTICO"; else echo "$n: DIVERSO -$out"; fi
  done ;;
*) echo "uso: riferimento.sh registra DIR | confronta DIR_PRIMA DIR_DOPO"; exit 2 ;;
esac

#!/bin/sh
# Every check of a version, one after the other (never two together: they would slow each other
# down and the LAN ones depend on time). Summary in OUT/riassunto.txt. About two and a half hours
# (most of it the ARM runs under qemu).
#   tools/verifica/tutto.sh [OUT] [STEP]    (default build/verifica; with STEP it starts from that
#                                            step, e.g. "sanitizer", keeping the summary so far)
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica}")
DA=${2:-}
mkdir -p "$OUT"; R="$OUT/riassunto.txt"; [ -n "$DA" ] || : > "$R"
cd "$ROOT" || exit 2
passo() {   # passo NAME command...
  n=$1; shift
  if [ -n "$DA" ]; then [ "$n" = "$DA" ] || return 0; DA=""; fi
  "$@" > "$OUT/$n.log" 2>&1; rc=$?
  w=$(grep -c "warning:" "$OUT/$n.log"); e=$(grep -c "ERRORE" "$OUT/$n.log")
  echo "$n: uscita $rc, avvisi $w, ERRORE $e - $(tail -n 1 "$OUT/$n.log" | cut -c1-110)" | tee -a "$R"
}
passo build_dist make dist
passo build_nativa make all clang hosts-arm build/native/test_audio
passo test make test
passo test_audio make test-audio
passo test_gl make test-gl
passo test_remote make test-remote
passo test_net make test-net
passo stessa_partita sh tools/verifica/stessa_partita.sh "$OUT/stessa_partita"
passo rete_arm sh tools/verifica/rete_arm.sh "$OUT/rete_arm"
passo sanitizer sh tools/verifica/sanitizer.sh "$OUT/sanitizer"
passo campagna sh tools/verifica/campagna.sh "$OUT/campagna"
passo console sh tools/verifica/console.sh "$OUT/console"
echo "FINITO" >> "$R"

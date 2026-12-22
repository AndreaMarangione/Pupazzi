#!/bin/sh
# AddressSanitizer and UndefinedBehaviorSanitizer: a copy of the sources built with the sanitizers
# (core, test frontend and tests), then the tests, the scenarios of comune.sh, the LAN tests and the
# remote controller tests. Any report is an error.
#   tools/verifica/sanitizer.sh [OUT]      (default build/verifica/sanitizer)
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica/sanitizer}")
T="$OUT/albero"
rm -rf "$OUT"; mkdir -p "$T"
(cd "$ROOT" && cp -a Makefile src maps tools tests third_party lang "$T/")
SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -g"
make -s -j"$LAVORI" -C "$T" all build/native/test_audio CXX="g++ $SAN" CC="gcc $SAN" > "$OUT/build.log" 2>&1 || { echo "ERRORE: build (vedi $OUT/build.log)"; exit 2; }
export ASAN_OPTIONS=detect_leaks=1:abort_on_error=0:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
H="$T/build/native/host"; C="$T/build/native/pupazzi_libretro.so"
bad=0
check() {   # check NAME FILE...: sanitizer reports in the outputs?
  n=$1; shift
  if grep -a -l "ERROR: AddressSanitizer\|runtime error:\|ERROR: LeakSanitizer" "$@" > /dev/null 2>&1; then
    echo "  ERRORE $n: $(grep -a -h -m1 "ERROR: AddressSanitizer\|runtime error:\|ERROR: LeakSanitizer" "$@" | head -n 1)"; bad=$((bad + 1))
  else echo "  ok     $n"; fi
}
echo "prove:"
# Every test program of the Makefile (TESTS), the planets' too; test_raster wants its argument (below).
TPROGS=$(sed -n '/^TESTS :=/,/^$/p' "$ROOT/Makefile" | tr ' \\' '\n\n' | sed -n 's#^build/native/\(test_[a-z0-9_]*\)$#\1#p' | grep -v '^test_raster$')
[ -n "$TPROGS" ] || { echo "ERRORE: nessuna prova in TESTS del Makefile"; exit 2; }
# (0.12) As many at a time as processors (LAVORI=n), then the outcomes in order.
k=1
while [ "$k" -le "$LAVORI" ]; do
  printf '%s\n' $TPROGS | parte "$k" "$LAVORI" | while read -r t; do
    (cd "$T" && ./build/native/$t > "$OUT/$t.txt" 2>&1); echo $? > "$OUT/$t.rc"
  done &
  k=$((k + 1))
done
wait
for t in $TPROGS; do
  rc=$(cat "$OUT/$t.rc" 2>/dev/null || echo 99)
  [ "$rc" -eq 0 ] || { echo "  ERRORE $t: uscita $rc"; bad=$((bad + 1)); }
  check "$t" "$OUT/$t.txt"
done
(cd "$T" && ./build/native/test_raster 60 > "$OUT/test_raster.txt" 2>&1); check test_raster "$OUT/test_raster.txt"
(cd "$T" && mkdir -p build/wav && ./build/native/test_audio build/wav > "$OUT/test_audio.txt" 2>&1); check test_audio "$OUT/test_audio.txt"
echo "scenari:"
scenari > "$OUT/scenari.txt"
k=1
while [ "$k" -le "$LAVORI" ]; do
  parte "$k" "$LAVORI" < "$OUT/scenari.txt" | while IFS='|' read -r name frames envs in sav; do
    GIRA_SAV=$sav
    # ASan needs its own environment variables: gira() cleans the environment, so pass them in.
    gira "$OUT/$name" "$H" "$C" "$frames" "PUPAZZI_RENDERER=software ASAN_OPTIONS=$ASAN_OPTIONS UBSAN_OPTIONS=$UBSAN_OPTIONS $envs" "$in"
  done &
  k=$((k + 1))
done
wait
while IFS='|' read -r name frames envs in sav; do
  n=$(traccia "$OUT/$name" | wc -l)
  [ "$n" -eq "$frames" ] || { echo "  ERRORE $name: $n fotogrammi su $frames"; bad=$((bad + 1)); }
  check "$name" "$OUT/$name/host.txt"
done < "$OUT/scenari.txt"
echo "rete:"
(cd "$T" && HOST="$H" CORE="$C" OUT="$OUT/rete" TEMPO=30 sh tests/test_net.sh > "$OUT/rete.txt" 2>&1); rc=$?
[ $rc -eq 0 ] || { echo "  ERRORE test_net: uscita $rc ($(grep -c ERRORE "$OUT/rete.txt") errori)"; bad=$((bad + 1)); }
check test_net "$OUT/rete.txt" $(find "$OUT/rete" -name host.txt 2>/dev/null)
echo "comandi dalla rete:"
(cd "$T" && python3 tests/test_remote.py > "$OUT/remote.txt" 2>&1); rc=$?
[ $rc -eq 0 ] || { echo "  ERRORE test_remote: uscita $rc"; bad=$((bad + 1)); }
check test_remote "$OUT/remote.txt"
if [ $bad -ne 0 ]; then echo "SANITIZER: $bad ERRORI"; exit 1; fi
echo "SANITIZER: pulito"

#!/bin/sh
# The same game, bit for bit, with every compiler and on every processor: the scenarios of
# comune.sh with the system compiler (gcc), clang, the PC core (zig) and the console cores (ARM 32
# and 64 bit, run with qemu). Compares the game hash of every frame.
#   tools/verifica/stessa_partita.sh [OUT]      (default build/verifica/stessa_partita)
#   VARIANTI="clang pc" ...                     only some (default: clang pc arm32 arm64)
# Needs: clang++, ziglang 0.16.0 (make dist), qemu-user, libc6-armhf-cross, libc6-arm64-cross.
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica/stessa_partita}")
SYS32=${SYS32:-/usr/arm-linux-gnueabihf}; SYS64=${SYS64:-/usr/aarch64-linux-gnu}
cd "$ROOT" || exit 2
VARIANTI=${VARIANTI:-clang pc arm32 arm64}
make -s native tools clang pc console hosts-arm > /dev/null || { echo "ERRORE: build"; exit 2; }
# (0.12) As many scenarios at a time as processors (LAVORI=n): each job writes its lines in a file of its own, shown in order.
fai() {
  while IFS='|' read -r name frames envs in sav; do
    GIRA_SAV=$sav
    E="PUPAZZI_RENDERER=software PUPAZZI_RES=320 PUPAZZI_HUD=0 $envs"
    gira "$OUT/$name/gcc" "$ROOT/build/native/host" "$ROOT/build/native/pupazzi_libretro.so" "$frames" "$E" "$in"
    traccia "$OUT/$name/gcc" > "$OUT/$name/gcc.tr"
    n=$(wc -l < "$OUT/$name/gcc.tr")
    echo "$name: $n fotogrammi, ultimo: $(tail -n 1 "$OUT/$name/gcc.tr")"
    [ "$n" -eq "$frames" ] || { echo "  ERRORE: gcc ha fatto $n fotogrammi su $frames"; echo x >> "$OUT/falliti"; }
    for v in $VARIANTI; do
      case $v in
        clang) run="$ROOT/build/native/host"; core="$ROOT/build/clang/pupazzi_libretro.so" ;;
        pc)    run="$ROOT/build/native/host"; core="$ROOT/build/pc/pupazzi_libretro.so" ;;
        arm32) run="qemu-arm -L $SYS32 $ROOT/build/arm32/host"; core="$ROOT/build/arm32/pupazzi_libretro.so" ;;
        arm64) run="qemu-aarch64 -L $SYS64 $ROOT/build/arm64/host"; core="$ROOT/build/arm64/pupazzi_libretro.so" ;;
      esac
      gira "$OUT/$name/$v" "$run" "$core" "$frames" "$E" "$in"
      traccia "$OUT/$name/$v" > "$OUT/$name/$v.tr"
      if cmp -s "$OUT/$name/gcc.tr" "$OUT/$name/$v.tr"; then echo "  $v IDENTICO"
      else
        echo "  $v DIVERSO: prima riga diversa $(diff "$OUT/$name/gcc.tr" "$OUT/$name/$v.tr" | sed -n 2p)"; echo x >> "$OUT/falliti"
      fi
    done
  done
}
mkdir -p "$OUT"; rm -f "$OUT/falliti" "$OUT"/parte.*
k=1
while [ "$k" -le "$LAVORI" ]; do
  scenari | parte "$k" "$LAVORI" | fai > "$OUT/parte.$k" 2>&1 &
  k=$((k + 1))
done
wait
cat "$OUT"/parte.*
[ "$(cat "$OUT"/parte.* | grep -c "fotogrammi, ultimo")" -eq "$(scenari | wc -l)" ] || { echo "  ERRORE: mancano degli scenari"; echo x >> "$OUT/falliti"; }
if [ -f "$OUT/falliti" ]; then rm -f "$OUT/falliti"; echo "STESSA PARTITA: ERRORE"; exit 1; fi
echo "STESSA PARTITA: tutto identico"

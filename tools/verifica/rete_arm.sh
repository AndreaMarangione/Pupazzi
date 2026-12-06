#!/bin/sh
# LAN game between this PC (x86) and the console's cores (ARM 32 and 64 bit under qemu): the PC
# creates the game and waits for one console (crea:1), the ARM copy joins, both with an automatic player; the game hashes of the
# frames in common must be equal.
#   tools/verifica/rete_arm.sh [OUT] [FRAMES]
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica/rete_arm}"); N=${2:-2600}
SYS32=${SYS32:-/usr/arm-linux-gnueabihf}; SYS64=${SYS64:-/usr/aarch64-linux-gnu}
bad=0; port=56610
for a in arm32 arm64; do
  case $a in
    arm32) run="qemu-arm -L $SYS32 $ROOT/build/arm32/host" ;;
    arm64) run="qemu-aarch64 -L $SYS64 $ROOT/build/arm64/host" ;;
  esac
  E="PUPAZZI_RENDERER=software PUPAZZI_RES=320 PUPAZZI_HUD=0 PUPAZZI_BOT=1 PUPAZZI_RETE_PORTA=$port PUPAZZI_RETE_ATTESA=120"
  # The emulated copy is slow: both run at 20 frames per second so that it keeps up.
  gira "$OUT/$a/pc" "$ROOT/build/native/host" "$ROOT/build/native/pupazzi_libretro.so" "$N" "$E PUPAZZI_RETE=crea:1" "" --tempo 20 &
  sleep 1
  gira "$OUT/$a/console" "$run" "$ROOT/build/$a/pupazzi_libretro.so" $((N - 100)) "$E PUPAZZI_RETE=unisciti" "" --tempo 20 &
  wait
  for x in pc console; do
    sed -n 's/.*rete traccia \([0-9]*\) \([0-9a-f]*\).*/\1 \2/p' "$OUT/$a/$x/pupazzi_log.txt" | sort -k1,1 > "$OUT/$a/$x.tr"
  done
  res=$(join "$OUT/$a/pc.tr" "$OUT/$a/console.tr" | awk '{n++; if ($2 != $3) d++} END {printf "%d %d", n, d + 0}')
  n=${res% *}; d=${res#* }
  if [ "$d" -ne 0 ] || [ "$n" -lt $((N / 2)) ]; then echo "$a: ERRORE, $d fotogrammi diversi su $n in comune"; bad=1
  else echo "$a: $n fotogrammi in comune, tutti uguali"; fi
  port=$((port + 20))
done
[ $bad -eq 0 ] && echo "RETE x86-ARM: a posto" || { echo "RETE x86-ARM: ERRORE"; exit 1; }

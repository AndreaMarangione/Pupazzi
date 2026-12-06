#!/bin/sh
# The console's launch script (pupazzi/run.sh, the one behind the menu entry) run inside a copy of
# the console's firmware with the console's own 32-bit RetroArch, emulated with qemu: the core loads
# in the real frontend, the game runs for a while and closes, saves go where the console puts them,
# saves of older versions are read. With the software renderer ("run.sh sw"): under emulation there
# is no GPU and no screen (the menu entry itself, Pupazzi.sh, only calls "run.sh gpu").
#   tools/verifica/console.sh [OUT]       (default build/verifica/console; needs make dist first)
#   FIRMWARE=/path/to/root                root filesystem of the console (rootfs partition of the
#                                         Stock OS MOD image, with the appfs partition in mnt/vendor)
# Needs root, qemu-user-static and binfmt_misc. Safety rules: the firmware's programs run only
# emulated, inside a chroot on an overlay (the copy is never written), without network, with an
# empty environment, as the user nobody; the binfmt handlers are registered only for the duration
# of the test.
. "$(dirname "$0")/comune.sh"
OUT=$(assoluto "${1:-$ROOT/build/verifica/console}")
FIRMWARE=${FIRMWARE:-/home/claude/firmware/devroot}
FRAMES=${FRAMES:-600}
[ -d "$FIRMWARE/mnt/vendor/deep/retro" ] || { echo "saltata: manca la copia del firmware ($FIRMWARE)"; exit 0; }
[ -d "$ROOT/dist/APPS/pupazzi/arm32" ] || { echo "ERRORE: manca dist/ (make dist)"; exit 2; }
[ -x /usr/bin/qemu-arm-static ] && [ -x /usr/bin/qemu-aarch64-static ] || { echo "ERRORE: manca qemu-user-static"; exit 2; }
rm -rf "$OUT"; mkdir -p "$OUT"

BM=/proc/sys/fs/binfmt_misc
mounted_here=0
binfmt_on() {
  if ! [ -f $BM/register ]; then mount -t binfmt_misc binfmt_misc $BM || { echo "ERRORE: binfmt_misc"; exit 2; }; mounted_here=1; fi
  # The magic strings are written as they are (the kernel reads the \x escapes): no printf, no echo -e.
  [ -f $BM/pupazzi-arm ] || cat > $BM/register <<'EOF'
:pupazzi-arm:M::\x7fELF\x01\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\x28\x00:\xff\xff\xff\xff\xff\xff\xff\x00\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff\xff:/usr/bin/qemu-arm-static:F
EOF
  [ -f $BM/pupazzi-arm64 ] || cat > $BM/register <<'EOF'
:pupazzi-arm64:M::\x7fELF\x02\x01\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x02\x00\xb7\x00:\xff\xff\xff\xff\xff\xff\xff\x00\xff\xff\xff\xff\xff\xff\xff\xff\xfe\xff\xff\xff:/usr/bin/qemu-aarch64-static:F
EOF
}
binfmt_off() {
  for h in pupazzi-arm pupazzi-arm64; do [ -f $BM/$h ] && echo -1 > $BM/$h; done
  [ $mounted_here = 1 ] && umount $BM
}
trap binfmt_off EXIT INT TERM

# prova NAME SAVES_RA(0|1) [file of saves to put in saves_RA/Pupazzi/ ...]
prova() {
  name=$1; ra=$2; shift 2
  D="$OUT/$name"; mkdir -p "$D/upper" "$D/work" "$D/root"
  U="$D/upper"
  mkdir -p "$U/mnt/mmc/Roms" "$U/tmp" "$U/.config/retroarch"
  cp -r "$ROOT/dist/APPS" "$U/mnt/mmc/Roms/APPS"
  chmod -R a+rwX "$U/mnt/mmc" "$U/tmp" "$U/.config"; chmod 1777 "$U/tmp"
  # The console's configuration, without video, sound and pads (there are none here).
  { grep -a -v -E '^(video_driver|audio_driver|input_driver|input_joypad_driver|menu_driver|video_threaded)[[:space:]]*=' "$FIRMWARE/mnt/vendor/deep/retro/retroarch.cfg"
    printf 'video_driver = "null"\naudio_driver = "null"\ninput_driver = "null"\ninput_joypad_driver = "null"\nmenu_driver = "null"\nvideo_threaded = "false"\n'
  } > "$U/.config/retroarch/retroarch.cfg"
  if [ "$ra" = 1 ]; then
    mkdir -p "$U/mnt/mmc/saves_RA/Pupazzi"
    for f in "$@"; do cp "$f" "$U/mnt/mmc/saves_RA/Pupazzi/"; done
    chmod -R a+rwX "$U/mnt/mmc/saves_RA"
  fi
  timeout -k 30 "${TMO:-3000}" unshare -n -m sh -c '
    mount -t overlay overlay -o "lowerdir=$1,upperdir=$2/upper,workdir=$2/work" "$2/root" || exit 97
    mount -t proc proc "$2/root/proc"; mount -t tmpfs -o mode=755 tmpfs "$2/root/dev"
    for n in null zero urandom; do : > "$2/root/dev/$n"; mount --bind /dev/$n "$2/root/dev/$n"; done
    cd / && exec chroot --userspec=65534:65534 "$2/root" /usr/bin/env -i PATH=/usr/sbin:/usr/bin:/sbin:/bin \
      PUPAZZI_FRAMES=$3 PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=1 PUPAZZI_REMOTO=0 /bin/bash /mnt/mmc/Roms/APPS/pupazzi/run.sh sw
  ' sh "$FIRMWARE" "$D" "$FRAMES" > "$D/uscita.txt" 2>&1 < /dev/null
  rc=$?
  O="$U/mnt/mmc/Roms/APPS/pupazzi/out"; L="$O/pupazzi_log.txt"
  echo "== $name: uscita $rc; $(tail -n 1 "$O/avvio.log" 2>/dev/null | cut -c21-140)"
  grep -a -E "=== pupazzi|salvataggio:|fine sessione|ERRORE" "$L" 2>/dev/null | sed 's/^[0-9.]* *//' | cut -c1-150 | sed 's/^/   /'
  find "$U/mnt/mmc" -name '*.sav' 2>/dev/null | sed "s|$U||" | sort | sed 's/^/   /'
  ok=1
  grep -a -q "fine sessione" "$L" 2>/dev/null || { echo "   ERRORE: la sessione non e'"' finita bene'; ok=0; }
  n=$(sed -n 's/.*fine sessione dopo \([0-9]*\) fotogrammi.*/\1/p' "$L" 2>/dev/null | tail -n 1)
  [ "${n:-0}" -ge "$FRAMES" ] || { echo "   ERRORE: solo ${n:-0} fotogrammi su $FRAMES"; ok=0; }
  grep -a -q "ERRORE" "$L" 2>/dev/null && ok=0
  [ $ok = 1 ] || echo x >> "$OUT/falliti"
}

binfmt_on
S="$OUT/salvataggi"; mkdir -p "$S/v04" "$S/v053" "$S/v056"
printf '# Pupazzi - salvataggio\nversione=1\nmappe_sbloccate=4\nstoria_vista=1\nmira.1=0\nmira.2=1\nantialias=1\nvolume_musica=1\nvolume_effetti=7\nstelle.prateria1=7\nstelle.prateria2=7\n' > "$S/v04/pupazzi.sav"
printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\nlingua=es\nmira.1=1\nantialias=1\nvolume_musica=5\nvolume_effetti=8\n' > "$S/v053/pupazzi.sav"
printf '# Pupazzi: partita.\nversione=1\nstoria_pianeti=1\nmappe.terra=4\ngiro.terra=2\nstelle.terra1=7\nstelle.terra2=3\ntempo=4321\n' > "$S/v053/partita1.sav"
printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\nlingua=it\nmira.1=1\nantialias=1\nvolume_musica=5\nvolume_effetti=8\ntelecamera_distanza=2\ntelecamera_inclinazione=-2\nrisoluzione=1280\ndettagli=0\nmargine_tv=2\n' > "$S/v056/pupazzi.sav"
printf '# Pupazzi: partita.\nversione=1\nnome=PROVA\nid=0123456789abcdef\nmappe.terra=4\ngiro.terra=2\nstelle.terra1=7\nstelle.terra2=3\ntempo=4321\n' > "$S/v056/partita1.sav"
prova nuova 1
prova senza_saves_ra 0
prova da_04 1 "$S/v04/pupazzi.sav"
prova da_053 1 "$S/v053/pupazzi.sav" "$S/v053/partita1.sav"
prova da_056 1 "$S/v056/pupazzi.sav" "$S/v056/partita1.sav"
if [ -f "$OUT/falliti" ]; then echo "CONSOLE: ERRORE"; exit 1; fi
echo "CONSOLE: a posto"

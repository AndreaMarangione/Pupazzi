# Shared by the scripts of tools/verifica (sourced, not run): paths, scenarios, one run of the game.
# The scenarios are the same for every check, so that "same game" always means the same thing.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
HOST=${HOST:-$ROOT/build/native/host}
CORE=${CORE:-$ROOT/build/native/pupazzi_libretro.so}
# Output folders are used after a cd: always absolute.
assoluto() { case $1 in /*) echo "$1" ;; *) echo "$(pwd)/$1" ;; esac; }

# Scenario table: name | frames | environment | buttons (--in of tools/host.cpp; empty: none) | saves
# to start from (empty: none).
# The menu ones go through the real menus with written buttons; the others start straight in a map
# with automatic players. Keep the names: riferimento.sh compares runs of different versions by name.
MENU="0:A@30-31,0:START@80-81,0:A@130-131,0:A@180-181,0:A@240-241,0:A@320-321,0:A@420-421,0:A@450-451"
PLAY="0:ly=-1@480-700,0:rx=0.7@500-900,0:ry=-0.7@500-900,0:R@520-880,0:R2@600-610,0:L2@650-652,0:lx=1@700-800"
PAUSE="0:START@900-902,0:DOWN@915-916,0:DOWN@925-926,0:DOWN@935-936,0:A@945-946,0:RIGHT@960-961,0:DOWN@970-971,0:RIGHT@980-981,0:B@1000-1001,0:START@1020-1022"
AFTER="0:ly=-1@1040-1400,0:R@1040-1400,0:L@1200-1202,0:lx=-1@1250-1400"
# (0.15) Contro through the menus: COME SI GIOCA?, CONTRO, the third arena, one player (the other three are the computer), the pause.
DUEL="0:A@30-31,0:START@80-81,0:RIGHT@110-111,0:A@130-131,0:RIGHT@150-151,0:RIGHT@165-166,0:A@200-201,0:A@250-251,0:UP@280-281,0:A@320-321"
DUEL2="0:lx=1@700-760,0:rx=1@740-1400,0:R@760-1390,0:R2@900-910,0:L@1100-1104,0:START@1450-1452,0:DOWN@1465-1466,0:START@1480-1482,0:lx=-1@1500-1600"
scenari() {
  cat <<SCN
bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=1|
bot4_m2|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=2|
bot4_m3|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=3|
boss4|2500|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=4|
bot1_lungo|6000|PUPAZZI_BOT=1 PUPAZZI_GIOCATORI=1 PUPAZZI_MAPPA=1|
umano|1500|PUPAZZI_LINGUA=it|$MENU,$PLAY,$PAUSE,$AFTER
menu_hi|1500|PUPAZZI_LINGUA=hi|$MENU,$PLAY,$PAUSE,$AFTER
menu_ja|700|PUPAZZI_LINGUA=ja|$MENU,0:ly=-1@480-690
intera_m1|11000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=1||livelli
intera_m2|12500|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=2||livelli
intera_m3|10500|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=3||livelli
luna_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=5||luna
luna_boss4|2500|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=8||luna
marte_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=9||marte
marte_boss4|2500|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=12||marte
venere_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=13||venere
venere_boss4|2500|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=16||venere
mercurio_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=17||mercurio
mercurio_boss4|3400|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=20||mercurio
mercurio_lesto|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=18 PUPAZZI_PERSONAGGI=41||mercurio
giove_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=21||giove
giove_boss4|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=24||giove
giove_nembo|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=22 PUPAZZI_PERSONAGGI=51||giove
saturno_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=25||saturno
saturno_boss4|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=28||saturno
saturno_anello|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=26 PUPAZZI_PERSONAGGI=61||saturno
urano_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=29||urano
urano_boss4|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=32||urano
urano_rotolo|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=31 PUPAZZI_PERSONAGGI=71||urano
nettuno_bot2|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=33||nettuno
nettuno_boss4|3000|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=36||nettuno
nettuno_marea|3000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=35 PUPAZZI_PERSONAGGI=81||nettuno
contro|2500|PUPAZZI_LINGUA=it|$DUEL,$DUEL2|
contro_venere|7900|PUPAZZI_BOT=4 PUPAZZI_GIOCATORI=4 PUPAZZI_MAPPA=40 PUPAZZI_PERSONAGGI=0578||nettuno
contro_saturno|4000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=43||nettuno
contro_nettuno|4000|PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=45||nettuno
SCN
}
# The "intera" ones (0.6) play a whole map: the task of zone 2, the mini-boss, the end of the map
# with the experience, and they start from a save with heroes of different levels (5th field).
# The "luna" ones (0.7): the first map of the Moon and the worm's arena (maps 5 and 8), from a save
# where the gladiator has been beaten and the Moon is open. The "marte" ones (0.8): the first map of
# Mars (a sand storm comes within the 3000 frames) and the arena of Phobos and Deimos (maps 9 and 12),
# from a save where the Earth and the Moon are done and Mars is open. The "venere" ones (0.9): the first map
# of Venus (the lava rises within the 3000 frames, and the bots walk by the lava) and the dragon's arena
# (maps 13 and 16), from a save where the Earth, the Moon and Mars are done and Venus is open. The "mercurio" ones
# (0.10): the first map of Mercury (the sun comes within the 3000 frames, and the bots go into the shade), the arena of
# the winged messenger (maps 17 and 20) and Il Terminatore with Lesto (map 18: Lesto and Mochi, the night side), from a
# save where the Earth, the Moon, Mars and Venus are done and Mercury is open. The "giove" ones (0.11): the first map of
# Jupiter (a gust comes within the 3000 frames, the bots go into the shelter and take an updraft), the arena of the Great
# Red Spot (maps 21 and 24) and Le Aurore with Nembo (map 22: Nembo and Mochi), from a save where the Earth, the Moon,
# Mars, Venus and Mercury are done and Jupiter is open. The "saturno" ones (0.12): the first map of Saturn (the blocks of the
# rings slide all the time), the arena of the Guardian of the Rings (maps 25 and 28) and Encelado with Anello (map 26: Anello
# and Mochi among six blocks), from a save where every planet up to Jupiter is done and Saturn is open. The "urano" ones (0.13): the
# first map of Uranus (the slick ice), the arena of the methane yeti (maps 29 and 32) and Miranda with Rotolo (map 31: Rotolo and Mochi),
# from a save where every planet up to Saturn is done and Uranus is open. The "nettuno" ones (0.14): the first map of Neptune (the
# currents and the tide), the arena of the Kraken (maps 33 and 36) and La Macchia Scura with Marea (map 35: Marea and Mochi), from a
# save where every planet up to Uranus is done and Neptune is open. The "contro" ones (0.15): a match on Mars through the menus, one player and
# three computers; a whole match on Venus with four heroes of the later planets; the blocks of Saturn and the currents of Neptune (maps 40,
# 43 and 45: the arenas come after the maps of the campaign).

# Saves a scenario starts from: salva_NAME DIR writes them before the run.
salva_livelli() {   # Astro level 4, Mochi 6, Marzio 3, Zolfo 10: level cards and multipliers in play
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=LIVELLI\nmappe.terra=4\ngiro.terra=1\nesperienza.astro=1000\nesperienza.mochi=2100\nesperienza.marzio=600\nesperienza.zolfo=5400\n' > "$1/partita1.sav"
}

salva_luna() {      # the Earth done (its boss beaten), the Moon open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=LUNA\nmappe.terra=4\nmappe.luna=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

salva_marte() {     # (0.8) the Earth and the Moon done (their bosses beaten), Mars open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=MARTE\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

salva_venere() {    # (0.9) the Earth, the Moon and Mars done (their bosses beaten), Venus open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=VENERE\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

salva_mercurio() {  # (0.10) the Earth, the Moon, Mars and Venus done (their bosses beaten), Mercury open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=MERCURIO\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

salva_giove() {     # (0.11) the Earth, the Moon, Mars, Venus and Mercury done (their bosses beaten), Jupiter open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=GIOVE\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

salva_saturno() {   # (0.12) every planet up to Jupiter done (their bosses beaten), Saturn open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=SATURNO\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\ngiro.terra=1\n' > "$1/partita1.sav"
}
salva_urano() {     # (0.13) every planet up to Saturn done (their bosses beaten), Uranus open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=URANO\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\nmappe.urano=4\ngiro.terra=1\n' > "$1/partita1.sav"
}
salva_nettuno() {   # (0.14) every planet up to Uranus done (their bosses beaten), Neptune open with all its maps
  printf '# Pupazzi: impostazioni.\nversione=1\nsalvataggi=1\n' > "$1/pupazzi.sav"
  printf '# Pupazzi: partita.\nversione=1\nnome=NETTUNO\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\nmappe.urano=4\nmappe.nettuno=4\ngiro.terra=1\n' > "$1/partita1.sav"
}

# gira DIR "RUNNER" CORE FRAMES "ENV" "IN" [host options...]: one run with a clean environment (with
# GIRA_SAV=NAME it starts from the saves of salva_NAME); the
# log (with the game hash of every frame, PUPAZZI_TRACE=1) ends up in DIR/pupazzi_log.txt.
gira() {
  g_dir=$1; g_run=$2; g_core=$3; g_frames=$4; g_env=$5; g_in=$6; shift 6
  rm -rf "$g_dir"; mkdir -p "$g_dir/sav"
  [ -n "${GIRA_SAV:-}" ] && "salva_$GIRA_SAV" "$g_dir/sav"
  set -- --frames "$g_frames" --quiet "$@"
  [ -n "$g_in" ] && set -- "$@" --in "$g_in"
  # shellcheck disable=SC2086
  (cd "$g_dir" && env -i PATH=/usr/bin:/bin HOME=/tmp PUPAZZI_REMOTO=0 PUPAZZI_OUT="$g_dir" PUPAZZI_SALVATAGGI="$g_dir/sav" \
     PUPAZZI_TRACE=1 PUPAZZI_AA_ADATTA=0 $g_env $g_run "$g_core" "$@" > "$g_dir/host.txt" 2>&1)
}
# (0.12) Part P of N of a list on standard input, one line every N: to share it among as many jobs as processors (what does not
# depend on time only: never the LAN checks).
parte() { awk -v p="$1" -v n="$2" 'NR % n == p % n'; }
LAVORI=${LAVORI:-$(nproc 2>/dev/null || echo 1)}

# Game hashes of a run, one per line.
traccia() { grep -a "traccia [0-9]" "$1/pupazzi_log.txt" | sed 's/.*\(traccia [0-9]* [0-9a-f]*\).*/\1/'; }

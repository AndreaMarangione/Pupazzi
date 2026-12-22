#!/bin/sh
# Tests of the LAN game (0.5.4): several copies of the game on this machine, talking to each other
# with UDP messages (ports from 56410 up, so as not to touch the real ones). Each copy drives its
# player with the computer (PUPAZZI_BOT=1) and writes the game hash to the log at every frame
# (PUPAZZI_TRACE=1): they must be equal on all copies, frame by frame.
#
#   sh tests/test_net.sh            all the tests (a few minutes)
#   sh tests/test_net.sh perdite    only that one (tre_console perdite scollegamento caduta
#                                   chi_crea_esce rifiuto fine_al_titolo quattro_console progressi
#                                   mappa_intera menu storia_prima salva_anche_qui livelli mercurio giove saturno urano nettuno)
#   TEMPO=60 sh tests/test_net.sh   frames per second of each copy (120: twice the real rate)
#   BASE=57010 sh tests/test_net.sh first UDP port, to run two of these at the same time on one machine
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
HOST=${HOST:-$ROOT/build/native/host}                   # other binaries (sanitizer): HOST=... CORE=...
CORE=${CORE:-$ROOT/build/native/pupazzi_libretro.so}
OUT=${OUT:-$ROOT/build/rete}
TEMPO=${TEMPO:-120}
BASE=${BASE:-56410}                                     # first UDP port (two runs at the same time: different BASE)
ONLY=${1:-}
FAILS=0
PIDS=""

[ -x "$HOST" ] && [ -f "$CORE" ] || { echo "manca $HOST o $CORE: make native tools"; exit 2; }

say() { printf '%s\n' "$*"; }
ok() { say "  ok     $*"; }
bad() { say "  ERRORE $*"; FAILS=$((FAILS + 1)); }

# start DIR FRAMES [VAR=value ...] [-- host options]: one copy in the background.
start() {
  dir=$1; frames=$2; shift 2
  rm -rf "$dir"; mkdir -p "$dir"
  envs=""; opts=""
  while [ $# -gt 0 ]; do
    if [ "$1" = "--" ]; then shift; opts="$*"; break; fi
    envs="$envs $1"; shift
  done
  # shellcheck disable=SC2086
  env PUPAZZI_OUT="$dir" PUPAZZI_SALVATAGGI="$dir" PUPAZZI_RES=320 PUPAZZI_HUD=0 PUPAZZI_TRACE=1 $envs \
    "$HOST" "$CORE" --frames "$frames" --tempo "$TEMPO" --quiet $opts > "$dir/host.txt" 2>&1 &
  PIDS="$PIDS $!"
  LASTPID=$!
}

wait_all() {
  for p in $PIDS; do wait "$p" 2>/dev/null; done
  PIDS=""
}

log() { cat "$1/pupazzi_log.txt" 2>/dev/null; }

# The last frame of the game in the network of a copy (its "rete traccia N" lines), and the lines of its log that match the
# extended regular expression $2 and were written while it played the frames of the network game up to $3 (each one after the
# "rete traccia N" of the frame before). The copies stop at different frames, and the one that stays goes on alone: two logs
# are compared only as far as both have played together. nlines: how many lines in a list of them.
last_net() { log "$1" | sed -n 's/.*rete traccia \([0-9]*\) .*/\1/p' | sort -n | tail -n 1; }
lines_upto() {
  log "$1" | grep -a -E -- "rete traccia [0-9]+|$2" | awk -v n="$3" '
    match($0, /rete traccia [0-9]+/) { cur = substr($0, RSTART + 13, RLENGTH - 13) + 0; next }
    { if (cur + 1 <= n) print }'
}
nlines() { printf '%s\n' "$1" | grep -c .; }
both_upto() { la=$(last_net "$1"); lb=$(last_net "$2"); la=${la:-0}; lb=${lb:-0}; echo $((la < lb ? la : lb)); }

# Hashes of two copies: frames in common and how many differ; at least MIN in common.
same() {
  a=$1; b=$2; min=$3
  log "$a" | sed -n 's/.*rete traccia \([0-9]*\) \([0-9a-f]*\).*/\1 \2/p' | sort -k1,1 > "$a/tr.txt"
  log "$b" | sed -n 's/.*rete traccia \([0-9]*\) \([0-9a-f]*\).*/\1 \2/p' | sort -k1,1 > "$b/tr.txt"
  res=$(join "$a/tr.txt" "$b/tr.txt" | awk '{n++; if ($2 != $3) { d++; if (!f) f = $1 } } END { printf "%d %d %d", n, d + 0, f + 0 }')
  n=${res%% *}; rest=${res#* }; d=${rest%% *}; first=${rest#* }
  if [ "$d" -ne 0 ]; then bad "$(basename "$a") e $(basename "$b"): $d fotogrammi diversi su $n (il primo: $first)"
  elif [ "$n" -lt "$min" ]; then bad "$(basename "$a") e $(basename "$b"): solo $n fotogrammi in comune (ne servono $min)"
  else ok "$(basename "$a") e $(basename "$b"): $n fotogrammi in comune, tutti uguali"; fi
}

has() {   # has DIR "text" "explanation"
  if log "$1" | grep -q -- "$2"; then ok "$3"; else bad "$3 (nel registro di $(basename "$1") manca \"$2\")"; fi
}

hasnt() {
  if log "$1" | grep -q -- "$2"; then bad "$3 (nel registro di $(basename "$1"): \"$(log "$1" | grep -m1 -- "$2")\")"; else ok "$3"; fi
}

want() { [ -z "$ONLY" ] || [ "$ONLY" = "$1" ]; }

BOT="PUPAZZI_BOT=1"

# 1) Three consoles with bots; player 2 pauses with START every now and then.
if want tre_console; then
  say "1) tre console, il giocatore 2 mette in pausa ogni tanto"
  D=$OUT/tre_console; P=PUPAZZI_RETE_PORTA=$((BASE + 0))
  start "$D/a" 3600 $P $BOT PUPAZZI_RETE=crea:2
  sleep 0.3
  start "$D/b" 3500 $P $BOT PUPAZZI_RETE=unisciti -- --in "0:START@1200-1202,0:START@1350-1352,0:START@1500-1502,0:START@1650-1652,0:START@1800-1802"
  sleep 0.3
  start "$D/c" 3500 $P $BOT PUPAZZI_RETE=unisciti
  wait_all
  has "$D/a" "si comincia con 3 console" "si comincia in tre"
  same "$D/a" "$D/b" 3000
  same "$D/a" "$D/c" 3000
  has "$D/a" "pausa (giocatore 2)" "lo START del giocatore 2 mette in pausa chi ha creato la partita"
  has "$D/c" "pausa (giocatore 2)" "... e anche la terza console"
  has "$D/a" "carte: si sceglie" "si arriva alle carte"
  for x in a b c; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
fi

# 2) Lost messages (20%) and delayed ones (10 to 50 ms) in both directions.
if want perdite; then
  say "2) due console, un messaggio su cinque perso e gli altri in ritardo da 10 a 50 ms"
  D=$OUT/perdite; P=PUPAZZI_RETE_PORTA=$((BASE + 10)); L="PUPAZZI_RETE_PERDITA=20 PUPAZZI_RETE_RITARDO=10+40"
  start "$D/a" 3600 $P $BOT $L PUPAZZI_RETE=crea:1
  sleep 0.3
  start "$D/b" 3500 $P $BOT $L PUPAZZI_RETE=unisciti
  wait_all
  same "$D/a" "$D/b" 3000
  has "$D/b" "rimasta senza fotogrammi" "statistiche della rete di chi si e' unito nel registro"
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
fi

# 3) A console leaves (the game is closed): its hero leaves the game, the others carry on.
if want scollegamento; then
  say "3) tre console, la terza esce a meta'"
  D=$OUT/scollegamento; P=PUPAZZI_RETE_PORTA=$((BASE + 20))
  start "$D/a" 3600 $P $BOT PUPAZZI_RETE=crea:2
  sleep 0.3
  start "$D/b" 3800 $P $BOT PUPAZZI_RETE=unisciti
  sleep 0.3
  start "$D/c" 1600 $P $BOT PUPAZZI_RETE=unisciti
  wait_all
  has "$D/a" "giocatore 3 (.*) esce dalla partita" "chi ha creato la partita vede uscire il giocatore 3"
  has "$D/b" "la console del giocatore 3 non c'e' piu'" "anche l'altra console"
  same "$D/a" "$D/b" 3000
  same "$D/a" "$D/c" 1200
  hasnt "$D/a" "si continua da soli" "chi ha creato la partita non resta solo (la seconda console c'e' ancora)"
fi

# 4) A console switches off suddenly: after 2 seconds without messages it leaves.
if want caduta; then
  say "4) tre console, la terza si spegne di colpo"
  D=$OUT/caduta; P=PUPAZZI_RETE_PORTA=$((BASE + 30)); W=PUPAZZI_RETE_ATTESA=2000
  start "$D/a" 3600 $P $BOT $W PUPAZZI_RETE=crea:2
  sleep 0.3
  start "$D/b" 3500 $P $BOT $W PUPAZZI_RETE=unisciti
  sleep 0.3
  start "$D/c" 3500 $P $BOT $W PUPAZZI_RETE=unisciti
  CPID=$LASTPID
  sleep 14
  kill -9 "$CPID" 2>/dev/null
  wait_all
  has "$D/a" "giocatore 3 non risponde" "chi ha creato la partita si accorge che il giocatore 3 non risponde"
  has "$D/b" "la console del giocatore 3 non c'e' piu'" "il suo eroe esce anche sull'altra console"
  same "$D/a" "$D/b" 3000
fi

# 5) The host leaves: the others go back to the title screen.
if want chi_crea_esce; then
  say "5) esce chi ha creato la partita"
  D=$OUT/chi_crea_esce; P=PUPAZZI_RETE_PORTA=$((BASE + 40))
  start "$D/a" 1500 $P $BOT PUPAZZI_RETE=crea:1
  sleep 0.3
  start "$D/b" 2200 $P $BOT PUPAZZI_RETE=unisciti
  wait_all
  has "$D/b" "partita in rete finita su questa console: si torna al titolo" "l'altra console torna al titolo"
  same "$D/a" "$D/b" 1200
fi

# 6) Different version: the host does not let it in.
if want rifiuto; then
  say "6) versione diversa"
  D=$OUT/rifiuto; P=PUPAZZI_RETE_PORTA=$((BASE + 50))
  start "$D/a" 600 $P PUPAZZI_RETE=crea:1
  sleep 0.3
  start "$D/b" 500 $P PUPAZZI_RETE=unisciti! PUPAZZI_RETE_VERSIONE=0.0.1
  wait_all
  has "$D/a" "ha la versione 0.0.1 (qui" "chi ha creato la partita rifiuta la versione 0.0.1"
  has "$D/b" "la partita non mi fa entrare" "l'altra console lo sa"
  hasnt "$D/a" "si comincia" "e la partita non comincia"
fi

# 7) Ending the LAN game from COME SI GIOCA? (B, then A): all at the title screen on the same frame.
if want fine_al_titolo; then
  say "7) fine da COME SI GIOCA? (B e poi A su chi ha creato la partita)"
  D=$OUT/fine_al_titolo; P=PUPAZZI_RETE_PORTA=$((BASE + 60))
  start "$D/a" 1000 $P PUPAZZI_RETE=crea:1 -- --in "0:B@600-602,0:A@660-662"
  sleep 0.3
  start "$D/b" 1000 $P PUPAZZI_RETE=unisciti
  wait_all
  has "$D/a" "partita in rete finita da COME SI GIOCA" "B e poi A finiscono la partita in rete"
  has "$D/a" "torna al titolo (fotogramma" "chi l'ha creata torna al titolo"
  has "$D/b" "partita finita al fotogramma" "l'altra console ci arriva da sola"
  ta=$(log "$D/a" | sed -n 's/.*torna al titolo (fotogramma \([0-9]*\)).*/\1/p' | head -1)
  tb=$(log "$D/b" | sed -n 's/.*partita finita al fotogramma \([0-9]*\).*/\1/p' | head -1)
  if [ -n "$ta" ] && [ "$ta" = "$tb" ]; then ok "allo stesso fotogramma ($ta)"; else bad "fotogrammi diversi: $ta e $tb"; fi
  same "$D/a" "$D/b" 50
fi

# 8) Four consoles.
if want quattro_console; then
  say "8) quattro console"
  D=$OUT/quattro_console; P=PUPAZZI_RETE_PORTA=$((BASE + 70))
  start "$D/a" 2700 $P $BOT PUPAZZI_RETE=crea:3
  for x in b c d; do sleep 0.3; start "$D/$x" 2600 $P $BOT PUPAZZI_RETE=unisciti; done
  wait_all
  has "$D/a" "si comincia con 4 console" "si comincia in quattro"
  for x in b c d; do same "$D/a" "$D/$x" 2200; done
fi

# 9) The progress is the host's (here round 2 of Earth; since 0.6 the experience of its heroes too:
# Astro at level 3, Mochi at level 6): the other consoles play with it, whatever they have in their
# own saves.
if want progressi; then
  say "9) i progressi di chi crea la partita"
  D=$OUT/progressi; P=PUPAZZI_RETE_PORTA=$((BASE + 80))
  start "$D/a" 1500 $P $BOT PUPAZZI_RETE=crea:1
  printf 'versione=2\nnome=CASA\nmappe.terra=4\ngiro.terra=2\nstelle.terra2=7\nesperienza.astro=600\nesperienza.mochi=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 1400 $P $BOT PUPAZZI_RETE=unisciti
  printf 'versione=2\nnome=MIA\nesperienza.astro=5400\nesperienza.zolfo=5400\n' > "$D/b/partita1.sav"
  cp "$D/b/partita1.sav" "$D/b/prima.sav"
  wait_all
  has "$D/a" "=== mappa 1: Le Piramidi (TERRA, giro 2) ===" "chi crea gioca al giro 2"
  has "$D/b" "=== mappa 1: Le Piramidi (TERRA, giro 2) ===" "... e anche l'altra console"
  has "$D/a" "livelli degli eroi in questa mappa: ASTRO 3, MOCHI 6, MARZIO 1, ZOLFO 1" "chi crea gioca con i livelli dei suoi eroi (Astro 3, Mochi 6)"
  has "$D/b" "livelli degli eroi in questa mappa: ASTRO 3, MOCHI 6, MARZIO 1, ZOLFO 1" "... e l'altra console con gli stessi, non con i suoi (Astro e Zolfo al 10)"
  hasnt "$D/b" "livelli degli eroi in questa mappa: ASTRO 10" "l'esperienza della console che si unisce non conta"
  if cmp -s "$D/b/partita1.sav" "$D/b/prima.sav"; then ok "il salvataggio della console che si unisce resta com'era"
  else bad "il salvataggio della console che si unisce e' cambiato"; fi
  same "$D/a" "$D/b" 1100
fi

# 10) A whole map with four consoles: the stars are saved on the host and (0.5.6) on the console
# that joined saving it too (d: in its first free slot, the 2nd), not on the others.
if want mappa_intera; then
  say "10) una mappa intera in quattro, poi le stelle"
  D=$OUT/mappa_intera; P=PUPAZZI_RETE_PORTA=$((BASE + 90))
  start "$D/a" 10000 $P $BOT PUPAZZI_RETE=crea:3
  printf 'versione=2\nnome=CASA\n' > "$D/a/partita1.sav"
  for x in b c d; do
    sleep 0.3
    if [ $x = d ]; then start "$D/$x" 9800 $P $BOT PUPAZZI_RETE=unisciti+salva; else start "$D/$x" 9800 $P $BOT PUPAZZI_RETE=unisciti; fi
    printf 'versione=2\nnome=MIA\nmappe.terra=1\n' > "$D/$x/partita1.sav"
    cp "$D/$x/partita1.sav" "$D/$x/prima.sav"
  done
  wait_all
  has "$D/a" "mappa 1 (Le Piramidi) completata" "la mappa finisce"
  has "$D/c" "mappa 1 (Le Piramidi) completata" "... anche sulle altre console"
  same "$D/a" "$D/b" 9000
  same "$D/a" "$D/c" 9000
  same "$D/a" "$D/d" 9000
  if grep -q "stelle.terra1=" "$D/a/partita1.sav"; then ok "le stelle si salvano su chi ha creato la partita"
  else bad "nel salvataggio di chi ha creato la partita mancano le stelle della mappa 1"; fi
  for x in b c d; do
    if cmp -s "$D/$x/partita1.sav" "$D/$x/prima.sav"; then ok "il salvataggio 1 della console $x resta com'era"
    else bad "il salvataggio 1 della console $x e' cambiato"; fi
  done
  ida=$(sed -n 's/^id=//p' "$D/a/partita1.sav"); sa=$(sed -n 's/^stelle.terra1=//p' "$D/a/partita1.sav")
  idd=$(sed -n 's/^id=//p' "$D/d/partita2.sav" 2>/dev/null); sd=$(sed -n 's/^stelle.terra1=//p' "$D/d/partita2.sav" 2>/dev/null)
  if [ -n "$ida" ] && [ "$ida" = "$idd" ] && [ -n "$sa" ] && [ "$sa" = "$sd" ] && grep -q "^nome=CASA" "$D/d/partita2.sav"; then
    ok "la console d l'ha salvata anche lei, nel posto 2: stessa partita ($ida), stesse stelle ($sa)"
  else bad "la console d: posto 2 con id '$idd' e stelle '$sd' (chi l'ha creata: '$ida', '$sa')"; fi
  if [ ! -f "$D/b/partita2.sav" ] && [ ! -f "$D/c/partita2.sav" ]; then ok "le console b e c non l'hanno salvata"
  else bad "le console b o c hanno un salvataggio 2"; fi
  # 0.6: the experience of the finished map goes to the four heroes, the same on every console, and
  # it is saved like the stars (on the host and on the console that saves the game too). The map
  # that follows is left by each console at a frame of its own, with the heroes still in the game
  # there: that part can differ, and every console saves what it gave (the last total in its log).
  xp4() { log "$1" | grep -a "esperienza: " | head -4 | sed 's/.*esperienza: //' | tr '\n' ';'; }
  ea=$(xp4 "$D/a"); ec=$(xp4 "$D/c"); ed=$(xp4 "$D/d")
  if [ "$(printf '%s' "$ea" | tr -cd ';' | wc -c)" -eq 4 ] && [ "$ea" = "$ec" ] && [ "$ea" = "$ed" ]; then
    ok "mappa finita: ogni console ha dato ai quattro eroi la stessa esperienza ($(printf '%s' "$ea" | cut -d';' -f1), ...)"
  else bad "esperienza della mappa finita diversa tra le console: '$ea', '$ec' e '$ed'"; fi
  for x in a d; do
    if [ $x = a ]; then f="$D/a/partita1.sav"; else f="$D/d/partita2.sav"; fi
    w=""; n=0
    for h in astro mochi marzio zolfo; do
      H=$(printf '%s' $h | tr a-z A-Z)
      t=$(log "$D/$x" | grep -a "esperienza: $H +" | tail -1 | sed 's/.*(\([0-9]*\)[,)].*/\1/')
      v=$(sed -n "s/^esperienza\.$h=//p" "$f" 2>/dev/null)
      if [ -n "$t" ] && [ "$t" = "$v" ] && [ "$v" -gt 0 ]; then n=$((n + 1)); else w="$w $h: registro '$t', salvataggio '$v';"; fi
    done
    if [ $n -eq 4 ]; then ok "console $x: l'esperienza data ai quattro eroi e' nel salvataggio ($(grep '^esperienza\.' "$f" | sort | tr '\n' ' '))"
    else bad "console $x: esperienza nel salvataggio diversa da quella data:$w"; fi
  done
fi

# 11) From the menus, with the buttons: the host (title, GIOCO IN RETE, CREA, free slot, name, A to
# start) and the joining console (title, GIOCO IN RETE, UNISCITI, A on the game found).
if want menu; then
  say "11) dai menu, con i tasti"
  D=$OUT/menu; P=PUPAZZI_RETE_PORTA=$((BASE + 100))
  # A to start held for 6 frames: afterwards it must not count in COME SI GIOCA? as well.
  start "$D/a" 700 $P -- --in "0:DOWN@30-31,0:DOWN@40-41,0:A@50-51,0:A@70-71,0:A@90-91,0:START@110-111,0:A@420-425"
  sleep 0.3
  # b: A on the game found, then A to "save it here too?" (0.5.6): the first free slot. c: the same
  # with the 4 slots full: then down to the 2nd, A, and A to "overwrite?".
  start "$D/b" 700 $P -- --in "0:DOWN@30-31,0:DOWN@40-41,0:A@50-51,0:DOWN@70-71,0:A@80-81,0:A@220-221,0:A@235-236"
  for k in 1 2 3 4; do printf 'versione=2\nnome=ALTRA %s\n' $k > "$D/c_partita$k.sav"; done
  start "$D/c" 700 $P -- --in "0:DOWN@30-31,0:DOWN@40-41,0:A@50-51,0:DOWN@70-71,0:A@80-81,0:A@220-221,0:A@235-236,0:DOWN@250-251,0:A@262-263,0:A@275-276"
  for k in 1 2 3 4; do mv "$D/c_partita$k.sav" "$D/c/partita$k.sav"; done
  wait_all
  has "$D/a" "partita 1 nuova" "chi crea fa una partita nuova nel posto 1"
  has "$D/a" "partita creata (porta" "e crea la partita in rete"
  has "$D/b" "mi unisco alla partita" "l'altra la trova e si unisce"
  has "$D/b" "si salvera' anche qui, nel posto 1" "... e la salva anche lei, nel primo posto libero"
  has "$D/c" "si salvera' anche qui, nel posto 2" "con i posti pieni sceglie quale sostituire (il 2)"
  has "$D/a" "si comincia con 3 console" "A fa cominciare"
  has "$D/b" "sono il giocatore 2" "l'altra console e' il giocatore 2"
  has "$D/a" "f=600 .*| modalita'" "la A tenuta per cominciare non salta COME SI GIOCA?"
  has "$D/b" "f=600 .*| modalita'" "... nemmeno sull'altra console"
  same "$D/a" "$D/b" 150
  same "$D/a" "$D/c" 150
  ida=$(sed -n 's/^id=//p' "$D/a/partita1.sav")
  if [ -n "$ida" ] && grep -q "^id=$ida" "$D/b/partita1.sav" && grep -q "^id=$ida" "$D/c/partita2.sav"; then
    ok "b e c hanno la partita di chi l'ha creata ($ida)"
  else bad "manca la partita di chi l'ha creata ('$ida') in b/partita1.sav o c/partita2.sav"; fi
  if grep -q "^nome=ALTRA 1" "$D/c/partita1.sav" && grep -q "^nome=ALTRA 3" "$D/c/partita3.sav" && ! grep -q "ALTRA 2" "$D/c/partita2.sav"; then
    ok "c: sostituito solo il salvataggio scelto"
  else bad "c: salvataggi sbagliati"; fi
fi

# 12) First each one plays a different map alone (monsters, shots, cards, random numbers...), then
# the LAN game: it must still start the same.
if want storia_prima; then
  say "12) prima da soli, poi in rete"
  D=$OUT/storia_prima; P=PUPAZZI_RETE_PORTA=$((BASE + 110))
  start "$D/a" 3000 $P $BOT PUPAZZI_MAPPA=1 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=900
  sleep 0.3
  start "$D/b" 3000 $P $BOT PUPAZZI_MAPPA=2 PUPAZZI_RETE=unisciti PUPAZZI_RETE_DOPO=1300
  wait_all
  has "$D/a" "=== mappa 1: Le Piramidi" "chi crea prima gioca la mappa 1 da solo"
  has "$D/b" "=== mappa 2:" "l'altra la mappa 2"
  has "$D/a" "si comincia con 2 console" "poi la partita in rete"
  same "$D/a" "$D/b" 1300
fi

# 13) (0.5.6) Joining a game already saved here: the same slot is updated, and what this console
# had more (the Moon, reached alone) stays. With the slots full: in the slot given (unisciti+salva:3),
# or not saved at all.
if want salva_anche_qui; then
  say "13) la stessa partita salvata anche qui, di nuovo"
  D=$OUT/salva_anche_qui; P=PUPAZZI_RETE_PORTA=$((BASE + 120)); ID=00c0ffee12345678
  start "$D/a" 1500 $P $BOT PUPAZZI_RETE=crea:3
  printf 'versione=2\nnome=CASA\nid=%s\nmappe.terra=3\n' $ID > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 1400 $P $BOT PUPAZZI_RETE=unisciti+salva
  printf 'versione=2\nnome=MIA\n' > "$D/b/partita1.sav"
  printf 'versione=2\nnome=CASA\nid=%s\nmappe.terra=2\nmappe.luna=1\n' $ID > "$D/b/partita2.sav"
  for x in c d; do
    sleep 0.3
    if [ $x = c ]; then start "$D/$x" 1400 $P $BOT PUPAZZI_RETE=unisciti+salva:3; else start "$D/$x" 1400 $P $BOT PUPAZZI_RETE=unisciti+salva; fi
    for k in 1 2 3 4; do printf 'versione=2\nnome=ALTRA %s\n' $k > "$D/$x/partita$k.sav"; cp "$D/$x/partita$k.sav" "$D/$x/prima$k.sav"; done
  done
  wait_all
  has "$D/a" "si comincia con 4 console" "si comincia in quattro"
  has "$D/b" "la stessa partita: si aggiorna" "b ce l'ha gia' nel posto 2: si aggiorna quello"
  if grep -q "^mappe.terra=3" "$D/b/partita2.sav" && grep -q "^mappe.luna=1" "$D/b/partita2.sav" && grep -q "^id=$ID" "$D/b/partita2.sav" && [ ! -f "$D/b/partita3.sav" ]; then
    ok "b: posto 2 con le mappe di chi l'ha creata e la Luna che aveva gia'; nessun posto nuovo"
  else bad "b: posto 2 sbagliato ($(grep -v '^#' "$D/b/partita2.sav" | tr '\n' ' '))"; fi
  if grep -q "^id=$ID" "$D/c/partita3.sav" && cmp -s "$D/c/partita2.sav" "$D/c/prima2.sav"; then ok "c (posti pieni): nel posto 3, come chiesto"
  else bad "c: la partita non e' nel posto 3"; fi
  ch=0; for k in 1 2 3 4; do cmp -s "$D/d/partita$k.sav" "$D/d/prima$k.sav" || ch=1; done
  if [ $ch = 0 ]; then ok "d (posti pieni, nessun posto dato): non la salva"; else bad "d: un salvataggio e' cambiato"; fi
  for x in b c d; do same "$D/a" "$D/$x" 1100; done
fi

# 14) (0.6) Hero levels, level cards and power-ups left by the monsters: the host's heroes are at
# high levels (more health and damage, their level cards among those offered); the other console has
# a save of its own with other levels. The game must stay the same frame by frame.
if want livelli; then
  say "14) livelli degli eroi, carte di livello e bonus dai mostri"
  D=$OUT/livelli; P=PUPAZZI_RETE_PORTA=$((BASE + 130))
  start "$D/a" 5400 $P $BOT PUPAZZI_RETE=crea:2
  printf 'versione=2\nnome=CASA\nesperienza.astro=4400\nesperienza.mochi=5400\nesperienza.marzio=2000\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 5300 $P $BOT PUPAZZI_RETE=unisciti+salva
  printf 'versione=2\nnome=MIA\nesperienza.marzio=5400\n' > "$D/b/partita1.sav"
  sleep 0.3
  start "$D/c" 5300 $P $BOT PUPAZZI_RETE=unisciti
  wait_all
  has "$D/a" "si comincia con 3 console" "si comincia in tre"
  for x in a b c; do has "$D/$x" "livelli degli eroi in questa mappa: ASTRO 9, MOCHI 10, MARZIO 6, ZOLFO 1" "livelli di chi ha creato la partita ($x)"; done
  same "$D/a" "$D/b" 4800
  same "$D/a" "$D/c" 4800
  for x in a b c; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  la=$(log "$D/a" | grep -a -c "prende la carta \(RAFFICA LUNGA\|QUARTO RAZZO\|COLPI ESPLOSIVI\|SETTE SCHEGGE\|GRANDE BALZO\|ANELLO DOPPIO\|GELO PROFONDO\|GRANDE TEMPESTA\)")
  lb=$(log "$D/b" | grep -a -c "prende la carta \(RAFFICA LUNGA\|QUARTO RAZZO\|COLPI ESPLOSIVI\|SETTE SCHEGGE\|GRANDE BALZO\|ANELLO DOPPIO\|GELO PROFONDO\|GRANDE TEMPESTA\)")
  if [ "$la" = "$lb" ]; then ok "carte di livello prese: $la, le stesse sulle due console"; else bad "carte di livello: $la su chi crea, $lb sull'altra"; fi
  da=$(log "$D/a" | grep -a "bonus a terra" | sed 's/.*bonus a terra/bonus a terra/' | tr '\n' ';'); dc=$(log "$D/c" | grep -a "bonus a terra" | sed 's/.*bonus a terra/bonus a terra/' | tr '\n' ';')
  if [ "$da" = "$dc" ]; then ok "bonus lasciati dai mostri: gli stessi sulle console ($(log "$D/a" | grep -a -c "bonus a terra"))"
  else bad "bonus lasciati dai mostri diversi: '$da' e '$dc'"; fi
  # b saved the game too (its own slot 1 is another game: the first free one is the 2nd), with the
  # experience of the host plus what the team earned until b left (the attempt in progress included);
  # its own game stays as it was (Marzio at 5400 there, 2000 and something in the LAN game).
  xa=$(sed -n 's/^esperienza.astro=//p' "$D/b/partita2.sav" 2>/dev/null); xm=$(sed -n 's/^esperienza.marzio=//p' "$D/b/partita2.sav" 2>/dev/null)
  if [ "${xa:-0}" -gt 4400 ] && [ "${xm:-0}" -gt 2000 ] && [ "${xm:-0}" -lt 5400 ] && [ "$(grep -c '^esperienza' "$D/b/partita1.sav")" = 1 ] &&
     grep -q "^esperienza.marzio=5400" "$D/b/partita1.sav"; then
    ok "b: nel suo posto 2 l'esperienza di chi ha creato la partita piu' quella guadagnata (Astro $xa, Marzio $xm); la sua partita resta com'era"
  else bad "b: salvataggi sbagliati ($(grep -h '^esperienza' "$D/b"/partita?.sav 2>/dev/null | tr '\n' ' '))"; fi
  ha=$(sed -n 's/^esperienza.astro=//p' "$D/a/partita1.sav")
  if [ "${ha:-0}" -ge "${xa:-0}" ] && [ "${xa:-0}" -gt 0 ]; then ok "chi ha creato la partita ha salvato la sua (Astro $ha)"
  else bad "chi ha creato la partita: Astro '$ha' (la console b: '$xa')"; fi
fi

# 15) (0.10) Mercury in the LAN game: the sun (its calendar, the announcement, the shade, the flare: the same game frame by
# frame on both consoles, the bots in the shade) and Lesto's experience, which travels with START like the other heroes'
# (the console that joins and saves the game has it in its slot).
if want mercurio; then
  say "15) Mercurio in rete: il sole e l'esperienza di Lesto"
  D=$OUT/mercurio; P=PUPAZZI_RETE_PORTA=$((BASE + 140))
  start "$D/a" 4200 $P $BOT PUPAZZI_MAPPA=17 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=60
  printf 'versione=2\nnome=CASA\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nesperienza.lesto=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 4100 $P $BOT PUPAZZI_RETE=unisciti+salva
  wait_all
  has "$D/a" "si comincia con 2 console" "si comincia in due"
  for x in a b; do has "$D/$x" "=== mappa 17: Le Rupi (MERCURIO" "si gioca su Le Rupi ($x)"; done
  for x in a b; do has "$D/$x" "sole: la vampata" "il sole arriva e brucia ($x)"; done
  # (only the lines of the sun: "comandi dalle altre console: ..." differs from console to console)
  # (as far as both have played: they stop at different frames)
  nb=$(both_upto "$D/a" "$D/b")
  sa=$(lines_upto "$D/a" "^sole: " "$nb"); sb=$(lines_upto "$D/b" "^sole: " "$nb")
  if [ -n "$sa" ] && [ "$sa" = "$sb" ]; then ok "il sole uguale sulle due console fino al fotogramma $nb ($(nlines "$sa") righe)"
  else bad "il sole diverso: '$(printf '%s' "$sa" | tr '\n' '/')' e '$(printf '%s' "$sb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 3000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  xl=$(cat "$D/b"/partita?.sav 2>/dev/null | sed -n 's/^esperienza.lesto=//p' | head -1)
  if [ "${xl:-0}" -ge 2100 ]; then ok "b: nella partita salvata anche qui l'esperienza di Lesto di chi l'ha creata ($xl)"
  else bad "b: esperienza di Lesto '${xl:-}' (attesa 2100)"; fi
fi

# 16) (0.11) Jupiter: the gusts (their calendar from the game's generator, their wind on every hero) and the updrafts the same on
# both consoles; Nembo's experience (and Nembo played by the bots: PUPAZZI_PERSONAGGI) from whoever creates the game.
if want giove; then
  say "16) Giove in rete: le raffiche, le correnti e l'esperienza di Nembo"
  D=$OUT/giove; P=PUPAZZI_RETE_PORTA=$((BASE + 150))
  start "$D/a" 4200 $P $BOT PUPAZZI_MAPPA=21 PUPAZZI_PERSONAGGI=51 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=60
  printf 'versione=2\nnome=CASA\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nesperienza.nembo=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 4100 $P $BOT PUPAZZI_RETE=unisciti+salva
  wait_all
  has "$D/a" "si comincia con 2 console" "si comincia in due"
  for x in a b; do has "$D/$x" "=== mappa 21: Le Fasce (GIOVE" "si gioca sulle Fasce ($x)"; done
  for x in a b; do has "$D/$x" "raffica: il vento soffia" "la raffica arriva e soffia ($x)"; done
  # (only the lines of the gusts: "comandi dalle altre console: ..." differs from console to console)
  # (as far as both have played: they stop at different frames)
  nb=$(both_upto "$D/a" "$D/b")
  ra=$(lines_upto "$D/a" "^raffica: " "$nb"); rb=$(lines_upto "$D/b" "^raffica: " "$nb")
  if [ -n "$ra" ] && [ "$ra" = "$rb" ]; then ok "le raffiche uguali sulle due console fino al fotogramma $nb ($(nlines "$ra") righe)"
  else bad "le raffiche diverse: '$(printf '%s' "$ra" | tr '\n' '/')' e '$(printf '%s' "$rb" | tr '\n' '/')'"; fi
  ca=$(lines_upto "$D/a" "preso dalla corrente" "$nb"); cb=$(lines_upto "$D/b" "preso dalla corrente" "$nb")
  if [ "$ca" = "$cb" ]; then ok "le correnti uguali sulle due console fino al fotogramma $nb ($(nlines "$ca") voli)"
  else bad "le correnti diverse: '$(printf '%s' "$ca" | tr '\n' '/')' e '$(printf '%s' "$cb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 3000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  xn=$(cat "$D/b"/partita?.sav 2>/dev/null | sed -n 's/^esperienza.nembo=//p' | head -1)
  if [ "${xn:-0}" -ge 2100 ]; then ok "b: nella partita salvata anche qui l'esperienza di Nembo di chi l'ha creata ($xn)"
  else bad "b: esperienza di Nembo '${xn:-}' (attesa 2100)"; fi
fi

# 17) (0.12) Saturn: the arena of the Guardian of the Rings, its ring that breaks and comes back (Boss::ring_hp), the blocks of the
# rings (their places are in the game hash) and Anello's rings the same on both consoles; Anello's experience from whoever creates
# the game.
if want saturno; then
  say "17) Saturno in rete: il Guardiano e il suo anello, i blocchi che scivolano e l'esperienza di Anello"
  D=$OUT/saturno; P=PUPAZZI_RETE_PORTA=$((BASE + 160))
  start "$D/a" 4200 $P $BOT PUPAZZI_MAPPA=28 PUPAZZI_PERSONAGGI=60 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=60
  printf 'versione=2\nnome=CASA\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\nesperienza.anello=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 4100 $P $BOT PUPAZZI_RETE=unisciti+salva
  wait_all
  has "$D/a" "si comincia con 2 console" "si comincia in due"
  for x in a b; do has "$D/$x" "=== mappa 28: La Divisione di Cassini (SATURNO" "si gioca nell'arena del Guardiano ($x)"; done
  for x in a b; do has "$D/$x" "guardiano: anello rotto" "l'anello del Guardiano si rompe ($x)"; done
  nb=$(both_upto "$D/a" "$D/b")
  ga=$(lines_upto "$D/a" "^guardiano: [af]" "$nb"); gb=$(lines_upto "$D/b" "^guardiano: [af]" "$nb")
  if [ -n "$ga" ] && [ "$ga" = "$gb" ]; then ok "il Guardiano uguale sulle due console fino al fotogramma $nb ($(nlines "$ga") righe)"
  else bad "il Guardiano diverso: '$(printf '%s' "$ga" | tr '\n' '/')' e '$(printf '%s' "$gb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 3000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  xa=$(cat "$D/b"/partita?.sav 2>/dev/null | sed -n 's/^esperienza.anello=//p' | head -1)
  if [ "${xa:-0}" -ge 2100 ]; then ok "b: nella partita salvata anche qui l'esperienza di Anello di chi l'ha creata ($xa)"
  else bad "b: esperienza di Anello '${xa:-}' (attesa 2100)"; fi
fi

# 18) (0.13) Uranus: the arena of the yeti, its avalanches (Boss::path), the slick ice and the heroes closed in the ice (in the game
# hash), Rotolo's avalanche the same on both consoles; Rotolo's experience from whoever creates the game.
if want urano; then
  say "18) Urano in rete: lo yeti e le sue valanghe, il ghiaccio liscio, il gelo e l'esperienza di Rotolo"
  D=$OUT/urano; P=PUPAZZI_RETE_PORTA=$((BASE + 170))
  start "$D/a" 4200 $P $BOT PUPAZZI_MAPPA=32 PUPAZZI_PERSONAGGI=70 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=60
  printf 'versione=2\nnome=CASA\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\nmappe.urano=4\nesperienza.rotolo=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 4100 $P $BOT PUPAZZI_RETE=unisciti+salva
  wait_all
  has "$D/a" "si comincia con 2 console" "si comincia in due"
  for x in a b; do has "$D/$x" "=== mappa 32: La Rupe di Verona (URANO" "si gioca nell'arena dello yeti ($x)"; done
  for x in a b; do has "$D/$x" "yeti: contro il pilastro" "lo yeti finisce contro un pilastro ($x)"; done
  nb=$(both_upto "$D/a" "$D/b")
  ga=$(lines_upto "$D/a" "^yeti: [cfs]" "$nb"); gb=$(lines_upto "$D/b" "^yeti: [cfs]" "$nb")
  if [ -n "$ga" ] && [ "$ga" = "$gb" ]; then ok "lo yeti uguale sulle due console fino al fotogramma $nb ($(nlines "$ga") righe)"
  else bad "lo yeti diverso: '$(printf '%s' "$ga" | tr '\n' '/')' e '$(printf '%s' "$gb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 3000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  xa=$(cat "$D/b"/partita?.sav 2>/dev/null | sed -n 's/^esperienza.rotolo=//p' | head -1)
  if [ "${xa:-0}" -ge 2100 ]; then ok "b: nella partita salvata anche qui l'esperienza di Rotolo di chi l'ha creata ($xa)"
  else bad "b: esperienza di Rotolo '${xa:-}' (attesa 2100)"; fi
fi

# 19) (0.14) Neptune: the arena of the Kraken, its tentacles, the heroes they hold, the ink and the currents that turn (in the game hash),
# Marea's bubbles and wave the same on both consoles; Marea's experience from whoever creates the game.
if want nettuno; then
  say "19) Nettuno in rete: il Kraken e i suoi tentacoli, le correnti, le bolle e l'esperienza di Marea"
  D=$OUT/nettuno; P=PUPAZZI_RETE_PORTA=$((BASE + 180))
  start "$D/a" 5000 $P $BOT PUPAZZI_MAPPA=36 PUPAZZI_PERSONAGGI=80 PUPAZZI_RETE=crea:1 PUPAZZI_RETE_DOPO=60
  printf 'versione=2\nnome=CASA\nmappe.terra=4\nmappe.luna=4\nmappe.marte=4\nmappe.venere=4\nmappe.mercurio=4\nmappe.giove=4\nmappe.saturno=4\nmappe.urano=4\nmappe.nettuno=4\nesperienza.marea=2100\n' > "$D/a/partita1.sav"
  sleep 0.3
  start "$D/b" 4900 $P $BOT PUPAZZI_RETE=unisciti+salva
  wait_all
  has "$D/a" "si comincia con 2 console" "si comincia in due"
  for x in a b; do has "$D/$x" "=== mappa 36: L'Abisso (NETTUNO" "si gioca nell'arena del Kraken ($x)"; done
  for x in a b; do has "$D/$x" "kraken: a galla" "il Kraken resta senza tentacoli e viene a galla ($x)"; done
  nb=$(both_upto "$D/a" "$D/b")
  # (not "nella fossa": it carries no frame, and each console writes it for its own maps of before too)
  ga=$(lines_upto "$D/a" "^kraken: [^n]" "$nb"); gb=$(lines_upto "$D/b" "^kraken: [^n]" "$nb")
  if [ -n "$ga" ] && [ "$ga" = "$gb" ]; then ok "il Kraken uguale sulle due console fino al fotogramma $nb ($(nlines "$ga") righe)"
  else bad "il Kraken diverso: '$(printf '%s' "$ga" | tr '\n' '/')' e '$(printf '%s' "$gb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 3000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
  xa=$(cat "$D/b"/partita?.sav 2>/dev/null | sed -n 's/^esperienza.marea=//p' | head -1)
  if [ "${xa:-0}" -ge 2100 ]; then ok "b: nella partita salvata anche qui l'esperienza di Marea di chi l'ha creata ($xa)"
  else bad "b: esperienza di Marea '${xa:-}' (attesa 2100)"; fi
fi

# 20) (0.15) Contro: two consoles, a red and a blue, two computers; whole matches with the same score, a console that leaves and the
# computer that takes its hero over.
if want contro; then
  say "20) Contro in rete: due console una contro l'altra e due computer, il punteggio, una console che esce"
  D=$OUT/contro; P=PUPAZZI_RETE_PORTA=$((BASE + 190))
  start "$D/a" 9600 $P $BOT PUPAZZI_MAPPA=40 PUPAZZI_PERSONAGGI=0 PUPAZZI_RETE=crea:2 PUPAZZI_RETE_DOPO=240
  sleep 0.3
  start "$D/b" 9500 $P $BOT PUPAZZI_RETE=unisciti
  sleep 0.3
  start "$D/c" 3000 $P $BOT PUPAZZI_RETE=unisciti
  wait_all
  has "$D/a" "si comincia con 3 console" "si comincia in tre"
  for x in a b; do has "$D/$x" "=== contro: Lakshmi" "si gioca nell'arena di Venere ($x)"; done
  for x in a b; do has "$D/$x" "contro: il computer prende il posto del giocatore" "la terza console esce: il suo eroe al computer ($x)"; done
  for x in a b; do has "$D/$x" "contro: finita" "la partita finisce ($x)"; done
  nb=$(both_upto "$D/a" "$D/b")
  ga=$(lines_upto "$D/a" "^contro: " "$nb"); gb=$(lines_upto "$D/b" "^contro: " "$nb")
  if [ -n "$ga" ] && [ "$ga" = "$gb" ]; then ok "stessi punti sulle due console fino al fotogramma $nb ($(nlines "$ga") righe)"
  else bad "punti diversi: '$(printf '%s' "$ga" | tr '\n' '/')' e '$(printf '%s' "$gb" | tr '\n' '/')'"; fi
  same "$D/a" "$D/b" 8000
  same "$D/a" "$D/c" 2000
  for x in a b; do hasnt "$D/$x" "ERRORE" "nessun errore ($x)"; done
fi

if [ "$FAILS" -eq 0 ]; then say "tutto bene"; exit 0; fi
say "$FAILS errori"
exit 1

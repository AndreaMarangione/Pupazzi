# Regole per chi lavora al codice

Da leggere prima di toccare il gioco, insieme a `docs/ARCHITETTURA.md` (com'è fatto) e a
`docs/PIANO.md` (cosa si sta facendo). Valgono per ogni modifica.

## Cose che non si possono rompere

1. **La partita è identica su ogni processore e con ogni compilatore.** In `src/game/sim` e
   `src/game/screens`:
   - solo passi fissi di 1/60 s (`DT`), mai il tempo vero, mai dati della console (ora, file, rete);
   - trigonometria di `engine/dmath.h` (`d_sin`, `d_cos`, `d_atan2`...), non quella di libm; `sqrtf` va bene;
   - ogni chiamata al generatore casuale (`rng_next`, `rng_f`, `rng_s`) in un'istruzione sua: mai due
     nella stessa espressione né come argomenti della stessa chiamata;
   - niente ordine che dipenda da puntatori o da memoria non inizializzata; niente `double` mescolati
     ai `float` in modo diverso tra compilatori (costanti con la `f`);
   - il generatore della partita serve solo alla partita: il disegno usa hash di posizioni o contatori suoi.
2. **Tutto lo stato della partita sta in `Game`** (niente variabili statiche nel gioco). Uno stato
   nuovo va: azzerato dove serve (`game_init` azzera tutto prima di `session`; mappa nuova
   `begin_map`, zona rifatta `restart_zone`, partita in rete `net_reset_sim`), e messo
   nell'impronta (`game_state_hash`) se cambia la partita.
3. **La vista legge e basta** (`const Game&`): niente regole in `src/game/view`. La partita annuncia
   suoni e movimenti di telecamera con gli eventi (`ev_sound`, `ev_sound_ui`, `ev_camera`).
4. **In rete tutte le console fanno la stessa partita**: quello che dipende dalla console
   (impostazioni, salvataggi propri, lingua) non entra nelle regole. I progressi letti dalla partita
   arrivano da chi l'ha creata (`NetStart`, `save_guest_*`).
5. **Il core si linka senza la libreria C++**: niente `new`/`delete`, eccezioni, RTTI, funzioni
   virtuali, `std::` che alloca; niente interi a 64 bit convertiti in virgola mobile (su ARM a 32
   bit porterebbero un `memset` lento: la build lo controlla).
6. **Limiti della console** (Mali-G31, 4 core A53): la geometria fissa di una mappa resta attorno a
   20–27 mila triangoli, un personaggio 1.000–1.500, un mostro 400–1.000; mai allocazioni a ogni
   fotogramma.

## Convenzioni

- Commenti in inglese. Testi del gioco in italiano nel codice con `tr("...")` (o `N_("...")` nelle
  tabelle) e tradotti nelle 7 lingue in `lang/testi.txt` (quelli di un pianeta in `lang/<pianeta>.txt`); registro (`plat_log`) e messaggi delle
  prove in italiano, senza `tr`.
- Dopo aver toccato i testi: `python3 tools/make_lang.py` (genera `src/engine/lang_data.h` e
  controlla che codice e tabella coincidano) e `python3 tools/make_font.py` (caratteri di cinese,
  giapponese e hindi; vuole `uharfbuzz`, `freetype-py` e i Noto Sans CJK del sistema). I testi nuovi
  devono stare nei loro riquadri in tutte le lingue: lo controllano le prove di impaginazione
  (`*_layout_ok`, `tests/test_lang.cpp`).
- Suoni nuovi: nel file del loro pianeta in `src/engine/sounds/` (`comune.cpp` quelli di tutto il gioco),
  con la riga nella tabella `CAL` dello stesso file; `make test-audio`
  li misura e controlla la tabella.
- Prove con doctest in `tests/` (`EXPECT(condizione, "cosa si controlla")`, testo in italiano); un
  programma nuovo va in `TESTS` e in `make test` nel Makefile. Ogni regola nuova ha la sua prova, e
  una prova deve fallire se la regola si rompe.
- Stile: C++17, due spazi, righe entro 140 caratteri, tabelle allineate a mano; niente
  formattatore automatico. Si segue lo stile del file in cui si scrive.
- Pianeti (dalla 0.7): ogni pianeta ha un file suo in `src/game/sim/worlds/` (regole di mostri,
  mini-boss e boss), `src/game/view/worlds/` (creature e stili delle mappe), `src/engine/sounds/`
  (effetti e musiche) e `lang/` (testi), più una riga per cosa nelle tabelle del registro. Come si
  aggiunge: `docs/pianeti/` (`regole.md`, `creature.md`, `mappe.md`, `suoni_testi.md`).
- Mappe: file di testo in `maps/`, regole in `maps/LEGGIMI.txt`; `tests/test_maps.cpp` controlla
  che siano chiuse e giocabili.

## Prima di consegnare

    make all 2>&1 | grep -c warning          # deve dare 0
    make test && make test-audio && make test-gl && make test-remote
    BASE=57010 make test-net                 # BASE diverso se un'altra prova di rete gira insieme; TEMPO=60 se la macchina è carica
    VARIANTI="clang pc" tools/verifica/stessa_partita.sh    # stessa partita con gcc, clang e zig

Le schermate nuove si guardano (`tools/verifica/foto.sh`) in italiano e almeno in giapponese e hindi.
Le verifiche complete di una versione sono in `docs/PIANO.md`.

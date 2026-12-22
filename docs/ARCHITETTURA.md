# Com'è fatto Pupazzi

Per chi lavora sul codice: come è diviso, quali schemi usa (con i loro nomi noti), cosa succede a
ogni fotogramma, cosa tiene la partita identica su ogni console e come si prova. Il resto (regole,
comandi, decisioni) è nel README e in SPECIFICA.md.

## Cartelle

| Cartella | Cosa c'è |
|---|---|
| `src/platform/` | `core.cpp`: il core libretro (RetroArch chiama da qui: comandi, fotogrammi, sonoro, opzioni, registro, prestazioni); `plat`: registro e orologio; `sysinfo`: batteria e carico della CPU; `libretro.h` (di terzi) |
| `src/engine/` | il motore, che del gioco non sa nulla: matematica (`vmath.h`, `dmath.h`), mesh, i due renderer (`swr` software, `glr` OpenGL ES), testi e caratteri (`hud`), stile dell'interfaccia (`ui`), lingue (`lang`), sintetizzatore e mixer (`audio`) |
| `src/game/` | l'API del gioco per il core (`game.h`) e i salvataggi (`save`) |
| `src/game/sim/` | la partita: regole, eroi, mostri, boss, carte, mappe, percorsi, giocatori automatici. Deterministica |
| `src/game/screens/` | le schermate (menu, pausa, scelta delle carte), una per file |
| `src/game/view/` | la vista: telecamera, da dove vengono i suoni, musica, modelli, geometria delle mappe, disegno e HUD |
| `src/net/` | il gioco in rete nella stessa Wi-Fi |
| `tests/` | le prove (doctest) e gli script delle prove con più copie del gioco |
| `tools/` | il frontend di prova (`host.cpp`), i generatori di testi e caratteri, il finto Remote RetroPad |
| `third_party/` | componenti di terzi con le loro licenze: caratteri, doctest |
| `maps/`, `lang/` | le mappe di serie e i testi in 7 lingue (sorgenti dei dati incorporati nel core) |
| `console/`, `deploy.sh` | voce di menu e avvio sulla console, installazione dal PC |
| `docs/` | questo file e l'immagine di anteprima |

I sorgenti includono a partire da `src/` (`#include "game/sim/level.h"`).

## Livelli

```
                        platform/core.cpp  (RetroArch)
              ┌─────────────────┼──────────────────┐
              ▼                 ▼                  ▼
          game/view ───────►  game  ◄───────────  net
   (legge la partita:    (game.h: game/sim   (la cambia solo
    const Game&)          e game/screens)     con game_net_*)
              │                 │                  │
              └────────────────►▼◄─────────────────┘
                              engine
          (tutti usano anche platform/plat: registro e orologio)
```

- `engine/` non include niente del gioco: renderer, sonoro, testi e interfaccia servono qualunque
  gioco (il numero della versione, per esempio, `ui::version` lo riceve da chi chiama).
- `game/` è la partita: `game/sim` (le regole) e `game/screens` (menu, pausa, scelta delle carte),
  che cambiano lo stato e in rete girano uguali su tutte le console. Non sa che esiste una vista:
  annuncia quello che succede (suoni, movimenti della telecamera) con gli eventi e basta, e non
  costruisce modelli né geometria da disegnare. Misure, tempi e colori che le regole condividono con
  i disegni stanno in `game/sim/shapes.h`.
- `game/view/` legge la partita (`const Game&`) e non la cambia mai; per disegnare i menu chiama le
  funzioni `*_hud` delle schermate, che a loro volta leggono soltanto.
- `net/` cambia la partita solo attraverso le funzioni `game_net_*` di `game.h`; per il resto usa
  l'elenco delle mappe (per controllare che tutte le console abbiano le stesse) e i salvataggi.
- `platform/core.cpp` mette insieme tutto; nessuno lo include.

## Schemi usati

**Architettura a livelli** (vedi sopra): ogni cartella ha un compito e le dipendenze vanno in un
verso solo.

**Model-View.** La partita (`Game`, in `game/sim`) è il modello: dati semplici, deterministici,
uguali su ogni console. La vista (`View`, in `game/view`) è di questa console: telecamera,
inquadratura (televisore o schermo della console, e dalla 0.5.6 distanza, inclinazione e dettagli
scelti in GRAFICA), da dove arriva un suono, quale musica, la geometria della mappa e i modelli da
disegnare. `view_build_frame` legge la partita e prepara il fotogramma; quando la partita carica
un'altra mappa, la vista ne costruisce la geometria (`LevelMeshes`). In rete ogni console ha la sua
vista della stessa partita.

La GRAFICA e i volumi di questa console stanno in `save_data()`: la pausa, che in rete gira uguale
su tutte le console, li cambia solo sulla console di chi la comanda; il core li legge a ogni
fotogramma e li passa alla vista (`view_set_gfx`), al renderer e a RetroArch (la risoluzione con
`SET_GEOMETRY`). La partita non li legge: non cambiano il gioco. La mira invece fa parte della
partita (ogni giocatore la sua; in rete ogni console manda la sua all'inizio); e con
un'inclinazione della telecamera diversa da quella di partenza il core corregge la direzione della
levetta destra prima che la vedano la partita e la rete, così tutte le console fanno la stessa
partita.

**Observer.** La partita non chiama la vista: annuncia gli eventi con `GameEvents` (`game.h`):
un suono in un punto del mondo, un suono dell'interfaccia, un cambio di telecamera. La vista si
registra con `game_set_events(g, view_events(v))`; senza nessuno in ascolto (prove) gli eventi si
perdono e la partita va avanti uguale.

**State.** Ogni schermata è uno stato con tre funzioni: cosa fa quando si apre, a ogni passo e cosa
disegna (`struct Screen` in `game/screens/screens.h`). La tabella `SCREENS` le elenca nell'ordine di
`SC_*`; `go_screen` cambia schermata e chiama l'ingresso; `screens_update` e `screens_hud` passano
alla schermata in corso. Al posto dei grandi `switch` di prima. `SC_PLAY` è la partita stessa: lì
contano `play_update` (regole), la pausa e la scelta delle carte (`pause.cpp`, `cards.cpp`).

**Strategy.** I due renderer fanno la stessa cosa in due modi: ricevono la stessa descrizione del
fotogramma (`FrameDesc`, `engine/render.h`) e la disegnano con la GPU (`glr`) o con la CPU (`swr`).
Il core sceglie una volta quale usare (`VideoOut` in `core.cpp`, che disegna il fotogramma e lo passa
a RetroArch) e poi chiama sempre la stessa interfaccia.

**Niente stato globale nel gioco.** Tutto lo stato di una partita sta in un oggetto `Game`, creato
dal core (`game_create`) e passato a ogni funzione (`Game& g`); le prove ne creano uno loro. Dentro
`Game`, la `GameSession` tiene ciò che sopravvive a `game_init` (eventi, giocatori automatici,
campi delle distanze, vista della rete, avvisi dei menu). Restano a livello di modulo solo i servizi
del processo, uno per console: il file dei salvataggi (`save.cpp`), l'elenco delle mappe
(`maps.cpp`), i modelli (`models.cpp`), i buffer di lavoro del disegno, il sonoro, i renderer, il
core e la rete.

Il codice del core va linkato senza la libreria C++ (niente `new`, `delete`, eccezioni, funzioni
virtuali): oggetti creati con `calloc`, interfacce fatte di puntatori a funzione.

## Un fotogramma

`retro_run` (`core.cpp`), 60 volte al secondo:

1. legge i pad (e i comandi dalle altre console usate come controller);
2. in rete: scambia i comandi di questo fotogramma (`net_frame_begin`, `game_net_frame`, poi
   `net_frame_end`);
3. `game_update`: un passo di 1/60 di secondo della partita (regole, oppure la schermata in corso);
4. `view_step`: la musica che va con quello che c'è a schermo;
5. le impostazioni della GRAFICA alla vista e la risoluzione; l'immagine dentro il fotogramma (con
   il margine TV più piccola, con il nero attorno);
6. `view_build_frame`: telecamera, oggetti da disegnare e HUD, per l'immagine;
7. il renderer scelto (`VideoOut`) disegna l'immagine nel fotogramma (`FrameDesc`: `w`, `h`
   l'immagine, `fw`, `fh`, `ox`, `oy` il fotogramma e dove sta; l'HUD, scritto in pixel a 640×480,
   in scala con l'altezza dell'immagine) e lo passa a RetroArch;
8. il sonoro del fotogramma (800 campioni a 48 kHz).

## Partita identica su ogni console

Il gioco in rete e le prove contano sul fatto che la stessa partita dia lo stesso risultato bit per
bit su x86, ARM a 32 e a 64 bit, con ogni compilatore:

- passi fissi di 1/60 di secondo, mai il tempo vero;
- `-ffp-contract=off` (niente moltiplica-e-somma fusi) e trigonometria propria (`engine/dmath.h`);
- il generatore casuale della partita chiamato sempre in istruzioni separate (l'ordine di
  valutazione degli argomenti non è fissato in C++);
- `game_state_hash`: l'impronta della partita; in rete si confronta ogni 30 fotogrammi, nelle prove
  a ogni fotogramma (`PUPAZZI_TRACE=1`).

## Prove

- `make test`: le prove in `tests/` (doctest, `third_party/doctest/`). Ogni programma è un elenco di
  casi che girano in ordine e scrivono ogni controllo ("ok" o "ERRORE"); alla fine il riepilogo.
- `make test-gl`, `make test-audio`, `make test-net`, `make test-remote`: renderer GPU (Mesa), sonoro,
  gioco in rete con più copie del gioco, comandi dalle altre console.
- Il frontend di prova (`build/native/host`) carica il core come RetroArch: con `--hashes` scrive
  l'impronta di ogni immagine, con `--wav` il sonoro, con `--in` i tasti da premere. Con
  `PUPAZZI_TRACE=1` il registro ha l'impronta della partita a ogni fotogramma: confrontando impronte,
  immagini e sonoro prima e dopo una modifica si vede se il gioco è rimasto identico (così è stato
  verificato il riordino del codice).
- La CI su GitHub fa tutte queste prove a ogni modifica di `main`, e la release prima di pubblicare.
- Le verifiche lunghe sono script in `tools/verifica/` (non le fa la CI): `stessa_partita.sh` (gli
  stessi scenari con gcc, clang, il core per PC e i core ARM a 32 e 64 bit sotto qemu: impronte
  identiche), `rete_arm.sh` (rete tra questo PC e i core ARM), `sanitizer.sh`, `campagna.sh`
  (giocatori automatici per 30.000 fotogrammi), `riferimento.sh` (impronte, immagini, sonoro e
  registri di una versione da confrontare con un'altra), `console.sh` (lo script di avvio dentro una
  copia del firmware, con il RetroArch a 32 bit della console emulato), `tutto.sh`. Regole per chi
  lavora al codice: `docs/LAVORARE.md`; ordine dei lavori: `docs/PIANO.md`.

## Dalla 0.6

- `sim/tasks.cpp`: i compiti delle zone (bersagli da abbattere, tempo da resistere, carro da
  scortare) e i mini-boss di fine mappa. La mappa li dichiara (`compito N:`, `miniboss:`, caselle
  `K`, `k`, `:`, lette in `level.cpp`); il flusso delle zone in `game.cpp` chiede a `tasks.cpp` se la
  zona è finita. Il mini-boss è un `Monster` con `elite`: stesse regole del mostro, valori più alti
  e una mossa in più.
- `sim/levels.cpp`: esperienza della squadra nel tentativo (`xp_add`), consegna agli eroi a fine
  tentativo (nel salvataggio della partita), livelli letti all'inizio della mappa (`hero_level`),
  bonus lasciati dai mostri (`drop_*`). In rete l'esperienza di chi crea la partita viaggia con
  START, così ogni console calcola gli stessi livelli.
- Menu: il pianeta sotto il cursore (`planet_sel`) e il cursore degli eroi (`hero_cur`, che può stare
  su un eroe chiuso; `pick` resta sempre un eroe giocabile) fanno parte dello stato dei menu, uguale
  su tutte le console in rete. Gli eroi chiusi stanno in una tabella a parte (`HEROES_SOON`),
  `hero_playable()` è l'unica regola dello sblocco.
- Prove nuove: `test_tasks`, `test_levels`, `test_menus`.

## Dalla 0.7: il registro dei pianeti

Ogni pianeta porta mostri, mini-boss, boss, stili delle mappe, suoni, musiche e testi suoi. Il codice
comune non sceglie mai in base al tipo: legge una riga di tabella, e le funzioni di quella riga stanno
nel file del pianeta. Così più lavori sullo stesso pianeta, o su pianeti diversi, non toccano gli
stessi file.

- Regole: `sim/registry.h` con le tabelle in `sim/worlds/registry.cpp` (`WORLDS` pianeti e gravità,
  `MAP_STYLES` stili delle mappe, `MONS` mostri e loro mini-boss, `BOSSES` boss); i mostri, i mini-boss
  e il Gladiatore della Terra in `sim/worlds/terra.cpp`, quelli della Luna in `sim/worlds/luna.cpp` e
  `luna_verme.cpp` (0.7), quelli di Marte in `sim/worlds/marte.cpp` e `marte_lune.cpp` (0.8), quelli di
  Venere in `sim/worlds/venere.cpp` e `venere_drago.cpp` (0.9; dove atterra chi i loro colpi lanciano in
  aria in `venere_lancio.cpp`), quelli di Mercurio in `sim/worlds/mercurio.cpp` e `mercurio_messaggero.cpp`
  (0.10), quelli di Giove in `sim/worlds/giove.cpp` e `giove_macchia.cpp` (0.11), con gli aiuti comuni di
  `sim/monsters_int.h` (namespace `mon`). `grav(g)` è la gravità del pianeta della mappa.
- Contro (0.15, `sim/duel.cpp`): ogni eroe ha un doppio tra i mostri (`MO_RIVALE`, `Game::mo[0..3]`), di solito
  "sotto terra". Mentre si muove un eroe, un suo colpo o una sua bomba (`duel_view`) affiorano i doppi degli
  avversari: mira, colpi, speciali ed esplosioni li trovano come trovano i mostri, e quello che prende il doppio
  lo prende l'eroe (`duel_hit`). Così nessun colpo ha un caso a parte. `Game::duel` è la partita (squadre,
  punteggio, tempo); fuori dalle arene (`Level::duel`) non si legge mai. Le arene stanno dopo le mappe della
  campagna (`maps_count()` conta solo quelle, `maps_total()` anche le arene). Schermate in
  `screens/contro.cpp` e `chars.cpp`, telecamera fissa in `camera.cpp` (`duel_frame`), tabellone in
  `game_draw.cpp` (`duel_board`).
- Vista: `view/draw_int.h` e le tabelle di `view/worlds/looks.cpp` (`MONSTER_LOOKS`, `BOSS_LOOKS`,
  `SHOT_LOOKS`: costruzione delle mesh, pose, barre); `view/level_look.h` e la tabella degli stili di
  `view/worlds/styles.cpp` (colori, parametri e funzioni di uno stile: alberi, rocce, muri, cancelli,
  paesaggio...). La Terra: `view/worlds/terra.cpp` e `terra_styles.cpp`; la Luna (0.7):
  `view/worlds/luna.cpp`, `luna_verme.cpp`, `luna_styles.cpp` e il sasso `luna_sasso.cpp`; Marte (0.8):
  `view/worlds/marte.cpp`, `marte_lune.cpp` (con la meteorite e la scheggia), `marte_styles.cpp`; Venere
  (0.9): `view/worlds/venere.cpp` (con la goccia d'acido e la bolla di lava), `venere_drago.cpp`,
  `venere_styles.cpp`; Mercurio (0.10): `view/worlds/mercurio.cpp` (con il pugno a razzo),
  `mercurio_messaggero.cpp` (con le piume), `mercurio_styles.cpp`; Giove (0.11): `view/worlds/giove.cpp`,
  `giove_macchia.cpp` (con i blocchi di ghiaccio), `giove_styles.cpp`. Lesto (0.10) è un eroe come gli altri
  (`models.cpp`: `build_lesto`, costruito in `build_mercury` con la sua goccia e la scia), e Nembo (0.11) anche
  (`build_nembo`, costruito per ultimo in `build_jupiter` con il lampo, le strisce del vento e i pezzi
  delle correnti).
- Sonoro: il motore in `engine/audio.cpp`, gli effetti e le musiche in `engine/sounds/` (`comune.cpp`
  e un file per pianeta, ognuno con la sua tabella di taratura `CAL`).
- Testi: `lang/testi.txt` e un file per pianeta (`lang/terra.txt`, `lang/luna.txt`, `lang/marte.txt`,
  `lang/venere.txt`, `lang/mercurio.txt`, `lang/giove.txt`); `make_lang.py` e `make_font.py` leggono tutti
  i `lang/*.txt`. L'atlante dei caratteri cresce a passi di 64 righe (al massimo 4096; con la Luna
  2048×2176, con Marte 2048×2304, con Venere 2048×2432, con Mercurio 2048×2560, con Giove 2048×2688, 2636
  righe usate).
- Come si aggiunge un pianeta: `docs/pianeti/`; il contratto della Luna, con i file di ognuno dei
  quattro lavori in parallelo, in `docs/pianeti/luna.md`; quello di Marte in `docs/pianeti/marte.md`;
  quello di Venere in `docs/pianeti/venere.md`; quello di Mercurio in `docs/pianeti/mercurio.md`; quello di
  Giove in `docs/pianeti/giove.md`.

Meccaniche comuni nate con la Luna, a disposizione di ogni pianeta (nei file comuni):
- gravità della mappa (`grav(g)`) e tiri ad arco che salgono alla stessa altezza in un tempo che
  cresce con la gravità più bassa (`lob_time(g, T)`, sulla Terra uguale a T: partita identica);
- mostri e boss sotto terra (`Monster::under`, `Boss::under`): non si colpiscono, non si prendono di
  mira, non urtano; colpiscono solo le loro mosse;
- onda d'urto ad anello (`wave_new`, segno `MK_WAVE`) che fa male a chi è a terra quando passa;
- eroe lanciato in aria (`player_launch`, `Player::tramp_t`), senza comandi finché non atterra;
- tane `V` (`Level::dens`) e crepacci asciutti (`MapStyleDef::pit_water` falso);
- crepe a terra (`MK_ROOT`) con il loro danno nel segno e una volta per mossa (`cracks_update` in
  `combat.cpp`);
- riga d'inizio del pianeta (`WorldDef::hint`), scorta e bersagli dello stile (`MapStyleDef::escort_*`,
  `StyleInfo`).

Meccaniche comuni nate con Marte (0.8):
- tempesta di sabbia (`sim/storm.cpp`, stato in `Game::storm*` e nell'impronta solo quando c'è): il
  calendario (riga `tempesta:` della mappa o dello stile), l'annuncio, il vento che spinge dentro il
  movimento di eroi e mostri (`storm_push`; `mon::brace` per le mosse segnate), il riparo sottovento a
  quello che è alto almeno 1 m, la vista corta (7 m) di mostri ed eroi; nella vista cielo arancione,
  foschia (`FrameDesc::haze_*`, un velo dei due renderer dopo il mondo e prima dei segni a terra),
  sabbia che corre e frecce al bordo; i giocatori automatici si piegano contro il vento;
- ragnatele (`web_new`, segno `MK_WEB`): gli eroi a metà velocità;
- risucchio verso un punto (`pull_players`, `Player::pull_x`, `pull_z`; mai in un burrone sulla strada);
- colpo lungo una corsia (`mon::lane_blow`);
- il danno che un mostro prende davvero (`MonDef::hurt`);
- un boss con due corpi (`Boss::form`, `body_r`, `body_h`, `sky`; `boss_r` e `boss_h` del corpo giù) e
  le meteoriti (`SK_METEOR`, a parabola con il cerchio rosso).

Meccaniche comuni nate con Venere (0.9):
- il terreno che brucia (`sim/lava.cpp`; caselle `L` lava, `A` acido, `l` crosta): chi ci ha i piedi
  sopra brucia (`hot_step`, `burn_player`: la via comune dei colpi, senza spinta né lampeggio), l'acido
  rallenta a metà; Zolfo (`pl_fireproof`) e i mostri di Venere (`MonDef::hot`) non bruciano, quelli degli
  altri pianeti lo evitano come i crepacci (`BODY_HOT`, `monster_walk_body`); nessuna spinta ci porta un
  eroe (`push_burns`, nel movimento dell'eroe e in `task_nudge_player`); nella vista la lava che
  brilla, l'acido che fuma, le crepe della crosta (`TK_HOT` del terreno, `push_hot`), le fiammelle
  sull'eroe che brucia;
- la lava che sale (stato in `Game::flood*` e nell'impronta solo quando c'è): calendario (riga `piena:`
  della mappa o dello stile), annuncio (i messaggi grandi che arrivano intanto aspettano: `Game::msg_hold`),
  la crosta che diventa lava, `lava_rise` per il boss;
- pozze di lava, d'acido e di zolfo (`pool_new`, segno `MK_POOL`), le gocce e le bolle che le lasciano
  (`SK_ACID`, `SK_MAGMA`);
- nuotare nella lava (`Monster::under`, `Boss::under` solo sulle caselle `L`: `mon::swim`,
  `lava_nearest`, `lava_shore`) e il boss che vola (`boss_fly`, `Boss::fly_h`, l'ombra a terra);
- i settori dei soffi che bruciano finché il segno sbiadisce (`Marker::dmg` di un `MK_SWEEP`);
- l'aria di uno stile (`StyleAir`: cielo, velo caldo con `FrameDesc::haze_*`, colori del terreno che
  brucia);
- giocatori automatici che girano attorno al terreno che brucia (campi dei percorsi `FLOW_HOT_*`,
  `cool_goal`, `step_ok`) e lo attraversano solo se non c'è altra strada.

Meccaniche comuni nate con Mercurio (0.10):
- il sole che brucia (`sim/sun.cpp`, stato in `Game::sun*` e nell'impronta solo quando c'è): calendario
  (riga `sole:` della mappa o dello stile), annuncio (aspetta i messaggi grandi e tiene lontani gli altri:
  `Game::msg_hold`), vampata in cui chi è al sole brucia (`HOT_SUN` nella via comune delle bruciature,
  anche in salto; Lesto no, i mostri no), l'ombra dietro quello che è alto almeno 1 m (`lee_cells` di
  `storm.cpp`, generalizzato dal riparo dalle tempeste) e sulle caselle `n` (`Level::night`), `sun_flare`
  per il boss; nella vista le ombre blu a terra in tre strati che si allungano (`View::sun_shade`), il
  cielo nero che si sbianca e la luce dal sole (`StyleAir::shade`, `shade_soft`, `night`, `sun_sky`; sugli
  stili degli altri pianeti i colori di ripiego `style_shade`, `style_shade_soft`, `style_sun_sky`), le
  frecce al bordo; l'ombra disegnata è quella della partita (`Game::sun_shade`), a blocchi di 8×8 caselle
  tagliati fuori quadro come la geometria fissa; i giocatori automatici all'ombra
  (`GameSession::sun_field`, rifatto quando l'ombra cambia);
- il raggio lungo una corsia (`mon::beam_len`, `beam_blow`), chi vola e rimbalza (`mon::bounce_move`), la
  lingua che tira (`pull_player`), il pugno a razzo (`SK_FIST`, mai su chi è stato lanciato in aria), le piume
  (`SK_FEATHER`), la pozza di ferro fuso (`POOL_IRON`), la scia di luce del messaggero (`POOL_LIGHT`), la scia
  che rallenta (`MK_TRAIL`); i ventagli che colpiscono fin dove erano segnati anche se nel frattempo una
  cassa si è rotta (`Monster::el_fan`, `Boss::fan_len`, al più `MAX_FAN` raggi: nell'impronta solo quando
  non sono zero);
- le spinte mai in una buca (`push_falls`; dalla 1.0 su ogni pianeta, non in Contro; anche il corpo
  del boss, `boss_shove`);
- le guglie dell'arena (`Level::spire`, `BossDef::spires`: `level_parse` le trova e le conta, con due caselle
  d'arena attorno);
- il boss sconfitto che aspetta prima di "MAPPA COMPLETATA!" (`BOSS_DONE_WAIT`, `boss_waits`: la mappa è
  già vinta, il suo messaggio si legge, il sole tramonta); la telecamera che tiene nel riquadro il corpo del
  boss in volo (`BossLook::air_north`); l'ombra fredda sulle caselle `n` (`Models::shadow_night`, `shadow_at`);
- il quinto eroe, Lesto (`CH_LESTO`, `NHEROES_START` gli eroi di sempre; `hero_playable` lo apre battendo il
  messaggero); lo scatto finisce dove dice `dash_target` (seguendo l'altezza dei piedi; sotto `DASH_MIN` non
  parte), che anche i giocatori automatici usano per contare la fila davanti (`dash_row`).

Meccaniche comuni nate con Giove (0.11):
- le raffiche (`sim/storm.cpp`: la tempesta di Marte corta e forte, senza la sabbia, con il suo stato
  `Game::gust*`, nell'impronta solo quando non è zero; Marte non cambia): calendario (riga `raffica:` della
  mappa o dello stile), annuncio che aspetta i messaggi grandi e tiene lontani gli altri (`Game::msg_hold`),
  il vento che spinge gli eroi fuori dal riparo (`gust_push`; Nembo no, `pl_gustproof`) e porta chi vola
  con lui (`MonDef::windborne`, `gust_carries`: mai sopra un buco), il riparo con `lee_cells` (`Game::gust_lee`),
  `gust_call` per il boss (allunga quella in corso); nella vista le frecce al bordo, le strisce del vento
  al tempo della partita (`push_gust`) e il riparo a terra uguale a quello della partita (`View::gust_lee`,
  a blocchi come l'ombra del sole; `StyleAir::lee`, con un ripiego sugli stili degli altri pianeti); i
  giocatori automatici al riparo (`GameSession::gust_field`, con le correnti come scorciatoie, rifatto
  quando il riparo cambia) o controvento lontano dal bordo (`wind_lean`);
- le correnti ascensionali (caselle `^`, la riga `corrente: X Z` controllata da `level_parse`;
  `Level::drafts`, `draft_at`): il volo lungo l'arco (`draft_arc`, lo stesso che la vista disegna), senza
  colpi né vento, l'atterraggio su terra sicura (`draft_landing`), l'attesa prima che la stessa corrente
  riprenda (`Player::draft`, `draft_last`, `draft_cd`); i giocatori automatici le usano quando accorciano
  la strada (`flow_build` con `drafts`: archi nel campo dei percorsi);
- il vuoto delle nubi (`MapStyleDef::pit_clouds`): il mare di nubi a strisce in fondo
  (`StyleAir::sea0..2`), il nuoto sotto la lava generalizzato alle caselle `O` (`mon::swim_cell`,
  `swim_land`);
- la carica lungo una corsia (`mon::charge_*`), il fulmine che salta (`mon::chain_plan`, `chain_fire`;
  `Monster::chain`), il soffio in un settore (`mon::sector_blow`), il lampo (`SK_BOLT`), i blocchi di ghiaccio
  (`SK_ICE`), i mostri storditi (`Monster::stun_t`, `monster_stun`);
- l'occhio del boss (`Boss::shut`: i colpi si fermano sul boss e si perdono, numeri grigi) e il boss
  sopra il vuoto in mezzo all'arena con l'anello di terra attorno (`BossDef::ring`, `LV_RING_NEAR`:
  `level_parse` lo controlla);
- il sesto eroe, Nembo (`CH_NEMBO`; `hero_playable` lo apre battendo la Grande Macchia Rossa): il fulmine
  che salta (`nembo_bolt`), la pioggia di fulmini (`Player::rain_*`), le sue carte; nel menu delle mappe
  un nome troppo lungo per la riga si scrive più piccolo (`row_name_face`).

Dalla 1.0, per chi aggiunge un mostro a piedi:

- con `MonDef::r` oltre 0,5 (più largo di un metro) segue da solo il campo dei larghi (`mon_flow_wide`, `flow_build` con
  `wide`), che passa solo dove il corpo ci sta;
- se tiene la distanza e colpisce lungo una corsia, `balks` (`blows.h`) conta da quanto è pronto senza trovarne una
  libera: dopo un secondo e mezzo va a piedi fino al morso;
- `never_there` e `gets_there` (`tests/boss_test.h`) provano che da ogni punto di una zona arriva a colpire un eroe fermo.

## Stile del codice

- Commenti in inglese; testi del gioco, registro e messaggi delle prove in italiano (i testi del
  gioco passano da `tr()` per le altre lingue).
- C++17 senza eccezioni né RTTI; due spazi di rientro, righe di solito entro i 140 caratteri;
  blocchi brevi su una riga sola e tabelle allineate a mano (`.editorconfig` per gli editor).
  Niente formattatore automatico: clang-format riscriverebbe a modo suo molte righe e le tabelle.
- Una schermata nuova: un valore in `SC_*` (`game_int.h`), un file in `game/screens/` con le sue
  funzioni, una riga in `SCREENS`. Un evento nuovo: un campo in `GameEvents` e la sua risposta in
  `view.cpp`.

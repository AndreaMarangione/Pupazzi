# Le regole di un pianeta

Come si aggiungono le regole di un pianeta nuovo: mostri, mini-boss, boss, stili delle mappe,
gravità. Dalla 0.7 quello che è di un pianeta sta in tabelle (il *registro*,
`src/game/sim/registry.h`) e in un file suo (`src/game/sim/worlds/<pianeta>.cpp`): chi lavora alle
regole di un pianeta non tocca i file degli altri, e nel resto di `src/game/sim` non c'è nessuno
`switch` sul tipo di mostro, di boss o di stile. Valgono sempre le regole di `docs/LAVORARE.md`.

## Dove sta cosa

| File | Cosa c'è |
|---|---|
| `src/game/sim/level.h` | gli identificativi: `WORLD_*`, `STYLE_*`, `MO_*`, `BOSS_*` |
| `src/game/sim/registry.h` | le righe: `WorldDef`, `MapStyleDef`, `MonDef`, `BossDef` (ogni campo è commentato) |
| `src/game/sim/worlds/registry.cpp` | le tabelle `WORLDS`, `MAP_STYLES`, `MONS`, `BOSSES` |
| `src/game/sim/worlds/<pianeta>.cpp` e `.h` | le funzioni dei mostri, dei mini-boss e del boss del pianeta, nel namespace del pianeta (`terra::scorpion`...) |
| `src/game/sim/monsters_int.h` | gli attrezzi comuni a tutti i pianeti (namespace `mon`, sotto) |
| `src/game/sim/monsters.cpp` | la macchina comune: comparsa, passo di ogni mostro, percorsi dei grandi, mini-boss, boss della mappa |

Il Makefile compila da solo ogni `src/game/sim/worlds/*.cpp`. Esempio completo: la Terra
(`worlds/terra.cpp`, le sue righe in `worlds/registry.cpp`).

## Passo per passo

1. **Identificativi** (nel commit di "contratto" del pianeta, prima dei lavori in parallelo), in
   `level.h`, sempre in fondo: l'ordine fa parte della partita (le ondate, per esempio). `MO_PULCE`... prima
   di `MO_NTYPES`, `BOSS_VERME` prima di `NBOSSES`, `STYLE_MARE`... prima di `NSTYLES`. I pianeti
   (`WORLD_*`) ci sono già tutti.
2. **Righe** in `worlds/registry.cpp`, nell'ordine degli identificativi (una riga dimenticata resta
   piena di zeri: la prova 14e di `test_rules` se ne accorge):
   - `WORLDS[w]`: la gravità in m/s² (la Terra 22; finché un pianeta non ha la sua, quella della
     Terra). Il gioco usa `grav(g)`, la gravità del pianeta della mappa: salti, colpi a parabola,
     bombe, scintille. (0.7) `hint`: cosa c'è di speciale sul pianeta, la riga piccola all'inizio delle
     sue mappe al posto di "pronti... via!" (`""`: niente).
   - `MAP_STYLES`: la parola della riga `stile:`, il pianeta, `STYLE_DEF_MAP` per lo stile delle mappe
     senza riga `stile:` e `STYLE_DEF_ARENA` per quello dell'arena, i cancelli (cardine, polvere),
     l'annuncio del compito "abbatti" (cosa sono i bersagli in quello stile); (0.7) la scorta del
     compito "scorta" (annuncio e arrivo: il carro, il rover) e i buchi `O` (con l'acqua come i cenote
     o asciutti come i crepacci: polvere, suono, parola che sale, messaggio grande; (0.8) il loro nome nel
     registro, in italiano: "cenote", "crepaccio", "burrone").
   - `MONS`: parole delle mappe (singolare, plurale, al massimo due vecchie), pianeta, vita,
     velocità, danno, raggio, altezza, se vola; quando cade: esperienza (un decimo della vita),
     probabilità di un bonus, colore dei pezzi, scossa; spinta dei colpi; cadenza nelle ondate; prima
     pausa (con `cd_rand` > 0 costa un numero del generatore in più alla comparsa); per i giocatori
     automatici quanto pesa tra i mostri vicini e da che distanza ci si allontana; il passo. Per il
     mini-boss (se c'è): fattore della vita, nome, annuncio, messaggio della sconfitta, passo.
   - `BOSSES`: la parola della riga `boss:`, il nome per il registro, pianeta, raggio, altezza fin
     dove lo trovano i colpi, vita (da soli, al giro 1), le funzioni: `start`, `update`, `force_act`
     (prove), `hurt` (il danno che prende davvero), `on_lane` (sta correndo lungo la sua corsia);
     (0.9) `shore`: vive nella lava dell'arena ed esce sulla riva, che deve stare a meno di tanti metri
     da ogni casella dove si sta (`level_parse` rifiuta la mappa; 0: niente).
3. **Funzioni** nel file del pianeta, con le firme di `registry.h`:
   - un mostro: `void nome(Game& g, Monster& m, int k)`, un passo del mostro `k` (vivo e già uscito
     da terra: i contatori comuni li ha già fatti `monsters_update`);
   - un mini-boss: la stessa firma; arriva con `miniboss_spawn` (comune) e i suoi valori dalla riga;
   - un boss: `start` trova `g.boss` azzerato con tipo, vita e `alive` già messi (`boss_start`) e
     sceglie dove parte (`boss_spot`) e il resto; `update` gira a ogni passo della mappa, anche dopo
     la sconfitta; alla sconfitta: `boss_sweep_away`, messaggio, `xp_add(g, XP_BOSS)`.

## Attrezzi comuni (`monsters_int.h`, namespace `mon`)

- **Bersaglio e strada**: `pick_target`, `goal_of`, `steer` (dritto o lungo il campo dei percorsi),
  `move` (ostacoli, spinte, boss), `face_to`, `face_yaw`, `body_of`; gli stati `S_APPROACH`,
  `S_WINDUP`, `S_CHARGE`, `S_RECOVER` di `Monster::state`.
- **Colpi**: `touch_damage`, `lob` (colpo a parabola con la gravità del pianeta e il cerchio rosso
  dove cade), `shoot_scale` (pause più corte a ogni giro).
- **Grandi a piedi** (boss, mini-boss): `fits`, `line_ok`, `lane_free`, `grid_build`, `node_at`,
  `node_pos`, `field_build`, `field_way`, `crates_whole`, `boss_spot`, `boss_sweep_away`.
- **Mini-boss**: `elite_slow`, `elite_part`, `elite_reaches`, `elite_target`, `elite_steer`,
  `elite_call` (rinforzi), `lane_begin`, `lane_run`, `lane_marks_off` (cariche e picchiate segnate a
  terra).
- Fuori da `mon` (`game_int.h`): `monster_spawn`, `monster_r`, `monster_h`, `monster_center`,
  `hurt_player`, `shot_new`, `marker_new`, `burst`, `puff`, `add_shake`, `ev_sound`, `grav`,
  `diff_hp`, `diff_dmg`, `diff_speed`, `count_monsters`, `show_msg`.
- (0.7, la Luna) `Monster::under` e `Boss::under` (sotto terra: niente lo colpisce, non urta, non
  fa male toccando), `wave_new` (onda d'urto `MK_WAVE`: fa male a chi è a terra quando passa),
  `player_launch` (l'eroe lanciato in aria), `lob_time` (i tiri a parabola salgono uguali su ogni
  pianeta), le tane `V` (`Level::dens`, `level_den_at`, `level_hole_at`). Dettagli in
  `docs/pianeti/luna.md`.
- (0.8, Marte) la tempesta di sabbia (`storm.cpp`: `storm_on`, `storm_push`, `storm_lee_at`, `storm_hides`;
  la riga `tempesta:` delle mappe e `MapStyleDef::storm_every`, `storm_len`): il vento spinge chi
  cammina dentro `move`, tranne chi fa una mossa segnata a terra e chiama `brace(m)` nel suo passo (i
  mini-boss, chi vola e chi è sotto terra non sono mai spinti); `lane_blow` (un colpo lungo una
  corsia: chi c'è dentro è colpito e spinto lungo di essa); `web_new` e `web_at` (ragnatele `MK_WEB`:
  gli eroi a metà velocità); `pull_players` (risucchio verso un punto, a ogni fotogramma che dura);
  `MonDef::hurt` (il danno che un mostro prende davvero, 0: tutto); un boss con due corpi
  (`Boss::form`, `body_r`, `body_h`: `boss_r` e `boss_h` li usano quando non sono zero; `Boss::sky`).
  Dettagli in `docs/pianeti/marte.md`.
- (0.9, Venere) il terreno che brucia (`lava.cpp`: caselle `L`, `A`, `l`; `MonDef::hot` per i mostri che
  ci camminano come sul terreno, gli altri lo evitano come i crepacci con `monster_walk_body`); la lava
  che sale (la riga `piena:` delle mappe e `MapStyleDef::flood_every`, `flood_len`; `lava_rise` per il
  boss); le pozze (`pool_new`, `MK_POOL`; `SK_ACID` e `SK_MAGMA` le lasciano dove cadono);
  `MonDef::defeated` (quello che un mostro lascia quando cade: la nuvoletta di zolfo dei moscerini);
  nuotare nella lava (`Monster::under`, `Boss::under` sulle caselle `L`: `mon::swim`, `swim_way`,
  `swim_step`, `lava_under`, `lava_nearest`, `lava_shore`); il boss che vola (`boss_fly`, `Boss::fly_h`:
  da `BOSS_ALOFT` in su niente lo colpisce); `Marker::dmg` di un `MK_SWEEP` (la fiamma che brucia
  finché il segno sbiadisce). Dettagli in `docs/pianeti/venere.md`.
- (0.10, Mercurio) il sole che brucia (`sun.cpp`: la riga `sole:` delle mappe e
  `MapStyleDef::sun_every`, `sun_len`; l'ombra fino a 3 caselle dietro quello che è alto almeno 1 m,
  dalla parte opposta al sole, con `lee_cells`, e le caselle `n` di ombra perenne, `Level::night`;
  `sun_flare` per il boss; `pl_sunproof` per Lesto); il raggio lungo una corsia (`mon::beam_len`,
  `beam_blow`); chi vola e rimbalza sui muri (`mon::bounce_move`); la lingua che tira (`pull_player`); il
  pugno a razzo che va e torna (`SK_FIST`, `fist_new`), le piume (`SK_FEATHER`), la pozza di ferro fuso
  (`POOL_IRON`), la scia che rallenta (`MK_TRAIL`); le spinte mai in una buca sugli stili con
  `push_falls` (dalla 1.0 su ogni pianeta); le guglie dell'arena (`Level::spire`, `BossDef::spires`).
  Dettagli in `docs/pianeti/mercurio.md`.
- (0.11, Giove) le raffiche (`storm.cpp`: la riga `raffica:` delle mappe e `MapStyleDef::gust_every`,
  `gust_len`; il riparo fino a 3 caselle dietro quello che è alto almeno 1 m, con `lee_cells`;
  `gust_call` per il boss; `MonDef::windborne` per chi vola con il vento, `pl_gustproof` per Nembo); le
  correnti ascensionali (caselle `^` con la riga `corrente: X Z`, `Level::drafts`, `draft_landing`,
  `draft_arc`); il vuoto delle nubi in cui si nuota (`MapStyleDef::pit_clouds`: `mon::swim` e gli altri
  del nuoto nella lava valgono anche sulle caselle `O`; `mon::swim_land` per uscirne); la carica lungo una
  corsia (`mon::charge_len`, `charge_begin`, `charge_run`); il fulmine che salta (`mon::chain_plan`,
  `chain_fire`, il lampo `SK_BOLT`); il soffio in un settore (`mon::sector_blow`); i blocchi di ghiaccio
  (`SK_ICE`); l'occhio del boss (`Boss::shut`: i colpi si perdono); i mostri storditi (`monster_stun`);
  il boss sopra il vuoto in mezzo all'arena con l'anello di terra attorno (`BossDef::ring`). Dettagli in
  `docs/pianeti/giove.md`.
- Crepe (`MK_ROOT`, con `marker_new`): `open_at` quando si apre, `fire_at` quando spuntano le pietre,
  `dmg` il danno che porta. Le fa scattare `cracks_update` (`combat.cpp`, a ogni passo, prima del boss)
  su ogni pianeta: chi ci sta sopra (piedi sotto 1 m) prende `dmg` una volta per mossa (le crepe fatte
  nello stesso fotogramma si passano chi hanno colpito). Fino alla revisione della 0.7 lo faceva il
  passo del gladiatore, col suo danno.

Un colpo nuovo: un `SK_*` in `game_int.h` e la sua riga in `SHOTS` (`combat.cpp`): spinta, colore e
come si muove (dritto, a parabola, freccia, razzo; oppure una funzione nuova).

## Cose da non dimenticare

- **Partita identica**: passi fissi, `dmath.h`, una chiamata al generatore per istruzione, mai
  tempo vero (`LAVORARE.md`). Il disegno non entra nelle regole: suoni con `ev_sound`, misure
  condivise con i modelli in `shapes.h`.
- **Stato**: un mostro usa i campi di `Monster` (`state`, `state_t`, `cd`, `windup`, `cdx`, `cdz`,
  `hitmask`, `strafe`; i mini-boss `el_*`, `calls`), che `monster_spawn` e `miniboss_spawn`
  azzerano. Un boss che non si accontenta di `Boss` tiene il suo stato in una struttura sua dentro
  `Game`, azzerata dal suo `start` (e da `game_init`, che azzera tutto).
- **Impronta** (`game_state_hash` in `game.cpp`): posizione e vita dei mostri, i campi dei mini-boss
  e posizione, faccia, vita, azione e bersaglio del boss ci sono già. Uno stato nuovo che cambia la
  partita (un campo nuovo di `Monster`, lo stato di un boss nuovo) va aggiunto lì, in un blocco con
  il nome del pianeta, solo quando è diverso da zero (così la Terra resta con la stessa impronta).
- **Giocatori automatici**: non sanno di che tipo è un mostro, leggono le righe (`threat`,
  `bot_keep`) e i segni a terra: `MK_LOB` (dove cade un colpo), `MK_SWEEP` (fendente), `MK_LANE`
  (corsia di una carica), `MK_ROOT` (crepa), `MK_WAVE` (onda d'urto: la saltano), (0.9) `MK_POOL` (pozza:
  ci girano attorno) e un `MK_SWEEP` con `dmg` (una fiamma: ne stanno fuori finché brucia). Una mossa che fa
  male va segnata a terra con uno di questi, prima di colpire, o i giocatori automatici non la
  schivano; e il segno deve esserci ancora nel fotogramma del colpo (un cerchio che dura quanto la
  mossa sparisce un fotogramma prima: la vita del segno è la durata più uno o due).
- **Vento** (0.8): una mossa segnata a terra che il vento non deve spostare dal suo segno chiama
  `brace(m)` in ogni passo in cui dura.
- **Testi**: con `N_()` nelle righe e tradotti in `lang/testi.txt` (`tools/make_lang.py`); il
  registro (`plat_log`) in italiano senza `tr`.

## Cosa provare

- `tests/test_rules.cpp`, caso 14e: controlla da solo ogni riga (parole che riportano alla riga,
  valori, funzioni, messaggi, stili e boss, gravità); 14f le meccaniche della Luna, 14h quelle di
  Marte (tempeste, ragnatele, risucchio, colpo lungo una corsia, boss a due corpi), 14i quelle di
  Venere (terreno che brucia, lava che sale, pozze, nuoto nella lava, boss che vola), 14j quelle di
  Mercurio (il sole e l'ombra, raggio, rimbalzi, lingua che tira, Lesto, spinte mai in una crepa), 14r,
  14s e 14t quelle di Giove (le raffiche e il riparo, il vuoto, il nuoto nelle nubi, la carica, il
  fulmine che salta, l'occhio; le correnti ascensionali; Nembo).
- `tests/test_tasks.cpp`, caso 14: i messaggi delle righe (bersagli, mini-boss) stanno al loro
  posto in tutte le lingue.
- Una prova per ogni mossa di mostri e mini-boss (come `test_tasks` per i mini-boss della Terra) e
  per il boss (come `test_boss`, con `boss_force_act`); le mappe del pianeta con `test_maps` e, se
  hanno un mini-boss a piedi, il controllo dei passaggi di `level_parse`.
- La Terra non deve cambiare: `tools/verifica/riferimento.sh` contro la versione di prima e
  `tools/verifica/stessa_partita.sh`.

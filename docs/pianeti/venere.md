# Venere (0.9): il contratto

Questo commit mette Venere nel gioco **con dei segnaposto**: identificativi, righe delle tabelle, file
da riempire, le meccaniche comuni già finite (il terreno che brucia e la lava che sale prima di tutto),
quattro mappe giocabili da capo a fine. Da qui quattro lavori in parallelo (le "fette" V1–V4) che **non
toccano file comuni**: ognuna scrive solo nei suoi file (elenco in fondo). Le regole di lavoro restano
quelle di `docs/LAVORARE.md`; il progetto di Venere è in `docs/PIANO.md` (Progetto della 0.9). Il
modello è il contratto di Marte (`docs/pianeti/marte.md`).

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_VENERE` | `venere`, gravità **22** come la Terra (`WORLDS`); riga d'inizio "lava e acido bruciano: saltateli" |
| mostri | `MO_SALAMANDRA`, `MO_SPUTACIDO`, `MO_MOSCERINO`, `MO_TARTARUGA` | `salamandra/salamandre`, `sputacido`, `moscerino/moscerini`, `tartaruga/tartarughe` |
| mini-boss | delle righe di salamandra, sputacido, tartaruga | SALAMANDRA DI FUOCO (mappa 1), FIORE D'ACIDO (mappa 2), TARTARUGA MONTAGNA (mappa 3); il moscerino non ne ha |
| boss | `BOSS_DRAGO` | `drago`: DRAGO DI LAVA, vita 4600 |
| stili | `STYLE_CUPOLE`, `STYLE_VALLIS`, `STYLE_MAXWELL`, `STYLE_MAAT` | `cupole`, `vallis`, `maxwell`, `maat` (di serie: cupole per le mappe, maat per l'arena) |
| caselle | `C_LAVA`, `C_ACID`, `C_CRUST` | `L` lava, `A` acido, `l` crosta (`cell_hot`, `level_hot_at`, `Level::hot_cells`) |
| colpi | `SK_ACID`, `SK_MAGMA` | goccia d'acido e bolla di lava a parabola (`lob`, con `lob_time` e il cerchio rosso; `Shot::r` è il raggio del cerchio): dove cadono lasciano una pozza d'acido (5 s) o di lava (3 s) larga come il cerchio. `SK_LAVA` resta la bolla di Zolfo |
| segno a terra | `MK_POOL` | pozza (`pool_new`): di lava, d'acido o la nuvoletta di zolfo (`Marker::pool`, `POOL_*`) |
| suoni | `SND_LAVA_BUBBLE`, `SND_SIZZLE`, `SND_LAVA_RISE`, `SND_SALA_BREATH`, `SND_SALA_DIVE`, `SND_ACID_SPIT`, `SND_ACID_SPLASH`, `SND_GNAT_BUZZ`, `SND_SULFUR_PUFF`, `SND_TURTLE_ERUPT`, `SND_SHELL_ROLL`, `SND_DRAGON_ROAR`, `SND_DRAGON_BREATH`, `SND_DRAGON_EMERGE`, `SND_DRAGON_WINGS` | `audio.h`, blocco di Venere, in fondo a `SoundId`; la caduta in una voragine suona `SND_CREVASSE` (della Luna) |
| musiche | `MUS_CUPOLE`, `MUS_VALLIS`, `MUS_MAXWELL`, `MUS_MAAT` | |
| mappe | 13–16 della campagna | `venere1.txt` Le Cupole (compito abbatti: i camini di zolfo), `venere2.txt` Baltis Vallis (resisti 60), `venere3.txt` Maxwell Montes (scorta: il pallone sonda), `venere_boss.txt` Maat Mons (l'arena, con il lago di lava) |
| stati e mosse | `venere::SALA_*`, `ACID_*`, `GNAT_FLY`, `TURTLE_*`, `EM_WIDE_BREATH..EM_SHELL_ROLL`, `DA_*`; i tempi che il disegno condivide con le regole (`SALA_BREATH_*`, `FIRE_BREATH_*`, `TURTLE_SMOKE_T`, `DIVE_*`, `DRAGON_*`) | `game/sim/worlds/venere.h` |

Le funzioni dei mostri, dei mini-boss e del drago sono dichiarate in `game/sim/worlds/venere.h` (regole)
e in `game/view/draw_int.h` (aspetto): le fette ne cambiano il corpo, non il nome né gli argomenti.
Venere si apre battendo Fobos e Deimos: nel menu delle mappe non è più IN ARRIVO. Nelle prove dei menu
il pianeta finto ora è Mercurio (`test_menus`: le sue mappe sono quelle della Terra rinominate).

## Meccaniche comuni (finite, nei file comuni)

- **Lava, acido e crosta** (`game/sim/lava.cpp`; caselle `L`, `A`, `l`):
  - ci si cammina come sul terreno; chi ci ha i piedi sopra brucia: lava 20 al secondo (`LAVA_DPS`),
    acido 8 (`ACID_DPS`) e metà velocità (`acid_slows`, `player.cpp`), la crosta come la lava solo
    mentre la lava è su (`FLOOD_HIGH`); in aria niente. Una bruciatura ogni 15 fotogrammi
    (`HOT_EVERY`), la prima appena i piedi toccano, per la via comune dei colpi (`burn_player`: scudo,
    INVINCIBILE, invulnerabilità, il salto di Mochi), senza spinta né lampeggio d'invulnerabilità;
    `Player::hot`, `burn_cd`, `burn_got`;
  - chi non brucia: **Zolfo** (`pl_fireproof`: niente bruciature né rallentamento; i colpi dei
    mostri sì) e i mostri di Venere (`MonDef::hot`: camminano su lava, acido e crosta come sul
    terreno). I mostri degli altri pianeti (mappe personalizzate) le evitano come i crepacci, anche
    spinti: il loro corpo ha `BODY_HOT` (`monster_walk_body`, `level_blocks`, il campo dei percorsi
    `FLOW_HOT_BLOCK`);
  - vista: lava arancione che brilla (senza luce: è lei che fa luce) e si muove piano, acido verde che
    fuma, crosta scura con le crepe (`crust_turn`), accese durante l'annuncio e lava durante la piena
    (`push_hot` in `game_draw.cpp`, chiavi `TK_HOT` del terreno in `level_mesh.cpp`, superficie un
    po' più bassa: `HOT_SURFACE_Y`); i colori da `StyleAir` dello stile (`style_lava`...). Le
    animazioni vanno con il tempo della partita (`Game::tick`: ferme in pausa e con le carte), mai
    con il generatore. Fiammelle arancioni sull'eroe che brucia (`push_burning`) e numeri dei danni
    arancioni che si sommano;
  - giocatori automatici (`bot.cpp`): il campo dei percorsi gira attorno a lava e acido, e alla
    crosta dall'annuncio fino a quando si è raffreddata (`FLOW_HOT_AVOID`); solo se così la meta non
    si raggiunge (un'isola, una meta oltre un lago) le attraversano dove costano meno (`FLOW_HOT_COST`);
    mai una meta sul terreno che brucia (`cool_goal`), passi controllati (`step_ok`, `hot_under`),
    fuori dalla crosta all'annuncio (`hot_way_out`), le pozze come i cerchi che arrivano. Zolfo ci
    cammina;
  - le mappe hanno sempre una strada a piedi senza lava, acido e crosta (`test_maps`, caso 7: ogni
    casella di terreno, i punti m, gli oggetti, i bersagli, il tracciato e il cancello d'uscita; le
    isole in mezzo alla lava a un salto dalla riva);
  - registro: una riga quando un eroe comincia a bruciare ("giocatore 2 brucia: lava") e una quando
    smette (con il danno preso), mai a ogni bruciatura.
- **La lava sale** (`lava.cpp`; stato in `Game::flood`, `flood_t`, `flood_next`, `flood_high`,
  nell'impronta solo quando non è zero):
  - calendario: una ogni `Level::flood_every` secondi ±5 (un numero del generatore, in un'istruzione
    sua, solo sulle mappe con la piena), la prima dopo metà del periodo, contando dall'inizio della
    mappa o della zona rifatta; 3 secondi di annuncio (`FLOOD_WARN`: "LA LAVA SALE!", piccola "via
    dalla crosta che brilla", `SND_LAVA_RISE`, le crepe si accendono), poi la crosta è lava per
    `flood_len` secondi (`FLOOD_HIGH`, `SND_LAVA_BUBBLE` ogni tanto), poi 1 secondo per raffreddarsi
    (`FLOOD_COOL`). Se c'è già un messaggio grande sullo schermo l'annuncio aspetta che finisca e un
    terzo di secondo (nessuno dei due copre l'altro). Con la mappa vinta si raffredda e non ne
    arrivano altre;
  - riga della mappa `piena: OGNI DURATA` (da 20 a 120 e da 3 a 20 secondi, OGNI almeno 13 più di
    DURATA) o `piena: no`; senza, quella dello stile (`MapStyleDef::flood_every`, `flood_len`): cupole
    35 e 8, vallis 30 e 8, maxwell 50 e 8, maat, la Terra, la Luna e Marte niente;
  - il boss la fa salire quando vuole con `lava_rise(g, fotogrammi)` (anche dove la mappa dice no):
    annunciata come le altre. Registro: "lava: sale", "lava: la crosta e' lava", "lava: la crosta si
    e' raffreddata".
- **Pozze** (`pool_new(g, c, r, fotogrammi, POOL_*)`, segno `MK_POOL`, `pools_at`; `combat.cpp`):
  bruciano chi ci ha i piedi come il terreno del loro tipo (lava, acido); la nuvoletta di zolfo dei
  moscerini (10 al secondo, `SULFUR_DPS`) anche chi è in aria fino a 3 m, dopo un terzo di secondo
  (`SULFUR_GROW`: chi ha appena abbattuto un moscerino accanto a sé ha il tempo di uscirne). Al più 12
  pozze (`MAX_POOLS`): la più vecchia lascia il posto. Disegno di serie: un disco del colore del tipo
  che sbiadisce.
- **Nuotare nella lava** (`Monster::under`, `Boss::under`; `monsters_int.h`): sotto la lava niente lo
  colpisce, non urta e non fa male toccando; si muove solo sulle caselle `L` della zona (`swim_way`,
  `swim_step`, `mon::swim`), sempre con il centro sulla lava, ed esce dove la lava tocca il terreno
  libero. Attrezzi: `lava_under`, `lava_nearest(g, p, max, &out, fit_r)` (la lava più vicina; con
  `fit_r` solo dove ci sta un corpo così largo), `lava_shore(g, p, &out, &lago, fit_r)` (la riva più
  vicina a un eroe, sul lago di chi nuota). La vista disegna la cresta o la scia di bolle
  (`push_lava_wake`).
- **Boss che vola** (`boss_fly(g, h)`, `Boss::fly_h`): da `BOSS_ALOFT` (2 m) in su niente lo colpisce e
  non urta nessuno; più in basso si colpisce come a terra. La vista lo disegna in aria con l'ombra a
  terra (`push_air_shadow`).
- **Fiamme che durano** (`Marker::dmg` di un `MK_SWEEP`): il settore di un soffio che brucia da
  `fire_at` finché il segno sbiadisce; i giocatori automatici ne stanno fuori finché brucia. I settori
  stretti dei soffi hanno le loro forme (`SWEEP_SPANS` in `models.cpp`: salamandra, drago, salamandra
  di fuoco).
- **Testi del compito**: "ABBATTETE I CAMINI!" / "i camini di zolfo fanno uscire i moscerini" /
  "CAMINI %d/%d"; "SCORTATE IL PALLONE!", "IL PALLONE È ARRIVATO!", "PALLONE".
- **Voragini** (`O` su Venere): asciutte, cenere (`PC_ASH`), "GIÙ!", "G%d È CADUTO NELLA VORAGINE!"; nel
  registro "nella voragine" (`MapStyleDef::pit_name`, con l'articolo).
- **Luce di Venere** (`StyleAir` in `level_mesh.h`): cielo giallo e denso (`sky_top`, `sky_bot`), un
  velo caldo sul mondo (`veil`, `FrameDesc::haze_*`: dopo il mondo e prima dei segni a terra, uguale nei
  due renderer), luce calda. I segni a terra restano sopra il velo e sopra la lava.
- **B in un lago**: la casella del boss con la lava sui quattro lati è lava anche lei (`level_parse`): il
  drago parte da sotto.

## Segnaposto e chi li sostituisce

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **V1** mostri e mini-boss | salamandra, sputacido, moscerino, tartaruga; salamandra di fuoco, fiore d'acido, tartaruga montagna | semplici ma veri: la salamandra corre (4,4 m/s), sulla lava si tuffa e nuota (×1,4, al più 8 s) fino alla riva vicina al suo bersaglio, a 2,5 m soffia (settore di 3 m segnato 0,5 s, fiamma 0,3 s); lo sputacido tiene 6–9 m (indietreggia sotto i 4) e sputa una goccia d'acido col cerchio di 1 m solo se la goccia ci arriva (pozza 5 s); i moscerini volano a zig-zag e pungono, cadendo lasciano la nuvoletta di zolfo (0,9 m, 1,2 s); la tartaruga entro 10 m si pianta, fuma 0,8 s ed erutta tre bolle di lava (pozze 3 s). Salamandra di fuoco: soffio largo (5 m, segnato 0,75 s), tuffo sotto terra o sotto la lava e uscita su un cerchio di 2 m segnato 1 s sotto un eroe, tre salamandre a metà vita; fiore d'acido: tre gocce a ventaglio, quattro moscerini a 2/3 e a 1/3; tartaruga montagna: eruzione di cinque bolle, a 2/3 e a 1/3 due sputacido, il guscio (2 s senza danni) e la rotolata lungo una corsia segnata. Forme semplici (salamandra 862–904 triangoli, sputacido 794, moscerino 570, tartaruga 828; i mini-boss 1.050–1.132). Da fare: la pioggia acida del fiore, le forme finali, i tempi e la vita con i giocatori automatici |
| **V2** il drago | `venere::dragon_*`, la riga del boss | un ciclo semplice: nuota sotto la lava verso la riva vicina a un eroe, la lava ribolle su un cerchio di 2,5 m segnato 1 s ed esce (chi c'è è lanciato in aria); fuori soffia il fuoco (settore di 8 m segnato 1 s, fiamma 1,5 s che brucia finché dura) a chi è vicino o lancia bolle di lava ad arco a chi è lontano (pozze 3 s); dopo due attacchi si rituffa. A 2/3 e a 1/3 carte, ruggito ("IL DRAGO SI INFURIA!"), la lava sale nell'arena per 8 s, più veloce. Nell'ultima fase, una volta su due, vola (in alto niente lo colpisce), scende in picchiata su un cerchio segnato 1,2 s con l'onda d'urto e resta a terra 2 s prendendo il 50% in più. Corpo con il collo lungo, ali, aculei: 1.340–1.356 triangoli fuori dalla lava, 112 sotto. Da fare: il colpo di coda, la forma finale |
| **V3** mappe e stili | `maps/venere*.txt`, stili | le mappe di Marte copiate e adattate (le chiazze di lava, acido e crosta con la strada a piedi attorno, i camini, il pallone, le voragini); l'arena di Olimpo con il lago di lava ovale, due isole, la crosta sulla riva e il drago in mezzo; quattro tavolozze di basalto sotto il cielo giallo, il camino di zolfo, il pallone sonda con la navicella e le eliche, le voragini di cenere; tutti gli altri ganci di serie. Geometria fissa 12.238–17.844 triangoli (sotto la misura degli altri pianeti: `test_maps` per ora chiede da 10.000), paesaggio lontano quasi niente. Da fare: le cupole, il canale, i monti con la "neve di metallo", i ponti di basalto dell'arena, cancelli e paesaggi, 18–27 mila triangoli |
| **V4** suoni e testi | `engine/sounds/venere.cpp`, `lang/venere.txt` | un effetto semplice per ogni suono (tabella `CAL` giusta), quattro musiche di 8 battute (più basse delle altre: 5–6 LU sotto gli effetti), i 29 testi di Venere nelle 7 lingue da rivedere (atlante 2048×2432, 2414 righe usate). Da fare: i 15 effetti veri, le musiche da 40 battute, i testi rivisti |

Numeri di adesso (righe di `MONS`/`BOSSES`): salamandra vita 55, danno 14 (raggio 0,42, 4,4 m/s; chi la
tocca prende il 40%); sputacido 50/12 (1,3 m/s); moscerino 12/5 (vola); tartaruga 320/28 (raggio 0,48,
1,2 m/s). Mini-boss: salamandra di fuoco ×18 (990), fiore d'acido ×22 (1100), tartaruga montagna ×5,25
(1680, larga come il golem antico e il rover corazzato: le mappe di Venere sono controllate per lei,
`level_parse`). Drago raggio 1,4 e altezza 4 (la riga), vita 4600; vola a 4,5 m. La lava sale ogni 35 s
±5 per 8 s su Le Cupole, ogni 30 su Baltis Vallis, ogni 50 su Maxwell Montes; nell'arena la fa salire il
drago. Con i giocatori automatici (prove con le carte, una mappa dopo l'altra): Le Cupole 1,9 minuti in
2, 3,4 da soli, 2,0 in 4; Baltis Vallis 3,1 / 3,6 / 2,5; Maxwell Montes 3,0 / 4,2 / 2,5; il drago 1,5 /
3,6 / 1,4; nessuna caduta e al più una vita persa.

## File di ogni fetta (gli unici che tocca)

- **V1**: `src/game/sim/worlds/venere.cpp`, `src/game/view/worlds/venere.cpp` (con l'aspetto di
  `SK_ACID` e di `SK_MAGMA`), `tests/test_venere_mostri.cpp`, le righe di Venere di `MONS`
  (`worlds/registry.cpp`) e di `MONSTER_LOOKS` (`view/worlds/looks.cpp`), le righe dei due colpi di
  `SHOT_LOOKS`.
- **V2**: `src/game/sim/worlds/venere_drago.cpp`, `src/game/view/worlds/venere_drago.cpp`,
  `tests/test_venere_boss.cpp`, la riga del boss di `BOSSES` e di `BOSS_LOOKS`. Le bolle del drago sono
  `SK_MAGMA` (l'aspetto è di V1: se V2 ne vuole uno suo, lo chiede).
- **V3**: `maps/venere1.txt`, `venere2.txt`, `venere3.txt`, `venere_boss.txt`, `maps/LEGGIMI.txt`,
  `src/game/view/worlds/venere_styles.cpp`, le righe di Venere di `MAP_STYLES`, `tests/test_maps.cpp`.
- **V4**: `src/engine/sounds/venere.cpp` (con la sua tabella `CAL`: `make test-audio`), `lang/venere.txt`
  (poi `tools/make_lang.py` e `tools/make_font.py`: si consegnano i tre file generati).
- `game/sim/worlds/venere.h`: V1 la sua parte (stati e mosse dei mostri e dei mini-boss, i loro tempi),
  V2 la sua (`DA_*`, `DRAGON_*` e i campi di `Boss` che usa il drago); nomi e argomenti delle funzioni
  restano.

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte.

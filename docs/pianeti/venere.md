# Venere (0.9): il contratto

Il commit del contratto mise Venere nel gioco **con dei segnaposto**: identificativi, righe delle
tabelle, file da riempire, le meccaniche comuni già finite (il terreno che brucia e la lava che sale
prima di tutto), quattro mappe giocabili da capo a fine. Da lì quattro lavori in parallelo (le "fette"
V1–V4) che **non toccavano file comuni**: ognuna scriveva solo nei suoi file (elenco in fondo). Ora le
quattro fette sono fatte (sotto, "Segnaposto e chi li ha sostituiti") e la revisione indipendente è
corretta: le spinte mai sul terreno che brucia, il tuffo della salamandra di fuoco sempre sulla terra
sicura, la piena chiesta dal drago che non si perde, i messaggi che aspettano la fine dell'annuncio
della lava, i giocatori automatici fuori dalle pozze, l'arena con la riva lontana rifiutata, il drago in
volo dalla parte lontana dalla telecamera. Le regole di lavoro restano quelle di `docs/LAVORARE.md`; il
progetto di Venere è in `docs/PIANO.md` (Progetto della 0.9). Il modello è il contratto di Marte
(`docs/pianeti/marte.md`).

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
    fuori dalla crosta all'annuncio (`hot_way_out`), le pozze come i cerchi che arrivano. Dalla
    revisione: le pozze contano come il terreno che brucia (`hot_under`, `hot_way_out`); chi ci ha i
    piedi sopra (spinto, lanciato, girato da una voragine) ne esce per la via più corta che raggiunge in
    linea retta, senza muri (anche seguendo un campo che gira attorno al caldo: solo quello che lo
    attraversa, `FLOW_HOT_COST`, si segue dentro); da una pozza, se può, non per la lava o l'acido
    (`burns_between`), e con i piedi nella lava non scappa dalle pozze: prima esce dalla lava; la fuga da
    una pozza sceglie una direzione libera da muri; vicino a una voragine non si gira mai verso il caldo;
    fermo sulla riva non salta se ricadrebbe sul caldo entro 3 m (`hot_ahead`: si sposta solo di lato; il
    salto lo portava nel lago). Zolfo ci cammina;
  - le mappe hanno sempre una strada a piedi senza lava, acido e crosta (`test_maps`, caso 7: ogni
    casella di terreno, i punti m, gli oggetti, i bersagli, il tracciato e il cancello d'uscita; le
    isole in mezzo alla lava a un salto dalla riva);
  - registro: una riga quando un eroe comincia a bruciare ("giocatore 2 brucia: lava") e una quando
    smette (con il danno preso), mai a ogni bruciatura;
  - **nessuna spinta porta un eroe sul terreno che brucia** (`push_burns`): mai su un terreno che brucia
    più di quello dove sta (il pavimento, poi la crosta, poi quello che brucia adesso: lava, acido, la
    crosta nella piena), né in una pozza dove non è; come sulle altre mappe nessuna spinta butta in un
    burrone. Vale una volta sola per tutte: la spinta dei colpi, delle onde, delle bombe (nel movimento
    dell'eroe, `player.cpp`: lì si ferma, consumata; i suoi passi contano) e i corpi che spostano
    (`task_nudge_player`: i mini-boss, il pallone). Chi è già sul caldo può esserne spinto fuori. Dove
    non c'è niente che brucia (la Terra, la Luna, Marte) non cambia niente.
- **La lava sale** (`lava.cpp`; stato in `Game::flood`, `flood_t`, `flood_next`, `flood_high`,
  nell'impronta solo quando non è zero):
  - calendario: una ogni `Level::flood_every` secondi ±5 (un numero del generatore, in un'istruzione
    sua, solo sulle mappe con la piena), la prima dopo metà del periodo, contando dall'inizio della
    mappa o della zona rifatta; 3 secondi di annuncio (`FLOOD_WARN`: "LA LAVA SALE!", piccola "via
    dalla crosta che brilla", `SND_LAVA_RISE`, le crepe si accendono), poi la crosta è lava per
    `flood_len` secondi (`FLOOD_HIGH`, `SND_LAVA_BUBBLE` ogni tanto), poi 1 secondo per raffreddarsi
    (`FLOOD_COOL`). Se c'è già un messaggio grande sullo schermo l'annuncio aspetta che finisca e un
    terzo di secondo, e un messaggio grande che arriva durante l'annuncio aspetta la sua fine e un terzo
    di secondo (`show_msg`, `Game::msg_hold`: il più nuovo, poi intero; non quando la lotta è finita,
    tutti a terra o mappa vinta): nessuno dei due copre l'altro, il pericolo resta leggibile. Con la
    mappa vinta si raffredda e non ne arrivano altre;
  - riga della mappa `piena: OGNI DURATA` (da 20 a 120 e da 3 a 20 secondi, OGNI almeno 13 più di
    DURATA) o `piena: no`; senza, quella dello stile (`MapStyleDef::flood_every`, `flood_len`): cupole
    35 e 8, vallis 30 e 8, maxwell 50 e 8, maat, la Terra, la Luna e Marte niente;
  - il boss la fa salire quando vuole con `lava_rise(g, fotogrammi)` (anche dove la mappa dice no):
    annunciata come le altre. Se ce n'è già una annunciata o su (un secondo ruggito poco dopo il primo,
    un ruggito durante una piena del calendario), quella dura almeno quanto chiesto da adesso; se una si
    sta raffreddando, ne sale una nuova; mai un annuncio senza la sua piena intera. Registro: "lava:
    sale", "lava: la crosta e' lava", "lava: la crosta si e' raffreddata".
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
  drago parte da sotto. Dalla revisione: dove l'arena ha la lava, ogni casella dove si sta ha la riva
  (la lava accanto al terreno o alla crosta, non all'acido: dove il drago esce) a meno di 9 m
  (`BossDef::shore`), o la mappa è rifiutata con la prima casella troppo lontana (un lago chiuso da
  muri con l'acido come riva: il drago restava in mezzo e le lotte non finivano).

## Segnaposto e chi li ha sostituiti

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **V1** mostri e mini-boss | salamandra, sputacido, moscerino, tartaruga; salamandra di fuoco, fiore d'acido, tartaruga montagna | fatta (non più segnaposto): la salamandra sulla lava si tuffa e nuota sotto (non si colpisce, ×1,45, solo sulla lava) ed esce accanto all'eroe; a 2,5 m la gola si gonfia col settore segnato 0,5 s, poi la fiamma di 3 m (un muro la ferma); lo sputacido tiene 6–9 m e dietro un muro gira finché l'eroe lo vede, goccia ad arco col cerchio di 1 m e pozza di 5 s (al più 7 pozze fresche; se l'arco è chiuso la goccia cade dal cielo sul suo cerchio); i moscerini girano attorno all'eroe e pungono uno alla volta, la nuvoletta di zolfo non si sovrappone a un'altra e ce ne sono al più 4 (dieci moscerini abbattuti da una bomba fanno 3 nuvolette); la tartaruga fuma 0,8 s, poi tre bolle una dopo l'altra, ognuna sul cerchio dov'è un eroe (pozze di 3 s). Salamandra di fuoco: soffio largo (segnato 0,75 s), tuffo sotto l'eroe che le ha fatto più male (cerchio segnato 1 s; chi resta è lanciato senza spinta, sempre sulla terra sicura come dal drago, con il volo vero e il suo corpo che lo sposta: `toss_safe`); fiore d'acido a 6–9 m: ventaglio di tre gocce, ogni tre attacchi la pioggia di 7 gocce segnate una alla volta (mai davanti a chi corre); tartaruga montagna: eruzione di cinque bolle, guscio di 2 s e rotolata lungo la corsia segnata, uno sputacido a ogni terzo. I mini-boss arrivano su ogni casella dell'ultima zona. Forme finali col contorno: salamandra 838–886 triangoli, sputacido 880, moscerino 586, tartaruga 886–986; mini-boss 1.078–1.286 |
| **V2** il drago | `venere::dragon_*`, la riga del boss | fatto (non più segnaposto): sotto la lava non si colpisce, la scia di bolle si vede solo sulla lava (passa sotto ponti e strisce di roccia fino a 3 caselle); esce sulla riva di chi gli ha fatto più danno di recente, altrimenti a turno: cerchio di 2,5 m segnato 1 s, colpo da 18, chi c'è è lanciato sempre su terra sicura, con il volo vero e la spinta del suo corpo (mai lava, acido, crosta che brucia, pozze, segni o muri; la crosta fredda solo se non c'è altro; chi è dentro il suo corpo quando arriva un colpo è lanciato, non spinto); fuori 4,5–5 s due attacchi: soffio (settore di 8 m segnato 1 s, fiamma 1,5 s, 22 più le bruciature), coda a chi gli sta dietro (settore segnato 0,6 s, 20, spinta su terra sicura), bolle `SK_MAGMA` (3, 4 o 5 secondo la fase, solo su un arco che scende nel loro cerchio, più alto e lento se serve; pozze 3 s); poi si rituffa. Non comincia una mossa mentre qualcuno lanciato è ancora in aria. Fasi a 2/3 e 1/3: carte, ruggito ("IL DRAGO SI INFURIA!", "IL DRAGO È FURIOSO!"; durante il ruggito prende 1/4 del danno), la lava sale per 8 s, più veloce. Ultima fase, un'uscita su due: vola (lassù non si colpisce, l'ombra a terra; dalla revisione va avanti e indietro sopra la lotta dalla parte lontana dalla telecamera, mai tra la telecamera e gli eroi), picchiata da lì su un cerchio segnato 1,2 s con l'onda (resta in alto e scende solo alla fine: il cerchio si vede finché non è quasi finito) (un colpo solo: l'onda lascia stare chi il cerchio ha colpito), stordito 2 s (+50%). I cerchi sotto un eroe (bolle, picchiata) stanno 0,3 m fuori centro, dal lato opposto alla terra più aperta. Mai bloccato (mossa più lunga 539 fotogrammi, sotto la lava al più 600, in aria 222). Testa con le corna di basalto, occhi del colore della fase, collo lungo con le giunture che brillano, scaglie con le crepe arancioni, ali di roccia con la membrana di fuoco in volo, coda a clava; sconfitto affonda nella lava. Triangoli 1.494–1.718 fuori, 64–168 sotto |
| **V3** mappe e stili | `maps/venere*.txt`, stili | fatta: Le Cupole (`piena: 35 8`: cupole larghe e basse con le crepe accese, un fiume di lava stretto da saltare, pozze d'acido, tre camini lontani tra loro, un lago per la salamandra di fuoco), Baltis Vallis (`piena: 30 8`: il canale di lava attraverso le tre zone, ponti, argini a strati, tanta crosta), Maxwell Montes (`piena: 50 8`: vette con la neve di metallo, laghi d'acido nelle valli, il pallone sonda su 31 caselle di binario), Maat Mons (caldera ovale 36×28 con il lago in mezzo, isole a ovest e a est da raggiungere con un salto, quella a nord con un ponte, la crosta sulla riva a meno di 9 m da ogni casella); sempre una strada a piedi senza lava, acido né crosta; capsula fuori strada; quattro tavolozze con tutti i ganci. Geometria fissa 19.811–25.993 triangoli (`test_maps` di nuovo da 18.000) |
| **V4** suoni e testi | `engine/sounds/venere.cpp`, `lang/venere.txt` | fatta: i 15 effetti (lo sfrigolio resta acceso finché brucia; il rombo della lava che sale dura l'annuncio), le quattro musiche da 40 battute (Le Cupole sol minore armonico 80, Baltis Vallis si minore 120, Maxwell Montes mi lidio 96, Maat Mons re minore armonico 148; 5,2–5,6 LU sotto gli effetti), i testi rivisti nelle 7 lingue (atlante 2048×2432, 2417 righe usate) |

Numeri di adesso (righe di `MONS`/`BOSSES`): salamandra vita 55, danno 14 (raggio 0,42, 4,4 m/s; chi la
tocca prende il 40%); sputacido 50/12 (1,3 m/s); moscerino 12/5 (vola); tartaruga 320/28 (raggio 0,48,
1,2 m/s). Mini-boss: salamandra di fuoco ×18 (990), fiore d'acido ×20 (1000), tartaruga montagna ×3,6
(1152, larga come il golem antico e il rover corazzato: le mappe di Venere sono controllate per lei,
`level_parse`). Drago raggio 1,4 e altezza 4 (la riga), vita 4600; vola a 4,5 m. La lava sale ogni 35 s
±5 per 8 s su Le Cupole, ogni 30 su Baltis Vallis, ogni 50 su Maxwell Montes; nell'arena la fa salire il
drago. Una pozza brucia fin dove si vede: negli ultimi 40 fotogrammi (30 la nuvola di zolfo) si ritira, e
con lei il cerchio che brucia (`pool_fade`).

Durate con i giocatori automatici (mappe e mostri finali; da soli, in 2 e in 4; dopo le correzioni della
revisione): Le Cupole 3,0/2,2/1,8 minuti (mini-boss 26/21/21 s), Baltis Vallis 3,2/3,0/2,5 (36/31/12 s),
Maxwell Montes 3,1/2,9/2,8 (32/31/27 s), nessuna caduta e nessuna zona rifatta (`test_venere_mostri`,
prova 15). Il drago su Maat Mons (`test_venere_boss --lotte 2`): 1,4–2,7 minuti da soli, 0,9–1,5 in 2,
1,3–1,4 in 4; 0–4 colpi presi, nessuna caduta (con 12 fotogrammi di ritardo sui segni 0–3 colpi, tutti
dal soffio).

## File di ogni fetta (gli unici che toccava)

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
- In comune tra V1 e V2 (dalla revisione): `game/sim/worlds/venere_lancio.cpp`, dove atterra chi un colpo
  lancia in aria (`toss_safe`: il tuffo della salamandra di fuoco e i colpi del drago).

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte.

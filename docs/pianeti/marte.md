# Marte (0.8): il contratto

Questo commit mette Marte nel gioco **con dei segnaposto**: identificativi, righe delle tabelle, file
da riempire, le meccaniche comuni già finite (la tempesta di sabbia prima di tutto), quattro mappe
giocabili da capo a fine. Da qui quattro lavori in parallelo (le "fette" M1–M4) che **non toccano file
comuni**: ognuna scrive solo nei suoi file (elenco in fondo). Le regole di lavoro restano quelle di
`docs/LAVORARE.md`; il progetto di Marte è in `docs/PIANO.md` (Progetto della 0.8). Il modello è il
contratto della Luna (`docs/pianeti/luna.md`).

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_MARTE` | `marte`, gravità **22** come la Terra (`WORLDS`); riga d'inizio "tempeste di sabbia: al riparo dietro i muri" |
| mostri | `MO_RAGNO`, `MO_SPUTASABBIA`, `MO_DIAVOLETTO`, `MO_ROVER` | `ragno/ragni`, `sputasabbia`, `diavoletto/diavoletti`, `rover` |
| mini-boss | delle righe di ragno, diavoletto, rover | RAGNO GIGANTE (mappa 2), DIAVOLO DI POLVERE (mappa 1), ROVER CORAZZATO (mappa 3); lo sputasabbia non ne ha |
| boss | `BOSS_FOBOS_DEIMOS` | `fobos_deimos`: FOBOS E DEIMOS, vita 4200, un boss con due corpi |
| stili | `STYLE_DUNE`, `STYLE_CANYON`, `STYLE_POLO`, `STYLE_OLIMPO` | `dune`, `canyon`, `polo`, `olimpo` (di serie: dune per le mappe, olimpo per l'arena) |
| colpi | `SK_METEOR`, `SK_SPLINTER` | meteorite a parabola dalla luna in cielo (`lob`, con `lob_time` e il cerchio rosso; `Shot::r` è il raggio del cerchio); scheggia lenta dritta (l'anello di Deimos) |
| segno a terra | `MK_WEB` | ragnatela (`web_new`) |
| suoni | `SND_SPIDER_HISS`, `SND_SPIDER_LEAP`, `SND_WEB`, `SND_SAND_DIG`, `SND_SAND_JET`, `SND_DEVIL_WHIRL`, `SND_ROVER_ENGINE`, `SND_ROVER_CRASH`, `SND_DRILL`, `SND_STORM_COME`, `SND_STORM_GUST`, `SND_MOON_FALL`, `SND_MOON_RISE`, `SND_METEOR`, `SND_MOONS_ROAR` | `audio.h`, blocco di Marte; la caduta in un burrone suona `SND_CREVASSE` (della Luna) |
| musiche | `MUS_DUNE`, `MUS_CANYON`, `MUS_POLO`, `MUS_OLIMPO` | |
| mappe | 9–12 della campagna | `marte1.txt` Le Dune Rosse (compito abbatti: i nidi dei ragni), `marte2.txt` Valles Marineris (resisti 60), `marte3.txt` Il Polo Nord (scorta: la sonda), `marte_boss.txt` Il Monte Olimpo (l'arena, nella caldera) |
| stati e mosse | `marte::SPIDER_*`, `SAND_*`, `DEVIL_SPIN`, `ROVER_*`, `EM_PULL..EM_TWO_CHARGES`, `FORM_*`, `FD_*` | `game/sim/worlds/marte.h` |

Le funzioni dei mostri, dei mini-boss e delle lune sono dichiarate in `game/sim/worlds/marte.h`
(regole) e in `game/view/draw_int.h` (aspetto): le fette ne cambiano il corpo, non il nome né gli
argomenti. Marte si apre battendo il verme della Luna: nel menu delle mappe non è più IN ARRIVO.

L'arena doveva chiamarsi *La Caldera del Monte Olimpo*: nel menu delle mappe la riga di un'arena ha
circa 215 pixel accanto alla targhetta BOSS e "LA CALDERA DEL MONTE OLIMPO" ne prende 283 (in inglese
289): il nome è quello del monte, *Il Monte Olimpo* (la prova d'impaginazione di `test_menus` lo
controlla in tutte le lingue). Se M3 o M4 vogliono la caldera nel nome, deve stare in quella misura.

## Meccaniche comuni (finite, nei file comuni)

- **Tempesta di sabbia** (`game/sim/storm.cpp`, stato in `Game::storm`, `storm_t`, `storm_next`,
  `storm_yaw`, `storm_lee`, nell'impronta solo quando non è zero):
  - calendario: una ogni `Level::storm_every` secondi ±5 (un numero del generatore, in un'istruzione
    sua, solo sulle mappe con le tempeste), la prima dopo metà del periodo, contando dall'inizio della
    mappa o della zona rifatta; 3 secondi di annuncio (`STORM_WARN`), poi `storm_len` secondi di vento
    (`STORM_WIND`) verso una delle 8 direzioni. Con la mappa vinta il vento si ferma;
  - riga della mappa `tempesta: OGNI DURATA` (da 20 a 120 e da 3 a 20 secondi, OGNI almeno 13 più di
    DURATA) o `tempesta: no`; senza, quella dello stile (`MapStyleDef::storm_every`, `storm_len`):
    dune, canyon e polo 40 e 8, olimpo, la Terra e la Luna niente;
  - il vento spinge a 1,5 m/s (`STORM_PUSH`) eroi e mostri che camminano, dentro il loro movimento
    normale: mai in un muro, un ostacolo o una tana; in un burrone sì per gli eroi (è una caduta), i
    mostri che camminano li evitano come sempre. Non spinge chi è al riparo, chi vola (va più veloce:
    `storm_on(g)`), i mini-boss, chi è sotto terra, il boss e chi fa una mossa segnata a terra
    (`mon::brace(m)` nel suo passo: resta sul suo segno);
  - riparo: le caselle fino a 3 (`STORM_LEE`) sottovento a qualcosa alto almeno 1 m (muri, rocce,
    alberi, blocchi `c`, casse intere, cancelli chiusi, bersagli in piedi), calcolate quando comincia
    il vento (`storm_lee_at`); un muretto `=` non ripara;
  - vista: nel vento i mostri vedono gli eroi solo entro 7 m (`STORM_SIGHT`: niente bersaglio nuovo più
    in là, il vecchio si segue fin dove è stato visto, `pick_target` ed `elite_target`) e dagli eroi i
    mostri si vedono solo entro 7 m (`monster_drawn`);
  - HUD: "ARRIVA LA TEMPESTA!" con la riga "il vento spinge: al riparo dietro i muri" e due frecce al
    bordo da dove soffia (lampeggiano durante l'annuncio); vista: cielo e luce più arancioni, foschia
    (`FrameDesc::haze_*`: un velo dopo il mondo e prima dei segni a terra, uguale nei due renderer),
    sabbia che corre (dal numero del fotogramma, mai dal generatore della partita); i segni a terra
    sempre sopra la foschia; suoni `SND_STORM_COME` e `SND_STORM_GUST`;
  - giocatori automatici: si piegano contro il vento (`wind_lean` in `bot.cpp`) e si tengono lontani
    dall'orlo dei burroni.
- **Ragnatele** (`web_new(g, c, r, frames)`, segno `MK_WEB`, `web_at`): chi ci cammina con i piedi a
  terra va a metà velocità; i mostri no. Disegno di serie: disco bianco con i fili (`M.mark_web`).
- **Risucchio** (`pull_players(g, c, r, speed)`, a ogni fotogramma che dura): gli eroi a terra entro r
  vanno verso c a quella velocità, mai oltre il centro, dentro il loro movimento (`Player::pull_x`,
  `pull_z`, consumati dal passo dopo: mai in un muro).
- **Colpo lungo una corsia** (`mon::lane_blow(g, from, yaw, len, half_w, dmg, knock)`): chi ha i piedi a
  terra nel rettangolo (largo `half_w` più il raggio dell'eroe) prende il danno una volta ed è spinto
  lungo la corsia; chi è in aria no.
- **Danno vero di un mostro** (`MonDef::hurt`, 0 per tutti gli altri): il rover stordito contro un muro
  prende il 50% in più.
- **Boss con due corpi** (`Boss::form`, `body_r`, `body_h`, `sky`): una sola vita; `boss_r` e `boss_h`
  sono quelli del corpo giù (`body_r` > 0, altrimenti quelli della riga); la luna in cielo ha una
  posizione e niente la colpisce; il cambio è una mossa del boss (`FD_SWITCH`, con `wave_new` dove
  cade l'altra); la vista disegna quella giù e quella in cielo.
- **Testi del compito**: "ABBATTETE I NIDI!" / "i nidi dei ragni chiamano i mostri" / "NIDI %d/%d";
  "SCORTATE LA SONDA!", "LA SONDA È ARRIVATA!", "SONDA".
- **Burroni** (`O` su Marte): asciutti, polvere rossa (`PC_MARS_DUST`), "GIÙ!", "G%d È CADUTO NEL
  BURRONE!".

## Segnaposto e chi li sostituisce

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **M1** mostri e mini-boss | ragno, sputasabbia, diavoletto, rover; diavolo di polvere, ragno gigante, rover corazzato | ragno: a 3 m si impenna con la corsia corta segnata, salta (come la carica dello scorpione), una ragnatela dove atterra; sputasabbia: sotto la sabbia (`under`) va a 7 m dal bersaglio, esce, segna la corsia e spara il getto (`lane_blow`), poi si rituffa; diavoletto: vola come lo scarabeo, più veloce nel vento; rover: corsia lunga e carica, stordito contro un muro. Diavolo di polvere: cerchio di 4 m e risucchio; ragno gigante: gran salto su un cerchio (anche verso chi sta in una nicchia) e tre ragnatele a ventaglio; rover corazzato: due cariche di fila. Forme semplici. Mancano: lo zig-zag del ragno, il trapano del rover (`SND_DRILL` non suona ancora), i sassi del diavolo di polvere, il trapano a giro intero del rover corazzato |
| **M2** Fobos e Deimos | `marte::moons_*`, righe del boss e dei due colpi | fatto (non più segnaposto): Fobos rotola lungo una corsia segnata e rimbalza una volta sul muro (la corsia dopo il rimbalzo segnata insieme alla prima) o salta su un cerchio di 2,5 m con l'onda; Deimos fa tre scatti di fila, ogni corsia segnata prima del suo scatto, o gira e spara l'anello di schegge lente (`SK_SPLINTER`, ognuna sul suo raggio segnato: si passa tra due raggi o si salta); quella in cielo (a 5 m, più piccola, in un angolo in alto dell'immagine anche sullo schermo della console) lascia cadere meteoriti col cerchio rosso, la metà mentre l'altra attacca; il cambio dopo due attacchi (dopo ognuno nell'ultima fase); a 2/3 e 1/3 carte ed eclissi (le lune allineate, "SI ARRABBIANO!", il cielo e il mondo scuri con `BossLook::gloom`), poi più veloci e più meteoriti. Due lune bitorzolute con la faccia (Fobos piena di crateri, Stickney per bocca; Deimos più liscia), 1.016–1.288 triangoli l'una. Non manca niente |
| **M3** mappe e stili | `maps/marte*.txt`, stili | griglie copiate da quelle della Luna (pulci→diavoletti, talpe→ragni, sputasassi→sputasabbia, golem→rover), le righe `tempesta: 40 8`; arena senza tane, con la `B` dove Fobos ci sta; quattro tavolozze semplici (rossa, ocra, bianca, basalto), il nido e la sonda semplici, il resto di serie |
| **M4** suoni e testi | `engine/sounds/marte.cpp`, `lang/marte.txt` | fatta: i 15 effetti, le quattro musiche da 40 battute, i testi rivisti nelle 7 lingue (atlante 2048×2304, 2276 righe usate) |

Numeri di adesso (righe di `MONS`/`BOSSES`): ragno vita 60, danno 14 (raggio 0,42); sputasabbia 55/16
(getto lungo fino a 9 m, largo 1,2, spinge a 26 m/s); diavoletto 14/5 (vola); rover 300/28 (raggio
0,48, come il guerriero). Mini-boss: diavolo di polvere ×50 (700), ragno gigante ×16 (960, largo 1,6 m
come la talpa gigante), rover corazzato ×5,6 (1680, largo 1,8 m come il golem antico): le mappe di
Marte sono controllate per loro (`level_parse`). Fobos raggio 1,5 e altezza 3,2 (la riga), Deimos 0,9 e
2,0 (`marte_lune.cpp`); vita 4200. Tempeste ogni 40 s ±5 per 8 s.

## File di ogni fetta (gli unici che tocca)

- **M1**: `src/game/sim/worlds/marte.cpp`, `src/game/view/worlds/marte.cpp`,
  `tests/test_marte_mostri.cpp`, le righe di Marte di `MONS` (`worlds/registry.cpp`) e di
  `MONSTER_LOOKS` (`view/worlds/looks.cpp`).
- **M2**: `src/game/sim/worlds/marte_lune.cpp`, `src/game/view/worlds/marte_lune.cpp` (con l'aspetto di
  `SK_METEOR` e `SK_SPLINTER`), `tests/test_marte_boss.cpp`, la riga del boss di `BOSSES` e di
  `BOSS_LOOKS`, le righe dei due colpi di `SHOT_LOOKS`.
- **M3**: `maps/marte1.txt`, `marte2.txt`, `marte3.txt`, `marte_boss.txt`, `maps/LEGGIMI.txt`,
  `src/game/view/worlds/marte_styles.cpp`, le righe di Marte di `MAP_STYLES`, `tests/test_maps.cpp`.
- **M4**: `src/engine/sounds/marte.cpp` (con la sua tabella `CAL`: `make test-audio`), `lang/marte.txt`
  (poi `tools/make_lang.py` e `tools/make_font.py`: si consegnano i tre file generati).
- `game/sim/worlds/marte.h`: M1 la sua parte (stati e mosse dei mostri e dei mini-boss), M2 la sua
  (`FORM_*`, `FD_*` e i campi di `Boss` che usano le lune); nomi e argomenti delle funzioni restano.

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte.

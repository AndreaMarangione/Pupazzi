# L'aspetto delle mappe di un pianeta

Come si danno i colori, gli oggetti e il paesaggio alle mappe di un pianeta nuovo (dalla 0.7). Le
regole generali sono in `docs/LAVORARE.md`, com'è fatto il gioco in `docs/ARCHITETTURA.md`.

## Dove sta cosa

| file | cosa c'è |
|---|---|
| `src/game/view/level_mesh.cpp` | la parte comune: terreno, bordi, muri, acqua, margini, cancelli, sfondo lontano, oggetti che si muovono, e i comportamenti predefiniti |
| `src/game/view/level_look.h` | quello che serve a un file di pianeta: `struct Style`, gli aiuti per costruire le mesh, il contesto della mappa in costruzione (`B`) |
| `src/game/view/worlds/styles.cpp` | la tabella degli stili: una riga per ogni `STYLE_*`, nello stesso ordine |
| `src/game/view/worlds/terra_styles.cpp` | i quattro stili della Terra (Piramidi, Chichen Itza, Muraglia, Colosseo): l'esempio da copiare |
| `src/game/view/worlds/<pianeta>_styles.cpp` | gli stili di un pianeta nuovo (il Makefile compila da solo ogni file di `worlds/`) |

Il resto della vista legge di uno stile solo `StyleInfo` (`level_mesh.h`, con `level_style_info`):
la musica (`view.cpp`), l'altezza del bagliore sopra un bersaglio del compito "abbatti" e la riga
dell'HUD dei bersagli (`game_draw.cpp`).

## Aggiungere uno stile

1. **L'identificativo** (non è della vista): `STYLE_<NOME>` nell'enum di `src/game/sim/level.h`,
   prima di `NSTYLES`, e la sua riga in `MAP_STYLES` di `src/game/sim/worlds/registry.cpp` (la parola
   della riga `stile:` delle mappe, il pianeta e il resto: vedi `docs/pianeti/regole.md`).
2. **La riga nella tabella** di `worlds/styles.cpp`: la dichiarazione `extern const Style LOOK_<NOME>;`
   e `&LOOK_<NOME>,` nella posizione del suo `STYLE_*`. Un `static_assert` controlla che le righe
   siano tante quanti gli stili.
3. **Lo stile** nel file del pianeta, dentro `namespace mapstyle`: `const Style LOOK_<NOME> = { ... };`
   con tutti i campi nell'ordine di `struct Style` (vedi sotto), e le sue funzioni in un namespace
   anonimo dello stesso file.

Nient'altro: in `level_mesh.cpp` non c'è nessun test `STYLE_*`, e non si tocca.

## Com'è fatto uno stile (`struct Style`, `level_look.h`)

**`info`**: musica (`MUS_*`), altezza del segno sopra i bersagli (2,5 m per un bersaglio alto come
il totem), testo dell'HUD dei bersagli scritto con `N_("... %d/%d")` (il testo va anche in
`lang/testi.txt`, vedi `docs/LAVORARE.md`).

**Tavolozza** (come nella 0.6): colori del terreno (pavimento, sentiero, aiuole, terra, acqua,
esterno, lastricato, schiuma, riva), dei muri (corpo, cima, scuro, due fasce, cornice, linee),
delle piattaforme, degli oggetti (tronchi, foglie, rocce, muretti, blocchi, tre colori di
decorazione, cancelli) e dei contorni.

**Parametri**:

| campo | cosa fa | Terra |
|---|---|---|
| `floor_patch` | grandezza in metri delle macchie di tono del pavimento | 7 (Colosseo 10) |
| `out_plain` | fuori dalla mappa, da questa distanza in caselle il terreno ha un tono solo | 5 (Chichen Itza 2) |
| `out_paved` | fuori dalla mappa lastricato invece di paesaggio | solo Colosseo |
| `path_band` | banda scura lungo i bordi dei sentieri | tutti tranne Colosseo |
| `plat_patches` | piattaforme a chiazze di due toni | Muraglia |
| `block_y`, `block_base` | i blocchi di muro da 2x2 in su hanno una base bassa (altezza e colore) su cui sta il pezzo grande; 0 = restano muri | Muraglia 0 |
| `track_sleeper` | colore delle traversine del binario del carrello | |
| `reeds` | canne lungo le rive | Piramidi, Chichen Itza |
| `margin_trees`, `margin_tuft` | alberi (probabilità) e ciuffi sulla striscia attorno alla mappa; 0 = niente | Piramidi, Muraglia |
| `bush0`, `bush1`, `bush_line`, `bush_flower` | cespuglio predefinito (fiori: 0 = senza) | |
| `tramp_body`, `tramp_skin` | tamburo-trampolino predefinito | |
| `target_stone`, `target_band`, `target_band2` | totem predefinito e macerie del bersaglio | |

**Hook**: puntatori a funzione (niente funzioni virtuali, niente allocazioni). `NULL` vuol dire il
comportamento comune di `level_mesh.cpp`:

| hook | cosa disegna | se è `NULL` |
|---|---|---|
| `tree` | albero `T` e alberi della striscia (`detailed` falso: lontano, più povero) | albero a chioma tonda (`round_tree`) |
| `rock_cell` | casella `o` (rocce, rovine, statue) | masso (`boulder`) |
| `low_wall` | muretto `=` | `low_wall_shape` (spessore 0,17) + `low_wall_draw` |
| `block_cell` | blocco da 1 m `c` | blocco di pietra con il coperchio |
| `block_face` | intaglio sul blocco predefinito (faccia +Z verso la telecamera) | niente |
| `ground_deco` | piccole decorazioni sparse su pavimento e sentieri | un sasso ogni tanto |
| `spawn_mark` | segno a terra dove escono i mostri | niente |
| `block_piece` | pezzo grande sui blocchi di muro (`BlockRect`) | niente |
| `wall_profile`, `plat_profile`, `pit_profile` | sezione dei bordi di muri, piattaforme, crepacci (`Profile`, `pf_pt`/`pf_seg`/`pf_hull`) | muro liscio con fascia e cornice; podio di pietra; parete del cenote |
| `wall_dressing` | dettagli lungo i tratti dritti dei muri (`inner`: lato di un muro di confine verso la mappa) | niente |
| `pit_dressing` | dettagli lungo i bordi dritti dei crepacci | niente (la Terra mette le liane) |
| `landscape` | paesaggio lontano: forme messe con `scene_mb(x, z)` solo dove `shown()` o `far_seen()` | niente |
| `gate_leaf` | anta di un cancello (`GateLeaf`: `P`, `box`, `tip`, cerniera all'origine) | cancellata di ferro |
| `gate_post` | pilastro ai due lati del passaggio | stipite di pietra |
| `gate_top` | quello che sta sopra il passaggio (alto: non deve coprire il cancello) | niente |
| `bush`, `grass`, `crate`, `tramp` | oggetti che si muovono: cespuglio, erba alta, cassa (`talisman`: col talismano, `CRATE_MARK`), trampolino | dai parametri; erba alta; anfora; tamburo |
| `target` | bersaglio di "abbatti" (`DM_TARGET`) e i suoi segni luminosi (`DM_TARGET_GLOW0..2`, colori `TARGET_GLOW`) | totem; le macerie (`DM_RUBBLE`) sono sempre comuni |

Per riusare un predefinito e aggiungere qualcosa, l'hook chiama la funzione comune e poi disegna il
resto (come `muraglia_low_wall` e `chichen_low_wall` con `low_wall_shape`/`low_wall_draw`).

## Aiuti disponibili (`level_look.h`)

- **casualità senza generatore**: `hash2`, `hf` (0..1), `hs` (-1..1), `vnoise`, `fbm` (macchie di
  `scale` metri). Mai il generatore della partita né `rand`;
- **colori**: `mix`, `lighten`;
- **triangoli e pezzi**: `tri_f`, `quad_f`, `fan_f`, `quad_up`, `unlit`; `part` + `place`/`place_xf`
  per costruire attorno all'origine e poi mettere a posto, `outline` per il contorno scuro;
- **forme**: `obox`, `box5`, `pipe`, `frond`, `dome`/`dome_h`, `pyramid`, `taper_box`, `tier`,
  `tuft`, `flower`, `pebble`, `blades`, `glow_quad`, e quelle di `engine/mesh.h` (`mb_box`,
  `mb_bevel_box`, `mb_ellipsoid`, `mb_cylinder`, `mb_disc`, `mb_ring`);
- **contesto** (`B`, in sola lettura): la mappa `B.L`, i blocchi di muro (`B.blk`, `B.blk_at`),
  `cell_or_void`, `ccenter`, `dist_out`, `key_world`; per il paesaggio `map_box`, `scene_mb`,
  `in_ring`, `far_seen`, `shown`, `out_dist`.

L'ordine in cui un hook aggiunge vertici e triangoli fa parte del risultato: le immagini delle
prove si confrontano bit per bit. Spostare o riordinare codice di uno stile già fatto cambia le
foto; per uno stile nuovo non importa.

## Tempeste di sabbia (0.8)

Le mappe di uno stile con le tempeste (`MapStyleDef::storm_every`, `storm_len`; su Marte dune, canyon e
polo) le hanno anche senza la riga `tempesta:`; la riga le cambia (`tempesta: 40 8`) o le toglie
(`tempesta: no`). Il riparo dal vento è sottovento a quello che è alto almeno 1 m (muri, rocce, alberi,
blocchi `c`, casse intere, cancelli chiusi, bersagli in piedi), fino a 3 caselle: in ogni zona servono
ripari per ogni direzione del vento (`tests/test_maps.cpp`, caso 6, ne vuole almeno 15 caselle), e
attorno ai burroni il vento spinge dentro chi resta fermo sul bordo. Lo stile non disegna niente della
tempesta: foschia, sabbia che corre e frecce sono della vista comune (`game_draw.cpp`).

## Lava, acido e crosta; la lava che sale (0.9)

Le caselle `L` (lava), `A` (acido) e `l` (crosta) si disegnano dalla vista comune: il terreno ha le
chiavi `TK_HOT` (`level_mesh.cpp`: lava e acido un po' più bassi, `HOT_SURFACE_Y`, con le rive
arrotondate; la crosta con le crepe scure girate da `crust_turn`), e `push_hot` (`game_draw.cpp`) ci
mette sopra la lava che brilla e si muove, i fumi dell'acido e le crepe accese quando la lava sale. Uno
stile di Venere sceglie solo i colori e l'aria (`StyleAir` in `level_mesh.h`: cielo, velo caldo, lava,
bagliore, acido, crosta, crepe; 0 per quelli comuni). La lava sale sulle mappe di uno stile con la piena
(`MapStyleDef::flood_every`, `flood_len`: cupole 35 8, vallis 30 8, maxwell 50 8) o con la riga
`piena: OGNI DURATA`; `piena: no` la toglie. Ogni zona va lasciata con una strada a piedi che non passa
su lava, acido e crosta, fino a ogni casella di terreno, ai punti m, agli oggetti, ai bersagli, lungo il
tracciato e al cancello d'uscita (le isole nella lava a un salto dalla riva): `tests/test_maps.cpp`, caso
7. Una `B` con la lava sui quattro lati è lava anche lei: il drago parte da sotto.

Su Mercurio (0.10) uno stile sceglie anche i colori del sole nella sua aria (`StyleAir`: `shade` e
`shade_soft` le ombre a terra, `night` le caselle `n` di ombra perenne, `sun_sky` il cielo nella vampata;
il cielo nero è `sky_top`/`sky_bot` quasi nero, non 0) e il suo calendario (`MapStyleDef::sun_every`,
`sun_len`: rupi 40 8, terminatore 30 8, cavita 45 8) o la riga `sole: OGNI DURATA`; `sole: no` lo toglie.
In ogni zona un'ombra entro 7 m da ogni casella, per ognuna delle 8 direzioni del sole (`tests/test_maps.cpp`,
caso 6b, come il riparo dalle tempeste di Marte); nell'arena le guglie del messaggero (`BossDef::spires`:
gruppi di muro liberi tutto attorno, almeno 4, `level_parse` li conta). Sugli stili di Mercurio
(`push_falls`: dalla 1.0 su ogni pianeta) nessuna spinta butta un eroe in una crepa.

Su Giove (0.11) le mappe sono isole sopra il vuoto delle nubi (`O`, con `MapStyleDef::pit_clouds` e
`pit_guard`: il mare di nubi a strisce in fondo, `StyleAir::sea0`, `sea1`, `sea2`; sulle Aurore
`aurora`, le aurore nel cielo; `lee` il riparo a terra). Uno stile sceglie il calendario delle raffiche
(`MapStyleDef::gust_every`, `gust_len`: fasce 30 4, aurore 25 4, ovale 35 4, macchia niente) o la riga
`raffica: OGNI DURATA`; `raffica: no` le toglie. In ogni zona un riparo entro 7 m da ogni casella, per
ognuna delle 8 direzioni del vento (`tests/test_maps.cpp`, caso 6c); il vuoto, come ogni buca `O`, ad
almeno 3 caselle (diagonali comprese) da cancelli e partenze (`level_parse`). Le zone di serie sono di
31×21 caselle (caso 1). Le correnti ascensionali `^` vogliono ognuna la sua riga
`corrente: X Z` (nell'ordine della loro prima casella, riga per riga da nord-ovest): l'arrivo nella zona
della corrente, su terreno senza buchi attorno, da 3 a 12 m, oltre il vuoto, con la strada del volo
libera; sono scorciatoie, a ogni casella si arriva anche a piedi (`level_parse` le controlla, il caso 6c
che accorcino la strada). L'arena della macchia è un anello di isole attorno al vuoto in mezzo
(`BossDef::ring`: la `B` nel vuoto, il vuoto attorno fino a 3,5 m, terreno entro 6 m in tutte le 8
direzioni; `level_parse` lo controlla) senza vicoli ciechi.

## Limiti (da `docs/LAVORARE.md`)

- geometria fissa di una mappa (`LevelMeshes::chunk`) attorno a **20–27 mila triangoli**: oggi la
  Terra sta fra 19.500 (arena del Colosseo) e 27.700 (la Muraglia); contorni (`outline`) e
  `detailed` raddoppiano in fretta;
- un oggetto che si muove (cespuglio, cassa...) è disegnato molte volte: poche centinaia di
  triangoli;
- il paesaggio lontano solo dove lo vede una telecamera (`shown`, `far_seen`): quello che non si
  vede non si costruisce;
- niente `new`/`delete`, niente `std::` che alloca, niente funzioni virtuali, niente stato statico
  che cambi tra una mappa e l'altra se non azzerato all'inizio dell'hook.

## Guardare il risultato

Una mappa di prova con il nuovo stile: copiare una mappa (per esempio `maps/terra1.txt`) in una
cartella, cambiare la riga `stile:` e indicare la cartella con `PUPAZZI_MAPS`. Poi, dopo `make`:

    mkdir -p /tmp/prova && sed 's/^stile: .*/stile: luna/' maps/terra1.txt > /tmp/prova/terra1.txt
    tools/verifica/foto.sh /tmp/foto "60,400,900" "" PUPAZZI_MAPS=/tmp/prova PUPAZZI_MAPPA=1 PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2

scrive `/tmp/foto/f00060.png` ecc. (partita subito sulla mappa 1 con due giocatori automatici). Il
paesaggio dei menu si guarda senza `PUPAZZI_MAPPA` e `PUPAZZI_BOT`, con i tasti dei menu (vedi
`MENU` in `tools/verifica/comune.sh`). Prima di consegnare: le verifiche di `docs/LAVORARE.md`, e
per uno stile della Terra toccato anche `tools/verifica/riferimento.sh` (le foto devono restare
identiche, se non si voleva cambiarle).

# La Luna (0.7): il contratto

Questo commit mette la Luna nel gioco **con dei segnaposto**: identificativi, righe delle tabelle,
file vuoti da riempire, le meccaniche comuni già finite, quattro mappe giocabili. Da qui quattro
lavori in parallelo (le "fette" L1–L4) che **non toccano file comuni**: ognuna scrive solo nei suoi
file (elenco in fondo). Le regole di lavoro restano quelle di `docs/LAVORARE.md`; il progetto della
Luna è in `docs/PIANO.md`.

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_LUNA` | `luna`, gravità **8,8** (`WORLDS`) |
| mostri | `MO_PULCE`, `MO_TALPA`, `MO_SPUTASASSI`, `MO_GOLEM` | `pulce/pulci`, `talpa/talpe`, `sputasassi`, `golem` |
| mini-boss | delle righe di pulce, talpa, golem | pulce regina, talpa gigante, golem antico |
| boss | `BOSS_VERME` | `verme` |
| stili | `STYLE_TRANQUILLITA`, `STYLE_CRATERI`, `STYLE_LATO_NASCOSTO`, `STYLE_TANA` | `tranquillita`, `crateri`, `lato_nascosto`, `tana` (di serie: tranquillita per le mappe, tana per l'arena) |
| casella | `C_DEN` | `V`: tana del verme |
| colpo | `SK_STONE` | sasso a parabola (sputasassi, macigno del golem antico, verme) |
| segno a terra | `MK_WAVE` | onda d'urto ad anello |
| suoni | `SND_FLEA_HOP`, `SND_FLEA_POUNCE`, `SND_MOLE_DIG`, `SND_MOLE_OUT`, `SND_SPIT`, `SND_STONE_LAND`, `SND_GOLEM_STOMP`, `SND_SHOCKWAVE`, `SND_BOULDER`, `SND_WORM_RUMBLE`, `SND_WORM_OUT`, `SND_WORM_DIVE`, `SND_WORM_ROAR`, `SND_WORM_SLAM`, `SND_CREVASSE` | `audio.h`, blocco della Luna |
| musiche | `MUS_TRANQUILLITA`, `MUS_CRATERI`, `MUS_LATO_NASCOSTO`, `MUS_TANA` | |
| stati e mosse | `luna::FLEA_*`, `MOLE_*`, `SPIT_*`, `GOLEM_*`, `EM_LEAP..EM_BOULDER`, `WA_*` | `game/sim/worlds/luna.h` |

Le funzioni dei mostri, dei mini-boss e del verme sono dichiarate in `game/sim/worlds/luna.h` (regole)
e in `game/view/draw_int.h` (aspetto): le fette ne cambiano il corpo, non il nome né gli argomenti.

## Meccaniche comuni (finite, nei file comuni)

- **Gravità**: tutto usa `grav(g)`; i tiri a parabola volano `lob_time(g, T)` = T·√(22/g) (sulla Terra
  ×1 esatto: la partita della Terra è identica bit per bit). Salto: 2,86 m, 1,6 s. Il balzo di Mochi
  non dipende dalla gravità (resta com'è).
- **Sotto terra** (`Monster::under`, `Boss::under`): niente colpi, razzi, esplosioni, bombe, speciali,
  fuoco o carte; né razzi né automatici lo prendono di mira; non urta e non fa male toccando; si muove
  sulla griglia di chi cammina (non passa sotto i crepacci). Le sue mosse (`lane_run`) colpiscono.
- **Onda d'urto** (`wave_new`, `MK_WAVE`): anello che si allarga fino a r; chi è a terra quando passa
  il fronte prende il danno una volta e viene spinto; saltando passa sotto. Disegnata in arancio e
  giallo (chiara sul grigio); gli automatici la saltano.
- **Lancio in aria** (`player_launch`): l'eroe colpito viene lanciato all'altezza data, su ogni pianeta.
  Finché è in aria e per 20 fotogrammi dopo che è tornato a terra (`Player::tramp_t` diverso da zero) i
  colpi a terra dei mostri della Luna non lo prendono e le talpe non mirano a lui il graffio: il colpo
  dopo un lancio è sempre uno che si vede arrivare (revisione della 0.7).
- **Tane `V`** (`Level::dens`, al massimo 8, da 1 a 12 caselle ciascuna, centro e raggio): per le
  collisioni come l'acqua; il caricatore controlla distanza da cancelli, partenze e capsula. Disegno
  di serie: buco scuro con l'orlo (`Style::den` per farne un altro).
- **Crepacci** (`O` sulla Luna): asciutti (`MapStyleDef::pit_water` falso): polvere, `SND_CREVASSE`,
  "GIÙ!", "G%d È CADUTO NEL CREPACCIO!". La Terra resta con i cenote.
- **Riga d'inizio** (`WorldDef::hint`): sulle mappe della Luna "gravità bassa: i salti vanno più in
  alto" al posto di "pronti... via!" (non nell'arena).
- **Scorta e bersagli per stile**: annuncio e arrivo in `MapStyleDef::escort_*` ("SCORTATE IL
  ROVER!"), etichetta in `StyleInfo::escort_text` ("ROVER"), aspetto con `Style::escort` (di serie il
  carro della Terra); i bersagli di "abbatti" sono le antenne aliene ("ANTENNE %d/%d").
- **Sasso** (`SK_STONE`): `Shot::r` è il raggio del suo cerchio rosso; disegnato grande 0,3·r con
  l'ombra (`view/worlds/luna_sasso.cpp`, finito).

## Segnaposto e chi li sostituisce

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **L1** mostri e mini-boss | pulce, talpa, sputasassi, golem; pulce regina, talpa gigante, golem antico | comportamenti semplici vicini a quelli della Terra (la talpa usa lo scorpione, il golem il guerriero) ma con `under`, onde e sassi; forme semplici |
| **L2** il verme | `luna::worm_*`, righe del verme | ciclo semplice: esce da una tana, raffica di sassi (3/5/7), si tuffa, insegue sotto terra, erutta (2 m), torna; ruggito con le pulci a 2/3 e 1/3. Niente `WA_SLAM` |
| **L3** mappe e stili | `maps/luna*.txt`, stili | mappe copiate da quelle della Terra (`t`→`o`, `"`→`.`, acqua→crepacci), arena del Colosseo con sei tane 2×2; quattro tavolozze grigie, antenna e rover semplici |
| **L4** suoni e testi | `engine/sounds/luna.cpp`, `lang/luna.txt` | un suono semplice per id, quattro brani uguali (8 battute); i testi ci sono già tutti, nelle 7 lingue |

Numeri di adesso (righe di `MONS`/`BOSSES`, da `docs/PIANO.md`): pulce vita 16, danno 6 (vola: passa
crepacci, tane e muretti); talpa 75/18; sputasassi 60, 14 a sasso; golem 300, 28 al contatto, onda 22
(`GOLEM_WAVE_DMG` in `worlds/luna.cpp`). Mini-boss con la vita di quelli della Terra: pulce regina ×45
(720), talpa gigante ×13 (975), golem antico ×5,6 (1680). Verme: raggio 1,3, vita 3800. **Il golem ha
il raggio del guerriero (0,48)**: con 0,55 il golem antico (×1,9) non entra nei passaggi larghi 2
caselle e la mappa 3 viene rifiutata: L1 e L3 decidono insieme misura e mappe.

## File di ogni fetta (gli unici che tocca)

- **L1**: `src/game/sim/worlds/luna.cpp`, `src/game/view/worlds/luna.cpp`, `tests/test_luna_mostri.cpp`,
  le righe della Luna di `MONS` (`worlds/registry.cpp`) e di `MONSTER_LOOKS` (`view/worlds/looks.cpp`).
- **L2**: `src/game/sim/worlds/luna_verme.cpp`, `src/game/view/worlds/luna_verme.cpp`,
  `tests/test_luna_boss.cpp`, le righe del verme di `BOSSES` e di `BOSS_LOOKS`.
- **L3**: `maps/luna1.txt`, `luna2.txt`, `luna3.txt`, `luna_boss.txt`, `maps/LEGGIMI.txt`,
  `src/game/view/worlds/luna_styles.cpp`, le righe della Luna di `MAP_STYLES`, `tests/test_maps.cpp`.
- **L4**: `src/engine/sounds/luna.cpp` (con la sua tabella `CAL`: `make test-audio`), `lang/luna.txt`
  (poi `tools/make_lang.py` e `tools/make_font.py`).

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte.

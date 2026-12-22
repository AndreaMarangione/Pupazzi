# Saturno (0.12)

Il settimo pianeta: i pezzi degli anelli sospesi nello spazio, con i **blocchi di ghiaccio che scivolano**.
Fatto in un lavoro solo, senza fette e senza segnaposto. Le regole di lavoro sono quelle di
`docs/LAVORARE.md`; il progetto è in `docs/PIANO.md`; il modello è Giove (`docs/pianeti/giove.md`).

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_SATURNO` | `saturno`, gravità **22** come la Terra; riga d'inizio "i blocchi di ghiaccio scivolano: attenti al solco!" |
| mostri | `MO_PATTINATORE`, `MO_FROMBOLIERE`, `MO_SCHEGGIA`, `MO_COLOSSO` | `pattinatore/pattinatori`, `fromboliere/frombolieri`, `scheggia/schegge`, `colosso/colossi` |
| mini-boss | delle righe di pattinatore, fromboliere, colosso | RE DEI PATTINATORI (mappa 1), GRAN FROMBOLIERE (mappa 2), COLOSSO DI CASSINI (mappa 3) |
| boss | `BOSS_GUARDIANO` | `guardiano`: GUARDIANO DEGLI ANELLI, vita 6600; `BossDef::ring` 3,5 e `done_wait` 150 come la macchia |
| stili | `STYLE_ANELLI`, `STYLE_ENCELADO`, `STYLE_ESAGONO`, `STYLE_CASSINI` | `anelli`, `encelado`, `esagono`, `cassini` (di serie: anelli per le mappe, cassini per l'arena) |
| il vuoto | `O` con `MapStyleDef::pit_clouds` e `pit_guard` | lo spazio tra gli anelli: le regole del vuoto di Giove, senza raffiche |
| blocchi | `Level::slide[]`, `nslides`, `Slide`, `SLIDE_REST`, `SLIDE_WARN`, `SLIDE_GO`, `SLIDE_HELD`, `LV_MAX_SLIDES` 8 | riga `blocco: X1 Z1 X2 Z2` |
| colpi | `SK_RING`, `SK_SLING`, `SK_BLOCK` | l'anello di Anello; il sasso dei frombolieri (si rompe in tre `SK_ICE`); un blocco dell'anello del Guardiano |
| l'anello di un boss | `Boss::ring_n`, `ring_r`, `ring_half`, `ring_hp[]`, `exposed`; `boss_ring_at`, `boss_ring_pos`, `boss_ring_hit` | blocchi che girano attorno a un boss (`Boss::phase`) e fermano i colpi dritti |
| carte | `CA_ANELLO_GRANDE`, `CA_DUE_ANELLI`, `CA_ANELLI_GELATI` | le tre carte di livello di Anello (3, 6, 9) |
| eroe | `CH_ANELLO` (`NCHARS` 7) | ANELLO, "folletto degli anelli", "lanciatore"; `anello` nel salvataggio; la cifra 6 in `PUPAZZI_PERSONAGGI` |
| suoni | `SND_SLIDE_WARN` … `SND_ANELLO_ORBIT` (17) | `audio.h`, blocco di Saturno |
| musiche | `MUS_ANELLI`, `MUS_ENCELADO`, `MUS_ESAGONO`, `MUS_CASSINI` | |
| mappe | 25–28 della campagna | `saturno1.txt` Gli Anelli (abbatti: i magneti), `saturno2.txt` Encelado (resisti 60), `saturno3.txt` L'Esagono (scorta: la slitta), `saturno_boss.txt` La Divisione di Cassini |
| stati e mosse | `saturno::SKATE_*`, `SLING_*`, `SHARD_*`, `COL_*`, `EM_THREE_PASSES`…`EM_SHED`, `GA_*` | `game/sim/worlds/saturno.h` |

Saturno si apre battendo la Grande Macchia Rossa; il Guardiano battuto apre Urano e sblocca Anello. Nelle
prove dei menu il pianeta finto è Urano. La partita in rete resta al protocollo 1 (START porta 7 eroi).

## Meccaniche comuni

- **I blocchi** (`game/sim/slide.cpp`; collisioni in `level.cpp`): 2 × 2 m, alti come una cassa. Fermi 3 s a
  ogni capo, l'ultimo secondo tremano (`SLIDE_WARN`), poi a 3 m/s fino all'altro capo; all'inizio di una zona
  partono sfalsati di un secondo (`SLIDE_APART`).
  - Chi cammina davanti è spinto via verso il lato con più posto, senza danno; se non c'è posto (un muro,
    un buco, un altro blocco) il blocco si ferma, chi ci sta contro scivola di lato, e dopo un secondo e
    mezzo torna indietro. Ai mostri in corsa fa `SLIDE_DMG` 20, una volta per corsa. Non porta via chi sta
    preparando un colpo (`mon::brace`, `Monster::braced`): si ferma.
  - Ci si sale saltando; chi è sopra viaggia con lui. Fermano i colpi dritti e i raggi, chi vola ci passa
    sopra, i colpi ad arco ci cadono sopra.
  - `level_parse` controlla ogni riga `blocco:` (`check_slides`): capi sulla stessa riga o colonna, da 4 a 12
    caselle; terreno libero senza oggetti, ad almeno 3 caselle dal vuoto, 4 dai cancelli, non accanto a
    partenze, uscite, binari e ad altri blocchi; e ogni zona resta tutta collegata senza la loro strada.
  - Percorsi: i mostri e i giocatori automatici pagano la strada di un blocco `SLIDE_COST` in più per passo;
    i mini-boss (`field_build`, `line_ok`) la evitano se possono, e `lane_free` vede i blocchi dove sono ora.
  - Nell'arena di un boss partono fermi (`SLIDE_HELD`) finché non li chiama (`slides_call`).
  - Senza righe `blocco:` niente cambia: nessuno stato, niente nell'impronta. Vista: il solco con i due
    binari, i fermi e le frecce che si accendono nel verso della corsa (`push_slides`).
- **Il boomerang** (`update_ring`): va fino alla sua gittata o al primo muro, poi torna in mano seguendo chi
  l'ha lanciato; ogni mostro è colpito una volta all'andata e una al ritorno, il boss anche. I blocchi
  dell'anello del Guardiano li taglia e va avanti.
- **I colpi segnati prima** (`game/sim/worlds/blows.h`, usato da Giove e da Saturno): corsie, cerchi, mai due
  colpi segnati sullo stesso eroe, mai uno da cui non si esce a piedi, mai su chi è in aria senza comandi.
- **L'anello attorno a un boss**: finché ha blocchi, metà di ogni colpo che raggiunge il boss passa al blocco
  più vicino a chi ha colpito (`damage_boss`): la bomba, il fulmine e il balzo, che lo scavalcano, lo
  consumano come i colpi dritti.
- **Anello** (finito): vita 95, 5 m/s; `BOOM_*` e `ORBIT_*` in `game_int.h`. Lo speciale (`Player::orbit_t`)
  ferma i colpi dei mostri e dei boss entro 1,8 m. Un blocco in corsa non lo spinge: ci sale (`hops_on`).

## Mostri, mini-boss e Guardiano

Il funzionamento è in testa a `saturno.cpp` e a `saturno_guardiano.cpp`. Numeri (righe di `MONS` e `BOSSES`):
pattinatore vita 60, danno 15 (4 m/s); fromboliere 42/14 (2,8); scheggia 11/5 (3,4, vola); colosso 340/22
(1,2). Mini-boss: re dei pattinatori ×15 (900), gran fromboliere ×22 (924), colosso di Cassini ×3,6 (1224).
Guardiano 6600, otto blocchi da 90 (di più con più eroi).

- La scheggia e il colosso tengono dove hanno segnato il colpo (`Monster::chain[0]`): spintonati dagli altri
  mostri, il colpo resta sul suo segno.
- Il re dei pattinatori, se per due secondi nessuna passata può raggiungere il suo eroe, va da lui e gira su
  se stesso (`begin_spin`, cerchio di 2,4 m segnato 0,8 s): nell'ultima zona arriva dovunque.
- Il sasso parte solo se passa sopra a tutto quello che c'è in mezzo (`arc_free`): dietro un muro alto si è al
  riparo, e il fromboliere si sposta finché trova una linea libera.
- Scoperto il Guardiano, i giocatori automatici gli vanno sotto (`boss_orbit`): ogni colpo vale di più.

Triangoli: geometria fissa tra 20.300 e 21.600 le tre mappe, 13.900 l'arena; paesaggio lontano al più
3.400; pattinatore 926, fromboliere 788–852, scheggia 138–154, colosso 708–908 (con gli spuntoni); mini-boss
fino a 1.318, 1.156 e 1.628; il Guardiano con il suo anello 1.390–2.120. Con quattro giocatori automatici fino
a 14 mila triangoli disegnati e 33 mila inviati.

Durate con i giocatori automatici (sette squadre diverse): le mappe 2,1–4,3 minuti da soli, 1,9–3 in due e in
quattro; i mini-boss 12–72 secondi; il Guardiano da soli 2–7 minuti (gli eroi a corto raggio sono i più lenti,
come con la macchia), 1,8–4,1 in due, 1,5–2,6 in quattro.

## File

`src/game/sim/worlds/saturno.h`, `saturno.cpp`, `saturno_guardiano.cpp`, `blows.h`; `src/game/sim/slide.cpp`;
`src/game/view/worlds/saturno.cpp`, `saturno_guardiano.cpp`, `saturno_styles.cpp`;
`src/engine/sounds/saturno.cpp` (con la sua tabella `CAL`: `make test-audio`); `lang/saturno.txt`;
`maps/saturno1.txt`, `saturno2.txt`, `saturno3.txt`, `saturno_boss.txt`; prove `tests/test_blocchi.cpp`,
`test_saturno_mostri.cpp` (anche Anello), `test_saturno_boss.cpp`, con le parti comuni in `tests/boss_test.h`
(per i pianeti dopo), e il caso 6d di `test_maps.cpp`.

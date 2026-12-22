# Nettuno (0.14)

Il nono e ultimo pianeta: le **correnti marine** che trascinano e ogni tanto girano, il Kraken e **Marea**, la
curatrice. Fatto in un lavoro solo, come Urano (`docs/pianeti/urano.md`), senza segnaposto. Le regole di lavoro
sono quelle di `docs/LAVORARE.md`; il progetto è in `docs/PIANO.md`.

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_NETTUNO` | `nettuno`, gravità **22** come la Terra; riga d'inizio "le correnti trascinano: seguite le frecce!" |
| mostri | `MO_SQUALO`, `MO_LANTERNA`, `MO_PIRANHA`, `MO_GRANCHIO`, `MO_TENTACOLO` | `squalo/squali`, `lanterna/lanterne`, `piranha`, `granchio/granchi`, `tentacolo/tentacoli` |
| mini-boss | delle righe di squalo, lanterna, granchio | SQUALO MARTELLO (mappa 1), GRAN LANTERNA (mappa 2), GRANCHIO REALE (mappa 3) |
| boss | `BOSS_KRAKEN` | `kraken`: KRAKEN, vita 8200; `BossDef::ring` 3,5 (sta sul vuoto, come la macchia e il Guardiano), `calls_tide`, `done_wait` 150 |
| stili | `STYLE_DIAMANTI`, `STYLE_TRITONE`, `STYLE_MACCHIA_SCURA`, `STYLE_ABISSO` | `diamanti`, `tritone`, `macchia_scura`, `abisso` (di serie: diamanti per le mappe, abisso per l'arena) |
| le fosse | `O` con `MapStyleDef::pit_clouds` e `pit_guard` | le regole del vuoto di Saturno; "nell'abisso" |
| correnti | `Level::flow`, `flow_cells`, `level_flow`, `FLOW_*`, `FLOW_OFF` 2 | caselle `>` `<` `u` `d` |
| marea | `Level::tide_every`, `tide_held`, `Game::tide*`, `MapStyleDef::tide_every` | riga `marea: OGNI` o `marea: no` |
| pozze | `POOL_INK`, `POOL_CLEAR` | l'inchiostro del Kraken; l'acqua chiara di Marea |
| colpi | `SK_BUBBLE`, `SK_LUME`, `SK_INK` | le bolle di Marea; i lumi; l'inchiostro |
| presa | `Player::held`, `held_by`, `grab_player`, `HELD_*` | sollevato da un tentacolo |
| mostri nel mare | `MonDef::guard`, `undrifted`, `planted` | il granchio para da davanti; chi non è trascinato; chi non si muove da dove spunta |
| carte | `CA_BOLLE_GRANDI`, `CA_ONDA_ALTA`, `CA_ACQUA_CHIARA` | le tre carte di livello di Marea (3, 6, 9) |
| eroe | `CH_MAREA` (`NCHARS` 9) | MAREA, "creatura marina col tridente", "curatrice"; `marea` nel salvataggio; la cifra 8 in `PUPAZZI_PERSONAGGI` |
| suoni | `SND_TIDE` … `SND_SURGE` (22) | `audio.h`, blocco di Nettuno |
| musiche | `MUS_DIAMANTI`, `MUS_TRITONE`, `MUS_MACCHIA_SCURA`, `MUS_ABISSO` | |
| mappe | 33–36 della campagna | `nettuno1.txt` Il Mare di Diamanti (abbatti: i coralli), `nettuno2.txt` Tritone (resisti 60), `nettuno3.txt` La Macchia Scura (scorta: il batiscafo), `nettuno_boss.txt` L'Abisso |
| stati e mosse | `nettuno::SH_*`, `LA_*`, `PI_*`, `CR_*`, `TE_*`, `EM_*`, `KA_*` | `game/sim/worlds/nettuno.h` |

Nettuno si apre battendo lo yeti; il Kraken battuto sblocca Marea. Dopo di lui non c'è un altro pianeta: Marea
si gioca con la stella della sua arena o con un giro dopo. Con lei gli eroi sono tutti in `CHARS` (la tabella di
quelli in arrivo non c'è più) e nei menu non c'è più un pianeta "IN ARRIVO". La partita in rete resta al
protocollo 1 (START porta 9 eroi).

## Meccaniche comuni (`game/sim/worlds/nettuno_mare.cpp`)

- **Le correnti** (`flow_at`, `flow_push`): `FLOW_V` 2,4 m/s sommati al passo di chi ha i piedi a terra; in salto
  no, sopra un blocco nemmeno. I mostri che camminano sono trascinati (`undrifted` no: squali, granchi,
  tentacoli); lo squalo che ci nuota a favore va a `RIDE_K` 1,9. Marea è trascinata solo dove sta andando.
- **La marea** (`tide_update`): ogni `tide_every` secondi (±5) l'annuncio: per `TIDE_WARN_FRAMES` 120 le correnti
  rallentano e si fermano (`TIDE_RAMP` 30), poi corrono al contrario. Un altro messaggio grande sullo schermo la
  fa aspettare. `TIDE_HELD`: ferme finché qualcuno non le chiama (`tide_call`, il Kraken).
- **Chi può uscire da un colpo** (`walks_out` in `blows.h`): dove ci sono correnti conta quella in cui sta l'eroe,
  anche se intanto si ferma, i corpi dei tentacoli e gli altri colpi già segnati. Un colpo che non lascia una via
  d'uscita non parte.
- **La presa** (`grab_player`, `held_step`): 4 secondi sollevato, niente altro lo ferisce, perde 3 di vita ogni
  mezzo secondo ma mai l'ultima. Ogni pressione del salto toglie 12 fotogrammi; 40 danni al tentacolo, o la sua
  fine, lo liberano subito. Poi per due secondi non può essere ripreso. Mai chi è solo, mai due eroi insieme.
- **Marea**: le bolle (`update_bubble`) si fermano sul primo mostro o sul primo compagno; l'onda (`surge_step`)
  tocca ognuno una volta sola mentre si allarga; l'acqua chiara guarisce 8 al secondo per 5 secondi.
- I **giocatori automatici** premono il salto quando sono presi, vanno a liberare i compagni, mirano ai tentacoli
  come agli altri mostri. Fuori da Nettuno niente cambia: nessuno stato, niente nell'impronta.

## Mostri, mini-boss e Kraken

Il funzionamento è in testa a `nettuno.cpp` e a `nettuno_kraken.cpp`. Numeri (righe di `MONS` e `BOSSES`): squalo
vita 64, danno 16 (4,4 m/s); lanterna 46/14 (2,8, nuota); piranha 11/5 (3,8, nuota); granchio 340/22 (1,4);
tentacolo 240/18 (fermo). Mini-boss: Squalo Martello ×14,5 (928), Gran Lanterna ×21 (966), Granchio Reale ×3,8
(1292). Kraken 8200.

- Il primo piranha pronto fa da capo: segna la corsia e chiama quelli entro `SCHOOL_NEAR` 4 m con lo stesso
  bersaglio, che lo seguono uno ogni quattro fotogrammi; mordono solo i primi tre.
- Il granchio para (`crab_guard`, ×0,35) tutto quello che gli fa un eroe che sta entro 60° dalla sua chela, anche
  bombe e speciali: bisogna girargli attorno. Con la chela piantata, o rotta la corazza del Granchio Reale, niente.
- I tentacoli sono mostri: mira, colpi, speciali, carte e giocatori automatici li vedono come gli altri. Uno alla
  volta (due nell'ultima fase), a turno frustata, spazzata e presa. La loro vita dipende da quanti giocano:
  ×0,5 da soli, ×0,7 in due, ×1,05 in tre, ×1,3 in quattro. Ognuno abbattuto toglie al Kraken il 3% della vita.
- Il Kraken sott'acqua (`Boss::under`) non si colpisce; a galla resta 7 secondi (`KRAKEN_UP_T`), meno se intanto
  perde un terzo della vita: allora va giù subito, ci sono le carte e il ruggito.

Triangoli: geometria fissa tra 21.300 e 25.600 le tre mappe, 17.000 l'arena; paesaggio lontano al più 5.000;
squalo 582, lanterna 790, piranha 280, granchio 908–940, tentacolo 918; mini-boss fino a 1.042, 1.110 e 1.428; il
Kraken fino a 1.630 (i tentacoli a parte). Con quattro giocatori automatici fino a 18 mila triangoli disegnati e
42 mila inviati.

Durate con i giocatori automatici: le mappe 2,2–3,5 minuti da soli, 1,8–3,2 in due e in quattro; i mini-boss 9–48
secondi; il Kraken da soli 2–3,3 minuti, 2–2,6 in due, 1,6–2 in quattro.

## File

`src/game/sim/worlds/nettuno.h`, `nettuno.cpp`, `nettuno_kraken.cpp`, `nettuno_mare.cpp`;
`src/game/view/worlds/nettuno.cpp`, `nettuno_kraken.cpp`, `nettuno_styles.cpp`; `src/engine/sounds/nettuno.cpp` (con la
sua tabella `CAL`: `make test-audio`); `lang/nettuno.txt`; `maps/nettuno1.txt`, `nettuno2.txt`, `nettuno3.txt`,
`nettuno_boss.txt`; prove `tests/test_nettuno_mostri.cpp` (anche le correnti, la presa e Marea),
`test_nettuno_boss.cpp` e il caso 6f di `test_maps.cpp`.

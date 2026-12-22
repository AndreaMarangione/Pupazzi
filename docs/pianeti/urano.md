# Urano (0.13)

L'ottavo pianeta: il **ghiaccio liscio** su cui si scivola e il **gelo che blocca**. Fatto in un lavoro solo, come
Saturno (`docs/pianeti/saturno.md`), senza segnaposto. Le regole di lavoro sono quelle di `docs/LAVORARE.md`; il
progetto è in `docs/PIANO.md`.

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_URANO` | `urano`, gravità **22** come la Terra; riga d'inizio "il ghiaccio liscio fa scivolare: piano!" |
| mostri | `MO_LUPO`, `MO_PINGUINO`, `MO_PIPISTRELLO`, `MO_TRICHECO` | `lupo/lupi`, `pinguino/pinguini`, `pipistrello/pipistrelli`, `tricheco/trichechi` |
| mini-boss | delle righe di lupo, pinguino, tricheco | CAPOBRANCO (mappa 1), RE PINGUINO (mappa 2), GRAN TRICHECO (mappa 3) |
| boss | `BOSS_YETI` | `yeti`: YETI DI METANO, vita 7600; `BossDef::spires` 4 (i pilastri, controllati come le guglie di Mercurio) e `done_wait` 150 |
| stili | `STYLE_ARIEL`, `STYLE_TITANIA`, `STYLE_MIRANDA`, `STYLE_VERONA` | `ariel`, `titania`, `miranda`, `verona` (di serie: ariel per le mappe, verona per l'arena) |
| le gole | `O` con `MapStyleDef::pit_clouds` e `pit_guard` | le regole del vuoto di Saturno |
| ghiaccio liscio | `Level::ice`, `ice_cells`, `level_ice`, `ICE_OFF` 2 | casella `i` |
| pozze | `POOL_ICE` | ghiaccio liscio per qualche secondo |
| colpi | `SK_LUMP`, `SK_CHIP`, `SK_SNOWBALL`, `SK_BIGBALL` | il pezzo di ghiaccio di Rotolo e le sue schegge; le palle di neve; quella gigante |
| gelo | `Player::iced`, `freeze_player`, `ICED_*` | chiuso nel ghiaccio; `Player::chill_t` chi rallenta per una palla di neve |
| carte | `CA_SCHEGGE_FITTE`, `CA_VALANGA_LUNGA`, `CA_VALANGA_GELATA` | le tre carte di livello di Rotolo (3, 6, 9) |
| eroe | `CH_ROTOLO` (`NCHARS` 8) | ROTOLO, "palla di ghiaccio che rotola", "picchiatore"; `rotolo` nel salvataggio; la cifra 7 in `PUPAZZI_PERSONAGGI` |
| suoni | `SND_ICED` … `SND_ROLL` (23) | `audio.h`, blocco di Urano |
| musiche | `MUS_ARIEL`, `MUS_TITANIA`, `MUS_MIRANDA`, `MUS_VERONA` | |
| mappe | 29–32 della campagna | `urano1.txt` Ariel (abbatti: le tane), `urano2.txt` Titania (resisti 60), `urano3.txt` Miranda (scorta: la sonda), `urano_boss.txt` La Rupe di Verona |
| stati e mosse | `urano::WOLF_*`, `PEN_*`, `BAT_*`, `WAL_*`, `EM_THREE_LEAPS` … `EM_TUSK_WAVE`, `YA_*` | `game/sim/worlds/urano.h` |

Urano si apre battendo il Guardiano degli Anelli; lo yeti battuto apre Nettuno e sblocca Rotolo. Nelle prove dei
menu il pianeta finto è Nettuno. La partita in rete resta al protocollo 1 (START porta 8 eroi).

## Meccaniche comuni (`game/sim/worlds/urano_gelo.cpp`)

- **Il ghiaccio liscio** (`on_ice`, `ice_steps`): caselle `i` e chiazze `POOL_ICE`. Un eroe con i piedi a terra
  prende la velocità che vuole di `ICE_ACCEL` 0,045 a passo invece di `PL_ACCEL`, e quello che lo spinge si
  consuma a `ICE_KICK` 0,93 invece di 0,82: circa due metri per fermarsi. In salto niente cambia. `level_parse`
  vuole le `i` ad almeno `ICE_OFF` 2 caselle da ogni buco: chi scivola si ferma prima.
  - Quello che è segnato a terra sotto chi scivola (`slips`) aspetta `ICE_MORE` 28 fotogrammi in più: partire
    sul ghiaccio è lento, e senza i colpi non si schiverebbero. `test_urano_boss` 9 lo prova.
  - I mostri ci camminano normalmente; spinti, la spinta si consuma a `ICE_WEAR` 0,955. Chi finisce contro un
    muro o una roccia a più di `SLAM_V` 1,6 m/s ci sbatte (`ice_slams`): 25 danni a nome di chi l'ha spinto e un
    secondo di stordimento, una volta sola per spinta (`Monster::slam`).
  - Rotolo non scivola (`pl_sure_footed`).
- **Il gelo** (`freeze_player`): 3 secondi fermo e intoccabile. Ogni pressione del salto toglie 14 fotogrammi; un
  colpo di un compagno che arriva sul ghiaccio, o un suo attacco entro 2,2 m, lo rompe subito; poi per un
  secondo e mezzo non lo si può chiudere di nuovo. Non prende chi è in aria, chi rotola e chi ha lo scudo.
- **Rotolo**: il pezzo di ghiaccio (`update_lump`) e la valanga (`roll_steer`, `roll_step`): 8 m/s, girata dalla
  leva, la metà dei danni; una gola lo ferma come un muro.
- **Le palle di neve**: `update_snowball` (ad arco) e `update_bigball` (rotola sulla corsia segnata e cresce).
- I **giocatori automatici** premono il salto quando sono chiusi, vanno a liberare i compagni, guidano la valanga
  verso i mostri. Fuori da Urano niente cambia: nessuno stato, niente nell'impronta.

## Mostri, mini-boss e yeti

Il funzionamento è in testa a `urano.cpp` e a `urano_yeti.cpp`. Numeri (righe di `MONS` e `BOSSES`): lupo vita 58,
danno 14 (4,2 m/s); pinguino 44/9 (2,6); pipistrello 10/5 (3,6, vola); tricheco 350/22 (1,3). Mini-boss:
Capobranco ×15,5 (899), Re Pinguino ×21 (924), Gran Tricheco ×3,6 (1260). Yeti 7600.

- Le corsie che rimbalzano (`bounce_path`) si segnano tutte insieme: la strada è decisa quando parte il segno e
  non cambia. Lo yeti sceglie, tra le strade verso il suo eroe, anche quelle che finiscono contro un pilastro.
- Il tricheco e lo yeti storditi prendono il 50% in più (`DAZED_K`, `YETI_DAZED_K`); i pilastri sono gruppi di
  muro 2 × 2 (`Level::spire`) e restano in piedi per tutta la lotta.
- Lo yeti non comincia una mossa con un eroe in aria senza comandi (al più 2 secondi) e non colpisce chi è
  chiuso nel ghiaccio. Battuto mentre è in aria cade e finisce lì.

Triangoli: geometria fissa tra 23.800 e 26.800 le tre mappe, 16.900 l'arena; paesaggio lontano al più 4.700;
lupo 918, pinguino 726–910, pipistrello 270, tricheco 968; mini-boss fino a 1.278, 1.678 e 1.488; lo yeti
552 (appallottolato) – 2.374. Con quattro giocatori automatici fino a 18 mila triangoli disegnati e 42 mila inviati.

Durate con i giocatori automatici: le mappe 2,2–3,6 minuti da soli, 1,8–3,2 in due e in quattro; i mini-boss
9–48 secondi; lo yeti da soli 1,7–3 minuti, 1,7–1,8 in due e in quattro.

## File

`src/game/sim/worlds/urano.h`, `urano.cpp`, `urano_yeti.cpp`, `urano_gelo.cpp`;
`src/game/view/worlds/urano.cpp`, `urano_yeti.cpp`, `urano_styles.cpp`; `src/engine/sounds/urano.cpp` (con la sua
tabella `CAL`: `make test-audio`); `lang/urano.txt`; `maps/urano1.txt`, `urano2.txt`, `urano3.txt`,
`urano_boss.txt`; prove `tests/test_urano_mostri.cpp` (anche il ghiaccio, il gelo e Rotolo),
`test_urano_boss.cpp` e il caso 6e di `test_maps.cpp`.

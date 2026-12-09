# Mercurio (0.10): il contratto

Il commit del contratto mette Mercurio nel gioco **con dei segnaposto**: identificativi, righe delle
tabelle, file da riempire, le meccaniche comuni già finite (il sole che brucia e la sua ombra prima di
tutto) e **Lesto finito**, quattro mappe giocabili da capo a fine. Da qui quattro lavori in parallelo (le
"fette" M1–M4) che **non toccano file comuni**: ognuna scrive solo nei suoi file (elenco in fondo). Le
regole di lavoro restano quelle di `docs/LAVORARE.md`; il progetto di Mercurio è in `docs/PIANO.md`
(Mercurio). Il modello è il contratto di Venere (`docs/pianeti/venere.md`), con le lezioni delle
revisioni di Marte e di Venere (prove delle meccaniche insieme, la vista che segue il tempo della partita,
i messaggi grandi che non si coprono, righe del registro al più 140 caratteri, mostri e boss mai bloccati,
i giocatori automatici che finiscono tutte le mappe, nessuna spinta su quello che fa male).

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_MERCURIO` | `mercurio`, gravità **22** come la Terra (`WORLDS`); riga d'inizio "al sole si brucia: all'ombra!" |
| mostri | `MO_LUCERTOLA`, `MO_CRISTALLO`, `MO_SCINTILLA`, `MO_GOLEM_FERRO` | `lucertola/lucertole`, `cristallo/cristalli`, `scintilla/scintille`, `golem_ferro` |
| mini-boss | delle righe di lucertola, cristallo, golem di ferro | VARANO DEL SOLE (mappa 1), PRISMA (mappa 2), GOLEM ROVENTE (mappa 3); la scintilla non ne ha |
| boss | `BOSS_MESSAGGERO` | `messaggero`: MESSAGGERO ALATO, vita 4800; vuole 4 guglie nell'arena (`BossDef::spires`) |
| stili | `STYLE_RUPI`, `STYLE_TERMINATORE`, `STYLE_CAVITA`, `STYLE_CALORIS` | `rupi`, `terminatore`, `cavita`, `caloris` (di serie: rupi per le mappe, caloris per l'arena) |
| caselle | `n` (`C_FLOOR` con il bit di `Level::night`) | ombra perenne: terreno dove il sole non brucia mai (`level_night`, `Level::night_cells`), disegnato più scuro e azzurro (`style_night`) |
| guglie | `Level::spire`, `spire_r`, `nspires` | i gruppi di muro `#` nell'ultima zona (da 1 a 3×3 caselle) con due caselle d'arena tutto attorno (la prima di terreno libero, la seconda senza muri): `level.cpp` li trova e rifiuta l'arena che ne ha meno di `BossDef::spires` |
| colpi | `SK_FIST`, `SK_FEATHER`, `SK_DROP` | pugno a razzo (va lungo la sua corsia segnata e torna indietro sulla stessa: `fist_new`, `fist_reach`; colpisce una volta all'andata e una al ritorno, spinta di lato); piuma (dritta lungo il suo raggio segnato, come le schegge di Deimos); goccia d'argento di Lesto |
| segni a terra | `MK_TRAIL`; `MK_POOL` con `POOL_IRON`, `POOL_LIGHT` | la scia d'argento di Lesto (`trail_new`: rallenta i mostri a terra); la pozza di ferro fuso (brucia come la lava, colore suo; `IRON_POOL_T`); la scia di luce del messaggero (bianca e oro, brucia come il ferro fuso; `TRAIL_T`) |
| sole | `SUN_NONE`, `SUN_WARN`, `SUN_FLARE`; `Game::sun`, `sun_t`, `sun_next`, `sun_len`, `sun_yaw`, `sun_shade` | `game/sim/sun.cpp`; riga `sole: OGNI DURATA` o `sole: no` |
| bruciature | `HOT_POOL_IRON`, `HOT_SUN`, `HOT_POOL_LIGHT` | "pozza di ferro fuso", "al sole", "scia di luce" nel registro |
| carte | `CA_GOCCE_RIMBALZO`, `CA_SCATTO_LUNGO`, `CA_SCIA_ARGENTO` | le tre carte di livello di Lesto (3, 6, 9) |
| eroe | `CH_LESTO` (dopo `CH_ZOLFO`, `NCHARS` 5; `NHEROES_START` 4) | LESTO, "goccia d'argento vivo"; `lesto` nel salvataggio |
| suoni | `SND_SUN_RISE`, `SND_SUN_BURN` (continuo), `SND_LIZARD_TONGUE`, `SND_LIZARD_RUN`, `SND_CRYSTAL_CHARGE`, `SND_CRYSTAL_BEAM`, `SND_SPARK_BOUNCE`, `SND_SPARK_ZAP`, `SND_FIST_LAUNCH`, `SND_FIST_RETURN`, `SND_IRON_STEP`, `SND_MOLTEN`, `SND_MESSENGER_CRY`, `SND_MESSENGER_DIVE`, `SND_FEATHERS`, `SND_LESTO_SHOT`, `SND_LESTO_DASH` | `audio.h`, blocco di Mercurio, in fondo a `SoundId`; la caduta in una crepa suona `SND_CREVASSE` (della Luna) |
| musiche | `MUS_RUPI`, `MUS_TERMINATORE`, `MUS_CAVITA`, `MUS_CALORIS` | |
| mappe | 17–20 della campagna | `mercurio1.txt` Le Rupi (compito abbatti: le bobine), `mercurio2.txt` Il Terminatore (resisti 60, il lato della notte `n`), `mercurio3.txt` Le Cavità (scorta: la trivella), `mercurio_boss.txt` Caloris (l'arena, con quattro guglie) |
| stati e mosse | `mercurio::LIZARD_*`, `CRYSTAL_*`, `SPARK_FLY`, `GOLEM_*`, `EM_LONG_TONGUE..EM_MOLTEN`, `MS_*`; i tempi che il disegno condivide con le regole (`TONGUE_*`, `BEAM_*`, `CRYSTAL_*_T`, `FIST_*`, `GOLEM_AIM_T`, `PRISM_FAN_A`, `MESSENGER_FLY_H`, `DIVE_HALF`, `FEATHER_WIND`, `DIVE_WIND`...) | `game/sim/worlds/mercurio.h` |

Le funzioni dei mostri, dei mini-boss e del messaggero sono dichiarate in `game/sim/worlds/mercurio.h`
(regole) e in `game/view/draw_int.h` (aspetto): le fette ne cambiano il corpo, non il nome né gli
argomenti. Mercurio si apre battendo il drago di lava: nel menu delle mappe non è più IN ARRIVO. Nelle
prove dei menu il pianeta finto ora è Giove (`test_menus`: le sue mappe sono quelle della Terra
rinominate). La partita in rete resta al protocollo 1: START dice quanti eroi porta (una console della
0.9 ne legge 4 e lascia Lesto a zero, una della 0.10 legge i 4 della 0.9); le mappe diverse tra le due
versioni le tiene già separate l'impronta delle mappe.

## Meccaniche comuni (finite, nei file comuni)

- **Il sole** (`game/sim/sun.cpp`; stato in `Game`, nell'impronta solo quando c'è):
  - tre fasi: niente, annuncio (3 s, `SUN_WARN_FRAMES`), vampata (`sun_len`, 8 s di serie); uno ogni
    35–45 s (riga `sole: 40 8`; il primo dopo la metà: 15–25 s), con le chiamate al generatore ognuna in
    un'istruzione a sé; di serie rupi 40 8, terminatore 30 8, cavita 45 8, caloris niente (lo chiama il
    messaggero); Terra, Luna, Marte e Venere identiche bit per bit (il sole non c'è: niente generatore,
    niente impronta);
  - l'annuncio sceglie da dove viene la luce (una delle 8 direzioni) e calcola l'ombra: fino a 3 caselle
    (`SUN_SHADE`) dietro quello che è alto almeno 1 m, dalla parte opposta al sole (lo stesso codice del
    riparo dalle tempeste, generalizzato: `lee_cells` in `storm.cpp`) più le caselle `n` sempre; nel
    registro "sole: annunciato (... la luce va verso X,Z, la vampata dura N fotogrammi, M caselle
    all'ombra ...)";
  - nella vampata chi è al sole brucia 6 al secondo (`SUN_DPS`), anche in salto, per la stessa strada
    delle altre bruciature (`HOT_SUN`, `burn_player`: le fiammelle gialle, "brucia: al sole" nel
    registro); Lesto mai (`pl_sunproof`); i mostri mai;
  - `sun_flare(g, frames)`: il boss chiama il sole; durante una vampata la allunga, durante l'annuncio la
    fa durare almeno tanto, senza sole lo fa arrivare subito (con il suo annuncio);
  - "ARRIVA IL SOLE!" con "all'ombra!" e `SND_SUN_RISE`; aspetta la fine di un messaggio grande e ne
    tiene lontani gli altri per la sua durata (`Game::msg_hold`, come la tempesta e la lava); nella
    vampata `SND_SUN_BURN` continuo;
  - vista: frecce sul bordo dello schermo da dove viene la luce (lampeggiano durante l'annuncio), il
    cielo nero che si sbianca e la luce dura che viene dal sole (`StyleAir::sun_sky`), le ombre a terra
    blu scuro con il bordo più chiaro (`StyleAir::shade`, `shade_soft`), sopra il terreno e sotto i segni
    rossi, che si allungano dai muri durante l'annuncio (tre strati: `View::sun_shade`), al tempo della
    partita;
  - i giocatori automatici durante l'annuncio e la vampata vanno all'ombra più vicina (un campo di
    percorso verso le caselle in ombra della zona: `GameSession::sun_field`) e combattono da lì senza
    uscirne; i segni a terra vengono prima; Lesto no.
- **Il raggio** (`mon::beam_len`, `mon::beam_blow`): la corsia segnata (`MK_LANE`) lunga fin dove i muri
  la lasciano, poi il colpo istantaneo lungo la corsia (come il getto degli sputasabbia): chi è uscito
  dalla corsia prima che il segno finisca non è colpito, chi è in salto nemmeno.
- **I rimbalzi** (`mon::bounce_move`): chi vola dritto rimbalza sui muri e sui bordi della zona come una
  biglia, sempre dentro la zona, mai fermo in un angolo (spinto in un angolo va verso il centro).
- **La lingua che tira** (`pull_player`): verso un punto, mai più vicino di `stop`, mai dentro una buca
  (si ferma prima del bordo), un muro o un ostacolo, mai su quello che brucia (la stessa strada delle
  spinte).
- **Spinte mai in una crepa** (`push_falls`, `MapStyleDef::pit_guard`: gli stili di Mercurio): un colpo, un
  pugno, un corpo che spinge un eroe verso una crepa lo ferma sul bordo; su Marte nei burroni sì, come
  prima. Uscire dall'ombra durante la vampata invece è permesso. Dalle richieste delle fette anche il
  corpo del boss, che sposta fuori di sé chi ci finisce dentro (`boss_shove` in `player.cpp`): verso una
  crepa la spinta si ferma e l'eroe ne esce a piedi (prima M2 lo aggirava scegliendo dove posarsi lontano
  dalle crepe; sugli altri pianeti come prima, vedi `docs/PIANO.md`).
- **Il pugno a razzo** (`SK_FIST`), **le piume** (`SK_FEATHER`), **la pozza di ferro fuso** (`POOL_IRON`,
  brucia come la lava) e **la scia d'argento** (`MK_TRAIL`) sono comuni: le fette li usano. Dalle richieste
  delle fette: il pugno non colpisce chi è stato lanciato in aria e non può ancora scansarsi
  (`Player::tramp_t`), come i colpi lungo le corsie dei mostri e le fiamme di Venere; la scia di luce del
  messaggero è una pozza sua (`POOL_LIGHT`: bianca e oro, brucia come il ferro fuso, "scia di luce" nel
  registro; il disegno di M2 ci mette sopra il bagliore e le strisce).
- **Il boss sconfitto** (dalle richieste delle fette): tra la sconfitta e "MAPPA COMPLETATA!" passano
  `BossDef::done_wait` fotogrammi (150 per il messaggero, 0 per i boss degli altri pianeti: come prima),
  contati da `Boss::dead_t`; intanto (`boss_waits`) la mappa è già vinta (chi cade non fa rifare la zona), il
  suo messaggio grande non aspetta nessun annuncio e si legge con la riga sotto ("Lesto si unisce a voi!", poi
  "il sole di Caloris tramonta"), la caduta si vede tutta, il sole tramonta dal passo dopo la sconfitta (mai
  una vampata o un danno dopo la vittoria). Lo stato del boss si azzera a ogni zona e mappa (`boss_start`):
  sulla mappa dopo l'arena il sole torna.
- **La telecamera e il boss in volo** (dalle richieste delle fette): mentre vola il riquadro del boss nella
  telecamera arriva a nord della sua ombra di `BossLook::air_north` volte `Boss::fly_h` (0,8 per il messaggero:
  circa 0,7 volte l'altezza del suo corpo; 0 per il drago di Venere), finché gli eroi ci stanno ancora alla
  distanza più lontana (mai a loro spese).
- **L'ombra nella notte** (dalle richieste delle fette): sulle caselle `n` l'ombra sotto gli eroi e i mostri è
  fredda, blu scuro (`Models::shadow_night`, `shadow_at` in `game_draw.cpp`); solo vista, solo dove ci sono
  caselle `n`.
- **Lesto** (finito): vita 90, 5,6 m/s (`CHARS`); colpo: raffica di 4 gocce d'argento dritte (8 ciascuna,
  7,5 m, `SK_DROP`); speciale: lo scatto di 6 m lungo la mira, attraverso i mostri (60 a ognuno, una
  volta), niente colpi presi durante lo scatto, mai in una buca o fuori dalla zona (si ferma prima);
  sopra quello che brucia passa (niente lo tocca) e si ferma dove si sta senza bruciare; carte: al
  livello 3 le gocce rimbalzano una volta (GOCCE A RIMBALZO), al 6 lo
  scatto va il 50% più lontano (SCATTO LUNGO), al 9 lo scatto lascia una scia d'argento che rallenta i
  mostri (SCIA D'ARGENTO). La sagoma chiusa della 0.6 diventa l'eroe vero (goccia d'argento con la
  punta piegata, con le animazioni degli altri eroi) e il suo volto nei riquadri; si sblocca battendo il
  messaggero (`hero_playable`: si apre Giove, e la sua arena ha la prima stella); con Lesto chiuso i
  menu degli altri pianeti restano identici. Salvataggio: `esperienza.lesto` (quelli della 0.9 si
  leggono, Lesto a zero). I giocatori automatici lo usano (lo scatto quando hanno una fila di mostri
  davanti; dalle richieste delle fette anche quando lo scatto attraversa il boss posato, che conta come due:
  `dash_row` in `bot.cpp`). `PUPAZZI_PERSONAGGI=4...` lo mette in partita anche chiuso (prove).
- **Testi dei compiti**: "ABBATTETE LE BOBINE!" / "le bobine caricano le scintille" / "BOBINE %d/%d";
  "SCORTATE LA TRIVELLA!", "LA TRIVELLA È ARRIVATA!", "TRIVELLA"; la caduta "G%d È CADUTO NELLA CREPA!"
  e nel registro "nella crepa"; la bruciatura "al sole".

## Segnaposto (quello che le fette sostituiscono)

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **M1** mostri e mini-boss | lucertola, cristallo, scintilla, golem di ferro; varano del sole, prisma, golem rovente | la lucertola corre a scatti (più veloce nella vampata), a 3 m la corsia della lingua segnata 0,5 s, poi la lingua: chi c'è è colpito e tirato di 1,2 m; il cristallo tiene 7–10 m, carica 0,8 s (0,5 nella vampata) con la corsia segnata, poi il raggio (un cristallo alla volta sullo stesso eroe); le scintille volano dritte e rimbalzano, a ogni rimbalzo verso il bersaglio, pungono toccando; il golem di ferro a 2–8 m tira il pugno a razzo lungo la corsia segnata 0,7 s e lo aspetta. Varano del sole: lingua lunga (6 m, segnata 1 s, tira di 1,8 m) e colpo di coda tutto attorno (cerchio segnato 0,8 s), tre lucertole a metà vita; prisma: tre raggi a ventaglio (cinque nella vampata), quattro scintille a 2/3 e a 1/3; golem rovente: due pugni uno dopo l'altro, poi si arroventa e per 4 s lascia pozze di ferro fuso dove pesta, un golem di ferro a 2/3 e a 1/3. Forme semplici |
| **M2** il messaggero | `mercurio::messenger_*`, la riga del boss | vola in tondo sopra l'arena (lassù non si colpisce, la sua ombra a terra), si posa ai piedi di una guglia (il cerchio segnato), lì si colpisce e fa due mosse: il ventaglio di cinque piume (ognuna sul suo raggio segnato) e la picchiata lungo la corsia segnata 1 s fino alla guglia di fronte (chi c'è è colpito e spinto di lato); poi torna in volo. A 2/3 e a 1/3 le carte, "IL MESSAGGERO ACCELERA!" e la vampata del sole (`sun_flare`, 8 s), più veloce. Uccello d'argento e d'oro con l'elmo alato |
| **M3** mappe e stili | `maps/mercurio*.txt`, stili | le mappe di Marte copiate con le righe giuste (il sole, le parole dei mostri e dei mini-boss), il lato della notte `n` a est del Terminatore, due guglie in più nell'arena di Marte; quattro tavolozze grigie sotto il cielo nero, la bobina e la trivella semplici, le crepe scure |
| **M4** suoni e testi | `engine/sounds/mercurio.cpp`, `lang/mercurio.txt` | un suono semplice per ogni id, quattro musiche da 8 battute; i testi in 7 lingue (da rivedere) |

Numeri di adesso (righe di `MONS`/`BOSSES`): lucertola vita 55, danno 12 (raggio 0,42, 4,6 m/s);
cristallo 50/16 (1,4 m/s); scintilla 10/4 (vola, 4 m/s); golem di ferro 300/25 (raggio 0,48, 1,6 m/s).
Mini-boss: varano del sole ×16 (880), prisma ×16 (800), golem rovente ×3 (900): vita da 700 a 1700.
Messaggero raggio 1,3, altezza 3,6, vita 4800; vola a 4,5 m. Il sole ogni 40 s ±5 per 8 su Le Rupi, ogni
30 sul Terminatore, ogni 45 sulle Cavità; nell'arena lo chiama il messaggero.

Durate con i giocatori automatici e i segnaposto (da soli, in 2 e in 4: `PUPAZZI_BOT=N PUPAZZI_GIOCATORI=N
PUPAZZI_MAPPA=M` dai salvataggi di `salva_mercurio`): Le Rupi 3,1/2,2/2,0 minuti (mini-boss 18/15/11 s),
Il Terminatore 4,2/3,1/3,1 (60/24/25 s; da solo una caduta in una crepa e una zona rifatta), Le Cavità
4,1/3,4/3,0 (49/33/32 s; in 2 una caduta), il messaggero su Caloris 2,3/2,4/2,0 minuti; nessuna mappa
ricominciata da capo. Le fette li rifanno con i mostri e le mappe vere.

Triangoli dei segnaposto: geometria fissa 15.658 (Le Rupi), 17.250 (Il Terminatore), 16.836 (Le Cavità),
11.958 (Caloris), paesaggio lontano quasi niente (`test_maps` 6b controlla solo il tetto di 27.000: il
pavimento di 18.000 è della fetta M3); in una scena i mostri 510–690 (la scintilla 116), i mini-boss
740–900, il messaggero 1.030; Lesto (finito) circa 1.210, il più leggero degli eroi.

## File di ogni fetta (gli unici che tocca)

- **M1**: `src/game/sim/worlds/mercurio.cpp`, `src/game/view/worlds/mercurio.cpp` (con l'aspetto di
  `SK_FIST`), `tests/test_mercurio_mostri.cpp`, le righe di Mercurio di `MONS` (`worlds/registry.cpp`) e
  di `MONSTER_LOOKS` (`view/worlds/looks.cpp`), la riga del pugno di `SHOT_LOOKS`.
- **M2**: `src/game/sim/worlds/mercurio_messaggero.cpp`, `src/game/view/worlds/mercurio_messaggero.cpp`
  (con l'aspetto di `SK_FEATHER`), `tests/test_mercurio_boss.cpp`, la riga del boss di `BOSSES` e di
  `BOSS_LOOKS`, la riga delle piume di `SHOT_LOOKS`.
- **M3**: `maps/mercurio1.txt`, `mercurio2.txt`, `mercurio3.txt`, `mercurio_boss.txt`, `maps/LEGGIMI.txt`,
  `src/game/view/worlds/mercurio_styles.cpp`, le righe di Mercurio di `MAP_STYLES`, `tests/test_maps.cpp`.
- **M4**: `src/engine/sounds/mercurio.cpp` (con la sua tabella `CAL`: `make test-audio`), `lang/mercurio.txt`
  (poi `tools/make_lang.py` e `tools/make_font.py`: si consegnano i tre file generati).
- `game/sim/worlds/mercurio.h`: M1 la sua parte (stati e mosse dei mostri e dei mini-boss, i loro tempi),
  M2 la sua (`MS_*`, i tempi del messaggero e i campi di `Boss` che usa); nomi e argomenti delle funzioni
  restano.

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte. Lesto e i testi dei compiti, dell'eroe e delle
sue carte (in `lang/testi.txt`) sono del contratto.

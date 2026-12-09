# Mercurio (0.10): il contratto

Il commit del contratto mise Mercurio nel gioco **con dei segnaposto**: identificativi, righe delle
tabelle, file da riempire, le meccaniche comuni già finite (il sole che brucia e la sua ombra prima di
tutto) e **Lesto finito**, quattro mappe giocabili da capo a fine. Da lì quattro lavori in parallelo (le
"fette" M1–M4) che **non toccavano file comuni**: ognuna scriveva solo nei suoi file (elenco in fondo).
Ora le quattro fette sono fatte (sotto, "Segnaposto e chi li ha sostituiti"), le loro richieste nei file
comuni sono fatte, solo su Mercurio (il messaggio del messaggero sconfitto prima di "MAPPA COMPLETATA!",
la scia di luce, il corpo del boss che non spinge in una crepa, la telecamera sul messaggero in volo,
l'ombra fredda sulle `n`, le guglie controllate, il pugno che salta chi è lanciato), e la revisione
indipendente è corretta: il messaggero sceglie dove posarsi al sole senza leggere caselle non
inizializzate (lo stesso su ogni compilatore, mai sull'ombra), lo scatto di Lesto parte da terrazze e
blocchi, ventaglio e piume non vanno oltre i loro segni, i giocatori automatici seguono l'ombra di
adesso, le scintille pungono una alla volta, l'ombra disegnata è quella che protegge, il sole ha
un'ombra e un cielo di ripiego sugli stili degli altri pianeti, l'ombra del sole è a blocchi. Le regole
di lavoro restano quelle di `docs/LAVORARE.md`; il progetto di Mercurio è in `docs/PIANO.md`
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
    partita; disegnate dall'ombra della partita (`Game::sun_shade`: quello che si vede è quello che
    protegge, con il bordo morbido dentro la casella che protegge), a blocchi di 8×8 caselle come la
    geometria fissa, tagliati fuori quadro; con la riga `sole:` su uno stile di un altro pianeta, che non
    ha i colori del sole, quelli di ripiego (`style_shade`, `style_shade_soft`, `style_sun_sky`);
  - i giocatori automatici durante l'annuncio e la vampata vanno all'ombra più vicina (un campo di
    percorso verso le caselle in ombra della zona: `GameSession::sun_field`, rifatto quando l'ombra
    cambia, per esempio con le casse e le bobine abbattute) e combattono da lì senza uscirne; i segni a
    terra vengono prima; Lesto no.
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
  parte anche da terrazze e blocchi (la strada segue l'altezza dei suoi piedi: scende come camminando,
  sale al più un gradino; in salto parte dal terreno sotto di lui); più corto di `DASH_MIN` (0,5 m) non
  parte e la carica resta;
  sopra quello che brucia passa (niente lo tocca) e si ferma dove si sta senza bruciare; carte: al
  livello 3 le gocce rimbalzano una volta (GOCCE A RIMBALZO), al 6 lo
  scatto va il 50% più lontano (SCATTO LUNGO), al 9 lo scatto lascia una scia d'argento che rallenta i
  mostri (SCIA D'ARGENTO). La sagoma chiusa della 0.6 diventa l'eroe vero (goccia d'argento con la
  punta piegata, con le animazioni degli altri eroi) e il suo volto nei riquadri; si sblocca battendo il
  messaggero (`hero_playable`: si apre Giove, e la sua arena ha la prima stella); con Lesto chiuso i
  menu degli altri pianeti restano identici. Salvataggio: `esperienza.lesto` (quelli della 0.9 si
  leggono, Lesto a zero). I giocatori automatici lo usano (lo scatto quando hanno una fila di mostri
  davanti; dalle richieste delle fette anche quando lo scatto attraversa il boss posato, che conta come due:
  `dash_row` in `bot.cpp`, che conta fin dove lo scatto arriva davvero, `dash_target`). `PUPAZZI_PERSONAGGI=4...` lo mette in partita anche chiuso (prove).
- **Testi dei compiti**: "ABBATTETE LE BOBINE!" / "le bobine caricano le scintille" / "BOBINE %d/%d";
  "SCORTATE LA TRIVELLA!", "LA TRIVELLA È ARRIVATA!", "TRIVELLA"; la caduta "G%d È CADUTO NELLA CREPA!"
  e nel registro "nella crepa"; la bruciatura "al sole".

## Segnaposto e chi li ha sostituiti

| fetta | cosa | segnaposto di adesso |
|---|---|---|
| **M1** mostri e mini-boss | lucertola, cristallo, scintilla, golem di ferro; varano del sole, prisma, golem rovente | fatta (non più segnaposto): la lucertola corre a scatti (più veloce nella vampata), la lingua lungo una corsia corta segnata 0,5 s: chi resta prende 12 ed è tirato di 1,2 m (mai in una crepa o dentro un ostacolo), una lingua alla volta sullo stesso eroe; il cristallo tiene 7–10 m e dietro un muro gira finché vede l'eroe, la corsia di 10 m segnata 0,8 s (0,5 nella vampata), poi il raggio da 16 (un muro lo ferma; un raggio alla volta sullo stesso eroe); la scintilla rimbalza come una biglia e a ogni rimbalzo va verso l'eroe più vicino se ha 2,5 m di strada libera, dopo tre rimbalzi veloci di fila esce dalla prima strada libera, resta nella sua zona, punge toccando e rimbalza via (dalla revisione una alla volta: per 20 fotogrammi dopo una puntura nessun'altra punge lo stesso eroe); il golem di ferro lancia il pugno a razzo (corsia segnata 0,7 s, fino a 2,5 m oltre il bersaglio, almeno 25 fotogrammi tra andata e ritorno), toccarlo costa la metà del danno, dopo il tocco si fa indietro e aspetta (`GOLEM_BACK`). Varano del sole: lingua di 6 m segnata 1 s che tira di 1,8 m, la coda tutto attorno (cerchio di 2,8 m segnato), tre lucertole a metà vita. Prisma: ventaglio di 3 raggi (5 nella vampata), ogni corsia segnata (al colpo vale la lunghezza segnata, `Monster::el_fan`: una cassa rotta durante l'attesa non allunga il raggio), ogni tre attacchi il raggio che gira piano, lungo 8 m, con il settore segnato; scintille a 2/3 e a 1/3. Golem rovente: due pugni di fila a 0,6 del suo danno, poi per 4 s le pozze di ferro fuso di 3 s (mai sotto un eroe), un golem di ferro a 2/3 e uno a 1/3; si infila in una nicchia solo se accanto all'eroe non c'è posto. La coda del varano suona `SND_SCORPION` quando si alza e `SND_BOSS_SWEEP` quando frusta |
| **M2** il messaggero | `mercurio::messenger_*`, la riga del boss | fatto (non più segnaposto): in volo gira attorno agli eroi dalla parte lontana dalla telecamera (lassù niente lo colpisce, l'ombra si vede sempre); si posa ai piedi di una guglia vicino a chi l'ha colpito di più, altrimenti agli eroi a turno, mai tre volte di fila alla stessa, preferendo i punti con una corsia libera e da cui vede l'eroe: il cerchio segnato 1 s mentre resta sospeso a nord, scende negli ultimi 0,3 s; a terra (4–5 s, colpibile) le cinque piume sui raggi segnati fino al primo muro (al colpo vale la lunghezza segnata, `Boss::fan_len`, `MAX_FAN`) o la picchiata a 2 m lungo la corsia segnata 1 s (nessuna spinta del corpo: colpisce e spinge fuori chi c'è); le spinte seguono il movimento vero, mai contro muri o crepe; a 2/3 e a 1/3 le carte, "IL MESSAGGERO ACCELERA!" e la vampata di 8 s (una seconda chiamata allunga quella in corso); nel sole si posa vicino agli eroi, mai sull'ombra (dalla revisione il riquadro attorno al cerchio è tagliato ai bordi della griglia, `cells_round`: lo stesso su ogni compilatore), si scalda una volta per 4,5 s, poi vola finché il sole finisce; nell'ultima fase la picchiata lascia la scia di luce (`POOL_LIGHT`, 2 s, mai sotto un eroe) e dopo la seconda resta stordito 2 s e prende il 50% in più. Un grande uccello di metallo lucido, ali a lame che si aprono e si chiudono, occhi accesi, coda a ventaglio, i riflessi del sole |
| **M3** mappe e stili | `maps/mercurio*.txt`, stili | fatta: Le Rupi (`sole: 40 8`: le rupi a gradoni, la vecchia sonda con il parasole, le bobine), Il Terminatore (`sole: 30 8`: a est di ogni zona il lato della notte `n`, il 30–34% del terreno, con le crepe del gelo; i rifornimenti tutti nel giorno; si resiste 60 s, con una vampata intera), Le Cavità (`sole: 45 8`: le cavità luccicanti, i cristalli, la trivella lungo i binari fino al cratere in ombra, 17 caselle `n`), Caloris (4 guglie 2×2 alte circa 3,1 m, nel mondo a (±8, −20) e (±8, −8), corsie in diagonale di 13,97 m libere, 28 caselle di creste, nessun vicolo cieco); in ogni zona un'ombra a meno di 7 m da ogni casella per ognuna delle 8 direzioni del sole; sul Terminatore e sulle Cavità 6 casse con bonus, 2 talismani e 3 bombe; i quattro stili grigi sotto il cielo nero con il sole enorme |
| **M4** suoni e testi | `engine/sounds/mercurio.cpp`, `lang/mercurio.txt` | fatta: i 17 effetti (la vampata resta accesa finché dura, piano; il sole che arriva dura l'annuncio), le quattro musiche da 40 battute (Le Rupi mi misolidio 112, Il Terminatore re 90, Le Cavità do# minore armonico 84, Caloris mi minore frigio 168; 4,8–6,1 LU sotto gli effetti), i testi rivisti nelle 7 lingue (atlante 2048×2560, 2539 righe usate) |

Numeri di adesso (righe di `MONS`/`BOSSES`): lucertola vita 55, danno 12 (raggio 0,42, 4,6 m/s);
cristallo 50/16 (1,4 m/s); scintilla 10/4 (vola, 4 m/s); golem di ferro 300/25 (raggio 0,48, 1,6 m/s).
Mini-boss: varano del sole ×16 (880), prisma ×16 (800), golem rovente ×3 (900): vita da 700 a 1700.
Messaggero raggio 1,3, altezza 3,6, vita 4800; vola a 4,5 m. Il sole ogni 40 s ±5 per 8 su Le Rupi, ogni
30 sul Terminatore, ogni 45 sulle Cavità; nell'arena lo chiama il messaggero.

Durate con i giocatori automatici (da soli, in 2 e in 4: `PUPAZZI_BOT=N PUPAZZI_GIOCATORI=N
PUPAZZI_MAPPA=M` dai salvataggi di `salva_mercurio`): Le Rupi 3,1/2,5/2,4 minuti (mini-boss 23/19/11 s),
Il Terminatore 3,5/2,8/2,7 (39/16/14 s), Le Cavità 3,9/2,5/2,7 (43/19/18 s); da soli con gli altri eroi
da 3,1 a 4,5 minuti (Lesto da solo 4,5/4,0/3,6 e Marzio i più lenti), in 2 e in 4 da 2,4 a 3,2; nessuna caduta, nessuna
zona rifatta, nessuna mappa da capo. Il messaggero, fino alla sconfitta: in 4 2,3 minuti, in 2 2,0, da
solo 2,6, Lesto da solo 2,2 (nelle lotte della prova 17 da 1,7 a 2,6 minuti, 0–8 colpi presi), poi 150
fotogrammi fino a "MAPPA COMPLETATA!".

Triangoli: geometria fissa 25.927 (Le Rupi), 26.216 (Il Terminatore), 26.439 (Le Cavità), 21.227
(Caloris), paesaggio lontano 6.911, 6.364, 9.063 e 3.954 (`test_maps` 6b: tra 18.000 e 27.000); i
mostri da 494 (la scintilla) a 884, i mini-boss da 806 a 1.178 (al più 304 più del loro mostro), il
messaggero 1.552–1.656, il pugno circa 180; Lesto circa 1.210; l'ombra del sole da 760 a 3.258 per
direzione, a blocchi di 8×8 caselle tagliati fuori quadro (nella vampata ne entrano nel disegno in media
da 1.109 a 1.451). Fotogramma peggiore nella vampata in 4: Le Rupi 38.186, Il Terminatore 40.660, Le
Cavità 40.105 triangoli inviati; il picco delle Cavità è 47.576, fuori dalla vampata (Venere fino a 43
mila).

## File di ogni fetta (gli unici che toccava)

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

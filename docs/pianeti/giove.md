# Giove (0.11)

Il commit del contratto mise Giove nel gioco **con dei segnaposto**: identificativi, righe delle tabelle,
file da riempire, le meccaniche comuni già finite (le raffiche, le correnti ascensionali e il vuoto delle
nubi prima di tutto) e **Nembo finito**, quattro mappe giocabili da capo a fine. Da lì quattro lavori in
parallelo (le "fette" G1–G4) che **non toccavano file comuni**. Ora sono fatte tutte e quattro (sotto,
"Segnaposto e chi li ha sostituiti"); dopo l'unione il balzo di Mochi si ferma dove atterra
(`MapStyleDef::pit_clouds`). Le regole di lavoro restano quelle di `docs/LAVORARE.md`; il progetto di Giove
è in `docs/PIANO.md`. Il modello è Mercurio (`docs/pianeti/mercurio.md`).

## Identificativi (fissi: non si rinominano e non si riordinano)

| cosa | id | parola nelle mappe / nome |
|---|---|---|
| pianeta | `WORLD_GIOVE` | `giove`, gravità **22** come la Terra (`WORLDS`); riga d'inizio "le raffiche spingono verso il vuoto: al riparo!" |
| mostri | `MO_ARIETE`, `MO_ANGUILLA`, `MO_MEDUSA`, `MO_BALENA` | `ariete/arieti`, `anguilla/anguille`, `medusa/meduse`, `balena/balene` (uniche fra tutti i pianeti: `test_rules` 14e) |
| mini-boss | delle righe di ariete, anguilla, balena | ARIETE DEL TUONO (mappa 1), RE DELLE ANGUILLE (mappa 2), BALENA DEL TEMPORALE (mappa 3); la medusa non ne ha |
| boss | `BOSS_MACCHIA` | `macchia`: GRANDE MACCHIA ROSSA, vita 5000; `BossDef::done_wait` 150 come il messaggero; `BossDef::ring` 3,5 (campo nuovo: sotto) |
| stili | `STYLE_FASCE`, `STYLE_AURORE`, `STYLE_OVALE`, `STYLE_MACCHIA` | `fasce`, `aurore`, `ovale`, `macchia` (di serie: fasce per le mappe, macchia per l'arena) |
| il vuoto | `O` sugli stili con `MapStyleDef::pit_clouds` e `pit_guard` | il vuoto delle nubi: chi ci finisce coi piedi a terra cade ("G%d È CADUTO NEL VUOTO!", "nel vuoto" nel registro, `MapStyleDef::pit_name`; il suono è `SND_CREVASSE` della Luna) |
| caselle | `^` (terreno, con `Level::draft_at`) | la corrente ascensionale: ogni gruppo di `^` che si toccano di lato (da 1 a 9 caselle, al più 16 per mappa: `LV_MAX_DRAFT_CELLS`, `LV_MAX_DRAFTS`) vuole la sua riga `corrente: X Z` (la casella dove si atterra), nell'ordine della prima casella di ogni gruppo, riga per riga da nord-ovest (`Level::drafts`, `Draft`, `level_draft`, `level_draft_at`) |
| raffiche | `GUST_NONE`, `GUST_WARN`, `GUST_BLOW`; `Game::gust`, `gust_t`, `gust_next`, `gust_len`, `gust_yaw`, `gust_lee` | `game/sim/storm.cpp`; riga `raffica: OGNI DURATA` o `raffica: no`; `MapStyleDef::gust_every`, `gust_len` (fasce 30 4, aurore 25 4, ovale 35 4, macchia niente) |
| colpi | `SK_BOLT`, `SK_ICE` | il lampo di un fulmine (da `pos` a `Shot::dest`, visto per `BOLT_FRAMES`: il danno è fatto quando parte; Nembo, le anguille, il re, il boss); il blocco di ghiaccio del boss (lanciato ad arco come `SK_STONE`, `Shot::r` il suo cerchio rosso) |
| mosse comuni dei mostri | `mon::charge_len`, `charge_begin`, `charge_run` (`CHARGE_RUN`, `CHARGE_DONE`, `CHARGE_WALL`); `mon::chain_plan`, `chain_fire` (`Monster::chain`, `nchain`); `mon::sector_blow`; `mon::swim_land` | la carica lungo una corsia; il fulmine che salta; il soffio in un settore; dove esce dalle nubi chi ci nuota |
| l'occhio | `Boss::shut` | chiuso: i colpi arrivano ma si perdono (numeri grigi, nessun danno, niente carica dello speciale né aggro) |
| stordito | `Monster::stun_t`, `monster_stun` | fermo, il suo passo saltato (la pioggia di Nembo con FULMINI STORDENTI); le stelline sopra la testa |
| colori | `PC_CLOUD`, `PC_LIGHTNING`, `PC_HURRICANE`; `StyleAir::sea0`, `sea1`, `sea2`, `aurora`, `lee` (`style_sea`, `style_lee`) | i pezzi (nubi, fulmine, uragano); il mare di nubi a strisce sotto le isole, le aurore nel cielo del polo, il riparo a terra |
| carte | `CA_CATENA_LUNGA`, `CA_GRANDE_PIOGGIA`, `CA_FULMINI_STORDENTI` | le tre carte di livello di Nembo (3, 6, 9), in fondo all'elenco delle carte |
| eroe | `CH_NEMBO` (dopo `CH_LESTO`, `NCHARS` 6; `NHEROES_START` 4) | NEMBO, "nuvola di tempesta", "ad area"; `nembo` nel salvataggio; la cifra 5 in `PUPAZZI_PERSONAGGI` |
| suoni | `SND_GUST_RISE`, `SND_GUST_BLOW` (si ripete finché la raffica dura), `SND_UPDRAFT`, `SND_RAM_PAW`, `SND_RAM_CHARGE`, `SND_EEL_RISE`, `SND_EEL_BOLT`, `SND_JELLY_STING`, `SND_WHALE_BLOW`, `SND_WHALE_DIVE`, `SND_THUNDER`, `SND_ICE_DEBRIS`, `SND_SPOT_ROAR`, `SND_SPOT_EYE`, `SND_NEMBO_SHOT`, `SND_NEMBO_RAIN` | `audio.h`, blocco di Giove, in fondo a `SoundId` |
| musiche | `MUS_FASCE`, `MUS_AURORE`, `MUS_OVALE`, `MUS_MACCHIA` | |
| mappe | 21–24 della campagna | `giove1.txt` Le Fasce (compito abbatti: i nidi delle meduse), `giove2.txt` Le Aurore (resisti 60), `giove3.txt` L'Ovale Bianco (scorta: la sonda), `giove_boss.txt` La Grande Macchia Rossa (l'arena ad anello) |
| stati e mosse | `giove::RAM_*`, `EEL_*`, `JELLY_*`, `WHALE_*`, `EM_TWO_CHARGES..EM_SURFACE`, `MA_*`; i tempi che il disegno condivide con le regole (`RAM_LANE`, `RAM_PAW_T`, `EEL_BOLT_*`, `EEL_AIM_T`, `WHALE_BLOW_*`, `STOMP_*`, `CHAIN_*`, `WIDE_BLOW_*`, `SURFACE_*`, `SPOT_*`, `EYE_*`, `ARM_*`, `BOLT_*`, `DEBRIS_*`, `SWELL_*`) | `game/sim/worlds/giove.h` |

Le funzioni dei mostri, dei mini-boss e della macchia sono dichiarate in `game/sim/worlds/giove.h`
(regole) e in `game/view/draw_int.h` (aspetto): le fette ne cambiano il corpo, non il nome né gli
argomenti. Giove si apre battendo il messaggero alato (`maps_open[WORLD_GIOVE]`, lo stesso momento in
cui si sblocca Lesto): nel menu delle mappe non è più IN ARRIVO. Nelle prove dei menu il pianeta finto
ora è Saturno (`test_menus`: le sue mappe sono quelle della Terra con `mondo: saturno`). La partita in
rete resta al protocollo 1: START dice quanti eroi porta (6; una console della 0.10 ne legge 5 e lascia
Nembo a zero); le mappe diverse tra le due versioni le tiene già separate il numero delle mappe.

**`BossDef::ring`** (campo nuovo, comune): un boss che sta sopra il vuoto in mezzo alla sua arena. La sua
casella `B` e ogni casella entro `ring` metri devono essere vuoto `O` (una `B` con il vuoto sui quattro
lati è vuoto anche lei), e in ognuna delle 8 direzioni da `B` c'è terreno su cui si cammina entro
`LV_RING_NEAR` (6 m): l'anello di isole da dove i colpi di tutti gli eroi la raggiungono. Altrimenti
`level_parse` rifiuta l'arena ("nell'arena B va in mezzo al vuoto..." o "nell'arena serve l'anello di
terra attorno al vuoto..."). Gli altri boss hanno 0.

## Meccaniche comuni (finite, nei file comuni)

- **Le raffiche** (`game/sim/storm.cpp`: la tempesta di Marte corta e forte, senza la sabbia, con il suo
  stato `Game::gust*`, nella partita e nell'impronta solo quando non è zero; Marte non cambia):
  - calendario: una ogni `gust_every` secondi ±5 (la prima di una mappa, o di una zona rifatta, dopo la
    metà), con le chiamate al generatore della partita ognuna in un'istruzione a sé (quanto aspettare,
    da dove soffia: una delle 8 direzioni); riga `raffica: 30 4` o `raffica: no`, oppure lo stile (fasce
    30 4, aurore 25 4, ovale 35 4; macchia niente: la chiama il boss). Terra, Luna, Marte, Venere e
    Mercurio non ne hanno: niente generatore, niente impronta, partite identiche bit per bit;
  - l'annuncio (`GUST_WARN`, 2 s: `GUST_WARN_FRAMES`) sceglie la direzione e calcola il riparo, poi la
    raffica (`GUST_BLOW`, `gust_len`: 4 s di serie); nel registro "raffica: annunciata (mappa M, zona Z:
    il vento spinge verso X,Z per N fotogrammi, C caselle al riparo; fotogramma F)", "raffica: il vento
    soffia", "raffica: finita";
  - il vento spinge gli eroi fuori dal riparo `GUST_PUSH_K` (0,6) volte la loro corsa, nella sua
    direzione (`gust_push`, nel loro movimento: mai dentro un muro); controvento si avanza piano ma si
    avanza; nel vuoto si cade, ed è l'unica cosa che ci porta un eroe: per questo è annunciata e il
    riparo c'è;
  - riparo: fino a 3 caselle (`STORM_LEE`) dietro muri, rocce e quello che è alto almeno 1 m, dalla
    parte opposta al vento (`lee_cells`, lo stesso del riparo di Marte e dell'ombra di Mercurio);
  - chi non è spinto: **Nembo** (`pl_gustproof`), chi è al riparo, chi vola in una corrente o è lanciato
    in aria (`Player::tramp_t`), i mostri che camminano, i mini-boss e il boss; le **meduse**
    (`MonDef::windborne`) volano con il vento a `GUST_CARRY` m/s, mai sopra il vuoto (`gust_carries`,
    dentro `mon::move`);
  - `gust_call(g, frames)`: il boss la chiama quando vuole, anche dove la mappa dice `no`; con una
    raffica già annunciata o in corso la allunga (non si perde); a mappa vinta, o con il boss appena
    battuto (`boss_waits`), il vento cala e non ne arriva un'altra;
  - "ARRIVA UNA RAFFICA!" (piccola: "al riparo!") con `SND_GUST_RISE`; aspetta la fine di un messaggio
    grande e tiene lontani gli altri per la sua durata (`Game::msg_hold`, come la tempesta, la lava e il
    sole); nella raffica `SND_GUST_BLOW` ripetuto;
  - vista: le due frecce sul bordo dello schermo da dove soffia (lampeggiano durante l'annuncio); il
    riparo disegnato a terra uguale a quello che protegge (`View::gust_lee`, a blocchi come l'ombra del
    sole, sopra il terreno e sotto i segni rossi; il colore `StyleAir::lee`, con un ripiego sugli stili
    degli altri pianeti); le strisce del vento sopra le isole nella direzione della raffica, al tempo
    della partita (`push_gust`, `gust_look`);
  - i giocatori automatici, all'annuncio e nella raffica, vanno al riparo più vicino (un campo dei
    percorsi verso le caselle al riparo della zona, con le correnti come scorciatoie, rifatto quando il
    riparo cambia: `GameSession::gust_field`) e combattono da lì; senza riparo raggiungibile si mettono
    controvento lontano dal bordo; i segni a terra vengono prima; Nembo no.
- **Le correnti ascensionali** (`player.cpp`, `level.cpp`): chi entra in una casella `^` coi piedi sotto
  `DRAFT_TOP` (a piedi, in salto, scendendo da una piattaforma) vola lungo il suo arco fino all'arrivo in
  `DRAFT_FRAMES` (1 s), `DRAFT_PEAK` (2,6 m) più in alto delle due estremità (`draft_arc`, la stessa
  curva che la vista disegna con i puntini: quello che si vede è il volo); in volo niente lo colpisce e
  il vento non lo spinge (`Player::draft`, come il salto di Mochi: `leap_*`); atterra su terra sicura
  (`draft_landing`: il punto della mappa o, se lì c'è qualcosa che fa male o trattiene, il posto sicuro
  più vicino entro `DRAFT_NEAR`, mai un buco); la stessa corrente lo riprende solo dopo `DRAFT_CD`
  fotogrammi. Nel registro "giocatore G preso dalla corrente K: atterra a X Z (fotogramma F)" e
  `SND_UPDRAFT`. I mostri ci camminano sopra come sul terreno. `level_parse` controlla ogni riga
  `corrente:` (quante sono, dentro la griglia e la zona della corrente, su terreno `.` o `,` senza buchi
  nelle 8 caselle attorno, da 3 a 12 m, oltre il vuoto, con la strada del volo libera da muri, rocce,
  alberi, cancelli e bersagli): le correnti sono scorciatoie, a ogni casella si arriva anche a piedi.
  Vista: le nuvolette che salgono dalle caselle, l'arco segnato a puntini con una luce che lo percorre,
  l'anello dove si atterra (`push_drafts`). I giocatori automatici le usano quando accorciano la strada
  (il campo dei percorsi le conta come archi: `flow_build(..., drafts)`), e finiscono tutte le mappe
  anche senza.
- **Il vuoto delle nubi**: il burrone `O` di Marte e la crepa di Mercurio con l'aspetto delle nubi (il
  mare di nubi a strisce crema, ocra e ruggine in fondo al vuoto: `StyleAir::sea0..2`);
  `MapStyleDef::pit_guard` su tutti gli stili di Giove, così nessuna spinta di mostri o boss porta un eroe
  nel vuoto (`push_falls`, `boss_shove`: si ferma sul bordo); la raffica sì.
- **Chi nuota nelle nubi** (`MapStyleDef::pit_clouds`): il nuoto sotto la lava di Venere, generalizzato
  alle caselle del vuoto (`mon::swim_cell`, `lava_under`, `lava_nearest`, `lava_shore`, `swim_way`,
  `swim`): lì non si colpisce e non si tocca; si esce sulla terra di un'isola accanto, abbastanza dentro
  perché il corpo ci stia (`mon::swim_land`), prima di rimettere `Monster::under` a 0 (fuori dalle nubi,
  sopra il vuoto, chi cammina cade).
- **La carica lungo una corsia** (`mon::charge_*`): la corsia segnata prima (`MK_LANE`, lunga fin dove il
  corpo passa: il primo muro, un buco, il bordo della zona); il mostro la percorre veloce e chi trova
  (piedi sotto `top`) prende il danno una volta ed è spinto di lato, fuori dalla corsia, dalla parte dove
  stava (mai nel vuoto); finita contro un muro o il bordo del vuoto `CHARGE_WALL` (chi chiama lo stordisce).
- **Il fulmine che salta**: per un mostro (`mon::chain_plan`, `chain_fire`) dall'eroe più vicino entro la
  gittata al successivo entro il salto, mai due volte lo stesso; ogni tratto è segnato prima (`MK_LANE`)
  e colpisce solo chi ci sta ancora sopra quando i segni sono pieni (chi esce non è colpito); i lampi
  lungo i tratti (`SK_BOLT`). Per Nembo è un colpo come gli altri (sotto).
- **Il soffio in un settore** (`mon::sector_blow`): il ventaglio segnato prima (`MK_SWEEP` con
  un'apertura di `SWEEP_SPANS`), chi ci resta prende il danno ed è spinto indietro (mai nel vuoto).
- **L'occhio del boss** (`Boss::shut`): con l'occhio chiuso i colpi arrivano e si fermano sul boss (a
  differenza di `Boss::under`) ma si perdono nel vento: numeri grigi, nessun danno, niente carica dello
  speciale né aggro (`damage_boss`).
- **Nembo** (finito): vita 100, 4,8 m/s (`CHARS`); colpo: il fulmine sul mostro (o il boss, un bersaglio
  del compito, una cassa) più vicino entro 7 m nel ventaglio della mira (senza: dritto lungo la mira fino
  al primo muro), 14 al primo, poi salta sul più vicino entro 4 m dall'ultimo, mai due volte lo stesso,
  senza muri in mezzo, 10 a ognuno, 3 in tutto (`nembo_bolt`, `NEMBO_*`); speciale: la pioggia di
  fulmini in un cerchio di 3 m fino a 7 m davanti, sei fulmini in 1,2 s, 30 ciascuno a chi è dentro
  (anche chi vola; non chi è sotto terra o nelle nubi), anche al boss e ai bersagli; carte: al livello 3
  il fulmine salta su 4 mostri (CATENA LUNGA), al 6 il cerchio è il 40% più grande (GRANDE PIOGGIA), al 9 i
  fulmini della pioggia stordiscono 1 s (FULMINI STORDENTI); le carte PERFORANTE e RIMBALZO non gli sono
  proposte (il fulmine salta già, come la fiamma di Zolfo attraversa). Le raffiche non lo spingono.
  La sagoma chiusa della 0.6 diventa l'eroe vero (la nuvola di tempesta: sbuffi blu e grigi, gli occhi
  sotto le sopracciglia aggrottate, il lampo che crepita dentro, con le animazioni degli altri eroi:
  `build_nembo`, 1.464 triangoli) e il suo volto nei riquadri (`make_font.py`); si sblocca battendo la
  macchia (`hero_playable`); con Nembo chiuso i menu degli altri pianeti restano identici. Salvataggio:
  `esperienza.nembo` (quelli della 0.10 e di prima si leggono, Nembo a zero). I giocatori automatici lo
  usano e la pioggia la lanciano quando nel cerchio ci sono almeno 3 mostri o il boss colpibile.
  `PUPAZZI_PERSONAGGI=5...` lo mette in partita anche chiuso (prove).
- **Testi dei compiti**: "ABBATTETE I NIDI!" / "i nidi fanno nascere le meduse" / "NIDI %d/%d";
  "SCORTATE LA SONDA!", "LA SONDA È ARRIVATA!", "SONDA"; la caduta "G%d È CADUTO NEL VUOTO!" e nel
  registro "nel vuoto".
- **La luce di Giove** negli stili (`StyleAir`, `GIOVE_AIR` in `view/worlds/giove_styles.cpp`): il mare di
  nubi a strisce sotto le isole, il cielo; sulle Aurore il cielo scuro con le aurore verdi e azzurre
  (`aurora`); nell'arena il rosso dell'uragano.

## Segnaposto e chi li ha sostituiti

| fetta | cosa | com'è adesso |
|---|---|---|
| **G1** mostri e mini-boss | ariete, anguilla, medusa, balena; ariete del tuono, re delle anguille, balena del temporale | fatta. L'ariete a 4–9 m raspa (la corsia di 8 m segnata 0,8 s), carica a 9 m/s e spinge di lato 1,5 m; dopo un tocco si fa indietro e riprende la rincorsa (`RAM_BACK`); contro un muro o il bordo stordito 1 s. L'anguilla nuota nelle nubi, esce vicino al suo eroe per 2,5 s, la corsia di 9 m segnata 0,8 s, un fulmine alla volta sullo stesso eroe; da una sacca lontana esce e insegue a piedi. Le meduse pungono una alla volta e il vento le porta. La balena galleggia a 1,3 m, cerca la strada con la sua larghezza, soffia a 3–7,5 m (8 m, apertura 0,42, segnato 1 s; spinge 2 m). Soffi e cariche non partono se l'eroe non può uscirne a piedi (ponti, angoli, controvento). Ariete del tuono: due corsie segnate 0,8 s, poi la pestata (2,5 m, segnata 0,8 s, l'onda si salta); senza posto per la carica pesta. Re delle anguille: ogni volta un bordo diverso, il fulmine che salta (`king_fire`: 10 m, poi 7, segnate insieme 0,9 s), fuori 7 s. Balena del temporale: soffio largo (6 m), tuffo e uscita sotto un eroe (2 m, segnato 1 s, lancio su terra sicura) |
| **G2** la Grande Macchia Rossa | `giove::spot_*`, la riga del boss | fatta. Gira sopra il vuoto e si sposta piano (al più 1,2 m); il vortice tira entro 15 m a 0,7 m/s (1,2 nell'ultima fase), mai nel vuoto, non al riparo; l'occhio aperto 4 s ogni 8–8,8 (ultima fase 6 s ogni 11,3–12,5); braccia di tempesta (8,5 m, segnate 1,2 s, tre passi; tre braccia nell'ultima fase), fulmini (1,6 m, 1 s, il cerchio fuori centro verso la via d'uscita più corta), blocchi di ghiaccio (1,4 m). Non comincia una mossa mentre un eroe è in volo (al più 2,5 s di attesa) né durante la sua raffica. A 2/3 e a 1/3 carte, "si gonfia" e la raffica di 4 s. Battuta, tutto si calma |
| **G3** mappe e stili | `maps/giove*.txt`, stili | fatta: la descrizione di ogni mappa è nella sua intestazione. Riparo a meno di 7 m da ogni casella per le 8 direzioni; ponti di 3 caselle (4 dove passa l'ariete del tuono); niente vuoto nelle 7 righe davanti ai cancelli; nell'arena si gira attorno all'occhio fino a 9,5 m senza trovare il vuoto |
| **G4** suoni e testi | `engine/sounds/giove.cpp`, `lang/giove.txt` | fatta: i 16 effetti, le quattro musiche da 40 battute (Le Fasce fa lidio 108, Le Aurore sol diesis minore 76, L'Ovale Bianco si bemolle minore armonico 120, La Grande Macchia Rossa sol minore 160; 5,4–5,5 LU sotto gli effetti), i testi rivisti nelle 7 lingue (atlante 2048×2688, 2636 righe usate) |

Numeri (righe di `MONS`/`BOSSES`): ariete vita 90, danno 18 (3,4 m/s); anguilla 45/16 (3 m/s); medusa 12/5
(2,2 m/s); balena 360/22 (1,1 m/s). Mini-boss: ariete del tuono ×10 (900), re delle anguille ×22 (990),
balena del temporale ×3 (1080). Macchia 5000. Raffiche ogni 30 s su Le Fasce, 25 sulle Aurore, 35
sull'Ovale Bianco (±5), per 4 s.

Triangoli: geometria fissa 25.592 (Le Fasce), 25.251 (Le Aurore), 21.712 (L'Ovale Bianco), 20.030 (arena),
paesaggio lontano 7.498–8.269; ariete 954, anguilla 670–772, medusa 698, balena 806–838; ariete del tuono
1.138–1.192, re delle anguille 854–1.016, balena del temporale 990–1.158; la macchia 1.260–1.554; Nembo
1.464.

Durate con i giocatori automatici (20 partite per combinazione): Le Fasce 2,6–4,2 minuti da soli e 2,1–2,5
in 2 e in 4 (mini-boss 17–31 s), Le Aurore 2,7–3,4 e 2,5–2,8 (21–50 s), L'Ovale Bianco 2,7–3,6 e 2,3–2,5
(21–37 s); la macchia 1,8–2,2 minuti in 2 e in 4, 2,5–2,9 da soli.

Quello che è diverso da quanto chiesto, e perché: il nome dell'arena in portoghese è "A Mancha Vermelha"
(quello lungo non sta nella riga del menu delle mappe accanto a BOSS); nel menu delle mappe un nome che
non sta nella riga con il carattere di 17 si scrive con quello di 15 (`map_select.cpp`, `row_name_face`:
"La Grande Macchia Rossa"); il messaggio della sconfitta è "MACCHIA ROSSA SCONFITTA!" e quelli della
balena del temporale "LA BALENA DEL TEMPORALE!" e "BALENA DEL TEMPORALE VINTA!" (gli altri non stavano nei
600 pixel della fascia dei messaggi grandi in ogni lingua).

## File di ogni fetta (gli unici che toccava)

- **G1**: `src/game/sim/worlds/giove.cpp`, `src/game/view/worlds/giove.cpp`, `tests/test_giove_mostri.cpp`, le
  righe di Giove di `MONS` (`worlds/registry.cpp`) e di `MONSTER_LOOKS` (`view/worlds/looks.cpp`, con
  l'aspetto dei colpi dei mostri).
- **G2**: `src/game/sim/worlds/giove_macchia.cpp`, `src/game/view/worlds/giove_macchia.cpp` (con l'aspetto di
  `SK_ICE`), `tests/test_giove_boss.cpp`, la riga del boss di `BOSSES` e di `BOSS_LOOKS`, la riga dei
  blocchi di ghiaccio di `SHOT_LOOKS`.
- **G3**: `maps/giove1.txt`, `giove2.txt`, `giove3.txt`, `giove_boss.txt`, `maps/LEGGIMI.txt`,
  `src/game/view/worlds/giove_styles.cpp`, le righe di Giove di `MAP_STYLES`, `tests/test_maps.cpp`.
- **G4**: `src/engine/sounds/giove.cpp` (con la sua tabella `CAL`: `make test-audio`), `lang/giove.txt`
  (poi `tools/make_lang.py` e `tools/make_font.py`: si consegnano i tre file generati).
- `game/sim/worlds/giove.h`: G1 la sua parte (stati e mosse dei mostri e dei mini-boss, i loro tempi),
  G2 la sua (`MA_*`, i tempi della macchia e i campi di `Boss` che usa); nomi e argomenti delle funzioni
  restano.

Tutto il resto è comune e **fermo**: se una fetta ha bisogno di cambiare un file comune (un id in più,
un gancio nuovo), lo chiede e si fa con un commit a parte. Nembo, il fulmine (`SK_BOLT`, comune: lo
usano Nembo, le anguille e il boss) e i testi dei compiti, dell'eroe e delle sue carte (in
`lang/testi.txt`) sono del contratto.

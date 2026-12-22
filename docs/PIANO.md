# Piano fino alla 1.0

Approvato da Andrea il 5/12/2026 ("Va bene l'ordine", "Sì va bene", "Vai procedi"). Le decisioni sul
gioco stanno in `SPECIFICA.md`; qui c'è l'ordine dei lavori, come si lavora e a che punto si è.

## Versioni

| Versione | Contenuto | Stato |
|---|---|---|
| 0.6 | **Terra completa**, modello per gli altri pianeti: compiti nelle zone, mini-boss a fine mappa, livelli degli eroi (1–10, sbloccano carte), bonus anche dai mostri, menu dei 9 pianeti, eroi da sbloccare | fatta il 6/12 |
| 0.7 | **Luna**: gravità bassa. Pulci lunari, talpa dei crateri, sputasassi, golem di regolite. Boss: verme dei crateri | fatta il 7/12 |
| 0.8 | **Marte**: tempeste di sabbia che nascondono e spingono. Ragno delle dune, verme sputasabbia, diavoletti di polvere, rover impazzito. Boss: Fobos e Deimos | fatta il 7/12 |
| 0.9 | **Venere**: pozze d'acido e lava che bruciano. Salamandra di lava, sputacido, moscerini di zolfo, tartaruga vulcano. Boss: drago di lava | fatta l'8/12 |
| 0.10 | **Mercurio**: al sole ci si scotta, all'ombra no. Lucertola del sole, cristallo che spara un raggio, scintille, golem di ferro. Boss: il Messaggero alato. Eroe: Lesto | fatta il 9/12 |
| 0.11 | **Giove**: raffiche di vento, isole da cui si cade. Ariete di tempesta, anguilla dei fulmini, meduse del vento, balena delle nubi. Boss: la Grande Macchia Rossa. Eroe: Nembo | fatta il 22/12 |
| 0.12 | **Saturno**: blocchi di ghiaccio che si muovono. Pattinatore, fromboliere di ghiaccio, schegge degli anelli, colosso di ghiaccio. Boss: il Guardiano degli Anelli. Eroe: Anello | fatta il 22/12 |
| 0.13 | **Urano**: ghiaccio che fa scivolare. Lupo del gelo, pinguino lanciapalle, pipistrelli del gelo, tricheco di metano. Boss: lo yeti di metano. Eroe: Rotolo | fatta il 22/12 |
| 0.14 | **Nettuno**: correnti che trascinano. Squalo delle correnti, pesce lanterna, banco di piranha, granchio corazzato. Boss: il Kraken. Eroe: Marea | fatta il 22/12 |
| 0.15 | **Contro** 2 contro 2 come da specifica, posti vuoti al computer, un'arena per pianeta, anche in rete | fatta il 22/12 |
| 1.0 | finale dopo il Kraken, bilanciamento di tutto il gioco con le partite di Andrea, pulizia | |

Dopo la 1.0, da valutare: app per le console-controller, gioco via internet (amici non nella stessa
Wi-Fi).

Ogni pianeta: 3 mappe e l'arena del boss, le sue musiche, i testi nelle 7 lingue. Mostri ed elementi
sono proposte di Claude: Andrea li corregge dopo averli giocati (come sciacalli → scorpioni).

## Come si lavora

- Ramo di lavoro `lavoro` (uno solo, riusato); a versione finita va su `main` senza commit di unione.
- Andrea crea la release (da questa sessione tag e release sono bloccati):
  `gh release create vX.Y.Z -R AndreaMarangione/Pupazzi --target <commit> --title "Pupazzi X.Y.Z" --notes ""`
  oppure dalla pagina Releases di GitHub. Il resto lo fa la workflow.
- Non si aspetta la prova sulla console per passare alla versione dopo: quello che Andrea riporta
  entra nella versione in corso.
- Compilatore incrociato: `pip install ziglang==0.16.0` (con la 0.17 la build a 32 bit non passa il
  controllo di `memset`).

### Verifiche di ogni versione (tutte, sulla build finale)

1. `make dist`, `make`, build con clang: nessun avviso.
2. `make test`, `make test-audio`, `make test-gl`, `make test-net`, `make test-remote`.
3. `tools/verifica/stessa_partita.sh`: stessa partita su gcc, clang, PC, ARM32 e ARM64 (qemu).
4. `tools/verifica/rete_arm.sh`: gioco in rete tra x86 e ARM a 32 e 64 bit.
5. `tools/verifica/sanitizer.sh`: AddressSanitizer e UBSan su prove, menu, mappe, boss, rete.
6. `tools/verifica/campagna.sh`: campagna con 1, 2 e 4 giocatori automatici.
7. `tools/verifica/riferimento.sh`: immagini, sonoro e registri a confronto con la versione prima
   (cambia solo quello che deve cambiare).
8. `tools/verifica/console.sh`: lo script di avvio della console dentro la copia del firmware, con il
   RetroArch a 32 bit della console emulato (anche con i salvataggi delle versioni vecchie).
9. Schermate nuove guardate in tutte e 7 le lingue (`tools/verifica/foto.sh`).
10. Revisione indipendente del codice nuovo; difetti corretti con le loro prove.
11. Documenti: README, SPECIFICA, CHANGELOG, ARCHITETTURA, `docs/anteprima.png`, questo file; stato
    e specifica nel progetto di claude.ai.

## Progetto della 0.6

**Compiti nelle zone** (zona 2 delle tre mappe; l'arena no). Riga `compito N: ...` nella mappa.
- `abbatti` (Le Piramidi): obelischi maledetti (caselle `K`) da cui continuano a uscire mostri finché
  restano in piedi; zona libera quando sono giù tutti e non restano mostri.
- `resisti 60` (La Grande Muraglia): le ondate ricominciano finché il tempo non finisce; allo zero i
  mostri rimasti scappano.
- `scorta` (Chichén Itzá): il carro (`k`) avanza sul suo tracciato (`:`) solo con un eroe vicino e
  nessun mostro addosso; le ondate arrivano man mano che avanza; zona libera all'arrivo.

**Mini-boss** a fine mappa (riga `miniboss: ...`): finite le ondate dell'ultima zona arriva la
versione gigante di un mostro, con la barra in alto e una mossa in più. Piramidi: scorpione reale;
Muraglia: generale di terracotta; Chichén Itzá: scarabeo d'oro.

**Livelli degli eroi**: esperienza di squadra (mostri, mini-boss, boss, mappa finita, stelle) a
ogni eroe in partita, salvata nella partita (`esperienza.<eroe>`); livelli 1–10 (+4% vita e +3% danni
a livello, applicati all'inizio della mappa); ai livelli 3, 6 e 9 una carta personale dell'eroe. In
rete valgono i livelli di chi ha creato la partita.

**Bonus dai mostri**: ogni tanto un mostro sconfitto lascia un bonus (gli stessi delle casse).

**Menu dei pianeti**: in SCEGLI LA MAPPA ← → cambiano pianeta tra i nove; quelli non ancora nel gioco
dicono IN ARRIVO, quelli chiusi quale boss battere. **Eroi da sbloccare**: in CHI GIOCA? dopo i
quattro eroi compaiono, chiusi, Lesto, Nembo, Anello, Rotolo e Marea con il pianeta che li sblocca.

## Progetto della 0.7

### Prima: il registro dei pianeti (stesso gioco, verificato con `riferimento.sh` contro la 0.6.0)

Quattro lavori in parallelo, ognuno sui suoi file, tutti con immagini, sonoro e partite identici:
- **regole**: tabella dei mostri (parole per le mappe, pianeta, valori, funzioni), dei boss, dei
  pianeti (gravità) e degli stili; i mostri, i mini-boss e il gladiatore della Terra in
  `src/game/sim/worlds/terra.cpp`; i giocatori automatici ragionano sulle proprietà, non sul tipo;
- **aspetto delle mappe**: uno stile è una riga di tabella con colori e funzioni; quelli della Terra
  in `src/game/view/worlds/terra_styles.cpp`;
- **aspetto delle creature**: tabelle per mostri, boss e colpi; quelli della Terra in
  `src/game/view/worlds/terra.cpp`;
- **suoni, testi, caratteri**: suoni e musiche in `src/engine/sounds/<pianeta>.cpp`, testi in
  `lang/<pianeta>.txt`, atlante dei caratteri che cresce a passi di 64 righe.
Come si aggiunge un pianeta: `docs/pianeti/`.

Per ogni pianeta, prima un commit di "contratto" (identificativi, nomi, righe di tabella vuote, file
delle mappe, suoni e testi previsti), poi i lavori in parallelo a fette verticali: mostri e mini-boss
(regole, aspetto, prove); boss (regole, aspetto, prove); stili e mappe; musiche, suoni e traduzioni.

### Luna

**Gravità 0,4** (8,8 m/s² invece di 22). Il salto parte con la stessa spinta: arriva a 2,9 m e dura
1,6 s, cioè fino a 8 m in lungo. Muri, alberi, rocce e acqua restano invalicabili come sulla Terra;
si saltano muretti, casse, crepacci, mostri e onde d'urto. Tutto quello che viene lanciato (bolle di
lava, bombe, frecce, sassi) sale alla stessa altezza ma ci mette 1,6 volte il tempo: i segni a terra
durano di più. In aria si comanda come a terra.

**Crepacci** (caselle `O`, come il cenote): chi ci finisce sopra coi piedi a terra cade e perde una
vita; in volo si passano. Le mappe hanno sempre una strada a piedi: i crepacci sono scorciatoie e
rifugi (i mostri che camminano non li passano, le pulci sì).

**Mostri** (parole per le mappe tra parentesi):
- **pulce lunare** (`pulce`, `pulci`; lo sciame): piccola, avanza a balzi, passa crepacci e muretti.
  A meno di 2,5 m si acquatta un attimo e salta addosso al bersaglio: fa male dove atterra, si
  schiva spostandosi. Vita 16, danno 6.
- **talpa dei crateri** (`talpa`, `talpe`; l'agguato): viaggia sottoterra (un cumulo di polvere che
  corre, non si può colpire), segna il punto dove sbuca (cerchio di 1,1 m per 0,7 s) e salta fuori:
  chi è nel cerchio prende 18 e viene lanciato in alto. Resta fuori 2,5 s (stordita all'inizio, poi
  graffia chi ha accanto), poi si rituffa. Non passa sotto i crepacci. Vita 75.
- **sputasassi** (`sputasassi`; il lanciatore): tozzo, quasi fermo (indietreggia piano se ci si
  avvicina), da 7–10 m sputa tre sassi ad arco alto e lento, ognuno col suo segno (1 m di raggio).
  Vita 60, danno 14 a sasso.
- **golem di regolite** (`golem`; il grosso): lento, pesta a terra (0,8 s di preavviso, cerchio ai
  piedi) e parte un'onda ad anello che si allarga fino a 5 m: fa 22 a chi è a terra quando passa, si
  salta. Vita 300, danno 28 al contatto.

**Mini-boss**: **pulce regina** (gran balzo con il cerchio dove atterra e l'onda; chiama le pulci),
**talpa gigante** (sbuca con un cerchio più grande, scava di corsa lungo una corsia segnata; chiama
le talpe), **golem antico** (due onde di fila, lancia un macigno a chi sta lontano; chiama gli
sputasassi).

**Boss: il verme dei crateri**, arena *La tana del verme* con le sue tane (caselle `V`: crepacci
rotondi da cui esce). Ciclo: la tana trema e fuma (1 s), il verme esce (vulnerabile solo quando è
fuori) e attacca: raffiche di sassi ad arco (3, 5, 7 secondo la fase), oppure si abbatte lungo una
corsia segnata verso un eroe e resta a terra un momento (i colpi fanno di più). Poi si tuffa, insegue
un eroe sottoterra (il cumulo che corre) ed erutta sotto di lui (cerchio di 2 m, 0,6 s), resta fuori
due secondi e torna a una tana. A 2/3 e a 1/3 della vita ruggisce, chiama le pulci dalle tane, diventa
più veloce e si scelgono le carte, come col gladiatore.

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Mare della Tranquillità* (`luna1`, stile `tranquillita`): pianura grigia, la vecchia sonda e la
   bandiera, pochi crepacci. Pulci e sputasassi, poi i primi golem. Compito: **abbattere le antenne
   aliene**. Mini-boss: pulce regina.
2. *I crateri* (`luna2`, stile `crateri`): crepacci e crateri dappertutto, passerelle di roccia.
   Talpe, pulci, golem. Compito: **resistere 60 secondi**. Mini-boss: talpa gigante.
3. *Il lato nascosto* (`luna3`, stile `lato_nascosto`): buio, cristalli che fanno luce. Tutti e
   quattro i mostri. Compito: **scortare il rover**. Mini-boss: golem antico.
4. *La tana del verme* (`luna_boss`, stile `tana`): una conca rotonda con sei tane.

**Musiche**: una per mappa e quella del boss. **Sblocco**: la Luna si apre battendo il gladiatore
(c'è già dalla 0.6). Mostri, numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.8

Come la Luna: prima il contratto (identificativi, righe, meccaniche comuni finite, segnaposto
giocabili), poi quattro lavori in parallelo sui loro file (mostri e mini-boss; boss; mappe e stili;
musiche, effetti e testi), revisione indipendente, correzioni, verifiche.

### Marte

**Gravità come sulla Terra**: la novità di Marte è il vento.

**Tempeste di sabbia** (nelle tre mappe, non nell'arena). Ogni 35–45 secondi: per 3 secondi il cielo
si fa arancione, "ARRIVA LA TEMPESTA!" e una freccia al bordo dello schermo dice da dove soffierà;
poi per 8 secondi:
- il vento spinge eroi e mostri che camminano a 1,5 m/s nella sua direzione (gli eroi vanno a 4,7–5:
  controvento si avanza piano); al riparo di muri, rocce e blocchi alti (fino a 3 caselle sottovento)
  non spinge. I colpi volano dritti e i segni a terra si vedono sempre;
- la sabbia nasconde: dagli eroi si vede fino a circa 7 m (più in là i mostri non si vedono, come
  nell'erba alta) e i mostri non vedono gli eroi più lontani di così: vanno dove li hanno visti
  l'ultima volta;
- i burroni (caselle `O`): il vento ci spinge dentro chi resta fermo sul bordo.
I giocatori automatici camminano controvento e stanno lontani dai bordi dei burroni.

**Mostri** (parole per le mappe tra parentesi):
- **ragno delle dune** (`ragno`, `ragni`; il corridore): veloce, corre a zig-zag; a 3 m si ferma con
  le zampe davanti alzate e salta addosso lungo una corsia corta segnata. Dove atterra lascia una
  **ragnatela** (cerchio bianco di 1,2 m per 6 s): chi ci cammina va a metà velocità. Vita 60, danno 14.
- **verme sputasabbia** (`sputasabbia`; il tiratore): sotto la sabbia non si colpisce (il cumulo che si
  muove, come la talpa); esce a 6–7 m da un eroe, segna una corsia davanti a sé (0,6 s) e spara un
  getto di sabbia lungo 7 m che fa male e spinge indietro di 3 m; resta fuori 2 secondi e si rituffa.
  Vita 55, danno 16.
- **diavoletti di polvere** (`diavoletto`, `diavoletti`; lo sciame): piccoli mulinelli che volano sopra
  burroni e muretti girando attorno al bersaglio; al contatto fanno male e spingono di lato; nella
  tempesta vanno più veloci. Vita 14, danno 5.
- **rover impazzito** (`rover`; il grosso): lento; segna una corsia lunga e carica, travolgendo chi ci
  resta (come lo scudo del gladiatore); contro un muro resta stordito 2 secondi e prende più danni. Da
  vicino gira il trapano davanti a sé (settore segnato). Vita 300, danno 28.

**Mini-boss**: **grande diavolo di polvere** (un piccolo tornado: risucchia verso il centro chi è entro
4 m, con i sassi che gli girano attorno; chiama i diavoletti), **ragno gigante** (un gran salto che
lascia tre ragnatele a ventaglio; chiama i ragni), **rover corazzato** (due cariche di fila, il trapano
a giro intero; chiama gli sputasabbia).

**Boss: Fobos e Deimos**, nell'arena *Il Monte Olimpo* (la caldera in cima al vulcano). Una delle due lune è giù
nell'arena, l'altra in cielo; la vita è una sola (barra "FOBOS E DEIMOS").
- **Fobos** (grande, 1,5 m): rotola lungo una corsia segnata e rimbalza una volta sui muri; salta e
  ricade su un cerchio segnato (2,5 m, 1 s) con l'onda d'urto.
- **Deimos** (piccola, 0,9 m, veloce): tre scatti di fila lungo corsie corte segnate; gira su se
  stessa e spara un anello di schegge lente.
- Quella in cielo fa cadere meteoriti (sassi ad arco con il cerchio rosso) sugli eroi.
- **Cambio**: dopo due attacchi quella giù vola in cielo e l'altra cade su un cerchio segnato, con
  l'onda d'urto.
- A 2/3 e a 1/3 della vita: carte, eclissi (il cielo si scurisce, ruggito), più meteoriti, più
  veloci; dopo 1/3 il cambio dopo ogni attacco.

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Le Dune Rosse* (`marte1`, stile `dune`): dune e rocce scolpite dal vento, una vecchia sonda.
   Ragni e diavoletti. Compito: **abbattere i nidi dei ragni**. Mini-boss: grande diavolo di polvere.
2. *Valles Marineris* (`marte2`, stile `canyon`): il grande canyon a terrazze, burroni e ponti di
   roccia; arrivano gli sputasabbia. Compito: **resistere 60 secondi** (con una tempesta in mezzo).
   Mini-boss: ragno gigante.
3. *Il Polo Nord* (`marte3`, stile `polo`): ghiaccio bianco e rosa, crepe, le cupole di una base;
   tutti i mostri, arrivano i rover. Compito: **scortare la sonda** (un piccolo robot che cammina).
   Mini-boss: rover corazzato.
4. *Il Monte Olimpo* (`marte_boss`, stile `olimpo`): la caldera, il fondo del vulcano, pareti di
   lava scura, il cielo con le due lune ("La caldera del Monte Olimpo" non sta nel menu delle mappe).

**Meccaniche comuni del contratto**: la tempesta (stato nella partita e nell'impronta, riga della
mappa, spinta nel movimento di eroi e mostri, caselle al riparo calcolate all'inizio di ogni
tempesta, chi si vede e chi vede, annuncio e freccia nell'HUD, foschia nella vista); le ragnatele (un
segno a terra che rallenta); il risucchio verso un punto; il getto che spinge lungo una corsia; un
boss con due aspetti e due misure (`boss_r` del suo stato), la luna in cielo disegnata dalla vista e
i meteoriti (un colpo nuovo). **Musiche**: una per mappa e quella del boss. **Sblocco**: Marte si
apre battendo il verme. Mostri, numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.9

Come Marte: prima il contratto (identificativi, righe, meccaniche comuni finite, segnaposto
giocabili), poi quattro lavori in parallelo sui loro file (V1 mostri e mini-boss; V2 boss; V3 mappe e
stili; V4 musiche, effetti e testi), revisione indipendente, correzioni, verifiche.

### Venere

**Gravità come sulla Terra**: la novità di Venere è il terreno che brucia. Cielo giallo e denso, luce
calda.

**Lava, acido e crosta** (caselle nuove delle mappe):
- **lava** (`L`): fiumi e laghi arancioni che brillano. Ci si cammina, ma chi ha i piedi sulla lava
  brucia: 20 danni al secondo finché ci resta. In volo si passa senza bruciarsi (un salto copre circa
  3 m);
- **acido** (`A`): pozze verdi che fumano; chi ci cammina va a metà velocità e brucia piano (8 al
  secondo);
- **crosta** (`l`): roccia scura con le crepe, accanto alla lava; quando la lava sale è lava anche lei.
Le mappe hanno sempre una strada a piedi che non passa da lava, acido o crosta: sono scorciatoie che
costano vita. I mostri di Venere non si bruciano (la salamandra nella lava ci nuota); quelli degli
altri pianeti, nelle mappe personalizzate, le evitano come i crepacci. **Zolfo**, che è di Venere, su
lava, acido e crosta non si brucia (i colpi dei mostri sì). Chi brucia ha le fiammelle addosso e i
numeri dei danni arancioni. I giocatori automatici le evitano (Zolfo no).

**La lava sale** (nelle mappe che lo dicono; nell'arena la fa salire il drago). Ogni 30–40 secondi:
per 3 secondi le crepe della crosta si accendono, "LA LAVA SALE!" (piccola: "via dalla crosta che
brilla"); poi per 8 secondi la crosta è lava; poi in un secondo si raffredda. Riga della mappa
`piena: OGNI DURATA` o `piena: no`. I giocatori automatici escono dalla crosta all'annuncio e non ci
tornano finché dura.

**Pozze**: un cerchio a terra che per qualche secondo brucia chi ci ha i piedi: di lava (dalle bolle
della tartaruga e del drago, come la lava), d'acido (dalle gocce degli sputacido, come l'acido) e la
nuvoletta di zolfo dei moscerini (10 al secondo, brucia anche chi salta).

**Mostri** (parole per le mappe tra parentesi):
- **salamandra di lava** (`salamandra`, `salamandre`; il corridore): veloce (4,4 m/s). Nella lava
  nuota sotto la superficie (si vede solo la cresta, non si colpisce), va più veloce ed esce accanto a
  un eroe. A 2,5 m si ferma, gonfia la gola (il settore davanti segnato 0,5 s) e soffia una fiammata
  corta (3 m). Vita 55, danno 14.
- **sputacido** (`sputacido`; il tiratore): un bulbo carnoso che si sposta piano sulle radici; da 6–9 m
  sputa una goccia d'acido ad arco con il cerchio dove cade (1 m): chi è nel cerchio prende il danno e
  lì resta una pozza d'acido per 5 secondi. Vita 50, danno 12.
- **moscerini di zolfo** (`moscerino`, `moscerini`; lo sciame): volano a nugoli sopra lava, acido e
  muretti e pungono al contatto. Quando muoiono lasciano una nuvoletta gialla di zolfo (0,9 m, 1,2 s):
  meglio abbatterli da lontano. Vita 12, danno 5.
- **tartaruga vulcano** (`tartaruga`, `tartarughe`; il grosso): lentissima, con un vulcano sul guscio.
  Ogni tanto si pianta, il vulcano fuma (0,8 s) ed erutta tre bolle di lava ad arco verso gli eroi
  entro 10 m, ognuna col suo cerchio: dove cadono resta una pozza di lava per 3 secondi. Vita 320,
  danno 28 al contatto.

**Mini-boss**: **salamandra di fuoco** (soffio largo e lungo segnato; si tuffa nella lava o sotto
terra e riemerge sotto l'eroe che le ha fatto più male, cerchio di 2 m segnato 1 s; chiama le
salamandre a metà vita), **fiore d'acido** (il gigante degli sputacido: tre gocce a ventaglio; ogni
tre attacchi la pioggia acida, sette gocce segnate una per una attorno a un eroe; chiama i moscerini a
2/3 e a 1/3), **tartaruga montagna** (eruzione di cinque bolle; a 2/3 e a 1/3 si chiude nel guscio,
2 s senza danni, poi rotola lungo una corsia segnata travolgendo chi ci resta; chiama gli sputacido).

**Boss: il Drago di Lava**, nell'arena *Maat Mons* (la caldera del vulcano più alto di Venere: un lago
di lava con le isole di basalto e i ponti). Vita 4600 (barra "DRAGO DI LAVA").
- Sotto la lava non si colpisce: si vede la scia di bolle che si muove. Sceglie la riva vicino a un
  eroe: la lava ribolle (cerchio di 2,5 m segnato 1 s) ed esce, lanciando in aria chi c'è.
- Fuori (4–5 s, si colpisce) fa uno o due attacchi: **soffio di fuoco** (un settore lungo 8 m segnato
  1 s, poi la fiammata per 1,5 s), **colpo di coda** a chi gli sta dietro (il settore dietro segnato
  0,6 s, spinge via), **bolle di lava** ad arco sugli eroi lontani (pozze di lava per 3 s). Poi si
  rituffa.
- A 2/3 e a 1/3 della vita: carte, ruggito ("IL DRAGO SI INFURIA!"), la lava sale nell'arena (la
  crosta del bordo del lago per 8 s), più veloce.
- Nell'ultima fase anche il volo: si alza dal lago (l'ombra a terra), gira sopra l'arena e scende in
  picchiata su un cerchio segnato (1,2 s) con l'onda d'urto; poi resta a terra 2 secondi e prende il
  50% in più.

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Le Cupole* (`venere1`, stile `cupole`): pianura di basalto con le cupole di lava schiacciate,
   crepe che brillano, le prime pozze d'acido e un fiume di lava stretto. Salamandre e moscerini.
   Compito: **abbattere i camini di zolfo** (fanno uscire i moscerini). Mini-boss: salamandra di
   fuoco.
2. *Baltis Vallis* (`venere2`, stile `vallis`): il canale di lava più lungo del sistema solare, con i
   ponti di basalto e tanta crosta: qui la lava sale spesso. Arrivano gli sputacido. Compito:
   **resistere 60 secondi** (con una piena in mezzo). Mini-boss: fiore d'acido.
3. *Maxwell Montes* (`venere3`, stile `maxwell`): i monti più alti di Venere, rocce chiare con la
   "neve di metallo" che luccica sulle cime, laghi d'acido nelle valli. Tutti i mostri, arrivano le
   tartarughe. Compito: **scortare il pallone sonda** (un pallone con la gondola che galleggia lungo
   il tracciato). Mini-boss: tartaruga montagna.
4. *Maat Mons* (`venere_boss`, stile `maat`): l'arena del drago.

**Meccaniche comuni del contratto**: lava, acido e crosta (caselle, bruciatura degli eroi con
fiammelle e numeri, chi non si brucia, mostri che le evitano o le ignorano, giocatori automatici che
le evitano); la lava che sale (stato nella partita e nell'impronta, calendario, riga della mappa,
annuncio nell'HUD, crepe che si accendono nella vista, la crosta che diventa lava; il boss la fa
salire quando vuole); le pozze (lava, acido, zolfo: un segno a terra che brucia); mostri e boss che
nuotano nella lava (sotto, come le talpe della Luna, ma solo nella lava); il volo del boss con l'ombra
a terra; la luce di Venere. **Musiche**: una per mappa e quella del boss. **Sblocco**: Venere si apre
battendo Fobos e Deimos. Mostri, numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.10

Come Venere: prima il contratto (identificativi, righe, meccaniche comuni finite, segnaposto
giocabili), poi quattro lavori in parallelo sui loro file (M1 mostri e mini-boss; M2 boss; M3 mappe e
stili; M4 musiche, effetti e testi), revisione indipendente, correzioni, verifiche. **Lesto**, il primo
eroe da sbloccare, lo fa il contratto: tocca i file comuni (eroi, carte, salvataggi, rete, menu).
La Terra, la Luna, Marte e Venere restano identiche alla 0.9.0 (`riferimento.sh`); nei menu cambia
solo la scheda di Lesto quando è sbloccato.

### Mercurio

**Gravità come sulla Terra**: la novità di Mercurio è il sole. Cielo nero, il sole enorme e bianco,
luce dura con le ombre nette; roccia grigia piena di crateri.

**Il sole che scotta** (non nell'arena, dove lo chiama il boss). Ogni 35–45 secondi, per 3 secondi il
cielo si sbianca, "ARRIVA IL SOLE!" (piccola: "all'ombra!"), le frecce al bordo dello schermo dicono
da dove arriva la luce e a terra si disegnano le **ombre** di muri, rocce e blocchi alti; poi per 8
secondi la **vampata**: chi è al sole brucia (6 al secondo, anche in aria, per la via comune delle
bruciature di Venere: fiammelle, numeri arancioni, sfrigolio), chi è all'ombra no. L'ombra è il riparo
delle tempeste di Marte con la luce al posto del vento (fino a 3 caselle dietro l'ostacolo, dalla
parte opposta al sole; in ogni zona, per ognuna delle 8 direzioni, un'ombra entro 7 m: `test_maps`).
Se c'è già un messaggio grande l'annuncio aspetta. Riga della mappa `sole: OGNI DURATA` o `sole: no`.
**Lesto**, che è di Mercurio, al sole non si brucia; il sole non brucia i mostri. I giocatori
automatici all'annuncio vanno all'ombra più vicina e ci restano finché dura.

**Mostri** (parole per le mappe tra parentesi; le parole sono uniche fra tutti i pianeti):
- **lucertola del sole** (`lucertola`, `lucertole`; il corridore): corre a scatti, si ferma e
  riparte come le lucertole vere; a 3 m si ferma, la corsia corta della lingua si segna 0,5 s e la
  lingua frusta: danno e chi è preso viene tirato 1,2 m verso di lei (mai dentro un burrone o un
  ostacolo). Durante la vampata è più veloce. Vita 55, danno 12, 4,6 m/s.
- **cristallo** (`cristallo`, `cristalli`; il tiratore): scivola piano sul terreno, tiene 7–10 m; si
  carica e brilla (la corsia lunga 10 m segnata 0,8 s), poi il **raggio** per un istante lungo la
  corsia: i muri lo fermano. Durante la vampata si carica prima (il segno resta almeno di 0,5 s). Un
  raggio alla volta sullo stesso eroe. Vita 50, danno 16.
- **scintille** (`scintilla`, `scintille`; lo sciame): palline elettriche che volano dritte e
  rimbalzano sui muri come biglie, a ogni rimbalzo verso l'eroe più vicino; fanno male al contatto.
  Vita 10, danno 4.
- **golem di ferro** (`golem_ferro`; il grosso): lento e pesantissimo; a 2–8 m il **pugno a razzo**:
  la corsia segnata 0,7 s, il pugno vola e torna indietro lungo la stessa corsia (chi resta in mezzo
  lo prende due volte). Vita 300, danno 25 (al contatto la metà).

**Mini-boss**: **varano del sole** (lingua lunga che tira, corsia segnata 1 s; frustata di coda a giro
attorno a sé, cerchio segnato; chiama le lucertole a metà vita), **prisma** (il gigante dei cristalli:
tre raggi a ventaglio; ogni tre attacchi un raggio che gira piano, con il settore che spazzerà segnato
davanti; nella vampata cinque raggi; chiama le scintille a 2/3 e a 1/3), **golem rovente** (due pugni a
razzo di fila; poi si arroventa e dove pesta lascia pozze di ferro fuso, le pozze di lava di Venere,
per 3 s; chiama i golem di ferro a 2/3 e a 1/3).

**Boss: il Messaggero alato**, nell'arena *Caloris* (il grande bacino: creste ad anello e quattro
guglie di roccia che fanno ombra). Vita 4800 (barra "MESSAGGERO ALATO"). Un grande uccello di metallo
lucido con le ali a lame, velocissimo.
- Vola attorno all'arena (lassù non si colpisce, l'ombra a terra: `boss_fly` della 0.9) e si posa su
  una guglia: lì si colpisce per 4–5 s e fa due attacchi: **piume** (un ventaglio di cinque lame,
  ognuna sul suo raggio segnato), **picchiata** attraverso l'arena lungo una corsia segnata 1 s fino
  alla guglia di fronte (chi c'è è travolto e spinto di lato).
- A 2/3 e a 1/3 della vita: carte, "IL MESSAGGERO ACCELERA!", la vampata nell'arena per 8 s (all'ombra
  delle guglie), poi più veloce.
- Nell'ultima fase la picchiata lascia una **scia di luce** che brucia per 2 s lungo la corsia, e dopo
  due picchiate resta a terra stordito 2 s (prende il 50% in più).

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Le Rupi* (`mercurio1`, stile `rupi`): la pianura grigia piena di crateri, attraversata dalle lunghe
   scarpate a gradoni che fanno ombra. Lucertole e scintille. Compito: **abbattere le bobine** (tre
   bobine aliene che caricano le scintille). Mini-boss: varano del sole.
2. *Il Terminatore* (`mercurio2`, stile `terminatore`): la linea tra il giorno e la notte; il lato
   della notte è in ombra per sempre (blu e freddo), il lato del giorno brucia a ogni vampata, e qui
   arrivano spesso. Arrivano i cristalli. Compito: **resistere 60 secondi** (con una vampata in mezzo).
   Mini-boss: prisma.
3. *Le Cavità* (`mercurio3`, stile `cavita`): le buche chiare e luccicanti del fondo dei crateri.
   Tutti i mostri, arrivano i golem di ferro. Compito: **scortare la trivella** (un robot che va a
   cercare il ghiaccio nei crateri in ombra). Mini-boss: golem rovente.
4. *Caloris* (`mercurio_boss`, stile `caloris`): l'arena del Messaggero alato.

**Lesto** (eroe da sbloccare, battendo il Messaggero alato; la scheda chiusa della 0.6 si apre): goccia
d'argento vivo, il veloce. Vita 90, velocità 5,6 (gli altri 4,7–5,0). Colpo: raffica di 4 gocce dritte
e rapide, 8 ciascuna, gittata 7,5 m. Speciale: **scatto** di 6 m in avanti che attraversa i mostri (60
a ciascuno; durante lo scatto non lo colpisce niente). Carte di livello: 3 gocce che rimbalzano una
volta sui muri; 6 scatto più lungo (+50%); 9 lo scatto lascia una scia d'argento che rallenta i mostri.
I giocatori automatici lo usano come gli altri. Nei salvataggi il suo livello e la sua esperienza (i
salvataggi vecchi si leggono).

**Meccaniche comuni del contratto**: il sole che scotta (stato nella partita e nell'impronta solo
quando non è zero, calendario, riga della mappa, annuncio e frecce nell'HUD, ombre a terra nella vista,
bruciatura con la via di Venere, chi non brucia, giocatori automatici all'ombra; il boss lo chiama
quando vuole); il raggio (un colpo lungo una corsia segnata che i muri fermano); i rimbalzi sui muri
delle scintille; la lingua che tira (spinta verso il mostro, mai dentro burroni o ostacoli); Lesto
intero (eroe, colpi, aspetto, carte, salvataggi, rete, menu, giocatori automatici). **Musiche**: una
per mappa e quella del boss. **Sblocco**: Mercurio si apre battendo il drago di lava. Il pianeta finto
delle prove dei menu diventa Giove. Mostri, numeri e mappe sono proposte: Andrea le corregge dopo
averle giocate.

## Progetto della 0.11

Come Mercurio: prima il contratto (identificativi, righe, meccaniche comuni finite, segnaposto
giocabili, **Nembo finito**), poi quattro lavori in parallelo sui loro file (G1 mostri e mini-boss; G2
boss; G3 mappe e stili; G4 musiche, effetti e testi), revisione indipendente, correzioni, verifiche. La
Terra, la Luna, Marte, Venere e Mercurio restano identiche alla 0.10.0 (`riferimento.sh` contro
`rif_0100`); nei menu cambia solo la scheda di Nembo quando è sbloccato.

### Giove

**Isole sospese tra le nuvole**: la novità di Giove sono le isole. Ogni mappa è fatta di isole di
nuvola compatta e di roccia di ghiaccio sopra un mare di nubi a strisce (crema, ocra, ruggine); tra
un'isola e l'altra ponti stretti e **correnti ascensionali**. Fuori dalle isole c'è il vuoto delle nubi:
chi ci finisce coi piedi a terra cade e perde una vita (come i burroni di Marte e le crepe di Mercurio);
nessuna spinta di mostri o boss ci porta dentro (`pit_guard`, `push_falls` di Mercurio). Gravità come
sulla Terra.

**Le correnti ascensionali** (casella nuova): chi ci entra viene lanciato in un arco segnato fino al
punto d'arrivo su un'altra isola (la mappa dice dove), in volo per circa un secondo senza poter essere
colpito, e atterra sempre su terra sicura (il lancio di Venere, `toss_safe`). Le isole sono sempre
collegate anche a piedi: le correnti sono scorciatoie. I giocatori automatici le usano quando
accorciano la strada.

**Le raffiche** (non nell'arena, dove le chiama il boss). Ogni 25–35 secondi, per 2 secondi "ARRIVA
UNA RAFFICA!" (piccola: "al riparo!") e le frecce al bordo dello schermo dicono da dove soffierà; poi per
4 secondi il vento spinge forte gli eroi sottovento (controvento si avanza piano, mai fermi), verso il
vuoto se ci si lascia portare. Dietro muri, rocce e blocchi alti (fino a 3 caselle sottovento) si è al
riparo: in ogni zona, per ognuna delle 8 direzioni, un riparo entro 7 m (`test_maps`). È la tempesta di
Marte, corta e forte, senza la sabbia (stesso codice, `storm.cpp`, con i numeri dello stile). Le meduse
volano con il vento (non cadono mai); i mostri che camminano no. **Nembo**, che è di Giove, non è spinto
dalle raffiche. Riga della mappa `raffica: OGNI DURATA` o `raffica: no`. Se c'è già un messaggio grande
l'annuncio aspetta. I giocatori automatici all'annuncio vanno al riparo più vicino o si mettono
controvento lontano dal bordo.

**Mostri** (parole per le mappe tra parentesi; le parole sono uniche fra tutti i pianeti):
- **ariete di tempesta** (`ariete`, `arieti`; il caricatore): cammina deciso; a 4–9 m raspa con lo
  zoccolo (la corsia lunga 8 m segnata 0,8 s), poi la **carica** lungo la corsia a 9 m/s: chi è preso
  prende il danno ed è spinto di lato 1,5 m (mai nel vuoto). Contro un muro resta stordito 1 s. Vita 90,
  danno 18, 3,4 m/s.
- **anguilla dei fulmini** (`anguilla`, `anguille`; il tiratore): nuota nelle nubi attorno alle isole
  (lì non si colpisce, come la salamandra sotto la lava), sale al bordo di un'isola vicino a un eroe
  per 2,5 s: la corsia del **fulmine** lunga 9 m segnata 0,8 s, poi il fulmine (i muri lo fermano); poi
  torna sotto. Un fulmine alla volta sullo stesso eroe. Vita 45, danno 16.
- **meduse del vento** (`medusa`, `meduse`; lo sciame): fluttuano piano verso l'eroe più vicino, le
  raffiche le portano; pungono toccando, una alla volta sullo stesso eroe. Vita 12, danno 5.
- **balena delle nubi** (`balena`, `balene`; il grosso): enorme e lenta, galleggia sopra le isole e
  sul vuoto; a 3–8 m il **soffio**: il ventaglio davanti segnato 1 s, poi chi c'è prende il danno ed è
  spinto indietro 2 m (mai nel vuoto). Vita 360, danno 22 (al contatto la metà).

**Mini-boss**: **ariete del tuono** (due cariche di fila su due corsie segnate; alla fine della
seconda pesta a terra, un cerchio di 2,5 m segnato attorno a sé; chiama gli arieti a metà vita), **re
delle anguille** (esce dalle nubi a turno su tre bordi; il fulmine che salta: la corsia fino all'eroe
più vicino e da lì fino al secondo, segnate insieme; chiama le meduse a 2/3 e a 1/3), **balena del
temporale** (il soffio largo; si tuffa nelle nubi e riemerge sotto un eroe sul cerchio segnato 1 s,
come il drago dal lago; chiama le meduse a 2/3 e a 1/3).

**Boss: la Grande Macchia Rossa**, nell'arena *La Grande Macchia Rossa* (un anello di isole attorno
all'occhio dell'uragano, sul vuoto rosso che gira). Vita 5000 (barra "GRANDE MACCHIA ROSSA").
Un uragano vivo, rosso e arancione, con l'occhio calmo in mezzo.
- Sta nel mezzo dell'arena sopra il vuoto e gira piano lungo l'anello; il suo **vortice** tira sempre
  gli eroi verso di lei, piano (controvento si esce); nell'ultima fase tira di più.
- I colpi passano solo quando **l'occhio è aperto**: ogni 8–10 s si apre per 4 s (si vede e si sente);
  chiuso, i colpi si perdono nel vento (numeri grigi).
- Attacchi: le **braccia di tempesta** (due settori che girano attorno a lei, segnati prima, che
  colpiscono e spingono lungo il giro, mai nel vuoto); i **fulmini** (cerchi segnati 1 s sotto gli
  eroi); i **detriti** (blocchi di ghiaccio lanciati ad arco sui cerchi segnati).
- A 2/3 e a 1/3 della vita: carte, "LA MACCHIA ROSSA SI GONFIA!", una raffica nell'arena per 4 s (al
  riparo dietro le rocce delle isole), poi più veloce.
- Nell'ultima fase l'occhio si apre più di rado ma più a lungo, e le braccia sono tre.
- Battuta: "Nembo si unisce a voi!" (prima di "MAPPA COMPLETATA!", `BossDef::done_wait` della 0.10) e
  l'uragano si calma.

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Le Fasce* (`giove1`, stile `fasce`): isole larghe di nuvola compatta color crema e ocra, ponti e le
   prime correnti ascensionali. Arieti e meduse. Compito: **abbattere i nidi delle meduse** (tre nidi
   che le fanno nascere). Mini-boss: ariete del tuono.
2. *Le Aurore* (`giove2`, stile `aurore`): il polo, isole più piccole sotto il cielo scuro con le
   aurore verdi e azzurre, raffiche più spesso. Arrivano le anguille. Compito: **resistere 60 secondi**
   (con una raffica in mezzo). Mini-boss: re delle anguille.
3. *L'Ovale Bianco* (`giove3`, stile `ovale`): isole attorno a una tempesta bianca, molte correnti.
   Tutti i mostri, arrivano le balene. Compito: **scortare la sonda** (una sonda che scende nelle nubi,
   lungo i binari sui ponti). Mini-boss: balena del temporale.
4. *La Grande Macchia Rossa* (`giove_boss`, stile `macchia`): l'arena dell'uragano.

**Nembo** (eroe da sbloccare, battendo la Grande Macchia Rossa; la scheda chiusa della 0.6 si apre):
una nuvola di tempesta, il mago dei danni ad area. Vita 100, velocità 4,8. Colpo: un **fulmine** sul
mostro più vicino entro 7 m che salta su altri 2 entro 4 m l'uno dall'altro (14 al primo, 10 ai due
dopo). Speciale: **pioggia di fulmini** in un cerchio di 3 m fino a 7 m davanti (sei fulmini in 1,2 s,
30 ciascuno a chi è dentro). Carte di livello: 3 il fulmine salta su 4 mostri; 6 il cerchio più grande
(+40%); 9 i fulmini della pioggia stordiscono 1 s. Le raffiche non lo spingono. I giocatori automatici
lo usano come gli altri. Nei salvataggi il suo livello e la sua esperienza (i salvataggi vecchi si
leggono).

**Meccaniche comuni del contratto**: le raffiche (la tempesta di Marte corta e forte, senza sabbia:
stato nella partita e nell'impronta solo quando non è zero, calendario, riga della mappa, annuncio e
frecce nell'HUD, riparo, chi non è spinto, giocatori automatici al riparo; il boss le chiama quando
vuole); le correnti ascensionali (casella, punto d'arrivo dalla mappa, il lancio di Venere, i giocatori
automatici); il vuoto delle nubi (il burrone con l'aspetto delle nubi, `pit_guard` sugli stili di
Giove); chi nuota nelle nubi (il nuoto sotto la lava di Venere); la carica lungo una corsia; il fulmine
che salta da uno all'altro (Nembo e il re delle anguille); l'occhio del boss che si apre e si chiude
(colpi che passano solo con l'occhio aperto); Nembo intero (eroe, colpi, aspetto, carte, salvataggi,
rete, menu, giocatori automatici). **Musiche**: una per mappa e quella del boss. **Sblocco**: Giove si
apre battendo il Messaggero alato. Il pianeta finto delle prove dei menu diventa Saturno. Mostri,
numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.12

Fatta in un lavoro solo, senza fette: le meccaniche comuni (i blocchi, il boomerang, Anello), poi mostri,
boss, mappe, stili, musiche e testi, prove, taratura, verifiche. Gli altri pianeti restano identici alla
0.11.0 (`riferimento.sh` contro `rif_0110`); nei menu cambia solo la scheda di Anello quando è sbloccato. I
dettagli di quello che c'è sono in `docs/pianeti/saturno.md`.

### Saturno

**I blocchi degli anelli**: la novità di Saturno. Grandi blocchi di ghiaccio (2 × 2 m, alti 1 m come le
casse) scivolano avanti e indietro lungo un solco segnato a terra. Fermi 3 secondi a ogni capo; un secondo
prima di partire tremano, si sentono e il solco si accende nel verso in cui andranno; poi corrono a 3 m/s
fino all'altro capo.
- Chi ci sta davanti è spinto via, senza danno, mai in un buco e mai schiacciato: se dietro c'è un muro il
  blocco si ferma finché c'è qualcuno in mezzo.
- Ci si sale saltando, come sulle casse: chi è sopra viaggia con il blocco.
- Fermano i colpi e i raggi, degli eroi e dei mostri: sono un riparo che si sposta.
- I mostri che camminano sono spinti anche loro, e un blocco in corsa fa loro 20 danni (una volta per
  corsa): conviene attirarceli davanti.
- Mappa: riga `blocco: X1 Z1 X2 Z2` (colonna e riga dell'angolo a nord-ovest del blocco ai due capi, sulla
  stessa riga o colonna, da 4 a 12 caselle; al più 8 per mappa). Il gioco controlla che la striscia sia
  tutta terreno libero, a 3 caselle da ogni buco, lontana da partenze, uscite dei mostri, cancelli, compiti e
  capsula, e che togliendola la zona resti tutta collegata: un blocco non chiude mai una strada.
- Mostri e giocatori automatici passano attorno alla striscia; chi ci si trova dentro ne esce dal lato più
  vicino.

Gravità come sulla Terra. Fuori dalle mappe lo spazio nero con gli anelli; il vuoto tra i pezzi degli
anelli è quello di Giove (`O`, con l'aspetto dello spazio: `pit_guard`).

**Mostri** (parole per le mappe tra parentesi):
- **pattinatore** (`pattinatore`, `pattinatori`; il veloce): gira largo attorno all'eroe pattinando; a 3–8 m
  si abbassa e segna la **passata**: una corsia di 9 m che, se trova un muro o un blocco, **rimbalza** una
  volta (segnato anche il secondo tratto, 0,8 s; i rimbalzi di Mercurio), poi la percorre a 11 m/s. Chi ci
  resta prende il danno. Vita 60, danno 15, 4 m/s.
- **fromboliere di ghiaccio** (`fromboliere`, `frombolieri`; il tiratore): da 5–11 m lancia un sasso di
  ghiaccio ad arco sul cerchio segnato sotto l'eroe (1,2 m, 1 s); cadendo il sasso **si spezza in tre** e
  i pezzi cadono 2 m più in là, su tre cerchi piccoli segnati anche loro prima. Tira sopra i muri e i
  blocchi; se lo si avvicina arretra. Vita 42, danno 14, 2,8 m/s.
- **schegge degli anelli** (`scheggia`, `schegge`; lo sciame): volano in cerchio attorno all'eroe a 2,5 m,
  come un piccolo anello; una alla volta si fermano, brillano 0,6 secondi e si lanciano dritte
  attraverso il cerchio (corsia corta segnata). Vita 11, danno 5, 3,4 m/s.
- **colosso di ghiaccio** (`colosso`, `colossi`; il grosso): lento; a meno di 3 m alza le braccia (cerchio di
  2,2 m davanti a sé, 0,9 s) e pesta: dal colpo parte una **crepa di spuntoni** lunga 6,5 m, segnata insieme
  al cerchio, che arriva mezzo secondo dopo. Sconfitto **si spezza in tre schegge**. Vita 340, danno 22,
  1,2 m/s.

**Mini-boss**: **re dei pattinatori** (tre passate di fila, ognuna segnata, poi si
ferma stanco 1,5 s: è il momento di colpirlo; chi sta dove nessuna passata arriva se lo trova addosso, che
gira su se stesso su un cerchio segnato; chiama i pattinatori a metà vita), **gran fromboliere**
(cinque sassi uno dopo l'altro lungo una fila di cerchi che insegue l'eroe, poi scivola via dagli
eroi; chiama le schegge a 2/3 e a 1/3), **colosso di Cassini** (la pestata con tre crepe a
ventaglio; a metà vita si toglie il guscio: più veloce, più fragile; chiama le schegge a 2/3 e a 1/3).

**Boss: il Guardiano degli Anelli**, nell'arena *La Divisione di Cassini*. Vita 6600. Un gigante di
ghiaccio e oro, seduto nello spazio in mezzo all'arena, con **il suo anello di otto blocchi** che gli gira
attorno.
- **L'anello lo protegge**: i blocchi girano piano e fermano i colpi; si spara nei varchi, che si vedono
  arrivare. I colpi sui blocchi li rompono (90 di vita l'uno) e metà di quelli che passano va a un blocco; con due
  blocchi rimasti l'anello cede e il Guardiano resta
  **scoperto** e stordito per 5 secondi (danni ×1,5), poi richiama i blocchi.
- Attacchi, tutti segnati prima: **il lancio dell'anello** (un blocco va e torna lungo una corsia di 12 m:
  l'andata e il ritorno, come il boomerang di Anello); **le onde** (due anelli che si allargano da lui, uno
  dopo l'altro: si saltano); **la pioggia di blocchi** (cerchi segnati sotto gli eroi).
- A 2/3 e a 1/3 della vita: carte, "IL GUARDIANO MUOVE I BLOCCHI!" e i blocchi dell'arena cominciano a
  scivolare (due, poi quattro).
- Nell'ultima fase l'anello gira più veloce e il lancio è doppio.
- Battuto: i blocchi cadono piano, "Anello si unisce a voi!" prima di "MAPPA COMPLETATA!".

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Gli Anelli* (`saturno1`, stile `anelli`): pezzi larghi di anello, ghiaccio crema e grigio-azzurro,
   sopra lo spazio, con Saturno enorme all'orizzonte; i primi blocchi, lenti da capire. Pattinatori e
   schegge. Compito: **abbattere i magneti** che tengono insieme gli anelli e fanno nascere le schegge.
   Mini-boss: re dei pattinatori.
2. *Encelado* (`saturno2`, stile `encelado`): la luna bianca, distese di ghiaccio con le crepe azzurre e i
   geyser lontani; molti blocchi in file parallele. Arrivano i frombolieri. Compito: **resistere 60 secondi**
   tra i blocchi che si muovono. Mini-boss: gran fromboliere.
3. *L'Esagono* (`saturno3`, stile `esagono`): la tempesta a sei lati del polo nord, nubi oro e blu, muri a
   prismi, il vuoto a esagoni, cinque blocchi. Tutti i mostri, arrivano i colossi. Compito: **scortare la slitta**
   lungo i binari. Mini-boss: colosso di Cassini.
4. *La Divisione di Cassini* (`saturno_boss`, stile `cassini`): l'arena, un disco di ghiaccio nel varco
   scuro tra due anelli.

**Anello** (eroe da sbloccare, battendo il Guardiano; la scheda chiusa della 0.6 si apre): folletto degli
anelli di ghiaccio, il lanciatore. Vita 95, velocità 5,0. Colpo: un **anello boomerang** che va fino a 7 m
e torna, e colpisce ogni mostro all'andata e al ritorno (13 l'una; un muro lo fa tornare prima). Speciale:
**gli anelli gli girano attorno** per 5 secondi (raggio 1,8 m): 20 danni ogni mezzo secondo a chi li tocca, e
fermano i colpi dei mostri. Carte di livello: 3 l'anello è più largo (+50%) e va il 30% più lontano; 6 ne lancia due a
ventaglio; 9 chi è colpito rallenta del 40% per 2 secondi. I blocchi in corsa non lo spingono: ci sale sopra
con un passo.

**Meccaniche comuni del contratto**: i blocchi (`sim/slide.cpp`: stato nel `Level` e nell'impronta solo
quando ci sono, riga `blocco:`, collisioni di chi cammina, vola, dei colpi dritti e ad arco e dei raggi,
spinta, chi viaggia sopra, danno ai mostri, giocatori automatici, solco e annuncio nella vista); la passata
che rimbalza anche sui blocchi; il colpo ad arco che si spezza; la crepa di spuntoni lungo una corsia che
arriva dopo; il boomerang (di Anello e del Guardiano); l'anello di blocchi attorno a un boss che ferma i
colpi; Anello intero (eroe, colpi, aspetto, carte, salvataggi, rete, menu, giocatori automatici).
**Musiche**: una per mappa e quella del boss. **Sblocco**: Saturno si apre battendo la Grande Macchia Rossa.
Il pianeta finto delle prove dei menu diventa Urano. Mostri, numeri e mappe sono proposte: Andrea le
corregge dopo averle giocate.

## Progetto della 0.13

Fatta come la 0.12, in un lavoro solo: prima le meccaniche comuni (il ghiaccio che fa scivolare, il gelo che
blocca, Rotolo), poi mostri, boss, mappe, stili, musiche e testi, prove, taratura, verifiche. Gli altri
pianeti restano identici alla 0.12.0 (`riferimento.sh` contro `rif_0120`); nei menu cambia solo la scheda di
Rotolo quando è sbloccato. I dettagli di quello che c'è sono in `docs/pianeti/urano.md`.

### Urano

**Il ghiaccio liscio**: la novità di Urano. Lastre azzurre e lucide su cui si scivola: si parte piano, ci si
ferma due metri più in là, e una spinta porta lontano. Fuori dalle lastre si cammina come sempre.
- Vale per gli eroi con i piedi a terra (in salto si comanda come sempre: saltare fa cambiare strada); contro
  un muro lo scivolone finisce lì. Rotolo non scivola mai.
- I mostri di Urano hanno gli artigli e ci camminano bene, ma **se li si spinge scivolano via**, e chi
  finisce contro un muro ci **sbatte**: 25 danni e un secondo di stordimento. Conviene colpirli lì.
- Mappa: caselle `i`, terreno per tutto il resto, ad almeno due caselle da ogni buco: scivolando ci si ferma
  prima. Il gioco lo controlla quando legge la mappa.
- Certi colpi gelano il terreno per qualche secondo: chiazze di ghiaccio liscio (`POOL_ICE`), stesse regole.

**Il gelo che blocca**: il soffio dello yeti e di chi fa come lui chiude un eroe in un blocco di ghiaccio per 3
secondi: fermo, non prende danno da nessuno. Si esce prima **premendo il salto tante volte** oppure
**perché un compagno rompe il ghiaccio** colpendolo: il gioco di squadra di Urano. Dopo, un secondo e mezzo in
cui non lo si può gelare di nuovo.

Gravità come sulla Terra. Il cielo è verde acqua, con Urano coricato su un fianco e i suoi anelli sottili in
verticale. I buchi sono le gole di ghiaccio (`O`, `pit_guard`).

**Mostri** (parole per le mappe tra parentesi):
- **lupo del gelo** (`lupo`, `lupi`; il veloce): caccia in branco. Ogni lupo prende un lato diverso attorno
  all'eroe, a 4 m, poi uno alla volta si abbassa e segna il **balzo**: una corsia di 5,6 m (0,57 s). Quando un
  lupo ha almeno due compagni vicini **ulula** (0,8 s): il branco corre il 30% di più per 5 secondi; colpirlo
  mentre ulula lo zittisce. Vita 58, danno 14, 4,2 m/s.
- **pinguino lanciapalle** (`pinguino`, `pinguini`; il tiratore): da 5–10 m tira tre palle di neve ad arco, una
  dietro l'altra, sui cerchi segnati (0,95 m): chi è preso rallenta per un secondo e mezzo. Se lo si avvicina
  si butta sulla pancia e **scivola via** 5 m. Vita 44, danno 9 a palla, 2,6 m/s.
- **pipistrelli del gelo** (`pipistrello`, `pipistrelli`; lo sciame): ondeggiano davanti all'eroe come una tenda; uno alla
  volta plana sull'eroe lungo una corsia segnata, morde, e **risale** fuori tiro per un secondo e mezzo. Vita
  10, danno 5, 3,6 m/s.
- **tricheco di metano** (`tricheco`, `trichechi`; il grosso): lento; a meno di 2,8 m pianta le zanne (cerchio
  di 2 m, 0,9 s). Da 4–10 m si butta sulla pancia e **scivola** lungo una corsia segnata di 10 m, lasciando una
  striscia di ghiaccio liscio; se finisce contro un muro resta **stordito** 2 secondi e prende danni ×1,5.
  Vita 350, danno 22, 1,3 m/s.

**Mini-boss**: **il capobranco** (tre balzi di fila, poi riprende fiato 1,5 s; ulula a due terzi e a
un terzo della vita: arrivano i lupi), **il re pinguino** (la palla di neve gigante che rotola lungo una corsia di 14 m e
cresce, poi una raffica di cinque palle; scivola via se lo si avvicina; chiama i pipistrelli a 2/3 e a 1/3),
**il gran tricheco** (la scivolata che rimbalza due volte; stordito solo se l'ultimo tratto finisce contro un
muro; la zannata con l'onda da saltare; chiama i pinguini a metà vita).

**Boss: lo yeti di metano**, nell'arena *La Rupe di Verona*, la parete più alta del sistema solare. Vita 7600.
- **La valanga**: si appallottola, segna due corsie (la seconda è il rimbalzo) e rotola lasciando ghiaccio
  liscio. Nell'arena ci sono quattro **pilastri di ghiaccio**: se un tratto finisce contro un pilastro lo
  yeti resta **stordito** 3,7 secondi (danni ×1,5). Farlo rotolare contro i pilastri è il trucco. I pilastri
  restano in piedi: sono anche il riparo dal soffio.
- **Il soffio di metano**: un settore di 7 m (1,1 s di annuncio) che non fa danno ma **gela**.
- **Il pestone**: salta sul cerchio segnato (2,4 m) e fa partire un'onda da saltare; il terreno sotto resta
  gelato.
- **Le palle di neve**: a chi sta lontano, tre alla volta, ad arco.
- A 2/3 e a 1/3 della vita: carte, "LO YETI GELA TUTTO!": ulula, grandi chiazze di ghiaccio liscio in mezzo
  all'arena per 20 secondi. Nell'ultima fase la valanga rimbalza due volte.
- Battuto: "Rotolo si unisce a voi!" prima di "MAPPA COMPLETATA!".

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Ariel* (`urano1`, stile `ariel`): le valli della luna più chiara, i fondi lisci come piste, la prima lastra
   larga e senza pericoli. Lupi e pipistrelli. Compito: **abbattere le tane** di ghiaccio da cui escono i pipistrelli. Mini-boss:
   capobranco.
2. *Titania* (`urano2`, stile `titania`): ghiaccio sporco, rosa e grigio, un grande canyon da passare sui
   ponti. Arrivano i pinguini. Compito: **resistere 60 secondi** sui due lati del canyon. Mini-boss: re pinguino.
3. *Miranda* (`urano3`, stile `miranda`): la luna rotta e ricucita, scaglioni e solchi, buio e aurore verdi.
   Tutti i mostri, arrivano i trichechi. Compito: **scortare la sonda** (la prima arrivata qui, a gennaio 1986).
   Mini-boss: gran tricheco.
4. *La Rupe di Verona* (`urano_boss`, stile `verona`): l'arena in cima alla rupe, con i quattro pilastri.

**Rotolo** (eroe da sbloccare, battendo lo yeti; la scheda chiusa della 0.6 si apre): una palla di ghiaccio, il
picchiatore. Vita 125, velocità 4,7; non scivola. Colpo: un **pezzo di ghiaccio** (24, 5 m) che dove
finisce **si frantuma** in tre schegge (8 l'una) addosso a chi sta dietro. Speciale: la **valanga**: rotola
per 3 secondi a 8 m/s, guidato dalla leva, travolge i mostri (45 ogni mezzo secondo a ognuno, spinti via),
prende metà dei danni e non può essere gelato; sul ghiaccio liscio va il 25% più forte. Carte: 3 SCHEGGE FITTE (si frantumano in
cinque), 6 VALANGA LUNGA (+1,5 secondi), 9 VALANGA GELATA (chi è travolto resta stordito un secondo).

**Meccaniche comuni del contratto**: il ghiaccio (`Level::ice`, `on_ice`, chiazze, mostri spinti che sbattono,
giocatori automatici), il gelo (`Player::iced`, i compagni che lo rompono, HUD e aspetto), il colpo che si
frantuma, la valanga di Rotolo; Rotolo intero. **Musiche**:
una per mappa e quella del boss. **Sblocco**: Urano si apre battendo il Guardiano. Il pianeta finto delle prove
dei menu diventa Nettuno. Mostri, numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.14

Fatta come la 0.13, in un lavoro solo: prima le meccaniche comuni (le correnti che trascinano, la presa dei
tentacoli, Marea), poi mostri, boss, mappe, stili, musiche e testi, prove, taratura, verifiche. Gli altri
pianeti restano identici alla 0.13.0 (`riferimento.sh` contro `rif_0130`); nei menu cambia solo la scheda di
Marea quando è sbloccata. I dettagli di quello che c'è sono in `docs/pianeti/nettuno.md`.

### Nettuno

**Le correnti marine**: la novità di Nettuno, l'ultimo pianeta. Strisce di fondale dove l'acqua corre, con le
frecce chiare che scorrono nel suo verso: chi ci sta coi piedi a terra è **trascinato** a 2,4 m/s. Controcorrente
si va piano, a favore si vola; saltando non si è trascinati.
- Vale per gli eroi e per i mostri che camminano (e per quelli degli altri pianeti); i colpi no. Gli squali le
  usano: a favore di corrente vanno il doppio.
- **La corrente gira**: ogni 30 secondi (riga `marea: OGNI`) un annuncio di 2 secondi, le frecce si fermano e
  lampeggiano, poi tutte le correnti della mappa corrono al contrario.
- Mappa: caselle `>` verso est, `<` verso ovest, `u` verso nord, `d` verso sud: terreno per tutto il resto, ad
  almeno due caselle da ogni buco: nessuna corrente porta in un buco. Il gioco lo controlla.

Si gioca sul fondo del mare, con la gravità della Terra: bolle che salgono, alghe che ondeggiano, la luce che
trema sul fondo. I buchi sono le fosse degli abissi (`O`, `pit_guard`).

**Mostri** (parole per le mappe tra parentesi):
- **squalo delle correnti** (`squalo`, `squali`; il corridore): gira attorno al suo eroe a 4,5 m con la pinna
  fuori dalla sabbia; poi segna un cerchio (1,3 m, quasi un secondo) e **salta** a mordere, da 7 m al massimo; dopo il
  salto resta spiaggiato 0,8 s. Vita 64, danno 16, 4,4 m/s.
- **pesce lanterna** (`lanterna`, `lanterne`; il tiratore; nuota a mezz'aria): da 5–10 m lancia due **lumi** ad
  arco, uno sotto l'eroe e uno dove sta andando: restano accesi un secondo sul loro cerchio (1,4 m), poi
  scoppiano. Se lo si avvicina spegne la lampada e guizza via. Vita 46, danno 14, 2,8 m/s.
- **piranha** (`piranha`; lo sciame): un **banco** solo, stretto; il primo pronto fa da capo e segna una corsia di 7
  m, poi il banco intero la attraversa: ogni morso è piccolo (5), al più tre a testa per passata. Vita 11, danno 5, 3,8 m/s.
- **granchio corazzato** (`granchio`, `granchi`; il grosso): tiene la chela verso il suo eroe: **da davanti** i
  colpi fanno un terzo; di lato e da dietro tutto. Cammina di lato, pesta la chela (cerchio di 2 m, 0,9 s) e
  la chela resta **piantata** un secondo e mezzo: allora si colpisce da ogni parte. Da 4–8 m parte di lato lungo
  una corsia di 7 m. Vita 340, danno 22, 1,4 m/s.

**Mini-boss**: **lo squalo martello** (tre salti di fila, poi spiaggiato 1,5 s; chiama gli squali a 2/3 e a 1/3),
**la gran lanterna** (cinque lumi in fila o un anello di lumi attorno a sé, con un varco; chiama i piranha),
**il granchio reale** (tre pestate, sinistra, destra e tutte e due con l'onda da saltare; a metà vita perde
la corazza: più veloce, e i colpi passano da ogni parte; chiama i piranha).

**Boss: il Kraken**, nell'arena *L'Abisso*: sta nella fossa in mezzo (le regole della `B` nel vuoto, come la
macchia e il Guardiano). Vita 8200.
- **I tentacoli**: quattro (poi cinque, poi sei) escono sull'orlo della fossa, ognuno con la sua vita. Finché ce
  n'è uno in piedi la testa sta sotto e non si colpisce; ogni tentacolo abbattuto toglie vita anche a lui.
- Ogni tentacolo ha i suoi colpi, uno alla volta (due nell'ultima fase): la **frustata** lungo una corsia di 9 m; la
  **spazzata**, un settore di 5,5 m; la **presa**: un cerchio sotto l'eroe (1,2 m, 1 s): chi ci resta è afferrato e
  sollevato, perde vita piano, e si libera premendo il salto tante volte o quando un compagno colpisce il
  tentacolo. Mai due eroi afferrati insieme, mai chi gioca da solo. La vita dei tentacoli dipende da quanti
  giocano (da soli la metà).
- Abbattuti i tentacoli la testa **emerge** stordita per 7 secondi: ogni colpo fa il 50% in più. Poi si
  immerge, e i tentacoli tornano.
- **L'inchiostro**: macchie nere che rallentano, sui cerchi segnati.
- A 2/3 e a 1/3 della vita: carte, "IL KRAKEN SMUOVE IL MARE!": l'anello di correnti dell'arena comincia a girare
  attorno alla fossa, e ogni 15 secondi circa gira al contrario.
- Battuto: "Marea si unisce a voi!" prima di "MAPPA COMPLETATA!".

**Mappe** (3 zone ciascuna, compito nella zona 2, mini-boss alla fine):
1. *Il Mare di Diamanti* (`nettuno1`, stile `diamanti`): su Nettuno piovono diamanti: il fondale blu chiaro
   coperto di gemme, coralli bianchi. Le prime correnti, dritte e larghe. Squali e piranha. Compito: **abbattere
   i coralli** da cui escono i piranha. Mini-boss: squalo martello.
2. *Tritone* (`nettuno2`, stile `tritone`): la luna che gira al contrario, il terreno a scorza di melone, i
   geyser d'azoto neri. Arrivano le lanterne. Compito: **resistere 60 secondi** tra due correnti opposte.
   Mini-boss: gran lanterna.
3. *La Macchia Scura* (`nettuno3`, stile `macchia_scura`): il fondo più buio, alghe e funghi che fanno luce. Tutti
   i mostri, arrivano i granchi. Compito: **scortare il batiscafo**. Mini-boss: granchio reale.
4. *L'Abisso* (`nettuno_boss`, stile `abisso`): l'arena attorno alla fossa, con l'anello di correnti.

**Marea** (eroe da sbloccare, battendo il Kraken; l'ultima scheda chiusa della 0.6 si apre): una creatura del mare
con il tridente, la **curatrice**. Vita 100, velocità 4,9. Colpo: tre **bolle** (10 l'una, 7 m), lente e larghe:
ai mostri fanno danno, un compagno che ne tocca una guarisce di 4. Speciale: l'**onda**: un cerchio che si allarga
fino a 5 m, spinge via i mostri (40 danni) e guarisce lei e i compagni di 35. Le correnti la portano solo se
vuole (a favore sì, contro no). Carte: 3 BOLLE GRANDI (più larghe, guariscono di 6), 6 ONDA ALTA (fino a 7 m), 9
ACQUA CHIARA (dove è nata l'onda resta per 5 secondi una pozza che guarisce).

**Meccaniche comuni del contratto**: le correnti (`Level::flow`, il verso che gira, i mostri e i giocatori
automatici che ne tengono conto), la presa (`Player::held`, sulle regole del gelo), i tentacoli come mostri piantati
(`MO_TENTACOLO`: mira, colpi, speciali e giocatori automatici li vedono come gli altri), le bolle che guariscono,
la pozza che guarisce; Marea intera. **Musiche**: una per mappa e quella del Kraken. **Sblocco**: Nettuno si apre
battendo lo yeti. Dopo il Kraken il viaggio è finito: per ora "MAPPA COMPLETATA!" e il giro dopo; il finale vero è
della 1.0. Mostri, numeri e mappe sono proposte: Andrea le corregge dopo averle giocate.

## Progetto della 0.15

**Contro**, 2 contro 2 (regole nella specifica, capitolo 2: due minuti, chi cade rientra dopo 3 secondi, vince chi
elimina di più, in parità si va avanti fino alla prima eliminazione; un'arena per pianeta tutta nello schermo; i posti
vuoti al computer; tutti alla pari). La campagna resta identica alla 0.14.0 (`riferimento.sh` contro `rif_0140`).

**Come entra nel gioco senza rifare i colpi.** Ogni eroe in campo ha un suo doppio tra i mostri (`MO_RIVALE`, posti
0–3 di `Game::mo`, fuori da `MO_NTYPES`): sta dove sta lui, non si disegna e non fa niente da solo. Quando si muove un
eroe, un suo colpo o una sua bomba (`duel_view`), sono visibili solo i doppi degli avversari: mira, colpi, speciali,
esplosioni e giocatori automatici li trovano come trovano i mostri, e quello che prende il doppio lo prende l'eroe
(`duel_hit`). I compagni non si colpiscono mai. Rallentare e gelare rallenta l'eroe; stordire anche (nessuno perde i
comandi); le spinte spingono di meno.

**Regole che la specifica non dice** (proposte: Andrea le corregge dopo averle giocate):
- Conto alla rovescia di 3 secondi, fermi al proprio posto; poi "VIA!".
- Danni tra eroi al 62%, e per ogni eroe un fattore suo (`DUEL_HERO_K`: Nembo la metà, Anello e Rotolo quasi una
  volta e mezza), tarati con 360 partite tra computer: ognuno vince tra il 40 e il 60% delle sue. Niente livelli, niente carte, niente
  esperienza né stelle: non si salva niente.
- Chi rientra è intoccabile 2 secondi, o finché non colpisce. Vita e colpi pieni; la carica dello speciale resta.
- Chi cade in un buco o brucia da solo vale un'eliminazione per gli altri.
- Le casse danno i bonus di sempre; talismani e bombe rispuntano.
- Tutte le nove arene sono aperte; gli eroi sono quelli già sbloccati, anche per il computer.
- Novità dei pianeti: ogni arena ha la sua (gravità, lava, sole, blocchi, ghiaccio, correnti...), in piccolo.

**Schermate**: COME SI GIOCA? → CONTRO → SCEGLI L'ARENA (il riquadro dei pianeti, una mappa ciascuno) → CHI GIOCA?
con le squadre (su e giù cambiano squadra; i posti che restano sono del computer) → partita (in alto il punteggio e
il tempo; gli anelli sotto gli eroi rossi o blu) → fine partita (chi ha vinto, eliminazioni, danni, cadute; A la
rivincita, B un'altra arena). In rete uguale: i menu e il computer stanno nella partita, identici su ogni console.

**Arene** (`contro_<pianeta>.txt`, riga `contro: si`; 21 x 15 caselle dentro i muri (25 x 17 era troppo piccolo a vedersi), speculari da ovest a est; 1 e 2 la base dei
rossi a ovest, 3 e 4 quella dei blu a est): nomi di lune e di luoghi veri dei pianeti.

## Da sistemare più avanti

- Telecamera e HUD: la telecamera tiene le barre degli eroi sotto il bordo dello schermo, ma negli
  angoli a nord di una zona gli eroi possono finire sotto le tessere in alto a sinistra (visto sul
  Mare della Tranquillità, attorno all'antenna sul promontorio). Da correggere nella vista, con il
  riferimento che cambia solo dove serve.
- Bilanciamento (1.0): saltando di continuo si prendono meno colpi a terra (anche sulla Terra).
- Giocatori automatici (`bot.cpp`, solo per le prove): nella fuga da corsie e settori serve un'isteresi
  sul lato scelto (con un ostacolo a 1,6 m cambiano lato a ogni fotogramma e restano nella corsia); nella
  ricerca del talismano `heal_t` si azzera appena il talismano passa i 14 m; sulla Valles Marineris uno
  da solo, a zona 2 libera, a volte resta fermo per sempre tra una roccia o un albero e l'orlo dei
  burroni (righe 36 e 41 della mappa: 12 partite su 120 con 30 semi per eroe, mai in quelle delle prove
  di serie); contro un mini-boss nascosto dietro un muro o una roccia (ramo `BOT_ELITE`) girano attorno e
  non sparano (proposta di V1: se la linea dal petto al bersaglio è chiusa da più di mezzo secondo, si va
  verso il bersaglio come fa già `at_target` quando non lo vede); un cerchio rosso centrato proprio su
  di loro (`d < 1e-3`) non lo guardano e ci restano dentro (proposta di V2: uscire comunque, verso il
  largo; intanto il drago mette i suoi cerchi 0,3 m fuori centro); su Baltis Vallis, se le pozze d'acido
  coprono tutta la riva accanto al fiume, per uscirne possono ancora passare per la lava (al più 93
  fotogrammi di fila sul caldo in 144 partite). Cambia gli scenari dei giocatori automatici del
  riferimento: da fare con un riferimento nuovo.
- Spinte dei colpi: l'onda della Luna (`WAVE_KNOCK`, al più 0,56 m) non guarda dove finisce l'eroe e
  può spingerlo in un crepaccio. Su Venere dalla revisione della 0.9 nessuna spinta porta sul terreno che
  brucia (`push_burns`, una volta sola per tutte nel movimento dell'eroe e in `task_nudge_player`):
  fare lo stesso con i buchi (crepacci, burroni, cenote) cambia la Luna, da sistemare con un riferimento
  nuovo. Su Mercurio dalla 0.10 nessuna spinta porta in una crepa (`push_falls`, `MapStyleDef::pit_guard`).
- Spinte del corpo dei boss (`boss_push`, `player.cpp`: il corpo sposta fuori di sé chi ci finisce dentro):
  non hanno la protezione delle altre spinte, né dai buchi né dal terreno che brucia (il drago di Venere può
  spingere un eroe nella lava). Dalla 0.10 su Mercurio sì (`boss_shove`, con `pit_guard` dello stile: verso
  una crepa la spinta si ferma); alla 1.0 per tutti i pianeti (anche con `push_burns`), con un riferimento
  nuovo.
- Messaggi (tutti i pianeti, dalla 0.5): quando cade il boss "... SCONFITTO!" viene coperto nello stesso
  fotogramma da "MAPPA COMPLETATA!" (in `game.cpp` il controllo di fine mappa viene dopo l'aggiornamento
  del boss). Risolto sul messaggero di Mercurio (0.10): `BossDef::done_wait` fotogrammi (150) tra la
  sconfitta e "MAPPA COMPLETATA!", con la mappa già vinta e il sole che tramonta; per i boss degli altri
  pianeti `done_wait` è 0 (come prima). Alla 1.0 esteso a tutti (un `done_wait` per ogni boss, quanto basta
  per leggere il messaggio e vedere la caduta di `BossLook::dead_frames`) con un riferimento nuovo (cambiano
  le immagini degli scenari con una mappa intera). I mini-boss aspettano già (`MB_DONE_FRAMES`).
- Telecamera e boss in volo: la telecamera tiene nel riquadro l'ombra del boss, non il corpo in alto. Dalla
  0.10 per il messaggero il riquadro arriva a nord dell'ombra mentre vola (`BossLook::air_north`); il drago
  di Venere vola anche lui (nell'ultima fase): alla 1.0 anche per lui, con un riferimento nuovo.
- GitHub Actions: `actions/checkout@v4`, `setup-python@v5`, `upload-artifact@v4` usano Node.js 20,
  deprecato (oggi GitHub li fa girare con Node 24 e lo segnala): passare alle versioni nuove.

- Telecamera dopo un taglio (0.10): dopo un taglio o una mossa veloce la telecamera ritarda, e per
  qualche fotogramma il messaggero in volo può uscire dal quadro (sulla console 126 volte su 135 resta
  dentro); con gli eroi molto distanti resta vicino al bordo alto, sotto la barra.
- Bilanciamento (1.0): da soli le mappe di Mercurio durano fino a 4,5 minuti (Venere fino a 3,2) e i
  mini-boss fino a 46 secondi (Venere fino a 36); in 2 e in 4 il messaggero dura 1,7-2,1 minuti (il
  drago 0,9-1,5). Se servono più corte, si alleggeriscono le ondate delle zone (soprattutto Le Cavità).
- Il raggio che gira del Prisma (0.10) usa l'ampiezza del soffio di Venere (0,85), l'unica che il suo
  segno sa disegnare: per un'altra serve una riga nuova nella tabella comune dei segni.
- Il balzo di Mochi (tutti i pianeti, dalla 0.5): atterrando teneva la velocità di prima e scivolava di
  qualche decimo di metro, anche dentro un buco. Dalla 0.11 su Giove si ferma dove atterra
  (`MapStyleDef::pit_clouds`); alla 1.0 per tutti, con un riferimento nuovo.
- Giocatori automatici (0.11, solo nelle prove): sull'Ovale Bianco, contro la Balena del temporale, a volte
  restano dietro un masso (al peggio 53 secondi di mini-boss in 4); nella vampata e nelle raffiche
  combattono dal riparo, e lo scontro si allunga.

## Diario

- 5/12/2026: piano approvato. Verifiche automatiche rimesse nel repository (`tools/verifica/`) e
  provate sulla 0.5.6: stessa partita identica su gcc, clang, PC, ARM32 e ARM64 (8 scenari);
  riferimento della 0.5.6 registrato; copia del firmware rifatta dall'immagine della MOD (base
  3.9.9, `RG35XXPRO-V1.0.5-BASE-20260522`, dalle release di cbepx-me) e script di avvio provato nel
  RetroArch a 32 bit emulato. 0.6 avviata: tre lavori in parallelo (compiti e mini-boss; livelli,
  carte di livello e bonus; menu dei pianeti ed eroi chiusi).
- 6/12/2026: 0.6.0 fatta. I tre lavori uniti (tre correzioni nate dall'unione: una prova da adeguare,
  il livello di un suono da rimisurare, un controllo delle prove di rete); revisione indipendente
  (nessun difetto grave, 3 medi e 4 piccoli, corretti con le prove); verifiche complete sulla build
  finale. Da ricordare per la 0.7: l'atlante dei caratteri è a 2009 righe su 2048 (i testi dei
  prossimi pianeti lo faranno raddoppiare: controllare memoria e tempi); `MAX_MAPS` è 16 (ne servono
  36); il limite d'uso della sessione ferma i lavori paralleli ogni poche ore (salvare sempre con un
  commit locale e riprendere con un messaggio all'agente); un comando in background dura al massimo
  due ore (`tutto.sh` si riprende da un passo); agli script di verifica vanno bene anche cartelle
  relative.
- 6/12/2026: registro dei pianeti fatto (quattro lavori in parallelo: regole, aspetto delle mappe,
  aspetto delle creature, suoni/testi/caratteri; unione con due nomi uguali da separare). Verificato
  sull'unione: nessun avviso con gcc, clang e zig; tutte le prove; confronto con la 0.6.0 identico in
  tutti i 14 scenari (impronte, immagini software e GPU, sonoro, registri, salvataggi); stessa partita
  identica con gcc, clang, PC, ARM32 e ARM64. Le prove di rete con la macchina carica vanno date con
  `TEMPO=60` (una volta la terza prova ha visto finire prima la seconda console). Atlante dei caratteri:
  con 60 testi a pianeta si arriva a circa 3.800 righe su 4.096 alla fine: gli aloni dei titoli sono
  dove risparmiare se serve. Avviato il contratto della Luna.
- 6/12/2026: contratto della Luna fatto e unito (identificativi, righe, gravità 8,8 con i tiri a
  parabola che salgono alla stessa altezza, mostri e boss sotto terra, onda d'urto da saltare, tane
  `V`, crepacci asciutti, riga d'inizio del pianeta, scorta e bersagli per stile, segnaposto giocabili
  da capo a fine; Terra identica a prima). Partite le quattro fette: mostri e mini-boss, verme, mappe
  e stili, musiche/effetti/testi (`docs/pianeti/luna.md`). Il golem resta largo come il guerriero
  (0,48 m), se no il golem antico non passa dai passaggi di due caselle.
- 6–7/12/2026: 0.7.0 fatta. Le quattro fette della Luna unite (tre si sono fermate al limite d'uso:
  unite dai loro commit); revisione indipendente: nessun difetto grave, 3 medi (la corsa della Talpa
  Gigante non partiva mai, il graffio inevitabile dopo un lancio in aria, le crepe a terra con il danno
  legato al gladiatore) e 3 piccoli, corretti con le prove da un lavoro a parte; in più le antenne non
  chiamano più i golem (un giocatore automatico da solo non finiva il Mare della Tranquillità).
  Verifiche complete sulla build finale (README, "Stato delle verifiche"): il sanitizer ora fa girare
  tutte le prove del Makefile e ha trovato un intero che traboccava sommando danni assurdi (solo nelle
  prove), corretto con la partita identica. Riferimento della 0.7.0 in `build/verifica/rif_070` (la
  Terra identica alla 0.6.0 tranne il numero della versione nei menu): è la base per Marte. Da ora
  `tutto.sh` va ripreso da `sanitizer` quando la macchina è carica (2 ore non bastano).
- 7/12/2026: contratto di Marte fatto (identificativi, righe, tempeste di sabbia con il riparo
  sottovento, la vista corta e la foschia, ragnatele, risucchio, colpo lungo una corsia, il danno vero
  di un mostro, boss a due corpi con le meteoriti, segnaposto giocabili da capo a fine; la Terra e la
  Luna identiche alla 0.7.0 in tutti gli scenari, immagini e sonoro compresi). Partono le quattro fette
  M1–M4 (`docs/pianeti/marte.md`). L'arena si chiama *Il Monte Olimpo*: "La Caldera del Monte Olimpo"
  non sta nella riga di un'arena del menu delle mappe. Nel menu il pianeta finto delle prove ora è
  Venere.
- 7/12/2026: 0.8.0 fatta. Le quattro fette di Marte unite (tre fermate dal limite d'uso e riprese con
  un messaggio); revisione indipendente: nessun difetto grave, 2 medi (il getto dello sputasabbia con
  il vento in coda e il risucchio del Diavolo di Polvere sopra un burrone portavano dentro un eroe
  fermo) e 5 piccoli (nella ragnatela nessuno sfuggiva al risucchio, il Ragno Gigante battuto in
  14–18 s, l'annuncio della tempesta copriva gli altri messaggi grandi, un mostro che scappa non era
  spinto dal vento, documenti e la parola del registro per chi cade), più il Diavolo di Polvere che nel
  vento andava a 5,9 m/s e la sabbia disegnata che correva in pausa: corretti con le prove da un
  lavoro a parte (la tempesta ora aspetta che finisca un messaggio grande; il registro dice cenote,
  crepaccio o burrone). Verifiche complete sulla build finale (README, "Stato delle verifiche").
  Riferimento della 0.8.0 in `build/verifica/rif_080` (la Terra e la Luna identiche alla 0.7.0 tranne
  il numero della versione nei menu): è la base per Venere. Visto e lasciato: sulla Valles Marineris
  un giocatore automatico da solo a volte resta fermo per sempre (vedi "Da sistemare più avanti").
- 7/12/2026: contratto di Venere fatto (identificativi, righe, lava, acido e crosta che bruciano con chi
  non brucia, la lava che sale, pozze, nuoto nella lava, il boss che vola, l'aria gialla di Venere,
  giocatori automatici che girano attorno al terreno che brucia, segnaposto giocabili da capo a fine e
  battuti dai giocatori automatici in 1, 2 e 4; la Terra, la Luna e Marte identiche alla 0.8.0 in tutti
  gli scenari). Partono le quattro fette V1–V4 (`docs/pianeti/venere.md`). Le mappe segnaposto stanno
  sotto i 18 mila triangoli: `test_maps` per Venere chiede da 10 mila finché V3 non le rifà. Nel menu il
  pianeta finto delle prove ora è Mercurio.
- 8/12/2026: 0.9.0 fatta. Le quattro fette di Venere unite; dopo l'unione il drago rifatto sull'arena
  vera di V3 (il lancio con il volo vero, le bolle solo su archi che scendono nel loro cerchio, i cerchi
  sotto un eroe 0,3 m fuori centro), le ombre scure sul basalto, le pozze che bruciano fin dove si
  vedono. Revisione indipendente: nessun difetto grave, 2 medi (il tuffo della salamandra di fuoco
  lanciava sulla crosta o nella lava; la seconda piena chiesta dal drago si perdeva o durava un
  fotogramma) e 3 piccoli ("LA LAVA SALE!" coperto da un altro messaggio grande in 94 piene su 512; i
  giocatori automatici fermi in una pozza contro un muro; la rotolata della Tartaruga montagna spingeva
  di 1,33 m, anche nella lava), più il drago in volo tra la telecamera e gli eroi e un'arena fatta a mano
  con l'acido come sola riva accettata: corretti con le prove da un lavoro a parte (nessuna spinta sul
  terreno che brucia, `push_burns`; dove atterra chi è lanciato, `venere_lancio.cpp`; i messaggi grandi
  aspettano la fine dell'annuncio, `Game::msg_hold`; l'arena con una casella a più di 9 m dalla riva è
  rifiutata, `BossDef::shore`). Le correzioni facevano saltare nella lava i giocatori automatici fermi
  sulla riva: corretto anche questo (`hot_ahead`, `burns_between`). Verifiche complete sulla build
  finale (README, "Stato delle verifiche"). Riferimento della 0.9.0 in `build/verifica/rif_090` (la
  Terra, la Luna e Marte identiche alla 0.8.0 tranne il numero della versione nei menu): è la base per
  Mercurio. Visto e lasciato: su Baltis Vallis i giocatori automatici possono ancora passare per la lava
  per uscire dalle pozze d'acido sulla riva (vedi "Da sistemare più avanti").
- 8/12/2026: contratto di Mercurio fatto (`docs/pianeti/mercurio.md`): identificativi, righe, il sole che
  brucia e la sua ombra (`sun.cpp`, l'ombra perenne `n`), raggio, rimbalzi, lingua che tira, pugno a razzo,
  piume, ferro fuso, spinte mai in una crepa, le guglie dell'arena; Lesto finito (si apre battendo il
  messaggero); segnaposto di mostri, messaggero, mappe, stili, suoni e testi per le fette M1-M4; il pianeta
  finto delle prove ora e' Giove. Terra, Luna, Marte e Venere identiche alla 0.9.0 (riferimento rif_090).
- 9/12/2026: 0.10.0 fatta. Le quattro fette di Mercurio in parallelo, unite sulle mappe vere di M3 (la
  picchiata del messaggero a 2 m senza la spinta del corpo, le scintille che escono dalle tasche, il golem
  rovente che non chiude chi è da solo). Le richieste delle fette nei file comuni, solo su Mercurio, da un
  lavoro a parte: il messaggio del messaggero sconfitto, con "Lesto si unisce a voi!", si legge prima di
  "MAPPA COMPLETATA!" e il sole tramonta (`BossDef::done_wait`); la scia di luce (`POOL_LIGHT`); il corpo
  del boss che non spinge in una crepa (`boss_shove`, con `pit_guard`); la telecamera sul messaggero in
  volo (`BossLook::air_north`); l'ombra fredda sulle `n`; le guglie controllate da `level_parse`; il pugno
  che salta chi è lanciato. Revisione indipendente: 1 difetto grave (il messaggero sceglieva dove posarsi
  al sole leggendo caselle non inizializzate: scelte diverse tra gcc e clang, e a volte sull'ombra), 2
  medi (lo scatto di Lesto non partiva da terrazze e blocchi e la carica andava persa; il ventaglio del
  prisma e le piume colpivano oltre il segno quando una cassa si rompeva) e 5 piccoli (i giocatori
  automatici con un campo dell'ombra vecchio, le scintille che pungevano tutte insieme, l'ombra
  disegnata diversa da quella che protegge, il sole su stili di altri pianeti senza ombra né cielo,
  l'ombra del sole mai tagliata fuori quadro): corretti con le prove da un altro lavoro a parte; in più i
  giocatori automatici con Lesto non premono lo scatto a vuoto (`dash_row` fino a `dash_target`).
  Verifiche complete sulla build finale (README, "Stato delle verifiche"). Riferimento della 0.10.0 in
  `build/verifica/rif_0100` (la Terra, la Luna, Marte e Venere identiche alla 0.9.0 tranne il numero
  della versione nei menu): è la base per Giove. Visto e lasciato: il bilanciamento da soli e la durata
  del messaggero, la telecamera dopo un taglio (vedi "Da sistemare più avanti").
- 9/12/2026: contratto di Giove fatto (`docs/pianeti/giove.md`): identificativi, righe, le raffiche
  (`storm.cpp`, con il riparo nelle 8 direzioni, `gust_call` per il boss, le meduse che il vento porta, Nembo
  che non sposta), le correnti ascensionali (`^` e le righe `corrente:`), il vuoto delle nubi in cui si nuota,
  la carica lungo una corsia, il fulmine che salta, il soffio in un settore, l'occhio del boss (`Boss::shut`),
  l'arena ad anello (`BossDef::ring`); Nembo finito (si apre battendo la Grande Macchia Rossa); segnaposto di
  mostri, macchia, mappe, stili, suoni e testi per le fette G1-G4, che i giocatori automatici finiscono in 1,
  2 e 4; il pianeta finto delle prove ora e' Saturno. Terra, Luna, Marte, Venere e Mercurio identiche alla
  0.10.0 (riferimento rif_0100).
- 22/12/2026: 0.11.0 fatta. Il lavoro si era fermato il 9/12 per il limite d'uso settimanale. Le quattro
  fette di Giove unite (mostri e mini-boss; la Grande Macchia Rossa; mappe e stili; suoni e testi). Nelle
  fette, provando le mosse insieme: chi atterra da una corrente non è colpito da un segno fatto per un
  altro; soffi e cariche che partivano senza una via d'uscita; l'ariete del tuono che chiudeva un eroe in
  un angolo; le balene ferme tra un masso e il muro; il vuoto troppo vicino al cancello. Dopo l'unione: il
  balzo di Mochi che scivolava nel vuoto. La revisione questa volta l'ha fatta chi ha unito le fette, non
  un lavoro indipendente: lettura di tutto il codice di Giove (regole e disegno) e delle parti comuni
  cambiate, valgrind sulle prove dei mostri e del boss (nessuna lettura non inizializzata, il difetto grave
  di Mercurio), partite nel gioco vero guardate a schermo; trovato e corretto un difetto del disegno (il
  bordo sfrangiato della macchia scattava di 72 gradi a ogni giro; prova 17b), nessuno nelle regole. Verifiche complete sulla build finale (README,
  "Stato delle verifiche"). Riferimento della 0.11.0 in `build/verifica/rif_0110`: è la base per Saturno.
- 22/12/2026: 0.12.0 fatta, in un lavoro solo: prima i blocchi che scivolano (`slide.cpp`: spingono senza
  schiacciare, si fermano se dietro non c'è posto, i percorsi di mostri e giocatori automatici ne tengono
  conto), il boomerang e l'anello attorno a un boss, poi mostri, Guardiano, mappe, stili, musiche, testi e
  prove. I colpi segnati prima sono ora in comune (`blows.h`), le prove dei boss anche (`tests/boss_test.h`):
  servono ai pianeti dopo. Le prove si compilano una volta sola insieme al gioco. Riferimento della 0.12.0 in
  `build/verifica/rif_0120` (gli altri sei pianeti identici alla 0.11.0, tranne il numero della versione nei
  menu): è la base per Urano. Le verifiche lunghe si fanno sulla 1.0.
- 22/12/2026: 0.13.0 fatta, in un lavoro solo: il ghiaccio liscio e il gelo (`urano_gelo.cpp`), Rotolo, poi
  mostri, yeti, mappe, stili, musiche, testi e prove. Chi sta sul ghiaccio parte piano: i colpi segnati sotto di
  lui aspettano mezzo secondo in più (`slips`), altrimenti non si schivavano. I pilastri dell'arena restano in
  piedi (nel progetto si rompevano): sono anche il riparo dal soffio. Ora che ogni pianeta ha le sue mappe le
  prove dei menu usano quelle vere. Riferimento della 0.13.0 in `build/verifica/rif_0130` (gli altri sette
  pianeti identici alla 0.12.0, tranne il numero della versione nei menu): è la base per Nettuno. Le verifiche
  lunghe si fanno sulla 1.0.
- 22/12/2026: 0.14.0 fatta, in un lavoro solo: prima le correnti e la presa dei tentacoli (`nettuno_mare.cpp`),
  Marea e le cure, poi mostri, mini-boss, Kraken, mappe, stili, musiche, testi e prove. I colpi segnati contano la
  corrente (`walks_out` in `blows.h`): chi ci sta sopra deve avere il tempo di uscirne. Nel provarlo: il Kraken non
  dava le carte ai terzi della vita, i tentacoli si facevano spingere dagli eroi, le frecce delle correnti non si
  vedevano nelle zone a nord; corretti con le loro prove. I tentacoli hanno la vita secondo quanti eroi ci sono.
  Riferimento della 0.14.0 in `build/verifica/rif_0140` (gli altri otto pianeti identici alla 0.13.0, tranne il
  numero della versione nei menu): è la base per Contro. Le verifiche lunghe si fanno una volta sola, sulla 1.0.
- 22/12/2026: 0.15.0 fatta: Contro. Il punto era far trovare gli eroi ai colpi degli altri senza riscrivere ogni colpo: i
  doppi (`MO_RIVALE`, `sim/duel.cpp`). Arene rifatte più piccole (da 25 x 17 a 21 x 15) dopo averle viste a schermo:
  così la telecamera sta a 21 m invece di 26. Nembo vinceva il 99% delle partite tra computer (il suo fulmine non
  sbaglia e salta sull'altro avversario): da qui i fattori per eroe. In rete due console e due computer, con una
  terza console che esce a metà: stesso punteggio e stessa partita fotogramma per fotogramma.

# Pupazzi

Gioco cooperativo da 1 a 4 giocatori per le console Anbernic con RetroArch (fatto sull'RG35XX Pro
con la Stock OS MOD), ispirato a Brawl Stars: il giro del **sistema solare**, pianeta dopo pianeta,
attraversando mappe fatte di zone piene di mostri. Si gioca sullo schermo della console, sulla TV con
l'HDMI e in rete, ognuno sulla sua console. Oggi ci sono la **Terra**, con **Le Piramidi**, **La
Grande Muraglia**, **Chichén Itzá** e il boss nel **Colosseo**, la **Luna** (dalla 0.7), con il
**Mare della Tranquillità**, **I Crateri**, **Il Lato Nascosto** e il verme nella **Tana del
Verme**, **Marte** (dalla 0.8), con **Le Dune Rosse**, **Valles Marineris**, **Il Polo Nord** e
**Fobos e Deimos** sul **Monte Olimpo**, **Venere** (dalla 0.9), con **Le Cupole**, **Baltis
Vallis**, **Maxwell Montes** e il **Drago di lava** su **Maat Mons**, **Mercurio** (dalla 0.10), con
**Le Rupi**, **Il Terminatore**, **Le Cavità** e il **Messaggero alato** su **Caloris**, **Giove**
(dalla 0.11), con **Le Fasce**, **Le Aurore**, **L'Ovale Bianco** e la **Grande Macchia Rossa**,
**Saturno** (dalla 0.12), con **Gli Anelli**, **Encelado**, **L'Esagono** e il **Guardiano degli Anelli**
nella **Divisione di Cassini**, **Urano** (dalla 0.13), con **Ariel**, **Titania**, **Miranda** e lo **Yeti di
Metano** sulla **Rupe di Verona**, e **Nettuno** (dalla 0.14), con **Il Mare di Diamanti**, **Tritone**, **La
Macchia Scura** e il **Kraken** nell'**Abisso**; gli eroi sono **Astro**, **Mochi**, **Marzio** e **Zolfo**, **Lesto**
quando si batte il messaggero, **Nembo** quando si batte la Grande Macchia Rossa, **Anello** quando si batte
il Guardiano, **Rotolo** quando si batte lo yeti e **Marea** quando si batte il Kraken. Dalla 0.15 c'è anche
**Contro**, due contro due in nove arene.

- Le novità di ogni versione sono in `CHANGELOG.md`.
- La specifica completa, decisa insieme, è in `SPECIFICA.md`.
- Tutti i diritti riservati: vedi **Diritti** in fondo.

![Anteprima](docs/anteprima.png)

## Installazione

Il pacchetto pronto è nell'archivio di ogni release su GitHub
(https://github.com/AndreaMarangione/Pupazzi/releases): sorgenti più `dist/`, già compilato per la
console e per il PC. Dal PC, con la console accesa, in Wi-Fi e con SSH attivo:

    gh release download -R AndreaMarangione/Pupazzi -p 'pupazzi-*.tar.gz'   # l'ultima release
    tar -xzf pupazzi-*.tar.gz && cd pupazzi
    ./deploy.sh installa            # IP predefinito 192.168.1.228
    ./deploy.sh installa 192.168.1.50

Senza SSH: scheda SD nel PC e `./deploy.sh sd /percorso/della/scheda/Roms`. Dai sorgenti (senza
release) prima `make dist` (vedi **Compilare**).

Sulla console compare **App Center → APPS → Pupazzi**. Un aggiornamento della MOD svuota la
cartella APPS: dopo basta rifare `./deploy.sh installa`. Per togliere tutto: `./deploy.sh rimuovi`
(il salvataggio resta, vedi sotto).

## Comandi

| Tasto | In partita | Nei menu |
|---|---|---|
| levetta sinistra o croce | muoversi | scegliere |
| levetta destra | mirare | — |
| R2 | salto (tenuto: più alto) | — |
| L2 | lasciare una bomba | — |
| R1 tenuto | colpo normale | — |
| L1 | colpo speciale, quando è carico | — |
| A | — | conferma (anche la carta scelta) |
| B | — | indietro |
| START (pressione breve) | pausa, da qualunque giocatore | conferma |
| SELECT (pressione breve, giocatore 1) | riquadro delle prestazioni | |
| SELECT+START tenuti (giocatore 1) | esce e torna al menu della console | |

**Mira**: inclinando la levetta destra l'eroe si gira in quella direzione e a terra un ventaglio
mostra dove vanno i colpi e fin dove arrivano; R1 spara lì e i colpi coprono il ventaglio.
Lasciando la levetta la mira resta dov'era; poi, camminando, si spara dritto davanti. Per gli
speciali che arrivano lontano (salto di Mochi, eruzione di Zolfo) più si inclina la levetta, più
lontano arrivano: quando lo speciale è carico, a terra compare anche il cerchio giallo dove atterra.

Quanto è pronta la levetta destra si sceglie nella pausa, voce **MIRA** (← → oppure A), ognuno
per il suo controller: **extra morbida** (la più calma: filtra di più e serve inclinarla di più),
**morbida** (quella di partenza), **media**, **rapida** (segue la levetta quasi subito). Resta
salvata, per ogni controller (giocatore 1, 2, 3, 4).

**Grafica** (dalla 0.5.6): dalla pausa, voce **GRAFICA**, si apre in basso un riquadro con le
impostazioni di questa console, che restano salvate (in una partita in rete ognuno ha le sue: sulle
altre console il riquadro dice chi le sta cambiando). Su e giù scelgono la voce, ← → cambiano il
valore (fermandosi in fondo), A passa al valore dopo, B torna alla pausa; mentre si cambiano, il
gioco si vede sopra il riquadro.

- **DISTANZA**: la telecamera più vicina o più lontana dai personaggi, in cinque tacche (quella in
  mezzo è come prima): ogni tacca cambia del 15% la distanza minima (15 m sullo schermo della
  console, 22 con la TV); quando il gruppo si allarga si arriva sempre fino a 30 m.
- **INCLINAZIONE**: la telecamera più di lato o più dall'alto, in cinque tacche di 4,6 gradi (in
  mezzo 56 gradi, come prima); più dall'alto si allontana fino a 35 m, per vedere la stessa zona.
  La mira con la levetta destra resta "come sullo schermo" a ogni inclinazione.
- **ANTIALIAS** (prima era una voce della pausa): con la GPU i bordi vengono lisciati. **8X** (8
  campioni per pixel, quello di partenza), **4X** o **NO**; il riquadro delle prestazioni (SELECT)
  scrive "GPU+8X" o "GPU+4X". Se con 8 campioni la partita non sta nei 60 fotogrammi al secondo
  (meno di 55 per un secondo e mezzo) si passa da soli a 4 per il resto della sessione (riga
  "antialias:" nel registro); dalla GRAFICA si può rimettere 8X. Se la GPU non lo permette la voce
  dice ASSENTE e si gioca senza. Se il gioco si chiudesse da solo nei primi secondi con
  l'antialias, alla partenza dopo riparte senza e lo salva spento (file `out/aa_in_prova.txt` e
  riga "antialias spento all'avvio" nel registro); dalla GRAFICA si riaccende.
- **RISOLUZIONE**: 320×240, **640×480** (quella di partenza: lo schermo della console), 960×720 o
  1280×960; più alta è più nitida (sul PC, o in una TV che la mostra) ma la GPU lavora di più.
  Cambia subito, senza riavviare.
- **DETTAGLI**: **alti** o **bassi** (niente ombre, niente paesaggio lontano, metà delle
  particelle), per alleggerire.
- **MARGINE TV**: per le TV che tagliano i bordi dell'immagine. A ogni tacca (fino a 4)
  l'immagine si rimpicciolisce del 2,5% per lato, con il nero attorno; mentre la si sceglie, ai
  quattro angoli compaiono dei segni arancioni: con il margine giusto sulla TV si vedono tutti.

Tenere premuto START due secondi apre il menu di RetroArch come negli altri giochi.

## Menu

Prima schermata (gli eroi a sinistra, le voci a destra):

- **NUOVA PARTITA**: una partita nuova nel primo dei quattro posti liberi (se sono tutti pieni si
  sceglie quale sovrascrivere, con conferma); prima si scrive il **nome** con la tastiera a schermo
  (A scrive la lettera, B cancella, START o OK conferma; fino a 12 caratteri; senza nome resta
  "PARTITA N").
- **CARICA SALVATAGGIO**: i quattro posti, ognuno con il nome, il pianeta più lontano raggiunto e
  il suo giro, le stelle, le mappe aperte e il tempo di gioco; A carica e si va avanti.
- **GIOCO IN RETE**: crea una partita o unisciti a quella di un'altra console (vedi **Gioco in
  rete**).
- **GESTISCI SALVATAGGI**: gli stessi posti; A su una partita apre **DUPLICA** (una copia nel primo
  posto libero), **RINOMINA** (la tastiera) ed **ELIMINA** (con conferma: A sì, B no).
- **LINGUA**: italiano, inglese, spagnolo, portoghese (del Portogallo), cinese semplificato,
  giapponese, hindi; vale subito e resta salvata.
- **ESCI**: torna al menu della console.

Poi **Insieme** (la campagna) o **Contro** (due contro due, vedi **Contro**). Insieme → mappa → ogni giocatore sceglie il suo eroe col suo pad (A per entrare,
← → per scegliere, A per "pronto") → partita → fine mappa con le statistiche (mostri sconfitti,
danni, cadute e il migliore), l'esperienza degli eroi e le stelle → si sceglie di nuovo e si passa
alla mappa successiva.
Dopo il Colosseo si torna alla prima mappa della Terra (vedi **Giri**). Battuto il Kraken, dopo le statistiche c'è la
**festa finale** dei nove eroi sulla Luna (dalla 1.0).

Nel menu delle mappe, al centro: il pianeta con il suo **giro**, le mappe numerate con le stelle
del giro in corso (si aprono in ordine: all'inizio c'è solo la prima, ogni mappa finita apre la
successiva, le altre dicono "chiusa"; A su una mappa chiusa dice come si apre), le stelle del giro
con le tacche e quante ne servono per il giro dopo ("★ 4/12 ... 10 → GIRO 2"). In fondo al riquadro
la striscia dei **nove pianeti** del viaggio, dalla Terra a Nettuno, ognuno con il suo disegno: ← →
(o L1 e R1) cambiano pianeta, ↑ ↓ scelgono la mappa. Un pianeta
ancora chiuso mostra le mappe in grigio e quale boss lo apre (battere il
boss di un pianeta apre il successivo).

Nella scelta degli eroi, dopo Astro, Mochi, Marzio e Zolfo il giro continua con gli **eroi ancora
chiusi** (Lesto, Nembo, Anello, Rotolo, Marea): una sagoma scura con il punto di domanda, chi è e
quale boss lo sblocca; non si possono scegliere. **Lesto** (dalla 0.10) si apre battendo il messaggero
alato di Mercurio, **Nembo** (dalla 0.11) battendo la Grande Macchia Rossa di Giove,
**Anello** (dalla 0.12) battendo il Guardiano degli Anelli di Saturno,
**Rotolo** (dalla 0.13) battendo lo Yeti di Metano di Urano,
**Marea** (dalla 0.14) battendo il Kraken di Nettuno: da lì la sua scheda
è aperta e si sceglie come gli altri. Accanto al nome di ogni eroe c'è il suo **livello**.

Durante la partita chi preme un tasto entra con una piccola finestra per scegliere l'eroe, mentre
gli altri continuano a giocare. Dalla pausa (RIPRENDI, COMANDI, MIRA, GRAFICA, MUSICA, EFFETTI,
LASCIA LA PARTITA, TORNA AL MENU) ognuno può rivedere i tasti (COMANDI: un riquadro con tutti i
comandi, A o B lo chiudono), scegliere la sua mira, regolare la grafica di questa console
(GRAFICA, vedi sopra), cambiare i volumi, lasciare la partita o tornare al menu delle mappe.

## Come si gioca

- **Storia**: Astro parte dalla Terra con gli amici della Luna, di Marte e di Venere: il giro dei
  pianeti comincia. Ogni pianeta ha i suoi mostri e un boss; in ogni mappa c'è una capsula
  nascosta con un esploratore da salvare.
- **Mappe**: 3 zone in fila, ognuna grande quanto la visuale più larga (31×21 m). Quando una zona
  è libera il cancello a battente si apre verso chi aspetta (chi è davanti alle ante viene spinto
  via); quando tutti sono nella zona dopo si richiude alle loro spalle sbattendo (chi è rimasto
  indietro viene portato dentro).
- **Vite**: 3 a testa per mappa (la carta VITA EXTRA ne dà una in più).
  - Da soli: ogni caduta toglie una vita e la zona ricomincia; alla terza caduta la mappa
    ricomincia da capo.
  - In più giocatori: chi cade rientra dopo 5 secondi accanto a un compagno finché ha vite; senza
    vite resta fuori fino alla fine della mappa. Se cadono **tutti nello stesso momento**, anche
    con vite rimaste, la mappa ricomincia da capo.
  - Mappa da capo: 3 vite a testa, carte da riscegliere, zona 1, capsula di nuovo chiusa. Chi
    lascia la partita e rientra nella stessa mappa ritrova le vite che aveva (e le sue
    statistiche); chi entra nuovo ne ha 3.
  - Se il boss va giù nello stesso momento in cui cade l'ultimo giocatore, la mappa è vinta.
- **Carte**: all'inizio della mappa e dopo la prima e la seconda zona il gioco si ferma, compare il
  banner **RITIRA LE TUE CARTE** e ognuno, con A sul suo riquadro, vede le sue 3 carte e ne sceglie
  una (su/giù e A, oppure START breve). Dalla 0.5.6 anche contro il gladiatore, ogni volta che
  perde un terzo della vita (a due terzi e a un terzo, subito prima del ruggito); una volta per
  terzo nella mappa: rifacendo la zona non si riprendono, ricominciando la mappa sì. La carta vale
  fino alla fine della mappa, anche se una zona si rifà; in fondo al riquadro le carte già prese.
  Elenco più sotto.
- **Stelle**: ogni mappa ne dà 3: mappa finita; **esploratore** salvato; mappa finita senza
  ricominciarla da capo. La capsula dell'esploratore è nascosta fuori strada (tra i papiri, tra i
  bambù, dietro le felci della giungla, dietro le colonne cadute dell'arena; sulla Luna oltre un
  crepaccio, dentro un cratere basso, tra i cristalli, contro l'orlo della conca; su Marte dietro
  una cresta di sabbia, su una terrazza del canyon, tra le guglie di ghiaccio, contro la parete
  della caldera; su Venere dietro una cupola, dietro un tumulo sulla riva del canale, dietro una
  vetta, contro la parete della caldera; su Mercurio dietro una rupe, dietro un colle, dietro la
  cresta del bacino; su Giove negli angoli a nord-est delle isole, e contro i banchi di nubi
  dell'arena; su Saturno, su Urano e su Nettuno negli angoli a nord-est e in fondo all'arena): quando ci si
  passa vicino lui chiama "AIUTO!". La capsula si apre a colpi o con una bomba (regge tre volte una
  cassa).
- **Giri**: ogni pianeta ha il suo giro, sempre scritto in alto in partita, nei menu e a fine
  mappa. Battuto il boss con almeno **10 stelle su 12** del giro in corso si apre il giro dopo: i
  mostri hanno più vita (+60% a giro), fanno più danni (+25%) e sono un po' più veloci, e le
  stelle del pianeta ripartono da zero (le mappe restano aperte). Con meno di 10 stelle il giro
  resta quello: si rifanno le mappe per le stelle che mancano.
- **Difficoltà** (dalla 1.0): a ogni pianeta dopo la Terra i colpi di mostri e boss fanno l'8% in più e i mostri hanno
  il 3% di vita in più, mentre gli eroi salgono di livello (+3% di danni e +4% di vita a livello).
- **Ondate**: i mostri escono dal terreno, mai troppo vicino ai giocatori; più giocatori, più mostri.
- **Compiti** (dalla 0.6): nella seconda zona di ogni mappa non basta sconfiggere i mostri. Una riga
  sotto le tessere dice a che punto si è, e delle frecce ai bordi indicano bersagli e carro fuori
  dallo schermo.
  - **Abbattete gli obelischi** (Le Piramidi): tre obelischi maledetti da distruggere a colpi, con
    gli speciali o con le bombe; finché ne resta in piedi uno, continuano a chiamare mostri.
  - **Resistete** (La Grande Muraglia): 60 secondi con le ondate che ricominciano; allo zero i mostri
    rimasti scappano.
  - **Scortate il carro** (Chichén Itzá): il carro con l'idolo avanza sui binari solo con un eroe
    vicino e nessun mostro addosso; i mostri arrivano man mano che avanza.
  Sulla Luna (dalla 0.7) gli stessi compiti: *Abbattete le antenne* aliene (Mare della
  Tranquillità), *Resistete* (I Crateri), *Scortate il rover* (Il Lato Nascosto). I bersagli
  chiamano solo i mostri piccoli e medi: golem e guerrieri arrivano con le ondate. Su Marte (dalla
  0.8): *Abbattete i nidi* dei ragni (Le Dune Rosse), *Resistete* con una tempesta in mezzo (Valles
  Marineris), *Scortate la sonda*, un piccolo robot che cammina (Il Polo Nord). Su Venere (dalla
  0.9): *Abbattete i camini* di zolfo, da cui escono i moscerini (Le Cupole), *Resistete* (Baltis
  Vallis), *Scortate il pallone* sonda lungo i binari (Maxwell Montes). Su Mercurio (dalla 0.10):
  *Abbattete le bobine* aliene, che caricano le scintille (Le Rupi), *Resistete* con almeno una vampata
  del sole in mezzo (Il Terminatore), *Scortate la trivella* lungo i binari fino al cratere in ombra
  (Le Cavità). Su Giove (dalla 0.11): *Abbattete i nidi* delle meduse, uno per isola (Le Fasce),
  *Resistete* con una raffica intera in mezzo (Le Aurore), *Scortate la sonda* lungo i binari sul ponte
  (L'Ovale Bianco). Su Saturno (dalla 0.12): *Abbattete i magneti*, da cui nascono le schegge (Gli Anelli),
  *Resistete* tra quattro blocchi che scivolano (Encelado), *Scortate la slitta* lungo i binari (L'Esagono).
  Su Urano (dalla 0.13): *Abbattete le tane*, da cui escono i pipistrelli (Ariel), *Resistete* sui due lati del
  canyon (Titania), *Scortate la sonda* lungo i binari (Miranda).
  Su Nettuno (dalla 0.14): *Abbattete i coralli*, da cui escono i piranha (Il Mare di Diamanti), *Resistete* tra
  due correnti opposte (Tritone), *Scortate il batiscafo* lungo i binari (La Macchia Scura).
  Rifacendo la zona il compito riparte da capo.
- **Mini-boss** (dalla 0.6): finita l'ultima zona di una mappa arriva la versione gigante di un
  mostro, con il suo nome e la sua barra in alto; la mappa è completata quando cade (vedi **Mostri
  della Terra**, **Mostri della Luna**, **Mostri di Marte**, **Mostri di Venere**, **Mostri di
  Mercurio**, **Mostri di Giove**, **Mostri di Saturno**, **Mostri di Urano** e **Mostri di Nettuno**). Chi gioca da solo e cade ritrova solo lui, non le ondate.
- **Livelli degli eroi** (dalla 0.6): la squadra guadagna esperienza con i mostri sconfitti, i
  mini-boss, il boss, la mappa finita e le stelle; a fine tentativo va a ogni eroe in partita e
  resta nel salvataggio. Ogni eroe sale fino al livello 10: ogni livello dà il 4% di vita e il 3%
  di danni in più (non alle bombe), e ai livelli 3, 6 e 9 sblocca una sua **carta di livello**. I
  livelli valgono dall'inizio della mappa dopo; a fine mappa si vedono l'esperienza guadagnata, la
  barra verso il livello successivo, "LIVELLO n!" e "NUOVA CARTA".
- **Bonus** (dalla 0.5.4): in ogni cassa o anfora che si rompe (quelle senza il segno verde del
  talismano) c'è una moneta che si prende passandoci sopra (dalla 0.6 ogni tanto la lascia anche un
  mostro sconfitto, più spesso i guerrieri, e sempre il mini-boss: resta a terra 12 secondi): **VELOCITÀ** (+40% per 10 secondi),
  **FURIA** (danni doppi per 10 secondi), **INVINCIBILE** (nessun danno per 6 secondi), **CARICA**
  (speciale subito pronto; chi ce l'ha già pronto la lascia ai compagni). Quale bonus esce si
  decide quando la cassa si rompe. Sotto i cuori della tessera compare il bonus in corso, che
  lampeggia quando sta per finire; attorno all'eroe un alone del suo colore. In pausa e nelle carte
  il tempo si ferma; chi cade lo perde; rifacendo la zona le casse tornano intere con il bonus.
- **Vita**: non si ricarica da sola; un po' torna con ogni mostro sconfitto, tanta con i
  **talismani** verdi (si prendono solo se non si ha la vita piena). Qualcuno sta sopra le
  piattaforme o dentro le anfore con il segno verde.
- **Bombe**: si raccolgono passandoci sopra, fino a 3 (pallini sopra la barra). L2 le lascia: dopo
  3 secondi esplodono, fanno tanto danno ai mostri entro circa 3 m e spingono via tutti; i
  compagni non perdono vita. Anche una bomba della mappa colpita da un colpo esplode dopo 3 secondi.
- **Terra**: muri (non si scavalcano), muretti e colonne spezzate (si saltano, i colpi passano),
  blocchi di pietra, piattaforme e cammini di ronda (ci si sale saltando), anfore, vasi e casse che
  si rompono, acqua di oasi, laghetti e canali (non si attraversa nemmeno saltando, i colpi
  passano), **tamburi** che lanciano lontano, **cespugli** che nascondono ai mostri lontani,
  **papiri**, **erba alta**, **bambù** e **felci** dove si nascondono anche i mostri: si vedono solo
  da vicino.
- **Cenote** (a Chichén Itzá): pozzi profondi pieni d'acqua; chi ci cade dentro perde una vita
  (come una caduta: rientra accanto a un compagno o si rifà la zona). Si possono saltare dove sono
  stretti. Anche i mostri spinti dentro da bombe e colpi forti ci cadono; da soli non ci entrano.
- **Luna** (dalla 0.7), si apre battendo il gladiatore:
  - **gravità bassa**: il salto arriva a quasi 3 m e dura 1,6 secondi, fino a 8 m in lungo; tutto
    quello che vola ad arco (bolle di lava, bombe, frecce, sassi) sale alla stessa altezza ma ci
    mette 1,6 volte il tempo, e i cerchi rossi restano di più. In aria si comanda come a terra;
  - **crepacci**: chi ci finisce sopra coi piedi a terra cade e perde una vita, come nei cenote; in
    volo si passano. Una strada a piedi c'è sempre, i crepacci sono scorciatoie e rifugi (i mostri
    che camminano non li passano, le pulci sì);
  - **tane del verme**, nell'arena: buchi da cui esce il boss; non si attraversano nemmeno saltando;
  - **onde d'urto**: anelli arancioni che si allargano da dove un golem pesta; fanno male a chi è a
    terra quando passano, si saltano;
  - chi viene lanciato in aria (dalle talpe) non prende subito un altro colpo: il successivo si
    vede sempre arrivare.
- **Marte** (dalla 0.8), si apre battendo il verme; la gravità è quella della Terra:
  - **tempeste di sabbia** (non nell'arena): ogni 35–45 secondi per tre secondi il cielo si fa
    arancione, "ARRIVA LA TEMPESTA!" e le frecce al bordo dello schermo dicono da dove soffierà;
    poi per 8 secondi il vento spinge eroi e mostri che camminano (controvento si avanza piano) e
    la sabbia nasconde: si vede solo fino a circa 7 m dagli eroi, e i mostri non vedono chi è più
    lontano. Dietro muri, rocce e blocchi alti (fino a 3 caselle sottovento) si è al riparo: in ogni
    zona ce n'è uno vicino, da qualunque parte soffi. I colpi volano dritti e i segni a terra si
    vedono sempre;
  - **burroni**: chi ci finisce sopra coi piedi a terra cade e perde una vita; in volo si passano;
    il vento ci spinge dentro chi resta fermo sul bordo;
  - **ragnatele**: cerchi bianchi dove è atterrato un ragno; chi ci cammina va a metà velocità.
- **Venere** (dalla 0.9), si apre battendo Fobos e Deimos; la gravità è quella della Terra:
  - **lava, acido e crosta**: ci si cammina sopra ma si brucia: la lava (arancione, brilla) 20 al
    secondo, l'acido (verde, fuma) 8 al secondo e a metà velocità; in aria niente, quindi si
    saltano. Una bruciatura ogni quarto di secondo, senza spinta; sull'eroe che brucia le fiammelle.
    **Zolfo** non brucia. Una strada a piedi senza lava, acido né crosta c'è sempre, e nessuna spinta
    (colpi, onde, mostri grossi) ci porta sopra: si ferma al bordo;
  - **la lava sale** (non nell'arena): ogni 25–55 secondi, secondo la mappa, "LA LAVA SALE!" e le
    crepe della **crosta** scura si accendono; dopo 3 secondi la crosta è lava per 8 secondi, poi si
    raffredda e ci si cammina di nuovo;
  - **pozze**: dove cadono le gocce d'acido e le bolle di lava resta una pozza che brucia come il
    suo terreno (5 secondi l'acido, 3 la lava); la **nuvoletta di zolfo** dei moscerini abbattuti
    brucia anche chi salta;
  - **voragini** di cenere: come i burroni di Marte.
- **Mercurio** (dalla 0.10), si apre battendo il drago di lava; la gravità è quella della Terra:
  - **il sole**: ogni 25–50 secondi, secondo la mappa (nell'arena lo chiama il messaggero), "ARRIVA IL
    SOLE!" e le frecce sul bordo da dove viene la luce; dopo 3 secondi la vampata, per 8 secondi: chi è
    al sole brucia (6 al secondo, anche saltando), chi è all'ombra no. L'ombra è dietro i muri, le rocce
    e quello che è alto almeno 1 m, dalla parte opposta al sole, e si vede a terra già durante
    l'annuncio; sul lato della notte del Terminatore e nel cratere delle Cavità (più scuri e azzurri) il
    sole non arriva mai. **Lesto** non brucia;
  - **crepe**: chi ci finisce sopra coi piedi a terra cade e perde una vita, ma nessuna spinta ci butta
    dentro un eroe;
  - **pozze di ferro fuso** dove pesta il golem rovente e la **scia di luce** del messaggero: bruciano
    come la lava.
- **Giove** (dalla 0.11), si apre battendo il messaggero alato; la gravità è quella della Terra:
  - **isole** sopra il **vuoto delle nubi**: chi ci finisce coi piedi a terra cade e perde una vita, ma
    nessuna spinta di mostri o boss ci butta dentro un eroe;
  - **le raffiche** (non nell'arena, dove le chiama la Grande Macchia Rossa): ogni 20–40 secondi, secondo
    la mappa, "ARRIVA UNA RAFFICA!" e le frecce sul bordo da dove soffierà; dopo 2 secondi il vento spinge
    forte per 4 secondi, verso il vuoto se ci si lascia portare (controvento si avanza piano). Dietro muri,
    rocce e quello che è alto almeno 1 m si è al riparo (si vede a terra già durante l'annuncio). Le
    meduse volano con il vento, ma mai sopra il vuoto; **Nembo** non è spinto;
  - **le correnti ascensionali**: chi entra nella casella è lanciato lungo l'arco segnato fino a un'altra
    isola, in volo per un secondo senza prendere colpi né vento, e atterra sempre su terra sicura. Sono
    scorciatoie: a ogni isola si arriva anche a piedi.
- **Saturno** (dalla 0.12), si apre battendo la Grande Macchia Rossa; la gravità è quella della Terra:
  - **i blocchi degli anelli**: grandi blocchi di ghiaccio che scivolano avanti e indietro lungo un solco
    segnato a terra. Stanno fermi 3 secondi a ogni capo; un secondo prima di partire tremano e le frecce
    del solco si accendono verso dove andranno. Spingono via gli eroi senza fargli male (mai nel vuoto e mai
    contro un muro: se dietro non c'è posto si fermano), ai mostri fanno 20 danni. Fermano i colpi: sono un
    riparo che si sposta. Ci si sale saltando, e chi è sopra viaggia con il blocco;
  - **il vuoto** tra un anello e l'altro: chi ci finisce coi piedi a terra cade e perde una vita, ma nessuna
    spinta ci butta dentro un eroe.
- **Urano** (dalla 0.13), si apre battendo il Guardiano degli Anelli; la gravità è quella della Terra:
  - **il ghiaccio liscio**: lastre azzurro vivo, con i riflessi tutti nello stesso verso. Un eroe ci parte
    piano e ci si ferma circa due metri più in là; una spinta lo porta lontano. In salto si comanda come
    sempre: saltare fa cambiare strada. Contro un muro lo scivolone finisce, e nessuna lastra è vicina a una
    gola. I mostri hanno gli artigli, ma se li si spinge scivolano via anche loro: chi sbatte contro un muro
    o una roccia prende 25 danni e resta stordito un secondo. Certi colpi gelano il terreno per qualche
    secondo;
  - **il gelo che blocca**: chi è preso dal soffio dello yeti resta chiuso in un blocco di ghiaccio per 3
    secondi. Non prende danni, ma non può fare niente: si esce prima **premendo il salto** tante volte, o se
    un **compagno rompe il ghiaccio** colpendolo;
  - **le gole**: chi ci finisce coi piedi a terra cade e perde una vita, ma nessuna spinta ci butta dentro un
    eroe.
- **Nettuno** (dalla 0.14), l'ultimo, si apre battendo lo yeti; si combatte sul fondo del mare, con la gravità
  della Terra:
  - **le correnti**: strisce d'acqua blu con le frecce chiare che scorrono nel loro verso. Chi ci sta coi piedi
    a terra è trascinato: controcorrente si va piano, a favore si vola, **saltando** non si è trascinati. Portano
    via anche i mostri che camminano, tranne granchi e tentacoli; gli squali ci corrono. Nessuna finisce in
    una fossa;
  - **la corrente gira**: ogni 25–30 secondi "LA CORRENTE GIRA!": le frecce si fermano e lampeggiano, e due
    secondi dopo tutte le correnti della mappa spingono dall'altra parte;
  - **le fosse**: chi ci finisce coi piedi a terra cade e perde una vita, ma nessuna spinta ci butta dentro un
    eroe.

### Eroi

| | Vita | Colpo normale (R1) | Speciale (L1) |
|---|---|---|---|
| **Astro**, astronauta della Terra | 100 | fucilone: raffica di 3 colpi che spazza il ventaglio (sinistra, centro, destra), lungo | 3 razzi che inseguono ognuno un mostro |
| **Mochi**, coniglio della Luna | 140 | ventaglio di 5 schegge di luna, largo e corto | salto lunare dove si mira: botta a terra e anello di schegge |
| **Marzio**, marziano di ghiaccio secco | 95 | 3 palle di ghiaccio insieme sul ventaglio: ognuna rallenta | tempesta gelata di 4 m attorno a sé: rallenta molto e fa danno |
| **Zolfo**, fiamma delle nubi di Venere | 120 | fiamma continua che attraversa i mostri, ventaglio stretto e corto | eruzione: 5 bolle di lava che esplodono dove cadono |
| **Lesto**, goccia d'argento vivo di Mercurio (il più veloce: 5,6 m/s) | 90 | raffica di 4 gocce d'argento dritte (8 l'una, 7,5 m) | scatto di 6 m dove si mira, attraverso i mostri (60 a ognuno), senza prendere colpi; non entra in crepe e burroni; il sole non lo brucia |
| **Nembo**, nuvola di tempesta di Giove | 100 | fulmine sul mostro più vicino entro 7 m (14), che salta su altri 2 entro 4 m l'uno dall'altro (10 l'uno) | pioggia di fulmini in un cerchio di 3 m fino a 7 m davanti: 6 fulmini in 1,2 secondi, 30 l'uno a chi è dentro; le raffiche non lo spingono |
| **Anello**, folletto degli anelli di Saturno | 95 | lancia il suo anello di ghiaccio, che va fino a 7 m e torna: colpisce ogni mostro all'andata e al ritorno (15 ogni volta); un muro lo fa tornare prima | gli anelli gli girano attorno per 5 secondi (1,8 m): 20 danni ogni mezzo secondo a chi li tocca, e fermano i colpi dei nemici; i blocchi che scivolano non lo spingono, ci sale sopra |
| **Rotolo**, palla di ghiaccio di Urano | 125 | un pezzo di ghiaccio (24) che dove finisce, a 5 m o contro un mostro, si frantuma in tre schegge (8 l'una) addosso a chi sta dietro (a un boss o a un mini-boss restano addosso) | la valanga: rotola per 3 secondi, guidato dalla leva, travolge i mostri (45 ogni mezzo secondo a ognuno) e prende metà dei danni; non scivola mai sul ghiaccio liscio, anzi ci rotola più forte |
| **Marea**, creatura marina di Nettuno col tridente | 100 | tre bolle larghe e lente (10 l'una, fino a 7 m): un compagno che ne tocca una guarisce di 4 | l'onda: un cerchio che si allarga fino a 5 m, respinge i mostri (40) e guarisce lei e i compagni di 35; le correnti la portano solo dove vuole andare |

La barra arancione è il colpo normale: si ricarica da sola poco dopo l'ultimo colpo, ma se la si
svuota del tutto si spara di nuovo solo quando è piena (diventa rossa). La barra gialla si
riempie con i danni fatti dal colpo normale: piena, compare "L1".

### Carte

Le 3 carte proposte sono a caso tra quelle che ognuno non ha ancora; quando in squadra c'è il
compagno giusto, una volta su due una delle tre è una **combo** (in arancione).

| Carta | Effetto |
|---|---|
| Bombarolo | si portano fino a 4 bombe e se ne ha subito una in più |
| Passo svelto | +15% di velocità |
| Pelle dura | +30 di vita massima, subito piena |
| Ricarica lampo | la barra del colpo si ricarica il 40% più in fretta |
| Super carica | lo speciale si carica il 35% più in fretta |
| Colpi pesanti | +25% di danni del colpo normale |
| Lunga gittata | +25% di gittata del colpo normale |
| Merenda | ogni mostro sconfitto rende il doppio della vita |
| Scudo | in ogni zona uno scudo ferma il primo colpo preso |
| Vita extra | una vita in più per questa mappa, subito |
| Calamita | talismani e bombe si prendono da 3 m |
| Bombe giganti | le proprie bombe: +50% di danni su un'area più larga |
| Speciale generoso | usando lo speciale i compagni vicini (entro 6 m) recuperano 25 di vita; solo in due o più |
| Perforante | i colpi normali attraversano un mostro in più (non per Zolfo: la fiamma attraversa già) |
| Rimbalzo | i colpi normali rimbalzano una volta su muri, massi e alberi (non per Zolfo) |
| Colpi infuocati (combo) | Astro, con Zolfo in squadra: i colpi incendiano (4 di danno al secondo per 3 s) |
| Colpi gelati (combo) | Astro, con Marzio in squadra: i colpi rallentano del 30% per 1,5 s |
| Schegge roventi (combo) | Mochi, con Zolfo in squadra: le schegge incendiano |
| Schegge gelate (combo) | Mochi, con Marzio in squadra: le schegge rallentano |
| Vapore (combo) | Marzio o Zolfo, con l'altro in squadra: un mostro rallentato che prende fuoco (o in fiamme che viene rallentato) scoppia in vapore, 30 di danni a chi gli sta attorno; vale per tutta la squadra, la prende uno solo |

Il boss non brucia e non rallenta.

**Carte di livello** (dalla 0.6): tre per eroe, compaiono tra le carte proposte a quell'eroe quando
ha raggiunto il livello.

| Eroe | Livello 3 | Livello 6 | Livello 9 |
|---|---|---|---|
| Astro | Raffica lunga: raffiche di 4 colpi | Quarto razzo: lo speciale ne lancia 4 | Colpi esplosivi: ogni colpo scoppia e fa il 40% del danno ai mostri entro 1,2 m |
| Mochi | Sette schegge invece di 5 | Grande balzo: la botta del salto è il 40% più larga | Anello doppio: il salto lancia 18 schegge invece di 12 |
| Marzio | Gelo profondo: le palle di ghiaccio rallentano del 60% | Grande tempesta: raggio +30% | Quarta palla di ghiaccio |
| Zolfo | Serbatoio grande: +50% di fiamma | Sette bolle di lava nell'eruzione | Fiamma lunga: gittata +30% |
| Lesto | Gocce a rimbalzo: le gocce rimbalzano una volta su muri, massi e alberi | Scatto lungo: lo scatto va il 50% più lontano | Scia d'argento: lo scatto lascia una scia che rallenta i mostri |
| Nembo | Catena lunga: il fulmine salta su 4 mostri | Grande pioggia: il cerchio della pioggia è il 40% più grande | Fulmini stordenti: i fulmini della pioggia stordiscono i mostri per 1 secondo |
| Anello | Anello grande: il 50% più largo, e va il 30% più lontano | Due anelli: ne lancia due a ventaglio | Anelli gelati: chi è colpito rallenta del 40% per 2 secondi |
| Rotolo | Schegge fitte: il pezzo di ghiaccio si frantuma in cinque | Valanga lunga: dura un secondo e mezzo di più | Valanga gelata: chi è travolto resta stordito un secondo |
| Marea | Bolle grandi: più larghe, guariscono di 6 | Onda alta: arriva a 7 m | Acqua chiara: dove nasce l'onda resta 5 secondi una pozza che guarisce |

### Mostri della Terra

- **Scorpione** (dalle Piramidi): si avvicina, si ferma alzando il pungiglione con un "!" sopra e
  carica in linea retta; se finisce contro un ostacolo resta stordito.
- **Scarabei** (dalle Piramidi): piccoli, veloci, a sciami; volano sopra muretti, casse e acqua.
- **Arciere di terracotta** (dalla Grande Muraglia): tiene le distanze, si inginocchia e tende
  l'arco, poi tira frecce lente a parabola, mirando dove si sta andando: a terra un cerchio rosso
  dove cadono; una volta su due tre frecce a ventaglio (si vedono tre frecce sull'arco).
- **Guerriero di terracotta** (dalla Grande Muraglia): lento e resistentissimo; alza l'alabarda e
  colpisce davanti a sé.
- A **Chichén Itzá** tutti insieme, a ondate più grandi.
- **Mini-boss** (dalla 0.6), grandi quasi il doppio e con la corona, uno alla fine di ogni mappa; le
  loro mosse sono segnate di rosso a terra prima del colpo:
  - **Scorpione Reale** (Le Piramidi): carica lungo una corsia e poi sbatte la coda tutt'attorno; a
    metà vita chiama tre scorpioni.
  - **Generale di Terracotta** (La Grande Muraglia): spazza mezzo giro con l'alabarda; a due terzi e
    a un terzo della vita chiama due arcieri.
  - **Scarabeo d'Oro** (Chichén Itzá): vola, si tuffa in picchiata lungo una corsia e ogni tanto
    libera uno sciame di scarabei.
- **Gladiatore gigante** (boss del Colosseo): insegue chi gli è più vicino camminando (più lento
  degli eroi) e attacca secondo la distanza, sempre annunciato da un segno rosso a terra:
  - **fendente**: da vicino, un ventaglio rosso davanti a sé, poi la spadata che butta via;
  - **carica con lo scudo**: una corsia rossa con le frecce, poi corre lungo la corsia e travolge
    chi ci resta; se finisce contro un muro o un ostacolo resta **stordito** e prende più danni;
  - **giavellotti** da lontano (cerchi rossi dove cadono), da 1 a 3;
  - **spaccaterra**: la spada a terra, la crepa corre verso chi mira.
  A due terzi e a un terzo della vita (dalla 0.5.6 dopo la scelta delle carte) ruggisce, chiama
  scorpioni e scarabei dalle botole e diventa più rapido.

### Mostri della Luna

Dalla 0.7. Ogni colpo è segnato a terra prima che arrivi, e ognuno chiede una cosa diversa.

- **Pulci lunari** (dal Mare della Tranquillità): piccole, a sciami; avanzano a balzi alti e lenti,
  sopra crepacci e muretti. Da vicino si acquattano e saltano addosso: il punto dove atterrano è
  segnato, ci si sposta.
- **Sputasassi** (dal Mare della Tranquillità): quasi fermo, indietreggia piano se ci si avvicina; da
  lontano gonfia le guance e sputa tre sassi ad arco lungo la linea verso il bersaglio, ognuno con il
  suo cerchio rosso: si esce dai cerchi e lo si prende di lato.
- **Golem di regolite** (dal Mare della Tranquillità, poi ovunque): lento e resistentissimo; vicino
  al bersaglio alza il piede (il cerchio ai suoi piedi si riempie) e pesta: il piede fa male a chi è
  nel cerchio e un'onda d'urto ad anello corre per terra fino a 5 m. Si salta.
- **Talpe dei crateri** (dai Crateri): corrono sotto terra, un cumulo di polvere che non si può
  colpire; si fermano sotto un eroe, segnano il cerchio da cui sbucano e lanciano in aria chi ci
  resta dentro. Fuori restano un po' stordite, poi graffiano chi hanno accanto (il settore è segnato
  prima) e si rituffano.
- Al **Lato Nascosto** tutti insieme, a ondate più grandi.
- **Mini-boss**, grandi quasi il doppio e con la corona:
  - **Pulce Regina** (Mare della Tranquillità): ogni tanto un gran balzo, con un cerchio grande dove
    atterra e un'onda da lì; chiama sciami di pulci.
  - **Talpa Gigante** (I Crateri): sbuca con un cerchio più grande e, a turno con l'agguato, corre
    sotto terra lungo una corsia segnata lanciando in aria chi ci resta; a metà vita chiama le talpe.
  - **Golem Antico** (Il Lato Nascosto): due onde di fila e un macigno ad arco a chi sta lontano; a
    due terzi e a un terzo della vita chiama gli sputasassi.
- **Verme dei crateri** (boss della Tana del Verme): vive sotto terra, dove niente lo raggiunge, ed
  esce dalle sei tane dell'arena; prima la tana trema e fuma con un anello rosso attorno.
  - **raffica**: fuori dalla tana tira sassi ad arco agli eroi, ognuno con il suo cerchio (3, 5 o 7
    secondo la fase);
  - **schianto**: con un eroe a portata si alza mentre la corsia verso di lui si segna a terra, poi
    si abbatte lungo la corsia e resta lì con la testa a terra: finché non si ritira i colpi fanno il
    50% in più;
  - **caccia**: si tuffa e insegue sotto terra chi gli ha fatto più male di recente; sotto di lui si
    riempie un cerchio di 2 m ed erutta, lanciando in aria chi è a terra nel cerchio (si scappa o si
    salta). Resta fuori due secondi, poi torna a una tana lontana dagli eroi.
  A due terzi e a un terzo della vita si scelgono le carte, poi ruggisce, chiama le pulci dalle tane
  e diventa più veloce (nell'ultima fase caccia due volte di fila).

### Mostri di Marte

Dalla 0.8. Come sulla Luna, ogni colpo è segnato a terra prima che arrivi.

- **Ragni delle dune** (dalle Dune Rosse): veloci, si avvicinano a zig-zag; a pochi metri si
  impennano, la corsia corta del balzo si segna a terra, e saltano addosso. Dove atterrano lasciano
  una **ragnatela** che rallenta.
- **Diavoletti di polvere** (dalle Dune Rosse): piccoli mulinelli che volano sopra burroni e
  muretti girando attorno agli eroi; al contatto fanno poco male e spingono di lato. Nel vento vanno
  più veloci.
- **Vermi sputasabbia** (da Valles Marineris): sotto la sabbia non si colpiscono (si vede il cumulo
  che si muove); escono a 6–7 m da un eroe, la corsia davanti si segna a terra e sparano un getto di
  sabbia che fa male e spinge indietro (mai dentro un burrone). Restano fuori due secondi, poi si
  rituffano.
- **Rover impazziti** (dal Polo Nord): lenti e resistentissimi; segnano una corsia lunga e caricano
  travolgendo chi ci resta; contro un muro restano storditi e prendono più danni. Da vicino girano il
  **trapano** davanti a sé (il settore si segna prima).
- **Mini-boss**, grandi e con la corona:
  - **Diavolo di polvere** (Le Dune Rosse): un piccolo tornado; segna un cerchio di 4 m attorno a sé
    e risucchia chi ci resta dentro, con tre sassi che gli girano attorno (correndo via si esce,
    anche da una ragnatela, e non porta mai dentro un burrone); chiama i diavoletti.
  - **Ragno gigante** (Valles Marineris): un gran balzo su un cerchio segnato, e dove atterra tre
    ragnatele a ventaglio; chiama i ragni.
  - **Rover corazzato** (Il Polo Nord): due cariche di fila, ognuna con la sua corsia, e il trapano
    a giro intero; a due terzi e a un terzo della vita chiama gli sputasabbia.
- **Fobos e Deimos** (boss del Monte Olimpo): le due lune di Marte diventate mostri. Una è giù
  nell'arena, l'altra in cielo (in alto nello schermo); la vita è una sola.
  - **Fobos**, grande: rotola lungo una corsia segnata e rimbalza una volta sul muro (anche la
    corsia dopo il rimbalzo è segnata); oppure salta e ricade su un cerchio segnato, con l'onda
    d'urto da saltare;
  - **Deimos**, piccola e veloce: tre scatti di fila, ognuno lungo la sua corsia segnata; oppure
    gira su se stessa e spara un anello di schegge lente, ognuna sul suo raggio segnato: si passa
    tra due raggi o si salta;
  - quella in cielo fa cadere **meteoriti**, ognuna con il suo cerchio rosso (meno mentre l'altra
    attacca);
  - **cambio**: dopo due attacchi quella giù vola in cielo e l'altra cade su un cerchio segnato,
    con l'onda; nell'ultima fase dopo ogni attacco;
  - a due terzi e a un terzo della vita si scelgono le carte, poi l'**eclissi**: le lune si
    allineano, il mondo si scurisce, "SI ARRABBIANO!", e da lì sono più veloci e fanno cadere più
    meteoriti.

### Mostri di Venere

Dalla 0.9. Ogni colpo è segnato a terra prima che arrivi; lava, acido e crosta non bruciano i mostri
di Venere.

- **Salamandre** (da Le Cupole): veloci; sulla lava si tuffano e nuotano sotto, dove non si
  colpiscono, ed escono accanto a un eroe. Da vicino la gola si gonfia, il settore davanti si segna a
  terra e soffiano una fiamma di 3 m (un muro la ferma). Anche toccarle fa male.
- **Moscerini** (da Le Cupole): piccoli e in volo; girano attorno all'eroe e pungono uno alla volta.
  Abbattuti lasciano una **nuvoletta di zolfo** che brucia anche chi salta (dopo un attimo: chi ne ha
  appena abbattuto uno ha il tempo di uscirne).
- **Sputacido** (da Baltis Vallis): restano a 6–9 m e dietro un muro girano finché vedono l'eroe;
  lanciano gocce d'acido ad arco sul cerchio dov'è l'eroe (se l'arco è chiuso la goccia cade dal
  cielo), e dove cadono resta una **pozza d'acido** per 5 secondi.
- **Tartarughe** (da Maxwell Montes): lente e resistentissime; fumano dal cratere sul guscio, poi
  eruttano tre bolle di lava, una dopo l'altra, ognuna sul cerchio dov'è un eroe; dove cadono resta
  una **pozza di lava** per 3 secondi.
- **Mini-boss**, grandi e con la corona:
  - **Salamandra di fuoco** (Le Cupole): un soffio largo, segnato prima; oppure si tuffa nel lago e
    riemerge sotto chi le ha fatto più male, su un cerchio segnato (chi ci resta è lanciato, sempre su
    terra sicura).
  - **Fiore d'acido** (Baltis Vallis): da 6–9 m un ventaglio di tre gocce; ogni tre attacchi la
    **pioggia** di sette gocce, ognuna con il suo cerchio, segnate una alla volta (mai davanti a chi
    corre).
  - **Tartaruga montagna** (Maxwell Montes): l'eruzione di cinque bolle; poi si chiude nel guscio e
    **rotola** lungo una corsia segnata; a due terzi e a un terzo della vita chiama uno sputacido.
- **Drago di lava** (boss di Maat Mons): nuota sotto il lago di lava, dove non si colpisce (si vede la
  scia di bolle, anche sotto il ponte).
  - **esce** sulla riva vicino a chi gli ha fatto più danno di recente (altrimenti a turno): un
    cerchio segnato un secondo prima, e chi ci resta prende il colpo ed è lanciato, sempre su terra
    sicura;
  - fuori fa due attacchi: il **soffio** di fuoco (un settore di 8 m segnato un secondo prima; le
    fiamme restano un attimo), la **coda** a clava su chi gli sta dietro (settore segnato), le
    **bolle di lava** ad arco, ognuna sul cerchio di un eroe (tre, quattro o cinque secondo la fase);
    poi si rituffa;
  - a due terzi e a un terzo della vita si scelgono le carte, poi **ruggisce** ("IL DRAGO SI
    INFURIA!", poi "IL DRAGO È FURIOSO!") e fa salire la lava per 8 secondi: la crosta sulla riva
    brucia. Da lì è più veloce;
  - nell'ultima fase, un'uscita su due, **vola** sopra la lotta, dalla parte lontana dalla
    telecamera: lassù non si colpisce (si vede l'ombra a terra), poi **piomba** su un cerchio segnato
    con l'onda d'urto da saltare e resta **stordito** due secondi, prendendo più danni.

### Mostri di Mercurio

Dalla 0.10. Ogni colpo è segnato a terra prima che arrivi; il sole non brucia i mostri, e nessuna
spinta porta un eroe in una crepa.

- **Lucertole** (da Le Rupi): corrono a scatti, più veloci nella vampata del sole. Da vicino tirano
  fuori la **lingua** lungo una corsia corta segnata mezzo secondo prima: chi ci resta prende il colpo
  ed è tirato verso di loro (mai in una crepa o dentro un ostacolo); una lingua alla volta sullo
  stesso eroe.
- **Scintille** (da Le Rupi): rimbalzano come biglie e a ogni rimbalzo puntano l'eroe più vicino;
  pungono toccando (una alla volta sullo stesso eroe) e rimbalzano via. Su Le Rupi le **bobine** le
  caricano (*Abbattete le bobine*).
- **Cristalli** (da Il Terminatore): restano a 7–10 m e dietro un muro girano finché vedono l'eroe;
  segnano una corsia di 10 m e sparano il **raggio** (un muro lo ferma); un raggio alla volta sullo
  stesso eroe.
- **Golem di ferro** (da Le Cavità): lenti e robustissimi; lanciano il **pugno a razzo** lungo una
  corsia segnata, fino a poco oltre il bersaglio, e il pugno torna indietro (tra andata e ritorno c'è
  il tempo per uscirne). Toccarli fa male; dopo si fanno indietro, così nessuno resta chiuso in un
  angolo.
- **Mini-boss**, grandi e con la corona:
  - **Varano del sole** (Le Rupi): la lingua lunga 6 m che tira, segnata un secondo prima; la **coda**
    che gira tutto attorno, su un cerchio segnato; a metà vita chiama tre lucertole.
  - **Prisma** (Il Terminatore): un **ventaglio** di tre raggi (cinque nella vampata), ognuno con la sua
    corsia; ogni tre attacchi un raggio lungo 8 m che **gira** piano, con il settore segnato; a due
    terzi e a un terzo della vita chiama le scintille.
  - **Golem rovente** (Le Cavità): due pugni a razzo di fila; poi per 4 secondi si **arroventa** e
    lascia **pozze di ferro fuso** che bruciano per 3 secondi (mai sotto un eroe); a due terzi e a un
    terzo della vita chiama un golem di ferro.
- **Messaggero alato** (boss di Caloris): vola sopra l'arena, dalla parte lontana dalla telecamera, e
  lassù non si colpisce (si vede l'ombra a terra).
  - **si posa** ai piedi di una delle quattro guglie, vicino a chi gli ha fatto più danno (altrimenti
    agli eroi a turno), mai tre volte di fila alla stessa: il cerchio è segnato un secondo prima e lui
    scende solo alla fine. A terra, dove si colpisce, fa due attacchi: le cinque **piume**, ognuna
    lungo la sua linea segnata fino al primo muro, e la **picchiata** lungo una corsia segnata, che
    colpisce e spinge fuori chi ci resta;
  - a due terzi e a un terzo della vita si scelgono le carte, poi **accelera** ("IL MESSAGGERO
    ACCELERA!") e chiama la **vampata** del sole per 8 secondi: si posa vicino agli eroi, mai
    all'ombra, e dall'ombra si colpisce;
  - nell'ultima fase la picchiata lascia una **scia di luce** che brucia per 2 secondi (mai sotto un
    eroe), e dopo la seconda picchiata resta **stordito** due secondi, prendendo più danni.
  - Battuto, il sole tramonta e "Lesto si unisce a voi!" si legge prima di "MAPPA COMPLETATA!".

### Mostri di Giove

Dalla 0.11. Ogni colpo è segnato a terra prima che arrivi, e nessuna spinta di mostri o boss porta un
eroe nel vuoto. Chi atterra da una corrente ha il tempo di uscire dai segni.

- **Arieti di tempesta** (da Le Fasce): a 4–9 m raspano con lo zoccolo (la corsia lunga 8 m si riempie
  in 0,8 secondi), poi la **carica**: chi ci resta prende il colpo ed è spinto di lato. Contro un muro o
  sul bordo restano storditi un secondo.
- **Meduse del vento** (da Le Fasce): fluttuano piano verso l'eroe più vicino e pungono toccando, una
  alla volta. Le raffiche le portano, ma mai sopra il vuoto. Sulle Fasce nascono dai **nidi**.
- **Anguille dei fulmini** (da Le Aurore): nuotano nelle nubi, dove non si colpiscono; salgono sul bordo
  di un'isola vicino al loro eroe per 2,5 secondi, segnano una corsia di 9 m e sparano il **fulmine** (un
  muro lo ferma), poi tornano sotto. Un fulmine alla volta sullo stesso eroe.
- **Balene delle nubi** (da L'Ovale Bianco): enormi e lente, galleggiano sopra le isole e il vuoto; il
  **soffio** a ventaglio, segnato un secondo prima, colpisce e spinge indietro.
- **Mini-boss**, grandi e con la corona:
  - **Ariete del tuono** (Le Fasce): due cariche su due corsie segnate una dopo l'altra, poi la
    **pestata** su un cerchio segnato, con l'onda d'urto che si salta; a metà vita chiama gli arieti.
  - **Re delle anguille** (Le Aurore): esce dalle nubi ogni volta su un bordo diverso; il suo fulmine
    **salta** dall'eroe più vicino al secondo, lungo corsie segnate insieme; a due terzi e a un terzo
    della vita chiama le meduse.
  - **Balena del temporale** (L'Ovale Bianco): il soffio largo; poi si **tuffa** nelle nubi ed esce sotto
    un eroe, sul cerchio segnato un secondo prima: chi ci resta è lanciato, sempre su terra sicura; a due
    terzi e a un terzo della vita chiama le meduse.
- **Grande Macchia Rossa** (boss): un uragano vivo che gira sopra il vuoto in mezzo all'arena. Il suo
  **vortice** tira piano gli eroi verso di lei, mai nel vuoto (al riparo di una raffica non tira).
  - **L'occhio**: i colpi passano solo quando è aperto, 4 secondi ogni 8–9 (si vede e si sente);
    chiuso, si perdono e i numeri sono grigi.
  - Le **braccia di tempesta**: due settori segnati, poi il colpo, tre volte girando attorno a lei; si
    esce contro il giro o verso l'esterno. I **fulmini**: un cerchio sotto ogni eroe. I **blocchi di
    ghiaccio**: lanciati ad arco sui cerchi segnati.
  - A due terzi e a un terzo della vita si scelgono le carte, poi "LA MACCHIA ROSSA SI GONFIA!" e una
    **raffica** nell'arena per 4 secondi: ci si ripara dietro le rocce. Dopo è più veloce.
  - Nell'ultima fase le braccia sono tre e l'occhio si apre più di rado, ma per 6 secondi.
  - Battuta, l'uragano si calma e "Nembo si unisce a voi!" si legge prima di "MAPPA COMPLETATA!".

### Mostri di Saturno

Dalla 0.12. Ogni colpo è segnato a terra prima che arrivi, e nessuna spinta di mostri o boss porta un
eroe nel vuoto. I blocchi che scivolano fermano i colpi di tutti e fanno male ai mostri: conviene
attirarceli davanti.

- **Pattinatori degli anelli** (da Gli Anelli): girano larghi attorno al loro eroe; poi si abbassano e, 0,8
  secondi dopo, **passano** a tutta velocità lungo la corsia segnata, 9 metri in tutto. Contro un muro o un
  blocco rimbalzano una volta, e il secondo tratto è segnato insieme al primo. Si esce dalla corsia, o si
  salta.
- **Schegge degli anelli** (da Gli Anelli): volano in cerchio attorno all'eroe, come un piccolo anello; una
  alla volta si ferma, brilla e **scatta** attraverso il cerchio. Su Gli Anelli nascono dai **magneti**.
- **Frombolieri di ghiaccio** (da Encelado): da 5–11 metri lanciano un sasso ad arco sul cerchio segnato
  sotto l'eroe; cadendo il sasso si rompe in **tre pezzi**, che cadono due metri più in là, ognuno sul suo
  cerchio. Se ci si avvicina arretrano; dietro un muro alto si è al riparo.
- **Colossi di ghiaccio** (da L'Esagono): lenti e robusti; alzano le braccia e **pestano** il cerchio davanti
  a loro, e mezzo secondo dopo gli **spuntoni** escono lungo la corsia segnata. Sconfitti si rompono in tre
  schegge.
- **Mini-boss**, grandi e con la corona:
  - **Re dei pattinatori** (Gli Anelli): tre passate di fila, ognuna segnata, poi resta senza fiato un secondo
    e mezzo: è il momento di colpirlo. Se l'eroe sta dove nessuna passata arriva, va da lui e gira su se
    stesso, su un cerchio segnato. A metà vita chiama i pattinatori.
  - **Gran fromboliere** (Encelado): cinque sassi in fila che inseguono l'eroe, poi scivola via; a due terzi
    e a un terzo della vita chiama le schegge.
  - **Colosso di Cassini** (L'Esagono): la pestata con tre file di spuntoni a ventaglio; a metà vita perde il
    guscio di roccia ed è più veloce, ma prende più danni; a due terzi e a un terzo della vita chiama le
    schegge.
- **Guardiano degli Anelli** (boss): un gigante di ghiaccio e oro seduto nel vuoto in mezzo all'arena.
  - **Il suo anello**: otto blocchi che gli girano attorno. I colpi si fermano sul blocco che incontrano o
    passano tra due; finché l'anello regge, metà di quello che passa va ai blocchi. Rotti sei blocchi
    l'anello cede ("L'ANELLO È ROTTO!") e il Guardiano resta **scoperto** 5 secondi: ogni colpo fa il 50% di
    danni in più. Poi richiama i blocchi.
  - **Il lancio**: un blocco va e torna lungo una corsia segnata di 12 metri (nell'ultima fase due volte).
    **Le onde**: due anelli che si allargano sull'arena, uno dopo l'altro: si saltano. **La pioggia**: blocchi
    di ghiaccio sui cerchi segnati sotto gli eroi.
  - A due terzi e a un terzo della vita si scelgono le carte, poi "IL GUARDIANO MUOVE I BLOCCHI!": i blocchi
    dell'arena, fermi fino ad allora, cominciano a scivolare, prima due e poi tutti e quattro.
  - Battuto, i suoi blocchi cadono piano e "Anello si unisce a voi!" si legge prima di "MAPPA COMPLETATA!".

### Mostri di Urano

Dalla 0.13. Ogni colpo è segnato a terra prima che arrivi (un po' prima, sotto chi sta sul ghiaccio liscio),
e nessuna spinta di mostri o boss porta un eroe in una gola. Hanno tutti gli artigli e sul ghiaccio liscio
camminano bene, ma spinti ci scivolano: conviene colpirli lì, con un muro alle loro spalle.

- **Lupi del gelo** (da Ariel): cacciano in branco, ognuno da un lato diverso dell'eroe; uno alla volta si
  abbassa e, mezzo secondo dopo, **balza** lungo la corsia segnata. Un lupo con almeno due compagni vicini
  **ulula**: per 5 secondi il branco corre il 30% di più. Colpirlo mentre ulula lo zittisce.
- **Pipistrelli del gelo** (da Ariel): ondeggiano davanti all'eroe come una tenda; uno alla volta si **butta**
  lungo una corsia segnata, morde e risale fuori tiro per un secondo e mezzo. Su Ariel escono dalle **tane**.
- **Pinguini lanciapalle** (da Titania): da 5–10 metri tirano tre **palle di neve**, una dopo l'altra, su tre
  cerchi vicini: chi è preso va più piano per un secondo e mezzo. Se ci si avvicina si buttano sulla pancia e
  scivolano via.
- **Trichechi di metano** (da Miranda): lenti e robusti; da vicino piantano le **zanne** nel cerchio davanti a
  loro, da lontano **scivolano** sulla pancia lungo una corsia di 10 metri, e dietro resta ghiaccio liscio. Se
  finiscono contro un muro restano **storditi** due secondi e prendono il 50% di danni in più.
- **Mini-boss**, grandi e con la corona:
  - **Capobranco** (Ariel): tre balzi di fila, ognuno segnato, poi resta senza fiato un secondo e mezzo: è il
    momento di colpirlo. A due terzi e a un terzo della vita ulula e arrivano i lupi.
  - **Re Pinguino** (Titania): spinge una **palla di neve gigante** che rotola per 14 metri e cresce, oppure
    tira cinque palle in fila; scivola via da chi gli si avvicina. A due terzi e a un terzo della vita chiama
    i pipistrelli.
  - **Gran Tricheco** (Miranda): la scivolata rimbalza due volte (tutti i tratti sono segnati insieme), e lo
    stordisce solo se l'ultimo finisce contro un muro; le zanne fanno partire un'onda da saltare. A metà vita
    chiama i pinguini.
- **Yeti di Metano** (boss), sulla Rupe di Verona:
  - **La valanga**: si appallottola e rotola lungo le corsie segnate, che rimbalzano su quello che incontrano
    (una volta; due nell'ultima fase), lasciando ghiaccio liscio. Nell'arena ci sono quattro **pilastri di
    ghiaccio**: se un tratto finisce contro un pilastro lo yeti resta **stordito** quasi quattro secondi e ogni
    colpo fa il 50% di danni in più. Il trucco è stare davanti a un pilastro e spostarsi in tempo.
  - **Il soffio di metano**: un settore di 7 metri che non fa male ma **chiude nel ghiaccio** chi c'è dentro;
    dietro un pilastro si è al riparo. **Il pestone**: salta sul cerchio segnato e fa partire un'onda da
    saltare; lì il terreno resta gelato. **Le palle di neve**: sui cerchi segnati sotto chi sta lontano.
  - A due terzi e a un terzo della vita si scelgono le carte, poi "LO YETI GELA TUTTO!": grandi chiazze di
    ghiaccio liscio in mezzo all'arena per 20 secondi.
  - Battuto, "Rotolo si unisce a voi!" si legge prima di "MAPPA COMPLETATA!".

### Mostri di Nettuno

Dalla 0.14. Ogni colpo è segnato a terra prima che arrivi, contando la corrente in cui si sta, e nessuna spinta
di mostri o boss porta un eroe in una fossa.

- **Squali delle correnti** (dal Mare di Diamanti): girano attorno all'eroe a quattro metri, con la pinna fuori
  dalla sabbia, poi **saltano** sul cerchio segnato, da 7 metri al massimo; dopo il salto restano spiaggiati
  quasi un secondo. Con la corrente vanno quasi il doppio.
- **Piranha** (dal Mare di Diamanti): un **banco** stretto attorno a un capo, che segna una corsia di 7 metri; poi
  il banco la attraversa tutto. Ogni morso è piccolo, e al più tre per passata. Sulla prima mappa escono dai
  **coralli**.
- **Pesci lanterna** (da Tritone): nuotano a mezz'aria e da 5–10 metri lanciano due **lumi**, uno sotto l'eroe e
  uno dove sta andando: restano accesi un secondo sul loro cerchio, poi scoppiano. Se ci si avvicina spengono la
  lampada e guizzano via.
- **Granchi corazzati** (dalla Macchia Scura): tengono la grande chela verso l'eroe, e **da davanti** i colpi fanno
  un terzo. Da vicino la pestano nel cerchio segnato, e resta **piantata** un secondo e mezzo: è il momento di
  colpirli; da lontano corrono di lato lungo una corsia di 7 metri (la si salta).
- **Mini-boss**, grandi e con la corona:
  - **Squalo Martello** (Il Mare di Diamanti): tre salti di fila, ognuno segnato, poi resta senza fiato un secondo e
    mezzo. A due terzi e a un terzo della vita chiama gli squali.
  - **Gran Lanterna** (Tritone): cinque lumi in fila sotto l'eroe, o un **anello** di lumi attorno a sé con un
    varco, dietro. A due terzi e a un terzo della vita chiama i piranha.
  - **Granchio Reale** (La Macchia Scura): pesta la chela a sinistra, a destra e davanti con un'onda da saltare, poi
    resta piantato quasi due secondi; di lontano corre. A metà vita la **corazza** d'oro si rompe: più veloce,
    ma lo si colpisce da ogni parte.
- **Kraken** (boss), nell'Abisso:
  - Sta sott'acqua, dove niente lo ferisce. Attorno alla fossa spuntano i **tentacoli** (quattro, poi cinque, poi
    sei), e ognuno abbattuto toglie vita anche a lui. Colpiscono uno alla volta (due nell'ultima fase): la
    **frustata** lungo una corsia di 9 metri, la **spazzata** in un settore (si salta), la **presa** sul cerchio
    segnato.
  - **La presa** solleva chi resta nel cerchio per 4 secondi e gli toglie vita piano (mai l'ultima): ci si libera
    **premendo il salto** tante volte, o se un **compagno colpisce il tentacolo**. Chi gioca da solo non è mai
    preso.
  - Abbattuti tutti i tentacoli viene a galla **stordito** per 7 secondi: ogni colpo fa il 50% in più. Poi torna
    giù e i tentacoli rispuntano. Ogni tanto affiora solo con gli occhi e sputa **inchiostro** sui cerchi
    segnati: fa poco male, ma la pozza rallenta (non Marea).
  - A due terzi e a un terzo della vita si scelgono le carte, poi "IL KRAKEN SMUOVE IL MARE!": un tentacolo in più,
    e la corrente comincia a girare attorno alla fossa; ogni tanto cambia verso.
  - Battuto, "Marea si unisce a voi!" si legge prima di "MAPPA COMPLETATA!".

## Contro

![Contro](docs/anteprima_contro.png)

Dalla 0.15: rossi contro blu, due per squadra, da 1 a 4 giocatori sullo stesso schermo o in rete. I posti che
restano li prende il **computer**.

- **COME SI GIOCA? → CONTRO → l'arena** (← →, una per pianeta, tutte aperte) **→ CHI GIOCA?**: ← → l'eroe tra
  quelli sbloccati, ↑ ↓ la squadra (se l'altra è piena si scambia con chi non è ancora pronto), A pronto.
- Due minuti; vince la squadra che **elimina** di più. In parità i supplementari: decide la prima eliminazione.
- Chi cade rientra dopo 3 secondi nella sua base, pieno di vita e intoccabile per 2 secondi o finché non
  colpisce. Un buco o la lava danno un punto agli altri (a chi l'aveva colpito negli ultimi 5 secondi). Chi
  elimina riprende un po' di vita.
- I compagni non si colpiscono, e Marea li guarisce. Chi è rallentato o stordito va piano per un secondo e
  mezzo, senza perdere i comandi.
- Tutti alla pari: livello 1, senza carte; ogni eroe fa agli altri eroi danni tarati apposta. Non si guadagna
  esperienza e non si salva niente.
- L'arena sta tutta nello schermo, 21×15 m, con la novità del suo pianeta:

| Arena | Pianeta | Cosa c'è |
|---|---|---|
| Il Cenote Sacro | Terra | erba alta e cespugli per nascondersi (il computer non mira a chi non vede), il cenote in mezzo |
| Mare della Serenità | Luna | salti altissimi, una terrazza al centro |
| Syrtis Major | Marte | la tempesta di sabbia ogni mezzo minuto, quattro burroni |
| Lakshmi | Venere | il fiume di lava con due ponti |
| Bacino Rembrandt | Mercurio | il sole: all'ombra dei muri! |
| Europa | Giove | le raffiche, e i buchi tra le nubi |
| Mimas | Saturno | due blocchi che vanno su e giù |
| Oberon | Urano | il ghiaccio liscio al centro |
| Proteo | Nettuno | quattro correnti che ogni tanto girano |

- Casse, talismani e bombe tornano da soli.
- In pausa **LASCIA LA PARTITA** passa l'eroe al computer; chi arriva dopo preme A e prende quello del suo
  posto. Alla fine la classifica: A la rivincita, B un'altra arena.

## Cosa si vede a schermo

La telecamera va da 15 a 30 m sullo schermo della console e da 22 a 30 m con l'HDMI collegato
(0.5.1-0.5.2: da 22 a 30 sempre; 0.5: da 15 a 30): quando il gruppo si allarga si vede una zona
intera, e i giocatori non si possono allontanare più di quanto si vede. Distanza e inclinazione si
regolano nella pausa, voce GRAFICA. L'HDMI si controlla ogni
secondo (`/sys/class/extcon/hdmi/state`): attaccarlo o staccarlo in partita cambia solo la visuale
minima; il registro lo dice (righe "HDMI:" e "schermo:").

In alto a sinistra una tessera per ogni giocatore: la faccia del suo eroe nel suo colore, i cuori
delle vite e, sotto, i bonus in corso. In alto a destra, anche nei menu, la **batteria** della console con la
percentuale (il fulmine quando è in carica; rossa e lampeggiante sotto il 15%), letta dal sistema
ogni due secondi. Chi è a terra ha la faccia spenta e una barra rossa che si svuota fino al
rientro; chi ha finito le vite ha la faccia grigia con una X. Accanto: pianeta e mappa, giro, zona
e mostri che mancano; nel Colosseo la vita del boss. Sopra ogni eroe: numero del giocatore, vita,
barra del colpo, barra dello speciale, bombe; sopra i mostri colpiti la loro vita. I numeri
bianchi sono i danni del colpo normale, quelli gialli i danni di speciali e bombe, i rossi i
danni presi, i verdi la vita recuperata.

**SELECT** (pressione breve, giocatore 1) mostra in basso a sinistra fotogrammi al secondo, tempi e
triangoli, e sopra il carico della CPU (tutta, ogni core e quanto ne usa il gioco); in una partita
in rete anche il tempo di andata e ritorno e, su chi si è unito, la scorta di fotogrammi.

## Sonoro

Effetti per colpi, speciali, esplosioni, salti, raccolte, mostri, capsula, cancelli, tempesta,
lava, sole, raffiche, blocchi, ghiaccio, correnti e menu; trentanove musiche: titolo e menu, le arene di Contro, una per ogni mappa della Terra (Egitto, Cina, i Maya,
l'arena di Roma per il boss), della Luna (dalla 0.7: la Tranquillità, i Crateri, il Lato Nascosto,
la tana del verme), di Marte (dalla 0.8: le dune, il canyon, il polo, la lotta con le due lune) e
di Venere (dalla 0.9: le cupole, la valle di lava, i monti, la lotta con il drago), di Mercurio
(dalla 0.10: le rupi, il terminatore tra giorno e notte, le cavità, il volo del messaggero), di Giove (dalla
0.11: il volo sopra le fasce, le aurore, la tempesta bianca, l'uragano), di Saturno (dalla 0.12: gli anelli,
la luna bianca, la tempesta a sei lati, la lotta con il Guardiano), di Urano (dalla 0.13: le valli lisce,
il canyon rosa, la luna spezzata, la lotta con lo yeti), di Nettuno (dalla 0.14: i diamanti,
la luna al contrario, il buio con le sue luci, la lotta con il Kraken) e la vittoria a fine mappa, tutto generato dal gioco mentre gira. I suoni lontani dal
centro dello schermo si sentono più a sinistra o a destra e più piano. In pausa e durante la scelta
delle carte la musica si abbassa. Volumi da 0 a 10 nella pausa, voci **MUSICA** (di partenza 6) e
**EFFETTI** (8): ← → cambiano di uno, A sale e dopo 10 torna a 0.

Le musiche della 0.5 sono più leggere di quelle della 0.4 e stanno sotto gli effetti: chi aveva
abbassato molto la musica la rialzi a 4-5.

## Salvataggi

Il gioco salva da solo nella cartella dei salvataggi di RetroArch: sulla console
`/mnt/mmc/saves_RA/Pupazzi/` con la configurazione di serie (`/mnt/sdcard/saves_RA/...` con la
seconda scheda), dove stanno anche i salvataggi degli altri giochi, fuori da APPS (che un
aggiornamento della MOD svuota); se non si potesse usare, in `pupazzi/out/`. Il percorso esatto è
nella riga "salvataggio:" del registro. Dalla 0.5.3 i file sono due tipi:

- `pupazzi.sav`: le impostazioni di questa console (mira di ogni controller, volumi, lingua e,
  dalla 0.5.6, la GRAFICA: distanza e inclinazione della telecamera, antialias, risoluzione,
  dettagli, margine TV);
- `partita1.sav` ... `partita4.sav`: le quattro partite (nome, mappe aperte e giro di ogni
  pianeta, stelle di ogni mappa nel giro in corso, tempo di gioco e, dalla 0.5.6, l'identità della
  partita, `id=`, che prende la prima volta che si gioca in rete). Un posto libero è un file che
  non c'è. DUPLICA dà alla copia un'identità nuova: da lì è una partita a sé.

Si scrive a fine mappa, quando si chiude la pausa dopo aver cambiato qualcosa, quando si cambia
lingua o nome e all'uscita, sempre in modo sicuro (prima un file a parte, poi lo scambio:
se la console si spegne a metà resta quello di prima). I file sono di testo e spiegano da soli cosa
contengono; un file in cui non c'è niente di valido, o che la scheda non riesce a leggere, si vede
come ILLEGGIBILE: caricandolo si riparte da zero e il file vecchio resta da parte come
`partitaN.sav.illeggibile` (non si cancella mai: se non lo si riesce a mettere da parte la partita
non si scrive). Per liberare un posto basta eliminarlo dal gioco (o cancellare il file).

La prima volta la partita della 0.5.2 (o della 0.4) diventa la **partita 1**, con tutti i progressi;
in `pupazzi.sav` i dati vecchi restano (una 0.5.2 rimessa sulla console li ritrova) e la riga
`salvataggi=1` dice che sono già stati presi: se poi si eliminano tutte le partite non tornano.
Se la partita 1 non si riesce a scrivere resta `salvataggi=0` e si riprova all'avvio dopo.
Con un salvataggio della 0.4 restano mira, antialias e volumi e la Terra riparte dalla prima
mappa. Nel gioco in rete scrive la console che ha creato la partita e, se lo sceglie, chi si unisce
(vedi **Gioco in rete**).

Dalla 0.6 ogni partita tiene anche l'esperienza degli eroi (`esperienza.astro=...`, una riga per
eroe, solo se maggiore di zero); i salvataggi di prima valgono come sono, con tutti gli eroi al
livello 1.

## Lingue

La lingua si sceglie dalla prima schermata (voce LINGUA, con il mappamondo) e vale per tutto:
menu, carte, messaggi in partita, nomi delle mappe di serie e dei pianeti; i nomi degli eroi sono
trascritti in cinese, giapponese e hindi. Restano in italiano il registro e gli errori delle mappe
personalizzate (come il loro formato). Nel menu dei comandi di RetroArch i tasti hanno i nomi nella
lingua scelta (in inglese per cinese, giapponese e hindi, che i caratteri di RetroArch di solito non
hanno).

Tutti i testi stanno in `lang/`: `testi.txt` quelli di tutto il gioco, `terra.txt` (e così via) quelli di
ogni pianeta; un blocco per testo con l'italiano e le sei traduzioni:
per correggere una traduzione si cambia lì, poi `python3 tools/make_lang.py` (rigenera
`src/engine/lang_data.h` e controlla che non manchi nulla e che i `%d` siano gli stessi) e, se ci sono
caratteri cinesi, giapponesi o parole hindi nuove, `python3 tools/make_font.py` (vedi **Compilare**).

## Mappe personalizzate

Ogni mappa è un file di testo con una griglia di caratteri: le istruzioni sono in
`maps/LEGGIMI.txt` (e sulla console in `pupazzi/mappe/LEGGIMI.txt`), compresa la riga `stile:`
che sceglie l'aspetto (piramidi, muraglia, chichenitza, colosseo; sulla Luna tranquillita, crateri,
lato_nascosto, tana; su Marte dune, canyon, polo, olimpo; su Venere cupole, vallis, maxwell,
maat; su Mercurio rupi, terminatore, cavita, caloris; su Giove fasce, aurore, ovale, macchia; su Saturno
anelli, encelado, esagono, cassini; su Urano ariel, titania, miranda, verona; su Nettuno diamanti,
tritone, macchia_scura, abisso). Per provarne una modificata:

    ./deploy.sh mappa terra1.txt        # la mette sulla console, al posto di quella di serie
    ./deploy.sh togli-mappa terra1      # torna quella di serie

Se la mappa ha un errore il gioco usa quella di serie e il menu delle mappe dice cosa non va.
Dalla 0.5.1 il gioco controlla anche che la mappa sia chiusa e tutta giocabile: bordo di muri,
zone che si toccano solo ai cancelli, ogni casella raggiungibile a piedi, cenote lontani da
partenze e cancelli (le regole sono in `LEGGIMI.txt`). Una copia di `terra2.txt` o `terra3.txt`
fatta con la 0.5 è un'altra mappa (dalla 0.5.1 la 2 è la Muraglia e la 3 Chichén Itzá): va tolta.

Dalla 0.6 una mappa può avere un **compito** in una zona (`compito 2: abbatti` con le caselle `K`,
`compito 2: resisti 60`, `compito 2: scorta` con il carro `k` e i binari `:`) e un **mini-boss**
alla fine (`miniboss: scorpione`, `guerriero` o `scarabeo`): le regole sono in `maps/LEGGIMI.txt`.
Le mappe senza queste righe funzionano come prima.

Dalla 0.7 la riga `mondo: luna` fa una mappa della Luna: gravità bassa, le caselle `O` crepacci
invece di cenote, i mostri `pulce`, `talpa`, `sputasassi` e `golem` (mini-boss `pulce`, `talpa` o
`golem`), il boss `verme` con le sue tane (caselle `V`, solo nell'arena). Se una parola non è del
pianeta della mappa, il menu delle mappe elenca quelle giuste.

Dalla 0.8 la riga `mondo: marte` fa una mappa di Marte: le caselle `O` burroni, i mostri `ragno`,
`sputasabbia`, `diavoletto` e `rover` (mini-boss `diavoletto`, `ragno` o `rover`), il boss
`fobos_deimos`, e le tempeste con la riga `tempesta: OGNI DURATA` (in secondi; di serie quelle
dello stile, `tempesta: no` per toglierle).

Dalla 0.9 la riga `mondo: venere` fa una mappa di Venere: le caselle `L` lava, `A` acido e `l` crosta
(c'è sempre una strada a piedi senza), `O` voragini, i mostri `salamandra`, `sputacido`, `moscerino`
e `tartaruga` (mini-boss `salamandra`, `sputacido` o `tartaruga`), il boss `drago` (nell'arena con il
lago di lava), e la lava che sale con la riga `piena: OGNI DURATA` (in secondi; di serie quella dello
stile, `piena: no` per toglierla).

Dalla 0.10 la riga `mondo: mercurio` fa una mappa di Mercurio: le caselle `n` lato della notte
(ombra che non se ne va mai), `O` crepe, i mostri `lucertola`, `cristallo`, `scintilla` e
`golem_ferro` (mini-boss `lucertola`, `cristallo` o `golem_ferro`), il boss `messaggero` (l'arena
deve avere almeno quattro guglie di muro, con due caselle di arena libera attorno: il gioco lo
controlla), e il sole con la riga `sole: OGNI DURATA` (in secondi; di serie quello dello stile,
`sole: no` per toglierlo). La riga `sole:` va anche sulle mappe degli altri pianeti, che allora
hanno un'ombra e un cielo di ripiego.

Dalla 0.11 la riga `mondo: giove` fa una mappa di Giove: le caselle `O` vuoto delle nubi, `^` correnti
ascensionali (per ogni corrente una riga `corrente: X Z` con la colonna e la riga dove atterra,
nell'ordine: il gioco controlla che porti a un'altra isola, su terra sicura), i mostri `ariete`,
`anguilla`, `medusa` e `balena` (mini-boss `ariete`, `anguilla` o `balena`), il boss `macchia` (la `B` in
mezzo al vuoto, con l'anello di terra attorno: il gioco lo controlla), e le raffiche con la riga
`raffica: OGNI DURATA` (in secondi; di serie quelle dello stile, `raffica: no` per toglierle), che va
anche sulle mappe degli altri pianeti.

Dalla 0.12 la riga `mondo: saturno` fa una mappa di Saturno: le caselle `O` vuoto, i mostri `pattinatore`,
`fromboliere`, `scheggia` e `colosso` (mini-boss `pattinatore`, `fromboliere` o `colosso`), il boss
`guardiano` (la `B` in mezzo al vuoto, come la macchia), e una riga `blocco: X1 Z1 X2 Z2` per ogni blocco che
scivola (la casella a nord-ovest del blocco, largo 2 x 2, a un capo e all'altro; al massimo 8 per mappa): il
gioco controlla che la sua strada sia libera, lontana dal vuoto, dai cancelli e dalle uscite dei mostri, e
che non chiuda nessun passaggio. I blocchi vanno anche sulle mappe degli altri pianeti.

Dalla 0.13 la riga `mondo: urano` fa una mappa di Urano: le caselle `i` ghiaccio liscio (ad almeno due caselle
da ogni buco: il gioco lo controlla; vanno anche sulle mappe degli altri pianeti), `O` gole, i mostri `lupo`,
`pinguino`, `pipistrello` e `tricheco` (mini-boss `lupo`, `pinguino` o `tricheco`), il boss `yeti` (l'arena deve
avere almeno quattro pilastri di muro, con le regole delle guglie di Mercurio).

Dalla 0.14 la riga `mondo: nettuno` fa una mappa di Nettuno: le caselle `>`, `<`, `u` e `d` sono le correnti verso
est, ovest, nord e sud (ad almeno due caselle da ogni buco: il gioco lo controlla; vanno anche sulle mappe degli
altri pianeti), la riga `marea: 40` le fa girare ogni 40 secondi (da 15 a 120) e `marea: no` non le fa girare mai, `O`
sono le fosse, i mostri `squalo`, `lanterna`, `piranha`, `granchio` e `tentacolo` (mini-boss `squalo`, `lanterna` o
`granchio`), il boss `kraken` (la `B` nella fossa in mezzo all'arena).

## Gioco in rete

Dalla 0.5.4 fino a 4 console giocano la stessa partita, ognuna con il suo schermo e la telecamera
sul suo eroe, nella **stessa rete Wi-Fi** (il router non deve isolare i dispositivi tra loro).

- Su una console: **GIOCO IN RETE → CREA UNA PARTITA**, poi il salvataggio con cui giocarla (uno
  vuoto: NUOVA PARTITA, con il nome). Si apre la **sala d'attesa** con i quattro posti.
- Sulle altre: **GIOCO IN RETE → UNISCITI A UNA PARTITA**: compaiono le partite trovate (nome,
  pianeta e giro, console già dentro); A su quella giusta. Dalla 0.5.6 il gioco chiede
  **SALVARE LA PARTITA ANCHE SU QUESTA CONSOLE?** (A sì, B no) e dice dove andrebbe: nel
  salvataggio che ce l'ha già (le volte dopo si aggiorna sempre quello), oppure nel primo posto
  libero; con i quattro posti pieni, dopo il sì si sceglie quale sostituire (con conferma). Nella
  sala d'attesa una riga ricorda dove si salva. Ognuna prende il primo posto libero tra i giocatori
  e il suo colore.
- Chi ha creato la partita la fa cominciare con A (B la annulla). Da lì è come sullo stesso
  schermo: Come si gioca?, la mappa, gli eroi (ognuno col suo pad), le carte, la pausa (la apre e
  la chiude chiunque, per tutti). Un giocatore per console; il riquadro bianco attorno alla tessera
  è il proprio eroe, e ai bordi dello schermo le frecce dicono dove sono i compagni.
- I **progressi** (mappe, stelle, giri) si salvano sulla console che ha creato la partita, sul
  salvataggio scelto. Le altre giocano con quelli; chi ha risposto no tiene i suoi salvataggi
  com'erano, chi ha risposto sì ha la partita anche nel suo posto, aggiornata insieme (a fine mappa,
  all'uscita). Se nel frattempo su quella console la stessa partita è andata più avanti da sola
  (per esempio ha raggiunto la Luna), quello che ha in più resta: per ogni pianeta un giro più
  avanti vince tutto, nello stesso giro valgono le mappe aperte più avanti e le stelle di tutte e
  due. Le impostazioni della pausa (mira, GRAFICA, volumi) restano di ogni console.
- Se una console esce o si spegne, il suo eroe lascia la partita e gli altri continuano ("GIOCATORE
  N È USCITO"); se esce quella che l'ha creata, le altre tornano al titolo. Chi ha creato la
  partita, se resta solo, continua da solo. In COME SI GIOCA? B chiede se finire la partita in rete
  per tutti.
- Serve la stessa versione del gioco e le stesse mappe (anche quelle personalizzate): altrimenti la
  partita compare ma non si entra, e la pagina dice perché. In una partita già cominciata non si
  entra; l'indirizzo non si scrive a mano (le partite si trovano da sole). Sotto il pannello
  l'indirizzo di questa console nella rete.

Come funziona: chi ha creato la partita raccoglie a ogni fotogramma i comandi di tutti e li manda
alle altre console, che fanno la stessa partita bit per bit (porte UDP da 55410 a 55419). Le altre
tengono qualche fotogramma di scorta per assorbire gli scatti della Wi-Fi: i loro comandi arrivano
al gioco con il tempo di andata e ritorno più la scorta (in casa 40-60 ms). Se una console resta
indietro compare "rete lenta"; il simbolo della Wi-Fi sulla tessera di un compagno vuol dire che la
sua console non risponde da un po'.

Dalla 0.6 in rete si gioca con i **livelli degli eroi** di chi ha creato la partita; l'esperienza
si salva sulla sua console e su quelle che hanno scelto di salvare la partita anche lì (per ogni
eroe resta il valore più alto). Con la 0.6 giocano in rete solo console alla 0.6.

## Altre console come controller

Sulla console che fa girare il gioco non c'è nulla da impostare. Sulle altre console, in Remote
RetroPad, oltre all'IP della console principale va scelta la porta:

| Giocatore | Porta |
|---|---|
| 1 | 55400 |
| 2 | 55401 |
| 3 | 55402 |
| 4 | 55403 |

Dalla 0.5 queste porte le apre il gioco e non più RetroArch (`run.sh` tiene spento il suo Remote
RetroPad; sulle altre console non cambia nulla): a ogni fotogramma il gioco legge tutti i comandi
arrivati. RetroArch ne leggeva uno solo e con le levette in movimento restava sempre più indietro:
il personaggio continuava a muoversi da solo. Il registro dice quali porte sono aperte (o perché
una non si apre), da dove arriva il primo comando di ogni giocatore e, a fine sessione, quanti ne
sono arrivati ("comandi dalla rete giocatore 2: ..."). Dopo una pausa di RetroArch i comandi
arrivati nel frattempo si scartano: i controller ripartono da fermi.

Se un controller resta bloccato sullo stesso comando per 30 secondi (per esempio un tasto rimasto
"premuto" per la rete), il suo personaggio si ferma finché non arrivano comandi nuovi.

Prove senza una seconda console: dal PC `python3 tools/remote_send.py 192.168.1.228 2 "lx=1@0-2"`
fa da Remote RetroPad del giocatore 2 (levetta sinistra tutta a destra per 2 secondi); `make
test-remote` prova i comandi dalla rete con il frontend di prova (`PUPAZZI_REMOTO=0` non apre le
porte, `PUPAZZI_REMOTO_PORTA` cambia la prima).

## Registri

    ./deploy.sh risultati

Scarica tutto in `risultati/<data>/` e prepara `DA_MANDARE.txt`, l'unico file che serve in caso di
problemi. Il registro dice anche, la prima volta, se dalle levette di ogni giocatore arriva qualcosa
("levetta destra ricevuta"): se la mira non funziona su un controller, si capisce da lì. A fine
sessione, per ogni levetta destra usata: fin dove arriva su ogni asse, quanto si muove da ferma al
centro, quanto trema tenuta inclinata e la mira scelta (righe "levetta destra giocatore N").
All'avvio scrive se l'antialias c'è e in che modo (righe "GL: antialias ..."), poi ogni cambio
fatto dalla pausa. Dalla 0.4: dove sta il salvataggio (riga "salvataggio:"), le carte proposte e
prese, gli esploratori salvati, le stelle di ogni mappa ("stelle della mappa N: ...") e le mappe che
si aprono; ogni 10 secondi, nella riga "stato", quanto costa il sonoro ("audio": millisecondi per
fotogramma, voci che suonano e suoni scartati perché ce n'erano troppi insieme). Dalla 0.5: le vite
perse e quelle rimaste (anche nella riga "stato"), le zone rifatte, le mappe ricominciate da capo
e perché, il giro che si apre, e i comandi arrivati dalle altre console. Dalla 0.5.1: chi cade
nel cenote ("giocatore N caduto nel cenote") e le mosse del gladiatore. Dalla 0.5.4: il gioco in
rete (righe "rete:": partite trovate, chi entra ed esce, ogni 150 fotogrammi andata e ritorno,
comandi ripetuti o saltati, scorta e volte rimasti senza fotogrammi), i bonus presi e il passaggio
dell'antialias da 8 a 4 campioni. Dalla 0.5.6: i cambi della GRAFICA (righe "grafica:") e della
risoluzione, le carte al gladiatore ("boss: perso un terzo della vita"), l'identità della partita
in rete e, su chi si unisce, dove la salva ("si salvera' anche qui, nel posto N").

## Sul PC

Su un PC Linux con RetroArch, dalla cartella dell'archivio della release (o dopo `make dist`):

    retroarch -L dist/pc/pupazzi_libretro.so

Serve un pad: la mira è sulla levetta destra. Il PC può entrare nelle partite in rete con le console.

## Compilare

    make             # core per questo PC, frontend e programmi di prova (serve solo g++)
    make test        # prove automatiche (testi delle lingue: make_lang.py e test_lang; mira e carte: test_aim;
                     # salvataggi: test_save; vite e giri: test_rules; mappe chiuse e giocabili: test_maps;
                     # gladiatore: test_boss)
    make test-gl     # prove del renderer GPU su un OpenGL ES software (Mesa)
    make test-audio  # prove del sonoro; scrive ogni suono e ogni musica in build/wav/ per ascoltarli
    make test-net    # gioco in rete: più copie del gioco su questo PC (perdite, ritardi, uscite, rifiuti)
    make test-remote # comandi dalle altre console (Remote RetroPad) con il frontend di prova

Le prove sono in `tests/` e usano doctest (`third_party/doctest/`): ogni programma è un elenco di casi
(`TEST_CASE`) che girano in ordine e scrivono ogni controllo ("ok" o "ERRORE"); alla fine doctest
conta casi e controlli, e il programma esce con errore se uno non passa. Con `-ltc` un programma
elenca i suoi casi, con `-tc="..."` ne fa solo alcuni (attenzione: alcuni continuano dalla partita
lasciata dal caso prima).

Il frontend di prova registra anche il sonoro di una partita: `build/native/host
build/native/pupazzi_libretro.so --frames 3600 --wav partita.wav`.

Per la console serve zig come compilatore incrociato (provato con la versione 0.16.0):

    python3 -m venv .zig && .zig/bin/pip install ziglang==0.16.0
    make dist ZIG=".zig/bin/python -m ziglang"     # ARM 32 e 64 bit e PC, pronti in dist/

(Con zig 0.17 la build a 32 bit non passa il controllo di `memset`: serve proprio la 0.16.0, la
stessa della CI.)

Le verifiche più lunghe, che la CI non fa, sono script in `tools/verifica/` (servono clang, qemu-user
e i pacchetti `libc6-armhf-cross` e `libc6-arm64-cross`):

    tools/verifica/stessa_partita.sh   # stessa partita su gcc, clang, PC, ARM32 e ARM64 (qemu)
    tools/verifica/rete_arm.sh         # gioco in rete tra questo PC e i core ARM della console
    tools/verifica/sanitizer.sh        # AddressSanitizer e UBSan su prove, partite e rete
    tools/verifica/campagna.sh         # la campagna giocata da 1, 2 e 4 giocatori automatici
    tools/verifica/riferimento.sh      # immagini, sonoro e registri di una versione, da confrontare con un'altra
    tools/verifica/console.sh          # lo script di avvio nel RetroArch a 32 bit della console, emulato (serve una copia del firmware)
    tools/verifica/foto.sh             # immagini del gioco da comandi scritti
    tools/verifica/tutto.sh            # tutte le verifiche di una versione, una dopo l'altra

`dist/` non è nel repository: è nell'archivio di ogni release (vedi **Pubblicare una versione**).

I caratteri dell'interfaccia (`src/engine/font_hud.h` e `src/engine/font_hud_data.h`) e i testi (`src/engine/lang_data.h`)
sono già generati. Per rifarli: `python3 tools/make_lang.py` e `python3 tools/make_font.py`, che
vuole Pillow con raqm, `pip install uharfbuzz freetype-py` e i caratteri Noto Sans CJK del sistema
(pacchetto `fonts-noto-cjk`, oppure la cartella in `PUPAZZI_NOTO_CJK`).

## Pubblicare una versione

Le release si fanno da GitHub (GitHub Actions, `.github/workflows/`):

1. Nel codice: il numero in `src/game/game.h` (`PUPAZZI_VERSION`) e la sezione della versione in
   `CHANGELOG.md` (le note della release vengono da lì).
2. Andrea crea la release, con un comando solo:

       gh release create v0.5.5 -R AndreaMarangione/Pupazzi --target main --title "Pupazzi 0.5.5" --notes ""

3. GitHub compila (console 32 e 64 bit e PC), fa le prove, prepara `pupazzi-VERSIONE-BUILD.tar.gz`
   (sorgenti più `dist/`) e lo allega alla release con l'anteprima (`docs/anteprima.png`) e le note.
   Se qualcosa non va la release resta senza file e il motivo è nella pagina **Actions**; si rifà
   con **Run workflow** su **Release**, indicando il tag.

A ogni modifica su `main` la CI (**CI** in **Actions**) compila e fa tutte le prove; il pacchetto
`dist/` di quella build si scarica dalla pagina dell'esecuzione.

## Com'è fatto

Le cartelle, i livelli e gli schemi usati (Model-View, Observer, State, Strategy) sono spiegati in
[docs/ARCHITETTURA.md](docs/ARCHITETTURA.md). File per file:

| File | Contenuto |
|---|---|
| `src/platform/core.cpp` | interfaccia libretro: fotogrammi, comandi (anche dalle altre console), pausa, uscita, opzioni, riquadro delle prestazioni, registro |
| `src/platform/plat.cpp`, `sysinfo.cpp` | registro e orologio; batteria e carico della CPU letti da `/sys` e `/proc` |
| `src/game/game.h` | l'API del gioco per il core: partita, eventi, gioco in rete |
| `src/game/save.cpp` | salvataggi: impostazioni in `pupazzi.sav`, quattro partite; lettura tollerante, scrittura atomica |
| `src/game/sim/game.cpp` | la partita: campagna, giri, zone, ondate, cancelli, vite, stelle, impronta |
| `src/game/sim/player.cpp` | eroi: movimento, mira, colpi, speciali, bombe, cadute e rientri, ingresso e uscita |
| `src/game/sim/combat.cpp` | colpi, danni, esplosioni, bombe, talismani, casse e capsula, esploratore, bonus |
| `src/game/sim/monsters.cpp` | quello che hanno in comune i mostri: comparsa, bersaglio, passi, percorsi, mini-boss, fuga |
| `src/game/sim/registry.h`, `sim/worlds/registry.cpp` | il registro dei pianeti: tabelle di pianeti (gravità), stili delle mappe, mostri e boss |
| `src/game/sim/worlds/terra.cpp` | mostri, mini-boss e Gladiatore della Terra (un file per pianeta) |
| `src/game/sim/worlds/luna.cpp`, `luna_verme.cpp` | (0.7) mostri e mini-boss della Luna, il verme dei crateri (contratto: `docs/pianeti/luna.md`) |
| `src/game/sim/worlds/marte.cpp`, `marte_lune.cpp`, `sim/storm.cpp` | (0.8) mostri e mini-boss di Marte, Fobos e Deimos; le tempeste di sabbia (contratto: `docs/pianeti/marte.md`) |
| `src/game/sim/worlds/venere.cpp`, `venere_drago.cpp`, `sim/lava.cpp` | (0.9) mostri e mini-boss di Venere, il drago di lava; lava, acido e crosta che bruciano, la lava che sale, le pozze (contratto: `docs/pianeti/venere.md`) |
| `src/game/sim/worlds/mercurio.cpp`, `mercurio_messaggero.cpp`, `sim/sun.cpp` | (0.10) mostri e mini-boss di Mercurio, il Messaggero alato; il sole che brucia fuori dall'ombra e la sua ombra (contratto: `docs/pianeti/mercurio.md`) |
| `src/game/sim/worlds/giove.cpp`, `giove_macchia.cpp`, `sim/storm.cpp` | (0.11) mostri e mini-boss di Giove, la Grande Macchia Rossa; le raffiche (contratto: `docs/pianeti/giove.md`) |
| `src/game/sim/worlds/saturno.cpp`, `saturno_guardiano.cpp`, `blows.h`, `sim/slide.cpp` | (0.12) mostri e mini-boss di Saturno, il Guardiano degli Anelli; i colpi segnati prima, in comune con Giove; i blocchi che scivolano (`docs/pianeti/saturno.md`) |
| `src/game/sim/worlds/urano.cpp`, `urano_yeti.cpp`, `urano_gelo.cpp` | (0.13) mostri e mini-boss di Urano, lo yeti; il ghiaccio liscio, il gelo che blocca, le palle di neve, Rotolo (`docs/pianeti/urano.md`) |
| `src/game/sim/worlds/nettuno.cpp`, `nettuno_kraken.cpp`, `nettuno_mare.cpp` | (0.14) mostri e mini-boss di Nettuno, il Kraken; le correnti e la marea, la presa dei tentacoli, l'inchiostro, Marea (`docs/pianeti/nettuno.md`) |
| `src/game/sim/cards.cpp` | carte: proposte ed effetti (scudo, vita extra, bruciature, vapore) |
| `src/game/sim/flow.cpp` | percorsi dei mostri attorno agli ostacoli |
| `src/game/sim/level.cpp`, `maps.cpp` | mappe: lettura del testo, zone, collisioni, elenco delle mappe |
| `src/game/sim/bot.cpp` | giocatori automatici, solo per le prove |
| `src/game/screens/` | le schermate, una per file (titolo, salvataggi, tastiera per il nome, lingua, gioco in rete, modalità, mappe, eroi, fine mappa), la pausa e la scelta delle carte; `screens.cpp` ha la tabella delle schermate |
| `src/game/view/view.cpp`, `camera.cpp` | la vista di questa console: telecamera, da dove vengono i suoni, musica |
| `src/game/view/game_draw.cpp` | animazioni, oggetti da disegnare, HUD con le tessere dei giocatori |
| `src/game/view/models.cpp` | modelli in stile cartone con il contorno scuro: eroi, colpi, oggetti, segni a terra |
| `src/game/view/level_mesh.cpp` | geometria comune delle mappe: terreno morbido, bordi, acqua, cancelli, paesaggio attorno |
| `src/game/view/worlds/` | l'aspetto di ogni pianeta: tabelle (`looks.cpp` creature e colpi, `styles.cpp` stili delle mappe); `terra.cpp` mostri e Gladiatore della Terra, `terra_styles.cpp` i suoi quattro stili; `luna.cpp`, `luna_verme.cpp`, `luna_styles.cpp`, `luna_sasso.cpp` la Luna (0.7); `marte.cpp`, `marte_lune.cpp`, `marte_styles.cpp` Marte (0.8); `venere.cpp`, `venere_drago.cpp`, `venere_styles.cpp` Venere (0.9); `mercurio.cpp`, `mercurio_messaggero.cpp`, `mercurio_styles.cpp` Mercurio (0.10); `giove.cpp`, `giove_macchia.cpp`, `giove_styles.cpp` Giove (0.11); `saturno.cpp`, `saturno_guardiano.cpp`, `saturno_styles.cpp` Saturno (0.12); `urano.cpp`, `urano_yeti.cpp`, `urano_styles.cpp` Urano (0.13); `nettuno.cpp`, `nettuno_kraken.cpp`, `nettuno_styles.cpp` Nettuno (0.14) |
| `src/engine/glr.cpp`, `swr.cpp` | renderer OpenGL ES 2 con antialias (console) e software (riserva e prove) |
| `src/engine/hud.cpp`, `font_hud.h` | testi (latino, cinese, giapponese, hindi), disegni (cuori, facce degli eroi, stelle) e forme (pannelli con gli angoli tagliati, aloni, sfumature) sopra l'immagine, uguali nei due renderer; caratteri generati da `tools/make_font.py` in `font_hud_data.h` |
| `src/engine/ui.cpp` | stile dell'interfaccia (Orbita, colori Tramonto): pannelli, voce scelta, titoli, tasti, piede dei menu, margine per i televisori |
| `src/engine/lang.cpp`, `lang/` | lingue: i testi in 7 lingue, comuni in `testi.txt` e di ogni pianeta nel suo file (`src/engine/lang_data.h`, generato da `tools/make_lang.py`) |
| `src/engine/audio.cpp` | sonoro: sintetizzatore, sequenziatore delle musiche, mixer con limitatore |
| `src/engine/sounds/` | effetti e musiche: `comune.cpp` di tutto il gioco, `terra.cpp` della Terra, `luna.cpp` della Luna (un file per pianeta) |
| `src/engine/mesh.cpp`, `vmath.h`, `dmath.h` | mesh, matematica, trigonometria uguale su ogni processore |
| `src/net/net.cpp` | gioco in rete: ricerca delle partite, sala d'attesa, comandi di tutti a ogni fotogramma, controllo dell'impronta |
| `maps/` | le mappe di serie (incorporate nel core da `tools/embed_maps.sh`) |
| `tools/host.cpp` | frontend libretro minimo per le prove |
| `tests/test_aim.cpp` | prove della mira (direzione, soglia, tremolio, scatti, rilascio, ventagli, pausa) e delle carte |
| `tests/test_rules.cpp` | prove di vite, zone e mappe da capo, rientri, giri e stelle, mappe aperte, bonus, cancelli |
| `tests/test_maps.cpp` | prove delle mappe: chiuse, tutte giocabili, niente passaggi tra le zone (anche saltando e spinti), cenote |
| `tests/test_boss.cpp` | prove del gladiatore: inseguimento, fendente, carica, stordito, giavellotti, fasi, niente blocchi |
| `tests/test_luna_mostri.cpp`, `test_luna_boss.cpp` | (0.7) prove dei mostri, dei mini-boss e del verme della Luna: ogni colpo segnato prima, chi esce dal segno non è colpito, mai bloccati, battuti dai giocatori automatici |
| `src/game/sim/duel.cpp`, `src/game/screens/contro.cpp`, `tests/test_contro.cpp` | (0.15) Contro: i doppi degli eroi che i colpi degli avversari trovano, la partita, le squadre; la scelta dell'arena e la classifica; le prove (chi colpisce chi, rientri, supplementari, arene specchiate, nessuna base favorita) |
| `tests/test_save.cpp` | prove dei salvataggi: file rotti, troncati, enormi, chiavi sconosciute, salvataggi della 0.4 e della 0.5.2, partite nuove, copiate, eliminate |
| `tests/test_lang.cpp` | prove delle lingue: ogni testo in ogni lingua si disegna, a capo e puntini (anche cinese, giapponese, hindi) |
| `tests/test_audio.cpp` | prove del sonoro: livelli, picchi, voci, tempi, equilibrio musica/effetti; scrive i WAV |
| `tests/test_raster.cpp` | prova del renderer software: ogni pixel di una stanza chiusa disegnato una volta sola |
| `tests/test_netin.cpp` | prove dei comandi che arrivano a chi ha creato la partita in rete |
| `tests/test_net.sh` | prove del gioco in rete con più copie del gioco (stessa partita bit per bit, perdite e ritardi, uscite, rifiuti, dai menu) |
| `tests/test_gl.sh` | prove del renderer GPU su Mesa (stesse immagini del software, antialias) |
| `tests/test_sys.cpp` | prove di batteria e carico della CPU con una `/sys` e una `/proc` finte |
| `tools/remote_send.py`, `tests/test_remote.py` | finto Remote RetroPad e prove dei comandi dalla rete |
| `console/`, `deploy.sh` | voce di menu, script di avvio, icona; installazione dal PC |

Variabili d'ambiente del core, per le prove: `PUPAZZI_RENDERER` (`gpu`, `software`), `PUPAZZI_RES`
(`320`, `640`, `960`, `1280`: fissa la risoluzione al posto di quella della GRAFICA), `PUPAZZI_BOT=n` (i primi n giocatori li guida il computer),
`PUPAZZI_MAPPA=n` (si parte subito dalla mappa n, 1-45: da 5 a 8 la Luna, da 9 a 12 Marte, da 13 a 16 Venere, da 17 a 20 Mercurio, da 21 a 24 Giove, da 25 a 28 Saturno, da 29 a 32 Urano, da 33 a 36 Nettuno, da 37 a 45 le arene di Contro), `PUPAZZI_GIOCATORI`, `PUPAZZI_PERSONAGGI` (una cifra per giocatore: 0 Astro ... 4 Lesto, 5 Nembo)
(per esempio `0123`), `PUPAZZI_FRAMES=n`, `PUPAZZI_PERF=1`, `PUPAZZI_HUD` (`0`, `fisso`),
`PUPAZZI_TRACE` (stato della partita a ogni fotogramma), `PUPAZZI_MAPS` (cartella delle mappe
personalizzate), `PUPAZZI_OUT` (cartella del registro), `PUPAZZI_MIRA` (`0` extra morbida,
`1` morbida, `2` media, `3` rapida, per tutti), `PUPAZZI_AA` (`0` niente antialias; `ext` o `es3`
per forzare un modo; `prova` percorso della Mali con un solo campione, per le prove sul PC),
`PUPAZZI_SALVATAGGI` (cartella di `pupazzi.sav` al posto di quella di RetroArch), `PUPAZZI_REMOTO`
(`0`: non apre le porte delle altre console), `PUPAZZI_REMOTO_PORTA` (prima porta, al posto di 55400),
`PUPAZZI_UI_SEMPLICE=1` (con la GPU, l'interfaccia di riserva senza lo shader nuovo),
`PUPAZZI_LINGUA` (`it`, `en`, `es`, `pt`, `zh`, `ja`, `hi`: la lingua al posto di quella salvata),
`PUPAZZI_HDMI` (`1` o `0`: come con l'HDMI collegato o staccato, al posto di guardarlo),
`PUPAZZI_AA_ADATTA=0` (niente passaggio da solo da 8 a 4 campioni), `PUPAZZI_BATTERIA` (per esempio
`40` o `80c` in carica, al posto di leggerla), e per il gioco in rete `PUPAZZI_RETE` (`crea[:N]`,
`unisciti`, `unisciti+salva[:N]`), `PUPAZZI_RETE_DOPO`, `PUPAZZI_RETE_PORTA`, `PUPAZZI_RETE_PERDITA`, `PUPAZZI_RETE_RITARDO`,
`PUPAZZI_RETE_ATTESA`, `PUPAZZI_RETE_VERSIONE` (spiegate in `src/net/net.h`).

## Stato delle verifiche

Fatto senza console, anche sui file veri del firmware (immagine della MOD 4.0.3) in emulazione:

- campagna intera giocata da 1, 2 e 4 giocatori automatici: tutte le zone delle 3 mappe, l'albero
  gigante con le sue tre fasi, il secondo giro più difficile; trampolini, casse, talismani, bombe,
  rientri, zone rifatte;
- menu, pausa, uscita dalla partita, ingresso a partita iniziata, "Esci" dal titolo, con comandi
  registrati;
- stessa partita, fotogramma per fotogramma, su x86, ARM a 32 bit e ARM a 64 bit;
- nessun errore di memoria o comportamento indefinito (AddressSanitizer, UBSan), anche con
  centomila mappe sbagliate o casuali date al lettore delle mappe;
- renderer GPU: stessa immagine qualunque stato grafico trovi, quasi identica al software;
- revisione completa del codice da un secondo esame indipendente: 8 difetti trovati e corretti;
- 0.3.1: mira provata con comandi scritti (direzione fedele anche vicino agli assi, soglia
  circolare, tremolio di ±3 gradi ridotto a meno di un grado, scatto di 90 gradi in 3-6
  fotogrammi, rilascio e rimbalzo della levetta senza scatti, ventagli, voce della pausa) e con
  comandi a caso su tutte le mappe sotto AddressSanitizer e UBSan; stessa partita su gcc, clang,
  PC, ARM32 e ARM64 anche con comandi scritti, pausa e cambio di mira; una revisione indipendente
  della nuova mira ha trovato 7 difetti, tutti corretti;
- 0.3.2: le prove della mira anche per extra morbida (scatto di 90 gradi in 9 fotogrammi,
  tremolio di ±3 gradi ridotto a 0,4); antialias provato su Mesa (OpenGL ES 3) e, per il modo
  della Mali, con le stesse chiamate a un solo campione (immagine identica a quella senza);
  stessa immagine qualunque stato grafico trovi, con e senza antialias; anche dentro il driver
  `gl` del RetroArch a 64 bit della console (senza antialias e percorso della Mali a un campione:
  i 4 campioni veri lì non si provano, il Mesa di quella copia del firmware in emulazione si ferma
  al primo triangolo anche in un programma di prova a parte); campagna con 1, 2 e 4 giocatori
  automatici con la telecamera nuova; stessa partita su gcc, clang, PC, ARM32 e ARM64;
  revisione indipendente: 6 difetti piccoli, tutti corretti;
- 0.4: campagna con 1, 2 e 4 giocatori automatici (30.000 fotogrammi: 4–5 mappe, carte scelte a
  ogni cancello, prigionieri liberati, stelle e mappe aperte salvate); stessa partita su gcc,
  clang, PC, ARM32 e ARM64 con carte e prigioniero; prove delle carte e dei salvataggi (file
  rotti, troncati, enormi, di altre versioni, cartelle che mancano); ogni suono e ogni musica
  misurati (nessun campione al fondo scala, limitatore a -1 dBFS, mai più di 24 voci, 0,1 ms per
  fotogramma sul PC); AddressSanitizer e UBSan puliti anche con menu, storia, carte, pausa con i
  volumi, ingresso e uscita dei giocatori; voce di menu e salvataggio nel RetroArch a 32 bit della
  console in emulazione; revisione indipendente: 6 difetti, tutti corretti.
- 0.5: campagna con 1, 2 e 4 giocatori automatici sulle mappe della Terra (30.000 fotogrammi: 3,
  4 e 5 mappe; con 4 il giro 2 si apre a 10 stelle e le stelle ripartono da zero); prove di vite,
  zone e mappe da capo, rientri, giri e salvataggio della 0.4; stessa partita su gcc, clang, PC,
  ARM32 e ARM64; comandi dalla rete con un finto Remote RetroPad (raffiche da 200 messaggi,
  levetta lasciata, pad e rete insieme, porte occupate); AddressSanitizer e UBSan puliti anche
  con vite e mappe da capo forzate; RetroArch a 64 bit della console con il driver `gl`; voce di
  menu, porte dei comandi e salvataggio (anche quello della 0.4) nel RetroArch a 32 bit della
  console in emulazione; revisione indipendente: 4 difetti, tutti corretti.
- 0.5.1: mappe chiuse e tutte giocabili, controllate al caricamento e con 4 giocatori a caso che
  saltano e vengono spinti in ogni zona (nessun passaggio tra le zone, nessuno dentro un ostacolo);
  cenote (cadute, rientri, mostri spinti dentro); gladiatore (inseguimento, fendente, carica,
  stordito, giavellotti, fasi, mai bloccato) battuto da 1, 2 e 4 giocatori automatici; campagna
  nell'ordine nuovo con 1, 2 e 4 giocatori automatici; stessa partita su gcc, clang, PC, ARM32 e
  ARM64; AddressSanitizer e UBSan puliti; RetroArch della console in emulazione, anche con il
  salvataggio della 0.4; revisione indipendente: nessun difetto bloccante, 10 piccoli corretti.
- 0.5.2: tutte le schermate nuove provate dal core vero (titolo, Come si gioca?, storia, mappe anche
  con note d'errore e nomi lunghi delle mappe personalizzate, scelta degli eroi da 1 a 4, pausa e
  riquadro dei comandi anche con chi entra, carte da 1 a 4 giocatori, fine mappa, HUD in partita);
  software e GPU confrontati su 13 schermate (al massimo 55 pixel con più di 24 livelli di
  differenza su 307.200); stessa partita su gcc, clang, PC, ARM32 e ARM64 (anche 21.000 fotogrammi di
  campagna); campagna con 1, 2 e 4 giocatori automatici; AddressSanitizer, UBSan e ThreadSanitizer
  puliti (l'interfaccia ora si disegna a strisce, in parallelo); RetroArch a 64 bit della console con
  il driver `gl`; voce di menu nel RetroArch a 32 bit in emulazione; interfaccia semplificata di
  riserva provata (se il driver della console rifiutasse lo shader nuovo si gioca lo stesso, invece
  dello schermo nero); revisione indipendente: nessun difetto bloccante, 8 tra medi e piccoli
  corretti.
- 0.5.3: salvataggi a 4 posti (nuova, carica, duplica, elimina, posti pieni, file rovinati, troppo
  grandi o che la scheda non riesce a leggere, la partita della 0.5.2 e della 0.4 che diventa la
  partita 1, anche quando non si riesce a scriverla) e 7 lingue (ogni testo in ogni lingua si
  disegna con i suoi caratteri, parole hindi composte e mai spezzate, a capo in cinese e giapponese
  con le regole della punteggiatura, carte misurate in tutte le lingue da 1 a 4 giocatori);
  schermate guardate in tutte e 7 le lingue; software e GPU confrontati su 35 schermate in italiano,
  hindi e giapponese (al massimo 55 pixel diversi); stessa partita su gcc, clang, PC, ARM32 e ARM64
  (anche i menu in hindi con salvataggi e lingue); campagna con 1, 2 e 4 giocatori automatici;
  AddressSanitizer, UBSan e ThreadSanitizer puliti (menu in hindi, cinese e giapponese, migrazione
  della 0.5.2); RetroArch a 64 bit della console con il driver `gl`; voce di menu nel RetroArch a 32
  bit in emulazione, anche con i salvataggi della 0.4 e della 0.5.2; revisione indipendente: nessun
  difetto bloccante, 2 medi e 5 piccoli corretti.
- 0.5.4: gioco in rete con 2, 3 e 4 copie del gioco che si parlano davvero con messaggi UDP (12
  prove: pause, un messaggio su cinque perso e gli altri in ritardo, una console che esce o si
  spegne di colpo, chi ha creato la partita che esce, versione diversa, fine della partita dal
  menu, quattro console, progressi e stelle di chi crea la partita, ingresso dai menu con i tasti,
  prima una partita da soli): la stessa partita fotogramma per fotogramma su tutte, anche tra il core
  del PC e quelli ARM a 32 e 64 bit della console in emulazione; messaggi costruiti apposta (numeri
  dei comandi assurdi, all'indietro, troppo avanti, oltre il giro dei 32 bit) scartati senza fermare
  nessuno; cancelli a battente (verso giusto anche con un ostacolo davanti nelle mappe
  personalizzate, aperti in 45–52 fotogrammi e chiusi in 38–44 con un solo tonfo, mai nessuno dentro
  le ante in 24 prove per mappa, chi torna indietro non resta chiuso fuori); bonus, nome delle
  partite con la tastiera, banner delle carte, batteria e CPU con file finti al posto di quelli della
  console; antialias: 4 campioni veri su Mesa, il percorso degli 8 (anche rifiutati dalla GPU) con un
  campione, passaggio da solo a 4 sotto i 55 fotogrammi al secondo; stessa partita su gcc, clang, PC,
  ARM32 e ARM64; campagna con 1, 2 e 4 giocatori automatici; AddressSanitizer e UBSan puliti anche
  con il gioco in rete (perdite, scollegamenti, rifiuti, dai menu), ThreadSanitizer pulito;
  RetroArch a 64 bit della console con il driver `gl`; voce di menu nel RetroArch a 32 bit in
  emulazione, con i salvataggi della 0.4, della 0.5.2 e della 0.5.3; revisione indipendente: 6
  difetti, tutti corretti (uno grave: chi tornava indietro appena passato il cancello poteva restare
  chiuso fuori; uno medio: un messaggio costruito apposta bloccava la console che aveva creato la
  partita; 4 piccoli).
- 0.5.5 (riordino del codice, stesso gioco): a ogni passo partite, immagini (anche della GPU),
  sonoro, registri e salvataggi identici a prima in 10 scenari fotogramma per fotogramma; dopo la
  traduzione dei commenti i core per console, PC e questa macchina identici byte per byte; prove
  (428 controlli), sonoro, GPU, rete e comandi dalla rete passate; stessa partita su gcc, clang,
  PC, ARM32 e ARM64; gioco in rete tra il nuovo codice e il core della 0.5.4 (stessa versione) e
  tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali; AddressSanitizer e UBSan puliti; voce
  di menu nel RetroArch a 32 bit in emulazione con i salvataggi della 0.4, della 0.5.2 e della
  0.5.3; archivio della release uguale rifatto due volte, ricompilato da zero con binari identici.
- 0.5.6: GRAFICA provata dal core vero con comandi scritti, con il software e con la GPU (le quattro
  risoluzioni, margine TV fino a 4 tacche, telecamera alle tacche estreme, dettagli bassi); testi
  nuovi misurati in tutte e 7 le lingue; con le impostazioni di serie immagini (anche della GPU),
  sonoro e registri identici alla 0.5.5 in 10 scenari fotogramma per fotogramma, tranne la pausa
  (che ha GRAFICA al posto di ANTIALIAS), il numero della versione e il gladiatore dopo le carte
  nuove; carte al gladiatore a 2/3 e a 1/3 (anche due terzi persi insieme e l'ultimo eroe che cade
  nello stesso fotogramma); salvataggio di chi si unisce con 2, 3 e 4 copie del gioco in rete
  (primo posto libero, posti pieni con la scelta, la stessa partita aggiornata nel suo posto con
  mappe e stelle unite) e con la stessa partita offerta da due console; prove (470 controlli),
  sonoro, GPU, rete (13 prove) e comandi dalla rete passate; stessa partita su gcc, clang, PC,
  ARM32 e ARM64; gioco in rete tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali;
  AddressSanitizer e UBSan puliti, anche con GRAFICA a 1280×960 e con il salvataggio di chi si
  unisce; voce di menu nel RetroArch a 32 bit in emulazione, anche a 1280×960 e con i salvataggi
  della 0.4, della 0.5.3 e della 0.5.5; revisione indipendente: nessun difetto grave, 3 piccoli e
  le rifiniture segnalate corretti.
- 0.6: compiti, mini-boss, livelli, carte di livello, bonus dai mostri e menu dei pianeti provati dal
  core vero e nelle prove (880 controlli in 12 programmi); schermate nuove guardate in italiano,
  giapponese e hindi, testi misurati nelle 7 lingue; sonoro, GPU, rete (14 prove) e comandi dalla
  rete passate; stessa partita su gcc, clang, PC, ARM32 e ARM64 in 11 scenari, tre dei quali con una
  mappa intera (compito, mini-boss, fine mappa) ed eroi dal livello 3 al 10; gioco in rete tra x86
  e ARM a 32 e 64 bit in emulazione, partite uguali; AddressSanitizer e UBSan puliti; campagna con
  1, 2 e 4 giocatori automatici; script di avvio nel RetroArch a 32 bit della console in
  emulazione, anche con i salvataggi della 0.4, della 0.5.3 e della 0.5.6; revisione indipendente:
  nessun difetto grave, 3 medi (mini-boss che in due mappe non raggiungevano certi angoli e
  restavano contro il muro, colpi a bruciapelo sui bersagli a vuoto, mini-boss sconfitto mentre
  l'ultimo eroe era a terra) e 4 piccoli, tutti corretti con le loro prove.
- 0.7: prima il registro dei pianeti (stesso gioco, il codice di ogni pianeta nei suoi file),
  verificato sull'unione: partite, immagini (anche della GPU), sonoro, registri e salvataggi identici
  alla 0.6.0 in 14 scenari. Poi la Luna, provata dal core vero e nelle prove (14 programmi, 156 casi,
  1092 controlli: ogni colpo segnato prima, chi esce dal segno non è colpito, mostri, mini-boss e verme
  mai bloccati e battuti dai giocatori automatici, mappe chiuse e tutte giocabili, tane libere); un
  giocatore automatico da solo finisce tutte le mappe della Luna. Sulla build finale: la Terra identica
  alla 0.6.0 in tutti gli scenari, tranne il numero della versione nei menu; sonoro (anche le musiche
  nuove in battaglia), GPU, rete (14 prove, 94 controlli) e comandi dalla rete passate; stessa partita
  su gcc, clang, PC, ARM32 e ARM64 in 13 scenari, due della Luna (la prima mappa e il verme); gioco in
  rete tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali; AddressSanitizer e UBSan puliti, ora
  su tutte le prove (hanno trovato un numero dei danni che traboccava con danni assurdi ripetuti, solo
  nelle prove: corretto); campagna con 1, 2 e 4 giocatori automatici (2, 3 e 4 mappe in 30.000
  fotogrammi; con 4 il gladiatore battuto apre la Luna); script di avvio nel RetroArch a 32 bit della
  console in emulazione, anche con i salvataggi della 0.4, della 0.5.3 e della 0.5.6; revisione
  indipendente: nessun difetto grave, 3 medi (la corsa della Talpa Gigante che non partiva mai, il
  graffio delle talpe inevitabile dopo un lancio in aria, le crepe a terra con il danno legato al
  gladiatore) e 3 piccoli, tutti corretti con le loro prove; in più le antenne non chiamano più i
  golem (un giocatore automatico da solo non finiva il Mare della Tranquillità).
- 0.8: Marte, dal contratto (identificativi, tempeste di sabbia con il riparo sottovento e la vista
  corta, ragnatele, risucchio, colpo lungo una corsia, boss a due corpi con le meteoriti) e quattro
  lavori in parallelo, provato dal core vero e nelle prove (16 programmi, 190 casi, 1343 controlli:
  ogni colpo segnato prima, chi esce dal segno non è colpito, il calendario delle tempeste, un riparo
  in ogni zona per ognuno degli 8 venti, mostri, mini-boss e Fobos e Deimos mai bloccati e battuti dai
  giocatori automatici, mappe chiuse e tutte giocabili); nelle prove i giocatori automatici finiscono
  tutte le mappe di Marte da 1, 2 e 4. Sulla build finale: la Terra e la Luna identiche alla 0.7.0 in
  tutti gli scenari, tranne il numero della versione nei menu; sonoro (anche le musiche nuove in
  battaglia), GPU, rete (14 prove, 94 controlli) e comandi dalla rete passate; stessa partita su gcc,
  clang, PC, ARM32 e ARM64 in 15 scenari, due di Marte (la prima mappa con una tempesta e Fobos e
  Deimos); gioco in rete tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali; AddressSanitizer
  e UBSan puliti su tutte le prove; campagna con 1, 2 e 4 giocatori automatici (2, 3 e 4 mappe in
  30.000 fotogrammi; con 4 il gladiatore battuto apre la Luna); script di avvio nel RetroArch a 32 bit
  della console in emulazione, anche con i salvataggi della 0.4, della 0.5.3 e della 0.5.6;
  revisione indipendente: nessun difetto grave, 2 medi (il getto dello sputasabbia con il vento in
  coda e il risucchio del Diavolo di Polvere potevano portare in un burrone un eroe fermo) e 5 piccoli
  (nella ragnatela nessuno sfuggiva al risucchio, il Ragno Gigante durava poco, l'annuncio della
  tempesta copriva gli altri messaggi grandi, un mostro che scappa non era spinto dal vento, documenti
  e una parola del registro), più il Diavolo di Polvere che nel vento era più veloce degli eroi e la
  sabbia che correva in pausa: tutti corretti con le loro prove.
- 0.9: Venere, dal contratto (identificativi, lava, acido e crosta che bruciano con Zolfo che non
  brucia, la lava che sale, pozze, nuoto sotto la lava, il boss che vola) e quattro lavori in
  parallelo, provato dal core vero e nelle prove (18 programmi, 234 casi, 1623 controlli: ogni colpo
  segnato prima, chi esce dal segno non è colpito, nessuna spinta sul terreno che brucia e i lanci del
  drago e della salamandra di fuoco sulla terra sicura da ogni casella delle rive, una strada a piedi
  senza lava, la lava che sale e la piena del drago che non si perde, mostri, mini-boss e drago mai
  bloccati e battuti dai giocatori automatici, mappe chiuse e tutte giocabili, la riva dell'arena a
  meno di 9 m); nelle prove i giocatori automatici finiscono tutte le mappe di Venere da 1, 2 e 4.
  Sulla build finale: la Terra, la Luna e Marte identiche alla 0.8.0 in tutti gli scenari, tranne il
  numero della versione nei menu; sonoro (anche le musiche nuove in battaglia), GPU, rete (14 prove,
  94 controlli) e comandi dalla rete passate; stessa partita su gcc, clang, PC, ARM32 e ARM64 in 17
  scenari, due di Venere (la prima mappa e il drago); gioco in rete tra x86 e ARM a 32 e 64 bit in
  emulazione, partite uguali; AddressSanitizer e UBSan puliti su tutte le prove; campagna con 1, 2 e 4
  giocatori automatici (2, 3 e 4 mappe in 30.000 fotogrammi; con 4 il gladiatore battuto apre la
  Luna); script di avvio nel RetroArch a 32 bit della console in emulazione, anche con i salvataggi
  della 0.4, della 0.5.3 e della 0.5.6; revisione indipendente: nessun difetto grave, 2 medi (il tuffo
  della salamandra di fuoco lanciava sulla crosta o nella lava, la seconda piena chiesta dal drago si
  perdeva) e 3 piccoli (l'annuncio della lava coperto da altri messaggi grandi, i giocatori automatici
  fermi in una pozza contro un muro, la rotolata della Tartaruga montagna che spingeva nella lava),
  più il drago in volo che copriva gli eroi e il suo cerchio e un'arena fatta a mano senza la riva
  vicina accettata: tutti corretti con le loro prove; in più i giocatori automatici non saltano più
  nella lava dalla riva.
- 0.10: Mercurio, dal contratto (identificativi, il sole che brucia fuori dall'ombra e la sua ombra,
  il lato della notte, le crepe, le mosse comuni: il raggio, i rimbalzi, la lingua che tira, le spinte
  mai in una crepa; Lesto finito) e quattro lavori in parallelo, provato dal core vero e nelle prove (20
  programmi, 293 casi, 1951 controlli: ogni colpo segnato prima, chi esce dal segno non è colpito,
  nessuna spinta in una crepa, l'ombra a pochi metri da ogni casella per ognuna delle 8 direzioni del
  sole, l'ombra disegnata uguale a quella che protegge, il sole che non brucia Lesto né i mostri, il
  messaggero che si posa mai sull'ombra nel sole e il suo messaggio che si legge prima di "MAPPA
  COMPLETATA!", lo scatto di Lesto da terra, da terrazze e blocchi, mostri, mini-boss e messaggero mai
  bloccati e battuti dai giocatori automatici, mappe chiuse e tutte giocabili, le guglie dell'arena
  controllate); nelle prove i giocatori automatici finiscono tutte le mappe di Mercurio da 1, 2 e 4,
  anche con Lesto. Sulla build finale: la Terra, la Luna, Marte e Venere identiche alla 0.9.0 in tutti
  gli scenari, tranne il numero della versione nei menu; sonoro (814 controlli, anche le musiche nuove
  in battaglia), GPU, rete (15 prove, 104 controlli, anche Mercurio in rete con il sole e l'esperienza
  di Lesto) e comandi dalla rete passate; stessa partita su gcc, clang, PC, ARM32 e ARM64 in 20
  scenari, tre di Mercurio (la prima mappa, il messaggero con la vampata, Lesto sul Terminatore); gioco
  in rete tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali (2496 fotogrammi); AddressSanitizer
  e UBSan puliti su tutte le prove (86 minuti a parte); campagna con 1, 2 e 4 giocatori automatici (2, 3
  e 4 mappe in 30.000 fotogrammi; con 4 il gladiatore battuto apre la Luna); script di avvio nel
  RetroArch a 32 bit della console in emulazione, anche con i salvataggi della 0.4, della 0.5.3 e della
  0.5.6; revisione indipendente: 1 difetto grave (il messaggero sceglieva dove posarsi al sole leggendo
  caselle non inizializzate: scelte diverse tra gcc e clang, e a volte sull'ombra), 2 medi (lo scatto di
  Lesto non partiva da terrazze e blocchi e la carica andava persa; il ventaglio del prisma e le piume
  colpivano oltre il segno quando una cassa si rompeva) e 5 piccoli (i giocatori automatici con un campo
  dell'ombra vecchio, le scintille che pungevano tutte insieme, l'ombra disegnata diversa da quella che
  protegge, il sole su stili di altri pianeti senza ombra, l'ombra del sole mai tagliata fuori quadro):
  tutti corretti con le loro prove.
- 0.11: Giove (le isole sul vuoto delle nubi, le raffiche con il loro riparo, le correnti ascensionali, i
  colpi che saltano da un mostro all'altro, Nembo) e quattro lavori in parallelo, provato dal core vero e
  nelle prove (22 programmi, 343 casi, 2339 controlli: ogni colpo segnato prima, chi esce dal segno non è
  colpito, nessuna spinta di mostri o boss nel vuoto, le raffiche annunciate due secondi prima e un riparo a
  meno di 7 m da ogni casella per ognuna delle 8 direzioni, le correnti che portano su terra sicura, le
  anguille sempre nel vuoto, la macchia raggiunta dai colpi di tutti gli eroi, mostri, mini-boss e macchia
  mai bloccati e battuti dai giocatori automatici, mappe chiuse e tutte giocabili); nelle prove i giocatori
  automatici finiscono tutte le mappe di Giove da 1, 2 e 4, anche con Nembo. Sulla build finale: gli altri
  cinque pianeti identici alla 0.10.0 in tutti gli scenari, tranne il numero della versione nei menu; sonoro
  (922 controlli), GPU, rete (16 prove, 115 controlli, anche Giove in rete con le raffiche e l'esperienza di
  Nembo) e comandi dalla rete passate; stessa partita su gcc, clang, PC, ARM32 e ARM64 in 23 scenari, tre di
  Giove; gioco in rete tra x86 e ARM a 32 e 64 bit in emulazione, partite uguali; AddressSanitizer
  e UBSan puliti su tutte le prove; campagna con 1, 2 e 4 giocatori automatici (2, 3 e 4 mappe in
  30.000 fotogrammi; con 4 il gladiatore battuto apre la Luna);
  script di avvio nel RetroArch a 32 bit della console in emulazione, anche con i salvataggi della 0.4, della
  0.5.3 e della 0.5.6; revisione di chi ha unito le parti: un difetto nel disegno (l'orlo della macchia usciva
  dal suo occhio), corretto con la sua prova.
- 0.12: Saturno (i blocchi degli anelli che scivolano, il boomerang, l'anello attorno a un boss, Anello),
  provato dal core vero e nelle prove (25 programmi, 379 casi, 2552 controlli: ogni colpo segnato prima, chi
  esce dal segno non è colpito, nessuna spinta nel vuoto, i blocchi che non schiacciano nessuno, non
  spingono nel vuoto e non chiudono nessun passaggio, mostri, mini-boss e Guardiano mai bloccati e battuti dai
  giocatori automatici, mappe chiuse e tutte giocabili); nelle prove i giocatori automatici finiscono tutte le
  mappe di Saturno da 1, 2 e 4, anche con Anello. Gli altri sei pianeti identici alla 0.11.0 in tutti gli
  scenari, tranne il numero della versione nei menu; sonoro, musiche nuove comprese. Le verifiche lunghe
  (stessa partita su tutti i processori, rete, AddressSanitizer e UBSan, campagna, avvio nel RetroArch della
  console) si fanno una volta sola, sulla 1.0, che contiene anche questa.
- 0.13: Urano (il ghiaccio liscio, il gelo che blocca, le corsie che rimbalzano, Rotolo), provato dal core
  vero e nelle prove (27 programmi, 409 casi, 2751 controlli: ogni colpo segnato prima, chi esce dal segno non
  è colpito anche se sta sul ghiaccio, chi scivola si ferma prima di una gola, nessuna spinta in una gola, chi è
  chiuso nel ghiaccio esce sempre, mostri, mini-boss e yeti mai bloccati e battuti dai giocatori automatici,
  mappe chiuse e tutte giocabili); nelle prove i giocatori automatici finiscono tutte le mappe di Urano da 1, 2
  e 4, anche con Rotolo. Gli altri sette pianeti identici alla 0.12.0 in tutti gli scenari, tranne il numero
  della versione nei menu; sonoro, GPU, rete (18 prove, anche Urano in rete con lo yeti e l'esperienza di
  Rotolo) e comandi dalla rete passati. Le verifiche lunghe si fanno sulla 1.0.
- 0.14: Nettuno (le correnti che trascinano, la presa dei tentacoli, le bolle e l'onda di Marea), provato dal
  core vero e nelle prove (29 programmi, 438 casi, 2949 controlli: ogni colpo segnato prima, chi esce dal segno
  non è colpito anche con la corrente contro, nessuna corrente porta in una fossa, i tentacoli lasciano sempre
  la presa e non prendono chi gioca da solo, mostri, mini-boss e Kraken mai bloccati e battuti dai giocatori
  automatici, mappe chiuse e tutte giocabili); nelle prove i giocatori automatici finiscono tutte le mappe di
  Nettuno da 1, 2 e 4, anche con Marea. Gli altri otto pianeti identici alla 0.13.0 in tutti gli scenari, tranne
  il numero della versione nei menu; sonoro, GPU, rete (19 prove, anche il Kraken in rete) e comandi dalla rete
  passati. Le verifiche lunghe si fanno sulla 1.0.
- 0.15: Contro, provata dal core vero e nelle prove (30 programmi, 451 casi, 3034 controlli: i colpi di ogni eroe
  trovano gli avversari e mai i compagni, chi rientra è intoccabile, chi cade dà un punto agli altri, i 2 minuti e
  lo spareggio, i posti lasciati e ripresi, le nove arene giocabili da tutti gli eroi e uguali per le due squadre,
  la partita che non tocca i salvataggi della campagna). 360 partite tra giocatori automatici: nessuna base
  favorita, ogni eroe vince tra il 39 e il 62% delle sue. I nove pianeti identici alla 0.14.0 in tutti gli
  scenari, tranne le immagini dei menu; sonoro, GPU, rete (20 prove, anche Contro con tre console, una che esce a
  metà) e comandi dalla rete passati. Le verifiche lunghe si fanno sulla 1.0.
- 1.0: la festa finale, la difficoltà che cresce, i mostri larghi che non si incastrano più, Rotolo e Anello
  ritoccati, provati dal core vero e nelle prove (30 programmi, 459 casi, 3063 controlli). Ogni mostro a piedi, in
  ogni zona di ogni mappa, da 40 punti verso un eroe fermo: lo colpisce entro un minuto in 6155 casi su 6200 (negli
  altri, quelli guardati uno per uno, l'eroe era in un cespuglio, dietro una roccia o troppo vicino per il tiro, o
  il mostro era finito in una fossa). 1080 partite di giocatori automatici sulle 36 mappe, ogni eroe da solo e in
  due e in quattro: nessuna si blocca; tre, tutte con Anello da solo al livello 1, non finiscono in undici minuti
  perché cade cinque o sei volte. Verifiche complete, che valgono anche per le versioni dalla 0.12 in poi: stessa
  partita su gcc, clang, PC, ARM32 e ARM64 in 36 scenari (con le arene di Contro); rete tra PC e core della console
  in emulazione, a 32 e a 64 bit; AddressSanitizer e UBSan su tutte le prove, gli scenari e la rete (nessuna
  segnalazione nel gioco; una dentro la prova del Kraken, corretta e rifatta); campagna con 1, 2 e 4 giocatori
  automatici; avvio, voce di menu e salvataggi nel RetroArch vero della console in emulazione; sonoro, GPU, rete
  (20 prove) e comandi dalla rete.

Si può sapere solo sulla console (1.0): se la difficoltà che cresce è quella giusta per giocatori veri (un
giocatore automatico da solo, con l'eroe al livello 1, impiega in media da 2,9 a 4,4 minuti a mappa e da 2,1 a 3,5
a boss, secondo l'eroe), e se Anello da solo non cade troppo; la festa finale sullo schermo piccolo e i suoi
fuochi. E, dalla 0.15: se Contro diverte in due, in tre e in quattro; se con 21 m di arena sullo
schermo piccolo si riconosce subito il proprio eroe, e i rossi dai blu; se il computer è un avversario giusto
(mira apposta un po' storto); se gli eroi sono davvero alla pari in mano a giocatori veri (tra computer sì); se due
minuti e tre secondi per rientrare sono giusti; i volumi dei suoni e della musica nuovi; la fluidità con quattro
eroi. E, dalla 0.14: come si gioca con le correnti (quanto trascinano, se le frecce e
"LA CORRENTE GIRA!" si notano nella mischia); se chi è preso da un tentacolo capisce di dover premere il salto;
se si capisce che il Kraken va colpito quando è a galla; se i segni rossi si leggono sul buio della Macchia Scura e
dell'Abisso sullo schermo piccolo; quanto guariscono le bolle di Marea; quanto durano e quanto sono difficili le
mappe, i mini-boss e il Kraken con giocatori veri (con i giocatori automatici una mappa di Nettuno dura da 2,2 a
3,5 minuti da soli e da 1,8 a 3,2 in due e in quattro, un mini-boss da 9 a 48 secondi, il Kraken da 1,6 a 3,3
minuti); i volumi dei suoni e delle musiche nuove; la fluidità con quattro giocatori (fino a 42 mila triangoli
inviati). E, dalla 0.13: come si gioca sul ghiaccio liscio (quanto si scivola, se le lastre si
riconoscono dalla neve sullo schermo piccolo, i mostri spinti contro i muri); se chi è chiuso nel ghiaccio
capisce di dover premere il salto; se si capisce il trucco dei pilastri con lo yeti; la valanga di Rotolo
guidata dalla leva; quanto durano e quanto sono difficili le mappe, i mini-boss e lo yeti con giocatori veri (con
i giocatori automatici una mappa di Urano dura da 2,2 a 3,6 minuti da soli e da 1,8 a 3,2 in due e in quattro,
un mini-boss da 9 a 48 secondi, lo yeti da 1,7 a 3 minuti); i volumi dei suoni e delle musiche nuove; la
fluidità con quattro giocatori (fino a 42 mila triangoli inviati). E, dalla 0.12: come si gioca con i blocchi che scivolano (la spinta, il riparo che si
sposta, salirci sopra); se il vuoto scuro, i solchi e i segni rossi si leggono sul ghiaccio degli anelli sullo
schermo piccolo; l'anello di Anello che va e torna; quanto durano e quanto sono difficili le mappe, i mini-boss
e il Guardiano con giocatori veri (con i giocatori automatici una mappa di Saturno dura da 2,1 a 4,3 minuti da
soli e da 1,9 a 3 in due e in quattro, un mini-boss da 12 a 72 secondi, il Guardiano da 1,5 a 2,6 minuti in
quattro e fino a 7 da soli); i volumi dei suoni e delle musiche nuove; la fluidità con il Guardiano e quattro
giocatori (fino a 33 mila triangoli inviati). E, dalla 0.11: come si gioca con le raffiche (l'annuncio, le frecce al bordo, la
corsa al riparo, chi cade), con le correnti e i ponti; se l'orlo delle isole, il vuoto chiaro dell'Ovale e i
segni rossi nell'arena della macchia si leggono sullo schermo piccolo; il fulmine di Nembo; quanto durano e
quanto sono difficili le mappe, i mini-boss e la macchia con giocatori veri (con i giocatori automatici una
mappa di Giove dura da 2,6 a 4,2 minuti da soli e da 2,1 a 2,8 in due e in quattro, un mini-boss da 17 a 50
secondi, la macchia da 1,8 a 2,9 minuti); i volumi dei suoni e delle musiche nuove; la fluidità sopra il mare
di nubi con quattro giocatori (fino a 30 mila triangoli inviati). E, dalla 0.10: come si gioca con il sole
(l'annuncio, le frecce al bordo,
la corsa all'ombra, il lato della notte; Lesto che non brucia e il suo scatto); se l'ombra a terra, le
crepe, i raggi, le corsie e i segni rossi si leggono sul grigio di Mercurio, sotto il cielo nero e nella
vampata sullo schermo piccolo; il messaggero in volo e dove si posa, le piume e la picchiata; quanto
durano e quanto sono difficili le mappe, i mini-boss e il messaggero con giocatori veri (con i giocatori
automatici una mappa di Mercurio dura da 2,4 a 4,5 minuti, un mini-boss da 11 a 46 secondi, il
messaggero da 1,7 a 2,6 minuti); i volumi dei suoni e delle musiche nuove; la fluidità nella vampata con
quattro giocatori (fino a 47,6 mila triangoli inviati fuori dalla vampata e 40,7 mila dentro, contro i
43 mila di Venere). E, dalla 0.9: come si gioca con il terreno che brucia (i salti sui fiumi
di lava, la crosta da lasciare quando la lava sale, l'acido che rallenta, Zolfo che non brucia); se la
crosta scura, le crepe accese, le pozze e i segni a terra si leggono sotto il cielo giallo e sul
basalto sullo schermo piccolo; il drago che esce dal lago, il lancio sulla riva, il volo e la
picchiata; quanto durano e quanto sono difficili le mappe, i mini-boss e il drago con giocatori veri
(con i giocatori automatici una mappa di Venere dura in media da 1,7 a 3,5 minuti, un mini-boss da 12
a 36 secondi, il drago da 0,9 a 2,7 minuti); i volumi dei suoni e delle musiche nuove; la fluidità
con la lava che sale e quattro giocatori (fino a 43 mila triangoli inviati, contro i 40 mila di
Marte). E, dalla 0.8: come si gioca con il vento (controvento, il riparo dietro i
muri, i burroni sottovento); se la foschia e la sabbia lasciano leggere i segni a terra, le ragnatele
e le frecce al bordo sullo schermo piccolo; la luna in cielo di Fobos e Deimos nel suo angolo e
l'eclissi; quanto durano e quanto sono difficili le mappe, i mini-boss e Fobos e Deimos con giocatori
veri (con i giocatori automatici una mappa di Marte dura da 1,7 a 3,7 minuti, un mini-boss da 12 a 38
secondi, Fobos e Deimos da 1,3 a 1,6 minuti); i volumi dei suoni e delle musiche nuove; la
fluidità nella tempesta. E, dalla 0.7: come si gioca con la gravità bassa (1,6 secondi in aria, il
controllo in volo); se cerchi, corsie e onde si leggono sul grigio della Luna e nel buio del Lato
Nascosto sullo schermo piccolo; il lancio in aria delle talpe con giocatori veri; quanto durano e
quanto sono difficili le mappe, i mini-boss e il verme (con i giocatori automatici una mappa della
Luna dura da 2 minuti e mezzo a 4, il verme da 1 a 2); la fluidità con il verme e le onde in campo.
E, dalla 0.6: quanto durano e quanto sono difficili le
mappe della Terra con il compito e il mini-boss con giocatori veri (con i giocatori automatici una
mappa dura da 2 a 3 minuti e mezzo); se la riga del compito, le frecce ai bordi e lo Scarabeo d'Oro
si leggono bene sullo schermo piccolo; il volume dei suoni nuovi; il passo dei livelli e dei
bonus; i pianeti piccoli e le sagome degli eroi chiusi nei menu; la fluidità con i binari e un
mini-boss in campo. E, dalle versioni prima: se la Mali regge 960×720 e 1280×960 a 60 fotogrammi
al secondo (con e senza antialias) e se il RetroArch della console cambia risoluzione al volo; quale margine
serve alla TV di casa; come ci si trova con la telecamera alle varie tacche; il salvataggio di chi
si unisce su console vere (anche spegnendone una a metà); le carte al gladiatore con giocatori
veri. E, come prima: il gioco in rete sul Wi-Fi vero (messaggi persi e ritardi veri, la scritta
"rete lenta", il tempo di andata e ritorno nel riquadro di SELECT, 3 e 4 console insieme); se la
Mali regge 8 campioni a 60 fotogrammi al secondo (se no si passa da soli a 4 e lo dice il
registro); la batteria letta dalla console e il carico della CPU; i cancelli e i bonus giocati
davvero; le lingue sullo schermo e sulla TV (cinese e giapponese da 14 pixel, hindi da 15), la
visuale vicina e il cambio attaccando e staccando l'HDMI, l'interfaccia sulla TV, la fluidità con
la Mali sulle mappe (fino a 46 mila triangoli inviati, a Chichén Itzá e nel Colosseo con 4
giocatori), quanto dura il gladiatore con giocatori veri, il sonoro sulla TV e i comandi dalle
altre console sul Wi-Fi vero.

## Note tecniche

- La console avvia il RetroArch a 32 bit (`/mnt/vendor/deep/retro/retroarch`): il core di
  riferimento è `arm32`. Quello a 64 bit c'è per confronto (`run.sh gpu64`).
- Con la Mali, RetroArch non sa ricreare il contesto grafico: il core non cambia mai risoluzione.
- Il gioco avanza a passi fissi di 1/60 di secondo, con `-ffp-contract=off`, trigonometria
  propria (`src/engine/dmath.h`) e chiamate al generatore casuale sempre in istruzioni separate: stessa
  partita su ogni processore e con ogni compilatore (base per il gioco in rete e per i replay).
- La geometria fissa della mappa è divisa in blocchi da 8×8 caselle: la GPU disegna solo quelli
  inquadrati; eroi e mostri sono trasformati e illuminati sulla CPU in un solo buffer. Il terreno
  è costruito sugli angoli delle caselle (angoli arrotondati dove cambia il materiale, colori che
  variano piano su qualche metro); le collisioni restano sulle caselle.
- Antialias: sulla Mali con `EXT_multisampled_render_to_texture` (i campioni restano nella
  memoria della GPU e si riducono a un pixel quando il fotogramma esce), altrove con OpenGL ES 3
  (renderbuffer a più campioni e blit).
- Interfaccia (dalla 0.5.2): coordinate in pixel a 640×480; testi in Chakra Petch già alla misura
  giusta, con i bordi sfumati e gli aloni calcolati all'avvio (dalla 0.5.3 anche Noto Sans CJK per
  cinese e giapponese e Poppins per l'hindi, solo con i caratteri dei testi: le parole hindi sono
  già composte con HarfBuzz quando si genera il font, il gioco le cerca intere; in cinese e
  giapponese si va a capo tra un carattere e l'altro); pannelli, aloni e sfumature sono
  forme calcolate pixel per pixel dalla distanza dal bordo, con la stessa matematica nel renderer
  software (a strisce, in parallelo) e nello shader della GPU (un solo disegno per fotogramma, con
  l'interno pieno dei pannelli grandi senza calcoli). `make test-gl` confronta le due.
- Gioco in rete (dalla 0.5.4, `src/net/net.cpp`): UDP senza connessione, porte 55410-55419 (chi crea
  prende la prima libera; chi cerca chiede a tutta la rete, agli indirizzi di broadcast di ogni
  scheda e a 127.0.0.1). Chi ha creato la partita non aspetta mai: a ogni suo fotogramma mette
  insieme i suoi comandi e il prossimo di ogni altra console (se manca ripete l'ultimo; se ne ha
  accumulati unisce i tasti premuti) e li manda a tutte, ripetendo quelli non ancora confermati (un
  messaggio perso non perde comandi). Le altre fanno un fotogramma quando lo ricevono, con da 1 a 8
  fotogrammi di scorta (cresce quando restano senza, cala dopo 6 secondi tranquilli) e fino a 4
  fotogrammi per giro per recuperare. Levette in interi a 16 bit, uguali su ogni console; ogni 30
  fotogrammi l'impronta della partita (`game_state_hash`) si confronta e chi non torna esce. Versione
  e impronta delle mappe si controllano entrando. Le prove (`make test-net`) fanno girare più copie
  del gioco sul PC, anche con messaggi persi e in ritardo; tra x86 e ARM (32 e 64 bit, in emulazione)
  la stessa partita è uguale fotogramma per fotogramma.

## Diritti

© 2026 Andrea Marangione. Tutti i diritti riservati.

Il repository è pubblico ma senza licenza, di proposito: nessuno ha il permesso di copiare,
modificare, distribuire o usare il gioco o il codice, in tutto o in parte, senza il consenso scritto
dell'autore (restano solo i diritti che i Termini di servizio di GitHub danno sui repository
pubblici, come vederli e farne un fork su GitHub).

Fanno eccezione i componenti di terzi, con le loro licenze: `src/platform/libretro.h` (MIT, del team
di RetroArch), i caratteri in `third_party/fonts/` (SIL Open Font License, vedi `LEGGIMI.txt`) e
doctest in `third_party/doctest/` (MIT, di Viktor Kirilov; solo per le prove, non è nel gioco).

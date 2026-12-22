# Novità di Pupazzi

Tutte le modifiche importanti, versione per versione. Formato:
[Keep a Changelog](https://keepachangelog.com/it/1.1.0/); versioni: [SemVer](https://semver.org/lang/it/).
Le note di ogni release su GitHub si prendono da qui (la sezione con il numero della versione).

## [Non rilasciato]

## [1.0.0] - 2026-12-22

La prima versione completa: nove pianeti, nove boss, nove eroi, il due contro due e, battuto il Kraken, la festa
finale. In rete gioca solo con console alla 1.0. I salvataggi della 0.15 e delle versioni prima si leggono.

### Aggiunto

- Il **finale**: battuto il Kraken, dopo le statistiche, i nove eroi fanno festa sulla Luna con i fuochi
  d'artificio e la Terra in cielo; sotto, le stelle raccolte, il tempo di gioco e cosa resta da fare.

### Cambiato

- La difficoltà cresce lungo il viaggio: a ogni pianeta dopo la Terra i colpi di mostri e boss fanno l'8% in più
  (su Nettuno il 64%) e i mostri hanno il 3% di vita in più. Prima gli ultimi pianeti erano più facili della Terra,
  perché intanto gli eroi salgono di livello.
- Nessuna spinta porta più in un buco, su nessun pianeta: i colpi, l'onda della Luna, il corpo dei boss (nemmeno
  sulla lava). Prima valeva da Mercurio in poi. Il vento sì, come sempre; e in Contro buttare di sotto un
  avversario vale il punto.
- Tutti i boss, battuti, lasciano leggere il loro messaggio e vedere la caduta prima di "MAPPA COMPLETATA!" (prima
  solo da Mercurio in poi).
- Il balzo di Mochi si ferma dove atterra su tutti i pianeti.
- Anello: il suo anello fa 15 danni a ogni passaggio invece di 13 (era l'eroe più lento a finire le mappe).
- Rotolo: le schegge del suo pezzo di ghiaccio colpiscono anche il boss o il mini-boss su cui si frantuma (prima, da
  solo contro un boss, faceva la metà degli altri eroi).
- Le tessere in alto a sinistra diventano trasparenti quando un eroe ci finisce sotto.
- La telecamera tiene nel riquadro anche il corpo del Drago di Lava in volo, non solo la sua ombra.

### Corretto

- I mostri più larghi di un metro (il colosso di ghiaccio, il tricheco, il granchio) hanno un percorso fatto per la loro
  misura: prima si infilavano verso i varchi da un metro e ci restavano davanti per sempre.
- Il lupo del gelo e il pattinatore, se l'eroe sta fermo accanto a una roccia e non trovano la strada per il balzo, dopo
  un secondo e mezzo vanno a morderlo a piedi: prima restavano fermi a quattro metri. Il tricheco si appoggia a chi
  sta dove le zanne non possono cadere. Lo sputasassi gira attorno a ciò che lo tiene appena fuori tiro.
- Un mostro con la vita ridotta a una briciola dagli arrotondamenti non chiede più un colpo in più.

### Tolto

- Le schermate dei pianeti "in arrivo": ci sono tutti.

## [0.15.0] - 2026-12-22

**Contro**: due squadre di due, rossi contro blu, in nove arene, una per pianeta. Si gioca da 1 a 4 sullo
stesso schermo o in rete; i posti che restano li prende il computer. La campagna è identica alla 0.14. In rete
gioca solo con console alla 0.15.

### Aggiunto

- COME SI GIOCA? → **CONTRO**: si sceglie l'arena (tutte aperte da subito), poi in CHI GIOCA? l'eroe con ← → e
  la squadra con ↑ ↓. Si gioca con gli eroi già sbloccati; quelli del computer cambiano a ogni partita.
- La partita: tre secondi di conto alla rovescia, due minuti, vince chi elimina di più; in parità i
  **supplementari**, fino alla prima eliminazione. Chi cade rientra dopo 3 secondi nella sua base, intoccabile
  per due secondi o finché non colpisce. Chi finisce in un buco o nella lava dà un punto agli altri. I compagni
  non si colpiscono.
- Tutti alla pari: niente livelli, carte né esperienza, e i danni di ogni eroe tarati per il due contro due.
  Non si salva niente: stelle, livelli e pianeti restano com'erano.
- Le nove arene, tutte intere nello schermo: *Il Cenote Sacro*, *Mare della Serenità*, *Syrtis Major*, *Lakshmi*,
  *Bacino Rembrandt*, *Europa*, *Mimas*, *Oberon*, *Proteo*. Ognuna ha la novità del suo pianeta: erba alta,
  gravità bassa, tempesta di sabbia, fiume di lava, sole, raffiche sul vuoto, blocchi che scivolano, ghiaccio
  liscio, correnti. Casse, talismani e bombe tornano dopo 20–25 secondi.
- A schermo il tabellone con le squadre, il punteggio e il tempo; anelli e barre del colore della squadra. Alla
  fine la classifica con il migliore; A la rivincita, B un'altra arena.
- Durante la partita: chi lascia passa il suo eroe al computer, chi preme A prende quello del suo posto. In rete
  la console che si scollega lascia l'eroe al computer e la partita va avanti.
- Una musica e tre suoni nuovi; i testi nelle 7 lingue.
- Mappe personalizzate: `contro: si` fa di una mappa un'arena (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 45 (da 37 a 45 le arene di Contro).

## [0.14.0] - 2026-12-22

Nettuno, il nono e ultimo pianeta: le correnti marine che trascinano, quattro mostri nuovi con i loro
mini-boss, il Kraken e **Marea**, la curatrice, che si unisce alla squadra battendolo. Con lei gli eroi sono
nove e il viaggio dal Sole al bordo del sistema solare è completo. Nettuno si apre battendo lo Yeti di
Metano (anche nei salvataggi in cui è già stato battuto). In rete gioca solo con console alla 0.14.

### Aggiunto

- Le mappe di Nettuno, ognuna con il suo aspetto e la sua musica: *Il Mare di Diamanti* (il fondale chiaro
  dove piovono diamanti), *Tritone* (la luna che gira al contrario, i geyser neri), *La Macchia Scura* (il
  fondo più buio, alghe e funghi che fanno luce) e l'arena *L'Abisso*, attorno alla fossa del Kraken.
- Le correnti marine: strisce d'acqua blu con le frecce che scorrono; chi ci sta coi piedi a terra è
  trascinato, saltando no. Ogni mezzo minuto "LA CORRENTE GIRA!": due secondi dopo spingono tutte
  dall'altra parte. Trascinano anche i mostri che camminano; nessuna porta in una fossa.
- **Marea**, creatura marina col tridente (vita 100, 4,9 m/s), la curatrice: tira tre bolle larghe e lente che
  feriscono i mostri e guariscono i compagni che ne toccano una; il suo speciale è l'onda, un cerchio che
  respinge i mostri (40 danni) e guarisce lei e i compagni di 35. Le correnti la portano solo dove vuole
  andare. Carte: al livello 3 bolle più larghe che guariscono di più (BOLLE GRANDI), al 6 l'onda arriva a 7
  metri (ONDA ALTA), al 9 dove nasce l'onda resta una pozza che guarisce (ACQUA CHIARA). Si sceglie dopo aver
  battuto il Kraken; i salvataggi della 0.13 si leggono (Marea parte da zero).
- Mostri di Nettuno, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **squalo delle correnti**: gira attorno con la pinna fuori dalla sabbia, poi salta sul cerchio segnato; dopo
    il salto resta spiaggiato. Con la corrente va quasi il doppio;
  - **pesce lanterna**: lancia due lumi, uno sotto l'eroe e uno dove sta andando, che restano accesi un secondo
    e poi scoppiano; se lo si avvicina spegne la lampada e guizza via;
  - **piranha**: un banco che attraversa tutto insieme una corsia segnata, al più tre morsi a testa;
  - **granchio corazzato**: dietro la grande chela i colpi fanno un terzo; quando la pesta a terra resta
    piantata un secondo e mezzo, e si colpisce da ogni parte.
- Mini-boss di Nettuno: lo **Squalo Martello** (tre salti di fila, poi il fiatone; chiama gli squali), la **Gran
  Lanterna** (cinque lumi in fila, o un anello di lumi con un varco; chiama i piranha) e il **Granchio Reale**
  (tre pestate, l'ultima con l'onda da saltare; a metà vita perde la corazza).
- Il **Kraken**, il boss di Nettuno: sta sott'acqua, dove niente lo ferisce, e combatte con i **tentacoli** attorno
  alla fossa: la frustata lungo una corsia, la spazzata a settore, la presa, che solleva un eroe finché non si
  libera premendo il salto o un compagno non colpisce il tentacolo (mai chi gioca da solo). Abbattuti tutti,
  viene a galla stordito per 7 secondi e ogni colpo fa il 50% in più. Intanto sputa inchiostro, che rallenta. A
  due terzi e a un terzo della vita le carte, "IL KRAKEN SMUOVE IL MARE!", un tentacolo in più e le correnti
  che girano attorno alla fossa. Battuto, "Marea si unisce a voi!".
- Compiti di Nettuno nella seconda zona: *Abbattete i coralli* da cui escono i piranha (Il Mare di Diamanti),
  *Resistete* 60 secondi tra due correnti opposte (Tritone), *Scortate il batiscafo* (La Macchia Scura).
- Ventidue effetti e quattro musiche nuove; i testi di Nettuno e di Marea nelle 7 lingue.
- Mappe personalizzate su Nettuno: `mondo: nettuno`, stili `diamanti`, `tritone`, `macchia_scura` e `abisso`, `O` le
  fosse, `>` `<` `u` `d` le correnti (anche su stili di altri pianeti), riga `marea: OGNI` o `marea: no`, mostri
  `squalo`, `lanterna`, `piranha`, `granchio` e `tentacolo`, boss `kraken` (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 36 (da 33 a 36 le mappe di Nettuno).

## [0.13.0] - 2026-12-22

Urano, l'ottavo pianeta: il ghiaccio liscio che fa scivolare, il gelo che blocca, quattro mostri nuovi con i
loro mini-boss, lo Yeti di Metano e **Rotolo**, che si unisce alla squadra battendolo. Urano si apre
battendo il Guardiano degli Anelli (anche nei salvataggi in cui è già stato battuto). In rete gioca solo con
console alla 0.13.

### Aggiunto

- Le mappe di Urano, ognuna con il suo aspetto e la sua musica: *Ariel* (la luna più chiara, le valli lisce
  come piste), *Titania* (neve rosa e grigia, il grande canyon con i ponti), *Miranda* (la luna rotta e
  ricucita, al buio sotto le aurore verdi) e l'arena *La Rupe di Verona*, in cima alla parete più alta del
  sistema solare.
- Il ghiaccio liscio: lastre azzurre su cui si parte piano e ci si ferma due metri più in là; una spinta porta
  lontano, saltare fa cambiare strada. I mostri ci camminano bene, ma spinti scivolano via, e chi sbatte
  contro un muro prende 25 danni e resta stordito un secondo.
- Il gelo che blocca: chi è preso dal soffio dello yeti resta chiuso nel ghiaccio per 3 secondi. Non prende
  danni, ma non può fare niente: si esce prima premendo il salto tante volte, o se un compagno rompe il
  ghiaccio colpendolo.
- **Rotolo**, una palla di ghiaccio (vita 125, 4,7 m/s) che non scivola mai: tira un pezzo di ghiaccio che
  dove finisce si frantuma in tre schegge; il suo speciale è la valanga: rotola per 3 secondi, guidato dalla
  leva, e travolge i mostri (45 danni ogni mezzo secondo a ognuno). Carte: al livello 3 le schegge sono
  cinque (SCHEGGE FITTE), al 6 la valanga dura un secondo e mezzo di più (VALANGA LUNGA), al 9 chi è travolto
  resta stordito (VALANGA GELATA). Si sceglie dopo aver battuto lo yeti; i salvataggi della 0.12 si leggono
  (Rotolo parte da zero).
- Mostri di Urano, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **lupo del gelo**: in branco, ognuno da un lato; uno alla volta balza lungo una corsia. Con due compagni
    vicini ulula, e il branco corre di più: colpirlo mentre ulula lo zittisce;
  - **pinguino lanciapalle**: tre palle di neve, una dopo l'altra, sui cerchi segnati: chi è preso rallenta;
    se lo si avvicina scivola via sulla pancia;
  - **pipistrelli del gelo**: volano come una tenda; uno alla volta si butta lungo una corsia e risale;
  - **tricheco di metano**: pianta le zanne davanti a sé o scivola sulla pancia lasciando ghiaccio liscio;
    contro un muro resta stordito e prende il 50% di danni in più.
- Mini-boss di Urano: il **Capobranco** (tre balzi di fila, poi il fiatone; chiama i lupi), il **Re
  Pinguino** (la palla di neve gigante che rotola e cresce, o cinque palle in fila; chiama i pipistrelli) e
  il **Gran Tricheco** (la scivolata che rimbalza due volte, le zanne con l'onda da saltare; chiama i
  pinguini).
- Lo **Yeti di Metano**, il boss di Urano: si appallottola e rotola lungo corsie che rimbalzano; se finisce
  contro uno dei quattro pilastri di ghiaccio dell'arena resta stordito quasi quattro secondi e prende il 50%
  di danni in più. Poi il soffio che chiude nel ghiaccio, il pestone con l'onda da saltare, le palle di neve.
  A due terzi e a un terzo della vita le carte, "LO YETI GELA TUTTO!" e grandi chiazze di ghiaccio liscio in
  mezzo all'arena. Battuto, "Rotolo si unisce a voi!".
- Compiti di Urano nella seconda zona: *Abbattete le tane* da cui escono i pipistrelli (Ariel), *Resistete* 60
  secondi sui due lati del canyon (Titania), *Scortate la sonda* (Miranda).
- Ventitré effetti e quattro musiche nuove; i testi di Urano e di Rotolo nelle 7 lingue.
- Mappe personalizzate su Urano: `mondo: urano`, stili `ariel`, `titania`, `miranda` e `verona`, `O` le gole, `i` il
  ghiaccio liscio (anche su stili di altri pianeti), mostri `lupo`, `pinguino`, `pipistrello` e `tricheco`,
  boss `yeti` (con almeno quattro pilastri nell'arena) (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 32 (da 29 a 32 le mappe di Urano).

## [0.12.0] - 2026-12-22

Saturno, il settimo pianeta: il ghiaccio degli anelli sospeso nello spazio, i blocchi che scivolano,
quattro mostri nuovi con i loro mini-boss, il Guardiano degli Anelli e **Anello**, che si unisce alla
squadra battendolo. Saturno si apre battendo la Grande Macchia Rossa (anche nei salvataggi in cui è già
stata battuta). In rete gioca solo con console alla 0.12.

### Aggiunto

- Le mappe di Saturno, ognuna con il suo aspetto e la sua musica: *Gli Anelli* (pezzi larghi degli anelli,
  ghiaccio crema e grigio-azzurro, con Saturno enorme all'orizzonte), *Encelado* (la luna bianca: neve,
  ghiaccio azzurro e i geyser lontani), *L'Esagono* (la tempesta a sei lati del polo nord, nubi d'oro e
  blu) e l'arena *La Divisione di Cassini*, un disco di ghiaccio scuro nel varco tra due anelli.
- I blocchi degli anelli: grandi blocchi di ghiaccio che scivolano avanti e indietro lungo un solco
  segnato a terra. Fermi 3 secondi a ogni capo, un secondo prima di partire tremano e si accendono le
  frecce del solco. Spingono via gli eroi senza fargli male, mai nel vuoto e mai schiacciandoli; ai mostri
  fanno 20 danni. Riparano dai colpi, e ci si sale saltando per farsi portare.
- Il vuoto tra gli anelli: chi ci finisce coi piedi a terra cade e perde una vita; nessuna spinta ci porta
  dentro.
- **Anello**, un folletto degli anelli di ghiaccio (vita 95, 5 m/s): lancia il suo anello, che va fino a 7
  metri e torna, e colpisce ogni mostro all'andata e al ritorno (13 ogni volta); il suo speciale sono gli
  anelli che gli girano attorno per 5 secondi, 20 danni ogni mezzo secondo a chi li tocca, e fermano i
  colpi dei nemici. I blocchi in corsa non lo spingono: ci sale sopra con un passo. Carte: al livello 3
  l'anello è più largo e va più lontano (ANELLO GRANDE), al 6 ne lancia due a ventaglio (DUE ANELLI), al 9 chi
  è colpito rallenta (ANELLI GELATI). Si sceglie dopo aver battuto il Guardiano; i salvataggi della 0.11 si
  leggono (Anello parte da zero).
- Mostri di Saturno, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **pattinatore degli anelli**: gira largo attorno all'eroe, poi passa veloce lungo una corsia segnata;
    contro un muro o un blocco rimbalza una volta (sono segnati tutti e due i tratti);
  - **fromboliere di ghiaccio**: lancia un sasso ad arco che, cadendo, si rompe in tre pezzi, ognuno con il
    suo cerchio;
  - **scheggia degli anelli**: vola in cerchio attorno all'eroe e scatta attraverso (una alla volta);
  - **colosso di ghiaccio**: lento; pesta il cerchio davanti a sé e fa uscire una fila di spuntoni; sconfitto
    si rompe in tre schegge.
- Mini-boss di Saturno: il **Re dei pattinatori** (tre passate di fila, poi il fiatone; chiama i
  pattinatori), il **Gran fromboliere** (cinque sassi in fila e la scivolata via; chiama le schegge), il
  **Colosso di Cassini** (tre file di spuntoni a ventaglio; a metà vita perde il guscio: più veloce e più
  fragile; chiama le schegge).
- Il **Guardiano degli Anelli**, il boss di Saturno: un gigante di ghiaccio e oro seduto nel vuoto, con otto
  blocchi che gli girano attorno e fermano i colpi. Rotti i blocchi resta scoperto 5 secondi e prende il
  50% di danni in più, poi li richiama. Lancia un blocco che va e torna lungo una corsia, manda due onde da
  saltare, fa piovere blocchi sui cerchi segnati. A due terzi e a un terzo della vita le carte, "IL
  GUARDIANO MUOVE I BLOCCHI!" e i blocchi dell'arena cominciano a scivolare, due e poi quattro. Battuto,
  "Anello si unisce a voi!".
- Compiti di Saturno nella seconda zona: *Abbattete i magneti* che fanno nascere le schegge (Gli Anelli),
  *Resistete* 60 secondi tra quattro blocchi in moto (Encelado), *Scortate la slitta* (L'Esagono).
- Diciassette effetti e quattro musiche nuove; i testi di Saturno e di Anello nelle 7 lingue.
- Mappe personalizzate su Saturno: `mondo: saturno`, stili `anelli`, `encelado`, `esagono` e `cassini`, `O` il
  vuoto, mostri `pattinatore`, `fromboliere`, `scheggia` e `colosso`, boss `guardiano` (sopra il vuoto, con
  la terra attorno), e la riga `blocco: X1 Z1 X2 Z2` per ogni blocco che scivola, anche su stili di altri
  pianeti (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 28 (da 25 a 28 le mappe di Saturno).
- Le prove si compilano una volta sola insieme al gioco: `make` ci mette un minuto invece di un quarto d'ora.

## [0.11.0] - 2026-12-22

Giove, il sesto pianeta: isole sospese sopra il mare di nubi, raffiche di vento, correnti ascensionali,
quattro mostri nuovi con i loro mini-boss, la Grande Macchia Rossa e **Nembo**, che si unisce alla
squadra battendola. Giove si apre battendo il Messaggero alato (anche nei salvataggi in cui è già stato
battuto). In rete gioca solo con console alla 0.11.

### Aggiunto

- Le mappe di Giove, ognuna con il suo aspetto e la sua musica: *Le Fasce* (isole larghe di nuvola
  crema e ocra, i ponti di ghiaccio), *Le Aurore* (il polo: isole di ghiaccio pallido sotto il cielo
  quasi nero, le aurore verdi e azzurre nel vuoto), *L'Ovale Bianco* (isole grigio ardesia attorno alla
  grande tempesta bianca) e l'arena *La Grande Macchia Rossa*, un anello di isole attorno all'occhio
  dell'uragano.
- Il vuoto delle nubi: chi ci finisce coi piedi a terra cade e perde una vita. Nessuna spinta di mostri
  o boss ci porta dentro; il vento sì, se ci si lascia portare.
- Le raffiche (non nell'arena, dove le chiama la macchia): ogni 20–40 secondi, secondo la mappa,
  "ARRIVA UNA RAFFICA!" e le frecce al bordo dello schermo dicono da dove soffierà; dopo 2 secondi il
  vento spinge forte per 4 secondi. Controvento si avanza piano; dietro muri, rocce e quello che è alto
  almeno 1 m si è al riparo: il riparo si vede a terra già durante l'annuncio, e in ogni zona ce n'è uno a
  meno di 7 metri, da qualunque parte soffi.
- Le correnti ascensionali: chi ci entra vola per un secondo lungo l'arco segnato fino a un'altra isola,
  senza prendere colpi né vento, e atterra sempre su terra sicura. Sono scorciatoie: a ogni isola si
  arriva anche a piedi.
- **Nembo**, una nuvola di tempesta (vita 100, 4,8 m/s): il suo fulmine colpisce il mostro più vicino
  entro 7 metri (14) e salta su altri due (10 l'uno); il suo speciale è la pioggia di fulmini, 6 fulmini
  da 30 in un cerchio di 3 metri. Le raffiche non lo spingono. Carte: al livello 3 il fulmine salta su 4
  mostri (CATENA LUNGA), al 6 il cerchio della pioggia è il 40% più grande (GRANDE PIOGGIA), al 9 i fulmini
  della pioggia stordiscono i mostri (FULMINI STORDENTI). Si sceglie dopo aver battuto la macchia; i
  salvataggi della 0.10 si leggono (Nembo parte da zero).
- Mostri di Giove, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **ariete di tempesta**: raspa con lo zoccolo e carica lungo una corsia segnata; contro un muro resta
    stordito;
  - **anguilla dei fulmini**: nuota nelle nubi, dove niente la colpisce, sale sul bordo di un'isola e
    spara il fulmine lungo una corsia segnata (un muro lo ferma);
  - **medusa del vento**: fluttua verso l'eroe più vicino e punge toccando (una alla volta); le raffiche
    la portano via;
  - **balena delle nubi**: enorme e lenta; il soffio a ventaglio colpisce e spinge indietro.
- Mini-boss di Giove: l'**Ariete del tuono** (due cariche di fila, poi la pestata con l'onda; chiama gli
  arieti), il **Re delle anguille** (il fulmine che salta da un eroe all'altro; chiama le meduse), la
  **Balena del temporale** (il soffio largo; si tuffa nelle nubi ed esce sotto un eroe; chiama le meduse).
- La **Grande Macchia Rossa**, il boss di Giove, un uragano vivo sopra il vuoto in mezzo all'arena: il
  suo vortice tira piano gli eroi, e i colpi passano solo quando apre l'occhio (4 secondi, ogni 8–9).
  Attacca con le braccia di tempesta che girano, i fulmini dal cielo e i blocchi di ghiaccio, tutti
  segnati prima. A due terzi e a un terzo della vita le carte, "LA MACCHIA ROSSA SI GONFIA!" e una
  raffica nell'arena; nell'ultima fase le braccia sono tre e l'occhio si apre più di rado ma più a lungo.
  Battuta, "Nembo si unisce a voi!" e l'uragano si calma.
- Compiti di Giove nella seconda zona: *Abbattete i nidi* delle meduse (Le Fasce), *Resistete* 60 secondi
  (Le Aurore), *Scortate la sonda* (L'Ovale Bianco).
- Sedici effetti e quattro musiche nuove; i testi di Giove e di Nembo nelle 7 lingue.
- Mappe personalizzate su Giove: `mondo: giove`, stili `fasce`, `aurore`, `ovale` e `macchia`, `O` il
  vuoto delle nubi, `^` le correnti ascensionali con una riga `corrente: X Z` ciascuna (dove atterrano:
  il gioco lo controlla), mostri `ariete`, `anguilla`, `medusa` e `balena`, boss `macchia` (sopra il vuoto,
  con l'anello di terra attorno), riga `raffica: OGNI DURATA` o `raffica: no`, anche su stili di altri
  pianeti (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 24 (da 21 a 24 le mappe di Giove).

## [0.10.0] - 2026-12-09

Mercurio, il quinto pianeta: il sole che brucia fuori dall'ombra, il lato della notte, crepe nella
roccia, quattro mostri nuovi con i loro mini-boss, il Messaggero alato e **Lesto**, il primo eroe nuovo,
che si unisce alla squadra battendo il messaggero. Mercurio si apre battendo il Drago di lava (anche nei
salvataggi in cui è già stato battuto). In rete gioca solo con console alla 0.10.

### Aggiunto

- Le mappe di Mercurio, ognuna con il suo aspetto e la sua musica, sotto un cielo nero con le stelle e
  il sole enorme e bianco: *Le Rupi* (scarpate a gradoni sulla roccia grigia e calda, la vecchia sonda
  sotto il suo parasole, le bobine aliene), *Il Terminatore* (la linea tra il giorno e la notte: il lato
  della notte, blu e freddo con la brina, dove il sole non arriva mai), *Le Cavità* (il fondo chiaro dei
  crateri con le cavità che luccicano, i cristalli e il cratere in ombra con il ghiaccio) e l'arena
  *Caloris*, il grande bacino con le creste ad anello e le quattro guglie.
- Il sole (non nell'arena, dove lo chiama il messaggero): ogni 25–50 secondi, secondo la mappa,
  "ARRIVA IL SOLE!" e le frecce al bordo dello schermo dicono da dove verrà la luce; dopo 3 secondi, per
  8 secondi, chi è al sole brucia 6 al secondo (anche in salto). All'ombra di muri, rocce e di quello
  che è alto almeno 1 m, e sul lato della notte, non si brucia: l'ombra si vede a terra già durante
  l'annuncio, e in ogni zona ce n'è una a pochi metri, da qualunque parte venga la luce. I mostri e
  Lesto non bruciano mai.
- Crepe nella roccia: chi ci finisce sopra coi piedi a terra cade e perde una vita; in volo si passano.
  Nessuna spinta (colpi, pugni, corpi, la lingua che tira) ci porta dentro: si ferma sul bordo.
- **Lesto**, una goccia d'argento veloce (vita 90, 5,6 m/s): spara raffiche di quattro gocce d'argento e
  il suo speciale è lo scatto, 6 metri lungo la mira attraverso i mostri (60 a ognuno), senza prendere
  colpi; non brucia mai al sole. Carte: al livello 3 le gocce rimbalzano una volta sui muri (GOCCE A
  RIMBALZO), al 6 lo scatto va il 50% più lontano (SCATTO LUNGO), al 9 lo scatto lascia una scia d'argento
  che rallenta i mostri (SCIA D'ARGENTO). Si sceglie nel menu dei personaggi dopo aver battuto il
  messaggero; i salvataggi della 0.9 si leggono (Lesto parte da zero).
- Mostri di Mercurio, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **lucertola del sole**: corre a scatti, più veloce nella vampata; tira fuori la lingua lungo una
    corsia corta e tira a sé chi resta (mai in una crepa);
  - **cristallo**: resta a 7–10 metri e gira attorno ai muri finché vede l'eroe; segna una corsia di 10
    metri e spara il raggio (un muro lo ferma);
  - **scintilla**: rimbalza come una biglia, punge toccando (una alla volta) e rimbalza via;
  - **golem di ferro**: lento e robusto; lancia il pugno a razzo lungo una corsia segnata, e il pugno
    torna indietro.
- Mini-boss di Mercurio: il **Varano del sole** (la lingua lunga che tira, la coda che gira tutto attorno;
  a metà vita chiama le lucertole), il **Prisma** (un ventaglio di tre raggi, cinque nella vampata, e il
  raggio che gira; chiama le scintille), il **Golem rovente** (due pugni di fila, poi si arroventa e lascia
  pozze di ferro fuso; chiama i golem di ferro).
- Il **Messaggero alato**, il boss di Mercurio: vola sopra l'arena, dove niente lo colpisce, e si posa ai
  piedi di una delle quattro guglie su un cerchio segnato; a terra lancia cinque piume, ognuna sulla sua
  linea segnata, o piomba lungo una corsia segnata. A due terzi e a un terzo della vita le carte, "IL
  MESSAGGERO ACCELERA!" e la vampata del sole; nell'ultima fase la picchiata lascia una scia di luce che
  brucia, e dopo la seconda resta stordito. Battuto, "Lesto si unisce a voi!" (si legge prima di "MAPPA
  COMPLETATA!") e il sole tramonta.
- Compiti di Mercurio nella seconda zona: *Abbattete le bobine* che caricano le scintille (Le Rupi),
  *Resistete* 60 secondi (Il Terminatore), *Scortate la trivella* (Le Cavità).
- Diciassette effetti e quattro musiche nuove; i testi di Mercurio e di Lesto nelle 7 lingue.
- Mappe personalizzate su Mercurio: `mondo: mercurio`, stili `rupi`, `terminatore`, `cavita` e
  `caloris`, casella `n` ombra perenne (il lato della notte), `O` la crepa, mostri `lucertola`,
  `cristallo`, `scintilla` e `golem_ferro`, boss `messaggero` (almeno quattro guglie di muro con due
  caselle d'arena attorno: il gioco lo controlla), riga `sole: OGNI DURATA` o `sole: no`, anche su stili
  di altri pianeti (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 20 (da 17 a 20 le mappe di Mercurio).

## [0.9.0] - 2026-12-08

Venere, il quarto pianeta: lava, acido e crosta che bruciano, la lava che sale, quattro mostri nuovi
con i loro mini-boss e il Drago di lava. Si apre battendo Fobos e Deimos (anche nei salvataggi in cui
sono già stati battuti). In rete gioca solo con console alla 0.9.

### Aggiunto

- Le mappe di Venere, ognuna con il suo aspetto e la sua musica, sotto un cielo giallo e denso:
  *Le Cupole* (cupole di lava larghe e basse, un fiume di lava stretto da saltare, pozze d'acido),
  *Baltis Vallis* (il lungo canale di lava attraverso le tre zone, con i ponti), *Maxwell Montes*
  (vette con la neve di metallo, laghi d'acido nelle valli) e l'arena *Maat Mons*, la caldera con il
  lago di lava in mezzo e le isole.
- Lava, acido e crosta: ci si cammina sopra ma si brucia (la lava 20 al secondo, l'acido 8 e a metà
  velocità, la crosta scura solo quando la lava sale); in aria niente, quindi si saltano. Zolfo non
  brucia. C'è sempre una strada a piedi senza lava, acido né crosta, e nessuna spinta (colpi, onde,
  mostri grossi) ci porta sopra: si ferma al bordo.
- La lava sale (non nell'arena): ogni 25–55 secondi, secondo la mappa, "LA LAVA SALE!" e le crepe
  della crosta si accendono; dopo 3 secondi la crosta è lava per 8 secondi, poi si raffredda.
- Mostri di Venere, ognuno con il suo colpo segnato a terra prima che arrivi (sulla lava non
  bruciano):
  - **salamandra**: sulla lava si tuffa e nuota sotto, dove non si colpisce, ed esce accanto
    all'eroe; da vicino gonfia la gola e soffia una fiamma (un muro la ferma);
  - **sputacido**: resta a distanza e lancia gocce d'acido ad arco sul cerchio dov'è l'eroe; dove
    cadono resta una pozza d'acido per 5 secondi;
  - **moscerini**: volano attorno all'eroe e pungono uno alla volta; abbattuti lasciano una
    nuvoletta di zolfo che brucia anche chi salta;
  - **tartaruga**: lenta e robusta; fuma, poi erutta tre bolle di lava, ognuna sul cerchio di un
    eroe (pozze di lava per 3 secondi).
- Mini-boss di Venere: la **Salamandra di fuoco** (un soffio largo e il tuffo sotto chi le ha fatto
  più male), il **Fiore d'acido** (un ventaglio di tre gocce e la pioggia di sette gocce segnate una
  alla volta), la **Tartaruga montagna** (l'eruzione di cinque bolle, poi si chiude nel guscio e
  rotola lungo una corsia segnata).
- Il **Drago di lava**, il boss di Venere: nuota sotto il lago, dove non si colpisce, ed esce sulla
  riva su un cerchio segnato lanciando chi c'è (sempre su terra sicura); fuori soffia il fuoco, frusta
  con la coda chi gli sta dietro e sputa bolle di lava. A due terzi e a un terzo della vita le carte,
  il ruggito e la lava che sale; nell'ultima fase vola, piomba su un cerchio segnato con l'onda d'urto
  e resta stordito.
- Compiti di Venere nella seconda zona: *Abbattete i camini* di zolfo, da cui escono i moscerini (Le
  Cupole), *Resistete* 60 secondi (Baltis Vallis), *Scortate il pallone* sonda (Maxwell Montes).
- Quindici effetti e quattro musiche nuove; i testi di Venere nelle 7 lingue.
- Mappe personalizzate su Venere: `mondo: venere`, stili `cupole`, `vallis`, `maxwell` e `maat`,
  caselle `L` lava, `A` acido e `l` crosta, mostri `salamandra`, `sputacido`, `moscerino` e
  `tartaruga`, boss `drago` (la riva del lago a meno di 9 m da ogni casella: il gioco lo controlla),
  riga `piena: OGNI DURATA` o `piena: no` (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 16 (da 13 a 16 le mappe di Venere).

## [0.8.0] - 2026-12-07

Marte, il terzo pianeta: tempeste di sabbia che spingono e nascondono, burroni, quattro mostri nuovi
con i loro mini-boss e Fobos e Deimos, le due lune di Marte. Si apre battendo il verme della Luna
(anche nei salvataggi in cui è già stato battuto). In rete gioca solo con console alla 0.8.

### Aggiunto

- Le mappe di Marte, ognuna con il suo aspetto e la sua musica: *Le Dune Rosse* (dune e rocce
  scolpite dal vento, la vecchia sonda con il paracadute), *Valles Marineris* (il grande canyon a
  terrazze, burroni che si passano sui ponti di roccia), *Il Polo Nord* (ghiaccio bianco e rosa,
  crepe, le cupole di una base) e l'arena *Il Monte Olimpo*, nella caldera del vulcano.
- Tempeste di sabbia (non nell'arena): ogni 35–45 secondi il cielo si fa arancione, "ARRIVA LA
  TEMPESTA!" e le frecce al bordo dello schermo dicono da dove soffierà; poi per 8 secondi il vento
  spinge eroi e mostri che camminano e la sabbia nasconde (si vede fino a circa 7 m dagli eroi, e i
  mostri non vedono chi è più lontano). Dietro muri, rocce e blocchi alti si è al riparo: in ogni
  zona ce n'è uno a pochi metri, da qualunque parte soffi. I segni a terra si vedono sempre.
- Burroni: chi ci finisce sopra coi piedi a terra cade e perde una vita; in volo si passano.
- Mostri di Marte, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **ragno delle dune**: veloce, a zig-zag; si impenna e balza lungo una corsia corta, e dove
    atterra lascia una **ragnatela** che rallenta;
  - **verme sputasabbia**: sotto la sabbia non si colpisce; esce, segna la corsia e spara un getto
    che fa male e spinge indietro (mai dentro un burrone), poi si rituffa;
  - **diavoletti di polvere**: mulinelli che volano sopra burroni e muretti e spingono di lato;
    nel vento più veloci;
  - **rover impazzito**: carica lungo una corsia lunga, contro un muro resta stordito; da vicino
    gira il trapano.
- Mini-boss di Marte: il **Diavolo di polvere** (un piccolo tornado che risucchia chi resta nel suo
  cerchio, con i sassi che gli girano attorno, ma si scappa sempre, anche da una ragnatela, e mai
  dentro un burrone; chiama i diavoletti), il **Ragno gigante** (un gran
  balzo su un cerchio segnato e tre ragnatele a ventaglio; chiama i ragni), il **Rover corazzato**
  (due cariche di fila e il trapano a giro intero; chiama gli sputasabbia).
- **Fobos e Deimos**, il boss di Marte: una luna giù nell'arena e l'altra in cielo, con una vita
  sola. Fobos rotola lungo una corsia e rimbalza sul muro, o salta e ricade con l'onda d'urto;
  Deimos fa tre scatti di fila o spara un anello di schegge lente; quella in cielo fa cadere
  meteoriti; si danno il cambio cadendo su un cerchio segnato. A due terzi e a un terzo della vita
  le carte e l'**eclissi**: le lune si allineano, il mondo si scurisce, "SI ARRABBIANO!", e da lì
  sono più veloci.
- Compiti di Marte nella seconda zona: *Abbattete i nidi* dei ragni (Le Dune Rosse), *Resistete* 60
  secondi con una tempesta in mezzo (Valles Marineris), *Scortate la sonda* (Il Polo Nord).
- Quindici effetti e quattro musiche nuove; i testi di Marte nelle 7 lingue.
- Mappe personalizzate su Marte: `mondo: marte`, stili `dune`, `canyon`, `polo` e `olimpo`, mostri
  `ragno`, `sputasabbia`, `diavoletto` e `rover`, boss `fobos_deimos`, riga `tempesta: OGNI DURATA`
  o `tempesta: no` (`maps/LEGGIMI.txt`).

### Cambiato

- `PUPAZZI_MAPPA` va da 1 a 12 (da 9 a 12 le mappe di Marte).

## [0.7.0] - 2026-12-07

La Luna, il secondo pianeta del viaggio: gravità bassa, crepacci, quattro mostri nuovi con i loro
mini-boss e il verme dei crateri. Si apre battendo il gladiatore (anche nei salvataggi in cui è già
stato battuto). In rete gioca solo con console alla 0.7.

### Aggiunto

- Le mappe della Luna, ognuna con il suo aspetto e la sua musica: *Mare della Tranquillità* (la
  pianura grigia con la vecchia sonda e la bandiera), *I Crateri* (crateri profondi e una mesa in
  mezzo al fossato), *Il Lato Nascosto* (buio, con i cristalli che fanno luce e il radiotelescopio) e
  l'arena *La Tana del Verme*, una conca con sei tane. In SCEGLI LA MAPPA si passa alla Luna con ← →
  (o L1 e R1).
- Gravità bassa: il salto arriva a quasi 3 m e dura 1,6 secondi, fino a 8 m in lungo. Tutto quello
  che vola ad arco (bolle di lava, bombe, frecce, sassi) sale alla stessa altezza ma ci mette 1,6
  volte il tempo, e i cerchi rossi a terra restano di più. All'inizio di ogni mappa della Luna:
  "gravità bassa: i salti vanno più in alto".
- Crepacci: chi ci finisce sopra con i piedi a terra cade e perde una vita, come nei cenote; in volo
  si passano. Le mappe hanno sempre una strada a piedi, i crepacci sono scorciatoie.
- Mostri della Luna, ognuno con il suo colpo segnato a terra prima che arrivi:
  - **pulce lunare**: a sciami, avanza a balzi sopra crepacci e muretti; da vicino si acquatta e
    salta addosso, dove atterra c'è il cerchio;
  - **talpa dei crateri**: corre sotto terra, dove non la colpisce niente; sbuca sotto un eroe dal
    cerchio segnato e lo lancia in aria, poi graffia chi ha accanto e si rituffa;
  - **sputasassi**: quasi fermo, da lontano sputa tre sassi ad arco, ognuno con il suo cerchio;
  - **golem di regolite**: lento e resistentissimo, pesta a terra e parte un'onda d'urto ad anello
    che si salta.
- Mini-boss della Luna, alla fine delle tre mappe: la **Pulce Regina** (gran balzo con il cerchio
  dove atterra e l'onda; chiama le pulci), la **Talpa Gigante** (sbuca con un cerchio più grande e
  corre sotto terra lungo una corsia segnata; chiama le talpe), il **Golem Antico** (due onde di
  fila, un macigno a chi sta lontano; chiama gli sputasassi).
- Il **verme dei crateri**, boss della Luna. Vive sotto terra ed esce dalle tane (prima la tana trema
  e fuma); fuori si può colpire e attacca con raffiche di sassi (3, 5, 7 secondo la fase) oppure si
  abbatte lungo una corsia segnata e resta a terra un momento, quando i colpi fanno di più. Poi
  insegue sotto terra chi gli ha fatto più male ed erutta sotto di lui (cerchio di 2 m: si scappa o
  si salta). A due terzi e a un terzo della vita le carte, il ruggito, le pulci dalle tane e più
  velocità.
- Compiti della Luna nella seconda zona: *Abbattete le antenne* aliene (Mare della Tranquillità),
  *Resistete* 60 secondi (I Crateri), *Scortate il rover* (Il Lato Nascosto).
- Quindici effetti e quattro musiche nuove; i testi della Luna nelle 7 lingue.
- Mappe personalizzate sulla Luna: `mondo: luna`, stili `tranquillita`, `crateri`, `lato_nascosto`
  e `tana`, mostri `pulce`, `talpa`, `sputasassi` e `golem`, boss `verme`, caselle `V` per le tane
  del verme (`maps/LEGGIMI.txt`).
- Per chi sviluppa: ogni pianeta nei suoi file (regole, aspetto, suoni, testi), letti dal codice
  comune attraverso le tabelle del registro; come si aggiunge un pianeta in `docs/pianeti/`.

### Cambiato

- I bersagli di "abbatti" chiamano solo i mostri fino a 150 di vita: golem e guerrieri arrivano solo
  con le ondate (sulla Terra non cambia niente).
- Le mappe personalizzate con un errore dicono le parole giuste del pianeta della mappa.
- `PUPAZZI_MAPPA` va da 1 a 8 (da 5 a 8 le mappe della Luna).

## [0.6.0] - 2026-12-06

La Terra completa, che fa da modello per gli altri pianeti. In rete gioca solo con console alla 0.6.

### Aggiunto

- Compiti nelle zone: la seconda zona di ogni mappa ha un compito. *Abbattete gli obelischi* (Le
  Piramidi): tre obelischi maledetti da distruggere, che chiamano mostri finché restano in piedi.
  *Resistete* (La Grande Muraglia): 60 secondi con le ondate che ricominciano; allo zero i mostri
  rimasti scappano. *Scortate il carro* (Chichén Itzá): il carro con l'idolo avanza sui binari solo
  con un eroe vicino e nessun mostro addosso, e i mostri arrivano man mano che avanza. Una riga
  sotto le tessere dei giocatori dice a che punto è il compito; frecce ai bordi dello schermo verso
  bersagli e carro.
- Mini-boss alla fine di ogni mappa, grandi quasi il doppio, con nome e barra in alto e le mosse
  segnate a terra: lo Scorpione Reale (carica e colpo di coda, chiama scorpioni), il Generale di
  Terracotta (fendente a mezzo giro, chiama arcieri), lo Scarabeo d'Oro (picchiata, libera sciami).
  La mappa è completata quando cade; chi gioca da solo e cade ritrova solo lui.
- Livelli degli eroi: la squadra guadagna esperienza (mostri, mini-boss, boss, mappa finita,
  stelle) che a fine tentativo va a ogni eroe in partita e resta nel salvataggio. Dieci livelli:
  ognuno dà il 4% di vita e il 3% di danni in più, dall'inizio della mappa dopo. A fine mappa
  l'esperienza guadagnata, la barra verso il livello successivo, "LIVELLO n!" e "NUOVA CARTA".
- Carte di livello: dodici carte nuove, tre per eroe, ai livelli 3, 6 e 9. Astro: Raffica lunga,
  Quarto razzo, Colpi esplosivi. Mochi: Sette schegge, Grande balzo, Anello doppio. Marzio: Gelo
  profondo, Grande tempesta, Quarta palla. Zolfo: Serbatoio grande, Sette bolle, Fiamma lunga.
- Bonus dai mostri: ogni tanto un mostro sconfitto lascia uno dei bonus delle casse (più spesso i
  guerrieri, sempre il mini-boss); resta a terra 12 secondi e lampeggia negli ultimi 3.
- Menu dei pianeti: in SCEGLI LA MAPPA i nove pianeti del viaggio, ognuno con il suo disegno; ← →
  (o L1 e R1) cambiano pianeta, ↑ ↓ scelgono la mappa. Un pianeta non ancora nel gioco mostra il suo
  disegno grande e IN ARRIVO; uno chiuso le mappe in grigio e quale boss lo apre.
- Eroi da sbloccare: in CHI GIOCA? dopo i quattro eroi compaiono, chiusi, Lesto, Nembo, Anello,
  Rotolo e Marea, con chi sono e quale boss li sblocca. Accanto al nome di ogni eroe il suo livello.
- Mappe personalizzate: righe `compito N: abbatti | resisti S | scorta` e `miniboss: ...`, caselle
  `K` (bersaglio), `k` (carro) e `:` (binari); regole e controlli in `maps/LEGGIMI.txt`. Una mappa
  con un mini-boss che cammina è rifiutata se lui non riesce ad arrivare vicino a ogni casella
  dell'ultima zona (i passaggi larghi una casella vanno aperti a due o chiusi).
- Sei suoni per compiti e mini-boss, due per l'esperienza e il passaggio di livello.
- Verifiche lunghe come script nel repository (`tools/verifica/`): stessa partita su gcc, clang, PC,
  ARM32 e ARM64, gioco in rete tra PC e core ARM, sanitizer, campagna dei giocatori automatici,
  riferimento di una versione, avvio nel RetroArch a 32 bit della console emulato.

### Cambiato

- Le mappe della Terra durano di più (compito e mini-boss); i giocatori automatici sanno abbattere i
  bersagli, scortare il carro e affrontare i mini-boss.
- In rete si gioca con i livelli di chi ha creato la partita; l'esperienza si salva sulla sua console
  e su quelle che salvano la partita anche lì (per ogni eroe resta il valore più alto).
- I salvataggi delle partite hanno una riga per l'esperienza di ogni eroe (`esperienza.<eroe>`);
  quelli di prima si leggono come sono.
- Il compilatore incrociato va fissato a zig 0.16.0 (`pip install ziglang==0.16.0`).

### Corretto

- I colpi sparati stando attaccati a una cassa, a un'anfora o alla capsula andavano a vuoto: ora
  colpiscono (vale anche per gli obelischi).
- Un numero assurdo in un salvataggio rovinato si leggeva in modo diverso sul core a 32 bit della
  console e sul PC: ora si legge uguale ovunque, riportato nei suoi limiti.

## [0.5.6] - 2026-11-03

### Aggiunto

- GRAFICA nella pausa: le impostazioni di questa console in un riquadro in basso, con il gioco che
  si vede sopra mentre cambiano. Distanza e inclinazione della telecamera (cinque tacche, in mezzo
  come prima), antialias (spostato qui dalla pausa), risoluzione 320×240, 640×480, 960×720 o
  1280×960 (cambia al volo), dettagli alti o bassi (bassi: niente ombre né paesaggio lontano, metà
  delle particelle), margine TV per le TV che tagliano i bordi (l'immagine si rimpicciolisce, con
  dei segni ai quattro angoli mentre lo si sceglie). Restano salvate; in rete ognuno ha le sue.
- Carte al gladiatore: ogni volta che perde un terzo della vita (a 2/3 e a 1/3), prima del ruggito
  si sceglie una carta; una volta per terzo nella mappa (rifare la zona non le ridà).
- Gioco in rete: chi si unisce può salvare la partita anche sulla sua console ("Salvare la partita
  anche su questa console?"), nel primo posto libero o, se sono pieni, in quello scelto; le volte
  dopo si aggiorna lo stesso posto, e quello che la console aveva in più (la stessa partita giocata
  da sola) resta.

### Cambiato

- Nella pausa la voce ANTIALIAS è diventata GRAFICA; in pausa la telecamera segue le impostazioni.
- Ogni partita ha un'identità (`id=` nel suo file) dalla prima volta che si gioca in rete; DUPLICA
  ne dà una nuova alla copia.
- In rete gioca solo con altre console alla 0.5.6.

## [0.5.5] - 2026-11-03

Stesso gioco della 0.5.4: cambiano il codice e il modo di pubblicarlo. In rete gioca solo con
altre console alla 0.5.5.

### Cambiato

- Il gioco si costruisce e si prova da solo su GitHub a ogni modifica (CI); le release si fanno
  con un comando solo: GitHub compila, prova, prepara l'archivio e lo allega con queste note.
- I binari pronti (`dist/`) non sono più nel repository: stanno nell'archivio di ogni release.
- Il codice è riordinato con schemi noti, senza cambiare il gioco (partite, immagini e suoni
  identici, controllati fotogramma per fotogramma): cartelle e livelli per parte del programma,
  tutto lo stato della partita in un oggetto, partita separata dalla grafica (Model-View) con gli
  eventi (Observer), le schermate come stati (State), i due renderer dietro un'interfaccia sola
  (Strategy). Spiegato in `docs/ARCHITETTURA.md`.
- Commenti del codice in inglese.
- Le prove sono in `tests/` e usano doctest: alla fine di ogni programma il conto dei casi e dei
  controlli passati.

## [0.5.4] - 2026-10-30

### Aggiunto

- Gioco in rete nella stessa Wi-Fi: fino a 4 console, ognuna con il suo schermo e la telecamera sul
  suo eroe. Una console crea la partita (con il salvataggio scelto), le altre la trovano da sole e
  si uniscono; i progressi si salvano solo su chi l'ha creata.
- Bonus nelle casse e nelle anfore che si rompono: velocità, furia, invincibile, carica.
- Cancelli a battente nei quattro stili: si aprono cigolando verso chi aspetta e si richiudono
  sbattendo, con polvere e rimbalzo.
- Nome delle partite con la tastiera a schermo (anche subito dopo NUOVA PARTITA e con RINOMINA).
- Banner RITIRA LE TUE CARTE prima della scelta delle carte.
- Antialias fino a 8 campioni (NO, 4X, 8X), con il passaggio da solo a 4 se non si tengono i 60
  fotogrammi al secondo.
- Batteria in alto a destra; carico della CPU (e in rete il tempo di andata e ritorno) con SELECT.

### Rimosso

- La storia all'inizio della campagna.

### Corretto

- Revisione indipendente: chi tornava indietro appena passato il cancello poteva restare chiuso
  fuori; un messaggio di rete costruito apposta bloccava la console che aveva creato la partita;
  4 difetti piccoli.

## [0.5.3] - 2026-10-20

### Aggiunto

- Salvataggi a 4 posti: nuova partita, carica, gestisci (duplica, elimina), con il tempo di gioco.
- Sette lingue: italiano, inglese, spagnolo, portoghese, cinese, giapponese, hindi.
- Visuale più vicina sullo schermo della console, quella larga con l'HDMI (cambia da sola).

### Corretto

- Revisione indipendente: salvataggi illeggibili tenuti da parte, migrazione della 0.5.2 più
  sicura, testi delle carte che uscivano dai riquadri, a capo delle parole troppo lunghe.

## [0.5.2] - 2026-10-19

### Cambiato

- Interfaccia nuova in tutte le schermate e in partita: stile Orbita, colori Tramonto, caratteri
  Chakra Petch, forme calcolate per pixel uguali nel renderer software e in quello GPU.
- Pausa con la voce COMANDI che apre il riquadro dei tasti.

### Corretto

- Revisione indipendente: finestre di chi entra sopra la pausa, note d'errore delle mappe su più
  righe, nomi lunghi delle mappe accorciati.

## [0.5.1] - 2026-10-18

### Aggiunto

- Chichén Itzá al posto di Machu Picchu, con i cenote in cui si cade.
- Scorpione e arciere di terracotta al posto di sciacallo e lama.

### Cambiato

- Visuale da 22 a 30 m; gladiatore che insegue e combatte (fendente, carica, giavellotti, fasi).
- Mappe chiuse e tutte giocabili, controllate al caricamento; l'acqua blocca anche saltando.

### Corretto

- Si poteva camminare fuori dalla parte giocabile delle Piramidi saltando nel Nilo.

## [0.5.0] - 2026-10-17

### Aggiunto

- Tema del sistema solare: la Terra con Le Piramidi, Machu Picchu, La Grande Muraglia e il
  Colosseo con il Gladiatore gigante; eroi Astro, Mochi, Marzio e Zolfo.
- Vite (3 a testa per mappa), giri per pianeta con le stelle, tessere dei giocatori.
- Le altre console come controller senza ritardo (il gioco legge da solo il Remote RetroPad).
- Musiche ed effetti nuovi.

## [0.4.0] - 2026-10-15

### Aggiunto

- Carte a ogni cancello (anche combinate tra due eroi), 3 stelle per mappa con il prigioniero
  nascosto, salvataggio, storia, mostri appesi ai fili che si liberano.
- Sonoro: sintetizzatore nel gioco, effetti e musiche, volumi nella pausa.

## [0.3.2] - 2026-10-15

### Cambiato

- Visuale più larga, antialias 4X sulla GPU, testi rifatti a 640×480.
- Salto su R2 e bomba su L2; quattro livelli di mira (extra morbida in più).

## [0.3.1] - 2026-10-14

### Cambiato

- Mira a ventaglio per tutti; levetta destra più morbida, con la scelta della mira nella pausa.

## [0.3.0] - 2026-10-13

### Aggiunto

- Grafica in stile cartone, mappe da file di testo, quattro personaggi con colpo normale e
  speciale, mostri della prateria e boss albero gigante, bombe, talismani, menu completi.

## [0.2.0] - 2026-10-11

### Aggiunto

- Primo prototipo giocabile: due nemici, livelli a zone con i cancelli, HUD, pausa, riquadro delle
  prestazioni.

## [0.1.0] - 2026-10-08

### Aggiunto

- Prova tecnica: core per RetroArch con renderer software e GPU, stanza di prova, benchmark.

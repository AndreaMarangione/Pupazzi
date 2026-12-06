# Piano fino alla 1.0

Approvato da Andrea il 5/12/2026 ("Va bene l'ordine", "Sì va bene", "Vai procedi"). Le decisioni sul
gioco stanno in `SPECIFICA.md`; qui c'è l'ordine dei lavori, come si lavora e a che punto si è.

## Versioni

| Versione | Contenuto | Stato |
|---|---|---|
| 0.6 | **Terra completa**, modello per gli altri pianeti: compiti nelle zone, mini-boss a fine mappa, livelli degli eroi (1–10, sbloccano carte), bonus anche dai mostri, menu dei 9 pianeti, eroi da sbloccare | fatta il 6/12 |
| 0.7 | **Luna**: gravità bassa. Pulci lunari, talpa dei crateri, sputasassi, golem di regolite. Boss: verme dei crateri | |
| 0.8 | **Marte**: tempeste di sabbia che nascondono e spingono. Ragno delle dune, verme sputasabbia, diavoletti di polvere, rover impazzito. Boss: Fobos e Deimos | |
| 0.9 | **Venere**: pozze d'acido e lava che bruciano. Salamandra di lava, sputacido, moscerini di zolfo, tartaruga vulcano. Boss: drago di lava | |
| 0.10 | **Mercurio**: al sole ci si scotta, all'ombra no. Lucertola del sole, cristallo che spara un raggio, scintille, golem di ferro. Boss: il Messaggero alato. Eroe: Lesto | |
| 0.11 | **Giove**: raffiche di vento, isole da cui si cade. Ariete di tempesta, anguilla dei fulmini, meduse del vento, balena delle nubi. Boss: la Grande Macchia Rossa. Eroe: Nembo | |
| 0.12 | **Saturno**: blocchi di ghiaccio che si muovono. Pattinatore, fromboliere di ghiaccio, schegge degli anelli, colosso di ghiaccio. Boss: il Guardiano degli Anelli. Eroe: Anello | |
| 0.13 | **Urano**: ghiaccio che fa scivolare. Lupo del gelo, pinguino lanciapalle, pipistrelli del gelo, tricheco di metano. Boss: lo yeti di metano. Eroe: Rotolo | |
| 0.14 | **Nettuno**: correnti che trascinano. Squalo delle correnti, pesce lanterna, banco di piranha, granchio corazzato. Boss: il Kraken. Eroe: Marea | |
| 0.15 | **Contro** 2 contro 2 come da specifica, posti vuoti al computer, un'arena per pianeta, anche in rete | |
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

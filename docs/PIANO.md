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

## Progetto della 0.7 (bozza, da rifinire quando la 0.6 è su main)

**Prima il registro dei pianeti** (stesso gioco, verificato con `riferimento.sh`): una tabella dei
mostri (nome, parole per le mappe, pianeta, valori, funzione di aggiornamento), un'interfaccia per i
boss (inizio, passo, stato proprio in un'area generica), una tabella dei pianeti (gravità, elemento,
musiche, eroe). Un file per pianeta nelle regole (`sim/worlds/terra.cpp`, `luna.cpp`...), uno nella
vista (modelli e pose), uno per gli stili delle mappe: così più lavori in parallelo non si toccano. I
giocatori automatici ragionano sulle proprietà dei mostri (vicino/lontano, segni a terra), non sul
tipo. Per ogni pianeta, prima un commit di "contratto" (identificativi, nomi, stile, file delle
mappe, suoni), poi i lavori in parallelo: regole e prove; modelli e stile; mappe; musiche ed effetti.

**Luna.** Gravità 0,4: salti alti (circa 2,5 m) e lunghi (fino a 8 m); i muri restano
invalicabili, i crepacci (caselle `O`, disegnati come crateri profondi) si saltano. Mappe: Mare
della Tranquillità (la vecchia sonda e la bandiera), I crateri (crepacci da saltare), Il lato
nascosto (buio, cristalli luminosi), arena La tana del verme. Mostri: pulci lunari (sciame: saltano,
passano i crepacci), talpa dei crateri (corridore: viaggia sottoterra e sbuca dove segna), sputasassi
(lanciatore: sassi lenti ad arco alto), golem di regolite (grosso: pestone con un'onda ad anello da
saltare). Boss: il verme dei crateri (esce dai crateri dell'arena, sputa sassi, si tuffa e riemerge
sotto gli eroi; vulnerabile quando è fuori). Compiti: antenne aliene da abbattere, resistere,
scortare il rover. Mini-boss: pulce regina, talpa gigante, golem antico.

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

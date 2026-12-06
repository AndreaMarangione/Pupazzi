# Suoni, musiche e testi di un pianeta

Dalla 0.7 ogni pianeta ha i suoi file: chi lavora alla Luna non tocca quelli della Terra né quelli
comuni. Qui come si aggiungono effetti, musiche e testi di un pianeta nuovo (esempio: la Luna).

| Cosa | Dove |
|---|---|
| effetti delle creature, del boss e dei mini-boss; le musiche delle 3 mappe e dell'arena; la taratura | `src/engine/sounds/luna.cpp` (uno nuovo, sul modello di `terra.cpp`) |
| identificativi degli effetti e delle musiche | `src/engine/audio.h`, un blocco del pianeta in fondo a `SoundId` e a `MusicId` |
| la funzione del file e gli strumenti nuovi | `src/engine/audio_int.h` |
| l'ordine dei file | `SOUND_FILES` in `src/engine/audio.cpp` |
| i testi (nomi delle mappe, dei mostri, del boss e dei mini-boss, messaggi delle sue mappe) | `lang/luna.txt` |

Il Makefile compila da solo ogni `src/engine/sounds/*.cpp` (nel core, nelle prove e in `test_audio`).
Quello che resta comune a tutti (eroi, colpi, oggetti, menu, compiti, livelli, strumenti, musica del
titolo e della vittoria) sta in `sounds/comune.cpp` e in `lang/testi.txt`.

## Il commit di "contratto" (uno per pianeta, prima dei lavori in parallelo)

Le sole righe condivise, da mettere tutte insieme in un commit prima di dividersi il lavoro:

1. in `audio.h`, prima di `NSOUNDS`, il blocco degli effetti; prima di `NMUSIC` quello delle musiche:

       // --- Luna (sounds/luna.cpp), 0.7 ---
       SND_FLEA, SND_MOLE, SND_SPITTER, SND_GOLEM, SND_WORM_RISE, ...
       ...
       MUS_MARE, MUS_CRATERI, MUS_LATO_NASCOSTO, MUS_TANA,   // luna

   I valori non cambiano mai: si aggiunge solo in fondo, mai in mezzo e mai riordinando.
2. in `audio_int.h`: `void sounds_luna(SoundFile& f);` sotto `sounds_terra`;
3. in `audio.cpp`: `sounds_luna` in fondo a `SOUND_FILES`;
4. `sounds/luna.cpp` con la funzione vuota (`f.name = "sounds/luna.cpp";`) e `lang/luna.txt` vuoto.

Finché un effetto o una musica del blocco non è definito da nessun file, `audio_init` lo segnala come
errore (in `make test-audio`: "errori nei testi dei brani", con il dettaglio in `build/wav/musica_*.txt`);
lo stesso se due file definiscono lo stesso effetto.

## Effetti

In `sounds/luna.cpp`, nella sua `define_sounds(SDef* S)`, come in `terra.cpp`:

    defsnd(S[SND_FLEA], "pulce", -14.0f, PR_MID, 3, 0.06f, 0.05f);   // nome, picco, priorita', copie, variazione, fusione
    lay(W_PULSE).env(0.002f, 0.02f, 0.08f, 2).hz(900.0f, 1400.0f).bp(2000.0f, 2000.0f, 2.0f).gain(0.6f);

- al massimo 10 strati (`lay`) per effetto; le forme d'onda, i filtri e le opzioni sono in `audio_int.h`;
- il nome (`"pulce"`) deve essere unico in tutto il gioco: la taratura e i file in `build/wav` vanno per nome;
- `peak_db` è il picco voluto (con gli effetti a 8, al centro): la taratura calcola il volume che lo dà.

**Taratura.** Ogni file tiene la tabella `CAL` dei suoi effetti (nome, impronta della definizione,
picco misurato, `skip`). Con l'impronta giusta `audio_init` non sintetizza niente; un effetto nuovo o
cambiato invece si misura all'avvio (si sente lo stesso, ma la partenza è più lenta) e `make
test-audio` fallisce con l'elenco degli effetti da rifare e il loro file. Allora:

    make test-audio                  # scrive build/wav/taratura.txt, una tabella per file
    # copiare la tabella "// sounds/luna.cpp" sopra CAL in sounds/luna.cpp
    make test-audio                  # ora "tabella CAL_TAB giusta"

(il messaggio della prova parla ancora di "CAL_TAB di src/engine/audio.cpp": vale la tabella del file
indicato). Ogni effetto si misura per conto suo (`skip` dice da dove prende i numeri casuali; per gli
effetti nuovi è 0): aggiungere o cambiare un effetto non cambia la taratura degli altri, quindi non si
toccano mai le righe di altri pianeti.

## Musiche

Una funzione `static void song_mare(SongSrc& s)` per brano, sul modello di quelle della Terra
(la notazione è spiegata sopra `song_title` in `sounds/comune.cpp`): `src_defaults(s)`, nome, tempo,
tonalità e modo, accordi, melodia, schemi di basso, accordi, tappeto e arpeggio, batteria. Poi, nella
funzione del file:

    f.song[MUS_MARE] = song_mare;

Gli strumenti sono di tutti (`I_*` in `audio_int.h`, definiti in `sounds/comune.cpp`): uno strumento
nuovo si aggiunge in fondo all'elenco `I_*`, in un blocco commentato del pianeta, e si definisce con
`defsnd(f.ins[I_...], ...)` nel file del pianeta (gli strumenti non hanno taratura). Quale musica suona
in quale mappa lo decide la vista (`src/game/view/view.cpp`), non questi file.

## Ascoltare

`make test-audio` scrive in `build/wav`: `sfx_NN_nome.wav` per ogni effetto da solo,
`musica_nome.wav` e `musica_nome.txt` (il brano battuta per battuta, con le note fuori accordo
segnate `*` e gli errori di lettura) e controlla livelli, picchi e continua. La musica deve stare tra
-28 e -22 dBFS di RMS con la musica a 7, e gli effetti in battaglia almeno 3 LU sopra. Nel gioco:
`tools/verifica/foto.sh` non suona; `build/native/host ... --wav FILE` scrive il sonoro di una partita.

## Testi

`lang/luna.txt` ha lo stesso formato di `lang/testi.txt` (le regole sono in cima a quel file): un
blocco per testo, la riga `it` è la chiave scritta come nel codice (`tr("...")`, `N_("...")`), le 7
lingue, le facce grandi (`@T32`...) prima delle lingue. I programmi leggono `testi.txt` e poi gli
altri `lang/*.txt` in ordine di nome, come un'unica tabella: una chiave in due file è un errore, e ogni
messaggio dice file e riga (`lang/luna.txt:12: chiave doppia ... (anche in lang/testi.txt:600)`). I
nomi delle mappe (`nome:` in `maps/*.txt`) devono stare in qualche file. L'ordine dei file non cambia
niente nel gioco.

Dopo ogni modifica ai testi:

    python3 tools/make_lang.py     # src/engine/lang_data.h, e controlla codice e tabella (make test lo rifà)
    python3 tools/make_font.py     # src/engine/font_hud.h e font_hud_data.h: i caratteri di cinese, giapponese, hindi

(`make_font.py` vuole `uharfbuzz`, `freetype-py` e i Noto Sans CJK del sistema.) I tre file generati
vanno nel commit. Se due lavori in parallelo li cambiano entrambi, dopo l'unione non si risolvono i
conflitti a mano: si rigenerano con i due comandi.

Impaginazione: i testi devono stare nei loro riquadri in tutte le lingue. Lo controllano le prove
(`make test`: `test_lang` e le funzioni `*_layout_ok`, per esempio `task_layout_ok` per la riga del
compito e la barra del mini-boss, `maps_layout_ok` per i nomi delle mappe); le schermate nuove si
guardano con `tools/verifica/foto.sh` in italiano, giapponese e hindi (`PUPAZZI_LINGUA=ja`, `hi`).

## L'atlante dei caratteri

`make_font.py` mette tutti i caratteri in un'immagine larga 2048 e alta quanto serve, arrotondata a
64 righe (non più alle potenze di 2: cresce un po' alla volta), al massimo 4096: oltre si ferma con un
messaggio. Stampa come sono usate le righe; alla 0.6 con la Terra:

    atlante 2048 x 2048, righe usate 2009: facce latine 181 righe, cinese 346, giapponese 264,
    hindi (pezzi delle parole) 205, disegni 98, aloni 834

I testi della Terra in `lang/terra.txt` (19, di cui 13 in `@T32`) costano 166 righe, quasi tutte per
gli aloni dei titoli grandi (113) e per i caratteri cinesi e giapponesi nuovi: un testo piccolo costa
1-2 righe, uno grande (`@T32`) 11-12. Un pianeta con 60 testi, di cui 13 grandi come la Terra (nomi
delle mappe, annunci e sconfitte di boss e mini-boss), costa circa 200-250 righe: con otto pianeti
l'atlante arriva verso 3.800 righe su 4.096. Si usa `@T32` solo per i testi che si scrivono davvero
in grande.

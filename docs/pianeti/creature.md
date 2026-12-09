# Le creature di un pianeta: modelli e pose

Dalla 0.7 l'aspetto di mostri, mini-boss, boss e dei loro colpi sta in un file per pianeta,
`src/game/view/worlds/<pianeta>.cpp` (il Makefile compila da solo ogni file di quella cartella).
Il codice comune (`models.cpp`, `game_draw.cpp`) non chiede mai il tipo (`MO_*`, `BOSS_*`, `SK_*`):
legge le righe delle tabelle. Esempio completo: `worlds/terra.cpp`.

## Dove va cosa

| Cosa | Dove |
|---|---|
| mesh del mostro, del boss, dei colpi del pianeta | il file del pianeta, in una `struct` sua (es. `TerraMeshes T`), non in `Models` |
| pose e disegno (corpo, dettagli del mini-boss, corona, ombra) | il file del pianeta |
| le righe delle tabelle | `src/game/view/worlds/looks.cpp` |
| le dichiarazioni delle funzioni | `src/game/view/draw_int.h`, sezione del pianeta |
| aiuti comuni (forme, pose, ombre) | `src/game/view/draw_int.h` (namespace `look`) |

Tutto il codice del pianeta sta in `namespace look { ... }`; costanti, perni e la `struct` delle mesh
in un `namespace { }` dentro.

## Le tabelle (`worlds/looks.cpp`), una riga per id delle regole

- `MONSTER_LOOKS[MO_*]`: `build` (le mesh), `build_elite` (finiture del mini-boss, 0 se non c'è),
  `draw`, `top` (cima del disegno: barra della salute e fiammella di chi brucia), `bar_w` (larghezza
  della barra sopra la testa, pixel a 640×480), `shadow` (0 piccola, 1 media, 2 grande), `mb_notches`
  (tacche nella barra del mini-boss in alto: dove chiama rinforzi). Una riga in più o in meno di
  `MO_NTYPES` non compila (`static_assert` in `looks.cpp`; lo stesso per `BOSS_LOOKS` e `SHOT_LOOKS`).
- `BOSS_LOOKS[BOSS_*]` (`Boss::type`): `build`, `draw`, `dead_frames` (per quanti fotogrammi si vede
  ancora dopo la sconfitta), `bar_notches` (tacche nella barra del boss: le fasi), `gloom` (0.8: quanto
  scurisce tutto adesso, da 0 a 1, finché è vivo: il cielo verso il rosso-viola scuro e un velo scuro
  sul mondo, con i segni a terra sopra come nella tempesta; l'eclissi di Fobos e Deimos; 0 mai).
- `SHOT_LOOKS[SK_*]`: `build` (0 per i colpi degli eroi, già in `models.cpp`), `draw`, `shadow`
  (scala dell'ombretta messa dopo il disegno; 0 nessuna).

Aggiungere una creatura = una riga + le sue funzioni nel file del pianeta. Le mesh si costruiscono
nell'ordine delle tabelle (mostri, boss, colpi; le finiture dopo la corona comune).

## Le funzioni

```cpp
void build_talpa(void);        // begin(); ...forme...; outline(); end(&L.talpa_body);
void draw_talpa(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void draw_verme(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void draw_sasso(const Game& g, const Shot& s);
```

- Le mesh del pianeta si chiudono con `end(&mesh)`: così si liberano con i modelli (`models_free`).
- `draw` di un mostro riceve `flash` (bianco del colpo), `rise` (0..1, quanto è ancora sotto terra:
  il segno `M.mark_rise` lo mette il codice comune), `sy`, `sxz` (schiacciamento, già per
  `ELITE_SCALE` se è un mini-boss). Disegna il corpo, con `m.elite` le finiture e la corona
  (`M.crown`), e l'ombra: `push(monster_shadow(g, m), ...)` (con `m.rise == 0` se esce da terra).
  Ghiaccio e fiammella di chi brucia li aggiunge il codice comune.
- Tutto va nel fotogramma con `push(mesh, xform, flash, dim)`: l'ordine dei `push` è l'ordine del
  disegno.

## Aiuti disponibili (`draw_int.h`)

- Forme: `ell`, `ball`, `bbox`, `cyl`, `cone`, `ell_rot`, `tube`, `box_rot`, `shine`, `eye`,
  `tri_from`, `shell`, `torus`, `prism`, `blade`, `lathe`, `flat_quad`, `flat_ring`, `flat_disc`;
  `outline()` / `skip_outline()` per il bordo scuro, `unlit(true)` per i colori pieni (occhi che
  brillano, segni a terra); `mb_vert(&B, ...)`, `mb_tri(&B, ...)` per triangoli a mano.
- Pose: `at`, `part`, `limb`, `about`, `hang`, `scaled`, `ground_at`, `xf_axes` (models.h),
  `smooth01`, `span`, `elbow_ik` (braccio in due pezzi), `ground_under`, `shadow(g, k)`.
- Mesh comuni in `M` (`models.h`): `crown`, `alert` ("!"), `stars` (stordito), `glow[PC_*]`, i segni a
  terra che ogni mostro o boss può riusare (`mark_lob`, `mark_fill`, `mark_sector*`, `mark_half*`,
  `mark_lane_*`, `mark_chevron`, `mark_impact`, `mark_crack*`, `rock_spikes`, `ring`...).

Nella tempesta di sabbia (0.8) la vista comune fa il resto: i mostri a più di 7 m da ogni eroe non si
disegnano (`monster_drawn`), la foschia copre il mondo ma non i segni a terra (disegnati dopo il velo,
`FrameDesc::haze_from`). Un mostro che vola nel vento va più veloce: la sua posa può guardare
`storm_on(g)` (il diavoletto gira più svelto).

Su Venere (0.9) la vista comune offre la scia di chi nuota sotto la lava (`push_lava_wake`: la chiama la
posa quando `Monster::under` o `Boss::under` e sotto c'è lava, al posto del corpo; la salamandra mostra
solo la cresta) e l'ombra di un boss in volo (`push_air_shadow`, con `Boss::fly_h`); le fiammelle
sull'eroe che brucia e i numeri arancioni sono comuni. I segni dei soffi stretti (`MK_SWEEP`) hanno le
loro forme per le aperture di `SWEEP_SPANS` (`models.cpp`: le costanti dei soffi di `venere.h`, che
quindi si possono cambiare); un soffio con un'apertura nuova va aggiunto lì (file comune: si chiede),
altrimenti si disegna con il settore del gladiatore.

Su Mercurio (0.10) il raggio dei cristalli si disegna dalla posa (`push_beams` in `view/worlds/mercurio.cpp`:
un lampo lungo la corsia nei primi `BEAM_SHOW_T` fotogrammi dopo il colpo; per il ventaglio del prisma
`mon::beam_len` di ogni raggio), la lingua delle lucertole anche (dalla posa, lungo `Monster::el_yaw`). Le
ombre del sole, la scia d'argento di Lesto e la pozza di ferro fuso sono comuni (`game_draw.cpp`,
`models.cpp`); l'ombra a terra del messaggero in volo è `push_air_shadow`, come per il drago.

Su Giove (0.11) il lampo di ogni fulmine è comune (`SK_BOLT`: `draw_bolt` in `game_draw.cpp` allunga la
mesh `M.bolt` da `Shot::pos` a `Shot::dest`): le anguille, il re delle anguille e la macchia lo lanciano
con il loro colpo (`mon::beam_blow`, `chain_fire`), non lo disegnano. Chi nuota nelle nubi
(`Monster::under` sopra il vuoto) mostra solo la sua scia (`push_cloud_wake`, in `view/worlds/giove.cpp`).
I soffi della balena e della balena del temporale e le braccia della macchia hanno le aperture che ci
sono già in `SWEEP_SPANS` (0,55, 0,85 e 0,42: le costanti di `giove.h`). Le stelline sopra un mostro
stordito (`Monster::stun_t`), la pioggia di fulmini di Nembo, le strisce del vento, il riparo a terra e
le correnti ascensionali sono comuni (`game_draw.cpp`, `models.cpp`).

## Limiti (docs/LAVORARE.md)

Un mostro 400–1.000 triangoli (tutti i pezzi insieme, contorno compreso), un personaggio
1.000–1.500; il mini-boss è lo stesso mostro più grande, con finiture leggere. Per contare: `m.nt` di
ogni mesh dopo `end`, per esempio con un `plat_log` provvisorio in `build_*`.

## Guardare il risultato

- `tools/verifica/foto.sh /tmp/f "300,600,900" "" PUPAZZI_BOT=2 PUPAZZI_GIOCATORI=2 PUPAZZI_MAPPA=1`:
  PNG dei fotogrammi scelti, con i giocatori automatici in una mappa.
- `./build/native/test_boss --immagini /tmp/b`: le mosse del boss; `./build/native/test_tasks
  --immagini /tmp/t`: compiti e mini-boss (PPM 640×480, renderer software).
- Prima di consegnare un lavoro che non deve cambiare il gioco: `tools/verifica/riferimento.sh registra
  DIR` prima e dopo, poi `confronta`: ogni riga IDENTICO.

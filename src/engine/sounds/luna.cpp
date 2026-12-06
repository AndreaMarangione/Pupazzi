// The Moon (0.7): the sounds of its monsters (fleas, moles, spitters, golems), of the mini-bosses, of
// the crater worm and of the fall into a deep crevasse; the tunes of its maps (Mare della
// Tranquillita', Crateri, Lato nascosto) and of the worm's den. The ids are in audio.h (block of the
// Moon), the instruments in audio_int.h.
//
// PLACEHOLDER (slice L4, see docs/pianeti/luna.md): every sound and every tune here is a simple
// stand-in, so that the game has something to play. L4 replaces them all, with the same ids and the
// same names, and writes the CAL table again (make test-audio prints it).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // PLACEHOLDER: flea hop, a light rising "boing" with a tick of the legs
  defsnd(S[SND_FLEA_HOP], "pulce_salto", -18.0f, PR_LOW, 3, 0.08f, 0.05f);
  lay(W_SINE).env(0.001f, 0.0f, 0.07f, 2).hz(520.0f, 1100.0f, 0.06f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(3000.0f, 3000.0f, 2.0f).gain(0.4f);

  // PLACEHOLDER: flea pounce, a quick whoosh and a chitter
  defsnd(S[SND_FLEA_POUNCE], "pulce_balzo", -13.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_NOISE).env(0.03f, 0.0f, 0.08f, 2).bp(900.0f, 2800.0f, 1.5f, 0.1f).gain(1.0f);
  lay(W_PULSE).at(0.05f).width(0.15f).hz(40.0f).env(0.002f, 0.06f, 0.04f, 2).bp(2600.0f, 2600.0f, 3.0f).gain(0.9f);

  // PLACEHOLDER: mole digging, gravel crunching under the regolith
  defsnd(S[SND_MOLE_DIG], "talpa_scava", -18.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_GRAIN).hz(300.0f, 700.0f).grain(60.0f, 0.03f).env(0.02f, 0.12f, 0.1f, 2).gain(0.6f);
  lay(W_NOISE).env(0.02f, 0.1f, 0.1f, 2).lp(900.0f, 500.0f).gain(0.5f);

  // PLACEHOLDER: mole coming out, a burst of earth and a squeak
  defsnd(S[SND_MOLE_OUT], "talpa_esce", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.18f, 2).lp(2500.0f, 500.0f, 0.8f, 0.18f).gain(1.2f);
  lay(W_SINE).env(0.002f, 0.01f, 0.15f, 2).hz(260.0f, 90.0f, 0.1f, P_OUT).gain(0.7f);
  lay(W_SAW).at(0.08f).env(0.01f, 0.05f, 0.08f, 2).hz(900.0f, 1300.0f, 0.1f).bp(1400.0f, 1400.0f, 2.0f).gain(0.4f);

  // PLACEHOLDER: the spitter spits a stone, a hollow "ptoo"
  defsnd(S[SND_SPIT], "sputo", -12.0f, PR_MID, 3, 0.05f, 0.06f);
  lay(W_FM).env(0.002f, 0.0f, 0.1f, 2).hz(180.0f, 120.0f, 0.08f, P_OUT).fm(1.0f, 3.0f, 0.5f).gain(0.6f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.05f, 2).bp(1200.0f, 700.0f, 1.2f).gain(0.8f);

  // PLACEHOLDER: a stone lands, a dull thud and a crack
  defsnd(S[SND_STONE_LAND], "sasso_a_terra", -13.0f, PR_MID, 3, 0.06f, 0.05f);
  lay(W_SINE).env(0.002f, 0.01f, 0.14f, 2).hz(240.0f, 70.0f, 0.1f, P_OUT).gain(0.8f);
  lay(W_CRACK).hz(300.0f, 120.0f).env(0.003f, 0.03f, 0.12f, 2).bp(1200.0f, 800.0f, 1.2f).gain(1.6f);
  lay(W_SNOISE).hz(4000.0f).env(0.002f, 0.01f, 0.1f, 2).lp(2000.0f, 500.0f, 0.8f, 0.1f).gain(0.6f);

  // PLACEHOLDER: the golem stomps, a heavy low thud
  defsnd(S[SND_GOLEM_STOMP], "golem_pestone", -10.0f, PR_HIGH, 2, 0.03f, 0.1f);
  lay(W_SINE).env(0.002f, 0.02f, 0.3f, 2).hz(130.0f, 45.0f, 0.15f, P_OUT).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.01f, 0.12f, 2).hz(360.0f, 180.0f, 0.08f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.2f, 2).lp(1500.0f, 300.0f, 0.8f, 0.2f).gain(1.0f);

  // PLACEHOLDER: the shock wave running over the ground, a rolling rumble
  defsnd(S[SND_SHOCKWAVE], "onda_urto", -11.0f, PR_HIGH, 2, 0.03f, 0.15f);
  lay(W_NOISE).env(0.05f, 0.2f, 0.4f, 2).bp(500.0f, 250.0f, 0.9f, 0.6f).gain(1.4f);
  lay(W_GRAIN).hz(150.0f, 400.0f).grain(70.0f, 0.04f).env(0.05f, 0.2f, 0.4f, 2).gain(0.5f);

  // PLACEHOLDER: the ancient golem throws a boulder, a grunt and a whoosh
  defsnd(S[SND_BOULDER], "masso", -11.0f, PR_HIGH, 2, 0.03f, 0.15f);
  lay(W_SAW).env(0.05f, 0.1f, 0.15f, 2).hz(85.0f, 70.0f).bp(600.0f, 600.0f, 2.0f).gain(1.2f);
  lay(W_NOISE).at(0.15f).env(0.08f, 0.0f, 0.2f, 2).bp(600.0f, 2000.0f, 1.4f, 0.25f).gain(1.0f);

  // PLACEHOLDER: the worm moving under the ground, a deep rumble
  defsnd(S[SND_WORM_RUMBLE], "verme_brontolio", -14.0f, PR_MID, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.1f, 0.3f, 0.3f, 2).lp(400.0f, 300.0f, 1.0f).gain(1.6f);
  lay(W_SINE).env(0.1f, 0.3f, 0.3f, 2).hz(70.0f, 60.0f).vib(9.0f, 1.0f).gain(0.6f);

  // PLACEHOLDER: the worm bursting out of the ground
  defsnd(S[SND_WORM_OUT], "verme_esce", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_WORM_OUT].duck = 0.85f;
  lay(W_NOISE).env(0.005f, 0.05f, 0.5f, 2).lp(3000.0f, 400.0f, 0.8f, 0.5f).gain(1.4f);
  lay(W_SINE).env(0.005f, 0.05f, 0.4f, 2).hz(160.0f, 50.0f, 0.3f, P_OUT).gain(0.8f);
  lay(W_CRACK).hz(260.0f, 80.0f).env(0.01f, 0.1f, 0.4f, 2).bp(1200.0f, 700.0f, 1.0f).gain(1.6f);

  // PLACEHOLDER: the worm diving back under the ground, a falling hiss of earth
  defsnd(S[SND_WORM_DIVE], "verme_si_tuffa", -10.0f, PR_HIGH, 1, 0.02f, 0.2f);
  lay(W_NOISE).env(0.05f, 0.1f, 0.4f, 2).bp(2000.0f, 300.0f, 1.2f, 0.5f).ccurve(P_OUT).gain(1.4f);
  lay(W_SINE).at(0.2f).env(0.005f, 0.02f, 0.25f, 2).hz(140.0f, 50.0f, 0.15f, P_OUT).gain(0.7f);

  // PLACEHOLDER: the worm roars
  defsnd(S[SND_WORM_ROAR], "verme_ruggito", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_WORM_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.1f, 0.5f, 0.5f, 2).hz(70.0f, 55.0f, 1.0f).bp(500.0f, 500.0f, 2.5f).vib(5.0f, 0.8f).gain(1.5f);
  lay(W_SAW).env(0.1f, 0.5f, 0.5f, 2).hz(70.0f, 55.0f, 1.0f).bp(900.0f, 900.0f, 3.5f).vib(5.0f, 0.8f).gain(0.7f);
  lay(W_NOISE).env(0.1f, 0.5f, 0.5f, 2).bp(700.0f, 700.0f, 0.8f).gain(0.5f);

  // PLACEHOLDER: the worm's body slams on the ground
  defsnd(S[SND_WORM_SLAM], "verme_schianto", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_WORM_SLAM].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.02f, 0.4f, 2).hz(120.0f, 40.0f, 0.2f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.3f, 2).lp(2500.0f, 400.0f, 0.8f, 0.3f).gain(1.3f);
  lay(W_CRACK).at(0.02f).hz(240.0f, 70.0f).env(0.01f, 0.08f, 0.4f, 2).bp(1100.0f, 800.0f, 1.0f).gain(1.6f);

  // PLACEHOLDER: the fall into a deep crevasse of the Moon (a life is lost): the whistle of the fall
  // and, far below, a dull thud (no water: the Moon's version of the cenote)
  defsnd(S[SND_CREVASSE], "crepaccio", -10.0f, PR_TOP, 2, 0.02f, 0.3f);
  S[SND_CREVASSE].duck = 0.8f;
  lay(W_NOISE).env(0.25f, 0.15f, 0.3f, 2).bp(1600.0f, 420.0f, 1.6f, 0.7f).ccurve(P_IN).gain(2.0f);
  lay(W_SINE).env(0.2f, 0.1f, 0.4f, 2).hz(1250.0f, 380.0f, 0.7f, P_IN).gain(0.35f);
  lay(W_SINE).at(0.8f).env(0.002f, 0.02f, 0.3f, 2).hz(220.0f, 70.0f, 0.15f, P_OUT).gain(0.8f);
  lay(W_NOISE).at(0.8f).env(0.003f, 0.02f, 0.3f, 2).lp(1200.0f, 300.0f, 0.8f, 0.3f).gain(0.8f);
}

// --- the tunes ---------------------------------------------------------------------------------------
// PLACEHOLDER: all four alike (soft lead, warm pad, glass arpeggio, soft bass, light drums), each in its
// own key and tempo: one bar of intro, then eight bars in a loop (from bar 2).

static void song_placeholder(SongSrc& s, const char* name, float bpm, int key, int mode, float gain, const char* chords,
                             const char* lead) {
  src_defaults(s);
  s.name = name; s.bpm = bpm; s.swing = 0.5f; s.loop = 1; s.key = key; s.mode = mode; s.gain = gain;
  s.chords = chords;
  s.lead = lead;
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.34f, 0.0f, 0.25f, 0.9f, 0);
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.9f, 36);
  s.pat[0][0] = "1------- 5-------";
  s.arr[0] = "a aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.15f, -0.15f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "a aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.17f, 0.3f, 0.35f, 0.9f, 67);
  s.pat[3][0] = "0-1-2-1-0-1-2-1-";
  s.arr[3] = "a aaaaaaaa";
  // kick, wooden rim, hi-hat, open hi-hat, finger cymbals, timpani, handclaps
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_HAT, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.35f, 0.3f, 0.12f, 0.1f, 0.16f, 0.3f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "o.o. o.o. o.o. o.o.";
  s.darr = "a aaaaaaaa";
  s.dly_mix = 0.28f; s.dly_fb = 0.35f;
}

static void song_tranquillita(SongSrc& s) {
  song_placeholder(s, "tranquillita", 88.0f, 9, M_DOR, 0.8f,
                   "Am7 | Am7 | Dm7 | Am7 | Fmaj7 | G | Am7 | Em7 | Am7 |",
                   "r:16 | E5:4 G5:4 A5:8 | F5:4 E5:4 D5:8 | C5:4 D5:4 E5:8 | A4:4 C5:4 F5:8 | G5:4 F5:4 D5:8 |"
                   "E5:4 D5:4 C5:4 B4:4 | B4:8 G4:8 | A4:8 C5:4 E5:4 |");
}

static void song_crateri(SongSrc& s) {
  song_placeholder(s, "crateri", 100.0f, 2, M_MIN, 0.8f,
                   "Dm | Dm | Bb | C | Dm | Gm | Bb | C | A |",
                   "r:16 | D5:4 F5:4 A5:8 | Bb5:4 A5:4 F5:8 | G5:4 E5:4 C5:8 | D5:4 F5:4 A5:4 F5:4 | G5:4 Bb5:4 D6:8 |"
                   "D6:4 Bb5:4 F5:8 | E5:4 G5:4 C6:8 | C#5:4 E5:4 A5:8 |");
}

static void song_lato_nascosto(SongSrc& s) {
  song_placeholder(s, "lato_nascosto", 84.0f, 4, M_PHR, 0.8f,
                   "Em | Em | F | Em | Dm | F | G | F | Em |",
                   "r:16 | E5:6 F5:2 G5:8 | A5:4 G5:4 F5:8 | E5:4 B4:4 E5:8 | D5:4 F5:4 A5:8 | C6:4 A5:4 F5:8 |"
                   "G5:4 B5:4 D6:8 | C6:4 A5:4 F5:8 | E5:8 G5:4 B4:4 |");
}

static void song_tana(SongSrc& s) {
  song_placeholder(s, "tana", 132.0f, 0, M_MIN, 0.8f,
                   "Cm | Cm | Ab | Bb | Cm | Fm | Ab | Bb | G |",
                   "r:16 | C5:2 C5:2 Eb5:2 G5:2 C6:8 | Ab5:4 G5:4 Eb5:8 | F5:4 D5:4 Bb4:8 | C5:2 Eb5:2 G5:4 C6:8 |"
                   "C6:4 Ab5:4 F5:8 | Eb5:4 C5:4 Ab4:8 | D5:4 F5:4 Bb5:8 | B4:4 D5:4 G5:8 |");
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
// PLACEHOLDER: L4 writes it again with its own sounds (make test-audio prints the table).
static const CalEntry CAL[] = {
  { "pulce_salto",         0xCC5A43DFu, 0.7638134f,   0 },
  { "pulce_balzo",         0xD92D8C0Cu, 0.531304f,    0 },
  { "talpa_scava",         0xED6D1CCCu, 0.6947875f,   0 },
  { "talpa_esce",          0xBF45A88Cu, 1.198149f,    0 },
  { "sputo",               0x85F65253u, 0.8213627f,   0 },
  { "sasso_a_terra",       0xB7278FBFu, 1.324159f,    0 },
  { "golem_pestone",       0x7BD65168u, 1.569424f,    0 },
  { "onda_urto",           0x9609505Au, 0.8394764f,   0 },
  { "masso",               0xC3D69E54u, 0.8279066f,   0 },
  { "verme_brontolio",     0x742625FAu, 0.9963017f,   0 },
  { "verme_esce",          0xFF861DC3u, 1.618368f,    0 },
  { "verme_si_tuffa",      0x93FF25EAu, 0.9663405f,   0 },
  { "verme_ruggito",       0x501DDD7Du, 1.289716f,    0 },
  { "verme_schianto",      0x1ED84281u, 1.556546f,    0 },
  { "crepaccio",           0x64C3D0F1u, 1.127297f,    0 },
};

void sounds_luna(SoundFile& f) {
  f.name = "sounds/luna.cpp";
  define_sounds(f.snd);
  f.song[MUS_TRANQUILLITA] = song_tranquillita;
  f.song[MUS_CRATERI] = song_crateri;
  f.song[MUS_LATO_NASCOSTO] = song_lato_nascosto;
  f.song[MUS_TANA] = song_tana;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

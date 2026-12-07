// Venus (0.9): the sounds of the ground that burns and of the lava that rises, of its monsters (lava salamanders,
// acid spitters, sulfur gnats, volcano turtles), of the mini-bosses and of the lava dragon; the tunes of its maps
// (Le Cupole, Baltis Vallis, Maxwell Montes) and of the caldera of Maat Mons. The ids are in audio.h (block of
// Venus), the instruments in audio_int.h. The fall into a chasm of Venus plays the Moon's SND_CREVASSE.
//
// PLACEHOLDER (slice V4, see docs/pianeti/venere.md): every sound and every tune here is a simple stand-in, so
// that the game has something to play. V4 replaces them all, with the same ids and the same names, and writes the
// CAL table again (make test-audio prints it).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // PLACEHOLDER: the lava bubbling, a few soft low pops
  defsnd(S[SND_LAVA_BUBBLE], "lava_bolle", -18.0f, PR_LOW, 1, 0.06f, 0.4f);
  lay(W_SINE).env(0.005f, 0.02f, 0.08f, 2).hz(180.0f, 90.0f, 0.06f, P_OUT).gain(0.6f);
  lay(W_SINE).at(0.12f).env(0.005f, 0.02f, 0.08f, 2).hz(150.0f, 70.0f, 0.06f, P_OUT).gain(0.5f);
  lay(W_NOISE).env(0.05f, 0.15f, 0.15f, 2).lp(600.0f, 400.0f, 0.8f).gain(0.4f);

  // PLACEHOLDER: something hot hits the ground, a short sizzle
  defsnd(S[SND_SIZZLE], "sfrigolio", -14.0f, PR_MID, 3, 0.05f, 0.08f);
  lay(W_NOISE).env(0.005f, 0.1f, 0.2f, 2).bp(5000.0f, 3500.0f, 1.5f, 0.3f).gain(1.0f);
  lay(W_SINE).env(0.002f, 0.01f, 0.1f, 2).hz(220.0f, 80.0f, 0.1f, P_OUT).gain(0.5f);

  // PLACEHOLDER: the lava rises, a long rumble that grows
  defsnd(S[SND_LAVA_RISE], "lava_sale", -9.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_LAVA_RISE].duck = 0.8f;
  lay(W_NOISE).env(0.6f, 0.6f, 0.6f, 2).lp(400.0f, 1200.0f, 0.8f, 1.2f).gain(1.6f);
  lay(W_SINE).env(0.6f, 0.6f, 0.6f, 2).hz(55.0f, 90.0f, 1.2f).vib(5.0f, 2.0f).gain(0.6f);

  // PLACEHOLDER: the salamander's breath, a hiss of fire
  defsnd(S[SND_SALA_BREATH], "salamandra_soffio", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.05f, 0.2f, 0.15f, 2).bp(1200.0f, 2400.0f, 1.0f, 0.3f).gain(1.2f);
  lay(W_SAW).env(0.05f, 0.2f, 0.15f, 2).hz(90.0f, 70.0f, 0.3f).lp(600.0f, 600.0f).gain(0.4f);

  // PLACEHOLDER: a salamander dives into the lava or comes out of it, a thick splash
  defsnd(S[SND_SALA_DIVE], "salamandra_tuffo", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.005f, 0.05f, 0.25f, 2).lp(1800.0f, 400.0f, 0.8f, 0.25f).gain(1.2f);
  lay(W_SINE).env(0.005f, 0.02f, 0.15f, 2).hz(160.0f, 60.0f, 0.15f, P_OUT).gain(0.6f);

  // PLACEHOLDER: the acid spitter spits, a wet "ptoo"
  defsnd(S[SND_ACID_SPIT], "sputacido_sputo", -14.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_SINE).env(0.005f, 0.03f, 0.08f, 2).hz(420.0f, 180.0f, 0.08f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.005f, 0.03f, 0.1f, 2).bp(2200.0f, 1200.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: a drop of acid lands, a splash with a fizz
  defsnd(S[SND_ACID_SPLASH], "acido_schizzo", -14.0f, PR_MID, 3, 0.05f, 0.08f);
  lay(W_NOISE).env(0.003f, 0.05f, 0.25f, 2).bp(3500.0f, 6000.0f, 1.5f, 0.25f).gain(1.0f);
  lay(W_SINE).env(0.003f, 0.02f, 0.1f, 2).hz(300.0f, 120.0f, 0.1f, P_OUT).gain(0.4f);

  // PLACEHOLDER: the gnats, a thin buzz
  defsnd(S[SND_GNAT_BUZZ], "moscerini_ronzio", -18.0f, PR_LOW, 2, 0.08f, 0.2f);
  lay(W_SAW).env(0.05f, 0.25f, 0.1f, 2).hz(420.0f, 440.0f).vib(28.0f, 3.0f).bp(2000.0f, 2000.0f, 2.0f).gain(0.6f);

  // PLACEHOLDER: the little cloud of sulfur where a gnat falls, a soft puff
  defsnd(S[SND_SULFUR_PUFF], "zolfo_nuvola", -15.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_NOISE).env(0.01f, 0.08f, 0.25f, 2).bp(700.0f, 300.0f, 1.0f, 0.3f).gain(1.1f);

  // PLACEHOLDER: the turtle's volcano erupts, a deep boom with a crackle
  defsnd(S[SND_TURTLE_ERUPT], "tartaruga_eruzione", -10.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_SINE).env(0.002f, 0.03f, 0.35f, 2).hz(90.0f, 40.0f, 0.3f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.3f, 2).lp(2500.0f, 500.0f, 0.8f, 0.3f).gain(1.1f);
  lay(W_GRAIN).hz(600.0f, 1400.0f).grain(90.0f, 0.02f).env(0.01f, 0.1f, 0.3f, 2).gain(0.4f);

  // PLACEHOLDER: the mountain turtle closes in its shell and rolls, a stone rumble
  defsnd(S[SND_SHELL_ROLL], "guscio_rotola", -12.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.05f, 0.3f, 0.3f, 2).lp(700.0f, 900.0f, 0.8f).gain(1.4f);
  lay(W_SINE).env(0.05f, 0.3f, 0.3f, 2).hz(70.0f, 60.0f).vib(9.0f, 4.0f).gain(0.6f);

  // PLACEHOLDER: the dragon roars, a long low growl
  defsnd(S[SND_DRAGON_ROAR], "drago_ruggito", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_DRAGON_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.1f, 0.6f, 0.5f, 2).hz(70.0f, 50.0f, 1.0f).bp(500.0f, 500.0f, 2.5f).vib(5.0f, 1.0f).gain(1.3f);
  lay(W_NOISE).env(0.1f, 0.6f, 0.5f, 2).bp(600.0f, 600.0f, 0.8f).gain(0.6f);

  // PLACEHOLDER: the dragon's breath of fire, a roaring blast
  defsnd(S[SND_DRAGON_BREATH], "drago_soffio", -9.0f, PR_TOP, 1, 0.02f, 0.3f);
  lay(W_NOISE).env(0.08f, 1.2f, 0.3f, 2).bp(900.0f, 1800.0f, 0.8f, 1.0f).gain(1.5f);
  lay(W_SAW).env(0.08f, 1.2f, 0.3f, 2).hz(60.0f, 55.0f).lp(500.0f, 500.0f).gain(0.5f);

  // PLACEHOLDER: the dragon comes out of the lava, a great splash and a boom
  defsnd(S[SND_DRAGON_EMERGE], "drago_emerge", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_DRAGON_EMERGE].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.02f, 0.45f, 2).hz(110.0f, 40.0f, 0.25f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.08f, 0.45f, 2).lp(2200.0f, 300.0f, 0.8f, 0.45f).gain(1.4f);

  // PLACEHOLDER: the dragon's wings, a heavy beat of air
  defsnd(S[SND_DRAGON_WINGS], "drago_ali", -13.0f, PR_MID, 1, 0.05f, 0.2f);
  lay(W_NOISE).env(0.02f, 0.05f, 0.2f, 2).lp(500.0f, 250.0f, 0.8f, 0.2f).gain(1.3f);
  lay(W_NOISE).at(0.25f).env(0.02f, 0.05f, 0.2f, 2).lp(500.0f, 250.0f, 0.8f, 0.2f).gain(1.0f);
}

// --- the tunes ---------------------------------------------------------------------------------------
// PLACEHOLDER: all four alike (soft lead, warm pad, glass arpeggio, soft bass, light drums), each in its own key and
// tempo: one bar of intro, then eight bars in a loop (from bar 2).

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

static void song_cupole(SongSrc& s) {
  song_placeholder(s, "cupole", 92.0f, 9, M_DOR, 0.62f,
                   "Am7 | Am7 | D | Am7 | F | G | Am7 | Em7 | Am7 |",
                   "r:16 | E5:4 G5:4 A5:8 | F#5:4 E5:4 D5:8 | C5:4 D5:4 E5:8 | A4:4 C5:4 F5:8 | G5:4 F5:4 D5:8 |"
                   "E5:4 D5:4 C5:4 B4:4 | B4:8 G4:8 | A4:8 C5:4 E5:4 |");
}

static void song_vallis(SongSrc& s) {
  song_placeholder(s, "vallis", 108.0f, 4, M_MIN, 0.62f,
                   "Em | Em | C | D | Em | Am | C | D | B |",
                   "r:16 | E5:4 G5:4 B5:8 | C6:4 B5:4 G5:8 | A5:4 F#5:4 D5:8 | E5:4 G5:4 B5:4 G5:4 | A5:4 C6:4 E6:8 |"
                   "E6:4 C6:4 G5:8 | F#5:4 A5:4 D6:8 | D#5:4 F#5:4 B5:8 |");
}

static void song_maxwell(SongSrc& s) {
  song_placeholder(s, "maxwell", 84.0f, 2, M_MIN, 0.62f,
                   "Dm | Dm | Bb | C | Dm | Gm | Bb | C | A |",
                   "r:16 | D5:6 E5:2 F5:8 | G5:4 F5:4 D5:8 | C5:4 A4:4 F4:8 | D5:4 F5:4 A5:8 | G5:4 Bb5:4 D5:8 |"
                   "F5:4 D5:4 Bb4:8 | C5:4 E5:4 G5:8 | A4:8 C#5:4 E5:4 |");
}

static void song_maat(SongSrc& s) {
  song_placeholder(s, "maat", 138.0f, 1, M_PHR, 0.62f,
                   "C#m | C#m | D | C#m | Bm | D | E | D | C#m |",
                   "r:16 | C#5:2 C#5:2 E5:2 G#5:2 C#6:8 | D6:4 C#6:4 A5:8 | G#5:4 E5:4 C#5:8 | B4:2 D5:2 F#5:4 B5:8 |"
                   "A5:4 F#5:4 D5:8 | E5:4 G#5:4 B5:8 | A5:4 F#5:4 D5:8 | C#5:8 G#4:8 |");
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
// PLACEHOLDER: V4 writes it again with its own sounds (make test-audio prints the table).
static const CalEntry CAL[] = {
  { "lava_bolle",          0xC2D25405u, 0.6361395f,   0 },
  { "sfrigolio",           0xD179115Fu, 1.075102f,    0 },
  { "lava_sale",           0xF84076B0u, 1.314958f,    0 },
  { "salamandra_soffio",   0x971AD77Fu, 1.082287f,    0 },
  { "salamandra_tuffo",    0xE4BBEBB2u, 1.132607f,    0 },
  { "sputacido_sputo",     0x9D83154Bu, 0.8777067f,   0 },
  { "acido_schizzo",       0xA6BFB803u, 1.026843f,    0 },
  { "moscerini_ronzio",    0x1D852548u, 0.4037294f,   0 },
  { "zolfo_nuvola",        0x6ED8AFD3u, 0.441859f,    0 },
  { "tartaruga_eruzione",  0x32C7E516u, 1.736141f,    0 },
  { "guscio_rotola",       0xBE2FE8BAu, 1.114143f,    0 },
  { "drago_ruggito",       0xA2A979FAu, 0.9188048f,   0 },
  { "drago_soffio",        0x102709FEu, 1.434101f,    0 },
  { "drago_emerge",        0x937B2F6Cu, 1.604039f,    0 },
  { "drago_ali",           0x7658E873u, 0.3281941f,   0 },
};

void sounds_venere(SoundFile& f) {
  f.name = "sounds/venere.cpp";
  define_sounds(f.snd);
  f.song[MUS_CUPOLE] = song_cupole;
  f.song[MUS_VALLIS] = song_vallis;
  f.song[MUS_MAXWELL] = song_maxwell;
  f.song[MUS_MAAT] = song_maat;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

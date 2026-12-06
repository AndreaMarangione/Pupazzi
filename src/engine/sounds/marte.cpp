// Mars (0.8): the sounds of its monsters (dune spiders, sand spitters, dust devils, mad rovers), of the
// mini-bosses, of the sand storms and of Phobos and Deimos; the tunes of its maps (Dune Rosse, Valles
// Marineris, Polo Nord) and of the caldera of Olympus Mons. The ids are in audio.h (block of Mars), the
// instruments in audio_int.h. The fall into a ravine of Mars plays the Moon's SND_CREVASSE.
//
// PLACEHOLDER (slice M4, see docs/pianeti/marte.md): every sound and every tune here is a simple
// stand-in, so that the game has something to play. M4 replaces them all, with the same ids and the
// same names, and writes the CAL table again (make test-audio prints it).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // PLACEHOLDER: the spider rears up, a dry hiss
  defsnd(S[SND_SPIDER_HISS], "ragno_soffio", -15.0f, PR_MID, 2, 0.06f, 0.08f);
  lay(W_NOISE).env(0.03f, 0.1f, 0.12f, 2).bp(4200.0f, 3000.0f, 2.0f).gain(1.0f);

  // PLACEHOLDER: the spider leaps, a quick whoosh with a click of the legs
  defsnd(S[SND_SPIDER_LEAP], "ragno_balzo", -13.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_NOISE).env(0.02f, 0.0f, 0.1f, 2).bp(800.0f, 2600.0f, 1.5f, 0.1f).gain(1.0f);
  lay(W_PULSE).width(0.15f).hz(50.0f).env(0.002f, 0.04f, 0.03f, 2).bp(3000.0f, 3000.0f, 3.0f).gain(0.6f);

  // PLACEHOLDER: a cobweb laid on the ground, a soft sticky stretch
  defsnd(S[SND_WEB], "ragnatela", -16.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_SINE).env(0.01f, 0.05f, 0.12f, 2).hz(700.0f, 400.0f, 0.15f).vib(18.0f, 1.5f).gain(0.5f);
  lay(W_NOISE).env(0.01f, 0.03f, 0.1f, 2).bp(2500.0f, 1500.0f, 2.5f).gain(0.4f);

  // PLACEHOLDER: digging under the sand, a soft rushing of grains
  defsnd(S[SND_SAND_DIG], "sabbia_scava", -18.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_GRAIN).hz(500.0f, 1200.0f).grain(80.0f, 0.02f).env(0.03f, 0.12f, 0.12f, 2).gain(0.6f);
  lay(W_NOISE).env(0.03f, 0.1f, 0.12f, 2).bp(1800.0f, 1200.0f, 1.2f).gain(0.4f);

  // PLACEHOLDER: the jet of sand, a hard blast of grains
  defsnd(S[SND_SAND_JET], "getto_di_sabbia", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_NOISE).env(0.005f, 0.15f, 0.2f, 2).bp(1500.0f, 3500.0f, 1.0f, 0.2f).gain(1.4f);
  lay(W_GRAIN).hz(800.0f, 1600.0f).grain(120.0f, 0.015f).env(0.005f, 0.15f, 0.2f, 2).gain(0.6f);

  // PLACEHOLDER: the dust devil's whirl, a rising and falling whistle of wind
  defsnd(S[SND_DEVIL_WHIRL], "diavoletto_vortice", -16.0f, PR_LOW, 2, 0.08f, 0.15f);
  lay(W_NOISE).env(0.1f, 0.2f, 0.2f, 2).bp(900.0f, 1800.0f, 3.0f, 0.25f).gain(1.2f);
  lay(W_SINE).env(0.1f, 0.2f, 0.2f, 2).hz(600.0f, 900.0f, 0.3f).vib(7.0f, 2.0f).gain(0.25f);

  // PLACEHOLDER: the rover's engine, a buzzing whine
  defsnd(S[SND_ROVER_ENGINE], "rover_motore", -17.0f, PR_LOW, 2, 0.05f, 0.15f);
  lay(W_SAW).env(0.03f, 0.2f, 0.1f, 2).hz(110.0f, 150.0f, 0.2f).lp(900.0f, 900.0f).gain(0.8f);
  lay(W_PULSE).width(0.3f).env(0.03f, 0.2f, 0.1f, 2).hz(220.0f, 300.0f, 0.2f).bp(1500.0f, 1500.0f, 2.0f).gain(0.3f);

  // PLACEHOLDER: the rover crashes into a wall, a metal clang and a thud
  defsnd(S[SND_ROVER_CRASH], "rover_schianto", -9.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_FM).env(0.002f, 0.02f, 0.35f, 2).hz(320.0f, 260.0f, 0.2f).fm(1.41f, 4.0f, 0.3f).gain(0.6f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.25f, 2).lp(3000.0f, 500.0f, 0.8f, 0.25f).gain(1.2f);
  lay(W_SINE).env(0.002f, 0.01f, 0.2f, 2).hz(150.0f, 50.0f, 0.12f, P_OUT).gain(0.7f);

  // PLACEHOLDER: the drill, a high grinding whir
  defsnd(S[SND_DRILL], "trapano", -14.0f, PR_MID, 2, 0.04f, 0.12f);
  lay(W_SAW).env(0.02f, 0.25f, 0.1f, 2).hz(520.0f, 560.0f).vib(30.0f, 1.0f).bp(2000.0f, 2000.0f, 2.0f).gain(0.8f);
  lay(W_NOISE).env(0.02f, 0.25f, 0.1f, 2).bp(4000.0f, 4000.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: the storm is coming, a long rising howl of wind
  defsnd(S[SND_STORM_COME], "tempesta_arriva", -9.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_STORM_COME].duck = 0.8f;
  lay(W_NOISE).env(0.8f, 0.8f, 0.8f, 2).bp(300.0f, 1400.0f, 2.0f, 1.6f).gain(1.8f);
  lay(W_SINE).env(0.8f, 0.8f, 0.8f, 2).hz(220.0f, 440.0f, 1.6f).vib(4.0f, 3.0f).gain(0.25f);

  // PLACEHOLDER: a gust of the storm, a rush of wind and sand
  defsnd(S[SND_STORM_GUST], "tempesta_raffica", -13.0f, PR_MID, 1, 0.08f, 0.5f);
  lay(W_NOISE).env(0.3f, 0.3f, 0.6f, 2).bp(500.0f, 1100.0f, 1.2f, 0.6f).gain(1.4f);
  lay(W_GRAIN).hz(1200.0f, 2400.0f).grain(150.0f, 0.01f).env(0.3f, 0.3f, 0.6f, 2).gain(0.3f);

  // PLACEHOLDER: a moon falls into the arena, a deep boom
  defsnd(S[SND_MOON_FALL], "luna_cade", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_MOON_FALL].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.02f, 0.45f, 2).hz(110.0f, 38.0f, 0.25f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.35f, 2).lp(2500.0f, 350.0f, 0.8f, 0.35f).gain(1.3f);
  lay(W_CRACK).at(0.02f).hz(220.0f, 70.0f).env(0.01f, 0.08f, 0.4f, 2).bp(1000.0f, 700.0f, 1.0f).gain(1.5f);

  // PLACEHOLDER: a moon rises into the sky, a rising rumble
  defsnd(S[SND_MOON_RISE], "luna_sale", -11.0f, PR_HIGH, 1, 0.02f, 0.2f);
  lay(W_NOISE).env(0.1f, 0.2f, 0.3f, 2).bp(250.0f, 900.0f, 1.2f, 0.5f).gain(1.4f);
  lay(W_SINE).env(0.1f, 0.2f, 0.3f, 2).hz(60.0f, 140.0f, 0.5f, P_IN).gain(0.6f);

  // PLACEHOLDER: a meteorite falls and lands, a whistle and a burst
  defsnd(S[SND_METEOR], "meteorite", -11.0f, PR_HIGH, 3, 0.05f, 0.08f);
  lay(W_SINE).env(0.05f, 0.1f, 0.05f, 2).hz(1800.0f, 500.0f, 0.2f, P_IN).gain(0.3f);
  lay(W_NOISE).at(0.2f).env(0.002f, 0.02f, 0.25f, 2).lp(3000.0f, 400.0f, 0.8f, 0.25f).gain(1.2f);
  lay(W_SINE).at(0.2f).env(0.002f, 0.01f, 0.2f, 2).hz(200.0f, 60.0f, 0.12f, P_OUT).gain(0.7f);

  // PLACEHOLDER: the roar of the two moons, two voices a fifth apart
  defsnd(S[SND_MOONS_ROAR], "lune_ruggito", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_MOONS_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.1f, 0.5f, 0.5f, 2).hz(65.0f, 52.0f, 1.0f).bp(500.0f, 500.0f, 2.5f).vib(5.0f, 0.8f).gain(1.3f);
  lay(W_SAW).env(0.1f, 0.5f, 0.5f, 2).hz(98.0f, 78.0f, 1.0f).bp(900.0f, 900.0f, 3.0f).vib(6.0f, 0.8f).gain(0.8f);
  lay(W_NOISE).env(0.1f, 0.5f, 0.5f, 2).bp(700.0f, 700.0f, 0.8f).gain(0.5f);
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

static void song_dune(SongSrc& s) {
  song_placeholder(s, "dune", 96.0f, 2, M_DOR, 0.8f,
                   "Dm7 | Dm7 | G | Dm7 | Bb | C | Dm7 | Am7 | Dm7 |",
                   "r:16 | A5:4 C6:4 D6:8 | B5:4 A5:4 G5:8 | F5:4 G5:4 A5:8 | D5:4 F5:4 Bb5:8 | C6:4 Bb5:4 G5:8 |"
                   "A5:4 G5:4 F5:4 E5:4 | E5:8 C5:8 | D5:8 F5:4 A5:4 |");
}

static void song_canyon(SongSrc& s) {
  song_placeholder(s, "canyon", 104.0f, 7, M_MIN, 0.8f,
                   "Gm | Gm | Eb | F | Gm | Cm | Eb | F | D |",
                   "r:16 | G5:4 Bb5:4 D6:8 | Eb6:4 D6:4 Bb5:8 | C6:4 A5:4 F5:8 | G5:4 Bb5:4 D6:4 Bb5:4 | C6:4 Eb6:4 G6:8 |"
                   "G6:4 Eb6:4 Bb5:8 | A5:4 C6:4 F6:8 | F#5:4 A5:4 D6:8 |");
}

static void song_polo(SongSrc& s) {
  song_placeholder(s, "polo", 80.0f, 11, M_MIN, 0.8f,
                   "Bm | Bm | G | A | Bm | Em | G | A | F# |",
                   "r:16 | B5:6 C#6:2 D6:8 | E6:4 D6:4 B5:8 | A5:4 F#5:4 D5:8 | B5:4 D6:4 F#6:8 | E6:4 G6:4 B5:8 |"
                   "D6:4 B5:4 G5:8 | A5:4 C#6:4 E6:8 | F#5:8 A#5:4 C#6:4 |");
}

static void song_olimpo(SongSrc& s) {
  song_placeholder(s, "olimpo", 136.0f, 4, M_PHR, 0.8f,
                   "Em | Em | F | Em | Dm | F | G | F | Em |",
                   "r:16 | E5:2 E5:2 G5:2 B5:2 E6:8 | F6:4 E6:4 C6:8 | B5:4 G5:4 E5:8 | D5:2 F5:2 A5:4 D6:8 |"
                   "C6:4 A5:4 F5:8 | G5:4 B5:4 D6:8 | C6:4 A5:4 F5:8 | E5:8 B4:8 |");
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
// PLACEHOLDER: M4 writes it again with its own sounds (make test-audio prints the table).
static const CalEntry CAL[] = {
  { "ragno_soffio",        0x145BE9D9u, 0.6187033f,   0 },
  { "ragno_balzo",         0x584C96B2u, 0.3878536f,   0 },
  { "ragnatela",           0x823A4F74u, 0.6459534f,   0 },
  { "sabbia_scava",        0x6EC20F58u, 0.7353307f,   0 },
  { "getto_di_sabbia",     0x8F679C01u, 1.367238f,    0 },
  { "diavoletto_vortice",  0x0385C00Bu, 0.619978f,    0 },
  { "rover_motore",        0x935D60FFu, 0.8360306f,   0 },
  { "rover_schianto",      0x9FA89ED8u, 1.79549f,     0 },
  { "trapano",             0xFBDAC381u, 0.7929445f,   0 },
  { "tempesta_arriva",     0x49650D5Eu, 0.9523817f,   0 },
  { "tempesta_raffica",    0x30C41766u, 0.797029f,    0 },
  { "luna_cade",           0x0D59BE31u, 1.634772f,    0 },
  { "luna_sale",           0x1ADEC5FCu, 0.9938258f,   0 },
  { "meteorite",           0xD0352DABu, 1.445219f,    0 },
  { "lune_ruggito",        0x6DE6CB21u, 1.181058f,    0 },
};

void sounds_marte(SoundFile& f) {
  f.name = "sounds/marte.cpp";
  define_sounds(f.snd);
  f.song[MUS_DUNE] = song_dune;
  f.song[MUS_CANYON] = song_canyon;
  f.song[MUS_POLO] = song_polo;
  f.song[MUS_OLIMPO] = song_olimpo;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

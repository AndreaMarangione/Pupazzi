// Mercury (0.10): the sounds of the sun that burns, of its monsters (sun lizards, crystals, sparks, iron golems), of the
// mini-bosses and of the winged messenger, and Lesto's; the tunes of its maps (Le Rupi, Il Terminatore, Le Cavita') and
// of the basin of Caloris. The ids are in audio.h (block of Mercury), the instruments in audio_int.h. The fall into a
// crack of Mercury plays the Moon's SND_CREVASSE; whoever burns in the sun sizzles with Venus's SND_SIZZLE.
//
// PLACEHOLDER (slice M4, see docs/pianeti/mercurio.md): every sound and every tune here is a simple stand-in, so that the
// game has something to play. M4 replaces them all, with the same ids and the same names, and writes the CAL table
// again (make test-audio prints it).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // PLACEHOLDER: the sun is coming (the 3 s of the warning, with "ARRIVA IL SOLE!"): a bright swell that rises
  defsnd(S[SND_SUN_RISE], "sole_arriva", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_SUN_RISE].duck = 0.8f;
  lay(W_SINE).env(0.8f, 0.6f, 0.8f, 2).hz(220.0f, 440.0f, 2.0f, P_IN).vib(5.0f, 3.0f).gain(0.6f);
  lay(W_TRI).at(0.3f).env(0.8f, 0.6f, 0.8f, 2).hz(330.0f, 660.0f, 2.0f, P_IN).gain(0.35f);
  lay(W_NOISE).env(1.2f, 0.4f, 0.8f, 2).bp(1500.0f, 3500.0f, 1.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: the flare, a hot hum that stays on while it lasts (asked again and again: one voice that keeps going)
  defsnd(S[SND_SUN_BURN], "sole_vampata", -16.0f, PR_LOW, 1, 0.05f, 0.0f);
  S[SND_SUN_BURN].flags = SF_LOOP; S[SND_SUN_BURN].keep = 0.6f;
  lay(W_NOISE).env(0.2f, 0.0f, 0.4f, 2).sus(0.7f, 0.4f).bp(1800.0f, 1800.0f, 0.9f).gain(0.6f);
  lay(W_SINE).env(0.2f, 0.0f, 0.4f, 2).sus(0.7f, 0.4f).hz(180.0f).vib(3.0f, 2.0f).gain(0.4f);

  // PLACEHOLDER: the lizard's tongue lashes out, a wet snap
  defsnd(S[SND_LIZARD_TONGUE], "lucertola_lingua", -13.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_SINE).env(0.002f, 0.02f, 0.08f, 2).hz(900.0f, 300.0f, 0.08f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.08f, 2).bp(2500.0f, 1500.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: a dart of the lizard's run, a quick patter
  defsnd(S[SND_LIZARD_RUN], "lucertola_corsa", -18.0f, PR_LOW, 2, 0.08f, 0.2f);
  lay(W_NOISE).env(0.003f, 0.01f, 0.04f, 2).bp(1800.0f, 1800.0f, 2.0f).gain(0.6f);
  lay(W_NOISE).at(0.06f).env(0.003f, 0.01f, 0.04f, 2).bp(1500.0f, 1500.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: the crystal charges (its lane marked), a rising glassy whine
  defsnd(S[SND_CRYSTAL_CHARGE], "cristallo_carica", -14.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_SINE).env(0.4f, 0.2f, 0.1f, 2).hz(600.0f, 1400.0f, 0.7f, P_IN).vib(9.0f, 6.0f).gain(0.6f);
  lay(W_TRI).env(0.4f, 0.2f, 0.1f, 2).hz(1200.0f, 2800.0f, 0.7f, P_IN).gain(0.2f);

  // PLACEHOLDER: the beam, a sharp electric zap
  defsnd(S[SND_CRYSTAL_BEAM], "cristallo_raggio", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_SAW).env(0.002f, 0.05f, 0.2f, 2).hz(1400.0f, 400.0f, 0.2f, P_OUT).bp(2000.0f, 1200.0f, 1.5f).gain(0.8f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.15f, 2).bp(4000.0f, 2000.0f, 1.2f).gain(0.5f);

  // PLACEHOLDER: a spark bounces on a wall, a little ping
  defsnd(S[SND_SPARK_BOUNCE], "scintilla_rimbalzo", -17.0f, PR_LOW, 3, 0.08f, 0.1f);
  lay(W_SINE).env(0.002f, 0.01f, 0.06f, 2).hz(1600.0f, 1100.0f, 0.05f, P_OUT).gain(0.6f);

  // PLACEHOLDER: a spark touches a hero, a crackle
  defsnd(S[SND_SPARK_ZAP], "scintilla_scossa", -14.0f, PR_MID, 2, 0.06f, 0.1f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.1f, 2).bp(3000.0f, 2000.0f, 1.5f).gain(0.9f);
  lay(W_PULSE).env(0.002f, 0.02f, 0.06f, 2).hz(220.0f, 180.0f).gain(0.2f);

  // PLACEHOLDER: the rocket fist is launched, a metal whoosh with a boom
  defsnd(S[SND_FIST_LAUNCH], "pugno_lancio", -11.0f, PR_HIGH, 2, 0.04f, 0.12f);
  lay(W_SINE).env(0.002f, 0.03f, 0.2f, 2).hz(140.0f, 60.0f, 0.2f, P_OUT).gain(0.8f);
  lay(W_NOISE).env(0.01f, 0.1f, 0.3f, 2).bp(800.0f, 2400.0f, 1.0f, 0.3f).gain(0.9f);

  // PLACEHOLDER: the fist comes back and clanks home
  defsnd(S[SND_FIST_RETURN], "pugno_ritorno", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_PULSE).env(0.002f, 0.02f, 0.15f, 2).hz(310.0f, 290.0f).lp(1200.0f, 800.0f).gain(0.4f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.1f, 2).bp(2200.0f, 2200.0f, 2.0f).gain(0.5f);

  // PLACEHOLDER: the iron golem's step, a heavy metal thud
  defsnd(S[SND_IRON_STEP], "golem_ferro_passo", -15.0f, PR_LOW, 2, 0.06f, 0.15f);
  lay(W_SINE).env(0.002f, 0.02f, 0.15f, 2).hz(80.0f, 50.0f, 0.12f, P_OUT).gain(0.8f);
  lay(W_PULSE).env(0.002f, 0.01f, 0.08f, 2).hz(160.0f, 150.0f).lp(600.0f, 400.0f).gain(0.2f);

  // PLACEHOLDER: molten iron pours where the glowing golem stamps, a heavy sizzle
  defsnd(S[SND_MOLTEN], "ferro_fuso", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.005f, 0.1f, 0.3f, 2).bp(3500.0f, 1500.0f, 1.2f, 0.3f).gain(1.0f);
  lay(W_SINE).env(0.005f, 0.02f, 0.2f, 2).hz(120.0f, 60.0f, 0.2f, P_OUT).gain(0.5f);

  // PLACEHOLDER: the messenger's cry, a long metallic screech
  defsnd(S[SND_MESSENGER_CRY], "messaggero_grido", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_MESSENGER_CRY].duck = 0.75f;
  lay(W_SAW).env(0.05f, 0.5f, 0.4f, 2).hz(900.0f, 600.0f, 0.9f).bp(1800.0f, 1400.0f, 2.0f).vib(7.0f, 8.0f).gain(1.0f);
  lay(W_NOISE).env(0.05f, 0.5f, 0.4f, 2).bp(2500.0f, 2500.0f, 1.0f).gain(0.4f);

  // PLACEHOLDER: the messenger dives, a falling whistle of air
  defsnd(S[SND_MESSENGER_DIVE], "messaggero_picchiata", -10.0f, PR_HIGH, 1, 0.03f, 0.2f);
  lay(W_NOISE).env(0.05f, 0.5f, 0.3f, 2).bp(3000.0f, 700.0f, 1.2f, 0.8f).gain(1.2f);
  lay(W_SINE).env(0.05f, 0.5f, 0.3f, 2).hz(1200.0f, 300.0f, 0.8f).gain(0.4f);

  // PLACEHOLDER: the feathers fly, a fan of blades whistling
  defsnd(S[SND_FEATHERS], "piume", -12.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_NOISE).env(0.005f, 0.1f, 0.2f, 2).bp(4500.0f, 2500.0f, 1.5f, 0.3f).gain(0.9f);
  lay(W_TRI).env(0.005f, 0.05f, 0.15f, 2).hz(1800.0f, 1200.0f, 0.2f, P_OUT).gain(0.3f);

  // PLACEHOLDER: Lesto's burst of drops, quick liquid pips
  defsnd(S[SND_LESTO_SHOT], "lesto_gocce", -15.0f, PR_MID, 3, 0.06f, 0.1f);
  lay(W_SINE).env(0.002f, 0.01f, 0.05f, 2).hz(1300.0f, 700.0f, 0.05f, P_OUT).gain(0.6f);
  lay(W_SINE).at(0.05f).env(0.002f, 0.01f, 0.05f, 2).hz(1400.0f, 750.0f, 0.05f, P_OUT).gain(0.5f);

  // PLACEHOLDER: Lesto's dash, a quick silvery whoosh
  defsnd(S[SND_LESTO_DASH], "lesto_scatto", -12.0f, PR_HIGH, 1, 0.04f, 0.15f);
  lay(W_NOISE).env(0.01f, 0.08f, 0.2f, 2).bp(1500.0f, 5000.0f, 1.0f, 0.25f).gain(1.0f);
  lay(W_SINE).env(0.01f, 0.05f, 0.2f, 2).hz(500.0f, 1500.0f, 0.25f, P_IN).gain(0.4f);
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

static void song_rupi(SongSrc& s) {
  song_placeholder(s, "rupi", 100.0f, 7, M_MIX, 0.8f,
                   "G | G | F | C | G | Am | F | D | G |",
                   "r:16 | D5:4 G5:4 B5:8 | C6:4 A5:4 F5:8 | E5:4 G5:4 C6:8 | B5:4 G5:4 D5:8 | C5:4 E5:4 A5:8 |"
                   "A5:4 F5:4 C5:8 | D5:4 F#5:4 A5:8 | G5:8 D5:8 |");
}

static void song_terminatore(SongSrc& s) {
  song_placeholder(s, "terminatore", 88.0f, 11, M_MIN, 0.8f,
                   "Bm | Bm | G | A | Bm | Em | G | A | F# |",
                   "r:16 | B4:4 D5:4 F#5:8 | G5:4 F#5:4 D5:8 | E5:4 C#5:4 A4:8 | B4:4 D5:4 F#5:4 D5:4 | E5:4 G5:4 B5:8 |"
                   "B5:4 G5:4 D5:8 | C#5:4 E5:4 A5:8 | A#4:4 C#5:4 F#5:8 |");
}

static void song_cavita(SongSrc& s) {
  song_placeholder(s, "cavita", 96.0f, 5, M_MAJ, 0.8f,
                   "F | F | G | F | Am | G | C | Dm | F |",
                   "r:16 | C5:4 F5:4 A5:8 | B5:4 A5:4 G5:8 | A5:4 F5:4 C5:8 | E5:4 A5:4 C6:8 | B5:4 G5:4 D5:8 |"
                   "E5:4 G5:4 C6:8 | D5:4 F5:4 A5:8 | F5:8 C5:8 |");
}

static void song_caloris(SongSrc& s) {
  song_placeholder(s, "caloris", 144.0f, 4, M_PHR, 0.8f,
                   "Em | Em | F | Em | Dm | F | G | F | Em |",
                   "r:16 | E5:2 E5:2 G5:2 B5:2 E6:8 | F6:4 E6:4 C6:8 | B5:4 G5:4 E5:8 | D5:2 F5:2 A5:4 D6:8 |"
                   "C6:4 A5:4 F5:8 | G5:4 B5:4 D6:8 | C6:4 A5:4 F5:8 | E5:8 B4:8 |");
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
// PLACEHOLDER: M4 writes it again with its own sounds (make test-audio prints the table).
static const CalEntry CAL[] = {
  { "sole_arriva",         0x002B793Fu, 1.224421f,    0 },
  { "sole_vampata",        0x8666D700u, 0.7305076f,   0 },
  { "lucertola_lingua",    0x38298CD2u, 0.8918415f,   0 },
  { "lucertola_corsa",     0xD847F6F4u, 0.2393779f,   0 },
  { "cristallo_carica",    0x05290644u, 0.7994064f,   0 },
  { "cristallo_raggio",    0xDCD7B10Au, 0.8542867f,   0 },
  { "scintilla_rimbalzo",  0xC12BF356u, 0.5999851f,   0 },
  { "scintilla_scossa",    0xAE455813u, 0.7709566f,   0 },
  { "pugno_lancio",        0x192C22FBu, 1.153904f,    0 },
  { "pugno_ritorno",       0xD0C68780u, 0.6634591f,   0 },
  { "golem_ferro_passo",   0xFF90FE4Fu, 0.999583f,    0 },
  { "ferro_fuso",          0x1A95FFF3u, 1.095322f,    0 },
  { "messaggero_grido",    0x907CDCEEu, 0.9019544f,   0 },
  { "messaggero_picchiata", 0x193D5212u, 1.141754f,    0 },
  { "piume",               0x183FD6D4u, 0.8057972f,   0 },
  { "lesto_gocce",         0xB15A3978u, 0.5999994f,   0 },
  { "lesto_scatto",        0x96FD8A13u, 1.08545f,     0 },
};

void sounds_mercurio(SoundFile& f) {
  f.name = "sounds/mercurio.cpp";
  define_sounds(f.snd);
  f.song[MUS_RUPI] = song_rupi;
  f.song[MUS_TERMINATORE] = song_terminatore;
  f.song[MUS_CAVITA] = song_cavita;
  f.song[MUS_CALORIS] = song_caloris;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

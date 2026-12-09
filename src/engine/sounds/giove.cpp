// Jupiter (0.11): the sounds of the gusts and of the updrafts, of its monsters (storm rams, lightning eels, wind jellyfish,
// cloud whales), of the mini-bosses and of the Great Red Spot, and Nembo's; the tunes of its maps (Le Fasce, Le Aurore,
// L'Ovale Bianco) and of the arena of the Great Red Spot. The ids are in audio.h (block of Jupiter), the instruments in
// audio_int.h. The fall into the void of the clouds plays the Moon's SND_CREVASSE.
//
// PLACEHOLDER (slice G4, see docs/pianeti/giove.md): every sound and every tune here is a simple stand-in, so that the
// game has something to play. G4 replaces them all, with the same ids and the same names, and writes the CAL table
// again (make test-audio prints it).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // PLACEHOLDER: a gust is coming (the 2 s of the warning, with "ARRIVA UNA RAFFICA!"): a rising howl of wind
  defsnd(S[SND_GUST_RISE], "raffica_arriva", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_GUST_RISE].duck = 0.8f;
  lay(W_NOISE).env(0.8f, 0.4f, 0.6f, 2).bp(500.0f, 1800.0f, 1.2f, 1.6f).gain(1.0f);
  lay(W_SINE).env(0.8f, 0.4f, 0.6f, 2).hz(180.0f, 360.0f, 1.6f, P_IN).vib(4.0f, 6.0f).gain(0.3f);

  // PLACEHOLDER: the wind blows, a hiss that stays on while it lasts (asked again and again: one voice that keeps going)
  defsnd(S[SND_GUST_BLOW], "raffica_vento", -15.0f, PR_LOW, 1, 0.05f, 0.0f);
  S[SND_GUST_BLOW].flags = SF_LOOP; S[SND_GUST_BLOW].keep = 0.6f;
  lay(W_NOISE).env(0.2f, 0.0f, 0.4f, 2).sus(0.7f, 0.4f).bp(900.0f, 900.0f, 0.8f).gain(0.8f);
  lay(W_NOISE).env(0.2f, 0.0f, 0.4f, 2).sus(0.7f, 0.4f).bp(2400.0f, 2400.0f, 1.2f).gain(0.3f);

  // PLACEHOLDER: an updraft launches a hero, a soft whoosh going up
  defsnd(S[SND_UPDRAFT], "corrente", -12.0f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_NOISE).env(0.02f, 0.2f, 0.3f, 2).bp(600.0f, 2600.0f, 1.0f, 0.5f).gain(0.9f);
  lay(W_SINE).env(0.02f, 0.2f, 0.3f, 2).hz(300.0f, 900.0f, 0.5f, P_IN).gain(0.4f);

  // PLACEHOLDER: the ram paws the ground (its lane marked), two dull scrapes
  defsnd(S[SND_RAM_PAW], "ariete_zoccolo", -15.0f, PR_MID, 2, 0.06f, 0.15f);
  lay(W_NOISE).env(0.003f, 0.03f, 0.08f, 2).bp(700.0f, 500.0f, 1.5f).gain(0.7f);
  lay(W_NOISE).at(0.18f).env(0.003f, 0.03f, 0.08f, 2).bp(700.0f, 500.0f, 1.5f).gain(0.6f);

  // PLACEHOLDER: the ram's charge, a thundering rush
  defsnd(S[SND_RAM_CHARGE], "ariete_carica", -11.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_SINE).env(0.01f, 0.1f, 0.3f, 2).hz(90.0f, 60.0f, 0.4f, P_OUT).gain(0.8f);
  lay(W_NOISE).env(0.01f, 0.15f, 0.3f, 2).bp(400.0f, 900.0f, 1.0f, 0.4f).gain(0.7f);

  // PLACEHOLDER: an eel rises out of the clouds, a bubbling crackle
  defsnd(S[SND_EEL_RISE], "anguilla_esce", -14.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.01f, 0.1f, 0.15f, 2).bp(1200.0f, 2600.0f, 1.5f, 0.25f).gain(0.7f);
  lay(W_SINE).env(0.01f, 0.08f, 0.1f, 2).hz(400.0f, 800.0f, 0.2f, P_IN).gain(0.3f);

  // PLACEHOLDER: the eel's bolt, a sharp electric crack
  defsnd(S[SND_EEL_BOLT], "anguilla_fulmine", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_SAW).env(0.002f, 0.04f, 0.2f, 2).hz(1600.0f, 300.0f, 0.2f, P_OUT).bp(2200.0f, 1000.0f, 1.5f).gain(0.8f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.2f, 2).bp(4500.0f, 2000.0f, 1.2f).gain(0.6f);

  // PLACEHOLDER: a jellyfish stings, a little fizz
  defsnd(S[SND_JELLY_STING], "medusa_puntura", -14.0f, PR_MID, 2, 0.06f, 0.1f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.1f, 2).bp(3200.0f, 2000.0f, 1.5f).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.02f, 0.06f, 2).hz(1100.0f, 900.0f).gain(0.2f);

  // PLACEHOLDER: the whale blows, a deep gust of air
  defsnd(S[SND_WHALE_BLOW], "balena_soffio", -10.0f, PR_HIGH, 1, 0.04f, 0.3f);
  lay(W_NOISE).env(0.05f, 0.3f, 0.4f, 2).bp(300.0f, 1200.0f, 1.0f, 0.5f).gain(1.0f);
  lay(W_SINE).env(0.05f, 0.3f, 0.4f, 2).hz(70.0f, 50.0f, 0.6f).gain(0.6f);

  // PLACEHOLDER: the whale dives into the clouds, a long falling moan
  defsnd(S[SND_WHALE_DIVE], "balena_tuffo", -11.0f, PR_MID, 1, 0.04f, 0.3f);
  lay(W_SINE).env(0.1f, 0.5f, 0.4f, 2).hz(220.0f, 90.0f, 0.9f).vib(3.0f, 4.0f).gain(0.6f);
  lay(W_NOISE).env(0.1f, 0.4f, 0.4f, 2).bp(800.0f, 300.0f, 1.0f, 0.8f).gain(0.5f);

  // PLACEHOLDER: the thunder of the boss's lightning, a crack and a rumble
  defsnd(S[SND_THUNDER], "tuono", -8.0f, PR_TOP, 2, 0.03f, 0.3f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.2f, 2).bp(3000.0f, 1500.0f, 1.0f).gain(0.9f);
  lay(W_NOISE).at(0.05f).env(0.05f, 0.5f, 0.6f, 2).lp(400.0f, 150.0f).gain(1.0f);

  // PLACEHOLDER: a block of ice lands and shatters
  defsnd(S[SND_ICE_DEBRIS], "ghiaccio", -12.0f, PR_MID, 2, 0.05f, 0.12f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.2f, 2).bp(5000.0f, 3000.0f, 1.5f).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.02f, 0.12f, 2).hz(2400.0f, 1800.0f).gain(0.3f);

  // PLACEHOLDER: the Great Red Spot roars, a huge low howl
  defsnd(S[SND_SPOT_ROAR], "macchia_ruggito", -7.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_SPOT_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.1f, 0.6f, 0.6f, 2).hz(70.0f, 50.0f, 1.2f).lp(600.0f, 300.0f).vib(4.0f, 5.0f).gain(0.9f);
  lay(W_NOISE).env(0.1f, 0.6f, 0.6f, 2).bp(500.0f, 300.0f, 1.0f).gain(0.6f);

  // PLACEHOLDER: the eye of the Spot opens, a rising swell
  defsnd(S[SND_SPOT_EYE], "macchia_occhio", -11.0f, PR_HIGH, 1, 0.03f, 0.3f);
  lay(W_SINE).env(0.3f, 0.3f, 0.4f, 2).hz(200.0f, 500.0f, 0.6f, P_IN).gain(0.6f);
  lay(W_TRI).env(0.3f, 0.3f, 0.4f, 2).hz(300.0f, 750.0f, 0.6f, P_IN).gain(0.3f);

  // PLACEHOLDER: Nembo's lightning, a quick crackling zap
  defsnd(S[SND_NEMBO_SHOT], "nembo_fulmine", -13.0f, PR_MID, 3, 0.05f, 0.1f);
  lay(W_SAW).env(0.002f, 0.03f, 0.1f, 2).hz(1800.0f, 600.0f, 0.1f, P_OUT).bp(2500.0f, 1500.0f, 1.5f).gain(0.6f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.1f, 2).bp(4000.0f, 2500.0f, 1.2f).gain(0.5f);

  // PLACEHOLDER: Nembo's rain of lightning, a roll of thunder
  defsnd(S[SND_NEMBO_RAIN], "nembo_pioggia", -11.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.01f, 0.3f, 0.5f, 2).lp(900.0f, 300.0f).gain(1.0f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.2f, 2).bp(3500.0f, 2000.0f, 1.0f).gain(0.6f);
}

// --- the tunes ---------------------------------------------------------------------------------------
// PLACEHOLDER: all four the same (soft lead, warm pad, glass arpeggio, soft bass, light drums): one bar of intro, then
// eight bars in a loop (from bar 2).

static void song_placeholder(SongSrc& s, const char* name) {
  src_defaults(s);
  s.name = name; s.bpm = 96.0f; s.swing = 0.5f; s.loop = 1; s.key = 2; s.mode = M_DOR; s.gain = 0.66f;
  s.chords = "Dm | Dm | C | G | Dm | F | C | G | A |";
  s.lead = "r:16 | D5:4 F5:4 A5:8 | G5:4 E5:4 C5:8 | B4:4 D5:4 G5:8 | A5:4 F5:4 D5:8 | C5:4 F5:4 A5:8 |"
           "G5:4 E5:4 C5:8 | D5:4 G5:4 B5:8 | A5:8 E5:8 |";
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

static void song_fasce(SongSrc& s) { song_placeholder(s, "fasce"); }
static void song_aurore(SongSrc& s) { song_placeholder(s, "aurore"); }
static void song_ovale(SongSrc& s) { song_placeholder(s, "ovale"); }
static void song_macchia(SongSrc& s) { song_placeholder(s, "macchia"); }

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
// The placeholders' table: G4 writes it again with its own sounds (make test-audio prints it in build/wav/taratura.txt).
static const CalEntry CAL[] = {
  { "raffica_arriva",      0xEC43ED55u, 0.7481962f,   0 },
  { "raffica_vento",       0x11D0A8DAu, 0.4248499f,   0 },
  { "corrente",            0x11FF7CC1u, 0.7898104f,   0 },
  { "ariete_zoccolo",      0x9041A927u, 0.2608372f,   0 },
  { "ariete_carica",       0xD33F3B03u, 0.9689415f,   0 },
  { "anguilla_esce",       0x6D8A9200u, 0.5559379f,   0 },
  { "anguilla_fulmine",    0x03C0AAD8u, 0.9122162f,   0 },
  { "medusa_puntura",      0x1D1B1C71u, 0.6330606f,   0 },
  { "balena_soffio",       0x5A267997u, 0.9493653f,   0 },
  { "balena_tuffo",        0x6F73D923u, 0.7661939f,   0 },
  { "tuono",               0xCBC0755Cu, 0.7106191f,   0 },
  { "ghiaccio",            0x7282B6C9u, 0.8141952f,   0 },
  { "macchia_ruggito",     0xB9EC08E0u, 1.018982f,    0 },
  { "macchia_occhio",      0xE25C4DEFu, 0.8201557f,   0 },
  { "nembo_fulmine",       0x098D9812u, 0.7138985f,   0 },
  { "nembo_pioggia",       0xD038F8B9u, 0.6480398f,   0 },
};

void sounds_giove(SoundFile& f) {
  f.name = "sounds/giove.cpp";
  define_sounds(f.snd);
  f.song[MUS_FASCE] = song_fasce;
  f.song[MUS_AURORE] = song_aurore;
  f.song[MUS_OVALE] = song_ovale;
  f.song[MUS_MACCHIA] = song_macchia;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

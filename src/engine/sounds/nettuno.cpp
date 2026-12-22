// Neptune (0.14): the sounds of its sea (the tide that turns, the splashes), of its monsters (current sharks, lantern fish, piranhas, armoured
// crabs, tentacles), of the mini-bosses and of the Kraken, and Marea's; the tunes of its maps (Il Mare di Diamanti, Tritone, La Macchia
// Scura) and of the arena of the Kraken (L'Abisso). The ids are in audio.h (block of Neptune), the instruments in audio_int.h.
#include "engine/audio_int.h"
#include <string.h>

// Neptune is under the water: everything has a bubble in it, tones that rise a little as they end, soft edges, long low tails. The sharks
// snap, the lanterns hum like glass, the piranhas chatter, the crabs rattle, the Kraken speaks from the bottom. Frequent ones short and a
// little different every time; what warns (a shark that dives, a lamp that lights up, a tentacle that stirs) is clear and comes before the
// blow. Bodies above 200 Hz for the little speaker, weight below.
static void define_sounds(SDef* S) {
  // the tide turns: the water draws back, then a long wave comes the other way
  defsnd(S[SND_TIDE], "marea_gira", -10.0f, PR_TOP, 1, 0.03f, 0.3f);
  lay(W_NOISE).env(0.5f, 0.2f, 0.3f, 2).bp(1600.0f, 420.0f, 1.0f, 0.9f).gain(0.9f);
  lay(W_NOISE).at(0.8f).env(0.4f, 0.4f, 0.7f, 2).bp(400.0f, 1500.0f, 1.0f, 1.2f).gain(1.0f);
  lay(W_SINE).at(0.2f).env(0.1f, 0.4f, 0.4f, 2).hz(220.0f, 147.0f, 0.8f, P_OUT).gain(0.35f);
  lay(W_SINE).at(0.95f).env(0.1f, 0.4f, 0.5f, 2).hz(147.0f, 220.0f, 0.7f).gain(0.35f);

  // something heavy goes into the water
  defsnd(S[SND_PLUNGE], "tonfo_acqua", -12.0f, PR_MID, 3, 0.07f, 0.15f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.22f, 2).bp(1300.0f, 500.0f, 0.8f, 0.2f).gain(1.1f);
  lay(W_SINE).env(0.002f, 0.04f, 0.14f, 2).hz(180.0f, 90.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_SINE).at(0.09f).env(0.004f, 0.03f, 0.08f, 2).hz(420.0f, 760.0f, 0.1f).gain(0.3f);
  lay(W_SINE).at(0.16f).env(0.004f, 0.02f, 0.07f, 2).hz(560.0f, 980.0f, 0.08f).gain(0.22f);

  // a shark dives (the circle of its leap marked): two low notes, close together, and the sand
  defsnd(S[SND_SHARK], "squalo_tuffo", -12.5f, PR_MID, 2, 0.05f, 0.12f);
  lay(W_TRI).env(0.01f, 0.09f, 0.08f, 2).hz(164.0f).bp(600.0f, 500.0f, 0.8f, 0.1f).gain(1.0f);
  lay(W_TRI).at(0.18f).env(0.01f, 0.13f, 0.12f, 2).hz(174.0f).bp(700.0f, 500.0f, 0.8f, 0.15f).gain(1.1f);
  lay(W_NOISE).at(0.05f).env(0.05f, 0.18f, 0.16f, 2).bp(800.0f, 1500.0f, 1.2f, 0.4f).gain(0.45f);

  // the bite: jaws that snap, the splash of the landing
  defsnd(S[SND_BITE], "squalo_morso", -10.0f, PR_HIGH, 2, 0.05f, 0.12f);
  lay(W_NOISE).env(0.001f, 0.008f, 0.04f, 2).bp(2600.0f, 1500.0f, 1.2f).gain(1.2f);
  lay(W_NOISE).at(0.03f).env(0.001f, 0.012f, 0.06f, 2).bp(1700.0f, 900.0f, 1.0f).gain(1.0f);
  lay(W_SINE).at(0.02f).env(0.001f, 0.04f, 0.2f, 2).hz(160.0f, 60.0f, 0.14f, P_OUT).gain(0.9f);
  lay(W_NOISE).at(0.05f).env(0.01f, 0.06f, 0.2f, 2).bp(900.0f, 450.0f, 0.8f, 0.2f).gain(0.6f);

  // the lamp lights up: a glass hum that climbs
  defsnd(S[SND_LAMP], "lanterna_accesa", -14.0f, PR_MID, 2, 0.05f, 0.12f);
  lay(W_SINE).env(0.12f, 0.16f, 0.2f, 2).hz(523.0f, 784.0f, 0.3f).vib(9.0f, 0.4f).gain(0.6f);
  lay(W_SINE).env(0.12f, 0.16f, 0.2f, 2).hz(1046.0f, 1572.0f, 0.3f).vib(9.0f, 0.4f).gain(0.25f);
  lay(W_GRAIN).at(0.1f).hz(1800.0f, 3600.0f).grain(60.0f, 0.008f).env(0.04f, 0.14f, 0.16f, 2).gain(0.18f);

  // a light leaves: a soft plop upwards
  defsnd(S[SND_LUME], "lume_lancio", -15.5f, PR_LOW, 3, 0.08f, 0.1f);
  lay(W_SINE).env(0.003f, 0.03f, 0.1f, 2).hz(380.0f, 720.0f, 0.12f, P_OUT).gain(0.7f);
  lay(W_SINE).at(0.05f).env(0.004f, 0.04f, 0.14f, 2).hz(1175.0f).gain(0.2f);

  // it bursts: a snap of light, water falling
  defsnd(S[SND_LUME_BURST], "lume_scoppio", -11.5f, PR_MID, 3, 0.06f, 0.12f);
  lay(W_NOISE).env(0.001f, 0.02f, 0.14f, 2).bp(2200.0f, 800.0f, 0.9f, 0.14f).gain(1.1f);
  lay(W_SINE).env(0.001f, 0.03f, 0.16f, 2).hz(320.0f, 130.0f, 0.12f, P_OUT).gain(0.8f);
  lay(W_SINE).at(0.02f).env(0.002f, 0.04f, 0.2f, 2).hz(1568.0f, 1175.0f, 0.2f).gain(0.2f);

  // the lamp goes out and it darts away
  defsnd(S[SND_LAMP_OUT], "lanterna_spenta", -14.5f, PR_MID, 2, 0.05f, 0.12f);
  lay(W_SINE).env(0.004f, 0.06f, 0.1f, 2).hz(784.0f, 330.0f, 0.14f, P_IN).gain(0.5f);
  lay(W_NOISE).at(0.06f).env(0.03f, 0.08f, 0.18f, 2).bp(700.0f, 1700.0f, 1.3f, 0.25f).gain(0.8f);

  // the school goes: a chatter of little teeth
  defsnd(S[SND_PIRANHA], "piranha_branco", -13.0f, PR_MID, 2, 0.07f, 0.15f);
  lay(W_CRACK).hz(38.0f, 60.0f).env(0.02f, 0.3f, 0.2f, 2).bp(2600.0f, 3400.0f, 1.6f, 0.4f).gain(1.0f);
  lay(W_NOISE).env(0.05f, 0.25f, 0.25f, 2).bp(900.0f, 1700.0f, 1.2f, 0.45f).gain(0.6f);

  // a crab gets ready (a circle or a lane marked): the rattle of its shell
  defsnd(S[SND_CRAB], "granchio_verso", -13.0f, PR_MID, 2, 0.06f, 0.15f);
  lay(W_CRACK).hz(20.0f, 34.0f).env(0.02f, 0.3f, 0.12f, 2).bp(1100.0f, 1700.0f, 2.0f, 0.4f).gain(1.2f);
  lay(W_NOISE).at(0.1f).env(0.002f, 0.02f, 0.06f, 2).bp(1500.0f, 1100.0f, 2.0f).gain(0.8f);
  lay(W_NOISE).at(0.22f).env(0.002f, 0.02f, 0.06f, 2).bp(1800.0f, 1300.0f, 2.0f).gain(0.9f);

  // the claw comes down into the sand
  defsnd(S[SND_CLAW], "granchio_chela", -9.0f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_SINE).env(0.001f, 0.05f, 0.28f, 2).hz(135.0f, 46.0f, 0.18f, P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.001f, 0.04f, 0.2f, 2).bp(620.0f, 320.0f, 0.9f, 0.2f).gain(1.2f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.05f, 2).bp(2400.0f, 1500.0f, 1.2f).gain(0.9f);

  // the armour of the emperor breaks: plates that crack and fall
  defsnd(S[SND_SHELL], "corazza_rotta", -7.5f, PR_TOP, 1, 0.03f, 0.25f);
  S[SND_SHELL].duck = 0.8f;
  lay(W_NOISE).env(0.001f, 0.04f, 0.24f, 2).bp(1400.0f, 600.0f, 0.9f, 0.24f).gain(1.3f);
  lay(W_CRACK).at(0.04f).hz(90.0f, 16.0f).env(0.005f, 0.25f, 0.5f, 2).bp(1900.0f, 900.0f, 1.3f, 0.7f).gain(1.1f);
  lay(W_SINE).env(0.001f, 0.05f, 0.35f, 2).hz(150.0f, 50.0f, 0.2f, P_OUT).gain(0.9f);
  lay(W_NOISE).at(0.3f).env(0.001f, 0.02f, 0.1f, 2).bp(1000.0f, 700.0f, 1.6f).gain(0.6f);
  lay(W_NOISE).at(0.46f).env(0.001f, 0.02f, 0.1f, 2).bp(800.0f, 560.0f, 1.6f).gain(0.45f);

  // a tentacle stirs (its blow marked): wet leather that winds up
  defsnd(S[SND_TENTACLE], "tentacolo_verso", -12.0f, PR_MID, 2, 0.05f, 0.15f);
  lay(W_NOISE).env(0.1f, 0.3f, 0.16f, 2).bp(380.0f, 900.0f, 2.4f, 0.5f).gain(1.2f);
  lay(W_SAW).env(0.06f, 0.3f, 0.16f, 2).hz(82.0f, 140.0f, 0.5f, P_IN).vib(13.0f, 1.2f).bp(560.0f, 900.0f, 1.4f, 0.5f).gain(0.6f);

  // the lash: the whip, the blow on the wet sand
  defsnd(S[SND_LASH], "tentacolo_colpo", -8.5f, PR_HIGH, 2, 0.05f, 0.2f);
  lay(W_NOISE).env(0.03f, 0.02f, 0.05f, 1).bp(700.0f, 3000.0f, 1.4f, 0.06f).gain(0.9f);
  lay(W_NOISE).at(0.06f).env(0.001f, 0.03f, 0.18f, 2).bp(900.0f, 380.0f, 0.8f, 0.18f).gain(1.3f);
  lay(W_SINE).at(0.06f).env(0.001f, 0.05f, 0.26f, 2).hz(150.0f, 48.0f, 0.18f, P_OUT).gain(1.0f);

  // a hero taken: suckers, a pull upwards
  defsnd(S[SND_GRAB], "tentacolo_presa", -9.0f, PR_TOP, 1, 0.04f, 0.15f);
  lay(W_NOISE).env(0.001f, 0.02f, 0.06f, 2).bp(700.0f, 1300.0f, 2.4f, 0.06f).gain(1.2f);
  lay(W_NOISE).at(0.09f).env(0.001f, 0.02f, 0.06f, 2).bp(850.0f, 1500.0f, 2.4f, 0.06f).gain(1.1f);
  lay(W_SINE).at(0.12f).env(0.02f, 0.16f, 0.16f, 2).hz(196.0f, 392.0f, 0.3f).gain(0.6f);

  // the Kraken under the water: the bottom of the sea that moans
  defsnd(S[SND_KRAKEN], "kraken_abisso", -8.0f, PR_TOP, 1, 0.03f, 0.35f);
  lay(W_SAW).env(0.25f, 0.6f, 0.6f, 2).hz(73.0f, 58.0f, 1.2f).vib(4.0f, 1.0f).lp(620.0f, 300.0f, 1.2f, 1.2f).gain(1.0f);
  lay(W_SAW).env(0.25f, 0.6f, 0.6f, 2).hz(110.0f, 87.0f, 1.2f).vib(3.4f, 1.0f).bp(520.0f, 340.0f, 1.0f, 1.2f).gain(0.8f);
  lay(W_NOISE).env(0.2f, 0.5f, 0.6f, 2).bp(360.0f, 700.0f, 1.2f, 1.2f).gain(0.6f);

  // its roar on the surface
  defsnd(S[SND_KRAKEN_ROAR], "kraken_ruggito", -6.5f, PR_TOP, 1, 0.03f, 0.4f);
  S[SND_KRAKEN_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.08f, 0.8f, 0.6f, 2).hz(98.0f, 62.0f, 1.3f).vib(15.0f, 2.4f).bp(560.0f, 380.0f, 0.9f, 1.2f).gain(1.2f);
  lay(W_SAW).env(0.08f, 0.8f, 0.6f, 2).hz(147.0f, 93.0f, 1.3f).vib(12.0f, 2.2f).bp(1000.0f, 620.0f, 1.1f, 1.2f).gain(0.7f);
  lay(W_NOISE).env(0.06f, 0.8f, 0.6f, 2).bp(900.0f, 420.0f, 0.8f, 1.2f).gain(0.9f);
  lay(W_NOISE).at(0.4f).env(0.3f, 0.4f, 0.7f, 2).bp(1500.0f, 600.0f, 0.8f, 1.0f).gain(0.6f);

  // it spits: a wet cough
  defsnd(S[SND_INK_SPIT], "inchiostro_sputo", -11.0f, PR_MID, 1, 0.05f, 0.15f);
  lay(W_NOISE).env(0.02f, 0.06f, 0.12f, 2).bp(420.0f, 1100.0f, 1.4f, 0.12f).gain(1.2f);
  lay(W_SINE).env(0.01f, 0.05f, 0.1f, 2).hz(150.0f, 260.0f, 0.1f).gain(0.6f);

  // the ink lands: a thick splat
  defsnd(S[SND_INK], "inchiostro_cade", -12.5f, PR_MID, 3, 0.07f, 0.12f);
  lay(W_NOISE).env(0.001f, 0.04f, 0.18f, 2).bp(700.0f, 320.0f, 0.9f, 0.16f).gain(1.2f);
  lay(W_SINE).env(0.002f, 0.03f, 0.12f, 2).hz(210.0f, 110.0f, 0.1f, P_OUT).gain(0.6f);

  // Marea's bubbles: three soft plops
  defsnd(S[SND_BUBBLE], "marea_bolle", -15.0f, PR_MID, 3, 0.07f, 0.08f);
  lay(W_SINE).env(0.003f, 0.02f, 0.06f, 2).hz(440.0f, 720.0f, 0.07f).gain(0.7f);
  lay(W_SINE).at(0.045f).env(0.003f, 0.02f, 0.06f, 2).hz(520.0f, 860.0f, 0.07f).gain(0.6f);
  lay(W_SINE).at(0.09f).env(0.003f, 0.02f, 0.07f, 2).hz(620.0f, 1040.0f, 0.07f).gain(0.5f);

  // a bubble heals a team mate: a pop and two notes
  defsnd(S[SND_BUBBLE_POP], "bolla_cura", -14.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.001f, 0.006f, 0.03f, 2).bp(2400.0f, 1700.0f, 1.4f).gain(0.8f);
  lay(W_SINE).at(0.02f).env(0.004f, 0.06f, 0.18f, 2).hz(880.0f).gain(0.4f);
  lay(W_SINE).at(0.1f).env(0.004f, 0.06f, 0.24f, 2).hz(1319.0f).gain(0.35f);

  // the wave: it rises and breaks, a bright chord in it
  defsnd(S[SND_SURGE], "marea_onda", -9.0f, PR_HIGH, 2, 0.04f, 0.25f);
  lay(W_NOISE).env(0.08f, 0.2f, 0.55f, 2).bp(600.0f, 1900.0f, 0.8f, 0.4f).gain(1.1f);
  lay(W_NOISE).at(0.2f).env(0.06f, 0.15f, 0.5f, 2).bp(1500.0f, 500.0f, 0.8f, 0.5f).gain(0.8f);
  lay(W_SINE).at(0.05f).env(0.02f, 0.2f, 0.4f, 2).hz(523.0f).gain(0.22f);
  lay(W_SINE).at(0.1f).env(0.02f, 0.2f, 0.4f, 2).hz(659.0f).gain(0.2f);
  lay(W_SINE).at(0.15f).env(0.02f, 0.2f, 0.5f, 2).hz(988.0f).gain(0.2f);
}

// --- the tunes ---------------------------------------------------------------------------------------------------------------

static void song_diamanti(SongSrc& s) {
  // A major, 104 BPM: the sea of diamonds: light coming down through the water, gems that ring. A lazy swing like a wave, glass and
  // marimba twinkling, the soft lead rides up and lets itself fall; B in F sharp minor looks down into the blue. 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "diamanti"; s.bpm = 104.0f; s.swing = 0.57f; s.loop = 4; s.key = 9; s.mode = M_MAJ; s.gain = 0.78f;
  s.chords =
    "A | A | D | E |"
    "A | F#m | D | E | A | C#m | D | E |"
    "F#m | D | A | E | F#m | D | Bm | E |"
    "A | F#m | D | E | A | C#m | D | E |";
  s.lead =
    "r:16 | r:16 | r:8 A5:4 B5:4 | G#5:6 B5:2 E6:8 |"
    "C#6:6 B5:2 A5:4 E5:4 | F#5:4 A5:4 C#6:8 | D6:6 C#6:2 B5:4 A5:4 | B5:4 G#5:4 E5:8 |"
    "C#6:4 E6:4 A6:6 G#6:2 | G#6:4 E6:4 C#6:8 | F#6:6 E6:2 D6:4 A5:4 | B5:4 E6:4 G#5:8 |"
    "A5:6 C#6:2 F#6:8 | F#6:4 E6:4 D6:8 | C#6:6 E6:2 A5:8 | B5:4 G#5:4 E5:8 |"
    "F#5:4 A5:4 C#6:8 | D6:4 F#6:4 A5:8 | B5:6 D6:2 F#6:4 D6:4 | E6:8 G#5:4 B5:4 |"
    "C#6:6 B5:2 A5:4 E5:4 | F#5:4 A5:4 C#6:8 | D6:6 C#6:2 B5:4 A5:4 | B5:4 G#5:4 E5:8 |"
    "C#6:4 E6:4 A6:6 G#6:2 | G#6:4 E6:4 C#6:8 | F#6:6 E6:2 D6:4 A5:4 | B5:4 E6:4 D6:2 B5:2 G#5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.33f, 0.0f, 0.35f, 0.9f, 0);
  s.tc[T_LEAD].glide = 0.05f;
  s.tl2 = tcfg(I_GLASS, 0.2f, 0.12f, 0.4f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_WARM, 0.12f, -0.25f, 0.4f, 0.95f, 0);
  s.harm = ".... ........ tttttttt tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.33f, 0.0f, 0.0f, 0.75f, 33);
  s.pat[0][0] = "1-----5---1---3-";
  s.pat[0][1] = "1-------5-------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.15f, 0.35f, 1.0f, 57);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.15f, 0.3f, 0.35f, 0.85f, 69);
  s.pat[3][0] = "0--1--2-3--2--1-";
  s.pat[3][1] = "0-----2---1-----";
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_RAINSTICK, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.33f, 0.18f, 0.1f, 0.12f, 0.13f, 0.2f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..x"; s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[1][DK_KICK] = "x... ..x. x..x ...."; s.drum[1][DK_SNARE] = ".... x... ..x. x.xx"; s.drum[1][DK_HAT] = "x.x. x.x. x.x. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x... ..x. x..x ...."; s.drum[3][DK_SNARE] = ".... x... ..x. x.xx"; s.drum[3][DK_HAT] = "x.x. x.x. x.xx x.xx";
  s.drum[3][DK_TOM] = ".... .... ..3. 2.11";
  s.darr = "c.ad aaaaaaab aaaaaaab aaaaaaad";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_tritone(SongSrc& s) {
  // G minor, 112 BPM: Triton, the moon that goes round the wrong way: a crooked little march. The bass walks backwards, the fiddle turns on
  // itself, the geysers puff on the third beat; B lifts into B flat, the view from above. 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "tritone"; s.bpm = 112.0f; s.swing = 0.52f; s.loop = 4; s.key = 7; s.mode = M_MIN; s.gain = 0.78f;
  s.chords =
    "Gm | Gm | Eb | D7 |"
    "Gm | Eb | Cm | D7 | Gm | Bb | Cm | D7 |"
    "Bb | F | Gm | Eb | Bb | F | Cm | D7 |"
    "Gm | Eb | Cm | D7 | Gm | Bb | Cm | D7 |";
  s.lead =
    "r:16 | r:16 | r:8 G5:4 Bb5:4 | A5:4 F#5:4 D5:8 |"
    "D6:4 Bb5:2 G5:2 A5:4 Bb5:4 | G5:6 Bb5:2 Eb5:8 | C6:4 Eb6:2 D6:2 C6:4 G5:4 | A5:4 C6:4 F#5:8 |"
    "G5:4 Bb5:2 D6:2 G6:8 | F6:4 D6:4 Bb5:8 | Eb6:4 D6:2 C6:2 G5:4 C6:4 | D6:4 A5:4 F#5:8 |"
    "F6:6 D6:2 Bb5:8 | C6:4 A5:4 F5:8 | D6:6 Bb5:2 G5:4 D6:4 | Eb6:4 G6:4 Bb5:8 |"
    "D6:4 F6:4 Bb5:8 | A5:4 C6:4 F6:8 | Eb6:6 D6:2 C6:4 G5:4 | F#5:4 A5:4 D6:8 |"
    "D6:4 Bb5:2 G5:2 A5:4 Bb5:4 | G5:6 Bb5:2 Eb5:8 | C6:4 Eb6:2 D6:2 C6:4 G5:4 | A5:4 C6:4 F#5:8 |"
    "G5:4 Bb5:2 D6:2 G6:8 | F6:4 D6:4 Bb5:8 | Eb6:4 D6:2 C6:2 G5:4 C6:4 | D6:4 C6:2 A5:2 F#5:4 D5:4 |";
  s.tc[T_LEAD] = tcfg(I_ERHU, 0.33f, 0.0f, 0.28f, 0.85f, 0);
  s.tl2 = tcfg(I_OCARINA, 0.3f, 0.08f, 0.32f, 0.9f, 0);
  s.larr = ".... ........ xxxxxxxx ........";
  s.tc[T_HARM] = tcfg(I_WARM, 0.12f, -0.25f, 0.35f, 0.9f, 0);
  s.harm = ".... ........ tttttttt oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.65f, 31);
  s.pat[0][0] = "8---5---3---1-5-";
  s.pat[0][1] = "1-------5-------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.11f, -0.2f, 0.3f, 0.95f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.15f, 0.3f, 0.28f, 0.8f, 67);
  s.pat[3][0] = "2-1-0---2-1-0-1-";
  s.pat[3][1] = "0-1-2-1-0-1-2-3-";
  s.arr[3] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BLOCK, I_SONAJA, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.35f, 0.17f, 0.11f, 0.1f, 0.14f, 0.22f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x... .... x..x ...."; s.drum[0][DK_SNARE] = ".... x..x .... x..."; s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[0][DK_OHAT] = ".... .... x... ....";
  s.drum[1][DK_KICK] = "x... .... x..x ...."; s.drum[1][DK_SNARE] = ".... x..x ..x. x.xx"; s.drum[1][DK_HAT] = "x.xx x.xx x.x. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_HAT] = "x... x... x... x...";
  s.drum[3][DK_KICK] = "x... .... x..x ...."; s.drum[3][DK_SNARE] = ".... x..x ..x. x.xx"; s.drum[3][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[3][DK_TOM] = ".... .... ..3. 2.11";
  s.darr = "c.ad aaaaaaab aaaaaaab aaaaaaad";
  s.dly_mix = 0.25f; s.dly_fb = 0.35f;
}

static void song_macchia_scura(SongSrc& s) {
  // B minor, 84 BPM: the Dark Spot: the deepest water, plants that glow. An ocarina alone, a slow heart, glass drops in threes over the four;
  // B holds long notes while the lights come on one by one. 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "macchia_scura"; s.bpm = 84.0f; s.swing = 0.5f; s.loop = 4; s.key = 11; s.mode = M_MIN; s.gain = 0.86f;
  s.chords =
    "Bm | Bm | G | F#7 |"
    "Bm | G | D | A | Bm | G | Em | F#7 |"
    "G | A | F#m | Bm | G | D | Em | F#7 |"
    "Bm | G | D | A | Bm | G | Em | F#7 |";
  s.lead =
    "r:16 | r:16 | r:8 B5:8 | C#6:8 A#5:8 |"
    "F#5:8 D5:4 F#5:4 | B5:6 A5:2 G5:8 | F#5:4 A5:4 D6:8 | C#6:6 B5:2 A5:8 |"
    "D6:4 B5:4 F#5:8 | G5:4 B5:4 E6:6 D6:2 | B5:4 G5:4 E5:8 | F#5:4 A#5:4 C#6:8 |"
    "B5:8 D6:8 | C#6:8 E6:8 | A5:6 C#6:2 F#5:8 | D6:6 C#6:2 B5:8 |"
    "G5:4 B5:4 D6:8 | F#6:8 D6:4 A5:4 | G5:6 B5:2 E6:8 | C#6:8 F#5:4 A#5:4 |"
    "F#5:8 D5:4 F#5:4 | B5:6 A5:2 G5:8 | F#5:4 A5:4 D6:8 | C#6:6 B5:2 A5:8 |"
    "D6:4 B5:4 F#5:8 | G5:4 B5:4 E6:6 D6:2 | B5:4 G5:4 E5:8 | F#5:4 A#5:4 C#6:4 A#5:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.37f, 0.0f, 0.42f, 0.9f, 0);
  s.tc[T_LEAD].glide = 0.07f;
  s.tl2 = tcfg(I_BELL, 0.18f, 0.15f, 0.45f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.13f, -0.25f, 0.5f, 0.95f, 0);
  s.harm = "...t ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.35f, 0.0f, 0.0f, 0.7f, 35);
  s.pat[0][0] = "1-------1---5---";
  s.pat[0][1] = "1---------------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.4f, 0.95f, 47);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.3f, 0.5f, 0.95f, 71);
  s.pat[3][0] = "0--1--2--1--3---";
  s.pat[3][1] = "0-2-1-3-2-1-3-2-";
  s.arr[3] = "aaaa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BLOCK, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.34f, 0.11f, 0.08f, 0.14f, 0.13f, 0.2f, 0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x.x. .... .... ...."; s.drum[0][DK_SNARE] = ".... .... x... ...."; s.drum[0][DK_HAT] = "x... x... x... x...";
  s.drum[1][DK_KICK] = "x.x. .... x.x. ...."; s.drum[1][DK_OHAT] = "x... .... .... ...."; s.drum[1][DK_HAT] = "x... x.x. x... x.x.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x.x. .... x.x. ...."; s.drum[3][DK_SNARE] = ".... .... x... ..x."; s.drum[3][DK_HAT] = "x... x... x.x. xxxx";
  s.drum[3][DK_TOM] = ".... .... 3... 2.1.";
  s.darr = "c..d aaaaaaaa bbbbbbbb aaaaaaad";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_abisso(SongSrc& s) {
  // D minor, 148 BPM: the Abyss, the last fight. The Kraken is a riff that climbs out of the pit a semitone at a time and slams back; the
  // heroes answer high over B flat and F with everything they have sung so far; the strings run like the currents. Intro (the pit), A (the
  // Kraken), B (the heroes), A' (everything). 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "abisso"; s.bpm = 148.0f; s.swing = 0.5f; s.loop = 4; s.key = 2; s.mode = M_MIN; s.gain = 0.8f;
  s.chords =
    "Dm | Eb/D | Dm | A7 |"
    "Dm | Bb | Gm | A | Dm | F | Bb | A7 |"
    "Bb | C | F | Dm | Gm | Bb | C | A7 |"
    "Dm | Bb | Gm | A | Dm | F | Bb | A7 |";
  s.lead =
    "r:16 | r:16 | !D5:4 !E5:4 !F5:4 !F#5:4 | G5:4 G#5:4 A5:8 |"
    "!D5:2 !D5:2 E5:2 F5:2 A5:4 !D5:4 | F5:2 F5:2 G5:2 A5:2 Bb5:8 | !G5:2 !G5:2 A5:2 Bb5:2 D6:4 G5:4 | E5:4 A5:4 C#5:8 |"
    "!A5:2 !A5:2 Bb5:2 A5:2 F5:4 D5:4 | C6:4 A5:2 C6:2 F6:8 | D6:4 Bb5:2 D6:2 F6:4 D6:4 | E6:2 C#6:2 A5:4 E5:8 |"
    "D6:8 F6:4 Bb5:4 | E6:6 D6:2 C6:8 | A5:6 C6:2 F6:8 | F6:4 E6:4 D6:8 |"
    "G6:6 F6:2 D6:4 Bb5:4 | D6:4 F6:4 Bb5:8 | G5:4 C6:4 E6:8 | C#6:4 E6:4 A5:8 |"
    "!D5:2 !D5:2 E5:2 F5:2 A5:4 !D5:4 | F5:2 F5:2 G5:2 A5:2 Bb5:8 | !G5:2 !G5:2 A5:2 Bb5:2 D6:4 G5:4 | E5:4 A5:4 C#5:8 |"
    "!A5:2 !A5:2 Bb5:2 A5:2 F5:4 D5:4 | C6:4 A5:2 C6:2 F6:8 | D6:4 Bb5:2 D6:2 F6:4 D6:4 | E6:2 C#6:2 A5:2 E5:2 C#5:4 E5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.42f, 0.0f, 0.2f, 0.82f, 0);
  s.tl2 = tcfg(I_BUCCINA, 0.4f, 0.05f, 0.32f, 0.9f, 0);
  s.larr = ".... ........ xxxxxxxx ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.18f, -0.2f, 0.22f, 0.85f, 0);
  s.harm = ".... ........ tttttttt oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.3f, 0.0f, 0.0f, 0.7f, 26);
  s.pat[0][0] = "1.1.5.1.1.8.5.3.";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1---5---8---5---";
  s.arr[0] = "bbaa aaaaaaaa cccccccc aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.14f, 0.25f, 0.12f, 0.5f, 62);
  s.pat[1][0] = "x..x..x...x..x..";
  s.pat[1][1] = "x.......x.......";
  s.arr[1] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.12f, -0.2f, 0.3f, 1.0f, 50);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ aaaaaaaa ........";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.12f, 0.3f, 0.12f, 0.6f, 62);
  s.pat[3][0] = "0121 0121 0121 2101";
  s.pat[3][1] = "0123 4321 0123 4543";
  s.arr[3] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_GONG_BIG };
  const float dv[ND] = { 0.45f, 0.29f, 0.08f, 0.07f, 0.15f, 0.34f, 0.18f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... x.x. x... x.x."; s.drum[0][DK_SNARE] = ".... x... .... x..x"; s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[0][DK_TOM] = "3... .... ..3. ....";
  s.drum[1][DK_KICK] = "x... x.x. x.x. x..."; s.drum[1][DK_SNARE] = ".... x... x.x. xxxx"; s.drum[1][DK_TOM] = "3... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_CLAP] = "x... .... .... ...."; s.drum[2][DK_TOM] = "3... 3... 3... 3.33";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x..."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x... x.x. x... x.x."; s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";
  s.drum[4][DK_HAT] = "..xx x.xx x.xx x.xx";
  s.darr = "ccbb eaaaaaab eddddddb eaaaaaab";
  s.dly_mix = 0.16f; s.dly_fb = 0.26f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip (make test-audio prints it in
// build/wav/taratura.txt).
static const CalEntry CAL[] = {
  { "marea_gira",          0xE3E7B7F8u, 0.7504294f,   0 },
  { "tonfo_acqua",         0xECB53E7Du, 1.106542f,    0 },
  { "squalo_tuffo",        0xDC072B85u, 0.467543f,    0 },
  { "squalo_morso",        0xD951BD8Fu, 1.308865f,    0 },
  { "lanterna_accesa",     0xE2F9896Cu, 0.9961812f,   0 },
  { "lume_lancio",         0x3554BF8Fu, 0.6999986f,   0 },
  { "lume_scoppio",        0xAA165CF5u, 1.413914f,    0 },
  { "lanterna_spenta",     0xC5462E91u, 0.5091471f,   0 },
  { "piranha_branco",      0x6EC8FF02u, 0.4739206f,   0 },
  { "granchio_verso",      0x23EBB6CFu, 0.3632145f,   0 },
  { "granchio_chela",      0xB9428439u, 1.515351f,    0 },
  { "corazza_rotta",       0xCDF2E30Du, 1.498814f,    0 },
  { "tentacolo_verso",     0x50C550B0u, 0.7325258f,   0 },
  { "tentacolo_colpo",     0xF3E48103u, 1.526569f,    0 },
  { "tentacolo_presa",     0x9100C30Cu, 0.6472382f,   0 },
  { "kraken_abisso",       0x1D07882Eu, 2.123821f,    0 },
  { "kraken_ruggito",      0x8A5CEE8Fu, 2.00415f,     0 },
  { "inchiostro_sputo",    0x6072265Cu, 0.8807122f,   0 },
  { "inchiostro_cade",     0x97C2EAE0u, 0.9975087f,   0 },
  { "marea_bolle",         0x6C8F7D48u, 0.8265121f,   0 },
  { "bolla_cura",          0xDF2566C9u, 0.6593255f,   0 },
  { "marea_onda",          0xD6DB333Fu, 1.162188f,    0 },
};

void sounds_nettuno(SoundFile& f) {
  f.name = "sounds/nettuno.cpp";
  define_sounds(f.snd);
  f.song[MUS_DIAMANTI] = song_diamanti;
  f.song[MUS_TRITONE] = song_tritone;
  f.song[MUS_MACCHIA_SCURA] = song_macchia_scura;
  f.song[MUS_ABISSO] = song_abisso;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

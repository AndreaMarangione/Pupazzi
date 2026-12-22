// Uranus (0.13): the sounds of the ice that closes a hero, of its monsters (frost wolves, snowballing penguins, frost bats, methane
// walruses), of the mini-bosses and of the methane yeti, and Rotolo's; the tunes of its maps (Ariel, Titania, Miranda) and of the
// arena of the yeti (La Rupe di Verona). The ids are in audio.h (block of Uranus), the instruments in audio_int.h. The fall into a
// gorge plays the Moon's SND_CREVASSE.
#include "engine/audio_int.h"
#include <string.h>

// Uranus is snow and breath: soft thuds, puffs, creaks of frozen snow, and voices: this is the planet of the animals. The wolves growl
// and howl, the penguin quacks, the walrus grunts, the yeti roars from its belly. Frequent ones short and a little different every
// time; what warns (a wolf that crouches, the walrus on its belly, the yeti that draws its breath) is clear and comes before the
// blow. Bodies above 200 Hz for the little speaker, weight below.
static void define_sounds(SDef* S) {
  // the ice closes round a hero: a rush of cold that ends in a hard clack, glass ringing
  defsnd(S[SND_ICED], "gelo_chiude", -8.5f, PR_TOP, 2, 0.03f, 0.2f);
  lay(W_NOISE).env(0.08f, 0.06f, 0.12f, 1).bp(1200.0f, 3800.0f, 1.6f, 0.2f).ccurve(P_IN).gain(0.9f);
  lay(W_CRACK).at(0.05f).hz(80.0f, 160.0f).env(0.02f, 0.12f, 0.1f, 2).bp(1800.0f, 2800.0f, 1.4f, 0.2f).gain(1.0f);
  lay(W_NOISE).at(0.2f).env(0.001f, 0.02f, 0.12f, 2).bp(900.0f, 600.0f, 1.0f).gain(1.1f);
  lay(W_SINE).at(0.2f).env(0.002f, 0.05f, 0.45f, 2).hz(1568.0f).gain(0.22f);
  lay(W_SINE).at(0.21f).env(0.002f, 0.05f, 0.4f, 2).hz(2349.0f).gain(0.14f);

  // the ice breaks and lets them go: a burst of chips, two notes up
  defsnd(S[SND_ICED_OUT], "gelo_rotto", -9.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_NOISE).env(0.001f, 0.03f, 0.2f, 2).bp(2400.0f, 1200.0f, 1.0f, 0.2f).gain(1.1f);
  lay(W_GRAIN).at(0.01f).hz(2000.0f, 5200.0f).grain(130.0f, 0.007f).env(0.003f, 0.12f, 0.35f, 2).gain(0.45f);
  lay(W_SINE).at(0.03f).env(0.004f, 0.05f, 0.16f, 2).hz(784.0f).gain(0.25f);
  lay(W_SINE).at(0.1f).env(0.004f, 0.06f, 0.2f, 2).hz(1175.0f).gain(0.25f);

  // a wolf crouches (its lane marked): a growl that climbs
  defsnd(S[SND_WOLF_CROUCH], "lupo_ringhio", -13.0f, PR_MID, 2, 0.06f, 0.12f);
  lay(W_SAW).env(0.04f, 0.3f, 0.14f, 2).hz(110.0f, 165.0f, 0.5f, P_IN).vib(26.0f, 1.8f).bp(700.0f, 1000.0f, 1.2f, 0.5f).gain(1.0f);
  lay(W_NOISE).env(0.04f, 0.3f, 0.12f, 2).bp(900.0f, 1500.0f, 1.5f, 0.5f).gain(0.5f);

  // the leap: a bark and the air
  defsnd(S[SND_WOLF_LEAP], "lupo_balzo", -11.5f, PR_HIGH, 2, 0.06f, 0.12f);
  lay(W_SAW).env(0.004f, 0.05f, 0.09f, 2).hz(330.0f, 190.0f, 0.1f, P_OUT).bp(900.0f, 600.0f, 1.0f).gain(1.0f);
  lay(W_NOISE).env(0.004f, 0.04f, 0.07f, 2).bp(1500.0f, 900.0f, 1.2f).gain(0.8f);
  lay(W_NOISE).at(0.05f).env(0.04f, 0.1f, 0.18f, 2).bp(700.0f, 1700.0f, 1.4f, 0.28f).gain(0.6f);

  // the howl: up, held, down
  defsnd(S[SND_HOWL], "lupo_ululato", -10.0f, PR_HIGH, 1, 0.04f, 0.4f);
  lay(W_TRI).env(0.1f, 0.32f, 0.35f, 2).hz(330.0f, 620.0f, 0.3f, P_OUT).vib(5.5f, 0.35f).gain(0.6f);
  lay(W_SINE).env(0.1f, 0.32f, 0.4f, 2).hz(332.0f, 624.0f, 0.3f, P_OUT).vib(5.5f, 0.35f).gain(0.4f);
  lay(W_NOISE).env(0.12f, 0.3f, 0.3f, 2).bp(620.0f, 1240.0f, 3.0f, 0.4f).gain(0.4f);

  // a penguin calls: two quacks
  defsnd(S[SND_PENGUIN], "pinguino_verso", -13.5f, PR_MID, 2, 0.08f, 0.12f);
  lay(W_SAW).env(0.005f, 0.06f, 0.05f, 2).hz(420.0f, 520.0f, 0.1f).bp(1100.0f, 1500.0f, 2.0f, 0.1f).gain(1.0f);
  lay(W_SAW).at(0.15f).env(0.005f, 0.09f, 0.08f, 2).hz(480.0f, 380.0f, 0.16f).bp(1400.0f, 1000.0f, 2.0f, 0.16f).gain(1.0f);

  // a snowball leaves: a puff and a soft whistle
  defsnd(S[SND_SNOWBALL], "palla_lancio", -15.0f, PR_LOW, 3, 0.07f, 0.08f);
  lay(W_NOISE).env(0.004f, 0.03f, 0.1f, 2).bp(800.0f, 1600.0f, 1.4f, 0.12f).gain(1.0f);
  lay(W_SINE).at(0.02f).env(0.02f, 0.06f, 0.12f, 2).hz(520.0f, 860.0f, 0.2f, P_OUT).gain(0.18f);

  // a snowball lands: a soft splat of snow
  defsnd(S[SND_SNOW_HIT], "palla_neve", -13.0f, PR_MID, 3, 0.07f, 0.1f);
  lay(W_NOISE).env(0.001f, 0.03f, 0.14f, 2).bp(1100.0f, 500.0f, 0.8f, 0.14f).gain(1.1f);
  lay(W_SINE).env(0.001f, 0.02f, 0.09f, 2).hz(260.0f, 120.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_GRAIN).at(0.02f).hz(1500.0f, 3600.0f).grain(110.0f, 0.005f).env(0.003f, 0.06f, 0.16f, 2).gain(0.25f);

  // sliding on the belly: a long hiss of snow
  defsnd(S[SND_BELLY], "pancia_scivola", -13.0f, PR_MID, 2, 0.05f, 0.12f);
  lay(W_NOISE).env(0.03f, 0.25f, 0.35f, 2).bp(1500.0f, 800.0f, 1.0f, 0.6f).gain(1.0f);
  lay(W_NOISE).env(0.01f, 0.05f, 0.2f, 2).bp(420.0f, 300.0f, 1.0f, 0.2f).gain(0.7f);

  // a bat swoops: a thin squeak and wings
  defsnd(S[SND_BAT_SWOOP], "pipistrello", -15.0f, PR_LOW, 3, 0.09f, 0.08f);
  lay(W_TRI).env(0.002f, 0.04f, 0.06f, 2).hz(2300.0f, 3100.0f, 0.07f).vib(30.0f, 1.2f).gain(0.4f);
  lay(W_NOISE).at(0.03f).env(0.02f, 0.03f, 0.06f, 2).bp(900.0f, 600.0f, 1.8f, 0.1f).gain(0.8f);
  lay(W_NOISE).at(0.12f).env(0.02f, 0.03f, 0.06f, 2).bp(1000.0f, 600.0f, 1.8f, 0.1f).gain(0.7f);

  // the walrus grunts (a circle or a lane marked): a deep snort, then a longer one
  defsnd(S[SND_WALRUS], "tricheco_verso", -11.0f, PR_MID, 2, 0.05f, 0.2f);
  lay(W_SAW).env(0.02f, 0.1f, 0.08f, 2).hz(105.0f, 130.0f, 0.15f).vib(20.0f, 1.2f).bp(520.0f, 700.0f, 1.3f, 0.15f).gain(1.0f);
  lay(W_SAW).at(0.24f).env(0.03f, 0.22f, 0.16f, 2).hz(125.0f, 88.0f, 0.36f).vib(17.0f, 1.4f).bp(760.0f, 480.0f, 1.3f, 0.35f).gain(1.1f);
  lay(W_NOISE).at(0.24f).env(0.03f, 0.18f, 0.14f, 2).bp(700.0f, 500.0f, 1.2f, 0.3f).gain(0.5f);

  // the tusks come down: ivory into the ice
  defsnd(S[SND_TUSKS], "tricheco_zanne", -9.0f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_SINE).env(0.001f, 0.04f, 0.28f, 2).hz(140.0f, 50.0f, 0.18f, P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.001f, 0.03f, 0.18f, 2).bp(700.0f, 380.0f, 0.9f, 0.18f).gain(1.1f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.05f, 2).bp(2900.0f, 1900.0f, 1.0f).gain(0.9f);
  lay(W_NOISE).at(0.035f).env(0.001f, 0.01f, 0.05f, 2).bp(3300.0f, 2100.0f, 1.0f).gain(0.6f);

  // against a wall: a great soft thump, snow falling
  defsnd(S[SND_WALRUS_CRASH], "tricheco_urto", -8.5f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_SINE).env(0.001f, 0.06f, 0.32f, 2).hz(120.0f, 42.0f, 0.2f, P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.001f, 0.05f, 0.22f, 2).bp(480.0f, 260.0f, 0.8f, 0.2f).gain(1.3f);
  lay(W_NOISE).at(0.08f).env(0.05f, 0.12f, 0.4f, 2).bp(1800.0f, 900.0f, 1.0f, 0.5f).gain(0.45f);

  // the giant snowball sets off: a push, then a rumble that grows
  defsnd(S[SND_BIGBALL], "palla_gigante", -9.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.15f, 0.7f, 0.5f, 2).lp(260.0f, 700.0f, 0.9f, 1.2f).gain(1.2f);
  lay(W_NOISE).env(0.05f, 0.6f, 0.5f, 2).bp(600.0f, 1100.0f, 1.0f, 1.0f).gain(0.6f);
  lay(W_CRACK).hz(14.0f, 34.0f).env(0.1f, 0.7f, 0.4f, 2).bp(500.0f, 900.0f, 1.2f, 1.0f).gain(0.8f);

  // the yeti roars: from the belly, a chest that shakes
  defsnd(S[SND_YETI_ROAR], "yeti_ruggito", -7.0f, PR_TOP, 1, 0.03f, 0.4f);
  S[SND_YETI_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.07f, 0.6f, 0.5f, 2).hz(120.0f, 78.0f, 1.0f).vib(23.0f, 2.2f).bp(620.0f, 420.0f, 0.9f, 1.0f).gain(1.1f);
  lay(W_SAW).env(0.07f, 0.6f, 0.5f, 2).hz(181.0f, 117.0f, 1.0f).vib(19.0f, 2.0f).bp(1100.0f, 700.0f, 1.1f, 1.0f).gain(0.6f);
  lay(W_NOISE).env(0.05f, 0.6f, 0.5f, 2).bp(800.0f, 420.0f, 0.8f, 1.0f).gain(0.9f);
  lay(W_SINE).env(0.05f, 0.5f, 0.5f, 2).hz(75.0f, 48.0f, 0.9f).gain(0.5f);

  // the yeti leaps: a grunt and a great rush of air
  defsnd(S[SND_YETI_JUMP], "yeti_salto", -10.0f, PR_HIGH, 1, 0.05f, 0.2f);
  lay(W_SAW).at(0.25f).env(0.01f, 0.08f, 0.1f, 2).hz(150.0f, 230.0f, 0.14f).vib(24.0f, 1.0f).bp(800.0f, 1100.0f, 1.2f, 0.14f).gain(1.0f);
  lay(W_NOISE).at(0.32f).env(0.08f, 0.2f, 0.35f, 2).bp(500.0f, 1500.0f, 1.2f, 0.5f).gain(0.8f);
  lay(W_NOISE).env(0.1f, 0.12f, 0.08f, 1).bp(900.0f, 600.0f, 1.4f, 0.25f).gain(0.4f);

  // the stomp: the whole cliff
  defsnd(S[SND_YETI_STOMP], "yeti_pestone", -6.5f, PR_TOP, 1, 0.03f, 0.3f);
  S[SND_YETI_STOMP].duck = 0.8f;
  lay(W_SINE).env(0.001f, 0.06f, 0.5f, 2).hz(115.0f, 34.0f, 0.3f, P_OUT).gain(1.1f);
  lay(W_NOISE).env(0.001f, 0.05f, 0.32f, 2).bp(560.0f, 240.0f, 0.8f, 0.3f).gain(1.3f);
  lay(W_CRACK).at(0.03f).hz(110.0f, 20.0f).env(0.005f, 0.15f, 0.5f, 2).bp(1500.0f, 800.0f, 1.2f, 0.6f).gain(0.9f);
  lay(W_NOISE).at(0.1f).env(0.05f, 0.15f, 0.5f, 2).bp(1900.0f, 900.0f, 1.0f, 0.6f).gain(0.35f);

  // it draws its breath in: a long wind that climbs, a gurgle of gas
  defsnd(S[SND_BREATH_IN], "yeti_inspira", -10.5f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.7f, 0.15f, 0.12f, 1).bp(500.0f, 2600.0f, 2.2f, 1.0f).ccurve(P_IN).gain(1.0f);
  lay(W_SINE).at(0.1f).env(0.5f, 0.2f, 0.12f, 1).hz(180.0f, 420.0f, 0.9f, P_IN).vib(11.0f, 2.5f).gain(0.3f);

  // the breath: a roar of cold gas with glass in it
  defsnd(S[SND_BREATH], "yeti_soffio", -8.0f, PR_TOP, 1, 0.04f, 0.3f);
  lay(W_NOISE).env(0.02f, 0.45f, 0.4f, 2).bp(2600.0f, 1100.0f, 0.8f, 0.8f).gain(1.1f);
  lay(W_NOISE).env(0.02f, 0.3f, 0.4f, 2).lp(700.0f, 300.0f, 0.8f, 0.7f).gain(0.8f);
  lay(W_GRAIN).at(0.1f).hz(2400.0f, 5600.0f).grain(90.0f, 0.01f).env(0.05f, 0.35f, 0.5f, 2).gain(0.4f);

  // into a pillar: a boom, the ice of the pillar cracking from top to bottom, a bright chord: now
  defsnd(S[SND_PILLAR], "yeti_pilastro", -7.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_PILLAR].duck = 0.8f;
  lay(W_SINE).env(0.001f, 0.06f, 0.45f, 2).hz(130.0f, 40.0f, 0.25f, P_OUT).gain(1.1f);
  lay(W_NOISE).env(0.001f, 0.05f, 0.3f, 2).bp(900.0f, 350.0f, 0.8f, 0.3f).gain(1.2f);
  lay(W_CRACK).at(0.05f).hz(140.0f, 30.0f).env(0.005f, 0.25f, 0.5f, 2).bp(2200.0f, 1000.0f, 1.2f, 0.7f).gain(1.1f);
  lay(W_SINE).at(0.1f).env(0.01f, 0.15f, 0.5f, 2).hz(880.0f).gain(0.2f);
  lay(W_SINE).at(0.17f).env(0.01f, 0.15f, 0.5f, 2).hz(1109.0f).gain(0.2f);
  lay(W_SINE).at(0.24f).env(0.01f, 0.15f, 0.6f, 2).hz(1319.0f).gain(0.2f);

  // Rotolo throws his lump of ice: a short heave
  defsnd(S[SND_LUMP], "rotolo_lancio", -14.0f, PR_MID, 3, 0.06f, 0.08f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.1f, 2).bp(1000.0f, 650.0f, 1.3f, 0.1f).gain(1.0f);
  lay(W_SINE).env(0.002f, 0.03f, 0.1f, 2).hz(300.0f, 190.0f, 0.1f, P_OUT).gain(0.5f);
  lay(W_TRI).at(0.01f).env(0.002f, 0.02f, 0.08f, 2).hz(1250.0f, 900.0f, 0.08f).gain(0.18f);

  // the lump shatters: a crack and a handful of chips
  defsnd(S[SND_LUMP_BREAK], "rotolo_schegge", -14.0f, PR_MID, 3, 0.08f, 0.1f);
  lay(W_NOISE).env(0.001f, 0.015f, 0.09f, 2).bp(3000.0f, 1700.0f, 1.2f, 0.09f).gain(1.0f);
  lay(W_GRAIN).at(0.01f).hz(2400.0f, 5600.0f).grain(140.0f, 0.006f).env(0.002f, 0.06f, 0.16f, 2).gain(0.4f);
  lay(W_SINE).env(0.001f, 0.01f, 0.07f, 2).hz(1480.0f, 1100.0f, 0.05f).gain(0.25f);

  // the avalanche sets off (Rotolo's and the yeti's): a rumble of snow rolling, thumps in it
  defsnd(S[SND_ROLL], "valanga", -9.5f, PR_HIGH, 2, 0.04f, 0.25f);
  lay(W_NOISE).env(0.06f, 0.7f, 0.6f, 2).lp(620.0f, 340.0f, 0.9f, 1.2f).gain(1.2f);
  lay(W_NOISE).env(0.1f, 0.6f, 0.6f, 2).bp(1500.0f, 800.0f, 0.9f, 1.2f).gain(0.5f);
  lay(W_SINE).at(0.02f).env(0.002f, 0.03f, 0.12f, 2).hz(150.0f, 80.0f, 0.1f).gain(0.6f);
  lay(W_SINE).at(0.26f).env(0.002f, 0.03f, 0.12f, 2).hz(160.0f, 85.0f, 0.1f).gain(0.55f);
  lay(W_SINE).at(0.48f).env(0.002f, 0.03f, 0.12f, 2).hz(170.0f, 90.0f, 0.1f).gain(0.5f);
  lay(W_SINE).at(0.68f).env(0.002f, 0.03f, 0.12f, 2).hz(180.0f, 95.0f, 0.1f).gain(0.45f);
}

// --- the tunes ---------------------------------------------------------------------------------------------------------------

static void song_ariel(SongSrc& s) {
  // G major, 118 BPM: Ariel, the bright moon: running over fresh snow. Sleigh bells on every beat, a marimba that trots, the lead hops
  // and slides down (a glide on every long note). Intro (the bells), A (the run), B (E minor: the pack behind the hill), A' (with the
  // bells on top). 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "ariel"; s.bpm = 118.0f; s.swing = 0.5f; s.loop = 4; s.key = 7; s.mode = M_MAJ; s.gain = 0.74f;
  s.chords =
    "G | G | C | D |"
    "G | D | Em | C | G | D | C | D |"
    "Em | C | G | D | Em | C | Am | D |"
    "G | D | Em | C | G | D | C | D |";
  s.lead =
    "r:16 | r:16 | r:8 G5:4 A5:4 | F#5:4 A5:4 D6:2 C6:2 A5:4 |"
    "B5:4 G5:2 A5:2 B5:4 D6:4 | A5:6 F#5:2 D5:8 | G5:4 B5:2 A5:2 G5:4 E5:4 | E5:4 G5:4 C6:8 |"
    "B5:4 G5:2 A5:2 B5:4 D6:4 | A5:4 D6:4 F#6:8 | E6:4 D6:2 C6:2 G5:4 E5:4 | F#5:4 A5:4 D6:8 |"
    "E6:6 D6:2 B5:4 G5:4 | C6:6 B5:2 G5:8 | B5:4 D6:4 G6:6 F#6:2 | F#6:4 D6:4 A5:8 |"
    "G5:4 B5:4 E6:8 | E6:4 C6:4 G5:8 | A5:4 C6:4 E6:6 C6:2 | D6:8 F#5:4 A5:4 |"
    "B5:4 G5:2 A5:2 B5:4 D6:4 | A5:6 F#5:2 D5:8 | G5:4 B5:2 A5:2 G5:4 E5:4 | E5:4 G5:4 C6:8 |"
    "B5:4 G5:2 A5:2 B5:4 D6:4 | A5:4 D6:4 F#6:8 | E6:4 D6:2 C6:2 G5:4 E5:4 | F#5:2 A5:2 D6:4 C6:2 A5:2 F#5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.34f, 0.0f, 0.28f, 0.88f, 0);
  s.tc[T_LEAD].glide = 0.04f;
  s.tl2 = tcfg(I_BELL, 0.22f, 0.12f, 0.35f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_WARM, 0.12f, -0.25f, 0.35f, 0.9f, 0);
  s.harm = ".... ........ tttttttt tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.32f, 0.0f, 0.0f, 0.75f, 31);
  s.pat[0][0] = "1---5---1---5-3-";
  s.pat[0][1] = "1-------5-------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.15f, 0.25f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.17f, 0.3f, 0.28f, 0.8f, 67);
  s.pat[3][0] = "0-12 0-12 0-12 0-21";
  s.pat[3][1] = "0---1---2---1---";
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.34f, 0.22f, 0.13f, 0.08f, 0.14f, 0.22f, 0.14f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[1][DK_KICK] = "x... .... x... x..."; s.drum[1][DK_SNARE] = ".... x... ..x. x.x."; s.drum[1][DK_HAT] = "x.xx x.xx x.x. x...";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_HAT] = "x... x... x... x...";
  s.drum[3][DK_KICK] = "x... .... x... x..."; s.drum[3][DK_SNARE] = ".... x... ..x. x.xx"; s.drum[3][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[3][DK_TOM] = ".... .... ..3. 1122";
  s.darr = "c.ad aaaaaaab aaaaaaab aaaaaaad";
  s.dly_mix = 0.28f; s.dly_fb = 0.38f;
}

static void song_titania(SongSrc& s) {
  // D minor, 100 BPM: Titania, the great canyon of dirty ice: wide, a little sad, a caravan that crosses the bridges. The fiddle sings
  // over a slow walking bass, wood and rattle keep the step; B opens up to F and C: the light on the far side. 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "titania"; s.bpm = 100.0f; s.swing = 0.54f; s.loop = 4; s.key = 2; s.mode = M_MIN; s.gain = 0.78f;
  s.chords =
    "Dm | Dm | Bb | A7 |"
    "Dm | F | Gm | Dm | Bb | F | Gm | A7 |"
    "F | C | Gm | Dm | Bb | C | Gm | A7 |"
    "Dm | F | Gm | Dm | Bb | F | Gm | A7 |";
  s.lead =
    "r:16 | r:16 | r:8 D5:4 F5:4 | E5:6 G5:2 C#5:8 |"
    "A5:6 G5:2 F5:4 D5:4 | C5:4 F5:4 A5:8 | Bb5:6 A5:2 G5:4 D5:4 | F5:4 E5:4 D5:8 |"
    "D5:4 F5:4 Bb5:6 A5:2 | A5:4 C6:4 F5:8 | G5:4 Bb5:4 D6:8 | C#6:6 Bb5:2 A5:8 |"
    "C6:6 A5:2 F5:4 A5:4 | G5:4 C6:4 E6:8 | D6:6 C6:2 Bb5:4 G5:4 | A5:8 F5:4 D5:4 |"
    "F5:4 Bb5:4 D6:8 | E6:6 D6:2 C6:4 G5:4 | Bb5:4 A5:4 G5:8 | E5:4 G5:4 C#6:8 |"
    "A5:6 G5:2 F5:4 D5:4 | C5:4 F5:4 A5:8 | Bb5:6 A5:2 G5:4 D5:4 | F5:4 E5:4 D5:8 |"
    "D5:4 F5:4 Bb5:6 A5:2 | A5:4 C6:4 F5:8 | G5:4 Bb5:4 D6:8 | C#6:4 A5:2 G5:2 E5:4 C#5:4 |";
  s.tc[T_LEAD] = tcfg(I_ERHU, 0.33f, 0.0f, 0.32f, 0.9f, 0);
  s.tl2 = tcfg(I_HORN, 0.3f, 0.05f, 0.3f, 0.9f, 0);
  s.larr = ".... ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.12f, -0.25f, 0.4f, 0.95f, 0);
  s.harm = ".... ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.7f, 38);
  s.pat[0][0] = "1-----1-5-----3-";
  s.pat[0][1] = "1-------5-------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.3f, 0.95f, 50);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.15f, 0.3f, 0.3f, 0.85f, 62);
  s.pat[3][0] = "0-2-1-2-0-2-1-2-";
  s.pat[3][1] = "0-----1---2-----";
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BLOCK, I_SONAJA, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.36f, 0.16f, 0.11f, 0.08f, 0.14f, 0.22f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = "..x. x... ..x. x..."; s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[1][DK_KICK] = "x... ..x. x..x ...."; s.drum[1][DK_SNARE] = "..x. x... x.x. x.xx"; s.drum[1][DK_HAT] = "x.x. x.x. x.x. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_HAT] = "x... x... x... x...";
  s.drum[3][DK_KICK] = "x... ..x. x..x ...."; s.drum[3][DK_SNARE] = "..x. x... x.x. x.xx"; s.drum[3][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[3][DK_TOM] = ".... .... ..3. 2.11";
  s.darr = "c.ad aaaaaaab aaaaaaab aaaaaaad";
  s.dly_mix = 0.26f; s.dly_fb = 0.36f;
}

static void song_miranda(SongSrc& s) {
  // F sharp minor, 90 BPM: Miranda, the moon broken and put together again, under the green auroras. An ocarina far away over a mist of
  // voices, glass that answers in uneven steps (the pieces that do not fit), a slow heart below. B rises with the curtains of light.
  // 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "miranda"; s.bpm = 90.0f; s.swing = 0.5f; s.loop = 4; s.key = 6; s.mode = M_MIN; s.gain = 0.84f;
  s.chords =
    "F#m | F#m | D | C#7 |"
    "F#m | D | A | E | F#m | D | Bm | C#7 |"
    "D | E | C#m | F#m | D | A | Bm | C#7 |"
    "F#m | D | A | E | F#m | D | Bm | C#7 |";
  s.lead =
    "r:16 | r:16 | r:8 F#5:8 | G#5:8 F5:8 |"
    "C#6:8 A5:4 F#5:4 | F#5:4 A5:4 D6:8 | C#6:6 B5:2 A5:4 E5:4 | G#5:4 B5:4 E5:8 |"
    "A5:4 C#6:4 F#6:8 | F#6:6 E6:2 D6:4 A5:4 | B5:4 D6:4 F#5:8 | G#5:4 C#6:4 F5:8 |"
    "D6:6 E6:2 F#6:8 | G#6:6 F#6:2 E6:4 B5:4 | C#6:4 E6:4 G#5:8 | A5:6 B5:2 C#6:8 |"
    "D6:4 A5:4 F#5:8 | E5:4 A5:4 C#6:8 | D6:6 C#6:2 B5:4 F#5:4 | G#5:8 C#5:4 F5:4 |"
    "C#6:8 A5:4 F#5:4 | F#5:4 A5:4 D6:8 | C#6:6 B5:2 A5:4 E5:4 | G#5:4 B5:4 E5:8 |"
    "A5:4 C#6:4 F#6:8 | F#6:6 E6:2 D6:4 A5:4 | B5:4 D6:4 F#5:8 | G#5:4 C#6:4 B5:4 F5:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.38f, 0.0f, 0.4f, 0.85f, 0);
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_BELL, 0.2f, 0.15f, 0.4f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.13f, -0.25f, 0.45f, 0.95f, 0);
  s.harm = "...t ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.65f, 30);
  s.pat[0][0] = "1-------5---1---";
  s.pat[0][1] = "1---------------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.35f, 0.92f, 54);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.3f, 0.45f, 0.9f, 66);
  s.pat[3][0] = "0--2--1--3--1-2-";
  s.pat[3][1] = "0-1-2-3-2-1-3-2-";
  s.arr[3] = "aaaa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BLOCK, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.32f, 0.12f, 0.09f, 0.13f, 0.13f, 0.2f, 0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x..x .... x... ...."; s.drum[0][DK_SNARE] = "...x .... x... ..x."; s.drum[0][DK_HAT] = "x... x... x... x...";
  s.drum[1][DK_KICK] = "x..x .... x..x ...."; s.drum[1][DK_OHAT] = "x... .... .... ...."; s.drum[1][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x..x .... x... ...."; s.drum[3][DK_SNARE] = "...x .... x... ..x."; s.drum[3][DK_HAT] = "x... x... x.x. xxxx";
  s.drum[3][DK_TOM] = ".... .... 3... 2111";
  s.darr = "c..d aaaaaaaa bbbbbbbb aaaaaaad";
  s.dly_mix = 0.28f; s.dly_fb = 0.36f;
}

static void song_verona(SongSrc& s) {
  // E minor, 156 BPM: La Rupe di Verona, the fight with the yeti on top of the highest cliff. A stomping dance: toms and timpani like great
  // feet, the boss lead jumps in fourths and barks twice at the start of every phrase, the horn of the heroes answers from C and D; F
  // over E is the breath that freezes. Intro (the feet), A (the yeti), B (the heroes), A' (everything). 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "verona"; s.bpm = 156.0f; s.swing = 0.5f; s.loop = 4; s.key = 4; s.mode = M_MIN; s.gain = 0.8f;
  s.chords =
    "Em | F/E | Em | B7 |"
    "Em | C | Am | B | Em | G | C | B7 |"
    "C | D | G | Em | Am | C | D | B7 |"
    "Em | C | Am | B | Em | G | C | B7 |";
  s.lead =
    "r:16 | r:16 | !E5:4 !B4:4 !E5:4 !G5:4 | D#5:6 F#5:2 B5:8 |"
    "!E5:2 !E5:2 G5:4 B5:4 A5:4 | G5:4 E5:2 G5:2 C6:8 | !A5:4 E5:2 C5:2 E5:4 A5:4 | F#5:4 D#5:4 B4:8 |"
    "!B5:2 !B5:2 E6:4 D6:4 B5:4 | D6:4 B5:2 D6:2 G5:8 | E5:2 G5:2 C6:4 E6:4 C6:4 | B5:2 D#6:2 F#6:4 B5:8 |"
    "E6:8 C6:4 G5:4 | F#6:6 E6:2 D6:8 | D6:6 B5:2 G5:4 B5:4 | E6:4 D6:4 B5:8 |"
    "C6:4 E6:4 A5:8 | G5:6 C6:2 E6:8 | F#6:4 D6:4 A5:8 | D#6:4 B5:4 F#5:8 |"
    "!E5:2 !E5:2 G5:4 B5:4 A5:4 | G5:4 E5:2 G5:2 C6:8 | !A5:4 E5:2 C5:2 E5:4 A5:4 | F#5:4 D#5:4 B4:8 |"
    "!B5:2 !B5:2 E6:4 D6:4 B5:4 | D6:4 B5:2 D6:2 G5:8 | E5:2 G5:2 C6:4 E6:4 C6:4 | B5:2 D#6:2 F#6:4 D#6:2 B5:2 F#5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.42f, 0.0f, 0.18f, 0.82f, 0);
  s.tl2 = tcfg(I_BUCCINA, 0.4f, 0.05f, 0.3f, 0.9f, 0);
  s.larr = ".... ........ xxxxxxxx ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.18f, -0.2f, 0.2f, 0.85f, 0);
  s.harm = ".... ........ tttttttt oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.3f, 0.0f, 0.0f, 0.7f, 28);
  s.pat[0][0] = "1..11.5.1..18.5.";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1---5---8---5---";
  s.arr[0] = "bbaa aaaaaaaa cccccccc aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.14f, 0.25f, 0.12f, 0.5f, 64);
  s.pat[1][0] = "..x...x...x..xx.";
  s.pat[1][1] = "x.......x.......";
  s.arr[1] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.1f, -0.2f, 0.25f, 1.0f, 52);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ aaaaaaaa ........";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.12f, 0.3f, 0.12f, 0.6f, 64);
  s.pat[3][0] = "0-01-02-0-01-02-";
  s.pat[3][1] = "0123 2345 4321 2345";
  s.arr[3] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_GONG_BIG };
  const float dv[ND] = { 0.45f, 0.29f, 0.08f, 0.07f, 0.15f, 0.34f, 0.18f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[0][DK_TOM] = "3... .... 3... ....";
  s.drum[1][DK_KICK] = "x..x ..x. x.x. x..."; s.drum[1][DK_SNARE] = ".... x... x.x. xxxx"; s.drum[1][DK_TOM] = "3... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_CLAP] = "x... .... .... ...."; s.drum[2][DK_TOM] = "3... 3... 3... 3.33";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x..."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";
  s.drum[4][DK_HAT] = "..xx x.xx x.xx x.xx";
  s.darr = "ccbb eaaaaaab eddddddb eaaaaaab";
  s.dly_mix = 0.16f; s.dly_fb = 0.26f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip (make test-audio prints it in
// build/wav/taratura.txt).
static const CalEntry CAL[] = {
  { "gelo_chiude",         0x05ED9F6Bu, 0.7166377f,   0 },
  { "gelo_rotto",          0xD3F5F2D4u, 1.07173f,     0 },
  { "lupo_ringhio",        0x91203FF9u, 1.066037f,    0 },
  { "lupo_balzo",          0x042D1440u, 1.195174f,    0 },
  { "lupo_ululato",        0xE9FF673Fu, 1.048291f,    0 },
  { "pinguino_verso",      0x88D4AA0Bu, 0.6512178f,   0 },
  { "palla_lancio",        0xF5AB8E6Eu, 0.4464878f,   0 },
  { "palla_neve",          0xCAFCBA89u, 1.005418f,    0 },
  { "pancia_scivola",      0x15F2E3FBu, 0.6264588f,   0 },
  { "pipistrello",         0x0ECF525Fu, 0.4930156f,   0 },
  { "tricheco_verso",      0x98800426u, 1.097662f,    0 },
  { "tricheco_zanne",      0x7C7BF00Eu, 1.587534f,    0 },
  { "tricheco_urto",       0xD4295738u, 1.370053f,    0 },
  { "palla_gigante",       0xABDAD81Fu, 0.4445271f,   0 },
  { "yeti_ruggito",        0xCE6D15C5u, 2.019833f,    0 },
  { "yeti_salto",          0x973444A6u, 0.9506031f,   0 },
  { "yeti_pestone",        0x54AE348Eu, 1.480573f,    0 },
  { "yeti_inspira",        0xF5682CFAu, 0.657593f,    0 },
  { "yeti_soffio",         0xACCB241Fu, 1.079848f,    0 },
  { "yeti_pilastro",       0xB62E7549u, 1.567436f,    0 },
  { "rotolo_lancio",       0xA959372Fu, 0.8899177f,   0 },
  { "rotolo_schegge",      0x1E54A368u, 0.9452773f,   0 },
  { "valanga",             0x363D5176u, 0.8865216f,   0 },
};

void sounds_urano(SoundFile& f) {
  f.name = "sounds/urano.cpp";
  define_sounds(f.snd);
  f.song[MUS_ARIEL] = song_ariel;
  f.song[MUS_TITANIA] = song_titania;
  f.song[MUS_MIRANDA] = song_miranda;
  f.song[MUS_VERONA] = song_verona;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

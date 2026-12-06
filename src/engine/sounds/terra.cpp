// The Earth (0.5-0.6): the sounds of its monsters (scorpions, terracotta archers and warriors,
// scarabs), of the mini-bosses (the same creatures, bigger), of the Giant Gladiator and of the fall
// into the Chichen Itza cenote; the tunes of its maps (Piramidi, Chichen Itza, Muraglia) and of the
// Colosseo arena. The ids are in audio.h (block of the Earth), the instruments in audio_int.h.
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // scorpion (0.5.1, in place of the jackal): it stops and raises its tail before the charge. Two dry snaps of the
  // claws (chitin: the edges of a narrow wave at 20 Hz, one every 50 ms, in the band-pass filter), a raspy hiss
  // and the trill of the tail. Dry and short, no note: with 3-4 scorpions it does not become a singsong (and the
  // jitter changes each copy a bit). Four layers like the jackal: the other sounds' calibration does not change
  defsnd(S[SND_SCORPION], "scorpione", -12.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_PULSE).width(0.06f).hz(20.0f).env(0.001f, 0.06f, 0.01f, 2).bp(2400.0f, 2400.0f, 3.0f).gain(1.0f);
  lay(W_SNOISE).at(0.07f).hz(8000.0f).env(0.05f, 0.06f, 0.12f, 2).bp(2000.0f, 3000.0f, 1.6f, 0.2f).gain(0.55f);
  lay(W_CRACK).at(0.07f).hz(300.0f).env(0.05f, 0.06f, 0.12f, 2).bp(1700.0f, 1700.0f, 2.2f).gain(0.8f);
  lay(W_PULSE).at(0.2f).width(0.12f).hz(44.0f, 36.0f).env(0.005f, 0.13f, 0.08f, 2).bp(2300.0f, 2300.0f, 4.0f).gain(1.4f);

  // terracotta archer (0.5.1, in place of the llama): the creaking bow (short: the sound starts when the arrow
  // leaves), the snap and the vibrating string, the limbs, a slow arrow whistling softly
  defsnd(S[SND_BOW], "arciere", -12.0f, PR_MID, 3, 0.04f, 0.05f);
  lay(W_CRACK).hz(150.0f, 320.0f).env(0.008f, 0.022f, 0.012f, 2).bp(900.0f, 1300.0f, 3.0f).gain(4.5f);
  lay(W_NOISE).at(0.04f).env(0.001f, 0.0f, 0.01f, 2).bp(1500.0f, 1500.0f, 1.5f).gain(0.8f);
  lay(W_SAW).at(0.04f).env(0.001f, 0.0f, 0.16f, 2).hz(262.0f, 247.0f, 0.12f).lp(3500.0f, 700.0f, 1.6f, 0.12f).vib(19.0f, 0.5f)
      .opt(LF_VIBENV).gain(0.75f);
  lay(W_SINE).at(0.04f).env(0.001f, 0.0f, 0.035f, 2).hz(320.0f, 160.0f, 0.025f, P_FAST).gain(0.4f);
  lay(W_NOISE).at(0.05f).env(0.03f, 0.02f, 0.12f, 2).bp(2800.0f, 2000.0f, 6.0f, 0.17f).gain(1.6f);

  // the archer's arrow sticking into the ground near a player: light dull thud, the tip in the earth, the shaft
  // barely vibrating and a wisp of dust
  defsnd(S[SND_ARROW_LAND], "freccia_a_terra", -15.0f, PR_LOW, 3, 0.05f, 0.04f);
  lay(W_SINE).env(0.001f, 0.005f, 0.07f, 2).hz(340.0f, 150.0f, 0.04f, P_OUT).gain(0.8f);
  lay(W_SNOISE).hz(4000.0f).env(0.001f, 0.0f, 0.035f, 2).lp(2200.0f, 600.0f, 0.8f, 0.035f).gain(0.9f);
  lay(W_TRI).at(0.006f).env(0.002f, 0.0f, 0.13f, 2).hz(440.0f, 410.0f, 0.12f).vib(26.0f, 1.0f).opt(LF_VIBENV).gain(0.22f);
  lay(W_SNOISE).at(0.012f).hz(5000.0f).env(0.02f, 0.03f, 0.14f, 2).bp(1400.0f, 800.0f, 0.9f, 0.16f).gain(0.45f);

  // scarabs: buzzing of the wings and the bite
  defsnd(S[SND_SCARAB], "scarabei", -14.0f, PR_MID, 3, 0.06f, 0.05f);
  lay(W_PULSE).width(0.18f).env(0.012f, 0.12f, 0.08f, 2).hz(150.0f, 175.0f, 0.15f, P_OUT).vib(32.0f, 0.9f)
      .bp(1000.0f, 1000.0f, 2.0f);
  lay(W_SAW).env(0.012f, 0.12f, 0.08f, 2).hz(300.0f, 350.0f, 0.15f, P_OUT).vib(32.0f, 0.9f).bp(2100.0f, 2100.0f, 3.0f)
      .gain(0.35f);
  lay(W_NOISE).at(0.17f).env(0.001f, 0.0f, 0.015f, 2).bp(2400.0f, 2400.0f, 2.0f).gain(0.5f);

  // terracotta warrior: the terracotta grates and he grunts while raising the halberd
  defsnd(S[SND_WARRIOR], "guerriero", -10.0f, PR_HIGH, 2, 0.03f, 0.1f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.02f, 2).bp(1500.0f, 1500.0f, 2.0f).gain(0.5f);
  lay(W_CRACK).hz(380.0f, 220.0f).env(0.08f, 0.25f, 0.15f, 2).bp(900.0f, 700.0f, 1.2f).gain(2.2f);
  lay(W_NOISE).env(0.08f, 0.25f, 0.15f, 2).lp(500.0f, 400.0f).gain(0.8f);
  lay(W_FM).at(0.05f).env(0.05f, 0.2f, 0.2f, 2).hz(88.0f, 72.0f).fm(1.0f, 5.0f, 3.0f).lp(1300.0f, 900.0f, 1.2f).vib(9.0f, 0.6f)
      .gain(0.7f);
  lay(W_SAW).at(0.05f).env(0.05f, 0.2f, 0.2f, 2).hz(88.0f, 72.0f).bp(450.0f, 450.0f, 2.0f).vib(9.0f, 0.6f).gain(0.6f);

  // giant gladiator: roar (formants of an "a"), the arena horn and the crowd
  defsnd(S[SND_BOSS_ROAR], "gladiatore", -8.0f, PR_TOP, 2, 0.02f, 0.2f);
  S[SND_BOSS_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.5f, 0.5f, 2).hz(92.0f, 70.0f, 1.0f).bp(700.0f, 700.0f, 2.5f).vib(6.0f, 0.7f).gain(1.4f);
  lay(W_SAW).env(0.12f, 0.5f, 0.5f, 2).hz(92.0f, 70.0f, 1.0f).bp(1150.0f, 1150.0f, 3.5f).vib(6.0f, 0.7f).gain(0.7f);
  lay(W_SAW).at(0.25f).env(0.06f, 0.5f, 0.4f, 2).hz(146.83f).lp(300.0f, 1800.0f, 1.0f).opt(LF_CENV).gain(0.5f);
  lay(W_SAW).at(0.25f).env(0.06f, 0.5f, 0.4f, 2).hz(220.0f).lp(300.0f, 1800.0f, 1.0f).opt(LF_CENV).gain(0.35f);
  lay(W_GRAIN).at(0.2f).hz(250.0f, 900.0f).grain(90.0f, 0.06f).env(0.3f, 0.6f, 0.5f, 2).gain(0.35f);
  lay(W_NOISE).at(0.2f).env(0.3f, 0.6f, 0.5f, 2).bp(900.0f, 900.0f, 0.8f).gain(0.4f);

  // the gladiator's javelin hitting the ground (combat.cpp, when it lands): whistle, dull thud, earth and the
  // vibrating shaft
  defsnd(S[SND_JAVELIN], "giavellotto", -10.0f, PR_HIGH, 3, 0.04f, 0.05f);
  lay(W_NOISE).env(0.03f, 0.0f, 0.03f, 2).bp(2600.0f, 700.0f, 2.0f, 0.06f).gain(1.0f);
  lay(W_SINE).at(0.03f).env(0.002f, 0.01f, 0.2f, 2).hz(160.0f, 55.0f, 0.08f, P_OUT).gain(0.8f);
  lay(W_NOISE).at(0.03f).env(0.002f, 0.0f, 0.15f, 2).lp(2000.0f, 400.0f, 0.7f, 0.15f).gain(1.0f);
  lay(W_NOISE).at(0.03f).env(0.001f, 0.0f, 0.03f, 2).bp(900.0f, 900.0f, 3.0f).gain(0.6f);
  lay(W_TRI).at(0.04f).env(0.003f, 0.0f, 0.35f, 2).hz(210.0f, 190.0f, 0.3f).vib(17.0f, 1.0f).opt(LF_VIBENV).gain(0.45f);

  // the gladiator's sword blow: slash, the ringing blade, the hit and the ground cracking in a line
  defsnd(S[SND_SLASH], "spadata", -10.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_NOISE).env(0.05f, 0.0f, 0.04f, 2).bp(800.0f, 3000.0f, 1.5f, 0.09f).ccurve(P_IN).gain(1.0f);
  lay(W_FM).at(0.09f).env(0.001f, 0.0f, 0.35f, 2).hz(680.0f).fm(2.76f, 2.5f, 0.5f).gain(0.35f);
  lay(W_SINE).at(0.09f).env(0.002f, 0.02f, 0.35f, 2).hz(120.0f, 40.0f, 0.15f, P_OUT).gain(0.7f);
  lay(W_CRACK).at(0.09f).hz(420.0f, 140.0f).env(0.005f, 0.15f, 0.45f, 2).bp(1300.0f, 800.0f, 1.0f).gain(2.4f);
  lay(W_NOISE).at(0.09f).env(0.003f, 0.05f, 0.35f, 2).bp(450.0f, 300.0f, 0.8f).gain(1.2f);
  lay(W_CRACK).at(0.75f).hz(160.0f, 80.0f).env(0.05f, 0.3f, 0.4f, 2).bp(1100.0f, 1100.0f, 1.0f).gain(1.5f);

  // 0.5.1, the gladiator walks and attacks. Step: a thud (almost all above 190 Hz, which the little speaker
  // plays, with a bit of low end below) and the creaking sand of the arena. Short (0.13 s) and light: it comes back
  // every 0.4-0.5 s while walking and every 0.15 s in the charge run, never overlapping; the jitter changes every step
  defsnd(S[SND_BOSS_STEP], "passo_gladiatore", -16.0f, PR_LOW, 2, 0.06f, 0.04f);
  lay(W_SINE).env(0.002f, 0.01f, 0.12f, 2).hz(110.0f, 55.0f, 0.08f, P_OUT).gain(0.3f);
  lay(W_SINE).env(0.002f, 0.01f, 0.08f, 2).hz(380.0f, 190.0f, 0.06f, P_OUT).gain(0.75f);
  lay(W_SNOISE).hz(4000.0f).env(0.003f, 0.01f, 0.07f, 2).lp(2200.0f, 600.0f, 0.8f, 0.07f).gain(1.0f);

  // the gladiator raises the sword for the slash: the blade scraping and "singing" as it rises a little. It ends in
  // 0.38 s, before the hit even with the shortest wind-up (0.4 s in the third phase)
  defsnd(S[SND_BOSS_SWEEP_WARN], "spada_alzata", -12.0f, PR_HIGH, 2, 0.02f, 0.1f);
  lay(W_SNOISE).hz(9000.0f).env(0.02f, 0.02f, 0.07f, 2).bp(2600.0f, 4200.0f, 2.5f, 0.1f).gain(0.8f);
  lay(W_FM).at(0.03f).env(0.003f, 0.05f, 0.3f, 2).hz(1240.0f, 1300.0f, 0.2f, P_OUT).fm(1.41f, 0.9f, 0.1f).gain(0.5f);
  lay(W_SINE).at(0.03f).env(0.003f, 0.03f, 0.22f, 2).hz(3170.0f, 3260.0f, 0.2f, P_OUT).gain(0.12f);

  // the slash (at the hit): the air moved by the huge sword rising and falling (as if it passed in front), a
  // low "vum" and the blade ringing afterwards
  defsnd(S[SND_BOSS_SWEEP], "fendente", -10.0f, PR_HIGH, 2, 0.03f, 0.1f);
  lay(W_NOISE).env(0.04f, 0.0f, 0.04f, 2).bp(600.0f, 2600.0f, 1.6f, 0.08f).ccurve(P_IN).gain(1.0f);
  lay(W_NOISE).at(0.06f).env(0.005f, 0.02f, 0.14f, 2).bp(2400.0f, 700.0f, 1.6f, 0.16f).ccurve(P_OUT).gain(0.9f);
  lay(W_SINE).at(0.02f).env(0.03f, 0.02f, 0.12f, 2).hz(170.0f, 95.0f, 0.15f, P_OUT).gain(0.5f);
  lay(W_FM).at(0.08f).env(0.002f, 0.0f, 0.45f, 2).hz(720.0f).fm(2.76f, 1.4f, 0.1f).gain(0.25f);
  lay(W_SINE).at(0.08f).env(0.002f, 0.0f, 0.35f, 2).hz(1880.0f).gain(0.08f);

  // the wind-up of the shield charge: two sword hits on the bronze shield, the grunt and the rising crowd.
  // The hits and the grunt fit in the wind-up (0.58-0.8 s depending on the phase), the crowd fades out
  // during the run
  defsnd(S[SND_BOSS_RUSH], "carica_scudo", -9.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_BOSS_RUSH].duck = 0.85f;
  for (int k = 0; k < 2; ++k) {
    lay(W_FM).at(0.22f * (float)k).env(0.001f, 0.0f, 0.4f, 3).hz(232.0f).fm(1.41f, 3.0f, 0.4f).gain(0.6f);
    lay(W_NOISE).at(0.22f * (float)k).env(0.001f, 0.0f, 0.03f, 2).bp(1500.0f, 1100.0f, 1.2f).gain(0.9f);
  }
  lay(W_SINE).env(0.002f, 0.01f, 0.15f, 2).hz(150.0f, 70.0f, 0.1f, P_OUT).gain(0.5f);
  lay(W_SAW).at(0.3f).env(0.04f, 0.15f, 0.15f, 2).hz(98.0f, 84.0f).bp(650.0f, 650.0f, 2.5f).vib(8.0f, 0.6f).gain(1.2f);
  lay(W_SAW).at(0.3f).env(0.04f, 0.15f, 0.15f, 2).hz(98.0f, 84.0f).bp(1100.0f, 1100.0f, 3.5f).vib(8.0f, 0.6f).gain(0.6f);
  lay(W_GRAIN).at(0.2f).hz(250.0f, 900.0f).grain(90.0f, 0.06f).env(0.35f, 0.25f, 0.5f, 2).gain(0.3f);
  lay(W_NOISE).at(0.2f).env(0.35f, 0.25f, 0.5f, 2).bp(900.0f, 900.0f, 0.8f).gain(0.35f);

  // the charge ends against a wall: the shield rings like a bell ("bong", and it wobbles: the gladiator is
  // stunned), the thud and the falling stones
  defsnd(S[SND_BOSS_IMPACT], "scudo_contro_muro", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_BOSS_IMPACT].duck = 0.85f;
  lay(W_FM).env(0.001f, 0.0f, 0.9f, 2).hz(165.0f).fm(1.41f, 3.5f, 0.3f).vib(4.5f, 0.35f, 0.25f).opt(LF_VIBENV).gain(0.6f);
  lay(W_SINE).env(0.001f, 0.0f, 0.7f, 2).hz(330.0f, 326.0f, 0.7f).vib(4.5f, 0.35f, 0.25f).opt(LF_VIBENV).gain(0.25f);
  lay(W_SINE).env(0.002f, 0.02f, 0.3f, 2).hz(110.0f, 40.0f, 0.15f, P_OUT).gain(0.7f);
  lay(W_SINE).env(0.002f, 0.0f, 0.12f, 2).hz(260.0f, 120.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.12f, 2).lp(3000.0f, 600.0f, 0.8f, 0.12f).gain(1.2f);
  lay(W_CRACK).at(0.03f).hz(260.0f, 60.0f).env(0.01f, 0.08f, 0.4f, 2).bp(1300.0f, 900.0f, 1.2f).gain(1.8f);

  // fall into the Chichen Itza cenote (a life is lost): the air rushing away (with the whistle of the fall),
  // a moment of nothing, then far below the plunge into the water ("plop", the bubble, the spray) and two echoes
  // between the rock walls, darker and darker. Deep but in the band that the little speaker plays (above 200 Hz)
  defsnd(S[SND_SPLASH], "cenote", -10.0f, PR_TOP, 2, 0.02f, 0.3f);
  S[SND_SPLASH].duck = 0.8f;
  lay(W_NOISE).env(0.25f, 0.15f, 0.3f, 2).bp(1600.0f, 420.0f, 1.6f, 0.7f).ccurve(P_IN).gain(2.0f);
  lay(W_SINE).env(0.2f, 0.1f, 0.4f, 2).hz(1250.0f, 380.0f, 0.7f, P_IN).vib(7.0f, 0.3f).gain(0.35f);
  lay(W_SINE).at(0.75f).env(0.002f, 0.02f, 0.3f, 2).hz(300.0f, 110.0f, 0.15f, P_OUT).gain(0.8f);
  lay(W_SINE).at(0.79f).env(0.004f, 0.0f, 0.09f, 2).hz(180.0f, 420.0f, 0.08f, P_OUT).gain(0.45f);
  lay(W_SNOISE).at(0.75f).hz(6000.0f).env(0.004f, 0.03f, 0.45f, 2).lp(3000.0f, 700.0f, 0.8f, 0.4f).ccurve(P_OUT).gain(1.1f);
  lay(W_NOISE).at(0.75f).env(0.003f, 0.02f, 0.35f, 2).bp(900.0f, 500.0f, 0.8f, 0.3f).gain(0.9f);
  lay(W_SNOISE).at(0.75f).hz(160.0f, 70.0f).env(0.01f, 0.05f, 0.45f, 2).gain(0.3f);
  lay(W_SINE).at(0.97f).env(0.004f, 0.02f, 0.25f, 2).hz(260.0f, 110.0f, 0.15f, P_OUT).gain(0.4f);
  lay(W_SNOISE).at(0.97f).hz(4000.0f).env(0.006f, 0.03f, 0.35f, 2).lp(1200.0f, 400.0f, 0.8f, 0.3f).gain(0.6f);
  lay(W_SNOISE).at(1.2f).hz(3000.0f).env(0.008f, 0.03f, 0.35f, 2).lp(700.0f, 300.0f, 0.8f, 0.3f).gain(0.4f);
}

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----

static void song_piramidi(SongSrc& s) {
  // D hijaz (D, E flat, F sharp, G, A, B flat, C), 116 BPM. Free intro of the reed flute over the drone,
  // A (flute), A' (lute an octave below, the zither doubles it above), B (G minor: the highest point, flute and
  // zither in octaves, strummed lute), percussion break with the lute's answers, A'' (flute and zither in
  // unison, handclaps). 40 bars, loop from bar 5. Goblet drum: maqsum, saidi in B.
  src_defaults(s);
  s.name = "piramidi"; s.bpm = 116.0f; s.swing = 0.52f; s.loop = 4; s.key = 2; s.mode = M_HIJAZ; s.gain = 0.83f;
  s.chords =
    "D | D | Cm | D |"
    "D | D | Cm | D | D | Gm | Cm D | D |"
    "D | D | Cm | D | D | Gm | Cm D | D |"
    "Gm | Gm | Cm | D | Gm | Bb | Eb | D |"
    "D | D | Eb | D |"
    "D | D | Cm | D | D | Gm | Cm D | D |";
  s.lead =
    // intro
    "r:4 /A4:8 _Bb4:2 _A4:2 | ^G4:4 F#4:2 Eb4:2 _F#4:8 | r:2 G4:2 A4:2 C5:2 ~Bb4:6 A4:2 | G4:2 F#4:2 Eb4:2 F#4:2 D4:8 |"
    // A
    "A4:2 D5:2 Eb5:2 F#5:6 Eb5:2 D5:2 | ^Eb5:3 D5:1 C5:2 D5:2 A4:8 | G5:3 F#5:1 Eb5:2 F#5:2 G5:4 A5:4 |"
    "~A5:4 G5:2 F#5:2 Eb5:2 F#5:2 D5:4 |"
    "A4:2 D5:2 Eb5:2 F#5:6 Eb5:2 D5:2 | G5:4 Bb5:2 A5:2 G5:2 F#5:2 G5:4 | C6:3 Bb5:1 A5:2 G5:2 ~F#5:4 Eb5:4 |"
    "D5:10 r:2 A4:2 D5:2 |"
    // A': the lute
    "A3:2 D4:2 Eb4:2 F#4:4 F#4:2 Eb4:2 D4:2 | Eb4:2 Eb4:1 D4:1 C4:2 D4:2 A3:4 A3:2 C4:2 |"
    "G4:2 G4:1 F#4:1 Eb4:2 F#4:2 G4:2 A4:2 Bb4:2 A4:2 | A4:4 G4:2 F#4:2 Eb4:2 F#4:2 D4:4 |"
    "A3:2 D4:2 Eb4:2 F#4:4 F#4:2 G4:2 A4:2 | Bb4:4 A4:2 G4:2 A4:2 Bb4:2 C5:2 Bb4:2 |"
    "C5:3 Bb4:1 A4:2 G4:2 F#4:2 G4:2 Eb4:4 | D4:8 r:4 A4:2 C5:2 |"
    // B
    "D5:4 G5:4 A5:2 Bb5:2 A5:4 | /G5:6 F#5:2 G5:2 A5:2 Bb5:4 | C6:4 Bb5:2 A5:2 G5:4 Eb5:4 | ~F#5:6 Eb5:2 D5:8 |"
    "D5:4 G5:4 A5:2 Bb5:2 C6:4 | !D6:4 C6:2 Bb5:2 A5:4 Bb5:4 | G5:3 A5:1 Bb5:2 A5:2 G5:2 F#5:2 Eb5:4 | D5:8 r:8 |"
    // break: the lute answers the percussion
    "r:8 A3:1 C4:1 Eb4:2 F#4:2 A4:2 | r:16 | r:8 Bb3:1 C4:1 Eb4:2 G4:2 Bb4:2 | A4:2 G4:2 F#4:2 Eb4:2 D4:4 r:4 |"
    // A''
    "A4:2 D5:2 Eb5:2 F#5:6 Eb5:2 D5:2 | ^Eb5:3 D5:1 C5:2 D5:2 A4:8 | G5:3 F#5:1 Eb5:2 F#5:2 G5:4 A5:4 |"
    "~A5:4 G5:2 F#5:2 Eb5:2 F#5:2 D5:4 |"
    "A4:2 D5:2 Eb5:2 F#5:4 G5:2 A5:2 Bb5:2 | D6:4 C6:2 Bb5:2 A5:2 Bb5:2 G5:4 | C6:3 Bb5:1 A5:2 G5:2 ~F#5:4 Eb5:4 |"
    "D5:8 r:4 F#4:2 G4:2 |";
  s.tc[T_LEAD] = tcfg(I_NEY, 0.45f, 0.0f, 0.25f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.09f;
  s.tl2 = tcfg(I_OUD, 0.5f, 0.1f, 0.12f, 0.95f, 0);
  s.tl2.glide = 0.06f;
  s.larr = ".... ........ xxxxxxxx ........ xxxx ........";
  s.tc[T_HARM] = tcfg(I_QANUN, 0.28f, -0.3f, 0.2f, 0.95f, 0);
  s.harm = ".... ........ OOOOOOOO oooooooo .... uuuuuuuu";
  s.tc[T_BASS] = tcfg(I_OUD_BASS, 0.36f, 0.0f, 0.0f, 0.85f, 38);
  s.pat[0][0] = "1-.. ..1- 8-.. 5-..";      // on the maqsum: tonic, octave, fifth
  s.pat[0][1] = "1-.. ..1- 1-.. 5-..";
  s.pat[0][2] = "1-.. ..1- 8-.. b-..";      // with the E flat going back to D
  s.pat[0][3] = "1..1 ..1. 1..1 ..1.";      // break: with the drum
  s.pat[0][4] = "1-.. ..1- 5-.. <-..";      // closing with an approach note
  s.arr[0] = "..aa acacaaae acacaaae bbbcbbbe dddd acacaaae";
  s.tc[T_CHORD] = tcfg(I_OUD, 0.17f, 0.3f, 0.12f, 0.9f, 57);
  s.tc[T_CHORD].strum = 0.012f;
  s.pat[1][0] = "..x. ..o. ..x. ..o.";      // lute strummed on the offbeat
  s.arr[1] = ".... ........ ........ aaaaaaaa .... ........";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.13f, -0.15f, 0.08f, 1.0f, 50);
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  // goblet low stroke, rim, light stroke, tambourine, finger cymbals, frame drum (three tones), claps
  const int dk[ND] = { I_DOUM, I_TEK, I_KA, I_RIQ, I_ZILLS, I_BENDIR, I_CLAP };
  const float dv[ND] = { 0.5f, 0.5f, 0.35f, 0.26f, 0.22f, 0.4f, 0.3f };
  const float dp[ND] = { 0.0f, 0.12f, -0.12f, 0.3f, -0.3f, -0.15f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.25f; s.tom[1] = 1.0f; s.tom[2] = 0.8f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = "..x. ..x. .... x..."; // maqsum
  s.drum[0][DK_HAT] = ".... o... ..o. ..o."; s.drum[0][DK_OHAT] = "o.o. o.o. o.o. o.o.";
  s.drum[1][DK_KICK] = "x... .... x... ...."; s.drum[1][DK_SNARE] = "..x. ..x. .... x.o.";
  s.drum[1][DK_HAT] = "o... o.o. o.o. ..o."; s.drum[1][DK_OHAT] = "o.x. o.o. o.x. o.o."; s.drum[1][DK_TOM] = "2... .... 2... ....";
  s.drum[2][DK_KICK] = "x... ..x. x... ...."; s.drum[2][DK_SNARE] = "..x. .... .... x.x."; // saidi
  s.drum[2][DK_HAT] = ".... o.o. ..o. ...."; s.drum[2][DK_OHAT] = "o.o. o.o. o.o. o.o."; s.drum[2][DK_TOM] = "2... ..2. 2... ....";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = "..x. ..x. ..rr x.R.";  // closing with the roll
  s.drum[3][DK_HAT] = ".... o... .... ...."; s.drum[3][DK_OHAT] = "o.o. o.o. o... ...."; s.drum[3][DK_CRASH] = ".... .... .... ..x.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_TOM] = ".... .... 3... ..2."; // intro
  s.drum[4][DK_CRASH] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x..x ..x. x... ..x."; s.drum[5][DK_SNARE] = "..x. x.rr ..x. rrrr"; // percussion solo
  s.drum[5][DK_HAT] = "o..o .o.. o..o .o.."; s.drum[5][DK_CLAP] = ".... x... .... x..."; s.drum[5][DK_TOM] = "1... .... 1... ....";
  s.drum[6][DK_KICK] = "x... .... x... ...."; s.drum[6][DK_SNARE] = "..x. ..x. .... x.o."; // A'' with handclaps
  s.drum[6][DK_HAT] = "o... o.o. o.o. ..o."; s.drum[6][DK_OHAT] = "o.x. o.o. o.x. o.o."; s.drum[6][DK_TOM] = "2... .... 2... ....";
  s.drum[6][DK_CLAP] = ".... x... .... x...";
  s.drum[7][DK_KICK] = "x... .... x.x. x..."; s.drum[7][DK_SNARE] = "rrrr rrrr RRRR X..."; // end of the break
  s.drum[7][DK_CRASH] = ".... .... .... x..."; s.drum[7][DK_TOM] = "1... 2... 3... ....";
  s.darr = "eeed aaabaaad bbbbbbbd cccccccd fffh gggggggd";
  s.dly_mix = 0.2f; s.dly_fb = 0.28f;
}

static void song_chichenitza(SongSrc& s) {
  // A phrygian (A, B flat, C, D, E, F, G; the melody almost always on the minor pentatonic), 108 BPM:
  // Yucatan jungle. Intro: the conch calls twice over the drone, the ocarina answers with the phrygian
  // sigh (B flat going back to A), the rain stick. A (ocarina over the marimba arpeggios), A' (the
  // marimba takes the melody, the other marimba accompanies on the offbeat), B (the climb to the Castillo:
  // each bar one step higher, two ocarinas in thirds like the double flutes; then the feathered serpent
  // slithers down to A), percussion break (tunkul, handclaps with the echo of the staircase, the marimba
  // answers), A'' (marimba with the ocarina an octave above). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "chichenitza"; s.bpm = 108.0f; s.swing = 0.53f; s.loop = 4; s.key = 9; s.mode = M_PHR; s.gain = 0.745f;
  s.chords =
    "Am | Am | Am | Am |"
    "Am | C | Dm | Bb | Am | C | Dm Bb | Am |"
    "Am | C | Dm | Bb | Am | C | Dm Bb | Am |"
    "F | G | Am | Am | C | Dm | Bb | Am |"
    "Am | Am | Bb | Am |"
    "Am | C | Dm | Bb | Am | C | Dm Bb | Am |";
  s.lead =
    // intro: the ocarina answers the conch
    "r:8 /E5:4 _A5:4 | -:2 _Bb5:2 _A5:4 G5:2 E5:2 D5:4 | r:4 D5:2 E5:2 G5:4 ~A5:4 | G5:3 E5:1 D5:4 r:4 C5:2 D5:2 |"
    // A: ocarina
    "/E5:6 D5:2 E5:2 G5:2 A5:4 | G5:2 A5:2 G5:2 E5:2 D5:4 C5:4 | A5:3 G5:1 F5:2 E5:2 D5:2 C5:2 D5:4 |"
    "D5:4 F5:2 E5:2 ~D5:8 |"
    "/E5:6 D5:2 E5:2 G5:2 A5:4 | C6:2 A5:2 G5:2 E5:2 G5:4 ^A5:4 | D6:3 C6:1 A5:2 F5:2 Bb5:2 _A5:2 F5:4 |"
    "E5:3 D5:1 C5:2 D5:2 A4:8 |"
    // A': the marimba, with repeated notes
    "E5:2 E5:2 E5:1 E5:1 D5:2 E5:2 G5:2 A5:2 A5:2 | G5:2 A5:2 G5:2 E5:2 D5:2 D5:1 E5:1 C5:4 |"
    "A5:2 A5:1 G5:1 F5:2 E5:2 D5:2 C5:2 D5:2 D5:2 | D5:2 D5:1 D5:1 F5:2 E5:2 D5:2 F5:2 Bb5:4 |"
    "E5:2 E5:2 E5:1 E5:1 D5:2 E5:2 G5:2 A5:2 A5:2 | C6:2 C6:1 A5:1 G5:2 E5:2 G5:2 G5:1 A5:1 G5:2 E5:2 |"
    "D6:2 C6:1 A5:1 F5:2 A5:2 F5:2 E5:1 D5:1 F5:2 D5:2 | E5:2 D5:1 C5:1 D5:2 C5:2 A4:6 r:2 |"
    // B: the climb (each bar one step), the top, the descending serpent
    "A4:2 C5:2 F5:2 A5:6 G5:2 F5:2 | B4:2 D5:2 G5:2 B5:6 A5:2 G5:2 | C5:2 E5:2 A5:2 C6:6 B5:2 A5:2 |"
    "D6:2 C6:2 A5:2 C6:2 !E6:8 |"
    "E6:3 D6:1 C6:2 G5:2 C6:4 G5:4 | D6:3 C6:1 A5:2 F5:2 A5:4 D5:4 | F5:2 _E5:1 _F5:1 D5:2 _C5:2 Bb4:4 _A4:4 |"
    "~A4:12 r:4 |"
    // break: the marimba answers the percussion
    "r:12 E5:1 D5:1 C5:1 A4:1 | r:8 A4:1 C5:1 D5:1 E5:1 G5:2 E5:2 | r:12 F5:1 D5:1 Bb4:1 F4:1 |"
    "A4:2 G4:1 E4:1 G4:2 A4:2 G4:2 E4:2 C4:2 D4:2 |"
    // A'': the marimba, the ocarina an octave above
    "E4:6 D4:2 E4:2 G4:2 A4:4 | G4:2 A4:2 G4:2 E4:2 D4:4 C4:4 | A4:3 G4:1 F4:2 E4:2 D4:2 C4:2 D4:4 | D4:4 F4:2 E4:2 D4:8 |"
    "E4:6 D4:2 E4:2 G4:2 A4:4 | C5:2 D5:2 E5:2 D5:2 C5:2 A4:2 G4:4 | D5:3 C5:1 A4:2 F4:2 F4:2 E4:1 D4:1 F4:4 |"
    "E4:3 D4:1 C4:2 D4:2 A3:4 C4:2 D4:2 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.42f, 0.0f, 0.28f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.08f;
  s.tl2 = tcfg(I_MARIMBA, 0.42f, 0.1f, 0.18f, 0.95f, 0);
  s.larr = ".... ........ xxxxxxxx ........ xxxx xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_OCARINA, 0.26f, -0.3f, 0.25f, 0.9f, 0);
  s.tc[T_HARM].glide = 0.08f;
  s.harm = ".... ........ ........ tttttttt .... OOOOOOOO";
  s.tc[T_BASS] = tcfg(I_MARIMBA_BASS, 0.34f, 0.0f, 0.0f, 0.9f, 40);
  s.pat[0][0] = "1-.. ..1- .... 5-..";      // with the deep drum (3 + 3 + 2)
  s.pat[0][1] = "1-.. ..1- .... <-..";      // closing with an approach note
  s.pat[0][2] = "1------- 5-------";        // the climb
  s.pat[0][3] = "1-.. 5-.. 1-.. 5-..";      // the serpent
  s.pat[0][4] = "1--- .... .... ....";      // break
  s.pat[0][5] = "1---------------";         // intro
  s.arr[0] = "..ff aaaaaaab aaaaaaab ccccdddb eeee aaaaaaab";
  s.tc[T_CHORD] = tcfg(I_MARIMBA, 0.16f, 0.25f, 0.1f, 0.8f, 60);
  s.tc[T_CHORD].ring = 1;
  s.pat[1][0] = "..x. .ox. ..x. .ox.";      // the second marimba on the offbeat
  s.arr[1] = ".... ........ aaaaaaaa ........ .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.13f, -0.1f, 0.08f, 1.0f, 52);
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ ........ ........ aaaa ........";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.19f, -0.25f, 0.2f, 0.9f, 55);
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0-2-13-20-2-13-2";
  s.pat[3][1] = "0-1-2-3-4-3-2-1-";         // the climb
  s.pat[3][2] = "5-4-3-2-1-2-3-4-";         // the descent
  s.arr[3] = ".... aaaaaaaa ........ bbbbcccc .... ........";
  // deep drum, turtle shell, rattle, conch, rain stick, tunkul (C, A, E), handclaps with the echo
  const int dk[ND] = { I_HUEHUETL, I_TURTLE, I_SONAJA, I_CONCH, I_RAINSTICK, I_TUNKUL, I_CLAP_ECO };
  const float dv[ND] = { 0.38f, 0.6f, 0.34f, 0.5f, 0.28f, 0.26f, 0.7f };
  const float dp[ND] = { 0.0f, 0.15f, 0.3f, -0.05f, -0.25f, -0.15f, 0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.189f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "X... ..x. .... x..."; s.drum[0][DK_SNARE] = ".... x... .... x..."; // A
  s.drum[0][DK_HAT] = "x.o. x.ox x.o. x.ox"; s.drum[0][DK_TOM] = "..1. 2..1 ..1. 2.2.";
  s.drum[1][DK_KICK] = "X... ..x. x.x. x..."; s.drum[1][DK_SNARE] = ".... x... .... ...."; // phrase end
  s.drum[1][DK_HAT] = "x.o. x.ox x.o. ...."; s.drum[1][DK_TOM] = "..1. 2..1 1212 3.3."; s.drum[1][DK_CRASH] = ".... .... x... ....";
  s.drum[2][DK_KICK] = "X... ..x. ..x. x..."; s.drum[2][DK_SNARE] = ".... x..o .... x..."; // A' and A''
  s.drum[2][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[2][DK_TOM] = "1.2. .12. 1.2. .21.";
  s.drum[3][DK_KICK] = "X... .... x... ...."; s.drum[3][DK_SNARE] = ".... .... x... ...."; // the climb
  s.drum[3][DK_HAT] = "x... x... x... x..."; s.drum[3][DK_TOM] = "3.3. 2.2. 1.1. 1.1.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_OHAT] = "x... .... .... ...."; // intro
  s.drum[4][DK_TOM] = ".... .... 2... 2.1."; s.drum[4][DK_CRASH] = ".... .... x... ....";
  s.drum[5][DK_KICK] = "X... ..x. ..x. x.x."; s.drum[5][DK_HAT] = ".... x.o. x.o. xoxo"; // restart
  s.drum[5][DK_TOM] = "2.1. 2.1. 2.12 1212"; s.drum[5][DK_CRASH] = ".... .... x... ....";
  s.drum[6][DK_KICK] = "X... .... x... ...."; s.drum[6][DK_HAT] = "..o. ..o. ..o. ..o."; // break
  s.drum[6][DK_TOM] = "..1. 2.2. ..1. 2.1."; s.drum[6][DK_CLAP] = "x... .... x... ....";
  s.drum[7][DK_KICK] = "X... .... .... ...."; s.drum[7][DK_TOM] = "1.2. 3... .... ...."; // the serpent reaches A
  s.drum[7][DK_OHAT] = ".... .... x... ...."; s.drum[7][DK_CRASH] = "x... .... .... ....";
  s.darr = "eeff aaaaaaab cccccccb dddddddh gggf cccccccb";
  s.dly_mix = 0.22f; s.dly_fb = 0.3f;
}

static void song_muraglia(SongSrc& s) {
  // G pentatonic (gong mode: G A B D E), 104 BPM. Intro with the zither and the big gong, A (two-string
  // fiddle), A' (bamboo flute with the zither an octave below), B (E, the yu mode: fiddle and flute answer
  // each other every two bars, the zither plays arpeggios), drums and gongs break, A'' (fiddle with the zither).
  // 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "muraglia"; s.bpm = 104.0f; s.swing = 0.5f; s.loop = 4; s.key = 7; s.mode = M_MAJ; s.gain = 0.92f;
  s.chords =
    "G6 | G6 | Em7 | D |"
    "G6 | Em7 | Cmaj7 | D | G6 | Em7 | Am7 D | G6 |"
    "G6 | Em7 | Cmaj7 | D | G6 | Em7 | Am7 D | G6 |"
    "Em | Em | Am7 | D | Em | Cmaj7 | Bm7 | Em |"
    "G6 | Em7 | Cmaj7 | D |"
    "G6 | Em7 | Cmaj7 | D | G6 | Em7 | Am7 D | G6 |";
  s.lead =
    // intro
    "r:8 /D5:8 | _E5:4 D5:4 B4:8 | /E5:6 G5:2 A5:4 G5:4 | ^A5:8 r:4 A4:2 B4:2 |"
    // A: fiddle
    "D5:3 E5:1 G5:2 E5:2 D5:4 B4:4 | /E5:4 G5:2 A5:2 G5:2 E5:2 D5:4 | E5:3 G5:1 A5:2 G5:2 E5:4 G5:4 |"
    "A5:6 _B5:2 A5:4 D5:4 |"
    "D5:3 E5:1 G5:2 A5:2 B5:4 A5:2 G5:2 | E6:4 D6:2 B5:2 A5:4 G5:4 | A5:2 G5:2 E5:2 G5:2 ^A5:4 D5:4 |"
    "G5:10 r:2 A4:2 B4:2 |"
    // A': bamboo flute
    "D5:2 D5:1 E5:1 G5:2 E5:2 D5:2 B4:2 D5:4 | E5:2 E5:1 G5:1 A5:2 G5:2 E5:2 D5:2 E5:4 |"
    "G5:3 A5:1 G5:2 E5:2 D5:2 E5:2 G5:4 | ~A5:8 B5:2 A5:2 F#5:2 E5:2 |"
    "D5:2 G5:2 A5:2 B5:2 D6:4 B5:2 A5:2 | E6:3 D6:1 B5:2 D6:2 E6:4 G5:4 |"
    "A5:2 B5:2 A5:2 G5:2 E5:2 G5:2 A5:4 | G5:8 r:8 |"
    // B: fiddle and flute answer each other
    "B4:4 E5:4 G5:3 A5:1 G5:4 | /B5:6 A5:2 G5:2 E5:2 D5:4 | A5:3 B5:1 D6:2 E6:2 D6:4 B5:4 | D6:3 B5:1 A5:4 D5:8 |"
    "G5:4 E5:2 G5:2 A5:4 B5:4 | ^E6:4 D6:2 B5:2 G5:4 E5:4 | D6:3 B5:1 A5:2 B5:2 D6:4 B5:4 | ~E6:8 B5:4 E5:4 |"
    // break
    "r:16 | r:16 | r:16 | r:12 A4:2 B4:2 |"
    // A''
    "D5:3 E5:1 G5:2 E5:2 D5:4 B4:4 | /E5:4 G5:2 A5:2 G5:2 E5:2 D5:4 | E5:3 G5:1 A5:2 G5:2 E5:4 G5:4 |"
    "A5:6 _B5:2 A5:4 D5:4 |"
    "D5:3 E5:1 G5:2 A5:2 B5:4 D6:4 | E6:4 D6:2 B5:2 A5:2 B5:2 G5:4 | A5:2 G5:2 E5:2 G5:2 A5:3 B5:1 A5:2 F#5:2 |"
    "G5:10 r:2 A4:2 B4:2 |";
  s.tc[T_LEAD] = tcfg(I_ERHU, 0.4f, 0.0f, 0.25f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.1f;
  s.tl2 = tcfg(I_DIZI, 0.36f, 0.12f, 0.25f, 0.88f, 0);
  s.tl2.glide = 0.06f;
  s.larr = ".... ........ xxxxxxxx ..xx..xx .... ........";
  s.tc[T_HARM] = tcfg(I_GUZHENG, 0.3f, -0.3f, 0.25f, 0.95f, 0);
  s.harm = ".... ........ oooooooo ........ .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.28f, 0.0f, 0.0f, 0.9f, 43);
  s.pat[0][0] = "1------. 5------.";
  s.pat[0][1] = "1-----.. 5---1-..";
  s.pat[0][2] = "1-..1-.. 1-..5-..";
  s.pat[0][3] = "1------. 1------.";      // two chords in the bar
  s.arr[0] = "..aa aaaaaada aaaaaada bbbbbbbb cccc aaaaaada";
  s.tc[T_ARP] = tcfg(I_GUZHENG, 0.27f, 0.25f, 0.3f, 0.95f, 55);
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0-1-2-3-4-3-2-1-";
  s.pat[3][1] = "0123 4567 8765 4321";     // glissando up and down
  s.pat[3][2] = "0-2-4-2-1-3-5-3-";
  s.arr[3] = "baab aaaaaaaa ........ cccccccc bbbb ........";
  s.tc[T_PAD] = tcfg(I_WARM, 0.1f, -0.2f, 0.15f, 1.0f, 52);
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ ........ aaaaaaaa .... ........";
  // drum, small gong, wood block, cymbals, big gong, tuned blocks, wooden beater
  const int dk[ND] = { I_TANGGU, I_GONG, I_BLOCK, I_BO, I_GONG_BIG, I_BLOCK, I_BOMBO_RIM };
  const float dv[ND] = { 0.3f, 0.28f, 0.4f, 0.22f, 0.35f, 0.38f, 0.3f };
  const float dp[ND] = { 0.0f, 0.2f, -0.25f, 0.3f, -0.1f, 0.1f, -0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.0f; s.tom[1] = 0.8f; s.tom[2] = 0.62f;
  s.drum[0][DK_KICK] = "x... .... x.x. ...."; s.drum[0][DK_HAT] = "o.o. o.o. o.o. o.o."; s.drum[0][DK_SNARE] = ".... .... .... x...";
  s.drum[1][DK_KICK] = "x... .... x.x. ...."; s.drum[1][DK_HAT] = "o.o. o.o. o.o. o.o."; s.drum[1][DK_SNARE] = ".... .... .... x...";
  s.drum[1][DK_CLAP] = "..x. ..x. ..x. ..x.";
  s.drum[2][DK_KICK] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... 2... 1.1. 2..."; s.drum[2][DK_SNARE] = ".... .... .... x...";
  s.drum[3][DK_KICK] = "x.x. x... x.x. x..."; s.drum[3][DK_SNARE] = ".... x... .... x..."; s.drum[3][DK_OHAT] = ".... x... .... x...";
  s.drum[3][DK_TOM] = "1.2. 1.2. 1.2. 3.3.";
  s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_KICK] = ".... .... .... x.x.";
  s.drum[5][DK_KICK] = "x... x... rrrr RRRR"; s.drum[5][DK_OHAT] = ".... .... .... ..x.";
  s.drum[6][DK_KICK] = "x... .... x.x. ...."; s.drum[6][DK_HAT] = "o.o. o.o. o.o. o.o."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_OHAT] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x.x. x.x. xxxx XXXX"; s.drum[7][DK_SNARE] = ".... x... .... x..."; s.drum[7][DK_OHAT] = "x... x... x.x. X...";
  s.drum[7][DK_TOM] = "1.2. 1.2. 3333 ....";
  s.darr = "eccf gaaaaaaf gbbbbbbf cccccccf dddh gbbbbbbf";
  s.dly_mix = 0.25f; s.dly_fb = 0.32f;
}

static void song_colosseo(SongSrc& s) {
  // B minor (harmonic minor: A sharp over F sharp), 142 BPM. Horn call over the timpani, A (horn fanfare over
  // the string ostinato), A' (with the horns in thirds and the crowd's handclaps), B (the choir sings, darker),
  // "arena" break (drums, handclaps, anvil), A'' (horns in octaves and the choir). 40 bars, loop from bar 5:
  // tense but cheerful.
  src_defaults(s);
  s.name = "colosseo"; s.bpm = 142.0f; s.swing = 0.5f; s.loop = 4; s.key = 11; s.mode = M_HMIN; s.gain = 0.75f;
  s.chords =
    "Bm | Bm | G | F# |"
    "Bm | G | A | F# | Bm | G | Em F# | Bm |"
    "Bm | G | A | F# | Bm | G | Em F# | Bm |"
    "G | A | Bm | Bm | G | A | F# | F#7 |"
    "Bm | Bm | G | F# |"
    "Bm | G | A | F# | Bm | G | Em F# | Bm |";
  s.lead =
    // call
    "r:8 F#4:1 F#4:1 F#4:2 B4:4 | D5:6 C#5:2 B4:4 F#4:4 | r:8 G4:1 G4:1 G4:2 D5:4 | C#5:8 A#4:4 F#4:4 |"
    // A
    "!B4:2 B4:1 B4:1 D5:2 F#5:6 E5:2 D5:2 | E5:3 D5:1 B4:2 G4:2 B4:4 D5:4 | C#5:2 C#5:1 C#5:1 E5:2 A5:6 G5:2 F#5:2 |"
    "F#5:4 E5:2 C#5:2 A#4:4 F#4:4 |"
    "!B4:2 B4:1 B4:1 D5:2 F#5:6 E5:2 D5:2 | G5:3 F#5:1 E5:2 D5:2 B4:4 G5:4 | E5:2 F#5:2 G5:2 E5:2 F#5:3 E5:1 C#5:2 A#4:2 |"
    "B4:12 r:4 |"
    // A'
    "!B4:2 B4:1 B4:1 D5:2 F#5:6 E5:2 D5:2 | E5:3 D5:1 B4:2 G4:2 B4:4 D5:4 | C#5:2 C#5:1 C#5:1 E5:2 A5:6 G5:2 F#5:2 |"
    "F#5:4 E5:2 C#5:2 A#4:4 F#4:4 |"
    "!B4:2 B4:1 B4:1 D5:2 F#5:4 A5:2 B5:4 | B5:3 A5:1 G5:2 F#5:2 G5:4 D5:4 | E5:2 G5:2 B5:2 G5:2 F#5:4 C#5:4 |"
    "B4:8 r:4 F#4:2 A#4:2 |"
    // B: the choir
    "D5:8 B4:8 | C#5:8 E5:8 | F#5:12 E5:4 | D5:16 | G5:8 F#5:4 E5:4 | E5:8 A5:8 | A#5:8 C#6:4 A#5:4 | F#5:16 |"
    // arena break
    "r:16 | r:16 | r:8 G4:1 G4:1 G4:2 D5:4 | C#5:4 A#4:4 F#4:2 F#4:1 F#4:1 A#4:2 C#5:2 |"
    // A''
    "!B4:2 B4:1 B4:1 D5:2 F#5:6 E5:2 D5:2 | E5:3 D5:1 B4:2 G4:2 B4:4 D5:4 | C#5:2 C#5:1 C#5:1 E5:2 A5:6 G5:2 F#5:2 |"
    "F#5:4 E5:2 C#5:2 A#4:4 F#4:4 |"
    "!B4:2 B4:1 B4:1 D5:2 F#5:4 A5:2 B5:4 | B5:3 A5:1 G5:2 F#5:2 G5:4 D5:4 | E5:2 G5:2 B5:2 G5:2 F#5:4 C#5:4 |"
    "B4:8 r:4 F#4:2 A#4:2 |";
  s.tc[T_LEAD] = tcfg(I_BUCCINA, 0.42f, 0.0f, 0.2f, 0.85f, 0);
  s.tl2 = tcfg(I_CHOIR, 0.4f, 0.0f, 0.25f, 0.95f, 0);
  s.larr = ".... ........ ........ xxxxxxxx .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.3f, -0.3f, 0.15f, 0.85f, 0);
  s.harm = ".... ........ tttttttt ........ .... oooooooo";
  s.tc[T_BASS] = tcfg(I_TUBA, 0.3f, 0.0f, 0.0f, 0.85f, 40);
  s.pat[0][0] = "1--- ..1- 5--- ..1-";
  s.pat[0][1] = "1------- 5-------";
  s.pat[0][2] = "1-1- 1-1- 1-1- 1-1-";
  s.pat[0][3] = "1--- ..1- 1--- ..1-";      // two chords in the bar
  s.arr[0] = "aaaa aaaaaada aaaaaada bbbbbbbb cccc aaaaaada";
  s.tc[T_CHORD] = tcfg(I_HORN, 0.2f, 0.25f, 0.12f, 0.6f, 59);
  s.pat[1][0] = "x... ..x. .... x...";
  s.pat[1][1] = "x------- x-------";
  s.arr[1] = ".... ........ aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.14f, -0.2f, 0.2f, 1.0f, 54);
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ ........ ........ aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.2f, 0.3f, 0.1f, 0.9f, 59);
  s.pat[3][0] = "0102 0201 0102 0201";      // string ostinato
  s.pat[3][1] = "0-1-2-1-0-1-2-1-";
  s.pat[3][2] = "0-0-1-0-2-0-1-0-";
  s.arr[3] = "..cc cccccccc aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  // war drum, military snare drum, tambourine, anvil, cymbal, timpani (B, F sharp, D), handclaps
  const int dk[ND] = { I_WARDRUM, I_SNARE_MIL, I_RIQ, I_ANVIL, I_CYMBAL, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.4f, 0.5f, 0.16f, 0.25f, 0.28f, 0.32f, 0.3f };
  const float dp[ND] = { 0.0f, 0.1f, 0.3f, -0.25f, -0.2f, -0.1f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.0f; s.tom[1] = 0.749f; s.tom[2] = 1.189f;
  s.drum[0][DK_KICK] = "x... ..x. x... ..x."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_TOM] = "1... .... 2... ....";
  s.drum[1][DK_KICK] = "x... ..x. x... ..x."; s.drum[1][DK_SNARE] = ".... x..o .... x..."; s.drum[1][DK_TOM] = "1... .... 2... ....";
  s.drum[1][DK_CLAP] = ".... x... .... x...";
  s.drum[2][DK_KICK] = "x... .... x... ...."; s.drum[2][DK_TOM] = "1... ..1. 2... ....";
  s.drum[3][DK_KICK] = "x.x. .... x.x. ...."; s.drum[3][DK_CLAP] = ".... x... .... x..."; s.drum[3][DK_OHAT] = "x... .... .... ....";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_TOM] = "1... .... .... ....";
  s.drum[5][DK_KICK] = "x... ..x. x... x..."; s.drum[5][DK_SNARE] = "..x. ..x. rrrr RRRR"; s.drum[5][DK_TOM] = "1... .... .... ....";
  s.drum[6][DK_KICK] = "x... ..x. x... ..x."; s.drum[6][DK_SNARE] = ".... x... .... x..."; s.drum[6][DK_TOM] = "1... .... 2... ....";
  s.drum[6][DK_CRASH] = "x... .... .... ...."; s.drum[6][DK_CLAP] = ".... x... .... x...";
  s.drum[7][DK_KICK] = "x... .... .... x..."; s.drum[7][DK_TOM] = "aaaa aaaa aaaa aaaa"; s.drum[7][DK_OHAT] = ".... .... .... x...";
  s.darr = "eeeh gaaaaaaf gbbbbbbf cccccccf dddh gbbbbbbf";
  s.dly_mix = 0.16f; s.dly_fb = 0.25f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "scorpione",           0xD358D8EDu, 0.5973368f, 236 },
  { "arciere",             0x9ADBDF8Au, 1.371025f,  248 },
  { "freccia_a_terra",     0x930B7071u, 1.304864f,  492 },
  { "scarabei",            0x1FB19E26u, 0.726403f,  263 },
  { "guerriero",           0x51C545EEu, 1.283243f,  272 },
  { "gladiatore",          0xEC1425B3u, 1.879649f,  287 },
  { "giavellotto",         0x900C371Eu, 1.210488f,  305 },
  { "spadata",             0x4D799111u, 1.613693f,  320 },
  { "passo_gladiatore",    0x53AF0F1Bu, 1.701895f,  534 },
  { "spada_alzata",        0xD7C4E013u, 1.022414f,  543 },
  { "fendente",            0xD35FF708u, 0.9007424f, 552 },
  { "carica_scudo",        0x1B4B11BCu, 1.291694f,  567 },
  { "scudo_contro_muro",   0x78654C85u, 2.251131f,  594 },
  { "cenote",              0x1EBAD247u, 1.964726f,  504 },
};

void sounds_terra(SoundFile& f) {
  f.name = "sounds/terra.cpp";
  define_sounds(f.snd);
  f.song[MUS_PIRAMIDI] = song_piramidi;
  f.song[MUS_CHICHENITZA] = song_chichenitza;
  f.song[MUS_MURAGLIA] = song_muraglia;
  f.song[MUS_COLOSSEO] = song_colosseo;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

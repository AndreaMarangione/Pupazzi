// Sounds common to the whole game: heroes (shots, specials, movement, bombs, life), the generic
// monster sounds (hit, defeated), the world (crates, capsule, gates, zones, stars), the menus, the
// zone tasks and mini-bosses, the hero levels; the music instruments; the title and victory tunes.
// The sounds of a planet's own creatures and its tunes are in its file (sounds/terra.cpp...).
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  const float D5 = 587.33f, FS5 = 739.99f, A5 = 880.0f, D6 = 1174.66f, A4 = 440.0f, FS4 = 369.99f, D4 = 293.66f;

  // --- players: normal shots (frequent: low and short) ---
  // ASTRO, the big gun: bursts of three shots 4 frames apart: short, full-bodied energy shot
  defsnd(S[SND_BULLET], "blaster", -15.0f, PR_LOW, 4, 0.04f, 0.025f);
  lay(W_PULSE).width(0.3f).env(0.001f, 0.005f, 0.036f, 2).hz(900.0f, 230.0f, 0.04f, P_FAST).lp(3600.0f, 900.0f, 1.1f, 0.036f)
      .gain(0.7f);
  lay(W_SINE).env(0.001f, 0.008f, 0.032f, 2).hz(190.0f, 75.0f, 0.036f, P_OUT).gain(0.85f);

  // MOCHI, five moon crystal shards: a "ting", more random tings (grains: each throw sounds a bit different) and
  // a swish
  defsnd(S[SND_SHARD], "cristalli", -15.0f, PR_LOW, 3, 0.05f, 0.03f);
  lay(W_NOISE).env(0.008f, 0.0f, 0.08f, 2).bp(1400.0f, 3000.0f, 1.5f, 0.08f).gain(0.6f);
  lay(W_SINE).env(0.001f, 0.0f, 0.08f, 3).hz(2350.0f).gain(0.35f);
  lay(W_GRAIN).at(0.012f).hz(2400.0f, 3400.0f).grain(70.0f, 0.03f).env(0.002f, 0.04f, 0.045f, 2).gain(0.3f);

  // MARZIO, three dry ice balls: cold puff, a small thud, frost sizzle
  defsnd(S[SND_FROST], "ghiaccio_secco", -15.0f, PR_LOW, 3, 0.05f, 0.03f);
  lay(W_NOISE).env(0.006f, 0.01f, 0.065f, 2).lp(5000.0f, 1600.0f, 0.8f, 0.06f).gain(0.75f);
  lay(W_SINE).env(0.002f, 0.005f, 0.06f, 2).hz(320.0f, 150.0f, 0.06f, P_OUT).gain(0.4f);
  lay(W_CRACK).hz(500.0f).env(0.003f, 0.01f, 0.06f, 2).bp(3400.0f, 3000.0f, 1.5f).gain(0.8f);

  // flame: a single voice that stays on as long as requests keep coming (every 4-6 frames)
  defsnd(S[SND_FLAME], "fiamma", -17.0f, PR_LOW, 3, 0.0f, 0.0f);
  S[SND_FLAME].flags = SF_LOOP; S[SND_FLAME].keep = 0.13f;
  lay(W_NOISE).env(0.03f, 0.0f, 0.05f, 2).sus(1.0f, 0.16f).lp(1400.0f, 1400.0f, 0.6f);
  lay(W_NOISE).env(0.04f, 0.0f, 0.05f, 2).sus(1.0f, 0.18f).bp(520.0f, 520.0f, 0.7f).gain(1.3f);
  lay(W_CRACK).hz(45.0f).env(0.02f, 0.0f, 0.05f, 2).sus(1.0f, 0.12f).bp(2600.0f, 2600.0f, 1.5f).gain(2.2f);
  lay(W_NOISE).opt(LF_ONESHOT).env(0.01f, 0.02f, 0.14f, 2).bp(500.0f, 1600.0f, 1.2f, 0.12f).gain(0.9f);

  // --- players: specials ---
  defsnd(S[SND_LAVA], "lava", -14.0f, PR_MID, 4, 0.06f, 0.03f);
  lay(W_SINE).env(0.003f, 0.03f, 0.05f, 2).hz(170.0f, 520.0f, 0.07f, P_OUT).gain(0.9f);
  lay(W_SINE).at(0.07f).env(0.004f, 0.01f, 0.12f, 2).hz(500.0f, 240.0f, 0.12f, P_OUT).gain(0.8f);
  lay(W_FM).env(0.003f, 0.03f, 0.12f, 2).hz(300.0f, 200.0f).fm(0.5f, 2.5f, 0.2f).gain(0.25f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.04f, 2).lp(1500.0f, 800.0f).gain(0.2f);

  // ASTRO, three mini-rockets: ignition, three whooshes starting one after the other, the sizzle of the engines
  defsnd(S[SND_ROCKET], "razzi", -12.0f, PR_MID, 2, 0.04f, 0.05f);
  lay(W_SINE).env(0.002f, 0.01f, 0.09f, 2).hz(140.0f, 55.0f, 0.06f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.07f, 2).lp(3500.0f, 700.0f, 0.8f, 0.06f).gain(0.8f);
  for (int k = 0; k < 3; ++k)
    lay(W_NOISE).at(0.02f + 0.05f * (float)k).env(0.03f, 0.02f, 0.25f, 2)
        .bp(700.0f + 60.0f * (float)k, 2600.0f - 150.0f * (float)k, 2.2f, 0.25f).ccurve(P_OUT).gain(1.4f);
  lay(W_CRACK).hz(220.0f, 90.0f).env(0.01f, 0.1f, 0.25f, 2).bp(2400.0f, 1500.0f, 1.2f).gain(1.2f);

  // MOCHI, the moon leap: a rising spring, a swish and a "ting" at the top
  defsnd(S[SND_LEAP], "balzo_lunare", -11.0f, PR_MID, 2, 0.02f, 0.05f);
  lay(W_TRI).env(0.004f, 0.1f, 0.22f, 2).hz(180.0f, 760.0f, 0.3f, P_IN).vib(11.0f, 1.5f).opt(LF_VIBENV);
  lay(W_SINE).env(0.004f, 0.1f, 0.22f, 2).hz(360.0f, 1520.0f, 0.3f, P_IN).vib(11.0f, 1.5f).opt(LF_VIBENV).gain(0.25f);
  lay(W_NOISE).env(0.05f, 0.05f, 0.2f, 2).bp(500.0f, 2500.0f, 1.4f, 0.3f).gain(0.35f);
  lay(W_FM).at(0.22f).env(0.002f, 0.0f, 0.2f, 3).hz(1760.0f).fm(2.0f, 0.6f, 0.0f).gain(0.25f);

  defsnd(S[SND_SLAM], "schianto", -8.0f, PR_HIGH, 2, 0.03f, 0.05f);
  lay(W_SINE).env(0.001f, 0.02f, 0.36f, 2).hz(140.0f, 40.0f, 0.12f, P_FAST).gain(0.55f);
  lay(W_NOISE).env(0.001f, 0.005f, 0.13f, 2).lp(3500.0f, 700.0f, 0.8f, 0.1f).gain(1.4f);
  lay(W_CRACK).hz(320.0f, 120.0f).env(0.002f, 0.03f, 0.24f, 2).bp(2400.0f, 1800.0f, 1.2f).gain(2.6f);
  lay(W_SNOISE).hz(130.0f, 80.0f).env(0.005f, 0.05f, 0.34f, 2).gain(0.25f);
  lay(W_SAW).env(0.001f, 0.02f, 0.3f, 2).hz(130.0f, 50.0f, 0.15f, P_OUT).lp(1000.0f, 300.0f, 1.0f, 0.25f).gain(0.4f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.25f, 2).bp(420.0f, 300.0f, 0.8f).gain(1.4f);
  lay(W_FM).at(0.03f).env(0.002f, 0.0f, 0.3f, 3).hz(1567.98f).fm(2.76f, 0.6f, 0.0f).gain(0.2f);   // the ring of shards

  // MARZIO, the frozen sandstorm around him: gusts of wind (the filter follows the envelope) and ice grains
  defsnd(S[SND_BLIZZARD], "tempesta_gelata", -14.0f, PR_MID, 2, 0.0f, 0.1f);
  lay(W_NOISE).env(0.35f, 0.3f, 0.9f, 2).bp(450.0f, 1500.0f, 3.5f).opt(LF_CENV).gain(1.4f);
  lay(W_NOISE).at(0.15f).env(0.5f, 0.2f, 0.8f, 2).bp(900.0f, 2600.0f, 5.0f).opt(LF_CENV).gain(0.6f);
  lay(W_GRAIN).hz(1800.0f, 4200.0f).grain(60.0f, 0.012f).env(0.2f, 0.5f, 0.6f, 2).gain(0.2f);

  defsnd(S[SND_ERUPT], "eruzione", -10.0f, PR_HIGH, 2, 0.02f, 0.1f);
  lay(W_SNOISE).hz(95.0f, 60.0f).env(0.04f, 0.15f, 0.4f, 2).gain(0.45f);
  lay(W_SINE).env(0.02f, 0.1f, 0.45f, 2).hz(70.0f, 45.0f).gain(0.3f);
  lay(W_NOISE).env(0.03f, 0.12f, 0.4f, 2).bp(420.0f, 300.0f, 0.8f).gain(1.8f);
  lay(W_CRACK).hz(70.0f, 40.0f).env(0.05f, 0.15f, 0.35f, 2).bp(1400.0f, 1000.0f, 1.2f).gain(2.5f);
  lay(W_SAW).env(0.03f, 0.15f, 0.4f, 2).hz(85.0f, 60.0f).lp(800.0f, 500.0f, 1.2f).vib(7.0f, 0.5f).gain(0.4f);

  defsnd(S[SND_SPECIAL_READY], "speciale_pronto", -11.0f, PR_HIGH, 2, 0.0f, 0.1f);
  lay(W_FM).env(0.002f, 0.01f, 0.16f, 3).hz(A5).fm(2.0f, 1.2f, 0.0f);
  lay(W_FM).at(0.09f).env(0.002f, 0.01f, 0.2f, 3).hz(D6).fm(2.0f, 1.2f, 0.0f);

  // --- players: movement, bombs, life ---
  defsnd(S[SND_JUMP], "salto", -16.0f, PR_LOW, 3, 0.04f, 0.03f);
  lay(W_PULSE).width(0.5f).env(0.003f, 0.02f, 0.09f, 2).hz(260.0f, 560.0f, 0.08f, P_OUT).lp(1800.0f, 1800.0f, 0.7f).gain(0.55f);
  lay(W_SINE).env(0.003f, 0.02f, 0.09f, 2).hz(260.0f, 560.0f, 0.08f, P_OUT).gain(0.6f);

  defsnd(S[SND_LAND], "atterraggio", -22.0f, PR_LOW, 3, 0.05f, 0.03f);
  lay(W_SINE).env(0.001f, 0.005f, 0.05f, 3).hz(150.0f, 70.0f, 0.04f, P_OUT);
  lay(W_NOISE).env(0.001f, 0.0f, 0.03f, 2).lp(900.0f, 400.0f).gain(0.9f);

  defsnd(S[SND_TRAMP], "trampolino", -10.0f, PR_MID, 3, 0.03f, 0.05f);
  lay(W_TRI).env(0.002f, 0.05f, 0.38f, 2).hz(160.0f, 520.0f, 0.22f, P_OUT).vib(13.0f, 1.3f).opt(LF_VIBENV);
  lay(W_FM).env(0.002f, 0.02f, 0.25f, 2).hz(160.0f, 520.0f, 0.22f, P_OUT).fm(3.01f, 1.6f, 0.0f).gain(0.35f);
  lay(W_SINE).env(0.001f, 0.0f, 0.06f, 2).hz(120.0f, 70.0f).gain(0.5f);

  defsnd(S[SND_BOMB_DROP], "bomba_giu", -13.0f, PR_MID, 3, 0.03f, 0.05f);
  lay(W_FM).env(0.001f, 0.005f, 0.12f, 3).hz(330.0f, 300.0f).fm(1.41f, 3.0f, 0.5f).gain(0.9f);
  lay(W_SINE).env(0.001f, 0.005f, 0.08f, 2).hz(180.0f, 90.0f, 0.06f, P_OUT).gain(0.6f);
  lay(W_NOISE).at(0.03f).env(0.02f, 0.1f, 0.35f, 2).bp(4000.0f, 3500.0f, 1.5f).gain(0.2f);
  lay(W_CRACK).at(0.03f).hz(50.0f, 30.0f).env(0.02f, 0.1f, 0.35f, 2).bp(4200.0f, 4200.0f, 2.0f).gain(0.6f);

  defsnd(S[SND_EXPLODE], "esplosione", -6.0f, PR_TOP, 3, 0.04f, 0.05f);
  lay(W_NOISE).env(0.001f, 0.02f, 0.55f, 2).lp(5000.0f, 350.0f, 0.8f, 0.45f).ccurve(P_OUT).gain(1.6f);
  lay(W_SINE).env(0.002f, 0.03f, 0.6f, 2).hz(110.0f, 35.0f, 0.35f, P_OUT).gain(0.45f);
  lay(W_SNOISE).hz(70.0f, 30.0f).env(0.03f, 0.1f, 0.75f, 2).gain(0.3f);
  lay(W_CRACK).at(0.04f).hz(140.0f, 30.0f).env(0.01f, 0.05f, 0.5f, 2).bp(1800.0f, 900.0f, 1.0f).gain(2.2f);
  lay(W_SAW).env(0.002f, 0.03f, 0.5f, 2).hz(120.0f, 40.0f, 0.4f, P_OUT).lp(1200.0f, 300.0f, 1.0f, 0.4f).gain(0.45f);
  lay(W_NOISE).env(0.002f, 0.08f, 0.6f, 2).bp(400.0f, 250.0f, 0.8f).gain(1.6f);

  defsnd(S[SND_EXPLODE_SMALL], "esplosione_piccola", -11.0f, PR_HIGH, 3, 0.05f, 0.04f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.26f, 2).lp(3500.0f, 450.0f, 0.8f).ccurve(P_OUT).gain(1.5f);
  lay(W_SINE).env(0.002f, 0.01f, 0.26f, 2).hz(160.0f, 55.0f, 0.2f, P_OUT).gain(0.45f);
  lay(W_SNOISE).hz(90.0f, 50.0f).env(0.01f, 0.05f, 0.28f, 2).gain(0.25f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.25f, 2).bp(450.0f, 300.0f, 0.8f).gain(1.2f);

  defsnd(S[SND_PICK_TALISMAN], "talismano", -11.0f, PR_HIGH, 2, 0.0f, 0.08f);
  {
    const float f[4] = { D5, FS5, A5, D6 };
    for (int k = 0; k < 4; ++k) lay(W_FM).at(0.06f * (float)k).env(0.002f, 0.01f, 0.17f, 3).hz(f[k]).fm(2.0f, 1.0f, 0.0f)
        .gain(0.8f);
  }
  lay(W_GRAIN).hz(3000.0f, 6000.0f).grain(35.0f, 0.035f).env(0.01f, 0.2f, 0.12f, 2).gain(0.18f);

  defsnd(S[SND_PICK_BOMB], "bomba_presa", -13.0f, PR_MID, 2, 0.02f, 0.05f);
  lay(W_NOISE).env(0.001f, 0.005f, 0.04f, 2).bp(900.0f, 700.0f, 2.0f).gain(0.9f);
  lay(W_SINE).env(0.001f, 0.005f, 0.06f, 2).hz(230.0f, 150.0f, 0.05f, P_OUT).gain(0.7f);
  lay(W_PULSE).at(0.07f).width(0.5f).env(0.001f, 0.0f, 0.012f, 2).hz(1900.0f).lp(4000.0f, 4000.0f).gain(0.4f);
  lay(W_NOISE).at(0.07f).env(0.001f, 0.0f, 0.01f, 2).bp(3000.0f, 3000.0f, 1.5f).gain(0.5f);

  // Crate power-ups (0.5.4): each one has its own color in the sound too.
  defsnd(S[SND_POWER_SPEED], "bonus_velocita", -11.0f, PR_HIGH, 2, 0.0f, 0.1f);   // rising swish and fast arpeggio
  lay(W_NOISE).env(0.02f, 0.05f, 0.18f, 2).bp(800.0f, 5000.0f, 2.0f, 0.22f).gain(0.6f);
  {
    const float f[4] = { 659.25f, 830.61f, 987.77f, 1318.51f };
    for (int k = 0; k < 4; ++k) lay(W_FM).at(0.04f * (float)k).env(0.002f, 0.01f, 0.12f, 3).hz(f[k]).fm(2.0f, 1.2f, 0.0f).gain(0.7f);
  }

  defsnd(S[SND_POWER_FURY], "bonus_furia", -10.0f, PR_HIGH, 2, 0.0f, 0.1f);       // low growl and dry chord
  lay(W_SAW).env(0.005f, 0.08f, 0.25f, 2).hz(110.0f, 82.4f, 0.3f).lp(300.0f, 1800.0f, 2.0f, 0.15f).vib(18.0f, 0.4f).gain(0.8f);
  lay(W_SAW).at(0.06f).env(0.003f, 0.06f, 0.25f, 2).hz(220.0f).lp(2400.0f, 900.0f, 1.2f, 0.3f).gain(0.5f);
  lay(W_SAW).at(0.06f).env(0.003f, 0.06f, 0.25f, 2).hz(329.63f).lp(2400.0f, 900.0f, 1.2f, 0.3f).gain(0.4f);
  lay(W_NOISE).env(0.001f, 0.02f, 0.1f, 2).bp(1200.0f, 600.0f, 1.0f).gain(0.5f);

  defsnd(S[SND_POWER_INVINCIBLE], "bonus_invincibile", -11.0f, PR_HIGH, 2, 0.0f, 0.1f);   // sparkling little bells
  {
    const float f[3] = { 783.99f, 987.77f, 1174.66f };
    for (int k = 0; k < 3; ++k)
      lay(W_FM).at(0.05f * (float)k).env(0.003f, 0.05f, 0.45f, 3).hz(f[k]).fm(2.0f, 1.3f, 0.2f).vib(6.0f, 0.15f, 0.1f).gain(0.6f);
  }
  lay(W_GRAIN).hz(3000.0f, 6000.0f).grain(35.0f, 0.03f).env(0.02f, 0.3f, 0.2f, 2).gain(0.15f);

  defsnd(S[SND_POWER_CHARGE], "bonus_carica", -11.0f, PR_HIGH, 2, 0.0f, 0.1f);    // rising electric discharge
  lay(W_PULSE).width(0.3f).env(0.005f, 0.15f, 0.12f, 2).hz(220.0f, 1760.0f, 0.25f, P_IN).lp(1200.0f, 6000.0f, 1.5f, 0.25f).gain(0.5f);
  lay(W_SINE).at(0.25f).env(0.002f, 0.02f, 0.2f, 3).hz(1760.0f).vib(9.0f, 0.3f).gain(0.5f);
  lay(W_NOISE).env(0.002f, 0.2f, 0.08f, 2).bp(3000.0f, 7000.0f, 3.0f, 0.25f).gain(0.3f);

  defsnd(S[SND_POWER_END], "bonus_finito", -15.0f, PR_MID, 2, 0.0f, 0.1f);        // two falling notes
  lay(W_FM).env(0.002f, 0.01f, 0.1f, 3).hz(880.0f).fm(2.0f, 0.8f, 0.0f).gain(0.6f);
  lay(W_FM).at(0.09f).env(0.002f, 0.01f, 0.14f, 3).hz(659.25f).fm(2.0f, 0.8f, 0.0f).gain(0.6f);

  defsnd(S[SND_HURT], "colpito", -11.0f, PR_HIGH, 2, 0.03f, 0.06f);
  lay(W_PULSE).width(0.35f).env(0.002f, 0.02f, 0.12f, 2).hz(400.0f, 190.0f, 0.12f, P_OUT).lp(2200.0f, 900.0f, 1.5f);
  lay(W_SINE).env(0.002f, 0.02f, 0.12f, 2).hz(200.0f, 95.0f, 0.12f, P_OUT).gain(0.5f);

  defsnd(S[SND_DOWN], "a_terra", -10.0f, PR_TOP, 2, 0.0f, 0.1f);
  lay(W_SAW).env(0.025f, 0.08f, 0.07f, 2).hz(466.16f).lp(350.0f, 2200.0f, 2.5f).opt(LF_CENV);
  lay(W_SAW).at(0.19f).env(0.025f, 0.08f, 0.07f, 2).hz(440.0f).lp(350.0f, 2200.0f, 2.5f).opt(LF_CENV);
  lay(W_SAW).at(0.38f).env(0.03f, 0.15f, 0.16f, 2).hz(415.3f, 392.0f, 0.3f, P_IN).vib(6.0f, 0.45f, 0.06f)
      .lp(350.0f, 2200.0f, 2.5f).opt(LF_CENV);

  defsnd(S[SND_REVIVE], "rientro", -11.0f, PR_HIGH, 2, 0.0f, 0.1f);
  lay(W_SINE).env(0.01f, 0.1f, 0.15f, 2).hz(300.0f, 1200.0f, 0.25f, P_IN).vib(7.0f, 0.3f).gain(0.6f);
  lay(W_FM).at(0.2f).env(0.002f, 0.02f, 0.2f, 3).hz(D6).fm(3.0f, 1.5f, 0.0f).gain(0.8f);
  lay(W_FM).at(0.2f).env(0.002f, 0.02f, 0.2f, 3).hz(A5).fm(2.0f, 1.0f, 0.0f).gain(0.5f);
  lay(W_GRAIN).at(0.15f).hz(3000.0f, 5500.0f).grain(30.0f, 0.04f).env(0.01f, 0.15f, 0.1f, 2).gain(0.15f);

  // --- monsters ---
  defsnd(S[SND_HIT], "colpo", -18.0f, PR_LOW, 4, 0.06f, 0.03f);
  lay(W_SINE).env(0.001f, 0.0f, 0.04f, 3).hz(560.0f, 400.0f, 0.015f, P_FAST);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(1600.0f, 1400.0f, 1.5f).gain(0.4f);

  // defeated monster: falling "pop", puff of smoke and two sparks
  defsnd(S[SND_DEFEAT], "sconfitto", -15.0f, PR_MID, 3, 0.03f, 0.04f);
  lay(W_SINE).env(0.001f, 0.005f, 0.055f, 2).hz(1100.0f, 200.0f, 0.04f, P_FAST).gain(0.9f);
  lay(W_NOISE).env(0.01f, 0.02f, 0.18f, 2).lp(2400.0f, 500.0f, 0.7f, 0.17f).ccurve(P_OUT).gain(0.9f);
  lay(W_FM).at(0.04f).env(0.002f, 0.0f, 0.12f, 3).hz(1174.66f).fm(2.0f, 0.6f, 0.0f).gain(0.25f);
  lay(W_FM).at(0.09f).env(0.002f, 0.0f, 0.15f, 3).hz(1567.98f).fm(2.0f, 0.6f, 0.0f).gain(0.2f);

  // --- world ---
  defsnd(S[SND_CRATE_HIT], "cassa_colpita", -15.0f, PR_LOW, 3, 0.05f, 0.03f);
  lay(W_SINE).env(0.001f, 0.0f, 0.07f, 3).hz(360.0f, 300.0f, 0.03f, P_OUT);
  lay(W_SINE).env(0.001f, 0.0f, 0.04f, 3).hz(830.0f, 700.0f, 0.03f, P_OUT).gain(0.35f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(2000.0f, 1800.0f, 1.5f).gain(0.35f);

  defsnd(S[SND_CRATE_BREAK], "cassa_rotta", -11.0f, PR_MID, 3, 0.05f, 0.04f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.12f, 2).bp(1500.0f, 900.0f, 1.0f).gain(0.8f);
  lay(W_CRACK).hz(400.0f, 150.0f).env(0.002f, 0.03f, 0.25f, 2).bp(2200.0f, 1600.0f, 1.5f).gain(1.5f);
  lay(W_SINE).env(0.001f, 0.0f, 0.09f, 3).hz(260.0f, 180.0f, 0.05f, P_OUT).gain(0.7f);
  lay(W_CRACK).at(0.08f).hz(90.0f, 40.0f).env(0.01f, 0.03f, 0.18f, 2).bp(3000.0f, 2500.0f, 1.5f).gain(1.0f);

  // explorer's capsule hit: hollow metal
  defsnd(S[SND_CAPSULE_HIT], "capsula", -13.0f, PR_MID, 3, 0.03f, 0.04f);
  lay(W_FM).env(0.001f, 0.0f, 0.16f, 3).hz(560.0f).fm(2.76f, 2.0f, 0.3f).gain(0.8f);
  lay(W_FM).env(0.001f, 0.0f, 0.1f, 3).hz(1270.0f).fm(1.41f, 1.5f, 0.2f).gain(0.35f);
  lay(W_SINE).env(0.001f, 0.0f, 0.12f, 3).hz(310.0f, 290.0f, 0.05f).gain(0.4f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(2600.0f, 2600.0f, 1.5f).gain(0.4f);

  // the capsule opens: the air venting and a happy music box (D major, like the other fanfares)
  defsnd(S[SND_RESCUE], "esploratore_salvato", -9.0f, PR_TOP, 2, 0.0f, 0.2f);
  S[SND_RESCUE].duck = 0.7f;
  lay(W_NOISE).env(0.005f, 0.08f, 0.3f, 2).bp(3500.0f, 1800.0f, 1.2f, 0.35f).gain(0.7f);
  lay(W_NOISE).env(0.005f, 0.05f, 0.2f, 2).lp(1500.0f, 900.0f).gain(0.4f);
  {
    const float f[4] = { D5, FS5, A5, D6 };
    for (int k = 0; k < 4; ++k)
      lay(W_FM).at(0.25f + 0.08f * (float)k).env(0.002f, 0.0f, k == 3 ? 0.6f : 0.35f, 3).hz(f[k]).fm(2.0f, 0.9f, 0.0f).gain(0.6f);
  }
  lay(W_TRI).at(0.49f).env(0.01f, 0.2f, 0.4f, 2).hz(D4).gain(0.4f);
  lay(W_TRI).at(0.49f).env(0.01f, 0.2f, 0.4f, 2).hz(A4).gain(0.3f);
  lay(W_GRAIN).at(0.5f).hz(2500.0f, 5000.0f).grain(30.0f, 0.03f).env(0.01f, 0.1f, 0.3f, 2).gain(0.12f);

  // the explorer calls for help on the radio: static, beep-beep, static
  defsnd(S[SND_HELP], "aiuto", -18.0f, PR_MID, 2, 0.02f, 0.2f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.05f, 2).bp(2000.0f, 2000.0f, 1.2f).gain(0.4f);
  for (int k = 0; k < 2; ++k) {
    lay(W_PULSE).width(0.5f).at(0.05f + 0.12f * (float)k).env(0.004f, 0.06f, 0.02f, 2).hz(1250.0f).bp(1500.0f, 1500.0f, 1.5f)
        .gain(0.8f);
    lay(W_SINE).at(0.05f + 0.12f * (float)k).env(0.004f, 0.06f, 0.02f, 2).hz(1250.0f).gain(0.4f);
  }
  lay(W_NOISE).at(0.27f).env(0.002f, 0.0f, 0.06f, 2).bp(1800.0f, 1800.0f, 1.5f).gain(0.25f);

  // 0.5.4, swing gate starting to turn (it opens in 50 frames, closes in 41 and then
  // SND_GATE_SHUT): the creaking hinges (friction clicks that speed up and slow down), the groaning
  // wood, the scraping
  defsnd(S[SND_GATE], "cancello", -11.0f, PR_HIGH, 2, 0.02f, 0.2f);
  lay(W_PULSE).width(0.12f).env(0.06f, 0.4f, 0.3f, 2).hz(92.0f, 138.0f, 0.55f, P_LOG).vib(7.0f, 1.1f).bp(1150.0f, 1450.0f, 4.0f).gain(1.1f);
  lay(W_SAW).at(0.05f).env(0.08f, 0.3f, 0.3f, 2).hz(236.0f, 305.0f, 0.5f).vib(11.0f, 0.7f).bp(2100.0f, 2400.0f, 5.0f).gain(0.3f);
  lay(W_SAW).env(0.1f, 0.4f, 0.3f, 2).hz(68.0f, 61.0f).lp(520.0f, 420.0f, 2.0f).vib(3.0f, 0.4f).gain(0.4f);
  lay(W_NOISE).env(0.1f, 0.4f, 0.3f, 2).bp(700.0f, 520.0f, 1.2f).gain(0.5f);

  // ...and slamming shut: the full thud of the gate leaves (with the body in the band that the
  // little speaker plays), the snap of the wood, the metal latch clicking, the dust; after
  // 0.38 s the leaf falling back from the small bounce (game.cpp, GATE_BOUNCE)
  defsnd(S[SND_GATE_SHUT], "cancello_chiuso", -9.0f, PR_HIGH, 2, 0.03f, 0.2f);
  S[SND_GATE_SHUT].duck = 0.85f;
  lay(W_SINE).env(0.001f, 0.02f, 0.3f, 2).hz(170.0f, 58.0f, 0.12f, P_OUT).gain(0.9f);
  lay(W_SINE).env(0.001f, 0.0f, 0.18f, 2).hz(330.0f, 240.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_CRACK).hz(300.0f, 90.0f).env(0.002f, 0.03f, 0.2f, 2).bp(1400.0f, 900.0f, 1.2f).gain(1.6f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.15f, 2).lp(3000.0f, 500.0f, 0.8f, 0.15f).gain(1.1f);
  lay(W_FM).at(0.012f).env(0.001f, 0.0f, 0.12f, 3).hz(1180.0f).fm(1.41f, 3.0f, 0.2f).gain(0.3f);
  lay(W_GRAIN).at(0.02f).hz(400.0f, 1200.0f).grain(70.0f, 0.02f).env(0.005f, 0.05f, 0.2f, 2).gain(0.25f);
  lay(W_SINE).at(0.38f).env(0.001f, 0.0f, 0.1f, 2).hz(230.0f, 125.0f, 0.06f, P_OUT).gain(0.35f);
  lay(W_CRACK).at(0.38f).hz(200.0f, 100.0f).env(0.002f, 0.01f, 0.08f, 2).bp(1200.0f, 900.0f, 1.2f).gain(0.5f);
  lay(W_NOISE).at(0.38f).env(0.001f, 0.0f, 0.05f, 2).lp(1500.0f, 400.0f).gain(0.4f);

  defsnd(S[SND_ZONE_CLEAR], "zona_finita", -9.0f, PR_TOP, 1, 0.0f, 0.3f);
  S[SND_ZONE_CLEAR].duck = 0.6f;
  {
    const float f[4] = { A4, D5, FS5, A5 }, h[4] = { FS4, A4, D5, FS5 }, t[4] = { 0.0f, 0.1f, 0.2f, 0.32f };
    for (int k = 0; k < 4; ++k) {
      const bool lastn = k == 3;
      lay(W_PULSE).width(0.25f).at(t[k]).env(0.004f, lastn ? 0.2f : 0.05f, lastn ? 0.18f : 0.04f, 2).hz(f[k])
          .lp(3200.0f, 2200.0f).vib(6.0f, lastn ? 0.15f : 0.0f, 0.1f).gain(0.7f);
      lay(W_TRI).at(t[k]).env(0.004f, lastn ? 0.2f : 0.05f, lastn ? 0.18f : 0.04f, 2).hz(h[k]).gain(0.5f);
    }
    lay(W_SINE).at(0.32f).env(0.004f, 0.15f, 0.25f, 2).hz(146.83f).gain(0.6f);
  }

  defsnd(S[SND_WAVE], "ondata", -10.0f, PR_TOP, 1, 0.0f, 0.3f);
  S[SND_WAVE].duck = 0.75f;
  lay(W_SAW).env(0.015f, 0.12f, 0.05f, 2).hz(A4).lp(1600.0f, 1600.0f, 1.0f).vib(5.0f, 0.1f, 0.08f).gain(0.8f);
  lay(W_SAW).env(0.015f, 0.12f, 0.05f, 2).hz(220.0f).lp(1000.0f, 1000.0f).gain(0.5f);
  lay(W_SAW).at(0.2f).env(0.015f, 0.2f, 0.1f, 2).hz(D5).lp(1800.0f, 1400.0f).vib(5.5f, 0.18f, 0.1f).gain(0.8f);
  lay(W_SAW).at(0.2f).env(0.015f, 0.2f, 0.1f, 2).hz(293.66f).lp(1100.0f, 1100.0f).gain(0.5f);

  // star: 1-3 in a row at 0.4 s; each repetition goes up (D, F sharp, A)
  defsnd(S[SND_STAR], "stella", -11.0f, PR_TOP, 3, 0.0f, 0.05f);
  S[SND_STAR].flags = SF_STEP;
  S[SND_STAR].step[1] = 1.2599f; S[SND_STAR].step[2] = 1.4983f;
  lay(W_FM).env(0.002f, 0.01f, 0.38f, 3).hz(D6).fm(2.0f, 1.0f, 0.0f).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.02f, 0.35f, 3).hz(2349.3f).gain(0.18f);
  lay(W_GRAIN).hz(2500.0f, 5000.0f).grain(30.0f, 0.03f).env(0.01f, 0.15f, 0.2f, 2).gain(0.1f);

  // everyone down: sad descent in D minor, the music goes on quieter
  defsnd(S[SND_WIPE], "tutti_giu", -9.0f, PR_TOP, 1, 0.0f, 0.5f);
  S[SND_WIPE].duck = 0.35f;
  {
    const float f[4] = { A4, 392.0f, 349.23f, 329.63f };
    for (int k = 0; k < 4; ++k)
      lay(W_PULSE).width(0.5f).at(0.22f * (float)k).env(0.01f, 0.1f, 0.1f, 2).hz(f[k]).lp(1600.0f, 1200.0f).gain(0.6f);
    const float c[3] = { D4, 349.23f, A4 };
    for (int k = 0; k < 3; ++k)
      lay(W_TRI).at(0.88f).env(0.02f, 0.25f, 0.35f, 2).hz(c[k]).vib(5.0f, 0.2f, 0.15f).gain(0.45f);
    lay(W_SINE).at(0.88f).env(0.02f, 0.25f, 0.35f, 2).hz(146.83f).gain(0.5f);
  }

  // --- menu ---
  defsnd(S[SND_UI_MOVE], "menu_sposta", -18.0f, PR_TOP, 2, 0.0f, 0.02f);
  lay(W_SINE).env(0.001f, 0.0f, 0.025f, 3).hz(1400.0f, 1200.0f, 0.02f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.004f, 2).bp(3000.0f, 3000.0f, 1.0f).gain(0.3f);

  defsnd(S[SND_UI_OK], "menu_ok", -12.0f, PR_TOP, 2, 0.0f, 0.03f);
  lay(W_PULSE).width(0.5f).env(0.002f, 0.03f, 0.01f, 2).hz(A5).lp(3000.0f, 3000.0f).gain(0.6f);
  lay(W_SINE).env(0.002f, 0.03f, 0.01f, 2).hz(A5).gain(0.4f);
  lay(W_PULSE).width(0.5f).at(0.04f).env(0.002f, 0.02f, 0.04f, 2).hz(D6).lp(3000.0f, 3000.0f).gain(0.6f);
  lay(W_SINE).at(0.04f).env(0.002f, 0.02f, 0.04f, 2).hz(D6).gain(0.4f);

  defsnd(S[SND_UI_BACK], "menu_indietro", -13.0f, PR_TOP, 2, 0.0f, 0.03f);
  lay(W_PULSE).width(0.5f).env(0.002f, 0.03f, 0.01f, 2).hz(D6).lp(3000.0f, 3000.0f).gain(0.6f);
  lay(W_SINE).env(0.002f, 0.03f, 0.01f, 2).hz(D6).gain(0.4f);
  lay(W_PULSE).width(0.5f).at(0.04f).env(0.002f, 0.02f, 0.04f, 2).hz(784.0f).lp(3000.0f, 3000.0f).gain(0.6f);
  lay(W_SINE).at(0.04f).env(0.002f, 0.02f, 0.04f, 2).hz(784.0f).gain(0.4f);

  defsnd(S[SND_CARD_OPEN], "carte", -12.0f, PR_TOP, 1, 0.0f, 0.1f);
  lay(W_NOISE).env(0.15f, 0.05f, 0.2f, 2).bp(500.0f, 2600.0f, 1.2f, 0.35f).gain(0.6f);
  lay(W_CRACK).hz(140.0f, 60.0f).env(0.05f, 0.2f, 0.15f, 2).bp(2500.0f, 2500.0f, 1.5f).gain(1.0f);
  lay(W_SINE).env(0.05f, 0.1f, 0.25f, 2).hz(400.0f, 900.0f, 0.35f, P_IN).gain(0.3f);

  defsnd(S[SND_CARD_PICK], "carta_scelta", -11.0f, PR_TOP, 2, 0.0f, 0.05f);
  lay(W_NOISE).env(0.001f, 0.005f, 0.03f, 2).bp(2200.0f, 1800.0f, 1.2f).gain(0.7f);
  lay(W_FM).at(0.03f).env(0.002f, 0.01f, 0.25f, 3).hz(D6).fm(3.0f, 1.2f, 0.0f).gain(0.8f);
  lay(W_SINE).at(0.03f).env(0.002f, 0.01f, 0.2f, 3).hz(D5).gain(0.4f);

  defsnd(S[SND_PAUSE], "pausa", -13.0f, PR_TOP, 1, 0.0f, 0.1f);
  lay(W_TRI).env(0.003f, 0.05f, 0.03f, 2).hz(A5).gain(0.8f);
  lay(W_TRI).at(0.085f).env(0.003f, 0.04f, 0.08f, 2).hz(D5).gain(0.8f);

  // --- 0.6: zone tasks and mini-bosses ---
  // a task is announced: two horn calls, the second a fourth higher and held (D major like the other
  // announcements), over a drum roll
  defsnd(S[SND_TASK], "compito", -10.0f, PR_TOP, 1, 0.0f, 0.3f);
  S[SND_TASK].duck = 0.7f;
  lay(W_SAW).env(0.02f, 0.1f, 0.06f, 2).hz(A4).lp(1500.0f, 1500.0f, 1.0f).gain(0.7f);
  lay(W_TRI).env(0.02f, 0.1f, 0.06f, 2).hz(220.0f).gain(0.5f);
  lay(W_SAW).at(0.19f).env(0.02f, 0.26f, 0.2f, 2).hz(D5).lp(1700.0f, 1300.0f, 1.0f).vib(5.5f, 0.15f, 0.12f).gain(0.75f);
  lay(W_SAW).at(0.19f).env(0.02f, 0.26f, 0.2f, 2).hz(FS5).lp(1900.0f, 1400.0f, 1.0f).vib(5.5f, 0.15f, 0.12f).gain(0.4f);
  lay(W_TRI).at(0.19f).env(0.02f, 0.26f, 0.2f, 2).hz(D4).gain(0.5f);
  lay(W_GRAIN).hz(180.0f, 320.0f).grain(38.0f, 0.02f).env(0.01f, 0.3f, 0.15f, 2).gain(0.35f);

  // a target comes down: the stone cracks, breaks and falls in pieces, with the dull thud of the
  // base and a dying hiss of the spell that held it up
  defsnd(S[SND_TARGET_DOWN], "bersaglio_abbattuto", -8.0f, PR_TOP, 2, 0.03f, 0.2f);
  S[SND_TARGET_DOWN].duck = 0.85f;
  lay(W_CRACK).hz(420.0f, 110.0f).env(0.002f, 0.05f, 0.3f, 2).bp(1500.0f, 800.0f, 1.2f).gain(1.5f);
  lay(W_SINE).env(0.001f, 0.03f, 0.3f, 2).hz(210.0f, 70.0f, 0.18f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.3f, 2).lp(2600.0f, 500.0f, 0.8f, 0.25f).gain(0.9f);
  lay(W_GRAIN).at(0.08f).hz(300.0f, 900.0f).grain(55.0f, 0.02f).env(0.01f, 0.15f, 0.3f, 2).gain(0.4f);
  lay(W_CRACK).at(0.22f).hz(180.0f, 80.0f).env(0.004f, 0.03f, 0.2f, 2).bp(1000.0f, 700.0f, 1.2f).gain(0.8f);
  lay(W_SINE).at(0.02f).env(0.01f, 0.1f, 0.45f, 2).hz(1400.0f, 420.0f, 0.5f, P_OUT).vib(13.0f, 0.5f).gain(0.22f);

  // the cart has arrived: the wheels stop with a wooden knock and the golden idol rings (a little
  // fanfare of three bells going up)
  defsnd(S[SND_CART_ARRIVED], "carro_arrivato", -10.0f, PR_TOP, 1, 0.0f, 0.3f);
  S[SND_CART_ARRIVED].duck = 0.75f;
  lay(W_SINE).env(0.001f, 0.01f, 0.12f, 2).hz(240.0f, 130.0f, 0.06f, P_OUT).gain(0.7f);
  lay(W_CRACK).hz(260.0f, 120.0f).env(0.002f, 0.01f, 0.1f, 2).bp(1300.0f, 900.0f, 1.2f).gain(0.9f);
  {
    const float f[3] = { A5, D6, 1479.98f };
    for (int k = 0; k < 3; ++k)
      lay(W_FM).at(0.1f + 0.09f * (float)k).env(0.002f, 0.01f, k == 2 ? 0.55f : 0.3f, 3).hz(f[k]).fm(2.0f, 1.1f, 0.1f).gain(0.6f);
  }
  lay(W_TRI).at(0.28f).env(0.01f, 0.15f, 0.35f, 2).hz(D5).gain(0.35f);
  lay(W_GRAIN).at(0.28f).hz(2800.0f, 5200.0f).grain(30.0f, 0.03f).env(0.01f, 0.1f, 0.3f, 2).gain(0.1f);

  // the last seconds of the countdown: a dry wooden tick with a small bell on top
  defsnd(S[SND_TICK], "conto_alla_rovescia", -14.0f, PR_TOP, 2, 0.0f, 0.2f);
  lay(W_SINE).env(0.001f, 0.0f, 0.05f, 3).hz(1050.0f, 900.0f, 0.03f, P_OUT).gain(0.8f);
  lay(W_FM).env(0.001f, 0.0f, 0.12f, 3).hz(2100.0f).fm(1.41f, 1.2f, 0.1f).gain(0.3f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.008f, 2).bp(2400.0f, 2400.0f, 1.5f).gain(0.5f);

  // the mini-boss is coming: three heavy drum beats closer and closer and a low, threatening horn
  // (D minor, darker than the announcement of a wave)
  defsnd(S[SND_MINIBOSS], "miniboss", -8.0f, PR_TOP, 1, 0.0f, 0.5f);
  S[SND_MINIBOSS].duck = 0.6f;
  for (int k = 0; k < 3; ++k) {
    const float t = k == 0 ? 0.0f : (k == 1 ? 0.3f : 0.52f);
    lay(W_SINE).at(t).env(0.002f, 0.02f, 0.22f, 2).hz(190.0f, 75.0f, 0.12f, P_OUT).gain(0.9f);
    lay(W_NOISE).at(t).env(0.001f, 0.01f, 0.1f, 2).lp(1800.0f, 500.0f, 0.8f, 0.1f).gain(0.6f);
  }
  lay(W_SAW).at(0.66f).env(0.04f, 0.4f, 0.3f, 2).hz(146.83f).lp(900.0f, 700.0f, 1.2f).vib(4.5f, 0.2f, 0.2f).gain(0.8f);
  lay(W_SAW).at(0.66f).env(0.04f, 0.4f, 0.3f, 2).hz(174.61f).lp(1000.0f, 800.0f, 1.2f).vib(4.5f, 0.2f, 0.2f).gain(0.5f);
  lay(W_SAW).at(0.66f).env(0.04f, 0.4f, 0.3f, 2).hz(D4).lp(1300.0f, 900.0f, 1.0f).vib(4.5f, 0.2f, 0.2f).gain(0.4f);

  // the mini-boss is defeated: it bursts (a thud and the pieces flying) and a short fanfare
  // going up to the high D, shorter than the one of the zone
  defsnd(S[SND_MINIBOSS_DOWN], "miniboss_sconfitto", -8.0f, PR_TOP, 1, 0.0f, 0.5f);
  S[SND_MINIBOSS_DOWN].duck = 0.6f;
  lay(W_SINE).env(0.001f, 0.03f, 0.3f, 2).hz(200.0f, 60.0f, 0.16f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.3f, 2).lp(3200.0f, 600.0f, 0.8f, 0.2f).gain(0.9f);
  {
    const float f[4] = { D5, FS5, A5, D6 }, h[4] = { A4, D5, FS5, A5 }, t[4] = { 0.22f, 0.31f, 0.4f, 0.52f };
    for (int k = 0; k < 4; ++k) {
      const bool lastn = k == 3;
      lay(W_PULSE).width(0.25f).at(t[k]).env(0.004f, lastn ? 0.25f : 0.05f, lastn ? 0.25f : 0.04f, 2).hz(f[k])
          .lp(3400.0f, 2300.0f).vib(6.0f, lastn ? 0.15f : 0.0f, 0.1f).gain(0.7f);
      lay(W_TRI).at(t[k]).env(0.004f, lastn ? 0.25f : 0.05f, lastn ? 0.25f : 0.04f, 2).hz(h[k]).gain(0.5f);
    }
  }

  // 0.6, end-of-map screen. A hero gains a level: a short bright fanfare, three quick rising notes
  // (D, F sharp, A) and a held D major chord an octave above, with a sparkle on top
  defsnd(S[SND_LEVEL_UP], "livello", -9.0f, PR_TOP, 1, 0.0f, 0.3f);
  S[SND_LEVEL_UP].duck = 0.7f;
  {
    const float f[3] = { D5, FS5, A5 }, c[3] = { D6, 1479.98f, 1760.0f };
    for (int k = 0; k < 3; ++k) {
      lay(W_PULSE).width(0.25f).at(0.07f * (float)k).env(0.004f, 0.04f, 0.04f, 2).hz(f[k]).lp(3600.0f, 2400.0f).gain(0.7f);
      lay(W_FM).at(0.21f).env(0.004f, 0.18f, 0.4f, 3).hz(c[k]).fm(2.0f, 1.0f, 0.0f).vib(6.0f, 0.12f, 0.12f).gain(k == 0 ? 0.7f : 0.45f);
    }
    lay(W_PULSE).width(0.25f).at(0.21f).env(0.004f, 0.18f, 0.25f, 2).hz(D5).lp(3200.0f, 1800.0f).gain(0.5f);
    lay(W_GRAIN).at(0.21f).hz(3000.0f, 6000.0f).grain(35.0f, 0.03f).env(0.01f, 0.25f, 0.25f, 2).gain(0.15f);
  }

  // ...and the experience being counted while the bars fill: a light tick every few frames
  defsnd(S[SND_XP], "esperienza", -21.0f, PR_TOP, 2, 0.0f, 0.02f);
  lay(W_SINE).env(0.001f, 0.0f, 0.03f, 3).hz(1760.0f, 2100.0f, 0.03f);
  lay(W_TRI).env(0.001f, 0.0f, 0.02f, 2).hz(880.0f).gain(0.3f);
}

// Music instruments: pitches in multiples of the note (LF_REL); drums at a fixed pitch.
static void define_instruments(SDef* I) {
  defsnd(I[I_LEAD], "melodia", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.3f).opt(LF_REL).hz(1.0f).env(0.006f, 0.03f, 0.3f, 2).sus(0.65f, 0.1f).lp(3200.0f, 1800.0f, 0.9f, 0.25f)
      .key(0.4f).vib(5.6f, 0.14f, 0.2f).gain(0.8f);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.006f, 0.03f, 0.3f, 2).sus(0.65f, 0.1f).vib(5.6f, 0.14f, 0.2f).gain(0.45f);

  defsnd(I[I_LEAD_SOFT], "melodia_morbida", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.5f).opt(LF_REL).hz(1.0f).env(0.005f, 0.02f, 0.25f, 2).sus(0.55f, 0.09f).lp(2400.0f, 1500.0f, 0.8f, 0.2f)
      .key(0.3f).vib(5.2f, 0.12f, 0.22f).gain(0.7f);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.005f, 0.02f, 0.25f, 2).sus(0.55f, 0.09f).vib(5.2f, 0.12f, 0.22f).gain(0.5f);

  defsnd(I[I_LEAD_BOSS], "melodia_boss", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.008f, 0.02f, 0.3f, 2).sus(0.7f, 0.12f).lp(2600.0f, 1400.0f, 1.2f, 0.3f)
      .key(0.3f).vib(6.0f, 0.15f, 0.18f).gain(0.6f);
  lay(W_PULSE).width(0.25f).opt(LF_REL).hz(0.5f).env(0.008f, 0.02f, 0.3f, 2).sus(0.7f, 0.12f).lp(1500.0f, 1000.0f, 0.7f)
      .vib(6.0f, 0.15f, 0.18f).gain(0.3f);

  defsnd(I[I_HARM], "seconda_voce", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.5f).opt(LF_REL).hz(1.0f).env(0.008f, 0.02f, 0.25f, 2).sus(0.6f, 0.1f).lp(2200.0f, 1400.0f, 0.7f, 0.25f)
      .vib(5.6f, 0.1f, 0.25f).gain(0.6f);

  defsnd(I[I_BASS], "basso", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.5f).opt(LF_REL).hz(1.0f).env(0.003f, 0.02f, 0.25f, 2).sus(0.55f, 0.05f).lp(1400.0f, 380.0f, 1.1f, 0.15f)
      .key(0.5f).gain(0.7f);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.003f, 0.05f, 0.3f, 2).sus(0.7f, 0.05f).gain(0.55f);

  defsnd(I[I_BASS_BOSS], "basso_boss", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.002f, 0.01f, 0.2f, 2).sus(0.5f, 0.04f).lp(1800.0f, 450.0f, 1.4f, 0.12f).key(0.5f)
      .gain(0.75f);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.002f, 0.03f, 0.25f, 2).sus(0.7f, 0.04f).gain(0.7f);

  defsnd(I[I_STAB], "accordi", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.5f).opt(LF_REL).hz(1.0f).env(0.002f, 0.0f, 0.16f, 2).sus(0.0f, 0.03f).lp(2400.0f, 800.0f, 0.8f, 0.12f)
      .gain(0.8f);

  defsnd(I[I_PAD], "tappeto", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.15f, 0.1f, 0.6f, 2).sus(0.75f, 0.4f).lp(1000.0f, 1000.0f, 0.6f).key(0.3f)
      .vib(4.5f, 0.06f).gain(0.6f);
  lay(W_TRI).opt(LF_REL).hz(1.003f).env(0.15f, 0.1f, 0.6f, 2).sus(0.75f, 0.4f).gain(0.4f);

  defsnd(I[I_ARP], "arpeggio", 0, 0, 1, 0, 0);
  lay(W_PULSE).width(0.25f).opt(LF_REL).hz(1.0f).env(0.002f, 0.0f, 0.13f, 2).sus(0.0f, 0.03f).lp(3000.0f, 1200.0f, 0.8f, 0.1f)
      .gain(0.8f);

  defsnd(I[I_KICK], "cassa", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(165.0f, 48.0f, 0.09f, P_FAST).env(0.001f, 0.015f, 0.3f, 3);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).lp(2500.0f, 1500.0f).gain(0.3f);
  lay(W_TRI).hz(260.0f, 120.0f, 0.03f, P_OUT).env(0.001f, 0.0f, 0.05f, 2).gain(0.25f);

  defsnd(I[I_SNARE], "rullante", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.005f, 0.17f, 3).bp(1900.0f, 1400.0f, 0.8f).gain(1.45f);
  lay(W_TRI).hz(220.0f, 170.0f, 0.05f, P_OUT).env(0.001f, 0.005f, 0.09f, 2).gain(0.95f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.05f, 2).hp(5500.0f, 5500.0f).gain(0.25f);

  defsnd(I[I_HAT], "charleston", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.0f, 0.035f, 2).hp(7500.0f, 7500.0f, 0.7f).gain(1.6f);

  defsnd(I[I_OHAT], "charleston_aperto", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.002f, 0.01f, 0.25f, 2).hp(6800.0f, 6800.0f, 0.7f).gain(1.3f);

  defsnd(I[I_CRASH], "piatto", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.002f, 0.02f, 1.2f, 2).hp(4500.0f, 4500.0f).gain(0.7f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.4f, 2).bp(5500.0f, 5500.0f, 0.6f).gain(0.4f);

  defsnd(I[I_TOM], "tom", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(230.0f, 140.0f, 0.15f, P_OUT).env(0.001f, 0.01f, 0.25f, 3);
  lay(W_NOISE).env(0.001f, 0.0f, 0.03f, 2).lp(1800.0f, 900.0f).gain(0.25f);

  defsnd(I[I_CLAP], "battimani", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.0f, 0.15f, 3).bp(1300.0f, 1100.0f, 1.2f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(1700.0f, 1700.0f, 1.5f).gain(1.2f);

  // --- 0.5, Earth. The melodic instruments have at most three layers and no harsh highs: the music
  // must stay below the sound effects. The winds have breath (filtered noise that follows the note, kt 1).

  // Egypt. Lute: warm and slightly nasal pluck that dies away quickly.
  defsnd(I[I_OUD], "liuto", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.002f, 0.0f, 0.9f, 3).sus(0.0f, 0.08f).lp(2600.0f, 650.0f, 1.1f, 0.25f).key(0.5f)
      .gain(0.55f);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.002f, 0.0f, 0.75f, 3).sus(0.0f, 0.08f).gain(0.5f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(2000.0f, 2000.0f, 1.5f).key(0.5f).gain(0.3f);

  defsnd(I[I_OUD_BASS], "liuto_basso", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.003f, 0.02f, 0.45f, 2).sus(0.35f, 0.06f).gain(0.45f);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.003f, 0.0f, 0.3f, 3).sus(0.2f, 0.06f).lp(1500.0f, 450.0f, 1.0f, 0.15f).key(0.4f)
      .gain(0.6f);

  // reed flute: slow attack, breath, wide vibrato that comes in later
  defsnd(I[I_NEY], "flauto_canna", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.07f, 0.0f, 0.3f, 2).sus(0.8f, 0.14f).vib(5.0f, 0.2f, 0.25f).gain(0.62f);
  lay(W_NOISE).env(0.03f, 0.0f, 0.18f, 2).sus(0.4f, 0.1f).bp(523.0f, 523.0f, 3.0f).key(1.0f).gain(0.8f);

  // zither: bright pluck with two slightly detuned strings
  defsnd(I[I_QANUN], "cetra", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.001f, 0.0f, 0.55f, 3).sus(0.0f, 0.1f).lp(4000.0f, 1300.0f, 0.9f, 0.15f).key(0.3f)
      .gain(0.4f);
  lay(W_TRI).opt(LF_REL).hz(1.004f).env(0.001f, 0.0f, 0.6f, 3).sus(0.0f, 0.1f).gain(0.45f);

  // drone: comes in softly and stays (triangles: it costs little and is always on)
  defsnd(I[I_DRONE], "bordone", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.9f, 0.0f, 1.0f, 2).sus(0.85f, 0.7f).vib(4.2f, 0.07f).gain(0.7f);

  // goblet drum: low stroke in the center, dry stroke on the rim, light stroke of the other hand
  defsnd(I[I_DOUM], "calice_grave", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(108.0f, 74.0f, 0.08f, P_OUT).env(0.001f, 0.01f, 0.32f, 3);
  lay(W_SINE).hz(270.0f, 195.0f, 0.05f, P_OUT).env(0.001f, 0.0f, 0.12f, 3).gain(0.35f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.02f, 2).lp(1300.0f, 700.0f).gain(0.4f);

  defsnd(I[I_TEK], "calice_bordo", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.0f, 0.035f, 3).bp(2900.0f, 2600.0f, 1.8f).gain(1.5f);
  lay(W_SINE).hz(930.0f, 800.0f, 0.03f, P_OUT).env(0.001f, 0.0f, 0.05f, 3).gain(0.55f);

  defsnd(I[I_KA], "calice_leggero", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.0f, 0.028f, 3).bp(2300.0f, 2100.0f, 1.5f).gain(1.1f);
  lay(W_SINE).hz(800.0f, 700.0f, 0.03f, P_OUT).env(0.001f, 0.0f, 0.035f, 3).gain(0.35f);

  // tambourine with jingles: jingles filtered below 6 kHz and a hint of metal
  defsnd(I[I_RIQ], "tamburello", 0, 0, 1, 0, 0);
  lay(W_SNOISE).hz(7000.0f).env(0.002f, 0.0f, 0.09f, 2).bp(3300.0f, 3000.0f, 1.0f).gain(1.4f);

  // finger cymbals: "ting" that lingers in the air
  defsnd(I[I_ZILLS], "cimbalini", 0, 0, 1, 0, 0);
  lay(W_FM).hz(1850.0f).fm(1.47f, 0.8f, 0.1f).env(0.001f, 0.0f, 0.9f, 2).gain(0.45f);
  lay(W_SINE).hz(2770.0f).env(0.001f, 0.0f, 0.5f, 2).gain(0.15f);

  // frame drum with snare strings
  defsnd(I[I_BENDIR], "cornice", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(88.0f, 63.0f, 0.1f, P_OUT).env(0.002f, 0.01f, 0.38f, 3).gain(0.9f);
  lay(W_SINE).hz(230.0f, 170.0f, 0.05f, P_OUT).env(0.002f, 0.0f, 0.1f, 3).gain(0.25f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.15f, 2).bp(450.0f, 380.0f, 1.2f).gain(0.6f);

  // wooden rim stroke
  defsnd(I[I_BOMBO_RIM], "bordo_legno", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(1100.0f, 900.0f, 0.01f, P_OUT).env(0.001f, 0.0f, 0.03f, 3).gain(0.55f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.02f, 3).bp(1800.0f, 1800.0f, 2.5f).gain(1.1f);

  // Chichen Itza. Terracotta ocarina: almost a sine (the vessel resonates), a hint of the second harmonic, the
  // breath narrow on the note (stronger at the attack) and a light vibrato that comes in late
  defsnd(I[I_OCARINA], "ocarina", 0, 0, 1, 0, 0);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.035f, 0.0f, 0.3f, 2).sus(0.85f, 0.1f).vib(5.2f, 0.16f, 0.28f).gain(0.62f);
  lay(W_SINE).opt(LF_REL).hz(2.0f).env(0.03f, 0.0f, 0.2f, 2).sus(0.45f, 0.08f).vib(5.2f, 0.16f, 0.28f).gain(0.07f);
  lay(W_NOISE).env(0.015f, 0.0f, 0.08f, 2).sus(0.22f, 0.06f).bp(262.0f, 262.0f, 4.5f).key(1.0f).gain(1.0f);

  // marimba: the wooden bar with its resonator (the fundamental that lingers), the second mode two octaves up that
  // dies away at once and the mallet hit. The bars ring until they die away by themselves: the release is long
  defsnd(I[I_MARIMBA], "marimba", 0, 0, 1, 0, 0);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.002f, 0.0f, 0.7f, 3).sus(0.0f, 0.2f).gain(0.75f);
  lay(W_SINE).opt(LF_REL).hz(3.98f).env(0.001f, 0.0f, 0.1f, 3).sus(0.0f, 0.04f).gain(0.2f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(1500.0f, 1500.0f, 1.2f).key(0.6f).gain(0.3f);

  // low marimba: long bars; the octave (triangle) and the second mode (4 times) make it audible even on
  // the little speaker, which does not play below 200 Hz
  defsnd(I[I_MARIMBA_BASS], "marimba_bassa", 0, 0, 1, 0, 0);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.003f, 0.0f, 1.0f, 3).sus(0.0f, 0.12f).gain(0.7f);
  lay(W_TRI).opt(LF_REL).hz(2.0f).env(0.003f, 0.0f, 0.45f, 3).sus(0.0f, 0.08f).gain(0.2f);
  lay(W_SINE).opt(LF_REL).hz(4.0f).env(0.002f, 0.0f, 0.3f, 3).sus(0.0f, 0.05f).gain(0.3f);

  // deep drum struck by hand (huehuetl, pax): low "dum", the skin and the slap of the hand
  defsnd(I[I_HUEHUETL], "tamburo_profondo", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(80.0f, 52.0f, 0.12f, P_OUT).env(0.003f, 0.01f, 0.5f, 3);
  lay(W_SINE).hz(250.0f, 175.0f, 0.06f, P_OUT).env(0.002f, 0.0f, 0.13f, 3).gain(0.4f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.04f, 2).lp(700.0f, 250.0f).gain(0.5f);

  // turtle shell struck with a deer antler: dry "tock" with two shell resonances
  defsnd(I[I_TURTLE], "guscio_tartaruga", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(780.0f, 730.0f, 0.01f, P_OUT).env(0.001f, 0.0f, 0.035f, 3).gain(0.55f);
  lay(W_SINE).hz(1290.0f).env(0.001f, 0.0f, 0.02f, 3).gain(0.25f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 3).bp(2000.0f, 2000.0f, 2.0f).gain(0.8f);

  // gourd rattle with seeds: a soft rustle, no metal
  defsnd(I[I_SONAJA], "sonaglio", 0, 0, 1, 0, 0);
  lay(W_SNOISE).hz(6500.0f).env(0.006f, 0.0f, 0.07f, 2).bp(3000.0f, 2600.0f, 1.1f).gain(1.3f);

  // conch (the priests' call, in A): comes in flat, the filter opens with the breath
  defsnd(I[I_CONCH], "conchiglia", 0, 0, 1, 0, 0);
  lay(W_SAW).hz(196.0f, 220.0f, 0.12f, P_OUT).env(0.1f, 0.45f, 0.4f, 2).lp(280.0f, 1500.0f, 1.2f).opt(LF_CENV)
      .vib(5.0f, 0.15f, 0.25f).gain(0.7f);
  lay(W_SINE).hz(196.0f, 220.0f, 0.12f, P_OUT).env(0.1f, 0.45f, 0.4f, 2).gain(0.35f);
  lay(W_NOISE).env(0.08f, 0.4f, 0.4f, 2).bp(700.0f, 700.0f, 2.0f).gain(0.3f);

  // rain stick: the seeds falling through the thorns (dense grains) and their rustle, it swells and fades slowly
  defsnd(I[I_RAINSTICK], "bastone_pioggia", 0, 0, 1, 0, 0);
  lay(W_GRAIN).hz(1600.0f, 4200.0f).grain(400.0f, 0.003f).env(0.35f, 0.25f, 0.9f, 2).gain(0.5f);
  lay(W_SNOISE).hz(5000.0f).env(0.4f, 0.2f, 0.8f, 2).bp(2800.0f, 2800.0f, 1.0f).gain(0.25f);

  // slit drum (tunkul, teponaztli): hollow log with two wooden tongues struck with rubber; in A, the other pitches
  // from the three tom tones
  defsnd(I[I_TUNKUL], "tamburo_fessura", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(232.0f, 220.0f, 0.03f, P_OUT).env(0.001f, 0.004f, 0.28f, 3).gain(0.85f);
  lay(W_SINE).hz(612.0f, 596.0f, 0.02f, P_OUT).env(0.001f, 0.0f, 0.06f, 3).gain(0.22f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(900.0f, 700.0f, 1.4f).gain(0.4f);

  // handclaps in front of the Castillo staircase: the echo comes back from the steps like the call of the quetzal
  // (a falling "chirp", made of many small reflections)
  defsnd(I[I_CLAP_ECO], "battimani_eco", 0, 0, 1, 0, 0);
  lay(W_NOISE).env(0.001f, 0.0f, 0.06f, 3).bp(1300.0f, 1100.0f, 1.2f).gain(1.2f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(1800.0f, 1800.0f, 1.5f).gain(1.0f);
  lay(W_SINE).at(0.07f).hz(1150.0f, 520.0f, 0.14f, P_OUT).env(0.004f, 0.02f, 0.12f, 2).gain(0.3f);
  lay(W_PULSE).at(0.07f).width(0.15f).hz(1150.0f, 520.0f, 0.14f, P_OUT).env(0.004f, 0.02f, 0.12f, 2)
      .bp(1000.0f, 700.0f, 1.0f, 0.14f).gain(0.12f);

  // China. Flute with the buzzing membrane; nasal two-string fiddle; long-ringing zither
  defsnd(I[I_DIZI], "flauto_bambu", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.03f, 0.0f, 0.25f, 2).sus(0.85f, 0.08f).vib(6.0f, 0.2f, 0.2f).gain(0.5f);
  lay(W_PULSE).width(0.15f).opt(LF_REL).hz(1.0f).env(0.03f, 0.0f, 0.25f, 2).sus(0.85f, 0.08f).lp(2500.0f, 2500.0f, 1.0f)
      .key(0.5f).vib(6.0f, 0.2f, 0.2f).gain(0.08f);
  lay(W_NOISE).env(0.015f, 0.0f, 0.1f, 2).sus(0.25f, 0.06f).bp(1046.0f, 1046.0f, 3.0f).key(1.0f).gain(0.55f);

  defsnd(I[I_ERHU], "violino_cinese", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.06f, 0.0f, 0.3f, 2).sus(0.85f, 0.12f).lp(1250.0f, 1250.0f, 2.4f)
      .vib(6.2f, 0.28f, 0.15f).gain(0.5f);

  defsnd(I[I_GUZHENG], "cetra_cinese", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.001f, 0.0f, 1.2f, 3).sus(0.0f, 0.3f).gain(0.55f);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.001f, 0.0f, 0.6f, 3).sus(0.0f, 0.2f).lp(4500.0f, 1100.0f, 0.8f, 0.3f).key(0.3f)
      .gain(0.4f);

  // wood block (high and low from the three tom tones), small rising gong, big gong, cymbals, drum
  defsnd(I[I_BLOCK], "blocco", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(1350.0f, 1240.0f, 0.01f, P_OUT).env(0.001f, 0.0f, 0.05f, 3).gain(0.7f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 3).bp(2400.0f, 2400.0f, 3.0f).gain(0.6f);

  defsnd(I[I_GONG], "gong_piccolo", 0, 0, 1, 0, 0);
  lay(W_FM).hz(520.0f, 575.0f, 0.25f, P_OUT).fm(1.41f, 1.5f, 0.3f).env(0.002f, 0.0f, 0.6f, 2).gain(0.5f);
  lay(W_SINE).hz(1340.0f, 1420.0f, 0.25f, P_OUT).env(0.002f, 0.0f, 0.3f, 2).gain(0.15f);

  defsnd(I[I_GONG_BIG], "gong_grande", 0, 0, 1, 0, 0);
  lay(W_FM).hz(176.0f, 150.0f, 0.8f, P_OUT).fm(1.47f, 2.5f, 0.4f).env(0.01f, 0.0f, 2.2f, 2).gain(0.6f);
  lay(W_NOISE).env(0.005f, 0.0f, 0.4f, 2).bp(650.0f, 450.0f, 1.4f).gain(0.4f);
  lay(W_SINE).hz(96.0f).env(0.01f, 0.0f, 1.4f, 2).gain(0.3f);

  defsnd(I[I_BO], "piatti_cinesi", 0, 0, 1, 0, 0);
  lay(W_SNOISE).hz(6500.0f).env(0.002f, 0.0f, 0.32f, 2).bp(2700.0f, 2300.0f, 1.0f).gain(1.1f);
  lay(W_FM).hz(1180.0f).fm(2.76f, 2.0f, 0.6f).env(0.001f, 0.0f, 0.22f, 2).gain(0.18f);

  defsnd(I[I_TANGGU], "tamburo_cinese", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(82.0f, 56.0f, 0.1f, P_OUT).env(0.002f, 0.01f, 0.5f, 3);
  lay(W_NOISE).env(0.002f, 0.0f, 0.08f, 2).lp(1100.0f, 350.0f).gain(0.45f);
  lay(W_SINE).hz(210.0f, 140.0f, 0.06f, P_OUT).env(0.002f, 0.0f, 0.15f, 3).gain(0.35f);

  // Rome. Horn: the filter opens with the breath (LF_CENV) and the note enters slightly flat, like brass
  defsnd(I[I_BUCCINA], "corno", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL | LF_CENV).hz(0.985f, 1.0f, 0.04f, P_OUT).env(0.03f, 0.05f, 0.25f, 2).sus(0.7f, 0.1f)
      .lp(560.0f, 2200.0f, 1.2f).key(0.5f).vib(5.5f, 0.12f, 0.25f).gain(0.62f);

  defsnd(I[I_HORN], "corni", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL | LF_CENV).hz(1.0f).env(0.04f, 0.02f, 0.3f, 2).sus(0.6f, 0.15f).lp(420.0f, 1500.0f, 0.8f).key(0.3f).gain(0.6f);

  defsnd(I[I_TUBA], "tuba", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL | LF_CENV).hz(1.0f).env(0.02f, 0.02f, 0.2f, 2).sus(0.65f, 0.08f).lp(230.0f, 1000.0f, 1.1f).key(0.3f).gain(0.8f);

  // staccato strings for the ostinato, "ah" choir (the main formant of the vowel)
  defsnd(I[I_STRINGS], "archi", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.004f, 0.02f, 0.14f, 2).sus(0.0f, 0.04f).lp(2300.0f, 1200.0f, 0.8f, 0.1f).key(0.3f).gain(0.6f);

  defsnd(I[I_CHOIR], "coro", 0, 0, 1, 0, 0);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.25f, 0.0f, 0.5f, 2).sus(0.85f, 0.4f).bp(780.0f, 780.0f, 2.2f).vib(5.0f, 0.1f, 0.3f).gain(1.5f);

  // war drum, military snare drum, timpani (tuned by the three tom tones), anvil, cymbal
  defsnd(I[I_WARDRUM], "tamburo_guerra", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(72.0f, 45.0f, 0.12f, P_OUT).env(0.002f, 0.01f, 0.55f, 3);
  lay(W_NOISE).env(0.002f, 0.0f, 0.08f, 2).lp(1400.0f, 350.0f).gain(0.55f);


  defsnd(I[I_SNARE_MIL], "rullante_militare", 0, 0, 1, 0, 0);
  lay(W_SNOISE).hz(8000.0f).env(0.001f, 0.005f, 0.14f, 3).bp(2100.0f, 1700.0f, 0.8f).gain(1.5f);
  lay(W_TRI).hz(205.0f, 165.0f, 0.04f, P_OUT).env(0.001f, 0.0f, 0.06f, 2).gain(0.7f);
  lay(W_CRACK).hz(2200.0f).env(0.001f, 0.0f, 0.1f, 2).bp(2500.0f, 2500.0f, 1.2f).gain(0.3f);

  defsnd(I[I_TIMPANI], "timpani", 0, 0, 1, 0, 0);
  lay(W_SINE).hz(123.47f, 121.0f, 0.3f).env(0.002f, 0.02f, 0.6f, 2).gain(0.8f);
  lay(W_SINE).hz(185.0f).env(0.002f, 0.0f, 0.3f, 2).gain(0.32f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.03f, 2).lp(700.0f, 400.0f).gain(0.35f);

  defsnd(I[I_ANVIL], "incudine", 0, 0, 1, 0, 0);
  lay(W_FM).hz(940.0f).fm(2.76f, 1.4f, 0.2f).env(0.001f, 0.0f, 0.35f, 2).gain(0.45f);
  lay(W_SINE).hz(2350.0f).env(0.001f, 0.0f, 0.2f, 2).gain(0.1f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(2400.0f, 2400.0f, 1.5f).gain(0.3f);

  defsnd(I[I_CYMBAL], "piatto_scuro", 0, 0, 1, 0, 0);
  lay(W_SNOISE).hz(7500.0f).env(0.002f, 0.02f, 1.3f, 2).bp(3200.0f, 2600.0f, 0.7f).gain(0.8f);
  lay(W_SNOISE).hz(5000.0f).env(0.002f, 0.0f, 0.3f, 2).bp(1800.0f, 1800.0f, 0.9f).gain(0.4f);

  // title and victory: FM bell, soft pad (triangles), glass arpeggio, soft bass
  defsnd(I[I_BELL], "campana", 0, 0, 1, 0, 0);
  lay(W_FM).opt(LF_REL).hz(1.0f).fm(3.5f, 1.4f, 0.1f).env(0.002f, 0.0f, 1.6f, 2).sus(0.0f, 0.4f).gain(0.55f);

  defsnd(I[I_WARM], "tappeto_caldo", 0, 0, 1, 0, 0);
  lay(W_TRI).opt(LF_REL).hz(1.0f).env(0.45f, 0.0f, 1.0f, 2).sus(0.8f, 0.6f).vib(4.0f, 0.09f).gain(0.65f);

  defsnd(I[I_GLASS], "cristallo", 0, 0, 1, 0, 0);
  lay(W_FM).opt(LF_REL).hz(1.0f).fm(2.0f, 1.3f, 0.0f).env(0.002f, 0.0f, 0.4f, 3).sus(0.0f, 0.15f).gain(0.52f);

  defsnd(I[I_BASS_SOFT], "basso_morbido", 0, 0, 1, 0, 0);
  lay(W_SINE).opt(LF_REL).hz(1.0f).env(0.004f, 0.03f, 0.4f, 2).sus(0.6f, 0.08f).gain(0.7f);
  lay(W_SAW).opt(LF_REL).hz(1.0f).env(0.004f, 0.03f, 0.3f, 2).sus(0.4f, 0.08f).lp(800.0f, 800.0f, 0.7f).key(0.3f).gain(0.3f);
}

// --- the tunes (original compositions) --------------------------------------------------------------
// Drum rows: K kick, S snare, H hi-hat, O open hi-hat, C cymbal, T tom (1 2 3), P handclaps;
// x normal, X accent, o light. Patterns: bass with the chord degrees (1 3 5 7 8, b 2 4 6; < > ^ approach
// notes to the next chord), chords and pad with x (plays) and - (holds), arpeggio with the indices 0-9
// of the chord notes from the bottom. The schemes say which pattern (a, b, c...) to use in each bar.

static void song_title(SongSrc& s) {
  // C major, 96 BPM: adventure in space. Intro with the bell over the suspended chords of the Lydian mode
  // (D major over C: the F sharp), A (soft melody), B (rising toward the fifth, the bell in thirds),
  // A' (the bell in unison), coda like the intro that leads back to A. 32 bars, loop from bar 5.
  src_defaults(s);
  s.name = "titolo"; s.bpm = 96.0f; s.swing = 0.5f; s.loop = 4; s.key = 0; s.mode = M_MAJ; s.gain = 0.72f;
  s.chords =
    "Cmaj7 | D/C | Cmaj7 | D/C |"
    "C | G/B | Am7 | Fmaj7 | C | G/B | Fmaj7 | G |"
    "Am | Em | F | C | Dm7 | Em7 | Fmaj7 | Gsus4 G |"
    "C | G/B | Am7 | Fmaj7 | C | G/B | Fmaj7 G | C |"
    "Cmaj7 | D/C | Cmaj7 | D/C |";
  s.lead =
    // intro: the bell
    "r:4 G4:2 C5:2 E5:8 | F#5:6 E5:2 D5:8 | r:4 G4:2 C5:2 E5:4 G5:4 | F#5:4 A5:4 D5:8 |"
    // A
    "E5:4 G5:4 C6:6 B5:2 | B5:4 A5:2 G5:2 D5:8 | C6:4 B5:2 A5:2 E5:4 G5:4 | A5:12 r:4 |"
    "E5:4 G5:4 C6:4 D6:4 | E6:6 D6:2 B5:4 G5:4 | A5:4 C6:4 E6:4 C6:4 | D6:8 B5:4 G5:4 |"
    // B
    "A5:6 B5:2 C6:4 A5:4 | G5:6 A5:2 B5:4 G5:4 | F5:4 A5:4 C6:6 A5:2 | G5:8 E5:8 |"
    "F5:4 A5:4 C6:4 D6:4 | E6:4 D6:2 B5:2 G5:8 | A5:4 C6:4 E6:8 | D6:8 B5:4 D6:4 |"
    // A'
    "E5:4 G5:4 C6:6 B5:2 | B5:4 A5:2 G5:2 D5:8 | C6:4 B5:2 A5:2 E5:4 G5:4 | A5:12 r:4 |"
    "E5:4 G5:4 C6:4 E6:4 | D6:6 B5:2 G5:4 D5:4 | A5:4 C6:4 B5:4 D6:4 | C6:12 r:4 |"
    // coda
    "r:4 G4:2 C5:2 E5:8 | F#5:6 E5:2 D5:8 | r:4 G4:2 C5:2 E5:4 G5:4 | F#5:4 A5:4 D5:4 B4:2 D5:2 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.36f, 0.0f, 0.25f, 0.9f, 0);
  s.tl2 = tcfg(I_BELL, 0.42f, 0.1f, 0.3f, 0.95f, 0);
  s.larr = "xxxx ........ ........ ........ xxx.";   // the last bar of the coda: the melody leads back to A
  s.tc[T_HARM] = tcfg(I_BELL, 0.24f, -0.25f, 0.3f, 0.95f, 0);
  s.harm = ".... ........ tttttttt uuuuuuuu ....";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.9f, 36);
  s.pat[0][0] = "1------- 5---8---";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1------- 1-------";       // two chords in the bar
  s.arr[0] = "bbbb aaaaaaaa aaaaaaac aaaaaaca bbba";
  s.tc[T_PAD] = tcfg(I_WARM, 0.15f, -0.15f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.17f, 0.3f, 0.35f, 0.9f, 67);
  s.pat[3][0] = "0-1-2-3-1-2-3-4-";
  s.arr[3] = "aaaa ........ aaaaaaaa ........ aaaa";
  // kick, wooden rim, hi-hat, open hi-hat, finger cymbals (the stars), timpani in C, handclaps
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_HAT, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.35f, 0.3f, 0.12f, 0.1f, 0.16f, 0.36f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.tom[0] = 1.059f; s.tom[1] = 0.794f; s.tom[2] = 0.891f;   // C, G, A
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "o.o. o.o. o.o. o.o.";
  s.drum[1][DK_KICK] = "x... ..x. x... ...."; s.drum[1][DK_SNARE] = ".... x... .... x..."; s.drum[1][DK_HAT] = "o.o. o.oo o.o. o.o.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... .... .... ....";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... ...."; s.drum[3][DK_TOM] = ".... .... aaaa aaaa";
  s.drum[4][DK_TOM] = "1... .... 2... 2.2."; s.drum[4][DK_CRASH] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x... .... x.x. x.x."; s.drum[5][DK_SNARE] = ".... x... ..x. x.xx"; s.drum[5][DK_HAT] = "o.o. o.o. o.o. o.o.";
  s.drum[5][DK_TOM] = "1... .... .... ....";   // end of the coda: it starts again with A
  s.darr = "ccce aaaaaaaa bbbbbbbd aaaaaaaa cccf";
  s.dly_mix = 0.28f; s.dly_fb = 0.35f;
}

static void song_victory(SongSrc& s) {
  // C major, 120 BPM: three-bar fanfare (horn with the horns in thirds, bell, timpani), plays once.
  src_defaults(s);
  s.name = "vittoria"; s.bpm = 120.0f; s.swing = 0.5f; s.loop = -1; s.key = 0; s.mode = M_MAJ; s.gain = 1.25f;
  s.chords = "C | F G | C |";
  s.lead = "G4:1 G4:1 G4:1 r:1 C5:4 E5:2 G5:6 | A5:4 F5:4 B5:4 D6:4 | C6:16 |";
  s.tc[T_LEAD] = tcfg(I_BUCCINA, 0.45f, 0.0f, 0.25f, 0.92f, 0);
  s.tc[T_HARM] = tcfg(I_HORN, 0.32f, -0.25f, 0.2f, 0.9f, 0);
  s.harm = "ttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.36f, 0.0f, 0.0f, 0.9f, 36);
  s.pat[0][0] = "1-.. 1-.. 1-.. 1-..";
  s.pat[0][1] = "1------- 1-------";
  s.pat[0][2] = "1---------------";
  s.arr[0] = "abc";
  s.tc[T_PAD] = tcfg(I_WARM, 0.16f, -0.15f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "..a";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.2f, 0.3f, 0.35f, 0.9f, 67);
  s.pat[3][0] = "01234567--------";
  s.arr[3] = "..a";
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CYMBAL, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.5f, 0.4f, 0.2f, 0.15f, 0.3f, 0.45f, 0.3f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.tom[0] = 1.059f; s.tom[1] = 0.794f; s.tom[2] = 0.707f;   // C, G, F
  s.drum[0][DK_TOM] = "1... .... .... ...."; s.drum[0][DK_SNARE] = ".... .... ..x. x...";
  s.drum[1][DK_TOM] = "3... .... 2... ...."; s.drum[1][DK_SNARE] = ".... .... rrrr RRRR";
  s.drum[2][DK_KICK] = "x... .... .... ...."; s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... .... .... ....";
  s.darr = "abc";
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "blaster",             0xA3D58577u, 2.106737f,    0 },
  { "cristalli",           0x272EE1B3u, 0.4665188f,   2 },
  { "ghiaccio_secco",      0x9B7867C3u, 0.8556951f,  11 },
  { "fiamma",              0x7597CC58u, 1.181021f,   20 },
  { "lava",                0x58317832u, 1.144408f,   32 },
  { "razzi",               0xCAFA245Fu, 0.9936234f,  44 },
  { "balzo_lunare",        0xF4C3FD1Fu, 1.075351f,   62 },
  { "schianto",            0x07A3317Du, 1.905933f,   74 },
  { "tempesta_gelata",     0x5D5EBDE6u, 0.5978668f,  95 },
  { "eruzione",            0xB9036192u, 1.270514f,  104 },
  { "speciale_pronto",     0x87B23D66u, 1.112329f,  119 },
  { "salto",               0x378F5571u, 1.15189f,   121 },
  { "atterraggio",         0xE035D013u, 1.075755f,  123 },
  { "trampolino",          0x9E2CDEA7u, 1.558477f,  129 },
  { "bomba_giu",           0xF13E5739u, 1.493134f,  132 },
  { "esplosione",          0xD9EE4A5Eu, 2.059417f,  144 },
  { "esplosione_piccola",  0x47F28F20u, 1.426952f,  162 },
  { "talismano",           0x584AFCC4u, 1.201616f,  174 },
  { "bomba_presa",         0xD888526Eu, 0.7959376f, 189 },
  { "bonus_velocita",      0xA06D3FDBu, 1.103541f,  612 },
  { "bonus_furia",         0xE32B9208u, 2.413066f,  627 },
  { "bonus_invincibile",   0x1EEC3B03u, 1.677627f,  639 },
  { "bonus_carica",        0xB98E3747u, 1.114341f,  651 },
  { "bonus_finito",        0x1A4F8159u, 0.6028065f, 660 },
  { "colpito",             0x3E9A202Bu, 2.099108f,  201 },
  { "a_terra",             0x368A165Au, 1.875233f,  203 },
  { "rientro",             0xE7D0ED77u, 1.453423f,  206 },
  { "colpo",               0x179BA63Cu, 0.9644304f, 218 },
  { "sconfitto",           0x483112E4u, 1.095479f,  224 },
  { "cassa_colpita",       0xFDE25BD8u, 1.241967f,  338 },
  { "cassa_rotta",         0x40FAC7DDu, 1.083091f,  347 },
  { "capsula",             0x68F7DEE3u, 1.408267f,  359 },
  { "esploratore_salvato", 0x803154AFu, 1.314319f,  371 },
  { "aiuto",               0xC1EAF2D5u, 1.321921f,  398 },
  { "cancello",            0x8AA9ADBDu, 1.205914f,  416 },
  { "cancello_chiuso",     0xAB0BC025u, 1.800599f,  662 },
  { "zona_finita",         0xE37A4A0Fu, 2.187463f,  428 },
  { "ondata",              0xB0EE1A56u, 1.181561f,  437 },
  { "stella",              0xBB69EC78u, 1.053066f,  441 },
  { "tutti_giu",           0x4FF43264u, 1.654689f,  450 },
  { "menu_sposta",         0x641E7B99u, 0.9857377f, 458 },
  { "menu_ok",             0x5A7A0DC5u, 1.051399f,  464 },
  { "menu_indietro",       0x600E338Du, 1.051399f,  468 },
  { "carte",               0x71D14BDFu, 0.6216326f, 472 },
  { "carta_scelta",        0x64256DD6u, 1.134715f,  481 },
  { "pausa",               0x895783DBu, 0.7999992f, 490 },
  { "compito",             0xF2CB56FDu, 1.708014f,  689 },
  { "bersaglio_abbattuto", 0x5F5A144Du, 1.553351f,  707 },
  { "carro_arrivato",      0x416830A4u, 1.139751f,  725 },
  { "conto_alla_rovescia", 0x86EEA730u, 1.075674f,  746 },
  { "miniboss",            0xF01440EFu, 2.104426f,  755 },
  { "miniboss_sconfitto",  0x248AD346u, 1.606973f,  782 },
  { "livello",             0x460F6363u, 2.514153f,  812 },
  { "esperienza",          0x6F7D2720u, 1.070894f,  836 },
};

void sounds_comune(SoundFile& f) {
  f.name = "sounds/comune.cpp";
  define_sounds(f.snd);
  define_instruments(f.ins);
  f.song[MUS_TITLE] = song_title;
  f.song[MUS_VICTORY] = song_victory;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

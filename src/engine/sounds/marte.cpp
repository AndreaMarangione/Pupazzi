// Mars (0.8): the sounds of its monsters (dune spiders, sand spitters, dust devils, mad rovers), of the
// mini-bosses (the same creatures, bigger), of the sand storms and of Phobos and Deimos; the tunes of its maps
// (Dune Rosse, Valles Marineris, Polo Nord) and of the caldera of Olympus Mons. The ids are in audio.h (block
// of Mars), the instruments in audio_int.h. The fall into a ravine of Mars plays the Moon's SND_CREVASSE.
#include "engine/audio_int.h"
#include <string.h>

// Mars has a thin, dusty air that the wind fills: its creatures are dry and sandy (chitin that clicks, sand that
// hisses and pours), its rovers are machines gone mad (an electric whine, rattling gears, metal), its moons are
// huge rocks. The frequent ones (the digging, the whirl, the engine, the gusts) are soft or short and made to join
// the next one; the hits, the falls and the roar are loud. Each one has its body above 200 Hz, where the little
// speaker plays, its weight below for the TV, and stays clear of the shrill band above 6 kHz.
static void define_sounds(SDef* S) {
  // the spider rears up with its front legs raised, before the leap (0.5 s): the legs going up, the chelicerae
  // chattering faster and faster ("trrr", a train of clicks), the warning hiss of a cat and a raspy growl under it.
  // It ends before the leap
  defsnd(S[SND_SPIDER_HISS], "ragno_soffio", -14.0f, PR_MID, 2, 0.06f, 0.08f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.05f, 2).bp(1100.0f, 900.0f, 1.4f).gain(0.6f);
  lay(W_PULSE).width(0.12f).hz(32.0f, 46.0f, 0.25f, P_OUT).env(0.01f, 0.14f, 0.12f, 2).bp(2200.0f, 2600.0f, 3.5f).gain(1.1f);
  lay(W_SNOISE).at(0.03f).hz(4500.0f).env(0.05f, 0.12f, 0.2f, 2).bp(2600.0f, 2100.0f, 2.0f).gain(0.9f);
  lay(W_NOISE).at(0.03f).env(0.05f, 0.12f, 0.16f, 2).bp(1400.0f, 1250.0f, 2.0f).gain(0.4f);
  lay(W_SAW).at(0.03f).env(0.04f, 0.1f, 0.12f, 2).hz(118.0f, 104.0f).bp(700.0f, 650.0f, 2.5f).vib(11.0f, 0.8f).gain(0.35f);

  // the spider leaps along its short lane: the legs pushing off (a dry tick-tick of chitin and a little thump),
  // the body cutting the air (a quick whoosh going up) and the "zip" of a cartoon jump
  defsnd(S[SND_SPIDER_LEAP], "ragno_balzo", -13.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_PULSE).width(0.1f).hz(62.0f, 48.0f).env(0.002f, 0.035f, 0.02f, 2).bp(2300.0f, 2300.0f, 3.0f).gain(1.2f);
  lay(W_SINE).env(0.002f, 0.01f, 0.06f, 2).hz(240.0f, 140.0f, 0.05f, P_OUT).gain(0.45f);
  lay(W_NOISE).at(0.02f).env(0.04f, 0.0f, 0.12f, 2).bp(650.0f, 2600.0f, 1.5f, 0.14f).ccurve(P_OUT).gain(1.0f);
  lay(W_TRI).at(0.02f).env(0.004f, 0.02f, 0.07f, 2).hz(420.0f, 1150.0f, 0.08f, P_OUT).gain(0.35f);

  // a cobweb laid on the ground where the spider lands: the silk shooting out ("thwip", a whistle that drops), the
  // threads stretching like a rubber band (a wobbling "boyoing") and sticking with a soft wet splat
  defsnd(S[SND_WEB], "ragnatela", -15.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_SINE).env(0.002f, 0.0f, 0.07f, 2).hz(1500.0f, 520.0f, 0.06f, P_OUT).gain(0.5f);
  lay(W_NOISE).env(0.002f, 0.0f, 0.04f, 2).bp(2400.0f, 1400.0f, 2.0f).gain(0.5f);
  lay(W_TRI).at(0.04f).env(0.006f, 0.03f, 0.18f, 2).hz(300.0f, 250.0f, 0.2f).vib(21.0f, 1.6f).opt(LF_VIBENV).gain(0.7f);
  lay(W_SAW).at(0.04f).env(0.006f, 0.02f, 0.14f, 2).hz(300.0f, 250.0f, 0.2f).vib(21.0f, 1.6f).opt(LF_VIBENV)
      .bp(1100.0f, 900.0f, 3.0f).gain(0.25f);
  lay(W_NOISE).at(0.05f).env(0.004f, 0.01f, 0.09f, 2).lp(1400.0f, 450.0f, 1.0f).gain(0.8f);

  // digging under the sand, the mound that runs (it repeats every 0.75 s while the spitter moves, and as it comes out
  // and dives back): sand pouring and hissing that swells and fades, made to join the next one, a soft low rush under
  // it and three scrapes of the body pushing through ("shff")
  defsnd(S[SND_SAND_DIG], "sabbia_scava", -18.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_SNOISE).hz(4000.0f).env(0.16f, 0.24f, 0.4f, 2).bp(1500.0f, 1000.0f, 1.0f).gain(0.85f);
  lay(W_GRAIN).hz(900.0f, 3200.0f).grain(240.0f, 0.005f).env(0.16f, 0.24f, 0.36f, 2).gain(0.45f);
  lay(W_NOISE).env(0.18f, 0.24f, 0.38f, 2).lp(420.0f, 320.0f, 0.9f).gain(0.8f);
  for (int k = 0; k < 3; ++k)
    lay(W_SNOISE).at(0.06f + 0.22f * (float)k).hz(5000.0f).env(0.03f, 0.02f, 0.1f, 2).bp(2200.0f, 1500.0f, 1.8f)
        .gain(k == 1 ? 0.75f : 0.6f);

  // the jet of sand, the spitter's blow along its lane: its throat heaving the sand up ("HUAH", a low voice on the
  // vowel a), the pop of its mouth and the blast of sand rushing out and away, gritty and dry
  defsnd(S[SND_SAND_JET], "getto_di_sabbia", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_SAW).env(0.012f, 0.03f, 0.1f, 2).hz(105.0f, 80.0f, 0.12f).bp(620.0f, 560.0f, 2.5f).gain(1.1f);
  lay(W_SAW).env(0.012f, 0.03f, 0.1f, 2).hz(105.0f, 80.0f, 0.12f).bp(1150.0f, 1000.0f, 3.5f).gain(0.5f);
  lay(W_SINE).at(0.03f).env(0.002f, 0.02f, 0.14f, 2).hz(210.0f, 70.0f, 0.1f, P_OUT).gain(0.75f);
  lay(W_SNOISE).at(0.03f).hz(5000.0f).env(0.006f, 0.08f, 0.32f, 2).bp(800.0f, 2000.0f, 1.0f, 0.12f).ccurve(P_OUT).gain(1.6f);
  lay(W_NOISE).at(0.03f).env(0.01f, 0.08f, 0.3f, 2).lp(700.0f, 400.0f, 0.8f).gain(0.9f);
  lay(W_GRAIN).at(0.04f).hz(1200.0f, 3400.0f).grain(380.0f, 0.004f).env(0.01f, 0.1f, 0.3f, 2).gain(0.4f);

  // the dust devil spinning, a little whirlwind going round and round ("fwoo-fwoo-fwoo", three turns of the wind,
  // each one higher), the whistle of the air in the spiral and the dust it carries. Soft: a swarm whirls all the time
  defsnd(S[SND_DEVIL_WHIRL], "diavoletto_vortice", -16.0f, PR_LOW, 2, 0.08f, 0.15f);
  {
    const float c0[3] = { 600.0f, 780.0f, 1000.0f }, c1[3] = { 1300.0f, 1700.0f, 2200.0f };
    for (int k = 0; k < 3; ++k)
      lay(W_NOISE).at(0.11f * (float)k).env(0.05f, 0.0f, 0.12f, 2).bp(c0[k], c1[k], 2.6f, 0.17f).gain(k == 1 ? 1.1f : 1.0f);
  }
  lay(W_SINE).at(0.03f).env(0.08f, 0.15f, 0.2f, 2).hz(820.0f, 1350.0f, 0.4f).vib(9.0f, 1.2f).gain(0.18f);
  lay(W_GRAIN).hz(1200.0f, 2800.0f).grain(90.0f, 0.01f).env(0.06f, 0.2f, 0.2f, 2).gain(0.2f);
  lay(W_NOISE).env(0.08f, 0.15f, 0.2f, 2).lp(500.0f, 500.0f, 0.8f).gain(0.4f);

  // the mad rover's engine (it repeats while it drives, and three times in a row as it revs up before the charge):
  // the electric whine of its motors going up ("nyeeew"), the gears and the wheels rattling, the chassis humming.
  // Rounded at both ends: repeated, it is one engine that labours
  defsnd(S[SND_ROVER_ENGINE], "rover_motore", -18.0f, PR_LOW, 2, 0.05f, 0.15f);
  lay(W_SAW).env(0.04f, 0.14f, 0.16f, 2).hz(165.0f, 235.0f, 0.3f, P_OUT).bp(1050.0f, 1350.0f, 2.2f).gain(0.9f);
  lay(W_PULSE).width(0.25f).env(0.04f, 0.14f, 0.16f, 2).hz(330.0f, 470.0f, 0.3f, P_OUT).lp(2000.0f, 2000.0f, 0.8f).gain(0.2f);
  lay(W_PULSE).width(0.08f).hz(26.0f, 34.0f, 0.3f).env(0.03f, 0.16f, 0.14f, 2).bp(1500.0f, 1700.0f, 2.0f).gain(0.9f);
  lay(W_SAW).env(0.05f, 0.12f, 0.17f, 2).hz(55.0f, 66.0f, 0.3f).lp(320.0f, 320.0f, 1.0f).gain(0.3f);

  // the rover crashes into a wall and stays stunned (2 s): the metal body slamming ("CLANG" and the crunch of its
  // panels), the thud, a spring that jumped out wobbling ("boing-oing-oing") and its little computer beeping, dizzy,
  // going down ("bee-boo")
  defsnd(S[SND_ROVER_CRASH], "rover_schianto", -9.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_FM).env(0.001f, 0.0f, 0.45f, 2).hz(285.0f).fm(1.41f, 4.0f, 0.3f).gain(0.6f);
  lay(W_FM).env(0.001f, 0.0f, 0.25f, 2).hz(760.0f).fm(2.76f, 2.0f, 0.2f).gain(0.25f);
  lay(W_CRACK).hz(320.0f, 90.0f).env(0.002f, 0.04f, 0.3f, 2).bp(1500.0f, 900.0f, 1.2f).gain(1.8f);
  lay(W_SINE).env(0.002f, 0.02f, 0.28f, 2).hz(150.0f, 45.0f, 0.16f, P_OUT).gain(0.8f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.18f, 2).lp(3200.0f, 500.0f, 0.8f, 0.18f).gain(1.1f);
  lay(W_TRI).at(0.12f).env(0.004f, 0.05f, 0.5f, 2).hz(190.0f, 330.0f, 0.12f, P_OUT).vib(8.5f, 1.8f).opt(LF_VIBENV).gain(0.55f);
  lay(W_PULSE).width(0.5f).at(0.48f).env(0.004f, 0.08f, 0.03f, 2).hz(1180.0f).lp(2600.0f, 2600.0f).gain(0.22f);
  lay(W_PULSE).width(0.5f).at(0.62f).env(0.004f, 0.14f, 0.06f, 2).hz(880.0f, 830.0f, 0.15f).lp(2400.0f, 2400.0f).gain(0.22f);

  // the rover's drill spinning in front of it: the motor winding up ("vvvIIII"), the bit grinding and the grit
  // flying. A voice that stays on as long as the drill keeps asking for it (like the flame), released 0.4 s after the
  // last request: once is a short burst, repeated it is one long drill and never a machine gun
  defsnd(S[SND_DRILL], "trapano", -14.0f, PR_MID, 2, 0.03f, 0.0f);
  S[SND_DRILL].flags = SF_LOOP; S[SND_DRILL].keep = 0.4f;
  lay(W_SAW).env(0.03f, 0.0f, 0.2f, 2).sus(0.85f, 0.14f).hz(150.0f, 520.0f, 0.32f, P_OUT).bp(1300.0f, 1900.0f, 2.0f, 0.32f)
      .vib(13.0f, 0.35f, 0.3f).gain(0.75f);
  lay(W_PULSE).width(0.15f).env(0.03f, 0.0f, 0.2f, 2).sus(0.85f, 0.14f).hz(26.0f, 58.0f, 0.32f, P_OUT).bp(1100.0f, 1100.0f, 2.0f)
      .gain(0.7f);
  lay(W_NOISE).env(0.15f, 0.0f, 0.2f, 2).sus(0.8f, 0.16f).bp(2600.0f, 2600.0f, 1.6f).gain(0.45f);
  lay(W_CRACK).hz(300.0f).env(0.2f, 0.0f, 0.2f, 2).sus(0.9f, 0.16f).bp(3200.0f, 3200.0f, 1.5f).gain(0.6f);
  lay(W_SAW).env(0.05f, 0.0f, 0.2f, 2).sus(0.8f, 0.14f).hz(52.0f, 78.0f, 0.32f, P_OUT).lp(360.0f, 360.0f, 1.0f).gain(0.25f);

  // the storm is coming (the 3 s of the warning, with "ARRIVA LA TEMPESTA!"): the wind getting up, from a breath to a
  // roar that leads into the first gust; its howl rising on two notes a fifth apart, a ghostly "whoooo" under it, the
  // sand starting to run and the rumble of the air
  defsnd(S[SND_STORM_COME], "tempesta_arriva", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_STORM_COME].duck = 0.8f;
  lay(W_SNOISE).hz(3600.0f).env(2.3f, 0.35f, 1.0f, 1).bp(280.0f, 900.0f, 1.1f, 2.6f).ccurve(P_IN).gain(1.6f);
  lay(W_NOISE).at(0.3f).env(2.0f, 0.3f, 0.9f, 1).bp(480.0f, 1250.0f, 7.0f, 2.3f).ccurve(P_IN).gain(1.9f);
  lay(W_NOISE).at(0.9f).env(1.4f, 0.3f, 0.8f, 1).bp(720.0f, 1880.0f, 8.0f, 1.7f).ccurve(P_IN).gain(1.3f);
  lay(W_TRI).at(0.5f).env(1.6f, 0.4f, 0.6f, 2).hz(310.0f, 470.0f, 2.0f, P_IN).vib(4.5f, 0.7f).gain(0.12f);
  lay(W_GRAIN).at(0.8f).hz(1200.0f, 3200.0f).grain(260.0f, 0.005f).env(1.6f, 0.3f, 0.9f, 1).gain(0.3f);
  lay(W_NOISE).env(2.2f, 0.4f, 1.0f, 1).lp(180.0f, 260.0f, 0.9f, 2.6f).gain(1.0f);

  // a gust of the storm (one every 100 frames while the wind blows): 2.25 s, so the next one starts while this one
  // is still at half its strength and together they are one wind that swells and drops for the whole storm. The rush
  // of the air, a soft whistle, the sand hissing and hitting, the rumble. Noise all through, no tune and only a small
  // sweep: it never sounds the same twice, and it is not a "whoosh" that comes back every second and a half
  defsnd(S[SND_STORM_GUST], "tempesta_raffica", -14.0f, PR_MID, 2, 0.08f, 0.5f);
  S[SND_STORM_GUST].duck = 0.85f;
  lay(W_SNOISE).hz(3600.0f).env(0.55f, 0.5f, 1.2f, 1).bp(500.0f, 800.0f, 0.9f, 1.0f).ccurve(P_OUT).gain(1.5f);
  lay(W_NOISE).env(0.55f, 0.5f, 1.2f, 1).lp(250.0f, 250.0f, 0.9f).gain(1.0f);
  lay(W_NOISE).at(0.05f).env(0.6f, 0.3f, 1.2f, 1).bp(900.0f, 1150.0f, 5.0f, 0.9f).gain(0.6f);
  lay(W_SNOISE).at(0.1f).hz(5000.0f).env(0.5f, 0.4f, 1.15f, 1).bp(2600.0f, 2400.0f, 1.2f).gain(0.3f);
  lay(W_GRAIN).at(0.1f).hz(1300.0f, 3200.0f).grain(280.0f, 0.004f).env(0.5f, 0.45f, 1.1f, 1).gain(0.3f);

  // a moon falls into the arena (one coming down from the sky, or Phobos landing from its jump): a huge rock hitting
  // the ground, the boom, the crust cracking, the rocks raining down and a deep stony ring, as if the whole caldera
  // rang like a bell; the rumble of its shock wave rolling away
  defsnd(S[SND_MOON_FALL], "luna_cade", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_MOON_FALL].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.04f, 0.6f, 2).hz(100.0f, 34.0f, 0.35f, P_OUT).gain(0.9f);
  lay(W_SINE).env(0.002f, 0.02f, 0.26f, 2).hz(290.0f, 130.0f, 0.14f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.002f, 0.05f, 0.5f, 2).lp(3200.0f, 320.0f, 0.8f, 0.45f).ccurve(P_OUT).gain(1.4f);
  lay(W_CRACK).hz(300.0f, 70.0f).env(0.005f, 0.08f, 0.45f, 2).bp(1300.0f, 700.0f, 1.0f).gain(1.7f);
  lay(W_CRACK).at(0.16f).hz(55.0f, 14.0f).env(0.02f, 0.3f, 0.5f, 2).bp(1700.0f, 1200.0f, 1.3f).gain(1.1f);
  lay(W_FM).at(0.01f).env(0.002f, 0.0f, 1.1f, 2).hz(236.0f, 224.0f, 1.0f).fm(1.47f, 2.0f, 0.2f).gain(0.3f);
  lay(W_NOISE).at(0.06f).env(0.08f, 0.25f, 0.8f, 2).bp(520.0f, 220.0f, 1.1f, 1.0f).ccurve(P_OUT).gain(1.0f);

  // a moon rises into the sky (the one down goes back up, or Phobos jumps): the ground letting it go (a crack and the
  // dust), a heavy whoosh that speeds up as it climbs ("whooOOOP") and a faint sparkle of space at the top
  defsnd(S[SND_MOON_RISE], "luna_sale", -11.0f, PR_HIGH, 1, 0.02f, 0.2f);
  lay(W_CRACK).hz(150.0f, 50.0f).env(0.004f, 0.04f, 0.2f, 2).bp(950.0f, 700.0f, 1.2f).gain(1.2f);
  lay(W_SINE).env(0.002f, 0.01f, 0.18f, 2).hz(170.0f, 70.0f, 0.1f, P_OUT).gain(0.6f);
  lay(W_NOISE).at(0.04f).env(0.4f, 0.08f, 0.35f, 2).bp(300.0f, 1800.0f, 1.3f, 0.6f).ccurve(P_IN).gain(2.0f);
  lay(W_SINE).at(0.04f).env(0.35f, 0.08f, 0.3f, 2).hz(90.0f, 330.0f, 0.6f, P_IN).gain(0.45f);
  lay(W_TRI).at(0.04f).env(0.35f, 0.08f, 0.3f, 2).hz(180.0f, 660.0f, 0.6f, P_IN).gain(0.2f);
  lay(W_FM).at(0.5f).env(0.004f, 0.0f, 0.45f, 3).hz(1320.0f).fm(2.0f, 0.9f, 0.0f).gain(0.14f);

  // a meteorite lands (from the moon in the sky, on its red circle): the last instant of its fall (a whizz that drops),
  // the hot rock hitting the ground (thud, crunch, the pebbles flying) and the sizzle of the stone cooling. Short: in
  // the last phase they come in volleys
  defsnd(S[SND_METEOR], "meteorite", -12.0f, PR_HIGH, 3, 0.06f, 0.08f);
  lay(W_SINE).env(0.02f, 0.0f, 0.07f, 2).hz(2300.0f, 900.0f, 0.09f, P_IN).gain(0.22f);
  lay(W_NOISE).env(0.03f, 0.0f, 0.06f, 2).bp(3000.0f, 1600.0f, 2.0f, 0.09f).gain(0.4f);
  lay(W_SINE).at(0.08f).env(0.002f, 0.015f, 0.22f, 2).hz(210.0f, 55.0f, 0.14f, P_OUT).gain(0.8f);
  lay(W_NOISE).at(0.08f).env(0.002f, 0.02f, 0.25f, 2).lp(3500.0f, 380.0f, 0.8f, 0.24f).gain(1.2f);
  lay(W_CRACK).at(0.08f).hz(420.0f, 110.0f).env(0.003f, 0.04f, 0.24f, 2).bp(1700.0f, 1100.0f, 1.2f).gain(1.5f);
  lay(W_NOISE).at(0.12f).env(0.03f, 0.06f, 0.32f, 2).bp(3400.0f, 2800.0f, 2.2f).gain(0.25f);

  // the roar of the two moons together (at 2/3 and at 1/3 of their health): Phobos, big, low and round ("GROOOAR", the
  // vowel opening), and a moment later Deimos, smaller and higher ("RAAAH", about an octave up), the rocks of the
  // caldera rattling and the ground rumbling under them. Big but cartoon
  defsnd(S[SND_MOONS_ROAR], "lune_ruggito", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_MOONS_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.6f, 0.55f, 2).hz(70.0f, 60.0f, 1.0f, P_OUT).bp(400.0f, 680.0f, 2.5f, 0.6f).vib(5.5f, 0.6f).gain(1.4f);
  lay(W_SAW).env(0.12f, 0.6f, 0.55f, 2).hz(70.0f, 60.0f, 1.0f, P_OUT).bp(850.0f, 1100.0f, 3.5f, 0.6f).vib(5.5f, 0.6f).gain(0.6f);
  lay(W_SAW).at(0.18f).env(0.1f, 0.5f, 0.5f, 2).hz(148.0f, 176.0f, 0.5f, P_OUT).bp(950.0f, 1350.0f, 3.0f, 0.5f).vib(7.5f, 0.9f)
      .gain(0.9f);
  lay(W_SAW).at(0.18f).env(0.1f, 0.5f, 0.5f, 2).hz(148.0f, 176.0f, 0.5f, P_OUT).bp(2100.0f, 2300.0f, 4.0f).vib(7.5f, 0.9f).gain(0.3f);
  lay(W_NOISE).env(0.15f, 0.6f, 0.6f, 2).bp(560.0f, 560.0f, 0.9f).gain(0.5f);
  lay(W_GRAIN).at(0.1f).hz(150.0f, 450.0f).grain(40.0f, 0.06f).env(0.2f, 0.6f, 0.5f, 2).gain(0.3f);
  lay(W_SINE).env(0.1f, 0.6f, 0.6f, 2).hz(46.0f, 40.0f).gain(0.3f);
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
static const CalEntry CAL[] = {
  { "ragno_soffio",        0xEF12FE60u, 0.8395481f,   0 },
  { "ragno_balzo",         0x53C36C42u, 1.079178f,    0 },
  { "ragnatela",           0xEB7DB821u, 0.9853528f,   0 },
  { "sabbia_scava",        0x93945FD6u, 1.337038f,    0 },
  { "getto_di_sabbia",     0xAD35DF38u, 2.248564f,    0 },
  { "diavoletto_vortice",  0x9238E1CFu, 0.5141852f,   0 },
  { "rover_motore",        0xF4F94B48u, 0.835567f,    0 },
  { "rover_schianto",      0xC592B9F2u, 2.012148f,    0 },
  { "trapano",             0x53E1C01Bu, 1.066419f,    0 },
  { "tempesta_arriva",     0x0A1AF82Cu, 2.025919f,    0 },
  { "tempesta_raffica",    0xA69B4DEEu, 1.750783f,    0 },
  { "luna_cade",           0x1F90C136u, 2.196881f,    0 },
  { "luna_sale",           0xECF80480u, 1.196389f,    0 },
  { "meteorite",           0x2B1672F6u, 1.475345f,    0 },
  { "lune_ruggito",        0x04567C75u, 1.783617f,    0 },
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

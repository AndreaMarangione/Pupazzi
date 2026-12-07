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
  lay(W_SINE).env(0.002f, 0.04f, 0.6f, 2).hz(100.0f, 34.0f, 0.35f, P_OUT).gain(0.75f);
  lay(W_SINE).env(0.002f, 0.02f, 0.26f, 2).hz(300.0f, 160.0f, 0.14f, P_OUT).gain(0.85f);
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
  lay(W_SINE).at(0.08f).env(0.002f, 0.015f, 0.22f, 2).hz(210.0f, 55.0f, 0.14f, P_OUT).gain(0.5f);
  lay(W_SINE).at(0.08f).env(0.002f, 0.005f, 0.12f, 2).hz(420.0f, 230.0f, 0.07f, P_OUT).gain(0.7f);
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

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----
// Four characters for the red planet: the dunes walk in the wind, the canyon is space and echo, the pole is ice
// and crystal, the caldera of Olympus is the fight with two moons that take turns.

static void song_dune(SongSrc& s) {
  // F sharp dorian (the bright D sharp of the B7), 100 BPM with a light lilt: the red dunes. It walks: the bass
  // steps on every beat (root, fifth, octave, fifth), the shaker is the sand under the feet, the zither plucks the
  // caravan's ostinato and the rain stick is the wind lifting the sand at the start of every phrase; a drone on F
  // sharp and C sharp is the empty desert. Intro (the wind, then a call from far away on the reed flute, with its
  // echo), A (the flute: a little climbing phrase that comes back down, over F#m7 and B7, then the alien colour of
  // the G sharp over Dmaj7), A' (the same on the two-string fiddle, a voice of the desert, higher), B (sunset on
  // Mars: the drone stops, D and C major take turns under a slow soaring line, the glass in harmony), break (the
  // drums and the zither, the call again), A'' (the flute with the glass in unison, to the turnaround). 40 bars,
  // loop from bar 5.
  src_defaults(s);
  s.name = "dune"; s.bpm = 100.0f; s.swing = 0.54f; s.loop = 4; s.key = 6; s.mode = M_DOR; s.gain = 0.84f;
  s.chords =
    "F#m7 | B/F# | F#m7 | C#7sus4 C#7 |"
    "F#m7 | B7 | F#m7 | B7 | Dmaj7 | E | F#m7 | C#7sus4 C#7 |"
    "F#m7 | B7 | F#m7 | B7 | Dmaj7 | E | Bm7 C#7 | F#m7 |"
    "Dmaj7 | Cmaj7 | Dmaj7 | Cmaj7 | Bm7 | E7 | Amaj7 | C#7 |"
    "F#m7 | F#m7 | Dmaj7 | C#7sus4 C#7 |"
    "F#m7 | B7 | F#m7 | B7 | Dmaj7 | E | Bm7 C#7 | F#m7 C#7 |";
  s.lead =
    // intro: the wind, then the call from far away
    "r:16 | r:8 /C#5:8 | _F#5:8 E5:2 D#5:2 C#5:4 | B4:6 C#5:2 G#4:8 |"
    // A: the reed flute
    "C#5:2 F#5:2 /A5:6 G#5:2 F#5:2 E5:2 | D#5:4 F#5:2 B5:6 A5:4 | C#5:2 F#5:2 /A5:6 G#5:2 F#5:2 A5:2 |"
    "B5:4 A5:2 F#5:2 D#5:4 B4:4 | A4:2 D5:2 F#5:4 G#5:4 A5:4 | ~B5:8 G#5:4 E5:4 | F#5:4 E5:2 C#5:2 A4:4 C#5:4 |"
    "B4:6 C#5:2 G#4:4 E#4:4 |"
    // A': the fiddle, higher
    "C#5:2 F#5:2 _A5:6 G#5:2 F#5:2 E5:2 | D#5:4 F#5:2 B5:6 A5:2 B5:2 | C#6:6 B5:2 A5:4 F#5:4 | D#6:4 C#6:2 B5:2 A5:4 F#5:4 |"
    "F#5:2 A5:2 C#6:4 A5:4 G#5:2 F#5:2 | G#5:6 B5:2 E6:6 B5:2 | D6:2 C#6:2 B5:4 G#5:4 E#5:4 | F#5:12 r:4 |"
    // B: sunset on Mars
    "F#5:4 A5:4 C#6:8 | _B5:8 G5:4 E5:4 | F#5:4 A5:4 /D6:6 C#6:2 | E6:6 D6:2 B5:4 G5:4 |"
    "F#5:6 A5:2 D6:4 B5:4 | G#5:4 B5:4 E6:4 D6:4 | C#6:6 B5:2 A5:4 G#5:4 | E#5:4 G#5:4 B5:4 C#6:4 |"
    // break: the drums, then the call again
    "r:16 | r:16 | r:8 /C#5:8 | _F#5:8 G#5:4 E#5:4 |"
    // A'': the flute and the glass, to the turnaround
    "C#5:2 F#5:2 /A5:6 G#5:2 F#5:2 E5:2 | D#5:4 F#5:2 B5:6 A5:4 | C#5:2 F#5:2 /A5:6 G#5:2 F#5:2 A5:2 |"
    "B5:4 A5:2 F#5:2 D#5:4 B4:4 | A4:2 D5:2 F#5:4 G#5:4 A5:4 | ~B5:8 G#5:4 E5:4 | D5:2 F#5:2 B5:4 G#5:4 E#5:4 |"
    "F#5:6 C#5:2 E#5:4 G#5:4 |";
  s.tc[T_LEAD] = tcfg(I_NEY, 0.44f, 0.0f, 0.3f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.1f;
  s.tl2 = tcfg(I_ERHU, 0.4f, 0.08f, 0.22f, 0.92f, 0);
  s.tl2.glide = 0.1f;
  s.larr = ".... ........ xxxxxxxx xxxxxxxx .... ........";
  s.tc[T_HARM] = tcfg(I_GLASS, 0.15f, -0.3f, 0.4f, 0.9f, 0);
  s.harm = ".... ........ ........ tttttttt .... uuuuuuuu";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.36f, 0.0f, 0.0f, 0.8f, 40);
  s.pat[0][0] = "1-..5-..8-..5-..";      // walking: one step a beat
  s.pat[0][1] = "1-..5-..1-..5-..";      // two chords in the bar
  s.pat[0][2] = "1------.5------.";      // B: the sunset, slower
  s.arr[0] = "..ab aaaaaaab aaaaaaba cccccccc aaab aaaaaabb";
  s.tc[T_CHORD] = tcfg(I_WARM, 0.14f, 0.2f, 0.25f, 1.0f, 55);   // held chords
  s.pat[1][0] = "x---------------";
  s.pat[1][1] = "x-------x-------";
  s.arr[1] = ".... ........ ........ aaaaaaaa .... aaaaaabb";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.12f, -0.15f, 0.1f, 1.0f, 49);   // the desert: F sharp and C sharp
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa ........ aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GUZHENG, 0.2f, 0.3f, 0.25f, 0.9f, 54);   // the caravan's ostinato
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0-2-1-2-0-2-1-2-";
  s.pat[3][1] = "0-1-2-3-4-3-2-1-";
  s.arr[3] = ".aaa aaabaaab aaabaaab ........ aaaa aaabaaab";
  // kick, wooden rim, shaker (the sand), rain stick (the wind), finger cymbals, deep hand drum (three tones),
  // handclaps
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_RAINSTICK, I_ZILLS, I_HUEHUETL, I_CLAP };
  const float dv[ND] = { 0.42f, 0.28f, 0.2f, 0.24f, 0.12f, 0.36f, 0.18f };
  const float dp[ND] = { 0.0f, -0.1f, 0.3f, -0.3f, 0.25f, 0.0f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.189f; s.tom[1] = 1.0f; s.tom[2] = 0.891f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // walking
  s.drum[0][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[0][DK_TOM] = ".... ..1. .... ....";
  s.drum[1][DK_KICK] = "x... .... x... ..x."; s.drum[1][DK_SNARE] = ".... x... .... x.x.";  // end of a phrase
  s.drum[1][DK_HAT] = "x.o. x.o. x.o. x..."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_OHAT] = "x... .... .... ...."; s.drum[2][DK_CRASH] = ".... .... x... ....";  // intro: the wind
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_HAT] = "x.o. x.o. x.o. x.o.";  // intro: the walk begins
  s.drum[3][DK_OHAT] = "x... .... .... ....";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_SNARE] = ".... .... x... ....";  // B: half time
  s.drum[4][DK_HAT] = "x... x... x... x..."; s.drum[4][DK_TOM] = ".... .... .... ..1.";
  s.drum[5][DK_KICK] = "x..x ..x. x... ..x."; s.drum[5][DK_SNARE] = ".... x... .... x..x";  // break
  s.drum[5][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[5][DK_TOM] = "1... ..2. .1.. 3..."; s.drum[5][DK_CLAP] = ".... x... .... x...";
  s.drum[6][DK_KICK] = "x... .... x... ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // A'': with handclaps
  s.drum[6][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[6][DK_CLAP] = ".... x... .... x..."; s.drum[6][DK_TOM] = ".... ..1. .... ....";
  s.drum[7][DK_KICK] = "x... .... x... ...."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // a part begins: the wind
  s.drum[7][DK_HAT] = "..o. x.o. x.o. x.o."; s.drum[7][DK_OHAT] = "x... .... .... ...."; s.drum[7][DK_CRASH] = "x... .... .... ....";
  s.darr = "ccdb haaaaaab haaaaaab ceeeeeeb ffff hggggggb";
  s.dly_mix = 0.26f; s.dly_fb = 0.34f;
}

static void song_canyon(SongSrc& s) {
  // E flat major, 88 BPM in half time: Valles Marineris, a canyon as long as a continent. Big space and echo: the horn
  // calls and the ocarina answers softly from the other wall, a long echo on everything, a choir and the war drum
  // that rolls away. Terraces: the bass and the phrases of A step down a stair (E flat, D, C, A flat...: each phrase a
  // terrace lower, down into the canyon), the phrases of B climb back up the other side to the open sky of D flat.
  // Intro (the call and its echo, the gong), A (the horn), A' (the horn calls, the ocarina answers bar by bar), B (the
  // climb: the horns in harmony, the zither sweeping up and down, fuller drums), break (drums, timpani and the
  // handclaps with their echo), A'' (the horn with the horns, to the turnaround). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "canyon"; s.bpm = 88.0f; s.swing = 0.5f; s.loop = 4; s.key = 3; s.mode = M_MAJ; s.gain = 0.9f;
  s.chords =
    "Ebsus2 | Ebsus2 | Abmaj7/Eb | Bbsus4 Bb |"
    "Eb | Bb/D | Cm7 | Ab | Eb/G | Fm7 | Ab | Bbsus4 Bb |"
    "Eb | Bb/D | Cm7 | Ab | Eb/G | Fm7 | Absus2 | Eb |"
    "Cm7 | Ab | Eb | Bb | Cm7 | Ab | Db | Bbsus4 Bb |"
    "Eb | Db/Eb | Eb | Bbsus4 Bb |"
    "Eb | Bb/D | Cm7 | Ab | Eb/G | Fm7 | Fm7 Ab | Bbsus4 Bb |";
  s.lead =
    // intro: the call, and its echo from the other wall
    "Bb4:2 Eb5:2 F5:4 Bb5:8 | r:2 'Bb4:2 'Eb5:2 'F5:2 'Bb5:8 | C5:2 Eb5:2 Ab5:4 G5:8 | r:2 'C5:2 'Eb5:2 'Ab5:2 'G5:4 'F5:4 |"
    // A: down the terraces
    "G5:6 F5:2 Eb5:4 Bb4:4 | F5:8 D5:4 Bb4:4 | Eb5:6 D5:2 C5:4 G4:4 | C5:8 Eb5:4 Ab5:4 |"
    "Bb5:6 Ab5:2 G5:4 Eb5:4 | Ab5:8 F5:4 C5:4 | Eb5:4 F5:4 Ab5:4 C6:4 | Bb5:8 F5:4 D5:4 |"
    // A': the horn calls, the ocarina answers
    "Bb4:2 Eb5:2 G5:4 Bb5:8 | r:4 'Bb4:2 'Eb5:2 'F5:8 | G4:2 C5:2 Eb5:4 G5:8 | r:4 'C5:2 'Eb5:2 'Ab5:8 |"
    "Bb4:2 Eb5:2 G5:4 Bb5:6 C6:2 | 'Ab5:8 'F5:4 'C5:4 | Bb5:4 Ab5:4 F5:4 Eb5:4 | Eb5:12 r:4 |"
    // B: climbing up the other side
    "C5:4 Eb5:4 G5:8 | Ab5:6 G5:2 Eb5:8 | Eb5:4 G5:4 Bb5:8 | D6:6 C6:2 Bb5:8 |"
    "Eb6:6 D6:2 C6:4 G5:4 | C6:8 Ab5:4 Eb5:4 | F5:4 Ab5:4 Db6:8 | Eb6:8 D6:4 Bb5:4 |"
    // break: the drums; the call comes back
    "r:16 | r:16 | r:16 | r:8 Bb4:2 Eb5:2 F5:4 |"
    // A'': the horn with the horns, to the turnaround
    "G5:6 F5:2 Eb5:4 Bb4:4 | F5:8 D5:4 Bb4:4 | Eb5:6 D5:2 C5:4 G4:4 | C5:8 Eb5:4 Ab5:4 |"
    "Bb5:6 Ab5:2 G5:4 Eb5:4 | Ab5:8 F5:4 C5:4 | C5:4 Ab4:4 Eb5:4 Ab5:4 | Bb5:8 D5:4 F5:4 |";
  s.tc[T_LEAD] = tcfg(I_BUCCINA, 0.42f, 0.0f, 0.4f, 0.9f, 0);
  s.tl2 = tcfg(I_OCARINA, 0.36f, 0.25f, 0.5f, 0.92f, 0);    // the echo, from the other side
  s.tl2.glide = 0.08f;
  s.larr = ".x.x ........ .x.x.x.. ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.24f, -0.25f, 0.3f, 0.9f, 0);
  s.harm = ".... ........ ........ tttttttt .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.9f, 40);
  s.pat[0][0] = "1-------5-------";      // half notes, one step of the stair per bar
  s.pat[0][1] = "1-------1-------";      // two chords in the bar
  s.pat[0][2] = "1---------------";
  s.pat[0][3] = "1------.1---5---";      // B: the climb
  s.arr[0] = "cccb aaaaaaab aaaaaaac dddddddb cccb aaaaaabb";
  s.tc[T_CHORD] = tcfg(I_WARM, 0.11f, 0.2f, 0.3f, 1.0f, 55);   // held chords under the horn
  s.pat[1][0] = "x---------------";
  s.pat[1][1] = "x-------x-------";
  s.arr[1] = ".... aaaaaaab aaaaaaaa ........ .... ........";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.12f, -0.2f, 0.35f, 1.0f, 55);  // the choir: the size of the canyon
  s.pat[2][0] = "x---------------";
  s.pat[2][1] = "x-------x-------";
  s.arr[2] = "aaab ........ ........ aaaaaaab aaab aaaaaabb";
  s.tc[T_ARP] = tcfg(I_GUZHENG, 0.2f, 0.3f, 0.3f, 0.95f, 55);
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0---1---2---3---";      // slow, wide
  s.pat[3][1] = "0123 4567 8765 4321";   // B: sweeping up and down the walls
  s.pat[3][2] = "3---2---1---0---";
  s.arr[3] = "aaaa aaaaaaaa aaaaaaaa bbbbbbbb cccc aaaaaaaa";
  // war drum, handclaps with their echo, shaker, open hi-hat, big gong, timpani (E flat, B flat, G), wooden rim
  const int dk[ND] = { I_WARDRUM, I_CLAP_ECO, I_SONAJA, I_OHAT, I_GONG_BIG, I_TIMPANI, I_BOMBO_RIM };
  const float dv[ND] = { 0.4f, 0.3f, 0.14f, 0.08f, 0.26f, 0.34f, 0.24f };
  const float dp[ND] = { 0.0f, 0.1f, 0.3f, 0.3f, -0.2f, -0.05f, -0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.26f; s.tom[1] = 0.944f; s.tom[2] = 0.794f;
  s.drum[0][DK_KICK] = "x... .... .... ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // A: half time
  s.drum[0][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[0][DK_TOM] = ".... .... .... ..2.";
  s.drum[1][DK_KICK] = "x... .... ..x. ...."; s.drum[1][DK_SNARE] = ".... .... x... ....";  // end of a phrase
  s.drum[1][DK_HAT] = "..o. ..o. ..o. ...."; s.drum[1][DK_TOM] = ".... .... 1... 2.2.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... .... .... ....";   // intro: the gong
  s.drum[3][DK_KICK] = "x... ..x. .... ...."; s.drum[3][DK_SNARE] = ".... .... x... ....";  // B: fuller
  s.drum[3][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[3][DK_TOM] = "1... .... .... 2..."; s.drum[3][DK_CLAP] = ".... x... .... x...";
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_TOM] = "1..1 ..2. 1... 3.2.";   // break
  s.drum[4][DK_SNARE] = ".... .... x... ...."; s.drum[4][DK_CLAP] = ".... x... .... x.x.";
  s.drum[5][DK_KICK] = "x... .... .... ...."; s.drum[5][DK_CRASH] = "x... .... .... ....";  // a part begins
  s.drum[5][DK_SNARE] = ".... .... x... ...."; s.drum[5][DK_HAT] = "..o. ..o. ..o. ..o.";
  s.drum[6][DK_KICK] = "x... ..x. .... ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // A''
  s.drum[6][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[6][DK_CLAP] = ".... x... .... ...."; s.drum[6][DK_TOM] = ".... .... .... ..2.";
  s.darr = "c.cb faaaaaab faaaaaab fddddddb eeeb fggggggb";
  s.dly_mix = 0.36f; s.dly_fb = 0.45f;
}

static void song_polo(SongSrc& s) {
  // A major, 112 BPM with a skater's lilt: the North Pole, ice and crystal, cold but not sad. A music box (the bell)
  // and the line that rises inside the chord, A, A augmented, A sixth (the magic of frost), wood blocks ticking like
  // a clock, sleigh-bell jingles. Intro (the music box), A (the bamboo flute: a theme that skates up and down the
  // chords; the pizzicato strings on the offbeat, the bass going oom-pah), A' (the same on the music box, with the
  // glass arpeggio), B (the aurora: F and G major before A, as when a level is cleared, the flute with the glass in
  // harmony), break (jingles and blocks, the music box), A'' (the flute with the glass an octave below, to the
  // turnaround). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "polo"; s.bpm = 112.0f; s.swing = 0.56f; s.loop = 4; s.key = 9; s.mode = M_MAJ; s.gain = 1.0f;
  s.chords =
    "A | Aaug | A6 | Aaug |"
    "A | Aaug | D/A | Dm/A | A | F#m7 | Bm7 | E7 |"
    "A | Aaug | D/A | Dm/A | A | F#m7 | Bm7 E7 | A |"
    "F | G | A | A | F | G | Bm7 | E7 |"
    "A | Aaug | A6 | Aaug |"
    "A | Aaug | D/A | Dm/A | A | F#m7 | Bm7 E7 | A E7 |";
  s.lead =
    // intro: the music box
    "E5:2 C#5:2 A4:2 C#5:2 E5:4 r:4 | E#5:2 C#5:2 A4:2 C#5:2 E#5:4 r:4 | F#5:2 C#5:2 A4:2 C#5:2 F#5:4 r:4 |"
    "E#5:2 C#5:2 A4:2 C#5:2 G#4:4 B4:4 |"
    // A: the flute skates up and down
    "E5:4 A5:2 C#6:2 E6:4 C#6:4 | E#6:6 C#6:2 A5:4 E#5:4 | F#5:4 A5:2 D6:2 F#6:4 D6:4 | F6:6 D6:2 A5:4 F5:4 |"
    "E5:4 C#5:2 E5:2 A5:4 B5:2 C#6:2 | C#6:6 B5:2 A5:4 F#5:4 | D6:4 C#6:2 B5:2 F#5:4 A5:4 | G#5:4 B5:2 E6:2 D6:4 B5:4 |"
    // A': the music box
    "E5:4 A5:2 C#6:2 E6:4 C#6:4 | E#6:6 C#6:2 A5:4 E#5:4 | F#5:4 A5:2 D6:2 F#6:4 D6:4 | F6:6 D6:2 A5:4 F5:4 |"
    "E5:2 A5:2 C#6:2 E6:2 C#6:4 A5:4 | C#6:4 A5:2 F#5:2 E6:4 C#6:4 | D6:4 B5:4 G#5:4 E5:4 | A5:12 r:4 |"
    // B: the aurora
    "C6:6 A5:2 F5:4 A5:4 | B5:6 G5:2 D5:4 G5:4 | C#6:4 E6:4 A5:8 | E6:8 C#6:4 C6:4 |"
    "A5:6 C6:2 F6:4 C6:4 | D6:6 B5:2 G5:4 B5:4 | D6:4 F#6:4 B5:4 A5:4 | G#5:4 B5:4 D6:4 E6:4 |"
    // break: jingles and blocks, the music box
    "E5:2 C#5:2 A4:2 r:10 | E#5:2 C#5:2 A4:2 r:10 | F#5:2 C#5:2 A4:2 r:10 | E#5:2 C#5:2 A4:2 C#5:2 G#4:4 B4:4 |"
    // A'': the flute and the glass, to the turnaround
    "E5:4 A5:2 C#6:2 E6:4 C#6:4 | E#6:6 C#6:2 A5:4 E#5:4 | F#5:4 A5:2 D6:2 F#6:4 D6:4 | F6:6 D6:2 A5:4 F5:4 |"
    "E5:4 C#5:2 E5:2 A5:4 B5:2 C#6:2 | C#6:6 B5:2 A5:4 F#5:4 | D6:4 B5:4 G#5:4 E5:4 | A5:4 C#6:4 B5:2 A5:2 G#5:2 B5:2 |";
  s.tc[T_LEAD] = tcfg(I_DIZI, 0.5f, 0.0f, 0.28f, 0.85f, 0);
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_BELL, 0.36f, 0.1f, 0.3f, 0.95f, 0);         // the music box
  s.larr = "xxxx ........ xxxxxxxx ........ xxxx ........";
  s.tc[T_HARM] = tcfg(I_GLASS, 0.16f, -0.3f, 0.4f, 0.9f, 0);
  s.harm = ".... ........ ........ tttttttt .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.75f, 40);
  s.pat[0][0] = "1-..8-..5-..8-..";      // oom-pah
  s.pat[0][1] = "1-..8-..1-..8-..";      // two chords in the bar
  s.pat[0][2] = "1---------------";
  s.pat[0][3] = "1-..5-..1-..5-..";      // B
  s.pat[0][4] = "1-------1-------";      // the turnaround, held into the loop
  s.arr[0] = "cccc aaaaaaaa aaaaaaba dddddddd cccc aaaaaabe";
  s.tc[T_CHORD] = tcfg(I_STRINGS, 0.12f, 0.25f, 0.15f, 0.5f, 57);   // pizzicato
  s.pat[1][0] = "..x...x...x...x.";      // on the offbeat
  s.pat[1][1] = "x.x...x.x.x...x.";
  s.arr[1] = ".... aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.1f, -0.2f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.pat[2][1] = "x-------x-------";      // the turnaround
  s.arr[2] = "aaaa ........ ........ aaaaaaaa aaaa .......b";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.35f, 0.35f, 0.9f, 69);
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0-1-2-3-4-3-2-1-";
  s.pat[3][1] = "0123 4321 0123 4321";   // the sparkle of the aurora
  s.pat[3][2] = "4-2-0-2-4-2-0-2-";
  s.arr[3] = ".... ........ aaaaaaaa bbbbbbbb cccc aaaaaaaa";
  // kick, handclaps, tambourine (sleigh-bell jingles), open hi-hat, finger cymbals (icicles), wood blocks (three
  // tones: the clock), wooden rim
  const int dk[ND] = { I_KICK, I_CLAP, I_RIQ, I_OHAT, I_ZILLS, I_BLOCK, I_BOMBO_RIM };
  const float dv[ND] = { 0.42f, 0.22f, 0.14f, 0.08f, 0.14f, 0.28f, 0.2f };
  const float dp[ND] = { 0.0f, 0.1f, 0.3f, 0.3f, -0.25f, -0.15f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.0f; s.tom[1] = 0.75f; s.tom[2] = 1.335f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // A: skating
  s.drum[0][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[0][DK_TOM] = ".... .... .... ..1.";
  s.drum[1][DK_KICK] = "x... .... x... x..."; s.drum[1][DK_SNARE] = ".... x... .... x.x.";  // end of a phrase
  s.drum[1][DK_HAT] = "x.o. x.o. x.o. xxxx"; s.drum[1][DK_CRASH] = ".... .... .... ..x.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... 2... 1... 2...";   // intro: the clock
  s.drum[3][DK_KICK] = "x... ..x. x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B
  s.drum[3][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[3][DK_CLAP] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_HAT] = "x.x. x.x. x.x. x.x.";   // break
  s.drum[4][DK_TOM] = "1.2. .1.2 1.2. 3..."; s.drum[4][DK_CRASH] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x... .... x... ...."; s.drum[5][DK_SNARE] = ".... x... .... x...";  // A''
  s.drum[5][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[5][DK_CLAP] = "..x. ..x. ..x. ..x.";
  s.drum[6][DK_KICK] = "x... .... x... ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.darr = "cccb gaaaaaab gaaaaaab gddddddb eeeb gffffffb";
  s.dly_mix = 0.28f; s.dly_fb = 0.36f;
}

static void song_olimpo(SongSrc& s) {
  // F minor with the phrygian G flat, 150 BPM: in the caldera of Olympus Mons, the fight with the two moons. Two
  // themes take turns as they do. Phobos, big and heavy: a slow riff low down on the boss lead, doubled an octave below
  // by the tuba, the drums in half time. Deimos, small and quick: a high line in sixteenths that spins round the
  // chords (two chords a bar), the dry stabs, the drums doubling up. Intro (each one shows itself: Phobos two bars,
  // Deimos two), A (Phobos), A' (Deimos), B (they change every two bars, the arpeggio spinning under both), break
  // (drums, timpani and the anvil of the volcano: the switch), A'' (Phobos, with Deimos spinning around him in the
  // arpeggio). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "olimpo"; s.bpm = 150.0f; s.swing = 0.5f; s.loop = 4; s.key = 5; s.mode = M_PHR; s.gain = 0.66f;
  s.chords =
    "Fm | Gb/F | Fm | C7 |"
    "Fm | Gb | Fm | Eb | Db | Gb | Fm | C7 |"
    "Fm Eb | Db C | Fm Eb | Db C | Bbm C | Db Eb | Fm Db | C7 |"
    "Db | Eb | Fm Eb | Db C | Db | Eb | Gb | C7 |"
    "Fm | Fm | Gb | C7 |"
    "Fm | Gb | Fm | Eb | Db | Gb | Fm Db | C7 |";
  s.lead =
    // intro: Phobos, then Deimos
    "!F4:4 F4:2 Ab4:2 C5:8 | !Db5:6 C5:2 Bb4:4 Gb4:4 |"
    "C6:1 Ab5:1 F5:1 Ab5:1 C6:2 F6:2 C6:1 Ab5:1 F5:1 Ab5:1 C6:2 Eb6:2 | E6:2 C6:2 G5:2 E5:2 C5:2 E5:2 G5:2 Bb5:2 |"
    // A: Phobos
    "!F4:4 F4:2 Ab4:2 C5:8 | !Db5:6 C5:2 Bb4:4 Gb4:4 | !F4:4 F4:2 Ab4:2 C5:4 F5:4 | !Eb5:6 Db5:2 Bb4:4 G4:4 |"
    "!Ab4:4 Db5:4 F5:8 | !Gb5:6 F5:2 Db5:4 Bb4:4 | !F5:4 Eb5:2 Db5:2 C5:4 Ab4:4 | !G4:4 Bb4:4 C5:4 E5:4 |"
    // A': Deimos
    "C6:1 Ab5:1 F5:1 Ab5:1 C6:2 Eb6:2 Bb5:1 G5:1 Eb5:1 G5:1 Bb5:2 Eb6:2 |"
    "Ab5:1 F5:1 Db5:1 F5:1 Ab5:2 Db6:2 G5:1 E5:1 C5:1 E5:1 G5:2 C6:2 |"
    "C6:1 Ab5:1 F5:1 Ab5:1 C6:2 Eb6:2 Bb5:1 G5:1 Eb5:1 G5:1 Bb5:2 Eb6:2 |"
    "Ab5:1 F5:1 Db5:1 F5:1 Ab5:2 Db6:2 E6:2 C6:2 G5:2 E5:2 |"
    "Bb5:2 Db6:2 F6:4 C6:2 E6:2 C6:4 | Ab5:2 F5:2 Db5:4 Bb5:2 G5:2 Eb5:4 |"
    "C6:1 Ab5:1 F5:1 Ab5:1 C6:2 F6:2 Ab5:1 F5:1 Db5:1 F5:1 Ab5:2 Db6:2 | E6:2 C6:2 G5:2 E5:2 C5:2 E5:2 G5:2 Bb5:2 |"
    // B: they change every two bars
    "!Ab4:4 Db5:4 F5:6 Eb5:2 | !G5:8 Eb5:4 Bb4:4 |"
    "C6:1 Ab5:1 F5:1 Ab5:1 C6:2 Eb6:2 Bb5:1 G5:1 Eb5:1 G5:1 Bb5:2 Eb6:2 |"
    "Ab5:1 F5:1 Db5:1 F5:1 Ab5:2 Db6:2 G5:1 E5:1 C5:1 E5:1 G5:2 C6:2 |"
    "!F5:4 Ab5:4 Db6:6 C6:2 | !Bb5:8 G5:4 Eb5:4 |"
    "Db6:1 Bb5:1 Gb5:1 Bb5:1 Db6:2 Gb6:2 Db6:1 Bb5:1 Gb5:1 Bb5:1 Db6:2 F6:2 | E6:2 C6:2 Bb5:2 G5:2 E5:2 G5:2 Bb5:2 C6:2 |"
    // break: the switch
    "r:16 | r:16 | r:16 | r:8 !G4:2 Bb4:2 C5:2 E5:2 |"
    // A'': Phobos, Deimos spinning around him, to the turnaround
    "!F4:4 F4:2 Ab4:2 C5:8 | !Db5:6 C5:2 Bb4:4 Gb4:4 | !F4:4 F4:2 Ab4:2 C5:4 F5:4 | !Eb5:6 Db5:2 Bb4:4 G4:4 |"
    "!Ab4:4 Db5:4 F5:8 | !Gb5:6 F5:2 Db5:4 Bb4:4 | !F5:4 C5:4 Db5:4 Ab4:4 | !G4:4 Bb4:4 C5:4 E5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.5f, 0.0f, 0.18f, 0.85f, 0);    // Phobos
  s.tl2 = tcfg(I_LEAD, 0.34f, 0.15f, 0.2f, 0.6f, 0);               // Deimos
  s.larr = "..xx ........ xxxxxxxx ..xx..xx .... ........";
  s.tc[T_HARM] = tcfg(I_TUBA, 0.26f, -0.1f, 0.1f, 0.85f, 0);       // Phobos an octave below
  s.harm = "oo.. oooooooo ........ oo..oo.. .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.34f, 0.0f, 0.0f, 0.8f, 36);
  s.pat[0][0] = "1-..8-..1-..8-..";      // Phobos: heavy quarters
  s.pat[0][1] = "1.1.1.1.1.1.1.1.";      // Deimos: eighths after the two chords
  s.pat[0][2] = "1.11....1.11....";      // the heartbeat
  s.pat[0][3] = "1.1. 8.1. 1.1. 8.1.";   // B
  s.arr[0] = "cccc aaaaaaaa bbbbbbbb dddddddd cccc aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.15f, 0.25f, 0.12f, 0.5f, 55);
  s.pat[1][0] = "x..x ..x. x..x ..x.";   // dry, off the beat
  s.arr[1] = ".... ........ aaaaaaaa aaaaaaaa .... ........";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.12f, -0.2f, 0.2f, 1.0f, 53);
  s.pat[2][0] = "x---------------";
  s.pat[2][1] = "x-------x-------";
  s.arr[2] = "aaaa aaaaaaaa ........ aabbaaaa aaaa aaaaaaba";
  s.tc[T_ARP] = tcfg(I_ARP, 0.16f, 0.3f, 0.2f, 0.6f, 65);
  s.pat[3][0] = "0120 1201 2012 0120";   // in threes against the fours: Deimos spinning
  s.arr[3] = ".... ........ ........ aaaaaaaa .... aaaaaaaa";
  // kick, snare drum, hi-hat, open hi-hat, cymbal, timpani (C, F, D flat), the anvil of the volcano
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_ANVIL };
  const float dv[ND] = { 0.5f, 0.36f, 0.08f, 0.07f, 0.16f, 0.38f, 0.12f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.059f; s.tom[1] = 0.707f; s.tom[2] = 1.122f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // Phobos: half time
  s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[0][DK_TOM] = "2... .... .... ..2.";
  s.drum[1][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[1][DK_SNARE] = ".... x... .... x...";  // Deimos: doubled up
  s.drum[1][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[1][DK_OHAT] = ".... ...o .... ...o";
  s.drum[2][DK_KICK] = "x... .... x... ...."; s.drum[2][DK_TOM] = "2... ..2. 2... ..2.";   // intro: the heartbeat
  s.drum[3][DK_KICK] = "x.x. ..x. x.x. ..x."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B
  s.drum[3][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x."; s.drum[3][DK_CLAP] = ".... .... .... ..x.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_TOM] = "2.2. 1.1. 3.3. 2.2.";   // break: the switch
  s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_CLAP] = "x... .... x... ....";
  s.drum[5][DK_KICK] = "x... x... x.x. x..."; s.drum[5][DK_SNARE] = "rrrr rrrr RRRR RRRR";  // the roll into a part
  s.drum[6][DK_KICK] = "x... .... x... ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // a part begins
  s.drum[6][DK_HAT] = "..x. x.x. x.x. x.x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... ..x. x... ...."; s.drum[7][DK_SNARE] = ".... .... x... ..x.";  // A'': both moons
  s.drum[7][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[7][DK_TOM] = "2... .... .... ...."; s.drum[7][DK_CLAP] = ".... .... .... x...";
  s.darr = "cccf gaaaaaaf gbbbbbbf gddddddf eeef ghhhhhhf";
  s.dly_mix = 0.16f; s.dly_fb = 0.25f;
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
  { "luna_cade",           0x5CB2070Cu, 2.27809f,     0 },
  { "luna_sale",           0xECF80480u, 1.196389f,    0 },
  { "meteorite",           0xD5D39851u, 1.779109f,    0 },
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

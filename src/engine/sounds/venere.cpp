// Venus (0.9): the sounds of the ground that burns and of the lava that rises, of its monsters (lava salamanders,
// acid spitters, sulfur gnats, volcano turtles), of the mini-bosses and of the lava dragon; the tunes of its maps
// (Le Cupole, Baltis Vallis, Maxwell Montes) and of the caldera of Maat Mons. The ids are in audio.h (block of
// Venus), the instruments in audio_int.h. The fall into a chasm of Venus plays the Moon's SND_CREVASSE.
#include "engine/audio_int.h"
#include <string.h>

// Venus is hot and heavy: thick lava that bubbles and splashes like boiling porridge, acid that fizzes, sulfur that
// puffs, fire that hisses and roars, and the stony bodies of its turtles. The frequent ones (the bubbling, the buzz
// of the gnats, the sizzle of whoever burns, the wings) are soft, round and a little different every time (grains,
// jitter), made to repeat without tiring; the eruptions, the splashes of the dragon and its roar are loud. Each one
// has its body above 200 Hz, where the little speaker plays, its weight below for the TV, and stays clear of the
// shrill band above 6 kHz.
static void define_sounds(SDef* S) {
  // the lava bubbling (it repeats: every 0.8 s while a salamander swims under it, every 1.7 s while the crust is lava,
  // and as the lava boils where the dragon is about to come out): thick bubbles rising and bursting one after the
  // other ("blop... blub-blop"), each a short note that jumps up as it pops, a soft "plop" under the first, the
  // gurgle of the thick lava and a few random little ones (grains: never twice the same). Low and round
  defsnd(S[SND_LAVA_BUBBLE], "lava_bolle", -16.0f, PR_LOW, 2, 0.08f, 0.15f);
  lay(W_NOISE).env(0.06f, 0.12f, 0.3f, 2).lp(460.0f, 320.0f, 1.2f).gain(0.55f);
  lay(W_SINE).env(0.002f, 0.01f, 0.08f, 3).hz(105.0f, 70.0f, 0.06f, P_OUT).gain(0.45f);
  {
    const float t[4] = { 0.0f, 0.16f, 0.24f, 0.41f }, f0[4] = { 230.0f, 170.0f, 290.0f, 210.0f }, g[4] = { 0.8f, 0.9f, 0.55f, 0.5f };
    for (int k = 0; k < 4; ++k)
      lay(W_SINE).at(t[k]).env(0.003f, 0.012f, 0.075f, 3).hz(f0[k], f0[k] * 2.1f, 0.05f, P_OUT).gain(g[k]);
  }
  lay(W_TRI).at(0.16f).env(0.003f, 0.01f, 0.06f, 3).hz(340.0f, 715.0f, 0.05f, P_OUT).gain(0.2f);
  lay(W_GRAIN).hz(240.0f, 680.0f).grain(14.0f, 0.03f).env(0.05f, 0.25f, 0.2f, 2).gain(0.3f);
  lay(W_SNOISE).at(0.16f).hz(3000.0f).env(0.003f, 0.0f, 0.06f, 2).bp(1300.0f, 1000.0f, 1.6f).gain(0.35f);

  // something burns: a hero with the feet on the lava, the acid or a pool (one burn every quarter of a second while
  // it lasts), or a bubble of lava that lands. A sharp "tss!" at first, then it fries as on a hot pan for as long
  // as the burns keep coming: a voice that stays on (SF_LOOP) and lets go 0.3 s after the last one, so a hero who
  // stays on the lava hears one sizzle, never a machine gun of them. The hiss is soft and rounded (smooth noise,
  // nothing shrill) and the fat crackles in little pops, big and small
  defsnd(S[SND_SIZZLE], "sfrigolio", -15.0f, PR_MID, 3, 0.04f, 0.0f);
  S[SND_SIZZLE].flags = SF_LOOP; S[SND_SIZZLE].keep = 0.3f;
  lay(W_SNOISE).opt(LF_ONESHOT).hz(7000.0f).env(0.002f, 0.02f, 0.18f, 2).bp(3000.0f, 2200.0f, 1.2f, 0.15f).gain(1.1f);
  lay(W_NOISE).opt(LF_ONESHOT).env(0.002f, 0.0f, 0.09f, 2).lp(1500.0f, 500.0f, 0.8f).gain(0.6f);
  lay(W_SNOISE).hz(6000.0f).vib(1.7f, 4.0f).env(0.04f, 0.0f, 0.12f, 2).sus(0.55f, 0.15f).bp(2500.0f, 2500.0f, 1.0f).gain(0.6f);
  lay(W_CRACK).hz(55.0f, 40.0f).vib(2.3f, 6.0f).env(0.02f, 0.0f, 0.1f, 2).sus(1.0f, 0.12f).bp(2100.0f, 1900.0f, 1.3f).gain(1.7f);
  lay(W_CRACK).hz(16.0f).vib(1.1f, 7.0f).env(0.02f, 0.0f, 0.1f, 2).sus(1.0f, 0.12f).bp(950.0f, 950.0f, 1.5f).gain(1.3f);
  lay(W_NOISE).env(0.04f, 0.0f, 0.1f, 2).sus(0.6f, 0.15f).lp(520.0f, 520.0f, 0.8f).gain(0.35f);

  // the lava rises (the 3 s of the warning, with "LA LAVA SALE!"): a rumble that builds from deep down, the
  // volcano's groan rising, the crust cracking more and more often, the lava bubbling faster and faster, then the
  // surge as it pours over the crust and a dull "whump" as it gets there
  defsnd(S[SND_LAVA_RISE], "lava_sale", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_LAVA_RISE].duck = 0.8f;
  lay(W_SNOISE).hz(70.0f, 150.0f, 2.8f, P_IN).env(2.6f, 0.3f, 0.9f, 2).gain(0.5f);
  lay(W_NOISE).env(2.6f, 0.3f, 0.8f, 2).bp(130.0f, 340.0f, 1.2f, 2.8f).ccurve(P_IN).gain(1.5f);
  lay(W_SAW).at(0.4f).env(2.2f, 0.4f, 0.8f, 2).hz(48.0f, 80.0f, 2.8f, P_IN).lp(300.0f, 1000.0f, 1.0f, 2.8f).vib(3.0f, 0.8f).gain(0.45f);
  lay(W_CRACK).hz(4.0f, 45.0f, 2.8f, P_IN).env(2.4f, 0.5f, 0.7f, 2).bp(1300.0f, 900.0f, 1.2f).gain(1.5f);
  lay(W_GRAIN).at(0.9f).hz(220.0f, 650.0f).grain(30.0f, 0.035f).env(1.8f, 0.3f, 0.8f, 2).gain(0.4f);
  lay(W_GRAIN).at(1.9f).hz(180.0f, 520.0f).grain(70.0f, 0.03f).env(0.9f, 0.3f, 0.8f, 2).gain(0.35f);
  lay(W_NOISE).at(2.2f).env(0.7f, 0.1f, 0.9f, 2).bp(500.0f, 1500.0f, 1.0f, 0.8f).ccurve(P_OUT).gain(1.1f);
  lay(W_SINE).at(2.9f).env(0.01f, 0.05f, 0.5f, 2).hz(95.0f, 45.0f, 0.3f, P_OUT).gain(0.6f);
  lay(W_NOISE).at(2.9f).env(0.01f, 0.05f, 0.45f, 2).lp(1400.0f, 300.0f, 0.8f, 0.4f).gain(0.9f);

  // the salamander's breath, asked as its throat begins to swell: for half a second (SALA_PUFF_T, while the sector
  // is marked) it breathes in (a rising "hhhuup", a croak in its gullet and the embers waking up), then at 0.5 s the
  // flame bursts out ("FWOOSH", a puff of fire with its crackle) and dies away. The fire salamander's wide breath uses
  // it too (its sector stays marked 0.75 s: there the flame of the sound comes a quarter of a second early)
  defsnd(S[SND_SALA_BREATH], "salamandra_soffio", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.4f, 0.04f, 0.06f, 2).bp(380.0f, 1300.0f, 1.6f, 0.46f).ccurve(P_IN).gain(0.9f);
  lay(W_SAW).env(0.28f, 0.14f, 0.08f, 2).hz(105.0f, 150.0f, 0.46f, P_IN).bp(650.0f, 900.0f, 3.0f).vib(13.0f, 0.9f).gain(0.5f);
  lay(W_CRACK).hz(8.0f, 35.0f, 0.46f, P_IN).env(0.34f, 0.1f, 0.06f, 2).bp(2100.0f, 2100.0f, 1.4f).gain(0.6f);
  lay(W_SINE).at(0.5f).env(0.002f, 0.01f, 0.1f, 2).hz(170.0f, 80.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_SNOISE).at(0.5f).hz(4500.0f).env(0.012f, 0.1f, 0.38f, 2).bp(700.0f, 1400.0f, 0.9f, 0.2f).ccurve(P_OUT).gain(1.6f);
  lay(W_NOISE).at(0.5f).env(0.01f, 0.1f, 0.35f, 2).lp(650.0f, 420.0f, 0.9f).gain(0.9f);
  lay(W_CRACK).at(0.5f).hz(90.0f, 35.0f).env(0.01f, 0.12f, 0.32f, 2).bp(1800.0f, 1400.0f, 1.2f).gain(1.5f);

  // a salamander dives into the lava or comes out of it (and the dragon going back under): a thick, heavy splash
  // ("SPLOP", the lava folding over it), a few drops falling back, the hiss of the hot surface and one last bubble
  defsnd(S[SND_SALA_DIVE], "salamandra_tuffo", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_SINE).env(0.002f, 0.01f, 0.14f, 2).hz(260.0f, 90.0f, 0.09f, P_OUT).gain(0.8f);
  lay(W_TRI).env(0.002f, 0.0f, 0.08f, 2).hz(520.0f, 180.0f, 0.08f, P_OUT).gain(0.3f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.28f, 2).lp(2400.0f, 350.0f, 0.9f, 0.25f).ccurve(P_OUT).gain(1.3f);
  lay(W_NOISE).at(0.03f).env(0.02f, 0.05f, 0.25f, 2).bp(520.0f, 300.0f, 2.5f).gain(1.0f);
  lay(W_GRAIN).at(0.12f).hz(300.0f, 800.0f).grain(25.0f, 0.025f).env(0.01f, 0.15f, 0.2f, 2).gain(0.35f);
  lay(W_SNOISE).at(0.05f).hz(6000.0f).env(0.03f, 0.05f, 0.3f, 2).bp(2500.0f, 2000.0f, 1.2f).gain(0.35f);
  lay(W_SINE).at(0.24f).env(0.003f, 0.01f, 0.07f, 3).hz(200.0f, 420.0f, 0.05f, P_OUT).gain(0.5f);

  // the acid spitter spits: its bulb squeezes (a wet squelch), the mouth pops ("PTOO") and the drop flies off with a
  // gurgle and a little rising "fwip". Short: the acid flower spits three at once
  defsnd(S[SND_ACID_SPIT], "sputacido_sputo", -12.0f, PR_MID, 3, 0.05f, 0.08f);
  lay(W_SAW).env(0.012f, 0.025f, 0.06f, 2).hz(140.0f, 100.0f, 0.08f).bp(600.0f, 900.0f, 3.0f).gain(1.5f);
  lay(W_SINE).at(0.05f).env(0.001f, 0.005f, 0.07f, 3).hz(650.0f, 220.0f, 0.04f, P_OUT).gain(0.9f);
  lay(W_SINE).at(0.05f).env(0.002f, 0.0f, 0.06f, 2).hz(160.0f, 90.0f, 0.05f).gain(0.4f);
  lay(W_NOISE).at(0.05f).env(0.002f, 0.01f, 0.1f, 2).bp(1800.0f, 1100.0f, 1.8f, 0.1f).gain(1.0f);
  lay(W_GRAIN).at(0.05f).hz(400.0f, 1100.0f).grain(60.0f, 0.012f).env(0.005f, 0.05f, 0.12f, 2).gain(0.35f);
  lay(W_TRI).at(0.07f).env(0.01f, 0.03f, 0.08f, 2).hz(500.0f, 900.0f, 0.12f, P_IN).gain(0.2f);

  // a drop of acid lands (on its circle; then the pool stays): the splat, then the acid fizzing on the ground (a
  // swarm of tiny bubbles popping, "fsss") that fades as the pool settles
  defsnd(S[SND_ACID_SPLASH], "acido_schizzo", -14.0f, PR_MID, 3, 0.05f, 0.08f);
  lay(W_NOISE).env(0.001f, 0.005f, 0.07f, 2).lp(3000.0f, 600.0f, 0.8f, 0.06f).gain(1.2f);
  lay(W_SINE).env(0.001f, 0.005f, 0.07f, 2).hz(320.0f, 140.0f, 0.05f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.001f, 0.015f, 0.08f, 2).bp(1000.0f, 750.0f, 2.0f).gain(0.9f);
  lay(W_GRAIN).at(0.02f).hz(1800.0f, 4200.0f).grain(220.0f, 0.006f).env(0.02f, 0.1f, 0.4f, 2).gain(0.35f);
  lay(W_SNOISE).at(0.02f).hz(7000.0f).env(0.03f, 0.08f, 0.4f, 2).bp(3200.0f, 2600.0f, 1.2f).gain(0.45f);
  lay(W_GRAIN).at(0.03f).hz(700.0f, 1500.0f).grain(40.0f, 0.015f).env(0.02f, 0.1f, 0.35f, 2).gain(0.25f);

  // the sulfur gnats: a little swarm humming by ("bzzzz"), a few wings at slightly different pitches that come near
  // and go away. Low and soft, a buzz and not a whine: it repeats often (one gnat out of four every two seconds, and
  // at every sting: with a cloud of them, all the time), so it stays light
  defsnd(S[SND_GNAT_BUZZ], "moscerini_ronzio", -19.0f, PR_LOW, 2, 0.08f, 0.2f);
  lay(W_SAW).env(0.12f, 0.25f, 0.3f, 2).hz(262.0f, 246.0f).vib(23.0f, 0.5f).bp(950.0f, 1100.0f, 2.0f).gain(0.5f);
  lay(W_SAW).at(0.05f).env(0.1f, 0.2f, 0.3f, 2).hz(284.0f, 270.0f).vib(19.0f, 0.6f).bp(1300.0f, 1000.0f, 2.5f).gain(0.35f);
  lay(W_PULSE).width(0.2f).at(0.12f).env(0.1f, 0.15f, 0.3f, 2).hz(231.0f, 222.0f).vib(27.0f, 0.4f).bp(800.0f, 800.0f, 1.2f).gain(0.3f);
  lay(W_NOISE).env(0.12f, 0.25f, 0.3f, 2).bp(700.0f, 700.0f, 1.5f).gain(0.2f);

  // where a gnat falls, its little cloud of sulfur puffs out: the tiny pop of the gnat, a soft "pfff" that swells
  // and a breath of yellow gas, with a few bubbles fizzing in it
  defsnd(S[SND_SULFUR_PUFF], "zolfo_nuvola", -15.0f, PR_LOW, 3, 0.06f, 0.08f);
  lay(W_SINE).env(0.001f, 0.0f, 0.04f, 3).hz(900.0f, 400.0f, 0.03f, P_OUT).gain(0.4f);
  lay(W_SNOISE).hz(3500.0f).env(0.04f, 0.04f, 0.3f, 2).bp(500.0f, 1100.0f, 1.2f, 0.2f).ccurve(P_OUT).gain(1.5f);
  lay(W_NOISE).env(0.03f, 0.05f, 0.3f, 2).lp(700.0f, 400.0f).gain(0.6f);
  lay(W_SINE).env(0.005f, 0.01f, 0.1f, 2).hz(180.0f, 110.0f, 0.06f).gain(0.35f);
  lay(W_GRAIN).at(0.05f).hz(900.0f, 2000.0f).grain(40.0f, 0.01f).env(0.03f, 0.08f, 0.2f, 2).gain(0.2f);

  // the turtle's volcano erupts (asked with the first bubble): a deep "BOOM" from inside the shell, the rock cracking,
  // the bubbles of lava shot out of the crater one after the other, a sixth of a second apart as they fly (ERUPT_GAP:
  // "blorp-blorp-blorp" with the fiery whoosh; the mountain turtle's fourth and fifth have only their sizzle when they
  // land) and the rumble going on
  defsnd(S[SND_TURTLE_ERUPT], "tartaruga_eruzione", -10.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_SINE).env(0.002f, 0.03f, 0.4f, 2).hz(95.0f, 38.0f, 0.3f, P_OUT).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.01f, 0.18f, 2).hz(230.0f, 120.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.35f, 2).lp(2800.0f, 400.0f, 0.8f, 0.35f).ccurve(P_OUT).gain(1.3f);
  lay(W_CRACK).hz(260.0f, 60.0f).env(0.003f, 0.06f, 0.35f, 2).bp(1500.0f, 900.0f, 1.1f).gain(1.6f);
  for (int k = 0; k < 3; ++k)
    lay(W_SINE).at(0.02f + 0.1667f * (float)k).env(0.004f, 0.02f, 0.09f, 2).hz(170.0f + 30.0f * (float)k, 400.0f + 50.0f * (float)k, 0.07f, P_IN)
        .gain(0.5f);
  lay(W_NOISE).at(0.02f).env(0.02f, 0.3f, 0.2f, 2).bp(500.0f, 1500.0f, 1.2f, 0.45f).gain(0.7f);
  lay(W_SNOISE).hz(90.0f, 60.0f).env(0.02f, 0.15f, 0.6f, 2).gain(0.4f);

  // the mountain turtle pulls into its shell ("CLONK", stone on stone) and rolls (the same sound as it sets off): a
  // heavy stony rumble that goes round with a wobble, the shell knocking on the ground at every turn and the gravel
  // crunching under it
  defsnd(S[SND_SHELL_ROLL], "guscio_rotola", -11.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_FM).env(0.001f, 0.0f, 0.25f, 2).hz(240.0f).fm(1.41f, 2.5f, 0.2f).gain(0.6f);
  lay(W_SINE).env(0.001f, 0.01f, 0.18f, 2).hz(170.0f, 80.0f, 0.08f).gain(0.6f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.03f, 2).bp(1800.0f, 1200.0f, 1.5f).gain(0.8f);
  lay(W_NOISE).at(0.1f).env(0.15f, 0.6f, 0.4f, 2).bp(300.0f, 240.0f, 0.8f).gain(1.1f);
  lay(W_PULSE).width(0.32f).at(0.1f).hz(5.0f, 4.2f).env(0.08f, 0.62f, 0.4f, 2).bp(380.0f, 340.0f, 3.0f).gain(2.8f);
  lay(W_PULSE).width(0.32f).at(0.1f).hz(5.0f, 4.2f).env(0.08f, 0.62f, 0.4f, 2).bp(1400.0f, 1200.0f, 2.5f).gain(0.8f);
  lay(W_CRACK).at(0.1f).hz(120.0f).env(0.1f, 0.5f, 0.4f, 2).bp(1700.0f, 1400.0f, 1.2f).gain(0.8f);
  lay(W_SINE).at(0.1f).env(0.15f, 0.6f, 0.4f, 2).hz(58.0f, 62.0f).vib(3.5f, 2.5f).gain(0.15f);
  lay(W_SAW).at(0.1f).env(0.15f, 0.6f, 0.4f, 2).hz(70.0f, 74.0f).lp(450.0f, 450.0f).vib(3.5f, 2.0f).gain(0.25f);

  // the lava dragon roars (as its breath comes, before its swoop, at 2/3 and 1/3 of its health, when it is beaten):
  // a huge throat opening on the vowel ("GRRROOOAAR", two formants that open), the gravel of its voice, the fire
  // crackling in its mouth and the ground trembling. Big but cartoon
  defsnd(S[SND_DRAGON_ROAR], "drago_ruggito", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_DRAGON_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.6f, 0.6f, 2).hz(62.0f, 52.0f, 1.1f, P_OUT).bp(380.0f, 720.0f, 2.5f, 0.6f).vib(5.0f, 0.7f).gain(1.4f);
  lay(W_SAW).env(0.12f, 0.6f, 0.6f, 2).hz(62.0f, 52.0f, 1.1f, P_OUT).bp(900.0f, 1250.0f, 3.5f, 0.6f).vib(5.0f, 0.7f).gain(0.6f);
  lay(W_SAW).env(0.12f, 0.55f, 0.55f, 2).hz(124.0f, 104.0f, 1.1f, P_OUT).bp(1600.0f, 2000.0f, 4.0f).vib(5.0f, 0.7f).gain(0.25f);
  lay(W_CRACK).hz(120.0f, 80.0f).env(0.12f, 0.6f, 0.6f, 2).bp(900.0f, 900.0f, 1.2f).gain(0.8f);
  lay(W_NOISE).env(0.15f, 0.6f, 0.6f, 2).bp(560.0f, 700.0f, 0.9f).gain(0.6f);
  lay(W_CRACK).at(0.1f).hz(40.0f, 25.0f).env(0.1f, 0.5f, 0.5f, 2).bp(2600.0f, 2000.0f, 1.4f).gain(0.8f);
  lay(W_SINE).env(0.1f, 0.6f, 0.6f, 2).hz(44.0f, 38.0f).gain(0.2f);
  lay(W_GRAIN).at(0.1f).hz(140.0f, 380.0f).grain(35.0f, 0.06f).env(0.2f, 0.6f, 0.5f, 2).gain(0.3f);

  // the dragon's breath of fire (the flame lasts 1.5 s): the fire catching ("FWOOM", a dull blast), then the long
  // roar of the flame pouring out with its crackle, the growl in its throat under it and the hiss of the burning air,
  // dying away at the end
  defsnd(S[SND_DRAGON_BREATH], "drago_soffio", -10.0f, PR_TOP, 1, 0.02f, 0.3f);
  lay(W_SINE).env(0.003f, 0.02f, 0.2f, 2).hz(120.0f, 55.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.005f, 0.03f, 0.25f, 2).lp(3000.0f, 700.0f, 0.8f, 0.2f).ccurve(P_OUT).gain(1.2f);
  lay(W_SNOISE).hz(1500.0f).vib(2.5f, 5.0f).env(0.05f, 1.1f, 0.4f, 2).lp(800.0f, 600.0f, 0.9f).gain(1.2f);
  lay(W_NOISE).env(0.06f, 1.05f, 0.4f, 2).bp(900.0f, 1300.0f, 0.8f).gain(0.9f);
  lay(W_SNOISE).hz(3000.0f).vib(7.0f, 4.0f).env(0.08f, 1.0f, 0.4f, 2).bp(1600.0f, 1500.0f, 1.2f).gain(1.0f);
  lay(W_CRACK).hz(70.0f, 45.0f).vib(3.0f, 5.0f).env(0.05f, 1.0f, 0.4f, 2).bp(2000.0f, 1800.0f, 1.3f).gain(2.2f);
  lay(W_CRACK).hz(20.0f, 15.0f).env(0.05f, 1.0f, 0.4f, 2).bp(900.0f, 800.0f, 1.4f).gain(1.6f);
  lay(W_SAW).env(0.08f, 1.0f, 0.4f, 2).hz(58.0f, 50.0f).lp(450.0f, 450.0f, 1.2f).vib(6.0f, 0.8f).gain(0.4f);
  lay(W_SNOISE).at(0.1f).hz(5000.0f).env(0.15f, 0.8f, 0.45f, 2).bp(2600.0f, 2400.0f, 1.2f).gain(0.35f);

  // the dragon bursts out of the lava (and lands from its swoop): a deep boom, the lava thrown up in a great thick
  // splash ("KA-SPLOOSH") with a big bubble bursting, the crust cracking all round, the drops raining back with
  // their sizzle and the rumble rolling away
  defsnd(S[SND_DRAGON_EMERGE], "drago_emerge", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_DRAGON_EMERGE].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.04f, 0.6f, 2).hz(110.0f, 34.0f, 0.4f, P_OUT).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.01f, 0.22f, 2).hz(280.0f, 130.0f, 0.15f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.002f, 0.06f, 0.55f, 2).lp(3200.0f, 300.0f, 0.8f, 0.5f).ccurve(P_OUT).gain(1.4f);
  lay(W_NOISE).at(0.02f).env(0.02f, 0.1f, 0.5f, 2).bp(420.0f, 260.0f, 1.5f).gain(1.2f);
  lay(W_CRACK).hz(300.0f, 70.0f).env(0.004f, 0.08f, 0.45f, 2).bp(1400.0f, 800.0f, 1.1f).gain(1.7f);
  lay(W_SINE).at(0.05f).env(0.004f, 0.02f, 0.15f, 2).hz(150.0f, 320.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_GRAIN).at(0.25f).hz(300.0f, 900.0f).grain(45.0f, 0.025f).env(0.05f, 0.3f, 0.4f, 2).gain(0.35f);
  lay(W_SNOISE).at(0.25f).hz(6000.0f).env(0.08f, 0.2f, 0.5f, 2).bp(2600.0f, 2200.0f, 1.2f).gain(0.4f);
  lay(W_SNOISE).hz(80.0f, 50.0f).env(0.01f, 0.2f, 0.7f, 2).gain(0.35f);

  // one beat of the dragon's great leathery wings (it repeats every two thirds of a second while it flies): the air
  // drawn in as the wings go up, then the down-stroke pushing it ("WHUMPF", a dull low thump of air), the leather
  // snapping taut and the air rushing away. Soft and low: the beats follow each other for as long as it flies
  defsnd(S[SND_DRAGON_WINGS], "drago_ali", -13.0f, PR_MID, 2, 0.05f, 0.2f);
  lay(W_NOISE).env(0.12f, 0.0f, 0.05f, 2).bp(350.0f, 800.0f, 1.0f, 0.15f).gain(0.5f);
  lay(W_NOISE).at(0.14f).env(0.012f, 0.03f, 0.22f, 2).bp(300.0f, 180.0f, 1.1f, 0.2f).gain(2.0f);
  lay(W_SINE).at(0.14f).env(0.01f, 0.02f, 0.16f, 2).hz(110.0f, 60.0f, 0.1f, P_OUT).gain(0.45f);
  lay(W_TRI).at(0.14f).env(0.008f, 0.02f, 0.12f, 2).hz(240.0f, 140.0f, 0.1f, P_OUT).gain(0.35f);
  lay(W_NOISE).at(0.145f).env(0.003f, 0.01f, 0.07f, 2).bp(900.0f, 700.0f, 1.6f).gain(1.0f);
  lay(W_SNOISE).at(0.16f).hz(3000.0f).env(0.03f, 0.04f, 0.25f, 2).bp(800.0f, 400.0f, 0.9f, 0.25f).gain(0.7f);
}

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----
// Four characters for the hot planet: the domes are a slow, heavy walk in the haze, the channel is a river of fire
// that never stops, the mountains are high and glittering with the metal snow, the caldera of Maat Mons is the fight
// with the dragon. The domes and the caldera share the colour of Venus: the chord a semitone above the tonic, over the
// tonic in the bass (A flat over G, E flat over D).

static void song_cupole(SongSrc& s) {
  // G harmonic minor, 80 BPM: Le Cupole, the plain of flattened lava domes under the thick yellow sky. A slow,
  // heavy, mysterious walk in the heat: the bass steps down the lament line (G, F sharp, F, E, E flat, D) one step a
  // bar, the kick and the deep hand drum are the footsteps (DUM-dum-DUM-dum), the marimba answers on the 2 and the 4,
  // the rattle is the heat and the rain stick the shimmer of the air. Intro (the haze: G minor and A flat over G, the
  // ocarina calling from far away), A (the ocarina: a theme that climbs and sinks with the bass), A' (the two-string
  // fiddle an octave higher, the choir an octave below it), B (the sky opens: E flat and B flat, the ocarina with the
  // choir in thirds, the glass glimmering, down through A flat to D7), break (the steps alone, the call again), A''
  // (the ocarina and the choir, to the turnaround). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "cupole"; s.bpm = 80.0f; s.swing = 0.5f; s.loop = 4; s.key = 7; s.mode = M_HMIN; s.gain = 0.72f;
  s.chords =
    "Gm | Ab/G | Gm | Ab/G D7 |"
    "Gm | D/F# | Gm/F | C/E | Cm/Eb | Gm/D | Am7b5 D7 | Gm |"
    "Gm | D/F# | Gm/F | C/E | Cm/Eb | Gm/D | Am7b5 D7 | Gm |"
    "Eb | Bb/D | Cm | Gm | Eb | Bb/D | Ab | D7 |"
    "Gm | Ab/G | Gm | Ab/G D7 |"
    "Gm | D/F# | Gm/F | C/E | Cm/Eb | Gm/D | Am7b5 | D7 |";
  s.lead =
    // intro: the haze, then the call from far away
    "r:16 | r:8 'C5:4 'Eb5:4 | D5:12 Bb4:4 | C5:4 Eb5:4 D5:4 F#4:4 |"
    // A: the ocarina walks down with the bass
    "G4:4 Bb4:4 D5:6 C5:2 | A4:8 F#4:4 A4:4 | Bb4:6 A4:2 G4:4 D5:4 | E5:8 C5:4 G4:4 |"
    "Eb5:6 D5:2 C5:4 G4:4 | D5:4 Bb4:4 G4:4 Bb4:4 | C5:4 Eb5:4 D5:2 C5:2 A4:4 | Bb4:2 A4:2 G4:12 |"
    // A': the fiddle, an octave higher
    "G5:4 Bb5:4 D6:6 C6:2 | A5:6 C6:2 F#5:4 A5:4 | Bb5:4 D6:4 G5:8 | E6:6 D6:2 C6:4 G5:4 |"
    "Eb6:4 G5:4 C6:6 Bb5:2 | D6:6 C6:2 Bb5:4 G5:4 | A5:4 C6:4 F#5:4 A5:4 | G5:8 Bb5:4 D6:4 |"
    // B: the sky opens
    "Eb5:8 G5:4 Bb5:4 | F5:6 D5:2 Bb4:8 | C5:4 Eb5:4 G5:6 F5:2 | D5:8 Bb4:4 G4:4 |"
    "G5:6 F5:2 Eb5:4 Bb5:4 | D6:8 F5:4 Bb5:4 | C6:6 Bb5:2 Ab5:4 Eb5:4 | D5:4 F#5:4 A5:4 C6:4 |"
    // break: the steps alone, then the call again
    "r:16 | r:16 | r:8 'D5:4 'Bb4:4 | C5:4 Eb5:4 D5:4 F#4:4 |"
    // A'': the ocarina and the choir, to the turnaround
    "G4:4 Bb4:4 D5:6 C5:2 | A4:8 F#4:4 A4:4 | Bb4:6 A4:2 G4:4 D5:4 | E5:8 C5:4 G4:4 |"
    "Eb5:6 D5:2 C5:4 G4:4 | D5:4 Bb4:4 G4:4 Bb4:4 | C5:4 Eb5:4 A4:4 C5:4 | D5:6 C5:2 A4:4 F#4:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.46f, 0.0f, 0.35f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.08f;
  s.tl2 = tcfg(I_ERHU, 0.4f, 0.08f, 0.3f, 0.92f, 0);
  s.tl2.glide = 0.1f;
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.22f, -0.25f, 0.35f, 0.95f, 0);
  s.harm = ".... ........ oooooooo tttttttt .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.36f, 0.0f, 0.0f, 0.85f, 38);
  s.pat[0][0] = "1-------5-------";      // the slow walk: a step of the lament line a bar
  s.pat[0][1] = "1-------1-------";      // two chords in the bar
  s.pat[0][2] = "1---------------";
  s.pat[0][3] = "1---5---8---5---";      // B: it moves
  s.arr[0] = "cccb aaaaaaba aaaaaaba dddddddd cccb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_MARIMBA, 0.16f, 0.25f, 0.25f, 0.9f, 55);   // the answer on the 2 and the 4
  s.pat[1][0] = "....x.......x...";
  s.pat[1][1] = "x...x...x...x...";      // B
  s.arr[1] = "..aa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.25f, 1.0f, 55);       // the hot air
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.13f, 0.35f, 0.45f, 0.85f, 72);     // the glimmer of the yellow sky
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0---2---1---3---";
  s.pat[3][1] = "0-2-1-3-2-4-3-1-";      // B: the sky opens
  s.arr[3] = "aaaa ........ ........ bbbbbbbb aaaa ........";
  // kick, deep hand drum (the footsteps), rattle (the heat), rain stick (the shimmer), big gong, timpani (D, C, G),
  // wooden rim
  const int dk[ND] = { I_KICK, I_HUEHUETL, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_TIMPANI, I_BOMBO_RIM };
  const float dv[ND] = { 0.4f, 0.42f, 0.16f, 0.2f, 0.24f, 0.32f, 0.2f };
  const float dp[ND] = { 0.0f, 0.1f, 0.3f, -0.3f, 0.0f, -0.05f, -0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.189f; s.tom[1] = 1.059f; s.tom[2] = 0.794f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // the walk
  s.drum[0][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[0][DK_CLAP] = ".... .... .... ..o.";
  s.drum[1][DK_KICK] = "x... .... x... ..x."; s.drum[1][DK_SNARE] = ".... x... .... x.x.";  // end of a phrase
  s.drum[1][DK_HAT] = "..o. ..o. ..o. ...."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";  // intro: the haze
  s.drum[2][DK_TOM] = "3... .... .... ....";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // the walk begins
  s.drum[3][DK_OHAT] = ".... .... x... ....";
  s.drum[4][DK_KICK] = "x... ..x. x... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";  // B: fuller
  s.drum[4][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[4][DK_CLAP] = "..x. .... ..x. ....";
  s.drum[5][DK_KICK] = "x..x .... x..x ...."; s.drum[5][DK_SNARE] = ".... x... .... x.x.";  // break: the steps alone
  s.drum[5][DK_TOM] = "1... ..2. 3... ..2."; s.drum[5][DK_CLAP] = ".... ..x. .... ..x.";
  s.drum[6][DK_KICK] = "x... .... x... ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_OHAT] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... ..x. x... ...."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // B begins
  s.drum[7][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[7][DK_CRASH] = "x... .... .... ....";
  s.darr = "c.db gaaaaaab gaaaaaab heeeeeeb ffff gaaaaaab";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_vallis(SongSrc& s) {
  // B minor, 120 BPM: Baltis Vallis, the longest channel of lava in the solar system, a river of fire that never
  // stops. Everything flows: the zither ripples in sixteenths from the first bar to the last (up and down like
  // waves, in B in threes against the fours, swirling), the bass rolls in eighths, the strings push on the offbeat
  // and the hi-hat never rests. Intro (the river starts: the zither alone, then the bass and the drums, the flute's
  // surge), A (the bamboo flute rides the current: B minor, G, D, A, the epic slope of the channel), A' (the horn
  // takes the theme an octave below), B (the river widens: D major and A over C sharp, the flute high with the horns
  // in thirds, the choir), break (the river and the drums alone), A'' (the flute with the horns an octave below, to
  // the turnaround on F sharp 7). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "vallis"; s.bpm = 120.0f; s.swing = 0.5f; s.loop = 4; s.key = 11; s.mode = M_MIN; s.gain = 0.68f;
  s.chords =
    "Bm | G | Bm | F#7 |"
    "Bm | G | D | A | Bm | G | Em7 | F#7 |"
    "Bm | G | D | A | G | A | F#sus4 F#7 | Bm |"
    "D | A/C# | Bm | G | D | A/C# | Em7 | F#7 |"
    "Bm | Bm | G | F#7 |"
    "Bm | G | D | A | Bm | G | Em7 | F#7 |";
  s.lead =
    // intro: the river starts, then the surge of the flute
    "r:16 | r:16 | r:16 | F#5:4 A#5:4 C#6:4 E6:4 |"
    // A: the flute rides the current
    "F#5:4 B5:2 C#6:2 D6:6 C#6:2 | B5:6 A5:2 G5:4 D5:4 | ^F#5:6 E5:2 D5:4 A5:4 | C#6:6 B5:2 A5:4 E5:4 |"
    "D6:6 C#6:2 B5:4 F#5:4 | G5:6 A5:2 B5:4 D6:4 | ~E6:6 D6:2 B5:4 G5:4 | F#5:4 A#5:4 C#6:4 E6:4 |"
    // A': the horn, an octave below
    "F#4:4 B4:2 C#5:2 D5:6 C#5:2 | B4:6 A4:2 G4:4 B4:4 | F#4:6 E4:2 D4:4 A4:4 | C#5:6 B4:2 A4:4 E4:4 |"
    "D5:6 C#5:2 B4:4 G4:4 | C#5:4 E5:4 A5:6 G5:2 | F#5:4 B4:4 A#4:4 C#5:4 | B4:12 r:4 |"
    // B: the river widens
    "D5:4 F#5:4 A5:8 | E5:4 A5:4 C#6:8 | B5:6 A5:2 F#5:4 D5:4 | G5:6 A5:2 B5:4 D6:4 |"
    "D6:6 C#6:2 A5:4 F#5:4 | ~E6:6 D6:2 C#6:4 A5:4 | B5:4 G5:4 E5:4 D6:4 | C#6:6 B5:2 A#5:4 F#5:4 |"
    // break: the river and the drums alone; the surge again
    "r:16 | r:16 | r:8 D5:4 G5:4 | F#5:4 A#5:4 C#6:4 E6:4 |"
    // A'': the flute with the horns below, to the turnaround
    "F#5:4 B5:2 C#6:2 D6:6 C#6:2 | B5:6 A5:2 G5:4 D5:4 | ^F#5:6 E5:2 D5:4 A5:4 | C#6:6 B5:2 A5:4 E5:4 |"
    "D6:6 C#6:2 B5:4 F#5:4 | G5:6 A5:2 B5:4 D6:4 | ~E6:6 D6:2 B5:4 G5:4 | F#5:4 A#5:4 C#6:4 E6:4 |";
  s.tc[T_LEAD] = tcfg(I_DIZI, 0.52f, 0.0f, 0.28f, 0.88f, 0);
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_BUCCINA, 0.46f, -0.05f, 0.35f, 0.9f, 0);
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.24f, -0.25f, 0.3f, 0.9f, 0);
  s.harm = ".... ........ ........ tttttttt .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS, 0.2f, 0.0f, 0.0f, 0.75f, 45);
  s.pat[0][0] = "1-1-5-1-8-1-5-1-";      // rolling eighths
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1-1-1-1-1-1-1-1-";      // B: it pulses on the bass of the chord
  s.arr[0] = ".baa aaaaaaaa aaaaaaaa cccccccc aaaa aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STRINGS, 0.15f, 0.25f, 0.15f, 0.5f, 54);  // the push on the offbeat
  s.pat[1][0] = "..x...x...x...x.";
  s.pat[1][1] = "x.x.x.x.x.x.x.x.";      // B
  s.arr[1] = ".... aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.11f, -0.2f, 0.3f, 1.0f, 55);      // the glow of the channel, in B and at the end
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ ........ aaaaaaaa .... aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GUZHENG, 0.24f, 0.3f, 0.25f, 0.9f, 62);    // the river, from the first bar to the last
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0123 4321 0123 4321";   // waves
  s.pat[3][1] = "0241 3502 4135 2431";   // B: in threes against the fours, swirling
  s.arr[3] = "aaaa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  // kick, snare, hi-hat (it never rests), open hi-hat, dark cymbal, big drum (three tones), tambourine
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CYMBAL, I_TANGGU, I_RIQ };
  const float dv[ND] = { 0.36f, 0.3f, 0.1f, 0.08f, 0.16f, 0.28f, 0.14f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.335f; s.tom[1] = 1.0f; s.tom[2] = 0.75f;
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // A: it flows
  s.drum[0][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[0][DK_CLAP] = ".... x... .... x...";
  s.drum[1][DK_KICK] = "x... ..x. x.x. ...."; s.drum[1][DK_SNARE] = ".... x... .... x.xx";  // end of a phrase
  s.drum[1][DK_HAT] = "xoxo xoxo xoxo x..."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_KICK] = "x... .... x... ...."; s.drum[2][DK_HAT] = "xoxo xoxo xoxo xoxo";   // intro: the drums come in
  s.drum[3][DK_KICK] = "x... .... .... ...."; s.drum[3][DK_SNARE] = ".... .... x... ....";  // B: half time, wide
  s.drum[3][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[3][DK_TOM] = ".... ..2. .... 1.2.";
  s.drum[3][DK_OHAT] = "..x. .... ..x. ....";
  s.drum[4][DK_KICK] = "x.x. ..x. x.x. ..x."; s.drum[4][DK_SNARE] = ".... x... .... x...";  // break: the river's drums
  s.drum[4][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[4][DK_TOM] = "1..2 ..3. 1..2 3.3.";
  s.drum[5][DK_KICK] = "x... ..x. x... ...."; s.drum[5][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[5][DK_HAT] = "..xo xoxo xoxo xoxo"; s.drum[5][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_KICK] = "x... .... .... ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // B begins
  s.drum[6][DK_HAT] = "..x. x.x. x.x. x.x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_TOM] = ".... ..2. .... 1.2.";
  s.drum[7][DK_KICK] = "x... ..x. x... ..x."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // A'': with the tambourine
  s.drum[7][DK_HAT] = "xoxo xoxo xoxo xoxo"; s.drum[7][DK_CLAP] = "..x. x... ..x. x...";
  s.darr = "..cb faaaaaab faaaaaab gddddddb eeeb fhhhhhhb";
  s.dly_mix = 0.24f; s.dly_fb = 0.3f;
}

static void song_maxwell(SongSrc& s) {
  // E lydian (the scale of B major: the A sharp), 96 BPM: Maxwell Montes, the highest mountains of Venus, their
  // tops shining with the "metal snow". High, bright and cold, all glitter: the zither strums its chords like a harp
  // (the frost catching the light), the glass sparkles here and there, the finger cymbals ping like crystals, the
  // rain stick is the snow falling, the timpani and the big gong are the mountains. The lydian chord (F sharp over
  // E) shines over the E in the bass. Intro (the glitter, then the call of the reed flute), A (the flute, with the
  // glass in unison: a wide theme that climbs to the peaks), A' (the bell: the metal snow rings the theme), B (above
  // the clouds: C and D major, far and wide, back to E; the flute with the glass in thirds, the choir), break (the
  // glitter alone, the call again), A'' (the flute and the glass, to the turnaround on B). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "maxwell"; s.bpm = 96.0f; s.swing = 0.5f; s.loop = 4; s.key = 11; s.mode = M_MAJ; s.gain = 0.94f;
  s.chords =
    "Emaj7 | F#/E | Emaj7 | F#/E |"
    "E | F#/E | G#m7 | C#m7 | Amaj7 | F# | Bsus4 | B |"
    "E | F#/E | G#m7 | C#m7 | Amaj7 | F# | Bsus4 | B |"
    "Cmaj7 | D | Emaj7 | C#m7 | Cmaj7 | D | Bsus4 | B7 |"
    "Emaj7 | F#/E | Emaj7 | F#/E |"
    "E | F#/E | G#m7 | C#m7 | Amaj7 | F# | Bsus4 | B |";
  s.lead =
    // intro: the glitter, then the call
    "r:16 | r:16 | r:8 'B5:4 'G#5:4 | A#5:6 G#5:2 F#5:8 |"
    // A: the flute climbs to the peaks
    "E5:4 B5:4 G#5:6 F#5:2 | A#5:6 G#5:2 F#5:4 C#6:4 | B5:6 D#6:2 G#5:8 | E6:6 D#6:2 C#6:4 G#5:4 |"
    "C#6:6 B5:2 A5:4 E5:4 | F#5:4 A#5:4 C#6:6 B5:2 | E6:6 C#6:2 B5:8 | D#6:6 C#6:2 B5:4 F#5:4 |"
    // A': the bell, the metal snow
    "E5:4 B5:4 G#5:6 F#5:2 | A#5:6 G#5:2 F#5:4 C#6:4 | D#6:6 F#6:2 B5:8 | C#6:6 B5:2 G#5:4 E5:4 |"
    "A5:4 C#6:4 E6:6 D#6:2 | F#6:4 C#6:4 A#5:6 B5:2 | B5:4 E6:4 F#6:8 | D#6:6 B5:2 F#5:8 |"
    // B: above the clouds
    "E5:6 G5:2 B5:8 | A5:6 F#5:2 D6:8 | G#5:4 B5:4 E6:6 D#6:2 | C#6:6 B5:2 G#5:4 E5:4 |"
    "G5:4 C6:4 E6:6 D6:2 | F#6:4 D6:4 A5:6 B5:2 | B5:4 E6:4 F#6:6 E6:2 | D#6:4 B5:4 F#5:4 A5:4 |"
    // break: the glitter alone, then the call
    "r:16 | r:16 | r:8 'B5:4 'G#5:4 | A#5:6 G#5:2 F#5:8 |"
    // A'': the flute and the glass, to the turnaround
    "E5:4 B5:4 G#5:6 F#5:2 | A#5:6 G#5:2 F#5:4 C#6:4 | B5:6 D#6:2 G#5:8 | E6:6 D#6:2 C#6:4 G#5:4 |"
    "C#6:6 B5:2 A5:4 E5:4 | F#5:4 A#5:4 C#6:6 B5:2 | E6:6 C#6:2 B5:8 | D#6:6 C#6:2 B5:4 F#5:4 |";
  s.tc[T_LEAD] = tcfg(I_NEY, 0.44f, 0.0f, 0.32f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.1f;
  s.tl2 = tcfg(I_BELL, 0.36f, 0.1f, 0.35f, 0.95f, 0);          // the metal snow
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_GLASS, 0.14f, -0.3f, 0.4f, 0.9f, 0);
  s.harm = ".... uuuuuuuu ........ tttttttt .... uuuuuuuu";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.9f, 40);
  s.pat[0][0] = "1-------5-------";
  s.pat[0][1] = "1---------------";      // intro and break: the E under the shine
  s.pat[0][2] = "1-------1---5---";      // B
  s.arr[0] = "bbbb aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_GUZHENG, 0.13f, 0.25f, 0.35f, 0.95f, 59);  // the frost catching the light: strummed like a harp
  s.tc[T_CHORD].strum = 0.045f;
  s.pat[1][0] = "x-------x-------";
  s.pat[1][1] = "x---------------";
  s.arr[1] = "bbbb aaaaaaaa aaaaaaaa aaaaaaaa bbbb aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.1f, -0.2f, 0.35f, 1.0f, 60);      // the cold air of the peaks
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ aaaaaaaa aaaaaaaa .... aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.12f, 0.35f, 0.45f, 0.85f, 76);    // sparkles here and there
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0..3 .2.. 4..1 ..3.";
  s.pat[3][1] = "0.2. 4.2. 1.3. 5.3.";   // B
  s.arr[3] = "..aa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  // kick, timpani (the mountains, on B), rattle (the snow under the feet), rain stick (the snow falling), big gong,
  // finger cymbals (pitched by the three tom tones: B, G sharp, E, the crystals), wood block
  const int dk[ND] = { I_KICK, I_TIMPANI, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_ZILLS, I_BLOCK };
  const float dv[ND] = { 0.38f, 0.3f, 0.14f, 0.2f, 0.22f, 0.12f, 0.16f };
  const float dp[ND] = { 0.0f, -0.05f, 0.3f, -0.3f, 0.0f, 0.25f, -0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.068f; s.tom[1] = 0.898f; s.tom[2] = 0.713f;
  s.drum[0][DK_KICK] = "x... .... .... ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // A: wide and slow
  s.drum[0][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[0][DK_TOM] = "1... ..2. .... 3...";
  s.drum[1][DK_KICK] = "x... .... x... ...."; s.drum[1][DK_SNARE] = ".... .... x... x.x.";  // end of a phrase
  s.drum[1][DK_HAT] = "..o. ..o. ..o. ...."; s.drum[1][DK_TOM] = "1.2. 3... 2... 1...";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";  // intro: the peaks
  s.drum[2][DK_TOM] = "1... .... 2... ....";
  s.drum[3][DK_KICK] = "x... ..x. x... ...."; s.drum[3][DK_SNARE] = ".... .... x... ....";  // B: fuller
  s.drum[3][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[3][DK_TOM] = "1... 2... 3... 2...";
  s.drum[3][DK_CLAP] = ".... x... .... x...";
  s.drum[4][DK_TOM] = "1.2. 3.2. 1.2. 3..."; s.drum[4][DK_HAT] = "..o. ..o. ..o. ..o.";   // break: the glitter
  s.drum[4][DK_KICK] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x... .... .... ...."; s.drum[5][DK_SNARE] = ".... .... x... ....";  // a part begins
  s.drum[5][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[5][DK_CRASH] = "x... .... .... ....";
  s.drum[5][DK_OHAT] = "x... .... .... ....";
  s.drum[6][DK_KICK] = "x... ..x. x... ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // B begins
  s.drum[6][DK_HAT] = "x.o. x.o. x.o. x.o."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_TOM] = "1... 2... 3... 2...";
  s.darr = "c.eb faaaaaab faaaaaab gddddddb eeeb faaaaaab";
  s.dly_mix = 0.34f; s.dly_fb = 0.42f;
}

static void song_maat(SongSrc& s) {
  // D harmonic minor with the Neapolitan E flat, 148 BPM: Maat Mons, the fight with the lava dragon in the caldera.
  // Powerful and hot: the heavy drums in half time, the bass driving in eighths, and the blows of the lava (the
  // timpani, the anvil and the dry stabs on the 3+3+2) that hit like the dragon coming out of the lake. Its theme on
  // the boss lead, a rising fifth that grinds on the semitone (A, B flat, A), with the tuba an octave below. Intro
  // (its heart beating under the lava: D minor and E flat over D, the theme shows itself), A (the dragon), A' (the
  // heroes answer: the horn, higher and brighter, to F major), B (the fight in the air: B flat, C, A minor, the
  // arpeggio swirling, the choir, the E flat before the A7), break (the lava blows alone and the snare roll), A''
  // (the dragon again, everything together). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "maat"; s.bpm = 148.0f; s.swing = 0.5f; s.loop = 4; s.key = 2; s.mode = M_HMIN; s.gain = 0.72f;
  s.chords =
    "Dm | Eb/D | Dm | A7 |"
    "Dm | Bb | Gm | A7 | Dm | Bb | Eb | A7 |"
    "Dm | Bb | Gm | A7 | Dm | F | Gm A7 | Dm |"
    "Bb | C | Am | Dm | Bb | C | Eb | A7 |"
    "Dm | Dm | Eb | A7 |"
    "Dm | Bb | Gm | A7 | Dm | Bb | Eb | A7 |";
  s.lead =
    // intro: the heartbeat under the lava, the theme shows itself
    "r:16 | r:16 | !D5:4 A5:6 Bb5:2 A5:4 | C#6:6 Bb5:2 A5:4 E5:4 |"
    // A: the dragon
    "!D5:4 A5:6 Bb5:2 A5:4 | !Bb5:4 F5:4 D5:4 F5:4 | G5:6 A5:2 Bb5:4 D6:4 | C#6:6 Bb5:2 A5:4 E5:4 |"
    "!D6:4 A5:6 Bb5:2 A5:4 | F5:4 Bb5:4 D6:6 C6:2 | Eb6:6 D6:2 Bb5:4 G5:4 | A5:4 E5:4 C#5:4 E5:4 |"
    // A': the heroes answer
    "A4:4 D5:4 F5:6 E5:2 | D5:6 C5:2 Bb4:4 F4:4 | G4:4 Bb4:4 D5:4 G5:4 | E5:6 D5:2 C#5:8 |"
    "F5:4 A5:4 D6:6 C#6:2 | C6:6 A5:2 F5:4 A5:4 | Bb5:4 G5:4 A5:4 C#6:4 | D6:8 r:4 A4:4 |"
    // B: the fight in the air
    "F5:8 Bb5:4 D6:4 | E6:8 C6:4 G5:4 | A5:6 B5:2 C6:4 E6:4 | D6:8 A5:4 F5:4 |"
    "D6:6 C6:2 Bb5:4 F5:4 | G5:4 C6:4 E6:6 D6:2 | Eb6:6 D6:2 Bb5:4 G5:4 | C#6:4 E6:4 A5:4 G5:4 |"
    // break: the lava blows alone, then the pick-up
    "r:16 | r:16 | r:16 | r:8 A4:2 C#5:2 E5:2 G5:2 |"
    // A'': the dragon again, everything together
    "!D5:4 A5:6 Bb5:2 A5:4 | !Bb5:4 F5:4 D5:4 F5:4 | G5:6 A5:2 Bb5:4 D6:4 | C#6:6 Bb5:2 A5:4 E5:4 |"
    "!D6:4 A5:6 Bb5:2 A5:4 | F5:4 Bb5:4 D6:6 C6:2 | Eb6:6 D6:2 Bb5:4 G5:4 | A5:4 E5:4 C#5:4 E5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.5f, 0.0f, 0.18f, 0.85f, 0);   // the dragon
  s.tl2 = tcfg(I_BUCCINA, 0.44f, 0.05f, 0.3f, 0.9f, 0);           // the heroes
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_TUBA, 0.26f, -0.1f, 0.1f, 0.85f, 0);
  s.harm = "..oo oooooooo ........ ffffffff .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.34f, 0.0f, 0.0f, 0.8f, 38);
  s.pat[0][0] = "1.1.8.1.1.1.8.1.";      // driving eighths
  s.pat[0][1] = "1..1..1.1..1..1.";      // intro and break: the blows
  s.pat[0][2] = "1.1.1.1.5.5.5.5.";      // B
  s.arr[0] = "bbbb aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.16f, 0.25f, 0.12f, 0.5f, 55);     // the blows of the lava
  s.pat[1][0] = "x.....x.....x...";
  s.pat[1][1] = "x...x...x...x...";      // B
  s.arr[1] = "..aa ........ aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.12f, -0.2f, 0.2f, 1.0f, 53);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ ........ aaaaaaaa .... aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_ARP, 0.15f, 0.3f, 0.2f, 0.6f, 62);         // B: swirling in the air
  s.pat[3][0] = "0213 2435 0213 2435";
  s.arr[3] = ".... ........ ........ aaaaaaaa .... ........";
  // kick, snare drum, hi-hat, open hi-hat, dark cymbal, timpani (D, A, G), the anvil: the blows of the lava
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CYMBAL, I_TIMPANI, I_ANVIL };
  const float dv[ND] = { 0.5f, 0.34f, 0.08f, 0.07f, 0.18f, 0.4f, 0.12f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 0.891f; s.tom[2] = 0.794f;
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // A: heavy, half time
  s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[0][DK_TOM] = "1... ..1. .... 2...";
  s.drum[1][DK_KICK] = "x... ..x. x.x. x..."; s.drum[1][DK_SNARE] = ".... .... x... xxxx";  // end of a phrase
  s.drum[1][DK_HAT] = "x.x. x.x. x... ...."; s.drum[1][DK_TOM] = ".... .... 1.2. 3.3.";
  s.drum[2][DK_KICK] = "x..x .... x..x ...."; s.drum[2][DK_TOM] = "1..1 .... 1..1 ....";   // intro: the heartbeat
  s.drum[3][DK_KICK] = "x.x. ..x. x.x. ..x."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B: the fight in the air
  s.drum[3][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x... ..x. .... x..."; s.drum[4][DK_TOM] = "1... ..2. .... 3...";   // break: the lava blows
  s.drum[4][DK_CLAP] = "x... ..x. .... x..."; s.drum[4][DK_CRASH] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x... x... x.x. x..."; s.drum[5][DK_SNARE] = "rrrr rrrr RRRR RRRR";  // the roll into a part
  s.drum[6][DK_KICK] = "x... ..x. x... ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // a part begins
  s.drum[6][DK_HAT] = "..x. x.x. x.x. x.x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_TOM] = "1... ..1. .... 2...";
  s.drum[7][DK_KICK] = "x... ..x. x... ..x."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // A'': everything together
  s.drum[7][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[7][DK_TOM] = "1... ..1. .... 2...";
  s.drum[7][DK_CLAP] = "x... .... .... ....";
  s.darr = "cccf gaaaaaab gaaaaaab gddddddb eeef ghhhhhhb";
  s.dly_mix = 0.16f; s.dly_fb = 0.25f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "lava_bolle",          0x2A7A5C11u, 1.242377f,    0 },
  { "sfrigolio",           0x84D73789u, 1.049509f,    0 },
  { "lava_sale",           0x1982360Bu, 1.99622f,     0 },
  { "salamandra_soffio",   0xCBE91439u, 1.726f,       0 },
  { "salamandra_tuffo",    0xE59572A7u, 1.30651f,     0 },
  { "sputacido_sputo",     0x6CF7871Fu, 1.561015f,    0 },
  { "acido_schizzo",       0x28A625CEu, 1.14161f,     0 },
  { "moscerini_ronzio",    0x6B5CFC0Fu, 0.6856994f,   0 },
  { "zolfo_nuvola",        0x841F5EF5u, 1.399516f,    0 },
  { "tartaruga_eruzione",  0xD5A42CFCu, 2.173938f,    0 },
  { "guscio_rotola",       0xA77AB304u, 1.707622f,    0 },
  { "drago_ruggito",       0x2AD1765Cu, 1.602484f,    0 },
  { "drago_soffio",        0x14547F8Cu, 2.541182f,    0 },
  { "drago_emerge",        0xA85538EEu, 2.26456f,     0 },
  { "drago_ali",           0x40CAA11Eu, 1.162193f,    0 },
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

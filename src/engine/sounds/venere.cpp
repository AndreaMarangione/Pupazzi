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
  defsnd(S[SND_LAVA_BUBBLE], "lava_bolle", -17.0f, PR_LOW, 2, 0.08f, 0.15f);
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

  // the salamander's breath (and the fire salamander's, wider): its throat swells as it breathes in (a rising
  // "hhhuup", a croak in its gullet and the embers waking up), then the flame bursts out ("FWOOSH", a puff of fire
  // with its crackle) and dies away
  defsnd(S[SND_SALA_BREATH], "salamandra_soffio", -13.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.36f, 0.04f, 0.06f, 2).bp(380.0f, 1300.0f, 1.6f, 0.42f).ccurve(P_IN).gain(0.9f);
  lay(W_SAW).env(0.25f, 0.12f, 0.08f, 2).hz(105.0f, 150.0f, 0.42f, P_IN).bp(650.0f, 900.0f, 3.0f).vib(13.0f, 0.9f).gain(0.5f);
  lay(W_CRACK).hz(8.0f, 35.0f, 0.42f, P_IN).env(0.3f, 0.1f, 0.06f, 2).bp(2100.0f, 2100.0f, 1.4f).gain(0.6f);
  lay(W_SINE).at(0.46f).env(0.002f, 0.01f, 0.1f, 2).hz(170.0f, 80.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_SNOISE).at(0.46f).hz(4500.0f).env(0.012f, 0.1f, 0.38f, 2).bp(700.0f, 1400.0f, 0.9f, 0.2f).ccurve(P_OUT).gain(1.6f);
  lay(W_NOISE).at(0.46f).env(0.01f, 0.1f, 0.35f, 2).lp(650.0f, 420.0f, 0.9f).gain(0.9f);
  lay(W_CRACK).at(0.46f).hz(90.0f, 35.0f).env(0.01f, 0.12f, 0.32f, 2).bp(1800.0f, 1400.0f, 1.2f).gain(1.5f);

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
  defsnd(S[SND_ACID_SPIT], "sputacido_sputo", -14.0f, PR_MID, 3, 0.05f, 0.08f);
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
  // and go away. Low and soft, a buzz and not a whine: it repeats (one gnat out of four every two seconds, and at
  // every sting)
  defsnd(S[SND_GNAT_BUZZ], "moscerini_ronzio", -18.0f, PR_LOW, 2, 0.08f, 0.2f);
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

  // the turtle's volcano erupts: a deep "BOOM" from inside the shell, the rock cracking, three bubbles of lava shot
  // out of the crater one after the other ("blorp-blorp-blorp" with the fiery whoosh) and the rumble going on
  defsnd(S[SND_TURTLE_ERUPT], "tartaruga_eruzione", -10.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_SINE).env(0.002f, 0.03f, 0.4f, 2).hz(95.0f, 38.0f, 0.3f, P_OUT).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.01f, 0.18f, 2).hz(230.0f, 120.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.002f, 0.04f, 0.35f, 2).lp(2800.0f, 400.0f, 0.8f, 0.35f).ccurve(P_OUT).gain(1.3f);
  lay(W_CRACK).hz(260.0f, 60.0f).env(0.003f, 0.06f, 0.35f, 2).bp(1500.0f, 900.0f, 1.1f).gain(1.6f);
  for (int k = 0; k < 3; ++k)
    lay(W_SINE).at(0.04f + 0.09f * (float)k).env(0.004f, 0.02f, 0.09f, 2).hz(170.0f + 30.0f * (float)k, 400.0f + 50.0f * (float)k, 0.07f, P_IN)
        .gain(0.5f);
  lay(W_NOISE).at(0.04f).env(0.02f, 0.15f, 0.2f, 2).bp(500.0f, 1500.0f, 1.2f, 0.3f).gain(0.7f);
  lay(W_SNOISE).hz(90.0f, 60.0f).env(0.02f, 0.15f, 0.5f, 2).gain(0.4f);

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

static void song_cupole(SongSrc& s) {
  song_placeholder(s, "cupole", 92.0f, 9, M_DOR, 0.62f,
                   "Am7 | Am7 | D | Am7 | F | G | Am7 | Em7 | Am7 |",
                   "r:16 | E5:4 G5:4 A5:8 | F#5:4 E5:4 D5:8 | C5:4 D5:4 E5:8 | A4:4 C5:4 F5:8 | G5:4 F5:4 D5:8 |"
                   "E5:4 D5:4 C5:4 B4:4 | B4:8 G4:8 | A4:8 C5:4 E5:4 |");
}

static void song_vallis(SongSrc& s) {
  song_placeholder(s, "vallis", 108.0f, 4, M_MIN, 0.62f,
                   "Em | Em | C | D | Em | Am | C | D | B |",
                   "r:16 | E5:4 G5:4 B5:8 | C6:4 B5:4 G5:8 | A5:4 F#5:4 D5:8 | E5:4 G5:4 B5:4 G5:4 | A5:4 C6:4 E6:8 |"
                   "E6:4 C6:4 G5:8 | F#5:4 A5:4 D6:8 | D#5:4 F#5:4 B5:8 |");
}

static void song_maxwell(SongSrc& s) {
  song_placeholder(s, "maxwell", 84.0f, 2, M_MIN, 0.62f,
                   "Dm | Dm | Bb | C | Dm | Gm | Bb | C | A |",
                   "r:16 | D5:6 E5:2 F5:8 | G5:4 F5:4 D5:8 | C5:4 A4:4 F4:8 | D5:4 F5:4 A5:8 | G5:4 Bb5:4 D5:8 |"
                   "F5:4 D5:4 Bb4:8 | C5:4 E5:4 G5:8 | A4:8 C#5:4 E5:4 |");
}

static void song_maat(SongSrc& s) {
  song_placeholder(s, "maat", 138.0f, 1, M_PHR, 0.62f,
                   "C#m | C#m | D | C#m | Bm | D | E | D | C#m |",
                   "r:16 | C#5:2 C#5:2 E5:2 G#5:2 C#6:8 | D6:4 C#6:4 A5:8 | G#5:4 E5:4 C#5:8 | B4:2 D5:2 F#5:4 B5:8 |"
                   "A5:4 F#5:4 D5:8 | E5:4 G#5:4 B5:8 | A5:4 F#5:4 D5:8 | C#5:8 G#4:8 |");
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "lava_bolle",          0x2A7A5C11u, 1.242377f,    0 },
  { "sfrigolio",           0x84D73789u, 1.049509f,    0 },
  { "lava_sale",           0x1982360Bu, 1.99622f,     0 },
  { "salamandra_soffio",   0x2911DD10u, 1.725999f,    0 },
  { "salamandra_tuffo",    0xE59572A7u, 1.30651f,     0 },
  { "sputacido_sputo",     0x6CF7871Fu, 1.561015f,    0 },
  { "acido_schizzo",       0x28A625CEu, 1.14161f,     0 },
  { "moscerini_ronzio",    0x6B5CFC0Fu, 0.6856994f,   0 },
  { "zolfo_nuvola",        0x841F5EF5u, 1.399516f,    0 },
  { "tartaruga_eruzione",  0xDEA99936u, 2.03011f,     0 },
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

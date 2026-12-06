// The Moon (0.7): the sounds of its monsters (fleas, moles, spitters, golems), of the mini-bosses, of
// the crater worm and of the fall into a deep crevasse; the tunes of its maps (Mare della
// Tranquillita', Crateri, Lato nascosto) and of the worm's den. The ids are in audio.h (block of the
// Moon), the instruments in audio_int.h.
#include "engine/audio_int.h"
#include <string.h>

// The Moon has no air: its creatures are heard through the ground more than through the air. The impacts
// are dull and round (low-passed, little crackle and hiss, the body between 200 and 500 Hz where the little
// speaker plays, the weight below), the critters light and springy. The frequent ones (hop, digging, rumble)
// are short or soft and stay away from the band of the heroes' hits; the boss and the falls are loud.
static void define_sounds(SDef* S) {
  // flea hop: a tiny spring going up ("boing", the coil wobbling as it lets go) and the tick of six little legs
  // leaving the ground. Short and quiet: a swarm hops all the time (the jitter makes every flea a bit different)
  defsnd(S[SND_FLEA_HOP], "pulce_salto", -19.0f, PR_LOW, 3, 0.1f, 0.05f);
  lay(W_TRI).env(0.002f, 0.012f, 0.06f, 2).hz(560.0f, 1250.0f, 0.06f, P_OUT).vib(32.0f, 1.4f).opt(LF_VIBENV).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.008f, 0.05f, 2).hz(1120.0f, 2500.0f, 0.05f, P_OUT).vib(32.0f, 1.4f).opt(LF_VIBENV).gain(0.12f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.007f, 2).bp(3300.0f, 3300.0f, 2.0f).gain(0.45f);

  // flea pounce (at a hero, from up to 2.5 m): it crouches (the spring squeezed), springs off with a whoosh
  // that goes up and bites where it lands (a dry chitter of the mandibles). The whole jump in a quarter of a
  // second: it says "pounce" whether it plays at the take-off or at the landing
  defsnd(S[SND_FLEA_POUNCE], "pulce_balzo", -13.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_TRI).env(0.003f, 0.015f, 0.03f, 2).hz(880.0f, 560.0f, 0.04f, P_OUT).gain(0.35f);
  lay(W_TRI).at(0.035f).env(0.004f, 0.03f, 0.09f, 2).hz(430.0f, 1550.0f, 0.11f, P_IN).vib(26.0f, 1.1f).opt(LF_VIBENV).gain(0.8f);
  lay(W_NOISE).at(0.035f).env(0.06f, 0.0f, 0.05f, 2).bp(900.0f, 3000.0f, 1.6f, 0.11f).gain(0.5f);
  lay(W_PULSE).at(0.15f).width(0.1f).hz(58.0f, 46.0f).env(0.002f, 0.07f, 0.03f, 2).bp(2600.0f, 2600.0f, 3.0f).gain(1.2f);
  lay(W_NOISE).at(0.15f).env(0.001f, 0.0f, 0.018f, 2).bp(1700.0f, 1700.0f, 2.0f).gain(0.5f);

  // mole digging under the regolith: the mound of dust that runs. A soft, low rumble that swells and fades,
  // made to join the next one (it repeats every 0.75 s while the mole moves), and the paws scraping the gravel
  // four times, quick as a dog digging
  defsnd(S[SND_MOLE_DIG], "talpa_scava", -19.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_NOISE).env(0.18f, 0.22f, 0.38f, 2).lp(460.0f, 350.0f, 1.1f).gain(1.0f);
  lay(W_NOISE).env(0.18f, 0.22f, 0.38f, 2).lp(200.0f, 170.0f, 0.8f).gain(0.6f);
  for (int k = 0; k < 4; ++k)
    lay(W_CRACK).at(0.04f + 0.18f * (float)k).hz(320.0f, 140.0f).env(0.006f, 0.025f, 0.06f, 2).bp(900.0f, 650.0f, 2.0f)
        .gain(k == 0 || k == 3 ? 0.7f : 0.9f);

  // the mole springs out under a hero: the crust breaks (a round thud with the crackle of the crust), the dirt
  // bursts up and its pebbles rain down, and the mole squeaks "yip!" as it pops out
  defsnd(S[SND_MOLE_OUT], "talpa_esce", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_SINE).env(0.002f, 0.02f, 0.2f, 2).hz(185.0f, 65.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_SINE).env(0.002f, 0.0f, 0.11f, 2).hz(430.0f, 230.0f, 0.06f, P_OUT).gain(0.7f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.22f, 2).lp(3000.0f, 420.0f, 0.8f, 0.22f).ccurve(P_OUT).gain(1.1f);
  lay(W_CRACK).hz(260.0f, 90.0f).env(0.004f, 0.03f, 0.18f, 2).bp(1400.0f, 850.0f, 1.2f).gain(1.3f);
  lay(W_CRACK).at(0.1f).hz(45.0f, 12.0f).env(0.01f, 0.15f, 0.3f, 2).bp(1700.0f, 1300.0f, 1.4f).gain(1.0f);
  lay(W_TRI).at(0.07f).env(0.006f, 0.02f, 0.03f, 2).hz(980.0f, 1560.0f, 0.04f, P_OUT).gain(0.3f);
  lay(W_TRI).at(0.12f).env(0.002f, 0.01f, 0.07f, 2).hz(1560.0f, 1150.0f, 0.07f, P_IN).vib(16.0f, 0.5f).gain(0.3f);

  // the spitter spits a stone: the cheeks pop ("ptoo": a hollow cork pop that drops), a puff of breath and the
  // stone going off. Short and round: it spits three in a row (the worm's volleys use it too, up to seven)
  defsnd(S[SND_SPIT], "sputo", -12.0f, PR_MID, 3, 0.05f, 0.06f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(1500.0f, 1500.0f, 1.5f).gain(0.8f);
  lay(W_SINE).at(0.004f).env(0.002f, 0.012f, 0.085f, 2).hz(540.0f, 200.0f, 0.06f, P_OUT).gain(0.85f);
  lay(W_FM).at(0.004f).env(0.002f, 0.0f, 0.07f, 2).hz(310.0f, 170.0f, 0.05f, P_OUT).fm(1.0f, 1.8f, 0.3f).gain(0.35f);
  lay(W_NOISE).at(0.012f).env(0.012f, 0.02f, 0.08f, 2).bp(650.0f, 1900.0f, 1.3f, 0.1f).gain(0.45f);

  // a stone lands (the spitter's, the worm's, the ancient golem's boulder): heavy but dull, felt more than heard
  // (no air: no crack, all low-passed), and the regolith puffing up softly around it
  defsnd(S[SND_STONE_LAND], "sasso_a_terra", -13.0f, PR_MID, 3, 0.06f, 0.05f);
  lay(W_SINE).env(0.002f, 0.015f, 0.2f, 2).hz(150.0f, 55.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_SINE).env(0.002f, 0.005f, 0.14f, 2).hz(340.0f, 200.0f, 0.07f, P_OUT).gain(0.8f);
  lay(W_NOISE).env(0.002f, 0.01f, 0.12f, 2).bp(320.0f, 260.0f, 1.0f).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.01f, 0.15f, 2).lp(1300.0f, 280.0f, 0.8f, 0.14f).gain(1.0f);
  lay(W_SNOISE).at(0.02f).hz(1600.0f, 800.0f).env(0.04f, 0.04f, 0.3f, 2).lp(900.0f, 400.0f).gain(0.3f);

  // the golem stomps: a foot of rock on the regolith, very heavy (the body in the band of the little speaker,
  // the weight below), the ground crunching and the stones of its leg knocking together
  defsnd(S[SND_GOLEM_STOMP], "golem_pestone", -10.0f, PR_HIGH, 2, 0.03f, 0.1f);
  lay(W_SINE).env(0.002f, 0.03f, 0.38f, 2).hz(105.0f, 40.0f, 0.2f, P_OUT).gain(0.7f);
  lay(W_SINE).env(0.002f, 0.01f, 0.2f, 2).hz(300.0f, 150.0f, 0.12f, P_OUT).gain(0.9f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.2f, 2).bp(330.0f, 250.0f, 1.0f).gain(1.0f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.22f, 2).lp(1700.0f, 240.0f, 0.8f, 0.2f).gain(1.1f);
  lay(W_CRACK).hz(200.0f, 55.0f).env(0.005f, 0.06f, 0.26f, 2).bp(850.0f, 550.0f, 1.0f).gain(1.5f);
  lay(W_FM).at(0.012f).env(0.001f, 0.0f, 0.07f, 3).hz(610.0f).fm(1.41f, 2.2f, 0.3f).gain(0.22f);
  lay(W_FM).at(0.07f).env(0.001f, 0.0f, 0.06f, 3).hz(530.0f).fm(1.41f, 2.2f, 0.3f).gain(0.16f);

  // ...and the shock wave it raises, a ring that runs out on the ground for 1.25 s: a deep "vwoom" rolling away
  // (its tone and the band of the rumble sink as it goes, the regolith grains thrown up behind the front)
  defsnd(S[SND_SHOCKWAVE], "onda_urto", -11.0f, PR_HIGH, 2, 0.03f, 0.15f);
  lay(W_SINE).at(0.03f).env(0.06f, 0.1f, 0.95f, 2).hz(92.0f, 58.0f, 1.0f, P_OUT).gain(0.45f);
  lay(W_TRI).at(0.03f).env(0.06f, 0.1f, 0.85f, 2).hz(250.0f, 150.0f, 1.0f, P_OUT).vib(7.0f, 0.5f).gain(0.45f);
  lay(W_NOISE).at(0.02f).env(0.08f, 0.15f, 0.95f, 2).bp(800.0f, 260.0f, 1.2f, 1.1f).ccurve(P_OUT).gain(1.4f);
  lay(W_GRAIN).at(0.05f).hz(160.0f, 480.0f).grain(50.0f, 0.04f).env(0.1f, 0.3f, 0.7f, 2).gain(0.35f);

  // the ancient golem throws a boulder at whoever is far: the stone grinding as it lifts it, a deep grunt and
  // the boulder going off with a heavy whoosh (it lands later with SND_STONE_LAND)
  defsnd(S[SND_BOULDER], "masso", -11.0f, PR_HIGH, 2, 0.03f, 0.15f);
  lay(W_CRACK).hz(140.0f, 240.0f).env(0.05f, 0.12f, 0.1f, 2).bp(800.0f, 1050.0f, 1.3f).gain(1.5f);
  lay(W_SAW).at(0.05f).env(0.04f, 0.12f, 0.15f, 2).hz(78.0f, 66.0f).bp(470.0f, 470.0f, 2.0f).vib(8.0f, 0.6f).gain(1.1f);
  lay(W_SAW).at(0.05f).env(0.04f, 0.12f, 0.15f, 2).hz(78.0f, 66.0f).bp(820.0f, 820.0f, 3.0f).vib(8.0f, 0.6f).gain(0.5f);
  lay(W_NOISE).at(0.2f).env(0.1f, 0.04f, 0.3f, 2).bp(320.0f, 1300.0f, 1.6f, 0.2f).ccurve(P_IN).gain(1.0f);
  lay(W_SINE).at(0.2f).env(0.1f, 0.04f, 0.3f, 2).hz(125.0f, 88.0f).gain(0.3f);
  lay(W_NOISE).at(0.38f).env(0.02f, 0.0f, 0.25f, 2).bp(1300.0f, 480.0f, 1.6f, 0.25f).gain(0.55f);

  // the worm moving under the ground (it repeats every 0.67 s while it burrows, and as a den trembles before it
  // comes out): a deep rumble that swells and fades like the rings of its body pushing the rock, made to join the
  // next one, its groan and the rocks rolling away
  defsnd(S[SND_WORM_RUMBLE], "verme_brontolio", -15.0f, PR_MID, 2, 0.04f, 0.2f);
  lay(W_SNOISE).hz(150.0f, 110.0f).env(0.2f, 0.3f, 0.45f, 2).gain(0.5f);
  lay(W_NOISE).env(0.2f, 0.3f, 0.45f, 2).bp(450.0f, 330.0f, 0.8f).gain(1.0f);
  lay(W_SAW).env(0.25f, 0.25f, 0.45f, 2).hz(56.0f, 50.0f).lp(380.0f, 380.0f, 1.5f).vib(4.0f, 1.0f).gain(0.45f);
  lay(W_GRAIN).hz(180.0f, 520.0f).grain(28.0f, 0.05f).env(0.2f, 0.3f, 0.4f, 2).gain(0.35f);
  lay(W_CRACK).hz(22.0f).env(0.2f, 0.3f, 0.4f, 2).bp(650.0f, 650.0f, 1.0f).gain(0.55f);

  // the worm bursts out of the ground (from a den, or erupting under a hero): the ground explodes (a deep boom,
  // the crust cracking, the regolith thrown up that rains down) and the worm groans and hisses as it rises
  defsnd(S[SND_WORM_OUT], "verme_esce", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_WORM_OUT].duck = 0.85f;
  lay(W_SINE).env(0.003f, 0.04f, 0.5f, 2).hz(118.0f, 38.0f, 0.3f, P_OUT).gain(0.9f);
  lay(W_SINE).env(0.003f, 0.02f, 0.22f, 2).hz(330.0f, 170.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.003f, 0.06f, 0.5f, 2).lp(3200.0f, 340.0f, 0.8f, 0.5f).ccurve(P_OUT).gain(1.4f);
  lay(W_CRACK).hz(280.0f, 70.0f).env(0.005f, 0.08f, 0.42f, 2).bp(1250.0f, 700.0f, 1.0f).gain(1.7f);
  lay(W_CRACK).at(0.18f).hz(50.0f, 15.0f).env(0.02f, 0.3f, 0.45f, 2).bp(1500.0f, 1100.0f, 1.3f).gain(1.2f);
  lay(W_SAW).at(0.12f).env(0.1f, 0.2f, 0.35f, 2).hz(105.0f, 140.0f, 0.3f, P_OUT).bp(600.0f, 880.0f, 2.0f).vib(9.0f, 0.8f).gain(0.6f);
  lay(W_NOISE).at(0.14f).env(0.15f, 0.12f, 0.3f, 2).bp(2300.0f, 1900.0f, 2.5f).gain(0.22f);

  // the worm dives back: its body sliding down into the hole (a whoosh that falls, the groan going down), the
  // earth pouring after it and a muffled thud far down as it disappears
  defsnd(S[SND_WORM_DIVE], "verme_si_tuffa", -10.0f, PR_HIGH, 1, 0.02f, 0.2f);
  lay(W_NOISE).env(0.08f, 0.1f, 0.35f, 2).bp(1600.0f, 280.0f, 1.3f, 0.5f).ccurve(P_OUT).gain(1.3f);
  lay(W_SAW).env(0.08f, 0.15f, 0.25f, 2).hz(140.0f, 80.0f, 0.45f, P_IN).bp(520.0f, 300.0f, 2.0f).gain(0.6f);
  lay(W_CRACK).at(0.1f).hz(70.0f, 25.0f).env(0.05f, 0.25f, 0.3f, 2).bp(1200.0f, 900.0f, 1.2f).gain(1.0f);
  lay(W_SNOISE).at(0.1f).hz(900.0f, 400.0f).env(0.1f, 0.2f, 0.3f, 2).gain(0.3f);
  lay(W_SINE).at(0.42f).env(0.004f, 0.02f, 0.25f, 2).hz(130.0f, 50.0f, 0.15f, P_OUT).gain(0.7f);
  lay(W_NOISE).at(0.42f).env(0.003f, 0.02f, 0.15f, 2).lp(900.0f, 250.0f).gain(0.6f);

  // the worm roars (at 2/3 and 1/3 of its health, and when it is beaten): a huge throat, more gurgle than voice
  // ("grooaar": the vowel opens from o to a and the pitch rises a little), the growl an octave below rattling,
  // the ground trembling, and a hiss at the end. Big but not scary: a cartoon monster
  defsnd(S[SND_WORM_ROAR], "verme_ruggito", -7.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_WORM_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.6f, 0.55f, 2).hz(62.0f, 74.0f, 0.5f, P_OUT).bp(380.0f, 720.0f, 2.5f, 0.6f).vib(6.0f, 0.7f).gain(1.5f);
  lay(W_SAW).env(0.12f, 0.6f, 0.55f, 2).hz(62.0f, 74.0f, 0.5f, P_OUT).bp(800.0f, 1150.0f, 3.5f, 0.6f).vib(6.0f, 0.7f).gain(0.7f);
  lay(W_PULSE).width(0.2f).env(0.12f, 0.6f, 0.55f, 2).hz(31.0f, 37.0f, 0.5f, P_OUT).lp(600.0f, 600.0f, 1.0f).gain(0.3f);
  lay(W_NOISE).env(0.15f, 0.6f, 0.5f, 2).bp(600.0f, 600.0f, 0.9f).gain(0.5f);
  lay(W_GRAIN).at(0.1f).hz(150.0f, 450.0f).grain(35.0f, 0.06f).env(0.2f, 0.6f, 0.5f, 2).gain(0.3f);
  lay(W_SNOISE).at(0.9f).hz(3000.0f).env(0.1f, 0.15f, 0.4f, 2).bp(2200.0f, 1600.0f, 1.5f).gain(0.3f);

  // the worm slams its body down along the lane: the head hits first (a big thud, the ground cracking) and the
  // rings follow one after the other, quicker and quicker and lighter, with the dust thrown up
  defsnd(S[SND_WORM_SLAM], "verme_schianto", -8.0f, PR_TOP, 1, 0.02f, 0.2f);
  S[SND_WORM_SLAM].duck = 0.85f;
  lay(W_SINE).env(0.002f, 0.03f, 0.45f, 2).hz(110.0f, 38.0f, 0.25f, P_OUT).gain(0.65f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.3f, 2).lp(2600.0f, 340.0f, 0.8f, 0.3f).gain(1.3f);
  lay(W_CRACK).hz(250.0f, 70.0f).env(0.005f, 0.08f, 0.4f, 2).bp(1150.0f, 700.0f, 1.0f).gain(1.6f);
  {
    const float t[4] = { 0.14f, 0.25f, 0.33f, 0.39f }, g[4] = { 0.9f, 0.75f, 0.6f, 0.45f };
    for (int k = 0; k < 4; ++k)
      lay(W_NOISE).at(t[k]).env(0.002f, 0.01f, 0.08f, 2).lp(520.0f, 300.0f, 1.2f).gain(2.2f * g[k]);
  }
  lay(W_SINE).at(0.14f).env(0.01f, 0.25f, 0.2f, 2).hz(230.0f, 170.0f).gain(0.3f);
  lay(W_CRACK).at(0.1f).hz(45.0f, 15.0f).env(0.02f, 0.35f, 0.35f, 2).bp(1400.0f, 1000.0f, 1.3f).gain(1.0f);

  // the fall into a deep crevasse of the Moon (a life is lost, or a monster pushed in): the edge crumbling, then
  // the cartoon whistle of the fall going down and down, fainter and fainter into the dark, with its echo off the
  // walls, until silence (no water at the bottom, and no air to carry the thud: the Moon's SND_SPLASH)
  defsnd(S[SND_CREVASSE], "crepaccio", -15.0f, PR_TOP, 2, 0.02f, 0.3f);
  S[SND_CREVASSE].duck = 0.8f;
  lay(W_CRACK).hz(170.0f, 70.0f).env(0.003f, 0.05f, 0.2f, 2).bp(1300.0f, 850.0f, 1.2f).gain(1.2f);
  lay(W_CRACK).at(0.03f).hz(40.0f, 10.0f).env(0.01f, 0.2f, 0.35f, 2).bp(1600.0f, 1100.0f, 1.4f).gain(1.0f);
  lay(W_SINE).at(0.08f).env(0.04f, 0.2f, 1.0f, 2).hz(1450.0f, 220.0f, 1.25f, P_IN).vib(5.5f, 0.3f, 0.1f).gain(0.6f);
  lay(W_TRI).at(0.08f).env(0.04f, 0.2f, 1.0f, 2).hz(1450.0f, 220.0f, 1.25f, P_IN).vib(5.5f, 0.3f, 0.1f).gain(0.12f);
  lay(W_SINE).at(0.24f).env(0.06f, 0.2f, 0.95f, 2).hz(1450.0f, 220.0f, 1.25f, P_IN).vib(5.5f, 0.3f, 0.1f).gain(0.22f);
  lay(W_NOISE).at(0.05f).env(0.2f, 0.25f, 0.6f, 2).bp(1400.0f, 380.0f, 2.0f, 1.0f).ccurve(P_IN).gain(0.35f);
}

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----
// The four share the sky of the title tune (bell, glass, soft pads, echo), each with its own character: wonder,
// play, mystery, the fight.

static void song_tranquillita(SongSrc& s) {
  // D major with the lydian shimmer of E over D (the G sharp), 104 BPM in half time: the grey plain, the old
  // probe, the Earth in the sky. Intro: the bell calls over the pad and the glass, timpani rolling in. A: the
  // theme on the "theremin" (the ocarina gliding between the notes, as in the old films of the first landings):
  // two short notes that leap and a long one, answered by a long note that comes down. A' (the bell, a music box
  // in thirds), B (the Earth rising: the line climbs a sixth higher, A over G, the glass in sixteenths, handclaps
  // on the backbeat), break (only the bell and the stars), A'' (theremin with the bell an octave above, ending on
  // the turnaround to A). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "tranquillita"; s.bpm = 104.0f; s.swing = 0.5f; s.loop = 4; s.key = 2; s.mode = M_MAJ; s.gain = 0.765f;
  s.chords =
    "Dmaj7 | E/D | Dmaj7 | E/D |"
    "D | E/D | Bm7 | Gmaj7 | D/F# | Em7 | Gmaj7 A | D |"
    "D | E/D | Bm7 | Gmaj7 | D/F# | Em7 | Gmaj7 A | D |"
    "Gmaj7 | A/G | F#m7 | Bm7 | Em7 | F#m7 | Gmaj7 | Asus4 A |"
    "Dmaj7 | E/D | Dmaj7 | E/D |"
    "D | E/D | Bm7 | Gmaj7 | D/F# | Em7 | Em7 F#m7 | Gmaj7 A |";
  s.lead =
    // intro: the bell
    "r:4 A4:4 D5:4 F#5:4 | G#5:8 F#5:4 E5:4 | r:4 A4:4 D5:4 A5:4 | G#5:6 F#5:2 E5:4 r:4 |"
    // A: the theremin
    "A4:2 D5:2 /A5:8 G5:2 F#5:2 | _G#5:8 F#5:4 E5:4 | D5:2 F#5:2 /B5:8 A5:2 F#5:2 | B5:6 A5:2 F#5:8 |"
    "A4:2 D5:2 /A5:8 G5:2 F#5:2 | G5:8 E5:4 B4:4 | D5:4 B4:2 D5:2 E5:6 C#5:2 | D5:12 r:4 |"
    // A': the bell
    "A4:2 D5:2 A5:6 B5:2 A5:2 F#5:2 | G#5:6 A5:2 G#5:2 F#5:2 E5:4 | D5:2 F#5:2 B5:6 C#6:2 B5:2 A5:2 |"
    "B5:4 F#5:2 A5:2 D5:8 |"
    "A4:2 D5:2 A5:6 B5:2 A5:2 F#5:2 | G5:4 B5:4 E6:4 D6:4 | B5:4 A5:2 G5:2 A5:6 E5:2 | D5:10 r:2 B4:2 C#5:2 |"
    // B: the Earth rising
    "D5:4 F#5:4 B5:8 | /C#6:6 B5:2 A5:8 | A5:6 E5:2 C#5:8 | D5:4 F#5:4 A5:4 F#5:4 |"
    "G5:4 B5:4 /D6:8 | C#6:6 B5:2 A5:4 F#5:4 | B5:6 A5:2 G5:4 F#5:4 | E5:6 D5:2 C#5:4 E5:4 |"
    // break: the bell alone
    "r:16 | r:8 B4:2 E5:2 G#5:4 | A5:8 F#5:4 C#5:4 | B4:8 G#4:4 r:4 |"
    // A'': the theremin and the bell, to the turnaround
    "A4:2 D5:2 /A5:8 G5:2 F#5:2 | _G#5:8 F#5:4 E5:4 | D5:2 F#5:2 /B5:8 A5:2 F#5:2 | B5:6 A5:2 F#5:8 |"
    "A4:2 D5:2 /A5:8 G5:2 F#5:2 | G5:8 E5:4 B4:4 | B4:4 E5:4 F#5:4 A5:4 | B5:6 A5:2 E5:4 C#5:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.42f, 0.0f, 0.3f, 0.92f, 0);
  s.tc[T_LEAD].glide = 0.1f;
  s.tl2 = tcfg(I_BELL, 0.4f, 0.1f, 0.3f, 0.95f, 0);
  s.larr = "xxxx ........ xxxxxxxx ........ xxxx ........";
  s.tc[T_HARM] = tcfg(I_BELL, 0.2f, -0.3f, 0.3f, 0.95f, 0);
  s.harm = ".... ........ tttttttt tttttttt .... uuuuuuu.";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.9f, 38);
  s.pat[0][0] = "1-----.. 5-----..";      // half time
  s.pat[0][1] = "1------- 1-------";      // two chords in the bar
  s.pat[0][2] = "1---------------";
  s.pat[0][3] = "1-----1- 5---8---";      // B: it moves more
  s.arr[0] = "..cc aaaaaaba aaaaaaba dddddddb cccc aaaaaabb";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.25f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.24f, 0.35f, 0.4f, 0.9f, 67);
  s.pat[3][0] = "0-1-2-3-4-3-2-1-";
  s.pat[3][1] = "0123 4321 0123 4321";    // sixteenths: the sky full of stars
  s.pat[3][2] = "0---1---2---3---";
  s.arr[3] = "cccc aaaaaaaa aaaaaaaa bbbbbbbb cccc bbbbbbbb";
  // kick, wooden rim, rattle (softer than a hi-hat: the calm), open hi-hat, finger cymbals (the stars), timpani (D, A,
  // G), handclaps
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.46f, 0.34f, 0.16f, 0.07f, 0.15f, 0.34f, 0.2f };
  const float dp[ND] = { 0.0f, -0.1f, 0.3f, 0.3f, -0.3f, 0.0f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 0.891f; s.tom[2] = 0.794f;
  s.drum[0][DK_KICK] = "x... .... ..x. ...."; s.drum[0][DK_SNARE] = ".... .... x... ...."; s.drum[0][DK_HAT] = "o.o. o.o. o.o. o.o.";
  s.drum[1][DK_KICK] = "x... .... ..x. ..x."; s.drum[1][DK_SNARE] = ".... .... x... x.x."; s.drum[1][DK_HAT] = "o.o. o.o. o.o. ....";
  s.drum[1][DK_TOM] = ".... .... .... 1.2.";
  s.drum[2][DK_CRASH] = "x... .... x... ....";                                          // intro
  s.drum[3][DK_CRASH] = "x... .... .... ...."; s.drum[3][DK_TOM] = ".... .... a.a. aaaa";
  s.drum[4][DK_KICK] = "x... ..x. ..x. ...."; s.drum[4][DK_SNARE] = ".... x... .... x..."; // B
  s.drum[4][DK_HAT] = "o.o. o.o. o.o. o.o."; s.drum[4][DK_CLAP] = ".... x... .... x...";
  s.drum[5][DK_CRASH] = "x... .... .... ...."; s.drum[5][DK_SNARE] = ".... .... x... ....";  // break
  s.drum[5][DK_HAT] = ".... ..o. .... ..o.";
  s.drum[6][DK_KICK] = "x... .... ..x. ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // A''
  s.drum[6][DK_CLAP] = ".... .... x... ...."; s.drum[6][DK_HAT] = "o.o. o.o. o.o. o.o."; s.drum[6][DK_OHAT] = ".... ...o .... ....";
  s.drum[7][DK_KICK] = "x... .... x.x. x..."; s.drum[7][DK_CRASH] = "x... .... .... ....";  // fill into the next part
  s.drum[7][DK_TOM] = "1... 2... 1.2. 1212";
  s.darr = "cccd aaaaaaab aaaaaaab eeeeeeeh fffh gggggggd";
  s.dly_mix = 0.3f; s.dly_fb = 0.38f;
}

static void song_crateri(SongSrc& s) {
  // G mixolydian (the F natural: cheeky), 120 BPM with a shuffle: hopping from crater to crater. Low gravity in
  // the rhythm: the melody climbs and hangs on a long note, then comes down in little hops with rests between
  // them; the bass bounces between the root and the octave; the kick lands late (on the "and") and leaves the
  // fourth beat empty, and at the end of each phrase the drums float away while three toms go "boing". The
  // chords are dub stabs on the offbeat with their echo. Intro (the bass alone, then the marimba), A (the synth
  // lead), A' (lead and marimba answer each other every two bars), B (floating: long notes gliding in thirds, the
  // glass, the snare in half time), break (toms bouncing, the marimba hopping), A'' (lead in thirds, handclaps).
  // 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "crateri"; s.bpm = 120.0f; s.swing = 0.58f; s.loop = 4; s.key = 7; s.mode = M_MIX; s.gain = 0.75f;
  s.chords =
    "G | F | C | D7 |"
    "G | G7 | F | C | G | Em | Am D | G |"
    "G | G7 | F | C | G | Em | Am D | G |"
    "C | D | Bm | Em | C | D | Em | D |"
    "G | F | C | D7 |"
    "G | G7 | F | C | G | Em | Am D | C D7 |";
  s.lead =
    // intro: the bass alone, then the marimba hops in
    "r:16 | r:16 | r:8 G4:2 r:2 C5:2 r:2 | A4:2 r:2 C5:2 r:2 D5:2 r:2 F#5:2 r:2 |"
    // A: climb, hang, hop down
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 G5:2 | F5:2 r:2 D5:2 r:2 B4:4 r:4 | F4:2 A4:2 C5:2 F5:6 ^G5:2 F5:2 | E5:2 r:2 C5:2 r:2 G4:4 r:4 |"
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 B5:2 | E6:2 r:2 B5:2 r:2 G5:4 r:2 G5:2 | A5:2 C6:2 A5:2 E5:2 F#5:2 A5:2 D6:2 C6:2 |"
    "B5:2 r:2 G5:2 r:2 /G4:4 r:4 |"
    // A': the lead calls, the marimba answers
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 G5:2 | F5:2 r:2 D5:2 r:2 B4:4 r:4 | C6:1 A5:1 F5:2 C5:2 A5:1 F5:1 C5:2 F5:2 A5:2 C6:2 |"
    "G5:2 E5:2 C5:2 E5:2 G5:2 C6:2 r:4 |"
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 B5:2 | E6:2 r:2 B5:2 r:2 G5:4 r:4 | A5:1 B5:1 C6:2 A5:2 E5:2 F#5:1 G5:1 A5:2 F#5:1 E5:1 D5:2 |"
    "G5:2 D5:2 B4:2 G4:2 r:8 |"
    // B: floating
    "E5:6 G5:2 C6:8 | _D6:8 A5:4 F#5:4 | F#5:6 B5:2 D6:8 | _E6:8 B5:4 G5:4 |"
    "E5:6 G5:2 C6:4 E6:4 | D6:6 C6:2 A5:4 F#5:4 | G5:6 B5:2 E5:8 | F#5:6 E5:2 D5:4 r:4 |"
    // break: the marimba hops over the toms
    "r:8 G5:2 r:2 D5:2 r:2 | r:8 F5:2 r:2 C5:2 r:2 | r:8 E5:2 r:2 G5:2 r:2 | A5:2 r:2 C6:2 r:2 F#5:2 r:2 D5:2 r:2 |"
    // A'': the lead in thirds, to the turnaround
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 G5:2 | F5:2 r:2 D5:2 r:2 B4:4 r:4 | F4:2 A4:2 C5:2 F5:6 ^G5:2 F5:2 | E5:2 r:2 C5:2 r:2 G4:4 r:4 |"
    "G4:2 B4:2 D5:2 G5:6 ^A5:2 B5:2 | E6:2 r:2 B5:2 r:2 G5:4 r:2 G5:2 | A5:2 C6:2 A5:2 E5:2 F#5:2 A5:2 D6:2 C6:2 |"
    "E5:2 G5:2 C6:2 G5:2 F#5:2 D5:2 C5:2 A4:2 |";
  s.tc[T_LEAD] = tcfg(I_LEAD, 0.32f, 0.0f, 0.22f, 0.85f, 0);
  s.tc[T_LEAD].glide = 0.08f;
  s.tl2 = tcfg(I_MARIMBA, 0.46f, 0.15f, 0.25f, 0.95f, 0);
  s.larr = "..xx ........ ..xx..xx ........ xxxx ........";
  s.tc[T_HARM] = tcfg(I_HARM, 0.24f, -0.3f, 0.2f, 0.85f, 0);
  s.tc[T_HARM].glide = 0.08f;
  s.harm = ".... ........ ........ tttttttt .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS, 0.17f, 0.0f, 0.0f, 0.8f, 36);
  s.pat[0][0] = "1-.. 8-.. 1-.5 ..8.";      // root, the octave up ("boing"), root, fifth, octave
  s.pat[0][1] = "1-.. 8-.. 1-.. 8-..";      // two chords in the bar
  s.pat[0][2] = "1-----.. 5-----..";        // B: floating
  s.pat[0][3] = "1... ..8. .... 5...";      // break
  s.arr[0] = "aaaa aaaaaaba aaaaaaba cccccccc dddd aaaaaabb";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.17f, 0.25f, 0.32f, 0.5f, 60);
  s.pat[1][0] = "..x. ..x. ..x. ..x.";      // dub stabs on the offbeat
  s.arr[1] = ".... aaaaaaaa aaaaaaaa ........ .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.13f, -0.25f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ ........ aaaaaaaa .... aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.26f, 0.35f, 0.35f, 0.9f, 67);
  s.pat[3][0] = "0-1-2-3-4-3-2-1-";
  s.pat[3][1] = "0-2-1-3-2-4-3-5-";
  s.arr[3] = ".... ........ ........ aaaaaaaa .... bbbbbbbb";
  // kick, dry snare drum, hi-hat, open hi-hat, cymbal, toms (the "boing"), handclaps
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CRASH, I_TOM, I_CLAP };
  const float dv[ND] = { 0.55f, 0.36f, 0.07f, 0.06f, 0.14f, 0.42f, 0.28f };
  const float dp[ND] = { 0.0f, 0.05f, 0.3f, 0.3f, -0.25f, 0.0f, -0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.335f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... ..x. ..x. ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[1][DK_KICK] = "x... ..x. .... ...."; s.drum[1][DK_SNARE] = ".... x... .... ....";   // the end of a phrase floats
  s.drum[1][DK_HAT] = "x.x. x.x. .... ...."; s.drum[1][DK_TOM] = ".... .... 1..2 ..3.";
  s.drum[2][DK_KICK] = "x... ..x. ..x. ...."; s.drum[2][DK_HAT] = "x.x. x.x. x.x. x.x.";   // intro
  s.drum[3][DK_KICK] = "x... .... ..x. ...."; s.drum[3][DK_SNARE] = ".... .... x... ....";  // B: half time
  s.drum[3][DK_HAT] = "..x. ..x. ..x. ..x."; s.drum[3][DK_OHAT] = ".... .... .... ..o.";
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_TOM] = "1..1 ..2. .2.. 3...";   // break: bouncing toms
  s.drum[4][DK_CLAP] = ".... x... .... x...";
  s.drum[5][DK_KICK] = "x... ..x. ..x. ...."; s.drum[5][DK_SNARE] = ".... x... .... x...";  // A'': with handclaps
  s.drum[5][DK_CLAP] = ".... x... .... x..."; s.drum[5][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[5][DK_OHAT] = ".... ...o .... ...o";
  s.drum[6][DK_KICK] = "x... ..x. ..x. ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..x. x.x. x.x. x.x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... ..x. x.x. x..."; s.drum[7][DK_SNARE] = ".... x... x.x. xxxx";  // fill
  s.drum[7][DK_TOM] = ".... .... .2.. .3..";
  s.darr = "ccch gaaaaaab gaaaaaab dddddddh eeeh gffffffh";
  s.dly_mix = 0.24f; s.dly_fb = 0.32f;
}

static void song_lato_nascosto(SongSrc& s) {
  // E minor in the dark, 108 BPM in half time: the far side, black sky, crystals that glow. A drone on E and B
  // hums under everything (under F major it turns lydian, the crystals' colour); seventh chords ring on the
  // bell, the glass glitters above, a rattle and the finger cymbals tick like drops in a cave, the big gong
  // opens the parts. Intro (E minor and F major, back and forth), A (a soft square lead, low: a voice in the
  // dark, the semitone sighs C-B and F-E), A' (the theme with a choir an octave below), B (the choir sings in
  // two parts over F-Em-F-Em, deeper down), break (the crystals alone), A'' (lead with the choir in thirds; the
  // B7 at the end leads back to A). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "lato_nascosto"; s.bpm = 108.0f; s.swing = 0.5f; s.loop = 4; s.key = 4; s.mode = M_MIN; s.gain = 0.71f;
  s.chords =
    "Em7 | Fmaj7 | Em7 | Fmaj7 |"
    "Em7 | Cmaj7 | Am7 | Bm7 | Em7 | Cmaj7 | Am7 | B7sus4 B7 |"
    "Em7 | Cmaj7 | Am7 | Bm7 | Em7 | Cmaj7 | Am7 | B7sus4 B7 |"
    "Fmaj7 | Em7 | Fmaj7 | Em7 | Dm7 | Am7 | Fmaj7 | B7 |"
    "Em7 | Fmaj7 | Em7 | Fmaj7 |"
    "Em7 | Cmaj7 | Am7 | Bm7 | Em7 | Cmaj7 | Am7 | B7sus4 B7 |";
  s.lead =
    // intro: the crystals, then the lead comes out of the dark
    "r:16 | r:16 | r:8 B4:4 E5:4 | F5:6 E5:2 C5:4 B4:4 |"
    // A
    "E5:4 B4:2 E5:2 G5:6 F#5:2 | E5:8 r:2 B4:2 C5:2 D5:2 | E5:6 C5:2 A4:4 G4:4 | F#4:8 r:4 B4:2 D5:2 |"
    "E5:4 B4:2 E5:2 G5:6 A5:2 | B5:8 r:2 G5:2 A5:2 B5:2 | C6:6 B5:2 A5:4 E5:4 | E5:4 F#5:4 D#5:8 |"
    // A': with the choir below
    "E5:4 B4:2 E5:2 G5:4 B5:4 | ~B5:8 G5:2 E5:2 C5:2 E5:2 | E5:6 C5:2 A4:4 C5:4 | D5:8 F#5:4 A5:4 |"
    "G5:4 E5:2 G5:2 B5:6 A5:2 | G5:8 r:2 E5:2 F#5:2 G5:2 | A5:6 G5:2 E5:4 C5:4 | B4:4 E5:4 D#5:6 B4:2 |"
    // B: the choir in two parts
    "A4:12 C5:4 | B4:16 | C5:6 D5:2 E5:8 | D5:8 B4:8 | F5:8 D5:4 C5:4 | E5:12 C5:4 | A4:8 C5:4 E5:4 | D#5:8 B4:4 F#4:4 |"
    // break: the crystals alone, then the lead again
    "r:16 | r:16 | r:8 B4:4 E5:4 | F5:6 E5:2 C5:4 B4:4 |"
    // A'': with the choir in thirds
    "E5:4 B4:2 E5:2 G5:6 F#5:2 | E5:8 r:2 B4:2 C5:2 D5:2 | E5:6 C5:2 A4:4 G4:4 | F#4:8 r:4 B4:2 D5:2 |"
    "E5:4 B4:2 E5:2 G5:6 A5:2 | B5:8 r:2 G5:2 A5:2 B5:2 | C6:6 B5:2 A5:4 E5:4 | E5:4 F#5:4 D#5:8 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.3f, 0.0f, 0.3f, 0.9f, 0);
  s.tc[T_LEAD].glide = 0.12f;
  s.tl2 = tcfg(I_CHOIR, 0.4f, 0.05f, 0.3f, 0.95f, 0);
  s.larr = ".... ........ ........ xxxxxxxx .... ........";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.24f, -0.3f, 0.3f, 0.95f, 0);
  s.harm = ".... ........ oooooooo tttttttt .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.32f, 0.0f, 0.0f, 0.9f, 40);
  s.pat[0][0] = "1------- ..1-5-..";
  s.pat[0][1] = "1------- 1-------";      // two chords in the bar
  s.pat[0][2] = "1---------------";
  s.arr[0] = "..cc aaaaaaab aaaaaaab cccccccc cccc aaaaaaab";
  s.tc[T_CHORD] = tcfg(I_BELL, 0.13f, 0.2f, 0.35f, 0.95f, 64);   // crystal chords
  s.pat[1][0] = "x---------------";
  s.pat[1][1] = "x------- x-------";
  s.arr[1] = "aaaa aaaaaaab aaaaaaab aaaaaaaa aaaa aaaaaaab";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.12f, -0.15f, 0.1f, 1.0f, 52);  // the hum of the dark: E and B
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.18f, 0.35f, 0.45f, 0.85f, 72);  // the glitter, high up
  s.pat[3][0] = "0-2-4-2-1-3-5-3-";
  s.pat[3][1] = "0246 4202 1357 5313";
  s.pat[3][2] = "6---4---5---3---";
  s.arr[3] = "cccc aaaaaaaa aaaaaaaa bbbbbbbb cccc bbbbbbbb";
  // kick, wooden rim, rattle, rain stick (a glitter that swells), big gong, finger cymbals (pitched by the three
  // tom tones: the drops), handclaps
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_ZILLS, I_CLAP };
  const float dv[ND] = { 0.46f, 0.3f, 0.2f, 0.2f, 0.26f, 0.12f, 0.18f };
  const float dp[ND] = { 0.0f, -0.1f, 0.3f, -0.3f, 0.0f, 0.25f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.0f; s.tom[1] = 0.749f; s.tom[2] = 0.891f;
  s.drum[0][DK_KICK] = "x... ..x. ..x. ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // A
  s.drum[0][DK_HAT] = "x.o. x.oo x.o. x.oo"; s.drum[0][DK_TOM] = ".... .... .... ..1.";
  s.drum[1][DK_KICK] = "x... ..x. ..x. ...."; s.drum[1][DK_SNARE] = ".... .... x... ..o.";  // end of a phrase: glitter
  s.drum[1][DK_HAT] = "x.o. x.oo x.o. x..."; s.drum[1][DK_OHAT] = "x... .... .... ....";
  s.drum[1][DK_TOM] = ".... .... ..2. 3...";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "1... ..2. .... 3...";   // intro
  s.drum[2][DK_OHAT] = ".... .... x... ....";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B
  s.drum[3][DK_CLAP] = ".... .... x... ...."; s.drum[3][DK_HAT] = "x.o. x.o. x.o. x.o.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_TOM] = "1... 2... 3... 2...";   // break
  s.drum[4][DK_OHAT] = "x... .... .... ....";
  s.drum[5][DK_KICK] = "x... ..x. ..x. ...."; s.drum[5][DK_SNARE] = ".... .... x... ....";  // A''
  s.drum[5][DK_CLAP] = ".... .... x... ...."; s.drum[5][DK_HAT] = "x.o. x.oo x.o. x.oo"; s.drum[5][DK_TOM] = ".... .... .... ..1.";
  s.drum[6][DK_KICK] = "x... ..x. ..x. ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // a part begins
  s.drum[6][DK_HAT] = "..o. x.oo x.o. x.oo"; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... ..x. x... x.x."; s.drum[7][DK_SNARE] = ".... .... x.o. x.xx";  // fill
  s.drum[7][DK_TOM] = "1.2. 3.2. .... ....";
  s.darr = "ceeh gaaaaaab gaaaaaab gddddddh eeeh gffffffh";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_tana(SongSrc& s) {
  // C minor with the phrygian D flat (the menace of what is under the ground), 144 BPM: the worm's den.
  // Intro: its heartbeat (timpani and a galloping bass on C), the choir rising, a snare roll. A: the riff of the
  // synth lead on the 3+3+2 of the tresillo, a semitone higher on D flat; A' (in fifths, like a power chord, the
  // dry stabs off the beat), B (it builds: the lead goes high in long notes, the choir, the arpeggio in threes
  // against the fours, open hi-hats on the offbeat, down to G7), break (drums and timpani, the gallop: the worm
  // under the ground), A'' (the riff in octaves, everything together). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "tana"; s.bpm = 144.0f; s.swing = 0.5f; s.loop = 4; s.key = 0; s.mode = M_MIN; s.gain = 0.75f;
  s.chords =
    "Cm | Cm | Db | G |"
    "Cm | Db | Cm | Bb | Cm | Db | Ab | G |"
    "Cm | Db | Cm | Bb | Cm | Db | Ab | G |"
    "Ab | Bb | Cm | Cm | Ab | Bb | G | G7 |"
    "Cm | Cm | Db | G |"
    "Cm | Db | Cm | Bb | Cm | Db | Ab | G |";
  s.lead =
    // intro: the heartbeat
    "r:16 | r:16 | r:16 | r:8 G4:2 Ab4:2 B4:2 D5:2 |"
    // A: the riff
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Eb5:3 Db5:3 Ab4:2 | !G4:3 C5:3 Eb5:2 G5:4 F5:2 Eb5:2 |"
    "D5:6 Bb4:2 F5:6 D5:2 |"
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Ab5:4 G5:2 F5:2 | !Eb5:3 C5:3 Ab4:2 C5:3 Eb5:3 Ab5:2 |"
    "G5:4 F5:2 D5:2 B4:4 G4:4 |"
    // A': in fifths, climbing at the end
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Eb5:3 Db5:3 Ab4:2 | !G4:3 C5:3 Eb5:2 G5:4 F5:2 Eb5:2 |"
    "D5:6 Bb4:2 F5:6 D5:2 |"
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Ab5:4 G5:2 F5:2 | !C6:3 Ab5:3 Eb5:2 Ab5:3 C6:3 Eb6:2 |"
    "D6:4 C6:2 B5:2 G5:4 D5:4 |"
    // B: it builds
    "Eb5:4 Ab5:4 C6:8 | D6:6 C6:2 Bb5:4 F5:4 | !Eb6:8 D6:4 C6:4 | G5:8 r:4 G5:2 Ab5:2 |"
    "C6:6 Bb5:2 Ab5:4 Eb5:4 | F5:4 Bb5:4 D6:8 | D6:6 C6:2 B5:4 G5:4 | F5:4 D5:4 B4:4 G4:4 |"
    // break: the worm under the ground
    "r:16 | r:16 | r:16 | r:8 G4:2 Ab4:2 B4:2 D5:2 |"
    // A'': in octaves
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Eb5:3 Db5:3 Ab4:2 | !G4:3 C5:3 Eb5:2 G5:4 F5:2 Eb5:2 |"
    "D5:6 Bb4:2 F5:6 D5:2 |"
    "!G4:3 C5:3 Eb5:2 D5:3 C5:3 G4:2 | !Ab4:3 Db5:3 F5:2 Ab5:4 G5:2 F5:2 | !Eb5:3 C5:3 Ab4:2 C5:3 Eb5:3 Ab5:2 |"
    "G5:4 F5:2 D5:2 B4:4 G4:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.5f, 0.0f, 0.18f, 0.85f, 0);
  s.tc[T_HARM] = tcfg(I_LEAD_BOSS, 0.26f, -0.25f, 0.15f, 0.85f, 0);
  s.harm = ".... ........ ffffffff tttttttt .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.36f, 0.0f, 0.0f, 0.8f, 36);
  s.pat[0][0] = "1.1. 8.1. 1.1. 8.1.";      // eighths, with the octave
  s.pat[0][1] = "1.11 1.11 1.11 1.11";      // the gallop: the worm's heartbeat
  s.pat[0][2] = "1.1. 1.1. 1.1. 5.8.";
  s.pat[0][3] = "1.1. 3.3. 5.5. 7.7.";      // up the G7
  s.arr[0] = "bbbb aaaaaaaa aaaaaaaa cccccccd bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.16f, 0.25f, 0.12f, 0.5f, 55);
  s.pat[1][0] = "x..x ..x. x..x ..x.";      // dry, off the beat
  s.pat[1][1] = "x... x... x... x...";
  s.arr[1] = ".... ........ aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.12f, -0.2f, 0.2f, 1.0f, 55);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "..aa ........ ........ aaaaaaaa ..aa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_ARP, 0.2f, 0.3f, 0.25f, 0.6f, 60);
  s.pat[3][0] = "0120 1201 2012 0120";      // in threes against the fours
  s.arr[3] = ".... ........ ........ aaaaaaaa .... aaaaaaaa";
  // kick, snare drum, hi-hat, open hi-hat, cymbal, timpani (C, G, D flat), handclaps
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.48f, 0.38f, 0.07f, 0.07f, 0.17f, 0.36f, 0.25f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, -0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.059f; s.tom[1] = 0.794f; s.tom[2] = 1.122f;
  s.drum[0][DK_KICK] = "x... ..x. x... ..x."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[1][DK_KICK] = "x... ..x. x.x. x..."; s.drum[1][DK_SNARE] = ".... x... ..x. x.xx";  // end of a phrase
  s.drum[1][DK_HAT] = "x.x. x.x. x.x. ...."; s.drum[1][DK_TOM] = ".... .... .... 1.2.";
  s.drum[2][DK_KICK] = "x... .... x... ...."; s.drum[2][DK_TOM] = "1... ..1. 1... ..1.";   // intro: the heartbeat
  s.drum[3][DK_KICK] = "x.x. ..x. x.x. ..x."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B
  s.drum[3][DK_CLAP] = ".... x... .... x..."; s.drum[3][DK_HAT] = "x... x... x... x..."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[4][DK_TOM] = "1.1. 2.2. 1.1. 3.3.";   // break
  s.drum[4][DK_CLAP] = ".... x... .... x...";
  s.drum[5][DK_KICK] = "x... ..x. x... ..x."; s.drum[5][DK_SNARE] = ".... x... .... x...";  // A''
  s.drum[5][DK_CLAP] = ".... x... .... x..."; s.drum[5][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[5][DK_OHAT] = ".... ...o .... ...o";
  s.drum[6][DK_KICK] = "x... ..x. x... ..x."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..x. x.x. x.x. x.x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... x... x.x. xxxx"; s.drum[7][DK_SNARE] = "rrrr rrrr RRRR RRRR";  // the roll that builds
  s.darr = "ccch gaaaaaab gaaaaaab gddddddh eeeh gffffffh";
  s.dly_mix = 0.16f; s.dly_fb = 0.25f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "pulce_salto",         0xBD2C6405u, 0.9023539f,   0 },
  { "pulce_balzo",         0x1C83EB92u, 0.8690834f,   0 },
  { "talpa_scava",         0x83C785E5u, 0.3433807f,   0 },
  { "talpa_esce",          0x0F9EB066u, 1.595522f,    0 },
  { "sputo",               0x7A1E90A6u, 1.091291f,    0 },
  { "sasso_a_terra",       0x6D15F047u, 1.570329f,    0 },
  { "golem_pestone",       0x8EC1F9C3u, 1.743649f,    0 },
  { "onda_urto",           0xB62D654Du, 1.33197f,     0 },
  { "masso",               0x9F29B626u, 1.075524f,    0 },
  { "verme_brontolio",     0xC6624749u, 1.365193f,    0 },
  { "verme_esce",          0x33654716u, 2.231789f,    0 },
  { "verme_si_tuffa",      0x5B07BA7Fu, 0.9806048f,   0 },
  { "verme_ruggito",       0x604FCC03u, 1.590497f,    0 },
  { "verme_schianto",      0x01780C02u, 1.444671f,    0 },
  { "crepaccio",           0x0EBA1D2Eu, 0.8985452f,   0 },
};

void sounds_luna(SoundFile& f) {
  f.name = "sounds/luna.cpp";
  define_sounds(f.snd);
  f.song[MUS_TRANQUILLITA] = song_tranquillita;
  f.song[MUS_CRATERI] = song_crateri;
  f.song[MUS_LATO_NASCOSTO] = song_lato_nascosto;
  f.song[MUS_TANA] = song_tana;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

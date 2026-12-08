// Mercury (0.10): the sounds of the sun that burns, of its monsters (sun lizards, crystals, sparks, iron golems), of the
// mini-bosses and of the winged messenger, and Lesto's; the tunes of its maps (Le Rupi, Il Terminatore, Le Cavita') and
// of the basin of Caloris. The ids are in audio.h (block of Mercury), the instruments in audio_int.h. The fall into a
// crack of Mercury plays the Moon's SND_CREVASSE; whoever burns in the sun sizzles with Venus's SND_SIZZLE.
#include "engine/audio_int.h"
#include <string.h>

// Mercury is a scorched rock next to the sun, with no air to soften anything: hard light, glass and metal. Its sounds
// are bright and clean-edged: the sun is a light that swells and a hum of heat, its crystals sing like glass and shoot
// light, its sparks crackle, its iron golems clank and boom, the winged messenger screams like polished steel and its
// feathers are blades; Lesto is quicksilver, liquid and silvery (drops that plip with a metallic shine). The frequent
// ones (the patter of the lizards, the bounces of the sparks, the steps of the golems, the hum of the flare) are soft,
// short or smooth and a little different every time (grains, jitter), made to repeat without tiring; the coming of the
// sun, the beams, the fists and the messenger are loud. Each one has its body above 200 Hz, where the little speaker
// plays, its weight below for the TV, and stays clear of the shrill band above 6 kHz.
static void define_sounds(SDef* S) {
  // the sun is coming (the 3 s of the warning, with "ARRIVA IL SOLE!"): a light that rises. A bright chord swells up
  // from nothing (D major: the drone first, then the octave, the third and the fifth, opening up like the black sky
  // turning white), the air starts to quiver with the heat (a shimmer that climbs), glints of light flicker more and
  // more, and at 2.85 s, as the flare comes, the flash: a high bell, a burst of white light and the hot blast of air
  defsnd(S[SND_SUN_RISE], "sole_arriva", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_SUN_RISE].duck = 0.8f;
  lay(W_SAW).env(2.6f, 0.25f, 0.6f, 2).hz(73.42f).lp(180.0f, 900.0f, 1.0f, 2.8f).ccurve(P_IN).vib(4.0f, 0.08f).gain(0.6f);
  lay(W_SAW).at(0.2f).env(2.4f, 0.25f, 0.6f, 2).hz(110.0f, 110.6f).lp(220.0f, 1300.0f, 1.0f, 2.6f).ccurve(P_IN).gain(0.4f);
  lay(W_TRI).at(0.5f).env(2.1f, 0.25f, 0.7f, 2).hz(293.66f).vib(5.0f, 0.1f, 1.0f).gain(0.3f);
  lay(W_TRI).at(0.9f).env(1.7f, 0.25f, 0.7f, 2).hz(369.99f).vib(5.3f, 0.1f, 1.0f).gain(0.25f);
  lay(W_FM).at(1.3f).env(1.3f, 0.25f, 0.7f, 2).hz(440.0f).fm(2.0f, 0.2f, 1.4f).gain(0.18f);
  lay(W_SNOISE).hz(2500.0f).env(2.6f, 0.2f, 0.6f, 2).bp(500.0f, 2200.0f, 1.4f, 2.8f).ccurve(P_IN).gain(0.7f);
  lay(W_GRAIN).at(0.6f).hz(1400.0f, 3800.0f).grain(18.0f, 0.03f).env(2.1f, 0.2f, 0.6f, 1).gain(0.3f);
  lay(W_FM).at(2.85f).env(0.004f, 0.0f, 1.0f, 2).hz(1174.66f).fm(3.5f, 1.1f, 0.1f).gain(0.3f);
  lay(W_SNOISE).at(2.85f).hz(6000.0f).env(0.01f, 0.05f, 0.8f, 2).bp(2800.0f, 1600.0f, 0.8f, 0.8f).gain(0.6f);
  lay(W_NOISE).at(2.85f).env(0.01f, 0.06f, 0.7f, 2).lp(2000.0f, 350.0f, 0.8f, 0.6f).ccurve(P_OUT).gain(1.0f);

  // the flare (asked every half a second while it lasts: one voice that stays on, SF_LOOP, and lets go 0.6 s after the
  // last request). First the hot blast as the light hits (a soft "whumf" of air and a bright chime fading), then the
  // heat for as long as it burns: the air quivering (two soft rushes that come and go slowly, nothing shrill), a low
  // warm hum under them that wavers (a fifth a hair out of tune, beating gently), a faint high tone of the glare and
  // now and then the tick of the scorched rock. Quiet and slow: whoever is out in the sun hears it for 8 s and more
  defsnd(S[SND_SUN_BURN], "sole_vampata", -16.0f, PR_MID, 1, 0.02f, 0.0f);
  S[SND_SUN_BURN].flags = SF_LOOP; S[SND_SUN_BURN].keep = 0.6f;
  lay(W_NOISE).opt(LF_ONESHOT).env(0.02f, 0.06f, 0.5f, 2).lp(2400.0f, 300.0f, 0.8f, 0.45f).gain(1.0f);
  lay(W_FM).opt(LF_ONESHOT).env(0.004f, 0.0f, 0.8f, 2).hz(587.33f).fm(3.5f, 1.0f, 0.1f).gain(0.2f);
  lay(W_SNOISE).hz(1600.0f).vib(0.45f, 5.0f).env(0.6f, 0.0f, 0.3f, 2).sus(0.6f, 0.6f).bp(950.0f, 950.0f, 1.2f).gain(0.45f);
  lay(W_SNOISE).hz(900.0f).vib(0.31f, 4.5f).env(0.7f, 0.0f, 0.3f, 2).sus(0.6f, 0.6f).bp(520.0f, 520.0f, 1.5f).gain(0.4f);
  lay(W_SAW).env(0.6f, 0.0f, 0.3f, 2).sus(0.5f, 0.6f).hz(110.0f).lp(450.0f, 450.0f, 0.9f).vib(0.37f, 0.25f).gain(0.3f);
  lay(W_SAW).env(0.7f, 0.0f, 0.3f, 2).sus(0.5f, 0.6f).hz(165.4f).lp(500.0f, 500.0f, 0.9f).vib(0.53f, 0.25f).gain(0.22f);
  lay(W_TRI).env(0.9f, 0.0f, 0.3f, 2).sus(0.5f, 0.6f).hz(440.5f).vib(0.29f, 0.3f).gain(0.08f);
  lay(W_CRACK).hz(4.0f).env(0.5f, 0.0f, 0.3f, 2).sus(1.0f, 0.4f).bp(1500.0f, 1500.0f, 1.3f).gain(0.4f);

  // the lizard's tongue lashes along its lane (after the 0.5 s of its mark): it shoots out with a wet "thwip" (a
  // whistle that leaps up, the air it cuts), snaps like a whip at the end, splats on whoever it catches and reels back
  // in with a sticky slurp (a gurgle that drops) while it pulls them
  defsnd(S[SND_LIZARD_TONGUE], "lucertola_lingua", -14.0f, PR_MID, 2, 0.05f, 0.08f);
  lay(W_SINE).env(0.002f, 0.0f, 0.06f, 2).hz(380.0f, 1700.0f, 0.05f, P_OUT).gain(0.5f);
  lay(W_NOISE).env(0.004f, 0.0f, 0.05f, 2).bp(1200.0f, 3200.0f, 2.0f, 0.05f).gain(0.6f);
  lay(W_CRACK).at(0.05f).hz(700.0f, 200.0f).env(0.001f, 0.005f, 0.03f, 2).bp(2600.0f, 2200.0f, 1.4f).gain(1.4f);
  lay(W_NOISE).at(0.05f).env(0.002f, 0.01f, 0.07f, 2).lp(2600.0f, 500.0f, 0.8f, 0.07f).gain(0.9f);
  lay(W_SINE).at(0.05f).env(0.002f, 0.01f, 0.06f, 2).hz(260.0f, 120.0f, 0.05f, P_OUT).gain(0.45f);
  lay(W_SINE).at(0.08f).env(0.01f, 0.06f, 0.12f, 2).hz(950.0f, 260.0f, 0.18f, P_IN).gain(0.4f);
  lay(W_SAW).at(0.08f).env(0.01f, 0.07f, 0.1f, 2).hz(170.0f, 120.0f, 0.18f).bp(850.0f, 480.0f, 3.0f).vib(24.0f, 1.2f).gain(0.4f);
  lay(W_SNOISE).at(0.08f).hz(3200.0f).env(0.02f, 0.05f, 0.1f, 2).bp(1500.0f, 800.0f, 2.0f).gain(0.45f);

  // a dart of the lizard's run (it repeats every few frames while it scurries, so the voices join into its patter):
  // little claws ticking on the rock, quick and light ("tk-tk-tk-tk", never quite in step: a few random ones too), a
  // whisper of dust kicked up. Soft and short
  defsnd(S[SND_LIZARD_RUN], "lucertola_corsa", -19.0f, PR_LOW, 2, 0.08f, 0.2f);
  {
    const float t[4] = { 0.0f, 0.043f, 0.095f, 0.135f }, c[4] = { 2300.0f, 2700.0f, 2100.0f, 2500.0f }, g[4] = { 0.9f, 0.6f, 0.8f, 0.5f };
    for (int k = 0; k < 4; ++k) lay(W_NOISE).at(t[k]).env(0.001f, 0.0f, 0.014f, 2).bp(c[k], c[k], 3.0f).gain(g[k]);
  }
  lay(W_SINE).env(0.001f, 0.0f, 0.02f, 2).hz(1350.0f, 950.0f, 0.02f).gain(0.25f);
  lay(W_GRAIN).hz(1600.0f, 3000.0f).grain(30.0f, 0.004f).env(0.005f, 0.12f, 0.05f, 2).gain(0.3f);
  lay(W_SNOISE).hz(4000.0f).env(0.03f, 0.06f, 0.08f, 2).bp(1700.0f, 1400.0f, 1.2f).gain(0.3f);
  lay(W_SINE).at(0.095f).env(0.001f, 0.0f, 0.03f, 2).hz(300.0f, 180.0f, 0.03f).gain(0.25f);

  // the crystal charges its beam (the 0.8 s of its marked lane, 0.5 s in the flare): a glass that starts to sing and
  // climbs (a wet finger round the rim, ever higher and brighter, with its fifth over it), the energy gathering in a
  // resonant whoosh, a ticking that speeds up and sparkles that thicken; it stops dead as the beam goes
  defsnd(S[SND_CRYSTAL_CHARGE], "cristallo_carica", -16.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_FM).env(0.5f, 0.25f, 0.06f, 2).hz(520.0f, 1040.0f, 0.75f, P_IN).fm(2.0f, 0.2f, 1.4f).vib(7.0f, 0.15f).gain(0.5f);
  lay(W_SINE).at(0.1f).env(0.45f, 0.2f, 0.06f, 2).hz(780.0f, 1560.0f, 0.65f, P_IN).vib(7.0f, 0.15f).gain(0.22f);
  lay(W_TRI).env(0.5f, 0.25f, 0.06f, 2).hz(260.0f, 520.0f, 0.75f, P_IN).gain(0.3f);
  lay(W_NOISE).env(0.55f, 0.2f, 0.06f, 2).bp(700.0f, 2400.0f, 4.0f, 0.75f).ccurve(P_IN).gain(0.45f);
  lay(W_PULSE).width(0.1f).env(0.4f, 0.35f, 0.06f, 2).hz(9.0f, 30.0f, 0.75f, P_IN).bp(2200.0f, 3000.0f, 3.0f).gain(0.6f);
  lay(W_GRAIN).at(0.15f).hz(1800.0f, 4200.0f).grain(45.0f, 0.02f).env(0.45f, 0.15f, 0.08f, 1).gain(0.22f);

  // the beam, for an instant along the lane: a blinding crack of light ("ZZAANG"), a crystalline ring that falls, the
  // electric hiss and crackle of the ray, a dull thump and the shards of light glittering in the air after it
  defsnd(S[SND_CRYSTAL_BEAM], "cristallo_raggio", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_FM).env(0.001f, 0.03f, 0.26f, 2).hz(1320.0f, 520.0f, 0.25f, P_OUT).fm(1.41f, 1.8f, 0.3f).gain(0.45f);
  lay(W_SAW).env(0.001f, 0.05f, 0.18f, 2).hz(880.0f, 220.0f, 0.2f, P_OUT).bp(2200.0f, 900.0f, 2.0f, 0.2f).gain(0.7f);
  lay(W_SINE).env(0.001f, 0.02f, 0.16f, 2).hz(240.0f, 90.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.001f, 0.03f, 0.2f, 2).bp(2800.0f, 1300.0f, 1.5f, 0.2f).gain(0.5f);
  lay(W_CRACK).env(0.001f, 0.06f, 0.18f, 2).hz(1100.0f, 250.0f).bp(2800.0f, 2400.0f, 1.4f).gain(1.1f);
  lay(W_GRAIN).at(0.04f).hz(2400.0f, 4800.0f).grain(110.0f, 0.012f).env(0.01f, 0.08f, 0.25f, 2).gain(0.22f);
  lay(W_SINE).env(0.001f, 0.0f, 0.45f, 2).hz(1318.5f).gain(0.12f);

  // a spark bounces off a wall (all the time, in a swarm): a tiny electric "tik-zip", the little ping of the ball
  // and a crackle of current. Short and soft, never the same twice
  defsnd(S[SND_SPARK_BOUNCE], "scintilla_rimbalzo", -18.0f, PR_LOW, 3, 0.1f, 0.06f);
  lay(W_SINE).env(0.001f, 0.0f, 0.05f, 3).hz(1900.0f, 1250.0f, 0.04f, P_OUT).gain(0.45f);
  lay(W_CRACK).env(0.001f, 0.01f, 0.05f, 2).hz(500.0f, 100.0f).bp(3000.0f, 2400.0f, 1.5f).gain(0.9f);
  lay(W_PULSE).width(0.2f).env(0.001f, 0.0f, 0.035f, 2).hz(124.0f).lp(1600.0f, 900.0f, 0.8f).gain(0.25f);
  lay(W_NOISE).env(0.001f, 0.0f, 0.01f, 2).bp(2400.0f, 2400.0f, 2.0f).gain(0.45f);

  // a spark touches a hero: the shock ("BZZT!"), a buzz of current with its harmonics, the crackle and the snap of the
  // discharge and a jolt that drops
  defsnd(S[SND_SPARK_ZAP], "scintilla_scossa", -14.0f, PR_MID, 2, 0.06f, 0.1f);
  lay(W_PULSE).width(0.3f).env(0.001f, 0.1f, 0.06f, 2).hz(110.0f, 96.0f).bp(1300.0f, 1000.0f, 1.2f).gain(0.9f);
  lay(W_SAW).env(0.001f, 0.08f, 0.06f, 2).hz(220.0f, 190.0f).bp(2600.0f, 2000.0f, 2.0f).gain(0.4f);
  lay(W_CRACK).env(0.001f, 0.1f, 0.08f, 2).hz(1000.0f, 300.0f).bp(3000.0f, 2400.0f, 1.3f).gain(1.2f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.05f, 2).bp(2200.0f, 1300.0f, 1.0f).gain(0.5f);
  lay(W_SINE).env(0.001f, 0.01f, 0.1f, 2).hz(640.0f, 200.0f, 0.1f, P_OUT).gain(0.35f);

  // the iron golem's rocket fist goes (along its marked lane, out to its end in up to 0.8 s): the clamp lets go with a
  // heavy metal "KA-CHUNK", the rocket ignites with a boom and roars off, its jet crackling and its whine climbing
  defsnd(S[SND_FIST_LAUNCH], "pugno_lancio", -12.0f, PR_HIGH, 2, 0.04f, 0.12f);
  lay(W_FM).env(0.001f, 0.0f, 0.2f, 2).hz(330.0f).fm(1.41f, 3.0f, 0.3f).gain(0.45f);
  lay(W_CRACK).env(0.002f, 0.02f, 0.12f, 2).hz(500.0f, 100.0f).bp(1700.0f, 1000.0f, 1.2f).gain(1.2f);
  lay(W_SINE).env(0.001f, 0.02f, 0.22f, 2).hz(170.0f, 50.0f, 0.15f, P_OUT).gain(0.8f);
  lay(W_NOISE).at(0.03f).env(0.02f, 0.12f, 0.4f, 2).bp(500.0f, 2000.0f, 1.4f, 0.15f).ccurve(P_OUT).gain(1.2f);
  lay(W_NOISE).at(0.03f).env(0.03f, 0.3f, 0.35f, 2).lp(900.0f, 600.0f, 0.8f).gain(0.9f);
  lay(W_CRACK).at(0.04f).env(0.03f, 0.35f, 0.3f, 2).hz(70.0f, 35.0f).bp(2200.0f, 1700.0f, 1.4f).gain(0.9f);
  lay(W_SAW).at(0.04f).env(0.04f, 0.32f, 0.3f, 2).hz(95.0f, 150.0f, 0.5f, P_OUT).lp(650.0f, 900.0f, 1.0f).vib(13.0f, 0.4f).gain(0.3f);
  lay(W_TRI).at(0.06f).env(0.05f, 0.3f, 0.3f, 2).hz(620.0f, 1150.0f, 0.5f, P_OUT).gain(0.12f);

  // the fist comes back along its lane and docks on the golem's arm: the last rush of its jet, a heavy "CLANG" of
  // iron on iron with its ring, the thud, the clamp locking ("k-chk") and the jets dying in a hiss
  defsnd(S[SND_FIST_RETURN], "pugno_ritorno", -12.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.05f, 0.0f, 0.05f, 2).bp(2000.0f, 700.0f, 1.4f, 0.08f).gain(0.6f);
  lay(W_FM).at(0.07f).env(0.001f, 0.0f, 0.32f, 2).hz(420.0f).fm(1.41f, 4.0f, 0.4f).gain(0.45f);
  lay(W_FM).at(0.07f).env(0.001f, 0.0f, 0.2f, 2).hz(1130.0f).fm(2.76f, 2.0f, 0.2f).gain(0.18f);
  lay(W_SINE).at(0.07f).env(0.001f, 0.01f, 0.16f, 2).hz(150.0f, 60.0f, 0.1f, P_OUT).gain(0.7f);
  lay(W_CRACK).at(0.07f).env(0.001f, 0.02f, 0.1f, 2).hz(320.0f, 80.0f).bp(1800.0f, 1300.0f, 1.2f).gain(1.2f);
  lay(W_NOISE).at(0.19f).env(0.001f, 0.0f, 0.03f, 2).bp(2400.0f, 2400.0f, 2.2f).gain(0.6f);
  lay(W_NOISE).at(0.235f).env(0.001f, 0.0f, 0.025f, 2).bp(1800.0f, 1800.0f, 2.2f).gain(0.5f);
  lay(W_SNOISE).at(0.1f).hz(5000.0f).env(0.01f, 0.06f, 0.22f, 2).bp(2400.0f, 1500.0f, 1.0f).gain(0.25f);

  // the iron golem's heavy step (every 0.6 s while it walks, and where the glowing golem stamps): a deep "DOOM" of a
  // ton of iron on the rock, the dull ring of its hollow body, the grit crunching and a few pebbles jumping. Low and
  // round, never a clatter: it comes back all the time
  defsnd(S[SND_IRON_STEP], "golem_ferro_passo", -15.0f, PR_LOW, 2, 0.06f, 0.15f);
  lay(W_SINE).env(0.002f, 0.02f, 0.22f, 2).hz(110.0f, 45.0f, 0.12f, P_OUT).gain(0.65f);
  lay(W_SINE).env(0.002f, 0.0f, 0.11f, 2).hz(280.0f, 170.0f, 0.06f, P_OUT).gain(0.55f);
  lay(W_SINE).env(0.001f, 0.0f, 0.05f, 3).hz(470.0f, 330.0f, 0.03f, P_OUT).gain(0.3f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.1f, 2).lp(1600.0f, 350.0f, 0.8f, 0.08f).gain(0.8f);
  lay(W_FM).env(0.001f, 0.0f, 0.2f, 2).hz(330.0f).fm(1.41f, 2.0f, 0.3f).gain(0.2f);
  lay(W_CRACK).env(0.002f, 0.02f, 0.1f, 2).hz(160.0f, 60.0f).bp(1200.0f, 900.0f, 1.2f).gain(0.8f);
  lay(W_GRAIN).at(0.02f).hz(400.0f, 1000.0f).grain(60.0f, 0.01f).env(0.005f, 0.03f, 0.1f, 2).gain(0.18f);

  // the glowing golem catches fire inside and its iron starts to run (then a pool of molten iron wherever it stamps,
  // for 4 s): a furnace roaring up ("vrrooOOM"), a heavy thick pour ("GLORP") and a bubble bursting, then the hiss and
  // the crackle of the white-hot metal on the rock
  defsnd(S[SND_MOLTEN], "ferro_fuso", -12.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_SAW).env(0.18f, 0.15f, 0.4f, 2).hz(70.0f, 98.0f, 0.35f, P_OUT).lp(280.0f, 1200.0f, 1.2f, 0.35f).gain(0.55f);
  lay(W_NOISE).env(0.18f, 0.15f, 0.4f, 2).bp(240.0f, 620.0f, 1.1f, 0.35f).gain(1.1f);
  lay(W_SINE).at(0.24f).env(0.003f, 0.02f, 0.16f, 2).hz(270.0f, 110.0f, 0.12f, P_OUT).gain(0.6f);
  lay(W_SINE).at(0.33f).env(0.003f, 0.01f, 0.08f, 3).hz(210.0f, 440.0f, 0.06f, P_OUT).gain(0.4f);
  lay(W_SNOISE).at(0.24f).hz(5000.0f).env(0.02f, 0.15f, 0.4f, 2).bp(2500.0f, 1700.0f, 1.2f).gain(0.55f);
  lay(W_CRACK).at(0.24f).env(0.02f, 0.2f, 0.4f, 2).hz(80.0f, 30.0f).bp(2000.0f, 1700.0f, 1.4f).gain(1.4f);
  lay(W_GRAIN).at(0.28f).hz(300.0f, 900.0f).grain(30.0f, 0.03f).env(0.05f, 0.2f, 0.3f, 2).gain(0.3f);

  // the winged messenger cries (as it takes off, before its dive, at 2/3 and 1/3 of its health, when it is beaten): a
  // bird of prey of polished steel ("KREEEE-ah"): the hard "k" of its beak, a scream that falls with a quiver, the two
  // formants of its metal throat, the inharmonic ring of the steel and its echo off the walls of the basin. Big, but
  // its body stays between 800 and 3000 Hz
  defsnd(S[SND_MESSENGER_CRY], "messaggero_grido", -10.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_MESSENGER_CRY].duck = 0.75f;
  lay(W_NOISE).env(0.002f, 0.01f, 0.04f, 2).bp(2600.0f, 1600.0f, 1.5f).gain(0.8f);
  lay(W_SAW).env(0.03f, 0.3f, 0.35f, 2).hz(1250.0f, 860.0f, 0.65f).bp(2300.0f, 1700.0f, 2.5f).vib(9.0f, 0.6f, 0.05f).gain(1.0f);
  lay(W_SAW).env(0.03f, 0.3f, 0.35f, 2).hz(1250.0f, 860.0f, 0.65f).bp(1050.0f, 850.0f, 3.0f).vib(9.0f, 0.6f, 0.05f).gain(0.6f);
  lay(W_FM).env(0.02f, 0.3f, 0.35f, 2).hz(1250.0f, 860.0f, 0.65f).fm(1.41f, 1.6f, 0.5f).vib(9.0f, 0.6f, 0.05f).gain(0.3f);
  lay(W_CRACK).env(0.02f, 0.3f, 0.35f, 2).hz(380.0f, 180.0f).bp(2400.0f, 2000.0f, 1.5f).gain(0.6f);
  lay(W_TRI).env(0.03f, 0.3f, 0.3f, 2).hz(625.0f, 430.0f, 0.65f).vib(9.0f, 0.6f, 0.05f).gain(0.25f);
  lay(W_SAW).at(0.35f).env(0.05f, 0.2f, 0.4f, 2).hz(1250.0f, 860.0f, 0.65f).bp(1900.0f, 1500.0f, 2.5f).vib(9.0f, 0.6f, 0.05f).gain(0.22f);
  lay(W_SINE).env(0.01f, 0.2f, 0.4f, 2).hz(160.0f, 110.0f, 0.5f).gain(0.2f);

  // the messenger dives (it sets off along its marked lane, and it lands from its flight): it folds its blade wings and
  // drops like a stone, the air tearing past it ("FSSHHHEEOOOW", a rush that falls as it goes by), the whistle of its
  // steel feathers, their flutter, and the thump as it pushes off
  defsnd(S[SND_MESSENGER_DIVE], "messaggero_picchiata", -10.0f, PR_HIGH, 1, 0.03f, 0.2f);
  lay(W_SINE).env(0.002f, 0.03f, 0.25f, 2).hz(150.0f, 55.0f, 0.2f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.05f, 0.35f, 0.4f, 2).bp(2400.0f, 550.0f, 1.8f, 0.8f).gain(1.5f);
  lay(W_NOISE).env(0.06f, 0.35f, 0.4f, 2).lp(900.0f, 260.0f, 0.8f, 0.8f).gain(0.8f);
  lay(W_SINE).env(0.04f, 0.35f, 0.35f, 2).hz(2000.0f, 520.0f, 0.8f).gain(0.22f);
  lay(W_FM).env(0.04f, 0.3f, 0.35f, 2).hz(1500.0f, 420.0f, 0.8f).fm(1.41f, 0.8f, 0.3f).gain(0.14f);
  lay(W_PULSE).width(0.3f).env(0.06f, 0.3f, 0.35f, 2).hz(24.0f, 13.0f, 0.8f).bp(1300.0f, 800.0f, 2.0f).gain(0.6f);

  // the messenger throws its fan of five steel feathers, each along its marked spoke: its wings beat once ("whump") and
  // the blades fly off one after the other ("shing-shing-shing-shing-shing"), each with the ring of its metal
  defsnd(S[SND_FEATHERS], "piume", -12.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_NOISE).env(0.01f, 0.02f, 0.14f, 2).bp(350.0f, 220.0f, 1.0f).gain(1.3f);
  {
    const float c[5] = { 2100.0f, 2500.0f, 2300.0f, 2700.0f, 2400.0f };
    for (int k = 0; k < 5; ++k)
      lay(W_NOISE).at(0.03f + 0.035f * (float)k).env(0.004f, 0.01f, 0.09f, 2).bp(c[k] * 0.7f, c[k] * 1.3f, 3.0f, 0.1f).gain(0.7f);
  }
  {
    const float f[3] = { 1760.0f, 2093.0f, 1975.5f };
    for (int k = 0; k < 3; ++k)
      lay(W_FM).at(0.04f + 0.07f * (float)k).env(0.001f, 0.0f, 0.22f, 2).hz(f[k]).fm(1.41f, 0.8f, 0.1f).gain(0.16f);
  }
  lay(W_SINE).at(0.03f).env(0.004f, 0.05f, 0.12f, 2).hz(900.0f, 1700.0f, 0.15f, P_OUT).gain(0.15f);

  // Lesto's burst of four drops of quicksilver, one every 3 frames as they fly: "plip-plip-plip-plip" going up, each a
  // liquid "bloop" that leaps up in pitch as it pops, with the silvery shine of a little bell on it; a soft click and
  // body under the first. Light and quick: it is his shot, heard every third of a second
  defsnd(S[SND_LESTO_SHOT], "lesto_gocce", -15.0f, PR_MID, 3, 0.05f, 0.1f);
  {
    const float f[4] = { 740.0f, 830.6f, 932.3f, 1108.7f };
    for (int k = 0; k < 4; ++k) {
      const float t = 0.05f * (float)k;
      lay(W_SINE).at(t).env(0.002f, 0.006f, 0.05f, 3).hz(f[k] * 0.62f, f[k] * 1.35f, 0.03f, P_OUT).gain(0.6f);
      lay(W_FM).at(t + 0.004f).env(0.001f, 0.0f, 0.08f, 3).hz(f[k] * 1.35f).fm(2.76f, 0.9f, 0.0f).gain(0.18f);
    }
  }
  lay(W_NOISE).env(0.001f, 0.0f, 0.012f, 2).bp(1800.0f, 1800.0f, 1.5f).gain(0.35f);
  lay(W_SINE).env(0.002f, 0.01f, 0.06f, 2).hz(230.0f, 150.0f, 0.05f, P_OUT).gain(0.35f);

  // Lesto's dash (6 m in a quarter of a second, through the monsters): quicksilver shooting along the ground, a swift
  // silvery "ZWIIP" (a whoosh that climbs, a liquid glide going up, the shine of a bell sliding with it), the push off
  // the ground, a trail of glittering droplets and a last "plip" as he stops
  defsnd(S[SND_LESTO_DASH], "lesto_scatto", -12.0f, PR_HIGH, 1, 0.04f, 0.15f);
  lay(W_SINE).env(0.003f, 0.01f, 0.1f, 2).hz(190.0f, 95.0f, 0.08f, P_OUT).gain(0.5f);
  lay(W_NOISE).env(0.015f, 0.1f, 0.14f, 2).bp(800.0f, 3200.0f, 1.6f, 0.2f).ccurve(P_IN).gain(1.1f);
  lay(W_SINE).env(0.005f, 0.11f, 0.1f, 2).hz(480.0f, 1500.0f, 0.2f, P_OUT).gain(0.35f);
  lay(W_TRI).env(0.01f, 0.1f, 0.1f, 2).hz(240.0f, 520.0f, 0.2f, P_OUT).gain(0.22f);
  lay(W_FM).env(0.01f, 0.1f, 0.22f, 2).hz(960.0f, 1920.0f, 0.2f, P_OUT).fm(2.76f, 1.1f, 0.2f).gain(0.16f);
  lay(W_GRAIN).at(0.05f).hz(1600.0f, 3600.0f).grain(70.0f, 0.015f).env(0.02f, 0.14f, 0.25f, 2).gain(0.25f);
  lay(W_SINE).at(0.22f).env(0.002f, 0.006f, 0.05f, 3).hz(700.0f, 1500.0f, 0.03f, P_OUT).gain(0.4f);
  lay(W_FM).at(0.224f).env(0.001f, 0.0f, 0.1f, 3).hz(1500.0f).fm(2.76f, 0.9f, 0.0f).gain(0.14f);
}

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----
// Four characters for the planet next to the sun, all in its hard light and its metal: the scarps are a decisive stride
// across open space, the terminator is the line where two colours take turns (the warm day, the cold night), the
// hollows are glittering ice in the dark, the basin of Caloris is the fight with the winged messenger, fast and sharp.
// What they share: the light (glass and bells that flicker in the echo) and the metal (the anvil, the horns, the
// square and saw voices of the space age).

static void song_rupi(SongSrc& s) {
  // E mixolydian (the D natural: open and rugged), 112 BPM: Le Rupi, the long scarps of Mercury under the black sky and
  // the hard white light. A decisive stride across open space: the kick and the bass step on every beat (root, fifth,
  // octave, fifth), the snare drum marks the 2 and the 4, the anvil rings like iron struck in the sun; the chords are
  // open (bare fifths, D over E, suspended fourths: the wide horizon), the glass flickers in the echo like the light on
  // the rock. Intro (the horizon, the square lead calling from far away), A (the square lead: a theme that strides up in
  // fourths), A' (the horn takes it, with the horns under it), B (the open space: C, D, E, the mixolydian climb, the lead
  // high with the horns an octave below), break (the steps alone, the call again), A'' (the lead with the horns, to the
  // turnaround on B). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "rupi"; s.bpm = 112.0f; s.swing = 0.5f; s.loop = 4; s.key = 4; s.mode = M_MIX; s.gain = 0.7f;
  s.chords =
    "E5 | D/E | E5 | Bsus4 B |"
    "E | D | A/C# | E/B | C#m | A | Bsus4 | B |"
    "E | D | A/C# | E/B | C#m | A | D Bsus4 | E |"
    "C | D | E | E | C | D | Bsus4 | B |"
    "E5 | D/E | E5 | Bsus4 B |"
    "E | D | A/C# | E/B | C#m | A | Bsus4 | B |";
  s.lead =
    // intro: the horizon, then the call from far away
    "r:16 | r:8 'A4:4 'D5:4 | E5:6 F#5:2 B4:8 | E5:4 F#5:4 D#5:4 B4:4 |"
    // A: the square lead strides up in fourths
    "E5:3 B4:1 E5:4 G#5:2 A5:2 B5:4 | A5:6 F#5:2 D5:4 A4:4 | C#5:3 A4:1 C#5:4 E5:2 F#5:2 A5:4 | G#5:6 F#5:2 E5:8 |"
    "E5:4 G#5:4 C#6:6 B5:2 | A5:6 B5:2 C#6:4 A5:4 | B5:4 E5:4 F#5:6 E5:2 | D#5:4 F#5:4 B5:8 |"
    // A': the horn
    "E5:3 B4:1 E5:4 G#5:2 A5:2 B5:4 | A5:6 F#5:2 D5:4 F#5:4 | E5:3 C#5:1 E5:4 A5:2 B5:2 C#6:4 | B5:6 A5:2 G#5:8 |"
    "G#5:4 E5:4 C#5:6 D#5:2 | E5:4 A5:4 C#6:4 E6:4 | D6:4 A5:4 B5:6 A5:2 | G#5:6 F#5:2 E5:8 |"
    // B: the open space
    "E5:8 G5:4 C6:4 | D6:8 A5:4 F#5:4 | E6:6 D6:2 B5:4 G#5:4 | B5:12 r:4 |"
    "C6:6 B5:2 G5:4 E5:4 | F#5:6 G5:2 A5:4 D6:4 | E6:8 B5:4 F#5:4 | D#6:6 C#6:2 B5:4 F#5:4 |"
    // break: the steps alone, then the call again
    "r:16 | r:16 | r:8 'B4:4 'E5:4 | E5:4 F#5:4 D#5:4 B4:4 |"
    // A'': the lead with the horns, to the turnaround
    "E5:3 B4:1 E5:4 G#5:2 A5:2 B5:4 | A5:6 F#5:2 D5:4 A4:4 | C#5:3 A4:1 C#5:4 E5:2 F#5:2 A5:4 | G#5:6 F#5:2 E5:8 |"
    "E5:4 G#5:4 C#6:6 B5:2 | A5:6 B5:2 C#6:4 E6:4 | E6:4 B5:4 F#5:6 E5:2 | D#5:4 F#5:4 B5:4 B4:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD, 0.3f, 0.0f, 0.25f, 0.85f, 0);      // the hard light
  s.tl2 = tcfg(I_BUCCINA, 0.42f, 0.05f, 0.3f, 0.9f, 0);         // the horn
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.22f, -0.25f, 0.25f, 0.9f, 0);
  s.harm = ".... ........ tttttttt oooooooo .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS, 0.22f, 0.0f, 0.0f, 0.7f, 40);
  s.pat[0][0] = "1---5---8---5---";      // the stride: a step on every beat
  s.pat[0][1] = "1---------------";      // intro: the horizon
  s.pat[0][2] = "1-------5---8---";      // B: wide
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa cccccccc aaaa aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.13f, 0.25f, 0.2f, 0.5f, 57);   // the push on the offbeat
  s.pat[1][0] = "..x...x...x...x.";
  s.pat[1][1] = "x.....x.....x...";      // B: 3 + 3 + 2, open
  s.arr[1] = ".... aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.09f, -0.2f, 0.25f, 1.0f, 52);     // the glare
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.14f, 0.35f, 0.45f, 0.85f, 71);  // the light flickering on the rock
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0..2 ..1. 3..2 ..1.";
  s.pat[3][1] = "0-2-1-3-2-4-3-1-";      // B: the open space
  s.arr[3] = "aaaa ........ ........ bbbbbbbb aaaa ........";
  // kick, snare drum, hi-hat, open hi-hat, dark cymbal, timpani (E, B, A), the anvil: iron struck in the sun
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CYMBAL, I_TIMPANI, I_ANVIL };
  const float dv[ND] = { 0.4f, 0.26f, 0.09f, 0.08f, 0.16f, 0.3f, 0.1f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.335f; s.tom[1] = 1.0f; s.tom[2] = 0.891f;
  s.drum[0][DK_KICK] = "x... x... x... x..."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // A: the stride
  s.drum[0][DK_HAT] = "..x. ..x. ..x. ..x.";
  s.drum[1][DK_KICK] = "x... x... x... x.x."; s.drum[1][DK_SNARE] = ".... x... .... x.xx";  // end of a phrase
  s.drum[1][DK_HAT] = "..x. ..x. ..x. ...."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";  // intro: the horizon
  s.drum[2][DK_TOM] = "3... .... .... ....";
  s.drum[3][DK_KICK] = "x... x... x... x..."; s.drum[3][DK_TOM] = ".... .... .... 2.1.";  // the stride begins
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_SNARE] = ".... .... x... ....";  // B: wide, half time
  s.drum[4][DK_OHAT] = "..x. ..x. ..x. ..x."; s.drum[4][DK_TOM] = "1... .... 2... ....";
  s.drum[5][DK_KICK] = "x... x... x... x..."; s.drum[5][DK_TOM] = "1... ..2. 3... ..2.";  // break: the steps alone
  s.drum[5][DK_CLAP] = ".... .... .... x...";
  s.drum[6][DK_KICK] = "x... x... x... x..."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..x. ..x. ..x. ..x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[6][DK_CLAP] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... x... x... x..."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // A'': with the anvil
  s.drum[7][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[7][DK_CLAP] = ".... .... .... x...";
  s.darr = "c.db gaaaaaab gaaaaaab eeeeeeeb fffb ghhhhhhb";
  s.dly_mix = 0.3f; s.dly_fb = 0.38f;
}

static void song_terminatore(SongSrc& s) {
  // D, 90 BPM with a light lilt: Il Terminatore, the line between the day and the night, where the burning side of
  // Mercury meets the side in the shade for ever. Two colours that take turns every two bars over the drone on D and A,
  // the line itself: the day (D major, G: the ocarina, warm; the marimba on the offbeats, the deep hand drum and the
  // rattle) and the night (D minor, B flat: the same phrase on the bell, cold; the glass arpeggio, the finger cymbals,
  // the wood block ticking). Intro (the light flickering on the line, the call), A (the phrase in the day, answered in
  // the night: F sharp and B become F and B flat), A' (the same, moving more), B (the dusk: the two colours together,
  // the ocarina with the fiddle an octave below, B flat, C, D minor and the light breaking through on D major), break
  // (the line alone: the drone and the ticking), A'' (day and night again, to the turnaround on A7). 40 bars, loop from
  // bar 5.
  src_defaults(s);
  s.name = "terminatore"; s.bpm = 90.0f; s.swing = 0.53f; s.loop = 4; s.key = 2; s.mode = M_DOR; s.gain = 0.87f;
  s.chords =
    "D | Dm | D | Dm |"
    "D | G/D | Dm | Bb/D | D | Em7 A7 | Dm | Gm6 A7 |"
    "D | G/D | Dm | Bb/D | D | Em7 A7 | Dm | Gm6 A7 |"
    "Bb | C | Dm | D | Bb | C | Asus4 | A7 |"
    "D5 | D5 | D5 | A7 |"
    "D | G/D | Dm | Bb/D | D | Em7 A7 | Dm | Gm6 A7 |";
  s.lead =
    // intro: the light flickering on the line, then the call
    "r:16 | r:16 | r:8 'A4:4 'D5:4 | F5:6 E5:2 D5:8 |"
    // A: the phrase in the day, answered in the night
    "A4:4 D5:4 F#5:6 E5:2 | D5:4 B4:4 G4:8 | A4:4 D5:4 F5:6 E5:2 | D5:4 Bb4:4 F4:8 |"
    "F#5:4 A5:4 D6:6 C#6:2 | B5:4 G5:4 E5:4 C#5:4 | F5:4 A5:4 D6:6 C6:2 | Bb5:4 G5:4 E5:4 C#5:4 |"
    // A': the same, moving more
    "D5:6 E5:2 F#5:4 A5:4 | B5:6 A5:2 G5:8 | D5:6 E5:2 F5:4 A5:4 | Bb5:6 A5:2 F5:8 |"
    "A5:4 F#5:4 D5:4 F#5:4 | G5:4 E5:4 C#5:4 A4:4 | A5:4 F5:4 D5:4 F5:4 | G5:4 Bb5:4 A5:4 C#5:4 |"
    // B: the dusk, the two colours together
    "D5:8 F5:4 Bb5:4 | C6:8 G5:4 E5:4 | F5:6 E5:2 D5:4 A4:4 | F#5:8 A5:4 D6:4 |"
    "D6:6 C6:2 Bb5:4 F5:4 | E5:6 F5:2 G5:4 C6:4 | D6:8 A5:4 E5:4 | C#6:6 B5:2 A5:4 G5:4 |"
    // break: the line alone, then the call
    "r:16 | r:16 | r:8 'A4:4 'D5:4 | E5:6 C#5:2 A4:8 |"
    // A'': day and night again, to the turnaround
    "A4:4 D5:4 F#5:6 E5:2 | D5:4 B4:4 G4:8 | A4:4 D5:4 F5:6 E5:2 | D5:4 Bb4:4 F4:8 |"
    "F#5:4 A5:4 D6:6 C#6:2 | B5:4 G5:4 E5:4 C#5:4 | F5:4 A5:4 D6:6 C6:2 | Bb5:4 G5:4 E5:4 C#5:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.42f, 0.0f, 0.3f, 0.92f, 0);   // the day
  s.tc[T_LEAD].glide = 0.08f;
  s.tl2 = tcfg(I_BELL, 0.36f, 0.12f, 0.35f, 0.95f, 0);           // the night
  s.larr = "...x ..xx..xx ..xx..xx ........ .... ..xx..xx";
  s.tc[T_HARM] = tcfg(I_ERHU, 0.22f, -0.25f, 0.3f, 0.92f, 0);    // the dusk: the fiddle an octave below
  s.harm = ".... ........ ........ oooooooo .... ........";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.85f, 38);
  s.pat[0][0] = "1-----5-8-----5-";      // the day: it sways
  s.pat[0][1] = "1-------5-------";      // the night: still
  s.pat[0][2] = "1---5---1---5---";      // B
  s.pat[0][3] = "1---------------";      // break: the line
  s.arr[0] = "abab aabbaabb aabbaabb cccccccc dddb aabbaabb";
  s.tc[T_CHORD] = tcfg(I_MARIMBA, 0.15f, 0.25f, 0.25f, 0.9f, 57);   // the day: the warm wood on the offbeats
  s.pat[1][0] = "..x...x...x...x.";
  s.pat[1][1] = "x.....x.....x...";      // B
  s.arr[1] = "a.a. aa..aa.. aa..aa.. bbbbbbbb .... aa..aa..";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.12f, -0.15f, 0.1f, 1.0f, 50);    // the line: D and A held all through
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.35f, 0.45f, 0.85f, 69);    // the night: the cold glitter
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0..2..1..3..2.1.";
  s.pat[3][1] = "0.2.1.3.0.2.1.3.";      // B
  s.arr[3] = ".a.a ..aa..aa ..aa..aa bbbbbbbb .... ..aa..aa";
  // kick, deep hand drum and rattle (the day), finger cymbals, rain stick and wood block (the night), wooden rim
  const int dk[ND] = { I_KICK, I_HUEHUETL, I_SONAJA, I_ZILLS, I_RAINSTICK, I_BLOCK, I_BOMBO_RIM };
  const float dv[ND] = { 0.36f, 0.36f, 0.15f, 0.11f, 0.18f, 0.14f, 0.18f };
  const float dp[ND] = { 0.0f, -0.1f, -0.3f, 0.3f, 0.25f, 0.2f, 0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.0f; s.tom[1] = 0.891f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... .... x.x. ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // the day
  s.drum[0][DK_HAT] = "..o. ..o. ..o. ..o.";
  s.drum[1][DK_KICK] = "x... .... .... ...."; s.drum[1][DK_OHAT] = "x... .... .... ....";  // the night
  s.drum[1][DK_TOM] = "..1. ..2. ..1. ..3."; s.drum[1][DK_CLAP] = ".... .... x... ....";
  s.drum[2][DK_SNARE] = "x... .... .... ...."; s.drum[2][DK_HAT] = "..o. ..o. ..o. ..o.";  // intro: a day
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x...";  // B: the dusk
  s.drum[3][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[3][DK_TOM] = ".... ..1. .... ..2.";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_TOM] = "1... 1... 1... 1...";  // break: the line ticking
  s.drum[5][DK_KICK] = "x... .... x.x. ...."; s.drum[5][DK_SNARE] = ".... x... .... x.x.";  // the end of a part: the day comes
  s.drum[5][DK_HAT] = "..o. ..o. ..o. ...."; s.drum[5][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[6][DK_KICK] = "x... .... x.x. ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..o. ..o. ..o. ..o."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... .... .... ...."; s.drum[7][DK_OHAT] = "x... .... .... ....";  // the night ends a phrase
  s.drum[7][DK_TOM] = "..1. ..2. 1.2. 3.3."; s.drum[7][DK_CLAP] = ".... .... x... ..x.";
  s.darr = "cbah gabbaabf gabbaabf dddddddf eeee gabbaabf";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_cavita(SongSrc& s) {
  // C sharp harmonic minor, 84 BPM: Le Cavita', the bright hollows at the bottom of the craters and the ice that hides
  // in their shade for ever. Glittering and mysterious, slow: the bass is a low marimba dripping in the dark (in A it
  // goes down the line C sharp, B sharp, B, A sharp, A, G sharp, F sharp), the choir is the cold air of the hollow, the
  // wood block and the slit drum are the drops falling, the finger cymbals and the bell are the ice catching a glint of
  // light; all of it with a long echo. The melody is a hollow square voice with the glass an octave above it (the
  // glitter). Intro (the dark, the gong, the first drops), A (the hollow voice with the glass), A' (the zither takes the
  // theme up high, the glass with it), B (the ice catches the light: A major and B over A, the lydian shine, the bell
  // glittering), break (the drops alone, the call again), A'' (the hollow voice and the glass, to the turnaround on G
  // sharp 7). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "cavita"; s.bpm = 84.0f; s.swing = 0.5f; s.loop = 4; s.key = 1; s.mode = M_HMIN; s.gain = 1.2f;
  s.chords =
    "C#m | Amaj7/C# | C#m | G#sus4 G#7 |"
    "C#m | C#m/B# | C#m7/B | F#/A# | Amaj7 | E/G# | F#m7 | G#7 |"
    "C#m | C#m/B# | C#m7/B | F#/A# | Amaj7 | E/G# | F#m7 | G#7 |"
    "Amaj7 | B/A | G#m7 | C#m | Amaj7 | B/A | F#m7 | G#7 |"
    "C#m | Amaj7/C# | C#m | G#7 |"
    "C#m | C#m/B# | C#m7/B | F#/A# | Amaj7 | E/G# | F#m7 | G#7 |";
  s.lead =
    // intro: the dark, then the call
    "r:16 | r:16 | r:8 'G#4:4 'C#5:4 | C#5:4 D#5:4 B#4:4 G#4:4 |"
    // A: the hollow voice, with the glass an octave above
    "G#4:4 C#5:4 D#5:6 E5:2 | E5:6 D#5:2 C#5:8 | G#4:4 B4:4 C#5:4 E5:4 | F#5:6 E5:2 C#5:8 |"
    "E5:6 G#5:2 C#6:4 G#5:4 | B5:6 A5:2 G#5:4 E5:4 | A5:4 F#5:4 E5:4 C#5:4 | D#5:6 B#4:2 G#4:8 |"
    // A': the zither, up high
    "G#5:4 C#6:4 D#6:6 E6:2 | E6:6 D#6:2 C#6:8 | B5:4 G#5:4 E5:4 C#5:4 | A#5:6 C#6:2 F#6:8 |"
    "E6:6 C#6:2 A5:4 G#5:4 | B5:6 G#5:2 E5:8 | C#6:4 A5:4 F#5:4 E5:4 | D#6:4 B#5:4 G#5:4 F#5:4 |"
    // B: the ice catches the light
    "C#5:8 E5:4 G#5:4 | F#5:8 D#5:4 B4:4 | D#5:6 F#5:2 B5:4 G#5:4 | E5:12 r:4 |"
    "E5:6 G#5:2 A5:4 C#6:4 | D#6:8 B5:4 F#5:4 | E5:6 F#5:2 A5:4 C#6:4 | B#5:6 A5:2 G#5:4 D#5:4 |"
    // break: the drops alone, then the call
    "r:16 | r:16 | r:8 'G#4:4 'C#5:4 | D#5:6 B#4:2 G#4:8 |"
    // A'': the hollow voice and the glass, to the turnaround
    "G#4:4 C#5:4 D#5:6 E5:2 | E5:6 D#5:2 C#5:8 | G#4:4 B4:4 C#5:4 E5:4 | F#5:6 E5:2 C#5:8 |"
    "E5:6 G#5:2 C#6:4 G#5:4 | B5:6 A5:2 G#5:4 E5:4 | A5:4 F#5:4 E5:4 C#5:4 | D#5:6 B#4:2 G#4:8 |";
  s.tc[T_LEAD] = tcfg(I_HARM, 0.3f, 0.0f, 0.4f, 0.92f, 0);      // the hollow voice
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_QANUN, 0.36f, 0.1f, 0.4f, 0.95f, 0);          // the zither: the ice, plucked
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_GLASS, 0.14f, -0.25f, 0.45f, 0.9f, 0);  // the glitter
  s.harm = ".... OOOOOOOO uuuuuuuu tttttttt .... OOOOOOOO";
  s.tc[T_BASS] = tcfg(I_MARIMBA_BASS, 0.33f, 0.0f, 0.0f, 0.9f, 37);   // the drops in the dark
  s.pat[0][0] = "1-----8---5-----";
  s.pat[0][1] = "1-----------5---";      // intro and break
  s.pat[0][2] = "1---5---8---5---";      // B
  s.pat[0][3] = "1-----8---5---3-";      // the end of a part: one more drop
  s.arr[0] = "bbbb aaaaaaad aaaaaaad cccccccc bbbb aaaaaaad";
  s.tc[T_CHORD] = tcfg(I_STRINGS, 0.1f, 0.25f, 0.35f, 0.5f, 56);   // plucked: drops of ice
  s.pat[1][0] = "x.......x.......";
  s.pat[1][1] = "x...x...x...x...";      // B
  s.arr[1] = ".... aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_CHOIR, 0.11f, -0.2f, 0.35f, 1.0f, 48);     // the cold air of the hollow
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_BELL, 0.12f, 0.35f, 0.45f, 0.85f, 76);     // a glint on the ice
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "..0...2...1...3.";
  s.pat[3][1] = "0.2.1.3.2.4.3.1.";      // B: the ice catches the light
  s.arr[3] = "aaaa ........ ........ bbbbbbbb aaaa aaaaaaaa";
  // kick (a heartbeat), wooden rim (a drop on the rock), rain stick (the shimmer), finger cymbals (the ice), big gong (the
  // depth), wood block (the drops), slit drum (the hollow)
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_RAINSTICK, I_ZILLS, I_GONG_BIG, I_BLOCK, I_TUNKUL };
  const float dv[ND] = { 0.32f, 0.18f, 0.16f, 0.12f, 0.22f, 0.13f, 0.2f };
  const float dp[ND] = { 0.0f, -0.2f, -0.3f, 0.3f, 0.0f, 0.15f, -0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.122f; s.tom[1] = 0.891f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... .... .... ...."; s.drum[0][DK_SNARE] = ".... .... .... ..x.";  // A: the drops
  s.drum[0][DK_OHAT] = ".... .... .... x..."; s.drum[0][DK_TOM] = "..1. ...2 .... .3..";
  s.drum[0][DK_CLAP] = ".... .... x... ....";
  s.drum[1][DK_KICK] = "x... .... x... ...."; s.drum[1][DK_TOM] = "..1. ..2. 1.2. 3...";  // end of a phrase
  s.drum[1][DK_OHAT] = ".... .... .... x..."; s.drum[1][DK_HAT] = ".... .... .... x...";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_HAT] = ".... .... x... ....";  // intro: the dark
  s.drum[3][DK_TOM] = "..1. .... 2... ..3."; s.drum[3][DK_OHAT] = ".... .... .... x...";  // the first drops
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";  // B: the ice in the light
  s.drum[4][DK_OHAT] = "..o. ..o. ..o. ..o."; s.drum[4][DK_TOM] = ".... ..1. .... 2...";
  s.drum[5][DK_TOM] = "1..2 ..3. .1.. 2..."; s.drum[5][DK_CLAP] = "x... .... .... ....";  // break: the drops alone
  s.drum[5][DK_OHAT] = ".... .... .... x...";
  s.drum[6][DK_OHAT] = ".... ..x. .... x..."; s.drum[6][DK_KICK] = "x... .... .... ....";  // a part begins: the ice
  s.drum[6][DK_TOM] = "..1. ...2 .... .3..";
  s.drum[7][DK_CRASH] = "x... .... .... ...."; s.drum[7][DK_HAT] = "x... .... .... ....";  // B begins
  s.drum[7][DK_KICK] = "x... .... x... ...."; s.drum[7][DK_SNARE] = ".... x... .... x...";
  s.darr = "c.db gaaaaaab gaaaaaab heeeeeeb cfff gaaaaaab";
  s.dly_mix = 0.36f; s.dly_fb = 0.46f;
}

static void song_caloris(SongSrc& s) {
  // E minor with the sharp F of the phrygian, 168 BPM: Caloris, the great basin, the fight with the winged messenger.
  // Fast and sharp, all flight: the strings beat like wings in sixteenths, the bass drives in eighths, dry stabs cut on
  // 3 + 3 + 2 and the anvil rings like the steel of its feathers. Its theme on the boss lead swoops up the E minor
  // chord and dives down again; the heroes answer on the horn, with the horns under them. Intro (its cry: E minor and F
  // over E, the alarm call), A (the messenger), A' (the heroes answer, in G major), B (the flight: C, D, B minor, E
  // minor, the strings climbing two octaves and down again, the lead high, the saw pad), break (the blades: the anvil,
  // the stabs and the drums alone, then the roll), A'' (the messenger again, everything together). 40 bars, loop from
  // bar 5.
  src_defaults(s);
  s.name = "caloris"; s.bpm = 168.0f; s.swing = 0.5f; s.loop = 4; s.key = 4; s.mode = M_MIN; s.gain = 0.88f;
  s.chords =
    "Em | F/E | Em | B7 |"
    "Em | C | Am | B7 | Em | C | F | B7 |"
    "Em | G | D | Am | C | D | B7 | Em |"
    "C | D | Bm | Em | C | D | F | B7 |"
    "Em | F/E | Em | B7 |"
    "Em | C | Am | B7 | Em | C | F | B7 |";
  s.lead =
    // intro: its cry, the alarm call
    "r:16 | r:16 | !B5:2 E6:2 r:4 !B5:2 E6:2 r:4 | D#6:6 C6:2 B5:4 A5:4 |"
    // A: the messenger swoops and dives
    "!E5:2 B4:2 E5:2 G5:2 B5:4 G5:2 F#5:2 | E5:4 C5:2 E5:2 G5:4 C6:4 | A5:4 C6:2 B5:2 A5:4 E5:4 |"
    "D#5:2 F#5:2 A5:2 B5:2 D#6:6 C6:2 |"
    "!E6:2 B5:2 G5:2 E5:2 B4:4 E5:2 G5:2 | G5:6 E5:2 C5:2 E5:2 G5:4 | F5:2 A5:2 C6:2 F6:2 C6:4 A5:4 |"
    "B5:4 A5:2 F#5:2 D#5:4 B4:4 |"
    // A': the heroes answer
    "B4:4 E5:4 G5:6 F#5:2 | D5:4 G5:4 B5:6 A5:2 | A5:6 F#5:2 D5:4 F#5:4 | E5:6 C5:2 A4:8 |"
    "G5:4 C6:4 E6:6 D6:2 | F#5:4 A5:4 D6:6 C6:2 | B5:4 A5:4 F#5:4 D#5:4 | E5:8 r:4 B4:4 |"
    // B: the flight
    "E6:8 G5:4 C6:4 | F#6:8 A5:4 D6:4 | D6:6 C#6:2 B5:4 F#5:4 | G5:6 A5:2 B5:4 E6:4 |"
    "E6:6 D6:2 C6:4 G5:4 | F#6:6 E6:2 D6:4 A5:4 | F6:4 C6:4 A5:4 C6:4 | D#6:6 C6:2 B5:4 A5:4 |"
    // break: the blades, then the pick-up
    "r:16 | r:16 | r:16 | r:8 B4:2 D#5:2 F#5:2 A5:2 |"
    // A'': the messenger again, everything together
    "!E5:2 B4:2 E5:2 G5:2 B5:4 G5:2 F#5:2 | E5:4 C5:2 E5:2 G5:4 C6:4 | A5:4 C6:2 B5:2 A5:4 E5:4 |"
    "D#5:2 F#5:2 A5:2 B5:2 D#6:6 C6:2 |"
    "!E6:2 B5:2 G5:2 E5:2 B4:4 E5:2 G5:2 | G5:6 E5:2 C5:2 E5:2 G5:4 | F5:2 A5:2 C6:2 F6:2 C6:4 A5:4 |"
    "B5:4 A5:2 F#5:2 D#5:4 B4:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.46f, 0.0f, 0.18f, 0.8f, 0);   // the messenger
  s.tl2 = tcfg(I_BUCCINA, 0.42f, 0.05f, 0.3f, 0.9f, 0);           // the heroes
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.22f, -0.2f, 0.2f, 0.85f, 0);
  s.harm = ".... ........ tttttttt ........ .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.32f, 0.0f, 0.0f, 0.7f, 40);
  s.pat[0][0] = "1.1.1.1.8.1.1.1.";      // driving eighths
  s.pat[0][1] = "1..1..1.1..1..1.";      // intro and break: the 3 + 3 + 2
  s.pat[0][2] = "1.1.5.5.8.8.5.5.";      // B: the flight
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.15f, 0.25f, 0.12f, 0.5f, 55);      // the blades: dry stabs on 3 + 3 + 2
  s.pat[1][0] = "x..x..x.x..x..x.";
  s.pat[1][1] = "x.......x.......";      // B
  s.arr[1] = "aaaa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.1f, -0.2f, 0.25f, 1.0f, 52);         // the white sky of the flight
  s.pat[2][0] = "x---------------";
  s.arr[2] = ".... ........ ........ aaaaaaaa .... aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.13f, 0.3f, 0.12f, 0.6f, 59);     // the wings, in sixteenths
  s.pat[3][0] = "0121 0121 0121 0121";
  s.pat[3][1] = "0123 4567 7654 3210";   // B: up two octaves and down
  s.arr[3] = "..aa aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  // kick, snare, hi-hat, open hi-hat, crash, toms, the anvil: the steel of the feathers
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TOM, I_ANVIL };
  const float dv[ND] = { 0.45f, 0.3f, 0.08f, 0.07f, 0.15f, 0.3f, 0.1f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, 0.0f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.3f; s.tom[1] = 1.0f; s.tom[2] = 0.78f;
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // A: the fight
  s.drum[0][DK_HAT] = "xoxo xoxo xoxo xoxo";
  s.drum[1][DK_KICK] = "x... ..x. x.x. ...."; s.drum[1][DK_SNARE] = ".... x... .... x.xx";  // end of a phrase
  s.drum[1][DK_HAT] = "xoxo xoxo xoxo x..."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_CLAP] = "x... .... .... ....";  // intro: its cry
  s.drum[2][DK_KICK] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x... ..x. x... ..x."; s.drum[3][DK_HAT] = "x.x. x.x. x.x. x.x.";  // the drums come in
  s.drum[3][DK_CLAP] = "x... .... .... ....";
  s.drum[4][DK_KICK] = "x... .... .... ...."; s.drum[4][DK_SNARE] = ".... .... x... ....";  // B: the flight, wide
  s.drum[4][DK_OHAT] = "..x. ..x. ..x. ..x."; s.drum[4][DK_TOM] = ".... ..1. .... 2.3.";
  s.drum[5][DK_KICK] = "x... ..x. .... x..."; s.drum[5][DK_CLAP] = "x... ..x. .... x...";  // break: the blades
  s.drum[5][DK_TOM] = "1... ..2. .... 3...";
  s.drum[6][DK_KICK] = "x... ..x. x... ...."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..xo xoxo xoxo xoxo"; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... x... x.x. x..."; s.drum[7][DK_SNARE] = "rrrr rrrr RRRR RRRR";  // the roll into a part
  s.darr = "c.dh gaaaaaab gaaaaaab eeeeeeeb fffh gaaaaaab";
  s.dly_mix = 0.16f; s.dly_fb = 0.25f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "sole_arriva",         0xBBD5423Au, 1.763055f,    0 },
  { "sole_vampata",        0xAAF7E76Du, 0.8204466f,   0 },
  { "lucertola_lingua",    0x268253B4u, 0.8836081f,   0 },
  { "lucertola_corsa",     0xD87D4A57u, 0.4477971f,   0 },
  { "cristallo_carica",    0xC6391F8Fu, 1.214263f,    0 },
  { "cristallo_raggio",    0xD5DAE582u, 1.589913f,    0 },
  { "scintilla_rimbalzo",  0x8C276125u, 0.7366479f,   0 },
  { "scintilla_scossa",    0xBD39C5DBu, 1.565229f,    0 },
  { "pugno_lancio",        0x4AC29EF8u, 1.300571f,    0 },
  { "pugno_ritorno",       0xA5C7CDA1u, 1.345342f,    0 },
  { "golem_ferro_passo",   0xAD27DE8Du, 1.540033f,    0 },
  { "ferro_fuso",          0x72F4D3A4u, 1.469231f,    0 },
  { "messaggero_grido",    0xDFC3CAC0u, 1.191289f,    0 },
  { "messaggero_picchiata", 0x180906A7u, 1.33728f,     0 },
  { "piume",               0x4677088Cu, 0.5520572f,   0 },
  { "lesto_gocce",         0xF9D80773u, 0.984379f,    0 },
  { "lesto_scatto",        0xBF1E41B8u, 1.154928f,    0 },
};

void sounds_mercurio(SoundFile& f) {
  f.name = "sounds/mercurio.cpp";
  define_sounds(f.snd);
  f.song[MUS_RUPI] = song_rupi;
  f.song[MUS_TERMINATORE] = song_terminatore;
  f.song[MUS_CAVITA] = song_cavita;
  f.song[MUS_CALORIS] = song_caloris;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

// Mercury (0.10): the sounds of the sun that burns, of its monsters (sun lizards, crystals, sparks, iron golems), of the
// mini-bosses and of the winged messenger, and Lesto's; the tunes of its maps (Le Rupi, Il Terminatore, Le Cavita') and
// of the basin of Caloris. The ids are in audio.h (block of Mercury), the instruments in audio_int.h. The fall into a
// crack of Mercury plays the Moon's SND_CREVASSE; whoever burns in the sun sizzles with Venus's SND_SIZZLE.
//
// PLACEHOLDER (slice M4, see docs/pianeti/mercurio.md): the tunes here are still simple stand-ins.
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
  // warm hum under them that wavers (two voices a hair apart, beating gently), a faint high tone of the glare and now
  // and then the tick of the scorched rock. Quiet and slow: whoever is out in the sun hears it for 8 s and more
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
  defsnd(S[SND_LIZARD_TONGUE], "lucertola_lingua", -13.0f, PR_MID, 2, 0.05f, 0.08f);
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
  defsnd(S[SND_CRYSTAL_CHARGE], "cristallo_carica", -14.0f, PR_MID, 2, 0.05f, 0.1f);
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
  defsnd(S[SND_FIST_LAUNCH], "pugno_lancio", -11.0f, PR_HIGH, 2, 0.04f, 0.12f);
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
  defsnd(S[SND_MESSENGER_CRY], "messaggero_grido", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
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

static void song_rupi(SongSrc& s) {
  song_placeholder(s, "rupi", 100.0f, 7, M_MIX, 0.8f,
                   "G | G | F | C | G | Am | F | D | G |",
                   "r:16 | D5:4 G5:4 B5:8 | C6:4 A5:4 F5:8 | E5:4 G5:4 C6:8 | B5:4 G5:4 D5:8 | C5:4 E5:4 A5:8 |"
                   "A5:4 F5:4 C5:8 | D5:4 F#5:4 A5:8 | G5:8 D5:8 |");
}

static void song_terminatore(SongSrc& s) {
  song_placeholder(s, "terminatore", 88.0f, 11, M_MIN, 0.8f,
                   "Bm | Bm | G | A | Bm | Em | G | A | F# |",
                   "r:16 | B4:4 D5:4 F#5:8 | G5:4 F#5:4 D5:8 | E5:4 C#5:4 A4:8 | B4:4 D5:4 F#5:4 D5:4 | E5:4 G5:4 B5:8 |"
                   "B5:4 G5:4 D5:8 | C#5:4 E5:4 A5:8 | A#4:4 C#5:4 F#5:8 |");
}

static void song_cavita(SongSrc& s) {
  song_placeholder(s, "cavita", 96.0f, 5, M_MAJ, 0.8f,
                   "F | F | G | F | Am | G | C | Dm | F |",
                   "r:16 | C5:4 F5:4 A5:8 | B5:4 A5:4 G5:8 | A5:4 F5:4 C5:8 | E5:4 A5:4 C6:8 | B5:4 G5:4 D5:8 |"
                   "E5:4 G5:4 C6:8 | D5:4 F5:4 A5:8 | F5:8 C5:8 |");
}

static void song_caloris(SongSrc& s) {
  song_placeholder(s, "caloris", 144.0f, 4, M_PHR, 0.8f,
                   "Em | Em | F | Em | Dm | F | G | F | Em |",
                   "r:16 | E5:2 E5:2 G5:2 B5:2 E6:8 | F6:4 E6:4 C6:8 | B5:4 G5:4 E5:8 | D5:2 F5:2 A5:4 D6:8 |"
                   "C6:4 A5:4 F5:8 | G5:4 B5:4 D6:8 | C6:4 A5:4 F5:8 | E5:8 B4:8 |");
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

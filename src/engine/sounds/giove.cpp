// Jupiter (0.11): the sounds of the gusts and of the updrafts, of its monsters (storm rams, lightning eels, wind jellyfish,
// cloud whales), of the mini-bosses and of the Great Red Spot, and Nembo's; the tunes of its maps (Le Fasce, Le Aurore,
// L'Ovale Bianco) and of the arena of the Great Red Spot. The ids are in audio.h (block of Jupiter), the instruments in
// audio_int.h. The fall into the void of the clouds plays the Moon's SND_CREVASSE.
#include "engine/audio_int.h"
#include <string.h>

// Jupiter is a giant of gas: islands of cloud and ice in a sky that never stops blowing, lightning in every cloud. Its sounds
// are wind, thunder, clouds and ice: the gust that comes howls and whistles with ice rattling in it and hits with a blast of
// air, then the wind roars, swells and ebbs while it lasts; the updrafts whoosh upwards; the storm rams scrape the rock and
// snort with static on their horns and charge on thundering hooves; the eels slither out of the clouds humming with
// current and strike with a crack; the jellyfish sting with a little zap and a wobble; the whales blow like geysers and
// sing as they dive; the Great Red Spot roars like a hurricane, thunder in its belly, and its eye opens with a calm, clear
// chord; Nembo's bolt crackles from one monster to the next and his rain gathers with a rumble. The frequent ones (the wind
// of a gust, the stings, the thunder of every bolt, Nembo's shot) are short or soft and a little different every time
// (noise, crackle, grains, jitter); the gust that comes, the charges, the whales and the Spot are loud. Each one has its
// body above 200 Hz, where the little speaker plays, its weight below for the TV, and stays clear of the shrill band above
// 6 kHz.
static void define_sounds(SDef* S) {
  // a gust is coming (the 2 s of the warning, with "ARRIVA UNA RAFFICA!"): the wind getting up in the clouds. A howl rises
  // from far away (a band of air that rings and climbs, and two thin whistles a fifth apart wavering over it), the rush of
  // the air swells and brightens, ice starts to rattle in it, a thunder rolls far below; at 1.9 s, as the wind comes, the
  // gust hits: a heavy blast of air that sweeps down and the thump of it
  defsnd(S[SND_GUST_RISE], "raffica_arriva", -10.0f, PR_TOP, 1, 0.02f, 0.5f);
  S[SND_GUST_RISE].duck = 0.8f;
  lay(W_SNOISE).hz(3000.0f).env(1.8f, 0.12f, 0.5f, 1).bp(330.0f, 1300.0f, 1.0f, 1.9f).ccurve(P_IN).gain(0.7f);
  lay(W_SNOISE).at(0.9f).hz(4200.0f).env(0.95f, 0.1f, 0.45f, 1).bp(500.0f, 1700.0f, 0.9f, 1.0f).ccurve(P_IN).gain(1.3f);
  lay(W_NOISE).at(0.4f).env(1.4f, 0.12f, 0.45f, 1).bp(620.0f, 1500.0f, 6.0f, 1.5f).ccurve(P_IN).gain(1.3f);
  lay(W_SINE).at(0.1f).env(1.6f, 0.15f, 0.35f, 2).hz(520.0f, 870.0f, 1.8f, P_IN).vib(3.1f, 0.7f).gain(0.14f);
  lay(W_SINE).at(0.45f).env(1.3f, 0.15f, 0.35f, 2).hz(783.0f, 1310.0f, 1.5f, P_IN).vib(4.3f, 0.6f).gain(0.1f);
  lay(W_GRAIN).at(0.5f).hz(2000.0f, 4400.0f).grain(110.0f, 0.006f).env(1.35f, 0.1f, 0.5f, 1).gain(0.26f);
  lay(W_CRACK).at(0.45f).hz(16.0f, 7.0f).env(0.1f, 0.2f, 0.9f, 2).lp(420.0f, 220.0f, 0.8f).gain(1.1f);
  lay(W_NOISE).env(1.7f, 0.2f, 0.6f, 1).lp(220.0f, 420.0f, 0.8f, 1.9f).gain(0.75f);
  lay(W_NOISE).at(1.86f).env(0.04f, 0.05f, 0.55f, 2).bp(2200.0f, 400.0f, 0.9f, 0.5f).ccurve(P_OUT).gain(2.0f);
  lay(W_SINE).at(1.88f).env(0.01f, 0.03f, 0.3f, 2).hz(115.0f, 48.0f, 0.25f, P_OUT).gain(0.55f);

  // the wind of the gust (asked every half a second while it blows: one voice that stays on, SF_LOOP, and lets go 0.6 s
  // after the last request). The rush of the air in two layers that come and go at their own slow pace (their grain
  // wavers: never the same twice), the hollow howl of a band that rings, a thin whistle that wails up and down, the deep
  // roar of the sky under it all and the ice ticking on the rock, now thick, now sparse. Soft: it lasts 4 s and more
  defsnd(S[SND_GUST_BLOW], "raffica_vento", -16.0f, PR_MID, 1, 0.02f, 0.0f);
  S[SND_GUST_BLOW].flags = SF_LOOP; S[SND_GUST_BLOW].keep = 0.6f;
  lay(W_SNOISE).hz(1100.0f).vib(0.27f, 11.0f).env(0.35f, 0.0f, 0.3f, 2).sus(0.8f, 0.5f).bp(700.0f, 700.0f, 1.2f).gain(0.9f);
  lay(W_SNOISE).hz(2600.0f).vib(0.43f, 9.0f).env(0.45f, 0.0f, 0.3f, 2).sus(0.7f, 0.5f).bp(1500.0f, 1500.0f, 1.4f).gain(0.45f);
  lay(W_NOISE).env(0.5f, 0.0f, 0.3f, 2).sus(0.6f, 0.5f).bp(880.0f, 880.0f, 9.0f).gain(0.45f);
  lay(W_SINE).env(0.8f, 0.0f, 0.3f, 2).sus(0.5f, 0.5f).hz(640.0f).vib(0.23f, 3.5f).gain(0.045f);
  lay(W_TRI).at(0.3f).env(0.9f, 0.0f, 0.3f, 2).sus(0.4f, 0.5f).hz(957.0f).vib(0.37f, 2.5f).gain(0.025f);
  lay(W_NOISE).env(0.5f, 0.0f, 0.3f, 2).sus(0.7f, 0.6f).lp(300.0f, 300.0f, 0.8f).gain(0.6f);
  lay(W_CRACK).hz(10.0f).vib(0.29f, 12.0f).env(0.6f, 0.0f, 0.3f, 2).sus(0.8f, 0.4f).bp(3000.0f, 3000.0f, 1.5f).gain(0.3f);
  lay(W_GRAIN).hz(1800.0f, 3600.0f).grain(14.0f, 0.02f).env(0.6f, 0.0f, 0.3f, 2).sus(0.6f, 0.4f).gain(0.12f);

  // an updraft takes a hero (and carries them along its arc for a second): the puff of the cloud and the push from below
  // ("fwump"), the air rushing up past them, a whistle gliding up as they rise and down as they come to land, the flutter
  // of the wind and droplets of cloud glittering
  defsnd(S[SND_UPDRAFT], "corrente", -12.0f, PR_HIGH, 2, 0.05f, 0.2f);
  lay(W_SINE).env(0.003f, 0.02f, 0.18f, 2).hz(140.0f, 60.0f, 0.15f, P_OUT).gain(0.6f);
  lay(W_NOISE).env(0.005f, 0.03f, 0.2f, 2).lp(2200.0f, 500.0f, 0.8f, 0.2f).gain(0.8f);
  lay(W_NOISE).at(0.02f).env(0.12f, 0.25f, 0.5f, 2).bp(400.0f, 2400.0f, 1.6f, 0.5f).ccurve(P_OUT).gain(1.1f);
  lay(W_SINE).at(0.03f).env(0.05f, 0.35f, 0.15f, 2).hz(400.0f, 1200.0f, 0.45f, P_OUT).vib(9.0f, 0.3f).gain(0.22f);
  lay(W_SINE).at(0.5f).env(0.05f, 0.15f, 0.45f, 2).hz(1200.0f, 600.0f, 0.5f, P_IN).gain(0.15f);
  lay(W_TRI).at(0.05f).env(0.08f, 0.3f, 0.3f, 2).hz(600.0f, 1800.0f, 0.45f, P_OUT).gain(0.08f);
  lay(W_SNOISE).at(0.05f).hz(2600.0f).vib(7.0f, 3.0f).env(0.1f, 0.4f, 0.5f, 2).bp(1500.0f, 900.0f, 1.2f).gain(0.35f);
  lay(W_GRAIN).at(0.1f).hz(2500.0f, 5000.0f).grain(40.0f, 0.01f).env(0.1f, 0.3f, 0.5f, 2).gain(0.12f);

  // the storm ram paws the rock while its lane is marked (0.8 s, the thunder ram 0.7 s): two scrapes of the hoof, each with
  // its grit and its thud, a snort through the nose with a grunt in it, and the static gathering on its horns, crackling
  // and buzzing ever faster until it charges
  defsnd(S[SND_RAM_PAW], "ariete_zoccolo", -14.0f, PR_MID, 2, 0.06f, 0.15f);
  lay(W_NOISE).env(0.01f, 0.04f, 0.12f, 2).bp(950.0f, 600.0f, 1.4f).gain(0.9f);
  lay(W_CRACK).hz(300.0f).env(0.01f, 0.05f, 0.1f, 2).bp(1800.0f, 1400.0f, 1.2f).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.01f, 0.08f, 3).hz(180.0f, 90.0f, 0.05f, P_OUT).gain(0.5f);
  lay(W_NOISE).at(0.29f).env(0.01f, 0.04f, 0.14f, 2).bp(1050.0f, 650.0f, 1.4f).gain(0.9f);
  lay(W_CRACK).at(0.29f).hz(300.0f).env(0.01f, 0.05f, 0.12f, 2).bp(1900.0f, 1300.0f, 1.2f).gain(0.8f);
  lay(W_SINE).at(0.29f).env(0.002f, 0.01f, 0.08f, 3).hz(170.0f, 85.0f, 0.05f, P_OUT).gain(0.5f);
  lay(W_NOISE).at(0.52f).env(0.02f, 0.03f, 0.18f, 2).bp(1300.0f, 700.0f, 2.5f).gain(1.0f);
  lay(W_SAW).at(0.52f).env(0.02f, 0.02f, 0.15f, 2).hz(150.0f, 110.0f).bp(800.0f, 600.0f, 3.0f).gain(0.3f);
  lay(W_CRACK).at(0.15f).hz(20.0f, 160.0f, 0.6f, P_IN).env(0.55f, 0.0f, 0.08f, 2).bp(3200.0f, 3200.0f, 1.3f).gain(0.9f);
  lay(W_PULSE).at(0.2f).width(0.15f).hz(60.0f, 120.0f, 0.55f, P_IN).env(0.5f, 0.0f, 0.06f, 2).bp(1200.0f, 1200.0f, 2.0f).gain(0.45f);

  // the ram charges (9 m/s along its lane, up to a second): it bleats a battle cry ("MEEEH", rough and falling), its hooves
  // gallop on the rock ("ta-dum, ta-dum, ta-dum"), the air rushes past and a thunder rolls under it: the storm it carries
  defsnd(S[SND_RAM_CHARGE], "ariete_carica", -11.0f, PR_HIGH, 2, 0.04f, 0.15f);
  lay(W_SAW).env(0.02f, 0.12f, 0.25f, 2).hz(330.0f, 230.0f, 0.35f).bp(1100.0f, 800.0f, 2.5f).vib(23.0f, 0.5f).gain(0.75f);
  lay(W_SAW).env(0.02f, 0.12f, 0.25f, 2).hz(330.0f, 230.0f, 0.35f).bp(2400.0f, 1900.0f, 3.0f).vib(23.0f, 0.5f).gain(0.3f);
  {
    const float t[6] = { 0.05f, 0.12f, 0.27f, 0.34f, 0.49f, 0.56f }, g[6] = { 0.6f, 0.9f, 0.6f, 0.9f, 0.55f, 0.8f };
    for (int k = 0; k < 6; ++k) lay(W_SINE).at(t[k]).env(0.002f, 0.01f, 0.07f, 3).hz(160.0f, 72.0f, 0.04f, P_OUT).gain(g[k]);
  }
  lay(W_NOISE).at(0.03f).env(0.1f, 0.3f, 0.35f, 2).bp(500.0f, 1500.0f, 1.0f, 0.6f).gain(0.9f);
  lay(W_CRACK).at(0.05f).hz(22.0f, 12.0f).env(0.05f, 0.35f, 0.4f, 2).lp(450.0f, 250.0f, 0.8f).gain(1.0f);

  // a lightning eel slithers out of the clouds (and, out, it charges its bolt for 0.8 s; the king of the eels before his
  // bolt that jumps): the cloud breaking ("pfshh") with a wet bloop, the wriggle of its body, then the current gathering in
  // it: a buzz and a whine that climb and a crackle that thickens, cut short when the bolt goes
  defsnd(S[SND_EEL_RISE], "anguilla_esce", -14.0f, PR_MID, 2, 0.05f, 0.1f);
  lay(W_NOISE).env(0.01f, 0.03f, 0.25f, 2).bp(1500.0f, 500.0f, 0.9f, 0.25f).gain(1.0f);
  lay(W_SNOISE).hz(1800.0f).vib(13.0f, 4.0f).env(0.02f, 0.05f, 0.2f, 2).bp(900.0f, 700.0f, 2.0f).gain(0.5f);
  lay(W_SINE).env(0.003f, 0.01f, 0.12f, 2).hz(220.0f, 380.0f, 0.08f, P_OUT).gain(0.4f);
  lay(W_PULSE).at(0.08f).width(0.2f).hz(70.0f, 140.0f, 0.7f, P_IN).env(0.55f, 0.12f, 0.05f, 2).bp(900.0f, 1800.0f, 2.0f, 0.7f).gain(0.7f);
  lay(W_SINE).at(0.1f).hz(500.0f, 1600.0f, 0.7f, P_IN).env(0.55f, 0.1f, 0.05f, 2).vib(22.0f, 0.4f).gain(0.16f);
  lay(W_CRACK).at(0.15f).hz(25.0f, 120.0f, 0.6f, P_IN).env(0.5f, 0.1f, 0.05f, 2).bp(3000.0f, 3000.0f, 1.3f).gain(0.45f);

  // the eel's bolt along its lane: the crack of the lightning ("KRAK"), a zap that falls, the snap of the air, the boom and a
  // short rumble of thunder, the buzz of the current and the sizzle it leaves in the air
  defsnd(S[SND_EEL_BOLT], "anguilla_fulmine", -11.0f, PR_HIGH, 2, 0.04f, 0.1f);
  lay(W_CRACK).env(0.001f, 0.04f, 0.15f, 2).hz(1500.0f, 300.0f).bp(2600.0f, 1800.0f, 1.2f).gain(1.1f);
  lay(W_SAW).env(0.001f, 0.03f, 0.2f, 2).hz(1400.0f, 180.0f, 0.2f, P_OUT).bp(2000.0f, 700.0f, 1.8f, 0.2f).gain(1.0f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.09f, 2).bp(2800.0f, 1700.0f, 0.8f).gain(0.6f);
  lay(W_SINE).env(0.001f, 0.01f, 0.2f, 2).hz(160.0f, 55.0f, 0.15f, P_OUT).gain(0.4f);
  lay(W_PULSE).width(0.3f).env(0.002f, 0.12f, 0.2f, 2).hz(120.0f, 90.0f).bp(1500.0f, 1100.0f, 1.5f).gain(0.6f);
  lay(W_SNOISE).at(0.03f).hz(4400.0f).env(0.01f, 0.05f, 0.3f, 2).bp(2400.0f, 1700.0f, 1.0f).gain(0.4f);
  lay(W_NOISE).at(0.04f).env(0.03f, 0.05f, 0.35f, 2).lp(400.0f, 150.0f, 0.8f).gain(0.45f);

  // a wind jellyfish stings (in a swarm, one at a time on each hero): a little electric "tzk" with its buzz, and the soft
  // body of the jellyfish wobbling away ("bloop"), with a glassy glint. Short and soft, never the same twice
  defsnd(S[SND_JELLY_STING], "medusa_puntura", -15.0f, PR_MID, 3, 0.1f, 0.06f);
  lay(W_CRACK).env(0.001f, 0.02f, 0.05f, 2).hz(1200.0f, 300.0f).bp(3200.0f, 2600.0f, 1.4f).gain(1.2f);
  lay(W_PULSE).width(0.25f).env(0.001f, 0.03f, 0.06f, 2).hz(180.0f, 150.0f).bp(1700.0f, 1300.0f, 1.6f).gain(0.6f);
  lay(W_SINE).at(0.02f).env(0.004f, 0.01f, 0.12f, 2).hz(620.0f, 340.0f, 0.1f, P_OUT).vib(18.0f, 0.8f).gain(0.3f);
  lay(W_SINE).env(0.001f, 0.0f, 0.06f, 3).hz(1450.0f, 1300.0f).gain(0.18f);

  // a cloud whale blows its fan of wind (and the storm whale comes up out of the clouds): a geyser of air from its blowhole
  // ("PFFFHHOOOH", a rush that sweeps down), the spray hissing, the deep roar of its breath and its voice under it, a moan
  // that sinks; the thump of the blowhole opening
  defsnd(S[SND_WHALE_BLOW], "balena_soffio", -10.0f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_SNOISE).hz(5000.0f).env(0.03f, 0.12f, 0.55f, 2).bp(1600.0f, 600.0f, 0.9f, 0.7f).ccurve(P_OUT).gain(1.6f);
  lay(W_SNOISE).hz(4500.0f).env(0.05f, 0.1f, 0.6f, 2).bp(2600.0f, 2000.0f, 1.0f).gain(0.5f);
  lay(W_NOISE).env(0.04f, 0.15f, 0.5f, 2).lp(450.0f, 200.0f, 0.9f).gain(0.6f);
  lay(W_SAW).env(0.08f, 0.2f, 0.5f, 2).hz(95.0f, 72.0f, 0.8f).bp(500.0f, 420.0f, 3.0f).vib(4.0f, 0.3f).gain(0.45f);
  lay(W_SINE).env(0.08f, 0.2f, 0.5f, 2).hz(95.0f, 72.0f, 0.8f).gain(0.35f);
  lay(W_SINE).env(0.002f, 0.01f, 0.1f, 2).hz(180.0f, 70.0f, 0.08f, P_OUT).gain(0.5f);

  // the storm whale dives into the clouds: it sings as it goes (a whale call that rises and then sinks, with its voice in
  // two formants), the clouds close over it with a soft heavy "whumf" and a thump, and a hiss as it sinks out of sight
  defsnd(S[SND_WHALE_DIVE], "balena_tuffo", -11.0f, PR_HIGH, 1, 0.03f, 0.3f);
  lay(W_SAW).env(0.15f, 0.25f, 0.3f, 2).hz(180.0f, 300.0f, 0.4f, P_OUT).bp(700.0f, 900.0f, 2.5f).vib(5.0f, 0.25f, 0.2f).gain(0.5f);
  lay(W_SAW).at(0.55f).env(0.05f, 0.2f, 0.6f, 2).hz(300.0f, 110.0f, 0.8f, P_IN).bp(900.0f, 500.0f, 2.5f).vib(5.0f, 0.3f).gain(0.5f);
  lay(W_SINE).env(0.15f, 0.25f, 0.3f, 2).hz(180.0f, 300.0f, 0.4f, P_OUT).vib(5.0f, 0.25f, 0.2f).gain(0.25f);
  lay(W_SINE).at(0.55f).env(0.05f, 0.2f, 0.6f, 2).hz(300.0f, 110.0f, 0.8f, P_IN).vib(5.0f, 0.3f).gain(0.25f);
  lay(W_NOISE).at(0.35f).env(0.05f, 0.1f, 0.6f, 2).lp(1600.0f, 250.0f, 0.9f, 0.7f).gain(1.0f);
  lay(W_SINE).at(0.35f).env(0.01f, 0.05f, 0.45f, 2).hz(110.0f, 45.0f, 0.4f, P_OUT).gain(0.6f);
  lay(W_SNOISE).at(0.4f).hz(3500.0f).env(0.1f, 0.2f, 0.6f, 2).bp(1800.0f, 700.0f, 1.0f).gain(0.4f);

  // a thunder (every bolt of the Spot, of Nembo's rain, the stomp of the thunder ram: often, and several together): the crack
  // and the snap of the air, the boom and a short roll that rumbles away, a little different every time (its crackle and
  // its pitch). Short: six of them come in 1.2 s with Nembo's rain
  defsnd(S[SND_THUNDER], "tuono", -11.0f, PR_HIGH, 3, 0.08f, 0.06f);
  lay(W_CRACK).env(0.001f, 0.015f, 0.06f, 2).hz(2500.0f, 600.0f).bp(2400.0f, 1500.0f, 1.0f).gain(1.3f);
  lay(W_NOISE).env(0.001f, 0.005f, 0.08f, 3).bp(2200.0f, 900.0f, 0.8f).gain(0.8f);
  lay(W_SINE).env(0.002f, 0.02f, 0.35f, 2).hz(110.0f, 42.0f, 0.3f, P_OUT).gain(0.55f);
  lay(W_NOISE).at(0.02f).env(0.02f, 0.05f, 0.55f, 2).lp(700.0f, 220.0f, 0.9f, 0.5f).gain(1.0f);
  lay(W_CRACK).at(0.04f).hz(30.0f, 10.0f, 0.5f).env(0.02f, 0.05f, 0.5f, 2).lp(500.0f, 250.0f, 0.8f).gain(1.2f);
  lay(W_NOISE).at(0.01f).env(0.005f, 0.02f, 0.3f, 2).bp(520.0f, 320.0f, 1.2f).gain(1.0f);

  // blocks of ice (thrown by the Spot, and where each one lands): the crunch and the crack of the ice, the thud, the shards
  // tinkling on the rock, two glassy rings that fade and the hiss of the ice dust
  defsnd(S[SND_ICE_DEBRIS], "ghiaccio", -12.0f, PR_MID, 3, 0.06f, 0.08f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.12f, 2).bp(1800.0f, 700.0f, 0.9f).gain(1.0f);
  lay(W_CRACK).env(0.001f, 0.03f, 0.1f, 2).hz(800.0f, 200.0f).bp(2500.0f, 1800.0f, 1.2f).gain(1.0f);
  lay(W_SINE).env(0.002f, 0.01f, 0.15f, 2).hz(150.0f, 60.0f, 0.1f, P_OUT).gain(0.6f);
  lay(W_GRAIN).at(0.02f).hz(1800.0f, 3600.0f).grain(90.0f, 0.03f).env(0.01f, 0.06f, 0.35f, 2).gain(0.3f);
  lay(W_FM).env(0.001f, 0.0f, 0.4f, 2).hz(2093.0f).fm(2.76f, 1.2f, 0.2f).gain(0.12f);
  lay(W_FM).at(0.05f).env(0.001f, 0.0f, 0.3f, 2).hz(2637.0f).fm(3.11f, 1.0f, 0.1f).gain(0.08f);
  lay(W_SNOISE).at(0.02f).hz(4000.0f).env(0.01f, 0.05f, 0.25f, 2).bp(2200.0f, 1800.0f, 1.2f).gain(0.3f);

  // the Great Red Spot roars (as it attacks, at 2/3 and 1/3 of its health, when it is beaten): a hurricane alive, a huge low
  // voice ("OHHHRR") in two formants with its rough, slow tremble, the wind roaring and turning round it, the howl of the
  // storm ringing, a thin scream of air high up, a crack of lightning and thunder rolling in its belly, the sub-bass under it
  defsnd(S[SND_SPOT_ROAR], "macchia_ruggito", -9.5f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_SPOT_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.25f, 0.85f, 3).hz(62.0f, 48.0f, 1.2f).lp(500.0f, 250.0f, 1.1f).vib(3.3f, 0.6f).gain(0.8f);
  lay(W_SAW).env(0.1f, 0.25f, 0.85f, 3).hz(62.0f, 48.0f, 1.2f).bp(900.0f, 600.0f, 2.5f).vib(3.3f, 0.6f).gain(0.5f);
  lay(W_SNOISE).hz(2400.0f).vib(2.2f, 5.0f).env(0.2f, 0.2f, 0.85f, 3).bp(500.0f, 900.0f, 0.9f).gain(1.0f);
  lay(W_NOISE).env(0.25f, 0.2f, 0.75f, 3).bp(700.0f, 1100.0f, 6.0f, 0.6f).gain(0.8f);
  lay(W_SINE).at(0.1f).env(0.3f, 0.2f, 0.6f, 2).hz(900.0f, 700.0f, 1.0f).vib(5.0f, 0.9f).gain(0.08f);
  lay(W_CRACK).at(0.2f).hz(25.0f).env(0.05f, 0.3f, 0.6f, 2).lp(400.0f, 200.0f, 0.8f).gain(1.0f);
  lay(W_CRACK).at(0.05f).env(0.001f, 0.02f, 0.08f, 2).hz(1500.0f, 500.0f).bp(2000.0f, 1400.0f, 1.0f).gain(1.2f);
  lay(W_SINE).env(0.05f, 0.25f, 0.8f, 3).hz(45.0f, 35.0f, 1.0f).gain(0.5f);

  // the eye of the Spot opens (for 4 s: the shots now reach it): the clouds part with a rush that rises, a deep calm "whoom",
  // and in the calm a clear open chord (D and A, gliding up a fourth into place, then the bells of the octave and of the
  // fifth above), glittering
  defsnd(S[SND_SPOT_EYE], "macchia_occhio", -11.0f, PR_TOP, 1, 0.03f, 0.3f);
  lay(W_NOISE).env(0.4f, 0.1f, 0.5f, 2).bp(300.0f, 2400.0f, 1.4f, 0.6f).ccurve(P_IN).gain(0.9f);
  lay(W_SINE).env(0.25f, 0.1f, 0.5f, 2).hz(70.0f, 110.0f, 0.5f).gain(0.22f);
  lay(W_TRI).at(0.3f).env(0.15f, 0.2f, 0.6f, 2).hz(220.0f, 293.66f, 0.2f, P_OUT).vib(5.0f, 0.1f, 0.3f).gain(0.36f);
  lay(W_TRI).at(0.35f).env(0.12f, 0.2f, 0.6f, 2).hz(329.63f, 440.0f, 0.2f, P_OUT).vib(5.3f, 0.1f, 0.3f).gain(0.28f);
  lay(W_FM).at(0.45f).env(0.05f, 0.1f, 0.7f, 2).hz(587.33f).fm(2.0f, 0.6f, 0.1f).gain(0.2f);
  lay(W_FM).at(0.5f).env(0.02f, 0.05f, 0.7f, 2).hz(880.0f).fm(3.0f, 0.8f, 0.1f).gain(0.12f);
  lay(W_GRAIN).at(0.35f).hz(1800.0f, 4000.0f).grain(50.0f, 0.04f).env(0.1f, 0.2f, 0.6f, 2).gain(0.2f);

  // Nembo's bolt (one every 14 frames while R1 is held), which jumps from monster to monster: three quick crackling zaps
  // ("dzz-dzz-dzzk"), each a buzz of current a little lower than the one before, the crackle on each, the body of the bolt
  // and the puff of his cloud. Short and light, never quite the same
  defsnd(S[SND_NEMBO_SHOT], "nembo_fulmine", -15.0f, PR_MID, 3, 0.06f, 0.05f);
  {
    const float t[3] = { 0.0f, 0.035f, 0.07f }, f[3] = { 260.0f, 220.0f, 185.0f }, c[3] = { 2200.0f, 1900.0f, 1600.0f };
    for (int k = 0; k < 3; ++k) {
      lay(W_PULSE).at(t[k]).width(0.2f).env(0.001f, 0.025f, 0.035f, 2).hz(f[k], f[k] * 0.9f).bp(c[k], c[k] * 0.8f, 1.5f).gain(0.9f);
      lay(W_CRACK).at(t[k]).env(0.001f, 0.01f, 0.03f, 2).hz(1500.0f).bp(c[k] * 1.15f, c[k], 1.3f).gain(0.6f);
    }
  }
  lay(W_SINE).env(0.001f, 0.01f, 0.08f, 2).hz(420.0f, 200.0f, 0.08f, P_OUT).gain(0.15f);
  lay(W_NOISE).env(0.003f, 0.02f, 0.08f, 2).lp(1400.0f, 500.0f, 0.8f).gain(0.4f);

  // Nembo's rain of lightning (its six bolts come in 1.2 s, each with its thunder): the storm cloud gathering over the circle,
  // a rush of air and a rumble that swells, the rain hissing and pattering down, the hum of the charged air, and the bright
  // zing of the magic as it begins
  defsnd(S[SND_NEMBO_RAIN], "nembo_pioggia", -13.0f, PR_HIGH, 2, 0.03f, 0.2f);
  lay(W_NOISE).env(0.25f, 0.4f, 0.6f, 2).lp(300.0f, 500.0f, 0.9f).gain(0.8f);
  lay(W_SNOISE).hz(5000.0f).env(0.2f, 0.6f, 0.5f, 2).bp(2400.0f, 2400.0f, 0.9f).gain(0.45f);
  lay(W_GRAIN).hz(1200.0f, 3000.0f).grain(160.0f, 0.005f).env(0.15f, 0.6f, 0.5f, 2).gain(0.35f);
  lay(W_PULSE).width(0.3f).hz(98.0f).env(0.2f, 0.6f, 0.4f, 2).bp(1000.0f, 1000.0f, 2.0f).vib(6.0f, 0.2f).gain(0.3f);
  lay(W_NOISE).env(0.02f, 0.05f, 0.4f, 2).bp(600.0f, 1600.0f, 1.0f, 0.4f).gain(0.7f);
  lay(W_FM).env(0.002f, 0.0f, 0.5f, 2).hz(1174.66f).fm(2.0f, 1.0f, 0.1f).gain(0.12f);
}

// --- the tunes ---------------------------------------------------------------------------------------
// PLACEHOLDER: all four the same (soft lead, warm pad, glass arpeggio, soft bass, light drums): one bar of intro, then
// eight bars in a loop (from bar 2).

static void song_placeholder(SongSrc& s, const char* name) {
  src_defaults(s);
  s.name = name; s.bpm = 96.0f; s.swing = 0.5f; s.loop = 1; s.key = 2; s.mode = M_DOR; s.gain = 0.66f;
  s.chords = "Dm | Dm | C | G | Dm | F | C | G | A |";
  s.lead = "r:16 | D5:4 F5:4 A5:8 | G5:4 E5:4 C5:8 | B4:4 D5:4 G5:8 | A5:4 F5:4 D5:8 | C5:4 F5:4 A5:8 |"
           "G5:4 E5:4 C5:8 | D5:4 G5:4 B5:8 | A5:8 E5:8 |";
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

static void song_fasce(SongSrc& s) { song_placeholder(s, "fasce"); }
static void song_aurore(SongSrc& s) { song_placeholder(s, "aurore"); }
static void song_ovale(SongSrc& s) { song_placeholder(s, "ovale"); }
static void song_macchia(SongSrc& s) { song_placeholder(s, "macchia"); }

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip.
static const CalEntry CAL[] = {
  { "raffica_arriva",      0x688F3E71u, 2.412206f,    0 },
  { "raffica_vento",       0xA2D98C5Eu, 0.8956843f,   0 },
  { "corrente",            0x11F5D251u, 0.9462589f,   0 },
  { "ariete_zoccolo",      0x3C0E5E6Fu, 0.8287966f,   0 },
  { "ariete_carica",       0x8440C355u, 1.33723f,     0 },
  { "anguilla_esce",       0x8BB60480u, 0.9425313f,   0 },
  { "anguilla_fulmine",    0x3074446Eu, 1.694379f,    0 },
  { "medusa_puntura",      0x26F6B527u, 0.85248f,     0 },
  { "balena_soffio",       0x770616C9u, 1.969593f,    0 },
  { "balena_tuffo",        0x93C6F28Du, 1.242988f,    0 },
  { "tuono",               0xC6A37D0Du, 1.390346f,    0 },
  { "ghiaccio",            0xEE54B5E2u, 1.166373f,    0 },
  { "macchia_ruggito",     0x3F5659FFu, 1.986856f,    0 },
  { "macchia_occhio",      0xA19FF319u, 1.036726f,    0 },
  { "nembo_fulmine",       0x9880BBD3u, 1.04033f,     0 },
  { "nembo_pioggia",       0x8C2C6C03u, 0.81003f,     0 },
};

void sounds_giove(SoundFile& f) {
  f.name = "sounds/giove.cpp";
  define_sounds(f.snd);
  f.song[MUS_FASCE] = song_fasce;
  f.song[MUS_AURORE] = song_aurore;
  f.song[MUS_OVALE] = song_ovale;
  f.song[MUS_MACCHIA] = song_macchia;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

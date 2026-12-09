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

// --- the tunes (original compositions): see the notation at the title tune (sounds/comune.cpp) ----
// Four characters for the giant of the storms: the belts are the flight over the clouds, open and wide; the aurora is the
// cold glittering pole under the dark sky; the white oval is a storm that turns, mysterious; the Great Red Spot is the
// storm itself, the fight with the hurricane. What they share: the call of Jupiter that opens each one and comes back in
// its break (the fifth that leaps up to the tonic, a step higher, and down to the leading tone: wide as the sky), the wind
// (arpeggios that undulate or turn), the thunder (the timpani far below, the big gong) and the ice (glass and bells).

static void song_fasce(SongSrc& s) {
  // F major with the B natural of the lydian (G over F, G over B: the light), 108 BPM: Le Fasce, the bands of clouds of
  // Jupiter seen from above, the flight over them. Open and wide: the bass and the drums in a broad half time, the harp of
  // the wind (the zither rolled on the beats), the warm pad of the clouds (it parts at the end of every phrase), the glass
  // flickering like the sun on them, the timpani rolling like a thunder far below. Intro (the sky opens, the thunder far
  // away, the call of Jupiter), A (the reed flute soars: a theme that climbs on the chord), A' (the horn takes it, the horns
  // an octave below), B (the open sky: G minor, C, A minor, D minor, the lead high with the horns in harmony), break (the
  // clouds alone, the call again), A'' (the flute with the horns, ending as the call ends). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "fasce"; s.bpm = 108.0f; s.swing = 0.5f; s.loop = 4; s.key = 5; s.mode = M_MAJ; s.gain = 0.85f;
  s.chords =
    "F | G/F | F | Csus4 C |"
    "F | C/E | Dm7 | Bb | F/A | G/B | Bbmaj7 | Csus4 C |"
    "F | C/E | Dm7 | Bb | F/A | G/B | Bbmaj7 | Csus4 C |"
    "Gm7 | C | Am7 | Dm | Bbmaj7 | C/Bb | Am7 | Csus4 C |"
    "F | G/F | F | Csus4 C |"
    "F | C/E | Dm7 | Bb | F/A | G/B | Bbmaj7 | Csus4 C |";
  s.lead =
    // intro: the sky opens, then the call of Jupiter
    "r:16 | r:16 | r:8 'C5:4 'F5:4 | G5:6 A5:2 E5:8 |"
    // A: the flute soars
    "C5:4 F5:4 A5:6 G5:2 | G5:4 E5:4 C5:8 | D5:4 F5:4 A5:4 C6:4 | Bb5:6 A5:2 F5:8 |"
    "A5:4 C6:4 F6:6 E6:2 | D6:4 B5:4 G5:8 | A5:4 Bb5:4 D6:4 F5:4 | G5:8 E5:4 C5:4 |"
    // A': the horn
    "C5:3 F5:1 A5:4 C6:6 Bb5:2 | G5:6 A5:2 G5:4 E5:4 | F5:4 A5:4 D6:4 C6:4 | D6:6 C6:2 Bb5:8 |"
    "C6:4 A5:4 F5:6 G5:2 | B5:4 G5:4 D6:8 | A5:4 F5:4 D5:4 F5:4 | G5:6 F5:2 E5:4 G5:4 |"
    // B: the open sky
    "G5:8 Bb5:4 D6:4 | E6:8 C6:4 G5:4 | A5:6 B5:2 C6:4 E6:4 | F6:8 D6:4 A5:4 |"
    "D6:6 C6:2 Bb5:4 F5:4 | E6:6 D6:2 C6:4 G5:4 | C6:4 A5:4 E5:4 G5:4 | F5:4 G5:4 C6:8 |"
    // break: the clouds alone, then the call again
    "r:16 | r:16 | r:8 'C5:4 'F5:4 | G5:6 A5:2 E5:8 |"
    // A'': the flute with the horns, to the end of the call again
    "C5:4 F5:4 A5:6 G5:2 | G5:4 E5:4 C5:8 | D5:4 F5:4 A5:4 C6:4 | Bb5:6 A5:2 F5:8 |"
    "A5:4 C6:4 F6:6 E6:2 | D6:4 B5:4 G5:8 | A5:4 Bb5:4 D6:4 F5:4 | G5:6 A5:2 E5:8 |";
  s.tc[T_LEAD] = tcfg(I_NEY, 0.4f, 0.0f, 0.3f, 0.92f, 0);          // the reed flute: the wind
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_BUCCINA, 0.4f, 0.05f, 0.3f, 0.9f, 0);             // the horn: the open sky
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.2f, -0.25f, 0.25f, 0.9f, 0);
  s.harm = ".... ........ oooooooo tttttttt .... ttttttt.";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.85f, 36);
  s.pat[0][0] = "1-------5---8---";      // broad
  s.pat[0][1] = "1---------------";      // intro and break: held
  s.pat[0][2] = "1-----5-8-----5-";      // B: it moves
  s.arr[0] = "bbbb aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaab";
  s.tc[T_CHORD] = tcfg(I_GUZHENG, 0.12f, 0.3f, 0.35f, 0.9f, 55);   // the harp of the wind: rolled
  s.tc[T_CHORD].strum = 0.035f;
  s.pat[1][0] = "x-------x-------";
  s.pat[1][1] = "x-------x---x---";      // B
  s.arr[1] = "aaaa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.13f, -0.2f, 0.25f, 1.0f, 53);      // the clouds
  s.pat[2][0] = "x---------------";
  s.pat[2][1] = "x-------........";      // the end of a phrase: the clouds part (and the next one starts afresh)
  s.arr[2] = "aaab aaaaaaab aaaaaaab aaaaaaab aaab aaaaaaab";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.16f, 0.35f, 0.45f, 0.85f, 65);    // the sun on the clouds
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0-2-1-3-2-4-3-1-";
  s.pat[3][1] = "0.2.4.5.6.5.4.2.";      // B: wider
  s.arr[3] = "..aa aaaaaaaa ........ bbbbbbbb aaaa aaaaaaaa";
  // kick, military snare, hi-hat, open hi-hat, dark cymbal, timpani (C, A, F: the thunder far below), handclaps
  const int dk[ND] = { I_KICK, I_SNARE_MIL, I_HAT, I_OHAT, I_CYMBAL, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.42f, 0.26f, 0.08f, 0.08f, 0.16f, 0.3f, 0.16f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, -0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.059f; s.tom[1] = 0.891f; s.tom[2] = 0.707f;
  s.drum[0][DK_KICK] = "x... ...x ..x. ...."; s.drum[0][DK_SNARE] = ".... .... x... ....";  // A: a broad half time
  s.drum[0][DK_HAT] = "..x. ..x. ..x. ..x.";
  s.drum[1][DK_KICK] = "x... ...x ..x. ...."; s.drum[1][DK_SNARE] = ".... .... x... ..x.";  // end of a phrase
  s.drum[1][DK_TOM] = ".... .... ...1 2.3."; s.drum[1][DK_HAT] = "..x. ..x. ..x. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_TOM] = "c... .... .... ....";  // intro: the thunder far below
  s.drum[3][DK_KICK] = "x... .... .... ...."; s.drum[3][DK_OHAT] = ".... .... x... ....";  // intro: the sky opens
  s.drum[4][DK_KICK] = "x... ..x. x... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";  // B: the open sky
  s.drum[4][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[4][DK_OHAT] = ".... .... .... ..x.";
  s.drum[5][DK_TOM] = "3... ..3. 3... ...."; s.drum[5][DK_KICK] = "x... .... x... ....";  // break: the clouds
  s.drum[6][DK_KICK] = "x... ...x ..x. ...."; s.drum[6][DK_SNARE] = ".... .... x... ....";  // a part begins
  s.drum[6][DK_HAT] = "..x. ..x. ..x. ..x."; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... ..x. x... ...."; s.drum[7][DK_SNARE] = ".... x... .... x...";  // B begins
  s.drum[7][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[7][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_CLAP] = "x... .... .... ....";
  s.darr = "cddb gaaaaaab gaaaaaab heeeeeeb fffb gaaaaaab";
  s.dly_mix = 0.3f; s.dly_fb = 0.4f;
}

static void song_aurore(SongSrc& s) {
  // G sharp minor, 76 BPM with a slow lilt: Le Aurore, the pole of Jupiter under the dark sky, where curtains of green and
  // blue light wave. Cold and glittering, slow: the drone holds G sharp and D sharp like the night, a soft pad glows with the
  // chords (sus2 and major sevenths: open and cold; it fades at the end of every phrase), the glass twinkles high in a long
  // echo, the finger cymbals and the rain stick shimmer, a small gong rises, the timpani roll far away at the end of every
  // phrase. The melody is a cold bamboo flute; the bell takes it in A' and the choir sings under it in B. Intro (the dark,
  // the gong, the call of Jupiter in minor), A (the flute: long notes on the chords), A' (the bell, glittering), B (the
  // aurora blazes: E, F sharp, the relative major, the choir an octave below), break (the night alone, the call again), A''
  // (the flute with the choir, ending as the call ends, on D sharp 7). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "aurore"; s.bpm = 76.0f; s.swing = 0.58f; s.loop = 4; s.key = 8; s.mode = M_MIN; s.gain = 1.08f;
  s.chords =
    "G#m | Emaj7 | G#m | D#sus4 D#7 |"
    "G#m | Emaj7 | Bsus2 | F#sus2 | G#m | Emaj7 | C#m7 | D#7 |"
    "G#m | Emaj7 | Bsus2 | F#sus2 | G#m | Emaj7 | C#m7 | D#7 |"
    "Emaj7 | F# | D#m7 | G#m | C#m7 | F# | Bmaj7 | D#sus4 D#7 |"
    "G#m | Emaj7 | G#m | D#sus4 D#7 |"
    "G#m | Emaj7 | Bsus2 | F#sus2 | G#m | Emaj7 | C#m7 | D#7 |";
  s.lead =
    // intro: the dark, then the call (G is the leading tone, F double sharp)
    "r:16 | r:16 | r:8 'D#5:4 'G#5:4 | A#5:6 B5:2 G5:8 |"
    // A: the cold flute
    "D#5:4 G#5:4 B5:6 A#5:2 | G#5:8 D#5:8 | F#5:4 C#5:4 B4:4 C#5:4 | C#5:12 r:4 |"
    "D#5:4 G#5:4 B5:4 D#6:4 | D#6:6 C#6:2 B5:8 | G#5:4 E5:4 C#5:4 E5:4 | A#5:4 G5:4 D#5:8 |"
    // A': the bell
    "G#5:4 B5:4 D#6:6 C#6:2 | B5:8 G#5:4 E5:4 | F#5:6 G#5:2 F#5:4 C#5:4 | G#5:8 r:4 F#5:4 |"
    "D#6:6 C#6:2 B5:4 G#5:4 | E6:8 D#6:4 B5:4 | C#6:4 G#5:4 E5:4 B4:4 | A#5:6 C#6:2 A#5:4 G5:4 |"
    // B: the aurora blazes
    "G#5:8 B5:4 D#6:4 | C#6:8 A#5:4 F#5:4 | F#5:6 A#5:2 C#6:4 D#6:4 | D#6:12 r:4 |"
    "E6:8 C#6:4 G#5:4 | C#6:6 A#5:2 F#5:8 | B5:4 D#6:4 A#5:6 F#5:2 | G#5:8 G5:8 |"
    // break: the night alone, then the call again
    "r:16 | r:16 | r:8 'D#5:4 'G#5:4 | A#5:6 B5:2 G5:8 |"
    // A'': the flute with the choir, to the end of the call again
    "D#5:4 G#5:4 B5:6 A#5:2 | G#5:8 D#5:8 | F#5:4 C#5:4 B4:4 C#5:4 | C#5:12 r:4 |"
    "D#5:4 G#5:4 B5:4 D#6:4 | D#6:6 C#6:2 B5:8 | G#5:4 E5:4 C#5:4 E5:4 | A#5:6 B5:2 G5:8 |";
  s.tc[T_LEAD] = tcfg(I_DIZI, 0.36f, 0.0f, 0.4f, 0.92f, 0);       // the cold flute
  s.tc[T_LEAD].glide = 0.07f;
  s.tl2 = tcfg(I_BELL, 0.34f, 0.12f, 0.45f, 0.95f, 0);             // the bell: the glitter of the aurora
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.13f, -0.25f, 0.4f, 0.95f, 0);    // the sky singing
  s.harm = ".... ........ ........ oooooooo .... ttttttt.";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.32f, 0.0f, 0.0f, 0.9f, 32);
  s.pat[0][0] = "1-------5-------";
  s.pat[0][1] = "1---------------";      // intro and break: the night
  s.pat[0][2] = "1-----5-8-----5-";      // B
  s.arr[0] = "bbbb aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaab";
  s.tc[T_CHORD] = tcfg(I_WARM, 0.12f, 0.2f, 0.35f, 1.0f, 56);     // the glow of the aurora
  s.pat[1][0] = "x---------------";
  s.pat[1][1] = "x-----------....";      // the end of a phrase: the glow fades (and the next one starts afresh)
  s.arr[1] = ".... aaaaaaab aaaaaaab aaaaaaab .... aaaaaaab";
  s.tc[T_PAD] = tcfg(I_DRONE, 0.11f, -0.15f, 0.1f, 1.0f, 44);     // the dark sky: G sharp and D sharp held
  s.tc[T_PAD].pedal = 1;
  s.pat[2][0] = "x---------------";
  s.pat[2][1] = "x-------........";      // the night takes a breath before A and A'' (they start afresh)
  s.arr[2] = "aaab aaaaaaaa aaaaaaaa aaaaaaaa aaab aaaaaaab";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.35f, 0.5f, 0.85f, 70);     // the stars twinkling
  s.tc[T_ARP].ring = 1;
  s.pat[3][0] = "0..2..1..3..2...";
  s.pat[3][1] = "0.2.1.3.2.4.3.5.";      // B: the light climbs
  s.arr[3] = "aaaa aaaaaaaa aaaaaaaa bbbbbbbb aaaa aaaaaaaa";
  // kick (a slow heartbeat), wooden rim, finger cymbals (the stars), rain stick (the shimmer of the aurora), small gong (it
  // rises), timpani (D sharp, B, G sharp: a thunder far away), wood block (the ice cracking)
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_ZILLS, I_RAINSTICK, I_GONG, I_TIMPANI, I_BLOCK };
  const float dv[ND] = { 0.38f, 0.16f, 0.13f, 0.16f, 0.16f, 0.26f, 0.1f };
  const float dp[ND] = { 0.0f, -0.15f, 0.3f, -0.3f, 0.2f, -0.05f, 0.25f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.26f; s.tom[1] = 1.0f; s.tom[2] = 0.841f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_HAT] = ".... x... .... x...";  // A: the heartbeat, the stars
  s.drum[0][DK_OHAT] = "x... .... .... ....";
  s.drum[1][DK_KICK] = "x... .... x... ..x."; s.drum[1][DK_HAT] = ".... x... .... x...";  // end of a phrase: the thunder
  s.drum[1][DK_TOM] = ".... .... ..2. cccc"; s.drum[1][DK_OHAT] = "x... .... .... x...";  // rolls far away

  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";  // intro: the dark, the gong
  s.drum[3][DK_KICK] = "x... .... .... ...."; s.drum[3][DK_OHAT] = "x... .... .... ....";  // intro: the heartbeat
  s.drum[3][DK_CLAP] = ".... .... ..x. ....";
  s.drum[4][DK_KICK] = "x... ..x. x... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";  // B: the aurora blazes
  s.drum[4][DK_HAT] = "..x. ..x. ..x. ..x."; s.drum[4][DK_OHAT] = "x... .... .... ....";
  s.drum[5][DK_TOM] = "3... .... 2... ...."; s.drum[5][DK_OHAT] = "x... .... .... ....";  // break: the night alone
  s.drum[5][DK_CLAP] = ".... ..x. .... ..x.";
  s.drum[6][DK_CRASH] = "x... .... .... ...."; s.drum[6][DK_KICK] = "x... .... x... ....";  // a part begins: the gong
  s.drum[6][DK_HAT] = ".... x... .... x...";
  s.drum[7][DK_CRASH] = "x... .... .... ...."; s.drum[7][DK_KICK] = "x... ..x. x... ....";  // B begins
  s.drum[7][DK_SNARE] = ".... x... .... x..."; s.drum[7][DK_HAT] = "..x. ..x. ..x. ..x.";
  s.darr = "cddb gaaaaaab gaaaaaab heeeeeeb fffb gaaaaaab";
  s.dly_mix = 0.38f; s.dly_fb = 0.5f;
}

static void song_ovale(SongSrc& s) {
  // B flat harmonic minor, 120 BPM: L'Ovale Bianco, the white storm that turns among the islands. Swirling and mysterious:
  // the marimba spins in threes against the four of the bar (the vortex), the bass turns on 3 + 3 + 2, the toms go round
  // from one side to the other, the rattle hisses like the ice in the wind; the chords are those of the harmonic minor that
  // hide where they go (D flat augmented, G flat, the half-diminished C), the big gong is the depth of the storm. The melody
  // is an ocarina that turns on itself; the fiddle takes it in A', the choir sings in the mist in B. Intro (the gong, the
  // vortex starts, the call of Jupiter), A (the ocarina), A' (the fiddle, with a trill), B (the eye of the storm: E flat
  // minor, the augmented chord held, the half-diminished, the zither and the toms circling), break (the vortex alone, the
  // call again), A'' (the ocarina with the choir, to the turnaround on F7). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "ovale"; s.bpm = 120.0f; s.swing = 0.5f; s.loop = 4; s.key = 10; s.mode = M_HMIN; s.gain = 0.67f;
  s.chords =
    "Bbm | Gbmaj7 | Bbm | F7 |"
    "Bbm | Gb | Ebm | F | Bbm | Dbaug | Gbmaj7 | F7 |"
    "Bbm | Gb | Ebm | F | Bbm | Dbaug | Gbmaj7 | F7 |"
    "Ebm | Bbm | Gbmaj7 | Dbaug | Ebm | Cm7b5 | Gbmaj7 | F7 |"
    "Bbm | Gbmaj7 | Bbm | F7 |"
    "Bbm | Gb | Ebm | F | Bbm | Dbaug | Gbmaj7 | F7 |";
  s.lead =
    // intro: the gong, the vortex, then the call
    "r:16 | r:16 | r:8 'F5:4 'Bb5:4 | C6:6 Db6:2 A5:8 |"
    // A: the ocarina turns on itself
    "F5:2 Gb5:2 F5:4 Db5:4 Bb4:4 | Bb4:4 Db5:4 Gb5:6 F5:2 | Eb5:4 Gb5:4 Bb5:6 A5:2 | A5:6 C6:2 A5:4 F5:4 |"
    "Bb5:4 Db6:4 Bb5:2 C6:2 Bb5:2 A5:2 | A5:8 F5:4 Db5:4 | F5:6 Gb5:2 Bb5:4 Db6:4 | C6:4 A5:4 Eb5:4 C5:4 |"
    // A': the fiddle
    "~F5:6 Db5:2 Bb4:8 | Db5:4 Gb5:4 Bb5:8 | Gb5:6 F5:2 Eb5:8 | C5:4 F5:4 A5:8 |"
    "Db6:6 C6:2 Bb5:4 F5:4 | F5:4 A5:4 Db6:8 | Bb5:6 A5:2 Gb5:4 F5:4 | Eb5:4 F5:4 A5:4 C6:4 |"
    // B: the eye of the storm
    "Bb5:8 Gb5:4 Eb5:4 | F5:6 Gb5:2 F5:4 Db5:4 | Db6:8 Bb5:4 F5:4 | A5:12 r:4 |"
    "Gb5:4 Bb5:4 Eb6:6 Db6:2 | C6:6 Bb5:2 Gb5:4 Eb5:4 | Db6:4 Bb5:4 F5:6 Gb5:2 | A5:4 C6:4 Eb6:8 |"
    // break: the vortex alone, then the call again
    "r:16 | r:16 | r:8 'F5:4 'Bb5:4 | C6:6 Db6:2 A5:8 |"
    // A'': the ocarina with the choir, to the turnaround
    "F5:2 Gb5:2 F5:4 Db5:4 Bb4:4 | Bb4:4 Db5:4 Gb5:6 F5:2 | Eb5:4 Gb5:4 Bb5:6 A5:2 | A5:6 C6:2 A5:4 F5:4 |"
    "Bb5:4 Db6:4 Bb5:2 C6:2 Bb5:2 A5:2 | A5:8 F5:4 Db5:4 | F5:6 Gb5:2 Bb5:4 Db6:4 | C6:4 A5:4 Eb5:4 C5:4 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.42f, 0.0f, 0.35f, 0.92f, 0);   // the ocarina: the voice of the white storm
  s.tc[T_LEAD].glide = 0.08f;
  s.tl2 = tcfg(I_ERHU, 0.3f, 0.1f, 0.35f, 0.92f, 0);               // the fiddle
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.12f, -0.25f, 0.4f, 0.95f, 0);    // the choir in the mist
  s.harm = ".... ........ ........ oooooooo .... tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS, 0.25f, 0.0f, 0.0f, 0.75f, 34);
  s.pat[0][0] = "1--1--5-8--8--5-";      // it turns on 3 + 3 + 2
  s.pat[0][1] = "1---------------";      // intro and break
  s.pat[0][2] = "1--5--8-5--1--5-";      // B
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_QANUN, 0.1f, 0.25f, 0.35f, 0.9f, 55);    // the zither, rolled: the ice in the wind
  s.tc[T_CHORD].strum = 0.03f;
  s.pat[1][0] = "x-------x-------";
  s.arr[1] = ".... ........ ........ aaaaaaaa .... ........";
  s.tc[T_PAD] = tcfg(I_PAD, 0.08f, -0.2f, 0.3f, 1.0f, 50);        // the white mist
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa aaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.15f, 0.3f, 0.3f, 0.9f, 58);     // the vortex: threes against the four of the bar
  s.pat[3][0] = "0120 1201 2012 0123";
  s.pat[3][1] = "0..1..2..1..0..2";      // intro and break: it starts turning
  s.pat[3][2] = "2102 1021 0210 2103";   // B: the other way round
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  // kick, wooden rim, rattle (the ice in the wind), rain stick, big gong (the depth of the storm), toms (high, mid, low: they
  // go round from one side to the other), wood block
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_TOM, I_BLOCK };
  const float dv[ND] = { 0.36f, 0.2f, 0.12f, 0.16f, 0.2f, 0.24f, 0.12f };
  const float dp[ND] = { 0.0f, -0.15f, 0.3f, -0.3f, 0.0f, 0.0f, 0.2f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = false;
  s.tom[0] = 1.335f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = "...x ..x. ...x ..x.";  // A: the vortex
  s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[1][DK_KICK] = "x... .... x... ...."; s.drum[1][DK_SNARE] = "...x ..x. ...x ....";  // end of a phrase
  s.drum[1][DK_TOM] = ".... .... 1.2. 3.2."; s.drum[1][DK_HAT] = "x.xx x.xx x... ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";  // intro: the gong
  s.drum[3][DK_KICK] = "x... .... .... ...."; s.drum[3][DK_HAT] = "x.xx x.xx x.xx x.xx";  // intro: it starts turning
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_TOM] = "1.2. 3.2. 1.2. 3.2.";  // B: the toms go round
  s.drum[4][DK_HAT] = "x.x. x.x. x.x. x.x."; s.drum[4][DK_CLAP] = ".... x... .... x...";
  s.drum[5][DK_OHAT] = "x... .... .... ...."; s.drum[5][DK_TOM] = "1... 2... 3... ....";  // break: the vortex alone
  s.drum[5][DK_KICK] = "x... .... .... ....";
  s.drum[6][DK_CRASH] = "x... .... .... ...."; s.drum[6][DK_KICK] = "x... .... x... ....";  // a part begins
  s.drum[6][DK_SNARE] = "...x ..x. ...x ..x."; s.drum[6][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[7][DK_CRASH] = "x... .... .... ...."; s.drum[7][DK_KICK] = "x... .... x... ....";  // B begins
  s.drum[7][DK_TOM] = "1.2. 3.2. 1.2. 3.2."; s.drum[7][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.darr = "cddb gaaaaaab gaaaaaab heeeeeeb fffb gaaaaaab";
  s.dly_mix = 0.32f; s.dly_fb = 0.42f;
}

static void song_macchia(SongSrc& s) {
  // G minor, 160 BPM: La Grande Macchia Rossa, the storm itself, the fight with the hurricane. Fast and heavy, all rotation:
  // the strings whirl in threes against the four of the bar, the bass, the kick and the stabs turn on 3 + 3 + 2, the timpani
  // are the thunder and the big gong strikes with them; A flat over G is the storm on the horizon. Its theme on the boss lead
  // spins round and round (a turn of eighths that falls from G to E flat to C) and climbs; the heroes answer on the horn, in
  // B flat, with the horns under them. Intro (the storm on the horizon, the alarm: the call of Jupiter in eighths), A (the
  // Spot turns), A' (the heroes answer), B (in the eye: E flat, F, D minor, the lead high and wide, the strings climbing in
  // waves), break (the thunder alone, then the roll), A'' (the Spot again, everything together). 40 bars, loop from bar 5.
  src_defaults(s);
  s.name = "macchia"; s.bpm = 160.0f; s.swing = 0.5f; s.loop = 4; s.key = 7; s.mode = M_MIN; s.gain = 0.81f;
  s.chords =
    "Gm | Ab/G | Gm | D7 |"
    "Gm | Eb | Cm | D | Gm | Bb | Ab | D7 |"
    "Bb | F | Gm | Eb | Cm | F | D | D7 |"
    "Eb | F | Dm | Gm | Eb | F | Ab | D7 |"
    "Gm | Ab/G | Gm | D7 |"
    "Gm | Eb | Cm | D | Gm | Bb | Ab | D7 |";
  s.lead =
    // intro: the storm on the horizon, then the alarm
    "r:16 | r:16 | !D5:2 G5:2 r:4 !D5:2 G5:2 r:4 | A5:6 Bb5:2 F#5:8 |"
    // A: the Spot turns
    "!G5:2 A5:2 Bb5:2 A5:2 G5:2 F#5:2 G5:2 D5:2 | Eb5:2 F5:2 G5:2 F5:2 Eb5:2 D5:2 Eb5:2 Bb4:2 |"
    "C5:2 D5:2 Eb5:2 D5:2 C5:2 Bb4:2 C5:2 G4:2 | D5:4 F#5:4 A5:4 D6:4 |"
    "!D6:2 C6:2 Bb5:2 C6:2 D6:2 Bb5:2 G5:4 | F5:2 G5:2 F5:2 D5:2 Bb4:4 D5:4 |"
    "Eb5:2 F5:2 Eb5:2 C5:2 Ab4:4 C5:4 | D5:2 F#5:2 A5:2 C6:2 D6:4 A5:4 |"
    // A': the heroes answer
    "D5:4 F5:4 Bb5:6 A5:2 | C6:4 A5:4 F5:8 | G5:4 Bb5:4 D6:6 C6:2 | Bb5:6 G5:2 Eb5:8 |"
    "Eb5:4 G5:4 C6:6 Bb5:2 | A5:4 C6:4 F5:8 | F#5:4 A5:4 D6:8 | C6:4 A5:4 F#5:4 D5:4 |"
    // B: in the eye of the storm
    "Bb5:8 G5:4 Eb6:4 | A5:8 C6:4 F6:4 | F6:6 E6:2 D6:4 A5:4 | D6:6 C6:2 Bb5:4 G5:4 |"
    "Eb6:6 D6:2 Bb5:4 G5:4 | F6:6 Eb6:2 C6:4 A5:4 | Eb6:4 C6:4 Ab5:4 C6:4 | D6:4 A5:4 F#5:4 C6:4 |"
    // break: the thunder alone, then the pick-up
    "r:16 | r:16 | r:8 !D5:2 G5:2 A5:2 Bb5:2 | A5:6 Bb5:2 F#5:8 |"
    // A'': the Spot again, everything together
    "!G5:2 A5:2 Bb5:2 A5:2 G5:2 F#5:2 G5:2 D5:2 | Eb5:2 F5:2 G5:2 F5:2 Eb5:2 D5:2 Eb5:2 Bb4:2 |"
    "C5:2 D5:2 Eb5:2 D5:2 C5:2 Bb4:2 C5:2 G4:2 | D5:4 F#5:4 A5:4 D6:4 |"
    "!D6:2 C6:2 Bb5:2 C6:2 D6:2 Bb5:2 G5:4 | F5:2 G5:2 F5:2 D5:2 Bb4:4 D5:4 |"
    "Eb5:2 F5:2 Eb5:2 C5:2 Ab4:4 C5:4 | D5:2 F#5:2 A5:2 C6:2 D6:4 A5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.44f, 0.0f, 0.18f, 0.8f, 0);   // the Spot
  s.tl2 = tcfg(I_BUCCINA, 0.42f, 0.05f, 0.3f, 0.9f, 0);            // the heroes
  s.larr = ".... ........ xxxxxxxx ........ .... ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.2f, -0.2f, 0.2f, 0.85f, 0);
  s.harm = ".... ........ tttttttt ........ .... oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.3f, 0.0f, 0.0f, 0.7f, 31);
  s.pat[0][0] = "1--1--1-8--8--5-";      // it turns: 3 + 3 + 2, twice
  s.pat[0][1] = "1---------------";      // intro and break
  s.pat[0][2] = "1.1.5.5.8.8.5.5.";      // B: it pumps
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa cccccccc bbbb aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.14f, 0.25f, 0.12f, 0.5f, 55);     // the gusts: dry stabs on 3 + 3 + 2
  s.pat[1][0] = "x..x..x.x..x..x.";
  s.pat[1][1] = "x.......x.......";      // B
  s.arr[1] = "..aa aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.1f, -0.2f, 0.25f, 1.0f, 52);         // the red sky of the storm
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ ........ aaaaaaaa aaaa ........";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.12f, 0.3f, 0.12f, 0.6f, 55);     // the hurricane: threes against four
  s.pat[3][0] = "0210 2102 1021 0210";
  s.pat[3][1] = "0123 2345 4567 6543";   // B: climbing in waves
  s.arr[3] = "..aa aaaaaaaa aaaaaaaa bbbbbbbb .... aaaaaaaa";
  // kick, snare, hi-hat, open hi-hat, crash, timpani (D, B flat, G: the thunder), big gong (the lightning strikes)
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_GONG_BIG };
  const float dv[ND] = { 0.45f, 0.3f, 0.08f, 0.07f, 0.15f, 0.32f, 0.18f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 0.944f; s.tom[2] = 0.794f;
  s.drum[0][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[0][DK_SNARE] = ".... x... .... x...";  // A: the storm turns
  s.drum[0][DK_HAT] = "xoxo xoxo xoxo xoxo";
  s.drum[1][DK_KICK] = "x..x ..x. x.x. x..."; s.drum[1][DK_SNARE] = ".... x... ..x. x.xx";  // end of a phrase
  s.drum[1][DK_HAT] = "xoxo xoxo xoxo x..."; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_CLAP] = "x... .... .... ....";  // the storm hits (intro, B)
  s.drum[2][DK_KICK] = "x... .... x... ...."; s.drum[2][DK_TOM] = "c... .... .... ....";
  s.drum[3][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[3][DK_TOM] = "3... ..3. 3... ..3.";  // intro: the thunder comes
  s.drum[4][DK_KICK] = "x... .... x... ...."; s.drum[4][DK_SNARE] = ".... .... x... ....";  // B: wide, in the eye
  s.drum[4][DK_OHAT] = "..x. ..x. ..x. ..x."; s.drum[4][DK_TOM] = ".... ..1. .... 2.3.";
  s.drum[5][DK_TOM] = "3... 3... 2... 1..."; s.drum[5][DK_CLAP] = "x... .... .... ....";  // break: the thunder alone
  s.drum[5][DK_KICK] = "x... .... x... ....";
  s.drum[6][DK_KICK] = "x..x ..x. x..x ..x."; s.drum[6][DK_SNARE] = ".... x... .... x...";  // a part begins
  s.drum[6][DK_HAT] = "..xo xoxo xoxo xoxo"; s.drum[6][DK_CRASH] = "x... .... .... ....";
  s.drum[7][DK_KICK] = "x... x... x.x. x..."; s.drum[7][DK_SNARE] = "rrrr rrrr RRRR RRRR";  // the roll into a part
  s.darr = "cddh gaaaaaab gaaaaaab ceeeeeeb fffh gaaaaaab";
  s.dly_mix = 0.18f; s.dly_fb = 0.28f;
}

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

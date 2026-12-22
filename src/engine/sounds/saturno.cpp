// Saturn (0.12): the sounds of the blocks of the rings that slide, of its monsters (ring skaters, ice slingers, shards of the rings,
// ice colossi), of the mini-bosses and of the Guardian of the Rings, and Anello's; the tunes of its maps (Gli Anelli, Encelado,
// L'Esagono) and of the arena of the Guardian (La Divisione di Cassini). The ids are in audio.h (block of Saturn), the
// instruments in audio_int.h. The fall into the dark between the rings plays the Moon's SND_CREVASSE.
#include "engine/audio_int.h"
#include <string.h>

// Saturn is ice: hard, bright, ringing. Its sounds are glass and steel on ice: blades that hiss and scrape, stones that crack, chips
// that tinkle, great blocks that grind and stop with a thud; under them the deep hum of the planet. Frequent ones short and a
// little different every time; what warns (a block about to slide, a skater that crouches, the colossus that raises its arms) is
// clear and comes before the blow; the Guardian booms like a glacier. Bodies above 200 Hz for the little speaker, weight below.
static void define_sounds(SDef* S) {
  // a block is about to slide (a second before it goes): the ice creaks and trembles, a low rumble grows, two clear pings
  defsnd(S[SND_SLIDE_WARN], "blocco_trema", -14.0f, PR_MID, 2, 0.04f, 0.2f);
  lay(W_CRACK).hz(24.0f, 60.0f).env(0.1f, 0.5f, 0.35f, 2).bp(1200.0f, 2200.0f, 1.6f, 0.9f).gain(0.9f);
  lay(W_NOISE).env(0.25f, 0.4f, 0.35f, 1).lp(240.0f, 520.0f, 0.8f, 0.9f).gain(0.9f);
  lay(W_SINE).at(0.05f).env(0.004f, 0.03f, 0.3f, 2).hz(1320.0f).gain(0.22f);
  lay(W_SINE).at(0.45f).env(0.004f, 0.03f, 0.35f, 2).hz(1760.0f).gain(0.22f);

  // a block stops at the end of its groove: a heavy thud, the ice cracks, chips scatter
  defsnd(S[SND_SLIDE_STOP], "blocco_ferma", -13.0f, PR_MID, 2, 0.05f, 0.15f);
  lay(W_SINE).env(0.002f, 0.03f, 0.2f, 2).hz(150.0f, 62.0f, 0.12f, P_OUT).gain(0.8f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.14f, 2).bp(700.0f, 380.0f, 1.0f, 0.12f).gain(1.0f);
  lay(W_GRAIN).at(0.02f).hz(2200.0f, 4800.0f).grain(90.0f, 0.006f).env(0.005f, 0.08f, 0.25f, 2).gain(0.3f);

  // a skater crouches (its lane marked): the blade bites the ice, a rising steel hiss
  defsnd(S[SND_SKATE_CROUCH], "pattini_piega", -14.0f, PR_MID, 2, 0.05f, 0.15f);
  lay(W_NOISE).env(0.02f, 0.06f, 0.12f, 2).bp(2600.0f, 1600.0f, 2.2f, 0.15f).gain(0.9f);
  lay(W_SNOISE).at(0.15f).hz(3800.0f).env(0.45f, 0.08f, 0.12f, 1).bp(1400.0f, 3200.0f, 2.4f, 0.6f).ccurve(P_IN).gain(0.8f);
  lay(W_TRI).at(0.2f).env(0.35f, 0.08f, 0.1f, 2).hz(660.0f, 1320.0f, 0.5f, P_IN).gain(0.12f);

  // the pass: a long slash of steel on ice going by
  defsnd(S[SND_SKATE_PASS], "pattini_passata", -11.5f, PR_HIGH, 2, 0.05f, 0.15f);
  lay(W_NOISE).env(0.01f, 0.18f, 0.3f, 2).bp(3400.0f, 1500.0f, 1.8f, 0.45f).ccurve(P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.005f, 0.05f, 0.25f, 2).bp(900.0f, 500.0f, 1.2f, 0.3f).gain(0.7f);
  lay(W_SAW).env(0.01f, 0.1f, 0.2f, 2).hz(1900.0f, 900.0f, 0.3f, P_OUT).bp(2200.0f, 1200.0f, 3.0f).gain(0.25f);

  // the sling turns over the head: three whooshes, faster and faster
  defsnd(S[SND_SLING_SWING], "fionda_gira", -15.0f, PR_LOW, 2, 0.06f, 0.1f);
  lay(W_NOISE).env(0.05f, 0.02f, 0.08f, 2).bp(500.0f, 900.0f, 2.0f, 0.12f).gain(0.9f);
  lay(W_NOISE).at(0.19f).env(0.04f, 0.02f, 0.07f, 2).bp(600.0f, 1100.0f, 2.0f, 0.1f).gain(1.0f);
  lay(W_NOISE).at(0.34f).env(0.03f, 0.02f, 0.07f, 2).bp(700.0f, 1400.0f, 2.0f, 0.09f).gain(1.1f);

  // the stone leaves the sling: a snap and a whistle going up
  defsnd(S[SND_SLING], "fionda_lancia", -13.0f, PR_MID, 3, 0.05f, 0.1f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.06f, 2).bp(2400.0f, 1400.0f, 1.4f).gain(0.9f);
  lay(W_SINE).at(0.01f).env(0.02f, 0.12f, 0.2f, 2).hz(700.0f, 1250.0f, 0.3f, P_OUT).vib(14.0f, 0.3f).gain(0.25f);
  lay(W_NOISE).at(0.02f).env(0.03f, 0.1f, 0.2f, 2).bp(1500.0f, 800.0f, 2.0f, 0.3f).gain(0.5f);

  // a shard darts: a quick glassy zing
  defsnd(S[SND_SHARD_DART], "scheggia_scatto", -15.0f, PR_LOW, 3, 0.08f, 0.08f);
  lay(W_SINE).env(0.002f, 0.03f, 0.12f, 2).hz(2100.0f, 1400.0f, 0.12f, P_OUT).gain(0.5f);
  lay(W_TRI).env(0.002f, 0.02f, 0.09f, 2).hz(3150.0f, 2100.0f, 0.12f, P_OUT).gain(0.2f);
  lay(W_NOISE).env(0.002f, 0.03f, 0.1f, 2).bp(4200.0f, 2600.0f, 1.8f).gain(0.4f);

  // the colossus raises its arms: a groan of ice, long and low, climbing
  defsnd(S[SND_COL_RAISE], "colosso_alza", -12.0f, PR_MID, 2, 0.04f, 0.25f);
  lay(W_SAW).env(0.2f, 0.3f, 0.3f, 2).hz(95.0f, 150.0f, 0.8f, P_IN).lp(520.0f, 900.0f, 1.6f, 0.8f).vib(6.0f, 1.2f).gain(0.6f);
  lay(W_CRACK).at(0.1f).hz(20.0f, 45.0f).env(0.1f, 0.4f, 0.3f, 2).bp(900.0f, 1700.0f, 1.5f, 0.8f).gain(0.9f);
  lay(W_NOISE).env(0.3f, 0.2f, 0.3f, 1).bp(420.0f, 760.0f, 1.4f, 0.8f).gain(0.6f);

  // the pound: fists of ice on ice
  defsnd(S[SND_COL_POUND], "colosso_pesta", -9.0f, PR_HIGH, 2, 0.04f, 0.2f);
  lay(W_SINE).env(0.001f, 0.04f, 0.32f, 2).hz(130.0f, 44.0f, 0.2f, P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.001f, 0.03f, 0.2f, 2).bp(620.0f, 320.0f, 0.9f, 0.2f).gain(1.1f);
  lay(W_NOISE).env(0.001f, 0.01f, 0.05f, 2).bp(2600.0f, 1600.0f, 1.0f).gain(0.8f);
  lay(W_GRAIN).at(0.03f).hz(1800.0f, 4200.0f).grain(120.0f, 0.007f).env(0.005f, 0.1f, 0.35f, 2).gain(0.35f);

  // the spikes come up along the crack: a run of sharp cracks
  defsnd(S[SND_ICE_SPIKES], "spuntoni", -11.0f, PR_HIGH, 2, 0.05f, 0.15f);
  for (int k = 0; k < 4; ++k) {
    lay(W_NOISE).at(0.045f * (float)k).env(0.001f, 0.01f, 0.09f, 2).bp(2300.0f + 350.0f * (float)k, 1300.0f, 1.6f, 0.1f).gain(0.9f);
    lay(W_SINE).at(0.045f * (float)k).env(0.001f, 0.01f, 0.08f, 2).hz(900.0f + 220.0f * (float)k, 600.0f, 0.06f, P_OUT).gain(0.3f);
  }

  // Cassini comes out of its shell: slabs of ice breaking off
  defsnd(S[SND_COL_SHED], "colosso_guscio", -9.0f, PR_TOP, 1, 0.03f, 0.3f);
  lay(W_CRACK).hz(90.0f, 30.0f).env(0.01f, 0.25f, 0.5f, 2).bp(1500.0f, 800.0f, 1.2f, 0.6f).gain(1.2f);
  lay(W_NOISE).env(0.002f, 0.1f, 0.5f, 2).bp(900.0f, 350.0f, 0.9f, 0.5f).gain(1.0f);
  lay(W_SINE).env(0.002f, 0.05f, 0.35f, 2).hz(170.0f, 55.0f, 0.3f, P_OUT).gain(0.7f);
  lay(W_GRAIN).at(0.1f).hz(2000.0f, 5000.0f).grain(100.0f, 0.008f).env(0.02f, 0.2f, 0.6f, 2).gain(0.35f);

  // the Guardian roars: a glacier that moves, a chord of deep ice over it
  defsnd(S[SND_GUARD_ROAR], "guardiano_ruggito", -7.0f, PR_TOP, 1, 0.02f, 0.4f);
  S[SND_GUARD_ROAR].duck = 0.75f;
  lay(W_SAW).env(0.12f, 0.7f, 0.6f, 2).hz(82.0f, 55.0f, 1.3f).lp(700.0f, 320.0f, 1.4f, 1.3f).vib(5.0f, 1.5f).gain(0.8f);
  lay(W_SAW).env(0.12f, 0.7f, 0.6f, 2).hz(123.0f, 82.0f, 1.3f).lp(900.0f, 400.0f, 1.4f, 1.3f).vib(4.3f, 1.5f).gain(0.45f);
  lay(W_CRACK).hz(40.0f, 14.0f).env(0.05f, 0.6f, 0.6f, 2).bp(1100.0f, 600.0f, 1.2f, 1.2f).gain(1.1f);
  lay(W_NOISE).env(0.1f, 0.6f, 0.7f, 2).bp(480.0f, 260.0f, 0.9f, 1.3f).gain(0.8f);

  // it takes a block of its ring to throw it, or calls the blocks back: ice that slides on ice, a hollow ring of metal
  defsnd(S[SND_GUARD_THROW], "guardiano_lancio", -11.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_NOISE).env(0.25f, 0.25f, 0.3f, 1).bp(700.0f, 2000.0f, 1.8f, 0.8f).ccurve(P_IN).gain(1.0f);
  lay(W_SINE).env(0.01f, 0.2f, 0.5f, 2).hz(392.0f).gain(0.2f);
  lay(W_SINE).at(0.02f).env(0.01f, 0.2f, 0.45f, 2).hz(1046.0f).gain(0.12f);
  lay(W_SAW).at(0.1f).env(0.3f, 0.2f, 0.2f, 2).hz(110.0f, 180.0f, 0.7f, P_IN).lp(500.0f, 1100.0f, 1.4f, 0.7f).gain(0.4f);

  // a ring of shock leaves it: a deep boom that opens and rings
  defsnd(S[SND_GUARD_WAVE], "guardiano_onda", -8.0f, PR_TOP, 2, 0.03f, 0.25f);
  lay(W_SINE).env(0.002f, 0.06f, 0.5f, 2).hz(110.0f, 38.0f, 0.35f, P_OUT).gain(1.0f);
  lay(W_NOISE).env(0.004f, 0.08f, 0.5f, 2).bp(500.0f, 1500.0f, 1.0f, 0.5f).gain(0.9f);
  lay(W_SINE).at(0.02f).env(0.01f, 0.1f, 0.7f, 2).hz(587.0f).vib(6.0f, 0.4f).gain(0.18f);
  lay(W_SINE).at(0.02f).env(0.01f, 0.1f, 0.6f, 2).hz(880.0f).vib(5.0f, 0.4f).gain(0.12f);

  // the ring breaks: every block at once, and a bright chord: now
  defsnd(S[SND_RING_BREAK], "anello_rotto", -8.0f, PR_TOP, 1, 0.02f, 0.3f);
  S[SND_RING_BREAK].duck = 0.85f;
  lay(W_NOISE).env(0.001f, 0.05f, 0.4f, 2).bp(2800.0f, 900.0f, 0.9f, 0.4f).gain(1.0f);
  lay(W_GRAIN).at(0.02f).hz(1800.0f, 5200.0f).grain(150.0f, 0.007f).env(0.005f, 0.2f, 0.7f, 2).gain(0.5f);
  lay(W_SINE).at(0.05f).env(0.01f, 0.2f, 0.6f, 2).hz(784.0f).gain(0.2f);
  lay(W_SINE).at(0.12f).env(0.01f, 0.2f, 0.6f, 2).hz(988.0f).gain(0.2f);
  lay(W_SINE).at(0.19f).env(0.01f, 0.2f, 0.7f, 2).hz(1318.0f).gain(0.2f);

  // Anello throws his ring: a light flick and a whirr of glass turning
  defsnd(S[SND_ANELLO_SHOT], "anello_lancio", -14.5f, PR_MID, 3, 0.06f, 0.08f);
  lay(W_NOISE).env(0.002f, 0.02f, 0.07f, 2).bp(2200.0f, 1500.0f, 1.6f).gain(0.7f);
  lay(W_SINE).env(0.005f, 0.12f, 0.2f, 2).hz(1170.0f, 1400.0f, 0.3f).vib(22.0f, 1.0f).gain(0.3f);
  lay(W_SNOISE).hz(3200.0f).vib(20.0f, 5.0f).env(0.02f, 0.14f, 0.2f, 2).bp(2400.0f, 1800.0f, 1.8f).gain(0.4f);

  // his rings gather round him: a rising shimmer
  defsnd(S[SND_ANELLO_ORBIT], "anello_attorno", -11.0f, PR_HIGH, 1, 0.04f, 0.2f);
  lay(W_GRAIN).hz(1600.0f, 4600.0f).grain(70.0f, 0.012f).env(0.1f, 0.4f, 0.5f, 2).gain(0.4f);
  lay(W_SINE).env(0.05f, 0.2f, 0.4f, 2).hz(523.0f, 1046.0f, 0.6f, P_OUT).gain(0.25f);
  lay(W_SINE).at(0.1f).env(0.05f, 0.2f, 0.4f, 2).hz(784.0f, 1568.0f, 0.6f, P_OUT).gain(0.18f);
  lay(W_NOISE).env(0.08f, 0.3f, 0.4f, 2).bp(900.0f, 2600.0f, 1.6f, 0.7f).gain(0.7f);
}

// --- the tunes ---------------------------------------------------------------------------------------------------------------

static void song_anelli(SongSrc& s) {
  // A major, 112 BPM: Gli Anelli, the glittering plain of ice with Saturn on the horizon. Light and wide-eyed: glass and bells
  // turn like the rings (a figure of six over the four of the bar), the lead sings in long leaps. Intro (the rings alone), A
  // (the glide), B (F sharp minor: the shade of the planet passes over), A' (the bells answer). 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "anelli"; s.bpm = 112.0f; s.swing = 0.5f; s.loop = 4; s.key = 9; s.mode = M_MAJ; s.gain = 0.7f;
  s.chords =
    "A | A | D | E |"
    "A | E | F#m | D | A | E | D | E |"
    "F#m | D | A | E | F#m | D | Bm | E |"
    "A | E | F#m | D | A | E | D | E |";
  s.lead =
    "r:16 | r:16 | r:8 E5:4 F#5:4 | G#5:4 F#5:2 E5:2 G#5:2 B5:2 E6:2 G#5:2 |"
    "A5:6 E5:2 C#5:4 E5:4 | B5:6 G#5:2 E5:8 | A5:4 C#6:4 F#5:8 | A5:6 F#5:2 D5:8 |"
    "E5:4 A5:4 C#6:6 B5:2 | B5:4 G#5:4 E5:8 | F#5:4 A5:4 D6:6 C#6:2 | B5:8 G#5:8 |"
    "C#6:6 B5:2 A5:4 F#5:4 | A5:8 F#5:4 D5:4 | E5:6 A5:2 C#6:8 | B5:6 A5:2 G#5:4 E5:4 |"
    "F#5:4 A5:4 C#6:4 F#6:4 | D6:8 A5:8 | B5:6 C#6:2 D6:4 F#5:4 | G#5:8 B5:8 |"
    "A5:6 E5:2 C#5:4 E5:4 | B5:6 G#5:2 E5:8 | A5:4 C#6:4 F#5:8 | A5:6 F#5:2 D5:8 |"
    "E5:4 A5:4 C#6:6 E6:2 | B5:4 G#5:4 E5:8 | F#5:4 A5:4 D6:6 C#6:2 | B5:4 E5:4 G#5:2 B5:2 E6:2 G#5:2 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_SOFT, 0.34f, 0.0f, 0.3f, 0.92f, 0);
  s.tl2 = tcfg(I_BELL, 0.24f, 0.12f, 0.35f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_WARM, 0.12f, -0.25f, 0.35f, 0.9f, 0);
  s.harm = ".... ........ tttttttt tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.3f, 0.0f, 0.0f, 0.85f, 33);
  s.pat[0][0] = "1-----5-1---5---";
  s.pat[0][1] = "1---------------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.15f, 0.25f, 1.0f, 57);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.17f, 0.3f, 0.4f, 0.9f, 69);            // the rings: six against four
  s.pat[3][0] = "0123 2101 2321 0123";
  s.pat[3][1] = "0--1--2--1--0--1";
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BOMBO_RIM, I_HAT, I_OHAT, I_ZILLS, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.34f, 0.24f, 0.11f, 0.09f, 0.16f, 0.24f, 0.16f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.drum[0][DK_KICK] = "x... ..x. x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "o.oo o.oo o.oo o.oo";
  s.drum[1][DK_KICK] = "x... ..x. x..x ...."; s.drum[1][DK_SNARE] = ".... x... ..x. x.x."; s.drum[1][DK_HAT] = "o.oo o.oo o.o. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x... ..x. x..x ..x."; s.drum[3][DK_SNARE] = ".... x... ..x. x.xx"; s.drum[3][DK_HAT] = "o.oo o.oo o.oo o.oo";
  s.drum[3][DK_TOM] = ".... .... ..3. 1122";   // back to the start
  s.darr = "c.ad aaaaaaab aaaaaaab aaaaaaad";
  s.dly_mix = 0.32f; s.dly_fb = 0.42f;
}

static void song_encelado(SongSrc& s) {
  // E minor (dorian), 92 BPM: Encelado, the white moon with its geysers under the ice. Quiet, wide, a little eerie: an ocarina
  // over a warm mist, drops of glass, the choir far away; the bass breathes in long notes, wood ticks like ice that settles.
  // Intro (the mist), A (the ocarina), B (G and D: the light on the geysers, the choir comes near), A' (with the bells).
  // 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "encelado"; s.bpm = 92.0f; s.swing = 0.5f; s.loop = 4; s.key = 4; s.mode = M_DOR; s.gain = 0.84f;
  s.chords =
    "Em | Em | A | B7 |"
    "Em | G | A | Em | Em | D | A | B7 |"
    "G | D | Em | A | G | D | C | B7 |"
    "Em | G | A | Em | Em | D | A | B7 |";
  s.lead =
    "r:16 | r:16 | r:8 E5:8 | B5:8 D#5:8 |"
    "B4:4 E5:4 G5:6 A5:2 | B5:8 G5:4 D5:4 | C#5:4 E5:4 A5:8 | G5:4 F#5:4 E5:8 |"
    "E5:4 G5:4 B5:6 C#6:2 | D6:8 A5:4 F#5:4 | E5:4 A5:4 C#6:8 | B5:6 A5:2 F#5:8 |"
    "D6:8 B5:4 G5:4 | A5:6 B5:2 F#5:8 | G5:4 B5:4 E6:8 | C#6:6 B5:2 A5:8 |"
    "B5:4 D6:4 G6:8 | F#6:6 D6:2 A5:8 | G5:4 C6:4 E6:8 | D#6:8 B5:8 |"
    "B4:4 E5:4 G5:6 A5:2 | B5:8 G5:4 D5:4 | C#5:4 E5:4 A5:8 | G5:4 F#5:4 E5:8 |"
    "E5:4 G5:4 B5:6 C#6:2 | D6:8 A5:4 F#5:4 | E5:4 A5:4 C#6:8 | B5:8 D#5:8 |";
  s.tc[T_LEAD] = tcfg(I_OCARINA, 0.38f, 0.0f, 0.4f, 0.85f, 0);
  s.tc[T_LEAD].glide = 0.06f;
  s.tl2 = tcfg(I_BELL, 0.22f, 0.15f, 0.4f, 0.9f, 0);
  s.larr = "...x ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.13f, -0.25f, 0.45f, 0.95f, 0);
  s.harm = "...t ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS_SOFT, 0.34f, 0.0f, 0.0f, 0.6f, 28);
  s.pat[0][0] = "1-------5-------";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1-------5-1-3-5-";                                       // the way back to the start
  s.arr[0] = "bbbc aaaaaaaa aaaaaaaa aaaaaaac";
  s.tc[T_PAD] = tcfg(I_WARM, 0.12f, -0.2f, 0.35f, 0.92f, 52);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.15f, 0.3f, 0.45f, 0.9f, 64);          // drops under the ice
  s.pat[3][0] = "0---2-1---3---1-";
  s.pat[3][1] = "0-2-1-3-2-1-0-2-";
  s.arr[3] = "aaaa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_BLOCK, I_SONAJA, I_RAINSTICK, I_GONG_BIG, I_TIMPANI, I_CLAP };
  const float dv[ND] = { 0.3f, 0.13f, 0.09f, 0.14f, 0.14f, 0.2f, 0.1f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = false;
  s.drum[0][DK_KICK] = "x... .... ..x. ...."; s.drum[0][DK_SNARE] = "...x .... x... ..x."; s.drum[0][DK_HAT] = "x... x... x... x...";
  s.drum[1][DK_KICK] = "x... .... x... ...."; s.drum[1][DK_OHAT] = "x... .... .... ...."; s.drum[1][DK_HAT] = "x.x. x.x. x.x. x.x.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_OHAT] = "x... .... .... ....";
  s.drum[3][DK_KICK] = "x... .... ..x. ...."; s.drum[3][DK_SNARE] = "...x .... x... ..x."; s.drum[3][DK_HAT] = "x... x... x.x. xxxx";
  s.drum[3][DK_TOM] = ".... .... 3... 2111";   // the ice stirs: back to the start
  s.darr = "c..d aaaaaaaa bbbbbbbb aaaaaaad";
  s.dly_mix = 0.26f; s.dly_fb = 0.34f;
}

static void song_esagono(SongSrc& s) {
  // C minor, 126 BPM: L'Esagono, the storm with six sides at the pole. Everything counts in six: the bass, the marimba and the
  // toms turn in groups of three over the four of the bar and come back together every three beats; the fiddle draws the sides
  // of the hexagon, straight lines and corners. Intro (the machine starts), A (six sides), B (A flat, B flat: the eye of the
  // pole), A' (with the horn). 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "esagono"; s.bpm = 126.0f; s.swing = 0.5f; s.loop = 4; s.key = 0; s.mode = M_MIN; s.gain = 0.7f;
  s.chords =
    "Cm | Cm | Ab | G7 |"
    "Cm | Ab | Fm | G | Cm | Eb | Ab | G7 |"
    "Ab | Bb | Gm | Cm | Fm | Ab | Bb | G7 |"
    "Cm | Ab | Fm | G | Cm | Eb | Ab | G7 |";
  s.lead =
    "r:16 | r:16 | r:8 C5:4 Eb5:4 | D5:6 F5:2 B4:8 |"
    "G5:6 G5:2 F5:4 Eb5:4 | Eb5:6 Eb5:2 C5:8 | F5:6 F5:2 G5:4 Ab5:4 | G5:12 r:4 |"
    "C6:6 C6:2 Bb5:4 G5:4 | Bb5:6 Bb5:2 G5:8 | Ab5:6 G5:2 F5:4 Eb5:4 | D5:8 B4:8 |"
    "Eb6:8 C6:4 Ab5:4 | D6:6 C6:2 Bb5:8 | Bb5:4 D6:4 G5:8 | G5:6 Ab5:2 G5:4 Eb5:4 |"
    "F5:4 Ab5:4 C6:8 | Eb6:6 D6:2 C6:8 | D6:4 F6:4 Bb5:8 | B5:8 D6:8 |"
    "G5:6 G5:2 F5:4 Eb5:4 | Eb5:6 Eb5:2 C5:8 | F5:6 F5:2 G5:4 Ab5:4 | G5:12 r:4 |"
    "C6:6 C6:2 Bb5:4 G5:4 | Bb5:6 Bb5:2 G5:8 | Ab5:6 G5:2 F5:4 Eb5:4 | D5:8 G4:8 |";
  s.tc[T_LEAD] = tcfg(I_ERHU, 0.34f, 0.0f, 0.3f, 0.9f, 0);
  s.tl2 = tcfg(I_HORN, 0.34f, 0.05f, 0.3f, 0.9f, 0);
  s.larr = ".... ........ ........ xxxxxxxx";
  s.tc[T_HARM] = tcfg(I_CHOIR, 0.12f, -0.25f, 0.35f, 0.95f, 0);
  s.harm = ".... ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS, 0.27f, 0.0f, 0.0f, 0.7f, 36);
  s.pat[0][0] = "1--1--5--8--5---";                                       // threes over the four
  s.pat[0][1] = "1-------1-------";
  s.arr[0] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.09f, -0.2f, 0.25f, 1.0f, 51);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa aaaaaaaa aaaaaaaa aaaaaaaa";
  s.tc[T_ARP] = tcfg(I_MARIMBA, 0.17f, 0.3f, 0.25f, 0.9f, 60);            // the six sides
  s.pat[3][0] = "0120 1201 2012 0120";
  s.pat[3][1] = "0--1--2--1--0--2";
  s.arr[3] = "bbaa aaaaaaaa aaaaaaaa aaaaaaaa";
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TOM, I_BLOCK };
  const float dv[ND] = { 0.38f, 0.22f, 0.08f, 0.07f, 0.12f, 0.24f, 0.12f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.tom[0] = 1.335f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... .... x... ...."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x..x ..x. .x.. x..x";
  s.drum[0][DK_CLAP] = "x..x ..x. .x.. ....";
  s.drum[1][DK_KICK] = "x... .... x... x..."; s.drum[1][DK_SNARE] = ".... x... ..x. x..."; s.drum[1][DK_TOM] = ".... ..1. .2.. 3..3";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_KICK] = "x... .... .... ....";
  s.drum[3][DK_TOM] = "1..2 ..3. .1.. 2..3"; s.drum[3][DK_KICK] = "x... .... x... ....";
  s.darr = "ccdb aaaaaaab ddddaaab aaaaaaab";
  s.dly_mix = 0.26f; s.dly_fb = 0.36f;
}

static void song_cassini(SongSrc& s) {
  // B minor, 152 BPM: La Divisione di Cassini, the fight with the Guardian. Heavy and square like great blocks: the bass and the
  // timpani march, stabs of ice on the off beats, the boss lead calls in fifths and the horn of the heroes answers; C over B is
  // the dark between the rings. Intro (the blocks wake up), A (the Guardian), B (the heroes: G, A, D), A' (everything together).
  // 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "cassini"; s.bpm = 152.0f; s.swing = 0.5f; s.loop = 4; s.key = 11; s.mode = M_MIN; s.gain = 0.82f;
  s.chords =
    "Bm | C/B | Bm | F#7 |"
    "Bm | G | Em | F# | Bm | D | G | F#7 |"
    "G | A | D | Bm | Em | G | A | F#7 |"
    "Bm | G | Em | F# | Bm | D | G | F#7 |";
  s.lead =
    "r:16 | r:16 | !B4:4 !F#5:4 !B4:4 !F#5:4 | A#5:6 C#6:2 F#5:8 |"
    "!B5:4 F#5:2 B5:2 D6:4 C#6:4 | B5:4 G5:2 B5:2 D5:8 | !E5:4 B5:2 A5:2 G5:4 F#5:4 | E5:4 C#5:4 F#5:8 |"
    "!F#6:4 D6:2 B5:2 F#5:4 B5:4 | A5:4 F#5:2 A5:2 D6:8 | B5:2 D6:2 G5:4 B5:4 E5:4 | F#5:2 A#5:2 C#6:4 E6:8 |"
    "D6:8 B5:4 G5:4 | E6:6 D6:2 C#6:8 | F#6:6 E6:2 D6:4 A5:4 | D6:4 C#6:4 B5:8 |"
    "G5:4 B5:4 E6:8 | D6:6 E6:2 G6:8 | E6:4 C#6:4 A5:8 | A#5:4 C#6:4 F#5:8 |"
    "!B5:4 F#5:2 B5:2 D6:4 C#6:4 | B5:4 G5:2 B5:2 D5:8 | !E5:4 B5:2 A5:2 G5:4 F#5:4 | E5:4 C#5:4 F#5:8 |"
    "!F#6:4 D6:2 B5:2 F#5:4 B5:4 | A5:4 F#5:2 A5:2 D6:8 | B5:2 D6:2 G5:4 B5:4 E5:4 | F#5:2 A#5:2 C#6:4 E5:8 |";
  s.tc[T_LEAD] = tcfg(I_LEAD_BOSS, 0.42f, 0.0f, 0.18f, 0.82f, 0);
  s.tl2 = tcfg(I_BUCCINA, 0.4f, 0.05f, 0.3f, 0.9f, 0);
  s.larr = ".... ........ xxxxxxxx ........";
  s.tc[T_HARM] = tcfg(I_HORN, 0.18f, -0.2f, 0.2f, 0.85f, 0);
  s.harm = ".... ........ tttttttt oooooooo";
  s.tc[T_BASS] = tcfg(I_BASS_BOSS, 0.3f, 0.0f, 0.0f, 0.7f, 35);
  s.pat[0][0] = "1.1.1.5.1.1.8.5.";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1---5---8---5---";
  s.arr[0] = "bbaa aaaaaaaa cccccccc aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.14f, 0.25f, 0.12f, 0.5f, 59);
  s.pat[1][0] = "..x...x...x...x.";
  s.pat[1][1] = "x.......x.......";
  s.arr[1] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_PAD, 0.1f, -0.2f, 0.25f, 1.0f, 54);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ aaaaaaaa ........";
  s.tc[T_ARP] = tcfg(I_STRINGS, 0.12f, 0.3f, 0.12f, 0.6f, 59);
  s.pat[3][0] = "0-0-1-2-0-0-2-1-";
  s.pat[3][1] = "0123 2345 4321 2345";
  s.arr[3] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TIMPANI, I_GONG_BIG };
  const float dv[ND] = { 0.45f, 0.3f, 0.08f, 0.07f, 0.15f, 0.32f, 0.18f };
  const float dp[ND] = { 0.0f, 0.05f, 0.28f, 0.28f, -0.22f, -0.05f, 0.15f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv)); memcpy(s.dpan, dp, sizeof(dp));
  s.choke = true;
  s.tom[0] = 1.189f; s.tom[1] = 1.0f; s.tom[2] = 0.749f;
  s.drum[0][DK_KICK] = "x... x... x... x.x."; s.drum[0][DK_SNARE] = ".... x... .... x..."; s.drum[0][DK_HAT] = "x.xx x.xx x.xx x.xx";
  s.drum[1][DK_KICK] = "x... x... x.x. x..."; s.drum[1][DK_SNARE] = ".... x... x.x. xxxx"; s.drum[1][DK_TOM] = ".... .... ..1. 2.3.";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_CLAP] = "x... .... .... ...."; s.drum[2][DK_TOM] = "3... .... 3... ....";
  s.drum[3][DK_KICK] = "x... .... x... ...."; s.drum[3][DK_SNARE] = ".... x... .... x..."; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x... x... x... x..."; s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_SNARE] = ".... x... .... x...";
  s.drum[4][DK_HAT] = "..xx x.xx x.xx x.xx";
  s.darr = "ccbb eaaaaaab eddddddb eaaaaaab";
  s.dly_mix = 0.16f; s.dly_fb = 0.26f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip (make test-audio prints it in
// build/wav/taratura.txt).
static const CalEntry CAL[] = {
  { "blocco_trema",        0x68D8D747u, 0.4514762f,   0 },
  { "blocco_ferma",        0x248B3B50u, 1.148396f,    0 },
  { "pattini_piega",       0x1C7B9BBDu, 0.5513436f,   0 },
  { "pattini_passata",     0x7BC9CC06u, 0.7694247f,   0 },
  { "fionda_gira",         0x75826EB1u, 0.3512648f,   0 },
  { "fionda_lancia",       0x5F82A84Fu, 0.477381f,    0 },
  { "scheggia_scatto",     0x39DAA803u, 0.8448526f,   0 },
  { "colosso_alza",        0x7CDE4A90u, 1.113227f,    0 },
  { "colosso_pesta",       0x2D49B182u, 1.584717f,    0 },
  { "spuntoni",            0xA9AA35B4u, 0.8154786f,   0 },
  { "colosso_guscio",      0x6D8D6F49u, 1.059225f,    0 },
  { "guardiano_ruggito",   0x7213E797u, 1.905248f,    0 },
  { "guardiano_lancio",    0xB7026512u, 0.9434077f,   0 },
  { "guardiano_onda",      0xDC5ED0C6u, 1.387141f,    0 },
  { "anello_rotto",        0x55757E1Bu, 1.109005f,    0 },
  { "anello_lancio",       0x985965C3u, 0.6303387f,   0 },
  { "anello_attorno",      0x5DC803A5u, 0.9156482f,   0 },
};

void sounds_saturno(SoundFile& f) {
  f.name = "sounds/saturno.cpp";
  define_sounds(f.snd);
  f.song[MUS_ANELLI] = song_anelli;
  f.song[MUS_ENCELADO] = song_encelado;
  f.song[MUS_ESAGONO] = song_esagono;
  f.song[MUS_CASSINI] = song_cassini;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

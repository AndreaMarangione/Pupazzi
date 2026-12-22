// Contro (0.15), two against two: the countdown, the start, the end of a match, a point; the tune of the arenas (the same for all of
// them). The ids are in audio.h (block of Contro), the instruments in audio_int.h.
#include "engine/audio_int.h"
#include <string.h>

static void define_sounds(SDef* S) {
  // one second less: a woodblock with a bit of a bell
  defsnd(S[SND_DUEL_TICK], "contro_tic", -13.0f, PR_TOP, 1, 0.0f, 0.1f);
  lay(W_SINE).env(0.001f, 0.02f, 0.09f, 2).hz(880.0f).gain(0.8f);
  lay(W_NOISE).env(0.001f, 0.006f, 0.03f, 2).bp(1900.0f, 1500.0f, 1.6f).gain(0.7f);

  // go: the fifth and the octave together, a whistle of air
  defsnd(S[SND_DUEL_GO], "contro_via", -9.5f, PR_TOP, 1, 0.0f, 0.2f);
  lay(W_TRI).env(0.004f, 0.16f, 0.25f, 2).hz(587.0f).gain(0.7f);
  lay(W_TRI).env(0.004f, 0.16f, 0.25f, 2).hz(880.0f).gain(0.5f);
  lay(W_TRI).at(0.08f).env(0.004f, 0.2f, 0.35f, 2).hz(1175.0f).gain(0.6f);
  lay(W_NOISE).env(0.02f, 0.12f, 0.2f, 2).bp(1200.0f, 3200.0f, 1.2f, 0.25f).gain(0.4f);

  // the end: three blows of a whistle, the last one long
  defsnd(S[SND_DUEL_END], "contro_fine", -9.5f, PR_TOP, 1, 0.0f, 0.2f);
  lay(W_SINE).env(0.01f, 0.1f, 0.04f, 2).hz(2350.0f).vib(30.0f, 0.5f).gain(0.5f);
  lay(W_SINE).at(0.2f).env(0.01f, 0.1f, 0.04f, 2).hz(2350.0f).vib(30.0f, 0.5f).gain(0.5f);
  lay(W_SINE).at(0.4f).env(0.01f, 0.5f, 0.12f, 2).hz(2350.0f).vib(30.0f, 0.5f).gain(0.6f);
  lay(W_NOISE).at(0.4f).env(0.02f, 0.4f, 0.12f, 2).bp(2400.0f, 2400.0f, 3.0f).gain(0.35f);
}

static void song_contro(SongSrc& s) {
  // G major, 150 BPM: two teams, one ball of energy. A tune that asks (four bars) and answers (four bars) between two voices, a bass that
  // runs in eighths, claps on two and four; B goes to the relative minor and pushes. 28 bars, loop from bar 5.
  src_defaults(s);
  s.name = "contro"; s.bpm = 150.0f; s.swing = 0.5f; s.loop = 4; s.key = 7; s.mode = M_MAJ; s.gain = 0.82f;
  s.chords =
    "G | G | C | D |"
    "G | D | Em | C | G | D | C | D |"
    "Em | C | G | D | Em | C | Am | D |"
    "G | D | Em | C | G | D | C | D |";
  s.lead =
    "r:16 | r:8 D5:4 G5:4 | E5:8 G5:4 E5:4 | F#5:4 A5:4 D5:8 |"
    "G5:2 B5:2 D6:4 B5:4 G5:4 | A5:2 F#5:2 D5:4 A5:4 F#5:4 | G5:4 E5:4 B5:6 A5:2 | G5:4 E5:4 C6:8 |"
    "G5:2 B5:2 D6:4 B5:4 G5:4 | A5:4 D6:4 F#6:4 D6:4 | E6:4 C6:4 G5:4 C6:4 | D6:8 A5:4 F#5:4 |"
    "B5:4 G5:4 E5:8 | C6:4 G5:4 E5:8 | D6:6 B5:2 G5:8 | F#5:4 A5:4 D6:8 |"
    "E6:4 B5:4 G5:8 | E6:4 C6:4 G5:8 | A5:4 C6:4 E6:4 C6:4 | F#6:8 D6:4 F#6:4 |"
    "G5:2 B5:2 D6:4 B5:4 G5:4 | A5:2 F#5:2 D5:4 A5:4 F#5:4 | G5:4 E5:4 B5:6 A5:2 | G5:4 E5:4 C6:8 |"
    "G5:2 B5:2 D6:4 B5:4 G5:4 | A5:4 D6:4 F#6:4 D6:4 | E6:4 C6:4 G5:4 C6:4 | D6:8 F#5:4 A5:4 |";
  s.tc[T_LEAD] = tcfg(I_LEAD, 0.38f, 0.0f, 0.22f, 0.8f, 0);
  s.tl2 = tcfg(I_MARIMBA, 0.34f, 0.12f, 0.2f, 0.9f, 0);
  s.larr = ".... xxxx.... xxxxxxxx xxxx....";
  s.tc[T_HARM] = tcfg(I_HORN, 0.14f, -0.2f, 0.22f, 0.85f, 0);
  s.harm = ".... ........ oooooooo tttttttt";
  s.tc[T_BASS] = tcfg(I_BASS, 0.33f, 0.0f, 0.0f, 0.65f, 31);
  s.pat[0][0] = "1.1.1.5.1.1.8.5.";
  s.pat[0][1] = "1---------------";
  s.pat[0][2] = "1.8.1.8.5.8.5.8.";
  s.arr[0] = "bbaa aaaaaaaa cccccccc aaaaaaaa";
  s.tc[T_CHORD] = tcfg(I_STAB, 0.13f, 0.25f, 0.12f, 0.5f, 62);
  s.pat[1][0] = "..x...x...x..x..";
  s.pat[1][1] = "x..x..x.x..x..x.";
  s.arr[1] = "..aa aaaaaaaa bbbbbbbb aaaaaaaa";
  s.tc[T_PAD] = tcfg(I_WARM, 0.1f, -0.2f, 0.3f, 1.0f, 50);
  s.pat[2][0] = "x---------------";
  s.arr[2] = "aaaa ........ aaaaaaaa ........";
  s.tc[T_ARP] = tcfg(I_GLASS, 0.12f, 0.3f, 0.3f, 0.7f, 67);
  s.pat[3][0] = "0-2-1-2-3-2-1-2-";
  s.pat[3][1] = "0121 2321 0121 2343";
  s.arr[3] = "aaaa aaaaaaaa bbbbbbbb aaaaaaaa";
  const int dk[ND] = { I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TOM, I_CLAP };
  const float dv[ND] = { 0.44f, 0.22f, 0.08f, 0.07f, 0.14f, 0.26f, 0.24f };
  memcpy(s.dk, dk, sizeof(dk)); memcpy(s.dvol, dv, sizeof(dv));
  s.choke = true;
  s.drum[0][DK_KICK] = "x... x... x... x..."; s.drum[0][DK_CLAP] = ".... x... .... x..."; s.drum[0][DK_HAT] = "..x. ..x. ..x. ..xx"; s.drum[0][DK_OHAT] = ".... .... .... ....";
  s.drum[1][DK_KICK] = "x... x... x.x. x..."; s.drum[1][DK_CLAP] = ".... x... .... x..."; s.drum[1][DK_SNARE] = ".... .... ..x. xxxx"; s.drum[1][DK_HAT] = "..x. ..x. ..x. ....";
  s.drum[2][DK_CRASH] = "x... .... .... ...."; s.drum[2][DK_HAT] = "x... x... x... x..."; s.drum[2][DK_CLAP] = ".... x... .... x...";
  s.drum[3][DK_KICK] = "x... x... x... x..."; s.drum[3][DK_CLAP] = ".... x... .... x..."; s.drum[3][DK_HAT] = "x.xx x.xx x.xx x.xx"; s.drum[3][DK_OHAT] = "..x. ..x. ..x. ..x.";
  s.drum[4][DK_KICK] = "x... x... x.x. x..."; s.drum[4][DK_CRASH] = "x... .... .... ...."; s.drum[4][DK_CLAP] = ".... x... .... x..."; s.drum[4][DK_HAT] = "..x. ..x. ..x. ..x.";
  s.darr = "cccb eaaaaaab edddddd" "b eaaaaaab";
  s.dly_mix = 0.16f; s.dly_fb = 0.28f;
}

// Calibration of the sounds of this file (see CalEntry in audio_int.h): name, hash, peak, skip (make test-audio prints it in
// build/wav/taratura.txt).
static const CalEntry CAL[] = {
  { "contro_tic",          0x40FF81EBu, 1.009161f,    0 },
  { "contro_via",          0xCFDDD711u, 1.548809f,    0 },
  { "contro_fine",         0xD69E3060u, 0.7465522f,   0 },
};

void sounds_contro(SoundFile& f) {
  f.name = "sounds/contro.cpp";
  define_sounds(f.snd);
  f.song[MUS_CONTRO] = song_contro;
  f.cal = CAL;
  f.ncal = CAL_COUNT(CAL);
}

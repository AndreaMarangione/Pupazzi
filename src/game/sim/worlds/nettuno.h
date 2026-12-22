// (0.14) Neptune, the last planet: what its monsters, the Kraken and their drawings share: the states of the monsters (Monster::state), the
// moves of the mini-bosses (Monster::el_act) and of the boss (Boss::act), the numbers of their marks. The rows of the monsters and of the
// boss are in worlds/registry.cpp, the rules in worlds/nettuno.cpp and nettuno_kraken.cpp, the currents, the grip and Marea in
// nettuno_mare.cpp (game_int.h), the looks in view/worlds/nettuno.cpp and nettuno_kraken.cpp. docs/pianeti/nettuno.md.
#pragma once
#include "game/sim/monsters_int.h"

namespace nettuno {

enum {
  SH_CIRCLE = 0,        // round its hero, its fin out of the sand
  SH_DIVE = 4,          // crouching: the circle where it will bite marked
  SH_LEAP,              // in the air along the arc (Monster::fly)
  SH_BEACHED,           // on the ground after the leap (the hammerhead out of breath: BREATH_T)
  LA_SWIM = 10,         // keeping its distance, its lamp swaying
  LA_THROW,             // winding up, then a light every LUME_EVERY frames (Monster::el_swarm: those thrown)
  LA_DARK,              // its lamp out, darting away
  LA_REST,
  PI_SCHOOL = 16,       // in the school, behind its head
  PI_AIM,               // the lane of the school marked: each one gets to its place in the row
  PI_DASH,              // along the lane, one after the other
  PI_BACK,              // past the hero: back into the school
  CR_WALK = 20,         // sideways, its big claw towards its hero
  CR_SLAM,              // the claw up: its circle marked
  CR_STUCK,             // the claw planted in the sand: the blows get through from every side
  CR_AIM,               // the lane of the run marked
  CR_RUN,               // sideways along it
  CR_REST,
  TE_IDLE = 28,         // swaying
  TE_LASH,              // the lane of the lash marked, then the blow
  TE_SWEEP,             // the sector of the sweep marked, then the blow
  TE_GRAB,              // the circle of the grip marked, then it takes whoever is in it
  TE_HOLD,              // holding a hero up (Player::held)
  TE_REST,
};
// Monster::el_act of its mini-bosses (after those of Uranus, EM_THREE_LEAPS 56 ..).
enum {
  EM_THREE_BITES = 64,  // the hammerhead: BITES leaps in a row (Monster::el_swarm: those begun)
  EM_LUMI_ROW,          // the great lantern: five lights one after the other
  EM_LUMI_RING,         // the great lantern: a ring of lights round it, one gap in it
  EM_CLAWS,             // the emperor crab: left, right, then both with a wave (Monster::el_swarm: those done)
  EM_LONG_RUN,          // the emperor crab: the run
};

// The shark: SHARK_RING from its hero; from LEAP_NEAR to LEAP_FAR it leaps onto a circle of BITE_R where they are, marked DIVE_T frames and
// then BITE_FLY in the air; with the current it goes RIDE_K times as fast.
const float SHARK_RING = 4.5f, BITE_NEAR = 1.4f, BITE_FAR = 7.0f, BITE_R = 1.3f, BITE_H = 2.3f, RIDE_K = 1.9f;
const int DIVE_T = 32, BITE_FLY = 26, BEACHED_T = 48, BITES = 3, BITE_PAUSE = 14, BREATH_T = 90;
// The lantern fish: from LUME_NEAR to LUME_FAR two lights (LUME_R their circle, LUME_FLY frames in the air, then LUME_T lit); nearer than
// DARK_NEAR it puts its lamp out and darts DARK_LEN metres away.
const float LUME_NEAR = 5.0f, LUME_FAR = 10.0f, LUME_R = 1.4f, LANTERN_HOVER = 1.25f, DARK_NEAR = 3.0f, DARK_LEN = 5.0f, DARK_V = 8.5f, LRING_R = 3.1f;
const int LUME_WIND = 30, LUME_EVERY = 14, LUME_FLY = 46, LRING_N = 7;
// The piranhas: the school sways SCHOOL_R from its hero; its head marks a lane of DASH_LEN, half a width DASH_HALF, for DASH_WIND frames, then
// they go along it one every DASH_EVERY frames; only the first BITERS bite.
const float SCHOOL_R = 3.6f, DASH_LEN = 7.0f, DASH_HALF = 0.42f, DASH_V = 10.0f, FISH_HOVER = 0.75f, SCHOOL_NEAR = 4.0f;
const int DASH_WIND = 42, DASH_EVERY = 4, BITERS = 3;
// The crab: hits from within GUARD_HALF radians of its big claw count GUARD_K; the claw comes down on a circle of CLAW_R, CLAW_AHEAD in front
// of it, marked CLAW_T frames, then it is stuck STUCK_T; from RUN_NEAR to RUN_FAR it runs RUN_LEN metres along a marked lane.
const float GUARD_HALF = 1.05f, GUARD_K = 0.35f, CLAW_NEAR = 2.8f, CLAW_R = 2.0f, CLAW_AHEAD = 1.3f, RUN_NEAR = 3.8f, RUN_FAR = 8.0f, RUN_LEN = 7.0f, RUN_V = 8.0f;
const int CLAW_T = 54, STUCK_T = 90, RUN_WIND = 48;
// The tentacle (planted where it came out): the lash along a lane of LASH_LEN, the sweep (a sector of SWEEP_R), the grip on a circle of
// GRIP_R within GRIP_FAR metres: whoever is still in it is held (grab_player).
const float LASH_LEN = 9.0f, LASH_HALF = 0.6f, SWEEP_R = 5.5f, GRIP_R = 1.2f, GRIP_FAR = 7.5f;
const int LASH_T = 58, TSWEEP_T = 66, GRIP_T = 60;
// The ink of the Kraken.
const int INK_T = 420, INK_FLY = 72;
const float INK_R = 1.5f;

// The view: where the claw of the great crab, planted or raised, comes down (0..1 of the windup) is in the states above.
void shark(Game& g, Monster& m, int k);
void lantern(Game& g, Monster& m, int k);
void piranha(Game& g, Monster& m, int k);
void crab(Game& g, Monster& m, int k);
void tentacle(Game& g, Monster& m, int k);
void hammerhead(Game& g, Monster& m, int k);
void great_lantern(Game& g, Monster& m, int k);
void emperor_crab(Game& g, Monster& m, int k);
float crab_guard(const Game& g, const Monster& m, float dmg, int owner);
void tentacle_defeated(Game& g, const Monster& m);
bool shelled(const Monster& m);                          // (the emperor crab: it still has its armour)

// The Kraken. Boss::act; stage 0..2; ring_n is not used: its arms are monsters (MO_TENTACOLO).
enum {
  KA_NONE = -1,
  KA_DEEP = 0,          // under the water (Boss::under): its tentacles fight, now and then its eyes come up and it spits ink
  KA_RISE,              // no tentacle left: it comes up
  KA_UP,                // stunned on the surface: every hit counts half as much again
  KA_SINK,              // back down
  KA_ROAR,              // at 2/3 and 1/3 of its health: "IL KRAKEN SMUOVE IL MARE!"
  KA_COUNT
};
const int KRAKEN_UP_T = 420, KRAKEN_RISE_T = 46, KRAKEN_SINK_T = 40, KRAKEN_ROAR_T = 90, INK_EVERY = 330, INK_WIND = 50;
const float KRAKEN_UP_K = 1.5f, ARM_SHARE = 0.03f;
void kraken_start(Game& g);
void kraken_update(Game& g);
bool kraken_force_act(Game& g, int act);
float kraken_hurt(const Game& g, float dmg);

}  // namespace nettuno

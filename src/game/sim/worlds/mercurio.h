// Mercury (0.10): the functions its rows in MONS and BOSSES point to (worlds/registry.cpp), and the states its creatures
// share with their drawings (view/worlds/mercurio.cpp, mercurio_messaggero.cpp). The monsters and the mini-bosses are in
// worlds/mercurio.cpp, the winged messenger in worlds/mercurio_messaggero.cpp. The design is in docs/PIANO.md (Mercurio),
// the division of the work in docs/pianeti/mercurio.md. What Mercury brings to every planet (the sun that burns and its
// shade, the beam along a lane, the flyers that bounce off the walls, the tongue that pulls, the rocket fist, the pools
// of molten iron, Lesto) is in the common files: sun.cpp, monsters.cpp (mon::beam_*, mon::bounce_move), player.cpp
// (pull_player, Lesto), combat.cpp (SK_FIST, SK_FEATHER, SK_DROP, POOL_IRON) (game_int.h, monsters_int.h).
#pragma once
#include "game/sim/registry.h"

namespace mercurio {

// --- monsters: one step of monster k (MonDef::update) ----------------------------------------------
// lizard (the runner): it runs in spurts, stops and starts again like the real lizards; at 3 m it stops, the short lane
// of its tongue is marked (LIZARD_AIM_T), then the tongue lashes along it: whoever is in it is hit and pulled towards it
// (pull_player: never into a hole, a wall, onto what burns). Faster in the flare of the sun.
// crystal (the shooter): it glides slowly, keeping 7-10 m from its target; it charges and glows (the long lane marked,
// CRYSTAL_CHARGE_T, shorter in the flare), then the beam along the lane for an instant (mon::beam_*: the walls stop it).
// One beam at a time on the same hero.
// spark (the swarm): little electric balls that fly straight and bounce off the walls like marbles (mon::bounce_move),
// at every bounce towards the nearest hero; they hurt by touching.
// iron_golem (the big one): slow and very heavy; at 2-8 m the rocket fist: the lane marked (GOLEM_AIM_T), the fist flies
// along it and back along the same one (fist_new: whoever stays in the middle takes it twice). Half by touching.
void lizard(Game& g, Monster& m, int k);
void crystal(Game& g, Monster& m, int k);
void spark(Game& g, Monster& m, int k);
void iron_golem(Game& g, Monster& m, int k);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// sun_monitor: the long tongue that pulls (its lane marked 1 s) and the tail all round itself (its circle marked); the
// lizards at half health. prism: three beams in a fan (five in the flare); the sparks at 2/3 and 1/3. glowing_golem: two
// rocket fists one after the other; then it glows and leaves pools of molten iron where it stamps (POOL_IRON); the iron
// golems at 2/3 and 1/3.
void sun_monitor(Game& g, Monster& m, int k);
void prism(Game& g, Monster& m, int k);
void glowing_golem(Game& g, Monster& m, int k);

// --- the winged messenger (BossDef) -----------------------------------------------------------------------
void messenger_start(Game& g);
void messenger_update(Game& g);
bool messenger_force_act(Game& g, int act);       // tests: act is MS_*
float messenger_hurt(const Game& g, float dmg);
bool messenger_on_lane(const Game& g);

// --- states shared by the rules and the drawings ---------------------------------------------------------
// Monster::state of the monsters of Mercury. The states of mon (S_APPROACH 0, S_WINDUP 1, S_CHARGE 2, S_RECOVER 3,
// monsters_int.h) stay free for whoever wants them; a monster that has just come out of the ground, one that runs away
// and a mini-boss forced by the tests are in state 0. Where a drawing needs to know how far a phase has got, the monster
// keeps its length in Monster::windup and counts down in Monster::state_t (the drawing reads 1 - state_t / windup).
enum {
  LIZARD_RUN = 0,       // a spurt of its run towards its target
  LIZARD_PAUSE = 4,     // still a moment between two spurts (its head up)
  LIZARD_AIM,           // within reach: the lane of its tongue marked in front of it (MK_LANE)
  LIZARD_PULL,          // the tongue lashed: whoever it caught is pulled towards it (Monster::hitmask)
  LIZARD_REST,          // a moment still after the lash
  CRYSTAL_KEEP = 8,     // gliding at its distance from its target
  CRYSTAL_CHARGE,       // charging, glowing: the lane of the beam marked
  CRYSTAL_BEAM,         // the beam has gone: a moment dim
  SPARK_FLY = 12,       // flying straight, bouncing off the walls (Monster::cdx, cdz: its direction)
  GOLEM_WALK = 16,      // walking after its target
  GOLEM_AIM,            // the arm drawn back: the lane of the fist marked
  GOLEM_FIST,           // the fist is flying (out and back): the golem waits for it, braced
  GOLEM_REST,           // a moment still with its fist back
};

// Monster::el_act of the mini-bosses of Mercury (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h, of the
// Moon, EM_LEAP 8 .., luna.h, of Mars, EM_PULL 16 .., marte.h, and of Venus, EM_WIDE_BREATH 24 .., venere.h).
enum {
  EM_LONG_TONGUE = 32,  // the sun monitor: the long tongue along its lane, marked 1 s; whoever is caught is pulled
  EM_TAIL_SPIN,         // the sun monitor: the tail all round itself, its circle marked
  EM_BEAM_FAN,          // the prism: three beams in a fan (five in the flare), each along its lane marked
  EM_DOUBLE_FIST,       // the glowing golem: two rocket fists one after the other
  EM_MOLTEN,            // the glowing golem: it glows, and where it stamps it leaves pools of molten iron
};

// What the rules and the drawings share: the tongue's lane (TONGUE_LEN long, 2 * TONGUE_HALF wide, marked LIZARD_AIM_T
// frames) and how far it pulls; the crystal's beam (BEAM_LEN long at most, 2 * BEAM_HALF wide, marked CRYSTAL_CHARGE_T
// frames, CRYSTAL_FLARE_T in the flare); the golem's fist (its lane marked GOLEM_AIM_T frames, FIST_LEN long at most,
// 2 * FIST_HALF wide, at FIST_Y above the ground, flying FIST_V m/s). The phases a drawing follows keep their length in
// Monster::windup and count down in Monster::state_t, also for the mini-bosses.
const float TONGUE_LEN = 3.2f, TONGUE_HALF = 0.3f, PULL_DIST = 1.2f, PULL_V = 6.0f;
const int LIZARD_AIM_T = 30;
const float BEAM_LEN = 10.0f, BEAM_HALF = 0.3f, BEAM_Y = 0.9f;
const int CRYSTAL_CHARGE_T = 48, CRYSTAL_FLARE_T = 30, BEAM_SHOW_T = 10;
// The prism's fan: its beams PRISM_FAN_A apart round Monster::el_yaw, as many as Monster::el_run (3, 5 in the flare).
const float PRISM_FAN_A = 0.35f;
const float FIST_LEN = 8.5f, FIST_HALF = 0.45f, FIST_Y = 0.9f, FIST_V = 11.0f;
const int GOLEM_AIM_T = 42;
const float SPARK_HOVER = 1.1f;

// Boss::act of the winged messenger (worlds/mercurio_messaggero.cpp; its look in view/worlds/mercurio_messaggero.cpp).
// Besides what every boss has, it uses these fields of Boss:
//   fly_h      how high it is (boss_fly: from BOSS_ALOFT up nothing hits it and it bumps into nobody; the view draws its
//              shadow on the ground): MESSENGER_FLY_H flying, DIVE_H in the dive, 0 landed;
//   den        the spire it stands at, or the one it took off from (Level::spire; -1 none: not at a spire); side_t: the spire
//              of its last landing, side: how many landings in a row there (after two, the next one at another if it can);
//   queued     the spire it is landing at (MS_FLY on its way there, MS_LAND), the spire its dive goes to (MS_DIVE);
//   aim        the landing spot (the middle of its circle), the end of the dive;
//   way        flying: the point it flies to (round the fight, the hover north of its circle);
//   check      where the dive starts, where the last glide of a landing starts;
//   act_yaw    the direction of the feathers' fan, of the dive; wind: the frames of the windup or of the move in progress
//              (the drawing reads act_t / wind);
//   lane, run  the dive: how long its lane is, how far it has got;
//   phase      flying: the swing round the fight (radians);
//   cd         flying: frames before it heads for a spire (at the start: the wait);
//   alt        moves made since it landed; stuck_n: dives since it landed (in the last phase the second one ends dazed);
//   shots      the next pool of its trail of light (MS_DIVE, last phase);
//   idle_t     the hero it came for last (the turn); aggro: the recent damage of every hero (whoever hurt it the most);
//   direct     it has called the sun and the flare is not announced yet; crash: it has basked in this sun already (it flies
//              till the sun is over);
//   check_t    frames since it landed (the drawing: the claws on the spire); hitmask: the heroes the move has hit.
enum {
  MS_NONE = -1,
  MS_FLY = 0,           // flying round the fight on the side away from the camera, high: nothing hits it (its shadow on the ground)
  MS_LAND,              // its circle marked at the foot of a spire (MK_LOB): it hovers north of it, then down onto it
  MS_PERCH,             // landed at the foot of a spire, its claws on it: it can be hit
  MS_FEATHERS,          // a fan of five feathers (SK_FEATHER), each along its spoke marked first (MK_LANE)
  MS_DIVE,              // across the arena along a lane marked 1 s, to the spire in front: whoever is in it is struck aside
  MS_RISE,              // up into the air again
  MS_ACCEL,             // at 2/3 and at 1/3 of its health (after the cards): "IL MESSAGGERO ACCELERA!", it calls the sun
  MS_DAZED,             // (last phase) after its second dive, on the ground dazed: the hits deal 50% more
  MS_BASK,              // in the sun (announced or flaring), landed near the heroes, its wings open to the light: no moves, BASK_T
  MS_COUNT
};
// What the drawing needs: how high it flies and dives, how wide the lane of its dive is, the windups and the lengths
// (frames): the feathers, the dive (its lane marked DIVE_WIND), the landing (its circle LAND_T, the last LAND_DROP of them
// down onto it), the rise, the cry of the acceleration, dazed, basking in the sun (once in a sun).
const float MESSENGER_FLY_H = 4.5f, DIVE_H = 2.0f, DIVE_HALF = 1.0f;
const int FEATHER_WIND = 48, DIVE_WIND = 60, LAND_T = 60, LAND_DROP = 18, RISE_T = 30, ACCEL_T = 90, DAZED_T = 120, BASK_T = 270;
const int SUN_FLARE_T = 8 * 60;                  // the flare it calls at 2/3 and 1/3 (sun_flare)
const int TRAIL_T = 120 + 40;                    // (last phase) its trail of light burns 2 s, then shrinks away (POOL_FADE)

}  // namespace mercurio

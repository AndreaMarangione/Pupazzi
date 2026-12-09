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
// lizard (the runner): it runs in spurts, darting a little to one side and then the other, and stops a moment between
// two, its head up, like the real lizards; faster in the flare of the sun. At 3 m it stops, the short lane of its tongue
// is marked (LIZARD_AIM_T), then the tongue lashes along it: whoever is in it is hit and pulled PULL_DIST towards it
// (pull_player: never into a hole, a wall, an obstacle, onto what burns). One tongue at a time on the same hero.
// crystal (the shooter): it glides slowly, keeping 7-10 m from its target, and comes round a wall until its target sees
// it; it charges and glows (the long lane marked, CRYSTAL_CHARGE_T, CRYSTAL_FLARE_T in the flare), then the beam along
// the lane for an instant (beam_len: the walls stop it). One beam at a time on the same hero.
// spark (the swarm): little electric balls that fly straight and bounce off the walls and the edges of the zone like
// marbles (mon::bounce_move), at every bounce towards the nearest hero when the way to them is free (never stuck in a
// pocket: Monster::state_t counts the quick bounces); they sting by touching, and bounce off them too.
// iron_golem (the big one): slow and very heavy; at 2-8 m the rocket fist: the lane marked (GOLEM_AIM_T), the fist flies
// along it and back along the same one (fist_new: whoever stays in the middle takes it twice, whoever leaves the lane
// never), never at a hero with a wall just behind them. Whoever touches it takes half its damage, and it steps back
// (GOLEM_BACK). One fist at a time on the same hero.
void lizard(Game& g, Monster& m, int k);
void crystal(Game& g, Monster& m, int k);
void spark(Game& g, Monster& m, int k);
void iron_golem(Game& g, Monster& m, int k);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// sun_monitor: the lizard's spurts; the long tongue that pulls (LONG_TONGUE, its lane marked LONG_AIM_T) and the tail
// all round itself (TAIL_R, its circle marked TAIL_WIND); three lizards at half health. prism: three beams in a fan
// (five in the flare), each along its lane marked; every third attack a beam that turns slowly across the sector marked
// in front of it (SWEEP_*); four sparks at 2/3 and 1/3. glowing_golem: two rocket fists one after the other; then it
// glows red-hot (MOLTEN_WIND) and for MOLTEN_T frames leaves a pool of molten iron (POOL_IRON) where it stamps; an iron
// golem at 2/3 and one at 1/3. Each one reaches a hero in a nook too narrow for it (the tail, the beams, the fists).
void sun_monitor(Game& g, Monster& m, int k);
void prism(Game& g, Monster& m, int k);
void glowing_golem(Game& g, Monster& m, int k);
// Where the prism's turning beam points now (CRYSTAL_SWEEP: from one edge of its sector to the other, Monster::el_yaw the
// middle of the sector, Monster::strafe the way it turns): the rules and the drawing.
float sweep_yaw(const Monster& m);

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
  LIZARD_RUN = 0,       // a spurt of its run towards its target (Monster::strafe: the side it darts to)
  LIZARD_PAUSE = 4,     // still a moment between two spurts, its head up
  LIZARD_AIM,           // within reach: the lane of its tongue marked in front of it (MK_LANE), its mouth opening
  LIZARD_PULL,          // the tongue lashed: whoever it caught is pulled towards it (Monster::hitmask; el_run: how far the
                        // tongue went, to the hero it caught or to the end of its lane)
  LIZARD_REST,          // a moment still after the lash
  CRYSTAL_KEEP = 8,     // gliding at its distance from its target
  CRYSTAL_CHARGE,       // charging, glowing: the lane of the beam marked (the prism: the lanes of its fan)
  CRYSTAL_BEAM,         // the beam has gone (BEAM_SHOW_T frames of light along the lane): a moment dim
  CRYSTAL_SWEEP,        // (the prism) its beam turning slowly across the sector marked in front of it (sweep_yaw)
  SPARK_FLY = 12,       // flying straight, bouncing off the walls (Monster::cdx, cdz: its direction)
  GOLEM_WALK = 16,      // walking after its target
  GOLEM_AIM,            // the arm drawn back: the lane of the fist marked
  GOLEM_FIST,           // the fist is flying (out and back): the golem waits for it, braced
  GOLEM_REST,           // a moment still with its fist back
  LIZARD_TAIL = 20,     // (the sun monitor) crouched, its tail drawn round (the circle marked), then the whip all round it
  GOLEM_GLOW,           // (the glowing golem) braced, glowing red-hot: its molten walk comes (EM_MOLTEN)
  GOLEM_BACK,           // (the golems) a step back after its touch, away from whoever it touched, then a moment still:
                        // nobody stays pinned between it and a wall
};

// Monster::el_act of the mini-bosses of Mercury (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h, of the
// Moon, EM_LEAP 8 .., luna.h, of Mars, EM_PULL 16 .., marte.h, and of Venus, EM_WIDE_BREATH 24 .., venere.h).
enum {
  EM_LONG_TONGUE = 32,  // the sun monitor: the long tongue along its lane, marked 1 s; whoever is caught is pulled
  EM_TAIL_SPIN,         // the sun monitor: the tail all round itself, its circle marked
  EM_BEAM_FAN,          // the prism: three beams in a fan (five in the flare), each along its lane marked
  EM_DOUBLE_FIST,       // the glowing golem: two rocket fists one after the other (Monster::el_run: the fists thrown)
  EM_MOLTEN,            // the glowing golem: it glows, then where it stamps it leaves pools of molten iron (el_t: frames)
  EM_BEAM_SWEEP,        // the prism: a beam that turns slowly across the sector marked in front of it
};

// What the rules and the drawings share. The phases a drawing follows keep their length in Monster::windup and count
// down in Monster::state_t, also for the mini-bosses.
// The tongue: its lane TONGUE_LEN long (as far as the walls let it), 2 * TONGUE_HALF wide, marked LIZARD_AIM_T frames;
// it pulls whoever it caught PULL_DIST metres at PULL_V. The sun monitor's long tongue: LONG_TONGUE, 2 * LONG_HALF wide,
// marked LONG_AIM_T, it pulls LONG_PULL; its tail: all round it within TAIL_R, the circle marked TAIL_WIND frames, then
// the whip lasts TAIL_SWEEP frames (whoever is in the circle when it comes is hit, once).
const float TONGUE_LEN = 3.2f, TONGUE_HALF = 0.3f, PULL_DIST = 1.2f, PULL_V = 6.0f;
const int LIZARD_AIM_T = 30;
const float LONG_TONGUE = 6.0f, LONG_HALF = 0.45f, LONG_PULL = 1.8f;
const int LONG_AIM_T = 60;
const float TAIL_R = 2.8f;
const int TAIL_WIND = 48, TAIL_SWEEP = 12;
// The crystal's beam: BEAM_LEN long at most (beam_len: to the first wall), 2 * BEAM_HALF wide, BEAM_Y above the ground,
// marked CRYSTAL_CHARGE_T frames (CRYSTAL_FLARE_T in the flare), drawn BEAM_SHOW_T frames after it fired.
const float BEAM_LEN = 10.0f, BEAM_HALF = 0.3f, BEAM_Y = 0.9f;
const int CRYSTAL_CHARGE_T = 48, CRYSTAL_FLARE_T = 30, BEAM_SHOW_T = 10;
// The prism's fan: its beams PRISM_FAN_A apart round Monster::el_yaw, as many as Monster::el_run (3, 5 in the flare),
// marked FAN_WIND frames. Its turning beam: the sector SWEEP_HALF on each side of Monster::el_yaw, SWEEP_LEN long (as far
// as the walls let it), marked SWEEP_WIND frames (MK_SWEEP: SWEEP_HALF is the half span of the fire salamander's breath,
// venere::FIRE_BREATH_HALF, so that the common drawing of the narrow sectors fits it: SWEEP_SPANS in models.cpp), then
// the beam turns from one edge to the other in SWEEP_T frames.
const float PRISM_FAN_A = 0.35f;
const int FAN_WIND = 54;
const float SWEEP_HALF = 0.85f, SWEEP_LEN = 8.0f;
const int SWEEP_WIND = 60, SWEEP_T = 120;
// The golem's fist: its lane marked GOLEM_AIM_T frames (the glowing golem's second one FIST2_AIM_T), FIST_BEYOND past its
// target (FIST_LEN long at most, as far as the walls let it: fist_reach), 2 * FIST_HALF wide, at FIST_Y above the ground,
// flying FIST_V m/s out and back: whoever it hit on its way out has 2 * FIST_BEYOND / FIST_V seconds to leave its lane
// before it comes back (a hero at the end of a lane, or with a wall just behind them, took both blows in a tenth of a
// second).
const float FIST_LEN = 10.5f, FIST_BEYOND = 2.5f, FIST_HALF = 0.45f, FIST_Y = 0.9f, FIST_V = 11.0f;
const int GOLEM_AIM_T = 42, FIST2_AIM_T = 36;
// The glowing golem's molten walk: it glows MOLTEN_WIND frames, then for MOLTEN_T frames (4 s) a pool of molten iron
// IRON_R wide where it stamps, every MOLTEN_STEP metres it walks (Monster::el_run counts them).
const int MOLTEN_WIND = 48, MOLTEN_T = 240;
const float MOLTEN_STEP = 0.9f, IRON_R = 1.0f;
// The spark flies SPARK_HOVER above the ground (the middle of its body).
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

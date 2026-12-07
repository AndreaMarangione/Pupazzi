// Mars (0.8): the functions its rows in MONS and BOSSES point to (worlds/registry.cpp), and the states
// its creatures share with their drawings (view/worlds/marte.cpp, marte_lune.cpp). The monsters and the
// mini-bosses are in worlds/marte.cpp, Phobos and Deimos in worlds/marte_lune.cpp. The design is in
// docs/PIANO.md (Marte), the division of the work in docs/pianeti/marte.md. What Mars brings to every
// planet (the sand storms, the cobwebs, the pull towards a point, the blow along a lane, a boss with two
// bodies) is in the common files: storm.cpp, combat.cpp, player.cpp, monsters.cpp (game_int.h,
// monsters_int.h).
#pragma once
#include "game/sim/registry.h"

namespace marte {

// --- monsters: one step of monster k (MonDef::update) ----------------------------------------------
// spider (the runner): fast; at 3 m it rears up and leaps along a short marked lane; a cobweb where it lands.
// sand_spitter (the shooter): under the sand (Monster::under), it comes out 6-9 m from a hero and shoots a jet
// of sand along a marked lane. devil (the swarm): little dust whirls that fly round their target, faster in a
// storm's wind (storm_on). rover (the big one): slow; it charges along a long marked lane, stunned against a
// wall; rover_hurt: stunned it takes more (MonDef::hurt, the armoured one too).
void spider(Game& g, Monster& m, int k);
void sand_spitter(Game& g, Monster& m, int k);
void devil(Game& g, Monster& m, int k);
void rover(Game& g, Monster& m, int k);
float rover_hurt(const Game& g, const Monster& m, float dmg);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// dust_devil, the great dust devil: it pulls whoever is within 4 m (pull_players); it calls the devils.
// giant_spider: a great leap onto a marked circle, three cobwebs in a fan; it calls the spiders.
// armored_rover: two charges in a row along marked lanes; it calls the sand spitters.
void dust_devil(Game& g, Monster& m, int k);
void giant_spider(Game& g, Monster& m, int k);
void armored_rover(Game& g, Monster& m, int k);

// --- Phobos and Deimos (BossDef) -------------------------------------------------------------------------
void moons_start(Game& g);
void moons_update(Game& g);
bool moons_force_act(Game& g, int act);           // tests: act is FD_*
float moons_hurt(const Game& g, float dmg);
bool moons_on_lane(const Game& g);

// --- states shared by the rules and the drawings ---------------------------------------------------------
// Monster::state of Mars's monsters. The states of mon (S_APPROACH 0, S_WINDUP 1, S_CHARGE 2, S_RECOVER 3,
// monsters_int.h) stay free for whoever wants them; a monster that has just come out of the ground, one
// that runs away and a mini-boss forced by the tests are in state 0. Where a drawing needs to know how far
// a phase has got, the monster keeps its length in Monster::windup and counts down in Monster::state_t
// (the drawing reads 1 - state_t / windup).
enum {
  SPIDER_RUN = 0,       // running after its target
  SPIDER_REAR = 4,      // within 3 m: front legs up, the short lane of its leap marked (MK_LANE)
  SPIDER_LEAP,          // the leap along the lane: it hurts whoever is in it
  SPIDER_LAND,          // landed: a cobweb (MK_WEB) where it stopped, a moment still
  SAND_UNDER = 8,       // under the sand (Monster::under): the mound that moves towards its spot
  SAND_AIM,             // out of the sand, its lane marked in front of it (0.6 s)
  SAND_JET,             // the jet of sand (lane_blow), then out of the ground a while
  SAND_DIVE,            // it dives back under the sand
  DEVIL_SPIN = 12,      // whirling round its target
  ROVER_DRIVE = 16,     // slow, after its target
  ROVER_AIM,            // its long lane marked (MK_LANE), the engine roaring
  ROVER_CHARGE,         // the charge along the lane
  ROVER_STUN,           // against a wall: stunned (rover_hurt: it takes more)
};

// Monster::el_act of Mars's mini-bosses (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h,
// and of the Moon, EM_LEAP 8 .. EM_BOULDER 11, luna.h).
enum {
  EM_PULL = 16,         // the great dust devil: it pulls whoever is within its marked circle
  EM_GREAT_LEAP,        // the giant spider: the great leap onto a marked circle (from Monster::way to cdx, cdz: crouched at
                        // way, then in the air), then three cobwebs in a fan
  EM_TWO_CHARGES,       // the armoured rover: two charges in a row, each along its marked lane
};

// Boss::form: which moon is down in the arena (the other one is up in the sky, at Boss::sky).
enum { FORM_FOBOS = 0, FORM_DEIMOS };

// Boss::act of Phobos and Deimos (worlds/marte_lune.cpp; their look in view/worlds/marte_lune.cpp). Besides
// form, body_r, body_h and sky (game_int.h) the moons use these fields of Boss:
//   wind       the frames of the windup of the move in progress (the drawing reads act_t / wind); the dashes:
//              of the dash in progress, whose lane was marked at act_t == end_t;
//   check      where the lane of the roll or of the dash in progress starts; where a jump or a change went up
//              from (the drawing);
//   act_yaw, lane, run   the lane in progress: its direction, how long it is, the metres run along it;
//   aim        where the moon of a jump or of a change comes down; the roll: where it bounces off the wall;
//   way        the roll: where the lane after the bounce ends; stuck_n: the roll, lanes left after this one
//              (1: it bounces at the end of this one); the dashes, those done;
//   crash      the roll: the lane in progress ends against an obstacle;
//   phase      how far the moon down has rolled or tumbled (over its radius: radians), for the drawing: it
//              starts again from 0 when a roll or a dash starts, and stays during the rest after it;
//   alt        attacks since the last change; last[form]: the last attack of each moon (its two in turn);
//   shots      half-frames to the next meteorite; idle_t: meteorites dropped so far (the heroes in turn);
//   under      while a moon is in the air (a jump, a change) nothing hits it and nobody bumps into it.
// A meteorite is a lob (SK_METEOR, Shot::r the radius of its red circle) from the moon in the sky.
enum {
  FD_NONE = -1,
  FD_ROLL = 0,          // Phobos rolls along a lane marked towards a hero (MK_LANE); against the wall at its end it bounces
                        // once (at aim) along a second lane marked with the first one, from aim to way
  FD_JUMP,              // Phobos jumps (crouched for the first third of Boss::wind, then in the air from check to aim) and
                        // comes down on a marked circle (MK_LOB), with the shock wave (MK_WAVE)
  FD_SWITCH,            // the change: in the first half of Boss::wind the moon down flies up into the sky, in the second the
                        // other falls on a marked circle with the wave (Boss::form changes half way)
  FD_ROAR,              // at 2/3 and at 1/3 of the health (after the cards): the eclipse. The moon in the sky comes over the
                        // other one (Boss::sky, by ROAR_ALIGN), they roar aligned, a meteorite at every hero, then it goes
                        // back to its place; from then on faster
  FD_REST,              // a moment still between two attacks
  FD_DASH,              // Deimos: three dashes in a row, each along a short lane marked before it (MK_LANE)
  FD_RING,              // Deimos spins on itself (Boss::wind) and shoots a ring of slow splinters (SK_SPLINTER), each along
                        // its spoke marked on the ground (MK_LANE): between two spokes, or jumping, nothing hits
  FD_COUNT
};
// The eclipse (FD_ROAR): the moon in the sky is over the moon down from act_t ROAR_ALIGN to ROAR_BACK (the drawing).
const int ROAR_ALIGN = 30, ROAR_BACK = 84;
// The moon in the sky is drawn this much smaller (far away; as big as the other one when it comes close, in the
// change and in the eclipse): its meteorites start from its face.
const float SKY_SCALE = 0.65f;

}  // namespace marte

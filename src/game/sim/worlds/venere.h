// Venus (0.9): the functions its rows in MONS and BOSSES point to (worlds/registry.cpp), and the states
// its creatures share with their drawings (view/worlds/venere.cpp, venere_drago.cpp). The monsters and the
// mini-bosses are in worlds/venere.cpp, the lava dragon in worlds/venere_drago.cpp, where whoever they throw up lands
// in worlds/venere_lancio.cpp. The design is in
// docs/PIANO.md (Venere), the division of the work in docs/pianeti/venere.md. What Venus brings to every
// planet (the ground that burns, the lava that rises, the pools, swimming in the lava, a boss that flies) is in
// the common files: lava.cpp, combat.cpp, player.cpp, monsters.cpp (game_int.h, monsters_int.h).
#pragma once
#include "game/sim/registry.h"

namespace venere {

// --- monsters: one step of monster k (MonDef::update) ----------------------------------------------
// salamander (the runner): fast; in the lava it swims under it (Monster::under: its crest, nothing reaches it), faster,
// and comes out next to a hero; at 2.5 m its throat swells with the sector of its breath marked, then the flame.
// acid_spitter (the shooter): a fleshy bulb that moves slowly on its roots, 6-9 m from its target; a drop of acid in
// an arc (SK_ACID) on the circle where the hero is, a pool of acid there (never more than a few fresh ones on the map).
// gnat (the swarm): sulfur gnats that fly round their target over the lava, the acid and the low walls and dart in to
// sting it, one at a time; gnat_defeated (MonDef::defeated): the little cloud of sulfur where one falls (POOL_SULFUR;
// two clouds never overlap, a few at most). turtle (the big one): very slow; it plants itself, its volcano smokes and
// erupts three bubbles of lava (SK_MAGMA), one after another, each on a hero with its circle; turtle_hurt
// (MonDef::hurt): closed in its shell it takes nothing (the mountain turtle).
void salamander(Game& g, Monster& m, int k);
void acid_spitter(Game& g, Monster& m, int k);
void gnat(Game& g, Monster& m, int k);
void gnat_defeated(Game& g, const Monster& m);
void turtle(Game& g, Monster& m, int k);
float turtle_hurt(const Game& g, const Monster& m, float dmg);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// fire_salamander: a wide and long breath; it dives into the lava or under the ground and comes up under the hero who
// has hurt it most (the circle of 2 m marked 1 s); three salamanders at half health. acid_flower: three drops in a fan;
// every third attack the acid rain, seven drops marked one by one round a hero; gnats at 2/3 and 1/3. mountain_turtle:
// an eruption of five bubbles; at 2/3 and 1/3 into its shell (2 s, nothing hurts it), then it rolls along a marked
// lane; acid spitters at 2/3 and 1/3. Each one reaches a hero in a nook too narrow for it (the dive, the rain, the
// eruption).
void fire_salamander(Game& g, Monster& m, int k);
void acid_flower(Game& g, Monster& m, int k);
void mountain_turtle(Game& g, Monster& m, int k);

// --- where whoever a blow throws up lands (worlds/venere_lancio.cpp: the fire salamander's dive, the dragon) --------
// Ground a hero can land on and walk away from (cool_cell): a cell of the zone that stops nobody who walks, no hole, no
// lava or acid, no crust while the lava rises or is about to. land_pieces labels the pieces of it that hold together and
// returns the largest (the ground round a lake, with the islands joined to it by a bridge); then piece_at says the piece
// at p (-1: none).
bool cool_cell(const Game& g, int cx, int cz);
int land_pieces(const Game& g);
int piece_at(const Game& g, Vec3 p);
// The body that comes up where a blow is and shoves whoever it finds in it out of it: its middle and radius (0: none),
// up to which height of their feet, and whether a little at every frame (a mini-boss: separate) or at once (a boss:
// boss_push, whatever their height).
struct Shove {
  Vec3 c;
  float r, top;
  bool gradual;
};
// How far from where they stand whoever is thrown lands: at least, preferably, at most; never carried faster than vmax.
struct TossReach {
  float min, pref, far, vmax;
};
// Hero j, hit by a blow from c, thrown up h metres: onto the safe ground nearest to tr.pref metres from where they are
// (never where it burns or is about to, a pool, a hole, a wall, a mark of a blow still to come, the body), away from c if
// it can, along a way free of walls (the real flight, the shove of the body included); straight up if there is none.
// Returns where they will land.
Vec3 toss_safe(Game& g, int j, Vec3 c, float h, const TossReach& tr, const Shove& body);

// --- the lava dragon (BossDef) -------------------------------------------------------------------------
void dragon_start(Game& g);
void dragon_update(Game& g);
bool dragon_force_act(Game& g, int act);          // tests: act is DA_*
float dragon_hurt(const Game& g, float dmg);
bool dragon_on_lane(const Game& g);

// --- states shared by the rules and the drawings ---------------------------------------------------------
// Monster::state of the monsters of Venus. The states of mon (S_APPROACH 0, S_WINDUP 1, S_CHARGE 2, S_RECOVER 3,
// monsters_int.h) stay free for whoever wants them; a monster that has just come out of the ground, one that
// runs away and a mini-boss forced by the tests are in state 0. Where a drawing needs to know how far a phase has
// got, the monster keeps its length in Monster::windup and counts down in Monster::state_t (the drawing reads
// 1 - state_t / windup).
enum {
  SALA_RUN = 0,         // running after its target (on the ground, on the lava, on the acid: all the same to it)
  SALA_SWIM = 4,        // under the lava (Monster::under): the crest that moves, towards the shore nearest to its target;
                        // (the fire salamander) under the lava or the ground in its dive (EM_DIVE_UNDER)
  SALA_PUFF,            // within reach: the throat swells, the sector of its breath marked in front of it (MK_SWEEP)
  SALA_BREATH,          // the flame in the sector: whoever is in it is hit once
  SALA_REST,            // a moment still after the breath, or just come out of the lava or of the ground
  ACID_KEEP = 8,        // keeping its distance on its roots (it backs off slowly if a hero comes near)
  ACID_AIM,             // the bulb swells: the drop comes soon (its circle is marked when it spits)
  ACID_SPIT,            // the spit; then a moment still
  ACID_RAIN,            // (the acid flower) its mouth turned up to the sky: the drops of its rain fall one by one
  GNAT_FLY = 12,        // flying round its target (Monster::strafe: which way), or after it from afar
  GNAT_DART,            // darting in to sting its target, then back out (one gnat at a time on a hero)
  TURTLE_WALK = 16,     // very slow, after its target
  TURTLE_SMOKE,         // planted, the volcano on its shell smokes: the bubbles come soon
  TURTLE_ERUPT,         // the eruption: the bubbles one after another (each with its circle), then a moment still
  TURTLE_SHELL,         // (the mountain turtle) closed in its shell: it takes nothing
  TURTLE_ROLL,          // (the mountain turtle) rolling along its marked lane
};

// Monster::el_act of the mini-bosses of Venus (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h,
// of the Moon, EM_LEAP 8 .. EM_BOULDER 11, luna.h, and of Mars, EM_PULL 16 .. EM_DRILL_RING 19, marte.h).
enum {
  EM_WIDE_BREATH = 24,  // the fire salamander: the wide and long breath, its sector marked first
  EM_DIVE_UNDER,        // the fire salamander: under the ground or the lava from Monster::way to (cdx, cdz), the circle marked there
  EM_ACID_FAN,          // the acid flower: three drops in a fan
  EM_BIG_ERUPT,         // the mountain turtle: five bubbles of lava
  EM_SHELL_ROLL,        // the mountain turtle: into its shell (2 s, nothing hurts it), then the roll along a marked lane
  EM_ACID_RAIN,         // the acid flower: the rain, seven drops falling one by one round a hero, each with its circle
};

// What the rules and the drawings share: the salamander's breath, a sector SALA_BREATH_R long and
// 2 * SALA_BREATH_HALF wide marked for SALA_PUFF_T frames, the flame for SALA_FLAME_T; the fire salamander's
// wide breath (FIRE_BREATH_*, the same way); the turtle's volcano smokes TURTLE_SMOKE_T frames before the
// eruption, then a bubble every ERUPT_GAP frames; the fire salamander comes out of the ground at the end of DIVE_T
// frames, its circle DIVE_R wide. The phases a drawing follows keep their length in Monster::windup and count down in
// Monster::state_t, also for the mini-bosses.
// (The marks on the ground of the sectors of Venus are drawn for these spans: models.cpp, SWEEP_SPANS.)
const float SALA_BREATH_R = 3.0f, SALA_BREATH_HALF = 0.55f;
const int SALA_PUFF_T = 30, SALA_FLAME_T = 18;
const float FIRE_BREATH_R = 5.0f, FIRE_BREATH_HALF = 0.85f;
const int FIRE_BREATH_WIND = 45, FIRE_BREATH_FLAME = 24;
const int TURTLE_SMOKE_T = 48, ERUPT_GAP = 10;
const float DIVE_R = 2.0f;
const int DIVE_T = 60;

// Boss::act of the lava dragon (worlds/venere_drago.cpp; its look in view/worlds/venere_drago.cpp). Besides what
// every boss has, the dragon uses these fields of Boss:
//   under      under the lava (swimming: nothing reaches it, the view draws its wake on the lava) or high in the air
//              (boss_fly: from BOSS_ALOFT up);
//   fly_h      how high it flies (boss_fly; 0 on the ground or in the lava);
//   aim        where it comes out of the lava (the shore near a hero), where it swoops down;
//   way        swimming: the next cell of its way (under the lava, or under a bridge); flying: where it goes;
//   check      where a swoop starts from (in the air);
//   act_yaw    the direction of its breath, of its tail blow; wind: the frames of the windup of the move in progress (the
//              drawing reads act_t / wind); run: the height a dive or a swoop starts from;
//   shots      bubbles of lava still to come in a volley; end_t: act_t of the last one (the drawing: the head snaps);
//   alt        attacks made since it came out of the lava; cd: frames still out of the lava (before the start: the wait);
//   queued     what follows the flight: DA_SWOOP, or DA_DIVE (back into the lava);
//   idle_t     the hero it came out at last (the turn); stuck_n: how many times it has come out (in the last phase every
//              other time it flies instead);
//   amp        how far out of the lava it is, 0..1; check_t: frames since it came out; phase: the metres it swam (the
//              drawing);
//   aggro      the recent damage of every hero (whoever hurt it the most lately is the one it comes out at);
//   hitmask    the heroes already hit by the move in progress (the flame: by its blast, then they burn while in it).
enum {
  DA_NONE = -1,
  DA_SWIM = 0,          // under the lava towards the shore near a hero (the wake of bubbles that moves, only on the lava)
  DA_EMERGE,            // the lava boils on the circle marked at the shore (MK_LOB, 1 s), then it comes out: whoever is there is thrown in the air
  DA_BREATH,            // the breath of fire: a sector marked in front of it, then the flame (MK_SWEEP)
  DA_BUBBLES,           // bubbles of lava in an arc at the heroes far away (SK_MAGMA, each with its circle)
  DA_DIVE,              // it dives back into the lava
  DA_ROAR,              // at 2/3 and at 1/3 of its health (after the cards): it roars and the lava rises (lava_rise), then faster
  DA_FLY,               // (the last phase) it rises out of the lava and flies over the arena (Boss::fly_h): nothing hits it up there
  DA_SWOOP,             // it swoops down on a marked circle with the shock wave
  DA_REST,              // a moment still out of the lava
  DA_TAIL,              // the blow of the tail at whoever stands behind it: the sector behind marked (MK_SWEEP), then the sweep
  DA_DAZED,             // lying where it swooped down, dazed: the hits deal 50% more
  DA_COUNT
};
// What the drawing needs of the moves: the breath's sector (DRAGON_BREATH_R long, 2 * DRAGON_BREATH_HALF wide), the
// tail's (DRAGON_TAIL_R, behind it), the windups and the lengths (frames), the height of the flight.
const float DRAGON_BREATH_R = 8.0f, DRAGON_BREATH_HALF = 0.42f;
const int DRAGON_EMERGE_T = 60, DRAGON_BREATH_WIND = 60, DRAGON_FLAME_T = 90, DRAGON_DIVE_T = 40;
const float DRAGON_TAIL_R = 4.6f;
const int DRAGON_TAIL_WIND = 36, DRAGON_TAIL_SWEEP = 10;
const int DRAGON_SWOOP_T = 72, DRAGON_DAZED_T = 120, DRAGON_RISE_T = 14;
const float DRAGON_FLY_H = 4.5f;

}  // namespace venere

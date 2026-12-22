// Uranus (0.13, docs/PIANO.md, docs/pianeti/urano.md): the states and the numbers that the rules of its monsters
// (worlds/urano.cpp) and of its boss, the methane yeti (worlds/urano_yeti.cpp), share with their drawings (view/worlds/urano.cpp,
// urano_yeti.cpp). Its novelties, the slick ice and the heroes closed in the ice, are common: worlds/urano_gelo.cpp.
#pragma once
#include "game/sim/game_int.h"

namespace urano {

// --- monsters (worlds/urano.cpp) ---------------------------------------------------------------------------------

void wolf(Game& g, Monster& m, int k);            // the frost wolf: the pack closes round a hero, leaps along a marked lane, howls
void penguin(Game& g, Monster& m, int k);         // the snowballer: three snowballs side by side; it slips away on its belly
void bat(Game& g, Monster& m, int k);             // the frost bats: a swaying curtain, one swoop at a time, then up out of reach
void walrus(Game& g, Monster& m, int k);          // the methane walrus: the tusks, the slide on its belly that leaves slick ice
float walrus_hurt(const Game& g, const Monster& m, float dmg);   // dazed against a wall it takes half as much again
void pack_leader(Game& g, Monster& m, int k);     // the leader of the pack: three leaps in a row, then out of breath
void penguin_king(Game& g, Monster& m, int k);    // the penguin king: the giant snowball that rolls and grows, five snowballs
void great_walrus(Game& g, Monster& m, int k);    // the great walrus: the slide that bounces twice, the tusks with a wave to jump

// Monster::state (0 just out of the ground, 1..3 the common ones). A phase that the drawing follows keeps its length in
// Monster::windup and counts down in Monster::state_t.
enum {
  WOLF_STALK = 0,       // on its side of the ring round its hero
  WOLF_CROUCH = 4,      // crouching: the lane of its leap marked
  WOLF_LEAP,            // in the leap
  WOLF_REST,            // landing; the leader out of breath (BREATH_T: the moment to strike it)
  WOLF_HOWL,            // howling: struck now it falls silent
  PEN_WALK = 10,        // keeping its distance
  PEN_THROW,            // winding up, then a snowball every THROW_EVERY frames (Monster::el_swarm: those thrown)
  PEN_BELLY,            // slipping away on its belly
  PEN_REST,
  PEN_PUSH,             // (the king) pushing the giant snowball: its lane marked
  BAT_FLUTTER = 16,     // in the curtain in front of its hero
  BAT_AIM,              // still in the air: the lane of its swoop marked
  BAT_SWOOP,            // down along it
  BAT_RISE,             // up out of reach, then back down into the curtain
  WAL_WALK = 20,        // towards the nearest hero
  WAL_TUSKS,            // its head up: the circle of its tusks marked in front of it
  WAL_AIM,              // on its belly: the lane of the slide marked
  WAL_SLIDE,            // sliding along it, slick ice behind it
  WAL_DAZED,            // it ended against something: dazed, and it takes more
  WAL_REST,
};
// Monster::el_act of its mini-bosses (after those of Saturn, EM_THREE_PASSES 48 ..).
enum {
  EM_THREE_LEAPS = 56,  // the leader: LEAPS leaps (Monster::el_swarm: those begun)
  EM_BIGBALL,           // the king: the giant snowball
  EM_VOLLEY,            // the king: five snowballs in a row
  EM_BELLY,             // the king: slipping away from the heroes
  EM_LONG_SLIDE,        // the great walrus: the slide that bounces (Monster::chain, nchain)
  EM_TUSK_WAVE,         // the great walrus: the tusks and their wave
};

// The wolf: PACK_RING from its hero, each one of the pack on its own side; from LEAP_NEAR to LEAP_FAR it leaps LEAP_LEN metres in
// all, marked LEAP_WIND frames. With at least two more within HOWL_R it howls HOWL_T frames: they all go HOWL_K times as fast for
// HOWL_LAST frames.
const float PACK_RING = 4.0f, LEAP_NEAR = 1.6f, LEAP_FAR = 5.6f, LEAP_LEN = 5.6f, LEAP_SPEED = 11.0f, HOWL_R = 9.0f, HOWL_K = 1.3f;
const int LEAP_WIND = 34, HOWL_T = 48, HOWL_LAST = 300, HOWL_EVERY = 600, LEAPS = 3, BREATH_T = 90;
// The penguin: from THROW_NEAR to THROW_FAR; THROW_WIND frames, then a snowball every THROW_EVERY, on circles of BALL_R side by
// side (BALL_SIDE apart), in the air BALL_T seconds; whoever is caught goes slower CHILL_T frames. With a hero within BELLY_NEAR it
// slips away BELLY_LEN metres. The king's giant snowball: BIG_LEN metres, from BIG_R0 to BIG_R1 wide, marked BIG_WIND frames.
const float THROW_NEAR = 5.0f, THROW_FAR = 10.0f, BALL_R = 0.95f, BALL_SIDE = 2.05f, BALL_T = 1.0f, BELLY_NEAR = 3.2f, BELLY_LEN = 5.0f, BELLY_SPEED = 8.0f;
const float BIG_LEN = 14.0f, BIG_R0 = 0.55f, BIG_R1 = 1.15f, BIG_SPEED = 8.5f;
const int THROW_WIND = 26, THROW_EVERY = 12, CHILL_T = 90, BIG_WIND = 56;
// The bats: BAT_RING from their hero, BAT_HOVER over the ground; the swoop SWOOP_LEN long, marked SWOOP_WIND frames; then
// BAT_UP_T frames at BAT_UP metres, out of reach.
const float BAT_RING = 3.1f, BAT_HOVER = 1.3f, SWOOP_LEN = 5.6f, SWOOP_HALF = 0.22f, SWOOP_SPEED = 9.0f, BAT_UP = 3.4f;
const int SWOOP_WIND = 34, BAT_UP_T = 90;
// The walrus: within TUSK_NEAR the tusks (a circle of TUSK_R at TUSK_AHEAD, TUSK_T frames); from SLIDE_NEAR to SLIDE_FAR the slide,
// SLIDE_LEN metres at most, marked SLIDE_WIND frames, a patch of slick ice every metre behind it (TRAIL_ICE_R, TRAIL_ICE_T). Against
// something: dazed DAZED_T frames, and the hits count DAZED_K times. The great one bounces twice: SLIDE_LONG metres in all.
const float TUSK_NEAR = 2.8f, TUSK_R = 2.0f, TUSK_AHEAD = 1.2f, SLIDE_NEAR = 3.6f, SLIDE_FAR = 9.0f, SLIDE_LEN = 10.0f, SLIDE_SPEED = 8.5f, SLIDE_LONG = 17.0f;
const float TRAIL_ICE_R = 0.95f, DAZED_K = 1.5f;
const int TUSK_T = 52, SLIDE_WIND = 52, TRAIL_ICE_T = 360, DAZED_T = 120;

// A path along the ground that bounces: from `from` towards yaw for a body of radius r, len metres in all, turned back by what it
// meets at most `bounces` times (a stretch shorter than LEG_LEAST is not begun). out[0] `from`, then the corners: how many
// stretches (at most 3). *wall: the last one ends against something.
const float LEG_LEAST = 1.5f;
int bounce_path(Game& g, Vec3 from, float yaw, float r, float len, int bounces, Vec3* out, bool* wall);

// --- the methane yeti (worlds/urano_yeti.cpp) ------------------------------------------------------------------------

// Boss::act. act_yaw the way of the breath and of the stretch of the avalanche in progress; Boss::path its corners (path_n stretches, path_i the one in progress); shots what is
// still to come of the volley; alt the moves made; aim where it lands; exposed 1 while it is dazed.
enum {
  YA_NONE = -1,
  YA_WALK = 0,          // walking up to its hero, looking at them
  YA_ROLL,              // the avalanche: rolled up along marked lanes that bounce, slick ice behind it
  YA_BREATH,            // the breath of methane: a sector that closes in the ice whoever is in it
  YA_STOMP,             // up onto a marked circle, then a wave to jump; the ground it lands on stays frozen
  YA_BALLS,             // snowballs on circles marked under the heroes
  YA_ROAR,              // at 2/3 and 1/3 of its health: "LO YETI GELA TUTTO!", great patches of slick ice
  YA_DAZED,             // it rolled into a pillar: dazed, the hits count more
  YA_REST,              // back on its feet after a move
  YA_COUNT
};
const float YETI_ROLL_R = 1.25f, ROLL_SPEED[3] = { 8.0f, 8.8f, 9.6f }, ROLL_LEN = 20.0f, BREATH_R = 7.0f, STOMP_R = 2.4f, STOMP_WAVE_R = 9.0f, YETI_DAZED_K = 1.5f;
const float STOMP_H = 3.2f, ICE_PATCH_R = 2.5f;
const int YETI_ROLL_WIND = 62, BREATH_WIND = 66, STOMP_WIND = 66, STOMP_WAVE_T = 70, ROAR_T = 90, YETI_DAZED_T = 220, STOMP_ICE_T = 420, ROAR_ICE_T = 1200;

void yeti_start(Game& g);
void yeti_update(Game& g);
bool yeti_force_act(Game& g, int act);
float yeti_hurt(const Game& g, float dmg);
bool yeti_on_lane(const Game& g);

}  // namespace urano

// Saturn (0.12, docs/PIANO.md, docs/pianeti/saturno.md): the states and the numbers that the rules of its monsters
// (worlds/saturno.cpp) and of its boss, the Guardian of the Rings (worlds/saturno_guardiano.cpp), share with their drawings
// (view/worlds/saturno.cpp, saturno_guardiano.cpp). Its novelty, the blocks of the rings that slide, is common: sim/slide.cpp.
#pragma once
#include "game/sim/game_int.h"

namespace saturno {

// --- monsters (worlds/saturno.cpp) -----------------------------------------------------------------------------

void skater(Game& g, Monster& m, int k);          // the ring skater: glides round its hero, then the pass along a lane that bounces once
void slinger(Game& g, Monster& m, int k);         // the ice slinger: lobs a stone that breaks in three where it lands
void shard(Game& g, Monster& m, int k);           // the shards of the rings: a little ring round a hero, one dart at a time
void colossus(Game& g, Monster& m, int k);        // the ice colossus: the pound, then the crack of spikes along a lane
void skater_king(Game& g, Monster& m, int k);     // the king of the skaters: three passes one after the other, then out of breath
void great_slinger(Game& g, Monster& m, int k);   // the great slinger: a row of stones that runs after its hero, then it slips away
void cassini(Game& g, Monster& m, int k);         // the colossus of Cassini: three cracks in a fan; at half health out of its shell
float cassini_hurt(const Game& g, const Monster& m, float dmg);   // out of its shell the mini-boss takes a quarter more
void colossus_defeated(Game& g, const Monster& m);                // the colossus breaks into shards

// Monster::state (0 just out of the ground, 1..3 the common ones). A phase that the drawing follows keeps its length in
// Monster::windup and counts down in Monster::state_t.
enum {
  SKATE_GLIDE = 0,      // gliding round its target in wide curves (Monster::strafe: which way)
  SKATE_CROUCH = 4,     // crouching: the lane of its pass marked, with the stretch after the bounce (Monster::chain, nchain)
  SKATE_PASS,           // along its lane at PASS_SPEED
  SKATE_REST,           // braking after the pass; the king out of breath (PANT_T: the moment to strike it)
  SLING_WALK = 10,      // keeping its distance
  SLING_SWING,          // swinging the sling over its head: the circle marked under its target
  SLING_REST,           // the stone has gone
  SHARD_ORBIT = 16,     // turning round its hero
  SHARD_AIM,            // still, glittering: the short lane of its dart marked
  SHARD_DART,           // darting along it
  COL_WALK = 20,        // towards the nearest hero
  COL_RAISE,            // its arms up: the circle in front of it and the lane of the crack marked together
  COL_CRACK,            // it has pounded the ground: the spikes run out along the lane
  COL_REST,             // pulling its fists out of the ice
  COL_SHED,             // (Cassini) its shell breaking off, at half health
};
// Monster::el_act of its mini-bosses (after those of Jupiter, EM_TWO_CHARGES 40 ..).
enum {
  EM_THREE_PASSES = 48, // the king: PASSES passes (Monster::el_swarm: those begun)
  EM_ROW,               // the great slinger: its row of stones (el_swarm: those thrown)
  EM_SLIP,              // the great slinger: slipping away from the heroes
  EM_FAN_CRACKS,        // Cassini: the pound and its three cracks
  EM_SHED,              // Cassini: out of its shell
};

// The skater: from PASS_NEAR to PASS_FAR from its target, PASS_LEN metres in all (a wall or a block of the rings turns it back
// once, as a ball on a cushion, if at least PASS_LEAST is left), marked PASS_WIND frames, PASS_HALF wide on each side beyond
// its body.
const float SKATE_RING = 5.0f, PASS_NEAR = 2.5f, PASS_FAR = 8.0f, PASS_LEN = 9.0f, PASS_LEAST = 1.5f, PASS_SPEED = 11.0f;
const int PASS_WIND = 48, PASSES = 3, PANT_T = 90;
// The king, at a hero whom no pass of his can reach (a nook too narrow for him): after NOOK_T frames he goes up to them and turns on
// himself, on a circle of SPIN_R round him marked as long as a pass.
const float SPIN_R = 2.4f;
const int NOOK_T = 120;
// The slinger: from SLING_NEAR to SLING_FAR; the circle of its stone (STONE_R) marked with the swing (SLING_T) and the flight
// (STONE_T seconds); the stone breaks into three pieces that land PIECE_FAR metres further on, on circles of PIECE_R, after
// PIECE_T seconds.
const float SLING_NEAR = 5.0f, SLING_FAR = 11.0f, STONE_R = 1.2f, STONE_T = 1.0f, PIECE_R = 0.8f, PIECE_FAR = 2.1f, PIECE_T = 0.75f;
const int SLING_T = 30, ROW_N = 5, ROW_EVERY = 20;
// The shards: SHARD_RING from their hero, SHARD_HOVER over the ground; the dart SHARD_LEN long, marked SHARD_WIND frames.
const float SHARD_RING = 2.6f, SHARD_HOVER = 1.0f, SHARD_LEN = 5.2f, SHARD_HALF = 0.2f, SHARD_SPEED = 9.0f;
const int SHARD_WIND = 36;
// The colossus: within POUND_NEAR it raises its arms POUND_T frames; the circle POUND_R at POUND_AHEAD in front of it, and the
// crack CRACK_LEN long, CRACK_HALF wide on each side, that comes CRACK_T frames after the pound. Cassini: three of them, CRACK_FAN
// radians apart; out of its shell (SHED_T frames) it goes SHED_SPEED times as fast and takes SHED_HURT times the damage.
const float POUND_NEAR = 3.4f, POUND_R = 2.2f, POUND_AHEAD = 1.5f, CRACK_LEN = 6.5f, CRACK_HALF = 0.55f, CRACK_FAN = 0.6f;
const int POUND_T = 54, CRACK_T = 30, SHED_T = 60;
const float SHED_SPEED = 1.6f, SHED_HURT = 1.25f;

// --- the Guardian of the Rings (worlds/saturno_guardiano.cpp) -----------------------------------------------------

// Its ring: RING_N blocks of ice at GUARD_RING_R from its middle, turning (Boss::phase, the common Boss::ring_hp: combat.cpp,
// boss_ring_at): a straight shot stops on the block it meets (RING_HP of health each, more with more heroes), and passes
// between two of them. With RING_OPEN blocks left or fewer the ring gives way: the guardian is exposed (Boss::exposed)
// EXPOSED_T frames, dazed, and takes EXPOSED_HURT times the damage; then it calls the blocks back.
// Boss::act: what it does between and during its moves. act_yaw the way of the throw; shots what is still to come of the move
// (waves, blocks, throws); alt the moves made; cd the frames waited for a hero in the air; lane the length of the throw.
enum {
  GA_NONE = -1,
  GA_SIT = 0,           // sitting in the middle, its ring turning, looking at the hero it is after
  GA_THROW,             // a block of its ring along a marked lane, out and back (SK_BLOCK)
  GA_WAVES,             // it pounds the void: two rings of shock, one after the other, that run out over the arena: jump them
  GA_RAIN,              // blocks of ice on circles marked under the heroes (SK_ICE)
  GA_CALL,              // at 2/3 and 1/3 of its health: "IL GUARDIANO MUOVE I BLOCCHI!", the blocks of the arena start sliding
  GA_EXPOSED,           // its ring broken: dazed, its core uncovered
  GA_MEND,              // the blocks come back round it
  GA_COUNT
};
const int RING_N = 8, RING_OPEN = 2;
const float GUARD_R = 1.7f, GUARD_RING_R = 2.9f, RING_BLOCK_R = 0.62f, RING_HP = 90.0f, EXPOSED_HURT = 1.5f;
const float THROW_LEN = 12.0f, THROW_HALF = 0.75f, WAVE_R = 11.0f, RAIN_R = 1.4f;
const int THROW_WIND = 60, WAVES_WIND = 54, WAVE_FRAMES = 78, WAVE_GAP = 54, RAIN_EVERY = 16, CALL_T = 90, EXPOSED_T = 300, MEND_T = 50;

void guardian_start(Game& g);
void guardian_update(Game& g);
bool guardian_force_act(Game& g, int act);
float guardian_hurt(const Game& g, float dmg);
bool guardian_on_lane(const Game& g);

}  // namespace saturno

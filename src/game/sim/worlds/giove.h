// Jupiter (0.11): the functions its rows in MONS and BOSSES point to (worlds/registry.cpp), and the states its creatures
// share with their drawings (view/worlds/giove.cpp, giove_macchia.cpp). The monsters and the mini-bosses are in
// worlds/giove.cpp (slice G1), the Great Red Spot in worlds/giove_macchia.cpp (slice G2). The design is in docs/PIANO.md
// (Giove), the division of the work in docs/pianeti/giove.md. What Jupiter brings to every planet (the gusts, the updrafts,
// the void of the clouds and swimming in it, the charge along a lane, the lightning that jumps, the eye of the boss, Nembo)
// is in the common files: storm.cpp, player.cpp, monsters.cpp (mon::charge_*, mon::chain_*, mon::sector_blow), combat.cpp
// (SK_BOLT, SK_ICE, Boss::shut) (game_int.h, monsters_int.h).
#pragma once
#include "game/sim/registry.h"

namespace giove {

// --- monsters: one step of monster k (MonDef::update) ----------------------------------------------
// ram (the charger): it walks with purpose; at RAM_NEAR..RAM_FAR from its target it paws the ground with the lane of its
// charge marked (RAM_LANE long as far as it is free, RAM_PAW_T frames), then it charges along it at RAM_SPEED (charge_run):
// whoever it meets takes its damage and is pushed aside RAM_SIDE (never into the void); against a wall, or at the edge of the
// void, it stands stunned RAM_DAZED_T.
// eel (the shooter): it swims in the clouds round the islands (Monster::under: nothing reaches it, as the salamander under the
// lava), comes out at the edge of an island near a hero for EEL_OUT_T: the lane of its bolt marked (EEL_BOLT_LEN, beam_len: the
// walls stop it; EEL_AIM_T), then the bolt (beam_blow); then back into the clouds. One bolt at a time on the same hero.
// jelly (the swarm): it floats slowly towards the nearest hero, the gusts carry it (MonDef::windborne); it stings by touching,
// one at a time on the same hero.
// whale (the big one): huge and slow, it floats over the islands and the void; at WHALE_NEAR..WHALE_FAR the fan of its blow
// marked in front of it (WHALE_BLOW_T), then whoever is in it takes the damage and is pushed back WHALE_BACK (never into the
// void: sector_blow); whoever touches it takes half its damage.
void ram(Game& g, Monster& m, int k);
void eel(Game& g, Monster& m, int k);
void jelly(Game& g, Monster& m, int k);
void whale(Game& g, Monster& m, int k);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// thunder_ram: two charges one after the other along two lanes marked; at the end of the second the stomp (a circle STOMP_R
// round itself marked STOMP_T, then the shock wave); rams at half health. eel_king: it comes out of the clouds at three edges in
// turn; the lightning that jumps (chain_plan: the lane to the nearest hero and from there to the second, marked together
// CHAIN_T, then chain_fire); jellies at 2/3 and 1/3. storm_whale: the wide blow (WIDE_BLOW_*); it dives into the clouds and
// comes up under a hero on a circle marked SURFACE_T (SURFACE_R); jellies at 2/3 and 1/3.
void thunder_ram(Game& g, Monster& m, int k);
void eel_king(Game& g, Monster& m, int k);
void storm_whale(Game& g, Monster& m, int k);

// --- the Great Red Spot (BossDef) -------------------------------------------------------------------------
void spot_start(Game& g);
void spot_update(Game& g);
bool spot_force_act(Game& g, int act);            // tests: act is MA_*
float spot_hurt(const Game& g, float dmg);
bool spot_on_lane(const Game& g);

// --- states shared by the rules and the drawings ---------------------------------------------------------
// Monster::state of the monsters of Jupiter. The states of mon (S_APPROACH 0, S_WINDUP 1, S_CHARGE 2, S_RECOVER 3,
// monsters_int.h) stay free for whoever wants them; a monster that has just come out of the ground, one that runs away, a
// stunned one and a mini-boss forced by the tests are in state 0. Where a drawing needs to know how far a phase has got, the
// monster keeps its length in Monster::windup and counts down in Monster::state_t (the drawing reads 1 - state_t / windup).
enum {
  RAM_WALK = 0,         // after its target
  RAM_PAW = 4,          // pawing the ground: the lane of its charge marked in front of it (MK_LANE)
  RAM_CHARGE,           // charging along its lane (mon::charge_run)
  RAM_DAZED,            // stopped by a wall or by the edge of the void: stunned
  RAM_REST,             // a moment still after its charge
  EEL_SWIM = 8,         // in the clouds (Monster::under): towards the edge nearest to its target
  EEL_OUT,              // out at the edge of an island: the lane of its bolt marked
  EEL_BOLT,             // the bolt has gone: a moment still, then back into the clouds
  JELLY_FLOAT = 12,     // floating towards the nearest hero (Monster::strafe: the way it sways)
  JELLY_STING,          // it has stung: floating back a little
  WHALE_FLOAT = 16,     // floating after its target, over the islands and the void
  WHALE_BLOW,           // the fan of its blow marked in front of it (MK_SWEEP), then the blow
  WHALE_REST,           // a moment still after its blow
  WHALE_DIVE,           // (the storm whale) under the clouds (Monster::under) towards the hero it comes up under
};

// Monster::el_act of the mini-bosses of Jupiter (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h, of the Moon,
// EM_LEAP 8 .., luna.h, of Mars, EM_PULL 16 .., marte.h, of Venus, EM_WIDE_BREATH 24 .., venere.h, and of Mercury,
// EM_LONG_TONGUE 32 .., mercurio.h).
enum {
  EM_TWO_CHARGES = 40,  // the thunder ram: two charges one after the other, each along its lane marked (el_run: the charges)
  EM_STOMP,             // the thunder ram: the stomp, the circle round itself marked, then the shock wave
  EM_CHAIN,             // the eel king: the lightning that jumps, its lanes marked together
  EM_WIDE_BLOW,         // the storm whale: the wide blow, its fan marked
  EM_SURFACE,           // the storm whale: under the clouds, then up under a hero on its circle marked
};

// What the rules and the drawings share (PLACEHOLDER numbers of the contract: G1 sets its own, keeping the names).
// The ram: its lane RAM_LANE long at most, marked RAM_PAW_T frames, run at RAM_SPEED; whoever it meets is pushed aside RAM_SIDE.
const float RAM_LANE = 8.0f, RAM_SPEED = 9.0f, RAM_SIDE = 1.5f, RAM_NEAR = 4.0f, RAM_FAR = 9.0f;
const int RAM_PAW_T = 48, RAM_DAZED_T = 60;
// The eel's bolt: its lane EEL_BOLT_LEN long at most (to the first wall), 2 * EEL_BOLT_HALF wide, EEL_BOLT_Y high, marked
// EEL_AIM_T frames; out of the clouds EEL_OUT_T frames at most.
const float EEL_BOLT_LEN = 9.0f, EEL_BOLT_HALF = 0.3f, EEL_BOLT_Y = 0.9f;
const int EEL_AIM_T = 48, EEL_OUT_T = 150;
// The jellyfish floats JELLY_HOVER above the ground (the middle of its body); after a sting no other one stings the same hero for
// JELLY_LOCK frames (one at a time).
const float JELLY_HOVER = 1.3f;
const int JELLY_LOCK = 20;
// The whale floats WHALE_HOVER above the ground (low enough for the heroes' straight shots, which fly 0.85 m high: a flyer is hit
// from Monster::fly - 0.6 up, combat.cpp); its blow: a sector WHALE_BLOW_R long, 2 * WHALE_BLOW_HALF wide (the half span of the
// salamander's breath of Venus: the common drawing of the narrow sectors fits it, SWEEP_SPANS in models.cpp), marked
// WHALE_BLOW_T frames, pushing back WHALE_BACK.
const float WHALE_HOVER = 1.3f, WHALE_NEAR = 3.0f, WHALE_FAR = 8.0f, WHALE_BLOW_R = 5.0f, WHALE_BLOW_HALF = 0.55f, WHALE_BACK = 2.0f;
const int WHALE_BLOW_T = 60;
// The thunder ram's stomp: a circle STOMP_R round itself, marked STOMP_T frames. The eel king's chain: its lanes marked CHAIN_T
// frames, CHAIN_HALF wide on each side, from the nearest hero within CHAIN_RANGE to the next within CHAIN_HOP. The storm whale's
// wide blow (the half span of the fire salamander's breath, also in SWEEP_SPANS) and its circle when it comes up under a hero.
const float STOMP_R = 2.5f;
const int STOMP_T = 48;
const float CHAIN_RANGE = 10.0f, CHAIN_HOP = 7.0f, CHAIN_HALF = 0.35f;
const int CHAIN_T = 54;
const float WIDE_BLOW_R = 6.0f, WIDE_BLOW_HALF = 0.85f, SURFACE_R = 2.0f;
const int WIDE_BLOW_T = 60, SURFACE_T = 60;

// Boss::act of the Great Red Spot (worlds/giove_macchia.cpp; its look in view/worlds/giove_macchia.cpp). Besides what every
// boss has, it uses these fields of Boss:
//   shut       its eye is shut: the hits are lost in the wind (damage_boss, grey numbers); open EYE_OPEN_T frames every
//              EYE_SHUT_T (the last phase: longer and more rarely);
//   check_t    frames before the eye opens or shuts again; phase: how far it has turned (radians: the drawing spins it);
//   act_yaw    where the first arm points; wind: the frames of the windup of the move in progress (the drawing reads act_t / wind);
//   shots      the arms of the move in progress (MA_ARMS: 2, in the last phase 3; negative when they turn the other way),
//              or the blocks of ice thrown; aim: the middle of the arena (where it turns round);
//   alt        moves made so far (which comes next); stuck_n: the steps of the arms made.
enum {
  MA_NONE = -1,
  MA_SPIN = 0,          // turning in the middle of the arena over the void, its vortex pulling the heroes gently
  MA_ARMS,              // the arms of storm (2, in the last phase 3): their sectors marked (MK_SWEEP), then they sweep round it, a
                        // step at a time
  MA_BOLTS,             // the lightning: circles marked under the heroes (MK_LOB), then the bolts
  MA_DEBRIS,            // blocks of ice lobbed on circles marked (SK_ICE)
  MA_SWELL,             // at 2/3 and at 1/3 of its health (after the cards): "LA MACCHIA ROSSA SI GONFIA!" and the gust
  MA_COUNT
};
// What the drawing needs: its size, how it turns, the eye, the windups and the lengths (frames), the reach of its moves.
const float SPOT_R = 2.6f, SPOT_PULL_R = 15.0f, SPOT_PULL_V = 0.7f, SPOT_PULL_V_LAST = 1.2f;
const int EYE_OPEN_T = 240, EYE_SHUT_T = 540, EYE_OPEN_LAST = 330, EYE_SHUT_LAST = 660;
const float ARM_R = 9.5f, ARM_HALF = 0.42f;      // (the half span of the dragon's breath of Venus: in SWEEP_SPANS)
const int ARM_WIND = 60, ARM_STEPS = 3;
const float BOLT_R = 1.6f;
const int BOLT_WIND = 60;
const float DEBRIS_R = 1.3f, DEBRIS_T = 1.1f;
const int SWELL_T = 90, SWELL_GUST = 4 * 60;

}  // namespace giove

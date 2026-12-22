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
// ram (the charger): it trots with purpose after its target; at RAM_NEAR..RAM_FAR from it, seen straight, it paws the ground
// with the lane of its charge marked (RAM_LANE long as far as its body passes: the first wall, the edge of the void, the edge
// of the zone; RAM_PAW_T frames), then it charges along it at RAM_SPEED (charge_run): whoever it meets (not who jumps over it)
// takes its damage and is thrown aside RAM_SIDE, out of the lane, never into the void; against a wall, or on the edge of the
// void (it never charges into it: its lane stops on the edge), it stands stunned RAM_DAZED_T. One charge at a time on a hero.
// eel (the shooter): it swims in the clouds round the islands (Monster::under: nothing reaches it, as the salamander under the
// lava) to the edge of an island near its target, rises onto it (EEL_RISE_T) and stays out EEL_OUT_T in all: the lane of its
// bolt marked (EEL_BOLT_LEN at most, beam_len: the walls stop it; EEL_AIM_T, its stripes lighting up), then the bolt along it
// (no farther than it was marked; the flash SK_BOLT); then back into the clouds. One bolt at a time on the same hero (several
// eels never make a grid of lanes with no way out). Out of clouds that do not come near its target (a pocket of void), after it on foot.
// jelly (the swarm): it floats slowly towards the nearest hero, swaying, and the gusts carry it (MonDef::windborne: never out
// over the void); it stings by touching, one at a time on the same hero (JELLY_LOCK), and floats back a little.
// whale (the big one): huge and slow, it floats WHALE_HOVER over the islands and the void, round walls and rocks with its
// width, on the side of its target away from the camera when it can; at WHALE_NEAR..WHALE_FAR it swells with the fan of its
// blow marked in front of it (WHALE_BLOW_*; only where its hero can walk out of it), then whoever is in it takes the damage and is
// pushed back WHALE_BACK (never into the void: the pushes of the styles of Jupiter stop on the edge); whoever touches it takes
// half its damage. Never wedged.
void ram(Game& g, Monster& m, int k);
void eel(Game& g, Monster& m, int k);
void jelly(Game& g, Monster& m, int k);
void whale(Game& g, Monster& m, int k);

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
// thunder_ram: two charges one after the other along two lanes marked (THUNDER_WIND each); at the end of the second the stomp
// (RAM_STOMP: the circle STOMP_R round itself marked STOMP_T, then the shock wave out to it: jump it or step out); a hero in a
// nook it cannot enter, or beside it with no room for a lane, gets the stomp alone; two rams at half health. eel_king: it swims
// in the clouds and comes out at edges of the islands in turn (never twice at the same: KING_APART), for KING_OUT_T; out, the
// lightning that jumps (the lane to the nearest hero within CHAIN_RANGE and from there to the next within CHAIN_HOP, marked
// together CHAIN_T, then the bolts along them); jellies at 2/3 and 1/3. storm_whale: the wide blow (WIDE_BLOW_*); it dives into
// the clouds (WHALE_DIVE) and comes up under a hero on the circle SURFACE_R marked SURFACE_T: whoever is in it is thrown up onto
// safe ground (venere::toss_safe, as the dragon of Venus); jellies at 2/3 and 1/3.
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
  RAM_WALK = 0,         // trotting after its target, its head low (Monster::phase: its step)
  RAM_PAW = 4,          // pawing the ground: the lane of its charge marked in front of it (MK_LANE)
  RAM_CHARGE,           // charging along its lane (mon::charge_run)
  RAM_DAZED,            // stopped by a wall or by the edge of the void: stunned, the little stars over its head
  RAM_REST,             // a moment still after its charge, snorting
  RAM_STOMP,            // (the thunder ram) reared up on its hind legs with the circle round it marked, then down: the shock wave
  RAM_BACK,             // (the thunder ram) stepping back from whoever it has just touched
  EEL_SWIM = 10,        // in the clouds (Monster::under): towards the edge of an island near its target; the first EEL_DIVE_T
                        // frames after it dived (Monster::windup, state_t) the drawing shows its dive, from (cdx, cdz)
  EEL_RISE,             // rising out of the clouds onto the edge of an island (EEL_RISE_T)
  EEL_AIM,              // out: the lane of its bolt marked (EEL_AIM_T), its stripes lighting up
  EEL_BOLT,             // the bolt has gone: out the rest of its EEL_OUT_T, then back into the clouds
  EEL_CRAWL,            // on an island: after its target on foot (out of a pocket of void far from it; just born; stunned)
  JELLY_FLOAT = 16,     // floating towards the nearest hero, swaying (Monster::strafe: which way)
  JELLY_STING,          // it has stung: floating back a little, glowing
  WHALE_FLOAT = 20,     // floating after its target, over the islands and the void
  WHALE_BLOW,           // swelling: the fan of its blow marked in front of it (MK_SWEEP), then the blow
  WHALE_REST,           // a moment still after its blow, deflated
  WHALE_SINK,           // (the storm whale) sinking into the clouds where it floats (WHALE_SINK_T)
  WHALE_DIVE,           // (the storm whale) under the clouds (Monster::under) towards the circle where it comes up
  WHALE_RISE,           // (the storm whale) just come up on its circle (WHALE_RISE_T): whoever was in it has been thrown up
};

// Monster::el_act of the mini-bosses of Jupiter (after those of the Earth, EM_NONE 0 .. EM_DIVE 2, game_int.h, of the Moon,
// EM_LEAP 8 .., luna.h, of Mars, EM_PULL 16 .., marte.h, of Venus, EM_WIDE_BREATH 24 .., venere.h, and of Mercury,
// EM_LONG_TONGUE 32 .., mercurio.h).
enum {
  EM_TWO_CHARGES = 40,  // the thunder ram: two charges one after the other, each along its lane marked (Monster::state: RAM_PAW,
                        // RAM_CHARGE; el_swarm: the charges begun)
  EM_STOMP,             // the thunder ram: the stomp, the circle round itself marked, then the shock wave (state RAM_STOMP)
  EM_CHAIN,             // the eel king: the lightning that jumps, its lanes marked together (state EEL_AIM)
  EM_WIDE_BLOW,         // the storm whale: the wide blow, its fan marked (state WHALE_BLOW)
  EM_SURFACE,           // the storm whale: into the clouds, then up under a hero on its circle marked (states WHALE_SINK, WHALE_DIVE,
                        // WHALE_RISE)
};

// What the rules and the drawings share. The phases a drawing follows keep their length in Monster::windup and count down in
// Monster::state_t, also for the mini-bosses.
// The ram: its lane RAM_LANE long at most (as far as its body passes), marked RAM_PAW_T frames, run at RAM_SPEED; whoever it
// meets is thrown aside RAM_SIDE metres; against a wall or on the edge of the void stunned RAM_DAZED_T frames. The thunder ram:
// each of its two lanes marked THUNDER_WIND frames; its stomp: the circle STOMP_R round its middle marked STOMP_T frames, then the
// shock wave runs out to it in STOMP_WAVE_T frames (whoever has the feet on the ground where it passes is hit: jump it).
const float RAM_LANE = 8.0f, RAM_SPEED = 9.0f, RAM_SIDE = 1.5f, RAM_NEAR = 4.0f, RAM_FAR = 9.0f;
const int RAM_PAW_T = 48, RAM_DAZED_T = 60;
const int THUNDER_WIND = 48;
const float STOMP_R = 2.5f;
const int STOMP_T = 48, STOMP_WAVE_T = 24;
// The eel's bolt: its lane EEL_BOLT_LEN long at most (to the first wall), 2 * EEL_BOLT_HALF wide, EEL_BOLT_Y high, marked
// EEL_AIM_T frames; it rises out of the clouds in EEL_RISE_T frames and stays out EEL_OUT_T in all (rising included); its dive into
// the clouds is seen for EEL_DIVE_T frames.
const float EEL_BOLT_LEN = 9.0f, EEL_BOLT_HALF = 0.3f, EEL_BOLT_Y = 0.9f;
const int EEL_RISE_T = 18, EEL_AIM_T = 48, EEL_OUT_T = 150, EEL_DIVE_T = 14;
// The eel king: out of the clouds KING_OUT_T frames, then back in; never up at an edge within KING_APART of the last one. Its
// chain: its lanes marked CHAIN_T frames, CHAIN_HALF wide on each side, from the nearest hero within CHAIN_RANGE to the next within
// CHAIN_HOP (walls stop it: no stretch is planned through one).
const int KING_OUT_T = 420;
const float KING_APART = 5.0f;
const float CHAIN_RANGE = 10.0f, CHAIN_HOP = 7.0f, CHAIN_HALF = 0.35f;
const int CHAIN_T = 54;
// The jellyfish floats JELLY_HOVER above the ground (the middle of its body; low enough for the heroes' straight shots, which fly
// 0.85 m high: a flyer is hit from Monster::fly - 0.6 up, combat.cpp); after a sting no other one stings the same hero for
// JELLY_LOCK frames (one at a time).
const float JELLY_HOVER = 1.2f;
const int JELLY_LOCK = 20;
// The whale floats WHALE_HOVER above the ground (within reach of the straight shots, as the jellyfish); its blow at a target
// WHALE_NEAR to WHALE_FAR away: a sector WHALE_BLOW_R long, 2 * WHALE_BLOW_HALF wide (the half span of the dragon's breath of
// Venus: the common drawing of the narrow sectors fits it, SWEEP_SPANS in models.cpp), marked WHALE_BLOW_T frames while it swells,
// pushing back WHALE_BACK metres. The storm whale's wide blow (the half span of the fire salamander's breath, also in SWEEP_SPANS),
// marked WIDE_BLOW_T; its dive: WHALE_SINK_T frames sinking where it floats, then under the clouds while its circle (SURFACE_R)
// under a hero is marked SURFACE_T frames; up, WHALE_RISE_T frames.
const float WHALE_HOVER = 1.3f, WHALE_NEAR = 3.0f, WHALE_FAR = 7.5f, WHALE_BLOW_R = 8.0f, WHALE_BLOW_HALF = 0.42f, WHALE_BACK = 2.0f;
const int WHALE_BLOW_T = 60;
const float WIDE_BLOW_R = 6.0f, WIDE_BLOW_HALF = 0.85f, SURFACE_R = 2.0f;
const int WIDE_BLOW_T = 60, SURFACE_T = 60, WHALE_SINK_T = 30, WHALE_RISE_T = 24;

// Boss::act of the Great Red Spot (worlds/giove_macchia.cpp; its look in view/worlds/giove_macchia.cpp). Besides what every
// boss has, it uses these fields of Boss:
//   shut       its eye is shut: the hits are lost in the wind (damage_boss, grey numbers). Open EYE_OPEN_T frames, then shut
//              EYE_SHUT_MIN..EYE_SHUT_MAX (one number of the game's generator each time): it opens every 8-10 s, for 4 s; in the
//              last phase EYE_OPEN_LAST and EYE_SHUT_LAST_MIN..EYE_SHUT_LAST_MAX: every 11-13 s, for 5.5 s (more rarely, longer);
//   check_t    frames before the eye opens or shuts again; idle_t: how many frames it stays open (or shut) this time (the
//              drawing: the lid that opens at the start and comes down at the end, the lid that trembles before it opens);
//   phase      how far it has turned on itself (radians, faster while its arms wind up and strike and while it swells: the
//              drawing spins its bands, its spiral arms and its frayed edge);
//   aim        the middle of the void, round which it drifts slowly along the ring: sway how far it has gone round (radians),
//              lane how far from the middle (worked out from its arena when it starts: its body never over the ground);
//   face       where its eye looks (the hero it is after); check: where the arms of the move in progress turn round;
//   act_yaw    where its first arm points; wind: the frames of the windup of the move or of the step in progress (the drawing
//              reads act_t / wind); shots: its arms in the move in progress (MA_ARMS: 2, in the last phase 3), the blocks of ice
//              still to throw (MA_DEBRIS) or the volleys of lightning still to come (MA_BOLTS);
//   alt        moves made so far (which comes next); stuck_n: the steps of the arms made; cd: frames it has waited for a hero
//              up in the air (thrown, carried by an updraft) before its next move; direct: it has called a gust that has not
//              been announced yet (no move until that gust is over).
enum {
  MA_NONE = -1,
  MA_SPIN = 0,          // turning over the void, drifting along the ring, its vortex pulling the heroes gently: between its moves
  MA_ARMS,              // the arms of storm (2, in the last phase 3): their sectors marked (MK_SWEEP), then they sweep and push along
                        // the turn; ARM_STEPS times, each step a sector further round, marked again before it strikes
  MA_BOLTS,             // the lightning: circles marked under the heroes (MK_LOB with its damage), then the bolts from the sky
  MA_DEBRIS,            // blocks of ice lobbed one after the other on circles marked under the heroes (SK_ICE)
  MA_SWELL,             // at 2/3 and at 1/3 of its health (after the cards): "LA MACCHIA ROSSA SI GONFIA!" and the gust
  MA_COUNT
};
// What the drawing needs: its size, how it turns, the eye, the windups and the lengths (frames), the reach of its moves.
const float SPOT_R = 2.6f, SPOT_PULL_R = 15.0f, SPOT_PULL_V = 0.7f, SPOT_PULL_V_LAST = 1.2f;
const int EYE_OPEN_T = 240, EYE_SHUT_MIN = 240, EYE_SHUT_MAX = 360;
const int EYE_OPEN_LAST = 330, EYE_SHUT_LAST_MIN = 330, EYE_SHUT_LAST_MAX = 450;
const int EYE_LID_T = 12;                          // frames the lid takes to open (and, at the end, to come down)
const float ARM_R = 8.5f, ARM_HALF = 0.42f;      // (the half span of the dragon's breath of Venus: in SWEEP_SPANS)
const int ARM_WIND = 72, ARM_STEPS = 3;
const float BOLT_R = 1.6f;
const int BOLT_WIND = 60;
const float DEBRIS_R = 1.4f, DEBRIS_T = 1.1f;
const int SWELL_T = 90, SWELL_GUST = 4 * 60;

}  // namespace giove

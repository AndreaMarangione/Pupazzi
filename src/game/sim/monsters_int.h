// What monsters.cpp offers to the files of the planets (game/sim/worlds/): the machinery common to
// the monsters, mini-bosses and bosses of every planet. The monsters of a planet, with what only
// they do, are in the planet's file; their rows are in MONS and BOSSES (registry.h).
// Everything is in the namespace mon: a planet's file says `using namespace mon;` inside its own.
#pragma once
#include "game/sim/game_int.h"

namespace mon {

// Monster::state for the monsters that come near, wind up, hit and recover (a kind that needs
// other states numbers them as it likes: a monster that has just appeared, one that runs away and
// a mini-boss forced by the tests are in state 0).
enum { S_APPROACH = 0, S_WINDUP, S_CHARGE, S_RECOVER };

// --- every monster ------------------------------------------------------------------------------

float shoot_scale(Game& g);                     // attacks come more often at every round: divide the pauses by this
// Target (Monster::target): the nearest standing player that the monster can see; kept for a while.
void pick_target(Game& g, Monster& m, int k);
Vec3 goal_of(Game& g, const Monster& m);        // where to go: the target, or where it was last seen
// Wanted velocity towards `to` at spd: in a straight line if possible, otherwise along the path
// field of the monsters (towards the players).
void steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz);
int body_of(const Monster& m);                  // BODY_* for the collisions (walkers avoid the cenote unless thrown in)
// Applies the wanted velocity and the pushes, respecting obstacles and the boss; face: it turns
// where it goes. Returns how far it moved.
float move(Game& g, Monster& m, float dvx, float dvz, float accel, bool face);
void face_to(Monster& m, Vec3 p, float rate);   // turns towards p, at most rate radians per second
void face_yaw(Monster& m, float yaw, float rate);
// Whoever it touches takes dmg and is pushed back; then cd frames of pause (nothing while Monster::cd
// runs, nor while the monster is under the ground).
void touch_damage(Game& g, Monster& m, float dmg, float knock, int cd);
// A lobbed shot of that kind (SK_*, owner -1 monsters, -2 boss) from `from`, landing at dest
// (its height: the ground there), with the red circle of radius mark_r where it lands. T: its flight
// time on the Earth; on the other planets it flies for lob_time(g, T), so that it rises as high
// (game_int.h). NULL if there is no room for another shot.
Shot* lob(Game& g, int kind, int owner, Vec3 from, Vec3 dest, float T, float dmg, float r, float mark_r);
// (0.8) In this step the monster holds its ground against the wind of a storm: move() does not add the
// wind's push. For the steps of a move marked on the ground (a lane, a leap): the wind would take it
// off its mark. (The wind never pushes flyers, mini-bosses, bosses nor who is under the ground.)
static inline void brace(Monster& m) { m.braced = 1; }
// (0.8) A blow along a lane (the sand jet of Mars's spitters): whoever is on the ground in the lane that
// starts at `from` towards yaw, len long and 2 * half_w wide, takes dmg and is pushed along it (knock, as
// in hurt_player). Mark the lane on the ground first (MK_LANE). Returns how many it hit.
int lane_blow(Game& g, Vec3 from, float yaw, float len, float half_w, float dmg, float knock);

// --- big walkers: the grid where a boss or a mini-boss on foot fits, and its paths ----------------
// One grid and one path field at a time (GameSession::boss_*): the arenas have no mini-boss.

bool fits(Game& g, float x, float z, float r);  // a walker of radius r at (x, z): in the current zone, touching nothing (its body: grid_build)
bool line_ok(Game& g, Vec3 a, Vec3 b, float r); // from a to b in a straight line without touching anything
// Free lane for a body of radius r from `from` towards yaw, at most max metres; *wall: it ends
// against an obstacle (or, flying, at the edge of the zone), not only because it is max long.
float lane_free(Game& g, Vec3 from, float yaw, float r, float max, bool flying, bool* wall);
int crates_whole(Game& g);                      // crates and targets still standing (when one breaks: grid_build again)
// The grid of the nodes where a walker of radius r fits in the current zone; off: FIT_MID (the
// gladiator's) or FIT_EDGE (the mini-bosses': see level.h); (0.9) body: the walker's (monster_walk_body: the
// walkers of the other planets keep away from the lava of Venus), kept for fits() until the next grid.
void grid_build(Game& g, float r, float off, int body = BODY_WALK | BODY_PIT);
int node_at(Game& g, float x, float z);         // the node nearest to (x, z), -1 outside the grid
Vec3 node_pos(Game& g, int node);
// Path field towards goal over the grid. part: only over the part marked by elite_part, towards
// the one node of it best placed to hit the goal (the mini-bosses).
void field_build(Game& g, Vec3 goal, bool part = false);
// Where to go along the field from p: the farthest node downhill that can be reached in a straight
// line. WAY_NONE: the field does not reach p; WAY_THERE: p is already as near as one gets.
enum { WAY_NONE = 0, WAY_GO, WAY_THERE };
int field_way(Game& g, Vec3 p, Vec3* way, float r);
// Where a boss on foot of radius r starts: cell B of the map, moved as much as needed if it does
// not fit there or if it is less than 4 m from the players' starts. After grid_build.
Vec3 boss_spot(Game& g, float r);
// The boss is beaten: its reinforcements vanish in a puff, its shots in flight (pieces of colour
// col) and its marks on the ground disappear with it.
void boss_sweep_away(Game& g, int col);

// --- mini-bosses (Monster::elite) ------------------------------------------------------------------

const int ELITE_SWARM_EVERY = 600;              // Monster::el_swarm when it arrives: a mini-boss that calls on a timer, every 10 seconds
float elite_slow(const Monster& m);             // slowed half as much as the others
// Where a mini-boss on foot can get to: the grid for its size, with the part connected to where
// it stands marked (to be called again if a move took it somewhere else: elite_steer does).
void elite_part(Game& g, const Monster& m);
bool elite_reaches(Game& g, Vec3 p);            // can it get near enough to hit a hero standing at p?
void elite_target(Game& g, Monster& m, int k);  // like pick_target, but those it can get near come first
// On foot towards `to`: straight if nothing is in the way of its size, otherwise along its own
// path field; where it cannot get, it waits at the nearest point.
void elite_steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz);
// Reinforcements: n monsters of that kind from the spawn points of the zone, or around the
// mini-boss itself.
void elite_call(Game& g, Monster& m, int type, int n, bool around);
// A move along a lane marked on the ground (MK_LANE): lane_begin marks it (it fills in wind
// frames) and sets Monster::el_yaw, el_len, el_run; lane_run moves along it every frame, hitting
// whoever it finds once (not above height top), and returns true when the run is over.
void lane_begin(Game& g, Monster& m, float yaw, float len, float speed, int wind, bool wall);
bool lane_run(Game& g, Monster& m, float speed, float dmg, float top);
void lane_marks_off(Game& g);                   // the lanes marked on the ground fade (the run is over)

// --- (0.9) swimming in the lava (Venus): a monster or the boss under the lava ------------------------------
// Monster::under, Boss::under: nothing reaches it (shots, explosions, bombs, specials, burns, cards), it bumps
// into nobody and hurts nobody by touching. A swimmer moves only over the lava cells 'L' of the current zone
// (8 neighbours, no corner of the shore cut), its centre always on the lava; it comes out where the lava touches
// free ground (the shore). The view draws its crest or its wake of bubbles (draw_int.h: push_lava_wake).
// (0.11) Jupiter: the same in the void of the clouds. On the maps whose style has its holes as the void of the clouds
// (MapStyleDef::pit_clouds) the cells 'O' are cells one swims in as in the lava (and the lava, if any, too): every function
// here takes them; the shore is the free ground of an island beside them. A swimmer that comes out of the clouds must step
// onto that ground (swim_land) before Monster::under goes back to 0: out of the clouds, over the void, a walker falls.
bool swim_cell(const Game& g, int cx, int cz);                   // a cell of the current zone one swims in (lava; with pit_clouds the void)
bool lava_under(const Game& g, Vec3 p);                          // is p over a cell one swims in, of the current zone?
// The centre of the lava cell nearest to p, within max; with fit_r, only where a body that wide is not in a wall (the
// boss that comes out of the lava there, or comes down into it).
bool lava_nearest(const Game& g, Vec3 p, float max, Vec3* out, float fit_r = 0.0f);
// The shore nearest to p (a hero): the centre of the lava cell that touches free ground by a side, nearest to p;
// with `lake`, only on the lake of that point (a swimmer's: the shore it can swim to); with fit_r, as lava_nearest.
bool lava_shore(const Game& g, Vec3 p, Vec3* out, const Vec3* lake = 0, float fit_r = 0.0f);
// Where to go from `from` to reach `to` swimming (both over the lava): the next cell on the way (WAY_GO), WAY_NONE
// if one of the two is not on the lava or they are not on the same lake, WAY_THERE already there.
int swim_way(Game& g, Vec3 from, Vec3 to, Vec3* way);
Vec3 swim_step(Game& g, Vec3 pos, Vec3 way, float step);         // step metres from pos towards way, never off the lava
// One step of monster m swimming towards `to` at spd (the way recomputed every few frames in Monster::way);
// it turns where it goes. Returns how far it moved.
float swim(Game& g, Monster& m, Vec3 to, float spd);
// (0.11) Where a swimmer at `at` (over a cell one swims in) steps out onto the shore: on the free ground of the zone beside its
// cell (4 sides; the side nearest to `toward`), from the middle of that cell inland as far as a body of radius r needs to stand
// off the void (level_body_ok for a walker that keeps away from the holes: the eel king is wider than a cell). False if its
// cell touches no such ground.
bool swim_land(const Game& g, Vec3 at, Vec3 toward, float r, Vec3* out);

// --- (0.11) Jupiter: the charge along a lane, the lightning that jumps, the blow in a sector ---------------------------
// The charge of a walker along its lane (the rams): charge_len says how far it can go from where it stands towards yaw (its
// body, the walkers' way: the first wall, a hole, the edge of the zone stop it), at most max; *wall: it ends against one of
// them. charge_begin marks the lane (MK_LANE, `wind` frames to fill, as lane_begin) and sets Monster::el_yaw, el_len, el_run
// and hitmask; charge_run runs it at `speed` every step: whoever it finds (feet below top) takes dmg once and is thrown aside,
// out of the lane, on the side they were on (never into a hole on the maps that guard them: push_falls); it returns
// CHARGE_RUN while it runs, CHARGE_DONE at the end of its lane, CHARGE_WALL if something stopped it first or its lane ended
// against something (charge_len's wall: the caller stuns it, a ram dazed against a wall). Its lane mark fades when it ends
// (only its own).
enum { CHARGE_RUN = 0, CHARGE_DONE, CHARGE_WALL };
float charge_len(Game& g, const Monster& m, float yaw, float max, bool* wall);
void charge_begin(Game& g, Monster& m, float yaw, float len, float speed, int wind, bool wall);
int charge_run(Game& g, Monster& m, float speed, float dmg, float top, float side);
// The lightning that jumps, of a monster (the eel king): chain_plan picks the nearest hero within `range` of `from`, then the
// nearest other one within `hop` of the last, up to `hops` heroes in all, never twice the same; it keeps their feet in
// Monster::chain (chain[0]: `from` on the ground, then the heroes: nchain of them) and marks every stretch on the ground (MK_LANE
// 2 * half wide, filling in `wind` frames). chain_fire, when the marks are full: whoever stands on one of the stretches now
// (feet on the ground, as lane_blow; whoever left them is not hit) takes dmg once; the flashes along the stretches (SK_BOLT);
// Monster::nchain back to 0. A stretch goes only as far as it was marked. They return how many heroes.
int chain_plan(Game& g, Monster& m, Vec3 from, float range, float hop, int hops, float half, int wind);
int chain_fire(Game& g, Monster& m, float half, float dmg, float knock);
// A blow in a sector (the whales): whoever has the feet below `top` within r of `from` and within `half` radians of yaw takes dmg
// once and is pushed away from `from` (knock, as in hurt_player; never into a hole on the maps that guard them). Mark the
// sector first (MK_SWEEP with marker len = half: one of the spans the view draws, SWEEP_SPANS in view/models.cpp). Returns
// how many it hit.
int sector_blow(Game& g, Vec3 from, float yaw, float r, float half, float dmg, float knock, float top);

// --- (0.10) Mercury: the beam along a lane, the flyers that bounce off the walls ----------------------------
// A beam (the crystals'): how far it goes from `from` towards yaw before the first wall (what stops the straight shots,
// at the height y over the ground), at most max: mark the lane that long first (MK_LANE). beam_blow: the beam itself,
// for an instant along that lane, as lane_blow (whoever has the feet on the ground in it takes dmg once and is pushed
// along it; who is in the air, or beyond the wall, no). Returns how many it hit.
float beam_len(const Game& g, Vec3 from, float yaw, float max, float y);
int beam_blow(Game& g, Vec3 from, float yaw, float len, float half_w, float dmg, float knock);
// A flyer that goes straight and bounces off the walls and the edges of the zone like a marble (the sparks): it moves at
// `speed` m/s along (*dx, *dz) (length 1), turning that where something stops it; always inside the zone, never stuck in
// a corner (pushed into one, it goes towards the middle of the zone). True if it bounced in this step.
bool bounce_move(Game& g, Monster& m, float* dx, float* dz, float speed);

}  // namespace mon

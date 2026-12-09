// Mercury's boss (0.10): the winged messenger, in its arena Caloris (the great basin, with the ridges in rings and four
// spires of rock that cast their shade). Its row is in BOSSES (worlds/registry.cpp), its actions (MS_*), the times it
// shares with its drawing and the fields of Boss it uses in worlds/mercurio.h, its look in
// view/worlds/mercurio_messaggero.cpp, its tests in tests/test_mercurio_boss.cpp. The spires are Level::spire (level.cpp
// finds them: the arena must have BossDef::spires of them, or it is refused).
//
// A great bird of polished metal, very fast. One cycle:
//  - in the air (MS_FLY) it flies to and fro round the fight on the side away from the camera (which looks down from the
//    south): on an arc north of the middle of the heroes, always north of every hero it could hide (within BAND_X of it
//    across), so that neither its wings nor its body ever come between the camera and a hero; up there nothing reaches it
//    and it bumps into nobody (boss_fly), the view draws its shadow on the ground;
//  - then it chooses where to land: at the foot of the spire nearest to whoever hurt it the most lately, otherwise to the
//    heroes in turn (back at the one it has just left only for a hero right by it, never three times in a row at the same
//    one, better where it has a free lane for its dive); the spot all round that spire nearest to that hero where its body has
//    room and no hole is near (a push of its body never takes anybody into a crack). It flies to a point north of the spot
//    and of the heroes near it and there it marks its circle (MS_LAND: MK_LOB, LAND_T frames) hovering, so that the
//    circle is seen all the while; only in its last LAND_DROP frames it comes down onto it: whoever is still in the circle
//    with the feet on the ground is hit and pushed out of it, away from its body (a push checked all along its way: never
//    into a wall or a hole, turned as little as it takes);
//  - landed, its claws on the spire (MS_PERCH), it can be hit for 4-5 s and makes two moves, in turn the one or the other
//    first: the fan of five feathers at the hero it came for (MS_FEATHERS: each feather along its spoke marked first, as
//    the splinters of Deimos: whoever leaves the spoke, or jumps it, is not hit; the feathers fly to the first wall, so
//    that they reach whoever keeps away from the spires) and the dive across the arena (MS_DIVE: its lane marked 1 s to
//    the foot of another spire, the one whose lane passes nearest to the hero it came for; then low and fast along it,
//    DIVE_H high (nothing hits it): whoever is in the lane is struck and pushed aside, out of it, as the landing pushes);
//    then it rises again (MS_RISE) and flies;
//  - at 2/3 and at 1/3 of its health, as soon as the move in progress is over: the card choice (as with the other
//    bosses), then the cry (MS_ACCEL: "IL MESSAGGERO ACCELERA!", the hits take a quarter) and it calls the sun (sun_flare:
//    the flare in the arena for 8 s; called while one is on, that one lasts longer, never lost). While the sun is
//    announced and flares it makes no move: once the sun is announced it lands near the heroes on ground out of the shade
//    (its circle never on the shade: who is in the shade stays there) where they can hit it from the shade, and basks in
//    the light with its wings open (MS_BASK, BASK_T: as long as a landing), then it flies till the sun is over; then it
//    is faster (it flies and dives faster, rests less);
//  - in the last phase its dive leaves a trail of light along its lane that burns for 2 s (pools of light, POOL_LIGHT: they
//    burn as the molten iron; never laid under a hero: the lane was marked, whoever left it is not burnt), and after its
//    second dive (three moves in a landing: the feathers and two dives) it lies on the ground dazed 2 s (MS_DAZED: the hits
//    deal 50% more).
// It never gets stuck: in the air it always comes down (where there is room for it, at worst away from the spires), on
// the ground every pause and move ends.
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace mercurio {

using namespace mon;

namespace {

// Lengths in metres, times in frames (60 a second), damage in round 1 (diff_dmg scales it). The stages (0, 1, 2) are the
// thirds of its health.
const float MESSENGER_R = 1.3f;                       // the row's radius (boss_r): its body
const int START_WAIT = 90;                            // in the air at the start, before it moves
// In the air: how fast it flies, how long round the fight before it heads for a spire (longer while the sun it called
// is not announced yet: it lands only when the shade is known), at most how long to the point over its spot.
const float FLY_V[3] = { 9.0f, 10.0f, 11.5f };
const float CLIMB_V = 5.0f;
const int CRUISE_T[3] = { 110, 95, 80 };
const int APPROACH_MAX = 180, SUN_WAIT_MAX = 420;
// Round the fight: on the arc ARC_R north of the middle of the heroes, swinging ARC_A radians to each side at ARC_SWING
// radians a second, ARC_EDGE inside the arena at least; always NORTH_CLEAR north of every hero within BAND_X of it across
// (its wings: what it could hide on the screen), but no farther north than NORTH_IN past the north edge of the arena.
const float ARC_R = 6.0f, ARC_A = 1.15f, ARC_SWING = 0.9f, ARC_EDGE = 2.0f;
const float NORTH_CLEAR = 2.2f, BAND_X = 3.8f, NORTH_IN = 1.0f, SOUTH_FAR = 9.0f, DETOUR_K = 1.5f;
// Its spots at the foot of a spire: FOOT_GAP between the circle round the spire and its body, no hole within its body, a
// hero and HOLE_CLEAR (its body shoves whoever comes down into it: never into a hole). Its circle (LAND_R) is hovered
// LAND_NORTH north of; the blow there.
const float FOOT_GAP = 0.6f, HOLE_CLEAR = 0.6f;
const float LAND_R = 2.3f, LAND_NORTH = 2.6f, LAND_DMG = 12.0f, LAND_TOP = 0.4f;
const int SPOT_YAWS = 16;
// Landed: the pause before the first move (PERCH_REST) and after every move (MOVE_REST), how many moves.
const int PERCH_REST[3] = { 55, 45, 36 };
const int MOVE_REST[3] = { 45, 38, 30 };
const int MOVES[3] = { 2, 2, 3 };
// The feathers: five on spokes FEATHER_STEP radians apart, from FEATHER_OUT past its body at FEATHER_Y; they fly to the
// first wall (at most FEATHER_RANGE); the spokes marked FEATHER_HALF on each side (a feather hits within its radius and a
// hero's: a hero out of the mark is never hit).
const int FEATHERS = 5;
const float FEATHER_STEP = 0.3f, FEATHER_RANGE = 26.0f, FEATHER_HALF = 0.3f, FEATHER_Y = 0.8f, FEATHER_R = 0.2f, FEATHER_OUT = 0.3f;
const float FEATHER_DMG = 14.0f;
const float FEATHER_V[3] = { 10.0f, 11.0f, 12.0f };
const int FEATHER_WINDS[3] = { FEATHER_WIND, FEATHER_WIND - 6, FEATHER_WIND - 12 };
// The dive: how fast, its blow (on whoever has the feet lower than DIVE_TOP where its body passes), the shortest lane worth
// it, how much room on each side of its line (no wall, rock, crate, water), how far out of the lane it pushes whoever it hits.
const float DIVE_V[3] = { 13.0f, 15.0f, 17.0f };
const float DIVE_DMG = 24.0f, DIVE_TOP = 1.2f, DIVE_MIN = 5.0f, DIVE_CLEAR = 0.6f, SIDE_OUT = 0.5f;
// The trail of light of the last phase: pools of TRAIL_R from TRAIL_FROM of either end of the lane, TRAIL_STEP apart (farther
// on a long lane: at most MAX_POOLS of them).
const float TRAIL_R = 1.0f, TRAIL_FROM = 1.0f, TRAIL_STEP = 1.7f;
// The cry at 2/3 and 1/3: the share of a hit it takes; dazed: the share it takes.
const float ACCEL_K = 0.25f, DAZED_K = 1.5f;
// Whom it lands for: whoever hurt it the most lately (at least AGGRO_MIN, the one of the last time AGGRO_AGAIN more),
// otherwise the heroes in turn. The damage fades by AGGRO_FADE a frame.
const float AGGRO_MIN = 40.0f, AGGRO_AGAIN = 40.0f, AGGRO_FADE = 0.996f;
// While the sun is on it lands near the heroes (ideally BASK_NEAR from the one it comes for, with a clear line from them),
// at the foot of a spire if it can, otherwise wherever it has room out of the shade.
const float BASK_NEAR = 4.0f, BASK_FREE = 1.5f;
// A spot from where it does not see the hero it lands for counts as this much farther from them; a spot at the spire it
// has just left as LEFT_COST farther (back there only for a hero right by it: its dive often ends at the spire of the next
// hero in turn); at the spire of its last two landings (Boss::side_t, twice in a row: Boss::side) as AGAIN_COST farther
// (with the heroes all together, or the same one hurting it the most, it would land at the same spire every time); a spot
// with no free lane for its dive as NO_LANE_COST farther.
const float SIGHT_COST = 6.0f, LEFT_COST = 4.0f, AGAIN_COST = 8.0f, NO_LANE_COST = 8.0f;
// Boss::queued while it flies: round the fight (CRUISING), or on its way to land at a spot that is not at a spire (FREE_SPOT;
// otherwise the spire's index).
const int CRUISING = -1, FREE_SPOT = -2;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return in_play(g, g.boss.target); }
Vec3 flat(Vec3 p) { return v3(p.x, 0.0f, p.z); }

// The sun it called (not announced yet), or announced, or flaring: it makes no move.
bool sun_time(const Game& g) { return g.boss.direct || g.sun != SUN_NONE; }

// Middle of the arena (its zone), on the ground.
Vec3 arena_mid(const Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  return v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
}

void face_toward(Game& g, Vec3 p, float rate) {
  Boss& b = g.boss;
  if (dist2d(p, b.pos) < 0.05f) return;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(p.x - b.pos.x, p.z - b.pos.z) - b.face), -rate * DT, rate * DT));
}

// The hero it faces: the nearest in play (those not hidden first), kept at least two seconds.
void pick_target_of(Game& g) {
  Boss& b = g.boss;
  if (b.target_t < 100000) b.target_t++;
  if (has_target(g) && b.target_t < 120) return;
  int best = -1;
  float bd = 1e30f;
  for (int pass = 0; pass < 2 && best < 0; ++pass)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      if (!in_play(g, j) || (pass == 0 && !player_visible_from(g, j, b.pos))) continue;
      const float d = dist2d(g.pl[j].pos, b.pos);
      if (d < bd) { bd = d; best = j; }
    }
  if (best != b.target) b.target_t = 0;
  b.target = best;
}

// The hero it lands for: whoever hurt it the most lately (the one of the last time only with much more than the others),
// otherwise the next one in turn after the one of the last time (Boss::idle_t); -1 nobody in play.
int pick_hero(const Game& g) {
  const Boss& b = g.boss;
  int best = -1;
  float bs = AGGRO_MIN;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const float s = b.aggro[j] - (j == b.idle_t ? AGGRO_AGAIN : 0.0f);
    if (s >= bs) { bs = s; best = j; }
  }
  if (best >= 0) return best;
  for (int k = 1; k <= MAX_PLAYERS; ++k) {
    const int j = ((b.idle_t < 0 ? -1 : b.idle_t) + k + MAX_PLAYERS) % MAX_PLAYERS;
    if (in_play(g, j)) return j;
  }
  return -1;
}

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  for (int k = 0; k < MAX_FAN; ++k) b.fan_len[k] = 0.0f;   // (a fan of feathers marked and not thrown: forgotten)
  if (act == MS_FEATHERS || act == MS_DIVE) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
}

// --- where it lands -------------------------------------------------------------------------------------------------------

// The cells of the grid within the square of half side r round p, the square clamped to the grid (false: none). Not with
// level_cell, which writes nothing for a point out of the grid: a spot by the north wall of the arena left its corner unset,
// and where it landed in the sun changed with the compiler.
bool cells_round(const Level& L, Vec3 p, float r, int* cx0, int* cz0, int* cx1, int* cz1) {
  const float fx = p.x + (float)L.W * 0.5f, fz = p.z + (float)L.H;
  const int x0 = (int)floorf(fx - r), x1 = (int)floorf(fx + r), z0 = (int)floorf(fz - r), z1 = (int)floorf(fz + r);
  *cx0 = x0 < 0 ? 0 : x0;
  *cz0 = z0 < 0 ? 0 : z0;
  *cx1 = x1 > L.W - 1 ? L.W - 1 : x1;
  *cz1 = z1 > L.H - 1 ? L.H - 1 : z1;
  return *cx0 <= *cx1 && *cz0 <= *cz1;
}

// Is a hole (a crack, a den) within r of p?
bool hole_within(const Game& g, Vec3 p, float r) {
  int cx0, cz0, cx1, cz1;
  if (!cells_round(g.L, p, r, &cx0, &cz0, &cx1, &cz1)) return false;
  for (int cz = cz0; cz <= cz1; ++cz)
    for (int cx = cx0; cx <= cx1; ++cx) {
      const int c = g.L.cell[cz][cx];
      if (c != C_PIT && c != C_DEN) continue;
      const Vec3 m = cell_center(&g.L, cx, cz);
      const float dx = fmaxf(0.0f, fabsf(p.x - m.x) - 0.5f), dz = fmaxf(0.0f, fabsf(p.z - m.z) - 0.5f);
      if (dx * dx + dz * dz <= r * r) return true;
    }
  return false;
}

// Announced or flaring: is a cell in the shade within r of p?
bool shade_within(const Game& g, Vec3 p, float r) {
  if (g.sun == SUN_NONE) return false;
  int cx0, cz0, cx1, cz1;
  if (!cells_round(g.L, p, r, &cx0, &cz0, &cx1, &cz1)) return false;
  for (int cz = cz0; cz <= cz1; ++cz)
    for (int cx = cx0; cx <= cx1; ++cx) {
      if (!((g.sun_shade[cz][cx >> 3] >> (cx & 7)) & 1u)) continue;
      const Vec3 m = cell_center(&g.L, cx, cz);
      const float dx = fmaxf(0.0f, fabsf(p.x - m.x) - 0.5f), dz = fmaxf(0.0f, fabsf(p.z - m.z) - 0.5f);
      if (dx * dx + dz * dz <= r * r) return true;
    }
  return false;
}

// Can it land at p? In the arena, its body touching nothing, no hole near (its body shoves whoever comes down into it);
// with `shade`, its circle on no cell in the shade (while the sun is on: who is in the shade stays there).
bool spot_ok(const Game& g, Vec3 p, bool shade) {
  if (level_zone_at(&g.L, p.x, p.z) != g.zone) return false;
  if (!level_body_ok(&g.L, p.x, p.z, 0.0f, MESSENGER_R + 0.1f, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  if (hole_within(g, p, MESSENGER_R + PL_R + HOLE_CLEAR)) return false;
  return !shade || !shade_within(g, p, LAND_R + PL_R);
}

// The spot at the foot of spire k towards yaw.
Vec3 foot_at(const Game& g, int k, float yaw) { return flat(g.L.spire[k]) + dir_yaw(yaw) * (g.L.spire_r[k] + MESSENGER_R + FOOT_GAP); }

// The spot all round spire k nearest to `near` where it can land; false if there is none.
bool foot_near(const Game& g, int k, Vec3 near, bool shade, Vec3* out) {
  float bd = 1e30f;
  for (int a = 0; a < SPOT_YAWS; ++a) {
    const Vec3 p = foot_at(g, k, D_TWO_PI * (float)a / (float)SPOT_YAWS);
    if (!spot_ok(g, p, shade)) continue;
    const float d = dist2d(p, near);
    if (d < bd) {
      bd = d;
      *out = p;
    }
  }
  return bd < 1e29f;
}

// The spot nearest to `near` where it can land, anywhere in the arena (on rings round it, then over the whole zone); false
// only in an arena with no room for it at all.
bool free_spot(const Game& g, Vec3 near, bool shade, Vec3* out) {
  for (int ring = 0; ring <= 12; ++ring)
    for (int a = 0; a < (ring ? 16 : 1); ++a) {
      const Vec3 p = near + dir_yaw(D_TWO_PI * (float)a / 16.0f) * (0.8f * (float)ring);
      if (spot_ok(g, p, shade)) {
        *out = flat(p);
        return true;
      }
    }
  const ZoneDef& zd = g.L.zones[g.zone];
  float bd = 1e30f;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      const float d = dist2d(p, near);
      if (d < bd && spot_ok(g, p, shade)) {
        bd = d;
        *out = p;
      }
    }
  return bd < 1e29f;
}

bool lane_ok(const Game& g, Vec3 a, Vec3 b);

// From p at the foot of spire k, has it a free lane for its dive (to the foot of another spire, DIVE_MIN at least)?
bool dive_from(const Game& g, int k, Vec3 p) {
  for (int k2 = 0; k2 < g.L.nspires; ++k2) {
    Vec3 q = p;
    if (k2 != k && foot_near(g, k2, p, false, &q) && dist2d(q, p) >= DIVE_MIN && lane_ok(g, p, q)) return true;
  }
  return false;
}

// Where it lands now: in *spire (-1: not at a spire) and *spot. Out of the sun: at the foot of the spire nearest to the
// hero it comes for (the one it has just left only if it is much nearer), the spot all round it nearest to them. In the sun
// (announced or flaring): near that hero (BASK_NEAR from them, with a clear line from them to it), its circle out of the
// shade; at a spire if one will do, otherwise wherever it has room.
void choose_landing(Game& g, int* spire, Vec3* spot) {
  Boss& b = g.boss;
  const int j = pick_hero(g);
  if (j >= 0) {
    b.idle_t = j;
    b.target = j;
    b.target_t = 0;
  }
  const Vec3 focus = j >= 0 ? flat(g.pl[j].pos) : arena_mid(g);
  *spire = -1;
  if (g.sun != SUN_NONE) {
    float bs = 1e30f;
    const Vec3 eye = j >= 0 ? player_chest(g.pl[j]) : focus + v3(0, 0.85f, 0);
    auto consider = [&](Vec3 p, int k) {
      if (!spot_ok(g, p, true)) return;
      const float d = dist2d(p, focus);
      float s = fabsf(d - BASK_NEAR) + (k < 0 ? BASK_FREE : 0.0f);
      if (level_blocked(&g.L, p + v3(0, 1.5f, 0), eye)) s += 6.0f;
      if (d < LAND_R + PL_R + 0.3f) s += 20.0f;
      if (s < bs) {
        bs = s;
        *spot = flat(p);
        *spire = k;
      }
    };
    for (int k = 0; k < g.L.nspires; ++k)
      for (int a = 0; a < SPOT_YAWS; ++a) consider(foot_at(g, k, D_TWO_PI * (float)a / (float)SPOT_YAWS), k);
    for (int ring = 0; ring < 3; ++ring)
      for (int a = 0; a < 16; ++a) consider(focus + dir_yaw(D_TWO_PI * ((float)a + 0.5f * (float)ring) / 16.0f) * (3.5f + 1.0f * (float)ring), -1);
    if (bs < 1e29f) return;
  }
  // Out of the sun: all round every spire, the spot nearest to the hero from where it sees them (its feathers reach them),
  // a little farther if need be; better at another spire than the one it has just left and than the one of its last two
  // landings, and where it has a free lane for its dive (only for a spot that could win: the lanes cost).
  const Vec3 eye = j >= 0 ? player_chest(g.pl[j]) : focus + v3(0, 0.85f, 0);
  float bd = 1e30f;
  for (int k = 0; k < g.L.nspires; ++k) {
    const float extra = (k == b.den ? LEFT_COST : 0.0f) + (k == b.side_t && b.side >= 2.0f ? AGAIN_COST : 0.0f);
    for (int a = 0; a < SPOT_YAWS; ++a) {
      const Vec3 p = foot_at(g, k, D_TWO_PI * (float)a / (float)SPOT_YAWS);
      if (!spot_ok(g, p, false)) continue;
      float d = dist2d(p, focus) + extra + (level_blocked(&g.L, p + v3(0, 1.2f, 0), eye) ? SIGHT_COST : 0.0f);
      if (d < bd && !dive_from(g, k, p)) d += NO_LANE_COST;
      if (d < bd) {
        bd = d;
        *spot = flat(p);
        *spire = k;
      }
    }
  }
  if (bd < 1e29f) return;
  if (!free_spot(g, focus, false, spot)) *spot = flat(b.pos);
}

// --- in the air -----------------------------------------------------------------------------------------------------------

// p moved north of every hero within BAND_X of it across (NORTH_CLEAR at least), and kept over the arena: no farther north
// than NORTH_IN past its north edge, inside its other edges.
Vec3 keep_clear(const Game& g, Vec3 p) {
  const ZoneDef& z = g.L.zones[g.zone];
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!g.pl[j].active || !g.pl[j].alive) continue;
    if (fabsf(p.x - g.pl[j].pos.x) < BAND_X) p.z = fminf(p.z, g.pl[j].pos.z - NORTH_CLEAR);
  }
  p.x = clampf(p.x, z.wx0 + ARC_EDGE, z.wx1 - ARC_EDGE);
  p.z = clampf(p.z, z.wz0 - NORTH_IN, z.wz1 - ARC_EDGE);
  return v3(p.x, 0.0f, p.z);
}

// The middle of the heroes in play (the middle of the arena if nobody is in play), so far inside the arena that its arc
// stays in it.
Vec3 fly_centre(const Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  float x = 0.0f, zz = 0.0f, n = 0.0f;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j)) {
      x += g.pl[j].pos.x;
      zz += g.pl[j].pos.z;
      n += 1.0f;
    }
  Vec3 c = n > 0.0f ? v3(x / n, 0.0f, zz / n) : arena_mid(g);
  const float mx = ARC_EDGE + ARC_R * d_sin(ARC_A), mz = ARC_EDGE + ARC_R;
  c.x = z.wx1 - z.wx0 > 2.0f * mx ? clampf(c.x, z.wx0 + mx, z.wx1 - mx) : 0.5f * (z.wx0 + z.wx1);
  c.z = z.wz1 - z.wz0 > mz + ARC_EDGE ? clampf(c.z, z.wz0 + mz, z.wz1 - ARC_EDGE) : 0.5f * (z.wz0 + z.wz1);
  return c;
}

// Round the fight: its point on the arc now (Boss::phase), north of the heroes it could hide.
Vec3 cruise_point(const Game& g) {
  const Vec3 c = fly_centre(g);
  const float a = ARC_A * d_sin(g.boss.phase);
  return keep_clear(g, c + v3(d_sin(a), 0.0f, -d_cos(a)) * ARC_R);
}

// Over its landing spot: LAND_NORTH north of it (and of the heroes it could hide), at the height of its flight.
Vec3 hover_point(const Game& g) {
  const Vec3 s = g.boss.aim;
  return keep_clear(g, v3(s.x, 0.0f, s.z - LAND_NORTH));
}

// Where it flies now to get to `to`: straight there, unless it would pass between the camera and a hero, that is unless a
// hero it is not yet NORTH_CLEAR north of (and not far south of either) is within BAND_X of it across, or will be on its
// way north. Then: if it is already north of all those within BAND_X of it, straight north until it is clear; south of one
// of them (or level), first sideways, at its height, out of the band of those heroes (all those whose bands join round it),
// by the nearer edge that is in the arena (so never across in front of them: taking off from a spire south of the heroes,
// say); beside them, north along the edge of their band. Where the heroes' bands fill the arena from side to side it goes
// straight there, fast. *fast: whether it is going round heroes (it flies faster then: the less it is near them, the
// better).
Vec3 detour(const Game& g, Vec3 to, bool* fast) {
  const Boss& b = g.boss;
  const ZoneDef& z = g.L.zones[g.zone];
  *fast = false;
  bool way[MAX_PLAYERS], any = false, over = false, under = false;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    way[j] = false;
    if (!p.active || !p.alive || b.pos.z <= p.pos.z - NORTH_CLEAR || b.pos.z >= p.pos.z + SOUTH_FAR) continue;
    const bool band = fabsf(b.pos.x - p.pos.x) < BAND_X;
    if (!band && to.z >= p.pos.z - NORTH_CLEAR + 0.5f) continue;   // (beside them, and it does not go north of them)
    if (band && b.pos.z < p.pos.z - 0.5f) over = true;             // (north of them already)
    if (band && b.pos.z >= p.pos.z - 0.5f) under = true;           // (south of them, or level: north would cross them)
    way[j] = any = true;
  }
  if (!any) return to;
  *fast = true;
  if (over && !under) return v3(b.pos.x, 0.0f, fminf(to.z, b.pos.z - 2.0f));   // north is the quickest way out
  float lo = b.pos.x, hi = b.pos.x;
  bool in = false, grew = true;
  for (int pass = 0; pass < MAX_PLAYERS && grew; ++pass) {   // (the bands that join round where it is)
    grew = false;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      if (!way[j]) continue;
      const float a = g.pl[j].pos.x - BAND_X, c = g.pl[j].pos.x + BAND_X;
      if (c < lo || a > hi || (a >= lo && c <= hi && in)) continue;
      lo = fminf(lo, a);
      hi = fmaxf(hi, c);
      in = grew = true;
    }
  }
  if (!in) return v3(b.pos.x, 0.0f, fminf(to.z, b.pos.z - 2.0f));   // beside them: north first
  const float l = lo - 0.4f, r = hi + 0.4f;
  const bool l_ok = l > z.wx0 + ARC_EDGE, r_ok = r < z.wx1 - ARC_EDGE;
  if (!l_ok && !r_ok) return to;                              // (no way round: across, fast)
  const float dl = b.pos.x - l, dr = r - b.pos.x;               // (the nearer edge; level: the one on the side of `to`)
  const float x = l_ok && (!r_ok || dl < dr - 0.5f || (dl <= dr + 0.5f && to.x <= b.pos.x)) ? l : r;
  return v3(x, 0.0f, b.pos.z);                                // inside: sideways first
}

// A step of its flight towards `to` at speed v (round heroes it would hide on its way, faster: detour), facing where it goes.
void fly_to(Game& g, Vec3 to, float v) {
  Boss& b = g.boss;
  bool fast;
  to = detour(g, to, &fast);
  if (fast) v *= DETOUR_K;
  const float dx = to.x - b.pos.x, dz = to.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d < 1e-4f) return;
  const float step = fminf(d, v * DT);
  b.pos.x += dx / d * step;
  b.pos.z += dz / d * step;
  if (d > 0.3f) face_toward(g, to, 5.0f);
}

void begin_fly(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MS_FLY);
  b.cd = CRUISE_T[stage_of(g)];
  b.queued = CRUISING;
  b.end_t = 0;
  const Vec3 c = fly_centre(g);                       // the swing from the side where it is
  const float s = clampf(d_atan2(b.pos.x - c.x, c.z - b.pos.z) / ARC_A, -1.0f, 1.0f);
  b.phase = d_atan2(s, sqrtf(1.0f - s * s));
  b.way = cruise_point(g);
}

// The circle marked where it lands; it hovers north of it, then comes down.
void begin_land(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MS_LAND);
  b.wind = LAND_T;
  b.check = flat(b.pos);
  marker_new(g, MK_LOB, b.aim, LAND_R, LAND_T + 2);   // (still on the ground in the frame it lands)
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
  plat_log("messaggero: scende alla guglia %d, il cerchio a %.1f %.1f (vita %.0f su %.0f, fotogramma %u)", b.queued >= 0 ? b.queued + 1 : 0, (double)b.aim.x,
           (double)b.aim.z, (double)b.hp, (double)b.hp_max, g.tick);
}

// How far a push of `knock` carries a hero standing still, as their movement does it (player.cpp: the push fades by 0.82
// a frame, at most PUSH_STEP metres a frame), and the push that carries them `dist` metres.
const float PUSH_STEP = 0.22f;
float push_len(float knock) {
  float s = 0.0f, k = knock;
  for (int n = 0; n < 80 && k >= 0.01f; ++n) {
    s += fminf(PUSH_STEP, k * DT);
    k *= 0.82f;
  }
  return s;
}
float knock_for(float dist) {
  float lo = 0.0f, hi = 120.0f;
  for (int n = 0; n < 24; ++n) {
    const float mid = 0.5f * (lo + hi);
    if (push_len(mid) < dist) lo = mid;
    else hi = mid;
  }
  return hi;
}

// The blow on hero j, pushing them `dist` metres towards `dir` (on the ground): along dir, or turned as little as it takes
// to keep off walls, rocks and holes all the way, in the arena (the way the push really goes), a turned push longer so that
// it carries them as far along dir; with `back`, pushing them `back` metres the other way will do too (the dive: out of its
// lane on either side) before a push turned much; no push if no way is free. Returns whether the blow landed.
bool blow(Game& g, int j, float dmg, Vec3 dir, float dist, float back = 0.0f) {
  const Player& p = g.pl[j];
  static const float TURN[9] = { 0.0f, 0.4f, -0.4f, 0.8f, -0.8f, 1.2f, -1.2f, 1.6f, -1.6f };
  const float yaw0 = yaw_of(dir.x, dir.z);
  for (int pass = 0; pass < 3; ++pass) {             // (0: along dir, turned a little; 1: the other way; 2: turned more)
    if (pass == 1 && back <= 0.0f) continue;
    for (const float t : TURN) {
      if ((pass < 2) != (fabsf(t) < 1.0f)) continue;
      const float want = (pass == 1 ? back : dist) / fmaxf(0.5f, d_cos(t));
      const float knock = knock_for(want), len = push_len(knock);
      const Vec3 d = dir_yaw(yaw0 + t + (pass == 1 ? D_PI : 0.0f));
      bool ok = true;
      for (float s = 0.25f; s <= len + 0.3f && ok; s += 0.25f) {
        const Vec3 q = flat(p.pos) + d * s;
        ok = level_zone_at(&g.L, q.x, q.z) == g.zone && level_body_ok(&g.L, q.x, q.z, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT);
      }
      if (ok) return hurt_player(g, j, dmg, flat(p.pos) - d, knock);
    }
  }
  return hurt_player(g, j, dmg, flat(p.pos), 0.0f);
}

// Down onto its spot: whoever has the feet on the ground in the circle is hit and pushed out of it, away from its body (from
// its very middle: away from the spire, or behind it).
void land(Game& g) {
  Boss& b = g.boss;
  b.pos = b.aim;
  boss_fly(g, 0.0f);
  b.den = b.queued >= 0 ? b.queued : -1;
  b.side = b.den >= 0 && b.den == b.side_t ? b.side + 1.0f : 1.0f;   // (landings in a row at this spire)
  b.side_t = b.den;
  b.queued = CRUISING;
  const Vec3 away = b.den >= 0 && dist2d(b.aim, g.L.spire[b.den]) > 0.05f ? flat(b.aim - g.L.spire[b.den]) * (1.0f / dist2d(b.aim, g.L.spire[b.den]))
                                                                          : dir_yaw(b.face + D_PI);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    const float d = dist2d(p.pos, b.aim);
    if (!in_play(g, j) || p.pos.y > LAND_TOP || d > LAND_R + PL_R * 0.5f) continue;
    const Vec3 out = d > 0.05f ? flat(p.pos - b.aim) * (1.0f / d) : away;
    blow(g, j, LAND_DMG * diff_dmg(g), out, fmaxf(0.4f, MESSENGER_R + PL_R + 0.3f - d));
  }
  for (int k = 0; k < 12; ++k) {
    const float a = D_TWO_PI * (float)k / 12.0f;
    puff(g, b.aim + v3(d_cos(a) * 1.2f, 0.2f, d_sin(a) * 1.2f), PK_PUFF, PC_CRATER, v3(d_cos(a) * 2.6f, 1.2f, d_sin(a) * 2.6f), 1.2f, 26);
  }
  add_shake(g, 0.3f);
  ev_sound(g, SND_BOSS_IMPACT, b.aim);
  b.sq_v += 3.0f;
  b.alt = 0;
  b.stuck_n = 0;
  b.check_t = 0;
  b.repath++;                                        // (landings so far: the order of its moves in turn)
  if (has_target(g)) b.face = yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z);
  act_begin(g, sun_time(g) && !b.crash ? MS_BASK : MS_PERCH);
  b.wind = b.act == MS_BASK ? BASK_T : PERCH_REST[stage_of(g)];
  plat_log("messaggero: si posa %s%d (vita %.0f su %.0f, fotogramma %u)", b.den >= 0 ? "alla guglia " : "lontano dalle guglie ", b.den + 1,
           (double)b.hp, (double)b.hp_max, g.tick);
}

void begin_rise(Game& g) {
  act_begin(g, MS_RISE);
  g.boss.wind = RISE_T;
  ev_sound(g, SND_MESSENGER_CRY, g.boss.pos);
}

// --- the moves on the ground ----------------------------------------------------------------------------------------------

// The hero to aim at: the one it came for, if in play and in sight; otherwise the nearest it sees; -1 none.
int aim_hero(Game& g) {
  const Boss& b = g.boss;
  const Vec3 eye = flat(b.pos) + v3(0, 1.2f, 0);
  if (in_play(g, b.idle_t) && !level_blocked(&g.L, eye, player_chest(g.pl[b.idle_t]))) return b.idle_t;
  int best = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j) || level_blocked(&g.L, eye, player_chest(g.pl[j]))) continue;
    const float d = dist2d(g.pl[j].pos, b.pos);
    if (d < bd) { bd = d; best = j; }
  }
  return best >= 0 ? best : (has_target(g) ? b.target : -1);
}

// The fan of feathers at a hero: five spokes marked from its middle, each as long as its feather flies before a wall (and
// how long: Boss::fan_len, as far as its feather will fly).
void begin_feathers(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g), j = aim_hero(g);
  act_begin(g, MS_FEATHERS);
  b.act_yaw = j >= 0 ? yaw_of(g.pl[j].pos.x - b.pos.x, g.pl[j].pos.z - b.pos.z) : b.face;
  b.wind = FEATHER_WINDS[st];
  const float out = MESSENGER_R + FEATHER_OUT, v = FEATHER_V[st];
  static_assert(FEATHERS <= MAX_FAN, "a length for each spoke of the fan");
  for (int k = 0; k < FEATHERS; ++k) {
    const float yaw = b.act_yaw + FEATHER_STEP * (float)(k - FEATHERS / 2);
    const Vec3 u = dir_yaw(yaw), a = v3(b.pos.x + u.x * out, FEATHER_Y, b.pos.z + u.z * out);
    const float len = fist_reach(g, a, yaw, FEATHER_RANGE);
    b.fan_len[k] = len;
    Marker* m = marker_new(g, MK_LANE, flat(b.pos), FEATHER_HALF, b.wind + (int)(len / v * 60.0f) + 4);
    if (!m) continue;
    m->yaw = yaw;
    m->len = out + len;
    m->fire_at = b.wind;
  }
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
}

// The feathers along their spokes: as far as the walls let them now, and no farther than their spoke was marked (a crate on
// it broken meanwhile does not lengthen it).
void fire_feathers(Game& g) {
  Boss& b = g.boss;
  const float out = MESSENGER_R + FEATHER_OUT, v = FEATHER_V[stage_of(g)];
  for (int k = 0; k < FEATHERS; ++k) {
    const float yaw = b.act_yaw + FEATHER_STEP * (float)(k - FEATHERS / 2);
    const Vec3 u = dir_yaw(yaw), a = v3(b.pos.x + u.x * out, FEATHER_Y, b.pos.z + u.z * out);
    const float len = fminf(b.fan_len[k], fist_reach(g, a, yaw, FEATHER_RANGE));
    b.fan_len[k] = 0.0f;
    if (len < 0.05f) continue;
    Shot* s = shot_new(g, SK_FEATHER, -2, a, u * v);
    if (!s) continue;
    s->left = len;
    s->dmg = FEATHER_DMG * diff_dmg(g);
    s->r = FEATHER_R;
    s->yaw = yaw;
  }
  ev_sound(g, SND_FEATHERS, b.pos);
  b.sq_v -= 2.5f;
}

// The distance from p to the segment a-b (on the ground).
float seg_dist(Vec3 p, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
  const float t = l2 > 1e-6f ? clampf(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0.0f, 1.0f) : 0.0f;
  return dist2d(p, v3(a.x + dx * t, 0.0f, a.z + dz * t));
}

// Is the lane from a to b free for its dive: in the arena all along, DIVE_CLEAR on each side of its line free of walls,
// rocks, crates and water (it flies over the holes)?
bool lane_ok(const Game& g, Vec3 a, Vec3 b) {
  const float len = dist2d(a, b);
  const Vec3 d = flat(b - a) * (1.0f / fmaxf(len, 1e-3f));
  for (float s = 0.0f; s <= len + 1e-3f; s += 0.4f) {
    const Vec3 q = a + d * s;
    if (level_zone_at(&g.L, q.x, q.z) != g.zone || !level_body_ok(&g.L, q.x, q.z, 0.0f, DIVE_CLEAR, PL_STEP, BODY_WALK)) return false;
  }
  return true;
}

// The dive: to the foot of another spire (the spot on the side it comes from), along a free lane; of those, the one that
// passes nearest to the hero it came for. Its lane marked from its middle to the end of its body there. False: no free lane.
bool begin_dive(Game& g) {
  Boss& b = g.boss;
  const int j = aim_hero(g);
  int best = -1;
  float bs = 1e30f;
  Vec3 to = b.pos;
  for (int k = 0; k < g.L.nspires; ++k) {
    if (k == b.den) continue;
    Vec3 p = b.pos;
    if (!foot_near(g, k, b.pos, false, &p)) continue;
    const float len = dist2d(p, b.pos);
    if (len < DIVE_MIN || !lane_ok(g, flat(b.pos), p)) continue;
    const float s = j >= 0 ? seg_dist(g.pl[j].pos, b.pos, p) - 0.01f * len : -len;
    if (s < bs) {
      bs = s;
      best = k;
      to = p;
    }
  }
  if (best < 0) return false;
  const int st = stage_of(g);
  act_begin(g, MS_DIVE);
  b.check = flat(b.pos);
  b.aim = to;
  b.queued = best;
  b.act_yaw = yaw_of(to.x - b.pos.x, to.z - b.pos.z);
  b.lane = dist2d(to, b.pos);
  b.run = 0.0f;
  b.shots = 0;
  b.wind = DIVE_WIND;
  Marker* m = marker_new(g, MK_LANE, b.check, DIVE_HALF, b.wind + (int)(b.lane / DIVE_V[st] * 60.0f) + 6);
  if (m) {
    m->yaw = b.act_yaw;
    m->len = b.lane + MESSENGER_R;
    m->fire_at = b.wind;
  }
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
  plat_log("messaggero: picchiata dalla guglia %d alla %d, %.1f m (fotogramma %u)", b.den + 1, best + 1, (double)b.lane, g.tick);
  return true;
}

// The heroes where its body passes along the lane (the feet low): struck and pushed aside, out of the lane and of its body.
// Never whoever is behind the start of the lane (behind its body as it sets off: not in the mark).
void dive_hits(Game& g) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > DIVE_TOP) continue;
    const float vx = p.pos.x - b.check.x, vz = p.pos.z - b.check.z;
    const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    if (fabsf(across) > DIVE_HALF + PL_R || along < fmaxf(0.0f, b.run - MESSENGER_R) || along > b.run + MESSENGER_R) continue;
    b.hitmask |= (uint8_t)(1u << j);
    const Vec3 n = across >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    const float out = DIVE_HALF + PL_R + SIDE_OUT + (along > b.lane - MESSENGER_R ? 0.4f : 0.0f);
    blow(g, j, DIVE_DMG * diff_dmg(g), n, out - fabsf(across), out + fabsf(across));
    add_shake(g, 0.12f);
  }
}

// The trail of light (last phase): the pools along the lane up to where it has got, never under a hero.
void trail(Game& g) {
  Boss& b = g.boss;
  const float span = b.lane - 2.0f * TRAIL_FROM;
  if (span < 0.0f) return;
  const int n = span <= TRAIL_STEP * (float)(MAX_POOLS - 1) ? (int)ceilf(span / TRAIL_STEP) + 1 : MAX_POOLS;
  const float step = n > 1 ? span / (float)(n - 1) : 0.0f;
  const Vec3 d = dir_yaw(b.act_yaw);
  while (b.shots < n && TRAIL_FROM + step * (float)b.shots <= b.run) {
    const Vec3 c = b.check + d * (TRAIL_FROM + step * (float)b.shots);
    b.shots++;
    bool under = false;
    for (int j = 0; j < MAX_PLAYERS; ++j) under |= in_play(g, j) && dist2d(g.pl[j].pos, c) < TRAIL_R + PL_R;
    if (!under) pool_new(g, c, TRAIL_R, TRAIL_T, POOL_LIGHT);
  }
}

// At the end of its lane: down at the foot of that spire; in the last phase, after its second dive, dazed.
void dive_end(Game& g) {
  Boss& b = g.boss;
  b.pos = b.aim;
  boss_fly(g, 0.0f);
  b.den = b.queued;
  b.queued = CRUISING;
  b.stuck_n++;
  b.check_t = 0;
  for (int k = 0; k < 10; ++k) {
    const float a = D_TWO_PI * (float)k / 10.0f;
    puff(g, b.pos + v3(d_cos(a) * 1.0f, 0.2f, d_sin(a) * 1.0f), PK_PUFF, PC_CRATER, v3(d_cos(a) * 2.2f, 1.0f, d_sin(a) * 2.2f), 1.1f, 22);
  }
  add_shake(g, 0.2f);
  b.sq_v += 2.5f;
  if (stage_of(g) == 2 && b.stuck_n >= 2) {
    act_begin(g, MS_DAZED);
    b.wind = DAZED_T;
    ev_sound(g, SND_BOSS_IMPACT, b.pos);
    plat_log("messaggero: a terra stordito dopo la seconda picchiata (fotogramma %u)", g.tick);
    return;
  }
  act_begin(g, MS_PERCH);
  b.wind = MOVE_REST[stage_of(g)];
}

// At 2/3 and at 1/3 of its health (after the card choice): the cry, and it calls the sun.
void begin_accel(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, MS_ACCEL);
  b.wind = b.roar = ACCEL_T;
  add_shake(g, 0.3f);
  show_msg(g, tr("IL MESSAGGERO ACCELERA!"), tr("arriva il sole: all'ombra!"), 0xFFD27A, 2, 120);
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
  sun_flare(g, SUN_FLARE_T);
  b.direct = g.sun == SUN_NONE;                      // (called: announced at one of the next steps)
  plat_log("messaggero: fase %d, accelera e chiama il sole (fotogramma %u)", stage + 1, g.tick);
}

// Landed, after a pause: the card choice and the cry if it is the time; in the sun no move (it basks once in a sun, then
// up till the sun is over); its moves in turn (the feathers, the dive; in the last phase a second dive, then dazed); with
// its moves done, up again. True if it began something.
bool next_move(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g);
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                       // the choice at the end of this step (game.cpp), then the cry
      return false;
    }
    begin_accel(g, stage);
    return true;
  }
  if (sun_time(g)) {
    if (b.act != MS_BASK && !b.crash) {
      act_begin(g, MS_BASK);
      b.wind = BASK_T;
      return true;
    }
    b.crash = true;                                  // (basked: up till the sun is over)
    begin_rise(g);
    return true;
  }
  if (b.alt >= MOVES[st]) {
    if (st == 2 && b.stuck_n < 2) {                  // (no free lane for its second dive: dazed all the same)
      act_begin(g, MS_DAZED);
      b.wind = DAZED_T;
      b.stuck_n = 2;
      return true;
    }
    begin_rise(g);
    return true;
  }
  // The order of its moves: every other landing the other way round, the feathers then the dive or the dive then the
  // feathers; in the last phase the dive, the feathers, the dive (the first trail of light has gone out by the second).
  const bool dive_first = (b.repath & 1) != 0;
  const int k = b.alt++;
  const bool dive = st == 2 ? k != 1 : (dive_first ? k == 0 : k == 1);
  if (dive && begin_dive(g)) return true;
  begin_feathers(g);
  return true;
}

}  // namespace

float messenger_hurt(const Game& g, float dmg) {
  const Boss& b = g.boss;
  if (b.under) return 0.0f;                          // high in the air
  if (b.act == MS_ACCEL) return dmg * ACCEL_K;       // crying to the sun
  if (b.act == MS_DAZED) return dmg * DAZED_K;       // dazed on the ground
  return dmg;
}

bool messenger_on_lane(const Game& g) { return g.boss.act == MS_DIVE && g.boss.act_t >= g.boss.wind; }

bool messenger_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= MS_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  if (b.target >= 0) b.idle_t = b.target;
  switch (act) {
    case MS_FLY:
      boss_fly(g, MESSENGER_FLY_H);
      begin_fly(g);
      return true;
    case MS_LAND: {                                  // over the spot of the spire nearest to its target, about to come down
      int k;
      Vec3 p;
      boss_fly(g, MESSENGER_FLY_H);
      choose_landing(g, &k, &p);
      b.queued = k >= 0 ? k : FREE_SPOT;
      b.aim = p;
      b.pos = hover_point(g);
      begin_land(g);
      return true;
    }
    default:
      break;
  }
  // The moves made landed: where it is if it is landed, otherwise at once at the foot of the spire nearest to its target
  // (any spire).
  if (b.fly_h > 0.0f || b.act == MS_NONE || b.act == MS_FLY || b.act == MS_LAND || b.act == MS_RISE) {
    int k;
    Vec3 p;
    b.den = -1;
    choose_landing(g, &k, &p);
    b.aim = p;
    b.pos = p;
    boss_fly(g, 0.0f);
    b.den = k;
  }
  b.queued = CRUISING;
  b.alt = 0;
  b.stuck_n = 0;
  b.check_t = 100;
  if (has_target(g)) b.face = yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z);
  switch (act) {
    case MS_PERCH:
    case MS_BASK:
      act_begin(g, act);
      b.wind = act == MS_BASK ? BASK_T : PERCH_REST[stage_of(g)];
      return true;
    case MS_FEATHERS:
      begin_feathers(g);
      return true;
    case MS_DIVE:
      return begin_dive(g);
    case MS_RISE:
      begin_rise(g);
      return true;
    case MS_ACCEL:
      begin_accel(g, b.stage);
      return true;
    case MS_DAZED:
      act_begin(g, MS_DAZED);
      b.wind = DAZED_T;
      b.stuck_n = 2;
      return true;
    default:
      return false;
  }
}

void messenger_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, MESSENGER_R, FIT_MID);
  b.pos = boss_spot(g, MESSENGER_R);
  b.target = -1;
  b.idle_t = -1;
  b.act = MS_NONE;
  b.queued = -1;
  b.last[0] = b.last[1] = MS_NONE;
  b.den = -1;
  b.side_t = -1;
  b.side = 0.0f;
  b.crash = false;
  b.cd = START_WAIT;
  boss_fly(g, MESSENGER_FLY_H);
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void messenger_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: it falls and vanishes in a burst of quicksilver
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  if (b.check_t < 100000) b.check_t++;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= AGGRO_FADE;
  if (b.direct && g.sun != SUN_NONE) b.direct = false;   // the sun it called is announced: the shade is known
  if (!sun_time(g)) b.crash = false;                      // (the sun is over: it may bask in the next one)
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.roar = 0;
    b.act = MS_NONE;
    b.direct = false;
    boss_fly(g, 0.0f);
    boss_sweep_away(g, PC_QUICKSILVER);
    ev_sound(g, SND_MESSENGER_CRY, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 2.5f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, PK_LEAF, (k & 1) ? PC_QUICKSILVER : PC_GOLD, vel, 1.2f, life);
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_QUICKSILVER, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("MESSAGGERO ALATO SCONFITTO!"),
             hero_playable(g, CH_LESTO) ? tr("il sole di Caloris tramonta") : tr("Lesto si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: messaggero alato (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  const int st = stage_of(g);
  if (b.act == MS_NONE) {                         // at the start: a moment in the air, then round the fight
    if (--b.cd > 0) return;
    begin_fly(g);
    return;
  }
  b.act_t++;
  switch (b.act) {
    case MS_FLY: {
      boss_fly(g, fminf(MESSENGER_FLY_H, b.fly_h + CLIMB_V * DT));
      if (b.queued == CRUISING) {                    // round the fight
        b.phase = d_wrap_pi(b.phase + ARC_SWING * DT);
        b.way = cruise_point(g);
        fly_to(g, b.way, FLY_V[st]);
        // (The sun called, the shade not known yet: it lands when it is; basked in this sun already: it flies till the sun
        // is over.)
        const bool wait_sun = (b.direct && b.act_t < SUN_WAIT_MAX) || (b.crash && sun_time(g) && b.act_t < SUN_WAIT_MAX + 2 * SUN_FLARE_T);
        if (--b.cd <= 0 && !wait_sun) {
          int k;
          Vec3 p;
          choose_landing(g, &k, &p);
          b.queued = k >= 0 ? k : FREE_SPOT;
          b.aim = p;
          b.end_t = b.act_t;
        }
        break;
      }
      b.way = hover_point(g);                        // to the point over its spot
      fly_to(g, b.way, FLY_V[st] * 1.3f);
      if ((dist2d(b.pos, b.way) < 0.4f && b.fly_h >= MESSENGER_FLY_H - 0.01f) || b.act_t - b.end_t >= APPROACH_MAX) begin_land(g);
      break;
    }
    case MS_LAND: {
      const int drop = b.wind - LAND_DROP;
      if (b.act_t < drop) {                          // hovering north of its circle, the circle in sight
        boss_fly(g, fminf(MESSENGER_FLY_H, b.fly_h + CLIMB_V * DT));
        b.way = hover_point(g);
        fly_to(g, b.way, FLY_V[st]);
        face_toward(g, b.aim, 4.0f);
        break;
      }
      if (b.act_t == drop) {
        b.check = flat(b.pos);
        b.run = b.fly_h;
        ev_sound(g, SND_MESSENGER_DIVE, b.pos);
      }
      const float u = clampf((float)(b.act_t - drop) / (float)LAND_DROP, 0.0f, 1.0f), glide = u * u * (3.0f - 2.0f * u);
      b.pos.x = b.check.x + (b.aim.x - b.check.x) * glide;
      b.pos.z = b.check.z + (b.aim.z - b.check.z) * glide;
      boss_fly(g, b.run * (1.0f - u * u));
      face_toward(g, b.aim, 8.0f);
      if (b.act_t >= b.wind) land(g);
      break;
    }
    case MS_PERCH:
    case MS_BASK:
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act == MS_BASK && !sun_time(g)) {        // (the sun is over: its moves)
        act_begin(g, MS_PERCH);
        b.wind = MOVE_REST[st];
        break;
      }
      if (b.act_t < b.wind) break;
      if (!next_move(g)) b.act_t = b.wind;           // (the cards, or the sun: it looks again at the next step)
      break;
    case MS_FEATHERS:
      if (b.act_t < b.wind) {                        // its wings open to the side of the fan
        face_toward(g, b.pos + dir_yaw(b.act_yaw), 6.0f);
        break;
      }
      if (b.act_t == b.wind) fire_feathers(g);
      if (b.act_t >= b.wind + 12) {
        act_begin(g, MS_PERCH);
        b.wind = MOVE_REST[st];
      }
      break;
    case MS_DIVE: {
      if (b.act_t < b.wind) {                        // gathered, facing its lane
        face_toward(g, b.aim, 6.0f);
        if (b.act_t == b.wind - 1) ev_sound(g, SND_MESSENGER_DIVE, b.pos);
        break;
      }
      boss_fly(g, DIVE_H);                           // low and fast: nothing hits it, it bumps into nobody
      b.face = b.act_yaw;
      b.run = fminf(b.lane, b.run + DIVE_V[st] * DT);
      const Vec3 d = dir_yaw(b.act_yaw);
      b.pos.x = b.check.x + d.x * b.run;
      b.pos.z = b.check.z + d.z * b.run;
      dive_hits(g);
      if (st == 2) trail(g);
      if ((b.act_t & 1) == 0) puff(g, b.pos + v3(0, 0.4f, 0), PK_PUFF, PC_CRATER, v3(0, 0.6f, 0), 0.9f, 20);
      if (b.run >= b.lane) dive_end(g);
      break;
    }
    case MS_RISE: {                                  // up, and already away (round the heroes it would hide)
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      boss_fly(g, MESSENGER_FLY_H * f * f * (3.0f - 2.0f * f));
      if (b.fly_h > 1.0f) fly_to(g, cruise_point(g), FLY_V[st] * 0.7f);
      if (b.act_t >= b.wind) begin_fly(g);
      break;
    }
    case MS_ACCEL:
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 1.5f);
      if (b.act_t < b.wind) break;
      if (g.sun != SUN_NONE && !b.crash && !shade_within(g, b.pos, MESSENGER_R + PL_R)) {   // (a second call while the sun is on)
        act_begin(g, MS_BASK);
        b.wind = BASK_T;
      } else {
        begin_rise(g);
      }
      break;
    case MS_DAZED:
      if (b.act_t >= b.wind) begin_rise(g);
      break;
    default:
      begin_fly(g);
      break;
  }
}

}  // namespace mercurio

// Venus's boss (0.9): the lava dragon, in its arena Maat Mons (the caldera of the highest volcano of Venus: a lake of
// lava with islands of basalt and bridges). Its row is in BOSSES (worlds/registry.cpp), its actions (DA_*), the times
// it shares with its drawing and the fields of Boss it uses in worlds/venere.h, its look in view/worlds/venere_drago.cpp,
// its tests in tests/test_venere_boss.cpp.
//
// It lives under the lava, where nothing reaches it (Boss::under): only its wake of bubbles shows, and only on the lava.
// One cycle:
//  - under the lava (DA_SWIM) it swims to the shore near a hero: whoever hurt it the most lately, otherwise the heroes
//    in turn. It passes under the bridges and the strips of rock between two stretches of lava (at most TUNNEL cells
//    of ground in a row): the whole lake is its own;
//  - there the lava boils on a circle of 2.5 m marked 1 s (DA_EMERGE) and it comes out: whoever is still in the circle
//    with the feet on the ground is hurt and thrown up, always onto ground from which one walks away (never into the
//    lava, the acid, the crust that burns, a pool, a hole, a wall, the mark of a blow still to come);
//  - out of the lava for 4-5 s, open to every hit, it makes one or two attacks: the breath of fire at a hero within its
//    reach (DA_BREATH: a sector 8 m long marked 1 s, then the flame for 1.5 s: whoever stays in it is hit and burns,
//    whoever leaves it is not), the blow of the tail at whoever stands behind it (DA_TAIL: the sector behind marked
//    0.6 s, then it sweeps them away, onto safe ground), the bubbles of lava in an arc at the heroes far away
//    (DA_BUBBLES: SK_MAGMA, each with its red circle, a pool of lava for 3 s where it lands; only on an arc that comes
//    down in its circle, over the trees and the rocks). Then it dives back (DA_DIVE);
//  - at 2/3 and at 1/3 of its health, as soon as the move in progress is over: the card choice (as with the gladiator,
//    the worm, Phobos and Deimos), then it roars (DA_ROAR: "IL DRAGO SI INFURIA!", the hits take a quarter) and makes
//    the lava rise in the arena (lava_rise: the crust of the shore is lava for 8 s); then it is faster (it swims faster,
//    stays under and rests less, more bubbles);
//  - in the last phase, every other time, it rises out of the lake instead (DA_FLY): high up nothing reaches it; it
//    circles over the fight, its shadow on the ground, then swoops down (DA_SWOOP) on a circle marked 1.2 s under a hero,
//    with the shock wave (wave_new); it lies there 2 s, dazed (DA_DAZED: the hits deal 50% more), then flies back to the
//    lava and dives.
// Whoever keeps away from the shore is reached anyway: by the bubbles, and in the last phase by the flight. Whoever it
// hits is pushed or thrown towards safe ground (the throw follows the real flight, the shove of its body out of the way
// included), and it starts no move while someone is still up in the air: who lands has the whole mark of the next one to
// get out of it. A circle it marks under a hero is a little off them, on the side away from the open ground: stepping out
// of it away from its middle leads into the open. It never gets stuck: under the lava it comes out within SWIM_MAX, in
// the air it always comes down, on the ground (a map without lava) it goes on attacking.
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace venere {

using namespace mon;

namespace {

// Times in frames (60 a second), lengths in metres, damage in round 1 (diff_dmg scales it). The stages (0, 1, 2) are
// the thirds of its health.
const float DRAGON_R = 1.4f;                          // the row's radius (boss_r): its body
const int START_WAIT = 90;                            // under the lava at the start, before it swims
// Under the lava: how fast it swims (the heroes run at 4.7-5), how long it stays under at least (it comes out within
// SWIM_MAX anyway), how often it looks again for the shore near its hero and for its way; under the ground between two
// stretches of lava (a bridge, an island, a strip of rock) at most TUNNEL cells in a row.
const float SWIM_V[3] = { 3.6f, 4.3f, 5.0f };
const int UNDER_MIN[3] = { 110, 85, 65 };
const int SWIM_MAX = 540, SHORE_EVERY = 30, REPATH = 8;
const int TUNNEL = 3;
// Coming out: the circle (DRAGON_EMERGE_T frames), its blow, how high it throws whoever is in it.
const float EMERGE_R = 2.5f, EMERGE_DMG = 18.0f, EMERGE_UP = 1.6f;
// Out of the lava: for OUT_T frames, at most ATTACKS moves, REST_T between two (half of it after coming out; longer while
// a hero it threw up is still in the air); it goes back under when less than LEAVE_T frames are left.
const int OUT_T[3] = { 270, 270, 300 };
const int ATTACKS[3] = { 2, 2, 2 };
const int REST_T[3] = { 42, 32, 24 };
const int LEAVE_T = 36;
// The breath: its blow (once, whoever is in the sector when the flame comes or walks into it), then the burn while one
// stays in it (as the lava: LAVA_DPS, one every HOT_EVERY frames; not Zolfo); the feet higher than FLAME_TOP are over it.
const float BREATH_DMG = 22.0f, BREATH_KNOCK = 4.0f, FLAME_TOP = 1.2f;
// The tail: whoever is behind it within DRAGON_TAIL_R (the gladiator's sector, BOSS_SWEEP_HALF on each side), the feet
// lower than TAIL_TOP: its blow, and swept away TAIL_UP high onto safe ground. It turns to it only within TAIL_IN of it.
const float TAIL_DMG = 20.0f, TAIL_UP = 0.7f, TAIL_TOP = 1.0f, TAIL_IN = 0.3f;
// The bubbles: how many in a volley, one every BUBBLE_EVERY after BUBBLE_WIND; their flight (on the Earth), their circle,
// their blow; at the heroes farther than BUBBLE_FAR, where they are (a hero who keeps moving leaves the circles behind).
const int BUBBLE_N[3] = { 3, 4, 5 };
const int BUBBLE_WIND = 24, BUBBLE_EVERY = 14, BUBBLE_REST = 12;
const float BUBBLE_T = 1.2f, BUBBLE_R = 1.1f, BUBBLE_DMG = 16.0f, BUBBLE_FAR = 6.5f;
const float MOUTH_Y = 4.6f, MOUTH_Z = 3.0f;          // where the bubbles leave its mouth (as drawn when it spits)
// The roar at 2/3 and at 1/3: how long, how much of a hit it takes meanwhile, how long the crust is lava.
const int ROAR_T = 90;
const float ROAR_K = 0.25f;
const int LAVA_RISE_T = 8 * 60;
// The flight (last phase): up and down at CLIMB_V, across at FLY_V, round the middle of the fight (FLY_SOUTH metres south
// of it, so that the camera, which looks down from the south, shows it over the heroes) at FLY_RING; the swoop after
// FLY_T frames up there, back to the lava after FLY_MAX if it cannot.
const float CLIMB_V = 4.0f, FLY_V = 7.0f, FLY_RING = 4.5f, FLY_SOUTH = 1.5f, FLY_EDGE = 3.0f;
const int FLY_T = 150, FLY_MAX = 600;
// The swoop: its circle, its blow, the shock wave; dazed after it (DRAGON_DAZED_T frames) it takes DAZED_K.
const float SWOOP_R = 2.5f, SWOOP_DMG = 26.0f, SWOOP_KNOCK = 6.0f, WAVE_R = 6.0f, WAVE_DMG = 14.0f;
const int WAVE_T = 60;
const float DAZED_K = 1.5f;
// Whom it comes out at: the hero who hurt it the most lately (at least AGGRO_MIN, the one of the last time AGGRO_AGAIN
// more), otherwise the heroes in turn. The damage fades by AGGRO_FADE a frame (about a third a second).
const float AGGRO_MIN = 40.0f, AGGRO_AGAIN = 60.0f, AGGRO_FADE = 0.993f;
// Whoever it throws up lands TOSS_MIN to TOSS_FAR metres away, TOSS_PREF if it can, never faster than TOSS_VMAX; who
// stands inside its body when a blow comes is thrown up at least INSIDE_UP.
const float TOSS_MIN = 1.2f, TOSS_PREF = 2.6f, TOSS_FAR = 6.0f, TOSS_VMAX = 9.0f, INSIDE_UP = 0.8f;
// The circles it marks under a hero (a bubble, the swoop) are AIM_OFF metres off them (under_hero).
const float AIM_OFF = 0.3f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return in_play(g, g.boss.target); }
// Thrown up and not yet able to get out of the way (player_launch; back on the ground less than 20 frames ago).
bool thrown(const Player& p) { return p.tramp_t != 0; }

Vec3 flat(Vec3 p) { return v3(p.x, 0.0f, p.z); }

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

void face_yaw_to(Game& g, float yaw, float rate) {
  Boss& b = g.boss;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
}

// Out of the lava: the hero it faces, the nearest in play (those not hidden first), kept at least two seconds.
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

// Under the lava: the hero it goes to. Whoever hurt it the most lately (the one of the last time only with much more
// than the others), otherwise the next one in turn after the one of the last time (Boss::idle_t).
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
  if (act == DA_BREATH || act == DA_BUBBLES || act == DA_TAIL || act == DA_SWOOP) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
}

// --- under the lava: its way ----------------------------------------------------------------------------------------
// It swims over the lava cells of the zone, from cell to cell (8 neighbours, never cutting a corner that is not lava),
// and under the ground between two stretches of lava, along a row or a column, at most TUNNEL cells in a row (a bridge,
// a strip of rock; never under a wall, a rock, a hole). Scratch of the ways (no state of the game: worked out again
// whenever needed): steps from every cell, with r cells of ground in a row from there towards where the way began.
int16_t g_steps[LV_MAX_H][LV_MAX_W][TUNNEL + 1];
int16_t g_q[LV_MAX_W * LV_MAX_H * (TUNNEL + 1)][3];
const int D8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };

bool lava_cell(const Game& g, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < g.L.W && cz < g.L.H && g.L.cell[cz][cx] == C_LAVA && g.L.zone[cz][cx] == g.zone;
}

// Ground it passes under: a cell of its zone, not lava, that stops nobody who walks.
bool under_ok(const Game& g, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < g.L.W && cz < g.L.H && g.L.zone[cz][cx] == g.zone && g.L.cell[cz][cx] != C_LAVA &&
         !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
}

// Can it go from cell (x, z) to its neighbour k? Then *lava says whether that one is lava.
bool swim_move(const Game& g, int x, int z, int k, bool* lava) {
  const int nx = x + D8[k][0], nz = z + D8[k][1];
  *lava = lava_cell(g, nx, nz);
  if (k >= 4) return *lava && lava_cell(g, x, z) && lava_cell(g, nx, z) && lava_cell(g, x, nz);
  return *lava || under_ok(g, nx, nz);
}

// The steps from (sx, sz) (a lava cell) to every cell it can swim to, in g_steps; without `tunnels` only over the lava.
void swim_field(const Game& g, int sx, int sz, bool tunnels) {
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx)
      for (int r = 0; r <= TUNNEL; ++r) g_steps[cz][cx][r] = -1;
  if (!lava_cell(g, sx, sz)) return;
  int qn = 0, qh = 0;
  g_steps[sz][sx][0] = 0;
  g_q[qn][0] = (int16_t)sx;
  g_q[qn][1] = (int16_t)sz;
  g_q[qn][2] = 0;
  qn++;
  while (qh < qn) {
    const int x = g_q[qh][0], z = g_q[qh][1], r = g_q[qh][2];
    qh++;
    const int d = g_steps[z][x][r];
    for (int k = 0; k < 8; ++k) {
      bool lava;
      if (!swim_move(g, x, z, k, &lava)) continue;
      const int nx = x + D8[k][0], nz = z + D8[k][1], nr = lava ? 0 : r + 1;
      if (nr > (tunnels ? TUNNEL : 0) || g_steps[nz][nx][nr] >= 0) continue;
      g_steps[nz][nx][nr] = (int16_t)(d + 1);
      g_q[qn][0] = (int16_t)nx;
      g_q[qn][1] = (int16_t)nz;
      g_q[qn][2] = (int16_t)nr;
      qn++;
    }
  }
}

int steps_at(int cx, int cz) {
  int best = -1;
  for (int r = 0; r <= TUNNEL; ++r)
    if (g_steps[cz][cx][r] >= 0 && (best < 0 || g_steps[cz][cx][r] < best)) best = g_steps[cz][cx][r];
  return best;
}

// Is there room for its body at c, out of the lava (walls, rocks, holes; not the lava)?
bool body_room(const Game& g, Vec3 c, float r) { return level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT); }

// The shore near p (a hero) that it can swim to from where it is: the centre of a lava cell it reaches that touches by a
// side ground one walks on, with room for its body (if there is one at all), nearest to p.
bool shore_near(Game& g, Vec3 p, Vec3* out) {
  const Boss& b = g.boss;
  int bx, bz;
  if (!level_cell(&g.L, b.pos.x, b.pos.z, &bx, &bz)) return false;
  swim_field(g, bx, bz, true);
  const ZoneDef& zd = g.L.zones[g.zone];
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  float bd[2] = { 1e30f, 1e30f };
  Vec3 best[2] = { b.pos, b.pos };
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      if (!lava_cell(g, cx, cz) || g_steps[cz][cx][0] < 0) continue;
      bool shore = false;
      for (int k = 0; k < 4 && !shore; ++k) {
        const int x = cx + D4[k][0], z = cz + D4[k][1];
        shore = under_ok(g, x, z) && g.L.cell[z][x] != C_ACID;
      }
      if (!shore) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      const float d = dist2d(c, p);
      const int room = body_room(g, c, DRAGON_R) ? 0 : 1;
      if (d < bd[room]) { bd[room] = d; best[room] = c; }
    }
  if (bd[0] < 1e29f) *out = best[0];
  else if (bd[1] < 1e29f) *out = best[1];
  else return false;
  return true;
}

// The next point of its way from where it is to `to` (a lava cell): the centre of the next cell, `to` in the last one;
// where it is if it cannot get there. Round the islands over the lava (its wake in sight) when it can, under the ground
// only where the lava does not join (a bridge between two lakes).
Vec3 swim_next(Game& g, Vec3 to) {
  const Boss& b = g.boss;
  int tx, tz, fx, fz;
  if (!level_cell(&g.L, to.x, to.z, &tx, &tz) || !level_cell(&g.L, b.pos.x, b.pos.z, &fx, &fz)) return b.pos;
  if (tx == fx && tz == fz) return v3(to.x, 0.0f, to.z);
  swim_field(g, tx, tz, false);
  if (steps_at(fx, fz) < 0) swim_field(g, tx, tz, true);
  const int here = steps_at(fx, fz);
  int best = 1 << 30, bx = -1, bz = -1;
  for (int k = 0; k < 8; ++k) {
    bool lava;
    if (!swim_move(g, fx, fz, k, &lava)) continue;
    const int nx = fx + D8[k][0], nz = fz + D8[k][1], s = steps_at(nx, nz);
    if (s < 0 || s >= best || (here >= 0 && s >= here)) continue;
    best = s;
    bx = nx;
    bz = nz;
  }
  if (bx < 0) return b.pos;
  return best == 0 ? v3(to.x, 0.0f, to.z) : cell_center(&g.L, bx, bz);
}

// The lava nearest to p with room for its body coming down into it (any lava, if none has room); false if there is none.
bool lava_spot(const Game& g, Vec3 p, Vec3* out) {
  return lava_nearest(g, p, 80.0f, out, DRAGON_R) || lava_nearest(g, p, 80.0f, out);
}

// --- where whoever it hits ends up ------------------------------------------------------------------------------------
// Ground a hero can land on and walk away from: a cell of the zone that stops nobody who walks, no hole, no lava or
// acid, no crust while the lava rises or is about to. Of these, the largest piece that holds together (the ground round
// the lake, with the islands joined to it by a bridge) and the one the hero stands on (an island: they jumped there).
int16_t g_land[LV_MAX_H][LV_MAX_W];                 // (scratch: the piece of every cool cell, -1 none)

bool cool_cell(const Game& g, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) return false;
  if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const int c = g.L.cell[cz][cx];
  if (c == C_LAVA || c == C_ACID) return false;
  return c != C_CRUST || (g.flood == FLOOD_NONE && g.flood_high == 0);
}

// Labels the pieces of cool ground of the zone in g_land; returns the largest.
int land_pieces(const Game& g) {
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) g_land[cz][cx] = -1;
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  int n = 0, big = -1, big_n = 0;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      if (g_land[cz][cx] >= 0 || !cool_cell(g, cx, cz)) continue;
      int qn = 0, qh = 0;
      g_land[cz][cx] = (int16_t)n;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], z = q[qh][1];
        qh++;
        for (int k = 0; k < 4; ++k) {
          const int nx = x + D4[k][0], nz = z + D4[k][1];
          if (nx < zd.x0 || nz < zd.z0 || nx > zd.x1 || nz > zd.z1 || g_land[nz][nx] >= 0 || !cool_cell(g, nx, nz)) continue;
          g_land[nz][nx] = (int16_t)n;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)nz;
          qn++;
        }
      }
      if (qn > big_n) {
        big_n = qn;
        big = n;
      }
      n++;
    }
  return big;
}

int piece_at(const Game& g, Vec3 p) {
  int cx, cz;
  if (!level_cell(&g.L, p.x, p.z, &cx, &cz) || g.L.zone[cz][cx] != g.zone) return -1;
  return g_land[cz][cx];
}

// Is p (where a hero would stand) on the pieces a or b, all of their body on them, with nothing that burns or hurts
// there: no pool, no circle or sector of a blow still to come, not in the dragon's body?
bool safe_at(const Game& g, Vec3 p, int a, int b) {
  static const float OFF[5][2] = { { 0.0f, 0.0f }, { PL_R, 0.0f }, { -PL_R, 0.0f }, { 0.0f, PL_R }, { 0.0f, -PL_R } };
  for (const auto& o : OFF) {
    const int k = piece_at(g, v3(p.x + o[0], 0.0f, p.z + o[1]));
    if (k < 0 || (k != a && k != b)) return false;
  }
  if (!level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const Boss& bs = g.boss;
  if (bs.alive && !bs.under && dist2d(p, bs.pos) < boss_r(g) + PL_R + 0.3f) return false;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive) continue;
    const float d = dist2d(p, m.pos);
    if ((m.kind == MK_POOL || m.kind == MK_LOB) && d < m.r + PL_R + 0.2f) return false;
    if (m.kind == MK_SWEEP && d < m.r + PL_R + 0.3f) {
      const float half = marker_sweep_half(m) + 0.2f;
      if (d < 0.5f || fabsf(d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw)) < half + PL_R / d) return false;
    }
  }
  return true;
}

// Frames in the air of whoever is thrown up h metres (as player_update moves them).
int air_frames(const Game& g, float h) {
  float vy = sqrtf(2.0f * grav(g) * h), y = 0.0f;
  int n = 0;
  do {
    vy -= grav(g) * DT;
    y += vy * DT;
    n++;
  } while (y > 0.0f && n < 600);
  return n;
}

// Where a hero thrown from `from` at (vx, vz) comes down after n frames, moved as player_update moves them: at most
// 0.22 m a frame, and shoved out of the dragon's body while it is out of the lava (boss_push: who stands where it comes
// out is shoved aside first). False if a wall or an obstacle is in the way (they would stop against it).
bool flight(const Game& g, Vec3 from, float vx, float vz, int n, Vec3* end) {
  const Boss& b = g.boss;
  const bool body = b.alive && !b.under;
  const float R = boss_r(g) + PL_R;
  float mx = vx * DT, mz = vz * DT;
  const float m = sqrtf(mx * mx + mz * mz);
  if (m > 0.22f) {
    mx *= 0.22f / m;
    mz *= 0.22f / m;
  }
  float x = from.x, z = from.z;
  for (int k = 0; k < n; ++k) {
    x += mx;
    z += mz;
    const float dx = x - b.pos.x, dz = z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
    if (body && d < R) {
      if (d < 1e-4f) {
        z += R;
      } else {
        x = b.pos.x + dx / d * R;
        z = b.pos.z + dz / d * R;
      }
    }
    if (!level_body_ok(&g.L, x, z, 0.0f, PL_R * 0.8f, PL_STEP, BODY_WALK)) return false;
  }
  *end = v3(x, 0.0f, z);
  return true;
}

// Hero j, hit by a blow from c, thrown up h metres: onto the safe ground (safe_at) nearest to TOSS_PREF metres from where
// they are, away from c if it can, along a way free of walls (the shove of its body included: flight); straight up if
// there is none. Returns where they will land.
Vec3 toss(Game& g, int j, Vec3 c, float h) {
  const Player& p = g.pl[j];
  const int main = land_pieces(g), own = piece_at(g, p.pos);
  const int n = air_frames(g, h);
  const float t = (float)n * DT;
  const float reach = fminf(TOSS_FAR, TOSS_VMAX * t);
  float ax = p.pos.x - c.x, az = p.pos.z - c.z, al = sqrtf(ax * ax + az * az);
  if (al < 0.05f) {
    ax = d_sin(p.yaw + D_PI);
    az = d_cos(p.yaw + D_PI);
    al = 1.0f;
  }
  ax /= al;
  az /= al;
  int pcx, pcz;
  if (!level_cell(&g.L, p.pos.x, p.pos.z, &pcx, &pcz)) pcx = pcz = 0;
  const int span = (int)reach + 1;
  float bs = -1e30f, bvx = 0.0f, bvz = 0.0f;
  Vec3 best = flat(p.pos);
  for (int cz = pcz - span; cz <= pcz + span; ++cz)
    for (int cx = pcx - span; cx <= pcx + span; ++cx) {
      if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H) continue;
      const Vec3 q = cell_center(&g.L, cx, cz);
      const float dx = q.x - p.pos.x, dz = q.z - p.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d < TOSS_MIN || d > reach) continue;
      const bool own_land = main < 0 || piece_at(g, q) == main;
      const float score = (dx * ax + dz * az) / d * 1.5f - fabsf(d - TOSS_PREF) - (own_land ? 0.0f : 2.0f) -
                          (g.L.cell[cz][cx] == C_CRUST ? 0.6f : 0.0f);
      if (score <= bs) continue;
      Vec3 land;
      if (!flight(g, p.pos, dx / t, dz / t, n, &land) || !safe_at(g, land, main, own)) continue;
      bs = score;
      best = land;
      bvx = dx / t;
      bvz = dz / t;
    }
  player_launch(g, j, h, bvx, bvz);
  return best;
}

// The push of a blow from c on hero j (knock, as hurt_player: about knock / 11 metres): away from c, or turned as little
// as it takes to end on safe ground; none if there is no such way. Returns the point to push away from.
Vec3 push_from(Game& g, int j, Vec3 c, float knock) {
  const Player& p = g.pl[j];
  const int main = land_pieces(g), own = piece_at(g, p.pos);
  const float dx = p.pos.x - c.x, dz = p.pos.z - c.z;
  const float yaw = dx * dx + dz * dz > 0.0025f ? yaw_of(dx, dz) : p.yaw + D_PI;
  static const float TURN[9] = { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f, 2.3f, -2.3f };
  const float len = knock * DT / 0.18f + 0.3f;
  for (const float a : TURN) {
    const Vec3 d = dir_yaw(yaw + a);
    bool ok = true;
    for (float s = 0.25f; s <= len + 0.01f && ok; s += 0.25f) {
      const Vec3 q = flat(p.pos) + d * s;
      ok = level_body_ok(&g.L, q.x, q.z, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT) && piece_at(g, q) >= 0 &&
           (piece_at(g, q) == main || piece_at(g, q) == own);
    }
    if (ok) return flat(p.pos) - d;
  }
  return flat(p.pos);                               // (no safe way: hurt_player does not push from where they are)
}

void hit(Game& g, int j, float dmg, Vec3 c, float knock) {
  const Vec3 from = push_from(g, j, c, knock);
  hurt_player(g, j, dmg, from, dist2d(from, g.pl[j].pos) > 0.01f ? knock : 0.0f);
}

// Whoever has their feet on the ground within the circle (c, r) when the blow comes (not who was thrown up and came down
// into it): dmg, then thrown up `up` metres onto safe ground or (up 0) pushed away; who stands inside its body (where it
// comes out of the lava or down from the air) is thrown up all the same, at least INSIDE_UP: a push would end where its
// body shoves them (boss_push), maybe in the lava. Returns the heroes it reached (a bit each).
uint8_t ground_blow(Game& g, Vec3 c, float r, float dmg, float knock, float up) {
  const Boss& b = g.boss;
  uint8_t reached = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || !p.grounded || p.pos.y > c.y + 0.3f || thrown(p) || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    reached |= (uint8_t)(1u << j);
    const bool inside = !b.under && dist2d(p.pos, b.pos) < boss_r(g) + PL_R + 0.05f;
    if (up > 0.0f || inside) {
      if (hurt_player(g, j, dmg, c, 0.0f)) toss(g, j, c, fmaxf(up, INSIDE_UP));
    } else {
      hit(g, j, dmg, c, knock);
    }
  }
  return reached;
}

void splash(Game& g, Vec3 p, int n, float rr, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * rr, 0.2f, d_sin(a) * rr), (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_MAGMA,
         v3(d_cos(a) * 2.0f, 2.4f, d_sin(a) * 2.0f), size, 30);
  }
}

// --- the moves ----------------------------------------------------------------------------------------------------------

// Under the lava, towards the shore near the hero it chose.
void begin_swim(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_SWIM);
  b.under = true;
  boss_fly(g, 0.0f);
  b.under = true;
  b.amp = 0.0f;
  b.repath = 0;
  b.target = pick_hero(g);
  b.target_t = 0;
  b.way = b.aim = flat(b.pos);
}

// The lava boils on the circle where it comes out (where it is: a shore), then it comes out.
void begin_emerge(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_EMERGE);
  b.under = true;
  b.wind = DRAGON_EMERGE_T;
  b.aim = flat(b.pos);
  marker_new(g, MK_LOB, b.aim, EMERGE_R, DRAGON_EMERGE_T + 2);    // (still on the ground in the frame it comes out)
  ev_sound(g, SND_LAVA_BUBBLE, b.pos);
}

// Out of the lava: whoever is in the circle thrown up, the splash, out for OUT_T, a moment before the first move.
void emerge(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g);
  b.under = false;
  b.amp = 0.0f;
  b.check_t = 0;
  ground_blow(g, b.aim, EMERGE_R, EMERGE_DMG * diff_dmg(g), 0.0f, EMERGE_UP);
  splash(g, b.pos, 14, 1.2f, 1.4f);
  burst(g, b.pos + v3(0, 1.0f, 0), 12, PC_MAGMA, 4.5f);
  add_shake(g, 0.35f);
  ev_sound(g, SND_DRAGON_EMERGE, b.pos);
  b.sq_v += 3.0f;
  if (has_target(g)) b.idle_t = b.target;
  b.stuck_n++;
  b.alt = 0;
  b.cd = OUT_T[st];
  b.target_t = 100000;                              // out of the lava: the nearest hero
  pick_target_of(g);
  if (has_target(g)) b.face = yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z);
  act_begin(g, DA_REST);
  b.act_t = REST_T[st] / 2;
  plat_log("boss: il drago esce dalla lava a %.1f %.1f (fotogramma %u)", (double)b.pos.x, (double)b.pos.z, g.tick);
}

// The breath at hero j: the sector marked in front of it towards them, then the flame.
void begin_breath(Game& g, int j) {
  Boss& b = g.boss;
  const Vec3 t = g.pl[j].pos;
  act_begin(g, DA_BREATH);
  b.target = j;
  b.target_t = 0;
  b.act_yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z);
  b.wind = DRAGON_BREATH_WIND;
  Marker* mk = marker_new(g, MK_SWEEP, flat(b.pos), DRAGON_BREATH_R, DRAGON_BREATH_WIND + DRAGON_FLAME_T + 4);
  if (mk) {
    mk->yaw = b.act_yaw;
    mk->len = DRAGON_BREATH_HALF;
    mk->fire_at = DRAGON_BREATH_WIND;
    mk->dmg = BREATH_DMG * diff_dmg(g);             // (the flame burns until the mark fades)
  }
  ev_sound(g, SND_DRAGON_ROAR, b.pos);
}

// The flame in the sector: whoever is in it (feet low, not thrown up, nothing in between) and was not hit by it yet takes
// its blow; whoever stays in it burns (not Zolfo).
void flame(Game& g) {
  Boss& b = g.boss;
  const Vec3 c = flat(b.pos), mouth = c + dir_yaw(b.act_yaw) * MOUTH_Z + v3(0.0f, 1.6f, 0.0f);
  const bool burn = (b.act_t - b.wind) % HOT_EVERY == HOT_EVERY - 1;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > FLAME_TOP || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > DRAGON_BREATH_R + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - b.act_yaw)) > DRAGON_BREATH_HALF + PL_R / dl) continue;
    if (dl > boss_r(g) && level_blocked(&g.L, mouth, player_chest(p))) continue;   // behind a wall or a rock
    if (!((b.hitmask >> j) & 1u)) {
      b.hitmask |= (uint8_t)(1u << j);
      hit(g, j, BREATH_DMG * diff_dmg(g), c, BREATH_KNOCK);
    } else if (burn && !pl_fireproof(p)) {
      burn_player(g, j, LAVA_DPS * (float)HOT_EVERY / 60.0f * diff_dmg(g), HOT_LAVA);
    }
  }
  if ((b.act_t & 1) == 0)
    for (int s = 0; s < 3; ++s) {
      const float a = b.act_yaw + DRAGON_BREATH_HALF * 0.75f * (float)(s - 1);
      const float d = DRAGON_BREATH_R * (0.25f + 0.17f * (float)((b.act_t / 2 + s) % 5));
      const Vec3 dir = dir_yaw(a);
      puff(g, c + dir * d + v3(0, 0.6f, 0), PK_FLAME, (s & 1) ? PC_FIRE : PC_MAGMA, dir * 3.0f + v3(0, 1.2f, 0), 1.3f, 18);
    }
}

// The hero behind it within reach of its tail (feet low, not thrown up), the nearest; -1 none. `in`: how far inside the
// sector they must be.
int tail_hero(const Game& g, float in) {
  const Boss& b = g.boss;
  const float back = d_wrap_pi(b.face + D_PI);
  int best = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > TAIL_TOP || thrown(p)) continue;
    const float dx = p.pos.x - b.pos.x, dz = p.pos.z - b.pos.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > DRAGON_TAIL_R + PL_R - in || dl < 0.3f) continue;
    if (fabsf(d_wrap_pi(yaw_of(dx, dz) - back)) > BOSS_SWEEP_HALF + PL_R / dl - in / dl) continue;
    if (dl < bd) { bd = dl; best = j; }
  }
  return best;
}

// The tail: the sector behind it marked (the gladiator's sector), then the sweep.
void begin_tail(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_TAIL);
  b.act_yaw = d_wrap_pi(b.face + D_PI);
  b.wind = DRAGON_TAIL_WIND;
  Marker* mk = marker_new(g, MK_SWEEP, flat(b.pos), DRAGON_TAIL_R, DRAGON_TAIL_WIND + DRAGON_TAIL_SWEEP + 4);
  if (mk) {
    mk->yaw = b.act_yaw;
    mk->fire_at = DRAGON_TAIL_WIND;
  }
  ev_sound(g, SND_BOSS_SWEEP_WARN, b.pos);
}

// The sweep of the tail: whoever is in its sector (feet low, not thrown up, nothing in between) is hit and swept away.
void tail_sweep(Game& g) {
  Boss& b = g.boss;
  const Vec3 c = flat(b.pos);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > TAIL_TOP || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > DRAGON_TAIL_R + PL_R) continue;
    if (dl > 0.5f && fabsf(d_wrap_pi(yaw_of(dx, dz) - b.act_yaw)) > BOSS_SWEEP_HALF + PL_R / dl) continue;
    if (level_blocked(&g.L, c + v3(0.0f, 0.8f, 0.0f), player_chest(p))) continue;
    b.hitmask |= (uint8_t)(1u << j);
    if (hurt_player(g, j, TAIL_DMG * diff_dmg(g), c, 0.0f)) toss(g, j, c, TAIL_UP);
  }
  for (int k = 0; k < 7; ++k) {                     // sparks and ash along the arc of the tail
    const float a = b.act_yaw + BOSS_SWEEP_HALF * ((float)k / 3.0f - 1.0f);
    const Vec3 d = dir_yaw(a);
    puff(g, c + d * 3.4f + v3(0, 0.3f, 0), (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_ASH, d * 2.5f + v3(0, 0.8f, 0), 1.0f, 22);
  }
  add_shake(g, 0.15f);
  ev_sound(g, SND_BOSS_SWEEP, b.pos);
  b.sq_v -= 1.5f;
}

// The heroes farther than BUBBLE_FAR; the first of them in *first (-1 none).
int far_heroes(const Game& g, int* who) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && dist2d(g.pl[j].pos, g.boss.pos) > BUBBLE_FAR) who[n++] = j;
  return n;
}

void begin_bubbles(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_BUBBLES);
  b.wind = BUBBLE_WIND;
  b.shots = BUBBLE_N[stage_of(g)];
  b.end_t = -100;
}

// A point under hero j, AIM_OFF metres off them on the side away from the most open ground around them: the middle of a
// circle marked under them is never exactly where they stand, and stepping out of it away from its middle leads into the
// open, not against a wall (the bots step out of a circle that way; from its very middle they would not know where).
Vec3 under_hero(const Game& g, int j) {
  const Vec3 p = flat(g.pl[j].pos);
  int best = 0, best_n = -1;
  for (int k = 0; k < 8; ++k) {
    const Vec3 d = dir_yaw(D_TWO_PI * (float)k / 8.0f);
    int n = 0;
    for (; n < 6; ++n) {
      const Vec3 q = p + d * (0.5f * (float)(n + 1));
      int cx, cz;
      if (!level_cell(&g.L, q.x, q.z, &cx, &cz) || !cool_cell(g, cx, cz) || !level_body_ok(&g.L, q.x, q.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) break;
    }
    if (n > best_n) {
      best_n = n;
      best = k;
    }
  }
  return p - dir_yaw(D_TWO_PI * (float)best / 8.0f) * AIM_OFF;
}

// Does a bubble lobbed from `from` to dest in T seconds (as lob throws it and land_pool_shot moves it) come down in its
// circle? Not if something tall is on its way (a tree, a rock, a wall): it would burst on it, out of its circle.
bool arc_clear(const Game& g, Vec3 from, Vec3 dest, float T) {
  T = lob_time(g, T);
  dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
  Vec3 vel = v3((dest.x - from.x) / T, (dest.y - from.y + 0.5f * grav(g) * T * T) / T, (dest.z - from.z) / T);
  Vec3 pos = from;
  for (int k = 0; k < 600; ++k) {
    vel.y -= grav(g) * DT;
    pos = pos + vel * DT;
    int cx, cz;
    float top = 0.0f;
    if (level_cell(&g.L, pos.x, pos.z, &cx, &cz)) top = fmaxf(0.0f, level_solid_top(&g.L, cx, cz));
    if (pos.y <= top) return dist2d(pos, dest) < 0.5f;
  }
  return false;
}

// A bubble of lava out of its mouth at a hero far away (in turn), or at its target if nobody is far: where they are, on
// an arc that comes down in its circle (higher, and slower, if the usual one would burst on something on its way; none
// at a hero no arc reaches).
void bubble(Game& g) {
  Boss& b = g.boss;
  static const float SLOWER[3] = { 1.0f, 1.3f, 1.6f };
  int who[MAX_PLAYERS];
  const int n = far_heroes(g, who);
  for (int k = 0; k < (n > 0 ? n : 1); ++k) {
    const int j = n > 0 ? who[(g.boss_seq + b.shots + k) % n] : (has_target(g) ? b.target : -1);
    if (j < 0) return;
    const Vec3 dest = under_hero(g, j);
    if (level_zone_at(&g.L, dest.x, dest.z) != g.zone) continue;
    face_toward(g, dest, 30.0f);
    const Vec3 from = flat(b.pos) + dir_yaw(b.face) * MOUTH_Z + v3(0.0f, MOUTH_Y, 0.0f);
    for (const float sl : SLOWER) {
      if (!arc_clear(g, from, dest, BUBBLE_T * sl)) continue;
      lob(g, SK_MAGMA, -2, from, dest, BUBBLE_T * sl, BUBBLE_DMG * diff_dmg(g), BUBBLE_R, BUBBLE_R);
      ev_sound(g, SND_LAVA_BUBBLE, from);
      b.end_t = b.act_t;
      b.sq_v -= 1.5f;
      return;
    }
  }
}

// Back into the lava (from the shore, or from the air over it). False if it is not over the lava.
bool begin_dive(Game& g) {
  Boss& b = g.boss;
  if (!lava_under(g, b.pos)) return false;
  act_begin(g, DA_DIVE);
  b.wind = DRAGON_DIVE_T;
  b.run = b.fly_h;                                  // the height it starts from (0 on the shore)
  ev_sound(g, SND_SALA_DIVE, b.pos);
  return true;
}

// The middle of the fight seen from above, where it circles: the middle of the heroes in play, FLY_SOUTH south of it,
// FLY_EDGE inside the arena at least (the middle of the arena if nobody is in play).
Vec3 fly_centre(const Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  float x = 0.0f, zz = 0.0f, n = 0.0f;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j)) {
      x += g.pl[j].pos.x;
      zz += g.pl[j].pos.z;
      n += 1.0f;
    }
  Vec3 c = n > 0.0f ? v3(x / n, 0.0f, zz / n + FLY_SOUTH) : arena_mid(g);
  const float m = FLY_EDGE + FLY_RING;
  c.x = z.wx1 - z.wx0 > 2.0f * m ? clampf(c.x, z.wx0 + m, z.wx1 - m) : 0.5f * (z.wx0 + z.wx1);
  c.z = z.wz1 - z.wz0 > 2.0f * m ? clampf(c.z, z.wz0 + m, z.wz1 - m) : 0.5f * (z.wz0 + z.wz1);
  return c;
}

// Up in the air: then (DA_SWOOP) a while round the fight and the swoop at a hero, or (DA_DIVE) to the lava nearest to it
// and down into it. False if it cannot (a dive with no lava in the arena).
bool begin_fly(Game& g, int then) {
  Boss& b = g.boss;
  Vec3 lv = b.pos;
  if (then == DA_DIVE && !lava_spot(g, b.pos, &lv)) return false;
  act_begin(g, DA_FLY);
  b.queued = then;
  b.way = then == DA_DIVE ? lv : fly_centre(g);
  b.phase = yaw_of(b.pos.x - b.way.x, b.pos.z - b.way.z);   // (round the fight: from the side where it is)
  b.amp = 1.0f;
  if (b.under && b.fly_h < BOSS_ALOFT) boss_fly(g, 0.05f);  // out of the lava: hit as on the ground until it is high
  ev_sound(g, SND_DRAGON_WINGS, b.pos);
  if (then == DA_SWOOP) {
    splash(g, b.pos, 12, 1.0f, 1.3f);
    ev_sound(g, SND_DRAGON_ROAR, b.pos);
    b.stuck_n++;
    plat_log("boss: il drago si alza in volo dal lago (fotogramma %u)", g.tick);
  }
  return true;
}

// A spot where its body fits near p (p itself, or the nearest within 3 m on rings around it); false if none.
bool landing_spot(Game& g, Vec3 p, Vec3* out) {
  if (fits(g, p.x, p.z, DRAGON_R)) { *out = v3(p.x, 0.0f, p.z); return true; }
  for (int ring = 1; ring <= 6; ++ring)
    for (int k = 0; k < 12; ++k) {
      const float a = D_TWO_PI * (float)k / 12.0f, d = 0.5f * (float)ring;
      const float x = p.x + d_cos(a) * d, z = p.z + d_sin(a) * d;
      if (fits(g, x, z, DRAGON_R)) { *out = v3(x, 0.0f, z); return true; }
    }
  return false;
}

// The swoop: the circle marked under a hero (whoever hurt it the most, or in turn; where it fits), then down on it.
bool begin_swoop(Game& g) {
  Boss& b = g.boss;
  int j = pick_hero(g);
  if (j < 0) return false;
  Vec3 spot;
  if (!landing_spot(g, under_hero(g, j), &spot)) return false;
  act_begin(g, DA_SWOOP);
  b.target = j;
  b.target_t = 0;
  b.idle_t = j;
  b.aim = spot;
  b.check = flat(b.pos);                            // where it swoops from
  b.run = b.fly_h;
  b.wind = DRAGON_SWOOP_T;
  marker_new(g, MK_LOB, spot, SWOOP_R, DRAGON_SWOOP_T + 2);   // (still on the ground in the frame it lands)
  ev_sound(g, SND_DRAGON_ROAR, b.pos);
  return true;
}

// Down at the end of the swoop: the blow in its circle, the shock wave (for who was not in the circle), dazed.
void land(Game& g) {
  Boss& b = g.boss;
  b.pos = b.aim;
  boss_fly(g, 0.0f);
  b.under = false;
  const uint8_t hit_now = ground_blow(g, b.aim, SWOOP_R, SWOOP_DMG * diff_dmg(g), SWOOP_KNOCK, 0.0f);
  Marker* w = wave_new(g, b.aim, WAVE_R, WAVE_T, WAVE_DMG * diff_dmg(g));
  if (w) w->hitmask |= hit_now;                     // (one swoop, one blow: its wave leaves alone who its circle hit)
  splash(g, b.aim, 12, DRAGON_R, 1.4f);
  burst(g, b.aim + v3(0, 0.4f, 0), 12, PC_ASH, 4.0f);
  add_shake(g, 0.45f);
  ev_sound(g, SND_BOSS_IMPACT, b.aim);
  b.sq_v -= 3.5f;
  b.cd = 0;
  act_begin(g, DA_DAZED);
  b.wind = DRAGON_DAZED_T;
  b.check_t = 0;
  plat_log("boss: il drago e' a terra, stordito (fotogramma %u)", g.tick);
}

// At 2/3 and at 1/3 of the health (after the card choice): the roar, the lava rises in the arena.
void begin_roar(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, DA_ROAR);
  b.wind = b.roar = ROAR_T;
  add_shake(g, 0.35f);
  show_msg(g, stage <= 1 ? tr("IL DRAGO SI INFURIA!") : tr("IL DRAGO È FURIOSO!"), tr("la lava sale"), 0xFF8A5C, 2, 120);
  ev_sound(g, SND_DRAGON_ROAR, b.pos);
  lava_rise(g, LAVA_RISE_T);
  b.cd += ROAR_T;                                   // (the roar does not eat its time out of the lava)
  plat_log("boss: il drago, fase %d (fotogramma %u)", stage + 1, g.tick);
}

// Is a hero still thrown up (in the air, or back on the ground for a moment)? It starts no move then: whoever lands gets
// the whole mark of its next move to get out of it.
bool anyone_thrown(const Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && thrown(g.pl[j])) return true;
  return false;
}

// The hero for a breath: the nearest within its reach (the target first if it is), not thrown up; -1 none.
int breath_hero(const Game& g) {
  const Boss& b = g.boss;
  const float reach = DRAGON_BREATH_R - 0.5f;
  if (has_target(g) && !thrown(g.pl[b.target]) && dist2d(g.pl[b.target].pos, b.pos) < reach) return b.target;
  int best = -1;
  float bd = reach;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j) || thrown(g.pl[j])) continue;
    const float d = dist2d(g.pl[j].pos, b.pos);
    if (d < bd) { bd = d; best = j; }
  }
  return best;
}

// Its moves done (or its time out nearly over): back into the lava; on the ground without lava under it (a map without
// lava) it stays out and goes on. False if it stays.
bool leave(Game& g) {
  Boss& b = g.boss;
  if (begin_dive(g)) return true;
  if (begin_fly(g, DA_DIVE)) return true;
  b.alt = 0;
  b.cd = OUT_T[stage_of(g)];
  return false;
}

// After a rest out of the lava: the tail at whoever is behind it, the breath at a hero within its reach, the bubbles at
// the heroes far away (breath and bubbles in turn when both could be); with its moves done, back into the lava.
void next_move(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g);
  if (b.alt >= ATTACKS[st] || b.cd < LEAVE_T) {
    if (leave(g)) return;
  }
  int who[MAX_PLAYERS];
  const int tail = tail_hero(g, TAIL_IN), breath = breath_hero(g), far = far_heroes(g, who);
  const bool can_breath = breath >= 0 && b.cd >= DRAGON_BREATH_WIND + DRAGON_FLAME_T / 2;
  const bool can_bubbles = far > 0 && b.cd >= BUBBLE_WIND + BUBBLE_N[st] * BUBBLE_EVERY / 2;
  if (tail >= 0 && b.cd >= DRAGON_TAIL_WIND + DRAGON_TAIL_SWEEP) {
    begin_tail(g);
  } else if (can_breath && (!can_bubbles || b.last[0] != DA_BREATH)) {
    begin_breath(g, breath);
  } else if (can_bubbles) {
    begin_bubbles(g);
  } else {
    act_begin(g, DA_REST);                          // nothing to do now: it looks again in a moment
    b.act_t = REST_T[st] - 10;
    return;
  }
  b.alt++;
}

}  // namespace

float dragon_hurt(const Game& g, float dmg) {
  const Boss& b = g.boss;
  if (b.under) return 0.0f;                         // under the lava or high in the air
  if (b.act == DA_ROAR) return dmg * ROAR_K;
  if (b.act == DA_DAZED) return dmg * DAZED_K;      // lying where it swooped down
  return dmg;
}

bool dragon_on_lane(const Game& g) { return false; }

bool dragon_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= DA_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  auto out = [&]() {                                // out of the lava where it is, for a whole stay
    b.under = false;
    boss_fly(g, 0.0f);
    b.amp = 1.0f;
    b.alt = 0;
    b.cd = OUT_T[stage_of(g)];
  };
  switch (act) {
    case DA_SWIM:
      if (!lava_under(g, b.pos)) return false;
      begin_swim(g);
      return true;
    case DA_EMERGE:
      if (!lava_under(g, b.pos)) return false;
      b.under = true;
      b.amp = 0.0f;
      begin_emerge(g);
      return true;
    case DA_BREATH:
      if (!has_target(g)) return false;
      out();
      begin_breath(g, b.target);
      return true;
    case DA_TAIL:
      out();
      begin_tail(g);
      return true;
    case DA_BUBBLES:
      out();
      begin_bubbles(g);
      return true;
    case DA_DIVE:
      out();
      return begin_dive(g);
    case DA_FLY:
      return begin_fly(g, DA_SWOOP);
    case DA_SWOOP:
      b.amp = 1.0f;
      boss_fly(g, DRAGON_FLY_H);
      return begin_swoop(g);
    case DA_ROAR:
      out();
      begin_roar(g, b.stage);
      return true;
    case DA_DAZED:
      out();
      b.aim = flat(b.pos);
      act_begin(g, DA_DAZED);
      b.wind = DRAGON_DAZED_T;
      return true;
    default:
      out();
      act_begin(g, act);
      return true;
  }
}

void dragon_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, DRAGON_R, FIT_MID);
  const Vec3 spot = boss_spot(g, DRAGON_R);
  Vec3 lv;
  b.pos = spot;
  b.amp = 1.0f;
  if (lava_spot(g, spot, &lv) && dist2d(lv, spot) < 40.0f) {   // in the lava nearest to its cell B
    b.pos = lv;
    b.under = true;
    b.amp = 0.0f;
  }
  b.target = -1;
  b.idle_t = -1;
  b.act = DA_NONE;
  b.queued = DA_NONE;
  b.last[0] = b.last[1] = DA_NONE;
  b.cd = START_WAIT;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void dragon_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: it collapses and sinks
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= AGGRO_FADE;
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.under = false;
    b.roar = 0;
    boss_fly(g, 0.0f);
    boss_sweep_away(g, PC_MAGMA);
    ev_sound(g, SND_DRAGON_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.6f, 0.5f, 2.5f, 1.6f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_ASH, vel, 1.6f, life);
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_MAGMA, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("DRAGO DI LAVA SCONFITTO!"), tr("la lava di Maat Mons si calma"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: drago di lava (fotogramma %u)", g.tick);
    return;
  }
  const int st = stage_of(g);
  if (b.act == DA_NONE) {                           // at the start: a moment still (in the lava, if there is some)
    if (--b.cd > 0) return;
    if (b.under) begin_swim(g);
    else {
      b.cd = OUT_T[st];
      act_begin(g, DA_REST);
    }
    return;
  }
  if (!b.under && b.fly_h <= 0.0f && b.act != DA_DIVE) {   // out of the lava, on the ground
    if (b.amp < 1.0f) b.amp = fminf(1.0f, b.amp + 1.0f / (float)DRAGON_RISE_T);
    if (b.check_t < 100000) b.check_t++;
    if (b.cd > 0 && b.act != DA_DAZED) b.cd--;
  }
  b.act_t++;
  switch (b.act) {
    case DA_SWIM: {
      if (!has_target(g)) {
        b.target = pick_hero(g);
        b.repath = 0;
      }
      if (b.act_t % SHORE_EVERY == 1) {             // the shore near its hero, worked out again (they move)
        Vec3 sh;
        if (has_target(g) && shore_near(g, g.pl[b.target].pos, &sh)) b.aim = sh;
        b.repath = 0;
      }
      if (st == 2 && (b.stuck_n & 1) && b.act_t >= UNDER_MIN[st] && lava_under(g, b.pos)) {   // the last phase: every other time it flies
        begin_fly(g, DA_SWOOP);
        break;
      }
      if (--b.repath <= 0 || dist2d(b.pos, b.way) < 0.1f) {
        b.repath = REPATH;
        b.way = swim_next(g, b.aim);
      }
      const float dx = b.way.x - b.pos.x, dz = b.way.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
      const float step = fminf(d, SWIM_V[st] * diff_speed(g) * DT);
      if (d > 1e-4f) {
        b.pos.x += dx / d * step;
        b.pos.z += dz / d * step;
        face_yaw_to(g, yaw_of(dx, dz), 4.0f);
      }
      b.phase = d_wrap_pi(b.phase + step * 2.0f);
      if ((b.act_t % 8) == 0 && lava_under(g, b.pos)) puff(g, b.pos + v3(0, 0.15f, 0), PK_FLAME, PC_MAGMA, v3(0, 1.0f, 0), 0.9f, 18);
      const bool there = dist2d(b.pos, b.aim) < 0.25f;
      const bool room = lava_under(g, b.pos) && body_room(g, b.pos, DRAGON_R - 0.2f);
      if ((there && b.act_t >= UNDER_MIN[st] && room) || (b.act_t >= SWIM_MAX && room) || b.act_t >= 2 * SWIM_MAX) {
        if (lava_under(g, b.pos)) begin_emerge(g);
        else b.act_t = SWIM_MAX;                    // (under a bridge: out on the lava past it)
      }
      break;
    }
    case DA_EMERGE:
      if ((b.act_t % 5) == 0) {                     // the lava boils on the circle
        const float a = (float)b.act_t * 2.4f, r = EMERGE_R * 0.8f * (float)((b.act_t / 5) % 4) / 3.0f;
        puff(g, b.aim + v3(d_cos(a) * r, 0.2f, d_sin(a) * r), PK_FLAME, PC_FIRE, v3(0, 1.4f, 0), 1.0f, 20);
      }
      if (b.act_t >= b.wind) emerge(g);
      break;
    case DA_REST: {
      pick_target_of(g);
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 2.5f + 0.5f * (float)st);
      if (b.act_t < REST_T[st] || (anyone_thrown(g) && b.cd > LEAVE_T)) break;
      // First, if it is the time, the card choice and the roar (at 2/3 and at 1/3 of the health).
      const int stage = stage_by_hp(b);
      if (stage > b.stage) {
        if (cards_enabled(g) && stage > g.boss_thirds) {
          g.boss_card_due = stage;                  // the choice at the end of this step (game.cpp), then the roar
          b.act_t = REST_T[st] - 1;
          break;
        }
        begin_roar(g, stage);
        break;
      }
      next_move(g);
      break;
    }
    case DA_BREATH:
      if (b.act_t < b.wind) {                       // it turns to the sector and swells its chest
        face_yaw_to(g, b.act_yaw, 6.0f);
        break;
      }
      if (b.act_t == b.wind) {
        b.face = b.act_yaw;
        ev_sound(g, SND_DRAGON_BREATH, b.pos);
        b.sq_v -= 2.0f;
      }
      flame(g);
      if (b.act_t >= b.wind + DRAGON_FLAME_T) act_begin(g, DA_REST);
      break;
    case DA_TAIL:
      if (b.act_t == b.wind) tail_sweep(g);
      if (b.act_t >= b.wind + DRAGON_TAIL_SWEEP + 8) {
        act_begin(g, DA_REST);
        b.act_t = REST_T[st] / 2;
      }
      break;
    case DA_BUBBLES:
      if (b.act_t < b.wind && has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act_t >= b.wind && b.shots > 0 && (b.act_t - b.wind) % BUBBLE_EVERY == 0) {
        bubble(g);
        b.shots--;
      }
      if (b.shots <= 0 && b.act_t >= b.end_t + BUBBLE_REST) act_begin(g, DA_REST);
      break;
    case DA_DIVE: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      if (b.run > 0.0f) boss_fly(g, b.run * (1.0f - f));     // from the air: down into the lava
      b.amp = 1.0f - f;
      if (b.act_t < b.wind) break;
      splash(g, b.pos, 10, 1.0f, 1.2f);
      begin_swim(g);
      break;
    }
    case DA_ROAR:
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 1.5f);
      if (b.act_t >= b.wind) {
        act_begin(g, DA_REST);
        b.act_t = REST_T[st] / 2;
      }
      break;
    case DA_FLY: {
      boss_fly(g, fminf(DRAGON_FLY_H, b.fly_h + CLIMB_V * DT));
      if (b.queued == DA_SWOOP) {                   // round the middle of the fight
        const Vec3 c = fly_centre(g);
        b.phase = d_wrap_pi(b.phase + FLY_V / FLY_RING * DT);
        b.way = c + dir_yaw(b.phase) * FLY_RING;
      }
      const float dx = b.way.x - b.pos.x, dz = b.way.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d > 1e-3f) {
        const float step = fminf(d, FLY_V * 1.3f * DT);
        b.pos.x += dx / d * step;
        b.pos.z += dz / d * step;
        face_toward(g, b.way, 4.0f);
      }
      if ((b.act_t % 40) == 0) ev_sound(g, SND_DRAGON_WINGS, b.pos);
      if (b.queued == DA_DIVE) {
        if (d < 0.2f && !begin_dive(g)) {           // (the lava went away under it: the nearest again)
          if (!begin_fly(g, DA_DIVE)) {
            boss_fly(g, 0.0f);
            b.under = false;
            b.cd = OUT_T[st];
            act_begin(g, DA_REST);
          }
        }
        break;
      }
      if (b.fly_h < DRAGON_FLY_H) break;
      if (b.act_t >= FLY_T && begin_swoop(g)) break;
      if (b.act_t >= FLY_MAX && !begin_fly(g, DA_DIVE)) {   // nobody to swoop at, and no lava: it comes down where it is
        boss_fly(g, 0.0f);
        b.under = false;
        b.cd = OUT_T[st];
        act_begin(g, DA_REST);
      }
      break;
    }
    case DA_SWOOP: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f), glide = f * f * (3.0f - 2.0f * f);
      const float down = f < 0.5f ? 0.0f : (f - 0.5f) / 0.5f;
      b.pos.x = b.check.x + (b.aim.x - b.check.x) * glide;
      b.pos.z = b.check.z + (b.aim.z - b.check.z) * glide;
      boss_fly(g, b.run * (1.0f - down * down));
      face_toward(g, b.aim, 6.0f);
      if (b.act_t >= b.wind) land(g);
      break;
    }
    case DA_DAZED:
      if (b.act_t < b.wind) break;
      b.alt = ATTACKS[st];
      if (!begin_dive(g) && !begin_fly(g, DA_DIVE)) {   // (no lava in the arena: it gets up and goes on)
        b.cd = OUT_T[st];
        act_begin(g, DA_REST);
      }
      break;
    default:
      act_begin(g, DA_REST);
      break;
  }
}

}  // namespace venere

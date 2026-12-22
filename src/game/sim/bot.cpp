// Bots, only for tests (PUPAZZI_BOT=n): they play on their own with the real controls
// (left stick, aim with the right stick, R1, L1, L2, R2, A) to check rules, performance and
// determinism with nobody at the buttons. They decide only from the game state (never with
// g.rng), so the game stays identical on every processor. When down or out of lives they do
// nothing; when the zone or the map restarts they start again from where they are placed.
// Against the gladiator (0.5.1) they get out of the sweep sector and of the charge lane, and
// otherwise they circle around him at 5 to 8 m, shooting.
#include "game/sim/game_int.h"
#include "game/sim/monsters_int.h"   // (0.10) mon::crates_whole: the field of the shade with the crates standing
#include <string.h>

namespace {



// Cards: each one presses A on the banner to see their cards (since 0.5.4), waits a bit (30-60
// frames, different per player), sometimes moves the cursor and confirms with A. The choices come
// from a mix of the game's numbers: g.rng is not touched.
void bot_cards(Game& g, int i, Pad& pad) {
  Bot& b = g.session.bot[i];
  const CardOffer& o = g.offer[i];
  if (!o.on || o.done || o.n <= 0) return;
  if (b.card_seq != g.cards_seq) {
    uint32_t h = g.tick * 2654435761u ^ (uint32_t)(i + 1) * 40503u ^ g.cards_seq * 2246822519u ^ (uint32_t)g.map_idx * 97u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    b.card_seq = g.cards_seq;
    b.card_t = 0;
    b.card_want = (int)(h % (uint32_t)o.n);
    b.card_wait = 30 + (int)((h >> 8) % 31u);
  }
  b.card_t++;
  if (!o.shown) {                       // the banner: A (pressed on alternate frames, anew each time)
    if (b.card_t >= 20 + (b.card_wait - 30) / 2 && (b.card_t & 1)) pad.btn = (uint16_t)(1u << PAD_A);
    return;
  }
  if (o.sel != b.card_want) {
    if (b.card_t % 8 == 0) pad.btn = (uint16_t)(1u << (b.card_want > o.sel ? PAD_DOWN : PAD_UP));
    return;
  }
  if (b.card_t >= b.card_wait && (b.card_t & 1)) pad.btn = (uint16_t)(1u << PAD_A);
}

// What a bot aims at: a monster, a mini-boss, the boss, a target of the task "abbatti". Of the
// monsters the bots know what their rows in MONS say (0.7), not which kind they are.
enum { BOT_MONSTER = 0, BOT_ELITE, BOT_BOSS, BOT_TARGET };

// Target: the nearest monster (or the boss), with the distance. rad: how much bigger than its kind
// it is (0.6: the mini-bosses; 0 for the others). keep: under this distance the bots back off from
// it (MonDef::bot_keep; 0: only at the distance that suits their weapon). (0.7) Not those under the
// ground (Monster::under, Boss::under): nothing reaches them.
bool nearest_target(Game& g, const Player& p, Vec3* where, float* dist, int* what, float* rad, float* keep) {
  float bd = 1e30f;
  bool found = false;
  *rad = 0.0f;
  *keep = 0.0f;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.flee > 0 || m.under) continue;
    const float d = dist2d(m.pos, p.pos);
    if (d < bd) {
      bd = d;
      *where = monster_center(m);
      *what = m.elite ? BOT_ELITE : BOT_MONSTER;
      *rad = m.elite ? monster_r(m) : 0.0f;
      *keep = m.elite ? 0.0f : MONS[m.type].bot_keep;
      found = true;
    }
  }
  if (g.boss.alive && !g.boss.under) {
    const float d = dist2d(g.boss.pos, p.pos) - boss_r(g);
    if (d < bd) { bd = d; *where = g.boss.pos + v3(0, 1.5f, 0); *what = BOT_BOSS; *keep = 0.0f; found = true; }
  }
  *dist = bd;
  return found;
}

// (0.7) Is the front of a shock wave that has not hit hero i yet coming under them within the next
// WAVE_LEAD frames (seen with the bots' delay, like the other marks)?
const int WAVE_LEAD = 9;
bool wave_coming(Game& g, const Player& p, int i) {
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_WAVE || m.t < g.session.bot_lag || ((m.hitmask >> i) & 1u)) continue;
    const float front = wave_front(m), speed = m.r / (float)(m.life > 0 ? m.life : 1), d = dist2d(p.pos, m.pos);
    if (d + PL_R < front || d - PL_R > m.r) continue;              // already passed, or it ends before them
    if (d - PL_R - front <= speed * (float)WAVE_LEAD) return true;
  }
  return false;
}

int monsters_near(Game& g, Vec3 p, float r) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].rise == 0 && g.mo[k].flee == 0 && !g.mo[k].under && dist2d(g.mo[k].pos, p) < r)
      n += g.mo[k].elite ? 3 : MONS[g.mo[k].type].threat;      // a big one counts for two (MonDef::threat)
  if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p) < r + boss_r(g)) n += 3;
  return n;
}

bool nearest_item(Game& g, const Player& p, int kind, float maxd, Vec3* out) {
  float bd = maxd;
  bool found = false;
  // (0.6) Only what is in the zone they stand in: something close but beyond the wall, in the next
  // zone, kept them going back and forth under the wall.
  const int zone = level_zone_at(&g.L, p.pos.x, p.pos.z);
  for (int it = 0; it < g.L.nitems; ++it) {
    if (!g.item_on[it] || g.L.items[it].kind != kind || g.L.items[it].zone != zone) continue;
    // Crate power-ups: CARICA only if the special isn't ready yet (the others don't take it).
    if (kind == IT_POWER && g.item_pw[it] == PW_CHARGE && p.charge >= pl_special_cost(p)) continue;
    const MapItem& mi = g.L.items[it];
    Vec3 c = cell_center(&g.L, mi.cx, mi.cz);
    c.y = mi.y;
    const float d = dist2d(c, p.pos);
    if (d < bd) { bd = d; *out = c; found = true; }
  }
  return found;
}

// Zone just cleared with the explorer still in the capsule: go and rescue him (for at most
// 20 seconds, then move on), so the tests also cover the capsule and the stars. goal: the nearest
// free cell next to the capsule; capsule: the center of the capsule.
bool capsule_goal(Game& g, const Player& p, Bot& b, Vec3* goal, Vec3* capsule) {
  if (g.phase != PH_CLEAR || g.L.capsule_dyn < 0 || g.explorer_free) { b.cage_t = 0; return false; }
  const DynCell& dc = g.L.dyn[g.L.capsule_dyn];
  if (dc.hp <= 0.0f || dc.zone != g.zone || ++b.cage_t > 1200) return false;
  *capsule = cell_center(&g.L, dc.cx, dc.cz);
  static const int D[4][2] = { { 0, 1 }, { 1, 0 }, { -1, 0 }, { 0, -1 } };
  float bd = 1e30f;
  bool ok = false;
  for (int k = 0; k < 4; ++k) {
    const int x = dc.cx + D[k][0], z = dc.cz + D[k][1];
    if (x < 0 || z < 0 || x >= g.L.W || z >= g.L.H || g.L.zone[z][x] != g.zone) continue;
    if (level_walk_top(&g.L, x, z) > PL_STEP) continue;
    const Vec3 c = cell_center(&g.L, x, z);
    const float d = dist2d(c, p.pos);
    if (d < bd) { bd = d; *goal = c; ok = true; }
  }
  return ok;
}

// (0.6) Task "abbatti": the nearest standing target of the zone, with its cell.
bool nearest_task_target(Game& g, const Player& p, Vec3* where, float* dist, int* cx, int* cz) {
  const ZoneDef& zd = g.L.zones[g.zone];
  float bd = 1e30f;
  bool found = false;
  for (int k = 0; k < zd.ntargets; ++k) {
    const DynCell& dc = g.L.dyn[zd.target[k]];
    if (dc.hp <= 0.0f) continue;
    const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
    const float d = dist2d(c, p.pos);
    if (d < bd) { bd = d; *where = v3(c.x, 1.0f, c.z); *cx = dc.cx; *cz = dc.cz; found = true; }
  }
  *dist = bd;
  return found;
}

// Is that cell the first thing a straight shot from the player's chest meets on its way there?
bool sees_cell(Game& g, const Player& p, int cx, int cz) {
  const Vec3 c = cell_center(&g.L, cx, cz);
  float t;
  int hx, hz;
  return level_trace(&g.L, player_chest(p), v3(c.x, 1.0f, c.z), &t, &hx, &hz) && hx == cx && hz == cz;
}

// (0.9) Venus: what this bot keeps off (BODY_HOT for walk_clear): the lava, the acid and the crust, but not Zolfo,
// whom they do not burn.
int hot_avoid(const Game& g, const Player& p) { return g.L.hot_cells > 0 && !pl_fireproof(p) ? BODY_HOT : 0; }

// (0.9) The pools on the ground in this step (of lava, of acid, the clouds of sulfur), as far as each burns now: scratch
// of bot_one (pools_scan), read by hot_cell_at.
struct PoolSpot { float x, z, r; };
PoolSpot g_pools[MAX_POOLS];
int g_npools;

void pools_scan(const Game& g) {
  g_npools = 0;
  for (int i = 0; i < MAX_MARKERS && g_npools < MAX_POOLS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_POOL || m.pool >= POOL_ICE) continue;      // (0.13, 0.14: ice, ink and clear water hurt nobody)
    const PoolSpot s = { m.pos.x, m.pos.z, m.r * pool_fade(m) };
    g_pools[g_npools++] = s;
  }
}

// (0.9) Is (x, z) in a pool?
bool pool_at(float x, float z) {
  for (int k = 0; k < g_npools; ++k) {
    const float dx = x - g_pools[k].x, dz = z - g_pools[k].z;
    if (dx * dx + dz * dz < g_pools[k].r * g_pools[k].r) return true;
  }
  return false;
}

// (0.9) Is the ground at (x, z) one the bot keeps off? The lava and the acid always, the crust from the announcement
// of the lava that rises until it has cooled down (then it is floor again) (cell_burns), the pools.
bool cell_burns(const Game& g, float x, float z) {
  const int c = level_type_at(&g.L, x, z);
  return c == C_LAVA || c == C_ACID || (c == C_CRUST && g.flood != FLOOD_NONE);
}
bool hot_cell_at(const Game& g, float x, float z) { return cell_burns(g, x, z) || pool_at(x, z); }
// ...the cells on the straight way from a to b (its middle line, every 20 cm; not the pools)?
bool burns_between(const Game& g, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z;
  const int n = (int)(sqrtf(dx * dx + dz * dz) / 0.2f) + 1;
  for (int k = 1; k <= n; ++k) {
    const float t = (float)k / (float)n;
    if (cell_burns(g, a.x + dx * t, a.z + dz * t)) return true;
  }
  return false;
}
// ...anywhere under a hero standing at (x, z) (their radius).
bool hot_under(const Game& g, float x, float z) {
  return hot_cell_at(g, x, z) || hot_cell_at(g, x + PL_R, z) || hot_cell_at(g, x - PL_R, z) || hot_cell_at(g, x, z + PL_R) ||
         hot_cell_at(g, x, z - PL_R);
}
// ...a pool anywhere under them.
bool pool_under(float x, float z) {
  return pool_at(x, z) || pool_at(x + PL_R, z) || pool_at(x - PL_R, z) || pool_at(x, z + PL_R) || pool_at(x, z - PL_R);
}
// ...on the way of a jump towards (mx, mz) (unit length), straight on or 45 degrees to a side, within 3 m: where it
// would come down (stuck at the edge of a lake, a jump took it into the lava).
bool hot_ahead(const Game& g, const Player& p, float mx, float mz) {
  const float dirs[3][2] = { { mx, mz }, { mx - mz, mz + mx }, { mx + mz, mz - mx } };
  for (int t = 0; t < 3; ++t) {
    const float dl = sqrtf(dirs[t][0] * dirs[t][0] + dirs[t][1] * dirs[t][1]);
    for (int s = 1; s <= 3; ++s)
      if (hot_under(g, p.pos.x + dirs[t][0] / dl * (float)s, p.pos.z + dirs[t][1] / dl * (float)s)) return true;
  }
  return false;
}

// Can a 1.6 m step be taken in that direction (no walls, rocks, tall crates; (0.9) no lava or acid, no crust while
// the lava rises, for whom they burn)?
bool step_ok(Game& g, const Player& p, float dx, float dz) {
  if (!walk_clear(g, p.pos, v3(p.pos.x + dx * 1.6f, 0.0f, p.pos.z + dz * 1.6f), PL_R, false)) return false;
  if (!hot_avoid(g, p)) return true;
  for (int s = 1; s <= 4; ++s)
    if (hot_under(g, p.pos.x + dx * 0.4f * (float)s, p.pos.z + dz * 0.4f * (float)s)) return false;
  return true;
}

// (0.9) Venus: a goal on the ground that burns (the middle of an arena that is a lake of lava...) moved to the nearest
// cell of the zone the bot can stand on (within 6 cells; it stays where it is if there is none).
void cool_goal(const Game& g, Vec3* goal) {
  if (!hot_under(g, goal->x, goal->z)) return;
  int gx, gz;
  if (!level_cell(&g.L, goal->x, goal->z, &gx, &gz)) return;
  float bd = 1e30f;
  Vec3 best = *goal;
  for (int cz = gz - 6; cz <= gz + 6; ++cz)
    for (int cx = gx - 6; cx <= gx + 6; ++cx) {
      if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      if (hot_under(g, c.x, c.z) || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      const float d = dist2d(c, *goal);
      if (d < bd) {
        bd = d;
        best = c;
      }
    }
  *goal = best;
}

// (0.9) Venus: the way off the ground that burns (or a pool) for a bot standing on it: towards the centre of the
// nearest cell it keeps off nothing in, within 4 cells, that it reaches in a straight line (not through a wall, a rock
// or a hole: against them it would stay where it burns); from a pool or the edge, with the feet on ground that does not
// burn, first a way not across the lava or the acid (from a pool by a wall it took the way across a river of lava),
// then any; false if there is none.
bool hot_way_out(Game& g, const Player& p, float* ox, float* oz) {
  int cx0, cz0;
  if (!level_cell(&g.L, p.pos.x, p.pos.z, &cx0, &cz0)) return false;
  for (int pass = cell_burns(g, p.pos.x, p.pos.z) ? 1 : 0; pass < 2; ++pass) {
    float bd = 1e30f;
    bool found = false;
    for (int cz = cz0 - 4; cz <= cz0 + 4; ++cz)
      for (int cx = cx0 - 4; cx <= cx0 + 4; ++cx) {
        if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) continue;
        const Vec3 c = cell_center(&g.L, cx, cz);
        const float d = dist2d(c, p.pos);
        if (d >= bd || hot_under(g, c.x, c.z) || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        if (!walk_clear(g, p.pos, c, PL_R * 0.9f, false) || (pass == 0 && burns_between(g, p.pos, c))) continue;
        bd = d;
        *ox = c.x - p.pos.x;
        *oz = c.z - p.pos.z;
        found = true;
      }
    if (found) return true;
  }
  return false;
}

// Gladiator: inside the sweep sector or the charge lane while they are being prepared (or while he
// runs)? In (ox, oz) the shortest way out: from the sector backwards or by the nearest side, from
// the lane sideways; if there is an obstacle on that side, the other one.
bool boss_escape(Game& g, const Player& p, int i, float* ox, float* oz) {
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || (m.kind != MK_SWEEP && m.kind != MK_LANE) || m.t < g.session.bot_lag) continue;
    const float vx = p.pos.x - m.pos.x, vz = p.pos.z - m.pos.z;
    float ax, az, bx, bz;                      // the best way and the other one
    if (m.kind == MK_SWEEP) {
      if (m.t > m.fire_at && !(m.dmg > 0.0f && m.t < m.life - 4)) continue;   // (0.9) a flame: until it is out
      const float d = sqrtf(vx * vx + vz * vz), half = marker_sweep_half(m) + 0.3f;   // (0.6) the general's swing is wider
      const float off = d > 0.3f ? d_wrap_pi(yaw_of(vx, vz) - m.yaw) : 0.0f;
      if (d > m.r + PL_R + 0.6f || fabsf(off) > half) continue;
      const float ux = d > 0.3f ? vx / d : d_sin(m.yaw), uz = d > 0.3f ? vz / d : d_cos(m.yaw);
      const float s = off >= 0.0f ? 1.0f : -1.0f;
      const float tx = uz * s, tz = -ux * s;   // sideways, toward the nearest edge of the sector
      const float out_r = m.r + PL_R + 0.6f - d, out_s = d * d_sin(fminf(half - fabsf(off), D_HALF_PI));
      if (out_r <= out_s) { ax = ux; az = uz; bx = tx; bz = tz; }
      else { ax = tx + ux * 0.3f; az = tz + uz * 0.3f; bx = ux; bz = uz; }
    } else {
      const float dx = d_sin(m.yaw), dz = d_cos(m.yaw);
      const float along = vx * dx + vz * dz, lat = vx * dz - vz * dx;
      if (along < -1.5f || along > m.len + 1.2f || fabsf(lat) > m.r + PL_R + 0.7f) continue;
      // Already run past: behind him there is no more risk.
      if (boss_on_lane(g) && (g.boss.pos.x - m.pos.x) * dx + (g.boss.pos.z - m.pos.z) * dz > along + 1.8f) continue;
      const int eb = miniboss_find(g);         // (0.6) the same with a mini-boss that charges or dives
      if (eb >= 0 && g.mo[eb].el_run > 0.0f && (g.mo[eb].pos.x - m.pos.x) * dx + (g.mo[eb].pos.z - m.pos.z) * dz > along + 1.8f) continue;
      const float s = lat > 0.05f ? 1.0f : (lat < -0.05f ? -1.0f : ((i & 1) ? 1.0f : -1.0f));
      ax = dz * s; az = -dx * s;
      bx = -ax; bz = -az;
    }
    if (!step_ok(g, p, ax, az) && step_ok(g, p, bx, bz)) { ax = bx; az = bz; }
    *ox = ax;
    *oz = az;
    return true;
  }
  return false;
}

// Gladiator nearby: circle around him at the right distance to hit him (5 to 8 m from the center).
// The direction of the circling is chosen from the free space ahead and from how much it leads
// toward the center of the arena (in the corners you stay trapped and he comes with the sweep); if
// there is a wall behind, don't move away: slide sideways around him.
void boss_orbit(Game& g, const Player& p, Bot& b, int i, float range, float* mx, float* mz) {
  const Boss& bs = g.boss;
  const float dx = p.pos.x - bs.pos.x, dz = p.pos.z - bs.pos.z, d = fmaxf(sqrtf(dx * dx + dz * dz), 1e-3f);
  const float ux = dx / d, uz = dz / d;
  // (0.12) Uncovered (the Guardian of the Rings, its ring broken): in close, every blow counts.
  const float keep = bs.exposed ? 4.6f : clampf(range + boss_r(g) + 0.4f - 1.0f, 5.0f, 8.0f);
  float rad = clampf((keep - d) * 0.7f, -1.0f, 1.0f);
  if (rad > 0.0f && !step_ok(g, p, ux, uz)) rad = 0.0f;
  const ZoneDef& z = g.L.zones[g.zone];
  float ex = 0.5f * (z.wx0 + z.wx1) - p.pos.x, ez = 0.5f * (z.wz0 + z.wz1) - p.pos.z;
  const float el = sqrtf(ex * ex + ez * ez);
  if (el > 1e-3f) {
    ex /= el;
    ez /= el;
  }
  if (b.orbit == 0.0f) b.orbit = (i & 1) ? 1.0f : -1.0f;
  if (b.orbit_t > 0) b.orbit_t--;
  float best = -1e30f, pick = b.orbit;
  for (int s = -1; s <= 1; s += 2) {
    const float sx = ux * rad - uz * (float)s * 0.9f, sz = uz * rad + ux * (float)s * 0.9f, sl = sqrtf(sx * sx + sz * sz);
    const float nx = sx / sl, nz = sz / sl;
    float score = (nx * ex + nz * ez) * 0.8f * fminf(el / 8.0f, 1.5f);
    if (step_ok(g, p, nx, nz)) score += 2.0f;
    if (walk_clear(g, p.pos, v3(p.pos.x + nx * 3.2f, 0.0f, p.pos.z + nz * 3.2f), PL_R, false)) score += 1.0f;
    if ((float)s == b.orbit) score += 0.6f;      // without switching at every step
    if (score > best) {
      best = score;
      pick = (float)s;
    }
  }
  if (pick != b.orbit && b.orbit_t == 0) {
    b.orbit = pick;
    b.orbit_t = 45;
  }
  *mx = ux * rad - uz * b.orbit * 0.9f;
  *mz = uz * rad + ux * b.orbit * 0.9f;
  if (el > 8.0f) {                              // far from the center: a bit toward the center
    const float k = fminf((el - 8.0f) * 0.15f, 0.6f);
    *mx += ex * k;
    *mz += ez * k;
  }
}

// (0.8) In a storm's wind (wx, wz m/s, see storm_push): the stick (mx, mz, length 1 or 0) is turned so that
// stick * speed + wind goes the way the bot wants, at full speed; standing still, it leans into the wind as
// much as it takes to stay. First, a ravine within 1.8 m pushes it away (the wind would take it there).
void wind_lean(Game& g, const Player& p, float wx, float wz, float* mx, float* mz) {
  const float R = 1.8f;
  float ax = 0.0f, az = 0.0f;
  int cx0, cz0;
  if (level_cell(&g.L, p.pos.x, p.pos.z, &cx0, &cz0))
    for (int cz = cz0 - 2; cz <= cz0 + 2; ++cz)
      for (int cx = cx0 - 2; cx <= cx0 + 2; ++cx) {
        if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.cell[cz][cx] != C_PIT) continue;
        const Vec3 c = cell_center(&g.L, cx, cz);
        const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, d = sqrtf(dx * dx + dz * dz);
        if (d >= R + 0.5f || d < 1e-3f) continue;
        const float k = (R + 0.5f - d) / R;
        ax += dx / d * k;
        az += dz / d * k;
      }
  float ux = *mx + ax, uz = *mz + az;
  float ul = sqrtf(ux * ux + uz * uz);
  float run = pl_speed(p);
  if (p.grounded && web_at(g, p.pos)) run *= 0.5f;    // in a cobweb, as player_update
  if (run < 1e-3f) return;
  if (ul < 1e-3f) {                                   // standing still: just against the wind
    *mx = -wx / run;
    *mz = -wz / run;
    return;
  }
  ux /= ul;
  uz /= ul;
  // stick = (u * a - w) / run with |stick| = 1: a = u.w + sqrt((u.w)^2 - |w|^2 + run^2)
  const float uw = ux * wx + uz * wz, ww = wx * wx + wz * wz;
  const float a = uw + sqrtf(fmaxf(0.0f, uw * uw - ww + run * run));
  float sx = (ux * a - wx) / run, sz = (uz * a - wz) / run;
  const float sl = sqrtf(sx * sx + sz * sz);
  if (sl > 1.0f) { sx /= sl; sz /= sl; }
  *mx = sx;
  *mz = sz;
}

// The controls of bot i in this frame.
// (0.10) Mercury: the way into the shade of the sun of the current zone (GameSession::sun_field: a field towards every
// cell of the zone in the shade, built again for another map or zone, another shade, other crates and coils standing:
// not only when the sun comes from another side, as up to the review: with the coils of Le Rupi down and the sun again from
// the same side, the bots went on to the shade of the coils, in the sun).
Vec3 g_shade_goals[LV_MAX_W * LV_MAX_H];   // (scratch of sun_field_update: no state of the game)

void sun_field_update(Game& g) {
  GameSession& S = g.session;
  const int crates = mon::crates_whole(g);
  if (S.sun_field_ok && S.sun_field_zone == g.zone && S.sun_field_at == S.level_serial && S.sun_field_crates == crates &&
      memcmp(S.sun_field_shade, g.sun_shade, sizeof(g.sun_shade)) == 0)
    return;
  int n = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (g.L.zone[cz][cx] != g.zone || !((g.sun_shade[cz][cx >> 3] >> (cx & 7)) & 1u)) continue;
      if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      g_shade_goals[n++] = cell_center(&g.L, cx, cz);
    }
  flow_build(g, S.sun_field, g_shade_goals, n, g.zone, g.L.hot_cells > 0 ? FLOW_HOT_AVOID : FLOW_HOT_FREE, true);
  S.sun_field_ok = n > 0;
  S.sun_field_zone = g.zone;
  S.sun_field_at = S.level_serial;
  S.sun_field_crates = crates;
  memcpy(S.sun_field_shade, g.sun_shade, sizeof(g.sun_shade));
}

// (0.11) Jupiter: the way into the lee of the gust that is coming, in the current zone (GameSession::gust_field: a field towards
// every cell of the zone in the lee one stands on, with the updrafts as shortcuts), built again for another map or zone,
// another lee (each gust works out its own when it is announced), other crates and targets standing (as the shade of the sun).
void gust_field_update(Game& g) {
  GameSession& S = g.session;
  const int crates = mon::crates_whole(g);
  if (S.gust_field_ok && S.gust_field_zone == g.zone && S.gust_field_at == S.level_serial && S.gust_field_crates == crates &&
      memcmp(S.gust_field_lee, g.gust_lee, sizeof(g.gust_lee)) == 0)
    return;
  int n = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (g.L.zone[cz][cx] != g.zone || !((g.gust_lee[cz][cx >> 3] >> (cx & 7)) & 1u) || g.L.draft_at[cz][cx]) continue;
      if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      g_shade_goals[n++] = cell_center(&g.L, cx, cz);
    }
  flow_build(g, S.gust_field, g_shade_goals, n, g.zone, g.L.hot_cells > 0 ? FLOW_HOT_AVOID : FLOW_HOT_FREE, true);
  S.gust_field_ok = n > 0;
  S.gust_field_zone = g.zone;
  S.gust_field_at = S.level_serial;
  S.gust_field_crates = crates;
  memcpy(S.gust_field_lee, g.gust_lee, sizeof(g.gust_lee));
}

// (0.11) Jupiter: the updraft the step from p towards (mx, mz) (length 1) enters within `ahead` metres (its centre: what takes
// them), -1 none.
int draft_ahead(const Game& g, Vec3 p, float mx, float mz, float ahead) {
  for (float s = 0.15f; s <= ahead + 1e-3f; s += 0.15f) {
    const int k = level_draft_at(&g.L, p.x + mx * s, p.z + mz * s);
    if (k >= 0) return k;
  }
  return -1;
}

// (0.11) ...an updraft on the straight way from a to b (every 25 cm)?
bool drafts_between(const Game& g, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z;
  const int n = (int)(sqrtf(dx * dx + dz * dz) / 0.25f) + 1;
  for (int k = 1; k <= n; ++k) {
    const float t = (float)k / (float)n;
    if (level_draft_at(&g.L, a.x + dx * t, a.z + dz * t) >= 0) return true;
  }
  return false;
}

// (0.11) A goal on an updraft (the middle of a zone...) moved to the nearest cell of the zone the bot can stand on that is not
// one (within 4 cells; it stays where it is if there is none): going there it would be carried away again and again.
void draft_goal(const Game& g, Vec3* goal) {
  int gx, gz;
  if (!level_cell(&g.L, goal->x, goal->z, &gx, &gz) || !g.L.draft_at[gz][gx]) return;
  float bd = 1e30f;
  Vec3 best = *goal;
  for (int cz = gz - 4; cz <= gz + 4; ++cz)
    for (int cx = gx - 4; cx <= gx + 4; ++cx) {
      if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone || g.L.draft_at[cz][cx]) continue;
      if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      const float d = dist2d(c, *goal);
      if (d < bd) {
        bd = d;
        best = c;
      }
    }
  *goal = best;
}

// (0.10) Lesto: how many monsters stand in the lane of his dash towards yaw (as far as it really goes, dash_target: a wall,
// a hole, the end of the zone stop it; as wide as a body). A dash shorter than DASH_MIN does not start, so then none: the
// bot does not press the special in vain. A boss landed (on the ground: Boss::fly_h 0) that the dash can hit (not
// Boss::under) counts as two if his body goes through it (update_dash hits it within its radius and his): alone against
// the winged messenger he never dashed at it, and he was the slowest of the heroes. Only Lesto asks (bot_one): the other
// heroes and the planets without him do not change.
int dash_row(Game& g, int i, float yaw) {
  const Player& p = g.pl[i];
  const Vec3 d = dir_yaw(yaw);
  const float len = dist2d(dash_target(g, i, yaw), p.pos);
  if (len < DASH_MIN) return 0;
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.flee > 0 || m.under) continue;
    const float vx = m.pos.x - p.pos.x, vz = m.pos.z - p.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    n += along > 0.3f && along < len && fabsf(across) < PL_R + monster_r(m);
  }
  const Boss& b = g.boss;
  if (b.alive && !b.under && b.fly_h <= 0.0f) {
    const float vx = b.pos.x - p.pos.x, vz = b.pos.z - p.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    const float past = along > len ? along - len : 0.0f, reach = boss_r(g) + PL_R - 0.1f;   // (from the end of the dash, if it stops short)
    if (along > 0.3f && past * past + across * across < reach * reach) n += 2;
  }
  return n;
}

// (0.11) Nembo: how many monsters (risen, not under the ground or the clouds) stand in the circle of his rain, if it fell on
// the target t (a little narrower than it: its edge is a near miss).
int rain_count(const Game& g, const Player& p, Vec3 t) {
  const float r = pl_sp_w(p) - 0.3f;
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    n += m.alive && m.rise == 0 && !m.under && m.flee == 0 && dist2d(m.pos, t) < r;
  }
  return n;
}

// (0.12) Anello: how many monsters stand within his rings, or half a metre from them.
int orbit_count(const Game& g, const Player& p) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    n += m.alive && m.rise == 0 && !m.under && m.flee == 0 && dist2d(m.pos, p.pos) < ORBIT_R + 0.5f + monster_r(m);
  }
  return n;
}

void bot_one(Game& g, int i, Pad& pad) {
  {
    memset(&pad, 0, sizeof(pad));
    Bot& b = g.session.bot[i];
    if (g.screen != SC_PLAY) {
      // Menu: A every now and then (forward from the statistics, ready in the character choice).
      if (g.screen == SC_LOBBY && net_view(g).mode == NV_HOST) return;    // (0.15) the game starts when they are as many as PUPAZZI_RETE says
      if (++b.menu_t >= 40) {
        b.menu_t = 0;
        pad.btn = 1u << PAD_A;
      }
      return;
    }
    if (g.cards_open) {               // card choice: the game is frozen
      bot_cards(g, i, pad);
      return;
    }
    const Player& p = g.pl[i];
    if (!p.active) {
      if (g.tick > 30u + 20u * (unsigned)i) pad.btn = (g.tick & 8u) ? (uint16_t)(1u << PAD_A) : 0;   // joins the game
      return;
    }
    if (!p.alive || g.paused || p.leap_n > 0) return;
    if (p.iced > 0 || p.held > 0) {   // (0.13) closed in the ice, (0.14) held by a tentacle: the jump over and over, about six times a second
      if ((g.tick / 5u) & 1u) pad.btn = 1u << PAD_R2;
      return;
    }
    pools_scan(g);                    // (0.9) the pools of this step, for hot_under
    const CharDef& cd = CHARS[p.ch];

    Vec3 tp = p.pos, it;
    float td = 1e30f, trad = 0.0f, tkeep = 0.0f;
    int ttype = BOT_MONSTER;
    bool have = nearest_target(g, p, &tp, &td, &ttype, &trad, &tkeep);
    bool have_goal = false, jumpy = false, fire = false, to_capsule = false;
    Vec3 goal = p.pos, capsule = p.pos;
    float mx = 0.0f, mz = 0.0f;
    const float range = pl_range(p), cost = pl_special_cost(p);   // with the cards (LUNGA GITTATA, SUPER CARICA)
    const float want = range * 0.75f;
    // (0.6) Zone tasks. "abbatti": with no monster close, the nearest standing target is what to
    // shoot at. "scorta": the cart moves only with a hero next to it.
    const int task = task_of(g);
    bool at_target = false, target_seen = false;
    int tcx = 0, tcz = 0;
    if (task == TASK_ABBATTI && (!have || td > 5.5f)) {
      Vec3 kp = p.pos;
      float kd = 1e30f;
      if (nearest_task_target(g, p, &kp, &kd, &tcx, &tcz)) {
        at_target = have = true;
        tp = kp;
        td = kd;
        ttype = BOT_TARGET;
        trad = 0.5f;
        tkeep = 0.0f;
        target_seen = sees_cell(g, p, tcx, tcz);
      }
    }
    Vec3 cart = p.pos;
    float dcart = 0.0f;
    if (task == TASK_SCORTA) {
      Vec3 cdir;
      cart = task_cart_pos(g, g.zone, &cdir);
      dcart = dist2d(cart, p.pos);
      // next to it, each one on their side of the track
      cart = cart + v3(cdir.z, 0.0f, -cdir.x) * ((i & 1) ? 1.15f : -1.15f) + cdir * ((i & 2) ? 0.6f : -0.2f);
    }
    // Talisman to heal; if they don't get it within 10 seconds (one on a platform, from a narrow
    // side) they leave it alone for 15 seconds.
    if (b.heal_off > 0) b.heal_off--;
    const bool heal = b.heal_off == 0 && p.hp < p.hp_max * 0.45f && nearest_item(g, p, IT_TALISMAN, 14.0f, &it);
    if (!heal) b.heal_t = 0;
    else if (++b.heal_t > 600) { b.heal_t = 0; b.heal_off = 900; }
    if (heal && b.heal_off == 0) {
      goal = it;
      have_goal = true;
      jumpy = it.y > 0.1f && dist2d(it, p.pos) < 3.5f;
    } else if (p.bombs < pl_bombs_cap(p) && nearest_item(g, p, IT_BOMB, 5.0f, &it) && (!have || td > 4.0f)) {
      goal = it;
      have_goal = true;
    } else if (nearest_item(g, p, IT_POWER, 7.0f, &it) && (!have || td > 3.5f)) {   // crate power-ups (0.5.4)
      goal = it;
      have_goal = true;
    } else if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p.pos) < 16.0f) {
      boss_orbit(g, p, b, i, range, &mx, &mz);   // gladiator: circle around him shooting (monsters get hit anyway)
    } else if (task == TASK_SCORTA && (!have || td > 5.0f || dcart > 3.0f)) {
      goal = cart;
      have_goal = dist2d(goal, p.pos) > 0.7f;
    } else if (at_target) {
      // Towards the target until it is in range and in sight; then a slow sidestep, shooting.
      const float ux = (tp.x - p.pos.x) / (td > 1e-3f ? td : 1.0f), uz = (tp.z - p.pos.z) / (td > 1e-3f ? td : 1.0f);
      if (--b.strafe_t <= 0) { b.strafe_t = 70; b.strafe = b.strafe > 0.0f ? -1.0f : 1.0f; }
      if (td > want + 0.5f || !target_seen) {
        goal = v3(tp.x, 0.0f, tp.z);
        have_goal = true;
      } else if (td < 1.6f) {
        mx = -ux;
        mz = -uz;
      } else {
        mx = -uz * b.strafe * 0.35f;
        mz = ux * b.strafe * 0.35f;
      }
    } else if (have && ttype == BOT_ELITE) {
      // Mini-boss: at the distance from which the shots reach it, circling; its marked moves are
      // dodged below like the gladiator's.
      const float ux = (tp.x - p.pos.x) / (td > 1e-3f ? td : 1.0f), uz = (tp.z - p.pos.z) / (td > 1e-3f ? td : 1.0f);
      if (--b.strafe_t <= 0) { b.strafe_t = 90; b.strafe = b.strafe > 0.0f ? -1.0f : 1.0f; }
      const float keep = clampf(range * 0.9f + trad * 0.5f, 4.2f, 7.0f);
      if (td > keep + 1.0f) {
        goal = v3(tp.x, 0.0f, tp.z);
        have_goal = true;
      } else if (td < keep - 0.8f) {
        mx = -ux - uz * b.strafe * 0.6f;
        mz = -uz + ux * b.strafe * 0.6f;
        if (!step_ok(g, p, -ux, -uz)) { mx = -uz * b.strafe; mz = ux * b.strafe; }    // a wall behind: sideways
      } else {
        mx = -uz * b.strafe;
        mz = ux * b.strafe;
      }
    } else if (have) {
      const float ux = (tp.x - p.pos.x) / (td > 1e-3f ? td : 1.0f), uz = (tp.z - p.pos.z) / (td > 1e-3f ? td : 1.0f);
      if (--b.strafe_t <= 0) { b.strafe_t = 70; b.strafe = b.strafe > 0.0f ? -1.0f : 1.0f; }
      if (td > want + 1.5f) {
        goal = v3(tp.x, 0.0f, tp.z);
        have_goal = true;
      } else if (td < want * 0.5f || td < tkeep || ttype == BOT_BOSS) {   // too near for the weapon, or for what it is
        mx = -ux - uz * b.strafe * 0.7f;
        mz = -uz + ux * b.strafe * 0.7f;
      } else {
        mx = -uz * b.strafe;
        mz = ux * b.strafe;
      }
    } else if (capsule_goal(g, p, b, &goal, &capsule)) {
      have_goal = true;
      to_capsule = true;
    } else if (g.phase == PH_CLEAR && g.zone + 1 < g.L.nzones) {
      goal = g.L.zones[g.zone + 1].start[i];
      have_goal = true;
    } else if (g.phase == PH_FIGHT || g.phase == PH_ENTER) {
      const ZoneDef& z = g.L.zones[g.zone];
      goal = v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1) + 2.0f);
      have_goal = dist2d(goal, p.pos) > 2.5f;
    }

    // (0.9) Venus: the way goes round the lava, the acid and the crust while the lava rises (walls in the field); only
    // where there is no way round them (an island, a goal past a lake) it crosses them, where it costs least (much
    // more than the ground); not for Zolfo.
    const int avoid = hot_avoid(g, p);
    bool by_field = false;
    int want_draft = -1;                              // (0.11) the updraft its field takes it into (the shorter way), -1 none
    if (have_goal && avoid) cool_goal(g, &goal);      // never a goal on the lava, the acid or the crust that burns
    if (have_goal && g.L.ndrafts > 0) draft_goal(g, &goal);   // (0.11) nor on an updraft
    if (have_goal && dist2d(goal, p.pos) > 0.5f) {
      if (walk_clear(g, p.pos, goal, PL_R, false, avoid) && !(g.L.ndrafts > 0 && drafts_between(g, p.pos, goal))) {
        mx = goal.x - p.pos.x;
        mz = goal.z - p.pos.z;
      } else {
        if (!b.field_ok || --b.field_t <= 0 || dist2d(goal, b.goal) > 1.5f || (avoid && b.flood_seen != g.flood)) {
          flow_build(g, b.field, &goal, 1, -1, avoid ? FLOW_HOT_AVOID : FLOW_HOT_FREE, true);
          b.field_cost = avoid && !flow_reaches(g, b.field, p.pos.x, p.pos.z);
          if (b.field_cost) flow_build(g, b.field, &goal, 1, -1, FLOW_HOT_COST, true);
          b.field_ok = true;
          b.field_t = 30;
          b.goal = goal;
          b.flood_seen = g.flood;
        }
        if (!flow_dir(g, b.field, p.pos.x, p.pos.z, &mx, &mz)) {
          mx = goal.x - p.pos.x;
          mz = goal.z - p.pos.z;
        } else {
          by_field = true;
          if (g.L.ndrafts > 0) want_draft = draft_ahead(g, p.pos, mx, mz, 0.7f);
        }
      }
    }
    // (0.10) Mercury: while the sun is announced or burns, into the nearest shade (along the field of the shade), and
    // from there they fight without leaving it; not Lesto (the sun does not burn him). The marks on the ground (below)
    // come first.
    if (g.sun != SUN_NONE && !pl_sunproof(p) && p.grounded) {
      sun_field_update(g);
      if (!sun_shade_at(g, p.pos.x, p.pos.z)) {
        float sx, sz;
        if (g.session.sun_field_ok && flow_dir(g, g.session.sun_field, p.pos.x, p.pos.z, &sx, &sz)) {
          mx = sx;
          mz = sz;
          by_field = true;
        }
      } else if (mx != 0.0f || mz != 0.0f) {
        const float ml = sqrtf(mx * mx + mz * mz);
        if (!sun_shade_at(g, p.pos.x + mx / ml * 0.6f, p.pos.z + mz / ml * 0.6f)) mx = mz = 0.0f;   // it stays in the shade
      }
    }
    // (0.11) Jupiter: while a gust is announced or blows, into the nearest lee (along the field of the lee, with the updrafts as
    // shortcuts), and from there they fight without leaving it; with no lee to reach, upwind, away from the edge of the void
    // (wind_lean, below). Not Nembo: the gusts do not push him.
    if (g.gust != GUST_NONE && !pl_gustproof(p) && p.grounded) {
      gust_field_update(g);
      if (!gust_lee_at(g, p.pos.x, p.pos.z)) {
        float sx, sz;
        if (g.session.gust_field_ok && flow_dir(g, g.session.gust_field, p.pos.x, p.pos.z, &sx, &sz)) {
          mx = sx;
          mz = sz;
          by_field = true;
          want_draft = g.L.ndrafts > 0 ? draft_ahead(g, p.pos, mx, mz, 0.7f) : -1;
        } else {
          const Vec3 w = gust_dir(g);
          mx = -w.x;
          mz = -w.z;
        }
      } else if (mx != 0.0f || mz != 0.0f) {
        const float ml = sqrtf(mx * mx + mz * mz);
        if (!gust_lee_at(g, p.pos.x + mx / ml * 0.6f, p.pos.z + mz / ml * 0.6f)) mx = mz = 0.0f;   // it stays in the lee
      }
    }
    // Dangers marked on the ground: the gladiator's sweep and charge first of all, then incoming
    // javelins and cracks about to break open.
    float ex = 0.0f, ez = 0.0f;
    const bool escape = boss_escape(g, p, i, &ex, &ez);
    if (escape) {
      mx = ex;
      mz = ez;
    } else {
      float ddx = 0.0f, ddz = 0.0f;
      bool pooled = false;
      // (0.9) the pools that burn, like a circle that is coming; not with the feet in the lava or the acid (getting
      // out of it comes first: by a pool at the edge of a river of lava it went back and forth in the lava). (0.10) Also
      // on the maps with nothing that burns in the ground (Mercury: the pools of molten iron): for whoever they burn.
      const bool pools = !pl_fireproof(p) && !cell_burns(g, p.pos.x, p.pos.z);
      for (int k = 0; k < MAX_MARKERS; ++k) {
        const Marker& m = g.mk[k];
        if (!m.alive || m.t < g.session.bot_lag) continue;
        const bool lob = m.kind == MK_LOB, root = m.kind == MK_ROOT && m.t < m.fire_at;
        const bool pool = m.kind == MK_POOL && pools;
        if (!lob && !root && !pool) continue;
        const float d = dist2d(p.pos, m.pos);
        if (d > m.r + (lob || pool ? 0.7f : 0.6f)) continue;
        if (d < 1e-3f) {                     // right in the middle of it: out the way they are looking
          ddx += d_sin(p.yaw);
          ddz += d_cos(p.yaw);
          pooled |= pool;
          continue;
        }
        ddx += (p.pos.x - m.pos.x) / d;
        ddz += (p.pos.z - m.pos.z) / d;
        pooled |= pool;
      }
      // (0.9) Away from a pool, never against a wall (pressed against it, it would stay in the pool): the first way
      // free of walls (and of what burns) turning from there, 45 degrees at a time.
      const float dl = sqrtf(ddx * ddx + ddz * ddz);
      if (pooled && dl > 1e-4f && !step_ok(g, p, ddx / dl, ddz / dl)) {
        for (int t = 1; t < 8; ++t) {
          const float a = 0.785f * (float)((t + 1) / 2) * ((t & 1) ? 1.0f : -1.0f), c = d_cos(a), sn = d_sin(a);
          const float ux = (ddx * c + ddz * sn) / dl, uz = (ddz * c - ddx * sn) / dl;
          if (!step_ok(g, p, ux, uz)) continue;
          ddx = ux;
          ddz = uz;
          break;
        }
      }
      if (ddx != 0.0f || ddz != 0.0f) {
        mx = ddx;
        mz = ddz;
      }
    }
    const float l = sqrtf(mx * mx + mz * mz);
    if (l > 1e-4f) { mx /= l; mz /= l; }

    // Stuck against something: jump and dodge sideways ((0.9) only the dodge where the jump would come down on what
    // burns: at the edge of a lake it holds back without moving, and a jump took it into the lava).
    if (++b.check_t >= 30) {
      b.check_t = 0;
      if (l > 1e-4f && dist2d(p.pos, b.last) < 0.35f) {
        if (!avoid || !hot_ahead(g, p, mx, mz)) b.jump_t = 14;
        b.side_t = 25;
        b.side = (g.tick & 32u) ? 1.0f : -1.0f;
      }
      b.last = p.pos;
    }
    if (b.side_t > 0) {
      b.side_t--;
      const float k = escape ? 0.4f : 1.0f;     // when fleeing the gladiator, dodge only a little
      const float sx = mx - mz * b.side * k, sz = mz + mx * b.side * k;
      const float sl = sqrtf(sx * sx + sz * sz);
      if (sl > 1e-4f) { mx = sx / sl; mz = sz / sl; }
    }
    if (jumpy && p.grounded && b.jump_t == 0) b.jump_t = 14;
    // (0.7) A shock wave (MK_WAVE) about to pass under them: a jump, a few frames before its front
    // arrives (it hurts only who is on the ground).
    if (p.grounded && b.jump_t == 0 && wave_coming(g, p, i)) b.jump_t = 14;
    if (b.jump_t > 0) {
      b.jump_t--;
      if (b.jump_t > 0) pad.btn |= 1u << PAD_R2;
    }
    // Cenote (0.5.1): while dodging, backing off or sidestepping, don't throw yourself in. Check
    // the stretch ahead up to 1.5 m with your own radius; if the pit is there, turn by 90 degrees
    // to one side or the other (or go back); near the pit, no jumps.
    // (1.0) The way to the next zone along the edge of a hole: the path passes nearer to it than this check allows, and they turned back
    // and forth for ever. Not a metre in five seconds: for two seconds they trust the path, which never goes over a hole.
    if (g.phase != PH_CLEAR || have || dist2d(p.pos, b.camp) > 1.0f) {
      b.camp = p.pos;
      b.camp_t = 0;
    } else if (++b.camp_t > 300) {
      b.camp_t = 0;
      b.trust_t = 120;
    }
    if (b.trust_t > 0) b.trust_t--;
    if (level_pit_near(&g.L, p.pos.x, p.pos.z, 2.2f)) {
      pad.btn &= (uint16_t)~(1u << PAD_R2);
      if ((mx != 0.0f || mz != 0.0f) && !(b.trust_t > 0 && by_field)) {
        const float dirs[4][2] = { { mx, mz }, { -mz, mx }, { mz, -mx }, { -mx, -mz } };
        for (int t = 0; t < 4; ++t) {
          bool ok = true;
          for (int s = 1; s <= 3 && ok; ++s) {
            const float x = p.pos.x + dirs[t][0] * 0.5f * (float)s, z = p.pos.z + dirs[t][1] * 0.5f * (float)s;
            ok = !level_pit_near(&g.L, x, z, PL_R) && !(t > 0 && avoid && hot_cell_at(g, x, z));   // (0.9) nor onto what burns
          }
          if (ok) {
            mx = dirs[t][0];
            mz = dirs[t][1];
            break;
          }
        }
      }
    }
    // (0.9) Venus: off the lava, the acid, the crust while the lava rises and the pools (the shortest way out, free of
    // walls and, from a pool, if it can, not across the lava), and never into them, unless their way goes across
    // because there is no other (a field that crosses them: FLOW_HOT_COST); not Zolfo. A field that goes round them is
    // followed along their edges (by_field), but whoever stands with the feet on them (pushed, thrown, turned back by a
    // hole) gets off them first, and the step ahead keeps off the pools, which no field knows.
    if (avoid && p.grounded) {
      float ox, oz;
      const bool crossing = by_field && b.field_cost;
      if (hot_under(g, p.pos.x, p.pos.z) && (!by_field || (!crossing && hot_cell_at(g, p.pos.x, p.pos.z)))) {
        if (hot_way_out(g, p, &ox, &oz)) {
          mx = ox;
          mz = oz;
          const float ol = sqrtf(mx * mx + mz * mz);
          if (ol > 1e-4f) { mx /= ol; mz /= ol; }
        }
      } else if ((mx != 0.0f || mz != 0.0f) && !crossing) {
        const float dirs[5][2] = { { mx, mz }, { mx - mz, mz + mx }, { mx + mz, mz - mx }, { -mz, mx }, { mz, -mx } };
        bool moved = false;
        for (int t = 0; t < 5 && !moved; ++t) {
          const float dl = sqrtf(dirs[t][0] * dirs[t][0] + dirs[t][1] * dirs[t][1]);
          const float ux = dirs[t][0] / dl, uz = dirs[t][1] / dl, ax = p.pos.x + ux * 0.6f, az = p.pos.z + uz * 0.6f;
          if (by_field ? pool_under(ax, az) : hot_under(g, ax, az)) continue;
          mx = ux;
          mz = uz;
          moved = true;
        }
        if (!moved) mx = mz = 0.0f;                 // hot all around: it waits where it is
      }
    }
    // (0.8) Mars, in a storm's wind: away from the edges of the ravines (within 1.8 m), and the stick
    // leaning into the wind so that they go where they want (or stay where they are).
    // (0.11) Jupiter: onto an updraft only where its field takes it (the flight is the shorter way, and the field knows it);
    // otherwise, as at the edge of a hole, the step ahead turns away from it (to a side, or back).
    if (g.L.ndrafts > 0 && (mx != 0.0f || mz != 0.0f)) {
      const int k = draft_ahead(g, p.pos, mx, mz, 0.7f);
      if (k >= 0 && k != want_draft) {
        const float dirs[3][2] = { { -mz, mx }, { mz, -mx }, { -mx, -mz } };
        bool turned = false;
        for (int t = 0; t < 3 && !turned; ++t) {
          if (draft_ahead(g, p.pos, dirs[t][0], dirs[t][1], 0.7f) >= 0 ||
              level_pit_near(&g.L, p.pos.x + dirs[t][0] * 0.6f, p.pos.z + dirs[t][1] * 0.6f, PL_R))
            continue;
          mx = dirs[t][0];
          mz = dirs[t][1];
          turned = true;
        }
        if (!turned) mx = mz = 0.0f;
      }
    }
    // (0.13) A team mate closed in the ice, within 8 m and in sight, with no monster on this one's heels: up to them and a shot at the ice.
    bool thaw = false;
    for (int j = 0; j < MAX_PLAYERS && !thaw; ++j) {
      const Player& q = g.pl[j];
      if (j == i || !duel_mates(g, i, j) || !q.active || !q.alive || q.iced < 30 || (have && td < 2.0f)) continue;
      const float qd = dist2d(q.pos, p.pos);
      if (qd > 8.0f || level_blocked(&g.L, player_chest(p), player_chest(q))) continue;
      thaw = true;
      have = true;
      tp = player_chest(q);
      td = qd;
      ttype = BOT_TARGET;
      trad = tkeep = 0.0f;
      at_target = false;
      if (qd > range * 0.7f && qd > 1e-3f && !burns_between(g, p.pos, q.pos)) {
        mx = (q.pos.x - p.pos.x) / qd;
        mz = (q.pos.z - p.pos.z) / qd;
      }
    }
    if (p.roll_t > 0 && have && !thaw && td > 0.4f) {      // (0.13) Rotolo rolling: at the nearest one, then through and back
      const float dx = tp.x - p.pos.x, dz = tp.z - p.pos.z, dl = sqrtf(dx * dx + dz * dz);
      if (dl > 0.8f) {
        mx = dx / dl;
        mz = dz / dl;
      }
    }
    float wx, wz;
    if (storm_push(g, p.pos, &wx, &wz)) wind_lean(g, p, wx, wz, &mx, &mz);
    // (0.11) ...and in the wind of a gust the same: away from the edges of the void, leaning into it.
    float run = pl_speed(p);
    if (p.grounded && (web_at(g, p.pos) || acid_slows(g, p))) run *= 0.5f;
    if (gust_push(g, p, run, &wx, &wz)) wind_lean(g, p, wx, wz, &mx, &mz);
    pad.lx = mx;
    pad.ly = mz;

    // Aim with the right stick, and attacks.
    if (have && td < fmaxf(range, cd.sp_range) + 1.5f) {
      const float dx = tp.x - p.pos.x, dz = tp.z - p.pos.z, dl = sqrtf(dx * dx + dz * dz);
      float k = 1.0f;
      // Lobbed special almost charged: the stick is moved in advance to the right tilt, so when it
      // goes off the range has already followed the stick (as a player would do).
      if (cd.aim_sp == AIM_LOB && p.charge >= cost * 0.85f) k = clampf(td / cd.sp_range, 0.2f, 1.0f);
      if (dl > 1e-3f) {
        const float on = aim_tune(g, i).on;
        const float mag = fminf(1.0f, on + k * (AIM_FULL - on) + 0.02f);
        float ax = dx / dl, az = dz / dl * AIM_FORESHORTEN;
        const float al = sqrtf(ax * ax + az * az);
        pad.rx = ax / al * mag;
        pad.ry = az / al * mag;
      }
      const bool los = at_target ? target_seen : !level_blocked(&g.L, player_chest(p), tp);
      fire = los && td - trad < range + 0.4f;       // (0.6) a mini-boss and a target are hit at their edge
      bool sp = false;
      if (p.charge >= cost) {
        switch (p.ch) {
          case CH_MARZIO: sp = monsters_near(g, p.pos, 3.5f) >= 2; break;
          case CH_MOCHI:
            // (0.11) not onto the edge of the void of the clouds: a push while he lands and he falls
            sp = td > 1.5f && td < 6.0f && !(map_style(g.L.style).pit_clouds && level_pit_near(&g.L, tp.x, tp.z, 1.0f));
            break;
          case CH_LESTO: sp = dl > 1e-3f && dash_row(g, i, yaw_of(dx, dz)) >= 2; break;   // (0.10) a row of monsters ahead
          // (0.11) the rain: at least 3 monsters in its circle, or the boss that can be hit (its eye open)
          case CH_NEMBO: sp = rain_count(g, p, tp) >= 3 || (ttype == BOT_BOSS && !g.boss.shut && td < cd.sp_range); break;
          // (0.12) the rings: at least 3 monsters within them (or nearly), or the boss
          case CH_ANELLO: sp = orbit_count(g, p) >= 3 || (ttype == BOT_BOSS && !g.boss.shut && td < boss_r(g) + ORBIT_R); break;
          // (0.13) the avalanche: at least 3 monsters within reach of it, or the boss
          case CH_MAREA: {       // (0.14) the wave: when somebody near needs it, or to push away those around her
            float need = p.hp_max - p.hp;
            for (int j = 0; j < MAX_PLAYERS; ++j)
              if (j != i && duel_mates(g, i, j) && g.pl[j].active && g.pl[j].alive && dist2d(g.pl[j].pos, p.pos) < surge_reach(p)) need += g.pl[j].hp_max - g.pl[j].hp;
            sp = need > 45.0f || monsters_near(g, p.pos, 4.0f) >= 3 || (ttype == BOT_BOSS && td < 4.5f);
            break;
          }
          case CH_ROTOLO: {
            // (1.0) Not at a boss that stands over the void, out of its reach, nor in the lava, which burns him all along.
            const bool by = g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p.pos) < 5.0f + boss_r(g);      // (monsters_near counts it for three)
            const bool out = level_hole_at(&g.L, g.boss.pos.x, g.boss.pos.z) || hot_ground(g, g.boss.pos.x, g.boss.pos.z) || g.L.hot_cells > 0;
            sp = monsters_near(g, p.pos, 5.0f) - (by ? 3 : 0) >= 3 || (ttype == BOT_BOSS && td < 5.0f && !out);
            break;
          }
          default: sp = td < cd.sp_range && (los || p.ch != CH_ASTRO || !at_target); break;
        }
      }
      // A lob is thrown only when the range shown on the ground is the wanted one.
      if (cd.aim_sp == AIM_LOB && (!p.aiming || fabsf(p.aim_k - k) > 0.1f)) sp = false;
      if (thaw) sp = false;                                // (0.13: not at a team mate)
      if (sp && !b.l1_prev) pad.btn |= 1u << PAD_L;
      b.l1_prev = sp && !b.l1_prev;
    }
    // The explorer's capsule: from close by, aim at it and shoot it.
    if (to_capsule && !have && dist2d(capsule, p.pos) < range) {
      const float dx = capsule.x - p.pos.x, dz = capsule.z - p.pos.z, dl = sqrtf(dx * dx + dz * dz);
      if (dl > 1e-3f) {
        const float on = aim_tune(g, i).on, mag = fminf(1.0f, on + 0.5f * (AIM_FULL - on) + 0.02f);
        const float ax = dx / dl, az = dz / dl * AIM_FORESHORTEN, al = sqrtf(ax * ax + az * az);
        pad.rx = ax / al * mag;
        pad.ry = az / al * mag;
        fire = p.aiming;
      }
    }
    if (fire) pad.btn |= 1u << PAD_R;
    const bool bomb = p.bombs > 0 && monsters_near(g, p.pos, 2.6f) >= 2;
    if (bomb && !b.a_prev) pad.btn |= 1u << PAD_L2;
    b.a_prev = bomb && !b.a_prev;
  }
}

}  // namespace

void bot_reset(Game& g) { memset(g.session.bot, 0, sizeof(g.session.bot)); }
void bot_set_lag(Game& g, int frames) { g.session.bot_lag = frames > 0 ? frames : 0; }

void game_bot_pads(Game& g, Pad pads[MAX_PLAYERS], int n) {
  if (n > MAX_PLAYERS) n = MAX_PLAYERS;
  g.bots = n;
  for (int i = 0; i < n; ++i) game_bot_pad(g, i, &pads[i]);
}

void game_bot_pad(Game& g, int player, Pad* out) {
  if (player < 0 || player >= MAX_PLAYERS) return;
  duel_view_eyes(g, player);              // (0.15) Contro: the rivals it can see (elsewhere nothing)
  bot_one(g, player, *out);
  duel_view(g, -1);
}

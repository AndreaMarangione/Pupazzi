// Paths: distance field on a grid of half-metre cells that covers the map.
// The monsters go down the field to reach the players going around the obstacles; the cells
// that touch an obstacle cost a little more, so the paths stay away from the corners. (0.9) On the
// lava, the acid and the crust of Venus a field can go as on the ground, around them as around a wall, or
// over them at a much higher price (the bots, only where there is no way around them; FLOW_HOT_*).
#include "game/sim/game_int.h"
#include <string.h>

namespace {

const float CELL = 0.5f;
// (0.9) FLOW_HOT_COST: the price of a half-metre of lava, acid or crust, over the 10 of a step (with the 14 of
// a diagonal step it stays under the 64 values the queue holds: see flow_build).
const int HOT_COST = 48;
// (0.11) The flight of an updraft in a field of the bots: about its second of flight (5 m of walking), under the 64 values the
// queue holds.
const int DRAFT_COST = 50;
// (0.12) A half-metre of the way of a block that slides, over the 10 of a step: who can goes round it, who must crosses it.
const int SLIDE_COST = 20;

inline float fx0(Game& g) { return -(float)g.L.W * 0.5f; }
inline float fz0(Game& g) { return -(float)g.L.H; }

int cell_of(Game& g, float x, float z) {
  const float fx = (x - fx0(g)) / CELL, fz = (z - fz0(g)) / CELL;
  if (fx < 0.0f || fz < 0.0f) return -1;
  const int cx = (int)fx, cz = (int)fz;
  if (cx >= g.session.flow_w || cz >= g.session.flow_h) return -1;
  return cz * g.session.flow_w + cx;
}

// Blocked cells: 1 blocked, 2 free but next to an obstacle, 0 free; (0.9) 3 lava, acid or crust that costs
// HOT_COST more (FLOW_HOT_COST). For the bots (FLOW_HOT_COST, FLOW_HOT_AVOID) the crust is blocked from the
// announcement of the lava until it has cooled down; for FLOW_HOT_AVOID the lava and the acid always.
// (1.0) wide: blocked also where a body of that radius does not fit (0: a body of at most a metre goes wherever a cell is free).
void build_blocks(Game& g, int hot, int zone, float wide) {
  g.session.flow_w = g.L.W * 2;
  g.session.flow_h = g.L.H * 2;
  const bool hot_map = g.L.hot_cells > 0;
  const int body = BODY_WALK | BODY_PIT | (hot_map && hot == FLOW_HOT_BLOCK ? BODY_HOT : 0);
  for (int z = 0; z < g.session.flow_h; ++z)
    for (int x = 0; x < g.session.flow_w; ++x) g.session.flow_blk[z * g.session.flow_w + x] = level_blocks(&g.L, x / 2, z / 2, 0.0f, PL_STEP, body) ? 1 : 0;   // the cenote too
  if (hot_map && (hot == FLOW_HOT_COST || hot == FLOW_HOT_AVOID)) {
    const bool crust_wall = g.flood != FLOOD_NONE;
    for (int z = 0; z < g.session.flow_h; ++z)
      for (int x = 0; x < g.session.flow_w; ++x) {
        uint8_t& b = g.session.flow_blk[z * g.session.flow_w + x];
        const int c = g.L.cell[z / 2][x / 2];
        if (b || !cell_hot(c)) continue;
        if (c == C_CRUST) b = crust_wall ? 1 : (hot == FLOW_HOT_COST ? 3 : 0);
        else b = hot == FLOW_HOT_COST ? 3 : 1;
      }
  }
  // (0.12) A block that slides is a wall where it is now; the rest of its way costs a little more (5: SLIDE_COST).
  if (g.L.nslides > 0)
    for (int z = 0; z < g.session.flow_h; ++z)
      for (int x = 0; x < g.session.flow_w; ++x)
        if (level_slide_at(&g.L, fx0(g) + ((float)x + 0.5f) * CELL, fz0(g) + ((float)z + 0.5f) * CELL, 0.0f) >= 0)
          g.session.flow_blk[z * g.session.flow_w + x] = 1;
  if (wide > 0.0f)
    for (int z = 0; z < g.session.flow_h; ++z)
      for (int x = 0; x < g.session.flow_w; ++x) {
        uint8_t& b = g.session.flow_blk[z * g.session.flow_w + x];
        const float px = fx0(g) + ((float)x + 0.5f) * CELL, pz = fz0(g) + ((float)z + 0.5f) * CELL;
        if (b || level_zone_at(&g.L, px, pz) != zone) continue;
        if (!level_fits(&g.L, zone, px, pz, wide, body) || (g.L.nslides > 0 && level_slide_at(&g.L, px, pz, wide) >= 0)) b = 1;
      }
  for (int z = 0; z < g.session.flow_h; ++z)
    for (int x = 0; x < g.session.flow_w; ++x) {
      uint8_t& b = g.session.flow_blk[z * g.session.flow_w + x];
      if (b) continue;
      if ((x > 0 && g.session.flow_blk[z * g.session.flow_w + x - 1] == 1) || (x + 1 < g.session.flow_w && g.session.flow_blk[z * g.session.flow_w + x + 1] == 1) ||
          (z > 0 && g.session.flow_blk[(z - 1) * g.session.flow_w + x] == 1) || (z + 1 < g.session.flow_h && g.session.flow_blk[(z + 1) * g.session.flow_w + x] == 1))
        b = 2;
    }
}

// (0.12) After the cells next to the obstacles are marked: the free ones on the way of a block.
void mark_ways(Game& g) {
  for (int z = 0; z < g.session.flow_h; ++z)
    for (int x = 0; x < g.session.flow_w; ++x) {
      uint8_t& b = g.session.flow_blk[z * g.session.flow_w + x];
      if ((b == 0 || b == 2) && level_slide_way(&g.L, fx0(g) + ((float)x + 0.5f) * CELL, fz0(g) + ((float)z + 0.5f) * CELL, 0.0f) >= 0) b = 5;
    }
}

inline bool free_cell(Game& g, int c) { return g.session.flow_blk[c] != 1; }

}  // namespace

// Bucketed Dijkstra: steps of 10 horizontally and vertically, 14 diagonally, +6 for the cells
// next to the obstacles. The starts go up to 20 and a step adds at most 20, so the queue never
// holds more than 41 different values: 64 buckets are enough. (0.9) A step onto lava, acid or crust that
// costs (FLOW_HOT_COST) adds 14 + HOT_COST = 62 at most: still fewer than 64 values from the current one. (0.11) The flight
// of an updraft adds DRAFT_COST = 50.
// (0.11) With drafts (the bots, on a map with updrafts) the half-metre cells of every updraft (4: the flow_blk of build_blocks)
// get their value only from where it lands (its value + DRAFT_COST: whoever enters is carried there), and no step goes from
// one into them (one does not walk across an updraft); from them the steps go out as from any other cell: the cells round an
// updraft lead into it when the flight is the shorter way.
void flow_build(Game& g, uint16_t* field, const Vec3* goals, int ngoals, int zone, int hot, bool drafts, float wide) {
  enum { NB = 64, CAP = 4096 };   // cells at the same distance: at most one wavefront
  static uint16_t qb[NB][CAP];
  int qn[NB];
  memset(qn, 0, sizeof(qn));
  build_blocks(g, hot, zone, wide);
  if (g.L.nslides > 0) mark_ways(g);
  const bool arcs = drafts && g.L.ndrafts > 0;
  int land[LV_MAX_DRAFTS];                        // (0.11) the half-metre cell where each updraft lands
  if (arcs) {
    for (int k = 0; k < g.L.ndrafts; ++k) land[k] = cell_of(g, g.L.drafts[k].to.x, g.L.drafts[k].to.z);
    for (int c = 0; c < g.session.flow_w * g.session.flow_h; ++c) {
      uint8_t& b = g.session.flow_blk[c];
      if (b != 1 && g.L.draft_at[(c / g.session.flow_w) / 2][(c % g.session.flow_w) / 2]) b = 4;
    }
  }
  int bx0 = 0, bz0 = 0, bx1 = g.session.flow_w - 1, bz1 = g.session.flow_h - 1;
  if (zone >= 0 && zone < g.L.nzones) {
    const ZoneDef& zd = g.L.zones[zone];
    bx0 = zd.x0 * 2 - 2; bx1 = zd.x1 * 2 + 3;
    bz0 = zd.z0 * 2 - 2; bz1 = zd.z1 * 2 + 3;
    if (bx0 < 0) bx0 = 0;
    if (bz0 < 0) bz0 = 0;
    if (bx1 >= g.session.flow_w) bx1 = g.session.flow_w - 1;
    if (bz1 >= g.session.flow_h) bz1 = g.session.flow_h - 1;
  }
  for (int i = 0; i < g.session.flow_w * g.session.flow_h; ++i) field[i] = FLOW_FAR;
  int pending = 0;
#define FLOW_PUSH(c, d) do { \
    if ((d) < field[c]) { \
      field[c] = (uint16_t)(d); \
      const int b_ = (d) & (NB - 1); \
      if (qn[b_] < CAP) { qb[b_][qn[b_]++] = (uint16_t)(c); pending++; } \
    } \
  } while (0)
  for (int k = 0; k < ngoals; ++k) {
    const int c = cell_of(g, goals[k].x, goals[k].z);
    if (c < 0) continue;
    if (free_cell(g, c)) { FLOW_PUSH(c, 0); continue; }
    // Goal on top of an obstacle (a crate, a platform): the nearby free cells are the starts.
    const int cx = c % g.session.flow_w, cz = c / g.session.flow_w;
    int rmin = -1;
    for (int r = 1; r <= 8; ++r) {
      for (int dz = -r; dz <= r; ++dz)
        for (int dx = -r; dx <= r; ++dx) {
          if (dx > -r && dx < r && dz > -r && dz < r) continue;
          const int x = cx + dx, z = cz + dz;
          if (x < bx0 || z < bz0 || x > bx1 || z > bz1) continue;
          const int n = z * g.session.flow_w + x;
          if (!free_cell(g, n)) continue;
          if (rmin < 0) rmin = r;
          FLOW_PUSH(n, (r - rmin) * 10);
        }
      if (rmin >= 0 && r >= rmin + 2) break;
    }
  }
  static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
  for (int d = 0; pending > 0; ++d) {
    const int b = d & (NB - 1);
    for (int k = 0; k < qn[b]; ++k) {
      const int c = qb[b][k];
      if (field[c] != d) continue;
      const int cx = c % g.session.flow_w, cz = c / g.session.flow_w;
      for (int j = 0; j < 8; ++j) {
        const int x = cx + DX[j], z = cz + DZ[j];
        if (x < bx0 || z < bz0 || x > bx1 || z > bz1) continue;
        const int n = z * g.session.flow_w + x;
        if (!free_cell(g, n)) continue;
        if (j >= 4 && (!free_cell(g, cz * g.session.flow_w + x) || !free_cell(g, z * g.session.flow_w + cx))) continue;   // no cut corners
        if (arcs && g.session.flow_blk[n] == 4) continue;   // (0.11) an updraft: its value only from where it lands
        const int nd = d + (j < 4 ? 10 : 14) + (g.session.flow_blk[n] == 2 ? 6 : (g.session.flow_blk[n] == 3 ? HOT_COST : (g.session.flow_blk[n] == 5 ? SLIDE_COST : 0)));
        FLOW_PUSH(n, nd);
      }
      if (arcs)                                         // (0.11) where updrafts land: their cells, one flight away
        for (int k = 0; k < g.L.ndrafts; ++k) {
          if (land[k] != c) continue;
          const Draft& dr = g.L.drafts[k];
          for (int e = 0; e < dr.ncells; ++e)
            for (int q = 0; q < 4; ++q) {
              const int hx = dr.cell[e][0] * 2 + (q & 1), hz = dr.cell[e][1] * 2 + (q >> 1);
              if (hx < bx0 || hz < bz0 || hx > bx1 || hz > bz1) continue;
              const int n = hz * g.session.flow_w + hx;
              if (g.session.flow_blk[n] == 4) FLOW_PUSH(n, d + DRAFT_COST);
            }
        }
    }
    pending -= qn[b];
    qn[b] = 0;
  }
#undef FLOW_PUSH
  // (0.9) The blocked cells stay marked in the field itself (fields of different kinds, FLOW_HOT_*, have
  // different blocked cells): flow_dir reads them there.
  for (int i = 0; i < g.session.flow_w * g.session.flow_h; ++i)
    if (g.session.flow_blk[i] == 1) field[i] = FLOW_BLOCK;
}

bool flow_dir(Game& g, const uint16_t* field, float x, float z, float* dx, float* dz) {
  const int c = cell_of(g, x, z);
  if (c < 0) return false;
  const int cx = c % g.session.flow_w, cz = c / g.session.flow_w;
  static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
  auto open = [&](int i) { return field[i] != FLOW_BLOCK; };   // (0.9) the blocked cells of this field
  int best = open(c) ? field[c] : FLOW_FAR, bn = -1;
  for (int j = 0; j < 8; ++j) {
    const int nx = cx + DX[j], nz = cz + DZ[j];
    if (nx < 0 || nz < 0 || nx >= g.session.flow_w || nz >= g.session.flow_h) continue;
    const int n = nz * g.session.flow_w + nx;
    if (!open(n)) continue;
    if (j >= 4 && (!open(cz * g.session.flow_w + nx) || !open(nz * g.session.flow_w + cx))) continue;
    if (field[n] < best) { best = field[n]; bn = n; }
  }
  if (bn < 0) return false;
  const float tx = fx0(g) + ((float)(bn % g.session.flow_w) + 0.5f) * CELL, tz = fz0(g) + ((float)(bn / g.session.flow_w) + 0.5f) * CELL;
  const float ex = tx - x, ez = tz - z, l = sqrtf(ex * ex + ez * ez);
  if (l < 1e-4f) return false;
  *dx = ex / l;
  *dz = ez / l;
  return true;
}

bool flow_reaches(Game& g, const uint16_t* field, float x, float z) {
  const int c = cell_of(g, x, z);
  if (c < 0) return false;
  if (field[c] < FLOW_BLOCK) return true;
  const int cx = c % g.session.flow_w, cz = c / g.session.flow_w;
  for (int nz = cz - 1; nz <= cz + 1; ++nz)
    for (int nx = cx - 1; nx <= cx + 1; ++nx)
      if (nx >= 0 && nz >= 0 && nx < g.session.flow_w && nz < g.session.flow_h && field[nz * g.session.flow_w + nx] < FLOW_BLOCK) return true;
  return false;
}

bool walk_clear(Game& g, Vec3 a, Vec3 b, float r, bool flying, int extra) {
  float ex = b.x - a.x, ez = b.z - a.z;
  const float l = sqrtf(ex * ex + ez * ez);
  if (l < 1e-4f) return true;
  ex /= l;
  ez /= l;
  const float px = -ez * r, pz = ex * r;
  for (int k = -1; k <= 1; ++k) {
    const Vec3 p0 = v3(a.x + px * (float)k, 0.0f, a.z + pz * (float)k);
    const Vec3 p1 = v3(b.x + px * (float)k, 0.0f, b.z + pz * (float)k);
    if (level_walk_blocked(&g.L, p0, p1, flying, extra)) return false;
  }
  return true;
}

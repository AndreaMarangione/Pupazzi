// Venus (0.9): where whoever a blow of Venus throws up lands, the same for the fire salamander coming up under a hero
// (worlds/venere.cpp) and for the lava dragon (worlds/venere_drago.cpp): always on ground from which one walks away,
// never on the lava, the acid, the crust that burns or is about to, a pool, a hole, a wall, the mark of a blow still to
// come, nor in the body that came up where the blow was. The throw follows the real flight: as player_update moves a
// hero thrown up (player_launch: carried at the same speed until they land), and as the body that came up shoves them
// out of it meanwhile (the boss at once, at any height: boss_push; a mini-boss a little at every frame while they are
// low enough: separate in monsters.cpp, through task_nudge_player).
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"

namespace venere {

namespace {

int16_t g_land[LV_MAX_H][LV_MAX_W];                 // (scratch: the piece of every cool cell, -1 none)
// Landing on the crust, even while it is cool, only where there is no other safe ground: it burns when the lava rises.
const float CRUST_LAST = 100.0f;

// Is p (where a hero would stand) on the pieces a or b, all of their body on them, with nothing that burns or hurts
// there: no pool, no circle or sector of a blow still to come, not in the body of the boss nor in the one that shoves?
bool safe_at(const Game& g, Vec3 p, int a, int b, const Shove& body) {
  static const float OFF[5][2] = { { 0.0f, 0.0f }, { PL_R, 0.0f }, { -PL_R, 0.0f }, { 0.0f, PL_R }, { 0.0f, -PL_R } };
  for (const auto& o : OFF) {
    const int k = piece_at(g, v3(p.x + o[0], 0.0f, p.z + o[1]));
    if (k < 0 || (k != a && k != b)) return false;
  }
  if (!level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const Boss& bs = g.boss;
  if (bs.alive && !bs.under && dist2d(p, bs.pos) < boss_r(g) + PL_R + 0.3f) return false;
  if (body.r > 0.0f && dist2d(p, body.c) < body.r + PL_R + 0.3f) return false;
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

// A mini-boss's body moves a hero standing in it a little aside (separate, monsters.cpp: never into a wall, a hole, or
// onto what burns more, task_nudge_player); not one right in its middle.
void nudge(const Game& g, const Shove& b, float* x, float* z) {
  const float dx = b.c.x - *x, dz = b.c.z - *z, d2 = dx * dx + dz * dz, mind = b.r + PL_R;
  if (d2 >= mind * mind || d2 < 1e-8f) return;
  const float d = sqrtf(d2), k = fminf(mind - d, 0.08f) / d;
  const float nx = *x - dx * k * 1.5f, nz = *z - dz * k * 1.5f;
  if (!level_body_ok(&g.L, nx, nz, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT) || push_burns(g, *x, *z, nx, nz)) return;
  *x = nx;
  *z = nz;
}

// Where a hero thrown up h metres from `from` at (vx, vz) comes down after n frames, moved as player_update moves them:
// at most 0.22 m a frame, and shoved by the body that came up (a boss out of it at once, whatever their height; a
// mini-boss a little at every frame while their feet are lower than its top, from the frame of the blow). False if a
// wall or an obstacle is in the way (they would stop against it).
bool flight(const Game& g, Vec3 from, float vx, float vz, int n, float h, const Shove& body, Vec3* end) {
  const float R = body.r + PL_R;
  float mx = vx * DT, mz = vz * DT;
  const float m = sqrtf(mx * mx + mz * mz);
  if (m > 0.22f) {
    mx *= 0.22f / m;
    mz *= 0.22f / m;
  }
  float x = from.x, z = from.z, y = 0.0f, vy = sqrtf(2.0f * grav(g) * h);
  if (body.r > 0.0f && body.gradual) nudge(g, body, &x, &z);    // (in the frame of the blow, after it)
  for (int k = 0; k < n; ++k) {
    x += mx;
    z += mz;
    vy -= grav(g) * DT;
    y += vy * DT;
    if (body.r > 0.0f && body.gradual) {
      if (y <= body.top) nudge(g, body, &x, &z);
    } else if (body.r > 0.0f) {
      const float dx = x - body.c.x, dz = z - body.c.z, d = sqrtf(dx * dx + dz * dz);
      if (d < R) {
        if (d < 1e-4f) {
          z += R;
        } else {
          x = body.c.x + dx / d * R;
          z = body.c.z + dz / d * R;
        }
      }
    }
    if (!level_body_ok(&g.L, x, z, 0.0f, PL_R * 0.8f, PL_STEP, BODY_WALK)) return false;
  }
  *end = v3(x, 0.0f, z);
  return true;
}

}  // namespace

bool cool_cell(const Game& g, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) return false;
  if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const int c = g.L.cell[cz][cx];
  if (c == C_LAVA || c == C_ACID) return false;
  return c != C_CRUST || (g.flood == FLOOD_NONE && g.flood_high == 0);
}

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

Vec3 toss_safe(Game& g, int j, Vec3 c, float h, const TossReach& tr, const Shove& body) {
  const Player& p = g.pl[j];
  const int main = land_pieces(g), own = piece_at(g, p.pos);
  const int n = air_frames(g, h);
  const float t = (float)n * DT;
  const float reach = fminf(tr.far, tr.vmax * t);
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
  Vec3 best = v3(p.pos.x, 0.0f, p.pos.z);
  for (int cz = pcz - span; cz <= pcz + span; ++cz)
    for (int cx = pcx - span; cx <= pcx + span; ++cx) {
      if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H) continue;
      const Vec3 q = cell_center(&g.L, cx, cz);
      const float dx = q.x - p.pos.x, dz = q.z - p.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d < tr.min || d > reach) continue;
      const bool own_land = main < 0 || piece_at(g, q) == main;
      float score = (dx * ax + dz * az) / d * 1.5f - fabsf(d - tr.pref) - (own_land ? 0.0f : 2.0f);
      if (score <= bs) continue;
      Vec3 land;
      if (!flight(g, p.pos, dx / t, dz / t, n, h, body, &land) || !safe_at(g, land, main, own, body)) continue;
      if (level_type_at(&g.L, land.x, land.z) == C_CRUST) score -= CRUST_LAST;   // (the crust only if nothing else)
      if (score <= bs) continue;
      bs = score;
      best = land;
      bvx = dx / t;
      bvz = dz / t;
    }
  player_launch(g, j, h, bvx, bvz);
  return best;
}

}  // namespace venere

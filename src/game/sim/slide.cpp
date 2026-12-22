// (0.12) The blocks of the rings of Saturn (Level::slide, the "blocco:" lines of a map): boxes of ice 2 x 2 m wide and 1 m high
// that slide back and forth along their groove. Where they are now is part of the collisions of the map (level.cpp: who walks,
// the straight shots, the lobbed ones, the beams, the sight); here is how they move and what they do to whoever is there.
//
// Still SLIDE_REST_T frames at each end; SLIDE_WARN_T frames before they go they tremble, their sound comes and their groove
// lights up the way they will go (the view: Slide::state, t); then to the other end at SLIDE_V, speeding up and slowing down
// by SLIDE_ACC. Whoever stands in front of one is pushed along (a hero takes no damage; a monster SLIDE_DMG, once in a run,
// while it goes fast): never into a hole (level_parse keeps their ways away from them, and BODY_PIT), never crushed: if there
// is no room behind them the block stops and they slip along its side to its corner; if they cannot (a nook), or a monster is
// winding up a blow (Monster::braced: what is marked on the ground must stay true), it stays against them, and after
// SLIDE_STUCK_T frames it goes back to the end it came from. Whoever stands
// on one travels with it. Anello, of Saturn, is never pushed: he hops onto the block that comes at him. Everything in the order of the blocks and of the bodies, no numbers of the generator but for the
// chips it throws: the same game everywhere, and nothing at all on the maps without blocks.
#include "game/sim/game_int.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"
#include <math.h>

namespace {

const int SLIDE_REST_T = 180, SLIDE_WARN_T = 60, SLIDE_STUCK_T = 90;
const float SLIDE_V = 3.0f, SLIDE_ACC = 5.0f, SLIDE_DMG = 20.0f, SLIDE_FAST = 1.5f;
const float SLIDE_AIR = 0.004f;                     // left between the block and whom it pushes

// Feet at height y: on top of the block, or low enough for its side to push them?
bool rides(float y) { return y >= SLIDE_H - 0.02f && y <= SLIDE_H + 0.02f; }
bool in_its_way(float y) { return y + PL_STEP < SLIDE_H; }

// Out of the box of half-width SLIDE_HALF at (sx, sz) for a body of radius r at (*x, *z): the shortest way. False: not touched.
bool box_out(float sx, float sz, float r, float* x, float* z) {
  const float dx = *x - sx, dz = *z - sz;
  const float qx = clampf(dx, -SLIDE_HALF, SLIDE_HALF), qz = clampf(dz, -SLIDE_HALF, SLIDE_HALF);
  const float ex = dx - qx, ez = dz - qz, d2 = ex * ex + ez * ez;
  if (d2 >= r * r) return false;
  if (d2 > 1e-10f) {
    const float d = sqrtf(d2), k = (r + SLIDE_AIR - d) / d;
    *x += ex * k;
    *z += ez * k;
    return true;
  }
  const float e = SLIDE_HALF + r + SLIDE_AIR;       // (its middle inside: it does not happen, a step is a few centimetres)
  if (SLIDE_HALF - fabsf(dx) < SLIDE_HALF - fabsf(dz)) *x = sx + (dx < 0.0f ? -e : e);
  else *z = sz + (dz < 0.0f ? -e : e);
  return true;
}

// Where a body pushed out of the block at (sx, sz) ends up, straight out of it, if there is room. False if it would touch
// something else.
bool pushed_to(const Game& g, float sx, float sz, float r, float feet, int body, float* x, float* z) {
  float nx = *x, nz = *z;
  if (!box_out(sx, sz, r, &nx, &nz)) return true;
  if (!level_body_ok(&g.L, nx, nz, feet, r, PL_STEP, body)) return false;
  *x = nx;
  *z = nz;
  return true;
}

// Whoever is held between the block (at (sx, sz), still) and something else slips along its side, towards the nearer corner (the
// other one if that way is closed), as fast as the block goes.
void slip_aside(const Game& g, float sx, float sz, float r, float feet, int body, Vec3* p) {
  const bool ew = fabsf(p->x - sx) > fabsf(p->z - sz);         // (it stands east or west of the block: aside is north or south)
  const float near = (ew ? p->z < sz : p->x < sx) ? -SLIDE_V * DT : SLIDE_V * DT;
  for (int k = 0; k < 2; ++k) {
    const float by = k ? -near : near, x = p->x + (ew ? 0.0f : by), z = p->z + (ew ? by : 0.0f);
    if (!level_body_ok(&g.L, x, z, feet, r, PL_STEP, body)) continue;
    p->x = x;
    p->z = z;
    return;
  }
}

// Anello in front of the block going to (sx, sz): where he lands on top of it (his middle just within its edge), if his body has
// room up there. False if it does not touch him yet, or there is none.
bool hops_on(const Game& g, const Player& p, float sx, float sz, float* x, float* z) {
  const float dx = p.pos.x - sx, dz = p.pos.z - sz;
  const float ex = fmaxf(fabsf(dx) - SLIDE_HALF, 0.0f), ez = fmaxf(fabsf(dz) - SLIDE_HALF, 0.0f);
  if (ex * ex + ez * ez >= PL_R * PL_R) return false;
  const float in = SLIDE_HALF - 0.1f, qx = sx + clampf(dx, -in, in), qz = sz + clampf(dz, -in, in);
  if (!level_body_ok(&g.L, qx, qz, SLIDE_H, PL_R, PL_STEP, BODY_WALK)) return false;
  *x = qx;
  *z = qz;
  return true;
}

int body_kind(const Monster& m) { return BODY_WALK | BODY_PIT | (MONS[m.type].hot ? 0 : BODY_HOT); }

// One step of block s to (nx, nz): everybody in its way makes room, everybody on it travels with it. False (and nothing has
// moved) if somebody cannot.
bool slide_step(Game& g, Slide& s, float nx, float nz) {
  const float ox = s.x, oz = s.z;
  Vec3 to[MAX_PLAYERS], mto[MAX_MONSTERS];
  uint8_t pl = 0;
  uint64_t mo = 0;
  s.x = nx;                                          // (the collisions see it where it goes)
  s.z = nz;
  bool ok = true;
  int held = -1, mheld = -1;                         // (who has no room behind them)
  for (int i = 0; i < MAX_PLAYERS && ok; ++i) {
    const Player& p = g.pl[i];
    if (!p.active || !p.alive || p.leap_n > 0 || p.draft != 0 || !in_its_way(p.pos.y)) continue;
    float x = p.pos.x, z = p.pos.z;
    if (fmaxf(fabsf(x - nx), fabsf(z - nz)) >= SLIDE_HALF + PL_R) continue;
    if (p.ch == CH_ANELLO && p.grounded && hops_on(g, p, nx, nz, &x, &z)) {      // Anello hops onto it
      to[i] = v3(x, SLIDE_H, z);
      pl |= (uint8_t)(1u << i);
      continue;
    }
    ok = pushed_to(g, nx, nz, PL_R, p.pos.y, BODY_WALK | BODY_PIT, &x, &z);
    if (!ok) held = i;
    if (!ok || (x == p.pos.x && z == p.pos.z)) continue;
    to[i] = v3(x, p.pos.y, z);
    pl |= (uint8_t)(1u << i);
  }
  for (int k = 0; k < MAX_MONSTERS && ok; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || MONS[m.type].flying) continue;
    const float r = monster_r(m);
    float x = m.pos.x, z = m.pos.z;
    if (fmaxf(fabsf(x - nx), fabsf(z - nz)) >= SLIDE_HALF + r) continue;
    ok = pushed_to(g, nx, nz, r, 0.0f, body_kind(m), &x, &z);
    if (!ok && !m.braced) mheld = k;
    if (ok && m.braced && (x != m.pos.x || z != m.pos.z)) ok = false;
    if (!ok || (x == m.pos.x && z == m.pos.z)) continue;
    mto[k] = v3(x, m.pos.y, z);
    mo |= (uint64_t)1 << k;
  }
  if (!ok) {
    s.x = ox;
    s.z = oz;
    if (held >= 0) slip_aside(g, ox, oz, PL_R, g.pl[held].pos.y, BODY_WALK | BODY_PIT, &g.pl[held].pos);
    if (mheld >= 0) slip_aside(g, ox, oz, monster_r(g.mo[mheld]), 0.0f, body_kind(g.mo[mheld]), &g.mo[mheld].pos);
    return false;
  }
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if ((pl >> i) & 1u) {
      p.pos = to[i];
      continue;
    }
    // On top of it (their middle over it, the feet on its top): with it, unless something stands in the way up there.
    if (!p.active || !p.alive || !p.grounded || !rides(p.pos.y)) continue;
    if (fabsf(p.pos.x - ox) > SLIDE_HALF + 0.12f || fabsf(p.pos.z - oz) > SLIDE_HALF + 0.12f) continue;
    const float x = p.pos.x + nx - ox, z = p.pos.z + nz - oz;
    if (!level_body_ok(&g.L, x, z, p.pos.y, PL_R, PL_STEP, BODY_WALK)) continue;
    p.pos.x = x;
    p.pos.z = z;
  }
  const bool fast = fabsf(s.v) >= SLIDE_FAST;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    if (!((mo >> k) & 1u)) continue;
    Monster& m = g.mo[k];
    m.pos = mto[k];
    if (!fast || ((s.hit >> k) & 1u)) continue;
    s.hit |= (uint64_t)1 << k;
    const Vec3 d = v3(nx - ox, 0.0f, nz - oz);
    ev_sound(g, SND_HIT, m.pos);
    damage_monster(g, k, SLIDE_DMG, -1, normalize(d), 0.0f, false);
  }
  return true;
}

}  // namespace

int slides_call(Game& g, int n) {
  int moving = 0;
  for (int k = 0; k < g.L.nslides; ++k) {
    Slide& s = g.L.slide[k];
    if (s.state == SLIDE_HELD && k < n) {
      s.state = SLIDE_REST;
      s.t = SLIDE_REST_T - SLIDE_WARN_T - 1 - SLIDE_APART * (k % 4);
    }
    moving += s.state != SLIDE_HELD;
  }
  return moving;
}

void slides_update(Game& g) {
  for (int k = 0; k < g.L.nslides; ++k) {
    Slide& s = g.L.slide[k];
    if (s.state == SLIDE_HELD) continue;             // (still until its boss calls it: slides_call)
    const Vec3 end = s.at ? s.a : s.b;               // (where the next run goes)
    if (s.state == SLIDE_REST) {
      if (++s.t < SLIDE_REST_T - SLIDE_WARN_T) continue;
      s.state = SLIDE_WARN;
      s.t = 0;
      if (s.zone == g.zone) ev_sound(g, SND_SLIDE_WARN, v3(s.x, 0.5f, s.z));
      continue;
    }
    if (s.state == SLIDE_WARN) {
      if (++s.t < SLIDE_WARN_T) continue;
      s.state = SLIDE_GO;
      s.t = s.stuck = 0;
      s.v = 0.0f;
      s.hit = 0;
      continue;
    }
    s.t++;
    const float dx = end.x - s.x, dz = end.z - s.z, left = fabsf(dx) + fabsf(dz);
    const float v = fminf(fminf(fabsf(s.v) + SLIDE_ACC * DT, SLIDE_V), fmaxf(sqrtf(2.0f * SLIDE_ACC * left), 0.2f));
    const float step = fminf(v * DT, left);
    const float nx = left > 1e-6f ? s.x + dx / left * step : end.x, nz = left > 1e-6f ? s.z + dz / left * step : end.z;
    s.v = s.at ? -v : v;
    if (!slide_step(g, s, nx, nz)) {
      s.v = 0.0f;
      if (++s.stuck >= SLIDE_STUCK_T) {              // somebody it cannot move: back to where it came from
        s.at = 1 - s.at;
        s.stuck = 0;
        s.hit = 0;
      }
      continue;
    }
    if (left - step > 1e-4f) continue;
    s.x = end.x;
    s.z = end.z;
    s.v = 0.0f;
    s.at = 1 - s.at;
    s.state = SLIDE_REST;
    s.t = 0;
    if (s.zone == g.zone) ev_sound(g, SND_SLIDE_STOP, v3(s.x, 0.5f, s.z));
  }
}

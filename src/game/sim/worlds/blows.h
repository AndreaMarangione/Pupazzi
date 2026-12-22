// What the blows of the monsters share, whatever their planet (0.12: out of worlds/giove.cpp, for Saturn too): whom one can be aimed
// at, where one is marked already, whether a hero could walk out of it, the lanes and the sectors marked on the ground, the
// blows along them, the touch, the reinforcements of a mini-boss. The rules they keep: every blow is marked on the ground before
// it comes and hits only as far as it was marked; one at a time on the same hero, never two with no way out; none at who is in
// the air without control or has just been put down. Only for the .cpp of a planet (sim/worlds/*.cpp).
#pragma once
#include "game/sim/monsters_int.h"

namespace blow {

using namespace mon;


// A blow along the ground (a charge, a bolt, a stomp, the whale coming up) finds whoever has their feet at most this high
// above where it is: jumping, it passes below.
constexpr float GROUND_TOP = 0.4f;

inline bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
inline float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }
// Not yet able to get out of the way: thrown up, in the air without control (Player::tramp_t > 0) or back on the ground for less
// than 20 frames (tramp_t < 0, counting up to 0); or put down by an updraft less than LANDED frames ago (Player::draft_cd counts
// down from DRAFT_CD since then): a blow marked at someone else while they flew may be where they land.
constexpr int LANDED = 20;
inline bool thrown(const Player& p) { return p.tramp_t != 0 || (p.draft_last != 0 && p.draft_cd > DRAFT_CD - LANDED); }
// A hero a blow can be aimed at: in play, not thrown up, not flying an updraft (nothing reaches them there).
inline bool aimable(const Game& g, int j) { return in_play(g, j) && !thrown(g.pl[j]) && g.pl[j].draft == 0; }
inline float yaw_to(const Monster& m, Vec3 p) { return yaw_of(p.x - m.pos.x, p.z - m.pos.z); }
// The heroes a blow run by the common machinery (a charge, a shock wave) must not find: who has just been put down (thrown) or
// is flying an updraft (they may land in it), as the bits of a hitmask.
inline uint8_t spared(const Game& g) {
  uint8_t bits = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && (thrown(g.pl[j]) || g.pl[j].draft != 0)) bits |= (uint8_t)(1u << j);
  return bits;
}

// A phase of `t` frames that the drawing follows (Monster::windup, counting down in Monster::state_t).
inline void phase(Monster& m, int state, int t) {
  m.state = state;
  m.windup = m.state_t = t > 0 ? t : 1;
}

// Is p (a hero's feet) in the lane from `from` towards yaw, len long and 2 * half wide (their body touching it)?
inline bool in_lane(Vec3 from, float yaw, float len, float half, Vec3 p) {
  const Vec3 d = dir_yaw(yaw);
  const float vx = p.x - from.x, vz = p.z - from.z;
  const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= len + PL_R && fabsf(across) <= half + PL_R;
}

// Is p in the sector from `from` towards yaw, r long and `half` radians on each side (their body touching it)?
inline bool in_sector(Vec3 from, float yaw, float r, float half, Vec3 p) {
  const float dx = p.x - from.x, dz = p.z - from.z, d = sqrtf(dx * dx + dz * dz);
  if (d > r + PL_R) return false;
  return d < 0.5f || fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) <= half + PL_R / d;
}

// Is p (a hero's feet) where a blow is marked on the ground already, their body touching it: a lane (MK_LANE: a charge, a
// bolt, a stretch of the lightning), a sector still filling (MK_SWEEP: a blow), a circle (MK_LOB: a stomp, where a whale comes
// up)? Then no other blow is aimed at them, nor marked over them.
inline bool marked_at(const Game& g, Vec3 p) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& mk = g.mk[i];
    if (!mk.alive) continue;
    if (mk.kind == MK_LANE && in_lane(mk.pos, mk.yaw, mk.len, mk.r, p)) return true;
    if (mk.kind == MK_SWEEP && mk.t <= mk.fire_at && in_sector(mk.pos, mk.yaw, mk.r, marker_sweep_half(mk), p)) return true;
    if (mk.kind == MK_LOB && dist2d(mk.pos, p) <= mk.r + PL_R) return true;
  }
  return false;
}

// May a lane (or a sector: half_a > 0, its half span in radians) be marked from `from` towards yaw? Not over a hero who is
// where another blow is marked already: two at once on the same hero could leave them no way out.
inline bool clear_of_blows(const Game& g, Vec3 from, float yaw, float len, float half, float half_a = 0.0f) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const Vec3 p = g.pl[j].pos;
    const bool in = half_a > 0.0f ? in_sector(from, yaw, len, half_a, p) : in_lane(from, yaw, len, half, p);
    if (in && marked_at(g, p)) return false;
  }
  return true;
}

// (0.14) Does the body of a planted monster (a tentacle) stand where a hero would walk?
inline bool planted_at(const Game& g, Vec3 q) {
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && MONS[g.mo[k].type].planted && dist2d(q, g.mo[k].pos) < MONS[g.mo[k].type].r + PL_R - 0.05f) return true;
  return false;
}

// Can hero j walk out of a blow about to be marked for `wind` frames: a lane from `from` towards yaw, len long and 2 * half wide,
// or (half_a > 0) a sector len long with half_a radians on each side? 16 ways of the stick, REACT frames after the mark, at
// their own speed, carried by the gust that blows or is announced
// (0.14: or by the current under them): straight on until a wall, the void, a tentacle or (where there are
// currents) another blow on its way stops them, or the body of whoever strikes (a charge: `body`, how far from its middle it hits). Where a jump does not take one out of the blow (the
// breath of the whales), or not in time (a charge begun beside its hero), nothing is marked over a hero with no way out of it: in
// the middle of a bridge over the void, in a corner. Out of it by OUT_BY at least: nobody has to stop on a hand's breadth between
// the blow and the void.
constexpr int REACT = 20;
constexpr float OUT_BY = 0.25f;

inline bool walks_out(const Game& g, int j, Vec3 from, float yaw, float len, float half, float half_a, int wind, float body = 0.0f, bool still = false) {
  const Player& p = g.pl[j];
  // (0.13: on slick ice they start slowly)
  const float run = pl_speed(p), d0 = dist2d(p.pos, from);
  float t = (slips(g, j) ? ice_steps(wind - REACT) : (float)(wind - REACT)) * DT;
  float gx = 0.0f, gz = 0.0f;
  if (g.gust != GUST_NONE && !pl_gustproof(p) && !gust_lee_at(g, p.pos.x, p.pos.z)) {
    const Vec3 d = gust_dir(g);
    gx = d.x * GUST_PUSH_K * run;
    gz = d.z * GUST_PUSH_K * run;
  }
  // (0.14: carried by the current they stand in; it may turn meanwhile: there must be a way out without it too)
  float fx = 0.0f, fz = 0.0f;
  if (g.L.flow_cells > 0 && !still && !pl_waterborn(p) && flow_push(g, p, &fx, &fz)) {
    if (!walks_out(g, j, from, yaw, len, half, half_a, wind, body, true)) return false;
    t = fmaxf(t - 8.0f * DT, 0.0f);
    gx = fx;
    gz = fz;
  }
  for (int a = 0; a < 16; ++a) {
    const Vec3 u = dir_yaw((float)a * (D_PI / 8.0f));
    const float dx = (u.x * run + gx) * t, dz = (u.z * run + gz) * t, l = sqrtf(dx * dx + dz * dz);
    if (body > 0.0f && d0 < body + PL_R && dx * (p.pos.x - from.x) + dz * (p.pos.z - from.z) < 0.0f) continue;   // (not through its body)
    for (float s = 0.25f; s <= l; s += 0.25f) {
      const Vec3 q = v3(p.pos.x + dx / l * s, p.pos.y, p.pos.z + dz / l * s);
      if (!level_body_ok(&g.L, q.x, q.z, q.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT) || (g.L.flow_cells > 0 && (planted_at(g, q) || marked_at(g, q)))) break;
      if (body > 0.0f && dist2d(q, from) < fminf(d0, body + PL_R)) break;
      bool in = half_a > 0.0f ? in_sector(from, yaw, len + OUT_BY, half_a + OUT_BY / fmaxf(dist2d(q, from), 0.5f), q)
                              : in_lane(from, yaw, len + OUT_BY, half + OUT_BY, q);
      in |= body > 0.0f && dist2d(q, from) <= body + PL_R + OUT_BY;      // (beside or behind it: it still hits them as it starts)
      if (!in) return true;
    }
  }
  return false;
}

// The lane marked on the ground from `from` towards yaw: it fills in `wind` frames and stays `stay` more.
inline Marker* lane_mark(Game& g, Vec3 from, float yaw, float len, float half, int wind, int stay) {
  Marker* mk = marker_new(g, MK_LANE, v3(from.x, 0.0f, from.z), half, wind + stay);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = wind;
  }
  return mk;
}

// A sector marked on the ground from `from` towards yaw, r long, `half` radians on each side (one of the spans the view
// draws: SWEEP_SPANS), filling in `wind` frames and still there in the frame of the blow.
inline Marker* sector_mark(Game& g, Vec3 from, float yaw, float r, float half, int wind) {
  Marker* mk = marker_new(g, MK_SWEEP, v3(from.x, 0.0f, from.z), r, wind + 6);
  if (mk) {
    mk->yaw = yaw;
    mk->len = half;
    mk->fire_at = wind;
  }
  return mk;
}

// A blow along a lane (a bolt): whoever has their feet on the ground in it (not who jumps over it, nor who was thrown up and
// could not get out of it) takes dmg, once, pushed along the lane by knock. How many it hit.
inline int lane_hit(Game& g, Vec3 from, float yaw, float len, float half, float dmg, float knock) {
  const Vec3 d = dir_yaw(yaw);
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > from.y + GROUND_TOP || !in_lane(from, yaw, len, half, p.pos)) continue;
    if (!hurt_player(g, j, dmg, p.pos - d, 0.0f)) continue;
    if (knock > 0.0f) push_player(g, j, d.x * knock, d.z * knock, 0);
    n++;
  }
  return n;
}

// A blow in a sector (the whales' breath): whoever has their feet below `top` in it (not who was thrown up, nor who is
// behind a wall: the blow comes from the whale's mouth, BLOW_EYE high) takes dmg, once, pushed away from its middle by knock
// (never into the void: push_falls). How many it hit.
constexpr float BLOW_EYE = 1.0f;
inline int fan_blow(Game& g, Vec3 from, float yaw, float r, float half, float dmg, float knock, float top) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > top || !in_sector(from, yaw, r, half, p.pos)) continue;
    if (dist2d(p.pos, from) > 0.8f && level_blocked(&g.L, v3(from.x, BLOW_EYE, from.z), player_chest(p))) continue;
    if (hurt_player(g, j, dmg, from, knock)) n++;
  }
  return n;
}

// Puffs of cloud along a blow's fan, blown away from its middle.
inline void blow_puffs(Game& g, Vec3 from, float yaw, float r, float half) {
  for (int s = 0; s < 3; ++s)
    for (int k = 1; k <= 3; ++k) {
      const float a = yaw + half * 0.7f * (float)(s - 1);
      const Vec3 d = dir_yaw(a);
      puff(g, from + d * (r * (float)k / 3.5f) + v3(0, 0.7f, 0), PK_PUFF, PC_CLOUD, d * 4.0f + v3(0, 0.4f, 0), 0.9f + 0.1f * r, 20);
    }
}

// Its touch: whoever it touches (not who was thrown up) takes dmg, pushed away by knock; then cd frames of pause
// (Monster::cd, shared with its moves: they come first). Whom it touched (-1: nobody).
// (1.0) A monster that keeps its distance and strikes along a lane (the skater, the wolf) counts here how long it has been ready near its
// target without finding a free one (a rock beside a hero who stands still): after BALK_T it goes for them on foot, down to the bite.
const int BALK_T = 90;
inline bool balks(Monster& m, bool ready) {
  m.el_t = ready ? m.el_t + 1 : 0;
  return m.el_t > BALK_T;
}

inline int touch(Game& g, Monster& m, float dmg, float knock, int cd) {
  if (m.cd > 0 || m.under) return -1;
  const float top = MONS[m.type].flying ? m.fly + 0.5f : 0.8f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > top || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f) continue;
    hurt_player(g, j, dmg, m.pos, knock);
    m.cd = cd;
    return j;
  }
  return -1;
}

// Does hero j see the point `from` straight, from their chest to EYE over it (the line the automatic players shoot along)?
inline bool sees(const Game& g, Vec3 from, float eye, int j) {
  return j >= 0 && !level_blocked(&g.L, v3(from.x, from.y + eye, from.z), player_chest(g.pl[j]));
}

// Reinforcements of a mini-boss at 2/3 and 1/3 of its health (`half`: only one call, at half of it), `n` of `type` each time
// (round it, `around`, or from the spawn points), while there are fewer than `cap` monsters around (0: no cap).
inline void elite_thirds(Game& g, Monster& m, int type, int n, bool half, bool around, int cap) {
  const int due = half ? (m.hp < m.hp_max * 0.5f ? 1 : 0) : (m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0));
  if (due <= (int)m.calls) return;
  if (cap <= 0 || count_monsters(g) < cap) elite_call(g, m, type, n * (due - (int)m.calls), around);
  m.calls = (uint8_t)due;
}

// Near its target for a while without being able to touch it (Monster::strafe_t counts the frames, walking): a hero in a
// nook too narrow for a mini-boss on foot. Checked twice a second, after a second and a half.
inline bool stuck(Monster& m, float d) {
  m.strafe_t = m.target >= 0 && d < 4.0f && d > monster_r(m) + PL_R + 0.12f ? m.strafe_t + 1 : 0;   // (0.12: the reach of its touch)
  return m.strafe_t >= 90 && m.strafe_t % 30 == 0;
}

// The point nearest to `at` (itself if it fits) where a body of radius r fits for `body` (BODY_FLY: a flyer) in the current
// zone, half a metre at a time out to 6 m (a storm whale born in a corner by a rock), 16 directions each time; `at` if there is
// none.
inline Vec3 fit_near(const Game& g, Vec3 at, float r, int body) {
  if (level_body_ok(&g.L, at.x, at.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, at.x, at.z) == g.zone) return at;
  for (float d = 0.5f; d <= 6.0f + 1e-3f; d += 0.5f)
    for (int a = 0; a < 16; ++a) {
      const float ang = D_TWO_PI * (float)a / 16.0f;
      const Vec3 c = v3(at.x + d_cos(ang) * d, 0.0f, at.z + d_sin(ang) * d);
      if (level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, c.x, c.z) == g.zone) return c;
    }
  return at;
}

}  // namespace blow

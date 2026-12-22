// Saturn (0.12): its monsters (ring skaters, ice slingers, shards of the rings, ice colossi) and their mini-bosses (the king of
// the skaters, the great slinger, the colossus of Cassini). Their rows are in MONS (worlds/registry.cpp), the states and the
// numbers they share with their drawings in worlds/saturno.h; what they share with the monsters of the other planets in
// monsters.cpp (namespace mon) and in worlds/blows.h (namespace blow: every blow marked before it comes, one at a time on the
// same hero, none at who is in the air). The design is in docs/PIANO.md (Saturno).
//
// The blocks of the rings that slide (slide.cpp) are part of all of this: they stop the blows and the bodies as a crate does, the
// pass of a skater bounces off one as off a wall, and one never carries away who is winding up a blow (mon::brace).
//  - ring skater (the fast one): it glides round its hero in wide curves; then it crouches, its lane marked 0.8 s (9 m in all; a
//    wall or a block turns it back once, the second stretch marked together with the first), and it goes along it at 11 m/s:
//    whoever is on it with the feet on the ground is hit. Step off both stretches, or jump.
//  - ice slinger (the shooter): from 5 to 11 m it swings its sling and lobs a stone of ice onto the circle marked under its
//    hero, over walls and blocks; where it lands it breaks into three pieces, that land two metres further on, on three small
//    circles marked while they fly (slingstone, combat.cpp). It backs off from whoever comes near.
//  - shards of the rings (the swarm): they turn round their hero like a small ring; one at a time one stops, glitters and darts
//    across along a short lane marked 0.6 s.
//  - ice colossus (the big one): slow; it raises its arms, a circle in front of it and the lane of a crack marked together; it
//    pounds the circle, and half a second later the spikes come up along the lane. Defeated it breaks into three shards.
// The mini-bosses are their giant, crowned versions with one move more: the king of the skaters makes three passes in a row, each
// one marked, then stands out of breath a second and a half; up to who stands where no pass can reach it goes, and turns on itself on
// a marked circle (it calls two skaters at half health); the great slinger throws
// five stones along a row that runs after its hero, then slips away from them (it calls four shards at 2/3 and at 1/3); the
// colossus of Cassini opens three cracks in a fan, and at half health it comes out of its shell, faster and frailer (it calls three
// shards at 2/3 and at 1/3).
//
// Fields of Monster they use:
//  - skaters: strafe the way they turn; chain[], nchain the corners of the lane of the pass; el_run the metres made, el_len all
//    of them; hitmask the heroes hit in this pass; the king's el_swarm the passes begun, strafe_t the frames in which he could have
//    begun one and could not;
//  - slingers: strafe_t the frames they still look for a place their stone flies from freely; the great one's el_swarm the stones of its row thrown, el_yaw the way it
//    slips;
//  - shards: strafe their place in the ring (radians); chain[0], el_yaw, el_len, el_run the lane of the dart;
//  - colossi: chain[0] the middle of the pound, el_yaw its way; el_fan the length of every crack; el_len 1 when Cassini is out of its shell, strafe_t
//    (walking) the frames near its target without being able to touch it.
#include "game/sim/worlds/saturno.h"
#include "game/sim/worlds/blows.h"
#include "platform/plat.h"

namespace saturno {

using namespace mon;
using namespace blow;

namespace {

const int SWARM_CAP = 10;                 // the reinforcements of a mini-boss: only with fewer monsters than this around

// --- the pass of the skaters ------------------------------------------------------------------------------------

// The pass: by touching SKATE_TOUCH_K of its damage; SKATE_CD between two; it finds whoever has the feet at most PASS_TOP high.
const float SKATE_TOUCH_K = 0.4f, PASS_TOP = 0.5f, PASS_MORE = 0.12f, PASS_SIDE = 11.0f;
const int SKATE_CD = 150, SKATE_REST_T = 26, KING_CD = 170;

// The lane of a pass from where m stands towards yaw: its corners in Monster::chain (nchain stretches: 1, or 2 when something
// turns it back), its length in all in *total. The body passes along it (lane_free: walls, blocks, holes, the edge of the zone).
void plan_pass(Game& g, Monster& m, float yaw, float len, float* total) {
  const float r = monster_r(m);
  bool wall = false;
  const float l0 = lane_free(g, m.pos, yaw, r, len, false, &wall);
  Vec3 d = dir_yaw(yaw);
  m.chain[0] = v3(m.pos.x, 0.0f, m.pos.z);
  m.chain[1] = m.chain[0] + d * l0;
  m.nchain = 1;
  *total = l0;
  if (!wall || len - l0 < PASS_LEAST) return;
  // Which way did it come up against it: a step more along x alone, along z alone. In a corner it goes back the way it came.
  const Vec3 e = m.chain[1];
  const int body = body_of(m);
  const bool sx = !level_body_ok(&g.L, e.x + d.x * 0.2f, e.z, 0.0f, r, PL_STEP, body) || level_zone_at(&g.L, e.x + d.x * (r + 0.2f), e.z) != g.zone;
  const bool sz = !level_body_ok(&g.L, e.x, e.z + d.z * 0.2f, 0.0f, r, PL_STEP, body) || level_zone_at(&g.L, e.x, e.z + d.z * (r + 0.2f)) != g.zone;
  if (sx || !sz) d.x = -d.x;
  if (sz || !sx) d.z = -d.z;
  bool wall2 = false;
  const float l1 = lane_free(g, e, yaw_of(d.x, d.z), r, len - l0, false, &wall2);
  if (l1 < PASS_LEAST) return;
  m.chain[2] = e + d * l1;
  m.nchain = 2;
  *total = l0 + l1;
}

// May the pass towards hero j begin: it reaches them (its first stretch, or most of its length), and neither stretch is over
// somebody under another blow already? Marks it and crouches.
bool begin_pass(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), half = monster_r(m) + PASS_MORE;
  if (marked_at(g, t)) return false;
  float total = 0.0f;
  plan_pass(g, m, yaw, PASS_LEN, &total);
  if (dist2d(m.chain[0], m.chain[1]) < fminf(d - half, PASS_LEN - 0.5f)) return false;
  for (int s = 0; s < m.nchain; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    if (!clear_of_blows(g, a, yaw_of(b.x - a.x, b.z - a.z), dist2d(a, b) + half, half)) return false;
  }
  for (int s = 0; s < m.nchain; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    lane_mark(g, a, yaw_of(b.x - a.x, b.z - a.z), dist2d(a, b) + half, half, PASS_WIND, (int)(total / PASS_SPEED * 60.0f) + 8);
  }
  m.el_yaw = m.yaw = yaw;
  m.el_len = total;
  m.el_run = 0.0f;
  m.hitmask = 0;
  m.vx = m.vz = 0.0f;
  m.sq_v -= 2.0f;
  phase(m, SKATE_CROUCH, PASS_WIND);
  ev_sound(g, SND_SKATE_CROUCH, m.pos);
  return true;
}

// The king's turn on himself: the circle round him marked, then his blades all round (no lane: nchain 0).
bool begin_spin(Game& g, Monster& m, int j) {
  if (!aimable(g, j) || marked_at(g, g.pl[j].pos) || dist2d(g.pl[j].pos, m.pos) > SPIN_R + PL_R * 0.5f) return false;
  marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), SPIN_R, PASS_WIND + 2);
  m.nchain = 0;
  m.el_len = m.el_run = 0.0f;
  m.el_yaw = m.yaw;
  m.vx = m.vz = 0.0f;
  phase(m, SKATE_CROUCH, PASS_WIND);
  ev_sound(g, SND_SKATE_CROUCH, m.pos);
  return true;
}

// One step of a pass already begun (crouching, then along its lane), with `dmg`: true while it lasts. It stops where it is if
// something has come in its way (a block of the rings).
bool pass_step(Game& g, Monster& m, float dmg) {
  if (m.state == SKATE_CROUCH) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw, 12.0f);
    if (--m.state_t > 0) return true;
    m.yaw = m.el_yaw;
    if (m.nchain == 0) {                               // (the king's turn on himself)
      for (int j = 0; j < MAX_PLAYERS; ++j)
        if (in_play(g, j) && !thrown(g.pl[j]) && g.pl[j].pos.y <= PASS_TOP && dist2d(g.pl[j].pos, m.pos) <= SPIN_R + PL_R * 0.5f) hurt_player(g, j, dmg, m.pos, 5.0f);
      marker_new(g, MK_BLAST, v3(m.pos.x, 0.0f, m.pos.z), SPIN_R, 12);
      burst(g, m.pos + v3(0, 0.3f, 0), 12, PC_SNOW, 4.0f);
      ev_sound(g, SND_SKATE_PASS, m.pos);
      return false;
    }
    phase(m, SKATE_PASS, (int)(m.el_len / PASS_SPEED * 60.0f) + 20);
    ev_sound(g, SND_SKATE_PASS, m.pos);
    return true;
  }
  if (m.state != SKATE_PASS) return false;
  brace(m);
  m.el_run = fminf(m.el_run + PASS_SPEED * DT, m.el_len);
  float at = m.el_run;
  int s = 0;
  for (; s + 1 < m.nchain; ++s) {
    const float l = dist2d(m.chain[s], m.chain[s + 1]);
    if (at <= l) break;
    at -= l;
  }
  const Vec3 a = m.chain[s], b = m.chain[s + 1];
  const float l = fmaxf(dist2d(a, b), 1e-3f);
  const Vec3 d = v3((b.x - a.x) / l, 0.0f, (b.z - a.z) / l), to = a + d * fminf(at, l);
  if (s > 0 && fabsf(d_wrap_pi(yaw_of(d.x, d.z) - m.yaw)) > 0.5f) {      // it has just turned back: a scrape of ice
    burst(g, a + v3(0, 0.3f, 0), 6, PC_SNOW, 3.0f);
    ev_sound(g, SND_SKATE_PASS, m.pos);
  }
  m.yaw = yaw_of(d.x, d.z);
  const bool stop = !level_body_ok(&g.L, to.x, to.z, 0.0f, monster_r(m) - 0.05f, PL_STEP, body_of(m));
  if (!stop) {
    m.vx = (to.x - m.pos.x) / DT;
    m.vz = (to.z - m.pos.z) / DT;
    m.pos.x = to.x;
    m.pos.z = to.z;
  }
  const uint8_t skip = spared(g);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || (((m.hitmask | skip) >> j) & 1u) || p.pos.y > PASS_TOP || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + PASS_MORE) continue;
    m.hitmask |= (uint8_t)(1u << j);
    // Thrown aside, on the side they were on.
    const float side = (p.pos.x - m.pos.x) * d.z - (p.pos.z - m.pos.z) * d.x >= 0.0f ? 1.0f : -1.0f;
    if (hurt_player(g, j, dmg, p.pos - d, 0.0f)) push_player(g, j, d.z * side * PASS_SIDE, -d.x * side * PASS_SIDE, 0);
  }
  if ((m.state_t & 1) == 0) puff(g, m.pos + v3(0, 0.08f, 0), PK_SNOW, PC_SNOW, d * -1.0f + v3(0, 0.6f, 0), 0.5f, 12);
  if (!stop && m.el_run < m.el_len - 1e-3f && --m.state_t > 0) return true;
  for (int i = 0; i < MAX_MARKERS; ++i)               // (its lanes are over: not over whoever the next one aims at)
    for (int q = 0; q < m.nchain; ++q)
      if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].pos.x == m.chain[q].x && g.mk[i].pos.z == m.chain[q].z) g.mk[i].alive = false;
  m.nchain = 0;
  m.vx = d.x * 3.0f;
  m.vz = d.z * 3.0f;
  return false;
}

// Gliding round its target: a long curve at SKATE_RING metres from it, the way of Monster::strafe (the other one when something
// stops it), nearer or farther little by little; from far away straight to it.
void glide(Game& g, Monster& m, int k, Vec3 to, float spd) {
  const float dx = m.pos.x - to.x, dz = m.pos.z - to.z, d = sqrtf(dx * dx + dz * dz), ring = m.elite ? SKATE_RING + 0.8f : SKATE_RING;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.strafe == 0.0f) m.strafe = (k & 1) ? 1.0f : -1.0f;
  if (d > ring + 3.0f || d < 1e-3f || !walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false)) {
    if (m.elite) elite_steer(g, m, to, spd, &dvx, &dvz);
    else steer(g, m, to, spd, &dvx, &dvz);
  } else {
    const float in = clampf((d - ring) * 0.6f, -1.0f, 1.0f), side = sqrtf(fmaxf(0.0f, 1.0f - in * in));
    dvx = (-dx / d * in + dz / d * side * m.strafe) * spd;
    dvz = (-dz / d * in - dx / d * side * m.strafe) * spd;
    const float r = monster_r(m), ahead = r + 0.7f, s = 1.0f / fmaxf(spd, 0.1f);
    const float px = m.pos.x + dvx * s * ahead, pz = m.pos.z + dvz * s * ahead;
    if (level_zone_at(&g.L, px, pz) != g.zone || !level_body_ok(&g.L, px, pz, 0.0f, r, PL_STEP, body_of(m))) m.strafe = -m.strafe;
  }
  move(g, m, dvx, dvz, 0.09f, true);                    // (a skater: it takes its time to turn)
}

// --- the stones of the slingers -----------------------------------------------------------------------------------

// A stone lobbed from m onto dest (SK_SLING: its circle marked by lob; where it lands it breaks, combat.cpp).
bool sling(Game& g, Monster& m, Vec3 dest, float dmg) {
  const Vec3 from = m.pos + dir_yaw(m.yaw) * (monster_r(m) * 0.6f) + v3(0, monster_h(m) + 0.5f, 0);
  Shot* s = lob(g, SK_SLING, -1, from, dest, STONE_T, dmg, STONE_R, STONE_R);
  if (!s) return false;
  s->yaw = yaw_of(dest.x - m.pos.x, dest.z - m.pos.z);       // (the pieces go on this way)
  ev_sound(g, SND_SLING, m.pos);
  m.sq_v += 2.0f;
  return true;
}

// Does a stone thrown from m at p fly over all that is between them (a hero right behind a high wall is in its shelter)?
bool arc_free(Game& g, const Monster& m, Vec3 p) {
  const Vec3 from = m.pos + dir_yaw(yaw_to(m, p)) * (monster_r(m) * 0.6f) + v3(0, monster_h(m) + 0.5f, 0);
  const float T = lob_time(g, STONE_T), vy = (0.0f - from.y + 0.5f * grav(g) * T * T) / T;
  for (int k = 1; k < 20; ++k) {
    const float t = T * (float)k / 20.0f, y = from.y + vy * t - 0.5f * grav(g) * t * t;
    const float x = from.x + (p.x - from.x) * (float)k / 20.0f, z = from.z + (p.z - from.z) * (float)k / 20.0f;
    if (y < 3.5f && y < level_top_at(&g.L, x, z) + 0.05f) return false;
  }
  return true;
}

// May a stone be thrown at p: on the ground of the zone, no other blow marked there?
bool stone_ok(const Game& g, Vec3 p) { return level_zone_at(&g.L, p.x, p.z) == g.zone && !level_hole_at(&g.L, p.x, p.z) && !marked_at(g, p); }

// Away from whoever is nearest, where there is room (16 ways: the longest free one that leaves them): its yaw; false: none.
bool way_off(Game& g, const Monster& m, Vec3 from, float len, float* yaw) {
  const float r = monster_r(m);
  float best = 0.0f;
  for (int a = 0; a < 16; ++a) {
    const float y = (float)a * (D_PI / 8.0f);
    const Vec3 d = dir_yaw(y);
    bool wall;
    const float l = lane_free(g, m.pos, y, r, len, false, &wall);
    const float gain = dist2d(m.pos + d * l, from) - dist2d(m.pos, from);
    if (l < 1.0f || gain <= best) continue;
    best = gain;
    *yaw = y;
  }
  return best > 0.5f;
}

// --- the cracks of the colossi --------------------------------------------------------------------------------------

const float CRACK_K = 0.7f, COL_TOUCH_K = 0.5f, POUND_KNOCK = 5.0f, SPIKE_TOP = 0.6f, CASSINI_WALK = 1.45f;
const int COL_CD = 150, COL_REST_T = 40, CASSINI_CD = 170;

Vec3 pound_spot(const Monster& m, float yaw) { return m.pos + dir_yaw(yaw) * (POUND_AHEAD * (m.elite ? 1.3f : 1.0f)); }

// The arms go up: the circle in front of it and the lanes of the cracks (n of them, CRACK_FAN apart) marked together, unless they
// would lie over somebody under another blow, or over somebody who cannot walk out of them.
bool begin_pound(Game& g, Monster& m, int j, int n) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t);
  const Vec3 c = pound_spot(m, yaw);
  float len[3] = { 0.0f, 0.0f, 0.0f };
  for (int k = 0; k < n; ++k) {
    const float y = yaw + CRACK_FAN * ((float)k - 0.5f * (float)(n - 1));
    len[k] = beam_len(g, c, y, CRACK_LEN, 0.4f);
    if (!clear_of_blows(g, c, y, len[k], CRACK_HALF)) return false;
  }
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (in_play(g, i) && dist2d(g.pl[i].pos, c) < POUND_R + PL_R && !walks_out(g, i, c, yaw, 0.0f, 0.0f, 0.0f, POUND_T, POUND_R)) return false;
  marker_new(g, MK_LOB, v3(c.x, 0.0f, c.z), POUND_R, POUND_T + 2);
  for (int k = 0; k < n; ++k) {
    m.el_fan[k] = len[k];
    lane_mark(g, c, yaw + CRACK_FAN * ((float)k - 0.5f * (float)(n - 1)), len[k], CRACK_HALF, POUND_T + CRACK_T, 6);
  }
  m.nchain = (uint8_t)n;                               // (how many cracks)
  m.chain[0] = v3(c.x, 0.0f, c.z);                     // (where: jostled, its blow stays where it is marked)
  m.el_yaw = m.yaw = yaw;
  m.vx = m.vz = 0.0f;
  phase(m, COL_RAISE, POUND_T);
  ev_sound(g, SND_COL_RAISE, m.pos);
  return true;
}

// One step of the pound already begun; true while it lasts (the cracks included).
bool pound_step(Game& g, Monster& m, float dmg) {
  if (m.state != COL_RAISE && m.state != COL_CRACK) return false;
  brace(m);
  move(g, m, 0.0f, 0.0f, 0.4f, false);
  face_yaw(m, m.el_yaw, 8.0f);
  const Vec3 c = m.chain[0];
  const int n = m.nchain;
  if (m.state == COL_RAISE) {
    if (--m.state_t > 0) return true;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || thrown(p) || p.pos.y > SPIKE_TOP || dist2d(p.pos, c) > POUND_R + PL_R * 0.5f) continue;
      hurt_player(g, j, dmg, c, POUND_KNOCK);
    }
    burst(g, c + v3(0, 0.3f, 0), 12, PC_SNOW, 4.0f);
    for (int q = 0; q < 8; ++q) {
      const float a = D_TWO_PI * (float)q / 8.0f;
      puff(g, c + v3(d_cos(a) * 0.8f, 0.2f, d_sin(a) * 0.8f), PK_SNOW, PC_SNOW, v3(d_cos(a) * 3.0f, 0.8f, d_sin(a) * 3.0f), 0.9f, 22);
    }
    marker_new(g, MK_BLAST, v3(c.x, 0.0f, c.z), POUND_R, 12);
    add_shake(g, m.elite ? 0.3f : 0.18f);
    ev_sound(g, SND_COL_POUND, c);
    m.sq_v -= 4.0f;
    phase(m, COL_CRACK, CRACK_T);
    return true;
  }
  if (--m.state_t > 0) {                               // the crack runs: chips of ice along it
    if ((m.state_t & 3) == 0)
      for (int k = 0; k < n; ++k) {
        const float y = m.el_yaw + CRACK_FAN * ((float)k - 0.5f * (float)(n - 1)), f = 1.0f - (float)m.state_t / (float)CRACK_T;
        puff(g, c + dir_yaw(y) * (m.el_fan[k] * f) + v3(0, 0.1f, 0), PK_SNOW, PC_SNOW, v3(0, 1.0f, 0), 0.6f, 14);
      }
    return true;
  }
  uint8_t hit = 0;
  for (int k = 0; k < n; ++k) {                        // the spikes come up along it, all at once (one blow in all on a hero)
    const float y = m.el_yaw + CRACK_FAN * ((float)k - 0.5f * (float)(n - 1));
    const Vec3 d = dir_yaw(y);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (((hit >> j) & 1u) || !in_play(g, j) || thrown(p) || p.pos.y > SPIKE_TOP || !in_lane(c, y, m.el_fan[k], CRACK_HALF, p.pos)) continue;
      hit |= (uint8_t)(1u << j);
      if (hurt_player(g, j, dmg * CRACK_K, p.pos - d, 0.0f)) push_player(g, j, d.x * 2.0f, d.z * 2.0f, 0);
    }
    for (float s = 0.6f; s < m.el_fan[k]; s += 1.1f) burst(g, c + d * s + v3(0, 0.3f, 0), 2, PC_SNOW, 2.5f);
  }
  ev_sound(g, SND_ICE_SPIKES, c);
  add_shake(g, 0.12f);
  phase(m, COL_REST, COL_REST_T);
  return false;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------------------------

void skater(Game& g, Monster& m, int k) {
  if (m.state != SKATE_CROUCH && m.state != SKATE_PASS) pick_target(g, m, k);
  const int was = m.state;
  if (pass_step(g, m, m.dmg)) return;
  if (was == SKATE_PASS) {
    phase(m, SKATE_REST, SKATE_REST_T);
    m.cd = (int)((float)SKATE_CD / shoot_scale(g));
    m.strafe = -m.strafe;
  }
  if (m.state == SKATE_REST) {
    move(g, m, 0.0f, 0.0f, 0.08f, false);
    if (--m.state_t > 0) return;
  }
  m.state = SKATE_GLIDE;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && m.cd == 0 && d >= PASS_NEAR && d <= PASS_FAR && walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false) && begin_pass(g, m, m.target)) return;
  const bool fed_up = balks(m, m.target >= 0 && m.cd == 0 && d <= PASS_FAR);      // (1.0) no pass from where it is: on foot
  if (fed_up) {
    float dvx = 0.0f, dvz = 0.0f;
    steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
    move(g, m, dvx, dvz, 0.1f, true);
  } else {
    glide(g, m, k, to, m.speed * slow_of(m));
  }
  if (touch(g, m, m.dmg * SKATE_TOUCH_K, 3.0f, 50) >= 0 && fed_up) m.cd = (int)((float)SKATE_CD / shoot_scale(g));
}

void slinger(Game& g, Monster& m, int k) {
  if (m.state != SLING_SWING) pick_target(g, m, k);
  if (m.state == SLING_SWING) {                        // the sling turns over its head; where the hero is when it lets go
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if (--m.state_t > 0) return;
    if (aimable(g, m.target) && stone_ok(g, g.pl[m.target].pos)) {
      const Vec3 t = g.pl[m.target].pos;
      m.yaw = yaw_to(m, t);
      sling(g, m, v3(t.x, 0.0f, t.z), m.dmg);
      m.cd = (int)((float)130 / shoot_scale(g));
    } else {
      m.cd = 30;
    }
    phase(m, SLING_REST, 24);
    return;
  }
  if (m.state == SLING_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  m.state = SLING_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && m.cd == 0 && d >= SLING_NEAR - 1.5f && d <= SLING_FAR && aimable(g, m.target) && stone_ok(g, to)) {
    if (!arc_free(g, m, to)) {                          // behind a wall: it looks for a better place
      m.cd = 20;
      m.strafe_t = 60;
    } else {
      phase(m, SLING_SWING, SLING_T);
      m.vx = m.vz = 0.0f;
      ev_sound(g, SND_SLING_SWING, m.pos);
      return;
    }
  }
  if (m.strafe_t > 0) m.strafe_t--;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d < SLING_NEAR && d > 1e-3f && m.strafe_t == 0) {   // too near: backing off (a wall stops it: then it slips along it)
    dvx = (m.pos.x - to.x) / d * spd;
    dvz = (m.pos.z - to.z) / d * spd;
    move(g, m, dvx, dvz, 0.2f, false);
    face_to(m, to, 6.0f);
  } else {
    if (d > SLING_FAR - 2.5f || m.target < 0 || m.strafe_t > 0) steer(g, m, to, spd, &dvx, &dvz);
    move(g, m, dvx, dvz, 0.2f, d > SLING_FAR - 2.5f);
    if (m.target >= 0 && d <= SLING_FAR - 2.5f) face_to(m, to, 6.0f);
  }
  touch(g, m, m.dmg * 0.3f, 3.0f, 60);
}

void shard(Game& g, Monster& m, int k) {
  if (m.state != SHARD_AIM && m.state != SHARD_DART) pick_target(g, m, k);
  m.fly += (SHARD_HOVER + 0.1f * d_sin((float)(g.tick + (unsigned)k * 11u) * 0.08f) - m.fly) * 0.12f;
  const float spd = m.speed * slow_of(m);
  if (m.state == SHARD_AIM || m.state == SHARD_DART) {   // (its lane is where it was marked: the others that jostle it do not move it)
    m.pos.x = m.chain[0].x + d_sin(m.el_yaw) * m.el_run;
    m.pos.z = m.chain[0].z + d_cos(m.el_yaw) * m.el_run;
  }
  if (m.state == SHARD_AIM) {
    brace(m);
    m.vx = m.vz = 0.0f;
    face_yaw(m, m.el_yaw, 12.0f);
    if (--m.state_t > 0) return;
    phase(m, SHARD_DART, (int)(m.el_len / SHARD_SPEED * 60.0f) + 10);
    m.hitmask = 0;
    ev_sound(g, SND_SHARD_DART, m.pos);
    return;
  }
  if (m.state == SHARD_DART) {
    brace(m);
    const Vec3 d = dir_yaw(m.el_yaw);
    const float step = fminf(SHARD_SPEED * DT, m.el_len - m.el_run), nx = m.pos.x + d.x * step, nz = m.pos.z + d.z * step;
    const bool stop = !level_body_ok(&g.L, nx, nz, 0.0f, monster_r(m) * 0.8f, PL_STEP, BODY_FLY) || level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(nx, 0.7f, nz));
    if (!stop) {
      m.pos.x = nx;
      m.pos.z = nz;
      m.vx = d.x * SHARD_SPEED;
      m.vz = d.z * SHARD_SPEED;
    }
    m.el_run += step;
    const uint8_t skip = spared(g);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || (((m.hitmask | skip) >> j) & 1u) || p.pos.y > m.fly + 0.4f || dist2d(p.pos, m.pos) > SHARD_HALF + PL_R) continue;   // (as wide as its lane)
      m.hitmask |= (uint8_t)(1u << j);
      hurt_player(g, j, m.dmg, m.pos - d, 1.5f);
    }
    if (!stop && m.el_run < m.el_len - 1e-3f && --m.state_t > 0) return;
    m.cd = (int)((float)110 / shoot_scale(g)) + 10 * (k % 5);
    m.vx = m.vz = 0.0f;
  }
  m.state = SHARD_ORBIT;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float dx = m.pos.x - to.x, dz = m.pos.z - to.z, d = sqrtf(dx * dx + dz * dz);
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target < 0 || d > SHARD_RING + 2.0f) {
    steer(g, m, to, spd, &dvx, &dvz);
    m.strafe = yaw_of(dx, dz);                          // (it joins the ring where it comes in)
  } else {
    m.strafe = d_wrap_pi(m.strafe + 1.1f * DT);         // its place in the ring, turning
    const Vec3 p = to + dir_yaw(m.strafe) * SHARD_RING;
    const float ex = p.x - m.pos.x, ez = p.z - m.pos.z, e = sqrtf(ex * ex + ez * ez);
    if (e > 0.05f) {
      const float k2 = fminf(1.0f, e * 2.0f) * spd * 1.3f / e;
      dvx = ex * k2;
      dvz = ez * k2;
    }
    // Its dart across the ring, through its hero: one at a time on the same one.
    bool other = false;
    for (int q = 0; q < MAX_MONSTERS && m.cd == 0; ++q)
      other |= q != k && g.mo[q].alive && g.mo[q].type == MO_SCHEGGIA && g.mo[q].target == m.target && (g.mo[q].state == SHARD_AIM || g.mo[q].state == SHARD_DART);
    if (m.cd == 0 && !other && d > 1.6f && d < SHARD_RING + 0.8f && aimable(g, m.target) && !marked_at(g, to) &&
        !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) {
      const float yaw = yaw_to(m, to);
      bool wall;
      const float len = lane_free(g, m.pos, yaw, monster_r(m), SHARD_LEN, true, &wall);
      if (len > d && clear_of_blows(g, m.pos, yaw, len, SHARD_HALF)) {
        lane_mark(g, m.pos, yaw, len, SHARD_HALF, SHARD_WIND, (int)(len / SHARD_SPEED * 60.0f) + 4);
        m.chain[0] = v3(m.pos.x, 0.0f, m.pos.z);
        m.el_yaw = yaw;
        m.el_len = len;
        m.el_run = 0.0f;
        phase(m, SHARD_AIM, SHARD_WIND);
        m.vx = m.vz = 0.0f;
        return;
      }
      m.cd = 12;
    }
  }
  move(g, m, dvx, dvz, 0.15f, false);
  if (m.target >= 0) face_to(m, to, 6.0f);
}

void colossus(Game& g, Monster& m, int k) {
  if (m.state != COL_RAISE && m.state != COL_CRACK) pick_target(g, m, k);
  if (pound_step(g, m, m.dmg)) return;
  if (m.state == COL_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.cd = (int)((float)COL_CD / shoot_scale(g));
  }
  m.state = COL_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && m.cd == 0 && d <= POUND_NEAR + 2.0f && !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z)) &&
      begin_pound(g, m, m.target, 1)) return;
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R + 0.3f) steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch(g, m, m.dmg * COL_TOUCH_K, 4.0f, 60);
}

void colossus_defeated(Game& g, const Monster& m) {
  if (m.elite) return;                                  // (the mini-boss: the map is won)
  burst(g, m.pos + v3(0, 0.8f, 0), 10, PC_SNOW, 4.0f);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + m.yaw;
    const Vec3 p = v3(m.pos.x + d_sin(a) * 0.7f, 0.0f, m.pos.z + d_cos(a) * 0.7f);
    if (level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, 0.3f, PL_STEP, BODY_FLY)) monster_spawn(g, MO_SCHEGGIA, true, &p);
  }
}

// --- mini-bosses -------------------------------------------------------------------------------------------------------

void skater_king(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_PATTINATORE, 2, true, false, 0);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.el_act == EM_THREE_PASSES) {
    if (m.state == SKATE_CROUCH || m.state == SKATE_PASS) {
      if (pass_step(g, m, m.dmg)) return;
      elite_part(g, m);
      elite_target(g, m, k);
      // The next pass, at its target where it is now; at the end of the third (or if it cannot) out of breath.
      if (m.el_swarm < PASSES && m.target >= 0 && begin_pass(g, m, m.target)) {
        m.el_swarm++;
        return;
      }
      phase(m, SKATE_REST, PANT_T);
      return;
    }
    move(g, m, 0.0f, 0.0f, 0.1f, false);
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)KING_CD / shoot_scale(g));
  }
  m.state = SKATE_GLIDE;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.el_cd <= 0 && m.target >= 0 && d <= PASS_FAR + 1.0f && walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false) && begin_pass(g, m, m.target)) {
    m.el_act = EM_THREE_PASSES;
    m.el_t = 0;
    m.el_swarm = 1;
    m.strafe_t = 0;
    return;
  }
  m.strafe_t = m.el_cd <= 0 && m.target >= 0 && d < PASS_FAR ? m.strafe_t + 1 : 0;
  if (m.strafe_t > NOOK_T) {                           // no pass can reach them: up to them, and a turn on himself
    if (begin_spin(g, m, m.target)) {
      m.el_act = EM_THREE_PASSES;
      m.el_t = 0;
      m.el_swarm = PASSES;
      m.strafe_t = 0;
      return;
    }
    float dvx = 0.0f, dvz = 0.0f;
    if (d > SPIN_R * 0.7f) elite_steer(g, m, to, m.speed * elite_slow(m), &dvx, &dvz);
    move(g, m, dvx, dvz, 0.12f, true);
  } else {
    glide(g, m, k, to, m.speed * elite_slow(m));
  }
  touch(g, m, m.dmg * SKATE_TOUCH_K, 5.0f, 60);
}

void great_slinger(Game& g, Monster& m, int k) {
  if (m.el_act != EM_SLIP) elite_target(g, m, k);
  elite_thirds(g, m, MO_SCHEGGIA, 4, false, true, SWARM_CAP + 4);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const float spd = m.speed * elite_slow(m);
  if (m.el_act == EM_ROW) {                            // the sling turns, then a stone every ROW_EVERY frames where its hero is
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if (--m.state_t > 0) return;
    if (m.el_swarm < ROW_N) {
      if (aimable(g, m.target)) {
        const Vec3 t = g.pl[m.target].pos;
        m.yaw = yaw_to(m, t);
        if (stone_ok(g, t)) sling(g, m, v3(t.x, 0.0f, t.z), m.dmg);
      }
      m.el_swarm++;
      phase(m, SLING_SWING, ROW_EVERY);
      return;
    }
    // The row is over: it slips away from whoever is nearest.
    float yaw = 0.0f;
    if (m.target >= 0 && way_off(g, m, g.pl[m.target].pos, 6.0f, &yaw)) {
      m.el_act = EM_SLIP;
      m.el_yaw = yaw;
      phase(m, SLING_REST, 40);
      return;
    }
    m.el_act = EM_NONE;
    m.el_cd = (int)(150.0f / shoot_scale(g));
  }
  if (m.el_act == EM_SLIP) {
    const Vec3 d = dir_yaw(m.el_yaw);
    move(g, m, d.x * spd * 3.0f, d.z * spd * 3.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.08f, 0), PK_SNOW, PC_SNOW, v3(0, 0.6f, 0), 0.6f, 14);
    if (--m.state_t > 0) return;
    elite_part(g, m);
    m.el_act = EM_NONE;
    m.el_cd = (int)(110.0f / shoot_scale(g));
  }
  m.state = SLING_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  const bool clear = m.target < 0 || arc_free(g, m, to);
  if (m.el_cd <= 0 && m.target >= 0 && d <= SLING_FAR + 1.0f && clear && aimable(g, m.target)) {
    m.el_act = EM_ROW;
    m.el_t = 0;
    m.el_swarm = 0;
    phase(m, SLING_SWING, SLING_T + 10);
    m.vx = m.vz = 0.0f;
    ev_sound(g, SND_SLING_SWING, m.pos);
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > SLING_FAR - 3.0f || (!clear && d > 2.5f)) elite_steer(g, m, to, spd, &dvx, &dvz);
  else if (d < 3.5f && d > 1e-3f) {
    dvx = (m.pos.x - to.x) / d * spd;
    dvz = (m.pos.z - to.z) / d * spd;
  }
  move(g, m, dvx, dvz, 0.2f, false);
  if (m.target >= 0) face_to(m, to, 6.0f);
  touch(g, m, m.dmg * 0.4f, 5.0f, 60);
}

float cassini_hurt(const Game& g, const Monster& m, float dmg) {
  (void)g;
  return m.elite && m.el_len > 0.5f ? dmg * SHED_HURT : dmg;
}

void cassini(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_SCHEGGIA, 3, false, true, SWARM_CAP + 3);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const bool shed = m.el_len > 0.5f;
  if (m.el_act == EM_FAN_CRACKS) {
    if (pound_step(g, m, m.dmg)) return;
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)CASSINI_CD * (shed ? 0.7f : 1.0f) / shoot_scale(g));
  }
  if (m.el_act == EM_SHED) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if ((m.state_t % 8) == 0) burst(g, m.pos + v3(0, 1.0f, 0), 4, PC_SNOW, 3.0f);
    if (--m.state_t > 0) return;
    m.el_len = 1.0f;
    m.el_act = EM_NONE;
    burst(g, m.pos + v3(0, 1.0f, 0), 16, PC_SNOW, 5.0f);
    add_shake(g, 0.3f);
    ev_sound(g, SND_COL_SHED, m.pos);
  }
  if (!shed && m.hp < m.hp_max * 0.5f && m.el_act == EM_NONE) {
    m.el_act = EM_SHED;
    phase(m, COL_SHED, SHED_T);
    m.vx = m.vz = 0.0f;
    ev_sound(g, SND_COL_RAISE, m.pos);
    return;
  }
  m.state = COL_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), r = monster_r(m), spd = m.speed * CASSINI_WALK * elite_slow(m) * (m.el_len > 0.5f ? SHED_SPEED : 1.0f);
  const bool nook = stuck(m, d);
  if (m.el_cd <= 0 && m.target >= 0 && (d <= POUND_NEAR + 2.5f || nook) && (nook || !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) &&
      begin_pound(g, m, m.target, 3)) {
    m.el_act = EM_FAN_CRACKS;
    m.el_t = 0;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R + 0.2f) elite_steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch(g, m, m.dmg * COL_TOUCH_K, 6.0f, 90);
}

}  // namespace saturno

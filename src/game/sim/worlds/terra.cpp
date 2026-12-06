// The Earth: its monsters (scorpion, terracotta archer, scarabs, terracotta warrior), their
// mini-bosses (royal scorpion, terracotta general, golden scarab) and the boss, the giant Gladiator
// of the Colosseum. Behaviors from 0.4: runner, shooter, swarm, big one; since 0.5.1 the gladiator
// walks, chases and fights (sweep, charge, crack, javelins); the mini-bosses since 0.6.
// Their rows are in MONS and BOSSES (worlds/registry.cpp); what they share with the monsters of the
// other planets is in monsters.cpp (namespace mon, monsters_int.h).
#include "game/sim/worlds/terra.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"
#include <string.h>

namespace terra {

using namespace mon;

// --- monsters -------------------------------------------------------------------------------------

void scorpion(Game& g, Monster& m, int k) {
  const float r = monster_r(m);
  pick_target(g, m, k);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  float dvx = 0.0f, dvz = 0.0f;
  switch (m.state) {
    case S_APPROACH: {
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      if (d > r + PL_R) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      touch_damage(g, m, m.dmg * 0.55f, 4.0f, 48);
      if (m.target >= 0 && m.cd == 0 && d < 7.0f && d > 1.4f && walk_clear(g, m.pos, to, r * 0.9f, false)) {
        m.state = S_WINDUP;
        m.state_t = 32;
        ev_sound(g, SND_SCORPION, m.pos);
      }
      break;
    }
    case S_WINDUP:
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 7) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, rng_vec(g, 1.0f, 0.6f, 0.0f, 1.0f), 0.6f, 16);
      if (--m.state_t <= 0) {
        m.state = S_CHARGE;
        m.state_t = 66;
        m.cdx = d_sin(m.yaw);
        m.cdz = d_cos(m.yaw);
        m.hitmask = 0;
      }
      break;
    case S_CHARGE: {
      const float want = 9.5f * slow;
      m.vx = m.cdx * want;
      m.vz = m.cdz * want;
      const float moved = move(g, m, m.vx, m.vz, 1.0f, false);
      if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, v3(-m.cdx, 0.5f, -m.cdz), 0.7f, 14);
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!p.active || !p.alive || ((m.hitmask >> j) & 1u) || p.pos.y > 0.9f) continue;
        if (dist2d(p.pos, m.pos) > r + PL_R + 0.15f) continue;
        m.hitmask |= (uint8_t)(1u << j);
        hurt_player(g, j, m.dmg, m.pos - v3(m.cdx, 0, m.cdz), 7.0f);
        add_shake(g, 0.12f);
      }
      if (moved < want * DT * 0.4f) {          // against an obstacle: stays stunned
        m.state = S_RECOVER;
        m.state_t = 50;
        m.vx = m.vz = 0.0f;
        burst(g, m.pos + v3(m.cdx * 0.5f, 0.6f, m.cdz * 0.5f), 6, PC_EARTH, 2.5f);
        add_shake(g, 0.06f);
      } else if (--m.state_t <= 0) {
        m.state = S_RECOVER;
        m.state_t = 24;
      }
      break;
    }
    default:
      move(g, m, 0.0f, 0.0f, 0.25f, false);
      if (--m.state_t <= 0) {
        m.state = S_APPROACH;
        m.cd = (int)(90.0f / shoot_scale(g));
      }
      break;
  }
}

namespace {

// Terracotta archer (shooter, since 0.5.1 in place of the llama): keeps its distance walking
// sideways; with the target in range (it sees it even over low walls, crates and boulders) it
// kneels and draws the bow for ARCHER_DRAW_FRAMES following it with the aim (m.cdx, m.cdz: the last
// point seen), then looses slow lobbed arrows toward where the target is going: its position plus
// the velocity times ARCHER_LEAD times the flight time, within range. A red circle marks where each
// arrow will land. One shot out of two (m.hitmask, bit 0) is a burst of 3 arrows: the other two
// ARCHER_SPREAD meters to the side, across the archer-target line. After the shot it stays
// kneeling for ARCHER_REST_FRAMES.
const float ARCHER_RANGE = 9.5f, ARCHER_NEAR = 4.5f, ARROW_R = 0.8f, ARCHER_LEAD = 0.7f, ARCHER_SPREAD = 1.5f;

float arrow_time(float d) { return clampf(0.85f + 0.025f * d, 0.9f, 1.1f); }   // in flight 0.9 to 1.1 s

void launch_arrow(Game& g, const Monster& m, Vec3 from, Vec3 dest) {
  lob(g, SK_ARROW, -1, from, dest, arrow_time(dist2d(dest, from)), m.dmg, ARROW_R, ARROW_R);
}

void shoot_arrow(Game& g, Monster& m) {
  const Vec3 from = m.pos + dir_yaw(m.yaw) * ARCHER_NOCK_Z + v3(0, ARCHER_NOCK_Y, 0);
  Vec3 aim = v3(m.cdx, 0.0f, m.cdz), side = dir_yaw(m.yaw);
  if (m.target >= 0 && g.pl[m.target].alive) {           // leading to where it is going
    const Player& t = g.pl[m.target];
    const float lead = arrow_time(dist2d(t.pos, from)) * ARCHER_LEAD;
    aim = v3(t.pos.x + t.vx * lead, 0.0f, t.pos.z + t.vz * lead);
    const float d = dist2d(t.pos, m.pos);
    if (d > 1e-3f) side = v3((t.pos.x - m.pos.x) / d, 0.0f, (t.pos.z - m.pos.z) / d);
  }
  const float ax = aim.x - m.pos.x, az = aim.z - m.pos.z, da = sqrtf(ax * ax + az * az);
  if (da > ARCHER_RANGE) aim = v3(m.pos.x + ax * (ARCHER_RANGE / da), 0.0f, m.pos.z + az * (ARCHER_RANGE / da));
  launch_arrow(g, m, from, aim);
  if (m.hitmask & 1u) {                                  // burst: two more arrows at the sides
    side = v3(-side.z * ARCHER_SPREAD, 0.0f, side.x * ARCHER_SPREAD);
    launch_arrow(g, m, from, aim + side);
    launch_arrow(g, m, from, aim - side);
  }
  m.hitmask ^= 1u;
  ev_sound(g, SND_BOW, m.pos);
  m.cd = (int)(110.0f * (0.8f + 0.4f * rng_f(g)) / shoot_scale(g));
  m.state = S_RECOVER;
  m.state_t = ARCHER_REST_FRAMES;
  m.sq_v -= 1.5f;
}

}  // namespace

void archer(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  bool los = false;
  float d = 99.0f;
  if (m.target >= 0) {
    const Player& t = g.pl[m.target];
    d = dist2d(t.pos, m.pos);
    if (--m.los_t <= 0) {
      m.los_t = 6;
      m.los = !level_blocked(&g.L, m.pos + v3(0, 1.35f, 0), t.pos + v3(0, 1.2f, 0));
    }
    los = m.los;
  }
  if (m.windup > 0) {                  // kneeling, draws the bow following the target
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) {
      m.cdx = g.pl[m.target].pos.x;
      m.cdz = g.pl[m.target].pos.z;
    }
    face_to(m, v3(m.cdx, 0.0f, m.cdz), 8.0f);
    if (--m.windup == 0) shoot_arrow(g, m);
    return;
  }
  if (m.state == S_RECOVER) {          // gets back up
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t <= 0) m.state = S_APPROACH;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  const float spd = m.speed * slow;
  if (m.target >= 0 && los && d <= ARCHER_RANGE + 1.0f) {
    const Player& t = g.pl[m.target];
    const float ux = (t.pos.x - m.pos.x) / fmaxf(d, 1e-3f), uz = (t.pos.z - m.pos.z) / fmaxf(d, 1e-3f);
    if (--m.strafe_t <= 0) { m.strafe = -m.strafe; m.strafe_t = 50 + (int)(rng_next(g) % 60u); }
    if (d < ARCHER_NEAR) {             // too close: back off
      dvx = -ux * spd * 0.85f;
      dvz = -uz * spd * 0.85f;
    } else {                           // sideways, and a bit forward if at the edge of range
      const float in = d > ARCHER_RANGE - 1.5f ? 0.4f : 0.0f;
      dvx = (-uz * m.strafe * 0.7f + ux * in) * spd;
      dvz = (ux * m.strafe * 0.7f + uz * in) * spd;
    }
    move(g, m, dvx, dvz, 0.2f, false);
    face_to(m, t.pos, 6.0f);
    if (m.cd == 0 && d <= ARCHER_RANGE && d >= 2.0f) {
      m.windup = ARCHER_DRAW_FRAMES;
      m.cdx = t.pos.x;
      m.cdz = t.pos.z;
      m.reveal = ARCHER_DRAW_FRAMES + 40;      // in tall grass it shows itself while aiming
    }
  } else {
    steer(g, m, goal_of(g, m), spd * 0.85f, &dvx, &dvz);
    move(g, m, dvx, dvz, 0.2f, true);
  }
}

void scarab(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  m.fly = 1.15f + 0.12f * d_sin((float)g.tick * 0.2f + (float)k);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  steer(g, m, to, m.speed * slow, &dvx, &dvz);
  // Sideways zigzag.
  const float z = 0.6f * d_sin((float)g.tick * 0.15f + (float)k * 1.3f);
  const float l = sqrtf(dvx * dvx + dvz * dvz);
  if (l > 1e-3f) {
    const float px = -dvz / l, pz = dvx / l;
    dvx += px * z * m.speed;
    dvz += pz * z * m.speed;
  }
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd == 0)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive) continue;
      const float d = dist2d(p.pos, m.pos);
      if (d > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
      hurt_player(g, j, m.dmg, m.pos, 2.0f);
      ev_sound(g, SND_SCARAB, m.pos);
      m.cd = 50;
      if (d > 1e-3f) {
        m.kx -= (p.pos.x - m.pos.x) / d * 4.0f;
        m.kz -= (p.pos.z - m.pos.z) / d * 4.0f;
      }
      break;
    }
}

void warrior(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  float dvx = 0.0f, dvz = 0.0f;
  switch (m.state) {
    case S_APPROACH: {
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      if (d > monster_r(m) + PL_R + 0.1f) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.15f, true);
      if (m.target >= 0 && m.cd == 0 && d < 1.9f) {
        m.state = S_WINDUP;
        m.state_t = 30;
        ev_sound(g, SND_WARRIOR, m.pos);
      }
      break;
    }
    case S_WINDUP:
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 5.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t <= 0) {
        const Vec3 f = dir_yaw(m.yaw);
        for (int j = 0; j < MAX_PLAYERS; ++j) {
          const Player& p = g.pl[j];
          if (!p.active || !p.alive || p.pos.y > 1.4f) continue;
          const Vec3 d = v3(p.pos.x - m.pos.x, 0.0f, p.pos.z - m.pos.z);
          const float dl = length(d);
          if (dl > 2.3f + PL_R) continue;
          if (dl > 0.3f && dot(d * (1.0f / dl), f) < 0.34f) continue;     // about 140 degrees ahead
          hurt_player(g, j, m.dmg, m.pos, 9.0f);
        }
        burst(g, m.pos + f * 1.2f + v3(0, 0.6f, 0), 6, PC_STONE, 3.0f);
        add_shake(g, 0.2f);
        m.state = S_RECOVER;
        m.state_t = 30;
        m.cd = (int)(70.0f / shoot_scale(g));
        m.sq_v -= 3.0f;
      }
      break;
    default:
      move(g, m, 0.0f, 0.0f, 0.2f, false);
      if (--m.state_t <= 0) m.state = S_APPROACH;
      break;
  }
}

// --- mini-bosses (0.6) ----------------------------------------------------------------------------
//
// The giant versions that end the maps of the Earth (what they all share: monsters.cpp):
//  - royal scorpion: the charge along a lane (MK_LANE) and, after each one, the tail slam on the
//    ring around itself (MK_LOB); at half health, once, three scorpions;
//  - terracotta general: the halberd swing on half a turn (MK_SWEEP); at 2/3 and at 1/3 of its
//    health two archers;
//  - golden scarab: it flies and stings like the scarabs, and dives along a lane through the
//    players (MK_LANE); every ten seconds four scarabs, if fewer than eight monsters are around.

namespace {

const int EL_CHARGE_WIND = 40, EL_SLAM_WIND = 36, EL_SWING_WIND = 36, EL_DIVE_WIND = 42;
const float EL_CHARGE_SPEED = 9.5f, EL_CHARGE_MAX = 11.0f, EL_DIVE_SPEED = 11.5f, EL_DIVE_MAX = 12.0f;
const int EL_SWARM_CAP = 8, EL_DIVE_PAUSE = 210;
const int EL_STUCK_FRAMES = 40;       // royal scorpion: this long near a target it cannot touch, then the tail slam

}  // namespace

// Royal scorpion.
void royal_scorpion(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {          // at half health, once
    m.calls |= 1u;
    elite_call(g, m, MO_SCORPIONE, 3, false);
  }
  if (m.el_act == EM_SLAM) {                               // tail slam: the ring around it fills, then the blow
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (++m.el_t < EL_SLAM_WIND) return;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || p.pos.y > 1.0f) continue;
      if (dist2d(p.pos, m.pos) > ELITE_SLAM_R + PL_R * 0.5f) continue;
      hurt_player(g, j, m.dmg, m.pos, 8.0f);
    }
    for (int j = 0; j < 12; ++j) {
      const float a = D_TWO_PI * (float)j / 12.0f;
      puff(g, m.pos + v3(d_cos(a) * 1.2f, 0.2f, d_sin(a) * 1.2f), PK_PUFF, PC_SAND, v3(d_cos(a) * 5.0f, 0.6f, d_sin(a) * 5.0f), 1.3f, 24);
    }
    marker_new(g, MK_BLAST, v3(m.pos.x, 0.0f, m.pos.z), ELITE_SLAM_R, 12);
    add_shake(g, 0.3f);
    ev_sound(g, SND_SLAM, m.pos);
    m.sq_v -= 3.0f;
    m.el_act = EM_NONE;
    m.state = S_RECOVER;
    m.state_t = 34;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  switch (m.state) {
    case S_APPROACH: {
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
      const float moved = move(g, m, dvx, dvz, 0.2f, true);
      touch_damage(g, m, m.dmg * 0.55f, 4.0f, 48);
      // (0.6) Near its target but it cannot get to touch it (behind a low wall, on a block, in a
      // corner too narrow for it), and no room for a charge: after standing there for a while,
      // the tail slam, which reaches all around.
      const bool stuck = m.target >= 0 && d > r + PL_R + 0.15f && d < ELITE_SLAM_R - 0.2f && moved < 0.01f;
      m.el_t = stuck ? (m.el_t < 200 ? m.el_t + 1 : 200) : 0;
      if (stuck && m.el_t >= EL_STUCK_FRAMES && m.cd == 0) {
        m.el_act = EM_SLAM;
        m.el_t = 0;
        marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), ELITE_SLAM_R, EL_SLAM_WIND);
        ev_sound(g, SND_BOSS_SWEEP_WARN, m.pos);
        break;
      }
      if (m.target >= 0 && m.cd == 0 && d < 9.0f && d > 2.0f) {
        const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
        bool wall;
        const float free = lane_free(g, m.pos, yaw, r, EL_CHARGE_MAX, false, &wall);
        if (free >= d - (r + PL_R + 0.3f) && free >= 2.0f) {       // the way to the target is clear: it charges
          const float len = fminf(free, clampf(d + 3.0f, 6.0f, EL_CHARGE_MAX));
          lane_begin(g, m, yaw, len, EL_CHARGE_SPEED, EL_CHARGE_WIND, wall && free <= len + 0.5f);
          m.state = S_WINDUP;
          m.state_t = EL_CHARGE_WIND;
          ev_sound(g, SND_SCORPION, m.pos);
        }
      }
      break;
    }
    case S_WINDUP:
      face_yaw(m, m.el_yaw, 8.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 7) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, rng_vec(g, 1.5f, 0.6f, 0.0f, 1.5f), 0.9f, 16);
      if (--m.state_t <= 0) {
        m.state = S_CHARGE;
        m.state_t = 0;
        m.yaw = m.el_yaw;
        m.cdx = d_sin(m.yaw);
        m.cdz = d_cos(m.yaw);
      }
      break;
    case S_CHARGE:
      if ((++m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_SAND, v3(-m.cdx, 0.5f, -m.cdz), 1.1f, 16);
      if (lane_run(g, m, EL_CHARGE_SPEED * slow, m.dmg, monster_h(m))) {
        m.el_act = EM_SLAM;                                // after every charge, the tail slam
        m.el_t = 0;
        marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), ELITE_SLAM_R, EL_SLAM_WIND);
        ev_sound(g, SND_BOSS_SWEEP_WARN, m.pos);
      }
      break;
    default:
      move(g, m, 0.0f, 0.0f, 0.25f, false);
      if (--m.state_t <= 0) {
        m.state = S_APPROACH;
        m.cd = (int)(100.0f / shoot_scale(g));
      }
      break;
  }
}

// Terracotta general.
void general(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {                                   // at 2/3 and at 1/3 of its health: two archers
    elite_call(g, m, MO_ARCIERE, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
  }
  float dvx = 0.0f, dvz = 0.0f;
  switch (m.state) {
    case S_APPROACH: {
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.15f, true);
      // (0.6) Only with nothing between the halberd and the target (the blow below asks the same):
      // with a tree or a statue in between it keeps coming, around it, instead of swinging at it
      // from there for ever.
      if (m.target >= 0 && m.cd == 0 && d < ELITE_SWEEP_R - 0.4f && !level_blocked(&g.L, m.pos + v3(0, 1.2f, 0), player_chest(g.pl[m.target]))) {
        m.state = S_WINDUP;
        m.state_t = EL_SWING_WIND;
        m.el_yaw = d > 0.2f ? yaw_of(to.x - m.pos.x, to.z - m.pos.z) : m.yaw;
        m.hitmask = 0;
        Marker* mk = marker_new(g, MK_SWEEP, v3(m.pos.x, 0.0f, m.pos.z), ELITE_SWEEP_R, EL_SWING_WIND + 10);
        if (mk) {
          mk->yaw = m.el_yaw;
          mk->len = ELITE_SWEEP_HALF;
          mk->fire_at = EL_SWING_WIND;
        }
        ev_sound(g, SND_WARRIOR, m.pos);
      }
      break;
    }
    case S_WINDUP:
      face_yaw(m, m.el_yaw, 7.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t <= 0) {
        m.yaw = m.el_yaw;
        const Vec3 f = dir_yaw(m.yaw);
        for (int j = 0; j < MAX_PLAYERS; ++j) {
          const Player& p = g.pl[j];
          if (!p.active || !p.alive || ((m.hitmask >> j) & 1u) || p.pos.y > 2.4f) continue;
          const float dx = p.pos.x - m.pos.x, dz = p.pos.z - m.pos.z, dl = sqrtf(dx * dx + dz * dz);
          if (dl > ELITE_SWEEP_R + PL_R) continue;
          if (dl > 0.5f && fabsf(d_wrap_pi(yaw_of(dx, dz) - m.yaw)) > ELITE_SWEEP_HALF + PL_R / dl) continue;
          if (level_blocked(&g.L, m.pos + v3(0, 1.2f, 0), player_chest(p))) continue;     // behind a wall or a statue
          m.hitmask |= (uint8_t)(1u << j);
          hurt_player(g, j, m.dmg, m.pos, 10.0f);
        }
        for (int j = 0; j < 7; ++j) {                      // dust along the arc of the halberd
          const Vec3 d = dir_yaw(m.yaw + ELITE_SWEEP_HALF * ((float)j / 3.0f - 1.0f));
          puff(g, m.pos + d * (ELITE_SWEEP_R - 0.4f) + v3(0, 0.3f, 0), PK_PUFF, PC_SAND, d * 2.5f + v3(0, 0.6f, 0), 1.0f, 22);
        }
        burst(g, m.pos + f * 1.8f + v3(0, 0.6f, 0), 6, PC_STONE, 3.0f);
        add_shake(g, 0.25f);
        ev_sound(g, SND_BOSS_SWEEP, m.pos);
        m.state = S_RECOVER;
        m.state_t = 36;
        m.cd = (int)(80.0f / shoot_scale(g));
        m.sq_v -= 3.0f;
      }
      break;
    default:
      move(g, m, 0.0f, 0.0f, 0.2f, false);
      if (--m.state_t <= 0) m.state = S_APPROACH;
      break;
  }
}

// Golden scarab.
void golden_scarab(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m), hover = 1.15f + ELITE_FLY;
  pick_target(g, m, k);
  if (--m.el_swarm <= 0) {                                 // every ten seconds a swarm, if there is room
    m.el_swarm = ELITE_SWARM_EVERY;
    if (count_monsters(g) < EL_SWARM_CAP) elite_call(g, m, MO_SCARABEO, 4, true);
  }
  if (m.el_act == EM_DIVE) {
    if (++m.el_t <= EL_DIVE_WIND) {                        // it hovers higher, turned along the lane
      face_yaw(m, m.el_yaw, 9.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      m.fly = hover + 0.5f * (float)m.el_t / (float)EL_DIVE_WIND;
      if (m.el_t == EL_DIVE_WIND) m.yaw = m.el_yaw;
      return;
    }
    m.fly += (0.95f - m.fly) * 0.3f;                       // the dive: low and fast
    if (lane_run(g, m, EL_DIVE_SPEED * slow, m.dmg * 2.0f, m.fly + 0.9f)) {
      m.el_act = EM_NONE;
      m.el_cd = EL_DIVE_PAUSE;
      m.cd = 40;
    }
    return;
  }
  m.fly += (hover + 0.12f * d_sin((float)g.tick * 0.2f + (float)k) - m.fly) * 0.2f;
  // Like the scarabs: towards the target with a zigzag, and it stings whoever it touches.
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  steer(g, m, to, m.speed * slow, &dvx, &dvz);
  const float z = 0.5f * d_sin((float)g.tick * 0.11f + (float)k * 1.3f), l = sqrtf(dvx * dvx + dvz * dvz);
  if (l > 1e-3f) {
    const float px = -dvz / l, pz = dvx / l;
    dvx += px * z * m.speed;
    dvz += pz * z * m.speed;
  }
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd == 0)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive) continue;
      const float d = dist2d(p.pos, m.pos);
      if (d > r + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
      hurt_player(g, j, m.dmg, m.pos, 3.0f);
      ev_sound(g, SND_SCARAB, m.pos);
      m.cd = 50;
      if (d > 1e-3f) {
        m.kx -= (p.pos.x - m.pos.x) / d * 4.0f;
        m.kz -= (p.pos.z - m.pos.z) / d * 4.0f;
      }
      break;
    }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_cd == 0 && m.target >= 0) {
    const Vec3 tp = g.pl[m.target].pos;
    const float d = dist2d(tp, m.pos);
    if (d > 2.5f && d < 10.0f) {
      const float yaw = yaw_of(tp.x - m.pos.x, tp.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, EL_DIVE_MAX, true, &wall);
      if (free >= d) {                                     // nothing between it and the target: it dives through them
        lane_begin(g, m, yaw, fminf(free, d + 4.0f), EL_DIVE_SPEED, EL_DIVE_WIND, false);
        m.el_act = EM_DIVE;
        m.el_t = 0;
        m.vx = m.vz = 0.0f;
        ev_sound(g, SND_SCARAB, m.pos);
      } else {
        m.el_cd = 20;                                      // something in the way: it tries again shortly
      }
    }
  }
}

// --- boss: the giant Gladiator ------------------------------------------------------------------
//
// Since 0.5.1 he walks and fights. He chases the nearest player in play (keeping them for at least
// 3 seconds, unless another one is much closer or is hitting him hard), slower than the heroes; he
// goes around columns, crates and statues with a path field all of his own (half-meter cells where
// he fits with his radius) and if he stays stuck against something he takes a step sideways.
// Between one attack and the next there is a pause in which he walks; the attack is chosen from the
// distance, in turn (never the same one three times in a row):
//  - sweep, up to 3.6 m: the red sector in front of him fills up, then the sword blow;
//  - ground slam, from 3.6 to 9 m: the crack from his feet toward the target;
//  - shield charge, from 5 to 14 m with a clear path: the red lane, then the run; against an
//    obstacle he stays stunned and hits deal more (BOSS_STUN_DMG, in damage_boss);
//  - lobbed javelins from afar (and from 3.6 to 5 m, in turn with the ground slam) and right after
//    a charge: 1, 2 or 3 depending on the phase.
// At 2/3 and at 1/3 of his health he roars (meanwhile he takes little damage) and calls the
// reinforcements from the trapdoors; at every phase he walks faster and prepares attacks quicker.

namespace {

// Health (BossDef::hp, his row in BOSSES): 4200 alone in round 1, times (0.5 + 0.5 per player) and
// times the round (diff_hp). In 0.5 it was 2600 times (0.6 + 0.4 per player): standing still, it
// was over in less than a minute.
const float SPEED[3] = { 2.4f, 2.7f, 3.0f };      // walking (the heroes go at 4.7-5)
const float WIND_K[3] = { 1.0f, 0.85f, 0.72f };   // shorter windups at every phase
const int PAUSE[3] = { 58, 46, 34 };              // pause between attacks (plus up to 17 frames)
const int SWEEP_WIND = 33, SWEEP_HIT = 8, SWEEP_REST = 30;   // sweep: windup, hit, recovery
const int RUSH_WIND = 48, RUSH_REST = 30;         // charge: windup; recovery if he doesn't crash
const int THROW_WIND = 30, THROW_REST = 14;       // javelins: throw, recovery
const int SLAM_WIND = 14, SLAM_REST = 46;         // ground slam: the sword on the ground, recovery
const int SUMMON_AT = 24, SUMMON_FRAMES = 40, ROAR_FRAMES = 70;
const float SWEEP_REACH = 3.6f;                   // target closer than this: sweep
const float SLAM_MAX = 9.0f;
const float RUSH_MIN = 5.0f, RUSH_MAX = 14.0f;    // target at this distance with a clear path: charge
const float RUSH_SPEED = 11.0f;
const float RUSH_OVER = 3.0f, RUSH_LEN = 15.0f;   // the run goes 3 m past the target, at most 15 m...
const float RUSH_WALL = 1.0f;                     // ...and with an obstacle right after, it runs into it
const float STOP_D = 2.4f;                        // doesn't get any closer than this to the target
const int TARGET_KEEP = 180;                      // keeps the target for at least 3 seconds
const int MONSTER_CAP = 10;                       // reinforcements: at most this many monsters on the field

float glad_r(void) { return BOSSES[BOSS_GLADIATORE].r; }      // his body radius (his row in BOSSES)
int stage_of(Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int wind_of(Game& g, int frames) { return (int)((float)frames * WIND_K[stage_of(g)] + 0.5f); }
bool in_play(Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }

void face_toward(Game& g, float yaw, float rate) {
  Boss& b = g.boss;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
}

// --- target ---

void update_target(Game& g) {
  Boss& b = g.boss;
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= 0.985f;     // about 60% less every second
  int near = -1;
  float nd = 1e30f;
  for (int pass = 0; pass < 2 && near < 0; ++pass)                 // first the visible ones (not hidden)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      if (!in_play(g, j) || (pass == 0 && !player_visible_from(g, j, b.pos))) continue;
      const float d = dist2d(g.pl[j].pos, b.pos);
      if (d < nd) { nd = d; near = j; }
    }
  if (b.target_t < 100000) b.target_t++;
  if (!has_target(g)) {
    b.target = near;
    b.target_t = 0;
    return;
  }
  // Whoever hits him hard (at least 120 recently and two and a half times the target) gets chased.
  int to = -1;
  float ha = 120.0f;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (j != b.target && in_play(g, j) && b.aggro[j] > ha && b.aggro[j] > 2.5f * b.aggro[b.target]) {
      ha = b.aggro[j];
      to = j;
    }
  if (to < 0 || b.target_t < 60) {
    to = -1;
    if (near < 0 || near == b.target) return;
    const float td = dist2d(g.pl[b.target].pos, b.pos);
    const bool lost = !player_visible_from(g, b.target, b.pos) && b.target_t >= 30;   // they have hidden
    const bool much = b.target_t >= 60 && nd < td * 0.5f && td - nd > 3.0f;       // another one much closer (after 1 s)
    const bool kept = b.target_t >= TARGET_KEEP && nd < td - 1.5f;                 // after 3 seconds: closer
    if (lost || much || kept) to = near;
  }
  if (to >= 0 && to != b.target) {
    b.target = to;
    b.target_t = 0;
  }
}

// --- attacks ---

void act_begin(Game& g, int act);

void act_end(Game& g) {
  Boss& b = g.boss;
  b.act = BA_NONE;
  b.act_t = 0;
  b.cd = PAUSE[stage_of(g)] + (int)(rng_next(g) % 18u);
  if (b.queued != BA_NONE) {             // javelins right after a charge
    const int q = b.queued;
    b.queued = BA_NONE;
    if (has_target(g)) act_begin(g, q);
  }
}

// Lobbed javelins: the first at the target, the others at the other heroes (or at its sides),
// where they will be shortly; a red circle where they land.
void launch_javelins(Game& g) {
  Boss& b = g.boss;
  const int n = 1 + stage_of(g);
  int who[MAX_PLAYERS], na = 0;
  if (has_target(g)) who[na++] = b.target;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (j != b.target && in_play(g, j)) who[na++] = j;
  if (na == 0) return;
  const Vec3 start = boss_javelin_start(b);
  for (int k = 0; k < n; ++k) {
    const Player& p = g.pl[who[k % na]];
    Vec3 dest = p.pos + v3(p.vx * 0.6f, 0.0f, p.vz * 0.6f);
    if (k >= na) {
      const float ux = p.pos.x - b.pos.x, uz = p.pos.z - b.pos.z, ul = fmaxf(sqrtf(ux * ux + uz * uz), 0.1f);
      const float side = ((k - na) & 1) ? -2.4f : 2.4f;
      dest.x -= uz / ul * side;
      dest.z += ux / ul * side;
    }
    dest = dest + rng_vec(g, 0.8f, 0.0f, 0.0f, 0.8f);
    const float T = 1.0f + 0.12f * rng_f(g);
    if (!lob(g, SK_JAVELIN, -2, start, dest, T, 18.0f * diff_dmg(g), 0.22f, 1.4f)) break;
  }
  b.sq_v -= 1.5f;
}

// Ground slam: the sword on the ground and the crack (one, three in the last phase) from his feet
// toward the target; the pointed stones sprout first near him and then gradually farther away.
void start_slam(Game& g) {
  Boss& b = g.boss;
  const int lines = b.stage >= 2 ? 3 : 1;
  const float k = WIND_K[stage_of(g)];
  for (int l = 0; l < lines; ++l) {
    const float a = b.act_yaw + (lines > 1 ? 0.38f * (float)(l - 1) : 0.0f);
    const Vec3 d = dir_yaw(a);
    for (float s = glad_r() + 0.6f; s < 15.0f; s += 0.8f) {
      const Vec3 p = b.pos + d * s;
      int cx, cz;
      if (!level_cell(&g.L, p.x, p.z, &cx, &cz) || level_walk_top(&g.L, cx, cz) >= BLOCK_ALL) break;
      Marker* m = marker_new(g, MK_ROOT, v3(p.x, 0.0f, p.z), 0.75f, 0);
      if (!m) break;
      m->yaw = a;
      m->open_at = b.wind + (int)(s * 0.8f);
      m->fire_at = m->open_at + (int)((34.0f + 1.7f * s) * k);
      m->life = m->fire_at + 28;
    }
  }
  b.sq_v -= 2.0f;
  ev_sound(g, SND_SLASH, b.pos);
}

// Sweep: anyone in the sector in front of him (even only partly) takes the sword blow and flies off.
void sweep_strike(Game& g) {
  Boss& b = g.boss;
  b.face = b.act_yaw;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > 2.4f) continue;
    const float dx = p.pos.x - b.pos.x, dz = p.pos.z - b.pos.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > BOSS_SWEEP_R + PL_R) continue;
    if (dl > 0.5f && fabsf(d_wrap_pi(yaw_of(dx, dz) - b.act_yaw)) > BOSS_SWEEP_HALF + PL_R / dl) continue;
    if (level_blocked(&g.L, b.pos + v3(0, 1.2f, 0), player_chest(p))) continue;   // behind a wall or a statue
    b.hitmask |= (uint8_t)(1u << j);
    hurt_player(g, j, 28.0f * diff_dmg(g), b.pos, 10.0f);
  }
  for (int k = 0; k < 7; ++k) {                 // sand along the arc of the sword
    const float a = b.act_yaw + BOSS_SWEEP_HALF * ((float)k / 3.0f - 1.0f);
    const Vec3 d = dir_yaw(a);
    puff(g, b.pos + d * 3.3f + v3(0, 0.3f, 0), PK_PUFF, PC_SAND, d * 2.5f + v3(0, 0.6f, 0), 1.0f, 22);
  }
  add_shake(g, 0.15f);
  ev_sound(g, SND_BOSS_SWEEP, b.pos);
  b.sq_v -= 1.5f;
}

// Amphorae and crates in front of him when he crashes: they break (the explorer's capsule doesn't).
void smash(Game& g, Vec3 at) {
  int cx, cz;
  if (!level_cell(&g.L, at.x, at.z, &cx, &cz)) return;
  for (int z = cz - 1; z <= cz + 1; ++z)
    for (int x = cx - 1; x <= cx + 1; ++x) {
      if (x < 0 || z < 0 || x >= g.L.W || z >= g.L.H) continue;
      const int k = g.L.dyn_at[z][x];
      if (k < 0 || g.L.dyn[k].type != C_BREAK || g.L.dyn[k].capsule || g.L.dyn[k].hp <= 0.0f) continue;
      if (dist2d(cell_center(&g.L, x, z), at) > 1.3f) continue;
      crate_damage(g, k, 1000.0f, g.boss.pos);
    }
}

// The charge ends against an obstacle: impact, dust, stars; he stays stunned.
void rush_crash(Game& g) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  const Vec3 hit = b.pos + d * (glad_r() + 0.25f);
  smash(g, hit + d * 0.3f);
  burst(g, hit + v3(0, 1.2f, 0), 12, PC_STONE, 4.0f);
  burst(g, hit + v3(0, 2.2f, 0), 6, PC_GOLD, 3.5f);
  for (int k = 0; k < 6; ++k) puff(g, hit + v3(0, 0.5f, 0), PK_PUFF, PC_SAND, rng_vec(g, 2.5f, 0.6f, 1.0f, 2.5f), 1.4f, 30);
  add_shake(g, 0.45f);
  ev_sound(g, SND_BOSS_IMPACT, hit);
  add_float_text(g, v3(b.pos.x, 5.6f, b.pos.z), 0xFFE14D, N_("STORDITO!"));
  b.sq_v -= 3.0f;
  plat_log("boss: carica contro un ostacolo, stordito (fotogramma %u, vita %d)", g.tick, (int)b.hp);
  act_begin(g, BA_STUN);
}

void rush_update(Game& g) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  if (b.act_t < b.wind) {                        // crouches behind the shield and aims at the lane, pawing
    face_toward(g, b.act_yaw, 9.0f);
    if (b.act_t % 8 == 4) puff(g, b.pos + d * 0.5f + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, v3(-d.x * 1.5f, 0.5f, -d.z * 1.5f), 0.8f, 18);
    return;
  }
  if (b.run < b.lane) {
    if (b.act_t == b.wind) b.face = b.act_yaw;
    const float step = fminf(RUSH_SPEED * DT, b.lane - b.run);
    float nx = b.pos.x + d.x * step, nz = b.pos.z + d.z * step;
    level_push_out(&g.L, &nx, &nz, 0.0f, glad_r(), PL_STEP, BODY_WALK | BODY_PIT);
    level_body_guard(&g.L, b.pos.x, b.pos.z, &nx, &nz, 0.0f, glad_r(), PL_STEP, BODY_WALK | BODY_PIT);
    const float moved = sqrtf((nx - b.pos.x) * (nx - b.pos.x) + (nz - b.pos.z) * (nz - b.pos.z));
    b.pos.x = nx;
    b.pos.z = nz;
    b.run += step;
    b.phase = d_wrap_pi(b.phase + moved * 1.7f);
    b.amp = 1.0f;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > 2.0f) continue;
      if (dist2d(p.pos, b.pos) > glad_r() + PL_R + 0.1f) continue;
      b.hitmask |= (uint8_t)(1u << j);
      // Pushed hard sideways, out of the lane, toward the side they were on (and a bit forward).
      const float side = (p.pos.x - b.pos.x) * d.z - (p.pos.z - b.pos.z) * d.x;
      const Vec3 n = side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
      hurt_player(g, j, 25.0f * diff_dmg(g), p.pos - n - d * 0.3f, 16.0f);
      add_shake(g, 0.15f);
    }
    if ((b.act_t & 3) == 0) puff(g, b.pos - d * 0.9f + v3(0, 0.15f, 0), PK_PUFF, PC_SAND, v3(-d.x * 2.0f, 0.8f, -d.z * 2.0f), 1.1f, 20);
    if (b.act_t % 9 == 0) ev_sound(g, SND_BOSS_STEP, b.pos);
    const bool blocked = moved < step * 0.5f;     // something the lane didn't have (should not happen)
    if (b.run >= b.lane - 1e-4f || blocked) {
      b.run = b.lane;
      b.end_t = b.act_t;
      lane_marks_off(g);
      if (b.crash || blocked) rush_crash(g);
      else puff(g, b.pos + d * 1.0f + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, v3(d.x * 2.0f, 0.6f, d.z * 2.0f), 1.5f, 26);
    }
    return;
  }
  if (b.act_t >= b.end_t + RUSH_REST) {          // stopped without crashing: javelins right away
    b.queued = BA_JAVELIN;
    act_end(g);
  }
}

void summon(Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  if (z.nspawn <= 0) return;
  int room = MONSTER_CAP - count_monsters(g);
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  const int scarabs = 2 + np / 2, scorpions = 1 + (g.boss.stage >= 2 ? 1 : 0) + (np >= 3 ? 1 : 0);
  int n = 0;
  for (int k = 0; k < scarabs && room > 0; ++k, --room) n += monster_spawn(g, MO_SCARABEO, true, 0) ? 1 : 0;
  for (int k = 0; k < scorpions && room > 0; ++k, --room) n += monster_spawn(g, MO_SCORPIONE, true, 0) ? 1 : 0;
  plat_log("il gladiatore chiama rinforzi: %d mostri (fotogramma %u)", n, g.tick);
}

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  b.vx = b.vz = 0.0f;                    // stops to get ready
  b.idle_t = 0;
  b.side_t = 0;
  b.check = b.pos;
  b.check_t = 0;
  if (act != BA_SUMMON && act != BA_STUN) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
  const Vec3 tp = has_target(g) ? g.pl[b.target].pos : b.pos + dir_yaw(b.face);
  b.act_yaw = yaw_of(tp.x - b.pos.x, tp.z - b.pos.z);
  const float d = dist2d(tp, b.pos);
  switch (act) {
    case BA_SWEEP: {
      b.wind = wind_of(g, SWEEP_WIND);
      Marker* m = marker_new(g, MK_SWEEP, v3(b.pos.x, 0.0f, b.pos.z), BOSS_SWEEP_R, b.wind + 10);
      if (m) {
        m->yaw = b.act_yaw;
        m->fire_at = b.wind;
      }
      ev_sound(g, SND_BOSS_SWEEP_WARN, b.pos);
      break;
    }
    case BA_RUSH: {
      b.wind = wind_of(g, RUSH_WIND);
      bool wall;
      const float free = lane_free(g, b.pos, b.act_yaw, glad_r(), RUSH_LEN, false, &wall);
      const float want = clampf(d + RUSH_OVER, RUSH_MIN + 2.0f, RUSH_LEN);
      b.crash = wall && free < want + RUSH_WALL;
      b.lane = b.crash ? free : fminf(want, free);
      b.run = 0.0f;
      b.end_t = 0;
      Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), BOSS_LANE_HW, b.wind + (int)(b.lane / RUSH_SPEED * 60.0f) + 30);
      if (m) {
        m->yaw = b.act_yaw;
        m->len = b.lane + glad_r();
        m->fire_at = b.wind;
        m->crash = b.crash;
      }
      ev_sound(g, SND_BOSS_RUSH, b.pos);
      break;
    }
    case BA_JAVELIN: b.wind = wind_of(g, THROW_WIND); break;
    case BA_SLAM: b.wind = wind_of(g, SLAM_WIND); break;
    case BA_STUN: b.wind = BOSS_STUN_FRAMES; break;
    default: b.wind = SUMMON_AT; break;
  }
}

void act_update(Game& g) {
  Boss& b = g.boss;
  b.act_t++;
  switch (b.act) {
    case BA_SWEEP:
      if (b.act_t < b.wind) face_toward(g, b.act_yaw, 9.0f);
      if (b.act_t == b.wind) sweep_strike(g);
      if (b.act_t >= b.wind + SWEEP_HIT + SWEEP_REST) act_end(g);
      break;
    case BA_RUSH:
      rush_update(g);
      break;
    case BA_JAVELIN:
      if (b.act_t < b.wind && has_target(g)) {
        const Vec3 tp = g.pl[b.target].pos;
        face_toward(g, yaw_of(tp.x - b.pos.x, tp.z - b.pos.z), 5.0f);
      }
      if (b.act_t < b.wind) b.sway += 0.06f * d_sin((float)b.act_t * 0.9f);
      if (b.act_t == b.wind) launch_javelins(g);
      if (b.act_t >= b.wind + THROW_REST) act_end(g);
      break;
    case BA_SLAM:
      if (b.act_t < b.wind) face_toward(g, b.act_yaw, 9.0f);
      if (b.act_t == 1) start_slam(g);
      if (b.act_t == b.wind) {
        b.face = b.act_yaw;
        add_shake(g, 0.12f);
      }
      if (b.act_t >= b.wind + SLAM_REST) act_end(g);
      break;
    case BA_STUN:
      b.sway = 0.1f * d_sin((float)b.act_t * 0.21f);
      if (b.act_t >= b.wind) act_end(g);
      break;
    default:                                    // reinforcements
      if (b.act_t == 1) b.sq_v += 2.0f;
      if (b.act_t == b.wind) summon(g);
      if (b.act_t >= SUMMON_FRAMES) act_end(g);
      break;
  }
}

// Attack suited to the distance d from the target at tp (BA_NONE: none for now, keep walking).
int choose_attack(Game& g, float d, Vec3 tp) {
  Boss& b = g.boss;
  const float yaw = yaw_of(tp.x - b.pos.x, tp.z - b.pos.z);
  int a = BA_NONE, alt = BA_NONE;
  if (d <= SWEEP_REACH) {
    if (fabsf(d_wrap_pi(yaw - b.face)) < 2.0f) {     // not right behind him: first he turns
      a = BA_SWEEP;
      alt = BA_SLAM;
    }
  } else if (d < RUSH_MIN) {
    a = (b.alt++ & 1) == 0 ? BA_SLAM : BA_JAVELIN;   // too close to charge, too far for the sword
    alt = a == BA_SLAM ? BA_JAVELIN : BA_SLAM;
  } else {
    bool wall;
    const bool lane = d <= RUSH_MAX && lane_free(g, b.pos, yaw, glad_r(), RUSH_LEN, false, &wall) >= d - (glad_r() + PL_R + 0.3f);
    const bool turn = (b.alt & 1) == 0;              // in turn: the charge and the other attack at this range
    const int other = d <= SLAM_MAX ? BA_SLAM : BA_JAVELIN;
    b.alt++;
    a = lane && turn ? BA_RUSH : other;
    alt = a == BA_RUSH ? other : (lane ? BA_RUSH : (other == BA_SLAM ? BA_JAVELIN : BA_NONE));
  }
  if (a != BA_NONE && a == b.last[0] && a == b.last[1]) a = alt;
  return a;
}

// One walking step toward (dvx, dvz): obstacles push him out and he doesn't walk into the heroes
// (he would crush them against the walls): he stops in front. At every footfall a thud and some sand.
void boss_move(Game& g, float dvx, float dvz, float accel) {
  Boss& b = g.boss;
  b.vx += (dvx - b.vx) * accel;
  b.vz += (dvz - b.vz) * accel;
  const float ox = b.pos.x, oz = b.pos.z;
  float nx = ox + b.vx * DT, nz = oz + b.vz * DT;
  level_push_out(&g.L, &nx, &nz, 0.0f, glad_r(), PL_STEP, BODY_WALK | BODY_PIT);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const Player& p = g.pl[j];
    const float dx = nx - p.pos.x, dz = nz - p.pos.z, dd = sqrtf(dx * dx + dz * dz), min = glad_r() + PL_R;
    if (dd >= min || dd < 1e-4f) continue;
    nx = p.pos.x + dx / dd * min;
    nz = p.pos.z + dz / dd * min;
  }
  level_push_out(&g.L, &nx, &nz, 0.0f, glad_r(), PL_STEP, BODY_WALK | BODY_PIT);
  level_body_guard(&g.L, ox, oz, &nx, &nz, 0.0f, glad_r(), PL_STEP, BODY_WALK | BODY_PIT);
  const float moved = sqrtf((nx - ox) * (nx - ox) + (nz - oz) * (nz - oz));
  b.pos.x = nx;
  b.pos.z = nz;
  const float s0 = d_sin(b.phase);
  b.phase = d_wrap_pi(b.phase + moved * 2.0f);
  const float speed = moved / DT;
  b.amp += ((speed > 0.3f ? clampf(speed / SPEED[0], 0.0f, 1.0f) : 0.0f) - b.amp) * 0.15f;
  const float s1 = d_sin(b.phase);
  if ((s0 < 0.0f) != (s1 < 0.0f) && b.amp > 0.4f) {
    const float side = s1 < 0.0f ? 1.0f : -1.0f;       // the foot going down
    const Vec3 foot = b.pos + v3(d_cos(b.face) * BOSS_HIP_X * side, 0.1f, -d_sin(b.face) * BOSS_HIP_X * side);
    puff(g, foot, PK_PUFF, PC_SAND, v3(0, 0.4f, 0), 0.8f, 16);
    ev_sound(g, SND_BOSS_STEP, b.pos);
  }
}

// Between one attack and the next: walks toward the target (straight if possible, otherwise along
// his path field), turns toward it and, when the pause is over, chooses the attack.
void walk_update(Game& g) {
  Boss& b = g.boss;
  const bool have = has_target(g);
  const Vec3 tp = have ? g.pl[b.target].pos : b.pos;
  const float d = have ? dist2d(tp, b.pos) : 0.0f;
  const float spd = boss_speed(g);
  float mx = 0.0f, mz = 0.0f;
  if (have && d > STOP_D) {
    if (--b.repath <= 0 || (!b.direct && dist2d(b.pos, b.way) < 0.4f)) {
      b.repath = 8;
      const float k = (d - STOP_D) / d;
      b.direct = line_ok(g, b.pos, v3(b.pos.x + (tp.x - b.pos.x) * k, 0.0f, b.pos.z + (tp.z - b.pos.z) * k), glad_r());
      if (!b.direct) {
        if (!g.session.boss_field_ok || dist2d(tp, g.session.boss_goal) > 1.0f || ++g.session.boss_field_t >= 4) {
          g.session.boss_field_t = 0;
          field_build(g, tp);
        }
        const int w = field_way(g, b.pos, &b.way, glad_r());
        if (w == WAY_NONE) b.direct = level_zone_at(&g.L, tp.x, tp.z) == g.zone;   // doesn't follow it outside his zone
        if (w == WAY_THERE || (w == WAY_NONE && !b.direct)) b.way = b.pos;   // can't get closer than this: stays there
      }
    }
    const float ex = b.direct ? tp.x - b.pos.x : b.way.x - b.pos.x, ez = b.direct ? tp.z - b.pos.z : b.way.z - b.pos.z;
    const float el = sqrtf(ex * ex + ez * ez);
    if (el > 0.05f) {
      mx = ex / el;
      mz = ez / el;
    }
    if (b.side_t > 0) {                           // sidestep to get out of where he got stuck
      b.side_t--;
      const float sx = -mz * b.side + mx * 0.25f, sz = mx * b.side + mz * 0.25f, sl = sqrtf(sx * sx + sz * sz);
      if (b.stuck_n >= 3) {                       // stuck several times in a row: back off
        mx = -mx;
        mz = -mz;
      } else if (sl > 1e-3f) {
        mx = sx / sl;
        mz = sz / sl;
      }
    }
  }
  boss_move(g, mx * spd, mz * spd, 0.1f);
  // Where he looks: at the target when close (or if he is standing still), otherwise where he goes.
  const float turn = 2.6f + 0.3f * (float)stage_of(g);
  if (have && (d < 10.0f || b.amp < 0.3f)) face_toward(g, yaw_of(tp.x - b.pos.x, tp.z - b.pos.z), turn);
  else if (b.vx * b.vx + b.vz * b.vz > 0.25f) face_toward(g, yaw_of(b.vx, b.vz), turn);
  // Stuck? Still for half a second while he wants to walk, with no hero in front stopping him.
  if (++b.check_t >= 30) {
    bool hero = false;
    for (int j = 0; j < MAX_PLAYERS; ++j) hero |= in_play(g, j) && dist2d(g.pl[j].pos, b.pos) < glad_r() + PL_R + 0.5f;
    const bool wants = mx != 0.0f || mz != 0.0f;
    if (wants && !hero && b.side_t == 0 && dist2d(b.pos, b.check) < spd * 0.15f) {
      const float lx = -mz, lz = mx;
      const bool l_ok = fits(g, b.pos.x + lx * 1.0f, b.pos.z + lz * 1.0f, glad_r());
      const bool r_ok = fits(g, b.pos.x - lx * 1.0f, b.pos.z - lz * 1.0f, glad_r());
      b.side = l_ok && !r_ok ? 1.0f : (r_ok && !l_ok ? -1.0f : (b.side > 0.0f ? -1.0f : 1.0f));
      b.side_t = 45;
      b.stuck_n++;
      b.repath = 0;
      g.session.boss_field_ok = false;
      if (b.stuck_n == 3) plat_log("boss: bloccato piu' volte a %.1f %.1f, torna indietro", (double)b.pos.x, (double)b.pos.z);
    } else if (dist2d(b.pos, b.check) > spd * 0.3f) {
      b.stuck_n = 0;
    }
    b.check = b.pos;
    b.check_t = 0;
  }
  if (b.cd > 0) {
    b.cd--;
    return;
  }
  if (!have) return;
  const int a = choose_attack(g, d, tp);
  if (a != BA_NONE) act_begin(g, a);
  else if (++b.idle_t > 100) act_begin(g, BA_JAVELIN);   // nothing suitable for a while: javelins
}

}  // namespace

float gladiator_hurt(const Game& g, float dmg) {
  if (g.boss.roar > 0) return dmg * 0.25f;                   // while roaring between one phase and the next, takes little
  if (g.boss.act == BA_STUN) return dmg * BOSS_STUN_DMG;     // stunned after a charge into an obstacle: takes more
  return dmg;
}

bool gladiator_on_lane(const Game& g) { return g.boss.act == BA_RUSH; }

bool gladiator_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= BA_COUNT) return false;
  if (!has_target(g)) update_target(g);
  b.roar = 0;
  b.queued = BA_NONE;
  act_begin(g, act);
  return true;
}

// He enters the arena (boss_start, monsters.cpp, has cleared g.boss and set type, alive and health).
void gladiator_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, glad_r(), FIT_MID);
  b.pos = boss_spot(g, glad_r());
  b.cd = 120;
  b.act = b.queued = BA_NONE;
  b.last[0] = b.last[1] = BA_NONE;
  b.target = -1;
  b.check = b.pos;
  // Looks toward the players' starting points.
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void gladiator_update(Game& g) {
  Boss& b = g.boss;
  // Cracks already marked: the stones sprout at their time even if meanwhile he does something
  // else. Whoever stands between two marks (or where the three cracks of the last phase start
  // together) gets hit only once.
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_ROOT || m.done || m.t < m.fire_at) continue;
    m.done = true;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || p.pos.y > 1.0f) continue;
      if (dist2d(p.pos, m.pos) > m.r + PL_R * 0.5f) continue;
      if (b.crack_t[j] != 0u && g.tick - b.crack_t[j] < 40u) continue;
      b.crack_t[j] = g.tick;
      hurt_player(g, j, 22.0f * diff_dmg(g), m.pos, 4.0f);
      g.pl[j].kx *= 0.5f;
    }
    burst(g, m.pos + v3(0, 0.3f, 0), 4, PC_STONE, 2.5f);
    add_shake(g, 0.03f);
  }
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: the fall after the defeat
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  b.sway = 0.04f * d_sin((float)g.tick * 0.035f);
  update_target(g);
  if (++g.session.boss_free_t >= 30) {                 // broken crates: more room to pass
    g.session.boss_free_t = 0;
    if (crates_whole(g) != g.session.boss_crates) {
      grid_build(g, glad_r(), FIT_MID);
      g.session.boss_field_ok = false;
    }
  }

  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.act = BA_NONE;
    // The reinforcements flee with him, and his attacks still on their way disappear too: javelins
    // in flight, marks on the ground.
    boss_sweep_away(g, PC_BRONZE);
    ev_sound(g, SND_BOSS_ROAR, b.pos);
    for (int k = 0; k < 40; ++k)
    {
      const Vec3 at = b.pos + rng_vec(g, 1.6f, 3.0f, 2.5f, 1.6f);
      const Vec3 vel = rng_vec(g, 5.0f, 1.0f, 3.0f, 5.0f);
      puff(g, at, PK_PUFF, (k & 1) ? PC_SAND : PC_STONE, vel, 1.6f, 70 + (int)(rng_next(g) % 40u));   // dust
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_BRONZE, 6.0f);      // pieces of the armor
    add_shake(g, 0.6f);
    show_msg(g, tr("GLADIATORE SCONFITTO!"), tr("il Colosseo è libero"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);                // 0.6: experience for the team
    plat_log("boss sconfitto: gladiatore (fotogramma %u)", g.tick);
    return;
  }
  // Phase: at 2/3 and at 1/3 of his health, as soon as the current attack is over, he roars and
  // calls the reinforcements. Since 0.5.6 first the card choice for that third (once per map):
  // the game stops there and, when everyone has chosen, he roars.
  const int stage = b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (stage > b.stage && b.act == BA_NONE && b.roar == 0) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;          // the choice at the end of this step (game.cpp), then the roar
      return;
    }
    b.stage = stage;
    b.roar = ROAR_FRAMES;
    b.vx = b.vz = 0.0f;
    add_shake(g, 0.35f);
    for (int k = 0; k < 24; ++k)
    {
      const Vec3 at = b.pos + rng_vec(g, 1.8f, 3.5f, 2.0f, 1.8f);
      puff(g, at, PK_LEAF, (k % 3) ? PC_RED : PC_GOLD, rng_vec(g, 3.0f, 0.5f, 0.0f, 3.0f), 1.0f, 80);   // crest feathers
    }
    show_msg(g, stage == 1 ? tr("SI ARRABBIA!") : tr("È FURIOSO!"), tr("il gladiatore va più veloce"), 0xFF8A5C, 2, 120);
    ev_sound(g, SND_BOSS_ROAR, b.pos);
    plat_log("boss: fase %d (fotogramma %u)", stage + 1, g.tick);
  }
  if (b.roar > 0) {
    b.roar--;
    b.sway = 0.08f * d_sin((float)b.roar * 0.8f);
    if (b.roar == 0) {
      if (count_monsters(g) < MONSTER_CAP) act_begin(g, BA_SUMMON);
      else b.cd = 30;
    }
    return;
  }
  if (b.act != BA_NONE) act_update(g);
  else walk_update(g);
}

}  // namespace terra

// The gladiator's own numbers that the tests and the drawing ask for by these names.
float boss_r(void) { return BOSSES[BOSS_GLADIATORE].r; }
float boss_speed(Game& g) { return terra::SPEED[terra::stage_of(g)] * diff_speed(g); }
Vec3 boss_javelin_start(const Boss& b) { return b.pos + dir_yaw(b.face) * 0.4f + v3(0, 4.0f, 0); }

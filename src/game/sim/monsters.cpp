// Earth monsters (scorpion, terracotta archer, scarabs, terracotta warrior) and the boss, the
// giant Gladiator of the Colosseum. Behaviors from 0.4: runner, shooter, swarm, big one; since
// 0.5.1 the gladiator walks, chases and fights (sweep, charge, crack, javelins).
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <string.h>

const MonDef MONS[MO_NTYPES] = {
  // name, health, speed, damage, radius, height, flies (radius and flight: MON_R, MON_FLIES in level.h)
  { "scorpione", 70.0f, 3.4f, 18.0f, MON_R[MO_SCORPIONE], 1.0f, MON_FLIES[MO_SCORPIONE] },
  { "arciere di terracotta", 50.0f, 2.3f, 14.0f, MON_R[MO_ARCIERE], 0.8f, MON_FLIES[MO_ARCIERE] },
  { "scarabeo", 18.0f, 4.4f, 6.0f, MON_R[MO_SCARABEO], 0.5f, MON_FLIES[MO_SCARABEO] },
  { "guerriero di terracotta", 280.0f, 2.1f, 28.0f, MON_R[MO_GUERRIERO], 1.8f, MON_FLIES[MO_GUERRIERO] },
};

namespace {

const int RISE_FRAMES = 36;
const float SPAWN_MIN_DIST = 4.5f;
enum { S_APPROACH = 0, S_WINDUP, S_CHARGE, S_RECOVER };


float shoot_scale(Game& g) { return 1.0f + 0.12f * (float)g.loop; }

void boss_push_monster(Game& g, Monster& m) {
  if (!g.boss.alive) return;
  const float r = monster_r(m) + boss_r();
  const float dx = m.pos.x - g.boss.pos.x, dz = m.pos.z - g.boss.pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d >= r) return;
  if (d < 1e-4f) { m.pos.z += r; return; }
  m.pos.x = g.boss.pos.x + dx / d * r;
  m.pos.z = g.boss.pos.z + dz / d * r;
}

// Target: the nearest standing player that the monster can see.
void pick_target(Game& g, Monster& m, int k) {
  if (m.target >= 0 && g.pl[m.target].alive && (g.tick + (unsigned)k) % 20u != 0u && player_visible_from(g, m.target, m.pos)) return;
  m.target = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || !player_visible_from(g, j, m.pos)) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d < bd) { bd = d; m.target = (int8_t)j; }
  }
}

// Wanted velocity toward (tx, tz): in a straight line if possible, otherwise along the path field.
void steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz) {
  const bool fl = MONS[m.type].flying;
  const float ex = to.x - m.pos.x, ez = to.z - m.pos.z, d = sqrtf(ex * ex + ez * ez);
  if (d < 1e-4f) { *dvx = *dvz = 0.0f; return; }
  if (--m.repath <= 0) {
    m.repath = 8;
    m.direct = walk_clear(g, m.pos, to, monster_r(m) * 0.9f, fl);
  }
  float dx = ex / d, dz = ez / d;
  if (!m.direct && g.session.mon_flow_ok) flow_dir(g, g.session.mon_flow, m.pos.x, m.pos.z, &dx, &dz);
  *dvx = dx * spd;
  *dvz = dz * spd;
}

// Body for collisions (0.5.1): walkers avoid the cenote like a wall, unless a strong push (bombs,
// Mochi's slam, close-range shots) throws them in.
int monster_body(const Monster& m) {
  if (MONS[m.type].flying) return BODY_FLY;
  if (m.elite) return BODY_WALK | BODY_PIT;       // (0.6) a mini-boss is too heavy to be thrown in
  return fabsf(m.kx) + fabsf(m.kz) > 2.0f ? BODY_WALK : BODY_WALK | BODY_PIT;
}

// (0.6) Mini-bosses: their steps (defined below, with the paths for their size).
void update_elite(Game& g, Monster& m, int k);

// Applies velocity and pushes, respecting obstacles and the boss; returns how far it moved.
float move(Game& g, Monster& m, float dvx, float dvz, float accel, bool face) {
  m.vx += (dvx - m.vx) * accel;
  m.vz += (dvz - m.vz) * accel;
  // Never more than 0.2 m per frame, pushes included: no jumping through obstacles.
  float mvx = (m.vx + m.kx) * DT, mvz = (m.vz + m.kz) * DT;
  const float mv = sqrtf(mvx * mvx + mvz * mvz);
  if (mv > 0.2f) { mvx *= 0.2f / mv; mvz *= 0.2f / mv; }
  const int body = monster_body(m);
  m.kx *= 0.85f;
  m.kz *= 0.85f;
  float nx = m.pos.x + mvx, nz = m.pos.z + mvz;
  level_push_out(&g.L, &nx, &nz, 0.0f, monster_r(m), PL_STEP, body);
  level_body_guard(&g.L, m.pos.x, m.pos.z, &nx, &nz, 0.0f, monster_r(m), PL_STEP, body);   // never inside an obstacle
  const float moved = sqrtf((nx - m.pos.x) * (nx - m.pos.x) + (nz - m.pos.z) * (nz - m.pos.z));
  if (face && moved > 1e-3f) {
    const float diff = d_wrap_pi(yaw_of(nx - m.pos.x, nz - m.pos.z) - m.yaw);
    m.yaw = d_wrap_pi(m.yaw + clampf(diff, -10.0f * DT, 10.0f * DT));
  }
  m.pos.x = nx;
  m.pos.z = nz;
  boss_push_monster(g, m);
  level_body_guard(&g.L, nx, nz, &m.pos.x, &m.pos.z, 0.0f, monster_r(m), PL_STEP, body);
  m.phase = d_wrap_pi(m.phase + moved * 5.0f);
  return moved;
}

void face_to(Monster& m, Vec3 p, float rate) {
  const float diff = d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw);
  m.yaw = d_wrap_pi(m.yaw + clampf(diff, -rate * DT, rate * DT));
}

Vec3 goal_of(Game& g, const Monster& m) {
  if (m.target >= 0) return g.pl[m.target].pos;
  return m.last_seen;
}

void touch_damage(Game& g, Monster& m, float dmg, float knock, int cd) {
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || p.pos.y > (MONS[m.type].flying ? m.fly + 0.5f : 0.8f)) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > monster_r(m) + PL_R + 0.12f) continue;
    hurt_player(g, j, dmg, m.pos, knock);
    m.cd = cd;
    return;
  }
}

void update_scorpion(Game& g, Monster& m, int k) {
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
  dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
  const float T = arrow_time(dist2d(dest, from));
  const Vec3 vel = v3((dest.x - from.x) / T, (dest.y - from.y + 0.5f * GRAVITY * T * T) / T, (dest.z - from.z) / T);
  Shot* s = shot_new(g, SK_ARROW, -1, from, vel);
  if (!s) return;
  s->dmg = m.dmg;
  s->r = ARROW_R;
  s->dest = dest;
  marker_new(g, MK_LOB, dest, ARROW_R, (int)(T * 60.0f) + 1);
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

void update_archer(Game& g, Monster& m, int k) {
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

void update_wasp(Game& g, Monster& m, int k) {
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

void update_bear(Game& g, Monster& m, int k) {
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

// Walking monster thrown into the cenote by a push: splashes and defeated; the kill goes to whoever
// pushed it (push_by), if known.
void monster_fall(Game& g, int k) {
  Monster& m = g.mo[k];
  for (int j = 0; j < 8; ++j) {
    const float a = D_TWO_PI * (float)j / 8.0f;
    puff(g, m.pos + v3(0.0f, -0.6f, 0.0f), PK_PUFF, PC_WHITE, v3(d_cos(a) * 1.4f, 3.0f, d_sin(a) * 1.4f), 0.6f, 24);
  }
  add_float_text(g, v3(m.pos.x, 1.4f, m.pos.z), 0xBFEFFF, N_("SPLASH!"));
  ev_sound(g, SND_SPLASH, m.pos);
  plat_log("mostro %d (%s) caduto nel cenote", k, MONS[m.type].name);
  m.hp = 0.0f;
  damage_monster(g, k, 0.0f, m.push_by - 1, v3(0, 0, 0), 0.0f, false);
}

// (0.6) A monster that runs away (Monster::flee: the countdown of a zone is over, the mini-boss is
// beaten): away from the nearest hero, then gone in a puff. Nobody gets the kill.
void flee_step(Game& g, Monster& m) {
  if (--m.flee <= 0) {
    const Vec3 c = monster_center(m);
    burst(g, c, 6, PC_WHITE, 3.0f);
    puff(g, c, PK_PUFF, PC_WHITE, v3(0.0f, 0.8f, 0.0f), 1.2f, 22);
    m.alive = false;
    return;
  }
  if (m.rise > 0) return;
  m.windup = 0;
  m.state = S_APPROACH;
  float dvx = 0.0f, dvz = 0.0f, bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d >= bd || d < 1e-3f) continue;
    bd = d;
    dvx = (m.pos.x - p.pos.x) / d * m.speed * 1.3f;
    dvz = (m.pos.z - p.pos.z) / d * m.speed * 1.3f;
  }
  move(g, m, dvx, dvz, 0.25f, true);
}

// Monsters that don't overlap each other and don't walk into the players.
void separate(Game& g) {
  Vec3 was[MAX_MONSTERS];
  for (int a = 0; a < MAX_MONSTERS; ++a) was[a] = g.mo[a].pos;
  for (int a = 0; a < MAX_MONSTERS; ++a) {
    Monster& ma = g.mo[a];
    if (!ma.alive || ma.rise > 0) continue;
    const bool fa = MONS[ma.type].flying;
    if (!fa && level_pit_at(&g.L, ma.pos.x, ma.pos.z)) {   // thrown into the cenote by a push
      monster_fall(g, a);
      continue;
    }
    for (int b = a + 1; b < MAX_MONSTERS; ++b) {
      Monster& mb = g.mo[b];
      if (!mb.alive || mb.rise > 0 || MONS[mb.type].flying != fa) continue;
      const float dx = mb.pos.x - ma.pos.x, dz = mb.pos.z - ma.pos.z, d2 = dx * dx + dz * dz;
      const float mind = monster_r(ma) + monster_r(mb);
      if (d2 >= mind * mind || d2 < 1e-8f) continue;
      const float d = sqrtf(d2), k = 0.5f * fminf(mind - d, 0.08f) / d;    // little by little: no jumps
      if (ma.elite != mb.elite) {            // (0.6) a mini-boss does not budge: the other one makes way
        Monster& o = ma.elite ? mb : ma;
        const float s = ma.elite ? 2.0f : -2.0f;
        o.pos.x += dx * k * s; o.pos.z += dz * k * s;
        continue;
      }
      ma.pos.x -= dx * k; ma.pos.z -= dz * k;
      mb.pos.x += dx * k; mb.pos.z += dz * k;
    }
    if (!fa)
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!p.active || !p.alive || p.pos.y > monster_h(ma)) continue;
        const float dx = ma.pos.x - p.pos.x, dz = ma.pos.z - p.pos.z, d2 = dx * dx + dz * dz;
        const float mind = monster_r(ma) + PL_R;
        if (d2 >= mind * mind || d2 < 1e-8f) continue;
        const float d = sqrtf(d2), k = fminf(mind - d, 0.08f) / d;
        if (ma.elite) {                      // (0.6) ...and neither do the heroes push it: it moves them aside
          if (p.leap_n == 0) task_nudge_player(g, j, p.pos.x - dx * k * 1.5f, p.pos.z - dz * k * 1.5f);
          continue;
        }
        ma.pos.x += dx * k; ma.pos.z += dz * k;
      }
    const int body = monster_body(ma);
    level_push_out(&g.L, &ma.pos.x, &ma.pos.z, 0.0f, monster_r(ma), PL_STEP, body);
    level_body_guard(&g.L, was[a].x, was[a].z, &ma.pos.x, &ma.pos.z, 0.0f, monster_r(ma), PL_STEP, body);
    if (!fa && level_pit_at(&g.L, ma.pos.x, ma.pos.z)) monster_fall(g, a);
  }
}

// A monster that ended up outside the zone while the exit gate is closed could no longer be
// reached (and the zone would never end): it goes back to a spawn point.
void rescue(Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0) continue;
    if (m.pos.x >= z.wx0 - 0.3f && m.pos.x <= z.wx1 + 0.3f && m.pos.z >= z.wz0 - 0.3f && m.pos.z <= z.wz1 + 0.3f) continue;
    const int s = k % z.nspawn;
    m.pos = cell_center(&g.L, z.spawn[s][0], z.spawn[s][1]);
    m.vx = m.vz = m.kx = m.kz = 0.0f;
    m.rise = RISE_FRAMES;
    plat_log("mostro %d riportato nella zona %d", k, g.zone + 1);
  }
}

}  // namespace

float monster_r(const Monster& m) { return m.elite ? MONS[m.type].r * ELITE_SCALE : MONS[m.type].r; }
float monster_h(const Monster& m) { return m.elite ? MONS[m.type].h * ELITE_SCALE : MONS[m.type].h; }
Vec3 monster_center(const Monster& m) {
  return MONS[m.type].flying ? v3(m.pos.x, m.fly, m.pos.z) : v3(m.pos.x, m.pos.y + monster_h(m) * 0.5f, m.pos.z);
}

bool monster_drawn(const Game& g, const Monster& m) {
  if (MONS[m.type].flying || m.reveal > 0 || m.hurt > 0 || m.rise > 0) return true;
  if (level_type_at(&g.L, m.pos.x, m.pos.z) != C_GRASS) return true;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (g.pl[j].active && g.pl[j].alive && dist2d(g.pl[j].pos, m.pos) < 2.6f) return true;
  return false;
}

bool monster_spawn(Game& g, int type, bool summoned, const Vec3* where) {
  int slot = -1;
  for (int i = 0; i < MAX_MONSTERS; ++i)
    if (!g.mo[i].alive) { slot = i; break; }
  if (slot < 0) return false;
  const ZoneDef& z = g.L.zones[g.zone];
  Vec3 pos;
  if (where) {
    pos = *where;
  } else {
    if (z.nspawn <= 0) return false;
    const int start = (int)(rng_next(g) % (uint32_t)z.nspawn);
    int chosen = -1, best = 0;
    float best_score = -1e30f;
    for (int k = 0; k < z.nspawn; ++k) {
      const int idx = (start + k) % z.nspawn;
      const Vec3 sp = cell_center(&g.L, z.spawn[idx][0], z.spawn[idx][1]);
      float dmin = 99.0f;
      for (int j = 0; j < MAX_PLAYERS; ++j)
        if (g.pl[j].active && g.pl[j].alive) dmin = fminf(dmin, dist2d(g.pl[j].pos, sp));
      bool busy = false;
      for (int j = 0; j < MAX_MONSTERS; ++j)
        if (g.mo[j].alive && dist2d(g.mo[j].pos, sp) < 0.9f) busy = true;
      if (dmin >= SPAWN_MIN_DIST && !busy) { chosen = idx; break; }
      const float score = busy ? dmin - 100.0f : dmin;
      if (score > best_score) { best_score = score; best = idx; }
    }
    if (chosen < 0) chosen = best;
    pos = cell_center(&g.L, z.spawn[chosen][0], z.spawn[chosen][1]);
    pos.x += rng_s(g) * 0.3f;
    pos.z += rng_s(g) * 0.3f;
  }
  Monster& m = g.mo[slot];
  memset(&m, 0, sizeof(m));
  const MonDef& d = MONS[type];
  m.alive = true;
  m.type = (uint8_t)type;
  m.summoned = summoned;
  m.pos = v3(pos.x, 0.0f, pos.z);
  const float var = 0.92f + 0.16f * rng_f(g);
  m.hp_max = m.hp = d.hp * diff_hp(g);
  m.speed = d.speed * diff_speed(g) * var;
  m.dmg = d.dmg * diff_dmg(g);
  m.fly = d.flying ? 1.2f : 0.0f;
  m.rise = RISE_FRAMES;
  m.target = -1;
  m.strafe = (rng_next(g) & 1u) ? 1.0f : -1.0f;
  m.strafe_t = 3;
  m.repath = slot % 8;
  m.slow_k = 1.0f;
  m.state_t = 10 + (int)(rng_next(g) % 20u);
  m.cd = type == MO_ARCIERE ? 50 + (int)(rng_next(g) % 40u) : 30;
  m.last_seen = m.pos;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (g.pl[j].active && g.pl[j].alive) {
      const float dd = dist2d(g.pl[j].pos, m.pos);
      if (dd < bd) { bd = dd; m.yaw = yaw_of(g.pl[j].pos.x - m.pos.x, g.pl[j].pos.z - m.pos.z); m.last_seen = g.pl[j].pos; }
    }
  for (int k = 0; k < 5; ++k) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_EARTH, rng_vec(g, 1.5f, 0.8f, 0.0f, 1.5f), 0.8f, 24);
  return true;
}

void monsters_clear(Game& g) {
  memset(g.mo, 0, sizeof(g.mo));
  g.session.mon_flow_ok = false;
}

void monsters_update(Game& g) {
  // Where the monsters look for the players: where they see them, or where they last saw them.
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (g.pl[j].active && g.pl[j].alive && !g.pl[j].hidden) g.last_vis[j] = g.pl[j].pos;
  if (++g.session.mon_flow_t >= 12 || !g.session.mon_flow_ok) {
    g.session.mon_flow_t = 0;
    Vec3 goals[MAX_PLAYERS];
    int n = 0;
    for (int j = 0; j < MAX_PLAYERS; ++j)
      if (g.pl[j].active && g.pl[j].alive) goals[n++] = g.pl[j].hidden ? g.last_vis[j] : g.pl[j].pos;
    if (n > 0) {
      flow_build(g, g.session.mon_flow, goals, n, g.zone);
      g.session.mon_flow_ok = true;
    }
  }
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive) continue;
    if (m.flee > 0) {                   // (0.6) running away: no more attacks, and soon gone in a puff
      flee_step(g, m);
      continue;
    }
    if (m.rise > 0) { m.rise--; continue; }
    if (m.burn_t > 0) {                 // combo cards: burning (it may also die here)
      card_burn_tick(g, k);
      if (!m.alive) continue;
    }
    if (m.vapor_t > 0) m.vapor_t--;
    if (m.hurt > 0) m.hurt--;
    if (m.shown > 0) m.shown--;
    if (m.cd > 0) m.cd--;
    if (m.reveal > 0) m.reveal--;
    if (m.slow_t > 0 && --m.slow_t == 0) m.slow_k = 1.0f;
    m.sq_v += (-300.0f * m.sq - 15.0f * m.sq_v) * DT;
    m.sq += m.sq_v * DT;
    m.sq = clampf(m.sq, -0.4f, 0.4f);
    if (m.target >= 0) m.last_seen = g.pl[m.target].pos;
    if (m.elite) {                      // (0.6) mini-boss
      update_elite(g, m, k);
      continue;
    }
    switch (m.type) {
      case MO_SCORPIONE: update_scorpion(g, m, k); break;
      case MO_ARCIERE: update_archer(g, m, k); break;
      case MO_SCARABEO: update_wasp(g, m, k); break;
      default: update_bear(g, m, k); break;
    }
  }
  separate(g);
  if (g.phase == PH_FIGHT) rescue(g);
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

// Health: BOSS_HP alone in round 1, times (0.5 + 0.5 per player) and times the round (diff_hp). In
// 0.5 it was 2600 times (0.6 + 0.4 per player): standing still, it was over in less than a minute.
const float BOSS_HP = 4200.0f;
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
const float BCELL = FIT_CELL;                     // (0.6) the nodes of level_fits, shared with the map check


int stage_of(Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int wind_of(Game& g, int frames) { return (int)((float)frames * WIND_K[stage_of(g)] + 0.5f); }
bool in_play(Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }

void face_toward(Game& g, float yaw, float rate) {
  Boss& b = g.boss;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
}

// --- where he fits and where he passes ---

// Does the circle of radius r at (x, z) touch no cell that stops walkers, with its center in the
// boss's zone (in hand-made maps with several zones he doesn't leave through the still-open gate)?
// (0.6: the rule is level_fits, which the check of the maps with a mini-boss uses too.)
bool fits(Game& g, float x, float z, float r) { return level_fits(&g.L, g.zone, x, z, r); }

// From a to b in a straight line without touching anything (r: the gladiator's radius, or that of
// a mini-boss on foot, which since 0.6 uses these same paths).
bool line_ok(Game& g, Vec3 a, Vec3 b, float r = boss_r()) {
  const float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz);
  const int n = (int)(l / 0.3f) + 1;
  for (int k = 1; k <= n; ++k) {
    const float f = (float)k / (float)n;
    if (!fits(g, a.x + dx * f, a.z + dz * f, r)) return false;
  }
  return true;
}

// Free lane of the charge starting at from toward yaw, at most RUSH_LEN meters; *wall: it ends
// against an obstacle (not only because it reached the maximum length).
float lane_free(Game& g, Vec3 from, float yaw, bool* wall) {
  const Vec3 d = dir_yaw(yaw);
  float s = 0.0f;
  *wall = false;
  while (s < RUSH_LEN) {
    if (!fits(g, from.x + d.x * (s + 0.2f), from.z + d.z * (s + 0.2f), boss_r() - 0.02f)) {
      *wall = true;
      break;
    }
    s += 0.2f;
  }
  return fminf(s, RUSH_LEN);
}

// The node of the grid nearest to (x, z) and where a node is (0.6: level_fit_at and level_fit_node,
// with the nodes where boss_off says: in the middle of their half-metre squares for the gladiator,
// on the edges of the cells for the mini-bosses).
int bcell(Game& g, float x, float z) { return g.session.boss_bw > 0 ? level_fit_at(&g.L, g.session.boss_off, x, z) : -1; }

Vec3 bcenter(Game& g, int c) { return level_fit_node(&g.L, c, g.session.boss_off); }

// Crates and amphorae still whole (when one breaks, the free cells are rebuilt).
int crates_whole(Game& g) {
  int n = 0;
  for (int i = 0; i < g.L.ndyn; ++i) n += (g.L.dyn[i].type == C_BREAK || g.L.dyn[i].type == C_TARGET) && g.L.dyn[i].hp > 0.0f;
  return n;
}

void bfree_build(Game& g, float r = boss_r(), float off = FIT_MID) {
  g.session.boss_bw = g.L.W * 2;
  g.session.boss_bh = g.L.H * 2;
  g.session.boss_off = off;
  g.session.boss_crates = crates_whole(g);
  level_fit_grid(&g.L, g.zone, r, off, g.session.boss_free);
}

// Path field (Dijkstra with a heap): it starts from the free cells within 2.5 m of the target
// (5 m if there are none), each with its own distance; it passes only through cells where he fits.
// (0.6) part: the field of a mini-boss, over the part marked in boss_free (2: where it can get
// to, see elite_part) and towards one node of it (see below): it always covers its part.
bool hless(Game& g, int a, int b) { return g.session.boss_field[a] < g.session.boss_field[b] || (g.session.boss_field[a] == g.session.boss_field[b] && a < b); }
void hswap(Game& g, int i, int j) {
  const uint16_t t = g.session.boss_heap[i];
  g.session.boss_heap[i] = g.session.boss_heap[j];
  g.session.boss_heap[j] = t;
  g.session.boss_hpos[g.session.boss_heap[i]] = (int16_t)i;
  g.session.boss_hpos[g.session.boss_heap[j]] = (int16_t)j;
}
void hup(Game& g, int i) {
  while (i > 0) {
    const int p = (i - 1) / 2;
    if (!hless(g, g.session.boss_heap[i], g.session.boss_heap[p])) break;
    hswap(g, i, p);
    i = p;
  }
}
void hdown(Game& g, int i) {
  for (;;) {
    const int l = 2 * i + 1, r = l + 1;
    int m = i;
    if (l < g.session.boss_hn && hless(g, g.session.boss_heap[l], g.session.boss_heap[m])) m = l;
    if (r < g.session.boss_hn && hless(g, g.session.boss_heap[r], g.session.boss_heap[m])) m = r;
    if (m == i) return;
    hswap(g, i, m);
    i = m;
  }
}
void hset(Game& g, int c, int d) {        // cell c goes down to distance d
  g.session.boss_field[c] = (uint16_t)d;
  if (g.session.boss_hpos[c] == -1) {
    g.session.boss_heap[g.session.boss_hn] = (uint16_t)c;
    g.session.boss_hpos[c] = (int16_t)g.session.boss_hn;
    hup(g, g.session.boss_hn++);
  } else if (g.session.boss_hpos[c] >= 0) {
    hup(g, g.session.boss_hpos[c]);
  }
}
int hpop(Game& g) {
  const int c = g.session.boss_heap[0];
  g.session.boss_hpos[c] = -2;
  if (--g.session.boss_hn > 0) {
    g.session.boss_heap[0] = g.session.boss_heap[g.session.boss_hn];
    g.session.boss_hpos[g.session.boss_heap[0]] = 0;
    hdown(g, 0);
  }
  return c;
}

const int DX8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };

// Is neighbor j of cell c walkable (inside, free, without cutting corners)? -1 if not.
int bstep(Game& g, int c, int j) {
  const int cx = c % g.session.boss_bw, cz = c / g.session.boss_bw, x = cx + DX8[j], z = cz + DZ8[j];
  if (x < 0 || z < 0 || x >= g.session.boss_bw || z >= g.session.boss_bh) return -1;
  const int n = z * g.session.boss_bw + x;
  if (!g.session.boss_free[n]) return -1;
  if (j >= 4 && (!g.session.boss_free[cz * g.session.boss_bw + x] || !g.session.boss_free[z * g.session.boss_bw + cx])) return -1;
  return n;
}

void bfield_build(Game& g, Vec3 goal, bool part = false) {
  const int n = g.session.boss_bw * g.session.boss_bh;
  for (int i = 0; i < n; ++i) {
    g.session.boss_field[i] = FLOW_FAR;
    g.session.boss_hpos[i] = -1;
  }
  g.session.boss_hn = 0;
  g.session.boss_field_ok = false;
  g.session.boss_goal = goal;
  if (part) {
    // (0.6) Mini-boss: one node only, the one of its part from which it is best placed for the
    // target: among those within 1.5 m of the nearest one, the nearest with nothing between its
    // weapon and the target (the nearest of all, if there is something everywhere). The field
    // then has one bottom and takes it there; starting from every node within 2.5 m, as for the
    // gladiator, it stopped at the first of them it met, even behind a tree with the target on
    // the other side.
    float bd = 1e30f;
    for (int c = 0; c < n; ++c)
      if (g.session.boss_free[c] == 2) bd = fminf(bd, dist2d(bcenter(g, c), goal));
    const Vec3 chest = v3(goal.x, goal.y + 0.85f, goal.z);
    int best = -1;
    float bs = 1e30f;
    for (int c = 0; c < n; ++c) {
      if (g.session.boss_free[c] != 2) continue;
      const Vec3 p = bcenter(g, c);
      const float d = dist2d(p, goal);
      if (d > bd + 1.5f) continue;
      const float sc = d + (level_blocked(&g.L, v3(p.x, 1.2f, p.z), chest) ? 3.0f : 0.0f);
      if (sc < bs) { bs = sc; best = c; }
    }
    if (best >= 0) hset(g, best, 0);
  } else {
    const int gc = bcell(g, goal.x, goal.z);
    if (gc < 0) return;
    const int gx = gc % g.session.boss_bw, gz = gc / g.session.boss_bw;
    for (int r = 5; r <= 10 && g.session.boss_hn == 0; r += 5)
      for (int dz = -r; dz <= r; ++dz)
        for (int dx = -r; dx <= r; ++dx) {
          const int x = gx + dx, z = gz + dz;
          if (x < 0 || z < 0 || x >= g.session.boss_bw || z >= g.session.boss_bh || !g.session.boss_free[z * g.session.boss_bw + x]) continue;
          const int c = z * g.session.boss_bw + x;
          const float d = dist2d(bcenter(g, c), goal);
          if (d > (float)r * BCELL) continue;
          const int cost = (int)(d * 20.0f + 0.5f);
          if (cost < g.session.boss_field[c]) hset(g, c, cost);
        }
  }
  if (g.session.boss_hn == 0) return;
  while (g.session.boss_hn > 0) {
    const int c = hpop(g);
    for (int j = 0; j < 8; ++j) {
      const int nb = bstep(g, c, j);
      if (nb < 0 || g.session.boss_hpos[nb] == -2) continue;
      const int nd = g.session.boss_field[c] + (j < 4 ? 10 : 14);
      if (nd < g.session.boss_field[nb]) hset(g, nb, nd);
    }
  }
  g.session.boss_field_ok = true;
}

// Where to go along the field: the farthest cell on the downhill path (up to 6 steps) that can be
// reached in a straight line. WAY_NONE if the field doesn't reach this far, WAY_THERE if he is
// already in the cell nearest to the target that he can reach (the target is where he can't pass).
enum { WAY_NONE = 0, WAY_GO, WAY_THERE };
int bfield_way(Game& g, Vec3 p, Vec3* way, float r = boss_r()) {
  if (!g.session.boss_field_ok) return WAY_NONE;
  const int c = bcell(g, p.x, p.z);
  if (c < 0) return WAY_NONE;
  if (!g.session.boss_free[c] || g.session.boss_field[c] == FLOW_FAR) {
    // Pushed near an obstacle, outside the good cells: the most convenient good cell nearby.
    const int cx = c % g.session.boss_bw, cz = c / g.session.boss_bw;
    int best = -1, bv = 1 << 30;
    for (int dz = -4; dz <= 4; ++dz)
      for (int dx = -4; dx <= 4; ++dx) {
        const int x = cx + dx, z = cz + dz;
        if (x < 0 || z < 0 || x >= g.session.boss_bw || z >= g.session.boss_bh) continue;
        const int nb = z * g.session.boss_bw + x;
        if (!g.session.boss_free[nb] || g.session.boss_field[nb] == FLOW_FAR) continue;
        const int v = g.session.boss_field[nb] + 10 * ((dx < 0 ? -dx : dx) + (dz < 0 ? -dz : dz));
        if (v < bv) { bv = v; best = nb; }
      }
    if (best < 0) return WAY_NONE;
    *way = bcenter(g, best);
    return WAY_GO;
  }
  int cur = c, pick = -1;
  for (int k = 0; k < 6; ++k) {
    int bn = -1, bv = g.session.boss_field[cur];
    for (int j = 0; j < 8; ++j) {
      const int nb = bstep(g, cur, j);
      if (nb >= 0 && g.session.boss_field[nb] < bv) { bv = g.session.boss_field[nb]; bn = nb; }
    }
    if (bn < 0 || (pick >= 0 && !line_ok(g, p, bcenter(g, bn), r))) break;
    pick = cur = bn;
  }
  if (pick < 0) return WAY_THERE;
  *way = bcenter(g, pick);
  return WAY_GO;
}

// Where he starts: cell B, moved as much as needed if he doesn't fit there or if it is less than
// 4 m from the players' starting points (hand-made maps).
Vec3 spawn_spot(Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  auto ok = [&](Vec3 p) {
    if (!fits(g, p.x, p.z, boss_r())) return false;
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (dist2d(p, z.start[i]) < 4.0f) return false;
    return true;
  };
  const Vec3 B = g.L.boss_pos;
  if (ok(B)) return B;
  Vec3 best = B;
  float bd = 1e30f;
  for (int c = 0; c < g.session.boss_bw * g.session.boss_bh; ++c) {
    const Vec3 p = bcenter(g, c);
    if (!g.session.boss_free[c] || level_zone_at(&g.L, p.x, p.z) != g.zone || !ok(p)) continue;
    const float d = dist2d(p, B);
    if (d < bd) { bd = d; best = p; }
  }
  plat_log("boss: la casella B non va bene (ostacolo o partenze vicine), parte da %.1f %.1f", (double)best.x, (double)best.z);
  return best;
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
    dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
    const float T = 1.0f + 0.12f * rng_f(g);
    const Vec3 vel = v3((dest.x - start.x) / T, (dest.y - start.y + 0.5f * GRAVITY * T * T) / T, (dest.z - start.z) / T);
    Shot* s = shot_new(g, SK_JAVELIN, -2, start, vel);
    if (!s) break;
    s->dmg = 18.0f * diff_dmg(g);
    s->r = 0.22f;
    s->dest = dest;
    marker_new(g, MK_LOB, dest, 1.4f, (int)(T * 60.0f) + 1);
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
    for (float s = boss_r() + 0.6f; s < 15.0f; s += 0.8f) {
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
  const Vec3 hit = b.pos + d * (boss_r() + 0.25f);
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

void lane_marker_off(Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].life > g.mk[i].t + 4) g.mk[i].life = g.mk[i].t + 4;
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
    level_push_out(&g.L, &nx, &nz, 0.0f, boss_r(), PL_STEP, BODY_WALK | BODY_PIT);
    level_body_guard(&g.L, b.pos.x, b.pos.z, &nx, &nz, 0.0f, boss_r(), PL_STEP, BODY_WALK | BODY_PIT);
    const float moved = sqrtf((nx - b.pos.x) * (nx - b.pos.x) + (nz - b.pos.z) * (nz - b.pos.z));
    b.pos.x = nx;
    b.pos.z = nz;
    b.run += step;
    b.phase = d_wrap_pi(b.phase + moved * 1.7f);
    b.amp = 1.0f;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > 2.0f) continue;
      if (dist2d(p.pos, b.pos) > boss_r() + PL_R + 0.1f) continue;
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
      lane_marker_off(g);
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
      const float free = lane_free(g, b.pos, b.act_yaw, &wall);
      const float want = clampf(d + RUSH_OVER, RUSH_MIN + 2.0f, RUSH_LEN);
      b.crash = wall && free < want + RUSH_WALL;
      b.lane = b.crash ? free : fminf(want, free);
      b.run = 0.0f;
      b.end_t = 0;
      Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), BOSS_LANE_HW, b.wind + (int)(b.lane / RUSH_SPEED * 60.0f) + 30);
      if (m) {
        m->yaw = b.act_yaw;
        m->len = b.lane + boss_r();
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
    const bool lane = d <= RUSH_MAX && lane_free(g, b.pos, yaw, &wall) >= d - (boss_r() + PL_R + 0.3f);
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
  level_push_out(&g.L, &nx, &nz, 0.0f, boss_r(), PL_STEP, BODY_WALK | BODY_PIT);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const Player& p = g.pl[j];
    const float dx = nx - p.pos.x, dz = nz - p.pos.z, dd = sqrtf(dx * dx + dz * dz), min = boss_r() + PL_R;
    if (dd >= min || dd < 1e-4f) continue;
    nx = p.pos.x + dx / dd * min;
    nz = p.pos.z + dz / dd * min;
  }
  level_push_out(&g.L, &nx, &nz, 0.0f, boss_r(), PL_STEP, BODY_WALK | BODY_PIT);
  level_body_guard(&g.L, ox, oz, &nx, &nz, 0.0f, boss_r(), PL_STEP, BODY_WALK | BODY_PIT);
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
      b.direct = line_ok(g, b.pos, v3(b.pos.x + (tp.x - b.pos.x) * k, 0.0f, b.pos.z + (tp.z - b.pos.z) * k));
      if (!b.direct) {
        if (!g.session.boss_field_ok || dist2d(tp, g.session.boss_goal) > 1.0f || ++g.session.boss_field_t >= 4) {
          g.session.boss_field_t = 0;
          bfield_build(g, tp);
        }
        const int w = bfield_way(g, b.pos, &b.way);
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
    for (int j = 0; j < MAX_PLAYERS; ++j) hero |= in_play(g, j) && dist2d(g.pl[j].pos, b.pos) < boss_r() + PL_R + 0.5f;
    const bool wants = mx != 0.0f || mz != 0.0f;
    if (wants && !hero && b.side_t == 0 && dist2d(b.pos, b.check) < spd * 0.15f) {
      const float lx = -mz, lz = mx;
      const bool l_ok = fits(g, b.pos.x + lx * 1.0f, b.pos.z + lz * 1.0f, boss_r());
      const bool r_ok = fits(g, b.pos.x - lx * 1.0f, b.pos.z - lz * 1.0f, boss_r());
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

// --- mini-bosses (0.6) -----------------------------------------------------------------------------
//
// The giant, crowned version of a monster that ends a map (tasks.cpp calls it when the last zone
// is done): a Monster with elite set, ELITE_SCALE bigger also for the collisions, with ELITE_HP_K
// times the health of its kind (times 0.5 + 0.5 per player, times the round), 1.5 times the damage
// and 0.9 times the speed. Slowed half as much, never thrown into the cenote, it does not make way
// for anybody. Each has the moves of its kind, marked in red on the ground before they hit, and
// calls reinforcements (summoned, like the gladiator's):
//  - royal scorpion: the charge along a lane (MK_LANE) and, after each one, the tail slam on the
//    ring around itself (MK_LOB); at half health, once, three scorpions;
//  - terracotta general: the halberd swing on half a turn (MK_SWEEP); at 2/3 and at 1/3 of its
//    health two archers;
//  - golden scarab: it flies and stings like the scarabs, and dives along a lane through the
//    players (MK_LANE); every ten seconds four scarabs, if fewer than eight monsters are around.
// On foot they follow the gladiator's path field, built for their size (the arenas have no
// mini-boss: the two never meet).

const float ELITE_HP_K[MO_NTYPES] = { 14.0f, 0.0f, 40.0f, 6.0f };
const float ELITE_DMG_K = 1.5f, ELITE_SPEED_K = 0.9f;
const int ELITE_RISE = 60;
const int EL_CHARGE_WIND = 40, EL_SLAM_WIND = 36, EL_SWING_WIND = 36, EL_DIVE_WIND = 42;
const float EL_CHARGE_SPEED = 9.5f, EL_CHARGE_MAX = 11.0f, EL_DIVE_SPEED = 11.5f, EL_DIVE_MAX = 12.0f;
const int EL_SWARM_EVERY = 600, EL_SWARM_CAP = 8, EL_DIVE_PAUSE = 210;
const int EL_STUCK_FRAMES = 40;       // royal scorpion: this long near a target it cannot touch, then the tail slam

float elite_slow(const Monster& m) { return m.slow_t > 0 ? 0.5f + 0.5f * m.slow_k : 1.0f; }

void face_yaw(Monster& m, float yaw, float rate) {
  m.yaw = d_wrap_pi(m.yaw + clampf(d_wrap_pi(yaw - m.yaw), -rate * DT, rate * DT));
}

// Free lane for a body of radius r from `from` towards yaw, at most max metres; *wall: it ends
// against an obstacle (or at the edge of the zone).
float elite_lane(Game& g, Vec3 from, float yaw, float r, float max, bool flying, bool* wall) {
  const Vec3 d = dir_yaw(yaw);
  float s = 0.0f;
  *wall = false;
  while (s < max) {
    const float x = from.x + d.x * (s + 0.2f), z = from.z + d.z * (s + 0.2f);
    const bool ok = flying ? level_zone_at(&g.L, x, z) == g.zone && level_body_ok(&g.L, x, z, 0.0f, r - 0.02f, PL_STEP, BODY_FLY)
                           : fits(g, x, z, r - 0.02f);
    if (!ok) {
      *wall = true;
      break;
    }
    s += 0.2f;
  }
  return fminf(s, max);
}

// (0.6) Where a mini-boss on foot can get to: the nodes where it fits, and among them, marked
// with 2 in boss_free, the part connected to the node it stands on (pushed against an obstacle,
// off the nodes: the nearest one within 2 m; none: the largest part). A hero in a corner that it
// cannot enter is outside this part.
void elite_part(Game& g, const Monster& m) {
  bfree_build(g, monster_r(m), FIT_EDGE);
  const int c = bcell(g, m.pos.x, m.pos.z);
  int from = -1;
  float bd = 1e30f;
  if (c >= 0) {
    const int cx = c % g.session.boss_bw, cz = c / g.session.boss_bw;
    for (int dz = -4; dz <= 4; ++dz)
      for (int dx = -4; dx <= 4; ++dx) {
        const int x = cx + dx, z = cz + dz;
        if (x < 0 || z < 0 || x >= g.session.boss_bw || z >= g.session.boss_bh) continue;
        const int nb = z * g.session.boss_bw + x;
        if (!g.session.boss_free[nb]) continue;
        const float d = dist2d(bcenter(g, nb), m.pos);
        if (d < bd) { bd = d; from = nb; }
      }
  }
  level_fit_part(&g.L, g.session.boss_free, from, g.session.boss_heap);
  g.session.boss_field_ok = false;
}

// Can it get near enough to hit a hero standing at p? The measure of the check of the maps
// (MINIBOSS_REACH from the centre of the cell), plus the half diagonal of a cell: whoever stands
// anywhere in a cell that the check accepts is within its reach.
bool elite_reaches(Game& g, Vec3 p) { return level_fit_near(&g.L, g.session.boss_free, g.session.boss_off, p.x, p.z, MINIBOSS_REACH + 0.71f); }

// Target of a mini-boss on foot: like the others, the nearest standing player that it sees, but
// those it can get near come first (0.6): with one hero up on the platforms or in a corner too
// narrow for it and another one in the open, it goes for the one in the open.
void elite_target(Game& g, Monster& m, int k) {
  if (m.target >= 0 && g.pl[m.target].alive && (g.tick + (unsigned)k) % 20u != 0u && player_visible_from(g, m.target, m.pos)) return;
  m.target = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || !player_visible_from(g, j, m.pos)) continue;
    const float d = dist2d(p.pos, m.pos) + (elite_reaches(g, p.pos) ? 0.0f : 1000.0f);
    if (d < bd) { bd = d; m.target = (int8_t)j; }
  }
}

// On foot towards `to`: straight if nothing is in the way of its size, otherwise along the path
// field for its radius (the monsters' field would take it through gaps where it does not fit).
// (0.6) The field is that of its part (elite_part): if the target is where it cannot get, it
// goes to the nearest point it can reach and waits there; it never walks straight into a wall.
void elite_steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz) {
  const float r = monster_r(m);
  *dvx = *dvz = 0.0f;
  if (++g.session.boss_free_t >= 30) {                 // broken crates, targets down: more room to pass
    g.session.boss_free_t = 0;
    if (crates_whole(g) != g.session.boss_crates) elite_part(g, m);
  }
  const float ex = to.x - m.pos.x, ez = to.z - m.pos.z, d = sqrtf(ex * ex + ez * ez);
  if (d < 1e-4f) return;
  if (--m.repath <= 0 || (!m.direct && dist2d(m.pos, m.way) < 0.4f)) {
    m.repath = 8;
    const int here = bcell(g, m.pos.x, m.pos.z);
    if (here >= 0 && g.session.boss_free[here] == 1) elite_part(g, m);       // a charge took it through a gap, into another part
    const float stop = r + PL_R, k = d > stop ? (d - stop) / d : 0.0f;       // up to where it touches the target
    m.direct = line_ok(g, m.pos, v3(m.pos.x + ex * k, 0.0f, m.pos.z + ez * k), r);
    if (!m.direct) {
      if (!g.session.boss_field_ok || dist2d(to, g.session.boss_goal) > 1.0f || ++g.session.boss_field_t >= 4) {
        g.session.boss_field_t = 0;
        bfield_build(g, to, true);
      }
      if (bfield_way(g, m.pos, &m.way, r) != WAY_GO) m.way = m.pos;     // as near as it gets: it stays there
    }
  }
  const float wx = m.direct ? ex : m.way.x - m.pos.x, wz = m.direct ? ez : m.way.z - m.pos.z, wl = sqrtf(wx * wx + wz * wz);
  if (wl > 0.05f) {
    *dvx = wx / wl * spd;
    *dvz = wz / wl * spd;
  }
}

// Reinforcements: n monsters of that kind from the spawn points of the zone, or (around: the golden
// scarab's swarm) around the mini-boss itself.
void elite_call(Game& g, Monster& m, int type, int n, bool around) {
  int got = 0;
  for (int k = 0; k < n; ++k) {
    if (!around) {
      got += monster_spawn(g, type, true, 0) ? 1 : 0;
      continue;
    }
    const float a = D_TWO_PI * ((float)k + 0.5f) / (float)n, rr = monster_r(m) + 0.5f;
    Vec3 pos = v3(m.pos.x + d_cos(a) * rr, 0.0f, m.pos.z + d_sin(a) * rr);
    if (level_zone_at(&g.L, pos.x, pos.z) != g.zone || !level_body_ok(&g.L, pos.x, pos.z, 0.0f, MONS[type].r, PL_STEP, BODY_FLY)) pos = m.pos;
    got += monster_spawn(g, type, true, &pos) ? 1 : 0;
  }
  const float top = MONS[m.type].flying ? m.fly + 0.9f : monster_h(m) + 0.5f;
  add_float_text(g, v3(m.pos.x, top, m.pos.z), 0xFF8A5C, N_("RINFORZI!"));
  ev_sound_ui(g, SND_WAVE);
  m.sq_v += 2.0f;
  plat_log("il mini-boss chiama rinforzi: %d %s (fotogramma %u)", got, MONS[type].name, g.tick);
}

void lane_marks_off(Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].life > g.mk[i].t + 4) g.mk[i].life = g.mk[i].t + 4;
}

// The lane of a charge or of a dive from the mini-boss towards yaw, marked on the ground: it fills
// in wind frames, then stays while it runs.
void lane_begin(Game& g, Monster& m, float yaw, float len, float speed, int wind, bool wall) {
  const float r = monster_r(m);
  m.el_yaw = yaw;
  m.el_len = len;
  m.el_run = 0.0f;
  m.hitmask = 0;
  Marker* mk = marker_new(g, MK_LANE, v3(m.pos.x, 0.0f, m.pos.z), r + 0.1f, wind + (int)(len / speed * 60.0f) + 20);
  if (!mk) return;
  mk->yaw = yaw;
  mk->len = len + r;
  mk->fire_at = wind;
  mk->crash = wall;
}

// Along the lane at that speed: whoever it finds (once each) takes dmg and flies aside. True when
// the run is over (the lane covered, or something in the way).
bool lane_run(Game& g, Monster& m, float speed, float dmg, float top) {
  const float r = monster_r(m);
  const Vec3 d = dir_yaw(m.el_yaw);
  m.vx = d.x * speed;
  m.vz = d.z * speed;
  const float moved = move(g, m, m.vx, m.vz, 1.0f, false);
  m.el_run += moved;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || ((m.hitmask >> j) & 1u) || p.pos.y > top) continue;
    if (dist2d(p.pos, m.pos) > r + PL_R + 0.15f) continue;
    m.hitmask |= (uint8_t)(1u << j);
    // Pushed sideways, out of the lane, on the side they were on.
    const float side = (p.pos.x - m.pos.x) * d.z - (p.pos.z - m.pos.z) * d.x;
    const Vec3 n = side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    hurt_player(g, j, dmg, p.pos - n - d * 0.3f, 9.0f);
    add_shake(g, 0.12f);
  }
  const bool stopped = moved < speed * DT * 0.4f;
  if (!stopped && m.el_run < m.el_len - 1e-3f) return false;
  m.vx = m.vz = 0.0f;
  lane_marks_off(g);
  if (stopped) {
    burst(g, m.pos + v3(d.x * r, 0.6f, d.z * r), 8, PC_EARTH, 3.0f);
    add_shake(g, 0.12f);
  }
  return true;
}

// Royal scorpion.
void update_royal_scorpion(Game& g, Monster& m, int k) {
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
        const float free = elite_lane(g, m.pos, yaw, r, EL_CHARGE_MAX, false, &wall);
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
void update_general(Game& g, Monster& m, int k) {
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
void update_golden_scarab(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m), hover = 1.15f + ELITE_FLY;
  pick_target(g, m, k);
  if (--m.el_swarm <= 0) {                                 // every ten seconds a swarm, if there is room
    m.el_swarm = EL_SWARM_EVERY;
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
      const float free = elite_lane(g, m.pos, yaw, r, EL_DIVE_MAX, true, &wall);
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

void update_elite(Game& g, Monster& m, int k) {
  switch (m.type) {
    case MO_SCORPIONE: update_royal_scorpion(g, m, k); break;
    case MO_SCARABEO: update_golden_scarab(g, m, k); break;
    default: update_general(g, m, k); break;
  }
}

}  // namespace

const char* const MINIBOSS_NAME[MO_NTYPES] = { N_("SCORPIONE REALE"), 0, N_("SCARABEO D'ORO"), N_("GENERALE DI TERRACOTTA") };

float miniboss_hp(Game& g, int type) {
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  return MONS[type].hp * ELITE_HP_K[type] * (0.5f + 0.5f * (float)np) * diff_hp(g);
}

int miniboss_find(const Game& g) {
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].elite) return k;
  return -1;
}

int miniboss_spawn(Game& g, int type) {
  if (type < 0 || type >= MO_NTYPES || ELITE_HP_K[type] <= 0.0f) return -1;
  int slot = -1;
  for (int i = 0; i < MAX_MONSTERS; ++i)
    if (!g.mo[i].alive) { slot = i; break; }
  const ZoneDef& z = g.L.zones[g.zone];
  if (slot < 0 || z.nspawn <= 0) return -1;
  // The spawn point farthest from the players.
  auto players_dist = [&](Vec3 p) {
    float dmin = 1e30f;
    for (int j = 0; j < MAX_PLAYERS; ++j)
      if (g.pl[j].active && g.pl[j].alive) dmin = fminf(dmin, dist2d(g.pl[j].pos, p));
    return dmin;
  };
  Vec3 pos = cell_center(&g.L, z.spawn[0][0], z.spawn[0][1]);
  float best = -1.0f;
  for (int k = 0; k < z.nspawn; ++k) {
    const Vec3 sp = cell_center(&g.L, z.spawn[k][0], z.spawn[k][1]);
    const float dmin = players_dist(sp);
    if (dmin > best) { best = dmin; pos = sp; }
  }
  Monster& m = g.mo[slot];
  memset(&m, 0, sizeof(m));
  const MonDef& d = MONS[type];
  m.alive = true;
  m.elite = 1;
  m.type = (uint8_t)type;
  m.hp_max = m.hp = miniboss_hp(g, type);
  m.speed = d.speed * diff_speed(g) * ELITE_SPEED_K;
  m.dmg = d.dmg * diff_dmg(g) * ELITE_DMG_K;
  m.fly = d.flying ? 1.15f + ELITE_FLY : 0.0f;
  m.rise = ELITE_RISE;
  m.target = -1;
  m.strafe = 1.0f;
  m.strafe_t = 3;
  m.slow_k = 1.0f;
  m.state_t = 20;
  m.cd = 50;
  m.el_cd = 150;
  m.el_swarm = EL_SWARM_EVERY;
  const float r = monster_r(m);
  // (0.6) Never within MB_SPAWN_MIN of a hero, wherever the heroes are waiting for it.
  if (d.flying) {
    if (best < MB_SPAWN_MIN)                     // heroes at every spawn point: the cell of the zone farthest from them
      for (int cz = z.z0; cz <= z.z1; ++cz)
        for (int cx = z.x0; cx <= z.x1; ++cx) {
          if (g.L.zone[cz][cx] != g.zone) continue;
          const Vec3 c = cell_center(&g.L, cx, cz);
          if (!level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, BODY_FLY)) continue;
          const float dmin = players_dist(c);
          if (dmin > best) { best = dmin; pos = c; }
        }
    level_push_out(&g.L, &pos.x, &pos.z, 0.0f, r, PL_STEP, BODY_FLY);
  } else {
    // On foot it must fit with its size, and where it can get out of: the corner of a spawn point
    // can be a pocket too narrow for it. It appears in the largest connected part of the nodes
    // where it fits (0.6: the check of the maps makes sure that from there it gets near every
    // place of the zone; before, it was the part around a hero, who could be standing in a
    // pocket). The spawn points from the farthest to the nearest: the first with a node of that
    // part within 2.5 m, and at least MB_SPAWN_MIN from every hero, has it (the node nearest to
    // the point).
    bfree_build(g, r, FIT_EDGE);
    g.session.boss_free_t = g.session.boss_field_t = 0;
    g.session.boss_field_ok = false;
    level_fit_part(&g.L, g.session.boss_free, -1, g.session.boss_heap);
    const int ncell = g.session.boss_bw * g.session.boss_bh;
    auto fits = [&](int c) { return g.session.boss_free[c] == 2; };
    bool placed = false;
    bool tried[LV_MAX_SPAWN] = {};
    for (int n = 0; n < z.nspawn && n < LV_MAX_SPAWN && !placed; ++n) {
      int ks = -1;
      float far = -1.0f;
      for (int k = 0; k < z.nspawn && k < LV_MAX_SPAWN; ++k) {
        if (tried[k]) continue;
        const float dmin = players_dist(cell_center(&g.L, z.spawn[k][0], z.spawn[k][1]));
        if (dmin > far) { far = dmin; ks = k; }
      }
      if (ks < 0) break;
      tried[ks] = true;
      const Vec3 sp = cell_center(&g.L, z.spawn[ks][0], z.spawn[ks][1]);
      float near = 2.5f;
      for (int c = 0; c < ncell; ++c) {
        if (!fits(c)) continue;
        const Vec3 p = bcenter(g, c);
        const float ds = dist2d(p, sp);
        if (ds < near && players_dist(p) >= MB_SPAWN_MIN) { near = ds; pos = p; placed = true; }
      }
    }
    if (!placed) {                                           // no spawn point will do: the node of its part farthest from the players
      float far = -1.0f;
      for (int c = 0; c < ncell; ++c) {
        if (!fits(c)) continue;
        const Vec3 p = bcenter(g, c);
        const float dmin = players_dist(p);
        if (dmin > far) { far = dmin; pos = p; }
      }
    }
    g.session.boss_field_ok = false;
  }
  m.pos = v3(pos.x, 0.0f, pos.z);
  m.last_seen = m.way = m.pos;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (g.pl[j].active && g.pl[j].alive) {
      const float dd = dist2d(g.pl[j].pos, m.pos);
      if (dd < bd) { bd = dd; m.yaw = yaw_of(g.pl[j].pos.x - m.pos.x, g.pl[j].pos.z - m.pos.z); m.last_seen = g.pl[j].pos; }
    }
  for (int k = 0; k < 12; ++k) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_EARTH, rng_vec(g, 2.5f, 0.8f, 0.6f, 2.5f), 1.3f, 34);
  add_shake(g, 0.25f);
  plat_log("mini-boss: %s con %d di vita a %.1f %.1f (fotogramma %u)", d.name, (int)m.hp_max, (double)m.pos.x, (double)m.pos.z, g.tick);
  return slot;
}

bool miniboss_force(Game& g, int k) {
  if (k < 0 || k >= MAX_MONSTERS || !g.mo[k].alive || !g.mo[k].elite) return false;
  Monster& m = g.mo[k];
  m.rise = 0;
  m.cd = 0;
  m.el_cd = 0;
  m.el_act = EM_NONE;
  m.state = S_APPROACH;
  m.state_t = 0;
  m.target = -1;
  return true;
}

void monster_flee(Game& g, int k, int frames) {
  Monster& m = g.mo[k];
  if (!m.alive || m.elite) return;
  if (frames < 1) frames = 1;
  if (m.flee == 0 || frames < m.flee) m.flee = frames;
}

float boss_r(void) { return 1.25f; }
float boss_speed(Game& g) { return SPEED[stage_of(g)] * diff_speed(g); }
Vec3 boss_javelin_start(const Boss& b) { return b.pos + dir_yaw(b.face) * 0.4f + v3(0, 4.0f, 0); }

bool boss_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= BA_COUNT) return false;
  if (!has_target(g)) update_target(g);
  b.roar = 0;
  b.queued = BA_NONE;
  act_begin(g, act);
  return true;
}

void boss_start(Game& g) {
  Boss& b = g.boss;
  memset(&b, 0, sizeof(b));
  g.session.boss_field_ok = false;
  g.session.boss_free_t = g.session.boss_field_t = 0;
  if (g.L.boss == BOSS_NONE || g.zone != g.L.nzones - 1) return;
  bfree_build(g);
  const int np = count_active(g) > 0 ? count_active(g) : 1;
  b.alive = true;
  b.type = g.L.boss;
  b.pos = spawn_spot(g);
  b.hp_max = b.hp = BOSS_HP * (0.5f + 0.5f * (float)np) * diff_hp(g);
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
  plat_log("boss: gladiatore gigante con %d di vita", (int)b.hp_max);
}

void boss_update(Game& g) {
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
      bfree_build(g);
      g.session.boss_field_ok = false;
    }
  }

  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.act = BA_NONE;
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive) {                 // the reinforcements flee with him
        burst(g, monster_center(g.mo[k]), 8, PC_WHITE, 3.0f);
        g.mo[k].alive = false;
      }
    // His attacks still on their way disappear too: javelins in flight, marks on the ground.
    for (int i = 0; i < MAX_SHOTS; ++i)
      if (g.sh[i].alive && g.sh[i].owner == -2) {
        g.sh[i].alive = false;
        burst(g, g.sh[i].pos, 3, PC_BRONZE, 1.5f);
      }
    for (int i = 0; i < MAX_MARKERS; ++i) {
      Marker& m = g.mk[i];
      if (m.alive && (m.kind == MK_LOB || m.kind == MK_SWEEP || m.kind == MK_LANE || (m.kind == MK_ROOT && !m.done))) m.alive = false;
    }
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

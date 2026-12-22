// Monsters, mini-bosses and bosses: what is common to every planet. Spawning, the steps every
// monster takes each frame, targets, steering along the path field, moving among the obstacles,
// touch damage, lobbed shots, running away, keeping apart, the paths of the big walkers (bosses and
// mini-bosses on foot) and the moves the mini-bosses share. What each kind does on its own is in
// the file of its planet (game/sim/worlds/terra.cpp...), reached through the tables of
// game/sim/registry.h; the planets' files use this one through game/sim/monsters_int.h.
#include "game/sim/monsters_int.h"
#include "platform/plat.h"
#include <string.h>

namespace {

const int RISE_FRAMES = 36;
const float SPAWN_MIN_DIST = 4.5f;

void boss_push_monster(Game& g, Monster& m) {
  if (!g.boss.alive || g.boss.under || m.under) return;     // (0.7) under the ground nobody bumps into anybody
  const float r = monster_r(m) + boss_r(g);
  const float dx = m.pos.x - g.boss.pos.x, dz = m.pos.z - g.boss.pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d >= r) return;
  if (d < 1e-4f) { m.pos.z += r; return; }
  m.pos.x = g.boss.pos.x + dx / d * r;
  m.pos.z = g.boss.pos.z + dz / d * r;
}

}  // namespace

namespace mon {

float shoot_scale(Game& g) { return 1.0f + 0.12f * (float)g.loop; }

}  // namespace mon

namespace {

// (1.0) On foot and wider than a metre (not the mini-bosses, which have the field of their own size: elite_steer). MON_WIDE: the widest.
const float MON_WIDE = 0.7f;
bool is_wide(const Monster& m) { return !m.elite && !MONS[m.type].flying && MONS[m.type].r > 0.5f; }

// Can a monster at `from` see hero j? Not if they hide in a bush (player_visible_from) and, in a storm's
// wind (0.8), not farther than STORM_SIGHT: no new target beyond it, and the old one is followed to where it
// was seen last (Monster::last_seen, goal_of).
bool sees(Game& g, int j, Vec3 from) { return player_visible_from(g, j, from) && !storm_hides(g, g.pl[j].pos, from); }

}  // namespace

namespace mon {

// Target: the nearest standing player that the monster can see.
void pick_target(Game& g, Monster& m, int k) {
  if (m.target >= 0 && g.pl[m.target].alive && (g.tick + (unsigned)k) % 20u != 0u && sees(g, m.target, m.pos)) return;
  m.target = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || !sees(g, j, m.pos)) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d < bd) { bd = d; m.target = (int8_t)j; }
  }
}

// Wanted velocity toward (tx, tz): in a straight line if possible, otherwise along the path field. (0.9) A
// walker of another planet on a map of Venus goes round the lava, the acid and the crust.
void steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz) {
  const bool fl = MONS[m.type].flying;
  const bool cold = !fl && !MONS[m.type].hot && g.L.hot_cells > 0;
  const float ex = to.x - m.pos.x, ez = to.z - m.pos.z, d = sqrtf(ex * ex + ez * ez);
  if (d < 1e-4f) { *dvx = *dvz = 0.0f; return; }
  if (--m.repath <= 0) {
    m.repath = 8;
    m.direct = walk_clear(g, m.pos, to, monster_r(m) * 0.9f, fl, cold ? BODY_HOT : 0);
  }
  float dx = ex / d, dz = ez / d;
  // (1.0) A walker wider than a metre by its own field, where it fits; the common one only if from here that one leads nowhere.
  const bool led = !m.direct && is_wide(m) && g.session.mon_flow_wide_ok && flow_dir(g, g.session.mon_flow_wide, m.pos.x, m.pos.z, &dx, &dz);
  if (led) {
    // (dx, dz) are its way
  } else if (cold) {
    if (!m.direct && g.session.mon_flow_cold_ok) flow_dir(g, g.session.mon_flow_cold, m.pos.x, m.pos.z, &dx, &dz);
  } else if (!m.direct && g.session.mon_flow_ok) {
    flow_dir(g, g.session.mon_flow, m.pos.x, m.pos.z, &dx, &dz);
  }
  *dvx = dx * spd;
  *dvz = dz * spd;
}

// Body for collisions (0.5.1): walkers avoid the cenote like a wall, unless a strong push (bombs,
// Mochi's slam, close-range shots) throws them in. (0.9) The walkers of the other planets never step on the
// lava, the acid and the crust of Venus, even pushed (BODY_HOT); those of Venus walk on them.
int body_of(const Monster& m) {
  if (MONS[m.type].flying) return BODY_FLY;
  const int hot = MONS[m.type].hot ? 0 : BODY_HOT;
  if (m.elite) return BODY_WALK | BODY_PIT | hot;  // (0.6) a mini-boss is too heavy to be thrown in
  return (fabsf(m.kx) + fabsf(m.kz) > 2.0f ? BODY_WALK : BODY_WALK | BODY_PIT) | hot;
}

// Applies velocity and pushes, respecting obstacles and the boss; returns how far it moved.
float move(Game& g, Monster& m, float dvx, float dvz, float accel, bool face) {
  m.vx += (dvx - m.vx) * accel;
  m.vz += (dvz - m.vz) * accel;
  // Never more than 0.2 m per frame, pushes included: no jumping through obstacles.
  float mvx = (m.vx + m.kx) * DT, mvz = (m.vz + m.kz) * DT;
  // (0.8) Mars: the wind of a storm pushes whoever walks (not the flyers, the mini-bosses, whoever is under
  // the ground or braced in a marked move, nor in the lee of a windbreak). It faces where it walks.
  float wx, wz;
  const bool windy = !m.braced && !m.elite && !m.under && !MONS[m.type].flying && storm_push(g, m.pos, &wx, &wz);
  if (windy) {
    mvx += wx * DT;
    mvz += wz * DT;
  }
  // (0.11) Jupiter: a gust carries the flyers that go with the wind (the jellyfish: MonDef::windborne), never out over the void
  // (gust_carries); not in a marked move (braced). Through the same movement: never into a wall.
  float gx, gz;
  if (!m.braced && gust_carries(g, m, &gx, &gz)) {
    mvx += gx * DT;
    mvz += gz * DT;
  }
  // (0.14) Neptune: a sea current drags whoever walks on it (not the flyers, the mini-bosses, those that ride it).
  float fx, fz;
  if (g.L.flow_cells > 0 && !m.braced && !m.elite && !m.under && !MONS[m.type].flying && !MONS[m.type].undrifted && flow_at(g, m.pos, &fx, &fz)) {
    mvx += fx * DT;
    mvz += fz * DT;
  }
  const float mv = sqrtf(mvx * mvx + mvz * mvz);
  if (mv > 0.2f) { mvx *= 0.2f / mv; mvz *= 0.2f / mv; }
  const int body = body_of(m);
  // (0.13) Pushed on the slick ice of Uranus it slides on; against something solid it slams into it (ice_slams).
  const bool slick = (m.kx != 0.0f || m.kz != 0.0f) && !m.elite && !MONS[m.type].flying && on_ice(g, m.pos);
  const float px = m.kx, pz = m.kz;
  m.kx *= slick ? ICE_WEAR : 0.85f;
  m.kz *= slick ? ICE_WEAR : 0.85f;
  float nx = m.pos.x + mvx, nz = m.pos.z + mvz;
  level_push_out(&g.L, &nx, &nz, 0.0f, monster_r(m), PL_STEP, body);
  level_body_guard(&g.L, m.pos.x, m.pos.z, &nx, &nz, 0.0f, monster_r(m), PL_STEP, body);   // never inside an obstacle
  if (slick && ((fabsf(px) > SLAM_V && fabsf(nx - m.pos.x) < 0.3f * fabsf(mvx)) || (fabsf(pz) > SLAM_V && fabsf(nz - m.pos.z) < 0.3f * fabsf(mvz)))) {
    m.slam = 1;
    m.kx = m.kz = 0.0f;
  }
  const float moved = sqrtf((nx - m.pos.x) * (nx - m.pos.x) + (nz - m.pos.z) * (nz - m.pos.z));
  if (windy) {
    if (face && m.vx * m.vx + m.vz * m.vz > 0.04f) {
      const float diff = d_wrap_pi(yaw_of(m.vx, m.vz) - m.yaw);
      m.yaw = d_wrap_pi(m.yaw + clampf(diff, -10.0f * DT, 10.0f * DT));
    }
  } else if (face && moved > 1e-3f) {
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

void face_yaw(Monster& m, float yaw, float rate) {
  m.yaw = d_wrap_pi(m.yaw + clampf(d_wrap_pi(yaw - m.yaw), -rate * DT, rate * DT));
}

Vec3 goal_of(Game& g, const Monster& m) {
  if (m.target >= 0) return g.pl[m.target].pos;
  return m.last_seen;
}

void touch_damage(Game& g, Monster& m, float dmg, float knock, int cd) {
  if (m.cd > 0 || m.under) return;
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

Shot* lob(Game& g, int kind, int owner, Vec3 from, Vec3 dest, float T, float dmg, float r, float mark_r) {
  T = lob_time(g, T);                                       // (0.7) as high on every planet: longer where gravity is lower
  dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
  const Vec3 vel = v3((dest.x - from.x) / T, (dest.y - from.y + 0.5f * grav(g) * T * T) / T, (dest.z - from.z) / T);
  Shot* s = shot_new(g, kind, owner, from, vel);
  if (!s) return 0;
  s->dmg = dmg;
  s->r = r;
  s->dest = dest;
  marker_new(g, MK_LOB, dest, mark_r, (int)(T * 60.0f) + 1);
  return s;
}

}  // namespace mon

using namespace mon;

namespace {

// Walking monster thrown into the cenote by a push: splashes and defeated; the kill goes to whoever
// pushed it (push_by), if known. (0.7) Into a dry pit (a crevasse of the Moon) it raises dust instead:
// the style says which (MapStyleDef::pit_*).
void monster_fall(Game& g, int k) {
  Monster& m = g.mo[k];
  const MapStyleDef& st = map_style(g.L.style);
  for (int j = 0; j < 8; ++j) {
    const float a = D_TWO_PI * (float)j / 8.0f;
    if (st.pit_water) puff(g, m.pos + v3(0.0f, -0.6f, 0.0f), PK_PUFF, PC_WHITE, v3(d_cos(a) * 1.4f, 3.0f, d_sin(a) * 1.4f), 0.6f, 24);
    else puff(g, m.pos + v3(0.0f, -0.3f, 0.0f), PK_PUFF, st.pit_dust, v3(d_cos(a) * 1.0f, 2.0f, d_sin(a) * 1.0f), 0.8f, 30);
  }
  add_float_text(g, v3(m.pos.x, 1.4f, m.pos.z), 0xBFEFFF, st.pit_word);
  ev_sound(g, st.pit_sound, m.pos);
  plat_log("mostro %d (%s) caduto %s", k, MONS[m.type].name, st.pit_name);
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

// Monsters that don't overlap each other and don't walk into the players. (0.7) Those under the ground
// (Monster::under) bump into nobody.
void separate(Game& g) {
  Vec3 was[MAX_MONSTERS];
  for (int a = 0; a < MAX_MONSTERS; ++a) was[a] = g.mo[a].pos;
  for (int a = 0; a < MAX_MONSTERS; ++a) {
    Monster& ma = g.mo[a];
    if (!ma.alive || ma.rise > 0 || ma.under) continue;
    const bool fa = MONS[ma.type].flying, firm = ma.elite || MONS[ma.type].planted;      // (0.14) the tentacles do not budge either
    if (!fa && level_pit_at(&g.L, ma.pos.x, ma.pos.z)) {   // thrown into the cenote by a push
      monster_fall(g, a);
      continue;
    }
    for (int b = a + 1; b < MAX_MONSTERS; ++b) {
      Monster& mb = g.mo[b];
      if (!mb.alive || mb.rise > 0 || mb.under || MONS[mb.type].flying != fa) continue;
      const float dx = mb.pos.x - ma.pos.x, dz = mb.pos.z - ma.pos.z, d2 = dx * dx + dz * dz;
      const float mind = monster_r(ma) + monster_r(mb);
      if (d2 >= mind * mind || d2 < 1e-8f) continue;
      const float d = sqrtf(d2), k = 0.5f * fminf(mind - d, 0.08f) / d;    // little by little: no jumps
      if (firm != (mb.elite || MONS[mb.type].planted)) {   // (0.6) a mini-boss does not budge: the other one makes way
        Monster& o = firm ? mb : ma;
        const float s = firm ? 2.0f : -2.0f;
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
        if (firm) {                          // (0.6) ...and neither do the heroes push it: it moves them aside
          if (p.leap_n == 0) task_nudge_player(g, j, p.pos.x - dx * k * 1.5f, p.pos.z - dz * k * 1.5f);
          continue;
        }
        ma.pos.x += dx * k; ma.pos.z += dz * k;
      }
    const int body = body_of(ma);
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
  if (storm_on(g)) {                     // (0.8) in a storm's wind: only within STORM_SIGHT of a hero
    bool near = false;
    for (int j = 0; j < MAX_PLAYERS && !near; ++j) near = g.pl[j].active && g.pl[j].alive && dist2d(g.pl[j].pos, m.pos) <= STORM_SIGHT;
    if (!near) return false;
  }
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
  m.hp_max = m.hp = d.hp * diff_hp(g) * planet_hp(g);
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
  m.cd = d.cd;
  if (d.cd_rand > 0) m.cd += (int)(rng_next(g) % (uint32_t)d.cd_rand);     // one more number, only for the kinds that ask for it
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
      // (0.9) On a map with lava, acid or crust, for the walkers of the other planets (custom maps) the field
      // that goes round them.
      bool cold = false;
      if (g.L.hot_cells > 0)
        for (int k = 0; k < MAX_MONSTERS && !cold; ++k) cold = g.mo[k].alive && !MONS[g.mo[k].type].flying && !MONS[g.mo[k].type].hot;
      if (cold) flow_build(g, g.session.mon_flow_cold, goals, n, g.zone, FLOW_HOT_BLOCK);
      g.session.mon_flow_cold_ok = cold;
      bool wide = false;
      for (int k = 0; k < MAX_MONSTERS && !wide; ++k) wide = g.mo[k].alive && is_wide(g.mo[k]);
      if (wide) flow_build(g, g.session.mon_flow_wide, goals, n, g.zone, g.L.hot_cells > 0 ? FLOW_HOT_BLOCK : FLOW_HOT_FREE, false, MON_WIDE);
      g.session.mon_flow_wide_ok = wide;
    }
  }
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive) continue;
    m.braced = 0;                       // (0.8) its step says again whether it holds against the wind (mon::brace); running away, never
    if (m.flee > 0) {                   // (0.6) running away: no more attacks, and soon gone in a puff
      flee_step(g, m);
      continue;
    }
    if (m.rise > 0) { m.rise--; continue; }
    if (m.burn_t > 0 && !m.under) {     // combo cards: burning (it may also die here); (0.7) under the ground it waits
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
    if (m.stun_t > 0) {                 // (0.11) stunned (monster_stun): it stands still, its step skipped; only the pushes move it
      m.stun_t--;
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      continue;
    }
    const MonDef& d = MONS[m.type];
    if (m.elite && d.elite_update) d.elite_update(g, m, k);     // (0.6) mini-boss
    else d.update(g, m, k);
  }
  separate(g);
  if (g.phase == PH_FIGHT) rescue(g);
}

// --- big walkers: where a boss or a mini-boss on foot fits and where it passes ---------------------
//
// The giant gladiator (since 0.5.1) and the mini-bosses on foot (0.6) go around columns, crates and
// statues with a path field all of their own: nodes half a metre apart where they fit with their
// radius (level_fits: the same nodes the check of the maps with a mini-boss uses), and Dijkstra over
// them towards the target. One grid and one field at a time, in GameSession::boss_*.

namespace {

const float BCELL = FIT_CELL;                     // (0.6) the nodes of level_fits, shared with the map check

// Path field (Dijkstra with a heap): it starts from the free cells within 2.5 m of the target
// (5 m if there are none), each with its own distance; it passes only through cells where he fits.
// (0.6) part: the field of a mini-boss, over the part marked in boss_free (2: where it can get
// to, see elite_part) and towards one node of it (see field_build): it always covers its part.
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

}  // namespace

namespace mon {

// Does the circle of radius r at (x, z) touch no cell that stops walkers, with its center in the
// boss's zone (in hand-made maps with several zones he doesn't leave through the still-open gate)?
// (0.6: the rule is level_fits, which the check of the maps with a mini-boss uses too; (0.9) for the body of
// the big walker of the last grid_build.)
bool fits(Game& g, float x, float z, float r) {
  return level_fits(&g.L, g.zone, x, z, r, g.session.boss_body ? g.session.boss_body : BODY_WALK | BODY_PIT);
}

// From a to b in a straight line without touching anything (r: the gladiator's radius, or that of
// a mini-boss on foot, which since 0.6 uses these same paths). (0.12) Nor across the way of a block of the rings, unless one of the
// two is on it: then the block itself, where it is now.
bool line_ok(Game& g, Vec3 a, Vec3 b, float r) {
  const float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz);
  const int n = (int)(l / 0.3f) + 1;
  const bool blocks = g.L.nslides > 0, on = blocks && (level_slide_way(&g.L, a.x, a.z, r) >= 0 || level_slide_way(&g.L, b.x, b.z, r) >= 0);
  for (int k = 1; k <= n; ++k) {
    const float f = (float)k / (float)n;
    if (!fits(g, a.x + dx * f, a.z + dz * f, r)) return false;
    if (blocks && (on ? level_slide_at(&g.L, a.x + dx * f, a.z + dz * f, r) : level_slide_way(&g.L, a.x + dx * f, a.z + dz * f, r)) >= 0) return false;
  }
  return true;
}

// Free lane for a body of radius r from `from` towards yaw, at most max metres; *wall: it ends
// against an obstacle (or at the edge of the zone).
float lane_free(Game& g, Vec3 from, float yaw, float r, float max, bool flying, bool* wall) {
  const Vec3 d = dir_yaw(yaw);
  float s = 0.0f;
  *wall = false;
  while (s < max) {
    const float x = from.x + d.x * (s + 0.2f), z = from.z + d.z * (s + 0.2f);
    const bool ok = flying ? level_zone_at(&g.L, x, z) == g.zone && level_body_ok(&g.L, x, z, 0.0f, r - 0.02f, PL_STEP, BODY_FLY)
                           : fits(g, x, z, r - 0.02f) && level_slide_at(&g.L, x, z, r - 0.02f) < 0;   // (0.12: the blocks, where they are now)
    if (!ok) {
      *wall = true;
      break;
    }
    s += 0.2f;
  }
  return fminf(s, max);
}

// The node of the grid nearest to (x, z) and where a node is (0.6: level_fit_at and level_fit_node,
// with the nodes where boss_off says: in the middle of their half-metre squares for the gladiator,
// on the edges of the cells for the mini-bosses).
int node_at(Game& g, float x, float z) { return g.session.boss_bw > 0 ? level_fit_at(&g.L, g.session.boss_off, x, z) : -1; }

Vec3 node_pos(Game& g, int c) { return level_fit_node(&g.L, c, g.session.boss_off); }

// Crates and amphorae still whole (when one breaks, the free cells are rebuilt).
int crates_whole(Game& g) {
  int n = 0;
  for (int i = 0; i < g.L.ndyn; ++i) n += (g.L.dyn[i].type == C_BREAK || g.L.dyn[i].type == C_TARGET) && g.L.dyn[i].hp > 0.0f;
  return n;
}

void grid_build(Game& g, float r, float off, int body) {
  g.session.boss_bw = g.L.W * 2;
  g.session.boss_bh = g.L.H * 2;
  g.session.boss_off = off;
  g.session.boss_body = body;
  g.session.boss_crates = crates_whole(g);
  level_fit_grid(&g.L, g.zone, r, off, g.session.boss_free, body);
}

void field_build(Game& g, Vec3 goal, bool part) {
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
      if (g.session.boss_free[c] == 2) bd = fminf(bd, dist2d(node_pos(g, c), goal));
    const Vec3 chest = v3(goal.x, goal.y + 0.85f, goal.z);
    int best = -1;
    float bs = 1e30f;
    for (int c = 0; c < n; ++c) {
      if (g.session.boss_free[c] != 2) continue;
      const Vec3 p = node_pos(g, c);
      const float d = dist2d(p, goal);
      if (d > bd + 1.5f) continue;
      const float sc = d + (level_blocked(&g.L, v3(p.x, 1.2f, p.z), chest) ? 3.0f : 0.0f);
      if (sc < bs) { bs = sc; best = c; }
    }
    if (best >= 0) hset(g, best, 0);
  } else {
    const int gc = node_at(g, goal.x, goal.z);
    if (gc < 0) return;
    const int gx = gc % g.session.boss_bw, gz = gc / g.session.boss_bw;
    for (int r = 5; r <= 10 && g.session.boss_hn == 0; r += 5)
      for (int dz = -r; dz <= r; ++dz)
        for (int dx = -r; dx <= r; ++dx) {
          const int x = gx + dx, z = gz + dz;
          if (x < 0 || z < 0 || x >= g.session.boss_bw || z >= g.session.boss_bh || !g.session.boss_free[z * g.session.boss_bw + x]) continue;
          const int c = z * g.session.boss_bw + x;
          const float d = dist2d(node_pos(g, c), goal);
          if (d > (float)r * BCELL) continue;
          const int cost = (int)(d * 20.0f + 0.5f);
          if (cost < g.session.boss_field[c]) hset(g, c, cost);
        }
  }
  if (g.session.boss_hn == 0) return;
  while (g.session.boss_hn > 0) {
    const int c = hpop(g);
    // (0.12) The way of a block of the rings costs more (where the block is now, much more): it goes round it if it can.
    int more = 0;
    if (g.L.nslides > 0) {
      const Vec3 p = node_pos(g, c);
      more = level_slide_at(&g.L, p.x, p.z, 0.9f) >= 0 ? 200 : (level_slide_way(&g.L, p.x, p.z, 0.9f) >= 0 ? 40 : 0);
    }
    for (int j = 0; j < 8; ++j) {
      const int nb = bstep(g, c, j);
      if (nb < 0 || g.session.boss_hpos[nb] == -2) continue;
      const int nd = g.session.boss_field[c] + (j < 4 ? 10 : 14) + more;
      if (nd < g.session.boss_field[nb]) hset(g, nb, nd);
    }
  }
  g.session.boss_field_ok = true;
}

// Where to go along the field: the farthest cell on the downhill path (up to 6 steps) that can be
// reached in a straight line. WAY_NONE if the field doesn't reach this far, WAY_THERE if he is
// already in the cell nearest to the target that he can reach (the target is where he can't pass).
int field_way(Game& g, Vec3 p, Vec3* way, float r) {
  if (!g.session.boss_field_ok) return WAY_NONE;
  const int c = node_at(g, p.x, p.z);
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
    *way = node_pos(g, best);
    return WAY_GO;
  }
  int cur = c, pick = -1;
  for (int k = 0; k < 6; ++k) {
    int bn = -1, bv = g.session.boss_field[cur];
    for (int j = 0; j < 8; ++j) {
      const int nb = bstep(g, cur, j);
      if (nb >= 0 && g.session.boss_field[nb] < bv) { bv = g.session.boss_field[nb]; bn = nb; }
    }
    if (bn < 0 || (pick >= 0 && !line_ok(g, p, node_pos(g, bn), r))) break;
    pick = cur = bn;
  }
  if (pick < 0) return WAY_THERE;
  *way = node_pos(g, pick);
  return WAY_GO;
}

// Where a boss on foot starts: cell B, moved as much as needed if it doesn't fit there or if it is
// less than 4 m from the players' starting points (hand-made maps).
Vec3 boss_spot(Game& g, float r) {
  const ZoneDef& z = g.L.zones[g.zone];
  auto ok = [&](Vec3 p) {
    if (!fits(g, p.x, p.z, r)) return false;
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (dist2d(p, z.start[i]) < 4.0f) return false;
    return true;
  };
  const Vec3 B = g.L.boss_pos;
  if (ok(B)) return B;
  Vec3 best = B;
  float bd = 1e30f;
  for (int c = 0; c < g.session.boss_bw * g.session.boss_bh; ++c) {
    const Vec3 p = node_pos(g, c);
    if (!g.session.boss_free[c] || level_zone_at(&g.L, p.x, p.z) != g.zone || !ok(p)) continue;
    const float d = dist2d(p, B);
    if (d < bd) { bd = d; best = p; }
  }
  plat_log("boss: la casella B non va bene (ostacolo o partenze vicine), parte da %.1f %.1f", (double)best.x, (double)best.z);
  return best;
}

void boss_sweep_away(Game& g, int col) {
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive) {                 // the reinforcements flee with it
      burst(g, monster_center(g.mo[k]), 8, PC_WHITE, 3.0f);
      g.mo[k].alive = false;
    }
  // Its attacks still on their way disappear too: shots in flight, marks on the ground.
  for (int i = 0; i < MAX_SHOTS; ++i)
    if (g.sh[i].alive && g.sh[i].owner == -2) {
      g.sh[i].alive = false;
      burst(g, g.sh[i].pos, 3, col, 1.5f);
    }
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (m.alive && (m.kind == MK_LOB || m.kind == MK_SWEEP || m.kind == MK_LANE || m.kind == MK_WAVE || m.kind == MK_POOL ||
                    (m.kind == MK_ROOT && !m.done)))
      m.alive = false;
  }
}

}  // namespace mon

// --- mini-bosses (0.6) -----------------------------------------------------------------------------
//
// The giant, crowned version of a monster that ends a map (tasks.cpp calls it when the last zone
// is done): a Monster with elite set, ELITE_SCALE bigger also for the collisions, with
// MonDef::elite_hp_k times the health of its kind (times 0.5 + 0.5 per player, times the round),
// 1.5 times the damage and 0.9 times the speed. Slowed half as much, never thrown into the cenote,
// it does not make way for anybody. Each has the moves of its kind, marked in red on the ground
// before they hit, and calls reinforcements (summoned, like a boss's): MonDef::elite_update, in the
// file of its planet, with the helpers below.
// On foot they follow the path field of the big walkers, built for their size (the arenas have no
// mini-boss: the two never meet).

namespace {

const float ELITE_DMG_K = 1.5f, ELITE_SPEED_K = 0.9f;
const int ELITE_RISE = 60;

}  // namespace

namespace mon {

float elite_slow(const Monster& m) { return m.slow_t > 0 ? 0.5f + 0.5f * m.slow_k : 1.0f; }

// (0.6) Where a mini-boss on foot can get to: the nodes where it fits, and among them, marked
// with 2 in boss_free, the part connected to the node it stands on (pushed against an obstacle,
// off the nodes: the nearest one within 2 m; none: the largest part). A hero in a corner that it
// cannot enter is outside this part.
void elite_part(Game& g, const Monster& m) {
  grid_build(g, monster_r(m), FIT_EDGE, monster_walk_body(m.type));
  const int c = node_at(g, m.pos.x, m.pos.z);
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
        const float d = dist2d(node_pos(g, nb), m.pos);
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
  if (m.target >= 0 && g.pl[m.target].alive && (g.tick + (unsigned)k) % 20u != 0u && sees(g, m.target, m.pos)) return;
  m.target = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || !sees(g, j, m.pos)) continue;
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
    const int here = node_at(g, m.pos.x, m.pos.z);
    if (here >= 0 && g.session.boss_free[here] == 1) elite_part(g, m);       // a charge took it through a gap, into another part
    const float stop = r + PL_R, k = d > stop ? (d - stop) / d : 0.0f;       // up to where it touches the target
    m.direct = line_ok(g, m.pos, v3(m.pos.x + ex * k, 0.0f, m.pos.z + ez * k), r);
    if (!m.direct) {
      if (!g.session.boss_field_ok || dist2d(to, g.session.boss_goal) > 1.0f || ++g.session.boss_field_t >= 4) {
        g.session.boss_field_t = 0;
        field_build(g, to, true);
      }
      if (field_way(g, m.pos, &m.way, r) != WAY_GO) m.way = m.pos;     // as near as it gets: it stays there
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

float beam_len(const Game& g, Vec3 from, float yaw, float max, float y) {
  const Vec3 d = dir_yaw(yaw), a = v3(from.x, from.y + y, from.z);
  float t;
  int hx, hz;
  if (!level_trace(&g.L, a, a + d * max, &t, &hx, &hz)) return max;
  return max * t;
}

int beam_blow(Game& g, Vec3 from, float yaw, float len, float half_w, float dmg, float knock) {
  return lane_blow(g, from, yaw, len, half_w, dmg, knock);
}

bool bounce_move(Game& g, Monster& m, float* dx, float* dz, float speed) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const float r = monster_r(m), step = fmaxf(speed * DT, 0.02f);
  auto free_at = [&](float x, float z) {
    return x - r >= zd.wx0 && x + r <= zd.wx1 && z - r >= zd.wz0 && z + r <= zd.wz1 && level_body_ok(&g.L, x, z, 0.0f, r, PL_STEP, BODY_FLY);
  };
  bool bounced = false;
  if (!free_at(m.pos.x + *dx * step, m.pos.z + *dz * step)) {
    // What stops it: a wall across its way (the side it comes to), or a corner (both): turned like a marble.
    const bool bx = !free_at(m.pos.x + *dx * step, m.pos.z), bz = !free_at(m.pos.x, m.pos.z + *dz * step);
    if (bx) *dx = -*dx;
    if (bz) *dz = -*dz;
    if (!bx && !bz) {                            // the edge of a corner taken straight on: back the way it came
      *dx = -*dx;
      *dz = -*dz;
    }
    bounced = true;
    if (!free_at(m.pos.x + *dx * step, m.pos.z + *dz * step)) {
      // Still stuck (pushed into a corner, or out of the free ground): towards the middle of the zone.
      const float cx = 0.5f * (zd.wx0 + zd.wx1) - m.pos.x, cz = 0.5f * (zd.wz0 + zd.wz1) - m.pos.z, cl = sqrtf(cx * cx + cz * cz);
      if (cl > 1e-3f) {
        *dx = cx / cl;
        *dz = cz / cl;
      }
    }
  }
  move(g, m, *dx * speed, *dz * speed, 1.0f, true);
  return bounced;
}

int lane_blow(Game& g, Vec3 from, float yaw, float len, float half_w, float dmg, float knock) {
  const Vec3 d = dir_yaw(yaw);
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || p.pos.y > from.y + 0.4f) continue;     // in the air it passes below
    const float vx = p.pos.x - from.x, vz = p.pos.z - from.z;
    const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    if (along < -PL_R || along > len + PL_R || fabsf(across) > half_w + PL_R) continue;
    if (!hurt_player(g, j, dmg, p.pos - d, 0.0f)) continue;
    push_player(g, j, d.x * knock, d.z * knock, 0);
    n++;
  }
  return n;
}

// --- (0.11) Jupiter: the charge along a lane, the lightning that jumps, the blow in a sector -------------------------

float charge_len(Game& g, const Monster& m, float yaw, float max, bool* wall) {
  const Vec3 d = dir_yaw(yaw);
  const float r = monster_r(m);
  const int body = monster_walk_body(m.type);
  float s = 0.0f;
  *wall = false;
  while (s < max) {
    const float x = m.pos.x + d.x * (s + 0.2f), z = m.pos.z + d.z * (s + 0.2f);
    if (!level_fits(&g.L, g.zone, x, z, r - 0.02f, body)) {
      *wall = true;
      break;
    }
    s += 0.2f;
  }
  return fminf(s, max);
}

void charge_begin(Game& g, Monster& m, float yaw, float len, float speed, int wind, bool wall) { lane_begin(g, m, yaw, len, speed, wind, wall); }

int charge_run(Game& g, Monster& m, float speed, float dmg, float top, float side) {
  const float r = monster_r(m);
  const Vec3 d = dir_yaw(m.el_yaw);
  brace(m);                                        // on its mark: no wind takes it off it
  m.vx = d.x * speed;
  m.vz = d.z * speed;
  const float want = fminf(speed * DT, fmaxf(0.0f, m.el_len - m.el_run));   // never past the end of its lane
  const float moved = move(g, m, d.x * want / DT, d.z * want / DT, 1.0f, false);
  m.el_run += moved;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || ((m.hitmask >> j) & 1u) || p.pos.y > top) continue;
    if (dist2d(p.pos, m.pos) > r + PL_R + 0.15f) continue;
    m.hitmask |= (uint8_t)(1u << j);
    // Thrown aside, out of the lane, on the side they were on (the push of the hit: never into a hole where they are guarded).
    const float s = (p.pos.x - m.pos.x) * d.z - (p.pos.z - m.pos.z) * d.x;
    const Vec3 n = s >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    hurt_player(g, j, dmg, p.pos - n, side);
    add_shake(g, 0.08f);
  }
  const bool stopped = want > 1e-4f && moved < want * 0.4f;
  if (!stopped && m.el_run < m.el_len - 1e-3f) return CHARGE_RUN;
  m.vx = m.vz = 0.0f;
  // Its own lane mark fades (the one with its direction: another charging at the same time keeps its own). A lane that ended
  // against something (charge_len's wall, kept in its mark: Marker::crash) is a crash at its end too.
  bool crash = stopped;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& mk = g.mk[i];
    if (!mk.alive || mk.kind != MK_LANE || mk.yaw != m.el_yaw) continue;
    crash |= mk.crash;
    if (mk.life > mk.t + 4) mk.life = mk.t + 4;
  }
  if (crash) {
    burst(g, m.pos + v3(d.x * r, 0.6f, d.z * r), 8, PC_CLOUD, 3.0f);
    add_shake(g, 0.1f);
    return CHARGE_WALL;
  }
  return CHARGE_DONE;
}

namespace {

// A lane of the lightning from a to b (on the ground), marked: MK_LANE 2 * half wide, filling in `wind` frames.
void chain_mark(Game& g, Vec3 a, Vec3 b, float half, int wind) {
  const float len = dist2d(a, b);
  Marker* mk = marker_new(g, MK_LANE, v3(a.x, 0.0f, a.z), half, wind + 8);
  if (!mk) return;
  mk->yaw = len > 1e-3f ? yaw_of(b.x - a.x, b.z - a.z) : 0.0f;
  mk->len = len;
  mk->fire_at = wind;
}

}  // namespace

int chain_plan(Game& g, Monster& m, Vec3 from, float range, float hop, int hops, float half, int wind) {
  if (hops > 3) hops = 3;                          // (Monster::chain: the start and three heroes)
  m.nchain = 0;
  m.chain[0] = v3(from.x, 0.0f, from.z);
  uint8_t used = 0;
  Vec3 last = m.chain[0];
  for (int n = 0; n < hops; ++n) {
    int best = -1;
    float bd = n == 0 ? range : hop;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || ((used >> j) & 1u)) continue;
      const float d = dist2d(p.pos, last);
      if (d < bd) {
        bd = d;
        best = j;
      }
    }
    if (best < 0) break;
    used |= (uint8_t)(1u << best);
    const Vec3 to = v3(g.pl[best].pos.x, 0.0f, g.pl[best].pos.z);
    chain_mark(g, last, to, half, wind);
    m.chain[++m.nchain] = to;
    last = to;
  }
  return m.nchain;
}

int chain_fire(Game& g, Monster& m, float half, float dmg, float knock) {
  uint8_t hit = 0;
  int n = 0;
  for (int s = 0; s < m.nchain; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    const float len = dist2d(a, b);
    const Vec3 d = len > 1e-3f ? v3((b.x - a.x) / len, 0.0f, (b.z - a.z) / len) : v3(0.0f, 0.0f, 1.0f);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || ((hit >> j) & 1u) || p.pos.y > 0.5f) continue;   // in the air it passes below
      const float vx = p.pos.x - a.x, vz = p.pos.z - a.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
      if (along < -PL_R || along > len + PL_R || fabsf(across) > half + PL_R) continue;
      hit |= (uint8_t)(1u << j);
      if (!hurt_player(g, j, dmg, p.pos - d, 0.0f)) continue;
      push_player(g, j, d.x * knock, d.z * knock, 0);
      n++;
    }
    Shot* sh = shot_new(g, SK_BOLT, -1, v3(a.x, 0.9f, a.z), v3(0.0f, 0.0f, 0.0f));
    if (sh) sh->dest = v3(b.x, 0.9f, b.z);
  }
  m.nchain = 0;
  return n;
}

int sector_blow(Game& g, Vec3 from, float yaw, float r, float half, float dmg, float knock, float top) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || p.pos.y > top) continue;
    const float dx = p.pos.x - from.x, dz = p.pos.z - from.z, d = sqrtf(dx * dx + dz * dz);
    if (d > r + PL_R) continue;
    if (d > 0.5f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / d) continue;
    if (hurt_player(g, j, dmg, from, knock)) n++;
  }
  return n;
}

// --- (0.9) swimming in the lava ---------------------------------------------------------------------
// A swimmer (a monster or the boss under the lava: Monster::under, Boss::under) moves only over the lava
// cells 'L' of the current zone: from cell to cell (8 neighbours, never cutting the corner of a cell that is
// not lava), its centre always on the lava. It comes out where the lava touches free ground (the shore).
// (0.11) On the maps whose holes are the void of the clouds (MapStyleDef::pit_clouds: Jupiter) the cells 'O' too: what is
// said here of the lava is said of them (lava_cell).

namespace {

int16_t g_swim[LV_MAX_H][LV_MAX_W];   // (scratch of swim_way: steps over the lava from the goal; no state of the game)
uint8_t g_lake[LV_MAX_H][LV_MAX_W];   // (scratch of lava_shore: the cells of one lake)

bool lava_cell(const Game& g, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) return false;
  const uint8_t c = g.L.cell[cz][cx];
  return c == C_LAVA || (c == C_PIT && map_style(g.L.style).pit_clouds);     // (0.11) the void of the clouds
}

// Free ground beside a lava cell: a cell of the zone that is not lava and stops nobody who walks.
bool shore_ground(const Game& g, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < g.L.W && cz < g.L.H && g.L.zone[cz][cx] == g.zone && !lava_cell(g, cx, cz) &&
         !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
}

}  // namespace

bool swim_cell(const Game& g, int cx, int cz) { return lava_cell(g, cx, cz); }

bool lava_under(const Game& g, Vec3 p) {
  int cx, cz;
  return level_cell(&g.L, p.x, p.z, &cx, &cz) && lava_cell(g, cx, cz);
}

// Is there room at c for a body of radius r (walls, rocks... not the lava; (0.11) nor the void of the clouds, where it swims)?
static bool lava_room(const Game& g, Vec3 c, float r) {
  const int body = map_style(g.L.style).pit_clouds ? BODY_WALK : BODY_WALK | BODY_PIT;
  return r <= 0.0f || level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, body);
}

bool swim_land(const Game& g, Vec3 at, Vec3 toward, float r, Vec3* out) {
  int cx, cz;
  if (!level_cell(&g.L, at.x, at.z, &cx, &cz)) return false;
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  const Vec3 mid = cell_center(&g.L, cx, cz);
  float bd = 1e30f;
  bool found = false;
  for (int k = 0; k < 4; ++k) {
    const int x = cx + D4[k][0], z = cz + D4[k][1];
    if (!shore_ground(g, x, z)) continue;
    // From the middle of the cell beside it inland, a quarter of a metre at a time, as far as a big body needs (its whole body
    // off the void: the eel king, wider than a cell): the first point where it fits, on the ground of the zone.
    for (float s = 1.0f; s <= 1.0f + r + 0.3f; s += 0.25f) {
      const Vec3 c = v3(mid.x + (float)D4[k][0] * s, 0.0f, mid.z + (float)D4[k][1] * s);
      int lx, lz;
      if (!level_cell(&g.L, c.x, c.z, &lx, &lz) || !shore_ground(g, lx, lz)) break;
      if (!level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      const float d = dist2d(c, toward);
      if (d < bd) {
        bd = d;
        *out = c;
        found = true;
      }
      break;
    }
  }
  return found;
}

bool lava_nearest(const Game& g, Vec3 p, float max, Vec3* out, float fit_r) {
  const ZoneDef& zd = g.L.zones[g.zone];
  float bd = max;
  bool found = false;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      if (!lava_cell(g, cx, cz)) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      if (!lava_room(g, c, fit_r)) continue;
      const float d = dist2d(c, p);
      if (d < bd) { bd = d; *out = c; found = true; }
    }
  return found;
}

bool lava_shore(const Game& g, Vec3 p, Vec3* out, const Vec3* lake, float fit_r) {
  const ZoneDef& zd = g.L.zones[g.zone];
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  if (lake) {                                   // the cells of the lake of `lake` (8 neighbours, as swim_way)
    int lx, lz;
    if (!level_cell(&g.L, lake->x, lake->z, &lx, &lz) || !lava_cell(g, lx, lz)) return false;
    for (int cz = zd.z0; cz <= zd.z1; ++cz)
      for (int cx = zd.x0; cx <= zd.x1; ++cx) g_lake[cz][cx] = 0;
    static int16_t q[LV_MAX_W * LV_MAX_H][2];
    static const int D8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
    int qn = 0, qh = 0;
    g_lake[lz][lx] = 1;
    q[qn][0] = (int16_t)lx;
    q[qn][1] = (int16_t)lz;
    qn++;
    while (qh < qn) {
      const int x = q[qh][0], z = q[qh][1];
      qh++;
      for (int k = 0; k < 8; ++k) {
        const int nx = x + D8[k][0], nz = z + D8[k][1];
        if (!lava_cell(g, nx, nz) || g_lake[nz][nx]) continue;
        if (k >= 4 && (!lava_cell(g, nx, z) || !lava_cell(g, x, nz))) continue;
        g_lake[nz][nx] = 1;
        q[qn][0] = (int16_t)nx;
        q[qn][1] = (int16_t)nz;
        qn++;
      }
    }
  }
  float bd = 1e30f;
  bool found = false;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      if (!lava_cell(g, cx, cz) || (lake && !g_lake[cz][cx])) continue;
      bool shore = false;
      for (int k = 0; k < 4 && !shore; ++k) shore = shore_ground(g, cx + D4[k][0], cz + D4[k][1]);
      if (!shore) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      if (!lava_room(g, c, fit_r)) continue;
      const float d = dist2d(c, p);
      if (d < bd) { bd = d; *out = c; found = true; }
    }
  return found;
}

int swim_way(Game& g, Vec3 from, Vec3 to, Vec3* way) {
  int fx, fz, tx, tz;
  if (!level_cell(&g.L, from.x, from.z, &fx, &fz) || !level_cell(&g.L, to.x, to.z, &tx, &tz) || !lava_cell(g, fx, fz) || !lava_cell(g, tx, tz))
    return WAY_NONE;
  if (fx == tx && fz == tz) {
    *way = v3(to.x, 0.0f, to.z);
    return dist2d(from, to) < 0.05f ? WAY_THERE : WAY_GO;
  }
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) g_swim[cz][cx] = -1;
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  static const int D8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
  int qn = 0, qh = 0;
  g_swim[tz][tx] = 0;
  q[qn][0] = (int16_t)tx;
  q[qn][1] = (int16_t)tz;
  qn++;
  while (qh < qn && g_swim[fz][fx] < 0) {
    const int x = q[qh][0], z = q[qh][1];
    qh++;
    for (int k = 0; k < 8; ++k) {
      const int nx = x + D8[k][0], nz = z + D8[k][1];
      if (!lava_cell(g, nx, nz) || g_swim[nz][nx] >= 0) continue;
      if (k >= 4 && (!lava_cell(g, nx, z) || !lava_cell(g, x, nz))) continue;   // no corner of the shore cut
      g_swim[nz][nx] = (int16_t)(g_swim[z][x] + 1);
      q[qn][0] = (int16_t)nx;
      q[qn][1] = (int16_t)nz;
      qn++;
    }
  }
  if (g_swim[fz][fx] < 0) return WAY_NONE;              // another lake
  int bx = -1, bz = -1, best = g_swim[fz][fx];
  for (int k = 0; k < 8; ++k) {
    const int nx = fx + D8[k][0], nz = fz + D8[k][1];
    if (!lava_cell(g, nx, nz) || g_swim[nz][nx] < 0 || g_swim[nz][nx] >= best) continue;
    if (k >= 4 && (!lava_cell(g, nx, fz) || !lava_cell(g, fx, nz))) continue;
    best = g_swim[nz][nx];
    bx = nx;
    bz = nz;
  }
  if (bx < 0) return WAY_NONE;
  *way = best == 0 ? v3(to.x, 0.0f, to.z) : cell_center(&g.L, bx, bz);
  return WAY_GO;
}

Vec3 swim_step(Game& g, Vec3 pos, Vec3 way, float step) {
  const float dx = way.x - pos.x, dz = way.z - pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d < 1e-4f) return pos;
  const float k = fminf(step, d) / d;
  const Vec3 np = v3(pos.x + dx * k, pos.y, pos.z + dz * k);
  if (lava_under(g, np)) return np;
  if (lava_under(g, v3(np.x, 0.0f, pos.z))) return v3(np.x, pos.y, pos.z);   // along the shore
  if (lava_under(g, v3(pos.x, 0.0f, np.z))) return v3(pos.x, pos.y, np.z);
  return pos;
}

float swim(Game& g, Monster& m, Vec3 to, float spd) {
  if (--m.repath <= 0 || dist2d(m.pos, m.way) < 0.25f) {
    m.repath = 6;
    Vec3 w;
    m.way = swim_way(g, m.pos, to, &w) == WAY_GO ? w : m.pos;
  }
  const Vec3 np = swim_step(g, m.pos, m.way, spd * DT);
  const float moved = dist2d(np, m.pos);
  if (moved > 1e-4f) m.yaw = d_wrap_pi(m.yaw + clampf(d_wrap_pi(yaw_of(np.x - m.pos.x, np.z - m.pos.z) - m.yaw), -8.0f * DT, 8.0f * DT));
  m.vx = (np.x - m.pos.x) / DT;
  m.vz = (np.z - m.pos.z) / DT;
  m.kx = m.kz = 0.0f;
  m.pos.x = np.x;
  m.pos.z = np.z;
  m.phase = d_wrap_pi(m.phase + moved * 5.0f);
  return moved;
}

}  // namespace mon

float miniboss_hp(Game& g, int type) {
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  return MONS[type].hp * MONS[type].elite_hp_k * (0.5f + 0.5f * (float)np) * diff_hp(g) * planet_hp(g);
}

int miniboss_find(const Game& g) {
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].elite) return k;
  return -1;
}

int miniboss_spawn(Game& g, int type) {
  if (!monster_elite_ok(type)) return -1;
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
  m.el_swarm = ELITE_SWARM_EVERY;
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
    grid_build(g, r, FIT_EDGE, monster_walk_body(type));
    g.session.boss_free_t = g.session.boss_field_t = 0;
    g.session.boss_field_ok = false;
    level_fit_part(&g.L, g.session.boss_free, -1, g.session.boss_heap);
    const int ncell = g.session.boss_bw * g.session.boss_bh;
    auto in_part = [&](int c) { return g.session.boss_free[c] == 2; };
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
        if (!in_part(c)) continue;
        const Vec3 p = node_pos(g, c);
        const float ds = dist2d(p, sp);
        if (ds < near && players_dist(p) >= MB_SPAWN_MIN) { near = ds; pos = p; placed = true; }
      }
    }
    if (!placed) {                                           // no spawn point will do: the node of its part farthest from the players
      float far = -1.0f;
      for (int c = 0; c < ncell; ++c) {
        if (!in_part(c)) continue;
        const Vec3 p = node_pos(g, c);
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

void monster_stun(Game& g, int k, int frames) {
  Monster& m = g.mo[k];
  if (!m.alive || m.elite || m.under || m.flee > 0 || m.rise > 0 || frames <= 0) return;
  if (m.stun_t < frames) m.stun_t = frames;
  // Whatever move it had begun is dropped: it starts again from its first state, as one just come out (never a blow without
  // its mark; a mark left on the ground fades on its own).
  m.state = 0;
  m.state_t = 20;
  m.windup = 0;
  m.hitmask = 0;
  m.nchain = 0;
  m.vx = m.vz = 0.0f;
  if (m.cd < 20) m.cd = 20;
}

// --- the boss of the map ----------------------------------------------------------------------------
//
// One at a time, in Game::boss; what it is and does is its row in BOSSES (registry.h) and its
// functions in the file of its planet. A map without a boss leaves g.boss cleared (type 0, not
// alive): the update of that row finds nothing to do.

static const BossDef& boss_def(const Game& g) { return BOSSES[g.boss.type >= 0 && g.boss.type < NBOSSES ? g.boss.type : 0]; }

// (0.8) A boss with two bodies (Phobos and Deimos) says its size now in Boss::body_r, body_h.
float boss_r(const Game& g) { return g.boss.body_r > 0.0f ? g.boss.body_r : boss_def(g).r; }
float boss_h(const Game& g) { return g.boss.body_h > 0.0f ? g.boss.body_h : boss_def(g).h; }
float boss_hurt(const Game& g, float dmg) { return boss_def(g).hurt ? boss_def(g).hurt(g, dmg) : dmg; }
bool boss_on_lane(const Game& g) { return g.boss.alive && !g.boss.under && boss_def(g).on_lane && boss_def(g).on_lane(g); }
bool boss_force_act(Game& g, int act) { return g.boss.alive && boss_def(g).force_act && boss_def(g).force_act(g, act); }
// (0.10) Boss::dead_t is 1 in the step of its defeat and grows by one at every step after it (up to 1000).
bool boss_waits(const Game& g) { return !g.boss.alive && g.boss.dead_t > 0 && g.boss.dead_t <= BOSS_DONE_WAIT; }

void boss_fly(Game& g, float h) {
  g.boss.fly_h = h > 0.0f ? h : 0.0f;
  g.boss.under = g.boss.fly_h >= BOSS_ALOFT;     // high up nothing hits it and nobody bumps into it
}

void boss_start(Game& g) {
  Boss& b = g.boss;
  memset(&b, 0, sizeof(b));
  g.session.boss_field_ok = false;
  g.session.boss_free_t = g.session.boss_field_t = 0;
  if (g.L.boss <= BOSS_NONE || g.L.boss >= NBOSSES) return;
  b.type = g.L.boss;
  if (g.zone != g.L.nzones - 1) return;
  const BossDef& d = BOSSES[b.type];
  const int np = count_active(g) > 0 ? count_active(g) : 1;
  b.alive = true;
  b.hp_max = b.hp = d.hp * (0.5f + 0.5f * (float)np) * diff_hp(g);
  d.start(g);
  plat_log("boss: %s con %d di vita", d.name, (int)b.hp_max);
}

void boss_update(Game& g) { boss_def(g).update(g); }

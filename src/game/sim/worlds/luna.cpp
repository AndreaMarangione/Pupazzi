// The Moon (0.7): its monsters (lunar fleas, crater moles, spitters, regolith golems) and their
// mini-bosses (queen flea, giant mole, ancient golem). Their rows are in MONS (worlds/registry.cpp),
// the states they share with their drawings in worlds/luna.h; what they share with the monsters of
// the other planets is in monsters.cpp (namespace mon, monsters_int.h).
//
// PLACEHOLDERS of the contract of the Moon (docs/pianeti/luna.md): simple behaviours, close to the
// Earth's, that work with the common mechanics of 0.7 (Monster::under, the shock waves MK_WAVE, the
// lobbed stones SK_STONE, player_launch). The final ones are written in this file.
#include "game/sim/worlds/luna.h"
#include "game/sim/worlds/terra.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace luna {

using namespace mon;

namespace {

const float MOLE_SPRING_R = 1.1f;                  // the circle where the mole springs out
const int MOLE_MARK_T = 42, MOLE_OUT_T = 240, MOLE_DIVE_T = 24, MOLE_UNDER_MAX = 420;
const float SPIT_RANGE = 10.0f, SPIT_NEAR = 5.5f, SPIT_STONE_R = 1.0f, SPIT_STONE_T = 1.15f;
const int SPIT_LOAD_T = 40, SPIT_GAP = 14;
const float GOLEM_WAVE_R = 5.0f, GOLEM_WAVE_DMG = 22.0f;
const int GOLEM_WAVE_T = 75;
const int EL_SWARM_CAP = 8;

// Whoever is within r of c, on the ground: dmg, a push away from c and thrown up h metres.
void spring_hit(Game& g, Vec3 c, float r, float dmg, float h) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || p.pos.y > 0.6f || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, d = sqrtf(dx * dx + dz * dz);
    if (hurt_player(g, j, dmg, c, 3.0f) && d > 1e-3f) player_launch(g, j, h, dx / d * 1.5f, dz / d * 1.5f);
  }
}

// Dust of the Moon around p (a monster that dives or comes out).
void dust(Game& g, Vec3 p, int n, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * 0.3f, 0.1f, d_sin(a) * 0.3f), PK_PUFF, PC_REGOLITH, v3(d_cos(a) * 1.6f, 1.0f, d_sin(a) * 1.6f), size, 26);
  }
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

// Placeholder: the scarabs' swarm, hopping (its row says it flies: crevasses and low walls under it).
// The height follows the hops, never below 0.55 m: the shots of the heroes (0.85 m) find it.
void flea(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float ph = (float)g.tick * 0.12f + (float)k * 1.7f;
  const float hop = fabsf(d_sin(ph));
  m.fly = 0.55f + 0.6f * hop;
  if (hop < 0.06f && (k % 3) == 0 && ((g.tick + (unsigned)k) & 7u) == 0u) ev_sound(g, SND_FLEA_HOP, m.pos);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  float dvx = 0.0f, dvz = 0.0f;
  steer(g, m, goal_of(g, m), m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    hurt_player(g, j, m.dmg, m.pos, 2.0f);
    ev_sound(g, SND_FLEA_POUNCE, m.pos);
    m.cd = 50;
    if (d > 1e-3f) {
      m.kx -= (p.pos.x - m.pos.x) / d * 4.0f;
      m.kz -= (p.pos.z - m.pos.z) / d * 4.0f;
    }
    break;
  }
}

// Placeholder: out of the ground it is the scorpion (its charge); every few seconds it dives and runs
// under the ground (Monster::under) after its target, marks the spot and springs out there, throwing
// whoever is in the circle up into the air.
void mole(Game& g, Monster& m, int k) {
  switch (m.state) {
    case MOLE_DIVE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.under = 1;
      m.state = MOLE_UNDER;
      m.state_t = 0;
      dust(g, m.pos, 6, 0.8f);
      return;
    case MOLE_UNDER: {
      pick_target(g, m, k);
      const Vec3 to = goal_of(g, m);
      const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
      float dvx = 0.0f, dvz = 0.0f;
      steer(g, m, to, m.speed * 1.25f * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      if (((g.tick + (unsigned)k) % 5u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_REGOLITH, v3(0, 0.7f, 0), 0.7f, 18);
      if (((g.tick + (unsigned)k) % 45u) == 0u) ev_sound(g, SND_MOLE_DIG, m.pos);
      if ((m.target >= 0 && dist2d(to, m.pos) < 0.5f) || ++m.state_t >= MOLE_UNDER_MAX) {
        m.state = MOLE_MARK;
        m.windup = m.state_t = MOLE_MARK_T;
        m.vx = m.vz = 0.0f;
        marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), MOLE_SPRING_R, MOLE_MARK_T);
      }
      return;
    }
    case MOLE_MARK:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.under = 0;
      m.state = S_RECOVER;            // out: a moment stunned, then the scorpion's moves
      m.state_t = 40;
      m.el_t = 0;
      spring_hit(g, m.pos, MOLE_SPRING_R, m.dmg, 1.6f);
      dust(g, m.pos, 10, 1.1f);
      burst(g, m.pos + v3(0, 0.4f, 0), 8, PC_BASALT, 3.5f);
      add_shake(g, 0.08f);
      ev_sound(g, SND_MOLE_OUT, m.pos);
      m.sq_v += 3.0f;
      return;
    default:
      break;
  }
  terra::scorpion(g, m, k);
  if (m.state == S_APPROACH && ++m.el_t >= MOLE_OUT_T) {
    m.el_t = 0;
    m.state = MOLE_DIVE;
    m.windup = m.state_t = MOLE_DIVE_T;
    ev_sound(g, SND_MOLE_DIG, m.pos);
    m.sq_v -= 2.0f;
  }
}

// Placeholder: keeps its distance like the terracotta archer, then fills its cheeks and spits three
// lobbed stones (SK_STONE, each with its mark), at the target and at its two sides.
void spitter(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float slow = m.slow_t > 0 ? m.slow_k : 1.0f;
  if (m.state == SPIT_LOAD) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
    if (--m.state_t > 0) return;
    m.state = SPIT_THROW;
    m.state_t = 3;                    // stones still to throw
    m.windup = 1;
    return;
  }
  if (m.state == SPIT_THROW) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.windup > 0) return;
    if (m.target >= 0 && g.pl[m.target].alive) {
      const Player& t = g.pl[m.target];
      m.cdx = t.pos.x;
      m.cdz = t.pos.z;
      face_to(m, t.pos, 20.0f);
    }
    const Vec3 from = m.pos + dir_yaw(m.yaw) * 0.35f + v3(0, 0.75f, 0), side = dir_yaw(m.yaw + D_HALF_PI);
    const float off = m.state_t == 3 ? 0.0f : (m.state_t == 2 ? 1.6f : -1.6f);
    lob(g, SK_STONE, -1, from, v3(m.cdx, 0.0f, m.cdz) + side * off, SPIT_STONE_T, m.dmg, SPIT_STONE_R, SPIT_STONE_R);
    ev_sound(g, SND_SPIT, m.pos);
    m.sq_v -= 1.2f;
    m.windup = SPIT_GAP;
    if (--m.state_t > 0) return;
    m.state = SPIT_KEEP;
    m.cd = (int)(150.0f / shoot_scale(g));
    return;
  }
  m.state = SPIT_KEEP;
  float dvx = 0.0f, dvz = 0.0f;
  const float spd = m.speed * slow;
  if (m.target >= 0) {
    const Player& t = g.pl[m.target];
    const float d = dist2d(t.pos, m.pos);
    if (d <= SPIT_RANGE + 2.0f && !level_blocked(&g.L, m.pos + v3(0, 1.0f, 0), player_chest(t))) {
      const float ux = (t.pos.x - m.pos.x) / fmaxf(d, 1e-3f), uz = (t.pos.z - m.pos.z) / fmaxf(d, 1e-3f);
      if (d < SPIT_NEAR) {            // too close: it backs off, slowly
        dvx = -ux * spd * 0.6f;
        dvz = -uz * spd * 0.6f;
      }
      move(g, m, dvx, dvz, 0.15f, false);
      face_to(m, t.pos, 5.0f);
      if (m.cd == 0 && d <= SPIT_RANGE && d >= 2.5f) {
        m.state = SPIT_LOAD;
        m.windup = m.state_t = SPIT_LOAD_T;
        m.reveal = SPIT_LOAD_T + 60;
      }
      return;
    }
  }
  steer(g, m, goal_of(g, m), spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg * 0.4f, 3.0f, 60);
}

// Placeholder: the terracotta warrior's heavy blow; when it falls, the shock wave runs out on the
// ground from its feet (MK_WAVE): whoever is on the ground when it passes takes it, jumping avoids it.
void golem(Game& g, Monster& m, int k) {
  const int before = m.state;
  terra::warrior(g, m, k);
  if (before == S_WINDUP && m.state == S_RECOVER) {
    wave_new(g, v3(m.pos.x, 0.0f, m.pos.z), GOLEM_WAVE_R, GOLEM_WAVE_T, GOLEM_WAVE_DMG * diff_dmg(g));
    dust(g, m.pos, 8, 1.0f);
    ev_sound(g, SND_GOLEM_STOMP, m.pos);
    ev_sound(g, SND_SHOCKWAVE, m.pos);
  }
}

// --- mini-bosses ---------------------------------------------------------------------------------------

// Placeholder: it flies and stings like the golden scarab; every ten seconds four fleas around it, if
// fewer than eight monsters are in the zone.
void flea_queen(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m), hover = 1.15f + ELITE_FLY;
  pick_target(g, m, k);
  if (--m.el_swarm <= 0) {
    m.el_swarm = ELITE_SWARM_EVERY;
    if (count_monsters(g) < EL_SWARM_CAP) elite_call(g, m, MO_PULCE, 4, true);
  }
  m.fly += (hover + 0.25f * fabsf(d_sin((float)g.tick * 0.1f + (float)k)) - m.fly) * 0.2f;
  float dvx = 0.0f, dvz = 0.0f;
  steer(g, m, goal_of(g, m), m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > r + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    hurt_player(g, j, m.dmg, m.pos, 3.0f);
    ev_sound(g, SND_FLEA_POUNCE, m.pos);
    m.cd = 50;
    if (d > 1e-3f) {
      m.kx -= (p.pos.x - m.pos.x) / d * 4.0f;
      m.kz -= (p.pos.z - m.pos.z) / d * 4.0f;
    }
    break;
  }
}

// Placeholder: on foot after its target; from 2 to 9 m with a free lane it digs at a run along it
// under the ground (the lane marked first, MK_LANE: whoever stays on it is hit and thrown aside) and
// springs out at its end. At half health, once, three moles.
void giant_mole(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_TALPA, 3, false);
  }
  if (m.el_act == EM_DIG) {
    if (m.state == S_WINDUP) {
      face_yaw(m, m.el_yaw, 8.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = S_CHARGE;
      m.yaw = m.el_yaw;
      m.under = 1;
      dust(g, m.pos, 8, 1.2f);
      ev_sound(g, SND_MOLE_DIG, m.pos);
      return;
    }
    if ((++m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.0f, 0), 1.2f, 18);
    if (!lane_run(g, m, 8.0f * slow, m.dmg, 1.0f)) return;
    m.under = 0;
    m.el_act = EM_NONE;
    m.state = S_RECOVER;
    m.state_t = 50;
    dust(g, m.pos, 12, 1.5f);
    burst(g, m.pos + v3(0, 0.6f, 0), 10, PC_BASALT, 4.0f);
    add_shake(g, 0.15f);
    ev_sound(g, SND_MOLE_OUT, m.pos);
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  switch (m.state) {
    case S_APPROACH: {
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      touch_damage(g, m, m.dmg * 0.55f, 4.0f, 48);
      if (m.target >= 0 && m.cd == 0 && d < 9.0f && d > 2.0f) {
        const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
        bool wall;
        const float free = lane_free(g, m.pos, yaw, r, 11.0f, false, &wall);
        if (free >= d - (r + PL_R + 0.3f) && free >= 2.0f) {
          lane_begin(g, m, yaw, fminf(free, clampf(d + 2.0f, 5.0f, 11.0f)), 8.0f, 45, wall);
          m.el_act = EM_DIG;
          m.state = S_WINDUP;
          m.state_t = 45;
          ev_sound(g, SND_MOLE_DIG, m.pos);
        }
      }
      break;
    }
    default:
      move(g, m, 0.0f, 0.0f, 0.25f, false);
      if (--m.state_t <= 0) {
        m.state = S_APPROACH;
        m.cd = (int)(110.0f / shoot_scale(g));
      }
      break;
  }
}

// Placeholder: on foot after its target. Near it, it raises its foot (the circle at its feet, 0.8 s)
// and stomps twice: two waves in a row. From afar a boulder (a stone with a bigger circle). At 2/3 and
// at 1/3 of its health two spitters.
void ancient_golem(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    elite_call(g, m, MO_SPUTASASSI, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
  }
  if (m.el_act == EM_WAVES) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    ++m.el_t;
    if (m.el_t == 48 || m.el_t == 80) {
      wave_new(g, v3(m.pos.x, 0.0f, m.pos.z), GOLEM_WAVE_R + 1.0f, GOLEM_WAVE_T, m.dmg * 0.8f);
      dust(g, m.pos, 10, 1.4f);
      add_shake(g, 0.2f);
      ev_sound(g, SND_GOLEM_STOMP, m.pos);
      ev_sound(g, SND_SHOCKWAVE, m.pos);
      m.sq_v -= 3.0f;
    }
    if (m.el_t >= 110) {
      m.el_act = EM_NONE;
      m.cd = (int)(90.0f / shoot_scale(g));
    }
    return;
  }
  if (m.el_act == EM_BOULDER) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 5.0f);
    if (++m.el_t == 36 && m.target >= 0) {
      const Player& t = g.pl[m.target];
      lob(g, SK_STONE, -1, m.pos + v3(0, monster_h(m), 0), t.pos + v3(t.vx * 0.6f, 0.0f, t.vz * 0.6f), 1.4f, m.dmg, 1.8f, 1.8f);
      ev_sound(g, SND_BOULDER, m.pos);
      m.sq_v -= 2.0f;
    }
    if (m.el_t >= 60) {
      m.el_act = EM_NONE;
      m.cd = (int)(80.0f / shoot_scale(g));
    }
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg * 0.6f, 6.0f, 60);
  if (m.target < 0 || m.cd > 0) return;
  if (d < 3.5f) {
    m.el_act = EM_WAVES;
    m.el_t = 0;
    marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), r + 1.2f, 48);
  } else if (d > 6.0f && d < 14.0f) {
    m.el_act = EM_BOULDER;
    m.el_t = 0;
  }
}

}  // namespace luna

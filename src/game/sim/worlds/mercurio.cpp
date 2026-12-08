// Mercury (0.10): its monsters (lizards, crystals, sparks, iron golems) and their mini-bosses (the sun monitor, the
// prism, the glowing golem). Their rows are in MONS (worlds/registry.cpp), the states they share with their drawings
// in worlds/mercurio.h; what they share with the monsters of the other planets is in monsters.cpp (namespace mon,
// monsters_int.h: the beam along a lane is mon::beam_*, the flyers that bounce off the walls mon::bounce_move), the
// tongue that pulls in player.cpp (pull_player), the rocket fist and the pools of molten iron in combat.cpp.
//
// PLACEHOLDERS of the contract of Mercury (docs/pianeti/mercurio.md, slice M1): simple behaviours that work with the
// common mechanics of 0.10 (the sun and its flare: sun_on; the beam: beam_len, beam_blow; the bounces: bounce_move;
// the pull: pull_player; the fist: fist_new; the iron: pool_new(POOL_IRON)). Every blow is marked on the ground before
// it comes. The final ones are written in this file.
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace mercurio {

using namespace mon;

namespace {

// Lizard: spurts of LIZARD_SPURT frames (plus up to LIZARD_SPURT_RAND), still LIZARD_PAUSE_T between two; within
// LIZARD_REACH of its target, seen straight, the tongue (TONGUE_LEN along its lane, marked LIZARD_AIM_T); whoever is
// caught is hit and pulled PULL_DIST metres towards it at PULL_V (pull_player: never into a hole, against a wall, onto
// what burns). In the flare of the sun FLARE_K times faster.
const int LIZARD_SPURT = 36, LIZARD_SPURT_RAND = 24, LIZARD_PAUSE_T = 14, LIZARD_REST_T = 24, LIZARD_CD = 90;
const float LIZARD_REACH = 3.0f, FLARE_K = 1.3f;
const int PULL_T = (int)(PULL_DIST / PULL_V * 60.0f + 0.5f);
// Crystal: it keeps CRYSTAL_NEAR to CRYSTAL_FAR metres from its target; within CRYSTAL_RANGE the beam.
const float CRYSTAL_NEAR = 7.0f, CRYSTAL_FAR = 10.0f, CRYSTAL_RANGE = 10.5f, BEAM_KNOCK = 3.0f;
const int CRYSTAL_DIM_T = 30, CRYSTAL_CD = 150;
// Spark: it stings by touching (SPARK_KNOCK), then SPARK_CD frames of pause.
const float SPARK_KNOCK = 2.0f;
const int SPARK_CD = 40;
// Iron golem: the fist at a target FIST_MIN to FIST_MAX metres away; GOLEM_REST_T still after it; by touching
// GOLEM_TOUCH_K of its damage.
const float FIST_MIN = 2.0f, FIST_MAX = 8.0f, GOLEM_TOUCH_K = 0.5f, GOLEM_KNOCK = 5.0f;
const int GOLEM_REST_T = 30, GOLEM_CD = 160;
// Mini-bosses. The sun monitor: the long tongue (LONG_TONGUE metres, marked LONG_AIM_T frames, it pulls LONG_PULL
// metres); the tail all round itself (TAIL_R, marked TAIL_WIND frames) at a hero within TAIL_FROM, every TAIL_EVERY.
const float LONG_TONGUE = 6.0f, LONG_HALF = 0.45f, LONG_PULL = 1.8f, LONG_FROM = 6.0f;
const int LONG_AIM_T = 60;
const float TAIL_R = 2.6f, TAIL_FROM = 2.6f, TAIL_KNOCK = 6.0f;
const int TAIL_WIND = 48, TAIL_EVERY = 240;
// The prism: three beams FAN_A apart (five in the flare), marked FAN_WIND frames.
const float FAN_A = PRISM_FAN_A;
const int FAN_WIND = 60;
// The glowing golem: two fists, the second FIST2_GAP frames after the first (its lane marked FIST2_AIM_T); the molten
// walk: it glows MOLTEN_WIND frames, then for MOLTEN_T frames a pool of iron (IRON_R) every MOLTEN_STAMP frames where it
// stamps, every MOLTEN_EVERY frames.
const int FIST2_GAP = 24, FIST2_AIM_T = 30;
const float GOLEM_KEEP = 3.5f;          // the glowing golem walks up to this far from its target
const int MOLTEN_WIND = 60, MOLTEN_T = 240, MOLTEN_STAMP = 40, MOLTEN_EVERY = 600;
const float IRON_R = 1.0f;
const int EL_SWARM_CAP = 8;

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }
float flare_k(const Game& g) { return sun_on(g) ? FLARE_K : 1.0f; }

// Is p (a hero's feet) in the lane from `from` towards yaw, len long and 2 * half wide (its body touching it)?
bool in_lane(Vec3 from, float yaw, float len, float half, Vec3 p) {
  const Vec3 d = dir_yaw(yaw);
  const float vx = p.x - from.x, vz = p.z - from.z;
  const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= len + PL_R && fabsf(across) <= half + PL_R;
}

// Whether it sees its target straight from the height `eye` (Monster::los), looked at again every 6 frames
// (Monster::los_t); no target, nothing seen.
void look(Game& g, Monster& m, float eye) {
  if (m.target < 0) {
    m.los = false;
    return;
  }
  if (--m.los_t > 0) return;
  m.los_t = 6;
  m.los = !level_blocked(&g.L, m.pos + v3(0, eye, 0), player_chest(g.pl[m.target]));
}

// The lane marked on the ground from `from` towards yaw: it fills in `wind` frames and stays `stay` more.
Marker* lane_mark(Game& g, Vec3 from, float yaw, float len, float half, int wind, int stay) {
  Marker* mk = marker_new(g, MK_LANE, v3(from.x, from.y, from.z), half, wind + stay);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = wind;
  }
  return mk;
}

// The yaw from the monster to its goal.
float yaw_to(const Monster& m, Vec3 to) { return yaw_of(to.x - m.pos.x, to.z - m.pos.z); }

// A phase of `t` frames that the drawing follows (Monster::windup, counting down in Monster::state_t).
void phase(Monster& m, int state, int t) {
  m.state = state;
  m.windup = m.state_t = t > 0 ? t : 1;
}

// --- the tongue ---

// The tongue lashes along its lane: whoever has their feet on the ground in it (not who jumps over it) is hit and
// marked in Monster::hitmask, to be pulled.
void tongue_lash(Game& g, Monster& m, float len, float half, float dmg) {
  m.hitmask = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > m.pos.y + 0.4f || !in_lane(m.pos, m.el_yaw, len, half, p.pos)) continue;
    if (hurt_player(g, j, dmg, m.pos, 0.0f)) m.hitmask |= (uint8_t)(1u << j);
  }
  const Vec3 d = dir_yaw(m.el_yaw);
  for (int s = 1; s <= 4; ++s)
    puff(g, m.pos + d * (len * (float)s / 4.0f) + v3(0, 0.4f, 0), PK_PUFF, PC_MOLTEN, v3(0, 0.4f, 0), 0.35f, 12);
  ev_sound(g, SND_LIZARD_TONGUE, m.pos);
  m.sq_v -= 2.0f;
}

// Those caught by the tongue are pulled towards the monster (never nearer than its body).
void tongue_pull(Game& g, Monster& m) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if ((m.hitmask >> j) & 1u) pull_player(g, j, m.pos, PULL_V, monster_r(m) + PL_R + 0.2f);
}

// --- the beam ---

// A beam marked from the monster towards yaw (as long as the walls let it): Monster::el_yaw, el_len.
void beam_begin(Game& g, Monster& m, float yaw, int wind) {
  m.el_yaw = m.yaw = yaw;
  m.el_len = beam_len(g, m.pos, yaw, BEAM_LEN, BEAM_Y);
  lane_mark(g, m.pos, yaw, m.el_len, BEAM_HALF, wind, BEAM_SHOW_T);
  ev_sound(g, SND_CRYSTAL_CHARGE, m.pos);
}

// The flash of a beam along its lane (the drawing of the beam itself is in the view: these are the sparkles).
void beam_sparkles(Game& g, Vec3 from, float yaw, float len) {
  const Vec3 d = dir_yaw(yaw);
  for (float s = 0.5f; s < len; s += 1.5f) puff(g, from + d * s + v3(0, BEAM_Y, 0), PK_SPARK, PC_CRYSTAL, v3(0, 0.8f, 0), 0.3f, 14);
  ev_sound(g, SND_CRYSTAL_BEAM, from);
}

// Is another crystal (or the prism) already charging its beam at hero t? One beam at a time on the same hero.
bool beam_busy(const Game& g, const Monster& self, int t) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (!o.alive || &o == &self || o.target != t || o.type != MO_CRISTALLO) continue;
    if (o.state == CRYSTAL_CHARGE) return true;
  }
  return false;
}

// --- the fist ---

// The fist from the golem's arm along the lane already marked (Monster::el_yaw, el_len): the golem waits for it, braced,
// as long as it takes to go and come back.
void fist_throw(Game& g, Monster& m, float dmg) {
  const Vec3 from = m.pos + dir_yaw(m.el_yaw) * (monster_r(m) * 0.5f) + v3(0, FIST_Y, 0);
  fist_new(g, -1, from, m.el_yaw, m.el_len, FIST_V, dmg);
  m.sq_v -= 3.0f;
  phase(m, GOLEM_FIST, (int)(2.0f * m.el_len / FIST_V * 60.0f) + 6);
}

// The lane of a fist marked towards yaw (as long as the walls let it).
void fist_aim(Game& g, Monster& m, float yaw, int wind) {
  m.el_yaw = m.yaw = yaw;
  m.el_len = fist_reach(g, m.pos + v3(0, FIST_Y, 0), yaw, FIST_LEN);
  lane_mark(g, m.pos, yaw, m.el_len, FIST_HALF, wind, (int)(2.0f * m.el_len / FIST_V * 60.0f) + 4);
}

// A walker after its goal (on foot: the mini-bosses along their own path field).
void walk_after(Game& g, Monster& m, float spd, float near) {
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  if (dist2d(to, m.pos) > near) {
    if (m.elite) elite_steer(g, m, to, spd, &dvx, &dvz);
    else steer(g, m, to, spd, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.2f, true);
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

// Placeholder: it runs in spurts after its target (faster in the flare); within 3 m, seen straight, it stops and the
// lane of its tongue is marked in front of it (0.5 s), then the tongue: whoever is still in the lane is hit and pulled
// 1.2 m towards it.
void lizard(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  look(g, m, 0.5f);
  if (m.state_t > 0) m.state_t--;
  switch (m.state) {
    case LIZARD_AIM:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 10.0f);
      if (m.state_t > 0) return;
      tongue_lash(g, m, m.el_len, TONGUE_HALF, m.dmg);
      phase(m, LIZARD_PULL, PULL_T);
      return;
    case LIZARD_PULL:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      tongue_pull(g, m);
      if (m.state_t > 0) return;
      phase(m, LIZARD_REST, LIZARD_REST_T);
      m.cd = (int)((float)LIZARD_CD / shoot_scale(g));
      return;
    case LIZARD_REST:
    case LIZARD_PAUSE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
      if (m.state_t > 0) return;
      {
        const int spurt = LIZARD_SPURT + (int)(rng_next(g) % (uint32_t)LIZARD_SPURT_RAND);
        phase(m, LIZARD_RUN, spurt);
      }
      return;
    default:
      break;
  }
  if (m.state != LIZARD_RUN) phase(m, LIZARD_RUN, LIZARD_SPURT);
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && m.cd <= 0 && d <= LIZARD_REACH && m.los) {
    m.el_yaw = yaw_to(m, to);
    m.el_len = beam_len(g, m.pos, m.el_yaw, TONGUE_LEN, 0.5f);
    lane_mark(g, m.pos, m.el_yaw, m.el_len, TONGUE_HALF, LIZARD_AIM_T, 4);
    phase(m, LIZARD_AIM, sun_on(g) ? LIZARD_AIM_T * 3 / 4 : LIZARD_AIM_T);
    m.vx = m.vz = 0.0f;
    m.sq_v += 2.0f;
    return;
  }
  walk_after(g, m, m.speed * slow_of(m) * flare_k(g), monster_r(m) + PL_R);
  if ((m.state_t & 7) == 0) ev_sound(g, SND_LIZARD_RUN, m.pos);
  if (m.state_t <= 0) phase(m, LIZARD_PAUSE, LIZARD_PAUSE_T);
}

// Placeholder: it glides slowly, keeping 7 to 10 m from its target; within reach, seen straight and with no other
// crystal charging at the same hero, it charges (the lane marked 0.8 s, 0.5 s in the flare), then the beam along the
// lane for an instant: the walls stop it, whoever left the lane is not hit.
void crystal(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  look(g, m, BEAM_Y);
  if (m.state_t > 0) m.state_t--;
  if (m.state == CRYSTAL_CHARGE) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if ((m.state_t % 6) == 0) puff(g, m.pos + v3(0, monster_h(m) * 0.8f, 0), PK_SPARK, PC_CRYSTAL, v3(0, 0.6f, 0), 0.3f, 12);
    if (m.state_t > 0) return;
    beam_blow(g, m.pos, m.el_yaw, m.el_len, BEAM_HALF, m.dmg, BEAM_KNOCK);
    beam_sparkles(g, m.pos, m.el_yaw, m.el_len);
    m.sq_v -= 2.0f;
    phase(m, CRYSTAL_BEAM, CRYSTAL_DIM_T);
    m.cd = (int)((float)CRYSTAL_CD / shoot_scale(g));
    return;
  }
  if (m.state == CRYSTAL_BEAM && m.state_t > 0) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    return;
  }
  m.state = CRYSTAL_KEEP;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  float dvx = 0.0f, dvz = 0.0f;
  if (d < CRYSTAL_NEAR && m.target >= 0) {               // too near: away from it
    const float a = yaw_of(m.pos.x - to.x, m.pos.z - to.z);
    steer(g, m, m.pos + dir_yaw(a) * 2.0f, spd, &dvx, &dvz);
  } else if (d > CRYSTAL_FAR || !m.los) {
    steer(g, m, to, spd, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.15f, false);
  if (m.target >= 0) face_to(m, g.pl[m.target].pos, 3.0f);
  if (m.target < 0 || m.cd > 0 || !m.los || d > CRYSTAL_RANGE || beam_busy(g, m, m.target)) return;
  const int wind = sun_on(g) ? CRYSTAL_FLARE_T : CRYSTAL_CHARGE_T;
  beam_begin(g, m, yaw_to(m, g.pl[m.target].pos), wind);
  phase(m, CRYSTAL_CHARGE, wind);
}

// Placeholder: it flies straight and bounces off the walls and the edges of the zone; at every bounce it turns towards
// its target. Whoever it touches is stung.
void spark(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  m.fly += (SPARK_HOVER + 0.12f * d_sin((float)g.tick * 0.31f + (float)k) - m.fly) * 0.2f;
  if (m.state != SPARK_FLY || (m.cdx == 0.0f && m.cdz == 0.0f)) {
    const Vec3 to = goal_of(g, m);
    const float a = dist2d(to, m.pos) > 0.1f ? yaw_to(m, to) : m.yaw;
    m.cdx = d_sin(a);
    m.cdz = d_cos(a);
    m.state = SPARK_FLY;
  }
  if (bounce_move(g, m, &m.cdx, &m.cdz, m.speed * slow_of(m))) {
    if (m.target >= 0) {
      const Vec3 t = g.pl[m.target].pos;
      const float dx = t.x - m.pos.x, dz = t.z - m.pos.z, l = sqrtf(dx * dx + dz * dz);
      if (l > 0.1f) {
        m.cdx = dx / l;
        m.cdz = dz / l;
      }
    }
    ev_sound(g, SND_SPARK_BOUNCE, m.pos);
    puff(g, m.pos + v3(0, m.fly, 0), PK_SPARK, PC_ENERGY, v3(0, 0.5f, 0), 0.25f, 10);
  }
  m.yaw = yaw_of(m.cdx, m.cdz);
  const int cd = m.cd;
  touch_damage(g, m, m.dmg, SPARK_KNOCK, SPARK_CD);
  if (cd <= 0 && m.cd > 0) ev_sound(g, SND_SPARK_ZAP, m.pos);
}

// Placeholder: slow after its target; at 2 to 8 m, seen straight, the arm drawn back with the lane of the fist marked
// (0.7 s), then the fist along it and back along the same one (whoever stays in the middle takes it twice); it waits
// for it braced. Whoever touches it takes half its damage.
void iron_golem(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  look(g, m, FIST_Y);
  if (m.state_t > 0) m.state_t--;
  switch (m.state) {
    case GOLEM_AIM:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 6.0f);
      if (m.state_t > 0) return;
      fist_throw(g, m, m.dmg);
      return;
    case GOLEM_FIST:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if (m.state_t > 0) return;
      phase(m, GOLEM_REST, GOLEM_REST_T);
      m.cd = (int)((float)GOLEM_CD / shoot_scale(g));
      return;
    case GOLEM_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t > 0) return;
      break;
    default:
      break;
  }
  m.state = GOLEM_WALK;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  walk_after(g, m, m.speed * slow_of(m), monster_r(m) + PL_R);
  if ((g.tick + (unsigned)k * 7u) % 36u == 0u && (m.vx != 0.0f || m.vz != 0.0f)) ev_sound(g, SND_IRON_STEP, m.pos);
  touch_damage(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK, 50);
  if (m.target < 0 || m.cd > 0 || !m.los || d < FIST_MIN || d > FIST_MAX) return;
  if (fist_reach(g, m.pos + v3(0, FIST_Y, 0), yaw_to(m, to), FIST_LEN) < d * 0.6f) return;   // a wall right in front
  fist_aim(g, m, yaw_to(m, to), GOLEM_AIM_T);
  phase(m, GOLEM_AIM, GOLEM_AIM_T);
  m.vx = m.vz = 0.0f;
}

// --- mini-bosses ---------------------------------------------------------------------------------------

// Placeholder: on foot after its target; the long tongue (its lane 6 m marked 1 s: whoever is caught is pulled 1.8 m)
// and, at a hero near, the tail all round itself (its circle marked 0.8 s). At half health, once, three lizards.
void sun_monitor(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  look(g, m, 0.6f);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    if (count_monsters(g) < EL_SWARM_CAP + 3) elite_call(g, m, MO_LUCERTOLA, 3, false);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.state_t > 0) m.state_t--;
  if (m.el_act == EM_LONG_TONGUE) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    ++m.el_t;
    if (m.el_t < LONG_AIM_T) {
      m.state = LIZARD_AIM;
      face_yaw(m, m.el_yaw, 8.0f);
      return;
    }
    if (m.el_t == LONG_AIM_T) {
      tongue_lash(g, m, m.el_len, LONG_HALF, m.dmg);
      phase(m, LIZARD_PULL, (int)(LONG_PULL / PULL_V * 60.0f + 0.5f));
    }
    if (m.state == LIZARD_PULL) {
      tongue_pull(g, m);
      if (m.state_t > 0) return;
      phase(m, LIZARD_REST, LIZARD_REST_T);
    }
    if (m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = LIZARD_RUN;
    m.cd = (int)(100.0f / shoot_scale(g));
    return;
  }
  if (m.el_act == EM_TAIL_SPIN) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    ++m.el_t;
    m.yaw = d_wrap_pi(m.yaw + (m.el_t < TAIL_WIND ? 2.0f : 14.0f) * DT);
    if (m.el_t == TAIL_WIND) {
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || p.pos.y > m.pos.y + 0.4f || dist2d(p.pos, m.pos) > TAIL_R + PL_R * 0.5f) continue;
        hurt_player(g, j, m.dmg, m.pos, TAIL_KNOCK);
      }
      burst(g, m.pos + v3(0, 0.3f, 0), 10, PC_CRATER, 4.0f);
      add_shake(g, 0.2f);
      ev_sound(g, SND_LIZARD_RUN, m.pos);
    }
    if (m.el_t < TAIL_WIND + 24) return;
    m.el_act = EM_NONE;
    m.state = LIZARD_RUN;
    m.el_cd = (int)((float)TAIL_EVERY / shoot_scale(g));
    m.cd = 40;
    return;
  }
  m.state = LIZARD_RUN;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  walk_after(g, m, m.speed * elite_slow(m) * flare_k(g), monster_r(m) + PL_R);
  if (m.target >= 0 && m.el_cd <= 0 && d <= TAIL_FROM + monster_r(m)) {   // (before its touch: that one sets Monster::cd)
    m.el_act = EM_TAIL_SPIN;
    m.el_t = 0;
    marker_new(g, MK_LOB, v3(m.pos.x, m.pos.y, m.pos.z), TAIL_R, TAIL_WIND);
    return;
  }
  touch_damage(g, m, m.dmg * 0.4f, 4.0f, 48);
  if (m.target < 0 || m.cd > 0) return;
  if (d > LONG_FROM || !m.los) return;
  m.el_act = EM_LONG_TONGUE;
  m.el_t = 0;
  m.el_yaw = yaw_to(m, to);
  m.el_len = beam_len(g, m.pos, m.el_yaw, LONG_TONGUE, 0.5f);
  lane_mark(g, m.pos, m.el_yaw, m.el_len, LONG_HALF, LONG_AIM_T, 4);
  m.state = LIZARD_AIM;
  m.windup = m.state_t = LONG_AIM_T;
  m.vx = m.vz = 0.0f;
}

// Placeholder: it keeps its distance like the crystals; three beams in a fan (five in the flare), each along its lane
// marked 1 s; whoever is in one is hit once. At 2/3 and at 1/3 of its health four sparks around it.
void prism(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  look(g, m, BEAM_Y);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 4) elite_call(g, m, MO_SCINTILLA, 4 * (third - m.calls), true);
    m.calls = (uint8_t)third;
  }
  if (m.state_t > 0) m.state_t--;
  if (m.el_act == EM_BEAM_FAN) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    ++m.el_t;
    if (m.el_t < FAN_WIND) {
      m.state = CRYSTAL_CHARGE;
      return;
    }
    if (m.el_t == FAN_WIND) {
      const int n = (int)m.el_run;                       // the beams of this fan (3 or 5)
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || p.pos.y > m.pos.y + 0.4f) continue;
        for (int w = 0; w < n; ++w) {
          const float a = m.el_yaw + FAN_A * (float)(w - n / 2);
          const float len = beam_len(g, m.pos, a, BEAM_LEN, BEAM_Y);
          if (!in_lane(m.pos, a, len, BEAM_HALF, p.pos)) continue;
          const Vec3 d = dir_yaw(a);
          if (hurt_player(g, j, m.dmg, p.pos - d, 0.0f)) push_player(g, j, d.x * BEAM_KNOCK, d.z * BEAM_KNOCK, 0);
          break;
        }
      }
      for (int w = 0; w < n; ++w) {
        const float a = m.el_yaw + FAN_A * (float)(w - n / 2);
        beam_sparkles(g, m.pos, a, beam_len(g, m.pos, a, BEAM_LEN, BEAM_Y));
      }
      m.sq_v -= 3.0f;
      phase(m, CRYSTAL_BEAM, CRYSTAL_DIM_T);
    }
    if (m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = CRYSTAL_KEEP;
    m.cd = (int)(150.0f / shoot_scale(g));
    return;
  }
  m.state = CRYSTAL_KEEP;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * elite_slow(m);
  float dvx = 0.0f, dvz = 0.0f;
  if (d < CRYSTAL_NEAR && m.target >= 0) {
    const float a = yaw_of(m.pos.x - to.x, m.pos.z - to.z);
    elite_steer(g, m, m.pos + dir_yaw(a) * 2.0f, spd, &dvx, &dvz);
  } else if (d > CRYSTAL_FAR || !m.los) {
    elite_steer(g, m, to, spd, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.15f, false);
  if (m.target >= 0) face_to(m, g.pl[m.target].pos, 3.0f);
  if (m.target < 0 || m.cd > 0 || !m.los || d > CRYSTAL_RANGE + 1.0f) return;
  const int n = sun_on(g) ? 5 : 3;
  m.el_act = EM_BEAM_FAN;
  m.el_t = 0;
  m.el_run = (float)n;
  m.el_yaw = yaw_to(m, to);
  for (int w = 0; w < n; ++w) {
    const float a = m.el_yaw + FAN_A * (float)(w - n / 2);
    lane_mark(g, m.pos, a, beam_len(g, m.pos, a, BEAM_LEN, BEAM_Y), BEAM_HALF, FAN_WIND, BEAM_SHOW_T);
  }
  ev_sound(g, SND_CRYSTAL_CHARGE, m.pos);
  m.windup = m.state_t = FAN_WIND;
  m.vx = m.vz = 0.0f;
}

// Placeholder: slow after its target; two rocket fists one after the other (each along its lane marked); every ten
// seconds or so it glows and for four seconds leaves pools of molten iron where it stamps. At 2/3 and at 1/3 of its
// health an iron golem.
void glowing_golem(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  look(g, m, FIST_Y);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 2) elite_call(g, m, MO_GOLEM_FERRO, third - m.calls, false);
    m.calls = (uint8_t)third;
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.state_t > 0) m.state_t--;
  if (m.el_act == EM_DOUBLE_FIST) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    ++m.el_t;
    if (m.state == GOLEM_AIM) {
      face_yaw(m, m.el_yaw, 6.0f);
      if (m.state_t > 0) return;
      fist_throw(g, m, m.dmg);
      m.el_run += 1.0f;                                  // fists thrown
      if (m.el_run < 2.0f) m.state_t = m.windup = FIST2_GAP;   // the second after a moment
      return;
    }
    if (m.state == GOLEM_FIST && m.state_t > 0) return;
    if (m.el_run < 2.0f && m.target >= 0) {              // the second fist, aimed again
      fist_aim(g, m, yaw_to(m, g.pl[m.target].pos), FIST2_AIM_T);
      phase(m, GOLEM_AIM, FIST2_AIM_T);
      return;
    }
    if (m.state != GOLEM_REST) {
      phase(m, GOLEM_REST, GOLEM_REST_T);
      return;
    }
    if (m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = GOLEM_WALK;
    m.cd = (int)((float)GOLEM_CD / shoot_scale(g));
    return;
  }
  if (m.el_act == EM_MOLTEN) {
    ++m.el_t;
    if (m.el_t < MOLTEN_WIND) {
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if ((m.el_t % 8) == 0) puff(g, m.pos + v3(0, monster_h(m) * 0.6f, 0), PK_FLAME, PC_MOLTEN, v3(0, 1.0f, 0), 0.7f, 18);
      return;
    }
    if (m.el_t == MOLTEN_WIND) ev_sound(g, SND_MOLTEN, m.pos);
    walk_after(g, m, m.speed * elite_slow(m), monster_r(m) + PL_R);
    touch_damage(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK, 50);
    if ((m.el_t - MOLTEN_WIND) % MOLTEN_STAMP == 0 && !level_hole_at(&g.L, m.pos.x, m.pos.z)) {
      pool_new(g, v3(m.pos.x, m.pos.y, m.pos.z), IRON_R, IRON_POOL_T, POOL_IRON);
      ev_sound(g, SND_IRON_STEP, m.pos);
    }
    if (m.el_t < MOLTEN_WIND + MOLTEN_T) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)MOLTEN_EVERY / shoot_scale(g));
    return;
  }
  m.state = GOLEM_WALK;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  walk_after(g, m, m.speed * elite_slow(m), GOLEM_KEEP);   // it keeps the distance of its fists
  if ((g.tick + (unsigned)k * 7u) % 40u == 0u && (m.vx != 0.0f || m.vz != 0.0f)) ev_sound(g, SND_IRON_STEP, m.pos);
  touch_damage(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK, 50);
  if (m.target < 0 || m.cd > 0) return;
  if (m.el_cd <= 0) {
    m.el_act = EM_MOLTEN;
    m.el_t = 0;
    m.state = GOLEM_WALK;
    return;
  }
  if (!m.los || d < FIST_MIN || d > FIST_MAX) return;
  fist_aim(g, m, yaw_to(m, to), GOLEM_AIM_T);
  m.el_act = EM_DOUBLE_FIST;
  m.el_t = 0;
  m.el_run = 0.0f;
  phase(m, GOLEM_AIM, GOLEM_AIM_T);
  m.vx = m.vz = 0.0f;
}

}  // namespace mercurio

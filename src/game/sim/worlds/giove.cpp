// Jupiter (0.11): its monsters (storm rams, lightning eels, wind jellyfish, cloud whales) and their mini-bosses (the thunder
// ram, the eel king, the storm whale). Their rows are in MONS (worlds/registry.cpp), the states they share with their drawings
// in worlds/giove.h; what they share with the monsters of the other planets is in monsters.cpp (namespace mon,
// monsters_int.h: the charge along a lane is mon::charge_*, the lightning that jumps mon::chain_*, the blow in a sector
// mon::sector_blow, swimming in the void of the clouds mon::swim and mon::swim_land), the gusts that carry the jellyfish in
// storm.cpp (gust_carries, through mon::move).
//
// PLACEHOLDERS of the contract of Jupiter (docs/pianeti/giove.md, slice G1): simple behaviours that work with the common
// mechanics of 0.11. Every blow is marked on the ground before it comes, and hits only as far as it was marked. The final ones
// are written in this file.
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace giove {

using namespace mon;

namespace {

// The ram: by touching a share of its damage; after a charge RAM_REST_T still, then RAM_CD before the next one.
const float RAM_TOUCH_K = 0.4f, RAM_KNOCK = 4.0f;
const int RAM_REST_T = 30, RAM_CD = 150;
// The push aside of a charge: knock (m/s, fading as hurt_player's) that throws a hero about RAM_SIDE metres.
const float SIDE_KNOCK = RAM_SIDE * 9.0f;
// The eel: a pause in the clouds before it comes out again; its bolt pushes EEL_KNOCK along its lane.
const int EEL_CD = 150, EEL_BACK_T = 30;
const float EEL_KNOCK = 2.0f, EEL_RANGE = 8.0f, EEL_DIVE_NEAR = 1.3f, EEL_LEAP = 3.5f, EEL_BORN_LEAP = 12.0f;
// Out of clouds that do not take it near its target (a pocket of void far from the heroes), it goes after it on foot this many
// frames before it leaps into the clouds again (Monster::el_cd): it never stays out of their reach.
const int EEL_WALK_T = 240;
// The jellyfish: a sting every JELLY_CD frames (no other one stings the same hero for JELLY_LOCK frames after a sting: giove.h).
const int JELLY_CD = 50, JELLY_BACK_T = 24;
const float JELLY_KNOCK = 1.5f;
// The whale: by touching half its damage; its rest after a blow; WHALE_CD between two.
const float WHALE_TOUCH_K = 0.5f, WHALE_KNOCK = WHALE_BACK * 9.0f;
const int WHALE_REST_T = 40, WHALE_CD = 200;
// Mini-bosses: the pause between two moves.
const int ELITE_CD = 210;
const int THUNDER_CHARGE_WIND = 42;

bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }
float yaw_to(const Monster& m, Vec3 to) { return yaw_of(to.x - m.pos.x, to.z - m.pos.z); }

// A phase of `t` frames that the drawing follows (Monster::windup, counting down in Monster::state_t).
void phase(Monster& m, int state, int t) {
  m.state = state;
  m.windup = m.state_t = t > 0 ? t : 1;
}

// The lane marked on the ground from `from` towards yaw: it fills in `wind` frames and stays `stay` more.
Marker* lane_mark(Game& g, Vec3 from, float yaw, float len, float half, int wind, int stay) {
  Marker* mk = marker_new(g, MK_LANE, v3(from.x, 0.0f, from.z), half, wind + stay);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = wind;
  }
  return mk;
}

// A sector marked on the ground from `from` towards yaw, r long, `half` radians on each side (one of the spans the view draws).
Marker* sector_mark(Game& g, Vec3 from, float yaw, float r, float half, int wind) {
  Marker* mk = marker_new(g, MK_SWEEP, v3(from.x, 0.0f, from.z), r, wind + 6);
  if (mk) {
    mk->yaw = yaw;
    mk->len = half;
    mk->fire_at = wind;
  }
  return mk;
}

// A walker after its goal (the mini-bosses along their own path field).
void walk_after(Game& g, Monster& m, float spd, float near) {
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  if (dist2d(to, m.pos) > near) {
    if (m.elite) elite_steer(g, m, to, spd, &dvx, &dvz);
    else steer(g, m, to, spd, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.2f, true);
}

// Reinforcements of a mini-boss at 2/3 and 1/3 of its health (`half`: only one, at half of it).
void elite_thirds(Game& g, Monster& m, int type, int n, bool half) {
  const int due = half ? (m.hp < m.hp_max * 0.5f ? 1 : 0) : (m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0));
  if (due > m.calls) {
    m.calls = (uint8_t)due;
    elite_call(g, m, type, n, true);
  }
}

// --- the charge (the rams) ---

// Begins a charge towards the target if there is room for it (at least 2 m): its lane marked `wind` frames.
bool charge_at(Game& g, Monster& m, Vec3 to, int wind) {
  const float yaw = yaw_to(m, to);
  bool wall = false;
  const float len = charge_len(g, m, yaw, RAM_LANE, &wall);
  if (len < 2.0f) return false;
  m.yaw = yaw;
  charge_begin(g, m, yaw, len, RAM_SPEED, wind, wall);
  ev_sound(g, SND_RAM_PAW, m.pos);
  return true;
}

// --- swimming in the clouds (the eels, the eel king) ---

// Out of the clouds onto the island nearest to `toward`: on the free ground beside the cell it swims in.
bool surface(Game& g, Monster& m, Vec3 toward) {
  Vec3 land;
  if (!swim_land(g, m.pos, toward, monster_r(m), &land)) return false;
  m.pos = v3(land.x, 0.0f, land.z);
  m.under = 0;
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.yaw = yaw_to(m, toward);
  m.reveal = 60;
  for (int k = 0; k < 6; ++k) puff(g, m.pos + v3(0, 0.2f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 1.2f, 0.8f, 0.6f, 1.2f), 0.8f, 20);
  ev_sound(g, SND_EEL_RISE, m.pos);
  return true;
}

// Into the clouds: onto the cell of the void nearest to it, if there is one near enough (true).
bool dive(Game& g, Monster& m, float near) {
  Vec3 c;
  if (!lava_nearest(g, m.pos, near, &c)) return false;
  m.pos = v3(c.x, 0.0f, c.z);
  m.under = 1;
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.way = m.pos;
  m.repath = 0;
  for (int k = 0; k < 5; ++k) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 1.0f, 0.6f, 0.4f, 1.0f), 0.7f, 18);
  return true;
}

// The point nearest to `at` (itself if it fits) where a body of radius r fits for `body` (BODY_FLY: a flyer), half a metre at a
// time out to 3 m, 12 directions each time; `at` if there is none.
Vec3 fit_near(const Game& g, Vec3 at, float r, int body) {
  if (level_body_ok(&g.L, at.x, at.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, at.x, at.z) == g.zone) return at;
  for (float d = 0.5f; d <= 3.0f + 1e-3f; d += 0.5f)
    for (int a = 0; a < 12; ++a) {
      const float ang = D_TWO_PI * (float)a / 12.0f;
      const Vec3 c = v3(at.x + d_cos(ang) * d, 0.0f, at.z + d_sin(ang) * d);
      if (level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, c.x, c.z) == g.zone) return c;
    }
  return at;
}

// Is another eel (or the eel king) already aiming at hero t? One bolt at a time on the same hero.
bool bolt_busy(const Game& g, const Monster& self, int t) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (o.alive && &o != &self && o.type == MO_ANGUILLA && o.target == t && o.state == EEL_OUT && !o.under && o.nchain == 0) return true;
  }
  return false;
}

// The bolt of an eel along its lane, marked already (Monster::el_yaw, el_len).
void eel_fire(Game& g, Monster& m) {
  beam_blow(g, m.pos, m.el_yaw, m.el_len, EEL_BOLT_HALF, m.dmg, EEL_KNOCK);
  Shot* s = shot_new(g, SK_BOLT, -1, m.pos + v3(0, EEL_BOLT_Y, 0), v3(0, 0, 0));
  if (s) s->dest = m.pos + dir_yaw(m.el_yaw) * m.el_len + v3(0, EEL_BOLT_Y, 0);
  ev_sound(g, SND_EEL_BOLT, m.pos);
  m.sq_v -= 2.0f;
}

// One step of a swimmer (an eel or the eel king) in the clouds, towards the shore nearest to its target; true when it is there
// (and may come out).
bool swim_to_target(Game& g, Monster& m, float spd) {
  const Vec3 to = goal_of(g, m);
  Vec3 shore;
  // The shore of its clouds nearest to its target; if its clouds have none near it, the one nearest to itself (never stuck
  // under the clouds).
  if (!lava_shore(g, to, &shore, &m.pos) && !lava_shore(g, m.pos, &shore, &m.pos)) return false;
  swim(g, m, shore, spd);
  return dist2d(m.pos, shore) < 0.3f;
}

// The way of a whale (a flyer wider than a cell) towards `to`: straight while its body passes; else, every few frames, the one of
// 16 directions whose free stretch (lane_free, flying: walls, rocks and the edge of the zone stop it, the void does not) takes it
// nearest to `to`, kept in Monster::cdx, cdz. The walkers' field of the common steer does not know its size: between a rock and
// a wall, where a walker passes, a whale would stay stuck.
void float_steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz) {
  const float r = monster_r(m);
  const float ex = to.x - m.pos.x, ez = to.z - m.pos.z, d = sqrtf(ex * ex + ez * ez);
  *dvx = *dvz = 0.0f;
  if (d < 1e-4f) return;
  if (--m.repath <= 0) {
    m.repath = 6;
    m.direct = walk_clear(g, m.pos, to, r, true);
    m.cdx = m.cdz = 0.0f;
    if (!m.direct) {
      float best = 1e30f;
      for (int a = 0; a < 16; ++a) {
        const float yaw = (float)a * (D_PI / 8.0f);
        bool wall;
        const float s = lane_free(g, m.pos, yaw, r, 2.0f, true, &wall);
        if (s < 0.4f) continue;
        const Vec3 dir = dir_yaw(yaw);
        const float score = dist2d(m.pos + dir * s, to);
        if (score < best) {
          best = score;
          m.cdx = dir.x;
          m.cdz = dir.z;
        }
      }
    }
  }
  if (m.direct) {
    *dvx = ex / d * spd;
    *dvz = ez / d * spd;
  } else {
    *dvx = m.cdx * spd;
    *dvz = m.cdz * spd;
  }
}

// A whale wedged where its wide body does not fit (born at a spawn point m between a wall and a rock, where the walkers fit): out
// to the nearest place where it does (fit_near), or no step of it would ever be free.
void unwedge(Game& g, Monster& m) {
  if (m.under || level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m), PL_STEP, BODY_FLY)) return;
  const Vec3 p = fit_near(g, m.pos, monster_r(m), BODY_FLY);
  m.pos.x = p.x;
  m.pos.z = p.z;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

// Placeholder: it walks after its target; 4 to 9 m from it, seen straight, it paws the ground with the lane of its charge
// marked (0.8 s), then it charges along it; a wall or the edge of the void stop it dazed.
void ram(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  if (m.state_t > 0) m.state_t--;
  switch (m.state) {
    case RAM_PAW:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 10.0f);
      if (m.state_t > 0) return;
      phase(m, RAM_CHARGE, (int)(m.el_len / RAM_SPEED * 60.0f) + 30);
      ev_sound(g, SND_RAM_CHARGE, m.pos);
      return;
    case RAM_CHARGE: {
      const int r = charge_run(g, m, RAM_SPEED, m.dmg, 0.6f, SIDE_KNOCK);
      if (r == CHARGE_RUN && m.state_t > 0) return;
      if (r == CHARGE_WALL) {
        phase(m, RAM_DAZED, RAM_DAZED_T);
        burst(g, m.pos + v3(0, monster_h(m), 0), 5, PC_LIGHTNING, 2.0f);
      } else {
        phase(m, RAM_REST, RAM_REST_T);
      }
      m.cd = (int)((float)RAM_CD / shoot_scale(g));
      return;
    }
    case RAM_DAZED:
    case RAM_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t > 0) return;
      m.state = RAM_WALK;
      break;
    default:
      break;
  }
  m.state = RAM_WALK;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && m.cd <= 0 && d >= RAM_NEAR && d <= RAM_FAR && !level_walk_blocked(&g.L, m.pos, to, false, 0) &&
      charge_at(g, m, to, RAM_PAW_T)) {
    phase(m, RAM_PAW, RAM_PAW_T);
    m.vx = m.vz = 0.0f;
    m.sq_v += 2.0f;
    return;
  }
  walk_after(g, m, m.speed * slow_of(m), monster_r(m) + PL_R);
  touch_damage(g, m, m.dmg * RAM_TOUCH_K, RAM_KNOCK, 60);
}

// Placeholder: it swims in the clouds (nothing reaches it) to the edge of the island nearest to its target, comes out, the
// lane of its bolt marked (0.8 s; one at a time on the same hero), then the bolt; then back into the clouds. Born on an island,
// it slithers into the void of its zone at once (within EEL_BORN_LEAP), or later as soon as it comes within EEL_LEAP of it;
// until then (and where there is no void) it walks after its target and fires from the ground.
void eel(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  if (m.state_t > 0) m.state_t--;
  const float spd = m.speed * slow_of(m);
  if (m.el_cd > 0) m.el_cd--;
  if (m.under) {
    m.state = EEL_SWIM;
    const bool there = swim_to_target(g, m, spd);
    // At the shore of its clouds nearest to its target and still far from it (they do not go near it): out, after it on foot.
    if (there && m.target >= 0 && dist2d(m.pos, goal_of(g, m)) > EEL_RANGE && surface(g, m, goal_of(g, m))) {
      m.el_cd = EEL_WALK_T;
      return;
    }
    if (there && m.cd <= 0 && m.target >= 0 && !bolt_busy(g, m, m.target) && surface(g, m, goal_of(g, m))) {
      const Vec3 to = goal_of(g, m);
      m.el_yaw = m.yaw = yaw_to(m, to);
      m.el_len = beam_len(g, m.pos, m.el_yaw, EEL_BOLT_LEN, EEL_BOLT_Y);
      lane_mark(g, m.pos, m.el_yaw, m.el_len, EEL_BOLT_HALF, EEL_AIM_T, 6);
      phase(m, EEL_OUT, EEL_AIM_T);
    }
    return;
  }
  switch (m.state) {
    case EEL_OUT:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if (m.state_t > 0) return;
      eel_fire(g, m);
      phase(m, EEL_BOLT, EEL_BACK_T);
      m.cd = (int)((float)EEL_CD / shoot_scale(g));
      return;
    case EEL_BOLT: {
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t > 0) return;
      m.state = EEL_SWIM;
      if (m.el_cd <= 0 && dive(g, m, EEL_DIVE_NEAR + 0.6f)) return;
      break;
    }
    default:
      break;
  }
  // On an island: with the void within EEL_LEAP (and nothing in the way), a leap into it; farther, after its target (the islands
  // are small: the void comes near) and, in range, a shooter on foot.
  // Just born (state 0, out of its hole) it slithers into the void of its zone from farther: EEL_BORN_LEAP. Out of clouds that
  // did not take it near its target, on foot for a while first (Monster::el_cd).
  const bool born = m.state == 0;
  m.state = EEL_SWIM;
  const Vec3 to = goal_of(g, m);
  Vec3 c;
  if (born && dive(g, m, EEL_BORN_LEAP)) return;
  if (m.el_cd <= 0 && lava_nearest(g, m.pos, EEL_LEAP, &c) && !level_blocked(&g.L, m.pos + v3(0, 0.5f, 0), c + v3(0, 0.5f, 0)) &&
      dive(g, m, EEL_LEAP))
    return;
  if (m.target >= 0 && m.cd <= 0 && dist2d(to, m.pos) <= EEL_RANGE && !bolt_busy(g, m, m.target) && !level_blocked(&g.L, m.pos + v3(0, 0.9f, 0), to + v3(0, 0.9f, 0))) {
    m.el_yaw = m.yaw = yaw_to(m, to);
    m.el_len = beam_len(g, m.pos, m.el_yaw, EEL_BOLT_LEN, EEL_BOLT_Y);
    lane_mark(g, m.pos, m.el_yaw, m.el_len, EEL_BOLT_HALF, EEL_AIM_T, 6);
    phase(m, EEL_OUT, EEL_AIM_T);
    return;
  }
  walk_after(g, m, spd, 5.0f);
}

// Placeholder: it floats towards the nearest hero (the gusts carry it: mon::move) and stings by touching; one at a time on the
// same hero (for JELLY_LOCK frames after a sting no other one stings them), then it floats back a little.
void jelly(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  if (m.state_t > 0) m.state_t--;
  m.fly += (JELLY_HOVER + 0.15f * d_sin((float)(g.tick + (unsigned)k * 13u) * 0.07f) - m.fly) * 0.1f;
  if (m.state == JELLY_STING) {
    if (m.state_t > JELLY_BACK_T - 10 && m.target >= 0) {          // floats back from whoever it stung
      const Vec3 away = m.pos - g.pl[m.target].pos;
      const float l = dist2d(m.pos, g.pl[m.target].pos);
      if (l > 1e-3f) move(g, m, away.x / l * m.speed, away.z / l * m.speed, 0.3f, true);
      return;
    }
    move(g, m, 0.0f, 0.0f, 0.2f, true);
    if (m.state_t > 0) return;
    m.state = JELLY_FLOAT;
  }
  m.state = JELLY_FLOAT;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  if (m.target >= 0) steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0 || m.target < 0) return;
  const Player& p = g.pl[m.target];
  if (!in_play(g, m.target) || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.5f) return;
  for (int o = 0; o < MAX_MONSTERS; ++o) {               // one at a time on the same hero
    const Monster& q = g.mo[o];
    if (o != k && q.alive && q.type == MO_MEDUSA && q.state == JELLY_STING && q.state_t > JELLY_BACK_T - JELLY_LOCK &&
        ((q.hitmask >> m.target) & 1u))
      return;
  }
  if (hurt_player(g, m.target, m.dmg, m.pos, JELLY_KNOCK)) ev_sound(g, SND_JELLY_STING, m.pos);
  m.hitmask = (uint8_t)(1u << m.target);
  m.cd = JELLY_CD;
  phase(m, JELLY_STING, JELLY_BACK_T);
}

// Placeholder: huge and slow, it floats after its target over the islands and the void; 3 to 8 m from it the fan of its blow
// marked in front of it (1 s), then whoever is in it is hit and pushed back; whoever touches it takes half its damage.
void whale(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  unwedge(g, m);
  if (m.state_t > 0) m.state_t--;
  m.fly += (WHALE_HOVER - m.fly) * 0.1f;
  if (m.state == WHALE_BLOW) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    face_yaw(m, m.el_yaw, 6.0f);
    if (m.state_t > 0) return;
    sector_blow(g, m.pos, m.el_yaw, WHALE_BLOW_R, WHALE_BLOW_HALF, m.dmg, WHALE_KNOCK, 1.5f);
    for (int s = 1; s <= 4; ++s) puff(g, m.pos + dir_yaw(m.el_yaw) * (WHALE_BLOW_R * (float)s / 4.0f) + v3(0, 0.6f, 0), PK_PUFF, PC_CLOUD,
                                      dir_yaw(m.el_yaw) * 3.0f, 1.0f, 18);
    ev_sound(g, SND_WHALE_BLOW, m.pos);
    phase(m, WHALE_REST, WHALE_REST_T);
    m.cd = (int)((float)WHALE_CD / shoot_scale(g));
    return;
  }
  if (m.state == WHALE_REST && m.state_t > 0) {
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    return;
  }
  m.state = WHALE_FLOAT;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && m.cd <= 0 && d >= WHALE_NEAR && d <= WHALE_FAR) {
    m.el_yaw = yaw_to(m, to);
    sector_mark(g, m.pos, m.el_yaw, WHALE_BLOW_R, WHALE_BLOW_HALF, WHALE_BLOW_T);
    phase(m, WHALE_BLOW, WHALE_BLOW_T);
    m.vx = m.vz = 0.0f;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d > WHALE_NEAR) float_steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.1f, true);
  touch_damage(g, m, m.dmg * WHALE_TOUCH_K, 4.0f, 60);
}

// --- mini-bosses ------------------------------------------------------------------------------------

// Placeholder: on foot after its target; two charges one after the other, each along its lane marked, then the stomp (a circle
// round itself marked, then whoever is in it is hit and thrown back); two rams at half its health.
void thunder_ram(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  elite_thirds(g, m, MO_ARIETE, 2, true);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  switch (m.el_act) {
    case EM_TWO_CHARGES: {
      if (m.el_t <= THUNDER_CHARGE_WIND) {                // pawing: its lane fills
        brace(m);
        move(g, m, 0.0f, 0.0f, 0.4f, false);
        face_yaw(m, m.el_yaw, 8.0f);
        if (m.el_t == THUNDER_CHARGE_WIND) ev_sound(g, SND_RAM_CHARGE, m.pos);
        return;
      }
      const int r = charge_run(g, m, RAM_SPEED, m.dmg, 0.8f, SIDE_KNOCK);
      if (r == CHARGE_RUN && m.el_t < THUNDER_CHARGE_WIND + 120) return;
      elite_part(g, m);                                   // (it may be somewhere else of its grid now)
      if (m.state == 0 && in_play(g, m.target) && charge_at(g, m, g.pl[m.target].pos, THUNDER_CHARGE_WIND)) {
        m.state = 1;                                      // the second charge
        m.el_t = 0;
        return;
      }
      m.state = 0;
      m.el_act = EM_STOMP;
      m.el_t = 0;
      marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), STOMP_R + monster_r(m), STOMP_T + 2);
      return;
    }
    case EM_STOMP:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if (m.el_t < STOMP_T) return;
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || p.pos.y > 0.5f || dist2d(p.pos, m.pos) > STOMP_R + monster_r(m) + PL_R) continue;
        hurt_player(g, j, m.dmg, m.pos, 8.0f);
      }
      burst(g, m.pos + v3(0, 0.2f, 0), 14, PC_LIGHTNING, 4.0f);
      add_shake(g, 0.3f);
      ev_sound(g, SND_THUNDER, m.pos);
      m.el_act = EM_NONE;
      m.el_cd = ELITE_CD;
      return;
    default:
      break;
  }
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  // (From close too: its lane runs through the hero beside it, who steps out of it while it fills.)
  if (m.el_cd <= 0 && in_play(g, m.target) && d <= RAM_FAR + 2.0f && charge_at(g, m, to, THUNDER_CHARGE_WIND)) {
    m.el_act = EM_TWO_CHARGES;
    m.el_t = 0;
    m.state = 0;
    return;
  }
  walk_after(g, m, m.speed * slow_of(m), monster_r(m) + PL_R);
  touch_damage(g, m, m.dmg * RAM_TOUCH_K, 6.0f, 60);
}

// Placeholder: it swims in the clouds to the edge nearest to its target, comes out for a while: the lightning that jumps (its
// lanes marked to the nearest hero and from there to the second, then the bolt), then back into the clouds; jellyfish at 2/3 and
// 1/3 of its health. Where there is no void it fights from the ground.
void eel_king(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  elite_thirds(g, m, MO_MEDUSA, 3, false);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const float spd = m.speed * slow_of(m);
  if (m.under) {
    const bool there = swim_to_target(g, m, spd * 1.3f);
    if ((there || m.el_t > 600) && m.el_t > 90 && in_play(g, m.target) && surface(g, m, goal_of(g, m))) {
      m.el_act = EM_NONE;
      m.el_t = 0;
      m.el_cd = 40;
      m.state_t = 0;                                      // (its frames out of the clouds)
      elite_part(g, m);
    }
    return;
  }
  m.state_t++;
  if (m.el_act == EM_CHAIN) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if (m.el_t < CHAIN_T) return;
    chain_fire(g, m, CHAIN_HALF, m.dmg, 2.0f);
    ev_sound(g, SND_EEL_BOLT, m.pos);
    add_shake(g, 0.15f);
    m.el_act = EM_NONE;
    m.el_cd = ELITE_CD / 2;
    return;
  }
  // Out for a while (Monster::state_t: about two bolts), then back into the clouds: to the nearest void of its zone, and in.
  if (m.state_t > 420 && m.el_act == EM_NONE) {
    if (dive(g, m, 1.6f)) {
      m.el_t = 0;
      return;
    }
    Vec3 c;
    if (lava_nearest(g, m.pos, 60.0f, &c)) {
      float dvx = 0.0f, dvz = 0.0f;
      elite_steer(g, m, c, spd, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      return;
    }
  }
  if (m.el_cd <= 0 && in_play(g, m.target) && dist2d(goal_of(g, m), m.pos) <= CHAIN_RANGE &&
      chain_plan(g, m, m.pos, CHAIN_RANGE, CHAIN_HOP, 2, CHAIN_HALF, CHAIN_T) > 0) {
    m.el_act = EM_CHAIN;
    m.el_t = 0;
    ev_sound(g, SND_EEL_RISE, m.pos);
    return;
  }
  walk_after(g, m, spd, 4.0f);
  touch_damage(g, m, m.dmg * 0.5f, 5.0f, 60);
}

// Placeholder: it floats after its target; the wide blow (its fan marked, then whoever is in it is hit and pushed back); it dives
// into the clouds and comes up under a hero, on a circle marked there (whoever is in it when it comes up is hit and thrown);
// jellyfish at 2/3 and 1/3 of its health.
void storm_whale(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  unwedge(g, m);
  elite_thirds(g, m, MO_MEDUSA, 3, false);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  switch (m.el_act) {
    case EM_WIDE_BLOW:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.el_t < WIDE_BLOW_T) return;
      sector_blow(g, m.pos, m.el_yaw, WIDE_BLOW_R, WIDE_BLOW_HALF, m.dmg, WHALE_KNOCK, 1.6f);
      ev_sound(g, SND_WHALE_BLOW, m.pos);
      m.el_act = EM_NONE;
      m.el_cd = ELITE_CD / 2;
      return;
    case EM_SURFACE:
      // Under the clouds towards the circle marked where it comes up (Monster::way), then up.
      if (m.el_t < SURFACE_T) {
        const float dx = m.way.x - m.pos.x, dz = m.way.z - m.pos.z, dd = sqrtf(dx * dx + dz * dz);
        const float step = fminf(dd, 8.0f * DT);
        if (dd > 1e-3f) {
          m.pos.x += dx / dd * step;
          m.pos.z += dz / dd * step;
        }
        return;
      }
      m.pos = v3(m.way.x, 0.0f, m.way.z);
      m.under = 0;
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || dist2d(p.pos, m.pos) > SURFACE_R + PL_R) continue;
        hurt_player(g, j, m.dmg, m.pos, 9.0f);
      }
      for (int s = 0; s < 8; ++s) puff(g, m.pos + v3(0, 0.3f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 2.0f, 1.5f, 1.0f, 2.0f), 1.2f, 24);
      add_shake(g, 0.25f);
      ev_sound(g, SND_WHALE_BLOW, m.pos);
      m.el_act = EM_NONE;
      m.el_cd = ELITE_CD;
      return;
    default:
      break;
  }
  m.fly += (WHALE_HOVER + ELITE_FLY - m.fly) * 0.1f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.el_cd <= 0 && in_play(g, m.target)) {
    if ((m.state++ & 1) == 0 && d <= WIDE_BLOW_R + 1.0f) {
      m.el_yaw = yaw_to(m, to);
      sector_mark(g, m.pos, m.el_yaw, WIDE_BLOW_R, WIDE_BLOW_HALF, WIDE_BLOW_T);
      m.el_act = EM_WIDE_BLOW;
      m.el_t = 0;
      return;
    }
    // The dive: the circle under its target (0.3 m off the middle: whoever stands still steps out of it the shorter way), where
    // its body fits when it comes up (not in a wall or a rock beside the hero).
    const Vec3 at = fit_near(g, v3(to.x + 0.3f * d_sin(m.yaw), 0.0f, to.z + 0.3f * d_cos(m.yaw)), monster_r(m), BODY_FLY);
    marker_new(g, MK_LOB, at, SURFACE_R, SURFACE_T + 2);
    m.way = at;
    m.under = 1;
    m.el_act = EM_SURFACE;
    m.el_t = 0;
    ev_sound(g, SND_WHALE_DIVE, m.pos);
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > WHALE_NEAR) {
    float_steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.1f, true);
  touch_damage(g, m, m.dmg * WHALE_TOUCH_K, 5.0f, 60);
}

}  // namespace giove

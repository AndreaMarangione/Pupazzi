// Mars (0.8): its monsters (dune spiders, sand spitters, dust devils, mad rovers) and their mini-bosses
// (great dust devil, giant spider, armoured rover). Their rows are in MONS (worlds/registry.cpp), the
// states they share with their drawings in worlds/marte.h; what they share with the monsters of the other
// planets is in monsters.cpp (namespace mon, monsters_int.h).
//
// PLACEHOLDERS of the contract of Mars (docs/pianeti/marte.md, slice M1): simple behaviours that work with
// the common mechanics of 0.8 (the storm's wind: brace() in the marked moves; the cobwebs MK_WEB; the pull
// pull_players; the blow along a lane lane_blow; MonDef::hurt). Every blow is marked on the ground before
// it comes. The final ones are written in this file.
#include "game/sim/worlds/marte.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace marte {

using namespace mon;

namespace {

// Spider: within SPIDER_REACH it rears up for SPIDER_REAR_T frames with its lane marked, then leaps along
// it at SPIDER_LEAP_V m/s; a cobweb of SPIDER_WEB_R metres for 6 seconds where it lands.
const float SPIDER_REACH = 3.0f, SPIDER_LEAP_V = 9.0f, SPIDER_WEB_R = 1.2f;
const int SPIDER_REAR_T = 30, SPIDER_LAND_T = 30, WEB_FRAMES = 360;
// Sand spitter: it comes out SAND_FAR metres from its target, marks a lane up to SAND_LEN long (as far as
// the first wall or rock) for SAND_AIM_T frames, then the jet; it stays out SAND_OUT_T frames and dives back.
const float SAND_FAR = 7.0f, SAND_LEN = 9.0f, SAND_HALF = 0.6f, SAND_KNOCK = 26.0f;
const int SAND_AIM_T = 36, SAND_OUT_T = 120, SAND_DIVE_T = 24, SAND_UNDER_MAX = 480;
// Rover: its charge along a lane up to ROVER_LANE metres, ROVER_WIND frames marked first; against a wall
// stunned for ROVER_STUN_T frames, taking ROVER_STUN_K times the damage.
const float ROVER_LANE = 11.0f, ROVER_V = 8.0f, ROVER_STUN_K = 1.5f;
const int ROVER_WIND = 48, ROVER_STUN_T = 120;
// Mini-bosses.
const float PULL_R = 4.0f, PULL_V = 2.6f, LEAP_R = 1.6f;
const int PULL_T = 150, LEAP_MARK_T = 60, LEAP_AIR_T = 30;
const int EL_SWARM_CAP = 8;

float slow_of(const Monster& m) { return m.slow_t > 0 ? m.slow_k : 1.0f; }

// At the end of a charge: is there an obstacle (or a ravine) right in front of it, along its lane?
bool against_wall(Game& g, const Monster& m) {
  const Vec3 d = dir_yaw(m.el_yaw);
  return !fits(g, m.pos.x + d.x * 0.35f, m.pos.z + d.z * 0.35f, monster_r(m));
}

// Where a mini-boss of radius r leaping from `from` can come down near p: p itself, or the nearest spot
// within 1.75 m where it fits (its circle still covers p), with a straight way there (line_ok). False if
// there is none.
bool leap_spot(Game& g, Vec3 from, Vec3 p, float r, Vec3* out) {
  for (int ring = 0; ring <= 7; ++ring)
    for (int k = 0; k < (ring ? 16 : 1); ++k) {
      const float a = D_TWO_PI * (float)k / 16.0f, d = 0.25f * (float)ring;
      const Vec3 q = v3(p.x + d_cos(a) * d, 0.0f, p.z + d_sin(a) * d);
      if (fits(g, q.x, q.z, r) && line_ok(g, from, q, r)) {
        *out = q;
        return true;
      }
    }
  return false;
}

// Red dust around p (a monster that dives, comes out, lands).
void dust(Game& g, Vec3 p, int n, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * 0.3f, 0.1f, d_sin(a) * 0.3f), PK_PUFF, PC_MARS_DUST, v3(d_cos(a) * 1.6f, 1.0f, d_sin(a) * 1.6f), size, 26);
  }
}

// The flyers (the dust devils): after their target with a zig-zag, whoever they touch is hurt and pushed
// aside. In a storm's wind they go faster.
void whirl_step(Game& g, Monster& m, int k, float hover, float knock) {
  pick_target(g, m, k);
  m.fly += (hover + 0.12f * d_sin((float)g.tick * 0.2f + (float)k) - m.fly) * 0.2f;
  const float fast = storm_on(g) ? 1.5f : 1.0f;
  float dvx = 0.0f, dvz = 0.0f;
  steer(g, m, goal_of(g, m), m.speed * slow_of(m) * fast, &dvx, &dvz);
  const float z = 0.7f * d_sin((float)g.tick * 0.17f + (float)k * 1.3f);
  const float l = sqrtf(dvx * dvx + dvz * dvz);
  if (l > 1e-3f) {
    const float px = -dvz / l, pz = dvx / l;
    dvx += px * z * m.speed;
    dvz += pz * z * m.speed;
  }
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    // Pushed aside: across the way the whirl goes.
    const float sx = m.vx, sz = m.vz, sl = sqrtf(sx * sx + sz * sz);
    const Vec3 side = sl > 0.1f ? v3(-sz / sl, 0.0f, sx / sl) : v3(1.0f, 0.0f, 0.0f);
    hurt_player(g, j, m.dmg, p.pos - side, knock);
    ev_sound(g, SND_DEVIL_WHIRL, m.pos);
    m.cd = 50;
    break;
  }
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

// Placeholder: it runs after its target; within 3 m (and with the way free) it rears up with the short
// lane of its leap marked, then leaps along it (braced against the wind): whoever is in the lane is hit
// once and thrown aside. Where it lands, a cobweb.
void spider(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case SPIDER_REAR:
      brace(m);
      face_yaw(m, m.el_yaw, 12.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = SPIDER_LEAP;
      m.yaw = m.el_yaw;
      ev_sound(g, SND_SPIDER_LEAP, m.pos);
      m.sq_v += 2.5f;
      return;
    case SPIDER_LEAP:
      brace(m);
      if (!lane_run(g, m, SPIDER_LEAP_V * slow, m.dmg, 0.9f)) return;
      m.state = SPIDER_LAND;
      m.state_t = SPIDER_LAND_T;
      web_new(g, m.pos, SPIDER_WEB_R, WEB_FRAMES);
      ev_sound(g, SND_WEB, m.pos);
      dust(g, m.pos, 5, 0.6f);
      return;
    case SPIDER_LAND:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = SPIDER_RUN;
      m.cd = (int)(100.0f / shoot_scale(g));
      return;
    default: {
      m.state = SPIDER_RUN;
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      float dvx = 0.0f, dvz = 0.0f;
      if (d > r + PL_R) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      touch_damage(g, m, m.dmg * 0.4f, 3.0f, 48);
      if (m.target < 0 || m.cd > 0 || d > SPIDER_REACH || d < 1.0f) return;
      const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, d + 1.0f, false, &wall);
      if (free < d - (r + PL_R)) return;            // something in the way
      lane_begin(g, m, yaw, free, SPIDER_LEAP_V, SPIDER_REAR_T, wall);
      m.state = SPIDER_REAR;
      m.windup = m.state_t = SPIDER_REAR_T;
      ev_sound(g, SND_SPIDER_HISS, m.pos);
      return;
    }
  }
}

// Placeholder: under the sand (Monster::under: nothing reaches it) it goes to a spot SAND_FAR metres from
// its target, comes out, marks the lane of its jet in front of it, and after 0.6 s the jet of sand
// (lane_blow): whoever is in it is hurt and pushed back. Two seconds out of the ground, then down again.
void sand_spitter(Game& g, Monster& m, int k) {
  const float slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case SAND_UNDER: {
      Vec3 to = goal_of(g, m);
      const float dx = m.pos.x - to.x, dz = m.pos.z - to.z, d = sqrtf(dx * dx + dz * dz);
      if (d > 1e-3f) to = v3(to.x + dx / d * SAND_FAR, 0.0f, to.z + dz / d * SAND_FAR);   // SAND_FAR from it, on its side
      float dvx = 0.0f, dvz = 0.0f;
      steer(g, m, to, m.speed * 1.2f * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      if (((g.tick + (unsigned)k) % 5u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_MARS_DUST, v3(0, 0.7f, 0), 0.7f, 18);
      if (((g.tick + (unsigned)k) % 45u) == 0u) ev_sound(g, SND_SAND_DIG, m.pos);
      ++m.state_t;
      const bool there = m.target >= 0 && dist2d(to, m.pos) < 0.8f;
      if (!(there || m.state_t >= SAND_UNDER_MAX) || m.cd > 0) return;
      // Out, turned to its target, the lane of the jet marked (up to the first wall or rock).
      m.under = 0;
      m.vx = m.vz = 0.0f;
      const Vec3 t = m.target >= 0 ? g.pl[m.target].pos : to;
      m.el_yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
      m.yaw = m.el_yaw;
      bool wall;
      m.el_len = lane_free(g, m.pos, m.el_yaw, 0.3f, SAND_LEN, true, &wall);
      Marker* mk = marker_new(g, MK_LANE, v3(m.pos.x, 0.0f, m.pos.z), SAND_HALF, SAND_AIM_T + 20);
      if (mk) {
        mk->yaw = m.el_yaw;
        mk->len = m.el_len;
        mk->fire_at = SAND_AIM_T;
      }
      m.state = SAND_AIM;
      m.windup = m.state_t = SAND_AIM_T;
      m.reveal = SAND_AIM_T + SAND_OUT_T;
      dust(g, m.pos, 8, 0.9f);
      ev_sound(g, SND_SAND_DIG, m.pos);
      m.sq_v += 3.0f;
      return;
    }
    case SAND_AIM:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      lane_blow(g, m.pos, m.el_yaw, m.el_len, SAND_HALF, m.dmg, SAND_KNOCK);
      for (int s = 1; s <= 5; ++s) {
        const Vec3 d = dir_yaw(m.el_yaw);
        puff(g, m.pos + d * (m.el_len * (float)s / 5.0f) + v3(0, 0.4f, 0), PK_PUFF, PC_MARS_DUST, d * 3.0f, 1.0f, 22);
      }
      ev_sound(g, SND_SAND_JET, m.pos);
      m.state = SAND_JET;
      m.windup = m.state_t = SAND_OUT_T;
      m.sq_v -= 2.0f;
      return;
    case SAND_JET:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 3.0f);
      if (--m.state_t > 0) return;
      m.state = SAND_DIVE;
      m.windup = m.state_t = SAND_DIVE_T;
      ev_sound(g, SND_SAND_DIG, m.pos);
      return;
    case SAND_DIVE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      [[fallthrough]];                             // under again
    default:
      m.under = 1;
      m.state = SAND_UNDER;
      m.state_t = 0;
      if (m.cd < 40) m.cd = (int)(60.0f / shoot_scale(g));
      dust(g, m.pos, 6, 0.8f);
      return;
  }
}

// Placeholder: the scarabs' swarm, faster in the wind (storm_on); whoever it touches is pushed aside.
void devil(Game& g, Monster& m, int k) {
  m.state = DEVIL_SPIN;
  whirl_step(g, m, k, 1.0f, 3.0f);
  if (((g.tick + (unsigned)k) % 90u) == 0u && (k % 3) == 0) ev_sound(g, SND_DEVIL_WHIRL, m.pos);
}

// Placeholder: slow after its target; from 3 to 10 m with a free lane it marks it and charges along it
// (braced against the wind): whoever is in it is hit and thrown aside. If the lane ends against a wall it
// stays stunned there for 2 seconds, taking more damage (rover_hurt).
void rover(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case ROVER_AIM:
      brace(m);
      face_yaw(m, m.el_yaw, 6.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 15) == 0) ev_sound(g, SND_ROVER_ENGINE, m.pos);
      if (--m.state_t > 0) return;
      m.state = ROVER_CHARGE;
      m.yaw = m.el_yaw;
      return;
    case ROVER_CHARGE:
      brace(m);
      if ((g.tick & 3u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_MARS_DUST, v3(-d_sin(m.yaw), 0.5f, -d_cos(m.yaw)), 0.8f, 16);
      if (!lane_run(g, m, ROVER_V * slow, m.dmg, 1.0f)) return;
      if (against_wall(g, m)) {                  // the lane ended against an obstacle: stunned
        m.state = ROVER_STUN;
        m.state_t = ROVER_STUN_T;
        ev_sound(g, SND_ROVER_CRASH, m.pos);
        add_shake(g, 0.15f);
      } else {
        m.state = ROVER_DRIVE;
        m.cd = (int)(120.0f / shoot_scale(g));
      }
      return;
    case ROVER_STUN:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = ROVER_DRIVE;
      m.cd = (int)(90.0f / shoot_scale(g));
      return;
    default: {
      m.state = ROVER_DRIVE;
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      float dvx = 0.0f, dvz = 0.0f;
      if (d > r + PL_R + 0.1f) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.15f, true);
      touch_damage(g, m, m.dmg * 0.5f, 5.0f, 60);
      if (((g.tick + (unsigned)k) % 50u) == 0u) ev_sound(g, SND_ROVER_ENGINE, m.pos);
      if (m.target < 0 || m.cd > 0 || d < 3.0f || d > 10.0f) return;
      const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, ROVER_LANE, false, &wall);
      if (free < d - (r + PL_R + 0.3f) || free < 2.0f) return;
      lane_begin(g, m, yaw, free, ROVER_V, ROVER_WIND, wall);
      m.state = ROVER_AIM;
      m.windup = m.state_t = ROVER_WIND;
      return;
    }
  }
}

float rover_hurt(const Game& g, const Monster& m, float dmg) { return m.state == ROVER_STUN ? dmg * ROVER_STUN_K : dmg; }

// --- mini-bosses ---------------------------------------------------------------------------------------

// Placeholder: it flies like the golden scarab; every few seconds it stops and pulls whoever is within its
// marked circle (4 m) towards its middle for 2.5 s (pull_players), where it hurts by touching. Every ten
// seconds four devils around it, if fewer than eight monsters are in the zone.
void dust_devil(Game& g, Monster& m, int k) {
  const float hover = 1.15f + ELITE_FLY;
  if (--m.el_swarm <= 0) {
    m.el_swarm = ELITE_SWARM_EVERY;
    if (count_monsters(g) < EL_SWARM_CAP) elite_call(g, m, MO_DIAVOLETTO, 4, true);
  }
  if (m.el_act == EM_PULL) {
    pick_target(g, m, k);
    m.fly += (hover - m.fly) * 0.2f;
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    m.yaw = d_wrap_pi(m.yaw + 9.0f * DT);
    if (++m.el_t > LEAP_MARK_T / 2) pull_players(g, v3(m.pos.x, 0.0f, m.pos.z), PULL_R, PULL_V);
    if ((m.el_t % 40) == 1) ev_sound(g, SND_DEVIL_WHIRL, m.pos);
    if ((m.el_t & 3) == 0) {
      const float a = (float)m.el_t * 0.4f;
      puff(g, m.pos + v3(d_cos(a) * PULL_R * 0.8f, 0.2f, d_sin(a) * PULL_R * 0.8f), PK_PUFF, PC_MARS_DUST,
           v3(-d_sin(a) * 3.0f, 0.6f, d_cos(a) * 3.0f), 0.9f, 20);
    }
    touch_damage(g, m, m.dmg, 2.0f, 45);
    if (m.el_t >= PULL_T + LEAP_MARK_T / 2) {
      m.el_act = EM_NONE;
      m.el_cd = (int)(300.0f / shoot_scale(g));
    }
    return;
  }
  whirl_step(g, m, k, hover, 3.5f);
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_cd > 0 || m.target < 0 || dist2d(g.pl[m.target].pos, m.pos) > PULL_R + 2.0f) return;
  m.el_act = EM_PULL;
  m.el_t = 0;
  marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), PULL_R, LEAP_MARK_T / 2 + PULL_T);
}

// Placeholder: on foot after its target; from 3 to 8 m (or after a second and a half near a target it cannot
// touch, in a nook too narrow for it) it marks the circle where it will land (on the target, or as near as it
// fits), leaps there (whoever is in the circle when it lands is hit) and lays three cobwebs in a fan in front
// of it. At half health, once, three spiders. Walking, Monster::state_t counts the frames near its target
// without touching it.
void giant_spider(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_RAGNO, 3, false);
  }
  if (m.el_act == EM_GREAT_LEAP) {
    brace(m);
    ++m.el_t;
    if (m.el_t <= LEAP_MARK_T) {                        // crouched, the circle filling
      if (m.target >= 0) face_to(m, v3(m.cdx, 0.0f, m.cdz), 6.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.el_t == LEAP_MARK_T) ev_sound(g, SND_SPIDER_LEAP, m.pos);
      return;
    }
    // In the air: from where it was (m.way) to the circle (cdx, cdz), in a straight line where it fits.
    const float f = (float)(m.el_t - LEAP_MARK_T) / (float)LEAP_AIR_T;
    m.pos.x = m.way.x + (m.cdx - m.way.x) * f;
    m.pos.z = m.way.z + (m.cdz - m.way.z) * f;
    if (m.el_t < LEAP_MARK_T + LEAP_AIR_T) return;
    const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || p.pos.y > 0.6f || dist2d(p.pos, c) > LEAP_R + PL_R * 0.5f) continue;
      hurt_player(g, j, m.dmg, c, 7.0f);
    }
    for (int w = -1; w <= 1; ++w) {                     // three cobwebs in a fan, ahead
      const Vec3 at = c + dir_yaw(m.yaw + 0.6f * (float)w) * 2.4f;
      if (level_zone_at(&g.L, at.x, at.z) == g.zone && !level_hole_at(&g.L, at.x, at.z)) web_new(g, at, SPIDER_WEB_R, WEB_FRAMES);
    }
    ev_sound(g, SND_WEB, c);
    dust(g, c, 12, 1.3f);
    add_shake(g, 0.2f);
    m.el_act = EM_NONE;
    m.cd = (int)(100.0f / shoot_scale(g));
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  touch_damage(g, m, m.dmg * 0.5f, 4.0f, 48);
  m.state_t = m.target >= 0 && d < 3.0f && d > r + PL_R + 0.12f ? m.state_t + 1 : 0;    // (0.12: touch_damage's reach)
  Vec3 spot;
  const bool stuck = d < 3.0f && m.state_t >= 90 && m.state_t % 30 == 0;     // (it looks for a spot twice a second)
  if (m.target < 0 || m.cd > 0 || d > 8.0f || (d < 3.0f && !stuck) || !leap_spot(g, m.pos, to, r, &spot)) return;
  m.el_act = EM_GREAT_LEAP;
  m.el_t = 0;
  m.state_t = 0;
  m.way = m.pos;
  m.cdx = spot.x;
  m.cdz = spot.z;
  marker_new(g, MK_LOB, spot, LEAP_R, LEAP_MARK_T + LEAP_AIR_T + 2);    // (still on the ground in the frame it lands)
  ev_sound(g, SND_SPIDER_HISS, m.pos);
}

// Placeholder: on foot after its target; from 3 to 10 m two charges in a row, each along its marked lane
// (the second towards where the target is then). At 2/3 and at 1/3 of its health two sand spitters.
void armored_rover(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    elite_call(g, m, MO_SPUTASABBIA, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
  }
  if (m.el_act == EM_TWO_CHARGES) {
    brace(m);
    if (m.state == ROVER_AIM) {
      face_yaw(m, m.el_yaw, 6.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 15) == 0) ev_sound(g, SND_ROVER_ENGINE, m.pos);
      if (--m.state_t > 0) return;
      m.state = ROVER_CHARGE;
      m.yaw = m.el_yaw;
      return;
    }
    if (!lane_run(g, m, ROVER_V * slow, m.dmg, 1.2f)) return;
    if (against_wall(g, m)) {
      ev_sound(g, SND_ROVER_CRASH, m.pos);
      add_shake(g, 0.2f);
    }
    // The second charge, if there is room for it; otherwise stunned a moment (or done).
    if (++m.el_t < 2 && m.target >= 0) {
      const Vec3 t = g.pl[m.target].pos;
      const float yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, ROVER_LANE, false, &wall);
      if (free >= 2.0f) {
        lane_begin(g, m, yaw, free, ROVER_V, ROVER_WIND / 2, wall);
        m.state = ROVER_AIM;
        m.windup = m.state_t = ROVER_WIND / 2;
        return;
      }
    }
    m.el_act = EM_NONE;
    m.state = ROVER_STUN;
    m.state_t = 60;
    return;
  }
  if (m.state == ROVER_STUN) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.state = ROVER_DRIVE;
    m.cd = (int)(110.0f / shoot_scale(g));
    return;
  }
  m.state = ROVER_DRIVE;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg * 0.6f, 6.0f, 60);
  if (m.target < 0 || m.cd > 0 || d < 3.0f || d > 10.0f) return;
  const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
  bool wall;
  const float free = lane_free(g, m.pos, yaw, r, ROVER_LANE, false, &wall);
  if (free < d - (r + PL_R + 0.3f) || free < 2.0f) return;
  lane_begin(g, m, yaw, free, ROVER_V, ROVER_WIND, wall);
  m.el_act = EM_TWO_CHARGES;
  m.el_t = 0;
  m.state = ROVER_AIM;
  m.windup = m.state_t = ROVER_WIND;
}

}  // namespace marte

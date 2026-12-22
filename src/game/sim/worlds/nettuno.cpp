// Neptune (0.14): its monsters (current sharks, lantern fish, piranhas, armoured crabs, the tentacles of the Kraken) and their mini-bosses (the
// hammerhead, the great lantern, the emperor crab). Their rows are in MONS (worlds/registry.cpp), the states and the numbers they share with
// their drawings in worlds/nettuno.h; what they share with the monsters of the other planets in monsters.cpp (namespace mon) and in
// worlds/blows.h (namespace blow: every blow marked before it comes, one at a time on the same hero, none at who is in the air). The sea
// currents, the lights and the grip are in worlds/nettuno_mare.cpp. The design is in docs/PIANO.md (Nettuno).
//
//  - current shark (the fast one): round its hero with its fin out of the sand, faster with the current; then the circle where they stand is
//    marked and it leaps onto it, over whatever is in between; after the leap it lies on the sand a moment.
//  - lantern fish (the shooter; it swims in mid water): two lights, one on its hero and one where they are going, that lie lit on their circles
//    for a second and burst. When somebody comes near it puts its lamp out and darts away.
//  - piranhas (the swarm): one school round a head; the head marks a lane and the whole school goes down it, one after the other; at most
//    three bites on the same hero each time.
//  - armoured crab (the big one): its big claw always towards its hero: from in front the blows do a third. The claw comes down on a marked
//    circle and stays stuck in the sand: then they get through from every side. Farther off it runs sideways along a marked lane.
//  - tentacle: planted where it came out; it lashes a lane, sweeps a sector (jump it), or marks a circle and holds up whoever is still in it.
// The mini-bosses are their giant versions with one move more: the hammerhead leaps three times in a row, then lies on the sand; the great
// lantern throws five lights in a row or a ring of them round itself; the emperor crab brings its claws down left, right and both (a wave to
// jump), and at half health loses its armour: faster, and the blows get through.
//
// Fields of Monster they use:
//  - sharks: chain[0] where it bites, chain[1] from where it leapt; strafe which way round; el_swarm the leaps of the hammerhead;
//  - lanterns: el_swarm the lights thrown; el_yaw the way it darts; strafe_t the frames it looks for a free place;
//  - piranhas: el_swarm the place in the row; chain[0], el_yaw, el_len, el_run the lane of the dash;
//  - crabs: chain[0] the middle of the claw's circle; el_* the run; the emperor's nchain: 1 once its armour is gone;
//  - tentacles: el_yaw the lash or the sweep; chain[0] the circle of the grip; el_swarm the last move.
#include "game/sim/worlds/nettuno.h"
#include "game/sim/worlds/blows.h"
#include "game/sim/worlds/venere.h"      // the span of the sweep: one the view draws
#include "platform/plat.h"

namespace nettuno {

using namespace mon;
using namespace blow;

namespace {

const int SWARM_CAP = 11;                 // the reinforcements of a mini-boss: only with fewer monsters than this around
const float SHARK_TOUCH_K = 0.35f, CRAB_TOUCH_K = 0.45f, SWEEP_HALF = venere::DRAGON_BREATH_HALF;
const int SHARK_CD = 135, HAMMER_CD = 150, CRAB_CD = 140, EMPEROR_CD = 130, ARM_CD = 110;

// How fast it swims: with the current RIDE_K times, never slowed by it.
float ride(const Game& g, const Monster& m, float dvx, float dvz) {
  float fx, fz;
  if (!flow_at(g, m.pos, &fx, &fz)) return 1.0f;
  const float l = sqrtf(dvx * dvx + dvz * dvz);
  return l > 1e-3f && (dvx * fx + dvz * fz) / (l * FLOW_V) > 0.4f ? RIDE_K : 1.0f;
}

// Round its hero at `ring` metres (Monster::strafe which way, turned by a wall): the speed wanted.
void circle(Game& g, Monster& m, int k, Vec3 to, float d, float ring, float spd, float* dvx, float* dvz) {
  if (d < 1e-3f) return;
  if (m.strafe == 0.0f) m.strafe = (k & 1) ? 1.0f : -1.0f;
  const float dx = (m.pos.x - to.x) / d, dz = (m.pos.z - to.z) / d, in = clampf((d - ring) * 0.6f, -1.0f, 1.0f), side = sqrtf(fmaxf(0.0f, 1.0f - in * in));
  *dvx = (-dx * in + dz * side * m.strafe) * spd;
  *dvz = (-dz * in - dx * side * m.strafe) * spd;
  if (!fits(g, m.pos.x + *dvx * 0.25f, m.pos.z + *dvz * 0.25f, monster_r(m))) m.strafe = -m.strafe;
}

// --- the leap of the sharks --------------------------------------------------------------------------------------------------

bool begin_bite(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t) || level_blocked(&g.L, m.pos + v3(0, 0.8f, 0), v3(t.x, 0.8f, t.z))) return false;
  if (!level_body_ok(&g.L, t.x, t.z, 0.0f, monster_r(m) * 0.9f, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const float r = BITE_R * (m.elite ? 1.25f : 1.0f);
  const int wind = DIVE_T + (slips(g, j) ? ICE_MORE : 0);
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (in_play(g, i) && dist2d(g.pl[i].pos, t) < r + PL_R && !walks_out(g, i, t, 0.0f, 0.0f, 0.0f, 0.0f, wind + BITE_FLY, r)) return false;
  marker_new(g, MK_LOB, v3(t.x, 0.0f, t.z), r, wind + BITE_FLY + 1);
  m.chain[0] = v3(t.x, 0.0f, t.z);
  m.yaw = yaw_to(m, t);
  m.vx = m.vz = 0.0f;
  m.sq_v -= 2.4f;
  phase(m, SH_DIVE, wind);
  ev_sound(g, SND_SHARK, m.pos);
  return true;
}

// One step of a leap already begun; true while it lasts.
bool bite_step(Game& g, Monster& m, float dmg) {
  if (m.state == SH_DIVE) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_to(m, m.chain[0], 12.0f);
    if (--m.state_t > 0) return true;
    m.chain[1] = m.pos;
    m.hitmask = spared(g);
    phase(m, SH_LEAP, BITE_FLY);
    m.sq_v += 3.0f;
    burst(g, m.pos + v3(0, 0.3f, 0), 6, PC_WATER, 3.0f);
    ev_sound(g, SND_PLUNGE, m.pos);
    return true;
  }
  if (m.state != SH_LEAP) return false;
  brace(m);
  const float u = 1.0f - (float)(m.state_t - 1) / (float)BITE_FLY;
  const Vec3 p = m.chain[1] + (m.chain[0] - m.chain[1]) * u;
  m.vx = (p.x - m.pos.x) / DT;
  m.vz = (p.z - m.pos.z) / DT;
  m.pos.x = p.x;
  m.pos.z = p.z;
  m.fly = BITE_H * 4.0f * u * (1.0f - u);
  if (--m.state_t > 0) return true;
  m.fly = 0.0f;
  m.vx = m.vz = 0.0f;
  const float r = BITE_R * (m.elite ? 1.25f : 1.0f);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || thrown(q) || q.pos.y > 1.0f || dist2d(q.pos, m.chain[0]) > r + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg, m.chain[0], 4.0f);
  }
  burst(g, m.pos + v3(0, 0.3f, 0), 8, PC_WATER, 3.5f);
  puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, v3(0, 0.8f, 0), 1.0f, 20);
  marker_new(g, MK_BLAST, m.chain[0], r, 10);
  add_shake(g, m.elite ? 0.2f : 0.08f);
  ev_sound(g, SND_BITE, m.pos);
  m.sq_v -= 3.5f;
  return false;
}

// --- the lights of the lantern fish --------------------------------------------------------------------------------------------

bool lume_ok(const Game& g, Vec3 p) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && !level_hole_at(&g.L, p.x, p.z) && level_top_at(&g.L, p.x, p.z) < 0.6f;
}

// A light lobbed from m onto dest: its circle marked until it bursts.
bool throw_lume(Game& g, Monster& m, Vec3 dest, float dmg) {
  const Vec3 from = m.pos + dir_yaw(m.yaw) * (monster_r(m) + 0.2f) + v3(0, m.fly + 0.6f, 0);
  const float T = lob_time(g, (float)LUME_FLY * DT);
  const Vec3 v = v3((dest.x - from.x) / T, (0.25f - from.y + 0.5f * grav(g) * T * T) / T, (dest.z - from.z) / T);
  Shot* s = shot_new(g, SK_LUME, -1, from, v);
  if (!s) return false;
  s->dmg = dmg;
  s->r = LUME_R;
  s->target = 0;
  marker_new(g, MK_LOB, v3(dest.x, 0.0f, dest.z), LUME_R, (int)(T * 60.0f + 0.5f) + LUME_T);
  ev_sound(g, SND_LUME, m.pos);
  m.sq_v += 1.6f;
  return true;
}

// Away from whoever is at `from`, where there is room (16 ways: the one that leaves them the most): its yaw; false: none.
bool way_off(Game& g, const Monster& m, Vec3 from, float len, float* yaw) {
  float best = 0.0f;
  for (int a = 0; a < 16; ++a) {
    const float y = (float)a * (D_PI / 8.0f);
    bool wall;
    const float l = lane_free(g, m.pos, y, monster_r(m), len, true, &wall);
    const float gain = dist2d(m.pos + dir_yaw(y) * l, from) - dist2d(m.pos, from);
    if (l < 1.5f || gain <= best) continue;
    best = gain;
    *yaw = y;
  }
  return best > 1.0f;
}

void hover(Game& g, Monster& m, int k, float h) {
  m.fly += (h + 0.12f * d_sin((float)(g.tick + (unsigned)k * 23u) * 0.06f) - m.fly) * 0.08f;
}

// --- the school of piranhas ------------------------------------------------------------------------------------------------------

bool fish(const Monster& m) { return m.alive && m.type == MO_PIRANHA && m.rise == 0 && m.flee == 0; }
// The head of its school (the first of them after the same hero) and its place behind it.
int school_head(const Game& g, const Monster& m, int k, int* rank) {
  int head = -1, n = 0;
  for (int q = 0; q < MAX_MONSTERS; ++q) {
    if (!fish(g.mo[q]) || g.mo[q].target != m.target) continue;
    if (head < 0) head = q;
    if (q == k) break;
    n++;
  }
  *rank = n;
  return head < 0 ? k : head;
}

// --- the claws of the crabs --------------------------------------------------------------------------------------------------------

void claw_mark(Game& g, Monster& m, Vec3 c, float r, int wind) {
  marker_new(g, MK_LOB, v3(c.x, 0.0f, c.z), r, wind + 2);
  m.chain[0] = v3(c.x, 0.0f, c.z);
  m.el_len = r;
  m.vx = m.vz = 0.0f;
  phase(m, CR_SLAM, wind);
  ev_sound(g, SND_CRAB, m.pos);
}

// Would a tentacle's blow (a lane, or with half_a a sector) take a hero who is already leaving another, or who has no way out of it?
bool arm_fair(const Game& g, Vec3 from, float yaw, float len, float half, float half_a, int wind) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j) || g.pl[j].held > 0) continue;
    const Vec3 p = g.pl[j].pos;
    if (marked_at(g, p) && (half_a > 0.0f ? in_sector(from, yaw, len + 2.0f, half_a + 0.6f, p) : in_lane(from, yaw, len + 2.0f, half + 2.0f, p))) return false;
    if (!(half_a > 0.0f ? in_sector(from, yaw, len + 0.5f, half_a + 0.1f, p) : in_lane(from, yaw, len + 0.5f, half + 0.5f, p))) continue;
    if (!walks_out(g, j, from, yaw, len, half, half_a, wind)) return false;
  }
  return true;
}

bool claw_leaves_room(const Game& g, Vec3 c, float r, int wind) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (in_play(g, i) && dist2d(g.pl[i].pos, c) < r + PL_R && !walks_out(g, i, c, 0.0f, 0.0f, 0.0f, 0.0f, wind, r)) return false;
  return true;
}

bool begin_claw(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t);
  const int wind = CLAW_T + (slips(g, j) ? ICE_MORE : 0);
  const Vec3 c = m.pos + dir_yaw(yaw) * CLAW_AHEAD;
  if (!claw_leaves_room(g, c, CLAW_R, wind)) return false;
  m.el_yaw = m.yaw = yaw;
  claw_mark(g, m, c, CLAW_R, wind);
  return true;
}

// One step of the claw that comes down; true while it is in the air. wave: a shock wave with it.
bool claw_step(Game& g, Monster& m, float dmg, bool wave) {
  if (m.state != CR_SLAM) return false;
  brace(m);
  move(g, m, 0.0f, 0.0f, 0.4f, false);
  face_yaw(m, m.el_yaw, 8.0f);
  if (--m.state_t > 0) return true;
  const Vec3 c = m.chain[0];
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > 0.6f || dist2d(p.pos, c) > m.el_len + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg, c, 6.0f);
  }
  if (wave) {
    Marker* w = wave_new(g, c, 7.5f, 60, dmg * 0.6f);
    if (w) w->hitmask |= spared(g);
  }
  burst(g, c + v3(0, 0.3f, 0), 10, PC_SAND, 4.0f);
  marker_new(g, MK_BLAST, c, m.el_len, 12);
  add_shake(g, m.elite ? 0.3f : 0.16f);
  ev_sound(g, SND_CLAW, c);
  m.sq_v -= 3.0f;
  return false;
}

bool begin_run(Game& g, Monster& m, int j, float len_max) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), half = monster_r(m) + 0.12f;
  bool wall;
  const float len = charge_len(g, m, yaw, len_max, &wall);
  if (len < d - half || !clear_of_blows(g, m.pos, yaw, len, half)) return false;
  charge_begin(g, m, yaw, len, RUN_V, RUN_WIND, wall);
  m.hitmask = 0;
  m.vx = m.vz = 0.0f;
  m.sq_v -= 2.0f;
  phase(m, CR_AIM, RUN_WIND);
  ev_sound(g, SND_CRAB, m.pos);
  return true;
}

// It runs sideways: its body turned a quarter from where it goes.
bool run_step(Game& g, Monster& m, float dmg) {
  if (m.state == CR_AIM) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw + D_HALF_PI, 8.0f);
    if (--m.state_t > 0) return true;
    m.hitmask = spared(g);
    phase(m, CR_RUN, (int)(m.el_len / RUN_V * 60.0f) + 14);
    ev_sound(g, SND_PLUNGE, m.pos);
    return true;
  }
  if (m.state != CR_RUN) return false;
  const int r = charge_run(g, m, RUN_V, dmg, 0.45f, 8.0f);
  m.yaw = d_wrap_pi(m.el_yaw + D_HALF_PI);
  if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_SAND, v3(0, 0.6f, 0), 0.8f, 16);
  if (r == CHARGE_RUN && --m.state_t > 0) return true;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].yaw == m.el_yaw) g.mk[i].alive = false;
  return false;
}

// Sideways towards (or round) its hero, its big claw towards them.
void crab_walk(Game& g, Monster& m, int k, Vec3 to, float d, float spd) {
  float dvx = 0.0f, dvz = 0.0f;
  if (d > CLAW_NEAR - 0.4f) {
    if (m.elite) elite_steer(g, m, to, spd, &dvx, &dvz);
    else steer(g, m, to, spd, &dvx, &dvz);
  } else {
    circle(g, m, k, to, d, CLAW_NEAR - 0.6f, spd * 0.7f, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.15f, false);
  if (m.target >= 0) face_to(m, to, 2.4f);
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------------------------------

void shark(Game& g, Monster& m, int k) {
  if (m.state != SH_DIVE && m.state != SH_LEAP) pick_target(g, m, k);
  const int was = m.state;
  if (bite_step(g, m, m.dmg)) return;
  if (was == SH_LEAP) {
    phase(m, SH_BEACHED, BEACHED_T);
    m.cd = (int)((float)SHARK_CD / shoot_scale(g));
  }
  if (m.state == SH_BEACHED) {
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    if (--m.state_t > 0) return;
  }
  m.state = SH_CIRCLE;
  m.windup = m.state_t = 0;
  m.fly = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && m.cd == 0 && d >= BITE_NEAR && d <= BITE_FAR && begin_bite(g, m, m.target)) return;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target < 0 || d > SHARK_RING + 2.5f || !walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false)) steer(g, m, to, spd, &dvx, &dvz);
  else circle(g, m, k, to, d, SHARK_RING, spd, &dvx, &dvz);
  const float rk = ride(g, m, dvx, dvz);
  move(g, m, dvx * rk, dvz * rk, 0.16f, true);
  touch(g, m, m.dmg * SHARK_TOUCH_K, 3.0f, 50);
}

void lantern(Game& g, Monster& m, int k) {
  if (m.state != LA_THROW && m.state != LA_DARK) pick_target(g, m, k);
  if (m.el_cd > 0) m.el_cd--;
  hover(g, m, k, LANTERN_HOVER);
  if (m.state == LA_THROW) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if (--m.state_t > 0) return;
    if (m.el_swarm < 2) {
      if (aimable(g, m.target)) {
        const Player& p = g.pl[m.target];
        const Vec3 c = v3(p.pos.x, 0.0f, p.pos.z), a = c + v3(p.vx, 0.0f, p.vz) * 0.75f;
        // The first one on them, the second where they are going (if they stand still, a little to the side).
        const Vec3 s = m.el_swarm == 0 ? c : (dist2d(a, c) > 1.2f ? a : c + dir_yaw(yaw_to(m, c) + D_HALF_PI) * ((k & 1) ? 2.2f : -2.2f));
        if (lume_ok(g, s) && (m.el_swarm == 1 || !marked_at(g, s))) throw_lume(g, m, s, m.dmg);
      }
      m.el_swarm++;
      phase(m, LA_THROW, LUME_EVERY);
      return;
    }
    m.cd = (int)(150.0f / shoot_scale(g));
    phase(m, LA_REST, 20);
    return;
  }
  if (m.state == LA_DARK) {
    const Vec3 d = dir_yaw(m.el_yaw);
    const float v = DARK_V * clampf((float)m.state_t / 12.0f, 0.2f, 1.0f);
    m.yaw = m.el_yaw;
    const float moved = move(g, m, d.x * v, d.z * v, 0.6f, false);
    if (--m.state_t > 0 && moved > 0.01f) return;
    phase(m, LA_REST, 16);
    m.el_cd = 210;
    return;
  }
  if (m.state == LA_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  m.state = LA_SWIM;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && d < DARK_NEAR && m.el_cd == 0) {
    float yaw = 0.0f;
    if (way_off(g, m, to, DARK_LEN, &yaw)) {
      m.el_yaw = m.yaw = yaw;
      phase(m, LA_DARK, (int)(DARK_LEN / DARK_V * 60.0f) + 6);
      ev_sound(g, SND_LAMP_OUT, m.pos);
      return;
    }
    m.el_cd = 30;
  }
  if (m.target >= 0 && m.cd == 0 && d >= LUME_NEAR - 2.0f && d <= LUME_FAR && aimable(g, m.target) && lume_ok(g, to) && !marked_at(g, to)) {
    if (level_blocked(&g.L, m.pos + v3(0, 1.4f, 0), v3(to.x, 1.0f, to.z))) {
      m.cd = 20;
      m.strafe_t = 60;
    } else {
      m.el_swarm = 0;
      m.vx = m.vz = 0.0f;
      phase(m, LA_THROW, LUME_WIND);
      ev_sound(g, SND_LAMP, m.pos);
      return;
    }
  }
  if (m.strafe_t > 0) m.strafe_t--;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d < LUME_NEAR && d > 1e-3f && m.strafe_t == 0) {
    dvx = (m.pos.x - to.x) / d * spd;
    dvz = (m.pos.z - to.z) / d * spd;
  } else if (d > LUME_FAR - 2.5f || m.target < 0 || m.strafe_t > 0) {
    steer(g, m, to, spd, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.1f, false);
  if (m.target >= 0) face_to(m, to, 5.0f);
}

void piranha(Game& g, Monster& m, int k) {
  if (m.state != PI_AIM && m.state != PI_DASH) pick_target(g, m, k);
  hover(g, m, k, FISH_HOVER);
  const float spd = m.speed * slow_of(m);
  if (m.state == PI_AIM) {                               // to its place in the row, behind the start of the lane
    brace(m);
    const Vec3 d = dir_yaw(m.el_yaw), at = m.chain[0] - d * (0.35f * (float)m.el_swarm);
    const float ex = at.x - m.pos.x, ez = at.z - m.pos.z, e = sqrtf(ex * ex + ez * ez), v = fminf(6.0f, e * 8.0f);
    move(g, m, e > 0.02f ? ex / e * v : 0.0f, e > 0.02f ? ez / e * v : 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw, 12.0f);
    if (--m.state_t > 0) return;
    m.pos.x = m.el_swarm == 0 ? m.chain[0].x : m.pos.x;
    m.pos.z = m.el_swarm == 0 ? m.chain[0].z : m.pos.z;
    m.el_run = 0.0f;
    m.chain[1] = m.pos;
    m.hitmask = m.el_swarm < BITERS ? spared(g) : (uint8_t)0xFF;
    phase(m, PI_DASH, 200);
    if (m.el_swarm == 0) ev_sound(g, SND_PIRANHA, m.pos);
    return;
  }
  if (m.state == PI_DASH) {
    brace(m);
    const Vec3 d = dir_yaw(m.el_yaw), end = m.chain[0] + d * m.el_len;
    const float left = dist2d(end, m.pos), step = fminf(DASH_V * DT, left), nx = m.pos.x + (end.x - m.pos.x) / fmaxf(left, 1e-3f) * step,
                nz = m.pos.z + (end.z - m.pos.z) / fmaxf(left, 1e-3f) * step;
    const bool stop = !level_body_ok(&g.L, nx, nz, 0.0f, monster_r(m) * 0.7f, PL_STEP, BODY_FLY);
    if (!stop) {
      m.vx = (nx - m.pos.x) / DT;
      m.vz = (nz - m.pos.z) / DT;
      m.pos.x = nx;
      m.pos.z = nz;
    }
    m.yaw = m.el_yaw;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || p.pos.y > 0.9f || !in_lane(m.chain[0], m.el_yaw, m.el_len, DASH_HALF - PL_R * 0.5f, p.pos) ||
          dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.1f) continue;
      m.hitmask |= (uint8_t)(1u << j);
      hurt_player(g, j, m.dmg, m.pos - d, 1.0f);
    }
    if (!stop && left > step + 1e-3f && --m.state_t > 0) return;
    phase(m, PI_BACK, 36);
    m.vx = m.vz = 0.0f;
    m.cd = (int)(120.0f / shoot_scale(g));
    return;
  }
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.state == PI_BACK) {
    float dvx = 0.0f, dvz = 0.0f;
    if (d < SCHOOL_R && d > 1e-3f) {
      dvx = (m.pos.x - to.x) / d * spd;
      dvz = (m.pos.z - to.z) / d * spd;
    }
    move(g, m, dvx, dvz, 0.12f, true);
    if (--m.state_t > 0) return;
  }
  m.state = PI_SCHOOL;
  m.windup = m.state_t = 0;
  int rank = 0;
  const int head = school_head(g, m, k, &rank);
  float dvx = 0.0f, dvz = 0.0f;
  if (head != k && dist2d(g.mo[head].pos, m.pos) < 6.0f) {      // behind the head, two abreast
    const Monster& h = g.mo[head];
    const Vec3 b = dir_yaw(h.yaw), s = v3(b.z, 0.0f, -b.x);
    const Vec3 p = h.pos - b * (0.34f * (float)((rank + 1) / 2) + 0.1f) + s * (0.3f * ((rank & 1) ? 1.0f : -1.0f) + 0.12f * d_sin((float)(g.tick + (unsigned)k * 17u) * 0.13f));
    const float ex = p.x - m.pos.x, ez = p.z - m.pos.z, e = sqrtf(ex * ex + ez * ez);
    if (e > 0.05f) {
      const float v = fminf(1.0f, e * 1.6f) * spd * 1.5f / e;
      dvx = ex * v;
      dvz = ez * v;
    }
    move(g, m, dvx, dvz, 0.2f, false);
    face_yaw(m, h.yaw, 9.0f);
    return;
  }
  if (m.target >= 0 && m.cd == 0 && d >= 2.0f && d <= DASH_LEN - 1.0f && aimable(g, m.target) && !marked_at(g, to) &&
      !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) {
    const float yaw = yaw_to(m, to);
    bool wall;
    const float len = lane_free(g, m.pos, yaw, monster_r(m), DASH_LEN, true, &wall);
    if (len > d && clear_of_blows(g, m.pos, yaw, len, DASH_HALF)) {
      int n = 0;
      for (int q = 0; q < MAX_MONSTERS; ++q) {           // the whole school: each one its place in the row
        Monster& o = g.mo[q];
        if (!fish(o) || o.target != m.target || (o.state != PI_SCHOOL && o.state != PI_BACK) || dist2d(o.pos, m.pos) > SCHOOL_NEAR) continue;
        o.el_swarm = q == k ? 0 : ++n;
        o.chain[0] = v3(m.pos.x, 0.0f, m.pos.z);
        o.el_yaw = yaw;
        o.el_len = len;
        o.el_run = 0.0f;
        phase(o, PI_AIM, DASH_WIND + DASH_EVERY * o.el_swarm);
        o.cd = 1;
      }
      lane_mark(g, m.pos, yaw, len, DASH_HALF, DASH_WIND, (int)(len / DASH_V * 60.0f) + 4 + DASH_EVERY * (n < BITERS ? n : BITERS));
      m.vx = m.vz = 0.0f;
      return;
    }
    m.cd = 14;
  }
  if (m.target < 0 || d > SCHOOL_R + 2.5f) steer(g, m, to, spd, &dvx, &dvz);
  else circle(g, m, k, to, d, SCHOOL_R, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.14f, true);
}

bool shelled(const Monster& m) { return !m.elite || m.nchain == 0; }

float crab_guard(const Game& g, const Monster& m, float dmg, int owner) {
  if (owner < 0 || owner >= MAX_PLAYERS || m.state == CR_STUCK || !shelled(m)) return dmg;
  const Vec3 p = g.pl[owner].pos;
  return fabsf(d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw)) < GUARD_HALF ? dmg * GUARD_K : dmg;
}

void crab(Game& g, Monster& m, int k) {
  if (m.state != CR_SLAM && m.state != CR_AIM && m.state != CR_RUN) pick_target(g, m, k);
  const int was = m.state;
  if (claw_step(g, m, m.dmg, false) || run_step(g, m, m.dmg)) return;
  if (was == CR_SLAM) phase(m, CR_STUCK, STUCK_T);
  if (was == CR_RUN) phase(m, CR_REST, 34);
  if (m.state == CR_STUCK || m.state == CR_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.cd = (int)((float)CRAB_CD / shoot_scale(g));
  }
  m.state = CR_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && m.cd == 0 && !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) {
    if (d <= CLAW_NEAR + 0.5f && begin_claw(g, m, m.target)) return;
    if (d >= RUN_NEAR && d <= RUN_FAR && begin_run(g, m, m.target, RUN_LEN)) return;
  }
  crab_walk(g, m, k, to, d, m.speed * slow_of(m));
  touch(g, m, m.dmg * CRAB_TOUCH_K, 4.0f, 60);
}

// --- the tentacle -------------------------------------------------------------------------------------------------------------

void tentacle_defeated(Game& g, const Monster& m) {
  burst(g, m.pos + v3(0, 1.4f, 0), 12, PC_INK, 4.0f);
  ev_sound(g, SND_PLUNGE, m.pos);
  Boss& b = g.boss;
  if (b.alive && b.type == BOSS_KRAKEN && b.hp > 1.0f) {        // the Kraken feels it (never beaten by this alone)
    b.hp = fmaxf(1.0f, b.hp - b.hp_max * ARM_SHARE);
    b.shown = 150;
    b.hurt = 6;
  }
}

void tentacle(Game& g, Monster& m, int k) {
  if (m.state == 0) phase(m, TE_IDLE, 1);
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  brace(m);
  if (m.state == TE_LASH || m.state == TE_SWEEP) {
    face_yaw(m, m.el_yaw, 8.0f);
    if (--m.state_t > 0) return;
    int n;
    if (m.state == TE_LASH) {
      n = lane_hit(g, m.pos, m.el_yaw, m.el_len, LASH_HALF, m.dmg, 3.0f);
      for (int q = 1; q <= 5; ++q) puff(g, m.pos + dir_yaw(m.el_yaw) * (m.el_len * (float)q / 5.0f) + v3(0, 0.15f, 0), PK_PUFF, PC_SAND, v3(0, 1.0f, 0), 1.0f, 20);
    } else {
      n = fan_blow(g, m.pos, m.el_yaw, SWEEP_R, SWEEP_HALF, m.dmg * 0.8f, 7.0f, GROUND_TOP);
      blow_puffs(g, m.pos, m.el_yaw, SWEEP_R, SWEEP_HALF);
    }
    add_shake(g, 0.14f);
    ev_sound(g, SND_LASH, m.pos);
    m.sq_v -= 3.0f;
    (void)n;
    phase(m, TE_REST, 30);
    m.cd = (int)((float)ARM_CD / shoot_scale(g));
    return;
  }
  if (m.state == TE_GRAB) {
    face_to(m, m.chain[0], 6.0f);
    if (--m.state_t > 0) return;
    int got = -1;
    for (int j = 0; j < MAX_PLAYERS && got < 0; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || thrown(p) || !p.grounded || p.pos.y > 0.6f || dist2d(p.pos, m.chain[0]) > GRIP_R + PL_R * 0.5f) continue;
      if (grab_player(g, j, k)) got = j;
    }
    burst(g, m.chain[0] + v3(0, 0.3f, 0), 6, PC_WATER, 3.0f);
    ev_sound(g, SND_LASH, m.chain[0]);
    m.el_len = got >= 0 ? (float)got : -1.0f;
    phase(m, got >= 0 ? TE_HOLD : TE_REST, got >= 0 ? HELD_T + 10 : 30);
    m.cd = (int)((float)ARM_CD / shoot_scale(g));
    return;
  }
  if (m.state == TE_HOLD) {
    const int j = (int)m.el_len;
    if (--m.state_t > 0 && j >= 0 && j < MAX_PLAYERS && g.pl[j].held > 0 && g.pl[j].held_by == k + 1) return;
    phase(m, TE_REST, 30);
    return;
  }
  if (m.state == TE_REST && --m.state_t > 0) return;
  m.state = TE_IDLE;
  m.windup = m.state_t = 0;
  pick_target(g, m, k);
  if (m.target < 0) return;
  const Vec3 to = g.pl[m.target].pos;
  const float d = dist2d(to, m.pos);
  face_to(m, to, 3.0f);
  if (m.cd > 0) return;
  // One of them at a time (two in the last phase of the Kraken): the others wait.
  int busy = 0;
  for (int q = 0; q < MAX_MONSTERS; ++q)
    busy += q != k && g.mo[q].alive && g.mo[q].type == MO_TENTACOLO && (g.mo[q].state == TE_LASH || g.mo[q].state == TE_SWEEP || g.mo[q].state == TE_GRAB);
  if (busy >= (g.boss.alive && g.boss.stage > 1 ? 2 : 1) || !aimable(g, m.target) || marked_at(g, to)) {
    m.cd = 10;
    return;
  }
  const float yaw = yaw_to(m, to);
  int held = 0, fighting = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    held += in_play(g, j) && g.pl[j].held > 0;
    fighting += in_play(g, j);
  }
  const int next = m.el_swarm % 3;                       // the three moves in turn; those that do not suit give way
  for (int q = 0; q < 3; ++q) {
    const int mv = (next + q) % 3;
    if (mv == 0 && d <= LASH_LEN - 0.5f) {
      bool wall;
      const float len = lane_free(g, m.pos, yaw, 0.3f, LASH_LEN, true, &wall);
      if (len < d || !arm_fair(g, m.pos, yaw, len, LASH_HALF, 0.0f, LASH_T)) continue;
      lane_mark(g, m.pos, yaw, len, LASH_HALF, LASH_T, 4);
      m.el_len = len;
      m.el_yaw = yaw;
      phase(m, TE_LASH, LASH_T);
    } else if (mv == 1 && d <= SWEEP_R) {
      if (!arm_fair(g, m.pos, yaw, SWEEP_R, 0.0f, SWEEP_HALF, TSWEEP_T)) continue;
      sector_mark(g, m.pos, yaw, SWEEP_R, SWEEP_HALF, TSWEEP_T);
      m.el_yaw = yaw;
      phase(m, TE_SWEEP, TSWEEP_T);
    } else if (mv == 2 && d <= GRIP_FAR && held == 0 && fighting > 1) {      // (alone nobody could free them: never)
      const int wind = GRIP_T + (slips(g, m.target) ? ICE_MORE : 0);
      if (!claw_leaves_room(g, v3(to.x, 0.0f, to.z), GRIP_R, wind)) continue;
      marker_new(g, MK_LOB, v3(to.x, 0.0f, to.z), GRIP_R, wind + 2);
      m.chain[0] = v3(to.x, 0.0f, to.z);
      phase(m, TE_GRAB, wind);
    } else {
      continue;
    }
    m.el_swarm = mv + 1;
    m.sq_v += 2.0f;
    ev_sound(g, SND_TENTACLE, m.pos);
    return;
  }
  m.cd = 20;
}

// --- mini-bosses ----------------------------------------------------------------------------------------------------------------

void hammerhead(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_SQUALO, 2, false, false, SWARM_CAP);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.el_act == EM_THREE_BITES) {
    if (m.state == SH_DIVE || m.state == SH_LEAP) {
      if (bite_step(g, m, m.dmg)) return;
      elite_part(g, m);
      phase(m, SH_BEACHED, m.el_swarm < BITES ? BITE_PAUSE : BREATH_T);
      return;
    }
    move(g, m, 0.0f, 0.0f, 0.1f, false);
    if (--m.state_t > 0) return;
    if (m.el_swarm < BITES) {                            // the next leap, or out of breath already
      elite_target(g, m, k);
      if (m.target >= 0 && dist2d(g.pl[m.target].pos, m.pos) <= BITE_FAR + 2.0f && begin_bite(g, m, m.target)) {
        m.el_swarm++;
        return;
      }
      m.el_swarm = BITES;
      phase(m, SH_BEACHED, BREATH_T - BITE_PAUSE);
      return;
    }
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)HAMMER_CD / shoot_scale(g));
  }
  m.state = SH_CIRCLE;
  m.windup = m.state_t = 0;
  m.fly = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * elite_slow(m);
  if (m.el_cd <= 0 && m.target >= 0 && d <= BITE_FAR + 2.0f && begin_bite(g, m, m.target)) {
    m.el_act = EM_THREE_BITES;
    m.el_t = 0;
    m.el_swarm = 1;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.el_cd <= 0 || d > SHARK_RING + 2.0f || m.target < 0) {
    if (d > monster_r(m) + PL_R + 0.2f) elite_steer(g, m, to, spd, &dvx, &dvz);
  } else {
    circle(g, m, k, to, d, SHARK_RING, spd, &dvx, &dvz);
  }
  const float rk = ride(g, m, dvx, dvz);
  move(g, m, dvx * rk, dvz * rk, 0.15f, true);
  touch(g, m, m.dmg * SHARK_TOUCH_K, 5.0f, 60);
}

void great_lantern(Game& g, Monster& m, int k) {
  if (m.state != LA_DARK) elite_target(g, m, k);
  elite_thirds(g, m, MO_PIRANHA, 4, false, true, SWARM_CAP + 3);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  hover(g, m, k, LANTERN_HOVER + 0.35f);
  if (m.el_act == EM_LUMI_ROW || m.el_act == EM_LUMI_RING) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
    if (--m.state_t > 0) return;
    if (m.el_act == EM_LUMI_RING) {
      // The ring round it, all together, one place left empty: towards its hero's back.
      const float a0 = m.target >= 0 ? yaw_to(m, g.pl[m.target].pos) + D_PI : m.yaw;
      for (int q = 1; q < LRING_N + 1; ++q) {
        const Vec3 c = v3(m.pos.x, 0.0f, m.pos.z) + dir_yaw(a0 + D_TWO_PI * (float)q / (float)(LRING_N + 1)) * LRING_R;
        if (lume_ok(g, c)) throw_lume(g, m, c, m.dmg);
      }
      m.el_act = EM_NONE;
      m.el_cd = (int)(130.0f / shoot_scale(g));
      phase(m, LA_REST, 40);
      return;
    }
    if (m.el_swarm < 5) {
      if (aimable(g, m.target)) {
        const Vec3 t = g.pl[m.target].pos;
        if (lume_ok(g, t) && !marked_at(g, t)) throw_lume(g, m, v3(t.x, 0.0f, t.z), m.dmg);
      }
      m.el_swarm++;
      phase(m, LA_THROW, 18);
      return;
    }
    m.el_act = EM_NONE;
    m.el_cd = (int)(110.0f / shoot_scale(g));
    phase(m, LA_REST, 24);
  }
  if (m.state == LA_REST) {
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    if (--m.state_t > 0) return;
  }
  m.state = LA_SWIM;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * elite_slow(m);
  if (m.el_cd <= 0 && m.target >= 0) {
    const bool ring = m.nchain == 1;                   // (the row and the ring in turn; near, the ring)
    if ((ring || d < 3.0f) && d < LRING_R + 2.0f) {
      m.el_act = EM_LUMI_RING;
      m.nchain = 0;
    } else if (d <= LUME_FAR + 1.0f && aimable(g, m.target) && !marked_at(g, to) && !level_blocked(&g.L, m.pos + v3(0, 1.6f, 0), v3(to.x, 1.0f, to.z))) {
      m.el_act = EM_LUMI_ROW;
      m.nchain = 1;
    }
    if (m.el_act != EM_NONE) {
      m.el_t = 0;
      m.el_swarm = 0;
      m.vx = m.vz = 0.0f;
      phase(m, LA_THROW, LUME_WIND + 10);
      ev_sound(g, SND_LAMP, m.pos);
      return;
    }
  }
  float dvx = 0.0f, dvz = 0.0f;                          // (ready and still here: something hides its hero, it goes nearer)
  if (d > (m.nchain == 1 || (m.el_cd <= 0 && m.target >= 0) ? LRING_R : LUME_FAR - 3.0f)) elite_steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.1f, false);
  if (m.target >= 0) face_to(m, to, 5.0f);
}

void emperor_crab(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_PIRANHA, 4, false, true, SWARM_CAP + 3);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.nchain == 0 && m.hp < m.hp_max * 0.5f) {         // its armour goes: faster, and the blows get through
    m.nchain = 1;
    burst(g, m.pos + v3(0, 1.2f, 0), 20, PC_CLAY, 5.0f);
    add_shake(g, 0.4f);
    ev_sound(g, SND_SHELL, m.pos);
    show_msg(g, tr("CORAZZA ROTTA!"), tr("ora si colpisce da ogni parte"), 0x7FF0E4, 1, 90);
  }
  const float k_fast = m.nchain ? 1.35f : 1.0f;
  if (m.el_act == EM_CLAWS) {
    if (m.state == CR_SLAM) {
      if (claw_step(g, m, m.dmg, m.el_swarm == 2)) return;
      m.el_swarm++;
      if (m.el_swarm < 3) {                              // the next one: the other side, then both in front
        const float side = m.el_swarm == 1 ? -0.6f : 0.0f, r = m.el_swarm == 2 ? CLAW_R * 1.3f : CLAW_R;
        const Vec3 c = m.pos + dir_yaw(m.el_yaw + side) * (monster_r(m) + 1.3f);
        claw_mark(g, m, c, r, m.el_swarm == 2 ? 52 : 40);
        return;
      }
      phase(m, CR_STUCK, STUCK_T + 20);
      return;
    }
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    elite_part(g, m);
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)EMPEROR_CD / shoot_scale(g));
  }
  if (m.el_act == EM_LONG_RUN) {
    if (run_step(g, m, m.dmg)) return;
    if (m.state == CR_RUN) phase(m, CR_REST, 40);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    elite_part(g, m);
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)(EMPEROR_CD - 30) / shoot_scale(g));
  }
  m.state = CR_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  const bool nook = stuck(m, d);
  if (m.el_cd <= 0 && m.target >= 0 && (nook || !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z)))) {
    if ((d <= CLAW_NEAR + 1.4f || nook) && aimable(g, m.target) && !marked_at(g, to)) {
      const float yaw = yaw_to(m, to);
      const Vec3 c = m.pos + dir_yaw(yaw + 0.6f) * (monster_r(m) + 1.3f);
      m.el_yaw = m.yaw = yaw;
      m.el_act = EM_CLAWS;
      m.el_t = 0;
      m.el_swarm = 0;
      claw_mark(g, m, c, CLAW_R, CLAW_T);
      return;
    }
    if (d >= RUN_NEAR && begin_run(g, m, m.target, RUN_LEN + 3.0f)) {
      m.el_act = EM_LONG_RUN;
      m.el_t = 0;
      return;
    }
  }
  crab_walk(g, m, k, to, d, m.speed * 1.5f * k_fast * elite_slow(m));
  touch(g, m, m.dmg * CRAB_TOUCH_K, 5.0f, 60);
}

}  // namespace nettuno

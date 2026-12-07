// Venus (0.9): its monsters (lava salamanders, acid spitters, sulfur gnats, volcano turtles) and their mini-bosses
// (fire salamander, acid flower, mountain turtle). Their rows are in MONS (worlds/registry.cpp), the states they
// share with their drawings in worlds/venere.h; what they share with the monsters of the other planets is in
// monsters.cpp (namespace mon, monsters_int.h: swimming in the lava is mon::swim), the ground that burns and the
// pools in lava.cpp and combat.cpp.
//
// PLACEHOLDERS of the contract of Venus (docs/pianeti/venere.md, slice V1): simple behaviours that work with the
// common mechanics of 0.9 (swimming in the lava: Monster::under, mon::swim; the drops and the bubbles that leave a
// pool: SK_ACID, SK_MAGMA, pool_new; MonDef::defeated, MonDef::hurt). Every blow is marked on the ground before
// it comes. The final ones are written in this file.
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace venere {

using namespace mon;

namespace {

// Salamander: on the lava, with its target farther than SALA_DIVE_D, it dives and swims (SALA_SWIM_K times its
// speed) to the shore nearest to its target, for at most SALA_SWIM_MAX frames; within SALA_REACH it breathes (the
// sector marked first); whoever touches it takes SALA_TOUCH_K of its damage.
const float SALA_REACH = 2.5f, SALA_DIVE_D = 6.0f, SALA_SWIM_K = 1.4f, SALA_KNOCK = 3.0f, SALA_TOUCH_K = 0.4f;
const int SALA_SWIM_MAX = 480, SALA_REST_T = 30, SALA_CD = 90, SALA_SHORE_EVERY = 30;
// The flame of a breath finds whoever has their feet lower than this above the ground of the monster.
const float FLAME_TOP = 1.0f;
// Acid spitter: it keeps ACID_KEEP_MIN to ACID_KEEP_MAX metres from its target (backing off from a hero nearer
// than ACID_NEAR); within ACID_RANGE it aims ACID_AIM_T frames (the bulb swells), then a drop of acid in an arc
// (ACID_T seconds in the air on the Earth) on a circle of ACID_R where the hero is; still ACID_SPIT_T frames.
const float ACID_NEAR = 4.0f, ACID_KEEP_MIN = 6.0f, ACID_KEEP_MAX = 9.0f, ACID_RANGE = 11.0f, ACID_R = 1.0f, ACID_T = 1.0f;
const int ACID_AIM_T = 30, ACID_SPIT_T = 24, ACID_CD = 150;
// Gnat: it flies GNAT_HOVER high with a zig-zag and stings by touching; where it falls a little cloud of sulfur.
const float GNAT_HOVER = 1.0f, GNAT_KNOCK = 2.0f, GNAT_CLOUD_R = 0.9f;
const int GNAT_CLOUD_T = 72;
// Turtle: within TURTLE_RANGE of its target it plants itself, its volcano smokes TURTLE_SMOKE_T frames, then three
// bubbles of lava in an arc (MAGMA_T seconds in the air on the Earth, circles of MAGMA_R); still TURTLE_ERUPT_T.
const float TURTLE_RANGE = 10.0f, MAGMA_R = 1.0f, MAGMA_T = 1.1f;
const int TURTLE_ERUPT_T = 60, TURTLE_CD = 200, TURTLE_BUBBLES = 3;
// Mini-bosses. The fire salamander: the wide breath within FIRE_REACH; the dive (EM_DIVE_UNDER) at a hero DIVE_MIN to
// DIVE_MAX metres away, every DIVE_EVERY frames; whoever is in its circle when it comes out takes DIVE_K of its
// damage and is thrown up DIVE_UP metres. The acid flower: three drops FAN_A apart. The mountain turtle: five
// bubbles; at 2/3 and at 1/3 SHELL_T frames in its shell, then the roll along a lane up to ROLL_LANE metres long.
const float FIRE_REACH = 4.0f, DIVE_MIN = 4.0f, DIVE_MAX = 12.0f, DIVE_K = 1.0f, DIVE_UP = 1.4f;
const int DIVE_EVERY = 360;
const float FAN_A = 0.6f;
const int BIG_BUBBLES = 5, SHELL_T = 120, ROLL_WIND = 48;
const float ROLL_LANE = 11.0f, ROLL_V = 8.0f;
const int EL_SWARM_CAP = 8;
const float TOSS_SPEED = 1.3f;       // whoever is thrown up is carried this fast (m/s) away from the blow

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }

// Thrown up and not yet able to get out of the way (player_launch; back on the ground less than 20 frames ago).
bool thrown(const Player& p) { return p.tramp_t != 0; }

// The sector of radius r and half span `half` towards yaw from c: whoever stands in it, even partly (not who is
// jumping over it, nor who was thrown up and could not get out of it) and is not yet in *hit, takes dmg, once
// (a flame lasts a few frames).
void flame_sector(Game& g, Vec3 c, float r, float half, float yaw, float dmg, float knock, uint8_t* hit) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((*hit >> j) & 1u) || p.pos.y > c.y + FLAME_TOP || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > r + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / dl) continue;
    *hit |= (uint8_t)(1u << j);
    hurt_player(g, j, dmg, c, knock);
  }
}

// The flames of a breath along its sector (the drawing of the fire is in the view: these are the sparks).
void flame_puffs(Game& g, Vec3 c, float r, float half, float yaw, int t) {
  if ((t & 1) != 0) return;
  for (int s = 0; s < 3; ++s) {
    const float a = yaw + half * 0.8f * (float)(s - 1), d = r * (0.35f + 0.2f * (float)((t / 2 + s) % 4));
    const Vec3 dir = dir_yaw(a);
    puff(g, c + dir * d + v3(0, 0.5f, 0), PK_FLAME, (s & 1) ? PC_FIRE : PC_MAGMA, dir * 2.0f + v3(0, 1.0f, 0), 0.5f + 0.1f * r, 16);
  }
}

// Hero j thrown up h metres by a blow at c: carried a little away from c, towards firm ground (never into a hole,
// onto the lava or against a wall; if every way out has one, straight up).
void toss(Game& g, int j, Vec3 c, float h) {
  const Player& p = g.pl[j];
  const float far = TOSS_SPEED * 2.0f * sqrtf(2.0f * h / grav(g));
  const float dx = p.pos.x - c.x, dz = p.pos.z - c.z;
  const float yaw = dx * dx + dz * dz > 0.0025f ? yaw_of(dx, dz) : p.yaw + D_PI;
  static const float TURN[5] = { 0.0f, 0.7f, -0.7f, 1.4f, -1.4f };
  for (const float a : TURN) {
    const Vec3 d = dir_yaw(yaw + a);
    bool ok = true;
    for (float s = 0.3f; s < far + 0.29f && ok; s += 0.3f) {
      const float u = fminf(s, far), x = p.pos.x + d.x * u, z = p.pos.z + d.z * u;
      ok = level_body_ok(&g.L, x, z, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_HOT) && !level_pit_near(&g.L, x, z, PL_R + 0.25f);
    }
    if (ok) {
      player_launch(g, j, h, d.x * TOSS_SPEED, d.z * TOSS_SPEED);
      return;
    }
  }
  player_launch(g, j, h, 0.0f, 0.0f);
}

// Whoever has their feet on the ground within the circle (c, r) when the blow comes: dmg, pushed away from c,
// thrown up `up` metres (0: not). Not who came down into it from a throw (they could not leave it).
void ground_blow(Game& g, Vec3 c, float r, float dmg, float knock, float up) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || !p.grounded || p.pos.y > c.y + 0.3f || thrown(p) || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    if (hurt_player(g, j, dmg, c, knock) && up > 0.0f) toss(g, j, c, up);
  }
}

// Does a drop thrown from monster m (as acid_spitter throws it) land at t, its arc passing over everything on the way
// (a wall, a tree, a rock under the arc would stop it)? The arc flown frame by frame as the shot flies (combat.cpp).
bool drop_clear(const Game& g, const Monster& m, Vec3 t) {
  const float T = lob_time(g, ACID_T), gr = grav(g);
  Vec3 p = m.pos + v3(0, monster_h(m) * 0.9f, 0);
  const float ty = level_ground(&g.L, t.x, t.z, 9.0f, 0.0f);
  Vec3 vel = v3((t.x - p.x) / T, (ty - p.y + 0.5f * gr * T * T) / T, (t.z - p.z) / T);
  for (int f = 0; f < (int)(T * 60.0f) + 30; ++f) {
    vel.y -= gr * DT;
    p = p + vel * DT;
    int cx, cz;
    if (!level_cell(&g.L, p.x, p.z, &cx, &cz)) return false;
    if (p.y > fmaxf(0.0f, level_solid_top(&g.L, cx, cz))) continue;
    return dist2d(p, t) < 0.5f;                  // where it comes down
  }
  return false;
}

// Splashes of lava around p (a monster that dives into the lava or comes out of it).
void splash(Game& g, Vec3 p, int n, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * 0.3f, 0.1f, d_sin(a) * 0.3f), (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_MAGMA,
         v3(d_cos(a) * 1.5f, 1.6f, d_sin(a) * 1.5f), size, 24);
  }
}

// The heroes in play within `range` of p, nearest first (at most MAX_PLAYERS): how many.
int heroes_near(const Game& g, Vec3 p, float range, int* who) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && dist2d(g.pl[j].pos, p) <= range) who[n++] = j;
  for (int a = 1; a < n; ++a)
    for (int b = a; b > 0 && dist2d(g.pl[who[b]].pos, p) < dist2d(g.pl[who[b - 1]].pos, p); --b) {
      const int t = who[b];
      who[b] = who[b - 1];
      who[b - 1] = t;
    }
  return n;
}

// Where the k-th of n bubbles of an eruption lands: on the heroes in range in turn (nearest first); the ones left
// over on a ring of 2 m around the first of them. False if nobody is in range.
bool bubble_spot(const Game& g, Vec3 from, float range, int k, int n, Vec3* out) {
  int who[MAX_PLAYERS];
  const int nh = heroes_near(g, from, range, who);
  if (nh == 0) return false;
  if (k < nh) {
    *out = g.pl[who[k]].pos;
    return true;
  }
  const Vec3 c = g.pl[who[0]].pos;
  const float a = D_TWO_PI * (float)(k - nh) / (float)(n - nh > 0 ? n - nh : 1) + 0.4f;
  *out = v3(c.x + d_cos(a) * 2.0f, 0.0f, c.z + d_sin(a) * 2.0f);
  return true;
}

// A bubble of lava from the volcano of a turtle (top: the height of the crater) to `to`, with its circle; nothing
// outside the zone.
void magma_at(Game& g, const Monster& m, Vec3 to, float top) {
  if (level_zone_at(&g.L, to.x, to.z) != g.zone) return;
  lob(g, SK_MAGMA, -1, m.pos + v3(0, top, 0), to, MAGMA_T, m.dmg, MAGMA_R, MAGMA_R);
}

// The zig-zag flight of the gnats after their target: whoever they touch is stung and pushed aside.
void gnat_step(Game& g, Monster& m, int k, float hover, float knock) {
  pick_target(g, m, k);
  m.fly += (hover + 0.15f * d_sin((float)g.tick * 0.23f + (float)k) - m.fly) * 0.2f;
  float dvx = 0.0f, dvz = 0.0f;
  steer(g, m, goal_of(g, m), m.speed * slow_of(m), &dvx, &dvz);
  const float z = 0.8f * d_sin((float)g.tick * 0.19f + (float)k * 1.7f);
  const float l = sqrtf(dvx * dvx + dvz * dvz);
  if (l > 1e-3f) {
    const float px = -dvz / l, pz = dvx / l;       // across the way it goes
    dvx += px * z * m.speed;
    dvz += pz * z * m.speed;
  }
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    hurt_player(g, j, m.dmg, m.pos, knock);
    ev_sound(g, SND_GNAT_BUZZ, m.pos);
    m.cd = 50;
    break;
  }
}

// The breath of a salamander (the small one and the fire salamander): `wind` frames with the sector marked in
// front of it, towards yaw.
void breath_begin(Game& g, Monster& m, float yaw, float r, float half, int wind, int flame) {
  m.el_yaw = yaw;
  m.hitmask = 0;
  Marker* mk = marker_new(g, MK_SWEEP, v3(m.pos.x, m.pos.y, m.pos.z), r, wind + flame + 4);
  if (mk) {
    mk->yaw = yaw;
    mk->len = half;
    mk->fire_at = wind;
    mk->dmg = m.dmg;                              // (the flame burns until the mark fades)
  }
  ev_sound(g, SND_SALA_BREATH, m.pos);
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

// Placeholder: it runs after its target over the ground, the lava and the acid alike; on the lava, with its target
// far, it dives (Monster::under: nothing reaches it) and swims to the shore nearest to its target, faster, then
// comes out. Within 2.5 m it stops, its throat swells with the sector of its breath marked in front of it (0.5 s),
// then the flame: whoever is in it is hit once.
void salamander(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case SALA_SWIM: {
      const Vec3 goal = goal_of(g, m);
      if (m.state_t % SALA_SHORE_EVERY == 0) {       // the shore of its lake nearest to its target, now and then
        Vec3 sh;
        if (lava_shore(g, goal, &sh, &m.pos)) { m.cdx = sh.x; m.cdz = sh.z; }
      }
      ++m.state_t;
      const Vec3 to = v3(m.cdx, 0.0f, m.cdz);
      swim(g, m, to, m.speed * SALA_SWIM_K * slow);
      if (((g.tick + (unsigned)k) % 6u) == 0u) puff(g, m.pos + v3(0, 0.15f, 0), PK_FLAME, PC_MAGMA, v3(0, 0.8f, 0), 0.5f, 14);
      if (((g.tick + (unsigned)k) % 50u) == 0u) ev_sound(g, SND_LAVA_BUBBLE, m.pos);
      const bool there = dist2d(to, m.pos) < 0.3f || dist2d(goal, m.pos) < SALA_REACH;
      if (!there && m.state_t < SALA_SWIM_MAX && lava_under(g, m.pos)) return;
      m.under = 0;                                   // out, next to its target
      m.state = SALA_RUN;
      m.cd = m.cd > 20 ? m.cd : 20;
      splash(g, m.pos, 8, 0.7f);
      ev_sound(g, SND_SALA_DIVE, m.pos);
      m.sq_v += 3.0f;
      return;
    }
    case SALA_PUFF:
      brace(m);
      face_yaw(m, m.el_yaw, 10.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = SALA_BREATH;
      m.windup = m.state_t = SALA_FLAME_T;
      m.sq_v -= 2.0f;
      return;
    case SALA_BREATH:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      flame_sector(g, m.pos, SALA_BREATH_R, SALA_BREATH_HALF, m.el_yaw, m.dmg, SALA_KNOCK, &m.hitmask);
      flame_puffs(g, m.pos, SALA_BREATH_R, SALA_BREATH_HALF, m.el_yaw, m.state_t);
      if (--m.state_t > 0) return;
      m.state = SALA_REST;
      m.windup = m.state_t = SALA_REST_T;
      return;
    case SALA_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = SALA_RUN;
      m.cd = (int)((float)SALA_CD / shoot_scale(g));
      return;
    default: {
      m.state = SALA_RUN;
      m.under = 0;
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      // On the lava with its target far: under it, towards the shore near its target.
      if (m.target >= 0 && d > SALA_DIVE_D && lava_under(g, m.pos)) {
        Vec3 sh, w;
        if (lava_shore(g, to, &sh, &m.pos) && dist2d(sh, to) < d - 2.0f && swim_way(g, m.pos, sh, &w) == WAY_GO) {
          m.under = 1;
          m.state = SALA_SWIM;
          m.state_t = 0;
          m.cdx = sh.x;
          m.cdz = sh.z;
          m.repath = 0;
          m.vx = m.vz = 0.0f;
          splash(g, m.pos, 6, 0.6f);
          ev_sound(g, SND_SALA_DIVE, m.pos);
          return;
        }
      }
      float dvx = 0.0f, dvz = 0.0f;
      if (d > r + PL_R) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      touch_damage(g, m, m.dmg * SALA_TOUCH_K, 3.0f, 48);
      if (m.target < 0 || m.cd > 0 || d > SALA_REACH) return;
      breath_begin(g, m, yaw_of(to.x - m.pos.x, to.z - m.pos.z), SALA_BREATH_R, SALA_BREATH_HALF, SALA_PUFF_T, SALA_FLAME_T);
      m.state = SALA_PUFF;
      m.windup = m.state_t = SALA_PUFF_T;
      return;
    }
  }
}

// Placeholder: slow on its roots, it keeps 6-9 m from its target (backing off from a hero nearer than 4 m); within
// 11 m the bulb swells (0.5 s), then it spits a drop of acid in an arc on the hero, with its circle: whoever is in
// it when it lands is hurt, and a pool of acid stays there for 5 seconds.
void acid_spitter(Game& g, Monster& m, int k) {
  const float slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case ACID_AIM:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 4.0f);
      if (--m.state_t > 0) return;
      if (m.target >= 0) {
        lob(g, SK_ACID, -1, m.pos + v3(0, monster_h(m) * 0.9f, 0), g.pl[m.target].pos, ACID_T, m.dmg, ACID_R, ACID_R);
        ev_sound(g, SND_ACID_SPIT, m.pos);
        m.sq_v -= 3.0f;
      }
      m.state = ACID_SPIT;
      m.windup = m.state_t = ACID_SPIT_T;
      return;
    case ACID_SPIT:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = ACID_KEEP;
      m.cd = (int)((float)ACID_CD / shoot_scale(g));
      return;
    default: {
      m.state = ACID_KEEP;
      const Vec3 t = goal_of(g, m);
      const float dx = m.pos.x - t.x, dz = m.pos.z - t.z, d = sqrtf(dx * dx + dz * dz);
      const bool clear = m.target >= 0 && drop_clear(g, m, t);
      float dvx = 0.0f, dvz = 0.0f;
      if (m.target >= 0 && d > 1e-3f && d < ACID_NEAR) {
        // Back off from a hero too near: towards the point at the middle of its distances, on its side.
        const float keep = 0.5f * (ACID_KEEP_MIN + ACID_KEEP_MAX);
        steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), m.speed * slow, &dvx, &dvz);
      } else if (m.target < 0 || d > ACID_KEEP_MAX || !clear) {
        steer(g, m, t, m.speed * slow, &dvx, &dvz);   // nearer (or where its target was seen last; or round what is in the way)
      }
      move(g, m, dvx, dvz, 0.15f, m.target < 0 || d >= ACID_NEAR);
      if (m.target >= 0 && d < ACID_NEAR) face_to(m, t, 3.0f);
      touch_damage(g, m, m.dmg * 0.5f, 3.0f, 60);
      if (m.target < 0 || m.cd > 0 || d > ACID_RANGE || !clear) return;
      m.state = ACID_AIM;
      m.windup = m.state_t = ACID_AIM_T;
      return;
    }
  }
}

// Placeholder: the swarm of sulfur gnats, flying in zig-zag over the lava, the acid and the low walls; whoever
// they touch is stung.
void gnat(Game& g, Monster& m, int k) {
  m.state = GNAT_FLY;
  gnat_step(g, m, k, GNAT_HOVER, GNAT_KNOCK);
  if (((g.tick + (unsigned)k) % 120u) == 0u && (k % 4) == 0) ev_sound(g, SND_GNAT_BUZZ, m.pos);
}

// Where a gnat falls: its little cloud of sulfur (it puffs up before it burns: pools_at).
void gnat_defeated(Game& g, const Monster& m) {
  if (!pool_new(g, v3(m.pos.x, 0.0f, m.pos.z), GNAT_CLOUD_R, GNAT_CLOUD_T, POOL_SULFUR)) return;
  for (int s = 0; s < 4; ++s) {
    const float a = D_TWO_PI * (float)s / 4.0f + 0.3f;
    puff(g, v3(m.pos.x, 0.4f, m.pos.z), PK_PUFF, PC_SULFUR, v3(d_cos(a) * 0.8f, 0.6f, d_sin(a) * 0.8f), 0.9f, 40);
  }
  ev_sound(g, SND_SULFUR_PUFF, m.pos);
}

// Placeholder: very slow after its target, whoever touches it is hurt. Within 10 m it plants itself, its volcano
// smokes (0.8 s), then three bubbles of lava in an arc at the heroes in range, each with its circle; where they
// land a pool of lava for 3 seconds.
void turtle(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case TURTLE_SMOKE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 7) == 0) puff(g, m.pos + v3(0, monster_h(m) + 0.2f, 0), PK_PUFF, PC_ASH, v3(0, 1.4f, 0), 0.9f, 30);
      if (--m.state_t > 0) return;
      for (int b = 0; b < TURTLE_BUBBLES; ++b) {
        Vec3 to;
        if (bubble_spot(g, m.pos, TURTLE_RANGE + 2.0f, b, TURTLE_BUBBLES, &to)) magma_at(g, m, to, monster_h(m) + 0.2f);
      }
      ev_sound(g, SND_TURTLE_ERUPT, m.pos);
      m.sq_v -= 3.0f;
      m.state = TURTLE_ERUPT;
      m.windup = m.state_t = TURTLE_ERUPT_T;
      return;
    case TURTLE_ERUPT:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = TURTLE_WALK;
      m.cd = (int)((float)TURTLE_CD / shoot_scale(g));
      return;
    default: {
      m.state = TURTLE_WALK;
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      float dvx = 0.0f, dvz = 0.0f;
      if (d > r + PL_R + 0.1f) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.15f, true);
      touch_damage(g, m, m.dmg, 5.0f, 60);
      if (m.target < 0 || m.cd > 0 || d > TURTLE_RANGE) return;
      m.state = TURTLE_SMOKE;
      m.windup = m.state_t = TURTLE_SMOKE_T;
      return;
    }
  }
}

float turtle_hurt(const Game& g, const Monster& m, float dmg) { return m.state == TURTLE_SHELL ? 0.0f : dmg; }

// --- mini-bosses ---------------------------------------------------------------------------------------

// Placeholder: on foot after its target; within 4 m the wide breath (a sector 5 m long marked 0.75 s, then the
// flame); every six seconds or so, at a hero 4 to 12 m away, it dives under the ground with the circle of 2 m marked
// under the hero, and comes out there after a second: whoever is still in the circle is hit and thrown up. At half
// health, once, three salamanders.
void fire_salamander(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_SALAMANDRA, 3, false);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_WIDE_BREATH) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    ++m.el_t;
    if (m.el_t <= FIRE_BREATH_WIND) {
      m.state = SALA_PUFF;
      face_yaw(m, m.el_yaw, 8.0f);
      return;
    }
    if (m.el_t == FIRE_BREATH_WIND + 1) m.sq_v -= 2.5f;
    if (m.el_t <= FIRE_BREATH_WIND + FIRE_BREATH_FLAME) {
      m.state = SALA_BREATH;
      flame_sector(g, m.pos, FIRE_BREATH_R, FIRE_BREATH_HALF, m.el_yaw, m.dmg, SALA_KNOCK + 2.0f, &m.hitmask);
      flame_puffs(g, m.pos, FIRE_BREATH_R, FIRE_BREATH_HALF, m.el_yaw, m.el_t);
      return;
    }
    m.state = SALA_REST;
    if (m.el_t < FIRE_BREATH_WIND + FIRE_BREATH_FLAME + SALA_REST_T) return;
    m.el_act = EM_NONE;
    m.state = SALA_RUN;
    m.cd = (int)(80.0f / shoot_scale(g));
    return;
  }
  if (m.el_act == EM_DIVE_UNDER) {
    ++m.el_t;
    const float f = clampf((float)m.el_t / (float)DIVE_T, 0.0f, 1.0f);
    m.pos.x = m.way.x + (m.cdx - m.way.x) * f;
    m.pos.z = m.way.z + (m.cdz - m.way.z) * f;
    m.vx = m.vz = 0.0f;
    if ((m.el_t % 5) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_ASH, v3(0, 0.7f, 0), 0.8f, 18);
    if (m.el_t < DIVE_T) return;
    m.under = 0;                                  // out, in the middle of its circle
    m.state = SALA_RUN;
    const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
    ground_blow(g, c, DIVE_R, m.dmg * DIVE_K, 6.0f, DIVE_UP);
    splash(g, c, 12, 1.1f);
    add_shake(g, 0.25f);
    ev_sound(g, SND_SALA_DIVE, c);
    m.sq_v += 4.0f;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)DIVE_EVERY / shoot_scale(g));
    m.cd = 50;
    elite_part(g, m);                             // where it came out: its part again
    return;
  }
  m.state = SALA_RUN;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  touch_damage(g, m, m.dmg * SALA_TOUCH_K, 4.0f, 48);
  if (m.target < 0 || m.cd > 0) return;
  // The dive, under a hero far enough, where it fits, with a straight way under the ground.
  if (m.el_cd <= 0 && d >= DIVE_MIN && d <= DIVE_MAX && fits(g, to.x, to.z, r) && line_ok(g, m.pos, to, r * 0.5f)) {
    m.el_act = EM_DIVE_UNDER;
    m.el_t = 0;
    m.under = 1;
    m.state = SALA_SWIM;
    m.way = m.pos;
    m.cdx = to.x;
    m.cdz = to.z;
    marker_new(g, MK_LOB, v3(to.x, 0.0f, to.z), DIVE_R, DIVE_T);
    splash(g, m.pos, 8, 0.9f);
    ev_sound(g, SND_SALA_DIVE, m.pos);
    return;
  }
  if (d > FIRE_REACH) return;
  breath_begin(g, m, yaw_of(to.x - m.pos.x, to.z - m.pos.z), FIRE_BREATH_R, FIRE_BREATH_HALF, FIRE_BREATH_WIND, FIRE_BREATH_FLAME);
  m.el_act = EM_WIDE_BREATH;
  m.el_t = 0;
  m.state = SALA_PUFF;
}

// Placeholder: on its roots, slow, keeping its distance like the spitters; three drops of acid in a fan towards
// its target (each with its circle, then its pool). At 2/3 and at 1/3 of its health four gnats around it.
void acid_flower(Game& g, Monster& m, int k) {
  const float slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 4) elite_call(g, m, MO_MOSCERINO, 4 * (third - m.calls), true);
    m.calls = (uint8_t)third;
  }
  if (m.el_act == EM_ACID_FAN) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    ++m.el_t;
    if (m.el_t < ACID_AIM_T + 6) {
      m.state = ACID_AIM;
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 4.0f);
      return;
    }
    if (m.el_t == ACID_AIM_T + 6) {
      const Vec3 t = m.target >= 0 ? g.pl[m.target].pos : m.last_seen;
      const float d = fmaxf(2.0f, dist2d(t, m.pos)), yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
      for (int w = -1; w <= 1; ++w) {
        const Vec3 to = m.pos + dir_yaw(yaw + FAN_A * (float)w) * d;
        if (level_zone_at(&g.L, to.x, to.z) == g.zone)
          lob(g, SK_ACID, -1, m.pos + v3(0, monster_h(m) * 0.9f, 0), to, ACID_T, m.dmg, ACID_R, ACID_R);
      }
      ev_sound(g, SND_ACID_SPIT, m.pos);
      m.sq_v -= 4.0f;
    }
    m.state = ACID_SPIT;
    if (m.el_t < ACID_AIM_T + 6 + ACID_SPIT_T) return;
    m.el_act = EM_NONE;
    m.state = ACID_KEEP;
    m.cd = (int)(110.0f / shoot_scale(g));
    return;
  }
  m.state = ACID_KEEP;
  const Vec3 t = goal_of(g, m);
  const float dx = m.pos.x - t.x, dz = m.pos.z - t.z, d = sqrtf(dx * dx + dz * dz);
  const bool clear = m.target >= 0 && drop_clear(g, m, t);
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d > 1e-3f && d < ACID_NEAR) {
    const float keep = 0.5f * (ACID_KEEP_MIN + ACID_KEEP_MAX);
    elite_steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), m.speed * slow, &dvx, &dvz);
  } else if (d > 1e-3f && (m.target < 0 || d > ACID_KEEP_MAX || !clear)) {
    elite_steer(g, m, t, m.speed * slow, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.15f, m.target < 0 || d >= ACID_NEAR);
  if (m.target >= 0 && d < ACID_NEAR) face_to(m, t, 3.0f);
  touch_damage(g, m, m.dmg * 0.5f, 4.0f, 60);
  if (m.target < 0 || m.cd > 0 || d > ACID_RANGE + 2.0f || !clear) return;
  m.el_act = EM_ACID_FAN;
  m.el_t = 0;
  m.state = ACID_AIM;
}

// Placeholder: very slow after its target; every few seconds the eruption of five bubbles (the volcano smokes
// first). At 2/3 and at 1/3 of its health it closes in its shell (2 s, nothing hurts it), then rolls along a lane
// marked towards its target, knocking down whoever stays in it; and it calls two acid spitters.
void mountain_turtle(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls && m.el_act == EM_NONE) {
    elite_call(g, m, MO_SPUTACIDO, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
    m.el_act = EM_SHELL_ROLL;
    m.el_t = 0;
    m.state = TURTLE_SHELL;
    m.windup = m.state_t = SHELL_T;
    ev_sound(g, SND_SHELL_ROLL, m.pos);
  }
  if (m.el_act == EM_SHELL_ROLL) {
    brace(m);
    if (m.state == TURTLE_SHELL) {
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      // Out of the shell: the lane of the roll towards its target (if there is room for one), marked first.
      const Vec3 t = m.target >= 0 ? g.pl[m.target].pos : m.last_seen;
      const float yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, ROLL_LANE, false, &wall);
      if (free < 2.0f) {
        m.el_act = EM_NONE;
        m.state = TURTLE_WALK;
        m.cd = 40;
        return;
      }
      lane_begin(g, m, yaw, free, ROLL_V, ROLL_WIND, wall);
      m.state = TURTLE_ROLL;
      m.el_t = 0;
      m.windup = m.state_t = ROLL_WIND;
      return;
    }
    if (m.state_t > 0) {                          // the lane filling, the shell turning on the spot
      --m.state_t;
      face_yaw(m, m.el_yaw, 6.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t == 0) ev_sound(g, SND_SHELL_ROLL, m.pos);
      return;
    }
    m.yaw = m.el_yaw;
    if ((g.tick & 3u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_ASH, v3(-d_sin(m.yaw), 0.5f, -d_cos(m.yaw)), 0.9f, 16);
    if (!lane_run(g, m, ROLL_V * slow, m.dmg, 1.2f)) return;
    m.el_act = EM_NONE;
    m.state = TURTLE_WALK;
    m.cd = (int)(90.0f / shoot_scale(g));
    elite_part(g, m);
    return;
  }
  if (m.el_act == EM_BIG_ERUPT) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    ++m.el_t;
    if (m.el_t < TURTLE_SMOKE_T) {
      m.state = TURTLE_SMOKE;
      m.state_t = TURTLE_SMOKE_T - m.el_t;
      if ((m.el_t % 6) == 0) puff(g, m.pos + v3(0, monster_h(m) + 0.2f, 0), PK_PUFF, PC_ASH, v3(0, 1.6f, 0), 1.3f, 34);
      return;
    }
    if (m.el_t == TURTLE_SMOKE_T) {
      for (int b = 0; b < BIG_BUBBLES; ++b) {
        Vec3 to;
        if (bubble_spot(g, m.pos, TURTLE_RANGE + 4.0f, b, BIG_BUBBLES, &to)) magma_at(g, m, to, monster_h(m) + 0.2f);
      }
      ev_sound(g, SND_TURTLE_ERUPT, m.pos);
      add_shake(g, 0.15f);
      m.sq_v -= 3.0f;
    }
    m.state = TURTLE_ERUPT;
    if (m.el_t < TURTLE_SMOKE_T + TURTLE_ERUPT_T) return;
    m.el_act = EM_NONE;
    m.state = TURTLE_WALK;
    m.cd = (int)(170.0f / shoot_scale(g));
    return;
  }
  m.state = TURTLE_WALK;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg, 6.0f, 60);
  if (m.target < 0 || m.cd > 0 || d > TURTLE_RANGE + 4.0f) return;
  m.el_act = EM_BIG_ERUPT;
  m.el_t = 0;
  m.state = TURTLE_SMOKE;
  m.windup = m.state_t = TURTLE_SMOKE_T;
}

}  // namespace venere

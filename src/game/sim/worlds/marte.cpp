// Mars (0.8): its monsters (dune spiders, sand spitters, dust devils, mad rovers) and their mini-bosses
// (great dust devil, giant spider, armoured rover). Their rows are in MONS (worlds/registry.cpp), the
// states they share with their drawings in worlds/marte.h; what they share with the monsters of the other
// planets is in monsters.cpp (namespace mon, monsters_int.h). The design is in docs/PIANO.md (Marte).
//
// Every blow of theirs is marked on the ground before it comes, and each one asks something different of
// the heroes. In a storm's wind (storm.cpp) whoever makes a marked move holds its ground (brace): the blow
// comes where its mark is.
//  - dune spider (the runner): fast, it comes in zig-zag (hard to hit; never towards a wall, a rock or a
//    ravine); at 3 m it stops with its front legs up and the short lane of its leap marked: step out of it,
//    or jump it. Where it lands, a cobweb (a white circle of 1.2 m for 6 s: whoever walks in it goes at half
//    speed); never more than WEB_CAP fresh ones on the map: with more spiders the oldest fade away.
//  - sand spitter (the shooter): under the sand nothing reaches it (Monster::under, the mound that moves);
//    it comes out 6-7 m from a hero, with its lane free, marks the lane in front of it for 0.6 s and shoots
//    a jet of sand 7 m long that hurts and pushes back about 3 m (never into a ravine, nor so near one that
//    a storm's wind blowing that way would carry the hero in before they can react: there it pushes less):
//    step out of the lane (or jump it). Then it stays out 2 s, when it can be hit, and dives again.
//    The jets at one hero come one at a time, as the spiders' leaps.
//  - dust devil (the swarm): a little whirl that flies over the ravines and the low walls, round its target,
//    and when its pause is over darts in to touch it: 5, and pushed aside the way it spins. In a storm's wind
//    it goes faster.
//  - mad rover (the big one): slow; from afar it marks a long lane and charges along it, running over
//    whoever stays in it; if the lane ends against a wall it crashes and stays stunned 2 s, taking 50% more
//    (rover_hurt). Near its target its drill turns in front of it: the sector is marked first.
// The mini-bosses are their giant, crowned versions with one move more, and they call their reinforcements
// as those of the Earth and of the Moon do:
//  - great dust devil: the devils' whirling (in a storm's wind faster too, but never as fast as a hero runs);
//    its tornado (EM_PULL): the circle of 4 m marked while it swells, then it pulls towards its middle
//    whoever is in it (pull_players: running out, one gets away; it stops short of a ravine, even when the
//    devil hovers over one), with the stones whirling round it that hit whoever they touch. Four devils every
//    ten seconds.
//  - giant spider: the spiders' leap, longer; its great leap (EM_GREAT_LEAP) onto a marked circle, also at a
//    hero in a nook too narrow for it, three cobwebs in a fan where it lands. Three spiders at half health.
//  - armoured rover: two charges in a row (EM_TWO_CHARGES), each lane marked; near its target the drill all
//    round it (EM_DRILL_RING, the circle at its wheels marked), also at a hero in a nook. Two sand spitters
//    at 2/3 and at 1/3 of its health.
//
// Phases that a drawing follows keep their length in Monster::windup and count down in Monster::state_t
// (marte.h). Other fields Mars's monsters use:
//  - spiders: strafe, strafe_t the side of the zig-zag and the frames to the turn; the giant spider's
//    state_t, walking, the frames near its target without touching it, its cdx, cdz and way the circle and
//    the start of the great leap;
//  - sand spitters: state_t, under the sand, the frames since it went under; strafe which way it goes round its
//    target; el_yaw, el_len the lane of the jet;
//  - devils: strafe which way they circle; los, los_t whether they see their target straight (every 6 frames);
//    the great dust devil's hitmask the heroes its stones have hit in this pull;
//  - rovers: el_yaw the lane or the drill; the armoured rover's el_t the charges done (EM_TWO_CHARGES) or the
//    frames of its drill (EM_DRILL_RING), state_t walking the frames near its target without touching it.
#include "game/sim/worlds/marte.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace marte {

using namespace mon;

namespace {

// --- what Mars's monsters share -------------------------------------------------------------------------

// A blow on the ground (a landing, the drill all round) finds whoever has their feet at most this high:
// jumping, it passes below. The drills turn a little higher, at the knees.
const float GROUND_TOP = 0.3f, DRILL_TOP = 0.6f;
// Cobwebs: radius and life of a spider's; at most WEB_CAP fresh ones on the map (the oldest fades away in its
// last WEB_FADE frames, as the drawing shrinks it).
const float WEB_R = 1.2f;
const int WEB_FRAMES = 360, WEB_CAP = 6, WEB_FADE = 60;
const int EL_SWARM_CAP = 8;          // the great dust devil's swarm: only with fewer monsters than this around

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }

// Red dust in a ring around p, thrown outwards at `spread` m/s.
void dust(Game& g, Vec3 p, int n, float size, float spread) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    const float c = d_cos(a), s = d_sin(a);
    puff(g, p + v3(c * 0.3f, 0.1f, s * 0.3f), PK_PUFF, PC_MARS_DUST, v3(c * spread, 1.0f, s * spread), size, 26);
  }
}

// A cobweb of radius r at c, on the ground of the zone (never over a ravine or outside the zone). One laid
// on a fresh one renews that one; with WEB_CAP fresh ones on the map already, the oldest starts fading.
void web_lay(Game& g, Vec3 c, float r) {
  if (level_zone_at(&g.L, c.x, c.z) != g.zone || level_hole_at(&g.L, c.x, c.z)) return;
  int fresh = 0, oldest = -1;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& w = g.mk[i];
    if (!w.alive || w.kind != MK_WEB || w.life - w.t <= WEB_FADE) continue;
    if (dist2d(w.pos, c) < 0.5f * (w.r + r)) {            // on top of a fresh one: that one, whole again
      w.life = w.t + WEB_FRAMES;
      w.r = fmaxf(w.r, r);
      return;
    }
    fresh++;
    if (oldest < 0 || w.t > g.mk[oldest].t) oldest = i;
  }
  if (fresh >= WEB_CAP && oldest >= 0) g.mk[oldest].life = g.mk[oldest].t + WEB_FADE;
  web_new(g, c, r, WEB_FRAMES);
}

// Whoever has their feet on the ground (at most `top` high) within the circle (c, r) when the blow comes:
// dmg, pushed away from c by knock. How many it hurt.
int ground_blow(Game& g, Vec3 c, float r, float top, float dmg, float knock) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > c.y + top || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    n += hurt_player(g, j, dmg, c, knock) ? 1 : 0;
  }
  return n;
}

// The sector of radius r and half span `half` towards yaw from c: whoever stands in it, even partly (not who
// is jumping over it), takes dmg. The rover's drill, marked first with MK_SWEEP.
void sector_blow(Game& g, Vec3 c, float r, float half, float yaw, float dmg, float knock) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > c.y + DRILL_TOP) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > r + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / dl) continue;
    hurt_player(g, j, dmg, c, knock);
  }
}

// Near its target for a while without being able to touch it (Monster::state_t counts the frames, walking):
// a hero in a nook too narrow for a mini-boss on foot. Checked twice a second.
bool stuck(Game& g, Monster& m, float d) {
  m.state_t = m.target >= 0 && d < 3.0f && d > monster_r(m) + PL_R + 0.12f ? m.state_t + 1 : 0;   // (0.12: touch_damage's reach)
  return m.state_t >= 90 && m.state_t % 30 == 0;
}

// --- dune spider and giant spider -------------------------------------------------------------------------

// A spider's leap: from reach_min to reach metres from its target it rears up for `rear` frames with its
// lane marked (through the target and `past` beyond it, as far as it is free), then it leaps along it at
// leap_v m/s (whoever is in it with their feet lower than `top` is hit); where it lands a cobweb of web_r,
// `land` frames still, then `cd` frames before the next leap (shorter at every round). Walking, whoever
// touches it takes touch_k of its damage.
struct SpiderKind {
  float reach_min, reach, past, leap_v, top, web_r, touch_k;
  int rear, land, cd;
};
const SpiderKind SPIDER_K = { 1.0f, 3.0f, 1.0f, 9.0f, 0.9f, WEB_R, 0.4f, 30, 30, 100 };
const SpiderKind GIANT_K = { 2.0f, 4.5f, 1.6f, 10.0f, 1.2f, 1.5f, 0.5f, 36, 36, 80 };
// The zig-zag: every ZIG_T frames to the other side, ZIG_A radians off the way it wants to go, looking ZIG_LOOK
// metres ahead on that side for walls, rocks and ravines; straight within ZIG_NEAR of its target.
const int ZIG_T = 22;
const float ZIG_A = 0.62f, ZIG_LOOK = 1.2f, ZIG_NEAR = 1.6f;
// The giant spider's great leap (EM_GREAT_LEAP): at a hero GREAT_MIN to GREAT_MAX m away, every GREAT_EVERY
// frames (or at once at a hero in a nook): crouched GREAT_MARK frames with the circle of GREAT_R marked where
// it comes down (on the hero, or as near as it fits), GREAT_AIR frames in the air; whoever is in the circle
// when it lands takes GREAT_K of its damage; then three cobwebs in a fan, FAN_D ahead, FAN_A apart.
const float GREAT_MIN = 5.0f, GREAT_MAX = 10.0f, GREAT_R = 1.6f, GREAT_K = 1.0f, GREAT_KNOCK = 7.0f, FAN_D = 2.4f, FAN_A = 0.6f;
const int GREAT_MARK = 60, GREAT_AIR = 30, GREAT_EVERY = 300;

// The zig-zag of a runner: the way it wants to go (dvx, dvz) turned by ZIG_A towards the side it is zigging
// to (Monster::strafe, which changes every ZIG_T frames: Monster::strafe_t). Never towards a wall, a rock or
// a ravine: if the stretch ahead on that side is not free it changes side at once (both closed: straight).
void zig(Game& g, Monster& m, float* dvx, float* dvz) {
  const float l = sqrtf(*dvx * *dvx + *dvz * *dvz);
  if (l < 1e-3f) return;
  if (--m.strafe_t <= 0) {
    m.strafe = m.strafe >= 0.0f ? -1.0f : 1.0f;
    m.strafe_t = ZIG_T;
  }
  const float c = d_cos(ZIG_A), s = d_sin(ZIG_A), r = monster_r(m);
  for (int t = 0; t < 2; ++t) {
    const float a = m.strafe >= 0.0f ? s : -s;
    const float x = *dvx * c + *dvz * a, z = *dvz * c - *dvx * a;
    const Vec3 to = v3(m.pos.x + x / l * ZIG_LOOK, 0.0f, m.pos.z + z / l * ZIG_LOOK);
    if (walk_clear(g, m.pos, to, r, false) && !level_pit_near(&g.L, to.x, to.z, r + 0.15f)) {
      *dvx = x;
      *dvz = z;
      return;
    }
    m.strafe = -m.strafe;
    m.strafe_t = ZIG_T;
  }
}

// Is another spider (or the giant one) rearing up or leaping at hero j already? Then a spider waits: the
// leaps at one hero come one at a time, each one with its lane to get out of.
bool leap_at(const Game& g, const Monster& m, int j) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o == &m || !o.alive || o.type != MO_RAGNO || o.target != j) continue;
    if (o.state == SPIDER_REAR || o.state == SPIDER_LEAP || (o.elite && o.el_act == EM_GREAT_LEAP)) return true;
  }
  return false;
}

// The leap at its target, if it is near enough (sk.reach_min to sk.reach, d: its distance) with nothing in
// the way: reared up with the lane marked. A spider does not leap at a hero another one is leaping at.
bool try_leap(Game& g, Monster& m, const SpiderKind& sk, float d) {
  if (m.target < 0 || m.cd > 0 || d > sk.reach || d < sk.reach_min) return false;
  if (!m.elite && leap_at(g, m, m.target)) return false;
  const Vec3 t = g.pl[m.target].pos;
  const float yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z), r = monster_r(m);
  bool wall;
  const float free = lane_free(g, m.pos, yaw, r, d + sk.past, false, &wall);
  if (free < d - (r + PL_R)) return false;                // something in the way
  lane_begin(g, m, yaw, free, sk.leap_v, sk.rear, wall);
  m.state = SPIDER_REAR;
  m.windup = m.state_t = sk.rear;
  m.vx = m.vz = 0.0f;
  ev_sound(g, SND_SPIDER_HISS, m.pos);
  return true;
}

// One step of a spider's leap, while there is one (false: it is running).
bool leap_step(Game& g, Monster& m, const SpiderKind& sk) {
  switch (m.state) {
    case SPIDER_REAR:                                     // front legs up, the lane filling
      brace(m);
      face_yaw(m, m.el_yaw, 12.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return true;
      m.state = SPIDER_LEAP;
      m.yaw = m.el_yaw;
      ev_sound(g, SND_SPIDER_LEAP, m.pos);
      m.sq_v += 2.5f;
      return true;
    case SPIDER_LEAP:
      brace(m);
      if (!lane_run(g, m, sk.leap_v * slow_of(m), m.dmg, sk.top)) return true;
      m.state = SPIDER_LAND;
      m.windup = m.state_t = sk.land;
      web_lay(g, m.pos, sk.web_r);
      ev_sound(g, SND_WEB, m.pos);
      dust(g, m.pos, m.elite ? 9 : 5, m.elite ? 1.0f : 0.6f, 1.4f);
      m.sq_v -= 3.0f;
      return true;
    case SPIDER_LAND:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return true;
      m.state = SPIDER_RUN;
      m.windup = 0;
      m.cd = (int)((float)sk.cd / shoot_scale(g));
      return true;
    default:
      return false;
  }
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

// The giant spider's great leap: crouched with the circle marked, then in the air from where it was
// (Monster::way) to the circle (cdx, cdz) in a straight line where it fits; down, the blow and the fan of
// cobwebs. True while it lasts.
bool great_leap_step(Game& g, Monster& m) {
  brace(m);
  ++m.el_t;
  if (m.el_t <= GREAT_MARK) {                             // crouched, the circle filling
    face_to(m, v3(m.cdx, 0.0f, m.cdz), 6.0f);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.el_t == GREAT_MARK) {
      ev_sound(g, SND_SPIDER_LEAP, m.pos);
      m.yaw = yaw_of(m.cdx - m.pos.x, m.cdz - m.pos.z);
      dust(g, m.pos, 8, 1.0f, 2.0f);
    }
    return true;
  }
  const float f = (float)(m.el_t - GREAT_MARK) / (float)GREAT_AIR;
  m.pos.x = m.way.x + (m.cdx - m.way.x) * f;
  m.pos.z = m.way.z + (m.cdz - m.way.z) * f;
  if (m.el_t < GREAT_MARK + GREAT_AIR) return true;
  const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
  ground_blow(g, c, GREAT_R, GROUND_TOP, m.dmg * GREAT_K, GREAT_KNOCK);
  for (int w = -1; w <= 1; ++w) web_lay(g, c + dir_yaw(m.yaw + FAN_A * (float)w) * FAN_D, WEB_R);   // three cobwebs in a fan, ahead
  ev_sound(g, SND_WEB, c);
  dust(g, c, 12, 1.3f, 2.6f);
  add_shake(g, 0.2f);
  m.sq_v -= 4.0f;
  m.el_act = EM_NONE;
  m.state = SPIDER_RUN;
  m.state_t = 0;
  m.cd = (int)(90.0f / shoot_scale(g));
  m.el_cd = (int)((float)GREAT_EVERY / shoot_scale(g));
  return false;
}

// --- sand spitter ------------------------------------------------------------------------------------------

// Under the sand it goes to a spot SAND_FAR from its target on its own side (SAND_UNDER_K times faster than
// it walks); it comes out at SAND_OUT_MIN to SAND_OUT_MAX from its target with the jet's lane free to it
// (after at least SAND_UNDER_MIN frames under; after SAND_UNDER_MAX wherever it is, if its target is in
// range). The jet: SAND_LEN long as far as the first wall or rock (it passes over low walls and ravines),
// 2 SAND_HALF wide, marked SAND_AIM_T frames; it pushes whoever it hits back along the lane (about 3 m).
// Out SAND_OUT_T frames, SAND_DIVE_T to dive; SAND_CD before it comes out again.
// Its push never carries anybody into a ravine: it stops SAND_EDGE short of its edge. With a storm's wind
// blowing the way it pushes, it leaves room for what the wind adds while the push lasts and for SAND_REACT
// seconds more, the time to turn and walk back against it.
const float SAND_FAR = 6.5f, SAND_OUT_MIN = 6.0f, SAND_OUT_MAX = 7.2f, SAND_UNDER_K = 1.25f;
const float SAND_LEN = 7.0f, SAND_HALF = 0.6f, SAND_KNOCK = 62.0f, SAND_EDGE = 0.5f, SAND_REACT = 0.5f;
const int SAND_AIM_T = 36, SAND_OUT_T = 120, SAND_DIVE_T = 24, SAND_UNDER_MIN = 40, SAND_UNDER_MAX = 480, SAND_CD = 120;

// The jet's lane from p to t: how long it is free (flying: over low walls and ravines), up to SAND_LEN.
float jet_free(Game& g, Vec3 p, Vec3 t, float* yaw) {
  *yaw = yaw_of(t.x - p.x, t.z - p.z);
  bool wall;
  return lane_free(g, p, *yaw, 0.3f, SAND_LEN, true, &wall);
}

// Is another sand spitter aiming at hero j, or still out of the sand after its jet at j (until it has dived
// back)? Then this one waits under the sand: the jets at one hero come one at a time, with a breath between
// them (the one that shot can be hit back meanwhile); a hero alone among four of them is not under a
// jet every second.
bool jet_at(const Game& g, const Monster& m, int j) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o == &m || !o.alive || o.type != MO_SPUTASABBIA || o.target != j) continue;
    if (o.state == SAND_AIM || o.state == SAND_JET || o.state == SAND_DIVE) return true;
  }
  return false;
}

// How far a push of `knock` m/s carries a hero who stands still (player.cpp: the push fades by 0.82 a frame
// until it is under 0.01, and nobody moves more than 0.22 m in a frame), with a storm's wind carrying them
// `wind` m/s the same way: the wind adds to the push while it lasts, and goes on SAND_REACT seconds after it.
float push_reach(float knock, float wind) {
  float k = knock, s = 0.0f;
  for (int f = 0; f < 120 && k >= 0.01f; ++f) {
    s += fminf(0.22f, (k + wind) * DT);
    k *= 0.82f;
  }
  return s + wind * SAND_REACT;
}

// The wind of a storm along the lane d: how fast it carries a hero the way the jet pushes (0 in the calm, or
// blowing across or the other way). Also while it is announced (its direction is known: it may start while
// the hero is still near the edge), and also for a hero in the lee (the push may carry them out of it).
float wind_along(const Game& g, Vec3 d) {
  if (g.storm == STORM_NONE) return 0.0f;
  const Vec3 w = storm_dir(g);
  return fmaxf(0.0f, (w.x * d.x + w.z * d.z) * STORM_PUSH);
}

// The push of the jet from `from` along yaw for whoever is in its lane now (as lane_blow finds them): about
// 3 m back (SAND_KNOCK), less if that would carry one of them into a ravine behind them (as the Moon's moles
// never throw anybody into a crevasse), counting the wind of a storm (wind_along); none if the wind alone
// would carry them there before they could react.
float jet_knock(Game& g, Vec3 from, float yaw, float len) {
  const Vec3 d = dir_yaw(yaw);
  const float wind = wind_along(g, d), far = push_reach(SAND_KNOCK, wind);
  float safe = far;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > from.y + 0.4f) continue;
    const float vx = p.pos.x - from.x, vz = p.pos.z - from.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    if (along < -PL_R || along > len + PL_R || fabsf(across) > SAND_HALF + PL_R) continue;
    for (float s = 0.1f; s <= far + SAND_EDGE; s += 0.1f)
      if (level_pit_at(&g.L, p.pos.x + d.x * s, p.pos.z + d.z * s)) {
        safe = fminf(safe, s - SAND_EDGE);
        break;
      }
  }
  if (safe >= far) return SAND_KNOCK;
  if (safe <= 0.05f || push_reach(0.0f, wind) >= safe) return 0.0f;
  float k = SAND_KNOCK;
  while (k > 1.0f && push_reach(k, wind) > safe) k *= 0.9f;
  return k;
}

// Its spot under the sand: SAND_FAR from its target t, `round` steps of SAND_ROUND radians round from yaw a (its
// own side) the way it goes round (Monster::strafe). Near the ring (d, its distance from t, at most
// SAND_ROUND_NEAR) the first spot from there on that it can reach straight (as steer sees it: pressed against
// a rock it is still free to leave it): with a wall, a rock or a ravine in its way it would stay against it, too
// near to come out, or never get round to where its jet is free. None that way: it goes round the other way.
const float SAND_ROUND = 0.5f, SAND_ROUND_NEAR = 8.7f;
Vec3 sand_spot(Game& g, Monster& m, Vec3 t, float a, int round, float d) {
  const float s = m.strafe >= 0.0f ? SAND_ROUND : -SAND_ROUND;
  if (d > SAND_ROUND_NEAR) return t + dir_yaw(a + s * (float)round) * SAND_FAR;
  for (int k = round; k < round + 4; ++k) {
    const Vec3 p = t + dir_yaw(a + s * (float)k) * SAND_FAR;
    if (walk_clear(g, m.pos, p, monster_r(m) * 0.9f, false)) return p;
  }
  m.strafe = -m.strafe;
  return t + dir_yaw(a) * SAND_FAR;
}

// Out of the sand: turned to its target, the lane of the jet marked.
void sand_out(Game& g, Monster& m, float yaw, float len) {
  m.under = 0;
  m.vx = m.vz = 0.0f;
  m.el_yaw = m.yaw = yaw;
  m.el_len = len;
  Marker* mk = marker_new(g, MK_LANE, v3(m.pos.x, 0.0f, m.pos.z), SAND_HALF, SAND_AIM_T + 20);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = SAND_AIM_T;
  }
  m.state = SAND_AIM;
  m.windup = m.state_t = SAND_AIM_T;
  m.reveal = SAND_AIM_T + SAND_OUT_T;
  dust(g, m.pos, 8, 0.9f, 1.6f);
  ev_sound(g, SND_SAND_DIG, m.pos);
  m.sq_v += 3.0f;
}

// --- dust devil and great dust devil ---------------------------------------------------------------------

// A devil flies DEVIL_HOVER high (the middle of its whirl). Within DEVIL_NEAR of its target, seen straight,
// it circles round it at its orbit (DEVIL_TURN of its speed round the circle) while its pause runs (after a
// touch: DEVIL_CD frames), then it darts in (DEVIL_IN of its speed inwards) to touch: it hurts and pushes
// aside by DEVIL_KNOCK the way it spins. In a storm's wind it goes DEVIL_STORM_K times faster; the great dust
// devil at most GREAT_STORM_V, slower than any hero runs (4.7 to 5 m/s): running away from its pull one
// always gets away (with the whole DEVIL_STORM_K it went at 5.9).
const float DEVIL_HOVER = 1.0f, DEVIL_ORBIT = 2.0f, DEVIL_NEAR = 4.5f, DEVIL_TURN = 0.8f, DEVIL_IN = 0.75f, DEVIL_STORM_K = 1.5f;
const float GREAT_STORM_V = 4.5f;
const float DEVIL_KNOCK = 4.0f;
const int DEVIL_CD = 70;
// The great dust devil: its orbit, its push; its tornado (EM_PULL, the times and the stones in marte.h) at a
// target within PULL_FROM, every PULL_EVERY frames: the circle of PULL_R, the pull at PULL_V m/s (slower than
// any hero runs, also at half speed in a cobweb: 2.35 to 2.5 m/s); a stone hits STONE_K of its damage, once a
// pull, pushing out of the circle.
const float GREAT_ORBIT = 2.7f, GREAT_DEVIL_KNOCK = 5.0f;
const float PULL_FROM = 5.5f, PULL_R = 4.0f, PULL_V = 2.2f, STONE_K = 1.6f, STONE_KNOCK = 6.0f;
const int PULL_EVERY = 330;

// A flyer feels its way ahead for its size: if where it wants to go (dvx, dvz) it would bump into something
// tall (the paths of the monsters are made for the walkers, and the great dust devil is wide), it turns to
// the first free side, 45 degrees at a time (first the way it circles: Monster::strafe), instead of staying
// against the corner.
void feel_way(Game& g, const Monster& m, float* dvx, float* dvz) {
  const float l = sqrtf(*dvx * *dvx + *dvz * *dvz), r = monster_r(m), look = r + 0.3f, s = m.strafe >= 0.0f ? 1.0f : -1.0f;
  if (l < 0.1f) return;
  for (int t = 0; t < 7; ++t) {
    const float a = 0.785f * (float)((t + 1) / 2) * ((t & 1) ? s : -s), c = d_cos(a), sn = d_sin(a);
    const float x = *dvx * c + *dvz * sn, z = *dvz * c - *dvx * sn;
    const float px = m.pos.x + x / l * look, pz = m.pos.z + z / l * look;
    if (level_zone_at(&g.L, px, pz) == g.zone && level_body_ok(&g.L, px, pz, 0.0f, r, PL_STEP, BODY_FLY)) {
      *dvx = x;
      *dvz = z;
      return;
    }
  }
}

// One step of a devil (or of the great dust devil, hover and orbit its own) after its target.
void whirl_step(Game& g, Monster& m, int k, float hover, float orbit, float knock) {
  m.state = DEVIL_SPIN;
  m.fly += (hover + 0.12f * d_sin((float)g.tick * 0.2f + (float)k) - m.fly) * 0.2f;
  float spd = m.speed * slow_of(m);
  if (storm_on(g)) spd = m.elite ? fmaxf(spd, fminf(spd * DEVIL_STORM_K, GREAT_STORM_V)) : spd * DEVIL_STORM_K;
  const Vec3 t = goal_of(g, m);
  const float ex = m.pos.x - t.x, ez = m.pos.z - t.z, d = sqrtf(ex * ex + ez * ez);
  if (--m.los_t <= 0) {                                   // straight to it, over what is low?
    m.los_t = 6;
    m.los = walk_clear(g, m.pos, t, monster_r(m), true);
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d < DEVIL_NEAR && d > 0.05f && m.los) {
    // Round its target (strafe: which way), nearer or farther to its orbit; darting in when the pause is over.
    const float ux = ex / d, uz = ez / d, s = m.strafe >= 0.0f ? 1.0f : -1.0f;
    const float want = m.cd > 0 ? orbit : 0.0f;
    const float out = clampf((want - d) * 1.5f, -DEVIL_IN, DEVIL_IN);
    dvx = (ux * out - uz * s * DEVIL_TURN) * spd;
    dvz = (uz * out + ux * s * DEVIL_TURN) * spd;
    const float l = sqrtf(dvx * dvx + dvz * dvz);
    if (l > spd) {
      dvx *= spd / l;
      dvz *= spd / l;
    }
  } else {
    // After it from afar (along the monsters' paths), weaving a little.
    steer(g, m, t, spd, &dvx, &dvz);
    const float w = 0.6f * d_sin((float)g.tick * 0.17f + (float)k * 1.3f), l = sqrtf(dvx * dvx + dvz * dvz);
    if (l > 1e-3f) {
      const float px = -dvz / l, pz = dvx / l;
      dvx += px * w * spd;
      dvz += pz * w * spd;
    }
  }
  feel_way(g, m, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j)) continue;
    const float dx = p.pos.x - m.pos.x, dz = p.pos.z - m.pos.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    // Pushed aside, the way it spins (strafe).
    const float s = m.strafe >= 0.0f ? 1.0f : -1.0f;
    const Vec3 side = dl > 0.05f ? v3(-dz / dl * s, 0.0f, dx / dl * s) : v3(1.0f, 0.0f, 0.0f);
    hurt_player(g, j, m.dmg, p.pos - side, knock);
    ev_sound(g, SND_DEVIL_WHIRL, m.pos);
    m.cd = DEVIL_CD;
    m.sq_v += 2.0f;
    break;
  }
}

// --- mad rover and armoured rover --------------------------------------------------------------------------

// The charge: at a target ROVER_MIN to ROVER_MAX m away with the lane free to it, the lane marked
// ROVER_WIND frames (as far as it is free, up to ROVER_LANE m: through the target), then along it at ROVER_V;
// at its end, against a wall: stunned ROVER_STUN_T frames, taking ROVER_STUN_K times the damage.
const float ROVER_LANE = 11.0f, ROVER_V = 8.0f, ROVER_STUN_K = 1.5f, ROVER_MIN = 4.0f, ROVER_MAX = 10.0f;
const int ROVER_WIND = 48, ROVER_STUN_T = 120, ROVER_CD = 120;
// The drill: within DRILL_D of its target, the sector of radius DRILL_R and half span DRILL_HALF in front of
// it marked DRILL_WIND frames, then it bites (DRILL_K of its damage); it goes on turning DRILL_SPIN frames
// (marte.h).
const float DRILL_D = 2.4f, DRILL_R = 2.3f, DRILL_HALF = 0.75f, DRILL_K = 0.8f, DRILL_KNOCK = 7.0f;
const int DRILL_CD = 80;
// The armoured rover: its charges hit ARMOR_CHARGE_K of its damage (two in a row); the first one marked
// TWO_WIND1 frames, the second one as long; at the end of the two, against a wall stunned ARMOR_STUN_T frames,
// otherwise ARMOR_CD before the next (with a shorter one, on the real North Pole an automatic player alone
// went down under its charges and the jets of the four sand spitters it calls). Its drill all round
// (EM_DRILL_RING, the circle DRILL_RING_R in marte.h): marked RING_WIND frames, then it bites (RING_K of its
// damage, pushing out of the circle) and turns RING_SPIN frames more (marte.h); RING_CD before the next.
const float ARMOR_CHARGE_K = 0.75f;
const int TWO_WIND1 = 48, TWO_WIND2 = 48, ARMOR_STUN_T = 90, ARMOR_CD = 210;
const float RING_K = 0.8f, RING_KNOCK = 8.0f;
const int RING_CD = 150;

// At the end of a charge: is there an obstacle (or a ravine) right in front of it, along its lane?
bool against_wall(Game& g, const Monster& m) {
  const Vec3 d = dir_yaw(m.el_yaw);
  return !fits(g, m.pos.x + d.x * 0.35f, m.pos.z + d.z * 0.35f, monster_r(m));
}

// The lane of a charge towards t, if it is free far enough: marked for `wind` frames. False if not.
bool charge_begin(Game& g, Monster& m, Vec3 t, int wind) {
  const float r = monster_r(m), d = dist2d(t, m.pos);
  const float yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
  bool wall;
  const float free = lane_free(g, m.pos, yaw, r, ROVER_LANE, false, &wall);
  if (free < d - (r + PL_R + 0.3f) || free < 2.0f) return false;
  lane_begin(g, m, yaw, free, ROVER_V, wind, wall);
  m.state = ROVER_AIM;
  m.windup = m.state_t = wind;
  m.vx = m.vz = 0.0f;
  ev_sound(g, SND_ROVER_ENGINE, m.pos);
  return true;
}

// Marking its lane, the engine roaring: true while it lasts (then the charge).
bool aim_step(Game& g, Monster& m) {
  brace(m);
  face_yaw(m, m.el_yaw, 6.0f);
  move(g, m, 0.0f, 0.0f, 0.3f, false);
  if ((m.state_t & 15) == 0) ev_sound(g, SND_ROVER_ENGINE, m.pos);
  if (--m.state_t > 0) return true;
  m.state = ROVER_CHARGE;
  m.yaw = m.el_yaw;
  return false;
}

// Along its lane, hitting whoever it finds with dmg: true when the charge is over (*crashed: against a wall).
bool charge_step(Game& g, Monster& m, float dmg, float top, bool* crashed) {
  brace(m);
  if ((g.tick & 3u) == 0u)
    puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_MARS_DUST, v3(-d_sin(m.yaw), 0.5f, -d_cos(m.yaw)), m.elite ? 1.4f : 0.8f, 16);
  *crashed = false;
  if (!lane_run(g, m, ROVER_V * slow_of(m), dmg, top)) return false;
  if (against_wall(g, m)) {
    *crashed = true;
    ev_sound(g, SND_ROVER_CRASH, m.pos);
    add_shake(g, m.elite ? 0.22f : 0.15f);
    burst(g, m.pos + dir_yaw(m.el_yaw) * monster_r(m) + v3(0, 0.6f, 0), 8, PC_RUST, 3.0f);
  }
  return true;
}

// The sound of a drill that turns (SND_DRILL): asked for when it starts and then every DRILL_SOUND frames while
// it turns (`turned`: frames since it started); it dies away by itself a little after the last time.
const int DRILL_SOUND = 15;
void drill_sound(Game& g, const Monster& m, int turned) {
  if (turned % DRILL_SOUND == 0) ev_sound(g, SND_DRILL, m.pos);
}

// The drill in front of it: the sector marked, towards its target.
void drill_begin(Game& g, Monster& m, Vec3 t) {
  m.state = ROVER_DRILL;
  m.el_yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
  m.windup = m.state_t = DRILL_WIND + DRILL_SPIN;
  m.vx = m.vz = 0.0f;
  Marker* s = marker_new(g, MK_SWEEP, v3(m.pos.x, 0.0f, m.pos.z), DRILL_R, DRILL_WIND + 8);
  if (s) {
    s->yaw = m.el_yaw;
    s->len = DRILL_HALF;
    s->fire_at = DRILL_WIND;
  }
  drill_sound(g, m, 0);
}

// One step of the drill: it turns while the sector fills, bites, turns a while more. True while it lasts.
bool drill_step(Game& g, Monster& m) {
  brace(m);
  face_yaw(m, m.el_yaw, 8.0f);
  move(g, m, 0.0f, 0.0f, 0.3f, false);
  if (--m.state_t == DRILL_SPIN) {
    sector_blow(g, v3(m.pos.x, 0.0f, m.pos.z), DRILL_R, DRILL_HALF, m.el_yaw, m.dmg * DRILL_K, DRILL_KNOCK);
    burst(g, m.pos + dir_yaw(m.el_yaw) * 1.0f + v3(0, 0.45f, 0), 8, PC_STONE, 3.5f);
    add_shake(g, 0.06f);
    m.sq_v -= 2.0f;
  }
  if (m.state_t > 0) drill_sound(g, m, m.windup - m.state_t);
  return m.state_t > 0;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

void spider(Game& g, Monster& m, int k) {
  if (m.state != SPIDER_REAR && m.state != SPIDER_LEAP) pick_target(g, m, k);   // (in its leap it keeps the hero it leaps at)
  if (leap_step(g, m, SPIDER_K)) return;
  m.state = SPIDER_RUN;                                   // (and state 0: just out of the ground, forced)
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R) {
    steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
    if (d > ZIG_NEAR) zig(g, m, &dvx, &dvz);
  }
  move(g, m, dvx, dvz, 0.25f, true);
  touch_damage(g, m, m.dmg * SPIDER_K.touch_k, 3.0f, 48);
  try_leap(g, m, SPIDER_K, d);
}

void sand_spitter(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  switch (m.state) {
    case SAND_UNDER: {
      const Vec3 t = goal_of(g, m);
      const float ex = m.pos.x - t.x, ez = m.pos.z - t.z, d = sqrtf(ex * ex + ez * ez);
      float yaw = 0.0f, free = 0.0f;
      const bool in_range = m.target >= 0 && d >= SAND_OUT_MIN && d <= SAND_OUT_MAX;
      if (in_range) free = jet_free(g, m.pos, t, &yaw);
      const bool clear = in_range && free >= d - 0.3f, wait = m.target >= 0 && jet_at(g, m, m.target);
      // Its spot: SAND_FAR from the target on its own side; in range but with something in the way, or while
      // another one has its turn, a little further round the target; round whatever is in its way under the
      // sand (sand_spot).
      Vec3 spot = t;
      if (d > 1e-3f) spot = sand_spot(g, m, t, yaw_of(ex, ez), in_range && (!clear || wait) ? 1 : 0, d);
      float dvx = 0.0f, dvz = 0.0f;
      steer(g, m, spot, m.speed * SAND_UNDER_K * slow_of(m), &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      if (((g.tick + (unsigned)k) % 5u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_MARS_DUST, v3(0, 0.7f, 0), 0.7f, 18);
      if (((g.tick + (unsigned)k) % 45u) == 0u) ev_sound(g, SND_SAND_DIG, m.pos);
      ++m.state_t;
      if (m.target < 0 || m.cd > 0 || m.state_t < SAND_UNDER_MIN || wait) return;
      if (clear) {
        sand_out(g, m, yaw, free);
      } else if (m.state_t >= SAND_UNDER_MAX && d <= SAND_LEN + 1.0f) {   // too long under: out where it is
        free = jet_free(g, m.pos, t, &yaw);
        sand_out(g, m, yaw, fmaxf(free, 1.0f));
      }
      return;
    }
    case SAND_AIM:                                        // out, the lane filling; held in the sand
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      lane_blow(g, m.pos, m.el_yaw, m.el_len, SAND_HALF, m.dmg, jet_knock(g, m.pos, m.el_yaw, m.el_len));
      for (int s = 1; s <= 6; ++s) {
        const Vec3 d = dir_yaw(m.el_yaw);
        puff(g, m.pos + d * (m.el_len * (float)s / 6.0f) + v3(0, 0.4f, 0), PK_PUFF, PC_MARS_DUST, d * 3.0f + v3(0, 0.6f, 0), 1.1f, 24);
      }
      ev_sound(g, SND_SAND_JET, m.pos);
      m.state = SAND_JET;
      m.windup = m.state_t = SAND_OUT_T;
      m.sq_v -= 2.0f;
      return;
    case SAND_JET:                                        // out of the sand a while: now it can be hit
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 3.0f);
      if (--m.state_t > 0) return;
      m.state = SAND_DIVE;
      m.windup = m.state_t = SAND_DIVE_T;
      ev_sound(g, SND_SAND_DIG, m.pos);
      return;
    case SAND_DIVE:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_MARS_DUST, v3(0, 1.2f, 0), 0.7f, 18);
      if (--m.state_t > 0) return;
      [[fallthrough]];                                    // under again
    default:                                              // (and state 0: just out of the ground, forced)
      m.under = 1;
      m.state = SAND_UNDER;
      m.state_t = 0;
      m.windup = 0;
      m.vx = m.vz = 0.0f;
      if (m.cd < SAND_CD) m.cd = (int)((float)SAND_CD / shoot_scale(g));
      dust(g, m.pos, 6, 0.8f, 1.4f);
      return;
  }
}

void devil(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  whirl_step(g, m, k, DEVIL_HOVER, DEVIL_ORBIT, DEVIL_KNOCK);
  if (((g.tick + (unsigned)k) % 90u) == 0u && (k % 3) == 0) ev_sound(g, SND_DEVIL_WHIRL, m.pos);
}

void rover(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  bool crashed;
  switch (m.state) {
    case ROVER_AIM:
      aim_step(g, m);
      return;
    case ROVER_CHARGE:
      if (!charge_step(g, m, m.dmg, 1.0f, &crashed)) return;
      if (crashed) {                                      // against a wall: stunned
        m.state = ROVER_STUN;
        m.windup = m.state_t = ROVER_STUN_T;
      } else {
        m.state = ROVER_DRIVE;
        m.cd = (int)((float)ROVER_CD / shoot_scale(g));
      }
      return;
    case ROVER_STUN:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = ROVER_DRIVE;
      m.cd = (int)(90.0f / shoot_scale(g));
      return;
    case ROVER_DRILL:
      if (drill_step(g, m)) return;
      m.state = ROVER_DRIVE;
      m.cd = (int)((float)DRILL_CD / shoot_scale(g));
      return;
    default:
      break;
  }
  // ROVER_DRIVE (and state 0): slowly after its target; whoever touches it is hurt.
  m.state = ROVER_DRIVE;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R + 0.1f) steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg * 0.5f, 5.0f, 60);
  if (((g.tick + (unsigned)k) % 50u) == 0u) ev_sound(g, SND_ROVER_ENGINE, m.pos);
  if (m.target < 0 || m.cd > 0) return;
  if (d <= DRILL_D) drill_begin(g, m, to);
  else if (d >= ROVER_MIN && d <= ROVER_MAX) charge_begin(g, m, to, ROVER_WIND);
}

float rover_hurt(const Game& g, const Monster& m, float dmg) { return m.state == ROVER_STUN ? dmg * ROVER_STUN_K : dmg; }

// --- mini-bosses ---------------------------------------------------------------------------------------

void dust_devil(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  if (--m.el_swarm <= 0) {
    m.el_swarm = ELITE_SWARM_EVERY;
    if (count_monsters(g) < EL_SWARM_CAP) elite_call(g, m, MO_DIAVOLETTO, 4, true);
  }
  const float hover = DEVIL_HOVER + 0.15f + ELITE_FLY;
  if (m.el_act == EM_PULL) {
    // The tornado: it stays where it is, swelling while its circle is marked; then it pulls and the stones
    // whirl round it.
    m.state = DEVIL_SPIN;
    m.fly += (hover - m.fly) * 0.2f;
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    m.yaw = d_wrap_pi(m.yaw + 9.0f * DT);
    const Vec3 c = v3(m.pos.x, 0.0f, m.pos.z);
    ++m.el_t;
    if ((m.el_t & 3) == 0) {
      const float a = (float)m.el_t * 0.4f;
      const float ca = d_cos(a), sa = d_sin(a);                 // dust running round and in
      const Vec3 at = c + v3(ca, 0.0f, sa) * (PULL_R * 0.85f) + v3(0, 0.2f, 0);
      puff(g, at, PK_PUFF, PC_MARS_DUST, v3(-sa * 3.0f - ca, 0.6f, ca * 3.0f - sa), 0.9f, 20);
    }
    if ((m.el_t % 40) == 1) ev_sound(g, SND_DEVIL_WHIRL, m.pos);
    if (m.el_t > PULL_WARN) {
      pull_players(g, c, PULL_R, PULL_V);
      for (int s = 0; s < DEVIL_STONES; ++s) {
        const Vec3 st = devil_stone(m.pos, m.el_t, s);
        for (int j = 0; j < MAX_PLAYERS; ++j) {
          const Player& p = g.pl[j];
          if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || p.pos.y > st.y + 0.6f || dist2d(p.pos, st) > DEVIL_STONE_HIT + PL_R) continue;
          m.hitmask |= (uint8_t)(1u << j);
          hurt_player(g, j, m.dmg * STONE_K, c, STONE_KNOCK);
          burst(g, st, 5, PC_STONE, 2.5f);
        }
      }
      touch_damage(g, m, m.dmg, GREAT_DEVIL_KNOCK, 45);
    }
    if (m.el_t >= PULL_WARN + PULL_T) {
      m.el_act = EM_NONE;
      m.el_cd = (int)((float)PULL_EVERY / shoot_scale(g));
      m.hitmask = 0;
    }
    return;
  }
  whirl_step(g, m, k, hover, GREAT_ORBIT, GREAT_DEVIL_KNOCK);
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_cd > 0 || m.target < 0 || dist2d(g.pl[m.target].pos, m.pos) > PULL_FROM) return;
  m.el_act = EM_PULL;                                     // its circle marked: get out of it
  m.el_t = 0;
  m.hitmask = 0;
  m.vx = m.vz = 0.0f;
  marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), PULL_R, PULL_WARN + PULL_T + 2);
  ev_sound(g, SND_DEVIL_WHIRL, m.pos);
  m.sq_v += 3.0f;
}

void giant_spider(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_RAGNO, 3, false);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_GREAT_LEAP) {
    great_leap_step(g, m);
    return;
  }
  if (leap_step(g, m, GIANT_K)) return;
  m.state = SPIDER_RUN;                                   // (and state 0: just arrived, forced)
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  touch_damage(g, m, m.dmg * GIANT_K.touch_k, 4.0f, 48);
  const bool nook = stuck(g, m, d);
  if (m.target < 0 || m.cd > 0) return;
  // The great leap: from afar when its time comes, or at once at a hero in a nook (as near as it fits).
  Vec3 spot;
  if (((d >= GREAT_MIN && d <= GREAT_MAX && m.el_cd == 0) || nook) && leap_spot(g, m.pos, to, r, &spot)) {
    m.el_act = EM_GREAT_LEAP;
    m.el_t = 0;
    m.state_t = 0;
    m.way = m.pos;
    m.cdx = spot.x;
    m.cdz = spot.z;
    m.vx = m.vz = 0.0f;
    marker_new(g, MK_LOB, spot, GREAT_R, GREAT_MARK + GREAT_AIR + 2);   // (still on the ground in the frame it lands)
    ev_sound(g, SND_SPIDER_HISS, m.pos);
    return;
  }
  try_leap(g, m, GIANT_K, d);
}

void armored_rover(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    elite_call(g, m, MO_SPUTASABBIA, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
  }
  if (m.el_cd > 0) m.el_cd--;
  bool crashed;
  if (m.el_act == EM_TWO_CHARGES) {
    if (m.state == ROVER_AIM) {
      aim_step(g, m);
      return;
    }
    if (!charge_step(g, m, m.dmg * ARMOR_CHARGE_K, 1.2f, &crashed)) return;
    // The second charge, towards where its target is now, if there is room for it.
    if (++m.el_t < 2 && m.target >= 0 && in_play(g, m.target) && charge_begin(g, m, g.pl[m.target].pos, TWO_WIND2)) return;
    m.el_act = EM_NONE;
    if (crashed) {
      m.state = ROVER_STUN;
      m.windup = m.state_t = ARMOR_STUN_T;
    } else {
      m.state = ROVER_DRIVE;
      m.cd = (int)((float)ARMOR_CD / shoot_scale(g));
    }
    return;
  }
  if (m.el_act == EM_DRILL_RING) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (++m.el_t == RING_WIND) {
      const Vec3 c = v3(m.pos.x, 0.0f, m.pos.z);
      ground_blow(g, c, DRILL_RING_R, DRILL_TOP, m.dmg * RING_K, RING_KNOCK);
      for (int s = 0; s < 6; ++s) burst(g, c + dir_yaw(D_TWO_PI * (float)s / 6.0f) * (r + 0.4f) + v3(0, 0.4f, 0), 3, PC_STONE, 3.0f);
      add_shake(g, 0.15f);
      m.sq_v -= 2.0f;
    }
    if (m.el_t < RING_WIND + RING_SPIN) {
      drill_sound(g, m, m.el_t);
      return;
    }
    m.el_act = EM_NONE;
    m.state = ROVER_DRIVE;
    m.cd = (int)(60.0f / shoot_scale(g));
    m.el_cd = (int)((float)RING_CD / shoot_scale(g));
    return;
  }
  if (m.state == ROVER_STUN) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.state = ROVER_DRIVE;
    m.cd = (int)((float)ARMOR_CD / shoot_scale(g));
    return;
  }
  m.state = ROVER_DRIVE;                                  // (and state 0: just arrived, forced)
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg * 0.5f, 6.0f, 60);             // (as the ancient golem's)
  if (((g.tick + (unsigned)k) % 50u) == 0u) ev_sound(g, SND_ROVER_ENGINE, m.pos);
  const bool nook = stuck(g, m, d);
  if (m.target < 0 || m.cd > 0) return;
  // Near (or at a hero in a nook within its reach): the drill all round, its circle marked.
  if ((d <= DRILL_RING_R && m.el_cd == 0) || (nook && d <= DRILL_RING_R + PL_R * 0.5f - 0.05f)) {
    m.el_act = EM_DRILL_RING;
    m.el_t = 0;
    m.state_t = 0;
    m.vx = m.vz = 0.0f;
    marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), DRILL_RING_R, RING_WIND + 2);
    drill_sound(g, m, 0);
    return;
  }
  if (d >= ROVER_MIN - 0.5f && d <= ROVER_MAX && charge_begin(g, m, to, TWO_WIND1)) {
    m.el_act = EM_TWO_CHARGES;
    m.el_t = 0;
  }
}

}  // namespace marte

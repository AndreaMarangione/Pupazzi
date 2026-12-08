// Venus (0.9): its monsters (lava salamanders, acid spitters, sulfur gnats, volcano turtles) and their mini-bosses
// (fire salamander, acid flower, mountain turtle). Their rows are in MONS (worlds/registry.cpp), the states they
// share with their drawings in worlds/venere.h; what they share with the monsters of the other planets is in
// monsters.cpp (namespace mon, monsters_int.h: swimming in the lava is mon::swim), the ground that burns and the
// pools in lava.cpp and combat.cpp. The design is in docs/PIANO.md (Venere).
//
// Every blow of theirs is marked on the ground before it comes, and each one asks something different of the heroes.
// Whoever has been thrown up (the fire salamander coming up under them) has no control until they land: until they
// have been back on the ground for a moment (thrown(), a third of a second) no flame or blow on the ground finds them,
// no drop or bubble is aimed at them and no gnat stings them, so that the next blow is always one they can see coming.
//  - lava salamander (the runner): fast; on the ground, the lava and the acid alike (it walks on them). On the lava,
//    with its target far, it dives and swims under it (Monster::under: only its crest shows, nothing reaches it),
//    faster, to the shore nearest to its target, and comes out next to it (a moment still, splashing). At 2.5 m it
//    stops, its throat swells with the sector of its breath marked in front of it (0.5 s), then a short flame (3 m):
//    step out of the sector (a flame does not pass walls). Whoever touches it is burnt a little.
//  - acid spitter (the shooter): a fleshy bulb that moves slowly on its roots, 6-9 m from its target (backing off
//    from whoever comes nearer than 4 m, drifting sideways in between), where its target can see it (behind a wall it
//    comes round: the heroes' shots fly straight, its drops do not); the bulb swells (0.5 s), then a drop of acid
//    in an arc onto the circle where the hero is (marked when it spits: 1 s): whoever is in it when it lands is hurt,
//    and a pool of acid stays there for 5 s. Keep moving. Never more than ACID_CAP fresh pools of acid on the map:
//    with many spitters the oldest dry up (as the cobwebs of Mars).
//  - sulfur gnats (the swarm): little yellow flies that come in swarms over the lava, the acid and the low walls,
//    fly round their target and dart in to sting it, one gnat at a time on a hero. Where one falls a little cloud of
//    sulfur puffs up (0.9 m, 1.2 s) that burns whoever is in it, in the air too, once it has puffed up: better to
//    shoot them from afar. Two clouds never overlap (from anywhere in one, a step out of it is out of all of them
//    before it burns), never more than CLOUD_CAP at once: a bomb that strikes ten down makes a few, not a blanket.
//  - volcano turtle (the big one): very slow, whoever touches it is hurt. Now and then it plants itself, the volcano
//    on its shell smokes (0.8 s), then it erupts three bubbles of lava one after another, each onto the circle where
//    a hero is when it flies (the heroes within 10 m in turn): keep moving until the last one has landed. Where they
//    land a pool of lava for 3 s.
// The mini-bosses are their giant, crowned versions with one move more, and they call their reinforcements as those
// of the Earth, the Moon and Mars do; each one has a move that reaches a hero in a nook too narrow for it:
//  - fire salamander: the wide and long breath (5 m, marked 0.75 s); its dive (EM_DIVE_UNDER): into the lava or under
//    the ground, and up again a second later under the hero who has hurt it most, the circle of 2 m marked there all
//    the while: whoever is still in it is hit and thrown up. Three salamanders at half health.
//  - acid flower: three drops in a fan; every third attack its rain (EM_ACID_RAIN): its mouth turned to the sky, seven
//    drops fall one by one round a hero, each on its circle marked as it starts falling (the first on the hero, the
//    others round where the hero is then, never in front of a hero who runs): keep moving. Four gnats at 2/3 and 1/3.
//  - mountain turtle: its eruption of five bubbles; at 2/3 and 1/3 of its health it closes in its shell (2 s, nothing
//    hurts it), then rolls along a lane marked towards its target, running over whoever stays in it. An acid
//    spitter at 2/3 and one at 1/3 (with two each, as the armoured rover of Mars calls, one automatic player alone
//    took 43-46 s to beat it: the spitters keep their distance and lay their pools while its bubbles do the same).
//
// Phases that a drawing follows keep their length in Monster::windup and count down in Monster::state_t (venere.h).
// Other fields the monsters of Venus use:
//  - salamanders: cdx, cdz the shore they swim to; state_t, under the lava, the frames since they dived;
//  - acid spitters: strafe the side they drift to; the acid flower's el_swarm its attacks since its last rain, el_t
//    the drops of its rain so far, state_t (keeping) the frames it could not spit at its target in range;
//  - gnats: strafe which way they fly round their target; los, los_t whether they see it straight (every 6 frames);
//    state_t, darting in, the frames since they began;
//  - turtles: the bubbles of an eruption fly at fixed frames of its phase (erupt_step); the mountain turtle's el_yaw
//    the lane of its roll, state_t (walking) the frames near its target without touching it;
//  - the fire salamander: who has hurt it most, as in a vote (el_swarm: who, -1 nobody; strafe: the lead of that one;
//    el_len its health at the step before); state_t (walking) the frames near its target without touching it; way and
//    (cdx, cdz) where its dive starts and where it comes up.
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace venere {

using namespace mon;

namespace {

// --- what the monsters of Venus share -----------------------------------------------------------------------

// The flame of a breath finds whoever has their feet lower than FLAME_TOP above the ground of the monster, and whom
// it sees from FLAME_EYE above it (a wall stops it; a low wall does not).
const float FLAME_TOP = 1.0f, FLAME_EYE = 0.6f;
// A blow on the ground (the fire salamander coming up) finds whoever has their feet at most this high: jumping, it
// passes below.
const float GROUND_TOP = 0.3f;
const float TOSS_SPEED = 1.3f;       // whoever is thrown up is carried this fast (m/s) away from the blow
// A drop or a bubble that would hit a wall, a tree or a rock on its way falls from the sky instead, from SKY_H
// metres straight above its circle, as long as its flight would have been (the same circle, the same warning).
const float SKY_H = 9.0f;
// Pools of acid: at most ACID_CAP fresh ones on the map, the drops in flight counted (as the cobwebs of Mars: the
// acid flower's rain fits in it alone); the oldest dries up in POOL_FADE frames to make room (as long as a pool takes
// to shrink away at its end: game_draw.cpp).
const int ACID_CAP = 7, POOL_FADE = 40;
// Clouds of sulfur: CLOUD_R wide for CLOUD_T frames (it burns after SULFUR_GROW, combat.cpp), never two nearer
// than CLOUD_APART (they never overlap), at most CLOUD_CAP at once.
const float CLOUD_R = 0.9f, CLOUD_APART = 1.85f;
const int CLOUD_T = 72, CLOUD_CAP = 4;
const int EL_SWARM_CAP = 8;          // the acid flower's gnats: only with fewer monsters than this (and its gnats) around

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }

// Thrown up and not yet able to get out of the way: in the air without control (Player::tramp_t > 0, player_launch)
// or back on the ground for less than 20 frames (tramp_t < 0, counting up to 0: the margin to step away).
bool thrown(const Player& p) { return p.tramp_t != 0; }
// A hero a blow can be aimed at: in play and not thrown up.
bool aimable(const Game& g, int j) { return in_play(g, j) && !thrown(g.pl[j]); }

// The sector of radius r and half span `half` towards yaw from c: whoever stands in it, even partly (not who is
// jumping over it, nor who was thrown up and could not get out of it, nor who is behind a wall) and is not yet in
// *hit, takes dmg, once (a flame lasts a few frames).
void flame_sector(Game& g, Vec3 c, float r, float half, float yaw, float dmg, float knock, uint8_t* hit) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((*hit >> j) & 1u) || p.pos.y > c.y + FLAME_TOP || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > r + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / dl) continue;
    if (dl > 0.6f && level_blocked(&g.L, v3(c.x, c.y + FLAME_EYE, c.z), player_chest(p))) continue;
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

// The breath of a salamander (the small one and the fire salamander): `wind` frames with the sector marked in front of
// it, towards yaw, then `flame` frames of fire (the mark stays until the fire is out: the bots keep out of it).
void breath_begin(Game& g, Monster& m, float yaw, float r, float half, int wind, int flame) {
  m.el_yaw = yaw;
  m.hitmask = 0;
  m.vx = m.vz = 0.0f;
  Marker* mk = marker_new(g, MK_SWEEP, v3(m.pos.x, m.pos.y, m.pos.z), r, wind + flame + 4);
  if (mk) {
    mk->yaw = yaw;
    mk->len = half;
    mk->fire_at = wind;
    mk->dmg = m.dmg;
  }
  // The sound swells for SALA_PUFF_T frames before its flame: a longer wind-up (the fire salamander) starts it later
  // (breath_step), so that the flame is heard when it is seen.
  if (wind <= SALA_PUFF_T) ev_sound(g, SND_SALA_BREATH, m.pos);
}

// Hero j thrown up h metres by a blow at c: carried a little away from c, towards firm ground (never into a hole,
// onto the lava, the acid or the crust, or against a wall; if every way out has one, straight up).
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

// Whoever has their feet on the ground within the circle (c, r) when the blow comes: dmg, pushed away from c, thrown
// up `up` metres (0: not). Not who came down into it from a throw (they could not leave it). How many it hurt.
int ground_blow(Game& g, Vec3 c, float r, float dmg, float knock, float up) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > c.y + GROUND_TOP || thrown(p) || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    if (!hurt_player(g, j, dmg, c, knock)) continue;
    n++;
    if (up > 0.0f && g.pl[j].alive) toss(g, j, c, up);
  }
  return n;
}

// Does a shot lobbed from `from` (as mon::lob launches it, T seconds on the Earth) come down on its circle at t, its
// arc passing over everything on the way (a wall, a tree, a rock under the arc would stop it short of the circle)?
// The arc flown frame by frame as the shot flies (combat.cpp).
bool arc_clear(const Game& g, Vec3 from, Vec3 t, float T) {
  T = lob_time(g, T);
  const float gr = grav(g);
  Vec3 p = from;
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

// A drop or a bubble of kind (SK_ACID, SK_MAGMA) from `from` onto the circle of radius r at t, T seconds in the air:
// in an arc if nothing is in its way, otherwise from the sky straight above the circle. Nothing outside the zone.
bool lob_at(Game& g, int kind, Vec3 from, Vec3 t, float T, float dmg, float r) {
  if (level_zone_at(&g.L, t.x, t.z) != g.zone) return false;
  if (!arc_clear(g, from, t, T)) from = v3(t.x, SKY_H, t.z);
  return lob(g, kind, -1, from, t, T, dmg, r, r) != 0;
}

// Pools of acid: room for n more drops. The oldest fresh pools dry up (POOL_FADE frames) until the fresh ones and the
// drops in flight, with the n to come, are at most ACID_CAP. False if there is no room all the same (too many drops in
// flight already): a spitter then holds its drop a moment. (Only the acid flower's rain never waits: if it finds
// other drops in flight, the oldest pools dry up as soon as they have landed, acid_room(g, 0) at every step.)
bool acid_room(Game& g, int n) {
  int flying = 0;
  for (int i = 0; i < MAX_SHOTS; ++i) flying += g.sh[i].alive && g.sh[i].kind == SK_ACID;
  for (;;) {
    int fresh = 0, oldest = -1;
    for (int i = 0; i < MAX_MARKERS; ++i) {
      const Marker& p = g.mk[i];
      if (!p.alive || p.kind != MK_POOL || p.pool != POOL_ACID || p.life - p.t <= POOL_FADE) continue;
      fresh++;
      if (oldest < 0 || p.t > g.mk[oldest].t) oldest = i;
    }
    if (fresh + flying + n <= ACID_CAP) return true;
    if (oldest < 0) return false;
    g.mk[oldest].life = g.mk[oldest].t + POOL_FADE;
  }
}

// A little cloud of sulfur where a gnat fell: never on one still there (two clouds never overlap), never more than
// CLOUD_CAP on the map, never under a hero who was thrown up (with no control: they could not get out of it). False if
// none was made.
bool cloud_lay(Game& g, Vec3 c) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& p = g.mk[i];
    if (!p.alive || p.kind != MK_POOL || p.pool != POOL_SULFUR) continue;
    if (dist2d(p.pos, c) < CLOUD_APART) return false;
    n++;
  }
  if (n >= CLOUD_CAP) return false;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && thrown(g.pl[j]) && dist2d(g.pl[j].pos, c) < CLOUD_R + PL_R + 0.5f) return false;
  return pool_new(g, v3(c.x, 0.0f, c.z), CLOUD_R, CLOUD_T, POOL_SULFUR) != 0;
}

// Splashes of lava (or of ash, under the ground) around p: a monster that dives or comes out.
void splash(Game& g, Vec3 p, int n, float size, bool lava) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    const int kind = lava && (k & 1) ? PK_FLAME : PK_PUFF, col = lava ? ((k & 1) ? PC_FIRE : PC_MAGMA) : PC_ASH;
    puff(g, p + v3(d_cos(a) * 0.3f, 0.1f, d_sin(a) * 0.3f), kind, col, v3(d_cos(a) * 1.5f, 1.6f, d_sin(a) * 1.5f), size, 24);
  }
}

// The heroes a blow can be aimed at within `range` of p, nearest first (at most MAX_PLAYERS): how many.
int heroes_near(const Game& g, Vec3 p, float range, int* who) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (aimable(g, j) && dist2d(g.pl[j].pos, p) <= range) who[n++] = j;
  for (int a = 1; a < n; ++a)
    for (int b = a; b > 0 && dist2d(g.pl[who[b]].pos, p) < dist2d(g.pl[who[b - 1]].pos, p); --b) {
      const int t = who[b];
      who[b] = who[b - 1];
      who[b - 1] = t;
    }
  return n;
}

// Near its target for a while without being able to touch it (Monster::state_t counts the frames, walking): a hero in
// a nook too narrow for a mini-boss on foot. Checked twice a second, after a second and a half.
bool stuck(Monster& m, float d) {
  m.state_t = m.target >= 0 && d < 3.5f && d > monster_r(m) + PL_R + 0.12f ? m.state_t + 1 : 0;   // (0.12: touch_damage's reach)
  return m.state_t >= 90 && m.state_t % 30 == 0;
}

// Into a phase a drawing follows: `frames` long.
void begin_phase(Monster& m, int state, int frames) {
  m.state = state;
  m.windup = m.state_t = frames;
}

// --- lava salamander and fire salamander -------------------------------------------------------------------

// Salamander: on the lava, with its target farther than SALA_DIVE_D (checked every SALA_CHECK frames), it dives and
// swims SALA_SWIM_K times as fast to the shore of its lake nearest to its target, for at most SALA_SWIM_MAX frames; it
// comes out there, or as soon as it is within SALA_OUT of its target, and stays a moment (SALA_OUT_T) before it does
// anything. Within SALA_REACH it breathes (the sector marked first: SALA_PUFF_T, venere.h), then SALA_REST_T still and
// SALA_CD before the next breath. Whoever touches it takes SALA_TOUCH_K of its damage.
const float SALA_REACH = 2.5f, SALA_DIVE_D = 5.0f, SALA_SWIM_K = 1.45f, SALA_OUT = 3.0f, SALA_KNOCK = 3.0f, SALA_TOUCH_K = 0.4f;
const int SALA_SWIM_MAX = 480, SALA_REST_T = 30, SALA_OUT_T = 24, SALA_CD = 100, SALA_CHECK = 10, SALA_SHORE_EVERY = 30;
// The fire salamander: its wide breath within FIRE_REACH (FIRE_BREATH_* in venere.h), FIRE_CD after it; its dive
// (EM_DIVE_UNDER) at the hero who has hurt it most (its target if nobody has yet) DIVE_MIN to DIVE_MAX metres away,
// every DIVE_EVERY frames (or at once at a hero in a nook): it comes up on the hero, or where it fits nearest within
// DIVE_SPOT; whoever is in its circle (DIVE_R, venere.h) when it comes up takes DIVE_K of its damage and is thrown up
// DIVE_UP metres. It does not dive across a chasm.
const float FIRE_REACH = 4.0f, DIVE_MIN = 4.0f, DIVE_MAX = 14.0f, DIVE_SPOT = 1.75f, DIVE_K = 1.0f, DIVE_UP = 1.4f, DIVE_KNOCK = 6.0f;
const int FIRE_CD = 80, DIVE_EVERY = 360;

// A salamander comes out of the lava (or of the ground: the fire salamander) at its place: a moment still.
void sala_out(Game& g, Monster& m, bool lava) {
  m.under = 0;
  m.vx = m.vz = 0.0f;
  begin_phase(m, SALA_REST, SALA_OUT_T);
  if (m.cd < SALA_OUT_T + 12) m.cd = SALA_OUT_T + 12;
  splash(g, m.pos, m.elite ? 12 : 8, m.elite ? 1.1f : 0.7f, lava);
  ev_sound(g, SND_SALA_DIVE, m.pos);
  m.sq_v += 3.0f;
}

// One step of a salamander's breath, while there is one (false: it walks). The puff: the throat swells, the sector
// filling; the flame; a moment still.
bool breath_step(Game& g, Monster& m, float r, float half, int flame, float knock) {
  switch (m.state) {
    case SALA_PUFF:
      brace(m);
      face_yaw(m, m.el_yaw, 10.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.windup > SALA_PUFF_T && m.state_t == SALA_PUFF_T) ev_sound(g, SND_SALA_BREATH, m.pos);
      if (--m.state_t > 0) return true;
      m.yaw = m.el_yaw;
      begin_phase(m, SALA_BREATH, flame);
      m.sq_v -= m.elite ? 2.5f : 2.0f;
      return true;
    case SALA_BREATH:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      flame_sector(g, m.pos, r, half, m.el_yaw, m.dmg, knock, &m.hitmask);
      flame_puffs(g, m.pos, r, half, m.el_yaw, m.state_t);
      if (--m.state_t > 0) return true;
      begin_phase(m, SALA_REST, SALA_REST_T);
      return true;
    case SALA_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return true;
      m.state = SALA_RUN;
      m.windup = m.state_t = 0;
      return true;
    default:
      return false;
  }
}

// Who has hurt the fire salamander most (the vote of the head of the file): what it lost since its step before goes
// to whoever pushed it last (Monster::push_by: nearly every hit of a hero pushes).
void rival_count(Monster& m) {
  if (m.el_len <= 0.0f) {                        // its first step
    m.el_len = m.hp;
    m.el_swarm = -1;
    m.strafe = 0.0f;
    return;
  }
  const float took = m.el_len - m.hp;
  m.el_len = m.hp;
  const int who = m.push_by - 1;
  if (took <= 0.0f || who < 0 || who >= MAX_PLAYERS) return;
  if (m.el_swarm == who) {
    m.strafe += took;
    return;
  }
  m.strafe -= took;
  if (m.strafe < 0.0f) {
    m.el_swarm = who;
    m.strafe = -m.strafe;
  }
}

// Where the fire salamander can come up under hero p: p itself, or the nearest spot within DIVE_SPOT where it fits
// (its circle still covers the hero), with no chasm between it and there. False if there is none.
bool dive_spot(Game& g, const Monster& m, Vec3 p, Vec3* out) {
  const float r = monster_r(m);
  for (int ring = 0; ring <= 7; ++ring)
    for (int k = 0; k < (ring ? 16 : 1); ++k) {
      const float a = D_TWO_PI * (float)k / 16.0f, d = DIVE_SPOT * (float)ring / 7.0f;
      const Vec3 q = v3(p.x + d_cos(a) * d, 0.0f, p.z + d_sin(a) * d);
      if (!fits(g, q.x, q.z, r)) continue;
      const float dx = q.x - m.pos.x, dz = q.z - m.pos.z, l = sqrtf(dx * dx + dz * dz);
      bool ok = true;
      for (float s = 0.3f; s < l && ok; s += 0.3f) ok = !level_hole_at(&g.L, m.pos.x + dx * s / l, m.pos.z + dz * s / l);
      if (!ok) continue;
      *out = q;
      return true;
    }
  return false;
}

// --- acid spitter and acid flower --------------------------------------------------------------------------

// Acid spitter: it keeps ACID_KEEP_MIN to ACID_KEEP_MAX metres from its target (backing off from a hero nearer than
// ACID_NEAR, drifting sideways at ACID_SIDE of its speed in between); within ACID_RANGE, with its arc free, it aims
// ACID_AIM_T frames (the bulb swells), then a drop of acid in an arc (ACID_T seconds in the air on the Earth) onto a
// circle of ACID_R where the hero is; still ACID_SPIT_T frames, ACID_CD before the next.
const float ACID_NEAR = 4.0f, ACID_KEEP_MIN = 6.0f, ACID_KEEP_MAX = 9.0f, ACID_RANGE = 10.0f, ACID_SIDE = 0.45f;
const float ACID_R = 1.0f, ACID_T = 1.0f, ACID_MOUTH = 0.9f;
const int ACID_AIM_T = 30, ACID_SPIT_T = 24, ACID_CD = 160;
// The acid flower: it keeps FLOWER_KEEP_MIN to FLOWER_KEEP_MAX metres; its fan of three drops FAN_A apart within
// FLOWER_RANGE (aimed FLOWER_AIM_T frames), FLOWER_CD after it. Every RAIN_EVERY attacks its rain (or at once, if for
// FLOWER_NOOK frames it could not spit at its target in range: a hero where its arcs do not reach): turned up to the
// sky for RAIN_WIND frames, then a drop every RAIN_GAP frames, RAIN_DROPS in all, each falling from RAIN_H for RAIN_T
// seconds onto its circle (marked as it starts falling): the first on the hero, the others RAIN_RING from where the
// hero is then, round them and never ahead of a hero who runs; RAIN_K of its damage each. RAIN_REST still after it.
const float FLOWER_KEEP_MIN = 6.0f, FLOWER_KEEP_MAX = 9.0f, FLOWER_RANGE = 11.0f, FAN_A = 0.55f;
const int FLOWER_AIM_T = 36, FLOWER_CD = 110, FLOWER_NOOK = 120;
const int RAIN_EVERY = 3, RAIN_WIND = 40, RAIN_GAP = 9, RAIN_DROPS = 7, RAIN_REST = 30;
const float RAIN_H = 9.0f, RAIN_T = 0.9f, RAIN_RING = 1.9f, RAIN_K = 0.6f;

// Where the mouth of a spitter (or of the acid flower) is: the drops start from there.
Vec3 mouth_of(const Monster& m) { return m.pos + v3(0, monster_h(m) * ACID_MOUTH, 0); }

// Does hero j see it? The straight line from the hero's chest to the middle of its body (the one the automatic
// players shoot along) is free.
bool seen_by(const Game& g, const Monster& m, int j) { return j >= 0 && !level_blocked(&g.L, player_chest(g.pl[j]), monster_center(m)); }

// Keeping its distance on its roots from t (d away; the target seen: tgt): backing off from a hero too near, nearer
// when too far, when its arc is not free or when its target cannot see it (a wall between them: it comes round, so
// that it can be shot), sideways in between (Monster::strafe: which way; the other way when something is in the
// way). keep_min, keep_max: its band.
void keep_away(Game& g, Monster& m, Vec3 t, float d, bool clear, float keep_min, float keep_max, float spd) {
  float dvx = 0.0f, dvz = 0.0f;
  const bool tgt = m.target >= 0;
  const float dx = m.pos.x - t.x, dz = m.pos.z - t.z;
  if (tgt && d > 1e-3f && d < ACID_NEAR + (keep_min - ACID_KEEP_MIN)) {
    const float keep = 0.5f * (keep_min + keep_max);   // towards the middle of its band, on its side
    if (m.elite) elite_steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), spd, &dvx, &dvz);
    else steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), spd, &dvx, &dvz);
  } else if (!tgt || d > keep_max || !clear || !seen_by(g, m, m.target)) {
    if (m.elite) elite_steer(g, m, t, spd, &dvx, &dvz);
    else steer(g, m, t, spd, &dvx, &dvz);
  } else if (d > 1e-3f) {
    // In its band: a slow drift round its target, turning back when something is in the way.
    const float s = m.strafe >= 0.0f ? 1.0f : -1.0f, ux = -dz / d * s, uz = dx / d * s;
    const Vec3 ahead = v3(m.pos.x + ux * (monster_r(m) + 0.8f), 0.0f, m.pos.z + uz * (monster_r(m) + 0.8f));
    if (level_zone_at(&g.L, ahead.x, ahead.z) == g.zone && walk_clear(g, m.pos, ahead, monster_r(m), false)) {
      dvx = ux * spd * ACID_SIDE;
      dvz = uz * spd * ACID_SIDE;
    } else {
      m.strafe = -s;
    }
  }
  move(g, m, dvx, dvz, 0.15f, !tgt);             // (it looks at its target, wherever it goes)
  if (tgt) face_to(m, t, 3.0f);
}

// --- sulfur gnats ------------------------------------------------------------------------------------------

// A gnat flies GNAT_HOVER high (the middle of its body). Within GNAT_NEAR of its target, seen straight, it flies round
// it (GNAT_TURN of its speed round the circle) at its distance (GNAT_ORBIT, a little more or less for each gnat: the
// swarm spreads), and when its pause is over (GNAT_CD after a sting) and no other gnat is darting at that hero it
// darts in (GNAT_DART state, GNAT_IN of its speed inwards) to sting it: its damage and a little push, then back out.
// From afar it comes along the monsters' paths, weaving.
const float GNAT_HOVER = 1.1f, GNAT_ORBIT = 1.7f, GNAT_NEAR = 4.5f, GNAT_TURN = 0.85f, GNAT_IN = 0.9f, GNAT_KNOCK = 2.0f;
const int GNAT_CD = 80, GNAT_DART_MAX = 50;

// Is another gnat darting at hero j? Then this one waits its turn.
bool dart_at(const Game& g, const Monster& m, int j) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o != &m && o.alive && o.type == MO_MOSCERINO && o.target == j && o.state == GNAT_DART) return true;
  }
  return false;
}

// A flyer feels its way ahead for its size: if where it wants to go (dvx, dvz) it would bump into something tall (a
// wall, a tree, a rock), it turns to the first free side, 45 degrees at a time (first the way it circles), instead of
// staying against the corner.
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

// --- volcano turtle and mountain turtle --------------------------------------------------------------------

// Turtle: within TURTLE_RANGE of its target it plants itself, its volcano smokes TURTLE_SMOKE_T frames (venere.h), then
// TURTLE_BUBBLES bubbles of lava, one every ERUPT_GAP frames, each onto the circle (MAGMA_R) where a hero within range
// is when it flies (nearest first, in turn), MAGMA_T seconds in the air on the Earth, MAGMA_K of its damage; still
// TURTLE_REST_T after the last, TURTLE_CD before the next eruption. Whoever touches it takes its damage.
const float TURTLE_RANGE = 10.0f, MAGMA_R = 1.0f, MAGMA_T = 1.1f, MAGMA_K = 0.6f, TURTLE_KNOCK = 5.0f;
const int TURTLE_BUBBLES = 3, TURTLE_REST_T = 40, TURTLE_CD = 220;
// The mountain turtle: BIG_BUBBLES within BIG_RANGE, BIG_CD between eruptions (or at once at a hero in a nook: its
// bubbles fly over everything); at 2/3 and 1/3 of its health SHELL_T frames in its shell, then its lane (up to
// ROLL_LANE metres, as far as it is free; at least ROLL_MIN) marked ROLL_WIND frames, the roll along it at ROLL_V.
const float BIG_RANGE = 14.0f, ROLL_LANE = 12.0f, ROLL_MIN = 2.0f, ROLL_V = 8.0f, ROLL_TOP = 1.2f;
const int BIG_BUBBLES = 5, BIG_CD = 170, SHELL_T = 120, ROLL_WIND = 48;

// The crater of a turtle (the bubbles start from there).
Vec3 crater_of(const Monster& m) { return m.pos + v3(0, monster_h(m) + 0.2f, 0); }

// One step of an eruption (TURTLE_ERUPT: Monster::windup frames, counting down in state_t): bubble b of n flies at
// b * ERUPT_GAP frames, onto the hero b of those within range in turn. True while it lasts.
bool erupt_step(Game& g, Monster& m, int n, float range) {
  brace(m);
  move(g, m, 0.0f, 0.0f, 0.3f, false);
  const int t = m.windup - m.state_t, b = t / ERUPT_GAP;
  if (t % ERUPT_GAP == 0 && b < n) {
    int who[MAX_PLAYERS];
    const int nh = heroes_near(g, m.pos, range, who);
    if (nh > 0) {
      const int j = who[b % nh];
      lob_at(g, SK_MAGMA, crater_of(m), g.pl[j].pos, MAGMA_T, m.dmg * MAGMA_K, MAGMA_R);
      if (b == 0) ev_sound(g, SND_TURTLE_ERUPT, m.pos);
      m.sq_v -= m.elite ? 2.0f : 1.6f;
      for (int s = 0; s < 3; ++s) {
        const float a = D_TWO_PI * (float)s / 3.0f + (float)b;
        puff(g, crater_of(m), PK_FLAME, (s & 1) ? PC_FIRE : PC_MAGMA, v3(d_cos(a) * 0.8f, 3.0f, d_sin(a) * 0.8f), m.elite ? 1.0f : 0.7f, 20);
      }
    }
  }
  return --m.state_t > 0;
}

// The volcano smokes (TURTLE_SMOKE: the eruption comes soon), then the eruption (n bubbles), then a moment still.
void smoke_begin(Monster& m) {
  begin_phase(m, TURTLE_SMOKE, TURTLE_SMOKE_T);
  m.vx = m.vz = 0.0f;
}
void smoke_puffs(Game& g, const Monster& m) {
  if ((m.state_t % (m.elite ? 5 : 7)) == 0)
    puff(g, crater_of(m), PK_PUFF, PC_ASH, v3(0.15f * d_sin((float)m.state_t), 1.5f, 0.15f * d_cos((float)m.state_t)), m.elite ? 1.3f : 0.9f, 32);
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

void salamander(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  if (m.state != SALA_PUFF && m.state != SALA_BREATH) pick_target(g, m, k);   // (in its breath it keeps its aim)
  if (breath_step(g, m, SALA_BREATH_R, SALA_BREATH_HALF, SALA_FLAME_T, SALA_KNOCK)) return;
  if (m.state == SALA_SWIM) {
    const Vec3 goal = goal_of(g, m);
    if (m.state_t % SALA_SHORE_EVERY == 0) {       // the shore of its lake nearest to its target, now and then
      Vec3 sh;
      if (lava_shore(g, goal, &sh, &m.pos)) {
        m.cdx = sh.x;
        m.cdz = sh.z;
      }
    }
    ++m.state_t;
    const Vec3 to = v3(m.cdx, 0.0f, m.cdz);
    swim(g, m, to, m.speed * SALA_SWIM_K * slow);
    if (((g.tick + (unsigned)k) % 6u) == 0u) puff(g, m.pos + v3(0, 0.15f, 0), PK_FLAME, PC_MAGMA, v3(0, 0.8f, 0), 0.5f, 14);
    if (((g.tick + (unsigned)k) % 50u) == 0u) ev_sound(g, SND_LAVA_BUBBLE, m.pos);
    const bool there = dist2d(to, m.pos) < 0.3f || (m.target >= 0 && dist2d(goal, m.pos) < SALA_OUT);
    if (!there && m.state_t < SALA_SWIM_MAX && lava_under(g, m.pos)) return;
    sala_out(g, m, true);                          // out, next to its target
    return;
  }
  m.state = SALA_RUN;                              // (and state 0: just out of the ground, forced)
  m.under = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  // On the lava with its target far: under it, towards the shore of its lake nearest to its target.
  if (m.target >= 0 && d > SALA_DIVE_D && ((g.tick + (unsigned)k) % (unsigned)SALA_CHECK) == 0u && lava_under(g, m.pos)) {
    Vec3 sh, w;
    if (lava_shore(g, to, &sh, &m.pos) && dist2d(sh, to) < d - 2.0f && swim_way(g, m.pos, sh, &w) == WAY_GO) {
      m.under = 1;
      m.state = SALA_SWIM;
      m.state_t = m.windup = 0;
      m.cdx = sh.x;
      m.cdz = sh.z;
      m.repath = 0;
      m.vx = m.vz = 0.0f;
      splash(g, m.pos, 6, 0.6f, true);
      ev_sound(g, SND_SALA_DIVE, m.pos);
      return;
    }
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R) steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  // Its breath first (the touch would put it off: they share Monster::cd), otherwise its touch.
  if (m.target >= 0 && m.cd == 0 && d <= SALA_REACH && aimable(g, m.target)) {
    breath_begin(g, m, yaw_of(to.x - m.pos.x, to.z - m.pos.z), SALA_BREATH_R, SALA_BREATH_HALF, SALA_PUFF_T, SALA_FLAME_T);
    begin_phase(m, SALA_PUFF, SALA_PUFF_T);
    m.cd = (int)((float)SALA_CD / shoot_scale(g)) + SALA_PUFF_T + SALA_FLAME_T + SALA_REST_T;
    return;
  }
  touch_damage(g, m, m.dmg * SALA_TOUCH_K, 3.0f, 48);
}

void acid_spitter(Game& g, Monster& m, int k) {
  const float slow = slow_of(m);
  if (m.state != ACID_AIM) pick_target(g, m, k);
  switch (m.state) {
    case ACID_AIM:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 4.0f);
      if (--m.state_t > 0) return;
      // The spit, at the hero where they are now (not at one thrown up: they could not get out of its circle); with no
      // room for its pool (too many drops in flight), a moment more.
      if (m.target >= 0 && aimable(g, m.target) && dist2d(g.pl[m.target].pos, m.pos) <= ACID_RANGE + 1.5f) {
        if (!acid_room(g, 1)) {
          m.state_t = 6;
          return;
        }
        lob_at(g, SK_ACID, mouth_of(m), g.pl[m.target].pos, ACID_T, m.dmg, ACID_R);
        ev_sound(g, SND_ACID_SPIT, m.pos);
        puff(g, mouth_of(m), PK_PUFF, PC_ACID, v3(0, 1.2f, 0), 0.6f, 16);
        m.sq_v -= 3.0f;
      }
      begin_phase(m, ACID_SPIT, ACID_SPIT_T);
      return;
    case ACID_SPIT:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = ACID_KEEP;
      m.windup = m.state_t = 0;
      m.cd = (int)((float)ACID_CD / shoot_scale(g));
      return;
    default: {
      m.state = ACID_KEEP;                         // (and state 0: just out of the ground, forced)
      const Vec3 t = goal_of(g, m);
      const float d = dist2d(t, m.pos);
      const bool clear = m.target >= 0 && arc_clear(g, mouth_of(m), t, ACID_T);
      keep_away(g, m, t, d, clear, ACID_KEEP_MIN, ACID_KEEP_MAX, m.speed * slow);
      if (m.target >= 0 && m.cd == 0 && d <= ACID_RANGE && clear && aimable(g, m.target)) {
        begin_phase(m, ACID_AIM, ACID_AIM_T);
        return;
      }
      touch_damage(g, m, m.dmg * 0.5f, 3.0f, 60);
      return;
    }
  }
}

void gnat(Game& g, Monster& m, int k) {
  if (m.state != GNAT_DART) pick_target(g, m, k);
  if (m.fly <= 0.0f) m.fly = GNAT_HOVER;
  const float orbit = GNAT_ORBIT + 0.25f * (float)(k % 3) - 0.1f;
  m.fly += (GNAT_HOVER + 0.12f * d_sin((float)g.tick * 0.23f + (float)k) - m.fly) * 0.2f;
  const float spd = m.speed * slow_of(m);
  const Vec3 t = goal_of(g, m);
  const float ex = m.pos.x - t.x, ez = m.pos.z - t.z, d = sqrtf(ex * ex + ez * ez);
  if (--m.los_t <= 0) {                            // straight to it, over what is low?
    m.los_t = 6;
    m.los = walk_clear(g, m.pos, t, monster_r(m), true);
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.state == GNAT_DART) {
    // Darting in: straight at its target, to sting it; after a sting (or GNAT_DART_MAX frames) back out.
    if (++m.state_t > GNAT_DART_MAX || m.target < 0 || !aimable(g, m.target)) {
      m.state = GNAT_FLY;
      m.state_t = 0;
    } else if (d > 0.05f) {
      dvx = -ex / d * spd * GNAT_IN;
      dvz = -ez / d * spd * GNAT_IN;
    }
  } else {
    m.state = GNAT_FLY;
    if (m.target >= 0 && d < GNAT_NEAR && d > 0.05f && m.los) {
      // Round its target (strafe: which way), nearer or farther to its distance in the swarm.
      const float ux = ex / d, uz = ez / d, s = m.strafe >= 0.0f ? 1.0f : -1.0f;
      const float out = clampf((orbit - d) * 1.5f, -GNAT_IN, GNAT_IN);
      dvx = (ux * out - uz * s * GNAT_TURN) * spd;
      dvz = (uz * out + ux * s * GNAT_TURN) * spd;
      const float l = sqrtf(dvx * dvx + dvz * dvz);
      if (l > spd) {
        dvx *= spd / l;
        dvz *= spd / l;
      }
      if (m.cd == 0 && aimable(g, m.target) && !dart_at(g, m, m.target)) {
        m.state = GNAT_DART;
        m.state_t = 0;
      }
    } else {
      // After it from afar (along the monsters' paths), weaving.
      steer(g, m, t, spd, &dvx, &dvz);
      const float w = 0.7f * d_sin((float)g.tick * 0.19f + (float)k * 1.7f), l = sqrtf(dvx * dvx + dvz * dvz);
      if (l > 1e-3f) {
        const float px = -dvz / l, pz = dvx / l;   // across the way it goes
        dvx += px * w * spd;
        dvz += pz * w * spd;
      }
    }
  }
  feel_way(g, m, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.18f, true);
  if (((g.tick + (unsigned)k) % 120u) == 0u && (k % 4) == 0) ev_sound(g, SND_GNAT_BUZZ, m.pos);
  if (m.cd > 0) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!aimable(g, j) || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f || p.pos.y > m.fly + 0.4f) continue;
    hurt_player(g, j, m.dmg, m.pos, GNAT_KNOCK);
    ev_sound(g, SND_GNAT_BUZZ, m.pos);
    m.cd = GNAT_CD;
    m.sq_v += 2.0f;
    m.state = GNAT_FLY;                            // back out
    m.state_t = 0;
    break;
  }
}

void gnat_defeated(Game& g, const Monster& m) {
  if (!cloud_lay(g, m.pos)) return;
  for (int s = 0; s < 5; ++s) {
    const float a = D_TWO_PI * (float)s / 5.0f + 0.3f;
    puff(g, v3(m.pos.x, 0.5f, m.pos.z), PK_PUFF, PC_SULFUR, v3(d_cos(a) * 0.9f, 0.7f, d_sin(a) * 0.9f), 1.0f, 44);
  }
  ev_sound(g, SND_SULFUR_PUFF, m.pos);
}

void turtle(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = slow_of(m);
  pick_target(g, m, k);
  switch (m.state) {
    case TURTLE_SMOKE:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      smoke_puffs(g, m);
      if (--m.state_t > 0) return;
      begin_phase(m, TURTLE_ERUPT, (TURTLE_BUBBLES - 1) * ERUPT_GAP + TURTLE_REST_T);
      return;
    case TURTLE_ERUPT:
      if (erupt_step(g, m, TURTLE_BUBBLES, TURTLE_RANGE + 2.0f)) return;
      m.state = TURTLE_WALK;
      m.windup = m.state_t = 0;
      m.cd = (int)((float)TURTLE_CD / shoot_scale(g));
      return;
    default: {
      m.state = TURTLE_WALK;                       // (and state 0: just out of the ground, forced)
      const Vec3 to = goal_of(g, m);
      const float d = dist2d(to, m.pos);
      float dvx = 0.0f, dvz = 0.0f;
      if (d > r + PL_R + 0.1f) steer(g, m, to, m.speed * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.15f, true);
      touch_damage(g, m, m.dmg, TURTLE_KNOCK, 60);
      if (m.target < 0 || m.cd > 0 || d > TURTLE_RANGE || !aimable(g, m.target)) return;
      smoke_begin(m);
      return;
    }
  }
}

float turtle_hurt(const Game& g, const Monster& m, float dmg) { return m.state == TURTLE_SHELL ? 0.0f : dmg; }

// --- mini-bosses ---------------------------------------------------------------------------------------

void fire_salamander(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  rival_count(m);
  if (m.state != SALA_PUFF && m.state != SALA_BREATH && m.el_act != EM_DIVE_UNDER) elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_SALAMANDRA, 3, false);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_DIVE_UNDER) {
    // Under the lava or the ground, from where it dived (way) to its circle (cdx, cdz), which is marked all the while.
    brace(m);
    ++m.el_t;
    const float f = clampf((float)m.el_t / (float)DIVE_T, 0.0f, 1.0f);
    const Vec3 was = m.pos;
    m.pos.x = m.way.x + (m.cdx - m.way.x) * f;
    m.pos.z = m.way.z + (m.cdz - m.way.z) * f;
    m.vx = (m.pos.x - was.x) / DT;
    m.vz = (m.pos.z - was.z) / DT;
    if (m.el_t > 1) face_yaw(m, yaw_of(m.cdx - m.way.x, m.cdz - m.way.z), 8.0f);
    if ((m.el_t % 5) == 0) {
      const bool lava = lava_under(g, m.pos);
      puff(g, m.pos + v3(0, 0.1f, 0), lava ? PK_FLAME : PK_PUFF, lava ? PC_MAGMA : PC_ASH, v3(0, 0.8f, 0), 0.9f, 18);
    }
    if (m.el_t < DIVE_T) return;
    // Up, in the middle of its circle: whoever is still in it is hit and thrown up.
    const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
    ground_blow(g, c, DIVE_R, m.dmg * DIVE_K, DIVE_KNOCK, DIVE_UP);
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)DIVE_EVERY / shoot_scale(g));
    sala_out(g, m, lava_under(g, c));
    m.cd = SALA_OUT_T + 30;
    add_shake(g, 0.25f);
    elite_part(g, m);                              // where it came up: its part again
    return;
  }
  if (m.el_act == EM_WIDE_BREATH) {
    if (breath_step(g, m, FIRE_BREATH_R, FIRE_BREATH_HALF, FIRE_BREATH_FLAME, SALA_KNOCK + 2.0f)) {
      if (m.state == SALA_BREATH) flame_puffs(g, m.pos, FIRE_BREATH_R * 0.6f, FIRE_BREATH_HALF, m.el_yaw, m.state_t + 1);
      return;
    }
    m.el_act = EM_NONE;
    m.state_t = 0;
    m.cd = (int)((float)FIRE_CD / shoot_scale(g));
  }
  if (breath_step(g, m, FIRE_BREATH_R, FIRE_BREATH_HALF, FIRE_BREATH_FLAME, SALA_KNOCK + 2.0f)) return;   // (just come up: a moment still)
  m.state = SALA_RUN;                              // (and state 0: just arrived, forced)
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  const bool nook = stuck(m, d);
  // Its moves first (its touch would put them off: they share Monster::cd), otherwise its touch.
  if (m.target < 0 || m.cd > 0) {
    touch_damage(g, m, m.dmg * SALA_TOUCH_K, 4.0f, 48);
    return;
  }
  // The dive: at the hero who has hurt it most (its target if nobody, or if that one is not in play), when its time
  // comes and they are far enough; or at once at its target in a nook.
  int who = m.el_swarm >= 0 && m.el_swarm < MAX_PLAYERS && aimable(g, m.el_swarm) ? m.el_swarm : m.target;
  if (nook) who = m.target;
  const float dw = dist2d(g.pl[who].pos, m.pos);
  Vec3 spot;
  if (aimable(g, who) && ((m.el_cd <= 0 && dw >= DIVE_MIN && dw <= DIVE_MAX) || nook) && dive_spot(g, m, g.pl[who].pos, &spot)) {
    m.el_act = EM_DIVE_UNDER;
    m.el_t = 0;
    m.state = SALA_SWIM;
    m.windup = DIVE_T;
    m.state_t = 0;
    m.under = 1;
    m.way = m.pos;
    m.cdx = spot.x;
    m.cdz = spot.z;
    m.vx = m.vz = 0.0f;
    marker_new(g, MK_LOB, spot, DIVE_R, DIVE_T + 2);   // (still on the ground in the frame it comes up)
    splash(g, m.pos, 10, 1.0f, lava_under(g, m.pos));
    ev_sound(g, SND_SALA_DIVE, m.pos);
    return;
  }
  if (d > FIRE_REACH || !aimable(g, m.target)) {
    touch_damage(g, m, m.dmg * SALA_TOUCH_K, 4.0f, 48);
    return;
  }
  breath_begin(g, m, yaw_of(to.x - m.pos.x, to.z - m.pos.z), FIRE_BREATH_R, FIRE_BREATH_HALF, FIRE_BREATH_WIND, FIRE_BREATH_FLAME);
  m.el_act = EM_WIDE_BREATH;
  m.el_t = 0;
  begin_phase(m, SALA_PUFF, FIRE_BREATH_WIND);
}

void acid_flower(Game& g, Monster& m, int k) {
  const float slow = elite_slow(m);
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 4) elite_call(g, m, MO_MOSCERINO, 4 * (third - m.calls), true);
    m.calls = (uint8_t)third;
  }
  acid_room(g, 0);                                 // (the pools of its rain beyond the cap dry up)
  if (m.el_act == EM_ACID_FAN) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.state == ACID_AIM) {
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 4.0f);
      if (--m.state_t > 0) return;
      // The fan: the middle drop on the hero where they are now, the other two FAN_A to each side, as far (with no room
      // for their pools, a moment more).
      if (m.target >= 0 && aimable(g, m.target)) {
        if (!acid_room(g, 3)) {
          m.state_t = 6;
          return;
        }
        const Vec3 t = g.pl[m.target].pos;
        const float d = fmaxf(2.0f, dist2d(t, m.pos)), yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
        for (int w = 0; w < 3; ++w) {
          const float a = yaw + FAN_A * (float)(w == 0 ? 0 : (w == 1 ? -1 : 1));
          lob_at(g, SK_ACID, mouth_of(m), w == 0 ? t : m.pos + dir_yaw(a) * d, ACID_T, m.dmg, ACID_R);
        }
        ev_sound(g, SND_ACID_SPIT, m.pos);
        m.sq_v -= 4.0f;
      }
      begin_phase(m, ACID_SPIT, ACID_SPIT_T);
      return;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = ACID_KEEP;
    m.windup = m.state_t = 0;
    m.cd = (int)((float)FLOWER_CD / shoot_scale(g));
    return;
  }
  if (m.el_act == EM_ACID_RAIN) {
    // Turned up to the sky (ACID_AIM, RAIN_WIND frames), then the drops one by one round its hero (ACID_RAIN: drop n
    // at n * RAIN_GAP frames; el_t counts them).
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.state == ACID_AIM) {
      if (--m.state_t > 0) return;
      begin_phase(m, ACID_RAIN, (RAIN_DROPS - 1) * RAIN_GAP + RAIN_REST);
      m.el_t = 0;
    }
    const int t = m.windup - m.state_t;
    if (t % RAIN_GAP == 0 && m.el_t < RAIN_DROPS) {
      const int n = m.el_t++, j = m.target;
      if (j >= 0 && aimable(g, j)) {
        // The first on the hero; the others round where the hero is now, never ahead of a hero who runs (the way they
        // go stays free), on the other side if that one is out of the zone.
        const Player& p = g.pl[j];
        Vec3 at = p.pos;
        if (n > 0) {
          const float sp = sqrtf(p.vx * p.vx + p.vz * p.vz), head = sp > 1.0f ? yaw_of(p.vx, p.vz) : 0.0f;
          float a = head + 1.9f + 2.39996f * (float)n;  // (the golden angle: round and round)
          if (sp > 1.0f && fabsf(d_wrap_pi(a - head)) < 1.4f) a = head + D_PI - 0.8f * d_sin(a * 3.0f);
          at = p.pos + dir_yaw(a) * RAIN_RING;
          if (level_zone_at(&g.L, at.x, at.z) != g.zone) at = p.pos - dir_yaw(a) * RAIN_RING;
        }
        if (level_zone_at(&g.L, at.x, at.z) == g.zone) {
          acid_room(g, 1);
          lob(g, SK_ACID, -1, v3(at.x, RAIN_H, at.z), v3(at.x, 0.0f, at.z), RAIN_T, m.dmg * RAIN_K, ACID_R, ACID_R);
        }
      }
      if ((n & 1) == 0) ev_sound(g, SND_ACID_SPIT, m.pos);
      puff(g, mouth_of(m) + v3(0, 0.3f, 0), PK_PUFF, PC_ACID, v3(0, 4.0f, 0), 0.9f, 20);
      m.sq_v -= 1.5f;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = ACID_KEEP;
    m.windup = m.state_t = 0;
    m.el_swarm = 0;
    m.cd = (int)((float)FLOWER_CD / shoot_scale(g));
    return;
  }
  m.state = ACID_KEEP;                             // (and state 0: just arrived, forced)
  if (m.el_swarm < 0 || m.el_swarm > RAIN_EVERY) m.el_swarm = 0;   // (its count of attacks: ELITE_SWARM_EVERY when it arrives)
  const Vec3 t = goal_of(g, m);
  const float d = dist2d(t, m.pos);
  const bool clear = m.target >= 0 && arc_clear(g, mouth_of(m), t, ACID_T);
  keep_away(g, m, t, d, clear, FLOWER_KEEP_MIN, FLOWER_KEEP_MAX, m.speed * slow);
  // A hero in range its arcs do not reach (a nook, behind a wall it cannot get round) for a while: its rain does.
  const bool in_range = m.target >= 0 && d <= FLOWER_RANGE + 2.0f && aimable(g, m.target);
  m.state_t = in_range && !clear ? m.state_t + 1 : 0;
  // Its moves first (its touch would put them off: they share Monster::cd), otherwise its touch.
  if (m.target >= 0 && m.cd == 0 && in_range && (m.el_swarm >= RAIN_EVERY || m.state_t >= FLOWER_NOOK)) {
    m.el_act = EM_ACID_RAIN;
    m.el_t = 0;
    begin_phase(m, ACID_AIM, RAIN_WIND);
    m.vx = m.vz = 0.0f;
    ev_sound(g, SND_ACID_SPIT, m.pos);
    return;
  }
  if (m.target >= 0 && m.cd == 0 && in_range && clear && d <= FLOWER_RANGE) {
    m.el_act = EM_ACID_FAN;
    m.el_t = 0;
    m.el_swarm++;
    begin_phase(m, ACID_AIM, FLOWER_AIM_T);
    return;
  }
  touch_damage(g, m, m.dmg * 0.5f, 4.0f, 60);
}

void mountain_turtle(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls && m.el_act == EM_NONE) {
    elite_call(g, m, MO_SPUTACIDO, third - m.calls, false);
    m.calls = (uint8_t)third;
    m.el_act = EM_SHELL_ROLL;
    m.el_t = 0;
    m.vx = m.vz = 0.0f;
    begin_phase(m, TURTLE_SHELL, SHELL_T);
    ev_sound(g, SND_SHELL_ROLL, m.pos);
  }
  if (m.el_act == EM_SHELL_ROLL) {
    brace(m);
    if (m.state == TURTLE_SHELL) {
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if ((m.state_t % 9) == 0) puff(g, crater_of(m), PK_PUFF, PC_ASH, v3(0, 1.2f, 0), 1.0f, 28);
      if (--m.state_t > 0) return;
      // Out of the shell: the lane of the roll towards its target (if there is room for one), marked first.
      const Vec3 t = m.target >= 0 ? g.pl[m.target].pos : m.last_seen;
      const float yaw = yaw_of(t.x - m.pos.x, t.z - m.pos.z);
      bool wall;
      const float free = lane_free(g, m.pos, yaw, r, ROLL_LANE, false, &wall);
      if (free < ROLL_MIN) {
        m.el_act = EM_NONE;
        m.state = TURTLE_WALK;
        m.windup = m.state_t = 0;
        m.cd = 40;
        return;
      }
      lane_begin(g, m, yaw, free, ROLL_V, ROLL_WIND, wall);
      begin_phase(m, TURTLE_ROLL, ROLL_WIND);
      m.el_t = 0;
      return;
    }
    if (m.state_t > 0) {                           // the lane filling, the shell turning on the spot
      --m.state_t;
      face_yaw(m, m.el_yaw, 6.0f);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t == 0) ev_sound(g, SND_SHELL_ROLL, m.pos);
      return;
    }
    m.yaw = m.el_yaw;
    if ((g.tick & 3u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_ASH, v3(-d_sin(m.yaw), 0.5f, -d_cos(m.yaw)), 0.9f, 16);
    if (!lane_run(g, m, ROLL_V * slow, m.dmg, ROLL_TOP)) return;
    m.el_act = EM_NONE;
    m.state = TURTLE_WALK;
    m.windup = m.state_t = 0;
    m.cd = (int)(90.0f / shoot_scale(g));
    elite_part(g, m);
    return;
  }
  if (m.el_act == EM_BIG_ERUPT) {
    if (m.state == TURTLE_SMOKE) {
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      smoke_puffs(g, m);
      if (--m.state_t > 0) return;
      begin_phase(m, TURTLE_ERUPT, (BIG_BUBBLES - 1) * ERUPT_GAP + TURTLE_REST_T);
      add_shake(g, 0.15f);
      return;
    }
    if (erupt_step(g, m, BIG_BUBBLES, BIG_RANGE + 2.0f)) return;
    m.el_act = EM_NONE;
    m.state = TURTLE_WALK;
    m.windup = m.state_t = 0;
    m.cd = (int)((float)BIG_CD / shoot_scale(g));
    return;
  }
  m.state = TURTLE_WALK;                           // (and state 0: just arrived, forced)
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch_damage(g, m, m.dmg, 6.0f, 60);
  const bool nook = stuck(m, d);
  if (m.target < 0 || m.cd > 0 || !aimable(g, m.target) || (d > BIG_RANGE && !nook)) return;
  m.el_act = EM_BIG_ERUPT;
  m.el_t = 0;
  smoke_begin(m);
}

}  // namespace venere

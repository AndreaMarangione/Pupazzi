// The Moon (0.7): its monsters (lunar fleas, crater moles, spitters, regolith golems) and their
// mini-bosses (queen flea, giant mole, ancient golem). Their rows are in MONS (worlds/registry.cpp),
// the states they share with their drawings in worlds/luna.h; what they share with the monsters of
// the other planets is in monsters.cpp (namespace mon, monsters_int.h). The design is in
// docs/PIANO.md (Luna).
//
// Every blow of theirs is marked on the ground before it lands, and each one asks something
// different of the heroes. Whoever has been thrown up (by a mole, by the giant mole's run) has no
// control until they land: until they have been back on the ground for a moment (thrown(), a third of
// a second) no blow on the ground finds them and no mole aims its scratch at them, so that the next
// blow is always one they can see coming and get away from (never two in a row they cannot avoid).
//  - lunar flea (the swarm): it hops after its target, high and slow in the low gravity, over the
//    crevasses and the low walls (its row flies); near it, it crouches and the spot where it will
//    come down is marked: move away.
//  - crater mole (the ambush): a mound of dust that runs under the ground (nothing reaches it
//    there, Monster::under), stops under a hero and marks the circle where it springs out, throwing
//    up whoever is in it (player_launch): step out of the circle. Then it stays out: stunned at
//    first, then it scratches whoever is next to it (the sector marked first); then it dives again.
//  - spitter (the thrower): almost still, it backs off slowly from whoever comes near; from afar it
//    fills its cheeks and spits three slow stones along the line to its target, each with its red
//    circle: walk out of the circles, close in on it from a side.
//  - regolith golem (the big one): slow; near its target it raises its foot (the circle at its feet
//    fills) and stomps: the foot hurts whoever is in the circle and the shock wave runs out along the
//    ground (MK_WAVE): jump it.
// The mini-bosses are their giant, crowned versions with one move more: the queen flea's great leap
// (a big circle where it comes down, and a wave from there), the giant mole's run under the ground
// along a marked lane, the ancient golem's two waves in a row and its boulder at whoever is far. Each
// one calls its reinforcements as the Earth's do.
//
// Phases that a drawing follows keep their length in Monster::windup and count down in
// Monster::state_t (luna.h). Other fields the Moon's monsters use:
//  - fleas: Monster::pos.y is the ground under them (eased: they climb onto blocks and low walls),
//    Monster::fly the height of their body; cdx, cdz the spot of a pounce; strafe which way they
//    circle around their target while they wait to pounce again;
//  - moles: cdx the nearest they have got to their target under the ground and strafe_t the frames
//    since then; el_cd the frames still stunned out of the ground; el_t, el_yaw a scratch on its way;
//    the giant mole: el_len > 0 after a run along a lane (the next move is an ambush);
//  - spitters: cdx, cdz the middle of the row of stones; hitmask the stones still in the cheeks;
//  - golems: the ancient golem's el_t the stomps done (EM_WAVES), strafe_t the hero of its boulder.
#include "game/sim/worlds/luna.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace luna {

using namespace mon;

namespace {

// --- what the Moon's monsters share -------------------------------------------------------------------

// A blow on the ground (a pounce, a mole springing out, a foot) finds whoever has their feet on the
// ground at most this high above it, as a shock wave does (combat.cpp): jumping, it passes below.
const float GROUND_TOP = 0.3f;
const float TOSS_SPEED = 1.3f;       // whoever is thrown up is carried this fast (m/s) away from the blow
const int EL_SWARM_CAP = 8;          // the queen's swarm: only with fewer monsters than this around

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }

// Thrown up and not yet able to get out of the way: in the air without control (Player::tramp_t > 0,
// player_launch, as after a trampoline) or back on the ground for less than 20 frames (tramp_t < 0,
// counting up to 0: the margin to step away).
bool thrown(const Player& p) { return p.tramp_t != 0; }

// Height of what a flea stands on at (x, z): the ground, the top of a block, of a platform, of a low
// wall. -1 over a hole (a crevasse, a den), over the water and outside the grid: a flea never stops
// there.
float perch_at(const Game& g, float x, float z) {
  int cx, cz;
  if (!level_cell(&g.L, x, z, &cx, &cz)) return -1.0f;
  const int c = g.L.cell[cz][cx];
  if (c == C_PIT || c == C_DEN || c == C_WATER) return -1.0f;
  return fmaxf(0.0f, level_solid_top(&g.L, cx, cz));
}

// Hero j thrown up h metres by a blow at c (player_launch): carried a little away from c, towards a
// place where they come down on firm ground: never into a crevasse or against a wall (if every way
// out has one, straight up).
void toss(Game& g, int j, Vec3 c, float h) {
  const Player& p = g.pl[j];
  const float far = TOSS_SPEED * 2.0f * sqrtf(2.0f * h / grav(g));    // metres covered in the air
  const float dx = p.pos.x - c.x, dz = p.pos.z - c.z;
  const float yaw = dx * dx + dz * dz > 0.0025f ? yaw_of(dx, dz) : p.yaw + D_PI;
  static const float TURN[5] = { 0.0f, 0.7f, -0.7f, 1.4f, -1.4f };
  for (const float a : TURN) {
    const Vec3 d = dir_yaw(yaw + a);
    bool ok = true;
    for (float s = 0.3f; s < far + 0.29f && ok; s += 0.3f) {
      const float u = fminf(s, far), x = p.pos.x + d.x * u, z = p.pos.z + d.z * u;
      ok = level_body_ok(&g.L, x, z, p.pos.y, PL_R, PL_STEP, BODY_WALK) && !level_pit_near(&g.L, x, z, PL_R + 0.25f);
    }
    if (ok) {
      player_launch(g, j, h, d.x * TOSS_SPEED, d.z * TOSS_SPEED);
      return;
    }
  }
  player_launch(g, j, h, 0.0f, 0.0f);
}

// Whoever stands on the ground (GROUND_TOP) within the circle (c, r) when the blow lands: dmg, pushed
// away from c by knock, thrown up `up` metres (0: not). Returns the players in the circle as a mask
// (also those the blow did not hurt: invulnerable, behind the shield, just down from a throw), for the
// wave that may start from there and must not hit them again.
uint8_t ground_blow(Game& g, Vec3 c, float r, float dmg, float knock, float up) {
  uint8_t in = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || !p.grounded || p.pos.y > c.y + GROUND_TOP || p.pos.y < c.y - 0.5f) continue;
    if (dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    in |= (uint8_t)(1u << j);
    if (thrown(p)) continue;                              // came down into it from a throw: they could not leave it
    if (hurt_player(g, j, dmg, c, knock) && up > 0.0f) toss(g, j, c, up);
  }
  return in;
}

// The sector of radius r and half span `half` towards yaw from c: whoever stands in it, even partly
// (not who is jumping over it, nor who was thrown up and could not get out of it), takes dmg. The
// moles' scratch, marked first with MK_SWEEP.
void sector_blow(Game& g, Vec3 c, float r, float half, float yaw, float dmg, float knock) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > c.y + 0.9f || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > r + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / dl) continue;
    hurt_player(g, j, dmg, c, knock);
  }
}

// Regolith dust in a ring around p, thrown outwards at `spread` m/s.
void dust(Game& g, Vec3 p, int n, float size, float spread) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * 0.3f, 0.1f, d_sin(a) * 0.3f), PK_PUFF, PC_REGOLITH, v3(d_cos(a) * spread, 1.0f, d_sin(a) * spread), size, 26);
  }
}

// The player in play nearest to p within `reach` that is seen from there and can get away from a blow
// marked now (not thrown up: in the air, or just down; -1: none).
int nearest_hero(Game& g, Vec3 p, float reach) {
  int best = -1;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j) || !player_visible_from(g, j, p) || thrown(g.pl[j])) continue;
    const float d = dist2d(g.pl[j].pos, p);
    if (d < reach) {
      reach = d;
      best = j;
    }
  }
  return best;
}

// Frames in the air of a jump with push vy (m/s) on the planet of the map (the Moon: 2.5 times as long
// as on the Earth), and the height of a jump of T frames when `left` frames are left: a parabola with
// the planet's gravity, as high as g T^2 / 8 in the middle.
int air_frames(const Game& g, float vy) {
  const int n = (int)(2.0f * vy / grav(g) * 60.0f + 0.5f);
  return n > 2 ? n : 2;
}
float air_arc(const Game& g, int T, int left) {
  const float t = (float)(T - left) * DT, all = (float)T * DT;
  return 0.5f * grav(g) * t * (all - t);
}

// --- lunar flea and queen flea ------------------------------------------------------------------------

struct FleaKind {
  float rest;          // height of its body standing (m): the heroes' shots at 0.85 m find it
  float hop_vy;        // push of a hop (m/s): how long and how high a hop is depends on the gravity
  float pounce_d;      // within this distance of its target it crouches to pounce
  int rest_min;        // frames on the ground between two hops (plus up to 6)
};
// A pounce: frames crouched (the circle is already there), push (its time in the air), the circle where
// it comes down, the blow as a share of its damage, then the shock wave from there (radius 0: none,
// frames, share of its damage) and the frames it stays still after landing.
struct Pounce {
  int crouch;
  float vy, r, dmg_k;
  float wave_r;
  int wave_t;
  float wave_k;
  int land;
};
// Flea: hops of 0.59 s on the Moon, 0.38 m high, 2.7 m long; the pounce 0.89 s, 0.86 m high. Its circle is wider
// than the ring of a hero (0.5 m), so that one is not taken for the other.
const FleaKind FLEA_K = { 0.42f, 2.6f, 2.5f, 6 };
const Pounce FLEA_P = { 27, 3.9f, 0.8f, 1.0f, 0.0f, 0, 0.0f, 24 };
// Queen flea: bigger hops and pounces; the great leap (EM_LEAP) 1.36 s in the air, 2 m above its hops,
// at a hero 3.5 to 11 m away, every 6 seconds or so: the circle of 2 m and a wave of 4.5 m.
const FleaKind QUEEN_K = { 0.8f, 3.0f, 3.2f, 10 };
const Pounce QUEEN_P = { 33, 4.2f, 1.1f, 1.0f, 0.0f, 0, 0.0f, 30 };
const Pounce LEAP_P = { 45, 6.0f, 2.0f, 2.5f, 4.5f, 60, 1.5f, 50 };
const float LEAP_MIN = 3.5f, LEAP_MAX = 11.0f;
const int LEAP_EVERY = 360;
const int FLEA_POUNCE_CD = 70;       // after a pounce, this long before the next one (shorter at every round)
// A hop that would come down in a crevasse stretches over it, up to FLEA_STRETCH metres, in at most
// FLEA_STRETCH_T frames (faster if it must: on the Moon at most 2.2 m high).
const float FLEA_STRETCH = 6.0f;
const int FLEA_STRETCH_T = 84;
const float FLEA_CIRCLE = 1.1f;      // waiting to pounce again near its target, it hops around it at this angle

const Pounce& pounce_of(const Monster& m) { return !m.elite ? FLEA_P : (m.el_act == EM_LEAP ? LEAP_P : QUEEN_P); }

// The ground under a flea (Monster::pos.y), eased: it climbs smoothly onto a block or a low wall. Over a
// hole it keeps the last one.
void flea_ground(const Game& g, Monster& m) {
  const float p = perch_at(g, m.pos.x, m.pos.z);
  if (p >= 0.0f) m.pos.y += (p - m.pos.y) * 0.3f;
}

// A hop along (dx, dz) (unit) at spd m/s: as long as the push of its kind makes it on this planet;
// longer and higher if it would come down in a crevasse, a den or the water (over it, up to
// FLEA_STRETCH: on the Moon a big floating leap).
void hop_off(Game& g, Monster& m, const FleaKind& fk, float dx, float dz, float spd) {
  int T = air_frames(g, fk.hop_vy);
  const float s = spd * (float)T * DT;
  if (spd > 0.1f && perch_at(g, m.pos.x + dx * s, m.pos.z + dz * s) < 0.0f)
    for (float e = s + 0.25f; e <= FLEA_STRETCH; e += 0.25f)
      if (perch_at(g, m.pos.x + dx * e, m.pos.z + dz * e) >= 0.0f) {
        T = (int)(e / spd * 60.0f) + 2;
        if (T > FLEA_STRETCH_T) {
          T = FLEA_STRETCH_T;
          spd = e / ((float)(T - 2) * DT);
        }
        break;
      }
  m.vx = dx * spd;
  m.vz = dz * spd;
  m.state = FLEA_HOP;
  m.windup = m.state_t = T;
  m.sq_v += 2.5f;
  ev_sound(g, SND_FLEA_HOP, m.pos);
}

// It crouches for the pounce pk at the spot s (on firm ground): the circle where it will come down,
// filling until it lands there.
void crouch_for(Game& g, Monster& m, const Pounce& pk, Vec3 s) {
  m.state = FLEA_CROUCH;
  m.windup = m.state_t = pk.crouch;
  m.cdx = s.x;
  m.cdz = s.z;
  m.vx = m.vz = 0.0f;
  marker_new(g, MK_LOB, s, pk.r, pk.crouch + air_frames(g, pk.vy) + 2);
  m.sq_v -= 2.0f;
}

// The pounce at its target, if it is near (reach), on firm ground in this zone and with nothing in
// between for a flyer.
bool try_pounce(Game& g, Monster& m, const Pounce& pk, float reach) {
  if (m.target < 0 || m.cd > 0) return false;
  const Player& t = g.pl[m.target];
  if (!t.alive || dist2d(t.pos, m.pos) > reach || level_zone_at(&g.L, t.pos.x, t.pos.z) != g.zone) return false;
  const float y = perch_at(g, t.pos.x, t.pos.z);
  if (y < 0.0f || !walk_clear(g, m.pos, t.pos, monster_r(m) * 0.9f, true)) return false;
  crouch_for(g, m, pk, v3(t.pos.x, y, t.pos.z));
  return true;
}

// One step of a flea or of the queen (fk: its kind): it hops after its target and, near it, pounces.
void flea_step(Game& g, Monster& m, int k, const FleaKind& fk) {
  const float slow = slow_of(m);
  flea_ground(g, m);
  switch (m.state) {
    case FLEA_CROUCH: {
      move(g, m, 0.0f, 0.0f, 1.0f, false);                // only the pushes of the hits
      face_to(m, v3(m.cdx, 0.0f, m.cdz), 10.0f);
      m.fly = m.pos.y + fk.rest * 0.72f;
      if (--m.state_t > 0) return;
      // Off: straight to the marked spot, in the time its push keeps it in the air.
      const Pounce& pk = pounce_of(m);
      const int T = air_frames(g, pk.vy);
      const float dx = m.cdx - m.pos.x, dz = m.cdz - m.pos.z, d = sqrtf(dx * dx + dz * dz);
      const float spd = d / ((float)T * DT);
      m.vx = d > 0.01f ? dx / d * spd : 0.0f;
      m.vz = d > 0.01f ? dz / d * spd : 0.0f;
      m.state = FLEA_POUNCE;
      m.windup = m.state_t = T;
      m.sq_v += 3.5f;
      ev_sound(g, SND_FLEA_POUNCE, m.pos);
      return;
    }
    case FLEA_POUNCE: {
      move(g, m, m.vx, m.vz, 1.0f, false);
      --m.state_t;
      m.fly = m.pos.y + fk.rest + air_arc(g, m.windup, m.state_t);
      if (m.state_t > 0) return;
      // Down. The blow only on the marked spot (not if something stopped it on the way).
      const Pounce& pk = pounce_of(m);
      const Vec3 s = v3(m.cdx, fmaxf(0.0f, perch_at(g, m.cdx, m.cdz)), m.cdz);
      if (dist2d(m.pos, s) <= pk.r) {
        const uint8_t in = ground_blow(g, s, pk.r, m.dmg * pk.dmg_k, pk.wave_r > 0.0f ? 5.0f : 2.5f, 0.0f);
        if (pk.wave_r > 0.0f) {
          Marker* w = wave_new(g, s, pk.wave_r, pk.wave_t, m.dmg * pk.wave_k);
          if (w) w->hitmask = in;
          add_shake(g, 0.25f);
          ev_sound(g, SND_SHOCKWAVE, s);
        }
      }
      m.vx = m.vz = 0.0f;
      m.fly = m.pos.y + fk.rest * 0.8f;
      m.state = FLEA_LAND;
      m.windup = m.state_t = pk.land;
      m.sq_v -= 3.0f;
      dust(g, v3(m.pos.x, m.pos.y, m.pos.z), m.elite ? 10 : 5, m.elite ? 1.1f : 0.5f, m.elite ? 2.5f : 1.2f);
      ev_sound(g, SND_FLEA_HOP, m.pos);
      return;
    }
    case FLEA_LAND:
      move(g, m, 0.0f, 0.0f, 1.0f, false);
      m.fly = m.pos.y + fk.rest * 0.8f;
      if (--m.state_t > 0) return;
      if (m.el_act == EM_LEAP) {
        m.el_act = EM_NONE;
        m.el_cd = (int)((float)LEAP_EVERY / shoot_scale(g));
      }
      m.cd = (int)((float)FLEA_POUNCE_CD / shoot_scale(g));
      m.state = FLEA_HOP;
      m.windup = 0;
      m.state_t = 4;
      return;
    default:
      break;
  }
  // FLEA_HOP (and state 0: just out of the ground, running away, forced by the tests).
  m.state = FLEA_HOP;
  if (m.windup > 0) {                                     // in the air
    move(g, m, m.vx, m.vz, 1.0f, true);
    --m.state_t;
    m.fly = m.pos.y + fk.rest + air_arc(g, m.windup, m.state_t);
    if (m.state_t > 0) return;
    m.windup = 0;                                         // down: a moment still
    m.vx = m.vz = 0.0f;
    m.sq_v -= 1.5f;
    if (perch_at(g, m.pos.x, m.pos.z) >= 0.0f) {
      m.state_t = fk.rest_min + (int)(((unsigned)k * 7u + g.tick) % 7u);
      return;
    }
    m.state_t = 0;                                        // over a hole it never stops: off again at once
  } else {
    m.fly = m.pos.y + fk.rest;
    move(g, m, 0.0f, 0.0f, 1.0f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 5.0f);
    if (m.state_t > 0 && perch_at(g, m.pos.x, m.pos.z) >= 0.0f) {   // (one that came out of a den hops off at once)
      --m.state_t;
      return;
    }
  }
  if (perch_at(g, m.pos.x, m.pos.z) >= 0.0f && try_pounce(g, m, pounce_of(m), fk.pounce_d)) return;
  // A hop towards its target (along the monsters' paths); near it, while it waits to pounce again,
  // around it.
  const Vec3 to = goal_of(g, m);
  float dx = 0.0f, dz = 0.0f;
  steer(g, m, to, 1.0f, &dx, &dz);
  const float l = sqrtf(dx * dx + dz * dz);
  if (l < 1e-3f) {
    dx = d_sin(m.yaw);
    dz = d_cos(m.yaw);
  } else {
    dx /= l;
    dz /= l;
  }
  if (m.target >= 0 && dist2d(to, m.pos) < fk.pounce_d + 0.5f) {
    const float a = FLEA_CIRCLE * (m.strafe >= 0.0f ? 1.0f : -1.0f), c = d_cos(a), s = d_sin(a);
    const float rx = dx * c - dz * s, rz = dx * s + dz * c;
    dx = rx;
    dz = rz;
  }
  hop_off(g, m, fk, dx, dz, m.speed * slow);
}

// The queen's great leap at its target, 3.5 to 11 m away on firm ground in this zone, with nothing in
// between for a flyer (something in the way: it tries again shortly).
bool try_leap(Game& g, Monster& m) {
  if (m.target < 0) return false;
  const Player& t = g.pl[m.target];
  const float d = dist2d(t.pos, m.pos);
  if (!t.alive || d < LEAP_MIN || d > LEAP_MAX || level_zone_at(&g.L, t.pos.x, t.pos.z) != g.zone) return false;
  const float y = perch_at(g, t.pos.x, t.pos.z);
  bool wall;
  if (y < 0.0f || lane_free(g, m.pos, yaw_of(t.pos.x - m.pos.x, t.pos.z - m.pos.z), monster_r(m), d, true, &wall) < d - 0.05f) {
    m.el_cd = 20;
    return false;
  }
  m.el_act = EM_LEAP;
  m.el_t = 0;
  crouch_for(g, m, LEAP_P, v3(t.pos.x, y, t.pos.z));
  ev_sound(g, SND_FLEA_POUNCE, m.pos);
  return true;
}

// --- crater mole and giant mole -----------------------------------------------------------------------

struct MoleKind {
  float spring_r;      // the circle where it springs out
  int mark;            // frames of the circle before it springs out
  float toss;          // how high it throws whoever is in the circle (m: on the Moon 1.3 s in the air for the mole)
  float scratch_r, scratch_half, scratch_k;   // its scratch: reach, half its span, share of its damage
  int scratch_wind, scratch_cd;
  int stun, out;       // frames stunned after springing out, out of the ground in all
};
const MoleKind MOLE_K = { 1.1f, 42, 1.8f, 1.5f, 1.0f, 0.6f, 24, 50, 60, 150 };
const MoleKind GIANT_K = { 2.1f, 54, 2.4f, 2.6f, 1.2f, 0.7f, 30, 60, 60, 170 };
const float MOLE_UNDER_K = 1.15f;    // under the ground it runs this much faster than it walks
const float MOLE_NEAR = 0.9f;        // under its target within this distance: there
const int MOLE_DIVE_T = 24, MOLE_UNDER_MIN = 30, MOLE_UNDER_MAX = 420, MOLE_STALL_T = 20;
// Giant mole: its run under the ground along a lane (EM_DIG) at a hero 4 to 11 m away: the lane fills
// while it digs in, then the mound runs along it; whoever is on the ground on its way is hit and thrown
// up out of the lane. At the end it comes out, stunned for a moment.
const float DIG_MIN = 4.0f, DIG_MAX = 11.0f, DIG_SPEED = 8.5f, DIG_K = 0.9f, DIG_TOSS = 1.6f;
const int DIG_WIND = 48, DIG_STUN = 45;

const MoleKind& mole_of(const Monster& m) { return m.elite ? GIANT_K : MOLE_K; }

// Into the ground: the mound starts after its target.
void go_under(Game& g, Monster& m) {
  m.under = 1;
  m.state = MOLE_UNDER;
  m.windup = m.state_t = 0;
  m.cdx = 1e6f;
  m.strafe_t = 0;
  m.el_t = 0;
  m.vx = m.vz = 0.0f;
  dust(g, m.pos, 6, m.elite ? 1.4f : 0.8f, 1.6f);
  ev_sound(g, SND_MOLE_DIG, m.pos);
}

// Out of the ground: whoever is in the circle of radius r (0: none) takes dmg and flies up `up` metres;
// then it stays out, stunned for `stun` frames.
void spring_out(Game& g, Monster& m, float r, float dmg, float up, int stun) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  m.under = 0;
  m.state = MOLE_OUT;
  m.windup = m.state_t = mole_of(m).out;
  m.el_cd = stun;
  m.el_t = 0;
  m.vx = m.vz = 0.0f;
  if (r > 0.0f) ground_blow(g, v3(m.pos.x, 0.0f, m.pos.z), r, dmg, 0.0f, up);
  dust(g, m.pos, 12, 1.1f * es, 2.2f * es);
  burst(g, m.pos + v3(0, 0.4f * es, 0), m.elite ? 14 : 8, PC_BASALT, 3.5f * es);
  add_shake(g, m.elite ? 0.22f : 0.08f);
  ev_sound(g, SND_MOLE_OUT, m.pos);
  m.sq_v += 4.0f;
}

// The giant mole's run, from the end of its time out of the ground: its target 4 to 11 m away with a
// free lane for its size (not after another run: an ambush first).
bool try_dig(Game& g, Monster& m) {
  if (m.target < 0 || m.el_len > 0.0f) return false;
  const Vec3 to = g.pl[m.target].pos;
  const float r = monster_r(m), d = dist2d(to, m.pos);
  if (d < DIG_MIN || d > DIG_MAX) return false;
  const float yaw = yaw_of(to.x - m.pos.x, to.z - m.pos.z);
  bool wall;
  const float free = lane_free(g, m.pos, yaw, r, DIG_MAX + 3.0f, false, &wall);
  if (free < d - (r + PL_R + 0.3f) || free < 3.0f) return false;
  lane_begin(g, m, yaw, fminf(free, d + 3.0f), DIG_SPEED, DIG_WIND, false);
  m.el_act = EM_DIG;
  m.el_t = 0;
  m.state = MOLE_DIVE;
  m.windup = m.state_t = DIG_WIND;
  ev_sound(g, SND_MOLE_DIG, m.pos);
  return true;
}

// The giant mole along its lane, under the ground: whoever is on the ground on its way (once) is hit
// and thrown up, out of the lane on their side. True when the run is over.
bool dig_run(Game& g, Monster& m) {
  const float r = monster_r(m), spd = DIG_SPEED * elite_slow(m);
  const Vec3 d = dir_yaw(m.el_yaw);
  m.vx = d.x * spd;
  m.vz = d.z * spd;
  const float moved = move(g, m, m.vx, m.vz, 1.0f, false);
  m.el_run += moved;
  m.el_t++;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || !p.grounded || p.pos.y > GROUND_TOP || thrown(p)) continue;
    if (dist2d(p.pos, m.pos) > r + PL_R + 0.15f) continue;
    m.hitmask |= (uint8_t)(1u << j);
    const float side = (p.pos.x - m.pos.x) * d.z - (p.pos.z - m.pos.z) * d.x;
    const Vec3 from = p.pos - (side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x));
    if (hurt_player(g, j, m.dmg * DIG_K, from, 0.0f)) toss(g, j, from, DIG_TOSS);
    add_shake(g, 0.12f);
  }
  if ((m.el_t & 1) == 0) puff(g, m.pos + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(-d.x * 2.0f, 1.6f, -d.z * 2.0f), 1.3f, 22);
  if ((m.el_t % 12) == 0) ev_sound(g, SND_MOLE_DIG, m.pos);
  return moved < spd * DT * 0.4f || m.el_run >= m.el_len - 1e-3f;
}

// One step of a mole or of the giant mole (except the giant mole's run along its lane).
void mole_step(Game& g, Monster& m, int k) {
  const MoleKind& mk = mole_of(m);
  const float slow = slow_of(m);
  switch (m.state) {
    case MOLE_UNDER: {
      const Vec3 to = goal_of(g, m);
      float dvx = 0.0f, dvz = 0.0f;
      if (m.elite) elite_steer(g, m, to, m.speed * MOLE_UNDER_K * slow, &dvx, &dvz);
      else steer(g, m, to, m.speed * MOLE_UNDER_K * slow, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      if (((g.tick + (unsigned)k) % 5u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_REGOLITH, v3(0, 0.7f, 0), m.elite ? 1.3f : 0.7f, 18);
      if (((g.tick + (unsigned)k) % 45u) == 0u) ev_sound(g, SND_MOLE_DIG, m.pos);
      // Under its target, or as near as it gets (it has not got nearer for a while, within its circle):
      // it stops and marks where it springs out. After MOLE_UNDER_MAX frames, wherever it is.
      const float d = dist2d(to, m.pos), near = m.elite ? monster_r(m) + PL_R + 0.25f : MOLE_NEAR;
      if (d < m.cdx - 0.05f) {
        m.cdx = d;
        m.strafe_t = 0;
      } else {
        m.strafe_t++;
      }
      const bool there = m.target >= 0 && m.state_t >= MOLE_UNDER_MIN && (d < near || (d < mk.spring_r - 0.2f && m.strafe_t >= MOLE_STALL_T));
      if (++m.state_t < MOLE_UNDER_MAX && !there) return;
      m.state = MOLE_MARK;
      m.windup = m.state_t = mk.mark;
      m.vx = m.vz = 0.0f;
      marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), mk.spring_r, mk.mark + 2);
      ev_sound(g, SND_MOLE_DIG, m.pos);
      return;
    }
    case MOLE_MARK:
      move(g, m, 0.0f, 0.0f, 1.0f, false);
      if ((m.state_t & 3) == 0) {                         // the ground trembles and smokes over it
        const float a = (float)m.state_t * 1.7f, rr = mk.spring_r * 0.5f;
        puff(g, m.pos + v3(d_cos(a) * rr, 0.1f, d_sin(a) * rr), PK_PUFF, PC_REGOLITH, v3(0, 1.2f, 0), m.elite ? 1.0f : 0.6f, 16);
      }
      if (--m.state_t > 0) return;
      spring_out(g, m, mk.spring_r, m.dmg, mk.toss, mk.stun);
      return;
    case MOLE_OUT: {
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.state_t > 0) m.state_t--;
      if (m.el_cd > 0) {                                  // stunned
        m.el_cd--;
        return;
      }
      if (m.el_t > 0) {                                   // the scratch on its way
        face_yaw(m, m.el_yaw, 10.0f);
        if (++m.el_t <= mk.scratch_wind) return;
        m.yaw = m.el_yaw;
        sector_blow(g, v3(m.pos.x, 0.0f, m.pos.z), mk.scratch_r, mk.scratch_half, m.el_yaw, m.dmg * mk.scratch_k, 6.0f);
        burst(g, m.pos + dir_yaw(m.el_yaw) * (mk.scratch_r * 0.6f) + v3(0, 0.4f, 0), 5, PC_REGOLITH, 2.5f);
        ev_sound(g, SND_SLASH, m.pos);
        m.el_t = 0;
        m.cd = mk.scratch_cd;
        m.sq_v -= 2.0f;
        return;
      }
      // Someone next to it, and time for a scratch before diving: the sector is marked first.
      const int j = nearest_hero(g, m.pos, mk.scratch_r + PL_R);
      if (j >= 0 && m.cd == 0 && m.state_t > mk.scratch_wind / 2) {
        m.el_t = 1;
        m.el_yaw = yaw_of(g.pl[j].pos.x - m.pos.x, g.pl[j].pos.z - m.pos.z);
        Marker* s = marker_new(g, MK_SWEEP, v3(m.pos.x, 0.0f, m.pos.z), mk.scratch_r, mk.scratch_wind + 8);
        if (s) {
          s->yaw = m.el_yaw;
          s->len = mk.scratch_half;
          s->fire_at = mk.scratch_wind;
        }
        return;
      }
      if (j >= 0) face_to(m, g.pl[j].pos, 4.0f);
      if (m.state_t > 0) return;
      // Time is up. The giant mole, in turn with its ambush, runs under the ground along a lane at its
      // target (EM_DIG) if it can; otherwise (and the next time after a run) the ambush.
      if (m.elite) {
        if (try_dig(g, m)) return;
        m.el_len = 0.0f;                                  // an ambush: the next time a run may come
      }
      m.state = MOLE_DIVE;                                // back under the ground
      m.windup = m.state_t = MOLE_DIVE_T;
      return;
    }
    case MOLE_DIVE:
      move(g, m, 0.0f, 0.0f, 1.0f, false);
      if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.4f, 0), m.elite ? 1.2f : 0.7f, 18);
      if (--m.state_t > 0) return;
      go_under(g, m);
      return;
    default:                                              // just out of the ground (it arrives as a mound), forced
      go_under(g, m);
      return;
  }
}

// --- spitter ----------------------------------------------------------------------------------------

const float SPIT_FAR = 10.5f, SPIT_MIN = 3.2f, SPIT_NEAR = 5.5f;
const float SPIT_STONE_R = 1.0f, SPIT_STONE_T = 1.15f;   // its stones: the red circle; the flight on the Earth (1.8 s on the Moon)
const float SPIT_ROW = 1.8f;         // the three stones along the line to the target, this far apart
const float SPIT_LEAD = 0.25f;       // aimed where the target is going: its speed times this share of the flight
const int SPIT_LOAD_T = 40, SPIT_GAP = 14, SPIT_REST = 150, SPIT_RECOIL = 20;

// Is a stone's landing point good: on the ground or on something one stands on, not on a wall, a tree,
// a rock (where it would land higher and short of its circle)?
bool stone_spot_ok(const Game& g, Vec3 p) {
  int cx, cz;
  return level_cell(&g.L, p.x, p.z, &cx, &cz) && g.L.zone[cz][cx] == g.zone && level_walk_top(&g.L, cx, cz) < FLY_H;
}

// The next of the three stones: near, middle, far along the line from the spitter to the middle of the
// row (Monster::cdx, cdz); if that spot is no good, a little nearer to the middle.
void spit_stone(Game& g, Monster& m) {
  const int n = 3 - (int)m.hitmask;                       // 0 near, 1 middle, 2 far
  const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
  const float dx = c.x - m.pos.x, dz = c.z - m.pos.z, d = fmaxf(sqrtf(dx * dx + dz * dz), 1e-3f);
  float off = SPIT_ROW * (float)(n - 1);
  Vec3 dest = c + v3(dx / d, 0.0f, dz / d) * off;
  while (!stone_spot_ok(g, dest) && fabsf(off) > 0.05f) {
    off -= off > 0.0f ? fminf(off, 0.3f) : fmaxf(off, -0.3f);
    dest = c + v3(dx / d, 0.0f, dz / d) * off;
  }
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  const Vec3 from = m.pos + dir_yaw(m.yaw) * (0.42f * es) + v3(0, 0.62f * es, 0);
  lob(g, SK_STONE, -1, from, dest, SPIT_STONE_T, m.dmg, SPIT_STONE_R, SPIT_STONE_R);
  ev_sound(g, SND_SPIT, m.pos);
  m.sq_v -= 1.4f;
}

// --- regolith golem and ancient golem ---------------------------------------------------------------------

const float GOLEM_STOMP_D = 3.6f, GOLEM_FOOT_R = 1.5f, GOLEM_WAVE_R = 5.0f;
const float GOLEM_WAVE_DMG = 22.0f;  // the shock wave of a golem of round 1 (its foot: the row's damage)
const int GOLEM_RAISE_T = 48, GOLEM_REST_T = 36, GOLEM_WAVE_T = 75, GOLEM_CD = 110;
// Ancient golem: two stomps in a row (the first foot 0.9 s, the second 0.6 s after it), waves of 6.5 m;
// from afar (7 to 16 m) a boulder at the farthest hero it sees, held over its head before the throw.
const float ANCIENT_STOMP_D = 4.8f, ANCIENT_WAVE_R = 6.5f, ANCIENT_WAVE_K = 0.6f;
const int ANCIENT_RAISE1 = 54, ANCIENT_RAISE2 = 36, ANCIENT_REST = 50, ANCIENT_WAVE_T = 80, ANCIENT_CD = 100;
const float BOULDER_MIN = 7.0f, BOULDER_MAX = 16.0f, BOULDER_R = 1.8f, BOULDER_T = 1.4f, BOULDER_K = 0.9f, BOULDER_LEAD = 0.3f;
const int BOULDER_LIFT = 42, BOULDER_REST = 30, BOULDER_EVERY = 240;

float foot_r(const Monster& m) { return m.elite ? monster_r(m) + 1.3f : GOLEM_FOOT_R; }

// It raises its foot: the circle at its feet fills for `frames`.
void raise_foot(Game& g, Monster& m, int frames) {
  m.state = GOLEM_RAISE;
  m.windup = m.state_t = frames;
  m.vx = m.vz = 0.0f;
  marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), foot_r(m), frames + 2);
  m.sq_v += 1.0f;
}

// The stomp: whoever is on the ground in the circle at its feet takes the blow of the foot, and the
// shock wave runs out from there (MK_WAVE: it does not hit again those the foot has hit).
void stomp(Game& g, Monster& m, float wave_r, int wave_t, float wave_dmg) {
  const Vec3 c = v3(m.pos.x, 0.0f, m.pos.z);
  const uint8_t in = ground_blow(g, c, foot_r(m), m.dmg, 7.0f, 0.0f);
  Marker* w = wave_new(g, c, wave_r, wave_t, wave_dmg);
  if (w) w->hitmask = in;
  dust(g, c, m.elite ? 14 : 10, m.elite ? 1.5f : 1.1f, 3.5f);
  burst(g, c + v3(0, 0.3f, 0), 6, PC_BASALT, 3.0f);
  add_shake(g, m.elite ? 0.3f : 0.18f);
  ev_sound(g, SND_GOLEM_STOMP, m.pos);
  ev_sound(g, SND_SHOCKWAVE, m.pos);
  m.sq_v -= 3.0f;
}

// The farthest hero in play that it sees, 7 to 16 m away and in its zone (-1: none).
int boulder_target(Game& g, const Monster& m) {
  int best = -1;
  float bd = BOULDER_MIN;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || !player_visible_from(g, j, m.pos) || level_zone_at(&g.L, p.pos.x, p.pos.z) != g.zone) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > bd && d <= BOULDER_MAX) {
      bd = d;
      best = j;
    }
  }
  return best;
}

void throw_boulder(Game& g, Monster& m) {
  const int j = m.strafe_t;
  if (j < 0 || j >= MAX_PLAYERS || !in_play(g, j)) return;
  const Player& t = g.pl[j];
  const float lead = lob_time(g, BOULDER_T) * BOULDER_LEAD;
  Vec3 dest = v3(t.pos.x + t.vx * lead, 0.0f, t.pos.z + t.vz * lead);
  if (!stone_spot_ok(g, dest)) dest = v3(t.pos.x, 0.0f, t.pos.z);
  const Vec3 from = m.pos + dir_yaw(m.yaw) * (0.2f * ELITE_SCALE) + v3(0, monster_h(m) * 1.05f, 0);
  lob(g, SK_STONE, -1, from, dest, BOULDER_T, m.dmg * BOULDER_K, BOULDER_R, BOULDER_R);
  ev_sound(g, SND_BOULDER, m.pos);
  m.sq_v -= 2.5f;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

void flea(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  flea_step(g, m, k, FLEA_K);
}

void mole(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  mole_step(g, m, k);
}

void spitter(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float slow = slow_of(m);
  switch (m.state) {
    case SPIT_LOAD: {
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
      if (--m.state_t > 0) return;
      // The row: its middle where the target is going (within range), along the line from here.
      Vec3 c = v3(m.cdx, 0.0f, m.cdz);
      if (m.target >= 0) {
        const Player& t = g.pl[m.target];
        const float lead = lob_time(g, SPIT_STONE_T) * SPIT_LEAD;
        c = v3(t.pos.x + t.vx * lead, 0.0f, t.pos.z + t.vz * lead);
        if (!stone_spot_ok(g, c)) c = v3(t.pos.x, 0.0f, t.pos.z);
      }
      const float dx = c.x - m.pos.x, dz = c.z - m.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d > SPIT_FAR) c = v3(m.pos.x + dx / d * SPIT_FAR, 0.0f, m.pos.z + dz / d * SPIT_FAR);
      m.cdx = c.x;
      m.cdz = c.z;
      m.state = SPIT_THROW;
      m.hitmask = 3;
      m.windup = SPIT_GAP;
      m.state_t = 1;
      return;
    }
    case SPIT_THROW:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      face_to(m, v3(m.cdx, 0.0f, m.cdz), 12.0f);
      if (--m.state_t > 0) return;
      spit_stone(g, m);
      if (--m.hitmask > 0) {
        m.windup = m.state_t = SPIT_GAP;
        return;
      }
      m.state = SPIT_KEEP;
      m.windup = m.state_t = SPIT_RECOIL;
      m.cd = (int)((float)(SPIT_REST + (k * 13) % 40) / shoot_scale(g));
      return;
    default:
      break;
  }
  // SPIT_KEEP (and state 0): at its distance, almost still; it backs off slowly from whoever comes near.
  m.state = SPIT_KEEP;
  if (m.state_t > 0) m.state_t--;                         // (the recoil of the last spit)
  float dvx = 0.0f, dvz = 0.0f;
  const float spd = m.speed * slow;
  if (m.target >= 0) {
    const Player& t = g.pl[m.target];
    const float d = dist2d(t.pos, m.pos);
    if (--m.los_t <= 0) {
      m.los_t = 6;
      m.los = !level_blocked(&g.L, m.pos + v3(0, 1.3f, 0), player_chest(t));
    }
    if (m.los && d <= SPIT_FAR + 2.0f) {
      const float ux = (t.pos.x - m.pos.x) / fmaxf(d, 1e-3f), uz = (t.pos.z - m.pos.z) / fmaxf(d, 1e-3f);
      if (d < SPIT_NEAR) {                                // too close: it backs off, slowly
        dvx = -ux * spd * 0.6f;
        dvz = -uz * spd * 0.6f;
      } else if (d > SPIT_FAR - 0.5f) {                   // at the edge of its range: a step nearer ((1.0) round what is in between)
        steer(g, m, t.pos, spd * 0.5f, &dvx, &dvz);
      }
      move(g, m, dvx, dvz, 0.12f, false);
      face_to(m, t.pos, 5.0f);
      if (m.cd == 0 && d >= SPIT_MIN && d <= SPIT_FAR) {
        m.state = SPIT_LOAD;
        m.windup = m.state_t = SPIT_LOAD_T;
        m.cdx = t.pos.x;
        m.cdz = t.pos.z;
        m.reveal = SPIT_LOAD_T + 60;
      }
      return;
    }
  }
  steer(g, m, goal_of(g, m), spd * 0.85f, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
}

void golem(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  switch (m.state) {
    case GOLEM_RAISE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 2.5f);
      if (--m.state_t > 0) return;
      stomp(g, m, GOLEM_WAVE_R, GOLEM_WAVE_T, m.dmg * (GOLEM_WAVE_DMG / MONS[MO_GOLEM].dmg));
      m.state = GOLEM_STOMP;
      m.windup = m.state_t = GOLEM_REST_T;
      return;
    case GOLEM_STOMP:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = GOLEM_WALK;
      m.cd = (int)((float)GOLEM_CD / shoot_scale(g));
      return;
    default:
      break;
  }
  // GOLEM_WALK (and state 0): slowly after its target; whoever touches it is hurt.
  m.state = GOLEM_WALK;
  const float slow = slow_of(m);
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R + 0.1f) steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.12f, true);
  touch_damage(g, m, m.dmg * 0.5f, 6.0f, 60);
  if (m.target >= 0 && m.cd == 0 && d < GOLEM_STOMP_D) raise_foot(g, m, GOLEM_RAISE_T);
}

// --- mini-bosses ---------------------------------------------------------------------------------------

// Queen flea: it flies (crevasses, low walls, everything lower than FLY_H under it) and hops and pounces
// like the fleas, bigger; every 6 seconds or so the great leap (EM_LEAP). Every ten seconds four fleas
// around it, if fewer than eight monsters are in the zone.
void flea_queen(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  if (--m.el_swarm <= 0) {
    m.el_swarm = ELITE_SWARM_EVERY;
    if (count_monsters(g) < EL_SWARM_CAP) elite_call(g, m, MO_PULCE, 4, true);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_LEAP) m.el_t++;
  const bool ready = m.state == FLEA_HOP && m.windup == 0 && m.state_t <= 0 && m.el_act == EM_NONE;
  if (ready && m.el_cd == 0 && perch_at(g, m.pos.x, m.pos.z) >= 0.0f && try_leap(g, m)) return;
  flea_step(g, m, k, QUEEN_K);
}

// Giant mole: the moles' ambush with a bigger circle (2.1 m) and, in turn with it, the run under the
// ground along a marked lane (EM_DIG). At half health, once, three moles.
void giant_mole(Game& g, Monster& m, int k) {
  elite_target(g, m, k);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_TALPA, 3, false);
  }
  if (m.el_act == EM_DIG) {
    if (m.state == MOLE_DIVE) {                           // digging in while the lane fills
      face_yaw(m, m.el_yaw, 8.0f);
      move(g, m, 0.0f, 0.0f, 1.0f, false);
      if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(-d_sin(m.el_yaw), 1.5f, -d_cos(m.el_yaw)), 1.2f, 18);
      if (--m.state_t > 0) return;
      m.yaw = m.el_yaw;
      m.under = 1;
      m.state = MOLE_UNDER;
      m.windup = m.state_t = 0;
      m.el_t = 0;
      dust(g, m.pos, 8, 1.4f, 1.8f);
      return;
    }
    if (!dig_run(g, m)) return;
    lane_marks_off(g);
    m.el_act = EM_NONE;
    spring_out(g, m, 0.0f, 0.0f, 0.0f, DIG_STUN);
    return;
  }
  if (m.state == 0) {                                     // just arrived (or forced): out for a moment, then its moves
    m.state = MOLE_OUT;
    m.windup = m.state_t = 45;
    m.el_cd = m.el_t = 0;
    m.el_len = 0.0f;
  }
  mole_step(g, m, k);                                     // (at the end of its time out: the run, mole_step)
}

// Ancient golem: on foot after its target; near it two stomps in a row (EM_WAVES: two circles at its
// feet, two waves); from afar a boulder (EM_BOULDER, a stone with a bigger circle) at the farthest hero.
// At 2/3 and at 1/3 of its health two spitters.
void ancient_golem(Game& g, Monster& m, int k) {
  const float r = monster_r(m), slow = elite_slow(m);
  elite_target(g, m, k);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    elite_call(g, m, MO_SPUTASASSI, 2 * (third - m.calls), false);
    m.calls = (uint8_t)third;
  }
  if (m.el_cd > 0) m.el_cd--;
  switch (m.state) {
    case GOLEM_RAISE:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.el_act == EM_BOULDER) {
        const int j = m.strafe_t;
        if (j >= 0 && j < MAX_PLAYERS && in_play(g, j)) face_to(m, g.pl[j].pos, 4.0f);
      } else if (m.target >= 0) {
        face_to(m, g.pl[m.target].pos, 2.0f);
      }
      if (--m.state_t > 0) return;
      if (m.el_act == EM_BOULDER) {
        throw_boulder(g, m);
        m.el_cd = (int)((float)BOULDER_EVERY / shoot_scale(g));
        m.state = GOLEM_STOMP;
        m.windup = m.state_t = BOULDER_REST;
        return;
      }
      stomp(g, m, ANCIENT_WAVE_R, ANCIENT_WAVE_T, m.dmg * ANCIENT_WAVE_K);
      if (++m.el_t < 2) {                                 // the other foot
        raise_foot(g, m, ANCIENT_RAISE2);
        return;
      }
      m.state = GOLEM_STOMP;
      m.windup = m.state_t = ANCIENT_REST;
      return;
    case GOLEM_STOMP:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return;
      m.state = GOLEM_WALK;
      m.el_act = EM_NONE;
      m.cd = (int)((float)ANCIENT_CD / shoot_scale(g));
      return;
    default:
      break;
  }
  m.state = GOLEM_WALK;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R + 0.1f) elite_steer(g, m, to, m.speed * slow, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.12f, true);
  touch_damage(g, m, m.dmg * 0.5f, 7.0f, 60);
  if (m.target < 0 || m.cd > 0) return;
  if (d < ANCIENT_STOMP_D) {
    m.el_act = EM_WAVES;
    m.el_t = 0;
    raise_foot(g, m, ANCIENT_RAISE1);
    return;
  }
  const int j = m.el_cd == 0 ? boulder_target(g, m) : -1;
  if (j >= 0) {
    m.el_act = EM_BOULDER;
    m.el_t = 0;
    m.strafe_t = j;
    m.state = GOLEM_RAISE;
    m.windup = m.state_t = BOULDER_LIFT;
    m.vx = m.vz = 0.0f;
    burst(g, m.pos + dir_yaw(m.yaw) * 0.8f + v3(0, 0.2f, 0), 8, PC_BASALT, 3.0f);   // it tears the boulder out of the ground
  }
}

}  // namespace luna

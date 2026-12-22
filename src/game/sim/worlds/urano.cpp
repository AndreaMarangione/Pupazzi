// Uranus (0.13): its monsters (frost wolves, snowballing penguins, frost bats, methane walruses) and their mini-bosses (the leader of
// the pack, the penguin king, the great walrus). Their rows are in MONS (worlds/registry.cpp), the states and the numbers they share
// with their drawings in worlds/urano.h; what they share with the monsters of the other planets in monsters.cpp (namespace mon) and
// in worlds/blows.h (namespace blow: every blow marked before it comes, one at a time on the same hero, none at who is in the air).
// The slick ice and the heroes closed in it are in worlds/urano_gelo.cpp. The design is in docs/PIANO.md (Urano).
//
//  - frost wolf (the fast one): the pack closes round its hero, every wolf on its own side; then one crouches, its lane marked, and
//    leaps along it. With at least two more around it howls, and for five seconds they all run faster: strike it while it howls and
//    it falls silent.
//  - snowballing penguin (the shooter): from 5 to 10 m it throws three snowballs side by side, one after the other, on three marked
//    circles: whoever is caught goes slower for a while. When somebody comes near it throws itself on its belly and slips away.
//  - frost bats (the swarm): a curtain that sways in front of their hero; one at a time swoops along a marked lane, bites (a little
//    slower for a second) and flies up out of reach before it comes back.
//  - methane walrus (the big one): slow; near, its tusks come down on a marked circle; farther off it throws itself on its belly
//    and slides along a marked lane, leaving slick ice behind it. Against a wall it stays dazed two seconds and takes half more.
// All of them have claws: the slick ice does not make them slide, unless somebody pushes them (mon::move).
// The mini-bosses are their giant versions with one move more: the leader leaps three times in a row, then stands out of breath (it
// calls two wolves at 2/3 and at 1/3); the penguin king pushes a giant snowball that rolls along a lane and grows, or throws five
// snowballs in a row, and slips away from whoever comes near (it calls four bats at 2/3 and at 1/3); the great walrus slides and
// bounces twice, dazed only if the last stretch ends against something, and its tusks raise a wave to jump (it calls two penguins
// at half health).
//
// Fields of Monster they use:
//  - wolves: strafe_t the frames in which they still run faster; el_cd the frames before they may howl again; el_len, while they
//    howl, the health they had when they began; el_yaw, el_len, el_run, hitmask the leap (mon::charge_*);
//  - penguins: chain[0..2] where the snowballs of the volley go, el_swarm those thrown; el_yaw the way it slips;
//    strafe_t the frames they still look for a place their snowballs fly from freely; the king's nchain: 0 the giant snowball is next;
//  - bats: strafe their side of the curtain; chain[0], el_yaw, el_len, el_run the lane of the swoop;
//  - walruses: chain[0] the middle of the tusks; el_* the slide; el_fan[0] the metres at the last patch of ice left behind; the great
//    one's slide: chain[], nchain its corners, el_swarm the stretch in progress, el_fan[1] 1 when it ends against something.
#include "game/sim/worlds/urano.h"
#include "game/sim/worlds/blows.h"
#include "platform/plat.h"

namespace urano {

using namespace mon;
using namespace blow;

int bounce_path(Game& g, Vec3 from, float yaw, float r, float len, int bounces, Vec3* out, bool* wall) {
  Vec3 at = v3(from.x, 0.0f, from.z), d = dir_yaw(yaw);
  int n = 0;
  out[0] = at;
  *wall = false;
  float left = len;
  while (n < 3) {
    bool w = false;
    const float l = lane_free(g, at, yaw_of(d.x, d.z), r, left, false, &w);
    if (l < LEG_LEAST && n > 0) break;
    at = at + d * l;
    out[++n] = at;
    left -= l;
    *wall = w;
    if (!w || n > bounces || left < LEG_LEAST) break;
    // Which way did it come up against it: a step more along x alone, along z alone. In a corner it goes back the way it came.
    const bool sx = !fits(g, at.x + d.x * 0.25f, at.z, r), sz = !fits(g, at.x, at.z + d.z * 0.25f, r);
    if (sx || !sz) d.x = -d.x;
    if (sz || !sx) d.z = -d.z;
  }
  return n;
}

namespace {

const int SWARM_CAP = 11;                 // the reinforcements of a mini-boss: only with fewer monsters than this around
const float LEAP_TOP = 0.55f, LEAP_SIDE = 6.0f, WOLF_TOUCH_K = 0.35f;
const int WOLF_CD = 130, WOLF_REST_T = 26, LEADER_CD = 150;

// --- the wolves -----------------------------------------------------------------------------------------------------------

bool pack(const Monster& m) { return m.alive && m.type == MO_LUPO && m.rise == 0 && m.flee == 0; }

// Its side of the ring round its target: the wolves on the same hero share the circle evenly, from where the first of them is.
Vec3 pack_place(const Game& g, const Monster& m, int k, Vec3 to, float ring) {
  int n = 0, rank = 0, lead = -1;
  for (int q = 0; q < MAX_MONSTERS; ++q) {
    if (!pack(g.mo[q]) || g.mo[q].target != m.target) continue;
    if (lead < 0) lead = q;
    if (q < k) rank++;
    n++;
  }
  const Monster& first = g.mo[lead >= 0 ? lead : k];
  const float base = yaw_of(first.pos.x - to.x, first.pos.z - to.z);
  return to + dir_yaw(base + D_TWO_PI * (float)rank / (float)(n > 0 ? n : 1)) * ring;
}

// The lane of a move that is over goes at once: it is not over whoever the next one aims at.
void lane_over(Game& g, const Monster& m) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].yaw == m.el_yaw) g.mk[i].alive = false;
}

// The leap towards hero j: its lane marked (through them, as far as it can go), if it reaches them and lies over nobody already
// under another blow.
bool begin_leap(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), half = monster_r(m) + 0.15f, more = m.elite ? 2.0f : 0.0f;
  bool wall;
  const float len = charge_len(g, m, yaw, LEAP_LEN + more, &wall);
  if (len < d - half || !clear_of_blows(g, m.pos, yaw, len, half)) return false;
  charge_begin(g, m, yaw, len, LEAP_SPEED, LEAP_WIND, wall);
  m.hitmask = 0;
  m.yaw = yaw;
  m.vx = m.vz = 0.0f;
  m.sq_v -= 2.4f;
  phase(m, WOLF_CROUCH, LEAP_WIND);
  ev_sound(g, SND_WOLF_CROUCH, m.pos);
  return true;
}

// One step of a leap already begun; true while it lasts.
bool leap_step(Game& g, Monster& m, float dmg) {
  if (m.state == WOLF_CROUCH) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw, 12.0f);
    if (--m.state_t > 0) return true;
    m.yaw = m.el_yaw;
    m.hitmask = spared(g);
    phase(m, WOLF_LEAP, (int)(m.el_len / LEAP_SPEED * 60.0f) + 12);
    m.sq_v += 3.0f;
    ev_sound(g, SND_WOLF_LEAP, m.pos);
    return true;
  }
  if (m.state != WOLF_LEAP) return false;
  const int r = charge_run(g, m, LEAP_SPEED, dmg, LEAP_TOP, LEAP_SIDE);
  if (r == CHARGE_RUN && --m.state_t > 0) return true;
  lane_over(g, m);
  puff(g, m.pos + v3(0, 0.08f, 0), PK_SNOW, PC_SNOW, v3(0, 0.7f, 0), 0.8f, 16);
  m.sq_v -= 2.5f;
  return false;
}

// --- the snowballs of the penguins -----------------------------------------------------------------------------------------

// A snowball lobbed from m onto dest (SK_SNOWBALL: its circle marked by lob).
bool snowball(Game& g, Monster& m, Vec3 dest, float dmg) {
  const Vec3 from = m.pos + dir_yaw(m.yaw) * (monster_r(m) * 0.7f) + v3(0, monster_h(m) * 0.8f, 0);
  if (!lob(g, SK_SNOWBALL, -1, from, dest, BALL_T, dmg, BALL_R, BALL_R)) return false;
  ev_sound(g, SND_SNOWBALL, m.pos);
  m.sq_v += 1.6f;
  return true;
}

// Does a snowball thrown from m at p fly over all that is between them (a hero right behind a high wall is in its shelter)?
bool arc_free(Game& g, const Monster& m, Vec3 p) {
  const Vec3 from = m.pos + v3(0, monster_h(m) * 0.8f, 0);
  const float T = lob_time(g, BALL_T), vy = (0.0f - from.y + 0.5f * grav(g) * T * T) / T;
  for (int k = 1; k < 18; ++k) {
    const float t = T * (float)k / 18.0f, y = from.y + vy * t - 0.5f * grav(g) * t * t;
    const float x = from.x + (p.x - from.x) * (float)k / 18.0f, z = from.z + (p.z - from.z) * (float)k / 18.0f;
    if (y < 3.5f && y < level_top_at(&g.L, x, z) + 0.05f) return false;
  }
  return true;
}

// May a snowball go to p: on the ground of the zone, out of the holes?
bool ball_ok(const Game& g, Vec3 p) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && !level_hole_at(&g.L, p.x, p.z) && level_top_at(&g.L, p.x, p.z) < 1.05f;
}

// Where the three snowballs of a volley at p go: at them, then one on each side, across the way they come from.
void aim_volley(Monster& m, Vec3 p) {
  const Vec3 d = dir_yaw(yaw_to(m, p)), s = v3(d.z, 0.0f, -d.x) * BALL_SIDE;
  m.chain[0] = v3(p.x, 0.0f, p.z);
  m.chain[1] = m.chain[0] + s;
  m.chain[2] = m.chain[0] - s;
}

// Away from whoever is at `from`, where there is room (16 ways: the one that leaves them the most): its yaw; false: none.
bool way_off(Game& g, const Monster& m, Vec3 from, float len, float* yaw) {
  const float r = monster_r(m);
  float best = 0.0f;
  for (int a = 0; a < 16; ++a) {
    const float y = (float)a * (D_PI / 8.0f);
    const Vec3 d = dir_yaw(y);
    bool wall;
    const float l = lane_free(g, m.pos, y, r, len, false, &wall);
    const float gain = dist2d(m.pos + d * l, from) - dist2d(m.pos, from);
    if (l < 1.5f || gain <= best) continue;
    best = gain;
    *yaw = y;
  }
  return best > 1.0f;
}

// Slipping away on its belly along el_yaw; true while it lasts.
bool belly_step(Game& g, Monster& m) {
  const Vec3 d = dir_yaw(m.el_yaw);
  const float v = BELLY_SPEED * clampf((float)m.state_t / 14.0f, 0.2f, 1.0f);
  m.yaw = m.el_yaw;
  const float moved = move(g, m, d.x * v, d.z * v, 0.6f, false);
  if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.08f, 0), PK_SNOW, PC_SNOW, v3(0, 0.6f, 0), 0.6f, 14);
  return --m.state_t > 0 && moved > 0.01f;
}

// --- the walruses -------------------------------------------------------------------------------------------------------------

const float WAL_TOUCH_K = 0.45f, TUSK_KNOCK = 6.0f, SLIDE_SIDE = 9.0f, SLIDE_TOP = 0.4f, TUSK_WAVE_K = 0.6f;
const int WAL_CD = 150, WAL_REST_T = 36, GREAT_CD = 150;

bool begin_tusks(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t), kr = m.elite ? 1.3f : 1.0f;
  const int wind = TUSK_T + (slips(g, j) ? ICE_MORE : 0) + (m.elite ? 8 : 0);
  const Vec3 c = m.pos + dir_yaw(yaw) * (TUSK_AHEAD * kr);
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (in_play(g, i) && dist2d(g.pl[i].pos, c) < TUSK_R * kr + PL_R && !walks_out(g, i, c, yaw, 0.0f, 0.0f, 0.0f, wind, TUSK_R * kr)) return false;
  marker_new(g, MK_LOB, v3(c.x, 0.0f, c.z), TUSK_R * kr, wind + 2);
  m.chain[0] = v3(c.x, 0.0f, c.z);
  m.el_yaw = m.yaw = yaw;
  m.vx = m.vz = 0.0f;
  phase(m, WAL_TUSKS, wind);
  ev_sound(g, SND_WALRUS, m.pos);
  return true;
}

bool tusks_step(Game& g, Monster& m, float dmg) {
  if (m.state != WAL_TUSKS) return false;
  brace(m);
  move(g, m, 0.0f, 0.0f, 0.4f, false);
  face_yaw(m, m.el_yaw, 8.0f);
  if (--m.state_t > 0) return true;
  const Vec3 c = m.chain[0];
  const float r = TUSK_R * (m.elite ? 1.3f : 1.0f);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > 0.6f || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg, c, TUSK_KNOCK);
  }
  if (m.elite) {
    Marker* w = wave_new(g, c, 7.0f, 56, dmg * TUSK_WAVE_K);
    if (w) w->hitmask |= spared(g);
  }
  burst(g, c + v3(0, 0.3f, 0), 12, PC_SNOW, 4.0f);
  marker_new(g, MK_BLAST, v3(c.x, 0.0f, c.z), r, 12);
  add_shake(g, m.elite ? 0.3f : 0.18f);
  ev_sound(g, SND_TUSKS, c);
  m.sq_v -= 3.0f;
  phase(m, WAL_REST, WAL_REST_T);
  return false;
}

// A patch of slick ice behind a body that slides, every metre of its way.
void ice_trail(Game& g, Monster& m, float run) {
  if (run < m.el_fan[0] + 1.0f) return;
  m.el_fan[0] = run;
  pool_new(g, v3(m.pos.x, 0.0f, m.pos.z), TRAIL_ICE_R * (m.elite ? 1.3f : 1.0f), TRAIL_ICE_T, POOL_ICE);
}

void daze(Game& g, Monster& m) {
  phase(m, WAL_DAZED, DAZED_T);
  m.vx = m.vz = 0.0f;
  m.sq_v -= 4.0f;
  burst(g, m.pos + v3(0, 0.8f, 0), 12, PC_SNOW, 4.0f);
  add_shake(g, m.elite ? 0.35f : 0.2f);
  ev_sound(g, SND_WALRUS_CRASH, m.pos);
}

bool begin_slide(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), half = monster_r(m) + 0.15f;
  bool wall;
  const float len = charge_len(g, m, yaw, SLIDE_LEN, &wall);
  if (len < d - half || !clear_of_blows(g, m.pos, yaw, len, half)) return false;
  charge_begin(g, m, yaw, len, SLIDE_SPEED, SLIDE_WIND, wall);
  m.hitmask = 0;
  m.el_fan[0] = -1.0f;
  m.yaw = yaw;
  m.vx = m.vz = 0.0f;
  m.sq_v -= 2.0f;
  phase(m, WAL_AIM, SLIDE_WIND);
  ev_sound(g, SND_WALRUS, m.pos);
  return true;
}

// One step of the slide of a walrus (not of the great one's, that bounces); true while it lasts.
bool slide_step(Game& g, Monster& m, float dmg) {
  if (m.state == WAL_AIM) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw, 10.0f);
    if (--m.state_t > 0) return true;
    m.yaw = m.el_yaw;
    m.hitmask = spared(g);
    phase(m, WAL_SLIDE, (int)(m.el_len / SLIDE_SPEED * 60.0f) + 16);
    ev_sound(g, SND_BELLY, m.pos);
    return true;
  }
  if (m.state != WAL_SLIDE) return false;
  const int r = charge_run(g, m, SLIDE_SPEED, dmg, SLIDE_TOP, SLIDE_SIDE);
  ice_trail(g, m, m.el_run);
  if ((m.state_t & 1) == 0) puff(g, m.pos + v3(0, 0.1f, 0), PK_SNOW, PC_SNOW, v3(0, 0.8f, 0), 0.8f, 16);
  if (r == CHARGE_RUN && --m.state_t > 0) return true;
  lane_over(g, m);
  if (r == CHARGE_WALL) daze(g, m);
  else phase(m, WAL_REST, WAL_REST_T);
  return true;
}

// The great walrus's slide, that bounces: its corners and its lanes marked together.
bool begin_long_slide(Game& g, Monster& m, int j) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  if (marked_at(g, t)) return false;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), r = monster_r(m), half = r + 0.12f;
  bool wall;
  const int n = bounce_path(g, m.pos, yaw, r, SLIDE_LONG, 2, m.chain, &wall);
  if (dist2d(m.chain[0], m.chain[1]) < d - half) return false;
  float before = 0.0f;
  for (int s = 0; s < n; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    if (!clear_of_blows(g, a, yaw_of(b.x - a.x, b.z - a.z), dist2d(a, b) + r, half)) return false;
  }
  for (int s = 0; s < n; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    before += dist2d(a, b);
    lane_mark(g, a, yaw_of(b.x - a.x, b.z - a.z), dist2d(a, b) + r, half, SLIDE_WIND + 8, (int)(before / SLIDE_SPEED * 60.0f) + 4);
  }
  m.nchain = (uint8_t)n;
  m.el_swarm = 0;
  m.el_run = 0.0f;
  m.el_fan[0] = -1.0f;
  m.el_fan[1] = wall ? 1.0f : 0.0f;
  m.el_yaw = m.yaw = yaw;
  m.vx = m.vz = 0.0f;
  phase(m, WAL_AIM, SLIDE_WIND + 8);
  ev_sound(g, SND_WALRUS, m.pos);
  return true;
}

// One step of it; true while it lasts (WAL_DAZED or WAL_REST at the end of it).
bool long_slide_step(Game& g, Monster& m, float dmg) {
  if (m.state == WAL_AIM) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.5f, false);
    face_yaw(m, m.el_yaw, 10.0f);
    if (--m.state_t > 0) return true;
    m.hitmask = spared(g);
    phase(m, WAL_SLIDE, 600);
    ev_sound(g, SND_BELLY, m.pos);
    return true;
  }
  if (m.state != WAL_SLIDE) return false;
  brace(m);
  const int s = m.el_swarm;
  const Vec3 a = m.chain[s], b = m.chain[s + 1], d = normalize(b - a);
  const float l = dist2d(a, b);
  m.el_run = fminf(m.el_run + SLIDE_SPEED * DT, l);
  const Vec3 to = a + d * m.el_run;
  const bool stop = !level_body_ok(&g.L, to.x, to.z, 0.0f, monster_r(m) - 0.1f, PL_STEP, body_of(m));
  if (!stop) {
    m.vx = (to.x - m.pos.x) / DT;
    m.vz = (to.z - m.pos.z) / DT;
    m.pos.x = to.x;
    m.pos.z = to.z;
  }
  m.yaw = yaw_of(d.x, d.z);
  if (m.el_run >= m.el_fan[0] + 1.0f) ice_trail(g, m, m.el_run);
  if ((g.tick & 1u) == 0u) puff(g, m.pos + v3(0, 0.1f, 0), PK_SNOW, PC_SNOW, v3(0, 0.8f, 0), 1.0f, 16);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || p.pos.y > SLIDE_TOP || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f) continue;
    m.hitmask |= (uint8_t)(1u << j);
    const float side = (p.pos.x - m.pos.x) * d.z - (p.pos.z - m.pos.z) * d.x >= 0.0f ? 1.0f : -1.0f;
    if (hurt_player(g, j, dmg, p.pos - d, 0.0f)) push_player(g, j, d.z * side * SLIDE_SIDE, -d.x * side * SLIDE_SIDE, 0);
  }
  if (!stop && m.el_run < l - 1e-3f) return true;
  if (!stop && s + 1 < m.nchain) {                      // the bounce
    m.el_swarm++;
    m.el_run = 0.0f;
    m.el_fan[0] = -1.0f;
    burst(g, m.pos + d * monster_r(m) + v3(0, 0.6f, 0), 10, PC_SNOW, 4.0f);
    add_shake(g, 0.2f);
    ev_sound(g, SND_WALRUS_CRASH, m.pos);
    return true;
  }
  for (int i = 0; i < MAX_MARKERS; ++i)
    for (int q = 0; q < m.nchain; ++q)
      if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].pos.x == m.chain[q].x && g.mk[i].pos.z == m.chain[q].z) g.mk[i].alive = false;
  m.nchain = 0;
  if (stop || m.el_fan[1] > 0.5f) daze(g, m);
  else phase(m, WAL_REST, WAL_REST_T);
  return true;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------------------------------

void wolf(Game& g, Monster& m, int k) {
  if (m.state != WOLF_CROUCH && m.state != WOLF_LEAP && m.state != WOLF_HOWL) pick_target(g, m, k);
  if (m.strafe_t > 0) m.strafe_t--;
  if (m.el_cd > 0) m.el_cd--;
  const int was = m.state;
  if (leap_step(g, m, m.dmg)) return;
  if (was == WOLF_LEAP) {
    phase(m, WOLF_REST, WOLF_REST_T);
    m.cd = (int)((float)WOLF_CD / shoot_scale(g));
  }
  if (m.state == WOLF_REST) {
    move(g, m, 0.0f, 0.0f, 0.15f, false);
    if (--m.state_t > 0) return;
  }
  if (m.state == WOLF_HOWL) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.hp < m.el_len) {                               // struck: it falls silent
      m.sq_v -= 3.0f;
      m.el_cd = HOWL_EVERY / 2;
    } else {
      if (--m.state_t > 0) return;
      for (int q = 0; q < MAX_MONSTERS; ++q)
        if (pack(g.mo[q]) && !g.mo[q].elite && dist2d(g.mo[q].pos, m.pos) <= HOWL_R) {
          g.mo[q].strafe_t = HOWL_LAST;
          g.mo[q].el_cd = HOWL_EVERY;
          puff(g, g.mo[q].pos + v3(0, 0.9f, 0), PK_SNOW, PC_SNOW, v3(0, 1.2f, 0), 0.7f, 20);
        }
    }
  }
  m.state = WOLF_STALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m) * (m.strafe_t > 0 ? HOWL_K : 1.0f);
  if (m.target >= 0 && m.cd == 0 && d >= LEAP_NEAR && d <= LEAP_FAR && walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false) && begin_leap(g, m, m.target)) return;
  // The howl: with at least two more of the pack around, none of them howling or already running faster.
  if (m.target >= 0 && m.el_cd == 0 && d > 2.5f && d < HOWL_R + 3.0f) {
    int n = 0;
    bool other = false;
    for (int q = 0; q < MAX_MONSTERS; ++q) {
      const Monster& o = g.mo[q];
      if (q == k || !pack(o) || dist2d(o.pos, m.pos) > HOWL_R) continue;
      n++;
      other |= o.state == WOLF_HOWL || o.strafe_t > 0;
    }
    if (n >= 2 && !other && m.strafe_t == 0) {
      m.el_len = m.hp;
      m.vx = m.vz = 0.0f;
      phase(m, WOLF_HOWL, HOWL_T);
      ev_sound(g, SND_HOWL, m.pos);
      return;
    }
    m.el_cd = 60;
  }
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 place = m.target >= 0 ? pack_place(g, m, k, to, PACK_RING) : to;
  const bool fed_up = balks(m, m.target >= 0 && m.cd == 0 && d <= LEAP_FAR);     // (1.0) no leap from where it is: on foot
  if (fed_up) {
    steer(g, m, to, spd, &dvx, &dvz);
  } else if (m.target < 0 || d > PACK_RING + 3.0f || !walk_clear(g, m.pos, place, monster_r(m) * 0.9f, false)) {
    steer(g, m, to, spd, &dvx, &dvz);
    if (m.target >= 0 && d < PACK_RING * 0.7f) dvx = dvz = 0.0f;
  } else {
    const float ex = place.x - m.pos.x, ez = place.z - m.pos.z, e = sqrtf(ex * ex + ez * ez);
    if (e > 0.25f) {
      const float v = fminf(1.0f, e * 1.2f) * spd;
      dvx = ex / e * v;
      dvz = ez / e * v;
    }
  }
  const float moved = move(g, m, dvx, dvz, 0.18f, true);
  if (m.target >= 0 && moved < 0.01f) face_to(m, to, 6.0f);
  if (touch(g, m, m.dmg * WOLF_TOUCH_K, 3.0f, 50) >= 0 && fed_up) m.cd = (int)((float)WOLF_CD / shoot_scale(g));
}

void penguin(Game& g, Monster& m, int k) {
  if (m.state != PEN_THROW && m.state != PEN_BELLY) pick_target(g, m, k);
  if (m.el_cd > 0) m.el_cd--;
  if (m.state == PEN_THROW) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.el_swarm == 0 && m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if (--m.state_t > 0) return;
    if (m.el_swarm == 0) {                               // where the hero is as the first one leaves
      if (!aimable(g, m.target) || marked_at(g, g.pl[m.target].pos)) {
        m.cd = 40;
        phase(m, PEN_REST, 10);
        return;
      }
      aim_volley(m, g.pl[m.target].pos);
      m.yaw = yaw_to(m, m.chain[0]);
    }
    if (m.el_swarm < 3) {
      const Vec3 c = m.chain[m.el_swarm];
      if (ball_ok(g, c)) snowball(g, m, c, m.dmg);
      m.el_swarm++;
      phase(m, PEN_THROW, THROW_EVERY);
      return;
    }
    m.cd = (int)(135.0f / shoot_scale(g));
    phase(m, PEN_REST, 20);
    return;
  }
  if (m.state == PEN_BELLY) {
    if (belly_step(g, m)) return;
    phase(m, PEN_REST, 16);
    m.el_cd = 200;
    return;
  }
  if (m.state == PEN_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  m.state = PEN_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && d < BELLY_NEAR && m.el_cd == 0) {
    float yaw = 0.0f;
    if (way_off(g, m, to, BELLY_LEN, &yaw)) {
      m.el_yaw = m.yaw = yaw;
      phase(m, PEN_BELLY, (int)(BELLY_LEN / BELLY_SPEED * 60.0f) + 6);
      m.sq_v -= 2.0f;
      ev_sound(g, SND_BELLY, m.pos);
      return;
    }
    m.el_cd = 30;
  }
  if (m.target >= 0 && m.cd == 0 && d >= THROW_NEAR - 2.0f && d <= THROW_FAR && aimable(g, m.target) && ball_ok(g, to) && !marked_at(g, to)) {
    if (!arc_free(g, m, to)) {
      m.cd = 20;
      m.strafe_t = 60;
    } else {
      m.el_swarm = 0;
      m.vx = m.vz = 0.0f;
      phase(m, PEN_THROW, THROW_WIND);
      ev_sound(g, SND_PENGUIN, m.pos);
      return;
    }
  }
  if (m.strafe_t > 0) m.strafe_t--;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0 && d < THROW_NEAR && d > 1e-3f && m.strafe_t == 0) {
    dvx = (m.pos.x - to.x) / d * spd;
    dvz = (m.pos.z - to.z) / d * spd;
    move(g, m, dvx, dvz, 0.2f, false);
    face_to(m, to, 6.0f);
  } else {
    if (d > THROW_FAR - 2.5f || m.target < 0 || m.strafe_t > 0) steer(g, m, to, spd, &dvx, &dvz);
    move(g, m, dvx, dvz, 0.2f, d > THROW_FAR - 2.5f);
    if (m.target >= 0 && d <= THROW_FAR - 2.5f) face_to(m, to, 6.0f);
  }
  touch(g, m, m.dmg * 0.4f, 3.0f, 60);
}

void bat(Game& g, Monster& m, int k) {
  if (m.state != BAT_AIM && m.state != BAT_SWOOP) pick_target(g, m, k);
  const float hover = m.state == BAT_RISE ? BAT_UP : (m.state == BAT_SWOOP ? 0.75f : BAT_HOVER);
  m.fly += (hover + 0.12f * d_sin((float)(g.tick + (unsigned)k * 13u) * 0.16f) - m.fly) * (m.state == BAT_SWOOP ? 0.3f : 0.08f);
  const float spd = m.speed * slow_of(m);
  if (m.state == BAT_AIM || m.state == BAT_SWOOP) {      // (its lane is where it was marked)
    m.pos.x = m.chain[0].x + d_sin(m.el_yaw) * m.el_run;
    m.pos.z = m.chain[0].z + d_cos(m.el_yaw) * m.el_run;
  }
  if (m.state == BAT_AIM) {
    brace(m);
    m.vx = m.vz = 0.0f;
    face_yaw(m, m.el_yaw, 12.0f);
    if (--m.state_t > 0) return;
    phase(m, BAT_SWOOP, (int)(m.el_len / SWOOP_SPEED * 60.0f) + 10);
    m.hitmask = spared(g);
    ev_sound(g, SND_BAT_SWOOP, m.pos);
    return;
  }
  if (m.state == BAT_SWOOP) {
    brace(m);
    const Vec3 d = dir_yaw(m.el_yaw);
    const float step = fminf(SWOOP_SPEED * DT, m.el_len - m.el_run), nx = m.pos.x + d.x * step, nz = m.pos.z + d.z * step;
    const bool stop = !level_body_ok(&g.L, nx, nz, 0.0f, monster_r(m) * 0.8f, PL_STEP, BODY_FLY) || level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(nx, 0.7f, nz));
    if (!stop) {
      m.pos.x = nx;
      m.pos.z = nz;
      m.vx = d.x * SWOOP_SPEED;
      m.vz = d.z * SWOOP_SPEED;
    }
    m.el_run += step;
    bool bit = false;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      Player& p = g.pl[j];
      if (!in_play(g, j) || ((m.hitmask >> j) & 1u) || p.pos.y > 1.1f || dist2d(p.pos, m.pos) > SWOOP_HALF + PL_R) continue;
      m.hitmask |= (uint8_t)(1u << j);
      if (hurt_player(g, j, m.dmg, m.pos - d, 1.0f)) {
        chill_player(g, j, 60);
        bit = true;
      }
    }
    if (!bit && !stop && m.el_run < m.el_len - 1e-3f && --m.state_t > 0) return;
    for (int i = 0; i < MAX_MARKERS; ++i)
      if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].yaw == m.el_yaw && g.mk[i].pos.x == m.chain[0].x) g.mk[i].alive = false;
    phase(m, BAT_RISE, BAT_UP_T);
    m.vx = m.vz = 0.0f;
    return;
  }
  const Vec3 to = goal_of(g, m);
  const float dx = m.pos.x - to.x, dz = m.pos.z - to.z, d = sqrtf(dx * dx + dz * dz);
  if (m.state == BAT_RISE) {
    float dvx = 0.0f, dvz = 0.0f;
    if (d > 1e-3f && d < BAT_RING + 1.0f) {
      dvx = dx / d * spd;
      dvz = dz / d * spd;
    }
    move(g, m, dvx, dvz, 0.12f, true);
    if (--m.state_t > 0) return;
    m.cd = (int)(90.0f / shoot_scale(g)) + 12 * (k % 5);
  }
  m.state = BAT_FLUTTER;
  m.windup = m.state_t = 0;
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target < 0 || d > BAT_RING + 2.5f) {
    steer(g, m, to, spd, &dvx, &dvz);
    m.strafe = yaw_of(dx, dz);
  } else {
    // The curtain: all of them sway together, each one at its place in it.
    const float sway = 1.1f * d_sin((float)g.tick * 0.035f) + 0.32f * (float)(k % 5 - 2);
    m.strafe = d_wrap_pi(m.strafe + 0.25f * DT);
    const Vec3 p = to + dir_yaw(m.strafe + sway) * (BAT_RING + 0.35f * d_sin((float)(g.tick + (unsigned)k * 29u) * 0.09f));
    const float ex = p.x - m.pos.x, ez = p.z - m.pos.z, e = sqrtf(ex * ex + ez * ez);
    if (e > 0.05f) {
      const float v = fminf(1.0f, e * 1.8f) * spd * 1.25f / e;
      dvx = ex * v;
      dvz = ez * v;
    }
    bool other = false;                                  // one swoop at a time on the same hero
    for (int q = 0; q < MAX_MONSTERS && m.cd == 0; ++q)
      other |= q != k && g.mo[q].alive && g.mo[q].type == MO_PIPISTRELLO && g.mo[q].target == m.target && (g.mo[q].state == BAT_AIM || g.mo[q].state == BAT_SWOOP);
    if (m.cd == 0 && !other && d > 1.5f && aimable(g, m.target) && !marked_at(g, to) && !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) {
      const float yaw = yaw_to(m, to);
      bool wall;
      const float len = lane_free(g, m.pos, yaw, monster_r(m), SWOOP_LEN, true, &wall);
      if (len > d && clear_of_blows(g, m.pos, yaw, len, SWOOP_HALF)) {
        lane_mark(g, m.pos, yaw, len, SWOOP_HALF, SWOOP_WIND, (int)(len / SWOOP_SPEED * 60.0f) + 4);
        m.chain[0] = v3(m.pos.x, 0.0f, m.pos.z);
        m.el_yaw = yaw;
        m.el_len = len;
        m.el_run = 0.0f;
        phase(m, BAT_AIM, SWOOP_WIND);
        m.vx = m.vz = 0.0f;
        return;
      }
      m.cd = 12;
    }
  }
  move(g, m, dvx, dvz, 0.14f, false);
  if (m.target >= 0) face_to(m, to, 7.0f);
}

float walrus_hurt(const Game& g, const Monster& m, float dmg) {
  (void)g;
  return m.state == WAL_DAZED ? dmg * DAZED_K : dmg;
}

void walrus(Game& g, Monster& m, int k) {
  if (m.state != WAL_TUSKS && m.state != WAL_AIM && m.state != WAL_SLIDE) pick_target(g, m, k);
  if (tusks_step(g, m, m.dmg) || slide_step(g, m, m.dmg)) return;
  if (m.state == WAL_REST || m.state == WAL_DAZED) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    m.cd = (int)((float)WAL_CD / shoot_scale(g));
  }
  m.state = WAL_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  if (m.target >= 0 && m.cd == 0 && !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z))) {
    if (d <= TUSK_NEAR + 0.6f && begin_tusks(g, m, m.target)) return;
    if (d >= SLIDE_NEAR && d <= SLIDE_FAR && begin_slide(g, m, m.target)) return;
  }
  // (1.0) Its tusks do not come down on whoever has no way out (on the slick ice, against a wall): there it leans on them (touch), or that
  // would be a place where nothing happens.
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R + (m.cd == 0 ? 0.0f : 0.3f)) steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch(g, m, m.dmg * WAL_TOUCH_K, 4.0f, 60);
}

// --- mini-bosses ----------------------------------------------------------------------------------------------------------------

void pack_leader(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_LUPO, 2, false, false, SWARM_CAP);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.el_act == EM_THREE_LEAPS) {
    if (m.state == WOLF_CROUCH || m.state == WOLF_LEAP) {
      if (leap_step(g, m, m.dmg)) return;
      elite_part(g, m);
      elite_target(g, m, k);
      if (m.el_swarm < LEAPS && m.target >= 0 && begin_leap(g, m, m.target)) {
        m.el_swarm++;
        return;
      }
      phase(m, WOLF_REST, BREATH_T);
      return;
    }
    move(g, m, 0.0f, 0.0f, 0.1f, false);
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)LEADER_CD / shoot_scale(g));
  }
  m.state = WOLF_STALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * elite_slow(m);
  if (m.el_cd <= 0 && m.target >= 0 && d <= LEAP_FAR + 2.0f && begin_leap(g, m, m.target)) {
    m.el_act = EM_THREE_LEAPS;
    m.el_t = 0;
    m.el_swarm = 1;
    return;
  }
  // Round its hero, at the distance of its leap; when the leap is ready, up to them.
  float dvx = 0.0f, dvz = 0.0f;
  if (m.el_cd <= 0 || d > PACK_RING + 2.0f || m.target < 0) {
    if (d > monster_r(m) + PL_R + 0.2f) elite_steer(g, m, to, spd, &dvx, &dvz);
  } else if (d > 1e-3f) {
    if (m.strafe == 0.0f) m.strafe = (k & 1) ? 1.0f : -1.0f;
    const float dx = (m.pos.x - to.x) / d, dz = (m.pos.z - to.z) / d, in = clampf((d - PACK_RING) * 0.6f, -1.0f, 1.0f), side = sqrtf(fmaxf(0.0f, 1.0f - in * in));
    dvx = (-dx * in + dz * side * m.strafe) * spd;
    dvz = (-dz * in - dx * side * m.strafe) * spd;
    if (!fits(g, m.pos.x + dvx * 0.25f, m.pos.z + dvz * 0.25f, monster_r(m))) m.strafe = -m.strafe;
  }
  move(g, m, dvx, dvz, 0.15f, true);
  touch(g, m, m.dmg * WOLF_TOUCH_K, 5.0f, 60);
}

void penguin_king(Game& g, Monster& m, int k) {
  if (m.el_act != EM_BELLY) elite_target(g, m, k);
  elite_thirds(g, m, MO_PIPISTRELLO, 4, false, true, SWARM_CAP + 3);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const float spd = m.speed * elite_slow(m);
  if (m.el_act == EM_BIGBALL) {                          // it packs the snow, the lane marked; then it pushes the ball away
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    face_yaw(m, m.el_yaw, 10.0f);
    if (--m.state_t > 0) return;
    if (m.state == PEN_PUSH) {
      const Vec3 d = dir_yaw(m.el_yaw);
      Shot* s = shot_new(g, SK_BIGBALL, -1, m.pos + d * (monster_r(m) + 0.2f) + v3(0, BIG_R0, 0), d * BIG_SPEED);
      if (s) {
        s->left = m.el_len;
        s->target = (int)(m.el_len * 100.0f);            // (its whole way, in centimetres: how much it has grown)
        s->dmg = m.dmg * 2.0f;
        s->r = BIG_R0;
        s->yaw = m.el_yaw;
        s->hit = 0;
        s->dest = m.pos;
      }
      m.sq_v += 3.0f;
      ev_sound(g, SND_BIGBALL, m.pos);
      phase(m, PEN_REST, 40);
      return;
    }
    m.el_act = EM_NONE;
    m.el_cd = (int)(120.0f / shoot_scale(g));
  }
  if (m.el_act == EM_VOLLEY) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 8.0f);
    if (--m.state_t > 0) return;
    if (m.el_swarm < 5) {
      if (aimable(g, m.target)) {
        const Vec3 t = g.pl[m.target].pos;
        m.yaw = yaw_to(m, t);
        if (ball_ok(g, t) && !marked_at(g, t)) snowball(g, m, v3(t.x, 0.0f, t.z), m.dmg);
      }
      m.el_swarm++;
      phase(m, PEN_THROW, 20);
      return;
    }
    m.el_act = EM_NONE;
    m.el_cd = (int)(110.0f / shoot_scale(g));
  }
  if (m.el_act == EM_BELLY) {
    if (belly_step(g, m)) return;
    elite_part(g, m);
    m.el_act = EM_NONE;
    m.cd = 260;
  }
  m.state = PEN_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0 && d < BELLY_NEAR + 0.4f && m.cd == 0 && m.el_cd > 0) {
    float yaw = 0.0f;
    if (way_off(g, m, to, BELLY_LEN + 2.0f, &yaw)) {
      m.el_act = EM_BELLY;
      m.el_yaw = m.yaw = yaw;
      phase(m, PEN_BELLY, (int)((BELLY_LEN + 2.0f) / BELLY_SPEED * 60.0f) + 6);
      ev_sound(g, SND_BELLY, m.pos);
      return;
    }
  }
  if (m.el_cd <= 0 && m.target >= 0 && aimable(g, m.target) && !marked_at(g, to)) {
    const float yaw = yaw_to(m, to);
    const bool ball = m.nchain == 0;                  // (the ball and the volley in turn)
    if (ball && d > 2.0f && d <= BIG_LEN - 2.0f) {
      bool wall;
      const float len = charge_len(g, m, yaw, BIG_LEN, &wall);
      if (len > d && clear_of_blows(g, m.pos, yaw, len, BIG_R1)) {
        lane_mark(g, m.pos, yaw, len, BIG_R1, BIG_WIND, (int)(len / BIG_SPEED * 60.0f) + 8);
        m.el_act = EM_BIGBALL;
        m.el_t = 0;
        m.el_yaw = yaw;
        m.el_len = len;
        m.nchain = 1;
        m.vx = m.vz = 0.0f;
        phase(m, PEN_PUSH, BIG_WIND);
        ev_sound(g, SND_PENGUIN, m.pos);
        return;
      }
    }
    if (d <= THROW_FAR + 2.0f && arc_free(g, m, to)) {
      m.el_act = EM_VOLLEY;
      m.el_t = 0;
      m.el_swarm = 0;
      m.nchain = 0;
      m.vx = m.vz = 0.0f;
      phase(m, PEN_THROW, THROW_WIND + 6);
      ev_sound(g, SND_PENGUIN, m.pos);
      return;
    }
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > THROW_FAR - 3.0f || (m.el_cd <= 0 && d > 2.5f)) elite_steer(g, m, to, spd, &dvx, &dvz);
  else if (d < 3.5f && d > 1e-3f) {
    dvx = (m.pos.x - to.x) / d * spd;
    dvz = (m.pos.z - to.z) / d * spd;
  }
  move(g, m, dvx, dvz, 0.2f, false);
  if (m.target >= 0) face_to(m, to, 6.0f);
}

void great_walrus(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_PINGUINO, 2, true, false, 0);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.el_act == EM_LONG_SLIDE || m.el_act == EM_TUSK_WAVE) {
    if (m.el_act == EM_LONG_SLIDE ? long_slide_step(g, m, m.dmg) : tusks_step(g, m, m.dmg)) return;
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
    elite_part(g, m);
    m.el_cd = (int)((float)(m.el_act == EM_LONG_SLIDE ? GREAT_CD : GREAT_CD - 40) / shoot_scale(g));
    m.el_act = EM_NONE;
  }
  m.state = WAL_WALK;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), r = monster_r(m), spd = m.speed * 1.5f * elite_slow(m);
  const bool nook = stuck(m, d);
  if (m.el_cd <= 0 && m.target >= 0 && (nook || !level_blocked(&g.L, m.pos + v3(0, 0.7f, 0), v3(to.x, 0.7f, to.z)))) {
    if ((d <= TUSK_NEAR + 1.2f || nook) && begin_tusks(g, m, m.target)) {
      m.el_act = EM_TUSK_WAVE;
      m.el_t = 0;
      return;
    }
    if (d >= SLIDE_NEAR - 0.6f && begin_long_slide(g, m, m.target)) {
      m.el_act = EM_LONG_SLIDE;
      m.el_t = 0;
      return;
    }
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R + 0.2f) elite_steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  touch(g, m, m.dmg * WAL_TOUCH_K, 6.0f, 90);
}

}  // namespace urano

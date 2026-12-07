// Mars's boss (0.8): Phobos and Deimos, in its arena Il Monte Olimpo (the caldera at the top of the volcano).
// One boss (one Boss, one health, the bar of FOBOS E DEIMOS) with two bodies: one moon is down in the arena
// (Boss::form, its size in Boss::body_r, body_h when it is not the row's) and the other is up in the sky
// (Boss::sky: nothing hits it, the view draws it there and its meteorites start from there). Its row is in
// BOSSES (worlds/registry.cpp), its actions (FD_*) and the fields of Boss it uses in worlds/marte.h, its look
// in view/worlds/marte_lune.cpp, its tests in tests/test_marte_boss.cpp.
//
// The moon down attacks, every attack marked on the ground before it hurts:
//  - Phobos (big, 1.5 m) rolls along a lane marked towards a hero; against the wall at its end it bounces
//    once and rolls on along a second lane, marked together with the first one (FD_ROLL). Or it jumps and
//    comes down on a circle marked under a hero (2.5 m, 1 s), with the shock wave: whoever jumps it is not
//    hit (FD_JUMP);
//  - Deimos (small, 0.9 m, fast) dashes three times in a row, each time along a short lane marked before it
//    (FD_DASH). Or it spins on itself and shoots a ring of slow splinters, each along its spoke marked on the
//    ground: whoever stands between two spokes, or jumps over the splinter, is not hit (FD_RING).
// The moon in the sky hovers over the fight (north of the middle of the heroes and of the moon down, to the
// side away from the moon down, drawn smaller: in a top corner of the picture, on the console's own screen as
// on the TV, above the north side of the fight; its shadow on the ground below it) and drops meteorites at the
// heroes in turn, each with its red circle where it falls: half as many while the moon down attacks.
// After two attacks the change (FD_SWITCH): the moon down flies up into the sky and the other one falls on a
// circle marked under a hero, with the shock wave; in the last phase after every attack.
// At 2/3 and at 1/3 of the health, as soon as the move in progress is over: the card choice (as with the
// gladiator and the worm), then the eclipse (FD_ROAR): the moon in the sky comes over the other one, the two
// align and roar (the hits take a quarter), the sky darkens (BossLook::gloom), a meteorite falls at every hero;
// from then on shorter windups, faster rolls and dashes, more meteorites, more splinters.
// One thing at a time from the moon down: a move is over when its splinters have gone; the meteorites keep
// falling meanwhile (fewer), each one marked.
#include "game/sim/worlds/marte.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace marte {

using namespace mon;

namespace {

// Times in frames (60 a second), lengths in metres. Phobos's radius and height are those of its row in BOSSES.
const float FOBOS_R = 1.5f, DEIMOS_R = 0.9f, DEIMOS_H = 2.0f;
const float WIND_K[3] = { 1.0f, 0.88f, 0.76f };     // shorter windups at every phase
const int START_WAIT = 90;                           // still at the start of the fight
const int REST_T[3] = { 66, 52, 40 };                // between two attacks
const int ATTACKS[3] = { 2, 2, 1 };                  // attacks of the moon down before the change
const float HIT_TOP = 1.0f;                          // a moon rolling or dashing misses whoever's feet are higher (top of a jump)

// The moon in the sky: its height, how far north of the middle of the fight it hovers and to one side of it,
// its sway east and west, how fast it drifts (m/s). There, drawn SKY_SCALE smaller (marte.h), it is in the top
// corner of the picture of the console's own screen (camera at 15 m) as of the TV's (22 m), above the north
// side of the fight: tests/test_marte_boss.cpp, 2), counts how often it is in the picture and what it hides.
const float SKY_Y = 5.0f, SKY_N = 2.5f, SKY_AWAY = 5.0f, SKY_SWAY = 1.0f, SKY_SPEED = 3.0f, SKY_BACK = 9.0f;
// Meteorites: one every METEOR_EVERY frames while the moon down rests, half as many while it attacks; none
// while the moons change. A lob from the moon in the sky (as high on every planet: lob_time), with its red
// circle, aimed where the hero will be METEOR_LEAD seconds later.
const int METEOR_EVERY[3] = { 150, 112, 84 };
const float METEOR_T = 1.3f, METEOR_R = 1.1f, METEOR_DMG = 18.0f, METEOR_LEAD = 0.5f;

// Phobos: the roll and its bounce (the first lane at most ROLL_MAX long, the one after the bounce BOUNCE_MAX).
const int ROLL_WIND = 50;
const float ROLL_V[3] = { 8.0f, 9.0f, 10.0f };
const float ROLL_MAX = 22.0f, ROLL_MIN = 3.0f, BOUNCE_MAX = 10.0f, BOUNCE_MIN = 2.5f, ROLL_DMG = 24.0f;
// ...the jump, and where a moon comes down (a jump, a change): the circle of each moon, the wave.
const int JUMP_WIND = 60, WAVE_T = 60;
const float LAND_R[2] = { 2.5f, 2.0f }, LAND_DMG = 22.0f, WAVE_R = 6.0f, WAVE_DMG = 16.0f;

// Deimos: the three dashes, each through the hero and DASH_PAST beyond, at most DASH_LEN.
const int DASHES = 3;
const int DASH_WIND[3] = { 40, 36, 32 };
const float DASH_V[3] = { 12.0f, 13.0f, 14.0f }, DASH_LEN = 6.5f, DASH_PAST = 1.5f, DASH_MIN = 2.0f, DASH_DMG = 18.0f;
// ...the ring of splinters: how many, how fast, how far (from Deimos's skin), at what height, their size.
const int RING_WIND = 54, RING_MAX = 420;
const int RING_N[3] = { 8, 10, 12 };
const float SPLINTER_V[3] = { 4.0f, 4.5f, 5.0f }, SPLINTER_RANGE = 9.0f, SPLINTER_Y = 0.5f, SPLINTER_R = 0.22f, SPLINTER_DMG = 12.0f;
const float SPOKE_HW = 0.3f, SPLINTER_OUT = 0.15f;   // half width of a spoke's mark; the splinters start this far out of its skin

// The change; the eclipse (FD_ROAR: ROAR_ALIGN and ROAR_BACK in marte.h), its meteorites, how high the moon in
// the sky stays over the other one (drawn as big as it, the view: close).
const int SWITCH_T = 70;
const int ROAR_T = 100, ROAR_VOLLEY = 56;
const float ECLIPSE_Y = 6.0f, ROAR_HURT_K = 0.25f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int wind_of(const Game& g, int frames) { return (int)((float)frames * WIND_K[stage_of(g)] + 0.5f); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && g.boss.target < MAX_PLAYERS && in_play(g, g.boss.target); }
float radius_of(int form) { return form == FORM_DEIMOS ? DEIMOS_R : FOBOS_R; }

// The size of the moon that is down (boss_r, boss_h): Phobos is the row, Deimos smaller.
void set_form(Boss& b, int form) {
  b.form = form;
  b.body_r = form == FORM_DEIMOS ? DEIMOS_R : 0.0f;
  b.body_h = form == FORM_DEIMOS ? DEIMOS_H : 0.0f;
}

// Middle of the arena (its zone), on the ground.
Vec3 arena_mid(const Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  return v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
}

// The middle of the fight, as the camera frames it: the heroes in play and, when it is near them, the moon
// down (the middle of the arena if nobody is in play).
Vec3 fight_mid(const Game& g) {
  const Boss& b = g.boss;
  float x0 = 1e30f, x1 = -1e30f, z0 = 1e30f, z1 = -1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const Vec3 p = g.pl[j].pos;
    x0 = fminf(x0, p.x); x1 = fmaxf(x1, p.x);
    z0 = fminf(z0, p.z); z1 = fmaxf(z1, p.z);
  }
  if (x0 > x1) return arena_mid(g);
  if (dist2d(b.pos, v3(0.5f * (x0 + x1), 0.0f, 0.5f * (z0 + z1))) < 16.0f) {
    const float r = radius_of(b.form);
    x0 = fminf(x0, b.pos.x - r); x1 = fmaxf(x1, b.pos.x + r);
    z0 = fminf(z0, b.pos.z - r); z1 = fmaxf(z1, b.pos.z + r);
  }
  return v3(0.5f * (x0 + x1), 0.0f, 0.5f * (z0 + z1));
}

// The moon in the sky drifts at most SKY_SPEED a second towards SKY_N north of the middle of the fight and
// SKY_AWAY to one side of it, swaying, always over the arena: on the side where it is, unless the moon down is
// more than a metre on that side too (then on the other one: its shadow on open ground, not behind the moon
// down). In the eclipse it comes over the moon down (there by ROAR_ALIGN), stays there and at ROAR_BACK goes
// back to its place, faster.
void sky_step(Game& g) {
  Boss& b = g.boss;
  const ZoneDef& z = g.L.zones[g.zone];
  Vec3 want;
  float step = SKY_SPEED * DT;
  if (b.act == FD_ROAR && b.act_t < ROAR_BACK) {
    want = v3(b.pos.x, ECLIPSE_Y, b.pos.z);
    step = b.act_t < ROAR_ALIGN ? length(want - b.sky) / (float)(ROAR_ALIGN - b.act_t) : 1e30f;
  } else {
    const Vec3 c = fight_mid(g);
    float side = b.sky.x >= c.x ? 1.0f : -1.0f;
    if ((b.pos.x - c.x) * side > 1.0f) side = -side;
    const float x = c.x + side * SKY_AWAY + SKY_SWAY * d_sin((float)g.tick * 0.006f);
    want = v3(clampf(x, z.wx0 + 2.0f, z.wx1 - 2.0f), SKY_Y, clampf(c.z - SKY_N, z.wz0 + 2.0f, z.wz1 - 2.0f));
    if (b.act == FD_ROAR) step = SKY_BACK * DT;     // back to its place after the eclipse, faster
  }
  const Vec3 d = want - b.sky;
  const float l = length(d);
  b.sky = l <= step ? want : b.sky + d * (step / l);
}

// The hero it faces and aims at: the nearest in play (those not hidden first), kept at least 2 s.
void pick_target_of(Game& g) {
  Boss& b = g.boss;
  if (b.target_t < 100000) b.target_t++;
  if (has_target(g) && b.target_t < 120) return;
  int best = -1;
  float bd = 1e30f;
  for (int pass = 0; pass < 2 && best < 0; ++pass)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      if (!in_play(g, j) || (pass == 0 && !player_visible_from(g, j, b.pos))) continue;
      const float d = dist2d(g.pl[j].pos, b.pos);
      if (d < bd) { bd = d; best = j; }
    }
  if (best != b.target) b.target_t = 0;
  b.target = best;
}

void face_toward(Game& g, Vec3 p, float rate) {
  Boss& b = g.boss;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(p.x - b.pos.x, p.z - b.pos.z) - b.face), -rate * DT, rate * DT));
}

void face_yaw_to(Game& g, float yaw, float rate) {
  Boss& b = g.boss;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
}

// A spot where a moon of radius r fits near p (p itself, or the nearest within 3 m on rings around it);
// false if there is none.
bool landing_spot(Game& g, Vec3 p, float r, Vec3* out) {
  if (fits(g, p.x, p.z, r)) { *out = v3(p.x, 0.0f, p.z); return true; }
  for (int ring = 1; ring <= 6; ++ring)
    for (int k = 0; k < 12; ++k) {
      const float a = D_TWO_PI * (float)k / 12.0f, d = 0.5f * (float)ring;
      const float x = p.x + d_cos(a) * d, z = p.z + d_sin(a) * d;
      if (fits(g, x, z, r)) { *out = v3(x, 0.0f, z); return true; }
    }
  return false;
}

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  b.run = 0.0f;
  if (act != FD_REST) b.phase = 0.0f;              // (the rest after a roll: the drawing sets it upright again)
  if (act == FD_ROLL || act == FD_JUMP || act == FD_DASH || act == FD_RING) {
    b.last[b.form == FORM_DEIMOS ? 1 : 0] = act;    // each moon its own (in the last phase they change after every attack)
    g.boss_seq++;
  }
}

void dust_ring(Game& g, Vec3 c, int n, float r, float size, float speed) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.5f) / (float)n;
    puff(g, c + v3(d_cos(a) * r, 0.2f, d_sin(a) * r), PK_PUFF, PC_MARS_DUST, v3(d_cos(a) * speed, 1.2f, d_sin(a) * speed), size, 32);
  }
}

// --- the moon in the sky: meteorites ------------------------------------------------------------------------

// A meteorite at hero j, where they will be shortly (where they are, if that is not open ground of the
// arena), off metres aside: the red circle there, the meteorite out of the moon's face towards it.
void meteor_at(Game& g, int j, Vec3 off) {
  const Boss& b = g.boss;
  const Player& p = g.pl[j];
  Vec3 dest = p.pos + v3(p.vx * METEOR_LEAD, 0.0f, p.vz * METEOR_LEAD) + off;
  const bool open = level_zone_at(&g.L, dest.x, dest.z) == g.zone &&
                    level_body_ok(&g.L, dest.x, dest.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT);
  if (!open) dest = p.pos;
  const float r = radius_of(b.form == FORM_FOBOS ? FORM_DEIMOS : FORM_FOBOS) * SKY_SCALE;   // (as it is drawn up there)
  const float dx = dest.x - b.sky.x, dz = dest.z - b.sky.z, dl = sqrtf(dx * dx + dz * dz);
  const Vec3 from = b.sky + (dl > 0.1f ? v3(dx / dl, 0.0f, dz / dl) * (0.7f * r) : v3(0, 0, 0)) - v3(0.0f, 0.55f * r, 0.0f);
  lob(g, SK_METEOR, -2, from, v3(dest.x, 0.0f, dest.z), METEOR_T, METEOR_DMG * diff_dmg(g), METEOR_R, METEOR_R);
  for (int k = 0; k < 4; ++k) {
    const Vec3 vel = rng_vec(g, 1.2f, -0.6f, 1.2f, 1.2f);
    puff(g, from, PK_FLAME, PC_FIRE, vel, 0.7f, 18);
  }
}

// The next meteorite of the turn: at the heroes in play one after the other.
void meteor_next(Game& g) {
  Boss& b = g.boss;
  int who[MAX_PLAYERS], n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j)) who[n++] = j;
  if (n == 0) return;
  meteor_at(g, who[b.idle_t % n], v3(0, 0, 0));
  b.idle_t = (b.idle_t + 1) % 1000;
}

// The countdown to the next meteorite (half-frames in Boss::shots): two at a time while the moon down rests,
// one while it attacks, none while the moons change or in the eclipse (it has its own).
void meteors_step(Game& g) {
  Boss& b = g.boss;
  if (b.act == FD_NONE || b.act == FD_SWITCH || b.act == FD_ROAR) return;
  b.shots -= b.act == FD_REST ? 2 : 1;
  if (b.shots > 0) return;
  b.shots = 2 * METEOR_EVERY[stage_of(g)];
  meteor_next(g);
}

// --- coming down: a jump, a change --------------------------------------------------------------------------

// Whoever is on the ground within r of c: dmg, pushed away from c.
void land_hit(Game& g, Vec3 c, float r, float dmg) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 0.6f || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg * diff_dmg(g), c, 7.0f);
  }
}

// The moon down comes down at c: the blow in its circle, the shock wave, dust, a shake, squashed.
void land(Game& g, Vec3 c) {
  Boss& b = g.boss;
  b.pos = c;
  b.under = false;
  land_hit(g, c, LAND_R[b.form], LAND_DMG);
  wave_new(g, c, WAVE_R, WAVE_T, WAVE_DMG * diff_dmg(g));
  dust_ring(g, c, 14, radius_of(b.form), b.form == FORM_FOBOS ? 1.7f : 1.3f, 2.6f);
  burst(g, c + v3(0, 0.4f, 0), 10, PC_BASALT, 4.0f);
  add_shake(g, b.form == FORM_FOBOS ? 0.4f : 0.28f);
  ev_sound(g, SND_MOON_FALL, c);
  b.sq_v -= 3.5f;
}

// The change: the moon down goes up into the sky, the other one falls on a circle marked under the target
// (or in the middle of the arena), where it fits. False if it fits nowhere near (then no change now).
bool begin_switch(Game& g) {
  Boss& b = g.boss;
  const int other = b.form == FORM_FOBOS ? FORM_DEIMOS : FORM_FOBOS;
  const Vec3 to = has_target(g) ? g.pl[b.target].pos : arena_mid(g);
  Vec3 spot;
  if (!landing_spot(g, to, radius_of(other), &spot) && !landing_spot(g, arena_mid(g), radius_of(other), &spot)) return false;
  b.aim = spot;
  b.alt = 0;
  b.under = true;                                  // both up in the air: nothing hits them, nobody bumps into them
  b.check = b.pos;                                 // where the one that goes up was (the drawing)
  marker_new(g, MK_LOB, spot, LAND_R[other], SWITCH_T + 2);   // (still on the ground in the frame it falls)
  act_begin(g, FD_SWITCH);
  b.wind = SWITCH_T;
  dust_ring(g, b.pos, 10, radius_of(b.form), 1.3f, 2.0f);
  ev_sound(g, SND_MOON_RISE, b.pos);
  b.sq_v += 3.0f;
  return true;
}

// Phobos jumps onto a circle marked under the target (where it fits). False if it fits nowhere near.
bool begin_jump(Game& g) {
  Boss& b = g.boss;
  if (!has_target(g)) return false;
  Vec3 spot;
  if (!landing_spot(g, g.pl[b.target].pos, boss_r(g), &spot)) return false;
  act_begin(g, FD_JUMP);
  b.wind = wind_of(g, JUMP_WIND);
  b.aim = spot;
  b.check = b.pos;                                 // where it jumped from (the drawing)
  marker_new(g, MK_LOB, spot, LAND_R[b.form], b.wind + 2);   // (still on the ground in the frame it lands)
  ev_sound(g, SND_MOON_RISE, b.pos);
  return true;
}

// --- Phobos rolls and bounces ---------------------------------------------------------------------------------

// Where an obstacle is, seen from p (the moon of radius r fits at p and touches it a little farther on): the
// directions in which it still fits, summed, point away from it (along a wall: its normal; in a corner, out of
// it). Zero if it fits all around or nowhere.
Vec3 away_from_wall(Game& g, Vec3 p, float r) {
  float x = 0.0f, z = 0.0f;
  for (int k = 0; k < 16; ++k) {
    const Vec3 u = dir_yaw(D_TWO_PI * (float)k / 16.0f);
    if (fits(g, p.x + u.x * 0.45f, p.z + u.z * 0.45f, r - 0.02f)) {
      x += u.x;
      z += u.z;
    }
  }
  const float l = sqrtf(x * x + z * z);
  return l > 0.5f ? v3(x / l, 0.0f, z / l) : v3(0, 0, 0);
}

// The marks of a roll: its lane, and the lane after the bounce if there is one (both now, before it rolls).
void roll_marks(Game& g, float v) {
  Boss& b = g.boss;
  const float r = boss_r(g), t1 = b.lane / v * 60.0f;
  const bool bounce = b.stuck_n > 0;
  const float len2 = bounce ? dist2d(b.way, b.aim) : 0.0f, t2 = len2 / v * 60.0f;
  Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), r + 0.1f, b.wind + (int)(t1 + t2) + 20);
  if (m) {
    m->yaw = b.act_yaw;
    m->len = b.lane + r;
    m->fire_at = b.wind;
    m->crash = b.crash;
  }
  if (!bounce) return;
  m = marker_new(g, MK_LANE, v3(b.aim.x, 0.0f, b.aim.z), r + 0.1f, b.wind + (int)(t1 + t2) + 20);
  if (!m) return;
  m->yaw = yaw_of(b.way.x - b.aim.x, b.way.z - b.aim.z);
  m->len = len2 + r;
  m->fire_at = b.wind + (int)t1;                   // it fills until the bounce
  m->crash = true;
}

// The roll along a lane marked towards the target (at least ROLL_MIN free): if it ends against an obstacle,
// the bounce (the direction mirrored on the obstacle; straight back if that way is not free) along a second
// lane, at least BOUNCE_MIN free. False if there is no such lane.
bool begin_roll(Game& g) {
  Boss& b = g.boss;
  if (!has_target(g)) return false;
  const Vec3 t = g.pl[b.target].pos;
  const float yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z), r = boss_r(g);
  bool wall;
  const float free = lane_free(g, b.pos, yaw, r, ROLL_MAX, false, &wall);
  if (free < ROLL_MIN) return false;
  act_begin(g, FD_ROLL);
  b.wind = wind_of(g, ROLL_WIND);
  b.act_yaw = yaw;
  b.lane = free;
  b.crash = wall;
  b.check = b.pos;                                 // where the lane starts (the roll hits only inside it)
  b.stuck_n = 0;
  if (wall) {
    const Vec3 d = dir_yaw(yaw), at = b.pos + d * free;
    const Vec3 n = away_from_wall(g, at, r);
    Vec3 back = d * -1.0f;
    if (n.x != 0.0f || n.z != 0.0f) {
      const float dn = d.x * n.x + d.z * n.z;
      if (dn < -0.05f) back = normalize(v3(d.x - 2.0f * dn * n.x, 0.0f, d.z - 2.0f * dn * n.z));
    }
    bool wall2;
    float yaw2 = yaw_of(back.x, back.z);
    float free2 = lane_free(g, at, yaw2, r, BOUNCE_MAX, false, &wall2);
    if (free2 < BOUNCE_MIN) {                      // the mirror goes nowhere: straight back the way it came
      yaw2 = d_wrap_pi(yaw + D_PI);
      free2 = lane_free(g, at, yaw2, r, BOUNCE_MAX, false, &wall2);
    }
    if (free2 >= BOUNCE_MIN) {
      b.stuck_n = 1;
      b.aim = at;
      b.way = at + dir_yaw(yaw2) * free2;
    }
  }
  roll_marks(g, ROLL_V[stage_of(g)] * diff_speed(g));
  ev_sound(g, SND_BOULDER, b.pos);
  return true;
}

// The lane of the bounce goes away: the moon has left it.
void first_lane_off(Game& g) {
  const Boss& b = g.boss;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    const bool first = m.alive && m.kind == MK_LANE && dist2d(m.pos, b.check) < 0.01f && fabsf(d_wrap_pi(m.yaw - b.act_yaw)) < 1e-3f;
    if (first && m.life > m.t + 4) m.life = m.t + 4;
  }
}

// Along the lane in progress at `speed`: whoever it finds on the ground inside its mark (not behind where it
// starts) takes dmg, once in the move, and is thrown aside. True when the lane is run (or something is in the
// way).
bool run_lane(Game& g, float speed, float dmg) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  const float r = boss_r(g), adv = fminf(speed * DT, b.lane - b.run);
  const float nx = b.pos.x + d.x * adv, nz = b.pos.z + d.z * adv;
  const bool ok = adv > 1e-4f && fits(g, nx, nz, r - 0.02f);
  if (ok) {
    b.pos.x = nx;
    b.pos.z = nz;
    b.run += adv;
    b.face = b.act_yaw;
    b.phase += adv / r;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > HIT_TOP || dist2d(p.pos, b.pos) > r + PL_R + 0.1f) continue;
    const float along = (p.pos.x - b.check.x) * d.x + (p.pos.z - b.check.z) * d.z;
    if (along < -PL_R) continue;                   // behind where the lane starts: out of its mark
    b.hitmask |= (uint8_t)(1u << j);
    const float side = (p.pos.x - b.pos.x) * d.z - (p.pos.z - b.pos.z) * d.x;
    const Vec3 n = side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    hurt_player(g, j, dmg * diff_dmg(g), p.pos - n - d * 0.3f, 9.0f);
    add_shake(g, 0.15f);
  }
  if ((b.act_t & 3) == 0)
    puff(g, b.pos - d * (0.6f * r) + v3(0, 0.15f, 0), PK_PUFF, PC_MARS_DUST, v3(-d.x * 1.2f, 0.7f, -d.z * 1.2f), 0.7f + 0.4f * r, 20);
  return !ok || b.run >= b.lane - 1e-3f;
}

void roll_update(Game& g) {
  Boss& b = g.boss;
  if (b.act_t < b.wind) {                          // the lanes filling: it turns to the first one and rocks
    face_yaw_to(g, b.act_yaw, 6.0f);
    if (b.act_t == b.wind - 12) b.sq_v -= 2.0f;
    return;
  }
  const float r = boss_r(g);
  if (!run_lane(g, ROLL_V[stage_of(g)] * diff_speed(g), ROLL_DMG)) return;
  const Vec3 d = dir_yaw(b.act_yaw);
  if (b.stuck_n > 0 && dist2d(b.pos, b.aim) < 0.05f) {   // against the wall: the bounce, along the second lane
    first_lane_off(g);
    b.pos = b.aim;
    b.check = b.aim;
    b.act_yaw = yaw_of(b.way.x - b.aim.x, b.way.z - b.aim.z);
    b.lane = dist2d(b.way, b.aim);
    b.run = 0.0f;
    b.crash = true;
    b.stuck_n = 0;
    b.face = b.act_yaw;
    burst(g, b.pos + d * r + v3(0, 0.9f, 0), 10, PC_BASALT, 4.0f);
    dust_ring(g, b.pos + d * (0.8f * r), 6, 0.5f, 1.2f, 2.0f);
    add_shake(g, 0.3f);
    ev_sound(g, SND_WORM_SLAM, b.pos + d * r);
    b.sq_v -= 2.5f;
    return;
  }
  lane_marks_off(g);                               // the end of the roll: a bump against the obstacle, a rest
  if (b.crash || b.run < b.lane - 0.3f) {
    add_shake(g, 0.22f);
    burst(g, b.pos + d * r + v3(0, 0.8f, 0), 8, PC_BASALT, 3.0f);
    ev_sound(g, SND_WORM_SLAM, b.pos + d * r);
    b.sq_v -= 2.0f;
  }
  act_begin(g, FD_REST);
}

// --- Deimos dashes and shoots its splinters -------------------------------------------------------------------

// The lane of a dash from Deimos towards hero j: through them and DASH_PAST beyond, at most DASH_LEN, free for
// its body; at least DASH_MIN.
bool dash_lane(Game& g, int j, float* yaw, float* len) {
  const Vec3 c = g.boss.pos;
  if (!in_play(g, j)) return false;
  const Vec3 p = g.pl[j].pos;
  const float d = dist2d(p, c);
  if (d < 0.3f) return false;
  *yaw = yaw_of(p.x - c.x, p.z - c.z);
  bool wall;
  *len = lane_free(g, c, *yaw, DEIMOS_R, fminf(d + DASH_PAST, DASH_LEN), false, &wall);
  return *len >= DASH_MIN;
}

// The next dash: its lane marked towards the target (or the nearest hero it has a lane to). False: none.
bool dash_mark(Game& g) {
  Boss& b = g.boss;
  float yaw = 0.0f, len = 0.0f;
  bool ok = has_target(g) && dash_lane(g, b.target, &yaw, &len);
  if (!ok) {
    float bd = 1e30f;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      float y, l;
      if (j == b.target || !dash_lane(g, j, &y, &l)) continue;
      const float d = dist2d(g.pl[j].pos, b.pos);
      if (d < bd) { bd = d; yaw = y; len = l; ok = true; }
    }
  }
  if (!ok) return false;
  const float v = DASH_V[stage_of(g)] * diff_speed(g);
  b.wind = DASH_WIND[stage_of(g)];
  b.end_t = b.act_t;
  b.act_yaw = yaw;
  b.lane = len;
  b.run = 0.0f;
  b.check = b.pos;
  b.hitmask = 0;
  Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), DEIMOS_R + 0.1f, b.wind + (int)(len / v * 60.0f) + 8);
  if (m) {
    m->yaw = yaw;
    m->len = len + DEIMOS_R;
    m->fire_at = b.wind;
  }
  b.sq_v -= 1.5f;
  return true;
}

bool dash_begin(Game& g) {
  Boss& b = g.boss;
  float yaw, len;
  bool any = false;
  for (int j = 0; j < MAX_PLAYERS && !any; ++j) any = dash_lane(g, j, &yaw, &len);
  if (!any) return false;
  act_begin(g, FD_DASH);
  b.stuck_n = 0;
  return dash_mark(g);
}

void dash_update(Game& g) {
  Boss& b = g.boss;
  const int t = b.act_t - b.end_t;
  if (t < b.wind) {                                // its lane filling: it turns to it and crouches
    face_yaw_to(g, b.act_yaw, 9.0f);
    return;
  }
  if (t == b.wind) {
    b.phase = 0.0f;
    b.sq_v += 2.0f;
    ev_sound(g, SND_BOSS_SWEEP, b.pos);
  }
  if (!run_lane(g, DASH_V[stage_of(g)] * diff_speed(g), DASH_DMG)) return;
  lane_marks_off(g);
  dust_ring(g, b.pos, 6, DEIMOS_R, 1.0f, 1.6f);
  b.sq_v -= 2.0f;
  if (++b.stuck_n < DASHES && dash_mark(g)) return;   // the next lane at once, from where it stopped
  act_begin(g, FD_REST);
}

// The ring: Deimos spins while its spokes are marked, the first one at the target; when they are full, a
// splinter along every spoke. A spoke goes from its middle as far as the splinter flies (SPLINTER_RANGE out
// of its skin, less if something stops the splinters before).
bool ring_begin(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g), n = RING_N[st];
  const float a0 = has_target(g) ? yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z) : b.face;
  act_begin(g, FD_RING);
  b.wind = wind_of(g, RING_WIND);
  b.act_yaw = a0;
  const float v = SPLINTER_V[st] * diff_speed(g), out = DEIMOS_R + SPLINTER_OUT;
  for (int k = 0; k < n; ++k) {
    const float yaw = d_wrap_pi(a0 + D_TWO_PI * (float)k / (float)n);
    const Vec3 u = dir_yaw(yaw), a = v3(b.pos.x + u.x * out, SPLINTER_Y, b.pos.z + u.z * out);
    float t = 1.0f;
    int hx, hz;
    if (!level_trace(&g.L, a, a + u * SPLINTER_RANGE, &t, &hx, &hz)) t = 1.0f;
    const float len = SPLINTER_RANGE * t;
    Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), SPOKE_HW, b.wind + (int)(len / v * 60.0f) + 4);
    if (!m) continue;
    m->yaw = yaw;
    m->len = out + len;
    m->fire_at = b.wind;
    m->crash = t < 1.0f;
  }
  ev_sound(g, SND_DEVIL_WHIRL, b.pos);
  return true;
}

// The splinters of the ring, one along each of its spokes (the marks made when the ring began: from its
// middle, as wide as a spoke, full now), as far as its spoke goes.
void ring_fire(Game& g) {
  Boss& b = g.boss;
  const float v = SPLINTER_V[stage_of(g)] * diff_speed(g), out = DEIMOS_R + SPLINTER_OUT;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_LANE || m.fire_at != b.wind || fabsf(m.r - SPOKE_HW) > 1e-4f || m.t > b.act_t + 1 ||
        dist2d(m.pos, b.pos) > 0.01f)
      continue;
    const Vec3 u = dir_yaw(m.yaw);
    Shot* s = shot_new(g, SK_SPLINTER, -2, v3(b.pos.x + u.x * out, SPLINTER_Y, b.pos.z + u.z * out), u * v);
    if (!s) continue;
    s->left = m.len - out;
    s->dmg = SPLINTER_DMG * diff_dmg(g);
    s->r = SPLINTER_R;
  }
  burst(g, b.pos + v3(0, 0.9f, 0), 10, PC_STONE, 4.0f);
  add_shake(g, 0.15f);
  ev_sound(g, SND_SHARD, b.pos);
  b.sq_v += 3.0f;
}

int splinters_flying(const Game& g) {
  int n = 0;
  for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == SK_SPLINTER && g.sh[i].owner == -2;
  return n;
}

void ring_update(Game& g) {
  Boss& b = g.boss;
  if (b.act_t < b.wind) {                          // spinning faster and faster: dust around it
    if (b.act_t % 6 == 0) {
      const float a = (float)b.act_t * 0.9f;
      const Vec3 at = b.pos + v3(d_cos(a) * DEIMOS_R, 0.2f, d_sin(a) * DEIMOS_R);
      puff(g, at, PK_PUFF, PC_MARS_DUST, v3(d_sin(a) * 2.0f, 0.8f, -d_cos(a) * 2.0f), 1.0f, 20);
    }
    return;
  }
  if (b.act_t == b.wind) ring_fire(g);
  if ((b.act_t > b.wind + 10 && splinters_flying(g) == 0) || b.act_t >= RING_MAX) act_begin(g, FD_REST);
}

// --- the phases ------------------------------------------------------------------------------------------------

// At 2/3 and at 1/3 of the health (after the card choice): the eclipse.
void roar_begin(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, FD_ROAR);
  b.wind = ROAR_T;
  b.under = false;
  add_shake(g, 0.35f);
  show_msg(g, stage <= 1 ? tr("SI ARRABBIANO!") : tr("SONO FURIOSE!"), tr("le lune vanno più veloci"), 0xFF8A5C, 2, 120);
  ev_sound(g, SND_MOON_RISE, b.pos);
  plat_log("boss: fase %d, l'eclissi (fotogramma %u)", stage + 1, g.tick);
}

void roar_update(Game& g) {
  Boss& b = g.boss;
  if (has_target(g)) face_toward(g, g.pl[b.target].pos, 2.0f);
  if (b.act_t == ROAR_ALIGN) {                     // aligned: the roar
    add_shake(g, 0.45f);
    dust_ring(g, b.pos, 16, radius_of(b.form) + 0.6f, 1.6f, 3.2f);
    ev_sound(g, SND_MOONS_ROAR, b.pos);
    b.sq_v += 2.5f;
  }
  if (b.act_t == ROAR_VOLLEY) {                    // a meteorite at every hero (two at the target in the last phase)
    for (int j = 0; j < MAX_PLAYERS; ++j)
      if (in_play(g, j)) meteor_at(g, j, v3(0, 0, 0));
    if (b.stage >= 2 && has_target(g)) {
      const Vec3 off = dir_yaw(b.face + D_HALF_PI) * 2.6f;
      meteor_at(g, b.target, off);
    }
  }
  if (b.act_t >= b.wind) {
    b.shots = METEOR_EVERY[stage_of(g)];           // the next one a little sooner than usual
    act_begin(g, FD_REST);
  }
}

// The next attack (after the rest): the change after ATTACKS of them; otherwise the two moves of the moon down
// in turn (the roll only with a free lane, the dashes only with a lane to some hero).
void next_attack(Game& g) {
  Boss& b = g.boss;
  if (b.alt >= ATTACKS[stage_of(g)] && begin_switch(g)) return;
  bool ok;
  if (b.form == FORM_FOBOS) ok = b.last[FORM_FOBOS] != FD_ROLL ? (begin_roll(g) || begin_jump(g)) : (begin_jump(g) || begin_roll(g));
  else ok = b.last[FORM_DEIMOS] != FD_DASH ? (dash_begin(g) || ring_begin(g)) : (ring_begin(g) || dash_begin(g));
  if (ok) {
    b.alt++;
    return;
  }
  act_begin(g, FD_REST);
  b.act_t = REST_T[stage_of(g)] - 30;              // nobody to go for: it looks again in half a second
}

void rest_update(Game& g) {
  Boss& b = g.boss;
  if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
  if (b.act_t < REST_T[stage_of(g)]) return;
  // First, if it is the time, the card choice and the eclipse (at 2/3 and at 1/3 of the health).
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                     // the choice at the end of this step (game.cpp), then the eclipse
      b.act_t = REST_T[stage_of(g)] - 1;
      return;
    }
    roar_begin(g, stage);
    return;
  }
  next_attack(g);
}

}  // namespace

float moons_hurt(const Game& g, float dmg) {
  if (g.boss.under) return 0.0f;                   // in the air (shots and bombs do not even reach it)
  return g.boss.act == FD_ROAR ? dmg * ROAR_HURT_K : dmg;
}

// Running along its last lane (the bots: behind it there is no risk). Not along the first lane of a roll that
// bounces: the lane after the bounce is still to come.
bool moons_on_lane(const Game& g) {
  const Boss& b = g.boss;
  if (b.act == FD_ROLL) return b.act_t >= b.wind && b.stuck_n == 0;
  return b.act == FD_DASH && b.act_t - b.end_t >= b.wind;
}

bool moons_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= FD_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  b.under = false;
  switch (act) {
    case FD_ROLL:
    case FD_JUMP:
      set_form(b, FORM_FOBOS);
      return act == FD_ROLL ? begin_roll(g) : begin_jump(g);
    case FD_DASH:
    case FD_RING:
      set_form(b, FORM_DEIMOS);
      return act == FD_DASH ? dash_begin(g) : ring_begin(g);
    case FD_SWITCH: return begin_switch(g);
    case FD_ROAR: roar_begin(g, b.stage); return true;
    default: act_begin(g, act); return true;
  }
}

void moons_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, FOBOS_R, FIT_MID);
  set_form(b, FORM_FOBOS);
  b.pos = boss_spot(g, FOBOS_R);
  b.target = -1;
  b.act = FD_NONE;
  b.last[0] = b.last[1] = FD_NONE;
  b.cd = START_WAIT;
  b.shots = 2 * METEOR_EVERY[0];
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  b.sky = v3(b.pos.x, SKY_Y, b.pos.z);             // over Phobos at first, then over the fight
  sky_step(g);
  g.boss_seq = 0;
}

void moons_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: the moon in the sky falls, both crumble into the dust
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.under = false;
    b.roar = 0;
    boss_sweep_away(g, PC_BASALT);
    ev_sound(g, SND_MOONS_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 2.0f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, PK_PUFF, (k & 1) ? PC_MARS_DUST : PC_BASALT, vel, 1.6f, life);
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_BASALT, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("FOBOS E DEIMOS SCONFITTI!"), tr("il cielo di Marte torna sereno"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: Fobos e Deimos (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  sky_step(g);
  meteors_step(g);
  if (b.act == FD_NONE) {                          // at the start: a moment still
    if (has_target(g)) face_toward(g, g.pl[b.target].pos, 2.0f);
    if (--b.cd <= 0) act_begin(g, FD_REST);
    return;
  }
  b.act_t++;
  switch (b.act) {
    case FD_REST:
      rest_update(g);
      break;
    case FD_ROLL:
      roll_update(g);
      break;
    case FD_JUMP:
      if (b.act_t == b.wind / 3) {                 // up in the air after a third of the move: nothing hits it, nobody bumps into it
        b.under = true;
        dust_ring(g, b.pos, 10, FOBOS_R, 1.3f, 2.0f);
        b.sq_v += 3.0f;
      }
      if (b.act_t < b.wind / 3) b.sq_v -= 0.4f;    // crouching
      if (b.act_t < b.wind) break;
      land(g, b.aim);
      act_begin(g, FD_REST);
      break;
    case FD_SWITCH:
      if (b.act_t == SWITCH_T / 2) set_form(b, b.form == FORM_FOBOS ? FORM_DEIMOS : FORM_FOBOS);   // the other falls now
      if (b.act_t < SWITCH_T) break;
      land(g, b.aim);
      plat_log("boss: ora e' giu' %s (fotogramma %u)", b.form == FORM_FOBOS ? "Fobos" : "Deimos", g.tick);
      act_begin(g, FD_REST);
      break;
    case FD_ROAR:
      roar_update(g);
      break;
    case FD_DASH:
      dash_update(g);
      break;
    case FD_RING:
      ring_update(g);
      break;
    default:
      act_begin(g, FD_REST);
      break;
  }
}

}  // namespace marte

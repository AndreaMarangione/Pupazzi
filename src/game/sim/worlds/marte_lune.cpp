// Mars's boss (0.8): Phobos and Deimos, in its arena La Caldera del Monte Olimpo. One boss (one Boss, one
// health, the bar of FOBOS E DEIMOS) with two bodies: one moon is down in the arena (Boss::form, its size
// in Boss::body_r, body_h when it is not the row's) and the other is up in the sky (Boss::sky: nothing hits
// it, the view draws it there and its meteorites start from there). Its row is in BOSSES
// (worlds/registry.cpp), its actions (FD_*) in worlds/marte.h.
//
// PLACEHOLDER of the contract of Mars (docs/pianeti/marte.md, slice M2): a simple cycle that works with the
// common mechanics. The moon down rolls along a lane marked towards a hero (FD_ROLL) and jumps onto a
// circle marked under a hero, with the shock wave (FD_JUMP); the moon in the sky drops a meteorite with
// its red circle every few seconds (SK_METEOR); after two attacks the change (FD_SWITCH): the moon down
// flies up into the sky, the other one falls on a marked circle with the wave. At 2/3 and at 1/3 of the
// health the card choice, then the roar of the two moons (FD_ROAR) and everything goes faster. No dashes
// of Deimos, no ring of splinters (SK_SPLINTER) yet: the final moons are written in this file.
#include "game/sim/worlds/marte.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace marte {

using namespace mon;

namespace {

// The two moons: radius of each (Phobos's as its row in BOSSES, where its height is too), Deimos's height;
// damage of their blows.
const float FOBOS_R = 1.5f, DEIMOS_R = 0.9f, DEIMOS_H = 2.0f;
const float ROLL_DMG = 24.0f, LAND_DMG = 22.0f, WAVE_DMG = 16.0f, METEOR_DMG = 18.0f;
const float ROLL_LEN = 12.0f, LAND_R = 2.5f, WAVE_R = 6.0f, METEOR_R = 1.1f, SKY_Y = 9.0f;
const int ROLL_WIND = 50, JUMP_WIND = 60, SWITCH_T = 70, ROAR_T = 70, START_WAIT = 90, WAVE_T = 60;
const float ROLL_V[3] = { 8.0f, 9.0f, 10.0f };      // m/s, by stage
const int REST_T[3] = { 70, 55, 40 };                // frames between two attacks
const int METEOR_EVERY[3] = { 150, 115, 85 };        // frames between two meteorites
const int ATTACKS_PER_FORM = 2;                      // the change after this many attacks

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }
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

// The moon in the sky: high over the north of the arena, going slowly round.
void sky_step(Game& g) {
  const Vec3 c = arena_mid(g);
  const float a = (float)g.tick * 0.004f;
  g.boss.sky = v3(c.x + 5.0f * d_sin(a), SKY_Y, c.z - 6.0f + 2.0f * d_cos(a));
}

// The nearest hero in play (those not hidden first): kept for at least two seconds.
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
  if (act == FD_ROLL || act == FD_JUMP) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
}

// Whoever is on the ground within r of c: dmg, pushed away from c.
void land_hit(Game& g, Vec3 c, float r, float dmg) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 0.6f || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg * diff_dmg(g), c, 7.0f);
  }
}

// A moon comes down at c: the blow in the circle, the shock wave, dust and a shake.
void land(Game& g, Vec3 c) {
  Boss& b = g.boss;
  b.pos = c;
  b.under = false;
  land_hit(g, c, LAND_R, LAND_DMG);
  wave_new(g, c, WAVE_R, WAVE_T, WAVE_DMG * diff_dmg(g));
  for (int k = 0; k < 12; ++k) {
    const float a = D_TWO_PI * (float)k / 12.0f;
    puff(g, c + v3(d_cos(a) * radius_of(b.form), 0.2f, d_sin(a) * radius_of(b.form)), PK_PUFF, PC_MARS_DUST,
         v3(d_cos(a) * 2.5f, 1.2f, d_sin(a) * 2.5f), 1.5f, 32);
  }
  add_shake(g, 0.35f);
  ev_sound(g, SND_MOON_FALL, c);
  b.sq_v -= 3.0f;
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
  b.under = true;                                // both up in the air: nothing hits them, nobody bumps into them
  b.check = b.pos;                               // where the one that goes up was (the drawing)
  marker_new(g, MK_LOB, spot, LAND_R, SWITCH_T + 2);    // (still on the ground in the frame it falls)
  act_begin(g, FD_SWITCH);
  b.wind = SWITCH_T;
  ev_sound(g, SND_MOON_RISE, b.pos);
  return true;
}

// The roll along a lane marked towards the target (at least 3 m free). False if there is no such lane.
bool begin_roll(Game& g) {
  Boss& b = g.boss;
  if (!has_target(g)) return false;
  const Vec3 t = g.pl[b.target].pos;
  const float yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z), r = boss_r(g);
  bool wall;
  const float free = lane_free(g, b.pos, yaw, r, ROLL_LEN, false, &wall);
  if (free < 3.0f) return false;
  b.act_yaw = yaw;
  b.lane = free;
  b.crash = wall;
  b.check = b.pos;                               // where the lane starts (the roll hits only inside it)
  Marker* mk = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), r + 0.1f, ROLL_WIND + (int)(free / ROLL_V[stage_of(g)] * 60.0f) + 20);
  if (mk) {
    mk->yaw = yaw;
    mk->len = free + r;
    mk->fire_at = ROLL_WIND;
    mk->crash = wall;
  }
  act_begin(g, FD_ROLL);
  b.wind = ROLL_WIND;
  return true;
}

// The jump onto a circle marked under the target (where it fits). False if it fits nowhere near.
bool begin_jump(Game& g) {
  Boss& b = g.boss;
  if (!has_target(g)) return false;
  Vec3 spot;
  if (!landing_spot(g, g.pl[b.target].pos, boss_r(g), &spot)) return false;
  b.aim = spot;
  b.check = b.pos;                               // where it jumped from (the drawing)
  marker_new(g, MK_LOB, spot, LAND_R, JUMP_WIND + 2);   // (still on the ground in the frame it lands)
  act_begin(g, FD_JUMP);
  b.wind = JUMP_WIND;
  ev_sound(g, SND_MOON_RISE, b.pos);
  return true;
}

// At 2/3 and at 1/3 of the health (after the card choice): the roar of the two moons, everything faster.
void roar_begin(Game& g) {
  Boss& b = g.boss;
  act_begin(g, FD_ROAR);
  b.wind = b.roar = ROAR_T;
  add_shake(g, 0.35f);
  show_msg(g, b.stage <= 1 ? tr("SI ARRABBIANO!") : tr("SONO FURIOSE!"), tr("le lune vanno più veloci"), 0xFF8A5C, 2, 120);
  ev_sound(g, SND_MOONS_ROAR, b.pos);
  plat_log("boss: fase %d (fotogramma %u)", b.stage + 1, g.tick);
}

// The next attack (after the rest): the change after ATTACKS_PER_FORM of them (after every one in the
// last phase), otherwise the roll and the jump in turn (the roll only with a free lane).
void next_attack(Game& g) {
  Boss& b = g.boss;
  if ((b.alt >= ATTACKS_PER_FORM || (stage_of(g) == 2 && b.alt >= 1)) && begin_switch(g)) return;
  b.alt++;
  const bool roll_first = b.last[0] != FD_ROLL;
  if (roll_first ? (begin_roll(g) || begin_jump(g)) : (begin_jump(g) || begin_roll(g))) return;
  act_begin(g, FD_REST);
  b.act_t = REST_T[stage_of(g)] - 30;            // nobody to go for: it looks again in half a second
}

// A meteorite from the moon in the sky at a hero (in turn), where they will be shortly: its red circle.
void meteor(Game& g) {
  Boss& b = g.boss;
  int who[MAX_PLAYERS], n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j)) who[n++] = j;
  if (n == 0) return;
  const Player& p = g.pl[who[(g.boss_seq + b.shots) % n]];
  const Vec3 dest = p.pos + v3(p.vx * 0.5f, 0.0f, p.vz * 0.5f);
  if (level_zone_at(&g.L, dest.x, dest.z) != g.zone) return;
  lob(g, SK_METEOR, -2, b.sky, dest, 1.3f, METEOR_DMG * diff_dmg(g), METEOR_R, METEOR_R);
  ev_sound(g, SND_METEOR, b.sky);
}

}  // namespace

float moons_hurt(const Game& g, float dmg) {
  if (g.boss.under) return 0.0f;
  return g.boss.act == FD_ROAR ? dmg * 0.25f : dmg;
}

bool moons_on_lane(const Game& g) { return g.boss.act == FD_ROLL && g.boss.act_t >= ROLL_WIND; }

bool moons_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= FD_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  b.under = false;
  switch (act) {
    case FD_ROLL: return begin_roll(g);
    case FD_JUMP: return begin_jump(g);
    case FD_SWITCH: return begin_switch(g);
    case FD_ROAR: roar_begin(g); return true;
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
  b.shots = METEOR_EVERY[0];
  sky_step(g);
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void moons_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: both moons fall apart in the dust
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  sky_step(g);
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.act = FD_NONE;
    b.under = false;
    boss_sweep_away(g, PC_BASALT);
    ev_sound(g, SND_MOONS_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 2.0f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      puff(g, at, PK_PUFF, (k & 1) ? PC_MARS_DUST : PC_BASALT, vel, 1.6f, 70 + (int)(rng_next(g) % 40u));
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_BASALT, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("FOBOS E DEIMOS SCONFITTI!"), tr("il cielo di Marte torna sereno"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: Fobos e Deimos (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  // The moon in the sky drops its meteorites whatever the other one is doing (not while they change).
  const int st = stage_of(g);
  if (b.act != FD_NONE && b.act != FD_SWITCH && --b.shots <= 0) {
    b.shots = METEOR_EVERY[st];
    meteor(g);
  }
  if (b.act == FD_NONE) {                         // at the start: a moment still
    if (has_target(g)) face_toward(g, g.pl[b.target].pos, 2.0f);
    if (--b.cd <= 0) act_begin(g, FD_REST);
    return;
  }
  b.act_t++;
  switch (b.act) {
    case FD_REST: {
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act_t < REST_T[st]) break;
      // First, if it is the time, the card choice and the roar (at 2/3 and at 1/3 of the health).
      const int stage = b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0);
      if (stage > b.stage) {
        if (cards_enabled(g) && stage > g.boss_thirds) {
          g.boss_card_due = stage;                 // the choice at the end of this step (game.cpp), then the roar
          b.act_t = REST_T[st] - 1;
          break;
        }
        b.stage = stage;
        roar_begin(g);
        break;
      }
      next_attack(g);
      break;
    }
    case FD_ROLL: {
      if (b.act_t < ROLL_WIND) {                  // the lane filling
        face_toward(g, b.pos + dir_yaw(b.act_yaw), 6.0f);
        break;
      }
      const Vec3 d = dir_yaw(b.act_yaw);
      const float r = boss_r(g), step = ROLL_V[st] * diff_speed(g) * DT;
      const float nx = b.pos.x + d.x * step, nz = b.pos.z + d.z * step;
      const bool ok = b.run + step <= b.lane + 0.01f && fits(g, nx, nz, r - 0.02f);
      if (ok) {
        b.pos.x = nx;
        b.pos.z = nz;
        b.run += step;
        b.face = b.act_yaw;
        b.phase += step / r;
      }
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > 1.0f || dist2d(p.pos, b.pos) > r + PL_R + 0.1f) continue;
        const float along = (p.pos.x - b.check.x) * d.x + (p.pos.z - b.check.z) * d.z;
        if (along < -PL_R) continue;               // behind where the lane starts: out of its mark
        b.hitmask |= (uint8_t)(1u << j);
        const float side = (p.pos.x - b.pos.x) * d.z - (p.pos.z - b.pos.z) * d.x;
        const Vec3 n = side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
        hurt_player(g, j, ROLL_DMG * diff_dmg(g), p.pos - n - d * 0.3f, 9.0f);
        add_shake(g, 0.15f);
      }
      if ((b.act_t & 3) == 0) puff(g, b.pos + v3(0, 0.15f, 0), PK_PUFF, PC_MARS_DUST, v3(-d.x, 0.6f, -d.z), 1.0f, 18);
      if (!ok) {                                  // the end of the lane, or against the wall: a bump and a rest
        lane_marks_off(g);
        if (b.crash || b.run < b.lane - 0.3f) {
          add_shake(g, 0.2f);
          burst(g, b.pos + v3(d.x * r, 0.8f, d.z * r), 8, PC_BASALT, 3.0f);
        }
        act_begin(g, FD_REST);
      }
      break;
    }
    case FD_JUMP:
      if (b.act_t == JUMP_WIND / 3) b.under = true;     // up in the air after a third of the move: nothing hits it, nobody bumps into it
      if (b.act_t < JUMP_WIND) break;
      land(g, b.aim);
      act_begin(g, FD_REST);
      break;
    case FD_SWITCH:
      if (b.act_t == SWITCH_T / 2) set_form(b, b.form == FORM_FOBOS ? FORM_DEIMOS : FORM_FOBOS);   // the other one falls now
      if (b.act_t < SWITCH_T) break;
      land(g, b.aim);
      plat_log("boss: ora e' giu' %s (fotogramma %u)", b.form == FORM_FOBOS ? "Fobos" : "Deimos", g.tick);
      act_begin(g, FD_REST);
      break;
    case FD_ROAR:
      if (b.act_t >= ROAR_T) act_begin(g, FD_REST);
      break;
    default:
      act_begin(g, FD_REST);
      break;
  }
}

}  // namespace marte

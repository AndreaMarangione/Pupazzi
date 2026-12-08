// Mercury's boss (0.10): the winged messenger, in its arena Caloris (a plain of craters with four spires of rock). It
// flies round the arena high up (Boss::fly_h: nothing hits it, the view draws its shadow on the ground), lands at the
// foot of a spire, and there it can be hit while it makes its moves; then up into the air again. Its row is in BOSSES
// (worlds/registry.cpp), its actions (MS_*) and what the drawing reads of them in worlds/mercurio.h; the spires are
// Level::spire (level.cpp finds them: the arena must have BossDef::spires of them).
//
// PLACEHOLDER of the contract of Mercury (docs/pianeti/mercurio.md, slice M2): a simple cycle that works with the
// common mechanics (the flight: boss_fly; the flare of the sun: sun_flare; the feathers: SK_FEATHER along their spokes
// marked, as the splinters of Deimos). Landed: the fan of five feathers (MS_FEATHERS), the dive across the arena to the
// spire in front along a lane marked one second (MS_DIVE: whoever is in it is struck aside). At 2/3 and at 1/3 of the
// health the card choice, then "IL MESSAGGERO ACCELERA!" (MS_ACCEL): the flare of the sun, and everything goes faster.
// The final messenger is written in this file.
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace mercurio {

using namespace mon;

namespace {

const float MESSENGER_R = 1.3f;                       // the row's radius (boss_r)
// The blows (damage in round 1 with one hero: diff_dmg scales them).
const float LAND_R = 2.0f, LAND_DMG = 10.0f, LAND_KNOCK = 6.0f;
const int FEATHERS = 5;
const float FEATHER_STEP = 0.32f, FEATHER_RANGE = 12.0f, FEATHER_HALF = 0.3f, FEATHER_Y = 0.8f, FEATHER_R = 0.2f;
const float FEATHER_DMG = 14.0f, FEATHER_OUT = 0.3f;
const float DIVE_DMG = 26.0f, DIVE_KNOCK = 8.0f, DIVE_LOW = 0.8f;
// Times (frames) and speeds, by stage where they change.
const float FLY_V[3] = { 5.0f, 6.0f, 7.0f };          // m/s round the arena
const float FEATHER_V[3] = { 9.0f, 10.0f, 11.0f };
const float DIVE_V[3] = { 12.0f, 14.0f, 16.0f };
const int FLY_T[3] = { 240, 200, 160 };               // in the air before it lands
const int PERCH_REST[3] = { 50, 40, 30 };             // landed, between two moves
const int ATTACKS[3] = { 2, 2, 3 };                   // moves landed before it rises again
const int START_WAIT = 90;
const float FLY_RING = 6.0f, ACCEL_K = 0.25f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }

// Middle of the arena (its zone), on the ground.
Vec3 arena_mid(const Game& g) {
  const ZoneDef& z = g.L.zones[g.zone];
  return v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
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
  if (dist2d(p, b.pos) < 0.05f) return;
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(p.x - b.pos.x, p.z - b.pos.z) - b.face), -rate * DT, rate * DT));
}

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  if (act == MS_FEATHERS || act == MS_DIVE) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
}

// Where it lands at spire i: at its foot, on the side of the middle of the arena (level.cpp made sure the ground round
// a spire is free and in the arena). Without spires (never in a map that passes level.cpp): the middle.
Vec3 landing(const Game& g, int i) {
  const Vec3 c = arena_mid(g);
  if (i < 0 || i >= g.L.nspires) return c;
  const Vec3 s = g.L.spire[i];
  float dx = c.x - s.x, dz = c.z - s.z;
  const float l = sqrtf(dx * dx + dz * dz);
  if (l < 0.01f) {
    dx = 0.0f;
    dz = 1.0f;
  } else {
    dx /= l;
    dz /= l;
  }
  const float out = g.L.spire_r[i] + MESSENGER_R + 0.3f;
  return v3(s.x + dx * out, 0.0f, s.z + dz * out);
}

// The spire to land at: the one whose foot is nearest to its target (not the one it has just left, if there are others).
int spire_near_target(const Game& g) {
  const Boss& b = g.boss;
  const Vec3 t = has_target(g) ? g.pl[b.target].pos : arena_mid(g);
  int best = -1;
  float bd = 1e30f;
  for (int i = 0; i < g.L.nspires; ++i) {
    if (i == b.den && g.L.nspires > 1) continue;
    const float d = dist2d(landing(g, i), t);
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}

// The spire in front: the one whose foot is farthest from where it is, with a free way to it (-1 none).
int spire_in_front(const Game& g) {
  const Boss& b = g.boss;
  int best = -1;
  float bd = 0.0f;
  for (int i = 0; i < g.L.nspires; ++i) {
    if (i == b.den) continue;
    const Vec3 to = landing(g, i);
    const float d = dist2d(to, b.pos);
    if (d <= bd || level_blocked(&g.L, b.pos + v3(0, 1.0f, 0), to + v3(0, 1.0f, 0))) continue;
    bd = d;
    best = i;
  }
  return best;
}

// --- the moves ---

void begin_fly(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MS_FLY);
  b.wind = FLY_T[stage_of(g)];
  b.alt = 0;
  const Vec3 c = arena_mid(g);
  b.run = dist2d(b.pos, c) > 0.1f ? yaw_of(b.pos.x - c.x, b.pos.z - c.z) : b.face;   // the angle it starts its round from
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
}

void begin_land(Game& g) {
  Boss& b = g.boss;
  const int i = spire_near_target(g);
  act_begin(g, MS_LAND);
  b.den = i;
  b.check = b.pos;
  b.aim = landing(g, i);
  b.wind = LAND_T;
  marker_new(g, MK_LOB, b.aim, LAND_R, LAND_T);
}

void begin_rise(Game& g) {
  act_begin(g, MS_RISE);
  g.boss.wind = RISE_T;
  ev_sound(g, SND_MESSENGER_CRY, g.boss.pos);
  plat_log("messaggero: torna in volo (vita %.0f, fotogramma %u)", (double)g.boss.hp, g.tick);
}

// The fan of feathers at its target: five spokes marked from its middle, each as far as a feather flies before a wall.
void begin_feathers(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MS_FEATHERS);
  b.act_yaw = has_target(g) ? yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z) : b.face;
  b.wind = FEATHER_WIND - 8 * stage_of(g);
  const float out = MESSENGER_R + FEATHER_OUT, v = FEATHER_V[stage_of(g)];
  for (int k = 0; k < FEATHERS; ++k) {
    const float yaw = b.act_yaw + FEATHER_STEP * (float)(k - FEATHERS / 2);
    const Vec3 u = dir_yaw(yaw), a = v3(b.pos.x + u.x * out, FEATHER_Y, b.pos.z + u.z * out);
    const float len = fist_reach(g, a, yaw, FEATHER_RANGE);
    Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), FEATHER_HALF, b.wind + (int)(len / v * 60.0f) + 4);
    if (!m) continue;
    m->yaw = yaw;
    m->len = out + len;
    m->fire_at = b.wind;
  }
}

void fire_feathers(Game& g) {
  Boss& b = g.boss;
  const float out = MESSENGER_R + FEATHER_OUT, v = FEATHER_V[stage_of(g)];
  for (int k = 0; k < FEATHERS; ++k) {
    const float yaw = b.act_yaw + FEATHER_STEP * (float)(k - FEATHERS / 2);
    const Vec3 u = dir_yaw(yaw), a = v3(b.pos.x + u.x * out, FEATHER_Y, b.pos.z + u.z * out);
    Shot* s = shot_new(g, SK_FEATHER, -2, a, u * v);
    if (!s) continue;
    s->left = fist_reach(g, a, yaw, FEATHER_RANGE);
    s->dmg = FEATHER_DMG * diff_dmg(g);
    s->r = FEATHER_R;
    s->yaw = yaw;
  }
  ev_sound(g, SND_FEATHERS, b.pos);
  b.sq_v -= 2.5f;
}

// The dive: the lane marked from its foot to the foot of the spire in front, then across low along it.
bool begin_dive(Game& g) {
  Boss& b = g.boss;
  const int i = spire_in_front(g);
  if (i < 0) return false;
  act_begin(g, MS_DIVE);
  b.check = b.pos;
  b.aim = landing(g, i);
  b.queued = i;
  b.act_yaw = yaw_of(b.aim.x - b.pos.x, b.aim.z - b.pos.z);
  b.lane = dist2d(b.aim, b.pos);
  b.run = 0.0f;
  b.wind = DIVE_WIND - 10 * stage_of(g);
  Marker* m = marker_new(g, MK_LANE, v3(b.pos.x, 0.0f, b.pos.z), DIVE_HALF, b.wind + (int)(b.lane / DIVE_V[stage_of(g)] * 60.0f) + 4);
  if (m) {
    m->yaw = b.act_yaw;
    m->len = b.lane;
    m->fire_at = b.wind;
  }
  ev_sound(g, SND_MESSENGER_CRY, b.pos);
  return true;
}

// Landed: after a rest, the card choice and the acceleration if it is the time, a move, or up again.
void perch_step(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g);
  if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
  if (b.act_t < PERCH_REST[st]) return;
  const int stage = b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                       // the choice at the end of this step (game.cpp), then the acceleration
      b.act_t = PERCH_REST[st] - 1;
      return;
    }
    b.stage = stage;
    act_begin(g, MS_ACCEL);
    b.wind = b.roar = ACCEL_T;
    return;
  }
  if (b.alt >= ATTACKS[st] || !has_target(g)) {
    begin_rise(g);
    return;
  }
  b.alt++;
  if ((b.alt & 1) == 0 && begin_dive(g)) return;
  begin_feathers(g);
}

// The heroes in the way of the dive, near where it is along its lane: struck aside, once.
void dive_hits(Game& g) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > 1.2f) continue;
    const float vx = p.pos.x - b.check.x, vz = p.pos.z - b.check.z;
    const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    if (fabsf(across) > DIVE_HALF + PL_R || along < b.run - MESSENGER_R || along > b.run + MESSENGER_R) continue;
    b.hitmask |= (uint8_t)(1u << j);
    const Vec3 n = across >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    hurt_player(g, j, DIVE_DMG * diff_dmg(g), p.pos - n, DIVE_KNOCK);
    add_shake(g, 0.12f);
  }
}

}  // namespace

float messenger_hurt(const Game& g, float dmg) {
  const Boss& b = g.boss;
  if (b.under) return 0.0f;                          // high in the air
  if (b.act == MS_ACCEL) return dmg * ACCEL_K;
  return dmg;
}

bool messenger_on_lane(const Game& g) { return g.boss.act == MS_DIVE && g.boss.act_t >= g.boss.wind; }

bool messenger_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= MS_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  switch (act) {
    case MS_FLY:
      boss_fly(g, MESSENGER_FLY_H);
      begin_fly(g);
      return true;
    case MS_LAND:
      boss_fly(g, MESSENGER_FLY_H);
      begin_land(g);
      return true;
    case MS_RISE:
      boss_fly(g, 0.0f);
      begin_rise(g);
      return true;
    default:
      break;
  }
  // The moves made landed: at the foot of the spire nearest to its target, at once.
  const int i = spire_near_target(g);
  b.den = i;
  b.pos = landing(g, i);
  boss_fly(g, 0.0f);
  switch (act) {
    case MS_PERCH:
      act_begin(g, MS_PERCH);
      return true;
    case MS_FEATHERS:
      begin_feathers(g);
      return true;
    case MS_DIVE:
      return begin_dive(g);
    case MS_ACCEL:
      act_begin(g, MS_ACCEL);
      b.wind = b.roar = ACCEL_T;
      return true;
    default:
      return false;
  }
}

void messenger_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, MESSENGER_R, FIT_MID);
  b.pos = boss_spot(g, MESSENGER_R);
  b.target = -1;
  b.act = MS_NONE;
  b.queued = MS_NONE;
  b.last[0] = b.last[1] = MS_NONE;
  b.den = -1;
  b.cd = START_WAIT;
  boss_fly(g, MESSENGER_FLY_H);
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void messenger_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: it falls and vanishes in the dust
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.act = MS_NONE;
    boss_fly(g, 0.0f);
    boss_sweep_away(g, PC_STONE);
    ev_sound(g, SND_MESSENGER_CRY, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 2.5f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, PK_LEAF, (k & 1) ? PC_QUICKSILVER : PC_CRATER, vel, 1.2f, life);
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_QUICKSILVER, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("MESSAGGERO ALATO SCONFITTO!"),
             hero_playable(g, CH_LESTO) ? tr("il sole di Caloris tramonta") : tr("Lesto si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: messaggero alato (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  const int st = stage_of(g);
  if (b.act == MS_NONE) {                         // at the start: a moment in the air, then round the arena
    if (--b.cd > 0) return;
    begin_fly(g);
    return;
  }
  b.act_t++;
  switch (b.act) {
    case MS_FLY: {
      boss_fly(g, fminf(MESSENGER_FLY_H, b.fly_h + 4.0f * DT));
      const Vec3 c = arena_mid(g);
      const float a = b.run + (float)b.act_t * FLY_V[st] / FLY_RING * DT;     // round the middle, from where it was
      const Vec3 way = c + dir_yaw(a) * FLY_RING;
      const float dx = way.x - b.pos.x, dz = way.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d > 1e-3f) {
        const float step = fminf(d, FLY_V[st] * DT);
        b.pos.x += dx / d * step;
        b.pos.z += dz / d * step;
        face_toward(g, way, 4.0f);
      }
      if (b.act_t >= b.wind) begin_land(g);
      break;
    }
    case MS_LAND: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      b.pos.x = b.check.x + (b.aim.x - b.check.x) * f;
      b.pos.z = b.check.z + (b.aim.z - b.check.z) * f;
      boss_fly(g, MESSENGER_FLY_H * (1.0f - f * f));
      face_toward(g, b.aim, 6.0f);
      if (b.act_t < b.wind) break;
      b.pos = b.aim;
      boss_fly(g, 0.0f);
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!in_play(g, j) || p.pos.y > 0.3f || dist2d(p.pos, b.aim) > LAND_R + PL_R * 0.5f) continue;
        hurt_player(g, j, LAND_DMG * diff_dmg(g), b.aim, LAND_KNOCK);
      }
      burst(g, b.aim + v3(0, 0.3f, 0), 12, PC_CRATER, 4.0f);
      add_shake(g, 0.3f);
      ev_sound(g, SND_MESSENGER_DIVE, b.aim);
      b.sq_v += 3.0f;
      act_begin(g, MS_PERCH);
      b.alt = 0;
      plat_log("messaggero: si posa alla guglia %d (vita %.0f su %.0f, fotogramma %u)", b.den + 1, (double)b.hp, (double)b.hp_max, g.tick);
      break;
    }
    case MS_PERCH:
      perch_step(g);
      break;
    case MS_FEATHERS:
      if (b.act_t < b.wind) {
        face_toward(g, b.pos + dir_yaw(b.act_yaw), 6.0f);
        break;
      }
      fire_feathers(g);
      act_begin(g, MS_PERCH);
      break;
    case MS_DIVE: {
      if (b.act_t < b.wind) {
        face_toward(g, b.aim, 6.0f);
        if (b.act_t == b.wind - 1) ev_sound(g, SND_MESSENGER_DIVE, b.pos);
        break;
      }
      boss_fly(g, DIVE_LOW);
      b.run = fminf(b.lane, b.run + DIVE_V[st] * DT);
      const Vec3 d = dir_yaw(b.act_yaw);
      b.pos.x = b.check.x + d.x * b.run;
      b.pos.z = b.check.z + d.z * b.run;
      dive_hits(g);
      if ((b.act_t & 1) == 0) puff(g, b.pos + v3(0, 0.4f, 0), PK_PUFF, PC_CRATER, v3(0, 0.6f, 0), 0.9f, 20);
      if (b.run < b.lane) break;
      b.pos = b.aim;
      boss_fly(g, 0.0f);
      b.den = b.queued;
      add_shake(g, 0.2f);
      act_begin(g, MS_PERCH);
      plat_log("messaggero: in picchiata fino alla guglia %d (colpiti %d, fotogramma %u)", b.den + 1,
               (b.hitmask & 1) + ((b.hitmask >> 1) & 1) + ((b.hitmask >> 2) & 1) + ((b.hitmask >> 3) & 1), g.tick);
      break;
    }
    case MS_RISE: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      boss_fly(g, MESSENGER_FLY_H * f);
      if (b.act_t >= b.wind) begin_fly(g);
      break;
    }
    case MS_ACCEL:
      if (b.act_t == 1) {
        add_shake(g, 0.3f);
        show_msg(g, tr("IL MESSAGGERO ACCELERA!"), tr("arriva il sole: all'ombra!"), 0xFFD27A, 2, 120);
        ev_sound(g, SND_MESSENGER_CRY, b.pos);
        sun_flare(g, SUN_FLARE_T);
        plat_log("boss: fase %d (fotogramma %u)", b.stage + 1, g.tick);
      }
      boss_fly(g, fminf(MESSENGER_FLY_H, b.fly_h + 3.0f * DT));
      if (b.act_t >= b.wind) begin_fly(g);
      break;
    default:
      begin_fly(g);
      break;
  }
}

}  // namespace mercurio

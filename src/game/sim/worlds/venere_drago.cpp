// Venus's boss (0.9): the lava dragon, in its arena Maat Mons (a lake of lava with islands of basalt). Under the
// lava most of the time (Boss::under: nothing reaches it, the view draws its wake of bubbles), it chooses the shore
// near a hero, comes out there (the lava boils on a marked circle, whoever is in it is thrown up), makes one or two
// attacks out of the lava and dives back. Its row is in BOSSES (worlds/registry.cpp), its actions (DA_*) and what the
// drawing reads of them in worlds/venere.h.
//
// PLACEHOLDER of the contract of Venus (docs/pianeti/venere.md, slice V2): a simple cycle that works with the common
// mechanics (swimming in the lava: mon::swim_way, swim_step; the lava that rises: lava_rise; the flight: boss_fly).
// Out of the lava: the breath of fire in a sector marked in front of it (DA_BREATH) at a hero near, the bubbles of
// lava in an arc at the heroes far away (DA_BUBBLES). At 2/3 and at 1/3 of the health the card choice, then the roar
// (DA_ROAR): the lava rises in the arena, and everything goes faster. In the last phase, every other time, instead
// of diving it flies over the arena (DA_FLY: high up nothing hits it) and swoops down on a marked circle with the
// shock wave (DA_SWOOP), then lies there two seconds taking more damage and flies back to the lava. No tail blow
// yet: the final dragon is written in this file.
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace venere {

using namespace mon;

namespace {

// The blows (damage in round 1 with one hero: diff_dmg scales them) and their circles.
const float DRAGON_R = 1.4f;                         // the row's radius (boss_r)
const float EMERGE_R = 2.5f, EMERGE_UP = 1.6f, EMERGE_DMG = 18.0f, EMERGE_KNOCK = 7.0f;
const float BREATH_DMG = 24.0f, BREATH_KNOCK = 5.0f, FLAME_TOP = 1.2f;
const float BUBBLE_R = 1.1f, BUBBLE_T = 1.2f, BUBBLE_DMG = 18.0f, BUBBLE_FAR = 6.0f;
const float SWOOP_R = 2.5f, SWOOP_DMG = 30.0f, WAVE_R = 6.0f, WAVE_DMG = 14.0f;
const int WAVE_T = 60;
// Times (frames) and speeds, by stage where they change.
const float SWIM_V[3] = { 3.0f, 3.6f, 4.2f };       // m/s under the lava
const int REST_T[3] = { 60, 45, 35 };                 // between two moves out of the lava
const int BUBBLE_N[3] = { 3, 4, 5 };                  // bubbles in a volley
const int BUBBLE_EVERY = 14, BUBBLE_REAR = 20;
const int UNDER_MIN = 90, SWIM_MAX = 600;             // under the lava at least / at most this long
const int ATTACKS_OUT = 2;                            // moves out of the lava before it dives again
const int ROAR_T = 80, START_WAIT = 90, FLY_T = 180, SWOOP_MARK = 72, GROUNDED_T = 120;
const float FLY_V = 6.0f, CLIMB_V = 4.0f, FLY_RING = 5.0f;
const float ROAR_K = 0.25f, GROUNDED_K = 1.5f;
const int LAVA_RISE_T = 8 * 60;                       // the roar makes the lava rise for 8 seconds
const float TOSS_SPEED = 1.3f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }
bool thrown(const Player& p) { return p.tramp_t != 0; }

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
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(p.x - b.pos.x, p.z - b.pos.z) - b.face), -rate * DT, rate * DT));
}

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  if (act == DA_BREATH || act == DA_BUBBLES || act == DA_SWOOP) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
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
// thrown up `up` metres (0: not). Not who came down into it from a throw.
void ground_blow(Game& g, Vec3 c, float r, float dmg, float knock, float up) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || !p.grounded || p.pos.y > c.y + 0.3f || thrown(p) || dist2d(p.pos, c) > r + PL_R * 0.5f) continue;
    if (hurt_player(g, j, dmg, c, knock) && up > 0.0f) toss(g, j, c, up);
  }
}

// The flame of the breath: whoever stands in the sector (not jumping over it, not just thrown up) and has not been
// hit by this breath yet.
void flame_sector(Game& g, Vec3 c, float r, float half, float yaw, float dmg) {
  Boss& b = g.boss;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > c.y + FLAME_TOP || thrown(p)) continue;
    const float dx = p.pos.x - c.x, dz = p.pos.z - c.z, dl = sqrtf(dx * dx + dz * dz);
    if (dl > r + PL_R) continue;
    if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + PL_R / dl) continue;
    b.hitmask |= (uint8_t)(1u << j);
    hurt_player(g, j, dmg, c, BREATH_KNOCK);
  }
}

void splash(Game& g, Vec3 p, int n, float rr, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, p + v3(d_cos(a) * rr, 0.2f, d_sin(a) * rr), (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_MAGMA,
         v3(d_cos(a) * 2.0f, 2.2f, d_sin(a) * 2.0f), size, 30);
  }
}

// A spot where the dragon fits near p (p itself, or the nearest within 3 m on rings around it); false if none.
bool landing_spot(Game& g, Vec3 p, Vec3* out) {
  if (fits(g, p.x, p.z, DRAGON_R)) { *out = v3(p.x, 0.0f, p.z); return true; }
  for (int ring = 1; ring <= 6; ++ring)
    for (int k = 0; k < 12; ++k) {
      const float a = D_TWO_PI * (float)k / 12.0f, d = 0.5f * (float)ring;
      const float x = p.x + d_cos(a) * d, z = p.z + d_sin(a) * d;
      if (fits(g, x, z, DRAGON_R)) { *out = v3(x, 0.0f, z); return true; }
    }
  return false;
}

// Under the lava, towards the shore near its target (computed again every half second).
void begin_swim(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_SWIM);
  b.under = true;
  b.fly_h = 0.0f;
  b.repath = 0;
  b.way = b.aim = b.pos;
  b.crash = false;
}

// The lava boils on the circle where it comes out (where it is: a shore), then it comes out.
void begin_emerge(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_EMERGE);
  b.wind = DRAGON_EMERGE_T;
  b.aim = b.pos;
  marker_new(g, MK_LOB, v3(b.pos.x, 0.0f, b.pos.z), EMERGE_R, DRAGON_EMERGE_T);
  ev_sound(g, SND_LAVA_BUBBLE, b.pos);
}

// The breath at its target: the sector marked in front of it, then the flame.
void begin_breath(Game& g) {
  Boss& b = g.boss;
  const Vec3 t = g.pl[b.target].pos;
  b.act_yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z);
  Marker* mk = marker_new(g, MK_SWEEP, v3(b.pos.x, 0.0f, b.pos.z), DRAGON_BREATH_R, DRAGON_BREATH_WIND + DRAGON_FLAME_T + 4);
  if (mk) {
    mk->yaw = b.act_yaw;
    mk->len = DRAGON_BREATH_HALF;
    mk->fire_at = DRAGON_BREATH_WIND;
    mk->dmg = BREATH_DMG * diff_dmg(g);           // (the flame burns until the mark fades)
  }
  act_begin(g, DA_BREATH);
  b.wind = DRAGON_BREATH_WIND;
  ev_sound(g, SND_DRAGON_ROAR, b.pos);
}

void begin_bubbles(Game& g) {
  Boss& b = g.boss;
  act_begin(g, DA_BUBBLES);
  b.wind = BUBBLE_REAR;
  b.shots = BUBBLE_N[stage_of(g)];
}

// Back into the lava (from the shore, or from the air over it). False if it is not over the lava.
bool begin_dive(Game& g) {
  Boss& b = g.boss;
  if (!lava_under(g, b.pos)) return false;
  act_begin(g, DA_DIVE);
  b.wind = DRAGON_DIVE_T;
  b.run = b.fly_h;                                // the height it starts from (0 on the shore)
  ev_sound(g, SND_SALA_DIVE, b.pos);
  return true;
}

// Up in the air: then (DA_SWOOP) after a while over the arena the swoop at a hero, or (DA_DIVE) to the lava nearest
// to it, and down into it. False if it cannot (a swoop without a target, a dive with no lava in the arena).
bool begin_fly(Game& g, int then) {
  Boss& b = g.boss;
  Vec3 lv;
  if (then == DA_DIVE && !lava_nearest(g, b.pos, 80.0f, &lv, DRAGON_R)) return false;
  if (then == DA_SWOOP && !has_target(g)) return false;
  act_begin(g, DA_FLY);
  b.queued = then;
  b.way = then == DA_DIVE ? lv : arena_mid(g);
  b.wind = FLY_T;
  b.crash = false;
  ev_sound(g, SND_DRAGON_WINGS, b.pos);
  return true;
}

// The swoop: the circle marked under its target (where it fits), then down on it.
bool begin_swoop(Game& g) {
  Boss& b = g.boss;
  Vec3 spot;
  if (!has_target(g) || !landing_spot(g, g.pl[b.target].pos, &spot)) return false;
  act_begin(g, DA_SWOOP);
  b.aim = spot;
  b.check = b.pos;                                // where it swoops from
  b.run = b.fly_h;
  b.wind = SWOOP_MARK;
  marker_new(g, MK_LOB, spot, SWOOP_R, SWOOP_MARK);
  ev_sound(g, SND_DRAGON_ROAR, b.pos);
  return true;
}

// After a rest out of the lava: a move at its target (the breath if it is near, the bubbles if it is far), or,
// with its moves done, back into the lava (in the last phase every other time the flight and the swoop).
void next_move(Game& g) {
  Boss& b = g.boss;
  if (b.alt >= ATTACKS_OUT) {
    if (stage_of(g) == 2 && (g.boss_seq & 1) == 0 && begin_fly(g, DA_SWOOP)) return;
    if (begin_dive(g)) return;
    b.alt = 0;                                    // no lava under it (a map without lava): it stays out
  }
  if (!has_target(g)) {
    act_begin(g, DA_REST);
    b.act_t = REST_T[stage_of(g)] - 30;           // nobody to go for: it looks again in half a second
    return;
  }
  b.alt++;
  if (dist2d(g.pl[b.target].pos, b.pos) <= DRAGON_BREATH_R + 1.0f) begin_breath(g);
  else begin_bubbles(g);
}

// A bubble of lava at a hero far away (in turn), or at its target if nobody is far.
void bubble(Game& g) {
  Boss& b = g.boss;
  int who[MAX_PLAYERS], n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && dist2d(g.pl[j].pos, b.pos) > BUBBLE_FAR) who[n++] = j;
  int j = -1;
  if (n > 0) j = who[(g.boss_seq + b.shots) % n];
  else if (has_target(g)) j = b.target;
  if (j < 0) return;
  const Vec3 dest = g.pl[j].pos;
  if (level_zone_at(&g.L, dest.x, dest.z) != g.zone) return;
  lob(g, SK_MAGMA, -2, b.pos + v3(0, 3.2f, 0), dest, BUBBLE_T, BUBBLE_DMG * diff_dmg(g), BUBBLE_R, BUBBLE_R);
  ev_sound(g, SND_LAVA_BUBBLE, b.pos);
}

}  // namespace

float dragon_hurt(const Game& g, float dmg) {
  const Boss& b = g.boss;
  if (b.under) return 0.0f;                       // under the lava or high in the air
  if (b.act == DA_ROAR) return dmg * ROAR_K;
  if (b.act == DA_REST && b.crash) return dmg * GROUNDED_K;   // lying where it swooped down
  return dmg;
}

bool dragon_on_lane(const Game& g) { return false; }

bool dragon_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= DA_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  switch (act) {
    case DA_SWIM:
      if (!lava_under(g, b.pos)) return false;
      begin_swim(g);
      return true;
    case DA_EMERGE:
      b.under = true;
      begin_emerge(g);
      return true;
    case DA_BREATH:
      if (!has_target(g)) return false;
      b.under = false;
      boss_fly(g, 0.0f);
      begin_breath(g);
      return true;
    case DA_BUBBLES:
      b.under = false;
      boss_fly(g, 0.0f);
      begin_bubbles(g);
      return true;
    case DA_DIVE: return begin_dive(g);
    case DA_FLY: return begin_fly(g, DA_SWOOP);
    case DA_SWOOP:
      boss_fly(g, DRAGON_FLY_H);
      return begin_swoop(g);
    default:
      b.under = false;
      boss_fly(g, 0.0f);
      act_begin(g, act);
      if (act == DA_ROAR) b.wind = b.roar = ROAR_T;
      return true;
  }
}

void dragon_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, DRAGON_R, FIT_MID);
  const Vec3 spot = boss_spot(g, DRAGON_R);
  Vec3 lv;
  b.pos = spot;
  if (lava_nearest(g, spot, 40.0f, &lv, DRAGON_R) || lava_nearest(g, spot, 40.0f, &lv)) {   // in the lava nearest to its cell B
    b.pos = lv;
    b.under = true;
  }
  b.target = -1;
  b.act = DA_NONE;
  b.queued = DA_NONE;
  b.last[0] = b.last[1] = DA_NONE;
  b.cd = START_WAIT;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void dragon_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: it sinks in the lava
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
    b.act = DA_NONE;
    b.under = false;
    boss_fly(g, 0.0f);
    boss_sweep_away(g, PC_MAGMA);
    ev_sound(g, SND_DRAGON_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.6f, 0.5f, 2.5f, 1.6f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, (k & 1) ? PK_FLAME : PK_PUFF, (k & 1) ? PC_FIRE : PC_ASH, vel, 1.6f, life);
    }
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_MAGMA, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("DRAGO DI LAVA SCONFITTO!"), tr("la lava di Maat Mons si calma"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: drago di lava (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  const int st = stage_of(g);
  if (b.act == DA_NONE) {                         // at the start: a moment still (in the lava, if there is some)
    if (--b.cd > 0) return;
    if (b.under) begin_swim(g);
    else act_begin(g, DA_REST);
    return;
  }
  b.act_t++;
  switch (b.act) {
    case DA_SWIM: {
      if (b.act_t % 30 == 1) {                    // the shore near its target
        Vec3 sh;
        if (has_target(g) && (lava_shore(g, g.pl[b.target].pos, &sh, &b.pos, DRAGON_R) || lava_shore(g, g.pl[b.target].pos, &sh, &b.pos))) b.aim = sh;
      }
      if (--b.repath <= 0 || dist2d(b.pos, b.way) < 0.25f) {
        b.repath = 6;
        Vec3 w;
        b.way = swim_way(g, b.pos, b.aim, &w) == WAY_GO ? w : b.pos;
      }
      const Vec3 np = swim_step(g, b.pos, b.way, SWIM_V[st] * DT);
      const float moved = dist2d(np, b.pos);
      if (moved > 1e-4f) b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(np.x - b.pos.x, np.z - b.pos.z) - b.face), -4.0f * DT, 4.0f * DT));
      b.pos.x = np.x;
      b.pos.z = np.z;
      b.phase = d_wrap_pi(b.phase + moved * 2.0f);
      if ((b.act_t % 8) == 0) puff(g, b.pos + v3(0, 0.15f, 0), PK_FLAME, PC_MAGMA, v3(0, 1.0f, 0), 0.9f, 18);
      const bool there = dist2d(b.pos, b.aim) < 0.3f;
      if ((there && b.act_t >= UNDER_MIN) || b.act_t >= SWIM_MAX) begin_emerge(g);
      break;
    }
    case DA_EMERGE:
      if ((b.act_t % 6) == 0) {                   // the lava boils on the circle
        const Vec3 vel = rng_vec(g, 1.2f, 1.0f, 1.0f, 1.2f);
        puff(g, b.aim + v3(0, 0.2f, 0), PK_FLAME, PC_FIRE, vel, 1.0f, 20);
      }
      if (b.act_t < b.wind) break;
      b.under = false;
      ground_blow(g, v3(b.pos.x, 0.0f, b.pos.z), EMERGE_R, EMERGE_DMG * diff_dmg(g), EMERGE_KNOCK, EMERGE_UP);
      splash(g, b.pos, 14, 1.2f, 1.4f);
      add_shake(g, 0.35f);
      ev_sound(g, SND_DRAGON_EMERGE, b.pos);
      b.sq_v += 3.0f;
      b.alt = 0;
      act_begin(g, DA_REST);
      b.act_t = REST_T[st] / 2;                   // a moment before the first move: who was thrown up comes down
      break;
    case DA_REST: {
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.crash) {                              // lying where it swooped down: then up again, back to the lava
        if (b.act_t < GROUNDED_T) break;
        b.crash = false;
        b.alt = ATTACKS_OUT;
        if (begin_fly(g, DA_DIVE)) break;
        act_begin(g, DA_REST);
        break;
      }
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
        act_begin(g, DA_ROAR);
        b.wind = b.roar = ROAR_T;
        break;
      }
      next_move(g);
      break;
    }
    case DA_BREATH:
      if (b.act_t < b.wind) {
        face_toward(g, b.pos + dir_yaw(b.act_yaw), 6.0f);
        break;
      }
      if (b.act_t == b.wind) {
        ev_sound(g, SND_DRAGON_BREATH, b.pos);
        b.sq_v -= 2.0f;
      }
      flame_sector(g, v3(b.pos.x, 0.0f, b.pos.z), DRAGON_BREATH_R, DRAGON_BREATH_HALF, b.act_yaw, BREATH_DMG * diff_dmg(g));
      if ((b.act_t & 1) == 0)
        for (int s = 0; s < 3; ++s) {
          const float a = b.act_yaw + DRAGON_BREATH_HALF * 0.8f * (float)(s - 1);
          const float d = DRAGON_BREATH_R * (0.3f + 0.15f * (float)((b.act_t / 2 + s) % 5));
          const Vec3 dir = dir_yaw(a);
          puff(g, b.pos + dir * d + v3(0, 0.8f, 0), PK_FLAME, (s & 1) ? PC_FIRE : PC_MAGMA, dir * 3.0f + v3(0, 1.2f, 0), 1.2f, 18);
        }
      if (b.act_t >= b.wind + DRAGON_FLAME_T) act_begin(g, DA_REST);
      break;
    case DA_BUBBLES:
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act_t >= b.wind && b.shots > 0 && (b.act_t - b.wind) % BUBBLE_EVERY == 0) {
        bubble(g);
        b.shots--;
        b.sq_v -= 1.5f;
      }
      if (b.shots <= 0 && b.act_t >= b.wind + BUBBLE_N[st] * BUBBLE_EVERY + 10) act_begin(g, DA_REST);
      break;
    case DA_DIVE: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      if (b.run > 0.0f) boss_fly(g, b.run * (1.0f - f));     // from the air: down into the lava
      if (b.act_t < b.wind) break;
      splash(g, b.pos, 10, 1.0f, 1.2f);
      begin_swim(g);
      break;
    }
    case DA_ROAR:
      if (b.act_t == 1) {
        add_shake(g, 0.35f);
        show_msg(g, b.stage == 1 ? tr("IL DRAGO SI INFURIA!") : tr("IL DRAGO È FURIOSO!"), tr("la lava sale"), 0xFF8A5C, 2, 120);
        ev_sound(g, SND_DRAGON_ROAR, b.pos);
        lava_rise(g, LAVA_RISE_T);
        plat_log("boss: fase %d (fotogramma %u)", b.stage + 1, g.tick);
      }
      if (b.act_t >= ROAR_T) {
        act_begin(g, DA_REST);
        b.act_t = REST_T[st] / 2;
      }
      break;
    case DA_FLY: {
      boss_fly(g, fminf(DRAGON_FLY_H, b.fly_h + CLIMB_V * DT));
      if (b.queued == DA_SWOOP) {                 // round the middle of the arena
        const Vec3 c = arena_mid(g);
        const float a = (float)b.act_t * 0.012f + b.face;
        b.way = v3(c.x + d_cos(a) * FLY_RING, 0.0f, c.z + d_sin(a) * FLY_RING);
      }
      const float dx = b.way.x - b.pos.x, dz = b.way.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d > 1e-3f) {
        const float step = fminf(d, FLY_V * DT);
        b.pos.x += dx / d * step;
        b.pos.z += dz / d * step;
        face_toward(g, b.way, 4.0f);
      }
      if ((b.act_t % 40) == 0) ev_sound(g, SND_DRAGON_WINGS, b.pos);
      if (b.fly_h < DRAGON_FLY_H) break;
      if (b.queued == DA_DIVE) {
        if (d < 0.2f && !begin_dive(g)) begin_fly(g, DA_DIVE);
        break;
      }
      if (b.act_t >= b.wind && !begin_swoop(g) && b.act_t >= 2 * b.wind) begin_fly(g, DA_DIVE);
      break;
    }
    case DA_SWOOP: {
      const float f = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
      const float down = f < 0.6f ? 0.0f : (f - 0.6f) / 0.4f;
      b.pos.x = b.check.x + (b.aim.x - b.check.x) * f;
      b.pos.z = b.check.z + (b.aim.z - b.check.z) * f;
      boss_fly(g, b.run * (1.0f - down * down));
      face_toward(g, b.aim, 6.0f);
      if (b.act_t < b.wind) break;
      b.pos = b.aim;
      boss_fly(g, 0.0f);
      ground_blow(g, b.aim, SWOOP_R, SWOOP_DMG * diff_dmg(g), 8.0f, 0.0f);
      wave_new(g, b.aim, WAVE_R, WAVE_T, WAVE_DMG * diff_dmg(g));
      splash(g, b.aim, 12, DRAGON_R, 1.4f);
      add_shake(g, 0.45f);
      ev_sound(g, SND_DRAGON_EMERGE, b.aim);
      b.sq_v -= 3.0f;
      act_begin(g, DA_REST);
      b.crash = true;                             // it lies there: more damage
      break;
    }
    default:
      act_begin(g, DA_REST);
      break;
  }
}

}  // namespace venere

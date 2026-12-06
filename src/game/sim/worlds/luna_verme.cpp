// The Moon's boss (0.7): the worm of the craters, in its arena La tana del verme with the dens 'V'
// (Level::dens). Its row is in BOSSES (worlds/registry.cpp), its actions (WA_*) in worlds/luna.h.
//
// PLACEHOLDER of the contract of the Moon (docs/pianeti/luna.md): a simple cycle that works with the
// common mechanics of 0.7. A den trembles and it comes out (WA_RISE), throws a volley of lobbed stones
// (3, 5, 7 according to the phase), dives (WA_DIVE: Boss::under, nothing can hit it), chases a hero
// under the ground (the mound that runs), marks the circle under them and erupts (2 m, 0.6 s: whoever is
// in it is hurt and thrown up), stays out two seconds, dives again and goes back to a den. At 2/3 and
// at 1/3 of its health the card choice, then it roars and calls the fleas out of the dens. No slam yet
// (WA_SLAM): the final worm is written in this file.
#include "game/sim/worlds/luna.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace luna {

using namespace mon;

namespace {

const int RISE_T = 60, VOLLEY_GAP = 16, VOLLEY_REST = 40, DIVE_T = 30, CHASE_MAX = 360, ERUPT_WARN = 36;
const int OUT_T = 120, BACK_MAX = 420, ROAR_T = 70, START_WAIT = 90;
const int VOLLEY_N[3] = { 3, 5, 7 };
const float UNDER_SPEED[3] = { 4.2f, 4.8f, 5.4f };
const float ERUPT_R = 2.0f, STONE_R = 1.1f, STONE_T = 1.2f, MOUND_R = 0.6f, HEAD_Y = 3.6f;
const int MONSTER_CAP = 10;

float worm_r(void) { return BOSSES[BOSS_VERME].r; }
int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && in_play(g, g.boss.target); }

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

Vec3 den_pos(const Game& g, int d) { return d >= 0 && d < g.L.ndens ? g.L.dens[d].c : g.L.boss_pos; }

// The den nearest to p, or (far) the farthest from the heroes in play; -1 if the map has none.
int den_pick(const Game& g, Vec3 p, bool far) {
  int best = -1;
  float bs = far ? -1e30f : 1e30f;
  for (int d = 0; d < g.L.ndens; ++d) {
    float s = dist2d(g.L.dens[d].c, p);
    if (far) {
      s = 1e30f;
      for (int j = 0; j < MAX_PLAYERS; ++j)
        if (in_play(g, j)) s = fminf(s, dist2d(g.pl[j].pos, g.L.dens[d].c));
    }
    if (far ? s > bs : s < bs) { bs = s; best = d; }
  }
  return best;
}

void face_toward(Game& g, Vec3 p, float rate) {
  Boss& b = g.boss;
  const float yaw = yaw_of(p.x - b.pos.x, p.z - b.pos.z);
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
}

void dust_ring(Game& g, Vec3 c, int n, float r, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, c + v3(d_cos(a) * r, 0.15f, d_sin(a) * r), PK_PUFF, PC_REGOLITH, v3(d_cos(a) * 2.0f, 1.4f, d_sin(a) * 2.0f), size, 30);
  }
}

// Under the ground towards `to` at speed m/s: for the collisions like a flyer (it passes under low
// walls, blocks, crevasses and dens, not under walls, trees and boulders). True when it is there.
bool burrow(Game& g, Vec3 to, float speed) {
  Boss& b = g.boss;
  const float dx = to.x - b.pos.x, dz = to.z - b.pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d < 0.3f) return true;
  const float step = fminf(speed * DT, d);
  float nx = b.pos.x + dx / d * step, nz = b.pos.z + dz / d * step;
  level_push_out(&g.L, &nx, &nz, 0.0f, MOUND_R, PL_STEP, BODY_FLY);
  level_body_guard(&g.L, b.pos.x, b.pos.z, &nx, &nz, 0.0f, MOUND_R, PL_STEP, BODY_FLY);
  b.pos.x = nx;
  b.pos.z = nz;
  b.face = yaw_of(dx, dz);
  if ((b.act_t & 3) == 0) puff(g, b.pos + v3(0, 0.15f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.0f, 0), 1.3f, 20);
  if (b.act_t % 40 == 1) ev_sound(g, SND_WORM_RUMBLE, b.pos);
  return false;
}

void act_begin(Game& g, int act, int next) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.queued = next;
  b.hitmask = 0;
  if (act != WA_ROAR && act != WA_RISE) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
  switch (act) {
    case WA_RISE: b.wind = RISE_T; break;
    case WA_VOLLEY: b.wind = VOLLEY_GAP; b.shots = VOLLEY_N[stage_of(g)]; break;
    case WA_DIVE: b.wind = DIVE_T; break;
    case WA_ERUPT: b.wind = ERUPT_WARN; break;
    case WA_ROAR: b.wind = ROAR_T; break;
    default: b.wind = 0; break;
  }
}

// One stone of the volley: at the target or at another hero, where they will be shortly, a little off.
void throw_stone(Game& g) {
  Boss& b = g.boss;
  int who[MAX_PLAYERS], n = 0;
  if (has_target(g)) who[n++] = b.target;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (j != b.target && in_play(g, j)) who[n++] = j;
  if (n == 0) return;
  const Player& p = g.pl[who[b.shots % n]];
  Vec3 dest = p.pos + v3(p.vx * 0.7f, 0.0f, p.vz * 0.7f);
  dest = dest + rng_vec(g, 1.2f, 0.0f, 0.0f, 1.2f);
  lob(g, SK_STONE, -2, b.pos + dir_yaw(b.face) * 0.6f + v3(0, HEAD_Y, 0), dest, STONE_T, 16.0f * diff_dmg(g), STONE_R, STONE_R);
  ev_sound(g, SND_SPIT, b.pos);
  b.sq_v -= 1.2f;
}

// It springs out where it is: whoever is in the circle is hurt and thrown up and away.
void erupt(Game& g) {
  Boss& b = g.boss;
  b.under = false;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 0.8f || dist2d(p.pos, b.pos) > ERUPT_R + PL_R * 0.5f) continue;
    const float dx = p.pos.x - b.pos.x, dz = p.pos.z - b.pos.z, d = fmaxf(sqrtf(dx * dx + dz * dz), 1e-3f);
    if (hurt_player(g, j, 26.0f * diff_dmg(g), b.pos, 6.0f)) player_launch(g, j, 2.2f, dx / d * 3.0f, dz / d * 3.0f);
  }
  dust_ring(g, b.pos, 14, worm_r(), 1.8f);
  burst(g, b.pos + v3(0, 1.0f, 0), 16, PC_BASALT, 5.0f);
  add_shake(g, 0.35f);
  ev_sound(g, SND_WORM_OUT, b.pos);
  b.sq_v += 3.0f;
}

// The fleas out of the dens (at the roar), without filling the arena.
void call_fleas(Game& g) {
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  int room = MONSTER_CAP - count_monsters(g), n = 0;
  const int want = 2 + np;
  for (int k = 0; k < want && room > 0; ++k, --room) {
    const Vec3 at = g.L.ndens > 0 ? g.L.dens[k % g.L.ndens].c : g.L.boss_pos;
    n += monster_spawn(g, MO_PULCE, true, &at) ? 1 : 0;
  }
  plat_log("il verme chiama le pulci dalle tane: %d (fotogramma %u)", n, g.tick);
}

}  // namespace

float worm_hurt(const Game& g, float dmg) {
  if (g.boss.under) return 0.0f;                    // (shots and bombs do not even reach it)
  return g.boss.act == WA_ROAR ? dmg * 0.25f : dmg;
}

bool worm_on_lane(const Game& g) { return g.boss.act == WA_SLAM; }

bool worm_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= WA_COUNT || act == WA_SLAM) return false;   // the placeholder has no slam
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  b.under = act == WA_RISE || act == WA_CHASE || act == WA_ERUPT || act == WA_BACK;
  if (act == WA_ERUPT) {
    b.aim = has_target(g) ? g.pl[b.target].pos : b.pos;
    b.aim.y = 0.0f;
    marker_new(g, MK_LOB, b.aim, ERUPT_R, ERUPT_WARN);
  }
  if (act == WA_BACK || act == WA_RISE) b.den = den_pick(g, b.pos, false);
  act_begin(g, act, act == WA_DIVE ? WA_CHASE : WA_NONE);
  return true;
}

void worm_start(Game& g) {
  Boss& b = g.boss;
  b.den = den_pick(g, g.L.boss_pos, false);
  b.pos = den_pos(g, b.den);
  b.under = true;
  b.target = -1;
  b.act = b.queued = WA_NONE;
  b.last[0] = b.last[1] = WA_NONE;
  b.cd = START_WAIT;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void worm_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: it sinks back after the defeat
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  b.sway = 0.06f * d_sin((float)g.tick * 0.05f);
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.act = WA_NONE;
    b.under = false;
    boss_sweep_away(g, PC_CHITIN);
    ev_sound(g, SND_WORM_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 3.0f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      puff(g, at, PK_PUFF, (k & 1) ? PC_REGOLITH : PC_BASALT, vel, 1.6f, 70 + (int)(rng_next(g) % 40u));
    }
    burst(g, b.pos + v3(0, 2.0f, 0), 30, PC_CHITIN, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("VERME SCONFITTO!"), tr("la Luna è di nuovo tranquilla"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: verme dei crateri (fotogramma %u)", g.tick);
    return;
  }
  pick_target_of(g);
  if (b.act == WA_NONE) {                           // at the start: under its den for a while
    if (--b.cd <= 0) act_begin(g, WA_RISE, WA_NONE);
    return;
  }
  b.act_t++;
  const int st = stage_of(g);
  switch (b.act) {
    case WA_RISE:
      if (b.act_t == 1) ev_sound(g, SND_WORM_RUMBLE, b.pos);
      if (b.act_t % 6 == 0) dust_ring(g, b.pos, 3, 0.8f, 0.9f);
      if (b.act_t < b.wind) break;
      {
        // Out: first, if it is the time, the card choice and the roar (at 2/3 and at 1/3 of its health).
        const int stage = b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0);
        if (stage > b.stage && cards_enabled(g) && stage > g.boss_thirds) {
          g.boss_card_due = stage;                 // the choice at the end of this step (game.cpp), then the roar
          b.act_t = b.wind - 1;
          break;
        }
        b.under = false;
        dust_ring(g, b.pos, 10, worm_r(), 1.5f);
        add_shake(g, 0.2f);
        ev_sound(g, SND_WORM_OUT, b.pos);
        b.sq_v += 2.5f;
        if (stage > b.stage) {
          b.stage = stage;
          act_begin(g, WA_ROAR, WA_NONE);
        } else {
          act_begin(g, WA_VOLLEY, WA_NONE);
        }
      }
      break;
    case WA_VOLLEY:
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 4.0f);
      if (b.shots > 0 && b.act_t % VOLLEY_GAP == 0) {
        throw_stone(g);
        b.shots--;
      }
      if (b.shots == 0 && b.act_t >= VOLLEY_N[st] * VOLLEY_GAP + VOLLEY_REST) act_begin(g, WA_DIVE, WA_CHASE);
      break;
    case WA_DIVE:
      if (b.act_t == 1) ev_sound(g, SND_WORM_DIVE, b.pos);
      if (b.act_t < b.wind) break;
      b.under = true;
      dust_ring(g, b.pos, 10, worm_r(), 1.4f);
      if (b.queued == WA_BACK) {
        b.den = den_pick(g, b.pos, true);
        act_begin(g, WA_BACK, WA_NONE);
      } else {
        act_begin(g, WA_CHASE, WA_NONE);
      }
      break;
    case WA_CHASE: {
      if (!has_target(g)) {
        b.den = den_pick(g, b.pos, true);
        act_begin(g, WA_BACK, WA_NONE);
        break;
      }
      const Vec3 tp = g.pl[b.target].pos;
      const bool there = burrow(g, tp, UNDER_SPEED[st] * diff_speed(g)) || dist2d(tp, b.pos) < 0.5f;
      if (there || b.act_t >= CHASE_MAX) {
        b.aim = v3(b.pos.x, 0.0f, b.pos.z);
        level_push_out(&g.L, &b.aim.x, &b.aim.z, 0.0f, worm_r(), PL_STEP, BODY_WALK | BODY_PIT);
        marker_new(g, MK_LOB, b.aim, ERUPT_R, ERUPT_WARN);
        act_begin(g, WA_ERUPT, WA_NONE);
      }
      break;
    }
    case WA_ERUPT:
      if (b.act_t < b.wind) {
        if (b.act_t % 5 == 0) puff(g, b.aim + v3(0, 0.15f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.4f, 0), 1.4f, 18);
        break;
      }
      if (b.act_t == b.wind) {
        b.pos = v3(b.aim.x, 0.0f, b.aim.z);
        erupt(g);
      }
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act_t >= b.wind + OUT_T) act_begin(g, WA_DIVE, WA_BACK);
      break;
    case WA_BACK: {
      const Vec3 to = den_pos(g, b.den);
      if (burrow(g, to, UNDER_SPEED[st] * 1.2f) || b.act_t >= BACK_MAX) {
        b.pos = to;
        act_begin(g, WA_RISE, WA_NONE);
      }
      break;
    }
    case WA_ROAR:
      if (b.act_t == 1) {
        add_shake(g, 0.35f);
        for (int k = 0; k < 20; ++k) {
          const Vec3 at = b.pos + rng_vec(g, 1.5f, 2.5f, 2.0f, 1.5f);
          puff(g, at, PK_PUFF, PC_REGOLITH, rng_vec(g, 3.0f, 0.5f, 1.0f, 3.0f), 1.3f, 60);
        }
        show_msg(g, b.stage == 1 ? tr("SI ARRABBIA!") : tr("È FURIOSO!"), tr("il verme va più veloce"), 0xFF8A5C, 2, 120);
        ev_sound(g, SND_WORM_ROAR, b.pos);
        plat_log("boss: fase %d (fotogramma %u)", b.stage + 1, g.tick);
      }
      if (b.act_t == ROAR_T / 2) call_fleas(g);
      if (b.act_t >= b.wind) act_begin(g, WA_VOLLEY, WA_NONE);
      break;
    default:
      act_begin(g, WA_DIVE, WA_BACK);
      break;
  }
}

}  // namespace luna

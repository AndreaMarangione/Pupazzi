// Jupiter (0.11): the Great Red Spot, the boss of the arena of Jupiter (its row in BOSSES, worlds/registry.cpp; the states and
// the numbers it shares with its drawing in worlds/giove.h; its look in view/worlds/giove_macchia.cpp). A living hurricane in
// the middle of its arena, over the void: it turns, its vortex pulls the heroes gently (pull_players: never into the void),
// its eye opens and shuts (Boss::shut: shut, the hits are lost in the wind, damage_boss); its moves are marked on the ground
// before they come: the arms of storm (sectors that turn round it), the lightning (circles under the heroes), the blocks of ice
// (lobbed on circles). At 2/3 and 1/3 of its health the cards, "LA MACCHIA ROSSA SI GONFIA!" and a gust in the arena
// (gust_call). Beaten, BossDef::done_wait frames before "MAPPA COMPLETATA!" ("Nembo si unisce a voi!").
//
// PLACEHOLDER of the contract (slice G2, docs/pianeti/giove.md): the simple version of every move with the common mechanics of
// 0.11. G2 writes the final one in this file, keeping the functions of its row and the names of giove.h.
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace giove {

using namespace mon;

namespace {

const int START_WAIT = 120;                        // frames before its first move
const int MOVE_REST[3] = { 150, 120, 90 };         // frames between two moves, in each phase
const float SPOT_DMG = 22.0f;                      // the damage of its moves in round 1 (times diff_dmg)
const float ARM_KNOCK = 7.0f;
const float SPIN_V[3] = { 0.5f, 0.7f, 0.9f };      // how fast it turns (radians a second): the drawing
const float AGGRO_FADE = 0.995f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
float dmg_of(Game& g) { return SPOT_DMG * diff_dmg(g); }

void act_begin(Game& g, int act, int wind) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.wind = wind > 0 ? wind : 1;
}

// The hero it is after: the one that hurts it most (aggro), or the nearest one.
void pick_target_of(Game& g) {
  Boss& b = g.boss;
  int best = -1;
  float bs = -1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const float s = b.aggro[j] - dist2d(g.pl[j].pos, b.pos);
    if (s > bs) {
      bs = s;
      best = j;
    }
  }
  b.target = best;
}

// Where a mark under hero j goes: 0.3 m off the middle of them, towards the Spot (whoever stands still steps out of it the
// shorter way, outwards).
Vec3 under_hero(const Game& g, int j) {
  const Vec3 p = g.pl[j].pos, c = g.boss.pos;
  const float dx = c.x - p.x, dz = c.z - p.z, d = sqrtf(dx * dx + dz * dz);
  return d > 1e-3f ? v3(p.x + dx / d * 0.3f, 0.0f, p.z + dz / d * 0.3f) : v3(p.x, 0.0f, p.z + 0.3f);
}

// The eye: open EYE_OPEN_T frames every EYE_SHUT_T (in the last phase EYE_OPEN_LAST every EYE_SHUT_LAST).
void eye_step(Game& g) {
  Boss& b = g.boss;
  if (--b.check_t > 0) return;
  const bool last = stage_of(g) == 2;
  if (b.shut) {
    b.shut = 0;
    b.check_t = last ? EYE_OPEN_LAST : EYE_OPEN_T;
    ev_sound(g, SND_SPOT_EYE, b.pos);
    plat_log("macchia: l'occhio si apre (fotogramma %u)", g.tick);
  } else {
    b.shut = 1;
    b.check_t = last ? EYE_SHUT_LAST : EYE_SHUT_T;
    plat_log("macchia: l'occhio si chiude (fotogramma %u)", g.tick);
  }
}

// The arms of storm: two sectors round it (three in its last phase), marked ARM_WIND frames, then they sweep; ARM_STEPS times,
// turning each time by the width of an arm (whoever stays where an arm was marked is hit; whoever steps out of its way, or
// beyond ARM_R, not). How many and which way they turn are fixed when the move begins (Boss::shots: plus or minus the number
// of arms), so that every blow has its mark even if a phase begins meanwhile.
void mark_arms(Game& g) {
  Boss& b = g.boss;
  const int n = b.shots < 0 ? -b.shots : b.shots;
  for (int a = 0; a < n; ++a) {
    Marker* mk = marker_new(g, MK_SWEEP, v3(b.pos.x, 0.0f, b.pos.z), ARM_R, ARM_WIND + 6);
    if (!mk) continue;
    mk->yaw = d_wrap_pi(b.act_yaw + D_TWO_PI * (float)a / (float)n);
    mk->len = ARM_HALF;
    mk->fire_at = ARM_WIND;
  }
}

void begin_arms(Game& g) {
  Boss& b = g.boss;
  b.act_yaw = in_play(g, b.target) ? yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z) : b.phase;
  b.stuck_n = 0;
  const int n = stage_of(g) == 2 ? 3 : 2;
  b.shots = stage_of(g) == 1 ? -n : n;               // (in the middle phase they turn the other way)
  act_begin(g, MA_ARMS, ARM_WIND);
  mark_arms(g);
  ev_sound(g, SND_SPOT_ROAR, b.pos);
}

void arms_step(Game& g) {
  Boss& b = g.boss;
  if (b.act_t < b.wind) return;
  const int n = b.shots < 0 ? -b.shots : b.shots;
  for (int a = 0; a < n; ++a)
    sector_blow(g, b.pos, d_wrap_pi(b.act_yaw + D_TWO_PI * (float)a / (float)n), ARM_R, ARM_HALF, dmg_of(g), ARM_KNOCK, 1.2f);
  add_shake(g, 0.12f);
  if (++b.stuck_n < ARM_STEPS) {
    b.act_yaw = d_wrap_pi(b.act_yaw + 2.0f * ARM_HALF * (b.shots < 0 ? -1.0f : 1.0f));
    b.act_t = 0;
    mark_arms(g);
    return;
  }
  act_begin(g, MA_SPIN, MOVE_REST[stage_of(g)]);
}

// The lightning: a circle under every hero (BOLT_R, marked BOLT_WIND frames); its bolt strikes when the circle is full
// (bolts_strike: Marker::dmg says it is one of these circles).
void begin_bolts(Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    Marker* mk = marker_new(g, MK_LOB, under_hero(g, j), BOLT_R, BOLT_WIND + 3);
    if (!mk) continue;
    mk->fire_at = BOLT_WIND;
    mk->dmg = dmg_of(g);
  }
  act_begin(g, MA_BOLTS, BOLT_WIND + 10);
  ev_sound(g, SND_SPOT_ROAR, g.boss.pos);
}

void bolts_strike(Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_LOB || m.dmg <= 0.0f || m.done || m.t < m.fire_at) continue;
    m.done = true;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || p.pos.y > m.pos.y + 1.5f || dist2d(p.pos, m.pos) > m.r + PL_R) continue;
      hurt_player(g, j, m.dmg, m.pos, 4.0f);
    }
    Shot* s = shot_new(g, SK_BOLT, -2, m.pos + v3(0.5f, 10.0f, -0.4f), v3(0, 0, 0));
    if (s) s->dest = m.pos;
    burst(g, m.pos + v3(0, 0.2f, 0), 8, PC_LIGHTNING, 3.5f);
    add_shake(g, 0.1f);
    ev_sound(g, SND_THUNDER, m.pos);
  }
}

// The blocks of ice: one lobbed on a circle under every hero (0.3 m off the middle), DEBRIS_T seconds of flight on the Earth.
void begin_debris(Game& g) {
  Boss& b = g.boss;
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    if (lob(g, SK_ICE, -2, b.pos + v3(0, 4.0f, 0), under_hero(g, j), DEBRIS_T, dmg_of(g), DEBRIS_R, DEBRIS_R)) n++;
  }
  act_begin(g, MA_DEBRIS, (int)(lob_time(g, DEBRIS_T) * 60.0f) + 20);
  b.shots = n;
  ev_sound(g, SND_ICE_DEBRIS, b.pos);
}

// At 2/3 and at 1/3 of its health (after the card choice): it swells, roars and calls a gust in the arena.
void begin_swell(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, MA_SWELL, SWELL_T);
  b.roar = SWELL_T;
  add_shake(g, 0.3f);
  show_msg(g, tr("LA MACCHIA ROSSA SI GONFIA!"), tr("arriva una raffica: al riparo!"), 0xFF6A4A, 2, 120);
  ev_sound(g, SND_SPOT_ROAR, b.pos);
  gust_call(g, SWELL_GUST);
  plat_log("macchia: fase %d, si gonfia e chiama la raffica (fotogramma %u)", stage + 1, g.tick);
}

// Turning in the middle, after a pause: the card choice and the swell if it is the time; its moves in turn.
void next_move(Game& g) {
  Boss& b = g.boss;
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                       // the choice at the end of this step (game.cpp), then the swell
      return;
    }
    begin_swell(g, stage);
    return;
  }
  switch (b.alt++ % 3) {
    case 0: begin_arms(g); break;
    case 1: begin_bolts(g); break;
    default: begin_debris(g); break;
  }
}

}  // namespace

float spot_hurt(const Game& g, float dmg) {
  (void)g;
  return dmg;                                        // (its eye shut: damage_boss loses the hit before this)
}

bool spot_on_lane(const Game& g) {
  (void)g;
  return false;
}

bool spot_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= MA_COUNT) return false;
  pick_target_of(g);
  switch (act) {
    case MA_SPIN: act_begin(g, MA_SPIN, MOVE_REST[stage_of(g)]); return true;
    case MA_ARMS: begin_arms(g); return true;
    case MA_BOLTS: begin_bolts(g); return true;
    case MA_DEBRIS: begin_debris(g); return true;
    case MA_SWELL: begin_swell(g, stage_of(g)); return true;
    default: return false;
  }
}

void spot_start(Game& g) {
  Boss& b = g.boss;
  b.pos = v3(g.L.boss_pos.x, 0.0f, g.L.boss_pos.z);
  b.aim = b.pos;
  b.target = -1;
  b.shut = 1;
  b.check_t = EYE_SHUT_T / 2;
  b.act = MA_SPIN;
  b.wind = START_WAIT;
  b.act_t = 0;
  b.alt = 0;
  b.stage = 0;
  g.boss_seq = 0;
}

void spot_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: the hurricane dies down
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= AGGRO_FADE;
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.roar = 0;
    b.shut = 0;
    b.act = MA_NONE;
    boss_sweep_away(g, PC_HURRICANE);
    ev_sound(g, SND_SPOT_ROAR, b.pos);
    burst(g, b.pos + v3(0, 2.0f, 0), 30, PC_HURRICANE, 6.0f);
    for (int k = 0; k < 16; ++k) puff(g, b.pos + v3(0, 1.0f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 5.0f, 1.0f, 2.0f, 5.0f), 1.6f, 60);
    add_shake(g, 0.6f);
    show_msg(g, tr("MACCHIA ROSSA SCONFITTA!"),
             hero_playable(g, CH_NEMBO) ? tr("l'uragano si calma") : tr("Nembo si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: grande macchia rossa (fotogramma %u)", g.tick);
    return;
  }
  const int st = stage_of(g);
  b.phase = d_wrap_pi(b.phase + SPIN_V[st] * DT);
  b.face = b.phase;
  eye_step(g);
  pull_players(g, b.pos, SPOT_PULL_R, st == 2 ? SPOT_PULL_V_LAST : SPOT_PULL_V);
  bolts_strike(g);
  pick_target_of(g);
  b.act_t++;
  switch (b.act) {
    case MA_ARMS:
      arms_step(g);
      break;
    case MA_BOLTS:
    case MA_DEBRIS:
    case MA_SWELL:
      if (b.act_t >= b.wind) act_begin(g, MA_SPIN, MOVE_REST[st]);
      break;
    default:
      if (b.act_t >= b.wind && count_alive(g) > 0) next_move(g);
      break;
  }
}

}  // namespace giove

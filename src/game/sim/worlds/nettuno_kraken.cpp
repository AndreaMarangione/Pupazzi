// Neptune (0.14): the Kraken, its boss, in the pit in the middle of the Abyss. Its row is in BOSSES (worlds/registry.cpp), its states and
// numbers in worlds/nettuno.h, its look in view/worlds/nettuno_kraken.cpp.
//
//  - It lives under the water (Boss::under: nothing reaches it) and fights with its tentacles, planted round the edge of the pit: four, then
//    five, then six (MO_TENTACOLO, worlds/nettuno.cpp: they are monsters like the others, everybody's shots and specials find them). Each
//    one beaten costs it some health too. Meanwhile now and then its eyes come up and it spits ink on circles under the heroes: it hurts
//    a little and leaves pools that slow.
//  - Without tentacles it comes up, stunned: seven seconds in which every hit counts half as much again. Then it goes down and they come
//    back.
//  - At 2/3 and at 1/3 of its health: the card choice, then "IL KRAKEN SMUOVE IL MARE!": the ring of currents of the arena starts to turn
//    round the pit, and turns the other way every so often (tide_call).
#include "game/sim/worlds/nettuno.h"
#include "game/sim/worlds/blows.h"
#include "platform/plat.h"

namespace nettuno {

using namespace mon;
using namespace blow;

namespace {

const int ARMS[3] = { 4, 5, 6 }, FIRST_WAIT = 70, INK_N[3] = { 2, 3, 4 };
const float INK_DMG = 8.0f, AGGRO_FADE = 0.995f;
const float ARM_HP[MAX_PLAYERS + 1] = { 1.0f, 0.5f, 0.7f, 1.05f, 1.3f };      // the health of its tentacles by how many heroes there are

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }

void act_begin(Game& g, int act, int wind) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.wind = wind > 0 ? wind : 1;
}

int arms(const Game& g) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].type == MO_TENTACOLO;
  return n;
}

// The tentacles come out round the pit: evenly, from where the heroes are, each on the first free ground from the edge outwards.
void arms_out(Game& g) {
  Boss& b = g.boss;
  const int n = ARMS[stage_of(g)];
  float base = b.face;
  int got = 0;
  for (int q = 0; q < n; ++q) {
    const float a = base + D_TWO_PI * ((float)q + 0.5f) / (float)n;
    const Vec3 d = dir_yaw(a);
    for (float r = BOSSES[BOSS_KRAKEN].ring + 0.4f; r < BOSSES[BOSS_KRAKEN].ring + 4.0f; r += 0.25f) {
      const Vec3 p = v3(b.pos.x + d.x * r, 0.0f, b.pos.z + d.z * r);
      if (level_zone_at(&g.L, p.x, p.z) != g.zone || !level_body_ok(&g.L, p.x, p.z, 0.0f, MONS[MO_TENTACOLO].r, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      if (monster_spawn(g, MO_TENTACOLO, true, &p)) {
        got++;
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive && g.mo[k].type == MO_TENTACOLO && dist2d(g.mo[k].pos, p) < 0.1f) {
            g.mo[k].cd = 50 + 35 * q;                    // (one after the other)
            g.mo[k].el_swarm = q;
            g.mo[k].hp_max = g.mo[k].hp = g.mo[k].hp_max * ARM_HP[count_active(g)];
            g.mo[k].yaw = a;
          }
        burst(g, p + v3(0, 0.3f, 0), 8, PC_WATER, 4.0f);
      }
      break;
    }
  }
  ev_sound(g, SND_KRAKEN, b.pos);
  add_shake(g, 0.35f);
  plat_log("kraken: %d tentacoli (vita %.0f su %.0f, fotogramma %u)", got, (double)b.hp, (double)b.hp_max, g.tick);
}

// Ink on circles under the heroes, as many as INK_N (one each, then a little beside them).
void spit(Game& g) {
  const int n = INK_N[stage_of(g)];
  int done = 0;
  for (int q = 0; q < MAX_PLAYERS * 2 && done < n; ++q) {
    const int j = (g.boss_seq + q) % MAX_PLAYERS;
    if (!aimable(g, j) || g.pl[j].held > 0) continue;
    const Vec3 p = g.pl[j].pos, c = q < MAX_PLAYERS ? p : p + dir_yaw(rng_f(g) * D_TWO_PI) * 2.6f;
    if (level_zone_at(&g.L, c.x, c.z) != g.zone || level_hole_at(&g.L, c.x, c.z) || marked_at(g, c) || marked_at(g, p)) continue;
    bool stuck = false;                                  // (nobody without a way out of it)
    for (int i = 0; i < MAX_PLAYERS && !stuck; ++i)
      stuck = in_play(g, i) && dist2d(g.pl[i].pos, c) < INK_R + PL_R + 0.3f && !walks_out(g, i, v3(c.x, 0.0f, c.z), 0.0f, 0.0f, 0.0f, 0.0f, INK_FLY, INK_R);
    if (stuck) continue;
    lob(g, SK_INK, -2, g.boss.pos + v3(0, 1.2f, 0), v3(c.x, 0.0f, c.z), (float)INK_FLY * DT, INK_DMG * diff_dmg(g), INK_R, INK_R);
    done++;
  }
  g.boss_seq++;
  if (done > 0) ev_sound(g, SND_INK_SPIT, g.boss.pos);
}

void begin_roar(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  b.under = 0;
  act_begin(g, KA_ROAR, KRAKEN_ROAR_T);
  b.roar = KRAKEN_ROAR_T;
  add_shake(g, 0.5f);
  tide_call(g, stage == 1 ? 18 : 13);                    // (its own announcement gives way to the Kraken's)
  show_msg(g, tr("IL KRAKEN SMUOVE IL MARE!"), tr("le correnti girano attorno alla fossa"), 0x7FF0E4, 2, 120);
  ev_sound(g, SND_KRAKEN_ROAR, b.pos);
  plat_log("kraken: fase %d, smuove il mare (fotogramma %u)", stage + 1, g.tick);
}

}  // namespace

float kraken_hurt(const Game& g, float dmg) { return g.boss.act == KA_UP ? dmg * KRAKEN_UP_K : dmg; }

bool kraken_force_act(Game& g, int act) {
  Boss& b = g.boss;
  switch (act) {
    case KA_DEEP:
      b.under = 1;
      act_begin(g, KA_DEEP, 30);
      return true;
    case KA_RISE:
    case KA_UP:
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].alive && g.mo[k].type == MO_TENTACOLO) g.mo[k].alive = false;
      b.under = act == KA_RISE;
      b.exposed = act == KA_UP;
      act_begin(g, act, act == KA_RISE ? KRAKEN_RISE_T : KRAKEN_UP_T);
      return true;
    case KA_SINK: act_begin(g, KA_SINK, KRAKEN_SINK_T); return true;
    case KA_ROAR: begin_roar(g, stage_of(g) > 0 ? stage_of(g) : 1); return true;
    default: return false;
  }
}

void kraken_start(Game& g) {
  Boss& b = g.boss;
  b.pos = v3(g.L.boss_pos.x, 0.0f, g.L.boss_pos.z);
  b.target = -1;
  b.exposed = 0;
  b.under = 1;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
  act_begin(g, KA_DEEP, FIRST_WAIT);
  b.shots = 1;                                           // (the tentacles still to come out)
  b.cd = INK_EVERY;
  plat_log("kraken: nella fossa a %.1f %.1f", (double)b.pos.x, (double)b.pos.z);
}

void kraken_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq = clampf(b.sq + b.sq_v * DT, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= AGGRO_FADE;
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.roar = 0;
    b.act = KA_NONE;
    b.exposed = 0;
    b.under = 0;
    boss_sweep_away(g, PC_WATER);
    ev_sound(g, SND_KRAKEN_ROAR, b.pos);
    burst(g, b.pos + v3(0, 1.6f, 0), 30, PC_WATER, 6.0f);
    add_shake(g, 0.7f);
    show_msg(g, tr("IL KRAKEN È SCONFITTO!"), hero_playable(g, CH_MAREA) ? tr("nell'abisso torna la calma") : tr("Marea si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: kraken (fotogramma %u)", g.tick);
    return;
  }
  // It looks at the nearest hero.
  int near = -1;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && (near < 0 || dist2d(g.pl[j].pos, b.pos) < dist2d(g.pl[near].pos, b.pos))) near = j;
  b.target = near;
  if (near >= 0) {                                       // (never turning its back on the camera)
    const float want = clampf(yaw_of(g.pl[near].pos.x - b.pos.x, g.pl[near].pos.z - b.pos.z), -1.1f, 1.1f);
    b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(want - b.face), -1.5f * DT, 1.5f * DT));
  }
  b.act_t++;
  switch (b.act) {
    case KA_RISE:
      if (b.act_t < b.wind) break;
      b.under = 0;
      b.exposed = 1;
      b.alt = stage_by_hp(b);
      act_begin(g, KA_UP, KRAKEN_UP_T);
      burst(g, b.pos + v3(0, 0.6f, 0), 18, PC_WATER, 6.0f);
      add_shake(g, 0.4f);
      show_msg(g, tr("IL KRAKEN È STORDITO!"), tr("colpitelo adesso!"), 0x7FF0E4, 1, 90);
      ev_sound(g, SND_KRAKEN, b.pos);
      plat_log("kraken: a galla, stordito per %d fotogrammi (vita %.0f su %.0f, fotogramma %u)", KRAKEN_UP_T, (double)b.hp, (double)b.hp_max, g.tick);
      break;
    case KA_UP:
      if (stage_by_hp(b) <= b.alt && b.act_t < b.wind) break;
      b.exposed = 0;
      act_begin(g, KA_SINK, KRAKEN_SINK_T);              // (a third of its health gone meanwhile: down at once, then the sea moves)
      break;
    case KA_SINK:
      if (b.act_t < b.wind) break;
      if (stage_by_hp(b) > b.stage) {
        if (cards_enabled(g) && stage_by_hp(b) > g.boss_thirds) g.boss_card_due = stage_by_hp(b);     // (the choice at the end of this step, game.cpp)
        else begin_roar(g, stage_by_hp(b));
        break;
      }
      b.under = 1;
      b.shots = 1;
      act_begin(g, KA_DEEP, 40);
      burst(g, b.pos + v3(0, 0.4f, 0), 12, PC_WATER, 5.0f);
      ev_sound(g, SND_PLUNGE, b.pos);
      break;
    case KA_ROAR:
      if (b.act_t < b.wind) break;
      act_begin(g, KA_SINK, KRAKEN_SINK_T);
      break;
    default:                                             // under the water
      if (b.shots > 0) {
        if (b.act_t < b.wind) break;
        b.shots = 0;
        arms_out(g);
        b.cd = INK_EVERY / 2;
        break;
      }
      if (arms(g) == 0) {
        act_begin(g, KA_RISE, KRAKEN_RISE_T);
        ev_sound(g, SND_KRAKEN, b.pos);
        break;
      }
      if (b.cd > 0) b.cd--;
      if (b.cd == 0) {
        spit(g);
        b.cd = (int)((float)INK_EVERY / shoot_scale(g));
      }
      break;
  }
}

}  // namespace nettuno

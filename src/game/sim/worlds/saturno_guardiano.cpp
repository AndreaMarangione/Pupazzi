// Saturn (0.12): the Guardian of the Rings, its boss: a giant of ice and gold that sits in the dark of the Cassini division, in the
// middle of its arena (over the void: BossDef::ring), with its ring of eight blocks of ice turning round it. Its row is in BOSSES
// (worlds/registry.cpp), its states and numbers in worlds/saturno.h, its look in view/worlds/saturno_guardiano.cpp.
//
//  - The ring protects it: the straight shots stop on the block they meet (Boss::ring_hp, boss_ring_at in combat.cpp) and pass
//    between two of them; the blocks break. With two left or fewer the ring gives way and the guardian sits dazed five seconds,
//    its core uncovered: every hit counts half as much again. Then the blocks come back.
//  - Its moves, in turn, all marked before they come: a block thrown along a lane and back (twice in the last phase); two rings of
//    shock that run out from it over the arena, one after the other (jump them); blocks of ice on circles under the heroes.
//  - At 2/3 and at 1/3 of its health: the card choice, then "IL GUARDIANO MUOVE GLI ANELLI!": the blocks of its arena, still
//    until then, start sliding along their grooves (slides_call, slide.cpp), half of them, then all.
//  - It begins no move while a hero is in the air without control. Beaten, its blocks fall slowly into the dark.
#include "game/sim/worlds/saturno.h"
#include "game/sim/worlds/blows.h"
#include "platform/plat.h"

namespace saturno {

using namespace mon;
using namespace blow;

namespace {

const float THROW_DMG = 20.0f, WAVE_DMG = 16.0f, RAIN_DMG = 16.0f, THROW_SPEED = 11.0f, THROW_Y = 0.75f;
const int REST[3] = { 80, 62, 46 }, START_WAIT = 90, AIR_WAIT = 120;
const int RAIN_N[3] = { 3, 4, 5 };
const float SPIN_V[3] = { 0.55f, 0.7f, 0.95f }, AGGRO_FADE = 0.995f, LOOK_RATE = 2.2f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
float dmg_of(Game& g, float dmg) { return dmg * diff_dmg(g); }

void act_begin(Game& g, int act, int wind) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.wind = wind > 0 ? wind : 1;
}

void pick_hero(Game& g) {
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

bool anyone_up(const Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && (thrown(g.pl[j]) || g.pl[j].draft != 0)) return true;
  return false;
}

// The health of a block of the ring: with more heroes, more (as the boss's own).
float block_hp(Game& g) { return RING_HP * (0.6f + 0.4f * (float)count_active(g)); }

int blocks_left(const Boss& b) {
  int n = 0;
  for (int k = 0; k < b.ring_n; ++k) n += b.ring_hp[k] > 0.0f;
  return n;
}

// Every block back in its place.
void mend(Game& g) {
  Boss& b = g.boss;
  b.ring_n = RING_N;
  b.ring_r = GUARD_RING_R;
  b.ring_half = RING_BLOCK_R;
  for (int k = 0; k < RING_N; ++k) b.ring_hp[k] = block_hp(g);
}

// --- the throw ----------------------------------------------------------------------------------------------------------

// The lane of the throw towards its hero (as far as the first wall, THROW_LEN at most), unless it would lie over somebody
// already under another blow. False: nobody to aim at.
bool begin_throw(Game& g) {
  Boss& b = g.boss;
  if (!aimable(g, b.target)) return false;
  const Vec3 t = g.pl[b.target].pos;
  if (marked_at(g, t)) return false;
  b.act_yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z);
  b.lane = beam_len(g, b.pos, b.act_yaw, THROW_LEN, THROW_Y);
  act_begin(g, GA_THROW, THROW_WIND);
  Marker* mk = lane_mark(g, b.pos, b.act_yaw, b.lane, THROW_HALF, THROW_WIND, (int)(2.0f * b.lane / THROW_SPEED * 60.0f) + 6);
  if (mk) mk->t = 0;
  ev_sound(g, SND_GUARD_THROW, b.pos);
  return true;
}

void throw_block(Game& g) {
  Boss& b = g.boss;
  const Vec3 d = dir_yaw(b.act_yaw);
  Shot* s = shot_new(g, SK_BLOCK, -2, b.pos + d * 1.2f + v3(0, THROW_Y, 0), d * THROW_SPEED);
  if (s) {
    s->left = fmaxf(0.1f, b.lane - 1.2f);
    s->dest = s->pos;
    s->dmg = dmg_of(g, THROW_DMG);
    s->r = THROW_HALF - 0.1f;
    s->yaw = b.act_yaw;
    s->bounce = 0;
    s->hit = 0;
  }
  b.sq_v -= 1.5f;
}

// --- the waves and the rain ----------------------------------------------------------------------------------------------

void send_wave(Game& g) {
  Boss& b = g.boss;
  const Vec3 c = v3(b.pos.x, 0.0f, b.pos.z);
  Marker* w = wave_new(g, c, WAVE_R, WAVE_FRAMES, dmg_of(g, WAVE_DMG));
  if (w) w->hitmask |= spared(g);
  for (int k = 0; k < 12; ++k) {
    const float a = D_TWO_PI * (float)k / 12.0f;
    puff(g, c + v3(d_cos(a) * 2.0f, 0.2f, d_sin(a) * 2.0f), PK_SNOW, PC_SNOW, v3(d_cos(a) * 4.0f, 0.8f, d_sin(a) * 4.0f), 1.0f, 24);
  }
  add_shake(g, 0.3f);
  ev_sound(g, SND_GUARD_WAVE, b.pos);
  b.sq_v -= 3.0f;
}

// The next block of the rain: under the next hero in turn (Game::boss_seq), a little off them towards the guardian (whoever
// stands still steps out of it outwards), on the ground of the arena; none over another mark.
void rain_one(Game& g) {
  Boss& b = g.boss;
  for (int k = 0; k < MAX_PLAYERS; ++k) {
    const int j = (g.boss_seq + k) % MAX_PLAYERS;
    if (!aimable(g, j)) continue;
    const Vec3 p = g.pl[j].pos;
    Vec3 in = v3(b.pos.x - p.x, 0.0f, b.pos.z - p.z);
    const float l = fmaxf(sqrtf(in.x * in.x + in.z * in.z), 0.1f);
    Vec3 dest = v3(p.x + in.x / l * 0.3f, 0.0f, p.z + in.z / l * 0.3f);
    if (level_hole_at(&g.L, dest.x, dest.z)) dest = v3(p.x, 0.0f, p.z);
    if (level_zone_at(&g.L, dest.x, dest.z) != g.zone || marked_at(g, p)) continue;
    const float a = b.phase + D_TWO_PI * (float)(b.shots % RING_N) / (float)RING_N;
    const Vec3 from = b.pos + v3(d_sin(a) * GUARD_RING_R, 2.6f, d_cos(a) * GUARD_RING_R);
    if (!lob(g, SK_ICE, -2, from, dest, 1.15f, dmg_of(g, RAIN_DMG), RAIN_R - 0.2f, RAIN_R)) return;
    ev_sound(g, SND_ICE_DEBRIS, from);
    g.boss_seq = j + 1;
    return;
  }
}

// At 2/3 and at 1/3: it raises its arms and the blocks of the arena wake up.
void begin_call(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, GA_CALL, CALL_T);
  b.roar = CALL_T;
  add_shake(g, 0.3f);
  show_msg(g, tr("IL GUARDIANO MUOVE GLI ANELLI!"), tr("attenti ai blocchi che scivolano"), 0x9FE0F0, 2, 120);
  ev_sound(g, SND_GUARD_ROAR, b.pos);
  const int n = slides_call(g, stage == 1 ? (g.L.nslides + 1) / 2 : g.L.nslides);
  plat_log("guardiano: fase %d, i blocchi che scivolano ora sono %d (fotogramma %u)", stage + 1, n, g.tick);
}

// The next move: the card choice and the call if it is the time; otherwise the throw, the waves and the rain in turn. False: it
// looks again at the next step.
bool next_move(Game& g) {
  Boss& b = g.boss;
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                          // (the choice at the end of this step, game.cpp; then the call)
      return false;
    }
    begin_call(g, stage);
    return true;
  }
  if (anyone_up(g) && ++b.cd < AIR_WAIT) return false;
  b.cd = 0;
  static const int ORDER[6] = { GA_THROW, GA_WAVES, GA_RAIN, GA_THROW, GA_RAIN, GA_WAVES };
  for (int k = 0; k < 6; ++k) {
    const int act = ORDER[(b.alt + k) % 6];
    if (act == GA_THROW) {
      if (!begin_throw(g)) continue;
      b.shots = stage_of(g) == 2 ? 2 : 1;
    } else if (act == GA_WAVES) {
      act_begin(g, GA_WAVES, WAVES_WIND);
      b.shots = 2;
      ev_sound(g, SND_COL_RAISE, b.pos);
    } else {
      act_begin(g, GA_RAIN, 24);
      b.shots = RAIN_N[stage_of(g)] + (count_active(g) > 2 ? 1 : 0);
    }
    b.alt += k + 1;
    return true;
  }
  return false;
}

}  // namespace

float guardian_hurt(const Game& g, float dmg) { return g.boss.exposed ? dmg * EXPOSED_HURT : dmg; }

bool guardian_on_lane(const Game& g) {
  (void)g;
  return false;
}

bool guardian_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= GA_COUNT) return false;
  pick_hero(g);
  b.cd = 0;
  switch (act) {
    case GA_SIT: act_begin(g, GA_SIT, REST[stage_of(g)]); return true;
    case GA_THROW: b.shots = 1; return begin_throw(g);
    case GA_WAVES: act_begin(g, GA_WAVES, WAVES_WIND); b.shots = 2; return true;
    case GA_RAIN: act_begin(g, GA_RAIN, 24); b.shots = RAIN_N[stage_of(g)]; return true;
    case GA_CALL: begin_call(g, stage_of(g)); return true;
    case GA_EXPOSED:
      for (int k = 0; k < b.ring_n; ++k) b.ring_hp[k] = 0.0f;
      return true;
    default: return false;
  }
}

void guardian_start(Game& g) {
  Boss& b = g.boss;
  b.pos = v3(g.L.boss_pos.x, 0.0f, g.L.boss_pos.z);
  b.target = -1;
  mend(g);
  b.exposed = 0;
  act_begin(g, GA_SIT, START_WAIT);
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
  plat_log("guardiano: seduto a %.1f %.1f, %d blocchi attorno, %d nell'arena", (double)b.pos.x, (double)b.pos.z, b.ring_n, g.L.nslides);
}

void guardian_update(Game& g) {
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
    b.act = GA_NONE;
    b.exposed = 0;
    boss_sweep_away(g, PC_SNOW);
    ev_sound(g, SND_GUARD_ROAR, b.pos);
    burst(g, b.pos + v3(0, 1.8f, 0), 30, PC_SNOW, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("IL GUARDIANO È SCONFITTO!"), hero_playable(g, CH_ANELLO) ? tr("gli anelli tornano quieti") : tr("Anello si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: guardiano degli anelli (fotogramma %u)", g.tick);
    return;
  }
  const int st = stage_of(g);
  b.phase = d_wrap_pi(b.phase + SPIN_V[st] * (b.act == GA_CALL ? 2.0f : 1.0f) * DT);
  pick_hero(g);
  if (b.target >= 0 && b.act != GA_THROW && b.act != GA_EXPOSED) {
    const Vec3 t = g.pl[b.target].pos;
    b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(t.x - b.pos.x, t.z - b.pos.z) - b.face), -LOOK_RATE * DT, LOOK_RATE * DT));
  }
  b.act_t++;
  // The ring gives way: whatever it was preparing is over (its lane fades; what flies already goes on).
  if (b.act != GA_EXPOSED && b.act != GA_MEND && blocks_left(b) <= RING_OPEN) {
    for (int k = 0; k < b.ring_n; ++k) b.ring_hp[k] = 0.0f;
    if (b.act == GA_THROW && b.act_t < b.wind)
      for (int i = 0; i < MAX_MARKERS; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].yaw == b.act_yaw) g.mk[i].alive = false;
    b.exposed = 1;
    act_begin(g, GA_EXPOSED, EXPOSED_T);
    b.shots = 0;
    burst(g, b.pos + v3(0, 1.0f, 0), 20, PC_SNOW, 6.0f);
    add_shake(g, 0.35f);
    ev_sound(g, SND_RING_BREAK, b.pos);
    show_msg(g, tr("L'ANELLO È ROTTO!"), tr("colpitelo adesso!"), 0x9FE0F0, 1, 90);
    plat_log("guardiano: anello rotto, scoperto per %d fotogrammi (vita %.0f su %.0f, fotogramma %u)", EXPOSED_T, (double)b.hp, (double)b.hp_max, g.tick);
    return;
  }
  switch (b.act) {
    case GA_THROW:
      b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(b.act_yaw - b.face), -4.0f * DT, 4.0f * DT));
      if (b.act_t < b.wind) break;
      if (b.act_t == b.wind) throw_block(g);
      if (b.act_t < b.wind + (int)(2.0f * b.lane / THROW_SPEED * 60.0f)) break;
      if (--b.shots > 0 && begin_throw(g)) break;
      act_begin(g, GA_SIT, REST[st]);
      break;
    case GA_WAVES:
      if (b.act_t < b.wind) break;
      send_wave(g);
      if (--b.shots > 0) {
        act_begin(g, GA_WAVES, WAVE_GAP);
        break;
      }
      act_begin(g, GA_SIT, REST[st] + 30);
      break;
    case GA_RAIN:
      if (b.act_t < b.wind) break;
      if (b.shots > 0) {
        b.shots--;
        rain_one(g);
        b.act_t = 0;
        b.wind = b.shots > 0 ? RAIN_EVERY : (int)(lob_time(g, 1.15f) * 60.0f) + 4;
        break;
      }
      act_begin(g, GA_SIT, REST[st]);
      break;
    case GA_CALL:
      if (b.act_t >= b.wind) act_begin(g, GA_SIT, REST[st]);
      break;
    case GA_EXPOSED:
      if (b.act_t < b.wind) break;
      b.exposed = 0;
      act_begin(g, GA_MEND, MEND_T);
      mend(g);
      ev_sound(g, SND_GUARD_THROW, b.pos);
      break;
    case GA_MEND:
      if (b.act_t >= b.wind) act_begin(g, GA_SIT, REST[st]);
      break;
    default:
      if (b.act_t >= b.wind && count_alive(g) > 0 && !next_move(g)) b.act_t = b.wind;
      break;
  }
}

}  // namespace saturno

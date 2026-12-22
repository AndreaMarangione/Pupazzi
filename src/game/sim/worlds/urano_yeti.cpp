// Uranus (0.13): the methane yeti, its boss, on top of the cliff of Verona Rupes. Its row is in BOSSES (worlds/registry.cpp), its
// states and numbers in worlds/urano.h, its look in view/worlds/urano_yeti.cpp.
//
//  - It walks up to whoever strikes it the most. Its moves, all marked before they come:
//    the avalanche: it rolls itself up and goes along lanes marked together, that bounce off what they meet (once; twice in the
//    last phase), slick ice behind it. If a stretch ends against one of the four pillars of ice of the arena (Level::spire) it is
//    dazed there: nearly four seconds, and every hit counts half as much again. That is the way to beat it: stand in front of a
//    pillar, step aside in time;
//    the breath of methane: a sector that does no harm but closes in the ice whoever is in it (freeze_player, urano_gelo.cpp);
//    the stomp: up onto a marked circle, then a wave to jump; the ground it lands on stays frozen a while;
//    snowballs on circles under the heroes, for whoever keeps far away.
//  - At 2/3 and at 1/3 of its health: the card choice, then "LO YETI GELA TUTTO!": great patches of slick ice in the middle of the
//    arena for twenty seconds.
//  - It begins no move while a hero is in the air without control, and never two moves at whoever is closed in the ice.
#include "game/sim/worlds/urano.h"
#include "game/sim/worlds/blows.h"
#include "platform/plat.h"

namespace urano {

using namespace mon;
using namespace blow;

namespace {

const float ROLL_BLOW = 24.0f, STOMP_DMG = 22.0f, STOMP_WAVE_DMG = 14.0f, YBALL_DMG = 13.0f, HIT_TOP = 0.8f;
const float WALK[3] = { 1.7f, 2.0f, 2.3f }, AGGRO_FADE = 0.995f, BREATH_TOP = 1.6f, YBALL_R = 1.15f, PILLAR_NEAR = 0.75f;
const int REST[3] = { 62, 50, 40 }, START_WAIT = 80, AIR_WAIT = 120, BALLS_N[3] = { 3, 4, 5 }, BALLS_EVERY = 16;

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
    const float s = b.aggro[j] - dist2d(g.pl[j].pos, b.pos) - (g.pl[j].iced > 0 ? 40.0f : 0.0f);
    if (s > bs) {
      bs = s;
      best = j;
    }
  }
  b.target = best;
}

bool anyone_up(const Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && thrown(g.pl[j])) return true;
  return false;
}

void face_yaw_to(Boss& b, float yaw, float rate) { b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT)); }

void snow_ring(Game& g, Vec3 c, int n, float r, float speed) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    puff(g, c + v3(d_cos(a) * r, 0.2f, d_sin(a) * r), PK_SNOW, PC_SNOW, v3(d_cos(a) * speed, 0.9f, d_sin(a) * speed), 1.1f, 26);
  }
}

// The pillar whose foot a body of radius r at p touches, going towards yaw: its index, -1 none.
int pillar_at(const Game& g, Vec3 p, float yaw, float r) {
  const Vec3 q = p + dir_yaw(yaw) * 0.4f;
  for (int k = 0; k < g.L.nspires; ++k)
    if (dist2d(q, g.L.spire[k]) < g.L.spire_r[k] + r + PILLAR_NEAR - 0.4f) return k;
  return -1;
}

// --- the avalanche ----------------------------------------------------------------------------------------------------------

// The lanes of the avalanche towards its hero, marked together; a pillar ends them. False: they do not reach its hero, or they
// would lie over somebody under another blow.
bool begin_roll(Game& g) {
  Boss& b = g.boss;
  if (!aimable(g, b.target)) return false;
  const Vec3 t = g.pl[b.target].pos;
  if (marked_at(g, t) || dist2d(t, b.pos) < 1.0f) return false;
  const float yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z), r = YETI_ROLL_R;
  bool wall;
  int n = bounce_path(g, b.pos, yaw, r, ROLL_LEN, stage_of(g) == 2 ? 2 : 1, b.path, &wall);
  if (dist2d(b.path[0], b.path[1]) < dist2d(t, b.pos) - r) return false;
  for (int s = 0; s < n; ++s) {
    const Vec3 a = b.path[s], e = b.path[s + 1];
    if (pillar_at(g, e, yaw_of(e.x - a.x, e.z - a.z), r) >= 0) n = s + 1;       // (it ends there)
  }
  float before = 0.0f;
  for (int s = 0; s < n; ++s) {
    const Vec3 a = b.path[s], e = b.path[s + 1];
    before += dist2d(a, e);
    lane_mark(g, a, yaw_of(e.x - a.x, e.z - a.z), dist2d(a, e) + r * 0.8f, r + 0.1f, YETI_ROLL_WIND, (int)(before / ROLL_SPEED[stage_of(g)] * 60.0f) + 4);
  }
  b.path_n = (uint8_t)n;
  b.path_i = 0;
  b.run = 0.0f;
  b.lane = -1.0f;                                       // (metres at the last patch of ice)
  b.act_yaw = yaw;
  b.hitmask = spared(g);
  b.vx = b.vz = 0.0f;
  act_begin(g, YA_ROLL, YETI_ROLL_WIND);
  ev_sound(g, SND_YETI_ROAR, b.pos);
  return true;
}

void roll_over(Game& g) {
  Boss& b = g.boss;
  for (int i = 0; i < MAX_MARKERS; ++i)
    for (int q = 0; q < b.path_n; ++q)
      if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].pos.x == b.path[q].x && g.mk[i].pos.z == b.path[q].z) g.mk[i].alive = false;
  b.path_n = 0;
}

void roll_update(Game& g) {
  Boss& b = g.boss;
  if (b.act_t < b.wind) {
    face_yaw_to(b, b.act_yaw, 6.0f);
    if (b.act_t == b.wind - 14) b.sq_v -= 2.5f;
    return;
  }
  if (b.act_t == b.wind) ev_sound(g, SND_ROLL, b.pos);
  const Vec3 a = b.path[b.path_i], e = b.path[b.path_i + 1], d = normalize(e - a);
  const float l = dist2d(a, e), step = ROLL_SPEED[stage_of(g)] * diff_speed(g) * DT;
  b.run = fminf(b.run + step, l);
  b.pos.x = a.x + d.x * b.run;
  b.pos.z = a.z + d.z * b.run;
  b.act_yaw = b.face = yaw_of(d.x, d.z);
  b.phase += step / YETI_ROLL_R;
  if (b.run >= b.lane + 1.2f) {
    b.lane = b.run;
    pool_new(g, v3(b.pos.x, 0.0f, b.pos.z), 1.2f, TRAIL_ICE_T, POOL_ICE);
  }
  if ((b.act_t & 1) == 0) puff(g, b.pos - d * 1.0f + v3(0, 0.2f, 0), PK_SNOW, PC_SNOW, v3(-d.x * 1.2f, 1.0f, -d.z * 1.2f), 1.3f, 20);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || ((b.hitmask >> j) & 1u) || p.pos.y > HIT_TOP || dist2d(p.pos, b.pos) > YETI_ROLL_R + PL_R + 0.05f) continue;
    b.hitmask |= (uint8_t)(1u << j);
    const float side = (p.pos.x - b.pos.x) * d.z - (p.pos.z - b.pos.z) * d.x >= 0.0f ? 1.0f : -1.0f;
    if (hurt_player(g, j, dmg_of(g, ROLL_BLOW), p.pos - d, 0.0f)) push_player(g, j, d.z * side * 9.0f, -d.x * side * 9.0f, 0);
    add_shake(g, 0.15f);
  }
  if (b.run < l - 1e-3f) return;
  const int pillar = pillar_at(g, b.pos, b.act_yaw, YETI_ROLL_R);
  burst(g, b.pos + d * YETI_ROLL_R + v3(0, 0.9f, 0), 12, PC_SNOW, 4.5f);
  add_shake(g, pillar >= 0 ? 0.5f : 0.3f);
  b.sq_v -= 3.0f;
  if (pillar >= 0) {                                    // into a pillar: dazed
    roll_over(g);
    b.exposed = 1;
    act_begin(g, YA_DAZED, YETI_DAZED_T);
    burst(g, g.L.spire[pillar] + v3(0, 2.2f, 0), 18, PC_SNOW, 5.0f);
    ev_sound(g, SND_PILLAR, b.pos);
    show_msg(g, tr("LO YETI È STORDITO!"), tr("colpitelo adesso!"), 0x7FD8E8, 1, 90);
    plat_log("yeti: contro il pilastro %d, stordito per %d fotogrammi (vita %.0f su %.0f, fotogramma %u)", pillar + 1, YETI_DAZED_T, (double)b.hp, (double)b.hp_max, g.tick);
    return;
  }
  ev_sound(g, SND_WALRUS_CRASH, b.pos);
  if (b.path_i + 1 < b.path_n) {                        // the bounce, along the next stretch
    b.path_i++;
    b.run = 0.0f;
    b.lane = -1.0f;
    return;
  }
  roll_over(g);
  act_begin(g, YA_REST, REST[stage_of(g)]);
}

// --- the breath ------------------------------------------------------------------------------------------------------------

float breath_half() { return D_PI / 6.0f; }             // (one of the spans the view draws: SWEEP_SPANS)

bool begin_breath(Game& g) {
  Boss& b = g.boss;
  if (!aimable(g, b.target) || g.pl[b.target].iced != 0) return false;
  const Vec3 t = g.pl[b.target].pos;
  if (marked_at(g, t) || dist2d(t, b.pos) > BREATH_R - 0.8f) return false;
  const float yaw = yaw_of(t.x - b.pos.x, t.z - b.pos.z);
  if (!clear_of_blows(g, b.pos, yaw, BREATH_R, 0.0f, breath_half())) return false;
  const int wind = BREATH_WIND + (slips(g, b.target) ? ICE_MORE : 0);
  sector_mark(g, b.pos, yaw, BREATH_R, breath_half(), wind);
  b.act_yaw = yaw;
  b.vx = b.vz = 0.0f;
  act_begin(g, YA_BREATH, wind);
  ev_sound(g, SND_BREATH_IN, b.pos);
  return true;
}

void breathe(Game& g) {
  Boss& b = g.boss;
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > BREATH_TOP || !in_sector(b.pos, b.act_yaw, BREATH_R, breath_half(), p.pos)) continue;
    if (level_blocked(&g.L, v3(b.pos.x, 1.4f, b.pos.z), player_chest(p))) continue;
    n += freeze_player(g, j) ? 1 : 0;
  }
  for (int s = -1; s <= 1; ++s)
    for (int k = 1; k <= 5; ++k) {
      const Vec3 d = dir_yaw(b.act_yaw + breath_half() * 0.65f * (float)s);
      puff(g, b.pos + d * (1.0f + (float)k * 1.1f) + v3(0, 0.9f, 0), PK_SNOW, PC_SNOW, d * 5.0f + v3(0, 0.3f, 0), 1.0f + 0.2f * (float)k, 26);
    }
  ev_sound(g, SND_BREATH, b.pos);
  b.sq_v += 2.5f;
  plat_log("yeti: soffio, %d eroi chiusi nel ghiaccio (fotogramma %u)", n, g.tick);
}

// --- the stomp --------------------------------------------------------------------------------------------------------------------

// Where it can land near p: the nearest place its body fits (half a metre at a time, 16 ways).
bool landing_spot(Game& g, Vec3 p, Vec3* out) {
  const float r = boss_r(g);
  if (fits(g, p.x, p.z, r)) {
    *out = v3(p.x, 0.0f, p.z);
    return true;
  }
  for (float d = 0.5f; d <= 4.0f; d += 0.5f)
    for (int a = 0; a < 16; ++a) {
      const Vec3 q = p + dir_yaw((float)a * (D_PI / 8.0f)) * d;
      if (!fits(g, q.x, q.z, r)) continue;
      *out = v3(q.x, 0.0f, q.z);
      return true;
    }
  return false;
}

bool begin_stomp(Game& g) {
  Boss& b = g.boss;
  if (!aimable(g, b.target)) return false;
  Vec3 spot;
  if (marked_at(g, g.pl[b.target].pos) || !landing_spot(g, g.pl[b.target].pos, &spot)) return false;
  b.aim = spot;
  b.check = b.pos;
  b.vx = b.vz = 0.0f;
  const int wind = STOMP_WIND + (slips(g, b.target) ? ICE_MORE : 0);
  act_begin(g, YA_STOMP, wind);
  marker_new(g, MK_LOB, spot, STOMP_R, wind + 2);
  b.act_yaw = yaw_of(spot.x - b.pos.x, spot.z - b.pos.z);
  ev_sound(g, SND_YETI_JUMP, b.pos);
  return true;
}

void stomp_update(Game& g) {
  Boss& b = g.boss;
  const int up = b.wind - (STOMP_WIND - 22);              // it crouches, then it is in the air until the end
  face_yaw_to(b, b.act_yaw, 6.0f);
  if (b.act_t < up) {
    if (b.act_t == up - 8) b.sq_v -= 3.0f;
    return;
  }
  const float f = clampf((float)(b.act_t - up) / (float)(b.wind - up), 0.0f, 1.0f);
  b.pos.x = lerpf(b.check.x, b.aim.x, f);
  b.pos.z = lerpf(b.check.z, b.aim.z, f);
  boss_fly(g, f < 1.0f ? STOMP_H * 4.0f * f * (1.0f - f) : 0.0f);
  if (b.act_t < b.wind) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > 0.6f || dist2d(p.pos, b.pos) > STOMP_R + PL_R * 0.5f) continue;
    hurt_player(g, j, dmg_of(g, STOMP_DMG), b.pos, 7.0f);
  }
  Marker* w = wave_new(g, b.pos, STOMP_WAVE_R, STOMP_WAVE_T, dmg_of(g, STOMP_WAVE_DMG));
  if (w) w->hitmask |= spared(g);
  pool_new(g, v3(b.pos.x, 0.0f, b.pos.z), ICE_PATCH_R, STOMP_ICE_T, POOL_ICE);
  snow_ring(g, b.pos, 14, 1.2f, 3.6f);
  burst(g, b.pos + v3(0, 0.4f, 0), 12, PC_SNOW, 4.5f);
  add_shake(g, 0.45f);
  ev_sound(g, SND_YETI_STOMP, b.pos);
  b.sq_v -= 4.0f;
  act_begin(g, YA_REST, REST[stage_of(g)]);
}

// --- the snowballs, the roar ------------------------------------------------------------------------------------------------------

void ball_one(Game& g) {
  Boss& b = g.boss;
  for (int k = 0; k < MAX_PLAYERS; ++k) {
    const int j = (g.boss_seq + k) % MAX_PLAYERS;
    if (!aimable(g, j) || g.pl[j].iced > 0) continue;
    const Vec3 p = g.pl[j].pos;
    if (level_zone_at(&g.L, p.x, p.z) != g.zone || marked_at(g, p)) continue;
    const Vec3 from = b.pos + dir_yaw(b.face + 0.5f) * 1.0f + v3(0, 2.6f, 0);
    Shot* s = lob(g, SK_SNOWBALL, -2, from, v3(p.x, 0.0f, p.z), 1.05f, dmg_of(g, YBALL_DMG), YBALL_R, YBALL_R);
    if (!s) return;
    ev_sound(g, SND_SNOWBALL, from);
    b.sq_v += 1.2f;
    g.boss_seq = j + 1;
    return;
  }
}

void begin_roar(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  b.vx = b.vz = 0.0f;
  act_begin(g, YA_ROAR, ROAR_T);
  b.roar = ROAR_T;
  add_shake(g, 0.4f);
  show_msg(g, tr("LO YETI GELA TUTTO!"), tr("attenti: si scivola!"), 0x7FD8E8, 2, 120);
  ev_sound(g, SND_YETI_ROAR, b.pos);
  // Great patches of slick ice round the middle of the arena, more of them the second time.
  const int n = stage == 1 ? 4 : 6;
  const Vec3 c = cell_center(&g.L, (g.L.zones[g.zone].x0 + g.L.zones[g.zone].x1) / 2, (g.L.zones[g.zone].z0 + g.L.zones[g.zone].z1) / 2);
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n + 0.4f;
    const Vec3 p = c + v3(d_sin(a), 0.0f, d_cos(a)) * 5.0f;
    if (level_zone_at(&g.L, p.x, p.z) == g.zone && level_top_at(&g.L, p.x, p.z) < 0.5f) pool_new(g, p, ICE_PATCH_R, ROAR_ICE_T, POOL_ICE);
  }
  plat_log("yeti: fase %d, gela l'arena (fotogramma %u)", stage + 1, g.tick);
}

// --- between the moves ------------------------------------------------------------------------------------------------------------------

void walk(Game& g) {
  Boss& b = g.boss;
  if (b.target < 0) {
    b.vx = b.vz = 0.0f;
    return;
  }
  const Vec3 t = g.pl[b.target].pos;
  const float r = boss_r(g), d = dist2d(t, b.pos), v = WALK[stage_of(g)] * diff_speed(g);
  face_yaw_to(b, yaw_of(t.x - b.pos.x, t.z - b.pos.z), 4.0f);
  if (d < r + PL_R + 0.6f) {
    b.vx = b.vz = 0.0f;
    b.amp = lerpf(b.amp, 0.0f, 0.15f);
    return;
  }
  Vec3 to = t;
  if (!line_ok(g, b.pos, t, r)) {                       // round the pillars: the path field, every quarter of a second
    if (--b.repath <= 0) {
      b.repath = 15;
      field_build(g, t);
      if (field_way(g, b.pos, &b.way, r) != WAY_GO) b.way = b.pos;
    }
    to = b.way;
  } else {
    b.repath = 0;
  }
  const float ex = to.x - b.pos.x, ez = to.z - b.pos.z, e = sqrtf(ex * ex + ez * ez);
  if (e < 0.05f) return;
  b.vx += (ex / e * v - b.vx) * 0.12f;
  b.vz += (ez / e * v - b.vz) * 0.12f;
  float nx = b.pos.x + b.vx * DT, nz = b.pos.z + b.vz * DT;
  if (!fits(g, nx, nz, r - 0.05f)) {
    if (fits(g, nx, b.pos.z, r - 0.05f)) nz = b.pos.z;
    else if (fits(g, b.pos.x, nz, r - 0.05f)) nx = b.pos.x;
    else { nx = b.pos.x; nz = b.pos.z; }
  }
  b.phase += dist2d(v3(nx, 0, nz), b.pos) * 2.2f;
  b.amp = lerpf(b.amp, 1.0f, 0.1f);
  b.pos.x = nx;
  b.pos.z = nz;
}

// The next move: the card choice and the roar if it is the time; otherwise by turns, the one that suits the distance. False: it goes
// on walking and looks again at the next step.
bool next_move(Game& g) {
  Boss& b = g.boss;
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                          // (the choice at the end of this step, game.cpp; then the roar)
      return false;
    }
    begin_roar(g, stage);
    return true;
  }
  if (anyone_up(g) && ++b.cd < AIR_WAIT) return false;
  b.cd = 0;
  static const int ORDER[8] = { YA_ROLL, YA_BREATH, YA_STOMP, YA_ROLL, YA_BALLS, YA_BREATH, YA_ROLL, YA_STOMP };
  for (int k = 0; k < 8; ++k) {
    const int act = ORDER[(b.alt + k) % 8];
    if (act == YA_ROLL && !begin_roll(g)) continue;
    if (act == YA_BREATH && !begin_breath(g)) continue;
    if (act == YA_STOMP && !begin_stomp(g)) continue;
    if (act == YA_BALLS) {
      act_begin(g, YA_BALLS, 26);
      b.vx = b.vz = 0.0f;
      b.shots = BALLS_N[stage_of(g)] + (count_active(g) > 2 ? 1 : 0);
    }
    b.alt += k + 1;
    return true;
  }
  return false;
}

}  // namespace

float yeti_hurt(const Game& g, float dmg) { return g.boss.exposed ? dmg * YETI_DAZED_K : dmg; }

bool yeti_on_lane(const Game& g) {
  const Boss& b = g.boss;
  return b.act == YA_ROLL && b.act_t >= b.wind && b.path_i + 1 >= b.path_n;
}

bool yeti_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= YA_COUNT) return false;
  pick_hero(g);
  b.cd = 0;
  switch (act) {
    case YA_WALK: act_begin(g, YA_WALK, REST[stage_of(g)]); return true;
    case YA_ROLL: return begin_roll(g);
    case YA_BREATH: return begin_breath(g);
    case YA_STOMP: return begin_stomp(g);
    case YA_BALLS: act_begin(g, YA_BALLS, 26); b.shots = BALLS_N[stage_of(g)]; return true;
    case YA_ROAR: begin_roar(g, stage_of(g)); return true;
    case YA_DAZED: b.exposed = 1; act_begin(g, YA_DAZED, YETI_DAZED_T); return true;
    default: return false;
  }
}

void yeti_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, boss_r(g), FIT_MID);
  b.pos = boss_spot(g, boss_r(g));
  b.target = -1;
  b.exposed = 0;
  b.path_n = b.path_i = 0;
  act_begin(g, YA_WALK, START_WAIT);
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
  plat_log("yeti: a %.1f %.1f, %d pilastri", (double)b.pos.x, (double)b.pos.z, g.L.nspires);
}

void yeti_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;
    if (b.fly_h > 0.0f) {                                // (beaten in the air: it falls where it was going)
      b.fly_h = fmaxf(0.0f, b.fly_h - 0.14f);
      b.pos.x = lerpf(b.pos.x, b.aim.x, 0.12f);
      b.pos.z = lerpf(b.pos.z, b.aim.z, 0.12f);
    }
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
    b.act = YA_NONE;
    b.exposed = 0;
    boss_sweep_away(g, PC_SNOW);
    for (int j = 0; j < MAX_PLAYERS; ++j)                // (nobody stays closed in the ice)
      if (g.pl[j].iced > 0) g.pl[j].iced = 1;
    ev_sound(g, SND_YETI_ROAR, b.pos);
    burst(g, b.pos + v3(0, 1.6f, 0), 30, PC_SNOW, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("LO YETI È SCONFITTO!"), hero_playable(g, CH_ROTOLO) ? tr("sulla rupe torna il silenzio") : tr("Rotolo si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: yeti di metano (fotogramma %u)", g.tick);
    return;
  }
  const int st = stage_of(g);
  pick_hero(g);
  b.act_t++;
  switch (b.act) {
    case YA_ROLL: roll_update(g); break;
    case YA_BREATH:
      face_yaw_to(b, b.act_yaw, 6.0f);
      if (b.act_t < b.wind) break;
      if (b.act_t == b.wind) breathe(g);
      if (b.act_t >= b.wind + 24) act_begin(g, YA_REST, REST[st]);
      break;
    case YA_STOMP: stomp_update(g); break;
    case YA_BALLS:
      if (b.target >= 0) face_yaw_to(b, yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z), 5.0f);
      if (b.act_t < b.wind) break;
      if (b.shots > 0) {
        b.shots--;
        ball_one(g);
        b.act_t = 0;
        b.wind = b.shots > 0 ? BALLS_EVERY : 40;
        break;
      }
      act_begin(g, YA_WALK, REST[st]);
      break;
    case YA_ROAR:
      if (b.act_t >= b.wind) act_begin(g, YA_WALK, REST[st]);
      break;
    case YA_DAZED:
      if (b.act_t < b.wind) break;
      b.exposed = 0;
      act_begin(g, YA_WALK, REST[st]);
      break;
    case YA_REST:
      b.amp = lerpf(b.amp, 0.0f, 0.15f);
      if (b.act_t >= 26) act_begin(g, YA_WALK, REST[st]);
      break;
    default:
      walk(g);
      if (b.act_t >= b.wind && count_alive(g) > 0 && !next_move(g)) b.act_t = b.wind;
      break;
  }
}

}  // namespace urano

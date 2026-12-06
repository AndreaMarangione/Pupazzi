// The Moon's boss (0.7): the worm of the craters, in its arena La tana del verme with the dens 'V'
// (Level::dens). Its row is in BOSSES (worlds/registry.cpp), its actions (WA_*) in worlds/luna.h, its
// look in view/worlds/luna_verme.cpp, its tests in tests/test_luna_boss.cpp.
//
// It lives under the ground, where nothing reaches it (Boss::under), and comes out to fight. One cycle:
//  - a den trembles and smokes (WA_RISE, 1 s) with a red ring around it, then it comes out: whoever is
//    still at the rim is hurt a little and pushed away;
//  - out of the den, open to every hit, it attacks once (twice from the second phase): a volley of
//    lobbed stones (WA_VOLLEY: 3, 5, 7 according to the phase, each with its red circle, at the heroes
//    in turn and where they are going), or, when a hero is within its reach, the slam (WA_SLAM): it rears
//    up while the lane towards that hero is marked on the ground, then crashes down along it (whoever
//    is in the lane is hurt and thrown aside) and lies there with its head on the ground: the hits deal
//    50% more, as on the stunned gladiator, until it pulls back into the den. Slam and volley in turn;
//  - it dives (WA_DIVE) and hunts under the ground (WA_CHASE, the mound that runs) the hero who hurt it
//    the most lately: under them the circle of 2 m fills in 0.6 s (WA_ERUPT) and it erupts. Whoever is
//    on the ground in it is hurt and thrown up: running out of it or jumping avoids it. It stays out two
//    seconds, open to every hit, dives and goes back under the ground (WA_BACK) to a den at a fair
//    distance from the heroes. In the last phase it hunts twice in a row (the first time it stays out
//    only a moment);
//  - at 2/3 and at 1/3 of its health, as soon as the move in progress is over: the card choice (as with
//    the gladiator), then it roars (WA_ROAR: hits take a quarter) and calls the fleas out of the dens; it
//    gets faster (shorter windups, a faster mound, more stones, two attacks at every den).
// One thing that hurts at a time: a volley is over when its stones have landed; after a slam it lies
// still and pulls back before anything else, after an eruption it stays out without attacking.
//
// Its state is the generic one of Boss (game_int.h), used so:
//   den        the den it is in, came out of last or is going to (-1: the map has none);
//   shots      stones still to come in the volley; end_t: act_t of the last one thrown (the drawing);
//   act_yaw, lane, run    the slam: direction of its lane, metres from the den's centre to where its
//              head lands, metres where the head is now; end_t: act_t of the impact; cd: frames it lies;
//   aim        where it erupts;
//   alt        attacks still to make at this den; stuck_n: hunts still to make before going back; idle_t:
//              the hero hunted last (-1: none yet, from this den);
//   queued     what follows the dive (WA_CHASE, WA_BACK);
//   amp        how far out of the ground it is (0..1) and phase the metres run under the ground (the
//              drawing); roar: frames left of the roar (the common drawing makes it flash);
//   aggro      the recent damage of every hero (whoever hurts it the most is hunted);
//   way, direct, repath, check, check_t, side_t   its way under the ground and the "stuck" check.
#include "game/sim/worlds/luna.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace luna {

using namespace mon;

namespace {

// Times in frames (60 a second), lengths in metres.
const float WIND_K[3] = { 1.0f, 0.88f, 0.76f };    // shorter windups at every phase
const int START_WAIT = 90;                          // under its first den, before the first rise
const int RISE_T = 60;                              // the den trembles and smokes (times WIND_K)
const float RISE_RING = 0.45f, RISE_DMG = 12.0f;    // the ring of the rise, beyond its radius; its hit
const int EMERGE_T = 12;                            // from all under to all out (Boss::amp, the drawing)
const int ATTACKS[3] = { 1, 2, 2 };                 // attacks at every den
const int HUNTS[3] = { 1, 1, 2 };                   // hunts under the ground before going back to a den
const int VOLLEY_WIND = 30, VOLLEY_REST = 36;
const int VOLLEY_GAP[3] = { 16, 14, 12 };
const int VOLLEY_N[3] = { 3, 5, 7 };
const float STONE_T = 1.2f, STONE_R = 1.1f, STONE_DMG = 16.0f, STONE_LEAD = 0.8f, STONE_SPREAD = 1.0f;
const float MOUTH_Y = 4.2f, MOUTH_Z = 0.9f;         // where the stones leave its mouth (shared with the drawing)
const int SLAM_WIND = 54, SLAM_FALL = 8, SLAM_BACK = 36;
const int SLAM_LIE[3] = { 120, 105, 90 };
const float SLAM_LEN = 8.0f, SLAM_MIN = 4.0f, SLAM_HW = 1.2f, SLAM_DMG = 30.0f, SLAM_HURT_K = 1.5f;
const int DIVE_T = 30;
const float UNDER_SPEED[3] = { 5.0f, 5.6f, 6.2f };  // the mound (the heroes go at 4.7-5)
const float BACK_K = 1.25f;                         // ...going back to a den
const int CHASE_MIN = 45, CHASE_MAX = 240, BACK_MAX = 420;
const int ERUPT_WARN = 36, OUT_T = 120, OUT_SHORT = 40;
const float ERUPT_R = 2.0f, ERUPT_DMG = 26.0f, ERUPT_UP = 2.2f;
const int ROAR_T = 80, ROAR_CALL = 30;
const float ROAR_HURT_K = 0.25f;
const int FLEAS_BASE[3] = { 0, 1, 2 };              // fleas at the roar: these plus one per hero
const int MONSTER_CAP = 8;
const float MOUND_R = 0.6f;
const float DEN_FAIR = 7.0f;                        // it comes out of a den about this far from the nearest hero

float worm_r(void) { return BOSSES[BOSS_VERME].r; }
int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int wind_of(const Game& g, int frames) { return (int)((float)frames * WIND_K[stage_of(g)] + 0.5f); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return g.boss.target >= 0 && g.boss.target < MAX_PLAYERS && in_play(g, g.boss.target); }
Vec3 den_pos(const Game& g, int d) { return d >= 0 && d < g.L.ndens ? g.L.dens[d].c : g.L.boss_pos; }
float den_rad(const Game& g, int d) { return d >= 0 && d < g.L.ndens ? g.L.dens[d].r : 0.0f; }
bool at_den(const Game& g) { return dist2d(g.boss.pos, den_pos(g, g.boss.den)) < 0.3f; }

void face_toward(Game& g, Vec3 p, float rate) {
  Boss& b = g.boss;
  const float yaw = yaw_of(p.x - b.pos.x, p.z - b.pos.z);
  b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw - b.face), -rate * DT, rate * DT));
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

// The hero to hunt under the ground: whoever hurt it the most lately (at least 30), otherwise the
// nearest; not `skip` (the one just hunted) if there is anybody else.
int hunt_pick(Game& g, int skip) {
  const Boss& b = g.boss;
  int best = -1;
  float bs = -1e30f;
  for (int pass = 0; pass < 2 && best < 0; ++pass)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      if (!in_play(g, j) || (pass == 0 && j == skip)) continue;
      const float s = (b.aggro[j] >= 30.0f ? 1000.0f + b.aggro[j] : 0.0f) - dist2d(g.pl[j].pos, b.pos);
      if (s > bs) { bs = s; best = j; }
    }
  return best;
}

// The den to come out of next: about DEN_FAIR from the nearest hero, never with a hero at its rim,
// not the one it has just left (with three dens or more); between the two best, the second one time
// in three. -1 if the map has none.
int den_next(Game& g, int last) {
  int best = -1, second = -1;
  float bs = 1e30f, ss = 1e30f;
  for (int d = 0; d < g.L.ndens; ++d) {
    float near = 1e30f;
    for (int j = 0; j < MAX_PLAYERS; ++j)
      if (in_play(g, j)) near = fminf(near, dist2d(g.pl[j].pos, g.L.dens[d].c));
    float s = near < 1e29f ? fabsf(near - DEN_FAIR) : 0.0f;
    if (near < g.L.dens[d].r + worm_r() + RISE_RING + 0.6f) s += 20.0f;
    if (d == last && g.L.ndens > 2) s += 40.0f;
    if (s < bs) {
      second = best;
      ss = bs;
      best = d;
      bs = s;
    } else if (s < ss) {
      second = d;
      ss = s;
    }
  }
  if (second >= 0 && ss < bs + 4.0f) {
    const uint32_t roll = rng_next(g);
    if (roll % 3u == 0u) return second;
  }
  return best;
}

void dust_ring(Game& g, Vec3 c, int n, float r, float size) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.5f) / (float)n;
    puff(g, c + v3(d_cos(a) * r, 0.15f, d_sin(a) * r), PK_PUFF, PC_REGOLITH, v3(d_cos(a) * 2.0f, 1.4f, d_sin(a) * 2.0f), size, 30);
  }
}

// --- under the ground ---------------------------------------------------------------------------------

// One step under the ground towards `to` at speed m/s, on the paths of whoever walks (around walls,
// rocks, crevasses and dens, as Monster::under): straight when nothing is in the way of the mound,
// otherwise along the field of the big walkers built for its size. Just dived into a den, it first
// leaves it straight towards `to` along its tunnel (where only walls, rocks and trees stop it). True
// when it is within `near`.
bool burrow(Game& g, Vec3 to, float speed, float near) {
  Boss& b = g.boss;
  if (++g.session.boss_free_t >= 30) {             // broken crates: more room to pass
    g.session.boss_free_t = 0;
    if (crates_whole(g) != g.session.boss_crates) {
      grid_build(g, MOUND_R, FIT_EDGE);
      g.session.boss_field_ok = false;
    }
  }
  const float d = dist2d(to, b.pos);
  if (d <= near) return true;
  const bool tunnel = !level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, MOUND_R, PL_STEP, BODY_WALK | BODY_PIT);
  const int body = tunnel ? BODY_FLY : BODY_WALK | BODY_PIT;
  if (tunnel) {
    b.direct = true;
    b.repath = 0;
  } else if (--b.repath <= 0 || (!b.direct && dist2d(b.pos, b.way) < 0.3f)) {
    b.repath = 8;
    const float k = d > near ? (d - near) / d : 0.0f;
    b.direct = line_ok(g, b.pos, v3(b.pos.x + (to.x - b.pos.x) * k, 0.0f, b.pos.z + (to.z - b.pos.z) * k), MOUND_R);
    if (!b.direct) {
      if (!g.session.boss_field_ok || dist2d(to, g.session.boss_goal) > 1.0f || ++g.session.boss_field_t >= 4) {
        g.session.boss_field_t = 0;
        field_build(g, to);
      }
      if (field_way(g, b.pos, &b.way, MOUND_R) != WAY_GO) b.way = b.direct ? to : b.pos;   // as near as it gets
    }
  }
  const Vec3 w = b.direct ? to : b.way;
  const float wx = w.x - b.pos.x, wz = w.z - b.pos.z, wl = sqrtf(wx * wx + wz * wz);
  if (wl > 1e-3f) {
    const float step = fminf(speed * DT, wl);
    float nx = b.pos.x + wx / wl * step, nz = b.pos.z + wz / wl * step;
    level_push_out(&g.L, &nx, &nz, 0.0f, MOUND_R, PL_STEP, body);
    level_body_guard(&g.L, b.pos.x, b.pos.z, &nx, &nz, 0.0f, MOUND_R, PL_STEP, body);
    const float moved = sqrtf((nx - b.pos.x) * (nx - b.pos.x) + (nz - b.pos.z) * (nz - b.pos.z));
    if (moved > 1e-3f) b.face = yaw_of(nx - b.pos.x, nz - b.pos.z);
    b.pos.x = nx;
    b.pos.z = nz;
    b.phase += moved;
    if (b.phase > 1000.0f) b.phase -= 1000.0f;
  }
  if ((b.act_t & 3) == 0) puff(g, b.pos + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.1f, 0), 1.2f, 22);
  if (b.act_t % 40 == 1) ev_sound(g, SND_WORM_RUMBLE, b.pos);
  return dist2d(to, b.pos) <= near;
}

// Has the mound been stuck for a second while it wanted to move (walls all around the way)?
bool stuck_under(Game& g) {
  Boss& b = g.boss;
  if (++b.check_t < 30) return false;
  b.check_t = 0;
  const bool still = dist2d(b.pos, b.check) < 0.3f;
  b.check = b.pos;
  b.side_t = still ? b.side_t + 1 : 0;
  return b.side_t >= 2;
}

// --- actions --------------------------------------------------------------------------------------------

void act_begin(Game& g, int act) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.hitmask = 0;
  b.check = b.pos;
  b.check_t = b.side_t = 0;
  b.repath = 0;
  if (act == WA_VOLLEY || act == WA_SLAM) {
    b.last[1] = b.last[0];
    b.last[0] = act;
    g.boss_seq++;
  }
}

void out_next(Game& g);

// A den trembles and smokes, with the red ring of where it comes out.
void rise_begin(Game& g) {
  Boss& b = g.boss;
  b.under = true;
  b.amp = 0.0f;
  b.pos = den_pos(g, b.den);
  act_begin(g, WA_RISE);
  b.wind = wind_of(g, RISE_T);
  marker_new(g, MK_LOB, v3(b.pos.x, 0.0f, b.pos.z), worm_r() + RISE_RING, b.wind + 1);   // (+1: still there when it hits)
  ev_sound(g, SND_WORM_RUMBLE, b.pos);
}

// Out of the den: whoever is still at its rim, on the ground, is hurt a little and pushed away.
void come_out(Game& g) {
  Boss& b = g.boss;
  b.under = false;
  const float r = worm_r() + RISE_RING;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 0.8f || dist2d(p.pos, b.pos) > r + PL_R * 0.5f) continue;
    hurt_player(g, j, RISE_DMG * diff_dmg(g), b.pos, 9.0f);
  }
  dust_ring(g, b.pos, 12, worm_r(), 1.6f);
  burst(g, b.pos + v3(0, 0.8f, 0), 12, PC_BASALT, 4.5f);
  add_shake(g, 0.22f);
  ev_sound(g, SND_WORM_OUT, b.pos);
  b.sq_v += 2.5f;
  b.alt = ATTACKS[stage_of(g)];
  b.stuck_n = 0;
}

// One stone of the volley (the k-th): at the heroes in turn, the target first, where they are going.
void throw_stone(Game& g, int k) {
  Boss& b = g.boss;
  int who[MAX_PLAYERS], n = 0;
  if (has_target(g)) who[n++] = b.target;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (j != b.target && in_play(g, j)) who[n++] = j;
  if (n == 0) return;
  const Player& p = g.pl[who[k % n]];
  const Vec3 off = rng_vec(g, STONE_SPREAD, 0.0f, 0.0f, STONE_SPREAD);
  const Vec3 dest = p.pos + v3(p.vx * STONE_LEAD, 0.0f, p.vz * STONE_LEAD) + off;
  const Vec3 mouth = b.pos + dir_yaw(b.face) * MOUTH_Z + v3(0.0f, MOUTH_Y, 0.0f);
  lob(g, SK_STONE, -2, mouth, v3(dest.x, 0.0f, dest.z), STONE_T, STONE_DMG * diff_dmg(g), STONE_R, STONE_R);
  ev_sound(g, SND_SPIT, b.pos);
  b.sq_v -= 1.5f;
}

void volley_begin(Game& g) {
  Boss& b = g.boss;
  act_begin(g, WA_VOLLEY);
  b.wind = wind_of(g, VOLLEY_WIND);
  b.shots = VOLLEY_N[stage_of(g)];
  b.end_t = 0;
}

// Its stones still in the air.
int stones_flying(const Game& g) {
  int n = 0;
  for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == SK_STONE && g.sh[i].owner == -2;
  return n;
}

// The volley: the stones one after the other; it is over when the last one has landed (the next move,
// a slam or a hunt, never comes while stones are in the air).
void volley_update(Game& g) {
  Boss& b = g.boss;
  if (has_target(g)) face_toward(g, g.pl[b.target].pos, 4.0f);
  if (b.act_t < b.wind) return;
  const int gap = VOLLEY_GAP[stage_of(g)];
  if (b.shots > 0 && (b.act_t - b.wind) % gap == 0) {
    throw_stone(g, VOLLEY_N[stage_of(g)] - b.shots);
    b.shots--;
    b.end_t = b.act_t;
  }
  if (b.shots == 0 && b.act_t >= b.end_t + VOLLEY_REST && stones_flying(g) == 0) out_next(g);
}

// The slam's lane from the den towards hero j: free for its body (it passes over what a flyer passes
// over: dens, crevasses, low walls, blocks) and long enough to reach them.
bool slam_lane(Game& g, int j, float* yaw, float* len) {
  const Vec3 c = den_pos(g, g.boss.den), p = g.pl[j].pos;
  const float d = dist2d(p, c);
  if (!in_play(g, j) || d > SLAM_LEN + 0.5f || d < 0.5f) return false;
  *yaw = yaw_of(p.x - c.x, p.z - c.z);
  bool wall;
  *len = lane_free(g, c, *yaw, worm_r(), SLAM_LEN, true, &wall);
  return *len >= SLAM_MIN && *len >= d - 1.0f;
}

// The hero it can slam: the nearest to the den with a free lane (-1: none).
int slam_pick(Game& g, float* yaw, float* len) {
  int best = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    float y, l;
    if (!slam_lane(g, j, &y, &l)) continue;
    const float d = dist2d(g.pl[j].pos, den_pos(g, g.boss.den));
    if (d < bd) { bd = d; best = j; *yaw = y; *len = l; }
  }
  return best;
}

void slam_begin(Game& g, float yaw, float len) {
  Boss& b = g.boss;
  act_begin(g, WA_SLAM);
  b.wind = wind_of(g, SLAM_WIND);
  b.end_t = b.wind + SLAM_FALL;
  b.cd = SLAM_LIE[stage_of(g)];
  b.act_yaw = yaw;
  b.lane = len;
  b.run = 0.0f;
  const Vec3 c = den_pos(g, b.den);
  Marker* m = marker_new(g, MK_LANE, v3(c.x, 0.0f, c.z), SLAM_HW, b.end_t + 6);
  if (m) {
    m->yaw = yaw;
    m->len = len + worm_r();
    m->fire_at = b.end_t;
  }
  ev_sound(g, SND_WORM_ROAR, b.pos);
}

// It crashes down along the lane: whoever is in it on the ground is hurt and thrown aside, out of it.
void slam_hit(Game& g) {
  Boss& b = g.boss;
  const Vec3 c = den_pos(g, b.den), d = dir_yaw(b.act_yaw);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 1.0f) continue;
    const float vx = p.pos.x - c.x, vz = p.pos.z - c.z, along = vx * d.x + vz * d.z, lat = vx * d.z - vz * d.x;
    if (along < 0.0f || along > b.lane + worm_r() + PL_R || fabsf(lat) > SLAM_HW + PL_R) continue;
    const Vec3 n = lat >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    hurt_player(g, j, SLAM_DMG * diff_dmg(g), p.pos - n - d * 0.3f, 20.0f);
  }
  for (float s = den_rad(g, b.den) + 0.4f; s < b.lane + 0.6f; s += 1.1f) {
    const Vec3 at = c + d * s;
    puff(g, at + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(d.z * 2.2f, 1.0f, -d.x * 2.2f), 1.4f, 30);
    puff(g, at + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(-d.z * 2.2f, 1.0f, d.x * 2.2f), 1.4f, 30);
  }
  burst(g, c + d * b.lane + v3(0, 0.5f, 0), 14, PC_BASALT, 4.5f);
  add_shake(g, 0.45f);
  ev_sound(g, SND_WORM_SLAM, c + d * (b.lane * 0.5f));
  add_float_text(g, v3(c.x + d.x * b.lane, 3.0f, c.z + d.z * b.lane), 0xFFE14D, N_("STORDITO!"));
  b.sq_v -= 3.0f;
}

void slam_update(Game& g) {
  Boss& b = g.boss;
  const Vec3 c = den_pos(g, b.den), d = dir_yaw(b.act_yaw);
  if (b.act_t < b.end_t) {                          // it rears up, then falls
    b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(b.act_yaw - b.face), -6.0f * DT, 6.0f * DT));
    return;
  }
  if (b.act_t == b.end_t) {                         // the impact: its head on the ground at the end of the lane
    b.face = b.act_yaw;
    b.run = b.lane;
    b.pos = c + d * b.run;
    slam_hit(g);
    lane_marks_off(g);
    return;
  }
  if (b.act_t < b.end_t + b.cd) return;             // lying: the hits deal more (worm_hurt)
  b.run = fmaxf(0.0f, b.run - b.lane / (float)SLAM_BACK);   // it pulls back into the den
  b.pos = c + d * b.run;
  if (b.run <= 0.0f) {
    b.pos = c;
    out_next(g);
  }
}

// The next attack at this den: the slam if a hero is within its reach (in turn with the volley), the
// volley otherwise.
void attack_next(Game& g) {
  Boss& b = g.boss;
  b.alt--;
  float yaw = 0.0f, len = 0.0f;
  const int j = b.den >= 0 ? slam_pick(g, &yaw, &len) : -1;
  if (j >= 0 && b.last[0] != WA_SLAM) {
    b.target = j;
    b.target_t = 0;
    slam_begin(g, yaw, len);
  } else {
    volley_begin(g);
  }
}

void dive_begin(Game& g, int next) {
  Boss& b = g.boss;
  act_begin(g, WA_DIVE);
  b.wind = DIVE_T;
  b.queued = next;
  ev_sound(g, SND_WORM_DIVE, b.pos);
  b.sq_v -= 1.5f;
}

// The hunt: under the ground after hero `who`.
void chase_begin(Game& g, int who) {
  Boss& b = g.boss;
  act_begin(g, WA_CHASE);
  b.target = b.idle_t = who;
  b.target_t = 0;
}

void back_begin(Game& g) {
  Boss& b = g.boss;
  b.den = den_next(g, b.den);
  act_begin(g, WA_BACK);
}

// Under the hunted hero: the circle where it erupts (it fits there, out of the obstacles).
void erupt_begin(Game& g) {
  Boss& b = g.boss;
  b.aim = v3(b.pos.x, 0.0f, b.pos.z);
  level_push_out(&g.L, &b.aim.x, &b.aim.z, 0.0f, worm_r(), PL_STEP, BODY_WALK | BODY_PIT);
  act_begin(g, WA_ERUPT);
  b.wind = ERUPT_WARN;
  marker_new(g, MK_LOB, b.aim, ERUPT_R, ERUPT_WARN + 1);
  ev_sound(g, SND_WORM_RUMBLE, b.aim);
}

// It springs out: whoever is on the ground in the circle is hurt and thrown up and away.
void erupt(Game& g) {
  Boss& b = g.boss;
  b.under = false;
  b.pos = b.aim;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || p.pos.y > 0.8f || dist2d(p.pos, b.pos) > ERUPT_R + PL_R * 0.5f) continue;
    const float dx = p.pos.x - b.pos.x, dz = p.pos.z - b.pos.z, dl = sqrtf(dx * dx + dz * dz);
    const Vec3 away = dl > 1e-3f ? v3(dx / dl, 0.0f, dz / dl) : dir_yaw(b.face);
    if (hurt_player(g, j, ERUPT_DMG * diff_dmg(g), b.pos - away, 6.0f)) player_launch(g, j, ERUPT_UP, away.x * 3.0f, away.z * 3.0f);
  }
  dust_ring(g, b.pos, 14, worm_r(), 1.8f);
  burst(g, b.pos + v3(0, 1.0f, 0), 16, PC_BASALT, 5.0f);
  add_shake(g, 0.35f);
  ev_sound(g, SND_WORM_OUT, b.pos);
  b.sq_v += 3.0f;
}

// The fleas out of the dens far from the heroes first, without filling the arena.
void call_fleas(Game& g) {
  const Boss& b = g.boss;
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  const int want = FLEAS_BASE[stage_of(g)] + np;
  int order[LV_MAX_DENS], nd = 0;
  float far[LV_MAX_DENS];
  for (int d = 0; d < g.L.ndens && nd < LV_MAX_DENS; ++d) {
    float near = 1e30f;
    for (int j = 0; j < MAX_PLAYERS; ++j)
      if (in_play(g, j)) near = fminf(near, dist2d(g.pl[j].pos, g.L.dens[d].c));
    if (d == b.den && g.L.ndens > 1) near = -1.0f;            // its own den last
    int k = nd++;
    for (; k > 0 && far[k - 1] < near; --k) {                 // farthest first
      far[k] = far[k - 1];
      order[k] = order[k - 1];
    }
    far[k] = near;
    order[k] = d;
  }
  int room = MONSTER_CAP - count_monsters(g), n = 0;
  for (int k = 0; k < want && room > 0; ++k, --room) {
    Vec3 at = nd > 0 ? g.L.dens[order[k % nd]].c : b.pos;
    if (k >= nd && nd > 0) at = at + dir_yaw((float)k * 2.1f) * 0.5f;
    n += monster_spawn(g, MO_PULCE, true, &at) ? 1 : 0;
  }
  ev_sound(g, SND_FLEA_HOP, b.pos);
  plat_log("il verme chiama le pulci dalle tane: %d (fotogramma %u)", n, g.tick);
}

// At 2/3 and at 1/3 of its health: it roars (the hits take a quarter) and calls the fleas.
void roar_begin(Game& g, int stage) {
  Boss& b = g.boss;
  b.stage = stage;
  act_begin(g, WA_ROAR);
  b.wind = b.roar = ROAR_T;
  if (at_den(g) && b.alt < 1) b.alt = 1;            // at a den: at least one attack of the new phase after it
  add_shake(g, 0.35f);
  for (int k = 0; k < 20; ++k) {
    const Vec3 at = b.pos + rng_vec(g, 1.5f, 2.5f, 2.0f, 1.5f);
    const Vec3 vel = rng_vec(g, 3.0f, 0.5f, 1.0f, 3.0f);
    puff(g, at, PK_PUFF, PC_REGOLITH, vel, 1.3f, 60);
  }
  show_msg(g, stage == 1 ? tr("SI ARRABBIA!") : tr("È FURIOSO!"), tr("il verme va più veloce"), 0xFF8A5C, 2, 120);
  ev_sound(g, SND_WORM_ROAR, b.pos);
  b.sq_v += 2.0f;
  plat_log("boss: fase %d (fotogramma %u)", stage + 1, g.tick);
}

// A move out of the ground is over. First, if it has just lost a third of its health, the card
// choice (as with the gladiator: the game stops at the end of this step, then it comes here again)
// and the roar; then the next attack at this den, or the dive (to hunt, or to go back to a den).
void out_next(Game& g) {
  Boss& b = g.boss;
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;
      return;
    }
    roar_begin(g, stage);
    return;
  }
  b.roar = 0;
  if (b.alt > 0 && at_den(g)) {
    attack_next(g);
    return;
  }
  b.alt = 0;
  if (at_den(g)) {                                  // from a den: the hunts of this phase
    b.stuck_n = HUNTS[stage_of(g)];
    b.idle_t = -1;
  }
  dive_begin(g, b.stuck_n > 0 ? WA_CHASE : WA_BACK);
}

void update_amp(Game& g) {
  Boss& b = g.boss;
  if (b.under) b.amp = 0.0f;
  else if (b.act == WA_DIVE) b.amp = fmaxf(0.0f, 1.0f - (float)b.act_t / (float)(b.wind > 0 ? b.wind : 1));
  else b.amp = fminf(1.0f, b.amp + 1.0f / (float)EMERGE_T);
}

void act_update(Game& g) {
  Boss& b = g.boss;
  b.act_t++;
  const int st = stage_of(g);
  switch (b.act) {
    case WA_RISE:
      if (b.act_t % 4 == 0) {                       // dark smoke out of the trembling den, dust on its rim
        const float a = (float)b.act_t * 1.7f, r = den_rad(g, b.den);
        puff(g, b.pos + v3(d_cos(a) * r * 0.4f, 0.2f, d_sin(a) * r * 0.4f), PK_PUFF, PC_BASALT, v3(0.0f, 1.9f, 0.0f), 1.3f, 40);
        if (b.act_t % 8 == 0) puff(g, b.pos + v3(d_sin(a) * (r + 0.3f), 0.1f, d_cos(a) * (r + 0.3f)), PK_PUFF, PC_REGOLITH, v3(0, 1.0f, 0), 1.0f, 26);
      }
      if (b.act_t == b.wind) come_out(g);
      if (b.act_t >= b.wind) out_next(g);
      break;
    case WA_VOLLEY:
      volley_update(g);
      break;
    case WA_SLAM:
      slam_update(g);
      break;
    case WA_DIVE:
      if (b.act_t == b.wind / 2) dust_ring(g, b.pos, 10, worm_r(), 1.4f);
      if (b.act_t < b.wind) break;
      b.under = true;
      b.amp = 0.0f;
      b.check = b.pos;
      if (b.queued == WA_CHASE) {
        const int who = hunt_pick(g, b.idle_t);
        if (who >= 0) {
          chase_begin(g, who);
          break;
        }
      }
      back_begin(g);
      break;
    case WA_CHASE: {
      if (!has_target(g)) {
        const int who = hunt_pick(g, -1);
        if (who < 0) {
          back_begin(g);
          break;
        }
        b.target = who;
      }
      const Vec3 tp = g.pl[b.target].pos;
      const bool there = burrow(g, tp, UNDER_SPEED[st] * diff_speed(g), 0.5f);
      const bool stuck = stuck_under(g);
      if ((there && b.act_t >= CHASE_MIN) || b.act_t >= CHASE_MAX || stuck) erupt_begin(g);
      break;
    }
    case WA_ERUPT: {
      if (b.act_t < b.wind) {                       // the ground swells inside the circle
        burrow(g, b.aim, UNDER_SPEED[st] * 2.0f, 0.05f);
        if (b.act_t % 4 == 0) {
          const float a = (float)b.act_t * 2.3f;
          puff(g, b.aim + v3(d_cos(a) * 1.2f, 0.1f, d_sin(a) * 1.2f), PK_PUFF, PC_REGOLITH, v3(0, 1.5f, 0), 1.2f, 20);
        }
        break;
      }
      if (b.act_t == b.wind) {
        erupt(g);
        if (b.stuck_n > 0) b.stuck_n--;
      }
      if (has_target(g)) face_toward(g, g.pl[b.target].pos, 3.0f);
      if (b.act_t >= b.wind + (b.stuck_n > 0 ? OUT_SHORT : OUT_T)) out_next(g);   // (one more hunt: out only a moment)
      break;
    }
    case WA_BACK: {
      const Vec3 to = den_pos(g, b.den);
      const bool there = burrow(g, to, UNDER_SPEED[st] * BACK_K * diff_speed(g), den_rad(g, b.den) + MOUND_R + 0.3f);
      const bool stuck = stuck_under(g);
      if (there || b.act_t >= BACK_MAX || stuck) rise_begin(g);
      break;
    }
    case WA_ROAR:
      if (b.roar > 0) b.roar--;
      if (b.act_t == ROAR_CALL) call_fleas(g);
      if (b.act_t >= b.wind) out_next(g);
      break;
    default:
      dive_begin(g, WA_BACK);
      break;
  }
}

}  // namespace

float worm_hurt(const Game& g, float dmg) {
  const Boss& b = g.boss;
  if (b.under) return 0.0f;                         // (shots and bombs do not even reach it)
  if (b.act == WA_ROAR) return dmg * ROAR_HURT_K;
  if (b.act == WA_SLAM && b.act_t >= b.end_t && b.act_t < b.end_t + b.cd) return dmg * SLAM_HURT_K;   // lying after the slam
  return dmg;
}

bool worm_on_lane(const Game& g) { return false; }   // the slam hits the whole lane at once: it never runs along it

bool worm_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= WA_COUNT) return false;
  if (!has_target(g)) {
    b.target_t = 100000;
    pick_target_of(g);
  }
  b.roar = 0;
  switch (act) {
    case WA_RISE:
    case WA_BACK:
      if (b.den < 0 || b.den >= g.L.ndens) b.den = den_next(g, -1);
      b.under = true;
      b.amp = 0.0f;
      if (act == WA_RISE) rise_begin(g);
      else act_begin(g, WA_BACK);
      return true;
    case WA_VOLLEY:
    case WA_SLAM:
    case WA_ROAR: {
      if (b.den < 0 || b.den >= g.L.ndens) b.den = den_next(g, -1);
      b.pos = den_pos(g, b.den);
      b.under = false;
      b.amp = 1.0f;
      b.alt = 0;
      if (act == WA_VOLLEY) {
        volley_begin(g);
        return true;
      }
      if (act == WA_ROAR) {
        roar_begin(g, b.stage);
        return true;
      }
      float yaw = 0.0f, len = 0.0f;
      if (!has_target(g) || !slam_lane(g, b.target, &yaw, &len)) return false;
      slam_begin(g, yaw, len);
      return true;
    }
    case WA_DIVE:
      b.under = false;
      b.amp = 1.0f;
      b.stuck_n = HUNTS[stage_of(g)];
      b.idle_t = -1;
      dive_begin(g, WA_CHASE);
      return true;
    case WA_CHASE:
      if (!has_target(g)) return false;
      b.under = true;
      b.amp = 0.0f;
      b.stuck_n = HUNTS[stage_of(g)];
      b.idle_t = -1;
      chase_begin(g, b.target);
      return true;
    default:                                        // WA_ERUPT: under the target at once
      if (!has_target(g)) return false;
      b.under = true;
      b.amp = 0.0f;
      b.stuck_n = 1;
      b.pos = v3(g.pl[b.target].pos.x, 0.0f, g.pl[b.target].pos.z);
      erupt_begin(g);
      return true;
  }
}

void worm_start(Game& g) {
  Boss& b = g.boss;
  grid_build(g, MOUND_R, FIT_EDGE);
  int first = -1;
  float bd = 1e30f;
  for (int d = 0; d < g.L.ndens; ++d) {             // the den nearest to the cell B
    const float dd = dist2d(g.L.dens[d].c, g.L.boss_pos);
    if (dd < bd) { bd = dd; first = d; }
  }
  b.den = first;
  b.pos = den_pos(g, b.den);
  b.under = true;
  b.target = -1;
  b.act = b.queued = WA_NONE;
  b.last[0] = b.last[1] = WA_NONE;
  b.cd = START_WAIT;
  b.idle_t = -1;
  b.check = b.pos;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
}

void worm_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // the drawing: it falls and sinks after the defeat
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= 0.993f;   // about a third less every second
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.under = false;
    b.roar = 0;
    boss_sweep_away(g, PC_BASALT);
    ev_sound(g, SND_WORM_ROAR, b.pos);
    for (int k = 0; k < 30; ++k) {
      const Vec3 at = b.pos + rng_vec(g, 1.4f, 0.5f, 3.0f, 1.4f);
      const Vec3 vel = rng_vec(g, 4.0f, 1.0f, 3.0f, 4.0f);
      const int life = 70 + (int)(rng_next(g) % 40u);
      puff(g, at, PK_PUFF, (k & 1) ? PC_REGOLITH : PC_BASALT, vel, 1.6f, life);
    }
    burst(g, b.pos + v3(0, 2.0f, 0), 30, PC_BASALT, 6.0f);
    add_shake(g, 0.6f);
    show_msg(g, tr("VERME SCONFITTO!"), tr("la Luna è di nuovo tranquilla"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: verme dei crateri (fotogramma %u)", g.tick);
    return;
  }
  if (b.act == WA_NONE) {                           // at the start: under its den for a while
    pick_target_of(g);
    if (--b.cd <= 0) rise_begin(g);
    return;
  }
  if (b.act != WA_CHASE) pick_target_of(g);         // (hunting, the target is the hunted hero)
  act_update(g);
  update_amp(g);
}

}  // namespace luna

// Jupiter (0.11): its monsters (storm rams, lightning eels, wind jellyfish, cloud whales) and their mini-bosses (the thunder
// ram, the eel king, the storm whale). Their rows are in MONS (worlds/registry.cpp), the states they share with their drawings
// in worlds/giove.h; what they share with the monsters of the other planets is in monsters.cpp (namespace mon,
// monsters_int.h: the charge along a lane is mon::charge_*, swimming in the void of the clouds mon::swim and mon::swim_land),
// the gusts that carry the jellyfish in storm.cpp (gust_carries, through mon::move), where whoever the storm whale throws up
// lands in worlds/venere_lancio.cpp (venere::toss_safe, as the dragon of Venus). The design is in docs/PIANO.md (Giove), the work
// of this file in docs/pianeti/giove.md (slice G1).
//
// Every blow of theirs is marked on the ground before it comes, hits only as far as it was marked, and each one asks something
// different of the heroes. One blow at a time on the same hero: none is aimed at a hero standing where another one is marked
// (a lane, a sector, a circle), nor marked over one (several rams, eels or whales never make a grid with no way out). A blow that
// a jump does not avoid (the breath of the whales), or not in time (a charge begun beside its hero), is not marked over a hero
// who could not walk out of it, also against a gust (walks_out: on a bridge over the void, in a corner). Whoever has been thrown up
// (the storm whale coming up under them) or flies an updraft has no control until they land: no blow is aimed at them, and until
// they have been back on the ground for a moment (thrown(), a third of a second) no lane, sector, wave or touch finds them, so
// that the next blow is always one they can see coming. No push of theirs carries a hero into the void
// (the styles of Jupiter guard it: push_falls in player.cpp; their bodies: task_nudge_player); the wind of a gust does, and
// that is announced.
//  - storm ram (the charger): it trots with purpose after its target, its head low. 4 to 9 m from it, seen straight, it paws
//    the ground: the lane of its charge marked 0.8 s, 8 m long as far as its body passes (the first wall, the edge of the void:
//    it never charges into the void, its lane stops on the edge), then it charges along it at 9 m/s: whoever it meets with the
//    feet on the ground takes its damage and is thrown aside 1.5 m, out of the lane on the side they were on. Step out of the
//    lane, or jump over it. Against a wall or on the edge of the void it stands stunned 1 s (the little stars: lure it there).
//    Too near for a charge (and after its touch, which hurts a little), it backs off to take its run-up; waiting for its next one
//    it stands within reach of it, facing its target.
//  - lightning eel (the shooter): it swims in the clouds round the islands (Monster::under: nothing reaches it, as the
//    salamander under the lava) to the edge of an island near its target, rises onto it and stays out 2.5 s: the lane of its
//    bolt marked 0.8 s (9 m long, as far as the first wall), its stripes lighting up, then the bolt along it: step out of the
//    lane, or jump it. Then back into the clouds. Out of clouds that do not come within reach of its target (a pocket of void
//    far from the heroes), it comes out anyway and goes after them on foot (bolts from the ground as well) for a while, then
//    into clouds that do come near them: never still for ever.
//  - wind jellyfish (the swarm): they float slowly towards the nearest hero, swaying round them as they come near; the gusts
//    carry them (never out over the void: gust_carries); they sting whoever they touch, one at a time on a hero (JELLY_LOCK),
//    and float back a little. Struck down they leave nothing that hurts (a bomb or Nembo's rain that strikes ten of them down
//    hurts nobody).
//  - cloud whale (the big one): huge and slow, it floats 1.3 m over the islands and the void (within reach of the heroes'
//    straight shots), round walls and rocks with its width (float_way: never wedged; born where its body does not fit, it moves to
//    where it does), north of its target when it can (on the side away from the camera: it does not hide the heroes nor the marks).
//    3 to 7.5 m from its target, seen straight, it swells, the fan of its blow marked in front of it 1 s (8 m), then whoever is
//    in it takes its damage and is pushed back 2 m (never into the void; a wall between stops the blow). Whoever touches it
//    takes half its damage.
// The mini-bosses are their giant, crowned versions with one move more; they call their reinforcements as those of Mercury do,
// and each one reaches a hero in a nook it cannot enter with a move of its own: the stomp, the lightning, the dive.
//  - thunder ram: two charges one after the other, each along its lane marked (0.8 s); at the end of the second the stomp: it
//    rears up with the circle of 2.5 m round itself marked 0.8 s, then comes down with the shock wave out to the edge of the
//    circle (step out, or jump the wave). A hero in a nook too narrow for it, or beside it with no room for a lane (a wall, the
//    void behind them), gets the stomp alone. After its touch it steps back: nobody is pinned in a corner. Two rams at half health.
//  - eel king: it swims in the clouds and comes out at the edges of the islands in turn, never twice at the same one (5 m
//    apart), for 7 s; out, the lightning that jumps: the lane to the nearest hero within 10 m and from there to the next within
//    7 m, marked together 0.9 s (never through a wall), then the bolts along them (king_fire: whoever left them is not hit).
//    Four jellyfish round it at 2/3 and at 1/3 of its health.
//  - storm whale: the wide blow (6 m, marked 1 s); it sinks into the clouds where it floats and comes up under a hero, the
//    circle of 2 m marked there 1 s (0.3 m off its middle, on the side of the hero away from the open ground: whoever stands
//    still steps out of it the shorter way): whoever is still in it is hit and thrown up, always onto safe ground
//    (venere::toss_safe: never into the void, onto a mark, against a wall; the real flight). Four jellyfish at 2/3 and 1/3.
//
// Phases that a drawing follows keep their length in Monster::windup and count down in Monster::state_t (giove.h). Other
// fields the monsters of Jupiter use:
//  - rams: el_yaw, el_len, el_run, hitmask the lane of the charge (charge_begin); strafe_t, walking, the frames it has backed
//    off for its run-up; the thunder ram's el_swarm the charges begun of its two, strafe_t (walking) the frames near its target
//    without being able to touch it (stuck: a nook), cdx, cdz the way of its step back after a touch (RAM_BACK);
//  - eels: (cdx, cdz) under the clouds the edge they swim to (the cell of the void), on foot the clouds they head for (strafe_t
//    1: they do; 2: out of the clouds to shoot, for EEL_OUT_T); el_t under the clouds the frames waiting at the edge (negative,
//    counting up: just in, EEL_UNDER_MIN), out to shoot the frames out; el_yaw, el_len the lane of the bolt; el_cd, on foot,
//    the frames before they may dive again; way the next cell of their swim (mon::swim); the eel king's el_t the frames under
//    the clouds or out of them, (el_run, el_len) the edge where it came up last (0, 0: none yet), chain[], nchain its lightning;
//  - jellyfish: strafe the way they sway round their target; hitmask the hero of their last sting;
//  - whales: el_yaw the fan of the blow; way, direct the point they float to round an obstacle (float_steer); the storm whale's
//    el_swarm its moves made (the blow and the dive in turn), el_t the frames since its last move began; in its dive way the
//    middle of the circle where it comes up, (cdx, cdz) where it went under.
#include "game/sim/worlds/giove.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace giove {

using namespace mon;

namespace {

// --- what the monsters of Jupiter share ---------------------------------------------------------------------

// A blow along the ground (a charge, a bolt, a stomp, the whale coming up) finds whoever has their feet at most this high
// above where it is: jumping, it passes below.
const float GROUND_TOP = 0.4f;
// The jellyfish of the eel king and of the storm whale: only with fewer monsters than this (and theirs) around.
const int EL_SWARM_CAP = 8;

bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }
// Not yet able to get out of the way: thrown up, in the air without control (Player::tramp_t > 0) or back on the ground for less
// than 20 frames (tramp_t < 0, counting up to 0); or put down by an updraft less than LANDED frames ago (Player::draft_cd counts
// down from DRAFT_CD since then): a blow marked at someone else while they flew may be where they land.
const int LANDED = 20;
bool thrown(const Player& p) { return p.tramp_t != 0 || (p.draft_last != 0 && p.draft_cd > DRAFT_CD - LANDED); }
// A hero a blow can be aimed at: in play, not thrown up, not flying an updraft (nothing reaches them there).
bool aimable(const Game& g, int j) { return in_play(g, j) && !thrown(g.pl[j]) && g.pl[j].draft == 0; }
float yaw_to(const Monster& m, Vec3 p) { return yaw_of(p.x - m.pos.x, p.z - m.pos.z); }
// The heroes a blow run by the common machinery (a charge, a shock wave) must not find: who has just been put down (thrown) or
// is flying an updraft (they may land in it), as the bits of a hitmask.
uint8_t spared(const Game& g) {
  uint8_t bits = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && (thrown(g.pl[j]) || g.pl[j].draft != 0)) bits |= (uint8_t)(1u << j);
  return bits;
}

// A phase of `t` frames that the drawing follows (Monster::windup, counting down in Monster::state_t).
void phase(Monster& m, int state, int t) {
  m.state = state;
  m.windup = m.state_t = t > 0 ? t : 1;
}

// Is p (a hero's feet) in the lane from `from` towards yaw, len long and 2 * half wide (their body touching it)?
bool in_lane(Vec3 from, float yaw, float len, float half, Vec3 p) {
  const Vec3 d = dir_yaw(yaw);
  const float vx = p.x - from.x, vz = p.z - from.z;
  const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= len + PL_R && fabsf(across) <= half + PL_R;
}

// Is p in the sector from `from` towards yaw, r long and `half` radians on each side (their body touching it)?
bool in_sector(Vec3 from, float yaw, float r, float half, Vec3 p) {
  const float dx = p.x - from.x, dz = p.z - from.z, d = sqrtf(dx * dx + dz * dz);
  if (d > r + PL_R) return false;
  return d < 0.5f || fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) <= half + PL_R / d;
}

// Is p (a hero's feet) where a blow is marked on the ground already, their body touching it: a lane (MK_LANE: a charge, a
// bolt, a stretch of the lightning), a sector still filling (MK_SWEEP: a blow), a circle (MK_LOB: a stomp, where a whale comes
// up)? Then no other blow is aimed at them, nor marked over them.
bool marked_at(const Game& g, Vec3 p) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& mk = g.mk[i];
    if (!mk.alive) continue;
    if (mk.kind == MK_LANE && in_lane(mk.pos, mk.yaw, mk.len, mk.r, p)) return true;
    if (mk.kind == MK_SWEEP && mk.t <= mk.fire_at && in_sector(mk.pos, mk.yaw, mk.r, marker_sweep_half(mk), p)) return true;
    if (mk.kind == MK_LOB && dist2d(mk.pos, p) <= mk.r + PL_R) return true;
  }
  return false;
}

// May a lane (or a sector: half_a > 0, its half span in radians) be marked from `from` towards yaw? Not over a hero who is
// where another blow is marked already: two at once on the same hero could leave them no way out.
bool clear_of_blows(const Game& g, Vec3 from, float yaw, float len, float half, float half_a = 0.0f) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j)) continue;
    const Vec3 p = g.pl[j].pos;
    const bool in = half_a > 0.0f ? in_sector(from, yaw, len, half_a, p) : in_lane(from, yaw, len, half, p);
    if (in && marked_at(g, p)) return false;
  }
  return true;
}

// Can hero j walk out of a blow about to be marked for `wind` frames: a lane from `from` towards yaw, len long and 2 * half wide,
// or (half_a > 0) a sector len long with half_a radians on each side? 16 ways of the stick, REACT frames after the mark, at
// their own speed, carried by the gust that blows or is announced: straight on until a wall or the void stops them, or the body of
// whoever strikes (a charge: `body`, how far from its middle it hits). Where a jump does not take one out of the blow (the
// breath of the whales), or not in time (a charge begun beside its hero), nothing is marked over a hero with no way out of it: in
// the middle of a bridge over the void, in a corner. Out of it by OUT_BY at least: nobody has to stop on a hand's breadth between
// the blow and the void.
const int REACT = 20;
const float OUT_BY = 0.25f;
bool walks_out(const Game& g, int j, Vec3 from, float yaw, float len, float half, float half_a, int wind, float body = 0.0f) {
  const Player& p = g.pl[j];
  const float run = pl_speed(p), t = (float)(wind - REACT) * DT, d0 = dist2d(p.pos, from);
  float gx = 0.0f, gz = 0.0f;
  if (g.gust != GUST_NONE && !pl_gustproof(p) && !gust_lee_at(g, p.pos.x, p.pos.z)) {
    const Vec3 d = gust_dir(g);
    gx = d.x * GUST_PUSH_K * run;
    gz = d.z * GUST_PUSH_K * run;
  }
  for (int a = 0; a < 16; ++a) {
    const Vec3 u = dir_yaw((float)a * (D_PI / 8.0f));
    const float dx = (u.x * run + gx) * t, dz = (u.z * run + gz) * t, l = sqrtf(dx * dx + dz * dz);
    if (body > 0.0f && d0 < body + PL_R && dx * (p.pos.x - from.x) + dz * (p.pos.z - from.z) < 0.0f) continue;   // (not through its body)
    for (float s = 0.25f; s <= l; s += 0.25f) {
      const Vec3 q = v3(p.pos.x + dx / l * s, p.pos.y, p.pos.z + dz / l * s);
      if (!level_body_ok(&g.L, q.x, q.z, q.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) break;
      if (body > 0.0f && dist2d(q, from) < fminf(d0, body + PL_R)) break;
      bool in = half_a > 0.0f ? in_sector(from, yaw, len + OUT_BY, half_a + OUT_BY / fmaxf(dist2d(q, from), 0.5f), q)
                              : in_lane(from, yaw, len + OUT_BY, half + OUT_BY, q);
      in |= body > 0.0f && dist2d(q, from) <= body + PL_R + OUT_BY;      // (beside or behind it: it still hits them as it starts)
      if (!in) return true;
    }
  }
  return false;
}

// The lane marked on the ground from `from` towards yaw: it fills in `wind` frames and stays `stay` more.
Marker* lane_mark(Game& g, Vec3 from, float yaw, float len, float half, int wind, int stay) {
  Marker* mk = marker_new(g, MK_LANE, v3(from.x, 0.0f, from.z), half, wind + stay);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = wind;
  }
  return mk;
}

// A sector marked on the ground from `from` towards yaw, r long, `half` radians on each side (one of the spans the view
// draws: SWEEP_SPANS), filling in `wind` frames and still there in the frame of the blow.
Marker* sector_mark(Game& g, Vec3 from, float yaw, float r, float half, int wind) {
  Marker* mk = marker_new(g, MK_SWEEP, v3(from.x, 0.0f, from.z), r, wind + 6);
  if (mk) {
    mk->yaw = yaw;
    mk->len = half;
    mk->fire_at = wind;
  }
  return mk;
}

// A blow along a lane (a bolt): whoever has their feet on the ground in it (not who jumps over it, nor who was thrown up and
// could not get out of it) takes dmg, once, pushed along the lane by knock. How many it hit.
int lane_hit(Game& g, Vec3 from, float yaw, float len, float half, float dmg, float knock) {
  const Vec3 d = dir_yaw(yaw);
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > from.y + GROUND_TOP || !in_lane(from, yaw, len, half, p.pos)) continue;
    if (!hurt_player(g, j, dmg, p.pos - d, 0.0f)) continue;
    if (knock > 0.0f) push_player(g, j, d.x * knock, d.z * knock, 0);
    n++;
  }
  return n;
}

// A blow in a sector (the whales' breath): whoever has their feet below `top` in it (not who was thrown up, nor who is
// behind a wall: the blow comes from the whale's mouth, BLOW_EYE high) takes dmg, once, pushed away from its middle by knock
// (never into the void: push_falls). How many it hit.
const float BLOW_EYE = 1.0f;
int fan_blow(Game& g, Vec3 from, float yaw, float r, float half, float dmg, float knock, float top) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > top || !in_sector(from, yaw, r, half, p.pos)) continue;
    if (dist2d(p.pos, from) > 0.8f && level_blocked(&g.L, v3(from.x, BLOW_EYE, from.z), player_chest(p))) continue;
    if (hurt_player(g, j, dmg, from, knock)) n++;
  }
  return n;
}

// Puffs of cloud along a blow's fan, blown away from its middle.
void blow_puffs(Game& g, Vec3 from, float yaw, float r, float half) {
  for (int s = 0; s < 3; ++s)
    for (int k = 1; k <= 3; ++k) {
      const float a = yaw + half * 0.7f * (float)(s - 1);
      const Vec3 d = dir_yaw(a);
      puff(g, from + d * (r * (float)k / 3.5f) + v3(0, 0.7f, 0), PK_PUFF, PC_CLOUD, d * 4.0f + v3(0, 0.4f, 0), 0.9f + 0.1f * r, 20);
    }
}

// Its touch: whoever it touches (not who was thrown up) takes dmg, pushed away by knock; then cd frames of pause
// (Monster::cd, shared with its moves: they come first). Whom it touched (-1: nobody).
int touch(Game& g, Monster& m, float dmg, float knock, int cd) {
  if (m.cd > 0 || m.under) return -1;
  const float top = MONS[m.type].flying ? m.fly + 0.5f : 0.8f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > top || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f) continue;
    hurt_player(g, j, dmg, m.pos, knock);
    m.cd = cd;
    return j;
  }
  return -1;
}

// Does hero j see the point `from` straight, from their chest to EYE over it (the line the automatic players shoot along)?
bool sees(const Game& g, Vec3 from, float eye, int j) {
  return j >= 0 && !level_blocked(&g.L, v3(from.x, from.y + eye, from.z), player_chest(g.pl[j]));
}

// Reinforcements of a mini-boss at 2/3 and 1/3 of its health (`half`: only one call, at half of it), `n` of `type` each time
// (round it, `around`, or from the spawn points), while there are fewer than `cap` monsters around (0: no cap).
void elite_thirds(Game& g, Monster& m, int type, int n, bool half, bool around, int cap) {
  const int due = half ? (m.hp < m.hp_max * 0.5f ? 1 : 0) : (m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0));
  if (due <= (int)m.calls) return;
  if (cap <= 0 || count_monsters(g) < cap) elite_call(g, m, type, n * (due - (int)m.calls), around);
  m.calls = (uint8_t)due;
}

// Near its target for a while without being able to touch it (Monster::strafe_t counts the frames, walking): a hero in a
// nook too narrow for a mini-boss on foot. Checked twice a second, after a second and a half.
bool stuck(Monster& m, float d) {
  m.strafe_t = m.target >= 0 && d < 4.0f && d > monster_r(m) + PL_R + 0.12f ? m.strafe_t + 1 : 0;   // (0.12: the reach of its touch)
  return m.strafe_t >= 90 && m.strafe_t % 30 == 0;
}

// The point nearest to `at` (itself if it fits) where a body of radius r fits for `body` (BODY_FLY: a flyer) in the current
// zone, half a metre at a time out to 6 m (a storm whale born in a corner by a rock), 16 directions each time; `at` if there is
// none.
Vec3 fit_near(const Game& g, Vec3 at, float r, int body) {
  if (level_body_ok(&g.L, at.x, at.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, at.x, at.z) == g.zone) return at;
  for (float d = 0.5f; d <= 6.0f + 1e-3f; d += 0.5f)
    for (int a = 0; a < 16; ++a) {
      const float ang = D_TWO_PI * (float)a / 16.0f;
      const Vec3 c = v3(at.x + d_cos(ang) * d, 0.0f, at.z + d_sin(ang) * d);
      if (level_body_ok(&g.L, c.x, c.z, 0.0f, r, PL_STEP, body) && level_zone_at(&g.L, c.x, c.z) == g.zone) return c;
    }
  return at;
}

// --- swimming in the clouds (the eels, the eel king) ------------------------------------------------------------

uint8_t g_lake[LV_MAX_H][LV_MAX_W];       // (scratch of shore_pick: the cells of one lake of clouds; no state of the game)
int16_t g_queue[LV_MAX_W * LV_MAX_H][2];

// The edge of the clouds of the swimmer at `at` (its lake: the cells of the void one swims in that join it, as mon::swim_way
// goes) where it comes up best near `toward`: the cell of the lake (*water) beside an island where its body stands (swim_land:
// *land) nearest to `toward`; never within `apart` of `avoid` when there is another one (apart 0: anywhere). False: none.
bool shore_pick(const Game& g, Vec3 at, Vec3 toward, float r, Vec3 avoid, float apart, Vec3* water, Vec3* land) {
  int sx, sz;
  if (!level_cell(&g.L, at.x, at.z, &sx, &sz) || !swim_cell(g, sx, sz)) return false;
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) g_lake[cz][cx] = 0;
  static const int D8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
  int qn = 0, qh = 0;
  g_lake[sz][sx] = 1;
  g_queue[qn][0] = (int16_t)sx;
  g_queue[qn][1] = (int16_t)sz;
  qn++;
  float best = 1e30f;
  bool found = false;
  while (qh < qn) {
    const int x = g_queue[qh][0], z = g_queue[qh][1];
    qh++;
    const Vec3 c = cell_center(&g.L, x, z);
    Vec3 l;
    if (swim_land(g, c, toward, r, &l)) {
      const float score = dist2d(l, toward) + (apart > 0.0f && dist2d(l, avoid) < apart ? 1000.0f : 0.0f);
      if (score < best) {
        best = score;
        *water = c;
        *land = l;
        found = true;
      }
    }
    for (int k = 0; k < 8; ++k) {
      const int nx = x + D8[k][0], nz = z + D8[k][1];
      if (!swim_cell(g, nx, nz) || g_lake[nz][nx]) continue;
      if (k >= 4 && (!swim_cell(g, nx, z) || !swim_cell(g, x, nz))) continue;   // no corner of an island cut (as swim_way)
      g_lake[nz][nx] = 1;
      g_queue[qn][0] = (int16_t)nx;
      g_queue[qn][1] = (int16_t)nz;
      qn++;
    }
  }
  return found;
}

// Out of the clouds onto the island at `land` (swim_land: its body off the void), turned towards `toward`.
void surface(Game& g, Monster& m, Vec3 land, Vec3 toward) {
  for (int k = 0; k < 6; ++k) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 1.4f, 0.9f, 0.8f, 1.4f), 0.9f, 22);
  m.pos = v3(land.x, 0.0f, land.z);
  m.under = 0;
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.yaw = yaw_to(m, toward);
  m.reveal = 60;
  m.way = m.pos;
  m.repath = 0;
}

// Into the clouds, an eel swims EEL_UNDER_MIN frames at least before it comes up again (to the edge nearest its target, not back
// where it went in).
const int EEL_UNDER_MIN = 45;

// Into the clouds at the cell of the void `water` (its centre: a swimmer is always over the void).
void dive_into(Game& g, Monster& m, Vec3 water) {
  const float yaw = yaw_to(m, water);
  m.pos = v3(water.x, 0.0f, water.z);
  m.yaw = yaw;
  m.under = 1;
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.way = m.pos;
  m.repath = 0;
  m.cdx = water.x;
  m.cdz = water.z;
  m.el_t = -EEL_UNDER_MIN;
  phase(m, EEL_SWIM, EEL_DIVE_T);
  for (int k = 0; k < 6; ++k) puff(g, m.pos + v3(0, 0.1f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 1.0f, 0.6f, 0.6f, 1.0f), 0.8f, 20);
}

// Pushed out over the void by a blow (a walker thrown by a strong push falls: separate, monsters.cpp), an eel or the eel king
// simply goes under: the clouds are their home.
bool slipped_in(Game& g, Monster& m) {
  if (m.under || !level_pit_at(&g.L, m.pos.x, m.pos.z) || !lava_under(g, m.pos)) return false;
  m.under = 1;
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.way = m.pos;
  m.repath = 0;
  m.cdx = m.pos.x;
  m.cdz = m.pos.z;
  phase(m, EEL_SWIM, EEL_DIVE_T);
  m.el_act = EM_NONE;
  m.el_t = 0;
  m.nchain = 0;
  return true;
}

// --- storm ram and thunder ram ------------------------------------------------------------------------------

// The ram: by touching RAM_TOUCH_K of its damage, pushed RAM_KNOCK; after a charge RAM_REST_T still, then RAM_CD before the next;
// a charge finds whoever has the feet at most RAM_TOP high (jumping it passes below). Nearer than RAM_NEAR to its target, with
// its charge ready, it backs off at RAM_BACK_K of its speed for at most RAM_BACK_T frames, to take its run-up.
const float RAM_TOUCH_K = 0.4f, RAM_KNOCK = 4.0f, RAM_TOP = 0.6f, RAM_BACK_K = 0.7f;
const int RAM_REST_T = 30, RAM_CD = 150, RAM_BACK_T = 90;
// The push aside of a charge: the knock (m/s, as hurt_player's, fading by 0.82 a frame, at most 0.22 m a frame: player_update)
// that throws a hero standing still about RAM_SIDE metres.
const float SIDE_KNOCK = 16.5f;
// The thunder ram: its charges with THUNDER_K of its damage (two of them, then the wave: with the whole of it two heroes went
// down together), its stomp's wave with STOMP_K; THUNDER_CD between two moves, THUNDER_REST_T still after the stomp.
const float THUNDER_K = 0.65f, STOMP_K = 0.7f, THUNDER_TOUCH_K = 0.3f;
// How far out of its body a charge finds a hero (charge_run: their bodies within 0.15 m): its lane is marked as wide.
const float LANE_MORE = 0.15f;
// Waiting for its next charge (Monster::cd) it stands from RAM_HOLD metres of its target on, facing it.
const float RAM_HOLD = 6.0f;
const int THUNDER_CD = 200, THUNDER_REST_T = 40;
// Its touch every THUNDER_TOUCH_CD frames at most, and after it THUNDER_BACK_T frames stepping back (RAM_BACK), as the iron golem
// of Mercury: its body gives way to nobody, and a hero in a corner must never be pinned there by touch after touch.
const int THUNDER_TOUCH_CD = 90, THUNDER_BACK_T = 30;
// From this far on a hero can jump over it as it comes (its body is wide: nearer, the jump would have to be timed to a few frames).
const float THUNDER_JUMP = 8.0f;
// The wave of the stomp runs out to the edge of its circle less the band where a wave hits (WAVE_BAND, combat.cpp): whoever
// touches the circle is reached, nobody beyond it.
const float STOMP_WAVE_R = STOMP_R - 0.15f;

// Begins a charge at hero j if its lane reaches them (its body passes as far as them, or most of RAM_LANE) and covers nobody
// already under another blow, nor anybody who could not get out of it: nearer than `jump` (from there on they have the time to jump
// over it as it comes) with nowhere to step aside (walks_out: a bridge, a corner). Marked `wind` frames.
bool charge_at(Game& g, Monster& m, int j, int wind, float jump) {
  if (!aimable(g, j)) return false;
  const Vec3 t = g.pl[j].pos;
  const float yaw = yaw_to(m, t), d = dist2d(t, m.pos), r = monster_r(m);
  bool wall = false;
  const float len = charge_len(g, m, yaw, RAM_LANE, &wall);
  if (len < 2.0f || len < fminf(d - r - PL_R, RAM_LANE - 0.5f)) return false;
  if (marked_at(g, t) || !clear_of_blows(g, m.pos, yaw, len + r + LANE_MORE, r + LANE_MORE)) return false;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (in_play(g, i) && dist2d(g.pl[i].pos, m.pos) < jump && in_lane(m.pos, yaw, len + r + LANE_MORE, r + LANE_MORE, g.pl[i].pos) &&
        !walks_out(g, i, m.pos, yaw, len + r + LANE_MORE, r + LANE_MORE, 0.0f, wind, r + LANE_MORE))
      return false;
  m.yaw = yaw;
  charge_begin(g, m, yaw, len, RAM_SPEED, wind, wall);
  // Its mark as wide and as long as where the charge hits (charge_run: whoever comes within LANE_MORE of its body; the common
  // lane is marked 0.1 m out of it).
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& mk = g.mk[i];
    if (!mk.alive || mk.kind != MK_LANE || mk.t != 0 || mk.yaw != yaw || mk.pos.x != m.pos.x || mk.pos.z != m.pos.z) continue;
    mk.r = r + LANE_MORE;
    mk.len = len + r + LANE_MORE;
  }
  ev_sound(g, SND_RAM_PAW, m.pos);
  m.vx = m.vz = 0.0f;
  m.sq_v += 2.0f;
  return true;
}

// One step of a charge already begun (RAM_PAW: pawing while its lane fills; RAM_CHARGE: along it), with `dmg`: true while it
// lasts; then its result in *end (CHARGE_DONE, CHARGE_WALL).
bool charge_step(Game& g, Monster& m, float dmg, int* end) {
  if (m.state == RAM_PAW) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    face_yaw(m, m.el_yaw, 10.0f);
    if ((m.state_t % 12) == 6) puff(g, m.pos + dir_yaw(m.el_yaw) * (monster_r(m) * 0.6f), PK_PUFF, PC_CLOUD, v3(0, 0.6f, 0), 0.5f, 14);
    if (--m.state_t > 0) return true;
    m.yaw = m.el_yaw;
    phase(m, RAM_CHARGE, (int)(m.el_len / RAM_SPEED * 60.0f) + 30);
    ev_sound(g, SND_RAM_CHARGE, m.pos);
    return true;
  }
  if (m.state != RAM_CHARGE) return false;
  const uint8_t hit = m.hitmask, skip = (uint8_t)(spared(g) & ~hit);
  m.hitmask |= skip;                               // (not whoever has just been put down in its lane)
  const int r = charge_run(g, m, RAM_SPEED, dmg, RAM_TOP, SIDE_KNOCK);
  m.hitmask = (uint8_t)(m.hitmask & ~skip);
  if (r == CHARGE_RUN && --m.state_t > 0) {
    if ((m.state_t & 3) == 0) puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_CLOUD, dir_yaw(m.el_yaw) * -1.5f + v3(0, 0.5f, 0), 0.6f, 14);
    return true;
  }
  *end = r == CHARGE_RUN ? CHARGE_DONE : r;
  return false;
}

// The stomp of the thunder ram: reared up with the circle round its middle marked STOMP_T frames (still there in the frame of
// the wave), then down with the shock wave.
void stomp_begin(Game& g, Monster& m) {
  m.el_act = EM_STOMP;
  m.el_t = 0;
  phase(m, RAM_STOMP, STOMP_T);
  m.vx = m.vz = 0.0f;
  marker_new(g, MK_LOB, v3(m.pos.x, 0.0f, m.pos.z), STOMP_R, STOMP_T + 2);
  ev_sound(g, SND_RAM_PAW, m.pos);
  m.sq_v += 3.0f;
}

void stomp_fire(Game& g, Monster& m) {
  const Vec3 c = v3(m.pos.x, 0.0f, m.pos.z);
  Marker* w = wave_new(g, c, STOMP_WAVE_R, STOMP_WAVE_T, m.dmg * STOMP_K);
  if (w) w->hitmask |= spared(g);                  // (not whoever an updraft puts down in it)
  for (int s = 0; s < 10; ++s) {
    const float a = D_TWO_PI * (float)s / 10.0f;
    puff(g, c + v3(d_cos(a) * 1.0f, 0.2f, d_sin(a) * 1.0f), PK_PUFF, PC_CLOUD, v3(d_cos(a) * 3.5f, 0.5f, d_sin(a) * 3.5f), 1.0f, 22);
  }
  burst(g, c + v3(0, 0.3f, 0), 12, PC_LIGHTNING, 4.0f);
  add_shake(g, 0.35f);
  ev_sound(g, SND_THUNDER, m.pos);
  m.sq_v -= 4.0f;
}

// --- lightning eel and eel king --------------------------------------------------------------------------------

// The eel: it comes up only where its target is within EEL_REACH of the edge and sees it from there, EEL_CD frames after its
// last bolt; out of clouds that come no nearer (a pocket), or after EEL_WAIT_T frames at the edge without being able to aim (its
// target behind a wall), it comes up anyway and goes after its target on foot, EEL_CRAWL_T frames before it may dive again
// (into clouds within EEL_SEEK of it that come near its target: it slithers to their edge first; just born, at once). Under the
// clouds EEL_SWIM_K times its speed. Its bolt pushes EEL_KNOCK along the lane; on foot, after its bolt, EEL_REST_T still; its
// touch EEL_TOUCH_K of its damage. Every EEL_SHORE_EVERY frames it looks again for its edge (its target moves).
const float EEL_REACH = 8.0f, EEL_SEEK = 8.0f, EEL_KNOCK = 2.0f, EEL_TOUCH_K = 0.3f, EEL_SWIM_K = 1.2f;
const int EEL_CD = 120, EEL_CRAWL_T = 240, EEL_REST_T = 30, EEL_WAIT_T = 180;
const unsigned EEL_SHORE_EVERY = 15u;
// The eel king: under the clouds at least KING_UNDER_MIN frames (at most KING_UNDER_MAX: then up at the first edge it finds),
// KING_SWIM_K times its speed; KING_CD between two lightnings; with its target farther than KING_NEAR it walks after it.
const int KING_UNDER_MIN = 60, KING_UNDER_MAX = 600, KING_CD = 100;
const float KING_SWIM_K = 1.4f, KING_NEAR = 6.0f, KING_TOUCH_K = 0.4f;

// Is a bolt coming at hero j (a blow marked over them already, or another eel rising to aim at them)?
bool bolt_busy(const Game& g, const Monster& self, int j) {
  if (marked_at(g, g.pl[j].pos)) return true;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (o.alive && &o != &self && o.type == MO_ANGUILLA && !o.under && o.state == EEL_RISE && o.target == j) return true;
  }
  return false;
}

// The bolt at its target from where it stands: its lane as far as the walls let it, which must reach the hero (seen
// straight) and cover nobody under another blow already; marked EEL_AIM_T frames, with its sound (SND_EEL_RISE: the crackle
// of the charge, as long as the mark; SND_EEL_BOLT at the bolt).
bool aim_bolt(Game& g, Monster& m) {
  if (!aimable(g, m.target) || bolt_busy(g, m, m.target)) return false;
  const Vec3 t = g.pl[m.target].pos;
  const float d = dist2d(t, m.pos);
  if (d > EEL_BOLT_LEN - 0.5f) return false;
  const float yaw = yaw_to(m, t), len = beam_len(g, m.pos, yaw, EEL_BOLT_LEN, EEL_BOLT_Y);
  if (len < d - PL_R || !clear_of_blows(g, m.pos, yaw, len, EEL_BOLT_HALF)) return false;
  m.el_yaw = m.yaw = yaw;
  m.el_len = len;
  lane_mark(g, m.pos, yaw, len, EEL_BOLT_HALF, EEL_AIM_T, 6);
  phase(m, EEL_AIM, EEL_AIM_T);
  m.vx = m.vz = 0.0f;
  m.sq_v += 2.0f;
  ev_sound(g, SND_EEL_RISE, m.pos);
  return true;
}

// The bolt along its lane, marked already (Monster::el_yaw, el_len), as far as the walls let it now and no farther than it was
// marked; its flash from its head (SK_BOLT, drawn by the view).
void eel_fire(Game& g, Monster& m) {
  m.el_len = fminf(m.el_len, beam_len(g, m.pos, m.el_yaw, EEL_BOLT_LEN, EEL_BOLT_Y));
  lane_hit(g, m.pos, m.el_yaw, m.el_len, EEL_BOLT_HALF, m.dmg, EEL_KNOCK);
  const Vec3 d = dir_yaw(m.el_yaw);
  Shot* s = shot_new(g, SK_BOLT, -1, m.pos + d * (monster_r(m) * 0.8f) + v3(0, EEL_BOLT_Y, 0), v3(0, 0, 0));
  if (s) s->dest = m.pos + d * m.el_len + v3(0, EEL_BOLT_Y, 0);
  burst(g, m.pos + d * m.el_len + v3(0, EEL_BOLT_Y, 0), 4, PC_LIGHTNING, 2.5f);
  ev_sound(g, SND_EEL_BOLT, m.pos);
  m.sq_v -= 2.0f;
}

// The clouds nearest to an eel on foot, within EEL_SEEK, if it can slither straight to their edge (*edge: where its body stands
// beside them) and they come within EEL_REACH of its target (any, without one): the cell of the void (true).
bool clouds_near(Game& g, const Monster& m, Vec3* water, Vec3* edge) {
  Vec3 c, w, l;
  const float r = monster_r(m);
  if (!lava_nearest(g, m.pos, EEL_SEEK, &c, r) || !swim_land(g, c, m.pos, r, edge)) return false;
  if (dist2d(*edge, m.pos) > 0.2f && !walk_clear(g, m.pos, *edge, r * 0.9f, false)) return false;
  if (m.target >= 0) {
    const Vec3 to = g.pl[m.target].pos;
    if (!shore_pick(g, c, to, r, c, 0.0f, &w, &l) || dist2d(l, to) > EEL_REACH) return false;
  }
  *water = c;
  return true;
}

// The lightning of the eel king, as mon::chain_plan but never through a wall nor at a hero under another blow already: from
// where it stands to the nearest hero it sees within CHAIN_RANGE, then to the nearest other one seen from there within
// CHAIN_HOP; every stretch marked (MK_LANE 2 * CHAIN_HALF wide), all together, filling in CHAIN_T frames; the points in
// Monster::chain (king_fire fires them). How many heroes.
int king_chain(Game& g, Monster& m) {
  Vec3 pts[3];
  pts[0] = v3(m.pos.x, 0.0f, m.pos.z);
  uint8_t used = 0;
  int n = 0;
  for (int hop = 0; hop < 2; ++hop) {
    int best = -1;
    float bd = hop == 0 ? CHAIN_RANGE : CHAIN_HOP;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!aimable(g, j) || ((used >> j) & 1u) || marked_at(g, p.pos)) continue;
      const float d = dist2d(p.pos, pts[n]);
      if (d >= bd || level_blocked(&g.L, pts[n] + v3(0, EEL_BOLT_Y, 0), player_chest(p))) continue;
      if (d > 0.1f && !clear_of_blows(g, pts[n], yaw_of(p.pos.x - pts[n].x, p.pos.z - pts[n].z), d, CHAIN_HALF)) continue;
      bd = d;
      best = j;
    }
    if (best < 0) break;
    used |= (uint8_t)(1u << best);
    pts[++n] = v3(g.pl[best].pos.x, 0.0f, g.pl[best].pos.z);
  }
  m.nchain = 0;
  if (n == 0) return 0;
  m.chain[0] = pts[0];
  for (int s = 0; s < n; ++s) {
    const float len = dist2d(pts[s], pts[s + 1]);
    lane_mark(g, pts[s], len > 1e-3f ? yaw_of(pts[s + 1].x - pts[s].x, pts[s + 1].z - pts[s].z) : m.yaw, len, CHAIN_HALF, CHAIN_T, 8);
    m.chain[s + 1] = pts[s + 1];
  }
  m.nchain = (uint8_t)n;
  return n;
}

// The lightning along its lanes, marked already (Monster::chain): as mon::chain_fire, but not whoever has just been put down in
// one of them (thrown). Whoever is still on one takes dmg once, pushed along it by CHAIN_KNOCK; its flashes (SK_BOLT).
const float CHAIN_KNOCK = 2.0f;
void king_fire(Game& g, Monster& m) {
  uint8_t hit = spared(g);
  for (int s = 0; s < m.nchain; ++s) {
    const Vec3 a = m.chain[s], b = m.chain[s + 1];
    const float len = dist2d(a, b), yaw = len > 1e-3f ? yaw_of(b.x - a.x, b.z - a.z) : m.yaw;
    const Vec3 d = dir_yaw(yaw);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || ((hit >> j) & 1u) || p.pos.y > GROUND_TOP || !in_lane(a, yaw, len, CHAIN_HALF, p.pos)) continue;
      hit |= (uint8_t)(1u << j);
      if (hurt_player(g, j, m.dmg, p.pos - d, 0.0f)) push_player(g, j, d.x * CHAIN_KNOCK, d.z * CHAIN_KNOCK, 0);
    }
    Shot* sh = shot_new(g, SK_BOLT, -1, v3(a.x, EEL_BOLT_Y, a.z), v3(0.0f, 0.0f, 0.0f));
    if (sh) sh->dest = v3(b.x, EEL_BOLT_Y, b.z);
  }
  m.nchain = 0;
}

// --- wind jellyfish -----------------------------------------------------------------------------------------------

// The jellyfish: a sting every JELLY_CD frames at most, pushing JELLY_KNOCK; after it JELLY_BACK_T frames floating back from
// whoever it stung; within JELLY_RING of its target it sways round them at JELLY_SIDE_K of its speed (the swarm spreads
// round the hero instead of piling up on one side).
const int JELLY_CD = 50, JELLY_BACK_T = 24;
const float JELLY_KNOCK = 1.5f, JELLY_RING = 2.4f, JELLY_SIDE_K = 0.5f;

// Has another jellyfish stung hero j less than JELLY_LOCK frames ago (Monster::hitmask: whom it stung)?
bool stung_lately(const Game& g, const Monster& self, int j) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o != &self && o.alive && o.type == MO_MEDUSA && ((o.hitmask >> j) & 1u) && o.state == JELLY_STING &&
        o.windup - o.state_t < JELLY_LOCK)
      return true;
  }
  return false;
}

// --- cloud whale and storm whale -----------------------------------------------------------------------------------

// The whale: by touching WHALE_TOUCH_K of its damage; its rest after a blow; WHALE_CD between two; it floats to WHALE_KEEP from
// its target, north of it when it can. Its blow pushes back WHALE_BACK: the knock (as SIDE_KNOCK) that does it to a hero
// standing still; it finds whoever has the feet lower than WHALE_TOP (a jump does not take them out of the wind).
const float WHALE_TOUCH_K = 0.5f, WHALE_KEEP = 5.0f, WHALE_TOP = 1.5f;
const float BLOW_KNOCK = 26.0f;
const int WHALE_REST_T = 40, WHALE_CD = 200;
// The storm whale: its moves WHALE_ELITE_CD apart, the wide blow and the dive in turn (the dive also when its target is out of
// the reach of the blow, or WHALE_PATIENCE frames after its last move without being able to mark it); coming up it hits with
// SURFACE_K of its damage and throws up SURFACE_UP metres, 1.9 to 3.6 m away (2.6 if it can: out of its body), never faster than
// 4.5 m/s (venere::toss_safe).
const int WHALE_ELITE_CD = 150, WHALE_PATIENCE = 420;
const float SURFACE_K = 0.8f, SURFACE_UP = 1.6f, SINK_DEPTH = 0.6f;
const venere::TossReach SURFACE_TOSS = { 1.9f, 2.6f, 3.6f, 4.5f };

// Where a whale wants to float, to keep WHALE_KEEP from its target `to`: north of it (on the side away from the camera:
// whales big and high do not hide the heroes nor the marks), or north-east, north-west, east, west, the first one where its
// body fits in the zone; its target itself if none does.
Vec3 hover_goal(const Game& g, const Monster& m, Vec3 to) {
  static const float DIRS[5][2] = { { 0.0f, -1.0f }, { 0.7071f, -0.7071f }, { -0.7071f, -0.7071f }, { 1.0f, 0.0f }, { -1.0f, 0.0f } };
  const float r = monster_r(m), keep = m.elite ? WHALE_KEEP + 0.5f : WHALE_KEEP;
  // (the side it is on comes first between east and west, and between the two northern diagonals)
  const bool east = m.pos.x > to.x;
  for (int k = 0; k < 5; ++k) {
    int i = k;
    if (!east && (k == 1 || k == 3)) i = k + 1;
    else if (!east && (k == 2 || k == 4)) i = k - 1;
    const Vec3 p = v3(to.x + DIRS[i][0] * keep, 0.0f, to.z + DIRS[i][1] * keep);
    if (level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_FLY)) return p;
  }
  return to;
}

// The way of a whale (a flyer wider than a cell), on nodes half a metre apart in the current zone: those where its whole body fits
// (walls, rocks and the edge of the zone stop it, the void does not). The field of the common steer does not know its size:
// between a rock and a wall, where a walker passes, a whale would stay stuck.
const int FLY_W = 2 * LV_MAX_W + 1, FLY_H = 2 * LV_MAX_H + 1;
int8_t g_fly_from[FLY_H][FLY_W];          // (scratch of float_way: the way each node was reached, 0..7; FLY_START, FLY_NEW, FLY_WALL; no
int16_t g_fly_q[FLY_W * FLY_H][2];        //  state of the game) and its queue
enum { FLY_START = 8, FLY_NEW = -1, FLY_WALL = -2 };

bool float_fits(const Game& g, float x, float z, float r) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const float e = r - 0.02f;
  return x - e >= zd.wx0 && x + e <= zd.wx1 && z - e >= zd.wz0 && z + e <= zd.wz1 && level_body_ok(&g.L, x, z, 0.0f, e, PL_STEP, BODY_FLY);
}

// From a to b in a straight line without touching anything?
bool float_clear(const Game& g, Vec3 a, Vec3 b, float r) {
  const float dx = b.x - a.x, dz = b.z - a.z, l = sqrtf(dx * dx + dz * dz);
  for (float s = 0.25f; s < l; s += 0.25f)
    if (!float_fits(g, a.x + dx / l * s, a.z + dz / l * s, r)) return false;
  return float_fits(g, b.x, b.z, r);
}

// Where to go from `from` towards `to`: the farthest point within reach in a straight line on the shortest way to the node nearest
// to `to` among those its body can get to. False if it is there already (or no node is within its reach).
bool float_way(const Game& g, Vec3 from, Vec3 to, float r, Vec3* way) {
  static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
  const ZoneDef& zd = g.L.zones[g.zone];
  const int nx = 2 * (zd.x1 - zd.x0 + 1) + 1, nz = 2 * (zd.z1 - zd.z0 + 1) + 1;
  auto at = [&](int x, int z) { return v3(zd.wx0 + 0.5f * (float)x, 0.0f, zd.wz0 + 0.5f * (float)z); };
  for (int z = 0; z < nz; ++z)
    for (int x = 0; x < nx; ++x) g_fly_from[z][x] = FLY_NEW;
  // It starts from the nearest node it can get to in a straight line.
  const int hx = (int)floorf((from.x - zd.wx0) * 2.0f), hz = (int)floorf((from.z - zd.wz0) * 2.0f);
  int sx = -1, sz = -1, qh = 0, qn = 0;
  float bd = 1e30f;
  for (int z = hz - 1; z <= hz + 2; ++z)
    for (int x = hx - 1; x <= hx + 2; ++x) {
      if (x < 0 || z < 0 || x >= nx || z >= nz) continue;
      const float d = dist2d(at(x, z), from);
      if (d < bd && float_clear(g, from, at(x, z), r)) {
        bd = d;
        sx = x;
        sz = z;
      }
    }
  if (sx < 0) return false;
  g_fly_from[sz][sx] = FLY_START;
  g_fly_q[qn][0] = (int16_t)sx;
  g_fly_q[qn][1] = (int16_t)sz;
  qn++;
  int ex = sx, ez = sz;
  bd = dist2d(at(sx, sz), to);
  while (qh < qn && bd > 0.36f) {                  // (0.36: no node is nearer to a point than half their diagonal)
    const int x = g_fly_q[qh][0], z = g_fly_q[qh][1];
    qh++;
    for (int k = 0; k < 8; ++k) {
      const int ax = x + DX[k], az = z + DZ[k];
      if (ax < 0 || az < 0 || ax >= nx || az >= nz || g_fly_from[az][ax] != FLY_NEW) continue;
      const Vec3 p = at(ax, az);
      if (!float_fits(g, p.x, p.z, r)) {
        g_fly_from[az][ax] = FLY_WALL;
        continue;
      }
      g_fly_from[az][ax] = (int8_t)k;
      g_fly_q[qn][0] = (int16_t)ax;
      g_fly_q[qn][1] = (int16_t)az;
      qn++;
      const float d = dist2d(p, to);
      if (d < bd - 1e-3f) {
        bd = d;
        ex = ax;
        ez = az;
      }
    }
  }
  if (ex == sx && ez == sz) return false;
  // Back along the way: the first node (from the far end) that it sees straight.
  while (ex != sx || ez != sz) {
    if (float_clear(g, from, at(ex, ez), r)) break;
    const int k = g_fly_from[ez][ex];
    ex -= DX[k];
    ez -= DZ[k];
  }
  *way = at(ex, ez);
  return true;
}

// A whale's way towards `to` at spd: straight while its body passes, else along float_way (looked for again every few frames,
// Monster::way the point it heads for).
void float_steer(Game& g, Monster& m, Vec3 to, float spd, float* dvx, float* dvz) {
  const float r = monster_r(m);
  *dvx = *dvz = 0.0f;
  if (--m.repath <= 0 || (!m.direct && m.repath <= 8 && dist2d(m.pos, m.way) < 0.2f)) {
    m.repath = 16;
    m.direct = float_clear(g, m.pos, to, r);
    if (!m.direct && !float_way(g, m.pos, to, r, &m.way)) m.way = m.pos;     // (as near as it gets)
  }
  const Vec3 on = m.direct ? to : m.way;
  const float ex = on.x - m.pos.x, ez = on.z - m.pos.z, d = sqrtf(ex * ex + ez * ez);
  if (d < 0.02f) return;
  const float k = m.direct ? fminf(1.0f, d) : 1.0f;                           // (it slows down as it gets there)
  *dvx = ex / d * spd * k;
  *dvz = ez / d * spd * k;
}

// A whale wedged where its wide body does not fit (born at a spawn point m between a wall and a rock, where the walkers fit;
// called where it fits worst): out to the nearest place where it does (fit_near), or no step of it would ever be free.
void unwedge(Game& g, Monster& m) {
  if (m.under || level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m), PL_STEP, BODY_FLY)) return;
  const Vec3 p = fit_near(g, m.pos, monster_r(m), BODY_FLY);
  m.pos.x = p.x;
  m.pos.z = p.z;
}

// May a whale blow at its target at `to` now: within its band, seen straight from its mouth, the fan (marked `wind` frames) over
// nobody under another blow already nor without a way out of it?
bool blow_ready(const Game& g, const Monster& m, Vec3 to, float d, float near, float far, float r, float half, int wind) {
  if (m.target < 0 || !aimable(g, m.target) || d < near || d > far || marked_at(g, to)) return false;
  if (level_blocked(&g.L, v3(m.pos.x, BLOW_EYE, m.pos.z), player_chest(g.pl[m.target]))) return false;
  const float yaw = yaw_to(m, to);
  if (!clear_of_blows(g, m.pos, yaw, r, 0.0f, half)) return false;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && in_sector(m.pos, yaw, r, half, g.pl[j].pos) && !walks_out(g, j, m.pos, yaw, r, 0.0f, half, wind)) return false;
  return true;
}

// The middle of the circle where the storm whale comes up under hero j: WHALE_OFF metres off their middle, on the side away
// from the ground most open round them (whoever stands still steps out of it the shorter way, towards the open ground).
const float WHALE_OFF = 0.3f;
Vec3 surface_spot(Game& g, int j) {
  const Vec3 p = g.pl[j].pos;
  float best = -1.0f, ox = 0.0f, oz = 1.0f;
  for (int a = 0; a < 8; ++a) {
    const float yaw = (float)a * (D_PI / 4.0f);
    bool wall;
    const float run = lane_free(g, p, yaw, PL_R, 3.0f, false, &wall);   // (a walker's: the void ends it as a wall does)
    if (run > best) {
      best = run;
      ox = d_sin(yaw);
      oz = d_cos(yaw);
    }
  }
  return v3(p.x - ox * WHALE_OFF, 0.0f, p.z - oz * WHALE_OFF);
}

// The storm whale comes up on its circle (c): whoever has their feet on the ground in it (not who jumps, nor who was thrown up
// already) takes dmg and is thrown up SURFACE_UP metres onto safe ground away from its middle (venere::toss_safe: the real
// flight, never into the void, a wall, a mark). How many it hit.
int surface_blow(Game& g, Vec3 c, float dmg) {
  int n = 0;
  const venere::Shove none = { c, 0.0f, 0.0f, false };
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > c.y + GROUND_TOP || dist2d(p.pos, c) > SURFACE_R + PL_R * 0.5f) continue;
    if (!hurt_player(g, j, dmg, c, 0.0f)) continue;
    n++;
    if (g.pl[j].alive) venere::toss_safe(g, j, c, SURFACE_UP, SURFACE_TOSS, none);
  }
  return n;
}

}  // namespace

// --- monsters ---------------------------------------------------------------------------------------

void ram(Game& g, Monster& m, int k) {
  if (m.state != RAM_PAW && m.state != RAM_CHARGE) pick_target(g, m, k);
  int end = CHARGE_DONE;
  if (charge_step(g, m, m.dmg, &end)) return;
  if (m.state == RAM_CHARGE) {                     // the run is over: against a wall or on the edge, stunned
    if (end == CHARGE_WALL) {
      phase(m, RAM_DAZED, RAM_DAZED_T);
      burst(g, m.pos + v3(0, monster_h(m), 0), 6, PC_LIGHTNING, 2.0f);
      add_shake(g, 0.12f);
    } else {
      phase(m, RAM_REST, RAM_REST_T);
    }
    m.cd = (int)((float)RAM_CD / shoot_scale(g));
    return;
  }
  if (m.state == RAM_DAZED || m.state == RAM_REST) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  if (m.state != RAM_WALK) m.strafe_t = 0;
  m.state = RAM_WALK;                              // (and state 0: just out of the ground, stunned)
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), spd = m.speed * slow_of(m);
  const bool clear = m.target >= 0 && aimable(g, m.target) && d <= RAM_FAR && walk_clear(g, m.pos, to, monster_r(m) * 0.9f, false);
  // Its charge: 4 to 9 m from its target, seen straight (its body passes).
  if (clear && m.cd == 0 && d >= RAM_NEAR && charge_at(g, m, m.target, RAM_PAW_T, RAM_NEAR)) {
    phase(m, RAM_PAW, RAM_PAW_T);
    m.strafe_t = 0;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  // Too near for a charge: a few steps back, away from its target, to take its run-up (not into a wall or the void: the walkers'
  // body stops it; RAM_BACK_T frames at most, and again once it has had its distance).
  if (d >= RAM_NEAR + 0.5f) m.strafe_t = 0;
  if (m.target >= 0 && d < RAM_NEAR && d > 1e-3f && m.strafe_t < RAM_BACK_T && aimable(g, m.target)) {
    m.strafe_t++;
    dvx = (m.pos.x - to.x) / d * spd * RAM_BACK_K;
    dvz = (m.pos.z - to.z) / d * spd * RAM_BACK_K;
    move(g, m, dvx, dvz, 0.25f, false);
    face_to(m, to, 6.0f);
    return;
  }
  // Waiting for its next charge within reach of it, seen straight: it stands there, facing its target.
  if (clear && m.cd > 0 && d >= RAM_NEAR && d <= RAM_HOLD) {
    move(g, m, 0.0f, 0.0f, 0.25f, true);
    face_to(m, to, 6.0f);
    return;
  }
  if (d > monster_r(m) + PL_R) steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.25f, true);
  if (touch(g, m, m.dmg * RAM_TOUCH_K, RAM_KNOCK, 60) >= 0) m.strafe_t = 0;   // (and back again, for its run-up)
}

void eel(Game& g, Monster& m, int k) {
  if (m.state != EEL_AIM) pick_target(g, m, k);
  const float spd = m.speed * slow_of(m), r = monster_r(m);
  if (m.el_cd > 0) m.el_cd--;
  if (m.under) {
    // Under the clouds: to the edge of its lake nearest to its target (looked for again now and then: the hero moves).
    if (m.state != EEL_SWIM) phase(m, EEL_SWIM, 1);
    if (m.state_t > 0) m.state_t--;
    const Vec3 to = goal_of(g, m);
    Vec3 water = v3(m.cdx, 0.0f, m.cdz), land;
    if (((g.tick + (unsigned)k) % EEL_SHORE_EVERY) == 0u || !lava_under(g, water) || m.el_t == -EEL_UNDER_MIN) {
      if (!shore_pick(g, m.pos, to, r, to, 0.0f, &water, &land)) return;      // (a lake with no island beside: it waits)
      m.cdx = water.x;
      m.cdz = water.z;
    }
    if (m.el_t < 0) m.el_t++;                      // (just in: under a moment before it comes up again)
    swim(g, m, water, spd * EEL_SWIM_K);
    if (dist2d(m.pos, water) > 0.3f || !swim_land(g, water, to, r, &land)) {
      if (m.el_t > 0) m.el_t = 0;
      return;
    }
    if (m.el_t < 0) return;
    // At the edge. Up when its bolt is ready, its target within reach and seen from the edge, and no other blow coming at them.
    const bool reach = m.target >= 0 && dist2d(land, to) <= EEL_REACH;
    if (reach && m.cd == 0 && aimable(g, m.target) && sees(g, land, EEL_BOLT_Y, m.target) && !bolt_busy(g, m, m.target)) {
      surface(g, m, land, to);
      m.strafe_t = 2;                              // (out to shoot: EEL_OUT_T, then back in)
      m.el_t = 0;
      phase(m, EEL_RISE, EEL_RISE_T);
      return;
    }
    // Its clouds come no nearer to its target (a pocket of void far from the heroes), or it has waited at the edge long enough
    // (its target behind a wall, out of reach): up anyway, and after it on foot.
    if (m.target >= 0 && (!reach || ++m.el_t > EEL_WAIT_T)) {
      surface(g, m, land, to);
      m.el_cd = EEL_CRAWL_T;
      m.el_t = 0;
      phase(m, EEL_CRAWL, 1);
    }
    return;
  }
  const bool out = m.strafe_t == 2;               // out of the clouds to shoot, for EEL_OUT_T
  if (out) m.el_t++;
  switch (m.state) {
    case EEL_RISE:                                 // rising out of the clouds, then its bolt (if it can still aim it)
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if (slipped_in(g, m)) return;
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
      if (--m.state_t > 0) return;
      if (aim_bolt(g, m)) return;
      phase(m, EEL_BOLT, EEL_OUT_T - EEL_RISE_T);
      return;
    case EEL_AIM:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 10.0f);
      if (slipped_in(g, m)) return;
      if (--m.state_t > 0) return;
      m.yaw = m.el_yaw;
      eel_fire(g, m);
      phase(m, EEL_BOLT, out ? EEL_OUT_T - m.el_t : EEL_REST_T);
      m.cd = (int)((float)EEL_CD / shoot_scale(g));
      return;
    case EEL_BOLT: {                               // out a moment more (its bolt again, if it has not gone yet), then back in
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (slipped_in(g, m)) return;
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 4.0f);
      if (out && m.cd == 0 && m.el_t + EEL_AIM_T + 10 < EEL_OUT_T && aim_bolt(g, m)) return;
      if (--m.state_t > 0) return;
      Vec3 c;
      if (out && lava_nearest(g, m.pos, 1.0f + r + 0.4f, &c, r)) {   // back into the clouds it came out of
        dive_into(g, m, c);
        return;
      }
      break;
    }
    default:
      break;
  }
  // On an island (out of a pocket, just born, stunned): into clouds near it that come near its target, when its time on foot is
  // over (slithering to their edge first); otherwise after its target, and its bolt from the ground within reach.
  const bool born = m.state == 0;
  if (m.state != EEL_CRAWL) m.strafe_t = 0;
  m.state = EEL_CRAWL;
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.el_cd <= 0 && (born || ((g.tick + (unsigned)k) % 20u) == 0u)) {
    Vec3 c, edge;
    m.strafe_t = clouds_near(g, m, &c, &edge) ? 1 : 0;
    if (m.strafe_t) {
      m.cdx = c.x;
      m.cdz = c.z;
      m.way = edge;
    }
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.strafe_t == 1 && m.el_cd <= 0) {           // to the edge of those clouds, and in
    const Vec3 c = v3(m.cdx, 0.0f, m.cdz);
    if (dist2d(c, m.pos) < 1.0f + r + 0.2f || dist2d(m.way, m.pos) < 0.15f) {
      dive_into(g, m, c);
      return;
    }
    const float ex = m.way.x - m.pos.x, ez = m.way.z - m.pos.z, el = sqrtf(ex * ex + ez * ez);
    dvx = ex / el * spd;
    dvz = ez / el * spd;
  } else {
    if (m.target >= 0 && m.cd == 0 && d <= EEL_REACH && aim_bolt(g, m)) return;
    if (d > 4.0f || !sees(g, m.pos, EEL_BOLT_Y, m.target)) steer(g, m, to, spd, &dvx, &dvz);   // (near: still, but not behind a rock)
  }
  move(g, m, dvx, dvz, 0.2f, true);
  if (slipped_in(g, m)) return;
  touch(g, m, m.dmg * EEL_TOUCH_K, 3.0f, 60);
}

void jelly(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  const float bob = 0.12f * d_sin((float)(g.tick + (unsigned)k * 13u) * 0.07f);
  m.fly += (JELLY_HOVER + bob - m.fly) * 0.1f;
  const float spd = m.speed * slow_of(m);
  if (m.state == JELLY_STING) {                    // floating back from whoever it stung, then on again
    int j = -1;
    for (int i = 0; i < MAX_PLAYERS && j < 0; ++i)
      if ((m.hitmask >> i) & 1u) j = i;
    if (m.windup - m.state_t < 10 && in_play(g, j)) {
      const float l = dist2d(m.pos, g.pl[j].pos);
      if (l > 1e-3f) move(g, m, (m.pos.x - g.pl[j].pos.x) / l * spd, (m.pos.z - g.pl[j].pos.z) / l * spd, 0.3f, false);
    } else {
      move(g, m, 0.0f, 0.0f, 0.2f, false);
    }
    if (--m.state_t > 0) return;
  }
  m.state = JELLY_FLOAT;                           // (and state 0: just out, stunned)
  m.windup = m.state_t = 0;
  float dvx = 0.0f, dvz = 0.0f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.target >= 0) {
    steer(g, m, to, spd, &dvx, &dvz);
    if (d < JELLY_RING && d > 0.3f) {              // near: swaying round the hero as it closes in
      const float s = m.strafe >= 0.0f ? 1.0f : -1.0f;
      dvx += -(to.z - m.pos.z) / d * s * spd * JELLY_SIDE_K;
      dvz += (to.x - m.pos.x) / d * s * spd * JELLY_SIDE_K;
    }
  }
  move(g, m, dvx, dvz, 0.12f, true);
  if (m.cd > 0 || m.target < 0) return;
  // The sting: whoever it touches (not who was thrown up, nor who another one has just stung), then back a little.
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || thrown(p) || p.pos.y > m.fly + 0.5f || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f) continue;
    if (stung_lately(g, m, j)) continue;
    if (hurt_player(g, j, m.dmg, m.pos, JELLY_KNOCK)) ev_sound(g, SND_JELLY_STING, m.pos);
    burst(g, v3(m.pos.x, m.fly - 0.2f, m.pos.z), 3, PC_LIGHTNING, 1.5f);
    m.hitmask = (uint8_t)(1u << j);
    m.target = (int8_t)j;
    m.cd = JELLY_CD;
    m.sq_v += 3.0f;
    m.strafe = -m.strafe;                          // (round the other way next time)
    phase(m, JELLY_STING, JELLY_BACK_T);
    return;
  }
}

void whale(Game& g, Monster& m, int k) {
  if (m.state != WHALE_BLOW) pick_target(g, m, k);
  unwedge(g, m);
  const float swell = m.state == WHALE_BLOW ? 0.15f : 0.0f;
  m.fly += (WHALE_HOVER + swell + 0.08f * d_sin((float)(g.tick + (unsigned)k * 29u) * 0.035f) - m.fly) * 0.08f;
  if (m.state == WHALE_BLOW) {                     // swelling with its fan marked, then the blow
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    face_yaw(m, m.el_yaw, 4.0f);
    if (--m.state_t > 0) return;
    m.yaw = m.el_yaw;
    fan_blow(g, m.pos, m.el_yaw, WHALE_BLOW_R, WHALE_BLOW_HALF, m.dmg, BLOW_KNOCK, WHALE_TOP);
    blow_puffs(g, m.pos, m.el_yaw, WHALE_BLOW_R, WHALE_BLOW_HALF);
    ev_sound(g, SND_WHALE_BLOW, m.pos);
    m.sq_v -= 2.5f;
    phase(m, WHALE_REST, WHALE_REST_T);
    m.cd = (int)((float)WHALE_CD / shoot_scale(g));
    return;
  }
  if (m.state == WHALE_REST) {
    move(g, m, 0.0f, 0.0f, 0.2f, false);
    if (--m.state_t > 0) return;
  }
  if (m.state != WHALE_FLOAT) m.repath = 0;        // (its way from where it is now)
  m.state = WHALE_FLOAT;                           // (and state 0: just out, stunned)
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.cd == 0 && blow_ready(g, m, to, d, WHALE_NEAR, WHALE_FAR, WHALE_BLOW_R, WHALE_BLOW_HALF, WHALE_BLOW_T)) {
    m.el_yaw = yaw_to(m, to);
    sector_mark(g, m.pos, m.el_yaw, WHALE_BLOW_R, WHALE_BLOW_HALF, WHALE_BLOW_T);
    phase(m, WHALE_BLOW, WHALE_BLOW_T);
    m.vx = m.vz = 0.0f;
    m.sq_v += 2.0f;
    return;
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0) float_steer(g, m, hover_goal(g, m, to), m.speed * slow_of(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.08f, false);
  if (m.target >= 0) face_to(m, to, 1.5f);
  touch(g, m, m.dmg * WHALE_TOUCH_K, 4.0f, 60);
}

// --- mini-bosses ------------------------------------------------------------------------------------

void thunder_ram(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_ARIETE, 2, true, false, 0);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  if (m.el_act == EM_TWO_CHARGES) {
    int end = CHARGE_DONE;
    if (charge_step(g, m, m.dmg * THUNDER_K, &end)) return;
    elite_part(g, m);                              // (it may be somewhere else of its grid now)
    for (int i = 0; i < MAX_MARKERS; ++i)          // (its lane is over: gone, not over whoever the next one aims at)
      if (g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].yaw == m.el_yaw) g.mk[i].alive = false;
    // The second charge, at its target where it is now; at the end of it (or if it cannot), the stomp.
    if (m.el_swarm < 2 && m.target >= 0 && charge_at(g, m, m.target, THUNDER_WIND, THUNDER_JUMP)) {
      m.el_swarm = 2;
      phase(m, RAM_PAW, THUNDER_WIND);
      return;
    }
    stomp_begin(g, m);
    return;
  }
  if (m.el_act == EM_STOMP) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if (m.state == RAM_STOMP) {
      if (--m.state_t > 0) return;
      stomp_fire(g, m);
      phase(m, RAM_REST, THUNDER_REST_T);
      return;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)THUNDER_CD / shoot_scale(g));
    m.cd = 20;
  }
  if (m.state == RAM_BACK) {                       // stepping back from whoever it touched
    const float k = m.speed * elite_slow(m);
    move(g, m, m.cdx * k, m.cdz * k, 0.25f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
    if (--m.state_t > 0) return;
  }
  m.state = RAM_WALK;                              // (and state 0: just arrived, forced)
  m.windup = m.state_t = 0;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos), r = monster_r(m);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R) elite_steer(g, m, to, m.speed * elite_slow(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  const bool nook = stuck(m, d);
  if (m.el_cd <= 0 && aimable(g, m.target)) {
    // Its two charges, at a target within reach seen straight (from close too: its lane runs through the hero beside it, who
    // steps out of it while it fills).
    if (d <= RAM_FAR + 2.0f && walk_clear(g, m.pos, to, r * 0.9f, false) && charge_at(g, m, m.target, THUNDER_WIND, THUNDER_JUMP)) {
      m.el_act = EM_TWO_CHARGES;
      m.el_t = 0;
      m.el_swarm = 1;
      phase(m, RAM_PAW, THUNDER_WIND);
      return;
    }
    // A hero in a nook it cannot enter, or beside it with no room for a lane through them (a wall, the void just behind them),
    // within the reach of its stomp: the stomp alone.
    if ((nook ? d <= STOMP_R + PL_R - 0.2f : d <= r + PL_R + 0.5f) && !marked_at(g, to)) {
      stomp_begin(g, m);
      m.strafe_t = 0;
      return;
    }
  }
  const int j = touch(g, m, m.dmg * THUNDER_TOUCH_K, 6.0f, THUNDER_TOUCH_CD);
  if (j >= 0) {
    const float dx = m.pos.x - g.pl[j].pos.x, dz = m.pos.z - g.pl[j].pos.z, l = sqrtf(dx * dx + dz * dz);
    m.cdx = l > 1e-3f ? dx / l : -d_sin(m.yaw);
    m.cdz = l > 1e-3f ? dz / l : -d_cos(m.yaw);
    phase(m, RAM_BACK, THUNDER_BACK_T);
  }
}

void eel_king(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  elite_thirds(g, m, MO_MEDUSA, 4, false, true, EL_SWARM_CAP + 4);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const float spd = m.speed * elite_slow(m), r = monster_r(m);
  const Vec3 to = goal_of(g, m);
  if (m.under) {
    // Under the clouds: to an edge near its target, never the one where it came up last (el_run, el_len); up after a moment.
    if (m.state != EEL_SWIM) phase(m, EEL_SWIM, 1);
    if (m.state_t > 0) m.state_t--;
    const Vec3 last = v3(m.el_run, 0.0f, m.el_len);
    const float apart = m.el_run != 0.0f || m.el_len != 0.0f ? KING_APART : 0.0f;
    Vec3 water = v3(m.cdx, 0.0f, m.cdz), land;
    if (((g.tick + (unsigned)k) % EEL_SHORE_EVERY) == 0u || !lava_under(g, water)) {
      if (!shore_pick(g, m.pos, to, r, last, apart, &water, &land)) return;
      m.cdx = water.x;
      m.cdz = water.z;
    }
    swim(g, m, water, spd * KING_SWIM_K);
    const bool there = dist2d(m.pos, water) < 0.3f;
    if ((!there && m.el_t < KING_UNDER_MAX) || m.el_t < KING_UNDER_MIN) return;
    if (!there) water = m.pos;                     // (under for long: up wherever it is beside an island, else on to its edge)
    if (!swim_land(g, water, to, r, &land)) return;
    surface(g, m, land, to);
    m.el_run = land.x;
    m.el_len = land.z;
    m.el_t = 0;
    m.el_act = EM_NONE;
    phase(m, EEL_RISE, EEL_RISE_T);
    elite_part(g, m);                              // (where it came up: its part of the grid)
    return;
  }
  if (slipped_in(g, m)) return;
  if (m.state == EEL_RISE) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    face_to(m, to, 6.0f);
    if (--m.state_t > 0) return;
    m.state = EEL_CRAWL;
  }
  if (m.el_act == EM_CHAIN) {                      // its lanes filling, then the lightning along them
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if (--m.state_t > 0) return;
    king_fire(g, m);
    ev_sound(g, SND_EEL_BOLT, m.pos);
    add_shake(g, 0.15f);
    m.sq_v -= 3.0f;
    m.el_act = EM_NONE;
    phase(m, EEL_BOLT, 24);
    m.cd = (int)((float)KING_CD / shoot_scale(g));
    return;
  }
  if (m.state == EEL_BOLT) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  m.state = EEL_CRAWL;                             // (and state 0: just arrived, forced)
  m.windup = m.state_t = 0;
  float dvx = 0.0f, dvz = 0.0f;
  // Out for KING_OUT_T: then back into the clouds, the nearest it can slither into.
  if (m.el_t > KING_OUT_T) {
    Vec3 c;
    if (lava_nearest(g, m.pos, 1.0f + r + 0.4f, &c, r)) {
      dive_into(g, m, c);
      m.el_t = 0;
      return;
    }
    if (lava_nearest(g, m.pos, 60.0f, &c, r)) {
      elite_steer(g, m, c, spd, &dvx, &dvz);
      move(g, m, dvx, dvz, 0.2f, true);
      return;
    }
  }
  // The lightning that jumps, at the heroes it sees within its reach (a hero in a nook too).
  const float d = dist2d(to, m.pos);
  if (m.cd == 0 && m.target >= 0 && d <= CHAIN_RANGE && king_chain(g, m) > 0) {
    m.el_act = EM_CHAIN;
    m.el_t = m.el_t < KING_OUT_T - CHAIN_T ? m.el_t : KING_OUT_T - CHAIN_T;   // (it fires before it dives)
    phase(m, EEL_AIM, CHAIN_T);
    m.vx = m.vz = 0.0f;
    m.sq_v += 2.0f;
    ev_sound(g, SND_EEL_RISE, m.pos);
    return;
  }
  // (Near it stands still, unless it does not see its target: behind a rock.)
  if (d > KING_NEAR || !sees(g, m.pos, EEL_BOLT_Y, m.target)) elite_steer(g, m, to, spd, &dvx, &dvz);
  move(g, m, dvx, dvz, 0.2f, true);
  if (m.target >= 0) face_to(m, to, 4.0f);
  touch(g, m, m.dmg * KING_TOUCH_K, 5.0f, 60);
}

void storm_whale(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) pick_target(g, m, k);    // (it flies: every hero is within its reach)
  unwedge(g, m);
  elite_thirds(g, m, MO_MEDUSA, 4, false, true, EL_SWARM_CAP + 4);
  if (m.el_cd > 0) m.el_cd--;
  m.el_t++;
  const float hover = WHALE_HOVER + ELITE_FLY, r = monster_r(m);
  if (m.el_act == EM_WIDE_BLOW) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    m.fly += (hover + 0.2f - m.fly) * 0.08f;
    face_yaw(m, m.el_yaw, 4.0f);
    if (m.state == WHALE_BLOW) {
      if (--m.state_t > 0) return;
      m.yaw = m.el_yaw;
      fan_blow(g, m.pos, m.el_yaw, WIDE_BLOW_R, WIDE_BLOW_HALF, m.dmg, BLOW_KNOCK, WHALE_TOP);
      blow_puffs(g, m.pos, m.el_yaw, WIDE_BLOW_R, WIDE_BLOW_HALF);
      ev_sound(g, SND_WHALE_BLOW, m.pos);
      add_shake(g, 0.12f);
      m.sq_v -= 3.0f;
      phase(m, WHALE_REST, WHALE_REST_T);
      return;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.el_cd = (int)((float)WHALE_ELITE_CD / shoot_scale(g));
  }
  if (m.el_act == EM_SURFACE) {
    brace(m);
    if (m.state == WHALE_SINK) {                   // sinking into the clouds where it floats
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      m.fly = hover - (hover + SINK_DEPTH) * (1.0f - (float)m.state_t / (float)m.windup);
      if ((m.state_t % 6) == 0) puff(g, m.pos + v3(0, 0.2f, 0), PK_PUFF, PC_CLOUD, rng_vec(g, 1.5f, 0.6f, 0.6f, 1.5f), 1.2f, 22);
      if (--m.state_t > 0) return;
      // Under: the circle where it comes up marked under its target (where they are now), and there in SURFACE_T frames.
      if (!aimable(g, m.target)) {
        phase(m, WHALE_RISE, WHALE_RISE_T);
        return;
      }
      const Vec3 c = surface_spot(g, m.target);
      marker_new(g, MK_LOB, c, SURFACE_R, SURFACE_T + 2);   // (still on the ground in the frame it comes up)
      m.cdx = m.pos.x;
      m.cdz = m.pos.z;
      m.way = c;
      m.under = 1;
      m.fly = -SINK_DEPTH;
      phase(m, WHALE_DIVE, SURFACE_T);
      return;
    }
    if (m.state == WHALE_DIVE) {                   // under the clouds, its wake running towards the circle
      const float f = 1.0f - (float)(m.state_t - 1) / (float)m.windup;
      const Vec3 was = m.pos;
      m.pos.x = m.cdx + (m.way.x - m.cdx) * f;
      m.pos.z = m.cdz + (m.way.z - m.cdz) * f;
      m.vx = (m.pos.x - was.x) / DT;
      m.vz = (m.pos.z - was.z) / DT;
      if (m.state_t > 1) face_yaw(m, yaw_of(m.way.x - m.cdx, m.way.z - m.cdz), 6.0f);
      if (--m.state_t > 0) return;
      // Up on its circle: whoever is still in it is thrown up onto safe ground; its body where it fits by it.
      const Vec3 c = v3(m.way.x, 0.0f, m.way.z);
      surface_blow(g, c, m.dmg * SURFACE_K);
      const Vec3 p = fit_near(g, c, r, BODY_FLY);
      m.pos = v3(p.x, 0.0f, p.z);
      m.under = 0;
      m.vx = m.vz = m.kx = m.kz = 0.0f;
      for (int s = 0; s < 12; ++s) {
        const float a = D_TWO_PI * (float)s / 12.0f;
        puff(g, c + v3(d_cos(a) * SURFACE_R * 0.7f, 0.3f, d_sin(a) * SURFACE_R * 0.7f), PK_PUFF, PC_CLOUD,
             v3(d_cos(a) * 2.5f, 2.0f, d_sin(a) * 2.5f), 1.3f, 26);
      }
      burst(g, c + v3(0, 0.5f, 0), 8, PC_LIGHTNING, 3.0f);
      add_shake(g, 0.3f);
      ev_sound(g, SND_WHALE_DIVE, m.pos);          // (the sound of its dive also coming up: the clouds burst open)
      m.cd = 60;                                   // (its touch waits: whoever it threw lands and steps away)
      phase(m, WHALE_RISE, WHALE_RISE_T);
      return;
    }
    if (m.state == WHALE_RISE) {                   // rising up to where it floats
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      m.under = 0;
      m.fly += (hover - m.fly) * 0.15f;
      if (--m.state_t > 0) return;
    }
    m.el_act = EM_NONE;
    m.under = 0;
    m.el_cd = (int)((float)WHALE_ELITE_CD / shoot_scale(g));
  }
  if (m.state != WHALE_FLOAT) m.repath = 0;        // (its way from where it is now)
  m.state = WHALE_FLOAT;                           // (and state 0: just arrived, forced)
  m.windup = m.state_t = 0;
  m.under = 0;
  m.fly += (hover + 0.08f * d_sin((float)(g.tick + (unsigned)k * 29u) * 0.035f) - m.fly) * 0.08f;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  if (m.el_cd <= 0 && aimable(g, m.target)) {
    // The wide blow and the dive in turn (Monster::el_swarm: the moves made); the dive also when the blow cannot reach, or for a
    // while it cannot be marked (a wall in between, a hero with no way out of the fan).
    const bool blow_turn = (m.el_swarm & 1) == 0;
    if (blow_turn && blow_ready(g, m, to, d, 1.5f, WIDE_BLOW_R - 0.5f, WIDE_BLOW_R, WIDE_BLOW_HALF, WIDE_BLOW_T)) {
      m.el_act = EM_WIDE_BLOW;
      m.el_t = 0;
      m.el_swarm++;
      m.el_yaw = yaw_to(m, to);
      sector_mark(g, m.pos, m.el_yaw, WIDE_BLOW_R, WIDE_BLOW_HALF, WIDE_BLOW_T);
      phase(m, WHALE_BLOW, WIDE_BLOW_T);
      m.vx = m.vz = 0.0f;
      m.sq_v += 2.0f;
      return;
    }
    if (!blow_turn || d > WIDE_BLOW_R + 2.0f || m.el_t > WHALE_PATIENCE) {
      if (!marked_at(g, g.pl[m.target].pos)) {
        m.el_act = EM_SURFACE;
        m.el_t = 0;
        m.el_swarm++;
        phase(m, WHALE_SINK, WHALE_SINK_T);
        m.vx = m.vz = 0.0f;
        ev_sound(g, SND_WHALE_DIVE, m.pos);
        return;
      }
    }
  }
  float dvx = 0.0f, dvz = 0.0f;
  if (m.target >= 0) float_steer(g, m, hover_goal(g, m, to), m.speed * elite_slow(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.08f, false);
  if (m.target >= 0) face_to(m, to, 1.5f);
  touch(g, m, m.dmg * WHALE_TOUCH_K, 5.0f, 60);
}

}  // namespace giove

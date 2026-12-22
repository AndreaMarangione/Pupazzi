// Jupiter's boss (0.11): the Great Red Spot, in its arena La Grande Macchia Rossa (a ring of islands round the eye of the
// hurricane, over the red void that turns). Its row is in BOSSES (worlds/registry.cpp: the void all round B within
// BossDef::ring, level_parse checks it), its actions (MA_*), the times it shares with its drawing and the fields of Boss it
// uses in worlds/giove.h, its look in view/worlds/giove_macchia.cpp, its tests in tests/test_giove_boss.cpp.
//
// A living hurricane, red and orange, with the calm eye in the middle. It never leaves the void in the middle of its arena:
//  - it turns on itself and drifts slowly round the middle of the void, along the ring (as far as its body stays over the
//    void: never over the ground where the heroes stand); its vortex pulls the heroes towards it, gently (SPOT_PULL_V,
//    SPOT_PULL_V_LAST in the last phase: against it one walks out), never into the void (pull_player stops short of the
//    edge, and in the lee of a gust it does not pull: the lee shelters from all the wind);
//  - the hits pass only while its eye is open (Boss::shut, damage_boss: shut, they are lost in the wind with their grey
//    numbers), and in the open eye they do EYE_WEAK times their damage: every 8-10 s it opens for 4 s, with SND_SPOT_EYE (the
//    drawing: the lid of cloud that trembles before it opens, the eye that looks at its target); in the last phase more rarely,
//    but longer;
//  - its moves, one after the other with a pause between them (MA_SPIN), each one marked on the ground before it strikes and
//    striking only where it was marked:
//      the arms of storm (MA_ARMS): two sectors (three in the last phase) round it, marked ARM_WIND frames, then they sweep:
//      whoever is in one with the feet low (on a platform or a crate too) is hit and pushed along the turn (never into the
//      void: the push goes along the ring, turned outwards as much as it takes); then a sector further round, marked again, ARM_STEPS times. Whoever
//      steps out of the sector, against the turn or outwards beyond ARM_R, is not hit;
//      the lightning (MA_BOLTS): a circle under every hero (BOLT_R, marked BOLT_WIND frames; AIM_OFF off its middle, on
//      the side opposite to the shortest way out: stepping out away from its middle leads into the open), then the bolt from
//      the sky on it; more volleys in the later phases, each under where they are then;
//      the debris (MA_DEBRIS): blocks of ice lobbed one after the other on circles under the heroes in turn (SK_ICE), only
//      along an arc that comes down in its circle (never bursting on a rock on its way), the block a little smaller than
//      its circle (it lands within a frame of where it was aimed: it hits only inside its mark);
//  - at 2/3 and at 1/3 of its health, as soon as the move in progress is over: the card choice (as with the other bosses),
//    then it swells (MA_SWELL: "LA MACCHIA ROSSA SI GONFIA!") and calls a gust in the arena for SWELL_GUST frames
//    (gust_call: called while one is announced or blowing, that one lasts longer; never lost): one shelters behind the
//    rocks of the islands. Until that gust is over it begins no move; then it is faster (it turns faster, rests less, its
//    marks fill a little faster, more volleys and more blocks);
//  - in the last phase its arms are three and its eye opens more rarely but longer.
// It never begins a move while a hero is up in the air (thrown, or carried by an updraft: who lands must have the whole
// mark of the next move to get out of it; a step of the arms marked while one flies an updraft waits for the flight too), nor
// while its gust is called, announced or blowing; its arms and its lightning do not strike who is up there, or has just landed;
// never stuck: a hero who keeps flying on the updrafts makes it wait AIR_WAIT_MAX frames at most, then it strikes only at the
// heroes on the ground (never where one of those in the air lands), and every move and every pause ends.
// No blow is unavoidable: whoever starts walking 0.3 s after a mark appears gets out of it (tests/test_giove_boss.cpp, case 6b).
// Beaten, BossDef::done_wait frames before "MAPPA COMPLETATA!" ("MACCHIA ROSSA SCONFITTA!", with "Nembo si unisce a voi!"
// the first time, then "l'uragano si calma"): the hurricane calms down, no more vortex, gusts or blows (its marks and its
// blocks in flight are swept away).
// Its sounds: its roar (SND_SPOT_ROAR, long, it lowers the music) only when its arms wind up, when it swells and when it is
// beaten; its eye when it opens (SND_SPOT_EYE); a blow of wind when its arms strike (SND_STORM_GUST); the thunder on every
// bolt (SND_THUNDER); the ice where a block is thrown (SND_ICE_DEBRIS: update_ice too where it lands); the gust it calls
// sounds as every gust (storm.cpp asks for SND_GUST_BLOW while it blows).
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace giove {

using namespace mon;

namespace {

// Lengths in metres, times in frames (60 a second), damage in round 1 (diff_dmg scales it). The stages (0, 1, 2) are the
// thirds of its health.
const int START_WAIT = 150;                           // turning at the start (the message of the arena) before its first move
const int MOVE_REST[3] = { 84, 66, 50 };              // the pause between two moves
const int AIR_WAIT_MAX = 150;                         // it waits for a hero up in the air at most this long (then: see above)
const float SPIN_V[3] = { 0.55f, 0.75f, 1.0f };       // how fast it turns on itself (radians a second; the arms turn this way)
const float SPIN_FAST = 1.8f;                         // that many times faster while its arms wind up and strike and while it swells
// Its drift round the middle of the void: DRIFT_V radians a second (a round in about 25 s), at most DRIFT_MAX from the
// middle, its body (and a hero on the edge of the ground) DRIFT_GAP from the nearest cell that is not the void.
const float DRIFT_V = 0.25f, DRIFT_MAX = 1.2f, DRIFT_GAP = 0.25f;
const int LAND_GRACE = 20;                            // who has just landed from an updraft: this long to get out of a mark
const float AGGRO_FADE = 0.995f;
const int EYE_FIRST = 270;                            // its eye opens the first time after this long
const float EYE_WEAK = 1.15f;                         // the hits in its open eye, its weak point, do this many times their damage
const float LOOK_RATE = 2.5f;                         // how fast its eye turns to its target (radians a second)
// The arms: their blow (on whoever stands, on a platform or a crate too, or is in the air with the feet lower than ARM_TOP over
// the ground: a jump at the right moment passes over it, as over a shock wave), how far it pushes along the turn; the windup of
// each step in each stage.
const float ARM_DMG = 20.0f, ARM_PUSH = 1.6f, ARM_TOP = 0.6f;
const int ARM_WINDS[3] = { ARM_WIND, ARM_WIND - 3, ARM_WIND - 6 };
// The lightning: its blow (from the sky: in the air too, up to BOLT_TOP over the ground), how far it pushes; the volleys in
// each stage, each one marked BOLT_WIND frames.
const float BOLT_DMG = 18.0f, BOLT_TOP = 4.0f, BOLT_KNOCK = 3.0f;
const int BOLT_VOLLEYS[3] = { 1, 2, 2 };
// The blocks of ice: their blow, how many in a volley (one every DEBRIS_EVERY frames), from how high over it they start; the
// block is DEBRIS_IN smaller than its circle (where it lands is within a frame of flight of where it was aimed).
const float DEBRIS_DMG = 16.0f, DEBRIS_Y = 2.2f, DEBRIS_IN = 0.25f;
const int DEBRIS_N[3] = { 3, 4, 5 };
const int DEBRIS_EVERY = 12;
// A circle under a hero is AIM_OFF off them, on the side opposite to the best of AIM_DIRS ways out of it (under_hero).
const float AIM_OFF = 0.3f, AIM_OFF_EDGE = 0.1f;
const int AIM_DIRS = 16;
// How far a push carries a hero standing still (player.cpp: the push fades by 0.82 a frame, at most PUSH_STEP a frame).
const float PUSH_STEP = 0.22f;

int stage_of(const Game& g) { return g.boss.stage < 0 ? 0 : (g.boss.stage > 2 ? 2 : g.boss.stage); }
int stage_by_hp(const Boss& b) { return b.hp < b.hp_max / 3.0f ? 2 : (b.hp < b.hp_max * 2.0f / 3.0f ? 1 : 0); }
bool in_play(const Game& g, int j) { return j >= 0 && j < MAX_PLAYERS && g.pl[j].active && g.pl[j].alive; }
bool has_target(const Game& g) { return in_play(g, g.boss.target); }
Vec3 flat(Vec3 p) { return v3(p.x, 0.0f, p.z); }
float dmg_of(Game& g, float dmg) { return dmg * diff_dmg(g); }

// Up in the air and unable to get out of the way: thrown (Player::tramp_t: in the air without control, or back on the ground for
// less than 20 frames), or carried by an updraft (Player::draft) or just landed from one (LAND_GRACE frames: draft_cd counts down
// from DRAFT_CD since then). It begins no move while a hero is, and its arms and its lightning do not strike them.
bool aloft(const Player& p) { return p.tramp_t != 0 || p.draft != 0 || (p.draft_last != 0 && p.draft_cd > DRAFT_CD - LAND_GRACE); }
bool anyone_aloft(const Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && aloft(g.pl[j])) return true;
  return false;
}

// How long the longest flight of an updraft in progress still lasts (0: nobody flies one).
int flight_left(const Game& g) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (in_play(g, j) && p.draft != 0 && p.leap_n - p.leap_t > n) n = p.leap_n - p.leap_t;
  }
  return n;
}

// Is a circle of radius r at c where a hero carried by an updraft is going to land (Player::leap_b)? No circle there.
bool on_landing(const Game& g, Vec3 c, float r) {
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (in_play(g, j) && p.draft != 0 && dist2d(p.leap_b, c) < r + PL_R + 0.3f) return true;
  }
  return false;
}

void act_begin(Game& g, int act, int wind) {
  Boss& b = g.boss;
  b.act = act;
  b.act_t = 0;
  b.wind = wind > 0 ? wind : 1;
  b.hitmask = 0;
}

// The hero it is after: the one that hurt it most lately (aggro), or the nearest; its eye looks at them.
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

// --- where it is ------------------------------------------------------------------------------------------------------------

// The cells of the grid within the square of half side r round p, clamped to the grid (false: none). Never a cell out of it.
bool cells_round(const Level& L, Vec3 p, float r, int* cx0, int* cz0, int* cx1, int* cz1) {
  const float fx = p.x + (float)L.W * 0.5f, fz = p.z + (float)L.H;
  const int x0 = (int)floorf(fx - r), x1 = (int)floorf(fx + r), z0 = (int)floorf(fz - r), z1 = (int)floorf(fz + r);
  *cx0 = x0 < 0 ? 0 : x0;
  *cz0 = z0 < 0 ? 0 : z0;
  *cx1 = x1 > L.W - 1 ? L.W - 1 : x1;
  *cz1 = z1 > L.H - 1 ? L.H - 1 : z1;
  return *cx0 <= *cx1 && *cz0 <= *cz1;
}

// How high the feet of a hero are over what is under them (0: standing, on a platform or a crate too).
float feet_up(const Game& g, const Player& p) {
  return p.grounded ? 0.0f : fmaxf(0.0f, p.pos.y - level_ground(&g.L, p.pos.x, p.pos.z, p.pos.y, 0.0f));
}

// How far from c the nearest cell that is not the void is (its nearest point; at most `max`).
float void_clear(const Game& g, Vec3 c, float max) {
  float best = max;
  int cx0, cz0, cx1, cz1;
  if (!cells_round(g.L, c, max + 1.0f, &cx0, &cz0, &cx1, &cz1)) return 0.0f;
  for (int cz = cz0; cz <= cz1; ++cz)
    for (int cx = cx0; cx <= cx1; ++cx) {
      if (g.L.cell[cz][cx] == C_PIT) continue;
      const Vec3 m = cell_center(&g.L, cx, cz);
      const float dx = fmaxf(0.0f, fabsf(c.x - m.x) - 0.5f), dz = fmaxf(0.0f, fabsf(c.z - m.z) - 0.5f);
      best = fminf(best, sqrtf(dx * dx + dz * dz));
    }
  return best;
}

// Where it is now on its drift round the middle of the void.
Vec3 drift_at(const Boss& b) { return v3(b.aim.x + d_sin(b.sway) * b.lane, 0.0f, b.aim.z + d_cos(b.sway) * b.lane); }

// --- the eye ------------------------------------------------------------------------------------------------------------------

// Open EYE_OPEN_T frames (the last phase EYE_OPEN_LAST), then shut EYE_SHUT_MIN..EYE_SHUT_MAX (EYE_SHUT_LAST_*): one number of
// the game's generator, in a statement of its own, every time it shuts.
void eye_step(Game& g) {
  Boss& b = g.boss;
  if (--b.check_t > 0) return;
  const bool last = stage_of(g) == 2;
  if (b.shut) {
    b.shut = 0;
    b.check_t = b.idle_t = last ? EYE_OPEN_LAST : EYE_OPEN_T;
    ev_sound(g, SND_SPOT_EYE, b.pos + v3(0.0f, 1.5f, 0.0f));
    plat_log("macchia: l'occhio si apre per %d fotogrammi (vita %.0f su %.0f, fotogramma %u)", b.check_t, (double)b.hp, (double)b.hp_max, g.tick);
  } else {
    const int lo = last ? EYE_SHUT_LAST_MIN : EYE_SHUT_MIN, hi = last ? EYE_SHUT_LAST_MAX : EYE_SHUT_MAX;
    const uint32_t r = rng_next(g) % (uint32_t)(hi - lo + 1);
    b.shut = 1;
    b.check_t = b.idle_t = lo + (int)r;
    plat_log("macchia: l'occhio si chiude per %d fotogrammi (fotogramma %u)", b.check_t, g.tick);
  }
}

// --- the vortex -----------------------------------------------------------------------------------------------------------------

// Every hero on the ground within SPOT_PULL_R is pulled towards it (pull_player: never closer than its body, never into a hole:
// it stops short of the edge of the void), except in the lee of a gust (announced or blowing: the lee shelters from the wind).
void vortex(Game& g) {
  const Boss& b = g.boss;
  const float v = stage_of(g) == 2 ? SPOT_PULL_V_LAST : SPOT_PULL_V;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || dist2d(p.pos, b.pos) > SPOT_PULL_R || gust_lee_at(g, p.pos.x, p.pos.z)) continue;
    pull_player(g, j, b.pos, v, SPOT_R + PL_R);
  }
}

// --- the blows ------------------------------------------------------------------------------------------------------------------

// How far a push of `knock` carries a hero standing still, as their movement does it, and the push that carries them `dist`.
float push_len(float knock) {
  float s = 0.0f, k = knock;
  for (int n = 0; n < 80 && k >= 0.01f; ++n) {
    s += fminf(PUSH_STEP, k * DT);
    k *= 0.82f;
  }
  return s;
}
float knock_for(float dist) {
  float lo = 0.0f, hi = 120.0f;
  for (int n = 0; n < 24; ++n) {
    const float mid = 0.5f * (lo + hi);
    if (push_len(mid) < dist) lo = mid;
    else hi = mid;
  }
  return hi;
}

// Is the way of a push from p along d, `len` metres, free: in the arena, no wall, rock or hole all along?
bool push_free(const Game& g, const Player& p, Vec3 d, float len) {
  for (float s = 0.25f; s <= len + 0.3f; s += 0.25f) {
    const Vec3 q = flat(p.pos) + d * s;
    if (level_zone_at(&g.L, q.x, q.z) != g.zone || !level_body_ok(&g.L, q.x, q.z, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  }
  return true;
}

// The blow of an arm on hero j at yaw `round` from the middle of the arms: pushed ARM_PUSH metres along the turn (sign `turn`),
// or turned outwards (away from the void) as little as it takes to keep off walls, rocks and holes all the way, at worst
// straight outwards; no push at all if not even that way is free. Returns whether the blow landed.
bool arm_blow(Game& g, int j, float dmg, float round, float turn) {
  const Player& p = g.pl[j];
  static const float TURN[6] = { 0.0f, 0.3f, 0.6f, 0.9f, 1.2f, D_HALF_PI };
  const float knock = knock_for(ARM_PUSH), len = push_len(knock);
  for (const float t : TURN) {
    const Vec3 d = dir_yaw(round + turn * (D_HALF_PI - t));   // (t: turned from along the turn towards straight outwards)
    if (push_free(g, p, d, len)) return hurt_player(g, j, dmg, flat(p.pos) - d, knock);
  }
  return hurt_player(g, j, dmg, flat(p.pos), 0.0f);
}

// --- the arms of storm ----------------------------------------------------------------------------------------------------------

int arms_of(int stage) { return stage == 2 ? 3 : 2; }
float arm_yaw(const Boss& b, int a) { return d_wrap_pi(b.act_yaw + D_TWO_PI * (float)a / (float)b.shots); }

// The sectors of this step, from where it is now (Boss::check: the arms strike from there, wherever it drifts meanwhile).
void mark_arms(Game& g) {
  Boss& b = g.boss;
  b.check = flat(b.pos);
  for (int a = 0; a < b.shots; ++a) {
    Marker* mk = marker_new(g, MK_SWEEP, b.check, ARM_R, b.wind + 6);
    if (!mk) continue;
    mk->yaw = arm_yaw(b, a);
    mk->len = ARM_HALF;
    mk->fire_at = b.wind;
  }
}

void begin_arms(Game& g) {
  Boss& b = g.boss;
  const int st = stage_of(g);
  act_begin(g, MA_ARMS, ARM_WINDS[st]);
  b.act_yaw = has_target(g) ? yaw_of(g.pl[b.target].pos.x - b.pos.x, g.pl[b.target].pos.z - b.pos.z) : b.phase;
  b.shots = arms_of(st);
  b.stuck_n = 0;
  mark_arms(g);
  ev_sound(g, SND_SPOT_ROAR, b.pos);                  // (its roar: only for its arms, when it swells and when it is beaten)
  plat_log("macchia: %d braccia di tempesta (fotogramma %u)", b.shots, g.tick);
}

// The arms strike: whoever has the feet low (feet_up) in one of the sectors as they were marked (from Boss::check, ARM_R long,
// ARM_HALF on each side) is hit once and pushed along the turn; not whoever is thrown up and cannot get out of the way yet. Then
// the next step, a sector further round (the turn of its spin), marked again; after the last one, the pause.
void arms_strike(Game& g) {
  Boss& b = g.boss;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!in_play(g, j) || aloft(p) || feet_up(g, p) > ARM_TOP) continue;
    const float dx = p.pos.x - b.check.x, dz = p.pos.z - b.check.z, d = sqrtf(dx * dx + dz * dz);
    if (d > ARM_R + PL_R) continue;
    const float at = yaw_of(dx, dz);
    bool in = false;
    for (int a = 0; a < b.shots && !in; ++a) in = d <= 0.5f || fabsf(d_wrap_pi(at - arm_yaw(b, a))) <= ARM_HALF + PL_R / d;
    if (in) arm_blow(g, j, dmg_of(g, ARM_DMG), at, 1.0f);
  }
  add_shake(g, 0.14f);
  ev_sound(g, SND_STORM_GUST, b.check);
  if (++b.stuck_n < ARM_STEPS) {
    b.act_yaw = d_wrap_pi(b.act_yaw + 2.0f * ARM_HALF);     // (a sector further round: the way it turns)
    b.act_t = 0;
    b.wind = ARM_WINDS[stage_of(g)] + flight_left(g);       // (who is flying an updraft lands with the whole mark still to come)
    mark_arms(g);
    return;
  }
  act_begin(g, MA_SPIN, MOVE_REST[stage_of(g)]);
}

// --- the lightning ----------------------------------------------------------------------------------------------------------------

// Is q (a hero's middle) in a circle marked on the ground of a blow still to come?
bool in_circles(const Game& g, Vec3 q) {
  for (int k = 0; k < MAX_MARKERS; ++k)
    if (g.mk[k].alive && g.mk[k].kind == MK_LOB && !g.mk[k].done && dist2d(q, g.mk[k].pos) < g.mk[k].r + PL_R + 0.05f) return true;
  return false;
}

// Where a circle of radius r under hero j goes: AIM_OFF off them, on the side opposite to the shortest straight way out of it and
// of the circles that are there already, on free ground (the most open one, if they are as long): stepping out of it away from its
// middle leads into the open, not against a rock, to the edge of the void or into the next circle (the bots step out of a circle
// that way, and from its very middle they would not know where; a volley of ice at one hero, whose circles came now on one side of
// them and now on the other, kept them going back and forth until the blocks landed). Never with its middle over a hole (by the edge
// of the void AIM_OFF_EDGE off them is enough; a block of ice that comes down over a hole falls into it). The same for whoever
// moves: their wish is not where they go (behind a hero pushing against a rock, the circle sent them on against it, and the next
// block found them there).
Vec3 under_hero(const Game& g, int j, float r) {
  const Player& p = g.pl[j];
  const Vec3 at = flat(p.pos);
  const float feet = level_ground(&g.L, at.x, at.z, p.pos.y, 0.0f);   // (off a platform or a crate one comes down)
  Vec3 best = at;
  float best_len = 1e9f, best_open = 0.0f;
  for (int k = 0; k < AIM_DIRS; ++k) {
    const Vec3 d = dir_yaw(D_TWO_PI * (float)k / (float)AIM_DIRS);
    float off = AIM_OFF;
    if (level_hole_at(&g.L, at.x - d.x * off, at.z - d.z * off)) off = AIM_OFF_EDGE;
    const Vec3 c = at - d * off;
    if (level_hole_at(&g.L, c.x, c.z)) continue;
    float open = 0.0f, len = 1e3f;                     // how far it is free (at most 3 m), how long the way out is (none: 1000 m)
    for (int n = 1; n <= 12; ++n) {
      const float s = 0.25f * (float)n;
      const Vec3 q = at + d * s;
      if (level_zone_at(&g.L, q.x, q.z) != g.zone || !level_body_ok(&g.L, q.x, q.z, feet, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) break;
      open = s;
      if (len > 100.0f && s + off > r + PL_R && !in_circles(g, q)) len = s;
    }
    if (len > best_len || (len == best_len && open <= best_open)) continue;
    best_len = len;
    best_open = open;
    best = c;
  }
  return best;
}

// A circle under every hero on the ground (not under one up in the air, nor where one of them lands), marked BOLT_WIND frames:
// its bolt strikes when it is full (bolts_strike: an MK_LOB with its damage). How many circles.
int mark_bolts(Game& g) {
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!in_play(g, j) || aloft(g.pl[j])) continue;
    const Vec3 c = under_hero(g, j, BOLT_R);
    if (on_landing(g, c, BOLT_R)) continue;
    Marker* mk = marker_new(g, MK_LOB, c, BOLT_R, BOLT_WIND + 3);
    if (!mk) continue;
    mk->fire_at = BOLT_WIND;
    mk->dmg = dmg_of(g, BOLT_DMG);
    n++;
  }
  return n;
}

void begin_bolts(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MA_BOLTS, BOLT_WIND);
  b.shots = BOLT_VOLLEYS[stage_of(g)];
  const int n = mark_bolts(g);
  plat_log("macchia: fulmini, %d cerchi (%d volte; fotogramma %u)", n, b.shots, g.tick);
}

// The circles of the lightning that are full now: the bolt from the sky (SK_BOLT, seen a moment) on each, and whoever is in it
// (jumping too, up to BOLT_TOP; not thrown up, unable to get out of the way) is hit, once by each circle.
void bolts_strike(Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_LOB || m.dmg <= 0.0f || m.done || m.t < m.fire_at) continue;
    m.done = true;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!in_play(g, j) || aloft(p) || p.pos.y > m.pos.y + BOLT_TOP || dist2d(p.pos, m.pos) > m.r + PL_R) continue;
      hurt_player(g, j, m.dmg, m.pos, BOLT_KNOCK);
    }
    const Vec3 toward = flat(g.boss.pos - m.pos);           // (from the sky over it, leaning a little from the storm)
    const float tl = fmaxf(0.1f, sqrtf(toward.x * toward.x + toward.z * toward.z));
    Shot* s = shot_new(g, SK_BOLT, -2, m.pos + v3(toward.x / tl * 1.5f, 9.0f, toward.z / tl * 1.5f), v3(0, 0, 0));
    if (s) s->dest = m.pos + v3(0.0f, 0.05f, 0.0f);
    burst(g, m.pos + v3(0, 0.2f, 0), 8, PC_LIGHTNING, 3.5f);
    puff(g, m.pos + v3(0, 0.15f, 0), PK_PUFF, PC_CLOUD, v3(0.0f, 0.8f, 0.0f), 0.9f, 18);
    add_shake(g, 0.1f);
    ev_sound(g, SND_THUNDER, m.pos);
  }
}

// --- the blocks of ice ------------------------------------------------------------------------------------------------------------

// Does a block lobbed from `from` to dest in T seconds (as lob throws it and update_ice moves it) come down within DEBRIS_IN of
// dest? Not if something tall on its way stops it (a rock, a wall): it would burst there, out of its circle.
bool arc_clear(const Game& g, Vec3 from, Vec3 dest, float T) {
  T = lob_time(g, T);
  dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
  Vec3 vel = v3((dest.x - from.x) / T, (dest.y - from.y + 0.5f * grav(g) * T * T) / T, (dest.z - from.z) / T);
  Vec3 pos = from;
  for (int k = 0; k < 600; ++k) {
    vel.y -= grav(g) * DT;
    pos = pos + vel * DT;
    int cx, cz;
    float top = 0.0f;
    if (level_cell(&g.L, pos.x, pos.z, &cx, &cz)) top = fmaxf(0.0f, level_solid_top(&g.L, cx, cz));
    if (pos.y <= top) return dist2d(pos, dest) <= DEBRIS_IN;
  }
  return false;
}

// The next block of the volley: at the next hero in turn on the ground (not up in the air; Game::boss_seq counts the blocks
// thrown), on a circle under them (never where one up in the air lands), along an arc that comes down in it (higher and slower
// if the usual one would burst on something); none at a hero no arc reaches. True if it threw one.
bool throw_block(Game& g) {
  Boss& b = g.boss;
  static const float SLOWER[3] = { 1.0f, 1.3f, 1.6f };
  for (int k = 0; k < MAX_PLAYERS; ++k) {
    const int j = (g.boss_seq + k) % MAX_PLAYERS;
    if (!in_play(g, j) || aloft(g.pl[j])) continue;
    const Vec3 dest = under_hero(g, j, DEBRIS_R);
    if (level_zone_at(&g.L, dest.x, dest.z) != g.zone || on_landing(g, dest, DEBRIS_R)) continue;
    const Vec3 toward = flat(dest - b.pos);
    const float tl = fmaxf(0.1f, sqrtf(toward.x * toward.x + toward.z * toward.z));
    const Vec3 from = flat(b.pos) + toward * (1.2f / tl) + v3(0.0f, DEBRIS_Y, 0.0f);
    for (const float sl : SLOWER) {
      if (!arc_clear(g, from, dest, DEBRIS_T * sl)) continue;
      if (!lob(g, SK_ICE, -2, from, dest, DEBRIS_T * sl, dmg_of(g, DEBRIS_DMG), DEBRIS_R - DEBRIS_IN, DEBRIS_R)) return false;
      ev_sound(g, SND_ICE_DEBRIS, from);
      b.sq_v -= 0.8f;
      g.boss_seq = j + 1;
      return true;
    }
  }
  return false;
}

void begin_debris(Game& g) {
  Boss& b = g.boss;
  act_begin(g, MA_DEBRIS, DEBRIS_EVERY);
  b.shots = DEBRIS_N[stage_of(g)];
  plat_log("macchia: %d blocchi di ghiaccio (fotogramma %u)", b.shots, g.tick);
}

// --- the swell and the choice of the next move ---------------------------------------------------------------------------------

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
  b.direct = g.gust == GUST_NONE;                   // (called: announced at one of the next steps)
  plat_log("macchia: fase %d, si gonfia e chiama la raffica (fotogramma %u)", stage + 1, g.tick);
}

// Is any hero within the reach of its arms (they would hit nobody otherwise)?
bool arms_reach(const Game& g) {
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if (in_play(g, j) && dist2d(g.pl[j].pos, g.boss.pos) < ARM_R + PL_R - 0.5f) return true;
  return false;
}

// After a pause: the card choice and the swell if it is the time; while its gust is called, announced or blowing, nothing (and
// a whole pause after it: the heroes come out of the lee); while a hero is up in the air, it waits (AIR_WAIT_MAX at most: then
// only the moves at the heroes on the ground); otherwise its moves in turn: the arms, the lightning, the ice (the arms only if
// somebody is within their reach). False if it looks again at the next step.
bool next_move(Game& g) {
  Boss& b = g.boss;
  const int stage = stage_by_hp(b);
  if (stage > b.stage) {
    if (cards_enabled(g) && stage > g.boss_thirds) {
      g.boss_card_due = stage;                       // the choice at the end of this step (game.cpp), then the swell
      return false;
    }
    begin_swell(g, stage);
    return true;
  }
  if (b.direct || g.gust != GUST_NONE) {
    act_begin(g, MA_SPIN, MOVE_REST[stage_of(g)]);
    return true;
  }
  const bool air = anyone_aloft(g);
  if (air && ++b.cd < AIR_WAIT_MAX) return false;
  b.cd = 0;
  static const int ORDER[6] = { MA_ARMS, MA_BOLTS, MA_DEBRIS, MA_ARMS, MA_DEBRIS, MA_BOLTS };
  for (int k = 0; k < 6; ++k) {
    const int act = ORDER[(b.alt + k) % 6];
    if (act == MA_ARMS && (air || !arms_reach(g))) continue;
    b.alt += k + 1;
    if (act == MA_ARMS) begin_arms(g);
    else if (act == MA_BOLTS) begin_bolts(g);
    else begin_debris(g);
    return true;
  }
  return false;
}

}  // namespace

float spot_hurt(const Game& g, float dmg) {
  (void)g;
  return dmg * EYE_WEAK;                             // (its eye shut: damage_boss loses the hit before this)
}

bool spot_on_lane(const Game& g) {
  (void)g;
  return false;
}

bool spot_force_act(Game& g, int act) {
  Boss& b = g.boss;
  if (!b.alive || act < 0 || act >= MA_COUNT) return false;
  pick_target_of(g);
  b.cd = 0;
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
  b.aim = v3(g.L.boss_pos.x, 0.0f, g.L.boss_pos.z);
  // Its drift: as far from the middle as its body (and a hero on the edge of the ground by it) stays over the void.
  const float clear = void_clear(g, b.aim, SPOT_R + PL_R + DRIFT_GAP + DRIFT_MAX + 0.5f);
  b.lane = clampf(clear - SPOT_R - PL_R - DRIFT_GAP, 0.0f, DRIFT_MAX);
  if (b.lane < 0.05f) b.lane = 0.0f;
  b.sway = 0.0f;
  b.pos = drift_at(b);
  b.target = -1;
  b.shut = 1;
  b.check_t = b.idle_t = EYE_FIRST;
  b.act = MA_SPIN;
  b.wind = START_WAIT;
  b.act_t = 0;
  b.alt = 0;
  b.stage = 0;
  b.cd = 0;
  b.direct = false;
  Vec3 c = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) c = c + g.L.zones[g.zone].start[i] * 0.25f;
  b.face = yaw_of(c.x - b.pos.x, c.z - b.pos.z);
  g.boss_seq = 0;
  plat_log("macchia: sopra il vuoto a %.1f %.1f, gira attorno al mezzo a %.2f m (il vuoto libero per %.1f m)", (double)b.aim.x, (double)b.aim.z,
           (double)b.lane, (double)clear);
}

void spot_update(Game& g) {
  Boss& b = g.boss;
  if (!b.alive) {
    if (b.dead_t > 0 && b.dead_t < 1000) b.dead_t++;     // drawing: the hurricane calms down and sinks into the clouds
    return;
  }
  if (b.hurt > 0) b.hurt--;
  if (b.shown > 0) b.shown--;
  if (b.roar > 0) b.roar--;
  b.sq_v += (-200.0f * b.sq - 10.0f * b.sq_v) * DT;
  b.sq += b.sq_v * DT;
  b.sq = clampf(b.sq, -0.25f, 0.25f);
  for (int j = 0; j < MAX_PLAYERS; ++j) b.aggro[j] *= AGGRO_FADE;
  if (b.direct && g.gust != GUST_NONE) b.direct = false;   // the gust it called is announced
  if (b.hp <= 0.0f) {
    b.alive = false;
    b.hp = 0.0f;
    b.dead_t = 1;
    b.roar = 0;
    b.shut = 0;
    b.act = MA_NONE;
    b.direct = false;
    boss_sweep_away(g, PC_HURRICANE);
    ev_sound(g, SND_SPOT_ROAR, b.pos);
    burst(g, b.pos + v3(0, 1.5f, 0), 30, PC_HURRICANE, 6.0f);
    for (int k = 0; k < 16; ++k) {
      const Vec3 vel = rng_vec(g, 5.0f, 1.0f, 2.0f, 5.0f);
      puff(g, b.pos + v3(0, 1.0f, 0), PK_PUFF, PC_CLOUD, vel, 1.6f, 60);
    }
    add_shake(g, 0.6f);
    show_msg(g, tr("MACCHIA ROSSA SCONFITTA!"),
             hero_playable(g, CH_NEMBO) ? tr("l'uragano si calma") : tr("Nembo si unisce a voi!"), 0x7CF29A, 2, 180);
    xp_add(g, XP_BOSS);
    plat_log("boss sconfitto: grande macchia rossa (fotogramma %u)", g.tick);
    return;
  }
  const int st = stage_of(g);
  b.phase = d_wrap_pi(b.phase + SPIN_V[st] * (b.act == MA_ARMS || b.roar > 0 ? SPIN_FAST : 1.0f) * DT);
  b.sway = d_wrap_pi(b.sway + DRIFT_V * DT);
  b.pos = drift_at(b);
  pick_target_of(g);
  if (has_target(g)) {
    const Vec3 t = g.pl[b.target].pos;
    b.face = d_wrap_pi(b.face + clampf(d_wrap_pi(yaw_of(t.x - b.pos.x, t.z - b.pos.z) - b.face), -LOOK_RATE * DT, LOOK_RATE * DT));
  }
  eye_step(g);
  vortex(g);
  bolts_strike(g);
  b.act_t++;
  switch (b.act) {
    case MA_ARMS:
      if (b.act_t >= b.wind) arms_strike(g);
      break;
    case MA_BOLTS:                                    // (its circles were marked when the volley began: they are full now)
      if (b.act_t < b.wind) break;
      if (--b.shots > 0) {                            // the next volley, under where they are now
        b.act_t = 0;
        mark_bolts(g);
        break;
      }
      act_begin(g, MA_SPIN, MOVE_REST[st]);
      break;
    case MA_DEBRIS:
      if (b.shots > 0) {
        if (b.act_t < b.wind) break;
        b.act_t = 0;
        b.shots--;
        throw_block(g);
      } else if (b.act_t >= (int)(lob_time(g, DEBRIS_T * 1.6f) * 60.0f) + 4) {
        act_begin(g, MA_SPIN, MOVE_REST[st]);            // (the last block has landed)
      }
      break;
    case MA_SWELL:
      if (b.act_t >= b.wind) act_begin(g, MA_SPIN, MOVE_REST[st]);
      break;
    default:
      if (b.act_t >= b.wind && count_alive(g) > 0 && !next_move(g)) b.act_t = b.wind;   // (it looks again at the next step)
      break;
  }
}

}  // namespace giove

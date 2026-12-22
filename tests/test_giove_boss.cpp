// Tests of the boss of Jupiter, the Great Red Spot (0.11, slice G2: see docs/pianeti/giove.md and the head of
// game/sim/worlds/giove_macchia.cpp): the arena, a ring of islands round the void with the Spot over it in the middle and no
// gusts of its own; it turns and drifts slowly round the middle of the void, its body never over the ground; its eye opens for
// 4 s every 8-9 s (in the last phase more rarely, but longer), with its sound, and the hits pass only while it is open (shut:
// lost in the wind, grey numbers); every blow is marked before it comes (the arms of storm, the lightning, the blocks of ice):
// whoever stays is hit, whoever leaves is not, nobody is pushed into the void, the arms push along the turn; no blow without
// its mark under the hero half a second before, the circles 0.3 m off the middle of the hero on the side away from the open
// ground (stepping out of one away from its middle leads into the open); no blow is unavoidable: heroes who walk out of the marks
// 0.3 s after they appear, jumping over the arms if they are late, take none, in every phase; the blows reach platforms and blocks
// too, never who is thrown up or lands from an updraft with no time to get out; its vortex pulls gently, never into the void, not in
// the lee of a gust, more in the last phase;
// at 2/3 and 1/3 the cards, "LA MACCHIA ROSSA SI GONFIA!" and the gust in the arena (a second call lengthens
// the one in progress), no move until it is over, then faster; it begins no move while a hero is up in the air (never stuck: at
// most AIR_WAIT_MAX, then only at the heroes on the ground); never stuck; beaten by 1, 2 and 4 bots, with Nembo too, in about
// as long as the messenger (every fight on a game of its own, the heroes at level 1); a hero who stands still loses all lives;
// its message read before "MAPPA COMPLETATA!" and the calm after it; it never covers the heroes nor the red circles in the
// picture (the line from the camera to them never goes through the solid its drawing stays in); the same fight twice; at most
// 1,800 triangles, all of its drawing within that solid.
// The game without a frontend (like test_boss), a save in a temporary directory, hand-made arenas there (PUPAZZI_MAPS). The
// tests use the arena as it is, never fixed coordinates.
//   make build/native/test_giove_boss && ./build/native/test_giove_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                      [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for example 05): only that
//   fight, without the tests. --traccia N: one line every N frames (and in case 6b how late one can start out of the marks).
#include "game/sim/game_int.h"
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
#include "game/view/models.h"
#include "game/view/draw_int.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/swr.h"
#include "engine/hud.h"
#include "engine/lang.h"
#include "engine/font_hud.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

using namespace giove;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_giove_boss_XXXXXX";
static char buf[2000];
static int g_snd[NSOUNDS];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

// The Spot's numbers that the tests check (game/sim/worlds/giove_macchia.cpp).
const float ARM_HIT = 20.0f, BOLT_HIT = 18.0f, DEBRIS_HIT = 16.0f, ARM_TOP = 0.6f, AIM_OFF = 0.3f, AIM_OFF_EDGE = 0.1f, DRIFT_GAP = 0.25f;
const int AIR_WAIT_MAX = 150;

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_GIOVE && maps_is_boss(i)) return i;
  return -1;
}

static const char* save_dir(const char* name) {
  static char path[4][160];
  static int k = 0;
  char* p = path[k++ & 3];
  snprintf(p, 160, "%s/%s", g_base, name);
  mkdir(p, 0755);
  return p;
}

static void open_game(const char* dir) {
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
}

// A game of its own for each fight of the bots (chars, trial k): the heroes at level 1, as at the start (the experience of a
// fight does not make the next one shorter: every group meets the same Spot, alone or after the others).
static void open_fight_game(const char* chars, int k) {
  char name[48];
  snprintf(name, sizeof(name), "lotte_%s_%d", chars, k);
  open_game(save_dir(name));
}

// No monsters, shots or markers: the heroes and the Spot remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the Spot with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_GIOVE && g.L.boss == BOSS_MACCHIA;
}

static void keep_alive(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

static void put(int i, Vec3 at) {
  Player& p = g.pl[i];
  p.pos = v3(at.x, 0.0f, at.z);
  p.vx = p.vz = p.kx = p.kz = p.vy = 0.0f;
  p.tvx = p.tvz = 0.0f;
  p.tramp_t = 0;
  p.grounded = true;
  p.invuln = 0;
}

static void pad_to(int i, float dx, float dz) {
  const float l = sqrtf(dx * dx + dz * dz);
  g_pads[i].lx = l > 1e-4f ? dx / l : 0.0f;
  g_pads[i].ly = l > 1e-4f ? dz / l : 0.0f;
}

// Room for a hero at p: open ground of the arena's zone (no hole within its body).
static bool room(Vec3 p, float r = PL_R + 0.1f) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT);
}

// A spot of the ring at distance r from the Spot towards yaw where a hero stands on free ground, away from the edge of the void
// (the nearest such yaw from the one asked, turning both ways).
static Vec3 on_ring(float r, float yaw) {
  const Vec3 b = g.boss.pos;
  for (int k = 0; k < 72; ++k) {
    const float a = yaw + (float)((k + 1) / 2) * (D_TWO_PI / 72.0f) * ((k & 1) ? 1.0f : -1.0f);
    const Vec3 p = b + dir_yaw(a) * r;
    if (room(p, PL_R + 0.3f) && !level_pit_near(&g.L, p.x, p.z, PL_R + 0.6f)) return p;
  }
  return b + dir_yaw(yaw) * r;
}

// The same, with free ground straight outwards as far as `to` metres from the Spot.
static Vec3 on_ring_out(float r, float yaw, float to) {
  for (int k = 0; k < 72; ++k) {
    const Vec3 d = dir_yaw(yaw + (float)((k + 1) / 2) * (D_TWO_PI / 72.0f) * ((k & 1) ? 1.0f : -1.0f));
    bool ok = true;
    for (float s = r; s <= to && ok; s += 0.2f) ok = room(g.boss.pos + d * s, PL_R + 0.1f);
    if (ok) return g.boss.pos + d * r;
  }
  return on_ring(r, yaw);
}

// The other heroes far away from p, on the ring at the opposite side.
static void park_others(int keep, Vec3 p) {
  const float yaw = yaw_of(g.boss.pos.x - p.x, g.boss.pos.z - p.z);
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && i != keep) put(i, on_ring(8.0f, yaw + 0.5f * (float)(i - 1)));
}

static bool over_hole(int i) { return level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z) || !g.pl[i].alive; }

// How far from c the nearest cell that is not the void is.
static float void_clear(Vec3 c) {
  float best = 1e9f;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (g.L.cell[cz][cx] == C_PIT) continue;
      const Vec3 m = cell_center(&g.L, cx, cz);
      const float dx = fmaxf(0.0f, fabsf(c.x - m.x) - 0.5f), dz = fmaxf(0.0f, fabsf(c.z - m.z) - 0.5f);
      best = fminf(best, sqrtf(dx * dx + dz * dz));
    }
  return best;
}

static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

// Is the point p (a hero before the step) inside the mark m (a circle, a sector, a lane), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  const float d = dist2d(p, m.pos);
  if (m.kind == MK_LOB || m.kind == MK_POOL) return d <= m.r + tol;
  if (m.kind == MK_SWEEP) {
    if (d > m.r + tol) return false;
    return d < 0.5f || fabsf(d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw)) <= marker_sweep_half(m) + tol / d;
  }
  if (m.kind != MK_LANE) return false;
  const Vec3 u = dir_yaw(m.yaw);
  const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * u.x + vz * u.z, across = vx * u.z - vz * u.x;
  return along >= -tol && along <= m.len + tol && fabsf(across) <= m.r + tol;
}

// Can a hero walk through q, their feet at height feet: free of walls and rocks for the whole body, the feet not by the edge of a
// hole (the body may lean out)?
static bool walkable(Vec3 q, float feet) {
  return level_zone_at(&g.L, q.x, q.z) == g.zone && level_body_ok(&g.L, q.x, q.z, feet, PL_R - 0.02f, PL_STEP, BODY_WALK) &&
         !level_pit_near(&g.L, q.x, q.z, 0.15f);
}

// Is mark m of a blow still to come, and has it been there for `lag` frames?
static bool to_come(const Marker& m, int lag) {
  return m.alive && (m.kind == MK_LOB || (m.kind == MK_SWEEP && m.t < m.fire_at)) && m.t >= lag;
}
static bool in_marks(Vec3 p, float tol, int lag) {
  for (int k = 0; k < MAX_MARKERS; ++k)
    if (to_come(g.mk[k], lag) && in_mark(g.mk[k], p, tol)) return true;
  return false;
}

// Walking from p along u and stopping after `stop` metres, is a hero out of every mark seen when it strikes?
static bool out_in_time(Vec3 p, Vec3 u, float stop, int lag) {
  const float v = 4.5f * DT;                           // (the slowest hero goes at 4.7: a little for starting)
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!to_come(m, lag)) continue;
    const int left = (m.fire_at > 0 ? m.fire_at : m.life) - m.t - 2;
    if (in_mark(m, p + u * fminf(stop, v * (float)(left > 0 ? left : 0)), PL_R + 0.05f)) return false;
  }
  return true;
}

// The way out of the marks of the blows still to come that hero i has seen for `lag` frames (the circles, the sectors of the arms),
// on foot: straight along one of 24 directions, on free ground all the way (no hole, wall or rock), the shortest one that gets out
// of each mark before it strikes (if there is none, the shortest out of all of them). 0: he is in none; 1: the way out in d; -1:
// no straight way out.
static int way_out(int i, int lag, Vec3* d) {
  const Vec3 p = v3(g.pl[i].pos.x, 0.0f, g.pl[i].pos.z);
  if (!in_marks(p, PL_R + 0.05f, lag)) return 0;
  float best = 1e9f, late = 1e9f;
  Vec3 late_d = v3(0, 0, 0);
  for (int k = 0; k < 24; ++k) {
    const Vec3 u = dir_yaw(D_TWO_PI * (float)k / 24.0f);
    for (float s = 0.15f; s < 6.0f && s < best; s += 0.15f) {
      const Vec3 q = p + u * s;
      if (!walkable(q, g.pl[i].pos.y)) break;
      if (in_marks(q, PL_R + 0.1f, lag)) continue;
      if (out_in_time(p, u, s, lag)) {
        best = s;
        *d = u;
      } else if (s < late) {
        late = s;
        late_d = u;
      }
    }
  }
  if (best > 1e8f && late < 1e8f) *d = late_d;
  return best < 1e8f || late < 1e8f ? 1 : -1;
}

// Hits taken by every hero in a frame (the health is then put back): the damage, and whether it was a blow (hurt_player:
// Player::hurt fresh).
struct Hits { float dmg[MAX_PLAYERS]; bool blow[MAX_PLAYERS]; };
static Hits step_hits(void) {
  Hits h;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  step();
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    h.dmg[i] = g.pl[i].active ? hp[i] - g.pl[i].hp : 0.0f;
    h.blow[i] = g.pl[i].active && g.pl[i].hurt == 10 && h.dmg[i] > 0.0f;
  }
  keep_alive();
  return h;
}

// The falls into the void, from the log (plat_set_sink); the last line with g_log_want in it.
static int g_falls;
static const char* g_log_want = "";
static char g_log_hit[240];
static int g_log_n;
static void log_sink(const char* line) {
  if (strstr(line, "caduto nel vuoto")) g_falls++;
  if (g_log_want[0] && strstr(line, g_log_want)) {
    snprintf(g_log_hit, sizeof(g_log_hit), "%s", line);
    g_log_n++;
  }
}

// Card choice open: everyone takes the card under the cursor, until the game starts again.
static bool choose_cards(void) {
  for (int k = 0; k < 2000 && g.cards_open; ++k) {
    for (int i = 0; i < MAX_PLAYERS; ++i) g_pads[i].btn = (k & 1) ? (uint16_t)(1u << PAD_A) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return !g.cards_open;
}

// --- the camera --------------------------------------------------------------------------------------------------------------

// The solid the drawing of the Spot stays in (view/worlds/giove_macchia.cpp; case 17 checks every point it draws): round its
// middle, PROFILE[k] = (radius, height above its middle) from the middle out, lower and lower towards its edge, nothing beyond
// the last radius, and all the way down under it (its belly; beaten, it sinks into the clouds). Swollen (Boss::roar) as much as
// the drawing swells at most, sideways and up (SWELL_XZ, SWELL_Y), breathing and bouncing a little all the time (CALM_XZ,
// CALM_Y).
static const int NPROFILE = 9;
static const float PROFILE[NPROFILE][2] = { { 0.0f, 1.72f }, { 0.8f, 1.5f },  { 1.0f, 1.26f },  { 1.2f, 0.85f }, { 1.4f, 0.68f },
                                            { 1.6f, 0.68f }, { 2.2f, 0.55f }, { 2.65f, 0.42f }, { 2.95f, 0.25f } };
static const float SWELL_XZ = 1.112f, SWELL_Y = 1.18f, CALM_XZ = 1.012f, CALM_Y = 1.073f;

// The height of the solid at radius r (in its own size), -1 beyond its edge.
static float profile_h(float r) {
  if (r > PROFILE[NPROFILE - 1][0]) return -1.0f;
  for (int k = 0; k + 1 < NPROFILE; ++k)
    if (r <= PROFILE[k + 1][0]) return PROFILE[k][1] + (PROFILE[k + 1][1] - PROFILE[k][1]) * (r - PROFILE[k][0]) / (PROFILE[k + 1][0] - PROFILE[k][0]);
  return PROFILE[NPROFILE - 1][1];
}

// How far p (world) is out of the solid of the Spot now: 0 inside, otherwise the metres beyond its edge or over its top.
static float out_of_spot(Vec3 p) {
  const Boss& b = g.boss;
  const float sxz = b.roar > 0 ? SWELL_XZ : CALM_XZ, sy = b.roar > 0 ? SWELL_Y : CALM_Y;
  const float r = dist2d(p, b.pos), y = p.y - b.pos.y;
  const float beyond = r - PROFILE[NPROFILE - 1][0] * sxz;
  if (beyond > 0.0f) return beyond;
  const float over = y - profile_h(r / sxz) * sy;
  return over > 0.0f ? over : 0.0f;
}

// Does the Spot hide q from the camera c: does the line from the eye of the camera to q go through its solid?
static bool spot_hides(const Camera& c, Vec3 q) {
  const Vec3 d = q - c.eye;
  const float len = length(d);
  if (len < 0.1f || c.eye.y <= q.y) return false;
  const float top = PROFILE[0][1] * SWELL_Y + 0.1f;
  const float from = c.eye.y > top ? len * (c.eye.y - top) / (c.eye.y - q.y) : 0.0f;   // (where the line comes down to its top)
  for (float s = from; s < len - 0.05f; s += 0.04f)
    if (out_of_spot(c.eye + d * (s / len)) <= 0.0f) return true;
  return false;
}

// Does the Spot cover something now, in the camera of the view: a hero (their chest or their head) or a red circle (a third of
// its points on the ground of the islands)? Counted in *heroes, *circles; *looked: the circles looked at.
static void cover_check(int* heroes, int* circles, int* looked) {
  FrameDesc fd{};
  view_build_frame(v, g, &fd, 640, 480, 0);
  const Camera& c = fd.cam;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].alive && (spot_hides(c, player_chest(g.pl[i])) || spot_hides(c, player_chest(g.pl[i]) + v3(0, 0.6f, 0)))) (*heroes)++;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_LOB) continue;
    int on = 0, in = 0;
    for (int a = 0; a < 16; ++a) {
      const Vec3 q = m.pos + v3(d_sin(D_TWO_PI * (float)a / 16.0f) * m.r, 0.03f, d_cos(D_TWO_PI * (float)a / 16.0f) * m.r);
      if (level_hole_at(&g.L, q.x, q.z)) continue;
      on++;
      in += spot_hides(c, q);
    }
    if (on == 0) continue;
    (*looked)++;
    if (in * 3 >= on) (*circles)++;
  }
}

// --- fights: whole games with the bots -----------------------------------------------------------------------------------

static char g_hist[MAX_PLAYERS][24][200];   // (--traccia: the last frames of each hero, printed when they fall)

// (leap_falls: into the void within 40 frames of Mochi's leap: aimed at the Spot, player.cpp lands her on the very edge of the
// void, and her own steps carry her over it. Not the Spot's doing: the tests ask for no other fall.)
struct Fight {
  bool won;
  int frames, beaten, deaths, falls, leap_falls, wipes, restarts, hits, swells, gusts, eyes, arms, bolts, debris, longest_shut;
  int hit_by[MA_COUNT + 1];
  int looks, heroes_hidden, circles_looked, circles_hidden;     // (with the camera)
  float boss_hp;
};

static Fight fight(int n, const char* chars, int max_frames, int pre, bool look = false) {
  Fight r;
  memset(&r, 0, sizeof(r));
  game_init(g);
  for (int k = 0; k < pre; ++k) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_update(g, pads);
  }
  game_quick_start(g, boss_map(), n, chars);
  g_falls = 0;
  plat_set_sink(log_sink);
  int prev = MA_NONE, prev_t = 0, prev_gust = GUST_NONE, shut_run = 0;
  bool was_shut = true;
  float hp[MAX_PLAYERS];
  int leapt[MAX_PLAYERS];                             // frames since the hero was in Mochi's leap
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    hp[i] = g.pl[i].hp;
    leapt[i] = 1000;
  }
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (!b.alive && b.dead_t > 0 && r.beaten == 0) r.beaten = f + 1;
    if (b.alive && (b.act != prev || b.act_t < prev_t)) {
      r.swells += b.act == MA_SWELL;
      r.arms += b.act == MA_ARMS && prev != MA_ARMS;
      r.bolts += b.act == MA_BOLTS && prev != MA_BOLTS;
      r.debris += b.act == MA_DEBRIS && prev != MA_DEBRIS;
    }
    prev = b.alive ? b.act : MA_NONE;
    prev_t = b.act_t;
    if (b.alive) {
      if (was_shut && !b.shut) r.eyes++;
      shut_run = b.shut ? shut_run + 1 : 0;
      r.longest_shut = shut_run > r.longest_shut ? shut_run : r.longest_shut;
      was_shut = b.shut != 0;
    }
    if (g.gust == GUST_BLOW && prev_gust != GUST_BLOW) r.gusts++;
    prev_gust = g.gust;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      leapt[i] = g.pl[i].ch == CH_MOCHI && g.pl[i].leap_n > 0 ? 0 : leapt[i] + 1;
      r.leap_falls += g.pl[i].active && !g.pl[i].alive && hp[i] > 0.0f && level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z) && leapt[i] <= 40;
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f && g.pl[i].hurt == 10) {
        r.hits++;
        r.hit_by[b.act >= 0 && b.act < MA_COUNT ? b.act : MA_COUNT]++;
        if (g_trace > 0)
          printf("    f%5d colpito G%d a %5.1f %5.1f (%.1f m dalla macchia): %.0f, macchia az %d/%d, raffica %d\n", f, i + 1, (double)g.pl[i].pos.x,
                 (double)g.pl[i].pos.z, (double)dist2d(g.pl[i].pos, b.pos), (double)(hp[i] - g.pl[i].hp), b.act, b.act_t, g.gust);
      }
      if (g_trace > 0 && g.pl[i].active && !g.pl[i].alive && hp[i] > 0.0f) {
        printf("    f%5d a terra G%d a %5.1f %5.1f (vuoto %d, riparo %d), macchia az %d/%d, raffica %d/%d\n", f, i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z,
               (int)level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z), (int)gust_lee_at(g, g.pl[i].pos.x, g.pl[i].pos.z), b.act, b.act_t, g.gust, g.gust_t);
        for (int k = 0; k < 24; ++k) printf("      %s\n", g_hist[i][(f + 1 + k) % 24]);
      }
      hp[i] = g.pl[i].alive ? g.pl[i].hp : 0.0f;
    }
    for (int i = 0; i < MAX_PLAYERS && g_trace > 0; ++i) {
      const Player& p = g.pl[i];
      snprintf(g_hist[i][f % 24], sizeof(g_hist[0][0]), "f%d G%d %.2f %.2f y %.2f gr %d leap %d/%d tramp %d v %.2f %.2f k %.2f %.2f pull %.2f %.2f hole %d", f,
               i + 1, (double)p.pos.x, (double)p.pos.z, (double)p.pos.y, (int)p.grounded, p.leap_t, p.leap_n, p.tramp_t, (double)p.vx, (double)p.vz,
               (double)p.kx, (double)p.kz, (double)p.pull_x, (double)p.pull_z, (int)level_hole_at(&g.L, p.pos.x, p.pos.z));
    }
    if (look && b.alive && f % 5 == 0) {
      r.looks++;
      cover_check(&r.heroes_hidden, &r.circles_hidden, &r.circles_looked);
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d macchia %5.1f %5.1f vita %4.0f az %d/%3d fase %d occhio %s bers %d raffica %d |", f, (double)b.pos.x, (double)b.pos.z,
             (double)b.hp, b.act, b.act_t, b.stage + 1, b.shut ? "chiuso" : "APERTO", b.target, g.gust);
      for (int i = 0; i < n; ++i) {
        const Player& p = g.pl[i];
        printf(" G%d %5.1f %5.1f v %3.0f%s", i + 1, (double)p.pos.x, (double)p.pos.z, (double)p.hp, p.alive ? "" : "x");
      }
      printf("\n");
    }
    if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE && maps_is_boss(g.map_idx)) {
      r.won = true;
      break;
    }
    if (g.screen != SC_PLAY) break;
  }
  plat_set_sink(0);
  r.deaths = g.deaths;
  r.falls = g_falls;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  r.boss_hp = g.boss.alive ? g.boss.hp : 0.0f;
  return r;
}

static void print_fight(int n, const char* chars, int k, const Fight& r) {
  const int len = r.won ? r.beaten : r.frames;
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti; MAPPA COMPLETATA! %d dopo), cadute %d (nel vuoto %d, dopo un balzo di Mochi %d), zone rifatte %d, "
         "mappe da capo %d, colpi presi %d (braccia %d, fulmini %d, ghiaccio %d, altro %d); occhio aperto %d volte (chiuso al piu' %d di fila), "
         "braccia %d, fulmini %d, ghiaccio %d, si gonfia %d, raffiche %d%s\n",
         n, chars, k + 1, r.won ? "battuta" : "NON battuta", len, (double)len / 3600.0, r.frames - len, r.deaths, r.falls, r.leap_falls, r.wipes, r.restarts, r.hits,
         r.hit_by[MA_ARMS], r.hit_by[MA_BOLTS], r.hit_by[MA_DEBRIS], r.hits - r.hit_by[MA_ARMS] - r.hit_by[MA_BOLTS] - r.hit_by[MA_DEBRIS], r.eyes,
         r.longest_shut, r.arms, r.bolts, r.debris, r.swells, r.gusts, r.won ? "" : " (limite)");
  fflush(stdout);
}

static void fights(int per, int lag) {
  printf("lotte con i giocatori automatici (ritardo %d fotogrammi sui segni a terra)\n", lag);
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 4, "0125", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 2, "05", 30000 },
                             { 1, "0", 40000 }, { 1, "1", 40000 }, { 1, "2", 40000 }, { 1, "3", 40000 }, { 1, "4", 40000 }, { 1, "5", 40000 } };
  bot_set_lag(g, lag);
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    if (g_only && strcmp(g_only, gr.chars)) continue;
    for (int k = 0; k < per; ++k) {
      open_fight_game(gr.chars, k);
      print_fight(gr.n, gr.chars, k, fight(gr.n, gr.chars, gr.limit, 17 * k));
    }
  }
  bot_set_lag(g, 0);
  game_set_cards_enabled(g, false);
}

// --- hand-made arenas (PUPAZZI_MAPS: they replace giove_boss) ------------------------------------------------------------------

// The tightest arena the rule allows (the void just 3.5 m round B, ground at once beyond it): its body never over the ground.
static const char* const MAP_STRETTA =
  "nome: Prova stretta\nmondo: giove\nstile: macchia\nboss: macchia\n---\n"
  "#########################\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..o.................o..#\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..........OOO..........#\n"
  "#.........OOOOO.........#\n"
  "#........OOOOOOO........#\n"
  "#........OOOBOOO........#\n"
  "#........OOOOOOO........#\n"
  "#.........OOOOO.........#\n"
  "#..........OOO..........#\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..o.................o..#\n"
  "#.......................#\n"
  "#..........12...........#\n"
  "#..........34...........#\n"
  "#########################\n";

// The same with a raised platform (P), blocks (c) and a trampoline (T) within the reach of the arms.
static const char* const MAP_RIALZI =
  "nome: Prova rialzi\nmondo: giove\nstile: macchia\nboss: macchia\n---\n"
  "#########################\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..o.................o..#\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..........OOO..........#\n"
  "#.........OOOOO.........#\n"
  "#....PP..OOOOOOO..cc....#\n"
  "#....PP..OOOBOOO..cc....#\n"
  "#....PP..OOOOOOO..cc....#\n"
  "#.........OOOOO.........#\n"
  "#..........OOO..........#\n"
  "#.......................#\n"
  "#...........T...........#\n"
  "#..o.................o..#\n"
  "#.......................#\n"
  "#..........12...........#\n"
  "#..........34...........#\n"
  "#########################\n";

// The same with an updraft (^) over a pocket of the void, from one side of the ring to the other, both within the reach of the arms.
static const char* const MAP_CORRENTE =
  "nome: Prova corrente\nmondo: giove\nstile: macchia\nboss: macchia\ncorrente: 16 15\n---\n"
  "#########################\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..o.................o..#\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..........OOO..........#\n"
  "#.........OOOOO.........#\n"
  "#........OOOOOOO........#\n"
  "#........OOOBOOO........#\n"
  "#........OOOOOOO........#\n"
  "#.........OOOOO.........#\n"
  "#..........OOO..........#\n"
  "#.......................#\n"
  "#......^..OOO...........#\n"
  "#.......................#\n"
  "#.......................#\n"
  "#..........12...........#\n"
  "#..........34...........#\n"
  "#########################\n";

static void use_custom(const char* text) {
  char path[160];
  snprintf(path, sizeof(path), "%s/giove_boss.txt", save_dir("mappe"));
  FILE* f = fopen(path, "wb");
  if (f) {
    fputs(text, f);
    fclose(f);
  }
  setenv("PUPAZZI_MAPS", save_dir("mappe"), 1);
  maps_init();
}

static void no_custom(void) {
  char path[160];
  snprintf(path, sizeof(path), "%s/giove_boss.txt", save_dir("mappe"));
  unlink(path);
  unsetenv("PUPAZZI_MAPS");
  maps_init();
}

// --- tests -----------------------------------------------------------------------------------------------------------------

TEST_CASE("1) l'arena: un anello di isole attorno al vuoto, la macchia sopra il vuoto in mezzo, niente raffiche sue; gira attorno al mezzo, il "
          "corpo sempre sopra il vuoto; l'occhio chiuso perde i colpi") {
  EXPECT(arena(1, "0"), "l'arena della Grande Macchia Rossa con un eroe");
  const Boss& b = g.boss;
  int bx, bz;
  const bool cell = level_cell(&g.L, b.aim.x, b.aim.z, &bx, &bz) && g.L.cell[bz][bx] == C_PIT;
  int ring = 0;
  for (int k = 0; k < 8; ++k) {
    bool ground = false;
    for (float r = BOSSES[BOSS_MACCHIA].ring; r <= LV_RING_NEAR && !ground; r += 0.25f) {
      const Vec3 p = b.aim + dir_yaw((float)k * D_PI * 0.25f) * r;
      int cx, cz;
      ground = level_cell(&g.L, p.x, p.z, &cx, &cz) && !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
    }
    ring += ground;
  }
  snprintf(buf, sizeof(buf), "la macchia a %.1f %.1f sopra il vuoto %s; l'anello di terra entro %.0f m in %d direzioni su 8; raffiche ogni %d s (prossima %d)",
           (double)b.aim.x, (double)b.aim.z, cell ? "si'" : "NO", (double)LV_RING_NEAR, ring, g.L.gust_every, g.gust_next);
  EXPECT(cell && ring == 8 && g.L.gust_every == 0 && g.gust_next == 0 && g.gust == GUST_NONE, buf);
  // A whole round of its drift (30 s): it moves round the middle, its body always over the void.
  float least = 1e9f, far = 0.0f, turned = 0.0f, prev = yaw_of(b.pos.x - b.aim.x, b.pos.z - b.aim.z);
  for (int t = 0; t < 1800; ++t) {
    step();
    keep_alive();
    quiet();
    least = fminf(least, void_clear(b.pos));
    far = fmaxf(far, dist2d(b.pos, b.aim));
    const float a = yaw_of(b.pos.x - b.aim.x, b.pos.z - b.aim.z);
    turned += fabsf(d_wrap_pi(a - prev));
    prev = a;
  }
  snprintf(buf, sizeof(buf), "in 30 s gira attorno al mezzo del vuoto a %.2f m (%.0f gradi), il suo corpo (%.1f m) sempre ad almeno %.2f m dal terreno (%.2f)",
           (double)far, (double)(turned * 57.3f), (double)SPOT_R, (double)(least - SPOT_R), (double)(PL_R + DRIFT_GAP));
  EXPECT(far > 0.5f && turned > 5.0f && least >= SPOT_R + PL_R + DRIFT_GAP - 0.01f, buf);
  // The eye shut at the start: a hit is lost, its grey number; open, the same hit counts.
  arena(1, "0");
  const float hp0 = g.boss.hp;
  memset(g.ft, 0, sizeof(g.ft));
  damage_boss(g, 100.0f, 0, true);
  int grey = 0;
  for (int i = 0; i < MAX_FLOATS; ++i) grey += g.ft[i].alive && g.ft[i].rgb == 0x9A9A9A;
  const float shut_took = hp0 - g.boss.hp;
  g.boss.shut = 0;
  damage_boss(g, 100.0f, 0, true);
  const float open_took = hp0 - g.boss.hp;
  snprintf(buf, sizeof(buf), "l'occhio chiuso all'inizio (%d): un colpo di 100 toglie %.0f (numeri grigi %d); aperto ne toglie %.0f", g.boss.shut,
           (double)shut_took, grey, (double)open_took);
  EXPECT(shut_took == 0.0f && grey == 1 && open_took == 100.0f, buf);
}

TEST_CASE("2) l'occhio: si apre per 4 s ogni 8-9 s e si sente; nell'ultima fase piu' di rado ma piu' a lungo; i colpi veri passano solo con l'occhio "
          "aperto") {
  int opens = 0, shut_lo = 1 << 30, shut_hi = 0, open_lo = 1 << 30, open_hi = 0;
  for (int stage = 0; stage < 2; ++stage) {
    arena(1, "0");
    if (stage == 1) {
      g.boss.stage = 2;
      g.boss.hp = g.boss.hp_max * 0.2f;
    }
    int run = 0, runs = 0, eyes = 0;
    bool was = g.boss.shut != 0;
    shut_lo = open_lo = 1 << 30;
    shut_hi = open_hi = 0;
    memset(g_snd, 0, sizeof(g_snd));
    for (int t = 0; t < 9000; ++t) {
      step();
      keep_alive();
      quiet();
      g.boss.act = MA_SPIN;                          // (no move: only the eye)
      g.boss.act_t = 0;
      const bool now = g.boss.shut != 0;
      if (now != was) {
        if (runs > 0) {                                // (the first run is the start's)
          if (was) { shut_lo = run < shut_lo ? run : shut_lo; shut_hi = run > shut_hi ? run : shut_hi; }
          else { open_lo = run < open_lo ? run : open_lo; open_hi = run > open_hi ? run : open_hi; }
        }
        if (!now) eyes++;
        runs++;
        run = 0;
      }
      run++;
      was = now;
    }
    if (stage == 0) opens = eyes;
    const int olo = stage ? EYE_OPEN_LAST : EYE_OPEN_T, slo = stage ? EYE_SHUT_LAST_MIN : EYE_SHUT_MIN, shi = stage ? EYE_SHUT_LAST_MAX : EYE_SHUT_MAX;
    snprintf(buf, sizeof(buf), "%s: in 150 s aperto %d volte (suoni dell'occhio %d), aperto da %d a %d fotogrammi (%d), chiuso da %d a %d (%d-%d)",
             stage ? "ultima fase" : "prima fase", eyes, g_snd[SND_SPOT_EYE], open_lo, open_hi, olo, shut_lo, shut_hi, slo, shi);
    EXPECT(eyes >= (stage ? 7 : 9) && g_snd[SND_SPOT_EYE] == eyes && open_lo == olo && open_hi == olo && shut_lo >= slo && shut_hi <= shi && shut_hi > shut_lo, buf);
  }
  snprintf(buf, sizeof(buf), "si apre ogni %.1f-%.1f s per %.1f s; nell'ultima fase ogni %.1f-%.1f s per %.1f s: piu' di rado ma piu' a lungo",
           (double)(EYE_OPEN_T + EYE_SHUT_MIN) / 60.0, (double)(EYE_OPEN_T + EYE_SHUT_MAX) / 60.0, (double)EYE_OPEN_T / 60.0,
           (double)(EYE_OPEN_LAST + EYE_SHUT_LAST_MIN) / 60.0, (double)(EYE_OPEN_LAST + EYE_SHUT_LAST_MAX) / 60.0, (double)EYE_OPEN_LAST / 60.0);
  EXPECT(EYE_OPEN_T == 240 && EYE_OPEN_T + EYE_SHUT_MIN >= 480 && EYE_OPEN_T + EYE_SHUT_MAX <= 600 && EYE_OPEN_LAST > EYE_OPEN_T &&
             EYE_OPEN_LAST + EYE_SHUT_LAST_MIN > EYE_OPEN_T + EYE_SHUT_MAX,
         buf);
  // Astro shooting at it from the ring for 40 s: the health goes down only while the eye is open.
  arena(1, "0");
  Boss& b = g.boss;
  const Vec3 at = on_ring(6.0f, 0.0f);
  float lost_shut = 0.0f, lost_open = 0.0f;
  int grey = 0, white = 0;
  for (int t = 0; t < 2400; ++t) {
    put(0, at);
    keep_alive();
    g.pl[0].invuln = 10;
    for (int k = 0; k < MAX_MARKERS; ++k) g.mk[k].alive = false;
    const float yaw = yaw_of(b.pos.x - at.x, b.pos.z - at.z);
    const float ax = d_sin(yaw), az = d_cos(yaw) * AIM_FORESHORTEN, al = sqrtf(ax * ax + az * az);
    g_pads[0].rx = ax / al;
    g_pads[0].ry = az / al;
    g_pads[0].btn = (uint16_t)(1u << PAD_R);
    g.pl[0].ammo = pl_ammo_max(g.pl[0]);
    const float hp = b.hp;
    memset(g.ft, 0, sizeof(g.ft));
    step();
    const bool shut = b.shut != 0;                       // (the shots hit after the eye opened or shut in this step)
    for (int i = 0; i < MAX_FLOATS; ++i) {
      grey += g.ft[i].alive && g.ft[i].rgb == 0x9A9A9A;
      white += g.ft[i].alive && (g.ft[i].rgb == 0xFFFFFF || g.ft[i].rgb == 0xFFE14D) && g.ft[i].key == 90;
    }
    if (shut) lost_shut += hp - b.hp;
    else lost_open += hp - b.hp;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "Astro spara alla macchia per 40 s: con l'occhio chiuso le toglie %.0f (numeri grigi %d), aperto %.0f (numeri %d); occhio aperto %d "
           "volte in 150 s", (double)lost_shut, grey, (double)lost_open, white, opens);
  EXPECT(lost_shut == 0.0f && grey > 0 && lost_open > 50.0f && white > 0, buf);
}

// Move `act` of the Spot with hero 0 at distance r from it (how 0: standing still; 1: stepping out of the marks as a person does,
// a quarter of a second after they appear, the shortest way out on free ground; 2: outwards, beyond the arms; 3: jumping when the
// arms strike): the hits taken, whether every one came after its mark was full, how many marks at most, whether the hero went
// over a hole.
struct Moved { float hit; bool first, over; int marks; };
static Moved move_scene(int act, int kind, int wind, float r, int how) {
  Moved m = { 0.0f, true, false, 0 };
  arena(2, "01");
  keep_alive();
  g.boss.shut = 0;
  g.boss.check_t = 100000;
  const Vec3 at = how == 2 ? on_ring_out(r, 0.6f, ARM_R + 1.0f) : on_ring(r, 0.6f);
  put(0, at);
  park_others(0, at);
  g.boss.target = 0;
  g.boss.aggro[0] = 1000.0f;
  g.boss_seq = 0;                                      // (the first block of ice at hero 0)
  if (!spot_force_act(g, act)) return m;
  const float yaw = yaw_of(at.x - g.boss.pos.x, at.z - g.boss.pos.z);
  const Vec3 out = dir_yaw(yaw);
  int seen = -1;
  for (int t = 0; t < 300; ++t) {
    bool marked = false;
    int marks = 0;
    for (int i = 0; i < MAX_MARKERS; ++i) {
      marks += g.mk[i].alive && g.mk[i].kind == kind;
      marked |= g.mk[i].alive && g.mk[i].kind == kind && in_mark(g.mk[i], g.pl[0].pos, PL_R);
    }
    m.marks = marks > m.marks ? marks : m.marks;
    if (marked && seen < 0) seen = t;
    memset(&g_pads[0], 0, sizeof(Pad));
    Vec3 d;
    if (how == 1 && way_out(0, 15, &d) > 0) pad_to(0, d.x, d.z);
    if (how == 2 && t < wind - 6) pad_to(0, out.x, out.z);
    // (the jump: up when the arms are 16 frames from striking, R2 held in the air)
    if (how == 3 && g.pl[0].grounded && g.boss.act == MA_ARMS && g.boss.act_t == g.boss.wind - 16) g_pads[0].btn = 1u << PAD_R2;
    if (how == 3 && !g.pl[0].grounded) g_pads[0].btn = 1u << PAD_R2;
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp - 0.01f) {
      m.hit += hp - g.pl[0].hp;
      if (seen < 0 || t - seen < wind - 2) m.first = false;
    }
    m.over |= over_hole(0);
    keep_alive();
    g.boss.check_t = 100000;
    if (g.boss.act == MA_SPIN && t > wind + 70) break;
    if (act == MA_ARMS && how != 0 && g.boss.act != MA_ARMS) break;
    if (act == MA_ARMS && how == 0 && g.boss.stuck_n >= 1) break;   // (standing still: the first step)
  }
  memset(g_pads, 0, sizeof(g_pads));
  return m;
}

TEST_CASE("3) le braccia di tempesta, i fulmini e i blocchi di ghiaccio: segnati prima; chi resta e' colpito, chi esce no (dalle braccia anche "
          "verso fuori, o saltando), nessuno nel vuoto") {
  struct Case { const char* what; int act, kind, wind; float r, hit; };
  const Case CASES[3] = {
    { "le braccia", MA_ARMS, MK_SWEEP, ARM_WIND, 6.5f, ARM_HIT },
    { "i fulmini", MA_BOLTS, MK_LOB, BOLT_WIND, 7.0f, BOLT_HIT },
    { "il ghiaccio", MA_DEBRIS, MK_LOB, (int)(DEBRIS_T * 60.0f), 7.0f, DEBRIS_HIT },
  };
  for (const Case& c : CASES) {
    const Moved stay = move_scene(c.act, c.kind, c.wind, c.r, 0);
    snprintf(buf, sizeof(buf), "%s: %d segni, chi resta prende %.0f (%.0f), solo dopo il segno pieno %s, nel vuoto %s", c.what, stay.marks, (double)stay.hit,
             (double)(c.hit * diff_dmg(g)), stay.first ? "si'" : "NO", stay.over ? "SI'" : "no");
    EXPECT(stay.marks > 0 && stay.hit >= c.hit * diff_dmg(g) - 0.01f && stay.first && !stay.over, buf);
    const Moved left = move_scene(c.act, c.kind, c.wind, c.r, 1);
    snprintf(buf, sizeof(buf), "%s: chi esce a piedi, un quarto di secondo dopo i segni, prende %.0f, nel vuoto %s", c.what, (double)left.hit,
             left.over ? "SI'" : "no");
    EXPECT(left.hit == 0.0f && !left.over, buf);
  }
  const Moved out = move_scene(MA_ARMS, MK_SWEEP, ARM_WIND, 7.6f, 2);
  const Moved jump = move_scene(MA_ARMS, MK_SWEEP, ARM_WIND, 6.5f, 3);
  snprintf(buf, sizeof(buf), "dalle braccia chi va verso fuori, oltre %.1f m, prende %.0f; chi salta quando colpiscono (i piedi sopra %.1f m) %.0f", (double)ARM_R,
           (double)out.hit, (double)ARM_TOP, (double)jump.hit);
  EXPECT(out.hit == 0.0f && jump.hit == 0.0f && !out.over && !jump.over, buf);
}

TEST_CASE("4) le braccia spingono lungo il giro, mai nel vuoto: eroi fermi sull'orlo del vuoto in ogni punto dell'anello") {
  arena(4, "0123");
  // The spots of the ring by the edge of the void (within 1 m of it) with room for a hero, every 15 degrees round the Spot.
  static Vec3 spots[64];
  int ns = 0;
  for (int k = 0; k < 24 && ns < 64; ++k) {
    const Vec3 d = dir_yaw(D_TWO_PI * (float)k / 24.0f);
    for (float r = 3.0f; r < 9.0f; r += 0.1f) {
      const Vec3 p = g.boss.aim + d * r;
      if (!room(p, PL_R + 0.02f)) continue;
      spots[ns++] = p;
      break;
    }
  }
  int hits = 0, falls = 0, along = 0, outward = 0, inward = 0;
  g_falls = 0;
  plat_set_sink(log_sink);
  for (int s = 0; s < ns; s += 4) {
    for (int i = 0; i < 4; ++i) put(i, spots[(s + i * 6) % ns]);
    keep_alive();
    g.boss.target = 0;
    spot_force_act(g, MA_ARMS);
    Vec3 before[MAX_PLAYERS];
    for (int f = 0; f < 300 && g.boss.act == MA_ARMS; ++f) {
      for (int i = 0; i < 4; ++i) before[i] = g.pl[i].pos;
      const Vec3 c = g.boss.check;
      const Hits h = step_hits();
      for (int i = 0; i < 4; ++i) {
        falls += over_hole(i);
        if (!h.blow[i]) continue;
        hits++;
        for (int k = 0; k < 12; ++k) step_hits();     // (where the push carries them)
        const Vec3 d = g.pl[i].pos - before[i];
        const float l = sqrtf(d.x * d.x + d.z * d.z);
        if (l < 0.3f) continue;
        const float a = yaw_of(before[i].x - c.x, before[i].z - c.z);
        const Vec3 t = dir_yaw(a + D_HALF_PI), o = dir_yaw(a);
        const float tk = (d.x * t.x + d.z * t.z) / l, ok = (d.x * o.x + d.z * o.z) / l;
        if (tk > 0.5f) along++;
        else if (ok > 0.5f) outward++;
        if (ok < -0.3f) inward++;
        falls += over_hole(i);
      }
    }
  }
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "%d posti sull'orlo del vuoto, %d colpi delle braccia: spinti lungo il giro %d, verso fuori %d, verso il vuoto %d; nel vuoto %d (dal "
           "registro %d)", ns, hits, along, outward, inward, falls, g_falls);
  EXPECT(ns >= 16 && hits >= 8 && along > outward && inward == 0 && falls == 0 && g_falls == 0, buf);
}

TEST_CASE("5) nessun colpo della macchia senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "5555");                                  // (Nembo: the gusts at 2/3 and 1/3 do not push him into the void)
  put(0, on_ring(5.5f, 0.3f));
  put(1, on_ring(7.0f, 2.6f));
  static Marker before[MAX_MARKERS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[2] = { 0, 0 }, frames = 15000, falls = 0;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    if (f == frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.6f);
    if (f == 2 * frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.3f);
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
    for (int i = 2; i < 4; ++i) {                      // two heroes wander and jump now and then, never into the void
      if (f % 50 == 0) {
        lcg = lcg * 1664525u + 1013904223u;
        const float yaw = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        g_pads[i].lx = d_sin(yaw);
        g_pads[i].ly = d_cos(yaw);
        g_pads[i].btn = (lcg & 3u) == 0u ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
      } else if (f % 50 == 20) {
        g_pads[i].btn = 0;
      }
      // (By the edge of the void: no jumps, and they stop until the next turn. Turning back and forth there, with the camera's span
      // holding them back from the others, they crept into the void on their own; outwards, along a channel, they walked in.)
      const Player& p = g.pl[i];
      if (level_pit_near(&g.L, p.pos.x, p.pos.z, 2.2f)) g_pads[i].btn = 0;
      for (float s = 0.3f; s <= 1.21f; s += 0.3f)
        if (level_pit_near(&g.L, p.pos.x + g_pads[i].lx * s, p.pos.z + g_pads[i].ly * s, PL_R + 0.1f)) g_pads[i].lx = g_pads[i].ly = 0.0f;
    }
    memcpy(before, g.mk, sizeof(before));
    for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    if (g.cards_open) choose_cards();
    if (!g.boss.alive) break;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (over_hole(i) && !falls)
        snprintf(why, sizeof(why), " (nel vuoto G%d al fotogramma %d da %.1f %.1f a %.1f %.1f y %.1f, vivo %d buca %d vita %.0f, macchia: azione %d al %d)",
                 i + 1, f, (double)at[i].x, (double)at[i].z, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, (double)g.pl[i].pos.y, (int)g.pl[i].alive,
                 (int)level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z), (double)g.pl[i].hp, g.boss.act, g.boss.act_t);
      falls += over_hole(i);
      if (g.pl[i].hp >= hp[i] - 0.5f || g.pl[i].hurt != 10) continue;
      hits++;
      bool marked = false;
      for (int k = 0; k < MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[k];
        if (!m.alive || m.t < 30 || !in_mark(m, at[i], PL_R + 0.3f)) continue;
        if (m.kind == MK_LOB || m.kind == MK_SWEEP) {
          marked = true;
          by_kind[m.kind == MK_SWEEP ? 1 : 0]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, macchia: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
      }
    }
    if (falls) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nelle braccia %d, senza segno da mezzo secondo %d%s; nel vuoto %d", hits, frames, by_kind[0],
           by_kind[1], bad, why, falls);
  EXPECT(hits >= 30 && by_kind[0] > 0 && by_kind[1] > 0 && bad == 0 && falls == 0, buf);
}

// Is the middle of the circle m as far from the hero at p as it must be: AIM_OFF, or AIM_OFF_EDGE where it would be over the void?
static bool off_middle(const Marker& m, Vec3 p) {
  const float d = dist2d(m.pos, p);
  const Vec3 q = p + (m.pos - p) * (AIM_OFF / fmaxf(d, 0.01f));
  return fabsf(d - AIM_OFF) < 0.01f || (fabsf(d - AIM_OFF_EDGE) < 0.01f && level_hole_at(&g.L, q.x, q.z));
}

// Does stepping out of the circle m away from its middle lead a hero at p into the open: free ground all the way out of it? (Where
// no direction does, as in a corner of the islands, nothing to ask: true.)
static bool out_to_open(const Marker& m, Vec3 p) {
  bool any = false;
  for (int k = 0; k < 16 && !any; ++k) {
    any = true;
    for (float s = 0.25f; s <= m.r + PL_R && any; s += 0.25f) any = room(p + dir_yaw(D_TWO_PI * (float)k / 16.0f) * s, PL_R);
  }
  if (!any) return true;
  const Vec3 d = v3(p.x - m.pos.x, 0.0f, p.z - m.pos.z);
  const float l = sqrtf(d.x * d.x + d.z * d.z);
  if (l < 0.05f) return false;
  for (float s = 0.25f; s <= m.r + PL_R - l + 0.1f; s += 0.25f)
    if (!room(p + d * (s / l), PL_R)) return false;
  return true;
}

// The spot by the edge of the void nearest to the middle where a hero stands, towards yaw or as near to it as there is one.
static Vec3 by_the_void(float yaw) {
  for (int k = 0; k < 72; ++k) {
    const Vec3 d = dir_yaw(yaw + (float)((k + 1) / 2) * (D_TWO_PI / 72.0f) * ((k & 1) ? 1.0f : -1.0f));
    for (float r = 3.0f; r < 9.0f; r += 0.1f)
      if (room(g.boss.aim + d * r, PL_R + 0.02f)) return g.boss.aim + d * r;
  }
  return g.boss.aim + dir_yaw(yaw) * 6.0f;
}

TEST_CASE("6) il cerchio sotto un eroe e' 0,3 m fuori centro (0,1 se il mezzo finirebbe sopra il vuoto), dalla parte opposta al largo: chi esce dal cerchio allontanandosi dal suo mezzo va verso il "
          "largo (fermi sull'orlo del vuoto, mai sopra il vuoto; e mentre camminano)") {
  arena(2, "01");
  int still = 0, off_ok = 0, over = 0, open = 0, moving = 0, moving_off = 0, moving_open = 0;
  for (int k = 0; k < 16; ++k) {
    const float yaw = D_TWO_PI * (float)k / 16.0f;
    const Vec3 at = by_the_void(yaw);
    put(0, at);
    park_others(0, at);
    quiet();
    spot_force_act(g, MA_BOLTS);
    const Marker* m = newest(MK_LOB);
    if (!m) continue;
    still++;
    off_ok += off_middle(*m, at);
    over += level_hole_at(&g.L, m->pos.x, m->pos.z);
    open += out_to_open(*m, at);
    // Walking along the ring: the same.
    quiet();
    put(0, on_ring(6.5f, yaw));
    const Vec3 t = dir_yaw(yaw + D_HALF_PI);
    for (int f = 0; f < 12; ++f) {
      pad_to(0, t.x, t.z);
      step();
      keep_alive();
    }
    quiet();
    spot_force_act(g, MA_BOLTS);
    const Marker* w = newest(MK_LOB);
    memset(g_pads, 0, sizeof(g_pads));
    if (!w) continue;
    moving++;
    moving_off += off_middle(*w, g.pl[0].pos);
    moving_open += out_to_open(*w, g.pl[0].pos);
  }
  snprintf(buf, sizeof(buf), "fermi sull'orlo del vuoto: %d cerchi, fuori centro %d, sopra il vuoto %d, uscendo dal mezzo verso il largo %d; mentre camminano: "
           "%d cerchi, fuori centro %d, verso il largo %d", still, off_ok, over, open, moving, moving_off, moving_open);
  EXPECT(still == 16 && off_ok == still && over == 0 && open == still && moving == 16 && moving_off == moving && moving_open == moving, buf);
}

// Two heroes who play like a careful person: they stroll round the arena and, `lag` frames after a mark appears under them, walk the
// shortest way out of it (way_out; with `jump` they also jump over the arms they are still in when those strike), the Spot in stage st for `frames` frames, no gust (the swell is another case):
// hits, moves, marks they had to leave, the times there was no straight way out, falls.
struct Careful { int hits, by[MA_COUNT], left, closed, falls, moves; char first[160]; };
static Careful careful(const char* chars, int st, int lag, int frames, bool jump = false) {
  Careful r;
  memset(&r, 0, sizeof(r));
  arena(2, chars);
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(7.0f, 2.6f));
  uint32_t lcg = 777u + (uint32_t)st;
  float yaw[2] = { 0.0f, 0.0f };
  bool was_in[2] = { false, false };
  int prev = -1;
  for (int f = 0; f < frames; ++f) {
    g.boss.stage = g.boss_thirds = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
    keep_alive();
    for (int i = 0; i < 2; ++i) {
      memset(&g_pads[i], 0, sizeof(Pad));
      const Player& p = g.pl[i];
      Vec3 d = v3(0, 0, 0);
      const int w = way_out(i, lag, &d);
      r.closed += w < 0;
      r.left += w != 0 && !was_in[i];
      was_in[i] = w != 0;
      if (w > 0) pad_to(i, d.x, d.z);
      if (jump && w != 0 && g.boss.act == MA_ARMS && g.boss.act_t >= g.boss.wind - 18) g_pads[i].btn = 1u << PAD_R2;
      if (w != 0) continue;
      if (f % 45 == 0) {                               // (a stroll: a new direction now and then, towards 6 m from it, on free ground out of the marks)
        lcg = lcg * 1664525u + 1013904223u;
        yaw[i] = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
      }
      const float dist = dist2d(p.pos, g.boss.pos), k = clampf((6.0f - dist) * 0.25f, -1.0f, 1.0f);
      Vec3 q = dir_yaw(yaw[i]) + normalize(v3(p.pos.x - g.boss.pos.x, 0.0f, p.pos.z - g.boss.pos.z)) * k;
      const float ql = fmaxf(0.01f, sqrtf(q.x * q.x + q.z * q.z));
      q = q * (1.0f / ql);
      bool ok = f % 90 < 60;                           // (and it stops now and then)
      for (float s = 0.2f; s < 1.0f && ok; s += 0.2f) ok = room(p.pos + q * s, PL_R + 0.1f) && !in_marks(p.pos + q * s, PL_R + 0.1f, lag);
      if (ok) pad_to(i, 0.6f * q.x, 0.6f * q.z);
      if (ok) g_pads[i].lx *= 0.6f, g_pads[i].ly *= 0.6f;
    }
    if (g.boss.act != prev) r.moves += g.boss.act == MA_ARMS || g.boss.act == MA_BOLTS || g.boss.act == MA_DEBRIS;
    prev = g.boss.act;
    const Vec3 at[2] = { g.pl[0].pos, g.pl[1].pos };
    const Hits h = step_hits();
    for (int i = 0; i < 2; ++i) {
      r.falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
      if (!h.blow[i]) continue;
      if (!r.hits)
        snprintf(r.first, sizeof(r.first), " (il primo G%d a %.1f %.1f al fotogramma %d, azione %d al %d)", i + 1, (double)at[i].x, (double)at[i].z, f, g.boss.act,
                 g.boss.act_t);
      r.hits++;
      if (g.boss.act >= 0 && g.boss.act < MA_COUNT) r.by[g.boss.act]++;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return r;
}

TEST_CASE("6b) nessun danno inevitabile: due eroi che passeggiano nell'arena e 0,3 s dopo che un segno compare ne escono per la via piu' corta, saltando le "
          "braccia se non fanno in tempo, non prendono nemmeno un colpo; solo a piedi, partendo dopo 0,2 s, meno di uno ogni 100 segni") {
  for (int st = 0; st < 3; ++st) {
    const Careful r = careful("05", st, 18, 12000, true), w = careful("05", st, 12, 12000);
    snprintf(buf, sizeof(buf), "fase %d, %d mosse in 200 s: usciti da %d segni, colpi presi %d (braccia %d, fulmini %d, ghiaccio %d)%s, nel vuoto %d; solo a piedi "
             "da %d segni, colpi presi %d (braccia %d, fulmini %d, ghiaccio %d), nel vuoto %d", st + 1, r.moves, r.left, r.hits, r.by[MA_ARMS], r.by[MA_BOLTS],
             r.by[MA_DEBRIS], r.first, r.falls, w.left, w.hits, w.by[MA_ARMS], w.by[MA_BOLTS], w.by[MA_DEBRIS], w.falls);
    EXPECT(r.moves >= 40 && r.left >= 60 && r.hits == 0 && r.falls == 0 && w.left >= 60 && w.hits * 100 < w.left && w.falls == 0, buf);
  }
  if (g_trace > 0)                                     // (--traccia: how much later one can start)
    for (int lag = 0; lag <= 30; lag += 6)
      for (int k = 0; k < 6; ++k) {
        const Careful r = careful("05", k % 3, lag, 12000, k > 2);
        printf("    %s, ritardo %d, fase %d: segni %d, colpi %d (braccia %d, fulmini %d, ghiaccio %d), senza via dritta %d%s\n",
               k > 2 ? "anche saltando" : "a piedi", lag, k % 3 + 1, r.left, r.hits, r.by[MA_ARMS], r.by[MA_BOLTS], r.by[MA_DEBRIS], r.closed, r.first);
      }
}

TEST_CASE("7) il vortice tira piano verso la macchia, mai nel vuoto, di piu' nell'ultima fase; controvento si esce; al riparo di una raffica non tira") {
  float pulled[2] = { 0.0f, 0.0f };
  bool over = false;
  float least_edge = 1e9f;
  for (int stage = 0; stage < 2; ++stage) {
    EXPECT(arena(1, "0"), "l'arena con un eroe");
    if (stage) {
      g.boss.stage = 2;
      g.boss.hp = g.boss.hp_max * 0.2f;
    }
    for (int k = 0; k < 8; ++k) {                      // eight spots round the ring, standing still 10 s each
      const Vec3 at = on_ring(6.5f, D_TWO_PI * (float)k / 8.0f);
      put(0, at);
      for (int t = 0; t < 600; ++t) {
        step();
        keep_alive();
        quiet();
        g.boss.act = MA_SPIN;
        g.boss.act_t = 0;
        over |= over_hole(0);
        for (float a = 0.0f; a < D_TWO_PI; a += 0.4f)
          for (float s = 0.0f; s < 1.0f; s += 0.05f)
            if (level_hole_at(&g.L, g.pl[0].pos.x + d_sin(a) * s, g.pl[0].pos.z + d_cos(a) * s)) least_edge = fminf(least_edge, s);
        if (t == 30) pulled[stage] += dist2d(at, g.boss.pos) - dist2d(g.pl[0].pos, g.boss.pos);   // (in the first half second)
      }
    }
  }
  // Walking out, away from it: the hero gets away.
  const Vec3 out = normalize(v3(g.pl[0].pos.x - g.boss.pos.x, 0.0f, g.pl[0].pos.z - g.boss.pos.z));
  const float d0 = dist2d(g.pl[0].pos, g.boss.pos);
  for (int t = 0; t < 40; ++t) {
    pad_to(0, out.x, out.z);
    step();
    keep_alive();
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float d1 = dist2d(g.pl[0].pos, g.boss.pos);
  snprintf(buf, sizeof(buf), "fermi 10 s in otto punti dell'anello: nel primo mezzo secondo tirati in tutto di %.1f m (%.1f), nell'ultima fase di %.1f m (%.1f); "
           "mai nel vuoto %s (al piu' vicino a %.2f m dall'orlo); camminando via in 2/3 di secondo da %.1f a %.1f m", (double)pulled[0],
           (double)(4.0f * SPOT_PULL_V), (double)pulled[1], (double)(4.0f * SPOT_PULL_V_LAST), over ? "NO" : "si'", (double)least_edge, (double)d0, (double)d1);
  EXPECT(pulled[0] > 4.0f * SPOT_PULL_V * 0.9f && pulled[1] > 4.0f * SPOT_PULL_V_LAST * 0.9f && !over && least_edge > 0.2f && d1 > d0 + 1.5f, buf);
  // A gust: in its lee nothing pulls; out of it the vortex pulls (and the wind pushes).
  arena(1, "0");
  gust_call(g, 600);
  for (int t = 0; t < 400 && g.gust == GUST_NONE; ++t) {
    step();
    keep_alive();
    quiet();
  }
  Vec3 lee = v3(0, 0, 0);
  bool found = false;
  for (int cz = 0; cz < g.L.H && !found; ++cz)
    for (int cx = 0; cx < g.L.W && !found; ++cx) {
      const Vec3 c = cell_center(&g.L, cx, cz);
      const float d = dist2d(c, g.boss.pos);
      if (d < 4.0f || d > SPOT_PULL_R - 1.0f || !room(c, PL_R + 0.1f) || !gust_lee_at(g, c.x, c.z)) continue;
      lee = c;
      found = true;
    }
  put(0, lee);
  float pull = 0.0f;
  for (int t = 0; t < 60; ++t) {
    step();
    keep_alive();
    quiet();
    g.boss.act = MA_SPIN;
    g.boss.act_t = 0;
    pull += g.pl[0].pull_x != 0.0f || g.pl[0].pull_z != 0.0f;
  }
  snprintf(buf, sizeof(buf), "nella raffica, al riparo (trovato %s) a %.1f m dalla macchia: tirato in %.0f fotogrammi su 60, spostato di %.2f m", found ? "si'" : "NO",
           (double)dist2d(lee, g.boss.pos), (double)pull, (double)dist2d(lee, g.pl[0].pos));
  EXPECT(found && pull == 0.0f && dist2d(lee, g.pl[0].pos) < 0.05f, buf);
}

// Steps until the Spot is in a move of its own again (not the pause, the swell or the wait): at most `limit`; with cards, every
// choice taken. Returns the frames.
static int until_move(int limit) {
  int f = 0;
  for (; f < limit; ++f) {
    step();
    keep_alive();
    if (g.cards_open) choose_cards();
    const int a = g.boss.act;
    if (a == MA_ARMS || a == MA_BOLTS || a == MA_DEBRIS) break;
  }
  return f;
}

TEST_CASE("8) a 2/3 e a 1/3: prima le carte, poi LA MACCHIA ROSSA SI GONFIA! e la raffica nell'arena, nessuna mossa finche' soffia, poi piu' veloce; "
          "due terzi in una volta: due scelte e una raffica; la seconda chiamata allunga la raffica in corso") {
  // (Two Nembos: the gusts do not push them into the void while they stand there.)
  game_set_cards_enabled(g, false);
  arena(2, "55");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  bool ok[2] = { false, false };
  char seen[2][400] = { "", "" };
  for (int k = 0; k < 2; ++k) {
    put(0, on_ring(6.0f, 0.0f));
    put(1, on_ring(6.0f, D_PI));
    keep_alive();
    quiet();
    b.hp = b.hp_max * (k == 0 ? 0.6f : 0.3f);
    b.act = MA_SPIN;
    b.act_t = b.wind;
    const int cards0 = __builtin_popcountll(g.pl[0].cards);
    bool cards = false, swell = false, msg = false, warn = false, blow = false, moved = false;
    int blow_t = 0, after = -1;
    for (int t = 0; t < 1500; ++t) {
      step();
      keep_alive();
      quiet();
      for (int i = 0; i < 2; ++i) put(i, g.pl[i].pos);
      if (g.cards_open) {
        cards = true;
        choose_cards();
      }
      swell |= b.act == MA_SWELL;
      msg |= strstr(g.msg, "LA MACCHIA ROSSA SI GONFIA!") != 0;
      warn |= g.gust == GUST_WARN && !strcmp(g.msg, "ARRIVA UNA RAFFICA!");
      if (g.gust == GUST_BLOW) blow_t++;
      blow |= g.gust == GUST_BLOW;
      if (swell && (g.gust != GUST_NONE || b.direct) && (b.act == MA_ARMS || b.act == MA_BOLTS || b.act == MA_DEBRIS)) moved = true;
      if (blow && g.gust == GUST_NONE && after < 0) {
        after = until_move(400);
        break;
      }
    }
    ok[k] = cards && __builtin_popcountll(g.pl[0].cards) == cards0 + 1 && swell && msg && warn && blow && !moved && blow_t >= SWELL_GUST - 2 &&
            b.stage == k + 1 && after >= 0 && after < 200;
    snprintf(seen[k], sizeof(seen[k]), "sotto %s: carte %s, si gonfia %s, il messaggio %s, la raffica annunciata %s e poi soffia %s per %d fotogrammi, mosse "
             "intanto %s, fase %d, la mossa dopo %d fotogrammi dalla fine della raffica",
             k ? "1/3" : "2/3", cards ? "si'" : "NO", swell ? "si'" : "NO", msg ? "si'" : "NO", warn ? "si'" : "NO", blow ? "si'" : "NO", blow_t,
             moved ? "SI'" : "no", b.stage + 1, after);
    EXPECT(ok[k], seen[k]);
  }
  // Two thirds at once: two choices, one swell, one gust.
  game_set_cards_enabled(g, false);
  arena(2, "55");
  game_set_cards_enabled(g, true);
  b.hp = b.hp_max * 0.3f;
  b.act = MA_SPIN;
  b.act_t = b.wind;
  const unsigned seq0 = g.cards_seq;
  int swells = 0, gusts = 0, prev_gust = GUST_NONE, prev_act = b.act;
  for (int t = 0; t < 1500; ++t) {
    step();
    keep_alive();
    quiet();
    if (g.cards_open) choose_cards();
    swells += b.act == MA_SWELL && prev_act != MA_SWELL;
    prev_act = b.act;
    gusts += g.gust == GUST_WARN && prev_gust != GUST_WARN;
    prev_gust = g.gust;
  }
  const int choices = (int)(g.cards_seq - seq0);
  snprintf(buf, sizeof(buf), "due terzi in una volta: %d scelte, si gonfia %d volta, %d raffica, fase %d (cadute %d)", choices, swells, gusts, b.stage + 1, g.deaths);
  EXPECT(choices == 2 && swells == 1 && gusts == 1 && b.stage == 2 && g.deaths == 0, buf);
  game_set_cards_enabled(g, false);
  // The second third lost while the gust of the first one is announced, or blowing: the same gust (never lost, never a second
  // announcement), blowing at least SWELL_GUST frames from the second call on.
  for (int when = 0; when < 2; ++when) {
    arena(2, "55");
    b.hp = b.hp_max * 0.6f;
    b.act = MA_SPIN;
    b.act_t = b.wind;
    int announced = 0, blown = 0, swells2 = 0, prev2 = GUST_NONE, prev_a = b.act, second_at = -1, last_blow = -1;
    bool hit_second = false;
    for (int t = 0; t < 2000; ++t) {
      step();
      keep_alive();
      quiet();
      if (!hit_second && g.gust == (when ? GUST_BLOW : GUST_WARN) && g.gust_t > 20) {
        b.hp = b.hp_max * 0.3f;
        b.act = MA_SPIN;
        b.act_t = b.wind;
        hit_second = true;
      }
      if (b.act == MA_SWELL && prev_a != MA_SWELL && ++swells2 == 2) second_at = t;
      prev_a = b.act;
      announced += g.gust == GUST_WARN && prev2 != GUST_WARN;
      blown += g.gust == GUST_BLOW;
      if (g.gust == GUST_BLOW) last_blow = t;
      prev2 = g.gust;
    }
    snprintf(buf, sizeof(buf), "la seconda volta %s della prima raffica: si gonfia %d volte, %d annuncio, il vento soffia %d fotogrammi, fino a %d fotogrammi dopo la "
             "seconda chiamata (almeno %d)", when ? "mentre soffia" : "durante l'annuncio", swells2, announced, blown, last_blow - second_at, SWELL_GUST);
    EXPECT(hit_second && swells2 == 2 && announced == 1 && second_at > 0 && last_blow - second_at >= SWELL_GUST - 1 && (when == 0 || blown > SWELL_GUST + 20),
           buf);
  }
}

TEST_CASE("9) piu' veloce a ogni fase: gira piu' svelta, riposa meno, piu' blocchi e piu' fulmini; nell'ultima fase tre braccia") {
  int arms[3] = { 0, 0, 0 }, blocks[3] = { 0, 0, 0 }, volleys[3] = { 0, 0, 0 };
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    put(0, on_ring(6.0f, 0.0f));
    put(1, on_ring(6.5f, 2.0f));
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
    g.boss_thirds = st;
    spot_force_act(g, MA_ARMS);
    arms[st] = g.boss.shots;
    quiet();
    spot_force_act(g, MA_DEBRIS);
    blocks[st] = g.boss.shots;
    quiet();
    spot_force_act(g, MA_BOLTS);
    volleys[st] = g.boss.shots;
  }
  snprintf(buf, sizeof(buf), "braccia %d, %d, %d; blocchi di ghiaccio %d, %d, %d; volte dei fulmini %d, %d, %d", arms[0], arms[1], arms[2], blocks[0], blocks[1],
           blocks[2], volleys[0], volleys[1], volleys[2]);
  EXPECT(arms[0] == 2 && arms[1] == 2 && arms[2] == 3 && blocks[2] > blocks[1] && blocks[1] > blocks[0] && volleys[2] >= volleys[1] && volleys[1] > volleys[0], buf);
}

TEST_CASE("10) mai bloccata: 20000 fotogrammi con due eroi automatici, sempre sopra il vuoto, una mossa dopo l'altra; non comincia una mossa mentre un "
          "eroe e' in aria, al piu' 2,5 s e poi solo verso chi e' a terra") {
  EXPECT(arena(2, "03"), "l'arena con due eroi");
  bot_reset(g);
  int moves[MA_COUNT] = { 0 }, same = 0, longest = 0, prev = -1, off = 0;
  g_falls = 0;
  plat_set_sink(log_sink);
  for (int t = 0; t < 20000 && g.boss.alive; ++t) {
    game_bot_pads(g, g_pads, 2);
    step();
    keep_alive();
    if (g.boss.hp < g.boss.hp_max * 0.4f) g.boss.hp = g.boss.hp_max * 0.4f;   // it lives on, through the phases
    if (g.boss.act != prev && g.boss.act >= 0 && g.boss.act < MA_COUNT) moves[g.boss.act]++;
    same = g.boss.act == prev ? same + 1 : 0;
    longest = same > longest ? same : longest;
    prev = g.boss.act;
    off += dist2d(g.boss.pos, g.boss.aim) > g.boss.lane + 0.01f || void_clear(g.boss.pos) < SPOT_R + PL_R;
  }
  memset(g_pads, 0, sizeof(g_pads));
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "braccia %d, fulmini %d, ghiaccio %d, gonfiate %d; la stessa mossa al piu' %d fotogrammi di fila; fuori dal suo giro sopra il vuoto %d; "
           "cadute nel vuoto %d", moves[MA_ARMS], moves[MA_BOLTS], moves[MA_DEBRIS], moves[MA_SWELL], longest, off, g_falls);
  EXPECT(moves[MA_ARMS] >= 5 && moves[MA_BOLTS] >= 5 && moves[MA_DEBRIS] >= 5 && moves[MA_SWELL] == 1 && longest < 900 && off == 0 && g_falls == 0, buf);
  // Hero 1 kept up in the air (as if thrown): no move for AIR_WAIT_MAX frames, then only at hero 0, never the arms, and never a
  // mark under hero 1.
  arena(2, "01");
  put(0, on_ring(6.0f, 0.0f));
  put(1, on_ring(6.5f, D_PI));
  Boss& b = g.boss;
  b.act = MA_SPIN;
  b.act_t = b.wind = 1;
  int waited = 0, began = -1, arms_air = 0, under_1 = 0;
  for (int t = 0; t < 1200; ++t) {
    g.pl[1].tramp_t = 1;                                 // (it never lands)
    g.pl[1].grounded = false;
    g.pl[1].pos.y = 1.0f;
    g.pl[1].vy = 0.0f;
    keep_alive();
    step();
    if (began < 0 && (b.act == MA_ARMS || b.act == MA_BOLTS || b.act == MA_DEBRIS)) began = t;
    if (began < 0 && b.act == MA_SPIN && b.act_t >= b.wind) waited++;
    arms_air += b.act == MA_ARMS;
    for (int k = 0; k < MAX_MARKERS; ++k) under_1 += g.mk[k].alive && g.mk[k].t == 0 && dist2d(g.mk[k].pos, g.pl[1].pos) < g.mk[k].r + PL_R && g.mk[k].kind == MK_LOB;
  }
  g.pl[1].tramp_t = 0;
  snprintf(buf, sizeof(buf), "con un eroe sempre in aria aspetta %d fotogrammi (al piu' %d), poi comincia al fotogramma %d; braccia intanto %d, segni sotto chi e' in "
           "aria %d", waited, AIR_WAIT_MAX, began, arms_air, under_1);
  EXPECT(waited >= AIR_WAIT_MAX - 2 && waited <= AIR_WAIT_MAX + 2 && began > 0 && arms_air == 0 && under_1 == 0, buf);
}

TEST_CASE("11) nell'arena piu' stretta che la regola permette (il vuoto solo per 3,5 m) il suo corpo non sta mai sopra il terreno; un'arena senza "
          "l'anello attorno e' rifiutata") {
  use_custom(MAP_STRETTA);
  const bool in = arena(2, "01") && !strcmp(g.L.name, "Prova stretta");
  float least = 1e9f;
  int touched = 0;
  for (int t = 0; t < 3000; ++t) {
    for (int i = 0; i < 2; ++i) {                      // (on the edge of the void, going round)
      const float yaw = (float)t * 0.01f + D_PI * (float)i;
      for (float r = 2.5f; r < 6.0f; r += 0.05f) {
        const Vec3 p = g.boss.aim + dir_yaw(yaw) * r;
        if (room(p, PL_R - 0.05f)) {
          if (t % 30 == 0) put(i, p);
          break;
        }
      }
    }
    step();
    keep_alive();
    least = fminf(least, void_clear(g.boss.pos));
    for (int i = 0; i < 2; ++i) touched += dist2d(g.pl[i].pos, g.boss.pos) < SPOT_R + PL_R - 0.01f;
  }
  no_custom();
  snprintf(buf, sizeof(buf), "l'arena stretta %s: gira a %.2f m dal mezzo, il corpo ad almeno %.2f m dal terreno, eroi dentro il suo corpo %d", in ? "presa" : "NON presa",
           (double)g.boss.lane, (double)(least - SPOT_R), touched);
  EXPECT(in && least >= SPOT_R + 0.01f && touched == 0, buf);
  static Level lv;
  char err[300] = "";
  static const char* const NO_RING =
    "nome: Prova senza anello\nmondo: giove\nstile: macchia\nboss: macchia\n---\n"
    "###############\n#.............#\n#.....OOO.....#\n#....OOOOO....#\n#....OOBOO....#\n#....OOOOO....#\n#.....OOO.....#\n#.............#\n#.............#\n"
    "#.............#\n#......12.....#\n#......34.....#\n###############\n";
  const bool ok = level_parse(&lv, NO_RING, err, sizeof(err));
  snprintf(buf, sizeof(buf), "un'arena con il vuoto troppo stretto attorno a B rifiutata (%s: \"%s\")", ok ? "NO" : "si'", err);
  EXPECT(!ok && strstr(err, "vuoto"), buf);
}

TEST_CASE("11b) i colpi arrivano anche su chi sta su una piattaforma o su un blocco; chi e' lanciato in aria da una pedana e non puo' scansarsi no") {
  use_custom(MAP_RIALZI);
  const bool in = arena(2, "01") && !strcmp(g.L.name, "Prova rialzi");
  static const struct { const char* what; int cell; float top; } ON[2] = { { "una piattaforma", C_PLATFORM, PLAT_H }, { "un blocco", C_CRATE, CRATE_H } };
  static const int ACTS[3] = { MA_ARMS, MA_BOLTS, MA_DEBRIS };
  for (const auto& on : ON) {
    int hit[3] = { 0, 0, 0 }, away[3] = { 0, 0, 0 };
    float high = 1e9f;
    for (int a = 0; a < 3; ++a)
      for (int how = 0; how < 2; ++how) {              // (standing still; stepping out of the marks as in case 6b, off the platform too)
        arena(2, "01");
        Vec3 at = v3(0, 0, 0);
        for (int cz = 0; cz < g.L.H; ++cz)
          for (int cx = 0; cx < g.L.W; ++cx)
            if (g.L.cell[cz][cx] == on.cell && g.L.cell[cz - 1][cx] == on.cell && g.L.cell[cz + 1][cx] == on.cell) at = cell_center(&g.L, cx, cz);
        put(0, at);
        park_others(0, at);
        g.pl[0].pos.y = on.top;
        g.boss.shut = 0;
        g.boss.target = 0;
        g.boss.aggro[0] = 1000.0f;
        step();
        high = fminf(high, g.pl[0].pos.y);
        spot_force_act(g, ACTS[a]);
        for (int t = 0, after = 0; t < 200 && after < 5; ++t) {
          after = g.boss.act == ACTS[a] ? 0 : after + 1;
          memset(&g_pads[0], 0, sizeof(Pad));
          Vec3 d;
          if (how && way_out(0, 12, &d) > 0) pad_to(0, d.x, d.z);
          const Hits h = step_hits();
          (how ? away[a] : hit[a]) += h.blow[0];
        }
      }
    snprintf(buf, sizeof(buf), "%s sopra %s (%s, i piedi a %.1f m) colpito da: braccia %d, fulmini %d, ghiaccio %d; se esce dai segni: %d, %d, %d", "chi sta fermo",
             on.what, in ? "arena presa" : "arena NON presa", (double)high, hit[0], hit[1], hit[2], away[0], away[1], away[2]);
    EXPECT(in && high > on.top - 0.01f && hit[0] > 0 && hit[1] > 0 && hit[2] > 0 && away[0] + away[1] + away[2] == 0, buf);
  }
  // Thrown (by a trampoline: in the air without control, then a moment on the ground) when the arms and the lightning strike.
  int thrown_hits = 0, strikes = 0;
  for (int a = 0; a < 2; ++a)
    for (int air = 0; air < 2; ++air) {
      arena(2, "01");
      const Vec3 at = on_ring(6.0f, 0.4f);
      put(0, at);
      park_others(0, at);
      g.boss.target = 0;
      g.boss.aggro[0] = 1000.0f;
      spot_force_act(g, ACTS[a]);
      step(g.boss.wind - 1);
      put(0, at);
      g.pl[0].tramp_t = air ? 1 : -10;
      g.pl[0].grounded = !air;
      g.pl[0].pos.y = air ? 0.3f : 0.0f;
      g.pl[0].vy = 0.0f;
      const int act0 = g.boss.act_t;
      const Hits h = step_hits();
      strikes += g.boss.act_t < act0 || g.boss.act == MA_SPIN;
      thrown_hits += h.blow[0];
    }
  no_custom();
  snprintf(buf, sizeof(buf), "lanciato in aria o appena atterrato quando colpiscono braccia e fulmini (%d volte): colpito %d", strikes, thrown_hits);
  EXPECT(strikes == 4 && thrown_hits == 0, buf);
}

TEST_CASE("11c) chi vola in una corrente ascensionale durante una mossa della macchia (in ogni momento) atterra con il tempo di uscire dai segni") {
  use_custom(MAP_CORRENTE);
  const bool in = arena(2, "01") && !strcmp(g.L.name, "Prova corrente") && g.L.ndrafts == 1;
  static const int ACTS[3] = { MA_ARMS, MA_BOLTS, MA_DEBRIS };
  int flights = 0, hits = 0, falls = 0, marked = 0, least = 1 << 30, moves = 0;
  Vec3 from = v3(0, 0, 0);
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx)
      if (g.L.draft_at[cz][cx]) from = cell_center(&g.L, cx, cz);
  for (int a = 0; a < 3 && in; ++a)
    for (int start = 0; start < 220; start += 5) {
      arena(2, "01");
      g.boss.stage = g.boss_thirds = 2;
      g.boss.hp = g.boss.hp_max * 0.3f;
      put(0, on_ring(6.0f, D_PI));
      put(1, on_ring(7.0f, 0.5f * D_PI));
      for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
      g.boss.target = 1;
      spot_force_act(g, ACTS[a]);
      step(start);
      if (g.boss.act != ACTS[a]) continue;             // (over before)
      put(1, from);
      int landed = -1;
      flights++;
      for (int t = 0; t < 200; ++t) {
        memset(&g_pads[1], 0, sizeof(Pad));
        if (g.pl[1].draft == 0 && landed < 0 && t > 2) {
          landed = t;
          for (int k = 0; k < MAX_MARKERS; ++k)
            if (to_come(g.mk[k], 0) && in_mark(g.mk[k], g.pl[1].pos, PL_R)) {
              const int left = (g.mk[k].fire_at > 0 ? g.mk[k].fire_at : g.mk[k].life) - g.mk[k].t;
              marked++;
              least = left < least ? left : least;
            }
        }
        // (0.2 s after landing, out of the marks on foot, over the arms with a jump)
        Vec3 d;
        const int w = landed >= 0 && t >= landed + 12 ? way_out(1, 12, &d) : 0;
        if (w > 0) pad_to(1, d.x, d.z);
        if (w != 0 && g.boss.act == MA_ARMS && g.boss.act_t >= g.boss.wind - 18) g_pads[1].btn = 1u << PAD_R2;
        const int act0 = g.boss.act;
        const Hits h = step_hits();
        moves += act0 == MA_SPIN && g.boss.act != MA_SPIN && g.pl[1].draft != 0;
        hits += h.blow[1];
        falls += level_hole_at(&g.L, g.pl[1].pos.x, g.pl[1].pos.z) && g.pl[1].draft == 0;
      }
    }
  memset(g_pads, 0, sizeof(g_pads));
  no_custom();
  snprintf(buf, sizeof(buf), "arena %s, %d voli presi durante una mossa: atterrati in un segno %d volte (il colpo almeno %d fotogrammi dopo), colpiti %d, nel vuoto %d; "
           "mosse cominciate con l'eroe in volo %d", in ? "presa" : "NON presa", flights, marked, marked ? least : -1, hits, falls, moves);
  EXPECT(in && flights >= 60 && hits == 0 && falls == 0 && moves == 0, buf);
}

TEST_CASE("12) i giocatori automatici la battono: in 4, in 2 e da soli, anche con Nembo, in un tempo vicino a quello del messaggero") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 6 * 3600 }, { 4, "0125", 6 * 3600 }, { 2, "01", 7 * 3600 }, { 2, "05", 7 * 3600 }, { 1, "0", 8 * 3600 },
                             { 1, "5", 8 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_fight_game(gr.chars, 0);
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    const float longest = gr.n == 1 ? 3.6f : 2.8f;       // (minutes)
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti, tra 1,4 e %.1f; il messaggero 1,7-2,6; MAPPA COMPLETATA! %d "
             "dopo), colpi presi %d, cadute %d (nel vuoto %d, dopo un balzo di Mochi %d); occhio aperto %d volte, braccia %d, fulmini %d, ghiaccio %d, si gonfia %d, raffiche %d", gr.n,
             gr.chars, r.won ? "battuta" : "NON battuta", r.beaten, (double)r.beaten / 3600.0, (double)longest, r.frames - r.beaten, r.hits, r.deaths, r.falls, r.leap_falls, r.eyes, r.arms,
             r.bolts, r.debris, r.swells, r.gusts);
    EXPECT(r.won && r.restarts == 0 && r.falls == r.leap_falls && r.beaten >= 3600 * 14 / 10 && (float)r.beaten <= 3600.0f * longest &&
               r.frames - r.beaten == BOSSES[BOSS_MACCHIA].done_wait && r.swells == 2 && r.gusts >= 2 && r.arms > 0 && r.bolts > 0 && r.debris > 0,
           buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("13) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  put(0, on_ring(6.0f, 0.0f));
  int f = 0;
  for (; f < 8 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 6 * 3600, buf);
}

TEST_CASE("14) la stessa lotta due volte, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "025");
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 8000; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 3);
      game_update(g, pads);
      x = (x ^ game_state_hash(g)) * 1099511628211ull;
    }
    h[run] = x;
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "8000 fotogrammi con 3 giocatori automatici (Nembo compreso) e le carte: impronte %016llx e %016llx", (unsigned long long)h[0],
           (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// The Spot beaten in this step (its health to zero), then the steps until "MAPPA COMPLETATA!" (at most `limit`): the big message
// and its small line right after the defeat, in how many steps its message was on the screen before the end of the map, the
// steps after the defeat with a gust, the damage the heroes took and how far they moved after the step of the defeat.
struct Beaten { int done_at, msg_frames, gust_frames, dead_t; float hurt, moved; char big[160], small[224], last[160]; };
static Beaten beat_now(int limit) {
  Beaten r;
  memset(&r, 0, sizeof(r));
  r.done_at = -1;
  g.spawn_wait = 0;                                // (quiet stops the end of the map too: no monster comes all the same)
  g.boss.hp = 0.0f;
  step();                                          // (it falls in this step)
  snprintf(r.big, sizeof(r.big), "%s", g.msg);
  snprintf(r.small, sizeof(r.small), "%s", g.msg2);
  Vec3 at[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
  for (int f = 0; f < limit && g.screen == SC_PLAY; ++f) {
    if (g.phase == PH_MAP_DONE) {
      r.done_at = f;
      r.dead_t = g.boss.dead_t;
      snprintf(r.last, sizeof(r.last), "%s", g.msg);
      break;
    }
    r.msg_frames += g.msg_t > 0 && !strcmp(g.msg, "MACCHIA ROSSA SCONFITTA!");
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    r.gust_frames += g.gust != GUST_NONE;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      r.hurt += g.pl[i].active ? fmaxf(0.0f, hp[i] - g.pl[i].hp) : 0.0f;
      r.moved = fmaxf(r.moved, g.pl[i].active ? dist2d(at[i], g.pl[i].pos) : 0.0f);
    }
  }
  return r;
}

TEST_CASE("15) sconfitta, il suo messaggio si legge prima di MAPPA COMPLETATA!: la prima volta \"Nembo si unisce a voi!\", poi \"l'uragano si calma\"; "
          "l'uragano si calma: niente vortice, raffiche o colpi dopo, anche se cade nell'annuncio o nella raffica o con i segni a terra") {
  open_game(save_dir("sconfitta"));
  const int wait = BOSSES[BOSS_MACCHIA].done_wait;
  Beaten r[2];
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, on_ring(5.0f, 0.0f));
    put(1, on_ring(5.0f, D_PI));
    r[k] = beat_now(600);
  }
  snprintf(buf, sizeof(buf), "la prima volta \"%s\" / \"%s\", sullo schermo %d fotogrammi prima di \"%s\" (dopo %d); la seconda \"%s\", %d fotogrammi; eroi spostati "
           "dopo %.2f m", r[0].big, r[0].small, r[0].msg_frames, r[0].last, r[0].done_at, r[1].small, r[1].msg_frames, (double)fmaxf(r[0].moved, r[1].moved));
  EXPECT(!strcmp(r[0].big, "MACCHIA ROSSA SCONFITTA!") && !strcmp(r[0].small, "Nembo si unisce a voi!") && !strcmp(r[1].small, "l'uragano si calma") &&
             r[0].msg_frames == wait && r[1].msg_frames == wait && r[0].done_at == wait && !strcmp(r[0].last, "MAPPA COMPLETATA!") && r[0].moved < 0.01f &&
             r[1].moved < 0.01f,
         buf);
  // Beaten during the announcement of its gust, during the gust, with its marks on the ground and its blocks in flight: from the
  // step after its defeat, no wind and no blow.
  static const char* const WHEN[4] = { "nell'annuncio della raffica", "nella raffica", "con le braccia e i fulmini segnati", "con il ghiaccio in volo" };
  for (int k = 0; k < 4; ++k) {
    arena(2, "01");
    put(0, on_ring(5.0f, 0.0f));
    put(1, on_ring(6.0f, 0.4f));
    keep_alive();
    if (k < 2) {
      gust_call(g, SWELL_GUST);
      for (int t = 0; t < 600 && g.gust != (k == 0 ? GUST_WARN : GUST_BLOW); ++t) step();
    } else if (k == 2) {
      spot_force_act(g, MA_BOLTS);
      step(30);
      spot_force_act(g, MA_ARMS);
      step(20);
    } else {
      g.boss.target = 0;
      spot_force_act(g, MA_DEBRIS);
      step(30);
    }
    const Beaten b = beat_now(400);
    snprintf(buf, sizeof(buf), "sconfitta %s: MAPPA COMPLETATA! dopo %d, raffica dopo la sconfitta %d fotogrammi, danni %.0f, eroi spostati %.2f m", WHEN[k], b.done_at,
             b.gust_frames, (double)b.hurt, (double)b.moved);
    EXPECT(b.done_at == wait && b.gust_frames == 0 && b.hurt == 0.0f && b.moved < 0.01f, buf);
  }
  // Alone, and down in the wait: the map is won all the same (no zone to play again).
  arena(1, "0");
  put(0, on_ring(5.0f, 0.0f));
  g.spawn_wait = 0;
  g.boss.hp = 0.0f;
  step();
  g.pl[0].invuln = 0;
  hurt_player(g, 0, 100000.0f, g.pl[0].pos + v3(1.0f, 0.0f, 0.0f), 0.0f);
  const bool down = !g.pl[0].alive;
  int f = 0;
  for (; f < 600 && g.phase != PH_MAP_DONE && g.phase != PH_WIPE; ++f) step();
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "da solo, a terra mentre aspetta: %s dopo %d fotogrammi (zone rifatte %d)", g.phase == PH_MAP_DONE ? "MAPPA COMPLETATA!" : "NO", f, g.wipes);
  EXPECT(down && g.phase == PH_MAP_DONE && g.wipes == 0 && g.map_wipes == 0, buf);
}

TEST_CASE("16) non copre gli eroi ne' i cerchi rossi: nelle lotte con i giocatori automatici, sulla TV e sullo schermo della console") {
  game_set_cards_enabled(g, true);
  static const char* const WHO[2] = { "01", "0123" };
  for (int k = 0; k < 4; ++k) {
    view_set_hdmi(v, (k & 1) == 0);
    open_fight_game(WHO[k / 2], 10 + k);
    const Fight s = fight(k < 2 ? 2 : 4, WHO[k / 2], 2 * 3600, 0, true);
    snprintf(buf, sizeof(buf), "%s, %s: guardata %d volte, eroi coperti %d; cerchi rossi guardati %d, coperti per un terzo %d", (k & 1) ? "schermo della console" : "TV",
             WHO[k / 2], s.looks, s.heroes_hidden, s.circles_looked, s.circles_hidden);
    EXPECT(s.looks > 300 && s.heroes_hidden == 0 && s.circles_looked > 50 && s.circles_hidden == 0, buf);
  }
  view_set_hdmi(v, true);
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

// The triangles the Spot draws in this frame (the moving things with it and without it; the flat ones, as the marks, the glows
// and its shadow, not counted); *out: how far its farthest point is out of its solid (out_of_spot: 0, all of them inside).
static int spot_tris(float* out = 0) {
  static const Mesh* without[4096];
  FrameDesc fd{};
  const bool alive = g.boss.alive;
  const int dead_t = g.boss.dead_t;
  g.boss.alive = false;
  g.boss.dead_t = 0;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int n = 0;
  for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
  g.boss.alive = alive;
  g.boss.dead_t = dead_t;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int tris = 0;
  for (int i = 0; i < fd.nitems; ++i) {
    const DrawItem& it = fd.items[i];
    if ((it.flags & ITEM_STATIC) || !it.mesh) continue;
    bool common = false, flat = true;
    for (int k = 0; k < n && !common; ++k) common = without[k] == it.mesh;
    for (int k = 1; k < it.mesh->nv && flat; ++k) flat = fabsf(it.mesh->v[k].y - it.mesh->v[0].y) < 0.005f;
    if (common || flat) continue;
    tris += it.mesh->nt;
    if (out)
      for (int k = 0; k < it.mesh->nv; ++k) *out = fmaxf(*out, out_of_spot(xf_point(it.xf, it.mesh->v[k])));
  }
  return tris;
}

TEST_CASE("17) quanti triangoli: la macchia al piu' 1.800 in ogni posa (occhio aperto e chiuso, ogni mossa, gonfia, sconfitta); disegnata tutta dentro "
          "la forma con cui il caso 16 guarda se copre") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, seen[MA_COUNT] = { 0 }, top[MA_COUNT] = { 0 }, eye[2] = { 0, 0 };
  float out = 0.0f;
  view_camera(v, g, CAM_CUT_PLAY);
  for (int f = 0; f < 9000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    if (f == 3000) b.hp = b.hp_max * 0.6f;
    if (f == 6000) b.hp = b.hp_max * 0.3f;
    step();
    if (g.cards_open) choose_cards();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = spot_tris(&out);
    if (b.act >= 0 && b.act < MA_COUNT) {
      seen[b.act]++;
      top[b.act] = t > top[b.act] ? t : top[b.act];
    }
    eye[b.shut ? 0 : 1] = t > eye[b.shut ? 0 : 1] ? t : eye[b.shut ? 0 : 1];
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  b.hp = 0.0f;
  int dead = 0;
  for (int f = 0; f < 90; ++f) {
    step();
    if (f % 10) continue;
    const int t = spot_tris(&out);
    dead = t > dead ? t : dead;
  }
  snprintf(buf, sizeof(buf), "la macchia: da %d a %d triangoli (occhio chiuso %d, aperto %d; le pose viste e i loro massimi: gira %d/%d, braccia %d/%d, fulmini "
           "%d/%d, ghiaccio %d/%d, si gonfia %d/%d); sconfitta %d; il punto piu' fuori della forma %.3f m", least, most, eye[0], eye[1], seen[MA_SPIN],
           top[MA_SPIN], seen[MA_ARMS], top[MA_ARMS], seen[MA_BOLTS], top[MA_BOLTS], seen[MA_DEBRIS], top[MA_DEBRIS], seen[MA_SWELL], top[MA_SWELL], dead,
           (double)out);
  EXPECT(least >= 900 && most <= 1800 && dead > 0 && dead <= 1800 && seen[MA_ARMS] > 0 && seen[MA_BOLTS] > 0 && seen[MA_DEBRIS] > 0 && seen[MA_SWELL] > 0 &&
             out <= 0.01f,
         buf);
}

TEST_CASE("17b) girando, il disco, le braccia di nubi e il bordo sfrangiato non saltano mai da un fotogramma all'altro (la fase torna da pi a -pi a ogni giro)") {
  arena(1, "0");
  Boss& b = g.boss;
  view_camera(v, g, CAM_CUT_PLAY);
  struct Seen { const Mesh* mesh; Xform xf; int times; };
  static Seen now[64], was[64];
  int nwas = 0, turns = 0, checked = 0;
  float worst = 0.0f, last = b.phase;
  for (int f = 0; f < 1500; ++f) {
    keep_alive();
    g.pl[0].invuln = 100;
    step();
    if (b.phase < last - 3.0f) turns++;
    last = b.phase;
    // The meshes of the Spot that reach its rim, each drawn once (the shreds that tear off are three of one).
    static const Mesh* without[4096];
    FrameDesc fd{};
    b.alive = false;
    view_build_frame(v, g, &fd, 640, 480, 0);
    int n = 0, nnow = 0;
    for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
    b.alive = true;
    view_build_frame(v, g, &fd, 640, 480, 0);
    for (int i = 0; i < fd.nitems; ++i) {
      const DrawItem& it = fd.items[i];
      if ((it.flags & ITEM_STATIC) || !it.mesh || it.mesh->nv < 60) continue;
      bool skip = false;
      for (int k = 0; k < n && !skip; ++k) skip = without[k] == it.mesh;
      for (int k = 0; k < nnow && !skip; ++k)
        if (now[k].mesh == it.mesh) {
          now[k].times++;
          skip = true;
        }
      float far = 0.0f;
      for (int k = 0; k < it.mesh->nv && !skip; ++k) far = fmaxf(far, dist2d(xf_point(it.xf, it.mesh->v[k]), b.pos));
      if (skip || far < 2.3f || far > 3.5f || nnow == 64) continue;
      now[nnow++] = Seen{ it.mesh, it.xf, 1 };
    }
    for (int k = 0; k < nnow; ++k)
      for (int o = 0; o < nwas; ++o) {
        if (now[k].mesh != was[o].mesh || now[k].times != 1 || was[o].times != 1) continue;
        checked++;
        for (int q = 0; q < now[k].mesh->nv; q += 7)
          worst = fmaxf(worst, dist2d(xf_point(now[k].xf, now[k].mesh->v[q]), xf_point(was[o].xf, was[o].mesh->v[q])));
      }
    memcpy(was, now, sizeof(was));
    nwas = nnow;
  }
  snprintf(buf, sizeof(buf), "%d giri interi, %d confronti: al piu' %.2f m tra un fotogramma e il dopo (meno di 0.2)", turns, checked, (double)worst);
  EXPECT(turns >= 2 && checked >= 3000 && worst < 0.2f, buf);
}

TEST_CASE("18) i messaggi grandi della macchia stanno nei 600 pixel della fascia in mezzo, in ogni lingua") {
  static const char* const BIG[2] = { "MACCHIA ROSSA SCONFITTA!", "LA MACCHIA ROSSA SI GONFIA!" };
  static const char* const SMALL[3] = { "l'uragano si calma", "Nembo si unisce a voi!", "arriva una raffica: al riparo!" };
  char bad[200] = "";
  for (int l = 0; l < NLANGS && !bad[0]; ++l) {
    lang_set(l);
    for (const char* s : BIG)
      if (hud_text_w(HF_T32, tr(s), 3.0f) > 600.0f) snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_T32, tr(s), 3.0f));
    for (const char* s : SMALL)
      if (!bad[0] && hud_text_w(HF_S15, tr(s), 0.5f) > 600.0f)
        snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_S15, tr(s), 0.5f));
  }
  lang_set(LANG_IT);
  snprintf(buf, sizeof(buf), "messaggi grandi e righe sotto entro 600 pixel%s%s", bad[0] ? ": troppo largo " : "", bad);
  EXPECT(!bad[0], buf);
}

// --- screens ------------------------------------------------------------------------------------------------------------------

// The game screen as a player sees it (640x480, software renderer), in g_shots/NAME.ppm.
static void write_ppm(const char* name, const uint32_t* fb) {
  char path[512];
  snprintf(path, sizeof(path), "%s/%s.ppm", g_shots, name);
  FILE* f = fopen(path, "wb");
  if (!f) return;
  fprintf(f, "P6\n640 480\n255\n");
  for (int i = 0; i < 640 * 480; ++i) {
    const unsigned char px[3] = { (unsigned char)(fb[i] >> 16), (unsigned char)(fb[i] >> 8), (unsigned char)fb[i] };
    fwrite(px, 1, 3, f);
  }
  fclose(f);
}

static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_build_frame(v, g, &fd, 640, 480, &hud);
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

// The Spot from close by (a camera about 9 m from it, from the south and above), in g_shots/NAME.ppm: to look at it.
static void portrait(const char* name, float yaw_off = 0.0f, float up = 6.0f) {
  if (!g_shots) return;
  FrameDesc fd{};
  g.msg_t = 0;
  view_build_frame(v, g, &fd, 640, 480, 0);
  const Boss& b = g.boss;
  const Vec3 c = v3(b.pos.x, 0.8f, b.pos.z), eye = c + dir_yaw(yaw_off) * 7.0f + v3(0, up, 0);
  camera_setup(&fd.cam, eye, c, 0.75f, 640.0f / 480.0f, 0.3f, 200.0f);
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

// Three heroes on the ring round it, invulnerable; the Spot in the stage st.
static void scene(int st = 0) {
  arena(3, "015");
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(6.5f, 2.4f));
  put(2, on_ring(6.5f, -2.2f));
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  g.boss.stage = st;
  g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
  g.boss_thirds = st;
  g.boss.target = 0;
  for (int i = 0; i < 3; ++i) g.pl[i].yaw = yaw_of(g.boss.pos.x - g.pl[i].pos.x, g.boss.pos.z - g.pl[i].pos.z);
  for (int k = 0; k < 20; ++k) step();
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  g.boss.shut = 1;
  g.boss.check_t = g.boss.idle_t = 400;
  step(2);
  shot("01_occhio_chiuso");
  portrait("p01_occhio_chiuso");
  g.boss.check_t = 20;                              // (about to open: the lid trembles)
  step(6);
  portrait("p02_sta_per_aprirsi");
  step(30);
  shot("02_occhio_aperto");
  portrait("p03_occhio_aperto");
  portrait("p04_occhio_aperto_di_lato", 1.3f, 3.5f);
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("03_schermo_console");
  view_set_hdmi(v, true);
  view_camera(v, g, CAM_CUT);
  // The arms: marked, then they strike; the last phase with three.
  scene();
  boss_force_act(g, MA_ARMS);
  step(ARM_WIND - 15);
  shot("04_braccia_segnate");
  step(16);
  shot("05_braccia_colpiscono");
  portrait("p05_braccia");
  scene(2);
  boss_force_act(g, MA_ARMS);
  step(30);
  shot("06_tre_braccia");
  // The lightning; the ice.
  scene();
  boss_force_act(g, MA_BOLTS);
  step(BOLT_WIND - 20);
  shot("07_fulmini_segnati");
  step(21);
  shot("08_fulmini");
  scene();
  boss_force_act(g, MA_DEBRIS);
  step(40);
  shot("09_ghiaccio");
  if (g_shots) {
    for (int k = 0; k < MAX_SHOTS; ++k)
      if (g.sh[k].alive && g.sh[k].kind == SK_ICE) {
        FrameDesc fd{};
        g.msg_t = 0;
        view_build_frame(v, g, &fd, 640, 480, 0);
        const Vec3 c = g.sh[k].pos, eye = c + v3(1.6f, 1.2f, 2.0f);
        camera_setup(&fd.cam, eye, c, 0.75f, 640.0f / 480.0f, 0.2f, 100.0f);
        RenderStats st;
        write_ppm("p06_blocco_di_ghiaccio", swr_render(&fd, &st));
        break;
      }
  }
  // It swells, and the gust in the arena.
  scene();
  g.boss.hp = g.boss.hp_max * 0.6f;
  g.boss.act = MA_SPIN;
  g.boss.act_t = g.boss.wind;
  step(20);
  shot("10_si_gonfia");
  portrait("p07_si_gonfia");
  for (int k = 0; k < 600 && g.gust != GUST_BLOW; ++k) step();
  step(60);
  shot("11_raffica");
  // Beaten: it calms down.
  scene();
  g.boss.shut = 0;
  g.boss.check_t = 200;
  g.boss.hp = 0.0f;
  step(10);
  shot("12_sconfitta");
  step(50);
  shot("13_si_calma");
  portrait("p08_si_calma");
}

int main(int argc, char** argv) {
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  int per = 0, lag = 0;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    else if (!strcmp(argv[i], "--lotte")) per = (i + 1 < argc && argv[i + 1][0] != '-') ? atoi(argv[++i]) : 1;
    else if (!strcmp(argv[i], "--ritardo") && i + 1 < argc) lag = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--traccia") && i + 1 < argc) g_trace = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--solo") && i + 1 < argc) g_only = argv[++i];
  }
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  open_game(save_dir("prove"));
  game_set_cards_enabled(g, false);
  game_init(g);
  if (boss_map() < 0) {
    printf("manca l'arena della Grande Macchia Rossa\n");
    return 1;
  }
  // (doctest must not see the options of the program)
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini") || !strcmp(argv[i], "--traccia") || !strcmp(argv[i], "--ritardo") || !strcmp(argv[i], "--solo")) {
      ++i;
      continue;
    }
    if (!strcmp(argv[i], "--lotte")) {
      if (i + 1 < argc && argv[i + 1][0] != '-') ++i;
      continue;
    }
    dargv[dargc++] = argv[i];
  }
  const int failed = g_only ? 0 : run_tests(dargc, dargv);
  if (g_shots) pictures();
  if (per > 0) fights(per, lag);
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

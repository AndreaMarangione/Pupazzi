// Tests of the boss of Venus, the lava dragon (0.9, slice V2: see docs/pianeti/venere.md and the head of
// game/sim/worlds/venere_drago.cpp): under the lava nothing reaches it and it stays on the lava (or under a bridge), with
// its wake only on the lava; it swims to the shore near a hero (whoever hurt it the most, otherwise in turn) and comes
// out there, the circle marked a second before: whoever stays in it is thrown up, always onto safe ground (never into the
// lava, the acid, the crust that burns, a pool, an island with no way out), whoever leaves it is not hit; out of the lava
// the breath of fire (its sector marked a second before, then the flame that burns whoever stays), the blow of the tail
// at whoever is behind it (the sector behind marked 0.6 s, then swept away onto safe ground), the bubbles of lava at the
// heroes far away (each with its circle, a pool where it lands); no hit at all without its mark half a second old; at 2/3
// and 1/3 the card choice, the roar and the lava that rises in the arena, then faster (a second roar soon after the first,
// or during a flood of a hand-made arena's calendar, never loses its lava); in the last phase the flight from
// the lake (high up nothing hits it; the camera shows it, or at least its shadow and its circle; it never comes between the
// camera and the heroes, nor over its circle until the circle is nearly over), the swoop on a circle
// marked 1.2 s with the shock wave, then dazed on the ground taking 50% more; heroes far from the shore are reached by the
// bubbles and the flight; under the bridges from a lake to another; a hand-made arena whose lake has no shore near every
// cell (closed by walls, the acid as its only shore) refused; never stuck (in the lava, on the shore, in the air,
// in an arena without lava); a bot at the shore, with the dragon out of the lava in the lake, never jumps into the lava;
// beaten by 1, 2 and 4 bots in about as long as the worm and Phobos and Deimos; it beats a
// hero who stands still; the same fight twice; 1,200-1,800 triangles. The game without a frontend (like test_boss), a
// save in a temporary directory, hand-made arenas there (PUPAZZI_MAPS). The tests use the arena as it is, never fixed
// coordinates.
//   make build/native/test_venere_boss && ./build/native/test_venere_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                      [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for example 01): only
//   that fight, without the tests. --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
#include "game/view/models.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/swr.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

using namespace venere;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_venere_boss_XXXXXX";
static char buf[1600];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

// The dragon's numbers that the tests check (game/sim/worlds/venere_drago.cpp).
const float EMERGE_R = 2.5f, SWOOP_R = 2.5f, BUBBLE_R = 1.1f;
const float EMERGE_HIT = 18.0f, BREATH_HIT = 22.0f, TAIL_HIT = 20.0f, BUBBLE_HIT = 16.0f, SWOOP_HIT = 26.0f, WAVE_HIT = 14.0f;
const int BUBBLE_N[3] = { 3, 4, 5 };

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_VENERE && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the dragon remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the dragon with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_VENERE && g.L.boss == BOSS_DRAGO;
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

static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

// Hits taken by every hero in a frame (the health is then put back): the damage, and whether it was a blow (hurt_player:
// Player::hurt fresh), not a burn.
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

// Hero i jumps when the front of a shock wave is about to reach them.
static void jump_waves(int i) {
  g_pads[i].btn &= (uint16_t)~(1u << PAD_R2);
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& w = g.mk[k];
    if (w.alive && w.kind == MK_WAVE && fabsf(wave_front(w) - dist2d(g.pl[i].pos, w.pos)) < 1.6f) g_pads[i].btn |= (uint16_t)(1u << PAD_R2);
  }
}

// Is the point p (a hero before the step) inside the mark m (a circle, a sector), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  const float d = dist2d(p, m.pos);
  if (m.kind == MK_LOB || m.kind == MK_POOL) return d <= m.r + tol;
  if (m.kind != MK_SWEEP) return false;
  if (d > m.r + tol) return false;
  return d < 0.5f || fabsf(d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw)) <= marker_sweep_half(m) + tol / d;
}

// --- the ground of the arena -----------------------------------------------------------------------------------------------

static uint8_t g_main[LV_MAX_H][LV_MAX_W];   // 1: cool ground reached on foot from the heroes' starts

static bool in_grid(int cx, int cz) { return cx >= 0 && cz >= 0 && cx < g.L.W && cz < g.L.H; }

// Ground a hero stands on without burning: a cell of the zone, walkable, not lava or acid, not crust while the lava is
// up or about to rise (`flood`).
static bool cool_cell(int cx, int cz, bool flood) {
  if (!in_grid(cx, cz) || g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) return false;
  const int c = g.L.cell[cz][cx];
  return c != C_LAVA && c != C_ACID && (c != C_CRUST || !flood);
}

// The cool ground reached on foot from the start of hero 1 (4 neighbours), in g_main.
static int mainland(bool flood) {
  memset(g_main, 0, sizeof(g_main));
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  int sx, sz, qn = 0, qh = 0;
  if (!level_cell(&g.L, g.L.zones[g.zone].start[0].x, g.L.zones[g.zone].start[0].z, &sx, &sz) || !cool_cell(sx, sz, flood)) return 0;
  g_main[sz][sx] = 1;
  q[qn][0] = (int16_t)sx;
  q[qn][1] = (int16_t)sz;
  qn++;
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  while (qh < qn) {
    const int x = q[qh][0], z = q[qh][1];
    qh++;
    for (int k = 0; k < 4; ++k) {
      const int nx = x + D4[k][0], nz = z + D4[k][1];
      if (!in_grid(nx, nz) || g_main[nz][nx] || !cool_cell(nx, nz, flood)) continue;
      g_main[nz][nx] = 1;
      q[qn][0] = (int16_t)nx;
      q[qn][1] = (int16_t)nz;
      qn++;
    }
  }
  return qn;
}

static bool on_main(Vec3 p) {
  int cx, cz;
  return level_cell(&g.L, p.x, p.z, &cx, &cz) && g_main[cz][cx];
}

static bool lava_at(int cx, int cz) { return in_grid(cx, cz) && g.L.cell[cz][cx] == C_LAVA && g.L.zone[cz][cx] == g.zone; }

// Are a and b on the same piece of cool ground (an island: one walks from one to the other)?
static bool same_piece(Vec3 a, Vec3 b, bool flood) {
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  int ax, az, bx, bz;
  if (!level_cell(&g.L, a.x, a.z, &ax, &az) || !level_cell(&g.L, b.x, b.z, &bx, &bz) || !cool_cell(ax, az, flood)) return false;
  memset(seen, 0, sizeof(seen));
  int qn = 0, qh = 0;
  seen[az][ax] = 1;
  q[qn][0] = (int16_t)ax;
  q[qn][1] = (int16_t)az;
  qn++;
  static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  while (qh < qn) {
    const int x = q[qh][0], z = q[qh][1];
    qh++;
    if (x == bx && z == bz) return true;
    for (int k = 0; k < 4; ++k) {
      const int nx = x + D4[k][0], nz = z + D4[k][1];
      if (!in_grid(nx, nz) || seen[nz][nx] || !cool_cell(nx, nz, flood)) continue;
      seen[nz][nx] = 1;
      q[qn][0] = (int16_t)nx;
      q[qn][1] = (int16_t)nz;
      qn++;
    }
  }
  return false;
}


// The cells of the shore: cool ground of the mainland with lava next to it (a side; with `reach` 2, also one cell farther,
// past a cell of crust), and that lava cell; at most max.
struct Shore { int cx, cz, lx, lz; };
static int shores(Shore* out, int max, int reach = 1) {
  static const int D4[4][2] = { { 0, -1 }, { 1, 0 }, { -1, 0 }, { 0, 1 } };
  int n = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W && n < max; ++cx) {
      if (!g_main[cz][cx]) continue;
      bool found = false;
      for (int s = 1; s <= reach && !found; ++s)
        for (int k = 0; k < 4 && !found; ++k)
          if (lava_at(cx + D4[k][0] * s, cz + D4[k][1] * s)) {
            out[n++] = { cx, cz, cx + D4[k][0] * s, cz + D4[k][1] * s };
            found = true;
          }
    }
  return n;
}

// The shores of the islands: cool ground not of the mainland with lava next to it (a side), and that lava cell; at most max.
static int island_shores(Shore* out, int max) {
  static const int D4[4][2] = { { 0, -1 }, { 1, 0 }, { -1, 0 }, { 0, 1 } };
  int n = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W && n < max; ++cx) {
      if (g_main[cz][cx] || !cool_cell(cx, cz, false)) continue;
      for (int k = 0; k < 4; ++k)
        if (lava_at(cx + D4[k][0], cz + D4[k][1])) {
          out[n++] = { cx, cz, cx + D4[k][0], cz + D4[k][1] };
          break;
        }
    }
  return n;
}

// Is there a pool, or a circle of a blow still to come, under p?
static bool marked_at(Vec3 p) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (m.alive && (m.kind == MK_POOL || m.kind == MK_LOB) && dist2d(p, m.pos) < m.r + PL_R) return true;
  }
  return false;
}

// Room for a hero at p: open ground of the arena's zone, cool (not lava, acid or crust).
static bool room(Vec3 p, float r = PL_R + 0.1f) {
  int cx, cz;
  return level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT) &&
         level_cell(&g.L, p.x, p.z, &cx, &cz) && cool_cell(cx, cz, true);
}

// Open cool ground around p within r.
static bool open_ground(Vec3 p, float r) {
  if (!room(p)) return false;
  for (int k = 0; k < 12; ++k)
    for (float s = 0.5f; s <= r + 1e-3f; s += 0.5f)
      if (!room(p + dir_yaw(D_TWO_PI * (float)k / 12.0f) * s)) return false;
  return true;
}

// A free way for a hero from p along dir for len metres: cool open ground all the way (room).
static bool way_out(Vec3 p, Vec3 dir, float len) {
  for (float s = 0.25f; s <= len + 1e-3f; s += 0.25f)
    if (!room(p + dir * s)) return false;
  return true;
}

// A shore where the dragon comes out at its lava cell (with room for its body) facing a hero on open ground (`open`
// metres around) `ahead` metres in front of it, towards the land (straight, or a little to a side); the `skip`-th of them
// (the shores in their order); false if none.
static bool shore_scene(Vec3* lava, Vec3* hero, float ahead, int skip = 0, float open = 2.6f) {
  static const float TURN[5] = { 0.0f, 0.35f, -0.35f, 0.7f, -0.7f };
  Shore sh[256];
  mainland(false);
  const int ns = shores(sh, 256);
  for (int k = 0; k < ns; ++k) {
    const Vec3 lv = cell_center(&g.L, sh[k].lx, sh[k].lz), land = cell_center(&g.L, sh[k].cx, sh[k].cz);
    if (!level_body_ok(&g.L, lv.x, lv.z, 0.0f, 1.4f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
    for (const float t : TURN) {
      const Vec3 h = lv + dir_yaw(yaw_of(land.x - lv.x, land.z - lv.z) + t) * ahead;
      if (!open_ground(h, open) || !on_main(h) || level_blocked(&g.L, lv + v3(0, 1.4f, 0), h + v3(0, 0.8f, 0))) continue;
      if (skip-- > 0) continue;
      *lava = lv;
      *hero = h;
      return true;
    }
  }
  return false;
}

// The blobs of lava the dragon draws in this frame (its wake): those of the frame with it, less those of the frame without it.
static int wake_items(void) {
  int n[2] = { 0, 0 };
  for (int k = 0; k < 2; ++k) {
    FrameDesc fd{};
    g.boss.alive = k == 0;
    view_build_frame(v, g, &fd, 640, 480, 0);
    for (int i = 0; i < fd.nitems; ++i) n[k] += fd.items[i].mesh == &M.lava_blob;
  }
  g.boss.alive = true;
  return n[0] - n[1];
}

// --- the dragon where the tests want it -------------------------------------------------------------------------------------

// Under the lava at c, still, about to swim; its hero 0.
static void dragon_under(Vec3 c) {
  Boss& b = g.boss;
  b.pos = v3(c.x, 0.0f, c.z);
  b.fly_h = 0.0f;
  b.under = true;
  b.amp = 0.0f;
  b.act = DA_SWIM;
  b.act_t = 1;
  b.target = 0;
  b.target_t = 0;
}

// Out of the lava at c (at the shore, on the lava; or on the ground), facing yaw, resting a long while; its target hero 0.
static void dragon_out(Vec3 c, float yaw) {
  Boss& b = g.boss;
  b.pos = v3(c.x, 0.0f, c.z);
  b.fly_h = 0.0f;
  b.under = false;
  b.amp = 1.0f;
  b.act = DA_REST;
  b.act_t = -100000;
  b.cd = 100000;
  b.alt = 0;
  b.face = yaw;
  b.target = 0;
  b.target_t = 0;
}

// --- fights: whole games with the bots -------------------------------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits;
  int acts[DA_COUNT];
  int hit_by[DA_COUNT + 2];       // blows taken during each move (DA_COUNT: under the lava; +1: a bubble)
  int floods, bubbles, out_frames, air_frames;
  // (with the camera) frames looked at in the air: the dragon in the picture, its shadow, the circle of its swoop; looked at
  // while it flies round (not the swoop) and a hero in the box of its body on the screen; looked at in the first two
  // thirds of its swoop and a third of its circle or more in that box
  int looks, seen, shade_seen, circle_seen, round_looks, heroes_hidden, swoop_looks, circle_hidden;
  float boss_hp;
};

// Where p falls on the HUD's 320x240 grid seen by the camera c (false: behind it).
static bool proj(const Camera& c, Vec3 p, float* sx, float* sy) {
  const float* m = c.vp.m;
  const float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12];
  const float y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13];
  const float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
  if (w < 0.1f) return false;
  *sx = (x / w * 0.5f + 0.5f) * 320.0f;
  *sy = (0.5f - y / w * 0.5f) * 240.0f;
  return true;
}

static bool in_picture(const Camera& c, Vec3 p, float margin) {
  float x, y;
  return proj(c, p, &x, &y) && x >= margin && x < 320.0f - margin && y >= margin + 18.0f && y < 240.0f - margin;
}

static Fight fight(int n, const char* chars, int max_frames, int pre, bool look = false, bool last_phase = false) {
  Fight r;
  memset(&r, 0, sizeof(r));
  game_init(g);
  for (int k = 0; k < pre; ++k) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_update(g, pads);
  }
  game_quick_start(g, boss_map(), n, chars);
  int prev = DA_NONE, prev_t = 0, prev_flood = FLOOD_NONE;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    if (last_phase && f == 2) {
      g.boss.stage = 2;
      g.boss.hp = g.boss.hp_max * 0.32f;
      g.boss_thirds = 2;
    }
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && (b.act != prev || b.act_t < prev_t) && b.act >= 0 && b.act < DA_COUNT) r.acts[b.act]++;
    prev = b.alive ? b.act : DA_NONE;
    prev_t = b.act_t;
    if (b.alive && !b.under) r.out_frames++;
    if (b.alive && b.fly_h > 0.0f) r.air_frames++;
    if (g.flood == FLOOD_HIGH && prev_flood != FLOOD_HIGH) r.floods++;
    prev_flood = g.flood;
    for (int k = 0; k < MAX_SHOTS; ++k) r.bubbles += g.sh[k].alive && g.sh[k].kind == SK_MAGMA && g.sh[k].life == 1;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f && g.pl[i].hurt == 10) {
        r.hits++;
        r.hit_by[b.under && b.fly_h < BOSS_ALOFT ? DA_COUNT : (b.act >= 0 && b.act < DA_COUNT ? b.act : DA_COUNT)]++;
      }
      hp[i] = g.pl[i].hp;
    }
    if (look && b.alive && b.fly_h >= BOSS_ALOFT && f % 5 == 0) {
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, 0);
      const Camera& c = fd.cam;
      r.looks++;
      const Vec3 body = v3(b.pos.x, b.fly_h + 1.4f, b.pos.z);
      r.seen += in_picture(c, body, 4.0f);
      r.shade_seen += in_picture(c, v3(b.pos.x, 0.0f, b.pos.z), 4.0f);
      if (b.act == DA_SWOOP) r.circle_seen += in_picture(c, b.aim, 4.0f);
      else r.circle_seen++;
      // The box on the screen of its head, its wings, its tail, its body: whether a hero's chest falls in it (flying
      // round), whether its circle does (the first two thirds of the swoop: it is marked, the dragon still far).
      const Vec3 fw = dir_yaw(b.face), rt = v3(fw.z, 0.0f, -fw.x), o = v3(b.pos.x, b.fly_h, b.pos.z);
      const Vec3 pts[7] = { o + v3(0, 1.4f, 0), o + fw * 3.0f + v3(0, 1.8f, 0), o - fw * 3.5f + v3(0, 1.0f, 0), o + rt * 3.2f + v3(0, 2.0f, 0),
                            o - rt * 3.2f + v3(0, 2.0f, 0), o + v3(0, 0.3f, 0), o + v3(0, 2.6f, 0) };
      float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
      for (const Vec3& q : pts) {
        float sx, sy;
        if (!proj(c, q, &sx, &sy)) continue;
        x0 = fminf(x0, sx);
        y0 = fminf(y0, sy);
        x1 = fmaxf(x1, sx);
        y1 = fmaxf(y1, sy);
      }
      auto boxed = [&](Vec3 q) {
        float sx, sy;
        return proj(c, q, &sx, &sy) && sx > x0 && sx < x1 && sy > y0 && sy < y1;
      };
      if (b.act == DA_FLY) {
        bool hidden = false;
        for (int i = 0; i < n; ++i) hidden |= g.pl[i].alive && boxed(player_chest(g.pl[i]));
        r.round_looks++;
        r.heroes_hidden += hidden;
      } else if (b.act == DA_SWOOP && b.act_t < DRAGON_SWOOP_T * 2 / 3) {
        int in = boxed(b.aim);
        for (int k = 0; k < 12; ++k) in += boxed(b.aim + v3(d_cos(D_TWO_PI * (float)k / 12.0f) * 2.5f, 0.05f, d_sin(D_TWO_PI * (float)k / 12.0f) * 2.5f));
        r.swoop_looks++;
        r.circle_hidden += in >= 5;
      }
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d drago %5.1f %5.1f h %.1f vita %4.0f az %d/%3d sotto %d fase %d bers %d lava %d |", f, (double)b.pos.x, (double)b.pos.z,
             (double)b.fly_h, (double)b.hp, b.act, b.act_t, b.under, b.stage + 1, b.target, g.flood);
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
  r.deaths = g.deaths;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  r.boss_hp = g.boss.alive ? g.boss.hp : 0.0f;
  return r;
}

static void print_fight(int n, const char* chars, int k, const Fight& r) {
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d, colpi presi %d"
         " (uscite %d, soffi %d, code %d, bolle %d, picchiate %d, sotto %d, altro %d); fuori %.0f%% del tempo; uscite %d, soffi %d, code %d,"
         " raffiche %d (bolle %d), voli %d, picchiate %d, ruggiti %d, la lava sale %d volte%s\n",
         n, chars, k + 1, r.won ? "battuto" : "NON battuto", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts, r.hits,
         r.hit_by[DA_REST] + r.hit_by[DA_EMERGE], r.hit_by[DA_BREATH], r.hit_by[DA_TAIL], r.hit_by[DA_BUBBLES], r.hit_by[DA_DAZED] + r.hit_by[DA_SWOOP],
         r.hit_by[DA_COUNT], r.hit_by[DA_DIVE] + r.hit_by[DA_ROAR] + r.hit_by[DA_FLY] + r.hit_by[DA_SWIM], 100.0 * (double)r.out_frames / (double)r.frames,
         r.acts[DA_EMERGE], r.acts[DA_BREATH], r.acts[DA_TAIL], r.acts[DA_BUBBLES], r.bubbles, r.acts[DA_FLY], r.acts[DA_SWOOP], r.acts[DA_ROAR],
         r.floods, r.won ? "" : " (limite)");
  fflush(stdout);
}

static void fights(int per, int lag) {
  printf("lotte con i giocatori automatici (ritardo %d fotogrammi sui segni a terra)\n", lag);
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 2, "03", 30000 },
                             { 1, "0", 40000 }, { 1, "1", 40000 }, { 1, "2", 40000 }, { 1, "3", 40000 } };
  bot_set_lag(g, lag);
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    if (g_only && strcmp(g_only, gr.chars)) continue;
    for (int k = 0; k < per; ++k) {
      open_game(save_dir("lotte"));
      print_fight(gr.n, gr.chars, k, fight(gr.n, gr.chars, gr.limit, 17 * k));
    }
  }
  bot_set_lag(g, 0);
  game_set_cards_enabled(g, false);
}

// --- tests -----------------------------------------------------------------------------------------------------------------

TEST_CASE("1) l'arena: il drago parte sotto la lava del lago; nell'arena la lava non sale da sola") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  int lava = 0, crust = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      lava += g.L.cell[cz][cx] == C_LAVA;
      crust += g.L.cell[cz][cx] == C_CRUST;
    }
  snprintf(buf, sizeof(buf), "Maat Mons (%d): %d caselle di lava, %d di crosta; il drago (vita %.0f con due eroi) sotto la lava (%d) su una casella di lava "
           "(%d); piena della mappa %d, tempeste %d, tane %d", in, lava, crust, (double)b.hp_max, b.under, mon::lava_under(g, b.pos), g.L.flood_every,
           g.L.storm_every, g.L.ndens);
  EXPECT(in && b.alive && b.type == BOSS_DRAGO && b.under && mon::lava_under(g, b.pos) && lava > 40 && crust > 10 && g.L.flood_every == 0 &&
             g.L.storm_every == 0 && g.L.ndens == 0 && fabsf(b.hp_max - BOSSES[BOSS_DRAGO].hp * 1.5f) < 1.0f,
         buf);
  int flood = 0;
  for (int f = 0; f < 3000; ++f) {
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 10;
    step();
    flood += g.flood != FLOOD_NONE;
  }
  snprintf(buf, sizeof(buf), "50 s senza fasi: la lava non sale mai da sola (%d fotogrammi)", flood);
  EXPECT(flood == 0, buf);
}

TEST_CASE("2) sotto la lava niente lo tocca; ci nuota sempre (o sotto un ponte), la scia solo sulla lava; esce sulla riva vicina all'eroe") {
  arena(1, "0");
  mainland(false);
  Shore sh[256];
  const int ns = shores(sh, 256);
  Boss& b = g.boss;
  int swims = 0, off_lava = 0, outs = 0, near = 0, hits = 0, frames = 0, wake_off = 0;
  float worst = 0.0f;
  // Four heroes' spots around the lake in turn: every time it comes out it must be at the shore nearest to the hero.
  for (int k = 0; k < 4 && ns > 0; ++k) {
    const Shore s = sh[(k * ns) / 4];
    const Vec3 p = cell_center(&g.L, s.cx, s.cz);
    put(0, p);
    quiet();
    if (!b.under) boss_force_act(g, DA_DIVE);
    for (int f = 0; f < 60 && b.act == DA_DIVE; ++f) step();
    if (b.under && b.act != DA_SWIM) boss_force_act(g, DA_SWIM);
    if (b.act != DA_SWIM) continue;
    swims++;
    for (int f = 0; f < 900 && b.act != DA_EMERGE; ++f) {
      put(0, p);
      keep_alive();
      g.pl[0].invuln = 10;
      const float h0 = b.hp;
      damage_boss(g, 100.0f, 0, false);
      explode(g, b.pos, 2.0f, 100.0f, 0, 3.0f, true);
      hits += b.hp != h0;
      step();
      frames++;
      if (b.under && !mon::lava_under(g, b.pos)) {
        int cx, cz;
        level_cell(&g.L, b.pos.x, b.pos.z, &cx, &cz);
        off_lava += level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);   // under a bridge yes, in a wall no
        wake_off += wake_items() > 0;                 // the view: no wake over the ground
      }
    }
    if (b.act == DA_EMERGE) {
      outs++;
      Vec3 best;
      mon::lava_shore(g, p, &best, 0, 1.4f);
      const float d = dist2d(b.pos, p);
      worst = fmaxf(worst, d - dist2d(best, p));
      near += d < 3.0f;
    }
  }
  snprintf(buf, sizeof(buf), "%d nuotate (%d fotogrammi): colpi arrivati sotto la lava %d; fuori dalla lava dentro un ostacolo %d; la scia fuori dalla lava "
           "%d; esce %d volte, %d a meno di 3 m dall'eroe sulla riva (al piu' %.1f m piu' lontano della riva piu' vicina)", swims, frames, hits,
           off_lava, wake_off, outs, near, (double)worst);
  EXPECT(swims == 4 && hits == 0 && off_lava == 0 && wake_off == 0 && outs == 4 && near == 4 && worst < 1.5f, buf);
}

// The dragon comes out at the lava next to shore cell s with hero 0 standing there (`leave`: walking out of the circle as soon
// as it is marked; `pools`: pools of lava around the hero, not under them): the circle, when it comes out, the damage, where
// the hero lands and whether it is safe ground (cool, of the mainland, no pool, no circle), whether they burn after.
struct Out { int mark_at, out_at; float r, off, dmg, top; bool landed, safe, burnt; Vec3 land; };
static Out emerge_at(const Shore& s, bool leave, bool pools) {
  Out o = { -1, -1, 0.0f, 99.0f, 0.0f, 0.0f, false, false, false, v3(0, 0, 0) };
  Boss& b = g.boss;
  const Vec3 p = cell_center(&g.L, s.cx, s.cz), lv = cell_center(&g.L, s.lx, s.lz);
  quiet();
  if (pools)
    for (int j = 0; j < 4; ++j) {
      const Vec3 q = p + dir_yaw(D_HALF_PI * (float)j + 0.4f) * 2.4f;
      if (dist2d(q, lv) > 1.5f) pool_new(g, q, 1.0f, 100000, POOL_LAVA);
    }
  put(0, p);
  dragon_under(lv);
  boss_force_act(g, DA_EMERGE);
  bool flew = false;
  for (int f = 0; f < 260; ++f) {
    if (!leave && o.mark_at < 0) put(0, p);
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, p);
      if (leave) pad_to(0, p.x - mk->pos.x, p.z - mk->pos.z);
    }
    if (leave && o.mark_at >= 0 && f == o.mark_at + 45) memset(g_pads, 0, sizeof(g_pads));
    const Hits h = step_hits();
    o.dmg += h.blow[0] ? h.dmg[0] : 0.0f;
    if (o.out_at < 0 && !b.under) o.out_at = f;
    const Player& q = g.pl[0];
    if (q.tramp_t > 0) {
      flew = true;
      o.top = fmaxf(o.top, q.pos.y);
    }
    if (flew && q.tramp_t < 0 && !o.landed) {
      o.landed = true;
      o.land = q.pos;
      int cx, cz;
      level_cell(&g.L, q.pos.x, q.pos.z, &cx, &cz);
      o.safe = cool_cell(cx, cz, g.flood != FLOOD_NONE) && (on_main(q.pos) || same_piece(p, q.pos, g.flood != FLOOD_NONE)) && !marked_at(q.pos);
    }
    if (o.landed && q.hot != HOT_NONE) o.burnt = true;
    if (o.landed && q.tramp_t == 0) break;
    if (o.out_at >= 0 && !flew && f > o.out_at + 5) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("3) esce: il cerchio di 2,5 m segnato un secondo prima; chi resta e' lanciato in aria sulla terra, chi esce no") {
  arena(1, "0");
  mainland(false);
  Shore sh[256];
  const int ns = shores(sh, 256);
  int k0 = 0;                                         // a shore with open ground behind it (room to run away)
  for (int k = 0; k < ns; ++k) {
    const Vec3 land = cell_center(&g.L, sh[k].cx, sh[k].cz), lv = cell_center(&g.L, sh[k].lx, sh[k].lz);
    if (open_ground(land + normalize(land - lv) * 3.0f, 1.5f)) {
      k0 = k;
      break;
    }
  }
  const Out a = emerge_at(sh[k0], false, false);
  const float dmg = EMERGE_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "fermo sulla riva: il cerchio di %.1f m a %.1f m dall'eroe, esce al fotogramma %d dopo; l'eroe prende %.1f (%.1f), sale a %.1f m e "
           "atterra a %.1f m sulla terra sicura (%d), senza bruciarsi dopo (%d)", (double)a.r, (double)a.off, a.out_at - a.mark_at + 1, (double)a.dmg,
           (double)dmg, (double)a.top, (double)dist2d(a.land, cell_center(&g.L, sh[k0].cx, sh[k0].cz)), a.safe, !a.burnt);
  EXPECT(ns > 10 && fabsf(a.r - EMERGE_R) < 0.01f && a.off < 1.5f && a.out_at - a.mark_at + 1 == DRAGON_EMERGE_T && fabsf(a.dmg - dmg) < 0.01f &&
             a.top > 1.0f && a.landed && a.safe && !a.burnt,
         buf);
  const Out c = emerge_at(sh[k0], true, false);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va: %.1f di danno, lanciato %d", (double)c.dmg, c.landed);
  EXPECT(c.mark_at >= 0 && c.dmg == 0.0f && !c.landed, buf);
  // Two heroes: hero 0 on the circle, hero 1 in front of it within the reach of its breath. Its next move (the breath at
  // hero 1) is marked only when hero 0 is down again and can move: whoever lands has the whole mark to get out of it.
  arena(2, "01");
  const Vec3 p = cell_center(&g.L, sh[k0].cx, sh[k0].cz), lv = cell_center(&g.L, sh[k0].lx, sh[k0].lz), q = p + normalize(p - lv) * 3.5f;
  put(0, p);
  put(1, q);
  dragon_under(lv);
  boss_force_act(g, DA_EMERGE);
  int out_at = -1, up_at = -1, down_at = -1, next_at = -1, next = DA_NONE;
  for (int f = 0; f < 400 && next_at < 0; ++f) {
    if (out_at < 0) {
      put(0, p);
      put(1, q);
    }
    keep_alive();
    step();
    if (out_at < 0 && !g.boss.under) out_at = f;
    if (up_at < 0 && g.pl[0].tramp_t > 0) up_at = f;
    if (up_at >= 0 && down_at < 0 && g.pl[0].tramp_t == 0) down_at = f;
    if (out_at >= 0 && f > out_at + 3 && (newest(MK_SWEEP) || newest(MK_LOB))) {
      next_at = f;
      next = g.boss.act;
    }
  }
  snprintf(buf, sizeof(buf), "due eroi, uno lanciato in aria: esce al fotogramma %d, l'eroe in aria da %d, di nuovo libero al %d; la mossa dopo (%d) "
           "segnata al %d", out_at, up_at, down_at, next, next_at);
  EXPECT(out_at >= 0 && up_at >= out_at && down_at > up_at && next_at >= down_at && next == DA_BREATH, buf);
}

TEST_CASE("4) il lancio mai nella lava: da ogni casella della riva, anche con la lava che sale e le pozze attorno, sempre sulla terra da cui si esce") {
  for (int pass = 0; pass < 4; ++pass) {
    arena(1, "1");
    if (pass == 1) {                                  // the lava up: the crust burns
      lava_rise(g, 100000);
      for (int f = 0; f < 400 && g.flood != FLOOD_HIGH; ++f) {
        keep_alive();
        step();
      }
    }
    mainland(pass == 1);
    Shore sh[256];
    const int ns = pass == 3 ? island_shores(sh, 256) : shores(sh, 256, pass == 1 ? 2 : 1);   // (3: on the islands)
    int tried = 0, thrown = 0, safe = 0, burnt = 0, far = 0, bad_x = -1, bad_z = -1;
    for (int k = 0; k < ns; ++k) {
      const Out o = emerge_at(sh[k], false, pass == 2);
      tried++;
      if (!o.landed) continue;
      thrown++;
      safe += o.safe;
      burnt += o.burnt;
      far += dist2d(o.land, cell_center(&g.L, sh[k].cx, sh[k].cz)) > 6.5f;
      if (!o.safe && bad_x < 0) {
        bad_x = sh[k].cx;
        bad_z = sh[k].cz;
      }
    }
    static const char* const WHY[4] = { "la riva", "la riva con la lava su (la crosta brucia)", "la riva con le pozze attorno",
                                        "le rive delle isole (sulla terra o sulla stessa isola)" };
    snprintf(buf, sizeof(buf), "%s: %d caselle, lanciato %d volte, atterra sulla terra sicura %d (la prima no: %d,%d), poi brucia %d, oltre 6,5 m %d",
             WHY[pass], tried, thrown, safe, bad_x, bad_z, burnt, far);
    EXPECT(tried > (pass == 3 ? 3 : 10) && thrown == tried && safe == thrown && burnt == 0 && far == 0, buf);
  }
}

TEST_CASE("5) sceglie la riva vicino a chi gli ha fatto piu' male, altrimenti a turno: non sempre lo stesso") {
  arena(3, "012");
  mainland(false);
  Shore sh[256];
  const int ns = shores(sh, 256);
  Vec3 spot[3];
  for (int i = 0; i < 3; ++i) spot[i] = cell_center(&g.L, sh[(i * ns) / 3 + 1].cx, sh[(i * ns) / 3 + 1].cz);
  Boss& b = g.boss;
  int at[8], n = 0;
  // Nobody hurts it: in turn.
  for (int round = 0; round < 6; ++round) {
    for (int f = 0; f < 1500 && b.act != DA_EMERGE; ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      step();
    }
    int who = -1;
    float bd = 1e30f;
    for (int i = 0; i < 3; ++i)
      if (dist2d(spot[i], b.pos) < bd) { bd = dist2d(spot[i], b.pos); who = i; }
    if (n < 8) at[n++] = who;
    for (int f = 0; f < 600 && b.act != DA_SWIM; ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      step();
    }
  }
  int changes = 0, seen[3] = { 0, 0, 0 };
  for (int k = 0; k < n; ++k) {
    if (k > 0 && at[k] != at[k - 1]) changes++;
    if (at[k] >= 0) seen[at[k]]++;
  }
  snprintf(buf, sizeof(buf), "nessuno lo colpisce: esce vicino agli eroi %d %d %d %d %d %d (cambia %d volte, li visita tutti: %d %d %d)", at[0], at[1], at[2],
           at[3], at[4], at[5], changes, seen[0], seen[1], seen[2]);
  EXPECT(n == 6 && changes >= 4 && seen[0] > 0 && seen[1] > 0 && seen[2] > 0, buf);
  // Hero 2 hurts it a lot every time it is out: it comes out near hero 2 more often than the others.
  int by2 = 0, outs = 0;
  for (int round = 0; round < 6; ++round) {
    for (int f = 0; f < 1500 && b.act != DA_EMERGE; ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      step();
    }
    float bd = 1e30f;
    int who = -1;
    for (int i = 0; i < 3; ++i)
      if (dist2d(spot[i], b.pos) < bd) { bd = dist2d(spot[i], b.pos); who = i; }
    by2 += who == 2;
    outs++;
    for (int f = 0; f < 600 && b.act != DA_SWIM; ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      if (!b.under && f % 20 == 0) {
        const float h = b.hp;
        damage_boss(g, 30.0f, 2, false);
        b.hp = fmaxf(h - 0.01f, b.hp_max * 0.7f);
      }
      step();
    }
  }
  snprintf(buf, sizeof(buf), "l'eroe 3 lo colpisce forte ogni volta: esce vicino a lui %d volte su %d", by2, outs);
  EXPECT(outs == 6 && by2 >= 4, buf);
}

// The breath at hero 0 (character ch) standing `ahead` metres in front of the dragon at the shore; `leave`: as soon as the
// sector is marked, sideways out of it. The sector, the first blow, the blows and the burns.
struct Breath { int mark_at, first, blows; float r, half, blow, burn; };
static Breath breath_scene(float ahead, bool leave, const char* ch, bool flood = false) {
  Breath o = { -1, -1, 0, 0.0f, 0.0f, 0.0f, 0.0f };
  arena(1, ch);
  if (flood) {                                        // the lava up: the crust of the shore burns
    lava_rise(g, 100000);
    for (int f = 0; f < 400 && g.flood != FLOOD_HIGH; ++f) {
      keep_alive();
      step();
    }
    quiet();
  }
  // Whoever leaves takes the shortest way out of the sector that is free all the way (sideways, or backwards far from it),
  // short enough to run in the 40 frames they run: a scene that has one.
  Vec3 lv = v3(0, 0, 0), h = v3(0, 0, 0), side = v3(0, 0, 0);
  bool ok = false;
  for (int k = 0; k < 80 && !ok; ++k) {
    if (!shore_scene(&lv, &h, ahead, k, leave ? 1.6f : 2.6f)) break;
    if (!leave) {
      ok = true;
      break;
    }
    const float yaw = yaw_of(h.x - lv.x, h.z - lv.z), d = dist2d(h, lv);
    const float out_r = DRAGON_BREATH_R + PL_R + 0.3f - d, out_s = d * d_sin(DRAGON_BREATH_HALF) + PL_R + 0.3f;
    const Vec3 ways[3] = { dir_yaw(yaw + D_HALF_PI), dir_yaw(yaw - D_HALF_PI), dir_yaw(yaw) };
    const float lens[3] = { out_s, out_s, out_r };
    float shortest = 3.0f;
    for (int w = 0; w < 3; ++w)
      if (lens[w] < shortest && way_out(h, ways[w], lens[w] + 0.4f)) {
        shortest = lens[w];
        side = ways[w];
        ok = true;
      }
  }
  if (!ok) return o;
  put(0, h);
  dragon_out(lv, yaw_of(h.x - lv.x, h.z - lv.z));
  boss_force_act(g, DA_BREATH);
  for (int f = 0; f < DRAGON_BREATH_WIND + DRAGON_FLAME_T + 12; ++f) {
    if (o.mark_at < 0 || !leave) put(0, h);
    const Marker* mk = newest(MK_SWEEP);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.half = mk->len;
    }
    if (leave && o.mark_at >= 0) {
      if (f < o.mark_at + 40) pad_to(0, side.x, side.z);
      else memset(g_pads, 0, sizeof(g_pads));
    }
    const Hits hh = step_hits();
    if (hh.dmg[0] > 0.0f) {
      if (o.first < 0) o.first = f;
      if (hh.blow[0]) {
        o.blows++;
        o.blow += hh.dmg[0];
      } else {
        o.burn += hh.dmg[0];
      }
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("6) il soffio di fuoco: il settore di 8 m segnato un secondo prima, poi la fiamma 1,5 s; chi resta e' colpito e brucia, chi esce no") {
  const Breath a = breath_scene(4.5f, false, "0");
  const float blow = BREATH_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "fermo a 4,5 m: il settore (%.1f m, mezza ampiezza %.2f) segnato subito (%d); il primo colpo dopo %d fotogrammi, colpi %d (%.1f, %.1f) "
           "e bruciature %.1f mentre resta nella fiamma", (double)a.r, (double)a.half, a.mark_at, a.first, a.blows, (double)a.blow, (double)blow, (double)a.burn);
  EXPECT(a.mark_at == 0 && fabsf(a.r - DRAGON_BREATH_R) < 0.01f && fabsf(a.half - DRAGON_BREATH_HALF) < 0.01f && a.first >= DRAGON_BREATH_WIND - 1 &&
             a.blows == 1 && fabsf(a.blow - blow) < 0.01f && a.burn >= 20.0f,
         buf);
  const Breath z = breath_scene(4.5f, false, "3");
  snprintf(buf, sizeof(buf), "Zolfo fermo nella fiamma: il colpo (%.1f), ma non brucia (%.1f)", (double)z.blow, (double)z.burn);
  EXPECT(z.blows == 1 && z.burn == 0.0f, buf);
  const Breath c = breath_scene(4.5f, true, "0");
  const Breath d = breath_scene(7.0f, true, "1");
  snprintf(buf, sizeof(buf), "visto il settore escono di lato: a 4,5 m %.1f di danno, a 7 m %.1f", (double)(c.blow + c.burn), (double)(d.blow + d.burn));
  EXPECT(c.mark_at == 0 && d.mark_at == 0 && c.blow + c.burn == 0.0f && d.blow + d.burn == 0.0f, buf);
  const Breath e = breath_scene(4.5f, true, "0", true);
  const Breath f = breath_scene(7.0f, true, "1", true);
  snprintf(buf, sizeof(buf), "con la lava su (la crosta brucia) escono lo stesso: a 4,5 m %.1f di danno, a 7 m %.1f (la lava su %d)",
           (double)(e.blow + e.burn), (double)(f.blow + f.burn), g.flood == FLOOD_HIGH);
  EXPECT(e.mark_at == 0 && f.mark_at == 0 && e.blow + e.burn == 0.0f && f.blow + f.burn == 0.0f && g.flood == FLOOD_HIGH, buf);
}

// Where hero 0 ends after the dragon at `d`, facing yaw, sweeps its tail at them standing at h (leave: sideways out of the
// sector as soon as it is marked): the mark, the blow, where they land.
struct Tail { int mark_at, hit_at; float r, dmg; bool landed; Vec3 land; };
static Tail tail_scene(Vec3 d, float yaw, Vec3 h, bool leave) {
  Tail o = { -1, -1, 0.0f, 0.0f, false, v3(0, 0, 0) };
  quiet();
  put(0, h);
  dragon_out(d, yaw);
  boss_force_act(g, DA_TAIL);
  const Vec3 out = normalize(v3(h.x - d.x, 0.0f, h.z - d.z));   // the shortest way out of the sector behind it: away from it
  bool flew = false;
  for (int f = 0; f < 120; ++f) {
    if ((o.mark_at < 0 || !leave) && !flew) put(0, h);
    const Marker* mk = newest(MK_SWEEP);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
    }
    if (leave && o.mark_at >= 0) {
      if (f < o.mark_at + 30) pad_to(0, out.x, out.z);
      else memset(g_pads, 0, sizeof(g_pads));
    }
    const Hits hh = step_hits();
    if (hh.blow[0]) {
      if (o.hit_at < 0) o.hit_at = f;
      o.dmg += hh.dmg[0];
    }
    if (g.pl[0].tramp_t > 0) flew = true;
    if (flew && g.pl[0].tramp_t < 0 && !o.landed) {
      o.landed = true;
      o.land = g.pl[0].pos;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("7) il colpo di coda: il settore dietro segnato 0,6 s; chi resta e' colpito e spinto via sulla terra (mai nella lava se si puo'), chi esce no") {
  arena(1, "0");
  mainland(false);
  // On the most open ground of the mainland (4.5 m around it, or less where the arena has no such room), a hero 3 m behind
  // it with a free way out of the sector (away from it).
  Vec3 c = v3(0, 0, 0), h = v3(0, 0, 0);
  bool found = false;
  for (float r = 4.5f; r > 2.8f && !found; r -= 0.4f)
    for (int cz = 0; cz < g.L.H && !found; ++cz)
      for (int cx = 0; cx < g.L.W && !found; ++cx) {
        const Vec3 p = cell_center(&g.L, cx, cz);
        if (!g_main[cz][cx] || !open_ground(p, r)) continue;
        for (int k = 0; k < 8 && !found; ++k) {
          const Vec3 d = dir_yaw(0.3f + D_TWO_PI * (float)k / 8.0f), q = p + d * 3.0f;
          if (!room(q) || !way_out(q, d, 2.4f)) continue;
          c = p;
          h = q;
          found = true;
        }
      }
  const Tail a = tail_scene(c, yaw_of(c.x - h.x, c.z - h.z), h, false);
  const float dmg = TAIL_HIT * diff_dmg(g);
  int cx, cz;
  level_cell(&g.L, a.land.x, a.land.z, &cx, &cz);
  snprintf(buf, sizeof(buf), "fermo 3 m dietro (%d): il settore di %.1f m segnato subito (%d), il colpo dopo %d fotogrammi (%.1f, %.1f); spinto a %.1f m sulla "
           "terra (%d)", found, (double)a.r, a.mark_at, a.hit_at, (double)a.dmg, (double)dmg, (double)dist2d(a.land, h), cool_cell(cx, cz, false) && on_main(a.land));
  EXPECT(found && a.mark_at == 0 && fabsf(a.r - DRAGON_TAIL_R) < 0.01f && a.hit_at >= DRAGON_TAIL_WIND - 1 && a.hit_at <= DRAGON_TAIL_WIND + 1 &&
             fabsf(a.dmg - dmg) < 0.01f && a.landed && dist2d(a.land, h) > 1.0f && cool_cell(cx, cz, false) && on_main(a.land),
         buf);
  const Tail b = tail_scene(c, yaw_of(c.x - h.x, c.z - h.z), h, true);
  snprintf(buf, sizeof(buf), "visto il settore se ne va: %.1f di danno", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.dmg == 0.0f, buf);
  // At every other shore, facing the lake (the land behind it) and facing the land (behind it the lake, the islands): whoever
  // it sweeps from cool ground lands on cool ground they can walk away from (the mainland, or the island they were on).
  // Then again with the lava up (the crust burns: the shore is a cell farther).
  for (int pass = 0; pass < 2; ++pass) {
    const bool up = pass == 1;
    if (up) {
      arena(1, "0");
      lava_rise(g, 100000);
      for (int f = 0; f < 400 && g.flood != FLOOD_HIGH; ++f) {
        keep_alive();
        step();
      }
    }
    mainland(up);
    Shore sh[256];
    const int ns = shores(sh, 256, up ? 2 : 1);
    int tries = 0, hits = 0, bad = 0, bx = -1, bz = -1;
    for (int k = 0; k < ns; k += 2)
      for (int face = 0; face < 2; ++face) {
        const Vec3 lv = cell_center(&g.L, sh[k].lx, sh[k].lz), land = cell_center(&g.L, sh[k].cx, sh[k].cz);
        const float to_land = yaw_of(land.x - lv.x, land.z - lv.z), yaw = face ? to_land : d_wrap_pi(to_land + D_PI);
        for (int j = -1; j <= 1; ++j) {
          const Vec3 p = lv + dir_yaw(yaw + D_PI + 0.5f * (float)j) * 2.6f;
          int px, pz;
          if (!level_cell(&g.L, p.x, p.z, &px, &pz) || !cool_cell(px, pz, up) || !level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT))
            continue;
          const bool main0 = on_main(p);
          tries++;
          const Tail t = tail_scene(lv, yaw, p, false);
          if (!t.landed) continue;
          hits++;
          int lx, lz;
          level_cell(&g.L, t.land.x, t.land.z, &lx, &lz);
          const bool ok = cool_cell(lx, lz, up) && (on_main(t.land) || (!main0 && dist2d(t.land, p) < 4.0f));
          if (!ok) {
            if (bx < 0) {
              bx = px;
              bz = pz;
            }
            bad++;
          }
        }
      }
    snprintf(buf, sizeof(buf), "lungo la riva%s: %d prove, %d colpi di coda, atterrati dove non si brucia e da dove si esce tutti tranne %d (il primo da %d,%d)",
             up ? " con la lava su (la crosta brucia)" : "", tries, hits, bad, bx, bz);
    EXPECT(tries > (up ? 10 : 20) && hits > tries / 2 && bad == 0 && (!up || g.flood == FLOOD_HIGH), buf);
  }
}

// A hero far from the dragon at a shore (farther than BUBBLE_FAR: 8 m, or a little less where the land is narrower).
static bool far_scene(Vec3* lv, Vec3* h) {
  static const float AHEAD[4] = { 8.0f, 7.6f, 7.2f, 6.9f };
  for (const float a : AHEAD)
    for (int k = 0; k < 2; ++k)
      if (shore_scene(lv, h, a, 0, k ? 1.6f : 2.6f)) return true;
  return false;
}

TEST_CASE("8) le bolle di lava sugli eroi lontani: ognuna col suo cerchio rosso; chi resta e' colpito e resta la pozza di lava, chi esce no; 3, 4, 5") {
  int circles[2] = { 0, 0 }, pools[2] = { 0, 0 };
  float dmg[2] = { 0, 0 };
  for (int leave = 0; leave < 2; ++leave) {
    arena(1, "0");
    Vec3 lv, h;
    far_scene(&lv, &h);
    put(0, h);
    dragon_out(lv, yaw_of(h.x - lv.x, h.z - lv.z));
    boss_force_act(g, DA_BUBBLES);
    for (int f = 0; f < 200; ++f) {
      if (!leave) put(0, h);
      if (g.boss.act != DA_BUBBLES) g.boss.act_t = 0;   // (one volley: then it rests)
      float ox = 0.0f, oz = 0.0f;                         // who leaves: away from every circle near them
      for (int k = 0; k < MAX_MARKERS; ++k) {
        const Marker& m = g.mk[k];
        if (!m.alive || m.kind != MK_LOB) continue;
        circles[leave] += m.t == 1;
        const float dx = g.pl[0].pos.x - m.pos.x, dz = g.pl[0].pos.z - m.pos.z, d = sqrtf(dx * dx + dz * dz);
        if (d > m.r + PL_R + 0.6f) continue;
        ox += d > 0.05f ? dx / d : 1.0f;
        oz += d > 0.05f ? dz / d : 0.0f;
      }
      if (leave && (ox != 0.0f || oz != 0.0f)) {           // the way most away from them that is free for a metre
        float best = -2.0f, bx = ox, bz = oz;
        const float ol = sqrtf(ox * ox + oz * oz);
        for (int k = 0; k < 16; ++k) {
          const Vec3 d = dir_yaw(D_TWO_PI * (float)k / 16.0f);
          const float sc = (d.x * ox + d.z * oz) / ol;
          if (sc > best && way_out(g.pl[0].pos, d, 1.0f)) {
            best = sc;
            bx = d.x;
            bz = d.z;
          }
        }
        pad_to(0, bx, bz);
      } else if (leave) {
        memset(g_pads, 0, sizeof(g_pads));
      }
      const Hits hh = step_hits();
      if (hh.blow[0]) dmg[leave] += hh.dmg[0];
    }
    memset(g_pads, 0, sizeof(g_pads));
    for (int k = 0; k < MAX_MARKERS; ++k) pools[leave] += g.mk[k].alive && g.mk[k].kind == MK_POOL && g.mk[k].pool == POOL_LAVA;
  }
  snprintf(buf, sizeof(buf), "fermo a 8 m: %d cerchi, %.1f di danno (almeno %.1f), %d pozze di lava; chi esce dai cerchi: %d cerchi, %.1f di danno", circles[0],
           (double)dmg[0], (double)(BUBBLE_HIT * diff_dmg(g)), pools[0], circles[1], (double)dmg[1]);
  EXPECT(circles[0] == BUBBLE_N[0] && dmg[0] >= BUBBLE_HIT * diff_dmg(g) - 0.01f && pools[0] >= 1 && circles[1] == BUBBLE_N[0] && dmg[1] == 0.0f, buf);
  int n[3];
  for (int st = 0; st < 3; ++st) {
    arena(1, "0");
    Vec3 lv, h;
    far_scene(&lv, &h);
    put(0, h);
    g.boss.stage = st;
    dragon_out(lv, yaw_of(h.x - lv.x, h.z - lv.z));
    boss_force_act(g, DA_BUBBLES);
    n[st] = 0;
    for (int f = 0; f < 200; ++f) {
      keep_alive();
      g.pl[0].invuln = 10;
      if (g.boss.act != DA_BUBBLES) g.boss.act_t = 0;   // (one volley: then it rests)
      step();
      for (int k = 0; k < MAX_SHOTS; ++k) n[st] += g.sh[k].alive && g.sh[k].kind == SK_MAGMA && g.sh[k].life == 1;
    }
  }
  snprintf(buf, sizeof(buf), "nelle tre fasi: %d, %d, %d bolle", n[0], n[1], n[2]);
  EXPECT(n[0] == BUBBLE_N[0] && n[1] == BUBBLE_N[1] && n[2] == BUBBLE_N[2], buf);
}

TEST_CASE("9) nessun colpo del drago senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  mainland(false);
  Shore sh[256];
  const int ns = shores(sh, 256);
  const Vec3 a = cell_center(&g.L, sh[ns / 4].cx, sh[ns / 4].cz), b2 = cell_center(&g.L, sh[(3 * ns) / 4].cx, sh[(3 * ns) / 4].cz);
  put(0, a);
  put(1, b2);
  static Marker before[MAX_MARKERS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[3] = { 0, 0, 0 }, frames = 15000;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    if (f == frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.6f);
    if (f == 2 * frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.3f);
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
    for (int i = 2; i < 4; ++i) {                      // two heroes wander and jump now and then
      if (f % 50 == 0) {
        lcg = lcg * 1664525u + 1013904223u;
        const float yaw = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        g_pads[i].lx = d_sin(yaw);
        g_pads[i].ly = d_cos(yaw);
        g_pads[i].btn = (lcg & 3u) == 0u ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
      } else if (f % 50 == 20) {
        g_pads[i].btn = 0;
      }
    }
    memcpy(before, g.mk, sizeof(before));
    for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    if (!g.boss.alive) break;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].hp >= hp[i] - 0.5f || g.pl[i].hurt != 10) continue;   // (a burn of the ground or of a pool is not a blow)
      hits++;
      bool marked = false;
      for (int k = 0; k < MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[k];
        if (!m.alive) continue;
        if (m.kind == MK_WAVE && fabsf(wave_front(m) - dist2d(at[i], m.pos)) < 1.0f) {   // the wave: its ring where it runs
          marked = true;
          by_kind[2]++;
        } else if ((m.kind == MK_LOB || m.kind == MK_SWEEP) && m.t >= 30 && in_mark(m, at[i], PL_R + 0.3f)) {
          marked = true;
          by_kind[m.kind == MK_SWEEP ? 1 : 0]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, drago: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nei settori %d, dall'onda %d, senza segno da mezzo secondo %d%s", hits, frames,
           by_kind[0], by_kind[1], by_kind[2], bad, why);
  EXPECT(hits >= 20 && by_kind[0] > 0 && by_kind[1] > 0 && bad == 0, buf);
  memset(g_pads, 0, sizeof(g_pads));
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

static int ncards(int i) { return __builtin_popcountll(g.pl[i].cards); }

// The dragon out of the lava at a shore, hero 0 five metres in front of it, a while before its next move.
static void out_at_shore(void) {
  Vec3 lv, h;
  shore_scene(&lv, &h, 5.0f);
  put(0, h);
  dragon_out(lv, yaw_of(h.x - lv.x, h.z - lv.z));
  g.boss.act_t = 0;
  g.boss.cd = 300;
}

TEST_CASE("10) a 2/3 e a 1/3: prima le carte, poi il ruggito (prende un quarto) e la lava che sale nell'arena per 8 s; due terzi in una volta, due scelte e un ruggito") {
  game_set_cards_enabled(g, false);
  arena(2, "01");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  static const char* const MSG[2] = { "IL DRAGO SI INFURIA!", "IL DRAGO È FURIOSO!" };
  bool ok[2] = { false, false };
  char seen[2][400] = { "", "" };
  int high[2] = { 0, 0 };
  float quarter = 0.0f;
  for (int phase = 0; phase < 2; ++phase) {
    out_at_shore();
    b.hp = b.hp_max * (phase == 0 ? 0.6f : 0.3f);
    for (int f = 0; f < 900 && !g.cards_open; ++f) {
      keep_alive();
      step();
    }
    const bool cards = g.cards_open && g.offer[0].on && g.offer[1].on && b.act != DA_ROAR && choose_cards();
    step();
    const bool roar = b.act == DA_ROAR && b.stage == phase + 1 && !strcmp(g.msg, MSG[phase]) && !strcmp(g.msg2, "la lava sale");
    snprintf(seen[phase], sizeof(seen[phase]), "%s / %s", g.msg, g.msg2);
    if (phase == 0) {
      const float h0 = b.hp;
      damage_boss(g, 100.0f, 0, false);
      quarter = h0 - b.hp;
    }
    int rose = -1;
    for (int f = 0; f < 1200; ++f) {
      keep_alive();
      for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
      step();
      if (g.flood == FLOOD_HIGH && rose < 0) rose = f;
      high[phase] += g.flood == FLOOD_HIGH;
      if (rose >= 0 && g.flood == FLOOD_NONE) break;
    }
    ok[phase] = cards && roar && rose > 0;
  }
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "a 2/3: prima le carte, poi \"%s\" (nel ruggito 100 ne tolgono %.0f), la lava sale (%d) e la crosta e' lava %d fotogrammi; a 1/3 "
           "\"%s\" (%d), %d fotogrammi; fase %d; carte G1 %d, G2 %d", seen[0], (double)quarter, ok[0], high[0], seen[1], ok[1], high[1], b.stage + 1, ncards(0),
           ncards(1));
  EXPECT(ok[0] && ok[1] && b.stage == 2 && fabsf(quarter - 25.0f) < 0.01f && abs(high[0] - 480) <= 2 && abs(high[1] - 480) <= 2 && ncards(0) == 2, buf);
  // Two thirds lost in one go: two choices in a row, one roar.
  game_set_cards_enabled(g, false);
  arena(1, "0");
  game_set_cards_enabled(g, true);
  out_at_shore();
  const unsigned seq = g.cards_seq;
  g.boss.hp = g.boss.hp_max * 0.3f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  bool ok2 = g.cards_open && choose_cards();
  for (int f = 0; f < 10 && g.boss.act != DA_ROAR; ++f) {
    if (g.cards_open) ok2 &= choose_cards();
    step();
  }
  snprintf(buf, sizeof(buf), "da 1 a meno di 1/3 in una volta: due scelte di fila (%u, carte %d), poi un ruggito solo (fase %d, \"%s\")", g.cards_seq - seq,
           ncards(0), g.boss.stage + 1, g.msg);
  EXPECT(ok2 && g.cards_seq - seq == 2 && ncards(0) == 2 && g.boss.stage == 2 && g.boss.act == DA_ROAR && !strcmp(g.msg, "IL DRAGO È FURIOSO!"), buf);
  game_set_cards_enabled(g, false);
}

// What the dragon does in a stretch of frames (heroes kept alive and still at the shore): how fast it swims, how long it
// stays under the lava, how many attacks out of it, how many bubbles, how many flights.
struct Cycle { float swim; int under, outs, attacks, bubbles, flights, swoops; };
static Cycle watch_cycle(int frames, Vec3 p0, Vec3 p1) {
  Cycle c;
  memset(&c, 0, sizeof(c));
  const Boss& b = g.boss;
  int prev = b.act, prev_t = b.act_t, under_t = 0;
  for (int f = 0; f < frames; ++f) {
    put(0, p0);
    put(1, p1);
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 10;
    const Vec3 q = b.pos;
    const int was = b.act;
    step();
    if (b.act == DA_SWIM && was == DA_SWIM) c.swim = fmaxf(c.swim, dist2d(q, b.pos) / DT);
    if (b.act != prev || b.act_t < prev_t) {
      if (b.act == DA_EMERGE) c.outs++;
      if (b.act == DA_BREATH || b.act == DA_BUBBLES || b.act == DA_TAIL) c.attacks++;
      if (b.act == DA_FLY && was == DA_SWIM) c.flights++;
      if (b.act == DA_SWOOP) c.swoops++;
    }
    if (b.act == DA_SWIM) under_t++;
    for (int k = 0; k < MAX_SHOTS; ++k) c.bubbles += g.sh[k].alive && g.sh[k].kind == SK_MAGMA && g.sh[k].life == 1;
    prev = b.act;
    prev_t = b.act_t;
  }
  c.under = c.outs + c.flights > 0 ? under_t / (c.outs + c.flights) : under_t;
  return c;
}

TEST_CASE("11) piu' veloce a ogni fase: nuota piu' svelto, sta meno sotto; nell'ultima fase vola una volta su due") {
  Cycle c[3];
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    mainland(false);
    Shore sh[256];
    const int ns = shores(sh, 256);
    const Vec3 p0 = cell_center(&g.L, sh[ns / 5].cx, sh[ns / 5].cz), p1 = cell_center(&g.L, sh[(3 * ns) / 5].cx, sh[(3 * ns) / 5].cz);
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.5f : 0.2f));
    c[st] = watch_cycle(3 * 3600, p0, p1);
  }
  snprintf(buf, sizeof(buf), "fasi 1, 2, 3 in tre minuti: nuota a %.1f, %.1f, %.1f m/s; sotto %d, %d, %d fotogrammi a nuotata; esce %d, %d, %d volte, attacchi "
           "%d, %d, %d, bolle %d, %d, %d; voli dal lago %d, %d, %d, picchiate %d", (double)c[0].swim, (double)c[1].swim, (double)c[2].swim, c[0].under, c[1].under,
           c[2].under, c[0].outs, c[1].outs, c[2].outs, c[0].attacks, c[1].attacks, c[2].attacks, c[0].bubbles, c[1].bubbles, c[2].bubbles, c[0].flights,
           c[1].flights, c[2].flights, c[2].swoops);
  EXPECT(c[0].swim < c[1].swim && c[1].swim < c[2].swim && c[0].under > c[2].under && c[0].outs > 5 && c[0].attacks >= c[0].outs &&
             c[2].outs + c[2].flights > c[0].outs && c[0].flights == 0 && c[1].flights == 0 && c[2].flights > 2 && abs(c[2].flights - c[2].outs) <= 1 &&
             c[2].swoops == c[2].flights,
         buf);
}

// A spot of the mainland on open cool ground (r metres around), the n-th from the south.
static bool open_spot(float r, int n, Vec3* out) {
  mainland(false);
  for (int cz = g.L.H - 1; cz >= 0; --cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      if (!g_main[cz][cx] || !open_ground(p, r)) continue;
      if (n-- > 0) continue;
      *out = p;
      return true;
    }
  return false;
}

// The last phase: the dragon under the lava, about to fly (it flies every other time).
static void last_phase(void) {
  Boss& b = g.boss;
  b.stage = 2;
  b.hp = b.hp_max * 0.3f;
  g.boss_thirds = 2;
  b.stuck_n = 1;
  if (!b.under || b.fly_h > 0.0f) {
    Vec3 lv;
    mon::lava_nearest(g, b.pos, 80.0f, &lv, 1.4f);
    dragon_under(lv);
  }
  boss_force_act(g, DA_SWIM);
}

TEST_CASE("12) l'ultima fase: si alza dal lago, in alto niente lo colpisce; la picchiata sul cerchio segnato 1,2 s con l'onda; chi esce e salta l'onda no; poi "
          "stordito a terra prende il 50% in piu' e torna nella lava") {
  for (int leave = 0; leave < 3; ++leave) {         // (0: stays; 1: leaves the circle and jumps the wave; 2: leaves it, no jump)
    arena(1, "0");
    Boss& b = g.boss;
    Vec3 p = v3(0, 0, 0);
    const bool found = open_spot(3.5f, 2, &p) || open_spot(3.5f, 0, &p) || open_spot(3.0f, 0, &p) || open_spot(2.6f, 0, &p);
    put(0, p);
    last_phase();
    int lifted = -1, mark_at = -1, landed = -1, back = -1, air = 0, air_hits = 0;
    bool from_lake = false, dazed_more = false, waved = false;
    float r = 0.0f, off = 99.0f, dmg = 0.0f;
    Vec3 c = p, away = v3(1, 0, 0);
    for (int f = 0; f < 2000 && back < 0; ++f) {
      if (mark_at < 0 || !leave) put(0, p);
      if (b.act == DA_FLY && b.act_t == 1 && lifted < 0) {
        lifted = f;
        from_lake = mon::lava_under(g, b.pos);
      }
      if (b.under && b.fly_h >= BOSS_ALOFT) {
        air++;
        const float h0 = b.hp;
        damage_boss(g, 50.0f, 0, false);
        explode(g, v3(b.pos.x, 0.0f, b.pos.z), 3.0f, 50.0f, 0, 3.0f, true);
        air_hits += b.hp != h0;
      }
      const Marker* mk = newest(MK_LOB);
      if (b.act == DA_SWOOP && mk && mark_at < 0) {
        mark_at = f;
        r = mk->r;
        c = mk->pos;
        off = dist2d(mk->pos, p);
      }
      if (leave && mark_at >= 0) {
        if (f == mark_at) {                             // away from the circle's middle, or the nearest way that is free
          const float a0 = dist2d(p, c) > 0.2f ? yaw_of(p.x - c.x, p.z - c.z) : 0.0f;
          for (int k = 0; k < 12; ++k) {
            const float a = a0 + D_PI * (float)((k + 1) / 2) / 6.0f * ((k & 1) ? 1.0f : -1.0f);
            if (way_out(p, dir_yaw(a), SWOOP_R + PL_R + 0.6f)) {
              away = dir_yaw(a);
              break;
            }
          }
        }
        if (f < mark_at + 40) pad_to(0, away.x, away.z);
        else g_pads[0].lx = g_pads[0].ly = 0.0f;
        if (f >= mark_at + 40 && leave == 1) jump_waves(0);
      }
      const Hits hh = step_hits();
      if (mark_at >= 0 && hh.blow[0]) dmg += hh.dmg[0];
      waved |= newest(MK_WAVE) != 0;
      if (b.act == DA_DAZED && landed < 0) {
        landed = f;
        dazed_more = fabsf(boss_hurt(g, 10.0f) - 15.0f) < 0.01f;
      }
      if (landed >= 0 && b.act == DA_SWIM) back = f;
    }
    memset(g_pads, 0, sizeof(g_pads));
    if (!leave) {
      const float hit = SWOOP_HIT * diff_dmg(g);
      snprintf(buf, sizeof(buf), "(%d) si alza dal lago (%d) dopo %d fotogrammi, in alto per %d fotogrammi nessun colpo lo raggiunge (%d); il cerchio di %.1f m a "
               "%.1f m dall'eroe %d fotogrammi prima di atterrare, l'onda (%d); fermo prende %.1f (almeno %.1f); stordito prende il 50%% in piu' (%d); di "
               "nuovo nella lava %d fotogrammi dopo", found, from_lake, lifted, air, air_hits, (double)r, (double)off, landed - mark_at + 1, waved, (double)dmg,
               (double)hit, dazed_more, back - landed);
      EXPECT(found && from_lake && lifted >= 0 && air > 100 && air_hits == 0 && fabsf(r - SWOOP_R) < 0.01f && off < 1.0f && landed - mark_at + 1 == DRAGON_SWOOP_T &&
                 waved && dmg >= hit - 0.01f && dazed_more && back - landed > DRAGON_DAZED_T && back - landed < 400,
             buf);
    } else if (leave == 1) {
      snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va e salta l'onda: %.1f di danno", (double)dmg);
      EXPECT(mark_at >= 0 && landed >= 0 && dmg == 0.0f, buf);
    } else {
      const float wave = WAVE_HIT * diff_dmg(g);
      snprintf(buf, sizeof(buf), "se ne va ma non salta: solo l'onda, %.1f di danno (%.1f)", (double)dmg, (double)wave);
      EXPECT(mark_at >= 0 && landed >= 0 && fabsf(dmg - wave) < 0.01f, buf);
    }
  }
}

TEST_CASE("13) in volo si vede: nell'inquadratura della TV e dello schermo della console, con la sua ombra e il cerchio dove scende; non passa tra la "
          "telecamera e gli eroi, e il cerchio della picchiata si vede finche' non e' quasi finito") {
  game_set_cards_enabled(g, true);
  Fight r[2];
  for (int lcd = 0; lcd < 2; ++lcd) {
    view_set_hdmi(v, !lcd);
    open_game(save_dir("lotte"));
    r[lcd] = fight(2, "01", 3 * 3600, 0, true, true);
  }
  view_set_hdmi(v, true);
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  for (int lcd = 0; lcd < 2; ++lcd) {
    const Fight& s = r[lcd];
    snprintf(buf, sizeof(buf), "%s: in volo guardato %d volte: il drago nell'immagine %d, la sua ombra %d, il cerchio della picchiata %d; voli %d; mentre "
             "gira sopra la lotta (%d volte) tra la telecamera e un eroe %d; nei primi due terzi della picchiata (%d volte) sopra un terzo del suo cerchio %d",
             lcd ? "schermo della console" : "TV", s.looks, s.seen, s.shade_seen, s.circle_seen, s.acts[DA_FLY], s.round_looks, s.heroes_hidden, s.swoop_looks,
             s.circle_hidden);
    EXPECT(s.looks > 30 && s.seen * 10 >= s.looks * 9 && s.shade_seen * 20 >= s.looks * 19 && s.circle_seen * 20 >= s.looks * 19 && s.acts[DA_FLY] > 1 &&
               s.round_looks > 10 && s.heroes_hidden * 5 <= s.round_looks && s.swoop_looks > 5 && s.circle_hidden * 10 <= s.swoop_looks,
           buf);
  }
}

TEST_CASE("14) chi sta lontano dalla riva e' raggiunto lo stesso: dalle bolle e, nell'ultima fase, dal volo") {
  arena(2, "01");
  mainland(false);
  // The two spots of the mainland farthest from the lava.
  Vec3 far[2] = { v3(0, 0, 0), v3(0, 0, 0) };
  float fd[2] = { 0.0f, 0.0f };
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      if (!g_main[cz][cx] || !open_ground(p, 1.0f)) continue;
      Vec3 lv;
      if (!mon::lava_nearest(g, p, 80.0f, &lv)) continue;
      const float d = dist2d(lv, p);
      const int k = d > fd[0] ? 0 : (d > fd[1] && dist2d(p, far[0]) > 4.0f ? 1 : -1);
      if (k < 0) continue;
      if (k == 0 && dist2d(p, far[0]) > 4.0f) {
        far[1] = far[0];
        fd[1] = fd[0];
      }
      far[k] = p;
      fd[k] = d;
    }
  int near[2] = { 0, 0 }, swoops = 0;
  for (int st = 0; st < 2; ++st) {
    if (st == 1) last_phase();
    for (int f = 0; f < 3 * 3600; ++f) {
      put(0, far[0]);
      put(1, far[1]);
      keep_alive();
      for (int i = 0; i < 2; ++i) g.pl[i].invuln = 10;
      step();
      for (int k = 0; k < MAX_MARKERS; ++k) {
        const Marker& m = g.mk[k];
        if (!m.alive || m.kind != MK_LOB || m.t != 1) continue;
        if (dist2d(m.pos, far[0]) < m.r + 0.5f || dist2d(m.pos, far[1]) < m.r + 0.5f) {
          near[st]++;
          swoops += st == 1 && g.boss.act == DA_SWOOP;
        }
      }
    }
  }
  snprintf(buf, sizeof(buf), "due eroi fermi a %.1f e %.1f m dalla lava: in tre minuti %d cerchi su di loro; nell'ultima fase in tre minuti %d (picchiate %d)",
           (double)fd[0], (double)fd[1], near[0], near[1], swoops);
  EXPECT(fd[1] > 5.0f && near[0] >= 6 && near[1] >= 6 && swoops >= 2, buf);
}

// --- hand-made arenas (PUPAZZI_MAPS: they replace venere_boss) ------------------------------------------------------------

// Two lakes, a bridge of rock two cells wide between them: the dragon passes under it.
static const char* const MAP_PONTE =
  "nome: Prova ponte\nmondo: venere\nstile: maat\nboss: drago\n---\n"
  "##########################\n"
  "#........................#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLBLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#........................#\n"
  "#........................#\n"
  "#.........12.............#\n"
  "#.........34.............#\n"
  "##########################\n";

// No lava at all: it starts on the ground and stays there.
static const char* const MAP_SECCA =
  "nome: Prova secca\nmondo: venere\nstile: maat\nboss: drago\n---\n"
  "######################\n"
  "#....................#\n"
  "#....................#\n"
  "#.......B............#\n"
  "#....................#\n"
  "#....................#\n"
  "#....................#\n"
  "#....................#\n"
  "#........12..........#\n"
  "#........34..........#\n"
  "######################\n";

// A lake closed by walls, with the acid as its only shore: the dragon would have nowhere to come out near the heroes (it
// stayed in the middle, the fights did not end): refused.
static const char* const MAP_VASCA =
  "nome: Prova vasca\nmondo: venere\nstile: maat\nboss: drago\n---\n"
  "######################\n"
  "#....................#\n"
  "#...############.....#\n"
  "#...#LLLLLLLLLL#.....#\n"
  "#...#LLLLBLLLLL#.....#\n"
  "#...#LLLLLLLLLL#.....#\n"
  "#...#AAAAAAAAAA#.....#\n"
  "#....................#\n"
  "#....................#\n"
  "#........12..........#\n"
  "#........34..........#\n"
  "######################\n";

// The two lakes of Prova ponte with a calendar of their own: the lava rises every 20 s (+-5) for 5 s.
static const char* const MAP_PIENA =
  "nome: Prova piena\nmondo: venere\nstile: maat\nboss: drago\npiena: 20 5\n---\n"
  "##########################\n"
  "#........................#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLBLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#..LLLLLLLL..LLLLLLLLL...#\n"
  "#...lll..................#\n"
  "#........................#\n"
  "#.........12.............#\n"
  "#.........34.............#\n"
  "##########################\n";

static void use_custom(const char* text) {
  char path[160];
  snprintf(path, sizeof(path), "%s/venere_boss.txt", save_dir("mappe"));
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
  snprintf(path, sizeof(path), "%s/venere_boss.txt", save_dir("mappe"));
  unlink(path);
  unsetenv("PUPAZZI_MAPS");
  maps_init();
}

// 20000 frames with two heroes running round the arena: whether it ever went out of the arena, into an obstacle on the
// ground, how long its longest move and its longest time under the lava or in the air lasted, the moves it made.
struct Run { int outside, inside, longest, under_max, air_max, acts[DA_COUNT]; };
static Run run_around(int n) {
  Run r;
  memset(&r, 0, sizeof(r));
  const ZoneDef& z = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
  const float rx = 0.36f * (z.wx1 - z.wx0), rz = 0.36f * (z.wz1 - z.wz0);
  int prev = DA_NONE, under = 0, air = 0;
  int jump[MAX_PLAYERS] = { 0 };
  Vec3 last_p[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) last_p[i] = g.pl[i].pos;
  for (int f = 0; f < n; ++f) {
    if (f == n * 3 / 10) g.boss.hp = g.boss.hp_max * 0.6f;
    if (f == n * 6 / 10) g.boss.hp = g.boss.hp_max * 0.3f;
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {
      Player& p = g.pl[i];
      p.invuln = 2;
      if (!p.alive) continue;
      const float a = 0.5f * (float)f * DT + D_PI * (float)i;
      pad_to(i, c.x + rx * d_sin(a) - p.pos.x, c.z + rz * d_cos(a) - p.pos.z);
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    step();
    const Boss& b = g.boss;
    if (!b.alive) break;
    if (b.act >= 0 && b.act < DA_COUNT && b.act != prev) r.acts[b.act]++;
    prev = b.act;
    if (b.act != DA_NONE && b.act_t > r.longest) r.longest = b.act_t;
    under = b.under && b.fly_h < BOSS_ALOFT ? under + 1 : 0;
    air = b.fly_h > 0.0f ? air + 1 : 0;
    r.under_max = under > r.under_max ? under : r.under_max;
    r.air_max = air > r.air_max ? air : r.air_max;
    if (level_zone_at(&g.L, b.pos.x, b.pos.z) != g.zone) r.outside++;
    if (!b.under && b.fly_h <= 0.0f && !level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, boss_r(g) - 0.3f, PL_STEP, BODY_WALK)) r.inside++;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return r;
}

TEST_CASE("15) mai bloccato: 20000 fotogrammi con due eroi che corrono nell'arena, mai fuori dall'arena ne' dentro un ostacolo fuori dalla lava") {
  arena(2, "01");
  const Run r = run_around(20000);
  snprintf(buf, sizeof(buf), "fuori dall'arena %d, dentro un ostacolo %d; la mossa piu' lunga %d fotogrammi, sotto la lava al piu' %d di fila, in aria %d; mosse: "
           "nuotate %d, uscite %d, soffi %d, code %d, bolle %d, tuffi %d, ruggiti %d, voli %d, picchiate %d, a terra %d", r.outside, r.inside, r.longest,
           r.under_max, r.air_max, r.acts[DA_SWIM], r.acts[DA_EMERGE], r.acts[DA_BREATH], r.acts[DA_TAIL], r.acts[DA_BUBBLES], r.acts[DA_DIVE], r.acts[DA_ROAR],
           r.acts[DA_FLY], r.acts[DA_SWOOP], r.acts[DA_DAZED]);
  EXPECT(r.outside == 0 && r.inside == 0 && r.longest < 1100 && r.under_max < 1100 && r.air_max < 700 && r.acts[DA_SWIM] > 5 && r.acts[DA_EMERGE] > 5 &&
             r.acts[DA_BREATH] + r.acts[DA_BUBBLES] + r.acts[DA_TAIL] > 10 && r.acts[DA_DIVE] > 3 && r.acts[DA_ROAR] == 2 && r.acts[DA_FLY] > 1 &&
             r.acts[DA_SWOOP] > 0,
         buf);
}

TEST_CASE("16) le arene fatte a mano: sotto il ponte da un lago all'altro; senza lava a terra, mai bloccato; il lago chiuso da muri con l'acido come "
          "unica riva rifiutato") {
  // The rule of maps/LEGGIMI.txt (the shore within 9 m of every cell), checked by the game: the lake closed by walls and
  // acid refused with a message that says where; the arenas with a shore near everyone (the two lakes, the one with no
  // lava, Maat Mons) accepted.
  {
    static Level lv;
    char err[300] = "", err2[300] = "";
    const bool vasca = level_parse(&lv, MAP_VASCA, err, sizeof(err));
    const bool ponte = level_parse(&lv, MAP_PONTE, err2, sizeof(err2)) && level_parse(&lv, MAP_SECCA, err2, sizeof(err2)) &&
                       level_parse(&lv, MAP_PIENA, err2, sizeof(err2));
    snprintf(buf, sizeof(buf), "il lago chiuso da muri con l'acido come riva: rifiutato (%d: \"%s\"); i due laghi, la secca, la piena accettati (%d%s%s)", !vasca, err,
             ponte, err2[0] ? ": " : "", err2);
    EXPECT(!vasca && strstr(err, "riva") && strstr(err, "riga") && ponte, buf);
  }
  use_custom(MAP_PONTE);
  {
    const bool in = arena(1, "0") && !strcmp(g.L.name, "Prova ponte");
    Boss& b = g.boss;
    const Vec3 start = b.pos;
    // The hero on the far shore of the other lake: it comes out there, past the bridge.
    int bx = -1;
    for (int cx = 0; cx < g.L.W && bx < 0; ++cx)
      if (g.L.cell[2][cx] == C_LAVA && g.L.cell[2][cx + 1] != C_LAVA) bx = cx + 1;   // the bridge: the first ground after the west lake
    int ex = -1;
    for (int cx = g.L.W - 1; cx > 0 && ex < 0; --cx)
      if (g.L.cell[4][cx] == C_LAVA) ex = cx;
    const Vec3 hero = cell_center(&g.L, ex + 1, 4);
    int outs = 0, east = 0, wake_off = 0;
    for (int f = 0; f < 3000 && outs < 2; ++f) {
      put(0, hero);
      keep_alive();
      g.pl[0].invuln = 10;
      const int was = b.act;
      step();
      if (b.act == DA_EMERGE && was != DA_EMERGE) {
        outs++;
        east += b.pos.x > cell_center(&g.L, bx, 2).x + 1.0f;
      }
      if (b.under && !mon::lava_under(g, b.pos)) wake_off += wake_items() > 0;
    }
    snprintf(buf, sizeof(buf), "%s (%d): parte nel lago a ovest (%.1f), l'eroe oltre il lago a est: esce %d volte, %d nel lago a est passando sotto il ponte "
             "(la scia sul ponte %d)", g.L.name, in, (double)start.x, outs, east, wake_off);
    EXPECT(in && outs == 2 && east == 2 && wake_off == 0, buf);
    arena(2, "01");
    const Run r = run_around(12000);
    snprintf(buf, sizeof(buf), "%s, 12000 fotogrammi: fuori %d, dentro un ostacolo %d, la mossa piu' lunga %d, sotto la lava al piu' %d di fila; uscite %d, voli %d",
             g.L.name, r.outside, r.inside, r.longest, r.under_max, r.acts[DA_EMERGE], r.acts[DA_FLY]);
    EXPECT(r.outside == 0 && r.inside == 0 && r.longest < 1100 && r.under_max < 1100 && r.acts[DA_EMERGE] > 5 && r.acts[DA_FLY] > 0, buf);
  }
  use_custom(MAP_SECCA);
  {
    const bool in = arena(2, "01") && !strcmp(g.L.name, "Prova secca");
    const bool ground = !g.boss.under;
    const Run r = run_around(12000);
    snprintf(buf, sizeof(buf), "%s (%d): parte a terra (%d); 12000 fotogrammi: fuori %d, dentro un ostacolo %d, la mossa piu' lunga %d; soffi %d, code %d, bolle %d, "
             "ruggiti %d, nuotate %d", g.L.name, in, ground, r.outside, r.inside, r.longest, r.acts[DA_BREATH], r.acts[DA_TAIL], r.acts[DA_BUBBLES], r.acts[DA_ROAR],
             r.acts[DA_SWIM]);
    EXPECT(in && ground && r.outside == 0 && r.inside == 0 && r.longest < 700 && r.acts[DA_BREATH] + r.acts[DA_BUBBLES] > 10 && r.acts[DA_ROAR] == 2 &&
               r.acts[DA_SWIM] == 0,
           buf);
  }
  no_custom();
}

TEST_CASE("17) i giocatori automatici lo battono: in 4, in 2 e da soli, in un tempo vicino a quello del verme e di Fobos e Deimos") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 5 * 3600 }, { 2, "01", 6 * 3600 }, { 1, "0", 7 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti, tra 0,8 e %d; il verme 1,1-1,3, Fobos e Deimos 1,3-1,6), fuori "
             "%.0f%% del tempo, colpi presi %d, cadute %d; uscite %d, soffi %d, code %d, bolle %d, voli %d, la lava sale %d volte", gr.n, gr.chars,
             r.won ? "battuto" : "NON battuto", r.frames, (double)r.frames / 3600.0, gr.limit / 3600, 100.0 * (double)r.out_frames / (double)r.frames, r.hits,
             r.deaths, r.acts[DA_EMERGE], r.acts[DA_BREATH], r.acts[DA_TAIL], r.acts[DA_BUBBLES], r.acts[DA_FLY], r.floods);
    EXPECT(r.won && r.restarts == 0 && r.frames > 3600 * 8 / 10 && r.acts[DA_ROAR] == 2 && r.acts[DA_EMERGE] > 0 && r.acts[DA_FLY] > 0 && r.floods == 2, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("18) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  int f = 0;
  for (; f < 8 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 6 * 3600, buf);
}

TEST_CASE("19) la stessa lotta due volte, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "023");
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 6000; ++f) {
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
  snprintf(buf, sizeof(buf), "6000 fotogrammi con 3 giocatori automatici e le carte: impronte %016llx e %016llx", (unsigned long long)h[0],
           (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// The triangles the dragon draws in this frame (the moving things with it and without it; its shadow and its wake, flat on
// the ground, not counted).
static int dragon_tris(void) {
  static const Mesh* without[4096];
  FrameDesc fd{};
  g.boss.alive = false;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int n = 0;
  for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
  g.boss.alive = true;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int tris = 0;
  for (int i = 0; i < fd.nitems; ++i) {
    const DrawItem& it = fd.items[i];
    if ((it.flags & ITEM_STATIC) || !it.mesh) continue;
    bool common = false, flat = true;
    for (int k = 0; k < n && !common; ++k) common = without[k] == it.mesh;
    for (int k = 1; k < it.mesh->nv && flat; ++k) flat = fabsf(it.mesh->v[k].y - it.mesh->v[0].y) < 0.005f;
    if (!common && !flat) tris += it.mesh->nt;
  }
  return tris;
}

TEST_CASE("20) quanti triangoli: il drago tra 1.200 e 1.800 in ogni posa fuori dalla lava e in aria, pochi sotto") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, under = 1 << 30, under_most = 0, seen[DA_COUNT] = { 0 }, top[DA_COUNT] = { 0 };
  view_camera(v, g, CAM_CUT_PLAY);
  for (int f = 0; f < 6000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    if (f == 3000) last_phase();
    step();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = dragon_tris();
    if (b.under && b.fly_h < BOSS_ALOFT && b.act != DA_FLY) {
      under = t < under ? t : under;
      under_most = t > under_most ? t : under_most;
      continue;
    }
    if (b.act >= 0 && b.act < DA_COUNT) {
      seen[b.act]++;
      top[b.act] = t > top[b.act] ? t : top[b.act];
    }
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  snprintf(buf, sizeof(buf), "il drago fuori dalla lava o in aria: da %d a %d triangoli (le pose viste e i loro massimi: esce %d/%d, soffia %d/%d, "
           "coda %d/%d, bolle %d/%d, si tuffa %d/%d, ruggisce %d/%d, vola %d/%d, picchiata %d/%d, fermo %d/%d, a terra %d/%d); sotto la lava da %d a %d",
           least, most, seen[DA_EMERGE], top[DA_EMERGE], seen[DA_BREATH], top[DA_BREATH], seen[DA_TAIL], top[DA_TAIL], seen[DA_BUBBLES], top[DA_BUBBLES],
           seen[DA_DIVE], top[DA_DIVE], seen[DA_ROAR], top[DA_ROAR], seen[DA_FLY], top[DA_FLY], seen[DA_SWOOP], top[DA_SWOOP], seen[DA_REST], top[DA_REST],
           seen[DA_DAZED], top[DA_DAZED], under, under_most);
  EXPECT(least >= 1200 && most <= 1800 && under_most <= 300 && seen[DA_BREATH] + seen[DA_BUBBLES] > 0 && seen[DA_FLY] > 0 && seen[DA_DAZED] > 0, buf);
}

// --- 21) the lava of the roars is never lost ---------------------------------------------------------------------------

// What the lava does in the next frames (heroes kept alive and out of harm's way): announcements; floods that ended, and
// the shortest of those seen whole; the frames of crust lava of the first one, from now until it ends.
struct Floods { int warns, highs, shortest, first; };
static Floods watch_floods(int frames) {
  Floods o = { 0, 0, 1 << 30, 0 };
  int prev = g.flood, len = 0;
  bool whole = g.flood != FLOOD_HIGH, first = true;
  for (int f = 0; f < frames; ++f) {
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
    step();
    if (g.flood == FLOOD_WARN && prev != FLOOD_WARN) o.warns++;
    if (g.flood == FLOOD_HIGH) {
      len++;
      if (first) o.first++;
    } else if (prev == FLOOD_HIGH) {
      o.highs++;
      if (whole && len < o.shortest) o.shortest = len;
      len = 0;
      whole = true;
      first = false;
    }
    prev = g.flood;
  }
  return o;
}

// The dragon roars now, as at 2/3 (stage 1) or at 1/3 (stage 2), wherever the lava is: the lava rises for 8 s.
static void roar_now(int stage) {
  g.boss.stage = stage;
  boss_force_act(g, DA_ROAR);
}

// Frames of the crust being lava from now on, with the second roar `delay` frames after the first (stage 1, then 2): how
// many after the second, the shortest flood, announcements and floods; in *phase the lava's phase at the second roar.
static Floods two_roars(int delay, int* phase) {
  roar_now(1);
  for (int f = 0; f < delay; ++f) {
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
    step();
  }
  *phase = g.flood;
  roar_now(2);
  return watch_floods(2400);
}

TEST_CASE("21) la lava dei ruggiti non si perde: il secondo pochi secondi dopo il primo (nell'attesa, nell'annuncio, nella piena, nel raffreddamento), "
          "durante una piena del calendario di un'arena fatta a mano; mai un annuncio senza la sua piena intera") {
  // The second roar D frames after the first: from it the crust stays lava 8 s at least (one flood that lasts, or a
  // second one), every flood whole (never one of a frame), never two announcements for one flood.
  static const int DELAY[5] = { 60, 250, 450, 840, 1000 };
  static const char* const PHASE[4] = { "giu'", "annuncio", "piena", "raffreddamento" };
  char line[700] = "";
  bool ok = true;
  for (int k = 0; k < 5; ++k) {
    arena(2, "01");
    out_at_shore();
    int phase = 0;
    const Floods o = two_roars(DELAY[k], &phase);
    ok &= o.first >= 8 * 60 && o.highs >= 1 && o.shortest >= 8 * 60 && o.warns <= o.highs;
    char one[160];
    snprintf(one, sizeof(one), "%s D=%d (%s): la crosta lava %d fotogrammi dal secondo, piene %d (la piu' corta %d), annunci %d", k ? ";" : "", DELAY[k],
             PHASE[phase & 3], o.first, o.highs, o.shortest == 1 << 30 ? 0 : o.shortest, o.warns);
    strncat(line, one, sizeof(line) - strlen(line) - 1);
  }
  snprintf(buf, sizeof(buf), "il secondo ruggito D fotogrammi dopo il primo:%s", line);
  EXPECT(ok, buf);

  // A hand-made arena with its own calendar (piena: 20 5): a roar while its flood is announced and while it is up: from
  // the roar the crust stays lava 8 s at least.
  use_custom(MAP_PIENA);
  int got[2] = { 0, 0 }, phase[2] = { -1, -1 };
  bool in = true;
  for (int k = 0; k < 2; ++k) {
    in &= arena(2, "01") && !strcmp(g.L.name, "Prova piena") && g.L.flood_every == 20;
    out_at_shore();
    const int want = k == 0 ? FLOOD_WARN : FLOOD_HIGH;
    for (int f = 0; f < 3000 && !(g.flood == want && g.flood_t == 60); ++f) {
      keep_alive();
      for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
      g.boss.cd = 300;                                // (it stays out of the lava, resting)
      step();
    }
    phase[k] = g.flood;
    roar_now(1);
    got[k] = watch_floods(1500).first;
  }
  no_custom();
  snprintf(buf, sizeof(buf), "arena con la piena del calendario (%d): il ruggito durante l'annuncio (%d): la crosta lava %d fotogrammi dopo; durante la "
           "piena (%d): %d", in, phase[0], got[0], phase[1], got[1]);
  EXPECT(in && phase[0] == FLOOD_WARN && phase[1] == FLOOD_HIGH && got[0] >= 8 * 60 && got[1] >= 8 * 60, buf);
}

// --- 22) a bot at the shore never jumps into the lake ----------------------------------------------------------------------

TEST_CASE("22) un giocatore automatico sulla riva, il drago fuori dalla lava in mezzo al lago: non salta mai nella lava (fermo davanti "
          "al lago, il salto per sbloccarsi lo buttava dentro)") {
  // Every few cells of the shore, each hero that burns (Zolfo walks on it), alone, with the dragon resting out of the lava
  // where it starts (the middle of the lake): 600 frames of the bot, how many with the feet on what burns.
  static const char* const CH[3] = { "0", "1", "2" };
  int scenes = 0, worst = 0, wx = -1, wz = -1, wch = -1;
  for (int h = 0; h < 3; ++h) {
    arena(1, CH[h]);
    const Vec3 mid = g.boss.pos;
    Shore sh[256];
    mainland(false);
    const int ns = shores(sh, 256);
    for (int k = 0; k < ns; k += 5) {
      arena(1, CH[h]);
      const Vec3 at = cell_center(&g.L, sh[k].cx, sh[k].cz);
      put(0, at);
      dragon_out(mid, yaw_of(at.x - mid.x, at.z - mid.z));
      int hot = 0;
      for (int f = 0; f < 600; ++f) {
        g.boss.act_t = -100000;
        memset(g_pads, 0, sizeof(g_pads));
        game_bot_pads(g, g_pads, 1);
        step_hits();
        hot += g.pl[0].hot != HOT_NONE;
      }
      scenes++;
      if (hot > worst) {
        worst = hot;
        wx = sh[k].cx;
        wz = sh[k].cz;
        wch = h;
      }
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "%d prove (3 eroi, la riva ogni 5 caselle): sul caldo al piu' %d fotogrammi su 600 (eroe %d, casella %d,%d)", scenes,
           worst, wch, wx, wz);
  EXPECT(scenes >= 30 && worst == 0, buf);
}

// --- screens ------------------------------------------------------------------------------------------------------------------

// The game screen as a player sees it (640x480, software renderer), in g_shots/NAME.ppm.
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_build_frame(v, g, &fd, 640, 480, &hud);
  RenderStats st;
  const uint32_t* fb = swr_render(&fd, &st);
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

// The dragon from close by (a camera about 11 m from it, from its front-left and above), in g_shots/NAME.ppm: to look at it.
static void portrait(const char* name, float yaw_off = 0.6f) {
  if (!g_shots) return;
  FrameDesc fd{};
  g.msg_t = 0;
  view_build_frame(v, g, &fd, 640, 480, 0);
  const Boss& b = g.boss;
  const Vec3 c = v3(b.pos.x, 2.8f + b.fly_h, b.pos.z), eye = c + dir_yaw(b.face + yaw_off) * 10.0f + v3(0, 4.0f, 0);
  camera_setup(&fd.cam, eye, c, 0.75f, 640.0f / 480.0f, 0.3f, 200.0f);
  RenderStats st;
  const uint32_t* fb = swr_render(&fd, &st);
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

// Three heroes near a shore, invulnerable; the dragon out of the lava there, facing hero 0.
static void scene(int st = 0) {
  arena(3, "012");
  Vec3 lv, h;
  shore_scene(&lv, &h, 5.0f);
  const Vec3 d = normalize(h - lv), side = v3(d.z, 0.0f, -d.x);
  put(0, h);
  put(1, h + side * 3.0f - d * 1.0f);
  put(2, h - side * 3.5f + d * 1.5f);
  for (int i = 0; i < 3; ++i) {
    g.pl[i].invuln = 100000;
    g.pl[i].yaw = yaw_of(lv.x - g.pl[i].pos.x, lv.z - g.pl[i].pos.z);
  }
  g.boss.stage = st;
  dragon_out(lv, yaw_of(h.x - lv.x, h.z - lv.z));
  g.boss.check_t = 1000;
  for (int k = 0; k < 30; ++k) {
    g.boss.act_t = -100000;
    step();
  }
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  // Under the lava, swimming; about to come out (the lava boils, the eyes under it); out, dripping lava.
  scene();
  Vec3 lv = g.boss.pos;
  {
    Vec3 far;                                         // swimming in the open lava of the lake, nearer to the heroes
    mon::lava_nearest(g, g.boss.pos + v3(1.5f, 0, -3.0f), 80.0f, &far, 2.4f);
    dragon_under(far);
    boss_force_act(g, DA_SWIM);
    step(20);
    shot("01_sotto_la_lava");
    dragon_under(lv);
    boss_force_act(g, DA_EMERGE);
    step(30);
    shot("02_la_lava_ribolle");
    step(26);
    shot("03_sta_per_uscire");
    step(12);
    shot("04_esce_grondando_lava");
    step(30);
    shot("05_fuori_sulla_riva");
    g.boss.act = DA_REST;
    g.boss.act_t = -1000;
    portrait("p01_fuori");
    portrait("p02_fuori_di_lato", 1.6f);
  }
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("06_schermo_console");
  view_set_hdmi(v, true);
  // The breath: the chest swells, then the flame.
  scene();
  boss_force_act(g, DA_BREATH);
  step(45);
  shot("07_soffio_gonfia_il_petto");
  portrait("p03_gonfia_il_petto");
  step(30);
  shot("08_soffio_fiamma");
  portrait("p04_fiamma");
  // The tail: cocked, then the sweep.
  scene();
  {
    const Boss& b = g.boss;
    const Vec3 back = v3(b.pos.x, 0.0f, b.pos.z) - dir_yaw(b.face) * 2.5f + v3(d_cos(b.face), 0.0f, -d_sin(b.face)) * 1.0f;
    put(1, back);
  }
  boss_force_act(g, DA_TAIL);
  step(28);
  shot("09_coda_carica");
  portrait("p05_coda_carica", 2.4f);
  step(12);
  shot("10_coda_colpo");
  portrait("p06_coda_colpo", 2.4f);
  // The bubbles.
  scene();
  put(1, g.pl[1].pos + (g.pl[1].pos - g.boss.pos) * 0.8f);
  boss_force_act(g, DA_BUBBLES);
  step(40);
  shot("11_bolle");
  step(40);
  shot("12_bolle_cadono");
  // The roar, angry.
  scene(1);
  boss_force_act(g, DA_ROAR);
  step(30);
  shot("13_ruggito");
  portrait("p07_ruggito");
  // The flight from the lake, round the fight, the swoop, dazed, back.
  scene(2);
  last_phase();
  for (int k = 0; k < 400 && g.boss.act != DA_FLY; ++k) step();
  step(20);
  shot("14_si_alza_dal_lago");
  for (int k = 0; k < 400 && g.boss.act != DA_SWOOP; ++k) step();
  shot("15_in_volo");
  portrait("p08_in_volo", 1.2f);
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("15_in_volo_console");
  view_set_hdmi(v, true);
  view_camera(v, g, CAM_CUT);
  step(45);
  shot("16_picchiata");
  for (int k = 0; k < 100 && g.boss.act != DA_DAZED; ++k) step();
  step(30);
  shot("17_stordito");
  portrait("p09_stordito");
  for (int k = 0; k < 400 && g.boss.act != DA_DIVE; ++k) step();
  step(20);
  shot("18_si_tuffa");
  // Beaten.
  scene();
  g.boss.hp = 0.0f;
  step(10);
  shot("19_sconfitto");
  step(50);
  shot("20_sconfitto_affonda");
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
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
    printf("manca l'arena del drago\n");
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

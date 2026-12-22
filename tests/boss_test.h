// Shared by the tests of the planets from 0.12 on, their monsters and their boss (included by one test program each, not a unit of its
// own; what a program does not use costs it nothing): the arena
// with n heroes and nobody else around, heroes that stand, walk out of the marks or are driven by the computer, whole fights, the
// pictures. Each program defines before including it:
//   BT_WORLD, BT_BOSS   its planet and its boss (WORLD_SATURNO, BOSS_GUARDIANO)
//   BT_ACTS             how many moves it has (Boss::act)
//   BT_BASE             the temporary folder ("/tmp/pupazzi_test_saturno_boss_XXXXXX")
#pragma once
#pragma GCC diagnostic ignored "-Wunused-function"
#include "game/sim/game_int.h"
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

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)
static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = BT_BASE;
static char buf[2000];
static int g_snd[NSOUNDS];
static const char* g_shots;        // --immagini DIR
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == BT_WORLD && maps_is_boss(i)) return i;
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
// fight does not make the next one shorter: every group meets the same boss, alone or after the others).
static void open_fight_game(const char* chars, int k) {
  char name[48];
  snprintf(name, sizeof(name), "lotte_%s_%d", chars, k);
  open_game(save_dir(name));
}

// No monsters, shots or markers: the heroes and the boss remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the boss with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == BT_WORLD && g.L.boss == BT_BOSS;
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

// A spot of the ring at distance r from the boss towards yaw where a hero stands on free ground, away from the edge of the void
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

// The other heroes far away from p, on the ring at the opposite side.
static void park_others(int keep, Vec3 p) {
  const float yaw = yaw_of(g.boss.pos.x - p.x, g.boss.pos.z - p.z);
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && i != keep) put(i, on_ring(8.0f, yaw + 0.5f * (float)(i - 1)));
}

static bool over_hole(int i) { return level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z) || !g.pl[i].alive; }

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
  for (int k = 0; k < MAX_MONSTERS; ++k)                 // (nor through the body of a big monster)
    if (g.mo[k].alive && !MONS[g.mo[k].type].flying && (monster_r(g.mo[k]) > 0.6f || MONS[g.mo[k].type].planted) && dist2d(q, g.mo[k].pos) < monster_r(g.mo[k]) + PL_R - 0.05f) return false;
  return level_zone_at(&g.L, q.x, q.z) == g.zone && level_body_ok(&g.L, q.x, q.z, feet, PL_R - 0.02f, PL_STEP, BODY_WALK) &&
         !level_pit_near(&g.L, q.x, q.z, 0.15f);
}

// Is mark m of a blow still to come, and has it been there for `lag` frames?
static bool to_come(const Marker& m, int lag) {
  return m.alive && (m.kind == MK_LOB || m.kind == MK_LANE || (m.kind == MK_SWEEP && m.t < m.fire_at)) && m.t >= lag;   // (a lane
                                                     // strikes as long as it is there)
}
static bool in_marks(Vec3 p, float tol, int lag) {
  for (int k = 0; k < MAX_MARKERS; ++k)
    if (to_come(g.mk[k], lag) && in_mark(g.mk[k], p, tol)) return true;
  return false;
}

// Walking from p along u and stopping after `stop` metres, is a hero out of every mark seen when it strikes?
static bool out_in_time(Vec3 p, Vec3 u, float stop, int lag, float speed = 4.5f) {
  const float v = speed * DT;                          // (the slowest hero goes at 4.7: a little for starting)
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
// no straight way out. (0.14: in a current d is where he pushes the stick, the way is where he goes, carried by it; the soonest out;
// last: the way they are already going, kept as long as it gets them out in time.)
static int way_out(int i, int lag, Vec3* d, const Vec3* last = 0) {
  const Vec3 p = v3(g.pl[i].pos.x, 0.0f, g.pl[i].pos.z);
  if (!in_marks(p, PL_R + 0.05f, lag)) return 0;
  float best = 1e6f, late = 1e6f, fx = 0.0f, fz = 0.0f;
  const bool flow = g.L.flow_cells > 0 && !pl_waterborn(g.pl[i]) && flow_at(g, p, &fx, &fz);
  Vec3 late_d = v3(0, 0, 0);
  for (int k = 0; k < 24; ++k) {
    const Vec3 stick = dir_yaw(D_TWO_PI * (float)k / 24.0f);
    Vec3 u = stick;
    float speed = 4.5f;
    if (flow) {
      const Vec3 e = v3(stick.x * 4.5f + fx, 0.0f, stick.z * 4.5f + fz);
      speed = sqrtf(e.x * e.x + e.z * e.z);
      u = e * (1.0f / speed);
    }
    const float slow = 4.5f / speed, less = last && last->x * stick.x + last->z * stick.z > 0.99f ? 50.0f : 0.0f;
    for (float s = 0.15f; s < 6.0f && s * slow - less < best; s += 0.15f) {
      const Vec3 q = p + u * s;
      if (!walkable(q, g.pl[i].pos.y)) break;
      if (in_marks(q, PL_R + 0.1f, lag)) continue;
      if (out_in_time(p, u, s, lag, speed)) {
        best = s * slow - less;
        *d = stick;
      } else if (s * slow < late) {
        late = s * slow;
        late_d = stick;
      }
    }
  }
  if (best > 1e5f && late < 1e5f) *d = late_d;
  return best < 1e5f || late < 1e5f ? 1 : -1;
}

// The front of the nearest wave still running that has not reached hero i yet: how far it is from them (1e9: none).
static inline float wave_dist(int i) {
  float best = 1e9f;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_WAVE || ((m.hitmask >> i) & 1u)) continue;
    const float d = dist2d(g.pl[i].pos, m.pos) - wave_front(m);
    if (d > -0.3f && d < best) best = d;
  }
  return best;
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

// Triangles of the moving things of the frame, as the game would draw it now (the fixed geometry of the map is not counted).
static int frame_tris(void) {
  static Hud hud;
  FrameDesc fd{};
  view_camera(v, g, CAM_CUT_PLAY);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  int n = 0;
  for (int i = 0; i < fd.nitems; ++i)
    if (!(fd.items[i].flags & ITEM_STATIC) && fd.items[i].mesh) n += fd.items[i].mesh->nt;
  return n;
}

// Map k of the planet (0..2, 3 its arena) with n heroes of `chars`, in its zone `zone`, nobody else around.
static bool field(int k, int n, const char* chars, int zone = 0) {
  int map = -1;
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == BT_WORLD && k-- == 0) map = i;
  if (map < 0) return false;
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, map, n, chars);
  if (zone > 0) {
    g.zone = zone;
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (g.pl[i].active) put(i, g.L.zones[zone].start[i]);
  }
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == BT_WORLD;
}

// --- fights: whole games with the bots -----------------------------------------------------------------------------------

struct Fight {
  bool won;
  int frames, beaten, deaths, falls, wipes, restarts, hits, exposed;
  int hit_by[BT_ACTS + 1], moves[BT_ACTS + 1];
  float boss_hp;
};

static Fight fight(int n, const char* chars, int max_frames, int pre) {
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
  int prev = -1, was_exposed = 0;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (!b.alive && b.dead_t > 0 && r.beaten == 0) r.beaten = f + 1;
    if (b.alive && b.act != prev && b.act >= 0 && b.act < BT_ACTS) r.moves[b.act]++;
    prev = b.alive ? b.act : -1;
    r.exposed += b.exposed && !was_exposed;
    was_exposed = b.exposed;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f && g.pl[i].hurt == 10) {
        r.hits++;
        r.hit_by[b.act >= 0 && b.act < BT_ACTS ? b.act : BT_ACTS]++;
        if (g_trace > 0)
          printf("    f%5d colpito G%d a %5.1f %5.1f (%.1f m dal boss): %.0f, azione %d/%d\n", f, i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z,
                 (double)dist2d(g.pl[i].pos, b.pos), (double)(hp[i] - g.pl[i].hp), b.act, b.act_t);
      }
      hp[i] = g.pl[i].alive ? g.pl[i].hp : 0.0f;
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d vita %4.0f az %d/%3d fase %d scoperto %d bers %d |", f, (double)b.hp, b.act, b.act_t, b.stage + 1, b.exposed, b.target);
      for (int i = 0; i < n; ++i)
        printf(" G%d %5.1f %5.1f v %3.0f%s", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, (double)g.pl[i].hp, g.pl[i].alive ? "" : "x");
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
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti), cadute %d (nel vuoto %d), zone rifatte %d, mappe da capo %d, scoperto %d volte, "
         "mosse", n, chars, k + 1, r.won ? "battuto" : "NON battuto", len, (double)len / 3600.0, r.deaths, r.falls, r.wipes, r.restarts, r.exposed);
  for (int a = 0; a < BT_ACTS; ++a) printf(" %d", r.moves[a]);
  printf(", colpi presi %d (per mossa", r.hits);
  for (int a = 0; a <= BT_ACTS; ++a) printf(" %d", r.hit_by[a]);
  printf(")\n");
  fflush(stdout);
}

// Whole fights with 4, 2 and 1 bots, `per` for each group (--lotte N), the marks on the ground seen `lag` frames late (--ritardo F).
static void fights(int per, int lag) {
  printf("lotte con i giocatori automatici (ritardo %d fotogrammi sui segni a terra)\n", lag);
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 4, "4560", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 2, "06", 30000 }, { 1, "0", 40000 },
                             { 1, "1", 40000 }, { 1, "2", 40000 }, { 1, "3", 40000 }, { 1, "4", 40000 }, { 1, "5", 40000 }, { 1, "6", 40000 } };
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

// --- the pictures ----------------------------------------------------------------------------------------------------------

// (1.0) A monster of `type` alone at c, in zone `zone` of the map being played, and a hero who stands still at h: does it hurt them within a minute?
static bool gets_there(int type, int zone, Vec3 c, Vec3 h) {
  quiet();
  g.zone = zone;
  monster_spawn(g, type, false, &c);
  for (int f = 0; f < 3600; ++f) {
    Player& p = g.pl[0];
    p.pos = h;
    p.vx = p.vz = p.kx = p.kz = 0.0f;
    p.hp = p.hp_max;
    p.invuln = 0;
    g.spawn_wait = 1000000;
    g.phase = PH_FIGHT;
    step(1);
    if (p.hp < p.hp_max) return true;
  }
  return false;
}

// (1.0) The same from `tries` pairs of places at least 6 m apart of zone `zone` of map `map`: how many times it does not. (Every monster on
// foot must: a colossus stayed for ever at a gap too narrow for it, a wolf at four metres from a hero with a rock beside them.)
static int never_there(int map, int zone, int type, int tries, Vec3* from, Vec3* to) {
  const int body = BODY_WALK | BODY_PIT | BODY_HOT;
  uint32_t r = 12345u + 77u * (unsigned)map + (unsigned)zone;
  auto rnd = [&](float a, float b) {
    r = r * 1664525u + 1013904223u;
    return a + (b - a) * (float)(r >> 8) / 16777216.0f;
  };
  auto bush = [&](Vec3 p) {
    int cx, cz;
    return level_cell(&g.L, p.x, p.z, &cx, &cz) && (g.L.cell[cz][cx] == C_BUSH || g.L.cell[cz][cx] == C_GRASS);      // there nobody sees them
  };
  int bad = 0;
  for (int q = 0; q < tries; ++q) {
    game_init(g);
    game_quick_start(g, map, 1, "0");
    step(1);
    const ZoneDef& zd = g.L.zones[zone];
    Vec3 h, c;
    int guard = 0;
    do h = v3(rnd(zd.wx0 + 0.6f, zd.wx1 - 0.6f), 0.0f, rnd(zd.wz0 + 0.6f, zd.wz1 - 0.6f));
    while ((!level_fits(&g.L, zone, h.x, h.z, 0.45f, body) || bush(h)) && ++guard < 999);
    do c = v3(rnd(zd.wx0 + 0.8f, zd.wx1 - 0.8f), 0.0f, rnd(zd.wz0 + 0.8f, zd.wz1 - 0.8f));
    while ((dist2d(h, c) < 6.0f || !level_fits(&g.L, zone, c.x, c.z, 0.75f, body)) && ++guard < 999);
    if (gets_there(type, zone, c, h)) continue;
    bad++;
    *from = c;
    *to = h;
  }
  return bad;
}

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

// The boss from close by (a camera about 9 m from it, from the south and above), in g_shots/NAME.ppm: to look at it.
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

// The main of the program: its options, the save, then the fights (--lotte) or its cases (`extra`: the pictures, called with --immagini).
static int boss_main(int argc, char** argv, void (*extra)(void)) {
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  int per = 0, lag = 0, dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    else if (!strcmp(argv[i], "--lotte")) per = (i + 1 < argc && argv[i + 1][0] != '-') ? atoi(argv[++i]) : 1;
    else if (!strcmp(argv[i], "--ritardo") && i + 1 < argc) lag = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--traccia") && i + 1 < argc) g_trace = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--solo") && i + 1 < argc) g_only = argv[++i];
    else if (dargc < 16) dargv[dargc++] = argv[i];              // (doctest must not see the options of the program)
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
    printf("manca l'arena del boss\n");
    return 1;
  }
  int failed = 0;
  if (per > 0) fights(per, lag);
  else failed = run_tests(dargc, dargv);
  if (g_shots && extra) extra();
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

// Tests of the boss of Mars, Phobos and Deimos (0.8, slice M2: see docs/pianeti/marte.md and the head of
// game/sim/worlds/marte_lune.cpp): one boss with one health and two bodies, one moon down in the arena and
// the other up in the sky, where the camera shows it (or at least its shadow and its meteorites); every attack
// marked on the ground before it hurts (the two lanes of Phobos's roll, the one after the bounce too; the
// circle of the jump and of the change; the lanes of Deimos's three dashes, each before its dash; the spokes
// of its ring of splinters; the circle of every meteorite: whoever stays in the mark is hurt, whoever leaves
// it, or jumps the shock wave or the splinter, is not; no hit at all without a mark half a second old); in the
// air nothing reaches them, in the eclipse they take a quarter; the phases at 2/3 and 1/3 with the card
// choice and the eclipse, faster at every phase; never stuck nor out of the arena, beaten by 1, 2 and 4 bots,
// they beat a hero who stands still, the same fight twice; each moon 1,000-1,500 triangles. The game without a
// frontend (like test_boss) and a save in a temporary directory. The tests use the arena as it is, never fixed
// coordinates.
//   make build/native/test_marte_boss && ./build/native/test_marte_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                    [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for
//   example 01): only that fight, without the tests. --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/marte.h"
#include "game/view/view.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/swr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

using namespace marte;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_marte_boss_XXXXXX";
static char buf[1200];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

// The moons' numbers that the tests check (game/sim/worlds/marte_lune.cpp).
const float FOBOS_R = 1.5f, DEIMOS_R = 0.9f, METEOR_R = 1.1f, SKY_Y = 5.0f, SPOKE_HW = 0.3f;
const float LAND_R[2] = { 2.5f, 2.0f };
const float ROLL_HIT = 24.0f, LAND_HIT = 22.0f, WAVE_HIT = 16.0f, METEOR_HIT = 18.0f, DASH_HIT = 18.0f, SPLINTER_HIT = 12.0f;
const int RING_N[3] = { 8, 10, 12 };

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MARTE && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the moons remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the moons with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_MARTE && g.L.boss == BOSS_FOBOS_DEIMOS;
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
}

static void pad_to(int i, float dx, float dz) {
  const float l = sqrtf(dx * dx + dz * dz);
  g_pads[i].lx = l > 1e-4f ? dx / l : 0.0f;
  g_pads[i].ly = l > 1e-4f ? dz / l : 0.0f;
}

// Room for a hero at p: open ground of the arena's zone.
static bool room(Vec3 p, float r = PL_R + 0.1f) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT);
}

// Open ground around p within r.
static bool open_ground(Vec3 p, float r) {
  if (!room(p)) return false;
  for (int k = 0; k < 12; ++k)
    for (float s = 0.5f; s <= r + 1e-3f; s += 0.5f)
      if (!room(p + dir_yaw(D_TWO_PI * (float)k / 12.0f) * s)) return false;
  return true;
}

// A spot `d` metres from c on open ground (3 m around it), looking first towards pref (radians) and then
// more and more to its sides.
static bool spot(Vec3 c, float d, float pref, Vec3* out) {
  for (int k = 0; k < 128; ++k) {
    const float a = pref + ((k & 1) ? 1.0f : -1.0f) * (float)((k + 1) / 2) * (D_TWO_PI / 64.0f);
    const Vec3 p = c + dir_yaw(a) * d;
    if (!open_ground(p, 3.0f)) continue;
    *out = p;
    return true;
  }
  return false;
}

// The middle of the arena (its zone).
static Vec3 middle(void) {
  const ZoneDef& z = g.L.zones[g.zone];
  return v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
}

// The free spot nearest to the middle of the arena where Phobos fits with a metre to spare (the middle may be
// on the platform).
static Vec3 open_middle(void) {
  const Vec3 c = middle();
  for (float d = 0.0f; d < 12.0f; d += 0.5f)
    for (int k = 0; k < 24; ++k) {
      const Vec3 p = c + dir_yaw(D_TWO_PI * (float)k / 24.0f) * d;
      if (level_fits(&g.L, g.zone, p.x, p.z, FOBOS_R + 1.0f)) return p;
    }
  return g.boss.pos;
}

// The moon down at p (a spot where it fits), still and ready, the target hero 0; no meteorite unless the
// test wants one.
static void moon_at(Vec3 p) {
  Boss& b = g.boss;
  b.pos = v3(p.x, 0.0f, p.z);
  b.act = FD_REST;
  b.act_t = 0;
  b.under = false;
  b.cd = 0;
  b.shots = 1000000;
  b.target = 0;
  b.target_t = 0;
}

static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

static const Marker* find_marker(int kind, Vec3 near, float within) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && dist2d(g.mk[i].pos, near) < within) return &g.mk[i];
  return 0;
}

static int count_markers(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == kind;
  return n;
}

static int count_shots(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == kind;
  return n;
}

// Hits taken by every hero in a frame (the health is then put back).
struct Hits { float dmg[MAX_PLAYERS]; };
static Hits step_hits(void) {
  Hits h;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  step();
  for (int i = 0; i < MAX_PLAYERS; ++i) h.dmg[i] = g.pl[i].active ? hp[i] - g.pl[i].hp : 0.0f;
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

// Is the point p (a hero before the step) inside the mark m (a circle, or a lane), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  if (m.kind == MK_LOB) return dist2d(p, m.pos) <= m.r + tol;
  const Vec3 d = dir_yaw(m.yaw);
  const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * d.x + vz * d.z, lat = vx * d.z - vz * d.x;
  return along >= -tol && along <= m.len + tol && fabsf(lat) <= m.r + tol;
}

// --- where the camera shows the moon in the sky ----------------------------------------------------------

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

// The moon in the sky on the screen: the disc of its drawn radius (about boss_r of that moon), how far from
// the camera its near side is.
struct Disc { float x, y, r, near; bool ok; };
static Disc sky_disc(const Camera& c) {
  const Boss& b = g.boss;
  const float R = (b.form == FORM_FOBOS ? 0.95f : 1.55f) * SKY_SCALE;
  Disc d = { 0.0f, 0.0f, 0.0f, 0.0f, false };
  float ex, ey;
  d.ok = proj(c, b.sky, &d.x, &d.y) && proj(c, b.sky + v3(R, 0.0f, 0.0f), &ex, &ey);
  d.r = fabsf(ex - d.x);
  d.near = length(b.sky - c.eye) - R;
  return d;
}

// Does the moon in the sky (its disc d) hide the point p: on the screen within the disc, farther from the camera?
static bool hides(const Camera& c, const Disc& d, Vec3 p) {
  float x, y;
  return d.ok && proj(c, p, &x, &y) && (x - d.x) * (x - d.x) + (y - d.y) * (y - d.y) < d.r * d.r && length(p - c.eye) > d.near;
}

// Points of the mark m on the ground: a lane along its middle, a circle its middle and its rim, a wave its front.
static int mark_points(const Marker& m, Vec3* p, int max) {
  int n = 0;
  if (m.kind == MK_LANE) {
    const Vec3 d = dir_yaw(m.yaw);
    const float step = fmaxf(0.5f, m.len / (float)(max - 1));
    for (float t = 0.0f; t <= m.len + 0.01f && n < max; t += step) p[n++] = m.pos + d * t;
    return n;
  }
  const float rr = m.kind == MK_WAVE ? wave_front(m) : 0.9f * m.r;
  if (m.kind != MK_WAVE) p[n++] = m.pos;
  for (int j = 0; j < 12 && n < max; ++j) p[n++] = m.pos + dir_yaw(D_TWO_PI * (float)j / 12.0f) * rr;
  return n;
}

// --- fights: whole games with the bots ------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits;
  int acts[FD_COUNT];
  int hit_by[FD_COUNT + 2];       // hits taken during each move of the moon down (FD_COUNT: at the start; +1: meteorites)
  int meteors, bounces, splinters;
  // (with the camera) frames looked at; the moon in the sky in the picture, whole below the bars, at the top; its shadow,
  // away from the moon down; what it hides (out of the eclipse and of the change): a hero, the moon down, points of the marks
  int looks, sky_seen, sky_whole, sky_top, shade_seen, shade_clear, hide_hero, hide_moon, mark_pts, mark_hidden;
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
  int prev = FD_NONE, prev_t = 0, prev_lanes = 0;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && (b.act != prev || b.act_t < prev_t) && b.act >= 0 && b.act < FD_COUNT) r.acts[b.act]++;
    if (b.alive && b.act == FD_ROLL && prev_lanes == 1 && b.stuck_n == 0 && b.act_t > b.wind) r.bounces++;
    prev_lanes = b.alive && b.act == FD_ROLL ? b.stuck_n : 0;
    prev = b.alive ? b.act : FD_NONE;
    prev_t = b.act_t;
    for (int k = 0; k < MAX_SHOTS; ++k) {
      r.meteors += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
      r.splinters += g.sh[k].alive && g.sh[k].kind == SK_SPLINTER && g.sh[k].life == 1;
    }
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f) {
        r.hits++;
        bool meteor = false;
        for (int k = 0; k < MAX_MARKERS; ++k)
          meteor |= g.mk[k].alive && g.mk[k].kind == MK_BLAST && g.mk[k].t <= 1 && dist2d(g.mk[k].pos, g.pl[i].pos) < 2.0f;
        r.hit_by[meteor ? FD_COUNT + 1 : (b.act >= 0 && b.act < FD_COUNT ? b.act : FD_COUNT)]++;
      }
      hp[i] = g.pl[i].hp;
    }
    if (look && b.alive && f % 10 == 0) {
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, 0);
      const Camera& c = fd.cam;
      const Disc d = sky_disc(c);
      r.looks++;
      r.sky_seen += d.ok && d.x >= 0.0f && d.x < 320.0f && d.y >= 0.0f && d.y < 240.0f;
      // (whole: in the picture and below the HUD, which at the left goes lower, with the faces of the heroes)
      r.sky_whole += d.ok && d.x - d.r >= 0.0f && d.x + d.r < 320.0f && d.y - d.r >= (d.x - d.r < 95.0f ? 36.0f : 20.0f) &&
                     d.y + d.r < 240.0f;
      r.sky_top += d.ok && d.y >= 20.0f && d.y < 100.0f;
      float sx, sy;
      if (proj(c, v3(b.sky.x, 0.0f, b.sky.z), &sx, &sy) && sx >= 0.0f && sx < 320.0f && sy >= 0.0f && sy < 240.0f) {
        r.shade_seen++;
        // (not in the eclipse and in the change, when it is over the other one on purpose)
        r.shade_clear += b.act == FD_ROAR || b.act == FD_SWITCH || dist2d(b.sky, b.pos) > boss_r(g) + 1.0f;
      }
      if (b.act != FD_ROAR && b.act != FD_SWITCH) {
        bool hero = false;                              // (their feet, their middle, their head)
        for (int i = 0; i < n; ++i)
          for (int k = 0; k < 3 && g.pl[i].active && g.pl[i].alive; ++k)
            hero |= hides(c, d, g.pl[i].pos + v3(0.0f, 0.1f + 0.8f * (float)k, 0.0f));
        r.hide_hero += hero;
        r.hide_moon += hides(c, d, b.pos + v3(0.0f, boss_r(g), 0.0f)) || hides(c, d, b.pos + v3(0.0f, boss_h(g), 0.0f));
        for (int k = 0; k < MAX_MARKERS; ++k) {
          if (!g.mk[k].alive) continue;
          Vec3 p[24];
          const int np = mark_points(g.mk[k], p, 24);
          for (int j = 0; j < np; ++j) {
            r.mark_pts++;
            r.mark_hidden += hides(c, d, p[j] + v3(0.0f, 0.02f, 0.0f));
          }
        }
      }
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d luna %d %5.1f %5.1f cielo %5.1f %4.1f %5.1f vita %4.0f az %d/%3d in aria %d fase %d bers %d |", f, b.form,
             (double)b.pos.x, (double)b.pos.z, (double)b.sky.x, (double)b.sky.y, (double)b.sky.z, (double)b.hp, b.act, b.act_t, b.under,
             b.stage + 1, b.target);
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
         " (rotolate %d, salti %d, cambi %d, scatti %d, anelli %d, meteoriti %d, altro %d); rotolate %d (rimbalzi %d), salti %d, scatti %d,"
         " anelli %d (schegge %d), cambi %d, eclissi %d, meteoriti %d%s\n",
         n, chars, k + 1, r.won ? "battute" : "NON battute", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts, r.hits,
         r.hit_by[FD_ROLL], r.hit_by[FD_JUMP], r.hit_by[FD_SWITCH], r.hit_by[FD_DASH], r.hit_by[FD_RING], r.hit_by[FD_COUNT + 1],
         r.hit_by[FD_REST] + r.hit_by[FD_ROAR] + r.hit_by[FD_COUNT], r.acts[FD_ROLL], r.bounces, r.acts[FD_JUMP], r.acts[FD_DASH],
         r.acts[FD_RING], r.splinters, r.acts[FD_SWITCH], r.acts[FD_ROAR], r.meteors, r.won ? "" : " (limite)");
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

// --- tests -----------------------------------------------------------------------------------------

TEST_CASE("1) l'arena: Fobos giu' (grande), Deimos su nel cielo sopra la lotta; niente tane ne' tempeste") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  const ZoneDef& z = g.L.zones[g.zone];
  const bool sky_over = b.sky.x > z.wx0 && b.sky.x < z.wx1 && b.sky.z > z.wz0 && b.sky.z < z.wz1;
  const bool fits = level_fits(&g.L, g.zone, b.pos.x, b.pos.z, boss_r(g) - 0.05f);
  snprintf(buf, sizeof(buf), "arena %d: vivo %d, giu' %s (raggio %.1f, altezza %.1f), dentro l'arena e libero %d; il cielo a %.1f m sopra "
           "l'arena %d; tane %d, tempeste ogni %d s", in, b.alive, b.form == FORM_FOBOS ? "Fobos" : "Deimos", (double)boss_r(g),
           (double)boss_h(g), fits, (double)b.sky.y, sky_over, g.L.ndens, g.L.storm_every);
  EXPECT(in && b.alive && b.form == FORM_FOBOS && boss_r(g) == FOBOS_R && fits && fabsf(b.sky.y - SKY_Y) < 0.01f && sky_over &&
             g.L.ndens == 0 && g.L.storm_every == 0,
         buf);
  // The moon in the sky drifts over the fight: 2.5 m north of the middle of the heroes and of the moon down, 5 m
  // to one side, swaying by 1 m (the moon down still): its shadow on open ground, never behind the moon down.
  Vec3 p0 = open_middle(), p1 = p0;
  spot(p0, 5.0f, 0.4f, &p0);
  spot(p1, 6.0f, D_PI + 0.4f, &p1);
  put(0, p0);
  put(1, p1);
  float zoff = 0.0f, side_min = 99.0f, side_max = 0.0f, near_down = 99.0f;
  for (int f = 0; f < 700; ++f) {
    keep_alive();
    put(0, p0);
    put(1, p1);
    g.boss.act = FD_REST;
    g.boss.act_t = 0;
    step();
    g.boss.shots = 1000000;
    const Vec3 m = g.boss.pos;
    float x0 = fminf(p0.x, p1.x), x1 = fmaxf(p0.x, p1.x), z0 = fminf(p0.z, p1.z), z1 = fmaxf(p0.z, p1.z);
    if (dist2d(m, v3(0.5f * (x0 + x1), 0, 0.5f * (z0 + z1))) < 16.0f) {
      x0 = fminf(x0, m.x - boss_r(g)); x1 = fmaxf(x1, m.x + boss_r(g));
      z0 = fminf(z0, m.z - boss_r(g)); z1 = fmaxf(z1, m.z + boss_r(g));
    }
    const float cx = 0.5f * (x0 + x1), cz = 0.5f * (z0 + z1);
    if (f > 500) {
      zoff = fmaxf(zoff, fabsf(g.boss.sky.z - (cz - 2.5f)));
      side_min = fminf(side_min, fabsf(g.boss.sky.x - cx));
      side_max = fmaxf(side_max, fabsf(g.boss.sky.x - cx));
      near_down = fminf(near_down, dist2d(g.boss.sky, m));
    }
  }
  snprintf(buf, sizeof(buf), "con due eroi fermi la luna del cielo sta %.2f m fuori dal suo nord (2,5 m a nord del mezzo della lotta), "
           "da %.1f a %.1f m di lato, a %.1f m d'altezza; la sua ombra ad almeno %.1f m dalla luna giu'", (double)zoff, (double)side_min,
           (double)side_max, (double)g.boss.sky.y, (double)near_down);
  EXPECT(zoff < 0.05f && side_min > 3.9f && side_max < 6.1f && fabsf(g.boss.sky.y - SKY_Y) < 0.01f && near_down > 2.3f, buf);
}

TEST_CASE("2) dove si vede la luna in cielo: in alto, intera, sullo schermo della console e della TV; non copre la lotta ne' i segni") {
  // Whole fights with two bots, looked at with the camera of the TV and of the console's own screen.
  game_set_cards_enabled(g, true);
  Fight r[2];
  for (int lcd = 0; lcd < 2; ++lcd) {
    view_set_hdmi(v, !lcd);
    open_game(save_dir("lotte"));
    r[lcd] = fight(2, "01", 3600, 0, true);
  }
  view_set_hdmi(v, true);
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  // In the picture nearly always, in its top part (below the bars), whole (on the console's screen, closer, its
  // top sometimes behind the HUD); it hides a hero or the moon down at most once in 50 looks, at most 1.5% of the
  // points of the marks on the ground.
  for (int lcd = 0; lcd < 2; ++lcd) {
    const Fight& s = r[lcd];
    const int n = s.looks;
    snprintf(buf, sizeof(buf), "%s: la luna del cielo nell'immagine %d volte su %d (intera sotto l'HUD %d, in alto %d), la sua ombra %d "
             "(lontana dalla luna giu' %d); copre un eroe %d volte, la luna giu' %d, punti dei segni %d su %d; meteoriti %d",
             lcd ? "schermo della console" : "TV", s.sky_seen, n, s.sky_whole, s.sky_top, s.shade_seen, s.shade_clear, s.hide_hero,
             s.hide_moon, s.mark_hidden, s.mark_pts, s.meteors);
    EXPECT(n > 100 && s.sky_seen >= n * 19 / 20 && s.sky_whole >= (lcd ? n * 11 / 20 : n * 9 / 10) && s.sky_top >= n * 3 / 4 &&
               s.shade_seen >= n * 9 / 10 && s.hide_hero <= n / 50 && s.hide_moon <= n / 50 && s.mark_hidden * 200 <= s.mark_pts * 3 &&
               s.meteors > 0,
           buf);
  }
}

// Phobos where it starts, hero 0 6 m from it in a direction where its roll bounces off a wall (looking all
// around); hero 1 3 m along the lane after the bounce if there is room. True if found.
static bool bounce_scene(void) {
  for (int k = 0; k < 48; ++k) {
    arena(2, "01");
    const Vec3 c = g.boss.pos;
    const Vec3 h = c + dir_yaw(D_TWO_PI * (float)k / 48.0f) * 6.0f;
    if (!room(h)) continue;
    moon_at(c);
    put(0, h);
    put(1, middle() + v3(0.0f, 0.0f, 9.0f));
    if (!boss_force_act(g, FD_ROLL) || g.boss.stuck_n != 1 || g.boss.lane < 6.0f + PL_R || dist2d(g.boss.way, g.boss.aim) < 6.0f) continue;
    const Vec3 d2 = normalize(g.boss.way - g.boss.aim), q = g.boss.aim + d2 * 4.0f;
    const Marker* l1 = find_marker(MK_LANE, c, 0.01f);
    if (!room(q) || !l1 || in_mark(*l1, q, 1.0f)) continue;
    put(1, q);
    return true;
  }
  return false;
}

TEST_CASE("3) la rotolata di Fobos e il rimbalzo: le due corsie segnate insieme prima; chi ci resta e' colpito, chi esce no") {
  // Both lanes at once: the first towards the hero up to the wall, the second from where it bounces.
  const bool found = bounce_scene();
  const Boss& b = g.boss;
  const Marker* l1 = find_marker(MK_LANE, g.boss.check, 0.01f);
  const Marker* l2 = find_marker(MK_LANE, g.boss.aim, 0.01f);
  const float v1 = 8.0f;
  snprintf(buf, sizeof(buf), "trovato un rimbalzo (%d): corsia 1 lunga %.1f m fino al muro (%d), corsia 2 dal rimbalzo lunga %.1f m, "
           "segnata subito (%d) e piena al rimbalzo (fotogramma %d, la corsia 1 si riempie in %d)", found, l1 ? (double)l1->len : 0.0,
           l1 ? l1->crash : 0, l2 ? (double)l2->len : 0.0, l2 != 0, l2 ? l2->fire_at : 0, l1 ? l1->fire_at : 0);
  EXPECT(found && l1 && l2 && l1->crash && l2->t == 0 && l1->t == 0 && l1->fire_at == 50 &&
             abs(l2->fire_at - (50 + (int)(b.lane / v1 * 60.0f))) <= 1 && fabsf(l1->len - (b.lane + FOBOS_R)) < 0.01f,
         buf);
  // Both heroes stay: each is hit once, the one on the second lane after the bounce.
  int hit_at[2] = { -1, -1 }, bounce = -1;
  float dmg[2] = { 0, 0 };
  for (int f = 0; f < 400 && g.boss.act == FD_ROLL; ++f) {
    const int lanes = g.boss.stuck_n;
    const Hits h = step_hits();
    if (lanes == 1 && g.boss.stuck_n == 0 && bounce < 0) bounce = f;
    for (int i = 0; i < 2; ++i) {
      if (h.dmg[i] > 0.0f && hit_at[i] < 0) hit_at[i] = f;
      dmg[i] += h.dmg[i];
    }
  }
  const float hit = ROLL_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "fermi: il primo colpito al fotogramma %d (%.1f di danno), rimbalzo al %d, il secondo colpito al %d (%.1f); "
           "poi riposa (%d)", hit_at[0], (double)dmg[0], bounce, hit_at[1], (double)dmg[1], g.boss.act);
  EXPECT(hit_at[0] >= 50 && bounce > hit_at[0] && hit_at[1] > bounce && fabsf(dmg[0] - hit) < 0.01f && fabsf(dmg[1] - hit) < 0.01f &&
             g.boss.act == FD_REST,
         buf);
  // Both see the lanes and walk out of their own sideways, on the side away from the other one: nothing.
  bounce_scene();
  const Marker* lane[2] = { find_marker(MK_LANE, g.boss.check, 0.01f), find_marker(MK_LANE, g.boss.aim, 0.01f) };
  Vec3 go[2] = { v3(0, 0, 0), v3(0, 0, 0) };
  for (int i = 0; i < 2 && lane[0] && lane[1]; ++i) {
    const Vec3 d = dir_yaw(lane[i]->yaw), p = g.pl[i].pos;
    for (int k = 0; k < 4; ++k) {
      const Vec3 out = v3(d.z, 0.0f, -d.x) * ((k & 1) ? -1.0f : 1.0f), q = p + out * (k < 2 ? 2.5f : 3.5f);
      if (room(q) && !in_mark(*lane[0], q, PL_R + 0.2f) && !in_mark(*lane[1], q, PL_R + 0.2f)) {
        go[i] = out;
        break;
      }
    }
  }
  float got = 0.0f;
  int frames = 0;
  for (; frames < 400 && g.boss.act == FD_ROLL; ++frames) {
    for (int i = 0; i < 2; ++i) {
      if (frames < 30) pad_to(i, go[i].x, go[i].z);
      else g_pads[i].lx = g_pads[i].ly = 0.0f;
    }
    const Hits h = step_hits();
    got += h.dmg[0] + h.dmg[1];
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "visto le corsie, escono di lato: %.1f di danno (la rotolata dura %d fotogrammi)", (double)got, frames);
  EXPECT(got == 0.0f && frames > 60 && go[0].x + go[0].z != 0.0f && go[1].x + go[1].z != 0.0f, buf);
}

// The jump (or the change, with `change`) onto hero 0, standing still or (with `leave`) walking out of the
// circle as soon as it is marked and jumping the shock wave. The circle: when, how big, how far from the
// hero; the frames to the first hit, the damage.
struct Landed { int mark_at, hit_after; float r, off, dmg; bool waved; };
static Landed land_scene(bool change, bool leave) {
  Landed o = { -1, -1, 0.0f, 99.0f, 0.0f, false };
  arena(1, "0");
  const Vec3 c = g.boss.pos;
  Vec3 h;
  if (!spot(c, 6.0f, D_PI, &h)) return o;
  moon_at(c);
  put(0, h);
  boss_force_act(g, change ? FD_SWITCH : FD_JUMP);
  const int act = g.boss.act;
  for (int f = 0; f < 300; ++f) {
    if (o.mark_at < 0 || !leave) put(0, h);
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, h);
      if (leave) pad_to(0, h.x - c.x, h.z - c.z);       // away from the moon and out of the circle
    }
    if (leave && o.mark_at >= 0 && f == o.mark_at + 40) memset(g_pads, 0, sizeof(g_pads));
    if (leave && o.mark_at >= 0 && f > o.mark_at + 40) jump_waves(0);
    const Hits hh = step_hits();
    o.waved |= newest(MK_WAVE) != 0;
    if (hh.dmg[0] > 0.0f && o.hit_after < 0) {
      o.hit_after = f - (o.mark_at >= 0 ? o.mark_at : 0);
      o.dmg = hh.dmg[0];
    } else if (hh.dmg[0] > 0.0f) {
      o.dmg += hh.dmg[0];
    }
    if (g.boss.act != act && f > 120) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("4) il salto di Fobos: il cerchio di 2,5 m sotto l'eroe un secondo prima, poi la luna e l'onda d'urto; chi resta e' colpito, chi esce e salta l'onda no") {
  const Landed a = land_scene(false, false);
  const float dmg = (LAND_HIT + WAVE_HIT) * diff_dmg(g);
  snprintf(buf, sizeof(buf), "il cerchio di %.1f m sull'eroe (a %.2f m) subito; la luna arriva dopo %d fotogrammi: %.1f di danno (colpo "
           "e onda, %.1f), l'onda %d", (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg, a.waved);
  EXPECT(a.mark_at == 0 && fabsf(a.r - LAND_R[FORM_FOBOS]) < 0.01f && a.off < 0.05f && a.hit_after >= 58 && a.hit_after <= 61 &&
             fabsf(a.dmg - dmg) < 0.01f && a.waved,
         buf);
  const Landed b = land_scene(false, true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va e salta l'onda: %.1f di danno", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.hit_after < 0 && b.dmg == 0.0f && b.waved, buf);
}

TEST_CASE("5) il cambio: la luna giu' vola in cielo, l'altra cade sul cerchio segnato con l'onda; in aria niente le tocca; Deimos e' piu' piccolo") {
  const Landed a = land_scene(true, false);
  const float dmg = LAND_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "il cerchio di %.1f m sull'eroe (a %.2f m) subito; Deimos cade dopo %d fotogrammi: %.1f di danno (almeno "
           "%.1f), l'onda %d; ora giu' %s (raggio %.1f)", (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg, a.waved,
           g.boss.form == FORM_DEIMOS ? "Deimos" : "Fobos", (double)boss_r(g));
  EXPECT(a.mark_at == 0 && fabsf(a.r - LAND_R[FORM_DEIMOS]) < 0.01f && a.off < 1.0f && a.hit_after >= 68 && a.hit_after <= 71 &&
             a.dmg >= dmg - 0.01f && a.waved && g.boss.form == FORM_DEIMOS && boss_r(g) == DEIMOS_R,
         buf);
  const Landed b = land_scene(true, true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va e salta l'onda: %.1f di danno", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);
  // In the air nothing reaches them; nor does anything reach the moon in the sky; down, all of it; in the
  // eclipse, a quarter.
  arena(1, "0");
  moon_at(g.boss.pos);
  boss_force_act(g, FD_SWITCH);
  step(20);
  const float h0 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  explode(g, g.boss.pos, 3.0f, 100.0f, 0, 5.0f, true);
  const bool air = g.boss.under && g.boss.hp == h0;
  for (int f = 0; f < 200 && g.boss.act == FD_SWITCH; ++f) step();
  const float h1 = g.boss.hp;
  explode(g, v3(g.boss.sky.x, 0.0f, g.boss.sky.z), 1.0f, 100.0f, 0, 5.0f, true);
  const bool sky = dist2d(g.boss.sky, g.boss.pos) < 2.5f || g.boss.hp == h1;
  damage_boss(g, 100.0f, 0, false);
  const float down = h1 - g.boss.hp;
  boss_force_act(g, FD_ROAR);
  const float h2 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  const float roar = h2 - g.boss.hp;
  snprintf(buf, sizeof(buf), "in aria: vita %s; l'esplosione sotto la luna del cielo non la tocca (%d); giu' 100 ne tolgono %.0f, "
           "nell'eclissi %.0f", air ? "uguale" : "CAMBIATA", sky, (double)down, (double)roar);
  EXPECT(air && sky && fabsf(down - 100.0f) < 0.01f && fabsf(roar - 25.0f) < 0.01f, buf);
}

TEST_CASE("6) le meteoriti dalla luna in cielo: ognuna col suo cerchio rosso piu' di un secondo prima; chi resta e' colpito, chi esce no") {
  float took[2] = { 0.0f, 0.0f };
  int lead[2] = { -1, -1 }, meteors[2] = { 0, 0 };
  float r[2] = { 0.0f, 0.0f }, from = 99.0f;
  for (int leave = 0; leave < 2; ++leave) {
    arena(1, "0");
    const Vec3 c = g.boss.pos;
    Vec3 h;
    spot(c, 7.0f, D_PI, &h);
    moon_at(c);
    g.boss.act_t = -1000;                                // resting a long while: only the meteorite
    g.boss.shots = 1;
    put(0, h);
    int mark_at = -1;
    for (int f = 0; f < 200; ++f) {
      if (mark_at < 0 || !leave) put(0, h);
      const Hits hh = step_hits();
      for (int k = 0; k < MAX_SHOTS; ++k)
        if (g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1) {
          meteors[leave]++;
          from = fminf(from, length(g.sh[k].pos - g.boss.sky));
        }
      g.boss.shots = 1000000;
      const Marker* mk = newest(MK_LOB);
      if (mark_at < 0 && mk) {
        mark_at = f;
        r[leave] = mk->r;
        if (leave) pad_to(0, 1.0f, 0.0f);
      }
      if (mark_at >= 0 && f == mark_at + 25) memset(g_pads, 0, sizeof(g_pads));
      if (hh.dmg[0] > 0.0f) {
        took[leave] += hh.dmg[0];
        if (lead[leave] < 0 && mark_at >= 0) lead[leave] = f - mark_at;
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
  }
  const float dmg = METEOR_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "una meteorite (%d) dalla luna del cielo (a %.1f m dal suo centro) col cerchio di %.1f m: chi resta e' "
           "colpito %d fotogrammi dopo il cerchio (%.1f di danno, %.1f); chi esce dal cerchio (%d) prende %.1f", meteors[0], (double)from,
           (double)r[0], lead[0], (double)took[0], (double)dmg, meteors[1], (double)took[1]);
  EXPECT(meteors[0] == 1 && meteors[1] == 1 && from < 1.5f && fabsf(r[0] - METEOR_R) < 0.01f && lead[0] >= 60 &&
             fabsf(took[0] - dmg) < 0.01f && took[1] == 0.0f,
         buf);
  // Half as many while the moon down attacks: a minute with it resting, a minute in an endless attack (Deimos
  // spinning: its ring never comes).
  int n[2] = { 0, 0 };
  for (int busy = 0; busy < 2; ++busy) {
    arena(1, "0");
    Vec3 h;
    spot(g.boss.pos, 7.0f, D_PI, &h);
    put(0, h);
    moon_at(g.boss.pos);
    g.boss.shots = 2;
    if (busy) boss_force_act(g, FD_RING);
    for (int f = 0; f < 3600; ++f) {
      keep_alive();
      g.pl[0].invuln = 10;
      g.boss.act_t = busy ? 1 : 0;                       // never the end of the rest, nor the splinters
      step();
      for (int k = 0; k < MAX_SHOTS; ++k) n[busy] += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
    }
  }
  snprintf(buf, sizeof(buf), "in un minuto: %d meteoriti con la luna giu' ferma, %d mentre attacca", n[0], n[1]);
  EXPECT(n[0] >= 23 && n[0] <= 25 && n[1] >= 11 && n[1] <= 13, buf);
}

TEST_CASE("7) i tre scatti di Deimos: tre corsie corte, ognuna segnata prima del suo scatto; chi ci resta e' colpito a ogni scatto, chi esce no") {
  for (int dodge = 0; dodge < 2; ++dodge) {
    arena(1, "1");
    const Vec3 c = open_middle();
    Vec3 h;
    spot(c, 4.5f, 0.0f, &h);
    moon_at(c);
    put(0, h);
    const bool forced = boss_force_act(g, FD_DASH);
    int lanes = 0, hits = 0, wind_min = 1000, overlap = 0, frames = 0, last_lane = -1, fire = 0, early = 0;
    float dmg = 0.0f, vmax = 0.0f, last_yaw = 99.0f;
    Vec3 last_pos = v3(-999, 0, -999), side = v3(0, 0, 0);
    for (; frames < 600 && g.boss.act == FD_DASH; ++frames) {
      const Marker* nl = 0;
      for (int i = 0; i < MAX_MARKERS; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LANE && (!nl || g.mk[i].t < nl->t)) nl = &g.mk[i];
      if (nl && (dist2d(nl->pos, last_pos) > 0.01f || fabsf(nl->yaw - last_yaw) > 1e-4f)) {     // a new lane
        lanes++;
        for (int i = 0; i < MAX_MARKERS; ++i)                 // (one still there, not fading)
          overlap += &g.mk[i] != nl && g.mk[i].alive && g.mk[i].kind == MK_LANE && g.mk[i].life - g.mk[i].t > 4;
        last_pos = nl->pos;
        last_yaw = nl->yaw;
        fire = nl->fire_at - nl->t;                      // frames before its dash
        wind_min = nl->fire_at < wind_min ? nl->fire_at : wind_min;
        const Vec3 d = dir_yaw(nl->yaw), p = g.pl[0].pos;
        const float lat = (p.x - nl->pos.x) * d.z - (p.z - nl->pos.z) * d.x;
        side = v3(d.z, 0.0f, -d.x) * (lat >= 0.0f ? 1.0f : -1.0f);
        if (!room(p + side * 2.5f)) side = side * -1.0f;
        last_lane = frames;
      }
      if (dodge && last_lane >= 0 && frames - last_lane < 22) pad_to(0, side.x, side.z);
      else memset(g_pads, 0, sizeof(g_pads));
      const Vec3 p0 = g.boss.pos;
      const Hits hh = step_hits();
      if (g.boss.act == FD_DASH) vmax = fmaxf(vmax, dist2d(p0, g.boss.pos) / DT);
      if (hh.dmg[0] > 0.0f) {
        hits++;
        dmg += hh.dmg[0];
        if (frames - last_lane < fire) early++;          // a hit before its lane was full
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    if (!dodge) {
      snprintf(buf, sizeof(buf), "forzati (%d): %d corsie una dopo l'altra (sovrapposte %d), ognuna piena prima dello scatto (almeno %d "
               "fotogrammi, colpi prima %d); fermo: colpito %d volte (%.1f di danno, %.1f l'una); a %.1f m/s; %d fotogrammi", forced, lanes,
               overlap, wind_min, early, hits, (double)dmg, (double)(DASH_HIT * diff_dmg(g)), (double)vmax, frames);
      EXPECT(forced && lanes == 3 && overlap == 0 && wind_min >= 36 && early == 0 && hits == 3 &&
                 fabsf(dmg - 3.0f * DASH_HIT * diff_dmg(g)) < 0.01f && vmax > 11.0f && g.boss.act == FD_REST,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "visto ogni corsia esce di lato: %d corsie, %.1f di danno", lanes, (double)dmg);
      EXPECT(lanes == 3 && dmg == 0.0f, buf);
    }
  }
  // Shorter windups and faster at every phase.
  int wind[3];
  float speed[3];
  for (int st = 0; st < 3; ++st) {
    arena(1, "0");
    Vec3 h;
    const Vec3 c = open_middle();
    spot(c, 5.0f, 0.0f, &h);
    moon_at(c);
    put(0, h);
    g.boss.stage = st;
    boss_force_act(g, FD_DASH);
    wind[st] = g.boss.wind;
    speed[st] = 0.0f;
    for (int f = 0; f < 200 && g.boss.act == FD_DASH; ++f) {
      keep_alive();
      g.pl[0].invuln = 10;
      const Vec3 p0 = g.boss.pos;
      step();
      speed[st] = fmaxf(speed[st], dist2d(p0, g.boss.pos) / DT);
    }
  }
  snprintf(buf, sizeof(buf), "nelle tre fasi: corsia segnata %d, %d, %d fotogrammi prima dello scatto, scatto a %.1f, %.1f, %.1f m/s",
           wind[0], wind[1], wind[2], (double)speed[0], (double)speed[1], (double)speed[2]);
  EXPECT(wind[0] > wind[1] && wind[1] > wind[2] && wind[2] >= 30 && speed[0] < speed[1] && speed[1] < speed[2], buf);
}

TEST_CASE("8) l'anello di schegge di Deimos: i raggi segnati mentre gira, una scheggia lenta per raggio; chi sta tra due raggi o salta la scheggia non e' colpito") {
  arena(3, "012");
  const Vec3 c = open_middle();
  moon_at(c);
  Vec3 h0;
  spot(c, 5.0f, 0.0f, &h0);
  put(0, h0);
  g.boss.target = 0;
  const bool forced = boss_force_act(g, FD_RING);
  const int n = count_markers(MK_LANE), wind = g.boss.wind;
  const float a0 = yaw_of(h0.x - c.x, h0.z - c.z), gap = D_TWO_PI / (float)RING_N[0];
  // Hero 1 between two spokes, hero 2 on a spoke, who jumps when the splinter is near.
  int k1 = -1, k2 = -1;
  for (int k = 1; k < RING_N[0] && (k1 < 0 || k2 < 0); ++k) {
    if (k1 < 0 && open_ground(c + dir_yaw(a0 + gap * ((float)k + 0.5f)) * 5.0f, 1.0f)) k1 = k;
    else if (k2 < 0 && open_ground(c + dir_yaw(a0 + gap * (float)k) * 5.0f, 1.0f)) k2 = k;
  }
  const Vec3 h1 = c + dir_yaw(a0 + gap * ((float)k1 + 0.5f)) * 5.0f, h2 = c + dir_yaw(a0 + gap * (float)k2) * 5.0f;
  put(1, h1);
  put(2, h2);
  bool spokes = forced && n == RING_N[0];
  int longer = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_LANE) continue;
    const float k = d_wrap_pi(m.yaw - a0) / gap;
    spokes &= fabsf(k - floorf(k + 0.5f)) < 0.01f && fabsf(m.r - SPOKE_HW) < 0.01f && m.fire_at == wind && dist2d(m.pos, c) < 0.01f;
    longer += m.len > 6.0f;                              // (shorter where something stops the splinters)
  }
  spokes &= longer >= n / 2;
  float dmg[3] = { 0, 0, 0 };
  int fired = -1, splinters = 0, hit0 = -1, frames = 0, hop = 0;
  for (; frames < 500 && g.boss.act == FD_RING; ++frames) {
    put(0, h0);
    put(1, h1);
    for (int k = 0; k < MAX_SHOTS && hop == 0; ++k) {
      const Shot& s = g.sh[k];
      if (s.alive && s.kind == SK_SPLINTER && dist2d(s.pos, h2) < 1.3f && dist2d(s.pos, c) < dist2d(h2, c)) hop = 24;
    }
    g_pads[2].btn = hop > 4 ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
    if (hop > 0) hop--;
    if (g.pl[2].grounded && hop == 0) put(2, h2);
    const Hits hh = step_hits();
    if (fired < 0 && count_shots(SK_SPLINTER) > 0) {
      fired = frames;
      splinters = count_shots(SK_SPLINTER);
    }
    for (int i = 0; i < 3; ++i) dmg[i] += hh.dmg[i];
    if (hh.dmg[0] > 0.0f && hit0 < 0) hit0 = frames;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "forzato (%d): %d raggi segnati, uno verso l'eroe, larghi %.1f m, %d piu' lunghi di 6 m (%s); le schegge "
           "(%d) dopo %d fotogrammi; colpiti: sul raggio %.1f (al %d), tra due raggi %.1f, chi salta %.1f; finito dopo %d fotogrammi "
           "(%d)", forced, n, (double)(2.0f * SPOKE_HW), longer, spokes ? "si" : "NO", splinters, fired, (double)dmg[0], hit0,
           (double)dmg[1], (double)dmg[2], frames, g.boss.act);
  EXPECT(spokes && abs(fired - wind) <= 1 && splinters == RING_N[0] && fabsf(dmg[0] - SPLINTER_HIT * diff_dmg(g)) < 0.01f &&
             hit0 > fired + 30 && dmg[1] == 0.0f && dmg[2] == 0.0f && k1 > 0 && k2 > 0 && g.boss.act == FD_REST,
         buf);
  // More splinters, faster, a shorter spin at every phase.
  int nn[3], ww[3];
  float sp[3];
  for (int st = 0; st < 3; ++st) {
    arena(1, "0");
    moon_at(open_middle());
    g.boss.stage = st;
    boss_force_act(g, FD_RING);
    nn[st] = count_markers(MK_LANE);
    ww[st] = g.boss.wind;
    step(g.boss.wind + 2);
    sp[st] = 0.0f;
    for (int k = 0; k < MAX_SHOTS; ++k)
      if (g.sh[k].alive && g.sh[k].kind == SK_SPLINTER) sp[st] = length(g.sh[k].vel);
  }
  snprintf(buf, sizeof(buf), "nelle tre fasi: %d, %d, %d schegge a %.1f, %.1f, %.1f m/s, dopo %d, %d, %d fotogrammi", nn[0], nn[1], nn[2],
           (double)sp[0], (double)sp[1], (double)sp[2], ww[0], ww[1], ww[2]);
  EXPECT(nn[0] == RING_N[0] && nn[1] == RING_N[1] && nn[2] == RING_N[2] && sp[0] < sp[1] && sp[1] < sp[2] && sp[2] < 6.0f &&
             ww[0] > ww[1] && ww[1] > ww[2] && ww[2] >= 36,
         buf);
}

TEST_CASE("9) nessun colpo delle lune senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  const Vec3 c = middle();
  Vec3 a, b2;
  spot(c, 5.0f, 0.0f, &a);
  spot(c, 8.0f, D_PI, &b2);
  put(0, a);
  put(1, b2);
  static Marker before[MAX_MARKERS];
  static Shot shots[MAX_SHOTS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[4] = { 0, 0, 0, 0 }, frames = 12000;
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
    memcpy(shots, g.sh, sizeof(shots));
    for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    if (!g.boss.alive) break;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].hp >= hp[i] - 0.5f) continue;
      hits++;
      bool marked = false;
      for (int k = 0; k < MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[k];
        if (!m.alive) continue;
        if (m.kind == MK_WAVE && fabsf(wave_front(m) - dist2d(at[i], m.pos)) < 1.0f) {   // the wave: its ring where it runs
          marked = true;
          by_kind[2]++;
        } else if ((m.kind == MK_LOB || m.kind == MK_LANE) && m.t >= 30 && in_mark(m, at[i], PL_R + 0.3f)) {
          marked = true;
          bool splinter = false;
          for (int s = 0; s < MAX_SHOTS; ++s)
            splinter |= shots[s].alive && shots[s].kind == SK_SPLINTER && dist2d(shots[s].pos, at[i]) < 1.2f;
          by_kind[splinter ? 3 : (m.kind == MK_LANE ? 1 : 0)]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, lune: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
        if (getenv("DEBUG_SEGNI")) {                       // (who was hit where, and the marks of the frame before)
          printf("DBG f%d G%d a %.2f %.2f y %.2f danno %.1f; luna %d a %.2f %.2f az %d/%d aim %.2f %.2f\n", f, i + 1,
                 (double)at[i].x, (double)at[i].z, (double)g.pl[i].pos.y, (double)(hp[i] - g.pl[i].hp), g.boss.form,
                 (double)g.boss.pos.x, (double)g.boss.pos.z, g.boss.act, g.boss.act_t, (double)g.boss.aim.x, (double)g.boss.aim.z);
          for (int k = 0; k < MAX_MARKERS; ++k) {
            const Marker& m = before[k];
            if (m.alive)
              printf("    segno %d tipo %d a %.2f %.2f r %.2f t %d/%d d %.2f\n", k, m.kind, (double)m.pos.x, (double)m.pos.z,
                     (double)m.r, m.t, m.life, (double)dist2d(m.pos, at[i]));
          }
        }
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nelle corsie %d, dall'onda %d, dalle schegge sui raggi %d, "
           "senza segno da mezzo secondo %d%s", hits, frames, by_kind[0], by_kind[1], by_kind[2], by_kind[3], bad, why);
  EXPECT(hits >= 20 && by_kind[0] > 0 && by_kind[1] > 0 && by_kind[2] > 0 && by_kind[3] > 0 && bad == 0, buf);
  memset(g_pads, 0, sizeof(g_pads));
}

// What the moons do in a stretch of frames (heroes kept alive, standing still): the meteorites, the attacks
// between two changes at most, the changes, the fastest roll, the shortest windups.
struct Cycle { int meteors, per_form, switches, roll_wind, jump_wind; float roll; };
static Cycle watch_cycle(int frames) {
  Cycle c;
  memset(&c, 0, sizeof(c));
  c.roll_wind = c.jump_wind = 1000;
  int attacks = 0, prev = g.boss.act, prev_t = g.boss.act_t;
  for (int f = 0; f < frames; ++f) {
    keep_alive();
    const Vec3 p0 = g.boss.pos;
    const int was = g.boss.act;
    step();
    const Boss& b = g.boss;
    for (int k = 0; k < MAX_SHOTS; ++k) c.meteors += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
    if (b.act == FD_ROLL && was == FD_ROLL) c.roll = fmaxf(c.roll, dist2d(p0, b.pos) / DT);
    if (b.act != prev || b.act_t < prev_t) {
      if (b.act == FD_ROLL || b.act == FD_JUMP || b.act == FD_DASH || b.act == FD_RING) attacks++;
      if (b.act == FD_ROLL) c.roll_wind = b.wind < c.roll_wind ? b.wind : c.roll_wind;
      if (b.act == FD_JUMP) c.jump_wind = b.wind < c.jump_wind ? b.wind : c.jump_wind;
      if (b.act == FD_SWITCH) {
        c.switches++;
        attacks = 0;
      }
      c.per_form = attacks > c.per_form ? attacks : c.per_form;
    }
    prev = b.act;
    prev_t = b.act_t;
  }
  return c;
}

TEST_CASE("10) a 2/3 e a 1/3 l'eclissi: la luna del cielo viene sopra l'altra, ruggiscono allineate, una meteorite per eroe; poi piu' veloci, piu' meteoriti") {
  arena(2, "01");
  Boss& b = g.boss;
  for (int f = 0; f < 600 && b.act == FD_NONE; ++f) step();
  b.hp = b.hp_max * 0.66f;
  int roar = -1;
  for (int f = 0; f < 900 && roar < 0; ++f) {
    keep_alive();
    step();
    if (b.act == FD_ROAR) roar = f;
  }
  const bool msg1 = !strcmp(g.msg, "SI ARRABBIANO!") && !strcmp(g.msg2, "le lune vanno più veloci") && b.stage == 1;
  // The moon in the sky over the other one from ROAR_ALIGN to ROAR_BACK, then back to its place; a meteorite at each hero.
  // The sky and the world darken meanwhile (BossLook::gloom): a dark veil, the marks on the ground drawn over it.
  float worst = 0.0f, lowest = 99.0f;
  int aligned = 0, meteors = 0, volley_at = -1, veil0 = -1, veil = -1, veil_after = -1, marks_over = 0;
  uint32_t sky = 0xFFFFFF;
  auto frame = [&](FrameDesc* fd) { view_build_frame(v, g, fd, 640, 480, 0); };
  for (int f = 0; f < 200 && b.act == FD_ROAR; ++f) {
    keep_alive();
    const int t = b.act_t + 1;
    step();
    if (t >= ROAR_ALIGN && t < ROAR_BACK) {
      aligned++;
      worst = fmaxf(worst, dist2d(b.sky, b.pos));
      lowest = fminf(lowest, b.sky.y);
    }
    if (t == 2 || t == ROAR_ALIGN + 20) {
      FrameDesc fd{};
      frame(&fd);
      (t == 2 ? veil0 : veil) = (int)(fd.haze_top >> 24);
      if (t > 2) {
        sky = fd.sky_top;
        marks_over = fd.haze_from > 0 && fd.haze_from <= fd.nitems;
      }
    }
    for (int k = 0; k < MAX_SHOTS; ++k)
      if (g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1) {
        meteors++;
        if (volley_at < 0) volley_at = t;
      }
  }
  int up = 0;
  for (; up < 300 && (fabsf(b.sky.y - SKY_Y) > 0.01f || dist2d(b.sky, b.pos) < 3.0f); ++up) {
    keep_alive();
    step();
  }
  snprintf(buf, sizeof(buf), "a 2/3 finiscono la mossa e c'e' l'eclissi (%d fotogrammi dopo), \"%s / %s\", fase %d; allineate per %d "
           "fotogrammi (la luna del cielo a %.2f m in pianta, a %.1f m d'altezza); %d meteoriti al fotogramma %d; di nuovo al suo posto "
           "in %d fotogrammi", roar, g.msg, g.msg2, b.stage + 1, aligned, (double)worst, (double)lowest, meteors, volley_at, up);
  EXPECT(roar > 0 && msg1 && aligned == ROAR_BACK - ROAR_ALIGN && worst < 0.01f && lowest > 5.0f && lowest < 7.0f && meteors == 2 &&
             up < 120,
         buf);
  {
    FrameDesc fd{};
    frame(&fd);
    veil_after = (int)(fd.haze_top >> 24);
  }
  const int sky_sum = (int)((sky >> 16) & 255u) + (int)((sky >> 8) & 255u) + (int)(sky & 255u);
  snprintf(buf, sizeof(buf), "il cielo e il mondo si scuriscono: velo scuro %d/255 all'inizio, %d nell'eclissi (i segni sopra: %d), %d "
           "dopo; il cielo %06X", veil0, veil, marks_over, veil_after, (unsigned)sky);
  EXPECT(veil0 == 0 && veil >= 140 && marks_over && veil_after == 0 && sky_sum < 250, buf);
  for (int f = 0; f < 200 && b.act == FD_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && b.stage < 2; ++f) {
    keep_alive();
    step();
  }
  snprintf(buf, sizeof(buf), "a 1/3: \"%s\", fase %d", g.msg, b.stage + 1);
  EXPECT(!strcmp(g.msg, "SONO FURIOSE!") && b.stage == 2, buf);
  Cycle c[3];
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    Vec3 p0, p1;                                         // two heroes on open ground near the moon (room for its lanes)
    if (spot(g.boss.pos, 6.0f, 0.0f, &p0)) put(0, p0);
    if (spot(g.boss.pos, 7.0f, D_HALF_PI, &p1)) put(1, p1);
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.5f : 0.2f));
    c[st] = watch_cycle(3600);
  }
  snprintf(buf, sizeof(buf), "fasi 1, 2, 3 in un minuto: meteoriti %d, %d, %d; attacchi tra due cambi al piu' %d, %d, %d; cambi %d, %d, "
           "%d; rotolata a %.1f, %.1f, %.1f m/s; corsia della rotolata %d, %d, %d fotogrammi; cerchio del salto %d, %d, %d",
           c[0].meteors, c[1].meteors, c[2].meteors, c[0].per_form, c[1].per_form, c[2].per_form, c[0].switches, c[1].switches,
           c[2].switches, (double)c[0].roll, (double)c[1].roll, (double)c[2].roll, c[0].roll_wind, c[1].roll_wind, c[2].roll_wind,
           c[0].jump_wind, c[1].jump_wind, c[2].jump_wind);
  EXPECT(c[0].meteors < c[1].meteors && c[1].meteors < c[2].meteors && c[0].per_form == 2 && c[2].per_form == 1 &&
             c[0].switches > 0 && c[2].switches > c[0].switches && c[0].roll < c[1].roll && c[1].roll < c[2].roll &&
             c[0].roll_wind > c[2].roll_wind && c[2].roll_wind >= 36 && c[0].jump_wind == 60 && c[2].jump_wind < 60 &&
             c[2].jump_wind >= 36,
         buf);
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

TEST_CASE("11) carte come col gladiatore: a 2/3 e a 1/3, prima la scelta e poi l'eclissi; due terzi in una volta, due scelte e un'eclissi") {
  game_set_cards_enabled(g, false);
  arena(2, "01");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  for (int f = 0; f < 600 && b.act == FD_NONE; ++f) step();
  b.hp = b.hp_max * 0.66f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  bool ok = g.cards_open && g.offer[0].on && g.offer[1].on && b.stage == 0 && b.act != FD_ROAR && g.boss_thirds == 1;
  EXPECT(ok, "a 2/3, finita la mossa: prima la scelta delle carte per tutti, le lune aspettano");
  ok = choose_cards() && ncards(0) == 1 && ncards(1) == 1;
  step();
  snprintf(buf, sizeof(buf), "scelte le carte (G1 %d, G2 %d): l'eclissi adesso, fase %d, \"%s\"", ncards(0), ncards(1), b.stage + 1, g.msg);
  EXPECT(ok && b.stage == 1 && b.act == FD_ROAR && !strcmp(g.msg, "SI ARRABBIANO!"), buf);
  for (int f = 0; f < 200 && b.act == FD_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  ok = g.cards_open && b.stage == 1 && g.boss_thirds == 2 && choose_cards();
  step();
  snprintf(buf, sizeof(buf), "a 1/3: di nuovo le carte (G1 %d, G2 %d), poi \"%s\"", ncards(0), ncards(1), g.msg);
  EXPECT(ok && ncards(0) == 2 && ncards(1) == 2 && b.stage == 2 && b.act == FD_ROAR && !strcmp(g.msg, "SONO FURIOSE!"), buf);
  // Two thirds lost in one go: two choices in a row, one eclipse.
  game_set_cards_enabled(g, false);
  arena(1, "0");
  game_set_cards_enabled(g, true);
  for (int f = 0; f < 600 && g.boss.act == FD_NONE; ++f) step();
  const unsigned seq = g.cards_seq;
  g.boss.hp = g.boss.hp_max * 0.3f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  ok = g.cards_open && choose_cards();
  for (int f = 0; f < 10 && g.boss.act != FD_ROAR; ++f) {
    if (g.cards_open) ok &= choose_cards();
    step();
  }
  snprintf(buf, sizeof(buf), "da 1 a meno di 1/3 in una volta: due scelte di fila (%u, carte %d), poi un'eclissi sola (fase %d)",
           g.cards_seq - seq, ncards(0), g.boss.stage + 1);
  EXPECT(ok && g.cards_seq - seq == 2 && ncards(0) == 2 && g.boss.stage == 2 && g.boss.act == FD_ROAR &&
             !strcmp(g.msg, "SONO FURIOSE!"),
         buf);
  game_set_cards_enabled(g, false);
}

TEST_CASE("12) 20000 fotogrammi con due eroi che corrono nell'arena: mai bloccate, la luna giu' mai dentro un ostacolo ne' fuori dall'arena, la luna del cielo sempre sopra") {
  const int n = 20000;
  arena(2, "01");
  const Vec3 c = middle();
  const ZoneDef& z = g.L.zones[g.zone];
  const float R = 7.0f, w = 4.0f / R;
  int acts[FD_COUNT] = { 0 }, inside = 0, outside = 0, sky_out = 0, longest = 0, air_run = 0, air_max = 0, bounces = 0;
  int bad_act = -1, bad_t = 0;
  int jump[MAX_PLAYERS] = { 0 };
  Vec3 last_p[MAX_PLAYERS], bad_at = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) last_p[i] = g.pl[i].pos;
  for (int f = 0; f < n; ++f) {
    if (f == n * 3 / 10) g.boss.hp = g.boss.hp_max * 0.6f;
    if (f == n * 6 / 10) g.boss.hp = g.boss.hp_max * 0.3f;
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {
      Player& p = g.pl[i];
      p.invuln = 2;
      if (!p.alive) continue;
      const float a = w * (float)f * DT + D_PI * (float)i + 0.5f;
      pad_to(i, c.x + R * d_sin(a) - p.pos.x, c.z + R * d_cos(a) - p.pos.z);
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    const int lanes = g.boss.stuck_n, was = g.boss.act;
    step();
    const Boss& b = g.boss;
    if (!b.alive) break;
    if (b.act >= 0 && b.act < FD_COUNT && b.act_t == 1) acts[b.act]++;
    if (was == FD_ROLL && b.act == FD_ROLL && lanes == 1 && b.stuck_n == 0) bounces++;
    if (b.act != FD_NONE && b.act_t > longest) longest = b.act_t;
    air_run = b.under ? air_run + 1 : 0;
    air_max = air_run > air_max ? air_run : air_max;
    if (level_zone_at(&g.L, b.pos.x, b.pos.z) != g.zone) outside++;
    if (b.sky.x < z.wx0 || b.sky.x > z.wx1 || b.sky.z < z.wz0 || b.sky.z > z.wz1 || b.sky.y < SKY_Y - 0.01f) sky_out++;
    if (!b.under && !level_fits(&g.L, g.zone, b.pos.x, b.pos.z, boss_r(g) - 0.05f)) {
      inside++;
      bad_at = b.pos;
      bad_act = b.act;
      bad_t = b.act_t;
    }
  }
  snprintf(buf, sizeof(buf), "dentro un ostacolo %d volte (%.1f %.1f, azione %d al %d), fuori dall'arena %d, la luna del cielo fuori %d; "
           "la mossa piu' lunga %d fotogrammi, in aria al massimo %d di fila", inside, (double)bad_at.x, (double)bad_at.z, bad_act, bad_t,
           outside, sky_out, longest, air_max);
  EXPECT(inside == 0 && outside == 0 && sky_out == 0 && longest < 600 && air_max < 120, buf);
  snprintf(buf, sizeof(buf), "mosse: rotolate %d (rimbalzi %d), salti %d, scatti %d, anelli %d, cambi %d, eclissi %d", acts[FD_ROLL],
           bounces, acts[FD_JUMP], acts[FD_DASH], acts[FD_RING], acts[FD_SWITCH], acts[FD_ROAR]);
  EXPECT(acts[FD_ROLL] > 8 && bounces > 4 && acts[FD_JUMP] > 8 && acts[FD_DASH] > 8 && acts[FD_RING] > 8 && acts[FD_SWITCH] > 10 &&
             acts[FD_ROAR] == 2,
         buf);
  memset(g_pads, 0, sizeof(g_pads));
}

TEST_CASE("13) i giocatori automatici le battono: in 4, in 2 e da soli, in un tempo giusto") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 4 * 3600 }, { 2, "01", 5 * 3600 }, { 1, "0", 6 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti, al massimo %d), colpi presi %d, "
             "cadute %d; rotolate %d, salti %d, scatti %d, anelli %d, cambi %d, meteoriti %d", gr.n, gr.chars,
             r.won ? "battute" : "NON battute", r.frames, (double)r.frames / 3600.0, gr.limit / 3600, r.hits, r.deaths, r.acts[FD_ROLL],
             r.acts[FD_JUMP], r.acts[FD_DASH], r.acts[FD_RING], r.acts[FD_SWITCH], r.meteors);
    EXPECT(r.won && r.restarts == 0 && r.frames > 3000 && r.acts[FD_ROAR] == 2 && r.acts[FD_ROLL] > 0 && r.acts[FD_JUMP] > 0 &&
               r.acts[FD_DASH] > 0 && r.acts[FD_RING] > 0 && r.acts[FD_SWITCH] > 0 && r.meteors > 0,
           buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("14) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  int f = 0;
  for (; f < 5 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0,
           g.deaths);
  EXPECT(g.restarts == 1 && f < 3 * 3600, buf);
}

TEST_CASE("15) la stessa lotta due volte, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "023");
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 5000; ++f) {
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
  snprintf(buf, sizeof(buf), "5000 fotogrammi con 3 giocatori automatici e le carte: impronte %016llx e %016llx", (unsigned long long)h[0],
           (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- 16) triangles ---------------------------------------------------------------------------------------

// The triangles that only the moons draw in this frame (the moving things of the frame with the moons and
// without them), each piece to the nearer of the two moons. Their shadows (flat meshes on the ground) are not
// counted.
static void moon_tris(int* down, int* sky) {
  static const Mesh* without[4096];
  FrameDesc fd{};
  g.boss.alive = false;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int n = 0;
  for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
  g.boss.alive = true;
  view_build_frame(v, g, &fd, 640, 480, 0);
  *down = *sky = 0;
  for (int i = 0; i < fd.nitems; ++i) {
    const DrawItem& it = fd.items[i];
    if ((it.flags & ITEM_STATIC) || !it.mesh) continue;
    bool common = false, flat = true;
    for (int k = 0; k < n && !common; ++k) common = without[k] == it.mesh;
    for (int k = 1; k < it.mesh->nv && flat; ++k) flat = fabsf(it.mesh->v[k].y - it.mesh->v[0].y) < 0.005f;
    if (common || flat) continue;
    const Vec3 mid = g.boss.pos + v3(0.0f, boss_r(g), 0.0f);
    *(length(it.xf.p - g.boss.sky) < length(it.xf.p - mid) ? sky : down) += it.mesh->nt;
  }
}

TEST_CASE("16) quanti triangoli: ogni luna tra 1.000 e 1.500 in ogni posa, giu' nell'arena e in cielo") {
  arena(2, "01");
  Vec3 p0 = open_middle(), p1 = p0;
  spot(p0, 6.0f, 0.4f, &p0);
  spot(p1, 7.0f, 2.6f, &p1);
  put(0, p0);
  put(1, p1);
  int least[2][2] = { { 1 << 30, 1 << 30 }, { 1 << 30, 1 << 30 } }, most[2][2] = { { 0, 0 }, { 0, 0 } }, seen[2] = { 0, 0 };
  for (int f = 0; f < 3600; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 2;
    step();
    const Boss& b = g.boss;
    if (f % 6 || !b.alive || b.under || b.act == FD_SWITCH || b.act == FD_ROAR) continue;   // (in the air: by height no more)
    int down, sky;
    moon_tris(&down, &sky);
    const int fd = b.form == FORM_DEIMOS ? 1 : 0, fs = 1 - fd;   // [moon][0 down, 1 in the sky]
    least[fd][0] = down < least[fd][0] ? down : least[fd][0];
    most[fd][0] = down > most[fd][0] ? down : most[fd][0];
    least[fs][1] = sky < least[fs][1] ? sky : least[fs][1];
    most[fs][1] = sky > most[fs][1] ? sky : most[fs][1];
    seen[fd]++;
  }
  for (int m = 0; m < 2; ++m) {
    snprintf(buf, sizeof(buf), "%s: giu' da %d a %d triangoli, in cielo da %d a %d (%d pose giu')", m ? "Deimos" : "Fobos", least[m][0],
             most[m][0], least[m][1], most[m][1], seen[m]);
    EXPECT(seen[m] > 20 && least[m][0] >= 1000 && most[m][0] <= 1500 && least[m][1] >= 1000 && most[m][1] <= 1500, buf);
  }
}

// --- screens --------------------------------------------------------------------------------------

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

// Three heroes around the middle of the arena, invulnerable; the moon down in the middle (with `deimos`,
// Deimos), the one in the sky over them.
static void scene(bool deimos = false) {
  arena(3, "012");
  const Vec3 c = open_middle();
  static const float A[3] = { 0.3f, 2.2f, -2.0f }, R[3] = { 6.0f, 7.5f, 8.0f };
  for (int i = 0; i < 3; ++i) {
    Vec3 p;
    if (spot(c, R[i], A[i], &p)) put(i, p);
    g.pl[i].invuln = 100000;
    g.pl[i].yaw = yaw_of(c.x - g.pl[i].pos.x, c.z - g.pl[i].pos.z);
  }
  if (deimos) {
    g.boss.form = FORM_DEIMOS;
    g.boss.body_r = DEIMOS_R;
    g.boss.body_h = 2.0f;
  }
  moon_at(c);
  g.boss.face = yaw_of(g.pl[0].pos.x - c.x, g.pl[0].pos.z - c.z);
  for (int k = 0; k < 400; ++k) {                       // the moon in the sky drifts over the fight
    g.boss.act_t = 0;
    step();
  }
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  shot("01_fobos_giu_deimos_su");
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("02_schermo_console");
  view_set_hdmi(v, true);
  // Phobos: the roll with its two lanes, rolling, the bounce.
  if (bounce_scene()) {
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
    view_camera(v, g, CAM_CUT);
    step(30);
    shot("03_rotolata_corsie");
    for (int k = 0; k < 200 && g.boss.act_t < g.boss.wind + 20; ++k) step();
    shot("04_rotolata");
    for (int k = 0; k < 200 && g.boss.stuck_n > 0 && g.boss.act == FD_ROLL; ++k) step();
    step(2);
    shot("05_rimbalzo");
  }
  // The jump: the crouch, in the air over its circle, the landing with the wave.
  scene();
  boss_force_act(g, FD_JUMP);
  step(14);
  shot("06_salto_si_abbassa");
  step(20);
  shot("07_salto_in_aria");
  step(28);
  shot("08_salto_onda");
  // The change: Phobos goes up, Deimos comes down, Deimos down.
  scene();
  boss_force_act(g, FD_SWITCH);
  step(18);
  shot("09_cambio_sale");
  step(32);
  shot("10_cambio_cade");
  step(30);
  shot("11_deimos_giu");
  // Deimos: the dashes, the ring.
  scene(true);
  boss_force_act(g, FD_DASH);
  step(24);
  shot("12_scatto_corsia");
  step(g.boss.wind - g.boss.act_t + 8);
  shot("13_scatto");
  scene(true);
  boss_force_act(g, FD_RING);
  step(30);
  shot("14_anello_gira");
  step(g.boss.wind - g.boss.act_t + 30);
  shot("15_anello_schegge");
  // A meteorite from the moon in the sky.
  scene();
  g.boss.shots = 1;
  step(30);
  shot("16_meteorite");
  step(40);
  shot("17_meteorite_cade");
  // The eclipse: coming over the other one, aligned and roaring.
  scene();
  g.boss.stage = 1;
  boss_force_act(g, FD_ROAR);
  step(16);
  shot("18_eclissi_scende");
  step(30);
  shot("19_eclissi");
  view_set_hdmi(v, false);                               // ...and on the console's own screen
  view_camera(v, g, CAM_CUT);
  shot("19_eclissi_console");
  view_set_hdmi(v, true);
  view_camera(v, g, CAM_CUT);
  // Beaten.
  scene();
  g.boss.hp = 0.0f;
  step(10);
  shot("20_sconfitte");
  step(40);
  shot("21_sconfitte_cadono");
  step(40);
  shot("22_sconfitte_polvere");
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
    printf("manca l'arena di Fobos e Deimos\n");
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

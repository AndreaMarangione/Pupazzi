// Tests of the boss of Mercury, the winged messenger (0.10, slice M2: see docs/pianeti/mercurio.md and the head of
// game/sim/worlds/mercurio_messaggero.cpp): the arena Caloris with its four spires (one with three refused) and no sun of
// its own; in the air nothing reaches it and it bumps into nobody, it flies on the side away from the camera (north of
// every hero it could hide), seen in the framing of the TV and of the console's screen; it lands at the foot of a spire,
// near whoever hurt it the most or in turn (not always the same spire), its circle marked a second before and seen all
// the while (it hovers north of it and comes down only at the end): whoever stays in it is hit and pushed out, whoever
// leaves it is not; the fan of five feathers, each on its spoke marked first (whoever leaves the spoke or jumps it is not
// hit; they fly to the wall: who keeps away from the spires is reached too); the dive along a lane marked 1 s to the foot
// of another spire (whoever stays is struck and pushed aside, out of the lane; whoever leaves it is not; up there nothing
// hits it); no blow without its mark under the hero half a second before; at 2/3 and 1/3 the cards, the cry (a quarter of
// the hits) and the sun called: the flare 8 s, a second call never lost; in the sun no move: it lands near the heroes,
// its circle out of the shade, and is hit from the shade; faster at every phase; in the last phase the trail of light
// (burning 2 s, never under a hero, not on who left the lane) and dazed after the second dive (50% more); the pushes never
// into a crack (an arena with cracks by the spires); Lesto with it; never stuck; beaten by 1, 2 and 4 bots (with Lesto too)
// in about as long as the dragon; a hero who stands still loses all lives; the same fight twice; 1,200-1,800 triangles.
// (0.10, what the slices asked of the common files) Its trail of light is a pool of its own (POOL_LIGHT); the bots with
// Lesto dash through it; beaten, its message is read before "MAPPA COMPLETATA!" (BossDef::done_wait), the sun goes down
// at once and comes back on the next map; its body never shoves a hero into a crack; in the air it stays in the picture
// with a hero by the north wall and another far south; the spires as maps/LEGGIMI.txt says.
// The game without a frontend (like test_boss), a save in a temporary directory, hand-made arenas there (PUPAZZI_MAPS).
// The tests use the arena as it is, never fixed coordinates.
//   make build/native/test_mercurio_boss && ./build/native/test_mercurio_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                          [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for example 04): only
//   that fight, without the tests. --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
#include "game/view/models.h"
#include "game/view/draw_int.h"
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

using namespace mercurio;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_mercurio_boss_XXXXXX";
static char buf[2000];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

// The messenger's numbers that the tests check (game/sim/worlds/mercurio_messaggero.cpp; the drawing's height in the air,
// view/worlds/mercurio_messaggero.cpp).
const float MESSENGER_R = 1.3f, LAND_R = 2.3f, TRAIL_R = 1.0f, BAND_X = 3.8f, SOUTH_FAR = 9.0f;
const float LAND_HIT = 12.0f, FEATHER_HIT = 14.0f, DIVE_HIT = 24.0f;
const float BODY_Y = 1.45f, FLY_K = 0.8f;

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the messenger remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the messenger with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_MERCURIO && g.L.boss == BOSS_MESSAGGERO;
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

static const Marker* newest(int kind, float r = -1.0f) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (r < 0.0f || fabsf(g.mk[i].r - r) < 1e-3f) && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

static Vec3 arena_mid(void) {
  const ZoneDef& zd = g.L.zones[g.zone];
  return v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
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

// Is the point p (a hero before the step) inside the mark m (a circle, a lane), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  if (m.kind == MK_LOB || m.kind == MK_POOL) return dist2d(p, m.pos) <= m.r + tol;
  if (m.kind != MK_LANE) return false;
  const Vec3 d = dir_yaw(m.yaw);
  const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -tol && along <= m.len + tol && fabsf(across) <= m.r + tol;
}

// Room for a hero at p: open ground of the arena's zone.
static bool room(Vec3 p, float r = PL_R + 0.1f) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT);
}

// A free way for a hero from p along dir for len metres.
static bool way_out(Vec3 p, Vec3 dir, float len) {
  for (float s = 0.25f; s <= len + 1e-3f; s += 0.25f)
    if (!room(p + dir * s)) return false;
  return true;
}

// The way out of the circle m for whoever stands at p: away from its middle, or the nearest free one.
static Vec3 out_of(const Marker& m, Vec3 p) {
  const float a0 = dist2d(p, m.pos) > 0.2f ? yaw_of(p.x - m.pos.x, p.z - m.pos.z) : 0.0f;
  for (int k = 0; k < 16; ++k) {
    const float a = a0 + D_PI * (float)((k + 1) / 2) / 8.0f * ((k & 1) ? 1.0f : -1.0f);
    if (way_out(p, dir_yaw(a), m.r - dist2d(p, m.pos) + PL_R + 0.6f)) return dir_yaw(a);
  }
  return dir_yaw(a0);
}

// The last line of the log that has g_log_want in it (with plat_set_sink(log_sink)).
static const char* g_log_want = "";
static char g_log_hit[240];
static void log_sink(const char* line) {
  if (g_log_want[0] && strstr(line, g_log_want)) snprintf(g_log_hit, sizeof(g_log_hit), "%s", line);
}

// The messenger landed at the foot of the spire nearest to hero j (where its rules would land), facing them.
static void perch_near(int j) {
  g.boss.target = j;
  g.boss.target_t = 0;
  g.boss.idle_t = j;
  messenger_force_act(g, MS_PERCH);
  g.boss.act_t = 0;
  g.boss.wind = 100000;                           // (resting until the test says)
}

// The spire nearest to p.
static int spire_near(Vec3 p) {
  int best = -1;
  float bd = 1e30f;
  for (int k = 0; k < g.L.nspires; ++k)
    if (dist2d(g.L.spire[k], p) < bd) { bd = dist2d(g.L.spire[k], p); best = k; }
  return best;
}

// Is p at the foot of a spire (its body next to it, on free ground of the arena)?
static bool at_foot(Vec3 p) {
  const int k = spire_near(p);
  if (k < 0) return false;
  const float gap = dist2d(p, g.L.spire[k]) - g.L.spire_r[k];
  return gap > MESSENGER_R && gap < MESSENGER_R + 1.0f && level_zone_at(&g.L, p.x, p.z) == g.zone &&
         level_body_ok(&g.L, p.x, p.z, 0.0f, MESSENGER_R, PL_STEP, BODY_WALK | BODY_PIT);
}

// --- the camera --------------------------------------------------------------------------------------------------------------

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

// The outline on the screen of the bird in the air, as view/worlds/mercurio_messaggero.cpp draws it now: the convex hull of
// its beak, its head, its body, the fan of its tail and of each wing (the shoulder, the wrist, the tips of the blades) with
// the beat of this frame (in the air; over its circle the beat is a little wider).
struct Hull { int n; float x[20], y[20]; };
static float cross2(float ax, float ay, float bx, float by, float cx, float cy) { return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax); }
static Hull bird_hull(const Camera& c) {
  const Boss& b = g.boss;
  const float tk = (float)g.tick;
  const bool hover = b.act == MS_LAND;
  const float beat = hover ? 0.6f * d_sin(tk * 0.36f) : 0.55f * d_sin(tk * 0.32f), up = (hover ? 0.0f : 0.1f) + beat, fan = hover ? 0.85f : 0.65f;
  const Vec3 fw = dir_yaw(b.face), rt = v3(fw.z, 0.0f, -fw.x), o = v3(b.pos.x, BODY_Y + b.fly_h * FLY_K, b.pos.z);
  auto at = [&](float x, float y, float z) { return o + rt * x + v3(0, y, 0) + fw * z; };
  Vec3 pts[20];
  int n = 0;
  pts[n++] = at(0.0f, 0.6f, 1.85f);                       // the beak, the crown, the body under, the tail
  pts[n++] = at(0.0f, 1.05f, 0.85f);
  pts[n++] = at(0.0f, -0.55f, 0.1f);
  pts[n++] = at(0.5f, 0.0f, -2.2f);
  pts[n++] = at(-0.5f, 0.0f, -2.2f);
  for (int s = -1; s <= 1; s += 2) {                      // each wing: the shoulder, the wrist, the outer and the inner blade tips
    const float cu = d_cos(up), su = d_sin(up), outer = 0.12f + 0.12f + 0.95f * fan;
    pts[n++] = at((float)s * 0.44f, 0.3f, 0.22f);
    pts[n++] = at((float)s * (0.44f + 1.48f * cu), 0.3f + 1.48f * su, 0.32f);
    const float ox = 1.42f + 1.5f * d_sin(outer);
    pts[n++] = at((float)s * (0.44f + ox * cu), 0.3f + ox * su, 0.17f - 1.5f * d_cos(outer));
    const float mx = 0.95f + 1.3f * d_sin(0.12f + 0.6f * (0.12f + 0.95f * fan));
    pts[n++] = at((float)s * (0.44f + mx * cu), 0.3f + mx * su, 0.17f - 1.3f * d_cos(0.12f + 0.6f * (0.12f + 0.95f * fan)));
    pts[n++] = at((float)s * 0.64f, 0.3f, -0.67f);
  }
  // Andrew's monotone chain on the screen.
  float px[20], py[20];
  int m = 0;
  for (int k = 0; k < n; ++k)
    if (proj(c, pts[k], &px[m], &py[m])) m++;
  for (int i = 1; i < m; ++i)                             // (sorted by x, then y)
    for (int j = i; j > 0 && (px[j] < px[j - 1] || (px[j] == px[j - 1] && py[j] < py[j - 1])); --j) {
      const float tx = px[j], ty = py[j];
      px[j] = px[j - 1];
      py[j] = py[j - 1];
      px[j - 1] = tx;
      py[j - 1] = ty;
    }
  Hull h;
  h.n = 0;
  float hx[40], hy[40];
  int k = 0;
  for (int i = 0; i < m; ++i) {
    while (k >= 2 && cross2(hx[k - 2], hy[k - 2], hx[k - 1], hy[k - 1], px[i], py[i]) <= 0.0f) k--;
    hx[k] = px[i];
    hy[k++] = py[i];
  }
  for (int i = m - 2, t = k + 1; i >= 0; --i) {
    while (k >= t && cross2(hx[k - 2], hy[k - 2], hx[k - 1], hy[k - 1], px[i], py[i]) <= 0.0f) k--;
    hx[k] = px[i];
    hy[k++] = py[i];
  }
  for (int i = 0; i + 1 < k && h.n < 20; ++i) {
    h.x[h.n] = hx[i];
    h.y[h.n++] = hy[i];
  }
  return h;
}
static bool inside(const Camera& c, const Hull& h, Vec3 q) {
  float sx, sy;
  if (h.n < 3 || !proj(c, q, &sx, &sy)) return false;
  for (int i = 0; i < h.n; ++i) {
    const int j = (i + 1) % h.n;
    if (cross2(h.x[i], h.y[i], h.x[j], h.y[j], sx, sy) < 0.0f) return false;
  }
  return true;
}

// --- fights: whole games with the bots -----------------------------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits, landings, accels, flares, dives, feathers, dazed, basks, trails;
  int beaten;                    // the fight: frames until it fell (then BossDef::done_wait more to "MAPPA COMPLETATA!")
  int dashes;                    // Lesto's dashes through it (the bots: dash_row counts it when it is landed)
  int hit_by[MS_COUNT + 1];      // blows taken during each move of it (MS_COUNT: in a pool, not a blow but counted apart)
  int burns;                     // frames somebody burnt in the trail of light
  int air_frames;
  // (with the camera) looks in the air: the bird in the picture, its shadow; flying round: a hero in its outline; hovering over
  // its circle (before it comes down): a third of the circle or more in its outline
  int looks, seen, shade_seen, round_looks, heroes_hidden, hover_looks, circle_hidden;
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
  int prev = MS_NONE, prev_t = 0, prev_sun = SUN_NONE;
  float hp[MAX_PLAYERS];
  uint8_t dashed[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    hp[i] = g.pl[i].hp;
    dashed[i] = 0;
  }
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (!b.alive && b.dead_t > 0 && r.beaten == 0) r.beaten = f + 1;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      r.dashes += g.pl[i].dash_boss && !dashed[i];
      dashed[i] = g.pl[i].dash_boss;
    }
    if (b.alive && (b.act != prev || b.act_t < prev_t)) {
      r.landings += b.act == MS_LAND;
      r.accels += b.act == MS_ACCEL;
      r.dives += b.act == MS_DIVE;
      r.feathers += b.act == MS_FEATHERS;
      r.dazed += b.act == MS_DAZED;
      r.basks += b.act == MS_BASK && prev != MS_BASK;
    }
    prev = b.alive ? b.act : MS_NONE;
    prev_t = b.act_t;
    if (b.alive && b.fly_h > 0.0f) r.air_frames++;
    if (g.sun == SUN_FLARE && prev_sun != SUN_FLARE) r.flares++;
    prev_sun = g.sun;
    for (int k = 0; k < MAX_MARKERS; ++k) r.trails += g.mk[k].alive && g.mk[k].kind == MK_POOL && g.mk[k].t == 1;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f && g.pl[i].hurt == 10) {
        r.hits++;
        r.hit_by[b.act >= 0 && b.act < MS_COUNT ? b.act : MS_COUNT]++;
      }
      r.burns += g.pl[i].active && g.pl[i].alive && g.pl[i].hot == HOT_POOL_LIGHT;
      hp[i] = g.pl[i].hp;
    }
    if (look && b.alive && b.fly_h >= BOSS_ALOFT && f % 5 == 0) {
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, 0);
      const Camera& c = fd.cam;
      r.looks++;
      r.seen += in_picture(c, v3(b.pos.x, BODY_Y + b.fly_h * FLY_K, b.pos.z), 4.0f);
      r.shade_seen += in_picture(c, v3(b.pos.x, 0.0f, b.pos.z), 4.0f);
      const Hull bx = bird_hull(c);
      if (b.act == MS_FLY) {
        bool hidden = false;
        for (int i = 0; i < n; ++i)
          hidden |= g.pl[i].alive && (inside(c, bx, player_chest(g.pl[i])) || inside(c, bx, player_chest(g.pl[i]) + v3(0, 0.6f, 0)));
        r.round_looks++;
        r.heroes_hidden += hidden;
      } else if (b.act == MS_LAND && b.act_t < LAND_T - LAND_DROP) {
        int in = inside(c, bx, b.aim);
        for (int k = 0; k < 12; ++k) in += inside(c, bx, b.aim + v3(d_cos(D_TWO_PI * (float)k / 12.0f) * LAND_R, 0.05f, d_sin(D_TWO_PI * (float)k / 12.0f) * LAND_R));
        r.hover_looks++;
        r.circle_hidden += in >= 5;
      }
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d messaggero %5.1f %5.1f h %.1f vita %4.0f az %d/%3d fase %d bers %d sole %d |", f, (double)b.pos.x, (double)b.pos.z, (double)b.fly_h,
             (double)b.hp, b.act, b.act_t, b.stage + 1, b.target, g.sun);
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
  const int len = r.won ? r.beaten : r.frames;
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti; MAPPA COMPLETATA! %d dopo), cadute %d, zone rifatte %d, mappe da capo %d, "
         "colpi presi %d (atterraggi %d, piume %d, picchiate %d, altro %d), fotogrammi nella scia %d; in aria %.0f%% del tempo; atterraggi %d, piume %d, "
         "picchiate %d, stordito %d, accelera %d, vampate %d, al sole %d, pozze di luce %d, scatti di Lesto nel messaggero %d%s\n",
         n, chars, k + 1, r.won ? "battuto" : "NON battuto", len, (double)len / 3600.0, r.frames - len, r.deaths, r.wipes, r.restarts, r.hits,
         r.hit_by[MS_LAND] + r.hit_by[MS_PERCH] + r.hit_by[MS_BASK], r.hit_by[MS_FEATHERS], r.hit_by[MS_DIVE],
         r.hits - r.hit_by[MS_LAND] - r.hit_by[MS_PERCH] - r.hit_by[MS_BASK] - r.hit_by[MS_FEATHERS] - r.hit_by[MS_DIVE], r.burns,
         100.0 * (double)r.air_frames / (double)r.frames, r.landings, r.feathers, r.dives, r.dazed, r.accels, r.flares, r.basks, r.trails, r.dashes,
         r.won ? "" : " (limite)");
  fflush(stdout);
}

static void fights(int per, int lag) {
  printf("lotte con i giocatori automatici (ritardo %d fotogrammi sui segni a terra)\n", lag);
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 4, "0124", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 2, "04", 30000 },
                             { 1, "0", 40000 }, { 1, "1", 40000 }, { 1, "2", 40000 }, { 1, "3", 40000 }, { 1, "4", 40000 } };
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

// --- hand-made arenas (PUPAZZI_MAPS: they replace mercurio_boss) -------------------------------------------------------------

// Three spires only: refused.
static const char* const MAP_TRE =
  "nome: Prova tre guglie\nmondo: mercurio\nstile: caloris\nboss: messaggero\n---\n"
  "##########################\n"
  "#........................#\n"
  "#....##..........##......#\n"
  "#....##..........##......#\n"
  "#..........B.............#\n"
  "#........................#\n"
  "#....##..................#\n"
  "#....##..................#\n"
  "#........................#\n"
  "#.........12.............#\n"
  "#.........34.............#\n"
  "##########################\n";

// Four spires with cracks next to their feet and across the middle: whoever it pushes never falls in.
static const char* const MAP_CREPE =
  "nome: Prova crepe\nmondo: mercurio\nstile: caloris\nboss: messaggero\n---\n"
  "##############################\n"
  "#............................#\n"
  "#............................#\n"
  "#.....##............##.......#\n"
  "#.....##...O....O...##.......#\n"
  "#.........OO....OO...........#\n"
  "#............B...............#\n"
  "#...O....................O...#\n"
  "#...O.....OOO....OOO.....O...#\n"
  "#............................#\n"
  "#.....##...O....O...##.......#\n"
  "#.....##............##.......#\n"
  "#...O........................#\n"
  "#............................#\n"
  "#............................#\n"
  "#............................#\n"
  "#............12..............#\n"
  "#............34..............#\n"
  "##############################\n";

static void use_custom(const char* text) {
  char path[160];
  snprintf(path, sizeof(path), "%s/mercurio_boss.txt", save_dir("mappe"));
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
  snprintf(path, sizeof(path), "%s/mercurio_boss.txt", save_dir("mappe"));
  unlink(path);
  unsetenv("PUPAZZI_MAPS");
  maps_init();
}

// --- tests -----------------------------------------------------------------------------------------------------------------

TEST_CASE("1) l'arena: quattro guglie con il terreno attorno, niente sole suo; il messaggero parte in alto, dove niente lo colpisce; un'arena con tre "
          "guglie e' rifiutata") {
  EXPECT(arena(1, "0"), "l'arena di Caloris con un eroe");
  snprintf(buf, sizeof(buf), "guglie %d (almeno %d), sole ogni %d s per %d (nell'arena no), tempeste %d, piena %d", g.L.nspires, BOSSES[BOSS_MESSAGGERO].spires,
           g.L.sun_every, g.L.sun_len, g.L.storm_every, g.L.flood_every);
  EXPECT(g.L.nspires >= 4 && g.L.sun_every == 0 && g.sun == SUN_NONE && g.L.storm_every == 0 && g.L.flood_every == 0, buf);
  int in_arena = 0;
  for (int k = 0; k < g.L.nspires; ++k) {
    const Vec3 s = g.L.spire[k];
    const float r = g.L.spire_r[k] + 0.6f;
    in_arena += level_zone_at(&g.L, s.x + r, s.z) == g.zone && level_zone_at(&g.L, s.x - r, s.z) == g.zone &&
                level_zone_at(&g.L, s.x, s.z + r) == g.zone && level_zone_at(&g.L, s.x, s.z - r) == g.zone;
  }
  EXPECT(in_arena == g.L.nspires, "ogni guglia nell'arena, con il terreno dell'arena tutto attorno");
  const float h0 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  explode(g, g.boss.pos, 3.0f, 100.0f, 0, 3.0f, true);
  snprintf(buf, sizeof(buf), "all'inizio in volo a %.1f m: un colpo di 100 ne fa %.0f, colpi ed esplosioni gli tolgono %.0f", (double)g.boss.fly_h,
           (double)messenger_hurt(g, 100.0f), (double)(h0 - g.boss.hp));
  EXPECT(g.boss.fly_h >= BOSS_ALOFT && messenger_hurt(g, 100.0f) == 0.0f && g.boss.hp == h0, buf);
  static Level lv;
  char err[300] = "", err2[300] = "";
  const bool tre = level_parse(&lv, MAP_TRE, err, sizeof(err));
  const bool crepe = level_parse(&lv, MAP_CREPE, err2, sizeof(err2));
  snprintf(buf, sizeof(buf), "un'arena con tre guglie rifiutata (%d: \"%s\"); quella con le crepe accettata (%d%s%s)", !tre, err, crepe, err2[0] ? ": " : "", err2);
  EXPECT(!tre && strstr(err, "guglie") && crepe, buf);
}

// (South of a hero by SOUTH_FAR or more it hides nobody: in the picture it is far below them.)
TEST_CASE("2) in volo niente lo tocca e non urta nessuno; vola dalla parte lontana dalla telecamera, a nord di ogni eroe che potrebbe coprire, "
          "sopra l'arena") {
  EXPECT(arena(2, "01"), "l'arena con due eroi");
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 c = arena_mid();
  const float rx = 0.34f * (zd.wx1 - zd.wx0), rz = 0.3f * (zd.wz1 - zd.wz0);
  int air = 0, hits = 0, south = 0, outside = 0, flights = 0, prev = MS_NONE;
  char why[200] = "";
  for (int f = 0; f < 6000; ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {                  // two heroes run round the arena, one each way
      const Player& p = g.pl[i];
      const float a = (i ? -0.45f : 0.6f) * (float)f * DT + D_PI * (float)i;
      pad_to(i, c.x + rx * d_sin(a) - p.pos.x, c.z + rz * d_cos(a) - p.pos.z);
    }
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 2;
    const Boss& b = g.boss;
    const bool up = b.fly_h >= BOSS_ALOFT;
    if (up) {
      air++;
      const float h0 = b.hp;
      damage_boss(g, 50.0f, 0, false);
      explode(g, v3(b.pos.x, 0.0f, b.pos.z), 3.0f, 50.0f, 0, 3.0f, true);
      hits += b.hp != h0;
    }
    step();
    if (b.act == MS_FLY && prev != MS_FLY) flights++;
    prev = b.act;
    if (b.fly_h < BOSS_ALOFT) continue;
    if (b.act == MS_FLY || (b.act == MS_LAND && b.act_t < LAND_T - LAND_DROP)) {
      if (b.pos.x < zd.wx0 || b.pos.x > zd.wx1 || b.pos.z < zd.wz0 - 1.5f || b.pos.z > zd.wz1) outside++;
      for (int i = 0; i < 2; ++i) {
        const Player& p = g.pl[i];
        if (fabsf(p.pos.x - b.pos.x) < BAND_X - 0.5f && b.pos.z > p.pos.z - 2.0f && b.pos.z < p.pos.z + SOUTH_FAR - 1.0f && b.pos.z > zd.wz0 + 0.5f) {
          south++;
          snprintf(why, sizeof(why), " (al fotogramma %d: messaggero %.1f %.1f, G%d %.1f %.1f, az %d/%d)", f, (double)b.pos.x, (double)b.pos.z, i + 1,
                   (double)p.pos.x, (double)p.pos.z, b.act, b.act_t);
        }
      }
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "100 s con due eroi che corrono: in alto %d fotogrammi, %d voli; colpi arrivati %d; a sud di un eroe che potrebbe coprire %d%s; "
           "fuori dall'arena %d", air, flights, hits, south, why, outside);
  EXPECT(air > 1200 && flights >= 5 && hits == 0 && south == 0 && outside == 0, buf);
}

// The landing with hero 0 standing at `at` (where it lands: on its circle; how 1: walking out of it as soon as it is marked):
// when the circle is marked, where it hovers meanwhile, when it lands, the damage, where the hero ends.
struct Landing { int mark_at, land_at, over_circle; float r, dmg, end_d, gap; bool at_foot; Vec3 spot; };
static Landing landing_scene(int how, float off) {
  Landing o = { -1, -1, 0, 0.0f, 0.0f, 0.0f, 0.0f, false, v3(0, 0, 0) };
  arena(1, "0");
  keep_alive();
  Boss& b = g.boss;
  put(0, arena_mid());
  messenger_force_act(g, MS_LAND);                 // (it chooses its spot for hero 0, now in the middle)
  const Marker* m = newest(MK_LOB);
  if (!m) return o;
  o.spot = m->pos;
  o.r = m->r;
  o.mark_at = 0;
  const Vec3 p = m->pos + v3(off, 0.0f, 0.0f);
  put(0, p);
  const Vec3 away = out_of(*m, p);
  for (int f = 0; f < LAND_T + 60 && o.land_at < 0; ++f) {
    if (how == 1 && f < 45) pad_to(0, away.x, away.z);
    else g_pads[0].lx = g_pads[0].ly = 0.0f;
    if (how == 0) put(0, p);
    if (b.act == MS_LAND && b.act_t < LAND_T - LAND_DROP) o.over_circle += b.pos.z > o.spot.z - LAND_R - 0.3f;
    const Hits h = step_hits();
    if (h.blow[0]) o.dmg += h.dmg[0];
    if (b.act != MS_LAND && b.fly_h <= 0.0f) o.land_at = f + 1;
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  for (int f = 0; f < 40; ++f) step_hits();
  o.end_d = dist2d(g.pl[0].pos, b.pos);
  o.at_foot = at_foot(b.pos);
  const int k = spire_near(b.pos);
  o.gap = k >= 0 ? dist2d(b.pos, g.L.spire[k]) - g.L.spire_r[k] : 99.0f;
  return o;
}

TEST_CASE("3) si posa ai piedi di una guglia: il cerchio segnato un secondo prima e visto per tutto il tempo (aspetta in alto a nord del cerchio, scende "
          "solo alla fine); chi resta e' colpito e spinto fuori dal suo corpo, chi esce no") {
  const Landing a = landing_scene(0, 0.3f);
  const float hit = LAND_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "fermo nel cerchio (%.1f m): si posa %d fotogrammi dopo il segno (%d), sopra il cerchio prima di scendere %d volte; ai piedi di una "
           "guglia (%d, a %.1f m dal suo bordo); l'eroe prende %.1f (%.1f) e finisce a %.1f m dal suo centro (fuori dal corpo: %.1f)",
           (double)a.r, a.land_at - a.mark_at, LAND_T, a.over_circle, a.at_foot, (double)a.gap, (double)a.dmg, (double)hit, (double)a.end_d,
           (double)(MESSENGER_R + PL_R));
  EXPECT(fabsf(a.r - LAND_R) < 0.01f && a.land_at - a.mark_at == LAND_T && a.over_circle == 0 && a.at_foot && fabsf(a.dmg - hit) < 0.01f &&
             a.end_d > MESSENGER_R + PL_R,
         buf);
  const Landing c = landing_scene(1, 0.3f);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va: %.1f di danno", (double)c.dmg);
  EXPECT(c.mark_at == 0 && c.land_at > 0 && c.dmg == 0.0f, buf);
}

TEST_CASE("4) dove si posa: vicino a chi gli ha fatto piu' male, altrimenti a turno; non sempre la stessa guglia, mai tre volte di fila la stessa") {
  arena(3, "012");
  Boss& b = g.boss;
  Vec3 spot[3];                                    // three heroes, each near a different spire
  for (int i = 0; i < 3; ++i) {
    const int k = (i * g.L.nspires) / 3;
    const Vec3 s = g.L.spire[k], d = arena_mid() - s;
    spot[i] = s + d * ((g.L.spire_r[k] + 3.0f) / fmaxf(0.1f, length(d)));
  }
  int at[8], n = 0, same = 0, spires[8];
  for (int round = 0; round < 6; ++round) {
    for (int f = 0; f < 2500 && !(b.act == MS_LAND && b.act_t == 1); ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      step();
    }
    int who = -1;
    float bd = 1e30f;
    for (int i = 0; i < 3; ++i)
      if (dist2d(spot[i], b.aim) < bd) { bd = dist2d(spot[i], b.aim); who = i; }
    if (n < 8) {
      at[n] = who;
      spires[n] = b.queued;
      same += n >= 2 && b.queued >= 0 && b.queued == spires[n - 1] && b.queued == spires[n - 2];
      n++;
    }
    for (int f = 0; f < 1500 && b.act != MS_RISE; ++f) {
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
  snprintf(buf, sizeof(buf), "nessuno lo colpisce: si posa vicino agli eroi %d %d %d %d %d %d (guglie %d %d %d %d %d %d; cambia %d volte, li visita tutti: %d %d %d; "
           "tre volte di fila alla stessa guglia %d)", at[0], at[1], at[2], at[3], at[4], at[5], spires[0] + 1, spires[1] + 1, spires[2] + 1, spires[3] + 1, spires[4] + 1,
           spires[5] + 1, changes, seen[0], seen[1], seen[2], same);
  EXPECT(n == 6 && changes >= 4 && seen[0] > 0 && seen[1] > 0 && seen[2] > 0 && same == 0, buf);
  // Hero 3 hurts it a lot every time it is landed: it lands near hero 3 more often than near each of the others (not every
  // time: never twice in a row at the same spire if another one will do).
  int near[3] = { 0, 0, 0 }, lands = 0;
  for (int round = 0; round < 6; ++round) {
    for (int f = 0; f < 2500 && !(b.act == MS_LAND && b.act_t == 1); ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      step();
    }
    float bd = 1e30f;
    int who = -1;
    for (int i = 0; i < 3; ++i)
      if (dist2d(spot[i], b.aim) < bd) { bd = dist2d(spot[i], b.aim); who = i; }
    if (who >= 0) near[who]++;
    lands++;
    for (int f = 0; f < 1500 && b.act != MS_RISE; ++f) {
      for (int i = 0; i < 3; ++i) put(i, spot[i]);
      keep_alive();
      for (int i = 0; i < 3; ++i) g.pl[i].invuln = 10;
      if (b.fly_h <= 0.0f && f % 20 == 0) {
        const float h = b.hp;
        damage_boss(g, 30.0f, 2, false);
        b.hp = fmaxf(h - 0.01f, b.hp_max * 0.7f);
      }
      step();
    }
  }
  snprintf(buf, sizeof(buf), "l'eroe 3 lo colpisce forte ogni volta: si posa vicino a lui %d volte su %d (vicino agli altri due %d e %d)", near[2], lands, near[0],
           near[1]);
  EXPECT(lands == 6 && near[2] >= 3 && near[2] > near[0] && near[2] > near[1], buf);
}

// The fan of feathers at hero 0 standing `ahead` metres in front of it (how 0: still; 1: stepping out sideways while the
// spokes fill; 2: jumping when the feathers come): the spokes, the hits taken, the first one (after the mark is full?).
static float feathers_scene(int how, float ahead, int* spokes, int* early, float* longest) {
  arena(1, "0");
  keep_alive();
  put(0, arena_mid());
  perch_near(0);
  const Vec3 b = g.boss.pos;
  const Vec3 c = arena_mid();
  Vec3 d = (c - b) * (1.0f / fmaxf(0.1f, dist2d(c, b)));
  for (int k = 0; k < 16 && !way_out(b + d * (MESSENGER_R + 0.5f), d, ahead + 1.0f); ++k) d = dir_yaw(yaw_of(d.x, d.z) + 0.4f);
  const Vec3 at = b + d * ahead;
  put(0, at);
  g.boss.target = g.boss.idle_t = 0;
  quiet();
  messenger_force_act(g, MS_FEATHERS);
  *spokes = 0;
  *longest = 0.0f;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE) {
      (*spokes)++;
      *longest = fmaxf(*longest, g.mk[i].len);
    }
  *early = 0;
  float hit = 0.0f;
  Vec3 side = v3(-d.z, 0.0f, d.x);                 // (to the side where the way is free)
  if (!way_out(at, side, 3.0f)) side = side * -1.0f;
  for (int t = 0; t < 240; ++t) {
    if (g.boss.act == MS_PERCH) g.boss.act_t = 0;   // (one fan: then it rests)
    memset(g_pads, 0, sizeof(g_pads));
    if (how == 1 && t < FEATHER_WIND - 4) pad_to(0, side.x, side.z);
    if (how == 2) {
      for (int k = 0; k < MAX_SHOTS; ++k)
        if (g.sh[k].alive && g.sh[k].kind == SK_FEATHER && dist2d(g.sh[k].pos, g.pl[0].pos) < 3.0f && g.pl[0].grounded) g_pads[0].btn |= 1u << PAD_R2;
      if (!g.pl[0].grounded) g_pads[0].btn |= 1u << PAD_R2;
    }
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp) {
      hit += hp - g.pl[0].hp;
      if (t < FEATHER_WIND - 1) (*early)++;
    }
    keep_alive();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return hit;
}

TEST_CASE("5) il ventaglio di cinque piume, ognuna sul suo raggio segnato prima: chi resta e' colpito, chi esce di lato o salta no; vanno fino al muro") {
  int spokes = 0, early = 0;
  float longest = 0.0f;
  const float stay = feathers_scene(0, 3.0f, &spokes, &early, &longest);
  snprintf(buf, sizeof(buf), "%d raggi segnati (il piu' lungo %.1f m), chi resta a 3 m prende %.0f (una piuma: %.0f), %d colpi prima del segno pieno", spokes,
           (double)longest, (double)stay, (double)(FEATHER_HIT * diff_dmg(g)), early);
  EXPECT(spokes == 5 && fabsf(stay - FEATHER_HIT * diff_dmg(g)) < 0.01f && early == 0, buf);
  const float left = feathers_scene(1, 3.0f, &spokes, &early, &longest);
  const float jump = feathers_scene(2, 5.0f, &spokes, &early, &longest);
  snprintf(buf, sizeof(buf), "chi esce di lato dai raggi prende %.0f, chi salta la piuma %.0f", (double)left, (double)jump);
  EXPECT(left == 0.0f && jump == 0.0f, buf);
  const float far = feathers_scene(0, 12.5f, &spokes, &early, &longest);
  snprintf(buf, sizeof(buf), "a 12,5 m (lontano dalle guglie) la piuma arriva lo stesso: %.0f (raggio piu' lungo %.1f m)", (double)far, (double)longest);
  EXPECT(far > 0.0f && longest > 13.0f, buf);
}

// The dive with hero 0 in the middle of its lane (how 1: stepping out sideways as soon as it is marked): the lane, whether
// it ends at another spire, the hits taken, how far from the line the hero ends, the hits that reached it in the dive.
struct Dive { bool lane, other; int mark_t; float dmg, side, len; int hits_up; };
static Dive dive_scene(int how) {
  Dive o = { false, false, 0, 0.0f, 0.0f, 0.0f, 0 };
  arena(1, "0");
  keep_alive();
  put(0, arena_mid());
  perch_near(0);
  quiet();
  const int from = g.boss.den;
  if (!messenger_force_act(g, MS_DIVE)) return o;
  const Marker* m = newest(MK_LANE, DIVE_HALF);
  o.lane = m && m->fire_at == DIVE_WIND && m->len > g.boss.lane;
  o.len = g.boss.lane;
  o.mark_t = g.boss.wind;
  const Vec3 dir = dir_yaw(g.boss.act_yaw), start = g.boss.check;
  const Vec3 at = start + dir * (g.boss.lane * 0.5f);
  put(0, at);
  const int to = g.boss.queued;
  for (int t = 0; t < 300 && (g.boss.act == MS_DIVE || t < 2); ++t) {
    if (g.boss.act == MS_PERCH) g.boss.act_t = 0;
    if (how == 1 && t < DIVE_WIND - 15) pad_to(0, dir.z, -dir.x);
    else g_pads[0].lx = g_pads[0].ly = 0.0f;
    if (g.boss.act == MS_DIVE && g.boss.act_t >= g.boss.wind) {
      const float h0 = g.boss.hp;
      damage_boss(g, 50.0f, 0, false);
      o.hits_up += g.boss.hp != h0;
    }
    const Hits h = step_hits();
    if (h.blow[0]) o.dmg += h.dmg[0];
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  for (int t = 0; t < 30; ++t) {
    if (g.boss.act == MS_PERCH) g.boss.act_t = 0;  // (one dive: then it rests)
    step_hits();
  }
  const Vec3 q = g.pl[0].pos - start;
  o.side = fabsf(q.x * dir.z - q.z * dir.x);
  o.other = g.boss.den == to && to != from && g.boss.fly_h <= 0.0f && at_foot(g.boss.pos);
  return o;
}

TEST_CASE("6) la picchiata: la corsia segnata un secondo fino ai piedi di un'altra guglia; chi resta e' colpito e spinto fuori di lato, chi esce no; in "
          "picchiata niente lo colpisce") {
  const Dive a = dive_scene(0);
  snprintf(buf, sizeof(buf), "corsia di %.1f m segnata %s (%d fotogrammi), chi resta prende %.0f (%.0f) e finisce a %.1f m dalla linea (fuori: %.1f), a terra a un'altra "
           "guglia %s; colpi arrivati in picchiata %d", (double)a.len, a.lane ? "si'" : "NO", a.mark_t, (double)a.dmg, (double)(DIVE_HIT * diff_dmg(g)),
           (double)a.side, (double)(DIVE_HALF + PL_R), a.other ? "si'" : "NO", a.hits_up);
  EXPECT(a.lane && a.mark_t == DIVE_WIND && a.len >= 5.0f && fabsf(a.dmg - DIVE_HIT * diff_dmg(g)) < 0.01f && a.side > DIVE_HALF + PL_R && a.other && a.hits_up == 0,
         buf);
  const Dive c = dive_scene(1);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia prende %.0f", (double)c.dmg);
  EXPECT(c.lane && c.dmg == 0.0f, buf);
}

TEST_CASE("7) nessun colpo del messaggero senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 c = arena_mid();
  put(0, c + v3(-0.2f * (zd.wx1 - zd.wx0), 0.0f, 0.1f * (zd.wz1 - zd.wz0)));
  put(1, c + v3(0.2f * (zd.wx1 - zd.wx0), 0.0f, -0.15f * (zd.wz1 - zd.wz0)));
  static Marker before[MAX_MARKERS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[2] = { 0, 0 }, frames = 15000;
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
      if (g.pl[i].hp >= hp[i] - 0.5f || g.pl[i].hurt != 10) continue;   // (a burn of a pool or of the sun is not a blow)
      hits++;
      bool marked = false;
      for (int k = 0; k < MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[k];
        if (!m.alive || m.t < 30 || !in_mark(m, at[i], PL_R + 0.3f)) continue;
        if (m.kind == MK_LOB || m.kind == MK_LANE) {
          marked = true;
          by_kind[m.kind == MK_LANE ? 1 : 0]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, messaggero: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nelle corsie e nei raggi %d, senza segno da mezzo secondo %d%s", hits, frames, by_kind[0],
           by_kind[1], bad, why);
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

// The cells in the shade now, the nearest to p (the middle of a cell of the zone one stands on); false if none.
static bool shade_near(Vec3 p, Vec3* out) {
  float bd = 1e30f;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 q = cell_center(&g.L, cx, cz);
      if (!sun_shade_at(g, q.x, q.z) || !room(q, PL_R + 0.05f)) continue;
      bool deep = true;                              // (well in the shade: the cells round it too)
      for (int k = 0; k < 4 && deep; ++k) deep = sun_shade_at(g, q.x + (k == 0 ? 0.5f : (k == 1 ? -0.5f : 0.0f)), q.z + (k == 2 ? 0.5f : (k == 3 ? -0.5f : 0.0f)));
      const float d = dist2d(q, p);
      if (deep && d < bd) { bd = d; *out = q; }
    }
  return bd < 1e29f;
}

TEST_CASE("8) a 2/3 e a 1/3: prima le carte, poi IL MESSAGGERO ACCELERA! (prende un quarto) e il sole per 8 s; nel sole niente mosse: si posa vicino agli "
          "eroi, mai sull'ombra, e lo si colpisce dall'ombra; due terzi in una volta: due scelte e un'accelerazione") {
  game_set_cards_enabled(g, false);
  arena(2, "01");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  bool ok[2] = { false, false };
  char seen[2][400] = { "", "" };
  int flare[2] = { 0, 0 }, lanes[2] = { 0, 0 }, basks[2] = { 0, 0 }, on_shade[2] = { 0, 0 }, hit_from_shade[2] = { 0, 0 };
  float quarter = 0.0f, near_d[2] = { 99.0f, 99.0f };
  for (int phase = 0; phase < 2; ++phase) {
    put(0, arena_mid());
    put(1, arena_mid() + v3(2.0f, 0.0f, 1.0f));
    perch_near(0);
    b.wind = 10;
    b.hp = b.hp_max * (phase == 0 ? 0.6f : 0.3f);
    for (int f = 0; f < 900 && !g.cards_open; ++f) {
      keep_alive();
      step();
    }
    const bool cards = g.cards_open && g.offer[0].on && g.offer[1].on && b.act != MS_ACCEL && choose_cards();
    step();
    const bool accel = b.act == MS_ACCEL && b.stage == phase + 1 && !strcmp(g.msg, "IL MESSAGGERO ACCELERA!");
    snprintf(seen[phase], sizeof(seen[phase]), "%s / %s", g.msg, g.msg2);
    if (phase == 0) {
      const float h0 = b.hp;
      damage_boss(g, 100.0f, 0, false);
      quarter = h0 - b.hp;
    }
    // The heroes go into the shade when it is known; hero 0 shoots at the messenger from there.
    int rose = -1;
    bool in_shade = false;
    for (int f = 0; f < 1500; ++f) {
      keep_alive();
      for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
      if (g.sun != SUN_NONE && !in_shade) {
        Vec3 s0, s1;
        if (shade_near(g.pl[0].pos, &s0) && shade_near(g.pl[1].pos + v3(0.0f, 0.0f, 0.0f), &s1)) {
          put(0, s0);
          put(1, s1);
          in_shade = true;
        }
      }
      for (int k = 0; k < MAX_MARKERS; ++k) lanes[phase] += g.sun != SUN_NONE && g.mk[k].alive && g.mk[k].kind == MK_LANE && g.mk[k].t == 1;
      if (b.act == MS_BASK && b.act_t == 1) {
        basks[phase]++;
        on_shade[phase] += sun_shade_at(g, b.pos.x, b.pos.z);
        for (int a = 0; a < 16; ++a)
          on_shade[phase] += sun_shade_at(g, b.aim.x + d_cos(D_TWO_PI * (float)a / 16.0f) * LAND_R, b.aim.z + d_sin(D_TWO_PI * (float)a / 16.0f) * LAND_R);
        near_d[phase] = fminf(dist2d(b.pos, g.pl[0].pos), dist2d(b.pos, g.pl[1].pos));
      }
      if (b.act == MS_BASK && in_shade && f % 15 == 0) {   // shots from the shade, as a hero would aim them
        const Vec3 d = normalize(v3(b.pos.x - g.pl[0].pos.x, 0.0f, b.pos.z - g.pl[0].pos.z));
        Shot* s = shot_new(g, SK_BULLET, 0, player_chest(g.pl[0]) + d * 0.4f, d * 20.0f);
        if (s) {
          s->left = 12.0f;
          s->dmg = 1.0f;
          s->r = 0.12f;
        }
      }
      const float h0 = b.hp;
      step();
      hit_from_shade[phase] += b.act == MS_BASK && b.hp < h0;
      if (g.sun == SUN_FLARE && rose < 0) rose = f;
      flare[phase] += g.sun == SUN_FLARE;
      if (rose >= 0 && g.sun == SUN_NONE) break;
    }
    ok[phase] = cards && accel && rose > 0;
  }
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "a 2/3: prima le carte, poi \"%s\" (nel grido 100 ne tolgono %.0f), il sole (%d) e la vampata %d fotogrammi; a 1/3 \"%s\" (%d), %d "
           "fotogrammi; fase %d; carte G1 %d, G2 %d; nel sole: corsie segnate %d e %d, si posa a scaldarsi %d e %d volte, sull'ombra %d e %d, a %.1f e %.1f m "
           "dagli eroi all'ombra, colpito dall'ombra %d e %d volte", seen[0], (double)quarter, ok[0], flare[0], seen[1], ok[1], flare[1], b.stage + 1,
           ncards(0), ncards(1), lanes[0], lanes[1], basks[0], basks[1], on_shade[0], on_shade[1], (double)near_d[0], (double)near_d[1], hit_from_shade[0],
           hit_from_shade[1]);
  EXPECT(ok[0] && ok[1] && b.stage == 2 && fabsf(quarter - 25.0f) < 0.01f && abs(flare[0] - SUN_FLARE_T) <= 2 && abs(flare[1] - SUN_FLARE_T) <= 2 && ncards(0) == 2 &&
             lanes[0] == 0 && lanes[1] == 0 && basks[0] >= 1 && basks[1] >= 1 && on_shade[0] == 0 && on_shade[1] == 0 && near_d[0] < 7.0f && near_d[1] < 7.0f &&
             hit_from_shade[0] > 0 && hit_from_shade[1] > 0,
         buf);
  // Two thirds lost in one go: two choices in a row, one cry.
  game_set_cards_enabled(g, false);
  arena(1, "0");
  game_set_cards_enabled(g, true);
  put(0, arena_mid());
  perch_near(0);
  b.wind = 10;
  const unsigned seq = g.cards_seq;
  b.hp = b.hp_max * 0.3f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  bool ok2 = g.cards_open && choose_cards();
  for (int f = 0; f < 10 && b.act != MS_ACCEL; ++f) {
    if (g.cards_open) ok2 &= choose_cards();
    step();
  }
  snprintf(buf, sizeof(buf), "da 1 a meno di 1/3 in una volta: due scelte di fila (%u, carte %d), poi un'accelerazione sola (fase %d, \"%s\")", g.cards_seq - seq,
           ncards(0), b.stage + 1, g.msg);
  EXPECT(ok2 && g.cards_seq - seq == 2 && ncards(0) == 2 && b.stage == 2 && b.act == MS_ACCEL && !strcmp(g.msg, "IL MESSAGGERO ACCELERA!"), buf);
  game_set_cards_enabled(g, false);
}

TEST_CASE("9) il sole chiamato non si perde: la seconda accelerazione pochi secondi dopo la prima (prima dell'annuncio, nell'annuncio, nella vampata) "
          "allunga la vampata; mai un annuncio senza la sua vampata intera") {
  static const int DELAY[4] = { 40, 200, 400, 700 };
  static const char* const PHASE[3] = { "giu'", "annuncio", "vampata" };
  char line[700] = "";
  bool ok = true;
  for (int k = 0; k < 4; ++k) {
    arena(2, "01");
    put(0, arena_mid());
    perch_near(0);
    Boss& b = g.boss;
    b.stage = 1;
    messenger_force_act(g, MS_ACCEL);
    for (int f = 0; f < DELAY[k]; ++f) {
      keep_alive();
      for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
      step();
    }
    const int phase = g.sun;
    b.stage = 2;
    messenger_force_act(g, MS_ACCEL);              // (the second call)
    int flare = 0, warns = 0, flares = 0, prev = g.sun, shortest = 1 << 30, len = 0;
    bool whole = g.sun != SUN_FLARE;
    for (int f = 0; f < 2400; ++f) {
      keep_alive();
      for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100;
      step();
      if (g.sun == SUN_WARN && prev != SUN_WARN) warns++;
      if (g.sun == SUN_FLARE) {
        len++;
        flare++;
      } else if (prev == SUN_FLARE) {
        flares++;
        if (whole && len < shortest) shortest = len;
        len = 0;
        whole = true;
      }
      prev = g.sun;
    }
    ok &= flare >= SUN_FLARE_T && flares >= 1 && warns <= flares && shortest >= SUN_FLARE_T;
    char one[160];
    snprintf(one, sizeof(one), "%s D=%d (%s): vampata %d fotogrammi dalla seconda, vampate %d (la piu' corta %d), annunci %d", k ? ";" : "", DELAY[k],
             PHASE[phase < 0 || phase > 2 ? 0 : phase], flare, flares, shortest == 1 << 30 ? 0 : shortest, warns);
    strncat(line, one, sizeof(line) - strlen(line) - 1);
  }
  snprintf(buf, sizeof(buf), "la seconda chiamata D fotogrammi dopo la prima:%s", line);
  EXPECT(ok, buf);
}

// What it does in a stretch of frames (heroes kept alive and still): how fast it flies (on its way to a spire: the speed
// it flies at most often, a quarter of a metre a second at a time; round heroes it would hide it goes faster), how long a
// landing lasts on the ground, how fast it dives.
struct Cycle { float fly, dive; int lands, ground, dives; };
static Cycle watch_cycle(int frames, Vec3 p0, Vec3 p1) {
  Cycle c;
  memset(&c, 0, sizeof(c));
  const Boss& b = g.boss;
  static int seen[200];
  memset(seen, 0, sizeof(seen));
  for (int f = 0; f < frames; ++f) {
    put(0, p0);
    put(1, p1);
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 10;
    const Vec3 q = b.pos;
    const int was = b.act, was_t = b.act_t;
    step();
    const int v4 = (int)(dist2d(q, b.pos) / DT * 4.0f + 0.5f);
    if (b.act == MS_FLY && was == MS_FLY && b.queued != -1 && v4 > 20 && v4 < 200) seen[v4]++;
    if (b.act == MS_DIVE && was == MS_DIVE && b.act_t > b.wind) c.dive = fmaxf(c.dive, dist2d(q, b.pos) / DT);
    if (b.act == MS_LAND && (was != MS_LAND || b.act_t < was_t)) c.lands++;
    if (b.act == MS_DIVE && was != MS_DIVE) c.dives++;
    c.ground += b.fly_h <= 0.0f;
  }
  c.ground = c.lands > 0 ? c.ground / c.lands : c.ground;
  for (int k = 0; k < 200; ++k)
    if (seen[k] > 0 && (c.fly == 0.0f || seen[k] > seen[(int)(c.fly * 4.0f + 0.5f)])) c.fly = (float)k * 0.25f;
  return c;
}

TEST_CASE("10) piu' veloce a ogni fase: vola e si tuffa piu' svelto, sta meno a terra a ogni atterraggio (nell'ultima fase con due picchiate e stordito)") {
  Cycle c[3];
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    const Vec3 m = arena_mid();
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.5f : 0.2f));
    c[st] = watch_cycle(3 * 3600, m + v3(-3.0f, 0.0f, 3.0f), m + v3(3.0f, 0.0f, 4.0f));
  }
  snprintf(buf, sizeof(buf), "fasi 1, 2, 3 in tre minuti: vola a %.1f, %.1f, %.1f m/s; in picchiata a %.1f, %.1f, %.1f; atterraggi %d, %d, %d, a terra %d, %d, %d "
           "fotogrammi ciascuno; picchiate %d, %d, %d", (double)c[0].fly, (double)c[1].fly, (double)c[2].fly, (double)c[0].dive, (double)c[1].dive,
           (double)c[2].dive, c[0].lands, c[1].lands, c[2].lands, c[0].ground, c[1].ground, c[2].ground, c[0].dives, c[1].dives, c[2].dives);
  EXPECT(c[0].fly < c[1].fly && c[1].fly < c[2].fly && c[0].dive < c[1].dive && c[1].dive < c[2].dive && c[0].lands > 8 && c[1].lands >= c[0].lands &&
             c[0].ground > c[1].ground && c[0].ground >= 200 && c[0].ground <= 330 && c[2].dives >= 2 * c[2].lands - 2,
         buf);
}

TEST_CASE("11) l'ultima fase: la scia di luce lungo la corsia brucia 2 s, mai sotto un eroe, chi e' uscito dalla corsia non si brucia; dopo la seconda "
          "picchiata a terra stordito 2 s, prende il 50% in piu'; la scia e' di luce (POOL_LIGHT: brucia come il ferro fuso, \"scia di luce\" nel "
          "registro, bianca e oro)") {
  arena(2, "01");
  Boss& b = g.boss;
  b.stage = 2;
  b.hp = b.hp_max * 0.3f;
  g.boss_thirds = 2;
  put(0, arena_mid());
  put(1, arena_mid() + v3(1.0f, 0.0f, 2.0f));
  perch_near(0);
  quiet();
  b.alt = 0;
  b.wind = 1;
  // Both heroes leave every lane as soon as it is marked (sideways, out of it by a metre and more, on the side chosen when
  // it is marked) and then stand still.
  int pools = 0, light = 0, under = 0, burnt = 0, dazed_at = -1, dazed_len = 0, dives = 0, life = 0;
  float trail_len = 0.0f, more = 0.0f;
  int lane_k[2] = { -1, -1 }, lane_t[2] = { 0, 0 };
  Vec3 lane_w[2] = { v3(0, 0, 0), v3(0, 0, 0) };
  for (int f = 0; f < 3000 && !(dazed_at >= 0 && b.act != MS_DAZED); ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i)
      for (int k = 0; k < MAX_MARKERS; ++k) {
        const Marker& m = g.mk[k];
        if (!m.alive || m.kind != MK_LANE || !in_mark(m, g.pl[i].pos, PL_R + 1.0f)) continue;
        if (lane_k[i] != k || lane_t[i] > m.t) {
          const Vec3 d = dir_yaw(m.yaw);
          const float across = (g.pl[i].pos.x - m.pos.x) * d.z - (g.pl[i].pos.z - m.pos.z) * d.x;
          const float s = across >= 0.0f ? 1.0f : -1.0f;
          lane_w[i] = v3(d.z * s, 0.0f, -d.x * s);
          if (!way_out(g.pl[i].pos, lane_w[i], 1.5f)) lane_w[i] = lane_w[i] * -1.0f;
          lane_k[i] = k;
        }
        lane_t[i] = m.t;
        pad_to(i, lane_w[i].x, lane_w[i].z);
      }
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
    const int was = b.act;
    step();
    if (b.act == MS_DIVE && was != MS_DIVE) dives++;
    for (int k = 0; k < MAX_MARKERS; ++k) {
      const Marker& m = g.mk[k];
      if (!m.alive || m.kind != MK_POOL) continue;
      if (m.t == 1) {
        pools++;
        light += m.pool == POOL_LIGHT;
        for (int i = 0; i < 2; ++i) under += dist2d(g.pl[i].pos, m.pos) < m.r + PL_R * 0.5f;
        life = m.life;
      }
    }
    for (int i = 0; i < 2; ++i) burnt += g.pl[i].hot == HOT_POOL_LIGHT;
    if (b.act == MS_DAZED && dazed_at < 0) {
      dazed_at = f;
      more = boss_hurt(g, 10.0f);
      trail_len = b.lane;
    }
    dazed_len += b.act == MS_DAZED;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "ultima fase: %d picchiate, %d pozze di luce (POOL_LIGHT %d) lungo corsie di %.1f m (ognuna dura %d fotogrammi), sotto un eroe %d, "
           "fotogrammi bruciati %d; stordito dopo la seconda (%d) per %d fotogrammi, un colpo di 10 ne fa %.1f", dives, pools, light, (double)trail_len, life, under,
           burnt, dazed_at, dazed_len, (double)more);
  EXPECT(dives == 2 && pools >= 4 && light == pools && life == TRAIL_T && under == 0 && burnt == 0 && dazed_at > 0 && dazed_len >= DAZED_T - 1 &&
             fabsf(more - 15.0f) < 0.01f,
         buf);
  // Who stands in the lane is struck and pushed out; the trail is never laid under them; who walks into it burns.
  arena(1, "0");
  b.stage = 2;
  b.hp = b.hp_max * 0.3f;
  g.boss_thirds = 2;
  put(0, arena_mid());
  perch_near(0);
  quiet();
  messenger_force_act(g, MS_DIVE);
  const Vec3 dir = dir_yaw(b.act_yaw), mid = b.check + dir * (b.lane * 0.5f);
  put(0, mid);
  int laid_under = 0, walked = 0, back = -1, drawn = 0;
  float dmg = 0.0f;
  g_log_want = "brucia: scia di luce";
  g_log_hit[0] = 0;
  plat_set_sink(log_sink);
  for (int f = 0; f < 260; ++f) {
    if (b.act == MS_PERCH) b.act_t = 0;               // (one dive: then it rests)
    if (b.act == MS_DIVE) put(0, b.run < b.lane * 0.5f - 2.0f ? mid : g.pl[0].pos);
    const Hits h = step_hits();
    dmg += h.dmg[0];
    for (int k = 0; k < MAX_MARKERS; ++k)
      laid_under += g.mk[k].alive && g.mk[k].kind == MK_POOL && g.mk[k].t == 1 && dist2d(g.mk[k].pos, g.pl[0].pos) < g.mk[k].r;
    if (b.act != MS_DIVE && f > 60 && back < 0) {      // then, the dive over, back onto the trail (a pool of it): it burns
      const Marker* pool = 0;
      for (int k = 0; k < MAX_MARKERS; ++k)
        if (g.mk[k].alive && g.mk[k].kind == MK_POOL && (!pool || dist2d(g.mk[k].pos, mid) < dist2d(pool->pos, mid))) pool = &g.mk[k];
      if (pool) {
        put(0, pool->pos);
        back = f;
      }
    }
    if (back >= 0 && f > back && f < back + 40) walked += g.pl[0].hot == HOT_POOL_LIGHT;
    if (back >= 0 && f == back + 10) {                 // (the view: the pools of light drawn white and gold, under its glow)
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, 0);
      for (int i = 0; i < fd.nitems; ++i) drawn += fd.items[i].mesh == &M.pool[POOL_LIGHT];
    }
  }
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "fermo in mezzo alla corsia: preso %.0f, pozze sotto di lui %d; rimesso in mezzo alla scia brucia %d fotogrammi (%.0f al secondo, come "
           "il ferro fuso: %.0f; registro \"%s\"); pozze di luce disegnate %d", (double)dmg, laid_under, walked, (double)HOT_DPS[HOT_POOL_LIGHT],
           (double)HOT_DPS[HOT_POOL_IRON], g_log_hit, drawn);
  EXPECT(dmg >= DIVE_HIT * diff_dmg(g) - 0.01f && laid_under == 0 && walked > 20 && HOT_DPS[HOT_POOL_LIGHT] == HOT_DPS[HOT_POOL_IRON] && g_log_hit[0] &&
             drawn > 0 && M.pool[POOL_LIGHT].nt > 0,
         buf);
}

TEST_CASE("12) in volo si vede: nell'inquadratura della TV e dello schermo della console, con la sua ombra; non copre gli eroi, e il cerchio dove si "
          "posa si vede finche' non scende") {
  game_set_cards_enabled(g, true);
  Fight r[4];
  static const char* const WHO[2] = { "01", "0123" };
  for (int k = 0; k < 4; ++k) {
    view_set_hdmi(v, (k & 1) == 0);
    open_game(save_dir("lotte"));
    r[k] = fight(k < 2 ? 2 : 4, WHO[k / 2], 3 * 3600, 0, true);
  }
  view_set_hdmi(v, true);
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  for (int k = 0; k < 4; ++k) {
    const Fight& s = r[k];
    snprintf(buf, sizeof(buf), "%s, %s: in volo guardato %d volte: il messaggero nell'immagine %d, la sua ombra %d; mentre gira sopra la lotta (%d volte) tra la "
             "telecamera e un eroe %d; sopra il suo cerchio prima di scendere (%d volte) a coprirne un terzo %d", (k & 1) ? "schermo della console" : "TV",
             WHO[k / 2], s.looks, s.seen, s.shade_seen, s.round_looks, s.heroes_hidden, s.hover_looks, s.circle_hidden);
    // (Its body in the picture 90% of the time and more: the camera frames its body up in the air too (BossLook::air_north,
    // case 25), not when it is far from the heroes (more than 16 m: their framing alone) or rushes away faster than the
    // camera follows.)
    EXPECT(s.looks > 30 && s.seen * 10 >= s.looks * 9 && s.shade_seen * 20 >= s.looks * 19 && s.round_looks > 10 && s.heroes_hidden * 50 <= s.round_looks &&
               s.hover_looks > 5 && s.circle_hidden == 0,
           buf);
  }
}

TEST_CASE("13) chi sta lontano dalle guglie e' raggiunto lo stesso: dalle piume e dalle picchiate") {
  arena(2, "01");
  // The two cells of the arena farthest from the spires (at least 4 m apart), with room around them.
  Vec3 far[2] = { v3(0, 0, 0), v3(0, 0, 0) };
  float fd[2] = { 0.0f, 0.0f };
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      if (!room(p, 1.0f)) continue;
      float d = 1e30f;
      for (int k = 0; k < g.L.nspires; ++k) d = fminf(d, dist2d(p, g.L.spire[k]) - g.L.spire_r[k]);
      if (d > fd[0]) {
        if (dist2d(p, far[0]) > 4.0f) {
          far[1] = far[0];
          fd[1] = fd[0];
        }
        far[0] = p;
        fd[0] = d;
      } else if (d > fd[1] && dist2d(p, far[0]) > 4.0f) {
        far[1] = p;
        fd[1] = d;
      }
    }
  int hit[2] = { 0, 0 }, by[MS_COUNT + 1] = { 0 };
  for (int f = 0; f < 3 * 3600; ++f) {
    put(0, far[0]);
    put(1, far[1]);
    keep_alive();
    const Hits h = step_hits();
    for (int i = 0; i < 2; ++i)
      if (h.blow[i]) {
        hit[i]++;
        by[g.boss.act >= 0 && g.boss.act < MS_COUNT ? g.boss.act : MS_COUNT]++;
      }
  }
  snprintf(buf, sizeof(buf), "due eroi fermi a %.1f e %.1f m dalle guglie: in tre minuti colpiti %d e %d volte (piume %d, picchiate %d, atterraggi %d)", (double)fd[0],
           (double)fd[1], hit[0], hit[1], by[MS_FEATHERS] + by[MS_PERCH], by[MS_DIVE], by[MS_LAND]);
  EXPECT(fd[1] > 4.0f && hit[0] >= 4 && hit[1] >= 4 && by[MS_FEATHERS] + by[MS_PERCH] > 0, buf);
}

TEST_CASE("14) le spinte mai in una crepa: un'arena fatta a mano con le crepe accanto alle guglie e in mezzo; si posa lontano dalle crepe") {
  use_custom(MAP_CREPE);
  const bool in = arena(4, "0123") && !strcmp(g.L.name, "Prova crepe");
  // The cells next to a crack (a side), with room for a hero: there the heroes stand still, four at a time, a while each.
  static Vec3 spots[256];
  int ns = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W && ns < 256; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      if (!room(p) || level_hole_at(&g.L, p.x, p.z)) continue;
      bool next = false;
      for (int k = 0; k < 4 && !next; ++k) next = level_hole_at(&g.L, p.x + (k == 0 ? 1.0f : (k == 1 ? -1.0f : 0.0f)), p.z + (k == 2 ? 1.0f : (k == 3 ? -1.0f : 0.0f)));
      if (next) spots[ns++] = p;
    }
  int falls = 0, lands = 0, near_hole = 0, blows = 0, frames = 24000;
  for (int f = 0; f < frames && ns >= 4; ++f) {
    if (f % 300 == 0)
      for (int i = 0; i < 4; ++i) put(i, spots[(f / 300 * 7 + i * (ns / 4)) % ns]);
    keep_alive();
    for (int i = 0; i < 4; ++i) g.pl[i].invuln = 0;
    if (f == frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.6f);
    if (f == 2 * frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.3f);
    const int was = g.boss.act, deaths = g.deaths;
    const Hits h = step_hits();
    for (int i = 0; i < 4; ++i) blows += h.blow[i];
    falls += g.deaths - deaths;
    if ((g.boss.act == MS_PERCH || g.boss.act == MS_BASK) && was == MS_LAND) {
      lands++;
      for (int k = 0; k < 16; ++k) {
        const Vec3 q = g.boss.pos + dir_yaw(D_TWO_PI * (float)k / 16.0f) * (MESSENGER_R + PL_R + 0.3f);
        near_hole += level_hole_at(&g.L, q.x, q.z);
      }
    }
  }
  no_custom();
  snprintf(buf, sizeof(buf), "Prova crepe (%d): %d caselle accanto alle crepe; %d fotogrammi con quattro eroi fermi li', a turno: colpi presi %d, cadute nelle crepe "
           "%d; atterraggi %d, con una crepa sotto il suo corpo o a un passo %d", in, ns, frames, blows, falls, lands, near_hole);
  EXPECT(in && ns >= 12 && blows > 20 && falls == 0 && lands > 10 && near_hole == 0, buf);
}

TEST_CASE("15) Lesto: al sole non brucia e lo colpisce mentre si scalda; il suo scatto attraversa il messaggero posato; durante lo scatto la picchiata non "
          "lo prende") {
  arena(2, "40");
  Boss& b = g.boss;
  put(0, arena_mid());
  put(1, arena_mid() + v3(2.0f, 0.0f, 1.0f));
  perch_near(0);
  b.wind = 10;
  b.hp = b.hp_max * 0.6f;
  int sun_burn = 0, bask = 0;
  for (int f = 0; f < 1500 && !(bask > 0 && g.sun == SUN_NONE); ++f) {
    keep_alive();
    g.pl[1].invuln = 100;
    step();
    sun_burn += g.pl[0].hot == HOT_SUN;
    bask += b.act == MS_BASK;
  }
  // The dash through the messenger landed: 60 to it.
  put(0, arena_mid());
  perch_near(0);
  Vec3 d = normalize(v3(b.pos.x - g.pl[0].pos.x, 0.0f, b.pos.z - g.pl[0].pos.z));
  for (int k = 0; k < 16; ++k) {                   // (from where the way to it is free: no platform, no spire in between)
    const Vec3 dk = dir_yaw(yaw_of(d.x, d.z) + D_PI * (float)((k + 1) / 2) / 8.0f * ((k & 1) ? 1.0f : -1.0f));
    if (room(b.pos - dk * 3.5f) && way_out(b.pos - dk * 3.5f, dk, 3.5f)) {
      d = dk;
      break;
    }
  }
  put(0, b.pos - d * 3.5f);
  put(1, b.pos - d * 3.5f + v3(d.z, 0.0f, -d.x) * 2.0f);
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  g.pl[0].yaw = yaw_of(d.x, d.z);
  const float h0 = b.hp;
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[0].rx = d.x;
  g_pads[0].ry = d.z * AIM_FORESHORTEN;
  for (int f = 0; f < 30; ++f) {
    g_pads[0].btn = (f >= 10 && f < 12) ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float dash = h0 - b.hp;
  // The dive with Lesto in the middle of its lane, dashing out across it as the messenger comes.
  put(0, arena_mid());
  perch_near(0);
  quiet();
  messenger_force_act(g, MS_DIVE);
  const Vec3 dir = dir_yaw(b.act_yaw), mid = b.check + dir * (b.lane * 0.5f);
  put(0, mid);
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  float taken = 0.0f;
  bool dashed = false;
  for (int f = 0; f < 200 && (b.act == MS_DIVE || f < 2); ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    const float ahead = b.run - b.lane * 0.5f;
    g_pads[0].rx = dir.z;
    g_pads[0].ry = -dir.x * AIM_FORESHORTEN;
    if (b.act == MS_DIVE && b.act_t >= b.wind && ahead > -2.5f && !dashed) {
      g_pads[0].btn = 1u << PAD_L;
      dashed = true;
    }
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp) taken += hp - g.pl[0].hp;
    keep_alive();
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "Lesto nella vampata (%d fotogrammi del messaggero al sole): mai bruciato (%d); lo scatto attraverso il messaggero posato gli toglie %.0f "
           "(%.0f); scattando fuori dalla corsia della picchiata prende %.0f", bask, sun_burn, (double)dash, (double)(DASH_DMG), (double)taken);
  EXPECT(bask > 100 && sun_burn == 0 && dash >= DASH_DMG * 0.99f && taken == 0.0f, buf);
}

// 20000 frames with two heroes running round the arena: whether it ever went out of the arena, into an obstacle on the
// ground, how long its longest move lasted, the moves it made.
struct Run { int outside, inside, longest, air_max, acts[MS_COUNT]; };
static Run run_around(int n) {
  Run r;
  memset(&r, 0, sizeof(r));
  const ZoneDef& z = g.L.zones[g.zone];
  const Vec3 c = arena_mid();
  const float rx = 0.36f * (z.wx1 - z.wx0), rz = 0.36f * (z.wz1 - z.wz0);
  int prev = MS_NONE, air = 0;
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
      const float tx = c.x + rx * d_sin(a) - p.pos.x, tz = c.z + rz * d_cos(a) - p.pos.z, td = sqrtf(tx * tx + tz * tz);
      Vec3 dir = td > 1e-3f ? v3(tx / td, 0.0f, tz / td) : v3(0, 0, 0);
      for (int k = 0; k < 9 && td > 1e-3f; ++k) {    // (round the cracks: they run, they do not throw themselves in)
        const Vec3 dk = dir_yaw(yaw_of(tx, tz) + 0.4f * (float)((k + 1) / 2) * ((k & 1) ? 1.0f : -1.0f));
        if (room(p.pos + dk * 0.7f) && room(p.pos + dk * 1.4f)) {
          dir = dk;
          break;
        }
      }
      pad_to(i, dir.x, dir.z);
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    step();
    const Boss& b = g.boss;
    if (!b.alive) break;
    if (b.act >= 0 && b.act < MS_COUNT && b.act != prev) r.acts[b.act]++;
    prev = b.act;
    if (b.act != MS_NONE && b.act != MS_BASK && b.act_t > r.longest) r.longest = b.act_t;
    air = b.fly_h > 0.0f ? air + 1 : 0;
    r.air_max = air > r.air_max ? air : r.air_max;
    if (b.pos.x < z.wx0 || b.pos.x > z.wx1 || b.pos.z < z.wz0 - 1.5f || b.pos.z > z.wz1) r.outside++;
    if (b.fly_h <= 0.0f && !level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, boss_r(g) - 0.3f, PL_STEP, BODY_WALK)) r.inside++;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return r;
}

TEST_CASE("16) mai bloccato: 20000 fotogrammi con due eroi che corrono nell'arena, mai fuori dall'arena ne' a terra dentro un ostacolo; anche nell'arena con "
          "le crepe") {
  for (int k = 0; k < 2; ++k) {
    if (k == 1) use_custom(MAP_CREPE);
    arena(2, "01");
    const Run r = run_around(20000);
    snprintf(buf, sizeof(buf), "%s: fuori dall'arena %d, a terra dentro un ostacolo %d; la mossa piu' lunga %d fotogrammi, in aria al piu' %d di fila; mosse: voli %d, "
             "atterraggi %d, piume %d, picchiate %d, accelera %d, al sole %d, stordito %d", g.L.name, r.outside, r.inside, r.longest, r.air_max, r.acts[MS_FLY],
             r.acts[MS_LAND], r.acts[MS_FEATHERS], r.acts[MS_DIVE], r.acts[MS_ACCEL], r.acts[MS_BASK], r.acts[MS_DAZED]);
    EXPECT(r.outside == 0 && r.inside == 0 && r.longest < 700 && r.air_max < 900 && r.acts[MS_LAND] > 20 && r.acts[MS_FEATHERS] > 10 && r.acts[MS_DIVE] > 10 &&
               r.acts[MS_ACCEL] == 2 && r.acts[MS_BASK] >= 2 && r.acts[MS_DAZED] > 0,
           buf);
  }
  no_custom();
}

TEST_CASE("17) i giocatori automatici lo battono: in 4, in 2 e da soli, anche con Lesto, in un tempo vicino a quello del drago") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 5 * 3600 }, { 4, "0124", 5 * 3600 }, { 2, "01", 6 * 3600 }, { 2, "34", 6 * 3600 }, { 1, "0", 7 * 3600 },
                             { 1, "4", 7 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    const bool lesto = strchr(gr.chars, '4') != 0;
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti, tra 0,9 e 2,7; il drago 0,9-2,7; MAPPA COMPLETATA! %d dopo), "
             "colpi presi %d, cadute %d; atterraggi %d, piume %d, picchiate %d, stordito %d, accelera %d, vampate %d, pozze di luce %d; scatti di Lesto nel "
             "messaggero %d", gr.n, gr.chars, r.won ? "battuto" : "NON battuto", r.beaten, (double)r.beaten / 3600.0, r.frames - r.beaten, r.hits, r.deaths,
             r.landings, r.feathers, r.dives, r.dazed, r.accels, r.flares, r.trails, r.dashes);
    EXPECT(r.won && r.restarts == 0 && r.beaten >= 3600 * 9 / 10 && r.beaten <= 3600 * 27 / 10 && r.frames - r.beaten == BOSSES[BOSS_MESSAGGERO].done_wait &&
               r.accels == 2 && r.flares >= 2 && r.dives > 0 && r.trails > 0 && (!lesto || r.dashes > 0),
           buf);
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
    game_quick_start(g, boss_map(), 3, "024");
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
  snprintf(buf, sizeof(buf), "8000 fotogrammi con 3 giocatori automatici (Lesto compreso) e le carte: impronte %016llx e %016llx", (unsigned long long)h[0],
           (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// The triangles the messenger draws in this frame (the moving things with it and without it; its shadow, its trail of light
// and the glints, flat or tiny, not counted).
static int bird_tris(void) {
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

TEST_CASE("20) quanti triangoli: il messaggero tra 1.200 e 1.800 in ogni posa") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, seen[MS_COUNT] = { 0 }, top[MS_COUNT] = { 0 };
  view_camera(v, g, CAM_CUT_PLAY);
  for (int f = 0; f < 9000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    if (f == 3000) b.hp = b.hp_max * 0.6f;
    if (f == 6000) b.hp = b.hp_max * 0.3f;
    step();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = bird_tris();
    if (b.act >= 0 && b.act < MS_COUNT) {
      seen[b.act]++;
      top[b.act] = t > top[b.act] ? t : top[b.act];
    }
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  snprintf(buf, sizeof(buf), "il messaggero: da %d a %d triangoli (le pose viste e i loro massimi: vola %d/%d, scende %d/%d, posato %d/%d, piume %d/%d, picchiata "
           "%d/%d, si alza %d/%d, accelera %d/%d, stordito %d/%d, al sole %d/%d)", least, most, seen[MS_FLY], top[MS_FLY], seen[MS_LAND], top[MS_LAND], seen[MS_PERCH],
           top[MS_PERCH], seen[MS_FEATHERS], top[MS_FEATHERS], seen[MS_DIVE], top[MS_DIVE], seen[MS_RISE], top[MS_RISE], seen[MS_ACCEL], top[MS_ACCEL], seen[MS_DAZED],
           top[MS_DAZED], seen[MS_BASK], top[MS_BASK]);
  EXPECT(least >= 1200 && most <= 1800 && seen[MS_FEATHERS] > 0 && seen[MS_DIVE] > 0 && seen[MS_DAZED] > 0 && seen[MS_BASK] > 0, buf);
}

// --- what the slices asked of the common files (0.10): the defeat, the body, the camera, the spires ----------------------------

// The messenger beaten in this step (its health to zero), then the steps until "MAPPA COMPLETATA!" (at most `limit`): the big
// message and its small line right after the defeat (and the frames a big message waits then: Game::msg_hold), in how many
// steps its message was on the screen before the end of the map, the steps after the defeat with a sun (announced or
// flaring), the damage the heroes took after the step of the defeat, Boss::dead_t (its fall) when the map was won.
struct Beaten { int done_at, msg_frames, sun_frames, dead_t, hold; float hurt; char big[160], small[224], last[160]; };
static Beaten beat_now(int limit) {
  Beaten r;
  memset(&r, 0, sizeof(r));
  r.done_at = -1;
  g.spawn_wait = 0;                                // (quiet stops the end of the map too: no monster comes all the same)
  g.boss.hp = 0.0f;
  step();                                          // (it falls in this step)
  snprintf(r.big, sizeof(r.big), "%s", g.msg);
  snprintf(r.small, sizeof(r.small), "%s", g.msg2);
  r.hold = g.msg_hold;
  for (int f = 0; f < limit && g.screen == SC_PLAY; ++f) {
    if (g.phase == PH_MAP_DONE) {
      r.done_at = f;
      r.dead_t = g.boss.dead_t;
      snprintf(r.last, sizeof(r.last), "%s", g.msg);
      break;
    }
    r.msg_frames += g.msg_t > 0 && !strcmp(g.msg, "MESSAGGERO ALATO SCONFITTO!");
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    r.sun_frames += g.sun != SUN_NONE;
    for (int i = 0; i < MAX_PLAYERS; ++i) r.hurt += g.pl[i].active ? fmaxf(0.0f, hp[i] - g.pl[i].hp) : 0.0f;
  }
  return r;
}

TEST_CASE("21) sconfitto, il suo messaggio si legge prima di MAPPA COMPLETATA! (BossDef::done_wait): la prima volta \"Lesto si unisce a voi!\", "
          "poi \"il sole di Caloris tramonta\"; la caduta si vede tutta; chi cade intanto non fa rifare la zona") {
  open_game(save_dir("sconfitta"));
  const int wait = BOSSES[BOSS_MESSAGGERO].done_wait, fall = look::BOSS_LOOKS[BOSS_MESSAGGERO].dead_frames;
  Beaten r[2];
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, arena_mid());
    put(1, arena_mid() + v3(2.0f, 0.0f, 1.0f));
    perch_near(0);
    r[k] = beat_now(600);
  }
  // Alone, and down in the wait: the map is won all the same (no zone to play again).
  arena(1, "0");
  put(0, arena_mid());
  perch_near(0);
  g.spawn_wait = 0;
  g.boss.hp = 0.0f;
  step();
  g.pl[0].invuln = 0;
  hurt_player(g, 0, 100000.0f, g.pl[0].pos + v3(1.0f, 0.0f, 0.0f), 0.0f);
  const bool down = !g.pl[0].alive;
  int f = 0;
  for (; f < 600 && g.phase != PH_MAP_DONE && g.phase != PH_WIPE; ++f) step();
  const bool won = g.phase == PH_MAP_DONE && g.wipes == 0 && g.map_wipes == 0;
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "la prima volta \"%s\" / \"%s\", sullo schermo %d fotogrammi prima di \"%s\" (dopo %d; la caduta al fotogramma %d di %d); la "
           "seconda \"%s\", %d fotogrammi; da solo, a terra mentre aspetta: %s dopo %d fotogrammi (zone rifatte %d)", r[0].big, r[0].small, r[0].msg_frames,
           r[0].last, r[0].done_at, r[0].dead_t, fall, r[1].small, r[1].msg_frames, won ? "MAPPA COMPLETATA!" : "NO", f, g.wipes);
  EXPECT(!strcmp(r[0].big, "MESSAGGERO ALATO SCONFITTO!") && !strcmp(r[0].small, "Lesto si unisce a voi!") && !strcmp(r[1].small, "il sole di Caloris tramonta") &&
             wait >= 120 && r[0].msg_frames == wait && r[1].msg_frames == wait && r[0].done_at == wait && r[1].done_at == wait && r[0].dead_t >= fall &&
             !strcmp(r[0].last, "MAPPA COMPLETATA!") && down && won,
         buf);
  // The bosses of the other planets: "MAPPA COMPLETATA!" in the step of their defeat, as before (their references); (0.11) the
  // Great Red Spot of Jupiter waits as the messenger does, (0.12) and so does the Guardian of Saturn.
  bool others = BOSSES[BOSS_MACCHIA].done_wait == wait && BOSSES[BOSS_GUARDIANO].done_wait == wait;
  for (int k = 0; k < NBOSSES; ++k) others &= k == BOSS_MESSAGGERO || k == BOSS_MACCHIA || k == BOSS_GUARDIANO || BOSSES[k].done_wait == 0;
  EXPECT(others, "gli altri boss senza attesa: la Terra, la Luna, Marte e Venere come prima; la macchia di Giove e il Guardiano di Saturno aspettano come il messaggero");
}

// The cell nearest to p out of the shade of the sun now, with room for a hero.
static Vec3 sunny_near(Vec3 p) {
  float bd = 1e30f;
  Vec3 best = p;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 q = cell_center(&g.L, cx, cz);
      if (!room(q, PL_R + 0.3f) || sun_shade_at(g, q.x, q.z)) continue;
      const float d = dist2d(q, p);
      if (d < bd) {
        bd = d;
        best = q;
      }
    }
  return best;
}

TEST_CASE("22) sconfitto, il sole di Caloris tramonta subito: dal passo dopo la sconfitta niente vampata e niente danni, anche se cade durante "
          "l'annuncio (il suo messaggio subito, non dopo quello del sole) o la vampata; poi niente sole fino alla fine della mappa") {
  open_game(save_dir("sconfitta"));
  static const char* const WHEN[2] = { "nell'annuncio", "nella vampata" };
  const int wait = BOSSES[BOSS_MESSAGGERO].done_wait;
  bool ok = true;
  char line[1400] = "";
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, arena_mid());
    put(1, arena_mid() + v3(2.0f, 0.0f, 1.0f));
    perch_near(0);
    sun_flare(g, SUN_FLARE_T);
    bool placed = false;
    float burnt = 0.0f;
    for (int f = 0; f < 900; ++f) {
      if (g.sun != SUN_NONE && !placed) {             // (both out of the shade: the flare burns them)
        put(0, sunny_near(arena_mid()));
        put(1, sunny_near(arena_mid() + v3(3.0f, 0.0f, 2.0f)));
        placed = true;
      }
      keep_alive();
      const float hp = g.pl[0].hp;
      step();
      burnt += hp - g.pl[0].hp;
      if (k == 0 && g.sun == SUN_WARN && g.sun_t >= 40) break;
      if (k == 1 && g.sun == SUN_FLARE && g.sun_t >= 60) break;
    }
    keep_alive();
    const int sun0 = g.sun;
    const Beaten r = beat_now(600);
    int later = 0;
    for (int f = 0; f < 400 && g.screen == SC_PLAY; ++f) {   // (to the statistics: still no sun)
      step();
      later += g.sun != SUN_NONE || g.sun_next != 0;
    }
    char one[600];
    snprintf(one, sizeof(one), "%s%s (bruciati prima %.0f): subito \"%s\" (messaggi trattenuti %d), sole dopo la sconfitta %d fotogrammi, danni %.1f, MAPPA "
             "COMPLETATA! dopo %d, sole fino alle statistiche %d", k ? "; " : "", WHEN[k], (double)burnt, r.big, r.hold, r.sun_frames, (double)r.hurt, r.done_at,
             later);
    strncat(line, one, sizeof(line) - strlen(line) - 1);
    ok &= sun0 == (k == 0 ? SUN_WARN : SUN_FLARE) && (k == 0 || burnt > 0.0f) && !strcmp(r.big, "MESSAGGERO ALATO SCONFITTO!") && r.hold == 0 &&
          r.sun_frames == 0 && r.hurt == 0.0f && r.done_at == wait && later == 0 && g.screen == SC_STATS;
  }
  open_game(save_dir("prove"));
  EXPECT(ok, line);
}

TEST_CASE("23) vinta l'arena, sulla mappa 17 (Le Rupi) il sole torna come prima: lo stato del boss ricomincia da zero a ogni mappa") {
  open_game(save_dir("sconfitta"));
  arena(1, "0");
  put(0, arena_mid());
  perch_near(0);
  const Beaten r = beat_now(600);
  for (int f = 0; f < 600 && g.screen == SC_PLAY; ++f) step();
  const bool stats = g.screen == SC_STATS;
  int m17 = -1;
  for (int i = 0; i < maps_count() && m17 < 0; ++i)
    if (maps_world(i) == WORLD_MERCURIO) m17 = i;
  start_map(g, m17);                               // (as CHI GIOCA? does with the map chosen)
  quiet();
  const bool clean = g.screen == SC_PLAY && g.map_idx == m17 && !g.boss.alive && g.boss.dead_t == 0 && !boss_waits(g);
  const int first = g.sun_next;
  int warn = -1, flare = -1;
  for (int f = 0; f < 40 * 60 && flare < 0; ++f) {
    keep_alive();
    step();
    if (g.sun == SUN_WARN && warn < 0) warn = f;
    if (g.sun == SUN_FLARE && flare < 0) flare = f;
  }
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "Caloris vinta (MAPPA COMPLETATA! dopo %d), statistiche %s; poi la mappa %d (%s): il boss azzerato %s, il primo sole fra %d "
           "fotogrammi, annunciato al %d, la vampata al %d", r.done_at, stats ? "si'" : "NO", m17 + 1, g.L.name, clean ? "si'" : "NO", first, warn, flare);
  EXPECT(r.done_at > 0 && stats && m17 >= 0 && clean && g.L.sun_every > 0 && first >= 10 * 60 && warn > 0 && warn <= 26 * 60 && flare > warn, buf);
}

TEST_CASE("24) il corpo del messaggero posato non porta un eroe in una crepa: la spinta si ferma e l'eroe resta dov'e', poi ne esce a piedi; senza la "
          "crepa lo sposta come prima") {
  arena(1, "0");
  Boss& b = g.boss;
  put(0, arena_mid());
  perch_near(0);
  // An open cell of the arena far from the messenger and from the spires, a crack on its east side; its body over the hero
  // from the west: it would shove them east, into the crack.
  int cx = -1, cz = -1;
  float bd = 1e30f;
  for (int z = 0; z < g.L.H; ++z)
    for (int x = 0; x + 1 < g.L.W; ++x) {
      const Vec3 q = cell_center(&g.L, x, z);
      if (!room(q, 3.0f) || dist2d(q, b.pos) < 7.0f) continue;
      const float d = dist2d(q, arena_mid());
      if (d < bd) {
        bd = d;
        cx = x;
        cz = z;
      }
    }
  const Vec3 c = cell_center(&g.L, cx, cz);
  g.L.cell[cz][cx + 1] = C_PIT;
  put(0, c);
  b.pos = b.aim = v3(c.x - (MESSENGER_R + PL_R - 0.7f), 0.0f, c.z);
  int falls = 0;
  for (int f = 0; f < 60; ++f) {
    keep_alive();
    step();
    falls += !g.pl[0].alive || level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
  }
  const float stayed = dist2d(g.pl[0].pos, c);
  pad_to(0, 0.0f, -1.0f);                          // (then north, on foot: out of its body)
  for (int f = 0; f < 40; ++f) {
    keep_alive();
    step();
    falls += !g.pl[0].alive || level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float out = dist2d(g.pl[0].pos, b.pos);
  // Without the crack: its body shoves them out at once, as before.
  g.L.cell[cz][cx + 1] = C_FLOOR;
  put(0, c);
  step();
  const float shoved = dist2d(g.pl[0].pos, b.pos);
  snprintf(buf, sizeof(buf), "il messaggero posato con il corpo sopra un eroe a mezzo metro da una crepa: cadute %d (vite perse %d), l'eroe si e' mosso di %.2f m; "
           "camminando a nord e' fuori dal suo corpo (%.2f m dal centro, il corpo %.2f); senza la crepa spinto fuori in un passo (%.2f m)", falls, g.deaths,
           (double)stayed, (double)out, (double)(MESSENGER_R + PL_R), (double)shoved);
  EXPECT(cx >= 0 && falls == 0 && g.deaths == 0 && stayed < 0.01f && out >= MESSENGER_R + PL_R - 0.01f && shoved >= MESSENGER_R + PL_R - 0.01f, buf);
}

// Hero 0 on the free point of the middle column of the arena nearest to its north edge, hero 1 14 m south of them: the
// camera frames them both, and the messenger up in the air north of the first.
static void north_and_south(Vec3* n0, Vec3* s1) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = arena_mid();
  *n0 = mid;
  for (float z = zd.wz0 + 0.5f; z < mid.z; z += 0.5f)
    if (room(v3(mid.x, 0.0f, z), PL_R + 0.2f)) {
      *n0 = v3(mid.x, 0.0f, z);
      break;
    }
  *s1 = *n0 + v3(0.0f, 0.0f, 14.0f);
  for (int k = 1; k < 16 && !room(*s1, PL_R + 0.2f); ++k) *s1 = *n0 + v3((k & 1) ? -0.5f * (float)k : 0.5f * (float)k, 0.0f, 14.0f);
}

TEST_CASE("25) in volo resta nell'inquadratura anche con un eroe al muro nord e l'altro molto piu' a sud (TV e schermo della console), e gli eroi pure") {
  arena(2, "01");
  Vec3 n0, s1;
  north_and_south(&n0, &s1);
  const int LOOKS = 135;                         // (from frame 60 to 599, one in four)
  int looks[2] = { 0, 0 }, seen[2] = { 0, 0 }, heroes[2] = { 0, 0 };
  float north = 0.0f;
  for (int t = 0; t < 2; ++t) {
    view_set_hdmi(v, t == 0);
    put(0, n0);
    put(1, s1);
    messenger_force_act(g, MS_FLY);
    view_camera(v, g, CAM_CUT);
    for (int f = 0; f < 600; ++f) {
      put(0, n0);
      put(1, s1);
      keep_alive();
      step();
      if (g.boss.fly_h < MESSENGER_FLY_H - 0.01f && g.boss.act != MS_FLY) messenger_force_act(g, MS_FLY);   // (always up there)
      if (f < 60 || f % 4) continue;
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, 0);
      const Camera& c = fd.cam;
      const Boss& b = g.boss;
      if (b.fly_h >= BOSS_ALOFT) {
        looks[t]++;
        seen[t] += in_picture(c, v3(b.pos.x, BODY_Y + b.fly_h * FLY_K, b.pos.z), 4.0f);
        north = fmaxf(north, n0.z - b.pos.z);
      }
      heroes[t] += in_picture(c, player_chest(g.pl[0]), 2.0f) && in_picture(c, player_chest(g.pl[1]), 2.0f);
    }
  }
  view_set_hdmi(v, true);
  snprintf(buf, sizeof(buf), "un eroe al muro nord, l'altro %.0f m piu' a sud, il messaggero in volo fino a %.1f m a nord del primo: nell'immagine della TV %d volte "
           "su %d, della console %d su %d; gli eroi tutti e due %d e %d volte su %d", (double)(s1.z - n0.z), (double)north, seen[0], looks[0], seen[1], looks[1],
           heroes[0], heroes[1], LOOKS);
  // (Before, with the box round its shadow: a third of the time on the TV, two thirds on the console. The camera follows
  // smoothly: a rush of the messenger to the north can still leave it out for a moment.)
  EXPECT(looks[0] > 50 && looks[1] > 50 && seen[0] * 10 >= looks[0] * 9 && seen[1] * 10 >= looks[1] * 9 && heroes[0] == LOOKS && heroes[1] == LOOKS, buf);
}

// An open arena with four spires (2 x 2) far apart, for the rules of the spires of maps/LEGGIMI.txt (the cells round one of them
// are changed in memory); and the same with the spire at the north-west two cells from the rim: then that one does not count.
static const char* const MAP_APERTA =
  "nome: Prova aperta\nmondo: mercurio\nstile: caloris\nboss: messaggero\n---\n"
  "########################################\n"
  "#......................................#\n"
  "#......................................#\n"
  "#..................B...................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#........##..................##........#\n"
  "#........##..................##........#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#........##..................##........#\n"
  "#........##..................##........#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#..................12..................#\n"
  "#..................34..................#\n"
  "#......................................#\n"
  "########################################\n";
static const char* const MAP_ORLO =
  "nome: Prova orlo\nmondo: mercurio\nstile: caloris\nboss: messaggero\n---\n"
  "########################################\n"
  "#......................................#\n"
  "#......................................#\n"
  "#..................B...................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#.##.........................##........#\n"
  "#.##.........................##........#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#........##..................##........#\n"
  "#........##..................##........#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#......................................#\n"
  "#..................12..................#\n"
  "#..................34..................#\n"
  "#......................................#\n"
  "########################################\n";

// The floor cells at distance r (in cells, all round) from the box of cells x0..x1, z0..z1 turned into kind c.
static void ring_of(int x0, int z0, int x1, int z1, int r, uint8_t c) {
  for (int z = z0 - r; z <= z1 + r; ++z)
    for (int x = x0 - r; x <= x1 + r; ++x) {
      if (x > x0 - r && x < x1 + r && z > z0 - r && z < z1 + r) continue;
      if (x < 0 || z < 0 || x >= g.L.W || z >= g.L.H || g.L.cell[z][x] != C_FLOOR) continue;
      g.L.cell[z][x] = c;
    }
}

TEST_CASE("26) le guglie come dice il LEGGIMI: due caselle d'arena attorno, o non contano; senza circa 3,5 m liberi ai piedi, o con una crepa entro 4 m, "
          "il messaggero non ci si posa; si tuffa lungo corsie libere di almeno 5 m, e le piattaforme in mezzo le chiudono") {
  static Level lv;
  char err[300] = "", err2[300] = "";
  const bool open = level_parse(&lv, MAP_APERTA, err, sizeof(err)) && lv.nspires == 4;
  const bool rim = level_parse(&lv, MAP_ORLO, err2, sizeof(err2));
  snprintf(buf, sizeof(buf), "l'arena aperta con quattro guglie accettata (%d%s%s); con una guglia a due caselle dall'orlo rifiutata (%d: \"%s\")", open,
           err[0] ? ": " : "", err, !rim, err2);
  EXPECT(open && !rim && strstr(err2, "3 guglie"), buf);
  use_custom(MAP_APERTA);
  const bool in = arena(1, "0") && !strcmp(g.L.name, "Prova aperta") && g.L.nspires == 4;
  // The spires by where they are: a the north-west one, sb the north-east one, sc the south-west one.
  int a = 0, sb = 0, sc = 0;
  for (int k = 1; k < g.L.nspires; ++k) {
    if (g.L.spire[k].x + g.L.spire[k].z < g.L.spire[a].x + g.L.spire[a].z) a = k;
    if (g.L.spire[k].x - g.L.spire[k].z > g.L.spire[sb].x - g.L.spire[sb].z) sb = k;
    if (g.L.spire[k].z - g.L.spire[k].x > g.L.spire[sc].z - g.L.spire[sc].x) sc = k;
  }
  int ax = 0, az = 0;
  level_cell(&g.L, g.L.spire[a].x - 0.5f, g.L.spire[a].z - 0.5f, &ax, &az);   // (its north-west cell: the spires are 2 x 2)
  const Vec3 near_a = g.L.spire[a] + v3(0.0f, 0.0f, 2.5f);
  static uint8_t saved[LV_MAX_H][LV_MAX_W];
  memcpy(saved, g.L.cell, sizeof(saved));
  // Where it lands for a hero right by spire a, with rocks or cracks all round it `ring` cells from its sides.
  auto lands_at = [&](int ring, uint8_t kind) {
    memcpy(g.L.cell, saved, sizeof(saved));
    if (ring > 0) ring_of(ax, az, ax + 1, az + 1, ring, kind);
    put(0, near_a);
    g.boss.den = g.boss.side_t = -1;
    messenger_force_act(g, MS_LAND);
    const int k = g.boss.queued;
    memcpy(g.L.cell, saved, sizeof(saved));
    return k;
  };
  const int free_a = lands_at(0, C_FLOOR), rocks3 = lands_at(3, C_ROCK), rocks5 = lands_at(5, C_ROCK), crack4 = lands_at(4, C_PIT), crack5 = lands_at(5, C_PIT);
  snprintf(buf, sizeof(buf), "%s: con un eroe accanto alla guglia %d ci si posa (%d); con i massi a 2 m dai suoi lati %d, a 4 m %d; con le crepe a 3 m %d, a 4 m %d",
           g.L.name, a + 1, free_a + 1, rocks3 + 1, rocks5 + 1, crack4 + 1, crack5 + 1);
  EXPECT(in && free_a == a && rocks3 != a && rocks5 == a && crack4 != a && crack5 == a, buf);
  // The dives from the foot of spire a: the hero on the way to sc (south) and it dives there; with a row of platforms across the
  // arena between them, to sb (east: its lane along the north is free); no lane shorter than 5 m.
  put(0, near_a);
  perch_near(0);
  const int at = g.boss.den;
  put(0, (g.L.spire[a] + g.L.spire[sc]) * 0.5f);
  const bool d1 = messenger_force_act(g, MS_DIVE);
  const int to1 = g.boss.queued;
  const float len1 = g.boss.lane;
  int px = 0, pz = 0;
  level_cell(&g.L, 0.0f, 0.5f * (g.L.spire[a].z + g.L.spire[sc].z), &px, &pz);
  for (int x = 1; x + 1 < g.L.W; ++x) g.L.cell[pz][x] = C_PLATFORM;
  g.boss.act = MS_PERCH;
  g.boss.pos = g.boss.check;                      // (back at the start of its lane)
  const bool d2 = messenger_force_act(g, MS_DIVE);
  const int to2 = g.boss.queued;
  const float len2 = g.boss.lane;
  memcpy(g.L.cell, saved, sizeof(saved));
  no_custom();
  snprintf(buf, sizeof(buf), "posato alla guglia %d, l'eroe sulla strada della %d: si tuffa verso la %d (%.1f m); con le piattaforme in mezzo verso la %d (%.1f m)",
           at + 1, sc + 1, d1 ? to1 + 1 : 0, (double)len1, d2 ? to2 + 1 : 0, (double)len2);
  EXPECT(at == a && d1 && to1 == sc && len1 >= 5.0f && d2 && to2 == sb && len2 >= 5.0f, buf);
}

// (0.10, the review) How many cells in the shade of the sun now are within r of p (their nearest point: the circle of its
// landing), and is the square of half side r round p out of the grid on some side?
static int shade_in_circle(Vec3 p, float r) {
  int n = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (!((g.sun_shade[cz][cx >> 3] >> (cx & 7)) & 1u)) continue;
      const Vec3 m = cell_center(&g.L, cx, cz);
      const float ex = fmaxf(0.0f, fabsf(p.x - m.x) - 0.5f), ez = fmaxf(0.0f, fabsf(p.z - m.z) - 0.5f);
      n += ex * ex + ez * ez <= r * r;
    }
  return n;
}
static bool square_out(Vec3 p, float r) {
  int cx, cz;
  return !level_cell(&g.L, p.x - r, p.z - r, &cx, &cz) || !level_cell(&g.L, p.x + r, p.z + r, &cx, &cz);
}

TEST_CASE("27) al sole il messaggero non si posa mai con l'ombra nel cerchio, anche vicino ai muri nord: ovunque stia l'eroe, da ogni parte venga il "
          "sole (i posti vicino all'orlo della griglia contano come gli altri: la scelta e' la stessa con ogni compilatore)") {
  arena(1, "0");
  quiet();
  const ZoneDef& zd = g.L.zones[g.zone];
  uint64_t h = 1469598103934665603ull;
  int choices = 0, shaded = 0, edge = 0, wrong = 0, north = 0;
  float worst_z = 1e30f;
  for (int dir = 0; dir < 8; ++dir) {
    g.sun = SUN_FLARE;
    g.sun_t = 10;
    g.sun_len = 100000;
    g.sun_yaw = (float)dir * (D_PI * 0.25f);
    lee_cells(&g.L, g.sun_yaw, SUN_SHADE, g.sun_shade);
    for (float z = zd.wz0 + 0.25f; z < zd.wz1; z += 0.5f)
      for (float x = zd.wx0 + 0.25f; x < zd.wx1; x += 0.5f) {
        const Vec3 p = v3(x, 0.0f, z);
        if (!room(p, PL_R)) continue;
        // The spots it looks at round the hero in the sun (as its rules: rings of 3.5, 4.5 and 5.5 m) with the square of its
        // check of the shade (its circle and a hero's body) out of the grid: the case that read what level_cell left unset.
        for (int ring = 0; ring < 3; ++ring)
          for (int a = 0; a < 16; ++a) {
            const Vec3 q = p + dir_yaw(D_TWO_PI * ((float)a + 0.5f * (float)ring) / 16.0f) * (3.5f + 1.0f * (float)ring);
            edge += level_zone_at(&g.L, q.x, q.z) == g.zone && square_out(q, LAND_R + PL_R);
          }
        put(0, p);
        memset(g.mk, 0, sizeof(g.mk));
        messenger_force_act(g, MS_LAND);
        const Vec3 s = g.boss.aim;
        const int32_t vk[3] = { (int32_t)lrintf(s.x * 1000.0f), (int32_t)lrintf(s.z * 1000.0f), g.boss.queued };
        const uint8_t* bytes = (const uint8_t*)vk;
        for (size_t i = 0; i < sizeof(vk); ++i) h = (h ^ bytes[i]) * 1099511628211ull;
        choices++;
        shaded += shade_in_circle(s, LAND_R) > 0;
        wrong += level_zone_at(&g.L, s.x, s.z) != g.zone || !level_body_ok(&g.L, s.x, s.z, 0.0f, MESSENGER_R, PL_STEP, BODY_WALK | BODY_PIT);
        north += square_out(s, LAND_R + PL_R);
        worst_z = fminf(worst_z, s.z);
      }
  }
  sun_reset(g);
  memset(g.mk, 0, sizeof(g.mk));
  snprintf(buf, sizeof(buf), "%s, il sole da 8 parti, l'eroe ogni mezzo metro: %d scelte (impronta %016llx), posti guardati con il riquadro dell'ombra "
           "fuori dalla griglia %d; con l'ombra nel cerchio %d, fuori dall'arena o in un ostacolo %d; posati vicino all'orlo %d volte (il piu' a nord a "
           "%.2f, l'arena da %.2f)", g.L.name, choices, (unsigned long long)h, edge, shaded, wrong, north, (double)worst_z, (double)zd.wz0);
  EXPECT(choices > 5000 && edge > 0 && shaded == 0 && wrong == 0, buf);
}

// (0.10, the review) A crate of the map (the first one that is not a capsule) moved onto the cell of p, whole. Its index in
// Level::dyn (-1: the map has none).
static int crate_at(Vec3 p) {
  int d = -1, cx, cz;
  for (int i = 0; i < g.L.ndyn && d < 0; ++i)
    if (g.L.dyn[i].type == C_BREAK && !g.L.dyn[i].capsule) d = i;
  if (d < 0 || !level_cell(&g.L, p.x, p.z, &cx, &cz)) return -1;
  const int ox = g.L.dyn[d].cx, oz = g.L.dyn[d].cz;
  if (g.L.dyn_at[oz][ox] == d) {
    g.L.dyn_at[oz][ox] = -1;
    g.L.cell[oz][ox] = C_FLOOR;
  }
  g.L.cell[cz][cx] = C_BREAK;
  g.L.dyn_at[cz][cx] = (int16_t)d;
  g.L.dyn[d].cx = (int16_t)cx;
  g.L.dyn[d].cz = (int16_t)cz;
  g.L.dyn[d].hp = CRATE_HP;
  g.L.dyn[d].zone = (uint8_t)g.zone;
  return d;
}

TEST_CASE("28) le piume vanno fin dove i loro raggi sono segnati, non oltre: una cassa su un raggio rotta mentre si segna non lo allunga (chi sta dietro "
          "la cassa, mai in un raggio segnato, non e' colpito)") {
  // Landed at the spire nearest to the middle of the arena, hero 1 5 m in front of it (the middle spoke); on a spoke to the
  // side a crate and hero 2 3 m behind it; the crate broken 10 frames before the feathers.
  arena(2, "01");
  keep_alive();
  const Vec3 mid = arena_mid();
  put(0, mid);
  put(1, mid + v3(1.0f, 0.0f, 0.0f));
  perch_near(0);
  Boss& b = g.boss;
  const float a = yaw_of(mid.x - b.pos.x, mid.z - b.pos.z);
  Vec3 h0 = mid, cr = mid, h1 = mid;
  float spoke = 0.0f;
  bool found = false;
  for (int s = -2; s <= 2 && !found; ++s)
    for (float dc = 2.5f; dc <= 8.0f && !found && s != 0; dc += 0.5f) {
      const float sy = a + 0.3f * (float)s;
      const Vec3 q = b.pos + dir_yaw(sy) * dc, q1 = b.pos + dir_yaw(sy) * (dc + 3.0f), q0 = b.pos + dir_yaw(a) * 5.0f;
      if (!room(q, 0.3f) || !room(q1, 0.3f) || !room(q0, 0.3f)) continue;
      found = true;
      spoke = sy;
      cr = q;
      h1 = q1;
      h0 = q0;
    }
  const int d = found ? crate_at(cr) : -1;
  put(0, h0);
  put(1, h1);
  quiet();
  if (d >= 0) messenger_force_act(g, MS_FEATHERS);
  float dmg[2] = { 0.0f, 0.0f }, marked = -1.0f;
  int broke = -1, in_spoke = 0;
  for (int f = 0; f < 200 && d >= 0; ++f) {
    int flying = 0;
    for (int k = 0; k < MAX_SHOTS; ++k) flying += g.sh[k].alive && g.sh[k].kind == SK_FEATHER;
    if (b.act != MS_FEATHERS) {                      // (one fan: then it stays where it is until the feathers are gone)
      if (!flying) break;
      b.act = MS_PERCH;
      b.act_t = 0;
      b.wind = 100000;
    }
    put(0, h0);
    put(1, h1);
    if (broke < 0 && b.act == MS_FEATHERS && b.act_t == b.wind - 10) {
      g.L.dyn[d].hp = 0.0f;
      broke = f;
      for (int i = 0; i < MAX_MARKERS; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LANE && fabsf(d_wrap_pi(g.mk[i].yaw - spoke)) < 0.01f) marked = g.mk[i].len;
    }
    for (int i = 0; i < MAX_MARKERS; ++i) in_spoke += g.mk[i].alive && g.mk[i].kind == MK_LANE && in_mark(g.mk[i], g.pl[1].pos, PL_R);
    const Hits h = step_hits();
    dmg[0] += h.dmg[0];
    dmg[1] += h.dmg[1];
  }
  snprintf(buf, sizeof(buf), "il raggio con la cassa segnato %.1f m (la cassa a %.1f m, rotta 10 fotogrammi prima delle piume); l'eroe sul raggio di mezzo %.0f "
           "di danno, quello dietro la cassa %.0f (in un raggio segnato %d volte)", (double)marked, (double)dist2d(cr, b.pos), (double)dmg[0], (double)dmg[1],
           in_spoke);
  EXPECT(d >= 0 && broke >= 0 && marked > 0.0f && marked < dist2d(cr, b.pos) && dmg[0] > 0.0f && dmg[1] == 0.0f && in_spoke == 0, buf);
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

// The messenger from close by (a camera about 10 m from it, from its front and above), in g_shots/NAME.ppm: to look at it.
static void portrait(const char* name, float yaw_off = 0.6f) {
  if (!g_shots) return;
  FrameDesc fd{};
  g.msg_t = 0;
  view_build_frame(v, g, &fd, 640, 480, 0);
  const Boss& b = g.boss;
  const float y = b.fly_h > 0.0f ? BODY_Y + b.fly_h * FLY_K : 1.6f;
  const Vec3 c = v3(b.pos.x, y, b.pos.z), eye = c + dir_yaw(b.face + yaw_off) * 8.5f + v3(0, 3.5f, 0);
  camera_setup(&fd.cam, eye, c, 0.75f, 640.0f / 480.0f, 0.3f, 200.0f);
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

// Three heroes near the middle of the arena, invulnerable; the messenger landed at the spire nearest to hero 0.
static void scene(int st = 0) {
  arena(3, "014");
  const Vec3 m = arena_mid();
  put(0, m);
  put(1, m + v3(3.0f, 0.0f, 1.5f));
  put(2, m + v3(-3.5f, 0.0f, 2.0f));
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  g.boss.stage = st;
  perch_near(0);
  g.boss.check_t = 1000;
  for (int i = 0; i < 3; ++i) g.pl[i].yaw = yaw_of(g.boss.pos.x - g.pl[i].pos.x, g.boss.pos.z - g.pl[i].pos.z);
  for (int k = 0; k < 20; ++k) step();
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  shot("01_posato");
  portrait("p01_posato");
  portrait("p02_posato_di_lato", 1.7f);
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("02_schermo_console");
  view_set_hdmi(v, true);
  view_camera(v, g, CAM_CUT);
  // In the air round the fight; over its circle; down onto it.
  boss_force_act(g, MS_RISE);
  for (int k = 0; k < 120; ++k) step();
  shot("03_in_volo");
  portrait("p03_in_volo", 1.0f);
  boss_force_act(g, MS_LAND);
  step(20);
  shot("04_sopra_il_cerchio");
  step(LAND_T - LAND_DROP - 20 + 10);
  shot("05_scende_artigli_fuori");
  portrait("p04_scende", 0.9f);
  step(14);
  shot("06_si_posa");
  // The feathers: the wings spread, then the fan.
  scene();
  boss_force_act(g, MS_FEATHERS);
  step(FEATHER_WIND - 6);
  shot("07_piume_ali_aperte");
  portrait("p05_ali_aperte");
  step(14);
  shot("08_piume_lanciate");
  // The dive: gathered, then along its lane.
  scene();
  boss_force_act(g, MS_DIVE);
  step(DIVE_WIND - 10);
  shot("09_si_raccoglie");
  portrait("p06_si_raccoglie", 1.2f);
  step(20);
  shot("10_picchiata");
  portrait("p07_picchiata", 1.4f);
  // The cry, the sun, basking.
  scene(1);
  boss_force_act(g, MS_ACCEL);
  step(40);
  shot("11_accelera");
  portrait("p08_accelera");
  for (int k = 0; k < 900 && g.boss.act != MS_BASK; ++k) {
    keep_alive();
    step();
  }
  for (int k = 0; k < 300 && g.sun != SUN_FLARE; ++k) step();
  step(60);
  shot("12_al_sole");
  portrait("p09_al_sole");
  // The last phase: the trail of light, dazed.
  scene(2);
  g.boss.hp = g.boss.hp_max * 0.3f;
  g.boss_thirds = 2;
  boss_force_act(g, MS_DIVE);
  for (int k = 0; k < 200 && g.boss.act == MS_DIVE; ++k) step();
  step(6);
  shot("13_scia_di_luce");
  boss_force_act(g, MS_DAZED);
  step(40);
  shot("14_stordito");
  portrait("p10_stordito");
  // A feather close by.
  scene();
  boss_force_act(g, MS_FEATHERS);
  step(FEATHER_WIND + 8);
  if (g_shots) {
    for (int k = 0; k < MAX_SHOTS; ++k)
      if (g.sh[k].alive && g.sh[k].kind == SK_FEATHER) {
        FrameDesc fd{};
        g.msg_t = 0;
        view_build_frame(v, g, &fd, 640, 480, 0);
        const Vec3 c = g.sh[k].pos, eye = c + v3(2.0f, 1.6f, 2.4f);
        camera_setup(&fd.cam, eye, c, 0.75f, 640.0f / 480.0f, 0.2f, 100.0f);
        RenderStats st;
        write_ppm("p11_piuma", swr_render(&fd, &st));
        break;
      }
  }
  // Beaten.
  scene();
  g.boss.hp = 0.0f;
  step(10);
  shot("15_sconfitto");
  step(40);
  shot("16_sconfitto_cade");
  // (0.10, the common files) In the air north of a hero by the north wall, the other far south of them: its body in the
  // picture, on the TV and on the console's screen (case 25).
  arena(2, "01");
  Vec3 n0, s1;
  north_and_south(&n0, &s1);
  for (int t = 0; t < 2; ++t) {
    view_set_hdmi(v, t == 0);
    messenger_force_act(g, MS_FLY);
    view_camera(v, g, CAM_CUT);
    for (int k = 0; k < 150; ++k) {
      put(0, n0);
      put(1, s1);
      keep_alive();
      step();
      if (g.boss.fly_h < MESSENGER_FLY_H - 0.01f && g.boss.act != MS_FLY) messenger_force_act(g, MS_FLY);
    }
    shot(t == 0 ? "17_in_volo_eroe_a_nord_tv" : "18_in_volo_eroe_a_nord_console");
  }
  view_set_hdmi(v, true);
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
    printf("manca l'arena del messaggero\n");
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

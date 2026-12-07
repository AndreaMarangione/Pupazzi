// Tests of the monsters and mini-bosses of Venus (0.9, slice V1: see docs/pianeti/venere.md and docs/PIANO.md).
// Every monster of Venus comes out and acts on the maps of Venus, also while the lava rises, without leaving the
// grid or ending inside an obstacle, never still for good; every mini-boss arrives in the last zone and acts; the
// same fight twice. Then a scene for every move (the rules on a stretch of bare ground made in the zone: the maps
// may change): its mark on the ground comes before its blow, standing still in the marked spot hurts (once, as
// much as it should), leaving it avoids it.
//  - lava salamander: the sector of its breath marked first (its throat swells); under the lava nothing reaches
//    it, it comes out next to its target;
//  - acid spitter: from far away a drop of acid in an arc, its circle marked where it lands, then a pool of acid;
//  - sulfur gnat: it flies to its target and stings by touching; where it falls the little cloud of sulfur;
//  - volcano turtle: its volcano smokes, then three bubbles of lava, each with its circle, then pools of lava;
//  - fire salamander: the wide breath, its sector marked first; the dive under the ground to the circle marked
//    under a hero; three salamanders at half health;
//  - acid flower: three drops in a fan, each with its circle; four gnats at 2/3 and four at 1/3 of its health;
//  - mountain turtle: five bubbles; at 2/3 into its shell (nothing hurts it), then the roll along a marked lane;
//    two acid spitters at 2/3 and two at 1/3.
// A mini-boss on foot gets near enough to hit a hero standing on any cell of the last zones of the maps of Venus;
// how many triangles each monster costs. The game without a frontend (like test_rules) and a save in a temporary
// directory. V1 adds here the tests of the final monsters.
//   make build/native/test_venere_mostri && ./build/native/test_venere_mostri [--immagini DIR [--vicino]]
// --immagini: also pictures of every monster and mini-boss in action on the maps of Venus (PPM 640x480, software
//   renderer; the scenes of the moves are on their stretch of bare ground, which the pictures do not show: the map
//   is drawn as it was loaded). --vicino: with the camera of GRAFICA as near as it gets.
#include "game/sim/game_int.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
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

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds, the pictures)

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;        // --immagini
static bool g_close;               // --vicino
static char g_base[64] = "/tmp/pupazzi_test_venere_mostri_XXXXXX";
static char buf[900];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int venere_map(int k) {    // the k-th map of Venus (3: the arena of the lava dragon)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_VENERE && k-- == 0) return i;
  return -1;
}

// No monsters, shots, marks or waves to come: the test decides who is there.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// No lava rising now nor to come (the scenes of the moves).
static void calm(void) {
  lava_reset(g);
}

// Map `map` of Venus with n players, in the fight of the first zone, with nobody around and the lava down.
static bool start_venere(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, venere_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  calm();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_VENERE;
}

// The current zone cleared, task included, and on to the fight of the next one.
static bool enter_next(void) {
  const int z = g.zone + 1;
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
  monsters_clear(g);
  task_test_finish(g);
  for (int k = 0; k < 10 && g.phase != PH_CLEAR; ++k) step();
  if (g.phase != PH_CLEAR) return false;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[z].start[i];
  for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == z); ++k) step();
  calm();
  return g.phase == PH_FIGHT && g.zone == z;
}

// Player i standing still at p, on the ground, nothing pushing them.
static void put(int i, Vec3 p) {
  Player& pl = g.pl[i];
  pl.pos = v3(p.x, 0.0f, p.z);
  pl.vx = pl.vz = pl.kx = pl.kz = pl.vy = 0.0f;
  pl.grounded = true;
  pl.tramp_t = 0;
  pl.invuln = 0;
}

// The heroes never go down in these scenes: their health is put back (the hits are counted first).
static void top_up(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

// A stretch of bare ground in the current zone: its cells within hw columns and hh rows of the middle of the zone
// made ground (for the rules: the drawing stays the map as it was loaded), without rocks, bushes, crates, lava or
// things to pick up. Its middle.
static Vec3 arena(int hw, int hh) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const int mx = (zd.x0 + zd.x1) / 2, mz = (zd.z0 + zd.z1) / 2;
  for (int cz = mz - hh; cz <= mz + hh; ++cz)
    for (int cx = mx - hw; cx <= mx + hw; ++cx) {
      if (cx <= zd.x0 || cx >= zd.x1 || cz <= zd.z0 || cz >= zd.z1 || (g.L.zone[cz][cx] != g.zone && g.L.zone[cz][cx] >= 0)) continue;
      g.L.cell[cz][cx] = C_FLOOR;
      g.L.zone[cz][cx] = (int8_t)g.zone;
      g.L.dyn_at[cz][cx] = -1;
    }
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (abs(mi.cx - mx) <= hw && abs(mi.cz - mz) <= hh) g.item_on[it] = false;
  }
  return cell_center(&g.L, mx, mz);
}

// A monster of that kind at p, out of the ground and ready to act. Its index (-1: none).
static int spawn_at(int type, Vec3 p) {
  if (!monster_spawn(g, type, false, &p)) return -1;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.type != type || dist2d(m.pos, p) > 0.01f || m.rise == 0) continue;
    m.rise = 0;
    m.cd = 0;
    m.state_t = 0;
    return k;
  }
  return -1;
}

// The mini-boss of that kind at p, out of the ground, its moves ready. Its index (-1: none).
static int elite_at(int type, Vec3 p) {
  const int k = miniboss_spawn(g, type);
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.last_seen = m.way = m.pos;
  m.rise = 0;
  m.cd = 0;
  m.el_cd = 0;
  m.el_swarm = 1000000;
  m.state = 0;
  m.state_t = 0;
  mon::elite_part(g, m);
  return k;
}

static int count_summoned(int type) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].summoned && g.mo[k].type == type;
  return n;
}

// The newest mark of that kind on the ground (the one with the fewest frames).
static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}
static int count_marks(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == kind;
  return n;
}
static int count_pools(int pool) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == pool;
  return n;
}

// Game screen as the player would see it (640x480, software renderer), with --immagini (the big message of the
// start of the map, which would cover the scene, is put away). With --vicino the camera of GRAFICA as near as it gets.
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_set_gfx(v, g_close ? -2 : 0, 0, false);
  view_camera(v, g, CAM_CUT_PLAY);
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
  printf("  (immagine %s)\n", path);
}

// Hits taken by every hero in a frame: the damage of each (0: none) after one step; the health is then put back.
struct Hits { float dmg[MAX_PLAYERS]; };
static Hits step_hits(void) {
  Hits h;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  step();
  for (int i = 0; i < MAX_PLAYERS; ++i) h.dmg[i] = g.pl[i].active ? hp[i] - g.pl[i].hp : 0.0f;
  top_up();
  return h;
}

// Is the monster inside an obstacle (for its body: the flyers only bump into what is higher than FLY_H) or out of
// the grid?
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  if (m.under) return false;                           // (under the lava or the ground: it is not in the way of anything)
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// What happened in a run: monsters out of the grid or inside an obstacle, monsters gone (the heroes never shoot:
// fallen into a chasm), hits on the heroes, how far the monsters went in all, the most seen at once, frames of the
// crust being lava, the longest a monster stood still (in frames).
struct Run {
  int outside, inside, gone, hits, most, flood, still;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their health is put back
// every frame, the hits are counted). With `hold` they are put back where they were every frame.
static Run fight(int frames, bool hold = false) {
  Run r = { 0, 0, 0, 0, 0, 0, 0, 0.0f, 1469598103934665603ull };
  Vec3 last[MAX_MONSTERS], home[MAX_PLAYERS];
  bool was[MAX_MONSTERS];
  int still[MAX_MONSTERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) home[i] = g.pl[i].pos;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    last[k] = g.mo[k].pos;
    was[k] = g.mo[k].alive;
    still[k] = 0;
  }
  for (int f = 0; f < frames; ++f) {
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      hp[i] = g.pl[i].hp;
      if (hold && g.pl[i].active) put(i, home[i]);
    }
    step();
    int alive = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (was[k] && !m.alive) r.gone++;
      was[k] = m.alive;
      if (!m.alive) continue;
      alive++;
      int cx, cz;
      if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) r.outside++;
      else if (m.rise == 0 && misplaced(m)) r.inside++;
      const float d = dist2d(m.pos, last[k]);
      r.walked += d;
      float hero = 1e30f;                              // (next to a hero it is fighting, not standing still)
      for (int i = 0; i < MAX_PLAYERS; ++i)
        if (g.pl[i].active) hero = fminf(hero, dist2d(g.pl[i].pos, m.pos));
      still[k] = d < 1e-4f && m.state == 0 && m.el_act == EM_NONE && hero > 2.5f ? still[k] + 1 : 0;
      if (still[k] > r.still) r.still = still[k];
      last[k] = m.pos;
    }
    r.most = alive > r.most ? alive : r.most;
    r.flood += g.flood == FLOOD_HIGH ? 1 : 0;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      Player& p = g.pl[i];
      if (!p.active) continue;
      if (p.hp < hp[i]) r.hits++;
      p.hp = p.hp_max;
      p.alive = true;
    }
    r.hash = (r.hash ^ game_state_hash(g)) * 1099511628211ull;
  }
  return r;
}

TEST_CASE("1) ogni mostro di Venere esce e agisce per 20 secondi sulle tre mappe, anche mentre la lava sale, senza uscire dalla griglia, entrare "
          "negli ostacoli o restare fermo per sempre") {
  game_init(g);                 // (it reads the maps)
  EXPECT(venere_map(0) >= 0 && venere_map(3) >= 0 && maps_is_boss(venere_map(3)) && venere_map(4) < 0,
         "le mappe di Venere ci sono: tre e l'arena del drago di lava");
  for (int map = 0; map < 3; ++map)
    for (int rising = 0; rising < 2; ++rising)
      for (int type = 0; type < MO_NTYPES; ++type) {
        if (MONS[type].world != WORLD_VENERE) continue;
        const bool in = start_venere(map, 2, "01");
        if (rising) {
          g.msg_t = 0;
          lava_rise(g, 600);
        }
        int out = 0;
        for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
        const Run r = fight(1200, true);
        snprintf(buf, sizeof(buf), "%s, %s%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla "
                 "griglia %d, dentro un ostacolo %d, spariti %d, fermo al piu' %.1f s (%d fotogrammi di crosta di lava)", g.L.name, MONS[type].name,
                 rising ? " con la lava che sale" : "", out, r.hits, (double)r.walked, r.outside, r.inside, r.gone, (double)r.still / 60.0, r.flood);
        EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && r.gone == 0 && (r.hits > 0 || r.walked > 4.0f) &&
                   r.still < 600 && (rising ? r.flood >= 400 : true),
               buf);
      }
}

TEST_CASE("2) ogni mini-boss di Venere arriva nell'ultima zona della sua mappa e agisce per 20 secondi") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_venere(map, 2, "01");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    const int k = in && type >= 0 ? miniboss_spawn(g, type) : -1;
    if (k >= 0) g.mo[k].rise = 0;
    const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
    const Run r = fight(1200);
    snprintf(buf, sizeof(buf), "%s: %s nella zona 3 (%d), vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d, dentro un ostacolo %d",
             g.L.name, type >= 0 ? MONS[type].elite_name : "nessun mini-boss", in, (double)hp0, r.hits, (double)r.walked, r.outside, r.inside);
    EXPECT(in && k >= 0 && MONS[type].world == WORLD_VENERE && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
               (r.hits > 0 || r.walked > 4.0f),
           buf);
  }
  static const int WANT[3] = { MO_SALAMANDRA, MO_SPUTACIDO, MO_TARTARUGA };
  bool ok = true, hp = true;
  for (int map = 0; map < 3; ++map) {
    start_venere(map, 1, "0");
    ok &= g.L.miniboss == WANT[map];
    const float h = MONS[WANT[map]].hp * MONS[WANT[map]].elite_hp_k;
    hp &= h >= 700.0f && h <= 1700.0f;
  }
  EXPECT(ok && hp, "i mini-boss delle mappe: la salamandra di fuoco alle Cupole, il fiore d'acido nella Baltis Vallis, la tartaruga montagna sui Maxwell "
                   "Montes; con una vita tra 700 e 1700");
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri di Venere insieme, con la lava che sale, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    start_venere(0, 2, "01");
    g.flood_next = 300;
    for (int type = 0; type < MO_NTYPES; ++type)
      if (MONS[type].world == WORLD_VENERE) monster_spawn(g, type, false, 0);
    h[run] = fight(900).hash;
  }
  snprintf(buf, sizeof(buf), "15 s con un mostro per tipo e la lava che sale: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- the scenes of the moves -------------------------------------------------------------------------------

// Monster `type` (its mini-boss with `elite`) at `off` from hero 0 standing in the middle of a stretch of bare ground
// of map `map`: until the first mark of `kind` on the ground (at most `wait` frames), then `after` frames more. With
// `leave` the hero walks (stick lx, ly) for `walk` frames as soon as the mark appears; otherwise they stay there. The
// frame of the mark, its radius, its half span (a sector) and how far from the hero; the damage taken from the mark
// on, the frames from the mark to the first hit (-1: none), how many hits; before it, any damage.
struct Scene { int mark_at, first_hit, hits; float r, half, off, dmg, before; int k; };
static Scene scene(int map, int type, bool elite, Vec3 off, int kind, bool leave, float lx, float ly, int walk, int wait, int after) {
  Scene o = { -1, -1, 0, 0.0f, 0.0f, 99.0f, 0.0f, 0.0f, -1 };
  start_venere(map, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite ? elite_at(type, c + off) : spawn_at(type, c + off);
  o.k = k;
  if (k < 0) return o;
  for (int f = 0; f < wait + after; ++f) {
    if (o.mark_at < 0 || !leave) put(0, c);
    const Hits h = step_hits();
    const Marker* mk = newest(kind);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.half = mk->len;
      for (int i = 0; i < MAX_MARKERS; ++i)               // (of the marks born together, the nearest to the hero)
        if (g.mk[i].alive && g.mk[i].kind == kind && g.mk[i].t <= mk->t) o.off = fminf(o.off, dist2d(g.mk[i].pos, c));
      if (leave) {
        g_pads[0].lx = lx;
        g_pads[0].ly = ly;
      }
    }
    if (o.mark_at >= 0 && f == o.mark_at + walk) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f) {
      if (o.mark_at < 0) {
        o.before += h.dmg[0];
      } else {
        if (o.first_hit < 0) o.first_hit = f - o.mark_at;
        o.dmg += h.dmg[0];
        o.hits++;
      }
    }
    if (o.mark_at < 0 && f >= wait) break;
    if (o.mark_at >= 0 && f >= o.mark_at + after) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

// --- 4) lava salamander ------------------------------------------------------------------------------------

TEST_CASE("4) salamandra di lava: la gola si gonfia con il settore del soffio segnato; chi ci resta e' bruciato una volta, chi esce no; sotto la lava "
          "niente la tocca") {
  const Scene a = scene(0, MO_SALAMANDRA, false, v3(2.0f, 0.0f, 0.0f), MK_SWEEP, false, 0.0f, 0.0f, 0, 300, 60);
  const float dmg = MONS[MO_SALAMANDRA].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 2 m dall'eroe il settore (%.1f m, mezza ampiezza %.2f) dopo %d fotogrammi; il soffio arriva dopo %d fotogrammi: %.1f di danno "
           "(%.1f) in %d colpi; prima niente (%.1f)", (double)a.r, (double)a.half, a.mark_at, a.first_hit, (double)a.dmg, (double)dmg, a.hits, (double)a.before);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - venere::SALA_BREATH_R) < 0.01f && fabsf(a.half - venere::SALA_BREATH_HALF) < 0.01f &&
             a.first_hit >= venere::SALA_PUFF_T && a.first_hit <= venere::SALA_PUFF_T + 3 && a.hits == 1 && fabsf(a.dmg - dmg) < 0.01f && a.before == 0.0f,
         buf);
  const Scene b = scene(0, MO_SALAMANDRA, false, v3(2.0f, 0.0f, 0.0f), MK_SWEEP, true, 0.0f, 1.0f, 30, 300, 60);
  snprintf(buf, sizeof(buf), "visto il settore l'eroe esce di lato: niente (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);
  // Under the lava: a shot, an explosion, a burn do not reach it.
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  for (int dx = -8; dx <= -2; ++dx)
    for (int dz = -1; dz <= 1; ++dz) {
      int cx, cz;
      if (level_cell(&g.L, c.x + (float)dx, c.z + (float)dz, &cx, &cz)) g.L.cell[cz][cx] = C_LAVA;
    }
  g.L.hot_cells += 21;
  put(0, c + v3(6.0f, 0.0f, 3.0f));
  const int k = spawn_at(MO_SALAMANDRA, c + v3(-7.0f, 0.0f, 0.0f));
  bool dove = false, untouched = true;
  for (int f = 0; f < 120 && k >= 0; ++f) {
    put(0, c + v3(6.0f, 0.0f, 3.0f));
    step_hits();
    if (g.mo[k].under) {
      dove = true;
      const float hp0 = g.mo[k].hp;
      damage_monster(g, k, 50.0f, 0, v3(1, 0, 0), 2.0f, true);
      explode(g, g.mo[k].pos, 2.0f, 50.0f, 0, 3.0f, false);
      untouched &= g.mo[k].alive && g.mo[k].hp == hp0;
    }
  }
  snprintf(buf, sizeof(buf), "sulla lava con l'eroe lontano si tuffa (%d); sotto, colpi ed esplosioni non la toccano (%d)", dove, untouched);
  EXPECT(k >= 0 && dove && untouched, buf);
}

// --- 5) acid spitter ---------------------------------------------------------------------------------------

TEST_CASE("5) sputacido: da lontano la goccia ad arco con il suo cerchio dove cade; chi resta e' colpito e resta la pozza d'acido, chi esce no") {
  const Scene a = scene(1, MO_SPUTACIDO, false, v3(8.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 400, 100);
  const float dmg = MONS[MO_SPUTACIDO].dmg * diff_dmg(g);
  const int pools = count_pools(POOL_ACID);
  snprintf(buf, sizeof(buf), "a 8 m: il cerchio (%.1f m) a %.2f m dall'eroe dopo %d fotogrammi; la goccia arriva dopo %d fotogrammi: %.1f di danno (la goccia "
           "%.1f, poi la pozza), %d pozze d'acido", (double)a.r, (double)a.off, a.mark_at, a.first_hit, (double)a.dmg, (double)dmg, pools);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - 1.0f) < 0.01f && a.off < 0.05f && a.first_hit >= 50 && a.dmg >= dmg - 0.01f && pools == 1 && a.before == 0.0f, buf);
  const Scene b = scene(1, MO_SPUTACIDO, false, v3(8.0f, 0.0f, 0.0f), MK_LOB, true, 0.0f, 1.0f, 40, 400, 100);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe esce di lato: niente (%.1f di danno), la pozza c'e' lo stesso (%d)", (double)b.dmg, count_pools(POOL_ACID));
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f && count_pools(POOL_ACID) == 1, buf);
  // It keeps its distance: a hero 2 m away, after two seconds it is farther.
  start_venere(1, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = spawn_at(MO_SPUTACIDO, c + v3(2.0f, 0.0f, 0.0f));
  for (int f = 0; f < 120 && k >= 0; ++f) {
    put(0, c);
    step_hits();
  }
  snprintf(buf, sizeof(buf), "con l'eroe a 2 m si allontana: dopo due secondi e' a %.1f m", k >= 0 ? (double)dist2d(g.mo[k].pos, c) : -1.0);
  EXPECT(k >= 0 && dist2d(g.mo[k].pos, c) > 2.5f, buf);
}

// --- 6) sulfur gnat ----------------------------------------------------------------------------------------

TEST_CASE("6) moscerino di zolfo: vola dall'eroe e lo punge; dove cade la nuvoletta di zolfo") {
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = spawn_at(MO_MOSCERINO, c + v3(5.0f, 0.0f, 0.0f));
  float dmg = 0.0f;
  int hit_at = -1;
  for (int f = 0; f < 600 && k >= 0 && hit_at < 0; ++f) {
    put(0, c);
    const Hits h = step_hits();
    if (h.dmg[0] > 0.0f) {
      hit_at = f;
      dmg = h.dmg[0];
    }
  }
  const float want = MONS[MO_MOSCERINO].dmg * diff_dmg(g);
  Vec3 where = k >= 0 ? g.mo[k].pos : c;
  if (k >= 0) damage_monster(g, k, 1000.0f, 0, v3(1, 0, 0), 0.0f, true);
  const Marker* cloud = newest(MK_POOL);
  snprintf(buf, sizeof(buf), "a 5 m: punge dopo %d fotogrammi (%.1f di danno, %.1f); abbattuto lascia la nuvoletta (%d, a %.2f m, %d fotogrammi)", hit_at,
           (double)dmg, (double)want, cloud != 0, cloud ? (double)dist2d(cloud->pos, where) : -1.0, cloud ? cloud->life : 0);
  EXPECT(k >= 0 && hit_at >= 0 && fabsf(dmg - want) < 0.01f && cloud && cloud->pool == POOL_SULFUR && dist2d(cloud->pos, where) < 0.01f, buf);
}

// --- 7) volcano turtle -------------------------------------------------------------------------------------

TEST_CASE("7) tartaruga vulcano: il vulcano fuma, poi tre bolle di lava ognuna col suo cerchio; chi resta e' colpito e restano le pozze di lava, chi "
          "esce no") {
  const Scene a = scene(2, MO_TARTARUGA, false, v3(6.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 500, 120);
  const float dmg = MONS[MO_TARTARUGA].dmg * diff_dmg(g);
  const int circles = count_marks(MK_LOB), pools = count_pools(POOL_LAVA);
  snprintf(buf, sizeof(buf), "a 6 m: il primo cerchio dopo %d fotogrammi a %.2f m dall'eroe; colpito dopo %d fotogrammi (%.1f di danno, la bolla %.1f); %d "
           "pozze di lava", a.mark_at, (double)a.off, a.first_hit, (double)a.dmg, (double)dmg, pools);
  EXPECT(a.mark_at >= venere::TURTLE_SMOKE_T && a.off < 0.05f && a.first_hit >= 50 && a.dmg >= dmg - 0.01f && pools == 3 && a.before == 0.0f, buf);
  (void)circles;
  const Scene b = scene(2, MO_TARTARUGA, false, v3(6.0f, 0.0f, 0.0f), MK_LOB, true, 0.0f, 1.0f, 60, 500, 120);
  snprintf(buf, sizeof(buf), "visti i cerchi l'eroe esce di lato: niente (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);
}

// --- 8) fire salamander ------------------------------------------------------------------------------------

TEST_CASE("8) salamandra di fuoco: il soffio largo col settore segnato; il tuffo sotto terra fino al cerchio segnato sotto l'eroe; chi resta e' colpito, "
          "chi esce no; a meta' vita tre salamandre") {
  const Scene a = scene(0, MO_SALAMANDRA, true, v3(3.2f, 0.0f, 0.0f), MK_SWEEP, false, 0.0f, 0.0f, 0, 300, 80);
  const float dmg = a.k >= 0 ? g.mo[a.k].dmg : 0.0f;
  snprintf(buf, sizeof(buf), "a 3,2 m il soffio largo (%.1f m, mezza ampiezza %.2f) segnato; colpito dopo %d fotogrammi, %d volte, %.1f di danno (%.1f)",
           (double)a.r, (double)a.half, a.first_hit, a.hits, (double)a.dmg, (double)dmg);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - venere::FIRE_BREATH_R) < 0.01f && fabsf(a.half - venere::FIRE_BREATH_HALF) < 0.01f &&
             a.first_hit >= venere::FIRE_BREATH_WIND && a.hits == 1 && fabsf(a.dmg - dmg) < 0.01f,
         buf);
  const Scene b = scene(0, MO_SALAMANDRA, true, v3(3.2f, 0.0f, 0.0f), MK_SWEEP, true, -1.0f, 0.0f, 45, 300, 80);
  snprintf(buf, sizeof(buf), "visto il settore (largo: piu' di un quarto di giro) l'eroe si allontana: niente (%.1f)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);
  const Scene d = scene(0, MO_SALAMANDRA, true, v3(7.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 300, 90);
  snprintf(buf, sizeof(buf), "a 7 m si tuffa: il cerchio (%.1f m) sotto l'eroe (a %.2f m); esce dopo %d fotogrammi e colpisce (%.1f)", (double)d.r, (double)d.off,
           d.first_hit, (double)d.dmg);
  EXPECT(d.mark_at >= 0 && fabsf(d.r - venere::DIVE_R) < 0.01f && d.off < 0.05f && d.first_hit >= venere::DIVE_T - 2 && d.dmg > 0.0f, buf);
  const Scene e = scene(0, MO_SALAMANDRA, true, v3(7.0f, 0.0f, 0.0f), MK_LOB, true, 0.0f, 1.0f, 40, 300, 90);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe esce: niente (%.1f)", (double)e.dmg);
  EXPECT(e.mark_at >= 0 && e.dmg == 0.0f, buf);
  // At half health, once, three salamanders.
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_SALAMANDRA, c + v3(5.0f, 0.0f, 0.0f));
  if (k >= 0) g.mo[k].hp = g.mo[k].hp_max * 0.49f;
  put(0, c);
  step_hits();
  const int first = count_summoned(MO_SALAMANDRA);
  step_hits();
  snprintf(buf, sizeof(buf), "a meta' vita chiama %d salamandre (poi non altre: %d)", first, count_summoned(MO_SALAMANDRA));
  EXPECT(k >= 0 && first == 3 && count_summoned(MO_SALAMANDRA) == 3, buf);
}

// --- 9) acid flower ----------------------------------------------------------------------------------------

TEST_CASE("9) fiore d'acido: tre gocce a ventaglio, ognuna col suo cerchio; chi resta e' colpito, chi esce no; quattro moscerini a 2/3 e quattro a 1/3") {
  const Scene a = scene(1, MO_SPUTACIDO, true, v3(7.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 400, 100);
  const int circles = count_marks(MK_LOB) + count_pools(POOL_ACID);
  snprintf(buf, sizeof(buf), "a 7 m: il cerchio di mezzo sull'eroe (a %.2f m); %d tra cerchi e pozze; colpito dopo %d fotogrammi (%.1f)", (double)a.off, circles,
           a.first_hit, (double)a.dmg);
  EXPECT(a.mark_at >= 0 && a.off < 0.05f && a.first_hit >= 50 && a.dmg > 0.0f, buf);
  const Scene b = scene(1, MO_SPUTACIDO, true, v3(7.0f, 0.0f, 0.0f), MK_LOB, true, -1.0f, 0.0f, 40, 400, 100);
  snprintf(buf, sizeof(buf), "visti i cerchi l'eroe si allontana: niente (%.1f)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);
  start_venere(1, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_SPUTACIDO, c + v3(6.0f, 0.0f, 0.0f));
  put(0, c);
  int at[3] = { 0, 0, 0 };
  if (k >= 0) {
    step_hits();
    at[0] = count_summoned(MO_MOSCERINO);
    g.mo[k].hp = g.mo[k].hp_max * 0.6f;
    step_hits();
    at[1] = count_summoned(MO_MOSCERINO);
    g.mo[k].hp = g.mo[k].hp_max * 0.3f;
    step_hits();
    at[2] = count_summoned(MO_MOSCERINO);
  }
  snprintf(buf, sizeof(buf), "moscerini chiamati: %d con tutta la vita, %d sotto i 2/3, %d sotto 1/3", at[0], at[1], at[2]);
  EXPECT(k >= 0 && at[0] == 0 && at[1] == 4 && at[2] == 8, buf);
}

// --- 10) mountain turtle -----------------------------------------------------------------------------------

TEST_CASE("10) tartaruga montagna: cinque bolle; a 2/3 della vita nel guscio (niente la ferisce), poi rotola lungo la corsia segnata; due sputacido a "
          "2/3 e due a 1/3") {
  const Scene a = scene(2, MO_TARTARUGA, true, v3(8.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 400, 30);
  const int circles = count_marks(MK_LOB);
  snprintf(buf, sizeof(buf), "a 8 m l'eruzione: %d cerchi, il primo a %.2f m dall'eroe", circles, (double)a.off);
  EXPECT(a.mark_at >= venere::TURTLE_SMOKE_T && circles == 5 && a.off < 0.05f, buf);
  start_venere(2, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_TARTARUGA, c + v3(7.0f, 0.0f, 0.0f));
  put(0, c);
  bool shell = false, safe = true, lane = false, rolled = false;
  int spitters = 0;
  float dmg = 0.0f;
  if (k >= 0) {
    g.mo[k].hp = g.mo[k].hp_max * 0.6f;
    for (int f = 0; f < 400; ++f) {
      put(0, c);
      const Hits h = step_hits();
      Monster& m = g.mo[k];
      if (m.state == venere::TURTLE_SHELL) {
        shell = true;
        const float hp0 = m.hp;
        damage_monster(g, k, 30.0f, 0, v3(1, 0, 0), 0.0f, true);
        safe &= m.hp == hp0;
      }
      lane |= newest(MK_LANE) != 0;
      if (m.state == venere::TURTLE_ROLL && m.state_t == 0) rolled = true;
      dmg += h.dmg[0];
      if (rolled && m.el_act == EM_NONE) break;
    }
    spitters = count_summoned(MO_SPUTACIDO);
  }
  snprintf(buf, sizeof(buf), "sotto i 2/3 nel guscio (%d), dove niente la ferisce (%d); poi la corsia segnata (%d) e rotola (%d) sull'eroe (%.1f di danno); "
           "chiama %d sputacido", shell, safe, lane, rolled, (double)dmg, spitters);
  EXPECT(k >= 0 && shell && safe && lane && rolled && dmg > 0.0f && spitters == 2, buf);
}

// --- 11) mini-bosses reach every cell ----------------------------------------------------------------------

TEST_CASE("11) mini-boss a piedi: dovunque stia fermo un eroe nell'ultima zona delle mappe di Venere, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_venere(map, 1, "1");                  // (Mochi: the toughest)
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    if (!in || type < 0 || MONS[type].flying) {
      snprintf(buf, sizeof(buf), "%s: il mini-boss (%s) vola: arriva dappertutto", g.L.name, type >= 0 ? MONS[type].elite_name : "nessuno");
      EXPECT(in && type >= 0 && MONS[type].flying, buf);
      continue;
    }
    // Every cell one walks on at ground level (not on the lava, the acid or the crust), the hero standing in its middle:
    // the mini-boss comes from where it arrives (the spawn point farthest from the hero) and hits.
    int cells = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT | BODY_HOT)) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
        quiet();
        calm();
        put(0, p);
        const int k = miniboss_spawn(g, type);
        if (k < 0) {
          missed++;
          continue;
        }
        g.mo[k].rise = 0;
        int f = 0;
        bool hit = false;
        for (; f < 2400 && !hit; ++f) {
          put(0, p);
          const Hits h = step_hits();
          hit = h.dmg[0] > 0.0f;
        }
        cells++;
        frames += f;
        if (!hit) {
          if (!missed) { bx = cx; bz = cz; }
          missed++;
        }
        if (f > slowest) slowest = f;
      }
    snprintf(buf, sizeof(buf), "%s, %s: un eroe fermo in ognuna delle %d caselle dell'ultima zona: colpito ovunque tranne %d (la prima: colonna %d, "
             "riga %d), in media dopo %.1f s, al piu' %.1f s", g.L.name, MONS[type].elite_name, cells, missed, bx + 1, bz + 1,
             cells ? (double)frames / (double)cells / 60.0 : 0.0, (double)slowest / 60.0);
    EXPECT(cells > 100 && missed == 0, buf);
  }
}

// --- 12) triangles -----------------------------------------------------------------------------------------

// Triangles of the moving things of the frame (the map's fixed geometry is not counted).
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

TEST_CASE("12) quanti triangoli: ogni mostro di Venere tra 400 e 1000 in ogni posa, i mini-boss con corona e finiture al piu' 350 in piu'") {
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_VENERE) continue;
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(type)) continue;
      start_venere(0, 1, "0");
      const Vec3 c = arena(9, 6);
      put(0, c + v3(3.0f, 0.0f, 0.0f));
      const int k = elite ? elite_at(type, c) : spawn_at(type, c);
      for (int f = 0; f < 600 && k >= 0; ++f) {
        put(0, c + v3(3.0f, 0.0f, 0.0f));
        step_hits();
        if (f % 3) continue;
        const int with = frame_tris();
        g.mo[k].alive = false;
        const int without = frame_tris();
        g.mo[k].alive = true;
        most[elite] = with - without > most[elite] ? with - without : most[elite];
        if (!g.mo[k].under) least[elite] = with - without < least[elite] ? with - without : least[elite];
      }
    }
    const bool elite = monster_elite_ok(type);
    snprintf(buf, sizeof(buf), "%s: da %d a %d triangoli", MONS[type].name, least[0], most[0]);
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "; il suo mini-boss fino a %d", most[1]);
    EXPECT(least[0] >= 400 && most[0] <= 1000 && (!elite || most[1] <= most[0] + 350), buf);   // (the crown alone is about 180)
  }
}

// --- 13) pictures ------------------------------------------------------------------------------------------

// A free spot of the current zone (no obstacle, pit, lava or bush within r) as near as possible to the middle of the
// zone, for the pictures on the maps as they are.
static bool open_spot(float r, Vec3* out) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  float best = 1e30f;
  bool found = false;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      bool ok = level_fits(&g.L, g.zone, p.x, p.z, r);
      for (int dz = -(int)r; dz <= (int)r && ok; ++dz)
        for (int dx = -(int)r; dx <= (int)r && ok; ++dx) {
          const int t = level_type_at(&g.L, p.x + (float)dx, p.z + (float)dz);
          ok = t == C_FLOOR || t == C_PATH;
        }
      const float d = dist2d(p, mid);
      if (ok && d < best) {
        best = d;
        *out = p;
        found = true;
      }
    }
  return found;
}

TEST_CASE("13) (con --immagini) tutti i mostri di Venere insieme sulle tre mappe, anche con la lava che sale") {
  if (!g_shots) return;
  for (int map = 0; map < 3; ++map) {
    // The four, then the three mini-bosses, standing in a row in front of the heroes.
    start_venere(map, 2, "01");
    Vec3 c;
    if (!open_spot(3.0f, &c)) continue;
    char name[64];
    for (int pass = 0; pass < 2; ++pass) {
      quiet();
      put(0, c + v3(-1.2f, 0.0f, 2.8f));
      put(1, c + v3(1.2f, 0.0f, 2.8f));
      static const int KIND[4] = { MO_SALAMANDRA, MO_SPUTACIDO, MO_MOSCERINO, MO_TARTARUGA };
      for (int j = 0; j < 4; ++j) {
        if (pass == 1 && !monster_elite_ok(KIND[j])) continue;
        const Vec3 at = c + (pass == 0 ? v3(-3.0f + 2.0f * (float)j, 0.0f, -0.5f) : v3(-3.6f + 3.6f * (float)(j > 2 ? j - 1 : j), 0.0f, -1.2f));
        const int k = pass == 0 ? spawn_at(KIND[j], at) : elite_at(KIND[j], at);
        if (k < 0) continue;
        Monster& m = g.mo[k];
        m.cd = m.el_cd = 100000;
        m.el_swarm = 100000;
        m.yaw = yaw_of(c.x - at.x, c.z + 2.8f - at.z);
      }
      for (int f = 0; f < 20; ++f) {
        put(0, c + v3(-1.2f, 0.0f, 2.8f));
        put(1, c + v3(1.2f, 0.0f, 2.8f));
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive) {
            g.mo[k].vx = g.mo[k].vz = 0.0f;
            g.mo[k].cd = 100000;
          }
        step_hits();
      }
      snprintf(name, sizeof(name), "%s_venere%d", pass == 0 ? "famiglia" : "mini_boss", map + 1);
      shot(name);
    }
    // The mini-boss of the map in action, with the lava rising: half a minute, a picture every five seconds.
    bool in = true;
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.flood_next = 200;
    const int k = in ? miniboss_spawn(g, g.L.miniboss) : -1;
    if (k < 0) continue;
    g.mo[k].rise = 0;
    for (int f = 1; f <= 1800; ++f) {
      top_up();
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      if (g.mo[k].alive) g.mo[k].hp = fmaxf(g.mo[k].hp, g.mo[k].hp_max * 0.6f);
      if (f % 300 == 0) {
        snprintf(name, sizeof(name), "minibossvenere%d_%02d", map + 1, f / 300);
        shot(name);
      }
    }
  }
}

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    if (!strcmp(argv[i], "--vicino")) g_close = true;
  }
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  save_open(g_base);
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  // (doctest must not see the options of the program)
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini")) { ++i; continue; }
    if (!strcmp(argv[i], "--vicino")) continue;
    dargv[dargc++] = argv[i];
  }
  const int failed = run_tests(dargc, dargv);
  if (g_shots) swr_shutdown();
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

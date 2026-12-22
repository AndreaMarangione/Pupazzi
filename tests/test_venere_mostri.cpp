// Tests of the monsters and mini-bosses of Venus (0.9, slice V1: see docs/pianeti/venere.md and docs/PIANO.md).
// Every monster of Venus comes out and acts on the maps of Venus, also while the lava rises, without leaving the
// grid, ending inside an obstacle or getting stuck, the salamander under the lava only over the lava; every mini-boss
// arrives in the last zone and acts; the same fight twice. Then a scene for every move (the rules on a stretch of bare
// ground made in the zone: the maps may change): its mark on the ground comes before its blow, standing still in the
// marked spot hurts (once, as much as it should), leaving it avoids it, and so does jumping where one can.
//  - lava salamander: the sector of its breath marked first (its throat swells); a flame does not pass a wall; on the
//    lava, with its target far, it dives and swims under it (nothing reaches it), faster, only over the lava, and
//    comes out next to its target, a moment still before its breath; off the lava it never stays still for good;
//  - acid spitter: from 6-9 m a drop of acid in an arc onto the circle where the hero is, then a pool of acid (5 s);
//    it keeps its distance; never more than seven fresh pools of acid, however many spitters; behind a wall the drop
//    falls from the sky onto its circle; no drop at a hero thrown up;
//  - sulfur gnats: they fly over the lava and the low walls to their target, round it, and dart in to sting it one at
//    a time; where one falls the little cloud of sulfur, which burns only once it has puffed up; ten struck down
//    together make a few clouds that never overlap, and a hero in the middle walks out unburnt;
//  - volcano turtle: its volcano smokes, then three bubbles of lava one after another, each onto the circle where a
//    hero is when it flies (two heroes in turn), then pools of lava; who keeps moving is never hit;
//  - fire salamander: the wide breath, its sector marked first; the dive under the hero who has hurt it most, the
//    circle marked 1 s; who stays is hit and thrown up, who leaves or jumps is not; from the lava too; never across a
//    chasm; three salamanders at half health;
//  - acid flower: three drops in a fan; every third attack the rain, seven drops marked one by one, the first on the
//    hero; who stays is hit, who keeps moving is not; four gnats at 2/3 and four at 1/3;
//  - mountain turtle: five bubbles one after another; at 2/3 into its shell (nothing hurts it), then the roll along a
//    marked lane; who stays in it is hit, who leaves it is not; an acid spitter at 2/3 and one at 1/3.
// No push (a blow, a roll, the body of a mini-boss) carries a hero onto the lava or into a pool, while off it they push
// as before; the fire salamander's dive never throws a hero onto the lava, the acid, the crust or a pool, from any cell
// near the lakes of Le Cupole. A mini-boss on foot gets near enough to hit a hero standing on any cell of the last zones
// of the maps of Venus;
// how many triangles each monster costs; the automatic players get out of a pool against a wall, of pools between a wall
// and a river of lava (along the bank, not across the lava) and of the lava by the shore; they beat the mini-bosses and
// finish the three maps with 1,
// 2 and 4 players, never all down together (and how long they take, next to Mars's). The game without a frontend
// (like test_rules) and a save in a temporary directory.
//   make build/native/test_venere_mostri && ./build/native/test_venere_mostri [--immagini DIR [--vicino]] [--durate]
// --immagini: also pictures of every monster and mini-boss and of their moves (PPM 640x480, software renderer; the
//   scenes of the moves are on their stretch of bare ground, which the pictures do not show: the map is drawn as it
//   was loaded). --vicino: with the camera of GRAFICA as near as it gets.
// --durate: no tests, the maps of Mars and of Venus played by 1, 2 and 4 automatic players, with how long their
//   mini-boss lasted from its arrival to its defeat (heroes with EROI1=..., EROI2=...: their numbers, e.g. EROI1=3;
//   TRACCIA_DANNI=1: every hit they take, with who is around; TRACCIA_ZONE=1: when each zone, its task and its
//   mini-boss start and end; TRACCIA_MB=1: the mini-boss every half second, its health and its move, how far each hero
//   is, their shots in the air, the pools near them, whether they see it; PIENE=0: without the lava that rises;
//   SOLO_VENERE=1: only the maps of Venus; MAPPA=n: only map n, as numbered in what it prints).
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
static View& v = *view_create();   // its view (the pictures)

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;        // --immagini
static bool g_close;               // --vicino
static char g_base[64] = "/tmp/pupazzi_test_venere_mostri_XXXXXX";
static char buf[900];
static int g_snd[NSOUNDS];         // sounds announced by the game (counted by the events below)

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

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
static void calm(void) { lava_reset(g); }

// Map `map` of Venus with n players, in the fight of the first zone, with nobody around and the lava down.
static bool start_venere(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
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

// Cells of the current zone from (x0, z0) to (x1, z1) (world coordinates: the cells that contain them) made of that
// type: lava (C_LAVA), a wall (C_WALL), a chasm (C_PIT), a low wall (C_LOW).
static void cells(float x0, float z0, float x1, float z1, int type) {
  int cx0, cz0, cx1, cz1;
  level_cell(&g.L, x0, z0, &cx0, &cz0);
  level_cell(&g.L, x1, z1, &cx1, &cz1);
  for (int cz = cz0; cz <= cz1; ++cz)
    for (int cx = cx0; cx <= cx1; ++cx) {
      if (cell_hot(type) && !cell_hot(g.L.cell[cz][cx])) g.L.hot_cells++;
      g.L.cell[cz][cx] = (uint8_t)type;
      g.L.zone[cz][cx] = (int8_t)g.zone;
      g.L.dyn_at[cz][cx] = -1;
    }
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
// Marks of that kind born in the last step.
static int born_marks(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == kind && g.mk[i].t <= 1;
  return n;
}
static int count_pools(int pool, bool fresh = false) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    n += m.alive && m.kind == MK_POOL && m.pool == pool && (!fresh || m.life - m.t > 20);
  }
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

// Hero i jumps (R2 held for 18 frames, from the next step).
static int g_jump[MAX_PLAYERS];
static void jump(int i) { g_jump[i] = 18; }
static Hits step_jump(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    g_pads[i].btn = g_jump[i] > 0 ? (uint16_t)(1u << PAD_R2) : 0;
    if (g_jump[i] > 0) g_jump[i]--;
  }
  return step_hits();
}

// Is the monster inside an obstacle (for its body: the flyers only bump into what is higher than FLY_H) or out of
// the grid? (Under the lava or the ground it is in nobody's way.)
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  if (m.under) return false;
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// What happened in a run: monsters out of the grid or inside an obstacle, monsters gone (the heroes never shoot:
// fallen into a chasm), hits on the heroes, how far the monsters went in all, the most seen at once, frames of the
// crust being lava; the longest time a monster stayed stuck (in the same place, doing the same thing, with no hero
// near it) and which one; frames of a salamander under the lava off the lava (it must never be).
struct Run {
  int outside, inside, gone, hits, most, flood, stuck, stuck_type, dry_swim;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their health is put back
// every frame, the hits are counted; they are put back where they were every frame).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0, 0, 0, 0, -1, 0, 0.0f, 1469598103934665603ull };
  Vec3 last[MAX_MONSTERS], home[MAX_PLAYERS], anchor[MAX_MONSTERS];
  bool was[MAX_MONSTERS];
  int still[MAX_MONSTERS], what[MAX_MONSTERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) home[i] = g.pl[i].pos;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    last[k] = anchor[k] = g.mo[k].pos;
    was[k] = g.mo[k].alive;
    still[k] = 0;
    what[k] = -1;
  }
  for (int f = 0; f < frames; ++f) {
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      hp[i] = g.pl[i].hp;
      if (g.pl[i].active) put(i, home[i]);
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
      if (m.type == MO_SALAMANDRA && !m.elite && m.under && !mon::lava_under(g, m.pos)) r.dry_swim++;
      r.walked += dist2d(m.pos, last[k]);
      last[k] = m.pos;
      // Stuck: it has not moved half a metre, nor changed what it does, and no hero is near it.
      bool near = false;
      for (int i = 0; i < MAX_PLAYERS; ++i) near |= g.pl[i].active && dist2d(g.pl[i].pos, m.pos) < 1.8f + monster_r(m);
      const int now = m.state * 64 + m.el_act * 2 + m.under;
      if (near || now != what[k] || dist2d(m.pos, anchor[k]) > 0.5f) {
        anchor[k] = m.pos;
        what[k] = now;
        still[k] = 0;
      } else if (++still[k] > r.stuck) {
        r.stuck = still[k];
        r.stuck_type = m.type;
      }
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
          "negli ostacoli ne' restare bloccato; la salamandra sotto la lava solo sopra la lava") {
  game_init(g);                 // (it reads the maps)
  EXPECT(venere_map(0) >= 0 && venere_map(3) >= 0 && maps_is_boss(venere_map(3)) && venere_map(4) < 0,
         "le mappe di Venere ci sono: tre e l'arena del drago di lava");
  int swims = 0;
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
        const int dived = g_snd[SND_SALA_DIVE];
        const Run r = fight(1200);
        if (type == MO_SALAMANDRA) swims += g_snd[SND_SALA_DIVE] - dived;
        snprintf(buf, sizeof(buf), "%s, %s%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla "
                 "griglia %d, dentro un ostacolo %d, spariti %d, fermi al piu' %.1f s (%s), sotto la lava fuori dalla lava %d (%d fotogrammi di crosta "
                 "di lava)", g.L.name, MONS[type].name, rising ? " con la lava che sale" : "", out, r.hits, (double)r.walked, r.outside, r.inside,
                 r.gone, (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno", r.dry_swim, r.flood);
        EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && r.gone == 0 && (r.hits > 0 || r.walked > 4.0f) &&
                   r.stuck < 4 * 60 && r.dry_swim == 0 && (rising ? r.flood >= 400 : r.flood == 0),
               buf);
      }
  snprintf(buf, sizeof(buf), "sulle tre mappe le salamandre si sono tuffate nella lava o ne sono uscite %d volte", swims);
  EXPECT(swims > 0, buf);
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
    snprintf(buf, sizeof(buf), "%s: %s nella zona 3 (%d), vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d, dentro un ostacolo %d, "
             "fermo al piu' %.1f s (%s)", g.L.name, type >= 0 ? MONS[type].elite_name : "nessun mini-boss", in, (double)hp0, r.hits, (double)r.walked, r.outside,
             r.inside, (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno");
    EXPECT(in && k >= 0 && MONS[type].world == WORLD_VENERE && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
               (r.hits > 0 || r.walked > 4.0f) && r.stuck < 8 * 60,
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
      if (MONS[type].world == WORLD_VENERE) {
        monster_spawn(g, type, false, 0);
        monster_spawn(g, type, false, 0);
      }
    h[run] = fight(900).hash;
  }
  snprintf(buf, sizeof(buf), "15 s con due mostri per tipo e la lava che sale: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- the scenes of the moves -------------------------------------------------------------------------------

// Monster `type` (its mini-boss with `elite`) at `off` from hero 0 standing in the middle of a stretch of bare ground
// of map `map`: until the first mark of `kind` on the ground (at most `wait` frames), then `after` frames more. With
// `leave` the hero walks (stick lx, ly) for `walk` frames as soon as the mark appears; otherwise they stay there. The
// frame of the mark, its radius, its half span (a sector) and how far from the hero; the damage taken from the mark
// on, the frames from the mark to the first hit (-1: none), how many hits; before it, any damage.
struct Scene { int mark_at, first_hit, hits; float r, half, off, dmg, before; int k; };
static Scene scene(int map, int type, bool elite, Vec3 off, int kind, bool leave, float lx, float ly, int walk, int wait, int after,
                   const char* pic = 0) {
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
    if (pic && o.mark_at >= 0 && f == o.mark_at + 12) shot(pic);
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

// A salamander on a lake of lava (a strip from 8 to 2 m west of the middle of an arena, three cells wide) with hero 0
// on the ground 1.5 m past its east shore: whether it dived, the most frames it was under, the fastest it went under,
// whether it was ever under off the lava, whether a shot or an explosion ever reached it under, how far from the hero
// it came out and whether it waited a moment before its breath (the frames from out to its sector).
struct Swum { bool dove, dry, untouched; int under_max, out_to_mark; float fastest, out_off; };
static Swum swim_scene(void) {
  Swum o = { false, false, true, 0, -1, 0.0f, 99.0f };
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  cells(c.x - 8.0f, c.z - 1.0f, c.x - 2.0f, c.z + 1.0f, C_LAVA);
  const Vec3 hero = c + v3(-0.5f, 0.0f, 0.0f);
  put(0, hero);
  const int k = spawn_at(MO_SALAMANDRA, c + v3(-7.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  int under = 0, out_at = -1;
  for (int f = 0; f < 600; ++f) {
    put(0, hero);
    const Vec3 was = m.pos;
    step_hits();
    if (m.under) {
      o.dove = true;
      under++;
      o.under_max = under > o.under_max ? under : o.under_max;
      o.fastest = fmaxf(o.fastest, dist2d(m.pos, was) * 60.0f);
      o.dry |= !mon::lava_under(g, m.pos);
      if (under == 20) {
        shot("salamandra_nuota");
        const float hp0 = m.hp;
        damage_monster(g, k, 50.0f, 0, v3(1, 0, 0), 2.0f, true);
        explode(g, m.pos, 2.0f, 50.0f, 0, 3.0f, false);
        o.untouched &= m.alive && m.hp == hp0;
      }
    } else if (under > 0 && out_at < 0) {
      out_at = f;
      o.out_off = dist2d(m.pos, hero);
      shot("salamandra_esce");
    }
    if (out_at >= 0 && o.out_to_mark < 0 && newest(MK_SWEEP)) o.out_to_mark = f - out_at;
    if (o.out_to_mark >= 0) break;
  }
  return o;
}

TEST_CASE("4) salamandra di lava: la gola si gonfia con il settore del soffio segnato; chi ci resta e' bruciato una volta, chi esce no, dietro un muro "
          "nemmeno; nella lava nuota sotto (niente la tocca), piu' veloce, solo sopra la lava, ed esce accanto all'eroe") {
  const Scene a = scene(0, MO_SALAMANDRA, false, v3(2.0f, 0.0f, 0.0f), MK_SWEEP, false, 0.0f, 0.0f, 0, 300, 60, "salamandra_gola");
  const float dmg = MONS[MO_SALAMANDRA].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 2 m dall'eroe il settore (%.1f m, mezza ampiezza %.2f) dopo %d fotogrammi; il soffio arriva dopo %d fotogrammi: %.1f di danno "
           "(%.1f) in %d colpi; prima niente (%.1f)", (double)a.r, (double)a.half, a.mark_at, a.first_hit, (double)a.dmg, (double)dmg, a.hits, (double)a.before);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - venere::SALA_BREATH_R) < 0.01f && fabsf(a.half - venere::SALA_BREATH_HALF) < 0.01f &&
             a.first_hit >= venere::SALA_PUFF_T && a.first_hit <= venere::SALA_PUFF_T + 3 && a.hits == 1 && fabsf(a.dmg - dmg) < 0.01f && a.before == 0.0f,
         buf);
  const Scene b = scene(0, MO_SALAMANDRA, false, v3(2.0f, 0.0f, 0.0f), MK_SWEEP, true, 0.0f, 1.0f, 30, 300, 60);
  snprintf(buf, sizeof(buf), "visto il settore l'eroe esce di lato: niente (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);

  // A hero 2.2 m from it, in its sector; once the sector is marked a wall rises between them: the flame stops at it.
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = spawn_at(MO_SALAMANDRA, c);
  float took = 0.0f;
  bool marked = false, flamed = false;
  for (int f = 0; f < 200 && k >= 0; ++f) {
    put(0, c + v3(2.2f, 0.0f, 0.0f));
    if (!marked && newest(MK_SWEEP)) {
      marked = true;
      cells(c.x + 1.2f, c.z - 1.0f, c.x + 1.2f, c.z + 1.0f, C_WALL);
    }
    const float hit = step_hits().dmg[0];
    if (g.mo[k].state == venere::SALA_BREATH) {
      flamed = true;
      took += hit;
    }
    if (flamed && g.mo[k].state != venere::SALA_BREATH) break;
  }
  snprintf(buf, sizeof(buf), "il settore segnato verso l'eroe (%d), poi un muro tra i due: la fiamma (%d) non passa (%.1f di danno)", marked, flamed, (double)took);
  EXPECT(marked && flamed && took == 0.0f, buf);

  const Swum s = swim_scene();
  const float speed = MONS[MO_SALAMANDRA].speed;
  snprintf(buf, sizeof(buf), "sulla lava con l'eroe a 6,5 m si tuffa (%d) e nuota sotto per %.1f s, fino a %.1f m/s (a piedi %.1f), sempre sopra la lava (%d); "
           "sotto, colpi ed esplosioni non la toccano (%d); esce a %.1f m dall'eroe e aspetta %d fotogrammi prima del soffio", s.dove, (double)s.under_max / 60.0,
           (double)s.fastest, (double)speed, !s.dry, s.untouched, (double)s.out_off, s.out_to_mark);
  EXPECT(s.dove && !s.dry && s.untouched && s.fastest > speed * 1.2f && s.out_off < 3.5f && s.out_to_mark >= 20, buf);
}

// --- 5) acid spitter ---------------------------------------------------------------------------------------

TEST_CASE("5) sputacido: da lontano la goccia ad arco con il suo cerchio dove sta l'eroe; chi resta e' colpito e resta la pozza d'acido, chi esce no; "
          "tiene la distanza; mai piu' di sette pozze fresche; dietro un muro la goccia cade dal cielo sul suo cerchio") {
  const Scene a = scene(1, MO_SPUTACIDO, false, v3(8.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 400, 100, "sputacido_goccia");
  const float dmg = MONS[MO_SPUTACIDO].dmg * diff_dmg(g);
  const Marker* pool = newest(MK_POOL);
  snprintf(buf, sizeof(buf), "a 8 m: il cerchio (%.1f m) a %.2f m dall'eroe dopo %d fotogrammi; la goccia arriva dopo %d fotogrammi: %.1f di danno (la goccia "
           "%.1f, poi la pozza), %d pozze d'acido di %.1f s", (double)a.r, (double)a.off, a.mark_at, a.first_hit, (double)a.dmg, (double)dmg,
           count_pools(POOL_ACID), pool ? (double)pool->life / 60.0 : 0.0);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - 1.0f) < 0.01f && a.off < 0.05f && a.first_hit >= 55 && a.dmg >= dmg - 0.01f && count_pools(POOL_ACID) == 1 &&
             pool && pool->pool == POOL_ACID && pool->life == ACID_POOL_T && a.before == 0.0f,
         buf);
  const Scene b = scene(1, MO_SPUTACIDO, false, v3(8.0f, 0.0f, 0.0f), MK_LOB, true, 0.0f, 1.0f, 40, 400, 100);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe esce di lato: niente (%.1f di danno), la pozza c'e' lo stesso (%d)", (double)b.dmg, count_pools(POOL_ACID));
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f && count_pools(POOL_ACID) == 1, buf);

  // It keeps its distance: a hero 2 m away, after two seconds it is farther.
  start_venere(1, 1, "0");
  Vec3 c = arena(9, 7);
  int k = spawn_at(MO_SPUTACIDO, c + v3(2.0f, 0.0f, 0.0f));
  for (int f = 0; f < 120 && k >= 0; ++f) {
    put(0, c);
    step_hits();
  }
  snprintf(buf, sizeof(buf), "con l'eroe a 2 m si allontana: dopo due secondi e' a %.1f m", k >= 0 ? (double)dist2d(g.mo[k].pos, c) : -1.0);
  EXPECT(k >= 0 && dist2d(g.mo[k].pos, c) > 3.0f, buf);

  // While it aims, a wall rises right in front of the hero, between them (where the arc comes down): the drop falls from
  // the sky onto its circle, and lands in it.
  start_venere(1, 1, "0");
  c = arena(9, 7);
  put(0, c);
  k = spawn_at(MO_SPUTACIDO, c + v3(6.0f, 0.0f, 0.0f));
  if (k >= 0) g.mo[k].speed = 0.0f;                     // (it stays where it is)
  Vec3 circle = v3(99, 0, 99), landed = v3(-99, 0, -99);
  float from_y = 0.0f, hit = 0.0f;
  bool wall = false;
  for (int f = 0; f < 400 && k >= 0; ++f) {
    put(0, c);
    if (!wall && g.mo[k].state == venere::ACID_AIM) {
      wall = true;
      cells(c.x + 1.0f, c.z - 3.0f, c.x + 1.0f, c.z + 3.0f, C_WALL);
    }
    hit += step_hits().dmg[0];
    const Marker* mk = newest(MK_LOB);
    if (mk && circle.x > 90.0f) {
      circle = mk->pos;
      for (int i = 0; i < MAX_SHOTS; ++i)
        if (g.sh[i].alive && g.sh[i].kind == SK_ACID) from_y = g.sh[i].pos.y;
    }
    const Marker* p = newest(MK_POOL);
    if (p && landed.x < -90.0f) {
      landed = p->pos;
      break;
    }
  }
  snprintf(buf, sizeof(buf), "un muro davanti all'eroe mentre lo sputacido mira (%d): la goccia parte da %.1f m d'altezza e cade a %.2f m dal suo cerchio "
           "(sull'eroe: %.2f m), %.1f di danno", wall, (double)from_y, (double)dist2d(circle, landed), (double)dist2d(circle, c), (double)hit);
  EXPECT(wall && from_y > 8.0f && dist2d(circle, landed) < 0.1f && dist2d(circle, c) < 0.05f && hit > 0.0f, buf);

  // Eight spitters round four heroes who move to another spot every two seconds, 20 s: never more than seven fresh pools.
  start_venere(1, 4, "0123");
  c = arena(9, 7);
  static const float SPOT[6][2] = { { -5, -4 }, { 5, 4 }, { -5, 4 }, { 5, -4 }, { 0, -5 }, { 0, 5 } };
  for (int s = 0; s < 8; ++s) spawn_at(MO_SPUTACIDO, c + dir_yaw(D_TWO_PI * (float)s / 8.0f) * 8.0f);
  int most = 0, drops = 0;
  for (int f = 0; f < 1200; ++f) {
    for (int i = 0; i < 4; ++i) {
      const int s = (i + f / 120) % 6;
      put(i, c + v3(SPOT[s][0], 0.0f, SPOT[s][1]));
    }
    step_hits();
    const int fresh = count_pools(POOL_ACID, true);
    most = fresh > most ? fresh : most;
    drops += born_marks(MK_LOB);
    if (f == 900) shot("sputacido_pozze");
  }
  snprintf(buf, sizeof(buf), "otto sputacido e quattro eroi che si spostano, 20 s: %d gocce, al piu' %d pozze d'acido fresche insieme", drops, most);
  EXPECT(drops >= 20 && most <= 7 && most >= 5, buf);

  // A hero thrown up: no drop is aimed at them while they are in the air or just down.
  start_venere(1, 1, "0");
  c = arena(9, 7);
  put(0, c);
  k = spawn_at(MO_SPUTACIDO, c + v3(8.0f, 0.0f, 0.0f));
  int aimed = 0;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    if (f % 60 == 0) {
      put(0, c);
      player_launch(g, 0, 1.4f, 0.0f, 0.0f);
    }
    const bool up = g.pl[0].tramp_t != 0;
    step_hits();
    if (up && born_marks(MK_LOB)) aimed++;
  }
  snprintf(buf, sizeof(buf), "un eroe lanciato in aria ogni secondo per 10 s: gocce mirate a lui in aria o appena atterrato %d", aimed);
  EXPECT(k >= 0 && aimed == 0, buf);
}

// --- 6) sulfur gnats ---------------------------------------------------------------------------------------

TEST_CASE("6) moscerini di zolfo: volano dall'eroe (sopra la lava e i muretti), gli girano attorno e lo pungono uno alla volta; dove cade la nuvoletta "
          "di zolfo, che brucia solo quando si e' gonfiata; dieci abbattuti insieme fanno poche nuvolette, mai sovrapposte, e chi sta in mezzo esce "
          "senza bruciarsi") {
  // One gnat 6 m away, beyond a strip of lava and a low wall.
  start_venere(0, 1, "0");
  Vec3 c = arena(9, 7);
  cells(c.x + 2.0f, c.z - 3.0f, c.x + 3.0f, c.z + 3.0f, C_LAVA);
  cells(c.x + 4.0f, c.z - 3.0f, c.x + 4.0f, c.z + 3.0f, C_LOW);
  put(0, c);
  int k = spawn_at(MO_MOSCERINO, c + v3(6.0f, 0.0f, 0.0f));
  float dmg = 0.0f;
  int hit_at = -1, second = -1;
  bool over = false;
  float swept = 0.0f, a_last = 0.0f;
  for (int f = 0; f < 900 && k >= 0; ++f) {
    put(0, c);
    const Hits h = step_hits();
    const Monster& m = g.mo[k];
    over |= level_type_at(&g.L, m.pos.x, m.pos.z) == C_LAVA;
    const float a = yaw_of(m.pos.x - c.x, m.pos.z - c.z);
    if (hit_at >= 0 && second < 0) swept += fabsf(d_wrap_pi(a - a_last));
    a_last = a;
    if (h.dmg[0] > 0.0f && hit_at < 0) {
      hit_at = f;
      dmg = h.dmg[0];
      shot("moscerino_puntura");
    } else if (h.dmg[0] > 0.0f && second < 0) {
      second = f;
    }
    if (second >= 0) break;
  }
  const float want = MONS[MO_MOSCERINO].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 6 m, oltre la lava (sorvolata: %d) e un muretto: punge dopo %d fotogrammi (%.1f di danno, %.1f); poi gli gira attorno per %.1f "
           "radianti e punge di nuovo dopo %.1f s", over, hit_at, (double)dmg, (double)want, (double)swept, (double)(second - hit_at) / 60.0);
  EXPECT(k >= 0 && over && hit_at >= 0 && fabsf(dmg - want) < 0.01f && second > hit_at + 60 && swept > 1.0f, buf);

  // Where it falls, the little cloud of sulfur: who steps out of it at once is not burnt, who stays is.
  for (int stay = 0; stay < 2; ++stay) {
    start_venere(0, 1, "0");
    c = arena(9, 7);
    put(0, c);
    k = spawn_at(MO_MOSCERINO, c + v3(0.4f, 0.0f, 0.0f));
    if (k >= 0) g.mo[k].cd = 1000;
    step();
    if (k >= 0) damage_monster(g, k, 1000.0f, 0, v3(1, 0, 0), 0.0f, true);
    const Marker* cloud = newest(MK_POOL);
    const Vec3 at = cloud ? cloud->pos : c;
    const int life = cloud ? cloud->life : 0;
    const float r = cloud ? cloud->r : 0.0f;
    float burnt = 0.0f;
    for (int f = 0; f < 90; ++f) {
      if (stay) put(0, c);
      else g_pads[0].lx = -1.0f;
      burnt += step_hits().dmg[0];
      if (f == 30 && stay) shot("moscerino_nuvoletta");
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: la nuvoletta di zolfo (%d, di %.1f m per %.1f s, a %.2f m da dove e' caduto); %.1f di danno", stay ? "chi resta nella nuvoletta"
             : "chi ne esce subito", cloud != 0, (double)r, (double)life / 60.0, (double)dist2d(at, c + v3(0.4f, 0.0f, 0.0f)), (double)burnt);
    EXPECT(cloud && cloud->pool == POOL_SULFUR && fabsf(r - 0.9f) < 0.01f && life == 72 && (stay ? burnt > 0.0f : burnt == 0.0f), buf);
  }

  // Ten gnats round a hero struck down together by a bomb: a few clouds, none overlapping; the hero walks out of the one
  // they are in (straight away from its middle, or any way if in none) without being burnt.
  start_venere(0, 1, "1");
  c = arena(9, 7);
  put(0, c);
  for (int n = 0; n < 10; ++n) {
    const int q = spawn_at(MO_MOSCERINO, c + dir_yaw(D_TWO_PI * (float)n / 10.0f) * (0.6f + 0.45f * (float)(n % 4)));
    if (q >= 0) g.mo[q].cd = 1000;
  }
  step();
  explode(g, c, 3.0f, 500.0f, 0, 2.0f, false);
  int clouds = 0;
  float apart = 99.0f;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& a = g.mk[i];
    if (!a.alive || a.kind != MK_POOL || a.pool != POOL_SULFUR) continue;
    clouds++;
    for (int j = i + 1; j < MAX_MARKERS; ++j)
      if (g.mk[j].alive && g.mk[j].kind == MK_POOL && g.mk[j].pool == POOL_SULFUR) apart = fminf(apart, dist2d(a.pos, g.mk[j].pos));
  }
  shot("moscerini_nuvolette");
  // The way out a player would take: of 16, the one that leaves every cloud soonest.
  float best = 1e30f, ox = 1.0f, oz = 0.0f;
  for (int d = 0; d < 16; ++d) {
    const Vec3 u = dir_yaw(D_TWO_PI * (float)d / 16.0f);
    float s = 0.0f;
    for (; s < 4.0f; s += 0.05f) {
      bool in = false;
      for (int i = 0; i < MAX_MARKERS && !in; ++i)
        in = g.mk[i].alive && g.mk[i].kind == MK_POOL && dist2d(g.mk[i].pos, c + u * s) <= g.mk[i].r + 0.05f;
      if (!in) break;
    }
    if (s < best) {
      best = s;
      ox = u.x;
      oz = u.z;
    }
  }
  float burnt = 0.0f;
  for (int f = 0; f < 80; ++f) {
    g_pads[0].lx = ox;
    g_pads[0].ly = oz;
    if (f > 25) memset(g_pads, 0, sizeof(g_pads));
    burnt += step_hits().dmg[0];
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "dieci moscerini attorno all'eroe abbattuti da una bomba: %d nuvolette, a non meno di %.2f m l'una dall'altra; l'eroe ne esce "
           "(in %.2f m) senza bruciarsi (%.1f di danno)", clouds, (double)apart, (double)best, (double)burnt);
  EXPECT(clouds >= 2 && clouds <= 4 && apart >= 1.8f && best < 1.2f && burnt == 0.0f, buf);

  // Six gnats round a hero standing still for 15 s: they sting one at a time.
  start_venere(0, 1, "1");
  c = arena(9, 7);
  put(0, c);
  for (int n = 0; n < 6; ++n) spawn_at(MO_MOSCERINO, c + dir_yaw(D_TWO_PI * (float)n / 6.0f) * 5.0f);
  int stings = 0, together = 0, gap = 1 << 30, last = -1;
  for (int f = 0; f < 900; ++f) {
    put(0, c);
    const Hits h = step_hits();
    int darting = 0;
    for (int q = 0; q < MAX_MONSTERS; ++q) darting += g.mo[q].alive && g.mo[q].type == MO_MOSCERINO && g.mo[q].state == venere::GNAT_DART;
    together = darting > together ? darting : together;
    if (h.dmg[0] > 0.0f) {
      stings++;
      if (last >= 0) gap = f - last < gap ? f - last : gap;
      last = f;
    }
    if (f == 400) shot("moscerini_sciame");
  }
  snprintf(buf, sizeof(buf), "sei moscerini attorno a un eroe fermo per 15 s: %d punture, al piu' %d che scattano insieme, almeno %d fotogrammi tra due punture",
           stings, together, gap);
  EXPECT(stings >= 8 && together == 1 && gap >= 10, buf);
}

// --- 7) volcano turtle -------------------------------------------------------------------------------------

// A turtle 6 m from hero 0 (with hero 1 too: `two`), until the end of its eruption: the frame the volcano smokes, the
// circles (when each was born, where, on whom), the damage to each hero. how 0: they stay; 1: hero 0 walks away when
// the first circle appears and keeps walking for 1.5 s (round the turtle).
struct Erupted { int smoke_at, circles, first_at, last_at, on[2], pools; float dmg[2], worst_off; };
static Erupted turtle_scene(bool two, int how, bool elite = false) {
  Erupted o = { -1, 0, -1, -1, { 0, 0 }, 0, { 0.0f, 0.0f }, 0.0f };
  start_venere(2, two ? 2 : 1, two ? "01" : "0");
  const Vec3 c = arena(9, 7), h1 = c + v3(0.0f, 0.0f, 4.0f);
  put(0, c);
  if (two) put(1, h1);
  const int k = elite ? elite_at(MO_TARTARUGA, c + v3(7.0f, 0.0f, 0.0f)) : spawn_at(MO_TARTARUGA, c + v3(6.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  const Monster& m = g.mo[k];
  bool erupted = false;
  for (int f = 0; f < 600; ++f) {
    if (o.first_at < 0 || how == 0) put(0, c);
    if (two) put(1, h1);
    if (how == 1 && o.first_at >= 0) {
      const float a = (float)(f - o.first_at) * 0.02f;    // round the turtle, away from where it was
      g_pads[0].lx = -d_cos(a);
      g_pads[0].ly = d_sin(a);
      if (f > o.first_at + 90) memset(g_pads, 0, sizeof(g_pads));
    }
    const Hits h = step_hits();
    if (o.smoke_at < 0 && m.state == venere::TURTLE_SMOKE) o.smoke_at = f;
    for (int i = 0; i < MAX_MARKERS; ++i) {
      const Marker& mk = g.mk[i];
      if (!mk.alive || mk.kind != MK_LOB || mk.t > 1) continue;
      o.circles++;
      if (o.first_at < 0) {
        o.first_at = f;
        if (how == 0) shot(elite ? "tartaruga_montagna_eruzione" : "tartaruga_eruzione");
      }
      o.last_at = f;
      int who = 0;
      float best = 1e30f;
      for (int j = 0; j < (two ? 2 : 1); ++j)
        if (dist2d(g.pl[j].pos, mk.pos) < best) {
          best = dist2d(g.pl[j].pos, mk.pos);
          who = j;
        }
      o.on[who]++;
      o.worst_off = fmaxf(o.worst_off, best);
    }
    for (int j = 0; j < 2; ++j) o.dmg[j] += h.dmg[j];
    if (m.state == venere::TURTLE_ERUPT) erupted = true;
    if (erupted && m.state != venere::TURTLE_ERUPT && m.state != venere::TURTLE_SMOKE) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < 50; ++i) {                          // (the last bubbles land)
    if (how == 0) put(0, c);
    if (two) put(1, h1);
    const Hits h = step_hits();
    for (int j = 0; j < 2; ++j) o.dmg[j] += h.dmg[j];
  }
  o.pools = count_pools(POOL_LAVA);
  return o;
}

TEST_CASE("7) tartaruga vulcano: il vulcano fuma, poi tre bolle di lava una dopo l'altra, ognuna sul cerchio dove sta un eroe quando parte; chi resta "
          "e' colpito, chi continua a muoversi no; restano le pozze di lava; con due eroi le bolle vanno a turno") {
  const Erupted a = turtle_scene(false, 0);
  const float bubble = MONS[MO_TARTARUGA].dmg * diff_dmg(g) * 0.6f;
  snprintf(buf, sizeof(buf), "a 6 m: il vulcano fuma, %d fotogrammi dopo il primo cerchio; %d cerchi in %d fotogrammi, al piu' a %.2f m dall'eroe; l'eroe fermo "
           "prende %.1f (una bolla %.1f, poi la pozza); %d pozze di lava", a.first_at - a.smoke_at, a.circles, a.last_at - a.first_at, (double)a.worst_off,
           (double)a.dmg[0], (double)bubble, a.pools);
  EXPECT(a.smoke_at >= 0 && a.first_at - a.smoke_at >= venere::TURTLE_SMOKE_T && a.circles == 3 && a.last_at - a.first_at >= 2 * venere::ERUPT_GAP - 1 &&
             a.worst_off < 0.05f && a.dmg[0] >= bubble * 3.0f - 0.01f && a.pools >= 1,
         buf);
  const Erupted b = turtle_scene(false, 1);
  snprintf(buf, sizeof(buf), "l'eroe che continua a muoversi dal primo cerchio: %d cerchi, %.1f di danno", b.circles, (double)b.dmg[0]);
  EXPECT(b.circles == 3 && b.dmg[0] == 0.0f, buf);
  const Erupted t = turtle_scene(true, 0);
  snprintf(buf, sizeof(buf), "con due eroi fermi entro 10 m: %d cerchi sul primo e %d sul secondo, ognuno sull'eroe (al piu' a %.2f m)", t.on[0], t.on[1],
           (double)t.worst_off);
  EXPECT(t.circles == 3 && t.on[0] >= 1 && t.on[1] >= 1 && t.worst_off < 0.05f, buf);

  // Touching it hurts.
  start_venere(2, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = spawn_at(MO_TARTARUGA, c + v3(0.85f, 0.0f, 0.0f));
  if (k >= 0) g.mo[k].cd = 0;
  float touch = 0.0f;
  for (int f = 0; f < 10 && k >= 0; ++f) {
    put(0, c);
    touch += step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "chi la tocca prende %.1f", (double)touch);
  EXPECT(touch >= MONS[MO_TARTARUGA].dmg * diff_dmg(g) - 0.01f, buf);
}

// --- 8) fire salamander ------------------------------------------------------------------------------------

// The fire salamander 5.5 m from hero 0, with hero 1 3.5 m from it on the other side (nearer: its target) who has hurt
// it little while hero 0 hurt it a lot: the circle of its dive under hero 0. how 0: hero 0 stays; 1: walks out when
// the circle appears; 2: jumps as it comes up. With `lava` it stands on a lake of lava. The frame of the circle, its
// radius, how far from hero 0, the frames to the hit, the damage, whether hero 0 was thrown up.
struct Dived { int mark_at, hit_after; float r, off, dmg; bool tossed, from_lava; };
static Dived dive_scene(int how, bool lava) {
  Dived o = { -1, -1, 0.0f, 99.0f, 0.0f, false, false };
  start_venere(0, 2, "01");
  const Vec3 c = arena(9, 7), h1 = c + v3(9.0f, 0.0f, 0.0f);
  if (lava) cells(c.x + 4.0f, c.z - 2.0f, c.x + 7.0f, c.z + 2.0f, C_LAVA);
  put(0, c);
  put(1, h1);
  const int k = elite_at(MO_SALAMANDRA, c + v3(5.5f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  o.from_lava = mon::lava_under(g, m.pos);
  m.el_cd = 30;
  step();
  damage_monster(g, k, 10.0f, 1, v3(1, 0, 0), 1.0f, true);   // hero 1 a little, hero 0 a lot
  step();
  damage_monster(g, k, 60.0f, 0, v3(1, 0, 0), 1.0f, true);
  bool jumped = false;
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 300; ++f) {
    if (o.mark_at < 0 || how == 0 || (how == 2 && !jumped)) put(0, c);
    put(1, h1);
    if (how == 2 && !jumped && m.el_act == venere::EM_DIVE_UNDER && m.el_t == venere::DIVE_T - 8) {
      jump(0);
      jumped = true;
    }
    const Hits h = how == 2 ? step_jump() : step_hits();
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk && m.el_act == venere::EM_DIVE_UNDER) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, c);
      if (how == 1) g_pads[0].lx = -1.0f;
      if (how == 0) shot(lava ? "salamandra_di_fuoco_tuffo_lava" : "salamandra_di_fuoco_tuffo");
    }
    if (how == 1 && o.mark_at >= 0 && f == o.mark_at + 30) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.tossed = g.pl[0].tramp_t != 0;
    }
    if (o.mark_at >= 0) o.dmg += h.dmg[0];
    if (o.mark_at >= 0 && m.el_act == EM_NONE) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("8) salamandra di fuoco: il soffio largo col settore segnato; il tuffo sotto l'eroe che le ha fatto piu' male, il cerchio segnato un secondo; "
          "chi resta e' colpito e lanciato in aria, chi esce o salta no; anche dalla lava; mai oltre una voragine; a meta' vita tre salamandre") {
  const Scene a = scene(0, MO_SALAMANDRA, true, v3(3.2f, 0.0f, 0.0f), MK_SWEEP, false, 0.0f, 0.0f, 0, 300, 80, "salamandra_di_fuoco_soffio");
  const float dmg = a.k >= 0 ? g.mo[a.k].dmg : 0.0f;
  snprintf(buf, sizeof(buf), "a 3,2 m il soffio largo (%.1f m, mezza ampiezza %.2f) segnato; colpito dopo %d fotogrammi, %d volte, %.1f di danno (%.1f)",
           (double)a.r, (double)a.half, a.first_hit, a.hits, (double)a.dmg, (double)dmg);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - venere::FIRE_BREATH_R) < 0.01f && fabsf(a.half - venere::FIRE_BREATH_HALF) < 0.01f &&
             a.first_hit >= venere::FIRE_BREATH_WIND && a.hits == 1 && fabsf(a.dmg - dmg) < 0.01f,
         buf);
  const Scene b = scene(0, MO_SALAMANDRA, true, v3(3.2f, 0.0f, 0.0f), MK_SWEEP, true, -1.0f, 0.0f, 45, 300, 80);
  snprintf(buf, sizeof(buf), "visto il settore (largo: piu' di un quarto di giro) l'eroe si allontana: niente (%.1f)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);

  const Dived d = dive_scene(0, false);
  snprintf(buf, sizeof(buf), "l'eroe 0 le ha fatto piu' male dell'eroe 1, piu' vicino: il tuffo, il cerchio (%.1f m) sotto l'eroe 0 (a %.2f m); esce dopo %d "
           "fotogrammi e lo colpisce (%.1f) lanciandolo in aria (%d)", (double)d.r, (double)d.off, d.hit_after, (double)d.dmg, d.tossed);
  EXPECT(d.mark_at >= 0 && fabsf(d.r - venere::DIVE_R) < 0.01f && d.off < 0.05f && d.hit_after >= venere::DIVE_T - 2 && d.dmg > 0.0f && d.tossed, buf);
  const Dived e = dive_scene(1, false), j = dive_scene(2, false);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe esce: niente (%.1f); saltando quando esce: niente (%.1f)", (double)e.dmg, (double)j.dmg);
  EXPECT(e.mark_at >= 0 && e.dmg == 0.0f && j.mark_at >= 0 && j.dmg == 0.0f, buf);
  const Dived l = dive_scene(0, true);
  snprintf(buf, sizeof(buf), "dalla lava (%d): il cerchio sotto l'eroe (a %.2f m), esce e colpisce (%.1f)", l.from_lava, (double)l.off, (double)l.dmg);
  EXPECT(l.from_lava && l.mark_at >= 0 && l.off < 0.05f && l.dmg > 0.0f, buf);

  // A chasm across the arena between them: it does not dive across it.
  start_venere(0, 1, "0");
  Vec3 c = arena(9, 7);
  cells(c.x + 3.0f, g.L.zones[g.zone].wz0 + 0.5f, c.x + 3.0f, g.L.zones[g.zone].wz1 - 0.5f, C_PIT);
  put(0, c);
  int k = elite_at(MO_SALAMANDRA, c + v3(7.0f, 0.0f, 0.0f));
  bool across = false;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    put(0, c);
    step_hits();
    across |= g.mo[k].el_act == venere::EM_DIVE_UNDER;
  }
  snprintf(buf, sizeof(buf), "una voragine tra lei e l'eroe: non si tuffa per passarla (%d)", across);
  EXPECT(k >= 0 && !across, buf);

  // At half health, once, three salamanders.
  start_venere(0, 1, "0");
  c = arena(9, 7);
  k = elite_at(MO_SALAMANDRA, c + v3(5.0f, 0.0f, 0.0f));
  if (k >= 0) g.mo[k].hp = g.mo[k].hp_max * 0.49f;
  put(0, c);
  step_hits();
  const int first = count_summoned(MO_SALAMANDRA);
  step_hits();
  snprintf(buf, sizeof(buf), "a meta' vita chiama %d salamandre (poi non altre: %d)", first, count_summoned(MO_SALAMANDRA));
  EXPECT(k >= 0 && first == 3 && count_summoned(MO_SALAMANDRA) == 3, buf);
}

// --- 9) acid flower ----------------------------------------------------------------------------------------

// The acid flower 8 m from hero 0, after two fans (the third attack is its rain): the drops of the rain, when each
// circle was born (one by one), how far the first from the hero; how 0: hero 0 stays; 1: hero 0 runs away (west) from
// the first circle on, for two seconds. The damage to the hero in the rain.
struct Rained { int circles, born_apart, first_at; float first_off, near_off, dmg; };
static Rained rain_scene(int how) {
  Rained o = { 0, 1 << 30, -1, 99.0f, 99.0f, 0.0f };
  start_venere(1, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite_at(MO_SPUTACIDO, c + v3(8.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.el_swarm = 3;                                        // (its rain is its next attack)
  int last = -1;
  for (int f = 0; f < 400; ++f) {
    if (o.first_at < 0 || how == 0) put(0, c);
    g_pads[0].lx = how == 1 && o.first_at >= 0 && f < o.first_at + 120 ? -1.0f : 0.0f;
    const Hits h = step_hits();
    for (int i = 0; i < MAX_MARKERS; ++i) {
      const Marker& mk = g.mk[i];
      if (!mk.alive || mk.kind != MK_LOB || mk.t > 1 || m.el_act != venere::EM_ACID_RAIN) continue;
      if (o.circles == 0) {
        o.first_at = f;
        o.first_off = dist2d(mk.pos, g.pl[0].pos);
        if (how == 0) shot("fiore_pioggia");
      } else {
        o.near_off = fminf(o.near_off, dist2d(mk.pos, g.pl[0].pos));
      }
      if (last >= 0) o.born_apart = f - last < o.born_apart ? f - last : o.born_apart;
      last = f;
      o.circles++;
    }
    if (o.first_at >= 0) o.dmg += h.dmg[0];
    if (o.first_at >= 0 && m.el_act == EM_NONE) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < 60; ++i) o.dmg += step_hits().dmg[0];   // (the last drops land)
  return o;
}

TEST_CASE("9) fiore d'acido: tre gocce a ventaglio, ognuna col suo cerchio; chi resta e' colpito, chi esce no; ogni tre attacchi la pioggia acida, sette "
          "gocce segnate una alla volta; quattro moscerini a 2/3 e quattro a 1/3") {
  const Scene a = scene(1, MO_SPUTACIDO, true, v3(8.0f, 0.0f, 0.0f), MK_LOB, false, 0.0f, 0.0f, 0, 400, 100, "fiore_ventaglio");
  const int circles = count_marks(MK_LOB) + count_pools(POOL_ACID);
  snprintf(buf, sizeof(buf), "a 8 m: il cerchio di mezzo sull'eroe (a %.2f m); %d tra cerchi e pozze; colpito dopo %d fotogrammi (%.1f)", (double)a.off, circles,
           a.first_hit, (double)a.dmg);
  EXPECT(a.mark_at >= 0 && a.off < 0.05f && circles == 3 && a.first_hit >= 55 && a.dmg > 0.0f, buf);
  const Scene b = scene(1, MO_SPUTACIDO, true, v3(8.0f, 0.0f, 0.0f), MK_LOB, true, -1.0f, 0.0f, 40, 400, 100);
  snprintf(buf, sizeof(buf), "visti i cerchi l'eroe si allontana: niente (%.1f)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);

  const Rained r = rain_scene(0);
  snprintf(buf, sizeof(buf), "la pioggia: %d gocce, ognuna col suo cerchio nato a parte (almeno %d fotogrammi tra due), la prima sull'eroe fermo (a %.2f m), le "
           "altre attorno (la piu' vicina a %.2f m); l'eroe fermo prende %.1f", r.circles, r.born_apart, (double)r.first_off, (double)r.near_off, (double)r.dmg);
  EXPECT(r.circles == 7 && r.born_apart >= 6 && r.first_off < 0.05f && r.near_off > 1.5f && r.dmg > 0.0f, buf);
  const Rained q = rain_scene(1);
  snprintf(buf, sizeof(buf), "l'eroe che corre dal primo cerchio: %d gocce, %.1f di danno", q.circles, (double)q.dmg);
  EXPECT(q.circles == 7 && q.dmg == 0.0f, buf);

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

// The mountain turtle 7 m from hero 0 at 60% of its health: into its shell, then the lane of its roll. how 0: hero
// 0 stays; 1: walks out of the lane when it appears. Whether it was in its shell, whether a hit reached it there,
// whether the lane was marked, whether it rolled, the damage, the acid spitters it called.
struct Rolled { bool shell, safe, lane, rolled; int spitters; float dmg; };
static Rolled roll_scene(int how) {
  Rolled o = { false, true, false, false, 0, 0.0f };
  start_venere(2, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_TARTARUGA, c + v3(7.0f, 0.0f, 0.0f));
  put(0, c);
  if (k < 0) return o;
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  int walked = 0;
  for (int f = 0; f < 500; ++f) {
    if (!o.lane || how == 0) put(0, c);
    const Hits h = step_hits();
    Monster& m = g.mo[k];
    if (m.state == venere::TURTLE_SHELL) {
      o.shell = true;
      const float hp0 = m.hp;
      damage_monster(g, k, 30.0f, 0, v3(1, 0, 0), 0.0f, true);
      o.safe &= m.hp == hp0;
    }
    if (!o.lane && newest(MK_LANE)) {
      o.lane = true;
      if (how == 1) g_pads[0].ly = 1.0f;
      if (how == 0) shot("tartaruga_montagna_corsia");
    }
    if (how == 1 && o.lane && ++walked > 30) memset(g_pads, 0, sizeof(g_pads));
    if (m.state == venere::TURTLE_ROLL && m.state_t == 0) o.rolled = true;
    o.dmg += h.dmg[0];
    if (o.rolled && m.el_act == EM_NONE) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  o.spitters = count_summoned(MO_SPUTACIDO);
  return o;
}

TEST_CASE("10) tartaruga montagna: cinque bolle una dopo l'altra; a 2/3 della vita nel guscio (niente la ferisce), poi rotola lungo la corsia segnata: chi "
          "ci resta e' travolto, chi esce no; uno sputacido a 2/3 e uno a 1/3") {
  const Erupted a = turtle_scene(false, 0, true);
  snprintf(buf, sizeof(buf), "a 7 m l'eruzione: %d cerchi in %d fotogrammi, ognuno sull'eroe (al piu' a %.2f m); l'eroe fermo prende %.1f", a.circles,
           a.last_at - a.first_at, (double)a.worst_off, (double)a.dmg[0]);
  EXPECT(a.first_at - a.smoke_at >= venere::TURTLE_SMOKE_T && a.circles == 5 && a.last_at - a.first_at >= 4 * venere::ERUPT_GAP - 1 && a.worst_off < 0.05f &&
             a.dmg[0] > 0.0f,
         buf);
  const Erupted b = turtle_scene(false, 1, true);
  snprintf(buf, sizeof(buf), "l'eroe che continua a muoversi dal primo cerchio: %d cerchi, %.1f di danno", b.circles, (double)b.dmg[0]);
  EXPECT(b.circles == 5 && b.dmg[0] == 0.0f, buf);

  const Rolled r = roll_scene(0);
  snprintf(buf, sizeof(buf), "sotto i 2/3 nel guscio (%d), dove niente la ferisce (%d); poi la corsia segnata (%d) e rotola (%d) sull'eroe (%.1f di danno); "
           "chiama %d sputacido", r.shell, r.safe, r.lane, r.rolled, (double)r.dmg, r.spitters);
  EXPECT(r.shell && r.safe && r.lane && r.rolled && r.dmg > 0.0f && r.spitters == 1, buf);
  const Rolled s = roll_scene(1);
  snprintf(buf, sizeof(buf), "vista la corsia l'eroe ne esce: niente (%.1f)", (double)s.dmg);
  EXPECT(s.lane && s.rolled && s.dmg == 0.0f, buf);

  start_venere(2, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c + v3(-8.0f, 0.0f, 0.0f));
  const int k = elite_at(MO_TARTARUGA, c + v3(6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.7f, 0.6f, 0.3f };
  for (int s2 = 0; s2 < 3 && k >= 0; ++s2) {
    g.mo[k].hp = g.mo[k].hp_max * HP[s2];
    g.mo[k].el_act = EM_NONE;
    step();
    n[s2] = count_summoned(MO_SPUTACIDO);
  }
  snprintf(buf, sizeof(buf), "sputacido chiamati: a 70%% della vita %d, a 60%% %d, a 30%% %d", n[0], n[1], n[2]);
  EXPECT(k >= 0 && n[0] == 0 && n[1] == 1 && n[2] == 2, buf);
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
    int cells_n = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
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
        cells_n++;
        frames += f;
        if (!hit) {
          if (!missed) { bx = cx; bz = cz; }
          missed++;
        }
        if (f > slowest) slowest = f;
      }
    snprintf(buf, sizeof(buf), "%s, %s: un eroe fermo in ognuna delle %d caselle dell'ultima zona: colpito ovunque tranne %d (la prima: colonna %d, "
             "riga %d), in media dopo %.1f s, al piu' %.1f s", g.L.name, MONS[type].elite_name, cells_n, missed, bx + 1, bz + 1,
             cells_n ? (double)frames / (double)cells_n / 60.0 : 0.0, (double)slowest / 60.0);
    EXPECT(cells_n > 100 && missed == 0, buf);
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
      for (int f = 0; f < 900 && k >= 0; ++f) {
        put(0, c + v3(f < 450 ? 3.0f : 7.0f, 0.0f, 0.0f));   // (near and far: every move)
        if (elite && f == 600) g.mo[k].hp = g.mo[k].hp_max * 0.6f;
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
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "; il suo mini-boss da %d a %d", least[1], most[1]);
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

// A close picture of what is at `at` (with --immagini): the camera `dist` metres away, `pitch` radians above the
// horizon, from the south turned by `turn` radians; without the HUD (the play camera chooses what is drawn: keep the
// heroes near).
static void closeup(const char* name, Vec3 at, float dist, float pitch = 0.85f, float turn = 0.0f) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_set_gfx(v, 0, 0, false);
  view_camera(v, g, CAM_CUT_PLAY);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  const Vec3 target = at + v3(0.0f, 0.45f, 0.0f);
  const Vec3 eye = target + v3(d_sin(turn) * d_cos(pitch) * dist, d_sin(pitch) * dist, d_cos(turn) * d_cos(pitch) * dist);
  camera_setup(&fd.cam, eye, target, 0.6f, 4.0f / 3.0f, 0.3f, 80.0f);
  fd.hud = 0;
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

// The cell of that type (C_LAVA, C_ACID) of the current zone, of the map as it was loaded (the drawing), nearest to p.
static bool cell_near(int type, Vec3 p, Vec3* out) {
  const ZoneDef& zd = g.L.zones[g.zone];
  float best = 1e30f;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      if (g.L.cell[cz][cx] != type || g.L.zone[cz][cx] != g.zone) continue;
      const Vec3 q = cell_center(&g.L, cx, cz);
      if (dist2d(q, p) < best) {
        best = dist2d(q, p);
        *out = q;
      }
    }
  return best < 1e29f;
}

// A monster of that kind (its mini-boss with elite) standing at p looking towards yaw, still (nothing it does
// changes its pose: the picture is taken without a step), for the sheets of the poses.
static Monster* pose_at(int type, bool elite, Vec3 p, float yaw) {
  const int k = elite ? elite_at(type, p) : spawn_at(type, p);
  if (k < 0) return 0;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.yaw = yaw;
  m.cd = m.el_cd = 100000;
  m.vx = m.vz = 0.0f;
  m.target = -1;
  if (MONS[type].flying) m.fly = elite ? 1.45f : 1.1f;
  return &m;
}

// The sheets of the poses (with --immagini): every monster of Venus and its mini-boss, near, in what it does; then the
// drops of acid and the bubbles of lava in the air, the pools and the clouds of sulfur, over the lava and over the
// acid of the map, from the camera of the game (they must read on the small screen).
static void pose_sheets(void) {
  start_venere(0, 2, "01");
  Vec3 c;
  if (!open_spot(3.0f, &c)) return;
  const float face = 0.0f;                               // (towards the camera)
  // Salamanders: running (two steps), the throat swelling, the flame; the fire salamander running, swelling, under
  // the ground in its dive.
  quiet();
  put(0, c + v3(-1.0f, 0.0f, 3.5f));
  put(1, c + v3(1.0f, 0.0f, 3.5f));
  g.tick = 1000;
  Monster* m;
  if ((m = pose_at(MO_SALAMANDRA, false, c + v3(-1.7f, 0.0f, -1.0f), face + 0.6f))) m->phase = 0.4f;
  if ((m = pose_at(MO_SALAMANDRA, false, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->state = venere::SALA_PUFF;
    m->windup = venere::SALA_PUFF_T;
    m->state_t = 8;
  }
  if ((m = pose_at(MO_SALAMANDRA, false, c + v3(1.7f, 0.0f, -1.0f), face - 0.5f))) {
    m->state = venere::SALA_BREATH;
    m->windup = venere::SALA_FLAME_T;
    m->state_t = 9;
  }
  closeup("posa_salamandre", c + v3(0.0f, 0.0f, -1.0f), 5.5f);
  closeup("posa_salamandre_alta", c + v3(0.0f, 0.0f, -1.0f), 5.5f, 1.25f);
  quiet();
  if ((m = pose_at(MO_SALAMANDRA, true, c + v3(-2.6f, 0.0f, -1.0f), face + 0.5f))) m->phase = 0.4f;
  if ((m = pose_at(MO_SALAMANDRA, true, c + v3(0.6f, 0.0f, -1.0f), face))) {
    m->el_act = venere::EM_WIDE_BREATH;
    m->state = venere::SALA_PUFF;
    m->windup = venere::FIRE_BREATH_WIND;
    m->state_t = 10;
  }
  if ((m = pose_at(MO_SALAMANDRA, true, c + v3(3.2f, 0.0f, -1.0f), face))) {
    m->el_act = venere::EM_DIVE_UNDER;
    m->state = venere::SALA_SWIM;
    m->under = 1;
    m->vx = 3.0f;
  }
  closeup("posa_salamandre_di_fuoco", c + v3(0.3f, 0.0f, -1.0f), 8.5f);
  // Acid spitters: keeping, the bulb swelling, the spit; the acid flower keeping, aiming, its rain.
  quiet();
  if ((m = pose_at(MO_SPUTACIDO, false, c + v3(-1.8f, 0.0f, -1.0f), face + 0.4f))) m->phase = 0.6f;
  if ((m = pose_at(MO_SPUTACIDO, false, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->state = venere::ACID_AIM;
    m->windup = 30;
    m->state_t = 6;
  }
  if ((m = pose_at(MO_SPUTACIDO, false, c + v3(1.8f, 0.0f, -1.0f), face - 0.4f))) {
    m->state = venere::ACID_SPIT;
    m->windup = 24;
    m->state_t = 20;
  }
  closeup("posa_sputacido", c + v3(0.0f, 0.0f, -1.0f), 6.0f);
  quiet();
  if ((m = pose_at(MO_SPUTACIDO, true, c + v3(-3.0f, 0.0f, -1.0f), face + 0.3f))) m->phase = 0.6f;
  if ((m = pose_at(MO_SPUTACIDO, true, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->el_act = venere::EM_ACID_FAN;
    m->state = venere::ACID_AIM;
    m->windup = 36;
    m->state_t = 8;
  }
  if ((m = pose_at(MO_SPUTACIDO, true, c + v3(3.0f, 0.0f, -1.0f), face))) {
    m->el_act = venere::EM_ACID_RAIN;
    m->state = venere::ACID_RAIN;
    m->windup = 84;
    m->state_t = 60;
  }
  closeup("posa_fiore_d_acido", c + v3(0.0f, 0.0f, -1.0f), 9.0f);
  // Gnats: flying, darting.
  quiet();
  for (int j = 0; j < 4; ++j)
    if ((m = pose_at(MO_MOSCERINO, false, c + v3(-1.5f + 1.0f * (float)j, 0.0f, -1.0f), face + 0.5f * (float)(j - 1)))) {
      m->state = j == 3 ? venere::GNAT_DART : venere::GNAT_FLY;
      m->fly = 1.0f + 0.15f * (float)j;
    }
  closeup("posa_moscerini", c + v3(0.0f, 0.4f, -1.0f), 4.5f);
  // Turtles: walking, smoking, erupting; the mountain turtle walking, in its shell, rolling.
  quiet();
  if ((m = pose_at(MO_TARTARUGA, false, c + v3(-2.6f, 0.0f, -1.0f), face + 0.5f))) m->phase = 0.7f;
  if ((m = pose_at(MO_TARTARUGA, false, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->state = venere::TURTLE_SMOKE;
    m->windup = venere::TURTLE_SMOKE_T;
    m->state_t = 12;
  }
  if ((m = pose_at(MO_TARTARUGA, false, c + v3(2.6f, 0.0f, -1.0f), face - 0.5f))) {
    m->state = venere::TURTLE_ERUPT;
    m->windup = 60;
    m->state_t = 58;
  }
  closeup("posa_tartarughe", c + v3(0.0f, 0.0f, -1.0f), 7.0f);
  quiet();
  if ((m = pose_at(MO_TARTARUGA, true, c + v3(-3.4f, 0.0f, -1.0f), face + 0.4f))) m->phase = 0.7f;
  if ((m = pose_at(MO_TARTARUGA, true, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->el_act = venere::EM_SHELL_ROLL;
    m->state = venere::TURTLE_SHELL;
    m->windup = 120;
    m->state_t = 60;
  }
  if ((m = pose_at(MO_TARTARUGA, true, c + v3(3.4f, 0.0f, -1.0f), face + D_HALF_PI))) {
    m->el_act = venere::EM_SHELL_ROLL;
    m->state = venere::TURTLE_ROLL;
    m->state_t = 0;
    m->el_run = 1.3f;
  }
  closeup("posa_tartarughe_montagna", c + v3(0.0f, 0.0f, -1.0f), 10.0f);
  // The shots over the lava and over the acid of the map, from the camera of the game and near.
  Vec3 lava, acid;
  quiet();
  if (cell_near(C_LAVA, c, &lava) && cell_near(C_ACID, c, &acid)) {
    put(0, lava + v3(-1.5f, 0.0f, 2.5f));
    put(1, acid + v3(-1.5f, 0.0f, 2.5f));
    const Vec3 spots[2] = { lava, acid };
    for (int s = 0; s < 2; ++s) {
      const Vec3 p = spots[s];
      mon::lob(g, SK_ACID, -1, p + v3(-3.0f, 1.0f, 0.3f), p + v3(1.0f, 0.0f, 0.3f), 1.0f, 10.0f, 1.0f, 1.0f);
      mon::lob(g, SK_MAGMA, -1, p + v3(3.0f, 1.5f, 1.0f), p + v3(-1.0f, 0.0f, 1.0f), 1.1f, 10.0f, 1.0f, 1.0f);
      pool_new(g, p + v3(0.0f, 0.0f, -1.6f), 0.9f, 72, POOL_SULFUR);
      pool_new(g, p + v3(1.8f, 0.0f, -1.2f), 1.0f, 300, POOL_ACID);
      pool_new(g, p + v3(-1.8f, 0.0f, -1.2f), 1.0f, 180, POOL_LAVA);
    }
    for (int f = 0; f < 40; ++f) {                        // (the shots half way, the clouds puffed up)
      put(0, lava + v3(-1.5f, 0.0f, 2.5f));
      put(1, acid + v3(-1.5f, 0.0f, 2.5f));
      step_hits();
    }
    shot("leggibili_gioco");
    closeup("leggibili_lava", lava, 7.0f);
    closeup("leggibili_acido", acid, 7.0f);
    for (int f = 0; f < 12; ++f) {                        // (the shots coming down over the lava and the acid)
      put(0, lava + v3(-1.5f, 0.0f, 2.5f));
      put(1, acid + v3(-1.5f, 0.0f, 2.5f));
      step_hits();
    }
    shot("leggibili_gioco_giu");
    closeup("leggibili_lava_giu", lava, 7.0f);
    closeup("leggibili_acido_giu", acid, 7.0f);
    quiet();
    if ((m = pose_at(MO_SALAMANDRA, false, lava, face + 0.8f))) {
      m->state = venere::SALA_SWIM;
      m->under = 1;
      m->vx = 2.0f;
      m->vz = 2.0f;
    }
    closeup("posa_salamandra_nuota", lava, 4.5f);
  }
}

TEST_CASE("13) (con --immagini) tutti i mostri di Venere insieme sulle tre mappe, anche con la lava che sale; le pose da vicino") {
  if (!g_shots) return;
  pose_sheets();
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
        m.yaw = yaw_of(c.x - at.x, c.z + 2.8f - at.z);
      }
      for (int f = 0; f < 20; ++f) {
        put(0, c + v3(-1.2f, 0.0f, 2.8f));
        put(1, c + v3(1.2f, 0.0f, 2.8f));
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive) {
            g.mo[k].vx = g.mo[k].vz = 0.0f;
            g.mo[k].cd = 100000;
            if (MONS[g.mo[k].type].flying) g.mo[k].pos = c + v3(1.0f, 0.0f, -0.5f);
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

// --- 14) and 15) the automatic players ------------------------------------------------------------------------

// A whole map played by n automatic players from its start (a new game: heroes of level 1; the cards on, as in the
// game), until it is completed or `limit` frames: how long, falls, zones replayed, maps restarted from the start, and
// how long its mini-boss lasted, from its arrival to its defeat (the last time it came; -1: it never came). With
// TRACCIA_DANNI every hit they take, with who is around; with TRACCIA_ZONE when each zone, its task and its mini-boss
// start and end; with TRACCIA_MB the mini-boss every half second; with PIENE=0 no lava rising.
struct MapRun { bool won; int frames, deaths, wipes, restarts, mb_frames; };
static MapRun map_run(int idx, int n, const char* chars, int limit) {
  MapRun r = { false, 0, 0, 0, 0, -1 };
  int mb_from = -1;
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  const bool trace = getenv("TRACCIA_DANNI") != 0;
  const bool no_floods = getenv("PIENE") && !strcmp(getenv("PIENE"), "0");
  const bool zones = getenv("TRACCIA_ZONE") != 0;
  int zone = -1, phase = -1, boss = -1, flood_frames = 0;
  for (int f = 0; f < limit; ++f) {
    if (no_floods) calm();
    if (zones && (g.zone != zone || g.phase != phase || (miniboss_find(g) >= 0) != (boss >= 0))) {
      printf("    f%6d zona %d fase %d mini-boss %s, lava alta finora %d fotogrammi, vita %.0f\n", f, g.zone + 1, g.phase,
             miniboss_find(g) >= 0 ? "si" : "no", flood_frames, (double)g.pl[0].hp);
      zone = g.zone;
      phase = g.phase;
      boss = miniboss_find(g);
    }
    if (flood_on(g)) flood_frames++;
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    float hp0[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp0[i] = g.pl[i].hp;
    game_update(g, pads);
    for (int i = 0; trace && i < n; ++i) {
      const Player& p = g.pl[i];
      if (!(p.hp < hp0[i] - 0.01f)) continue;
      printf("    f%6d z%d G%d %3.0f->%3.0f%s%s |", f, g.zone + 1, i + 1, (double)hp0[i], (double)p.hp, p.alive ? "" : " GIU'",
             p.hot != HOT_NONE ? " brucia" : "");
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive && dist2d(m.pos, p.pos) <= 8.0f)
          printf(" %s%s s%d a%d %.1f", MONS[m.type].word, m.elite ? "*" : "", m.state, m.el_act, (double)dist2d(m.pos, p.pos));
      }
      printf("%s\n", flood_on(g) ? " | lava alta" : "");
    }
    const bool mb = miniboss_find(g) >= 0;
    if (mb && getenv("TRACCIA_MB") && f % 30 == 0) {
      const Monster& e = g.mo[miniboss_find(g)];
      printf("    f%6d MB hp %4.0f/%4.0f st%2d act%2d cd%3d elcd%3d%s |", f, (double)e.hp, (double)e.hp_max, e.state, e.el_act, e.cd, e.el_cd,
             level_hot_at(&g.L, e.pos.x, e.pos.z) ? " SUL CALDO" : "");
      for (int i = 0; i < n; ++i) {
        int shots = 0, pools = 0;
        for (int q = 0; q < MAX_SHOTS; ++q) shots += g.sh[q].alive && g.sh[q].owner == i;
        for (int q = 0; q < MAX_MARKERS; ++q) pools += g.mk[q].alive && g.mk[q].kind == MK_POOL && dist2d(g.mk[q].pos, g.pl[i].pos) < g.mk[q].r + 1.5f;
        const bool los = !level_blocked(&g.L, player_chest(g.pl[i]), e.pos + v3(0.0f, 0.6f, 0.0f));
        printf(" G%d %.1f%s c%d p%d %s", i + 1, (double)dist2d(e.pos, g.pl[i].pos), g.pl[i].alive ? "" : "x", shots, pools, los ? "vede" : "NO");
      }
      int others = 0;
      for (int k = 0; k < MAX_MONSTERS; ++k) others += g.mo[k].alive && !g.mo[k].elite;
      printf(" | altri %d\n", others);
    }
    if (mb && mb_from < 0) mb_from = f;
    if (!mb && mb_from >= 0) {
      r.mb_frames = f - mb_from;
      mb_from = -1;
    }
    r.frames = f + 1;
    if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE) {
      r.won = true;
      break;
    }
    if (g.screen != SC_PLAY) break;
  }
  r.deaths = g.deaths;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  return r;
}

TEST_CASE("14) i giocatori automatici battono i mini-boss di Venere, in due, con la lava che sale") {
  for (int map = 0; map < 3; ++map) {
    save_slot_new(0);
    bool in = start_venere(map, 2, "02");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.flood_next = 600;
    g.spawn_wait = 0;                                     // (the waves are over: the mini-boss comes)
    g.wave = g.L.zones[g.zone].nwaves - 1;
    const int deaths0 = g.deaths;
    int done = -1, seen = -1;
    for (int f = 0; f < 7200 && done < 0; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      if (seen < 0 && miniboss_find(g) >= 0) seen = f;
      if (g.phase == PH_MAP_DONE) done = f;
      if (g.screen != SC_PLAY) break;
    }
    snprintf(buf, sizeof(buf), "%s, %s con 2 giocatori automatici: arriva al fotogramma %d, battuto e mappa completata dopo %d (%.1f minuti), cadute %d, "
             "zone rifatte %d", g.L.name, MONS[g.L.miniboss].elite_name, seen, done, (double)done / 3600.0, g.deaths - deaths0, g.wipes);
    EXPECT(in && seen >= 0 && done > seen && g.deaths - deaths0 <= 2 && g.wipes == 0, buf);
  }
}

TEST_CASE("15) i giocatori automatici finiscono le tre mappe di Venere in 1, 2 e 4, senza cadere mai tutti insieme (le durate accanto a quelle di "
          "Marte, mini-boss compresi)") {
  static const char* const CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps: also when this case runs alone)
  int mars[2] = { 1 << 30, 0 }, mars_mb[2] = { 1 << 30, 0 };
  for (int i = 0; i < maps_count(); ++i) {                // Mars, measured in the same way: for the comparison
    if (maps_world(i) != WORLD_MARTE || maps_is_boss(i)) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[p], 40000);
      mars[0] = r.frames < mars[0] ? r.frames : mars[0];
      mars[1] = r.frames > mars[1] ? r.frames : mars[1];
      mars_mb[0] = r.mb_frames < mars_mb[0] ? r.mb_frames : mars_mb[0];
      mars_mb[1] = r.mb_frames > mars_mb[1] ? r.mb_frames : mars_mb[1];
    }
  }
  for (int k = 0; k < 3; ++k)
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(venere_map(k), N[p], CH[p], 40000);
      snprintf(buf, sizeof(buf), "%s con %d giocatori automatici: %s in %d fotogrammi (%.1f minuti; Marte da %.1f a %.1f), cadute %d, zone rifatte %d, "
               "mappe da capo %d; il mini-boss %.0f s (Marte da %.0f a %.0f)", g.L.name, N[p], r.won ? "finita" : "NON finita", r.frames,
               (double)r.frames / 3600.0, (double)mars[0] / 3600.0, (double)mars[1] / 3600.0, r.deaths, r.wipes, r.restarts, (double)r.mb_frames / 60.0,
               (double)mars_mb[0] / 60.0, (double)mars_mb[1] / 60.0);
      EXPECT(r.won && r.wipes <= (N[p] == 1 ? 2 : 0) && r.restarts == 0 && r.frames < 24000 && r.mb_frames > 0, buf);
    }
  game_set_cards_enabled(g, false);
}

// --- 16) the pushes never onto the ground that burns ----------------------------------------------------------

// Hero 0 at the middle of a stretch of bare ground with the lava from `edge` metres east of it (whole cells: `edge` a
// cell boundary), or none (edge 0); nothing pushes them but what the scene does. Where the lava begins (x).
static float lava_east(float edge) {
  start_venere(0, 1, "0");
  const Vec3 c = arena(9, 7);
  if (edge > 0.0f) cells(c.x + edge + 0.01f, c.z - 6.0f, c.x + edge + 4.0f, c.z + 6.0f, C_LAVA);
  put(0, c);
  return c.x + edge;
}

// Frames of the next n in which hero 0 stands on the lava (the middle of their feet), with what the scene does each
// frame in between; their farthest x.
struct Pushed { int on_lava; float far_x; };
static Pushed watch_lava(int n, Monster* m) {
  Pushed o = { 0, -1e30f };
  for (int f = 0; f < n; ++f) {
    if (m) {
      m->cd = 10000;                                    // (no breath, no touch: only its body)
      m->el_cd = 10000;
    }
    step_hits();
    o.on_lava += level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) == C_LAVA;
    o.far_x = fmaxf(o.far_x, g.pl[0].pos.x);
  }
  return o;
}

TEST_CASE("16) le spinte mai sul caldo: un colpo, la rotolata della tartaruga montagna, il corpo di un mini-boss che spinge un eroe fermo si fermano "
          "prima della lava o di una pozza; chi e' sulla lava ne e' spinto fuori; dove non c'e' lava spingono come prima") {
  // A blow from the west with a big push (9, as the roll), the lava 0.6 m east of the hero: they stop at its edge.
  float lava_x = lava_east(1.5f);
  g.pl[0].pos.x = lava_x - 0.6f;
  const float from_x = g.pl[0].pos.x;
  hurt_player(g, 0, 1.0f, g.pl[0].pos - v3(1.0f, 0.0f, 0.0f), 9.0f);
  Pushed a = watch_lava(90, 0);
  // The same without lava: as before (about 0.8 m).
  lava_east(0.0f);
  const float bare_x = g.pl[0].pos.x;
  hurt_player(g, 0, 1.0f, g.pl[0].pos - v3(1.0f, 0.0f, 0.0f), 9.0f);
  const Pushed b = watch_lava(90, 0);
  // On the lava, 0.4 m from the shore (west), pushed west: off it.
  lava_x = lava_east(1.5f);
  g.pl[0].pos.x = lava_x + 0.4f;
  hurt_player(g, 0, 1.0f, g.pl[0].pos + v3(1.0f, 0.0f, 0.0f), 9.0f);
  watch_lava(90, 0);
  const bool off = level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) != C_LAVA;
  snprintf(buf, sizeof(buf), "un colpo che spinge verso la lava (a 0,6 m): l'eroe fa %.2f m e si ferma al bordo (sulla lava %d fotogrammi); senza lava "
           "fa %.2f m; dalla lava (0,4 m dentro) la spinta lo porta fuori (%d)", (double)(a.far_x - from_x), a.on_lava, (double)(b.far_x - bare_x), off);
  EXPECT(a.on_lava == 0 && a.far_x - from_x > 0.3f && a.far_x < lava_x && b.far_x - bare_x > 0.7f && off, buf);

  // A pool of acid 0.5 m east of the hero's body, pushed towards it: they stop at its edge.
  lava_east(0.0f);
  const Vec3 pc = g.pl[0].pos + v3(1.0f + PL_R + 0.5f, 0.0f, 0.0f);
  pool_new(g, pc, 1.0f, 600, POOL_ACID);
  hurt_player(g, 0, 1.0f, g.pl[0].pos - v3(1.0f, 0.0f, 0.0f), 9.0f);
  int in_pool = 0;
  for (int f = 0; f < 90; ++f) {
    step_hits();
    in_pool += dist2d(g.pl[0].pos, pc) < 1.0f;
  }
  snprintf(buf, sizeof(buf), "spinto verso una pozza d'acido: si ferma al bordo (dentro %d fotogrammi, a %.2f m dal suo centro)", in_pool,
           (double)dist2d(g.pl[0].pos, pc));
  EXPECT(in_pool == 0 && dist2d(g.pl[0].pos, pc) < 1.3f, buf);

  // The fire salamander walks after a hero standing still with the lava 1.5 m behind them (only its body: no breath, no
  // touch, no dive): it shoves them to the edge, never onto the lava. Without lava it shoves them on.
  Pushed s[2];
  for (int k = 0; k < 2; ++k) {
    lava_x = lava_east(k == 0 ? 1.5f : 0.0f);
    const int e = elite_at(MO_SALAMANDRA, g.pl[0].pos - v3(3.0f, 0.0f, 0.0f));
    s[k] = watch_lava(240, e >= 0 ? &g.mo[e] : 0);
    s[k].far_x -= lava_x - (k == 0 ? 1.5f : 0.0f);
  }
  snprintf(buf, sizeof(buf), "la salamandra di fuoco spinge un eroe fermo verso la lava (a 1,5 m): fino a %.2f m, sulla lava %d fotogrammi; senza lava "
           "fino a %.2f m", (double)s[0].far_x, s[0].on_lava, (double)s[1].far_x);
  EXPECT(s[0].on_lava == 0 && s[0].far_x > 0.8f && s[0].far_x < 1.5f && s[1].far_x > 2.0f, buf);

  // The roll of the mountain turtle along +x, the hero 0.5 m to the side of its lane (+z), the lava from 1.5 m on that side:
  // run over, pushed aside up to the edge, never onto the lava; without lava as far as before (1.33 m).
  float side[2] = { 0.0f, 0.0f };
  int burnt[2] = { 0, 0 };
  bool hit[2] = { false, false };
  for (int k = 0; k < 2; ++k) {
    start_venere(2, 1, "0");
    const Vec3 c = arena(12, 8);
    if (k == 0) cells(c.x - 10.0f, c.z + 1.51f, c.x + 10.0f, c.z + 3.0f, C_LAVA);
    const int t = elite_at(MO_TARTARUGA, c - v3(6.0f, 0.0f, 0.0f));
    if (t < 0) continue;
    g.mo[t].hp = g.mo[t].hp_max * 0.6f;                 // (into its shell, then the roll at the hero)
    for (int f = 0; f < 600; ++f) {
      if (!hit[k]) put(0, c + v3(0.0f, 0.0f, 0.5f));
      const Hits h = step_hits();
      hit[k] |= h.dmg[0] > 0.0f && g.mo[t].state == venere::TURTLE_ROLL;
      if (hit[k]) {
        side[k] = fmaxf(side[k], g.pl[0].pos.z - c.z);
        burnt[k] += level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) == C_LAVA;
      }
      if (hit[k] && g.mo[t].el_act == EM_NONE) break;
    }
  }
  snprintf(buf, sizeof(buf), "la rotolata della tartaruga montagna travolge l'eroe a 0,5 m dalla corsia (%d): spinto fino a %.2f m, la lava da 1,5 m "
           "(sulla lava %d fotogrammi); senza lava fino a %.2f m (%d)", hit[0], (double)side[0], burnt[0], (double)side[1], hit[1]);
  EXPECT(hit[0] && hit[1] && burnt[0] == 0 && side[0] > 0.9f && side[0] <= 1.501f && side[1] > 1.2f, buf);
}

// --- 17) the fire salamander's dive never throws onto the ground that burns ----------------------------------

TEST_CASE("17) il tuffo della salamandra di fuoco mai sul caldo: da ogni casella vicina ai laghi di Le Cupole (fermo, di spalle alla lava, un metro "
          "verso la lava, anche con la lava su) chi e' lanciato atterra sulla terra, mai su lava, acido, crosta o pozza") {
  game_init(g);
  const int map = venere_map(0);
  // The cells of the last zone where a hero stands (not hot, not blocked) with the lava within 3 m: on a fresh game.
  static int cand[2000][2];
  int nc = 0, last = -1;
  {
    start_venere(0, 1, "0");
    last = g.L.nzones - 1;
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != last || cell_hot(g.L.cell[cz][cx]) || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
        bool near = false;
        for (int z = cz - 3; z <= cz + 3 && !near; ++z)
          for (int x = cx - 3; x <= cx + 3 && !near; ++x)
            near = x >= 0 && z >= 0 && x < g.L.W && z < g.L.H && g.L.cell[z][x] == C_LAVA && g.L.zone[z][x] == last &&
                   dist2d(cell_center(&g.L, x, z), p) < 3.5f;
        if (near && nc < 2000) {
          cand[nc][0] = cx;
          cand[nc][1] = cz;
          nc++;
        }
      }
  }
  static const char* const HOW[4] = { "fermo, di fronte alla lava", "fermo, di spalle alla lava", "un metro verso la lava", "di spalle, con la lava su" };
  for (int how = 0; how < 4; ++how) {
    int thrown = 0, bad = 0, burnt = 0, bx = -1, bz = -1;
    for (int c = 0; c < nc; ++c) {
      game_init(g);
      memset(g_pads, 0, sizeof(g_pads));
      game_quick_start(g, map, 1, "0");
      step(3);
      g.zone = last;
      g.phase = PH_FIGHT;
      quiet();
      calm();
      if (how == 3) {                                   // the crust is lava: the lava up all the while
        lava_rise(g, 100000);
        for (int f = 0; f < 400 && g.flood != FLOOD_HIGH; ++f) step();
        quiet();
      }
      const Vec3 p = cell_center(&g.L, cand[c][0], cand[c][1]);
      Vec3 lv = p;                                      // the nearest point of the lava
      float ld = 1e30f;
      for (int cz = cand[c][1] - 4; cz <= cand[c][1] + 4; ++cz)
        for (int cx = cand[c][0] - 4; cx <= cand[c][0] + 4; ++cx) {
          if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.cell[cz][cx] != C_LAVA) continue;
          const Vec3 q = cell_center(&g.L, cx, cz);
          const Vec3 e = v3(clampf(p.x, q.x - 0.5f, q.x + 0.5f), 0.0f, clampf(p.z, q.z - 0.5f, q.z + 0.5f));
          if (dist2d(e, p) < ld) { ld = dist2d(e, p); lv = e; }
        }
      const float to_lava = yaw_of(lv.x - p.x, lv.z - p.z), yaw = how == 1 || how == 3 ? to_lava + D_PI : to_lava;
      put(0, p);
      g.pl[0].yaw = yaw;
      int k = -1;                                       // the fire salamander 8 m away, where it fits, in the zone
      for (int t = 0; t < 16 && k < 0; ++t) {
        const float a = D_TWO_PI * (float)t / 16.0f;
        const Vec3 s = v3(p.x + d_sin(a) * 8.0f, 0.0f, p.z + d_cos(a) * 8.0f);
        if (level_zone_at(&g.L, s.x, s.z) != last || !level_fits(&g.L, last, s.x, s.z, 0.8f)) continue;
        k = elite_at(MO_SALAMANDRA, s);
      }
      if (k < 0) continue;
      Monster& m = g.mo[k];
      for (int f = 0; f < 400 && m.el_act != venere::EM_DIVE_UNDER; ++f) {
        put(0, p);
        g.pl[0].yaw = yaw;
        step_hits();
      }
      if (m.el_act != venere::EM_DIVE_UNDER) continue;
      Vec3 at = p;
      if (how == 2) {                                   // a metre towards the lava, in the circle
        const Vec3 cc = v3(m.cdx, 0.0f, m.cdz);
        const float d = dist2d(lv, cc);
        at = d > 1e-3f ? cc + (lv - cc) * (1.0f / d) : cc;
        at.y = 0.0f;
        if (cell_hot(level_type_at(&g.L, at.x, at.z))) continue;
      }
      while (m.el_act == venere::EM_DIVE_UNDER) {
        put(0, at);
        g.pl[0].yaw = yaw;
        step_hits();
      }
      if (g.pl[0].tramp_t == 0) continue;               // (not hit)
      thrown++;
      bool landed = false;
      for (int f = 0; f < 120; ++f) {
        m.cd = m.el_cd = 1000;
        const bool air = g.pl[0].tramp_t > 0;
        step_hits();
        burnt += g.pl[0].hot != HOT_NONE;
        if (air && g.pl[0].tramp_t <= 0 && !landed) {
          landed = true;
          const int cell = level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
          if (cell_hot(cell) || pools_at(g, g.pl[0].pos, true) != 0) {
            if (bx < 0) { bx = cand[c][0]; bz = cand[c][1]; }
            bad++;
          }
        }
        if (landed && g.pl[0].tramp_t == 0) break;
      }
    }
    snprintf(buf, sizeof(buf), "%s: %d caselle vicine alla lava, lanciato %d volte; atterra su lava, acido, crosta o pozza %d (la prima: %d,%d); brucia %d "
             "fotogrammi", HOW[how], nc, thrown, bad, bx, bz, burnt);
    EXPECT(nc > 80 && thrown > (how == 2 ? 20 : 60) && bad == 0 && burnt == 0, buf);
  }
}

// --- 18) the automatic players get off what burns ----------------------------------------------------------

TEST_CASE("18) i giocatori automatici escono dal caldo: da una pozza contro un muro (scappando dal suo centro andrebbero nel muro), dalle pozze "
          "tra un muro e un fiume di lava (lungo la riva, non per la lava), dalla lava accanto alla riva") {
  // A pool of lava against a wall to the west, the bot between its middle and the wall; and the same with a pool of acid.
  int in_pool[2] = { 0, 0 };
  for (int k = 0; k < 2; ++k) {
    start_venere(0, 1, "0");
    const Vec3 c = arena(9, 7);
    cells(c.x - 3.0f, c.z - 4.0f, c.x - 3.0f, c.z + 4.0f, C_WALL);   // (the wall: the cells from x - 3.5 to x - 2.5)
    const Vec3 pc = c + v3(-1.3f, 0.0f, 0.0f);
    pool_new(g, pc, 1.1f, 900, k == 0 ? POOL_LAVA : POOL_ACID);
    put(0, c + v3(-2.1f, 0.0f, 0.0f));
    for (int f = 0; f < 150; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      game_bot_pads(g, g_pads, 1);
      step_hits();
      in_pool[k] += pools_at(g, g.pl[0].pos, true) != 0;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "in una pozza di lava contro un muro: dentro %d fotogrammi su 150; d'acido %d", in_pool[0], in_pool[1]);
  EXPECT(in_pool[0] <= 40 && in_pool[1] <= 60, buf);

  // Two pools of acid over the bank between a wall (west) and a river of lava a metre wide (east), the bot between them
  // and the river: the ground out of the pools is nearer across the river (2.9 m) than along the bank (4 m), and it goes
  // along the bank: never into the lava.
  {
    start_venere(0, 1, "0");
    const Vec3 c = arena(9, 7);
    cells(c.x - 3.0f, c.z - 6.0f, c.x - 3.0f, c.z + 6.0f, C_WALL);   // (the cells from x - 3.5 to x - 2.5)
    cells(c.x, c.z - 6.0f, c.x, c.z + 6.0f, C_LAVA);                 // (from x - 0.5 to x + 0.5)
    pool_new(g, c + v3(-1.5f, 0.0f, -1.2f), 2.0f, 900, POOL_ACID);
    pool_new(g, c + v3(-1.5f, 0.0f, 1.2f), 2.0f, 900, POOL_ACID);
    put(0, c + v3(-0.9f, 0.0f, 0.0f));
    int in = 0, lava = 0;
    for (int f = 0; f < 240; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      game_bot_pads(g, g_pads, 1);
      step_hits();
      in += pools_at(g, g.pl[0].pos, true) != 0;
      lava += level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) == C_LAVA;
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "nelle pozze d'acido tra un muro e un fiume di lava (fuori piu' vicino oltre il fiume): dentro %d fotogrammi su 240, "
             "sulla lava %d", in, lava);
    EXPECT(in <= 150 && lava == 0, buf);
  }

  // Put on the lava 0.4 m from the shore, at every side of a lake in the middle of the bare ground: off it in a moment.
  int worst = 0;
  for (int side = 0; side < 4; ++side) {
    start_venere(0, 1, "0");
    const Vec3 c = arena(9, 7);
    cells(c.x - 1.0f, c.z - 1.0f, c.x + 1.0f, c.z + 1.0f, C_LAVA);   // (3 x 3 cells: from c - 1.5 to c + 1.5)
    static const float SX[4] = { 1.0f, -1.0f, 0.0f, 0.0f }, SZ[4] = { 0.0f, 0.0f, 1.0f, -1.0f };
    put(0, c + v3(SX[side] * 1.1f, 0.0f, SZ[side] * 1.1f));
    int on = 0;
    for (int f = 0; f < 120; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      game_bot_pads(g, g_pads, 1);
      step_hits();
      on += level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) == C_LAVA;
    }
    worst = on > worst ? on : worst;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "messo sulla lava a 0,4 m dalla riva: ne esce dopo al piu' %d fotogrammi", worst);
  EXPECT(worst <= 20, buf);
}

// --durate: the maps of Mars and of Venus with 1, 2 and 4 automatic players (heroes EROI1, EROI2).
static void durations(void) {
  static const char* CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  if (getenv("EROI1")) CH[0] = getenv("EROI1");
  if (getenv("EROI2")) CH[1] = getenv("EROI2");
  const bool only_venus = getenv("SOLO_VENERE") != 0;
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps)
  for (int i = 0; i < maps_count(); ++i) {
    if ((maps_world(i) != WORLD_VENERE && (only_venus || maps_world(i) != WORLD_MARTE)) || maps_is_boss(i)) continue;
    if (getenv("MAPPA") && atoi(getenv("MAPPA")) != i + 1) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[p], 40000);
      printf("  mappa %2d (%s), %d giocatori (%s): %s in %5d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d, mini-boss %.0f s\n", i + 1,
             g.L.name, N[p], CH[p], r.won ? "finita" : "NON finita", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts,
             (double)r.mb_frames / 60.0);
      fflush(stdout);
    }
  }
  game_set_cards_enabled(g, false);
}

int main(int argc, char** argv) {
  bool durate = false;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    if (!strcmp(argv[i], "--vicino")) g_close = true;
    if (!strcmp(argv[i], "--durate")) durate = true;
  }
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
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
    if (!strcmp(argv[i], "--vicino") || !strcmp(argv[i], "--durate")) continue;
    dargv[dargc++] = argv[i];
  }
  int failed = 0;
  if (durate) durations();
  else failed = run_tests(dargc, dargv);
  if (g_shots) swr_shutdown();
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

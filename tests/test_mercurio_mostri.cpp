// Tests of the monsters and mini-bosses of Mercury (0.10, slice M1: see docs/pianeti/mercurio.md and docs/PIANO.md).
// Every monster of Mercury comes out and acts on the maps of Mercury, also in the flare of the sun, without leaving the
// grid, ending inside an obstacle or getting stuck, the sparks always inside their zone; every mini-boss arrives in the
// last zone and acts; the same fight twice. Then a scene for every move (the rules on a stretch of bare ground made in
// the zone: the maps may change): its mark on the ground comes before its blow, standing still in the marked spot hurts
// (once, as much as it should), leaving it avoids it, and so does jumping where one can.
//  - sun lizard: it runs in spurts (it stops and starts again), faster in the flare; the short lane of its tongue
//    marked 0.5 s; whoever stays is hit and pulled 1.2 m towards it, whoever leaves or jumps is not; the pull never
//    into a crack nor into an obstacle; one tongue at a time on a hero; blocked behind a wall it gets round it; no
//    tongue at a hero thrown up;
//  - crystal: it keeps 7-10 m (backing off, coming nearer), behind a wall it comes round until its target sees it; the
//    lane of its beam marked 0.8 s (0.5 in the flare); whoever stays is hit, whoever leaves or jumps is not; a wall
//    stops the beam; four crystals never put two beams at once on a hero;
//  - sparks: they bounce off the walls and the edges of the zone, always inside it, never stuck in a corner, at every
//    bounce towards the nearest hero; they sting by touching and bounce off; ten struck down by a bomb hurt nobody;
//  - iron golem: as wide as the golem of the Moon; the lane of its fist marked 0.7 s; the fist out and back: whoever stays
//    in the middle is hit twice, whoever leaves the lane never; whoever touches it takes half its damage; three golems
//    never put two fists at once on a hero;
//  - sun monitor: the long tongue (6 m, marked 1 s, it pulls 1.8 m); the tail all round itself, its circle marked: whoever
//    stays is hit, whoever leaves or jumps is not; three lizards at half health;
//  - prism: three beams in a fan, each lane marked (five in the flare): whoever stays in one is hit once, whoever stands
//    between two is not; every third attack the turning beam across its marked sector: whoever stays is hit once,
//    whoever leaves the sector or jumps the beam is not; four sparks at 2/3 and four at 1/3;
//  - glowing golem: two fists one after the other, each lane marked; then red-hot, pools of molten iron where it stamps
//    (3 s each), never under a hero; an iron golem at 2/3 and one at 1/3.
// No push (a tail, a fist, a beam, the body of a mini-boss) carries a hero into a crack or a pool on the maps of Mercury,
// nor does the tongue pull them there; a mini-boss on foot gets near enough to hit a hero standing on any cell of the last
// zones of the maps of Mercury; how many triangles each monster costs; the automatic players beat the mini-bosses and
// finish the three maps with 1, 2 and 4 players, also with Lesto in the team, never all down together (and how long they
// take, next to Venus's). The game without a frontend (like test_rules) and a save in a temporary directory.
//   make build/native/test_mercurio_mostri && ./build/native/test_mercurio_mostri [--immagini DIR [--vicino]] [--durate]
// --immagini: also pictures of every monster and mini-boss and of their moves (PPM 640x480, software renderer; the
//   scenes of the moves are on their stretch of bare ground, which the pictures do not show: the map is drawn as it
//   was loaded), on the grey of Mercury in the sun and in the shade. --vicino: with the camera of GRAFICA as near as it
//   gets.
// --durate: no tests, the maps of Venus and of Mercury played by 1, 2 and 4 automatic players, with how long their
//   mini-boss lasted from its arrival to its defeat (heroes with EROI1=..., EROI2=..., EROI4=...: their numbers, e.g.
//   EROI2=04 for Astro and Lesto; TRACCIA_DANNI=1: every hit they take, with who is around; TRACCIA_ZONE=1: when each
//   zone, its task and its mini-boss start and end; TRACCIA_MB=1: the mini-boss every half second, its health and its
//   move, how far each hero is; SOLE=0: without the sun; SOLO_MERCURIO=1: only the maps of Mercury; MARTE=1: also those
//   of Mars; MAPPA=n: only map n, as numbered in what it prints).
#include "game/sim/game_int.h"
#include "game/sim/worlds/mercurio.h"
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

using namespace mercurio;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the pictures)

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;        // --immagini
static bool g_close;               // --vicino
static char g_base[64] = "/tmp/pupazzi_test_mercurio_mostri_XXXXXX";
static char buf[900];
static int g_snd[NSOUNDS];         // sounds announced by the game (counted by the events below)

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int mercurio_map(int k) {    // the k-th map of Mercury (3: the arena of the messenger)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && k-- == 0) return i;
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

// No sun now nor to come (the scenes of the moves).
static void calm(void) { sun_reset(g); }

// The flare of the sun from now (the announcement skipped), for `frames` frames: the light from the north.
static void flare_now(int frames) {
  sun_reset(g);
  g.msg_t = 0;
  sun_flare(g, frames);
  step();
  g.sun = SUN_FLARE;
  g.sun_t = 0;
  g.sun_len = frames;
}

// Map `map` of Mercury with n players, in the fight of the first zone, with nobody around and no sun.
static bool start_mercurio(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, mercurio_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  calm();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_MERCURIO;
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
  pl.pull_x = pl.pull_z = 0.0f;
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
// made ground (for the rules: the drawing stays the map as it was loaded), without rocks, bushes, crates or things to
// pick up. Its middle.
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
// type: a wall (C_WALL), a crack (C_PIT), a low wall (C_LOW).
static void cells(float x0, float z0, float x1, float z1, int type) {
  int cx0, cz0, cx1, cz1;
  level_cell(&g.L, x0, z0, &cx0, &cz0);
  level_cell(&g.L, x1, z1, &cx1, &cz1);
  for (int cz = cz0; cz <= cz1; ++cz)
    for (int cx = cx0; cx <= cx1; ++cx) {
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
// Is p (a hero's feet) in a lane marked on the ground (MK_LANE: from its start towards its yaw, len long, r wide on each
// side), their body touching it?
static bool in_lane_mark(const Marker& mk, Vec3 p) {
  const Vec3 d = dir_yaw(mk.yaw);
  const float vx = p.x - mk.pos.x, vz = p.z - mk.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= mk.len + PL_R && fabsf(across) <= mk.r + PL_R;
}
// How many lanes marked on the ground (still filling, or staying for a fist) cover hero i now.
static int lanes_on(int i) {
  int n = 0;
  for (int k = 0; k < MAX_MARKERS; ++k) n += g.mk[k].alive && g.mk[k].kind == MK_LANE && in_lane_mark(g.mk[k], g.pl[i].pos);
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
// the grid?
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// What happened in a run: monsters out of the grid or inside an obstacle, flyers out of their zone, monsters gone (the
// heroes never shoot), hits on the heroes, how far the monsters went in all, the most seen at once, frames of the flare;
// the longest time a monster stayed stuck (in the same place, doing the same thing, with no hero near it) and which one.
struct Run {
  int outside, inside, out_zone, gone, hits, most, flare, stuck, stuck_type;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their health is put back
// every frame, the hits are counted; they are put back where they were every frame).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0, 0, 0, 0, 0, -1, 0.0f, 1469598103934665603ull };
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
      if (m.rise == 0 && MONS[m.type].flying && level_zone_at(&g.L, m.pos.x, m.pos.z) != g.zone) r.out_zone++;
      r.walked += dist2d(m.pos, last[k]);
      last[k] = m.pos;
      // Stuck: it has not moved half a metre, nor changed what it does, and no hero is near it.
      bool near = false;
      for (int i = 0; i < MAX_PLAYERS; ++i) near |= g.pl[i].active && dist2d(g.pl[i].pos, m.pos) < 1.8f + monster_r(m);
      const int now = m.state * 64 + m.el_act * 2;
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
    r.flare += sun_on(g) ? 1 : 0;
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

TEST_CASE("1) ogni mostro di Mercurio esce e agisce per 20 secondi sulle tre mappe, anche nella vampata del sole, senza uscire dalla griglia, entrare "
          "negli ostacoli ne' restare bloccato; le scintille sempre nella loro zona") {
  game_init(g);                 // (it reads the maps)
  EXPECT(mercurio_map(0) >= 0 && mercurio_map(3) >= 0 && maps_is_boss(mercurio_map(3)) && mercurio_map(4) < 0,
         "le mappe di Mercurio ci sono: tre e l'arena del messaggero");
  int tongues = 0, beams = 0, fists = 0, bounces = 0;
  for (int map = 0; map < 3; ++map)
    for (int sun = 0; sun < 2; ++sun)
      for (int type = 0; type < MO_NTYPES; ++type) {
        if (MONS[type].world != WORLD_MERCURIO) continue;
        const bool in = start_mercurio(map, 2, "01");
        if (sun) flare_now(1200);
        int out = 0;
        for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
        const Run r = fight(1200);
        snprintf(buf, sizeof(buf), "%s, %s%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla "
                 "griglia %d, dentro un ostacolo %d, fuori dalla zona %d, spariti %d, fermi al piu' %.1f s (%s) (%d fotogrammi di vampata)", g.L.name,
                 MONS[type].name, sun ? " nella vampata" : "", out, r.hits, (double)r.walked, r.outside, r.inside, r.out_zone, r.gone,
                 (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno", r.flare);
        EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && r.out_zone == 0 && r.gone == 0 && (r.hits > 0 || r.walked > 4.0f) &&
                   r.stuck < 4 * 60 && (sun ? r.flare >= 1100 : r.flare == 0),
               buf);
        tongues += g_snd[SND_LIZARD_TONGUE];
        beams += g_snd[SND_CRYSTAL_BEAM];
        fists += g_snd[SND_FIST_LAUNCH];
        bounces += g_snd[SND_SPARK_BOUNCE];
      }
  snprintf(buf, sizeof(buf), "sulle tre mappe: %d lingue, %d raggi, %d pugni a razzo, %d rimbalzi di scintille", tongues, beams, fists, bounces);
  EXPECT(tongues > 0 && beams > 0 && fists > 0 && bounces > 0, buf);
}

TEST_CASE("2) ogni mini-boss di Mercurio arriva nell'ultima zona della sua mappa e agisce per 20 secondi, anche nella vampata") {
  for (int map = 0; map < 3; ++map)
    for (int sun = 0; sun < 2; ++sun) {
      bool in = start_mercurio(map, 2, "01");
      for (int z = 0; z < 2 && in; ++z) in = enter_next();
      quiet();
      if (sun) flare_now(1200);
      const int type = g.L.miniboss;
      const int k = in && type >= 0 ? miniboss_spawn(g, type) : -1;
      if (k >= 0) g.mo[k].rise = 0;
      const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
      const Run r = fight(1200);
      snprintf(buf, sizeof(buf), "%s: %s nella zona 3 (%d)%s, vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d, dentro un "
               "ostacolo %d, fermo al piu' %.1f s (%s)", g.L.name, type >= 0 ? MONS[type].elite_name : "nessun mini-boss", in, sun ? " nella vampata" : "",
               (double)hp0, r.hits, (double)r.walked, r.outside, r.inside, (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno");
      EXPECT(in && k >= 0 && MONS[type].world == WORLD_MERCURIO && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
                 (r.hits > 0 || r.walked > 4.0f) && r.stuck < 8 * 60,
             buf);
    }
  static const int WANT[3] = { MO_LUCERTOLA, MO_CRISTALLO, MO_GOLEM_FERRO };
  bool ok = true, hp = true;
  for (int map = 0; map < 3; ++map) {
    start_mercurio(map, 1, "0");
    ok &= g.L.miniboss == WANT[map];
    const float h = MONS[WANT[map]].hp * MONS[WANT[map]].elite_hp_k;
    hp &= h >= 700.0f && h <= 1700.0f;
  }
  EXPECT(ok && hp, "i mini-boss delle mappe: il varano del sole sulle Rupi, il prisma sul Terminatore, il golem rovente nelle Cavita'; con una vita tra "
                   "700 e 1700");
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri di Mercurio insieme, con il sole, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    start_mercurio(0, 2, "01");
    g.sun_next = 300;
    for (int type = 0; type < MO_NTYPES; ++type)
      if (MONS[type].world == WORLD_MERCURIO) {
        monster_spawn(g, type, false, 0);
        monster_spawn(g, type, false, 0);
      }
    h[run] = fight(1500).hash;
  }
  snprintf(buf, sizeof(buf), "25 s con due mostri per tipo e il sole: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- the scenes of the moves -------------------------------------------------------------------------------

// Monster `type` (its mini-boss with `elite`) at `off` from hero 0 standing in the middle of a stretch of bare ground
// of map `map`: until the first mark of `kind` on the ground (at most `wait` frames), then `after` frames more. With
// `leave` the hero walks (stick lx, ly) for `walk` frames as soon as the mark appears; with `hop` they jump `hop` frames
// before the blow is due (the mark's fire_at, or its life for a circle); otherwise they stay there. The frame of the
// mark, its radius (half width of a lane), its half span (a sector) or length (a lane), how far from the hero (a circle),
// its wind-up (fire_at; a circle: its life); the damage taken from the mark on, the frames from the mark to the first hit
// (-1: none), how many hits; before it, any damage; how far the hero ended from the monster.
struct Scene { int mark_at, first_hit, hits, wind; float r, len, off, dmg, before, end_d; int k; };
static Scene scene(int map, int type, bool elite, Vec3 off, int kind, bool leave, float lx, float ly, int walk, int wait, int after,
                   const char* pic = 0, int hop = 0) {
  Scene o = { -1, -1, 0, 0, 0.0f, 0.0f, 99.0f, 0.0f, 0.0f, 0.0f, -1 };
  start_mercurio(map, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite ? elite_at(type, c + off) : spawn_at(type, c + off);
  o.k = k;
  if (k < 0) return o;
  memset(g_jump, 0, sizeof(g_jump));
  bool jumped = false;
  for (int f = 0; f < wait + after; ++f) {
    if (o.mark_at < 0 || (!leave && !hop && o.first_hit < 0) || (hop && !jumped)) put(0, c);   // (hit, they go where the blow takes them)
    if (hop && !jumped && o.mark_at >= 0 && f == o.mark_at + o.wind - hop) {
      jump(0);
      jumped = true;
    }
    const Hits h = hop ? step_jump() : step_hits();
    const Marker* mk = newest(kind);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.len = mk->len;
      o.wind = kind == MK_LOB ? mk->life - 1 : mk->fire_at;
      o.off = dist2d(mk->pos, c);
      if (leave) {
        g_pads[0].lx = lx;
        g_pads[0].ly = ly;
      }
    }
    if (pic && o.mark_at >= 0 && f == o.mark_at + 12) shot(pic);
    if (leave && o.mark_at >= 0 && f == o.mark_at + walk) memset(g_pads, 0, sizeof(g_pads));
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
  memset(g_jump, 0, sizeof(g_jump));
  o.end_d = dist2d(g.pl[0].pos, g.mo[k].pos);
  return o;
}

// --- 4) sun lizard -------------------------------------------------------------------------------------------

// A lizard 12 m from hero 0 standing still (its tongue put off): for 5 s how many pauses and spurts, the fastest it
// went and how fast it came near on average (both as parts of its speed), how many times it changed side; with `flare`
// in the flare of the sun (the hero is Lesto: the sun does not burn him).
struct Ran { int pauses, sides; float fastest, mean; };
static Ran run_scene(bool flare) {
  Ran o = { 0, 0, 0.0f, 0.0f };
  start_mercurio(0, 1, "4");
  const Vec3 c = arena(13, 7);
  if (flare) flare_now(1000);
  put(0, c);
  const int k = spawn_at(MO_LUCERTOLA, c + v3(12.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.speed = MONS[MO_LUCERTOLA].speed;                    // (without the variation of the spawn: the two runs alike)
  int was = m.state;
  float side = m.strafe;
  const float d0 = dist2d(m.pos, c);
  int f = 0;
  for (; f < 300 && dist2d(m.pos, c) > 3.5f; ++f) {
    put(0, c);
    m.cd = 1000;
    const Vec3 p0 = m.pos;
    step_hits();
    o.fastest = fmaxf(o.fastest, dist2d(m.pos, p0) * 60.0f);
    if (m.state == LIZARD_PAUSE && was != LIZARD_PAUSE) o.pauses++;
    if (m.strafe != side) o.sides++;
    side = m.strafe;
    was = m.state;
  }
  o.mean = (d0 - dist2d(m.pos, c)) / ((float)(f > 0 ? f : 1) / 60.0f);
  return o;
}

// A lizard 2.5 m from hero 0 (east of them), its tongue at them. how 0: they stay; 1: they step out of the lane when it
// appears; 2: they jump as it lashes; 3: a crack across the way between them, 1 m from the hero; 4: a low wall between
// them, 0.6 m from the hero. The damage, whether the lane was marked first and how long, how far the hero ended from the
// lizard, whether they were ever over the crack or inside the low wall.
struct Lashed { int marked, wind; float dmg, start_d, end_d; bool over, inside; };
static Lashed tongue_scene(int how) {
  Lashed o = { -1, 0, 0.0f, 2.5f, 0.0f, false, false };
  start_mercurio(0, 1, "0");
  const Vec3 c = arena(7, 5);
  const Vec3 h = c - v3(2.5f, 0.0f, 0.0f);
  if (how == 3) cells(h.x + 1.0f, c.z - 2.0f, h.x + 1.0f, c.z + 2.0f, C_PIT);
  if (how == 4) cells(h.x + 0.9f, c.z - 2.0f, h.x + 0.9f, c.z + 2.0f, C_LOW);
  put(0, h);
  const int k = spawn_at(MO_LUCERTOLA, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.yaw = -D_HALF_PI;
  memset(g_jump, 0, sizeof(g_jump));
  bool lashed = false;
  for (int f = 0; f < 240; ++f) {
    const bool aiming = m.state == LIZARD_AIM;
    if (!aiming && !lashed) {
      put(0, h);
      m.pos = c;
    }
    if (aiming && o.marked < 0) {
      const Marker* mk = newest(MK_LANE);
      o.marked = mk ? f : -2;
      o.wind = mk ? mk->fire_at : 0;
      if (how == 0) shot("lucertola_lingua");
    }
    g_pads[0].ly = how == 1 && aiming ? 1.0f : 0.0f;
    if (how == 2 && aiming && m.state_t == 8) jump(0);
    const Hits hh = how == 2 ? step_jump() : step_hits();
    o.dmg += hh.dmg[0];
    if (m.state == LIZARD_PULL) lashed = true;
    o.over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
    o.inside |= !level_body_ok(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, g.pl[0].pos.y, PL_R - 0.02f, PL_STEP, BODY_WALK | BODY_PIT);
    if (lashed && m.state == LIZARD_REST) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  o.end_d = dist2d(g.pl[0].pos, m.pos);
  return o;
}

TEST_CASE("4) lucertola del sole: corre a scatti (si ferma e riparte), piu' veloce nella vampata; la corsia corta della lingua segnata mezzo secondo; chi "
          "resta e' colpito e tirato di 1,2 m, chi esce o salta no; mai tirato in una crepa o dentro un ostacolo; una lingua alla volta; mai bloccata") {
  const Ran a = run_scene(false), b = run_scene(true);
  const float spd = MONS[MO_LUCERTOLA].speed;
  snprintf(buf, sizeof(buf), "da 12 m: %d pause e %d cambi di lato, fino a %.1f m/s (riga %.1f), si avvicina a %.1f m/s; nella vampata fino a %.1f m/s, "
           "%.1f di media", a.pauses, a.sides, (double)a.fastest, (double)spd, (double)a.mean, (double)b.fastest, (double)b.mean);
  EXPECT(a.pauses >= 2 && a.sides >= 2 && a.fastest > spd * 0.85f && a.fastest < spd * 1.05f && a.mean > 1.8f && b.fastest > a.fastest * 1.2f &&
             b.mean > a.mean * 1.15f,
         buf);

  const Lashed s = tongue_scene(0);
  const float dmg = MONS[MO_LUCERTOLA].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 2,5 m la corsia segnata %d fotogrammi prima; chi resta prende %.1f (%.1f) ed e' tirato da %.1f a %.1f m dalla lucertola",
           s.wind, (double)s.dmg, (double)dmg, (double)s.start_d, (double)s.end_d);
  EXPECT(s.marked >= 0 && s.wind == LIZARD_AIM_T && fabsf(s.dmg - dmg) < 0.01f && s.start_d - s.end_d > 1.05f && s.start_d - s.end_d < 1.35f, buf);
  const Lashed l = tongue_scene(1), j = tongue_scene(2);
  snprintf(buf, sizeof(buf), "chi esce di lato dalla corsia prende %.1f, chi salta quando frusta %.1f", (double)l.dmg, (double)j.dmg);
  EXPECT(l.marked >= 0 && l.dmg == 0.0f && j.marked >= 0 && j.dmg == 0.0f, buf);
  const Lashed cr = tongue_scene(3), lw = tongue_scene(4);
  snprintf(buf, sizeof(buf), "una crepa tra i due a 1 m dall'eroe: colpito (%.1f), tirato fino a %.1f m, mai sopra la crepa (%s); un muretto a 0,6 m: tirato "
           "fino a %.1f m, mai dentro (%s)", (double)cr.dmg, (double)cr.end_d, cr.over ? "NO" : "si'", (double)lw.end_d, lw.inside ? "NO" : "si'");
  EXPECT(cr.dmg > 0.0f && !cr.over && !lw.inside && lw.dmg > 0.0f, buf);

  // Four lizards round a hero standing still for 15 s: never two tongues at once on them (two lanes over them).
  start_mercurio(0, 1, "0");
  Vec3 c = arena(9, 7);
  put(0, c);
  for (int n = 0; n < 4; ++n) spawn_at(MO_LUCERTOLA, c + dir_yaw(D_TWO_PI * (float)n / 4.0f + 0.3f) * 2.6f);
  int most = 0, lashes = 0;
  for (int f = 0; f < 900; ++f) {
    put(0, c);
    if (step_hits().dmg[0] > 0.0f) lashes++;
    most = lanes_on(0) > most ? lanes_on(0) : most;
  }
  snprintf(buf, sizeof(buf), "quattro lucertole attorno a un eroe fermo, 15 s: %d colpi, al piu' %d lingue insieme su di lui", lashes, most);
  EXPECT(lashes >= 4 && most == 1, buf);

  // Behind a wall shaped like a cup open away from the hero: it gets out and comes to them.
  start_mercurio(0, 1, "0");
  c = arena(10, 7);
  cells(c.x + 3.0f, c.z - 2.0f, c.x + 3.0f, c.z + 2.0f, C_WALL);
  cells(c.x + 3.0f, c.z - 2.0f, c.x + 6.0f, c.z - 2.0f, C_WALL);
  cells(c.x + 3.0f, c.z + 2.0f, c.x + 6.0f, c.z + 2.0f, C_WALL);
  int k = spawn_at(MO_LUCERTOLA, c + v3(4.5f, 0.0f, 0.0f));
  int reached = -1;
  for (int f = 0; f < 900 && k >= 0 && reached < 0; ++f) {
    put(0, c);
    g.mo[k].cd = 1000;
    step_hits();
    if (dist2d(g.mo[k].pos, c) < 2.0f) reached = f;
  }
  snprintf(buf, sizeof(buf), "chiusa in una coppa di muri aperta dalla parte lontana dall'eroe: ne esce e lo raggiunge dopo %.1f s", (double)reached / 60.0);
  EXPECT(k >= 0 && reached >= 0 && reached < 600, buf);

  // A hero thrown up every second: no tongue is aimed at them while they are in the air or just down.
  start_mercurio(0, 1, "0");
  c = arena(9, 7);
  put(0, c);
  k = spawn_at(MO_LUCERTOLA, c + v3(2.5f, 0.0f, 0.0f));
  int aimed = 0, free_t = 0;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    if (f % 70 == 0) {
      put(0, c);
      player_launch(g, 0, 1.2f, 0.0f, 0.0f);
    }
    const int was = g.mo[k].state;
    g.mo[k].pos = c + v3(2.5f, 0.0f, 0.0f);
    step_hits();
    // (the heroes move before the monsters: what the lizard saw is how the hero is after the step)
    if (was != LIZARD_AIM && g.mo[k].state == LIZARD_AIM && g.pl[0].tramp_t != 0) aimed++;
    free_t += g.pl[0].tramp_t == 0;
  }
  snprintf(buf, sizeof(buf), "un eroe lanciato in aria ogni 70 fotogrammi per 10 s (a terra libero %d fotogrammi): lingue mirate a lui in aria o appena "
           "atterrato %d", free_t, aimed);
  EXPECT(k >= 0 && aimed == 0 && free_t > 0, buf);

  // Touching it hurts a little (its tongue put off: it does not see its target straight for a while).
  start_mercurio(0, 1, "0");
  c = arena(9, 7);
  k = spawn_at(MO_LUCERTOLA, c + v3(0.7f, 0.0f, 0.0f));
  float touch = 0.0f;
  for (int f = 0; f < 10 && k >= 0; ++f) {
    put(0, c);
    g.mo[k].los = false;
    g.mo[k].los_t = 100;
    g.mo[k].state = LIZARD_RUN;
    g.mo[k].pos = c + v3(0.7f, 0.0f, 0.0f);
    touch += step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "chi la tocca prende %.1f", (double)touch);
  EXPECT(touch > 0.0f && touch < MONS[MO_LUCERTOLA].dmg * diff_dmg(g), buf);
}

// --- 5) crystal ----------------------------------------------------------------------------------------------

// A crystal 8 m from hero 0, its beam at them. how 0: they stay; 1: they step out of the lane when it appears; 2: they
// jump just before it fires; 3: a wall rises across the lane, 4 m from the crystal, once it is marked. With `flare` in
// the flare of the sun (the hero is Lesto: the sun does not burn him). The damage, the frames of the mark, its length.
struct Beamed { int marked, wind; float dmg, len; };
static Beamed beam_scene(int how, bool flare) {
  Beamed o = { -1, 0, 0.0f, 0.0f };
  start_mercurio(1, 1, flare ? "4" : "0");
  const Vec3 c = arena(10, 5) + v3(-4.0f, 0.0f, 0.0f);
  if (flare) flare_now(1000);
  const Vec3 h = c + v3(8.0f, 0.0f, 0.0f);
  put(0, h);
  const int k = spawn_at(MO_CRISTALLO, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  memset(g_jump, 0, sizeof(g_jump));
  bool fired = false;
  for (int f = 0; f < 300 && !fired; ++f) {
    const bool charging = m.state == CRYSTAL_CHARGE;
    if (!charging) {
      put(0, h);
      m.pos = c;
    } else if (o.marked < 0) {
      const Marker* mk = newest(MK_LANE);
      o.marked = f;
      o.wind = mk ? mk->fire_at : 0;
      o.len = mk ? mk->len : 0.0f;
      if (how == 3) cells(c.x + 4.0f, c.z - 1.0f, c.x + 4.0f, c.z + 1.0f, C_WALL);
      if (how == 0 && !flare) shot("cristallo_carica");
    }
    g_pads[0].ly = how == 1 && charging ? 1.0f : 0.0f;
    if (how == 2 && charging && m.state_t == 6) jump(0);
    const Hits hh = how == 2 ? step_jump() : step_hits();
    o.dmg += hh.dmg[0];
    fired = m.state == CRYSTAL_BEAM;
    if (fired && how == 0 && !flare) shot("cristallo_raggio");
  }
  for (int f = 0; f < 4; ++f) o.dmg += step_hits().dmg[0];
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  return o;
}

TEST_CASE("5) cristallo: tiene 7-10 m dall'eroe e dietro un muro gira finche' l'eroe lo vede; si carica con la corsia lunga segnata 0,8 s (0,5 nella "
          "vampata), poi il raggio: chi resta e' colpito, chi esce o salta no; un muro lo ferma; piu' cristalli: un raggio alla volta sullo stesso eroe") {
  const Beamed a = beam_scene(0, false);
  const float dmg = MONS[MO_CRISTALLO].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 8 m: la corsia (%.1f m) segnata %d fotogrammi prima del raggio; chi resta prende %.1f (%.1f)", (double)a.len, a.wind, (double)a.dmg,
           (double)dmg);
  EXPECT(a.marked >= 0 && a.wind == CRYSTAL_CHARGE_T && a.len > 9.0f && fabsf(a.dmg - dmg) < 0.01f, buf);
  const Beamed f = beam_scene(0, true);
  snprintf(buf, sizeof(buf), "nella vampata la corsia segnata %d fotogrammi (almeno 30) prima; chi resta prende %.1f", f.wind, (double)f.dmg);
  EXPECT(f.marked >= 0 && f.wind == CRYSTAL_FLARE_T && f.wind >= 30 && fabsf(f.dmg - dmg) < 0.01f, buf);
  const Beamed l = beam_scene(1, false), j = beam_scene(2, false), w = beam_scene(3, false);
  snprintf(buf, sizeof(buf), "chi esce di lato prende %.1f, chi salta %.1f; un muro alzato a 4 m dopo il segno: %.1f", (double)l.dmg, (double)j.dmg, (double)w.dmg);
  EXPECT(l.marked >= 0 && l.dmg == 0.0f && j.marked >= 0 && j.dmg == 0.0f && w.marked >= 0 && w.dmg == 0.0f, buf);

  // It keeps its distance: a hero 3 m away, after three seconds it is farther; one 15 m away, nearer; the beams off.
  start_mercurio(1, 1, "0");
  Vec3 c = arena(13, 7);
  int k = spawn_at(MO_CRISTALLO, c + v3(3.0f, 0.0f, 0.0f));
  for (int f = 0; f < 180 && k >= 0; ++f) {
    put(0, c);
    g.mo[k].cd = 1000;
    step_hits();
  }
  const float near_d = k >= 0 ? dist2d(g.mo[k].pos, c) : -1.0f;
  start_mercurio(1, 1, "0");
  c = arena(13, 7);
  k = spawn_at(MO_CRISTALLO, c + v3(12.0f, 0.0f, 0.0f));
  for (int f = 0; f < 180 && k >= 0; ++f) {
    put(0, c - v3(3.0f, 0.0f, 0.0f));
    g.mo[k].cd = 1000;
    step_hits();
  }
  const float far_d = k >= 0 ? dist2d(g.mo[k].pos, c - v3(3.0f, 0.0f, 0.0f)) : -1.0f;
  snprintf(buf, sizeof(buf), "tiene la distanza: da 3 m dopo 3 s e' a %.1f m; da 15 m a %.1f m", (double)near_d, (double)far_d);
  EXPECT(near_d > 4.5f && far_d < 13.5f && far_d > 0.0f, buf);

  // Behind a wall from the hero: it comes round until the hero sees it, and then its beam.
  start_mercurio(1, 1, "0");
  c = arena(12, 7);
  cells(c.x + 3.0f, c.z - 3.0f, c.x + 3.0f, c.z + 3.0f, C_WALL);
  k = spawn_at(MO_CRISTALLO, c + v3(8.0f, 0.0f, 0.0f));
  int seen = -1, hit = -1;
  for (int f = 0; f < 1200 && k >= 0 && hit < 0; ++f) {
    put(0, c);
    if (step_hits().dmg[0] > 0.0f) hit = f;
    if (seen < 0 && !level_blocked(&g.L, player_chest(g.pl[0]), monster_center(g.mo[k]))) seen = f;
  }
  snprintf(buf, sizeof(buf), "dietro un muro: l'eroe lo vede dopo %.1f s, colpito dopo %.1f s", (double)seen / 60.0, (double)hit / 60.0);
  EXPECT(k >= 0 && seen >= 0 && seen < 600 && hit >= seen, buf);

  // Four crystals round a hero standing still for 20 s: never two lanes of beams over them at once.
  start_mercurio(1, 1, "0");
  c = arena(12, 8);
  put(0, c);
  for (int n = 0; n < 4; ++n) spawn_at(MO_CRISTALLO, c + dir_yaw(D_TWO_PI * (float)n / 4.0f) * 8.0f);
  int most = 0, hits = 0, gap = 1 << 30, last = -1;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    if (step_hits().dmg[0] > 0.0f) {
      hits++;
      if (last >= 0) gap = f - last < gap ? f - last : gap;
      last = f;
    }
    most = lanes_on(0) > most ? lanes_on(0) : most;
    if (f == 600) shot("cristalli_quattro");
  }
  snprintf(buf, sizeof(buf), "quattro cristalli attorno a un eroe fermo, 20 s: %d raggi lo colpiscono, almeno %d fotogrammi tra due, al piu' %d corsie insieme "
           "su di lui", hits, gap, most);
  EXPECT(hits >= 4 && most == 1 && gap >= CRYSTAL_CHARGE_T, buf);
}

// --- 6) sparks -----------------------------------------------------------------------------------------------

TEST_CASE("6) scintille: rimbalzano sui muri e sui bordi della zona come biglie, a ogni rimbalzo verso l'eroe piu' vicino, sempre dentro la zona e mai "
          "ferme in un angolo; pungono toccando e rimbalzano via; dieci abbattute da una bomba non fanno male a nessuno") {
  start_mercurio(0, 2, "01");
  Vec3 c = arena(5, 5);
  cells(c.x - 3.0f, c.z - 3.0f, c.x + 3.0f, c.z - 3.0f, C_WALL);
  cells(c.x - 3.0f, c.z - 3.0f, c.x - 3.0f, c.z + 3.0f, C_WALL);
  int made = 0;
  for (int k = 0; k < 8; ++k) made += spawn_at(MO_SCINTILLA, c + v3(-2.0f + 0.3f * (float)k, 0.0f, -2.0f + 0.2f * (float)k)) >= 0;
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 far0 = zd.start[0], far1 = c + v3(4.0f, 0.0f, 4.0f);
  int out = 0, stuck = 0, bounces = 0, toward = 0;
  Vec3 last[MAX_MONSTERS];
  int still[MAX_MONSTERS];
  float dir[MAX_MONSTERS][2];
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    last[k] = g.mo[k].pos;
    still[k] = 0;
    dir[k][0] = g.mo[k].cdx;
    dir[k][1] = g.mo[k].cdz;
  }
  for (int t = 0; t < 3000; ++t) {
    put(0, far0);
    put(1, far1);
    step_hits();
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (!m.alive) continue;
      out += level_zone_at(&g.L, m.pos.x, m.pos.z) != g.zone || misplaced(m);
      still[k] = dist2d(m.pos, last[k]) < 0.005f ? still[k] + 1 : 0;
      if (still[k] == 120) stuck++;
      last[k] = m.pos;
      // A new direction (a bounce, not a sting: then it bounces off the hero): towards the nearest hero, if that way is
      // free (otherwise the marble's bounce)?
      if ((m.cdx != dir[k][0] || m.cdz != dir[k][1]) && m.cd != 45) {
        const int j = dist2d(g.pl[0].pos, m.pos) < dist2d(g.pl[1].pos, m.pos) ? 0 : 1;
        const float dx = g.pl[j].pos.x - m.pos.x, dz = g.pl[j].pos.z - m.pos.z, l = sqrtf(dx * dx + dz * dz), r = monster_r(m);
        const float ax = m.pos.x + dx / l * (r + 0.25f), az = m.pos.z + dz / l * (r + 0.25f);
        if (l > 0.5f && level_body_ok(&g.L, ax, az, 0.0f, r, PL_STEP, BODY_FLY) && level_zone_at(&g.L, ax, az) == g.zone) {
          bounces++;
          if ((dx * m.cdx + dz * m.cdz) / l > 0.97f) toward++;
        }
      }
      dir[k][0] = m.cdx;
      dir[k][1] = m.cdz;
    }
  }
  snprintf(buf, sizeof(buf), "%d scintille tra due muri, 50 s: fuori posto o fuori dalla zona %d volte, ferme 2 s %d volte; %d cambi di direzione, %d verso "
           "l'eroe piu' vicino", made, out, stuck, bounces, toward);
  EXPECT(made == 8 && out == 0 && stuck == 0 && bounces >= 40 && toward >= bounces * 8 / 10, buf);

  // One spark at a hero: it stings (its damage) and bounces off them.
  start_mercurio(0, 1, "0");
  c = arena(9, 7);
  put(0, c);
  int k = spawn_at(MO_SCINTILLA, c + v3(4.0f, 0.0f, 0.0f));
  float sting = 0.0f, away = 0.0f;
  int stung = -1;
  for (int f = 0; f < 240 && k >= 0; ++f) {
    put(0, c);
    const float d = step_hits().dmg[0];
    if (d > 0.0f && stung < 0) {
      stung = f;
      sting = d;
    }
    if (stung >= 0 && f == stung + 20) away = dist2d(g.mo[k].pos, c);
  }
  snprintf(buf, sizeof(buf), "una scintilla da 4 m: punge dopo %d fotogrammi (%.1f, la riga %.1f), poi rimbalza via (dopo un terzo di secondo a %.1f m)", stung,
           (double)sting, (double)(MONS[MO_SCINTILLA].dmg * diff_dmg(g)), (double)away);
  EXPECT(stung >= 0 && fabsf(sting - MONS[MO_SCINTILLA].dmg * diff_dmg(g)) < 0.01f && away > 0.8f, buf);

  // Ten sparks round a hero struck down together by a bomb: nothing that hurts is left.
  start_mercurio(0, 1, "1");
  c = arena(9, 7);
  put(0, c);
  for (int n = 0; n < 10; ++n) {
    const int q = spawn_at(MO_SCINTILLA, c + dir_yaw(D_TWO_PI * (float)n / 10.0f) * (0.9f + 0.4f * (float)(n % 3)));
    if (q >= 0) g.mo[q].cd = 1000;
  }
  step();
  explode(g, c, 3.0f, 500.0f, 0, 2.0f, false);
  int left = 0;
  for (int q = 0; q < MAX_MONSTERS; ++q) left += g.mo[q].alive;
  float after = 0.0f;
  for (int f = 0; f < 90; ++f) {
    put(0, c);
    after += step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "dieci scintille attorno all'eroe abbattute da una bomba: ne restano %d, %d pozze o segni a terra, poi %.1f di danno", left,
           count_marks(MK_POOL) + count_marks(MK_LOB), (double)after);
  EXPECT(left == 0 && count_marks(MK_POOL) + count_marks(MK_LOB) == 0 && after == 0.0f, buf);
}

// --- 7) iron golem -------------------------------------------------------------------------------------------

// An iron golem 5 m from hero 0 (west of them; `dist` m if given), its fist at them. how 0: they stay; 1: they step out
// of the lane when it appears. The damage, the hits, the frames of the mark, whether the fist came back, the frames
// between the first two hits.
struct Punched { int marked, wind, hits; float dmg; bool back; int first, gap; };
static Punched fist_scene(int how, bool elite = false, float dist = 0.0f) {
  Punched o = { -1, 0, 0, 0.0f, false, -1, -1 };
  start_mercurio(2, 1, "0");
  const Vec3 c = arena(10, 5) - v3(3.0f, 0.0f, 0.0f);
  const Vec3 h = c + v3(dist > 0.0f ? dist : (elite ? 6.0f : 5.0f), 0.0f, 0.0f);
  put(0, h);
  const int k = elite ? elite_at(MO_GOLEM_FERRO, c) : spawn_at(MO_GOLEM_FERRO, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  bool flew = false;
  for (int f = 0; f < 420; ++f) {
    const bool aiming = m.state == GOLEM_AIM;
    if (!aiming && o.marked < 0) m.pos = c;
    if (how == 0 || o.marked < 0) put(0, h);
    if (aiming && o.marked < 0) {
      const Marker* mk = newest(MK_LANE);
      o.marked = f;
      o.wind = mk ? mk->fire_at : 0;
      if (how == 0) shot(elite ? "golem_rovente_pugno" : "golem_pugno");
    }
    g_pads[0].ly = how == 1 && o.marked >= 0 && f < o.marked + 30 ? 1.0f : 0.0f;
    const Hits hh = step_hits();
    if (hh.dmg[0] > 0.0f) {
      o.hits++;
      o.dmg += hh.dmg[0];
      if (o.first < 0) o.first = f;
      else if (o.gap < 0) o.gap = f - o.first;
    }
    for (int i = 0; i < MAX_SHOTS; ++i)
      if (g.sh[i].alive && g.sh[i].kind == SK_FIST) {
        flew = true;
        o.back |= g.sh[i].bounce == 1;
        if (how == 0 && !elite && g.sh[i].life == 20) shot("golem_pugno_vola");
      }
    if (flew && (m.state == GOLEM_REST || m.state == GOLEM_WALK) && !elite) break;
    if (elite && flew && m.el_act == EM_MOLTEN) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("7) golem di ferro: largo come il golem della Luna; la corsia del pugno segnata 0,7 s; il pugno va e torna: chi resta in mezzo e' colpito due "
          "volte, chi esce dalla corsia mai; chi lo tocca prende la meta' del danno; piu' golem: un pugno alla volta sullo stesso eroe") {
  EXPECT(MONS[MO_GOLEM_FERRO].r == MONS[MO_GOLEM].r, "il golem di ferro e' largo come il golem di regolite della Luna (0,48 m)");
  const Punched a = fist_scene(0);
  const float dmg = MONS[MO_GOLEM_FERRO].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 5 m: la corsia segnata %d fotogrammi prima; il pugno va e torna (%d): chi resta in mezzo prende %d colpi, %.1f (%.1f a colpo)",
           a.wind, a.back, a.hits, (double)a.dmg, (double)dmg);
  EXPECT(a.marked >= 0 && a.wind == GOLEM_AIM_T && a.back && a.hits == 2 && fabsf(a.dmg - 2.0f * dmg) < 0.01f, buf);
  const Punched l = fist_scene(1);
  snprintf(buf, sizeof(buf), "chi esce di lato dalla corsia: %d colpi", l.hits);
  EXPECT(l.marked >= 0 && l.hits == 0, buf);
  // The lane goes on FIST_BEYOND past the hero: hit on its way out, they have time to leave it before it comes back,
  // also at the end of its reach (8 m).
  const int least = (int)(2.0f * FIST_BEYOND / FIST_V * 60.0f) - 2;
  for (int d = 0; d < 2; ++d) {
    const Punched p = fist_scene(0, false, d ? 8.0f : 2.5f);
    snprintf(buf, sizeof(buf), "a %.1f m: chi resta prende %d colpi, il secondo %d fotogrammi dopo il primo (almeno %d per uscire dalla corsia)",
             d ? 8.0 : 2.5, p.hits, p.gap, least);
    EXPECT(p.hits == 2 && p.gap >= least, buf);
  }

  // Touching it: half its damage.
  start_mercurio(2, 1, "0");
  Vec3 c = arena(9, 7);
  int k = spawn_at(MO_GOLEM_FERRO, c + v3(0.9f, 0.0f, 0.0f));
  float touch = 0.0f;
  for (int f = 0; f < 10 && k >= 0; ++f) {
    put(0, c);
    g.mo[k].pos = c + v3(0.9f, 0.0f, 0.0f);
    touch += step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "chi lo tocca prende %.1f (meta' di %.1f)", (double)touch, (double)dmg);
  EXPECT(fabsf(touch - 0.5f * dmg) < 0.01f, buf);

  // Three golems round a hero standing still for 20 s: never two lanes of fists over them at once.
  start_mercurio(2, 1, "0");
  c = arena(12, 8);
  put(0, c);
  for (int n = 0; n < 3; ++n) spawn_at(MO_GOLEM_FERRO, c + dir_yaw(D_TWO_PI * (float)n / 3.0f) * 6.0f);
  int most = 0, hits = 0;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    if (step_hits().dmg[0] > 0.0f) hits++;
    most = lanes_on(0) > most ? lanes_on(0) : most;
  }
  snprintf(buf, sizeof(buf), "tre golem attorno a un eroe fermo, 20 s: %d colpi, al piu' %d corsie di pugni insieme su di lui", hits, most);
  EXPECT(hits >= 3 && most == 1, buf);
}

// --- 8) sun monitor ------------------------------------------------------------------------------------------

// The sun monitor's tail at hero 0, 2 m from it (east of them). how 0: they stay; 1: they walk out of the circle when
// it appears; 2: they jump just before the whip. The circle (its radius, how far from the monitor), its wind-up, the
// damage, how far the hero was swept.
struct Tailed { int marked, wind; float r, off, dmg, swept; };
static Tailed tail_scene(int how) {
  Tailed o = { -1, 0, 0.0f, 99.0f, 0.0f, 0.0f };
  start_mercurio(0, 1, "0");
  const Vec3 c = arena(9, 7), h = c - v3(2.0f, 0.0f, 0.0f);
  put(0, h);
  const int k = elite_at(MO_LUCERTOLA, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  memset(g_jump, 0, sizeof(g_jump));
  bool done = false;
  for (int f = 0; f < 300 && !done; ++f) {
    if (o.marked < 0) {
      m.pos = c;
      put(0, h);
    } else if (how == 0 && o.dmg == 0.0f) {
      put(0, h);                                          // (hit, they go where the tail sweeps them)
    }
    const Marker* mk = newest(MK_LOB);
    if (o.marked < 0 && mk && m.el_act == EM_TAIL_SPIN) {
      o.marked = f;
      o.wind = mk->life - 1;
      o.r = mk->r;
      o.off = dist2d(mk->pos, m.pos);
      if (how == 0) shot("varano_coda");
    }
    g_pads[0].lx = how == 1 && o.marked >= 0 && f < o.marked + 40 ? -1.0f : 0.0f;
    if (how == 2 && o.marked >= 0 && f == o.marked + TAIL_WIND - 8) jump(0);
    const Hits hh = how == 2 ? step_jump() : step_hits();
    if (o.marked >= 0) o.dmg += hh.dmg[0];
    done = o.marked >= 0 && m.el_act == EM_NONE;
  }
  for (int f = 0; f < 20; ++f) step_hits();
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  o.swept = dist2d(g.pl[0].pos, c);
  return o;
}

TEST_CASE("8) varano del sole: la lingua lunga (6 m) segnata un secondo, chi resta e' tirato di 1,8 m, chi esce no; la coda tutto attorno col cerchio "
          "segnato: chi resta e' colpito e spazzato via, chi esce o salta no; a meta' vita tre lucertole") {
  const Scene a = scene(0, MO_LUCERTOLA, true, v3(5.0f, 0.0f, 0.0f), MK_LANE, false, 0.0f, 0.0f, 0, 300, 90, "varano_lingua");
  const float dmg = a.k >= 0 ? g.mo[a.k].dmg : 0.0f;
  snprintf(buf, sizeof(buf), "a 5 m la lingua lunga: la corsia (%.1f m, mezza larghezza %.2f) segnata %d fotogrammi; colpito dopo %d (%.1f, %.1f), %d volte; "
           "tirato da 5 a %.1f m", (double)a.len, (double)a.r, a.wind, a.first_hit, (double)a.dmg, (double)dmg, a.hits, (double)a.end_d);
  EXPECT(a.mark_at >= 0 && a.wind == LONG_AIM_T && fabsf(a.r - LONG_HALF) < 0.01f && a.len > 5.0f && a.first_hit >= LONG_AIM_T && a.hits == 1 &&
             fabsf(a.dmg - dmg) < 0.01f && 5.0f - a.end_d > 1.6f && 5.0f - a.end_d < 1.95f && a.before == 0.0f,
         buf);
  const Scene b = scene(0, MO_LUCERTOLA, true, v3(5.0f, 0.0f, 0.0f), MK_LANE, true, 0.0f, 1.0f, 40, 300, 60);
  snprintf(buf, sizeof(buf), "vista la corsia l'eroe esce di lato: niente (%.1f)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f, buf);

  const Tailed t = tail_scene(0);
  snprintf(buf, sizeof(buf), "a 2 m la coda: il cerchio (%.1f m) attorno al varano (a %.2f m) segnato %d fotogrammi; chi resta prende %.1f ed e' spazzato a %.1f m",
           (double)t.r, (double)t.off, t.wind, (double)t.dmg, (double)t.swept);
  EXPECT(t.marked >= 0 && fabsf(t.r - TAIL_R) < 0.01f && t.off < 0.05f && t.wind >= TAIL_WIND && t.dmg > 0.0f && t.swept > 2.5f, buf);
  const Tailed e = tail_scene(1), j = tail_scene(2);
  snprintf(buf, sizeof(buf), "chi esce dal cerchio prende %.1f, chi salta quando frusta %.1f", (double)e.dmg, (double)j.dmg);
  EXPECT(e.marked >= 0 && e.dmg == 0.0f && j.marked >= 0 && j.dmg == 0.0f, buf);

  // At half health, once, three lizards.
  start_mercurio(0, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_LUCERTOLA, c + v3(6.0f, 0.0f, 0.0f));
  if (k >= 0) g.mo[k].hp = g.mo[k].hp_max * 0.49f;
  put(0, c);
  step_hits();
  const int first = count_summoned(MO_LUCERTOLA);
  step_hits();
  snprintf(buf, sizeof(buf), "a meta' vita chiama %d lucertole (poi non altre: %d)", first, count_summoned(MO_LUCERTOLA));
  EXPECT(k >= 0 && first == 3 && count_summoned(MO_LUCERTOLA) == 3, buf);
}

// --- 9) prism ------------------------------------------------------------------------------------------------

// The prism 8 m from hero 0 (west of them), with hero 1 between the middle beam and the next one (8.5 m, half a fan step
// round), its fan. With `flare` in the flare of the sun (the heroes are Lesto: the sun does not burn him). The lanes marked
// together, their wind-up, the damage to each.
struct Fanned { int lanes, wind; float dmg[2]; };
static Fanned fan_scene(bool flare) {
  Fanned o = { 0, 0, { 0.0f, 0.0f } };
  start_mercurio(1, 2, flare ? "44" : "01");
  const Vec3 c = arena(12, 8) - v3(4.0f, 0.0f, 0.0f);
  if (flare) flare_now(1000);
  const Vec3 h0 = c + v3(8.0f, 0.0f, 0.0f), h1 = c + dir_yaw(D_HALF_PI + PRISM_FAN_A * 0.5f) * 8.8f;
  put(0, h0);
  put(1, h1);
  const int k = elite_at(MO_CRISTALLO, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.el_swarm = 0;
  bool done = false;
  for (int f = 0; f < 300 && !done; ++f) {
    put(0, h0);
    put(1, h1);
    if (m.el_act == EM_NONE) m.pos = c;
    const Hits hh = step_hits();
    for (int j = 0; j < 2; ++j) o.dmg[j] += hh.dmg[j];
    if (m.el_act == EM_BEAM_FAN && o.lanes == 0) {
      o.lanes = count_marks(MK_LANE);
      const Marker* mk = newest(MK_LANE);
      o.wind = mk ? mk->fire_at : 0;
    }
    if (m.el_act == EM_BEAM_FAN && m.state == CRYSTAL_BEAM && m.windup - m.state_t == 2) shot(flare ? "prisma_ventaglio_vampata" : "prisma_ventaglio");
    done = o.lanes > 0 && m.el_act == EM_NONE;
  }
  return o;
}

// The prism 7 m from hero 0 (west of them), its turning beam. how 0: they stay; 1: they walk out of the sector (back,
// away from the prism) when it appears; 2: they jump when the beam is about to cross them. The sector (radius, half
// span, wind-up), the damage, the hits.
struct Swept { int marked, wind, hits; float r, half, dmg; };
static Swept sweep_scene(int how) {
  Swept o = { -1, 0, 0, 0.0f, 0.0f, 0.0f };
  start_mercurio(1, 1, "0");
  const Vec3 c = arena(13, 8) - v3(4.0f, 0.0f, 0.0f), h = c + v3(7.0f, 0.0f, 0.0f);
  put(0, h);
  const int k = elite_at(MO_CRISTALLO, c);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.el_swarm = 2;                                         // (its turning beam is its next attack)
  memset(g_jump, 0, sizeof(g_jump));
  bool done = false, jumped = false;
  for (int f = 0; f < 400 && !done; ++f) {
    if (m.el_act == EM_NONE) m.pos = c;
    if (o.marked < 0 || how == 0 || (how == 2 && !jumped)) put(0, h);
    const Marker* mk = newest(MK_SWEEP);
    if (o.marked < 0 && mk) {
      o.marked = f;
      o.wind = mk->fire_at;
      o.r = mk->r;
      o.half = mk->len;
    }
    if (how == 0 && o.marked >= 0 && m.state == CRYSTAL_SWEEP && m.windup - m.state_t == 30) shot("prisma_raggio_gira");
    g_pads[0].lx = how == 1 && o.marked >= 0 && f < o.marked + 70 ? 1.0f : 0.0f;
    if (how == 2 && !jumped && m.state == CRYSTAL_SWEEP && fabsf(d_wrap_pi(sweep_yaw(m) - D_HALF_PI)) < 0.25f) {
      jump(0);
      jumped = true;
    }
    const Hits hh = how == 2 ? step_jump() : step_hits();
    if (hh.dmg[0] > 0.0f && o.marked >= 0) {
      o.hits++;
      o.dmg += hh.dmg[0];
    }
    done = o.marked >= 0 && m.el_act == EM_NONE;
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  return o;
}

TEST_CASE("9) prisma: tre raggi a ventaglio (cinque nella vampata), ogni corsia segnata; chi resta in una e' colpito una volta, chi sta tra due no; ogni "
          "tre attacchi il raggio che gira piano col settore segnato davanti: chi resta e' colpito una volta, chi esce o salta no; scintille a 2/3 e 1/3") {
  const Fanned a = fan_scene(false), b = fan_scene(true);
  snprintf(buf, sizeof(buf), "il ventaglio: %d corsie segnate %d fotogrammi; nella vampata %d; l'eroe sulla corsia di mezzo prende %.1f (%.1f nella vampata), "
           "quello tra due raggi %.1f (%.1f)", a.lanes, a.wind, b.lanes, (double)a.dmg[0], (double)b.dmg[0], (double)a.dmg[1], (double)b.dmg[1]);
  EXPECT(a.lanes == 3 && b.lanes == 5 && a.wind == FAN_WIND && a.dmg[0] > 0.0f && b.dmg[0] > 0.0f && a.dmg[1] == 0.0f && b.dmg[1] == 0.0f, buf);
  EXPECT(fabsf(SWEEP_HALF - venere::FIRE_BREATH_HALF) < 1e-6f, "il settore del raggio che gira ha l'ampiezza di un soffio di Venere (si disegna con il suo segno)");
  const Swept s = sweep_scene(0);
  snprintf(buf, sizeof(buf), "il raggio che gira: il settore (%.1f m, mezza ampiezza %.2f) segnato %d fotogrammi prima; chi resta e' colpito %d volte (%.1f)",
           (double)s.r, (double)s.half, s.wind, s.hits, (double)s.dmg);
  EXPECT(s.marked >= 0 && fabsf(s.r - SWEEP_LEN) < 0.01f && fabsf(s.half - SWEEP_HALF) < 0.01f && s.wind == SWEEP_WIND && s.hits == 1 && s.dmg > 0.0f, buf);
  const Swept l = sweep_scene(1), j = sweep_scene(2);
  snprintf(buf, sizeof(buf), "chi esce dal settore prende %.1f, chi salta il raggio quando arriva %.1f", (double)l.dmg, (double)j.dmg);
  EXPECT(l.marked >= 0 && l.dmg == 0.0f && j.marked >= 0 && j.dmg == 0.0f, buf);

  // The sparks: four round it under 2/3, four more under 1/3.
  start_mercurio(1, 1, "0");
  const Vec3 c = arena(9, 7);
  const int k = elite_at(MO_CRISTALLO, c + v3(6.0f, 0.0f, 0.0f));
  put(0, c);
  int at[3] = { 0, 0, 0 };
  if (k >= 0) {
    step_hits();
    at[0] = count_summoned(MO_SCINTILLA);
    g.mo[k].hp = g.mo[k].hp_max * 0.6f;
    step_hits();
    at[1] = count_summoned(MO_SCINTILLA);
    g.mo[k].hp = g.mo[k].hp_max * 0.3f;
    step_hits();
    at[2] = count_summoned(MO_SCINTILLA);
  }
  snprintf(buf, sizeof(buf), "scintille chiamate: %d con tutta la vita, %d sotto i 2/3, %d sotto 1/3", at[0], at[1], at[2]);
  EXPECT(k >= 0 && at[0] == 0 && at[1] == 4 && at[2] == 8, buf);
}

// --- 10) glowing golem ---------------------------------------------------------------------------------------

TEST_CASE("10) golem rovente: due pugni a razzo di fila, ogni corsia segnata prima; poi si arroventa e per 4 s dove pesta lascia pozze di ferro fuso "
          "(3 s), mai sotto un eroe; chiama un golem di ferro a 2/3 e uno a 1/3") {
  // Its two fists at hero 0 6 m away, who stays: two lanes, each marked before its fist.
  start_mercurio(2, 1, "0");
  Vec3 c = arena(12, 7) - v3(3.0f, 0.0f, 0.0f);
  const Vec3 h = c + v3(6.0f, 0.0f, 0.0f);
  put(0, h);
  int k = elite_at(MO_GOLEM_FERRO, c);
  int lanes = 0, launched = 0, early = 0, hits = 0, pools = 0, under = 0, longest = 0;
  bool molten = false;
  float worst = 99.0f;
  for (int f = 0; f < 900 && k >= 0; ++f) {
    Monster& m = g.mo[k];
    if (!molten) put(0, h);
    const int before = g_snd[SND_FIST_LAUNCH];
    // The lane of every fist launched now must be on the ground since its wind-up: a lane at least GOLEM_AIM_T or FIST2_AIM_T old.
    const Hits hh = step_hits();
    if (g_snd[SND_FIST_LAUNCH] > before) {
      launched++;
      const Marker* mk = newest(MK_LANE);
      if (!mk || mk->t < FIST2_AIM_T - 1) early++;
    }
    for (int i = 0; i < MAX_MARKERS; ++i) {
      const Marker& mk = g.mk[i];
      if (!mk.alive) continue;
      if (mk.kind == MK_LANE && mk.t == 1) lanes++;
      if (mk.kind == MK_POOL && mk.pool == POOL_IRON) {
        if (mk.t == 1) {
          pools++;
          for (int j = 0; j < MAX_PLAYERS; ++j)
            if (g.pl[j].active) {
              worst = fminf(worst, dist2d(g.pl[j].pos, mk.pos) - mk.r);
              under += dist2d(g.pl[j].pos, mk.pos) <= mk.r;
            }
        }
        longest = mk.life > longest ? mk.life : longest;
      }
    }
    if (hh.dmg[0] > 0.0f && !molten) hits++;
    if (m.el_act == EM_MOLTEN && !molten) {
      molten = true;
      shot("golem_rovente_arroventato");
    }
    // In its molten walk the hero walks away round it, staying near: the pools stay behind it.
    if (molten) {
      const Vec3 d = g.pl[0].pos - m.pos;
      const float l = sqrtf(d.x * d.x + d.z * d.z);
      if (l > 1e-3f) {
        g_pads[0].lx = -d.z / l * 0.8f + (l < 3.0f ? d.x / l * 0.6f : 0.0f);
        g_pads[0].ly = d.x / l * 0.8f + (l < 3.0f ? d.z / l * 0.6f : 0.0f);
      }
      if (m.el_act == EM_MOLTEN && m.el_t == MOLTEN_T / 2) shot("golem_rovente_pozze");
    }
    if (molten && m.el_act == EM_NONE) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "a 6 m: %d corsie segnate per %d pugni (%d senza la corsia gia' segnata), l'eroe fermo colpito %d volte; poi arroventato (%d): %d "
           "pozze di ferro fuso di %.1f s, nessuna sotto un eroe (%d; la piu' vicina a %.2f m dal suo bordo)", lanes, launched, early, hits, molten, pools,
           (double)longest / 60.0, under, (double)worst);
  EXPECT(k >= 0 && lanes == 2 && launched == 2 && early == 0 && hits >= 2 && molten && pools >= 3 && longest == IRON_POOL_T && under == 0, buf);

  // The iron golems it calls: one at 2/3, one at 1/3.
  start_mercurio(2, 1, "0");
  c = arena(9, 7);
  put(0, c + v3(-8.0f, 0.0f, 0.0f));
  k = elite_at(MO_GOLEM_FERRO, c + v3(6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.7f, 0.6f, 0.3f };
  for (int s = 0; s < 3 && k >= 0; ++s) {
    g.mo[k].hp = g.mo[k].hp_max * HP[s];
    step();
    n[s] = count_summoned(MO_GOLEM_FERRO);
  }
  snprintf(buf, sizeof(buf), "golem di ferro chiamati: a 70%% della vita %d, a 60%% %d, a 30%% %d", n[0], n[1], n[2]);
  EXPECT(k >= 0 && n[0] == 0 && n[1] == 1 && n[2] == 2, buf);
}

// --- 11) mini-bosses reach every cell ----------------------------------------------------------------------

TEST_CASE("11) mini-boss a piedi: dovunque stia fermo un eroe nell'ultima zona delle mappe di Mercurio, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_mercurio(map, 1, "1");                // (Mochi: the toughest)
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    if (!in || type < 0 || MONS[type].flying) {
      snprintf(buf, sizeof(buf), "%s: il mini-boss (%s) vola: arriva dappertutto", g.L.name, type >= 0 ? MONS[type].elite_name : "nessuno");
      EXPECT(in && type >= 0 && MONS[type].flying, buf);
      continue;
    }
    // Every cell one walks on at ground level, the hero standing in its middle: the mini-boss comes from where it arrives
    // (the spawn point farthest from the hero) and hits.
    int cells_n = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    // (CELLA=x,z: only that cell, 1-based as printed, with the mini-boss every half second; TRACCIA_CELLE: the cells missed)
    int only_x = -1, only_z = -1;
    if (getenv("CELLA")) sscanf(getenv("CELLA"), "%d,%d", &only_x, &only_z);
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        if (only_x > 0 && (cx + 1 != only_x || cz + 1 != only_z)) continue;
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
          const Monster& e = g.mo[k];
          if (only_x > 0 && f % 30 == 0)
            printf("    f%4d %.1f %.1f (eroe %.1f %.1f, a %.1f m) st %d act %d cd %d los %d vede %d bloccato %d\n", f, (double)e.pos.x, (double)e.pos.z,
                   (double)p.x, (double)p.z, (double)dist2d(e.pos, p), e.state, e.el_act, e.cd, e.los,
                   !level_blocked(&g.L, player_chest(g.pl[0]), monster_center(e)), e.strafe_t);
        }
        cells_n++;
        frames += f;
        if (!hit) {
          if (!missed) { bx = cx; bz = cz; }
          if (getenv("TRACCIA_CELLE")) printf("    mancata: colonna %d, riga %d\n", cx + 1, cz + 1);
          missed++;
        }
        if (f > slowest) slowest = f;
      }
    if (only_x > 0) continue;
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

TEST_CASE("12) quanti triangoli: ogni mostro di Mercurio tra 400 e 1000 in ogni posa (anche la scintilla), i mini-boss con corona e finiture al piu' 350 "
          "in piu'") {
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_MERCURIO) continue;
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(type)) continue;
      start_mercurio(type == MO_CRISTALLO ? 1 : (type == MO_GOLEM_FERRO ? 2 : 0), 1, "0");
      const Vec3 c = arena(10, 7);
      put(0, c + v3(3.0f, 0.0f, 0.0f));
      const int k = elite ? elite_at(type, c) : spawn_at(type, c);
      for (int f = 0; f < 1200 && k >= 0; ++f) {
        put(0, c + v3(f < 600 ? 3.0f : 7.0f, 0.0f, 0.0f));   // (near and far: every move)
        if (elite && f == 900) g.mo[k].hp = g.mo[k].hp_max * 0.6f;
        if (f == 300) flare_now(600);
        step_hits();
        if (f % 3) continue;
        const int with = frame_tris();
        g.mo[k].alive = false;
        const int without = frame_tris();
        g.mo[k].alive = true;
        most[elite] = with - without > most[elite] ? with - without : most[elite];
        least[elite] = with - without < least[elite] ? with - without : least[elite];
      }
    }
    const bool elite = monster_elite_ok(type);
    snprintf(buf, sizeof(buf), "%s: da %d a %d triangoli", MONS[type].name, least[0], most[0]);
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "; il suo mini-boss da %d a %d", least[1], most[1]);
    EXPECT(least[0] >= 400 && most[0] <= 1000 && (!elite || most[1] <= most[0] + 350), buf);   // (the crown alone is about 180)
  }
}

// --- 13) pictures ------------------------------------------------------------------------------------------

// A free spot of the current zone (no obstacle or crack within r) as near as possible to the middle of the zone, for the
// pictures on the maps as they are.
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
  if (MONS[type].flying) m.fly = elite ? 1.45f : SPARK_HOVER;
  return &m;
}

// The sheets of the poses (with --immagini): every monster of Mercury and its mini-boss, near, in what it does; then the
// beam, the fist and the sparks over the grey of the map, in the sun and in the shade, from the camera of the game (they
// must read on the small screen).
static void pose_sheets(void) {
  start_mercurio(0, 2, "01");
  Vec3 c;
  if (!open_spot(3.0f, &c)) return;
  const float face = 0.0f;                               // (towards the camera)
  Monster* m;
  // Lizards: running (two steps), still with its head up, the lane of the tongue (its mouth opening), the tongue out.
  quiet();
  put(0, c + v3(-1.0f, 0.0f, 3.5f));
  put(1, c + v3(1.0f, 0.0f, 3.5f));
  g.tick = 1000;
  if ((m = pose_at(MO_LUCERTOLA, false, c + v3(-2.4f, 0.0f, -1.0f), face + 0.6f))) {
    m->phase = 0.4f;
    m->vx = 3.0f;
  }
  if ((m = pose_at(MO_LUCERTOLA, false, c + v3(-0.8f, 0.0f, -1.0f), face - 0.4f))) {
    m->state = LIZARD_PAUSE;
    m->windup = 20;
    m->state_t = 10;
  }
  if ((m = pose_at(MO_LUCERTOLA, false, c + v3(0.8f, 0.0f, -1.0f), face))) {
    m->state = LIZARD_AIM;
    m->windup = LIZARD_AIM_T;
    m->state_t = 6;
    m->el_yaw = face;
  }
  if ((m = pose_at(MO_LUCERTOLA, false, c + v3(2.4f, 0.0f, -1.0f), face))) {
    m->state = LIZARD_PULL;
    m->windup = 12;
    m->state_t = 10;
    m->el_yaw = face;
    m->el_len = TONGUE_LEN;
    m->el_run = 2.4f;
  }
  closeup("posa_lucertole", c + v3(0.0f, 0.0f, -1.0f), 6.0f);
  closeup("posa_lucertole_alta", c + v3(0.0f, 0.0f, -1.0f), 6.0f, 1.25f);
  quiet();
  if ((m = pose_at(MO_LUCERTOLA, true, c + v3(-3.0f, 0.0f, -1.0f), face + 0.5f))) m->phase = 0.4f;
  if ((m = pose_at(MO_LUCERTOLA, true, c + v3(0.4f, 0.0f, -1.0f), face))) {
    m->el_act = EM_LONG_TONGUE;
    m->state = LIZARD_PULL;
    m->windup = 18;
    m->state_t = 16;
    m->el_yaw = face;
    m->el_len = LONG_TONGUE;
    m->el_run = 3.5f;
  }
  if ((m = pose_at(MO_LUCERTOLA, true, c + v3(3.6f, 0.0f, -1.0f), face))) {
    m->el_act = EM_TAIL_SPIN;
    m->state = LIZARD_TAIL;
    m->windup = TAIL_WIND + TAIL_SWEEP;
    m->state_t = TAIL_SWEEP - 4;
  }
  closeup("posa_varano", c + v3(0.3f, 0.0f, -1.0f), 9.0f);
  // Crystals: gliding, charging, the beam; the prism keeping, charging its fan, turning its beam.
  quiet();
  if ((m = pose_at(MO_CRISTALLO, false, c + v3(-2.0f, 0.0f, -1.0f), face + 0.4f))) m->phase = 0.6f;
  if ((m = pose_at(MO_CRISTALLO, false, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->state = CRYSTAL_CHARGE;
    m->windup = CRYSTAL_CHARGE_T;
    m->state_t = 10;
    m->el_yaw = face;
    m->el_len = BEAM_LEN;
  }
  if ((m = pose_at(MO_CRISTALLO, false, c + v3(2.0f, 0.0f, -1.0f), face - 0.4f))) {
    m->state = CRYSTAL_BEAM;
    m->windup = 30;
    m->state_t = 27;
    m->el_yaw = face - 0.4f;
    m->el_len = BEAM_LEN;
  }
  closeup("posa_cristalli", c + v3(0.0f, 0.0f, -1.0f), 6.5f);
  quiet();
  if ((m = pose_at(MO_CRISTALLO, true, c + v3(-3.4f, 0.0f, -1.0f), face + 0.3f))) m->phase = 0.6f;
  if ((m = pose_at(MO_CRISTALLO, true, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->el_act = EM_BEAM_FAN;
    m->state = CRYSTAL_CHARGE;
    m->windup = FAN_WIND;
    m->state_t = 12;
    m->el_yaw = face;
    m->el_run = 3.0f;
  }
  if ((m = pose_at(MO_CRISTALLO, true, c + v3(3.4f, 0.0f, -1.0f), face))) {
    m->el_act = EM_BEAM_SWEEP;
    m->state = CRYSTAL_SWEEP;
    m->windup = SWEEP_T;
    m->state_t = SWEEP_T / 2;
    m->el_yaw = face;
    m->strafe = 1.0f;
  }
  closeup("posa_prisma", c + v3(0.0f, 0.0f, -1.0f), 10.0f);
  // Sparks: flying (their streak grown), one just stung (it has just bounced off the hero: its streak short).
  quiet();
  for (int j = 0; j < 4; ++j)
    if ((m = pose_at(MO_SCINTILLA, false, c + v3(-1.5f + 1.0f * (float)j, 0.0f, -1.0f), face + 1.3f - 0.9f * (float)j))) {
      m->state = SPARK_FLY;
      m->cdx = d_sin(m->yaw);
      m->cdz = d_cos(m->yaw);
      m->fly = SPARK_HOVER + 0.1f * (float)j;
      m->cd = j == 3 ? 30 : 0;
      m->strafe_t = j == 3 ? 0 : 30;
    }
  closeup("posa_scintille", c + v3(0.0f, 0.4f, -1.0f), 4.5f);
  // Iron golems: walking, the arm drawn back, the fist flying; the glowing golem walking, glowing, molten.
  quiet();
  if ((m = pose_at(MO_GOLEM_FERRO, false, c + v3(-2.6f, 0.0f, -1.0f), face + 0.5f))) {
    m->phase = 0.7f;
    m->vx = 1.0f;
  }
  if ((m = pose_at(MO_GOLEM_FERRO, false, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->state = GOLEM_AIM;
    m->windup = GOLEM_AIM_T;
    m->state_t = 10;
    m->el_yaw = face;
  }
  if ((m = pose_at(MO_GOLEM_FERRO, false, c + v3(2.6f, 0.0f, -1.0f), face - 0.5f))) {
    m->state = GOLEM_FIST;
    m->windup = 60;
    m->state_t = 40;
    m->el_yaw = face - 0.5f;
    fist_new(g, -1, m->pos + dir_yaw(m->el_yaw) * 0.25f + v3(0.0f, FIST_Y, 0.0f), m->el_yaw, 3.0f, FIST_V, 1.0f);
    for (int i = 0; i < 10; ++i)
      for (int s = 0; s < MAX_SHOTS; ++s)
        if (g.sh[s].alive && g.sh[s].kind == SK_FIST) SHOTS[SK_FIST].update(g, g.sh[s], s);
  }
  closeup("posa_golem", c + v3(0.0f, 0.0f, -1.0f), 7.5f);
  quiet();
  if ((m = pose_at(MO_GOLEM_FERRO, true, c + v3(-3.6f, 0.0f, -1.0f), face + 0.4f))) m->phase = 0.7f;
  if ((m = pose_at(MO_GOLEM_FERRO, true, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->el_act = EM_MOLTEN;
    m->state = GOLEM_GLOW;
    m->windup = MOLTEN_WIND;
    m->state_t = 10;
  }
  if ((m = pose_at(MO_GOLEM_FERRO, true, c + v3(3.6f, 0.0f, -1.0f), face))) {
    m->el_act = EM_MOLTEN;
    m->state = GOLEM_WALK;
    m->el_t = 60;
    m->phase = 1.2f;
    pool_new(g, m->pos + v3(0.0f, 0.0f, -1.2f), IRON_R, IRON_POOL_T, POOL_IRON);
  }
  closeup("posa_golem_rovente", c + v3(0.0f, 0.0f, -1.0f), 11.0f);
  // The beam, the fist and the sparks from the camera of the game, on the grey of the map, without and with the sun (the
  // heroes in the shade, the beam in the sun).
  for (int sun = 0; sun < 2; ++sun) {
    quiet();
    calm();
    put(0, c + v3(-1.5f, 0.0f, 2.5f));
    put(1, c + v3(1.5f, 0.0f, 2.5f));
    if (sun) flare_now(600);
    if ((m = pose_at(MO_CRISTALLO, false, c + v3(-4.0f, 0.0f, -2.0f), D_HALF_PI))) {
      m->state = CRYSTAL_BEAM;
      m->windup = 30;
      m->state_t = 28;
      m->el_yaw = D_HALF_PI;
      m->el_len = mon::beam_len(g, m->pos, m->el_yaw, BEAM_LEN, BEAM_Y);
    }
    if ((m = pose_at(MO_GOLEM_FERRO, false, c + v3(4.0f, 0.0f, 0.5f), -D_HALF_PI))) {
      m->state = GOLEM_FIST;
      m->windup = 60;
      m->state_t = 40;
      m->el_yaw = -D_HALF_PI;
      fist_new(g, -1, m->pos + dir_yaw(m->el_yaw) * 0.25f + v3(0.0f, FIST_Y, 0.0f), m->el_yaw, 4.0f, FIST_V, 1.0f);
      for (int i = 0; i < 12; ++i)
        for (int s = 0; s < MAX_SHOTS; ++s)
          if (g.sh[s].alive && g.sh[s].kind == SK_FIST) SHOTS[SK_FIST].update(g, g.sh[s], s);
    }
    static const float SPARK_AT[3][2] = { { -2.2f, -0.5f }, { 0.2f, -0.8f }, { 2.3f, -0.4f } };   // (clear of the heroes' bars)
    for (int j = 0; j < 3; ++j)
      if ((m = pose_at(MO_SCINTILLA, false, c + v3(SPARK_AT[j][0], 0.0f, SPARK_AT[j][1]), 0.7f * (float)j))) {
        m->state = SPARK_FLY;
        m->cdx = d_sin(m->yaw);
        m->cdz = d_cos(m->yaw);
        m->strafe_t = 4 * j;                             // (its streak: just bounced, growing, grown)
        m->cd = 0;                                       // (not just after a sting)
      }
    shot(sun ? "leggibili_gioco_vampata" : "leggibili_gioco");
    closeup(sun ? "leggibili_vicino_vampata" : "leggibili_vicino", c, 7.0f);
  }
  calm();
}

TEST_CASE("13) (con --immagini) tutti i mostri di Mercurio insieme sulle tre mappe, anche nella vampata; le pose da vicino") {
  if (!g_shots) return;
  pose_sheets();
  for (int map = 0; map < 3; ++map) {
    // The four, then the three mini-bosses, standing in a row in front of the heroes.
    start_mercurio(map, 2, "01");
    Vec3 c;
    if (!open_spot(3.0f, &c)) continue;
    char name[64];
    for (int pass = 0; pass < 2; ++pass) {
      quiet();
      put(0, c + v3(-1.2f, 0.0f, 2.8f));
      put(1, c + v3(1.2f, 0.0f, 2.8f));
      static const int KIND[4] = { MO_LUCERTOLA, MO_CRISTALLO, MO_SCINTILLA, MO_GOLEM_FERRO };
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
      snprintf(name, sizeof(name), "%s_mercurio%d", pass == 0 ? "famiglia" : "mini_boss", map + 1);
      shot(name);
    }
    // The mini-boss of the map in action, with a flare of the sun: half a minute, a picture every five seconds.
    bool in = true;
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.sun_next = 200;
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
        snprintf(name, sizeof(name), "minibossmercurio%d_%02d", map + 1, f / 300);
        shot(name);
      }
    }
  }
}

// --- 14) and 15) the automatic players ------------------------------------------------------------------------

// A whole map played by n automatic players from its start (a new game: heroes of level 1; the cards on, as in the
// game), until it is completed or `limit` frames: how long, falls, zones replayed, maps restarted from the start, and
// how long its mini-boss lasted, from its arrival to its defeat (the last time it came; -1: it never came), and the sparks
// wedged somewhere (within a metre for three seconds: how many times, the cell of the last one, -1 none). With
// TRACCIA_DANNI every hit they take, with who is around; with TRACCIA_ZONE when each zone, its task and its mini-boss
// start and end; with TRACCIA_MB the mini-boss every half second; with SOLE=0 no sun.
struct MapRun { bool won; int frames, deaths, wipes, restarts, mb_frames, wedged, wx, wz; };
static MapRun map_run(int idx, int n, const char* chars, int limit) {
  MapRun r = { false, 0, 0, 0, 0, -1, 0, -1, -1 };
  int mb_from = -1;
  Vec3 anchor[MAX_MONSTERS];
  int still[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    anchor[k] = v3(0.0f, 0.0f, 0.0f);
    still[k] = 0;
  }
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  const bool trace = getenv("TRACCIA_DANNI") != 0;
  const bool no_sun = getenv("SOLE") && !strcmp(getenv("SOLE"), "0");
  const bool zones = getenv("TRACCIA_ZONE") != 0, deaths = getenv("TRACCIA_MORTI") != 0;
  int zone = -1, phase = -1, boss = -1, flare_frames = 0;
  int born[MAX_MONSTERS];
  bool was[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    born[k] = 0;
    was[k] = false;
  }
  for (int f = 0; f < limit; ++f) {
    if (deaths)
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive && !was[k]) born[k] = f;
        if (!m.alive && was[k]) printf("    f%6d z%d %s%s caduto dopo %.1f s\n", f, g.zone + 1, MONS[m.type].word, m.elite ? "*" : "", (double)(f - born[k]) / 60.0);
        was[k] = m.alive;
      }
    if (no_sun) calm();
    if (zones && (g.zone != zone || g.phase != phase || (miniboss_find(g) >= 0) != (boss >= 0))) {
      printf("    f%6d zona %d fase %d mini-boss %s, vampata finora %d fotogrammi, vita %.0f\n", f, g.zone + 1, g.phase,
             miniboss_find(g) >= 0 ? "si" : "no", flare_frames, (double)g.pl[0].hp);
      zone = g.zone;
      phase = g.phase;
      boss = miniboss_find(g);
    }
    if (sun_on(g)) flare_frames++;
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    float hp0[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp0[i] = g.pl[i].hp;
    game_update(g, pads);
    for (int i = 0; trace && i < n; ++i) {
      const Player& p = g.pl[i];
      if (!(p.hp < hp0[i] - 0.01f)) continue;
      int hx = -1, hz = -1;
      level_cell(&g.L, p.pos.x, p.pos.z, &hx, &hz);
      printf("    f%6d z%d G%d %3.0f->%3.0f%s%s (casella %d,%d) |", f, g.zone + 1, i + 1, (double)hp0[i], (double)p.hp, p.alive ? "" : " GIU'",
             p.hot != HOT_NONE ? " brucia" : "", hx, hz);
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive && dist2d(m.pos, p.pos) <= 8.0f)
          printf(" %s%s s%d a%d %.1f", MONS[m.type].word, m.elite ? "*" : "", m.state, m.el_act, (double)dist2d(m.pos, p.pos));
      }
      printf("%s\n", sun_on(g) ? " | vampata" : "");
    }
    const bool mb = miniboss_find(g) >= 0;
    if (mb && getenv("TRACCIA_MB") && f % 30 == 0) {
      const Monster& e = g.mo[miniboss_find(g)];
      printf("    f%6d MB hp %4.0f/%4.0f st%2d act%2d cd%3d elcd%3d |", f, (double)e.hp, (double)e.hp_max, e.state, e.el_act, e.cd, e.el_cd);
      for (int i = 0; i < n; ++i) {
        const bool los = !level_blocked(&g.L, player_chest(g.pl[i]), e.pos + v3(0.0f, 0.6f, 0.0f));
        printf(" G%d %.1f%s %s", i + 1, (double)dist2d(e.pos, g.pl[i].pos), g.pl[i].alive ? "" : "x", los ? "vede" : "NO");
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
    for (int k = 0; k < MAX_MONSTERS; ++k) {             // a spark that stays within a metre for three seconds: wedged
      const Monster& m = g.mo[k];
      if (!m.alive || m.type != MO_SCINTILLA || m.rise > 0 || dist2d(m.pos, anchor[k]) > 1.0f) {
        anchor[k] = m.pos;
        still[k] = 0;
        continue;
      }
      if (++still[k] != 180) continue;
      r.wedged++;
      level_cell(&g.L, m.pos.x, m.pos.z, &r.wx, &r.wz);
      if (zones)
        printf("    f%6d z%d scintilla ferma alla casella %d,%d (a %.2f %.2f, verso %.2f %.2f, in alto %.2f, dall'ultimo rimbalzo %d; G1 a %.1f %.1f)\n", f,
               g.zone + 1, r.wx, r.wz, (double)m.pos.x, (double)m.pos.z, (double)m.cdx, (double)m.cdz, (double)m.fly, m.strafe_t, (double)g.pl[0].pos.x,
               (double)g.pl[0].pos.z);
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

TEST_CASE("14) i giocatori automatici battono i mini-boss di Mercurio, in due, con il sole") {
  for (int map = 0; map < 3; ++map) {
    save_slot_new(0);
    bool in = start_mercurio(map, 2, "02");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.sun_next = 600;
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

TEST_CASE("15) i giocatori automatici finiscono le tre mappe di Mercurio in 1, 2 e 4, anche con Lesto, senza cadere mai tutti insieme (le durate accanto a "
          "quelle di Venere, mini-boss compresi)") {
  static const char* const CH[2][3] = { { "0", "01", "0123" }, { "4", "40", "4012" } };
  static const int N[3] = { 1, 2, 4 };
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps: also when this case runs alone)
  int ven[2] = { 1 << 30, 0 }, ven_mb[2] = { 1 << 30, 0 };
  for (int i = 0; i < maps_count(); ++i) {                // Venus, measured in the same way: for the comparison
    if (maps_world(i) != WORLD_VENERE || maps_is_boss(i)) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[0][p], 40000);
      ven[0] = r.frames < ven[0] ? r.frames : ven[0];
      ven[1] = r.frames > ven[1] ? r.frames : ven[1];
      ven_mb[0] = r.mb_frames < ven_mb[0] ? r.mb_frames : ven_mb[0];
      ven_mb[1] = r.mb_frames > ven_mb[1] ? r.mb_frames : ven_mb[1];
    }
  }
  for (int lesto = 0; lesto < 2; ++lesto)
    for (int k = 0; k < 3; ++k)
      for (int p = 0; p < 3; ++p) {
        const MapRun r = map_run(mercurio_map(k), N[p], CH[lesto][p], 40000);
        snprintf(buf, sizeof(buf), "%s con %d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti; Venere da %.1f a %.1f), cadute %d, zone rifatte %d, "
                 "mappe da capo %d; il mini-boss %.0f s (Venere da %.0f a %.0f); scintille ferme %d", g.L.name, N[p], CH[lesto][p], r.won ? "finita" : "NON finita",
                 r.frames, (double)r.frames / 3600.0, (double)ven[0] / 3600.0, (double)ven[1] / 3600.0, r.deaths, r.wipes, r.restarts,
                 (double)r.mb_frames / 60.0, (double)ven_mb[0] / 60.0, (double)ven_mb[1] / 60.0, r.wedged);
        // (1.0: alone and at level 1, with the blows of the third planet's worth more, a zone or two may be played again; never the map)
        EXPECT(r.won && r.wipes <= (N[p] == 1 ? 2 : 0) && r.restarts == 0 && r.frames < 24000 && r.mb_frames > 0 && r.wedged == 0, buf);
      }
  game_set_cards_enabled(g, false);
}

// --- 16) the pushes never into a crack or a pool -------------------------------------------------------------

// Hero 0 at the middle of a stretch of bare ground with a crack from `edge` metres east of it (whole cells: `edge` a cell
// boundary), or none (edge 0); nothing pushes them but what the scene does. Where the crack begins (x).
static float crack_east(int map, float edge) {
  start_mercurio(map, 1, "0");
  const Vec3 c = arena(10, 7);
  if (edge > 0.0f) cells(c.x + edge + 0.01f, c.z - 6.0f, c.x + edge + 3.0f, c.z + 6.0f, C_PIT);
  put(0, c);
  return c.x + edge;
}

// Frames of the next n in which hero 0 is over the crack (or down), with what the scene does each frame in between; their
// farthest x.
struct Pushed { int over; float far_x; };
static Pushed watch_crack(int n, Monster* m) {
  Pushed o = { 0, -1e30f };
  for (int f = 0; f < n; ++f) {
    if (m) {
      m->cd = 10000;                                    // (no move, no touch: only its body)
      m->el_cd = 10000;
    }
    step_hits();
    o.over += level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive || g.pl[0].hp < g.pl[0].hp_max * 0.5f;
    o.far_x = fmaxf(o.far_x, g.pl[0].pos.x);
  }
  return o;
}

TEST_CASE("16) le spinte mai in una crepa ne' in una pozza: la coda del varano, il pugno a razzo, il raggio, il corpo di un mini-boss che spinge un eroe "
          "fermo si fermano sul bordo; senza crepa spingono come prima") {
  // The tail of the sun monitor from the west, the crack 0.5 m east of the hero: swept to its edge, never in.
  for (int k = 0; k < 2; ++k) {
    const float cx = crack_east(0, k == 0 ? 0.5f : 0.0f);
    const Vec3 c = g.pl[0].pos;
    const int e = elite_at(MO_LUCERTOLA, c - v3(1.9f, 0.0f, 0.0f));
    bool tailed = false;
    Pushed p = { 0, -1e30f };
    for (int f = 0; f < 240 && e >= 0; ++f) {
      if (!tailed) {
        put(0, c);
        g.mo[e].pos = c - v3(1.9f, 0.0f, 0.0f);
      }
      if (g.mo[e].el_act == EM_TAIL_SPIN && g.mo[e].windup - g.mo[e].state_t >= TAIL_WIND) tailed = true;
      const Pushed s = watch_crack(1, 0);
      p.over += s.over;
      p.far_x = fmaxf(p.far_x, s.far_x);
      if (tailed && g.mo[e].el_act == EM_NONE) break;
    }
    snprintf(buf, sizeof(buf), "%s: la coda del varano spazza l'eroe (%d) fino a %.2f m%s, sopra la crepa %d fotogrammi", k == 0 ? "con la crepa a 0,5 m" : "senza crepa",
             tailed, (double)(p.far_x - c.x), k == 0 ? " (il bordo a 0,5 m)" : "", p.over);
    EXPECT(tailed && p.over == 0 && (k == 0 ? p.far_x < cx && p.far_x - c.x > 0.1f : p.far_x - c.x > 0.7f), buf);
  }
  // A fist from the west along the lane, the hero 0.3 m to the side (+z) with a crack from 0.5 m on that side: pushed
  // aside up to the edge, never into it.
  for (int k = 0; k < 2; ++k) {
    start_mercurio(2, 1, "0");
    const Vec3 c = arena(12, 8);
    if (k == 0) cells(c.x - 8.0f, c.z + 0.51f, c.x + 8.0f, c.z + 3.0f, C_PIT);
    const Vec3 h = c + v3(0.0f, 0.0f, 0.3f);
    const int t = spawn_at(MO_GOLEM_FERRO, c - v3(5.0f, 0.0f, 0.0f));
    bool hit = false;
    int over = 0;
    float side = 0.0f;
    for (int f = 0; f < 400 && t >= 0; ++f) {
      if (!hit) put(0, h);
      g.mo[t].pos = c - v3(5.0f, 0.0f, 0.0f);
      if (g.mo[t].state == GOLEM_AIM) g.mo[t].el_yaw = D_HALF_PI;
      const Hits hh = step_hits();
      hit |= hh.dmg[0] > 0.0f;
      if (hit) {
        side = fmaxf(side, g.pl[0].pos.z - c.z);
        over += level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
      }
      if (hit && g.mo[t].state == GOLEM_REST) break;
    }
    snprintf(buf, sizeof(buf), "%s: il pugno colpisce l'eroe a lato della corsia (%d) e lo spinge fino a %.2f m, sopra la crepa %d fotogrammi",
             k == 0 ? "con la crepa da 0,5 m" : "senza crepa", hit, (double)side, over);
    EXPECT(hit && over == 0 && (k == 0 ? side < 0.51f : side > 0.8f), buf);
  }
  // The beam of a crystal pushes along its lane: towards a crack 1 m beyond the hero, it stops at the edge.
  {
    start_mercurio(1, 1, "0");
    const Vec3 c = arena(12, 6) - v3(4.0f, 0.0f, 0.0f);
    const Vec3 h = c + v3(7.0f, 0.0f, 0.0f);
    cells(h.x + 1.0f, c.z - 4.0f, h.x + 3.0f, c.z + 4.0f, C_PIT);
    const int k = spawn_at(MO_CRISTALLO, c);
    bool hit = false;
    int over = 0;
    for (int f = 0; f < 300 && k >= 0; ++f) {
      if (!hit) put(0, h);
      g.mo[k].pos = c;
      hit |= step_hits().dmg[0] > 0.0f;
      if (hit) over += level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
      if (hit && f > 200) break;
    }
    snprintf(buf, sizeof(buf), "il raggio spinge lungo la corsia verso una crepa a 1 m (%d): sopra la crepa %d fotogrammi", hit, over);
    EXPECT(hit && over == 0, buf);
  }
  // The glowing golem walks after a hero standing still with a crack 1.5 m behind them, and with a pool of molten iron 1 m
  // behind them (only its body): it shoves them to the edge, never in.
  for (int k = 0; k < 2; ++k) {
    const float cx = crack_east(2, k == 0 ? 1.5f : 0.0f);
    const Vec3 c = g.pl[0].pos;
    if (k == 1) pool_new(g, c + v3(1.0f + PL_R + 1.0f, 0.0f, 0.0f), 1.0f, 100000, POOL_IRON);
    const int e = elite_at(MO_GOLEM_FERRO, c - v3(3.0f, 0.0f, 0.0f));
    Pushed p = watch_crack(300, e >= 0 ? &g.mo[e] : 0);
    const int burnt = pools_at(g, g.pl[0].pos, true);
    snprintf(buf, sizeof(buf), "il golem rovente spinge un eroe fermo verso %s: fino a %.2f m, %s %d", k == 0 ? "una crepa a 1,5 m" : "una pozza di ferro fuso a 1 m",
             (double)(p.far_x - c.x), k == 0 ? "sopra la crepa" : "nella pozza", k == 0 ? p.over : burnt);
    EXPECT(e >= 0 && (k == 0 ? p.over == 0 && p.far_x < cx && p.far_x - c.x > 0.5f : burnt == 0 && p.far_x - c.x > 0.4f), buf);
  }
}

// --- 17) the sparks in the corners of the maps -------------------------------------------------------------------

// Is cell (cx, cz) free for a spark (its body in the middle of the cell)?
static bool fly_free(int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H) return false;
  const Vec3 p = cell_center(&g.L, cx, cz);
  return level_body_ok(&g.L, p.x, p.z, 0.0f, MONS[MO_SCINTILLA].r, PL_STEP, BODY_FLY);
}

// A cell of the current zone where a hero can stand, as near as possible to p (within 2 cells); false: none.
static bool stand_near(Vec3 p, Vec3* out) {
  int px, pz;
  level_cell(&g.L, p.x, p.z, &px, &pz);
  float best = 1e30f;
  for (int cz = pz - 2; cz <= pz + 2; ++cz)
    for (int cx = px - 2; cx <= px + 2; ++cx) {
      if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H || g.L.zone[cz][cx] != g.zone) continue;
      if (level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      if (dist2d(c, p) < best) {
        best = dist2d(c, p);
        *out = c;
      }
    }
  return best < 1e29f;
}

TEST_CASE("17) le scintille non restano incastrate negli angoli rientranti delle mappe, neanche con l'eroe dietro l'angolo") {
  // Every inner corner of every zone of the three maps (a cell free for a flyer with a wall or a rock on two sides that
  // meet): a spark comes into it from the open side with the hero standing beyond the walls (the nearest hero, the one it
  // turns to at every bounce), behind the corner or behind one of its two walls: how long it stays within 1.5 m of the
  // corner at most, in 6 s. (Between a coil, a rock and a cliff of Le Rupi a spark once went back and forth for ever.)
  for (int map = 0; map < 3; ++map)
    for (int zone = 0; zone < 3; ++zone) {
      if (!start_mercurio(map, 1, "0")) continue;
      bool in = true;
      for (int z = 0; z < zone && in; ++z) in = enter_next();
      if (!in) continue;
      int corners = 0, worst = 0, wx = -1, wz = -1;
      for (int cz = 0; cz < g.L.H; ++cz)
        for (int cx = 0; cx < g.L.W; ++cx) {
          if (g.L.zone[cz][cx] != g.zone || !fly_free(cx, cz)) continue;
          for (int s = 0; s < 12; ++s) {
            const int sx = (s & 1) ? 1 : -1, sz = (s & 2) ? 1 : -1, behind = s >> 2;   // (behind: the corner, one wall, the other)
            if (fly_free(cx + sx, cz) || fly_free(cx, cz + sz)) continue;
            const Vec3 c = cell_center(&g.L, cx, cz), from = c + v3(-(float)sx, 0.0f, -(float)sz) * 1.8f;
            const Vec3 off = v3((float)(behind == 2 ? -sx : sx), 0.0f, (float)(behind == 1 ? -sz : sz)) * 3.0f;
            Vec3 hero = c;
            if (level_zone_at(&g.L, from.x, from.z) != g.zone || !level_body_ok(&g.L, from.x, from.z, 0.0f, MONS[MO_SCINTILLA].r, PL_STEP, BODY_FLY) ||
                !stand_near(c + off, &hero))
              continue;
            quiet();
            calm();
            put(0, hero);
            const int k = spawn_at(MO_SCINTILLA, from);
            if (k < 0) continue;
            Monster& m = g.mo[k];
            m.state = SPARK_FLY;
            m.cdx = (float)sx * 0.7071f;
            m.cdz = (float)sz * 0.7071f;
            m.fly = SPARK_HOVER;
            int stay = 0, longest = 0;
            for (int f = 0; f < 360 && m.alive; ++f) {
              put(0, hero);
              m.cd = 1000;                                 // (no stings: they would turn it as well)
              step();
              top_up();
              stay = dist2d(m.pos, c) < 1.5f ? stay + 1 : 0;
              if (stay > longest) longest = stay;
            }
            corners++;
            if (longest > worst) {
              worst = longest;
              wx = cx;
              wz = cz;
            }
          }
        }
      snprintf(buf, sizeof(buf), "%s, zona %d: %d prove negli angoli rientranti; una scintilla ci resta al piu' %.1f s (colonna %d, riga %d)", g.L.name, zone + 1, corners,
               (double)worst / 60.0, wx, wz);
      EXPECT(worst < 120, buf);
    }
  // A pocket a metre wide (a wall on each side and at its end, as between a coil, a rock and a cliff of Le Rupi), the
  // spark bouncing straight up and down in it, the hero behind the end of the pocket: it gets out.
  start_mercurio(0, 1, "0");
  const Vec3 c = arena(10, 6);
  cells(c.x - 1.0f, c.z - 1.0f, c.x + 3.0f, c.z - 1.0f, C_WALL);
  cells(c.x - 1.0f, c.z + 1.0f, c.x + 3.0f, c.z + 1.0f, C_WALL);
  cells(c.x - 1.0f, c.z, c.x - 1.0f, c.z, C_WALL);
  put(0, c - v3(4.0f, 0.0f, 0.0f));
  const int k = spawn_at(MO_SCINTILLA, c);
  int out = -1;
  for (int f = 0; f < 600 && k >= 0 && out < 0; ++f) {
    if (f == 0) {
      g.mo[k].state = SPARK_FLY;
      g.mo[k].cdx = 0.0f;
      g.mo[k].cdz = -1.0f;
      g.mo[k].fly = SPARK_HOVER;
    }
    put(0, c - v3(4.0f, 0.0f, 0.0f));
    g.mo[k].cd = 1000;
    step();
    top_up();
    if (g.mo[k].pos.x > c.x + 3.0f) out = f;
  }
  if (out >= 0) snprintf(buf, sizeof(buf), "in una tasca larga un metro, rimbalzando dritta su e giu': ne esce dopo %.1f s", (double)out / 60.0);
  else snprintf(buf, sizeof(buf), "in una tasca larga un metro, rimbalzando dritta su e giu': non ne esce in 10 s");
  EXPECT(k >= 0 && out >= 0 && out < 300, buf);
  // An inner corner with a rock one cell from it, on the diagonal (as by a spawn point of Le Rupi): the spark coming out
  // of the corner towards the rock, bouncing between the two along the diagonal; it gets out (2 m from the corner).
  start_mercurio(0, 1, "0");
  const Vec3 d = arena(10, 6);
  cells(d.x - 1.0f, d.z - 1.0f, d.x + 4.0f, d.z - 1.0f, C_WALL);
  cells(d.x - 1.0f, d.z - 1.0f, d.x - 1.0f, d.z + 4.0f, C_WALL);
  cells(d.x + 1.0f, d.z + 1.0f, d.x + 1.0f, d.z + 1.0f, C_WALL);
  put(0, d + v3(6.0f, 0.0f, 6.0f));
  const int s = spawn_at(MO_SCINTILLA, d + v3(-0.1f, 0.0f, -0.1f));
  out = -1;
  for (int f = 0; f < 600 && s >= 0 && out < 0; ++f) {
    if (f == 0) {
      g.mo[s].state = SPARK_FLY;
      g.mo[s].cdx = 0.7071f;
      g.mo[s].cdz = 0.7071f;
      g.mo[s].fly = SPARK_HOVER;
    }
    put(0, d + v3(6.0f, 0.0f, 6.0f));
    g.mo[s].cd = 1000;
    step();
    top_up();
    if (dist2d(g.mo[s].pos, d) > 2.0f) out = f;
  }
  if (out >= 0) snprintf(buf, sizeof(buf), "tra un angolo e un masso sulla sua diagonale: ne esce dopo %.1f s", (double)out / 60.0);
  else snprintf(buf, sizeof(buf), "tra un angolo e un masso sulla sua diagonale: non ne esce in 10 s");
  EXPECT(s >= 0 && out >= 0 && out < 300, buf);
}

TEST_CASE("18) un eroe in un angolo non resta chiuso dai golem: dopo il tocco si fanno indietro, chi esce lungo il muro esce; nessun pugno con il "
          "muro subito dietro l'eroe") {
  // A hero in the corner between two walls (north and west), a golem coming from the open side (no fists: the wall is
  // right behind the hero; the glowing golem without its molten walk). The hero waits for its touch, then walks out along
  // the north wall: how far the golem stepped back in the half second after its touch, whether the hero got 2.5 m out of
  // the corner within a second and a half, the touches and the fists.
  for (int elite = 0; elite < 2; ++elite) {
    start_mercurio(2, 1, "0");
    const Vec3 c = arena(10, 7);
    cells(c.x - 1.0f, c.z - 1.0f, c.x + 5.0f, c.z - 1.0f, C_WALL);
    cells(c.x - 1.0f, c.z - 1.0f, c.x - 1.0f, c.z + 5.0f, C_WALL);
    put(0, c);
    const int k = elite ? elite_at(MO_GOLEM_FERRO, c + v3(3.0f, 0.0f, 3.0f)) : spawn_at(MO_GOLEM_FERRO, c + v3(3.0f, 0.0f, 3.0f));
    if (k < 0) continue;
    Monster& m = g.mo[k];
    const float reach = monster_r(m) + PL_R;
    int touched = -1, fists = 0, touches = 0, out = -1;
    float stepped = 0.0f;
    for (int f = 0; f < 1200; ++f) {
      if (elite) m.el_cd = 100000;
      if (touched < 0) put(0, c);
      g_pads[0].lx = touched >= 0 ? 1.0f : 0.0f;
      const float hp = g.pl[0].hp;
      step();
      if (touched < 0 && m.state == GOLEM_AIM && m.state_t == m.windup - 1) fists++;   // (at the hero in the corner)
      if (getenv("TRACCIA_ANGOLO") && f % 10 == 0)
        printf("    f%4d golem a %.2f m dall'eroe (%.2f %.2f), stato %d, mossa %d, cd %d, vicino da %d\n", f, (double)dist2d(m.pos, g.pl[0].pos), (double)(m.pos.x - c.x),
               (double)(m.pos.z - c.z), m.state, m.el_act, m.cd, m.strafe_t);
      if (g.pl[0].hp < hp - 0.01f) {
        touches++;
        if (touched < 0) touched = f;
      }
      top_up();
      if (touched >= 0 && f <= touched + 30) stepped = fmaxf(stepped, dist2d(m.pos, c) - reach);   // (BACK_T; from the corner)
      if (touched >= 0 && out < 0 && g.pl[0].pos.x - c.x > 2.5f) out = f - touched;
      if (out >= 0 && f > touched + out + 30) break;
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: lo tocca dopo %.1f s (%d tocchi in tutto), poi si fa indietro (fino a %.2f m tra i due); l'eroe esce dall'angolo dopo %.1f s; "
             "pugni all'eroe nell'angolo %d", elite ? "il golem rovente" : "il golem di ferro", (double)touched / 60.0, touches, (double)stepped, (double)out / 60.0, fists);
    EXPECT(touched >= 0 && stepped > 0.5f && out >= 0 && out < 90 && fists == 0, buf);
  }
}

// --- 19) and 20) (0.10, the review) ----------------------------------------------------------------------------

// A crate of the map (the first one that is not a capsule) moved onto the cell of p, whole. Its index in Level::dyn (-1: the
// map has none).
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

TEST_CASE("19) (la revisione) il ventaglio del prisma va fin dove le sue corsie sono segnate, non oltre: una cassa su una corsia rotta mentre si carica "
          "non la allunga (chi sta dietro la cassa, mai in una corsia segnata, non e' colpito); il raggio si disegna lungo quanto colpisce") {
  // The prism at c, hero 1 in its middle lane (6 m east), a crate 3 m out on the lane to its right and hero 2 behind the crate
  // (8 m out on that line); the crate broken 10 frames into the charge (a shot, a bomb).
  start_mercurio(1, 2, "01");
  const Vec3 c = arena(12, 8) - v3(4.0f, 0.0f, 0.0f);
  const float right = D_HALF_PI + PRISM_FAN_A;
  const Vec3 h0 = c + v3(6.0f, 0.0f, 0.0f), cr = c + dir_yaw(right) * 3.0f, h1 = c + dir_yaw(right) * 8.0f;
  const int d = crate_at(cr);
  put(0, h0);
  put(1, h1);
  const int k = d >= 0 ? elite_at(MO_CRISTALLO, c) : -1;
  float dmg[2] = { 0.0f, 0.0f }, marked = -1.0f, drawn = -1.0f;
  int broke = -1, fired = -1, in_lane = 0;
  for (int f = 0; f < 400 && k >= 0 && (fired < 0 || f < fired + 30); ++f) {
    Monster& m = g.mo[k];
    if (m.el_act == EM_NONE) {
      m.pos = c;
      m.el_swarm = 0;                                     // (its fan, not its turning beam)
    }
    put(0, h0);
    put(1, h1);
    const bool charging = m.el_act == EM_BEAM_FAN && m.state == CRYSTAL_CHARGE;
    if (charging && broke < 0 && m.state_t < FAN_WIND - 10) {
      g.L.dyn[d].hp = 0.0f;
      broke = f;
      for (int i = 0; i < MAX_MARKERS; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LANE && fabsf(d_wrap_pi(g.mk[i].yaw - right)) < 0.01f) marked = g.mk[i].len;
    }
    in_lane += lanes_on(1) > 0;
    const Hits hh = step_hits();
    for (int j = 0; j < 2; ++j) dmg[j] += hh.dmg[j];
    if (charging && m.state == CRYSTAL_BEAM && fired < 0) {
      fired = f;
      drawn = m.el_fan[2];                                // (the lane to the right: what the view draws)
    }
  }
  snprintf(buf, sizeof(buf), "la corsia a destra segnata %.2f m (la cassa a 3 m, rotta %d fotogrammi prima del ventaglio), il raggio lungo %.2f m; l'eroe nella "
           "corsia di mezzo %.0f di danno, quello dietro la cassa %.0f (in una corsia segnata %d volte)", (double)marked, fired - broke, (double)drawn,
           (double)dmg[0], (double)dmg[1], in_lane);
  EXPECT(k >= 0 && broke >= 0 && fired > broke && marked > 1.0f && marked < 3.0f && drawn <= marked + 0.01f && dmg[0] > 0.0f && dmg[1] == 0.0f &&
             in_lane == 0, buf);
}

TEST_CASE("20) (la revisione) le scintille pungono un eroe una alla volta, come i moscerini di Venere: mai due nello stesso fotogramma, al piu' tre "
          "punture in un secondo per quante siano") {
  // 8 and then 12 sparks round a hero standing still for 10 s (their stings: the sparks whose pause starts again).
  for (int n = 8; n <= 12; n += 4) {
    start_mercurio(0, 1, "1");
    const Vec3 c = arena(9, 7);
    put(0, c);
    int made = 0;
    for (int i = 0; i < n; ++i) made += spawn_at(MO_SCINTILLA, c + dir_yaw(D_TWO_PI * (float)i / (float)n) * 3.0f) >= 0;
    const float sting = MONS[MO_SCINTILLA].dmg * diff_dmg(g);
    float total = 0.0f, worst = 0.0f, win[60];
    for (int i = 0; i < 60; ++i) win[i] = 0.0f;
    int most = 0, stings = 0;
    for (int f = 0; f < 600; ++f) {
      put(0, c);
      int before[MAX_MONSTERS];
      for (int k = 0; k < MAX_MONSTERS; ++k) before[k] = g.mo[k].cd;
      const float d = step_hits().dmg[0];
      int now = 0;
      for (int k = 0; k < MAX_MONSTERS; ++k) now += g.mo[k].alive && g.mo[k].type == MO_SCINTILLA && g.mo[k].cd > before[k] + 1;
      most = now > most ? now : most;
      stings += now;
      total += d;
      win[f % 60] = d;
      float s = 0.0f;
      for (int i = 0; i < 60; ++i) s += win[i];
      worst = fmaxf(worst, s);
    }
    snprintf(buf, sizeof(buf), "%d scintille attorno a un eroe fermo per 10 s: %d punture (%.0f di danno), al piu' %d nello stesso fotogramma e %.0f in un "
             "secondo (una puntura %.0f)", made, stings, (double)total, most, (double)worst, (double)sting);
    EXPECT(made == n && stings > 0 && most <= 1 && worst <= 3.0f * sting + 0.01f, buf);
  }
}

// --durate: the maps of Venus and of Mercury (and of Mars with MARTE=1) with 1, 2 and 4 automatic players (heroes EROI1,
// EROI2, EROI4).
static void durations(void) {
  static const char* CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  if (getenv("EROI1")) CH[0] = getenv("EROI1");
  if (getenv("EROI2")) CH[1] = getenv("EROI2");
  if (getenv("EROI4")) CH[2] = getenv("EROI4");
  const bool only = getenv("SOLO_MERCURIO") != 0, mars = getenv("MARTE") != 0;
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps)
  for (int i = 0; i < maps_count(); ++i) {
    const int w = maps_world(i);
    if (maps_is_boss(i) || !(w == WORLD_MERCURIO || (!only && (w == WORLD_VENERE || (mars && w == WORLD_MARTE))))) continue;
    if (getenv("MAPPA") && atoi(getenv("MAPPA")) != i + 1) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[p], 40000);
      printf("  mappa %2d (%s), %d giocatori (%s): %s in %5d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d, mini-boss %.0f s, "
             "scintille ferme %d (l'ultima alla casella %d,%d)\n", i + 1, g.L.name, N[p], CH[p], r.won ? "finita" : "NON finita", r.frames,
             (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts, (double)r.mb_frames / 60.0, r.wedged, r.wx, r.wz);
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

// Tests of the monsters and mini-bosses of Mars (0.8, slice M1: see docs/pianeti/marte.md and
// docs/PIANO.md). Every monster of Mars comes out and acts on the maps of Mars, in the calm and in a sand
// storm, without leaving the grid, ending inside an obstacle, being blown into a ravine or getting stuck;
// every mini-boss arrives in the last zone and acts; the same fight twice. Then a scene for every move (the
// rules on a stretch of bare ground made in the zone: the maps may change): its mark on the ground comes
// before its blow, standing still in the marked spot hurts (once, as much as it should), leaving it avoids
// it, and so does jumping where one can.
//  - dune spider: it comes in zig-zag (never towards a ravine or a wall); it rears up with the short lane
//    of its leap marked, leaps along it, a cobweb where it lands (whoever walks in it goes at half speed);
//    with many spiders never more than six fresh cobwebs; the leaps at one hero one at a time;
//  - sand spitter: under the sand nothing reaches it; it comes out 6-7 m from its target with the lane of
//    its jet marked; whoever stays in it is hurt and pushed back about 3 m along it (never into a ravine);
//    then it stays out two seconds (it can be hit) and dives again; the jets at one hero one at a time;
//  - dust devil: it flies to its target, over a ravine too, circles round it and darts in: it hurts by
//    touching and pushes aside; in a storm's wind it goes faster;
//  - mad rover: the long lane of its charge marked first; against a wall it is stunned and takes 50%
//    more, then it drives again; near, its drill in front, the sector marked first;
//  - great dust devil: its circle marked first, then it pulls whoever is inside towards its middle (not
//    whoever is outside) and its stones hit whoever is on their circle; four devils when its time comes;
//  - giant spider: the spider's leap; the great leap onto the circle marked under its target, three
//    cobwebs in a fan; three spiders at half health;
//  - armoured rover: two charges in a row, each with its own lane marked; the drill all round, its circle
//    marked; two sand spitters at 2/3 and two at 1/3 of its health.
// A mini-boss on foot gets near enough to hit a hero standing on any cell of the last zones of the maps
// of Mars; how many triangles each monster costs; the automatic players beat the mini-bosses and finish
// the three maps with 1, 2 and 4 players, never all down together (and how long they take, next to the
// Moon's). The game without a frontend (like test_rules) and a save in a temporary directory.
//   make build/native/test_marte_mostri && ./build/native/test_marte_mostri [--immagini DIR [--vicino]] [--durate]
// --immagini: also pictures of every monster and mini-boss in action on the maps of Mars (PPM 640x480,
//   software renderer; the scenes of the moves are on their stretch of bare ground, which the pictures
//   do not show: the map is drawn as it was loaded). --vicino: with the camera of GRAFICA as near as it gets.
// --durate: no tests, the maps of the Moon and of Mars played by 1, 2 and 4 automatic players, with how long
//   their mini-boss lasted from its arrival to its defeat (heroes with
//   EROI1=..., EROI2=...: their numbers, e.g. EROI1=3 EROI2=12; TRACCIA_DANNI=1: every hit they take, with
//   who is around; TRACCIA_ZONE=1: when each zone, its task and its mini-boss start and end; TEMPESTE=0:
//   without the sand storms, to see how much of the time is theirs).
#include "game/sim/game_int.h"
#include "game/sim/worlds/marte.h"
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
static char g_base[64] = "/tmp/pupazzi_test_marte_mostri_XXXXXX";
static char buf[900];
static int g_snd[NSOUNDS];         // sounds announced by the game (counted by the events below)

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int marte_map(int k) {     // the k-th map of Mars (3: the arena of Phobos and Deimos)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MARTE && k-- == 0) return i;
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

// No storm now nor to come (the scenes of the moves: the wind would move the heroes and the monsters).
static void calm(void) {
  g.storm = STORM_NONE;
  g.storm_t = 0;
  g.storm_next = 1 << 30;
}

// A storm's wind starting with the next step, blowing towards yaw (a multiple of 45 degrees).
static void storm_now(float yaw) {
  g.storm = STORM_WARN;
  g.storm_t = STORM_WARN_FRAMES - 1;
  g.storm_yaw = yaw;
}

// Map `map` of Mars with n players, in the fight of the first zone, with nobody around and no storm.
static bool start_marte(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, marte_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  calm();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_MARTE;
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

// A stretch of bare ground in the current zone: its cells within hw columns and hh rows of the middle
// of the zone made ground (for the rules: the drawing stays the map as it was loaded), without rocks,
// bushes, crates or things to pick up. Its middle.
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

// Cells of the current zone from (x0, z0) to (x1, z1) (world coordinates: the cells that contain them) made
// of that type: a ravine (C_PIT), a wall (C_WALL).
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

// A ravine across the current zone, from its top to its bottom, `w` cells wide from the column of x: nobody
// on foot gets round it.
static void ravine_across(float x, int w) {
  const ZoneDef& zd = g.L.zones[g.zone];
  cells(x, zd.wz0 + 0.5f, x + (float)(w - 1), zd.wz1 - 0.5f, C_PIT);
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

// Game screen as the player would see it (640x480, software renderer), with --immagini (the big
// message of the start of the map, which would cover the scene, is put away). With --vicino the
// camera of GRAFICA as near as it gets.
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

// Hits taken by every hero in a frame: the damage of each (0: none) after one step; the health is
// then put back.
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

// Is the monster inside an obstacle (for its body: the flyers only bump into what is higher than
// FLY_H; a walker pushed into a ravine falls in, it is no obstacle) or out of the grid?
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// What happened in a run: monsters out of the grid or inside an obstacle, monsters gone (the heroes
// never shoot: fallen into a ravine), hits on the heroes, how far the monsters went in all, the most
// seen at once, frames of storm wind; the longest time a monster stayed stuck (in the same place, doing
// the same thing, with no hero near it) and which one.
struct Run {
  int outside, inside, gone, hits, most, wind, stuck, stuck_type;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their
// health is put back every frame, the hits are counted). They are put back where they were every frame:
// heroes who never move, with the pushes of 20 s of hits (and the wind of a storm), would end up in a
// ravine (on the real Valles Marineris the start of the first zone is 7 m from one).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0, 0, 0, 0, -1, 0.0f, 1469598103934665603ull };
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
    r.wind += storm_on(g) ? 1 : 0;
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

TEST_CASE("1) ogni mostro di Marte esce e agisce per 20 secondi sulle tre mappe, con la calma e con la tempesta, "
          "senza uscire dalla griglia, entrare negli ostacoli, finire in un burrone ne' restare bloccato") {
  game_init(g);                 // (it reads the maps)
  EXPECT(marte_map(0) >= 0 && marte_map(3) >= 0 && maps_is_boss(marte_map(3)) && marte_map(4) < 0,
         "le mappe di Marte ci sono: tre e l'arena di Fobos e Deimos");
  for (int map = 0; map < 3; ++map)
    for (int windy = 0; windy < 2; ++windy)
      for (int type = 0; type < MO_NTYPES; ++type) {
        if (MONS[type].world != WORLD_MARTE) continue;
        const bool in = start_marte(map, 2, "01");
        if (windy) storm_now(D_PI * 0.25f * (float)((map * 3 + type) % 8));
        int out = 0;
        for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
        const Run r = fight(1200);
        snprintf(buf, sizeof(buf), "%s, %s%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, "
                 "fuori dalla griglia %d, dentro un ostacolo %d, spariti %d, fermi al piu' %.1f s (%d fotogrammi di vento)", g.L.name, MONS[type].name,
                 windy ? " nella tempesta" : "", out, r.hits, (double)r.walked, r.outside, r.inside, r.gone, (double)r.stuck / 60.0, r.wind);
        (void)r.stuck_type;
        // (Still at most 6 s: a sand spitter in a nook waits under the sand for its turn at a hero, up to 3 s,
        // then it comes out and stays out 2 s; one that could not get round a rock stayed 6.5 s.)
        EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && r.gone == 0 && (r.hits > 0 || r.walked > 4.0f) &&
                   r.stuck < 6 * 60 && (windy ? r.wind >= 400 : r.wind == 0),
               buf);
      }
}

TEST_CASE("2) ogni mini-boss di Marte arriva nell'ultima zona della sua mappa e agisce per 20 secondi") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_marte(map, 2, "01");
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
    EXPECT(in && k >= 0 && MONS[type].world == WORLD_MARTE && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
               (r.hits > 0 || r.walked > 4.0f) && r.stuck < 8 * 60,
           buf);
  }
  static const int WANT[3] = { MO_DIAVOLETTO, MO_RAGNO, MO_ROVER };
  bool ok = true;
  for (int map = 0; map < 3; ++map) {
    start_marte(map, 1, "0");
    ok &= g.L.miniboss == WANT[map];
  }
  EXPECT(ok, "i mini-boss delle mappe: il diavolo di polvere sulle Dune Rosse, il ragno gigante nella Valles Marineris, il rover corazzato al Polo Nord");
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri di Marte insieme, con una tempesta, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    start_marte(0, 2, "01");
    g.storm_next = 300;
    for (int type = 0; type < MO_NTYPES; ++type)
      if (MONS[type].world == WORLD_MARTE) monster_spawn(g, type, false, 0);
    h[run] = fight(900).hash;
  }
  snprintf(buf, sizeof(buf), "15 s con un mostro per tipo e una tempesta: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- 4) dune spider ----------------------------------------------------------------------------------------

// A spider 2.5 m from hero 0 standing still in the middle of an arena: the frame its lane appears (-1:
// never) and the spider's state then; how 0: hero 0 stays; 1: when the lane appears, hero 0 walks away
// across it at full speed for 20 frames; 2: hero 0 jumps as the spider leaps. Until the spider runs again
// after its leap: the frames from the lane to the hit (-1: no hit), the damage, the cobwebs then, how far
// the newest is from where the spider landed, how big and for how long.
struct Leapt { int mark_at, hit_after, state, webs, web_life; float dmg, web_off, web_r; };
static Leapt spider_scene(int how) {
  Leapt o = { -1, -1, -1, 0, 0, 0.0f, 99.0f, 0.0f };
  start_marte(0, 1, "0");
  const Vec3 c = arena(8, 6);
  put(0, c);
  const int k = spawn_at(MO_RAGNO, c + v3(2.5f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  bool leapt = false, jumped = false;
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 400; ++f) {
    if (o.mark_at < 0 || how == 0 || (how == 2 && !jumped)) put(0, c);
    if (how == 2 && !jumped && m.state == marte::SPIDER_REAR && m.state_t <= 4) {
      jump(0);
      jumped = true;
    }
    const Hits h = how == 2 ? step_jump() : step_hits();
    if (o.mark_at < 0 && newest(MK_LANE)) {
      o.mark_at = f;
      o.state = m.state;
      if (how == 1) g_pads[0].ly = 1.0f;
      if (how == 0) shot("ragno_impennato");
    }
    if (how == 1 && o.mark_at >= 0 && f == o.mark_at + 20) memset(g_pads, 0, sizeof(g_pads));
    if (how == 2 && jumped && f == o.mark_at + 34) shot("ragno_saltato");
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else if (h.dmg[0] > 0.0f) {
      o.dmg += h.dmg[0];
    }
    if (m.state == marte::SPIDER_LAND && !leapt) {
      leapt = true;
      o.webs = count_marks(MK_WEB);
      const Marker* w = newest(MK_WEB);
      o.web_off = w ? dist2d(w->pos, m.pos) : 99.0f;
      o.web_r = w ? w->r : 0.0f;
      o.web_life = w ? w->life : 0;
      if (how == 0) shot("ragno_ragnatela");
    }
    if (leapt && m.state == marte::SPIDER_RUN) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

// A spider 9 m from hero 0 (with `sides`, a ravine on one side of its way and a wall on the other, the
// corridor 3 m wide): until it rears up, how far it went off the straight line at most, how many times it
// turned to the other side, whether it was ever over a ravine or inside an obstacle, and when it reared up.
struct Zig { float off; int turns, rear_at; bool bad; };
static Zig zig_scene(bool sides) {
  Zig o = { 0.0f, 0, -1, false };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  if (sides) {
    cells(c.x + 1.0f, c.z + 2.0f, c.x + 9.0f, c.z + 2.0f, C_PIT);
    cells(c.x + 1.0f, c.z - 2.0f, c.x + 9.0f, c.z - 2.0f, C_WALL);
  }
  put(0, c);
  const int k = spawn_at(MO_RAGNO, c + v3(9.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  const Monster& m = g.mo[k];
  float last_vz = 0.0f;
  for (int f = 0; f < 600 && o.rear_at < 0; ++f) {
    put(0, c);
    step_hits();
    o.off = fmaxf(o.off, fabsf(m.pos.z - c.z));
    if (m.vz * last_vz < 0.0f && fabsf(m.vz) > 0.5f) o.turns++;
    if (fabsf(m.vz) > 0.5f) last_vz = m.vz;
    o.bad |= !m.alive || misplaced(m) || level_pit_near(&g.L, m.pos.x, m.pos.z, monster_r(m) - 0.05f);
    if (m.state == marte::SPIDER_REAR) o.rear_at = f;
    if (f == 40 && !sides) shot("ragno_zigzag");
  }
  return o;
}

TEST_CASE("4) ragno delle dune: arriva a zig-zag (mai verso un burrone o un muro); si impenna con la corsia del balzo segnata; "
          "chi ci resta e' colpito una volta, chi esce o salta no; una ragnatela dove atterra, che rallenta; mai piu' di sei ragnatele") {
  const Zig z = zig_scene(false);
  snprintf(buf, sizeof(buf), "da 9 m viene a zig-zag: fino a %.2f m fuori dalla linea dritta, %d cambi di lato, si impenna dopo %.1f s", (double)z.off, z.turns,
           (double)z.rear_at / 60.0);
  EXPECT(z.off >= 0.5f && z.turns >= 3 && z.rear_at > 0 && z.rear_at < 240 && !z.bad, buf);
  const Zig zs = zig_scene(true);
  snprintf(buf, sizeof(buf), "in un corridoio di 3 m tra un burrone e un muro: mai sul burrone ne' nel muro (%d), fino a %.2f m dal centro, si impenna dopo %.1f s",
           zs.bad, (double)zs.off, (double)zs.rear_at / 60.0);
  EXPECT(!zs.bad && zs.rear_at > 0 && zs.rear_at < 300, buf);

  const Leapt a = spider_scene(0);
  const float dmg = MONS[MO_RAGNO].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 2,5 m dall'eroe si impenna (stato %d) con la corsia segnata; il balzo arriva dopo %d fotogrammi: %.1f di danno (%.1f), "
           "una volta sola; %d ragnatela a %.2f m da dove si ferma, di %.1f m per %.1f s", a.state, a.hit_after, (double)a.dmg, (double)dmg, a.webs,
           (double)a.web_off, (double)a.web_r, (double)a.web_life / 60.0);
  EXPECT(a.mark_at >= 0 && a.state == marte::SPIDER_REAR && a.hit_after >= 30 && a.hit_after <= 50 && fabsf(a.dmg - dmg) < 0.01f && a.webs == 1 &&
             a.web_off < 0.3f && fabsf(a.web_r - 1.2f) < 0.01f && a.web_life == 360,
         buf);
  // In the cobweb (the spider is far now): half speed.
  const Marker* w = newest(MK_WEB);
  float in_web = 0.0f, out_web = 0.0f;
  for (int pass = 0; pass < 2 && w; ++pass) {
    const Vec3 from = pass == 0 ? w->pos - v3(0.9f, 0.0f, 0.0f) : w->pos + v3(0.0f, 0.0f, 3.5f) - v3(0.9f, 0.0f, 0.0f);
    put(0, from);
    for (int k = 0; k < MAX_MONSTERS; ++k) g.mo[k].alive = false;
    g_pads[0].lx = 1.0f;
    step(4);
    const float x0 = g.pl[0].pos.x;
    step(8);
    (pass == 0 ? in_web : out_web) = g.pl[0].pos.x - x0;
    memset(g_pads, 0, sizeof(g_pads));
  }
  snprintf(buf, sizeof(buf), "nella ragnatela l'eroe fa %.2f m in 8 fotogrammi, fuori %.2f m", (double)in_web, (double)out_web);
  EXPECT(w && out_web > 0.5f && fabsf(in_web - 0.5f * out_web) < 0.06f, buf);

  const Leapt b = spider_scene(1);
  snprintf(buf, sizeof(buf), "vista la corsia l'eroe esce di lato (1,6 m in un terzo di secondo): il balzo non lo prende (%.1f di danno); la ragnatela c'e' "
           "lo stesso (%d)", (double)b.dmg, b.webs);
  EXPECT(b.mark_at >= 0 && b.hit_after < 0 && b.dmg == 0.0f && b.webs == 1, buf);
  const Leapt j = spider_scene(2);
  snprintf(buf, sizeof(buf), "l'eroe salta quando il ragno balza: gli passa sotto (%.1f di danno)", (double)j.dmg);
  EXPECT(j.mark_at >= 0 && j.hit_after < 0 && j.dmg == 0.0f && j.webs == 1, buf);

  // Ten spiders against four heroes who move to another spot every second and a half, for 20 s: never more
  // than six fresh cobwebs (those fading away in their last second aside); the leaps at one hero one at a time.
  start_marte(0, 4, "0123");
  const Vec3 c = arena(9, 7);
  static const float SPOT[8][2] = { { -6, -4 }, { 6, 4 }, { -6, 4 }, { 6, -4 }, { 0, -5 }, { 0, 5 }, { -3, 0 }, { 3, 0 } };
  for (int k = 0; k < 10; ++k) spawn_at(MO_RAGNO, c + v3(-7.0f + 1.5f * (float)k, 0.0f, (k & 1) ? 5.5f : -5.5f));
  int most_fresh = 0, most_all = 0, together = 0;
  for (int f = 0; f < 1200; ++f) {
    for (int i = 0; i < 4; ++i) {
      const int s = (i * 2 + f / 90) % 8;
      put(i, c + v3(SPOT[s][0], 0.0f, SPOT[s][1]));
    }
    step_hits();
    int fresh = 0, all = 0;
    for (int q = 0; q < MAX_MARKERS; ++q) {
      const Marker& m = g.mk[q];
      if (!m.alive || m.kind != MK_WEB) continue;
      all++;
      fresh += m.life - m.t > 60;
    }
    most_fresh = fresh > most_fresh ? fresh : most_fresh;
    most_all = all > most_all ? all : most_all;
    for (int i = 0; i < 4; ++i) {
      int at_i = 0;
      for (int k = 0; k < MAX_MONSTERS; ++k)
        at_i += g.mo[k].alive && g.mo[k].target == i && (g.mo[k].state == marte::SPIDER_REAR || g.mo[k].state == marte::SPIDER_LEAP);
      together = at_i > together ? at_i : together;
    }
    if (f == 900) shot("ragni_ragnatele");
  }
  snprintf(buf, sizeof(buf), "dieci ragni e quattro eroi che si spostano, 20 s: al piu' %d ragnatele fresche insieme (%d con quelle che svaniscono); "
           "al piu' %d ragni che balzano sullo stesso eroe", most_fresh, most_all, together);
  EXPECT(most_fresh <= 6 && most_fresh >= 5 && most_all <= 10 && together == 1, buf);
}

// --- 5) sand spitter ---------------------------------------------------------------------------------------

// A sand spitter 3 m from hero 0 in an arena: it goes under the sand, comes out far from the hero with the
// lane of its jet marked. The frame of the lane, whether it was out of the sand then and how far from the
// hero; how 0: hero 0 stays; 1: hero 0 walks away across the lane; 2: hero 0 jumps as the jet comes. The
// frames from the lane to the hit, the damage and how far the jet pushed the hero along the lane (hero 0 is
// no longer held after the hit); whether a hit reached it out of the sand after its jet, and when it was
// under again.
// A ravine 2.5 m behind hero 0 along the jet, as below, with a storm's wind blowing towards it from when the sand
// spitter marks its lane (revision of 0.8: the jet pushed the hero to 0.5 m from the edge and the wind carried them
// in 25 frames after the hit). react: frames after the hit when hero 0 starts walking back against the wind (-1:
// never). The damage of the hit, the frames from the hit to a fall (-1: none in 3 s), how far from the edge hero 0
// is a second after the hit.
struct JetWind { int hit_at, fell_after; float dmg, edge_1s; };
static JetWind jet_wind_scene(int react) {
  JetWind o = { -1, -1, 0.0f, -1.0f };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  cells(c.x - 3.0f, c.z - 5.0f, c.x - 2.6f, c.z + 5.0f, C_PIT);
  put(0, c);
  const int k = spawn_at(MO_SPUTASABBIA, c + v3(3.0f, 0.0f, 0.0f));
  const int deaths0 = g.deaths;
  for (int f = 0; f < 900 && k >= 0 && (o.hit_at < 0 || f <= o.hit_at + 180); ++f) {
    if (o.hit_at < 0) put(0, c);
    if (o.hit_at < 0 && g.mo[k].state == marte::SAND_AIM && g.storm == STORM_NONE) storm_now(D_PI * 1.5f);   // towards -x: the ravine
    if (o.hit_at >= 0 && react >= 0 && f > o.hit_at + react) g_pads[0].lx = 1.0f;
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp && o.hit_at < 0) {
      o.hit_at = f;
      o.dmg = hp - g.pl[0].hp;
    }
    if (g.deaths != deaths0) {
      o.fell_after = f - o.hit_at;
      break;
    }
    g.pl[0].hp = g.pl[0].hp_max;
    if (o.hit_at >= 0 && f == o.hit_at + 60) o.edge_1s = g.pl[0].pos.x - (c.x - 2.5f);
  }
  memset(g_pads, 0, sizeof(g_pads));
  calm();
  return o;
}

struct Jetted { int mark_at, hit_after, under_after; bool out, hurt; float dist, dmg, pushed; };
static Jetted sand_scene(int how) {
  Jetted o = { -1, -1, -1, false, false, 0.0f, 0.0f, 0.0f };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = spawn_at(MO_SPUTASABBIA, c + v3(3.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  float yaw = 0.0f;
  Vec3 hit_pos = c;
  bool jumped = false;
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 900; ++f) {
    if (o.mark_at < 0 || (how == 0 && o.hit_after < 0) || (how == 2 && !jumped)) put(0, c);
    if (how == 2 && !jumped && m.state == marte::SAND_AIM && m.state_t <= 8) {
      jump(0);
      jumped = true;
    }
    const Hits h = how == 2 ? step_jump() : step_hits();
    const Marker* mk = newest(MK_LANE);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.out = !m.under;
      o.dist = dist2d(m.pos, c);
      yaw = mk->yaw;
      if (how == 1) {                                     // across the lane
        g_pads[0].lx = d_cos(yaw);
        g_pads[0].ly = -d_sin(yaw);
      }
      if (how == 0) shot("sputasabbia_mira");
    }
    if (how == 1 && o.mark_at >= 0 && f == o.mark_at + 20) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
      hit_pos = g.pl[0].pos;
      shot("sputasabbia_getto");
    } else if (h.dmg[0] > 0.0f) {
      o.dmg += h.dmg[0];
    }
    if (o.hit_after >= 0 && f == o.mark_at + o.hit_after + 30) {
      const Vec3 d = dir_yaw(yaw);
      o.pushed = (g.pl[0].pos.x - hit_pos.x) * d.x + (g.pl[0].pos.z - hit_pos.z) * d.z;
    }
    if (o.mark_at >= 0 && f == o.mark_at + 36 + 60 && m.state == marte::SAND_JET) {   // a second after the jet: out, it is hit
      const float hp = m.hp;
      damage_monster(g, k, 10.0f, 0, v3(1, 0, 0), 0.0f, false);
      o.hurt = m.hp < hp;
      m.hp = hp;
    }
    if (o.mark_at >= 0 && o.under_after < 0 && f > o.mark_at + 36 && m.under) o.under_after = f - o.mark_at - 36;
    if (o.mark_at >= 0 && o.under_after >= 0) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("5) sputasabbia: sotto la sabbia niente lo tocca; esce a 6-7 m dall'eroe con la corsia del getto segnata; chi resta e' colpito e spinto "
          "indietro di 3 m (mai in un burrone), chi esce o salta no; fuori due secondi, poi si rituffa; un getto alla volta") {
  // Under the sand: shots, explosions and hits pass.
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = spawn_at(MO_SPUTASABBIA, c + v3(3.0f, 0.0f, 0.0f));
  step();
  const bool under = k >= 0 && g.mo[k].under && g.mo[k].state == marte::SAND_UNDER;
  const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
  if (k >= 0) {
    damage_monster(g, k, 50.0f, 0, v3(1, 0, 0), 2.0f, true);
    explode(g, g.mo[k].pos, 2.5f, 80.0f, 0, 3.0f, false);
  }
  snprintf(buf, sizeof(buf), "appena uscito va sotto la sabbia (%d): un colpo da 50 e un'esplosione da 80 non gli tolgono niente (vita %.0f -> %.0f)", under,
           (double)hp0, k >= 0 ? (double)g.mo[k].hp : 0.0);
  EXPECT(under && g.mo[k].hp == hp0, buf);

  const Jetted a = sand_scene(0);
  const float dmg = MONS[MO_SPUTASABBIA].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "esce dalla sabbia (%d) a %.1f m dall'eroe con la corsia segnata; il getto dopo %d fotogrammi: %.1f di danno (%.1f), una volta; "
           "l'eroe spinto di %.1f m lungo la corsia; fuori un colpo lo prende (%d); di nuovo sotto %.1f s dopo il getto", a.out, (double)a.dist, a.hit_after,
           (double)a.dmg, (double)dmg, (double)a.pushed, a.hurt, (double)a.under_after / 60.0);
  EXPECT(a.mark_at >= 0 && a.out && a.dist >= 6.0f && a.dist <= 7.3f && a.hit_after >= 34 && a.hit_after <= 38 && fabsf(a.dmg - dmg) < 0.01f &&
             a.pushed > 2.5f && a.pushed < 3.5f && a.hurt && a.under_after >= 140 && a.under_after <= 150,
         buf);
  const Jetted b = sand_scene(1);
  snprintf(buf, sizeof(buf), "vista la corsia l'eroe esce di lato: il getto non lo prende (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);
  const Jetted j = sand_scene(2);
  snprintf(buf, sizeof(buf), "l'eroe salta quando arriva il getto: gli passa sotto (%.1f di danno)", (double)j.dmg);
  EXPECT(j.mark_at >= 0 && j.hit_after < 0 && j.dmg == 0.0f, buf);

  // A ravine 2.5 m behind the hero, along the jet: the jet hits and pushes, but stops short of the edge.
  start_marte(0, 1, "0");
  const Vec3 c2 = arena(9, 7);
  cells(c2.x - 3.0f, c2.z - 5.0f, c2.x - 2.6f, c2.z + 5.0f, C_PIT);
  put(0, c2);
  const int k2 = spawn_at(MO_SPUTASABBIA, c2 + v3(3.0f, 0.0f, 0.0f));
  int hit_at = -1;
  float took = 0.0f, edge = 99.0f;
  const int deaths0 = g.deaths;
  for (int f = 0; f < 900 && k2 >= 0 && (hit_at < 0 || f < hit_at + 60); ++f) {
    if (hit_at < 0) put(0, c2);
    const Hits h = step_hits();
    if (h.dmg[0] > 0.0f && hit_at < 0) hit_at = f;
    took += h.dmg[0];
    if (hit_at >= 0) edge = fminf(edge, g.pl[0].pos.x - (c2.x - 2.5f));
  }
  snprintf(buf, sizeof(buf), "un burrone 2,5 m dietro l'eroe: il getto lo colpisce (%.1f) e lo spinge fino a %.2f m dall'orlo, senza farlo cadere (cadute %d)",
           (double)took, (double)edge, g.deaths - deaths0);
  EXPECT(hit_at >= 0 && fabsf(took - dmg) < 0.01f && edge > 0.25f && edge < 1.5f && g.deaths == deaths0 && g.pl[0].alive, buf);
  // The same with a storm's wind blowing towards the ravine: the push leaves room for what the wind adds while it
  // lasts and for half a second more. Who stands still is still on their feet a second after the hit (then the wind
  // carries them in, as it would anyway); who walks back against the wind half a second after the hit never falls.
  const JetWind ws = jet_wind_scene(-1), wr = jet_wind_scene(30);
  snprintf(buf, sizeof(buf), "lo stesso con il vento della tempesta verso il burrone: il getto colpisce (%.1f); chi resta fermo e' a %.2f m dall'orlo un "
           "secondo dopo il colpo e cade dopo %d fotogrammi (portato dal vento); chi torna indietro mezzo secondo dopo il colpo: caduto dopo %d (-1: mai)",
           (double)ws.dmg, (double)ws.edge_1s, ws.fell_after, wr.fell_after);
  EXPECT(ws.hit_at >= 0 && fabsf(ws.dmg - dmg) < 0.01f && ws.edge_1s > 0.25f && (ws.fell_after < 0 || ws.fell_after > 60) && wr.hit_at >= 0 &&
             fabsf(wr.dmg - dmg) < 0.01f && wr.fell_after < 0,
         buf);

  // Three sand spitters round one hero for 20 s: the jets at him come one at a time, with a breath between them
  // (the next one comes out when the last one has dived back: 2 s out, 0.4 s to dive, 0.6 s its lane, 3 s).
  start_marte(0, 1, "0");
  const Vec3 c3 = arena(9, 7);
  put(0, c3);
  for (int s = 0; s < 3; ++s) spawn_at(MO_SPUTASABBIA, c3 + dir_yaw(D_TWO_PI * (float)s / 3.0f) * 3.0f);
  int jets = 0, last = -1, gap = 1 << 30;
  for (int f = 0; f < 1200; ++f) {
    put(0, c3);
    const Hits h = step_hits();
    if (h.dmg[0] < dmg - 0.01f) continue;
    if (last >= 0) gap = f - last < gap ? f - last : gap;
    last = f;
    jets++;
  }
  snprintf(buf, sizeof(buf), "tre sputasabbia attorno a un eroe fermo, 20 s: %d getti, al meno %d fotogrammi tra uno e l'altro", jets, gap);
  EXPECT(jets >= 4 && gap >= 180, buf);
}

// --- 6) dust devil -----------------------------------------------------------------------------------------

// A devil 6 m from hero 0 (in the calm or in a storm's wind; with `ravine` a ravine between them): how far it
// flies in its first 40 frames, the frames to its first hit (-1: none within 10 s), which way that hit
// pushed the hero (the cosine with the line from the devil: 0 sideways), how much it turned round the hero
// between its first hit and its second, whether it was over the ravine, inside an obstacle.
struct Whirled { float flown, push_cos, swept; int hit_at, second; bool over, bad; };
static Whirled devil_scene(bool windy, bool ravine) {
  Whirled o = { 0.0f, 1.0f, 0.0f, -1, -1, false, false };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  if (ravine) ravine_across(c.x + 2.5f, 2);
  if (windy) {
    storm_now(D_HALF_PI);
    step();
  }
  put(0, c);
  const int k = spawn_at(MO_DIAVOLETTO, c + v3(6.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  const Monster& m = g.mo[k];
  const Vec3 p0 = m.pos;
  float a_last = yaw_of(m.pos.x - c.x, m.pos.z - c.z);
  for (int f = 0; f < 900; ++f) {
    put(0, c);
    const Vec3 was = m.pos;
    const Hits h = step_hits();
    if (f == 39) o.flown = dist2d(m.pos, p0);
    o.over |= level_pit_at(&g.L, m.pos.x, m.pos.z);
    o.bad |= misplaced(m);
    const float a = yaw_of(m.pos.x - c.x, m.pos.z - c.z);
    if (o.hit_at >= 0 && o.second < 0) o.swept += fabsf(d_wrap_pi(a - a_last));
    a_last = a;
    if (h.dmg[0] > 0.0f && o.hit_at < 0) {
      o.hit_at = f;
      const float kl = sqrtf(g.pl[0].kx * g.pl[0].kx + g.pl[0].kz * g.pl[0].kz), dx = c.x - was.x, dz = c.z - was.z, dl = sqrtf(dx * dx + dz * dz);
      o.push_cos = kl > 0.01f && dl > 0.01f ? fabsf((g.pl[0].kx * dx + g.pl[0].kz * dz) / (kl * dl)) : 1.0f;
      if (!windy && !ravine) shot("diavoletto_colpo");
    } else if (h.dmg[0] > 0.0f && o.second < 0) {
      o.second = f;
    }
    if (o.second >= 0 && f >= 40) break;
  }
  return o;
}

TEST_CASE("6) diavoletto di polvere: vola dall'eroe (anche sopra un burrone), gli gira attorno e lo colpisce toccandolo, spingendolo di lato; "
          "nel vento della tempesta va piu' veloce") {
  const Whirled a = devil_scene(false, false), w = devil_scene(true, false);
  snprintf(buf, sizeof(buf), "a 6 m dall'eroe: con la calma %.2f m nei primi 40 fotogrammi, il primo colpo dopo %d; nel vento %.2f m, il primo colpo dopo %d",
           (double)a.flown, a.hit_at, (double)w.flown, w.hit_at);
  EXPECT(a.hit_at > 0 && w.hit_at > 0 && w.flown > a.flown * 1.25f, buf);
  snprintf(buf, sizeof(buf), "il colpo spinge l'eroe di lato (coseno con la linea dal diavoletto %.2f); poi gli gira attorno per %.1f radianti e torna a "
           "colpirlo dopo %.1f s", (double)a.push_cos, (double)a.swept, (double)(a.second - a.hit_at) / 60.0);
  EXPECT(a.push_cos < 0.5f && a.swept > 1.5f && a.second > a.hit_at + 60 && !a.bad, buf);
  const Whirled r = devil_scene(false, true);
  snprintf(buf, sizeof(buf), "un burrone tra lui e l'eroe: ci vola sopra (%d) e lo colpisce dopo %d fotogrammi, mai dentro un ostacolo (%d)", r.over, r.hit_at, r.bad);
  EXPECT(r.over && r.hit_at > 0 && !r.bad, buf);
}

// --- 7) mad rover ------------------------------------------------------------------------------------------

// A rover 6 m from hero 0 in an arena (with `wall`, a wall 2 m behind the hero, across the way): the
// frame of its lane; with `leave` hero 0 walks away across the lane. The frames to the hit, the damage;
// with the wall, whether it was stunned at the end of the charge, how much a hit of 10 took from it then
// and from a rover driving, and after how many frames it drove again.
struct Charged { int mark_at, hit_after, stun_at, back; float dmg, took, took_normal; };
static Charged rover_scene(bool leave, bool wall) {
  Charged o = { -1, -1, -1, -1, 0.0f, 0.0f, 0.0f };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  if (wall) cells(c.x - 2.0f, c.z - 3.0f, c.x - 2.0f, c.z + 3.0f, C_WALL);
  put(0, c);
  const int k = spawn_at(MO_ROVER, c + v3(6.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  for (int f = 0; f < 600; ++f) {
    if (o.mark_at < 0 || (!leave && o.hit_after < 0)) put(0, c);     // (once hit, the charge throws the hero aside)
    const Hits h = step_hits();
    const Marker* mk = newest(MK_LANE);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      if (leave) g_pads[0].ly = 1.0f;
      if (!leave && !wall) shot("rover_corsia");
    }
    if (o.mark_at >= 0 && f == o.mark_at + 25) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else if (h.dmg[0] > 0.0f && m.state != marte::ROVER_DRIVE) {
      o.dmg += h.dmg[0];                                  // (a second hit of the charge; touching it later is another matter)
    }
    if (m.state == marte::ROVER_STUN && o.stun_at < 0) {
      o.stun_at = f;
      shot("rover_stordito");
      const float hp0 = m.hp;
      damage_monster(g, k, 10.0f, 0, v3(1, 0, 0), 0.0f, false);
      o.took = hp0 - m.hp;
      m.hp = hp0;
    }
    if (o.stun_at >= 0 && m.state == marte::ROVER_DRIVE && o.back < 0) o.back = f - o.stun_at;
    if (o.mark_at >= 0 && m.state == marte::ROVER_DRIVE && (!wall || o.back >= 0)) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  // A rover driving takes a hit of 10 as it is.
  quiet();
  const int k2 = spawn_at(MO_ROVER, c + v3(4.0f, 0.0f, 3.0f));
  if (k2 >= 0) {
    const float hp0 = g.mo[k2].hp;
    damage_monster(g, k2, 10.0f, 0, v3(1, 0, 0), 0.0f, false);
    o.took_normal = hp0 - g.mo[k2].hp;
  }
  return o;
}

// The requests of a drill's sound (SND_DRILL) in a scene: the frame of the first and of the last one, how
// many, the longest wait between two of them. drill_heard after each frame f (`before`: the count before it).
struct DrillSound { int first, last, n, gap; };
static void drill_heard(DrillSound* s, int f, int before) {
  if (g_snd[SND_DRILL] == before) return;
  if (s->n == 0) s->first = f;
  if (s->n > 0 && f - s->last > s->gap) s->gap = f - s->last;
  s->last = f;
  s->n += g_snd[SND_DRILL] - before;
}

// Its sound asked for as the drill starts (the frame of its mark) and then every 12-20 frames until it stops
// (frame `end`): the sound dies away by itself 0.4 s after the last request.
static bool drill_heard_ok(const DrillSound& s, int mark_at, int end) {
  return s.n >= 2 && s.first == mark_at && s.gap >= 12 && s.gap <= 20 && end - s.last <= 20;
}

// A rover 2 m from hero 0: its drill. how 0: hero 0 stays; 1: when the sector appears hero 0 walks back out
// of it; 2: hero 0 jumps as it bites. The frame of the sector, its radius and half span, the frames to the
// bite, the damage, the frame the drill stops, the drill's sounds.
struct Drilled { int mark_at, hit_after, end; float r, half, dmg; DrillSound snd; };
static Drilled drill_scene(int how) {
  Drilled o = { -1, -1, -1, 0.0f, 0.0f, 0.0f, { -1, -1, 0, 0 } };
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = spawn_at(MO_ROVER, c + v3(2.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  const Monster& m = g.mo[k];
  bool jumped = false;
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 200; ++f) {
    if (o.mark_at < 0 || how == 0 || (how == 2 && !jumped)) put(0, c);
    if (how == 2 && !jumped && m.state == marte::ROVER_DRILL && m.windup - m.state_t == marte::DRILL_WIND - 8) {
      jump(0);
      jumped = true;
    }
    const int heard = g_snd[SND_DRILL];
    const Hits h = how == 2 ? step_jump() : step_hits();
    drill_heard(&o.snd, f, heard);
    const Marker* mk = newest(MK_SWEEP);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.half = mk->len;
      if (how == 1) g_pads[0].lx = -1.0f;
      if (how == 0) shot("rover_trapano");
    }
    if (how == 1 && o.mark_at >= 0 && f == o.mark_at + 20) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.hit_after < 0 && o.mark_at >= 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
      if (how == 0) shot("rover_trapano_morso");
    } else {
      o.dmg += h.dmg[0];
    }
    if (o.mark_at >= 0 && m.state == marte::ROVER_DRIVE) {
      o.end = f;
      break;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("7) rover impazzito: segna la corsia lunga e carica; chi resta e' colpito, chi esce no; contro un muro resta stordito e prende il 50% in piu'; "
          "da vicino il trapano nel settore segnato") {
  const Charged a = rover_scene(false, false);
  const float dmg = MONS[MO_ROVER].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "a 6 m dall'eroe segna la corsia; la carica arriva dopo %d fotogrammi: %.1f di danno (%.1f), una volta; senza muro non si stordisce (%d)",
           a.hit_after, (double)a.dmg, (double)dmg, a.stun_at);
  EXPECT(a.mark_at >= 0 && a.hit_after >= 75 && a.hit_after <= 95 && fabsf(a.dmg - dmg) < 0.01f && a.stun_at < 0, buf);
  const Charged b = rover_scene(true, false);
  snprintf(buf, sizeof(buf), "vista la corsia l'eroe esce di lato: la carica non lo prende (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);
  const Charged w = rover_scene(false, true);
  snprintf(buf, sizeof(buf), "un muro dietro l'eroe: colpito (%.1f), il rover si schianta e resta stordito (%d); un colpo da 10 gli toglie %.1f (in marcia %.1f); "
           "riparte dopo %d fotogrammi", (double)w.dmg, w.stun_at, (double)w.took, (double)w.took_normal, w.back);
  EXPECT(w.hit_after >= 0 && w.stun_at >= 0 && w.took_normal > 0.0f && fabsf(w.took - 1.5f * w.took_normal) < 0.01f && w.back >= 110 && w.back <= 130,
         buf);

  const Drilled d = drill_scene(0);
  snprintf(buf, sizeof(buf), "a 2 m dall'eroe il trapano: il settore di %.1f m (mezza apertura %.2f) segnato, il morso dopo %d fotogrammi: %.1f (%.1f); "
           "il suono chiesto %d volte, dal fotogramma %d (segno %d) al %d (fermo al %d), al piu' ogni %d",
           (double)d.r, (double)d.half, d.hit_after, (double)d.dmg, (double)(dmg * 0.8f), d.snd.n, d.snd.first, d.mark_at, d.snd.last, d.end,
           d.snd.gap);
  EXPECT(d.mark_at >= 0 && fabsf(d.r - 2.3f) < 0.01f && d.half > 0.5f && d.hit_after >= marte::DRILL_WIND - 2 && d.hit_after <= marte::DRILL_WIND + 2 &&
             fabsf(d.dmg - dmg * 0.8f) < 0.01f && d.end > d.mark_at && drill_heard_ok(d.snd, d.mark_at, d.end),
         buf);
  const Drilled dl = drill_scene(1), dj = drill_scene(2);
  snprintf(buf, sizeof(buf), "visto il settore l'eroe arretra: il trapano non lo prende (%.1f); saltando gli passa sopra (%.1f)", (double)dl.dmg, (double)dj.dmg);
  EXPECT(dl.mark_at >= 0 && dl.dmg == 0.0f && dj.mark_at >= 0 && dj.dmg == 0.0f, buf);
}

// --- 8) great dust devil -----------------------------------------------------------------------------------

// How far p is from the nearest ravine (to 5 cm; 9: none within 3 m).
static float pit_gap(Vec3 p) {
  for (int k = 0; k <= 60; ++k)
    if (level_pit_near(&g.L, p.x, p.z, 0.05f * (float)k)) return 0.05f * (float)k;
  return 9.0f;
}

// The great dust devil at c (it flies: over a ravine too), hero 0 at h standing still (its pushes taken away: only
// the pull moves it), until the pull is over: whether it pulled and whether the hero fell, how near the ravine the
// hero got and how far the pull carried it.
struct PullEdge { bool pulled, fell; float gap, moved; };
static PullEdge pull_edge_scene(Vec3 c, Vec3 h) {
  PullEdge o = { false, false, 9.0f, 0.0f };
  put(0, h);
  const int k = elite_at(MO_DIAVOLETTO, c);
  const int deaths0 = g.deaths;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    Player& p = g.pl[0];
    p.vx = p.vz = p.kx = p.kz = 0.0f;
    step();
    p.hp = p.hp_max;
    if (g.deaths != deaths0) {
      o.fell = true;
      break;
    }
    o.gap = fminf(o.gap, pit_gap(p.pos));
    if (g.mo[k].el_act == marte::EM_PULL) o.pulled = true;
    else if (o.pulled) break;
  }
  o.moved = dist2d(g.pl[0].pos, h);
  return o;
}

// A devil (the great one with `elite`) after hero 0, who is put again 6 m ahead of it every frame (it never gets near
// enough to circle round it or to pull: it chases), in the calm or in a storm's wind: how fast it goes, m/s (over
// the second second: up to speed).
static float devil_chase(bool elite, bool windy) {
  start_marte(0, 1, "0");
  const Vec3 c = arena(9, 7);
  if (windy) {
    storm_now(D_HALF_PI);
    step();
  }
  const Vec3 from = c + v3(-8.0f, 0.0f, 0.0f);
  const int k = elite ? elite_at(MO_DIAVOLETTO, from) : spawn_at(MO_DIAVOLETTO, from);
  if (k < 0) return -1.0f;
  g.mo[k].el_cd = 1 << 30;
  float x0 = 0.0f;
  for (int f = 0; f < 90; ++f) {
    put(0, g.mo[k].pos + v3(6.0f, 0.0f, 0.0f));
    step();
    top_up();
    if (f == 29) x0 = g.mo[k].pos.x;
  }
  return g.mo[k].pos.x - x0;
}

// The widest row of the ravine of the current zone (the most ravine cells in a row): the row and its last cell to
// the east. False if the zone has none.
static bool ravine_row(int* ex, int* ez) {
  int best = 0;
  for (int cz = 0; cz < g.L.H; ++cz) {
    int n = 0, last = -1;
    for (int cx = 0; cx < g.L.W; ++cx)
      if (g.L.cell[cz][cx] == C_PIT && g.L.zone[cz][cx] == g.zone) {
        n++;
        last = cx;
      }
    if (n > best) {
      best = n;
      *ex = last;
      *ez = cz;
    }
  }
  return best > 0;
}

TEST_CASE("8) diavolo di polvere: il cerchio segnato, poi tira verso il centro chi sta dentro e non chi sta fuori; i sassi colpiscono chi sta sul loro giro; "
          "quattro diavoletti quando e' ora") {
  start_marte(0, 2, "01");
  const Vec3 c = arena(9, 7);
  put(0, c + v3(2.5f, 0.0f, 0.0f));
  put(1, c + v3(-7.5f, 0.0f, 0.0f));
  const int k = elite_at(MO_DIAVOLETTO, c);
  int mark_at = -1;
  float mark_r = 0.0f;
  Vec3 mid = c, p0[2] = { c, c };
  float moved_before = 0.0f;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    if (mark_at < 0) {
      put(0, c + v3(2.5f, 0.0f, 0.0f));
      put(1, c + v3(-7.5f, 0.0f, 0.0f));
    }
    step_hits();
    const Marker* mk = newest(MK_LOB);
    if (mark_at < 0 && mk && g.mo[k].el_act == marte::EM_PULL) {
      mark_at = f;
      mark_r = mk->r;
      mid = mk->pos;
      p0[0] = g.pl[0].pos;
      p0[1] = g.pl[1].pos;
      shot("diavolo_cerchio");
    }
    if (mark_at >= 0 && f == mark_at + 20) moved_before = dist2d(g.pl[0].pos, p0[0]);
    if (mark_at >= 0 && f == mark_at + 75) {
      shot("diavolo_risucchio");
      break;
    }
  }
  // (In the 39 frames of pull up to the picture, at 2.2 m/s, less the push of the stone that hits it on the way.)
  const float d0a = dist2d(p0[0], mid), d0b = dist2d(g.pl[0].pos, mid), d1 = dist2d(g.pl[1].pos, p0[1]);
  snprintf(buf, sizeof(buf), "il cerchio di %.1f m; nei primi 20 fotogrammi l'eroe dentro resta fermo (%.2f m), poi e' tirato da %.2f a %.2f m dal centro; "
           "quello fuori si sposta di %.2f m", (double)mark_r, (double)moved_before, (double)d0a, (double)d0b, (double)d1);
  EXPECT(mark_at >= 0 && fabsf(mark_r - 4.0f) < 0.01f && moved_before < 0.01f && d0b < d0a - 0.6f && d1 < 0.01f, buf);

  // The stones: a hero held on their circle (2.2 m) is hit once in a pull, one held at 3.4 m (in the circle, but
  // away from the stones) is not.
  quiet();
  const Vec3 at[2] = { c + v3(marte::DEVIL_STONE_R, 0.0f, 0.0f), c + v3(-3.4f, 0.0f, 0.0f) };
  for (int i = 0; i < 2; ++i) put(i, at[i]);
  const int k2 = elite_at(MO_DIAVOLETTO, c);
  float took[2] = { 0, 0 };
  int hits0 = 0, pulled = -1;
  for (int f = 0; f < 300 && k2 >= 0; ++f) {
    for (int i = 0; i < 2; ++i) put(i, at[i]);
    const Hits h = step_hits();
    for (int i = 0; i < 2; ++i) took[i] += h.dmg[i];
    hits0 += h.dmg[0] > 0.0f;
    if (pulled < 0 && g.mo[k2].el_act == marte::EM_PULL) pulled = f;
    if (pulled >= 0 && f == pulled + marte::PULL_WARN + 40) shot("diavolo_sassi");
    if (pulled >= 0 && g.mo[k2].el_act != marte::EM_PULL) break;
  }
  const float stone = k2 >= 0 ? g.mo[k2].dmg * 1.6f : 0.0f;
  snprintf(buf, sizeof(buf), "durante il risucchio i sassi colpiscono l'eroe sul loro giro %d volta: %.1f (%.1f); quello a 3,4 m niente (%.1f)", hits0,
           (double)took[0], (double)stone, (double)took[1]);
  EXPECT(pulled >= 0 && hits0 == 1 && fabsf(took[0] - stone) < 0.01f && took[1] == 0.0f, buf);

  // Its swarm: four devils when its time comes, if there is room.
  quiet();
  const int k3 = elite_at(MO_DIAVOLETTO, c);
  if (k3 >= 0) g.mo[k3].el_swarm = 1;
  step();
  snprintf(buf, sizeof(buf), "quando e' ora chiama %d diavoletti", count_summoned(MO_DIAVOLETTO));
  EXPECT(k3 >= 0 && count_summoned(MO_DIAVOLETTO) == 4, buf);

  // A ravine under it (it flies over the ravines): the pull stops half a metre short of the edge, whoever stands still
  // in its circle never falls in (revision of 0.8: they were pulled in). A ravine of 3x3 cells under the devil, the
  // hero 3.2 m away (1.7 m from the edge).
  start_marte(0, 1, "0");
  const Vec3 ca = arena(9, 7);
  cells(ca.x - 1.0f, ca.z - 1.0f, ca.x + 1.0f, ca.z + 1.0f, C_PIT);
  const PullEdge pa = pull_edge_scene(ca, ca + v3(3.2f, 0.0f, 0.0f));
  snprintf(buf, sizeof(buf), "il diavolo sopra un burrone di 3x3 caselle, l'eroe fermo a 3,2 m: risucchio %d, tirato di %.2f m, fino a %.2f m dall'orlo; "
           "caduto %d", pa.pulled, (double)pa.moved, (double)pa.gap, pa.fell);
  EXPECT(pa.pulled && !pa.fell && pa.moved > 1.0f && pa.gap >= 0.4f && pa.gap <= 0.6f, buf);
  // The real Dune Rosse, zone 3 (the plain of the devil): its ravine to the north-east, the devil over the east end of
  // its widest row, a hero standing 1 to 2.5 m east of the edge.
  int ex = -1, ez = -1, falls = 0, pulls = 0, tries = 0;
  float least = 9.0f, most = 0.0f;
  for (int t = 0; t < 4; ++t) {
    bool in = start_marte(0, 1, "0");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    if (!in || !ravine_row(&ex, &ez)) continue;
    tries++;
    const Vec3 over = cell_center(&g.L, ex, ez), h = over + v3(0.5f + 1.0f + 0.5f * (float)t, 0.0f, 0.0f);
    const PullEdge pr = pull_edge_scene(over, h);
    falls += pr.fell;
    pulls += pr.pulled;
    least = fminf(least, pr.gap);
    most = fmaxf(most, pr.gap);
  }
  snprintf(buf, sizeof(buf), "Dune Rosse vere, zona 3: il diavolo sopra il burrone a nord-est (riga %d, colonna %d), l'eroe fermo da 1 a 2,5 m dall'orlo: "
           "%d prove, %d risucchi, cadute %d; arriva fino a %.2f-%.2f m dall'orlo", ez + 1, ex + 1, tries, pulls, falls, (double)least, (double)most);
  EXPECT(tries == 4 && pulls == 4 && falls == 0 && least >= 0.4f && most <= 0.6f, buf);

  // Slower than any hero runs, also in a cobweb (half speed: 2.35-2.5 m/s): every hero in a cobweb 2.5 m from the
  // devil, running straight away with the stick right out while it pulls, gets farther from it (revision of 0.8: at
  // 2.6 m/s whoever was in a cobweb was pulled in). The stones' pushes taken away: only the pull and the legs.
  bool all_away = true;
  int wn = snprintf(buf, sizeof(buf), "in una ragnatela, correndo via dal diavolo che tira, in un secondo:");
  for (int ch = 0; ch < NCHARS; ++ch) {
    const char who[2] = { (char)('0' + ch), 0 };
    start_marte(0, 1, who);
    const Vec3 cw = arena(9, 7), hw = cw + v3(2.5f, 0.0f, 0.0f);
    web_new(g, hw, 3.0f, 2000);
    put(0, hw);
    const int kw = elite_at(MO_DIAVOLETTO, cw);
    float d0 = -1.0f, d1 = -1.0f;
    for (int f = 0, t0 = -1; f < 400 && kw >= 0 && d1 < 0.0f; ++f) {
      const Monster& m = g.mo[kw];
      const bool pulling = m.el_act == marte::EM_PULL && m.el_t > marte::PULL_WARN;
      if (!pulling && t0 < 0) put(0, hw);
      g_pads[0].lx = pulling ? 1.0f : 0.0f;
      g.pl[0].kx = g.pl[0].kz = 0.0f;
      step();
      top_up();
      if (pulling && t0 < 0) {
        t0 = f;
        d0 = dist2d(g.pl[0].pos, cw);
      }
      if (t0 >= 0 && f == t0 + 60) d1 = dist2d(g.pl[0].pos, cw);
    }
    memset(g_pads, 0, sizeof(g_pads));
    all_away &= d0 > 0.0f && d1 > d0 + 0.05f && web_at(g, g.pl[0].pos);
    wn += snprintf(buf + wn, sizeof(buf) - (size_t)wn, " %s %+.2f m (da %.2f m);", CHARS[ch].name, (double)(d1 - d0), (double)d0);
  }
  EXPECT(all_away, buf);

  // In a storm's wind it goes faster, but never as fast as a hero runs (4.7-5 m/s): running away from it one gets
  // away (revision of 0.8: 5.9 m/s); the little devils go faster than the heroes in the wind.
  const float calm_v = devil_chase(true, false), wind_v = devil_chase(true, true), small_v = devil_chase(false, true);
  float slowest = 1e30f;
  for (int ch = 0; ch < NCHARS; ++ch) slowest = fminf(slowest, CHARS[ch].speed);
  snprintf(buf, sizeof(buf), "il diavolo di polvere dietro un eroe: con la calma %.2f m/s, nel vento %.2f m/s (l'eroe piu' lento %.2f); un diavoletto nel "
           "vento %.2f m/s", (double)calm_v, (double)wind_v, (double)slowest, (double)small_v);
  EXPECT(calm_v > 3.0f && wind_v > calm_v + 0.3f && wind_v < slowest - 0.1f && small_v > slowest, buf);
}

// --- 9) giant spider ---------------------------------------------------------------------------------------

// The giant spider 5 m from hero 0 in an arena: the frame its circle appears, where and how big; with
// `leave` hero 0 walks away. The frames to the hit, the damage, the cobwebs after it landed.
struct GreatLeap { int mark_at, hit_after, webs; float r, off, dmg; };
static GreatLeap giant_spider_scene(bool leave) {
  GreatLeap o = { -1, -1, 0, 0.0f, 99.0f, 0.0f };
  start_marte(1, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite_at(MO_RAGNO, c + v3(5.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  bool landed = false;
  for (int f = 0; f < 600; ++f) {
    if (o.mark_at < 0 || !leave) put(0, c);
    const Hits h = step_hits();
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, c);
      if (leave) g_pads[0].lx = -1.0f;
      if (!leave) shot("ragno_gigante_cerchio");
    }
    if (o.mark_at >= 0 && f == o.mark_at + 25) memset(g_pads, 0, sizeof(g_pads));
    if (o.mark_at >= 0 && f == o.mark_at + 75 && !leave) shot("ragno_gigante_balzo");
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else if (h.dmg[0] > 0.0f && !landed) {
      o.dmg += h.dmg[0];
    }
    if (o.mark_at >= 0 && !landed && m.el_act == EM_NONE) {
      landed = true;
      o.webs = count_marks(MK_WEB);
      if (!leave) shot("ragno_gigante_ragnatele");
      break;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("9) ragno gigante: il balzo del ragno; il gran balzo sul cerchio segnato sotto l'eroe, chi resta e' colpito, chi esce no; tre ragnatele a ventaglio; "
          "a meta' vita tre ragni") {
  const GreatLeap a = giant_spider_scene(false);
  snprintf(buf, sizeof(buf), "a 5 m: il cerchio di %.1f m sull'eroe (a %.2f m); il balzo arriva dopo %d fotogrammi: %.1f di danno, una volta; %d ragnatele", (double)a.r,
           (double)a.off, a.hit_after, (double)a.dmg, a.webs);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - 1.6f) < 0.01f && a.off < 0.05f && a.hit_after >= 85 && a.hit_after <= 95 && a.dmg > 0.0f && a.webs == 3, buf);
  const GreatLeap b = giant_spider_scene(true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va: il balzo non lo prende (%.1f di danno); le ragnatele ci sono lo stesso (%d)", (double)b.dmg, b.webs);
  EXPECT(b.mark_at >= 0 && b.hit_after < 0 && b.dmg == 0.0f && b.webs == 3, buf);

  // From 3.5 m: the spiders' leap, bigger: reared up with its lane marked, then along it.
  start_marte(1, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite_at(MO_RAGNO, c + v3(3.5f, 0.0f, 0.0f));
  int lane_at = -1, hit_after = -1, state = -1;
  float took = 0.0f;
  for (int f = 0; f < 200 && k >= 0; ++f) {
    put(0, c);
    const Hits h = step_hits();
    if (lane_at < 0 && newest(MK_LANE)) {
      lane_at = f;
      state = g.mo[k].state;
      shot("ragno_gigante_impennato");
    }
    if (h.dmg[0] > 0.0f && lane_at >= 0 && hit_after < 0) hit_after = f - lane_at;
    took += lane_at >= 0 && hit_after >= 0 && f - lane_at <= hit_after ? h.dmg[0] : 0.0f;
    if (hit_after >= 0) break;
  }
  snprintf(buf, sizeof(buf), "a 3,5 m il balzo del ragno: si impenna (stato %d) con la corsia segnata, colpisce dopo %d fotogrammi: %.1f (%.1f)", state, hit_after,
           (double)took, k >= 0 ? (double)g.mo[k].dmg : 0.0);
  EXPECT(lane_at >= 0 && state == marte::SPIDER_REAR && hit_after >= 36 && hit_after <= 50 && k >= 0 && fabsf(took - g.mo[k].dmg) < 0.01f, buf);

  start_marte(1, 1, "0");
  const Vec3 c2 = arena(9, 7);
  put(0, c2);
  const int k2 = elite_at(MO_RAGNO, c2 + v3(5.0f, 0.0f, 0.0f));
  if (k2 >= 0) g.mo[k2].hp = g.mo[k2].hp_max * 0.6f;
  step();
  const int before = count_summoned(MO_RAGNO);
  if (k2 >= 0) g.mo[k2].hp = g.mo[k2].hp_max * 0.45f;
  step();
  const int after = count_summoned(MO_RAGNO);
  if (k2 >= 0) g.mo[k2].hp = g.mo[k2].hp_max * 0.2f;
  step();
  snprintf(buf, sizeof(buf), "a 60%% della vita %d ragni, sotto la meta' %d, piu' sotto %d (una volta sola)", before, after, count_summoned(MO_RAGNO));
  EXPECT(k2 >= 0 && before == 0 && after == 3 && count_summoned(MO_RAGNO) == 3, buf);
}

// --- 10) armoured rover ------------------------------------------------------------------------------------

// The armoured rover 1.8 m from hero 0: its drill all round. how 0: hero 0 stays; 1: when the circle appears
// hero 0 walks out of it; 2: hero 0 jumps as it bites. The frame of the circle and its radius, the frames to
// the bite, the damage, the frame the drill stops, the drill's sounds.
struct Ring { int mark_at, hit_after, end; float r, dmg; DrillSound snd; };
static Ring ring_scene(int how) {
  Ring o = { -1, -1, -1, 0.0f, 0.0f, { -1, -1, 0, 0 } };
  start_marte(2, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite_at(MO_ROVER, c + v3(-1.8f, 0.0f, 0.0f));
  if (k < 0) return o;
  const Monster& m = g.mo[k];
  bool jumped = false;
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 200; ++f) {
    if (o.mark_at < 0 || how == 0 || (how == 2 && !jumped)) put(0, c);
    if (how == 2 && !jumped && m.el_act == marte::EM_DRILL_RING && m.el_t == marte::RING_WIND - 8) {
      jump(0);
      jumped = true;
    }
    const int heard = g_snd[SND_DRILL];
    const Hits h = how == 2 ? step_jump() : step_hits();
    drill_heard(&o.snd, f, heard);
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk && m.el_act == marte::EM_DRILL_RING) {
      o.mark_at = f;
      o.r = mk->r;
      if (how == 1) g_pads[0].lx = 1.0f;
      if (how == 0) shot("rover_corazzato_trapano");
    }
    if (how == 1 && o.mark_at >= 0 && f == o.mark_at + 25) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.hit_after < 0 && o.mark_at >= 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else {
      o.dmg += h.dmg[0];
    }
    if (o.mark_at >= 0 && m.el_act == EM_NONE) {
      o.end = f;
      break;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("10) rover corazzato: due cariche di fila, ognuna con la sua corsia segnata prima; il trapano a giro intero nel cerchio segnato; "
          "a 2/3 e a 1/3 della vita due sputasabbia") {
  start_marte(2, 1, "0");
  const Vec3 c = arena(9, 7);
  put(0, c);
  const int k = elite_at(MO_ROVER, c + v3(6.0f, 0.0f, 0.0f));
  int lanes = 0, hits = 0, unmarked = 0, act_end = -1;
  float first = 0.0f;
  bool begun = false;
  for (int f = 0; f < 900 && k >= 0; ++f) {
    put(0, c);
    const Hits h = step_hits();
    lanes += begun ? born_marks(MK_LANE) : 0;
    if (!begun && g.mo[k].el_act == marte::EM_TWO_CHARGES) {
      begun = true;
      lanes = count_marks(MK_LANE);
      shot("rover_corazzato_corsia");
    }
    if (h.dmg[0] > 0.0f) {
      if (!hits) first = h.dmg[0];
      hits++;
      if (!count_marks(MK_LANE) && g.mo[k].el_act == marte::EM_TWO_CHARGES) unmarked++;
    }
    if (begun && g.mo[k].el_act == EM_NONE) {
      act_end = f;
      break;
    }
  }
  const float want = k >= 0 ? g.mo[k].dmg * 0.75f : 0.0f;
  snprintf(buf, sizeof(buf), "le due cariche: %d corsie segnate, %d colpi all'eroe fermo (%d senza una corsia a terra), il primo da %.1f (%.1f), finite al "
           "fotogramma %d", lanes, hits, unmarked, (double)first, (double)want, act_end);
  EXPECT(begun && lanes == 2 && hits >= 1 && unmarked == 0 && fabsf(first - want) < 0.01f && act_end > 0, buf);

  const Ring a = ring_scene(0);
  const float ring = k >= 0 ? g.mo[k].dmg * 0.8f : 0.0f;
  snprintf(buf, sizeof(buf), "a 1,8 m dall'eroe il trapano a giro intero: il cerchio di %.1f m segnato, il morso dopo %d fotogrammi: %.1f (%.1f); "
           "il suono chiesto %d volte, dal fotogramma %d (segno %d) al %d (fermo al %d), al piu' ogni %d",
           (double)a.r, a.hit_after, (double)a.dmg, (double)ring, a.snd.n, a.snd.first, a.mark_at, a.snd.last, a.end, a.snd.gap);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - marte::DRILL_RING_R) < 0.01f && a.hit_after >= marte::RING_WIND - 2 && a.hit_after <= marte::RING_WIND + 2 &&
             fabsf(a.dmg - ring) < 0.01f && a.end > a.mark_at && drill_heard_ok(a.snd, a.mark_at, a.end),
         buf);
  const Ring b = ring_scene(1), j = ring_scene(2);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe ne esce: niente (%.1f); saltando gli passa sopra (%.1f)", (double)b.dmg, (double)j.dmg);
  EXPECT(b.mark_at >= 0 && b.dmg == 0.0f && j.mark_at >= 0 && j.dmg == 0.0f, buf);

  start_marte(2, 1, "0");
  const Vec3 c2 = arena(9, 7);
  put(0, c2 + v3(12.0f, 0.0f, 0.0f));
  const int k2 = elite_at(MO_ROVER, c2 + v3(-6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.7f, 0.6f, 0.3f };
  for (int s = 0; s < 3 && k2 >= 0; ++s) {
    g.mo[k2].hp = g.mo[k2].hp_max * HP[s];
    step();
    n[s] = count_summoned(MO_SPUTASABBIA);
  }
  snprintf(buf, sizeof(buf), "sputasabbia chiamati: a 70%% della vita %d, a 60%% %d, a 30%% %d", n[0], n[1], n[2]);
  EXPECT(k2 >= 0 && n[0] == 0 && n[1] == 2 && n[2] == 4, buf);
}

// --- 11) mini-bosses on foot: they get to every corner ----------------------------------------------------

TEST_CASE("11) mini-boss a piedi: dovunque stia fermo un eroe nell'ultima zona delle mappe di Marte, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_marte(map, 1, "1");                   // (Mochi: the toughest)
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    if (!in || type < 0 || MONS[type].flying) {
      snprintf(buf, sizeof(buf), "%s: il mini-boss (%s) vola: arriva dappertutto", g.L.name, type >= 0 ? MONS[type].elite_name : "nessuno");
      EXPECT(in && type >= 0 && MONS[type].flying, buf);
      continue;
    }
    // Every cell one walks on at ground level, the hero standing in its middle: the mini-boss comes
    // from where it arrives (the spawn point farthest from the hero) and hits.
    int cells = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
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

TEST_CASE("12) quanti triangoli: ogni mostro di Marte tra 400 e 1000 in ogni posa, i mini-boss con corona e finiture al piu' 350 in piu'") {
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_MARTE) continue;
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(type)) continue;
      start_marte(0, 1, "0");
      const Vec3 c = arena(9, 6);
      put(0, c + v3(3.0f, 0.0f, 0.0f));
      const int k = elite ? elite_at(type, c) : spawn_at(type, c);
      for (int f = 0; f < 600 && k >= 0; ++f) {
        put(0, c + v3(f < 300 ? 3.0f : 1.6f, 0.0f, 0.0f));   // (near too: the drills)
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

// A free spot of the current zone (no obstacle, ravine or bush within r) as near as possible to the
// middle of the zone, for the pictures on the maps as they are.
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

TEST_CASE("13) (con --immagini) tutti i mostri di Marte insieme sulle tre mappe, anche nella tempesta") {
  if (!g_shots) return;
  for (int map = 0; map < 3; ++map) {
    // The four, then the three mini-bosses, standing in a row in front of the heroes (the sand spitter
    // out of the ground, aiming).
    start_marte(map, 2, "01");
    Vec3 c;
    if (!open_spot(3.0f, &c)) continue;
    char name[64];
    for (int pass = 0; pass < 3; ++pass) {
      quiet();
      put(0, c + v3(-1.2f, 0.0f, 2.8f));
      put(1, c + v3(1.2f, 0.0f, 2.8f));
      if (pass == 2) storm_now(D_HALF_PI);                // the family again, in a storm's wind
      static const int KIND[4] = { MO_RAGNO, MO_SPUTASABBIA, MO_DIAVOLETTO, MO_ROVER };
      for (int j = 0; j < 4; ++j) {
        if (pass == 1 && !monster_elite_ok(KIND[j])) continue;
        const Vec3 at = c + (pass != 1 ? v3(-3.0f + 2.0f * (float)j, 0.0f, -0.5f) : v3(-3.6f + 2.4f * (float)(j > 1 ? j - 1 : j), 0.0f, -1.2f));
        const int k = pass != 1 ? spawn_at(KIND[j], at) : elite_at(KIND[j], at);
        if (k < 0) continue;
        Monster& m = g.mo[k];
        m.cd = m.el_cd = 100000;
        m.el_swarm = 100000;
        m.yaw = yaw_of(c.x - at.x, c.z + 2.8f - at.z);
        if (KIND[j] == MO_SPUTASABBIA) {                   // out of the ground
          m.under = 0;
          m.state = marte::SAND_JET;
          m.windup = m.state_t = 100000;
        }
      }
      for (int f = 0; f < (pass == 2 ? 60 : 20); ++f) {
        put(0, c + v3(-1.2f, 0.0f, 2.8f));
        put(1, c + v3(1.2f, 0.0f, 2.8f));
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive && g.mo[k].type != MO_SPUTASABBIA) {
            g.mo[k].vx = g.mo[k].vz = 0.0f;
            g.mo[k].cd = 100000;
          }
        step_hits();
      }
      snprintf(name, sizeof(name), "%s_marte%d", pass == 0 ? "famiglia" : (pass == 1 ? "mini_boss" : "famiglia_tempesta"), map + 1);
      shot(name);
    }
    // The mini-boss of the map in action, with a storm: half a minute, a picture every five seconds.
    bool in = true;
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.storm_next = 200;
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
        snprintf(name, sizeof(name), "minibossmarte%d_%02d", map + 1, f / 300);
        shot(name);
      }
    }
  }
}

// --- 14) and 15) the automatic players ------------------------------------------------------------------------

// A whole map played by n automatic players from its start (a new game: heroes of level 1; the cards
// on, as in the game), until it is completed or `limit` frames: how long, falls, zones replayed, maps
// restarted from the start, and how long its mini-boss lasted, from its arrival to its defeat (the last
// time it came; -1: it never came). With TRACCIA_DANNI every hit they take, with who is around.
struct MapRun { bool won; int frames, deaths, wipes, restarts, mb_frames; };
static MapRun map_run(int idx, int n, const char* chars, int limit) {
  MapRun r = { false, 0, 0, 0, 0, -1 };
  int mb_from = -1;
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  const bool trace = getenv("TRACCIA_DANNI") != 0;
  const bool no_storms = getenv("TEMPESTE") && !strcmp(getenv("TEMPESTE"), "0");
  const bool zones = getenv("TRACCIA_ZONE") != 0;
  int zone = -1, phase = -1, boss = -1, storm_frames = 0;
  for (int f = 0; f < limit; ++f) {
    if (no_storms) calm();
    if (zones && (g.zone != zone || g.phase != phase || (miniboss_find(g) >= 0) != (boss >= 0))) {
      printf("    f%6d zona %d fase %d mini-boss %s, vento finora %d fotogrammi, vita %.0f\n", f, g.zone + 1, g.phase,
             miniboss_find(g) >= 0 ? "si" : "no", storm_frames, (double)g.pl[0].hp);
      zone = g.zone;
      phase = g.phase;
      boss = miniboss_find(g);
    }
    if (storm_on(g)) storm_frames++;
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    float hp0[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp0[i] = g.pl[i].hp;
    game_update(g, pads);
    for (int i = 0; trace && i < n; ++i) {
      const Player& p = g.pl[i];
      if (!(p.hp < hp0[i] - 0.01f)) continue;
      printf("    f%6d z%d G%d %3.0f->%3.0f%s |", f, g.zone + 1, i + 1, (double)hp0[i], (double)p.hp, p.alive ? "" : " GIU'");
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive && dist2d(m.pos, p.pos) <= 8.0f)
          printf(" %s%s s%d a%d %.1f", MONS[m.type].word, m.elite ? "*" : "", m.state, m.el_act, (double)dist2d(m.pos, p.pos));
      }
      printf("%s\n", storm_on(g) ? " | vento" : "");
    }
    const bool mb = miniboss_find(g) >= 0;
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

TEST_CASE("14) i giocatori automatici battono i mini-boss di Marte, in due, con le tempeste") {
  for (int map = 0; map < 3; ++map) {
    save_slot_new(0);
    bool in = start_marte(map, 2, "02");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    g.storm_next = 600;
    g.spawn_wait = 0;                                     // (the waves are over: the mini-boss comes)
    g.wave = g.L.zones[g.zone].nwaves - 1;
    const int deaths0 = g.deaths;
    int done = -1, seen = -1;
    for (int f = 0; f < 6000 && done < 0; ++f) {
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

TEST_CASE("15) i giocatori automatici finiscono le tre mappe di Marte in 1, 2 e 4, senza cadere mai tutti insieme (le durate accanto a quelle della Luna, "
          "mini-boss compresi)") {
  static const char* const CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps: also when this case runs alone)
  int moon[2] = { 1 << 30, 0 }, moon_mb[3][2];
  for (int p = 0; p < 3; ++p) {
    moon_mb[p][0] = 1 << 30;
    moon_mb[p][1] = 0;
  }
  for (int i = 0; i < maps_count(); ++i) {                // the Moon, measured in the same way: for the comparison
    if (maps_world(i) != WORLD_LUNA || maps_is_boss(i)) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[p], 40000);
      moon[0] = r.frames < moon[0] ? r.frames : moon[0];
      moon[1] = r.frames > moon[1] ? r.frames : moon[1];
      moon_mb[p][0] = r.mb_frames < moon_mb[p][0] ? r.mb_frames : moon_mb[p][0];
      moon_mb[p][1] = r.mb_frames > moon_mb[p][1] ? r.mb_frames : moon_mb[p][1];
    }
  }
  int spider = 0;
  for (int k = 0; k < 3; ++k)
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(marte_map(k), N[p], CH[p], 40000);
      snprintf(buf, sizeof(buf), "%s con %d giocatori automatici: %s in %d fotogrammi (%.1f minuti; la Luna da %d a %d), cadute %d, zone rifatte %d, "
               "mappe da capo %d; il mini-boss %.0f s (la Luna da %.0f a %.0f)", g.L.name, N[p], r.won ? "finita" : "NON finita", r.frames,
               (double)r.frames / 3600.0, moon[0], moon[1], r.deaths, r.wipes, r.restarts, (double)r.mb_frames / 60.0, (double)moon_mb[p][0] / 60.0,
               (double)moon_mb[p][1] / 60.0);
      EXPECT(r.won && r.wipes <= (N[p] == 1 ? 1 : 0) && r.restarts == 0 && r.frames < 24000 && r.mb_frames > 0, buf);     // (1.0: alone a fall is the zone again)
      if (g.L.miniboss == MO_RAGNO) spider += r.mb_frames;
    }
  // The giant spider stands still a while in every leap (rearing up, the great leap, landing): with the health of
  // the royal scorpion (x16) it lasted 14, 18 and 17 s against the 21-41 of the others (revision of 0.8).
  snprintf(buf, sizeof(buf), "il ragno gigante resiste in media %.1f s con 1, 2 e 4 giocatori automatici (almeno 20)", (double)spider / 3.0 / 60.0);
  EXPECT(spider >= 3 * 20 * 60, buf);
  game_set_cards_enabled(g, false);
}

// --durate: the maps of the Moon and of Mars with 1, 2 and 4 automatic players (heroes EROI1, EROI2).
static void durations(void) {
  static const char* CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  if (getenv("EROI1")) CH[0] = getenv("EROI1");
  if (getenv("EROI2")) CH[1] = getenv("EROI2");
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps)
  for (int i = 0; i < maps_count(); ++i) {
    if ((maps_world(i) != WORLD_LUNA && maps_world(i) != WORLD_MARTE) || maps_is_boss(i)) continue;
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

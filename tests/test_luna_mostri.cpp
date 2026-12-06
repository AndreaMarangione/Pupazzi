// Tests of the Moon's monsters and mini-bosses (0.7, slice L1: see docs/pianeti/luna.md): every
// monster of the Moon comes out and acts for 20 seconds on the first map of the Moon without
// leaving the grid; every mini-boss arrives in the last zone and acts; the same fight twice. The
// game without a frontend (like test_rules) and a save in a temporary directory. L1 adds here the
// tests of the final monsters.
//   make build/native/test_luna_mostri && ./build/native/test_luna_mostri
#include "game/sim/game_int.h"
#include "game/view/view.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_luna_mostri_XXXXXX";
static char buf[600];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int luna_map(int k) {      // the k-th map of the Moon (3: the worm's arena)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && k-- == 0) return i;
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

// Map `map` of the Moon with n players, in the fight of the first zone, with nobody around.
static bool start_luna(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, luna_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_LUNA;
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
  return g.phase == PH_FIGHT && g.zone == z;
}

// What happened in a run: monsters that left the grid (or went to NaN), hits on the heroes, how far
// the monsters went in all, the most seen at once.
struct Run {
  int outside, hits, most;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their
// health is put back every frame, the hits are counted).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0.0f, 1469598103934665603ull };
  Vec3 last[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) last[k] = g.mo[k].pos;
  for (int f = 0; f < frames; ++f) {
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    int alive = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (!m.alive) continue;
      alive++;
      int cx, cz;
      if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) r.outside++;
      r.walked += dist2d(m.pos, last[k]);
      last[k] = m.pos;
    }
    r.most = alive > r.most ? alive : r.most;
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

TEST_CASE("1) ogni mostro della Luna esce e agisce per 20 secondi sulla prima mappa senza uscire dalla griglia") {
  game_init(g);                 // (it reads the maps)
  EXPECT(luna_map(0) >= 0 && luna_map(3) >= 0 && maps_is_boss(luna_map(3)), "le mappe della Luna ci sono: tre e l'arena del verme");
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_LUNA) continue;
    const bool in = start_luna(0, 2, "01");
    int out = 0;
    for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
    const Run r = fight(1200);
    snprintf(buf, sizeof(buf), "%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla griglia %d",
             MONS[type].name, out, r.hits, (double)r.walked, r.outside);
    EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && (r.hits > 0 || r.walked > 4.0f), buf);
  }
}

TEST_CASE("2) ogni mini-boss della Luna arriva nell'ultima zona e agisce per 20 secondi") {
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_LUNA || !monster_elite_ok(type)) continue;
    bool in = start_luna(0, 2, "01");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int k = in ? miniboss_spawn(g, type) : -1;
    if (k >= 0) g.mo[k].rise = 0;
    const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
    const Run r = fight(1200);
    snprintf(buf, sizeof(buf), "%s: nella zona 3 (%d), vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d",
             MONS[type].elite_name, in, (double)hp0, r.hits, (double)r.walked, r.outside);
    EXPECT(in && k >= 0 && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && (r.hits > 0 || r.walked > 4.0f), buf);
  }
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri della Luna insieme, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    start_luna(0, 2, "01");
    for (int type = 0; type < MO_NTYPES; ++type)
      if (MONS[type].world == WORLD_LUNA) monster_spawn(g, type, false, 0);
    h[run] = fight(900).hash;
  }
  snprintf(buf, sizeof(buf), "15 s con un mostro per tipo: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  save_open(g_base);
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  const int failed = run_tests(argc, argv);
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

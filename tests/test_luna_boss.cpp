// Tests of the Moon's boss, the worm of the craters (0.7, slice L2: see docs/pianeti/luna.md): its
// arena loads with the dens, the worm starts under one of them, comes out, throws its stones and goes
// back under the ground (where nothing reaches it); it can be beaten, and beating it the journey goes
// on (Mars still to come); the bots fight it; the same fight twice. The game without a frontend (like
// test_boss) and a save in a temporary directory. L2 adds here the tests of the final worm.
//   make build/native/test_luna_boss && ./build/native/test_luna_boss
#include "game/sim/game_int.h"
#include "game/sim/worlds/luna.h"
#include "game/view/view.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_luna_boss_XXXXXX";
static char buf[600];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(int world) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == world && maps_is_boss(i)) return i;
  return -1;
}

// The worm's arena with n players, nobody else around; the heroes never go down unless the test
// wants it (health put back every frame by keep_alive).
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(WORLD_LUNA), n, chars);
  step(3);
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  return g.screen == SC_PLAY && g.L.world == WORLD_LUNA && g.L.boss == BOSS_VERME;
}

static void keep_alive(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

TEST_CASE("1) l'arena del verme: le sei tane e il verme sotto una di esse") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  bool dens = g.L.ndens == 6;
  for (int d = 0; d < g.L.ndens; ++d) dens &= g.L.dens[d].n >= 1 && g.L.dens[d].n <= LV_MAX_DEN_CELLS && g.L.dens[d].r > 0.4f;
  const bool at_den = b.den >= 0 && b.den < g.L.ndens && dist2d(b.pos, g.L.dens[b.den].c) < 0.01f;
  snprintf(buf, sizeof(buf), "arena caricata (%d), %d tane; il verme: vivo %d, sotto terra %d, nella tana %d, vita %.0f", in, g.L.ndens,
           b.alive, b.under, b.den, (double)b.hp);
  EXPECT(in && dens && b.alive && b.type == BOSS_VERME && b.under && at_den && b.hp > 0.0f, buf);
  // Under the ground nothing reaches it.
  const float hp = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  EXPECT(g.boss.hp == hp, "sotto terra i colpi non lo toccano (Boss::under)");
}

TEST_CASE("2) il verme esce, lancia i sassi e torna sotto terra") {
  arena(2, "01");
  int out_at = -1, stone_at = -1, back_at = -1, shots = 0;
  for (int f = 0; f < 2400; ++f) {
    step();
    keep_alive();
    if (out_at < 0 && !g.boss.under) out_at = f;
    for (int i = 0; i < MAX_SHOTS; ++i)
      if (g.sh[i].alive && g.sh[i].kind == SK_STONE && g.sh[i].owner == -2) {
        if (stone_at < 0) stone_at = f;
        shots++;
      }
    if (out_at >= 0 && back_at < 0 && g.boss.under) back_at = f;
  }
  snprintf(buf, sizeof(buf), "fuori al fotogramma %d, primo sasso al %d, di nuovo sotto terra al %d", out_at, stone_at, back_at);
  EXPECT(out_at >= 0 && stone_at > out_at && back_at > stone_at && shots > 0, buf);
}

TEST_CASE("3) battuto a forza di colpi: la mappa finisce, il messaggio, e il viaggio va avanti (Marte in arrivo)") {
  arena(1, "0");
  int frames = 0;
  for (; frames < 20000 && g.boss.alive; ++frames) {
    if (!g.boss.under) damage_boss(g, 40.0f, 0, false);
    step();
    keep_alive();
  }
  bool msg = false;
  for (int f = 0; f < 1500 && g.phase != PH_MAP_DONE; ++f) {
    msg |= !strcmp(g.msg, "VERME SCONFITTO!");
    // the arena's waves over (as at the end of a fight: nobody more comes)
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
    g.wave = g.L.zones[g.zone].nwaves > 0 ? g.L.zones[g.zone].nwaves - 1 : 0;
    g.spawn_wait = 0;
    step();
    keep_alive();
  }
  snprintf(buf, sizeof(buf), "il verme cade dopo %d fotogrammi (%s), fine della mappa %d, Marte %s", frames, msg ? "VERME SCONFITTO!" : "nessun messaggio",
           g.phase == PH_MAP_DONE, planet_state(WORLD_MARTE) == PLANET_SOON ? "IN ARRIVO" : "?");
  EXPECT(!g.boss.alive && msg && g.phase == PH_MAP_DONE && planet_state(WORLD_MARTE) == PLANET_SOON && save_data()->maps_open[WORLD_MARTE] == 1, buf);
}

TEST_CASE("4) i giocatori automatici lo combattono: gli tolgono vita e lo evitano") {
  arena(4, "0123");
  const float hp0 = g.boss.hp;
  int falls = 0;
  const int deaths0 = g.deaths;
  for (int f = 0; f < 3600 && g.boss.alive && g.screen == SC_PLAY; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 4);
    game_update(g, pads);
  }
  falls = g.deaths - deaths0;
  snprintf(buf, sizeof(buf), "4 giocatori automatici per 60 s: vita del verme da %.0f a %.0f, cadute %d", (double)hp0, (double)g.boss.hp, falls);
  EXPECT(g.boss.hp < hp0, buf);
}

TEST_CASE("5) la stessa lotta due volte, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    save_slot_new(0);
    arena(2, "02");
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 1500; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      x = (x ^ game_state_hash(g)) * 1099511628211ull;
    }
    h[run] = x;
  }
  snprintf(buf, sizeof(buf), "1500 fotogrammi con 2 giocatori automatici: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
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

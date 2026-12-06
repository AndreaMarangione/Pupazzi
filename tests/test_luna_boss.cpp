// Tests of the Moon's boss, the worm of the craters (0.7, slice L2: see docs/pianeti/luna.md and the
// head of game/sim/worlds/luna_verme.cpp): its arena and its dens, every attack marked on the ground
// before it hurts (the ring of the rise, the circles of the stones, the lane of the slam, the circle of
// the eruption: whoever stays in the mark is hurt, whoever leaves it is not), under the ground nothing
// reaches it, lying after the slam it takes more, the phases at 2/3 and 1/3 with the fleas and the card
// choice, never stuck nor out of its arena, beaten by 1, 2 and 4 bots, it beats a hero who stands still,
// the same fight twice. The game without a frontend (like test_boss) and a save in a temporary directory.
//   make build/native/test_luna_boss && ./build/native/test_luna_boss [--immagini DIR] [--lotte [N]]
//                                                                  [--ritardo F] [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for
//   example 01): only that fight, without the tests. --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/luna.h"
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

using namespace luna;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_luna_boss_XXXXXX";
static char buf[700];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the worm remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The worm's arena with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_LUNA && g.L.boss == BOSS_VERME;
}

static void keep_alive(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

static void put(int i, float x, float z) {
  Player& p = g.pl[i];
  p.pos = v3(x, 0.0f, z);
  p.vx = p.vz = p.kx = p.kz = p.vy = 0.0f;
  p.tvx = p.tvz = 0.0f;
  p.tramp_t = 0;
  p.grounded = true;
}

// --- fights: whole games with the bots ------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits, fleas;
  int acts[WA_COUNT];
  int hit_by[WA_COUNT + 2];       // hits taken during each move (WA_COUNT: the stones in flight after it, +1: fleas)
  int out_frames;                 // frames out of the ground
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
  int prev = WA_NONE;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && b.act != prev && b.act != WA_NONE) r.acts[b.act]++;
    prev = b.alive ? b.act : WA_NONE;
    if (b.alive && !b.under) r.out_frames++;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f) {
        r.hits++;
        bool flea = false;
        for (int k = 0; k < MAX_MONSTERS; ++k) flea |= g.mo[k].alive && dist2d(g.mo[k].pos, g.pl[i].pos) < 1.2f;
        r.hit_by[flea ? WA_COUNT + 1 : (b.act >= 0 && b.act < WA_COUNT ? b.act : WA_COUNT)]++;
      }
      hp[i] = g.pl[i].hp;
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d verme %5.1f %5.1f vita %4.0f az %d/%3d sotto %d tana %d fase %d bers %d |", f, (double)b.pos.x, (double)b.pos.z, (double)b.hp,
             b.act, b.act_t, b.under, b.den, b.stage + 1, b.target);
      for (int i = 0; i < n; ++i)
        printf(" G%d %5.1f %5.1f v %3.0f%s", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, (double)g.pl[i].hp, g.pl[i].alive ? "" : "x");
      printf(" mostri %d\n", count_monsters(g));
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
      const Fight r = fight(gr.n, gr.chars, gr.limit, 17 * k);
      printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti, fuori %.0f%%), cadute %d, zone rifatte %d, mappe da capo %d,"
             " colpi presi %d (uscita %d, sassi %d+%d, schianto %d, eruzione %d, pulci %d); uscite %d, raffiche %d, schianti %d, cacce %d,"
             " eruzioni %d, ruggiti %d%s\n",
             gr.n, gr.chars, k + 1, r.won ? "battuto" : "NON battuto", r.frames, (double)r.frames / 3600.0,
             100.0 * (double)r.out_frames / (double)(r.frames > 0 ? r.frames : 1), r.deaths, r.wipes, r.restarts, r.hits, r.hit_by[WA_RISE],
             r.hit_by[WA_VOLLEY], r.hit_by[WA_COUNT], r.hit_by[WA_SLAM], r.hit_by[WA_ERUPT], r.hit_by[WA_COUNT + 1], r.acts[WA_RISE],
             r.acts[WA_VOLLEY], r.acts[WA_SLAM], r.acts[WA_CHASE], r.acts[WA_ERUPT], r.acts[WA_ROAR], r.won ? "" : " (limite)");
      fflush(stdout);
    }
  }
  bot_set_lag(g, 0);
  game_set_cards_enabled(g, false);
}

// --- tests -----------------------------------------------------------------------------------------

TEST_CASE("1) l'arena del verme: le tane e il verme sotto una di esse") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  bool dens = g.L.ndens >= 2;
  for (int d = 0; d < g.L.ndens; ++d) dens &= g.L.dens[d].n >= 1 && g.L.dens[d].n <= LV_MAX_DEN_CELLS && g.L.dens[d].r > 0.4f;
  const bool at_den = b.den >= 0 && b.den < g.L.ndens && dist2d(b.pos, g.L.dens[b.den].c) < 0.01f;
  snprintf(buf, sizeof(buf), "arena caricata (%d), %d tane; il verme: vivo %d, sotto terra %d, nella tana %d, vita %.0f", in, g.L.ndens,
           b.alive, b.under, b.den, (double)b.hp);
  EXPECT(in && dens && b.alive && b.type == BOSS_VERME && b.under && at_den && b.hp > 0.0f, buf);
  const float hp = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  EXPECT(g.boss.hp == hp, "sotto terra i colpi non lo toccano (Boss::under)");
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
    printf("manca l'arena del verme\n");
    return 1;
  }
  const int failed = g_only ? 0 : run_tests(argc, argv);
  if (per > 0) fights(per, lag);
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

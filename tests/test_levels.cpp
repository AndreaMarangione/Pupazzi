// Tests of 0.6: hero levels and experience (table, where the experience comes from, when it goes to
// the heroes, levels fixed during a map, health and damage with the level, level 1 = the game of
// before), the twelve level cards (who is offered them, what they do), the power-ups left by the
// monsters (how often, where, how they are taken, how long they last) and the end-of-map screen.
// Uses the game without a frontend (like test_rules) and saves in a temporary directory.
//   make build/native/test_levels && ./build/native/test_levels [--immagini DIR] [--lingua xx]
// With --immagini it also writes the screens (PPM at 640x480, software renderer): end of map with
// the experience, a level gained and a new card (1 and 4 players), card choice with a level card.
#include "game/sim/game_int.h"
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

static Game& g = *game_create();   // the game under test (the game keeps no global state: the test owns it)
static View& v = *view_create();   // its view: camera and frames for the images

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;             // --immagini
static char g_base[64] = "/tmp/pupazzi_test_levels_XXXXXX";
static char buf[800];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static void press(int i, int b) {
  memset(g_pads, 0, sizeof(g_pads));
  step();
  g_pads[i].btn = (uint16_t)(1u << b);
  step();
  memset(g_pads, 0, sizeof(g_pads));
}

// No monsters and no waves: the test decides what happens.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

static void kill_player(int i) {
  Player& p = g.pl[i];
  p.invuln = 0;
  p.shield = false;
  p.leap_n = 0;
  hurt_player(g, i, 100000.0f, p.pos + v3(1, 0, 0), 0.0f);
  step();
}

static void clear_zone(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
  monsters_clear(g);
  g.boss.alive = false;
  task_test_finish(g);      // (0.6) the task of the zone done, the mini-boss of the map already beaten
  for (int k = 0; k < 10 && g.phase != PH_CLEAR && g.phase != PH_MAP_DONE; ++k) step();
}

static bool enter_next(void) {
  const int z = g.zone + 1;
  clear_zone();
  if (g.phase != PH_CLEAR) return false;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[z].start[i];
  for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == z); ++k) step();
  quiet();
  return g.phase == PH_FIGHT && g.zone == z;
}

// All the zones, up to the end-of-map celebration.
static bool complete_map(void) {
  for (int k = 0; k < 8 && g.phase != PH_MAP_DONE; ++k) {
    if (g.zone + 1 < g.L.nzones) {
      if (!enter_next()) return false;
    } else {
      clear_zone();
    }
  }
  return g.phase == PH_MAP_DONE;
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_TERRA && maps_is_boss(i)) return i;
  return -1;
}

// As in the game: the settings, then game 1 (loaded or, if there is none, new).
static void open_game(const char* dir) {
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
}

static bool file_has(const char* path, const char* what) {
  static char fb[32768];
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  const size_t n = fread(fb, 1, sizeof(fb) - 1, f);
  fclose(f);
  fb[n] = 0;
  return strstr(fb, what) != NULL;
}

static const char* save_dir(const char* name) {
  static char path[4][160];
  static int k = 0;
  char* p = path[k++ & 3];
  snprintf(p, 160, "%s/%s", g_base, name);
  mkdir(p, 0755);
  return p;
}

static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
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

static void fresh(int map, int players, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, map, players, chars);
  step(3);
  quiet();
}

// Every hero at level lv in the save (the least experience of that level).
static void set_levels(int lv) {
  for (int ch = 0; ch < NCHARS; ++ch) save_data()->xp[ch] = (uint32_t)HERO_XP[lv - 1];
}

// A monster of that type at pos, already risen; returns its index (-1 if it could not be made).
static int monster_at(int type, Vec3 pos, bool summoned = false) {
  bool was[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) was[k] = g.mo[k].alive;
  if (!monster_spawn(g, type, summoned, &pos)) return -1;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && !was[k]) {
      g.mo[k].rise = 0;
      return k;
    }
  return -1;
}

// The same, with so much health that nothing in these tests defeats it (and little enough that the
// damage read from what is left is exact to a thousandth).
static const float DUMMY_HP = 1000.0f;
static int dummy_at(Vec3 pos) {
  const int k = monster_at(MO_SCORPIONE, pos);
  if (k >= 0) g.mo[k].hp = g.mo[k].hp_max = DUMMY_HP;
  return k;
}

static void defeat(int k, int owner = -1) { damage_monster(g, k, 1e7f, owner, v3(0, 0, 0), 0.0f, false); }

// Shots of player `owner` of that kind born during the next n frames, with R1 (or L1) pressed on
// the first one: how many, and (if given) their directions and damage.
static int count_new_shots(int owner, int kind, int btn, int n, float* yaw = NULL, float* dmg = NULL, int cap = 0) {
  bool was[MAX_SHOTS];
  for (int s = 0; s < MAX_SHOTS; ++s) was[s] = g.sh[s].alive;
  int found = 0;
  for (int k = 0; k < n; ++k) {
    memset(g_pads, 0, sizeof(g_pads));
    if (k == 0) g_pads[owner].btn = (uint16_t)(1u << btn);
    step();
    for (int s = 0; s < MAX_SHOTS; ++s) {
      const Shot& sh = g.sh[s];
      if (sh.alive && !was[s] && sh.owner == owner && sh.kind == kind) {
        if (yaw && found < cap) yaw[found] = yaw_of(sh.vel.x, sh.vel.z);
        if (dmg && found < cap) dmg[found] = sh.dmg;
        found++;
      }
      was[s] = sh.alive;
    }
    g.pl[owner].invuln = 1000;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return found;
}

static void give_card(int i, int c) { card_take(g, i, c); }

// Sounds of the menus heard by the tests (in place of the view).
static int g_ui_snd[NSOUNDS];
static void hear_ui(void*, int id) {
  if (id > 0 && id < NSOUNDS) g_ui_snd[id]++;
}

static const float EPS = 1e-4f;
static bool near(float a, float b, float eps = EPS) { return fabsf(a - b) <= eps; }

// --- levels and experience --------------------------------------------------------------------------

TEST_CASE("1) tabella dei livelli") {
  static const int WANT[HERO_LEVEL_MAX] = { 0, 200, 500, 900, 1400, 2000, 2700, 3500, 4400, 5400 };
  bool ok = HERO_LEVEL_MAX == 10;
  for (int lv = 1; lv <= HERO_LEVEL_MAX; ++lv) {
    ok &= HERO_XP[lv - 1] == WANT[lv - 1];
    ok &= level_of_xp((uint32_t)WANT[lv - 1]) == lv;                                  // exactly at the threshold: the level
    if (lv > 1) ok &= level_of_xp((uint32_t)WANT[lv - 1] - 1u) == lv - 1;             // one point less: the level before
  }
  EXPECT(ok, "esperienza per i livelli da 1 a 10: 0, 200, 500, 900, 1400, 2000, 2700, 3500, 4400, 5400 (soglia compresa)");
  EXPECT(level_of_xp(0) == 1 && level_of_xp(5399) == 9 && level_of_xp(5400) == 10 && level_of_xp(SAVE_XP_MAX) == 10 &&
             level_of_xp(0xFFFFFFFFu) == 10,
         "mai sotto il livello 1 ne' sopra il 10");
  EXPECT(monster_xp(MO_SCORPIONE) == 7 && monster_xp(MO_ARCIERE) == 5 && monster_xp(MO_SCARABEO) == 2 && monster_xp(MO_GUERRIERO) == 28 &&
             monster_xp(-1) == 0 && monster_xp(MO_NTYPES) == 0,
         "esperienza dei mostri: un decimo della vita di base (scorpione 7, arciere 5, scarabeo 2, guerriero 28)");
  EXPECT(XP_BOSS == 300 && XP_MAP == 100 && XP_STAR == 30 && XP_MINIBOSS == 100, "boss 300, mappa 100, stella 30, mini-boss 100");
  // The level cards: three per hero, in the order of the heroes, at levels 3, 6 and 9.
  ok = NCARDS == CA_LEVEL_FIRST + 3 * NCHARS && CA_LEVEL_FIRST == CA_VAPORE + 1;
  for (int ch = 0; ch < NCHARS; ++ch)
    for (int lv = 1; lv <= HERO_LEVEL_MAX; ++lv) {
      const int c = level_card(ch, lv);
      if (lv == 3 || lv == 6 || lv == 9) ok &= card_is_level(c) && card_hero(c) == ch && card_level(c) == lv && !CARDS[c].combo && CARDS[c].name[0];
      else ok &= c == CA_NONE;
    }
  ok &= level_card(CH_ASTRO, 3) == CA_RAFFICA && level_card(CH_ASTRO, 6) == CA_QUARTO_RAZZO && level_card(CH_ASTRO, 9) == CA_ESPLOSIVI;
  ok &= level_card(CH_MOCHI, 3) == CA_SETTE_SCHEGGE && level_card(CH_MOCHI, 6) == CA_GRANDE_BALZO && level_card(CH_MOCHI, 9) == CA_ANELLO_DOPPIO;
  ok &= level_card(CH_MARZIO, 3) == CA_GELO_PROFONDO && level_card(CH_MARZIO, 6) == CA_GRANDE_TEMPESTA && level_card(CH_MARZIO, 9) == CA_QUARTA_PALLA;
  ok &= level_card(CH_ZOLFO, 3) == CA_SERBATOIO && level_card(CH_ZOLFO, 6) == CA_SETTE_BOLLE && level_card(CH_ZOLFO, 9) == CA_FIAMMA_LUNGA;
  ok &= !card_is_level(CA_VAPORE) && card_hero(CA_PASSO) == -1 && card_level(CA_PASSO) == 0 && level_card(NCHARS, 3) == CA_NONE;
  EXPECT(ok, "dodici carte di livello dopo le altre: tre per eroe (Astro, Mochi, Marzio, Zolfo) ai livelli 3, 6 e 9");
  EXPECT(CA_VAPORE == 20 && CA_BOMBAROLO == 1 && CA_RAFFICA == 21 && CA_FIAMMA_LUNGA == 32, "le carte di prima hanno i numeri di prima");
}

TEST_CASE("2) esperienza della squadra: mostri (non quelli chiamati), boss, mappa finita, stelle") {
  open_game(save_dir("due"));
  fresh(0, 1, "0");
  const Vec3 at = g.pl[0].pos + v3(0, 0, -4.0f);
  // The Earth's four monsters (MO_SCORPIONE..MO_GUERRIERO; those of the other planets have their own tests).
  const int NT = MO_GUERRIERO + 1;
  static const int WANT[NT] = { 7, 5, 2, 28 };
  bool ok = g.xp_run == 0;
  int total = 0;
  for (int type = 0; type < NT; ++type) {
    const int before = g.xp_run;
    const int k = monster_at(type, at);
    defeat(k);
    ok &= k >= 0 && !g.mo[k].alive && g.xp_run - before == WANT[type];
    total += WANT[type];
  }
  snprintf(buf, sizeof(buf), "scorpione, arciere, scarabeo e guerriero sconfitti: %d punti nel contatore del tentativo", g.xp_run);
  EXPECT(ok && g.xp_run == total, buf);
  for (int type = 0; type < NT; ++type) defeat(monster_at(type, at, true));
  EXPECT(g.xp_run == total && g.kills == 2 * NT, "i mostri chiamati da un boss (summoned) non danno esperienza");
  // A monster only hurt gives nothing; the experience does not depend on the round of the planet.
  const int k = monster_at(MO_GUERRIERO, at);
  damage_monster(g, k, 10.0f, 0, v3(0, 0, 0), 0.0f, false);
  const bool hurt_only = g.xp_run == total;
  g.loop = 3;
  const int k2 = monster_at(MO_SCORPIONE, at);
  const float hp2 = g.mo[k2].hp_max;
  defeat(k2);
  EXPECT(hurt_only && hp2 > MONS[MO_SCORPIONE].hp * 2.0f && g.xp_run == total + 7, "solo quelli sconfitti; al giro 4 lo scorpione vale sempre 7");
  EXPECT(save_data()->xp[CH_ASTRO] == 0 && hero_level(g, CH_ASTRO) == 1, "finche' il tentativo non finisce l'eroe non ha ancora niente");
  xp_add(g, -5);
  xp_add(g, 0);
  EXPECT(g.xp_run == total + 7, "xp_add ignora i numeri non positivi");

  // Map finished: 100 for the map and 30 for each star of this time (new or not).
  open_game(save_dir("due_b"));
  fresh(0, 1, "0");
  bool done = complete_map();
  int stars = star_count(g.stars_got);
  snprintf(buf, sizeof(buf), "mappa finita con %d stelle e nessun mostro: %u punti ad Astro (100 + 30 a stella), contatore a zero", stars,
           (unsigned)save_data()->xp[CH_ASTRO]);
  EXPECT(done && stars == 2 && save_data()->xp[CH_ASTRO] == (uint32_t)(XP_MAP + 2 * XP_STAR) && g.xp_run == 0, buf);
  char path[256];
  snprintf(path, sizeof(path), "%s/partita1.sav", save_dir("due_b"));
  EXPECT(file_has(path, "\nesperienza.astro=160\n"), "scritta subito nel file della partita (esperienza.astro=160)");
  // The explorer rescued during the party: its star, 30 more.
  if (g.L.capsule_dyn >= 0) {
    const DynCell& dc = g.L.dyn[g.L.capsule_dyn];
    explorer_rescue(g, cell_center(&g.L, dc.cx, dc.cz));
  }
  EXPECT(save_data()->xp[CH_ASTRO] == 190 && file_has(path, "\nesperienza.astro=190\n") && g.xp_gain[CH_ASTRO] == 190 && g.xp_before[CH_ASTRO] == 0,
         "l'esploratore salvato durante la festa: altri 30 (190 in tutto, sotto il livello 2)");
  // Done again with the same stars (none new): the same experience again.
  fresh(0, 1, "0");
  g.explorer_free = true;
  done = complete_map();
  stars = star_count(g.stars_got);
  snprintf(buf, sizeof(buf), "rifatta con %d stelle, nessuna nuova (%d): di nuovo 190, in tutto %u", stars, star_count(g.stars_new),
           (unsigned)save_data()->xp[CH_ASTRO]);
  EXPECT(done && stars == 3 && g.stars_new == 0 && save_data()->xp[CH_ASTRO] == 380 && g.xp_gain[CH_ASTRO] == 190 && g.xp_before[CH_ASTRO] == 190, buf);

  // The planet boss: 300 when it falls, then the map and its stars.
  open_game(save_dir("due_c"));
  const int bm = boss_map();
  save_data()->maps_open[WORLD_TERRA] = 4;
  fresh(bm, 1, "1");
  g.spawn_wait = 4;                                             // the arena notices that it is over a few frames later
  Vec3 near_boss = g.boss.pos + v3(3.0f, 0, 0);
  defeat(monster_at(MO_SCARABEO, near_boss, true));             // one of its reinforcements: nothing
  const bool none = g.xp_run == 0;
  g.boss.hp = 1.0f;
  damage_boss(g, 50.0f, 0, false);
  int f = 0;
  while (g.boss.alive && f++ < 3) step();
  const int after_boss = g.xp_run;
  const bool not_yet = g.phase == PH_FIGHT && save_data()->xp[CH_MOCHI] == 0;
  for (f = 0; f < BOSS_DONE_WAIT + 10 && g.phase != PH_MAP_DONE; ++f) step();
  stars = star_count(g.stars_got);
  snprintf(buf, sizeof(buf), "gladiatore sconfitto: 300; con la mappa (%d stelle) Mochi ha %u", stars, (unsigned)save_data()->xp[CH_MOCHI]);
  EXPECT(none && !g.boss.alive && after_boss == XP_BOSS && not_yet && g.phase == PH_MAP_DONE &&
             save_data()->xp[CH_MOCHI] == (uint32_t)(XP_BOSS + XP_MAP + stars * XP_STAR) && stars >= 2,
         buf);
}

TEST_CASE("3) a fine tentativo l'esperienza va agli eroi in partita, una volta per eroe") {
  char path[256];
  // Map finished with two Astro and one Mochi: each hero gets the counter once.
  const char* dir = save_dir("tre_a");
  open_game(dir);
  fresh(0, 3, "001");
  xp_add(g, 50);
  bool done = complete_map();
  const uint32_t want = (uint32_t)(50 + XP_MAP + XP_STAR * star_count(g.stars_got));
  const SaveData* sd = save_data();
  snprintf(buf, sizeof(buf), "due Astro e un Mochi finiscono la mappa: Astro %u, Mochi %u (una volta sola), Marzio %u, Zolfo %u", (unsigned)sd->xp[CH_ASTRO],
           (unsigned)sd->xp[CH_MOCHI], (unsigned)sd->xp[CH_MARZIO], (unsigned)sd->xp[CH_ZOLFO]);
  EXPECT(done && sd->xp[CH_ASTRO] == want && sd->xp[CH_MOCHI] == want && sd->xp[CH_MARZIO] == 0 && sd->xp[CH_ZOLFO] == 0 && g.xp_run == 0, buf);
  step(215);
  EXPECT(g.screen == SC_STATS && sd->xp[CH_ASTRO] == want && g.xp_gain[CH_ASTRO] == (int)want && g.xp_gain[CH_MARZIO] == 0,
         "alla schermata di fine mappa gli eroi hanno gia' la loro esperienza (e la schermata sa quanta)");

  // Everyone down: the map restarts from the start, and the attempt's experience goes to the heroes.
  dir = save_dir("tre_b");
  open_game(dir);
  fresh(0, 2, "12");
  xp_add(g, 40);
  kill_player(0);
  kill_player(1);
  const bool waiting = g.phase == PH_WIPE && g.wipe_map && g.xp_run == 40 && save_data()->xp[CH_MOCHI] == 0;
  step(WIPE_MAP_FRAMES);
  snprintf(path, sizeof(path), "%s/partita1.sav", dir);
  snprintf(buf, sizeof(buf), "tutti a terra: quando la mappa ricomincia Mochi e Marzio hanno i 40 punti (%u, %u), Astro niente; scritti nel file",
           (unsigned)save_data()->xp[CH_MOCHI], (unsigned)save_data()->xp[CH_MARZIO]);
  EXPECT(waiting && g.phase == PH_FIGHT && g.zone == 0 && g.map_wipes == 1 && save_data()->xp[CH_MOCHI] == 40 && save_data()->xp[CH_MARZIO] == 40 &&
             save_data()->xp[CH_ASTRO] == 0 && g.xp_run == 0 && file_has(path, "\nesperienza.mochi=40\n") && file_has(path, "\nesperienza.marzio=40\n"),
         buf);
  // A second attempt in the same visit: it adds up (and the screen will show the whole visit).
  quiet();
  xp_add(g, 15);
  done = complete_map();
  const int map_xp = XP_MAP + XP_STAR * star_count(g.stars_got);
  EXPECT(done && save_data()->xp[CH_MOCHI] == (uint32_t)(40 + 15 + map_xp) && g.xp_gain[CH_MOCHI] == 40 + 15 + map_xp && g.xp_before[CH_MOCHI] == 0,
         "secondo tentativo finito: si somma a quello di prima");

  // Alone with lives left: the zone is replayed, the attempt goes on (nothing to the hero yet).
  open_game(save_dir("tre_c"));
  fresh(0, 1, "0");
  xp_add(g, 25);
  kill_player(0);
  const bool zone = g.phase == PH_WIPE && !g.wipe_map;
  step(WIPE_ZONE_FRAMES);
  EXPECT(zone && g.phase == PH_FIGHT && g.xp_run == 25 && save_data()->xp[CH_ASTRO] == 0, "zona rifatta: il tentativo continua, il contatore resta");

  // From the pause back to the menu.
  dir = save_dir("tre_d");
  open_game(dir);
  fresh(0, 1, "3");
  xp_add(g, 60);
  game_start_tap(g, 0);
  step();
  press(0, PAD_UP);
  const bool on_menu = g.paused && g.pause_sel == PS_MENU;
  press(0, PAD_A);
  snprintf(path, sizeof(path), "%s/partita1.sav", dir);
  snprintf(buf, sizeof(buf), "pausa, TORNA AL MENU: Zolfo ha i 60 punti (%u), scritti nel file", (unsigned)save_data()->xp[CH_ZOLFO]);
  EXPECT(on_menu && g.screen == SC_MAPS && save_data()->xp[CH_ZOLFO] == 60 && g.xp_run == 0 && file_has(path, "\nesperienza.zolfo=60\n"), buf);
  EXPECT(hero_level(g, CH_ZOLFO) == 1 && hero_level(g, CH_ASTRO) == 1, "60 punti: ancora livello 1");

  // The last player leaves the game from the pause; whoever left before gets nothing.
  open_game(save_dir("tre_e"));
  fresh(0, 2, "01");
  xp_add(g, 30);
  player_leave(g, 1);
  const bool not_yet = g.xp_run == 30 && save_data()->xp[CH_ASTRO] == 0 && save_data()->xp[CH_MOCHI] == 0;
  step(2);
  game_start_tap(g, 0);
  step();
  press(0, PAD_UP);
  press(0, PAD_UP);
  const bool on_leave = g.paused && g.pause_sel == PS_LEAVE;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "G2 lascia (niente ancora), poi G1 lascia per ultimo: Astro %u, Mochi %u; si torna al titolo", (unsigned)save_data()->xp[CH_ASTRO],
           (unsigned)save_data()->xp[CH_MOCHI]);
  EXPECT(not_yet && on_leave && g.screen == SC_TITLE && save_data()->xp[CH_ASTRO] == 30 && save_data()->xp[CH_MOCHI] == 0 && g.xp_run == 0, buf);

  // The frontend closes (or resets) the game in the middle of a map.
  open_game(save_dir("tre_f"));
  fresh(0, 1, "2");
  xp_add(g, 70);
  game_closing(g);
  const bool once = save_data()->xp[CH_MARZIO] == 70 && g.xp_run == 0;
  game_closing(g);
  fresh(0, 1, "2");
  xp_add(g, 5);
  game_reset(g);
  EXPECT(once && save_data()->xp[CH_MARZIO] == 75 && g.screen == SC_TITLE, "gioco chiuso o azzerato a meta' mappa: l'esperienza del tentativo non si perde (una volta sola)");
  // In the menus nothing is earned: closing there changes nothing.
  xp_add(g, 500);
  game_closing(g);
  EXPECT(save_data()->xp[CH_MARZIO] == 75, "nei menu non c'e' nessun tentativo da chiudere");
  g.xp_run = 0;

  // A new map starts from zero even if something was left in the counter.
  open_game(save_dir("tre_g"));
  fresh(0, 1, "0");
  g.xp_run = 33;
  g.xp_gain[CH_ASTRO] = 9;
  start_map(g, 1);
  EXPECT(g.xp_run == 0 && g.xp_gain[CH_ASTRO] == 0 && save_data()->xp[CH_ASTRO] == 0, "mappa nuova: contatore e conti della visita da zero");

  // The experience stops at 999999 and the counter of an attempt at a million.
  open_game(save_dir("tre_h"));
  save_data()->xp[CH_ASTRO] = SAVE_XP_MAX - 10;
  fresh(0, 1, "0");
  xp_add(g, 2000000000);
  xp_add(g, 2000000000);
  const bool capped = g.xp_run == 1000000;
  game_closing(g);
  EXPECT(capped && save_data()->xp[CH_ASTRO] == SAVE_XP_MAX && g.xp_gain[CH_ASTRO] == 10, "l'esperienza di un eroe si ferma a 999999");
}

TEST_CASE("3b) fine di una partita in rete su una console che si e' unita salvandola") {
  // The joining console plays with the host's progress; when the LAN game ends in the middle of a
  // map the attempt's experience goes to the heroes and into its copy of the game.
  const char* dir = save_dir("tre_rete");
  open_game(dir);
  const uint64_t ID = 0x00c0ffee12345678ull;
  save_guest_slot_begin(1, ID, NULL);
  save_data()->xp[CH_ASTRO] = 100;              // the host's, arrived with START
  save_data()->xp[CH_MOCHI] = 250;
  save_write();
  fresh(0, 2, "01");
  const bool lv = hero_level(g, CH_ASTRO) == 1 && hero_level(g, CH_MOCHI) == 2;
  g.net = true;
  g.net_consoles = 3;
  g.session.net_local = 1;
  xp_add(g, 45);
  game_net_end(g, NE_HOST_LEFT, false);
  char path[256];
  snprintf(path, sizeof(path), "%s/partita2.sav", dir);
  snprintf(buf, sizeof(buf), "chi ha creato la partita se ne va a meta' mappa: nel posto 2 di questa console Astro 145 e Mochi 295 (%s)",
           file_has(path, "\nesperienza.astro=145\n") && file_has(path, "\nesperienza.mochi=295\n") ? "scritti" : "MANCANO");
  EXPECT(lv && g.screen == SC_TITLE && !g.net && file_has(path, "\nesperienza.astro=145\n") && file_has(path, "\nesperienza.mochi=295\n"), buf);
  EXPECT(save_slot() == -1 && save_data()->xp[CH_ASTRO] == 0 && hero_level(g, CH_MOCHI) == 1, "poi di nuovo i salvataggi di questa console (nessuna partita attiva)");
  // Without saving it here: nothing is written, and the progress of this console is not touched.
  open_game(dir);
  save_data()->xp[CH_ZOLFO] = 77;
  save_write();
  save_guest_begin();
  save_data()->xp[CH_ZOLFO] = 300;
  fresh(0, 1, "3");
  g.net = true;
  g.session.net_local = 1;
  xp_add(g, 45);
  game_net_end(g, NE_HOST_LEFT, false);
  snprintf(path, sizeof(path), "%s/partita1.sav", dir);
  EXPECT(file_has(path, "\nesperienza.zolfo=77\n") && save_data()->xp[CH_ZOLFO] == 0, "senza salvarla qui: la partita di questa console resta com'era");
}

TEST_CASE("4) i livelli si leggono quando la mappa comincia e non cambiano fino alla prossima partenza") {
  open_game(save_dir("quattro"));
  save_data()->xp[CH_ASTRO] = 495;              // level 2, five points from level 3
  save_data()->xp[CH_MOCHI] = 900;              // level 4
  game_init(g);
  EXPECT(hero_level(g, CH_ASTRO) == 2 && hero_level(g, CH_MOCHI) == 4 && hero_level(g, CH_MARZIO) == 1 && hero_level(g, -1) == 1 &&
             hero_level(g, NCHARS) == 1,
         "nei menu il livello e' quello dell'esperienza salvata (495: livello 2; 900: livello 4)");
  fresh(0, 1, "0");
  Player& p = g.pl[0];
  bool ok = g.hero_lv[CH_ASTRO] == 2 && hero_level(g, CH_ASTRO) == 2 && near(p.hp_max, 104.0f) && p.hp == p.hp_max;
  EXPECT(ok, "la mappa comincia: Astro al livello 2 (vita 104)");
  // The save changes during the map (as if another attempt had been banked): nothing changes here.
  save_data()->xp[CH_ASTRO] = 5400;
  step(30);
  const bool fixed = hero_level(g, CH_ASTRO) == 2 && g.hero_lv[CH_ASTRO] == 2 && near(p.hp_max, 104.0f);
  // Replaying the zone does not read them again either.
  kill_player(0);
  step(WIPE_ZONE_FRAMES + 2);
  quiet();
  EXPECT(fixed && p.alive && hero_level(g, CH_ASTRO) == 2 && near(p.hp_max, 104.0f) && p.hp == p.hp_max,
         "esperienza cambiata nel salvataggio a mappa in corso, zona rifatta: sempre livello 2");
  // Whoever joins in the middle of the map has the level the map started with.
  save_data()->xp[CH_MOCHI] = 0;
  player_join(g, 1, CH_MOCHI, true);
  EXPECT(g.pl[1].active && near(g.pl[1].hp_max, 140.0f * 1.12f) && hero_level(g, CH_MOCHI) == 4, "chi entra a mappa cominciata: il livello con cui la mappa e' cominciata");
  player_leave(g, 1);
  // Back in the menus the answer comes from the save again.
  go_screen(g, SC_MAPS);
  EXPECT(hero_level(g, CH_ASTRO) == 10 && hero_level(g, CH_MOCHI) == 1, "tornati ai menu: di nuovo dal salvataggio");
  // Level gained with the experience of an attempt: it counts from the next start of the map.
  save_data()->xp[CH_ASTRO] = 495;
  fresh(0, 1, "0");
  xp_add(g, 10);
  g.pl[0].lives = 1;
  kill_player(0);
  const bool before = g.phase == PH_WIPE && g.wipe_map && hero_level(g, CH_ASTRO) == 2;
  step(WIPE_MAP_FRAMES);
  snprintf(buf, sizeof(buf), "495 + 10 punti e la mappa ricomincia da capo: ora livello %d, vita %.1f", hero_level(g, CH_ASTRO), (double)g.pl[0].hp_max);
  EXPECT(before && save_data()->xp[CH_ASTRO] == 505 && g.hero_lv[CH_ASTRO] == 3 && near(g.pl[0].hp_max, 108.0f) && g.pl[0].hp == g.pl[0].hp_max, buf);
  // The quick game of the tests starts before the save is read: with other levels it starts again.
  game_init(g);
  save_open(NULL);
  game_quick_start(g, 0, 1, "0");
  const bool one = g.hero_lv[CH_ASTRO] == 1;
  open_game(save_dir("quattro"));
  save_data()->xp[CH_ASTRO] = 2000;
  game_save_loaded(g);
  EXPECT(one && g.hero_lv[CH_ASTRO] == 6 && near(g.pl[0].hp_max, 120.0f), "partita di prova cominciata prima di leggere il salvataggio: riparte con i livelli giusti");
  lang_set(LANG_IT);
}

TEST_CASE("5) vita e danni crescono con il livello: +4% e +3% a livello; le bombe no") {
  // Maximum health.
  static const int HP_LV[4] = { 1, 2, 5, 10 }, DMG_LV[3] = { 1, 4, 10 };
  for (int lv : HP_LV) {
    open_game(save_dir("cinque"));
    set_levels(lv);
    fresh(0, 4, "0123");
    static const float BASE[NCHARS] = { 100.0f, 140.0f, 95.0f, 120.0f, 90.0f, 100.0f };
    bool ok = true;
    float got[NCHARS];
    for (int i = 0; i < NHEROES_START; ++i) {   // the four players, one hero each (Lesto below)
      got[i] = g.pl[i].hp_max;
      ok &= near(got[i], BASE[i] * (1.0f + 0.04f * (float)(lv - 1)), 1e-3f) && g.pl[i].hp == g.pl[i].hp_max;
      if (lv == 1) ok &= got[i] == CHARS[i].hp && got[i] == BASE[i];
    }
    fresh(0, 1, "4");                              // (0.10) Lesto
    got[CH_LESTO] = g.pl[0].hp_max;
    ok &= g.pl[0].ch == CH_LESTO && near(got[CH_LESTO], BASE[CH_LESTO] * (1.0f + 0.04f * (float)(lv - 1)), 1e-3f) && (lv > 1 || got[CH_LESTO] == CHARS[CH_LESTO].hp);
    fresh(0, 1, "5");                              // (0.11) Nembo
    got[CH_NEMBO] = g.pl[0].hp_max;
    ok &= g.pl[0].ch == CH_NEMBO && near(got[CH_NEMBO], BASE[CH_NEMBO] * (1.0f + 0.04f * (float)(lv - 1)), 1e-3f) && (lv > 1 || got[CH_NEMBO] == CHARS[CH_NEMBO].hp);
    snprintf(buf, sizeof(buf), "livello %d: vita massima %.1f %.1f %.1f %.1f, Lesto %.1f, Nembo %.1f (x%.2f)", lv, (double)got[0], (double)got[1],
             (double)got[2], (double)got[3], (double)got[CH_LESTO], (double)got[CH_NEMBO], (double)(1.0f + 0.04f * (float)(lv - 1)));
    EXPECT(ok, buf);
  }
  // PELLE DURA adds its 30 on top.
  set_levels(5);
  fresh(0, 1, "1");
  give_card(0, CA_PELLE);
  EXPECT(near(g.pl[0].hp_max, 140.0f * 1.16f + 30.0f, 1e-3f), "PELLE DURA: i suoi 30 in piu' sopra la vita del livello");

  // Damage of the normal shots, of the specials and of the burns.
  for (int lv : DMG_LV) {
    open_game(save_dir("cinque"));
    set_levels(lv);
    const float k = 1.0f + 0.03f * (float)(lv - 1);
    fresh(0, 4, "0123");
    for (int i = 0; i < 4; ++i) g.pl[i].pos = g.L.zones[0].start[i];
    float d[8];
    bool ok = true;
    // Normal shots: Astro's bullets 12, Mochi's shards 9, Marzio's ice 6, Zolfo's flame 4.5.
    static const int KIND[NCHARS] = { SK_BULLET, SK_SHARD, SK_FROST, SK_FLAME, SK_DROP };
    static const float NORMAL[NCHARS] = { 12.0f, 9.0f, 6.0f, 4.5f, 8.0f };
    float shown[NCHARS];
    for (int i = 0; i < NHEROES_START; ++i) {
      const int n = count_new_shots(i, KIND[i], PAD_R, 14, NULL, d, 8);
      ok &= n >= 1;
      for (int q = 0; q < n && q < 8; ++q) ok &= lv == 1 ? d[q] == NORMAL[i] : near(d[q], NORMAL[i] * k, 1e-3f);
      shown[i] = d[0];
    }
    snprintf(buf, sizeof(buf), "livello %d: colpi normali %.2f %.2f %.2f %.2f (x%.2f)", lv, (double)shown[0], (double)shown[1], (double)shown[2],
             (double)shown[3], (double)k);
    EXPECT(ok, buf);
    // Specials: Astro's rockets 40, Zolfo's lava bubbles 50.
    quiet();
    g.pl[CH_ASTRO].charge = pl_special_cost(g.pl[CH_ASTRO]);
    int n = count_new_shots(CH_ASTRO, SK_ROCKET, PAD_L, 3, NULL, d, 8);
    ok = n == 3 && (lv == 1 ? d[0] == 40.0f : near(d[0], 40.0f * k, 1e-3f)) && d[1] == d[0] && d[2] == d[0];
    const float rocket = d[0];
    quiet();
    g.pl[CH_ZOLFO].charge = pl_special_cost(g.pl[CH_ZOLFO]);
    n = count_new_shots(CH_ZOLFO, SK_LAVA, PAD_L, 3, NULL, d, 8);
    ok &= n == 5 && (lv == 1 ? d[0] == 50.0f : near(d[0], 50.0f * k, 1e-3f)) && d[4] == d[0];
    const float lava = d[0];
    // Marzio's storm: 1.5 every 6 frames to whoever is inside.
    quiet();
    Player& mz = g.pl[CH_MARZIO];
    int m = dummy_at(mz.pos + v3(0, 0, -2.0f));
    mz.blizzard_t = 7;
    mz.invuln = 1000;
    step();
    const float storm = DUMMY_HP - g.mo[m].hp;
    ok &= lv == 1 ? storm == 1.5f : near(storm, 1.5f * k, 1e-3f);
    mz.blizzard_t = 0;
    // Mochi's leap: the blast (60 at the centre) and the ring of shards (9 each).
    quiet();
    Player& mo = g.pl[CH_MOCHI];
    mo.charge = pl_special_cost(mo);
    memset(g_pads, 0, sizeof(g_pads));
    g_pads[CH_MOCHI].btn = 1u << PAD_L;
    step();
    memset(g_pads, 0, sizeof(g_pads));
    const bool leaping = mo.leap_n > 0;
    while (mo.leap_n > 0 && mo.leap_t < mo.leap_n - 1) step();
    quiet();
    // A monster with its edge at half the radius of the blast: three quarters of the 60 (the shards
    // of the ring, just born, do not reach it yet).
    m = dummy_at(v3(mo.leap_b.x + 1.15f + MONS[MO_SCORPIONE].r, 0.0f, mo.leap_b.z));
    step();
    const float blast = DUMMY_HP - g.mo[m].hp;
    float shard = 0.0f;
    for (int s = 0; s < MAX_SHOTS; ++s)
      if (g.sh[s].alive && g.sh[s].owner == CH_MOCHI && g.sh[s].kind == SK_SHARD && g.sh[s].special) shard = g.sh[s].dmg;
    ok &= leaping && mo.leap_n == 0 && near(blast, 45.0f * k, 1e-2f) && (lv == 1 ? shard == 9.0f : near(shard, 9.0f * k, 1e-3f));
    snprintf(buf, sizeof(buf), "livello %d: razzo %.2f, bolla di lava %.2f, tempesta %.3f, schianto del salto a mezzo raggio %.2f e sue schegge %.2f", lv,
             (double)rocket, (double)lava, (double)storm, (double)blast, (double)shard);
    EXPECT(ok, buf);
    // Burns of the combo cards: 1 every 15 frames, by the hero that lit them; vapor: 30.
    quiet();
    m = dummy_at(g.pl[0].pos + v3(0, 0, -5.0f));
    g.mo[m].burn_t = 15;
    g.mo[m].burn_by = CH_ZOLFO;
    for (int q = 0; q < 15; ++q) card_burn_tick(g, m);
    const float burn = DUMMY_HP - g.mo[m].hp;
    g.mo[m].hp = DUMMY_HP;
    g.mo[m].burn_t = 15;
    g.mo[m].burn_by = -1;                     // nobody's (whoever lit it left): the base damage
    for (int q = 0; q < 15; ++q) card_burn_tick(g, m);
    const float burn0 = DUMMY_HP - g.mo[m].hp;
    g.mo[m].hp = DUMMY_HP;
    g.mo[m].slow_t = 60;
    g.mo[m].slow_k = 0.6f;
    g.pl[CH_MARZIO].cards |= card_bit(CA_VAPORE);
    card_elem_hit(g, m, CH_ZOLFO, EL_FIRE);
    const float vapor = DUMMY_HP - g.mo[m].hp;
    g.pl[CH_MARZIO].cards = 0;
    snprintf(buf, sizeof(buf), "livello %d: bruciatura %.2f (di nessuno: %.2f), vapore %.2f", lv, (double)burn, (double)burn0, (double)vapor);
    EXPECT((lv == 1 ? burn == 1.0f && vapor == 30.0f : near(burn, k, 1e-3f) && near(vapor, 30.0f * k, 1e-2f)) && burn0 == 1.0f, buf);
  }
  // Bombs: the same at every level (a monster 1 m from the bomb).
  float bomb[2];
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir("cinque"));
    set_levels(run ? 10 : 1);
    fresh(0, 1, "0");
    Player& p = g.pl[0];
    p.pos = g.L.zones[0].start[0];
    p.bombs = 1;
    const bool dropped = bomb_drop(g, 0);
    const int m = dummy_at(p.pos + v3(1.0f, 0, 0));
    p.pos = p.pos + v3(0, 0, 6.0f);
    for (int f = 0; f < 200 && g.mo[m].hp == DUMMY_HP; ++f) {
      bombs_update(g);
      g.mo[m].pos = g.L.zones[0].start[0] + v3(1.0f, 0, 0);
    }
    bomb[run] = dropped ? DUMMY_HP - g.mo[m].hp : -1.0f;
  }
  snprintf(buf, sizeof(buf), "bomba a 1 m: %.2f danni al livello 1 e %.2f al livello 10", (double)bomb[0], (double)bomb[1]);
  EXPECT(bomb[0] > 50.0f && bomb[0] == bomb[1], buf);
}

TEST_CASE("6) livello 1: la partita e' quella di prima") {
  open_game(save_dir("sei"));
  fresh(0, 4, "0123");
  bool ok = true;
  for (int i = 0; i < NHEROES_START; ++i) {
    const Player& p = g.pl[i];
    const CharDef& cd = CHARS[i];
    ok &= g.hero_lv[i] == 1 && hero_level(g, i) == 1 && p.hp_max == cd.hp && p.ammo == cd.ammo_max;
    ok &= pl_range(p) == cd.range && pl_speed(p) == cd.speed && pl_special_cost(p) == cd.special_cost && pl_ammo_max(p) == cd.ammo_max;
    ok &= pl_sp_w(p) == cd.sp_w && pl_sp_range(p) == cd.sp_range && pl_dmg(g, p, 12.5f) == 12.5f && hero_hp(g, i) == cd.hp;
  }
  ok &= pl_burst_n(g.pl[0]) == 3 && pl_rockets_n(g.pl[0]) == 3 && pl_shards_n(g.pl[1]) == 5 && pl_ring_n(g.pl[1]) == 12 &&
        pl_frost_n(g.pl[2]) == 3 && pl_lava_n(g.pl[3]) == 5;
  ok &= level_hp_k(1) == 1.0f && level_dmg_k(1) == 1.0f && near(level_hp_k(10), 1.36f) && near(level_dmg_k(10), 1.27f);
  EXPECT(ok, "salvataggio nuovo: vita, barre, gittate, colpi e danni sono quelli della tabella degli eroi (fattori esattamente 1)");
  // The hash has nothing of the levels while there is nothing to tell: levels at 1, no experience
  // earned, nothing on the ground, no level card.
  game_set_cards_enabled(g, true);
  const uint64_t h0 = game_state_hash(g);
  g.hero_lv[CH_MARZIO] = 2;
  const uint64_t h1 = game_state_hash(g);
  g.hero_lv[CH_MARZIO] = 1;
  g.xp_run = 7;
  const uint64_t h2 = game_state_hash(g);
  g.xp_run = 0;
  const uint32_t rng0 = g.rng;
  const bool dropped = drop_spawn(g, g.pl[0].pos + v3(0, 0, -3.0f), PW_FURY);
  g.rng = rng0;                                 // (its sparks drew some numbers)
  const uint64_t h3 = game_state_hash(g);
  g.drop[0].t = 5;
  const uint64_t h3b = game_state_hash(g);
  drops_clear(g);
  g.pl[3].cards |= card_bit(CA_FIAMMA_LUNGA);
  const uint64_t h4 = game_state_hash(g);
  g.pl[3].cards = 0;
  const uint64_t h5 = game_state_hash(g);
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "l'impronta cambia con livelli in uso, esperienza del tentativo, bonus a terra e carte di livello (%d %d %d %d %d) e torna uguale (%d)",
           h1 != h0, h2 != h0, h3 != h0, h3b != h3, h4 != h0, h5 == h0);
  EXPECT(dropped && h1 != h0 && h2 != h0 && h3 != h0 && h3b != h3 && h4 != h0 && h5 == h0, buf);
  // The same scripted game with 0 and with 150 points (still level 1) is the same frame by frame;
  // with 200 (level 2) it is another game.
  static uint64_t tr[3][900];
  static const uint32_t XP[3] = { 0, 150, 200 };
  int wipes = 0;
  for (int run = 0; run < 3; ++run) {
    open_game(save_dir(run == 0 ? "sei_a" : (run == 1 ? "sei_b" : "sei_c")));
    for (int ch = 0; ch < NCHARS; ++ch) save_data()->xp[ch] = XP[run];
    game_set_cards_enabled(g, true);
    game_init(g);
    game_quick_start(g, 0, 2, "03");
    for (int f = 0; f < 900; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      tr[run][f] = game_state_hash(g);
    }
    wipes += g.map_wipes;
    game_set_cards_enabled(g, false);
  }
  int same = 0, diff = 0;
  for (int f = 0; f < 900; ++f) {
    same += tr[0][f] == tr[1][f];
    diff += tr[0][f] != tr[2][f];
  }
  snprintf(buf, sizeof(buf), "900 fotogrammi con due giocatori automatici: con 0 e con 150 punti %d impronte uguali; con 200 (livello 2) %d diverse", same, diff);
  EXPECT(wipes == 0 && same == 900 && diff > 800, buf);
}

// --- level cards ----------------------------------------------------------------------------------

// The cards offered to player i over many offers (bits).
static uint64_t offered_to(int i, int rounds) {
  uint64_t seen = 0;
  for (int r = 0; r < rounds; ++r) {
    cards_offer(g);
    for (int k = 0; k < g.offer[i].n; ++k) seen |= card_bit(g.offer[i].card[k]);
  }
  g.cards_open = false;
  return seen;
}

TEST_CASE("7) carte di livello: solo al loro eroe, dal loro livello") {
  game_set_cards_enabled(g, true);
  bool ok = true, some = false;
  char bad[200] = "";
  static const int LV[6] = { 1, 2, 3, 5, 6, 9 };
  for (int q = 0; q < 6; ++q) {
    const int lv = LV[q];
    open_game(save_dir("sette"));
    set_levels(lv);
    game_init(g);
    memset(g_pads, 0, sizeof(g_pads));
    game_quick_start(g, 0, 4, "0123");
    for (int i = 0; i < NHEROES_START; ++i) {
      const uint64_t seen = offered_to(i, 400);
      for (int c = CA_LEVEL_FIRST; c < NCARDS; ++c) {
        const bool want = card_hero(c) == i && card_level(c) <= lv;
        const bool got = ((seen >> c) & 1u) != 0u;
        some |= got;
        if (want != got) {
          ok = false;
          if (!bad[0]) snprintf(bad, sizeof(bad), " (%s al livello %d: %s %s)", CHARS[i].name, lv, CARDS[c].name, got ? "offerta" : "mai offerta");
        }
      }
      for (int c = 1; c < CA_LEVEL_FIRST; ++c)       // the cards of before keep coming
        if (!CARDS[c].combo && c != CA_GENEROSO && !(i == CH_ZOLFO && (c == CA_PERFORANTE || c == CA_RIMBALZO))) ok &= ((seen >> c) & 1u) != 0u;
    }
    // (0.10) Lesto and (0.11) Nembo, alone: their three cards from their level, never the others'.
    for (int h = CH_LESTO; h <= CH_NEMBO; ++h) {
      game_init(g);
      memset(g_pads, 0, sizeof(g_pads));
      const char who[2] = { (char)('0' + h), 0 };
      game_quick_start(g, 0, 1, who);
      const uint64_t mine = offered_to(0, 400);
      for (int c = CA_LEVEL_FIRST; c < NCARDS; ++c) {
        const bool want = card_hero(c) == h && card_level(c) <= lv;
        const bool got = ((mine >> c) & 1u) != 0u;
        if (want != got) {
          ok = false;
          if (!bad[0]) snprintf(bad, sizeof(bad), " (%s al livello %d: %s %s)", CHARS[h].name, lv, CARDS[c].name, got ? "offerta" : "mai offerta");
        }
      }
    }
  }
  snprintf(buf, sizeof(buf), "in 400 offerte per eroe ai livelli 1, 2, 3, 5, 6 e 9: ognuno vede le sue carte dal livello giusto, mai quelle degli altri%s", bad);
  EXPECT(ok && some, buf);
  // Mixed levels: only who has the level; a card already taken is not offered again.
  open_game(save_dir("sette"));
  save_data()->xp[CH_ASTRO] = 5400;
  save_data()->xp[CH_MOCHI] = 499;
  save_data()->xp[CH_MARZIO] = 500;
  save_data()->xp[CH_ZOLFO] = 0;
  game_init(g);
  game_quick_start(g, 0, 4, "0123");
  give_card(0, CA_QUARTO_RAZZO);
  uint64_t seen[NCHARS];
  for (int i = 0; i < NHEROES_START; ++i) seen[i] = offered_to(i, 400);
  const uint64_t level_bits = ~(card_bit(CA_LEVEL_FIRST) - 1u);
  EXPECT((seen[0] & level_bits) == (card_bit(CA_RAFFICA) | card_bit(CA_ESPLOSIVI)) && (seen[1] & level_bits) == 0 &&
             (seen[2] & level_bits) == card_bit(CA_GELO_PROFONDO) && (seen[3] & level_bits) == 0,
         "Astro al 10 con QUARTO RAZZO gia' presa: le altre due; Mochi a 499 punti nessuna; Marzio a 500 la prima; Zolfo a 0 nessuna");
  // The level counts as it was when the map started, also for who joins later with that hero.
  save_data()->xp[CH_ZOLFO] = 5400;
  player_leave(g, 3);
  player_join(g, 3, CH_ZOLFO, true);
  const uint64_t late = offered_to(3, 300);
  player_leave(g, 1);
  player_join(g, 1, CH_ASTRO, true);            // a second Astro: the same level cards as the first
  const uint64_t twin = offered_to(1, 400);
  EXPECT((late & level_bits) == 0 && (twin & level_bits) == (card_bit(CA_RAFFICA) | card_bit(CA_QUARTO_RAZZO) | card_bit(CA_ESPLOSIVI)),
         "vale il livello di inizio mappa (Zolfo salito intanto: niente); un secondo Astro vede le carte di Astro");
  game_set_cards_enabled(g, false);
}

TEST_CASE("8) la maschera delle carte oltre il bit 31") {
  open_game(save_dir("otto"));
  fresh(0, 2, "33");
  Player& p = g.pl[0];
  EXPECT(CA_FIAMMA_LUNGA >= 32 && sizeof(p.cards) == 8 && card_bit(CA_FIAMMA_LUNGA) == 0x100000000ull, "FIAMMA LUNGA e' la carta numero 32: serve una maschera a 64 bit");
  give_card(0, CA_FIAMMA_LUNGA);
  bool ok = has_card(p, CA_FIAMMA_LUNGA) && p.cards == 0x100000000ull;
  for (int c = 0; c < NCARDS; ++c)
    if (c != CA_FIAMMA_LUNGA) ok &= !has_card(p, c);
  ok &= !has_card(g.pl[1], CA_FIAMMA_LUNGA) && pl_range(p) > pl_range(g.pl[1]);
  EXPECT(ok, "presa: c'e' lei e nessun'altra (nemmeno la numero 0), e fa il suo effetto");
  give_card(0, CA_SERBATOIO);
  give_card(0, CA_PASSO);
  ok = __builtin_popcountll(p.cards) == 3 && has_card(p, CA_SERBATOIO) && has_card(p, CA_PASSO) && has_card(p, CA_FIAMMA_LUNGA);
  game_set_cards_enabled(g, true);
  const uint64_t ha = game_state_hash(g);
  p.cards &= ~card_bit(CA_FIAMMA_LUNGA);
  const uint64_t hb = game_state_hash(g);
  p.cards |= card_bit(CA_FIAMMA_LUNGA);
  // Not offered again once taken (level 9 in use for this check).
  g.hero_lv[CH_ZOLFO] = 9;
  const uint64_t seen0 = offered_to(0, 300), seen1 = offered_to(1, 300);
  game_set_cards_enabled(g, false);
  EXPECT(ok && ha != hb && !((seen0 >> CA_FIAMMA_LUNGA) & 1u) && ((seen1 >> CA_FIAMMA_LUNGA) & 1u) && ((seen0 >> CA_SETTE_BOLLE) & 1u),
         "insieme alle altre; conta nell'impronta; chi l'ha gia' non la rivede, il compagno si'");
  card_lose_all(g, 0);
  EXPECT(p.cards == 0 && !has_card(p, CA_FIAMMA_LUNGA), "chi lascia la partita le perde tutte");
}

TEST_CASE("9) Astro: RAFFICA LUNGA, QUARTO RAZZO, COLPI ESPLOSIVI") {
  open_game(save_dir("nove"));
  float yaw[8], dmg[8];
  int n[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "0");
    if (with) give_card(0, CA_RAFFICA);
    n[with] = count_new_shots(0, SK_BULLET, PAD_R, 20, yaw, dmg, 8);
  }
  // The four shots sweep the same fan: from half the opening on one side to half on the other.
  const float w = CHARS[CH_ASTRO].aim_w, mid = g.pl[0].burst_yaw;
  bool ok = n[0] == 3 && n[1] == 4;
  for (int k = 0; k < 4 && ok; ++k) ok &= near(d_wrap_pi(yaw[k] - mid), w * (0.5f - (float)k / 3.0f), 2e-3f);
  snprintf(buf, sizeof(buf), "RAFFICA LUNGA: %d colpi invece di %d, nello stesso ventaglio (%.3f ... %.3f rad)", n[1], n[0], (double)d_wrap_pi(yaw[0] - mid),
           (double)d_wrap_pi(yaw[3] - mid));
  EXPECT(ok && g.pl[0].ammo == CHARS[CH_ASTRO].ammo_max - 1.0f, buf);
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "0");
    if (with) give_card(0, CA_QUARTO_RAZZO);
    g.pl[0].charge = pl_special_cost(g.pl[0]);
    n[with] = count_new_shots(0, SK_ROCKET, PAD_L, 3, yaw, dmg, 8);
  }
  ok = n[0] == 3 && n[1] == 4;
  for (int k = 0; k < 4 && ok; ++k) ok &= near(d_wrap_pi(yaw[k] - g.pl[0].yaw), 0.55f * ((float)k - 1.5f), 2e-3f) && dmg[k] == 40.0f;
  snprintf(buf, sizeof(buf), "QUARTO RAZZO: lo speciale lancia %d razzi invece di %d", n[1], n[0]);
  EXPECT(ok, buf);
  // COLPI ESPLOSIVI: a shot that hits a monster also hurts the others within 1.2 m, by 40%.
  float side[2], far_[2], hit[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "0");
    if (with) give_card(0, CA_ESPLOSIVI);
    const Vec3 o = g.pl[0].pos;
    const int a = dummy_at(o + v3(0, 0, -3.0f)), b = dummy_at(o + v3(1.0f, 0, -3.0f)), c = dummy_at(o + v3(-2.6f, 0, -3.0f));
    Shot* s = shot_new(g, SK_BULLET, 0, o + v3(0, 0.85f, 0), v3(0, 0, -18.0f));
    s->left = 8.0f;
    s->dmg = 10.0f;
    s->r = 0.12f;
    s->fx = card_shot_fx(g, 0, SK_BULLET);
    for (int k = 0; k < 30; ++k) shots_update(g);
    hit[with] = DUMMY_HP - g.mo[a].hp;
    side[with] = DUMMY_HP - g.mo[b].hp;
    far_[with] = DUMMY_HP - g.mo[c].hp;
  }
  snprintf(buf, sizeof(buf), "COLPI ESPLOSIVI: un colpo da 10: %.1f al mostro colpito, %.1f a quello a 1 m (senza carta %.1f), %.1f a quello a 2,6 m",
           (double)hit[1], (double)side[1], (double)side[0], (double)far_[1]);
  EXPECT(hit[0] == 10.0f && hit[1] == 10.0f && side[0] == 0.0f && near(side[1], 4.0f) && far_[1] == 0.0f, buf);
  // The real shots carry it (and the level's damage); against a wall the burst reaches who is near.
  fresh(0, 1, "0");
  give_card(0, CA_ESPLOSIVI);
  count_new_shots(0, SK_BULLET, PAD_R, 2);
  bool fx = false;
  for (int s = 0; s < MAX_SHOTS; ++s)
    if (g.sh[s].alive && g.sh[s].kind == SK_BULLET) fx |= (g.sh[s].fx & SFX_BLAST) != 0;
  int wx = -1, wz = -1;
  for (int cz = 1; cz + 3 < g.L.H && wx < 0; ++cz)
    for (int cx = 0; cx < g.L.W && wx < 0; ++cx) {
      const uint8_t* c = &g.L.cell[cz][cx];
      if (c[0] == C_WALL && c[LV_MAX_W] == C_FLOOR && c[2 * LV_MAX_W] == C_FLOOR && c[3 * LV_MAX_W] == C_FLOOR) wx = cx, wz = cz;
    }
  float wall = -1.0f;
  if (wx >= 0) {
    quiet();
    const Vec3 c = cell_center(&g.L, wx, wz + 2);
    const int a = dummy_at(v3(c.x + 0.6f, 0.0f, c.z - 1.0f));     // next to where the shot hits the wall, out of its path
    Shot* s = shot_new(g, SK_BULLET, 0, v3(c.x - 0.3f, 0.85f, c.z), v3(0.0f, 0.0f, -17.0f));
    s->left = 30.0f;
    s->dmg = 10.0f;
    s->r = 0.12f;
    s->fx = SFX_BLAST;
    for (int k = 0; k < 30 && s->alive; ++k) shots_update(g);
    wall = DUMMY_HP - g.mo[a].hp;
  }
  snprintf(buf, sizeof(buf), "i colpi veri di Astro con la carta scoppiano; contro un muro prendono chi e' li' accanto (%.1f)", (double)wall);
  EXPECT(fx && near(wall, 4.0f), buf);
}

TEST_CASE("10) Mochi: SETTE SCHEGGE, GRANDE BALZO, ANELLO DOPPIO") {
  open_game(save_dir("dieci"));
  float yaw[8], dmg[8];
  int n[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "1");
    if (with) give_card(0, CA_SETTE_SCHEGGE);
    n[with] = count_new_shots(0, SK_SHARD, PAD_R, 2, yaw, dmg, 8);
  }
  float lo = 9.0f, hi = -9.0f;
  for (int k = 0; k < 7; ++k) {
    const float a = d_wrap_pi(yaw[k] - g.pl[0].yaw);
    lo = fminf(lo, a);
    hi = fmaxf(hi, a);
  }
  const float w = CHARS[CH_MOCHI].aim_w;
  snprintf(buf, sizeof(buf), "SETTE SCHEGGE: %d schegge invece di %d, nello stesso ventaglio (da %.3f a %.3f rad)", n[1], n[0], (double)lo, (double)hi);
  EXPECT(n[0] == 5 && n[1] == 7 && near(lo, -0.5f * w, 2e-3f) && near(hi, 0.5f * w, 2e-3f) && dmg[0] == 9.0f, buf);
  // The leap: blast radius 2.3 m (GRANDE BALZO 3.22 m), 12 shards (ANELLO DOPPIO 18).
  float blast[3];
  int ring[3];
  for (int run = 0; run < 3; ++run) {
    fresh(0, 1, "1");
    Player& p = g.pl[0];
    if (run == 1) give_card(0, CA_GRANDE_BALZO);
    if (run == 2) give_card(0, CA_ANELLO_DOPPIO);
    p.charge = pl_special_cost(p);
    g_pads[0].btn = 1u << PAD_L;
    step();
    memset(g_pads, 0, sizeof(g_pads));
    while (p.leap_n > 0 && p.leap_t < p.leap_n - 1) step();
    quiet();
    // A monster whose edge is 2.75 m from the landing point: outside 2.3 m, inside 3.22 m.
    const int m = dummy_at(v3(p.leap_b.x + 2.75f + MONS[MO_SCORPIONE].r, 0.0f, p.leap_b.z));
    step();
    blast[run] = DUMMY_HP - g.mo[m].hp;
    ring[run] = 0;
    for (int s = 0; s < MAX_SHOTS; ++s) ring[run] += g.sh[s].alive && g.sh[s].kind == SK_SHARD && g.sh[s].special && g.sh[s].owner == 0;
  }
  snprintf(buf, sizeof(buf), "GRANDE BALZO: lo schianto prende un mostro a 2,75 m (%.1f danni; senza carta %.1f); raggio %.2f m invece di %.2f", (double)blast[1],
           (double)blast[0], (double)(CHARS[CH_MOCHI].sp_w * 1.4f), (double)CHARS[CH_MOCHI].sp_w);
  EXPECT(blast[0] == 0.0f && blast[1] > 25.0f && blast[1] < 40.0f && CHARS[CH_MOCHI].sp_w == 2.3f, buf);
  fresh(0, 1, "1");
  const float w0 = pl_sp_w(g.pl[0]);
  give_card(0, CA_GRANDE_BALZO);
  EXPECT(w0 == 2.3f && near(pl_sp_w(g.pl[0]), 3.22f), "il cerchio della mira dello speciale e' largo quanto lo schianto (2,30 e 3,22 m)");
  snprintf(buf, sizeof(buf), "ANELLO DOPPIO: il salto lancia %d schegge invece di %d", ring[2], ring[0]);
  EXPECT(ring[0] == 12 && ring[1] == 12 && ring[2] == 18, buf);
}

TEST_CASE("11) Marzio: GELO PROFONDO, GRANDE TEMPESTA, QUARTA PALLA") {
  open_game(save_dir("undici"));
  float slow[2];
  int slow_t[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "2");
    if (with) give_card(0, CA_GELO_PROFONDO);
    const Vec3 o = g.pl[0].pos;
    const int a = dummy_at(o + v3(0, 0, -3.0f));
    Shot* s = shot_new(g, SK_FROST, 0, o + v3(0, 0.85f, 0), v3(0, 0, -14.0f));
    s->left = 8.0f;
    s->dmg = 6.0f;
    s->r = 0.16f;
    s->fx = card_shot_fx(g, 0, SK_FROST);
    for (int k = 0; k < 30; ++k) shots_update(g);
    slow[with] = g.mo[a].slow_k;
    slow_t[with] = g.mo[a].slow_t;
  }
  snprintf(buf, sizeof(buf), "GELO PROFONDO: il mostro colpito va al %.0f%% della sua velocita' (senza carta al %.0f%%), per lo stesso tempo", (double)(slow[1] * 100.0f),
           (double)(slow[0] * 100.0f));
  EXPECT(slow[0] == 0.6f && slow[1] == 0.4f && slow_t[0] == 90 && slow_t[1] == 90, buf);
  // The real shots carry it; the cards of before do not get it.
  fresh(0, 1, "2");
  give_card(0, CA_GELO_PROFONDO);
  count_new_shots(0, SK_FROST, PAD_R, 1);
  bool fx = false;
  for (int s = 0; s < MAX_SHOTS; ++s)
    if (g.sh[s].alive && g.sh[s].kind == SK_FROST) fx |= (g.sh[s].fx & SFX_DEEP) != 0;
  EXPECT(fx && !(card_shot_fx(g, 0, SK_BULLET) & SFX_DEEP), "le palle di ghiaccio di Marzio con la carta portano il gelo profondo");
  // The storm: radius 4 m (GRANDE TEMPESTA 5.2 m).
  float storm[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "2");
    Player& p = g.pl[0];
    if (with) give_card(0, CA_GRANDE_TEMPESTA);
    const Vec3 at = p.pos + v3(0, 0, -(4.5f + MONS[MO_SCORPIONE].r));   // its edge at 4.5 m: outside 4 m, inside 5.2 m
    const int m = dummy_at(at);
    p.blizzard_t = 13;
    for (int k = 0; k < 12; ++k) {
      p.invuln = 1000;
      g.mo[m].pos = at;
      step();
    }
    storm[with] = DUMMY_HP - g.mo[m].hp;
  }
  fresh(0, 1, "2");
  const float r0 = pl_sp_range(g.pl[0]);
  give_card(0, CA_GRANDE_TEMPESTA);
  snprintf(buf, sizeof(buf), "GRANDE TEMPESTA: un mostro a 4,5 m prende %.1f danni in 12 fotogrammi (senza carta %.1f); raggio %.2f m invece di %.2f", (double)storm[1],
           (double)storm[0], (double)pl_sp_range(g.pl[0]), (double)r0);
  EXPECT(storm[0] == 0.0f && storm[1] == 3.0f && r0 == 4.0f && near(pl_sp_range(g.pl[0]), 5.2f), buf);
  float yaw[8], dmg[8];
  int n[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "2");
    if (with) give_card(0, CA_QUARTA_PALLA);
    n[with] = count_new_shots(0, SK_FROST, PAD_R, 2, yaw, dmg, 8);
  }
  const float w = CHARS[CH_MARZIO].aim_w;
  bool ok = n[0] == 3 && n[1] == 4;
  for (int k = 0; k < 4 && ok; ++k) ok &= near(d_wrap_pi(yaw[k] - g.pl[0].yaw), w * (0.5f - (float)k / 3.0f), 2e-3f) && dmg[k] == 6.0f;
  snprintf(buf, sizeof(buf), "QUARTA PALLA: %d palle di ghiaccio invece di %d, nello stesso ventaglio", n[1], n[0]);
  EXPECT(ok, buf);
}

TEST_CASE("12) Zolfo: SERBATOIO GRANDE, SETTE BOLLE, FIAMMA LUNGA") {
  open_game(save_dir("dodici"));
  fresh(0, 1, "3");
  Player& p = g.pl[0];
  p.ammo = 20.0f;
  p.locked = true;
  give_card(0, CA_SERBATOIO);
  bool ok = pl_ammo_max(p) == 150.0f && p.ammo == 150.0f && !p.locked;
  // Flames until the bar is empty: 35 of them instead of 23 (4.2 each).
  int flames[2] = { 0, 0 };
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "3");
    if (with) give_card(0, CA_SERBATOIO);
    bool was[MAX_SHOTS];
    memset(was, 0, sizeof(was));
    g_pads[0].btn = 1u << PAD_R;
    for (int f = 0; f < 400 && !g.pl[0].locked; ++f) {
      step();
      for (int s = 0; s < MAX_SHOTS; ++s) {
        flames[with] += g.sh[s].alive && !was[s] && g.sh[s].kind == SK_FLAME;
        was[s] = g.sh[s].alive;
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
  }
  // Then the bigger bar fills up again, in the same time as the normal one.
  int frames = 0;
  while (g.pl[0].ammo < 150.0f && frames < 400) {
    step();
    frames++;
  }
  snprintf(buf, sizeof(buf), "SERBATOIO GRANDE: barra da 150 subito piena; %d fiammate prima di svuotarla invece di %d; si riempie fino a %.0f in %d fotogrammi",
           flames[1], flames[0], (double)g.pl[0].ammo, frames);
  EXPECT(ok && flames[0] == 23 && flames[1] == 35 && g.pl[0].ammo == 150.0f && !g.pl[0].locked &&
             frames <= CHARS[CH_ZOLFO].reload_wait + CHARS[CH_ZOLFO].reload_frames + 2 && frames >= CHARS[CH_ZOLFO].reload_frames - 2,
         buf);
  // Fallen and back: the bar is the big one.
  kill_player(0);
  step(WIPE_ZONE_FRAMES + 2);
  EXPECT(g.pl[0].alive && has_card(g.pl[0], CA_SERBATOIO) && g.pl[0].ammo == 150.0f, "zona rifatta: la carta resta e si riparte con la barra grande piena");
  float yaw[8], dmg[8];
  int n[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "3");
    if (with) give_card(0, CA_SETTE_BOLLE);
    g.pl[0].charge = pl_special_cost(g.pl[0]);
    n[with] = count_new_shots(0, SK_LAVA, PAD_L, 2, yaw, dmg, 8);
  }
  float lo = 9.0f, hi = -9.0f;
  for (int s = 0; s < MAX_SHOTS; ++s)
    if (g.sh[s].alive && g.sh[s].kind == SK_LAVA) {
      const float a = d_wrap_pi(yaw_of(g.sh[s].dest.x - g.pl[0].pos.x, g.sh[s].dest.z - g.pl[0].pos.z) - g.pl[0].yaw);
      lo = fminf(lo, a);
      hi = fmaxf(hi, a);
    }
  snprintf(buf, sizeof(buf), "SETTE BOLLE: l'eruzione lancia %d bolle di lava invece di %d (ventaglio da %.2f a %.2f rad)", n[1], n[0], (double)lo, (double)hi);
  EXPECT(n[0] == 5 && n[1] == 7 && near(lo, -0.6f, 2e-2f) && near(hi, 0.6f, 2e-2f) && dmg[0] == 50.0f, buf);
  // FIAMMA LUNGA: +30% of range, for the shots, the aim drawn and the bots (they all read pl_range).
  fresh(0, 1, "3");
  const float r0 = pl_range(g.pl[0]);
  give_card(0, CA_FIAMMA_LUNGA);
  const float r1 = pl_range(g.pl[0]);
  count_new_shots(0, SK_FLAME, PAD_R, 1);
  float left = 0.0f;
  for (int s = 0; s < MAX_SHOTS; ++s)
    if (g.sh[s].alive && g.sh[s].kind == SK_FLAME) left = fmaxf(left, g.sh[s].left);
  give_card(0, CA_GITTATA);
  snprintf(buf, sizeof(buf), "FIAMMA LUNGA: gittata %.2f m invece di %.2f (la fiamma parte con %.2f m davanti); con LUNGA GITTATA %.3f", (double)r1, (double)r0,
           (double)left, (double)pl_range(g.pl[0]));
  EXPECT(r0 == 4.2f && near(r1, 5.46f) && left > 5.2f && left <= r1 && near(pl_range(g.pl[0]), 4.2f * 1.25f * 1.3f), buf);
  // The flame really gets there: a monster at 5 m is burnt only with the card.
  float burnt[2];
  for (int with = 0; with < 2; ++with) {
    fresh(0, 1, "3");
    if (with) give_card(0, CA_FIAMMA_LUNGA);
    const Vec3 at = g.pl[0].pos + v3(0, 0, -6.3f);
    const int m = dummy_at(at);
    g_pads[0].btn = 1u << PAD_R;
    for (int f = 0; f < 90; ++f) {
      g.mo[m].pos = at;
      g.pl[0].invuln = 1000;
      step();
    }
    memset(g_pads, 0, sizeof(g_pads));
    burnt[with] = DUMMY_HP - g.mo[m].hp;
  }
  snprintf(buf, sizeof(buf), "un mostro a 6,3 m: %.1f danni con la carta, %.1f senza", (double)burnt[1], (double)burnt[0]);
  EXPECT(burnt[0] == 0.0f && burnt[1] > 4.0f, buf);
}

TEST_CASE("13) le carte e la fine mappa stanno nei loro riquadri in ogni lingua") {
  for (int l = 0; l < NLANGS; ++l) {
    lang_set(l);
    char why[200], what[260];
    bool ok = cards_layout_ok(g, why, sizeof(why));
    snprintf(what, sizeof(what), "%s: %s", save_lang_id(l), ok ? "le carte (anche quelle di livello) con 1, 2, 3 e 4 giocatori" : why);
    EXPECT(ok, what);
    ok = stats_layout_ok(why, sizeof(why));
    snprintf(what, sizeof(what), "%s: %s", save_lang_id(l), ok ? "fine mappa: esperienza, livello, carta nuova, 4 giocatori dentro il margine" : why);
    EXPECT(ok, what);
  }
  lang_set(LANG_IT);
}

// --- power-ups left by the monsters -------------------------------------------------------------------

// Defeats n monsters of that type at pos, one at a time (the ground cleared each time): how many
// left a power-up, of which kinds; mixes what happened into *trace.
static int drops_of(int type, Vec3 pos, int n, bool summoned, int* kinds, uint64_t* trace) {
  int drops = 0;
  for (int k = 0; k < n; ++k) {
    drops_clear(g);
    memset(g.pa, 0, sizeof(g.pa));
    monsters_clear(g);                       // (0.12) the shards a colossus breaks into
    const int m = monster_at(type, pos, summoned);
    if (m < 0) return -1;
    defeat(m);
    const int now = drops_count(g);
    drops += now;
    if (now && kinds) kinds[g.drop[0].pw]++;
    if (trace) *trace = (*trace ^ (uint64_t)(now ? 1 + g.drop[0].pw : 0)) * 1099511628211ull;
  }
  drops_clear(g);
  return drops;
}

TEST_CASE("14) bonus dai mostri: quanto spesso, quali, sempre uguali con lo stesso numero di partenza") {
  open_game(save_dir("quattordici"));
  // The Earth's four monsters (MO_SCORPIONE..MO_GUERRIERO).
  const int NT = MO_GUERRIERO + 1;
  static const float WANT[NT] = { 5.0f, 5.0f, 2.0f, 12.0f };
  static const float TOL[NT] = { 1.2f, 1.2f, 0.8f, 1.8f };
  static const char* const NAMES[NT] = { "scorpione", "arciere", "scarabeo", "guerriero" };
  const int N = 4000;
  uint64_t trace[3] = { 0, 0, 0 };
  int got[3][MO_NTYPES], kinds[NPOWERS] = { 0, 0, 0, 0 };
  for (int run = 0; run < 3; ++run) {
    fresh(0, 1, "0");
    g.rng = run == 2 ? 0xC0FFEE11u : 0x12345678u;
    const Vec3 at = g.pl[0].pos + v3(0, 0, -4.0f);
    trace[run] = 1469598103934665603ull;
    for (int type = 0; type < NT; ++type) got[run][type] = drops_of(type, at, N, false, run == 0 ? kinds : NULL, &trace[run]);
  }
  bool ok = MONS[MO_SCORPIONE].drop_pct == 5 && MONS[MO_ARCIERE].drop_pct == 5 && MONS[MO_SCARABEO].drop_pct == 2 &&
            MONS[MO_GUERRIERO].drop_pct == 12;
  int total = 0;
  for (int type = 0; type < NT; ++type) {
    const float pct = 100.0f * (float)got[0][type] / (float)N;
    ok &= fabsf(pct - WANT[type]) <= TOL[type];
    total += got[0][type];
    printf("  %s: %d bonus su %d (%.2f%%, attesi %.0f%%)\n", NAMES[type], got[0][type], N, (double)pct, (double)WANT[type]);
  }
  EXPECT(ok, "4000 mostri sconfitti per tipo: scarabeo 2%, scorpione e arciere 5%, guerriero 12% (entro la tolleranza)");
  const float share[NPOWERS] = { 100.0f * (float)kinds[PW_SPEED] / (float)total, 100.0f * (float)kinds[PW_FURY] / (float)total,
                                 100.0f * (float)kinds[PW_INVINCIBLE] / (float)total, 100.0f * (float)kinds[PW_CHARGE] / (float)total };
  snprintf(buf, sizeof(buf), "%d bonus: VELOCITA' %.0f%%, FURIA %.0f%%, CARICA %.0f%%, INVINCIBILE %.0f%% (come dalle casse: 30, 25, 25, 20)", total,
           (double)share[PW_SPEED], (double)share[PW_FURY], (double)share[PW_CHARGE], (double)share[PW_INVINCIBLE]);
  EXPECT(fabsf(share[PW_SPEED] - 30.0f) < 5.0f && fabsf(share[PW_FURY] - 25.0f) < 5.0f && fabsf(share[PW_CHARGE] - 25.0f) < 5.0f &&
             fabsf(share[PW_INVINCIBLE] - 20.0f) < 5.0f,
         buf);
  bool same = trace[0] == trace[1], other = trace[0] != trace[2];
  for (int type = 0; type < NT; ++type) same &= got[0][type] == got[1][type];
  EXPECT(same && other, "stesso numero di partenza: gli stessi bonus dagli stessi mostri; un altro numero: altri");
  // The monsters called in by a boss leave nothing (and draw no number).
  fresh(0, 1, "0");
  const Vec3 at = g.pl[0].pos + v3(0, 0, -4.0f);
  int none = 0;
  for (int type = 0; type < MO_NTYPES; ++type) none += drops_of(type, at, 1000, true, NULL, NULL);
  Monster fake;
  memset(&fake, 0, sizeof(fake));
  fake.type = MO_GUERRIERO;
  fake.summoned = true;
  fake.pos = at;
  const uint32_t rng0 = g.rng;
  for (int k = 0; k < 200; ++k) drop_from_monster(g, fake);
  const bool no_draw = g.rng == rng0;
  fake.summoned = false;
  drop_from_monster(g, fake);
  EXPECT(none == 0 && no_draw && g.rng != rng0, "4000 mostri chiamati dal boss: nessun bonus, e nessun numero tirato per loro");
}

TEST_CASE("15) bonus a terra: al massimo 4, non su acqua, cenote o ostacoli") {
  open_game(save_dir("quindici"));
  fresh(0, 1, "0");
  const Vec3 o = g.pl[0].pos + v3(0, 0, -5.0f);
  bool ok = true;
  for (int k = 0; k < MAX_DROPS; ++k) ok &= drop_spawn(g, o + v3((float)k - 1.5f, 0, 0), k % NPOWERS);
  const bool fifth = drop_spawn(g, o + v3(0, 0, -1.0f), PW_SPEED);
  EXPECT(MAX_DROPS == 4 && ok && !fifth && drops_count(g) == 4, "quattro a terra; il quinto non viene lasciato");
  // Monsters defeated with four already on the ground leave nothing more.
  g.rng = 0x2468ACE1u;
  int extra = 0;
  for (int k = 0; k < 300; ++k) {
    defeat(monster_at(MO_GUERRIERO, o + v3(0, 0, -2.0f)));
    extra += drops_count(g) != 4;
  }
  drops_clear(g);
  EXPECT(extra == 0, "300 guerrieri sconfitti con quattro bonus a terra: restano quattro");
  // When one is taken or expires there is room again.
  for (int k = 0; k < MAX_DROPS; ++k) drop_spawn(g, o + v3((float)k - 1.5f, 0, 0), PW_FURY);
  g.drop[2].alive = false;
  EXPECT(drop_spawn(g, o + v3(0, 0, -1.0f), PW_SPEED) && drops_count(g) == 4 && g.drop[2].pw == PW_SPEED, "liberato un posto, se ne puo' lasciare un altro");
  drops_clear(g);
  // Where a hero cannot walk nothing is left: water, cenote, walls, crates, outside the map.
  int water = 0, pit = 0, wall = 0, crate = 0, tried_water = 0, tried_pit = 0, tried_wall = 0, tried_crate = 0, floor_ok = 0, tried_floor = 0;
  int scarab_water = 0;
  for (int m = 0; m < maps_count(); ++m) {
    fresh(m, 1, "0");
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        const int c = g.L.cell[cz][cx];
        const Vec3 at = cell_center(&g.L, cx, cz);
        drops_clear(g);
        if (c == C_WATER) { tried_water++; water += drop_spawn(g, at, PW_SPEED); }
        else if (c == C_PIT) { tried_pit++; pit += drop_spawn(g, at, PW_SPEED); }
        else if (c == C_WALL || c == C_ROCK || c == C_TREE) { tried_wall++; wall += drop_spawn(g, at, PW_SPEED); }
        else if (c == C_BREAK || c == C_CRATE) { tried_crate++; crate += drop_spawn(g, at, PW_SPEED); }
        else if ((c == C_FLOOR || c == C_PATH) && g.L.zone[cz][cx] >= 0) { tried_floor++; floor_ok += drop_spawn(g, at, PW_SPEED); }
        // A flying scarab defeated over the water (or the cenote): 150 of them, nothing left.
        if ((c == C_WATER || c == C_PIT) && scarab_water >= 0 && tried_water + tried_pit <= 4) {
          drops_clear(g);
          const int d = drops_of(MO_SCARABEO, at, 150, false, NULL, NULL);
          scarab_water = d < 0 ? -1 : scarab_water + d;
        }
      }
    drops_clear(g);
    EXPECT(!drop_spawn(g, v3(-1000.0f, 0, 0), PW_SPEED) && !drop_spawn(g, v3(0, 0, 50.0f), PW_SPEED), "fuori dalla mappa: niente");
  }
  snprintf(buf, sizeof(buf), "in tutte le mappe: acqua %d su %d, cenote %d su %d, muri massi e alberi %d su %d, casse %d su %d; sul terreno delle zone %d su %d",
           water, tried_water, pit, tried_pit, wall, tried_wall, crate, tried_crate, floor_ok, tried_floor);
  EXPECT(tried_water > 0 && tried_pit > 0 && tried_wall > 0 && tried_crate > 0 && water == 0 && pit == 0 && wall == 0 && crate == 0 &&
             tried_floor > 0 && floor_ok == tried_floor,
         buf);
  EXPECT(scarab_water == 0, "scarabei sconfitti in volo sopra l'acqua o il cenote: nessun bonus");
  // A broken crate is ground again.
  fresh(0, 1, "0");
  int d = -1;
  for (int k = 0; k < g.L.ndyn && d < 0; ++k)
    if (g.L.dyn[k].type == C_BREAK && !g.L.dyn[k].capsule) d = k;
  const Vec3 cc = cell_center(&g.L, g.L.dyn[d].cx, g.L.dyn[d].cz);
  const bool whole = drop_spawn(g, cc, PW_FURY);
  crate_damage(g, d, 1000.0f, v3(0, 0, 0));
  EXPECT(!whole && drop_spawn(g, cc, PW_FURY), "dove c'era una cassa, una volta rotta, si'");
  // Forcing one: with a given kind no number is drawn; with a random kind exactly one.
  drops_clear(g);
  const uint32_t r0 = g.rng;
  const Vec3 at = g.pl[0].pos + v3(0, 0, -5.0f);
  memset(g.pa, 0, sizeof(g.pa));
  drop_spawn(g, at, PW_INVINCIBLE);
  const bool given = g.drop[0].pw == PW_INVINCIBLE && near(g.drop[0].pos.x, at.x) && near(g.drop[0].pos.z, at.z) && g.drop[0].t == 0;
  g.rng = r0;
  Game* twin = game_create();
  memcpy(twin, &g, sizeof(Game));
  const int want = power_roll(*twin);
  game_destroy(twin);
  drops_clear(g);
  memset(g.pa, 0, sizeof(g.pa));
  g.rng = r0;
  drop_spawn(g, at, -1);
  EXPECT(given && g.drop[0].alive && g.drop[0].pw == want, "drop_spawn: con un tipo dato e' quello; con -1 e' a caso, con il primo numero del generatore");
}

TEST_CASE("16) bonus a terra: si prendono passandoci sopra, lampeggiano e spariscono, via con la zona rifatta") {
  open_game(save_dir("sedici"));
  // Taken by walking over it, after it has popped up: like those of the crates.
  for (int pw = 0; pw < NPOWERS; ++pw) {
    fresh(0, 2, "01");
    const Vec3 at = g.pl[0].pos + v3(0, 0, -3.0f);
    drop_spawn(g, at, pw);
    g.pl[0].pos = at;
    step(DROP_POP - 2);
    const bool early = g.drop[0].alive && g.drop[0].t == DROP_POP - 2;
    step(3);
    const Player& p = g.pl[0];
    const bool got = !g.drop[0].alive && (pw == PW_CHARGE ? p.charge >= pl_special_cost(p) : p.pw_t[pw] > PW_FRAMES[pw] - 10);
    snprintf(buf, sizeof(buf), "%s: non subito (salta fuori per %d fotogrammi), poi lo prende chi ci sta sopra", PW_NAME[pw], DROP_POP);
    EXPECT(early && got, buf);
  }
  {
    // From far away no; CARICA with the special ready stays for a teammate; CALAMITA takes it from 3 m.
    fresh(0, 2, "01");
    const Vec3 at = g.pl[0].pos + v3(0, 0, -4.0f);
    drop_spawn(g, at, PW_CHARGE);
    step(60);
    const bool far_ = g.drop[0].alive;
    g.pl[0].charge = pl_special_cost(g.pl[0]);
    g.pl[0].pos = at;
    step(30);
    const bool stays = g.drop[0].alive;
    g.pl[1].pos = at;
    step(2);
    EXPECT(far_ && stays && !g.drop[0].alive && g.pl[1].charge >= pl_special_cost(g.pl[1]),
           "da lontano no; CARICA: chi ha gia' lo speciale pronto la lascia, la prende un compagno");
    drop_spawn(g, g.pl[0].pos + v3(0, 0, 2.5f), PW_FURY);
    step(DROP_POP + 2);
    const bool not_yet = g.drop[0].alive;
    give_card(0, CA_CALAMITA);
    step(2);
    EXPECT(not_yet && !g.drop[0].alive && g.pl[0].pw_t[PW_FURY] > 0, "con CALAMITA si prende da 2,5 m, come quelli delle casse");
    // Whoever is down does not take anything.
    g.pl[0].cards = 0;
    g.pl[1].pos = at + v3(0, 0, -3.0f);
    drop_spawn(g, g.pl[1].pos, PW_SPEED);
    kill_player(1);
    step(DROP_POP + 5);
    EXPECT(g.drop[0].alive && !g.pl[1].alive, "chi e' a terra non prende niente");
  }
  {
    // Twelve seconds, the last three blinking; the time does not run in the pause.
    fresh(0, 1, "0");
    const Vec3 at = g.pl[0].pos + v3(0, 0, -6.0f);
    drop_spawn(g, at, PW_SPEED);
    step(100);
    g.paused = true;
    step(50);
    const bool held = g.drop[0].t == 100;
    g.paused = false;
    step(DROP_FRAMES - 101);
    const bool last = g.drop[0].alive && g.drop[0].t == DROP_FRAMES - 1;
    step();
    snprintf(buf, sizeof(buf), "nessuno lo prende: sparisce dopo %d fotogrammi (12 secondi); in pausa il tempo non passa", DROP_FRAMES);
    EXPECT(DROP_FRAMES == 720 && DROP_WARN == 180 && held && last && !g.drop[0].alive && drops_count(g) == 0, buf);
    Drop d;
    memset(&d, 0, sizeof(d));
    d.alive = true;
    int hidden_before = 0, hidden_warn = 0, shown_warn = 0, flips_slow = 0, flips_fast = 0;
    for (d.t = 0; d.t < DROP_FRAMES; ++d.t) {
      const bool on = drop_shown(d, (unsigned)d.t);
      Drop prev = d;
      prev.t = d.t - 1;
      const bool flip = d.t > 0 && on != drop_shown(prev, (unsigned)(d.t - 1));
      if (d.t <= DROP_FRAMES - DROP_WARN) hidden_before += !on;
      else {
        hidden_warn += !on;
        shown_warn += on;
        if (DROP_FRAMES - d.t < DROP_WARN / 3) flips_fast += flip;
        else flips_slow += flip;
      }
    }
    snprintf(buf, sizeof(buf), "si vede sempre fino a 3 secondi dalla fine, poi lampeggia (%d fotogrammi si' e %d no), piu' in fretta nell'ultimo secondo (%d cambi contro %d in due)",
             shown_warn, hidden_warn, flips_fast, flips_slow);
    EXPECT(hidden_before == 0 && hidden_warn > 60 && shown_warn > 60 && flips_fast > flips_slow / 2 + 2 && flips_slow >= 10, buf);
  }
  {
    // Zone replayed, map restarted, another map: they go away.
    fresh(0, 1, "0");
    drop_spawn(g, g.pl[0].pos + v3(0, 0, -6.0f), PW_FURY);
    kill_player(0);
    const bool there = drops_count(g) == 1 && g.phase == PH_WIPE && !g.wipe_map;
    step(WIPE_ZONE_FRAMES);
    const bool zone = drops_count(g) == 0 && g.phase == PH_FIGHT;
    quiet();
    drop_spawn(g, g.pl[0].pos + v3(0, 0, -6.0f), PW_FURY);
    g.pl[0].lives = 1;
    kill_player(0);
    step(WIPE_MAP_FRAMES);
    const bool again = drops_count(g) == 0 && g.map_wipes == 1;
    quiet();
    drop_spawn(g, g.pl[0].pos + v3(0, 0, -6.0f), PW_FURY);
    const bool put = drops_count(g) == 1;
    start_map(g, 1);
    EXPECT(there && zone && again && put && drops_count(g) == 0, "zona rifatta, mappa da capo, altra mappa: i bonus a terra spariscono");
    // Next zone: those left behind stay until they expire (nobody clears them).
    fresh(0, 1, "0");
    drop_spawn(g, g.pl[0].pos + v3(0, 0, -6.0f), PW_FURY);
    const bool in2 = enter_next();
    EXPECT(in2 && drops_count(g) <= 1, "nella zona dopo non si azzera niente: scadono da soli");
  }
  {
    // In a real fight: monsters defeated by the players leave them where they fell.
    fresh(0, 1, "0");
    g.rng = 0x51F15EEDu;
    int left = 0, placed_ok = 0;
    for (int k = 0; k < 400 && left < 3; ++k) {
      const Vec3 at = g.pl[0].pos + v3(0.3f * (float)(k % 5), 0, -5.0f - 0.2f * (float)(k % 7));
      const int before = drops_count(g);
      const int m = monster_at(MO_GUERRIERO, at);
      g.mo[m].hp = 1.0f;
      damage_monster(g, m, 5.0f, 0, v3(0, 0, -1), 0.0f, true);
      if (drops_count(g) > before) {
        left++;
        for (int q = 0; q < MAX_DROPS; ++q)
          if (g.drop[q].alive && g.drop[q].t == 0) placed_ok += near(g.drop[q].pos.x, g.mo[m].pos.x) && near(g.drop[q].pos.z, g.mo[m].pos.z) && g.drop[q].pos.y == 0.0f;
      }
    }
    snprintf(buf, sizeof(buf), "guerrieri sconfitti da un giocatore: %d bonus lasciati dove sono caduti (%d)", left, placed_ok);
    EXPECT(left == 3 && placed_ok == 3 && g.pl[0].kills > 0, buf);
  }
}

// --- end-of-map screen and a whole game --------------------------------------------------------------

TEST_CASE("17) fine mappa: l'esperienza contata, LIVELLO n! con la fanfara, la carta nuova") {
  GameEvents ev;
  memset(&ev, 0, sizeof(ev));
  ev.sound_ui = hear_ui;
  game_set_events(g, ev);
  // Astro 5 points from level 3 (a card), Mochi far from everything, Marzio already at level 10.
  open_game(save_dir("diciassette"));
  save_data()->xp[CH_ASTRO] = 495;
  save_data()->xp[CH_MOCHI] = 950;
  save_data()->xp[CH_MARZIO] = 6000;
  fresh(0, 3, "012");
  const bool done = complete_map();
  const int gain = XP_MAP + XP_STAR * star_count(g.stars_got);
  memset(g_ui_snd, 0, sizeof(g_ui_snd));
  int frames = 0;
  while (g.screen != SC_STATS && frames++ < 400) step();
  step(260);
  snprintf(buf, sizeof(buf), "Astro da 495 a %u (livello 3), Mochi e Marzio senza salire: una fanfara (%d), i tic del conteggio (%d)",
           (unsigned)save_data()->xp[CH_ASTRO], g_ui_snd[SND_LEVEL_UP], g_ui_snd[SND_XP]);
  EXPECT(done && g.screen == SC_STATS && g.xp_before[CH_ASTRO] == 495 && g.xp_gain[CH_ASTRO] == gain && level_of_xp(save_data()->xp[CH_ASTRO]) == 3 &&
             level_of_xp(save_data()->xp[CH_MOCHI]) == 4 && g_ui_snd[SND_LEVEL_UP] == 1 && g_ui_snd[SND_XP] >= 5 && g_ui_snd[SND_XP] <= 15,
         buf);
  EXPECT(hero_level(g, CH_ASTRO) == 3 && hero_level(g, CH_MARZIO) == 10, "sulla schermata di fine mappa hero_level risponde gia' dal salvataggio (Astro 3)");
  // Nobody gains a level: no fanfare.
  fresh(0, 1, "1");
  complete_map();
  memset(g_ui_snd, 0, sizeof(g_ui_snd));
  frames = 0;
  while (g.screen != SC_STATS && frames++ < 400) step();
  step(260);
  EXPECT(g.screen == SC_STATS && g_ui_snd[SND_LEVEL_UP] == 0 && g_ui_snd[SND_XP] > 0 && g_ui_snd[SND_STAR] >= 2, "nessun livello: niente fanfara (le stelle e il conteggio si')");
  // A is accepted as before, also during the count.
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS, "A: avanti, come prima");
  game_set_events(g, view_events(&v));
}

TEST_CASE("18) partita con livelli, carte di livello e bonus: si ripete uguale") {
  uint64_t h[2] = { 0, 0 };
  int taken[2] = { 0, 0 }, left[2] = { 0, 0 }, level_cards[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "diciotto_b" : "diciotto_a"));
    set_levels(9);
    game_set_cards_enabled(g, true);
    game_init(g);
    game_quick_start(g, 0, 4, "0123");
    int pw_before[MAX_PLAYERS] = { 0, 0, 0, 0 };
    for (int f = 0; f < 5000; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 4);
      const int drops0 = drops_count(g);
      game_update(g, pads);
      left[run] += drops_count(g) > drops0;
      for (int i = 0; i < MAX_PLAYERS; ++i) {
        int now = 0;
        for (int k = 0; k < NPW_TIMED; ++k) now += g.pl[i].pw_t[k];
        taken[run] += now > pw_before[i] + 100;
        pw_before[i] = now;
      }
      h[run] ^= game_state_hash(g) * (uint64_t)(f + 1);
    }
    for (int i = 0; i < MAX_PLAYERS; ++i) level_cards[run] += __builtin_popcountll(g.pl[i].cards >> CA_LEVEL_FIRST);
    game_set_cards_enabled(g, false);
  }
  snprintf(buf, sizeof(buf), "5000 fotogrammi in quattro al livello 9: %d bonus lasciati dai mostri, %d bonus presi, %d carte di livello in mano alla fine; stesse impronte",
           left[0], taken[0], level_cards[0]);
  EXPECT(h[0] == h[1] && left[0] == left[1] && taken[0] == taken[1] && level_cards[0] == level_cards[1] && left[0] >= 1, buf);
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  int lang = LANG_IT;
  for (int i = 1; i + 1 < argc; ++i) {
    if (!strcmp(argv[i], "--immagini")) g_shots = argv[i + 1];
    if (!strcmp(argv[i], "--lingua"))
      for (int l = 0; l < NLANGS; ++l)
        if (!strcmp(argv[i + 1], save_lang_id(l))) lang = l;
  }
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  game_set_cards_enabled(g, false);
  const int failed = run_tests(argc, argv);
  if (g_shots) {
    printf("19) schermate (%s)\n", save_lang_id(lang));
    char name[64];
    // End of map, alone: Astro gains level 3 and its first card.
    open_game(save_dir("immagini1"));
    save_data()->xp[CH_ASTRO] = 400;
    lang_set(lang);
    fresh(0, 1, "0");
    xp_add(g, 85);
    g.pl[0].kills = 23;
    g.pl[0].dmg_done = 1840.0f;
    g.explorer_free = true;
    complete_map();
    while (g.screen != SC_STATS) step();
    static const int AT1[5] = { 100, 130, 150, 230, 300 };
    for (int k = 0; k < 5; ++k) {
      while (g.screen_t < AT1[k]) step();
      snprintf(name, sizeof(name), "fine_mappa_1_%s_%03d", save_lang_id(lang), AT1[k]);
      shot(name);
    }
    // In four: Astro to level 2, Mochi to level 3 (card), Marzio to level 6 (card), Zolfo stays at 10.
    open_game(save_dir("immagini4"));
    save_data()->xp[CH_ASTRO] = 60;
    save_data()->xp[CH_MOCHI] = 330;
    save_data()->xp[CH_MARZIO] = 1850;
    save_data()->xp[CH_ZOLFO] = 5600;
    lang_set(lang);
    fresh(0, 4, "0123");
    xp_add(g, 37);
    for (int i = 0; i < 4; ++i) {
      g.pl[i].kills = 31 - 7 * i;
      g.pl[i].dmg_done = 2950.0f - 610.0f * (float)i;
      g.pl[i].deaths = i == 2 ? 2 : 0;
    }
    complete_map();
    while (g.screen != SC_STATS) step();
    static const int AT4[4] = { 140, 200, 300, 420 };
    for (int k = 0; k < 4; ++k) {
      while (g.screen_t < AT4[k]) step();
      snprintf(name, sizeof(name), "fine_mappa_4_%s_%03d", save_lang_id(lang), AT4[k]);
      shot(name);
    }
    // Card choice with the level cards, 1 and 4 players (the longest names).
    for (int np = 1; np <= 4; np += 3) {
      open_game(save_dir("immagini_carte"));
      set_levels(9);
      lang_set(lang);
      game_set_cards_enabled(g, true);
      game_init(g);
      memset(g_pads, 0, sizeof(g_pads));
      game_quick_start(g, 0, np, np == 1 ? "3" : "0123");
      for (int i = 0; i < np; ++i) {
        const int ch = g.pl[i].ch;
        g.offer[i].card[0] = (uint8_t)level_card(ch, 3);
        g.offer[i].card[1] = (uint8_t)level_card(ch, 6);
        g.offer[i].card[2] = (uint8_t)level_card(ch, 9);
        g.offer[i].n = 3;
        g.offer[i].sel = (int8_t)(i % 3);
      }
      while (g.cards_open && g.cards_age <= CARDS_BANNER_MIN) step();
      for (int i = 0; i < np; ++i) g_pads[i].btn = 1u << PAD_A;
      step();
      memset(g_pads, 0, sizeof(g_pads));
      step(3);
      snprintf(name, sizeof(name), "carte_%d_%s", np, save_lang_id(lang));
      shot(name);
      if (np == 4) {
        g_pads[1].btn = 1u << PAD_A;
        step();
        memset(g_pads, 0, sizeof(g_pads));
        step(3);
        snprintf(name, sizeof(name), "carte_%d_%s_presa", np, save_lang_id(lang));
        shot(name);
      }
      game_set_cards_enabled(g, false);
    }
    // In play: power-ups on the ground (one about to expire), level cards at work.
    open_game(save_dir("immagini_gioco"));
    lang_set(lang);
    fresh(0, 2, "30");
    for (int k = 0; k < MAX_DROPS; ++k) drop_spawn(g, g.pl[0].pos + v3(-3.0f + 2.0f * (float)k, 0, -3.0f), k);
    step(40);
    quiet();
    snprintf(name, sizeof(name), "bonus_a_terra_%s", save_lang_id(lang));
    shot(name);
    lang_set(LANG_IT);
  }
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

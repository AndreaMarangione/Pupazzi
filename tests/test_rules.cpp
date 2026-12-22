// Rules tests (0.5): lives (alone: zone replayed, out of lives: map restarted; with more players:
// back in after 5 seconds, out of lives: out, all down together: map restarted), who leaves and
// comes back, VITA EXTRA, third star, planet rounds unlocked with the stars, difficulty of the
// round, maps unlocked per planet and the 0.4 save; since 0.5.4 the power-ups in the crates; since
// 0.5.6 the game chosen when two consoles offer the same saved game in the LAN; since 0.7 the
// tables of the registry of the planets. Uses the game without a frontend (like test_aim) and a
// save in a temporary directory.
//   make build/native/test_rules && ./build/native/test_rules [--immagini DIR]
// With --immagini it also writes the HUD screens (PPM at 640x480, software renderer): player
// icons with one down and one out of lives, arena, maps menu, end of the arena.
#include "game/sim/game_int.h"
#include "game/sim/worlds/luna.h"
#include "game/sim/worlds/marte.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
#include "game/view/level_mesh.h"
#include "game/view/models.h"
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
static char g_base[64] = "/tmp/pupazzi_test_rules_XXXXXX";
static char g_lastmsg[400];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) {
    game_update(g, g_pads);
    if (g.msg_t > 0) snprintf(g_lastmsg, sizeof(g_lastmsg), "%s / %s", g.msg, g.msg2);
  }
}

static void press(int i, int b) {
  memset(g_pads, 0, sizeof(g_pads));
  step();
  g_pads[i].btn = (uint16_t)(1u << b);
  step();
  memset(g_pads, 0, sizeof(g_pads));
}

// Cards (0.5.4): once past the banner, A to see the cards and A to take the one under the cursor.
static void pick_card(int i) {
  memset(g_pads, 0, sizeof(g_pads));
  while (g.cards_open && g.cards_age <= CARDS_BANNER_MIN) step();
  press(i, PAD_A);
  press(i, PAD_A);
}

// No monsters and no waves: the test decides the falls.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// A hit that knocks them down, then a frame: the game sees who is down (and if everyone is, the
// restart begins).
static void kill_player(int i) {
  Player& p = g.pl[i];
  p.invuln = 0;
  p.shield = false;
  p.leap_n = 0;
  hurt_player(g, i, 100000.0f, p.pos + v3(1, 0, 0), 0.0f);
  step();
}

// The current zone cleared (what is left is to go on, or the map is over).
static void clear_zone(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
  monsters_clear(g);
  g.boss.alive = false;
  task_test_finish(g);      // (0.6) the task of the zone done, the mini-boss of the map already beaten
  for (int k = 0; k < 10 && g.phase != PH_CLEAR && g.phase != PH_MAP_DONE; ++k) step();
}

// On to the fight of the next zone (the players still standing are taken to its start).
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
  static char buf[32768];
  FILE* f = fopen(path, "rb");
  if (!f) return false;
  const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  fclose(f);
  buf[n] = 0;
  return strstr(buf, what) != NULL;
}

static const char* save_dir(const char* name) {
  static char path[4][160];
  static int k = 0;
  char* p = path[k++ & 3];
  snprintf(p, 160, "%s/%s", g_base, name);
  mkdir(p, 0755);
  return p;
}

// Game screen as the player would see it (640x480, software renderer).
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

static char buf[640];

TEST_CASE("1) da soli: una caduta costa una vita e si rifa' la zona") {
  open_game(save_dir("uno"));
  fresh(0, 1, "0");
  Player& p = g.pl[0];
  EXPECT(p.lives == START_LIVES && !p.out, "si parte con 3 vite");
  const bool in2 = enter_next();
  const int z = g.zone;
  p.pos = g.L.zones[z].start[0] + v3(1.5f, 0, -3.0f);
  p.hp = 10.0f;
  kill_player(0);
  snprintf(buf, sizeof(buf), "caduta nella zona %d: vite %d, schermata \"%s\"", z + 1, p.lives, g.msg);
  EXPECT(in2 && z == 1 && p.lives == 2 && !p.alive && !p.out && g.phase == PH_WIPE && !g.wipe_map && !strcmp(g.msg, "VITA PERSA!"), buf);
  step(WIPE_ZONE_FRAMES - 1);
  const bool waiting = g.phase == PH_WIPE;
  step();
  int pending = 0;
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  snprintf(buf, sizeof(buf), "dopo %d fotogrammi si riparte dalla partenza della zona %d con la vita piena (%s)", WIPE_ZONE_FRAMES, g.zone + 1,
           g_lastmsg);
  EXPECT(waiting && g.phase == PH_FIGHT && g.zone == z && p.alive && p.hp == p.hp_max && dist2d(p.pos, g.L.zones[z].start[0]) < 0.3f &&
             pending > 0 && count_monsters(g) == 0 && !strcmp(g.msg, "SI RIPARTE!"),
         buf);
  EXPECT(g.wipes == 1 && g.map_wipes == 0 && g.restarts == 0 && p.deaths == 1, "zona rifatta: non conta come mappa da capo");

  printf("2) da soli: finite le vite la mappa ricomincia da capo\n");
  quiet();
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  quiet();
  EXPECT(p.lives == 1 && p.alive && g.zone == z, "seconda caduta: ultima vita, stessa zona");
  g.explorer_free = true;
  if (g.L.capsule_dyn >= 0) g.L.dyn[g.L.capsule_dyn].hp = 0.0f;
  kill_player(0);
  snprintf(buf, sizeof(buf), "terza caduta: senza vite, \"%s / %s\"", g.msg, g.msg2);
  EXPECT(p.lives == 0 && p.out && g.phase == PH_WIPE && g.wipe_map && !strcmp(g.msg, "VITE FINITE!"), buf);
  step(WIPE_MAP_FRAMES);
  const bool capsule = g.L.capsule_dyn < 0 || g.L.dyn[g.L.capsule_dyn].hp == CAPSULE_HP;
  snprintf(buf, sizeof(buf), "mappa da capo: zona %d, vite %d, \"%s / %s\"", g.zone + 1, p.lives, g.msg, g.msg2);
  EXPECT(g.zone == 0 && g.phase == PH_FIGHT && p.alive && !p.out && p.lives == START_LIVES && !g.explorer_free && capsule &&
             !strcmp(g.msg, "SI RICOMINCIA!"),
         buf);
  EXPECT(g.map_wipes == 1 && g.restarts == 1 && p.deaths == 3, "conta per la terza stella; le cadute della mappa restano");
  // Finished after the map restarted: no third star.
  quiet();
  const bool done = complete_map();
  snprintf(buf, sizeof(buf), "finita dopo averla ricominciata: stelle %d (senza la terza)", g.stars_got);
  EXPECT(done && (g.stars_got & SAVE_STAR_DONE) && !(g.stars_got & SAVE_STAR_NO_WIPE), buf);
}

TEST_CASE("3) terza stella: da soli si puo' cadere, basta non finire le vite") {
  open_game(save_dir("tre"));
  fresh(0, 1, "0");
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  quiet();
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  quiet();
  const bool done = complete_map();
  snprintf(buf, sizeof(buf), "due cadute (vite %d), mappa finita: stelle %d", g.pl[0].lives, g.stars_got);
  EXPECT(done && g.pl[0].lives == 1 && (g.stars_got & SAVE_STAR_NO_WIPE) && g.map_wipes == 0 && g.wipes == 2, buf);
  if (g_shots) {
    step(330);
    shot("fine_mappa");
  }
}

TEST_CASE("4) VITA EXTRA: una vita in piu' subito") {
  open_game(save_dir("quattro"));
  game_set_cards_enabled(g, true);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, 0, 1, "0");
  const bool open = g.cards_open;
  g.offer[0].card[g.offer[0].sel] = CA_VITA;
  pick_card(0);
  step(CARDS_CLOSE_FRAMES + 2);
  quiet();
  Player& p = g.pl[0];
  EXPECT(open && !g.cards_open && has_card(p, CA_VITA) && p.lives == START_LIVES + 1, "presa all'inizio: 4 vite");
  int zone_restarts = 0;
  for (int k = 0; k < 3; ++k) {
    kill_player(0);
    zone_restarts += g.phase == PH_WIPE && !g.wipe_map;
    step(WIPE_ZONE_FRAMES);
    quiet();
  }
  kill_player(0);
  const bool map_again = g.phase == PH_WIPE && g.wipe_map;
  step(WIPE_MAP_FRAMES);
  snprintf(buf, sizeof(buf), "tre zone rifatte (%d), alla quarta caduta mappa da capo; poi vite %d e carte di nuovo da scegliere",
           zone_restarts, p.lives);
  EXPECT(zone_restarts == 3 && map_again && p.lives == START_LIVES && !has_card(p, CA_VITA) && g.cards_open, buf);
  game_set_cards_enabled(g, false);
}

TEST_CASE("5) in piu' giocatori: si rientra dopo 5 secondi accanto a un compagno") {
  open_game(save_dir("cinque"));
  fresh(0, 2, "01");
  Player& a = g.pl[0];
  Player& b = g.pl[1];
  kill_player(1);
  snprintf(buf, sizeof(buf), "G2 a terra: vite %d, \"%s / %s\"", b.lives, g.msg, g.msg2);
  EXPECT(b.lives == 2 && !b.alive && !b.out && b.respawn == RESPAWN_FRAMES - 1 && g.phase == PH_FIGHT && !strcmp(g.msg, "G2 A TERRA!"), buf);
  step(RESPAWN_FRAMES - 2);
  const bool still = !b.alive;
  step();
  snprintf(buf, sizeof(buf), "rientra dopo %d fotogrammi a %.1f m da G1 con %.0f di vita", RESPAWN_FRAMES, (double)dist2d(a.pos, b.pos),
           (double)b.hp);
  EXPECT(still && b.alive && dist2d(a.pos, b.pos) < 2.0f && b.hp == b.hp_max * RESPAWN_HP && b.lives == 2, buf);

  printf("6) senza vite si resta fuori, ignorati da telecamera, guinzaglio, mostri e carte\n");
  for (int k = 0; k < 2; ++k) {
    quiet();
    kill_player(1);
    if (!b.out) step(RESPAWN_FRAMES);
  }
  snprintf(buf, sizeof(buf), "terza caduta di G2: \"%s / %s\"", g.msg, g.msg2);
  EXPECT(b.out && b.lives == 0 && b.respawn == 0 && !strcmp(g.msg, "G2 SENZA VITE!") && g.phase == PH_FIGHT, buf);
  step(RESPAWN_FRAMES + 60);
  EXPECT(!b.alive && b.out && b.down > OUT_VANISH && a.alive && g.phase == PH_FIGHT, "non rientra piu' (e sparisce)");
  // The distant body does not hold G1 back or move the camera; a monster next to it ignores it.
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  b.pos = v3(a.pos.x < mid.x ? a.pos.x - SPAN_X - 4.0f : a.pos.x + SPAN_X + 4.0f, 0.0f, a.pos.z);
  const Vec3 a0 = a.pos;
  g_pads[0].lx = a.pos.x < mid.x ? 1.0f : -1.0f;
  step(60);
  memset(g_pads, 0, sizeof(g_pads));
  const float moved = dist2d(a.pos, a0);
  step(120);
  const float cam_off = fabsf(v.cam_target.x - a.pos.x);
  quiet();
  Vec3 near_b = g.L.zones[g.zone].start[1];
  b.pos = near_b;
  const int k = monster_spawn(g, MO_SCORPIONE, false, &near_b) ? 0 : -1;
  int mk = -1;
  for (int j = 0; j < MAX_MONSTERS; ++j)
    if (g.mo[j].alive) mk = j;
  bool targeted_b = false;
  for (int f = 0; f < 90 && mk >= 0; ++f) {
    step();
    a.invuln = 100;
    targeted_b |= g.mo[mk].alive && g.mo[mk].target == 1;
  }
  quiet();
  snprintf(buf, sizeof(buf), "G1 si allontana dal corpo di G2 (%.1f m), telecamera su G1 (%.1f m), il mostro non lo cerca", (double)moved,
           (double)cam_off);
  EXPECT(k == 0 && moved > 3.0f && cam_off < 8.0f && !targeted_b, buf);
  game_set_cards_enabled(g, true);
  cards_offer(g);
  EXPECT(g.cards_open && g.offer[0].on && !g.offer[1].on, "carte: solo per chi ha ancora vite");
  g.cards_open = false;
  game_set_cards_enabled(g, false);
  EXPECT(count_in_play(g) == 1 && count_active(g) == 2, "conta come giocatore attivo (statistiche) ma non in gioco");

  printf("7) senza vite e l'ultimo in piedi cade: la mappa ricomincia da capo\n");
  a.hp = 1.0f;
  kill_player(0);
  snprintf(buf, sizeof(buf), "\"%s / %s\"", g.msg, g.msg2);
  EXPECT(g.phase == PH_WIPE && g.wipe_map && !strcmp(g.msg, "TUTTI A TERRA!"), buf);
  step(WIPE_MAP_FRAMES);
  EXPECT(g.zone == 0 && a.alive && b.alive && !b.out && a.lives == START_LIVES && b.lives == START_LIVES && g.map_wipes == 1,
         "tutti di nuovo in gioco con 3 vite");
}

TEST_CASE("8) in piu' giocatori, a terra tutti insieme anche con vite: mappa da capo") {
  open_game(save_dir("otto"));
  fresh(0, 3, "012");
  enter_next();
  kill_player(0);
  kill_player(2);
  const bool on = g.phase == PH_FIGHT;
  kill_player(1);
  snprintf(buf, sizeof(buf), "vite %d %d %d, \"%s / %s\"", g.pl[0].lives, g.pl[1].lives, g.pl[2].lives, g.msg, g.msg2);
  EXPECT(on && g.phase == PH_WIPE && g.wipe_map && g.pl[1].lives == 2 && !strcmp(g.msg, "TUTTI A TERRA!"), buf);
  step(WIPE_MAP_FRAMES);
  EXPECT(g.zone == 0 && count_alive(g) == 3 && g.map_wipes == 1 && g.pl[0].deaths == 1, "mappa da capo dalla zona 1, tutti in piedi");
}

TEST_CASE("9) chi esce e rientra nella stessa mappa ha le vite che aveva") {
  open_game(save_dir("nove"));
  fresh(0, 2, "01");
  Player& b = g.pl[1];
  kill_player(1);
  step(RESPAWN_FRAMES);
  quiet();
  player_leave(g, 1);
  player_join(g, 1, 1, true);
  EXPECT(b.active && b.alive && b.lives == 2, "uscito con 2 vite, rientra con 2");
  kill_player(1);
  step(RESPAWN_FRAMES);
  quiet();
  kill_player(1);
  player_leave(g, 1);
  player_join(g, 1, 1, true);
  EXPECT(b.active && !b.alive && b.out && b.lives == 0 && g.phase == PH_FIGHT, "senza vite: rientra ancora fuori");
  player_join(g, 2, 2, true);
  EXPECT(g.pl[2].lives == START_LIVES && g.pl[2].alive, "un giocatore nuovo entra con 3 vite");
  player_leave(g, 2);
  // G2 leaves: G1 is left alone and when they fall the rules for playing alone apply.
  player_leave(g, 1);
  kill_player(0);
  step();
  snprintf(buf, sizeof(buf), "rimasto da solo: zona rifatta (vite %d)", g.pl[0].lives);
  EXPECT(g.phase == PH_WIPE && !g.wipe_map && g.pl[0].lives == 2, buf);
  step(WIPE_ZONE_FRAMES);
  quiet();
  EXPECT(g.pl[0].alive && g.pl[0].lives == 2, "e si riparte con le vite che aveva");
  // G1 down and waiting to come back, G3 (the only one standing) leaves: G1 is left alone and the
  // zone is replayed without losing another life.
  player_join(g, 2, 2, true);
  kill_player(0);
  const bool waits = g.phase == PH_FIGHT && !g.pl[0].alive && g.pl[0].respawn > 0 && g.pl[0].lives == 1;
  player_leave(g, 2);
  step();
  snprintf(buf, sizeof(buf), "G1 a terra (1 vita) e G3 esce: zona rifatta, vite %d", g.pl[0].lives);
  EXPECT(waits && g.phase == PH_WIPE && !g.wipe_map && g.pl[0].lives == 1, buf);
  step(WIPE_ZONE_FRAMES);
  quiet();
  // Map restarted (G1 out of lives): whoever comes back afterwards has 3 lives again.
  kill_player(0);
  step(WIPE_MAP_FRAMES + 1);
  player_join(g, 1, 1, true);
  EXPECT(g.pl[0].lives == START_LIVES && b.lives == START_LIVES && b.alive && !b.out, "dopo la mappa da capo si rientra con 3 vite");
}

TEST_CASE("9b) chi esce e rientra: VITA EXTRA non si riprende, le statistiche restano") {
  open_game(save_dir("noveb"));
  fresh(0, 2, "01");
  Player& b = g.pl[1];
  b.cards |= 1u << CA_VITA;          // taken at the start of the map
  b.lives = START_LIVES + 1;
  b.kills = 7;
  b.deaths = 1;
  b.dmg_done = 250.0f;
  player_leave(g, 1);
  player_join(g, 1, 1, true);
  EXPECT(b.lives == START_LIVES + 1 && has_card(b, CA_VITA), "rientra con 4 vite e VITA EXTRA gia' presa (non torna tra le carte)");
  EXPECT(b.kills == 7 && b.deaths == 1 && b.dmg_done == 250.0f, "e con le sue statistiche della mappa");
  // Map restarted while they are out: they come back with 3 lives, VITA EXTRA possible again, the
  // statistics of the visit kept.
  player_leave(g, 1);
  g.pl[0].lives = 1;
  kill_player(0);
  step(WIPE_MAP_FRAMES + 1);
  player_join(g, 1, 1, true);
  EXPECT(b.lives == START_LIVES && !has_card(b, CA_VITA) && b.kills == 7, "dopo la mappa da capo: 3 vite, VITA EXTRA di nuovo possibile");
}

TEST_CASE("9c) boss battuto mentre cade l'ultimo giocatore: la mappa e' vinta") {
  open_game(save_dir("novec"));
  const int bm = boss_map();
  fresh(bm, 1, "3");
  g.spawn_wait = 0;
  g.boss.hp = 30.0f;
  // Zolfo's lava bubble reaches the boss in the same frame in which Zolfo falls (shots move after
  // the boss's turn: the boss with no health left falls on the next frame).
  Shot* s = shot_new(g, SK_LAVA, 0, g.boss.pos + v3(0, 1.0f, 0), v3(0, -1.0f, 0));
  EXPECT(s != NULL, "bolla di lava sul boss");
  if (s) {
    s->dmg = 500.0f;
    s->r = 0.22f;
    s->special = true;
    s->dest = g.boss.pos;
  }
  Player& p = g.pl[0];
  p.invuln = 0;
  p.shield = false;
  hurt_player(g, 0, 1e6f, p.pos + v3(1, 0, 0), 0.0f);
  step(3);
  const bool waits = g.phase == PH_FIGHT && boss_waits(g) && !g.boss.alive;
  step(BOSS_DONE_WAIT);
  snprintf(buf, sizeof(buf), "il gladiatore cade, il suo messaggio (%d), poi mappa finita, niente ripartenza (fase %d, boss %d)", waits, g.phase, (int)g.boss.alive);
  EXPECT(waits && !g.boss.alive && g.phase == PH_MAP_DONE && g.map_wipes == 0, buf);
  // All down (two players): a hit that lands during the countdown does not beat the boss, which
  // would then be back on its feet with the map restarted.
  fresh(bm, 2, "01");
  g.boss.hp = 5.0f;
  kill_player(0);
  kill_player(1);
  damage_boss(g, 100.0f, 0, false);
  step();
  EXPECT(g.phase == PH_WIPE && g.boss.alive && g.boss.hp > 0.0f, "tutti a terra: un colpo arrivato dopo non batte il boss");
}

TEST_CASE("10) giri: dopo il boss con almeno 10 stelle si apre il giro dopo") {
  const char* dir = save_dir("dieci");
  open_game(dir);
  const int bm = boss_map();
  EXPECT(bm >= 0 && world_maps(WORLD_TERRA) == 4 && world_giro(WORLD_TERRA) == 1, "la Terra ha 4 mappe, giro 1");
  save_set_stars(maps_id(0), 7);
  save_set_stars(maps_id(1), 7);
  save_set_stars(maps_id(2), 3);
  save_data()->maps_open[WORLD_TERRA] = 4;
  fresh(bm, 2, "23");
  const bool done = complete_map();
  snprintf(buf, sizeof(buf), "8 stelle + 2 del boss: giro %d, stelle della Terra %d, giro aperto %d", world_giro(WORLD_TERRA),
           world_stars(WORLD_TERRA), (int)g.giro_up);
  EXPECT(done && g.giro_done && g.giro_up && g.giro_was == 1 && g.giro_stars == 10 && world_giro(WORLD_TERRA) == 2 &&
             world_stars(WORLD_TERRA) == 0,
         buf);
  char path[256], key[64];
  snprintf(path, sizeof(path), "%s/partita1.sav", dir);
  snprintf(key, sizeof(key), "\nstelle.%s=0\n", maps_id(0));
  EXPECT(file_has(path, "\ngiro.terra=2\n") && file_has(path, key) && file_has(path, "\nmappe.luna=1\n"),
         "salvato: giro.terra=2, stelle da zero, la Luna aperta");
  EXPECT(g.stars_got == (SAVE_STAR_DONE | SAVE_STAR_NO_WIPE), "le stelle di questa volta restano da mostrare");
  step(210);
  EXPECT(g.screen == SC_STATS, "schermata di fine mappa");
  step(120);
  shot("fine_arena_giro_aperto");
  press(0, PAD_A);
  // (0.7) The Moon has its maps: the journey goes on there (until 0.6 back to the Earth's first map).
  EXPECT(g.screen == SC_CHARS && g.map_sel == world_first_map(WORLD_LUNA), "A: si va avanti, alla prima mappa della Luna");
  // Difficulty: the next map starts at round 2.
  fresh(0, 1, "0");
  Vec3 at = g.L.zones[0].start[0] + v3(0, 0, -5.0f);
  monster_spawn(g, MO_SCORPIONE, false, &at);
  int mk = -1;
  for (int j = 0; j < MAX_MONSTERS; ++j)
    if (g.mo[j].alive) mk = j;
  snprintf(buf, sizeof(buf), "giro 2: mostri con %.2f volte la vita (sciacallo %.0f)", (double)diff_hp(g), mk >= 0 ? (double)g.mo[mk].hp_max : 0.0);
  EXPECT(g.loop == 1 && mk >= 0 && g.mo[mk].hp_max == MONS[MO_SCORPIONE].hp * 1.6f && diff_dmg(g) == 1.25f, buf);
  if (g_shots) {
    fresh(bm, 4, "0123");
    kill_player(1);
    for (int k = 0; k < 3; ++k) {
      kill_player(2);
      if (!g.pl[2].out) step(RESPAWN_FRAMES);
      quiet();
    }
    kill_player(1);
    step(90);
    printf("  arena: telecamera a %.1f m\n", (double)v.cam_dist);
    shot("arena_4_giocatori");
  }
}

TEST_CASE("11) giri: con meno di 10 stelle no (e l'esploratore salvato alla fine puo' fare la decima)") {
  const char* dir = save_dir("undici");
  open_game(dir);
  const int bm = boss_map();
  save_set_stars(maps_id(0), 7);
  save_set_stars(maps_id(1), 3);
  save_set_stars(maps_id(2), 1);
  fresh(bm, 1, "1");
  const bool done = complete_map();
  snprintf(buf, sizeof(buf), "6 stelle + 2 del boss: giro %d, stelle %d", world_giro(WORLD_TERRA), world_stars(WORLD_TERRA));
  EXPECT(done && g.giro_done && !g.giro_up && g.giro_stars == 8 && world_giro(WORLD_TERRA) == 1 && world_stars(WORLD_TERRA) == 8, buf);
  step(330);
  shot("fine_arena_mancano_stelle");
  save_set_stars(maps_id(1), 7);
  fresh(bm, 1, "1");
  complete_map();
  const bool nine = !g.giro_up && g.giro_stars == 9;
  if (g.L.capsule_dyn >= 0) {
    const DynCell& dc = g.L.dyn[g.L.capsule_dyn];
    explorer_rescue(g, cell_center(&g.L, dc.cx, dc.cz));
  }
  snprintf(buf, sizeof(buf), "9 stelle, poi l'esploratore durante la festa: giro %d", world_giro(WORLD_TERRA));
  EXPECT(g.L.capsule_dyn < 0 || (nine && g.giro_up && world_giro(WORLD_TERRA) == 2 && (g.stars_got & SAVE_STAR_EXPLORER) &&
                                  world_stars(WORLD_TERRA) == 0),
         buf);
}

TEST_CASE("12) mappe aperte per pianeta; il salvataggio della 0.4 ricomincia dalla prima mappa") {
  const char* dir = save_dir("dodici");
  char path[256], old[256];
  snprintf(path, sizeof(path), "%s/partita1.sav", dir);
  snprintf(old, sizeof(old), "%s/pupazzi.sav", dir);       // the 0.4 file: it becomes game 1
  FILE* f = fopen(old, "wb");
  if (f) {
    fputs("versione=1\nmappe_sbloccate=4\nstoria_vista=1\nstelle.prateria1=7\nstelle.prateria2=7\nstelle.prateria3=7\n"
          "stelle.prateria_boss=7\n", f);
    fclose(f);
  }
  open_game(dir);
  game_init(g);
  bool ok = map_unlocked(0) && world_giro(WORLD_TERRA) == 1;
  for (int i = 1; i < maps_count(); ++i) ok &= !map_unlocked(i);
  EXPECT(ok, "solo la prima mappa della Terra aperta, giro 1");
  if (strcmp(maps_id(0), "prateria1")) EXPECT(world_stars(WORLD_TERRA) == 0, "le stelle della prateria non contano per la Terra");
  else printf("  (le mappe sono ancora quelle della 0.4: le loro stelle contano)\n");
  fresh(0, 1, "0");
  complete_map();
  EXPECT(map_unlocked(1) && !map_unlocked(2) && save_data()->maps_open[WORLD_TERRA] == 2 && file_has(path, "\nmappe.terra=2\n") &&
             file_has(path, "\nmappe_sbloccate=4\n"),
         "finita la prima si apre la seconda (mappe.terra=2; mappe_sbloccate resta com'era)");
  EXPECT(!map_unlocked(-1) && !map_unlocked(maps_count()), "fuori dai limiti: chiusa");
  // Round 3 from the save: the game is played at round 3.
  save_data()->giro[WORLD_TERRA] = 3;
  fresh(0, 1, "0");
  EXPECT(g.loop == 2 && diff_hp(g) == 1.0f + 0.6f * 2.0f, "giro 3 nel salvataggio: mostri del giro 3");
  if (g_shots) {
    save_set_stars(maps_id(0), 7);
    save_set_stars(maps_id(1), 5);
    g.map_sel = 1;
    go_screen(g, SC_MAPS);
    step(30);
    shot("menu_mappe");
  }
}

TEST_CASE("13) l'impronta della partita comprende vite e giocatori fuori") {
  fresh(0, 2, "01");
  const uint64_t h0 = game_state_hash(g);
  g.pl[1].lives--;
  const uint64_t h1 = game_state_hash(g);
  g.pl[1].lives++;
  g.pl[1].out = true;
  const uint64_t h2 = game_state_hash(g);
  g.pl[1].out = false;
  const int loop = g.loop;
  g.loop = loop + 1;
  const uint64_t h3 = game_state_hash(g);
  g.loop = loop;
  const uint64_t h4 = game_state_hash(g);
  snprintf(buf, sizeof(buf), "vite, senza vite e giro cambiano l'impronta (%d %d %d %d)", h1 != h0, h2 != h0, h3 != h0, h4 == h0);
  EXPECT(h1 != h0 && h2 != h0 && h3 != h0 && h4 == h0, buf);
}

TEST_CASE("14) partita con due giocatori automatici: si ripete uguale") {
  uint64_t h[2] = { 0, 0 };
  int deaths[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "q2" : "q1"));
    game_set_cards_enabled(g, true);
    game_init(g);
    game_quick_start(g, 0, 2, "03");
    for (int f = 0; f < 3000; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      if (f == 1500) {
        // A fall halfway through: coming back and lives inside the repeated game.
        g.pl[1].invuln = 0;
        g.pl[1].shield = false;
        if (g.pl[1].alive && g.pl[1].leap_n == 0) hurt_player(g, 1, 100000.0f, g.pl[1].pos, 0.0f);
      }
    }
    h[run] = game_state_hash(g);
    deaths[run] = g.deaths;
  }
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "3000 fotogrammi, cadute %d: stessa impronta %016llx", deaths[0], (unsigned long long)h[0]);
  EXPECT(h[0] == h[1] && deaths[0] == deaths[1] && deaths[0] >= 1, buf);
}

TEST_CASE("14b) bonus delle casse (0.5.4): VELOCITA', FURIA, INVINCIBILE, CARICA") {
  open_game(save_dir("bonus"));
  // Every 'x' crate inside the zones has a power-up; the crates with the talisman and the
  // capsule do not.
  for (int m = 0; m < maps_count(); ++m) {
    fresh(m, 1, "0");
    int crates = 0, powers = 0, wrong = 0;
    for (int d = 0; d < g.L.ndyn; ++d) {
      const DynCell& dc = g.L.dyn[d];
      if (dc.type != C_BREAK || dc.capsule || g.L.zone[dc.cz][dc.cx] < 0) continue;
      int tal = 0, pw = 0;
      for (int it = 0; it < g.L.nitems; ++it)
        if (g.L.items[it].crate == d) (g.L.items[it].kind == IT_POWER ? pw : tal)++;
      if (tal) continue;
      crates++;
      powers += pw;
      wrong += pw != 1;
    }
    snprintf(buf, sizeof(buf), "%s: %d casse vuote, %d bonus dentro", maps_id(m), crates, powers);
    EXPECT(crates > 0 && powers == crates && wrong == 0, buf);
  }
  // Breaking the crates: the power-up pops out, random among the four (with the right proportions).
  fresh(0, 1, "0");
  int seen[NPOWERS] = { 0, 0, 0, 0 }, total = 0;
  for (int round = 0; round < 60; ++round) {
    items_reset(g, -1);
    level_reset_dynamic(&g.L, -1);
    for (int it = 0; it < g.L.nitems; ++it) {
      const MapItem& mi = g.L.items[it];
      if (mi.kind != IT_POWER) continue;
      crate_damage(g, mi.crate, 1000.0f, v3(0, 0, 0));
      if (g.item_on[it] && g.item_pw[it] < NPOWERS) {
        seen[g.item_pw[it]]++;
        total++;
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d casse rotte: VELOCITA' %d, FURIA %d, INVINCIBILE %d, CARICA %d", total, seen[0], seen[1], seen[2], seen[3]);
  EXPECT(total >= 400 && seen[0] > total / 5 && seen[1] > total / 6 && seen[2] > total / 8 && seen[3] > total / 6 && seen[0] < total / 2, buf);

  // The power-up is taken by walking over it (after its jump out of the crate).
  auto first_power = [&](int pw) {
    fresh(0, 2, "01");
    for (int it = 0; it < g.L.nitems; ++it) {
      const MapItem& mi = g.L.items[it];
      if (mi.kind != IT_POWER || mi.zone != 0) continue;
      crate_damage(g, mi.crate, 1000.0f, v3(0, 0, 0));
      g.item_pw[it] = (uint8_t)pw;
      return it;
    }
    return -1;
  };
  for (int pw = 0; pw < NPOWERS; ++pw) {
    const int it = first_power(pw);
    const MapItem& mi = g.L.items[it];
    g.pl[0].pos = cell_center(&g.L, mi.cx, mi.cz);
    step(1);
    const bool early = g.item_on[it];
    step(25);
    const Player& p = g.pl[0];
    const bool got = !g.item_on[it] && (pw == PW_CHARGE ? p.charge >= pl_special_cost(p) : p.pw_t[pw] > PW_FRAMES[pw] - 30);
    snprintf(buf, sizeof(buf), "%s: non subito (salta fuori), poi preso da chi ci passa", PW_NAME[pw]);
    EXPECT(early && got, buf);
  }
  // CARICA, when the special is already ready, stays for the others.
  {
    const int it = first_power(PW_CHARGE);
    const MapItem& mi = g.L.items[it];
    g.pl[0].charge = pl_special_cost(g.pl[0]);
    g.pl[0].pos = cell_center(&g.L, mi.cx, mi.cz);
    step(30);
    const bool stays = g.item_on[it];
    g.pl[1].pos = g.pl[0].pos;
    step(2);
    EXPECT(stays && !g.item_on[it] && g.pl[1].charge >= pl_special_cost(g.pl[1]), "CARICA: chi ha gia' lo speciale pronto la lascia, la prende un compagno");
  }
  // VELOCITA': you run 40% faster.
  {
    float dist[2];
    for (int k = 0; k < 2; ++k) {
      fresh(0, 1, "0");
      g.pl[0].pw_t[PW_SPEED] = k ? PW_FRAMES[PW_SPEED] : 0;
      const Vec3 a = g.pl[0].pos;
      g_pads[0].ly = -1.0f;
      step(40);
      g_pads[0].ly = 0.0f;
      dist[k] = dist2d(a, g.pl[0].pos);
    }
    snprintf(buf, sizeof(buf), "VELOCITA': in 40 fotogrammi %.2f m invece di %.2f (x%.2f)", (double)dist[1], (double)dist[0], (double)(dist[1] / dist[0]));
    EXPECT(dist[1] > dist[0] * 1.3f && dist[1] < dist[0] * 1.5f, buf);
  }
  // FURIA: double damage; INVINCIBILE: no damage, while it lasts.
  {
    fresh(0, 1, "0");
    monster_spawn(g, MO_SCORPIONE, false, 0);
    int k = -1;
    for (int m = 0; m < MAX_MONSTERS; ++m)
      if (g.mo[m].alive) k = m;
    const float hp0 = g.mo[k].hp;
    damage_monster(g, k, 10.0f, 0, v3(1, 0, 0), 0.0f, true);
    const float d1 = hp0 - g.mo[k].hp;
    g.pl[0].pw_t[PW_FURY] = PW_FRAMES[PW_FURY];
    damage_monster(g, k, 10.0f, 0, v3(1, 0, 0), 0.0f, true);
    const float d2 = hp0 - d1 - g.mo[k].hp;
    snprintf(buf, sizeof(buf), "FURIA: un colpo da 10 toglie %.0f (senza: %.0f)", (double)d2, (double)d1);
    EXPECT(d1 == 10.0f && d2 == 20.0f, buf);
    Player& p = g.pl[0];
    p.invuln = 0;
    p.pw_t[PW_INVINCIBLE] = 5;
    const float h0 = p.hp;
    hurt_player(g, 0, 30.0f, p.pos + v3(1, 0, 0), 5.0f);
    const bool none = p.hp == h0;
    step(6);
    hurt_player(g, 0, 30.0f, p.pos + v3(1, 0, 0), 0.0f);
    EXPECT(none && p.pw_t[PW_INVINCIBLE] == 0 && p.hp == h0 - 30.0f, "INVINCIBILE: niente danni finche' dura, poi di nuovo");
  }
  // Power-up time stops in pause; falling ends the power-ups; they count in the hash.
  {
    fresh(0, 2, "01");
    g.pl[0].pw_t[PW_FURY] = 100;
    g.paused = true;
    step(30);
    const int still = g.pl[0].pw_t[PW_FURY];
    g.paused = false;
    step(30);
    const int after = g.pl[0].pw_t[PW_FURY];
    const uint64_t h0 = game_state_hash(g);
    g.pl[0].pw_t[PW_SPEED] = 7;
    const uint64_t h1 = game_state_hash(g);
    kill_player(0);
    snprintf(buf, sizeof(buf), "in pausa resta %d, poi %d; a terra niente bonus; impronta diversa", still, after);
    EXPECT(still == 100 && after == 70 && h1 != h0 && g.pl[0].pw_t[PW_FURY] == 0 && g.pl[0].pw_t[PW_SPEED] == 0, buf);
  }
  // Zone replayed (alone): the crates come back whole, with the power-up inside again.
  {
    fresh(0, 1, "0");
    int it = -1;
    for (int k = 0; k < g.L.nitems; ++k)
      if (g.L.items[k].kind == IT_POWER && g.L.items[k].zone == 0) { it = k; break; }
    const int d = g.L.items[it].crate;
    crate_damage(g, d, 1000.0f, v3(0, 0, 0));
    const bool out = g.item_on[it] && g.L.dyn[d].hp <= 0.0f;
    kill_player(0);
    for (int k = 0; k < WIPE_ZONE_FRAMES + 10 && g.phase == PH_WIPE; ++k) step();
    EXPECT(out && !g.item_on[it] && g.L.dyn[d].hp > 0.0f, "zona rifatta: la cassa torna intera con il bonus dentro");
  }
}

TEST_CASE("14c) cancelli a battente (0.5.4): si aprono verso chi aspetta e lo spingono, si chiudono sbattendo") {
  open_game(save_dir("cancelli"));
  const float rr = PL_R + GATE_LEAF_HALF;
  uint32_t rs = 12345u;
  auto rnd = [&rs]() { rs = rs * 1664525u + 1013904223u; return (float)(rs >> 8) * (1.0f / 16777216.0f); };
  for (int m = 0; m < maps_count(); ++m) {
    fresh(m, 4, "0123");
    if (g.L.ngates == 0) continue;
    const char* name = maps_name(m);
    // Towards the zone that opens the gate, and fully: in the built-in maps there is room in front.
    bool dir_ok = true;
    for (int gi = 0; gi < g.L.ngates; ++gi) {
      const Gate& gt = g.L.gates[gi];
      const Vec3 c = (cell_center(&g.L, gt.x0, gt.z0) + cell_center(&g.L, gt.x1, gt.z1)) * 0.5f;
      dir_ok = dir_ok && level_zone_at(&g.L, c.x + gt.mx, c.z + gt.mz) == gt.from_zone && gt.stop[0] == 1.0f &&
               gt.stop[1] == 1.0f && gt.open == 0.0f;
    }
    const int gi = g.L.zones[0].exit_gate;
    const Gate& gt = g.L.gates[gi];
    const Vec3 mid = (cell_center(&g.L, gt.x0, gt.z0) + cell_center(&g.L, gt.x1, gt.z1)) * 0.5f;
    const Vec3 mm = v3(gt.mx, 0.0f, gt.mz), eu = gt.horiz ? v3(1, 0, 0) : v3(0, 0, 1);
    // It opens with 4 players in front, in many trials: standing still, going towards the gate,
    // moving away.
    int open_min = 1000, open_max = 0, bad_cells = 0, bad_body = 0, pushed = 0, tries = 0;
    float worst = 1e9f;
    for (int trial = 0; trial < 24; ++trial) {
      fresh(m, 4, "0123");
      for (int i = 0; i < 4; ++i) {
        Player& p = g.pl[i];
        p.pos = mid + mm * (0.85f + 2.0f * rnd()) + eu * (-3.0f + 6.0f * rnd());
        level_push_out(&g.L, &p.pos.x, &p.pos.z, 0.0f, PL_R, PL_STEP, BODY_WALK);
      }
      Vec3 start[4];
      for (int i = 0; i < 4; ++i) start[i] = g.pl[i].pos;
      clear_zone();
      int open_f = -1;
      for (int f = 0; f < 80; ++f) {
        for (int i = 0; i < 4; ++i) {
          const float k = trial % 3 == 1 ? -0.8f : (trial % 3 == 2 ? 0.5f : 0.0f);
          g_pads[i].lx = mm.x * k + ((i & 1) ? 0.25f : -0.25f) * (trial % 3 == 1 ? 1.0f : 0.0f);
          g_pads[i].ly = mm.z * k;
        }
        const bool moving = gt.open < 1.0f;
        step();
        if (open_f < 0 && gt.open >= 1.0f) open_f = f + 1;
        if ((level_walk_top(&g.L, gt.x0, gt.z0) < 1.0f) != (gt.open >= 0.95f)) bad_cells++;
        for (int i = 0; i < 4; ++i) {
          const Player& p = g.pl[i];
          if (!level_body_ok(&g.L, p.pos.x, p.pos.z, p.pos.y, PL_R, PL_STEP, BODY_WALK)) bad_body++;
          if (!moving) continue;
          for (int side = 0; side < 2; ++side) {
            Vec3 h, d;
            float len;
            level_gate_leaf(&g.L, gi, side, gate_theta(gt, side), &h, &d, &len);
            const float t = clampf((p.pos.x - h.x) * d.x + (p.pos.z - h.z) * d.z, 0.0f, len);
            const float dx = h.x + d.x * t - p.pos.x, dz = h.z + d.z * t - p.pos.z;
            worst = fminf(worst, sqrtf(dx * dx + dz * dz));
          }
        }
      }
      memset(g_pads, 0, sizeof(g_pads));
      if (trial % 3 == 0)
        for (int i = 0; i < 4; ++i) pushed += dist2d(start[i], g.pl[i].pos) > 0.05f;
      open_min = open_f < open_min ? open_f : open_min;
      open_max = open_f > open_max ? open_f : open_max;
      tries++;
    }
    snprintf(buf, sizeof(buf), "%s: si aprono verso la zona che li apre in %d-%d fotogrammi, il passaggio solo alla fine (%d errori)",
             name, open_min, open_max, bad_cells);
    EXPECT(dir_ok && open_min >= 45 && open_max <= 52 && bad_cells == 0, buf);
    snprintf(buf, sizeof(buf), "%s: in %d prove chi e' davanti viene spinto via (%d spinti), mai dentro un battente che gira (al minimo %.2f m dal centro, ne servono %.2f) ne' in un ostacolo (%d)",
             name, tries, pushed, (double)worst, (double)rr, bad_body);
    EXPECT(worst >= rr - 0.005f && bad_body == 0 && pushed >= 8, buf);
    // Everyone in the next zone: it closes behind them, slamming only once.
    for (int i = 0; i < 4; ++i) g.pl[i].pos = g.L.zones[1].start[i];
    int f = 0, close_f = -1, hit_f = -1, still_f = -1, puffs = 0, slams = 0;
    float top = 0.0f, shake = 0.0f;
    for (; f < 600 && still_f < 0; ++f) {
      const float sh0 = g.shake;
      step();
      quiet();
      if (close_f < 0 && gt.vel < 0.0f) close_f = f;
      if (g.shake > sh0 + 1e-6f) slams++;
      if (hit_f < 0 && close_f >= 0 && gt.open == 0.0f && gt.vel > 0.0f) {
        hit_f = f;
        shake = g.shake;
        for (int k = 0; k < MAX_PARTICLES; ++k)
          if (g.pa[k].alive && g.pa[k].kind == PK_PUFF && dist2d(g.pa[k].pos, mid) < 3.5f) puffs++;
      }
      if (hit_f >= 0) top = fmaxf(top, gt.open);
      if (hit_f >= 0 && gt.open == 0.0f && gt.vel == 0.0f) still_f = f;
    }
    snprintf(buf, sizeof(buf), "%s: si chiude in %d fotogrammi, sbatte (polvere %d, scossone %.2f, %d colpo), rimbalza di %.1f gradi e si ferma dopo %d",
             name, hit_f - close_f, puffs, (double)shake, slams, (double)(top * 90.0f), still_f - hit_f);
    EXPECT(close_f >= 0 && hit_f - close_f >= 38 && hit_f - close_f <= 44 && puffs >= 10 && shake > 0.05f && slams == 1 && top > 0.03f &&
               top < 0.1f && still_f - hit_f <= 30 && level_walk_top(&g.L, gt.x0, gt.z0) > 10.0f && g.zone == 1,
           buf);
    const uint64_t h0 = game_state_hash(g);
    g.L.gates[gi].vel = 0.001f;
    const uint64_t h1 = game_state_hash(g);
    g.L.gates[gi].vel = 0.0f;
    EXPECT(h0 != h1 && game_state_hash(g) == h0, "l'impronta della partita comprende i cancelli");
    // 0.5.4 review: once everyone is in, whoever turns right back is not shut out (the leaves
    // start slowly: the passage closes as soon as they start to swing), even with VELOCITA'.
    int out = 0, tries2 = 0;
    for (int delay = 0; delay <= 6; ++delay)
      for (int sp = 0; sp < 2; ++sp) {
        fresh(m, 1, "0");
        clear_zone();
        for (int k = 0; k < 120 && g.L.gates[gi].open < 1.0f; ++k) step();
        quiet();
        Player& p = g.pl[0];
        p.pos = mid + mm * 2.0f;
        if (sp) p.pw_t[PW_SPEED] = PW_FRAMES[PW_SPEED];
        g_pads[0].lx = -mm.x;
        g_pads[0].ly = -mm.z;
        for (int k = 0; k < 200 && g.zone == 0; ++k) step();
        step(delay);
        g_pads[0].lx = mm.x;
        g_pads[0].ly = mm.z;
        for (int k = 0; k < 60; ++k) {
          step();
          quiet();
        }
        memset(g_pads, 0, sizeof(g_pads));
        step(30);
        out += level_zone_at(&g.L, p.pos.x, p.pos.z) != g.zone || g.zone != 1;
        tries2++;
      }
    snprintf(buf, sizeof(buf), "%s: chi torna indietro appena entrato non resta chiuso fuori (%d casi su %d)", name, out, tries2);
    EXPECT(out == 0, buf);
  }
  // Whoever ends up in an earlier zone with the gate closed goes back to their start in the
  // current zone.
  fresh(0, 2, "01");
  const bool in2 = enter_next();
  g.pl[1].pos = g.L.zones[0].start[1];
  step(2);
  snprintf(buf, sizeof(buf), "a cancello chiuso, chi e' nella zona di prima torna nella zona in corso (zona %d, %s)",
           level_zone_at(&g.L, g.pl[1].pos.x, g.pl[1].pos.z) + 1, g_lastmsg);
  EXPECT(in2 && g.zone == 1 && level_zone_at(&g.L, g.pl[1].pos.x, g.pl[1].pos.z) == 1 && dist2d(g.pl[1].pos, g.L.zones[1].start[1]) < 1.0f, buf);
}

TEST_CASE("14d) (0.5.6) rete: la stessa partita offerta da due console, si entra in quella scelta") {
  // A game saved on two consoles (one joined it saving it too) can be hosted by both at the same
  // time: the list shows it twice, with the same identity. The joining console must enter the one
  // chosen (identity and LAN game), even if the list changes order while the question is open.
  open_game(save_dir("rete_doppia"));
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  NetView nv;
  memset(&nv, 0, sizeof(nv));
  nv.mode = NV_SEARCH;
  nv.save = -1;
  nv.ngames = 2;
  const uint64_t id = 0x0123456789ABCDEFull;
  const char* names[2] = { "PRIMA", "SECONDA" };
  for (int k = 0; k < 2; ++k) {
    NetGame& gm = nv.games[k];
    snprintf(gm.name, sizeof(gm.name), "%s", names[k]);
    snprintf(gm.version, sizeof(gm.version), "%s", PUPAZZI_VERSION);
    gm.state = NG_OPEN;
    gm.players = 1;
    gm.id = id;
    gm.session = 0x2222u + 0x1111u * (uint32_t)k;
  }
  game_net_view(g, &nv);
  go_screen(g, SC_LOBBY);
  step(30);
  int arg = 0;
  game_net_request(g, &arg);
  g.lobby_sel = 1;
  press(0, PAD_A);
  const int slot = g.join_slot;
  snprintf(buf, sizeof(buf), "A sulla seconda: la domanda, con la partita della seconda console (posto %d)", slot + 1);
  EXPECT(g.lobby_pop && g.join_id == id && g.join_session == 0x3333u && slot >= 0, buf);
  press(0, PAD_A);
  int req = game_net_request(g, &arg);
  snprintf(buf, sizeof(buf), "A (si'): si entra nella partita della seconda console, non nella prima (richiesta %d, %d)", req, arg);
  EXPECT(req == NR_JOIN && arg == 1 + 256 * (slot + 1), buf);
  // Again on it; while the question is open the first console stops offering it and comes back:
  // now the chosen game is the first in the list.
  press(0, PAD_A);
  const NetGame first = nv.games[0];
  nv.games[0] = nv.games[1];
  nv.games[1] = first;
  game_net_view(g, &nv);
  press(0, PAD_A);
  req = game_net_request(g, &arg);
  snprintf(buf, sizeof(buf), "con la lista in un altro ordine, ancora in quella della seconda console (richiesta %d, %d)", req, arg);
  EXPECT(req == NR_JOIN && arg == 0 + 256 * (slot + 1), buf);
  // Again on it, then it goes away while the question is open: nobody is joined.
  g.lobby_sel = 0;
  press(0, PAD_A);
  const bool asked = g.lobby_pop && g.join_session == 0x3333u;
  nv.games[0] = first;
  nv.ngames = 1;
  game_net_view(g, &nv);
  press(0, PAD_B);
  req = game_net_request(g, &arg);
  snprintf(buf, sizeof(buf), "se la partita scelta non c'e' piu', non si entra nell'altra con la stessa identita' (richiesta %d)", req);
  EXPECT(asked && req == NR_NONE && !g.lobby_pop, buf);
  go_screen(g, SC_TITLE);
}

// (0.7) The registry of the planets (game/sim/registry.h): every row has what the game asks of it, and
// the words of the map files lead back to their rows. A new monster, mini-boss, boss, style or planet
// that forgets something fails here.
static bool g_reg_ok;
static char g_reg_why[400];
static void reg_check(bool ok, const char* what, int k) {
  if (ok || !g_reg_ok) return;
  g_reg_ok = false;
  snprintf(g_reg_why, sizeof(g_reg_why), " (il primo: %s, riga %d)", what, k);
}

TEST_CASE("14e) (0.7) registro dei pianeti: mostri, mini-boss, boss, stili e pianeti hanno tutto quello che serve") {
  // Monsters: words of the maps (they lead back to the row, the old ones too), planet, values, step.
  g_reg_ok = true;
  g_reg_why[0] = 0;
  for (int k = 0; k < MO_NTYPES; ++k) {
    const MonDef& d = MONS[k];
    reg_check(d.name && d.name[0] && d.word && d.plural && monster_by_word(d.word) == k && monster_by_word(d.plural) == k, "parole", k);
    for (const char* a : d.alias) reg_check(!a || monster_by_word(a) == k, "parole di una volta", k);
    reg_check(d.world < NWORLDS, "pianeta", k);
    reg_check(d.hp > 0.0f && d.speed > 0.0f && d.dmg > 0.0f && d.r > 0.0f && d.h > 0.0f, "vita, velocita', danno, misure", k);
    reg_check(d.xp == (int)(d.hp / 10.0f + 0.5f), "esperienza: un decimo della vita", k);
    reg_check(d.drop_pct >= 0 && d.drop_pct <= 100 && d.col < NPCOL && d.shake >= 0.0f && d.push >= 0.0f, "bonus, colore, scossa", k);
    reg_check(d.spawn_cd > 0 && d.cd >= 0 && d.cd_rand >= 0 && d.threat >= 1 && d.bot_keep >= 0.0f, "ondate, pausa, automatici", k);
    reg_check(d.update != 0, "passo", k);
  }
  snprintf(buf, sizeof(buf), "%d mostri: parole delle mappe, pianeta, valori e passo%s", (int)MO_NTYPES, g_reg_why);
  EXPECT(g_reg_ok, buf);
  const bool words = monster_by_word("scorpioni") == MO_SCORPIONE && monster_by_word("sciacalli") == MO_SCORPIONE &&
                     monster_by_word("lama") == MO_ARCIERE && monster_by_word("guerrieri") == MO_GUERRIERO && monster_by_word("drago") < 0;
  EXPECT(words, "le parole delle mappe della Terra, anche sciacallo e lama di una volta; una parola che non c'e': nessuno");

  // Mini-bosses: name, arrival and defeat, step; the kinds without one have none of these.
  g_reg_ok = true;
  g_reg_why[0] = 0;
  int elites = 0;
  for (int k = 0; k < MO_NTYPES; ++k) {
    const MonDef& d = MONS[k];
    if (!monster_elite_ok(k)) {
      reg_check(!d.elite_name && !d.elite_come[0] && !d.elite_won && !d.elite_update, "niente mini-boss, niente nome", k);
      continue;
    }
    elites++;
    reg_check(d.elite_name && d.elite_name[0] && MINIBOSS_NAME[k] == d.elite_name, "nome", k);
    reg_check(d.elite_come[0] && d.elite_come[0][0] && d.elite_come[1] && d.elite_come[1][0], "annuncio", k);
    reg_check(d.elite_won && d.elite_won[0], "messaggio della sconfitta", k);
    reg_check(d.elite_update != 0, "passo", k);
  }
  snprintf(buf, sizeof(buf), "%d mini-boss: nome, annuncio, sconfitta e passo%s", elites, g_reg_why);
  EXPECT(g_reg_ok && elites == 27 && !monster_elite_ok(MO_ARCIERE) && !monster_elite_ok(MO_SPUTASASSI) && !monster_elite_ok(MO_SPUTASABBIA) &&
             !monster_elite_ok(MO_MOSCERINO) && monster_elite_ok(MO_SPUTACIDO) && !monster_elite_ok(MO_SCINTILLA) && monster_elite_ok(MO_CRISTALLO) &&
             monster_elite_ok(MO_ARIETE) && monster_elite_ok(MO_ANGUILLA) && !monster_elite_ok(MO_MEDUSA) && monster_elite_ok(MO_BALENA) &&
             monster_elite_ok(MO_PATTINATORE) && monster_elite_ok(MO_FROMBOLIERE) && !monster_elite_ok(MO_SCHEGGIA) && monster_elite_ok(MO_COLOSSO) &&
             monster_elite_ok(MO_LUPO) && monster_elite_ok(MO_PINGUINO) && !monster_elite_ok(MO_PIPISTRELLO) && monster_elite_ok(MO_TRICHECO) &&
             monster_elite_ok(MO_SQUALO) && monster_elite_ok(MO_LANTERNA) && !monster_elite_ok(MO_PIRANHA) && monster_elite_ok(MO_GRANCHIO) && !monster_elite_ok(MO_TENTACOLO) &&
             !monster_elite_ok(-1) && !monster_elite_ok(MO_NTYPES),
         buf);
  // (0.11) The flyers the gusts carry (MonDef::windborne): only the jellyfish of Jupiter.
  bool carried = true;
  for (int k = 0; k < MO_NTYPES; ++k) carried &= MONS[k].windborne == (k == MO_MEDUSA);
  EXPECT(carried, "le raffiche portano solo le meduse di Giove (MonDef::windborne)");
  // (0.8) The damage a monster really takes (MonDef::hurt): the rover's (stunned against a wall); (0.9) the turtle's
  // (in its shell it takes nothing); (0.12) the colossus of Cassini's (in its shell of ice a third); (0.13) the
  // walrus's (dazed against a wall half more).
  bool hurts = true;
  for (int k = 0; k < MO_NTYPES; ++k) hurts &= (MONS[k].hurt != 0) == (k == MO_ROVER || k == MO_TARTARUGA || k == MO_COLOSSO || k == MO_TRICHECO);
  EXPECT(hurts, "il danno che un mostro prende davvero (MonDef::hurt): solo il rover, la tartaruga, il colosso e il tricheco ne hanno uno loro");
  // (0.14) Whom the blows from in front do little to (MonDef::guard: the crab behind its claw), who does not mind the currents (undrifted: the
  // sharks and the crab, the tentacle), who does not move at all (planted: the tentacle).
  bool sea = true;
  for (int k = 0; k < MO_NTYPES; ++k)
    sea &= (MONS[k].guard != 0) == (k == MO_GRANCHIO) && MONS[k].undrifted == (k == MO_SQUALO || k == MO_GRANCHIO || k == MO_TENTACOLO) && MONS[k].planted == (k == MO_TENTACOLO);
  EXPECT(sea, "nel mare: solo il granchio para i colpi da davanti, le correnti non portano squali, granchi e tentacoli, il tentacolo sta dov'e' spuntato");
  // (0.9) Who walks on the lava, the acid and the crust (MonDef::hot: the monsters of Venus) and what a monster
  // leaves when it falls (MonDef::defeated: the gnat's little cloud of sulfur; (0.12) the three shards of the colossus; (0.14) the
  // tentacle: the Kraken loses some of its own health).
  bool hot_ok = true;
  for (int k = 0; k < MO_NTYPES; ++k) {
    hot_ok &= MONS[k].hot == (MONS[k].world == WORLD_VENERE) && (MONS[k].defeated != 0) == (k == MO_MOSCERINO || k == MO_COLOSSO || k == MO_TENTACOLO);
    hot_ok &= monster_walk_body(k) == (BODY_WALK | BODY_PIT | (MONS[k].hot ? 0 : BODY_HOT));
  }
  EXPECT(hot_ok, "sulla lava, sull'acido e sulla crosta camminano solo i mostri di Venere (gli altri le evitano come un burrone); il moscerino "
                 "lascia la sua nuvoletta, il colosso le sue schegge");

  // Bosses: the word of the "boss:" line, name, planet, values and functions.
  g_reg_ok = true;
  g_reg_why[0] = 0;
  for (int k = 0; k < NBOSSES; ++k) {
    const BossDef& d = BOSSES[k];
    reg_check(d.word && boss_by_word(d.word) == k && d.name && d.name[0] && d.world < NWORLDS, "parola, nome, pianeta", k);
    reg_check(d.r > 0.0f && d.h > 0.0f && d.hp > 0.0f, "misure e vita", k);
    reg_check(d.start && d.update, "inizio e passo", k);
  }
  snprintf(buf, sizeof(buf), "%d boss: parola delle mappe, nome, pianeta, valori, inizio e passo%s", (int)NBOSSES, g_reg_why);
  EXPECT(g_reg_ok && boss_by_word("gladiatore") == BOSS_GLADIATORE && boss_by_word("verme") == BOSS_VERME && boss_by_word("serpente") == BOSS_NONE &&
             BOSSES[BOSS_VERME].world == WORLD_LUNA && boss_by_word("fobos_deimos") == BOSS_FOBOS_DEIMOS &&
             BOSSES[BOSS_FOBOS_DEIMOS].world == WORLD_MARTE && boss_by_word("drago") == BOSS_DRAGO && BOSSES[BOSS_DRAGO].world == WORLD_VENERE &&
             BOSSES[BOSS_DRAGO].hp == 4600.0f && boss_by_word("messaggero") == BOSS_MESSAGGERO && BOSSES[BOSS_MESSAGGERO].world == WORLD_MERCURIO &&
             BOSSES[BOSS_MESSAGGERO].hp == 4800.0f && BOSSES[BOSS_MESSAGGERO].spires == 4 && BOSSES[BOSS_DRAGO].spires == 0 &&
             boss_by_word("macchia") == BOSS_MACCHIA && BOSSES[BOSS_MACCHIA].world == WORLD_GIOVE && BOSSES[BOSS_MACCHIA].hp == 5000.0f &&
             BOSSES[BOSS_MACCHIA].ring > 0.0f &&
             BOSSES[BOSS_MESSAGGERO].ring == 0.0f && boss_by_word("guardiano") == BOSS_GUARDIANO &&
             BOSSES[BOSS_GUARDIANO].world == WORLD_SATURNO && BOSSES[BOSS_GUARDIANO].hp == 6600.0f && BOSSES[BOSS_GUARDIANO].ring > 0.0f &&
             boss_by_word("yeti") == BOSS_YETI &&
             BOSSES[BOSS_YETI].world == WORLD_URANO && BOSSES[BOSS_YETI].hp == 7600.0f && BOSSES[BOSS_YETI].spires == 4 && BOSSES[BOSS_YETI].ring == 0.0f &&
             boss_by_word("kraken") == BOSS_KRAKEN &&
             BOSSES[BOSS_KRAKEN].world == WORLD_NETTUNO && BOSSES[BOSS_KRAKEN].hp == 8200.0f && BOSSES[BOSS_KRAKEN].spires == 0 && BOSSES[BOSS_KRAKEN].ring == 3.5f &&
             BOSSES[BOSS_KRAKEN].calls_tide && !BOSSES[BOSS_YETI].calls_tide && boss_r() == BOSSES[BOSS_GLADIATORE].r,
         buf);

  // Map styles: word, planet, gates, the announcement of "abbatti"; the default ones.
  g_reg_ok = true;
  g_reg_why[0] = 0;
  for (int k = 0; k < NSTYLES; ++k) {
    const MapStyleDef& d = MAP_STYLES[k];
    reg_check(d.word && style_by_word(d.word) == k && d.world < NWORLDS && d.dflt <= STYLE_DEF_ARENA, "parola, pianeta", k);
    reg_check(d.gate_hinge > 0.0f && d.gate_hinge < 0.5f && d.gate_dust < NPCOL, "cancelli", k);
    reg_check(d.targets_come[0] && d.targets_come[0][0] && d.targets_come[1] && d.targets_come[1][0], "annuncio di \"abbatti\"", k);
    // (0.7) The escort of "scorta" and the pits of the style.
    reg_check(d.escort_come[0] && d.escort_come[0][0] && d.escort_come[1] && d.escort_come[1][0] && d.escort_done[0] && d.escort_done[0][0] &&
                  d.escort_done[1],
              "annuncio e arrivo di \"scorta\"", k);
    reg_check(d.pit_dust < NPCOL && d.pit_sound > SND_NONE && d.pit_sound < NSOUNDS && d.pit_word && d.pit_word[0] && d.pit_fall &&
                  strstr(d.pit_fall, "%d"),
              "cenote o crepaccio", k);
    reg_check(d.pit_water == (d.world == WORLD_TERRA), "acqua sul fondo: i cenote della Terra si', i crepacci della Luna, i burroni di Marte, le "
              "voragini di Venere e le crepe di Mercurio no", k);
    reg_check(d.pit_name && !strcmp(d.pit_name, d.world == WORLD_TERRA ? "nel cenote" : (d.world == WORLD_LUNA ? "nel crepaccio" :
                                                (d.world == WORLD_MARTE ? "nel burrone" : (d.world == WORLD_VENERE ? "nella voragine" :
                                                (d.world == WORLD_MERCURIO ? "nella crepa" : (d.world == WORLD_NETTUNO ? "nell'abisso" : "nel vuoto")))))),
              "nel registro: nel cenote sulla Terra, nel crepaccio sulla Luna, nel burrone su Marte, nella voragine su Venere, nella crepa su "
              "Mercurio, nel vuoto su Giove, su Saturno e su Urano, nell'abisso su Nettuno", k);
    // (0.10) The sun of Mercury: Le Rupi every 40 seconds, Il Terminatore every 30, Le Cavita' every 45, for 8; in Caloris only
    // when the messenger calls it; never on the other planets.
    const int sun = k == STYLE_RUPI ? 40 : (k == STYLE_TERMINATORE ? 30 : (k == STYLE_CAVITA ? 45 : 0));
    reg_check(d.sun_every == sun && d.sun_len == (sun ? 8 : 0), "il sole", k);
    // (0.11) The gusts of Jupiter: the belts every 30 seconds, the auroras every 25, the white oval every 35, for 4; in the arena
    // only when the Spot calls one; never on the other planets. The void without a bottom (pit_clouds) there and, (0.12), on Saturn, (0.13) on Uranus, (0.14) in the sea of Neptune.
    const int gust = k == STYLE_FASCE ? 30 : (k == STYLE_AURORE ? 25 : (k == STYLE_OVALE ? 35 : 0));
    reg_check(d.gust_every == gust && d.gust_len == (gust ? 4 : 0), "le raffiche", k);
    reg_check(d.pit_clouds == (d.world == WORLD_GIOVE || d.world == WORLD_SATURNO || d.world == WORLD_URANO || d.world == WORLD_NETTUNO), "il vuoto senza fondo (da Giove in poi)", k);
    // (0.14) The currents of Neptune turn round: the sea of diamonds every 30 seconds, Triton every 25, the dark spot every 30; in the
    // arena only when the Kraken wants it; never on the other planets.
    reg_check(d.tide_every == (k == STYLE_DIAMANTI || k == STYLE_MACCHIA_SCURA ? 30 : (k == STYLE_TRITONE ? 25 : 0)), "la marea", k);
    // (0.8) The sand storms: on the maps of Mars every 40 seconds for 8, none in the caldera nor on the other planets.
    const bool storms = d.world == WORLD_MARTE && d.dflt != STYLE_DEF_ARENA;
    reg_check(storms ? d.storm_every == 40 && d.storm_len == 8 : d.storm_every == 0 && d.storm_len == 0, "tempeste di sabbia", k);
    // (0.9) The lava that rises: on the maps of Venus (the domes every 35 seconds, the valley every 30, Maxwell Montes
    // every 50, for 8), in the caldera only when the dragon wants it, never on the other planets.
    const int every = k == STYLE_CUPOLE ? 35 : (k == STYLE_VALLIS ? 30 : (k == STYLE_MAXWELL ? 50 : 0));
    reg_check(d.flood_every == every && d.flood_len == (every ? 8 : 0), "la lava che sale", k);
  }
  for (int w = 0; w < NWORLDS; ++w)
    for (int arena = 0; arena < 2; ++arena) {
      const int s = style_default(w, arena != 0);
      reg_check(s >= 0 && s < NSTYLES && MAP_STYLES[s].dflt == (arena ? STYLE_DEF_ARENA : STYLE_DEF_MAP), "stile di serie", w);
    }
  snprintf(buf, sizeof(buf), "%d stili: parola delle mappe, pianeta, cancelli, annuncio dei bersagli; senza la riga \"stile:\" "
           "piramidi e colosseo%s", (int)NSTYLES, g_reg_why);
  EXPECT(g_reg_ok && style_default(WORLD_TERRA, false) == STYLE_PIRAMIDI && style_default(WORLD_TERRA, true) == STYLE_COLOSSEO &&
             style_default(WORLD_LUNA, false) == STYLE_TRANQUILLITA && style_default(WORLD_LUNA, true) == STYLE_TANA &&
             style_default(WORLD_MARTE, false) == STYLE_DUNE && style_default(WORLD_MARTE, true) == STYLE_OLIMPO &&
             style_default(WORLD_VENERE, false) == STYLE_CUPOLE && style_default(WORLD_VENERE, true) == STYLE_MAAT &&
             style_default(WORLD_MERCURIO, false) == STYLE_RUPI && style_default(WORLD_MERCURIO, true) == STYLE_CALORIS &&
             style_default(WORLD_GIOVE, false) == STYLE_FASCE && style_default(WORLD_GIOVE, true) == STYLE_MACCHIA &&
             style_default(WORLD_SATURNO, false) == STYLE_ANELLI && style_default(WORLD_SATURNO, true) == STYLE_CASSINI &&
             style_by_word("anelli") == STYLE_ANELLI && style_by_word("encelado") == STYLE_ENCELADO && style_by_word("esagono") == STYLE_ESAGONO &&
             style_by_word("cassini") == STYLE_CASSINI &&
             style_default(WORLD_URANO, false) == STYLE_ARIEL && style_default(WORLD_URANO, true) == STYLE_VERONA &&
             style_by_word("ariel") == STYLE_ARIEL && style_by_word("titania") == STYLE_TITANIA && style_by_word("miranda") == STYLE_MIRANDA &&
             style_by_word("verona") == STYLE_VERONA &&
             style_default(WORLD_NETTUNO, false) == STYLE_DIAMANTI && style_default(WORLD_NETTUNO, true) == STYLE_ABISSO &&
             style_by_word("diamanti") == STYLE_DIAMANTI && style_by_word("tritone") == STYLE_TRITONE && style_by_word("macchia_scura") == STYLE_MACCHIA_SCURA &&
             style_by_word("abisso") == STYLE_ABISSO &&
             style_by_word("fasce") == STYLE_FASCE && style_by_word("aurore") == STYLE_AURORE && style_by_word("ovale") == STYLE_OVALE &&
             style_by_word("macchia") == STYLE_MACCHIA &&
             style_by_word("tana") == STYLE_TANA && style_by_word("polo") == STYLE_POLO && style_by_word("maxwell") == STYLE_MAXWELL &&
             style_by_word("rupi") == STYLE_RUPI && style_by_word("terminatore") == STYLE_TERMINATORE && style_by_word("cavita") == STYLE_CAVITA &&
             style_by_word("caloris") == STYLE_CALORIS && style_by_word("giungla") < 0,
         buf);

  // Planets: word, name, gravity, what is special there. The Earth's gravity is 22, the value of
  // GRAVITY until 0.6; the Moon's 8.8 (0.7); for now the others are the Earth's (each gets its own when
  // it arrives). The game takes the one of the map's planet.
  g_reg_ok = true;
  g_reg_why[0] = 0;
  for (int w = 0; w < NWORLDS; ++w) {
    reg_check(WORLDS[w].word && world_by_word(WORLDS[w].word) == w && WORLDS[w].name && WORLD_NAMES[w] == WORLDS[w].name, "nome", w);
    reg_check(WORLDS[w].gravity == (w == WORLD_LUNA ? 8.8f : 22.0f), "gravita' (la Luna 8.8, gli altri per ora quella della Terra)", w);
    reg_check(WORLDS[w].hint && (WORLDS[w].hint[0] != 0) == (w != WORLD_TERRA), "la riga all'inizio delle mappe (tutti i pianeti tranne la Terra)", w);
  }
  fresh(0, 1, "0");
  const float gt = grav(g);
  const int was = g.L.world;
  g.L.world = WORLD_LUNA;
  const float gl = grav(g);
  g.L.world = was;
  snprintf(buf, sizeof(buf), "%d pianeti: parola, nome e gravita'; Terra %.1f, nella prima mappa %.1f, con la mappa sulla Luna "
           "quella della Luna%s", (int)NWORLDS, (double)WORLDS[WORLD_TERRA].gravity, (double)gt, g_reg_why);
  EXPECT(g_reg_ok && WORLDS[WORLD_TERRA].gravity == 22.0f && gt == 22.0f && gl == WORLDS[WORLD_LUNA].gravity &&
             world_by_word("plutone") < 0,
         buf);

  // Shots: each kind moves in its own way (SHOTS, combat.cpp).
  bool shots = true;
  for (int k = 0; k < NSHOTKINDS; ++k) shots &= SHOTS[k].update != 0 && SHOTS[k].knock >= 0.0f && SHOTS[k].col < NPCOL;
  EXPECT(shots, "ogni tipo di colpo ha il suo modo di muoversi, la sua spinta e il suo colore");

  // The map loader takes its words from the registry: what it lists when a word is unknown.
  static Level lv;
  char err[200];
  const bool m1 = !level_parse(&lv, "zona 1: draghi 3\n", err, sizeof(err)) && strstr(err, "(scorpione, arciere, scarabeo, guerriero)");
  const bool m2 = !level_parse(&lv, "miniboss: arciere\n", err, sizeof(err)) && strstr(err, "mini-boss sconosciuto") &&
                  strstr(err, "(scorpione, scarabeo, guerriero)");
  const bool m3 = !level_parse(&lv, "stile: giungla\n", err, sizeof(err)) && strstr(err, "(piramidi, chichenitza, muraglia, colosseo)");
  const bool m4 = !level_parse(&lv, "boss: serpente\n", err, sizeof(err)) && strstr(err, "(gladiatore)");
  const bool m5 = !level_parse(&lv, "mondo: plutone\n", err, sizeof(err)) && strstr(err, "(terra, luna, marte, venere, mercurio, giove, saturno, urano, nettuno)");
  EXPECT(m1 && m2 && m3 && m4 && m5, "le mappe: per una parola sconosciuta l'elenco viene dal registro (mostri, mini-boss, stili...)");
}

// --- (0.7) the common mechanics of the Moon (docs/pianeti/luna.md, point 3 of the contract) -------

static int luna_map(int k) {      // the k-th map of the Moon (3: the worm's arena)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && k-- == 0) return i;
  return -1;
}

// A jump from the ground holding R2: the highest the feet go and how many frames in the air.
static void jump_of(int map, float* top, int* air) {
  fresh(map, 1, "0");
  g.pl[0].invuln = 100000;
  for (int k = 0; k < 30; ++k) step();
  Player& p = g.pl[0];
  const float y0 = p.pos.y;
  *top = 0.0f;
  *air = 0;
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[0].btn = 1u << PAD_R2;
  for (int f = 0; f < 400; ++f) {
    step();
    if (!p.grounded) (*air)++;
    *top = fmaxf(*top, p.pos.y - y0);
    if (f > 5 && p.grounded) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
}

TEST_CASE("14f) (0.7) Luna: gravita', sotto terra, onde d'urto, tane, crepacci, riga d'inizio, scorta") {
  open_game(save_dir("luna"));
  game_init(g);                 // (it reads the maps)
  const int l1 = luna_map(0), lb = luna_map(3);
  EXPECT(l1 >= 0 && lb >= 0 && maps_is_boss(lb), "le mappe della Luna sono nella campagna");

  // a) Gravity: on the Earth the lobs are as before (factor exactly 1), on the Moon they fly longer
  // so that they rise as high; the jump goes 2.5 times as high and lasts 2.5 times as long (2.9 m, 1.6 s).
  fresh(0, 1, "0");
  const float lt = lob_time(g, 1.0f);
  fresh(l1, 1, "0");
  const float ll = lob_time(g, 1.0f), gl = grav(g);
  float top_t, top_l;
  int air_t, air_l;
  jump_of(0, &top_t, &air_t);
  jump_of(l1, &top_l, &air_l);
  snprintf(buf, sizeof(buf), "gravita' %.1f sulla Luna; tiri a parabola: Terra x%.3f, Luna x%.3f; salto: Terra %.2f m per %d fotogrammi, "
           "Luna %.2f m per %d (2,5 volte piu' alto e piu' lungo)", (double)gl, (double)lt, (double)ll, (double)top_t, air_t, (double)top_l, air_l);
  EXPECT(gl == 8.8f && lt == 1.0f && fabsf(ll - sqrtf(22.0f / 8.8f)) < 1e-5f && top_l > 2.2f * top_t && top_l < 2.8f * top_t &&
             air_l > (int)(2.2f * (float)air_t) && air_l < (int)(2.8f * (float)air_t),
         buf);

  // b) Under the ground (Monster::under): no hit, explosion or bomb reaches it, it bumps into nobody
  // and hurts nobody by touching.
  fresh(l1, 1, "0");
  Player& p = g.pl[0];
  p.invuln = 0;
  const Vec3 at = p.pos + v3(0.0f, 0.0f, -4.5f);
  const bool spawned = monster_spawn(g, MO_TALPA, false, &at);
  int k = -1;
  for (int j = 0; j < MAX_MONSTERS; ++j)
    if (g.mo[j].alive && g.mo[j].type == MO_TALPA) k = j;
  bool under_ok = spawned && k >= 0;
  if (under_ok) {
    Monster& m = g.mo[k];
    m.rise = 0;
    m.under = 1;
    m.state = luna::MOLE_UNDER;
    m.cd = 0;
    const float hp = m.hp;
    damage_monster(g, k, 50.0f, 0, v3(0, 0, 1), 2.0f, true);
    explode(g, m.pos, 2.0f, 80.0f, 0, 4.0f, true);
    step();
    const float php = p.hp;
    const Vec3 here = p.pos;
    m.pos = p.pos;                    // right on the hero
    step();
    under_ok = m.alive && m.hp == hp && p.hp == php && dist2d(p.pos, here) < 0.05f;
  }
  EXPECT(under_ok, "talpa sotto terra: colpi ed esplosioni non la toccano, non spinge e non fa male passando sotto un eroe");

  // c) Shock wave (MK_WAVE): whoever is on the ground when its front passes takes it once; whoever is
  // in the air when it passes does not.
  fresh(l1, 2, "01");
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
  const Vec3 c = g.pl[0].pos + v3(0.0f, 0.0f, -2.0f);
  g.pl[1].pos = c + v3(2.0f, 0.0f, 0.0f);
  const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
  wave_new(g, v3(c.x, 0.0f, c.z), 4.0f, 60, 15.0f);
  int hits0 = 0, hits1 = 0;
  float prev0 = h0, prev1 = h1;
  for (int f = 0; f < 70; ++f) {
    // player 2 jumps when the front is near
    const Marker* w = 0;
    for (int i = 0; i < MAX_MARKERS; ++i)
      if (g.mk[i].alive && g.mk[i].kind == MK_WAVE) w = &g.mk[i];
    memset(g_pads, 0, sizeof(g_pads));
    if (w && fabsf(wave_front(*w) - dist2d(g.pl[1].pos, w->pos)) < 1.6f) g_pads[1].btn = 1u << PAD_R2;
    step();
    hits0 += g.pl[0].hp < prev0;
    hits1 += g.pl[1].hp < prev1;
    prev0 = g.pl[0].hp;
    prev1 = g.pl[1].hp;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "onda d'urto: a terra colpito %d volta (vita %.0f -> %.0f), saltando colpito %d volte", hits0, (double)h0,
           (double)g.pl[0].hp, hits1);
  EXPECT(hits0 == 1 && g.pl[0].hp < h0 && hits1 == 0, buf);
  // The bots jump over it: a wave towards a hero driven by the computer, nothing else around.
  fresh(l1, 1, "0");
  g.pl[0].invuln = 0;
  const Vec3 cb = g.pl[0].pos + v3(0.0f, 0.0f, -3.0f);
  const float hb = g.pl[0].hp;
  wave_new(g, v3(cb.x, 0.0f, cb.z), 6.0f, 90, 15.0f);
  bool air_at_front = false, passed = false;
  for (int f = 0; f < 100; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pad(g, 0, &pads[0]);
    game_update(g, pads);
    for (int i = 0; i < MAX_MARKERS; ++i) {
      const Marker& w = g.mk[i];
      if (!w.alive || w.kind != MK_WAVE) continue;
      const float d = dist2d(g.pl[0].pos, w.pos), fr = wave_front(w);
      if (fabsf(fr - d) < 0.2f) air_at_front |= !g.pl[0].grounded;
      passed |= fr > d + 1.0f;
    }
  }
  snprintf(buf, sizeof(buf), "il giocatore automatico salta l'onda: in aria quando passa il fronte %d, passata %d, vita %.0f -> %.0f",
           air_at_front, passed, (double)hb, (double)g.pl[0].hp);
  EXPECT(air_at_front && passed && g.pl[0].hp == hb, buf);

  // d) Dens 'V': groups of V cells, like the water for the collisions; the map loader checks them.
  static Level lv;
  char err[240];
  const char* HEAD = "nome: prova\nmondo: luna\nboss: verme\n---\n";
  const char* ARENA =
      "##########\n"
      "#........#\n"
      "#.VV..V..#\n"
      "#.VV.....#\n"
      "#....B...#\n"
      "#........#\n"
      "#........#\n"
      "#...12...#\n"
      "#...34...#\n"
      "##########\n";
  static char text[2000];
  snprintf(text, sizeof(text), "%s%s", HEAD, ARENA);
  const bool d1 = level_parse(&lv, text, err, sizeof(err)) && lv.ndens == 2 && lv.dens[0].n == 4 && lv.dens[1].n == 1 &&
                  level_den_at(&lv, lv.dens[0].c.x, lv.dens[0].c.z) == 0 && level_den_at(&lv, lv.dens[1].c.x, lv.dens[1].c.z) == 1 &&
                  level_blocks(&lv, 2, 2, 0.0f, PL_STEP, BODY_WALK) && !level_blocks(&lv, 2, 2, 0.0f, PL_STEP, BODY_FLY) &&
                  level_hole_at(&lv, lv.dens[0].c.x, lv.dens[0].c.z);
  snprintf(text, sizeof(text), "%s%s", HEAD,
           "##########\n#........#\n#........#\n#........#\n#....B...#\n#........#\n#...V....#\n#...12...#\n#...34...#\n##########\n");
  const bool d2 = !level_parse(&lv, text, err, sizeof(err)) && strstr(err, "tana V vicino alla partenza");
  snprintf(text, sizeof(text), "%s%s", HEAD,
           "##########\n#.VVVVV..#\n#.VVVVV..#\n#.VVV....#\n#....B...#\n#........#\n#........#\n#...12...#\n#...34...#\n##########\n");
  const bool d3 = !level_parse(&lv, text, err, sizeof(err)) && strstr(err, "tana V troppo grande");
  snprintf(text, sizeof(text), "%s%s", HEAD,
           "############\n#V.V.V.V.V.#\n#..........#\n#V.V.V.V...#\n#....B.....#\n#..........#\n#..........#\n#...12.....#\n#...34.....#\n############\n");
  const bool d4 = !level_parse(&lv, text, err, sizeof(err)) && strstr(err, "troppe tane V");
  snprintf(buf, sizeof(buf), "tane V: due gruppi (4 e 1 casella), come l'acqua per chi cammina e non per chi vola; vicino alla partenza, "
           "troppo grandi, troppe: rifiutate (%d %d %d %d)", d1, d2, d3, d4);
  EXPECT(d1 && d2 && d3 && d4, buf);
  fresh(lb, 1, "0");
  EXPECT(g.L.ndens == 6 && g.L.style == STYLE_TANA, "l'arena del verme: sei tane, stile tana");

  // e) The pits 'O' of the Moon are crevasses: no water, their message and sound (two players: alone
  // the zone starts again without it).
  fresh(l1, 2, "01");
  int pcx = -1, pcz = -1;
  const ZoneDef& z1 = g.L.zones[g.zone];
  for (int cz = 0; cz < g.L.H && pcx < 0; ++cz)
    for (int cx = 0; cx < g.L.W && pcx < 0; ++cx)
      if (g.L.cell[cz][cx] == C_PIT) { pcx = cx; pcz = cz; }
  (void)z1;
  bool fell = false;
  if (pcx >= 0) {
    // the pit's zone: walk there with the zones before cleared, then onto the pit
    while (g.zone < g.L.zone[pcz][pcx] && enter_next()) {}
    Player& q = g.pl[0];
    q.invuln = 0;
    q.pos = cell_center(&g.L, pcx, pcz);
    q.grounded = true;
    q.vy = 0.0f;
    for (int f = 0; f < 10 && !fell; ++f) {
      step();
      fell = strstr(g.msg, "CREPACCIO") != 0;
    }
  }
  snprintf(buf, sizeof(buf), "crepaccio della Luna (casella %d,%d): \"%s\"", pcx, pcz, g.msg);
  EXPECT(pcx >= 0 && fell && !map_style(STYLE_TRANQUILLITA).pit_water && map_style(STYLE_TRANQUILLITA).pit_sound == SND_CREVASSE &&
             map_style(STYLE_PIRAMIDI).pit_water && map_style(STYLE_PIRAMIDI).pit_sound == SND_SPLASH,
         buf);

  // f) The small line of the big message at the start: what is special on the planet (not in the arena).
  fresh(l1, 1, "0");
  game_init(g);
  game_quick_start(g, l1, 1, "0");
  step(2);
  const bool f1 = !strcmp(g.msg2, "gravità bassa: i salti vanno più in alto");
  game_init(g);
  game_quick_start(g, lb, 1, "0");
  step(2);
  const bool f2 = !strcmp(g.msg2, "arena del boss");
  game_init(g);
  game_quick_start(g, 0, 1, "0");
  step(2);
  const bool f3 = !strcmp(g.msg2, "pronti... via!");
  EXPECT(f1 && f2 && f3, "all'inizio: sulla Luna \"gravità bassa...\", nell'arena del verme \"arena del boss\", sulla Terra \"pronti... via!\"");

  // g) The escort of "scorta" as it is in the style: the cart on the Earth, the rover on the Moon
  // (announcement, arrival, the label of the task line); the targets of "abbatti" are antennas.
  const bool g1 = !strcmp(map_style(STYLE_PIRAMIDI).escort_come[0], "SCORTATE IL CARRO!") &&
                  !strcmp(map_style(STYLE_LATO_NASCOSTO).escort_come[0], "SCORTATE IL ROVER!") &&
                  !strcmp(map_style(STYLE_CRATERI).escort_done[0], "IL ROVER È ARRIVATO!") &&
                  !strcmp(level_style_info(STYLE_MURAGLIA).escort_text, "CARRO") && !strcmp(level_style_info(STYLE_TRANQUILLITA).escort_text, "ROVER") &&
                  !strcmp(map_style(STYLE_TRANQUILLITA).targets_come[0], "ABBATTETE LE ANTENNE!") &&
                  !strcmp(level_style_info(STYLE_TRANQUILLITA).targets_text, "ANTENNE %d/%d");
  EXPECT(g1, "scorta e bersagli dello stile: il carro sulla Terra, il rover e le antenne sulla Luna");
}

// A crack (MK_ROOT) as a monster of any planet makes it: at c, its stones up after `fire` frames,
// carrying dmg.
static void crack_at(Vec3 c, int fire, float dmg) {
  Marker* m = marker_new(g, MK_ROOT, v3(c.x, 0.0f, c.z), 0.75f, fire + 28);
  if (!m) return;
  m->open_at = 1;
  m->fire_at = fire;
  m->dmg = dmg;
}

// Hero 0 kept still at p (at height y above the ground) for `frames` frames: how many hits, how much.
static int crack_hits(Vec3 p, float y, int frames, float* took) {
  int hits = 0;
  *took = 0.0f;
  for (int f = 0; f < frames; ++f) {
    Player& q = g.pl[0];
    q.pos = v3(p.x, y, p.z);
    q.vx = q.vz = q.kx = q.kz = q.vy = 0.0f;
    q.grounded = y <= 0.0f;
    q.invuln = 0;
    const float hp = q.hp;
    step();
    if (q.hp < hp) {
      hits++;
      *took += hp - q.hp;
    }
    q.hp = q.hp_max;
  }
  return hits;
}

TEST_CASE("14g) (revisione 0.7) crepe MK_ROOT: su ogni pianeta fanno male col danno che portano, una volta per mossa") {
  open_game(save_dir("crepe"));
  game_init(g);
  const int maps[3] = { 0, luna_map(0), luna_map(3) };     // a map of the Earth, one of the Moon, the worm's arena
  // The same crack under a hero standing still: the damage it carries, once, wherever it is. (Until the
  // review only the gladiator's step made the cracks hurt, with his damage: 22 on every map without a
  // boss, nothing in the worm's arena.)
  float took[3] = { -1, -1, -1 };
  int hits[3] = { -1, -1, -1 };
  for (int k = 0; k < 3; ++k) {
    fresh(maps[k], 1, "0");
    for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
    quiet();
    if (g.boss.alive) {                                   // the worm stays where it is meanwhile
      g.boss.cd = 100000;
      g.boss.act = luna::WA_NONE;
    }
    const Vec3 c = g.L.zones[g.zone].start[0];
    crack_at(c, 5, 13.0f);
    hits[k] = crack_hits(c, 0.0f, 20, &took[k]);
  }
  snprintf(buf, sizeof(buf), "una crepa che porta 13 sotto un eroe fermo: sulla Terra %d colpi (%.1f), sulla Luna %d (%.1f), nell'arena del verme %d (%.1f)",
           hits[0], (double)took[0], hits[1], (double)took[1], hits[2], (double)took[2]);
  EXPECT(maps[1] >= 0 && maps[2] >= 0 && hits[0] == 1 && hits[1] == 1 && hits[2] == 1 && took[0] == 13.0f && took[1] == 13.0f && took[2] == 13.0f, buf);

  // Once per attack: two cracks made in the same frame, the hero on both, are one hit; a crack of
  // another attack made a frame later on the same spot hits again. Whoever is in the air when the
  // stones come up (feet above 1 m) is not hit.
  fresh(maps[1], 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  const Vec3 c = g.L.zones[g.zone].start[0];
  crack_at(c + v3(-0.4f, 0.0f, 0.0f), 5, 10.0f);
  crack_at(c + v3(0.4f, 0.0f, 0.0f), 6, 10.0f);
  float first = 0.0f, then = 0.0f, air = 0.0f;
  const int h1 = crack_hits(c, 0.0f, 1, &first);
  crack_at(c, 9, 10.0f);
  const int h2 = crack_hits(c, 0.0f, 20, &then);
  crack_at(c, 5, 10.0f);
  const int h3 = crack_hits(c, 1.5f, 20, &air);
  snprintf(buf, sizeof(buf), "due crepe della stessa mossa sotto l'eroe e una di un'altra mossa: %d colpi (%.1f di danno: due da 10); in aria: %d colpi",
           h1 + h2, (double)(first + then), h3);
  EXPECT(h1 + h2 == 2 && first + then == 20.0f && h3 == 0 && air == 0.0f, buf);
}

// --- (0.8) the common mechanics of Mars (docs/pianeti/marte.md, point 3 of the contract) -------

static int marte_map(int k) {     // the k-th map of Mars (3: the arena of Phobos and Deimos)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MARTE && k-- == 0) return i;
  return -1;
}

// Hero i standing still at p, on the ground, nothing pushing them, no shield from the last hit.
static void hold(int i, Vec3 p) {
  Player& q = g.pl[i];
  q.pos = v3(p.x, 0.0f, p.z);
  q.vx = q.vz = q.kx = q.kz = q.vy = 0.0f;
  q.grounded = true;
  q.tramp_t = 0;
  q.invuln = 0;
}

// The cells of the current zone within hw columns and hh rows of its middle made bare ground (for the
// rules: the drawing stays the map as it was loaded), without things to pick up. Its middle.
static Vec3 bare_middle(int hw, int hh) {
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

// The cell under p made `type`.
static void cell_at(Vec3 p, int type) {
  int cx, cz;
  if (level_cell(&g.L, p.x, p.z, &cx, &cz)) g.L.cell[cz][cx] = (uint8_t)type;
}

// The last line of the log that says who fell into a pit (with plat_set_sink(fell_sink)).
static char g_fell_line[200];
static void fell_sink(const char* line) {
  if (strstr(line, "caduto nel")) snprintf(g_fell_line, sizeof(g_fell_line), "%s", line);
}

// The wind of a storm blowing towards yaw from the next step (its lee worked out then).
static void wind_now(float yaw) {
  g.storm = STORM_WARN;
  g.storm_t = STORM_WARN_FRAMES - 1;
  g.storm_yaw = yaw;
  g.storm_next = 1 << 30;
}

// A monster of that kind at p, out of the ground, ready (the mini-boss of that kind with `elite`). Its index.
static int monster_at(int type, Vec3 p, bool elite) {
  int k = -1;
  if (elite) {
    k = miniboss_spawn(g, type);
  } else if (monster_spawn(g, type, false, &p)) {
    for (int j = 0; j < MAX_MONSTERS; ++j)
      if (g.mo[j].alive && g.mo[j].type == type && !g.mo[j].elite && dist2d(g.mo[j].pos, p) < 0.01f) k = j;
  }
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.last_seen = m.way = m.pos;
  m.rise = 0;
  m.cd = m.el_cd = 100000;
  m.el_swarm = 100000;
  m.target = -1;
  return k;
}

TEST_CASE("14h) (0.8) Marte: tempeste di sabbia (calendario, vento, riparo, vista), ragnatele, risucchio, colpo lungo una corsia, boss a due corpi") {
  open_game(save_dir("marte"));
  game_init(g);                 // (it reads the maps)
  const int m1 = marte_map(0), mb = marte_map(3);
  EXPECT(m1 >= 0 && mb >= 0 && maps_is_boss(mb) && marte_map(4) < 0, "le quattro mappe di Marte sono nella campagna");

  // a) The calendar: the first storm after half the period (15-25 s), then one every 40 +- 5 s; 3 s of
  // announcement and 8 of wind. Held at its start, the hero never ends in a ravine (which would start the
  // zone and its calendar again).
  game_init(g);
  game_quick_start(g, m1, 1, "0");
  const int first = g.storm_next;
  const Vec3 home = g.pl[0].pos;
  int warn_at[4] = { -1, -1, -1, -1 }, wind_at[4] = { -1, -1, -1, -1 }, calm_at[4] = { -1, -1, -1, -1 }, n = 0, prev = STORM_NONE;
  bool msg_ok = true;
  for (int f = 1; f <= 7800 && n < 4; ++f) {
    hold(0, home);
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    quiet();
    if (g.storm == STORM_WARN && prev != STORM_WARN) {
      warn_at[n] = f;
      msg_ok &= !strcmp(g.msg, "ARRIVA LA TEMPESTA!") && !strcmp(g.msg2, "il vento spinge: al riparo dietro i muri");
    }
    if (g.storm == STORM_WIND && prev != STORM_WIND) wind_at[n] = f;
    if (g.storm == STORM_NONE && prev == STORM_WIND) calm_at[n++] = f;
    prev = g.storm;
  }
  bool cal_ok = n >= 2 && first >= 900 && first <= 1500 && warn_at[0] == first && msg_ok;
  for (int k = 0; k < n; ++k) cal_ok &= wind_at[k] - warn_at[k] == STORM_WARN_FRAMES && calm_at[k] - wind_at[k] == 8 * 60;
  for (int k = 1; k < n; ++k) cal_ok &= warn_at[k] - warn_at[k - 1] >= 35 * 60 && warn_at[k] - warn_at[k - 1] <= 45 * 60;
  snprintf(buf, sizeof(buf), "Dune Rosse: la prima tempesta dopo %d fotogrammi; annunci a %d, %d, %d, vento da %d, %d, %d a %d, %d, %d (\"%s\")", first,
           warn_at[0], warn_at[1], warn_at[2], wind_at[0], wind_at[1], wind_at[2], calm_at[0], calm_at[1], calm_at[2], g_lastmsg);
  EXPECT(cal_ok, buf);
  // With another big message on the screen when a storm is due (here the mini-boss that arrives) the announcement
  // waits for its end and a third of a second more: neither hides the other (revision of 0.8: "ARRIVA LA TEMPESTA!"
  // took the place of "ARRIVA IL DIAVOLO DI POLVERE!" half a second after it, as it did of "VITA PERSA!"...).
  fresh(m1, 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  const bool last = enter_next() && enter_next();
  g.storm_next = 1 << 30;
  g.spawn_wait = 0;                                       // (the waves are over: the mini-boss comes)
  g.wave = g.L.zones[g.zone].nwaves - 1;
  int boss_at = -1, boss_len = 0, warn_after = -1, warn_len = 0;
  bool kept = true;
  char boss_msg[160] = "", storm_msg[160] = "";
  for (int f = 0; f < 900 && warn_after < 0; ++f) {
    hold(0, g.pl[0].pos);
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    if (boss_at < 0 && g.mb_state == MB_WARN && g.msg_t > 0 && strstr(g.msg, "DIAVOLO")) {
      boss_at = f;
      boss_len = g.msg_t;
      snprintf(boss_msg, sizeof(boss_msg), "%s", g.msg);
      g.storm_next = 30;                                  // a storm due half a second later
    }
    if (boss_at >= 0 && f < boss_at + boss_len) kept &= !strcmp(g.msg, boss_msg);
    if (boss_at >= 0 && g.storm == STORM_WARN) {
      warn_after = f - boss_at;
      warn_len = g.msg_t;
      snprintf(storm_msg, sizeof(storm_msg), "%s", g.msg_t > 0 ? g.msg : "");
    }
  }
  snprintf(buf, sizeof(buf), "\"%s\" per %d fotogrammi, con una tempesta dovuta mezzo secondo dopo: resta sullo schermo fino alla fine (%d); la tempesta "
           "annunciata %d fotogrammi dopo di lui (\"%s\" per %d)", boss_msg, boss_len, kept, warn_after, storm_msg, warn_len);
  EXPECT(last && boss_at >= 0 && strstr(boss_msg, "DIAVOLO") && kept && warn_after >= boss_len && warn_after <= boss_len + 30 &&
             !strcmp(storm_msg, "ARRIVA LA TEMPESTA!") && warn_len >= 150,
         buf);
  // Where there are no storms nothing of it moves: the Earth, the Moon, the caldera of the arena.
  bool none = true;
  const int calm_maps[3] = { 0, luna_map(0), mb };
  for (int k = 0; k < 3; ++k) {
    fresh(calm_maps[k], 1, "0");
    none &= g.L.storm_every == 0 && g.storm_next == 0;
    for (int f = 0; f < 600; ++f) {
      g.pl[0].hp = g.pl[0].hp_max;
      step();
      none &= g.storm == STORM_NONE && g.storm_next == 0 && g.storm_t == 0;
    }
  }
  EXPECT(none, "sulla Terra, sulla Luna e nella caldera dell'arena niente tempeste: il loro stato resta a zero");

  // b) The "tempesta:" line of the maps, and the style's when there is none.
  {
    static Level lv;
    char err[300], text[1200];
    const char* GRID = "    ######\n    #....#\n    #....#\n#####GG###\n#........#\n#........#\n#..,12,..#\n##########\n";
    struct Line { const char* head; bool ok; int every, len; };
    static const Line LINES[] = {
      { "mondo: marte\ntempesta: 30 5\n", true, 30, 5 },
      { "mondo: marte\ntempesta: no\n", true, 0, 0 },
      { "mondo: marte\n", true, 40, 8 },
      { "mondo: marte\nstile: olimpo\n", true, 0, 0 },
      { "mondo: terra\n", true, 0, 0 },
      { "mondo: terra\ntempesta: 60 10\n", true, 60, 10 },
      { "mondo: marte\ntempesta: 10 5\n", false, 0, 0 },
      { "mondo: marte\ntempesta: 30 25\n", false, 0, 0 },
      { "mondo: marte\ntempesta: 20 10\n", false, 0, 0 },
      { "mondo: marte\ntempesta: spesso\n", false, 0, 0 },
    };
    bool lines_ok = true;
    char bad[400] = "";
    for (const Line& c : LINES) {
      snprintf(text, sizeof(text), "nome: prova\n%szona 1: ragni 1\nzona 2: ragni 1\n---\n%s", c.head, GRID);
      const bool ok = level_parse(&lv, text, err, sizeof(err));
      const bool right = c.ok ? ok && lv.storm_every == c.every && lv.storm_len == c.len : !ok && strstr(err, "tempesta");
      if (!right && !bad[0]) snprintf(bad, sizeof(bad), " (sbagliata: %.60s-> %.300s)", c.head, ok ? "accettata" : err);
      lines_ok &= right;
    }
    snprintf(buf, sizeof(buf), "la riga \"tempesta: OGNI DURATA\" o \"tempesta: no\"; senza, quella dello stile (dune 40 8, olimpo e Terra nessuna); "
             "valori fuori misura rifiutati%s", bad);
    EXPECT(lines_ok, buf);
  }

  // c) The wind pushes whoever walks at 1.5 m/s, through the normal movement: in the open the hero goes
  // 1.5 m in a second; in the lee of a wall (up to 3 cells downwind of it) not at all; against a wall
  // downwind it stops there, never inside; into a ravine it falls.
  fresh(m1, 2, "01");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  const Vec3 c = bare_middle(8, 6);
  cell_at(c + v3(-4.0f, 0.0f, -2.0f), C_WALL);             // a wall: its lee towards +z (the wind blows towards +z)
  cell_at(c + v3(4.0f, 0.0f, 2.0f), C_WALL);               // a wall downwind of a hero
  cell_at(c + v3(0.0f, 0.0f, -4.0f), C_LOW);               // a low wall: no shelter
  cell_at(c + v3(-1.0f, 0.0f, 4.0f), C_PIT);               // a ravine downwind of a hero
  cell_at(c + v3(-1.0f, 0.0f, 5.0f), C_PIT);
  wind_now(0.0f);
  step();
  const bool lee1 = storm_lee_at(g, c.x - 4.0f, c.z - 1.0f), lee3 = storm_lee_at(g, c.x - 4.0f, c.z + 1.0f), lee4 = storm_lee_at(g, c.x - 4.0f, c.z + 2.0f);
  const bool lee_low = storm_lee_at(g, c.x, c.z - 3.0f), lee_up = storm_lee_at(g, c.x - 4.0f, c.z - 3.0f);
  snprintf(buf, sizeof(buf), "il riparo, col vento verso sud: 1 e 3 caselle sottovento al muro si' (%d %d), 4 no (%d), sopravvento no (%d), dietro un muretto no (%d)",
           lee1, lee3, lee4, lee_up, lee_low);
  EXPECT(storm_on(g) && lee1 && lee3 && !lee4 && !lee_up && !lee_low, buf);
  const Vec3 open_p = c + v3(2.0f, 0.0f, -2.0f), lee_p = c + v3(-4.0f, 0.0f, 0.0f), wall_p = c + v3(4.0f, 0.0f, 1.2f);
  hold(0, open_p);
  hold(1, lee_p);
  for (int f = 0; f < 60; ++f) {
    for (int i = 0; i < 2; ++i) g.pl[i].hp = g.pl[i].hp_max;
    step();
  }
  const float went_open = g.pl[0].pos.z - open_p.z, went_lee = dist2d(g.pl[1].pos, lee_p);
  hold(0, wall_p);
  hold(1, c + v3(-1.0f, 0.0f, 3.0f));
  g.msg[0] = 0;
  bool inside = false, fell = false;
  g_fell_line[0] = 0;
  plat_set_sink(fell_sink);                               // (revision of 0.8: the log said "crepaccio" on Mars too)
  for (int f = 0; f < 90; ++f) {
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    inside |= !level_body_ok(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, 0.0f, PL_R - 0.02f, PL_STEP, BODY_WALK);
    fell |= strstr(g.msg, "BURRONE") != 0;
  }
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "il vento spinge chi sta fermo: all'aperto %.2f m in un secondo, al riparo %.2f m; contro un muro si ferma (dentro: %d, "
           "a %.2f m dal centro della casella del muro); in un burrone ci cade (\"%s\"; nel registro \"%s\")", (double)went_open, (double)went_lee, inside,
           (double)(c.z + 2.0f - g.pl[0].pos.z), g.msg, g_fell_line);
  EXPECT(went_open > 1.4f && went_open < 1.6f && went_lee < 0.01f && !inside && g.pl[0].pos.z < c.z + 2.0f - 0.5f - PL_R + 0.05f && fell &&
             !strcmp(g_fell_line, "giocatore 2 caduto nel burrone"),
         buf);

  // The monsters that walk are pushed too, the mini-bosses and those that fly are not (monsters that do not
  // walk themselves, speed 0, with no hero in sight).
  quiet();
  const Vec3 far_heroes = c + v3(6.0f, 0.0f, -5.0f);
  for (int i = 0; i < 2; ++i) hold(i, far_heroes + v3((float)i, 0.0f, 0.0f));
  wind_now(0.0f);
  step();
  const Vec3 mp[3] = { c + v3(-6.0f, 0.0f, -4.0f), c + v3(-6.0f, 0.0f, 2.0f), c + v3(-2.0f, 0.0f, -2.0f) };
  const int ks = monster_at(MO_RAGNO, mp[0], false), ke = monster_at(MO_RAGNO, mp[1], true), kf = monster_at(MO_DIAVOLETTO, mp[2], false);
  float drift[3] = { -1.0f, -1.0f, -1.0f };
  if (ks >= 0 && ke >= 0 && kf >= 0) {
    g.mo[ks].speed = g.mo[ke].speed = g.mo[kf].speed = 0.0f;
    for (int f = 0; f < 60; ++f) {
      for (int i = 0; i < 2; ++i) hold(i, far_heroes + v3((float)i, 0.0f, 0.0f));
      step();
    }
    drift[0] = g.mo[ks].pos.z - mp[0].z;
    drift[1] = dist2d(g.mo[ke].pos, mp[1]);
    drift[2] = dist2d(g.mo[kf].pos, mp[2]);
  }
  snprintf(buf, sizeof(buf), "il vento spinge un ragno di %.2f m in un secondo; il ragno gigante si sposta di %.2f m, il diavoletto (vola) di %.2f m",
           (double)drift[0], (double)drift[1], (double)drift[2]);
  EXPECT(drift[0] > 1.4f && drift[0] < 1.6f && drift[1] >= 0.0f && drift[1] < 0.05f && drift[2] >= 0.0f && drift[2] < 0.05f, buf);
  // A monster that starts running away (Monster::flee: the countdown is over, the mini-boss beaten) while it holds
  // against the wind in a marked move (braced in its last step, as in the rearing of a spider): running away it is
  // pushed like any walker (revision of 0.8: it stayed braced until it was gone).
  quiet();
  wind_now(0.0f);
  step();
  const int kb = monster_at(MO_RAGNO, mp[0], false);
  float fled = -1.0f;
  if (kb >= 0) {
    g.mo[kb].speed = 0.0f;
    g.mo[kb].braced = 1;
    g.mo[kb].flee = 120;
    for (int f = 0; f < 60; ++f) {
      for (int i = 0; i < 2; ++i) hold(i, far_heroes + v3((float)i, 0.0f, 0.0f));
      step();
    }
    fled = g.mo[kb].alive ? g.mo[kb].pos.z - mp[0].z : -1.0f;
  }
  snprintf(buf, sizeof(buf), "un ragno che comincia a scappare mentre si tiene contro il vento in una mossa segnata: il vento lo spinge di %.2f m in un secondo",
           (double)fled);
  EXPECT(fled > 1.4f && fled < 1.6f, buf);

  // d) What is seen in the wind: the monsters see the heroes only within 7 m (beyond, no new target), and
  // the heroes see the monsters likewise (monster_drawn: the view).
  quiet();
  hold(0, c);
  hold(1, c + v3(0.5f, 0.0f, 0.0f));
  const int kn = monster_at(MO_RAGNO, c + v3(5.0f, 0.0f, 0.0f), false), kfar = monster_at(MO_RAGNO, c + v3(-7.0f, 0.0f, -6.0f), false);
  step();
  const bool wind_near = kn >= 0 && g.mo[kn].target >= 0 && monster_drawn(g, g.mo[kn]);
  const bool wind_far = kfar >= 0 && g.mo[kfar].target < 0 && !monster_drawn(g, g.mo[kfar]);
  g.storm = STORM_NONE;
  g.storm_t = 0;
  step();
  const bool calm_far = kfar >= 0 && g.mo[kfar].target >= 0 && monster_drawn(g, g.mo[kfar]);
  snprintf(buf, sizeof(buf), "nel vento: un ragno a 5 m vede gli eroi ed e' visto (%d), uno a 9 m no (%d); con la calma quello a 9 m si' (%d)", wind_near, wind_far,
           calm_far);
  EXPECT(wind_near && wind_far && calm_far, buf);

  // The sand that runs in the wind (the view: streaks in the air around the framing) goes with the time of the game:
  // it runs while one plays and stands still in the pause, as the game does (and while the cards are chosen: the
  // game's time stops there too). Revision of 0.8: it ran on with the frames drawn. The streaks of a frame (the
  // camera on the heroes, who stand still), as one number; how many.
  quiet();
  wind_now(D_HALF_PI);
  step(60);
  int streaks = 0;
  auto sand = [&]() {
    view_camera(v, g, CAM_CUT_PLAY);
    FrameDesc fd{};
    view_build_frame(v, g, &fd, 640, 480, 0);
    uint64_t h = 1469598103934665603ull;
    streaks = 0;
    for (int i = 0; i < fd.nitems; ++i) {
      if (fd.items[i].mesh != &M.sand_streak) continue;
      const uint8_t* b = (const uint8_t*)&fd.items[i].xf;
      for (size_t s = 0; s < sizeof(Xform); ++s) h = (h ^ b[s]) * 1099511628211ull;
      streaks++;
    }
    return h;
  };
  hold(0, c);
  hold(1, c + v3(0.5f, 0.0f, 0.0f));
  const uint64_t sand0 = sand();
  step(5);
  const uint64_t sand1 = sand();
  const int streaks_on = streaks;
  g.paused = true;
  step(5);
  const uint64_t sand2 = sand();
  g.paused = false;
  snprintf(buf, sizeof(buf), "la sabbia che corre nel vento (%d strisce): giocando si muove (%d), in pausa resta ferma (%d)", streaks_on, sand1 != sand0,
           sand2 == sand1);
  EXPECT(storm_on(g) && streaks_on > 0 && sand1 != sand0 && sand2 == sand1, buf);

  // e) The hash: the storm, a cobweb, a pull are in it.
  fresh(m1, 1, "0");
  const uint64_t h0 = game_state_hash(g);
  g.storm_next++;
  const uint64_t h1 = game_state_hash(g);
  g.storm_next--;
  Marker* wm = web_new(g, g.pl[0].pos + v3(2.0f, 0.0f, 0.0f), 1.2f, 360);
  const uint64_t h2 = game_state_hash(g);
  if (wm) wm->alive = false;
  g.pl[0].pull_x = 1.0f;
  const uint64_t h3 = game_state_hash(g);
  g.pl[0].pull_x = 0.0f;
  const uint64_t h4 = game_state_hash(g);
  EXPECT(h1 != h0 && h2 != h0 && h3 != h0 && h4 == h0, "nell'impronta della partita: la tempesta, le ragnatele e il risucchio");

  // f) Cobwebs: whoever walks in one with the feet on the ground goes at half speed; the monsters do not
  // feel them (a spider going to a hero who stands still, across a cobweb).
  float walked[2] = { 0.0f, 0.0f }, mon_went[2] = { 0.0f, 0.0f };
  for (int web = 0; web < 2; ++web) {
    fresh(m1, 2, "01");
    for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
    quiet();
    g.storm_next = 1 << 30;
    const Vec3 cw = bare_middle(8, 6);
    if (web) {
      web_new(g, cw + v3(0.0f, 0.0f, -4.0f), 2.5f, 600);
      web_new(g, cw + v3(-3.0f, 0.0f, 3.0f), 2.5f, 600);
    }
    hold(0, cw + v3(-1.5f, 0.0f, -4.0f));
    hold(1, cw + v3(-1.0f, 0.0f, 3.0f));
    const int km = monster_at(MO_RAGNO, cw + v3(-5.0f, 0.0f, 3.0f), false);
    const Vec3 a = g.pl[0].pos, am = km >= 0 ? g.mo[km].pos : a;
    g_pads[0].lx = 1.0f;
    for (int f = 0; f < 30; ++f) {
      for (int i = 0; i < 2; ++i) g.pl[i].hp = g.pl[i].hp_max;
      hold(1, cw + v3(-1.0f, 0.0f, 3.0f));
      step();
    }
    memset(g_pads, 0, sizeof(g_pads));
    walked[web] = dist2d(g.pl[0].pos, a);
    mon_went[web] = km >= 0 ? dist2d(g.mo[km].pos, am) : -1.0f;
  }
  snprintf(buf, sizeof(buf), "in mezzo secondo un eroe fa %.2f m, dentro una ragnatela %.2f m; un ragno %.2f m, attraverso una ragnatela %.2f m", (double)walked[0],
           (double)walked[1], (double)mon_went[0], (double)mon_went[1]);
  EXPECT(walked[0] > 1.0f && fabsf(walked[1] - 0.5f * walked[0]) < 0.1f * walked[0] && mon_went[0] > 0.5f && mon_went[1] == mon_went[0], buf);

  // g) The pull towards a point (pull_players, every frame): whoever is on the ground within r goes there at
  // that speed, never past it nor into a wall; whoever is farther stays.
  fresh(m1, 3, "012");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.storm_next = 1 << 30;
  const Vec3 cp = bare_middle(8, 6);
  cell_at(cp + v3(0.0f, 0.0f, 2.0f), C_WALL);
  hold(0, cp + v3(3.0f, 0.0f, 0.0f));
  hold(1, cp + v3(-5.0f, 0.0f, 0.0f));
  hold(2, cp + v3(0.0f, 0.0f, 3.5f));
  const Vec3 pp[3] = { g.pl[0].pos, g.pl[1].pos, g.pl[2].pos };
  float at30 = 0.0f;
  bool in_wall = false;
  for (int f = 0; f < 120; ++f) {
    pull_players(g, cp, 4.0f, 2.6f);
    for (int i = 0; i < 3; ++i) g.pl[i].hp = g.pl[i].hp_max;
    step();
    if (f == 29) at30 = dist2d(g.pl[0].pos, pp[0]);
    in_wall |= !level_body_ok(&g.L, g.pl[2].pos.x, g.pl[2].pos.z, 0.0f, PL_R - 0.02f, PL_STEP, BODY_WALK);
  }
  snprintf(buf, sizeof(buf), "risucchio a 2,6 m/s entro 4 m: chi sta a 3 m fa %.2f m in mezzo secondo e poi resta al centro (a %.2f m); chi sta a 5 m si "
           "sposta di %.2f m; chi ha un muro in mezzo si ferma contro il muro (a %.2f m, dentro: %d)", (double)at30, (double)dist2d(g.pl[0].pos, cp),
           (double)dist2d(g.pl[1].pos, pp[1]), (double)dist2d(g.pl[2].pos, cp), in_wall);
  EXPECT(fabsf(at30 - 1.3f) < 0.06f && dist2d(g.pl[0].pos, cp) < 0.05f && dist2d(g.pl[1].pos, pp[1]) < 0.01f && dist2d(g.pl[2].pos, cp) > 2.0f && !in_wall,
         buf);

  // h) The blow along a lane (lane_blow): whoever stands in the rectangle is hit once and pushed along it;
  // whoever is beside it, beyond its end or in the air is not.
  fresh(m1, 4, "0123");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.storm_next = 1 << 30;
  const Vec3 cl = bare_middle(8, 6);
  hold(0, cl + v3(3.0f, 0.0f, 0.3f));
  hold(1, cl + v3(3.0f, 0.0f, 1.5f));
  hold(2, cl + v3(3.0f, 0.0f, -0.3f));
  g.pl[2].pos.y = 1.0f;
  g.pl[2].grounded = false;
  hold(3, cl + v3(7.0f, 0.0f, 0.0f));
  float hp[4];
  for (int i = 0; i < 4; ++i) hp[i] = g.pl[i].hp;
  const int got = mon::lane_blow(g, cl, D_HALF_PI, 6.0f, 0.6f, 10.0f, 20.0f);
  snprintf(buf, sizeof(buf), "colpo lungo una corsia di 6 m verso est: colpiti %d; dentro %.0f di danno, spinto a %.1f m/s lungo la corsia; di lato %.0f, "
           "in aria %.0f, oltre la fine %.0f", got, (double)(hp[0] - g.pl[0].hp), (double)g.pl[0].kx, (double)(hp[1] - g.pl[1].hp),
           (double)(hp[2] - g.pl[2].hp), (double)(hp[3] - g.pl[3].hp));
  EXPECT(got == 1 && hp[0] - g.pl[0].hp == 10.0f && g.pl[0].kx > 15.0f && fabsf(g.pl[0].kz) < 0.01f && g.pl[1].hp == hp[1] && g.pl[2].hp == hp[2] &&
             g.pl[3].hp == hp[3],
         buf);

  // j) The bots in the wind: they lean into it and keep away from the edge of a ravine (a ravine across the
  // way, two cells downwind of a bot with nothing to do; eight seconds of wind).
  fresh(m1, 2, "01");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  const Vec3 cbz = bare_middle(8, 6);
  for (int dx = -8; dx <= 8; ++dx) cell_at(cbz + v3((float)dx, 0.0f, 2.0f), C_PIT);
  hold(0, cbz);
  hold(1, cbz + v3(3.0f, 0.0f, -2.0f));
  wind_now(0.0f);
  const int lives0 = g.pl[0].lives + g.pl[1].lives;
  float closest = 99.0f;
  for (int f = 0; f < 8 * 60; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 2);
    for (int i = 0; i < 2; ++i) g.pl[i].hp = g.pl[i].hp_max;
    game_update(g, pads);
    quiet();
    for (int i = 0; i < 2; ++i) closest = fminf(closest, cbz.z + 1.5f - g.pl[i].pos.z);
  }
  snprintf(buf, sizeof(buf), "due giocatori automatici nel vento che soffia verso un burrone: vite %d -> %d, al piu' vicino a %.2f m dall'orlo", lives0,
           g.pl[0].lives + g.pl[1].lives, (double)closest);
  EXPECT(g.pl[0].lives + g.pl[1].lives == lives0 && g.pl[0].alive && g.pl[1].alive && closest > PL_R, buf);

  // i) The boss with two bodies: Phobos down (the row's size), Deimos up in the sky; the change is a move
  // of the boss: while they are in the air nothing hits them, then Deimos is down (smaller) with the
  // shock wave where it falls, and the form is in the hash.
  fresh(mb, 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  g.pl[0].invuln = 1 << 20;
  Boss& b = g.boss;
  const bool start_ok = b.alive && b.type == BOSS_FOBOS_DEIMOS && b.form == marte::FORM_FOBOS && boss_r(g) == BOSSES[BOSS_FOBOS_DEIMOS].r &&
                        boss_h(g) == BOSSES[BOSS_FOBOS_DEIMOS].h && b.sky.y > 4.0f;
  const uint64_t hb0 = game_state_hash(g);
  const bool forced = boss_force_act(g, marte::FD_SWITCH);
  bool air_ok = true, wave = false;
  int frames = 0;
  for (; frames < 200 && b.act == marte::FD_SWITCH; ++frames) {
    if (b.under) air_ok &= boss_hurt(g, 100.0f) == 0.0f;
    step();
    for (int i = 0; i < MAX_MARKERS; ++i) wave |= g.mk[i].alive && g.mk[i].kind == MK_WAVE;
  }
  const bool end_ok = b.form == marte::FORM_DEIMOS && boss_r(g) < 1.0f && boss_h(g) < BOSSES[BOSS_FOBOS_DEIMOS].h && !b.under && dist2d(b.pos, b.aim) < 0.01f;
  const uint64_t hb_deimos = game_state_hash(g);
  b.form = marte::FORM_FOBOS;
  const uint64_t hb1 = game_state_hash(g);
  b.form = marte::FORM_DEIMOS;
  snprintf(buf, sizeof(buf), "Fobos e Deimos: all'inizio giu' Fobos (raggio %.1f), Deimos nel cielo a %.1f m (%d); il cambio (%d) dura %d fotogrammi, in aria "
           "niente li colpisce (%d), poi giu' Deimos (raggio %.1f, %d) con l'onda d'urto (%d)", (double)BOSSES[BOSS_FOBOS_DEIMOS].r, (double)b.sky.y,
           start_ok, forced, frames, air_ok, (double)boss_r(g), end_ok, wave);
  EXPECT(start_ok && forced && frames > 30 && frames < 120 && air_ok && end_ok && wave && hb1 != hb_deimos && hb0 != hb_deimos, buf);
}

// --- (0.9) the common mechanics of Venus (docs/pianeti/venere.md, the contract) -----------------------------

static int venere_map(int k) {    // the k-th map of Venus (3: the arena of the lava dragon)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_VENERE && k-- == 0) return i;
  return -1;
}

// The log while a test runs: how many lines, the longest, and the last one with `want` in it.
static int g_log_n, g_log_long;
static char g_log_want[64], g_log_hit[200], g_log_longest[200];
static void log_sink(const char* line) {
  g_log_n++;
  const int n = (int)strlen(line);
  if (n > g_log_long) {
    g_log_long = n;
    snprintf(g_log_longest, sizeof(g_log_longest), "%s", line);
  }
  if (g_log_want[0] && strstr(line, g_log_want)) snprintf(g_log_hit, sizeof(g_log_hit), "%s", line);
}
static void log_want(const char* s) {
  snprintf(g_log_want, sizeof(g_log_want), "%s", s);
  g_log_hit[0] = 0;
}

// How much hero i loses standing still at p for n frames (their health topped up first, nothing else hurting them).
static float burn_over(int i, Vec3 p, int n) {
  hold(i, p);
  g.pl[i].hp = g.pl[i].hp_max;
  g.pl[i].burn_cd = 0;
  const float hp0 = g.pl[i].hp;
  for (int f = 0; f < n; ++f) {
    hold(i, p);
    step();
  }
  return hp0 - g.pl[i].hp;
}

// How far hero i walks in n frames holding the stick towards +x from p (from standing still).
static float walk_from(int i, Vec3 p, int n) {
  hold(i, p);
  g.pl[i].hp = g.pl[i].hp_max;
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[i].lx = 1.0f;
  for (int f = 0; f < n; ++f) {
    g.pl[i].hp = g.pl[i].hp_max;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return g.pl[i].pos.x - p.x;
}

// The lava blobs of a frame of the view (what moves on the lava): where the first of them is drawn.
static bool blob_at(Vec3* out) {
  static Hud hud;
  FrameDesc fd{};
  view_build_frame(v, g, &fd, 640, 480, &hud);
  for (int k = 0; k < fd.nitems; ++k)
    if (fd.items[k].mesh == &M.lava_blob) {
      *out = fd.items[k].xf.p;
      return true;
    }
  return false;
}

TEST_CASE("14i) (0.9) Venere: lava, acido e crosta che bruciano, la lava che sale (calendario, riga della mappa), pozze, nuoto nella lava, boss che vola, "
          "insieme alle meccaniche di prima") {
  open_game(save_dir("venere"));
  game_init(g);                 // (it reads the maps)
  const int m1 = venere_map(0), m2 = venere_map(1), mb = venere_map(3);
  EXPECT(m1 >= 0 && m2 >= 0 && mb >= 0 && maps_is_boss(mb) && venere_map(4) < 0, "le quattro mappe di Venere sono nella campagna");
  g_log_n = g_log_long = 0;
  g_log_longest[0] = 0;
  plat_set_sink(log_sink);

  // a) The calendar of the lava that rises on Le Cupole: the first after half the period (12-22 s), then one every
  // 35 +- 5 s; 3 s of announcement, 8 of lava on the crust, 1 to cool down. Held at the start, out of the way.
  game_init(g);
  game_quick_start(g, m1, 1, "0");
  const int first = g.flood_next;
  const Vec3 home = g.pl[0].pos;
  int warn_at[3] = { -1, -1, -1 }, high_at[3] = { -1, -1, -1 }, cool_at[3] = { -1, -1, -1 }, calm_at[3] = { -1, -1, -1 }, n = 0, prev = FLOOD_NONE;
  bool msg_ok = true;
  for (int f = 1; f <= 6000 && n < 3; ++f) {
    hold(0, home);
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    quiet();
    if (g.flood == FLOOD_WARN && prev != FLOOD_WARN) {
      warn_at[n] = f;
      msg_ok &= !strcmp(g.msg, "LA LAVA SALE!") && !strcmp(g.msg2, "via dalla crosta che brilla");
    }
    if (g.flood == FLOOD_HIGH && prev != FLOOD_HIGH) high_at[n] = f;
    if (g.flood == FLOOD_COOL && prev != FLOOD_COOL) cool_at[n] = f;
    if (g.flood == FLOOD_NONE && prev == FLOOD_COOL) calm_at[n++] = f;
    prev = g.flood;
  }
  bool cal_ok = n >= 2 && first >= 12 * 60 && first <= 22 * 60 && warn_at[0] == first && msg_ok;
  for (int k = 0; k < n; ++k)
    cal_ok &= high_at[k] - warn_at[k] == FLOOD_WARN_FRAMES && cool_at[k] - high_at[k] == 8 * 60 && calm_at[k] - cool_at[k] == FLOOD_COOL_FRAMES;
  for (int k = 1; k < n; ++k) cal_ok &= warn_at[k] - warn_at[k - 1] >= 30 * 60 && warn_at[k] - warn_at[k - 1] <= 40 * 60;
  snprintf(buf, sizeof(buf), "Le Cupole: la prima piena dopo %d fotogrammi; annunci a %d, %d, crosta di lava da %d, %d, si raffredda a %d, %d, finita a %d, %d "
           "(\"%s\")", first, warn_at[0], warn_at[1], high_at[0], high_at[1], cool_at[0], cool_at[1], calm_at[0], calm_at[1], g_lastmsg);
  EXPECT(cal_ok, buf);
  // With another big message on the screen when the lava is due, the announcement waits for its end (as the storm).
  fresh(m1, 1, "0");
  show_msg(g, "MESSAGGIO DI PROVA", "", 0xFFFFFF, 2, 150);
  const int msg_len = g.msg_t;
  g.flood_next = 30;
  int warn_after = -1;
  bool kept = true;
  for (int f = 0; f < 400 && warn_after < 0; ++f) {
    hold(0, home);
    step();
    quiet();
    if (f < msg_len - 1) kept &= !strcmp(g.msg, "MESSAGGIO DI PROVA");
    if (g.flood == FLOOD_WARN) warn_after = f;
  }
  snprintf(buf, sizeof(buf), "un messaggio grande di %d fotogrammi con la lava dovuta mezzo secondo dopo: resta (%d), l'annuncio %d fotogrammi dopo (\"%s\")",
           msg_len, kept, warn_after, g.msg);
  EXPECT(kept && warn_after >= msg_len && warn_after <= msg_len + 30 && !strcmp(g.msg, "LA LAVA SALE!"), buf);
  // ...and a big message that comes during the announcement (a wave, the mini-boss...) waits for its end: the newest of
  // them, whole; with the fight over (the map won) it goes at once. The announcement is never covered.
  {
    fresh(m1, 1, "0");
    g.msg_t = 0;
    g.flood_next = 2;
    int warn_at = -1, lava_t = 0, covered = 0, shown_at = -1, shown_t = 0;
    for (int f = 0; f < 600 && shown_at < 0; ++f) {
      hold(0, home);
      if (warn_at >= 0 && f == warn_at + 10) show_msg(g, "PRIMO DI PROVA", "", 0xFFFFFF, 2, 90);
      if (warn_at >= 0 && f == warn_at + 60) show_msg(g, "MESSAGGIO DI PROVA", "sotto", 0xFFFFFF, 2, 90);
      step();
      quiet();
      if (warn_at < 0 && g.flood == FLOOD_WARN) warn_at = f;
      if (warn_at < 0 || g.msg_t <= 0) continue;
      if (!strcmp(g.msg, "LA LAVA SALE!")) lava_t++;
      else if (!strcmp(g.msg, "MESSAGGIO DI PROVA")) {
        shown_at = f - warn_at;
        shown_t = g.msg_t;
      } else {
        covered++;
      }
    }
    fresh(m1, 1, "0");
    g.msg_t = 0;
    g.flood_next = 2;
    for (int f = 0; f < 300 && g.flood != FLOOD_WARN; ++f) step();
    step(20);
    g.phase = PH_MAP_DONE;
    show_msg(g, "MAPPA DI PROVA", "", 0xFFFFFF, 2, 200);
    const bool at_once = !strcmp(g.msg, "MAPPA DI PROVA") && g.msg_t == 200;
    snprintf(buf, sizeof(buf), "un messaggio grande durante l'annuncio: l'annuncio resta intero (%d fotogrammi, coperto %d), poi il piu' nuovo (\"%s\" "
             "dopo %d fotogrammi, intero: %d); con la mappa vinta subito (%d)", lava_t, covered, shown_at >= 0 ? "MESSAGGIO DI PROVA" : "-", shown_at,
             shown_t, at_once);
    EXPECT(lava_t >= 169 && covered == 0 && shown_at >= 170 && shown_at <= 200 && shown_t >= 89 && at_once, buf);
  }
  // Where the lava does not rise nothing of it moves: the Earth, the Moon, Mars, the caldera of the dragon.
  bool none = true;
  char which[120] = "";
  const int calm_maps[4] = { 0, luna_map(0), marte_map(0), mb };
  for (int k = 0; k < 4; ++k) {
    fresh(calm_maps[k], 1, "0");
    bool calm = g.L.flood_every == 0 && g.flood_next == 0;
    for (int f = 0; f < 600; ++f) {
      g.pl[0].hp = g.pl[0].hp_max;
      step();
      calm &= g.flood == FLOOD_NONE && g.flood_next == 0 && g.flood_t == 0 && (calm_maps[k] == mb || g.pl[0].hot == HOT_NONE);   // (the dragon's bubbles burn)
    }
    if (!calm) snprintf(which, sizeof(which), " (non sulla mappa %d: piena %d, stato %d, prossima %d, eroe %d)", calm_maps[k], g.L.flood_every, g.flood,
                        g.flood_next, g.pl[0].hot);
    none &= calm;
  }
  snprintf(buf, sizeof(buf), "sulla Terra, sulla Luna, su Marte e nella caldera del drago la lava non sale da sola: il suo stato resta a zero%s", which);
  EXPECT(none, buf);

  // b) The "piena:" line of the maps, and the style's when there is none; the cells L A l.
  {
    static Level lv;
    char err[300], text[1200];
    const char* GRID = "    ######\n    #....#\n    #....#\n#####GG###\n#..LAl...#\n#........#\n#..,12,..#\n##########\n";
    struct Line { const char* head; bool ok; int every, len; };
    static const Line LINES[] = {
      { "mondo: venere\npiena: 30 5\n", true, 30, 5 },
      { "mondo: venere\npiena: no\n", true, 0, 0 },
      { "mondo: venere\n", true, 35, 8 },
      { "mondo: venere\nstile: vallis\n", true, 30, 8 },
      { "mondo: venere\nstile: maxwell\n", true, 50, 8 },
      { "mondo: venere\nstile: maat\n", true, 0, 0 },
      { "mondo: terra\n", true, 0, 0 },
      { "mondo: terra\npiena: 60 10\n", true, 60, 10 },
      { "mondo: venere\npiena: 10 5\n", false, 0, 0 },
      { "mondo: venere\npiena: 30 25\n", false, 0, 0 },
      { "mondo: venere\npiena: 20 10\n", false, 0, 0 },
      { "mondo: venere\npiena: spesso\n", false, 0, 0 },
    };
    bool lines_ok = true;
    char bad[400] = "";
    for (const Line& c : LINES) {
      snprintf(text, sizeof(text), "nome: prova\n%szona 1: %s 1\nzona 2: %s 1\n---\n%s", c.head, strstr(c.head, "terra") ? "scorpioni" : "salamandre",
               strstr(c.head, "terra") ? "scorpioni" : "salamandre", GRID);
      const bool ok = level_parse(&lv, text, err, sizeof(err));
      const bool right = c.ok ? ok && lv.flood_every == c.every && lv.flood_len == c.len && lv.hot_cells == 3 : !ok && strstr(err, "piena");
      if (!right && !bad[0]) snprintf(bad, sizeof(bad), " (sbagliata: %.60s-> %.300s)", c.head, ok ? "accettata" : err);
      lines_ok &= right;
    }
    int cx, cz;
    const bool cells = level_parse(&lv, "nome: prova\nmondo: venere\nzona 1: salamandre 1\nzona 2: salamandre 1\n---\n"
                                        "    ######\n    #....#\n    #....#\n#####GG###\n#..LAl...#\n#........#\n#..,12,..#\n##########\n",
                                   err, sizeof(err)) &&
                       level_cell(&lv, cell_center(&lv, 3, 4).x, cell_center(&lv, 3, 4).z, &cx, &cz) && lv.cell[4][3] == C_LAVA &&
                       lv.cell[4][4] == C_ACID && lv.cell[4][5] == C_CRUST && cell_hot(C_CRUST) && !cell_hot(C_FLOOR);
    snprintf(buf, sizeof(buf), "la riga \"piena: OGNI DURATA\" o \"piena: no\"; senza, quella dello stile (cupole 35 8, vallis 30 8, maxwell 50 8, maat e la "
             "Terra nessuna); valori fuori misura rifiutati; L lava, A acido, l crosta%s", bad);
    EXPECT(lines_ok && cells, buf);
  }

  // c) What burns, on a bare stretch of zone 1 of Le Cupole: the lava 20 a second, the acid 8 and half speed, the crust
  // only while the lava is up; the first burn as soon as the feet touch it, then one every quarter of a second; the
  // orange numbers that add up; no flash of invulnerability; the log when one starts and when one stops burning.
  fresh(m1, 2, "03");                 // Astro and Zolfo
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.flood_next = 0;
  const Vec3 c = bare_middle(8, 6);
  for (int dx = -6; dx <= -1; ++dx) cell_at(c + v3((float)dx, 0.0f, -3.0f), C_ACID);     // a strip of acid
  for (int dx = 1; dx <= 3; ++dx) cell_at(c + v3((float)dx, 0.0f, 0.0f), C_LAVA);        // lava
  for (int dx = 1; dx <= 3; ++dx) cell_at(c + v3((float)dx, 0.0f, 2.0f), C_CRUST);       // crust
  g.L.hot_cells = 12;
  const Vec3 lava_p = c + v3(2.0f, 0.0f, 0.0f), acid_p = c + v3(-4.0f, 0.0f, -3.0f), crust_p = c + v3(2.0f, 0.0f, 2.0f), floor_p = c + v3(-4.0f, 0.0f, 3.0f);
  hold(1, c + v3(-7.0f, 0.0f, 5.0f));
  log_want("giocatore 1 brucia:");
  memset(g.ft, 0, sizeof(g.ft));
  const float on_lava = burn_over(0, lava_p, 60);
  int shown = -1, flashes = 0;
  for (int k = 0; k < MAX_FLOATS; ++k)
    if (g.ft[k].alive && g.ft[k].rgb == BURN_RGB && g.ft[k].key == 400) shown = g.ft[k].value;
  flashes = g.pl[0].invuln;
  char started[200];
  snprintf(started, sizeof(started), "%s", g_log_hit);
  log_want("giocatore 1 non brucia piu'");
  const float on_floor = burn_over(0, floor_p, 30);
  char stopped[200];
  snprintf(stopped, sizeof(stopped), "%s", g_log_hit);
  const float on_acid = burn_over(0, acid_p, 60);
  const float on_crust = burn_over(0, crust_p, 60);
  snprintf(buf, sizeof(buf), "in un secondo: sulla lava %.1f di danno (i numeri arancioni dicono %d, lampi %d), sull'acido %.1f, sulla crosta fredda %.1f, sul "
           "terreno %.1f; nel registro \"%s\" e \"%s\"", (double)on_lava, shown, flashes, (double)on_acid, (double)on_crust, (double)on_floor, started, stopped);
  EXPECT(fabsf(on_lava - 20.0f) < 0.01f && shown == 20 && flashes == 0 && fabsf(on_acid - 8.0f) < 0.01f && on_crust == 0.0f && on_floor == 0.0f &&
             strstr(started, "giocatore 1 brucia: lava") &&
             strstr(stopped, "non brucia piu': 20 di danno"),
         buf);
  const float w_floor = walk_from(0, c + v3(-7.0f, 0.0f, 4.0f), 45), w_acid = walk_from(0, c + v3(-6.0f, 0.0f, -3.0f), 45);
  const float z_acid = walk_from(1, c + v3(-6.0f, 0.0f, -3.0f), 45);
  const float z_lava = burn_over(1, lava_p, 60) + burn_over(1, acid_p, 60);
  snprintf(buf, sizeof(buf), "in tre quarti di secondo: sul terreno %.2f m, sull'acido %.2f m (%.2f); Zolfo sull'acido %.2f m, e sulla lava e sull'acido non "
           "brucia (%.1f)", (double)w_floor, (double)w_acid, (double)(w_acid / w_floor), (double)z_acid, (double)z_lava);
  EXPECT(w_acid / w_floor > 0.4f && w_acid / w_floor < 0.6f && z_acid > 0.9f * w_floor * CHARS[CH_ZOLFO].speed / CHARS[CH_ASTRO].speed && z_lava == 0.0f,
         buf);
  // The shield stops one burn, INVINCIBILE all of them, in the air (a jump over the lava) none.
  g.pl[0].shield = true;
  const float shielded = burn_over(0, lava_p, 60);
  g.pl[0].pw_t[PW_INVINCIBLE] = 120;
  const float invincible = burn_over(0, lava_p, 60);
  g.pl[0].pw_t[PW_INVINCIBLE] = 0;
  hold(0, lava_p);
  g.pl[0].hp = g.pl[0].hp_max;
  g.pl[0].pos.y = 1.0f;
  g.pl[0].vy = 4.0f;
  g.pl[0].grounded = false;
  float hp_air = g.pl[0].hp;
  bool airborne = true;
  for (int f = 0; f < 200 && !g.pl[0].grounded; ++f) {
    step();
    airborne &= g.pl[0].grounded || g.pl[0].hp == hp_air;
  }
  const bool landed_burns = g.pl[0].grounded && (step(), g.pl[0].hp < hp_air);
  snprintf(buf, sizeof(buf), "con lo SCUDO %.1f in un secondo (una bruciatura fermata: lo scudo c'e' ancora %d), con INVINCIBILE %.1f; in aria sopra la "
           "lava niente (%d), toccando terra si' (%d)", (double)shielded, g.pl[0].shield, (double)invincible, airborne, landed_burns);
  EXPECT(fabsf(shielded - 15.0f) < 0.01f && invincible == 0.0f && airborne && landed_burns, buf);
  // Burnt down: the log says by what.
  log_want("giocatore 1 bruciato");
  hold(0, lava_p);
  g.pl[0].hp = 3.0f;
  g.pl[0].burn_cd = 0;
  step();
  snprintf(buf, sizeof(buf), "con 3 di vita sulla lava va giu' (\"%s\")", g_log_hit);
  EXPECT(!g.pl[0].alive && strstr(g_log_hit, "giocatore 1 bruciato: lava"), buf);

  // d) The lava that rises: on the crust nothing during the 3 s of the announcement (the time to step off), 20 a second
  // while it is up, nothing while it cools; a hero down on it, or in the air, does not burn; in a cobweb on the crust
  // they burn and go at half speed (not a quarter: the cobweb and the acid do not add up).
  fresh(m1, 2, "01");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.flood_next = 0;
  {
    const Vec3 cc = bare_middle(8, 6);
    for (int dx = 1; dx <= 3; ++dx) cell_at(cc + v3((float)dx, 0.0f, 2.0f), C_CRUST);
    for (int dx = -6; dx <= -1; ++dx) cell_at(cc + v3((float)dx, 0.0f, -3.0f), C_ACID);
    g.L.hot_cells = 9;
    const Vec3 cp = cc + v3(2.0f, 0.0f, 2.0f);
    hold(1, cc + v3(-7.0f, 0.0f, 5.0f));
    g.msg_t = 0;
    lava_rise(g, 120);
    const float warn = burn_over(0, cp, FLOOD_WARN_FRAMES);
    const float high = burn_over(0, cp, 60);
    const int during = g.flood;
    for (int f = 0; f < 60 && g.flood == FLOOD_HIGH; ++f) {
      hold(0, cc);
      step();
    }
    const float cool = burn_over(0, cp, 50);
    // Down on the crust while it is lava; in the air over it.
    g.msg_t = 0;
    lava_rise(g, 200);
    for (int f = 0; f < 600 && g.flood != FLOOD_HIGH; ++f) {
      hold(0, cc);
      hold(1, cc + v3(-7.0f, 0.0f, 5.0f));
      step();
    }
    kill_player(1);
    g.pl[1].pos = cp;
    const float hp_down = g.pl[1].hp;
    hold(0, cp + v3(0.0f, 0.0f, 0.0f));
    g.pl[0].pos.y = 2.0f;
    g.pl[0].grounded = false;
    g.pl[0].vy = 6.0f;
    g.pl[0].hp = g.pl[0].hp_max;
    const float hp_up = g.pl[0].hp;
    bool up_ok = true;
    for (int f = 0; f < 12; ++f) {
      step();
      up_ok &= g.pl[0].grounded || g.pl[0].hp == hp_up;
    }
    const bool down_ok = !g.pl[1].alive && g.pl[1].hp == hp_down && g.pl[1].hot == HOT_NONE;
    // A cobweb on the crust while it is lava; the cobweb on the acid.
    const float w_floor2 = walk_from(0, cc + v3(-7.0f, 0.0f, 4.0f), 45);
    web_new(g, cc + v3(-4.0f, 0.0f, -3.0f), 3.0f, 600);
    const float w_web_acid = walk_from(0, cc + v3(-6.0f, 0.0f, -3.0f), 45);
    web_new(g, cp, 1.5f, 600);
    const float web_crust = burn_over(0, cp, 60);
    snprintf(buf, sizeof(buf), "sulla crosta: durante l'annuncio %.1f (stato %d dopo), con la crosta di lava %.1f in un secondo, mentre si raffredda %.1f; a "
             "terra non brucia (%d), in aria nemmeno (%d); ragnatela sulla crosta di lava %.1f; ragnatela e acido insieme %.2f m contro %.2f (%.2f)",
             (double)warn, during, (double)high, (double)cool, down_ok, up_ok, (double)web_crust, (double)w_web_acid, (double)w_floor2,
             (double)(w_web_acid / w_floor2));
    EXPECT(warn == 0.0f && during == FLOOD_HIGH && fabsf(high - 20.0f) < 0.01f && cool == 0.0f && down_ok && up_ok && fabsf(web_crust - 20.0f) < 0.01f &&
               w_web_acid / w_floor2 > 0.4f && w_web_acid / w_floor2 < 0.6f,
           buf);
  }

  // e) Pushed, pulled, in the wind towards the lava: they stop at its edge (no push carries anybody onto it, push_burns);
  // thrown over it (player_launch, the way they go): no burn in the air, it burns whoever lands on it; the monsters of the
  // other planets never step on it, not even pushed, those of Venus walk on it.
  fresh(m1, 2, "01");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.flood_next = 0;
  {
    const Vec3 cc = bare_middle(8, 6);
    for (int dz = -5; dz <= 5; ++dz)
      for (int dx = 1; dx <= 2; ++dx) cell_at(cc + v3((float)dx, 0.0f, (float)dz), C_LAVA);     // a river of lava, two cells wide
    g.L.hot_cells = 22;
    // Pushed towards it (a strong hit's push), pulled towards it (Mars's pull): to its edge, not onto it; thrown over it
    // (player_launch): it burns after landing.
    hold(0, cc + v3(-0.4f, 0.0f, -3.0f));
    hold(1, cc + v3(-0.4f, 0.0f, 3.0f));
    push_player(g, 0, 14.0f, 0.0f, 10);
    for (int f = 0; f < 40; ++f) {
      pull_players(g, cc + v3(1.5f, 0.0f, 3.0f), 3.0f, 2.5f);
      step();
    }
    const bool pushed = g.pl[0].hot == HOT_LAVA || g.pl[0].hp < g.pl[0].hp_max, pulled = g.pl[1].hot == HOT_LAVA || g.pl[1].hp < g.pl[1].hp_max;
    const float push_x = g.pl[0].pos.x - cc.x, pull_x = g.pl[1].pos.x - cc.x;   // (the lava from 0.5)
    hold(0, cc + v3(-0.8f, 0.0f, 0.0f));
    g.pl[0].hp = g.pl[0].hp_max;
    player_launch(g, 0, 1.2f, 3.5f, 0.0f);
    bool air_free = true;
    int land_hot = -1;
    for (int f = 0; f < 120 && land_hot < 0; ++f) {
      step();
      if (!g.pl[0].grounded) air_free &= g.pl[0].hp == g.pl[0].hp_max;
      else land_hot = level_type_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    }
    // The wind of a storm (a line "tempesta:" can be put on any map): it pushes towards the lava, to its edge.
    g.L.storm_every = 40;
    g.L.storm_len = 8;
    hold(1, cc + v3(-0.5f, 0.0f, -4.0f));
    g.pl[1].hp = g.pl[1].hp_max;
    wind_now(D_HALF_PI);
    for (int f = 0; f < 120; ++f) {
      hold(0, cc + v3(-6.0f, 0.0f, 4.0f));
      step();
    }
    const bool windy = g.pl[1].hp < g.pl[1].hp_max;
    const float wind_x = g.pl[1].pos.x - cc.x;
    g.storm = STORM_NONE;
    g.storm_next = 0;
    g.L.storm_every = g.L.storm_len = 0;
    snprintf(buf, sizeof(buf), "spinto verso la lava si ferma al bordo (fino a %.2f, la lava da 0,5; brucia %d), risucchiato (%.2f, %d), col vento (%.2f, "
             "%d); lanciato sopra la lava non brucia in aria (%d) e atterra (casella %d)", (double)push_x, pushed, (double)pull_x, pulled, (double)wind_x,
             windy, air_free, land_hot);
    EXPECT(!pushed && !pulled && !windy && push_x > -0.1f && push_x < 0.5f && pull_x > -0.1f && pull_x < 0.5f && wind_x > 0.0f && wind_x < 0.5f &&
               air_free && land_hot == C_LAVA,
           buf);
    // A scorpion (the Earth) next to the lava, pushed hard towards it: it stays off; a salamander walks over it.
    quiet();
    hold(0, cc + v3(6.0f, 0.0f, 0.0f));
    hold(1, cc + v3(6.0f, 0.0f, 1.0f));
    const int ks = monster_at(MO_SCORPIONE, cc + v3(-0.5f, 0.0f, -2.0f), false);
    const int kv = monster_at(MO_SALAMANDRA, cc + v3(-5.0f, 0.0f, 3.0f), false);
    bool off = ks >= 0, crossed = false;
    if (ks >= 0 && kv >= 0) {
      g.mo[ks].kx = 25.0f;
      for (int f = 0; f < 240; ++f) {
        hold(0, cc + v3(6.0f, 0.0f, 0.0f));
        hold(1, cc + v3(6.0f, 0.0f, 1.0f));
        g.pl[0].hp = g.pl[0].hp_max;
        g.pl[1].hp = g.pl[1].hp_max;
        if (f < 30) g.mo[ks].kx = fmaxf(g.mo[ks].kx, 10.0f);
        step();
        if (g.mo[ks].alive) off &= !level_hot_at(&g.L, g.mo[ks].pos.x, g.mo[ks].pos.z);
        if (g.mo[kv].alive) crossed |= level_type_at(&g.L, g.mo[kv].pos.x, g.mo[kv].pos.z) == C_LAVA;
      }
    }
    snprintf(buf, sizeof(buf), "uno scorpione spinto verso la lava non ci entra (%d); una salamandra ci cammina sopra (%d)", off, crossed);
    EXPECT(ks >= 0 && kv >= 0 && off && crossed, buf);
  }

  // f) The pools: a drop of acid leaves a pool of acid where it lands (it burns as the acid and slows), a bubble of lava
  // a pool of lava (not on the lava, not down a hole); at most MAX_POOLS (the oldest gives way); the little cloud of
  // sulfur of a gnat burns also who is in the air, once it has puffed up. All in the hash.
  fresh(m1, 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.flood_next = 0;
  {
    const Vec3 cc = bare_middle(8, 6);
    hold(0, cc + v3(-6.0f, 0.0f, 5.0f));
    mon::lob(g, SK_ACID, -1, cc + v3(-3.0f, 1.0f, 0.0f), cc, 1.0f, 10.0f, 1.0f, 1.0f);
    int pools = 0, kind = -1, life = 0;
    float pr = 0.0f;
    for (int f = 0; f < 120 && pools == 0; ++f) {
      hold(0, cc + v3(-6.0f, 0.0f, 5.0f));
      step();
      for (int k = 0; k < MAX_MARKERS; ++k)
        if (g.mk[k].alive && g.mk[k].kind == MK_POOL) {
          pools++;
          kind = g.mk[k].pool;
          life = g.mk[k].life;
          pr = g.mk[k].r;
        }
    }
    const uint64_t h_pool = game_state_hash(g);
    const float in_pool = burn_over(0, cc, 60);
    snprintf(buf, sizeof(buf), "la goccia d'acido lascia %d pozza (tipo %d, raggio %.1f, %d fotogrammi): chi ci sta brucia %.1f in un secondo", pools, kind,
             (double)pr, life, (double)in_pool);
    EXPECT(pools == 1 && kind == POOL_ACID && pr == 1.0f && life == ACID_POOL_T && fabsf(in_pool - 8.0f) < 0.01f, buf);
    quiet();
    for (int k = 0; k < MAX_POOLS + 2; ++k) pool_new(g, cc + v3(-4.0f + 0.5f * (float)k, 0.0f, -3.0f), 0.4f, 600, POOL_LAVA);
    int alive = 0;
    for (int k = 0; k < MAX_MARKERS; ++k) alive += g.mk[k].alive && g.mk[k].kind == MK_POOL;
    cell_at(cc + v3(4.0f, 0.0f, 4.0f), C_PIT);
    const bool hole = pool_new(g, cc + v3(4.0f, 0.0f, 4.0f), 0.5f, 100, POOL_LAVA) == 0;
    EXPECT(alive == MAX_POOLS && hole, "al massimo MAX_POOLS pozze (le piu' vecchie lasciano il posto), nessuna in un buco");
    // The gnat's little cloud.
    quiet();
    const int kg = monster_at(MO_MOSCERINO, cc + v3(3.0f, 0.0f, -3.0f), false);
    if (kg >= 0) {
      g.mo[kg].pos = cc + v3(3.0f, 0.0f, -3.0f);
      damage_monster(g, kg, 1000.0f, 0, v3(0, 0, 0), 0.0f, false);
    }
    const Vec3 cloud = cc + v3(3.0f, 0.0f, -3.0f);
    int clouds = 0;
    for (int k = 0; k < MAX_MARKERS; ++k) clouds += g.mk[k].alive && g.mk[k].kind == MK_POOL && g.mk[k].pool == POOL_SULFUR;
    // In the air over it (2 m up): nothing while it puffs up, then it burns.
    Player& p = g.pl[0];
    float early = 0.0f, later = 0.0f;
    for (int f = 0; f < 50; ++f) {
      hold(0, cloud);
      p.pos.y = 2.0f;
      p.grounded = false;
      p.vy = 0.0f;
      const float hp0 = p.hp = p.hp_max;
      step();
      if (f < SULFUR_GROW - 2) early += hp0 - p.hp;
      else later += hp0 - p.hp;
    }
    snprintf(buf, sizeof(buf), "il moscerino che cade lascia %d nuvola di zolfo: chi ci vola dentro non brucia finche' si gonfia (%.1f), poi si' (%.1f)", clouds,
             (double)early, (double)later);
    EXPECT(kg >= 0 && clouds == 1 && early == 0.0f && later > 0.0f, buf);
    fresh(m1, 1, "0");
    const uint64_t h_none = game_state_hash(g);
    pool_new(g, g.pl[0].pos + v3(3.0f, 0.0f, 0.0f), 1.0f, 100, POOL_ACID);
    EXPECT(game_state_hash(g) != h_none && h_pool != h_none, "le pozze sono nell'impronta della partita");
    // A pool burns as far as it is drawn: in its last frames it shrinks away, and so does the circle that burns
    // (until the review of V1 the whole radius burned to the end, where nothing was drawn any more).
    {
      bool whole = false, edge_late = true, centre_late = false, cloud_whole = false, cloud_late = true;
      Marker* mp = pool_new(g, g.pl[0].pos + v3(-3.0f, 0.0f, 0.0f), 1.0f, 100, POOL_LAVA);
      Marker* ms = pool_new(g, g.pl[0].pos + v3(0.0f, 0.0f, 3.0f), 1.0f, 100, POOL_SULFUR);
      if (mp && ms) {
        const Vec3 edge = mp->pos + v3(0.8f, 0.0f, 0.0f);
        mp->t = 100 - POOL_FADE;
        whole = pools_at(g, edge, true) != 0;
        mp->t = 100 - POOL_FADE / 4;                     // a quarter of the radius left
        edge_late = pools_at(g, edge, true) != 0;
        centre_late = pools_at(g, mp->pos, true) != 0;
        ms->t = 100 - SULFUR_FADE;
        cloud_whole = pools_at(g, ms->pos + v3(0.8f, 0.5f, 0.0f), false) != 0;
        ms->t = 100 - SULFUR_FADE / 4;
        cloud_late = pools_at(g, ms->pos + v3(0.8f, 0.5f, 0.0f), false) != 0;
      }
      EXPECT(mp && ms && whole && !edge_late && centre_late && cloud_whole && !cloud_late,
             "una pozza brucia fin dove si vede: negli ultimi fotogrammi si ritira, e con lei il cerchio che brucia (anche la nuvola di zolfo)");
    }
  }

  // g) Swimming in the lava: a salamander on a lake of lava with its target far away dives (nothing reaches it), moves only
  // over the lava, and comes out at the shore near its target.
  fresh(m1, 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  g.flood_next = 0;
  {
    const Vec3 cc = bare_middle(9, 6);
    for (int dz = -1; dz <= 1; ++dz)
      for (int dx = -8; dx <= 3; ++dx) cell_at(cc + v3((float)dx, 0.0f, (float)dz), C_LAVA);   // a lake 12 x 3
    g.L.hot_cells = 36;
    const Vec3 hero = cc + v3(5.0f, 0.0f, 3.0f);
    hold(0, hero);
    const int ks = monster_at(MO_SALAMANDRA, cc + v3(-7.0f, 0.0f, 0.0f), false);
    bool dove = false, on_lava = true, came_out = false;
    float out_d = 99.0f;
    if (ks >= 0) {
      for (int f = 0; f < 600 && !came_out; ++f) {
        hold(0, hero);
        g.pl[0].hp = g.pl[0].hp_max;
        step();
        const Monster& m = g.mo[ks];
        if (m.under) {
          dove = true;
          on_lava &= mon::lava_under(g, m.pos);
        } else if (dove) {
          came_out = true;
          out_d = dist2d(m.pos, hero);
        }
      }
    }
    Vec3 shore;
    const bool shore_ok = mon::lava_shore(g, hero, &shore) && dist2d(shore, hero) < 4.5f && mon::lava_under(g, shore);
    snprintf(buf, sizeof(buf), "la salamandra si tuffa (%d), sotto resta sempre sulla lava (%d), esce (%d) a %.1f m dal suo bersaglio; la riva vicina all'eroe "
             "e' sulla lava (%d)", dove, on_lava, came_out, (double)out_d, shore_ok);
    EXPECT(ks >= 0 && dove && on_lava && came_out && out_d < 5.0f && shore_ok, buf);
  }

  // h) A boss that flies: from BOSS_ALOFT up nothing hits it, lower it is hit; how high it is is in the hash.
  fresh(mb, 1, "0");
  {
    Boss& b = g.boss;
    const bool there = b.alive && b.type == BOSS_DRAGO;
    boss_force_act(g, venere::DA_REST);
    boss_fly(g, 3.0f);
    const bool high_safe = b.under && boss_hurt(g, 10.0f) == 0.0f;
    const uint64_t h_high = game_state_hash(g);
    boss_fly(g, 1.0f);
    const bool low_hit = !b.under && boss_hurt(g, 10.0f) == 10.0f;
    const uint64_t h_low = game_state_hash(g);
    boss_fly(g, 0.0f);
    snprintf(buf, sizeof(buf), "il drago (%d): a 3 m in aria nessuno lo colpisce (%d), a 1 m si' (%d); l'altezza e' nell'impronta (%d)", there, high_safe, low_hit,
             h_high != h_low);
    EXPECT(there && high_safe && low_hit && h_high != h_low, buf);
  }

  // i) The view: the lava blobs move with the time of the game (Game::tick), not with the frames of the menus; the sky of
  // Venus is yellow and its warm veil lies over the world, the Earth keeps its blue sky.
  fresh(m1, 1, "0");
  {
    view_camera(v, g, CAM_CUT);
    for (int k = 0; k < 4; ++k) {               // the hero next to a stretch of lava of the map, in the framing
      bool found = false;
      for (int cz = 0; cz < g.L.H && !found; ++cz)
        for (int cx = 0; cx < g.L.W && !found; ++cx)
          if (g.L.cell[cz][cx] == C_LAVA && g.L.zone[cz][cx] == g.zone) {
            g.pl[0].pos = cell_center(&g.L, cx, cz);
            found = true;
          }
    }
    view_camera(v, g, CAM_CUT);
    Vec3 a, b2, c2;
    const bool got = blob_at(&a);
    g.ui_tick += 37;
    blob_at(&b2);
    g.tick += 37;
    blob_at(&c2);
    static Hud hud;
    FrameDesc fd{};
    view_build_frame(v, g, &fd, 640, 480, &hud);
    const uint32_t sky = fd.sky_top, veil = fd.haze_top;
    fresh(0, 1, "0");
    view_build_frame(v, g, &fd, 640, 480, &hud);
    snprintf(buf, sizeof(buf), "una macchia di lava (%d): con i fotogrammi dei menu resta dov'e' (%.3f m), col tempo della partita si muove (%.3f m); il cielo di "
             "Venere %06X con il velo %08X, quello della Terra %06X senza velo (%08X)", got, (double)dist2d(a, b2), (double)dist2d(a, c2), sky, veil, fd.sky_top,
             fd.haze_top);
    EXPECT(got && dist2d(a, b2) < 1e-4f && dist2d(a, c2) > 0.01f && sky == 0xD8962E && (veil >> 24) > 0 && fd.sky_top == 0x6FB8F0 && fd.haze_top == 0, buf);
  }

  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "le righe del registro di questa prova (%d) stanno entro 140 caratteri (la piu' lunga %d: \"%s\")", g_log_n, g_log_long,
           g_log_longest);
  EXPECT(g_log_n > 0 && g_log_long <= 140, buf);
}

// --- (0.10) the common mechanics of Mercury (docs/pianeti/mercurio.md, point 3 of the contract) -------

static int mercurio_map(int k) {   // the k-th map of Mercury (3: the arena of the messenger)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && k-- == 0) return i;
  return -1;
}

// The sun announced now from the side such that its light goes towards yaw (k: 0..7, 45 degrees each): the shade worked
// out as the announcement does (lee_cells and the perpetual shade). The flare after the usual announcement.
static void sun_now(int k) {
  sun_reset(g);
  g.sun_next = 1;
  for (int t = 0; t < 400 && g.sun != SUN_WARN; ++t) {
    g.msg_t = 0;
    g.msg_hold = 0;
    sun_update(g);
  }
  g.sun_yaw = (float)k * D_PI * 0.25f;
  uint8_t lee[LV_MAX_H][(LV_MAX_W + 7) / 8];
  lee_cells(&g.L, g.sun_yaw, SUN_SHADE, lee);
  for (int cz = 0; cz < LV_MAX_H; ++cz)
    for (int b = 0; b < (LV_MAX_W + 7) / 8; ++b) g.sun_shade[cz][b] = (uint8_t)(lee[cz][b] | g.L.night[cz][b]);
}

TEST_CASE("14j) (0.10) Mercurio: il sole (calendario, annuncio, vampata, ombra nelle 8 direzioni, ombra perenne, chi brucia e chi no), "
          "raggio, rimbalzi, lingua che tira, Lesto, spinte mai in una crepa") {
  open_game(save_dir("mercurio"));
  game_init(g);
  const int m1 = mercurio_map(0), m2 = mercurio_map(1), mb = mercurio_map(3);
  EXPECT(m1 >= 0 && m2 >= 0 && mb >= 0 && maps_is_boss(mb) && mercurio_map(4) < 0, "le quattro mappe di Mercurio sono nella campagna");
  g_log_n = g_log_long = 0;
  g_log_longest[0] = 0;
  plat_set_sink(log_sink);

  // a) The calendar of the sun on Le Rupi: the first after half the period (15-25 s), then one every 40 +- 5 s; 3 s of
  // announcement ("ARRIVA IL SOLE!", "all'ombra!" and its sound), 8 of flare.
  game_init(g);
  game_quick_start(g, m1, 1, "0");
  const int first = g.sun_next;
  const Vec3 home = g.pl[0].pos;
  int warn_at[3] = { -1, -1, -1 }, flare_at[3] = { -1, -1, -1 }, end_at[3] = { -1, -1, -1 }, n = 0, prev = SUN_NONE;
  bool msg_ok = true;
  for (int f = 1; f <= 9000 && n < 3; ++f) {
    hold(0, home);
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    quiet();
    if (g.sun == SUN_WARN && prev != SUN_WARN) {
      warn_at[n] = f;
      msg_ok &= !strcmp(g.msg, "ARRIVA IL SOLE!") && !strcmp(g.msg2, "all'ombra!");
    }
    if (g.sun == SUN_FLARE && prev != SUN_FLARE) flare_at[n] = f;
    if (g.sun == SUN_NONE && prev == SUN_FLARE) end_at[n++] = f;
    prev = g.sun;
  }
  bool cal = n == 3 && first >= 15 * 60 && first <= 25 * 60;
  for (int k = 0; k < 3 && cal; ++k) {
    cal &= flare_at[k] - warn_at[k] == SUN_WARN_FRAMES && end_at[k] - flare_at[k] == 8 * 60;
    if (k > 0) cal &= warn_at[k] - warn_at[k - 1] >= 35 * 60 - 2 && warn_at[k] - warn_at[k - 1] <= 45 * 60 + 2;
  }
  snprintf(buf, sizeof(buf), "Le Rupi: il primo sole dopo %d fotogrammi, annunci a %d %d %d, vampate a %d %d %d, finite a %d %d %d; messaggio %s",
           first, warn_at[0], warn_at[1], warn_at[2], flare_at[0], flare_at[1], flare_at[2], end_at[0], end_at[1], end_at[2], msg_ok ? "si'" : "NO");
  EXPECT(cal && msg_ok, buf);
  // The other maps: as their lines say; the arena none of its own; the other planets never.
  game_init(g);
  game_quick_start(g, m2, 1, "0");
  const bool l2 = g.L.sun_every == 30 && g.L.sun_len == 8 && g.L.night_cells > 0;
  game_init(g);
  game_quick_start(g, mb, 1, "0");
  const bool lb = g.L.sun_every == 0 && g.sun_next == 0 && g.L.nspires >= 4;
  bool others = true;
  for (int i = 0; i < maps_count(); ++i) {
    if (maps_world(i) == WORLD_MERCURIO) continue;
    game_init(g);
    game_quick_start(g, i, 1, "0");
    others &= g.L.sun_every == 0 && g.sun == SUN_NONE && g.sun_next == 0 && g.L.night_cells == 0 && (g.L.nspires == 0 || maps_world(i) == WORLD_URANO);
  }
  snprintf(buf, sizeof(buf), "Il Terminatore ogni 30 s per 8 con l'ombra perenne, Caloris senza sole suo e con le guglie: %s %s; altri pianeti mai %s",
           l2 ? "si'" : "NO", lb ? "si'" : "NO", others ? "si'" : "NO");
  EXPECT(l2 && lb && others, buf);
  // The line of a map: "sole: 50 6", "sole: no"; out of range refused.
  static Level lv;
  static char text[16384];
  char err[200];
  const char* t1 = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i)
    if (!strcmp(MAP_TEXTS[i].id, "mercurio1")) t1 = MAP_TEXTS[i].text;
  auto with_sun = [&](const char* line) {
    const char* at = t1 ? strstr(t1, "sole: 40 8") : 0;
    if (!at) return (const char*)"";
    snprintf(text, sizeof(text), "%.*s%s%s", (int)(at - t1), t1, line, at + strlen("sole: 40 8"));
    return (const char*)text;
  };
  const bool p1 = level_parse(&lv, with_sun("sole: 50 6"), err, sizeof(err)) && lv.sun_every == 50 && lv.sun_len == 6;
  const bool p2 = level_parse(&lv, with_sun("sole: no"), err, sizeof(err)) && lv.sun_every == 0 && lv.sun_len == 0;
  const bool p3 = !level_parse(&lv, with_sun("sole: 10 8"), err, sizeof(err)) && strstr(err, "sole");
  EXPECT(p1 && p2 && p3, "la riga \"sole:\" delle mappe: ogni quanto e per quanto, no, e i numeri fuori dai limiti rifiutati");

  // b) The shade: for each of the 8 directions, the cells up to 3 behind a wall away from the sun are in the shade, those
  // in front of it are not; in the flare whoever is in the sun burns 6 a second (also in the air), in the shade not,
  // Lesto never; the monsters never.
  fresh(m1, 2, "04");
  const Vec3 c = bare_middle(8, 8);
  cell_at(c, C_WALL);
  bool shade8 = true;
  for (int k = 0; k < 8; ++k) {
    sun_now(k);
    const Vec3 d = dir_yaw(g.sun_yaw);
    const Vec3 behind = c + d * 2.0f, before = c - d * 2.0f;
    shade8 &= sun_shade_at(g, behind.x, behind.z) && !sun_shade_at(g, before.x, before.z);
  }
  EXPECT(shade8, "l'ombra in tutte le 8 direzioni del sole: dietro il muro, dalla parte opposta al sole, si'; davanti no");
  sun_now(2);
  g.sun = SUN_FLARE;
  g.sun_t = 0;
  g.sun_len = 100000;
  const Vec3 d2 = dir_yaw(g.sun_yaw);
  const float sun_hit = burn_over(0, c - d2 * 3.0f, 120), shade_hit = burn_over(0, c + d2 * 1.5f, 120);
  const float lesto_hit = burn_over(1, c - d2 * 3.0f, 120);
  // In the air: a jump in the sun burns all the same.
  hold(0, c - d2 * 3.0f);
  g.pl[0].hp = g.pl[0].hp_max;
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[0].btn = 1u << PAD_R2;
  float air_hit = 0.0f;
  int air = 0;
  for (int f = 0; f < 40; ++f) {
    const float hp = g.pl[0].hp;
    step();
    if (!g.pl[0].grounded) {
      air++;
      air_hit += hp - g.pl[0].hp;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  const int mk = monster_at(MO_LUCERTOLA, c - d2 * 4.0f, false);
  const float mhp = g.mo[mk].hp;
  for (int f = 0; f < 120; ++f) step();
  snprintf(buf, sizeof(buf), "nella vampata, 2 s: al sole %.1f (6 al secondo), all'ombra %.1f, Lesto al sole %.1f, in aria (%d fotogrammi) %.1f; la "
           "lucertola al sole perde %.1f", (double)sun_hit, (double)shade_hit, (double)lesto_hit, air, (double)air_hit, (double)(mhp - g.mo[mk].hp));
  EXPECT(fabsf(sun_hit - 12.0f) < 1.5f && shade_hit == 0.0f && lesto_hit == 0.0f && air > 10 && air_hit > 0.5f && g.mo[mk].hp == mhp, buf);
  // The perpetual shade 'n' of Il Terminatore: in the shade from whichever side the sun comes.
  fresh(m2, 1, "0");
  int nx = -1, nz = -1;
  for (int cz = 0; cz < g.L.H && nx < 0; ++cz)
    for (int cx = 0; cx < g.L.W && nx < 0; ++cx)
      if (level_night(&g.L, cx, cz) && g.L.zone[cz][cx] == g.zone && g.L.cell[cz][cx] == C_FLOOR) { nx = cx; nz = cz; }
  bool night = nx >= 0;
  for (int k = 0; k < 8 && night; ++k) {
    sun_now(k);
    const Vec3 q = cell_center(&g.L, nx, nz);
    night &= sun_shade_at(g, q.x, q.z);
  }
  g.sun = SUN_FLARE;
  g.sun_len = 100000;
  const float night_hit = nx >= 0 ? burn_over(0, cell_center(&g.L, nx, nz), 120) : -1.0f;
  snprintf(buf, sizeof(buf), "l'ombra perenne (n) del Terminatore: all'ombra in tutte le 8 direzioni %s, 2 s nella vampata %.1f", night ? "si'" : "NO",
           (double)night_hit);
  EXPECT(night && night_hit == 0.0f, buf);
  // The view of the sun: every dark quad of the shade over a cell in the shade of the game (in the coordinates of the
  // world: cell_center), one layer when it is announced and three at the end of the announcement and in the flare (the
  // time of the game), the black sky whitened in the flare; without the sun none.
  fresh(m1, 1, "0");
  sun_now(3);
  view_camera(v, g, CAM_CUT);
  static Hud shud;
  FrameDesc sfd{};
  auto shade_items = [&]() {                     // (how many layers of the shade are pushed: their blocks)
    view_build_frame(v, g, &sfd, 640, 480, &shud);
    bool layer[3] = { false, false, false };
    for (int i = 0; i < sfd.nitems; ++i)
      for (int d = 0; d < 3; ++d)
        for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) layer[d] |= sfd.items[i].mesh == &v.sun_shade[d][k];
    return (int)layer[0] + (int)layer[1] + (int)layer[2];
  };
  g.sun_t = 0;
  const int warn0 = shade_items();
  const uint32_t sky0 = sfd.sky_top;
  g.sun_t = SUN_WARN_FRAMES - 1;
  const int warn1 = shade_items();
  g.sun = SUN_FLARE;
  g.sun_t = 0;
  const int flare = shade_items();
  const uint32_t sky1 = sfd.sky_top;
  const uint32_t core = level_style_info(g.L.style).air.shade;
  int quads = 0, astray = 0;
  for (int d = 0; d < 3; ++d)
    for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {
      const Mesh& m = v.sun_shade[d][k];
      for (int t = 0; t < m.nt; ++t) {
        const MeshTri& tri = m.t[t];
        if (((uint32_t)tri.r << 16 | (uint32_t)tri.g << 8 | (uint32_t)tri.bl) != core) continue;   // (the softer edges: 14o)
        const Vec3 q = (m.v[tri.a] + m.v[tri.b] + m.v[tri.c]) * (1.0f / 3.0f);
        quads++;
        astray += !sun_shade_at(g, q.x, q.z);
      }
    }
  sun_reset(g);
  const int none = shade_items();
  snprintf(buf, sizeof(buf), "la vista del sole: strati dell'ombra all'annuncio %d, alla fine dell'annuncio %d, nella vampata %d, senza sole %d; %d triangoli "
           "dell'ombra, %d fuori dall'ombra della partita; il cielo %06X, nella vampata %06X", warn0, warn1, flare, none, quads, astray, sky0, sky1);
  EXPECT(warn0 == 1 && warn1 == 3 && flare == 3 && none == 0 && quads > 100 && astray == 0 && sky1 != sky0, buf);

  // c) The hash: the sun counts while it is there (the same game with another moment of the flare is another game);
  // sun_flare in a flare lengthens it, from none it starts the announcement; the announcement waits for a big message.
  fresh(m1, 1, "0");
  sun_now(1);
  const uint64_t h1 = game_state_hash(g);
  g.sun_t++;
  const uint64_t h2 = game_state_hash(g);
  sun_reset(g);
  const uint64_t h3 = game_state_hash(g);
  g.sun_yaw = 1.0f;                            // no sun: what is left of the last one does not count
  const uint64_t h4 = game_state_hash(g);
  EXPECT(h1 != h2 && h3 == h4, "impronta: il sole conta mentre c'e'; senza sole quello che resta dell'ultimo no");
  sun_now(0);
  g.sun = SUN_FLARE;
  g.sun_t = 100;
  g.sun_len = 480;
  const bool more = sun_flare(g, 480) && g.sun_len >= 100 + 480;
  sun_reset(g);
  g.sun_next = 50 * 60;
  const bool now = sun_flare(g, 300);
  int waited = 0;
  show_msg(g, "PROVA", "", 0xFFFFFF, 2, 90);
  for (int f = 0; f < 400 && g.sun != SUN_WARN; ++f) {
    sun_update(g);
    if (g.msg_t > 0) g.msg_t--;
    waited++;
  }
  snprintf(buf, sizeof(buf), "sun_flare nella vampata la allunga (%d), senza sole la fa arrivare (dopo %d fotogrammi: aspetta il messaggio grande)", g.sun_len,
           waited);
  EXPECT(more && now && waited >= 90 && g.sun == SUN_WARN && g.sun_len >= 300, buf);

  // d) The beam (mon::beam_*): whoever is in its lane is hit and pushed along it, whoever stepped out of it not; a wall stops it.
  fresh(m1, 2, "00");
  const Vec3 b0 = bare_middle(8, 4);
  hold(0, b0 + v3(4.0f, 0.0f, 0.0f));
  hold(1, b0 + v3(4.0f, 0.0f, 1.2f));
  const float len = mon::beam_len(g, b0, D_HALF_PI, 10.0f, 0.9f);
  const int hit = mon::beam_blow(g, b0, D_HALF_PI, len, 0.3f, 10.0f, 3.0f);
  cell_at(b0 + v3(2.0f, 0.0f, 0.0f), C_WALL);
  const float len2 = mon::beam_len(g, b0, D_HALF_PI, 10.0f, 0.9f);
  snprintf(buf, sizeof(buf), "raggio: corsia di %.1f m, colpiti %d (chi era fuori no); con un muro a 2 m la corsia e' lunga %.1f", (double)len, hit, (double)len2);
  EXPECT(len > 9.0f && hit == 1 && len2 < 2.0f, buf);

  // e) The flyers that bounce (mon::bounce_move): pushed into a corner, never stuck; always inside the zone.
  fresh(m1, 1, "0");
  const Vec3 b1 = bare_middle(4, 4);
  const int sk = monster_at(MO_SCINTILLA, b1, false);
  Monster& sp = g.mo[sk];
  const ZoneDef& zd = g.L.zones[g.zone];
  sp.pos = v3(zd.wx0 + 0.6f, 0.0f, zd.wz0 + 0.6f);
  float dx = -0.7071f, dz = -0.7071f, moved = 0.0f;
  int outside = 0;
  for (int f = 0; f < 600; ++f) {
    const Vec3 p0 = sp.pos;
    mon::bounce_move(g, sp, &dx, &dz, 4.0f);
    moved += dist2d(p0, sp.pos);
    outside += level_zone_at(&g.L, sp.pos.x, sp.pos.z) != g.zone;
  }
  snprintf(buf, sizeof(buf), "una scintilla spinta in un angolo: %.0f m in 10 s, fuori dalla zona %d volte", (double)moved, outside);
  EXPECT(moved > 20.0f && outside == 0, buf);

  // f) The pull (pull_player): towards the point, never nearer than `stop`, never into a crack on the way.
  fresh(m1, 1, "0");
  const Vec3 b2 = bare_middle(6, 3);
  cell_at(b2 + v3(1.0f, 0.0f, 0.0f), C_PIT);
  hold(0, b2 + v3(3.0f, 0.0f, 0.0f));
  bool over = false;
  for (int f = 0; f < 120; ++f) {
    pull_player(g, 0, b2, 6.0f, 0.8f);
    step();
    over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
  }
  snprintf(buf, sizeof(buf), "tirato verso un punto oltre una crepa: si ferma a %.2f m dal punto, mai nella crepa %s", (double)(g.pl[0].pos.x - b2.x),
           over ? "NO" : "si'");
  EXPECT(!over && g.pl[0].pos.x - b2.x > 1.3f, buf);
  // A push never carries a hero into a crack on Mercury (on Mars into a ravine it does: a fall).
  hold(0, b2 + v3(2.0f, 0.0f, 0.0f));
  hurt_player(g, 0, 1.0f, b2 + v3(3.0f, 0.0f, 0.0f), 12.0f);
  over = false;
  for (int f = 0; f < 60; ++f) {
    step();
    over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
  }
  EXPECT(!over, "una spinta verso una crepa di Mercurio si ferma sul bordo");

  // g) Lesto: a burst of 4 drops of quicksilver (8 each, 7.5 m), the dash of 6 m through the monsters (60 each, nothing
  // hurts him while he dashes, never into a crack nor out of the zone); his cards: the drops bounce once, the dash 50%
  // longer, the silver trail that slows the monsters.
  fresh(m1, 1, "4");
  const Vec3 b3 = bare_middle(9, 4);
  hold(0, b3);
  Player& le = g.pl[0];
  EXPECT(le.ch == CH_LESTO && le.hp_max == 90.0f && CHARS[CH_LESTO].speed == 5.6f && CHARS[CH_LESTO].sp_range == 6.0f, "Lesto: 90 di vita, 5,6 m/s");
  le.aim_yaw = D_HALF_PI;
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[0].rx = 1.0f;
  g_pads[0].btn = 1u << PAD_R;
  int drops = 0;
  float drop_dmg = 0.0f, drop_left = 0.0f;
  for (int f = 0; f < 20; ++f) {
    step();
    for (int i = 0; i < MAX_SHOTS; ++i)
      if (g.sh[i].alive && g.sh[i].kind == SK_DROP && g.sh[i].life == 1) {
        drops++;
        drop_dmg = g.sh[i].dmg;
        drop_left = g.sh[i].left;
      }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "una raffica: %d gocce da %.0f, gittata %.1f m", drops, (double)drop_dmg, (double)drop_left);
  EXPECT(drops == 4 && drop_dmg == 8.0f && drop_left > 6.5f && drop_left <= 7.5f, buf);
  quiet();
  hold(0, b3 - v3(3.0f, 0.0f, 0.0f));
  const int k1 = monster_at(MO_LUCERTOLA, b3 - v3(1.0f, 0.0f, 0.0f), false), k2 = monster_at(MO_LUCERTOLA, b3 + v3(1.0f, 0.0f, 0.0f), false);
  const float hp1 = g.mo[k1].hp, hp2 = g.mo[k2].hp;
  le.charge = 1000.0f;
  le.aim_yaw = D_HALF_PI;
  g_pads[0].rx = 1.0f;
  g_pads[0].btn = 1u << PAD_L;
  step();
  memset(g_pads, 0, sizeof(g_pads));
  bool safe = true;
  for (int f = 0; f < 30; ++f) {
    if (le.leap_n > 0) safe &= !hurt_player(g, 0, 10.0f, le.pos, 0.0f);
    step();
  }
  const float dash = le.pos.x - (b3.x - 3.0f);
  snprintf(buf, sizeof(buf), "lo scatto: %.1f m, le due lucertole sulla strada perdono %.0f e %.0f, durante lo scatto nessun colpo %s", (double)dash,
           (double)(hp1 - g.mo[k1].hp), (double)(hp2 - g.mo[k2].hp), safe ? "si'" : "NO");
  EXPECT(dash > 5.5f && dash < 6.5f && hp1 - g.mo[k1].hp >= 59.0f && hp2 - g.mo[k2].hp >= 59.0f && safe, buf);
  // Towards a crack: it stops before it.
  quiet();
  hold(0, b3 - v3(3.0f, 0.0f, 0.0f));
  cell_at(b3 + v3(0.0f, 0.0f, 0.0f), C_PIT);
  cell_at(b3 + v3(0.0f, 0.0f, 1.0f), C_PIT);
  cell_at(b3 + v3(0.0f, 0.0f, -1.0f), C_PIT);
  le.charge = 1000.0f;
  g_pads[0].rx = 1.0f;
  g_pads[0].btn = 1u << PAD_L;
  step();
  memset(g_pads, 0, sizeof(g_pads));
  over = false;
  for (int f = 0; f < 30; ++f) {
    step();
    over |= level_hole_at(&g.L, le.pos.x, le.pos.z) || !le.alive;
  }
  EXPECT(!over, "lo scatto verso una crepa si ferma prima");
  // The cards.
  EXPECT(level_card(CH_LESTO, 3) == CA_GOCCE_RIMBALZO && level_card(CH_LESTO, 6) == CA_SCATTO_LUNGO && level_card(CH_LESTO, 9) == CA_SCIA_ARGENTO,
         "le carte di livello di Lesto: gocce a rimbalzo, scatto lungo, scia d'argento");
  le.cards |= card_bit(CA_SCATTO_LUNGO) | card_bit(CA_SCIA_ARGENTO) | card_bit(CA_GOCCE_RIMBALZO);
  EXPECT(pl_dash_len(le) == 9.0f, "SCATTO LUNGO: 9 m");
  fresh(m1, 1, "4");
  const Vec3 b4 = bare_middle(9, 4);
  g.pl[0].cards |= card_bit(CA_SCIA_ARGENTO) | card_bit(CA_GOCCE_RIMBALZO);
  hold(0, b4 - v3(3.0f, 0.0f, 0.0f));
  const int kt = monster_at(MO_GOLEM_FERRO, b4 + v3(0.5f, 0.0f, 0.0f), false);   // on the way of the dash: then on its trail
  g.pl[0].charge = 1000.0f;
  g.pl[0].aim_yaw = D_HALF_PI;
  g_pads[0].rx = 1.0f;                  // aiming along +x a moment, then the special
  for (int f = 0; f < 5; ++f) {
    hold(0, b4 - v3(3.0f, 0.0f, 0.0f));
    step();
  }
  g_pads[0].btn = 1u << PAD_L;
  step();
  memset(g_pads, 0, sizeof(g_pads));
  for (int f = 0; f < 30; ++f) step();
  int trails = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) trails += g.mk[i].alive && g.mk[i].kind == MK_TRAIL;
  for (int f = 0; f < 3; ++f) step();
  const bool slowed = kt >= 0 && g.mo[kt].alive && g.mo[kt].slow_t > 0 && g.mo[kt].slow_k <= TRAIL_SLOW;
  const float slow_k = kt >= 0 && g.mo[kt].slow_t > 0 ? g.mo[kt].slow_k : 1.0f;
  hold(0, b4 + v3(6.0f, 0.0f, 3.0f));
  g_pads[0].rx = -1.0f;
  g_pads[0].btn = 1u << PAD_R;
  int bounced = 0;
  for (int f = 0; f < 10; ++f) {
    step();
    for (int i = 0; i < MAX_SHOTS; ++i) bounced += g.sh[i].alive && g.sh[i].kind == SK_DROP && g.sh[i].bounce > 0 && g.sh[i].life == 1;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "SCIA D'ARGENTO: %d scie, il golem sulla scia rallentato (%.2f; golem %d, vita %.0f, a %.1f m dall'inizio della scia); "
           "GOCCE A RIMBALZO: %d gocce con un rimbalzo", trails, (double)slow_k, kt, kt >= 0 ? (double)g.mo[kt].hp : -1.0,
           kt >= 0 ? (double)(g.mo[kt].pos.x - (b4.x - 3.0f)) : -1.0, bounced);
  EXPECT(trails == 1 && slowed && bounced == 4, buf);
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "%d righe del registro, la piu' lunga di %d caratteri (al piu' 140): %s", g_log_n, g_log_long, g_log_longest);
  EXPECT(g_log_long <= 140, buf);
}

// (0.10, what the slices asked of the common files) The shadows in the frame drawn now: the cold ones of the cells 'n'
// (Models::shadow_night) and those of the usual tone of Mercury (shadow_tone[2]: StyleAir::dark_shadows), of every size.
static void count_shadows(int* night, int* usual) {
  static FrameDesc fd;
  fd = FrameDesc{};
  view_camera(v, g, CAM_CUT);
  view_build_frame(v, g, &fd, 640, 480, 0);
  *night = *usual = 0;
  for (int i = 0; i < fd.nitems; ++i)
    for (int k = 0; k < 4; ++k) {
      *night += fd.items[i].mesh == &M.shadow_night[k];
      *usual += fd.items[i].mesh == &M.shadow_tone[2][k];
    }
}

// The cell of floor of the current zone nearest to its middle whose 3 x 3 block is all of the perpetual shade (night) or
// all out of it; false if there is none.
static bool floor_block(bool night, int* ox, int* oz) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  float bd = 1e30f;
  for (int cz = zd.z0 + 1; cz < zd.z1; ++cz)
    for (int cx = zd.x0 + 1; cx < zd.x1; ++cx) {
      bool ok = true;
      for (int z = cz - 1; z <= cz + 1 && ok; ++z)
        for (int x = cx - 1; x <= cx + 1 && ok; ++x)
          ok = g.L.zone[z][x] == g.zone && g.L.cell[z][x] == C_FLOOR && level_night(&g.L, x, z) == night;
      const float d = dist2d(cell_center(&g.L, cx, cz), mid);
      if (ok && d < bd) {
        bd = d;
        *ox = cx;
        *oz = cz;
      }
    }
  return bd < 1e29f;
}

TEST_CASE("14k) (0.10, le richieste delle fette) l'ombra sotto gli eroi e i mostri sulle caselle n (la notte del Terminatore, blu) e' fredda, blu scuro; "
          "fuori dalle caselle n, e dove non ce ne sono, quella di sempre") {
  open_game(save_dir("mercurio"));
  game_init(g);
  const int m1 = mercurio_map(0), m2 = mercurio_map(1);
  int night[3] = { 0, 0, 0 }, usual[3] = { 0, 0, 0 }, nx = -1, nz = -1, dx = -1, dz = -1;
  fresh(m2, 1, "0");
  for (int z = 0; z < g.L.nzones && nx < 0; ++z) {   // (the zone with the night side)
    g.zone = z;
    if (!floor_block(true, &nx, &nz)) nx = -1;
  }
  const bool day = floor_block(false, &dx, &dz);
  if (nx >= 0) {
    hold(0, cell_center(&g.L, nx, nz));
    monster_at(MO_LUCERTOLA, cell_center(&g.L, nx, nz) + v3(0.0f, 0.0f, 1.0f), false);
    count_shadows(&night[0], &usual[0]);
  }
  quiet();
  if (day) {
    hold(0, cell_center(&g.L, dx, dz));
    monster_at(MO_LUCERTOLA, cell_center(&g.L, dx, dz) + v3(0.0f, 0.0f, 1.0f), false);
    count_shadows(&night[1], &usual[1]);
  }
  fresh(m1, 1, "0");                                // (Le Rupi: no cell 'n')
  count_shadows(&night[2], &usual[2]);
  snprintf(buf, sizeof(buf), "%s: eroe e lucertola sulla notte (%d,%d): ombre fredde %d; sul giorno (%d,%d): fredde %d, di sempre %d; %s: fredde %d, di sempre %d",
           maps_name(m2), nx, nz, night[0], dx, dz, night[1], usual[1], maps_name(m1), night[2], usual[2]);
  EXPECT(nx >= 0 && day && night[0] >= 2 && night[1] == 0 && usual[1] >= 2 && night[2] == 0 && usual[2] >= 1, buf);
}

TEST_CASE("14l) (0.10, le richieste delle fette) il pugno a razzo non colpisce chi e' stato lanciato in aria e non puo' ancora scansarsi (Player::tramp_t), "
          "come i colpi lungo le corsie di Mercurio e le fiamme di Venere; chi sta nella sua corsia si'") {
  open_game(save_dir("mercurio"));
  game_init(g);
  fresh(mercurio_map(0), 2, "00");
  const Vec3 b0 = bare_middle(8, 4);
  hold(0, b0 + v3(2.0f, 0.0f, 0.0f));
  hold(1, b0 + v3(4.0f, 0.0f, 0.0f));
  const float hp0 = g.pl[0].hp, hp1 = g.pl[1].hp;
  fist_new(g, -1, b0 + v3(0.0f, mercurio::FIST_Y, 0.0f), D_HALF_PI, 6.0f, mercurio::FIST_V, 10.0f);
  int fist = 0;
  for (int f = 0; f < 90; ++f) {
    g.pl[0].tramp_t = -10;                          // (just back on the ground from a throw: no control yet)
    hold(1, b0 + v3(4.0f, 0.0f, 0.0f));
    step();
    for (int i = 0; i < MAX_SHOTS; ++i) fist += g.sh[i].alive && g.sh[i].kind == SK_FIST;
  }
  g.pl[0].tramp_t = 0;
  snprintf(buf, sizeof(buf), "il pugno lungo la sua corsia (%d fotogrammi in volo): chi era stato lanciato in aria perde %.0f, chi stava nella corsia %.0f",
           fist, (double)(hp0 - g.pl[0].hp), (double)(hp1 - g.pl[1].hp));
  EXPECT(fist > 10 && g.pl[0].hp == hp0 && hp1 - g.pl[1].hp >= 19.0f, buf);
}

// (0.10, the review) Lesto (player 0) standing at p on what is there (a terrace, a block, the ground: his feet on its top;
// `air` metres up in a jump), his special full, pressing L towards yaw: how far he dashes (on the ground), his charge right
// after, the height he ends at.
static float dash_from(Vec3 p, float yaw, float air, float* charge, float* end_y) {
  Player& le = g.pl[0];
  memset(g_pads, 0, sizeof(g_pads));
  le.pos = v3(p.x, level_ground(&g.L, p.x, p.z, 5.0f, PL_STEP), p.z);
  le.vx = le.vz = le.kx = le.kz = le.vy = 0.0f;
  le.grounded = true;
  le.tramp_t = 0;
  le.leap_n = le.leap_t = 0;
  le.aiming = false;
  le.yaw = yaw;
  step();
  const Vec3 a = le.pos;
  if (air > 0.0f) {
    le.pos.y += air;
    le.grounded = false;
  }
  le.charge = 1000.0f;
  le.yaw = yaw;
  g_pads[0].btn = (uint16_t)(1u << PAD_L);
  step();
  memset(g_pads, 0, sizeof(g_pads));
  *charge = le.charge;
  for (int f = 0; f < 30; ++f) step();
  *end_y = le.pos.y;
  return dist2d(le.pos, a);
}

TEST_CASE("14m) (0.10, la revisione) lo scatto di Lesto parte anche dalle terrazze di Le Rupi e da un blocco c (scende come quando cammina), da terra e "
          "in un salto; contro un muro non parte e la carica resta") {
  open_game(save_dir("mercurio"));
  game_init(g);
  fresh(mercurio_map(0), 1, "4");
  // Every terrace cell of the first zone, the 8 directions: the longest dash from each (and whether it ends on the ground);
  // every dash at least half a metre, or none with the charge kept.
  int terraces = 0, off_ok = 0, wasted = 0, kept = 0, tries = 0;
  float shortest_best = 99.0f;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (g.L.cell[cz][cx] != C_PLATFORM || g.L.zone[cz][cx] != g.zone) continue;
      terraces++;
      float best = 0.0f, best_y = 1.0f;
      for (int k = 0; k < 8; ++k) {
        float ch, y;
        const float d = dash_from(cell_center(&g.L, cx, cz), (float)k * D_PI * 0.25f, 0.0f, &ch, &y);
        tries++;
        if (d < 0.05f && ch >= 999.0f) kept++;
        else if (d < 0.5f || ch > 0.0f) wasted++;
        if (d > best) { best = d; best_y = y; }
      }
      shortest_best = fminf(shortest_best, best);
      off_ok += best >= 5.0f && best_y < 0.01f;
    }
  snprintf(buf, sizeof(buf), "%s: %d caselle di terrazza nella prima zona, da ognuna lo scatto piu' lungo almeno %.1f m (fino a terra da %d); su %d "
           "scatti %d non partiti con la carica intera, %d sprecati (sotto mezzo metro o con la carica rimasta a meta')", g.L.name, terraces,
           (double)shortest_best, off_ok, tries, kept, wasted);
  EXPECT(terraces >= 4 && off_ok == terraces && kept > 0 && wasted == 0, buf);
  // On bare ground: from a block 'c' (1 m), from the ground, in a jump; against a wall right ahead.
  quiet();
  const Vec3 b = bare_middle(9, 4);
  const Vec3 blk = b - v3(4.0f, 0.0f, 0.0f);
  cell_at(blk, C_CRATE);
  float ch_blk, y_blk, ch_gnd, y_gnd, ch_air, y_air, ch_wall, y_wall;
  const float d_blk = dash_from(blk, D_HALF_PI, 0.0f, &ch_blk, &y_blk);
  cell_at(blk, C_FLOOR);
  const float d_gnd = dash_from(blk, D_HALF_PI, 0.0f, &ch_gnd, &y_gnd);
  const float d_air = dash_from(blk, D_HALF_PI, 1.0f, &ch_air, &y_air);
  cell_at(blk + v3(1.0f, 0.0f, 0.0f), C_WALL);
  const float d_wall = dash_from(blk, D_HALF_PI, 0.0f, &ch_wall, &y_wall);
  cell_at(blk + v3(1.0f, 0.0f, 0.0f), C_FLOOR);
  snprintf(buf, sizeof(buf), "da un blocco c alto 1 m: %.1f m (finisce a %.1f m da terra, carica %.0f); da terra %.1f m; in un salto %.1f m (a %.1f m); con "
           "un muro davanti %.1f m e la carica %.0f", (double)d_blk, (double)y_blk, (double)ch_blk, (double)d_gnd, (double)d_air, (double)y_air,
           (double)d_wall, (double)ch_wall);
  EXPECT(d_blk > 5.5f && d_blk < 6.5f && y_blk < 0.01f && ch_blk == 0.0f && d_gnd > 5.5f && d_gnd < 6.5f && d_air > 5.5f && y_air < 0.01f && d_wall < 0.05f &&
             ch_wall >= 999.0f, buf);
}

TEST_CASE("14n) (0.10, la revisione) i giocatori automatici vanno all'ombra di adesso: rotta la cassa che la faceva, con il sole di nuovo dalla stessa "
          "parte non restano dove era la sua ombra (come con il percorso rifatto da capo)") {
  open_game(save_dir("mercurio"));
  game_init(g);
  fresh(mercurio_map(0), 1, "0");
  for (int f = 0; f < 400 && g.phase != PH_FIGHT; ++f) step();
  quiet();
  const Vec3 c = bare_middle(8, 6);
  int d = -1, cx = 0, cz = 0;                        // a crate of the map moved to c
  for (int i = 0; i < g.L.ndyn && d < 0; ++i)
    if (g.L.dyn[i].type == C_BREAK && !g.L.dyn[i].capsule) d = i;
  if (d >= 0 && level_cell(&g.L, c.x, c.z, &cx, &cz)) {
    if (g.L.dyn_at[g.L.dyn[d].cz][g.L.dyn[d].cx] == d) {
      g.L.dyn_at[g.L.dyn[d].cz][g.L.dyn[d].cx] = -1;
      g.L.cell[g.L.dyn[d].cz][g.L.dyn[d].cx] = C_FLOOR;
    }
    g.L.cell[cz][cx] = C_BREAK;
    g.L.dyn_at[cz][cx] = (int16_t)d;
    g.L.dyn[d].cx = (int16_t)cx;
    g.L.dyn[d].cz = (int16_t)cz;
    g.L.dyn[d].zone = (uint8_t)g.zone;
  }
  cell_at(c + v3(0.0f, 0.0f, 2.0f), C_WALL);          // (the shade of a wall 2 m south of the crate: near)
  // Twice: with the field the bot built in the sun before (the crate standing), and with its field built from scratch.
  float burnt[2] = { 0.0f, 0.0f }, moved[2] = { 0.0f, 0.0f };
  bool shaded_before = false, shaded_after = true;
  const Vec3 behind = c + v3(1.5f, 0.0f, 0.0f);       // (the light goes east: behind the crate, in its shade)
  for (int pass = 0; pass < 2 && d >= 0; ++pass) {
    g.L.dyn[d].hp = CRATE_HP;
    sun_now(2);
    shaded_before = sun_shade_at(g, behind.x, behind.z);
    g.sun = SUN_FLARE;
    g.sun_t = 0;
    g.sun_len = 100000;
    hold(0, g.L.zones[g.zone].start[0]);
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 1);                         // (the bot in the sun: its field of the shade, the crate standing)
    g.L.dyn[d].hp = 0.0f;                              // the crate broken; another sun from the same side
    sun_now(2);
    shaded_after = sun_shade_at(g, behind.x, behind.z);
    g.sun = SUN_FLARE;
    g.sun_t = 0;
    g.sun_len = 100000;
    if (pass == 1) g.session.sun_field_ok = false;
    hold(0, behind);
    g.pl[0].hp = g.pl[0].hp_max;
    for (int f = 0; f < 180; ++f) {
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 1);
      const float hp = g.pl[0].hp;
      g.sun_t = 10;
      game_update(g, pads);
      burnt[pass] += hp - g.pl[0].hp;
      g.pl[0].hp = g.pl[0].hp_max;
      g.pl[0].alive = true;
    }
    moved[pass] = dist2d(g.pl[0].pos, behind);
  }
  sun_reset(g);
  snprintf(buf, sizeof(buf), "%s: il giocatore automatico dov'era l'ombra della cassa (all'ombra prima %s, rotta la cassa %s), 3 s di vampata: con il "
           "percorso di prima brucia %.1f e si sposta di %.1f m, con quello rifatto da capo %.1f e %.1f m", g.L.name, shaded_before ? "si'" : "NO",
           shaded_after ? "ancora all'ombra" : "al sole", (double)burnt[0], (double)moved[0], (double)burnt[1], (double)moved[1]);
  EXPECT(d >= 0 && shaded_before && !shaded_after && burnt[0] <= burnt[1] + 0.01f && burnt[0] < 6.0f && moved[0] > 0.5f, buf);
}

// (0.10, the review) The shade of the sun drawn now (View::sun_shade): every triangle of it, the softer edge too, by the cell
// of its middle; how many lie out of the shade of the game (astray) and how many cells of the shade where one stands have
// none (missing; the cells 'n' out of the lee of a wall are the floor of the night).
static void shade_drawn(int* astray, int* missing) {
  static uint8_t drawn[LV_MAX_H][LV_MAX_W];
  memset(drawn, 0, sizeof(drawn));
  for (int d = 0; d < 3; ++d)
    for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {
      const Mesh& m = v.sun_shade[d][k];
      for (int t = 0; t < m.nt; ++t) {
        const Vec3 q = (m.v[m.t[t].a] + m.v[m.t[t].b] + m.v[m.t[t].c]) * (1.0f / 3.0f);
        int cx, cz;
        if (!level_cell(&g.L, q.x, q.z, &cx, &cz) || !sun_shade_at(g, q.x, q.z)) (*astray)++;
        else drawn[cz][cx] = 1;
      }
    }
  uint8_t lee[LV_MAX_H][(LV_MAX_W + 7) / 8];
  lee_cells(&g.L, g.sun_yaw, SUN_SHADE, lee);
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      const Vec3 q = cell_center(&g.L, cx, cz);
      if (!sun_shade_at(g, q.x, q.z) || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
      if (level_night(&g.L, cx, cz) && !((lee[cz][cx >> 3] >> (cx & 7)) & 1u)) continue;
      *missing += !drawn[cz][cx];
    }
}

TEST_CASE("14o) (0.10, la revisione) quello che si vede e' quello che protegge: l'ombra del sole disegnata su ogni casella all'ombra dove si sta (anche "
          "sulle casse rotte e sulle bobine abbattute), e mai fuori, nemmeno il suo bordo morbido; la notte del Terminatore disegnata come notte anche "
          "accanto alle crepe") {
  open_game(save_dir("mercurio"));
  game_init(g);
  static Hud hud;
  int maps = 0, astray = 0, missing = 0, rubble = 0;
  for (int k = 0; k < 4; ++k) {
    fresh(mercurio_map(k), 1, "0");
    for (int i = 0; i < g.L.ndyn; ++i)                    // every crate broken and every coil down (late in a zone)
      if (g.L.dyn[i].type == C_BREAK || g.L.dyn[i].type == C_TARGET) {
        g.L.dyn[i].hp = 0.0f;
        rubble++;
      }
    view_camera(v, g, CAM_CUT);
    for (int dir = 0; dir < 8; ++dir) {
      sun_now(dir);
      g.sun = SUN_FLARE;
      g.sun_t = 0;
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 640, 480, &hud);
      shade_drawn(&astray, &missing);
    }
    sun_reset(g);
    maps++;
  }
  // The night of the Terminator: the ground under the middle of every cell 'n' (the triangle of the floor that has it) in
  // the colour of the night, by the cracks too.
  fresh(mercurio_map(1), 1, "0");
  FrameDesc nfd{};
  view_build_frame(v, g, &nfd, 640, 480, &hud);
  const uint32_t night = style_night(g.L.style);
  int nights = 0, by_crack = 0, wrong = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (!level_night(&g.L, cx, cz)) continue;
      nights++;
      bool crack = false;
      for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) crack |= cx + dx >= 0 && cz + dz >= 0 && cx + dx < g.L.W && cz + dz < g.L.H && g.L.cell[cz + dz][cx + dx] == C_PIT;
      by_crack += crack;
      const Vec3 p = cell_center(&g.L, cx, cz);
      uint32_t col = 0xFFFFFFFFu;
      for (int i = 0; i < v.lm.nchunks && col == 0xFFFFFFFFu; ++i) {
        const Mesh& m = v.lm.chunk[i];
        for (int t = 0; t < m.nt && col == 0xFFFFFFFFu; ++t) {
          const MeshTri& tri = m.t[t];
          const Vec3 a = m.v[tri.a], b = m.v[tri.b], c = m.v[tri.c];
          if (fabsf(a.y) > 0.005f || fabsf(b.y) > 0.005f || fabsf(c.y) > 0.005f) continue;   // (the floor: not what lies on it)
          const float d0 = (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x), d1 = (c.x - b.x) * (p.z - b.z) - (c.z - b.z) * (p.x - b.x);
          const float d2 = (a.x - c.x) * (p.z - c.z) - (a.z - c.z) * (p.x - c.x);
          if ((d0 >= 0.0f && d1 >= 0.0f && d2 >= 0.0f) || (d0 <= 0.0f && d1 <= 0.0f && d2 <= 0.0f)) col = (uint32_t)tri.r << 16 | (uint32_t)tri.g << 8 | tri.bl;
        }
      }
      wrong += col != night;
    }
  snprintf(buf, sizeof(buf), "le %d mappe di Mercurio, %d tra casse e bobine a terra, il sole da 8 parti: triangoli dell'ombra fuori dall'ombra della partita %d, "
           "caselle all'ombra dove si sta senza ombra disegnata %d; %s: %d caselle n (%d accanto a una crepa), %d con il terreno di un altro colore",
           maps, rubble, astray, missing, g.L.name, nights, by_crack, wrong);
  EXPECT(maps == 4 && rubble > 10 && astray == 0 && missing == 0 && nights > 500 && by_crack > 50 && wrong == 0, buf);
}

TEST_CASE("14p) (0.10, la revisione) il sole su una mappa fatta a mano con lo stile di un altro pianeta (\"sole: 40 8\" sulla Terra): l'ombra si vede, "
          "blu scuro dal colore del suo terreno, e il cielo si sbianca") {
  open_game(save_dir("mercurio"));
  game_init(g);
  static Level lv;
  char err[200] = "";
  const char* text =
      "nome: Prova\nmondo: terra\nstile: piramidi\nsole: 40 8\nzona 1: scorpioni 2\n---\n"
      "############\n#m.........#\n#..##......#\n#..........#\n#.....o....#\n#..........#\n#..12......#\n#..34......#\n#..........#\n"
      "############\n";
  const bool parsed = level_parse(&lv, text, err, sizeof(err)) && lv.sun_every == 40 && lv.sun_len == 8;
  // The first map of the Earth with the sun on, as such a map has it: a wall in the middle, the light going east.
  fresh(0, 1, "0");
  const Vec3 c = bare_middle(8, 6);
  cell_at(c, C_WALL);
  static Hud hud;
  view_camera(v, g, CAM_CUT);
  FrameDesc fd{};
  view_build_frame(v, g, &fd, 640, 480, &hud);
  const uint32_t sky0 = fd.sky_top;
  sun_now(2);
  g.sun = SUN_FLARE;
  g.sun_t = 0;
  fd = FrameDesc{};
  view_build_frame(v, g, &fd, 640, 480, &hud);
  const uint32_t core = style_shade(g.L.style), floor_rgb = style_shade_soft(g.L.style);
  int tris = 0, cores = 0;
  for (int d = 0; d < 3; ++d)
    for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {
      const Mesh& m = v.sun_shade[d][k];
      tris += m.nt;
      for (int t = 0; t < m.nt; ++t) cores += ((uint32_t)m.t[t].r << 16 | (uint32_t)m.t[t].g << 8 | m.t[t].bl) == core;
    }
  const bool behind = sun_shade_at(g, c.x + 1.5f, c.z);
  g.msg_t = 0;
  shot("sole_terra_vampata");
  sun_reset(g);
  snprintf(buf, sizeof(buf), "la riga sole: su uno stile della Terra %s (%s); %s nella vampata: %d triangoli dell'ombra (%d del colore %06X, l'orlo %06X), "
           "dietro il muro all'ombra %s; il cielo %06X, nella vampata %06X", parsed ? "accettata" : "RIFIUTATA", err, g.L.name, tris, cores, core, floor_rgb,
           behind ? "si'" : "NO", sky0, fd.sky_top);
  EXPECT(parsed && behind && tris > 0 && cores > 0 && core != 0 && fd.sky_top != sky0, buf);
}

TEST_CASE("14q) (0.10, la revisione) l'ombra del sole a blocchi di 8 x 8 caselle, come la geometria fissa: i blocchi fuori dall'inquadratura non entrano "
          "nel disegno (prima era una sola maglia per strato su tutta la mappa, sempre intera)") {
  open_game(save_dir("mercurio"));
  game_init(g);
  static Hud hud;
  int total = 0, in = 0, blocks = 0, pushed = 0;
  float widest = 0.0f;
  for (int k = 0; k < 3; ++k) {
    fresh(mercurio_map(k), 1, "0");
    view_camera(v, g, CAM_CUT);
    for (int dir = 0; dir < 8; ++dir) {
      sun_now(dir);
      g.sun = SUN_FLARE;
      g.sun_t = 0;
      FrameDesc fd{};
      view_build_frame(v, g, &fd, 320, 240, &hud);
      Plane fr[5];
      frustum_planes(fd.cam.vp, fd.cam.znear, fr);
      for (int d = 0; d < 3; ++d)
        for (int c = 0; c < VIEW_SUN_CHUNKS; ++c) {
          const Mesh& m = v.sun_shade[d][c];
          if (!m.nt) continue;
          blocks++;
          total += m.nt;
          widest = fmaxf(widest, m.radius);
          if (!sphere_outside(fr, m.center, m.radius)) in += m.nt;
        }
      for (int i = 0; i < fd.nitems; ++i)
        pushed += (const char*)fd.items[i].mesh >= (const char*)&v.sun_shade && (const char*)fd.items[i].mesh < (const char*)(&v.sun_shade + 1);
    }
    sun_reset(g);
  }
  snprintf(buf, sizeof(buf), "le prime tre mappe di Mercurio, il sole da 8 parti: %d blocchi dell'ombra (tutti spinti: %d), il piu' largo con un raggio di %.1f m; "
           "dei loro %d triangoli ne entrano nel disegno %d (%.0f%%)", blocks, pushed, (double)widest, total, in, 100.0 * (double)in / (double)(total ? total : 1));
  EXPECT(blocks > 24 * 3 && pushed == blocks && widest < 6.0f && in < total, buf);
}

// --- (0.11) Jupiter: the common mechanics of the contract (docs/pianeti/giove.md) --------------------------------------------

static int giove_map(int k) {      // the k-th map of Jupiter (3: the arena of the Great Red Spot)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_GIOVE && k-- == 0) return i;
  return -1;
}

// A gust announced now, pushing towards yaw k * 45 degrees (k: 0..7), lasting as long as the test wants: its lee worked out as
// the announcement does (lee_cells, STORM_LEE). gust_blow: the wind already blowing.
static void gust_now(int k) {
  gust_reset(g);
  g.gust = GUST_WARN;
  g.gust_t = 0;
  g.gust_len = 100000;
  g.gust_yaw = (float)k * D_PI * 0.25f;
  lee_cells(&g.L, g.gust_yaw, STORM_LEE, g.gust_lee);
}
static void gust_blow(int k) {
  gust_now(k);
  g.gust = GUST_BLOW;
}

// Whoever has fallen into the void, from the log (plat_set_sink).
static int g_void_falls;
static char g_void_line[200];
static void void_sink(const char* line) {
  if (!strstr(line, "caduto nel vuoto")) return;
  g_void_falls++;
  snprintf(g_void_line, sizeof(g_void_line), "%s", line);
}

// Ground where a hero lands safely: their body on cells one stands on, no hole within half a metre, in the zone.
static bool safe_ground(Vec3 p) {
  return level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT) && !level_pit_near(&g.L, p.x, p.z, PL_R + 0.45f) &&
         level_zone_at(&g.L, p.x, p.z) == g.zone && level_draft_at(&g.L, p.x, p.z) < 0;
}

// The first updraft of the current zone (-1: none).
static int zone_draft(void) {
  for (int k = 0; k < g.L.ndrafts; ++k)
    if (g.L.drafts[k].zone == g.zone) return k;
  return -1;
}

TEST_CASE("14r) (0.11) Giove: le raffiche (calendario, annuncio, spinta, riparo nelle 8 direzioni, chi non e' spinto, impronta, la richiesta del boss, "
          "i messaggi grandi, la vista), il vuoto delle nubi, il nuoto, la carica, il fulmine che salta, l'occhio") {
  open_game(save_dir("giove"));
  game_init(g);
  const int m1 = giove_map(0), m2 = giove_map(1), m3 = giove_map(2), mb = giove_map(3);
  EXPECT(m1 >= 0 && m2 >= 0 && m3 >= 0 && mb >= 0 && maps_is_boss(mb) && giove_map(4) < 0, "le quattro mappe di Giove sono nella campagna");
  g_log_n = g_log_long = 0;
  g_log_longest[0] = 0;
  plat_set_sink(log_sink);

  // a) The calendar on Le Fasce: the first gust after half the period (10-20 s), then one every 30 +- 5 s; 2 s of announcement
  // ("ARRIVA UNA RAFFICA!", "al riparo!"), 4 of wind.
  game_init(g);
  game_quick_start(g, m1, 1, "0");
  const int first = g.gust_next;
  const Vec3 home = g.pl[0].pos;
  int warn_at[3] = { -1, -1, -1 }, blow_at[3] = { -1, -1, -1 }, end_at[3] = { -1, -1, -1 }, n = 0, prev = GUST_NONE;
  bool msg_ok = true;
  for (int f = 1; f <= 8000 && n < 3; ++f) {
    hold(0, home);
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    quiet();
    if (g.gust == GUST_WARN && prev != GUST_WARN) {
      warn_at[n] = f;
      msg_ok &= !strcmp(g.msg, "ARRIVA UNA RAFFICA!") && !strcmp(g.msg2, "al riparo!");
    }
    if (g.gust == GUST_BLOW && prev != GUST_BLOW) blow_at[n] = f;
    if (g.gust == GUST_NONE && prev == GUST_BLOW) end_at[n++] = f;
    prev = g.gust;
  }
  bool cal = n == 3 && first >= 10 * 60 && first <= 20 * 60;
  for (int k = 0; k < 3 && cal; ++k) {
    cal &= blow_at[k] - warn_at[k] == GUST_WARN_FRAMES && end_at[k] - blow_at[k] == 4 * 60;
    if (k > 0) cal &= warn_at[k] - warn_at[k - 1] >= 25 * 60 - 2 && warn_at[k] - warn_at[k - 1] <= 35 * 60 + 2;
  }
  snprintf(buf, sizeof(buf), "Le Fasce: la prima raffica dopo %d fotogrammi, annunci a %d %d %d, vento da %d %d %d a %d %d %d; messaggio %s", first,
           warn_at[0], warn_at[1], warn_at[2], blow_at[0], blow_at[1], blow_at[2], end_at[0], end_at[1], end_at[2], msg_ok ? "si'" : "NO");
  EXPECT(cal && msg_ok, buf);
  // The other maps as their lines say; the arena none of its own; the other planets never (their state stays zero).
  game_init(g);
  game_quick_start(g, m2, 1, "0");
  const bool l2 = g.L.gust_every == 25 && g.L.gust_len == 4 && g.gust_next > 0;
  game_init(g);
  game_quick_start(g, m3, 1, "0");
  const bool l3 = g.L.gust_every == 35 && g.L.gust_len == 4;
  game_init(g);
  game_quick_start(g, mb, 1, "0");
  const bool lb = g.L.gust_every == 0 && g.gust_next == 0;
  bool others = true;
  for (int i = 0; i < maps_count(); ++i) {
    if (maps_world(i) == WORLD_GIOVE || maps_is_boss(i)) continue;
    fresh(i, 1, "0");
    for (int f = 0; f < 120; ++f) step();
    others &= g.L.gust_every == 0 && g.gust == GUST_NONE && g.gust_next == 0 && g.gust_t == 0 && g.L.ndrafts == 0;
  }
  snprintf(buf, sizeof(buf), "Le Aurore ogni 25 s per 4 %s, L'Ovale Bianco ogni 35 %s, l'arena senza raffiche sue %s; gli altri pianeti mai %s",
           l2 ? "si'" : "NO", l3 ? "si'" : "NO", lb ? "si'" : "NO", others ? "si'" : "NO");
  EXPECT(l2 && l3 && lb && others, buf);
  // The line of a map: "raffica: 40 3", "raffica: no"; out of range refused; on another planet's style it works too.
  {
    static Level lv;
    char err[300], text[1200];
    const char* GRID = "    ######\n    #....#\n    #....#\n#####GG###\n#........#\n#........#\n#..,12,..#\n##########\n";
    struct Line { const char* head; bool ok; int every, len; };
    static const Line LINES[] = {
      { "mondo: giove\nraffica: 40 3\n", true, 40, 3 },
      { "mondo: giove\nraffica: no\n", true, 0, 0 },
      { "mondo: giove\n", true, 30, 4 },
      { "mondo: giove\nstile: aurore\n", true, 25, 4 },
      { "mondo: giove\nstile: macchia\n", true, 0, 0 },
      { "mondo: terra\n", true, 0, 0 },
      { "mondo: terra\nraffica: 30 4\n", true, 30, 4 },
      { "mondo: giove\nraffica: 10 4\n", false, 0, 0 },
      { "mondo: giove\nraffica: 30 13\n", false, 0, 0 },
      { "mondo: giove\nraffica: 20 10\n", false, 0, 0 },
      { "mondo: giove\nraffica: spesso\n", false, 0, 0 },
    };
    bool lines_ok = true;
    char bad[400] = "";
    for (const Line& c : LINES) {
      snprintf(text, sizeof(text), "nome: prova\n%szona 1: meduse 1\nzona 2: meduse 1\n---\n%s", c.head, GRID);
      const bool ok = level_parse(&lv, text, err, sizeof(err));
      const bool right = c.ok ? ok && lv.gust_every == c.every && lv.gust_len == c.len : !ok && strstr(err, "raffica");
      if (!right && !bad[0]) snprintf(bad, sizeof(bad), " (sbagliata: %.60s-> %.300s)", c.head, ok ? "accettata" : err);
      lines_ok &= right;
    }
    snprintf(buf, sizeof(buf), "la riga \"raffica: OGNI DURATA\" o \"raffica: no\"; senza, quella dello stile (fasce 30 4, aurore 25 4, macchia e Terra "
             "nessuna); valori fuori misura rifiutati%s", bad);
    EXPECT(lines_ok, buf);
  }

  // b) The shelter: for each of the 8 directions, up to 3 cells behind a wall downwind are in the lee, the cell in front not.
  fresh(m1, 3, "015");
  const Vec3 c = bare_middle(8, 6);
  cell_at(c, C_WALL);
  bool lee8 = true;
  for (int k = 0; k < 8; ++k) {
    gust_now(k);
    const Vec3 d = dir_yaw(g.gust_yaw);
    const float s = (k & 1) ? 1.4142f : 1.0f;              // (diagonals: a cell is 1.41 m along them)
    lee8 &= gust_lee_at(g, c.x + d.x * s, c.z + d.z * s) && gust_lee_at(g, c.x + d.x * 3.0f * s, c.z + d.z * 3.0f * s) &&
            !gust_lee_at(g, c.x + d.x * 4.0f * s, c.z + d.z * 4.0f * s) && !gust_lee_at(g, c.x - d.x * s, c.z - d.z * s);
  }
  gust_reset(g);
  EXPECT(lee8 && !gust_lee_at(g, c.x + 1.0f, c.z), "il riparo nelle 8 direzioni: da 1 a 3 caselle dietro il muro si', 4 no, davanti no; senza raffica "
                                                    "nessun riparo");
  // c) The push: towards +x, whoever stands still in the open goes GUST_PUSH_K times their run in a second; in the lee nothing;
  // Nembo nothing; against the wind they advance, slowly.
  gust_blow(2);
  const Vec3 open_p = c + v3(-6.0f, 0.0f, -4.0f), lee_p = c + v3(2.0f, 0.0f, 0.0f), nembo_p = c + v3(-6.0f, 0.0f, 3.0f);
  hold(0, open_p);
  hold(1, lee_p);
  hold(2, nembo_p);
  for (int f = 0; f < 60; ++f) {
    for (int i = 0; i < 3; ++i) g.pl[i].hp = g.pl[i].hp_max;
    step();
    quiet();
  }
  const float went_open = g.pl[0].pos.x - open_p.x, went_lee = dist2d(g.pl[1].pos, lee_p), went_nembo = dist2d(g.pl[2].pos, nembo_p);
  const float want = GUST_PUSH_K * CHARS[CH_ASTRO].speed;
  // Against it (walking towards -x): slower than without the wind, never still.
  hold(0, c + v3(5.0f, 0.0f, -4.0f));
  memset(g_pads, 0, sizeof(g_pads));
  g_pads[0].lx = -1.0f;
  for (int f = 0; f < 60; ++f) {
    g.pl[0].hp = g.pl[0].hp_max;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float against = (c.x + 5.0f) - g.pl[0].pos.x;
  snprintf(buf, sizeof(buf), "il vento spinge chi sta fermo: all'aperto %.2f m in un secondo (%.2f), al riparo %.2f m, Nembo %.2f m; controvento si avanza di "
           "%.2f m in un secondo", (double)went_open, (double)want, (double)went_lee, (double)went_nembo, (double)against);
  EXPECT(fabsf(went_open - want) < 0.25f && went_lee < 0.01f && went_nembo < 0.01f && against > 1.0f && against < CHARS[CH_ASTRO].speed - 1.0f, buf);
  // The walkers are not pushed (a ram standing still); the jellyfish are carried (MonDef::windborne).
  quiet();
  gust_blow(2);
  for (int i = 0; i < 3; ++i) hold(i, c + v3(-7.0f, 0.0f, 5.0f) + v3((float)i, 0.0f, 0.0f));
  const int kr = monster_at(MO_ARIETE, c + v3(-5.0f, 0.0f, -5.0f), false), kj = monster_at(MO_MEDUSA, c + v3(-5.0f, 0.0f, 4.0f), false);
  float ram_drift = -1.0f, jelly_drift = -1.0f;
  if (kr >= 0 && kj >= 0) {
    g.mo[kr].speed = g.mo[kj].speed = 0.0f;
    const Vec3 r0 = g.mo[kr].pos, j0 = g.mo[kj].pos;
    for (int f = 0; f < 60; ++f) {
      for (int i = 0; i < 3; ++i) hold(i, c + v3(-7.0f, 0.0f, 5.0f) + v3((float)i, 0.0f, 0.0f));
      step();
    }
    ram_drift = dist2d(g.mo[kr].pos, r0);
    jelly_drift = g.mo[kj].pos.x - j0.x;
  }
  snprintf(buf, sizeof(buf), "un ariete fermo nel vento si sposta di %.2f m, una medusa ferma e' portata di %.2f m in un secondo (%.1f)", (double)ram_drift,
           (double)jelly_drift, (double)GUST_CARRY);
  EXPECT(ram_drift >= 0.0f && ram_drift < 0.05f && jelly_drift > GUST_CARRY - 0.3f, buf);
  // Into the void: whoever lets the wind take them falls (that is why it is announced and the lee is there).
  quiet();
  gust_blow(2);
  cell_at(c + v3(-1.0f, 0.0f, -4.0f), C_PIT);
  cell_at(c + v3(-1.0f, 0.0f, -3.0f), C_PIT);
  cell_at(c + v3(-1.0f, 0.0f, -5.0f), C_PIT);
  hold(0, c + v3(-3.0f, 0.0f, -4.0f));
  g_void_falls = 0;
  g_void_line[0] = 0;
  plat_set_sink(void_sink);
  bool fell_msg = false;
  for (int f = 0; f < 90 && !fell_msg; ++f) {
    step();
    fell_msg |= strstr(g.msg, "CADUTO NEL VUOTO") != 0;
  }
  plat_set_sink(log_sink);
  snprintf(buf, sizeof(buf), "lasciandosi portare dal vento nel vuoto si cade (\"%s\"; nel registro \"%s\")", g.msg, g_void_line);
  EXPECT(fell_msg && g_void_falls == 1 && !strcmp(g_void_line, "giocatore 1 caduto nel vuoto"), buf);
  gust_reset(g);

  // d) The hash: the gust counts while it is there (another moment of it is another game); without it what is left of the last
  // one does not; gust_call during a gust lengthens it, with none it brings one (even where the map has none: the arena), after
  // the big message on the screen.
  fresh(m1, 1, "0");
  gust_now(1);
  const uint64_t h1 = game_state_hash(g);
  g.gust_t++;
  const uint64_t h2 = game_state_hash(g);
  gust_reset(g);
  const uint64_t h3 = game_state_hash(g);
  g.gust_yaw = 1.0f;
  const uint64_t h4 = game_state_hash(g);
  EXPECT(h1 != h2 && h3 == h4, "impronta: la raffica conta mentre c'e'; senza raffica quello che resta dell'ultima no");
  gust_blow(0);
  g.gust_t = 100;
  g.gust_len = 240;
  const bool longer = gust_call(g, 240) && g.gust_len >= 100 + 240;
  gust_now(0);
  g.gust_len = 50;
  const bool warned = gust_call(g, 300) && g.gust_len >= 300;
  fresh(mb, 1, "0");
  const bool now = gust_call(g, 240);
  int waited = 0;
  show_msg(g, "PROVA", "", 0xFFFFFF, 2, 90);
  for (int f = 0; f < 400 && g.gust != GUST_WARN; ++f) {
    gust_update(g);
    if (g.msg_t > 0) g.msg_t--;
    waited++;
  }
  const bool came = g.gust == GUST_WARN && g.gust_len >= 240 && !strcmp(g.msg, "ARRIVA UNA RAFFICA!");
  // Its announcement keeps its place: a big message that comes meanwhile waits for it.
  show_msg(g, "ALTRO", "", 0xFFFFFF, 2, 90);
  const bool kept = !strcmp(g.msg, "ARRIVA UNA RAFFICA!") && !strcmp(g.msg_wait, "ALTRO");
  snprintf(buf, sizeof(buf), "gust_call nel vento lo allunga (%d), nell'annuncio anche (%d); nell'arena, che non ne ha, la fa arrivare (%d, dopo %d "
           "fotogrammi: aspetta il messaggio grande; \"%s\"), e un messaggio grande che arriva intanto aspetta il suo (%d)", longer, warned, now, waited, g.msg,
           kept);
  EXPECT(longer && warned && now && came && waited >= 90 && kept, buf);

  // e) The view: the lee drawn is the lee that protects (every quad over a cell of the lee of the game), in the colour of the style
  // (on an Earth map with "raffica:" too, with its fallback colour); the streaks of the wind follow the time of the game.
  fresh(m1, 1, "0");
  const Vec3 c2 = bare_middle(8, 6);
  cell_at(c2, C_WALL);
  cell_at(c2 + v3(3.0f, 0.0f, 2.0f), C_ROCK);
  gust_now(3);
  view_camera(v, g, CAM_CUT);
  static Hud hud;
  FrameDesc fd{};
  view_build_frame(v, g, &fd, 640, 480, &hud);
  int quads = 0, astray = 0, colour = 0;
  const uint32_t lee_rgb = style_lee(g.L.style);
  for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {
    const Mesh& m = v.gust_lee[k];
    for (int t = 0; t < m.nt; ++t) {
      const MeshTri& tri = m.t[t];
      const Vec3 q = (m.v[tri.a] + m.v[tri.b] + m.v[tri.c]) * (1.0f / 3.0f);
      quads++;
      astray += !gust_lee_at(g, q.x, q.z);
      colour += ((uint32_t)tri.r << 16 | (uint32_t)tri.g << 8 | (uint32_t)tri.bl) == lee_rgb;
    }
  }
  g.gust = GUST_BLOW;
  g.gust_t = 30;
  auto streak = [&]() {
    view_build_frame(v, g, &fd, 640, 480, &hud);
    for (int i = 0; i < fd.nitems; ++i)
      if (fd.items[i].mesh == &M.gust_streak) return fd.items[i].xf.p;
    return v3(-999.0f, 0.0f, 0.0f);
  };
  const Vec3 s1 = streak(), s1b = streak();
  g.tick += 10;
  const Vec3 s2 = streak();
  gust_reset(g);
  fresh(0, 1, "0");                                        // the Earth, with the gust of a "raffica:" line
  const Vec3 c3 = bare_middle(8, 6);
  cell_at(c3, C_WALL);
  gust_now(2);
  view_camera(v, g, CAM_CUT);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  int earth = 0;
  for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) earth += v.gust_lee[k].nt;
  gust_reset(g);
  snprintf(buf, sizeof(buf), "la vista: %d triangoli del riparo, %d fuori dal riparo della partita, %d del colore %06X; le strisce del vento ferme con il "
           "tempo fermo (%s) e avanti con il tempo della partita (%s); sulla Terra %d triangoli del riparo (colore %06X)", quads, astray, colour, lee_rgb,
           dist2d(s1, s1b) < 1e-4f ? "si'" : "NO", dist2d(s1, s2) > 0.5f ? "si'" : "NO", earth, style_lee(g.L.style));
  EXPECT(quads > 20 && astray == 0 && colour == quads && lee_rgb != 0 && s1.x > -900.0f && dist2d(s1, s1b) < 1e-4f && dist2d(s1, s2) > 0.5f && earth > 0 &&
             style_lee(g.L.style) != 0,
         buf);

  // f) The void of the clouds: no push of a blow carries a hero into it (push_falls), the wind does (above); one swims in it as in
  // the lava (swim_cell), and the swimmers come out onto the ground of an island, off the void even when wider than a cell.
  fresh(m1, 1, "0");
  const Vec3 c4 = bare_middle(8, 4);
  for (int z = -1; z <= 1; ++z) cell_at(c4 + v3(1.0f, 0.0f, (float)z), C_PIT);
  hold(0, c4 + v3(-0.2f, 0.0f, 0.0f));
  hurt_player(g, 0, 1.0f, c4 + v3(-2.0f, 0.0f, 0.0f), 12.0f);
  bool over = false;
  for (int f = 0; f < 60; ++f) {
    step();
    over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
  }
  int vx, vz;
  level_cell(&g.L, c4.x + 1.0f, c4.z, &vx, &vz);
  Vec3 land = v3(0, 0, 0), shore = v3(0, 0, 0);
  const bool swims = mon::swim_cell(g, vx, vz) && mon::lava_under(g, c4 + v3(1.0f, 0.0f, 0.0f));
  const bool shore_ok = mon::lava_shore(g, c4 - v3(3.0f, 0.0f, 0.0f), &shore) && mon::lava_under(g, shore);
  const bool lands = mon::swim_land(g, c4 + v3(1.0f, 0.0f, 0.0f), c4 - v3(3.0f, 0.0f, 0.0f), 0.72f, &land) && !level_pit_near(&g.L, land.x, land.z, 0.7f) &&
                     level_body_ok(&g.L, land.x, land.z, 0.0f, 0.72f, PL_STEP, BODY_WALK | BODY_PIT);
  fresh(marte_map(0), 1, "0");                              // a ravine of Mars is no water to swim in
  const Vec3 c5 = bare_middle(4, 4);
  cell_at(c5, C_PIT);
  int rx, rz;
  level_cell(&g.L, c5.x, c5.z, &rx, &rz);
  const bool mars_dry = !mon::swim_cell(g, rx, rz);
  snprintf(buf, sizeof(buf), "una spinta verso il vuoto si ferma sul bordo %s; nel vuoto si nuota %s (la riva %s), si esce sulla terra fuori dal vuoto anche "
           "larghi 1,4 m %s; nei burroni di Marte no %s", over ? "NO" : "si'", swims ? "si'" : "NO", shore_ok ? "si'" : "NO", lands ? "si'" : "NO",
           mars_dry ? "si'" : "NO");
  EXPECT(!over && swims && shore_ok && lands && mars_dry, buf);

  // g) The charge along a lane (mon::charge_*): its lane stops at a wall (and says so); whoever is in it is hit once and thrown
  // aside, never into the void; at its end against the wall a crash (CHARGE_WALL), in the open not (CHARGE_DONE).
  fresh(m1, 1, "0");
  const Vec3 c6 = bare_middle(9, 4);
  const int kc = monster_at(MO_ARIETE, c6 - v3(4.0f, 0.0f, 0.0f), false);
  bool wall = true;
  const float open_len = kc >= 0 ? mon::charge_len(g, g.mo[kc], D_HALF_PI, 8.0f, &wall) : -1.0f;
  const bool open_wall = wall;
  for (int z = -1; z <= 1; ++z) cell_at(c6 + v3(2.0f, 0.0f, (float)z), C_WALL);
  for (int x = -2; x <= 1; ++x) cell_at(c6 + v3((float)x, 0.0f, 2.0f), C_PIT);
  const float wall_len = kc >= 0 ? mon::charge_len(g, g.mo[kc], D_HALF_PI, 8.0f, &wall) : -1.0f;
  int end = -1, hits = 0;
  bool into = false;
  if (kc >= 0) {
    Monster& m = g.mo[kc];
    hold(0, c6 + v3(-1.0f, 0.0f, 0.3f));
    mon::charge_begin(g, m, D_HALF_PI, wall_len, giove::RAM_SPEED, 1, wall);
    for (int f = 0; f < 120 && end < 0; ++f) {
      const float hp = g.pl[0].hp;
      const int r = mon::charge_run(g, m, giove::RAM_SPEED, 10.0f, 0.6f, 13.5f);
      hits += g.pl[0].hp < hp;
      if (r != mon::CHARGE_RUN) end = r;
    }
    for (int f = 0; f < 40; ++f) {
      step();
      quiet();
      into |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
    }
  }
  snprintf(buf, sizeof(buf), "la carica: corsia libera %.1f m (contro qualcosa %d), con un muro a 6 m %.1f m (contro il muro %d); colpito %d volta, mai nel vuoto "
           "%s; la corsa finisce con %d (contro il muro: %d)", (double)open_len, open_wall, (double)wall_len, wall, hits, into ? "NO" : "si'", end,
           mon::CHARGE_WALL);
  EXPECT(open_len > 7.5f && !open_wall && wall_len > 4.0f && wall_len < 5.5f && wall && hits == 1 && !into && end == mon::CHARGE_WALL, buf);

  // h) The lightning that jumps (mon::chain_*): its lanes marked first, from where it starts to the nearest hero and on; whoever
  // leaves the marks is not hit, the others are, once.
  fresh(m1, 3, "012");
  const Vec3 c7 = bare_middle(9, 4);
  const int ke = monster_at(MO_ANGUILLA, c7 - v3(6.0f, 0.0f, 0.0f), false);
  int planned = 0, marks = 0, struck = 0;
  float hp_left[3] = { 0, 0, 0 };
  if (ke >= 0) {
    for (int i = 0; i < 3; ++i) hold(i, c7 + v3(-3.0f + 3.0f * (float)i, 0.0f, 0.0f));
    planned = mon::chain_plan(g, g.mo[ke], g.mo[ke].pos, 10.0f, 4.0f, 3, 0.35f, 30);
    for (int i = 0; i < MAX_MARKERS; ++i) marks += g.mk[i].alive && g.mk[i].kind == MK_LANE;
    hold(1, c7 + v3(0.0f, 0.0f, 2.0f));                   // the middle one steps out of its two lanes
    for (int i = 0; i < 3; ++i) g.pl[i].hp = g.pl[i].hp_max;
    struck = mon::chain_fire(g, g.mo[ke], 0.35f, 10.0f, 1.0f);
    for (int i = 0; i < 3; ++i) hp_left[i] = g.pl[i].hp_max - g.pl[i].hp;
  }
  snprintf(buf, sizeof(buf), "il fulmine che salta: %d eroi nel piano, %d corsie segnate; chi esce non e' colpito: danni %.0f %.0f %.0f (%d colpiti)", planned,
           marks, (double)hp_left[0], (double)hp_left[1], (double)hp_left[2], struck);
  EXPECT(planned == 3 && marks == 3 && struck == 2 && hp_left[0] > 0.0f && hp_left[1] == 0.0f && hp_left[2] > 0.0f, buf);

  // i) The eye of the boss (Boss::shut): shut, a hit is lost with its grey number; open, it counts.
  fresh(mb, 1, "0");
  g.boss.shut = 1;
  const float bhp = g.boss.hp;
  memset(g.ft, 0, sizeof(g.ft));
  damage_boss(g, 50.0f, 0, true);
  int grey = 0;
  for (int i = 0; i < MAX_FLOATS; ++i) grey += g.ft[i].alive && g.ft[i].rgb == 0x9A9A9A;
  const float lost = bhp - g.boss.hp;
  g.boss.shut = 0;
  damage_boss(g, 50.0f, 0, true);
  snprintf(buf, sizeof(buf), "l'occhio della macchia: chiuso un colpo di 50 toglie %.0f (numeri grigi %d); aperto %.0f", (double)lost, grey,
           (double)(bhp - g.boss.hp));
  EXPECT(lost == 0.0f && grey == 1 && bhp - g.boss.hp == 50.0f, buf);
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "%d righe del registro, la piu' lunga di %d caratteri (al piu' 140): %s", g_log_n, g_log_long, g_log_longest);
  EXPECT(g_log_long <= 140, buf);
}

TEST_CASE("14s) (0.11) Giove: le correnti ascensionali (l'arco segnato, il volo senza colpi, l'atterraggio sicuro, in salto e da una piattaforma, "
          "l'attesa prima di ripartire) e le correnti sbagliate rifiutate") {
  open_game(save_dir("giove"));
  game_init(g);
  const int m1 = giove_map(0);
  // a) The flight: from the updraft cell to its landing along draft_arc, DRAFT_PEAK higher in the middle, in DRAFT_FRAMES frames; no
  // hit reaches the hero, no wind pushes them; on safe ground at the end.
  fresh(m1, 1, "0");
  const int k = zone_draft();
  EXPECT(k >= 0, "un corrente ascensionale nella prima zona delle Fasce");
  if (k < 0) return;
  const Draft& d = g.L.drafts[k];
  const Vec3 on = cell_center(&g.L, d.cell[0][0], d.cell[0][1]);
  hold(0, on);
  gust_blow(2);                                             // a gust blows meanwhile
  step();
  const bool taken = g.pl[0].draft == k + 1;
  const Vec3 a = g.pl[0].leap_a, b = g.pl[0].leap_b;
  int frames = 0, hits = 0, off_arc = 0;
  float top = 0.0f;
  while (g.pl[0].draft && frames < 200) {
    hits += hurt_player(g, 0, 10.0f, g.pl[0].pos + v3(1.0f, 0.0f, 0.0f), 3.0f);
    step();
    frames++;
    top = fmaxf(top, g.pl[0].pos.y);
    if (g.pl[0].draft) off_arc += dist2d(g.pl[0].pos, draft_arc(a, b, (float)g.pl[0].leap_t / (float)g.pl[0].leap_n)) > 0.01f;
  }
  gust_reset(g);
  const bool safe = safe_ground(g.pl[0].pos) && dist2d(g.pl[0].pos, d.to) < 0.01f && g.pl[0].alive;
  // The same updraft does not take them again at once (they stand on it now: brought back onto it).
  hold(0, on);
  step();
  const bool waits = g.pl[0].draft == 0;
  for (int f = 0; f < DRAFT_CD + 2 && g.pl[0].draft == 0; ++f) {
    hold(0, on);
    step();
  }
  const bool again = g.pl[0].draft == k + 1;
  for (int f = 0; f < 100 && g.pl[0].draft; ++f) step();
  snprintf(buf, sizeof(buf), "la corrente %d prende l'eroe (%s), %d fotogrammi di volo (%d), in alto fino a %.1f m, fuori dall'arco %d volte, colpi presi %d, "
           "a terra sicura sull'arrivo %s; non lo riprende subito %s, dopo %d fotogrammi si' %s", k + 1, taken ? "si'" : "NO", frames, DRAFT_FRAMES, (double)top,
           off_arc, hits, safe ? "si'" : "NO", waits ? "si'" : "NO", DRAFT_CD, again ? "si'" : "NO");
  EXPECT(taken && frames == DRAFT_FRAMES && top > DRAFT_PEAK - 0.3f && off_arc == 0 && hits == 0 && safe && waits && again, buf);
  // b) Something on its landing point (a circle of a blow to come): it lands beside it, on safe ground.
  fresh(m1, 1, "0");
  marker_new(g, MK_LOB, g.L.drafts[k].to, 1.2f, 600);
  hold(0, on);
  step();
  for (int f = 0; f < 100 && g.pl[0].draft; ++f) step();
  const float aside = dist2d(g.pl[0].pos, g.L.drafts[k].to);
  snprintf(buf, sizeof(buf), "con un cerchio segnato sull'arrivo atterra a %.1f m da li', fuori dal cerchio e su terra sicura %s", (double)aside,
           safe_ground(g.pl[0].pos) ? "si'" : "NO");
  EXPECT(aside > 1.2f + PL_R && aside <= DRAFT_NEAR + 0.01f && safe_ground(g.pl[0].pos), buf);
  // c) In a jump: walking at it and jumping before it, the updraft takes them in the air.
  fresh(m1, 1, "0");
  hold(0, on - v3(1.6f, 0.0f, 0.0f));
  memset(g_pads, 0, sizeof(g_pads));
  bool in_air = false, jumped = false;
  for (int f = 0; f < 60 && !g.pl[0].draft; ++f) {
    g_pads[0].lx = 1.0f;
    g_pads[0].btn = f < 12 ? (uint16_t)(1u << PAD_R2) : 0;
    step();
    jumped |= !g.pl[0].grounded;
    if (g.pl[0].draft) in_air = g.pl[0].leap_a.y > 0.05f;
  }
  memset(g_pads, 0, sizeof(g_pads));
  const bool jump_taken = g.pl[0].draft == k + 1;
  // d) Coming down from a platform beside it: taken as well.
  fresh(m1, 1, "0");
  cell_at(on - v3(1.0f, 0.0f, 0.0f), C_PLATFORM);
  g.pl[0].pos = v3(on.x - 1.0f, PLAT_H, on.z);
  g.pl[0].vx = g.pl[0].vz = g.pl[0].vy = 0.0f;
  g.pl[0].grounded = true;
  bool plat_taken = false;
  for (int f = 0; f < 60 && !plat_taken; ++f) {
    g_pads[0].lx = 1.0f;
    step();
    plat_taken = g.pl[0].draft == k + 1;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "in salto la corrente prende l'eroe in aria (salito %s, preso %s, in aria %s); scendendo da una piattaforma accanto anche %s",
           jumped ? "si'" : "NO", jump_taken ? "si'" : "NO", in_air ? "si'" : "NO", plat_taken ? "si'" : "NO");
  EXPECT(jumped && jump_taken && in_air && plat_taken, buf);
  // e) The monsters walk over it as over the ground (they never fly).
  fresh(m1, 1, "0");
  const int km = monster_at(MO_ARIETE, on, false);
  step(30);
  EXPECT(km >= 0 && g.mo[km].alive && !g.mo[km].under, "un ariete sulla corrente ci resta sopra come sul terreno");
  // f) The view: the arc of every updraft near the framing marked with its dots (draft_arc: the flight), the ring where it lands.
  fresh(m1, 1, "0");
  hold(0, on - v3(0.0f, 0.0f, 2.0f));
  view_camera(v, g, CAM_CUT);
  static Hud hud;
  FrameDesc fd{};
  view_build_frame(v, g, &fd, 640, 480, &hud);
  int dots = 0, rings = 0;
  for (int i = 0; i < fd.nitems; ++i) {
    dots += fd.items[i].mesh == &M.draft_dot;
    rings += fd.items[i].mesh == &M.draft_ring;
  }
  snprintf(buf, sizeof(buf), "la vista: %d punti dell'arco, %d anelli d'arrivo", dots, rings);
  EXPECT(dots >= 11 && rings >= 1, buf);

  // g) level_parse: the updrafts and their "corrente:" lines, right and wrong.
  static Level lv;
  char err[300], text[1400];
  struct Case { const char* line; const char* grid_row2; bool ok; const char* why; };
  static const Case CASES[] = {
    { "corrente: 5 2\n", "#.......#", true, "" },
    { "", "#.......#", false, "righe \"corrente:\"" },
    { "corrente: 20 2\n", "#.......#", false, "fuori dalla griglia" },
    { "corrente: 1 2\n", "#.......#", false, "fuori dalla sua zona" },
    { "corrente: 5 7\n", "#.......#", false, "dove non si sta" },
    { "corrente: 5 3\n", "#.......#", false, "accanto al vuoto" },
    { "corrente: 5 8\n", "#.......#", false, "atterra a" },
    { "corrente: 2 10\n", "#.......#", false, "non passa sopra il vuoto" },
    { "corrente: 5 2\n", "#...o...#", false, "roccia" },
    { "corrente: 5 2\ncorrente: 5 2\n", "#.......#", false, "righe \"corrente:\"" },
  };
  bool cases_ok = true;
  char bad[400] = "";
  for (const Case& cs : CASES) {
    snprintf(text, sizeof(text),
             "nome: prova\nmondo: giove\nzona 1: meduse 1\n%s---\n#########\n#.......#\n%s\n#.OOOOOO#\n#.OOOOOO#\n#.......#\n#...^...#\n#.......#\n"
             "#.......#\n#..,12,.#\n#########\n",
             cs.line, cs.grid_row2);
    const bool ok = level_parse(&lv, text, err, sizeof(err));
    const bool right = cs.ok ? ok && lv.ndrafts == 1 && lv.draft_at[6][4] == 1 && lv.draft_at[1][4] == 0 : !ok && strstr(err, cs.why);
    if (!right && !bad[0]) snprintf(bad, sizeof(bad), " (sbagliata: \"%.40s\" -> %.200s)", cs.line, ok ? "accettata" : err);
    cases_ok &= right;
  }
  snprintf(buf, sizeof(buf), "le correnti nelle mappe: una riga per corrente, l'arrivo nella griglia, su terreno, lontano dal vuoto, da 3 a 12 m, oltre il "
           "vuoto e con la strada libera%s", bad);
  EXPECT(cases_ok, buf);
}

TEST_CASE("14t) (0.11) Nembo: il fulmine che salta su 3 mostri (14, poi 10), la pioggia di fulmini (6 da 30 nel cerchio), le sue carte, le raffiche non "
          "lo spingono, i giocatori automatici usano la pioggia") {
  open_game(save_dir("giove"));
  game_init(g);
  const int m1 = giove_map(0);
  fresh(m1, 1, "5");
  Player& ne = g.pl[0];
  EXPECT(ne.ch == CH_NEMBO && ne.hp_max == 100.0f && CHARS[CH_NEMBO].speed == 4.8f && CHARS[CH_NEMBO].range == 7.0f && CHARS[CH_NEMBO].sp_range == 7.0f &&
             CHARS[CH_NEMBO].sp_w == 3.0f,
         "Nembo: 100 di vita, 4,8 m/s, il fulmine fino a 7 m, la pioggia in un cerchio di 3 m fino a 7 m davanti");
  // a) The bolt: on the nearest monster within 7 m in the aim, then on the next within 4 m, and the next: 14, 10, 10; a fourth
  // further on the line is not hit (with CATENA LUNGA it is).
  const Vec3 c = bare_middle(9, 4);
  for (int card = 0; card < 2; ++card) {
    fresh(m1, 1, "5");
    bare_middle(9, 4);
    Player& p = g.pl[0];
    if (card) p.cards |= card_bit(CA_CATENA_LUNGA);
    hold(0, c - v3(6.0f, 0.0f, 0.0f));
    int ks[4];
    float hp0[4];
    for (int i = 0; i < 4; ++i) {
      ks[i] = monster_at(MO_BALENA, c - v3(3.0f - 3.0f * (float)i, 0.0f, 0.0f), false);
      if (ks[i] >= 0) {
        g.mo[ks[i]].speed = 0.0f;
        hp0[i] = g.mo[ks[i]].hp;
      }
    }
    p.aim_yaw = D_HALF_PI;
    memset(g_pads, 0, sizeof(g_pads));
    g_pads[0].rx = 1.0f;
    for (int f = 0; f < 6; ++f) {                          // aiming along +x a moment
      hold(0, c - v3(6.0f, 0.0f, 0.0f));
      step();
    }
    g_pads[0].btn = 1u << PAD_R;                           // one bolt (the next one only after fire_frames)
    for (int f = 0; f < 20 && ks[0] >= 0 && g.mo[ks[0]].hp == hp0[0]; ++f) step();
    memset(g_pads, 0, sizeof(g_pads));
    step(2);
    float took[4];
    for (int i = 0; i < 4; ++i) took[i] = ks[i] >= 0 ? hp0[i] - g.mo[ks[i]].hp : -1.0f;
    snprintf(buf, sizeof(buf), "%s: il fulmine toglie %.0f, %.0f, %.0f, %.0f ai quattro mostri in fila", card ? "CATENA LUNGA" : "il fulmine", (double)took[0],
             (double)took[1], (double)took[2], (double)took[3]);
    EXPECT(fabsf(took[0] - NEMBO_DMG_FIRST) < 0.01f && fabsf(took[1] - NEMBO_DMG_HOP) < 0.01f && fabsf(took[2] - NEMBO_DMG_HOP) < 0.01f &&
               (card ? fabsf(took[3] - NEMBO_DMG_HOP) < 0.01f : took[3] == 0.0f),
           buf);
  }
  // b) The rain: 6 bolts in 1.2 s on the circle 7 m ahead, 30 each to the monsters in it (also those that fly), nothing outside;
  // GRANDE PIOGGIA: the circle 40% wider; FULMINI STORDENTI: they are stunned.
  for (int card = 0; card < 2; ++card) {
    fresh(m1, 1, "5");
    const Vec3 cc = bare_middle(9, 6);
    Player& p = g.pl[0];
    if (card) p.cards |= card_bit(CA_FULMINI_STORDENTI);
    hold(0, cc - v3(7.0f, 0.0f, 0.0f));
    const int kin = monster_at(MO_BALENA, cc + v3(0.5f, 0.0f, 0.5f), false), kfly = monster_at(MO_MEDUSA, cc - v3(1.0f, 0.0f, 0.0f), false),
              kout = monster_at(MO_BALENA, cc + v3(0.0f, 0.0f, 4.5f), false);
    const float h_in = g.mo[kin].hp, h_fly = g.mo[kfly].hp, h_out = g.mo[kout].hp;
    g.mo[kin].speed = g.mo[kfly].speed = g.mo[kout].speed = 0.0f;
    g.mo[kfly].hp = g.mo[kfly].hp_max = 1000.0f;
    p.charge = 1000.0f;
    p.aim_yaw = D_HALF_PI;
    memset(g_pads, 0, sizeof(g_pads));
    g_pads[0].rx = 1.0f;
    for (int f = 0; f < 5; ++f) {
      hold(0, cc - v3(7.0f, 0.0f, 0.0f));
      step();
    }
    g_pads[0].btn = 1u << PAD_L;
    step();
    memset(g_pads, 0, sizeof(g_pads));
    const Vec3 at = p.rain_at;
    int stunned = 0;
    for (int f = 0; f < 80; ++f) {
      step();
      stunned += g.mo[kin].stun_t > 0;
    }
    snprintf(buf, sizeof(buf), "%s: la pioggia a %.1f m davanti, toglie %.0f al mostro nel cerchio, %.0f alla medusa che vola, %.0f a quello fuori; storditi %d "
             "fotogrammi", card ? "FULMINI STORDENTI" : "la pioggia", (double)dist2d(at, cc - v3(7.0f, 0.0f, 0.0f)), (double)(h_in - g.mo[kin].hp),
             (double)(1000.0f - g.mo[kfly].hp), (double)(h_out - g.mo[kout].hp), stunned);
    EXPECT(fabsf(dist2d(at, cc - v3(7.0f, 0.0f, 0.0f)) - 7.0f) < 0.3f && fabsf((h_in - g.mo[kin].hp) - 6.0f * NEMBO_RAIN_DMG) < 0.5f &&
               fabsf((1000.0f - g.mo[kfly].hp) - 6.0f * NEMBO_RAIN_DMG) < 0.5f && h_out == g.mo[kout].hp && (card ? stunned > 30 : stunned == 0),
           buf);
    (void)h_fly;
  }
  Player& q = g.pl[0];
  q.cards = 0;
  const float w0 = pl_sp_w(q);
  q.cards |= card_bit(CA_GRANDE_PIOGGIA);
  EXPECT(fabsf(w0 - 3.0f) < 1e-4f && fabsf(pl_sp_w(q) - 4.2f) < 1e-4f, "GRANDE PIOGGIA: il cerchio da 3 m a 4,2 m");
  EXPECT(level_card(CH_NEMBO, 3) == CA_CATENA_LUNGA && level_card(CH_NEMBO, 6) == CA_GRANDE_PIOGGIA && level_card(CH_NEMBO, 9) == CA_FULMINI_STORDENTI &&
             card_hero(CA_CATENA_LUNGA) == CH_NEMBO,
         "le carte di livello di Nembo: catena lunga (3), grande pioggia (6), fulmini storditi (9)");
  // c) The automatic players: with three monsters in the circle Nembo calls the rain.
  fresh(m1, 1, "5");
  const Vec3 cb = bare_middle(9, 6);
  hold(0, cb - v3(5.0f, 0.0f, 0.0f));
  for (int i = 0; i < 3; ++i) {
    const int km = monster_at(MO_BALENA, cb + v3(0.6f * (float)i, 0.0f, -0.6f + 0.6f * (float)i), false);
    if (km >= 0) g.mo[km].speed = 0.0f;
  }
  g.pl[0].charge = 1000.0f;
  bot_reset(g);
  bool rained = false;
  for (int f = 0; f < 240 && !rained; ++f) {
    game_bot_pads(g, g_pads, 1);
    step();
    rained = g.pl[0].rain_t > 0;
  }
  memset(g_pads, 0, sizeof(g_pads));
  EXPECT(rained, "Nembo automatico con tre mostri nel cerchio usa la pioggia di fulmini");
}

TEST_CASE("14u) (0.11) Giove: il balzo di Mochi si ferma dove atterra, anche a 0,3 m dal vuoto delle nubi (prima scivolava dentro)") {
  open_game(save_dir("giove"));
  game_init(g);
  const int m1 = giove_map(0);
  int fallen = 0, slid = 0;
  float worst = 0.0f;
  for (int k = 0; k < 4; ++k) {                            // towards the void from the four sides
    fresh(m1, 1, "1");
    const Vec3 c = bare_middle(9, 4);
    const Vec3 cell = cell_center(&g.L, (int)floorf(c.x + (float)g.L.W * 0.5f), (int)floorf(c.z + (float)g.L.H));
    const Vec3 d = dir_yaw(D_HALF_PI * (float)k);
    for (int a = -1; a <= 1; ++a) cell_at(cell + d * 2.0f + v3(d.z, 0.0f, -d.x) * (float)a, C_PIT);
    Player& p = g.pl[0];
    memset(g_pads, 0, sizeof(g_pads));
    hold(0, cell - d * 1.5f);
    p.leap_a = p.pos;
    p.leap_b = cell + d * 1.2f;                            // 0.3 m from the edge
    p.leap_t = 0;
    p.leap_n = 33;
    p.vx = d.x * CHARS[CH_MOCHI].speed;                    // he was running when he leaped
    p.vz = d.z * CHARS[CH_MOCHI].speed;
    const Vec3 to = p.leap_b;
    const int lives = p.lives;
    for (int f = 0; f < 33 + 90; ++f) step();
    fallen += !p.alive || p.lives != lives;
    const float s = dist2d(p.pos, to);
    slid += s > 0.05f;
    worst = fmaxf(worst, s);
  }
  snprintf(buf, sizeof(buf), "quattro balzi in corsa verso il vuoto, a 0,3 m dall'orlo: caduto %d volte, scivolato %d volte (al piu' %.2f m)", fallen, slid,
           (double)worst);
  EXPECT(fallen == 0 && slid == 0, buf);
}

TEST_CASE("14v) (1.0) su ogni pianeta nessuna spinta porta in un buco: un colpo, l'onda della Luna, il corpo del boss; il vento si'; in Contro la spinta vale") {
  open_game(save_dir("spinte"));
  // A blow with a hole behind the hero, on a map of each planet (the hole is dug there: one cell away).
  int fell = 0, tried = 0, went = 0;
  for (int w = 0; w < NWORLDS; ++w) {
    fresh(world_first_map(w), 1, "0");
    const Vec3 c = bare_middle(6, 4);
    for (int z = -1; z <= 1; ++z) cell_at(c + v3(1.0f, 0.0f, (float)z), C_PIT);
    hold(0, c + v3(-0.6f, 0.0f, 0.0f));
    const float x0 = g.pl[0].pos.x;
    hurt_player(g, 0, 1.0f, c + v3(-3.0f, 0.0f, 0.0f), 9.0f);
    for (int f = 0; f < 60; ++f) step();
    fell += !g.pl[0].alive || level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    went += g.pl[0].pos.x > x0 + 0.1f;
    tried++;
  }
  snprintf(buf, sizeof(buf), "un colpo verso un buco: %d pianeti, spinti %d volte, caduti %d", tried, went, fell);
  EXPECT(tried == NWORLDS && went == NWORLDS && fell == 0, buf);
  // The body of the boss: a hero in it, a hole right beside.
  fresh(boss_map(), 1, "0");
  g.boss.pos = bare_middle(6, 5);
  const Vec3 b = g.boss.pos;
  for (int z = -2; z <= 2; ++z) cell_at(b + v3(1.0f, 0.0f, (float)z), C_PIT);
  hold(0, b + v3(0.35f, 0.0f, 0.0f));
  bool in = false;
  for (int f = 0; f < 30; ++f) {
    g.boss.pos = b;
    g.pl[0].hp = g.pl[0].hp_max;
    step();
    in |= !g.pl[0].alive || level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
  }
  EXPECT(!in, "il corpo del gladiatore non butta nel buco accanto");
  // Contro: there the push into the hole counts.
  g.duel.on = true;
  EXPECT(!push_falls(g, b.x, b.z, b.x + 1.0f, b.z) && !g.duel.cpu[0], "in Contro una spinta puo' buttare di sotto");
  g.duel.on = false;
  EXPECT(push_falls(g, b.x, b.z, b.x + 1.0f, b.z), "(altrove no)");
}

TEST_CASE("14w) (1.0) il balzo di Mochi si ferma dove atterra su ogni pianeta; ogni boss battuto lascia leggere il suo messaggio prima di MAPPA COMPLETATA!") {
  float slid = 0.0f;
  for (int w = 0; w < NWORLDS; ++w) {
    fresh(world_first_map(w), 1, "1");
    const Vec3 c = bare_middle(6, 4);
    hold(0, c + v3(-3.0f, 0.0f, 0.0f));
    Player& p = g.pl[0];
    p.vx = 5.0f;
    p.leap_a = p.pos;
    p.leap_b = c + v3(1.0f, 0.0f, 0.0f);
    p.leap_n = 30;
    p.leap_t = 0;
    for (int f = 0; f < 60; ++f) step();
    slid = fmaxf(slid, dist2d(p.pos, c + v3(1.0f, 0.0f, 0.0f)));
  }
  snprintf(buf, sizeof(buf), "dopo il balzo al piu' %.3f m dal punto d'arrivo", (double)slid);
  EXPECT(slid < 0.05f, buf);
  int late = 0, read = 0, n = 0;
  for (int m = 0; m < maps_count(); ++m) {
    if (!maps_is_boss(m)) continue;
    fresh(m, 1, "0");
    g.spawn_wait = 0;
    g.boss.under = 0;
    g.boss.fly_h = 0.0f;
    g.boss.hp = 0.0f;
    int down = -1, done = -1, seen = 0;
    for (int f = 0; f < 400 && done < 0; ++f) {
      g.pl[0].hp = g.pl[0].hp_max;
      step();
      if (!g.boss.alive && down < 0) down = f;
      if (g.phase == PH_MAP_DONE) done = f;
      else if (down >= 0) seen += g.msg_t > 0 && strstr(g.msg, "SCONFITT") != 0;
    }
    n++;
    late += down >= 0 && done - down == BOSS_DONE_WAIT;
    read += seen >= 100;
    if (done - down != BOSS_DONE_WAIT || seen < 100) printf("  (%s: giu' al %d, mappa finita al %d, messaggio per %d)\n", g.L.name, down, done, seen);
  }
  snprintf(buf, sizeof(buf), "%d boss: %d aspettano %d fotogrammi, il messaggio di %d si legge", n, late, BOSS_DONE_WAIT, read);
  EXPECT(n == NWORLDS && late == n && read == n, buf);
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  for (int i = 1; i + 1 < argc; ++i) {
    if (!strcmp(argv[i], "--immagini")) g_shots = argv[i + 1];
    // --lingua xx: the screens in another language (the message tests are written for Italian)
    if (!strcmp(argv[i], "--lingua"))
      for (int l = 0; l < NLANGS; ++l)
        if (!strcmp(argv[i + 1], save_lang_id(l))) lang_set(l);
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
    printf("15) schermate dell'HUD\n");
    open_game(save_dir("immagini"));
    fresh(0, 1, "0");
    step(30);
    shot("hud_1_giocatore");
    fresh(0, 4, "0123");
    kill_player(1);
    for (int k = 0; k < 3; ++k) {
      kill_player(2);
      if (!g.pl[2].out) step(RESPAWN_FRAMES);
      quiet();
    }
    kill_player(1);
    step(110);
    shot("hud_4_giocatori");
    // Power-ups (0.5.4): two active on G1 (one almost over), one on G4; coins out of the crates.
    fresh(0, 4, "0123");
    g.pl[0].pw_t[PW_SPEED] = 500;
    g.pl[0].pw_t[PW_FURY] = 90;
    g.pl[3].pw_t[PW_INVINCIBLE] = 300;
    {
      int n = 0;
      for (int it = 0; it < g.L.nitems && n < 4; ++it)
        if (g.L.items[it].kind == IT_POWER && g.L.items[it].zone == 0) {
          crate_damage(g, g.L.items[it].crate, 1000.0f, v3(0, 0, 0));
          g.item_pw[it] = (uint8_t)(n++);
        }
    }
    step(40);
    shot("hud_bonus");

    // Camera with the group spread over zone 1 (at the edges, little beyond the zone must show).
    printf("16) telecamera\n");
    fresh(0, 4, "0123");
    const ZoneDef& z = g.L.zones[0];
    const float x0 = z.wx0 + 1.0f, x1 = z.wx1 - 1.0f, zn = z.wz0 + 1.0f, zs = z.wz1 - 1.0f;
    const float xm = 0.5f * (x0 + x1), zm = 0.5f * (zn + zs);
    printf("  zona 1: %.0f x %.0f m\n", (double)(z.wx1 - z.wx0), (double)(z.wz1 - z.wz0));
    struct Spot { const char* name; float p[4][2]; } SPOTS[] = {
      { "cam_angolo_nordovest", { { x0, zn }, { x0 + 1.5f, zn }, { x0, zn + 1.5f }, { x0 + 1.5f, zn + 1.5f } } },
      { "cam_angolo_sudest", { { x1, zs }, { x1 - 1.5f, zs }, { x1, zs - 1.5f }, { x1 - 1.5f, zs - 1.5f } } },
      { "cam_largo_ovest_est", { { x0, zm }, { x1, zm }, { xm, zm }, { xm, zm + 1.0f } } },
      { "cam_lungo_nord_sud", { { xm, zn }, { xm, zs }, { xm + 1.0f, zm }, { xm - 1.0f, zm } } },
      { "cam_quattro_angoli", { { x0, zn }, { x1, zn }, { x0, zs }, { x1, zs } } },
    };
    for (const Spot& s : SPOTS) {
      for (int i = 0; i < 4; ++i) g.pl[i].pos = v3(s.p[i][0], 0.0f, s.p[i][1]);
      view_camera(v, g, CAM_CUT);
      printf("  %s: distanza %.1f m, punto inquadrato %.1f %.1f\n", s.name, (double)v.cam_dist, (double)v.cam_target.x,
             (double)v.cam_target.z);
      shot(s.name);
    }
  }

  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

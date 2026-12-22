// Menu tests (0.6): the nine planets in SCEGLI LA MAPPA and the heroes still to unlock in CHI GIOCA?.
// The game without a frontend (like test_rules), with the campaign maps (the Earth and, from 0.7, the
// Moon, from 0.8 Mars, from 0.9 Venus, from 0.10 Mercury, from 0.11 Jupiter, from 0.12 Saturn, from 0.13 Uranus, from 0.14 Neptune): Terra is open, Luna has maps but
// stays closed until the boss of Terra is beaten, Marte until the boss of Luna is, Venere until the boss of
// Marte is, Mercurio until the boss of Venere is, Giove until the boss of Mercurio is, Saturno until the boss of Giove is,
// Urano until the boss of Saturno is, Nettuno until the boss of Urano is. (0.10) Lesto, the hero of Mercury, is in CHARS: closed as before until
// the messenger is beaten, then he is chosen and plays; (0.11) the same for Nembo, the hero of Jupiter, with the Great Red
// Spot; (0.12) for Anello, the hero of Saturn, with the Guardian of the Rings; (0.13) for Rotolo, the hero of Uranus, with the yeti; (0.14)
// for Marea, the hero of Neptune, with the Kraken.
// Planet navigation, what can be confirmed and what cannot, the heroes
// that never reach a game while closed (menus, forced states, bots, quick start, LAN start), the
// unlock rule, the layout of the two screens in the 7 languages, the same run twice.
//   make build/native/test_menus && ./build/native/test_menus [--immagini DIR] [--lingua xx]
// With --immagini it also writes the screens (PPM at 640x480, software renderer), in the language
// given with --lingua: every planet under the cursor, the closed heroes, 1 and 4 players choosing.
#include "game/screens/screens.h"
#include "game/view/view.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/swr.h"
#include "engine/ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view: camera and frames for the images

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;             // --immagini
static int g_shot_lang = LANG_IT;       // --lingua
static char g_base[64] = "/tmp/pupazzi_test_menus_XXXXXX";
static char buf[900];

// The menu sounds, counted (and passed on to the view, which the images need).
static GameEvents g_view_ev;
static int g_snd[3];                    // move, ok, back ("no")
static void on_sound_ui(void* ctx, int id) {
  if (id == SND_UI_MOVE) g_snd[0]++;
  if (id == SND_UI_OK) g_snd[1]++;
  if (id == SND_UI_BACK) g_snd[2]++;
  if (g_view_ev.sound_ui) g_view_ev.sound_ui(ctx, id);
}

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

// A button pressed for one frame (released before and after).
static void press(int i, int b) {
  memset(g_pads, 0, sizeof(g_pads));
  step();
  g_pads[i].btn = (uint16_t)(1u << b);
  step();
  memset(g_pads, 0, sizeof(g_pads));
}

static const char* save_dir(const char* name) {
  static char path[4][160];
  static int k = 0;
  char* p = path[k++ & 3];
  snprintf(p, 160, "%s/%s", g_base, name);
  mkdir(p, 0755);
  return p;
}

// A new game in a new directory: Terra with only its first map open, the other planets closed.
static void new_game(const char* name) {
  save_open(save_dir(name));
  if (!save_slot_load(0)) save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
}

static int luna(int k) {      // the k-th map of the Moon
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && k-- == 0) return i;
  return -1;
}
static int marte(int k) {     // the k-th map of Mars
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MARTE && k-- == 0) return i;
  return -1;
}
static int venere(int k) {    // the k-th map of Venus
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_VENERE && k-- == 0) return i;
  return -1;
}
static int mercurio(int k) {  // the k-th map of Mercury
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && k-- == 0) return i;
  return -1;
}
static int giove(int k) {     // the k-th map of Jupiter
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_GIOVE && k-- == 0) return i;
  return -1;
}
static int saturno(int k) {   // the k-th map of Saturn
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_SATURNO && k-- == 0) return i;
  return -1;
}
static int urano(int k) {     // the k-th map of Uranus
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_URANO && k-- == 0) return i;
  return -1;
}
static int nettuno(int k) {     // the k-th map of Neptune
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_NETTUNO && k-- == 0) return i;
  return -1;
}
static int terra(int k) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_TERRA && k-- == 0) return i;
  return -1;
}

// SCEGLI LA MAPPA with the cursor on map i.
static void open_maps(int i) {
  g.map_sel = i;
  go_screen(g, SC_MAPS);
  memset(g_pads, 0, sizeof(g_pads));
  step();
  g.session.info_t = 0;       // no notice left from before (maybe in another language)
}

// CHI GIOCA? on map i, with the first n players in, each on the hero in heroes ("048": Astro,
// Lesto, Marea), not ready.
static void open_chars(int i, int n, const char* heroes) {
  for (int k = 0; k < MAX_PLAYERS; ++k)
    if (g.pl[k].active) player_leave(g, k);
  g.map_sel = i;
  go_screen(g, SC_CHARS);
  memset(g_pads, 0, sizeof(g_pads));
  step();
  for (int k = 0; k < n; ++k) {
    press(k, PAD_A);
    const int want = heroes && k < (int)strlen(heroes) ? heroes[k] - '0' : g.hero_cur[k];
    for (int t = 0; t < NHEROES && g.hero_cur[k] != want; ++t) press(k, PAD_RIGHT);
  }
  g.session.info_t = 0;
}

// Game screen as the player would see it (640x480, software renderer).
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  view_camera(v, g, CAM_CUT);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  RenderStats st;
  const uint32_t* fb = swr_render(&fd, &st);
  char path[512];
  snprintf(path, sizeof(path), "%s/%s_%s.ppm", g_shots, name, save_lang_id(lang_get()));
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

// What the screen draws: nothing lost (commands and shapes within the limits), no character missing
// from the glyphs, and every letter and drawing inside the margin for TV sets (32 x 24). The soft
// glows of the titles may go beyond it; and the titles themselves, placed before 0.6 (SCEGLI LA
// MAPPA at 28, CHI GIOCA? at 22), have accents and Hindi marks that go up to 10 pixels above it.
static bool hud_inside(const char** why) {
  static Hud hud;
  hud_reset(&hud);
  hud_missing(true);
  if (g.screen == SC_MAPS) screens::maps_hud(g, &hud);       // the screen alone, without the console's battery
  else screens::chars_hud(g, &hud);
  if (hud.n >= HUD_MAX_CMDS || hud.ns >= HUD_MAX_SHAPES) { *why = "troppi comandi nell'HUD"; return false; }
  if (hud_missing(true) != 0) { *why = "caratteri che mancano"; return false; }
  for (int k = 0; k < hud.n; ++k) {
    const HudCmd& c = hud.cmd[k];
    if (c.kind != HUD_GLYPH || HUD_GLYPHS[c.idx].data == 0xFFFFFFFFu) continue;      // glow of a title
    const int top = c.y + c.h <= 64 ? (int)ui::SAFE_Y - 10 : (int)ui::SAFE_Y;      // the band of the title
    if (c.x < (int)ui::SAFE_X || c.y < top || c.x + c.w > 640 - (int)ui::SAFE_X || c.y + c.h > 480 - (int)ui::SAFE_Y) {
      static char w[96];
      snprintf(w, sizeof(w), "disegno fuori dal margine TV (%d, %d, %d x %d)", c.x, c.y, c.w, c.h);
      *why = w;
      return false;
    }
  }
  return true;
}

// The Earth's boss beaten, as in a game: the arena cleared and the end of the map reached.
static bool beat_boss(int w) {
  int bm = -1;
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == w && maps_is_boss(i)) bm = i;
  if (bm < 0) return false;
  save_data()->maps_open[w] = 4;
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, bm, 1, "0");
  step(3);
  for (int k = 0; k < 2000 && g.phase != PH_MAP_DONE; ++k) {
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
    g.wave = g.L.zones[g.zone].nwaves - 1;
    g.spawn_wait = 0;
    monsters_clear(g);
    g.boss.alive = false;
    g.pl[0].invuln = 1000;
    if (g.cards_open) press(0, PAD_A);
    else step();
  }
  return g.phase == PH_MAP_DONE;
}
static bool beat_terra_boss(void) { return beat_boss(WORLD_TERRA); }

TEST_CASE("1) le mappe della campagna: quattro per ognuno dei nove pianeti") {
  new_game("uno");
  snprintf(buf, sizeof(buf), "%d mappe: Terra %d, Luna %d, Marte %d, Venere %d, Mercurio %d, Giove %d, Saturno %d, Urano %d, Nettuno %d", maps_count(),
           world_maps(WORLD_TERRA), world_maps(WORLD_LUNA), world_maps(WORLD_MARTE), world_maps(WORLD_VENERE), world_maps(WORLD_MERCURIO),
           world_maps(WORLD_GIOVE), world_maps(WORLD_SATURNO), world_maps(WORLD_URANO), world_maps(WORLD_NETTUNO));
  EXPECT(maps_count() == 36 && world_maps(WORLD_TERRA) == 4 && world_maps(WORLD_LUNA) == 4 && world_maps(WORLD_MARTE) == 4 &&
             world_maps(WORLD_VENERE) == 4 && world_maps(WORLD_MERCURIO) == 4 && world_maps(WORLD_GIOVE) == 4 && world_maps(WORLD_SATURNO) == 4 &&
             world_maps(WORLD_URANO) == 4 && world_maps(WORLD_NETTUNO) == 4,
         buf);
  EXPECT(planet_state(WORLD_TERRA) == PLANET_OPEN && planet_state(WORLD_LUNA) == PLANET_CLOSED && planet_state(WORLD_MARTE) == PLANET_CLOSED &&
             planet_state(WORLD_VENERE) == PLANET_CLOSED && planet_state(WORLD_MERCURIO) == PLANET_CLOSED && planet_state(WORLD_GIOVE) == PLANET_CLOSED &&
             planet_state(WORLD_SATURNO) == PLANET_CLOSED && planet_state(WORLD_URANO) == PLANET_CLOSED && planet_state(WORLD_NETTUNO) == PLANET_CLOSED &&
             planet_state(-1) == PLANET_CLOSED &&
             planet_state(NWORLDS) == PLANET_CLOSED,
         "partita nuova: la Terra aperta, gli altri otto pianeti chiusi; fuori dai limiti come un pianeta che non c'e'");
}

TEST_CASE("2) la schermata si apre sul pianeta della mappa sotto il cursore") {
  new_game("due");
  open_maps(terra(0));
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_TERRA && g.map_sel == terra(0), "cursore sulla prima mappa della Terra: pianeta Terra");
  g.planet_sel = WORLD_GIOVE;        // whatever was there before
  open_maps(luna(2));
  EXPECT(g.planet_sel == WORLD_LUNA && g.map_sel == luna(2), "cursore sulla terza mappa della Luna: pianeta Luna, la mappa resta quella");
  g.planet_sel = WORLD_NETTUNO;
  open_maps(terra(3));
  EXPECT(g.planet_sel == WORLD_TERRA, "cursore sull'arena della Terra: pianeta Terra");
  open_maps(-5);
  EXPECT(g.planet_sel == WORLD_TERRA && g.map_sel == 0, "mappa fuori dai limiti: la prima, pianeta Terra");
  // From the other screens: COME SI GIOCA? forward, CHI GIOCA? back.
  g.map_sel = luna(1);
  g.planet_sel = WORLD_TERRA;
  go_screen(g, SC_MODE);
  step();
  press(0, PAD_A);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_LUNA, "da COME SI GIOCA? con A: si apre sul pianeta della mappa");
  open_chars(luna(0), 1, "0");
  g.planet_sel = WORLD_MARTE;
  press(0, PAD_B);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_LUNA, "da CHI GIOCA? con B: si apre sul pianeta della mappa");
}

TEST_CASE("3) destra e sinistra lungo il viaggio: ai due capi il cursore si ferma") {
  new_game("tre");
  open_maps(terra(1));
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_LEFT);
  EXPECT(g.planet_sel == WORLD_TERRA && g.map_sel == terra(1) && g_snd[0] == 0, "sinistra dalla Terra: resta la Terra (niente giro, niente suono)");
  bool ok = true;
  int moves = 0;
  for (int w = WORLD_LUNA; w < NWORLDS; ++w) {
    press(0, PAD_RIGHT);
    ok &= g.planet_sel == w;
    moves++;
    // The cursor on their first map.
    ok &= g.map_sel == (w == WORLD_LUNA ? luna(0) : (w == WORLD_MARTE ? marte(0) : (w == WORLD_VENERE ? venere(0) :
                                                     (w == WORLD_MERCURIO ? mercurio(0) : (w == WORLD_GIOVE ? giove(0) :
                                                      (w == WORLD_SATURNO ? saturno(0) : (w == WORLD_URANO ? urano(0) : nettuno(0))))))));
  }
  snprintf(buf, sizeof(buf), "otto volte destra: Luna, Marte... fino a Nettuno (pianeta %d), un suono a passo (%d)", g.planet_sel, g_snd[0]);
  EXPECT(ok && g.planet_sel == WORLD_NETTUNO && g_snd[0] == moves, buf);
  press(0, PAD_RIGHT);
  EXPECT(g.planet_sel == WORLD_NETTUNO && g_snd[0] == moves, "destra da Nettuno: resta Nettuno");
  // The preview behind the menu follows the cursor.
  step(15);
  EXPECT(g.map_shown == nettuno(0) && g.level_ok, "l'anteprima dietro il menu e' la mappa sotto il cursore (la prima di Nettuno)");
  // L1 and R1 like left and right, for any player.
  press(2, PAD_L);
  press(3, PAD_L);
  EXPECT(g.planet_sel == WORLD_SATURNO, "L1 (anche degli altri giocatori) come sinistra: due pianeti indietro");
  press(1, PAD_R);
  EXPECT(g.planet_sel == WORLD_URANO, "R1 come destra");
  for (int k = 0; k < 12; ++k) press(0, PAD_L);
  EXPECT(g.planet_sel == WORLD_TERRA && g.map_sel == terra(0), "tornando sulla Terra il cursore va sulla sua prima mappa");
  // Held: the cursor runs with the auto-repeat and stops at the end.
  memset(g_pads, 0, sizeof(g_pads));
  step();
  g_pads[0].btn = 1u << PAD_RIGHT;
  step(200);
  memset(g_pads, 0, sizeof(g_pads));
  step();
  EXPECT(g.planet_sel == WORLD_NETTUNO, "destra tenuta: corre fino a Nettuno e si ferma li'");
}

TEST_CASE("4) su e giu' scelgono la mappa dentro il pianeta") {
  new_game("quattro");
  open_maps(terra(0));
  bool ok = true;
  for (int k = 1; k <= 4; ++k) {
    press(0, PAD_DOWN);
    ok &= g.map_sel == terra(k % 4) && g.planet_sel == WORLD_TERRA;
  }
  EXPECT(ok, "Terra, quattro volte giu': le sue quattro mappe e di nuovo la prima, mai una della Luna");
  press(0, PAD_UP);
  EXPECT(g.map_sel == terra(3) && maps_is_boss(g.map_sel), "su dalla prima: l'arena della Terra");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_LUNA && g.map_sel == luna(0);
  press(0, PAD_UP);
  ok &= g.map_sel == luna(3);
  press(0, PAD_DOWN);
  press(0, PAD_DOWN);
  ok &= g.map_sel == luna(1) && g.planet_sel == WORLD_LUNA;
  EXPECT(ok, "Luna (anche chiusa): su e giu' tra le sue mappe");
  step(15);
  EXPECT(g.map_shown == luna(1), "l'anteprima segue la mappa");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_MARTE && g.map_sel == marte(0);
  press(0, PAD_UP);
  ok &= g.map_sel == marte(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Marte (0.8, chiuso): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_VENERE && g.map_sel == venere(0);
  press(0, PAD_UP);
  ok &= g.map_sel == venere(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Venere (0.9, chiusa): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_MERCURIO && g.map_sel == mercurio(0);
  press(0, PAD_UP);
  ok &= g.map_sel == mercurio(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Mercurio (0.10, chiuso): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_GIOVE && g.map_sel == giove(0);
  press(0, PAD_UP);
  ok &= g.map_sel == giove(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Giove (0.11, chiuso): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_SATURNO && g.map_sel == saturno(0);
  press(0, PAD_UP);
  ok &= g.map_sel == saturno(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Saturno (0.12, chiuso): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_URANO && g.map_sel == urano(0);
  press(0, PAD_UP);
  ok &= g.map_sel == urano(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Urano (0.13, chiuso): su dalla prima, la sua arena");
  press(0, PAD_RIGHT);
  ok = g.planet_sel == WORLD_NETTUNO && g.map_sel == nettuno(0);
  press(0, PAD_UP);
  ok &= g.map_sel == nettuno(3) && maps_is_boss(g.map_sel);
  EXPECT(ok, "Nettuno (0.14, chiuso): su dalla prima, la sua arena");
}

TEST_CASE("5) un pianeta chiuso non si conferma: dice quale boss battere") {
  new_game("cinque");
  open_maps(terra(0));
  for (int k = 0; k < 8; ++k) press(0, PAD_RIGHT);
  memset(g_snd, 0, sizeof(g_snd));
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Nettuno (chiuso), A: si resta li', il suono del no e l'avviso (\"%s\")", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_NETTUNO && g_snd[2] == 1 && g_snd[1] == 0 && g.session.info_t > 0 &&
             !strcmp(g.session.info, "si apre battendo il boss di URANO"),
         buf);
  g.session.info_t = 0;
  memset(g_pads, 0, sizeof(g_pads));
  step();
  game_start_tap(g, 1);
  step();
  EXPECT(g.screen == SC_MAPS && g.session.info_t > 0, "anche con START (di un altro giocatore): non si entra");
  // The closed planet: its maps under the cursor, A gives the notice.
  open_maps(terra(0));
  press(0, PAD_RIGHT);
  bool closed = planet_state(WORLD_LUNA) == PLANET_CLOSED;
  for (int k = 0; k < 4; ++k) closed &= !map_unlocked(luna(k));
  for (int k = 0; k < 4; ++k) {
    g.session.info_t = 0;
    memset(g_snd, 0, sizeof(g_snd));
    press(0, PAD_A);
    closed &= g.screen == SC_MAPS && g_snd[2] == 1 && !strcmp(g.session.info, "si apre battendo il boss di TERRA");
    press(0, PAD_DOWN);
  }
  snprintf(buf, sizeof(buf), "Luna chiusa: nessuna delle sue mappe si gioca, A dice \"%s\"", g.session.info);
  EXPECT(closed, buf);
  // (0.7) Mars, after the Moon: closed until the Moon's boss is beaten.
  open_maps(terra(0));
  press(0, PAD_RIGHT);
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Marte chiusa: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_MARTE && !strcmp(g.session.info, "si apre battendo il boss di LUNA"), buf);
  // (0.8) Venus, after Mars: closed until the boss of Mars is beaten.
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Venere chiusa: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_VENERE && !strcmp(g.session.info, "si apre battendo il boss di MARTE"), buf);
  // (0.9) Mercury, after Venus: closed until the boss of Venus is beaten.
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Mercurio chiuso: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_MERCURIO && !strcmp(g.session.info, "si apre battendo il boss di VENERE"), buf);
  // (0.10) Jupiter, after Mercury: closed until the boss of Mercury is beaten.
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Giove chiuso: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_GIOVE && !strcmp(g.session.info, "si apre battendo il boss di MERCURIO"), buf);
  // (0.11) Saturn, after Jupiter: closed until the boss of Jupiter is beaten.
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Saturno chiuso: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_SATURNO && !strcmp(g.session.info, "si apre battendo il boss di GIOVE"), buf);
  // (0.12) Uranus, after Saturn: closed until the boss of Saturn is beaten.
  press(0, PAD_RIGHT);
  g.session.info_t = 0;
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Urano chiuso: A dice \"%s\"", g.session.info);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_URANO && !strcmp(g.session.info, "si apre battendo il boss di SATURNO"), buf);
  // Terra as before: a closed map says to finish the one before, the open one goes on.
  open_maps(terra(1));
  g.session.info_t = 0;
  press(0, PAD_A);
  EXPECT(g.screen == SC_MAPS && !strcmp(g.session.info, "si apre finendo la mappa prima"), "Terra, mappa chiusa: l'avviso di prima");
  open_maps(terra(0));
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == terra(0) && g_snd[1] == 1, "Terra, mappa aperta: A porta a CHI GIOCA?");
  open_maps(terra(0));
  press(0, PAD_B);
  EXPECT(g.screen == SC_MODE, "B: indietro a COME SI GIOCA?");
}

TEST_CASE("6) il secondo pianeta: chiuso finche' non si batte il boss di quello prima, poi aperto") {
  new_game("sei");
  save_data()->maps_open[WORLD_TERRA] = 4;
  for (int k = 0; k < 3; ++k) save_set_stars(maps_id(terra(k)), 7);
  EXPECT(planet_state(WORLD_LUNA) == PLANET_CLOSED && !map_unlocked(luna(0)), "tutte le mappe della Terra aperte, boss mai battuto: la Luna e' chiusa");
  const bool done = beat_terra_boss();
  snprintf(buf, sizeof(buf), "boss della Terra battuto (%d): mappe.luna=%d, la Luna e' aperta", (int)done, save_data()->maps_open[WORLD_LUNA]);
  EXPECT(done && save_data()->maps_open[WORLD_LUNA] == 1 && planet_state(WORLD_LUNA) == PLANET_OPEN && map_unlocked(luna(0)) && !map_unlocked(luna(1)), buf);
  EXPECT(planet_state(WORLD_MARTE) == PLANET_CLOSED, "Marte resta chiuso (si apre battendo il boss della Luna)");
  // After the end-of-map screen the game goes on to the Moon, and the map menu opens there.
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == luna(0), "dopo la fine dell'arena: CHI GIOCA? sulla prima mappa della Luna");
  press(0, PAD_B);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_LUNA, "B: SCEGLI LA MAPPA aperta sulla Luna");
  press(0, PAD_DOWN);
  g.session.info_t = 0;
  press(0, PAD_A);
  EXPECT(g.screen == SC_MAPS && !strcmp(g.session.info, "si apre finendo la mappa prima"), "seconda mappa della Luna: si apre finendo la prima");
  press(0, PAD_UP);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == luna(0), "prima mappa della Luna: ora si conferma");
  // And it can be played.
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  EXPECT(g.screen == SC_PLAY && g.map_idx == luna(0) && g.L.world == WORLD_LUNA, "si gioca sulla Luna");
}

TEST_CASE("6b) (0.8) Marte: chiuso finche' non si batte il verme della Luna, poi aperto; il viaggio va avanti su Marte") {
  new_game("sei_b");
  save_data()->maps_open[WORLD_TERRA] = 4;
  save_data()->maps_open[WORLD_LUNA] = 4;
  EXPECT(planet_state(WORLD_LUNA) == PLANET_OPEN && planet_state(WORLD_MARTE) == PLANET_CLOSED && !map_unlocked(marte(0)),
         "la Luna aperta con tutte le sue mappe, il verme mai battuto: Marte e' chiuso");
  const bool done = beat_boss(WORLD_LUNA);
  snprintf(buf, sizeof(buf), "verme battuto (%d): mappe.marte=%d, Marte e' aperto con la sua prima mappa", (int)done, save_data()->maps_open[WORLD_MARTE]);
  EXPECT(done && save_data()->maps_open[WORLD_MARTE] == 1 && planet_state(WORLD_MARTE) == PLANET_OPEN && map_unlocked(marte(0)) && !map_unlocked(marte(1)),
         buf);
  EXPECT(planet_state(WORLD_VENERE) == PLANET_CLOSED, "Venere resta chiusa (si apre battendo Fobos e Deimos)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == marte(0), "dopo la fine dell'arena della Luna: CHI GIOCA? sulla prima mappa di Marte");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Marte: mappa %d (%s), pianeta %d, tempeste ogni %d s", g.map_idx, g.L.name, g.L.world, g.L.storm_every);
  EXPECT(g.screen == SC_PLAY && g.map_idx == marte(0) && g.L.world == WORLD_MARTE && g.L.storm_every == 40, buf);
}

TEST_CASE("6c) (0.9) Venere: chiusa finche' non si battono Fobos e Deimos, poi aperta; il viaggio va avanti su Venere") {
  new_game("sei_c");
  save_data()->maps_open[WORLD_TERRA] = 4;
  save_data()->maps_open[WORLD_LUNA] = 4;
  save_data()->maps_open[WORLD_MARTE] = 4;
  EXPECT(planet_state(WORLD_MARTE) == PLANET_OPEN && planet_state(WORLD_VENERE) == PLANET_CLOSED && !map_unlocked(venere(0)),
         "Marte aperto con tutte le sue mappe, Fobos e Deimos mai battuti: Venere e' chiusa");
  const bool done = beat_boss(WORLD_MARTE);
  snprintf(buf, sizeof(buf), "Fobos e Deimos battuti (%d): mappe.venere=%d, Venere e' aperta con la sua prima mappa", (int)done,
           save_data()->maps_open[WORLD_VENERE]);
  EXPECT(done && save_data()->maps_open[WORLD_VENERE] == 1 && planet_state(WORLD_VENERE) == PLANET_OPEN && map_unlocked(venere(0)) &&
             !map_unlocked(venere(1)),
         buf);
  EXPECT(planet_state(WORLD_MERCURIO) == PLANET_CLOSED, "Mercurio resta chiuso (si apre battendo il drago di lava)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == venere(0), "dopo la fine dell'arena di Marte: CHI GIOCA? sulla prima mappa di Venere");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Venere: mappa %d (%s), pianeta %d, la lava sale ogni %d s per %d, %d caselle che bruciano", g.map_idx,
           g.L.name, g.L.world, g.L.flood_every, g.L.flood_len, g.L.hot_cells);
  EXPECT(g.screen == SC_PLAY && g.map_idx == venere(0) && g.L.world == WORLD_VENERE && g.L.flood_every == 35 && g.L.flood_len == 8 &&
             g.L.hot_cells > 0 && g.L.storm_every == 0,
         buf);
}

TEST_CASE("6d) (0.10) Mercurio: chiuso finche' non si batte il drago di lava, poi aperto; il viaggio va avanti su Mercurio") {
  new_game("sei_d");
  for (int w = WORLD_TERRA; w <= WORLD_VENERE; ++w) save_data()->maps_open[w] = 4;
  EXPECT(planet_state(WORLD_VENERE) == PLANET_OPEN && planet_state(WORLD_MERCURIO) == PLANET_CLOSED && !map_unlocked(mercurio(0)),
         "Venere aperta con tutte le sue mappe, il drago mai battuto: Mercurio e' chiuso");
  const bool done = beat_boss(WORLD_VENERE);
  snprintf(buf, sizeof(buf), "il drago battuto (%d): mappe.mercurio=%d, Mercurio e' aperto con la sua prima mappa", (int)done,
           save_data()->maps_open[WORLD_MERCURIO]);
  EXPECT(done && save_data()->maps_open[WORLD_MERCURIO] == 1 && planet_state(WORLD_MERCURIO) == PLANET_OPEN && map_unlocked(mercurio(0)) &&
             !map_unlocked(mercurio(1)),
         buf);
  EXPECT(planet_state(WORLD_GIOVE) == PLANET_CLOSED && !hero_playable(g, CH_LESTO), "Giove resta chiuso e Lesto anche (si aprono battendo il messaggero)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == mercurio(0), "dopo la fine dell'arena di Venere: CHI GIOCA? sulla prima mappa di Mercurio");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Mercurio: mappa %d (%s), pianeta %d, il sole ogni %d s per %d", g.map_idx, g.L.name, g.L.world, g.L.sun_every,
           g.L.sun_len);
  EXPECT(g.screen == SC_PLAY && g.map_idx == mercurio(0) && g.L.world == WORLD_MERCURIO && g.L.sun_every == 40 && g.L.sun_len == 8 &&
             g.L.storm_every == 0 && g.L.flood_every == 0,
         buf);
}

TEST_CASE("6e) (0.10) Lesto: chiuso come prima finche' non si batte il messaggero; poi la sua scheda e' aperta, si sceglie e gioca") {
  new_game("sei_e");
  for (int w = WORLD_TERRA; w <= WORLD_MERCURIO; ++w) save_data()->maps_open[w] = 4;
  open_chars(terra(0), 1, "4");
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Mercurio aperto, il messaggero mai battuto: Lesto chiuso, A dice \"%s\"", g.session.info);
  EXPECT(!hero_playable(g, CH_LESTO) && g.hero_cur[0] == CH_LESTO && !g.ready[0] && g_snd[2] == 1 &&
             !strcmp(g.session.info, "LESTO si sblocca battendo il boss di MERCURIO"),
         buf);
  const bool done = beat_boss(WORLD_MERCURIO);
  snprintf(buf, sizeof(buf), "il messaggero battuto (%d): Lesto si gioca, Giove aperto (mappe.giove=%d)", (int)done, save_data()->maps_open[WORLD_GIOVE]);
  EXPECT(done && hero_playable(g, CH_LESTO) && planet_state(WORLD_GIOVE) == PLANET_OPEN, buf);
  open_chars(terra(0), 1, "4");
  press(0, PAD_A);
  EXPECT(g.ready[0] && g.pick[0] == CH_LESTO, "CHI GIOCA?: Lesto pronto");
  step(80);
  snprintf(buf, sizeof(buf), "si gioca con Lesto (%d), 90 di vita (%.0f)", g.pl[0].ch, (double)g.pl[0].hp_max);
  EXPECT(g.screen == SC_PLAY && g.pl[0].active && g.pl[0].ch == CH_LESTO && g.pl[0].hp_max == 90.0f, buf);
}

TEST_CASE("6f) (0.11) Giove: chiuso finche' non si batte il messaggero alato, poi aperto; il viaggio va avanti su Giove, con le raffiche") {
  new_game("sei_f");
  for (int w = WORLD_TERRA; w <= WORLD_MERCURIO; ++w) save_data()->maps_open[w] = 4;
  EXPECT(planet_state(WORLD_MERCURIO) == PLANET_OPEN && planet_state(WORLD_GIOVE) == PLANET_CLOSED && !map_unlocked(giove(0)),
         "Mercurio aperto con tutte le sue mappe, il messaggero mai battuto: Giove e' chiuso");
  const bool done = beat_boss(WORLD_MERCURIO);
  snprintf(buf, sizeof(buf), "il messaggero battuto (%d): mappe.giove=%d, Giove e' aperto con la sua prima mappa", (int)done,
           save_data()->maps_open[WORLD_GIOVE]);
  EXPECT(done && save_data()->maps_open[WORLD_GIOVE] == 1 && planet_state(WORLD_GIOVE) == PLANET_OPEN && map_unlocked(giove(0)) && !map_unlocked(giove(1)),
         buf);
  EXPECT(planet_state(WORLD_SATURNO) == PLANET_CLOSED && !hero_playable(g, CH_NEMBO), "Saturno resta chiuso e Nembo anche (si aprono battendo la macchia)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == giove(0), "dopo la fine dell'arena di Mercurio: CHI GIOCA? sulla prima mappa di Giove");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Giove: mappa %d (%s), pianeta %d, una raffica ogni %d s per %d, %d correnti", g.map_idx, g.L.name, g.L.world,
           g.L.gust_every, g.L.gust_len, g.L.ndrafts);
  EXPECT(g.screen == SC_PLAY && g.map_idx == giove(0) && g.L.world == WORLD_GIOVE && g.L.gust_every == 30 && g.L.gust_len == 4 && g.L.ndrafts > 0 &&
             g.L.sun_every == 0 && g.L.storm_every == 0 && g.L.flood_every == 0,
         buf);
}

TEST_CASE("6g) (0.11) Nembo: chiuso come prima finche' non si batte la Grande Macchia Rossa; poi la sua scheda e' aperta, si sceglie e gioca") {
  new_game("sei_g");
  for (int w = WORLD_TERRA; w <= WORLD_GIOVE; ++w) save_data()->maps_open[w] = 4;
  open_chars(terra(0), 1, "5");
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Giove aperto, la macchia mai battuta: Nembo chiuso, A dice \"%s\"", g.session.info);
  EXPECT(!hero_playable(g, CH_NEMBO) && g.hero_cur[0] == CH_NEMBO && !g.ready[0] && g_snd[2] == 1 &&
             !strcmp(g.session.info, "NEMBO si sblocca battendo il boss di GIOVE"),
         buf);
  const bool done = beat_boss(WORLD_GIOVE);
  snprintf(buf, sizeof(buf), "la macchia battuta (%d): Nembo si gioca, Saturno aperto (mappe.saturno=%d)", (int)done, save_data()->maps_open[WORLD_SATURNO]);
  EXPECT(done && hero_playable(g, CH_NEMBO) && planet_state(WORLD_SATURNO) == PLANET_OPEN, buf);
  open_chars(terra(0), 1, "5");
  press(0, PAD_A);
  EXPECT(g.ready[0] && g.pick[0] == CH_NEMBO, "CHI GIOCA?: Nembo pronto");
  step(80);
  snprintf(buf, sizeof(buf), "si gioca con Nembo (%d), 100 di vita (%.0f), 4,8 m/s", g.pl[0].ch, (double)g.pl[0].hp_max);
  EXPECT(g.screen == SC_PLAY && g.pl[0].active && g.pl[0].ch == CH_NEMBO && g.pl[0].hp_max == 100.0f && CHARS[CH_NEMBO].speed == 4.8f, buf);
}

TEST_CASE("6h) (0.12) Saturno: chiuso finche' non si batte la Grande Macchia Rossa, poi aperto; il viaggio va avanti su Saturno, con i blocchi") {
  new_game("sei_h");
  for (int w = WORLD_TERRA; w <= WORLD_GIOVE; ++w) save_data()->maps_open[w] = 4;
  EXPECT(planet_state(WORLD_GIOVE) == PLANET_OPEN && planet_state(WORLD_SATURNO) == PLANET_CLOSED && !map_unlocked(saturno(0)),
         "Giove aperto con tutte le sue mappe, la macchia mai battuta: Saturno e' chiuso");
  const bool done = beat_boss(WORLD_GIOVE);
  snprintf(buf, sizeof(buf), "la macchia battuta (%d): mappe.saturno=%d, Saturno e' aperto con la sua prima mappa", (int)done,
           save_data()->maps_open[WORLD_SATURNO]);
  EXPECT(done && save_data()->maps_open[WORLD_SATURNO] == 1 && planet_state(WORLD_SATURNO) == PLANET_OPEN && map_unlocked(saturno(0)) &&
             !map_unlocked(saturno(1)),
         buf);
  EXPECT(planet_state(WORLD_URANO) == PLANET_CLOSED && !hero_playable(g, CH_ANELLO), "Urano resta chiuso e Anello anche (si aprono battendo il Guardiano)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == saturno(0), "dopo la fine dell'arena di Giove: CHI GIOCA? sulla prima mappa di Saturno");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Saturno: mappa %d (%s), pianeta %d, %d blocchi che scivolano, nessuna raffica", g.map_idx, g.L.name, g.L.world, g.L.nslides);
  EXPECT(g.screen == SC_PLAY && g.map_idx == saturno(0) && g.L.world == WORLD_SATURNO && g.L.nslides > 0 && g.L.gust_every == 0 && g.L.ndrafts == 0, buf);
}

TEST_CASE("6i) (0.12) Anello: chiuso come prima finche' non si batte il Guardiano degli Anelli; poi la sua scheda e' aperta, si sceglie e gioca") {
  new_game("sei_i");
  for (int w = WORLD_TERRA; w <= WORLD_SATURNO; ++w) save_data()->maps_open[w] = 4;
  open_chars(terra(0), 1, "6");
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Saturno aperto, il Guardiano mai battuto: Anello chiuso, A dice \"%s\"", g.session.info);
  EXPECT(!hero_playable(g, CH_ANELLO) && g.hero_cur[0] == CH_ANELLO && !g.ready[0] && g_snd[2] == 1 &&
             !strcmp(g.session.info, "ANELLO si sblocca battendo il boss di SATURNO"),
         buf);
  const bool done = beat_boss(WORLD_SATURNO);
  snprintf(buf, sizeof(buf), "il Guardiano battuto (%d): Anello si gioca, Urano aperto (mappe.urano=%d)", (int)done, save_data()->maps_open[WORLD_URANO]);
  EXPECT(done && hero_playable(g, CH_ANELLO) && planet_state(WORLD_URANO) == PLANET_OPEN, buf);
  open_chars(terra(0), 1, "6");
  press(0, PAD_A);
  EXPECT(g.ready[0] && g.pick[0] == CH_ANELLO, "CHI GIOCA?: Anello pronto");
  step(80);
  snprintf(buf, sizeof(buf), "si gioca con Anello (%d), 95 di vita (%.0f), 5 m/s", g.pl[0].ch, (double)g.pl[0].hp_max);
  EXPECT(g.screen == SC_PLAY && g.pl[0].active && g.pl[0].ch == CH_ANELLO && g.pl[0].hp_max == 95.0f && CHARS[CH_ANELLO].speed == 5.0f, buf);
}

TEST_CASE("6l) (0.13) Urano: chiuso finche' non si batte il Guardiano, poi aperto; il viaggio va avanti su Urano, con il ghiaccio liscio") {
  new_game("sei_l");
  for (int w = WORLD_TERRA; w <= WORLD_SATURNO; ++w) save_data()->maps_open[w] = 4;
  EXPECT(planet_state(WORLD_SATURNO) == PLANET_OPEN && planet_state(WORLD_URANO) == PLANET_CLOSED && !map_unlocked(urano(0)),
         "Saturno aperto con tutte le sue mappe, il Guardiano mai battuto: Urano e' chiuso");
  const bool done = beat_boss(WORLD_SATURNO);
  snprintf(buf, sizeof(buf), "il Guardiano battuto (%d): mappe.urano=%d, Urano e' aperto con la sua prima mappa", (int)done, save_data()->maps_open[WORLD_URANO]);
  EXPECT(done && save_data()->maps_open[WORLD_URANO] == 1 && planet_state(WORLD_URANO) == PLANET_OPEN && map_unlocked(urano(0)) && !map_unlocked(urano(1)), buf);
  EXPECT(!hero_playable(g, CH_ROTOLO), "Rotolo resta chiuso (si apre battendo lo yeti)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == urano(0), "dopo la fine dell'arena di Saturno: CHI GIOCA? sulla prima mappa di Urano");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Urano: mappa %d (%s), pianeta %d, %d caselle di ghiaccio liscio, nessun blocco che scivola", g.map_idx, g.L.name,
           g.L.world, g.L.ice_cells);
  EXPECT(g.screen == SC_PLAY && g.map_idx == urano(0) && g.L.world == WORLD_URANO && g.L.ice_cells > 0 && g.L.nslides == 0, buf);
}

TEST_CASE("6m) (0.13) Rotolo: chiuso come prima finche' non si batte lo yeti; poi la sua scheda e' aperta, si sceglie e gioca") {
  new_game("sei_m");
  for (int w = WORLD_TERRA; w <= WORLD_URANO; ++w) save_data()->maps_open[w] = 4;
  open_chars(terra(0), 1, "7");
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Urano aperto, lo yeti mai battuto: Rotolo chiuso, A dice \"%s\"", g.session.info);
  EXPECT(!hero_playable(g, CH_ROTOLO) && g.hero_cur[0] == CH_ROTOLO && !g.ready[0] && g_snd[2] == 1 &&
             !strcmp(g.session.info, "ROTOLO si sblocca battendo il boss di URANO"),
         buf);
  const bool done = beat_boss(WORLD_URANO);
  EXPECT(done && hero_playable(g, CH_ROTOLO) && planet_state(WORLD_NETTUNO) == PLANET_OPEN, "lo yeti battuto: Rotolo si gioca; Nettuno e' aperto");
  open_chars(terra(0), 1, "7");
  press(0, PAD_A);
  EXPECT(g.ready[0] && g.pick[0] == CH_ROTOLO, "CHI GIOCA?: Rotolo pronto");
  step(80);
  snprintf(buf, sizeof(buf), "si gioca con Rotolo (%d), 125 di vita (%.0f), 4,7 m/s", g.pl[0].ch, (double)g.pl[0].hp_max);
  EXPECT(g.screen == SC_PLAY && g.pl[0].active && g.pl[0].ch == CH_ROTOLO && g.pl[0].hp_max == 125.0f && CHARS[CH_ROTOLO].speed == 4.7f, buf);
}

TEST_CASE("6n) (0.14) Nettuno: chiuso finche' non si batte lo yeti, poi aperto; il viaggio va avanti su Nettuno, con le correnti") {
  new_game("sei_n");
  for (int w = WORLD_TERRA; w <= WORLD_URANO; ++w) save_data()->maps_open[w] = 4;
  EXPECT(planet_state(WORLD_URANO) == PLANET_OPEN && planet_state(WORLD_NETTUNO) == PLANET_CLOSED && !map_unlocked(nettuno(0)),
         "Urano aperto con tutte le sue mappe, lo yeti mai battuto: Nettuno e' chiuso");
  const bool done = beat_boss(WORLD_URANO);
  snprintf(buf, sizeof(buf), "lo yeti battuto (%d): mappe.nettuno=%d, Nettuno e' aperto con la sua prima mappa", (int)done, save_data()->maps_open[WORLD_NETTUNO]);
  EXPECT(done && save_data()->maps_open[WORLD_NETTUNO] == 1 && planet_state(WORLD_NETTUNO) == PLANET_OPEN && map_unlocked(nettuno(0)) && !map_unlocked(nettuno(1)), buf);
  EXPECT(!hero_playable(g, CH_MAREA), "Marea resta chiusa (si apre battendo il Kraken)");
  step(400);
  press(0, PAD_A);
  EXPECT(g.screen == SC_CHARS && g.map_sel == nettuno(0), "dopo la fine dell'arena di Urano: CHI GIOCA? sulla prima mappa di Nettuno");
  press(0, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "si gioca su Nettuno: mappa %d (%s), pianeta %d, %d caselle di corrente, niente ghiaccio liscio", g.map_idx, g.L.name, g.L.world,
           g.L.flow_cells);
  EXPECT(g.screen == SC_PLAY && g.map_idx == nettuno(0) && g.L.world == WORLD_NETTUNO && g.L.flow_cells > 0 && g.L.ice_cells == 0, buf);
}

TEST_CASE("6o) (0.14) Marea: chiusa come gli altri finche' non si batte il Kraken, l'ultimo boss; poi si sceglie e gioca; il viaggio e' finito") {
  new_game("sei_o");
  for (int w = WORLD_TERRA; w <= WORLD_NETTUNO; ++w) save_data()->maps_open[w] = 4;
  open_chars(terra(0), 1, "8");
  memset(g_snd, 0, sizeof(g_snd));
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "Nettuno aperto, il Kraken mai battuto: Marea chiusa, A dice \"%s\"", g.session.info);
  EXPECT(!hero_playable(g, CH_MAREA) && g.hero_cur[0] == CH_MAREA && !g.ready[0] && g_snd[2] == 1 &&
             !strcmp(g.session.info, "MAREA si sblocca battendo il boss di NETTUNO"),
         buf);
  const bool done = beat_boss(WORLD_NETTUNO);
  step(400);
  EXPECT(done && hero_playable(g, CH_MAREA), "il Kraken battuto: Marea si gioca");
  press(0, PAD_A);
  snprintf(buf, sizeof(buf), "dopo l'ultima arena del viaggio il gioco va avanti (schermata %d, mappa %d)", g.screen, g.map_sel);
  EXPECT(g.screen != SC_PLAY || g.phase != PH_MAP_DONE, buf);
  open_chars(terra(0), 1, "8");
  press(0, PAD_A);
  EXPECT(g.ready[0] && g.pick[0] == CH_MAREA, "CHI GIOCA?: Marea pronta");
  step(80);
  snprintf(buf, sizeof(buf), "si gioca con Marea (%d), %.0f di vita, %.1f m/s", g.pl[0].ch, (double)g.pl[0].hp_max, (double)CHARS[CH_MAREA].speed);
  EXPECT(g.screen == SC_PLAY && g.pl[0].active && g.pl[0].ch == CH_MAREA && g.pl[0].hp_max == CHARS[CH_MAREA].hp, buf);
}

TEST_CASE("7) il giro degli eroi comprende i cinque ancora chiusi") {
  new_game("sette");
  EXPECT(NHEROES == 9 && NCHARS == NHEROES && NHEROES_START == 4,
         "nove eroi, tutti in CHARS (Lesto, Nembo, Anello, Rotolo e Marea con i loro pianeti, dalla 0.10 alla 0.14)");
  static const char* const NAMES[5] = { "LESTO", "NEMBO", "ANELLO", "ROTOLO", "MAREA" };
  const bool names = !strcmp(CHARS[CH_LESTO].name, NAMES[0]) && !strcmp(CHARS[CH_LESTO].who, "goccia d'argento vivo") &&
               !strcmp(CHARS[CH_NEMBO].name, NAMES[1]) && !strcmp(CHARS[CH_NEMBO].who, "nuvola di tempesta") &&
               !strcmp(CHARS[CH_ANELLO].name, NAMES[2]) && CHARS[CH_ANELLO].who[0] != 0 &&
               !strcmp(CHARS[CH_ROTOLO].name, NAMES[3]) && CHARS[CH_ROTOLO].who[0] != 0 &&
               !strcmp(CHARS[CH_MAREA].name, NAMES[4]) && CHARS[CH_MAREA].who[0] != 0;
  EXPECT(names, "Lesto, Nembo, Anello, Rotolo e Marea, con la loro riga, nell'ordine dei loro pianeti (Mercurio... Nettuno)");
  open_chars(terra(0), 1, NULL);
  EXPECT(g.joined[0] && g.hero_cur[0] == CH_ASTRO && g.pick[0] == CH_ASTRO, "il giocatore 1 entra: cursore su Astro");
  bool ok = true;
  static const int PICK[9] = { 1, 2, 3, 3, 3, 3, 3, 3, 0 };       // the last playable hero the cursor was on
  for (int k = 0; k < 9; ++k) {
    press(0, PAD_RIGHT);
    ok &= g.hero_cur[0] == (k + 1) % NHEROES && g.pick[0] == PICK[k];
  }
  EXPECT(ok, "nove volte destra: Mochi, Marzio, Zolfo, Lesto, Nembo, Anello, Rotolo, Marea e di nuovo Astro; pick resta su un eroe giocabile");
  press(0, PAD_LEFT);
  EXPECT(g.hero_cur[0] == NHEROES - 1 && g.pick[0] == CH_ASTRO, "sinistra da Astro: Marea (chiuso), pick resta Astro");
  press(0, PAD_LEFT);
  press(0, PAD_LEFT);
  press(0, PAD_LEFT);
  press(0, PAD_LEFT);
  press(0, PAD_LEFT);
  EXPECT(g.hero_cur[0] == CH_ZOLFO && g.pick[0] == CH_ZOLFO, "ancora sinistra fino a Zolfo: pick lo segue");
}

TEST_CASE("8) un eroe chiuso non si conferma in nessun modo") {
  new_game("otto");
  bool never = true;
  char first[256] = "";
  for (int hero = NHEROES_START; hero < NHEROES; ++hero) {
    const char heroes[2] = { (char)('0' + hero), 0 };
    open_chars(terra(0), 1, heroes);
    never &= g.hero_cur[0] == hero && !g.ready[0];
    memset(g_snd, 0, sizeof(g_snd));
    press(0, PAD_A);
    never &= !g.ready[0] && g_snd[2] == 1 && g_snd[1] == 0 && g.session.info_t > 0;
    if (hero == NHEROES_START) snprintf(first, sizeof(first), "%s", g.session.info);
    game_start_tap(g, 0);
    step();
    never &= !g.ready[0];
    step(3 * 60);
    never &= g.screen == SC_CHARS && !g.pl[0].active && g.chars_t == 0;
  }
  snprintf(buf, sizeof(buf), "A e START su ognuno dei cinque: mai pronto, il suono del no, l'avviso (\"%s\"), la partita non parte", first);
  EXPECT(never && !strcmp(first, "LESTO si sblocca battendo il boss di MERCURIO"), buf);
  // With others ready the game waits for whoever is on a closed hero.
  open_chars(terra(0), 3, "187");
  press(0, PAD_A);
  press(1, PAD_A);
  press(2, PAD_A);
  step(3 * 60);
  EXPECT(g.screen == SC_CHARS && g.ready[0] && !g.ready[1] && !g.ready[2], "tre giocatori, due su eroi chiusi: solo il primo e' pronto, non si parte");
  press(1, PAD_RIGHT);        // from Marea round to Astro
  press(1, PAD_A);
  for (int k = 0; k < 5; ++k) press(2, PAD_LEFT);     // from Rotolo back to Marzio
  press(2, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "scelti eroi giocabili, si parte con Mochi, Astro e Marzio (%d %d %d)", g.pl[0].ch, g.pl[1].ch, g.pl[2].ch);
  EXPECT(g.screen == SC_PLAY && g.pl[0].ch == CH_MOCHI && g.pl[1].ch == CH_ASTRO && g.pl[2].ch == CH_MARZIO, buf);
}

// Every player in a game has a hero of CHARS that can be played.
static bool all_playable(void) {
  bool ok = true;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    ok &= g.pick[i] >= 0 && g.pick[i] < NCHARS && hero_playable(g, g.pick[i]);
    if (g.pl[i].active) ok &= g.pl[i].ch < NCHARS && hero_playable(g, g.pl[i].ch);
  }
  return ok;
}

TEST_CASE("9) quello che entra in partita e' sempre un eroe giocabile") {
  new_game("nove");
  // The menu state forced by hand (it cannot happen with the pads): ready on a closed hero.
  open_chars(terra(0), 2, "26");
  g.ready[0] = g.ready[1] = true;
  step(80);
  snprintf(buf, sizeof(buf), "pronto forzato con il cursore su Anello: entra l'ultimo eroe giocabile scelto (%d)", g.pl[1].ch);
  EXPECT(g.screen == SC_PLAY && g.pl[0].ch == CH_MARZIO && g.pl[1].ch == CH_ZOLFO && all_playable(), buf);
  // pick itself forced beyond the playable heroes.
  open_chars(terra(0), 4, "0123");
  g.pick[0] = 7;
  g.pick[1] = NHEROES + 3;
  g.pick[2] = -2;
  g.pick[3] = NCHARS;
  for (int i = 0; i < 4; ++i) g.ready[i] = true;
  step(80);
  snprintf(buf, sizeof(buf), "pick forzato a 7, 12, -2 e %d: in partita entrano eroi giocabili (%d %d %d %d)", NCHARS, g.pl[0].ch, g.pl[1].ch, g.pl[2].ch,
           g.pl[3].ch);
  bool ok = g.screen == SC_PLAY;
  for (int i = 0; i < 4; ++i) ok &= g.pl[i].active && g.pl[i].ch < NCHARS && hero_playable(g, g.pl[i].ch);
  EXPECT(ok, buf);
  // Opening the screen puts every cursor back on a playable hero.
  game_init(g);
  for (int i = 0; i < 4; ++i) g.pick[i] = g.hero_cur[i] = 5 + i;
  go_screen(g, SC_CHARS);
  ok = true;
  for (int i = 0; i < 4; ++i) ok &= hero_playable(g, g.pick[i]) && g.hero_cur[i] == g.pick[i];
  EXPECT(ok, "aprendo CHI GIOCA? con valori sbagliati: cursori e pick tornano su eroi giocabili");
  // Quick start (tests, PUPAZZI_MAPPA): only the heroes of CHARS.
  game_init(g);
  game_quick_start(g, terra(0), 4, "9999");
  step(3);
  EXPECT(g.screen == SC_PLAY && all_playable(), "partita rapida chiesta con eroi che non ci sono (\"9999\"): entrano eroi giocabili");
  // Bots: they only press A; from the usual start they play, and with the cursors left on closed
  // heroes they never get in.
  game_init(g);
  go_screen(g, SC_CHARS);
  for (int f = 0; f < 600 && g.screen != SC_PLAY; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 4);
    game_update(g, pads);
  }
  EXPECT(g.screen == SC_PLAY && count_active(g) == 4 && all_playable(), "quattro giocatori automatici: entrano in partita con eroi giocabili");
  game_init(g);
  open_chars(terra(0), 4, "4568");
  for (int f = 0; f < 600; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 4);
    game_update(g, pads);
  }
  EXPECT(g.screen == SC_CHARS && count_active(g) == 0 && all_playable(), "giocatori automatici lasciati su eroi chiusi: non entrano mai");
  // LAN start: the same menus on every console, from the reset.
  game_init(g);
  g.planet_sel = WORLD_GIOVE;
  for (int i = 0; i < 4; ++i) { g.hero_cur[i] = 8; g.pick[i] = 6; }
  NetStart s;
  memset(&s, 0, sizeof(s));
  s.seed = 1234u;
  s.local = 0;
  s.consoles = 3;
  s.map_sel = terra(0);
  game_net_begin(g, &s);
  ok = g.screen == SC_MODE && g.planet_sel == WORLD_TERRA;
  for (int i = 0; i < 4; ++i) ok &= g.pick[i] == i % NCHARS && g.hero_cur[i] == g.pick[i];
  EXPECT(ok, "partita in rete che comincia: pianeta e cursori degli eroi azzerati come map_sel e pick");
  memset(g_pads, 0, sizeof(g_pads));
  step(2);
  press(0, PAD_A);
  EXPECT(g.screen == SC_MAPS && g.planet_sel == WORLD_TERRA, "in rete: SCEGLI LA MAPPA sul pianeta della mappa di chi ha creato la partita");
  press(0, PAD_A);
  press(0, PAD_A);
  press(1, PAD_A);
  press(1, PAD_LEFT);          // player 2 looks at Astro, then goes on a closed hero and back
  press(1, PAD_LEFT);
  press(1, PAD_A);
  const bool refused = !g.ready[1];
  press(1, PAD_RIGHT);
  press(1, PAD_A);
  press(0, PAD_A);
  step(80);
  snprintf(buf, sizeof(buf), "in rete dai menu: l'eroe chiuso rifiutato (%d), poi in partita con eroi giocabili (%d %d)", (int)refused, g.pl[0].ch, g.pl[1].ch);
  EXPECT(refused && g.screen == SC_PLAY && g.pl[0].active && g.pl[1].active && all_playable(), buf);
  game_net_end(g, NE_NONE, true);
}

TEST_CASE("10) la regola dello sblocco") {
  new_game("dieci");
  bool ok = true;
  for (int h = 0; h < NHEROES_START; ++h) ok &= hero_playable(g, h);
  EXPECT(ok, "i quattro eroi di sempre si giocano");
  ok = true;
  for (int h = NHEROES_START; h < NHEROES; ++h) ok &= !hero_playable(g, h);
  EXPECT(ok, "Lesto (in CHARS dalla 0.10), Nembo (dalla 0.11), Anello (dalla 0.12), Rotolo (dalla 0.13) e Marea (dalla 0.14) no");
  EXPECT(!hero_playable(g, -1) && !hero_playable(g, NHEROES) && !hero_playable(g, 1000), "fuori dai limiti: no");
  // (0.10) Lesto opens with the boss of his planet beaten: the first star of the arena of Mercury, or Jupiter open, or a
  // later round of Mercury. The others do not yet: they arrive with their planets.
  save_set_stars(maps_id(mercurio(3)), SAVE_STAR_DONE);
  EXPECT(hero_playable(g, CH_LESTO), "Lesto si gioca con l'arena di Mercurio finita (la sua prima stella)");
  save_set_stars(maps_id(mercurio(3)), 0);
  save_data()->giro[WORLD_MERCURIO] = 2;
  EXPECT(hero_playable(g, CH_LESTO), "... o con il giro 2 di Mercurio (le stelle del giro nuovo ripartono da zero)");
  save_data()->giro[WORLD_MERCURIO] = 1;
  // (0.11) Nembo the same with the Great Red Spot: the first star of the arena of Jupiter, or a later round of Jupiter (or
  // Saturn open, below).
  EXPECT(!hero_playable(g, CH_NEMBO), "Nembo no, ancora");
  save_set_stars(maps_id(giove(3)), SAVE_STAR_DONE);
  EXPECT(hero_playable(g, CH_NEMBO), "Nembo si gioca con l'arena di Giove finita (la sua prima stella)");
  save_set_stars(maps_id(giove(3)), 0);
  save_data()->giro[WORLD_GIOVE] = 2;
  EXPECT(hero_playable(g, CH_NEMBO), "... o con il giro 2 di Giove");
  save_data()->giro[WORLD_GIOVE] = 1;
  // (0.12) Anello the same with the Guardian of the Rings.
  EXPECT(!hero_playable(g, CH_ANELLO), "Anello no, ancora");
  save_set_stars(maps_id(saturno(3)), SAVE_STAR_DONE);
  EXPECT(hero_playable(g, CH_ANELLO), "Anello si gioca con l'arena di Saturno finita (la sua prima stella)");
  save_set_stars(maps_id(saturno(3)), 0);
  save_data()->giro[WORLD_SATURNO] = 2;
  EXPECT(hero_playable(g, CH_ANELLO), "... o con il giro 2 di Saturno");
  // (0.13) Rotolo the same with the yeti.
  EXPECT(!hero_playable(g, CH_ROTOLO), "Rotolo no, ancora");
  save_set_stars(maps_id(urano(3)), SAVE_STAR_DONE);
  EXPECT(hero_playable(g, CH_ROTOLO), "Rotolo si gioca con l'arena di Urano finita (la sua prima stella)");
  save_set_stars(maps_id(urano(3)), 0);
  save_data()->giro[WORLD_URANO] = 2;
  EXPECT(hero_playable(g, CH_ROTOLO), "... o con il giro 2 di Urano");
  save_data()->giro[WORLD_URANO] = 1;
  // (0.14) Marea the same with the Kraken; no planet after hers: the star or the round only.
  EXPECT(!hero_playable(g, CH_MAREA), "Marea no, ancora");
  save_set_stars(maps_id(nettuno(3)), SAVE_STAR_DONE);
  EXPECT(hero_playable(g, CH_MAREA), "Marea si gioca con l'arena di Nettuno finita (la sua prima stella)");
  save_set_stars(maps_id(nettuno(3)), 0);
  save_data()->giro[WORLD_NETTUNO] = 2;
  EXPECT(hero_playable(g, CH_MAREA), "... o con il giro 2 di Nettuno");
  save_data()->giro[WORLD_NETTUNO] = 1;
  save_data()->giro[WORLD_SATURNO] = 1;
  for (int w = 0; w < NWORLDS; ++w) save_data()->maps_open[w] = 4;
  ok = hero_playable(g, CH_LESTO) && hero_playable(g, CH_NEMBO) && hero_playable(g, CH_ANELLO) && hero_playable(g, CH_ROTOLO);
  ok &= !hero_playable(g, CH_MAREA);
  EXPECT(ok, "con tutti i pianeti aperti nel salvataggio Lesto, Nembo, Anello e Rotolo si giocano (i pianeti dopo i loro aperti: i loro boss sono battuti), "
             "Marea no: dopo il suo pianeta non ce n'e' un altro, conta il Kraken battuto");
  ok = true;
  for (int h = 0; h < CH_MAREA; ++h)
    for (int i = 0; i < MAX_PLAYERS; ++i) ok &= hero_or_playable(g, h, i) == h;
  for (int h = -3; h < NHEROES + 3; ++h)
    for (int i = -1; i < MAX_PLAYERS + 1; ++i) ok &= hero_playable(g, hero_or_playable(g, h, i));
  EXPECT(ok && hero_or_playable(g, 8, 2) == CH_MARZIO, "hero_or_playable: l'eroe se e' giocabile, altrimenti uno giocabile (dal posto del giocatore)");
}

TEST_CASE("11) impaginazione di SCEGLI LA MAPPA nelle 7 lingue, con ogni pianeta") {
  for (int pass = 0; pass < 2; ++pass) {
    new_game(pass ? "undici_b" : "undici_a");
    if (pass) {
      // The Moon open and partly played, the Earth at its last round with all the stars.
      save_data()->maps_open[WORLD_TERRA] = 4;
      save_data()->maps_open[WORLD_LUNA] = 3;
      save_data()->giro[WORLD_TERRA] = SAVE_GIRO_MAX;
      for (int k = 0; k < 4; ++k) save_set_stars(maps_id(terra(k)), 7);
      save_set_stars(maps_id(luna(0)), 5);
    }
    for (int l = 0; l < NLANGS; ++l) {
      lang_set(l);
      int bad = 0;
      char first[400] = "";
      for (int w = 0; w < NWORLDS; ++w) {
        const int nm = world_maps(w);
        for (int k = 0; k < (nm > 0 ? nm : 1); ++k) {
          open_maps(terra(0));
          for (int t = 0; t < w; ++t) press(0, PAD_RIGHT);
          for (int t = 0; t < k; ++t) press(0, PAD_DOWN);
          for (int notice = 0; notice < 2; ++notice) {
            if (notice) press(0, PAD_A);
            if (g.screen != SC_MAPS) continue;
            char why[300];
            const char* out = "";
            const bool ok = maps_layout_ok(g, why, sizeof(why)) && hud_inside(&out);
            if (!ok && !bad++) snprintf(first, sizeof(first), " (%s: %s%s)", WORLD_NAMES[w], why, out);
          }
        }
      }
      snprintf(buf, sizeof(buf), "%s, %s: i nove pianeti, ogni mappa sotto il cursore, con e senza avviso%s", save_lang_id(l),
               pass ? "Luna aperta" : "partita nuova", first);
      EXPECT(bad == 0, buf);
    }
  }
  lang_set(LANG_IT);
}

TEST_CASE("12) impaginazione di CHI GIOCA? nelle 7 lingue, da 1 a 4 giocatori, con ogni eroe") {
  new_game("dodici");
  for (int l = 0; l < NLANGS; ++l) {
    lang_set(l);
    int bad = 0, seen = 0;
    char first[400] = "";
    for (int n = 1; n <= MAX_PLAYERS; ++n)
      for (int hero = 0; hero < NHEROES; ++hero) {
        // Player k on hero + k: all the heroes pass under every player's cursor, closed ones too.
        char heroes[5] = { 0, 0, 0, 0, 0 };
        for (int k = 0; k < n; ++k) heroes[k] = (char)('0' + (hero + k) % NHEROES);
        open_chars(terra(0), n, heroes);
        for (int notice = 0; notice < 2; ++notice) {
          if (notice) {
            for (int k = 0; k < n; ++k)
              if (!hero_playable(g, g.hero_cur[k])) { press(k, PAD_A); break; }
            if (g.session.info_t <= 0) continue;
          }
          char why[300];
          const char* out = "";
          const bool ok = chars_layout_ok(g, why, sizeof(why)) && hud_inside(&out);
          seen++;
          if (!ok && !bad++) snprintf(first, sizeof(first), " (%d giocatori, eroe %d: %s%s)", n, hero, why, out);
        }
      }
    snprintf(buf, sizeof(buf), "%s: %d schermate, eroi giocabili e chiusi, livello fino a %d, con e senza avviso%s", save_lang_id(l), seen,
             HERO_LEVEL_MAX, first);
    EXPECT(bad == 0, buf);
  }
  lang_set(LANG_IT);
  // The checks do find a text that does not fit.
  open_chars(terra(0), 1, "0");
  char why[300];
  const float w = hud_text_w(HF_S13, tr(CHARS[0].special), 0.3f);
  EXPECT(chars_layout_ok(g, why, sizeof(why)) && w > 20.0f && w < 400.0f, "il controllo: lo speciale di Astro sta nel suo riquadro");
}

// One step of the scripted menu run: pads from a table, then everything that defines the menus and
// the game mixed into one number.
struct Key { int frame, player, button; };
static uint64_t run_hash(void) {
  uint64_t h = game_state_hash(g);
  auto mix = [&](const void* p, size_t n) {
    const uint8_t* b = (const uint8_t*)p;
    for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull;
  };
  const int st[5] = { g.screen, g.map_sel, g.planet_sel, g.map_shown, g.chars_t };
  mix(st, sizeof(st));
  mix(g.hero_cur, sizeof(g.hero_cur));
  mix(g.pick, sizeof(g.pick));
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const uint8_t f[2] = { (uint8_t)g.joined[i], (uint8_t)g.ready[i] };
    mix(f, sizeof(f));
  }
  return h;
}

TEST_CASE("12b) (1.0) il finale: dopo le statistiche del Kraken la festa dei nove eroi sulla Luna, poi le mappe; niente dopo gli altri boss; i testi") {
  new_game("finale");
  for (int w = 0; w < NWORLDS; ++w) save_data()->maps_open[w] = 4;
  int party = 0, other = 0;
  for (int w = 0; w < NWORLDS; ++w) {
    int m = -1;
    for (int i = 0; i < maps_count(); ++i)
      if (maps_world(i) == w && maps_is_boss(i)) m = i;
    game_quick_start(g, m, 1, "0");
    step(3);
    go_screen(g, SC_STATS);
    step(200);
    press(0, PAD_A);
    step(2);
    if (w == NWORLDS - 1) party += g.screen == SC_FINALE && g.L.world == WORLD_LUNA;
    else other += g.screen == SC_FINALE;
  }
  EXPECT(party == 1 && other == 0, "la festa c'e' solo dopo il Kraken");
  press(0, PAD_A);
  step(2);
  EXPECT(g.screen == SC_FINALE, "la A delle statistiche non la salta");
  bool apart = true, ground = true;
  for (int i = 0; i < NCHARS; ++i) {
    const Vec3 p = finale_spot(g, i);
    ground &= level_solid_top(&g.L, (int)floorf(p.x + 0.5f * (float)g.L.W), (int)floorf(p.z + (float)g.L.H)) < 0.01f;
    for (int j = 0; j < i; ++j) apart &= dist2d(p, finale_spot(g, j)) > 0.9f;
  }
  EXPECT(apart && ground, "nove posti a terra, uno per eroe");
  step(100);
  press(0, PAD_A);
  step(2);
  EXPECT(g.screen == SC_MAPS, "A: alle mappe");
  char why[300];
  int bad = 0;
  for (int l = 0; l < NLANGS; ++l) {
    lang_set(l);
    if (!finale_layout_ok(why, sizeof(why))) { printf("  (lingua %d: %s)\n", l, why); bad++; }
  }
  lang_set(LANG_IT);
  EXPECT(bad == 0, "niente di tagliato in nessuna delle sette lingue");
}

TEST_CASE("13) la stessa sequenza di tasti nei menu, due volte: stesse impronte a ogni fotogramma") {
  static const Key KEYS[] = {
    { 10, 0, PAD_A },                                                   // COME SI GIOCA? -> SCEGLI LA MAPPA
    { 30, 0, PAD_RIGHT }, { 45, 0, PAD_DOWN }, { 60, 1, PAD_R }, { 70, 0, PAD_A }, { 85, 0, PAD_RIGHT }, { 95, 2, PAD_RIGHT },
    { 110, 0, PAD_A }, { 125, 3, PAD_L }, { 135, 0, PAD_LEFT }, { 150, 0, PAD_LEFT }, { 165, 0, PAD_LEFT }, { 175, 0, PAD_LEFT },
    { 190, 0, PAD_UP }, { 200, 0, PAD_DOWN }, { 230, 0, PAD_A },        // Terra, first map -> CHI GIOCA?
    { 250, 0, PAD_A }, { 255, 1, PAD_A }, { 270, 0, PAD_LEFT }, { 280, 0, PAD_A }, { 290, 1, PAD_RIGHT }, { 300, 1, PAD_RIGHT },
    { 310, 1, PAD_RIGHT }, { 320, 1, PAD_RIGHT }, { 330, 1, PAD_A }, { 340, 0, PAD_RIGHT }, { 350, 0, PAD_RIGHT }, { 360, 0, PAD_A },
    { 370, 1, PAD_LEFT }, { 380, 1, PAD_LEFT }, { 390, 1, PAD_A },      // both ready on playable heroes: the game starts
    { 520, 0, PAD_R }, { 540, 1, PAD_R }, { 600, 0, PAD_L },
  };
  const int NK = (int)(sizeof(KEYS) / sizeof(KEYS[0])), FRAMES = 900;
  static uint64_t tr_[2][900];
  int screens_seen[2] = { 0, 0 }, ch[2][2] = { { -1, -1 }, { -1, -1 } }, planets[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    new_game(run ? "tredici_b" : "tredici_a");
    go_screen(g, SC_MODE);
    for (int f = 0; f < FRAMES; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      for (int k = 0; k < NK; ++k)
        if (f >= KEYS[k].frame && f < KEYS[k].frame + 2) pads[KEYS[k].player].btn |= (uint16_t)(1u << KEYS[k].button);
      if (f > 470) {            // in play: walk and aim
        pads[0].ly = -1.0f;
        pads[1].lx = 0.6f;
        pads[1].rx = 0.7f;
      }
      game_update(g, pads);
      tr_[run][f] = run_hash();
      screens_seen[run] |= 1 << g.screen;
      planets[run] |= 1 << g.planet_sel;
    }
    ch[run][0] = g.pl[0].active ? g.pl[0].ch : -1;
    ch[run][1] = g.pl[1].active ? g.pl[1].ch : -1;
  }
  int diff = -1;
  for (int f = 0; f < FRAMES && diff < 0; ++f)
    if (tr_[0][f] != tr_[1][f]) diff = f;
  snprintf(buf, sizeof(buf), "900 fotogrammi (menu, pianeti %x, eroi chiusi, poi la partita con gli eroi %d e %d): impronta finale %016llx, prima differenza %d",
           (unsigned)planets[0], ch[0][0], ch[0][1], (unsigned long long)tr_[0][FRAMES - 1], diff);
  EXPECT(diff < 0 && (screens_seen[0] & (1 << SC_PLAY)) && (screens_seen[0] & (1 << SC_MAPS)) && (screens_seen[0] & (1 << SC_CHARS)) &&
             screens_seen[0] == screens_seen[1] && ch[0][0] >= 0 && ch[0][1] >= 0 && ch[0][0] == ch[1][0] && ch[0][1] == ch[1][1],
         buf);
  // The run does go over more planets and over closed heroes (otherwise it proves little).
  EXPECT((planets[0] & (1 << WORLD_LUNA)) && (planets[0] & (1 << WORLD_MARTE)), "la sequenza passa da Luna e Marte");
  uint64_t a = 0;
  {
    // A different key changes the hashes: the comparison sees what the menus do.
    new_game("tredici_c");
    go_screen(g, SC_MODE);
    for (int f = 0; f < 120; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      for (int k = 0; k < NK; ++k)
        if (f >= KEYS[k].frame && f < KEYS[k].frame + 2 && KEYS[k].frame != 85) pads[KEYS[k].player].btn |= (uint16_t)(1u << KEYS[k].button);
      game_update(g, pads);
      a = run_hash();
    }
  }
  EXPECT(a != tr_[0][119], "con un tasto in meno (una destra tra i pianeti) l'impronta cambia");
}

int main(int argc, char** argv) {
  g_view_ev = view_events(&v);
  GameEvents ev = g_view_ev;
  ev.sound_ui = on_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  for (int i = 1; i + 1 < argc; ++i) {
    if (!strcmp(argv[i], "--immagini")) g_shots = argv[i + 1];
    if (!strcmp(argv[i], "--lingua"))
      for (int l = 0; l < NLANGS; ++l)
        if (!strcmp(argv[i + 1], save_lang_id(l))) g_shot_lang = l;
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
    printf("14) schermate\n");
    for (int pass = 0; pass < 2; ++pass) {
      new_game(pass ? "immagini_b" : "immagini_a");
      lang_set(g_shot_lang);
      if (pass) {
        save_data()->maps_open[WORLD_TERRA] = 4;
        save_data()->maps_open[WORLD_LUNA] = 2;
        for (int k = 0; k < 3; ++k) save_set_stars(maps_id(terra(k)), k == 1 ? 3 : 7);
        save_set_stars(maps_id(luna(0)), 5);
      }
      static const char* const PN[NWORLDS] = { "terra", "luna", "marte", "venere", "mercurio", "giove", "saturno", "urano", "nettuno" };
      for (int w = 0; w < (pass ? 2 : NWORLDS); ++w) {
        open_maps(terra(0));
        for (int t = 0; t < w; ++t) press(0, PAD_RIGHT);
        if (pass) press(0, PAD_DOWN);
        step(20);
        char name[64];
        snprintf(name, sizeof(name), "mappe_%d_%s%s", w + 1, PN[w], pass ? "_aperta" : "");
        shot(name);
      }
      if (!pass) {
        open_maps(terra(0));
        press(0, PAD_RIGHT);
        press(0, PAD_A);
        step(5);
        shot("mappe_avviso_luna_chiusa");
        for (int t = 0; t < 4; ++t) press(0, PAD_RIGHT);
        press(0, PAD_A);
        step(5);
        shot("mappe_avviso_giove");
      }
    }
    new_game("immagini_c");
    lang_set(g_shot_lang);
    open_chars(terra(0), 1, "0");
    step(20);
    shot("eroi_1_astro");
    static const char* const HN[5] = { "lesto", "nembo", "anello", "rotolo", "marea" };
    for (int k = 0; k < 5; ++k) {
      const char heroes[2] = { (char)('4' + k), 0 };
      open_chars(terra(0), 1, heroes);
      step(20 + 7 * k);
      char name[64];
      snprintf(name, sizeof(name), "eroi_1_%s", HN[k]);
      shot(name);
    }
    open_chars(terra(0), 1, "4");
    press(0, PAD_A);
    step(5);
    shot("eroi_1_lesto_avviso");
    open_chars(terra(0), 4, "0123");
    step(30);
    shot("eroi_4_giocabili");
    open_chars(terra(0), 4, "1648");
    step(30);
    shot("eroi_4_misti");
    open_chars(terra(0), 4, "5674");
    press(3, PAD_A);
    step(10);
    shot("eroi_4_chiusi_avviso");
    open_chars(terra(0), 4, "2356");
    press(0, PAD_A);
    press(1, PAD_A);
    step(30);
    shot("eroi_4_due_pronti");
    // (0.12-0.14) The far landscape of the four maps of the last planet, behind CHI GIOCA?.
    for (int w = 0; w < NWORLDS; ++w) save_data()->maps_open[w] = 4;
    for (int k = 0; k < 4; ++k) {
      open_maps(nettuno(k));           // (the map behind the menus follows the cursor)
      step(20);
      press(0, PAD_A);
      press(0, PAD_A);
      press(1, PAD_A);
      step(20);
      char name[64];
      snprintf(name, sizeof(name), "eroi_nettuno_%d", k + 1);
      shot(name);
    }
    lang_set(LANG_IT);
  }
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

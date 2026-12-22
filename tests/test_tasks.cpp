// Tests of the zone tasks and of the mini-bosses (0.6): the maps the game must refuse and the ones
// it accepts; targets to destroy (they stop like walls, shots, specials and bombs wear them down,
// they call monsters while they stand and under the cap, the zone is clear only with all of them
// down, the waves over and nobody left); holding out (the waves start over, at zero whoever is left
// runs away without a kill for anybody); the cart to escort (it moves only with a hero near and no
// monster close, the waves come with its way, nobody stays stuck against it); the mini-bosses (they
// come only when the last zone is done, each marked move hits where it is marked and only once, the
// reinforcements at their thresholds, the map is completed only when they fall, a lone player who
// falls finds only the mini-boss again); replaying a zone; the same game twice; the texts in their
// places in every language; the automatic players that get the three tasks done. After the review
// of 0.6 (tests 16-19 and part of test 1): a mini-boss on foot gets near whoever stands anywhere in
// its zone (the maps where it could not are refused), never comes out next to a hero and never
// walks against a wall; shots fired pressed against a target or a crate count; with everyone down
// the mini-boss takes no more damage; holding out in a zone without waves announces nothing.
// Uses the game without a frontend (like test_rules) and a save in a temporary directory.
//   make build/native/test_tasks && ./build/native/test_tasks [--immagini DIR [--lingua xx]]
// --immagini: also the screens of every task and mini-boss (PPM 640x480, software renderer), in the
//   language given (it, en, es, pt, zh, ja, hi; default it).
// TEST_TASKS_TRACCIA=N in the environment: every N frames one line with where the automatic players
//   and the monsters are (to understand a run of the automatic players that does not finish).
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
static int g_lang = LANG_IT;            // --lingua
static char g_base[64] = "/tmp/pupazzi_test_tasks_XXXXXX";
static char buf[640];
static int g_snd[NSOUNDS];              // sounds announced by the game (counted by the events below)

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void open_game(const char* dir) {
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
}

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static uint32_t hmix(uint32_t a, uint32_t b, uint32_t c) {
  uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du;
  h ^= h >> 15;
  h *= 0x2C1B3C6Du;
  h ^= h >> 12;
  h *= 0x297A2D39u;
  h ^= h >> 15;
  return h;
}
static float hfloat(uint32_t a, uint32_t b, uint32_t c) { return (float)(hmix(a, b, c) >> 8) * (1.0f / 16777216.0f); }

// No monsters and no waves to come: what is in the zone is what the test puts there.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The waves of the zone over (what is left is its task, or the mini-boss).
static void waves_over(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
}

// The current zone cleared, task included, and on to the fight of the next one.
static bool enter_next(void) {
  const int z = g.zone + 1;
  waves_over();
  monsters_clear(g);
  task_test_finish(g);
  for (int k = 0; k < 10 && g.phase != PH_CLEAR; ++k) step();
  if (g.phase != PH_CLEAR) return false;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[z].start[i];
  for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == z); ++k) step();
  return g.phase == PH_FIGHT && g.zone == z;
}

// Map `map` with n players, in the fight of zone `zone` (0: the first), with nobody around.
static bool start_in(int map, int zone, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, map, n, chars);
  step(3);
  bool ok = true;
  for (int z = 0; z < zone && ok; ++z) ok = enter_next();
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return ok && g.zone == zone;
}

static void put(int i, float x, float z) {
  Player& p = g.pl[i];
  p.pos = v3(x, 0.0f, z);
  p.vx = p.vz = p.kx = p.kz = p.vy = 0.0f;
  p.grounded = true;
}

// A hit that knocks player i down, then a frame: the game sees who is down.
static void kill_player(int i) {
  Player& p = g.pl[i];
  p.invuln = 0;
  p.shield = false;
  p.leap_n = 0;
  hurt_player(g, i, 100000.0f, p.pos + v3(1, 0, 0), 0.0f);
  step();
}

// Right stick towards a point of the world, as a player would hold it; with fire, R1 too.
static void aim_at(int i, Vec3 to, bool fire) {
  const Player& p = g.pl[i];
  const float dx = to.x - p.pos.x, dz = (to.z - p.pos.z) * AIM_FORESHORTEN, l = sqrtf(dx * dx + dz * dz);
  g_pads[i].rx = l > 1e-4f ? dx / l : 0.0f;
  g_pads[i].ry = l > 1e-4f ? dz / l : 1.0f;
  if (fire) g_pads[i].btn |= (uint16_t)(1u << PAD_R);
}

static int count_summoned(int type) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].summoned && (type < 0 || g.mo[k].type == type);
  return n;
}

static const Marker* find_marker(int kind) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind) return &g.mk[i];
  return 0;
}

static float yaw_to(Vec3 a, Vec3 b) { return yaw_of(b.x - a.x, b.z - a.z); }

// Is the ground free (for whoever walks, in the current zone) around (x, z)?
static bool free_at(float x, float z) {
  int cx, cz;
  if (!level_cell(&g.L, x, z, &cx, &cz) || g.L.zone[cz][cx] != g.zone) return false;
  return level_body_ok(&g.L, x, z, 0.0f, 0.45f, PL_STEP, BODY_WALK | BODY_PIT);
}

// A free stretch of the current zone: from c, `ahead` metres along dir (and 1.5 behind) and `side`
// metres along perp (and 1.5 on the other side). For the moves of the mini-bosses.
static bool find_lane(float ahead, float side, Vec3* c, Vec3* dir, Vec3* perp) {
  static const float D[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };
  const ZoneDef& zd = g.L.zones[g.zone];
  bool found = false;
  float best = 0.0f;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx)
      for (int d = 0; d < 8; ++d) {
        const Vec3 o = cell_center(&g.L, cx, cz), a = v3(D[d & 3][0], 0, D[d & 3][1]);
        const Vec3 b = (d & 4) ? v3(-a.z, 0, a.x) : v3(a.z, 0, -a.x);
        bool ok = true;
        for (float u = -1.5f; u <= ahead && ok; u += 0.5f)
          for (float w = -1.5f; w <= side && ok; w += 0.5f) ok = free_at(o.x + a.x * u + b.x * w, o.z + a.z * u + b.z * w);
        if (!ok) continue;
        // the one whose middle is nearest to the middle of the zone (the pictures frame it best)
        const Vec3 mid = v3(o.x + a.x * ahead * 0.5f + b.x * side * 0.5f, 0, o.z + a.z * ahead * 0.5f + b.z * side * 0.5f);
        const float far = fabsf(mid.x - 0.5f * (zd.wx0 + zd.wx1)) + fabsf(mid.z - 0.5f * (zd.wz0 + zd.wz1));
        if (found && far >= best) continue;
        found = true;
        best = far;
        *c = o;
        *dir = a;
        *perp = b;
      }
  return found;
}

// Game screen as the player would see it (640x480, software renderer).
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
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

// --- 1) maps ----------------------------------------------------------------------------------------

static Level g_lv;
// Two zones: zone 1 at the bottom (3 rows), zone 2 above the gate (7 rows of 12 cells).
static const char* const GRID2[13] = {
  "##############", "#............#", "#............#", "#............#", "#............#", "#............#", "#............#",
  "#............#", "#####GG#######", "#............#", "#............#", "#....12......#", "##############" };
struct Put { int col, row; char ch; };

static void make_map(char* text, int n, const char* header, const Put* puts, int nputs) {
  char rows[13][16];
  for (int r = 0; r < 13; ++r) snprintf(rows[r], sizeof(rows[r]), "%s", GRID2[r]);
  for (int k = 0; k < nputs; ++k) rows[puts[k].row][puts[k].col] = puts[k].ch;
  int w = snprintf(text, (size_t)n, "nome: prova\nmondo: terra\nzona 1: scorpioni 1\nzona 2: scorpioni 2, scarabei 3\n%s---\n", header);
  for (int r = 0; r < 13; ++r) w += snprintf(text + w, (size_t)(n - w), "%s\n", rows[r]);
}

static void rejects(const char* name, const char* header, const Put* puts, int nputs, const char* want) {
  char text[2048], err[200];
  make_map(text, sizeof(text), header, puts, nputs);
  const bool ok = level_parse(&g_lv, text, err, sizeof(err));
  snprintf(buf, sizeof(buf), "rifiutata: %s (\"%s\")", name, ok ? "accettata!" : err);
  EXPECT(!ok && strstr(err, want) != NULL, buf);
}

static bool accepts(const char* header, const Put* puts, int nputs, char* err, int errlen) {
  char text[2048];
  make_map(text, sizeof(text), header, puts, nputs);
  return level_parse(&g_lv, text, err, errlen);
}

// (0.6) The check of the maps with a mini-boss on foot, redone: the nodes where a body of its size
// fits in the last zone (in *fit, 2 for those of the largest connected part), how many cells one
// walks on at ground level there are, and how far the worst of them is from a node of that part.
static uint8_t g_fit[LV_MAX_W * 2 * LV_MAX_H * 2];
static uint16_t g_queue[LV_MAX_W * 2 * LV_MAX_H * 2];
static float node_dist(const Level* L, const uint8_t* fit, float x, float z) {
  float best = 1e30f;
  for (int n = 0; n < L->W * 2 * L->H * 2; ++n) {
    if (fit[n] != 2) continue;
    const Vec3 p = level_fit_node(L, n, FIT_EDGE);
    best = fminf(best, sqrtf((p.x - x) * (p.x - x) + (p.z - z) * (p.z - z)));
  }
  return best;
}
static int miniboss_room(Level* L, int type, float* worst) {
  const int zone = L->nzones - 1;
  level_fit_grid(L, zone, level_miniboss_r(type), FIT_EDGE, g_fit);
  level_fit_part(L, g_fit, -1, g_queue);
  int n = 0;
  *worst = 0.0f;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != zone || level_blocks(L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
      const Vec3 c = cell_center(L, cx, cz);
      *worst = fmaxf(*worst, node_dist(L, g_fit, c.x, c.z));
      n++;
    }
  return n;
}

TEST_CASE("1) mappe: compiti e mini-boss scritti male, e quelli giusti") {
  char err[200];
  const Put none[1] = { { 1, 1, '.' } };
  rejects("compito sconosciuto", "compito 2: balla\n", none, 0, "compito sconosciuto");
  rejects("resisti con troppi pochi secondi", "compito 2: resisti 5\n", none, 0, "da 20 a 180");
  rejects("resisti con troppi secondi", "compito 2: resisti 500\n", none, 0, "da 20 a 180");
  rejects("resisti senza secondi", "compito 2: resisti\n", none, 0, "da 20 a 180");
  rejects("compito di una zona che non c'e'", "compito 3: resisti 30\n", none, 0, "ha solo 2 zone");
  rejects("compito di una zona fuori numero", "compito 9: resisti 30\n", none, 0, "da 1 a 6");
  rejects("due compiti per la stessa zona", "compito 2: resisti 30\ncompito 2: abbatti\n", none, 0, "ha già un compito");
  rejects("mini-boss sconosciuto", "miniboss: drago\n", none, 0, "mini-boss sconosciuto");
  rejects("mini-boss che non c'e' (arciere)", "miniboss: arciere\n", none, 0, "mini-boss sconosciuto");
  {
    const Put k1[1] = { { 2, 2, 'K' } };
    rejects("bersaglio K senza il compito abbatti", "", k1, 1, "senza \"compito 2: abbatti\"");
    rejects("bersaglio K con un altro compito", "compito 2: resisti 30\n", k1, 1, "senza \"compito 2: abbatti\"");
    rejects("abbatti senza bersagli", "compito 2: abbatti\n", none, 0, "da 1 a 6 bersagli");
    const Put k7[7] = { { 1, 1, 'K' }, { 3, 1, 'K' }, { 5, 1, 'K' }, { 7, 1, 'K' }, { 9, 1, 'K' }, { 11, 1, 'K' }, { 1, 3, 'K' } };
    rejects("abbatti con 7 bersagli", "compito 2: abbatti\n", k7, 7, "da 1 a 6 bersagli");
    const Put kg[1] = { { 7, 7, 'K' } };
    rejects("bersaglio accanto al cancello", "compito 2: abbatti\n", kg, 1, "bersaglio K accanto a un cancello");
    const Put ks[1] = { { 4, 5, 'K' } };
    rejects("bersaglio accanto alla partenza della zona", "compito 2: abbatti\n", ks, 1, "bersaglio K accanto alla partenza");
    const Put ks1[1] = { { 7, 10, 'K' } };
    rejects("bersaglio accanto alla partenza 2", "compito 1: abbatti\n", ks1, 1, "bersaglio K accanto alla partenza");
    const Put kc[5] = { { 2, 2, 'K' }, { 1, 2, 'c' }, { 3, 2, 'c' }, { 2, 1, 'c' }, { 2, 3, 'c' } };
    rejects("bersaglio chiuso tra i blocchi", "compito 2: abbatti\n", kc, 5, "non si arriva");
    const Put k3[3] = { { 1, 1, 'K' }, { 10, 2, 'K' }, { 2, 4, 'K' } };
    const bool ok = accepts("compito 2: abbatti\nminiboss: scorpione\n", k3, 3, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: abbatti con 3 bersagli e mini-boss (%s)", ok ? "ok" : err);
    EXPECT(ok && g_lv.zones[1].task == TASK_ABBATTI && g_lv.zones[1].ntargets == 3 && g_lv.zones[0].task == TASK_NONE &&
               g_lv.miniboss == MO_SCORPIONE && g_lv.cell[1][1] == C_TARGET && g_lv.dyn[g_lv.zones[1].target[0]].type == C_TARGET,
           buf);
    EXPECT(ok && level_walk_top(&g_lv, 1, 1) >= BLOCK_ALL && level_shot_top(&g_lv, 1, 1) > 2.0f,
           "un bersaglio in piedi ferma chi cammina, chi salta e i colpi dritti");
    g_lv.dyn[g_lv.zones[1].target[0]].hp = 0.0f;
    EXPECT(ok && level_walk_top(&g_lv, 1, 1) == 0.0f && level_shot_top(&g_lv, 1, 1) == 0.0f, "abbattuto, restano macerie su cui si cammina");
  }
  {
    Put tr[16];
    int n = 0;
    tr[n++] = { 1, 1, 'k' };
    for (int c = 2; c <= 10; ++c) tr[n++] = { c, 1, ':' };
    rejects("carro e tracciato senza il compito scorta", "", tr, n, "senza \"compito 2: scorta\"");
    const bool ok = accepts("compito 2: scorta\nminiboss: scarabeo\n", tr, n, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: scorta con un tracciato di 9 caselle e mini-boss (%s)", ok ? "ok" : err);
    EXPECT(ok && g_lv.zones[1].task == TASK_SCORTA && g_lv.zones[1].ntrack == 10 && g_lv.zones[1].track[0][0] == 1 &&
               g_lv.zones[1].track[9][0] == 10 && g_lv.cell[1][5] == C_PATH && level_track_len(&g_lv, 1) == 9.0f && g_lv.miniboss == MO_SCARABEO,
           buf);
    rejects("scorta senza carro", "compito 2: scorta\n", tr + 1, n - 1, "serve un carro k (ce ne sono 0)");
    Put two[16];
    memcpy(two, tr, sizeof(tr));
    two[n] = { 1, 3, 'k' };
    rejects("scorta con due carri", "compito 2: scorta\n", two, n + 1, "serve un carro k (ce ne sono 2)");
    rejects("tracciato corto", "compito 2: scorta\n", tr, 5, "corto");
    Put far[16];
    memcpy(far, tr, sizeof(tr));
    far[1] = { 11, 1, ':' };                     // (2, 1) free: the track does not start next to the cart
    rejects("tracciato che non parte dal carro", "compito 2: scorta\n", far, n, "deve partire accanto al carro");
    Put fork[16];
    memcpy(fork, tr, sizeof(tr));
    fork[n] = { 5, 2, ':' };
    rejects("tracciato con un bivio", "compito 2: scorta\n", fork, n + 1, "si biforca");
    Put loose[16];
    memcpy(loose, tr, sizeof(tr));
    loose[n] = { 11, 4, ':' };
    rejects("pezzo di tracciato staccato", "compito 2: scorta\n", loose, n + 1, "staccato");
    Put gate[16];
    n = 0;
    gate[n++] = { 4, 7, 'k' };
    for (int r = 6; r >= 1; --r) gate[n++] = { 4, r, ':' };
    gate[n++] = { 3, 1, ':' };
    gate[n++] = { 2, 1, ':' };
    rejects("carro accanto al cancello", "compito 2: scorta\n", gate, n, "carro k accanto a un cancello");
    n = 0;
    gate[n++] = { 7, 5, 'k' };
    for (int c = 8; c <= 11; ++c) gate[n++] = { c, 5, ':' };
    for (int r = 4; r >= 1; --r) gate[n++] = { 11, r, ':' };
    rejects("carro accanto alla partenza", "compito 2: scorta\n", gate, n, "carro k accanto alla partenza");
  }
  {
    const bool ok = accepts("compito 2: resisti 45\nminiboss: guerriero\n", none, 0, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: resisti 45 e mini-boss (%s)", ok ? "ok" : err);
    EXPECT(ok && g_lv.zones[1].task == TASK_RESISTI && g_lv.zones[1].task_secs == 45 && g_lv.miniboss == MO_GUERRIERO, buf);
    const bool plain = accepts("", none, 0, err, sizeof(err));
    EXPECT(plain && g_lv.zones[0].task == TASK_NONE && g_lv.zones[1].task == TASK_NONE && g_lv.miniboss < 0,
           "una mappa senza compiti e senza mini-boss resta com'era");
  }
  {
    // Boss arenas: no mini-boss, and no task in the zone of the boss.
    const char* arena = "##########\n#........#\n#...B....#\n#........#\n#........#\n#........#\n#..,12,..#\n##########\n";
    char text[1024];
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nboss: gladiatore\nminiboss: scorpione\n---\n%s", arena);
    bool ok = level_parse(&g_lv, text, err, sizeof(err));
    snprintf(buf, sizeof(buf), "rifiutata: mini-boss nell'arena del boss (\"%s\")", ok ? "accettata!" : err);
    EXPECT(!ok && strstr(err, "arene del boss") != NULL, buf);
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nboss: gladiatore\ncompito 1: resisti 30\n---\n%s", arena);
    ok = level_parse(&g_lv, text, err, sizeof(err));
    snprintf(buf, sizeof(buf), "rifiutata: compito nella zona del boss (\"%s\")", ok ? "accettata!" : err);
    EXPECT(!ok && strstr(err, "ultima zona") != NULL, buf);
  }
  {
    // (0.6) Nothing else on the lines of the tasks and of the mini-boss.
    rejects("abbatti con un'altra parola dopo", "compito 2: abbatti x\n", none, 0, "non va scritto altro");
    rejects("scorta con un numero dopo", "compito 2: scorta 3\n", none, 0, "non va scritto altro");
    rejects("resisti con un'altra parola dopo i secondi", "compito 2: resisti 30 x\n", none, 0, "nient'altro");
    rejects("resisti con i secondi scritti male", "compito 2: resisti 3o\n", none, 0, "da 20 a 180");
    rejects("numero della zona con qualcosa attaccato", "compito 2x: resisti 30\n", none, 0, "si scrive \"compito N\"");
    rejects("mini-boss con un'altra parola dopo", "miniboss: scorpione grande\n", none, 0, "mini-boss sconosciuto");
    rejects("riga del mini-boss con qualcosa prima dei due punti", "miniboss 2: scorpione\n", none, 0, "voce sconosciuta");
    // (0.6) Holding out in a zone without monsters: an arena needs no "zona N:" lines.
    const char* arena2 = "##########\n#........#\n#...B....#\n#........#\n####GG####\n#........#\n#........#\n#..,12,..#\n##########\n";
    char text[1024];
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nboss: gladiatore\ncompito 1: resisti 30\n---\n%s", arena2);
    bool ok = level_parse(&g_lv, text, err, sizeof(err));
    snprintf(buf, sizeof(buf), "rifiutata: resisti in una zona senza ondate (\"%s\")", ok ? "accettata!" : err);
    EXPECT(!ok && strstr(err, "non ha mostri") != NULL, buf);
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nboss: gladiatore\nzona 1: scorpioni 2\ncompito 1: resisti 30\n---\n%s", arena2);
    ok = level_parse(&g_lv, text, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: la stessa con la riga \"zona 1\" (%s)", ok ? "ok" : err);
    EXPECT(ok && g_lv.zones[0].task == TASK_RESISTI && g_lv.zones[0].nwaves == 1, buf);
  }
  {
    // (0.6) A mini-boss on foot must get near every place of its zone. A room of 3 x 2 cells in the
    // corner with a door one cell wide; the same with the door two cells wide; a dead end one cell
    // wide, two cells deep and one cell deep.
    const Put room[4] = { { 1, 3, '#' }, { 2, 3, '#' }, { 3, 3, '#' }, { 4, 1, '#' } };
    rejects("stanza con la porta larga una casella e lo scorpione reale", "miniboss: scorpione\n", room, 4, "il mini-boss non arriva");
    rejects("la stessa con il generale", "miniboss: guerriero\n", room, 4, "il mini-boss non arriva");
    bool ok = accepts("miniboss: scarabeo\n", room, 4, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: la stessa con lo scarabeo d'oro, che vola (%s)", ok ? "ok" : err);
    EXPECT(ok, buf);
    ok = accepts("", room, 4, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: la stessa senza mini-boss (%s)", ok ? "ok" : err);
    EXPECT(ok, buf);
    bool ok2 = accepts("miniboss: guerriero\n", room, 3, err, sizeof(err));
    ok = ok2 && accepts("miniboss: scorpione\n", room, 3, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: la stanza con la porta larga due caselle, con il generale e con lo scorpione reale (%s)", ok ? "ok" : err);
    EXPECT(ok, buf);
    const Put slot[2] = { { 2, 1, '#' }, { 2, 2, '#' } };
    rejects("vicolo largo una casella e profondo due", "miniboss: scorpione\n", slot, 2, "il mini-boss non arriva");
    ok = accepts("miniboss: guerriero\n", slot, 1, err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: la rientranza profonda una casella sola (%s)", ok ? "ok" : err);
    EXPECT(ok, buf);
  }
  // The maps of the planets: the task of zone 2 and the mini-boss of each (0.7: the Moon's like the
  // Earth's, map by map: abbatti, resisti, scorta; 0.8: Mars's too; 0.9: Venus's too; 0.10: Mercury's too; 0.11: Jupiter's too; 0.12: Saturn's
  // too; 0.13: Uranus's too; 0.14: Neptune's too).
  static const int TASK[3] = { TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };
  static const int MINI[9][3] = { { MO_SCORPIONE, MO_GUERRIERO, MO_SCARABEO }, { MO_PULCE, MO_TALPA, MO_GOLEM },
                                  { MO_DIAVOLETTO, MO_RAGNO, MO_ROVER }, { MO_SALAMANDRA, MO_SPUTACIDO, MO_TARTARUGA },
                                  { MO_LUCERTOLA, MO_CRISTALLO, MO_GOLEM_FERRO }, { MO_ARIETE, MO_ANGUILLA, MO_BALENA },
                                  { MO_PATTINATORE, MO_FROMBOLIERE, MO_COLOSSO }, { MO_LUPO, MO_PINGUINO, MO_TRICHECO },
                                  { MO_SQUALO, MO_LANTERNA, MO_GRANCHIO } };
  for (int m = 0, pos = 0, world = -1; m < MAP_TEXT_COUNT; ++m) {
    const bool ok = level_parse(&g_lv, MAP_TEXTS[m].text, err, sizeof(err));
    if (!ok || g_lv.boss != BOSS_NONE) {
      snprintf(buf, sizeof(buf), "%s: arena del boss, senza compiti e senza mini-boss (%s)", MAP_TEXTS[m].id, ok ? "ok" : err);
      EXPECT(ok && g_lv.miniboss < 0 && g_lv.zones[g_lv.nzones - 1].task == TASK_NONE, buf);
      continue;
    }
    if (!MONS[g_lv.miniboss].flying) {
      // (0.6) The mini-boss on foot gets near every cell of the last zone: the check of level_parse, redone here with its numbers.
      float worst = 0.0f;
      const int cells = miniboss_room(&g_lv, g_lv.miniboss, &worst);
      snprintf(buf, sizeof(buf), "%s: il mini-boss (largo %.1f m) arriva vicino a tutte le %d caselle dell'ultima zona (la piu' lontana a %.2f m da dove passa, al massimo %.2f)",
               MAP_TEXTS[m].id, (double)(2.0f * level_miniboss_r(g_lv.miniboss)), cells, (double)worst, (double)MINIBOSS_REACH);
      EXPECT(cells > 400 && worst <= MINIBOSS_REACH + 0.001f, buf);
    }
    const ZoneDef& zd = g_lv.zones[1];
    if (g_lv.world != world) pos = 0;           // the maps of a planet are in a row, in their order
    world = g_lv.world;
    const int k = pos++;
    snprintf(buf, sizeof(buf), "%s: compito %d nella zona 2 (bersagli %d, secondi %d, tracciato %d caselle), mini-boss %s", MAP_TEXTS[m].id,
             zd.task, zd.ntargets, zd.task_secs, zd.ntrack - 1, g_lv.miniboss >= 0 ? MONS[g_lv.miniboss].name : "nessuno");
    EXPECT(world >= WORLD_TERRA && world <= WORLD_NETTUNO && k < 3 && zd.task == TASK[k] && g_lv.miniboss == MINI[world][k] &&
               g_lv.zones[0].task == TASK_NONE && g_lv.zones[2].task == TASK_NONE &&
               (zd.task != TASK_ABBATTI || zd.ntargets == 3) && (zd.task != TASK_RESISTI || zd.task_secs == 60) &&
               (zd.task != TASK_SCORTA || (zd.ntrack - 1 >= 20 && zd.ntrack - 1 <= 30)),
           buf);
    int near_pit = 0;
    for (int k = 0; k < zd.ntrack; ++k)
      for (int dz = -2; dz <= 2; ++dz)
        for (int dx = -2; dx <= 2; ++dx) {
          const int x = zd.track[k][0] + dx, z = zd.track[k][1] + dz;
          near_pit += x >= 0 && z >= 0 && x < g_lv.W && z < g_lv.H && g_lv.cell[z][x] == C_PIT;
        }
    if (zd.ntrack > 0) EXPECT(near_pit == 0, "il tracciato del carro sta ad almeno 2 caselle dal cenote");
  }
}

// --- 2) targets ---------------------------------------------------------------------------------------

static int target_d(int k) { return g.L.zones[g.zone].target[k]; }
static Vec3 target_pos(int k) { return cell_center(&g.L, g.L.dyn[target_d(k)].cx, g.L.dyn[target_d(k)].cz); }
static float target_hp(int k) { return g.L.dyn[target_d(k)].hp; }
// A free cell next to target k, dist cells away from it (towards the first free side).
static Vec3 beside_target(int k, int dist) {
  static const int D[4][2] = { { 0, 1 }, { 1, 0 }, { -1, 0 }, { 0, -1 } };
  const DynCell& dc = g.L.dyn[target_d(k)];
  for (int d = 0; d < 4; ++d) {
    bool ok = true;
    for (int s = 1; s <= dist && ok; ++s) {
      const int x = dc.cx + D[d][0] * s, z = dc.cz + D[d][1] * s;
      ok = x > 0 && z > 0 && x < g.L.W && z < g.L.H && g.L.zone[z][x] == g.zone && (g.L.cell[z][x] == C_FLOOR || g.L.cell[z][x] == C_PATH);
    }
    if (ok) return cell_center(&g.L, dc.cx + D[d][0] * dist, dc.cz + D[d][1] * dist);
  }
  return cell_center(&g.L, dc.cx, dc.cz + 2);
}

TEST_CASE("2) abbatti: bersagli solidi, colpi, speciali e bombe li consumano") {
  const bool in = start_in(0, 1, 2, "03");
  const ZoneDef& zd = g.L.zones[g.zone];
  const float want = TARGET_HP * (0.6f + 0.4f * 2.0f);
  snprintf(buf, sizeof(buf), "zona 2 delle Piramidi con 2 giocatori: %d obelischi da %.0f di vita (attesi %.0f), compito da fare", zd.ntargets,
           (double)target_hp(0), (double)want);
  EXPECT(in && task_of(g) == TASK_ABBATTI && zd.ntargets == 3 && fabsf(target_hp(0) - want) < 0.01f && fabsf(g.task_hp - want) < 0.01f &&
             target_hp(1) == target_hp(0) && target_hp(2) == target_hp(0) && !g.task_done && g.task_t == TARGET_CALL_FIRST,
         buf);
  // Walking and jumping against it: one stays outside its cell.
  const Vec3 c = target_pos(0), side = beside_target(0, 2);
  put(0, side.x, side.z);
  put(1, side.x + (side.x - c.x) * 2.0f, side.z + (side.z - c.z) * 2.0f);
  float nearest = 1e30f;
  for (int f = 0; f < 150; ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    g_pads[0].lx = c.x - g.pl[0].pos.x;
    g_pads[0].ly = c.z - g.pl[0].pos.z;
    if ((f % 40) < 25) g_pads[0].btn = (uint16_t)(1u << PAD_R2);
    step();
    quiet();
    g.task_t = 1000;
    nearest = fminf(nearest, fmaxf(fabsf(g.pl[0].pos.x - c.x), fabsf(g.pl[0].pos.z - c.z)));
  }
  snprintf(buf, sizeof(buf), "camminando e saltando contro l'obelisco si resta fuori dalla sua casella (a %.2f m dal centro)", (double)nearest);
  EXPECT(nearest >= 0.5f + PL_R - 0.01f, buf);
  // Normal shots (Astro's rifle), from 4 cells away.
  memset(g_pads, 0, sizeof(g_pads));
  const Vec3 from = beside_target(0, 4);
  put(0, from.x, from.z);
  const float h0 = target_hp(0), c0 = g.pl[0].charge;
  for (int f = 0; f < 90; ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    aim_at(0, c, true);
    step();
    g.task_t = 1000;
  }
  memset(g_pads, 0, sizeof(g_pads));
  step(30);
  const float h1 = target_hp(0);
  snprintf(buf, sizeof(buf), "i colpi di Astro lo consumano (%.0f -> %.0f) e caricano lo speciale (%.0f -> %.0f); gli altri restano interi", (double)h0,
           (double)h1, (double)c0, (double)g.pl[0].charge);
  EXPECT(h1 < h0 - 30.0f && g.pl[0].charge > c0 + 30.0f && target_hp(1) == want && target_hp(2) == want, buf);
  // Special: Astro's rockets, with nobody to chase, go for the nearest obelisk.
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  aim_at(0, c, false);
  step(3);
  g_pads[0].btn = (uint16_t)(1u << PAD_L);
  step();
  memset(g_pads, 0, sizeof(g_pads));
  for (int f = 0; f < 200; ++f) {
    step();
    g.task_t = 1000;
  }
  const float h2 = target_hp(0);
  snprintf(buf, sizeof(buf), "lo speciale (razzi) lo colpisce: %.0f -> %.0f", (double)h1, (double)h2);
  EXPECT(h2 <= h1 - 40.0f, buf);
  // Bomb: its normal damage, once.
  quiet();
  const Vec3 b = beside_target(0, 1);
  put(0, b.x, b.z);
  g.pl[0].bombs = 1;
  g_pads[0].btn = (uint16_t)(1u << PAD_L2);
  step();
  memset(g_pads, 0, sizeof(g_pads));
  put(0, from.x, from.z);
  for (int f = 0; f < 200; ++f) {
    step();
    g.task_t = 1000;
  }
  const float h3 = target_hp(0);
  snprintf(buf, sizeof(buf), "una bomba gli toglie il suo danno (110): %.0f -> %.0f", (double)h2, (double)h3);
  EXPECT(fabsf((h2 - h3) - 110.0f) < 0.5f, buf);
  // Monsters' shots do nothing to it; the last hit brings it down.
  task_target_damage(g, target_d(0), 50.0f, -1, false);
  const float h4 = target_hp(0);
  task_target_damage(g, target_d(0), h4 + 1.0f, 1, false);
  snprintf(buf, sizeof(buf), "abbattuto: macerie su cui si passa, ne restano %d su 3 (suono %d)", task_targets_left(g), g_snd[SND_TARGET_DOWN]);
  EXPECT(h4 < h3 && target_hp(0) == 0.0f && task_targets_left(g) == 2 && !g.task_done && level_walk_top(&g.L, g.L.dyn[target_d(0)].cx,
                                                                                                      g.L.dyn[target_d(0)].cz) == 0.0f &&
             g_snd[SND_TARGET_DOWN] == 1,
         buf);
  const uint64_t ha = game_state_hash(g);
  g.L.dyn[target_d(1)].hp -= 1.0f;
  const uint64_t hb = game_state_hash(g);
  g.L.dyn[target_d(1)].hp += 1.0f;
  EXPECT(ha != hb, "l'impronta della partita comprende la vita dei bersagli");
}

TEST_CASE("3) abbatti: chiamano mostri finche' stanno in piedi e sotto il tetto; zona libera solo con tutto fatto") {
  const bool in = start_in(0, 1, 1, "0");
  const ZoneDef& zd = g.L.zones[g.zone];
  put(0, g.L.zones[g.zone].start[0].x, g.L.zones[g.zone].start[0].z);
  g.pl[0].invuln = 100000;
  int f = 0;
  for (; f < 400 && count_monsters(g) == 0; ++f) {
    step();
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
    g.spawn_wait = 1000000;
  }
  // With one player the cap is 7: every obelisk calls 3 scarabs or 1 scorpion while fewer are around.
  int n = count_monsters(g), sum = 0, near = 0, scar = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    if (!g.mo[k].alive) continue;
    sum += g.mo[k].summoned;
    scar += g.mo[k].type == MO_SCARABEO;
    bool by = false;
    for (int t = 0; t < zd.ntargets; ++t) by |= dist2d(g.mo[k].pos, target_pos(t)) < 1.6f;
    near += by;
  }
  snprintf(buf, sizeof(buf), "prima chiamata dopo %d fotogrammi di lotta: %d mostri (%d scarabei), tutti chiamati, tutti accanto a un obelisco", f, n,
           scar);
  EXPECT(in && f >= TARGET_CALL_FIRST - 4 && f <= TARGET_CALL_FIRST + 2 && n >= 3 && n <= 9 && sum == n && near == n && (n - scar) + scar / 3 <= 3 &&
             scar % 3 == 0 && g.task_t == TARGET_CALL_EVERY,
         buf);
  // Under the cap: with 7 around nobody else comes; with 6, one obelisk only calls.
  quiet();
  const Vec3 far = g.L.zones[g.zone].start[0];
  for (int k = 0; k < 7; ++k) {
    const Vec3 at = v3(far.x + (float)(k - 3) * 1.2f, 0, far.z - 4.0f);
    monster_spawn(g, MO_ARCIERE, false, &at);
  }
  g.task_t = 1;
  step();
  const int full = count_monsters(g), full_t = g.task_t;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive) { g.mo[k].alive = false; break; }
  g.task_t = 1;
  step();
  const int six = count_monsters(g);
  snprintf(buf, sizeof(buf), "con 7 mostri in giro nessuna chiamata (%d, prossima tra %d); con 6 chiama un obelisco solo (%d, chiamati %d)", full, full_t,
           six, count_summoned(-1));
  EXPECT(full == 7 && full_t == TARGET_CALL_EVERY && (six == 7 || six == 9) && count_summoned(-1) == six - 6, buf);
  // Only the standing ones call.
  quiet();
  g.L.dyn[target_d(0)].hp = 0.0f;
  g.task_t = 1;
  step();
  int by0 = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) by0 += g.mo[k].alive && dist2d(g.mo[k].pos, target_pos(0)) < 1.6f;
  snprintf(buf, sizeof(buf), "un obelisco abbattuto non chiama piu' (accanto a lui %d mostri, in tutto %d)", by0, count_monsters(g));
  EXPECT(by0 == 0 && count_monsters(g) >= 2, buf);
  // Clear only with the obelisks down, the waves over and nobody left.
  quiet();
  waves_over();
  g.task_t = 100000;
  step(40);
  const bool hold1 = g.phase == PH_FIGHT && !g.task_done;
  const Vec3 at = v3(far.x, 0, far.z - 5.0f);
  monster_spawn(g, MO_ARCIERE, false, &at);
  task_target_damage(g, target_d(1), 100000.0f, 0, false);
  const bool not_yet = !g.task_done && task_targets_left(g) == 1;
  task_target_damage(g, target_d(2), 100000.0f, 0, false);
  step(40);
  const bool hold2 = g.phase == PH_FIGHT && g.task_done && count_monsters(g) == 1;
  const int calls = g.task_t;
  monsters_clear(g);
  step(3);
  snprintf(buf, sizeof(buf), "ondate finite e obelischi in piedi: si resta in lotta; tutti giu' ma un mostro vivo: ancora; poi \"%s\"", g.msg);
  EXPECT(hold1 && not_yet && hold2 && g.phase == PH_CLEAR && !strcmp(g.msg, "ZONA LIBERA!") && calls == 100000 - 40, buf);
}

TEST_CASE("4) abbatti: la zona rifatta li rimette in piedi; se era gia' libera restano giu'") {
  start_in(0, 1, 1, "0");
  task_target_damage(g, target_d(0), 100000.0f, 0, false);
  task_target_damage(g, target_d(1), 50.0f, 0, false);
  step(300);
  quiet();
  const bool before = task_targets_left(g) == 2 && target_hp(1) < g.task_hp;
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  snprintf(buf, sizeof(buf), "da soli, caduti: la zona riparte con %d obelischi su 3, vita %.0f, prima chiamata tra %d fotogrammi (%s)",
           task_targets_left(g), (double)target_hp(1), g.task_t, g.msg);
  EXPECT(before && g.phase == PH_FIGHT && task_targets_left(g) == 3 && target_hp(0) == TARGET_HP && target_hp(1) == TARGET_HP && !g.task_done &&
             g.task_t >= TARGET_CALL_FIRST - 2 && level_walk_top(&g.L, g.L.dyn[target_d(0)].cx, g.L.dyn[target_d(0)].cz) >= BLOCK_ALL,
         buf);
  // Cleared, then a late fall: the zone stays clear and its task done.
  quiet();
  waves_over();
  for (int k = 0; k < 3; ++k) task_target_damage(g, target_d(k), 100000.0f, 0, false);
  step(3);
  const bool clear = g.phase == PH_CLEAR;
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  snprintf(buf, sizeof(buf), "zona gia' libera e poi una caduta: resta libera, obelischi giu' (%d in piedi), compito fatto", task_targets_left(g));
  EXPECT(clear && g.phase == PH_CLEAR && g.task_done && task_targets_left(g) == 0 && g.pl[0].alive, buf);
  // The map from the start: everything as new.
  start_in(0, 1, 1, "0");
  task_target_damage(g, target_d(0), 100000.0f, 0, false);
  g.pl[0].lives = 1;
  kill_player(0);
  step(WIPE_MAP_FRAMES + 2);
  int up = 0;
  for (int k = 0; k < g.L.zones[1].ntargets; ++k) up += g.L.dyn[g.L.zones[1].target[k]].hp > 0.0f;
  snprintf(buf, sizeof(buf), "finite le vite la mappa ricomincia: zona %d, obelischi della zona 2 in piedi %d", g.zone + 1, up);
  EXPECT(g.zone == 0 && up == 3 && g.mb_state == MB_NONE, buf);
}

// --- 5) holding out -------------------------------------------------------------------------------------

TEST_CASE("5) resisti: le ondate ricominciano, allo zero i mostri scappano senza dare niente a nessuno") {
  const bool in = start_in(1, 1, 1, "0");
  const ZoneDef& zd = g.L.zones[g.zone];
  snprintf(buf, sizeof(buf), "zona 2 della Muraglia: resisti %d secondi, conto alla rovescia a %d fotogrammi", zd.task_secs, g.task_t);
  EXPECT(in && task_of(g) == TASK_RESISTI && zd.task_secs == 60 && g.task_t > 60 * 60 - 10 && g.task_t <= 60 * 60, buf);
  g.pl[0].invuln = 100000;
  // The last wave called and nobody left: the first one comes again, and the zone does not clear.
  const int t0 = g.task_t;
  waves_over();
  step(2);
  int pending = 0;
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  snprintf(buf, sizeof(buf), "finita l'ultima ondata ricomincia la prima (ondata %d, in arrivo %d, \"%s\"), il tempo scorre (%d -> %d)", g.wave + 1,
           pending, g.msg, t0, g.task_t);
  EXPECT(g.wave == 0 && pending > 0 && !strcmp(g.msg, "ARRIVANO ALTRI!") && g.phase == PH_FIGHT && g.task_t == t0 - 2, buf);
  // The last five seconds tick; at zero nothing more comes and whoever is left runs away.
  quiet();
  const Vec3 s0 = g.L.zones[g.zone].start[0];
  put(0, s0.x, s0.z);
  for (int k = 0; k < 4; ++k) {
    const Vec3 at = v3(s0.x + (float)(k - 2) * 1.5f, 0, s0.z - 6.0f);
    monster_spawn(g, k & 1 ? MO_ARCIERE : MO_GUERRIERO, false, &at);
  }
  g.spawn_left[MO_SCARABEO] = 5;
  g.pl[0].hp = g.pl[0].hp_max * 0.5f;
  g.task_t = 5 * 60 + 30;
  memset(g_snd, 0, sizeof(g_snd));
  for (int f = 0; f < 5 * 60 + 29; ++f) {
    step();
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive) { g.mo[k].rise = 0; g.mo[k].cd = 1000; }      // they stand there: nobody shoots, nobody is hit
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
    g.spawn_left[MO_SCARABEO] = 5;
  }
  const bool running = g.task_t == 1 && !g.task_done && count_monsters(g) == 4 && g_snd[SND_TICK] == 5;
  const int kills0 = g.kills, pk0 = g.pl[0].kills;
  const float hp0 = g.pl[0].hp;
  step();
  int fleeing = 0;
  pending = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) fleeing += g.mo[k].alive && g.mo[k].flee > 0;
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  snprintf(buf, sizeof(buf), "ultimi 5 secondi: %d rintocchi; allo zero niente piu' in arrivo (%d) e scappano tutti e %d", g_snd[SND_TICK], pending,
           fleeing);
  EXPECT(running && g.task_done && g.task_t == 0 && pending == 0 && fleeing == 4 && g.phase == PH_FIGHT, buf);
  // Whoever runs away cannot be hit: no kill, no healing.
  int first = -1;
  for (int k = 0; k < MAX_MONSTERS && first < 0; ++k)
    if (g.mo[k].alive) first = k;
  const float mhp = g.mo[first].hp;
  damage_monster(g, first, 100000.0f, 0, v3(0, 0, 1), 0.0f, false);
  const bool immune = g.mo[first].alive && g.mo[first].hp == mhp;
  int gone = 0;
  for (; gone < 80 && count_monsters(g) > 0; ++gone) step();
  step(2);
  snprintf(buf, sizeof(buf), "spariti in %d fotogrammi, nessun mostro sconfitto (%d -> %d), nessuna cura (%.0f -> %.0f), poi \"%s\"", gone, kills0,
           g.kills, (double)hp0, (double)g.pl[0].hp, g.msg);
  EXPECT(immune && gone <= FLEE_FRAMES && g.kills == kills0 && g.pl[0].kills == pk0 && g.pl[0].hp == hp0 && g.phase == PH_CLEAR &&
             !strcmp(g.msg, "ZONA LIBERA!"),
         buf);
  // The countdown runs only in the fight of the zone, and a zone replayed starts it again.
  start_in(1, 1, 1, "0");
  g.task_t = 600;
  step(100);
  quiet();
  const int mid = g.task_t;
  kill_player(0);
  const int at_fall = g.task_t;
  step(WIPE_ZONE_FRAMES - 1);
  const int still = g.task_t;
  step(1);
  snprintf(buf, sizeof(buf), "da soli, caduti: fermo durante la ripartenza (%d -> %d), poi di nuovo da %d fotogrammi", at_fall, still, g.task_t);
  EXPECT(mid == 500 && still == at_fall && g.phase == PH_FIGHT && g.task_t == 60 * 60 && !g.task_done, buf);
  const uint64_t ha = game_state_hash(g);
  g.task_t--;
  EXPECT(ha != game_state_hash(g), "l'impronta della partita comprende il conto alla rovescia");
}

// --- 6) the cart ----------------------------------------------------------------------------------------

TEST_CASE("6) scorta: il carro avanza solo con un eroe vicino e nessun mostro addosso; le ondate vengono con la strada") {
  const bool in = start_in(2, 1, 1, "0");
  const ZoneDef& zd = g.L.zones[g.zone];
  const float len = level_track_len(&g.L, g.zone);
  Vec3 dir;
  const Vec3 c0 = task_cart_pos(g, g.zone, &dir);
  snprintf(buf, sizeof(buf), "zona 2 di Chichen Itza: tracciato di %.0f m, carro alla partenza (%.1f %.1f), %d ondate", (double)len, (double)c0.x,
           (double)c0.z, zd.nwaves);
  EXPECT(in && task_of(g) == TASK_SCORTA && len >= 20.0f && g.cart_s == 0.0f && dist2d(c0, cell_center(&g.L, zd.track[0][0], zd.track[0][1])) < 0.01f,
         buf);
  g.pl[0].invuln = 100000;
  // Nobody near: it stands still. A hero within 3.5 m: 1 m every second.
  put(0, c0.x - 5.0f, c0.z);
  step(60);
  const float s_far = g.cart_s;
  const int why_far = g.cart_why;
  put(0, c0.x - 2.0f, c0.z);
  step(60);
  const float s_near = g.cart_s;
  snprintf(buf, sizeof(buf), "eroe a 5 m: fermo (%.2f m); a 2 m: %.2f m in un secondo", (double)s_far, (double)s_near);
  EXPECT(s_far == 0.0f && why_far == CART_ALONE && fabsf(s_near - 1.0f) < 0.02f && g.cart_why == CART_MOVES, buf);
  // A monster within 2 m (a flying one too) stops it; at 2.6 m it does not.
  for (int pass = 0; pass < 3; ++pass) {
    quiet();
    const Vec3 c = task_cart_pos(g, g.zone);
    put(0, c.x - 2.5f, c.z);
    const Vec3 at = v3(c.x + (pass == 2 ? 2.6f : 1.6f), 0, c.z);
    monster_spawn(g, pass == 1 ? MO_SCARABEO : MO_GUERRIERO, false, &at);
    const float s0 = g.cart_s;
    for (int f = 0; f < 30; ++f) {
      step();
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].alive) { g.mo[k].pos = v3(at.x, 0, at.z); g.mo[k].cd = 1000; }
      memset(g.spawn_left, 0, sizeof(g.spawn_left));
    }
    snprintf(buf, sizeof(buf), "%s a %.1f m dal carro: %s (%.2f m in mezzo secondo)", pass == 1 ? "uno scarabeo" : "un guerriero",
             pass == 2 ? 2.6 : 1.6, pass == 2 ? "avanza" : "fermo", (double)(g.cart_s - s0));
    EXPECT(pass == 2 ? (g.cart_s - s0 > 0.45f && g.cart_why == CART_MOVES) : (g.cart_s == s0 && g.cart_why == CART_BLOCKED), buf);
  }
  // The waves come with the way covered, not with the kills.
  start_in(2, 1, 1, "0");
  g.pl[0].invuln = 100000;
  g.spawn_wait = 0;
  put(0, c0.x - 6.0f, c0.z);
  step(120);
  const int w_still = g.wave;
  int pending = 0;
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  g.cart_s = len / (float)zd.nwaves - 0.05f;
  const Vec3 c1 = task_cart_pos(g, g.zone);
  put(0, c1.x - 1.5f, c1.z);
  step(2);
  const int w_before = g.wave;
  step(4);
  quiet();
  step(1);
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  snprintf(buf, sizeof(buf), "nessun mostro e carro fermo: resta l'ondata %d; a un terzo della strada arriva la %d (\"%s\")", w_still + 1, g.wave + 1,
           g.msg);
  EXPECT(w_still == 0 && w_before == 0 && g.wave == 1 && !strcmp(g.msg, "ARRIVANO ALTRI!"), buf);
  // At the end of the track: arrived; the zone is clear when nobody is left.
  quiet();
  waves_over();
  g.spawn_wait = 1000000;
  g.cart_s = len - 0.05f;
  const Vec3 c2 = task_cart_pos(g, g.zone);
  put(0, c2.x - 1.5f, c2.z + 1.0f);
  const Vec3 mat = v3(c2.x - 6.0f, 0, c2.z + 3.0f);
  const bool room = monster_spawn(g, MO_ARCIERE, false, &mat);
  memset(g_snd, 0, sizeof(g_snd));
  for (int f = 0; f < 10; ++f) {
    step();
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive) { g.mo[k].pos = v3(mat.x, 0, mat.z); g.mo[k].cd = 1000; }
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
  }
  const bool arrived = g.task_done && g.cart_s == len && g.cart_why == CART_ARRIVED && g.phase == PH_FIGHT && g_snd[SND_CART_ARRIVED] == 1;
  monsters_clear(g);
  g.spawn_wait = 0;
  step(3);
  snprintf(buf, sizeof(buf), "in fondo al tracciato: arrivato (suono %d), e con l'ultimo mostro sconfitto \"%s\"", g_snd[SND_CART_ARRIVED], g.msg);
  EXPECT(room && arrived && g.phase == PH_CLEAR && !strcmp(g.msg, "ZONA LIBERA!"), buf);
  // Replayed: the cart back at the start.
  start_in(2, 1, 1, "0");
  g.cart_s = 9.0f;
  kill_player(0);
  step(WIPE_ZONE_FRAMES);
  const uint64_t ha = game_state_hash(g);
  const float back = g.cart_s;
  g.cart_s = 0.5f;
  snprintf(buf, sizeof(buf), "da soli, caduti: il carro torna alla partenza (%.1f m), ondata %d; l'impronta comprende la sua strada", (double)back,
           g.wave + 1);
  EXPECT(back == 0.0f && g.wave == 0 && !g.task_done && ha != game_state_hash(g), buf);
}

TEST_CASE("7) scorta: quattro eroi a caso attorno al carro che avanza: mai dentro un ostacolo, mai incastrati") {
  start_in(2, 1, 4, "0123");
  const float len = level_track_len(&g.L, g.zone), min = CART_R + PL_R;
  int frames = 0, inside = 0, bad = 0, falls = 0, run = 0, longest = 0, nudged = 0;
  char first[160] = "";
  Vec3 goal[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) goal[i] = g.pl[i].pos;
  for (; frames < 6000 && g.cart_s < len; ++frames) {
    const Vec3 c = task_cart_pos(g, g.zone);
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      Player& p = g.pl[i];
      p.invuln = 1000;
      p.hp = p.hp_max;
      if (frames % 37 == i * 9 || dist2d(p.pos, c) > 3.0f) {
        // a new point around the cart: often right on it, or just in front of it
        const uint32_t h = hmix(77u, (uint32_t)frames, (uint32_t)i);
        const float a = D_TWO_PI * hfloat(78u, (uint32_t)frames, (uint32_t)i), r = (h % 3u) == 0u ? 0.0f : 0.3f + 1.5f * hfloat(79u, (uint32_t)frames, (uint32_t)i);
        goal[i] = v3(c.x + d_cos(a) * r, 0.0f, c.z + d_sin(a) * r);
      }
      const float dx = goal[i].x - p.pos.x, dz = goal[i].z - p.pos.z, l = sqrtf(dx * dx + dz * dz);
      if (l > 0.05f) { g_pads[i].lx = dx / l; g_pads[i].ly = dz / l; }
      if (hmix(80u, (uint32_t)frames, (uint32_t)i) % 29u == 0u) g_pads[i].btn |= (uint16_t)(1u << PAD_R2);
      if (hmix(81u, (uint32_t)frames, (uint32_t)i) % 211u == 0u) {
        const float a = D_TWO_PI * hfloat(82u, (uint32_t)frames, (uint32_t)i);
        push_player(g, i, d_cos(a) * 6.0f, d_sin(a) * 6.0f, 0);
      }
    }
    float was_y[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) was_y[i] = g.pl[i].pos.y;
    step();
    quiet();
    const Vec3 cn = task_cart_pos(g, g.zone);
    bool any = false;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      const Player& p = g.pl[i];
      if (!p.alive) { falls++; continue; }
      if (!level_body_ok(&g.L, p.pos.x, p.pos.z, was_y[i], PL_R - 0.004f, PL_STEP, BODY_WALK)) {    // with the feet it moved with
        bad++;
        if (!first[0]) snprintf(first, sizeof(first), "G%d dentro un ostacolo a %.2f %.2f (fotogramma %d)", i + 1, (double)p.pos.x, (double)p.pos.z, frames);
      }
      if (p.pos.y <= CART_TOP && p.leap_n == 0) {
        if (dist2d(p.pos, cn) < min + 0.01f) nudged++;                   // against it: it has just moved them aside
        if (dist2d(p.pos, cn) < min - 0.03f) { inside++; any = true; }
      }
    }
    run = any ? run + 1 : 0;
    if (run > longest) longest = run;
  }
  // At the end everybody walks away from it.
  const Vec3 c = task_cart_pos(g, g.zone);
  float least = 1e30f;
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const float dx = g.pl[i].pos.x - c.x, dz = g.pl[i].pos.z - c.z, l = sqrtf(dx * dx + dz * dz);
    g_pads[i].lx = l > 0.01f ? dx / l : 1.0f;
    g_pads[i].ly = l > 0.01f ? dz / l : 0.0f;
  }
  Vec3 from[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) from[i] = g.pl[i].pos;
  step(40);
  for (int i = 0; i < MAX_PLAYERS; ++i) least = fminf(least, fmaxf(dist2d(g.pl[i].pos, from[i]), dist2d(g.pl[i].pos, c) - min));
  snprintf(buf, sizeof(buf),
           "%d fotogrammi, carro a %.1f m su %.0f: contro il carro %d volte, dentro il carro %d fotogrammi (di fila al massimo %d), dentro gli ostacoli %d, "
           "cadute %d; alla fine tutti se ne vanno (almeno %.1f m)%s%s",
           frames, (double)g.cart_s, (double)len, nudged, inside, longest, bad, falls, (double)least, first[0] ? " - " : "", first);
  EXPECT(g.cart_s >= len && nudged > 200 && bad == 0 && falls == 0 && longest <= 3 && least > 1.0f, buf);
}

// --- 8) mini-bosses ---------------------------------------------------------------------------------------

// The last zone of map `map` with the waves over: the mini-boss is announced and arrives. Its index.
static int to_miniboss(int map, int n, const char* chars) {
  if (!start_in(map, 2, n, chars)) return -1;
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 100000;
  waves_over();
  step(MB_WARN_FRAMES + 4);
  const int k = miniboss_find(g);
  if (k >= 0) g.mo[k].rise = 0;
  return k;
}

// The mini-boss still, ready, at the start of a free stretch (find_lane), facing along it.
static bool arena_for(int k, float ahead, float side, Vec3* c, Vec3* dir, Vec3* perp) {
  if (!find_lane(ahead, side, c, dir, perp)) return false;
  Monster& m = g.mo[k];
  m.pos = v3(c->x, 0.0f, c->z);
  m.vx = m.vz = m.kx = m.kz = 0.0f;
  m.yaw = yaw_of(dir->x, dir->z);
  return true;
}
// Player i at `along` metres along dir and `across` along perp from c.
static void put_rel(int i, Vec3 c, Vec3 dir, Vec3 perp, float along, float across) {
  put(i, c.x + dir.x * along + perp.x * across, c.z + dir.z * along + perp.z * across);
}

TEST_CASE("8) mini-boss: arriva solo a zona finita, piu' grande e piu' forte; la mappa finisce quando cade") {
  static const float K[3] = { 14.0f, 6.0f, 40.0f };
  static const int TYPE[3] = { MO_SCORPIONE, MO_GUERRIERO, MO_SCARABEO };
  for (int map = 0; map < 3; ++map) {
    const bool in = start_in(map, 2, 2, "01");
    const MonDef& d = MONS[TYPE[map]];
    // Waves still to come, or somebody alive: no mini-boss.
    g.spawn_wait = 0;
    const Vec3 s0 = g.L.zones[g.zone].start[0];
    const Vec3 at = v3(s0.x, 0, s0.z - 6.0f);
    monster_spawn(g, MO_ARCIERE, false, &at);
    g.wave = g.L.zones[g.zone].nwaves - 1;
    for (int f = 0; f < 30; ++f) {
      step();
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].alive) g.mo[k].cd = 1000;
      for (int i = 0; i < 2; ++i) g.pl[i].invuln = 1000;
    }
    const bool waiting = g.mb_state == MB_NONE && g.phase == PH_FIGHT;
    monsters_clear(g);
    memset(g_snd, 0, sizeof(g_snd));
    step(2);
    const bool warned = g.mb_state == MB_WARN && g.phase == PH_FIGHT && miniboss_find(g) < 0 && g_snd[SND_MINIBOSS] == 1 &&
                        !strcmp(g.msg, d.elite_come[0]);
    step(MB_WARN_FRAMES - 4);
    const bool not_yet = miniboss_find(g) < 0;
    // Where it must appear: the spawn point farthest from the players.
    const ZoneDef& zd = g.L.zones[g.zone];
    Vec3 want = v3(0, 0, 0);
    float best = -1.0f;
    for (int k = 0; k < zd.nspawn; ++k) {
      const Vec3 sp = cell_center(&g.L, zd.spawn[k][0], zd.spawn[k][1]);
      const float dm = fminf(dist2d(sp, g.pl[0].pos), dist2d(sp, g.pl[1].pos));
      if (dm > best) { best = dm; want = sp; }
    }
    const Vec3 pl0 = g.pl[0].pos, pl1 = g.pl[1].pos;
    step(6);
    const int k = miniboss_find(g);
    snprintf(buf, sizeof(buf), "%s: con mostri vivi non arriva; a zona finita l'annuncio \"%s\" e dopo %d fotogrammi eccolo", g.L.name, g.msg,
             MB_WARN_FRAMES);
    EXPECT(in && waiting && warned && not_yet && k >= 0 && g.mb_state == MB_FIGHT, buf);
    if (k < 0) continue;
    const Monster& m = g.mo[k];
    const float hp = d.hp * K[map] * (0.5f + 0.5f * 2.0f);
    // On foot it takes the farthest spawn point where it fits with its size and from where it can reach
    // the heroes (a point in a narrow corner will not do): next to a spawn point, far from the players.
    float near = 1e30f;
    for (int s = 0; s < zd.nspawn; ++s) near = fminf(near, dist2d(m.pos, cell_center(&g.L, zd.spawn[s][0], zd.spawn[s][1])));
    const float away = fminf(dist2d(m.pos, pl0), dist2d(m.pos, pl1));
    const bool place = d.flying ? dist2d(m.pos, want) < 1.0f : (near < 2.6f && away > 0.6f * best);
    snprintf(buf, sizeof(buf),
             "%s: vita %.0f (attesa %.0f), danno %.1f (%.1f), velocita' %.2f (%.2f), raggio %.2f; a %.1f m da un punto di uscita e a %.1f m dai "
             "giocatori (il punto piu' lontano e' a %.1f m)",
             tr(MINIBOSS_NAME[m.type]), (double)m.hp, (double)hp, (double)m.dmg, (double)(d.dmg * 1.5f), (double)m.speed, (double)(d.speed * 0.9f),
             (double)monster_r(m), (double)near, (double)away, (double)best);
    EXPECT(m.type == TYPE[map] && m.elite && fabsf(m.hp - hp) < 0.5f && m.hp == m.hp_max && fabsf(m.dmg - d.dmg * 1.5f) < 0.01f &&
               fabsf(m.speed - d.speed * 0.9f) < 0.01f && fabsf(monster_r(m) - d.r * ELITE_SCALE) < 0.001f &&
               fabsf(monster_h(m) - d.h * ELITE_SCALE) < 0.001f && place && !m.summoned && MINIBOSS_NAME[m.type] != 0,
           buf);
    // Alone in the zone, it keeps the map open; when it falls, the kill is of whoever hit last.
    g.mo[k].rise = 0;
    for (int f = 0; f < 200; ++f) {
      step();
      if (miniboss_find(g) >= 0) { g.mo[miniboss_find(g)].cd = 1000; g.mo[miniboss_find(g)].el_cd = 1000; g.mo[miniboss_find(g)].el_swarm = 1000; }
    }
    const bool open = g.phase == PH_FIGHT && miniboss_find(g) == k;
    const Vec3 side = v3(g.mo[k].pos.x + 2.0f, 0, g.mo[k].pos.z);
    monster_spawn(g, MO_SCARABEO, true, &side);
    const int kills1 = g.pl[1].kills, total = g.kills;
    memset(g_snd, 0, sizeof(g_snd));
    damage_monster(g, k, 1.0f, 0, v3(0, 0, 1), 0.0f, false);
    damage_monster(g, k, 1000000.0f, 1, v3(0, 0, 1), 0.0f, false);
    const bool down = miniboss_find(g) < 0 && g.mb_state == MB_DEAD && g.pl[1].kills == kills1 + 1 && g.kills == total + 1 &&
                      g_snd[SND_MINIBOSS_DOWN] == 1 && !strcmp(g.msg, d.elite_won);
    int fled = 0;
    for (int j = 0; j < MAX_MONSTERS; ++j) fled += g.mo[j].alive && g.mo[j].flee > 0;
    // Even if the last hero falls now, the map is won.
    kill_player(0);
    kill_player(1);
    int f = 0;
    for (; f < 300 && g.phase == PH_FIGHT; ++f) step();
    snprintf(buf, sizeof(buf), "%s: finche' c'e' la mappa non finisce; sconfitto (suo il mostro di chi da' l'ultimo colpo, i rinforzi scappano: %d), "
                               "dopo %d fotogrammi \"%s\"",
             tr(MINIBOSS_NAME[TYPE[map]]), fled, f, g.msg);
    EXPECT(open && down && fled == 1 && g.phase == PH_MAP_DONE && f >= MB_DONE_FRAMES - 2 && f <= MB_DONE_FRAMES + FLEE_FRAMES + 4 &&
               !strcmp(g.msg, "MAPPA COMPLETATA!") && g.kills == total + 1,
           buf);
  }
}

TEST_CASE("9) scorpione reale: carica nella corsia segnata, poi la codata nel cerchio; a meta' vita tre scorpioni") {
  const int k = to_miniboss(0, 2, "01");
  Vec3 c, dir, perp;
  const bool room = k >= 0 && arena_for(k, 5.5f, 3.0f, &c, &dir, &perp);
  EXPECT(room, "posto libero per la prova");
  if (!room) return;
  Monster& m = g.mo[k];
  const float r = monster_r(m);
  // Player 1 in front at 4 m (the nearest: the target), player 2 at 3 m to the side of the lane.
  put_rel(0, c, dir, perp, 4.0f, 0.0f);
  put_rel(1, c, dir, perp, 3.0f, 3.0f);
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
  miniboss_force(g, k);
  step(2);
  const Marker* lane = find_marker(MK_LANE);
  snprintf(buf, sizeof(buf), "prepara la carica: corsia rossa verso il giocatore, larga %.2f m per lato e lunga %.1f m, per %d fotogrammi",
           lane ? (double)lane->r : 0.0, lane ? (double)lane->len : 0.0, lane ? lane->fire_at : 0);
  EXPECT(lane && fabsf(d_wrap_pi(lane->yaw - yaw_to(c, g.pl[0].pos))) < 0.05f && fabsf(lane->r - (r + 0.1f)) < 0.01f && lane->len >= 5.0f &&
             lane->fire_at == 40 && dist2d(lane->pos, c) < 0.1f,
         buf);
  const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
  const int wind = lane ? lane->fire_at : 40;
  step(wind - 3);
  const bool still = dist2d(m.pos, c) < 0.05f && g.pl[0].hp == h0;
  int f = 0;
  for (; f < 120 && m.el_act != EM_SLAM; ++f) {
    step();
    put_rel(1, c, dir, perp, 3.0f, 3.0f);
    if (g.pl[0].hp < h0) g.pl[0].invuln = 0;      // still in the lane: it must not take a second hit
  }
  snprintf(buf, sizeof(buf), "fermo mentre prepara; poi corre: chi e' nella corsia prende %.0f una volta sola, chi e' fuori niente (%.0f)",
           (double)(h0 - g.pl[0].hp), (double)(h1 - g.pl[1].hp));
  EXPECT(still && fabsf((h0 - g.pl[0].hp) - m.dmg) < 0.01f && g.pl[1].hp == h1 && m.el_act == EM_SLAM && dist2d(m.pos, c) > 3.0f, buf);
  // The tail slam: ring of 3 m around it, 36 frames; inside it one hit, outside nothing.
  const Marker* ring = find_marker(MK_LOB);
  const Vec3 at = m.pos;
  put_rel(0, at, dir, perp, -2.0f, 0.0f);
  put_rel(1, at, dir, perp, -3.9f, 0.0f);
  g.pl[0].hp = g.pl[0].hp_max;
  for (int i = 0; i < 2; ++i) { g.pl[i].invuln = 0; g.pl[i].kx = g.pl[i].kz = 0.0f; }
  const float a0 = g.pl[0].hp, a1 = g.pl[1].hp;
  snprintf(buf, sizeof(buf), "dopo la carica la codata: cerchio rosso di %.1f m attorno a lui per %d fotogrammi", ring ? (double)ring->r : 0.0,
           ring ? ring->life : 0);
  EXPECT(ring && fabsf(ring->r - ELITE_SLAM_R) < 0.01f && ring->life == 36 && dist2d(ring->pos, at) < 0.3f, buf);
  step(33);
  const bool before = g.pl[0].hp == a0 && m.el_act == EM_SLAM;
  for (f = 0; f < 10 && m.el_act == EM_SLAM; ++f) step();
  const float took = a0 - g.pl[0].hp;
  step(40);
  snprintf(buf, sizeof(buf), "allo scadere: a 2 m prende %.0f (una volta: dopo altri 40 fotogrammi %.0f), a 3,9 m niente (%.0f)", (double)took,
           (double)(a0 - g.pl[0].hp), (double)(a1 - g.pl[1].hp));
  EXPECT(before && fabsf(took - m.dmg) < 0.01f && fabsf((a0 - g.pl[0].hp) - m.dmg) < 0.01f && g.pl[1].hp == a1, buf);
  // Half health: three scorpions, once.
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  m.cd = 100000;
  const int before_n = count_summoned(MO_SCORPIONE);
  m.hp = m.hp_max * 0.55f;
  step(2);
  const int above = count_summoned(MO_SCORPIONE);
  m.hp = m.hp_max * 0.49f;
  step(2);
  const int called = count_summoned(MO_SCORPIONE);
  m.hp = m.hp_max * 0.2f;
  step(30);
  snprintf(buf, sizeof(buf), "sopra meta' vita nessun rinforzo (%d); sotto, tre scorpioni chiamati (%d) e poi basta (%d)", above - before_n,
           called - before_n, count_summoned(MO_SCORPIONE) - before_n);
  EXPECT(above == before_n && called == before_n + 3 && count_summoned(MO_SCORPIONE) == called, buf);
}

TEST_CASE("10) generale di terracotta: fendente di mezzo giro a 3,2 m; a 2/3 e a 1/3 della vita due arcieri") {
  const int k = to_miniboss(1, 2, "01");
  Vec3 c, dir, perp;
  const bool room = k >= 0 && arena_for(k, 4.5f, 3.5f, &c, &dir, &perp);
  EXPECT(room, "posto libero per la prova");
  if (!room) return;
  Monster& m = g.mo[k];
  // Player 1 in front at 2.4 m; player 2 at 100 degrees from there, a little behind the line of the swing.
  put_rel(0, c, dir, perp, 2.4f, 0.0f);
  put_rel(1, c, dir, perp, 2.6f * d_cos(1.75f), 2.6f * d_sin(1.75f));
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
  miniboss_force(g, k);
  step(2);
  const Marker* sw = find_marker(MK_SWEEP);
  snprintf(buf, sizeof(buf), "prepara il fendente: mezzo cerchio rosso di %.1f m verso il giocatore, %.0f gradi per lato, %d fotogrammi",
           sw ? (double)sw->r : 0.0, sw ? (double)(marker_sweep_half(*sw) * 57.2958f) : 0.0, sw ? sw->fire_at : 0);
  EXPECT(sw && fabsf(sw->r - ELITE_SWEEP_R) < 0.01f && fabsf(marker_sweep_half(*sw) - ELITE_SWEEP_HALF) < 0.001f && sw->fire_at == 36 &&
             fabsf(d_wrap_pi(sw->yaw - yaw_to(c, g.pl[0].pos))) < 0.05f,
         buf);
  const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
  int f = 0;
  for (; f < 60 && g.pl[0].hp == h0; ++f) {
    step();
    if (g.pl[0].hp == h0) { put_rel(0, c, dir, perp, 2.4f, 0.0f); put_rel(1, c, dir, perp, 2.6f * d_cos(1.75f), 2.6f * d_sin(1.75f)); }
  }
  const float took = h0 - g.pl[0].hp;
  g.pl[0].invuln = 0;
  step(30);
  snprintf(buf, sizeof(buf), "dopo %d fotogrammi il colpo: davanti prende %.0f (una volta sola: %.0f), a 100 gradi niente (%.0f)", f + 2, (double)took,
           (double)(h0 - g.pl[0].hp), (double)(h1 - g.pl[1].hp));
  EXPECT(f + 2 >= 36 && f + 2 <= 38 && fabsf(took - m.dmg) < 0.01f && fabsf((h0 - g.pl[0].hp) - m.dmg) < 0.01f && g.pl[1].hp == h1, buf);
  // At 80 degrees (inside the half turn) one is hit, at 3.9 m in front (beyond the reach) not.
  m.pos = v3(c.x, 0, c.z);
  m.yaw = yaw_of(dir.x, dir.z);
  g.pl[0].hp = g.pl[0].hp_max;
  put_rel(0, c, dir, perp, 2.4f, 0.0f);
  put_rel(1, c, dir, perp, 3.9f, 0.0f);
  miniboss_force(g, k);
  step(2);
  put_rel(0, c, dir, perp, 2.6f * d_cos(1.4f), 2.6f * d_sin(1.4f));
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
  const float b0 = g.pl[0].hp, b1 = g.pl[1].hp;
  for (f = 0; f < 50 && g.pl[0].hp == b0; ++f) {
    step();
    if (g.pl[0].hp == b0) { put_rel(0, c, dir, perp, 2.6f * d_cos(1.4f), 2.6f * d_sin(1.4f)); put_rel(1, c, dir, perp, 3.9f, 0.0f); }
  }
  snprintf(buf, sizeof(buf), "a 80 gradi di lato si viene colpiti (%.0f), a 3,9 m davanti no (%.0f)", (double)(b0 - g.pl[0].hp), (double)(b1 - g.pl[1].hp));
  EXPECT(fabsf((b0 - g.pl[0].hp) - m.dmg) < 0.01f && g.pl[1].hp == b1, buf);
  // Reinforcements: two archers at 2/3 and two more at 1/3.
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  m.cd = 100000;
  const int n0 = count_summoned(MO_ARCIERE);
  m.hp = m.hp_max * 0.7f;
  step(2);
  const int n1 = count_summoned(MO_ARCIERE);
  m.hp = m.hp_max * 0.65f;
  step(2);
  const int n2 = count_summoned(MO_ARCIERE);
  m.hp = m.hp_max * 0.5f;
  step(20);
  const int n3 = count_summoned(MO_ARCIERE);
  m.hp = m.hp_max * 0.3f;
  step(2);
  const int n4 = count_summoned(MO_ARCIERE);
  step(30);
  snprintf(buf, sizeof(buf), "arcieri chiamati: sopra i 2/3 %d, sotto %d (e restano %d), sotto 1/3 %d (e restano %d)", n1 - n0, n2 - n0, n3 - n0, n4 - n0,
           count_summoned(MO_ARCIERE) - n0);
  EXPECT(n1 == n0 && n2 == n0 + 2 && n3 == n2 && n4 == n0 + 4 && count_summoned(MO_ARCIERE) == n4, buf);
}

TEST_CASE("11) scarabeo d'oro: vola, si tuffa nella corsia segnata; ogni 10 secondi quattro scarabei se c'e' posto") {
  const int k = to_miniboss(2, 2, "01");
  Vec3 c, dir, perp;
  const bool room = k >= 0 && arena_for(k, 5.5f, 3.0f, &c, &dir, &perp);
  EXPECT(room, "posto libero per la prova");
  if (!room) return;
  Monster& m = g.mo[k];
  m.el_swarm = 100000;
  put_rel(0, c, dir, perp, 4.0f, 0.0f);
  put_rel(1, c, dir, perp, 3.0f, 3.0f);
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 0;
  miniboss_force(g, k);
  int f = 0;
  for (; f < 10 && m.el_act != EM_DIVE; ++f) {
    step();
    m.pos = v3(c.x, 0, c.z);
  }
  const Marker* lane = find_marker(MK_LANE);
  snprintf(buf, sizeof(buf), "vola (a %.1f m da terra) e prepara il tuffo: corsia rossa verso il giocatore lunga %.1f m, %d fotogrammi", (double)m.fly,
           lane ? (double)lane->len : 0.0, lane ? lane->fire_at : 0);
  EXPECT(MONS[m.type].flying && m.fly > 1.25f && m.el_act == EM_DIVE && lane && lane->fire_at == 42 && lane->len >= 5.0f &&
             fabsf(d_wrap_pi(lane->yaw - yaw_to(c, g.pl[0].pos))) < 0.1f,
         buf);
  const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
  step(38);
  const bool still = dist2d(m.pos, c) < 0.3f && g.pl[0].hp == h0;
  for (f = 0; f < 120 && m.el_act == EM_DIVE; ++f) {
    step();
    put_rel(1, c, dir, perp, 3.0f, 3.0f);
    if (g.pl[0].hp < h0) g.pl[0].invuln = 0;
  }
  snprintf(buf, sizeof(buf), "fermo per aria mentre prepara; poi il tuffo: chi e' nella corsia prende %.0f una volta sola, chi e' fuori niente (%.0f)",
           (double)(h0 - g.pl[0].hp), (double)(h1 - g.pl[1].hp));
  EXPECT(still && fabsf((h0 - g.pl[0].hp) - m.dmg * 2.0f) < 0.01f && g.pl[1].hp == h1 && dist2d(m.pos, c) > 4.0f, buf);
  // The swarm: four scarabs every ten seconds, only with fewer than eight monsters around.
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  monsters_clear(g);
  const Vec3 at = v3(c.x, 0, c.z);
  const int kk = miniboss_spawn(g, MO_SCARABEO);
  EXPECT(kk >= 0, "di nuovo lo scarabeo d'oro");
  if (kk < 0) return;
  Monster& s = g.mo[kk];
  s.rise = 0;
  s.pos = at;
  s.el_cd = 100000;
  s.el_swarm = 3;
  step(2);
  const bool waits = count_summoned(MO_SCARABEO) == 0;
  step(2);
  const int n1 = count_summoned(MO_SCARABEO), next = s.el_swarm;
  for (int j = 0; j < 3; ++j) {
    const Vec3 p = v3(c.x + dir.x * (1.0f + (float)j), 0, c.z + dir.z * (1.0f + (float)j));
    monster_spawn(g, MO_SCARABEO, false, &p);
  }
  s.el_swarm = 1;
  step(2);
  snprintf(buf, sizeof(buf), "allo scadere quattro scarabei chiamati (%d), il prossimo sciame tra %d fotogrammi; con 8 mostri in giro niente (%d)", n1,
           next, count_summoned(MO_SCARABEO));
  EXPECT(waits && n1 == 4 && next > 590 && next <= 600 && count_monsters(g) == 8 && count_summoned(MO_SCARABEO) == 4, buf);
}

TEST_CASE("12) mini-boss: da soli, chi cade ritrova solo lui, con la vita piena") {
  const int k = to_miniboss(0, 1, "0");
  EXPECT(k >= 0 && g.mb_state == MB_FIGHT, "lo scorpione reale e' arrivato");
  if (k < 0) return;
  const float full = g.mo[k].hp_max;
  g.mo[k].hp = full * 0.4f;
  step(3);                                      // (its three scorpions are called)
  const int minions = count_monsters(g) - 1;
  g.pl[0].invuln = 0;
  kill_player(0);
  const bool wipe = g.phase == PH_WIPE && !g.wipe_map;
  step(WIPE_ZONE_FRAMES);
  int pending = 0;
  for (int j = 0; j < MO_NTYPES; ++j) pending += g.spawn_left[j];
  const bool again = g.phase == PH_FIGHT && g.zone == 2 && g.mb_state == MB_WARN && count_monsters(g) == 0 && pending == 0 &&
                     g.wave == g.L.zones[2].nwaves - 1 && g.pl[0].alive;
  int f = 0, others = 0;
  for (; f < 400 && miniboss_find(g) < 0; ++f) {
    step();
    for (int j = 0; j < MO_NTYPES; ++j) others += g.spawn_left[j];
    others += count_monsters(g) - (miniboss_find(g) >= 0 ? 1 : 0);
  }
  const int k2 = miniboss_find(g);
  snprintf(buf, sizeof(buf), "caduti con lui al 40%% (e %d rinforzi): la zona riparte senza ondate, lui torna dopo %d fotogrammi con %.0f di vita su %.0f",
           minions, f, k2 >= 0 ? (double)g.mo[k2].hp : 0.0, (double)full);
  EXPECT(minions == 3 && wipe && again && k2 >= 0 && others == 0 && g.mo[k2].hp == full && g.mo[k2].calls == 0 && f > MB_WARN_FRAMES &&
             g.mb_state == MB_FIGHT,
         buf);
  // Out of lives: the map from the start, with its waves and no mini-boss called.
  g.pl[0].lives = 1;
  g.pl[0].invuln = 0;
  kill_player(0);
  step(WIPE_MAP_FRAMES + 2);
  pending = 0;
  for (int j = 0; j < MO_NTYPES; ++j) pending += g.spawn_left[j];
  snprintf(buf, sizeof(buf), "finite le vite la mappa ricomincia: zona %d, %d mostri in arrivo, nessun mini-boss chiamato", g.zone + 1, pending);
  EXPECT(g.zone == 0 && pending > 0 && g.mb_state == MB_NONE && miniboss_find(g) < 0, buf);
}

// --- 16-19) the fixes after the review of 0.6 (they are here, before the long runs of the automatic players) ----------

// Player 0 stands still in the middle of cell (cx, cz) of the map while mini-boss k comes for it:
// the frames until it hits or touches the player (-1: not within `frames`). The player gets its
// health back at every frame, so that it never falls.
static int wait_for_hit(int k, int cx, int cz, int frames, bool* hit, float* nearest) {
  const Vec3 c = cell_center(&g.L, cx, cz);
  put(0, c.x, c.z);
  *hit = false;
  *nearest = 1e30f;
  memset(g_pads, 0, sizeof(g_pads));
  for (int f = 0; f < frames; ++f) {
    g.pl[0].invuln = 0;
    g.pl[0].hp = g.pl[0].hp_max;
    const float hp = g.pl[0].hp;
    step();
    const Monster& m = g.mo[k];
    if (!m.alive || !g.pl[0].alive) return -1;
    const float d = dist2d(m.pos, g.pl[0].pos);
    *nearest = fminf(*nearest, d);
    if (g.pl[0].hp < hp) *hit = true;
    if (*hit || d <= monster_r(m) + PL_R + 0.25f) return f + 1;
  }
  return -1;
}

TEST_CASE("16) mini-boss a piedi: arriva a chi sta negli angoli, non esce addosso a nessuno, non cammina contro i muri") {
  // The corners where at first one could stand untouched (the royal scorpion and the general did
  // not pass through anything two cells wide, and walked against the wall in between).
  struct Spot { int map, cx, cz; const char* what; };
  static const Spot SPOTS[] = {
    { 0, 2, 7, "la stanza a nord-ovest" }, { 0, 30, 7, "la stanza a nord-est" }, { 0, 5, 2, "sotto il muro a nord, tra la palma e le colonne" },
    { 0, 8, 1, "tra le due colonne spezzate" }, { 0, 4, 20, "dietro la piattaforma" },
    { 1, 14, 4, "il cortile tra le due torri" }, { 1, 18, 6, "tra la torre e il cammino di ronda" }, { 1, 3, 21, "dietro il pino a sud-ovest" } };
  for (const Spot& s : SPOTS) {
    const int k = to_miniboss(s.map, 1, "0");
    EXPECT(k >= 0, "il mini-boss arriva");
    if (k < 0) continue;
    bool hit = false;
    float nearest = 0.0f;
    const float from = dist2d(g.mo[k].pos, cell_center(&g.L, s.cx, s.cz));
    const int f = wait_for_hit(k, s.cx, s.cz, 2400, &hit, &nearest);
    snprintf(buf, sizeof(buf), "%s, %s (colonna %d, riga %d): %s dopo %d fotogrammi (partiva da %.1f m, e' arrivato a %.2f m)", g.L.name, s.what,
             s.cx + 1, s.cz + 1, hit ? "colpito" : "raggiunto", f, (double)from, (double)nearest);
    EXPECT(f > 0, buf);
  }
  // Wherever the heroes wait for it, it never comes out within MB_SPAWN_MIN of one of them: four
  // heroes on spawn points picked at random, with all the spawn points of the zone and with two only
  // (then there is a hero on each of them, and it comes out somewhere else).
  for (int map = 0; map < 3; ++map) {
    const bool in = start_in(map, 2, 4, "0123");
    ZoneDef& zd = g.L.zones[g.zone];
    const int nspawn = zd.nspawn;
    float least = 1e30f;
    int tries = 0, misfit = 0;
    for (int t = 0; t < 40 && in; ++t) {
      zd.nspawn = t < 20 ? nspawn : 2;
      for (int i = 0; i < 4; ++i) {
        const int s = t < 20 ? (int)(hmix((uint32_t)map, (uint32_t)t, (uint32_t)i) % (uint32_t)nspawn) : (i & 1);
        const Vec3 sp = cell_center(&g.L, zd.spawn[s][0], zd.spawn[s][1]);
        put(i, sp.x + (t < 20 ? 0.0f : 0.3f * (float)(i / 2)), sp.z);
      }
      monsters_clear(g);
      const int k = miniboss_spawn(g, g.L.miniboss);
      if (k < 0) continue;
      tries++;
      const Monster& m = g.mo[k];
      for (int i = 0; i < 4; ++i) least = fminf(least, dist2d(m.pos, g.pl[i].pos));
      if (!MONS[m.type].flying && !level_fits(&g.L, g.zone, m.pos.x, m.pos.z, monster_r(m))) misfit++;
    }
    zd.nspawn = nspawn;
    monsters_clear(g);
    snprintf(buf, sizeof(buf), "%s: in %d prove con quattro eroi sui punti di uscita non esce mai a meno di %.1f m da un eroe (il piu' vicino a %.1f m), sempre dove ci sta",
             g.L.name, tries, (double)MB_SPAWN_MIN, (double)least);
    EXPECT(in && tries == 40 && least >= MB_SPAWN_MIN && misfit == 0, buf);
  }
  {
    // The hero waits behind the columns in the north-west corner (at first it came out 0.3 m from it).
    const bool in = start_in(0, 2, 1, "0");
    const Vec3 c = cell_center(&g.L, 5, 2);
    put(0, c.x, c.z);
    g.pl[0].invuln = 100000;
    waves_over();
    step(MB_WARN_FRAMES + 4);
    const int k = miniboss_find(g);
    const float d = k >= 0 ? dist2d(g.mo[k].pos, g.pl[0].pos) : 0.0f;
    snprintf(buf, sizeof(buf), "con l'eroe nell'angolo a nord-ovest lo scorpione reale esce a %.1f m da lui", (double)d);
    EXPECT(in && k >= 0 && d >= MB_SPAWN_MIN, buf);
  }
  // A hero where it cannot get at all (a room closed with blocks, made here) and one in the open:
  // it goes for the one in the open even if the other is nearer; with both in the room it goes to
  // the nearest point it can reach and waits there, without pushing against the blocks.
  static const int KIND[2] = { MO_SCORPIONE, MO_GUERRIERO };
  for (int t = 0; t < 2; ++t) {
    const bool in = start_in(0, 2, 2, "01");
    static const int WALL[5][2] = { { 1, 3 }, { 2, 3 }, { 3, 3 }, { 2, 8 }, { 3, 8 } };
    for (const auto& w : WALL) g.L.cell[w[1]][w[0]] = C_CRATE;
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
    const Vec3 room = cell_center(&g.L, 2, 6), open = g.L.zones[g.zone].start[1], at = cell_center(&g.L, 8, 9);
    put(0, room.x, room.z);
    put(1, open.x, open.z);
    const int k = miniboss_spawn(g, KIND[t]);
    EXPECT(in && k >= 0, "il mini-boss di prova");
    if (k < 0) continue;
    Monster& m = g.mo[k];
    m.rise = 0;
    m.pos = v3(at.x, 0.0f, at.z);
    m.last_seen = m.way = m.pos;
    const float r = monster_r(m);
    const bool closed = !level_fit_near(&g.L, g.session.boss_free, FIT_EDGE, room.x, room.z, MINIBOSS_REACH + 0.71f) &&
                        level_fit_near(&g.L, g.session.boss_free, FIT_EDGE, open.x, open.z, MINIBOSS_REACH + 0.71f);
    memset(g_pads, 0, sizeof(g_pads));
    step(40);
    const int target = m.target;
    const float d_room = dist2d(m.pos, room), d_open = dist2d(m.pos, open);
    put(1, room.x - 1.0f, room.z - 1.0f);
    Vec3 before = m.pos;
    float pushing = 0.0f;
    for (int f = 0; f < 600; ++f) {
      step();
      for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
      if (f == 479) before = m.pos;
      if (f >= 480) pushing = fmaxf(pushing, sqrtf(m.vx * m.vx + m.vz * m.vz));
    }
    const Vec3 hero = g.pl[m.target >= 0 ? m.target : 0].pos;
    float best = 1e30f;
    for (int n = 0; n < g.L.W * 2 * g.L.H * 2; ++n)
      if (g.session.boss_free[n] == 2) best = fminf(best, dist2d(level_fit_node(&g.L, n, FIT_EDGE), hero));
    const float d_end = dist2d(m.pos, hero), moved = dist2d(m.pos, before);
    snprintf(buf, sizeof(buf),
             "%s (raggio %.2f): con un eroe chiuso in una stanza a %.1f m e uno all'aperto a %.1f m va per quello all'aperto (bersaglio %d); con tutti e due "
             "nella stanza si ferma a %.2f m (piu' vicino di cosi' non arriva: %.2f m), senza spingere (%.2f m in 2 secondi, velocita' %.2f)",
             tr(MINIBOSS_NAME[m.type]), (double)r, (double)d_room, (double)d_open, target + 1, (double)d_end, (double)best, (double)moved, (double)pushing);
    EXPECT(closed && d_room < d_open && target == 1 && d_end <= best + 0.6f && moved < 0.25f && pushing < 0.3f, buf);
  }
}

TEST_CASE("17) colpi a bruciapelo: contro un bersaglio o una cassa i colpi contano (prima si spegnevano nella canna)") {
  static const char* const WHO[4] = { "0", "1", "2", "3" };
  for (int ch = 0; ch < 4; ++ch) {
    float lost[2] = { 0.0f, 0.0f };
    bool in = true;
    for (int pass = 0; pass < 2; ++pass) {        // pressed against the obelisk, walking into it; then from 0.45 m further back
      in = start_in(0, 1, 1, WHO[ch]) && in;
      const Vec3 c = target_pos(0), side = beside_target(0, 1);
      const float dx = side.x - c.x, dz = side.z - c.z, off = 0.5f + PL_R + 0.01f + (pass ? 0.45f : 0.0f);
      put(0, c.x + dx * off, c.z + dz * off);
      const float h0 = target_hp(0);
      for (int f = 0; f < 300; ++f) {
        memset(g_pads, 0, sizeof(g_pads));
        aim_at(0, c, true);
        if (!pass) { g_pads[0].lx = -dx; g_pads[0].ly = -dz; }
        step();
        g.task_t = 1000;
      }
      lost[pass] = h0 - target_hp(0);
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s contro l'obelisco: in 5 secondi gli toglie %.0f di vita su %.0f (da 0,45 m piu' indietro: %.0f)", tr(CHARS[g.pl[0].ch].name),
             (double)lost[0], (double)TARGET_HP, (double)lost[1]);
    EXPECT(in && lost[1] > 60.0f && lost[0] >= 0.85f * lost[1], buf);
  }
  // A crate too: pressed against it, it breaks.
  const bool in = start_in(0, 2, 1, "0");
  int d = -1;
  Vec3 from = v3(0, 0, 0), c = v3(0, 0, 0);
  for (int i = 0; i < g.L.ndyn && d < 0; ++i) {
    const DynCell& dc = g.L.dyn[i];
    if (dc.type != C_BREAK || dc.capsule || dc.zone != g.zone) continue;
    static const int D[4][2] = { { 0, 1 }, { 1, 0 }, { -1, 0 }, { 0, -1 } };
    for (int j = 0; j < 4 && d < 0; ++j) {
      const int x = dc.cx + D[j][0], z = dc.cz + D[j][1];
      if (g.L.zone[z][x] != g.zone || g.L.cell[z][x] != C_FLOOR) continue;
      d = i;
      c = cell_center(&g.L, dc.cx, dc.cz);
      from = v3(c.x + (float)D[j][0] * (0.5f + PL_R + 0.01f), 0.0f, c.z + (float)D[j][1] * (0.5f + PL_R + 0.01f));
    }
  }
  EXPECT(in && d >= 0, "una cassa con un lato libero nella zona 3 delle Piramidi");
  if (d < 0) return;
  put(0, from.x, from.z);
  const float h0 = g.L.dyn[d].hp;
  int f = 0;
  for (; f < 240 && g.L.dyn[d].hp > 0.0f; ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    aim_at(0, c, true);
    g_pads[0].lx = c.x - g.pl[0].pos.x;
    g_pads[0].ly = c.z - g.pl[0].pos.z;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "Astro contro un'anfora: rotta dopo %d fotogrammi (vita %.0f -> %.0f)", f, (double)h0, (double)g.L.dyn[d].hp);
  EXPECT(g.L.dyn[d].hp <= 0.0f, buf);
}

TEST_CASE("18) tutti a terra: il mini-boss non prende piu' danni (prima lo si sconfiggeva da caduti, e poi tornava)") {
  const int k = to_miniboss(0, 1, "0");
  EXPECT(k >= 0 && g.mb_state == MB_FIGHT, "lo scorpione reale e' arrivato");
  if (k < 0) return;
  const float full = g.mo[k].hp_max;
  g.mo[k].hp = 5.0f;
  const int xp0 = g.xp_run;
  memset(g_snd, 0, sizeof(g_snd));
  g.pl[0].invuln = 0;
  kill_player(0);
  const bool wipe = g.phase == PH_WIPE && !g.wipe_map;
  char msg[sizeof(g.msg)];
  snprintf(msg, sizeof(msg), "%s", g.msg);
  // The bomb that was in flight, the fire that still burns: now they do nothing to it.
  damage_monster(g, k, 500.0f, 0, v3(1, 0, 0), 0.0f, false);
  step(5);
  const bool spared = g.mo[k].alive && g.mo[k].hp == 5.0f && g.mb_state == MB_FIGHT && g_snd[SND_MINIBOSS_DOWN] == 0 && g.xp_run == xp0 &&
                      !strcmp(g.msg, msg) && g.phase == PH_WIPE;
  snprintf(buf, sizeof(buf), "caduti da soli con lui a 5 di vita, un colpo da 500 mentre si aspetta: vita %.0f, messaggio \"%s\", esperienza %d -> %d, nessun suono di vittoria",
           (double)g.mo[k].hp, g.msg, xp0, g.xp_run);
  EXPECT(wipe && spared, buf);
  // The zone starts again and it comes back whole; then it takes damage as usual.
  step(WIPE_ZONE_FRAMES);
  int f = 0;
  for (; f < 400 && miniboss_find(g) < 0; ++f) step();
  const int k2 = miniboss_find(g);
  if (k2 >= 0) g.mo[k2].rise = 0;
  const float back = k2 >= 0 ? g.mo[k2].hp : 0.0f;
  if (k2 >= 0) damage_monster(g, k2, 50.0f, 0, v3(1, 0, 0), 0.0f, false);
  snprintf(buf, sizeof(buf), "la zona riparte: lui torna con %.0f di vita su %.0f, e un colpo da 50 lo porta a %.0f", (double)back, (double)full,
           k2 >= 0 ? (double)g.mo[k2].hp : 0.0);
  EXPECT(k2 >= 0 && back == full && g.mo[k2].hp < full - 40.0f && g.xp_run == xp0, buf);
}

TEST_CASE("19) resisti in una zona rimasta senza ondate: nessun \"ARRIVANO ALTRI!\" a vuoto") {
  const bool in = start_in(1, 1, 1, "0");
  g.L.zones[g.zone].nwaves = 0;          // (the maps refuse it: test 1; a level put together some other way)
  g.wave = 0;
  g.spawn_wait = 0;
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  memset(g_snd, 0, sizeof(g_snd));
  step(1200);
  snprintf(buf, sizeof(buf), "20 secondi senza mostri: %d annunci di ondata (prima: 25), il compito resta da fare", g_snd[SND_WAVE]);
  EXPECT(in && g_snd[SND_WAVE] == 0 && count_monsters(g) == 0 && task_of(g) == TASK_RESISTI && g.phase == PH_FIGHT, buf);
}

// --- 13) the same game twice, the texts, the automatic players -----------------------------------------

// Bots for `frames` frames from the fight of zone `zone` of map `map`; with_boss: the waves over,
// so the mini-boss comes at once. The hash of all the game hashes.
static uint64_t bot_run(int map, int zone, int n, const char* chars, int frames, bool with_boss, int* done_at, int* falls) {
  start_in(map, zone, n, chars);
  g.spawn_wait = 50;
  if (with_boss) waves_over();
  else {
    // the waves of the zone as when one walks in
    g.wave = 0;
    const WaveDef& wd = g.L.zones[g.zone].wave[0];
    for (int k = 0; k < wd.nkinds; ++k) g.spawn_left[wd.kind[k]] += wd.count[k];
  }
  uint64_t h = 1469598103934665603ull;
  const int deaths0 = g.deaths;
  if (done_at) *done_at = -1;
  for (int f = 0; f < frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    h = (h ^ game_state_hash(g)) * 1099511628211ull;
    if (done_at && *done_at < 0 && (with_boss ? g.phase == PH_MAP_DONE : g.task_done)) *done_at = f;
    if (getenv("TEST_TASKS_TRACCIA") && f % atoi(getenv("TEST_TASKS_TRACCIA")) == 0) {
      const int k = miniboss_find(g);
      printf("    %5d fase %d compito %d t %d carro %.1f/%d mostri %d", f, g.phase, task_of(g), g.task_t, (double)g.cart_s, g.cart_why, count_monsters(g));
      if (k >= 0) printf(" | mini-boss %.0f a %.1f %.1f stato %d mossa %d", (double)g.mo[k].hp, (double)g.mo[k].pos.x, (double)g.mo[k].pos.z, g.mo[k].state, g.mo[k].el_act);
      for (int i = 0; i < n; ++i) printf(" | G%d %.0f a %.1f %.1f", i + 1, (double)g.pl[i].hp, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z);
      printf("\n");
    }
    if (g.screen != SC_PLAY) break;
  }
  if (falls) *falls = g.deaths - deaths0;
  return h;
}

TEST_CASE("13) la stessa partita due volte: compiti e mini-boss fotogramma per fotogramma") {
  for (int map = 0; map < 3; ++map)
    for (int boss = 0; boss < 2; ++boss) {
      uint64_t h[2];
      for (int run = 0; run < 2; ++run) {
        // A new game every time: a map completed in the first run leaves experience in the save,
        // and the second run would start with heroes of a higher level (0.6).
        save_slot_new(0);
        h[run] = bot_run(map, boss ? 2 : 1, 2, "02", 1500, boss != 0, 0, 0);
      }
      snprintf(buf, sizeof(buf), "mappa %d, %s: 1500 fotogrammi con 2 giocatori automatici, impronte %016llx e %016llx", map + 1,
               boss ? "mini-boss" : "compito della zona 2", (unsigned long long)h[0], (unsigned long long)h[1]);
      EXPECT(h[0] == h[1], buf);
    }
  // The hash covers the state of the mini-boss.
  const int k = to_miniboss(1, 1, "0");
  if (k >= 0) {
    const uint64_t a = game_state_hash(g);
    g.mo[k].calls = 1;
    const uint64_t b = game_state_hash(g);
    g.mo[k].calls = 0;
    g.mb_t++;
    const uint64_t c = game_state_hash(g);
    EXPECT(a != b && a != c && b != c, "l'impronta della partita comprende il mini-boss (rinforzi chiamati, stato)");
  }
}

// (0.7) The big messages that come from the rows of the registry (the targets of "abbatti" of every
// style, its escort of "scorta" and its arrival, the fall into its pits; the arrival and the defeat of
// every mini-boss), measured as task_layout_ok measures those of TASK_MSG: each line within the 600
// pixels of the band in the middle.
static bool registry_msgs_ok(char* why, int n) {
  const char* msg[4 * NSTYLES + 2 * MO_NTYPES][2];
  int nm = 0;
  char fall[NSTYLES][160];
  for (int k = 0; k < NSTYLES; ++k) {
    msg[nm][0] = MAP_STYLES[k].targets_come[0];
    msg[nm++][1] = MAP_STYLES[k].targets_come[1];
    msg[nm][0] = MAP_STYLES[k].escort_come[0];
    msg[nm++][1] = MAP_STYLES[k].escort_come[1];
    msg[nm][0] = MAP_STYLES[k].escort_done[0];
    msg[nm++][1] = MAP_STYLES[k].escort_done[1];
    snprintf(fall[k], sizeof(fall[k]), tr(MAP_STYLES[k].pit_fall), 4);   // "G4 È CADUTO NEL ..."
    msg[nm][0] = fall[k];
    msg[nm++][1] = "";
  }
  for (int k = 0; k < MO_NTYPES; ++k) {
    if (!monster_elite_ok(k)) continue;
    msg[nm][0] = MONS[k].elite_come[0];
    msg[nm++][1] = MONS[k].elite_come[1];
    msg[nm][0] = MONS[k].elite_won;
    msg[nm++][1] = "";
  }
  for (int k = 0; k < nm; ++k) {
    float w = hud_text_w(HF_T32, tr(msg[k][0]), 3.0f);
    if (w > 600.0f) {
      snprintf(why, (size_t)n, "messaggio grande \"%s\": %.0f pixel su 600", tr(msg[k][0]), (double)w);
      return false;
    }
    if (!msg[k][1][0]) continue;
    w = hud_text_w(HF_S15, tr(msg[k][1]), 0.5f);
    if (w > 600.0f) {
      snprintf(why, (size_t)n, "riga sotto il messaggio \"%s\": %.0f pixel su 600", tr(msg[k][1]), (double)w);
      return false;
    }
  }
  if (n > 0) why[0] = 0;
  return true;
}

TEST_CASE("14) i testi dei compiti e dei mini-boss stanno al loro posto in ogni lingua") {
  for (int l = 0; l < NLANGS; ++l) {
    lang_set(l);
    char why[240], what[320];
    const bool ok = task_layout_ok(g, why, sizeof(why));
    snprintf(what, sizeof(what), "%s: %s", save_lang_id(l), ok ? "riga del compito, barra del mini-boss, messaggi grandi" : why);
    EXPECT(ok, what);
    const bool reg = registry_msgs_ok(why, sizeof(why));
    snprintf(what, sizeof(what), "%s: %s", save_lang_id(l), reg ? "messaggi grandi dal registro (bersagli degli stili, mini-boss)" : why);
    EXPECT(reg, what);
  }
  lang_set(LANG_IT);
}

TEST_CASE("15) i giocatori automatici: abbattono gli obelischi, resistono, scortano il carro, battono i mini-boss") {
  static const int LIMIT[3] = { 4500, 4200, 4500 };
  for (int map = 0; map < 3; ++map) {
    int done = -1, falls = 0;
    bot_run(map, 1, 2, "02", LIMIT[map], false, &done, &falls);
    snprintf(buf, sizeof(buf), "mappa %d, compito della zona 2 con 2 giocatori automatici: fatto dopo %d fotogrammi (cadute %d)", map + 1, done, falls);
    EXPECT(done >= 0 && falls <= 3, buf);
    bot_run(map, 2, 2, "02", 4000, true, &done, &falls);
    snprintf(buf, sizeof(buf), "mappa %d, mini-boss con 2 giocatori automatici: battuto e mappa completata dopo %d fotogrammi (cadute %d)", map + 1, done,
             falls);
    EXPECT(done >= 0 && falls <= 4, buf);
  }
}

TEST_CASE("20) (revisione 0.7) abbatti: i bersagli chiamano i mostri piccoli e medi della zona, non i grossi; un giocatore da solo abbatte le antenne") {
  int moon = -1;                                          // the Mare della Tranquillità: antennas in zone 2
  for (int i = 0; i < maps_count() && moon < 0; ++i)
    if (maps_world(i) == WORLD_LUNA) moon = i;
  // Its zone 2 has fleas, spitters and a golem in its waves: forty calls of the three antennas (the
  // monsters taken away after each, so that the cap never stops them) never bring a golem.
  const bool in = start_in(moon, 1, 1, "0");
  int by[MO_NTYPES] = {};
  for (int c = 0; c < 40; ++c) {
    quiet();
    g.task_t = 1;
    step();
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive && g.mo[k].summoned) by[g.mo[k].type]++;
  }
  bool golem_in_waves = false;
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int w = 0; w < zd.nwaves; ++w)
    for (int k = 0; k < zd.wave[w].nkinds; ++k) golem_in_waves |= zd.wave[w].kind[k] == MO_GOLEM;
  snprintf(buf, sizeof(buf), "Mare della Tranquillita', 40 chiamate delle antenne: pulci %d, sputasassi %d, golem %d (il golem e' nelle ondate: %d; i mostri "
           "con piu' di %.0f di vita li portano solo le ondate)", by[MO_PULCE], by[MO_SPUTASASSI], by[MO_GOLEM], golem_in_waves, (double)TARGET_CALL_HP);
  EXPECT(in && golem_in_waves && MONS[MO_GOLEM].hp > TARGET_CALL_HP && by[MO_GOLEM] == 0 && by[MO_PULCE] > 0 && by[MO_SPUTASASSI] > 0, buf);
  // A zone with only big ones in its waves calls those (one at each target).
  quiet();
  for (int w = 0; w < zd.nwaves; ++w)
    for (int k = 0; k < zd.wave[w].nkinds; ++k) g.L.zones[g.zone].wave[w].kind[k] = MO_GOLEM;
  g.task_t = 1;
  step();
  snprintf(buf, sizeof(buf), "una zona con soli golem nelle ondate: le antenne chiamano golem (%d)", count_summoned(MO_GOLEM));
  EXPECT(count_summoned(MO_GOLEM) == zd.ntargets && count_summoned(-1) == zd.ntargets, buf);

  // One automatic player alone gets the three antennas down, from when the zone starts, in about the
  // time one takes on the Earth's first map (there about 4,700 frames): before the review, with the
  // golems the antennas called piling up, not even in 15,000. (A new game: heroes of level 1, whatever
  // the tests before left in the save. Since 1.0 four games, one for each of the first heroes: a single one
  // says more about luck than about the zone.)
  int sum = 0, worst_falls = 0;
  bool all = true;
  for (int c = 0; c < 4; ++c) {
    save_slot_new(0);
    int done = -1, falls = 0;
    const char who[2] = { (char)('0' + c), 0 };
    bot_run(moon, 1, 1, who, 14000, false, &done, &falls);
    all = all && done >= 0;
    sum += done >= 0 ? done : 14000;
    if (falls > worst_falls) worst_falls = falls;
  }
  snprintf(buf, sizeof(buf), "Mare della Tranquillita', zona 2 con un solo giocatore automatico: antenne abbattute sempre, in media dopo %d fotogrammi (al massimo "
           "8000), cadute al massimo %d", sum / 4, worst_falls);
  EXPECT(all && sum / 4 <= 8000 && worst_falls <= 1, buf);
}

// --- pictures ------------------------------------------------------------------------------------------

static void pictures(void) {
  lang_set(g_lang);
  char name[64];
  const char* L = save_lang_id(g_lang);
  // abbatti: the announcement, an obelisk being shot, one down
  start_in(0, 1, 2, "03");
  const Vec3 a = beside_target(2, 3);
  put(0, a.x, a.z);
  put(1, a.x + 1.5f, a.z + 1.0f);
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  step(8);
  snprintf(name, sizeof(name), "01_abbatti_annuncio_%s", L);
  shot(name);
  for (int f = 0; f < 200; ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    aim_at(0, target_pos(2), true);
    step();
  }
  g.task_t = 40;
  step(30);
  snprintf(name, sizeof(name), "02_abbatti_colpi_%s", L);
  shot(name);
  task_target_damage(g, target_d(2), 100000.0f, 0, false);
  memset(g_pads, 0, sizeof(g_pads));
  step(25);
  snprintf(name, sizeof(name), "03_abbatti_macerie_%s", L);
  shot(name);
  // resisti: the countdown, its last seconds
  start_in(1, 1, 2, "12");
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  g.spawn_wait = 0;
  g.spawn_left[MO_ARCIERE] = 3;
  step(8);
  snprintf(name, sizeof(name), "04_resisti_annuncio_%s", L);
  shot(name);
  g.task_t = 47 * 60;
  step(200);
  snprintf(name, sizeof(name), "05_resisti_%s", L);
  shot(name);
  g.task_t = 4 * 60 - 10;
  step(8);
  snprintf(name, sizeof(name), "06_resisti_fine_%s", L);
  shot(name);
  // scorta: announcement, moving, nobody near, monsters in the way
  start_in(2, 1, 2, "01");
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  Vec3 c = task_cart_pos(g, g.zone);
  put(0, c.x - 1.6f, c.z + 0.8f);
  put(1, c.x + 1.2f, c.z + 1.4f);
  step(8);
  snprintf(name, sizeof(name), "07_scorta_annuncio_%s", L);
  shot(name);
  g.cart_s = 9.0f;
  c = task_cart_pos(g, g.zone);
  put(0, c.x - 1.6f, c.z + 0.8f);
  put(1, c.x + 1.2f, c.z + 1.4f);
  step(200);
  quiet();
  c = task_cart_pos(g, g.zone);
  put(0, c.x - 1.6f, c.z + 0.8f);
  put(1, c.x + 1.2f, c.z + 1.4f);
  step(20);
  snprintf(name, sizeof(name), "08_scorta_avanza_%s", L);
  shot(name);
  put(0, c.x - 5.0f, c.z + 2.0f);
  put(1, c.x - 4.6f, c.z + 3.4f);
  step(10);
  snprintf(name, sizeof(name), "09_scorta_nessuno_%s", L);
  shot(name);
  c = task_cart_pos(g, g.zone);
  put(0, c.x - 1.6f, c.z + 0.8f);
  put(1, c.x + 1.2f, c.z + 1.4f);
  const Vec3 mat = v3(c.x + 0.4f, 0, c.z - 1.5f);
  monster_spawn(g, MO_SCORPIONE, false, &mat);
  step(40);
  snprintf(name, sizeof(name), "10_scorta_mostri_%s", L);
  shot(name);
  // mini-bosses: arrival, the marked move, the reinforcements
  static const char* const WHO[3] = { "scorpione", "generale", "scarabeo" };
  for (int map = 0; map < 3; ++map) {
    start_in(map, 2, 2, "02");
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
    waves_over();
    step(20);
    snprintf(name, sizeof(name), "%d_%s_annuncio_%s", 11 + map * 4, WHO[map], L);
    shot(name);
    step(MB_WARN_FRAMES);
    const int k = miniboss_find(g);
    Vec3 o, dir, perp;
    if (k < 0 || !arena_for(k, 5.5f, 3.0f, &o, &dir, &perp)) continue;
    g.mo[k].rise = 0;
    put_rel(0, o, dir, perp, map == 1 ? 2.4f : 4.5f, 0.6f);
    put_rel(1, o, dir, perp, 2.0f, 3.0f);
    step(2);
    g.mo[k].pos = v3(o.x, 0, o.z);
    snprintf(name, sizeof(name), "%d_%s_%s", 12 + map * 4, WHO[map], L);
    shot(name);
    miniboss_force(g, k);
    for (int f = 0; f < 26; ++f) {
      step();
      if (map != 0 || g.mo[k].el_act == EM_NONE) g.mo[k].pos = v3(o.x, 0, o.z);
    }
    snprintf(name, sizeof(name), "%d_%s_mossa_%s", 13 + map * 4, WHO[map], L);
    shot(name);
    if (map == 0) {
      for (int f = 0; f < 120 && g.mo[k].el_act != EM_SLAM; ++f) step();
      step(22);
    } else {
      g.mo[k].hp = g.mo[k].hp_max * 0.3f;
      g.mo[k].el_swarm = 1;
      step(50);
    }
    snprintf(name, sizeof(name), "%d_%s_dopo_%s", 14 + map * 4, WHO[map], L);
    shot(name);
  }
  lang_set(LANG_IT);
}

int main(int argc, char** argv) {
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    else if (!strcmp(argv[i], "--lingua") && i + 1 < argc) {
      const char* id = argv[++i];
      for (int l = 0; l < NLANGS; ++l)
        if (!strcmp(save_lang_id(l), id)) g_lang = l;
    }
  }
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  open_game(g_base);
  game_set_cards_enabled(g, false);
  game_init(g);
  const int failed = g_shots ? 0 : run_tests(argc, argv);
  if (g_shots) pictures();
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

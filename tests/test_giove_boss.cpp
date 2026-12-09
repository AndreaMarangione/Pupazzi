// Tests of the boss of Jupiter, the Great Red Spot (0.11, slice G2: see docs/pianeti/giove.md and the head of
// game/sim/worlds/giove_macchia.cpp). PLACEHOLDER tests of the contract, which G2 extends with its Spot: the arena is a ring of
// islands round the void, with the Spot over the void in the middle and no gusts of its own; its eye opens and shuts in turn,
// and the hits pass only while it is open (shut: lost in the wind, grey numbers); its moves are marked before they come
// (the arms of storm, the lightning, the blocks of ice): whoever stays is hit, whoever leaves is not, and nobody is pushed
// into the void; its vortex pulls gently, never into the void; at 2/3 and 1/3 "LA MACCHIA ROSSA SI GONFIA!" and the gust
// it calls in the arena; never stuck; beaten by 4 automatic players, its message read before "MAPPA COMPLETATA!", the same
// fight twice; its big messages fit the band in the middle in every language.
// The game without a frontend (like test_boss), a save in a temporary directory.
//   make build/native/test_giove_boss && ./build/native/test_giove_boss [--lotte]
// --lotte: also whole fights with 4, 2 and 1 automatic players: how long they take.
#include "game/sim/game_int.h"
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/hud.h"
#include "engine/lang.h"
#include "engine/font_hud.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

using namespace giove;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_giove_boss_XXXXXX";
static char buf[1200];
static int g_snd[NSOUNDS];

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_GIOVE && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the Spot remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the Spot with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_GIOVE && g.L.boss == BOSS_MACCHIA;
}

static void keep_alive(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

static void put(int i, Vec3 at) {
  Player& p = g.pl[i];
  p.pos = v3(at.x, 0.0f, at.z);
  p.vx = p.vz = p.kx = p.kz = p.vy = 0.0f;
  p.tramp_t = 0;
  p.grounded = true;
  p.invuln = 0;
}

// A spot of the ring at distance r from the Spot towards yaw where a hero stands on free ground (the nearest such yaw from the
// one asked, turning both ways).
static Vec3 on_ring(float r, float yaw) {
  const Vec3 b = g.boss.pos;
  for (int k = 0; k < 72; ++k) {
    const float a = yaw + (float)((k + 1) / 2) * (D_TWO_PI / 72.0f) * ((k & 1) ? 1.0f : -1.0f);
    const Vec3 p = b + dir_yaw(a) * r;
    if (level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R + 0.3f, PL_STEP, BODY_WALK | BODY_PIT) && !level_pit_near(&g.L, p.x, p.z, PL_R + 0.6f) &&
        level_zone_at(&g.L, p.x, p.z) == g.zone)
      return p;
  }
  return b + dir_yaw(yaw) * r;
}

// The other heroes far away from p, on the ring at the opposite side.
static void park_others(int keep, Vec3 p) {
  const float yaw = yaw_of(g.boss.pos.x - p.x, g.boss.pos.z - p.z);
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && i != keep) put(i, on_ring(9.0f, yaw + 0.3f * (float)i));
}

static bool over_hole(int i) { return level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z) || !g.pl[i].alive; }

// The falls into the void, from the log (plat_set_sink).
static int g_falls;
static void fall_sink(const char* line) {
  if (strstr(line, "caduto nel vuoto")) g_falls++;
}

TEST_CASE("1) l'arena: un anello di isole attorno al vuoto, la macchia sopra il vuoto in mezzo, niente raffiche sue; l'occhio chiuso perde i colpi") {
  EXPECT(arena(1, "0"), "l'arena della Grande Macchia Rossa con un eroe");
  int bx, bz;
  const bool cell = level_cell(&g.L, g.boss.pos.x, g.boss.pos.z, &bx, &bz) && g.L.cell[bz][bx] == C_PIT;
  int ring = 0;
  for (int k = 0; k < 8; ++k) {
    bool ground = false;
    for (float r = BOSSES[BOSS_MACCHIA].ring; r <= LV_RING_NEAR && !ground; r += 0.25f) {
      const Vec3 p = g.boss.pos + dir_yaw((float)k * D_PI * 0.25f) * r;
      int cx, cz;
      ground = level_cell(&g.L, p.x, p.z, &cx, &cz) && !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
    }
    ring += ground;
  }
  snprintf(buf, sizeof(buf), "la macchia a %.1f %.1f sopra il vuoto %s; l'anello di terra entro %.0f m in %d direzioni su 8; raffiche ogni %d s (prossima %d)",
           (double)g.boss.pos.x, (double)g.boss.pos.z, cell ? "si'" : "NO", (double)LV_RING_NEAR, ring, g.L.gust_every, g.gust_next);
  EXPECT(cell && ring == 8 && g.L.gust_every == 0 && g.gust_next == 0 && g.gust == GUST_NONE, buf);
  // The eye shut at the start: a hit is lost, its grey number; open, the same hit counts.
  const float hp0 = g.boss.hp;
  memset(g.ft, 0, sizeof(g.ft));
  damage_boss(g, 100.0f, 0, true);
  int grey = 0;
  for (int i = 0; i < MAX_FLOATS; ++i) grey += g.ft[i].alive && g.ft[i].rgb == 0x9A9A9A;
  const float shut_took = hp0 - g.boss.hp;
  g.boss.shut = 0;
  damage_boss(g, 100.0f, 0, true);
  const float open_took = hp0 - g.boss.hp;
  snprintf(buf, sizeof(buf), "l'occhio chiuso all'inizio (%d): un colpo di 100 toglie %.0f (numeri grigi %d); aperto ne toglie %.0f", g.boss.shut, (double)shut_took,
           grey, (double)open_took);
  EXPECT(shut_took == 0.0f && grey == 1 && open_took == 100.0f, buf);
}

TEST_CASE("2) l'occhio si apre e si chiude a turno (si sente quando si apre); nell'ultima fase piu' di rado ma piu' a lungo") {
  EXPECT(arena(1, "0"), "l'arena con un eroe");
  int opens = 0, open = 0, shut = 0, longest_open = 0, run = 0;
  bool was = g.boss.shut != 0;
  for (int t = 0; t < 4000; ++t) {
    step();
    keep_alive();
    quiet();
    if (g.boss.shut) {
      shut++;
      run = 0;
    } else {
      open++;
      run++;
      longest_open = run > longest_open ? run : longest_open;
    }
    if (was && !g.boss.shut) opens++;
    was = g.boss.shut != 0;
  }
  snprintf(buf, sizeof(buf), "in 4000 fotogrammi: aperto %d volte, %d fotogrammi aperto (al piu' %d di fila, %d) e %d chiuso; suoni dell'occhio %d", opens,
           open, longest_open, EYE_OPEN_T, shut, g_snd[SND_SPOT_EYE]);
  EXPECT(opens >= 4 && longest_open == EYE_OPEN_T && shut > open && g_snd[SND_SPOT_EYE] >= opens, buf);
  // The last phase.
  arena(1, "0");
  g.boss.stage = 2;
  g.boss.hp = g.boss.hp_max * 0.2f;
  run = longest_open = 0;
  for (int t = 0; t < 4000; ++t) {
    step();
    keep_alive();
    quiet();
    run = g.boss.shut ? 0 : run + 1;
    longest_open = run > longest_open ? run : longest_open;
  }
  snprintf(buf, sizeof(buf), "nell'ultima fase aperto al piu' %d fotogrammi di fila (%d)", longest_open, EYE_OPEN_LAST);
  EXPECT(longest_open == EYE_OPEN_LAST, buf);
}

// Move `act` of the Spot with hero 0 at distance r from it: the hits it takes (how 0 standing still, 1 stepping aside while
// the marks fill); first: no hit before its mark was there for `wind` frames; marks: how many marks of that kind; never over a
// hole.
struct Moved { float hit; bool first, over; int marks; };
static Moved move_scene(int act, int kind, int wind, float r, int how) {
  Moved m = { 0.0f, true, false, 0 };
  arena(2, "01");
  keep_alive();
  g.boss.shut = 0;
  g.boss.check_t = 100000;
  const Vec3 at = on_ring(r, 0.4f);
  put(0, at);
  park_others(0, at);
  g.boss.target = 0;
  if (!spot_force_act(g, act)) return m;
  for (int i = 0; i < MAX_MARKERS; ++i) m.marks += g.mk[i].alive && g.mk[i].kind == kind;
  // Out of it: across the line from the Spot to the hero (out of a circle under them); from the arms, that turn, outwards beyond
  // their reach.
  const float yaw = yaw_of(at.x - g.boss.pos.x, at.z - g.boss.pos.z);
  const Vec3 side = act == MA_ARMS ? dir_yaw(yaw) : dir_yaw(yaw + D_HALF_PI);
  int seen = -1;
  for (int t = 0; t < 240; ++t) {
    const bool marked = [&]() { for (int i = 0; i < MAX_MARKERS; ++i) if (g.mk[i].alive && g.mk[i].kind == kind) return true; return false; }();
    if (marked && seen < 0) seen = t;
    if (how == 1 && t < wind - 10) {
      g_pads[0].lx = side.x;
      g_pads[0].ly = side.z;
    } else {
      g_pads[0].lx = g_pads[0].ly = 0.0f;
    }
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp - 0.01f) {
      m.hit += hp - g.pl[0].hp;
      if (seen < 0 || t - seen < wind - 1) m.first = false;
    }
    m.over |= over_hole(0);
    keep_alive();
    if (act == MA_ARMS && g.boss.act != MA_ARMS) break;
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  return m;
}

TEST_CASE("3) le braccia di tempesta, i fulmini e i detriti: segnati prima; chi resta e' colpito, chi esce (dalle braccia, che girano, verso fuori) "
          "no, nessuno nel vuoto") {
  struct Case { const char* what; int act, kind, wind; float r; };
  static const Case CASES[3] = {
    { "le braccia", MA_ARMS, MK_SWEEP, ARM_WIND, 6.5f },
    { "i fulmini", MA_BOLTS, MK_LOB, BOLT_WIND, 7.5f },
    { "i detriti", MA_DEBRIS, MK_LOB, (int)(DEBRIS_T * 60.0f), 7.5f },
  };
  for (const Case& c : CASES) {
    const Moved stay = move_scene(c.act, c.kind, c.wind, c.r, 0);
    snprintf(buf, sizeof(buf), "%s: %d segni, chi resta prende %.0f, segnato prima %s, nel vuoto %s", c.what, stay.marks, (double)stay.hit,
             stay.first ? "si'" : "NO", stay.over ? "SI'" : "no");
    EXPECT(stay.marks > 0 && stay.hit > 0.0f && stay.first && !stay.over, buf);
    const Moved left = move_scene(c.act, c.kind, c.wind, c.r, 1);
    snprintf(buf, sizeof(buf), "%s: chi esce prende %.0f, nel vuoto %s", c.what, (double)left.hit, left.over ? "SI'" : "no");
    EXPECT(left.hit == 0.0f && !left.over, buf);
  }
}

TEST_CASE("4) il vortice tira piano verso la macchia, mai nel vuoto; controvento si esce") {
  EXPECT(arena(1, "0"), "l'arena con un eroe");
  const Vec3 at = on_ring(5.6f, 2.0f);
  put(0, at);
  bool over = false;
  float least = 1e9f;
  for (int t = 0; t < 900; ++t) {
    step();
    keep_alive();
    quiet();
    g.boss.act = MA_SPIN;
    g.boss.act_t = 0;
    over |= over_hole(0);
    least = fminf(least, dist2d(g.pl[0].pos, g.boss.pos));
  }
  const float pulled = dist2d(at, g.boss.pos) - dist2d(g.pl[0].pos, g.boss.pos);
  // Walking out, away from it: the hero gets away.
  const Vec3 out = normalize(v3(g.pl[0].pos.x - g.boss.pos.x, 0.0f, g.pl[0].pos.z - g.boss.pos.z));
  const float d0 = dist2d(g.pl[0].pos, g.boss.pos);
  g_pads[0].lx = out.x;
  g_pads[0].ly = out.z;
  for (int t = 0; t < 40; ++t) {
    step();
    keep_alive();
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  const float d1 = dist2d(g.pl[0].pos, g.boss.pos);
  snprintf(buf, sizeof(buf), "fermo a %.1f m per 15 s: tirato di %.2f m, al piu' vicino a %.1f m, mai nel vuoto %s; camminando via in 2/3 di secondo da %.1f a %.1f m",
           (double)dist2d(at, g.boss.pos), (double)pulled, (double)least, over ? "NO" : "si'", (double)d0, (double)d1);
  EXPECT(pulled > 0.1f && !over && d1 > d0 + 1.0f, buf);
}

TEST_CASE("5) a 2/3 e a 1/3: LA MACCHIA ROSSA SI GONFIA! e la raffica che chiama nell'arena, poi piu' veloce") {
  EXPECT(arena(1, "0"), "l'arena con un eroe");
  keep_alive();
  g.boss.hp = g.boss.hp_max * 0.6f;
  g.boss.act = MA_SPIN;
  g.boss.wind = 1;
  bool swell = false, msg = false, warn = false, blow = false;
  for (int t = 0; t < 900 && !blow; ++t) {
    step();
    keep_alive();
    quiet();
    swell |= g.boss.act == MA_SWELL;
    msg |= strstr(g.msg, tr("LA MACCHIA ROSSA SI GONFIA!")) != 0;
    warn |= g.gust == GUST_WARN && !strcmp(g.msg, tr("ARRIVA UNA RAFFICA!"));
    blow |= g.gust == GUST_BLOW;
  }
  snprintf(buf, sizeof(buf), "sotto i 2/3: si gonfia %s, il messaggio %s, la raffica annunciata %s e poi soffia %s (nell'arena che non ne ha), fase %d",
           swell ? "si'" : "NO", msg ? "si'" : "NO", warn ? "si'" : "NO", blow ? "si'" : "NO", g.boss.stage);
  EXPECT(swell && msg && warn && blow && g.boss.stage == 1, buf);
  g.boss.hp = g.boss.hp_max * 0.3f;
  bool second = false;
  for (int t = 0; t < 900 && !second; ++t) {
    step();
    keep_alive();
    quiet();
    second = g.boss.stage == 2 && g.boss.act == MA_SWELL;
  }
  EXPECT(second, "sotto 1/3 si gonfia di nuovo: l'ultima fase");
}

TEST_CASE("6) mai bloccato: 20000 fotogrammi con due eroi automatici, sempre sopra il vuoto in mezzo, una mossa dopo l'altra") {
  EXPECT(arena(2, "01"), "l'arena con due eroi");
  bot_reset(g);
  const Vec3 home = g.boss.pos;
  int moves[MA_COUNT] = { 0 }, same = 0, longest = 0, prev = -1;
  g_falls = 0;
  plat_set_sink(fall_sink);
  for (int t = 0; t < 20000 && g.boss.alive; ++t) {
    game_bot_pads(g, g_pads, 2);
    step();
    keep_alive();
    if (g.boss.hp < g.boss.hp_max * 0.4f) g.boss.hp = g.boss.hp_max * 0.4f;   // it lives on, through the phases
    if (g.boss.act != prev && g.boss.act >= 0 && g.boss.act < MA_COUNT) moves[g.boss.act]++;
    same = g.boss.act == prev ? same + 1 : 0;
    longest = same > longest ? same : longest;
    prev = g.boss.act;
  }
  memset(g_pads, 0, sizeof(g_pads));
  plat_set_sink(0);
  snprintf(buf, sizeof(buf), "braccia %d, fulmini %d, detriti %d, gonfiate %d; la stessa mossa al piu' %d fotogrammi di fila; spostata di %.2f m; cadute nel "
           "vuoto %d", moves[MA_ARMS], moves[MA_BOLTS], moves[MA_DEBRIS], moves[MA_SWELL], longest, (double)dist2d(home, g.boss.pos), g_falls);
  EXPECT(moves[MA_ARMS] >= 5 && moves[MA_BOLTS] >= 5 && moves[MA_DEBRIS] >= 5 && longest < 900 && dist2d(home, g.boss.pos) < 0.01f, buf);
}

// A whole fight with n automatic players (characters chars): frames until the Spot is beaten (-1: not within limit), and the
// hash of the game at the end.
static int fight(int n, const char* chars, int limit, uint64_t* hash) {
  arena(n, chars);
  g.spawn_wait = 0;                                        // (no waves in the arena: the map is won when the Spot falls)
  bot_reset(g);
  int t = 0;
  for (; t < limit && g.boss.alive; ++t) {
    game_bot_pads(g, g_pads, n);
    step();
    if (g.screen != SC_PLAY) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  if (hash) *hash = game_state_hash(g);
  return g.boss.alive ? -1 : t;
}

TEST_CASE("7) battuta da quattro giocatori automatici; il suo messaggio si legge prima di MAPPA COMPLETATA!; la stessa lotta due volte") {
  uint64_t h1 = 0, h2 = 0;
  // A new game every time: the map won in the first fight leaves experience (and Nembo) in the save.
  save_slot_new(0);
  const int t1 = fight(4, "0123", 54000, &h1);
  snprintf(buf, sizeof(buf), "quattro eroi automatici la battono in %.1f minuti", (double)t1 / 3600.0);
  EXPECT(t1 > 0, buf);
  // Its message, and what it brings, stay on the screen until "MAPPA COMPLETATA!" (BossDef::done_wait).
  int shown = 0, done_at = -1;
  bool nembo = false;
  for (int k = 0; k < 400 && done_at < 0; ++k) {
    if (strstr(g.msg, tr("MACCHIA ROSSA SCONFITTA!"))) {
      shown++;
      nembo |= !strcmp(g.msg2, tr("Nembo si unisce a voi!"));
    }
    if (g.phase == PH_MAP_DONE) done_at = k;
    step();
  }
  snprintf(buf, sizeof(buf), "\"MACCHIA ROSSA SCONFITTA!\" sullo schermo %d fotogrammi prima di MAPPA COMPLETATA! (dopo %d; attesa %d), con \"Nembo si "
           "unisce a voi!\" %s", shown, done_at, BOSSES[BOSS_MACCHIA].done_wait, nembo ? "si'" : "NO");
  EXPECT(shown >= BOSSES[BOSS_MACCHIA].done_wait - 10 && done_at >= BOSSES[BOSS_MACCHIA].done_wait - 10 && nembo, buf);
  save_slot_new(0);
  const int t2 = fight(4, "0123", 54000, &h2);
  snprintf(buf, sizeof(buf), "la stessa lotta due volte: %d e %d fotogrammi, impronta %s", t1, t2, h1 == h2 ? "uguale" : "DIVERSA");
  EXPECT(t1 == t2 && h1 == h2, buf);
}

TEST_CASE("8) i messaggi grandi della macchia stanno nei 600 pixel della fascia in mezzo, in ogni lingua") {
  static const char* const BIG[2] = { "MACCHIA ROSSA SCONFITTA!", "LA MACCHIA ROSSA SI GONFIA!" };
  static const char* const SMALL[3] = { "l'uragano si calma", "Nembo si unisce a voi!", "arriva una raffica: al riparo!" };
  char bad[200] = "";
  for (int l = 0; l < NLANGS && !bad[0]; ++l) {
    lang_set(l);
    for (const char* s : BIG)
      if (hud_text_w(HF_T32, tr(s), 3.0f) > 600.0f) snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_T32, tr(s), 3.0f));
    for (const char* s : SMALL)
      if (!bad[0] && hud_text_w(HF_S15, tr(s), 0.5f) > 600.0f)
        snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_S15, tr(s), 0.5f));
  }
  lang_set(LANG_IT);
  snprintf(buf, sizeof(buf), "messaggi grandi e righe sotto entro 600 pixel%s%s", bad[0] ? ": troppo largo " : "", bad);
  EXPECT(!bad[0], buf);
}

int main(int argc, char** argv) {
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  bool fights = false;
  for (int i = 1; i < argc; ++i)
    if (!strcmp(argv[i], "--lotte")) fights = true;
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  save_open(save_dir("prove"));
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  game_init(g);
  if (boss_map() < 0) {
    printf("manca l'arena della Grande Macchia Rossa\n");
    return 1;
  }
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i)
    if (strcmp(argv[i], "--lotte")) dargv[dargc++] = argv[i];
  const int failed = run_tests(dargc, dargv);
  if (fights) {
    static const char* const WHO[3] = { "0123", "01", "0" };
    for (int k = 0; k < 3; ++k) {
      const int n = (int)strlen(WHO[k]);
      const int t = fight(n, WHO[k], 72000, 0);
      printf("  %d eroi: %s\n", n, t > 0 ? "" : "non la battono in 20 minuti");
      if (t > 0) printf("    battuta in %.1f minuti\n", (double)t / 3600.0);
    }
  }
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

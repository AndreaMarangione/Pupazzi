// Tests of the boss of Mercury, the winged messenger (0.10, slice M2: see docs/pianeti/mercurio.md and the head of
// game/sim/worlds/mercurio_messaggero.cpp). PLACEHOLDER tests of the contract, which M2 extends with its messenger: the
// arena Caloris has its four spires and no sun of its own; the messenger starts high in the air, where nothing hits it;
// it lands at the foot of a spire (on free ground, in the arena) and there it can be hit; the fan of five feathers, each
// along its spoke marked first: whoever stays on a spoke is hit, whoever leaves it is not; the dive across the arena
// along a lane marked a second: whoever stays in it is struck aside, whoever leaves it is not, and it ends at the foot
// of another spire; at 2/3 and 1/3 (without the cards) "IL MESSAGGERO ACCELERA!" and the flare of the sun; never stuck
// (20000 frames: always over the arena, landed never inside an obstacle); beaten by 4 automatic players; the same fight
// twice. The game without a frontend (like test_boss), a save in a temporary directory.
//   make build/native/test_mercurio_boss && ./build/native/test_mercurio_boss [--lotte]
// --lotte: also whole fights with 4, 2 and 1 automatic players: how long they take.
#include "game/sim/game_int.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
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

using namespace mercurio;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_mercurio_boss_XXXXXX";
static char buf[1200];

// The messenger's numbers that the tests check (game/sim/worlds/mercurio_messaggero.cpp).
const float MESSENGER_R = 1.3f, FEATHER_HIT = 14.0f, DIVE_HIT = 26.0f;

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the messenger remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the messenger with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_MERCURIO && g.L.boss == BOSS_MESSAGGERO;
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

// The other heroes far away, at the opposite side of the arena from p, out of the way of the moves.
static void park_others(int keep, Vec3 p) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && i != keep) put(i, c + (c - p) * 0.5f + v3((float)i * 0.8f, 0.0f, 0.0f));
}

static bool inside_obstacle(Vec3 p, float r) { return !level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT); }

// Over the arena: its ground, or a spire, a rock, a wall with the ground of the arena on both sides of it, along x or z.
static bool over_arena(Vec3 p) {
  if (level_zone_at(&g.L, p.x, p.z) == g.zone) return true;
  int sides = 0;
  for (int k = 0; k < 4; ++k) {
    const float dx = k == 0 ? 1.0f : (k == 1 ? -1.0f : 0.0f), dz = k == 2 ? 1.0f : (k == 3 ? -1.0f : 0.0f);
    bool found = false;
    for (float s = 0.5f; s <= 3.5f && !found; s += 0.5f) found = level_zone_at(&g.L, p.x + dx * s, p.z + dz * s) == g.zone;
    sides += found;
  }
  return sides == 4;
}

// Landed at the foot of a spire, with its target: in MS_PERCH (forced).
static bool perch(void) {
  if (!messenger_force_act(g, MS_PERCH)) return false;
  return g.boss.act == MS_PERCH && g.boss.fly_h < BOSS_ALOFT;
}

TEST_CASE("1) l'arena: quattro guglie, niente sole suo; il messaggero parte in alto, dove niente lo colpisce") {
  EXPECT(arena(1, "0"), "l'arena di Caloris con un eroe");
  snprintf(buf, sizeof(buf), "guglie %d (almeno %d), sole ogni %d s per %d (nell'arena no)", g.L.nspires, BOSSES[BOSS_MESSAGGERO].spires,
           g.L.sun_every, g.L.sun_len);
  EXPECT(g.L.nspires >= 4 && g.L.sun_every == 0 && g.sun == SUN_NONE, buf);
  int in_arena = 0;
  for (int k = 0; k < g.L.nspires; ++k) {
    const Vec3 s = g.L.spire[k];
    const float r = g.L.spire_r[k] + 0.6f;
    in_arena += level_zone_at(&g.L, s.x + r, s.z) == g.zone && level_zone_at(&g.L, s.x - r, s.z) == g.zone &&
                level_zone_at(&g.L, s.x, s.z + r) == g.zone && level_zone_at(&g.L, s.x, s.z - r) == g.zone;
  }
  EXPECT(in_arena == g.L.nspires, "ogni guglia nell'arena, con il terreno dell'arena tutto attorno");
  snprintf(buf, sizeof(buf), "all'inizio in volo a %.1f m: un colpo di 100 ne fa %.0f", (double)g.boss.fly_h,
           (double)messenger_hurt(g, 100.0f));
  EXPECT(g.boss.fly_h >= BOSS_ALOFT && messenger_hurt(g, 100.0f) == 0.0f, buf);
}

TEST_CASE("2) si posa ai piedi di una guglia, sul terreno libero, e li' si puo' colpire") {
  EXPECT(arena(1, "0"), "l'arena con un eroe");
  keep_alive();
  int landed = 0, bad = 0;
  float worst = 0.0f;
  for (int t = 0; t < 6000; ++t) {
    step();
    keep_alive();
    if (g.boss.act != MS_PERCH || g.boss.act_t != 1) continue;
    landed++;
    const Vec3 s = g.L.spire[g.boss.den < 0 ? 0 : g.boss.den];
    const float d = dist2d(g.boss.pos, s) - g.L.spire_r[g.boss.den < 0 ? 0 : g.boss.den];
    worst = fmaxf(worst, d);
    bad += inside_obstacle(g.boss.pos, MESSENGER_R * 0.9f) || level_zone_at(&g.L, g.boss.pos.x, g.boss.pos.z) != g.zone || d > MESSENGER_R + 1.0f;
  }
  snprintf(buf, sizeof(buf), "%d atterraggi in 100 s, %d fuori posto (ai piedi della guglia: al piu' %.1f m dal bordo)", landed, bad, (double)worst);
  EXPECT(landed >= 5 && bad == 0, buf);
  EXPECT(perch(), "a terra ai piedi di una guglia");
  snprintf(buf, sizeof(buf), "a terra un colpo di 100 ne fa %.0f", (double)messenger_hurt(g, 100.0f));
  EXPECT(messenger_hurt(g, 100.0f) == 100.0f, buf);
}

// The fan of feathers at hero 0 standing at `at`: the hits it takes (how) is 0 standing still, 1 stepping off the spokes
// sideways while they fill.
static float feathers_scene(int how, int* spokes, int* early) {
  arena(1, "0");
  keep_alive();
  perch();
  const Vec3 b = g.boss.pos;
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  const Vec3 d = (c - b) * (1.0f / fmaxf(0.1f, dist2d(c, b)));
  const Vec3 at = b + d * 3.0f;
  put(0, at);
  g.boss.target = 0;
  g.boss.target_t = 0;
  quiet();
  messenger_force_act(g, MS_FEATHERS);
  *spokes = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) *spokes += g.mk[i].alive && g.mk[i].kind == MK_LANE;
  *early = 0;
  float hit = 0.0f;
  for (int t = 0; t < 120; ++t) {
    if (how == 1 && t < FEATHER_WIND - 4) {
      g_pads[0].lx = -d.z;
      g_pads[0].ly = d.x;
    } else {
      g_pads[0].lx = g_pads[0].ly = 0.0f;
    }
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp) {
      hit += hp - g.pl[0].hp;
      if (t < FEATHER_WIND - 1) (*early)++;
    }
    keep_alive();
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  return hit;
}

TEST_CASE("3) il ventaglio di cinque piume, ognuna sul suo raggio segnato prima: chi resta e' colpito, chi esce no") {
  int spokes = 0, early = 0;
  const float stay = feathers_scene(0, &spokes, &early);
  snprintf(buf, sizeof(buf), "%d raggi segnati, chi resta prende %.0f (una piuma: %.0f), %d colpi prima del segno pieno", spokes, (double)stay,
           (double)(FEATHER_HIT * diff_dmg(g)), early);
  EXPECT(spokes == 5 && stay > 0.0f && early == 0, buf);
  const float left = feathers_scene(1, &spokes, &early);
  snprintf(buf, sizeof(buf), "chi esce di lato dai raggi prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
}

// The dive towards the spire in front with hero 0 in the middle of its lane: the hits it takes; how 1: it steps out.
static float dive_scene(int how, bool* lane, bool* ends_at_spire, float* pushed) {
  arena(1, "0");
  keep_alive();
  perch();
  g.boss.target = 0;
  quiet();
  park_others(0, g.boss.pos);
  if (!messenger_force_act(g, MS_DIVE)) {
    *lane = false;
    return -1.0f;
  }
  const Marker* m = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_LANE) m = &g.mk[i];
  *lane = m && m->fire_at == g.boss.wind && fabsf(m->r - DIVE_HALF) < 1e-4f;
  const Vec3 dir = dir_yaw(g.boss.act_yaw);
  const Vec3 at = g.boss.check + dir * (g.boss.lane * 0.5f);
  put(0, at);
  const int to = g.boss.queued;
  float hit = 0.0f, side = 0.0f;
  for (int t = 0; t < 200 && (g.boss.act == MS_DIVE || t < 2); ++t) {
    if (how == 1 && t < DIVE_WIND - 15) {
      g_pads[0].lx = dir.z;
      g_pads[0].ly = -dir.x;
    } else {
      g_pads[0].lx = g_pads[0].ly = 0.0f;
    }
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp) hit += hp - g.pl[0].hp;
    keep_alive();
  }
  for (int t = 0; t < 30; ++t) step();
  const Vec3 q = g.pl[0].pos - g.boss.check;
  side = fabsf(q.x * dir.z - q.z * dir.x);
  *pushed = side;
  *ends_at_spire = g.boss.den == to && g.boss.fly_h < BOSS_ALOFT;
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  return hit;
}

TEST_CASE("4) la picchiata: la corsia segnata un secondo; chi resta e' colpito e spinto di lato, chi esce no; finisce a un'altra guglia") {
  bool lane = false, ends = false;
  float side = 0.0f;
  const float stay = dive_scene(0, &lane, &ends, &side);
  snprintf(buf, sizeof(buf), "corsia segnata %s, chi resta prende %.0f (%.0f) e finisce a %.1f m dalla linea, a terra all'altra guglia %s",
           lane ? "si'" : "NO", (double)stay, (double)(DIVE_HIT * diff_dmg(g)), (double)side, ends ? "si'" : "NO");
  EXPECT(lane && stay > 0.0f && side > DIVE_HALF && ends, buf);
  const float left = dive_scene(1, &lane, &ends, &side);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
}

TEST_CASE("5) a 2/3 e a 1/3: IL MESSAGGERO ACCELERA! e la vampata del sole, poi piu' veloce") {
  EXPECT(arena(1, "0"), "l'arena con un eroe");
  keep_alive();
  perch();
  g.boss.hp = g.boss.hp_max * 0.6f;
  bool accel = false, msg = false, sun = false;
  for (int t = 0; t < 600 && !(accel && sun); ++t) {
    step();
    keep_alive();
    accel |= g.boss.act == MS_ACCEL;
    msg |= strstr(g.msg, tr("IL MESSAGGERO ACCELERA!")) != 0;
    sun |= g.sun != SUN_NONE;
  }
  snprintf(buf, sizeof(buf), "sotto i 2/3: accelera %s, il messaggio %s, il sole %s, fase %d", accel ? "si'" : "NO", msg ? "si'" : "NO",
           sun ? "si'" : "NO", g.boss.stage);
  EXPECT(accel && msg && sun && g.boss.stage == 1, buf);
  int flare = 0;
  for (int t = 0; t < 1200; ++t) {
    step();
    keep_alive();
    flare += g.sun == SUN_FLARE;
  }
  snprintf(buf, sizeof(buf), "la vampata nell'arena per %d fotogrammi (almeno %d)", flare, SUN_FLARE_T - 60);
  EXPECT(flare >= SUN_FLARE_T - 60, buf);
}

TEST_CASE("6) mai bloccato: 20000 fotogrammi con due eroi automatici, sempre sopra l'arena, a terra mai dentro un ostacolo") {
  EXPECT(arena(2, "01"), "l'arena con due eroi");
  bot_reset(g);
  int out = 0, stuck = 0, lands = 0;
  Vec3 last = g.boss.pos;
  int still = 0;
  for (int t = 0; t < 20000 && g.boss.alive; ++t) {
    game_bot_pads(g, g_pads, 2);
    step();
    keep_alive();
    if (g.boss.hp < g.boss.hp_max * 0.4f) g.boss.hp = g.boss.hp_max * 0.4f;   // it lives on, through the phases
    out += !over_arena(g.boss.pos) || (g.boss.fly_h < 0.05f && inside_obstacle(g.boss.pos, MESSENGER_R * 0.9f));
    lands += g.boss.act == MS_PERCH && g.boss.act_t == 1;
    still = dist2d(g.boss.pos, last) < 0.01f ? still + 1 : 0;
    if (still > 900) stuck++;
    last = g.boss.pos;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "fuori posto %d fotogrammi, fermo piu' di 15 s %d volte, atterraggi %d", out, stuck, lands);
  EXPECT(out == 0 && stuck == 0 && lands >= 10, buf);
}

// A whole fight with n automatic players (characters chars): frames until the messenger is beaten (-1: not within
// limit), and the hash of the game at the end.
static int fight(int n, const char* chars, int limit, uint64_t* hash) {
  arena(n, chars);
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

TEST_CASE("7) battuto da quattro giocatori automatici; la stessa lotta due volte") {
  uint64_t h1 = 0, h2 = 0;
  const int t1 = fight(4, "0123", 36000, &h1);
  snprintf(buf, sizeof(buf), "quattro eroi automatici lo battono in %.1f minuti", (double)t1 / 3600.0);
  EXPECT(t1 > 0, buf);
  bool defeated = strstr(g.msg, tr("MESSAGGERO ALATO SCONFITTO!")) != 0;
  for (int k = 0; k < 200 && !defeated; ++k) {
    step();
    defeated = strstr(g.msg, tr("MESSAGGERO ALATO SCONFITTO!")) != 0;
  }
  EXPECT(defeated, "MESSAGGERO ALATO SCONFITTO!");
  const int t2 = fight(4, "0123", 36000, &h2);
  snprintf(buf, sizeof(buf), "la stessa lotta due volte: %d e %d fotogrammi, impronta %s", t1, t2, h1 == h2 ? "uguale" : "DIVERSA");
  EXPECT(t1 == t2 && h1 == h2, buf);
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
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
    printf("manca l'arena del messaggero\n");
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
      const int t = fight(n, WHO[k], 60000, 0);
      printf("  %d eroi: %s\n", n, t > 0 ? "" : "non lo battono in 16 minuti");
      if (t > 0) printf("    battuto in %.1f minuti\n", (double)t / 3600.0);
    }
  }
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

// Tests of the monsters and mini-bosses of Mercury (0.10, slice M1: see docs/pianeti/mercurio.md). PLACEHOLDER tests of
// the contract, which M1 extends with its monsters: every monster of Mercury comes out and acts on the maps of Mercury,
// also in the flare of the sun, without leaving the grid, ending inside an obstacle or getting stuck; then a scene for
// every move (on a stretch of bare ground made in the zone), its mark on the ground before its blow:
//  - lizard: the lane of its tongue marked first; whoever stays in it is hit and pulled towards it (never into a crack),
//    whoever leaves it is not;
//  - crystal: the lane of its beam marked first; whoever stays is hit, whoever leaves before the mark is full is not; a
//    wall stops the beam;
//  - sparks: they bounce off the walls and the edges of the zone, always inside it, never stuck in a corner;
//  - iron golem: the lane of its fist marked first; the fist flies out and back along it: whoever stays in the middle is
//    hit twice, whoever leaves is not;
//  - mini-bosses (sun monitor, prism, glowing golem): each arrives and makes its own moves; reinforcements at their
//    thresholds; the glowing golem's pools of molten iron burn.
// The game without a frontend (like test_rules) and a save in a temporary directory.
//   make build/native/test_mercurio_mostri && ./build/native/test_mercurio_mostri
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
static View& v = *view_create();   // its view (the events)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_mercurio_mostri_XXXXXX";
static char buf[900];
static int g_snd[NSOUNDS];         // sounds announced by the game

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int mercurio_map(int k) {    // the k-th map of Mercury (3: the arena of the messenger)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MERCURIO && k-- == 0) return i;
  return -1;
}

static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// Map `map` of Mercury with n players, in the fight of the first zone, nobody around, no sun now nor to come.
static bool start_mercurio(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, mercurio_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  sun_reset(g);
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_MERCURIO;
}

static void put(int i, Vec3 p) {
  Player& pl = g.pl[i];
  pl.pos = v3(p.x, 0.0f, p.z);
  pl.vx = pl.vz = pl.kx = pl.kz = pl.vy = 0.0f;
  pl.grounded = true;
  pl.tramp_t = 0;
  pl.invuln = 0;
}

static void top_up(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

// A stretch of bare ground in the middle of the current zone (hw columns and hh rows each side): its middle.
static Vec3 bare(int hw, int hh) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const int mx = (zd.x0 + zd.x1) / 2, mz = (zd.z0 + zd.z1) / 2;
  for (int cz = mz - hh; cz <= mz + hh; ++cz)
    for (int cx = mx - hw; cx <= mx + hw; ++cx) {
      if (cx <= zd.x0 || cx >= zd.x1 || cz <= zd.z0 || cz >= zd.z1) continue;
      g.L.cell[cz][cx] = C_FLOOR;
      g.L.zone[cz][cx] = (int8_t)g.zone;
      g.L.dyn_at[cz][cx] = -1;
    }
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (abs(mi.cx - mx) <= hw && abs(mi.cz - mz) <= hh) g.item_on[it] = false;
  }
  mon::grid_build(g, 0.5f, FIT_MID);
  return cell_center(&g.L, mx, mz);
}

// Cells from (x0, z0) to (x1, z1) made of that type (a wall C_WALL, a crack C_PIT).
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

static int elite_at(int type, Vec3 p) {
  const int k = miniboss_spawn(g, type);
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.last_seen = m.way = m.pos;
  m.rise = 0;
  m.cd = 0;
  m.el_cd = 0;
  m.state = 0;
  m.state_t = 0;
  mon::elite_part(g, m);
  return k;
}

static int count_summoned(int type) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].summoned && g.mo[k].type == type;
  return n;
}

static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

TEST_CASE("1) ogni mostro di Mercurio esce e agisce nelle tre mappe, anche nella vampata, senza uscire ne' bloccarsi") {
  static const int TYPES[4] = { MO_LUCERTOLA, MO_CRISTALLO, MO_SCINTILLA, MO_GOLEM_FERRO };
  for (int map = 0; map < 3; ++map) {
    EXPECT(start_mercurio(map, 2, "01"), "la mappa di Mercurio, prima zona");
    const ZoneDef& zd = g.L.zones[g.zone];
    int made = 0;
    for (int k = 0; k < 4; ++k)
      for (int n = 0; n < 2; ++n) {
        Vec3 p = g.L.zones[g.zone].start[0];
        for (int s = 0; s < zd.nspawn; ++s)
          if ((s + k + n) % zd.nspawn == 0) p = cell_center(&g.L, zd.spawn[s][0], zd.spawn[s][1]);
        made += spawn_at(TYPES[k], p) >= 0;
      }
    memset(g_snd, 0, sizeof(g_snd));
    int bad = 0, gone = 0;
    float walked = 0.0f;
    Vec3 last[MAX_MONSTERS];
    for (int k = 0; k < MAX_MONSTERS; ++k) last[k] = g.mo[k].pos;
    for (int t = 0; t < 2400; ++t) {
      if (t == 600) sun_flare(g, 600);
      step();
      top_up();
      for (int i = 0; i < 2; ++i) put(i, g.L.zones[g.zone].start[i]);
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (!m.alive) continue;
        bad += misplaced(m);
        walked += dist2d(m.pos, last[k]);
        last[k] = m.pos;
      }
    }
    for (int k = 0; k < MAX_MONSTERS; ++k) gone += !g.mo[k].alive;
    snprintf(buf, sizeof(buf), "%s: %d mostri, fuori posto %d volte, %.0f m percorsi; lingue %d, raggi %d, pugni %d, rimbalzi %d, sole %s",
             g.L.name, made, bad, (double)walked, g_snd[SND_LIZARD_TONGUE], g_snd[SND_CRYSTAL_BEAM], g_snd[SND_FIST_LAUNCH],
             g_snd[SND_SPARK_BOUNCE], g_snd[SND_SUN_RISE] ? "si'" : "NO");
    EXPECT(made == 8 && bad == 0 && walked > 50.0f && g_snd[SND_LIZARD_TONGUE] > 0 && g_snd[SND_CRYSTAL_BEAM] > 0 &&
               g_snd[SND_FIST_LAUNCH] > 0 && g_snd[SND_SPARK_BOUNCE] > 0, buf);
  }
}

// The tongue of a lizard at hero 0, 2.5 m east of it: the hits taken, how far the hero ended from the lizard; how 1: the
// hero steps out of the lane while it fills; crack: a crack between them, 1 m from the hero.
static float tongue_scene(int how, bool crack, float* end_d, bool* over_hole, bool* marked_first) {
  start_mercurio(0, 1, "0");
  const Vec3 c = bare(6, 5);
  const int k = spawn_at(MO_LUCERTOLA, c);
  Monster& m = g.mo[k];
  const Vec3 h = c + v3(2.5f, 0.0f, 0.0f);
  if (crack) cells(c.x + 1.2f, c.z - 0.4f, c.x + 1.2f, c.z + 0.4f, C_PIT);
  put(0, h);
  m.yaw = D_HALF_PI;
  float hit = 0.0f;
  *over_hole = false;
  *marked_first = true;
  bool lashed = false;
  for (int t = 0; t < 120 && !lashed; ++t) {
    g_pads[0].lx = 0.0f;
    g_pads[0].ly = (how == 1 && m.state == LIZARD_AIM && m.state_t > 6) ? 1.0f : 0.0f;
    if (how == 0 && m.state != LIZARD_AIM) put(0, g.pl[0].pos);
    const float hp = g.pl[0].hp;
    const int was = m.state;
    step();
    if (g.pl[0].hp < hp) {
      hit += hp - g.pl[0].hp;
      if (was != LIZARD_AIM) *marked_first = false;
    }
    lashed = m.state == LIZARD_PULL || m.state == LIZARD_REST;
    top_up();
  }
  g_pads[0].lx = g_pads[0].ly = 0.0f;
  for (int t = 0; t < 40; ++t) {
    step();
    *over_hole |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    top_up();
  }
  *end_d = dist2d(g.pl[0].pos, m.pos);
  return hit;
}

TEST_CASE("2) la lingua della lucertola: la corsia segnata prima; chi resta e' colpito e tirato, mai in una crepa; chi esce no") {
  float d = 0.0f;
  bool hole = false, first = true;
  const float stay = tongue_scene(0, false, &d, &hole, &first);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f, segnato prima %s, finisce a %.1f m dalla lucertola (era a 2,5)", (double)stay,
           first ? "si'" : "NO", (double)d);
  EXPECT(stay > 0.0f && first && d < 2.0f, buf);
  const float left = tongue_scene(1, false, &d, &hole, &first);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
  tongue_scene(0, true, &d, &hole, &first);
  snprintf(buf, sizeof(buf), "con una crepa in mezzo: tirato fino a %.1f m, mai sopra la crepa %s", (double)d, hole ? "NO" : "si'");
  EXPECT(!hole, buf);
}

// The beam of a crystal at hero 0, 8 m east of it: the hits taken; how 1: it steps out of the lane in time; wall: a wall
// across the lane 4 m from the crystal.
static float beam_scene(int how, bool wall, float* len) {
  start_mercurio(1, 1, "0");
  const Vec3 c = bare(10, 4) - v3(4.0f, 0.0f, 0.0f);
  if (wall) cells(c.x + 4.0f, c.z - 1.0f, c.x + 4.0f, c.z + 1.0f, C_WALL);
  const int k = spawn_at(MO_CRISTALLO, c);
  Monster& m = g.mo[k];
  put(0, c + v3(8.0f, 0.0f, 0.0f));
  float hit = 0.0f;
  bool fired = false;
  *len = 0.0f;
  for (int t = 0; t < 240 && !fired; ++t) {
    g_pads[0].ly = (how == 1 && m.state == CRYSTAL_CHARGE && m.state_t > 8) ? 1.0f : 0.0f;
    if (m.state != CRYSTAL_CHARGE && how == 0) put(0, c + v3(8.0f, 0.0f, 0.0f));
    m.pos = c;
    const float hp = g.pl[0].hp;
    step();
    if (m.state == CRYSTAL_CHARGE) *len = m.el_len;
    if (g.pl[0].hp < hp) hit += hp - g.pl[0].hp;
    fired = m.state == CRYSTAL_BEAM;
    top_up();
  }
  g_pads[0].ly = 0.0f;
  step(2);
  return hit;
}

TEST_CASE("3) il raggio del cristallo: la corsia segnata prima; chi resta e' colpito, chi esce prima che il segno finisca no; un muro lo ferma") {
  float len = 0.0f;
  const float stay = beam_scene(0, false, &len);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f (corsia di %.1f m)", (double)stay, (double)len);
  EXPECT(stay > 0.0f, buf);
  const float left = beam_scene(1, false, &len);
  snprintf(buf, sizeof(buf), "chi esce in tempo prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
  const float behind = beam_scene(0, true, &len);
  snprintf(buf, sizeof(buf), "dietro un muro a 4 m: corsia di %.1f m, prende %.0f", (double)len, (double)behind);
  EXPECT(len < 4.0f && behind == 0.0f, buf);
}

TEST_CASE("4) le scintille rimbalzano sui muri e sui bordi della zona: sempre dentro, mai ferme in un angolo") {
  start_mercurio(0, 1, "0");
  const Vec3 c = bare(5, 5);
  cells(c.x - 3.0f, c.z - 3.0f, c.x + 3.0f, c.z - 3.0f, C_WALL);
  cells(c.x - 3.0f, c.z - 3.0f, c.x - 3.0f, c.z + 3.0f, C_WALL);
  mon::grid_build(g, 0.5f, FIT_MID);
  int made = 0;
  for (int k = 0; k < 6; ++k) made += spawn_at(MO_SCINTILLA, c + v3(-2.0f + 0.3f * (float)k, 0.0f, -2.0f + 0.2f * (float)k)) >= 0;
  put(0, g.L.zones[g.zone].start[0]);
  memset(g_snd, 0, sizeof(g_snd));
  int out = 0, stuck = 0;
  Vec3 last[MAX_MONSTERS];
  int still[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) { last[k] = g.mo[k].pos; still[k] = 0; }
  for (int t = 0; t < 3000; ++t) {
    step();
    top_up();
    put(0, g.L.zones[g.zone].start[0]);
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (!m.alive) continue;
      out += level_zone_at(&g.L, m.pos.x, m.pos.z) != g.zone || misplaced(m);
      still[k] = dist2d(m.pos, last[k]) < 0.005f ? still[k] + 1 : 0;
      if (still[k] == 120) stuck++;
      last[k] = m.pos;
    }
  }
  snprintf(buf, sizeof(buf), "%d scintille: fuori posto %d volte, ferme 2 s %d volte, %d rimbalzi", made, out, stuck, g_snd[SND_SPARK_BOUNCE]);
  EXPECT(made == 6 && out == 0 && stuck == 0 && g_snd[SND_SPARK_BOUNCE] >= 6, buf);
}

// The fist of an iron golem at hero 0, 5 m east: the hits taken (how many and how much); how 1: it steps out in time.
static float fist_scene(int how, int* hits) {
  start_mercurio(2, 1, "0");
  const Vec3 c = bare(9, 4) - v3(3.0f, 0.0f, 0.0f);
  const int k = spawn_at(MO_GOLEM_FERRO, c);
  Monster& m = g.mo[k];
  const Vec3 h = c + v3(5.0f, 0.0f, 0.0f);
  put(0, h);
  float hit = 0.0f;
  *hits = 0;
  for (int t = 0; t < 260; ++t) {
    g_pads[0].ly = (how == 1 && m.state == GOLEM_AIM && m.state_t > 10 && m.state_t < 30) ? 1.0f : 0.0f;
    if (how == 0) put(0, h);
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp) {
      hit += hp - g.pl[0].hp;
      (*hits)++;
    }
    top_up();
    if (m.state == GOLEM_REST) break;
  }
  g_pads[0].ly = 0.0f;
  return hit;
}

TEST_CASE("5) il pugno a razzo: la corsia segnata prima; va e torna: chi resta in mezzo e' colpito due volte, chi esce no") {
  int hits = 0;
  const float stay = fist_scene(0, &hits);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f in %d colpi", (double)stay, hits);
  EXPECT(stay > 0.0f && hits == 2, buf);
  const float left = fist_scene(1, &hits);
  snprintf(buf, sizeof(buf), "chi esce in tempo prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
}

TEST_CASE("6) i mini-boss: ognuno arriva e fa le sue mosse, chiama i rinforzi; il ferro fuso del golem rovente brucia") {
  static const int TYPES[3] = { MO_LUCERTOLA, MO_CRISTALLO, MO_GOLEM_FERRO };
  static const int MOVES[3][2] = { { EM_LONG_TONGUE, EM_TAIL_SPIN }, { EM_BEAM_FAN, EM_BEAM_FAN }, { EM_DOUBLE_FIST, EM_MOLTEN } };
  static const int CALLED[3] = { MO_LUCERTOLA, MO_SCINTILLA, MO_GOLEM_FERRO };
  for (int e = 0; e < 3; ++e) {
    start_mercurio(e, 1, "0");
    const Vec3 c = bare(9, 6);
    const int k = elite_at(TYPES[e], c);
    put(0, c + v3(4.0f, 0.0f, 0.0f));
    bool seen[2] = { false, false };
    int bad = 0, iron = 0;
    for (int t = 0; t < 3600; ++t) {
      Monster& m = g.mo[k];
      if (!m.alive) break;
      if (t == 1800) m.hp = m.hp_max * 0.3f;
      step();
      top_up();
      put(0, c + v3(4.0f * d_cos((float)t * 0.004f), 0.0f, 3.0f * d_sin((float)t * 0.004f)));
      seen[0] |= m.el_act == MOVES[e][0];
      seen[1] |= m.el_act == MOVES[e][1];
      bad += misplaced(m);
      int pools = 0;
      for (int i = 0; i < MAX_MARKERS; ++i) pools += g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == POOL_IRON;
      iron = pools > iron ? pools : iron;
    }
    snprintf(buf, sizeof(buf), "%s: mosse %s e %s, fuori posto %d, rinforzi %d, pozze di ferro insieme %d", MONS[TYPES[e]].elite_name,
             seen[0] ? "si'" : "NO", seen[1] ? "si'" : "NO", bad, count_summoned(CALLED[e]), iron);
    EXPECT(seen[0] && seen[1] && bad == 0 && count_summoned(CALLED[e]) > 0 && (e != 2 || iron > 0), buf);
  }
  // A pool of molten iron burns whoever stands in it.
  start_mercurio(0, 1, "0");
  const Vec3 c = bare(4, 4);
  put(0, c);
  pool_new(g, c, 1.0f, IRON_POOL_T, POOL_IRON);
  const float hp = g.pl[0].hp;
  step(60);
  snprintf(buf, sizeof(buf), "un secondo in una pozza di ferro fuso: %.0f di danno", (double)(hp - g.pl[0].hp));
  EXPECT(hp - g.pl[0].hp > 5.0f, buf);
}

int main(int argc, char** argv) {
  GameEvents ev = view_events(&v);
  ev.sound_at = count_sound_at;
  ev.sound_ui = count_sound_ui;
  game_set_events(g, ev);
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  char dir[160];
  snprintf(dir, sizeof(dir), "%s/prove", g_base);
  mkdir(dir, 0755);
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  game_init(g);
  if (mercurio_map(0) < 0) {
    printf("mancano le mappe di Mercurio\n");
    return 1;
  }
  const int failed = run_tests(argc, argv);
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

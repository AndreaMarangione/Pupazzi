// Map tests (0.5.1): no escapes from the zones. Andrea, in the Piramidi map, jumped into the Nile
// and from there the pushes took him out through the other side of the walls, into the next zones
// without opening the gates. Here:
//   1) fixed checks of the built-in maps (edge, outside, zones that touch, cells outside the
//      zones, everything reachable on foot) redone separately, and the wrong maps the game must
//      reject with their message;
//   2) random players: in every zone of every map 4 invulnerable players, with no monsters, go
//      back and forth with short and long jumps, against walls, water, gates, blocks, platforms,
//      low walls, trampolines and cenotes, with a few strong pushes like those of bombs; at every
//      frame each one must stay in their zone (or in the passage of the open gate) and never
//      touch a cell that stops them; whoever falls into the cenote is counted separately;
//   3) targeted cases: jumps from platforms and blocks against the zone walls, against closed
//      gates, towards water; the cenote (falling in, jumping over it, monsters pushed in, whoever
//      comes back does not reappear on the pit); crates that come back on whoever stands there.
//   5) (0.7) the maps of the Moon: every zone walkable at ground level (the way the monsters and the
//      bots go), every crevasse with a way round it on foot and worth jumping, dens only in the
//      arena and all around it, the giants with room to spare, what the design of each map relies
//      on (the antennas apart, the mesa with its two walkways, the free side of the rover's track,
//      the probe and the telescope), the triangles of the static geometry.
//   6) (0.8) the maps of Mars: every zone walkable at ground level, the ravines with a way round them, the
//      giants with room to spare, the "tempesta:" lines as written, shelter from the wind within 7 m of
//      anywhere for every wind, what the design of each map relies on (the nests apart, the old lander and the
//      open plain of the dust devil, the canyon cut by ravines that only the rock bridges cross, the free side
//      of the probe's rails and the dome of the base, the arena with room for Phobos and no dead end), the
//      triangles of the static geometry.
//   7) (0.9) the maps of Venus: every zone walkable at ground level without stepping on lava, acid or crust (the
//      islands in the lava a jump away), the chasms with a cool way round them, the giants with room to spare, the
//      "piena:" lines as written and the lava that rises as they say, the tasks and the mini-bosses, what the
//      design of each map relies on (the chimneys apart, the domes, the narrow river one jumps, the pool where the
//      fire salamander dives; the channel that crosses every zone and only the bridges cross, its crust, a whole
//      flood in the 60 seconds; the balloon's rails off the lava and the acid, the peaks, the lakes of acid; the
//      arena: the dragon in a lake of lava with room for it, the islands, the shore near everyone, no dead end),
//      the triangles of the static geometry.
//   6b) (0.10) the maps of Mercury: every zone walkable at ground level, the cracks with a way round them and away from the
//      drill's rails, the giants with room to spare, the "sole:" lines as written, the shade of the sun within 7 m of
//      anywhere for every direction of its light (on Il Terminatore also on the day side alone: the night is not the only
//      shade), the night side of Il Terminatore (to the east, a part of every zone, the monsters coming out on the day
//      side and on its edge), the crater in perpetual shade where the drill goes in Le Cavita', what the design of each
//      map relies on (the coils apart, the long scarps and the old lander; the hollows, the drill's rails and the knobs;
//      the arena: the spires with the messenger's feet and its dives free, the ring ridges, no dead end), the triangles of
//      the static geometry.
//   8) (0.9) maps/LEGGIMI.txt names every map of the campaign and every style, in their order.
// Random numbers from a hash function of the test: never the game's generator.
//   make build/native/test_maps && ./build/native/test_maps [FRAMES_PER_ZONE [SEED]]
//   ./build/native/test_maps --durate     (0.10) no tests: the maps of a planet played by 1, 2 and 4 automatic players (0.11: of
//                                         Jupiter; PIANETA=mercurio, venere... another planet)
#include "game/sim/game_int.h"
#include "game/sim/maps.h"
#include "game/view/level_mesh.h"
#include "platform/plat.h"
#include "game/save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();   // the game under test (the game keeps no global state: the test owns it)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_maps_XXXXXX";
static int g_per_zone = 3000;        // first argument: frames per zone
static uint32_t g_seed = 0;          // second argument: other random games

// As in the game: the settings, then game 1 (loaded or, if there is none, new).
static void open_game(const char* dir) {
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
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

// No monsters, no waves, no boss: the zone stays to be cleared until the test decides otherwise.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
  g.boss.alive = false;
}

static void clear_zone(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
  monsters_clear(g);
  g.boss.alive = false;
  task_test_finish(g);      // (0.6) the task of the zone done, the mini-boss of the map already beaten
  for (int k = 0; k < 10 && g.phase != PH_CLEAR && g.phase != PH_MAP_DONE; ++k) game_update(g, g_pads);
}

static int cell_type(const Level* L, int cx, int cz) { return cx < 0 || cz < 0 || cx >= L->W || cz >= L->H ? (int)C_VOID : (int)L->cell[cz][cx]; }
static int cell_zone(const Level* L, int cx, int cz) { return cx < 0 || cz < 0 || cx >= L->W || cz >= L->H ? -1 : L->zone[cz][cx]; }

// --- 1) fixed checks ---------------------------------------------------------------------------

// Redone here without level.cpp: the edge is wall or outside, the outside is closed off by walls,
// zones touch (even diagonally) only with a gate in between, every cell that is not wall, outside,
// tree, rock or gate is in a zone; inside every zone everything can be reached on foot.
static bool static_ok(const Level* L, char* why, int n) {
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      const int c = L->cell[cz][cx];
      const bool edge = cx == 0 || cz == 0 || cx == L->W - 1 || cz == L->H - 1;
      if (edge && c != C_WALL && c != C_VOID) { snprintf(why, n, "casella %d,%d sul bordo non e' muro", cx, cz); return false; }
      if (c == C_WALL || c == C_VOID) continue;
      for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) {
          const int o = cell_type(L, cx + dx, cz + dz);
          if (o == C_VOID) { snprintf(why, n, "casella %d,%d accanto al fuori", cx, cz); return false; }
          const int za = L->zone[cz][cx], zb = cell_zone(L, cx + dx, cz + dz);
          if (za >= 0 && zb >= 0 && za != zb) { snprintf(why, n, "zone %d e %d si toccano in %d,%d", za + 1, zb + 1, cx, cz); return false; }
        }
      if (c != C_TREE && c != C_ROCK && c != C_GATE && L->zone[cz][cx] < 0) { snprintf(why, n, "casella %d,%d fuori dalle zone", cx, cz); return false; }
    }
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int k = 0; k < L->nzones; ++k) {
    memset(seen, 0, sizeof(seen));
    int qn = 0, qh = 0;
    int sx, sz;
    level_cell(L, L->zones[k].start[0].x, L->zones[k].start[0].z, &sx, &sz);
    q[qn][0] = (int16_t)sx;
    q[qn][1] = (int16_t)sz;
    qn++;
    seen[sz][sx] = 1;
    while (qh < qn) {
      const int x = q[qh][0], z = q[qh][1];
      qh++;
      static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
      for (int d = 0; d < 4; ++d) {
        const int nx = x + D[d][0], nz = z + D[d][1];
        if (cell_zone(L, nx, nz) != k || seen[nz][nx]) continue;
        const int c = L->cell[nz][nx];
        if (c == C_WATER || c == C_PIT || c == C_DEN) continue;     // (0.7) the dens 'V' like the water
        seen[nz][nx] = 1;
        q[qn][0] = (int16_t)nx;
        q[qn][1] = (int16_t)nz;
        qn++;
      }
    }
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) {
        const int c = L->cell[cz][cx];
        if (L->zone[cz][cx] == k && c != C_WATER && c != C_PIT && c != C_DEN && !seen[cz][cx]) {
          snprintf(why, n, "zona %d: casella %d,%d non si raggiunge a piedi", k + 1, cx, cz);
          return false;
        }
      }
  }
  return true;
}

static Level g_lv;

static void parse_rejects(const char* name, const char* grid, const char* want) {
  char text[4096], err[200];
  snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\nzona 2: scorpioni 1\n---\n%s", grid);
  bool ok = level_parse(&g_lv, text, err, sizeof(err));
  if (ok) {
    // with a single zone the "zona 2" line is one too many: try again without it
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\n---\n%s", grid);
    ok = level_parse(&g_lv, text, err, sizeof(err));
  } else if (strstr(err, "zona 2\" ma la griglia")) {
    snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\n---\n%s", grid);
    ok = level_parse(&g_lv, text, err, sizeof(err));
  }
  char buf[320];
  snprintf(buf, sizeof(buf), "rifiutata: %s (\"%s\")", name, ok ? "accettata!" : err);
  EXPECT(!ok && strstr(err, want) != NULL, buf);
}

TEST_CASE("1) mappe di serie e mappe sbagliate") {
  char buf[400], why[160];
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    const bool ok = level_parse(&g_lv, MAP_TEXTS[i].text, err, sizeof(err));
    snprintf(buf, sizeof(buf), "%s: si carica (%s)", MAP_TEXTS[i].id, ok ? g_lv.name : err);
    EXPECT(ok, buf);
    if (!ok) continue;
    const bool s = static_ok(&g_lv, why, sizeof(why));
    snprintf(buf, sizeof(buf), "%s: bordo e fuori chiusi, zone separate, tutto nelle zone e raggiungibile a piedi%s%s", MAP_TEXTS[i].id,
             s ? "" : ": ", s ? "" : why);
    EXPECT(s, buf);
    // Zones as big as the built-in ones (31 x 21) and no water or cenote on zone edges outside the walls.
    if (g_lv.boss == BOSS_NONE) {
      bool sizes = true;
      for (int z = 0; z < g_lv.nzones; ++z) {
        const ZoneDef& zd = g_lv.zones[z];
        if (zd.x1 - zd.x0 + 1 != 31 || zd.z1 - zd.z0 + 1 != 21) sizes = false;
      }
      snprintf(buf, sizeof(buf), "%s: %d zone da 31 x 21", MAP_TEXTS[i].id, g_lv.nzones);
      EXPECT(sizes && g_lv.nzones == 3, buf);
    }
  }
  // Maps the game must reject (with their message in the maps menu).
  parse_rejects("acqua sul bordo (il Nilo della 0.5)",
                "#########\n#......~~\n#......~~\n#......~~\n#......~~\n#......~~\n#..,12,~~\n#########\n", "sul bordo");
  parse_rejects("terreno contro il fuori", "########\n#......#\n#......#\n#......\n#......#\n#......#\n#..12..#\n########\n", "manca il muro");
  parse_rejects("zone che si toccano in diagonale",
                "##########\n#........#\n#.....####\n#GG###...#\n#........#\n#..,12,..#\n#..,34,..#\n##########\n", "(serve G)");
  parse_rejects("terreno chiuso fuori dalle zone",
                "##########\n#........#\n#..####..#\n#..#..#..#\n#..####..#\n#........#\n#..,12,..#\n##########\n", "fuori dalle zone");
  parse_rejects("zona tagliata dall'acqua",
                "##########\n#........#\n#........#\n#~~~~~~~~#\n#........#\n#........#\n#..,12,..#\n##########\n", "a piedi");
  parse_rejects("zona tagliata dal cenote",
                "##########\n#........#\n#........#\n#OOOOOOOO#\n#........#\n#........#\n#..,12,..#\n##########\n", "a piedi");
  parse_rejects("cenote accanto alla partenza",
                "##########\n#........#\n#........#\n#........#\n#..O.....#\n#........#\n#..,12,..#\n##########\n", "cenote");
  parse_rejects("cenote accanto a un cancello",
                "##########\n#........#\n#........#\n####GG####\n#...O....#\n#........#\n#........#\n#..,12,..#\n##########\n", "cenote");
  parse_rejects("cenote accanto alla capsula", "##########\n#........#\n#..Op....#\n#........#\n#........#\n#........#\n#..,12,..#\n##########\n", "capsula");
  parse_rejects("muretto senza un lato libero", "########\n#......#\n#.===..#\n#.===..#\n#.===..#\n#......#\n#.12...#\n########\n", "muretto");
  parse_rejects("capsula chiusa dai blocchi", "########\n#......#\n#.ccc..#\n#.cpc..#\n#.ccc..#\n#......#\n#.12...#\n########\n", "capsula");
  parse_rejects("cancello che da' solo sull'acqua",
                "##########\n#........#\n#........#\n#~~~~~~~~#\n####GG####\n#........#\n#..,12,..#\n##########\n", "a piedi");
  {
    // and a correct map with an outside corner (spaces) closed off by walls loads
    char err[200];
    const bool ok = level_parse(&g_lv,
                                "nome: prova\nmondo: terra\nzona 1: scorpioni 1\nzona 2: scorpioni 1\n---\n"
                                "    ######\n    #....#\n    #....#\n#####GG###\n#........#\n#........#\n#..,12,..#\n##########\n",
                                err, sizeof(err));
    snprintf(buf, sizeof(buf), "accettata: mappa con un angolo fuori chiuso dai muri (%s)", ok ? "ok" : err);
    EXPECT(ok, buf);
  }
  // (0.7 review) A word that is not known: the message lists those of the planet of the map, even when
  // its "mondo:" line comes after; (until 0.13) a planet with none of its own yet
  // lists those of every planet, never an empty list. (0.9) The boss's words are
  // those of every planet ("drago" is good on Mars too): the unknown one is "serpente".
  {
    struct Words { const char* header; const char* want; const char* not_want; };
    static const Words CASES[] = {
      { "mondo: nettuno\nstile: deserto\n", "macchia_scura", "ariel" },
      { "zona 1: draghi 2\nmondo: nettuno\n", "granchio", "tricheco" },
      { "mondo: nettuno\nminiboss: drago\n", "lanterna", "piranha" },
      { "mondo: nettuno\nboss: serpente\n", "kraken", "yeti" },
      { "mondo: urano\nstile: deserto\n", "ariel", "anelli" },
      { "zona 1: draghi 2\nmondo: urano\n", "pinguino", "fromboliere" },
      { "mondo: urano\nminiboss: drago\n", "tricheco", "colosso" },
      { "mondo: urano\nboss: serpente\n", "yeti", "guardiano" },
      { "mondo: saturno\nstile: deserto\n", "anelli", "fasce" },
      { "zona 1: draghi 2\nmondo: saturno\n", "fromboliere", "ariete" },
      { "mondo: saturno\nminiboss: drago\n", "colosso", "balena" },
      { "mondo: saturno\nboss: serpente\n", "guardiano", "macchia" },
      { "mondo: giove\nstile: deserto\n", "fasce", "rupi" },
      { "zona 1: draghi 2\nmondo: giove\n", "anguilla", "lucertola" },
      { "mondo: giove\nminiboss: drago\n", "balena", "golem_ferro" },
      { "mondo: giove\nboss: serpente\n", "macchia", "messaggero" },
      { "mondo: mercurio\nstile: deserto\n", "rupi", "cupole" },
      { "zona 1: draghi 2\nmondo: mercurio\n", "lucertola", "salamandra" },
      { "mondo: mercurio\nminiboss: drago\n", "golem_ferro", "tartaruga" },
      { "mondo: mercurio\nboss: serpente\n", "messaggero", "fobos_deimos" },
      { "mondo: venere\nstile: deserto\n", "cupole", "dune" },
      { "zona 1: draghi 2\nmondo: venere\n", "salamandra", "ragno" },
      { "mondo: venere\nminiboss: drago\n", "tartaruga", "diavoletto" },
      { "mondo: venere\nboss: serpente\n", "drago", "fobos_deimos" },
      { "mondo: marte\nstile: deserto\n", "dune", "piramidi" },
      { "zona 1: draghi 2\nmondo: marte\n", "sputasabbia", "sputasassi" },
      { "mondo: marte\nminiboss: drago\n", "diavoletto", "pulce" },
      { "mondo: marte\nboss: serpente\n", "fobos_deimos", "verme" },
      { "stile: tranquilita\nmondo: luna\n", "tranquillita", "piramidi" },
      { "zona 1: draghi 2\nmondo: luna\n", "sputasassi", "scorpione" },
      { "miniboss: drago\nmondo: luna\n", "golem", "guerriero" },
      { "boss: serpente\nmondo: luna\n", "verme", "gladiatore" },
      { "stile: deserto\nmondo: terra\n", "piramidi", "tranquillita" },
      { "stile: deserto\n", "colosseo", "tana" },
    };
    for (const Words& c : CASES) {
      char text[512], err[200] = "";
      snprintf(text, sizeof(text), "nome: prova\n%s---\n#####\n#.1.#\n#####\n", c.header);
      const bool ok = level_parse(&g_lv, text, err, sizeof(err));
      snprintf(buf, sizeof(buf), "parole che si possono usare: [%s] (devono esserci \"%s\", non \"%s\")", ok ? "accettata!" : err, c.want, c.not_want);
      EXPECT(!ok && strstr(err, c.want) && !strstr(err, c.not_want), buf);
    }
  }
  // Swing gates (0.5.4): the leaves open towards the zone that opens the gate, also in north-south
  // gates and in one-cell ones; a rock in front stops the leaf that would bang into it (the other
  // one opens fully).
  {
    char err[200];
    const char* HEAD = "nome: prova\nmondo: terra\nzona 1: scorpioni 1\nzona 2: scorpioni 1\n---\n";
    char text[1024];
    snprintf(text, sizeof(text), "%s%s", HEAD, "##########\n#........#\n#........#\n#........#\n###GGGG###\n#...o....#\n#........#\n#..,12,..#\n##########\n");
    bool ok = level_parse(&g_lv, text, err, sizeof(err));
    const Gate& a = g_lv.gates[0];
    bool clear = true;      // the stopped leaf does not touch the rock
    if (ok) {
      Vec3 h, d;
      float len;
      level_gate_leaf(&g_lv, 0, 0, gate_theta(a, 0), &h, &d, &len);
      for (float r = 0.0f; r <= len; r += 0.05f)
        for (int w = -1; w <= 1; w += 2) {
          const Vec3 q = h + d * r + v3(-d.z, 0.0f, d.x) * ((float)w * GATE_LEAF_HALF);
          if (level_type_at(&g_lv, q.x, q.z) == C_ROCK) clear = false;
        }
    }
    snprintf(buf, sizeof(buf), "masso davanti al cancello: il battente sinistro si ferma a %.0f gradi senza toccarlo, il destro si apre del tutto (%s)",
             ok ? (double)(a.stop[0] * 90.0f) : 0.0, ok ? "ok" : err);
    EXPECT(ok && a.horiz && a.mz > 0.0f && a.stop[0] > 0.0f && a.stop[0] < 0.5f && a.stop[1] == 1.0f && clear, buf);
    snprintf(text, sizeof(text), "%s%s", HEAD, "##########\n#...#....#\n#...#....#\n#...G....#\n#...G....#\n#...#....#\n#.12#....#\n##########\n");
    ok = level_parse(&g_lv, text, err, sizeof(err));
    const Gate& b = g_lv.gates[0];
    snprintf(buf, sizeof(buf), "cancello da nord a sud: i battenti si aprono verso ovest, del tutto (%s)", ok ? "ok" : err);
    EXPECT(ok && !b.horiz && b.mx < 0.0f && b.mz == 0.0f && b.stop[0] == 1.0f && b.stop[1] == 1.0f, buf);
    snprintf(text, sizeof(text), "%s%s", HEAD, "########\n#......#\n#......#\n###G####\n#......#\n#......#\n#.12...#\n########\n");
    ok = level_parse(&g_lv, text, err, sizeof(err));
    const Gate& c = g_lv.gates[0];
    snprintf(buf, sizeof(buf), "cancello di una casella: da ovest a est, si apre verso sud (%s)", ok ? "ok" : err);
    EXPECT(ok && c.horiz && c.mz > 0.0f && c.stop[0] == 1.0f && c.stop[1] == 1.0f, buf);
  }
}

// --- 2) random players -----------------------------------------------------------------------------

struct Walker {
  float tx, tz;       // where it goes
  int t;              // frames with this target
  int mode;           // jumps: 0 none, 1 taps, 2 held, 3 random, 4 continuous
  int idle;           // standing still for a while
};

struct Fuzz {
  int map;
  long frames, overlaps, leaks, jumps_zone, falls, falls_bad, respawn_bad, wipes;
  char first[200];
};

// Is the cell a "hard" obstacle for someone walking (whatever the height of the feet)?
static bool hard_block(const Level* L, int cx, int cz) {
  const int c = cell_type(L, cx, cz);
  if (c == C_VOID || c == C_WALL || c == C_TREE || c == C_ROCK || c == C_WATER || c == C_DEN) return true;   // (0.7) the dens 'V' like the water
  if (c == C_GATE) {
    const int gi = L->gate_at[cz][cx];
    return gi < 0 || L->gates[gi].open <= 0.0f;     // fully closed (while it moves, the pushes resolve it)
  }
  return false;
}

// Does the player's circle touch something it should not? feet: height of the feet it moved with.
static bool overlaps(const Level* L, float x, float z, float feet, char* what, int n) {
  const float r = PL_R - 0.004f;
  const float fx = x + (float)L->W * 0.5f, fz = z + (float)L->H;
  for (int cz = (int)floorf(fz - r); cz <= (int)floorf(fz + r); ++cz)
    for (int cx = (int)floorf(fx - r); cx <= (int)floorf(fx + r); ++cx) {
      const float qx = clampf(fx, (float)cx, (float)cx + 1.0f), qz = clampf(fz, (float)cz, (float)cz + 1.0f);
      if ((fx - qx) * (fx - qx) + (fz - qz) * (fz - qz) >= r * r) continue;
      bool bad = hard_block(L, cx, cz);
      if (!bad && cell_type(L, cx, cz) != C_GATE && cell_type(L, cx, cz) != C_PIT) bad = level_walk_top(L, cx, cz) > feet + PL_STEP + 0.001f;
      if (bad) {
        snprintf(what, n, "casella %d,%d (tipo %d) a %.2f,%.2f piedi %.2f", cx, cz, cell_type(L, cx, cz), x, z, feet);
        return true;
      }
    }
  return false;
}

// Interesting target in zone z (or near it): walls on the zone's edge, water, gates, blocks,
// platforms, low walls, trampolines, cenotes, any ground.
static void pick_target(const Level* L, int z, uint32_t seed, float* tx, float* tz) {
  const int want = (int)(hmix(seed, 1, 2) % 9u);
  const ZoneDef& zd = L->zones[z];
  for (int tries = 0; tries < 400; ++tries) {
    const int cx = zd.x0 - 1 + (int)(hmix(seed, tries, 3) % (uint32_t)(zd.x1 - zd.x0 + 3));
    const int cz = zd.z0 - 1 + (int)(hmix(seed, tries, 4) % (uint32_t)(zd.z1 - zd.z0 + 3));
    const int c = cell_type(L, cx, cz);
    bool near = cell_zone(L, cx, cz) == z;
    for (int d = 0; d < 4 && !near; ++d) {
      static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
      near = cell_zone(L, cx + D[d][0], cz + D[d][1]) == z;
    }
    if (!near) continue;
    bool ok = false;
    switch (want) {
      case 0: ok = c == C_WALL; break;
      case 1: ok = c == C_WATER; break;
      case 2: ok = c == C_GATE; break;
      case 3: ok = c == C_CRATE || c == C_BREAK; break;
      case 4: ok = c == C_PLATFORM; break;
      case 5: ok = c == C_LOW; break;
      case 6: ok = c == C_TRAMP; break;
      case 7: ok = c == C_PIT || c == C_TREE || c == C_ROCK; break;
      default: ok = true; break;
    }
    if (!ok && tries < 300) continue;
    const Vec3 cc = cell_center(L, cx, cz);
    *tx = cc.x + 0.8f * (hfloat(seed, tries, 5) - 0.5f);
    *tz = cc.z + 0.8f * (hfloat(seed, tries, 6) - 0.5f);
    return;
  }
  const Vec3 cc = zd.start[0];
  *tx = cc.x;
  *tz = cc.z;
}

static void walker_pads(Walker* w, uint32_t seed, int frame, int target_zone, bool to_gate) {
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    Walker& k = w[i];
    if (--k.t <= 0) {
      const uint32_t s = hmix(seed, (uint32_t)frame, (uint32_t)i);
      k.t = 40 + (int)(s % 200u);
      k.mode = (int)((s >> 9) % 5u);
      k.idle = (s >> 14) % 9u == 0 ? 10 + (int)((s >> 18) % 30u) : 0;
      if (to_gate && (s >> 20) % 3u != 0) {
        const ZoneDef& zd = g.L.zones[target_zone];
        k.tx = zd.start[i].x;
        k.tz = zd.start[i].z - 3.0f;
      } else {
        pick_target(&g.L, target_zone, s, &k.tx, &k.tz);
      }
    }
    if (!p.active || !p.alive) continue;
    if (k.idle > 0) { k.idle--; continue; }
    float dx = k.tx - p.pos.x, dz = k.tz - p.pos.z;
    const float l = sqrtf(dx * dx + dz * dz);
    if (l > 1e-3f) { dx /= l; dz /= l; }
    // a bit of zigzag and now and then sideways, so it rubs against the corners
    const float wob = 0.6f * (hfloat(seed, (uint32_t)(frame / 7), (uint32_t)i + 50u) - 0.5f);
    g_pads[i].lx = clampf(dx - dz * wob, -1.0f, 1.0f);
    g_pads[i].ly = clampf(dz + dx * wob, -1.0f, 1.0f);
    bool jump = false;
    switch (k.mode) {
      case 1: jump = (frame + i * 7) % 23 < 2; break;                 // taps
      case 2: jump = (frame + i * 11) % 47 < 30; break;               // held (high)
      case 3: jump = hfloat(seed, (uint32_t)frame, (uint32_t)i + 99u) < 0.3f; break;
      case 4: jump = (frame & 1) != 0 || (frame % 61) < 40; break;    // almost always
      default: break;
    }
    if (jump) g_pads[i].btn |= (uint16_t)(1u << PAD_R2);
    // now and then a strong push like a bomb's (towards walls, water, gates, cenotes)
    if (hmix(seed, (uint32_t)frame, (uint32_t)i + 200u) % 97u == 0u) {
      const float a = D_TWO_PI * hfloat(seed, (uint32_t)frame, (uint32_t)i + 300u), k = 3.0f + 7.0f * hfloat(seed, (uint32_t)frame, (uint32_t)i + 400u);
      push_player(g, i, d_cos(a) * k, d_sin(a) * k, 0);
    }
  }
}

// One step of the game with the checks of every player.
static void fuzz_step(Fuzz& F, const Walker* w, Vec3* prev, float* prev_y, bool* prev_alive) {
  (void)w;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    prev[i] = g.pl[i].pos;
    prev_y[i] = g.pl[i].pos.y;
    prev_alive[i] = g.pl[i].alive;
  }
  const int zone0 = g.zone, phase0 = g.phase;
  game_update(g, g_pads);
  F.frames++;
  if (g.phase == PH_WIPE && phase0 != PH_WIPE) F.wipes++;
  if (getenv("TEST_MAPS_DEBUG") && (g.zone != zone0 || g.phase != phase0))
    printf("    fotogramma %ld: zona %d fase %d -> zona %d fase %d\n", F.frames, zone0 + 1, phase0, g.zone + 1, g.phase);
  // no monsters, lives that never run out, invulnerable
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  g.boss.alive = false;
  monsters_clear(g);
  const Level* L = &g.L;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (!p.active) continue;
    if (p.alive) {
      p.invuln = 1000;
      p.hp = p.hp_max;
    }
    if (p.lives < 2) p.lives = 3;
    char what[200];
    const float moved = dist2d(p.pos, prev[i]);
    const bool teleport = moved > 0.5f;
    if (prev_alive[i] && !p.alive) {
      // invulnerable: you go down only by falling into the cenote, with the center over the pit
      F.falls++;
      if (!level_pit_at(L, p.pos.x, p.pos.z) || teleport) {
        F.falls_bad++;
        if (!F.first[0]) snprintf(F.first, sizeof(F.first), "G%d a terra fuori dal cenote a %.2f,%.2f", i + 1, p.pos.x, p.pos.z);
      }
      continue;
    }
    if (!p.alive) continue;
    if (!prev_alive[i] && p.alive && level_pit_near(L, p.pos.x, p.pos.z, PL_R + 0.5f)) {
      F.respawn_bad++;
      if (!F.first[0]) snprintf(F.first, sizeof(F.first), "G%d rientra accanto al cenote a %.2f,%.2f", i + 1, p.pos.x, p.pos.z);
    }
    if (p.leap_n > 0) continue;
    // in the right zone (or in the passage of an open gate)
    int cx, cz;
    const bool in = level_cell(L, p.pos.x, p.pos.z, &cx, &cz);
    const int z = in ? L->zone[cz][cx] : -1;
    bool zone_ok = z == g.zone || (g.phase == PH_ENTER && z == g.zone - 1) || (g.phase == PH_CLEAR && z == g.zone + 1);
    if (in && z < 0 && L->cell[cz][cx] == C_GATE) zone_ok = L->gates[L->gate_at[cz][cx]].open > 0.0f;
    if (!zone_ok) {
      F.leaks++;
      if (!F.first[0]) {
        snprintf(F.first, sizeof(F.first), "G%d fuori zona: casella %d,%d zona %d (in corso %d, fase %d, fotogramma %ld) a %.2f,%.2f", i + 1, cx, cz, z + 1,
                 g.zone + 1, g.phase, F.frames, p.pos.x, p.pos.z);
        if (getenv("TEST_MAPS_DEBUG"))
          for (int j = 0; j < MAX_PLAYERS; ++j)
            printf("    G%d vivo %d vite %d a %.2f,%.2f zona %d (prima %.2f,%.2f)\n", j + 1, g.pl[j].alive, g.pl[j].lives, g.pl[j].pos.x, g.pl[j].pos.z,
                   level_zone_at(L, g.pl[j].pos.x, g.pl[j].pos.z) + 1, prev[j].x, prev[j].z);
      }
    }
    // from one zone to the other only through the gate (which has no zone)
    if (!teleport) {
      const int z0 = level_zone_at(L, prev[i].x, prev[i].z);
      if (z0 >= 0 && z >= 0 && z0 != z) {
        F.jumps_zone++;
        if (!F.first[0]) snprintf(F.first, sizeof(F.first), "G%d passa dalla zona %d alla %d senza cancello a %.2f,%.2f", i + 1, z0 + 1, z + 1, p.pos.x, p.pos.z);
      }
    }
    if (!teleport && overlaps(L, p.pos.x, p.pos.z, prev_y[i], what, sizeof(what))) {
      F.overlaps++;
      if (!F.first[0]) snprintf(F.first, sizeof(F.first), "G%d dentro un ostacolo: %.150s", i + 1, what);
    }
  }
}

static void fuzz_map(int map, int per_zone, Fuzz& F) {
  memset(&F, 0, sizeof(F));
  F.map = map;
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, map, 4, "0123");
  game_update(g, g_pads);
  quiet();
  Walker w[MAX_PLAYERS];
  memset(w, 0, sizeof(w));
  Vec3 prev[MAX_PLAYERS];
  float prev_y[MAX_PLAYERS];
  bool prev_alive[MAX_PLAYERS];
  const uint32_t seed = 0xC0FFEEu + (uint32_t)map * 7919u + g_seed * 104729u;
  int frame = 0;
  for (int z = 0; z < g.L.nzones; ++z) {
    // the zone with the gates closed
    for (int f = 0; f < per_zone; ++f, ++frame) {
      walker_pads(w, seed, frame, g.zone, false);
      fuzz_step(F, w, prev, prev_y, prev_alive);
    }
    // (if everyone fell together the map restarted: go on from the game's zone)
    if (g.zone + 1 >= g.L.nzones) continue;
    const int next = g.zone + 1;
    // cleared: on through the gate (with whoever stays behind jumping around)
    clear_zone();
    for (int i = 0; i < MAX_PLAYERS; ++i) w[i].t = 0;
    int f = 0;
    for (; f < 4000 && !(g.zone == next && g.phase == PH_FIGHT); ++f, ++frame) {
      const int tz = g.phase == PH_CLEAR ? g.zone + 1 : g.zone;
      walker_pads(w, seed, frame, tz, true);
      fuzz_step(F, w, prev, prev_y, prev_alive);
    }
    if (!(g.zone == next && g.phase == PH_FIGHT) && g.phase == PH_CLEAR && g.zone + 1 == next) {
      // they did not get there on their own (the leash, an obstacle): the test takes them there
      for (int i = 0; i < MAX_PLAYERS; ++i)
        if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[next].start[i];
      for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == next); ++k) game_update(g, g_pads);
    }
    quiet();
  }
}

TEST_CASE("2) giocatori a caso in ogni zona, 4 giocatori") {
  const int per_zone = g_per_zone;
  printf("  (%d fotogrammi per zona)\n", per_zone);
  for (int m = 0; m < maps_count(); ++m) {
    Fuzz F;
    fuzz_map(m, per_zone, F);
    char buf[400];
    snprintf(buf, sizeof(buf), "%s: %ld fotogrammi, cadute nel cenote %ld (tutti a terra %ld), fughe %ld, salti di zona %ld, dentro gli ostacoli %ld%s%s",
             maps_name(m), F.frames, F.falls, F.wipes, F.leaks, F.jumps_zone, F.overlaps, F.first[0] ? " - " : "", F.first);
    EXPECT(F.leaks == 0 && F.jumps_zone == 0 && F.overlaps == 0 && F.falls_bad == 0 && F.respawn_bad == 0, buf);
  }
}

// --- 3) targeted cases -------------------------------------------------------------------------------

// Keeps player i jumping and makes them run towards (tx, tz) for n frames; false if they leave
// the zone or enter an obstacle.
static bool run_at(int i, float tx, float tz, int n, int jump_mode, char* why, int wn) {
  const int zone = level_zone_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
  for (int f = 0; f < n; ++f) {
    Player& p = g.pl[i];
    memset(g_pads, 0, sizeof(g_pads));
    float dx = tx - p.pos.x, dz = tz - p.pos.z;
    const float l = sqrtf(dx * dx + dz * dz);
    if (l > 1e-3f) { dx /= l; dz /= l; }
    g_pads[i].lx = dx;
    g_pads[i].ly = dz;
    const bool jump = jump_mode == 0 ? (f % 50) < 32 : (jump_mode == 1 ? (f % 9) < 2 : (f % 40) < 36);
    if (jump) g_pads[i].btn = (uint16_t)(1u << PAD_R2);
    const float y0 = p.pos.y;
    game_update(g, g_pads);
    quiet();
    p.invuln = 1000;
    p.hp = p.hp_max;
    if (!p.alive) { snprintf(why, wn, "a terra"); return false; }
    char what[200];
    if (overlaps(&g.L, p.pos.x, p.pos.z, y0, what, sizeof(what))) { snprintf(why, wn, "dentro un ostacolo: %.150s", what); return false; }
    const int z = level_zone_at(&g.L, p.pos.x, p.pos.z);
    if (z != zone) { snprintf(why, wn, "dalla zona %d alla %d a %.2f,%.2f", zone + 1, z + 1, p.pos.x, p.pos.z); return false; }
  }
  return true;
}

static void fresh(int map, int players) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, map, players, "0123");
  game_update(g, g_pads);
  quiet();
}

// Puts player 0 at the center of the cell, on top of whatever is there.
static void put(int i, int cx, int cz) {
  Player& p = g.pl[i];
  p.pos = cell_center(&g.L, cx, cz);
  p.pos.y = level_stand_top(&g.L, cx, cz);
  p.grounded = true;
  p.vy = p.vx = p.vz = p.kx = p.kz = 0.0f;
  p.leap_n = 0;
  p.tramp_t = 0;
}

TEST_CASE("3) casi mirati") {
  char buf[400], why[200];
  for (int m = 0; m < maps_count(); ++m) {
    // a) from the blocks and platforms next to the walls on the zone's edge, jumping against the wall
    fresh(m, 1);
    int tried = 0, bad = 0;
    why[0] = 0;
    for (int cz = 1; cz + 1 < g.L.H && tried < 40; ++cz)
      for (int cx = 1; cx + 1 < g.L.W && tried < 40; ++cx) {
        const int c = g.L.cell[cz][cx];
        if (c != C_PLATFORM && c != C_CRATE) continue;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const bool next = cell_type(&g.L, cx + D[d][0], cz + D[d][1]) == C_WALL;
          const bool two = cell_type(&g.L, cx + 2 * D[d][0], cz + 2 * D[d][1]) == C_WALL && level_walk_top(&g.L, cx + D[d][0], cz + D[d][1]) <= PL_STEP;
          if (!next && !two) continue;
          const int z = g.L.zone[cz][cx];
          if (z < 0) continue;
          g.zone = z;
          g.phase = PH_FIGHT;
          put(0, cx, cz);
          const Vec3 wc = cell_center(&g.L, cx + 2 * D[d][0], cz + 2 * D[d][1]);
          char w2[200];
          for (int k = 0; k < 3; ++k) {
            const float side = (float)(k - 1) * 0.7f;
            if (!run_at(0, wc.x + side * (float)D[d][1], wc.z + side * (float)D[d][0], 120, k, w2, sizeof(w2))) {
              bad++;
              if (!why[0]) snprintf(why, sizeof(why), "da %d,%d: %.160s", cx, cz, w2);
            }
            put(0, cx, cz);
          }
          tried++;
        }
      }
    snprintf(buf, sizeof(buf), "%s: salti da blocchi e piattaforme contro i muri (%d casi)%s%s", maps_name(m), tried, bad ? ": " : "", why);
    EXPECT(bad == 0, buf);
    // b) against the closed gates, jumping and running sideways
    fresh(m, 1);
    bad = 0;
    tried = 0;
    why[0] = 0;
    for (int gi = 0; gi < g.L.ngates; ++gi) {
      const Gate& gt = g.L.gates[gi];
      const int z = gt.from_zone;
      g.zone = z;
      g.phase = PH_FIGHT;
      for (int x = gt.x0; x <= gt.x1; ++x) {
        // the zone's cell in front of the gate
        int fz = -1;
        if (cell_zone(&g.L, x, gt.z1 + 1) == z) fz = gt.z1 + 1;
        else if (cell_zone(&g.L, x, gt.z0 - 1) == z) fz = gt.z0 - 1;
        if (fz < 0 || g.L.cell[fz][x] == C_WATER || g.L.cell[fz][x] == C_PIT) continue;
        for (int k = 0; k < 3; ++k) {
          put(0, x, fz);
          const Vec3 t = cell_center(&g.L, x + (k - 1) * 2, fz + (fz > gt.z1 ? -3 : 3));
          char w2[200];
          if (!run_at(0, t.x, t.z, 150, k, w2, sizeof(w2))) {
            bad++;
            if (!why[0]) snprintf(why, sizeof(why), "cancello %d: %.160s", gi, w2);
          }
          tried++;
        }
      }
    }
    snprintf(buf, sizeof(buf), "%s: salti contro i cancelli chiusi (%d casi)%s%s", maps_name(m), tried, bad ? ": " : "", why);
    EXPECT(bad == 0, buf);
    // c) towards the water from every bank, jumping
    fresh(m, 1);
    bad = 0;
    tried = 0;
    why[0] = 0;
    for (int cz = 1; cz + 1 < g.L.H && tried < 60; ++cz)
      for (int cx = 1; cx + 1 < g.L.W && tried < 60; ++cx) {
        if (g.L.cell[cz][cx] != C_WATER) continue;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int bx = cx + D[d][0], bz = cz + D[d][1];
          const int c = cell_type(&g.L, bx, bz);
          if (c != C_FLOOR && c != C_PATH && c != C_GRASS && c != C_BUSH) continue;
          if ((cx * 7 + cz * 3 + d) % 3) continue;     // one bank in three is enough
          const int z = g.L.zone[bz][bx];
          g.zone = z;
          g.phase = PH_FIGHT;
          put(0, bx, bz);
          const Vec3 t = cell_center(&g.L, cx - 2 * D[d][0], cz - 2 * D[d][1]);
          char w2[200];
          if (!run_at(0, t.x, t.z, 100, (cx + cz) % 3, w2, sizeof(w2))) {
            bad++;
            if (!why[0]) snprintf(why, sizeof(why), "riva %d,%d: %.160s", bx, bz, w2);
          }
          tried++;
        }
      }
    snprintf(buf, sizeof(buf), "%s: salti verso l'acqua dalle rive (%d casi)%s%s", maps_name(m), tried, bad ? ": " : "", why);
    EXPECT(bad == 0, buf);
  }
}

// --- 5) the maps of the Moon -----------------------------------------------------------------------

// A cell where whoever walks stands at ground level: no wall, rock, crevasse, den, water, nor a block,
// a crate, a platform or a low wall to climb (the grid of the monsters' paths and of the bots).
static bool ground_free(const Level* L, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < L->W && cz < L->H && !level_blocks(L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
}

// Walking distances (cells, 4 neighbours) at ground level inside zone z from (sx, sz); -1 where it
// does not get.
// (0.9) cool: never on lava, acid or crust (the walk of Venus without getting burnt).
static int g_walk[LV_MAX_H][LV_MAX_W];
static void walk_from(const Level* L, int z, int sx, int sz, bool cool = false) {
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int y = 0; y < L->H; ++y)
    for (int x = 0; x < L->W; ++x) g_walk[y][x] = -1;
  if (!ground_free(L, sx, sz) || (cool && cell_hot(L->cell[sz][sx]))) return;
  int qn = 0, qh = 0;
  g_walk[sz][sx] = 0;
  q[qn][0] = (int16_t)sx;
  q[qn][1] = (int16_t)sz;
  qn++;
  while (qh < qn) {
    const int x = q[qh][0], y = q[qh][1];
    qh++;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int d = 0; d < 4; ++d) {
      const int nx = x + D[d][0], ny = y + D[d][1];
      if (!ground_free(L, nx, ny) || L->zone[ny][nx] != z || g_walk[ny][nx] >= 0 || (cool && cell_hot(L->cell[ny][nx]))) continue;
      g_walk[ny][nx] = g_walk[y][x] + 1;
      q[qn][0] = (int16_t)nx;
      q[qn][1] = (int16_t)ny;
      qn++;
    }
  }
}

static bool near_walked(const Level* L, int cx, int cz) {   // a cell next to one reached on foot
  static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  for (int d = 0; d < 4; ++d) {
    const int x = cx + D[d][0], z = cz + D[d][1];
    if (x >= 0 && z >= 0 && x < L->W && z < L->H && g_walk[z][x] >= 0) return true;
  }
  return false;
}

// On a platform: one of its cells is next to the ground reached on foot (one jumps up from there).
static bool plat_reached(const Level* L, int cx, int cz) {
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  memset(seen, 0, sizeof(seen));
  int qn = 0, qh = 0;
  seen[cz][cx] = 1;
  q[qn][0] = (int16_t)cx;
  q[qn][1] = (int16_t)cz;
  qn++;
  while (qh < qn) {
    const int x = q[qh][0], y = q[qh][1];
    qh++;
    if (near_walked(L, x, y)) return true;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int d = 0; d < 4; ++d) {
      const int nx = x + D[d][0], ny = y + D[d][1];
      if (nx < 0 || ny < 0 || nx >= L->W || ny >= L->H || seen[ny][nx] || L->cell[ny][nx] != C_PLATFORM) continue;
      seen[ny][nx] = 1;
      q[qn][0] = (int16_t)nx;
      q[qn][1] = (int16_t)ny;
      qn++;
    }
  }
  return false;
}

// Groups of cells of type t that touch by a side: the group of each cell (-1: none), how many.
static int g_grp[LV_MAX_H][LV_MAX_W];
static int groups_of(const Level* L, int t) {
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int y = 0; y < L->H; ++y)
    for (int x = 0; x < L->W; ++x) g_grp[y][x] = -1;
  int n = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != t || g_grp[cz][cx] >= 0) continue;
      int qn = 0, qh = 0;
      g_grp[cz][cx] = n;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], y = q[qh][1];
        qh++;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], ny = y + D[d][1];
          if (nx < 0 || ny < 0 || nx >= L->W || ny >= L->H || L->cell[ny][nx] != t || g_grp[ny][nx] >= 0) continue;
          g_grp[ny][nx] = n;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)ny;
          qn++;
        }
      }
      n++;
    }
  return n;
}

// The free-standing wall blocks of at least w x w cells (the set pieces of the styles: the probe, the
// telescope): how many, and the first one's rectangle.
static int big_blocks(const Level* L, int w, int* bx, int* bz, int* bw, int* bh) {
  int n = 0;
  for (int cz = 1; cz + w < L->H; ++cz)
    for (int cx = 1; cx + w < L->W; ++cx) {
      bool full = true;
      for (int y = cz; y < cz + w && full; ++y)
        for (int x = cx; x < cx + w && full; ++x) full = L->cell[y][x] == C_WALL;
      if (!full || L->cell[cz - 1][cx] == C_WALL || L->cell[cz][cx - 1] == C_WALL) continue;   // its north-west corner only
      int ww = w, hh = w;
      while (cx + ww < L->W && L->cell[cz][cx + ww] == C_WALL) ww++;
      while (cz + hh < L->H && L->cell[cz + hh][cx] == C_WALL) hh++;
      bool apart = true;                       // no other wall around it
      for (int y = cz - 1; y <= cz + hh && apart; ++y)
        for (int x = cx - 1; x <= cx + ww && apart; ++x)
          if (y < cz || y >= cz + hh || x < cx || x >= cx + ww) apart = L->cell[y][x] != C_WALL;
      if (!apart) continue;
      if (n == 0) { *bx = cx; *bz = cz; *bw = ww; *bh = hh; }
      n++;
    }
  return n;
}

TEST_CASE("5) le mappe della Luna: a piedi, crepacci, tane, giganti, compiti, triangoli") {
  char buf[600];
  int moon = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_LUNA) continue;
    moon++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    // Dry: no water on the Moon (the pits are crevasses), and dens only in the arena of the worm.
    int water = 0;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d caselle), tane V %d (%s)", id, water, L.ndens, arena ? "arena: 6" : "solo nell'arena");
    EXPECT(water == 0 && (arena ? L.ndens == 6 : L.ndens == 0), buf);
    // Every zone at ground level: all its free ground in one piece reached from where the players come
    // in, with the exit gate, the spawn points, the items and the capsule; at least five spawn points,
    // on both halves of the zone and away from the players' entrance.
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cut = 0, fx = -1, fz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z || !ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0) { if (!cut) { fx = cx; fz = cz; } cut++; }
        }
      bool gate = zd.exit_gate < 0;
      if (zd.exit_gate >= 0) {
        const Gate& gt = L.gates[zd.exit_gate];
        for (int y = gt.z0; y <= gt.z1; ++y)
          for (int x = gt.x0; x <= gt.x1; ++x) gate |= near_walked(&L, x, y);
      }
      int spawn_ok = 0, west = 0, east = 0, near_start = 0;
      const float mid = 0.5f * (zd.wx0 + zd.wx1);
      for (int k = 0; k < zd.nspawn; ++k) {
        const int x = zd.spawn[k][0], y = zd.spawn[k][1];
        spawn_ok += g_walk[y][x] >= 0;
        const Vec3 c = cell_center(&L, x, y);
        (c.x < mid ? west : east)++;
        for (int p = 0; p < 4; ++p) near_start += dist2d(c, zd.start[p]) < 6.0f;
      }
      int items_ok = 0, items = 0;
      for (int it = 0; it < L.nitems; ++it) {
        const MapItem& mi = L.items[it];
        if (mi.zone != z) continue;
        items++;
        items_ok += g_walk[mi.cz][mi.cx] >= 0 || near_walked(&L, mi.cx, mi.cz) || (L.cell[mi.cz][mi.cx] == C_PLATFORM && plat_reached(&L, mi.cx, mi.cz));
      }
      bool capsule = true;
      if (L.capsule_dyn >= 0 && L.dyn[L.capsule_dyn].zone == z) capsule = near_walked(&L, L.dyn[L.capsule_dyn].cx, L.dyn[L.capsule_dyn].cz);
      snprintf(buf, sizeof(buf), "%s, zona %d: %d caselle a terra tutte raggiunte a piedi (staccate %d, la prima %d,%d), cancello d'uscita %s, "
               "%d punti m raggiunti su %d (ovest %d, est %d, vicini all'entrata %d), oggetti %d su %d, capsula %s", id, z + 1, ground, cut, fx, fz,
               gate ? "si" : "NO", spawn_ok, zd.nspawn, west, east, near_start, items_ok, items, capsule ? "si" : "NO");
      EXPECT(cut == 0 && gate && spawn_ok == zd.nspawn && zd.nspawn >= 5 && west > 0 && east > 0 && near_start == 0 && items_ok == items && capsule &&
                 (arena || zd.nwaves >= 2),
             buf);
    }
    // Crevasses: walking round each one never leaves its zone (every cell on its lip is reached on foot)
    // and each one is worth a jump: from a cell of its lip one of the other side within 5 m is at least
    // 4 m further on foot.
    const int ng = groups_of(&L, C_PIT);
    int round_ok = 0, worth = 0;
    char why[200] = "";
    for (int gi = 0; gi < ng; ++gi) {
      int rim[256][2], nr = 0, zone = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (g_grp[cz][cx] != gi) continue;
          zone = L.zone[cz][cx];
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int x = cx + D[d][0], y = cz + D[d][1];
            if (!ground_free(&L, x, y) || nr >= 256) continue;
            bool dup = false;
            for (int r = 0; r < nr; ++r) dup |= rim[r][0] == x && rim[r][1] == y;
            if (!dup) { rim[nr][0] = x; rim[nr][1] = y; nr++; }
          }
        }
      if (nr == 0) {
        if (!why[0]) snprintf(why, sizeof(why), ": un crepaccio senza orlo a terra");
        continue;
      }
      walk_from(&L, zone, rim[0][0], rim[0][1]);
      bool all = true;
      for (int r = 0; r < nr; ++r) all &= g_walk[rim[r][1]][rim[r][0]] >= 0;
      round_ok += all;
      bool w = false;
      for (int a = 0; a < nr && !w; ++a) {
        walk_from(&L, zone, rim[a][0], rim[a][1]);
        for (int b = 0; b < nr && !w; ++b) {
          const float dx = (float)(rim[b][0] - rim[a][0]), dz = (float)(rim[b][1] - rim[a][1]), d = sqrtf(dx * dx + dz * dz);
          w = d <= 5.0f && (float)g_walk[rim[b][1]][rim[b][0]] >= d + 4.0f;
        }
      }
      worth += w;
      if ((!all || !w) && !why[0]) snprintf(why, sizeof(why), ": il crepaccio della casella %d,%d %s", rim[0][0], rim[0][1], all ? "non vale un salto" : "non si gira");
    }
    snprintf(buf, sizeof(buf), "%s: %d crepacci, %d si girano a piedi, %d valgono un salto%s", id, ng, round_ok, worth, why);
    EXPECT(round_ok == ng && worth == ng && (arena || ng >= 3), buf);
    // The giant of the last zone: the loader's check redone with 5 cm more of radius (room to spare).
    if (L.miniboss >= 0 && !MONS[L.miniboss].flying) {
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
    }
    // The arena: six dens all around the middle (never more than 100 degrees between two of them), each
    // with free ground all around it (room to dodge), none near the heroes' start.
    if (arena) {
      const ZoneDef& zd = L.zones[0];
      const float cx0 = 0.5f * (zd.wx0 + zd.wx1), cz0 = 0.5f * (zd.wz0 + zd.wz1);
      float ang[LV_MAX_DENS];
      for (int d = 0; d < L.ndens; ++d) ang[d] = d_atan2(L.dens[d].c.z - cz0, L.dens[d].c.x - cx0);
      for (int a = 0; a < L.ndens; ++a)
        for (int b = a + 1; b < L.ndens; ++b)
          if (ang[b] < ang[a]) { const float t = ang[a]; ang[a] = ang[b]; ang[b] = t; }
      float gap = 0.0f;
      for (int d = 0; d < L.ndens; ++d) gap = fmaxf(gap, d + 1 < L.ndens ? ang[d + 1] - ang[d] : ang[0] + D_TWO_PI - ang[d]);
      int ringed = 0, far = 0;
      for (int d = 0; d < L.ndens; ++d) {
        bool ring = true;
        for (int cz = 0; cz < L.H; ++cz)
          for (int cx = 0; cx < L.W; ++cx) {
            if (L.cell[cz][cx] != C_DEN) continue;
            const Vec3 c = cell_center(&L, cx, cz);
            if (dist2d(c, L.dens[d].c) > 1.6f) continue;
            for (int k = 0; k < 9; ++k) {
              const int x = cx + k % 3 - 1, y = cz + k / 3 - 1;
              if (L.cell[y][x] != C_DEN) ring &= ground_free(&L, x, y) && L.cell[y][x] != C_BREAK;
            }
          }
        ringed += ring;
        float nearest = 1e9f;
        for (int p = 0; p < 4; ++p) nearest = fminf(nearest, dist2d(L.dens[d].c, zd.start[p]));
        far += nearest > 5.0f;
      }
      snprintf(buf, sizeof(buf), "%s: %d tane tutto attorno al centro (al massimo %.0f gradi tra due), libere attorno %d, lontane dalla partenza %d", id,
               L.ndens, (double)(gap * 180.0f / D_PI), ringed, far);
      EXPECT(L.ndens == 6 && gap <= 100.0f * D_PI / 180.0f && ringed == L.ndens && far == L.ndens, buf);
      // The cover does not trap: no cell of free ground with fewer than two free sides (a dead end
      // where the worm's slam or its eruption would corner a hero).
      int cornered = 0, kx = -1, kz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          const int sides = ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1);
          if (sides < 2) { if (!cornered) { kx = cx; kz = cz; } cornered++; }
        }
      snprintf(buf, sizeof(buf), "%s: nessun vicolo cieco tra i ripari (%d, il primo %d,%d)", id, cornered, kx, kz);
      EXPECT(cornered == 0, buf);
    } else {
      // What the design of each map relies on: the task of zone 2.
      const ZoneDef& zd = L.zones[1];
      if (zd.task == TASK_ABBATTI) {   // antennas far apart: the team must move
        float closest = 1e9f;
        for (int a = 0; a < zd.ntargets; ++a)
          for (int b = a + 1; b < zd.ntargets; ++b)
            closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                            cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
        snprintf(buf, sizeof(buf), "%s: %d antenne, le due piu' vicine a %.1f m (almeno 12)", id, zd.ntargets, (double)closest);
        EXPECT(zd.ntargets == 3 && closest >= 12.0f, buf);
      }
      if (zd.task == TASK_RESISTI) {   // the mesa: one walks up to it only from its walkways (2 to 6 cells)
        const int np = groups_of(&L, C_PLATFORM);
        int best = -1, bn = 0;
        for (int gi = 0; gi < np; ++gi) {
          int n = 0;
          for (int cz = zd.z0; cz <= zd.z1; ++cz)
            for (int cx = zd.x0; cx <= zd.x1; ++cx) n += g_grp[cz][cx] == gi;
          if (n > bn) { bn = n; best = gi; }
        }
        int approach = 0, pits = 0;
        for (int cz = zd.z0; cz <= zd.z1; ++cz)
          for (int cx = zd.x0; cx <= zd.x1; ++cx) {
            if (g_grp[cz][cx] == best || L.zone[cz][cx] != 1) continue;
            bool touch = false;
            static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            for (int d = 0; d < 4; ++d) touch |= g_grp[cz + D[d][1]][cx + D[d][0]] == best;
            if (!touch) continue;
            approach += ground_free(&L, cx, cz);
            pits += L.cell[cz][cx] == C_PIT;
          }
        snprintf(buf, sizeof(buf), "%s: la mesa (%d caselle) si raggiunge a piedi da %d caselle, il resto del bordo sul crepaccio (%d)", id, bn, approach, pits);
        EXPECT(bn >= 16 && approach >= 2 && approach <= 6 && pits > 2 * approach, buf);
      }
      if (zd.task == TASK_SCORTA) {    // beside the rover's track there is always room to walk
        int free_side = 0;
        for (int k = 0; k < zd.ntrack; ++k) {
          const int x = zd.track[k][0], z = zd.track[k][1];
          const int k1 = k + 1 < zd.ntrack ? k + 1 : k - 1;
          const int dx = zd.track[k1][0] - x, dz = zd.track[k1][1] - z;
          const bool a = ground_free(&L, x - dz, z + dx), b = ground_free(&L, x + dz, z - dx);
          free_side += a || b;
        }
        int bx = 0, bz = 0, bw = 0, bh = 0;
        const int nb = big_blocks(&L, 3, &bx, &bz, &bw, &bh);
        const int ex = zd.track[zd.ntrack - 1][0], ez = zd.track[zd.ntrack - 1][1];
        const int gx = ex < bx ? bx - ex : (ex >= bx + bw ? ex - (bx + bw - 1) : 0), gz = ez < bz ? bz - ez : (ez >= bz + bh ? ez - (bz + bh - 1) : 0);
        snprintf(buf, sizeof(buf), "%s: accanto al tracciato del rover c'e' posto in %d caselle su %d; l'osservatorio (%d blocchi 3x3) a %d caselle dalla fine",
                 id, free_side, zd.ntrack, nb, gx > gz ? gx : gz);
        EXPECT(free_side == zd.ntrack && nb == 1 && (gx > gz ? gx : gz) <= 4, buf);
      }
      if (L.style == STYLE_TRANQUILLITA) {   // the old probe with its flag and its instruments
        int bx = 0, bz = 0, bw = 0, bh = 0;
        const int nb = big_blocks(&L, 3, &bx, &bz, &bw, &bh);
        int rocks = 0;
        for (int cz = bz - 4; cz < bz + bh + 4; ++cz)
          for (int cx = bx - 4; cx < bx + bw + 4; ++cx) rocks += cz >= 0 && cx >= 0 && cz < L.H && cx < L.W && L.cell[cz][cx] == C_ROCK;
        snprintf(buf, sizeof(buf), "%s: la vecchia sonda (%d blocchi 3x3) con la bandiera e gli strumenti (%d massi entro 4 caselle)", id, nb, rocks);
        EXPECT(nb == 1 && rocks >= 2, buf);
      }
    }
    // Static geometry of the map in its style: within the budget (docs/LAVORARE.md).
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (tra 18.000 e 27.000), paesaggio lontano %ld, vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 18000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(moon == 4, "quattro mappe della Luna");
}

// The cells in the lee of a windbreak for a storm blowing towards the step (dx, dz) of the grid: the rule of
// storm.cpp (up to STORM_LEE cells downwind of whatever stands at least 1 m high), among the cells of zone
// `zone` where whoever walks is at ground level: how many, and (far) how far from the nearest of them the
// cell of the zone that is farthest from any is (metres between the centres; 99 with none).
static int lee_cells(const Level* L, int zone, int dx, int dz, float* far = 0) {
  static int16_t lee[LV_MAX_W * LV_MAX_H][2];
  int n = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != zone || !ground_free(L, cx, cz)) continue;
      bool in = false;
      for (int s = 1; s <= STORM_LEE && !in; ++s) {
        const int x = cx - dx * s, z = cz - dz * s;
        in = x >= 0 && z >= 0 && x < L->W && z < L->H && level_solid_top(L, x, z) >= CRATE_H - 0.01f;
      }
      if (!in) continue;
      lee[n][0] = (int16_t)cx;
      lee[n][1] = (int16_t)cz;
      n++;
    }
  if (far) {
    float worst = 0.0f;
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) {
        if (L->zone[cz][cx] != zone || !ground_free(L, cx, cz)) continue;
        float best = 99.0f * 99.0f;
        for (int k = 0; k < n; ++k) {
          const float ddx = (float)(lee[k][0] - cx), ddz = (float)(lee[k][1] - cz);
          best = fminf(best, ddx * ddx + ddz * ddz);
        }
        worst = fmaxf(worst, sqrtf(best));
      }
    *far = worst;
  }
  return n;
}

// The side of the largest square of free ground (whoever walks is at ground level on all of it) in zone z.
static int open_square(const Level* L, int z) {
  static int side[LV_MAX_H][LV_MAX_W];
  int best = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      side[cz][cx] = 0;
      if (L->zone[cz][cx] != z || !ground_free(L, cx, cz)) continue;
      const int a = cz > 0 ? side[cz - 1][cx] : 0, b = cx > 0 ? side[cz][cx - 1] : 0, c = cz > 0 && cx > 0 ? side[cz - 1][cx - 1] : 0;
      side[cz][cx] = 1 + (a < b ? (a < c ? a : c) : (b < c ? b : c));
      best = side[cz][cx] > best ? side[cz][cx] : best;
    }
  return best;
}

// A rock bridge over a ravine: a cell of free ground with a ravine within 3 cells on both sides, along its
// row or along its column.
static bool bridge_cell(const Level* L, int cx, int cz) {
  if (!ground_free(L, cx, cz)) return false;
  for (int axis = 0; axis < 2; ++axis) {
    bool lo = false, hi = false;
    for (int s = 1; s <= 3; ++s) {
      lo |= cell_type(L, cx - (axis ? 0 : s), cz - (axis ? s : 0)) == C_PIT;
      hi |= cell_type(L, cx + (axis ? 0 : s), cz + (axis ? s : 0)) == C_PIT;
    }
    if (lo && hi) return true;
  }
  return false;
}

// Zone z of a canyon without its bridges: in how many pieces of at least 20 cells its free ground falls
// apart (1: the ravines do not cut it), and how many bridges (groups of bridge cells that touch) it has.
static int without_bridges(const Level* L, int z, int* bridges) {
  static int8_t mark[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) mark[cz][cx] = L->zone[cz][cx] == z && ground_free(L, cx, cz) ? (bridge_cell(L, cx, cz) ? 2 : 1) : 0;
  int pieces = 0;
  *bridges = 0;
  for (int want = 1; want <= 2; ++want)
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) {
        if (mark[cz][cx] != want) continue;
        int qn = 0, qh = 0;
        mark[cz][cx] = -1;
        q[qn][0] = (int16_t)cx;
        q[qn][1] = (int16_t)cz;
        qn++;
        while (qh < qn) {
          const int x = q[qh][0], y = q[qh][1];
          qh++;
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int nx = x + D[d][0], ny = y + D[d][1];
            if (nx < 0 || ny < 0 || nx >= L->W || ny >= L->H || mark[ny][nx] != want) continue;
            mark[ny][nx] = -1;
            q[qn][0] = (int16_t)nx;
            q[qn][1] = (int16_t)ny;
            qn++;
          }
        }
        if (want == 1) pieces += qn >= 20;
        else ++*bridges;
      }
  return pieces;
}

// The numbers of the "tempesta:" line of a map's text, as written (every, length; "no": 0 0); false if the
// map has none.
static bool storm_line(const char* text, int* every, int* len) {
  const char* p = strstr(text, "\ntempesta:");
  if (!p) return false;
  p += 10;
  while (*p == ' ') p++;
  if (!strncmp(p, "no", 2)) {
    *every = *len = 0;
    return true;
  }
  return sscanf(p, "%d %d", every, len) == 2;
}

TEST_CASE("6) le mappe di Marte: a piedi, burroni, giganti, compiti, tempeste e ripari, triangoli") {
  char buf[600];
  int mars = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_MARTE) continue;
    mars++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    // Dry: no water on Mars (the pits are ravines of red dust), no dens. The storms are written in the three
    // maps ("tempesta: 40 8": one every 35-45 s, the wind for 8) and read as they are written; none in the
    // caldera of the arena (no line: those of its style, none).
    int water = 0, every = -1, len = -1;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const bool line = storm_line(MAP_TEXTS[i].text, &every, &len);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d caselle) ne' tane (%d); riga \"tempesta:\" %s (%d %d), tempeste ogni %d s per %d", id,
             water, L.ndens, line ? "si'" : "no", every, len, L.storm_every, L.storm_len);
    EXPECT(water == 0 && L.ndens == 0 && !map_style(L.style).pit_water &&
               (arena ? !line && L.storm_every == 0 : line && every == 40 && len == 8 && L.storm_every == every && L.storm_len == len),
           buf);
    // Every zone at ground level: all its free ground in one piece reached from where the players come
    // in, with the exit gate, the spawn points (at least five, on both halves of the zone, away from the
    // entrance), the items and the capsule; no corridors (at least 78% of the zone is free ground).
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, fx = -1, fz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0) { if (!cut) { fx = cx; fz = cz; } cut++; }
        }
      bool gate = zd.exit_gate < 0;
      if (zd.exit_gate >= 0) {
        const Gate& gt = L.gates[zd.exit_gate];
        for (int y = gt.z0; y <= gt.z1; ++y)
          for (int x = gt.x0; x <= gt.x1; ++x) gate |= near_walked(&L, x, y);
      }
      int spawn_ok = 0, west = 0, east = 0, near_start = 0;
      const float mid = 0.5f * (zd.wx0 + zd.wx1);
      for (int k = 0; k < zd.nspawn; ++k) {
        const int x = zd.spawn[k][0], y = zd.spawn[k][1];
        spawn_ok += g_walk[y][x] >= 0;
        const Vec3 c = cell_center(&L, x, y);
        (c.x < mid ? west : east)++;
        for (int p = 0; p < 4; ++p) near_start += dist2d(c, zd.start[p]) < 6.0f;
      }
      int items_ok = 0, items = 0;
      for (int it = 0; it < L.nitems; ++it) {
        const MapItem& mi = L.items[it];
        if (mi.zone != z) continue;
        items++;
        items_ok += g_walk[mi.cz][mi.cx] >= 0 || near_walked(&L, mi.cx, mi.cz) ||
                    (L.cell[mi.cz][mi.cx] == C_PLATFORM && plat_reached(&L, mi.cx, mi.cz));
      }
      bool capsule = true;
      if (L.capsule_dyn >= 0 && L.dyn[L.capsule_dyn].zone == z) capsule = near_walked(&L, L.dyn[L.capsule_dyn].cx, L.dyn[L.capsule_dyn].cz);
      snprintf(buf, sizeof(buf), "%s, zona %d: %d caselle a terra su %d tutte raggiunte a piedi (staccate %d, la prima %d,%d), "
               "cancello d'uscita %s, %d punti m raggiunti su %d (ovest %d, est %d, vicini all'entrata %d), oggetti %d su %d, capsula %s",
               id, z + 1, ground, cells, cut, fx, fz, gate ? "si" : "NO", spawn_ok, zd.nspawn, west, east, near_start, items_ok, items,
               capsule ? "si" : "NO");
      EXPECT(cut == 0 && gate && spawn_ok == zd.nspawn && zd.nspawn >= 5 && west > 0 && east > 0 && near_start == 0 && items_ok == items &&
                 capsule && (arena || zd.nwaves >= 2) && (float)ground >= 0.78f * (float)cells,
             buf);
      if (arena) continue;
      // Shelter from the storms: for each of the eight directions of the wind, cells in the lee of a windbreak
      // (rocks, walls, blocks...) spread over the zone: from wherever one is, the nearest within 7 m.
      int least = 1 << 30;
      float worst = 0.0f;
      static const int STEP[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };
      for (int d = 0; d < 8; ++d) {
        float far = 0.0f;
        const int n = lee_cells(&L, z, STEP[d][0], STEP[d][1], &far);
        least = n < least ? n : least;
        worst = fmaxf(worst, far);
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: al riparo dal vento, per ogni direzione, almeno %d caselle; il riparo piu' vicino al piu' "
               "a %.1f m (al piu' 7)", id, z + 1, least, (double)worst);
      EXPECT(least >= 15 && worst <= 7.0f, buf);
    }
    // Ravines: walking round each one never leaves its zone.
    const int ng = groups_of(&L, C_PIT);
    int round_ok = 0;
    for (int gi = 0; gi < ng; ++gi) {
      int rim[256][2], nr = 0, zone = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (g_grp[cz][cx] != gi) continue;
          zone = L.zone[cz][cx];
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int x = cx + D[d][0], y = cz + D[d][1];
            if (!ground_free(&L, x, y) || nr >= 256) continue;
            bool dup = false;
            for (int r = 0; r < nr; ++r) dup |= rim[r][0] == x && rim[r][1] == y;
            if (!dup) { rim[nr][0] = x; rim[nr][1] = y; nr++; }
          }
        }
      if (nr == 0) continue;
      walk_from(&L, zone, rim[0][0], rim[0][1]);
      bool all = true;
      for (int r = 0; r < nr; ++r) all &= g_walk[rim[r][1]][rim[r][0]] >= 0;
      round_ok += all;
    }
    snprintf(buf, sizeof(buf), "%s: %d burroni, %d si girano a piedi", id, ng, round_ok);
    EXPECT(round_ok == ng && (arena || ng >= 3), buf);
    // The giant of the last zone: the loader's check redone with 5 cm more of radius (room to spare).
    if (L.miniboss >= 0 && !MONS[L.miniboss].flying) {
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona",
               id, (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
    }
    // The tasks and the mini-bosses of the contract: the nests on Le Dune Rosse, the countdown in the Valles
    // Marineris, the probe at the North Pole; the dust devil, the giant spider, the armoured rover.
    if (!arena) {
      static const int TASK[3] = { TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };
      static const int MINI[3] = { MO_DIAVOLETTO, MO_RAGNO, MO_ROVER };
      const int k = mars - 1;
      snprintf(buf, sizeof(buf), "%s: compito della zona 2 %d, mini-boss %s", id, L.zones[1].task,
               L.miniboss >= 0 ? MONS[L.miniboss].word : "nessuno");
      EXPECT(k < 3 && L.zones[1].task == TASK[k] && L.miniboss == MINI[k], buf);
    }
    // What the design of each map relies on.
    if (L.style == STYLE_DUNE) {
      // the nests far apart (the team must move), the old lander (one block of 3 x 3), the plain of the dust
      // devil wide open (its pull must be felt: at least 9 x 9 of free ground in one piece)
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int nb = big_blocks(&L, 3, &bx, &bz, &bw, &bh), open = open_square(&L, L.nzones - 1);
      snprintf(buf, sizeof(buf), "%s: %d nidi, i due piu' vicini a %.1f m (almeno 12); la vecchia sonda (%d blocchi 3x3); nella zona del "
               "diavolo di polvere un quadrato libero di %d x %d (almeno 9)", id, zd.ntargets, (double)closest, nb, open, open);
      EXPECT(zd.ntargets == 3 && closest >= 12.0f && nb == 1 && open >= 9, buf);
    }
    if (L.style == STYLE_CANYON) {
      // the ravines cut the canyon and only the rock bridges cross them: without its bridges zone 1 falls in
      // two pieces, zone 2 (where one holds out) in three, with at least four bridges; in its 60 seconds a
      // whole storm always comes (at most every + 5 s of wait, 3 of announcement, the wind)
      int b1 = 0, b2 = 0;
      const int p1 = without_bridges(&L, 0, &b1), p2 = without_bridges(&L, 1, &b2);
      snprintf(buf, sizeof(buf), "%s: senza i ponti di roccia la zona 1 si divide in %d pezzi (ponti %d), la zona 2 in %d (ponti %d); "
               "in %d secondi una tempesta intera (al piu' %d s di attesa, 3 di annuncio, %d di vento)", id, p1, b1, p2, b2,
               L.zones[1].task_secs, L.storm_every + 5, L.storm_len);
      EXPECT(p1 >= 2 && b1 >= 2 && p2 >= 3 && b2 >= 4 && L.zones[1].task_secs >= L.storm_every + 5 + 3 + L.storm_len, buf);
    }
    if (L.style == STYLE_POLO) {
      // beside the probe's rails there is always room to walk and no crevasse within 2 cells; the great dome
      // of the base (one block of 3 x 3) at the end of the rails, with its gear around it
      const ZoneDef& zd = L.zones[1];
      int free_side = 0, crack = 0;
      for (int k = 0; k < zd.ntrack; ++k) {
        const int x = zd.track[k][0], z = zd.track[k][1];
        const int k1 = k + 1 < zd.ntrack ? k + 1 : k - 1;
        const int dx = zd.track[k1][0] - x, dz = zd.track[k1][1] - z;
        free_side += ground_free(&L, x - dz, z + dx) || ground_free(&L, x + dz, z - dx);
        for (int y = z - 2; y <= z + 2; ++y)
          for (int xx = x - 2; xx <= x + 2; ++xx) crack += cell_type(&L, xx, y) == C_PIT;
      }
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int nb = big_blocks(&L, 3, &bx, &bz, &bw, &bh);
      const int ex = zd.track[zd.ntrack - 1][0], ez = zd.track[zd.ntrack - 1][1];
      const int gx = ex < bx ? bx - ex : (ex >= bx + bw ? ex - (bx + bw - 1) : 0);
      const int gz = ez < bz ? bz - ez : (ez >= bz + bh ? ez - (bz + bh - 1) : 0);
      int gear = 0;
      for (int cz = bz - 4; cz < bz + bh + 4; ++cz)
        for (int cx = bx - 4; cx < bx + bw + 4; ++cx) gear += cell_type(&L, cx, cz) == C_ROCK;
      snprintf(buf, sizeof(buf), "%s: accanto ai binari della sonda c'e' posto in %d caselle su %d, crepe vicine %d; la cupola della base "
               "(%d blocchi 3x3) a %d caselle dalla fine, con %d antenne e pannelli attorno", id, free_side, zd.ntrack, crack, nb,
               gx > gz ? gx : gz, gear);
      EXPECT(free_side == zd.ntrack && crack == 0 && nb == 1 && (gx > gz ? gx : gz) <= 4 && gear >= 2, buf);
    }
    if (arena) {
      // Phobos (the moon that starts down) where B is, with room around it; a few covers, each one with the
      // way round it free: no cell of free ground with fewer than two free sides (no dead end)
      const float fobos = BOSSES[BOSS_FOBOS_DEIMOS].r;
      const bool room = level_fits(&L, 0, L.boss_pos.x, L.boss_pos.z, fobos + 0.3f);
      int cornered = 0, kx = -1, kz = -1, covers = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          const bool inner =
              L.cell[cz][cx] == C_WALL && cell_zone(&L, cx - 1, cz) == 0 && cell_zone(&L, cx + 1, cz) + cell_zone(&L, cx, cz - 1) >= -1;
          covers += (L.zone[cz][cx] == 0 && !ground_free(&L, cx, cz) && L.cell[cz][cx] != C_PLATFORM) || inner;
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          const int sides =
              ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1);
          if (sides < 2) { if (!cornered) { kx = cx; kz = cz; } cornered++; }
        }
      snprintf(buf, sizeof(buf), "%s: l'arena di Fobos e Deimos (stile %d); Fobos (raggio %.1f) sta dove e' B con 30 cm in piu' %s; "
               "ripari %d (pochi: da 6 a 40), vicoli ciechi %d (il primo %d,%d)", id, L.style, (double)fobos, room ? "si'" : "NO", covers,
               cornered, kx, kz);
      EXPECT(L.boss == BOSS_FOBOS_DEIMOS && L.style == STYLE_OLIMPO && room && covers >= 6 && covers <= 40 && cornered == 0, buf);
    }
    // Static geometry of the map in its style: within the budget (docs/LAVORARE.md).
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (tra 18.000 e 27.000), paesaggio lontano %ld, vertici persi %d", id,
             tris, far_tris, mesh_overflow_count());
    EXPECT(tris >= 18000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(mars == 4, "quattro mappe di Marte");
}

// --- 7) the maps of Venus ------------------------------------------------------------------------------

// Free ground (ground_free) that does not burn: no lava, no acid, no crust (which burns while the lava rises).
static bool cool_ground(const Level* L, int cx, int cz) { return ground_free(L, cx, cz) && !cell_hot(L->cell[cz][cx]); }

// The numbers of the "piena:" line of a map's text, as written (every, length; "no": 0 0); false if the map
// has none.
static bool flood_line(const char* text, int* every, int* len) {
  const char* p = strstr(text, "\npiena:");
  if (!p) return false;
  p += 7;
  while (*p == ' ') p++;
  if (!strncmp(p, "no", 2)) {
    *every = *len = 0;
    return true;
  }
  return sscanf(p, "%d %d", every, len) == 2;
}

// From (cx, cz), along a row or a column: 1 to 3 cells of lava, acid or crust, then the ground reached on foot
// (g_walk)? A jump.
static bool jump_to_walked(const Level* L, int cx, int cz) {
  static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  for (int d = 0; d < 4; ++d)
    for (int s = 1; s <= 4; ++s) {
      const int x = cx + D[d][0] * s, z = cz + D[d][1] * s;
      if (x < 0 || z < 0 || x >= L->W || z >= L->H) break;
      if (g_walk[z][x] >= 0) {
        if (s > 1) return true;
        break;
      }
      if (!cell_hot(L->cell[z][x])) break;
    }
  return false;
}

// The cool ground of zone z that the walk without getting burnt (g_walk) does not reach, in groups that touch
// by a side: how many groups are islands a jump away (a cell of theirs with jump_to_walked); the cells of the
// others in *cut (the first one in *fx, *fz).
static int islands_of(const Level* L, int z, int* cut, int* fx, int* fz) {
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  memset(seen, 0, sizeof(seen));
  int n = 0;
  *cut = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != z || seen[cz][cx] || g_walk[cz][cx] >= 0 || !cool_ground(L, cx, cz)) continue;
      int qn = 0, qh = 0;
      bool jump = false;
      seen[cz][cx] = 1;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], y = q[qh][1];
        qh++;
        jump |= jump_to_walked(L, x, y);
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], ny = y + D[d][1];
          if (nx < 0 || ny < 0 || nx >= L->W || ny >= L->H || L->zone[ny][nx] != z || seen[ny][nx] || g_walk[ny][nx] >= 0 ||
              !cool_ground(L, nx, ny))
            continue;
          seen[ny][nx] = 1;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)ny;
          qn++;
        }
      }
      if (jump) {
        n++;
      } else {
        if (!*cut) {
          *fx = cx;
          *fz = cz;
        }
        *cut += qn;
      }
    }
  return n;
}

// Zone z of the channel without its bridges: in how many pieces of at least 20 cells its cool ground falls apart (1:
// the lava does not cut it), and how many bridges it has (groups of cells of cool ground with lava within 3 cells on
// both sides along their row or their column).
static int without_lava_bridges(const Level* L, int z, int* bridges) {
  static int8_t mark[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      mark[cz][cx] = 0;
      if (L->zone[cz][cx] != z || !cool_ground(L, cx, cz)) continue;
      bool bridge = false;
      for (int axis = 0; axis < 2 && !bridge; ++axis) {
        bool lo = false, hi = false;
        for (int s = 1; s <= 3; ++s) {
          lo |= cell_type(L, cx - (axis ? 0 : s), cz - (axis ? s : 0)) == C_LAVA;
          hi |= cell_type(L, cx + (axis ? 0 : s), cz + (axis ? s : 0)) == C_LAVA;
        }
        bridge = lo && hi;
      }
      mark[cz][cx] = bridge ? 2 : 1;
    }
  int pieces = 0;
  *bridges = 0;
  for (int want = 1; want <= 2; ++want)
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) {
        if (mark[cz][cx] != want) continue;
        int qn = 0, qh = 0;
        mark[cz][cx] = -1;
        q[qn][0] = (int16_t)cx;
        q[qn][1] = (int16_t)cz;
        qn++;
        while (qh < qn) {
          const int x = q[qh][0], y = q[qh][1];
          qh++;
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int nx = x + D[d][0], ny = y + D[d][1];
            if (nx < 0 || ny < 0 || nx >= L->W || ny >= L->H || mark[ny][nx] != want) continue;
            mark[ny][nx] = -1;
            q[qn][0] = (int16_t)nx;
            q[qn][1] = (int16_t)ny;
            qn++;
          }
        }
        if (want == 1) pieces += qn >= 20;
        else ++*bridges;
      }
  return pieces;
}

// The biggest group of cells of type t (touching by a side) in zone z: how many cells.
static int biggest_group(const Level* L, int z, int t) {
  const int n = groups_of(L, t);
  int best = 0;
  for (int gi = 0; gi < n; ++gi) {
    int c = 0;
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) c += g_grp[cz][cx] == gi && L->zone[cz][cx] == z;
    best = c > best ? c : best;
  }
  return best;
}

// A cell of the lake where the dragon comes out: lava with ground one walks on beside it (not lava).
static bool lake_shore(const Level* L, int cx, int cz) {
  if (cell_type(L, cx, cz) != C_LAVA) return false;
  static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  for (int d = 0; d < 4; ++d) {
    const int x = cx + D[d][0], z = cz + D[d][1];
    if (ground_free(L, x, z) && L->cell[z][x] != C_LAVA) return true;
  }
  return false;
}

// (0.10) The cells in the shade of the sun of Mercury for light going towards the step (dx, dz): those in the lee of
// whatever stands at least 1 m high (the same rule as the storms: sun.cpp uses lee_cells of storm.cpp, SUN_SHADE ==
// STORM_LEE) and the cells of perpetual shade 'n' (without them with night false); how far from the nearest of them the
// farthest cell of the zone is (with day_only, the farthest cell that is not in perpetual shade).
static float shade_far(const Level* L, int zone, int dx, int dz, int* n, bool night = true, bool day_only = false) {
  static int16_t sh[LV_MAX_W * LV_MAX_H][2];
  *n = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != zone || !ground_free(L, cx, cz)) continue;
      bool in = night && level_night(L, cx, cz);
      for (int s = 1; s <= SUN_SHADE && !in; ++s) {
        const int x = cx - dx * s, z = cz - dz * s;
        in = x >= 0 && z >= 0 && x < L->W && z < L->H && level_solid_top(L, x, z) >= CRATE_H - 0.01f;
      }
      if (!in) continue;
      sh[*n][0] = (int16_t)cx;
      sh[*n][1] = (int16_t)cz;
      (*n)++;
    }
  float worst = 0.0f;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != zone || !ground_free(L, cx, cz) || (day_only && level_night(L, cx, cz))) continue;
      float best = 99.0f * 99.0f;
      for (int k = 0; k < *n; ++k) {
        const float ddx = (float)(sh[k][0] - cx), ddz = (float)(sh[k][1] - cz);
        best = fminf(best, ddx * ddx + ddz * ddz);
      }
      worst = fmaxf(worst, sqrtf(best));
    }
  return worst;
}

// The numbers of the "sole:" line of a map's text, as written (every, length; "no": 0 0); false if the map has none.
static bool sun_line(const char* text, int* every, int* len) {
  const char* p = strstr(text, "\nsole:");
  if (!p) return false;
  p += 6;
  while (*p == ' ') p++;
  if (!strncmp(p, "no", 2)) {
    *every = *len = 0;
    return true;
  }
  return sscanf(p, "%d %d", every, len) == 2;
}

// The biggest group of walls of zone z's rows that is not the border (cells of wall touching by a side, with at least
// one side on the ground of zone z): the long scarps of Le Rupi. How many cells, and how long it runs (the longest of its
// two sides, in cells).
static int scarp_of(const Level* L, int z, int* span) {
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  memset(seen, 0, sizeof(seen));
  const ZoneDef& zd = L->zones[z];
  int best = 0;
  *span = 0;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = 1; cx + 1 < L->W; ++cx) {
      if (L->cell[cz][cx] != C_WALL || seen[cz][cx]) continue;
      int qn = 0, qh = 0, x0 = cx, x1 = cx, z0 = cz, z1 = cz;
      bool faces = false;
      seen[cz][cx] = 1;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], y = q[qh][1];
        qh++;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], ny = y + D[d][1];
          if (nx < 1 || nx + 1 >= L->W || ny < zd.z0 || ny > zd.z1) continue;
          if (L->zone[ny][nx] == z && ground_free(L, nx, ny)) faces = true;
          if (L->cell[ny][nx] != C_WALL || seen[ny][nx]) continue;
          seen[ny][nx] = 1;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)ny;
          qn++;
          x0 = nx < x0 ? nx : x0;
          x1 = nx > x1 ? nx : x1;
          z0 = ny < z0 ? ny : z0;
          z1 = ny > z1 ? ny : z1;
        }
      }
      if (!faces || qn <= best) continue;
      best = qn;
      *span = (x1 - x0 > z1 - z0 ? x1 - x0 : z1 - z0) + 1;
    }
  return best;
}

TEST_CASE("6b) (0.10) le mappe di Mercurio: a piedi, crepe, giganti, compiti, il sole e l'ombra in ogni zona, l'ombra perenne, le guglie, "
          "triangoli") {
  char buf[700];
  int merc = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_MERCURIO) continue;
    merc++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    // The four maps of the contract, in order, each in its style.
    static const char* const ID[4] = { "mercurio1", "mercurio2", "mercurio3", "mercurio_boss" };
    static const char* const NAME[4] = { "Le Rupi", "Il Terminatore", "Le Cavità", "Caloris" };
    static const int STYLE[4] = { STYLE_RUPI, STYLE_TERMINATORE, STYLE_CAVITA, STYLE_CALORIS };
    const int k = merc - 1;
    snprintf(buf, sizeof(buf), "Mercurio, mappa %d: %s \"%.39s\" (stile %d)", merc, id, L.name, L.style);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3), buf);
    // Dry and cold underfoot: no water (the pits are cracks in the rock), no dens, no lava, no sand storms. The sun as the
    // "sole:" line says, written in the three maps as their style would have it (Le Rupi 40 8, Il Terminatore 30 8, where it
    // comes often, Le Cavita' 45 8) and read as it is written; none of its own in Caloris (the messenger calls it). The
    // perpetual shade on Il Terminatore (its night side) and in Le Cavita' (the crater of the drill), the spires only in
    // the arena.
    int water = 0, every = -1, len = -1;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const bool line = sun_line(MAP_TEXTS[i].text, &every, &len);
    const MapStyleDef& st = map_style(L.style);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d) ne' tane (%d) ne' lava (%d) ne' tempeste (%d); riga \"sole:\" %s (%d %d), stile %d %d: il sole "
             "ogni %d s per %d; %d caselle d'ombra perenne, %d guglie", id, water, L.ndens, L.hot_cells, L.storm_every, line ? "si'" : "no", every,
             len, st.sun_every, st.sun_len, L.sun_every, L.sun_len, L.night_cells, L.nspires);
    static const int EVERY[3] = { 40, 30, 45 };
    EXPECT(water == 0 && L.ndens == 0 && L.hot_cells == 0 && L.storm_every == 0 && L.flood_every == 0 && !st.pit_water && st.pit_guard &&
               (arena ? !line && L.sun_every == 0 && st.sun_every == 0
                      : line && every == EVERY[k] && len == 8 && every == st.sun_every && len == st.sun_len && L.sun_every == every &&
                            L.sun_len == len) &&
               (L.night_cells > 0) == (L.style == STYLE_TERMINATORE || L.style == STYLE_CAVITA) && (L.nspires >= 4) == arena &&
               (arena || L.nspires == 0),
           buf);
    // Every zone on foot from where the players come in (as on Mars and Venus): all its free ground in one piece, with
    // the exit gate, the spawn points (at least five, on both halves of the zone, away from the entrance), the items, the
    // capsule, the targets of the task and the whole track of the drill with a free side all along it; no corridors (at
    // least 78% of the zone is free ground). The shade of the sun: for each of the eight directions of its light, the
    // nearest shade within 7 m of every cell (also in Caloris: the messenger calls the flare there), and on Il
    // Terminatore also without its night side, from every cell of the day (the night is not the only shade: going there
    // is a choice).
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, fx = -1, fz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0) {
            if (!cut) {
              fx = cx;
              fz = cz;
            }
            cut++;
          }
        }
      bool gate = zd.exit_gate < 0;
      if (zd.exit_gate >= 0) {
        const Gate& gt = L.gates[zd.exit_gate];
        for (int y = gt.z0; y <= gt.z1; ++y)
          for (int x = gt.x0; x <= gt.x1; ++x) gate |= near_walked(&L, x, y);
      }
      int spawn_ok = 0, west = 0, east = 0, near_start = 0;
      const float mid = 0.5f * (zd.wx0 + zd.wx1);
      for (int s = 0; s < zd.nspawn; ++s) {
        const int x = zd.spawn[s][0], y = zd.spawn[s][1];
        spawn_ok += g_walk[y][x] >= 0;
        const Vec3 c = cell_center(&L, x, y);
        (c.x < mid ? west : east)++;
        for (int p = 0; p < 4; ++p) near_start += dist2d(c, zd.start[p]) < 6.0f;
      }
      int items_ok = 0, items = 0;
      for (int it = 0; it < L.nitems; ++it) {
        const MapItem& mi = L.items[it];
        if (mi.zone != z) continue;
        items++;
        items_ok += g_walk[mi.cz][mi.cx] >= 0 || near_walked(&L, mi.cx, mi.cz) ||
                    (L.cell[mi.cz][mi.cx] == C_PLATFORM && plat_reached(&L, mi.cx, mi.cz));
      }
      bool capsule = true;
      if (L.capsule_dyn >= 0 && L.dyn[L.capsule_dyn].zone == z) capsule = near_walked(&L, L.dyn[L.capsule_dyn].cx, L.dyn[L.capsule_dyn].cz);
      int targets_ok = 0, track_ok = 0;
      for (int t = 0; t < zd.ntargets; ++t) targets_ok += near_walked(&L, L.dyn[zd.target[t]].cx, L.dyn[zd.target[t]].cz);
      for (int t = 0; t < zd.ntrack; ++t) {
        const int x = zd.track[t][0], y = zd.track[t][1];
        const int t1 = t + 1 < zd.ntrack ? t + 1 : (t > 0 ? t - 1 : t);
        const int dx = zd.track[t1][0] - x, dy = zd.track[t1][1] - y;
        track_ok += (g_walk[y][x] >= 0 || near_walked(&L, x, y)) && (ground_free(&L, x - dy, y + dx) || ground_free(&L, x + dy, y - dx));
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: %d caselle a terra su %d tutte raggiunte a piedi (staccate %d, la prima %d,%d), cancello d'uscita %s, "
               "%d punti m raggiunti su %d (ovest %d, est %d, vicini all'entrata %d), oggetti %d su %d, capsula %s, bersagli %d su %d, tracciato %d "
               "caselle su %d", id, z + 1, ground, cells, cut, fx, fz, gate ? "si" : "NO", spawn_ok, zd.nspawn, west, east, near_start, items_ok,
               items, capsule ? "si" : "NO", targets_ok, zd.ntargets, track_ok, zd.ntrack);
      EXPECT(cut == 0 && gate && spawn_ok == zd.nspawn && zd.nspawn >= 5 && west > 0 && east > 0 && near_start == 0 && items_ok == items && capsule &&
                 targets_ok == zd.ntargets && track_ok == zd.ntrack && (arena || zd.nwaves >= 2) && (float)ground >= 0.78f * (float)cells,
             buf);
      int least = 1 << 30;
      float worst = 0.0f, day_worst = 0.0f;
      static const int STEP[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };
      for (int d = 0; d < 8; ++d) {
        int n = 0, n2 = 0;
        worst = fmaxf(worst, shade_far(&L, z, STEP[d][0], STEP[d][1], &n));
        least = n < least ? n : least;
        if (L.style == STYLE_TERMINATORE) day_worst = fmaxf(day_worst, shade_far(&L, z, STEP[d][0], STEP[d][1], &n2, false, true));
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: all'ombra, per ogni direzione del sole, almeno %d caselle; l'ombra piu' vicina al piu' a %.1f m (al piu' "
               "7); nel giorno senza la notte al piu' a %.1f m", id, z + 1, least, (double)worst, (double)day_worst);
      EXPECT(least >= 15 && worst <= 7.0f && day_worst <= 7.0f, buf);
    }
    // Cracks: walking round each one never leaves its zone; none within 2 cells of the drill's track (whoever escorts it
    // walks beside it, and it shoves whoever is in front).
    const int ng = groups_of(&L, C_PIT);
    int round_ok = 0;
    for (int gi = 0; gi < ng; ++gi) {
      int rim[256][2], nr = 0, zone = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (g_grp[cz][cx] != gi) continue;
          zone = L.zone[cz][cx];
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int x = cx + D[d][0], y = cz + D[d][1];
            if (!ground_free(&L, x, y) || nr >= 256) continue;
            bool dup = false;
            for (int r = 0; r < nr; ++r) dup |= rim[r][0] == x && rim[r][1] == y;
            if (!dup) {
              rim[nr][0] = x;
              rim[nr][1] = y;
              nr++;
            }
          }
        }
      if (nr == 0) continue;
      walk_from(&L, zone, rim[0][0], rim[0][1]);
      bool all = true;
      for (int r = 0; r < nr; ++r) all &= g_walk[rim[r][1]][rim[r][0]] >= 0;
      round_ok += all;
    }
    int near_track = 0;
    for (int z = 0; z < L.nzones; ++z)
      for (int t = 0; t < L.zones[z].ntrack; ++t)
        for (int k2 = 0; k2 < 25; ++k2) near_track += cell_type(&L, L.zones[z].track[t][0] + k2 % 5 - 2, L.zones[z].track[t][1] + k2 / 5 - 2) == C_PIT;
    snprintf(buf, sizeof(buf), "%s: %d crepe, %d si girano a piedi; crepe a 2 caselle dal tracciato della trivella %d", id, ng, round_ok, near_track);
    EXPECT(round_ok == ng && near_track == 0, buf);
    // The giant of the last zone: the loader's check redone with 5 cm more of radius (room to spare).
    if (L.miniboss >= 0 && !MONS[L.miniboss].flying) {
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
    }
    // The tasks and the mini-bosses of the contract: the coils on Le Rupi, 60 seconds on Il Terminatore (a whole flare always
    // comes in them: at most every + 5 s of wait, 3 of announcement, the flare), the drill in Le Cavita'; the sun monitor,
    // the prism, the glowing golem.
    if (!arena) {
      static const int TASK[3] = { TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };
      static const int MINI[3] = { MO_LUCERTOLA, MO_CRISTALLO, MO_GOLEM_FERRO };
      snprintf(buf, sizeof(buf), "%s: compito della zona 2 %d (%d s), bersagli %d, tracciato %d, mini-boss %s", id, L.zones[1].task,
               L.zones[1].task_secs, L.zones[1].ntargets, L.zones[1].ntrack, L.miniboss >= 0 ? MONS[L.miniboss].word : "nessuno");
      EXPECT(k < 3 && L.nzones >= 3 && L.zones[1].task == TASK[k] && L.miniboss == MINI[k] &&
                 (k != 1 || (L.zones[1].task_secs == 60 && L.zones[1].task_secs >= L.sun_every + 5 + 3 + L.sun_len)),
             buf);
    }
    // What the design of each map relies on.
    if (L.style == STYLE_RUPI) {
      // the coils far apart (the team must move); in every zone a long scarp (a group of walls off the border, or coming
      // out of it, of at least 12 cells running at least 8); the old lander with its sunshade (one block of 3 x 3)
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      int least_cells = 1 << 30, least_span = 1 << 30;
      for (int z = 0; z < L.nzones; ++z) {
        int span = 0;
        const int c = scarp_of(&L, z, &span);
        least_cells = c < least_cells ? c : least_cells;
        least_span = span < least_span ? span : least_span;
      }
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int nb = big_blocks(&L, 3, &bx, &bz, &bw, &bh);
      snprintf(buf, sizeof(buf), "%s: %d bobine, le due piu' vicine a %.1f m (almeno 12); in ogni zona una rupe di almeno %d caselle lunga %d; la vecchia "
               "sonda (%d blocchi 3x3)", id, zd.ntargets, (double)closest, least_cells, least_span, nb);
      EXPECT(zd.ntargets == 3 && closest >= 12.0f && least_cells >= 12 && least_span >= 8 && nb == 1, buf);
    }
    if (L.style == STYLE_TERMINATORE) {
      // the night side to the east in every zone, a part of it and not all of it (from 20% to 40% of the free ground); the
      // monsters come out on the day side (a spawn point on the night would be a lit hole in it), some of them on the edge
      // of the night; the frost cracks of the night with a way round them (above)
      int least = 100, most = 0, west_night = 0, edge = 0;
      for (int z = 0; z < L.nzones; ++z) {
        const ZoneDef& zd = L.zones[z];
        int ground = 0, night = 0;
        float nx = 0.0f;
        for (int cz = 0; cz < L.H; ++cz)
          for (int cx = 0; cx < L.W; ++cx) {
            if (L.zone[cz][cx] != z || !ground_free(&L, cx, cz)) continue;
            ground++;
            if (!level_night(&L, cx, cz)) continue;
            night++;
            nx += cell_center(&L, cx, cz).x;
          }
        const int pc = ground ? night * 100 / ground : 0;
        least = pc < least ? pc : least;
        most = pc > most ? pc : most;
        west_night += night == 0 || nx / (float)night < 0.5f * (zd.wx0 + zd.wx1);
        for (int s = 0; s < zd.nspawn; ++s) {
          const int x = zd.spawn[s][0], y = zd.spawn[s][1];
          edge += level_night(&L, x + 1, y) || level_night(&L, x, y - 1) || level_night(&L, x, y + 1);
        }
      }
      snprintf(buf, sizeof(buf), "%s: il lato della notte a est in ogni zona (zone dove non lo e' %d), dal %d%% al %d%% delle caselle a terra; punti m "
               "sul bordo della notte %d", id, west_night, least, most, edge);
      EXPECT(west_night == 0 && least >= 20 && most <= 40 && edge >= 3, buf);
    }
    if (L.style == STYLE_CAVITA) {
      // the hollows (path cells) in every zone; the drill's track long enough, its end at the mouth of the crater in
      // perpetual shade (the cells 'n', closed by walls but for the way in); the knobs (free-standing blocks)
      int least_hollows = 1 << 30;
      for (int z = 0; z < L.nzones; ++z) {
        int h = 0;
        for (int cz = 0; cz < L.H; ++cz)
          for (int cx = 0; cx < L.W; ++cx) h += L.zone[cz][cx] == z && L.cell[cz][cx] == C_PATH;
        least_hollows = h < least_hollows ? h : least_hollows;
      }
      const ZoneDef& zd = L.zones[1];
      int dark_end = 0, night_walls = 0, night_open = 0;
      if (zd.ntrack > 0) {
        const int ex = zd.track[zd.ntrack - 1][0], ez = zd.track[zd.ntrack - 1][1];
        for (int k2 = 0; k2 < 9; ++k2) dark_end += level_night(&L, ex + k2 % 3 - 1, ez + k2 / 3 - 1);
      }
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (!level_night(&L, cx, cz)) continue;
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int c = cell_type(&L, cx + D[d][0], cz + D[d][1]);
            night_walls += c == C_WALL;
            night_open += c != C_WALL && !level_night(&L, cx + D[d][0], cz + D[d][1]) && c != C_PATH;
          }
        }
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int knobs = big_blocks(&L, 2, &bx, &bz, &bw, &bh);
      snprintf(buf, sizeof(buf), "%s: cavita' in ogni zona almeno %d caselle; binari della trivella %d caselle, la fine accanto a %d caselle d'ombra "
               "perenne; il cratere in ombra: %d caselle, %d lati contro le pareti, %d verso fuori (fuori dalla bocca dei binari); %d colli", id,
               least_hollows, zd.ntrack, dark_end, L.night_cells, night_walls, night_open, knobs);
      EXPECT(least_hollows >= 25 && zd.ntrack >= 20 && dark_end >= 3 && L.night_cells <= 30 && night_walls >= 10 && night_open <= 4 && knobs >= 3, buf);
    }
    if (arena) {
      // The spires: in the arena, with free ground all round them, the feet where the messenger lands free for its body;
      // from every foot the way to the foot of the spire in front (the farthest) free of whatever stands 1 m high (the
      // dive); the ring ridges; room for four heroes, no dead end (no cell of free ground with fewer than two free sides).
      int ok = 0, lanes = 0;
      const float r = BOSSES[BOSS_MESSAGGERO].r;
      const ZoneDef& zd = L.zones[L.nzones - 1];
      const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
      Vec3 foot[LV_MAX_SPIRES];
      for (int s = 0; s < L.nspires; ++s) {
        const Vec3 p = L.spire[s], d = (mid - p) * (1.0f / fmaxf(0.01f, dist2d(mid, p)));
        foot[s] = p + d * (L.spire_r[s] + r + 0.3f);
        ok += level_body_ok(&L, foot[s].x, foot[s].z, 0.0f, r * 0.9f, LV_WALK_STEP, BODY_WALK | BODY_PIT) &&
              level_zone_at(&L, foot[s].x, foot[s].z) == L.nzones - 1;
      }
      for (int s = 0; s < L.nspires; ++s) {
        int far = -1;
        float fd = 0.0f;
        for (int t = 0; t < L.nspires; ++t)
          if (t != s && dist2d(foot[s], foot[t]) > fd) {
            fd = dist2d(foot[s], foot[t]);
            far = t;
          }
        lanes += far >= 0 && !level_blocked(&L, foot[s] + v3(0, 1.0f, 0), foot[far] + v3(0, 1.0f, 0));
      }
      int ridges = 0, free_cells = 0, cornered = 0, kx = -1, kz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          ridges += L.cell[cz][cx] == C_LOW;
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          free_cells++;
          const int sides =
              ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1);
          if (sides < 2) {
            if (!cornered) {
              kx = cx;
              kz = cz;
            }
            cornered++;
          }
        }
      snprintf(buf, sizeof(buf), "%s: %d guglie, ai piedi di %d il messaggero si posa senza toccare nulla, da %d la picchiata verso quella di fronte e' "
               "libera; creste ad anello %d caselle; %d caselle libere, vicoli ciechi %d (il primo %d,%d)", id, L.nspires, ok, lanes, ridges,
               free_cells, cornered, kx, kz);
      EXPECT(L.boss == BOSS_MESSAGGERO && L.nspires >= 4 && ok == L.nspires && lanes == L.nspires && ridges >= 16 && free_cells >= 400 && cornered == 0,
             buf);
    }
    // Static geometry of the map in its style: within the budget (docs/LAVORARE.md).
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (tra 18.000 e 27.000), paesaggio lontano %ld, vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 18000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(merc == 4, "quattro mappe di Mercurio");
}

// The numbers of the "raffica:" line of a map's text, as written (every, length; "no": 0 0); false if the map has none.
static bool gust_line(const char* text, int* every, int* len) {
  const char* p = strstr(text, "\nraffica:");
  if (!p) return false;
  p += 9;
  while (*p == ' ') p++;
  if (!strncmp(p, "no", 2)) {
    *every = *len = 0;
    return true;
  }
  return sscanf(p, "%d %d", every, len) == 2;
}

TEST_CASE("6c) (0.11) le mappe di Giove: isole e vuoto, a piedi, correnti che accorciano la strada, giganti, oggetti lontani dall'orlo, il posto "
          "per le anguille e le balene, compiti, le raffiche e il riparo in ogni zona, l'arena ad anello, triangoli") {
  char buf[800];
  int jup = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_GIOVE) continue;
    jup++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    // The four maps of the contract, in order, each in its style.
    static const char* const ID[4] = { "giove1", "giove2", "giove3", "giove_boss" };
    static const char* const NAME[4] = { "Le Fasce", "Le Aurore", "L'Ovale Bianco", "La Grande Macchia Rossa" };
    static const int STYLE[4] = { STYLE_FASCE, STYLE_AURORE, STYLE_OVALE, STYLE_MACCHIA };
    const int k = jup - 1;
    snprintf(buf, sizeof(buf), "Giove, mappa %d: %s \"%.39s\" (stile %d)", jup, id, L.name, L.style);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3), buf);
    // Islands over the void of the clouds: no water, no dens, no lava, no storms, no sun; the gusts as the "raffica:" line says,
    // written in the three maps as their style would have it (Le Fasce 30 4, Le Aurore 25 4, where they come more often,
    // L'Ovale Bianco 35 4) and read as written; none of its own in the arena (the Spot calls them).
    int water = 0, every = -1, len = -1;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const bool line = gust_line(MAP_TEXTS[i].text, &every, &len);
    const MapStyleDef& st = map_style(L.style);
    static const int EVERY[3] = { 30, 25, 35 };
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d) ne' tane (%d) ne' lava (%d) ne' tempeste ne' sole; riga \"raffica:\" %s (%d %d), stile %d %d: le "
             "raffiche ogni %d s per %d; %d correnti", id, water, L.ndens, L.hot_cells, line ? "si'" : "no", every, len, st.gust_every, st.gust_len,
             L.gust_every, L.gust_len, L.ndrafts);
    EXPECT(water == 0 && L.ndens == 0 && L.hot_cells == 0 && L.storm_every == 0 && L.sun_every == 0 && L.flood_every == 0 && st.pit_clouds &&
               st.pit_guard && !st.pit_water &&
               (arena ? !line && L.gust_every == 0 && st.gust_every == 0
                      : line && every == EVERY[k] && len == 4 && every == st.gust_every && len == st.gust_len && L.gust_every == every &&
                            L.gust_len == len && L.ndrafts >= 3),
           buf);
    // Every zone on foot from where the players come in (as on Mars, Venus and Mercury): all its free ground in one piece, with the
    // exit gate, the spawn points (at least five, on both halves of the zone, away from the entrance), the items, the capsule, the
    // targets and the whole track of the probe with a free side; islands: the void in every zone, at least half of the zone ground
    // one walks on. The shelter from the gusts: for each of the eight directions the nearest lee within 7 m of every cell (also in
    // the arena: the Spot calls the gust there).
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, voids = 0, fx = -1, fz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          voids += L.cell[cz][cx] == C_PIT;
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0) {
            if (!cut) {
              fx = cx;
              fz = cz;
            }
            cut++;
          }
        }
      bool gate = zd.exit_gate < 0;
      if (zd.exit_gate >= 0) {
        const Gate& gt = L.gates[zd.exit_gate];
        for (int y = gt.z0; y <= gt.z1; ++y)
          for (int x = gt.x0; x <= gt.x1; ++x) gate |= near_walked(&L, x, y);
      }
      int spawn_ok = 0, west = 0, east = 0, near_start = 0;
      const float mid = 0.5f * (zd.wx0 + zd.wx1);
      for (int s = 0; s < zd.nspawn; ++s) {
        const int x = zd.spawn[s][0], y = zd.spawn[s][1];
        spawn_ok += g_walk[y][x] >= 0;
        const Vec3 c = cell_center(&L, x, y);
        (c.x < mid ? west : east)++;
        for (int p = 0; p < 4; ++p) near_start += dist2d(c, zd.start[p]) < 6.0f;
      }
      int items_ok = 0, items = 0;
      for (int it = 0; it < L.nitems; ++it) {
        const MapItem& mi = L.items[it];
        if (mi.zone != z) continue;
        items++;
        items_ok += g_walk[mi.cz][mi.cx] >= 0 || near_walked(&L, mi.cx, mi.cz) ||
                    (L.cell[mi.cz][mi.cx] == C_PLATFORM && plat_reached(&L, mi.cx, mi.cz));
      }
      bool capsule = true;
      if (L.capsule_dyn >= 0 && L.dyn[L.capsule_dyn].zone == z) capsule = near_walked(&L, L.dyn[L.capsule_dyn].cx, L.dyn[L.capsule_dyn].cz);
      int targets_ok = 0, track_ok = 0;
      for (int t = 0; t < zd.ntargets; ++t) targets_ok += near_walked(&L, L.dyn[zd.target[t]].cx, L.dyn[zd.target[t]].cz);
      for (int t = 0; t < zd.ntrack; ++t) {
        const int x = zd.track[t][0], y = zd.track[t][1];
        const int t1 = t + 1 < zd.ntrack ? t + 1 : (t > 0 ? t - 1 : t);
        const int dx = zd.track[t1][0] - x, dy = zd.track[t1][1] - y;
        track_ok += (g_walk[y][x] >= 0 || near_walked(&L, x, y)) && (ground_free(&L, x - dy, y + dx) || ground_free(&L, x + dy, y - dx));
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: %d caselle a terra su %d (vuoto %d) tutte raggiunte a piedi (staccate %d, la prima %d,%d), cancello d'uscita %s, "
               "%d punti m raggiunti su %d (ovest %d, est %d, vicini all'entrata %d), oggetti %d su %d, capsula %s, bersagli %d su %d, tracciato %d caselle "
               "su %d", id, z + 1, ground, cells, voids, cut, fx, fz, gate ? "si" : "NO", spawn_ok, zd.nspawn, west, east, near_start, items_ok, items,
               capsule ? "si" : "NO", targets_ok, zd.ntargets, track_ok, zd.ntrack);
      EXPECT(cut == 0 && gate && spawn_ok == zd.nspawn && zd.nspawn >= 5 && west > 0 && east > 0 && near_start == 0 && items_ok == items && capsule &&
                 targets_ok == zd.ntargets && track_ok == zd.ntrack && (arena || zd.nwaves >= 2) && voids >= 40 && (float)ground >= 0.5f * (float)cells,
             buf);
      int least = 1 << 30;
      float worst = 0.0f;
      static const int STEP[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };
      for (int d = 0; d < 8; ++d) {
        float far = 0.0f;
        const int n = lee_cells(&L, z, STEP[d][0], STEP[d][1], &far);
        least = n < least ? n : least;
        worst = fmaxf(worst, far);
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: al riparo dalle raffiche, per ogni direzione, almeno %d caselle; il riparo piu' vicino al piu' a %.1f m (al piu' "
               "7)", id, z + 1, least, (double)worst);
      EXPECT(least >= 15 && worst <= 7.0f, buf);
      // The updrafts of the zone: shortcuts (on foot from where they take off to where they land, at least 2 m more than the flight).
      int drafts = 0, shortcuts = 0;
      for (int d = 0; d < L.ndrafts; ++d) {
        const Draft& dr = L.drafts[d];
        if (dr.zone != z) continue;
        drafts++;
        walk_from(&L, z, dr.cell[0][0], dr.cell[0][1]);
        int tx, tz;
        level_cell(&L, dr.to.x, dr.to.z, &tx, &tz);
        shortcuts += g_walk[tz][tx] >= 0 && (float)g_walk[tz][tx] >= dist2d(dr.from, dr.to) + 2.0f;
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: %d correnti, %d accorciano la strada (a piedi almeno 2 m di piu' del volo)", id, z + 1, drafts, shortcuts);
      EXPECT((arena || drafts >= 1) && shortcuts == drafts, buf);
    }
    // The track of the probe: no void within 2 cells (whoever escorts it walks beside it, and it shoves whoever is in front).
    int near_track = 0;
    for (int z = 0; z < L.nzones; ++z)
      for (int t = 0; t < L.zones[z].ntrack; ++t)
        for (int k2 = 0; k2 < 25; ++k2) near_track += cell_type(&L, L.zones[z].track[t][0] + k2 % 5 - 2, L.zones[z].track[t][1] + k2 / 5 - 2) == C_PIT;
    snprintf(buf, sizeof(buf), "%s: vuoto a 2 caselle dal tracciato della sonda %d", id, near_track);
    EXPECT(near_track == 0, buf);
    // What the bots and the gusts ask of the maps of the contract (maps/LEGGIMI.txt, REGOLE): the crates, the talismans and the
    // bombs at least 3 cells from the void (the bots keep off the brink and would not go and take them), a cell of ground all
    // round the updrafts, no tongue of ground one cell wide between two pieces of void or between the void and a wall (the gust
    // throws down whoever crosses it, and a bot that keeps off the brink stops there for ever); at least 6 crates, 2 talismans and 3 bombs (the arena 3, 1 and 2) and the explorer's capsule.
    int crates = 0, tals = 0, bombs = 0, near_items = 0, near_drafts = 0, necks = 0, ix = -1, iz = -1, nx = -1, nz = -1;
    for (int d = 0; d < L.ndyn; ++d) {
      const DynCell& dc = L.dyn[d];
      if (dc.type != C_BREAK || dc.capsule) continue;
      crates++;
      for (int k2 = 0; k2 < 25; ++k2)
        if (cell_type(&L, dc.cx + k2 % 5 - 2, dc.cz + k2 / 5 - 2) == C_PIT) {
          if (!near_items++) {
            ix = dc.cx;
            iz = dc.cz;
          }
          break;
        }
    }
    for (int it = 0; it < L.nitems; ++it) {
      const MapItem& mi = L.items[it];
      tals += mi.kind == IT_TALISMAN;
      bombs += mi.kind == IT_BOMB;
      if (mi.crate >= 0) continue;   // inside a crate: counted with it
      for (int k2 = 0; k2 < 25; ++k2)
        if (cell_type(&L, mi.cx + k2 % 5 - 2, mi.cz + k2 / 5 - 2) == C_PIT) {
          if (!near_items++) {
            ix = mi.cx;
            iz = mi.cz;
          }
          break;
        }
    }
    for (int d = 0; d < L.ndrafts; ++d)
      for (int c = 0; c < L.drafts[d].ncells; ++c)
        for (int k2 = 0; k2 < 9; ++k2) near_drafts += cell_type(&L, L.drafts[d].cell[c][0] + k2 % 3 - 1, L.drafts[d].cell[c][1] + k2 / 3 - 1) == C_PIT;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx)
        if (L.zone[cz][cx] >= 0 && ground_free(&L, cx, cz)) {
          const int w = cell_type(&L, cx - 1, cz), e = cell_type(&L, cx + 1, cz), n = cell_type(&L, cx, cz - 1), s = cell_type(&L, cx, cz + 1);
          if (((w == C_PIT && (e == C_PIT || e == C_WALL)) || (w == C_WALL && e == C_PIT) || (n == C_PIT && (s == C_PIT || s == C_WALL)) ||
               (n == C_WALL && s == C_PIT)) &&
              !necks++) {
            nx = cx;
            nz = cz;
          }
        }
    snprintf(buf, sizeof(buf), "%s: casse %d, talismani %d, bombe %d, capsula %s; oggetti a meno di 3 caselle dal vuoto %d (il primo %d,%d), vuoto accanto "
             "alle correnti %d, lingue di terra larghe una casella tra due vuoti o tra il vuoto e un muro %d (la prima %d,%d)", id, crates, tals, bombs,
             L.capsule_dyn >= 0 ? "si" : "NO", near_items, ix, iz, near_drafts, necks, nx, nz);
    EXPECT(crates >= (arena ? 3 : 6) && tals >= (arena ? 1 : 2) && bombs >= (arena ? 2 : 3) && L.capsule_dyn >= 0 && near_items == 0 &&
               near_drafts == 0 && necks == 0,
           buf);
    // The eels swim in the void: in a zone where they come out (its waves, or the eel king in the last zone), every piece of its
    // void (cells that touch by a side, or by a corner between two of them) at least 12 cells, so that none is shut in a pool
    // far from the heroes. The whales fly over the void, not through walls, rocks and trees: a whale (5 cm of radius more) gets
    // within 2 m of every cell one walks on in the zones where they come out, the storm whale (the mini-boss) within 3 m in the
    // last zone of its map.
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      bool eels = L.miniboss == MO_ANGUILLA && z == L.nzones - 1, whales = false;
      for (int w = 0; w < zd.nwaves; ++w)
        for (int q = 0; q < zd.wave[w].nkinds; ++q) {
          eels |= zd.wave[w].kind[q] == MO_ANGUILLA;
          whales |= zd.wave[w].kind[q] == MO_BALENA;
        }
      if (eels) {
        static int16_t lake[LV_MAX_H][LV_MAX_W];
        static int16_t queue[LV_MAX_W * LV_MAX_H][2];
        memset(lake, 0, sizeof(lake));
        int pools = 0, smallest = 1 << 30, px = -1, pz = -1;
        for (int cz = zd.z0; cz <= zd.z1; ++cz)
          for (int cx = zd.x0; cx <= zd.x1; ++cx) {
            if (L.cell[cz][cx] != C_PIT || L.zone[cz][cx] != z || lake[cz][cx]) continue;
            int head = 0, tail = 0;
            lake[cz][cx] = 1;
            queue[tail][0] = (int16_t)cx;
            queue[tail++][1] = (int16_t)cz;
            while (head < tail) {
              const int x = queue[head][0], y = queue[head++][1];
              for (int dz = -1; dz <= 1; ++dz)
                for (int dx = -1; dx <= 1; ++dx) {
                  const int ax = x + dx, az = y + dz;
                  if ((!dx && !dz) || cell_type(&L, ax, az) != C_PIT || L.zone[az][ax] != z || lake[az][ax]) continue;
                  if (dx && dz && (cell_type(&L, x + dx, y) != C_PIT || cell_type(&L, x, y + dz) != C_PIT)) continue;
                  lake[az][ax] = 1;
                  queue[tail][0] = (int16_t)ax;
                  queue[tail++][1] = (int16_t)az;
                }
            }
            pools++;
            if (tail < smallest) {
              smallest = tail;
              px = cx;
              pz = cz;
            }
          }
        snprintf(buf, sizeof(buf), "%s, zona %d: le anguille, %d pezzi di vuoto, il piu' piccolo di %d caselle (da %d,%d; almeno 12)", id, z + 1, pools,
                 smallest, px, pz);
        EXPECT(pools > 0 && smallest >= 12, buf);
      }
      const bool storm = L.miniboss == MO_BALENA && z == L.nzones - 1;
      for (int kind = 0; kind < 2; ++kind) {
        if (kind == 0 ? !whales : !storm) continue;
        static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
        static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
        const float r = (kind == 0 ? MONS[MO_BALENA].r : level_miniboss_r(MO_BALENA)) + 0.05f, reach = kind == 0 ? 2.0f : 3.0f;
        level_fit_grid(&L, z, r, FIT_EDGE, fit, BODY_FLY);
        level_fit_part(&L, fit, -1, queue);
        int bad = 0, cells = 0, bx = -1, bz = -1;
        for (int cz = zd.z0; cz <= zd.z1; ++cz)
          for (int cx = zd.x0; cx <= zd.x1; ++cx) {
            if (L.zone[cz][cx] != z || !ground_free(&L, cx, cz)) continue;
            cells++;
            const Vec3 c = cell_center(&L, cx, cz);
            if (!level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, reach) && !bad++) {
              bx = cx;
              bz = cz;
            }
          }
        snprintf(buf, sizeof(buf), "%s, zona %d: %s larga %.2f m (5 cm di raggio in piu') arriva a %.0f m da %d caselle su %d (la prima lontana %d,%d)", id,
                 z + 1, kind == 0 ? "la balena" : "la balena del temporale", (double)(2.0f * r), (double)reach, cells - bad, cells, bx, bz);
        EXPECT(bad == 0 && cells > 0, buf);
      }
    }
    // The giant of the last zone: the loader's check redone with 5 cm more of radius (room to spare).
    if (L.miniboss >= 0 && !MONS[L.miniboss].flying) {
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
    }
    // The tasks and the mini-bosses of the contract: the nests on Le Fasce (three, far apart), 60 seconds on Le Aurore (a whole gust
    // always comes in them: at most every + 5 s of wait, 2 of announcement, the wind), the probe on L'Ovale Bianco; the thunder ram,
    // the eel king, the storm whale.
    if (!arena) {
      static const int TASK[3] = { TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };
      static const int MINI[3] = { MO_ARIETE, MO_ANGUILLA, MO_BALENA };
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      snprintf(buf, sizeof(buf), "%s: compito della zona 2 %d (%d s), bersagli %d (i due piu' vicini a %.1f m), tracciato %d, mini-boss %s", id, zd.task,
               zd.task_secs, zd.ntargets, (double)closest, zd.ntrack, L.miniboss >= 0 ? MONS[L.miniboss].word : "nessuno");
      EXPECT(k < 3 && L.nzones >= 3 && zd.task == TASK[k] && L.miniboss == MINI[k] && (k != 0 || (zd.ntargets == 3 && closest >= 12.0f)) &&
                 (k != 1 || (zd.task_secs == 60 && zd.task_secs >= L.gust_every + 5 + GUST_WARN_FRAMES / 60 + L.gust_len)) &&
                 (k != 2 || (zd.ntrack >= 20 && zd.ntrack <= 31)),
             buf);
    } else {
      // The ring: the Spot over the void in the middle (its cell and every cell within BossDef::ring of it void), ground one walks
      // on within LV_RING_NEAR of it in each of the 8 directions; room for four heroes, and no dead end.
      int bx, bz;
      level_cell(&L, L.boss_pos.x, L.boss_pos.z, &bx, &bz);
      int not_void = 0, dirs = 0, free_cells = 0, cornered = 0, kx = -1, kz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          const Vec3 c = cell_center(&L, cx, cz);
          if (dist2d(c, L.boss_pos) <= BOSSES[BOSS_MACCHIA].ring && L.cell[cz][cx] != C_PIT) not_void++;
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          free_cells++;
          const int sides = ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1);
          if (sides < 2) {
            if (!cornered) {
              kx = cx;
              kz = cz;
            }
            cornered++;
          }
        }
      for (int d = 0; d < 8; ++d) {
        bool g0 = false;
        for (float r = BOSSES[BOSS_MACCHIA].ring; r <= LV_RING_NEAR && !g0; r += 0.25f) {
          const float a = (float)d * D_PI * 0.25f;
          int cx, cz;
          g0 = level_cell(&L, L.boss_pos.x + d_sin(a) * r, L.boss_pos.z - d_cos(a) * r, &cx, &cz) && ground_free(&L, cx, cz);
        }
        dirs += g0;
      }
      snprintf(buf, sizeof(buf), "%s: la macchia sopra il vuoto (casella %d), caselle non vuote entro %.1f m %d; l'anello di terra entro %.0f m in %d direzioni "
               "su 8; %d caselle libere, vicoli ciechi %d (il primo %d,%d)", id, L.cell[bz][bx], (double)BOSSES[BOSS_MACCHIA].ring, not_void,
               (double)LV_RING_NEAR, dirs, free_cells, cornered, kx, kz);
      EXPECT(L.boss == BOSS_MACCHIA && L.cell[bz][bx] == C_PIT && not_void == 0 && dirs == 8 && free_cells >= 400 && cornered == 0, buf);
      // All round the eye, from its edge to 9 m from the middle, no void: whoever steps aside from a circle, or turns with the arms
      // of the storm (8.5 m) or against them, never finds the brink on the way (beyond it the four arms of void).
      int cut = 0, cut_a = -1;
      for (int d = 0; d < 72; ++d) {
        const float a = (float)d * D_TWO_PI / 72.0f;
        bool ground = false, hole = false;
        for (float r = BOSSES[BOSS_MACCHIA].ring; r <= 9.0f; r += 0.125f) {
          const bool pit = level_type_at(&L, L.boss_pos.x + d_sin(a) * r, L.boss_pos.z - d_cos(a) * r) == C_PIT;
          ground |= !pit;
          hole |= pit && (ground || r > LV_RING_NEAR);
        }
        if (hole && !cut++) cut_a = d * 5;
      }
      snprintf(buf, sizeof(buf), "%s: attorno all'occhio fino a 9 m nessun vuoto in %d direzioni su 72 (la prima tagliata a %d gradi)", id, 72 - cut, cut_a);
      EXPECT(cut == 0, buf);
    }
    // Static geometry of the map in its style: within the budget (docs/LAVORARE.md).
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (tra 18.000 e 27.000), paesaggio lontano %ld, vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 18000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(jup == 4, "quattro mappe di Giove");
}

TEST_CASE("6d) (0.12) le mappe di Saturno: gli anelli e il vuoto, a piedi, i blocchi che scivolano lontani dal vuoto, da uscite, partenze, binari e "
          "cancelli, oggetti lontani dall'orlo, giganti, compiti, l'arena del Guardiano, triangoli") {
  char buf[800];
  int sat = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_SATURNO) continue;
    sat++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    static const char* const ID[4] = { "saturno1", "saturno2", "saturno3", "saturno_boss" };
    static const char* const NAME[4] = { "Gli Anelli", "Encelado", "L'Esagono", "La Divisione di Cassini" };
    static const int STYLE[4] = { STYLE_ANELLI, STYLE_ENCELADO, STYLE_ESAGONO, STYLE_CASSINI };
    static const int BLOCKS[4] = { 6, 8, 5, 4 };
    const int k = sat - 1;
    snprintf(buf, sizeof(buf), "Saturno, mappa %d: %s \"%.39s\" (stile %d), %d blocchi", sat, id, L.name, L.style, L.nslides);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3) && L.nslides == BLOCKS[k], buf);
    int water = 0;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const MapStyleDef& st = map_style(L.style);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d) ne' tane (%d) ne' lava (%d) ne' tempeste ne' sole ne' raffiche ne' correnti (%d)", id, water, L.ndens,
             L.hot_cells, L.ndrafts);
    EXPECT(water == 0 && L.ndens == 0 && L.hot_cells == 0 && L.storm_every == 0 && L.sun_every == 0 && L.flood_every == 0 && L.gust_every == 0 &&
               L.ndrafts == 0 && st.pit_clouds && st.pit_guard && !st.pit_water,
           buf);
    // Every zone on foot from where the players come in, with the exit gate, the spawn points (at least five, on both halves of the
    // zone), at least two thirds of it ground one walks on; the blocks in every zone (in the arena too).
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, fx = -1, fz = -1, west = 0, east = 0, blocks = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0 && !cut++) {
            fx = cx;
            fz = cz;
          }
        }
      for (int q = 0; q < zd.nspawn; ++q) (zd.spawn[q][0] * 2 < zd.x0 + zd.x1 ? west : east)++;
      for (int q = 0; q < L.nslides; ++q) blocks += L.slide[q].zone == z;
      snprintf(buf, sizeof(buf), "%s, zona %d: terreno %d caselle su %d (%d%%), staccate %d (la prima %d,%d), uscite dei mostri %d (%d a ovest, %d a est), "
               "blocchi %d", id, z + 1, ground, cells, 100 * ground / cells, cut, fx, fz, zd.nspawn, west, east, blocks);
      EXPECT(cut == 0 && 100 * ground / cells >= 66 && zd.nspawn >= 5 && west >= 2 && east >= 2 && blocks >= 1, buf);
    }
    // The ways of the blocks, redone from the numbers of the level: for the whole run the box of the block (half a side and the reach
    // of a hero) stays off the void, off the walls and the rocks; from two blocks on the same map no hero is caught between them.
    int off = 0, near = 0;
    for (int q = 0; q < L.nslides; ++q) {
      const Slide& s = L.slide[q];
      const float len = dist2d(s.a, s.b);
      for (float t = 0.0f; t <= len; t += 0.25f) {
        const Vec3 c = s.a + (s.b - s.a) * (t / len);
        for (float dz = -SLIDE_HALF - 2.0f; dz <= SLIDE_HALF + 2.0f; dz += 0.5f)
          for (float dx = -SLIDE_HALF - 2.0f; dx <= SLIDE_HALF + 2.0f; dx += 0.5f) near += level_type_at(&L, c.x + dx, c.z + dz) == C_PIT;
        for (float dz = -SLIDE_HALF + 0.1f; dz <= SLIDE_HALF; dz += 0.45f)
          for (float dx = -SLIDE_HALF + 0.1f; dx <= SLIDE_HALF; dx += 0.45f) {
            int cx, cz;
            off += !level_cell(&L, c.x + dx, c.z + dz, &cx, &cz) || !ground_free(&L, cx, cz);
          }
      }
    }
    snprintf(buf, sizeof(buf), "%s: lungo tutta la strada dei blocchi, fuori dal terreno libero %d punti, vuoto a meno di 2 m %d", id, off, near);
    EXPECT(off == 0 && near == 0, buf);
    // Crates, talismans, bombs, the capsule; nothing within 3 cells of the void; no tongues of ground one cell wide.
    int crates = 0, tals = 0, bombs = 0, near_items = 0, ix = -1, iz = -1, necks = 0, nx = -1, nz = -1;
    auto pit_near = [&](int x, int z) {
      for (int q = 0; q < 25; ++q)
        if (cell_type(&L, x + q % 5 - 2, z + q / 5 - 2) == C_PIT) return true;
      return false;
    };
    for (int d = 0; d < L.ndyn; ++d) {
      if (d == L.capsule_dyn) continue;
      crates++;
      if (pit_near(L.dyn[d].cx, L.dyn[d].cz) && !near_items++) {
        ix = L.dyn[d].cx;
        iz = L.dyn[d].cz;
      }
    }
    for (int it = 0; it < L.nitems; ++it) {
      tals += L.items[it].kind == IT_TALISMAN;
      bombs += L.items[it].kind == IT_BOMB;
      if (L.items[it].crate < 0 && pit_near(L.items[it].cx, L.items[it].cz) && !near_items++) {
        ix = L.items[it].cx;
        iz = L.items[it].cz;
      }
    }
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx)
        if (L.zone[cz][cx] >= 0 && ground_free(&L, cx, cz)) {
          const int w = cell_type(&L, cx - 1, cz), e = cell_type(&L, cx + 1, cz), n = cell_type(&L, cx, cz - 1), s = cell_type(&L, cx, cz + 1);
          if (((w == C_PIT && (e == C_PIT || e == C_WALL)) || (w == C_WALL && e == C_PIT) || (n == C_PIT && (s == C_PIT || s == C_WALL)) ||
               (n == C_WALL && s == C_PIT)) &&
              !necks++) {
            nx = cx;
            nz = cz;
          }
        }
    snprintf(buf, sizeof(buf), "%s: casse e bersagli %d, talismani %d, bombe %d, capsula %s; oggetti a meno di 3 caselle dal vuoto %d (il primo %d,%d), lingue di "
             "terra larghe una casella %d (la prima %d,%d)", id, crates, tals, bombs, L.capsule_dyn >= 0 ? "si" : "NO", near_items, ix, iz, necks, nx, nz);
    EXPECT(crates >= (arena ? 3 : 6) && tals >= (arena ? 1 : 2) && bombs >= 2 && L.capsule_dyn >= 0 && near_items == 0 && necks == 0, buf);
    if (!arena) {
      // The giant of the last zone with 5 cm more of radius; the magnets far apart, 60 seconds on Encelado, the way of the sledge.
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      snprintf(buf, sizeof(buf), "%s: bersagli %d (i due piu' vicini a %.1f m), %d secondi, tracciato %d", id, zd.ntargets, (double)closest, zd.task_secs, zd.ntrack);
      EXPECT((k != 0 || (zd.ntargets == 3 && closest >= 12.0f)) && (k != 1 || zd.task_secs == 60) && (k != 2 || (zd.ntrack >= 20 && zd.ntrack <= 31)), buf);
    } else {
      // The Guardian over the void in the middle, ground within LV_RING_NEAR in each of the 8 directions, no dead end; the blocks
      // of the arena still until it calls them.
      int bx, bz;
      level_cell(&L, L.boss_pos.x, L.boss_pos.z, &bx, &bz);
      int not_void = 0, dirs = 0, free_cells = 0, cornered = 0, moving = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          const Vec3 c = cell_center(&L, cx, cz);
          if (dist2d(c, L.boss_pos) <= BOSSES[BOSS_GUARDIANO].ring - 0.1f && L.cell[cz][cx] != C_PIT) not_void++;
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          free_cells++;
          cornered += ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1) < 2;
        }
      for (int d = 0; d < 8; ++d) {
        bool g0 = false;
        for (float r = BOSSES[BOSS_GUARDIANO].ring; r <= LV_RING_NEAR && !g0; r += 0.25f) {
          const float a = (float)d * D_PI * 0.25f;
          int cx, cz;
          g0 = level_cell(&L, L.boss_pos.x + d_sin(a) * r, L.boss_pos.z - d_cos(a) * r, &cx, &cz) && ground_free(&L, cx, cz);
        }
        dirs += g0;
      }
      for (int q = 0; q < L.nslides; ++q) moving += L.slide[q].state != SLIDE_HELD;
      snprintf(buf, sizeof(buf), "%s: il Guardiano sopra il vuoto (casella %d), caselle non vuote entro %.1f m %d; terra entro %.0f m in %d direzioni su 8; %d "
               "caselle libere, vicoli ciechi %d; blocchi che si muovono da soli %d", id, L.cell[bz][bx], (double)BOSSES[BOSS_GUARDIANO].ring, not_void,
               (double)LV_RING_NEAR, dirs, free_cells, cornered, moving);
      EXPECT(L.boss == BOSS_GUARDIANO && L.cell[bz][bx] == C_PIT && not_void == 0 && dirs == 8 && free_cells >= 600 && cornered == 0, buf);
    }
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (al massimo 27.000), paesaggio lontano %ld (20.000), vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 8000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(sat == 4, "quattro mappe di Saturno");
}

TEST_CASE("6e) (0.13) le mappe di Urano: a piedi, il ghiaccio liscio in ogni zona e lontano dalle gole, oggetti lontani dall'orlo, giganti, compiti, l'arena dello yeti "
          "con i suoi pilastri, triangoli") {
  char buf[800];
  int ura = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_URANO) continue;
    ura++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    static const char* const ID[4] = { "urano1", "urano2", "urano3", "urano_boss" };
    static const char* const NAME[4] = { "Ariel", "Titania", "Miranda", "La Rupe di Verona" };
    static const int STYLE[4] = { STYLE_ARIEL, STYLE_TITANIA, STYLE_MIRANDA, STYLE_VERONA };
    const int k = ura - 1;
    snprintf(buf, sizeof(buf), "Urano, mappa %d: %s \"%.39s\" (stile %d), %d caselle di ghiaccio liscio", ura, id, L.name, L.style, L.ice_cells);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3) && L.nslides == 0 && L.ice_cells >= (arena ? 40 : 280), buf);
    int water = 0;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const MapStyleDef& st = map_style(L.style);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d) ne' tane (%d) ne' lava (%d) ne' tempeste ne' sole ne' raffiche ne' correnti (%d)", id, water, L.ndens,
             L.hot_cells, L.ndrafts);
    EXPECT(water == 0 && L.ndens == 0 && L.hot_cells == 0 && L.storm_every == 0 && L.sun_every == 0 && L.flood_every == 0 && L.gust_every == 0 &&
               L.ndrafts == 0 && st.pit_clouds && st.pit_guard && !st.pit_water,
           buf);
    // Every zone on foot from where the players come in, with the exit gate, the spawn points (at least five, on both halves of the
    // zone), at least two thirds of it ground one walks on; slick ice in every zone.
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, fx = -1, fz = -1, west = 0, east = 0, ice = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          ice += level_ice(&L, cx, cz);
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0 && !cut++) {
            fx = cx;
            fz = cz;
          }
        }
      for (int q = 0; q < zd.nspawn; ++q) (zd.spawn[q][0] * 2 < zd.x0 + zd.x1 ? west : east)++;
      snprintf(buf, sizeof(buf), "%s, zona %d: terreno %d caselle su %d (%d%%), staccate %d (la prima %d,%d), uscite dei mostri %d (%d a ovest, %d a est), "
               "ghiaccio %d", id, z + 1, ground, cells, 100 * ground / cells, cut, fx, fz, zd.nspawn, west, east, ice);
      EXPECT(cut == 0 && 100 * ground / cells >= 66 && zd.nspawn >= 5 && west >= 2 && east >= 2 && ice >= 40, buf);
    }
    // The slick ice: floor, off the gates and off the void, further than one slides on after letting the stick go.
    int off = 0;
    float near = 1e9f;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) {
        if (!level_ice(&L, cx, cz)) continue;
        off += L.cell[cz][cx] != C_FLOOR;
        for (int z = 0; z < L.H; ++z)
          for (int x = 0; x < L.W; ++x)
            if (L.cell[z][x] == C_PIT || L.cell[z][x] == C_GATE) near = fminf(near, sqrtf((float)((x - cx) * (x - cx) + (z - cz) * (z - cz))) - 0.71f);
      }
    snprintf(buf, sizeof(buf), "%s: ghiaccio non sul terreno %d caselle, a %.1f m dal buco o dal cancello piu' vicino", id, off, (double)near);
    EXPECT(off == 0 && near > 2.0f, buf);
    // Crates, talismans, bombs, the capsule; nothing within 3 cells of the void; no tongues of ground one cell wide.
    int crates = 0, tals = 0, bombs = 0, near_items = 0, ix = -1, iz = -1, necks = 0, nx = -1, nz = -1;
    auto pit_near = [&](int x, int z) {
      for (int q = 0; q < 25; ++q)
        if (cell_type(&L, x + q % 5 - 2, z + q / 5 - 2) == C_PIT) return true;
      return false;
    };
    for (int d = 0; d < L.ndyn; ++d) {
      if (d == L.capsule_dyn) continue;
      crates++;
      if (pit_near(L.dyn[d].cx, L.dyn[d].cz) && !near_items++) {
        ix = L.dyn[d].cx;
        iz = L.dyn[d].cz;
      }
    }
    for (int it = 0; it < L.nitems; ++it) {
      tals += L.items[it].kind == IT_TALISMAN;
      bombs += L.items[it].kind == IT_BOMB;
      if (L.items[it].crate < 0 && pit_near(L.items[it].cx, L.items[it].cz) && !near_items++) {
        ix = L.items[it].cx;
        iz = L.items[it].cz;
      }
    }
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx)
        if (L.zone[cz][cx] >= 0 && ground_free(&L, cx, cz)) {
          const int w = cell_type(&L, cx - 1, cz), e = cell_type(&L, cx + 1, cz), n = cell_type(&L, cx, cz - 1), s = cell_type(&L, cx, cz + 1);
          if (((w == C_PIT && (e == C_PIT || e == C_WALL)) || (w == C_WALL && e == C_PIT) || (n == C_PIT && (s == C_PIT || s == C_WALL)) ||
               (n == C_WALL && s == C_PIT)) &&
              !necks++) {
            nx = cx;
            nz = cz;
          }
        }
    snprintf(buf, sizeof(buf), "%s: casse e bersagli %d, talismani %d, bombe %d, capsula %s; oggetti a meno di 3 caselle dal vuoto %d (il primo %d,%d), lingue di "
             "terra larghe una casella %d (la prima %d,%d)", id, crates, tals, bombs, L.capsule_dyn >= 0 ? "si" : "NO", near_items, ix, iz, necks, nx, nz);
    EXPECT(crates >= (arena ? 3 : 6) && tals >= (arena ? 1 : 2) && bombs >= 2 && L.capsule_dyn >= 0 && near_items == 0 && necks == 0, buf);
    if (!arena) {
      // The giant of the last zone with 5 cm more of radius; the dens far apart, 60 seconds on Titania, the way of the probe.
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      snprintf(buf, sizeof(buf), "%s: bersagli %d (i due piu' vicini a %.1f m), %d secondi, tracciato %d", id, zd.ntargets, (double)closest, zd.task_secs, zd.ntrack);
      EXPECT((k != 0 || (zd.ntargets == 3 && closest >= 12.0f)) && (k != 1 || zd.task_secs == 60) && (k != 2 || (zd.ntrack >= 20 && zd.ntrack <= 31)), buf);
    } else {
      // The yeti on free ground, its four pillars round the ice in the middle, no dead end.
      int bx, bz;
      level_cell(&L, L.boss_pos.x, L.boss_pos.z, &bx, &bz);
      int free_cells = 0, cornered = 0;
      float close = 1e9f, apart = 1e9f;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          free_cells++;
          cornered += ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1) < 2;
        }
      for (int a = 0; a < L.nspires; ++a) {
        close = fminf(close, dist2d(L.boss_pos, L.spire[a]) - L.spire_r[a]);
        for (int b = a + 1; b < L.nspires; ++b) apart = fminf(apart, dist2d(L.spire[a], L.spire[b]));
      }
      snprintf(buf, sizeof(buf), "%s: lo yeti su terreno libero (casella %d), %d pilastri, il piu' vicino a %.1f m da lui, tra loro almeno %.1f; %d caselle libere, vicoli ciechi %d", id,
               L.cell[bz][bx], L.nspires, (double)close, (double)apart, free_cells, cornered);
      EXPECT(L.boss == BOSS_YETI && ground_free(&L, bx, bz) && L.nspires == 4 && close > 3.0f && apart > 8.0f && free_cells >= 600 && cornered == 0, buf);
    }
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (al massimo 27.000), paesaggio lontano %ld (20.000), vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 8000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(ura == 4, "quattro mappe di Urano");
}

TEST_CASE("6f) (0.14) le mappe di Nettuno: a piedi, le correnti in ogni zona e lontane dalle fosse, oggetti lontani dall'orlo, giganti, compiti, l'arena del Kraken "
          "con la fossa e il cerchio di correnti, triangoli") {
  char buf[800];
  int net = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_NETTUNO) continue;
    net++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    static const char* const ID[4] = { "nettuno1", "nettuno2", "nettuno3", "nettuno_boss" };
    static const char* const NAME[4] = { "Il Mare di Diamanti", "Tritone", "La Macchia Scura", "L'Abisso" };
    static const int STYLE[4] = { STYLE_DIAMANTI, STYLE_TRITONE, STYLE_MACCHIA_SCURA, STYLE_ABISSO };
    static const int TIDE[4] = { 30, 25, 30, 0 };
    const int k = net - 1;
    snprintf(buf, sizeof(buf), "Nettuno, mappa %d: %s \"%.39s\" (stile %d), %d caselle di corrente, gira ogni %d secondi", net, id, L.name, L.style, L.flow_cells, L.tide_every);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3) && L.nslides == 0 && L.ice_cells == 0 && L.flow_cells >= (arena ? 120 : 180) &&
               L.tide_every == TIDE[k] && L.tide_held == arena, buf);
    int water = 0;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) water += L.cell[cz][cx] == C_WATER;
    const MapStyleDef& st = map_style(L.style);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d) ne' tane (%d) ne' lava (%d) ne' tempeste ne' sole ne' raffiche ne' correnti (%d)", id, water, L.ndens,
             L.hot_cells, L.ndrafts);
    EXPECT(water == 0 && L.ndens == 0 && L.hot_cells == 0 && L.storm_every == 0 && L.sun_every == 0 && L.flood_every == 0 && L.gust_every == 0 &&
               L.ndrafts == 0 && st.pit_clouds && st.pit_guard && !st.pit_water,
           buf);
    // Every zone on foot from where the players come in, with the exit gate, the spawn points (at least five, on both halves of the
    // zone), at least two thirds of it ground one walks on; a current in every zone.
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz);
      int ground = 0, cells = 0, cut = 0, fx = -1, fz = -1, west = 0, east = 0, ice = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          ice += level_flow(&L, cx, cz) != FLOW_NONE;
          if (!ground_free(&L, cx, cz)) continue;
          ground++;
          if (g_walk[cz][cx] < 0 && !cut++) {
            fx = cx;
            fz = cz;
          }
        }
      for (int q = 0; q < zd.nspawn; ++q) (zd.spawn[q][0] * 2 < zd.x0 + zd.x1 ? west : east)++;
      snprintf(buf, sizeof(buf), "%s, zona %d: terreno %d caselle su %d (%d%%), staccate %d (la prima %d,%d), uscite dei mostri %d (%d a ovest, %d a est), "
               "corrente %d", id, z + 1, ground, cells, 100 * ground / cells, cut, fx, fz, zd.nspawn, west, east, ice);
      EXPECT(cut == 0 && 100 * ground / cells >= 66 && zd.nspawn >= 5 && west >= 2 && east >= 2 && ice >= 40, buf);
    }
    // The currents: floor, off the gates and off the trenches (nobody is carried into one).
    int off = 0;
    float near = 1e9f;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) {
        if (level_flow(&L, cx, cz) == FLOW_NONE) continue;
        off += L.cell[cz][cx] != C_FLOOR;
        for (int z = 0; z < L.H; ++z)
          for (int x = 0; x < L.W; ++x)
            if (L.cell[z][x] == C_PIT || L.cell[z][x] == C_GATE) near = fminf(near, sqrtf((float)((x - cx) * (x - cx) + (z - cz) * (z - cz))) - 0.71f);
      }
    snprintf(buf, sizeof(buf), "%s: corrente non sul terreno %d caselle, a %.1f m dal buco o dal cancello piu' vicino", id, off, (double)near);
    EXPECT(off == 0 && near > 2.0f, buf);
    // Crates, talismans, bombs, the capsule; nothing within 3 cells of the void; no tongues of ground one cell wide.
    int crates = 0, tals = 0, bombs = 0, near_items = 0, ix = -1, iz = -1, necks = 0, nx = -1, nz = -1;
    auto pit_near = [&](int x, int z) {
      for (int q = 0; q < 25; ++q)
        if (cell_type(&L, x + q % 5 - 2, z + q / 5 - 2) == C_PIT) return true;
      return false;
    };
    for (int d = 0; d < L.ndyn; ++d) {
      if (d == L.capsule_dyn) continue;
      crates++;
      if (pit_near(L.dyn[d].cx, L.dyn[d].cz) && !near_items++) {
        ix = L.dyn[d].cx;
        iz = L.dyn[d].cz;
      }
    }
    for (int it = 0; it < L.nitems; ++it) {
      tals += L.items[it].kind == IT_TALISMAN;
      bombs += L.items[it].kind == IT_BOMB;
      if (L.items[it].crate < 0 && pit_near(L.items[it].cx, L.items[it].cz) && !near_items++) {
        ix = L.items[it].cx;
        iz = L.items[it].cz;
      }
    }
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx)
        if (L.zone[cz][cx] >= 0 && ground_free(&L, cx, cz)) {
          const int w = cell_type(&L, cx - 1, cz), e = cell_type(&L, cx + 1, cz), n = cell_type(&L, cx, cz - 1), s = cell_type(&L, cx, cz + 1);
          if (((w == C_PIT && (e == C_PIT || e == C_WALL)) || (w == C_WALL && e == C_PIT) || (n == C_PIT && (s == C_PIT || s == C_WALL)) ||
               (n == C_WALL && s == C_PIT)) &&
              !necks++) {
            nx = cx;
            nz = cz;
          }
        }
    snprintf(buf, sizeof(buf), "%s: casse e bersagli %d, talismani %d, bombe %d, capsula %s; oggetti a meno di 3 caselle dal vuoto %d (il primo %d,%d), lingue di "
             "terra larghe una casella %d (la prima %d,%d)", id, crates, tals, bombs, L.capsule_dyn >= 0 ? "si" : "NO", near_items, ix, iz, necks, nx, nz);
    EXPECT(crates >= (arena ? 3 : 6) && tals >= (arena ? 1 : 2) && bombs >= 2 && L.capsule_dyn >= 0 && near_items == 0 && necks == 0, buf);
    if (!arena) {
      // The giant of the last zone with 5 cm more of radius; the corals far apart, 60 seconds on Triton, the way of the bathyscaphe.
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona", id,
               (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      snprintf(buf, sizeof(buf), "%s: bersagli %d (i due piu' vicini a %.1f m), %d secondi, tracciato %d", id, zd.ntargets, (double)closest, zd.task_secs, zd.ntrack);
      EXPECT((k != 0 || (zd.ntargets == 3 && closest >= 12.0f)) && (k != 1 || zd.task_secs == 60) && (k != 2 || (zd.ntrack >= 20 && zd.ntrack <= 31)), buf);
    } else {
      // The Kraken over the pit in the middle, the ring of currents all round it, no dead end.
      int bx, bz;
      level_cell(&L, L.boss_pos.x, L.boss_pos.z, &bx, &bz);
      int free_cells = 0, cornered = 0, dir[5] = { 0, 0, 0, 0, 0 }, sides = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (level_flow(&L, cx, cz) != FLOW_NONE) {
            const Vec3 p = cell_center(&L, cx, cz);
            sides |= 1 << ((int)((yaw_of(p.x - L.boss_pos.x, p.z - L.boss_pos.z) + D_PI) * (8.0f / D_TWO_PI)) & 7);
            dir[level_flow(&L, cx, cz)]++;
          }
          if (L.zone[cz][cx] != 0 || !ground_free(&L, cx, cz)) continue;
          free_cells++;
          cornered += ground_free(&L, cx + 1, cz) + ground_free(&L, cx - 1, cz) + ground_free(&L, cx, cz + 1) + ground_free(&L, cx, cz - 1) < 2;
        }
      snprintf(buf, sizeof(buf), "%s: il Kraken nella fossa (casella %d); la corrente gira tutto attorno (%d ottavi; %d est, %d ovest, %d nord, %d sud); %d caselle libere, vicoli ciechi %d", id,
               L.cell[bz][bx], __builtin_popcount((unsigned)sides), dir[FLOW_E], dir[FLOW_O], dir[FLOW_N], dir[FLOW_S], free_cells, cornered);
      EXPECT(L.boss == BOSS_KRAKEN && L.cell[bz][bx] == C_PIT && sides == 255 && dir[FLOW_E] >= 20 && dir[FLOW_O] >= 20 && dir[FLOW_N] >= 20 && dir[FLOW_S] >= 20 && free_cells >= 550 && cornered == 0, buf);
    }
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (al massimo 27.000), paesaggio lontano %ld (20.000), vertici persi %d", id, tris, far_tris,
             mesh_overflow_count());
    EXPECT(tris >= 8000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(net == 4, "quattro mappe di Nettuno");
}

TEST_CASE("7) le mappe di Venere: a piedi senza scottarsi, isole, voragini, giganti, compiti, la lava che sale, l'arena, triangoli") {
  char buf[700];
  int venus = 0;
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    Level& L = g_lv;
    if (!level_parse(&L, MAP_TEXTS[i].text, err, sizeof(err)) || L.world != WORLD_VENERE) continue;
    venus++;
    const char* id = MAP_TEXTS[i].id;
    const bool arena = L.boss != BOSS_NONE;
    // The four maps of the contract, in order, each in its style.
    static const char* const ID[4] = { "venere1", "venere2", "venere3", "venere_boss" };
    static const char* const NAME[4] = { "Le Cupole", "Baltis Vallis", "Maxwell Montes", "Maat Mons" };
    static const int STYLE[4] = { STYLE_CUPOLE, STYLE_VALLIS, STYLE_MAXWELL, STYLE_MAAT };
    const int k = venus - 1;
    snprintf(buf, sizeof(buf), "Venere, mappa %d: %s \"%.39s\" (stile %d)", venus, id, L.name, L.style);
    EXPECT(k < 4 && !strcmp(id, ID[k]) && !strcmp(L.name, NAME[k]) && L.style == STYLE[k] && arena == (k == 3), buf);
    // Dry and hot: no water (the pits are chasms of ash), no dens, no sand storms; lava with its crust on every
    // map, acid on the three of the journey. The lava rises as the "piena:" line says or, without one, as the
    // style says: on the three maps (one every 20-120 s), never on its own in the arena (only when the dragon
    // makes it rise).
    int water = 0, lava = 0, acid = 0, crust = 0, every = -1, len = -1;
    for (int cz = 0; cz < L.H; ++cz)
      for (int cx = 0; cx < L.W; ++cx) {
        const int c = L.cell[cz][cx];
        water += c == C_WATER;
        lava += c == C_LAVA;
        acid += c == C_ACID;
        crust += c == C_CRUST;
      }
    const bool line = flood_line(MAP_TEXTS[i].text, &every, &len);
    const MapStyleDef& st = map_style(L.style);
    snprintf(buf, sizeof(buf), "%s: niente acqua (%d caselle) ne' tane (%d) ne' tempeste (%d); lava %d, acido %d, crosta %d (in tutto %d); "
             "riga \"piena:\" %s (%d %d), stile %d %d: la lava sale ogni %d s per %d", id, water, L.ndens, L.storm_every, lava, acid, crust,
             L.hot_cells, line ? "si'" : "no", every, len, st.flood_every, st.flood_len, L.flood_every, L.flood_len);
    EXPECT(water == 0 && L.ndens == 0 && L.storm_every == 0 && !st.pit_water && lava > 0 && crust > 0 && (arena || acid > 0) &&
               L.hot_cells == lava + acid + crust &&
               (line ? L.flood_every == every && L.flood_len == len : L.flood_every == st.flood_every && L.flood_len == st.flood_len) &&
               (arena ? L.flood_every == 0 : L.flood_every >= 20 && L.flood_every <= 120 && L.flood_len >= 3),
           buf);
    // The "piena:" line is written in the three maps, as the style would have it (one every 35 s on Le Cupole, 30 in
    // Baltis Vallis, where it rises often, 50 on Maxwell Montes, the crust lava for 8 s), and read as it is written;
    // none in the arena, where the dragon makes it rise.
    {
      static const int EVERY[3] = { 35, 30, 50 };
      snprintf(buf, sizeof(buf), "%s: riga \"piena: %d %d\" %s", id, every, len, line ? "scritta" : "assente");
      EXPECT(arena ? !line : k < 3 && line && every == EVERY[k] && len == 8 && every == st.flood_every && len == st.flood_len, buf);
    }
    // Every zone on foot without getting burnt: the free ground off the lava, the acid and the crust (the crust
    // burns while the lava rises) all in one piece reached from where the players come in, but for the islands
    // in the lava a jump away; the exit gate, the spawn points (at least five, on both halves of the zone, away
    // from the entrance), the items, the capsule, the targets of the task and the whole track of the balloon,
    // with a cool side all along it, reached that way too. No corridors (at least 78% of the zone is free
    // ground), and what burns at most a third of it.
    for (int z = 0; z < L.nzones; ++z) {
      const ZoneDef& zd = L.zones[z];
      int sx, sz;
      level_cell(&L, zd.start[0].x, zd.start[0].z, &sx, &sz);
      walk_from(&L, z, sx, sz, true);
      int cool = 0, hot = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != z) continue;
          cells++;
          if (!ground_free(&L, cx, cz)) continue;
          if (cell_hot(L.cell[cz][cx])) hot++;
          else cool++;
        }
      int cut = 0, fx = -1, fz = -1;
      const int isl = islands_of(&L, z, &cut, &fx, &fz);
      bool gate = zd.exit_gate < 0;
      if (zd.exit_gate >= 0) {
        const Gate& gt = L.gates[zd.exit_gate];
        for (int y = gt.z0; y <= gt.z1; ++y)
          for (int x = gt.x0; x <= gt.x1; ++x) gate |= near_walked(&L, x, y);
      }
      int spawn_ok = 0, west = 0, east = 0, near_start = 0;
      const float mid = 0.5f * (zd.wx0 + zd.wx1);
      for (int s = 0; s < zd.nspawn; ++s) {
        const int x = zd.spawn[s][0], y = zd.spawn[s][1];
        spawn_ok += g_walk[y][x] >= 0;
        const Vec3 c = cell_center(&L, x, y);
        (c.x < mid ? west : east)++;
        for (int p = 0; p < 4; ++p) near_start += dist2d(c, zd.start[p]) < 6.0f;
      }
      int items_ok = 0, items = 0;
      for (int it = 0; it < L.nitems; ++it) {
        const MapItem& mi = L.items[it];
        if (mi.zone != z) continue;
        items++;
        items_ok += g_walk[mi.cz][mi.cx] >= 0 || near_walked(&L, mi.cx, mi.cz) ||
                    (L.cell[mi.cz][mi.cx] == C_PLATFORM && plat_reached(&L, mi.cx, mi.cz));
      }
      bool capsule = true;
      if (L.capsule_dyn >= 0 && L.dyn[L.capsule_dyn].zone == z) capsule = near_walked(&L, L.dyn[L.capsule_dyn].cx, L.dyn[L.capsule_dyn].cz);
      int targets_ok = 0, track_ok = 0;
      for (int t = 0; t < zd.ntargets; ++t) targets_ok += near_walked(&L, L.dyn[zd.target[t]].cx, L.dyn[zd.target[t]].cz);
      for (int t = 0; t < zd.ntrack; ++t) {
        const int x = zd.track[t][0], y = zd.track[t][1];
        const int t1 = t + 1 < zd.ntrack ? t + 1 : (t > 0 ? t - 1 : t);
        const int dx = zd.track[t1][0] - x, dy = zd.track[t1][1] - y;
        track_ok += (g_walk[y][x] >= 0 || near_walked(&L, x, y)) && (cool_ground(&L, x - dy, y + dx) || cool_ground(&L, x + dy, y - dx));
      }
      snprintf(buf, sizeof(buf), "%s, zona %d: %d caselle a terra che non bruciano tutte raggiunte a piedi senza scottarsi (staccate %d, la "
               "prima %d,%d; isole a un salto %d), %d che bruciano, su %d; cancello d'uscita %s, %d punti m raggiunti su %d (ovest %d, est %d, "
               "vicini all'entrata %d), oggetti %d su %d, capsula %s, bersagli %d su %d, tracciato %d caselle su %d",
               id, z + 1, cool, cut, fx, fz, isl, hot, cells, gate ? "si" : "NO", spawn_ok, zd.nspawn, west, east, near_start, items_ok, items,
               capsule ? "si" : "NO", targets_ok, zd.ntargets, track_ok, zd.ntrack);
      EXPECT(cut == 0 && gate && spawn_ok == zd.nspawn && zd.nspawn >= 5 && west > 0 && east > 0 && near_start == 0 && items_ok == items &&
                 capsule && targets_ok == zd.ntargets && track_ok == zd.ntrack && (arena || zd.nwaves >= 2) &&
                 (float)(cool + hot) >= 0.78f * (float)cells && hot * 3 <= cool + hot,
             buf);
    }
    // Chasms: walking round each one on the cool ground never leaves its zone.
    const int ng = groups_of(&L, C_PIT);
    int round_ok = 0;
    for (int gi = 0; gi < ng; ++gi) {
      int rim[256][2], nr = 0, zone = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (g_grp[cz][cx] != gi) continue;
          zone = L.zone[cz][cx];
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          for (int d = 0; d < 4; ++d) {
            const int x = cx + D[d][0], y = cz + D[d][1];
            if (!cool_ground(&L, x, y) || nr >= 256) continue;
            bool dup = false;
            for (int r = 0; r < nr; ++r) dup |= rim[r][0] == x && rim[r][1] == y;
            if (!dup) {
              rim[nr][0] = x;
              rim[nr][1] = y;
              nr++;
            }
          }
        }
      if (nr == 0) continue;
      walk_from(&L, zone, rim[0][0], rim[0][1], true);
      bool all = true;
      for (int r = 0; r < nr; ++r) all &= g_walk[rim[r][1]][rim[r][0]] >= 0;
      round_ok += all;
    }
    snprintf(buf, sizeof(buf), "%s: %d voragini, %d si girano a piedi senza scottarsi", id, ng, round_ok);
    EXPECT(round_ok == ng, buf);
    // The giant of the last zone: the loader's check redone with 5 cm more of radius (room to spare).
    if (L.miniboss >= 0 && !MONS[L.miniboss].flying) {
      static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
      static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
      const int zone = L.nzones - 1;
      const float r = level_miniboss_r(L.miniboss) + 0.05f;
      level_fit_grid(&L, zone, r, FIT_EDGE, fit);
      level_fit_part(&L, fit, -1, queue);
      int bad = 0, cells = 0;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != zone || level_blocks(&L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          cells++;
          const Vec3 c = cell_center(&L, cx, cz);
          bad += !level_fit_near(&L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH);
        }
      snprintf(buf, sizeof(buf), "%s: il mini-boss largo %.2f m (5 cm di raggio in piu') arriva vicino a %d caselle su %d dell'ultima zona",
               id, (double)(2.0f * r), cells - bad, cells);
      EXPECT(bad == 0 && cells > 400, buf);
    }
    // The tasks and the mini-bosses of the contract: the chimneys on Le Cupole, 60 seconds in Baltis Vallis, the
    // balloon on Maxwell Montes; the fire salamander, the acid flower, the mountain turtle.
    if (!arena) {
      static const int TASK[3] = { TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };
      static const int MINI[3] = { MO_SALAMANDRA, MO_SPUTACIDO, MO_TARTARUGA };
      snprintf(buf, sizeof(buf), "%s: compito della zona 2 %d (%d s), bersagli %d, tracciato %d, mini-boss %s", id, L.zones[1].task,
               L.zones[1].task_secs, L.zones[1].ntargets, L.zones[1].ntrack, L.miniboss >= 0 ? MONS[L.miniboss].word : "nessuno");
      EXPECT(k < 3 && L.nzones >= 3 && L.zones[1].task == TASK[k] && L.miniboss == MINI[k] && (k != 1 || L.zones[1].task_secs == 60), buf);
    }
    // What the design of each map relies on.
    if (L.style == STYLE_CUPOLE) {
      // the chimneys far apart (the team must move); the pancake domes (free-standing blocks of walls, at least six);
      // the narrow river of zone 1 that one jumps: columns where it is two cells of lava between two of crust, with
      // cool ground beyond, a jump that saves at least 10 m on foot (while the lava is up the crust burns too: four
      // cells, no jump); in the zone of the fire salamander a pool of lava where it can dive (3 x 3 cells)
      const ZoneDef& zd = L.zones[1];
      float closest = 1e9f;
      for (int a = 0; a < zd.ntargets; ++a)
        for (int b = a + 1; b < zd.ntargets; ++b)
          closest = fminf(closest, dist2d(cell_center(&L, L.dyn[zd.target[a]].cx, L.dyn[zd.target[a]].cz),
                                          cell_center(&L, L.dyn[zd.target[b]].cx, L.dyn[zd.target[b]].cz)));
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int domes = big_blocks(&L, 2, &bx, &bz, &bw, &bh);
      int jumps = 0, saved = 0;
      for (int cx = L.zones[0].x0; cx <= L.zones[0].x1; ++cx)
        for (int cz = L.zones[0].z0; cz + 5 <= L.zones[0].z1; ++cz) {
          if (L.zone[cz][cx] != 0 || !cool_ground(&L, cx, cz) || L.cell[cz + 1][cx] != C_CRUST || L.cell[cz + 2][cx] != C_LAVA ||
              L.cell[cz + 3][cx] != C_LAVA || L.cell[cz + 4][cx] != C_CRUST || !cool_ground(&L, cx, cz + 5))
            continue;
          jumps++;
          walk_from(&L, 0, cx, cz, true);
          const int w = g_walk[cz + 5][cx];
          saved = w > saved ? w : saved;
        }
      int pools = 0;
      const int lz = L.nzones - 1;
      for (int cz = L.zones[lz].z0; cz + 2 <= L.zones[lz].z1; ++cz)
        for (int cx = L.zones[lz].x0; cx + 2 <= L.zones[lz].x1; ++cx) {
          bool all = true;
          for (int k2 = 0; k2 < 9; ++k2) all &= L.cell[cz + k2 / 3][cx + k2 % 3] == C_LAVA;
          pools += all;
        }
      snprintf(buf, sizeof(buf), "%s: %d camini, i due piu' vicini a %.1f m (almeno 12); %d cupole; il fiume della zona 1 si salta in %d colonne "
               "(a piedi fino a %d m di giro); nella zona della salamandra di fuoco %d quadrati di lava 3x3", id, zd.ntargets, (double)closest, domes,
               jumps, saved, pools);
      EXPECT(zd.ntargets == 3 && closest >= 12.0f && domes >= 6 && jumps >= 3 && saved >= 10 && pools >= 1, buf);
    }
    if (L.style == STYLE_VALLIS) {
      // the channel crosses every zone from its bottom row to its top one and only the bridges cross it: without them
      // every zone falls in two pieces, with at least two bridges; much crust on its banks (the lava rises often:
      // the channel widens); in the 60 seconds one holds out a whole flood always comes (at most every + 5 s of
      // wait, 3 of announcement, the crust lava)
      bool cross = true;
      int least_pieces = 99, least_bridges = 99;
      for (int z = 0; z < L.nzones; ++z) {
        const ZoneDef& zd = L.zones[z];
        bool top = false, bottom = false;
        for (int cx = zd.x0; cx <= zd.x1; ++cx) {
          top |= L.cell[zd.z0][cx] == C_LAVA;
          bottom |= L.cell[zd.z1][cx] == C_LAVA;
        }
        cross &= top && bottom;
        int nb = 0;
        const int pieces = without_lava_bridges(&L, z, &nb);
        least_pieces = pieces < least_pieces ? pieces : least_pieces;
        least_bridges = nb < least_bridges ? nb : least_bridges;
      }
      snprintf(buf, sizeof(buf), "%s: il canale attraversa ogni zona (%s); senza i ponti ogni zona si divide in almeno %d pezzi, con almeno %d ponti; "
               "crosta %d per %d di lava; in %d secondi una piena intera (al piu' %d s di attesa, 3 di annuncio, %d di crosta che brucia)", id,
               cross ? "si'" : "NO", least_pieces, least_bridges, crust, lava, L.zones[1].task_secs, L.flood_every + 5, L.flood_len);
      EXPECT(cross && least_pieces >= 2 && least_bridges >= 2 && crust * 10 >= lava * 6 && L.zones[1].task_secs >= L.flood_every + 5 + 3 + L.flood_len,
             buf);
    }
    if (L.style == STYLE_MAXWELL) {
      // beside the balloon's rails no lava, acid or crust and no chasm (not even on the diagonal: whoever escorts it
      // walks beside it), the room to walk is checked above; the peaks (free-standing blocks of at least 3 x 3); a
      // lake of acid in the valley of every zone
      const ZoneDef& zd = L.zones[1];
      int near_hot = 0, least_acid = 1 << 30;
      for (int t = 0; t < zd.ntrack; ++t)
        for (int k2 = 0; k2 < 9; ++k2) {
          const int c = cell_type(&L, zd.track[t][0] + k2 % 3 - 1, zd.track[t][1] + k2 / 3 - 1);
          near_hot += cell_hot(c) || c == C_PIT;
        }
      int bx = 0, bz = 0, bw = 0, bh = 0;
      const int peaks = big_blocks(&L, 3, &bx, &bz, &bw, &bh);
      for (int z = 0; z < L.nzones; ++z) {
        const int a = biggest_group(&L, z, C_ACID);
        least_acid = a < least_acid ? a : least_acid;
      }
      snprintf(buf, sizeof(buf), "%s: accanto ai binari del pallone (%d caselle) lava, acido, crosta o voragini %d; %d vette; in ogni zona un lago "
               "d'acido di almeno %d caselle", id, zd.ntrack, near_hot, peaks, least_acid);
      EXPECT(zd.ntrack >= 20 && near_hot == 0 && peaks >= 3 && least_acid >= 8, buf);
    }
    if (arena) {
      // the shore of the lake near everyone: from every cell of cool ground a cell of the lake that touches the ground
      // (where the dragon comes out) within 9 m; room for four heroes on the cool ground; the crust all round the
      // lake (it burns when the dragon makes the lava rise)
      int cool = 0, far = 0;
      float worst = 0.0f;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          if (L.zone[cz][cx] != 0 || !cool_ground(&L, cx, cz)) continue;
          cool++;
          float best = 1e9f;
          for (int z2 = 0; z2 < L.H; ++z2)
            for (int x2 = 0; x2 < L.W; ++x2) {
              if (!lake_shore(&L, x2, z2)) continue;
              const float dx = (float)(x2 - cx), dz = (float)(z2 - cz);
              best = fminf(best, sqrtf(dx * dx + dz * dz));
            }
          worst = fmaxf(worst, best);
          far += best > 9.0f;
        }
      snprintf(buf, sizeof(buf), "%s: la riva del lago al piu' a %.1f m da ogni casella che non brucia (%d oltre 9 m); %d caselle che non bruciano; "
               "crosta %d", id, (double)worst, far, cool, crust);
      EXPECT(far == 0 && cool >= 400 && crust >= 30, buf);
    }
    if (arena) {
      // The dragon starts under the lava where B is, in a lake of at least 60 cells of lava, with room around it
      // (30 cm more); at least two islands, a jump from the shore; on the way round the lake no cell of cool
      // ground with fewer than two cool sides (no dead end).
      const float r = BOSSES[BOSS_DRAGO].r;
      int bx = 0, bz = 0;
      level_cell(&L, L.boss_pos.x, L.boss_pos.z, &bx, &bz);
      const bool room = level_fits(&L, 0, L.boss_pos.x, L.boss_pos.z, r + 0.3f);
      groups_of(&L, C_LAVA);
      const int lake = g_grp[bz][bx];
      int lake_cells = 0, cornered = 0, kx = -1, kz = -1;
      for (int cz = 0; cz < L.H; ++cz)
        for (int cx = 0; cx < L.W; ++cx) {
          lake_cells += lake >= 0 && g_grp[cz][cx] == lake;
          if (L.zone[cz][cx] != 0 || !cool_ground(&L, cx, cz)) continue;
          const int sides =
              cool_ground(&L, cx + 1, cz) + cool_ground(&L, cx - 1, cz) + cool_ground(&L, cx, cz + 1) + cool_ground(&L, cx, cz - 1);
          if (sides < 2) {
            if (!cornered) {
              kx = cx;
              kz = cz;
            }
            cornered++;
          }
        }
      int sx, sz, cut = 0, fx = -1, fz = -1;
      level_cell(&L, L.zones[0].start[0].x, L.zones[0].start[0].z, &sx, &sz);
      walk_from(&L, 0, sx, sz, true);
      const int isl = islands_of(&L, 0, &cut, &fx, &fz);
      snprintf(buf, sizeof(buf), "%s: il drago (raggio %.1f) parte sotto la lava dove e' B (%s), con 30 cm in piu' %s, in un lago di %d caselle; "
               "isole a un salto %d (staccate %d); vicoli ciechi %d (il primo %d,%d)", id, (double)r, L.cell[bz][bx] == C_LAVA ? "si'" : "NO",
               room ? "si'" : "NO", lake_cells, isl, cut, cornered, kx, kz);
      EXPECT(L.boss == BOSS_DRAGO && L.cell[bz][bx] == C_LAVA && room && lake_cells >= 60 && isl >= 2 && cut == 0 && cornered == 0, buf);
    }
    // Static geometry of the map in its style: within the budget (docs/LAVORARE.md).
    LevelMeshes* lm = (LevelMeshes*)calloc(1, sizeof(LevelMeshes));
    level_build_mesh(L, lm);
    long tris = 0, far_tris = 0;
    for (int c = 0; c < lm->nchunks; ++c) tris += lm->chunk[c].nt;
    for (int c = 0; c < lm->nscenery; ++c) far_tris += lm->scenery[c].nt;
    level_meshes_free(lm);
    free(lm);
    snprintf(buf, sizeof(buf), "%s: geometria fissa %ld triangoli (tra 18.000 e 27.000), paesaggio lontano %ld, vertici persi %d", id,
             tris, far_tris, mesh_overflow_count());
    EXPECT(tris >= 18000 && tris <= 27000 && far_tris <= 20000 && mesh_overflow_count() == 0, buf);
  }
  EXPECT(venus == 4, "quattro mappe di Venere");
}

// --- 8) the LEGGIMI of the maps --------------------------------------------------------------------------

TEST_CASE("8) LEGGIMI delle mappe: tutte le mappe e tutti gli stili, nel loro ordine") {
  static char text[65536];
  FILE* f = fopen("maps/LEGGIMI.txt", "rb");
  const size_t n = f ? fread(text, 1, sizeof(text) - 1, f) : 0;
  if (f) fclose(f);
  text[n] = 0;
  char buf[400];
  EXPECT(n > 1000, "maps/LEGGIMI.txt si legge (le prove partono dalla cartella del repository)");
  if (n == 0) return;
  // The maps of the campaign, in their order planet by planet ("venere1.txt Le Cupole, venere2.txt ..."); those of
  // Mars, of Venus, of Mercury and of Jupiter with their name as the map has it (the others are written without the accents).
  const char* at = text;
  int listed = 0, prev_world = -1;
  char missing[160] = "";
  for (int i = 0; i < MAP_TEXT_COUNT; ++i) {
    char err[200];
    if (!level_parse(&g_lv, MAP_TEXTS[i].text, err, sizeof(err))) continue;
    if (g_lv.world != prev_world) at = text;            // every planet has its own list
    prev_world = g_lv.world;
    char want[64];
    snprintf(want, sizeof(want), "%s.txt", MAP_TEXTS[i].id);
    const char* p = strstr(at, want);
    bool name_ok = true;
    if (g_lv.world == WORLD_VENERE || g_lv.world == WORLD_MARTE || g_lv.world == WORLD_MERCURIO || g_lv.world == WORLD_GIOVE) {
      char named[160];
      snprintf(named, sizeof(named), "%s.txt %s", MAP_TEXTS[i].id, g_lv.name);
      name_ok = p && !strncmp(p, named, strlen(named));
    }
    if (p && name_ok) {
      listed++;
      at = p + strlen(want);
    } else if (!missing[0]) {
      snprintf(missing, sizeof(missing), " (manca o fuori posto: %s %s)", want, g_lv.name);
    }
  }
  snprintf(buf, sizeof(buf), "le %d mappe della campagna sono nel LEGGIMI, nel loro ordine, con il loro nome: %d%s", MAP_TEXT_COUNT, listed, missing);
  EXPECT(listed == MAP_TEXT_COUNT, buf);
  // The styles: in the line "stile:" of the header and each one with its description ("  cupole       ..."), in the
  // order of the table; no placeholder left.
  const char* head = strstr(text, "stile: piramidi");
  const char* desc = strstr(text, "COME SI VEDONO NEGLI STILI");
  int in_head = 0, described = 0;
  char miss[80] = "";
  const char* ph = head;
  const char* pd = desc;
  for (int k = 0; k < NSTYLES && head && desc; ++k) {
    char line[48];
    snprintf(line, sizeof(line), "\n  %s ", MAP_STYLES[k].word);
    const char* a = strstr(ph + 1, MAP_STYLES[k].word);
    const char* b = strstr(pd, line);
    if (a && a < desc) {
      in_head++;
      ph = a;
    } else if (!miss[0]) {
      snprintf(miss, sizeof(miss), " (stile: %s)", MAP_STYLES[k].word);
    }
    if (b) {
      described++;
      pd = b + 1;
    } else if (!miss[0]) {
      snprintf(miss, sizeof(miss), " (descrizione: %s)", MAP_STYLES[k].word);
    }
  }
  snprintf(buf, sizeof(buf), "i %d stili nella riga \"stile:\" (%d) e descritti (%d), nell'ordine della tabella, senza segnaposto%s", NSTYLES, in_head,
           described, miss);
  EXPECT(head && desc && in_head == NSTYLES && described == NSTYLES && !strstr(text, "SEGNAPOSTO"), buf);
}

// --- hand-made test maps (PUPAZZI_MAPS directory: they replace terra1) -----------------------------

static const char* const MAP_ACQUA =
  "nome: Prova acqua\nmondo: terra\nstile: piramidi\nzona 1: scorpioni 1\nzona 2: scorpioni 1\n---\n"
  "###############\n"
  "#.............#\n"
  "#.............#\n"
  "#.........~~~.#\n"
  "######GGG######\n"
  "#.........~~~.#\n"
  "#.........~~~.#\n"
  "#....,12,.....#\n"
  "#....,34,...T.#\n"
  "###############\n";

static const char* const MAP_CENOTE =
  "nome: Prova cenote\nmondo: terra\nstile: chichenitza\nzona 1: scorpioni 1\n---\n"
  "#################\n"
  "#...............#\n"
  "#...OOO.........#\n"
  "#...OOO....O....#\n"
  "#...OOO....O....#\n"
  "#..........O....#\n"
  "#..x............#\n"
  "#...............#\n"
  "#......,,,......#\n"
  "#......,12,.....#\n"
  "#......,34,.....#\n"
  "#......,,,......#\n"
  "#################\n";

static void use_custom(const char* text) {
  char path[160];
  snprintf(path, sizeof(path), "%s/terra1.txt", g_base);
  FILE* f = fopen(path, "wb");
  if (f) {
    fputs(text, f);
    fclose(f);
  }
  setenv("PUPAZZI_MAPS", g_base, 1);
}
static void no_custom(void) {
  char path[160];
  snprintf(path, sizeof(path), "%s/terra1.txt", g_base);
  unlink(path);
  unsetenv("PUPAZZI_MAPS");
}

TEST_CASE("4) mappe di prova: acqua contro il muro tra due zone, cenote, casse, cancelli") {
  char buf[400], why[200];
  {
    // The 0.5 bug: water against the wall on both sides. Jump towards the water of zone 1 from
    // every side: you do not get into it and do not pass into zone 2.
    use_custom(MAP_ACQUA);
    fresh(0, 1);
    EXPECT(!strcmp(g.L.name, "Prova acqua") && g.L.nzones == 2, "la mappa di prova con l'acqua si carica");
    bool ok = true;
    why[0] = 0;
    for (int k = 0; k < 12 && ok; ++k) {
      put(0, 9 + (k % 5), 7);
      const Vec3 t = cell_center(&g.L, 10 + (k % 3), 3);
      ok = run_at(0, t.x, t.z, 240, k % 3, why, sizeof(why));
    }
    snprintf(buf, sizeof(buf), "salti continui verso l'acqua contro il muro: si resta nella zona 1%s%s", ok ? "" : ": ", why);
    EXPECT(ok, buf);
    // The trampoline launches towards the water: the flight stops at the bank as against a wall.
    {
      put(0, 12, 8);
      bool okt = true, launched = false;
      for (int k = 0; k < 90 && okt; ++k) {
        memset(g_pads, 0, sizeof(g_pads));
        g_pads[0].ly = -1.0f;
        const float y0 = g.pl[0].pos.y;
        game_update(g, g_pads);
        quiet();
        if (g.pl[0].tramp_t > 0) launched = true;
        char what[200];
        if (overlaps(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, y0, what, sizeof(what)) || level_zone_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) != 0) okt = false;
      }
      snprintf(buf, sizeof(buf), "trampolino verso l'acqua: lanciato (%s), il volo si ferma alla riva", launched ? "si" : "no");
      EXPECT(okt && launched, buf);
    }
    // Body forced inside the water (as in 0.5) surrounded by water and wall: the push never sends
    // it inside the wall.
    float x = cell_center(&g.L, 11, 5).x, z = cell_center(&g.L, 11, 5).z - 0.42f;   // near the wall
    const float x0 = x, z0 = z;
    level_push_out(&g.L, &x, &z, 0.0f, PL_R, PL_STEP, BODY_WALK);
    int cx, cz;
    level_cell(&g.L, x, z, &cx, &cz);
    snprintf(buf, sizeof(buf), "spinta da dentro l'acqua: il centro resta fuori dai muri (casella %d,%d tipo %d)", cx, cz, g.L.cell[cz][cx]);
    EXPECT(g.L.cell[cz][cx] != C_WALL && g.L.zone[cz][cx] == 0, buf);
    (void)x0;
    (void)z0;
    // The guard: you do not get inside an obstacle, you go back where you were.
    float gx = cell_center(&g.L, 9, 5).x, gz = cell_center(&g.L, 9, 5).z;
    const float ox = gx, oz = gz;
    gx += 1.0f;   // inside the water
    const bool took = level_body_guard(&g.L, ox, oz, &gx, &gz, 0.0f, PL_R, PL_STEP, BODY_WALK);
    EXPECT(!took && level_body_ok(&g.L, gx, gz, 0.0f, PL_R, PL_STEP, BODY_WALK), "level_body_guard rifiuta lo spostamento dentro l'acqua");
    // Whoever flies passes over the water.
    EXPECT(level_body_ok(&g.L, cell_center(&g.L, 11, 5).x, cell_center(&g.L, 11, 5).z, 0.0f, 0.26f, PL_STEP, BODY_FLY),
           "chi vola passa sopra l'acqua");
    // Gate: someone left in the passage when zone 2 starts is brought back inside.
    clear_zone();
    put(0, 7, 3);
    for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == 1); ++k) game_update(g, g_pads);
    quiet();
    for (int k = 0; k < 60; ++k) game_update(g, g_pads);
    const int zz = level_zone_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    snprintf(buf, sizeof(buf), "zona 2 cominciata e cancello chiuso: G1 nella zona 2 (zona %d)", zz + 1);
    EXPECT(g.zone == 1 && zz == 1 && level_body_ok(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, 0.0f, PL_R, PL_STEP, BODY_WALK), buf);
  }
  {
    use_custom(MAP_CENOTE);
    fresh(0, 1);
    EXPECT(!strcmp(g.L.name, "Prova cenote"), "la mappa di prova con il cenote si carica");
    // down inside the cenote: a life is lost (alone: the zone is replayed)
    Player& p = g.pl[0];
    put(0, 5, 6);
    const int lives = p.lives;
    int f = 0;
    for (; f < 200 && p.alive; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      g_pads[0].ly = -1.0f;
      game_update(g, g_pads);
      quiet();
    }
    int cx = -1, cz = -1;
    level_cell(&g.L, p.pos.x, p.pos.z, &cx, &cz);
    snprintf(buf, sizeof(buf), "camminando nel cenote si cade: vite %d -> %d, casella %d,%d, \"%s\"", lives, p.lives, cx, cz, g.msg);
    EXPECT(!p.alive && p.lives == lives - 1 && g.L.cell[cz][cx] == C_PIT && g.phase == PH_WIPE, buf);
    for (int k = 0; k < 30; ++k) game_update(g, g_pads);
    snprintf(buf, sizeof(buf), "affonda sotto l'acqua del pozzo (quota %.2f)", p.pos.y);
    EXPECT(p.pos.y < -1.0f, buf);
    for (int k = 0; k < WIPE_ZONE_FRAMES + 5; ++k) game_update(g, g_pads);
    quiet();
    EXPECT(p.alive && !level_pit_near(&g.L, p.pos.x, p.pos.z, PL_R + 0.5f), "si riparte dalla partenza della zona, lontano dal pozzo");
    // over the narrow cenote (one cell) you jump without falling
    put(0, 10, 4);
    p.yaw = D_HALF_PI;
    bool fell = false, over = false;
    for (int k = 0; k < 60; ++k) {
      memset(g_pads, 0, sizeof(g_pads));
      g_pads[0].lx = 1.0f;
      if (k < 30) g_pads[0].btn = (uint16_t)(1u << PAD_R2);
      game_update(g, g_pads);
      quiet();
      if (!p.alive) fell = true;
      if (level_pit_at(&g.L, p.pos.x, p.pos.z)) over = true;
      if (p.pos.x > cell_center(&g.L, 12, 4).x + 0.3f) break;
    }
    level_cell(&g.L, p.pos.x, p.pos.z, &cx, &cz);
    snprintf(buf, sizeof(buf), "salto sopra il cenote largo una casella: passato (casella %d,%d), mai caduto", cx, cz);
    EXPECT(over && !fell && p.alive && cx >= 12, buf);
    // on the rim (center outside the pit's cell) you do not fall: the rim is the cell's edge
    put(0, 7, 3);
    p.pos.x = cell_center(&g.L, 7, 3).x - 0.45f;     // 5 cm from the pit
    for (int k = 0; k < 30; ++k) {
      memset(g_pads, 0, sizeof(g_pads));
      game_update(g, g_pads);
      quiet();
    }
    EXPECT(p.alive, "sull'orlo del cenote, col centro fuori, si resta in piedi");
    // the monster pushed in falls and is defeated (the kill goes to whoever pushed it)
    put(0, 9, 8);
    const int kills = p.kills;
    Vec3 at = cell_center(&g.L, 7, 3);
    monster_spawn(g, MO_SCORPIONE, false, &at);
    int mk = -1;
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive) mk = k;
    bool dead = false;
    if (mk >= 0) {
      g.mo[mk].rise = 0;
      g.mo[mk].hp = g.mo[mk].hp_max = 1000.0f;
      g.spawn_wait = 1000000;
      damage_monster(g, mk, 1.0f, 0, v3(-1, 0, 0), 9.0f, false);
      for (int k = 0; k < 60 && g.mo[mk].alive; ++k) {
        memset(g_pads, 0, sizeof(g_pads));
        game_update(g, g_pads);
        g.spawn_wait = 1000000;
        memset(g.spawn_left, 0, sizeof(g.spawn_left));
      }
      dead = !g.mo[mk].alive;
    }
    snprintf(buf, sizeof(buf), "mostro spinto nel cenote: sconfitto (%s), la vittoria va a G1 (%d -> %d)", dead ? "si" : "no", kills, p.kills);
    EXPECT(dead && p.kills == kills + 1, buf);
    // and one walking on its own does not go in: it chases a player on the other side of the pit
    quiet();
    put(0, 2, 3);
    at = cell_center(&g.L, 8, 3);
    monster_spawn(g, MO_SCORPIONE, false, &at);
    mk = -1;
    for (int k = 0; k < MAX_MONSTERS; ++k)
      if (g.mo[k].alive) mk = k;
    bool alive = mk >= 0;
    if (alive) {
      g.mo[mk].rise = 0;
      for (int k = 0; k < 300; ++k) {
        memset(g_pads, 0, sizeof(g_pads));
        g.pl[0].invuln = 1000;
        game_update(g, g_pads);
        g.spawn_wait = 1000000;
        memset(g.spawn_left, 0, sizeof(g.spawn_left));
        if (!g.mo[mk].alive) { alive = false; break; }
      }
    }
    EXPECT(alive, "un mostro che cammina non entra nel cenote da solo (lo gira)");
    // two players: whoever falls comes back next to the teammate, never on the pit or next to it
    quiet();
    fresh(0, 2);
    put(0, 7, 3);
    g.pl[0].pos.x -= 0.4f;                       // G1 on the rim
    put(1, 5, 6);
    for (int k = 0; k < 200 && g.pl[1].alive; ++k) {
      memset(g_pads, 0, sizeof(g_pads));
      g_pads[1].ly = -1.0f;
      game_update(g, g_pads);
      quiet();
      g.pl[0].invuln = 1000;
    }
    snprintf(buf, sizeof(buf), "in due: G2 cade nel cenote (\"%s\")", g.msg);
    EXPECT(!g.pl[1].alive && strstr(g.msg, "CENOTE") != NULL, buf);
    bool back = false, safe = true;
    for (int k = 0; k < RESPAWN_FRAMES + 200; ++k) {
      memset(g_pads, 0, sizeof(g_pads));
      if (k == RESPAWN_FRAMES + 60) g.pl[0].pos = cell_center(&g.L, 13, 8);   // G1 leaves the rim
      game_update(g, g_pads);
      quiet();
      g.pl[0].invuln = 1000;
      if (g.pl[1].alive) {
        back = true;
        if (level_pit_near(&g.L, g.pl[1].pos.x, g.pl[1].pos.z, PL_R + 0.5f)) safe = false;
      }
    }
    snprintf(buf, sizeof(buf), "G2 rientra lontano dal cenote (a %.2f,%.2f)", g.pl[1].pos.x, g.pl[1].pos.z);
    EXPECT(back && safe, buf);
    // crates that come back on whoever stands there when the zone restarts: restart from the start
    fresh(0, 1);
    const int d = g.L.dyn_at[6][3];
    if (d >= 0) g.L.dyn[d].hp = 0.0f;
    put(0, 3, 6);
    g.pl[0].invuln = 0;
    g.pl[0].shield = false;
    hurt_player(g, 0, 100000.0f, g.pl[0].pos + v3(1, 0, 0), 0.0f);
    for (int k = 0; k < WIPE_ZONE_FRAMES + 5; ++k) game_update(g, g_pads);
    quiet();
    snprintf(buf, sizeof(buf), "cassa rotta, rimessa a posto alla ripartenza: G1 fuori dalla cassa (%.2f,%.2f)", g.pl[0].pos.x, g.pl[0].pos.z);
    EXPECT(d >= 0 && g.L.dyn[d].hp > 0.0f && g.pl[0].alive && level_body_ok(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, 0.0f, PL_R, PL_STEP, BODY_WALK), buf);
  }
  no_custom();
}

// --- (0.10) --durate: the maps of a planet played by the automatic players ----------------------------------------
// A whole map played by n automatic players from its start (a new game: heroes of level 1; the cards on, as in the
// game), until it is completed or `limit` frames: how long, lives lost (and how many of them in a crack), zones
// replayed, maps restarted from the start, how long its mini-boss lasted from its arrival to its defeat (-1: it never
// came), how many flares of the sun and in how many frames a hero burnt in the sun (summed over the heroes); (0.11) how
// many gusts blew, how many updrafts took a hero, the frame each zone began.
struct MapRun { bool won; int frames, deaths, falls, wipes, restarts, mb_frames, flares, sun_burn, gusts, flights, zone_at[LV_MAX_ZONES]; };
static MapRun map_run(int idx, int n, const char* chars, int limit) {
  MapRun r = { false, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, { 0 } };
  int mb_from = -1, sun = SUN_NONE, zone = -1, gust = GUST_NONE;
  bool flying[MAX_PLAYERS] = { false };
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  bool alive[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) alive[i] = g.pl[i].alive;
  for (int f = 0; f < limit; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    for (int i = 0; i < n; ++i) {
      const Player& p = g.pl[i];
      if (alive[i] && !p.alive && level_type_at(&g.L, p.pos.x, p.pos.z) == C_PIT) r.falls++;
      if (alive[i] && !p.alive && getenv("TRACCIA")) {        // who was around when a hero went down
        int cx = -1, cz = -1;
        level_cell(&g.L, p.pos.x, p.pos.z, &cx, &cz);
        printf("    f%6d zona %d: G%d a terra nella casella %d,%d%s |", f, g.zone + 1, i + 1, cx, cz, g.sun == SUN_FLARE ? " (vampata)" : "");
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive && dist2d(g.mo[k].pos, p.pos) <= 8.0f)
            printf(" %s%s %.1f", MONS[g.mo[k].type].word, g.mo[k].elite ? "*" : "", (double)dist2d(g.mo[k].pos, p.pos));
        printf("\n");
      }
      alive[i] = p.alive;
      r.sun_burn += p.alive && p.hot == HOT_SUN;
      r.flights += p.draft != 0 && !flying[i];
      flying[i] = p.draft != 0;
    }
    r.flares += g.sun == SUN_FLARE && sun != SUN_FLARE;
    sun = g.sun;
    r.gusts += g.gust == GUST_BLOW && gust != GUST_BLOW;
    gust = g.gust;
    if (g.zone >= 0 && g.zone < LV_MAX_ZONES && r.zone_at[g.zone] == 0 && g.zone > 0) r.zone_at[g.zone] = f;
    const bool mb = miniboss_find(g) >= 0;
    if (getenv("TRACCIA_MOSTRI") && f % 600 == 0) {
      printf("    f%6d zona %d ondata %d:", f, g.zone + 1, g.wave);
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        int mx = -1, mz = -1;
        if (!g.mo[k].alive) continue;
        level_cell(&g.L, g.mo[k].pos.x, g.mo[k].pos.z, &mx, &mz);
        printf(" %s %d,%d", MONS[g.mo[k].type].word, mx, mz);
      }
      for (int i = 0; i < n; ++i) {
        int px = -1, pz = -1;
        level_cell(&g.L, g.pl[i].pos.x, g.pl[i].pos.z, &px, &pz);
        printf(" | G%d %d,%d", i + 1, px, pz);
      }
      printf("\n");
    }
    if (getenv("TRACCIA") && (g.zone != zone || (mb && mb_from < 0))) {
      printf("    f%6d zona %d%s\n", f, g.zone + 1, mb && mb_from < 0 ? ": arriva il mini-boss" : "");
      zone = g.zone;
    }
    if (mb && mb_from < 0) mb_from = f;
    if (!mb && mb_from >= 0) {
      r.mb_frames = f - mb_from;
      mb_from = -1;
    }
    r.frames = f + 1;
    if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE) {
      r.won = true;
      break;
    }
    if (g.screen != SC_PLAY) break;
  }
  r.deaths = g.deaths;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  return r;
}

// The three maps and the arena of a planet (PIANETA, its word in the map files; (0.11) Jupiter if not given) with 1, 2 and 4
// automatic players (heroes EROI1, EROI2, EROI4; MAPPA=N only map N; with PUPAZZI_MAPS the custom maps of that folder).
static void durations(void) {
  static const char* CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  if (getenv("EROI1")) CH[0] = getenv("EROI1");
  if (getenv("EROI2")) CH[1] = getenv("EROI2");
  if (getenv("EROI4")) CH[2] = getenv("EROI4");
  const int world = getenv("PIANETA") ? world_by_word(getenv("PIANETA")) : WORLD_GIOVE;
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps)
  for (int i = 0; i < maps_count(); ++i) {
    if (maps_world(i) != world || (getenv("MAPPA") && atoi(getenv("MAPPA")) != i + 1)) continue;
    for (int p = 0; p < 3; ++p) {
      if (getenv("GIOCATORI") && atoi(getenv("GIOCATORI")) != N[p]) continue;
      const MapRun r = map_run(i, N[p], CH[p], 40000);
      printf("  mappa %2d (%s), %d giocatori (%s): %s in %5d fotogrammi (%.1f minuti), cadute %d (nei buchi %d), zone rifatte %d, mappe "
             "da capo %d, mini-boss %.0f s, vampate %d, al sole %d fotogrammi, raffiche %d, voli %d, zone dal fotogramma %d, %d\n", i + 1,
             g.L.name, N[p], CH[p], r.won ? "finita" : "NON finita", r.frames, (double)r.frames / 3600.0, r.deaths, r.falls, r.wipes, r.restarts,
             (double)r.mb_frames / 60.0, r.flares, r.sun_burn, r.gusts, r.flights, r.zone_at[1], r.zone_at[2]);
      fflush(stdout);
    }
  }
  game_set_cards_enabled(g, false);
}

int main(int argc, char** argv) {
  plat_log_open("/dev/null");
  if (argc >= 2 && argv[1][0] != '-') g_per_zone = atoi(argv[1]);
  if (argc >= 3 && argv[2][0] != '-') g_seed = (uint32_t)atoi(argv[2]);
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  open_game(g_base);
  game_set_cards_enabled(g, false);
  bool durate = false;
  for (int i = 1; i < argc; ++i) durate |= !strcmp(argv[i], "--durate");
  const int failed = durate ? (durations(), 0) : run_tests(argc, argv);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd)) {}
  return failed;
}

// Tests of the monsters and mini-bosses of Jupiter (0.11, slice G1: see docs/pianeti/giove.md). PLACEHOLDER tests of the
// contract, which G1 extends with its monsters: every monster of Jupiter comes out and acts on the maps of Jupiter, also in a
// gust, without leaving the grid, ending inside an obstacle or getting stuck; then a scene for every move (on a stretch of
// bare ground made in the zone), its mark on the ground before its blow:
//  - ram: the lane of its charge marked first; whoever stays in it is hit and thrown aside (never into the void), whoever
//    leaves it is not; against a wall it is dazed;
//  - eel: it swims in the void (always over it) and comes out on the ground of an island; the lane of its bolt marked first;
//    whoever stays is hit, whoever leaves is not;
//  - jellyfish: they sting one at a time; the gusts carry them, never out over the void;
//  - whale: the fan of its blow marked first; whoever stays is hit and pushed back (never into the void), whoever leaves not;
//  - mini-bosses (thunder ram, eel king, storm whale): each arrives and makes its own moves, calls its reinforcements, and two
//    automatic players beat it at the end of its map;
//  - the automatic players finish the three maps from their start, by 1, 2 and 4, also with Nembo (the eels never stay in a
//    pocket of void far from the heroes, the whales never wedged between a wall and a rock).
// The game without a frontend (like test_rules) and a save in a temporary directory.
//   make build/native/test_giove_mostri && ./build/native/test_giove_mostri
#include "game/sim/game_int.h"
#include "game/sim/worlds/giove.h"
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

using namespace giove;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_giove_mostri_XXXXXX";
static char buf[900];
static int g_snd[NSOUNDS];         // sounds announced by the game

static void count_sound_at(void*, int id, Vec3) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }
static void count_sound_ui(void*, int id) { if (id > 0 && id < NSOUNDS) g_snd[id]++; }

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int giove_map(int k) {       // the k-th map of Jupiter (3: the arena of the Great Red Spot)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_GIOVE && k-- == 0) return i;
  return -1;
}

static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The current zone cleared, task included, and on to the fight of the next one.
static bool enter_next(void) {
  const int z = g.zone + 1;
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.wave = g.L.zones[g.zone].nwaves - 1;
  g.spawn_wait = 0;
  monsters_clear(g);
  task_test_finish(g);
  for (int k = 0; k < 10 && g.phase != PH_CLEAR; ++k) step();
  if (g.phase != PH_CLEAR) return false;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[z].start[i];
  for (int k = 0; k < 400 && !(g.phase == PH_FIGHT && g.zone == z); ++k) step();
  return g.phase == PH_FIGHT && g.zone == z;
}

// Map `map` of Jupiter with n players, in the fight of zone `zone`, nobody around, no gust now nor to come.
static bool start_giove(int map, int n, const char* chars, int zone = 0) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_snd, 0, sizeof(g_snd));
  game_quick_start(g, giove_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  bool ok = true;
  for (int z = 0; z < zone && ok; ++z) ok = enter_next();
  quiet();
  gust_reset(g);
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return ok && g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_GIOVE && g.zone == zone;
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
      g.L.draft_at[cz][cx] = 0;
    }
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (abs(mi.cx - mx) <= hw && abs(mi.cz - mz) <= hh) g.item_on[it] = false;
  }
  mon::grid_build(g, 0.5f, FIT_MID);
  return cell_center(&g.L, mx, mz);
}

// Cells from (x0, z0) to (x1, z1) made of that type (a wall C_WALL, the void C_PIT).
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
  mon::grid_build(g, 0.5f, FIT_MID);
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

static int count_marks(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == kind;
  return n;
}

// Out of place: not a number, outside the grid, or (out of the clouds) with its body in an obstacle. Under the clouds: a swimmer
// always over the void (or the lava), a flyer (the storm whale diving under the islands) within the rectangle of its zone.
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  if (m.under) {
    const ZoneDef& zd = g.L.zones[g.zone];
    if (MONS[m.type].flying) return m.pos.x < zd.wx0 || m.pos.x > zd.wx1 || m.pos.z < zd.wz0 || m.pos.z > zd.wz1;
    return !mon::lava_under(g, m.pos);
  }
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

TEST_CASE("1) ogni mostro di Giove esce e agisce nelle tre mappe, anche nella raffica, senza uscire ne' bloccarsi") {
  static const int TYPES[4] = { MO_ARIETE, MO_ANGUILLA, MO_MEDUSA, MO_BALENA };
  for (int map = 0; map < 3; ++map) {
    EXPECT(start_giove(map, 2, "01"), "la mappa di Giove, prima zona");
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
    int bad = 0, under = 0, gusts = 0;
    float walked = 0.0f;
    Vec3 last[MAX_MONSTERS];
    for (int k = 0; k < MAX_MONSTERS; ++k) last[k] = g.mo[k].pos;
    for (int t = 0; t < 2400; ++t) {
      if (t == 600) gust_call(g, 300);
      step();
      gusts += gust_on(g);
      top_up();
      for (int i = 0; i < 2; ++i) put(i, g.L.zones[g.zone].start[i]);
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (!m.alive) continue;
        bad += misplaced(m);
        under += m.under != 0;
        walked += dist2d(m.pos, last[k]);
        last[k] = m.pos;
        if (getenv("TRACCIA_MOSTRI") && m.type == atoi(getenv("TRACCIA_MOSTRI")) && t % 120 == 0) {
          Vec3 c = m.pos;
          const bool v = mon::lava_nearest(g, m.pos, 60.0f, &c);
          printf("    %4d %d %s a %.1f %.1f st %d cd %d sotto %d bersaglio %d, vuoto %s a %.1f m\n", t, k, MONS[m.type].word, (double)m.pos.x,
                 (double)m.pos.z, m.state, m.cd, m.under, m.target, v ? "si" : "no", (double)dist2d(c, m.pos));
        }
      }
    }
    snprintf(buf, sizeof(buf), "%s: %d mostri, fuori posto %d volte, %.0f m percorsi, %d fotogrammi nelle nubi; zoccolate %d, fulmini %d, punture %d, "
             "soffi %d; raffica per %d fotogrammi", g.L.name, made, bad, (double)walked, under, g_snd[SND_RAM_PAW], g_snd[SND_EEL_BOLT],
             g_snd[SND_JELLY_STING], g_snd[SND_WHALE_BLOW], gusts);
    EXPECT(made == 8 && bad == 0 && walked > 50.0f && under > 0 && g_snd[SND_RAM_PAW] > 0 && g_snd[SND_EEL_BOLT] > 0 && g_snd[SND_JELLY_STING] > 0 &&
               g_snd[SND_WHALE_BLOW] > 0 && gusts >= 290,
           buf);
  }
}

// The charge of a ram at hero 0, 6 m east of it: the hits taken. how 1: the hero steps out of the lane while it is marked.
// void_side: the void a little south of the lane, where the hero is thrown; wall: a wall across the lane beyond the hero.
struct Charged {
  float hit, side;              // damage taken; how far from the line of the lane the hero ends
  bool first, over_hole;        // the lane marked RAM_PAW_T frames before the hit; the hero ever over a hole
  int lanes, state;             // lanes marked; the ram's state at the end of its run
};
static Charged charge_scene(int how, bool void_side, bool wall) {
  Charged r = { 0.0f, 0.0f, true, false, 0, -1 };
  start_giove(0, 1, "0");
  const Vec3 c = bare(9, 4);
  if (void_side) cells(c.x - 1.0f, c.z + 2.0f, c.x + 5.0f, c.z + 2.0f, C_PIT);
  if (wall) cells(c.x + 6.0f, c.z - 1.0f, c.x + 6.0f, c.z + 1.0f, C_WALL);
  const int k = spawn_at(MO_ARIETE, c - v3(3.0f, 0.0f, 0.0f));
  Monster& m = g.mo[k];
  m.yaw = D_HALF_PI;
  const Vec3 h = c + v3(3.0f, 0.0f, 0.2f);
  put(0, h);
  int lane_at = -1, paw = 0;
  bool ran = false;
  for (int t = 0; t < 300; ++t) {
    if (m.state == RAM_PAW) paw++;
    g_pads[0].ly = (how == 1 && m.state == RAM_PAW && paw > 6 && paw < 36) ? -1.0f : 0.0f;
    if (how == 0 && m.state != RAM_CHARGE && !ran) put(0, h);
    const float hp = g.pl[0].hp;
    step();
    if (lane_at < 0 && count_marks(MK_LANE) > 0) {
      lane_at = t;
      r.lanes = count_marks(MK_LANE);
    }
    if (g.pl[0].hp < hp) {
      r.hit += hp - g.pl[0].hp;
      if (lane_at < 0 || t - lane_at < RAM_PAW_T - 1) r.first = false;
    }
    r.over_hole |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    ran |= m.state == RAM_CHARGE;
    if (ran && m.state != RAM_CHARGE) {
      r.state = m.state;
      break;
    }
    top_up();
  }
  g_pads[0].ly = 0.0f;
  for (int t = 0; t < 30; ++t) {
    step();
    r.over_hole |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    top_up();
  }
  r.side = fabsf(g.pl[0].pos.z - c.z);
  return r;
}

TEST_CASE("2) la carica dell'ariete: la corsia segnata prima; chi resta e' colpito e spinto di lato (mai nel vuoto), chi esce no; contro un muro "
          "resta stordito") {
  const Charged a = charge_scene(0, false, false);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f, segnato prima %s (%d corsie), finisce a %.1f m dalla linea della corsia", (double)a.hit,
           a.first ? "si'" : "NO", a.lanes, (double)a.side);
  EXPECT(a.hit > 0.0f && a.first && a.lanes == 1 && a.side > 0.8f, buf);
  const Charged b = charge_scene(1, false, false);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia mentre e' segnata prende %.0f", (double)b.hit);
  EXPECT(b.hit == 0.0f, buf);
  const Charged c = charge_scene(0, true, false);
  snprintf(buf, sizeof(buf), "con il vuoto accanto alla corsia: colpito (%.0f), spinto a %.1f m, mai sopra il vuoto %s", (double)c.hit, (double)c.side,
           c.over_hole ? "NO" : "si'");
  EXPECT(c.hit > 0.0f && !c.over_hole, buf);
  const Charged d = charge_scene(1, false, true);
  snprintf(buf, sizeof(buf), "contro un muro: alla fine della corsa l'ariete e' nello stato %d (stordito: %d)", d.state, RAM_DAZED);
  EXPECT(d.state == RAM_DAZED, buf);
}

// An eel near the void south of the hero: it dives, swims (always over the void), comes out on the ground of the island and
// fires along its lane. how 1: the hero steps aside while the lane is marked.
struct Bolted {
  float hit;
  bool first, swam, landed;     // the lane marked EEL_AIM_T before the hit; always over the void while under; out on the ground
  int dives, outs;              // how many times it went into the clouds and came out
};
static Bolted eel_scene(int how) {
  Bolted r = { 0.0f, true, true, true, 0, 0 };
  start_giove(1, 1, "0");
  const Vec3 c = bare(9, 5);
  cells(c.x - 8.0f, c.z + 3.0f, c.x + 8.0f, c.z + 5.0f, C_PIT);
  const int k = spawn_at(MO_ANGUILLA, c + v3(-5.0f, 0.0f, 2.0f));
  Monster& m = g.mo[k];
  const Vec3 h = c + v3(0.0f, 0.0f, -1.0f);
  put(0, h);
  int lane_at = -1;
  bool was_under = false, fired = false;
  for (int t = 0; t < 900 && !fired; ++t) {
    g_pads[0].lx = (how == 1 && m.state == EEL_AIM && !m.under && m.state_t < EEL_AIM_T - 8 && m.state_t > 8) ? 1.0f : 0.0f;
    if (how == 0 || m.state != EEL_AIM) put(0, how == 1 && lane_at >= 0 ? g.pl[0].pos : h);
    const float hp = g.pl[0].hp;
    step();
    if (m.under) r.swam &= mon::lava_under(g, m.pos);
    if (m.under && !was_under) r.dives++;
    if (!m.under && was_under) {
      r.outs++;
      r.landed &= !level_hole_at(&g.L, m.pos.x, m.pos.z) && level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, BODY_WALK | BODY_PIT);
    }
    was_under = m.under != 0;
    if (lane_at < 0 && count_marks(MK_LANE) > 0) lane_at = t;
    if (g.pl[0].hp < hp) {
      r.hit += hp - g.pl[0].hp;
      if (lane_at < 0 || t - lane_at < EEL_AIM_T - 1) r.first = false;
    }
    fired = m.state == EEL_BOLT;
    top_up();
  }
  g_pads[0].lx = 0.0f;
  return r;
}

TEST_CASE("3) l'anguilla: nuota nel vuoto (sempre sopra il vuoto), esce sulla terra di un'isola; la corsia del fulmine segnata prima; chi resta e' "
          "colpito, chi esce no") {
  const Bolted a = eel_scene(0);
  snprintf(buf, sizeof(buf), "tuffi %d, uscite %d, sempre sopra il vuoto %s, uscita sulla terra %s; chi resta prende %.0f, segnato prima %s", a.dives,
           a.outs, a.swam ? "si'" : "NO", a.landed ? "si'" : "NO", (double)a.hit, a.first ? "si'" : "NO");
  EXPECT(a.dives >= 1 && a.outs >= 1 && a.swam && a.landed && a.hit > 0.0f && a.first, buf);
  const Bolted b = eel_scene(1);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia prende %.0f", (double)b.hit);
  EXPECT(b.hit == 0.0f && b.outs >= 1, buf);
}

TEST_CASE("4) le meduse: pungono una alla volta; la raffica le porta, mai sopra il vuoto") {
  start_giove(0, 1, "0");
  const Vec3 c = bare(6, 6);
  put(0, c);
  for (int k = 0; k < 4; ++k) spawn_at(MO_MEDUSA, c + v3(k < 2 ? -1.5f : 1.5f, 0.0f, (k & 1) ? -1.5f : 1.5f));
  int last = -1000, gap = 1 << 30, stings = 0;
  for (int t = 0; t < 900; ++t) {
    put(0, c);
    const float hp = g.pl[0].hp;
    step();
    if (g.pl[0].hp < hp - 0.01f) {
      stings++;
      gap = t - last < gap ? t - last : gap;
      last = t;
    }
    top_up();
  }
  snprintf(buf, sizeof(buf), "quattro meduse attorno a un eroe fermo per 15 s: %d punture, le due piu' vicine a %d fotogrammi (almeno %d)", stings, gap,
           JELLY_LOCK);
  EXPECT(stings >= 4 && gap >= JELLY_LOCK, buf);
  // The gust (towards +x) carries them, still, to the edge of the void and not over it.
  start_giove(0, 1, "0");
  const Vec3 d = bare(9, 6);
  cells(d.x + 4.0f, d.z - 3.0f, d.x + 6.0f, d.z + 3.0f, C_PIT);
  put(0, d - v3(7.0f, 0.0f, 0.0f));
  int ks[3];
  for (int k = 0; k < 3; ++k) {
    ks[k] = spawn_at(MO_MEDUSA, d + v3(-1.0f, 0.0f, -1.0f + (float)k));
    g.mo[ks[k]].speed = 0.0f;
    g.mo[ks[k]].cd = 100000;
  }
  g.gust = GUST_BLOW;
  g.gust_t = 0;
  g.gust_len = 100000;
  g.gust_yaw = D_HALF_PI;
  bool over = false;
  float went = 1e9f;
  for (int t = 0; t < 300; ++t) {
    put(0, d - v3(7.0f, 0.0f, 0.0f));
    step();
    top_up();
    for (int k = 0; k < 3; ++k) over |= g.mo[ks[k]].alive && level_hole_at(&g.L, g.mo[ks[k]].pos.x, g.mo[ks[k]].pos.z);
  }
  for (int k = 0; k < 3; ++k) went = fminf(went, g.mo[ks[k]].pos.x - (d.x - 1.0f));
  gust_reset(g);
  snprintf(buf, sizeof(buf), "la raffica porta le meduse ferme di almeno %.1f m verso il vuoto, mai sopra il vuoto %s", (double)went, over ? "NO" : "si'");
  EXPECT(went > 1.5f && !over, buf);
}

// The blow of a whale at hero 0, 5 m east of it: the hits taken. how 1: the hero steps out of the fan while it is marked.
// void_behind: the void behind the hero, where the blow pushes.
static float whale_scene(int how, bool void_behind, bool* first, bool* over, float* back) {
  start_giove(2, 1, "0");
  const Vec3 c = bare(9, 5);
  if (void_behind) cells(c.x + 4.0f, c.z - 2.0f, c.x + 6.0f, c.z + 2.0f, C_PIT);
  const int k = spawn_at(MO_BALENA, c - v3(2.5f, 0.0f, 0.0f));
  Monster& m = g.mo[k];
  const Vec3 h = c + v3(2.5f, 0.0f, 0.0f);
  put(0, h);
  int sweep_at = -1;
  float hit = 0.0f;
  *first = true;
  *over = false;
  bool blew = false;
  for (int t = 0; t < 400 && !blew; ++t) {
    g_pads[0].ly = (how == 1 && m.state == WHALE_BLOW && m.state_t < WHALE_BLOW_T - 6 && m.state_t > 6) ? -1.0f : 0.0f;
    if (how == 0 && m.state != WHALE_BLOW) put(0, h);
    m.pos.x = c.x - 2.5f;
    m.pos.z = c.z;
    const float hp = g.pl[0].hp;
    step();
    if (sweep_at < 0 && count_marks(MK_SWEEP) > 0) sweep_at = t;
    if (g.pl[0].hp < hp - 0.01f) {
      hit += hp - g.pl[0].hp;
      if (sweep_at < 0 || t - sweep_at < WHALE_BLOW_T - 1) *first = false;
    }
    blew = m.state == WHALE_REST;
    top_up();
  }
  g_pads[0].ly = 0.0f;
  for (int t = 0; t < 40; ++t) {
    step();
    *over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    top_up();
  }
  *back = g.pl[0].pos.x - h.x;
  return hit;
}

TEST_CASE("5) il soffio della balena: il ventaglio segnato prima; chi resta e' colpito e spinto indietro (mai nel vuoto), chi esce no") {
  bool first = false, over = false;
  float back = 0.0f;
  const float stay = whale_scene(0, false, &first, &over, &back);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f, segnato prima %s, spinto indietro di %.1f m", (double)stay, first ? "si'" : "NO", (double)back);
  EXPECT(stay > 0.0f && first && back > 1.0f, buf);
  const float left = whale_scene(1, false, &first, &over, &back);
  snprintf(buf, sizeof(buf), "chi esce dal ventaglio prende %.0f", (double)left);
  EXPECT(left == 0.0f, buf);
  const float edge = whale_scene(0, true, &first, &over, &back);
  snprintf(buf, sizeof(buf), "con il vuoto dietro: colpito (%.0f), mai sopra il vuoto %s", (double)edge, over ? "NO" : "si'");
  EXPECT(edge > 0.0f && !over, buf);
}

TEST_CASE("6) i mini-boss: ognuno arriva nell'ultima zona della sua mappa e fa le sue mosse, chiama i rinforzi, mai fuori posto") {
  static const int TYPES[3] = { MO_ARIETE, MO_ANGUILLA, MO_BALENA };
  static const int MOVES[3][2] = { { EM_TWO_CHARGES, EM_STOMP }, { EM_CHAIN, EM_CHAIN }, { EM_WIDE_BLOW, EM_SURFACE } };
  static const int CALLED[3] = { MO_ARIETE, MO_MEDUSA, MO_MEDUSA };
  for (int e = 0; e < 3; ++e) {
    EXPECT(start_giove(e, 1, "0", 2), "l'ultima zona della mappa");
    const Vec3 s = g.L.zones[g.zone].start[0];
    const int k = elite_at(TYPES[e], s + v3(0.0f, 0.0f, -4.0f));
    bool seen[2] = { false, false };
    int bad = 0, under = 0;
    for (int t = 0; t < 3600 && k >= 0; ++t) {
      Monster& m = g.mo[k];
      if (!m.alive) break;
      if (t == 1800) m.hp = m.hp_max * 0.3f;
      step();
      top_up();
      put(0, s + v3(2.0f * d_cos((float)t * 0.01f), 0.0f, -1.0f + 1.5f * d_sin((float)t * 0.01f)));
      seen[0] |= m.el_act == MOVES[e][0];
      seen[1] |= m.el_act == MOVES[e][1];
      bad += misplaced(m);
      if (getenv("TRACCIA_MB") && misplaced(m))
        printf("    %4d fuori posto: %s a %.2f %.2f, sotto %d, mossa %d\n", t, MONS[m.type].word, (double)m.pos.x, (double)m.pos.z, m.under, m.el_act);
      under += m.under != 0;
      if (getenv("TRACCIA_MB") && t % 60 == 0)
        printf("    %4d %s hp %4.0f st %d act %d t %d cd %d elcd %d bersaglio %d a %.1f m (meta %.1f m), sotto %d\n", t, MONS[m.type].word, (double)m.hp, m.state,
               m.el_act, m.el_t, m.cd, m.el_cd, m.target, (double)dist2d(m.pos, g.pl[0].pos), (double)dist2d(m.pos, mon::goal_of(g, m)), m.under);
    }
    snprintf(buf, sizeof(buf), "%s: mosse %s e %s, fuori posto %d, sotto le nubi %d fotogrammi, rinforzi %d", k >= 0 ? MONS[TYPES[e]].elite_name : "?",
             seen[0] ? "si'" : "NO", seen[1] ? "si'" : "NO", bad, under, count_summoned(CALLED[e]));
    EXPECT(k >= 0 && seen[0] && seen[1] && bad == 0 && count_summoned(CALLED[e]) > 0 && (e != 1 || under > 0), buf);
  }
}

TEST_CASE("7) due giocatori automatici battono ogni mini-boss di Giove alla fine della sua mappa") {
  for (int e = 0; e < 3; ++e) {
    start_giove(e, 2, "01", 2);
    g.wave = g.L.zones[g.zone].nwaves - 1;                // the waves are over: the mini-boss comes
    g.spawn_wait = 0;
    bot_reset(g);
    const int deaths0 = g.deaths;
    int t = 0, seen = 0;
    for (; t < 12000 && g.phase != PH_MAP_DONE && g.screen == SC_PLAY; ++t) {
      game_bot_pads(g, g_pads, 2);
      step();
      seen += miniboss_find(g) >= 0;
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: mappa completata dopo %.1f minuti (mini-boss in campo %.1f minuti), cadute %d", g.L.name, (double)t / 3600.0,
             (double)seen / 3600.0, g.deaths - deaths0);
    EXPECT(g.phase == PH_MAP_DONE && seen > 0 && g.deaths - deaths0 <= 4, buf);
  }
}

// --- 8) whole maps ------------------------------------------------------------------------------------------------------

// A map of Jupiter from its start, played by n automatic players (`chars`) with the cards of the levels, until it is won or for
// `limit` frames at most.
struct MapRun { bool won; int frames, deaths, wipes, restarts; };
static MapRun map_run(int idx, int n, const char* chars, int limit) {
  MapRun r = { false, 0, 0, 0, 0 };
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  bot_reset(g);
  for (int f = 0; f < limit; ++f) {
    game_bot_pads(g, g_pads, n);
    game_update(g, g_pads);
    r.frames = f + 1;
    if (getenv("TRACCIA_MAPPA") && f % 600 == 0) {
      printf("    f%6d zona %d fase %d G1 a %.1f %.1f vita %.0f |", f, g.zone + 1, g.phase, (double)g.pl[0].pos.x, (double)g.pl[0].pos.z, (double)g.pl[0].hp);
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive)
          printf(" %s%s s%d a%d sotto%d %.1f,%.1f cd%d elcd%d st%d", MONS[m.type].word, m.elite ? "*" : "", m.state, m.el_act, m.under, (double)m.pos.x,
                 (double)m.pos.z, m.cd, m.el_cd, m.strafe_t);
      }
      printf("\n");
    }
    if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE) {
      r.won = true;
      break;
    }
    if (g.screen != SC_PLAY) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  r.deaths = g.deaths;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  return r;
}

TEST_CASE("8) i giocatori automatici finiscono le tre mappe di Giove in 1, 2 e 4, anche con Nembo, senza cadere mai tutti insieme, entro 24000 "
          "fotogrammi (come su Mercurio)") {
  static const char* const CH[2][3] = { { "0", "01", "0123" }, { "5", "50", "5012" } };
  static const int N[3] = { 1, 2, 4 };
  game_set_cards_enabled(g, true);
  for (int nembo = 0; nembo < 2; ++nembo)
    for (int k = 0; k < 3; ++k)
      for (int p = 0; p < 3; ++p) {
        const MapRun r = map_run(giove_map(k), N[p], CH[nembo][p], 40000);
        snprintf(buf, sizeof(buf), "%s con %d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d",
                 g.L.name, N[p], CH[nembo][p], r.won ? "finita" : "NON finita", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts);
        EXPECT(r.won && r.wipes == 0 && r.restarts == 0 && r.frames < 24000, buf);
      }
  game_set_cards_enabled(g, false);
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
  if (giove_map(0) < 0) {
    printf("mancano le mappe di Giove\n");
    return 1;
  }
  const int failed = run_tests(argc, argv);
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

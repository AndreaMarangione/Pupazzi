// Tests of the Moon's monsters and mini-bosses (0.7, slice L1: see docs/pianeti/luna.md and
// docs/PIANO.md). Every monster of the Moon comes out and acts on the maps of the Moon without leaving
// the grid or ending inside an obstacle; every mini-boss arrives in the last zone and acts; the same
// fight twice. Then a scene for every move (the rules on a stretch of bare ground made in the zone:
// the maps may change): its mark on the ground comes before its blow, standing still in the marked
// spot hurts (once, as much as it should), leaving it (or jumping, for the waves) avoids it.
//  - lunar flea: it crouches, the circle where it comes down, the pounce; it hops over a crevasse and
//    never stops over a hole;
//  - crater mole: under the ground nothing reaches it, nor does it pass under a crevasse; the circle
//    where it springs out, whoever is in it flies up; stunned, then the scratch in its marked sector;
//  - spitter: three slow stones in a row along the line to its target, each with its circle; it backs
//    off from whoever comes near and does not spit at whoever is too close;
//  - regolith golem: the circle at its feet, the foot, the shock wave (jumped, it passes below);
//  - queen flea: the great leap, its circle and its wave; four fleas every ten seconds if there is room;
//  - giant mole: the run under the ground along its marked lane, the bigger circle; three moles at half
//    health; left to itself (as it comes, never put into a state by the test), runs and ambushes in turn;
//  - ancient golem: two waves in a row, the boulder at whoever is far; two spitters at 2/3 and 1/3.
// A mini-bosses on foot gets near enough to hit a hero standing on any cell of the last zones of the
// Moon's maps; how many triangles each monster costs. The game without a frontend (like test_rules)
// and a save in a temporary directory.
//   make build/native/test_luna_mostri && ./build/native/test_luna_mostri [--immagini DIR [--vicino]]
// --immagini: also pictures of every monster and mini-boss in action on the maps of the Moon (PPM
//   640x480, software renderer; the scenes of the moves are on their stretch of bare ground, which the
//   pictures do not show: the map is drawn as it was loaded). --vicino: with the camera of GRAFICA as
//   near as it gets.
#include "game/sim/game_int.h"
#include "game/sim/worlds/luna.h"
#include "game/view/view.h"
#include "game/view/draw_int.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "game/save.h"
#include "engine/swr.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds, the pictures)

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;        // --immagini
static bool g_close;               // --vicino
static char g_base[64] = "/tmp/pupazzi_test_luna_mostri_XXXXXX";
static char buf[900];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int luna_map(int k) {      // the k-th map of the Moon (3: the worm's arena)
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && k-- == 0) return i;
  return -1;
}

// No monsters, shots, marks or waves to come: the test decides who is there.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// Map `map` of the Moon with n players, in the fight of the first zone, with nobody around.
static bool start_luna(int map, int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, luna_map(map), n, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_LUNA;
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

// Player i standing still at p, on the ground, nothing pushing them.
static void put(int i, Vec3 p) {
  Player& pl = g.pl[i];
  pl.pos = v3(p.x, 0.0f, p.z);
  pl.vx = pl.vz = pl.kx = pl.kz = pl.vy = 0.0f;
  pl.grounded = true;
  pl.tramp_t = 0;
  pl.invuln = 0;
}

// The heroes never go down in these scenes: their health is put back (the hits are counted first).
static void top_up(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active) {
      g.pl[i].hp = g.pl[i].hp_max;
      g.pl[i].alive = true;
    }
}

// A stretch of bare ground in the current zone: its cells within hw columns and hh rows of the middle
// of the zone made ground (for the rules: the drawing stays the map as it was loaded), without rocks,
// bushes, crates or things to pick up (the obstacles inside a zone belong to no zone: they become
// part of it). Its middle.
static Vec3 arena(int hw, int hh) {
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

// A crevasse across the current zone, `w` columns wide from the column of x: from its top to its
// bottom, so that nobody on foot gets round it.
static void crevasse(float x, int w) {
  const ZoneDef& zd = g.L.zones[g.zone];
  int cx0, cz0;
  level_cell(&g.L, x, 0.5f * (zd.wz0 + zd.wz1), &cx0, &cz0);
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = cx0; cx < cx0 + w; ++cx) {
      if (g.L.zone[cz][cx] != g.zone && g.L.zone[cz][cx] >= 0) continue;
      g.L.cell[cz][cx] = C_PIT;
      g.L.zone[cz][cx] = (int8_t)g.zone;
      g.L.dyn_at[cz][cx] = -1;
    }
}

// A monster of that kind at p, out of the ground and ready to act. Its index (-1: none).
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

// The mini-boss of that kind at p, out of the ground, its moves ready. Its index (-1: none).
static int elite_at(int type, Vec3 p) {
  const int k = miniboss_spawn(g, type);
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.last_seen = m.way = m.pos;
  m.rise = 0;
  m.cd = 0;
  m.el_cd = 0;
  m.el_swarm = 1000000;
  m.state = 0;
  m.state_t = 0;
  return k;
}

static int count_summoned(int type) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].summoned && g.mo[k].type == type;
  return n;
}

// The newest mark of that kind on the ground (the last slot taken is not always the newest: the one
// with the fewest frames).
static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}
static int count_marks(int kind) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == kind;
  return n;
}

// Game screen as the player would see it (640x480, software renderer), with --immagini (the big
// message of the start of the map, which would cover the scene, is put away). With --vicino the
// camera of GRAFICA as near as it gets.
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_set_gfx(v, g_close ? -2 : 0, 0, false);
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

// Hits taken by every hero in a frame: the damage of each (0: none) after one step; the health is
// then put back.
struct Hits { float dmg[MAX_PLAYERS]; };
static Hits step_hits(void) {
  Hits h;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  step();
  for (int i = 0; i < MAX_PLAYERS; ++i) h.dmg[i] = g.pl[i].active ? hp[i] - g.pl[i].hp : 0.0f;
  top_up();
  return h;
}

// Is the monster inside an obstacle (for its body: the flyers only bump into what is higher than
// FLY_H; a walker pushed into a crevasse falls in, it is no obstacle) or out of the grid?
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// What happened in a run: monsters out of the grid or inside an obstacle, hits on the heroes, how
// far the monsters went in all, the most seen at once.
struct Run {
  int outside, inside, hits, most;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their
// health is put back every frame, the hits are counted).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0, 0.0f, 1469598103934665603ull };
  Vec3 last[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) last[k] = g.mo[k].pos;
  for (int f = 0; f < frames; ++f) {
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    int alive = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (!m.alive) continue;
      alive++;
      int cx, cz;
      if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) r.outside++;
      else if (m.rise == 0 && misplaced(m)) r.inside++;
      r.walked += dist2d(m.pos, last[k]);
      last[k] = m.pos;
    }
    r.most = alive > r.most ? alive : r.most;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      Player& p = g.pl[i];
      if (!p.active) continue;
      if (p.hp < hp[i]) r.hits++;
      p.hp = p.hp_max;
      p.alive = true;
    }
    r.hash = (r.hash ^ game_state_hash(g)) * 1099511628211ull;
  }
  return r;
}

TEST_CASE("1) ogni mostro della Luna esce e agisce per 20 secondi sulle tre mappe senza uscire dalla griglia ne' entrare negli ostacoli") {
  game_init(g);                 // (it reads the maps)
  EXPECT(luna_map(0) >= 0 && luna_map(3) >= 0 && maps_is_boss(luna_map(3)), "le mappe della Luna ci sono: tre e l'arena del verme");
  for (int map = 0; map < 3; ++map)
    for (int type = 0; type < MO_NTYPES; ++type) {
      if (MONS[type].world != WORLD_LUNA) continue;
      const bool in = start_luna(map, 2, "01");
      int out = 0;
      for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
      const Run r = fight(1200);
      snprintf(buf, sizeof(buf), "%s, %s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla griglia %d, "
               "dentro un ostacolo %d", g.L.name, MONS[type].name, out, r.hits, (double)r.walked, r.outside, r.inside);
      EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && (r.hits > 0 || r.walked > 4.0f), buf);
    }
}

TEST_CASE("2) ogni mini-boss della Luna arriva nell'ultima zona della sua mappa e agisce per 20 secondi") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_luna(map, 2, "01");
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    const int k = in && type >= 0 ? miniboss_spawn(g, type) : -1;
    if (k >= 0) g.mo[k].rise = 0;
    const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
    const Run r = fight(1200);
    snprintf(buf, sizeof(buf), "%s: %s nella zona 3 (%d), vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d, dentro un ostacolo %d",
             g.L.name, type >= 0 ? MONS[type].elite_name : "nessun mini-boss", in, (double)hp0, r.hits, (double)r.walked, r.outside, r.inside);
    EXPECT(in && k >= 0 && MONS[type].world == WORLD_LUNA && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
               (r.hits > 0 || r.walked > 4.0f),
           buf);
  }
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri della Luna insieme, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    start_luna(0, 2, "01");
    for (int type = 0; type < MO_NTYPES; ++type)
      if (MONS[type].world == WORLD_LUNA) monster_spawn(g, type, false, 0);
    h[run] = fight(900).hash;
  }
  snprintf(buf, sizeof(buf), "15 s con un mostro per tipo: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- 4) lunar flea ----------------------------------------------------------------------------------------

// A flea 2 m from hero 0 standing still in the middle of an arena: the frame its circle appears (-1:
// never), where and how big; then, with `leave`, hero 0 walks away at full speed for 20 frames. The
// frames from the circle to the hit (-1: no hit within 150), the damage, the flea's state when the
// circle appeared and whether it stayed put while crouched.
struct Pounced { int mark_at, hit_after, state; float dmg, r, off; bool still; };
static Pounced flea_scene(bool leave) {
  Pounced o = { -1, -1, -1, 0.0f, 0.0f, 99.0f, true };
  start_luna(0, 1, "0");
  const Vec3 c = arena(8, 6);
  put(0, c);
  const int k = spawn_at(MO_PULCE, c + v3(2.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  Vec3 crouched = m.pos;
  for (int f = 0; f < 400; ++f) {
    if (o.mark_at < 0 || !leave) put(0, c);
    const Hits h = step_hits();
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, c);
      o.state = m.state;
      crouched = m.pos;
      if (leave) g_pads[0].lx = 1.0f;
      if (o.state == luna::FLEA_CROUCH) shot("pulce_acquattata");
    }
    if (o.mark_at >= 0 && f == o.mark_at + 20) g_pads[0].lx = 0.0f;
    if (o.mark_at >= 0 && m.state == luna::FLEA_CROUCH && dist2d(m.pos, crouched) > 0.05f) o.still = false;
    if (o.mark_at >= 0 && f == o.mark_at + 50) shot("pulce_balzo");
    if (h.dmg[0] > 0.0f && o.hit_after < 0 && o.mark_at >= 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else if (h.dmg[0] > 0.0f) {
      o.dmg += h.dmg[0];                                  // a second hit (or one before the circle): counted
    }
    if (o.mark_at >= 0 && f >= o.mark_at + 150) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("4) pulce lunare: si acquatta e segna dove atterra; chi resta li' prende il balzo, chi si sposta no; salta i crepacci") {
  const Pounced a = flea_scene(false);
  const float dmg = MONS[MO_PULCE].dmg * diff_dmg(g);
  snprintf(buf, sizeof(buf), "accanto all'eroe si acquatta (stato %d) e segna il cerchio di %.2f m sull'eroe (a %.2f m), fermo; il balzo arriva dopo %d "
           "fotogrammi: %.1f di danno (%.1f), una volta sola", a.state, (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg);
  EXPECT(a.mark_at >= 0 && a.state == luna::FLEA_CROUCH && a.still && fabsf(a.r - 0.8f) < 0.01f && a.off < 0.05f && a.hit_after >= 70 &&
             a.hit_after <= 90 && fabsf(a.dmg - dmg) < 0.01f,
         buf);
  const Pounced b = flea_scene(true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe si sposta (1,6 m in un terzo di secondo): il balzo non lo prende (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at >= 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);

  // A crevasse three cells wide across the zone: the flea goes over it with a longer and higher hop
  // than its usual ones, and it never stops over a hole.
  start_luna(0, 1, "0");
  const Vec3 c = arena(8, 6);
  crevasse(c.x, 3);
  put(0, c + v3(6.0f, 0.0f, 0.0f));
  const int k = spawn_at(MO_PULCE, c + v3(-4.0f, 0.0f, 0.0f));
  float top = 0.0f, usual_top = 0.0f, fly[600];
  int over_hole = 0, crossed = -1, misplaced_n = 0, long_hop = 0, usual = 1 << 30, hop[600];
  for (int f = 0; f < 600; ++f) hop[f] = 0;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    put(0, c + v3(6.0f, 0.0f, 0.0f));
    step_hits();
    const Monster& m = g.mo[k];
    const bool hole = level_hole_at(&g.L, m.pos.x, m.pos.z);
    const bool standing = (m.state == luna::FLEA_HOP && m.windup == 0) || m.state == luna::FLEA_CROUCH || m.state == luna::FLEA_LAND;
    if (hole && standing) over_hole++;
    if (hole && m.state == luna::FLEA_HOP) {
      top = fmaxf(top, m.fly);
      long_hop = m.windup > long_hop ? m.windup : long_hop;
    }
    if (m.state == luna::FLEA_HOP && m.windup > 0) {     // its hops, how long each and how high
      hop[f] = m.windup;
      fly[f] = m.fly;
      usual = m.windup < usual ? m.windup : usual;
    }
    if (crossed < 0 && m.pos.x > c.x + 2.6f) crossed = f;
    if (misplaced(m)) misplaced_n++;
  }
  for (int f = 0; f < 600; ++f)
    if (hop[f] == usual) usual_top = fmaxf(usual_top, fly[f]);
  snprintf(buf, sizeof(buf), "un crepaccio largo 3 m tra la pulce e l'eroe: lo passa dopo %d fotogrammi con un salto di %d fotogrammi alto %.2f m "
           "(i suoi salti: %d fotogrammi, %.2f m), mai ferma sopra un buco (%d), mai in un ostacolo (%d)", crossed, long_hop, (double)top, usual,
           (double)usual_top, over_hole, misplaced_n);
  EXPECT(k >= 0 && crossed > 0 && over_hole == 0 && long_hop > usual + 10 && top > usual_top + 0.2f && misplaced_n == 0, buf);
  // One that comes out over the crevasse (as the worm's fleas come out of its dens) does not wait there.
  const int k2 = spawn_at(MO_PULCE, c + v3(1.0f, 0.0f, 0.0f));
  if (k2 >= 0) g.mo[k2].state_t = 20;                     // (its first pause, as monster_spawn gives it)
  step_hits();
  const bool off = k2 >= 0 && level_hole_at(&g.L, c.x + 1.0f, c.z) && g.mo[k2].state == luna::FLEA_HOP && g.mo[k2].windup > 0;
  EXPECT(off, "una pulce che esce sopra il crepaccio salta via subito, senza fermarsi");
}

// --- 5) crater mole --------------------------------------------------------------------------------------

// A mole 4 m from hero 0 in an arena: it goes under the ground and comes for the hero. The frame of
// its circle and how it is; then hero 0 stays (how = 0), walks away (1) or jumps (2). The frames from
// the circle to the hit, the damage, how high the hero flew.
struct Sprung { int mark_at, hit_after; float dmg, r, off, flew; int k; };
static Sprung mole_scene(int how) {
  Sprung o = { -1, -1, 0.0f, 0.0f, 99.0f, 0.0f, -1 };
  start_luna(0, 1, "0");
  const Vec3 c = arena(8, 6);
  put(0, c);
  o.k = spawn_at(MO_TALPA, c + v3(4.0f, 0.0f, 0.0f));
  if (o.k < 0) return o;
  for (int f = 0; f < 900; ++f) {
    if (o.mark_at < 0 || (how == 0 && o.hit_after < 0)) put(0, c);
    const Hits h = step_hits();
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, c);
      if (how == 1) {                                     // away from the middle of the circle
        const float dx = c.x - mk->pos.x, dz = c.z - mk->pos.z, l = sqrtf(dx * dx + dz * dz);
        g_pads[0].lx = l > 0.01f ? dx / l : 1.0f;
        g_pads[0].ly = l > 0.01f ? dz / l : 0.0f;
      }
      if (how == 2) g_pads[0].btn = (uint16_t)(1u << PAD_R2);
      shot("talpa_cerchio");
    }
    if (o.mark_at >= 0 && f == o.mark_at + 20) memset(g_pads, 0, sizeof(g_pads));
    if (h.dmg[0] > 0.0f && o.mark_at >= 0 && o.hit_after < 0) {
      o.hit_after = f - o.mark_at;
      o.dmg = h.dmg[0];
    } else if (h.dmg[0] > 0.0f) {
      o.dmg += h.dmg[0];
    }
    if (o.hit_after >= 0) o.flew = fmaxf(o.flew, g.pl[0].pos.y);
    if (o.hit_after >= 0 && f == o.mark_at + o.hit_after + 12) shot("talpa_sbuca");
    if (o.mark_at >= 0 && f >= o.mark_at + 80) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

// A mole (the giant one with `giant`) springs out 0.6 m in front of hero 0, who has a straight wall at
// their back: the throw has nowhere to go but straight up, and the hero comes down next to it. Then
// the hero stays there (how = 0), runs along the wall as soon as they can (1) or jumps at once (2).
// Until the mole is back under the ground: the frame they came down, the frame the scratch is marked
// and the frame of the second hit (-1: never), the hits, how far the throw carried them.
struct Thrown { int landed, marked, second, hits; float moved; };
static Thrown thrown_scene(bool giant, int how) {
  Thrown o = { -1, -1, -1, 0, 0.0f };
  start_luna(0, 1, "0");
  const Vec3 c = arena(9, 6);
  int hcx, hcz;
  level_cell(&g.L, c.x, c.z, &hcx, &hcz);
  for (int dx = -3; dx <= 3; ++dx) g.L.cell[hcz - 1][hcx + dx] = C_WALL;    // the wall, along the north side of its cell
  const Vec3 hero = cell_center(&g.L, hcx, hcz), at = hero + v3(0.0f, 0.0f, 0.6f);
  put(0, hero);
  const int k = giant ? elite_at(MO_TALPA, at) : spawn_at(MO_TALPA, at);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.under = 1;                                            // under there, its circle about to end
  m.state = luna::MOLE_MARK;
  m.windup = m.state_t = 2;
  bool air = false;
  for (int f = 0; f < 300 && !(f > 10 && m.under); ++f) {
    memset(g_pads, 0, sizeof(g_pads));
    const Player& p = g.pl[0];
    if (o.landed >= 0 && how == 1) g_pads[0].lx = 1.0f;
    if (o.landed >= 0 && how == 2) g_pads[0].btn = (uint16_t)(1u << PAD_R2);
    const Hits h = step_hits();
    if (!p.grounded && o.landed < 0) o.moved = fmaxf(o.moved, dist2d(p.pos, hero));
    if (air && p.grounded && o.landed < 0) o.landed = f;
    air |= !p.grounded;
    if (o.marked < 0 && newest(MK_SWEEP)) o.marked = f;
    if (h.dmg[0] > 0.0f && ++o.hits == 2) o.second = f;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("5) talpa dei crateri: sotto terra niente la tocca; il cerchio dove sbuca; chi resta dentro vola in alto, chi esce o salta no") {
  // Under the ground: shots, explosions and hits pass.
  start_luna(0, 1, "0");
  const Vec3 c = arena(8, 6);
  put(0, c);
  const int k = spawn_at(MO_TALPA, c + v3(4.0f, 0.0f, 0.0f));
  step();
  const bool under = k >= 0 && g.mo[k].under && g.mo[k].state == luna::MOLE_UNDER;
  const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
  if (k >= 0) {
    damage_monster(g, k, 50.0f, 0, v3(1, 0, 0), 2.0f, true);
    explode(g, g.mo[k].pos, 2.5f, 80.0f, 0, 3.0f, false);
    Shot* s = shot_new(g, SK_BULLET, 0, g.mo[k].pos + v3(-1.5f, 0.85f, 0.0f), v3(14.0f, 0.0f, 0.0f));
    if (s) {
      s->dmg = 30.0f;
      s->r = 0.15f;
      s->left = 4.0f;
    }
    shot("talpa_sotto_terra");
    for (int f = 0; f < 15; ++f) {
      put(0, c);
      step_hits();
    }
  }
  snprintf(buf, sizeof(buf), "sotto terra (%d): un colpo, un'esplosione e un proiettile che le passa sopra non la toccano (vita %.0f su %.0f)", under,
           k >= 0 ? (double)g.mo[k].hp : 0.0, (double)hp0);
  EXPECT(under && g.mo[k].alive && g.mo[k].hp == hp0, buf);

  const float dmg = MONS[MO_TALPA].dmg * diff_dmg(g);
  const Sprung a = mole_scene(0);
  snprintf(buf, sizeof(buf), "sotto l'eroe il cerchio di %.1f m (a %.2f m dall'eroe); dopo %d fotogrammi sbuca: %.1f di danno (%.1f) e l'eroe vola a %.2f m",
           (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg, (double)a.flew);
  EXPECT(a.mark_at >= 0 && fabsf(a.r - 1.1f) < 0.01f && a.off < 1.0f && a.hit_after >= 40 && a.hit_after <= 46 && fabsf(a.dmg - dmg) < 0.01f &&
             a.flew > 1.4f,
         buf);
  const Sprung b = mole_scene(1);
  const Sprung cj = mole_scene(2);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe esce (%.1f di danno) o salta (%.1f): niente", (double)b.dmg, (double)cj.dmg);
  EXPECT(b.mark_at >= 0 && cj.mark_at >= 0 && b.dmg == 0.0f && cj.dmg == 0.0f, buf);

  // Out of the ground: stunned at first (and the hits reach it), then the scratch in its marked sector
  // at whoever is next to it; then into the ground again.
  {
    const int m_k = b.k;
    Monster& m = g.mo[m_k];
    const bool out = m.alive && !m.under && m.state == luna::MOLE_OUT && m.el_cd > 0;
    const float h1 = m.hp;
    damage_monster(g, m_k, 5.0f, 0, v3(1, 0, 0), 0.0f, true);
    const bool hit = m.hp < h1;
    const Vec3 near = m.pos + v3(0.0f, 0.0f, 1.0f);
    int sweep_at = -1, hit_at = -1, f = 0, dived = -1;
    float took = 0.0f, half = 0.0f, r = 0.0f;
    for (; f < 400; ++f) {
      if (hit_at < 0) put(0, near);
      const Hits h = step_hits();
      const Marker* sw = newest(MK_SWEEP);
      if (sweep_at < 0 && sw) {
        sweep_at = f;
        half = marker_sweep_half(*sw);
        r = sw->r;
        shot("talpa_graffio");
      }
      if (h.dmg[0] > 0.0f && hit_at < 0) {
        hit_at = f;
        took = h.dmg[0];
      } else if (h.dmg[0] > 0.0f && f < hit_at + 30) {
        took += h.dmg[0];
      }
      if (hit_at >= 0 && m.under && dived < 0) dived = f;
    }
    snprintf(buf, sizeof(buf), "fuori dalla terra stordita (%d), i colpi la prendono (%d); poi il graffio: settore di %.1f m e %.0f gradi per lato "
             "segnato al fotogramma %d, il colpo al %d (%.1f di danno, %.1f); di nuovo sotto terra al %d", out, hit, (double)r,
             (double)(half * 57.3f), sweep_at, hit_at, (double)took, (double)(dmg * 0.6f), dived);
    EXPECT(out && hit && sweep_at >= 0 && hit_at - sweep_at >= 22 && hit_at - sweep_at <= 27 && fabsf(took - dmg * 0.6f) < 0.01f && dived > hit_at,
           buf);
  }

  // A crevasse across the zone between the mole and the hero: it does not pass under it.
  start_luna(0, 1, "0");
  const Vec3 c2 = arena(8, 6);
  crevasse(c2.x, 2);
  const int k2 = spawn_at(MO_TALPA, c2 + v3(-4.0f, 0.0f, 0.0f));
  int over = 0, frames_under = 0;
  float nearest = 99.0f;
  for (int f = 0; f < 900 && k2 >= 0; ++f) {
    put(0, c2 + v3(4.0f, 0.0f, 0.0f));
    step_hits();
    const Monster& m = g.mo[k2];
    if (level_pit_at(&g.L, m.pos.x, m.pos.z)) over++;
    if (m.under) frames_under++;
    nearest = fminf(nearest, dist2d(m.pos, g.pl[0].pos));
  }
  snprintf(buf, sizeof(buf), "un crepaccio tra la talpa e l'eroe: %d fotogrammi sotto terra, mai sopra il crepaccio (%d), al massimo a %.1f m dall'eroe",
           frames_under, over, (double)nearest);
  EXPECT(k2 >= 0 && frames_under > 100 && over == 0 && nearest > 2.5f, buf);

  // Thrown up (no control until they land), the hero is not scratched in the air nor as soon as they
  // land: the scratch is marked only 20 frames after it (and lands after its wind-up), so who gets away
  // at once is hit only by the blow that threw them; who stays is scratched, but could have avoided it.
  // (0.7 review: the scratch was aimed at them in the air and landed 8 frames after they came down.)
  for (int giant = 0; giant < 2; ++giant) {
    const int wind = giant ? 30 : 24;
    const Thrown s = thrown_scene(giant != 0, 0), r = thrown_scene(giant != 0, 1), j = thrown_scene(giant != 0, 2);
    snprintf(buf, sizeof(buf), "%s che sbuca davanti a un eroe con le spalle al muro: lanciato dritto in su (spostato di %.2f m), giu' al fotogramma %d; "
             "se resta li' il graffio e' segnato al %d e arriva al %d; chi corre via appena puo' prende %d colpi, chi salta subito %d",
             giant ? "talpa gigante" : "talpa", (double)s.moved, s.landed, s.marked, s.second, r.hits, j.hits);
    EXPECT(s.landed > 0 && s.moved < 0.5f && s.hits == 2 && s.marked >= s.landed + 20 && s.second >= s.landed + 20 + wind && r.landed > 0 &&
               r.hits == 1 && j.landed > 0 && j.hits == 1,
           buf);
  }
}

// --- 6) spitter -------------------------------------------------------------------------------------------

TEST_CASE("6) sputasassi: tre sassi lenti in fila verso l'eroe, ognuno col suo cerchio; chi esce dai cerchi non e' colpito; indietreggia") {
  const float dmg = MONS[MO_SPUTASASSI].dmg * diff_dmg(g);
  for (int pass = 0; pass < 2; ++pass) {                  // the hero stays; the hero walks out of the circles
    start_luna(0, 1, "0");
    const Vec3 c = arena(9, 6);
    const Vec3 hero = c + v3(3.5f, 0.0f, 0.0f);
    put(0, hero);
    const int k = spawn_at(MO_SPUTASASSI, c + v3(-3.5f, 0.0f, 0.0f));
    int loaded = -1, stones = 0, marks = 0, first_mark = -1, hit_at = -1;
    float took = 0.0f, worst = 0.0f, min_life = 1e9f;
    Vec3 mk_pos[3];
    for (int f = 0; f < 400 && k >= 0 && (first_mark < 0 || f < first_mark + 145); ++f) {   // (one volley: the next comes later)
      if (pass == 0 || first_mark < 0) put(0, hero);
      int before = 0;
      for (int i = 0; i < MAX_SHOTS; ++i) before += g.sh[i].alive && g.sh[i].kind == SK_STONE;
      const int marks0 = count_marks(MK_LOB);
      const Hits h = step_hits();
      if (loaded < 0 && g.mo[k].state == luna::SPIT_LOAD) {
        loaded = f;
        shot("sputasassi_carica");
      }
      int now = 0;
      for (int i = 0; i < MAX_SHOTS; ++i) now += g.sh[i].alive && g.sh[i].kind == SK_STONE;
      if (now > before) stones += now - before;
      if (count_marks(MK_LOB) > marks0) {
        const Marker* mk = newest(MK_LOB);
        if (marks < 3) mk_pos[marks] = mk->pos;
        marks++;
        worst = fmaxf(worst, fabsf(mk->r - 1.0f));
        min_life = fminf(min_life, (float)mk->life);
        if (first_mark < 0) {
          first_mark = f;
          if (pass == 1) g_pads[0].ly = 1.0f;              // sideways, across the row
        }
      }
      if (first_mark >= 0 && f == first_mark + 30) {
        memset(g_pads, 0, sizeof(g_pads));
        if (pass == 0) shot("sputasassi_sassi");
      }
      if (h.dmg[0] > 0.0f) {
        if (hit_at < 0) hit_at = f;
        took += h.dmg[0];
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    // The row: near, middle (on the hero), far, 1.8 m apart along the line from the spitter.
    const bool row = marks >= 3 && dist2d(mk_pos[1], hero) < 0.1f && fabsf(dist2d(mk_pos[0], mk_pos[1]) - 1.8f) < 0.05f &&
                     fabsf(dist2d(mk_pos[2], mk_pos[1]) - 1.8f) < 0.05f && dist2d(mk_pos[0], c) < dist2d(mk_pos[2], c);
    if (pass == 0) {
      snprintf(buf, sizeof(buf), "a 7 m gonfia le guance (fotogramma %d), poi %d sassi con %d cerchi di 1 m in fila (%d), che cadono dopo almeno %.0f "
               "fotogrammi; l'eroe fermo al centro prende un sasso solo, %d fotogrammi dopo il primo cerchio: %.1f (%.1f)", loaded, stones, marks, row,
               (double)min_life, hit_at - first_mark, (double)took, (double)dmg);
      EXPECT(loaded >= 0 && stones == 3 && marks == 3 && row && worst < 0.01f && min_life >= 100.0f && hit_at - first_mark >= 100 &&
                 fabsf(took - dmg) < 0.01f,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "visto il primo cerchio l'eroe esce di lato: nessun sasso lo prende (%.1f di danno)", (double)took);
      EXPECT(marks == 3 && took == 0.0f, buf);
    }
  }
  // A hero that keeps 2.5 m from it: it backs off slowly, and it does not spit at whoever is so near.
  start_luna(0, 1, "0");
  const Vec3 c = arena(9, 6);
  const int k = spawn_at(MO_SPUTASASSI, c + v3(-3.0f, 0.0f, 0.0f));
  const Vec3 from = k >= 0 ? g.mo[k].pos : c;
  int loads = 0;
  for (int f = 0; f < 120 && k >= 0; ++f) {
    put(0, g.mo[k].pos + v3(-2.5f, 0.0f, 0.0f));
    step_hits();
    loads += g.mo[k].state == luna::SPIT_LOAD;
  }
  const float backed = k >= 0 ? g.mo[k].pos.x - from.x : 0.0f;
  snprintf(buf, sizeof(buf), "un eroe a 2,5 m: in 2 secondi indietreggia di %.2f m (piano: al massimo %.2f) e non sputa (%d)", (double)backed,
           (double)(MONS[MO_SPUTASASSI].speed * 1.1f * 2.0f * 0.6f), loads);
  EXPECT(k >= 0 && backed > 1.0f && backed < MONS[MO_SPUTASASSI].speed * 1.1f * 2.0f * 0.6f && loads == 0, buf);
}

// --- 7) regolith golem --------------------------------------------------------------------------------------

TEST_CASE("7) golem di regolite: il cerchio ai piedi, il piede, l'onda d'urto; chi salta l'onda non e' colpito") {
  const float dmg = MONS[MO_GOLEM].dmg * diff_dmg(g), wave = 22.0f * diff_dmg(g);
  // Hero 0 at 2.6 m (out of the circle, the wave takes it), hero 1 at 1 m (in the circle: the foot, not
  // the wave as well), hero 2 at 3.2 m jumps the wave, hero 3 at 6 m (beyond the wave).
  start_luna(0, 4, "0123");
  const Vec3 c = arena(9, 6);
  const Vec3 at[4] = { c + v3(2.6f, 0.0f, 0.0f), c + v3(0.0f, 0.0f, 1.0f), c + v3(-3.2f, 0.0f, 0.0f), c + v3(0.0f, 0.0f, -6.0f) };
  for (int i = 0; i < 4; ++i) put(i, at[i]);
  const int k = spawn_at(MO_GOLEM, c);
  int mark_at = -1, stomp_at = -1, hit_at[4] = { -1, -1, -1, -1 };
  float took[4] = { 0, 0, 0, 0 }, foot = 0.0f, ring = 0.0f;
  for (int f = 0; f < 300 && k >= 0 && (stomp_at < 0 || f < stomp_at + 80); ++f) {   // (one stomp: its wave lasts 75 frames)
    for (int i = 0; i < 4; ++i)
      if (stomp_at < 0 || i != 2) put(i, at[i]);
    if (stomp_at >= 0 && f == stomp_at + 30) g_pads[2].btn = (uint16_t)(1u << PAD_R2);    // jump: the front gets to 3.2 m 48 frames after the stomp
    if (stomp_at >= 0 && f == stomp_at + 50) g_pads[2].btn = 0;
    const Hits h = step_hits();
    if (mark_at < 0 && newest(MK_LOB)) {
      mark_at = f;
      foot = newest(MK_LOB)->r;
      shot("golem_piede_alzato");
    }
    if (stomp_at < 0 && newest(MK_WAVE)) {
      stomp_at = f;
      ring = newest(MK_WAVE)->r;
    }
    if (stomp_at >= 0 && f == stomp_at + 25) shot("golem_onda");
    for (int i = 0; i < 4; ++i)
      if (h.dmg[i] > 0.0f) {
        if (hit_at[i] < 0) hit_at[i] = f;
        took[i] += h.dmg[i];
      }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "cerchio di %.1f m ai suoi piedi, %d fotogrammi dopo il pestone e l'onda fino a %.1f m; nel cerchio il piede: %.1f (%.1f) e "
           "basta; a 2,6 m l'onda: %.1f (%.1f) dopo %d fotogrammi; chi salta %.1f; a 6 m %.1f", (double)foot, stomp_at - mark_at, (double)ring,
           (double)took[1], (double)dmg, (double)took[0], (double)wave, hit_at[0] - stomp_at, (double)took[2], (double)took[3]);
  EXPECT(mark_at >= 0 && fabsf(foot - 1.5f) < 0.01f && stomp_at - mark_at >= 46 && stomp_at - mark_at <= 49 && fabsf(ring - 5.0f) < 0.01f &&
             fabsf(took[1] - dmg) < 0.01f && hit_at[1] == stomp_at && fabsf(took[0] - wave) < 0.01f && hit_at[0] > stomp_at && took[2] == 0.0f &&
             took[3] == 0.0f,
         buf);
}

// --- 8) queen flea ------------------------------------------------------------------------------------------

TEST_CASE("8) pulce regina: il gran balzo col cerchio dove atterra e l'onda; ogni 10 secondi quattro pulci se c'e' posto") {
  // Hero 0 is the target, 7 m away; hero 1 at 3.4 m from it (the wave), hero 2 too, but it jumps.
  // The second time hero 0 runs out of the circle when it sees it: only the wave finds it.
  int k = -1;
  Vec3 c = v3(0, 0, 0);
  for (int pass = 0; pass < 2; ++pass) {
    start_luna(0, 3, "012");
    c = arena(9, 6);
    const Vec3 at[3] = { c + v3(2.0f, 0.0f, 0.0f), c + v3(2.0f, 0.0f, 3.4f), c + v3(2.0f, 0.0f, -3.4f) };
    for (int i = 0; i < 3; ++i) put(i, at[i]);
    k = elite_at(MO_PULCE, c + v3(-5.0f, 0.0f, 0.0f));
    int mark_at = -1, land_at = -1;
    float took[3] = { 0, 0, 0 }, r = 0.0f, wave_r = 0.0f, high = 0.0f;
    for (int f = 0; f < 260 && k >= 0; ++f) {
      for (int i = 0; i < 3; ++i)
        if ((land_at < 0 || i != 2) && (pass == 0 || i != 0 || mark_at < 0)) put(i, at[i]);
      if (land_at >= 0 && f == land_at + 28) g_pads[2].btn = (uint16_t)(1u << PAD_R2);    // the front gets to 3.4 m 45 frames after the landing
      if (land_at >= 0 && f == land_at + 48) g_pads[2].btn = 0;
      const Hits h = step_hits();
      const Monster& m = g.mo[k];
      if (mark_at < 0 && m.el_act == luna::EM_LEAP && newest(MK_LOB)) {
        mark_at = f;
        r = newest(MK_LOB)->r;
        if (pass == 0) shot("pulce_regina_si_acquatta");
        if (pass == 1) g_pads[0].lx = 1.0f;               // out of the circle (2.5 m: still within the wave)
      }
      if (mark_at >= 0 && f == mark_at + 30) g_pads[0].lx = 0.0f;
      if (mark_at >= 0 && m.el_act == luna::EM_LEAP) high = fmaxf(high, m.fly);
      if (mark_at >= 0 && f == mark_at + 85 && pass == 0) shot("pulce_regina_gran_balzo");
      if (land_at < 0 && newest(MK_WAVE)) {
        land_at = f;
        wave_r = newest(MK_WAVE)->r;
      }
      if (land_at >= 0 && f == land_at + 22 && pass == 0) shot("pulce_regina_onda");
      for (int i = 0; i < 3; ++i) took[i] += h.dmg[i];
    }
    memset(g_pads, 0, sizeof(g_pads));
    const float dmg = k >= 0 ? g.mo[k].dmg : 0.0f;
    if (pass == 0) {
      snprintf(buf, sizeof(buf), "a 7 m il gran balzo: cerchio di %.1f m sull'eroe, atterra %d fotogrammi dopo (in volo fino a %.1f m): lui %.1f (%.1f), "
               "l'onda di %.1f m prende chi e' a 3,4 m: %.1f (%.1f), chi salta %.1f", (double)r, land_at - mark_at, (double)high, (double)took[0],
               (double)(dmg * 2.5f), (double)wave_r, (double)took[1], (double)(dmg * 1.5f), (double)took[2]);
      EXPECT(k >= 0 && mark_at >= 0 && fabsf(r - 2.0f) < 0.01f && land_at - mark_at >= 120 && fabsf(took[0] - dmg * 2.5f) < 0.01f &&
                 fabsf(wave_r - 4.5f) < 0.01f && fabsf(took[1] - dmg * 1.5f) < 0.01f && took[2] == 0.0f && high > 2.5f,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "visto il cerchio l'eroe ne esce: lo prende solo l'onda (%.1f, %.1f)", (double)took[0], (double)(dmg * 1.5f));
      EXPECT(k >= 0 && mark_at >= 0 && fabsf(took[0] - dmg * 1.5f) < 0.01f, buf);
    }
  }
  // Its swarm: four fleas around it when the time is up, not with eight monsters in the zone.
  if (k < 0) return;
  Monster& m = g.mo[k];
  m.el_swarm = 2;
  m.el_cd = 100000;
  step(3);
  const int n1 = count_summoned(MO_PULCE), next = m.el_swarm;
  for (int j = 0; j < 3; ++j) spawn_at(MO_GOLEM, c + v3(-6.0f, 0.0f, -3.0f + 3.0f * (float)j));
  m.el_swarm = 1;
  step(2);
  snprintf(buf, sizeof(buf), "allo scadere quattro pulci chiamate (%d), le prossime tra %d fotogrammi; con 8 mostri in giro nessuna (%d)", n1, next,
           count_summoned(MO_PULCE));
  EXPECT(n1 == 4 && next > 590 && next <= 600 && count_monsters(g) == 8 && count_summoned(MO_PULCE) == 4, buf);
}

// --- 9) giant mole ------------------------------------------------------------------------------------------

TEST_CASE("9) talpa gigante: la corsa sotto terra nella corsia segnata a turno con l'agguato, il cerchio piu' grande; a meta' vita tre talpe") {
  const Vec3 at[2] = { v3(3.0f, 0.0f, 0.0f), v3(3.0f, 0.0f, 3.5f) };   // (from the middle) on the lane, and 3.5 m to its side
  Vec3 c = v3(0, 0, 0);
  for (int pass = 0; pass < 2; ++pass) {                  // hero 0 stays on the lane; it steps out of it when it sees it
    start_luna(0, 2, "01");
    c = arena(9, 6);
    for (int i = 0; i < 2; ++i) put(i, c + at[i]);
    const int k = elite_at(MO_TALPA, c + v3(-4.0f, 0.0f, 0.0f));
    if (k < 0) {
      EXPECT(false, "la talpa gigante arriva");
      return;
    }
    // As it comes: out of the ground for a moment, then its moves. (0.7 review: the test used to put it
    // straight into the end of its time out, the one state where the run was tried, and did not see
    // that by itself the mole never got there: it dived in the same step.)
    Monster& m = g.mo[k];
    int lane_at = -1, under_at = -1, out_at = -1, hit_at = -1, hurt = 0;
    float took[2] = { 0, 0 }, flew = 0.0f, len = 0.0f, yaw_err = 9.0f;
    for (int f = 0; f < 260; ++f) {
      if (hit_at < 0 && (pass == 0 || lane_at < 0)) put(0, c + at[0]);
      put(1, c + at[1]);
      const Hits h = step_hits();
      const Marker* ln = newest(MK_LANE);
      if (lane_at < 0 && ln) {
        lane_at = f;
        len = ln->len;
        yaw_err = fabsf(d_wrap_pi(ln->yaw - yaw_of(at[0].x + 4.0f, at[0].z)));
        if (pass == 0) shot("talpa_gigante_corsia");
        if (pass == 1) g_pads[0].ly = -1.0f;              // out of the lane, away from hero 1
      }
      if (lane_at >= 0 && f == lane_at + 20) memset(g_pads, 0, sizeof(g_pads));
      if (under_at < 0 && m.under && m.el_act == luna::EM_DIG) {
        under_at = f;
        const float hp = m.hp;
        damage_monster(g, k, 100.0f, 0, v3(1, 0, 0), 0.0f, true);
        hurt += m.hp < hp;
      }
      if (under_at >= 0 && f == under_at + 6 && pass == 0) shot("talpa_gigante_scava");
      if (under_at >= 0 && out_at < 0 && !m.under) out_at = f;
      for (int i = 0; i < 2; ++i) took[i] += h.dmg[i];
      if (h.dmg[0] > 0.0f && hit_at < 0) hit_at = f;
      if (hit_at >= 0) flew = fmaxf(flew, g.pl[0].pos.y);
    }
    memset(g_pads, 0, sizeof(g_pads));
    if (pass == 0) {
      snprintf(buf, sizeof(buf), "a 7 m, finito il primo momento fuori dalla terra (fotogramma %d), la corsia lunga %.1f m verso l'eroe (scarto %.2f rad) "
               "per %d fotogrammi, poi sotto terra (nessun danno: %d); nella corsia %.1f (%.1f) e vola a %.1f m, accanto niente (%.1f); fuori alla fine "
               "(%d), stordita (%d)", lane_at, (double)len, (double)yaw_err, under_at - lane_at, hurt, (double)took[0], (double)(m.dmg * 0.9f),
               (double)flew, (double)took[1], out_at, m.el_cd);
      EXPECT(lane_at >= 40 && lane_at <= 50 && len >= 7.0f && yaw_err < 0.05f && under_at - lane_at >= 46 && under_at - lane_at <= 49 && hurt == 0 &&
                 fabsf(took[0] - m.dmg * 0.9f) < 0.01f && flew > 1.2f && took[1] == 0.0f && out_at > under_at,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "vista la corsia l'eroe ne esce di lato: la corsa non lo prende (%.1f)", (double)took[0]);
      EXPECT(lane_at >= 0 && under_at > lane_at && took[0] == 0.0f, buf);
    }
  }
  // The ambush: under the ground to the hero, the circle of 2.1 m; the hero stays in it, or leaves it.
  // As it comes, 3.5 m from the hero: too near for a run (4 to 11 m), so the ambush.
  int k2 = -1;
  for (int pass = 0; pass < 2; ++pass) {
    quiet();
    put(0, c + at[0]);
    k2 = elite_at(MO_TALPA, c + at[0] + v3(-3.5f, 0.0f, 0.0f));
    Monster& m2 = g.mo[k2];
    int mark_at = -1, sprung = -1;
    float r = 0.0f, dmg = 0.0f, flew = 0.0f;
    for (int f = 0; f < 600 && (mark_at < 0 || f < mark_at + 110); ++f) {
      if (sprung < 0 && (pass == 0 || mark_at < 0)) put(0, c + at[0]);
      put(1, c + at[1]);
      const Hits h = step_hits();
      const Marker* mk = newest(MK_LOB);
      if (mark_at < 0 && mk) {
        mark_at = f;
        r = mk->r;
        if (pass == 0) shot("talpa_gigante_cerchio");
        const float dx = g.pl[0].pos.x - mk->pos.x, dz = g.pl[0].pos.z - mk->pos.z, l = sqrtf(dx * dx + dz * dz);
        if (pass == 1) {                                  // away from its middle
          g_pads[0].lx = l > 0.01f ? dx / l : 1.0f;
          g_pads[0].ly = l > 0.01f ? dz / l : 0.0f;
        }
      }
      if (mark_at >= 0 && f == mark_at + 30) memset(g_pads, 0, sizeof(g_pads));
      if (h.dmg[0] > 0.0f && sprung < 0) {
        sprung = f;
        dmg = h.dmg[0];
      }
      if (sprung >= 0) flew = fmaxf(flew, g.pl[0].pos.y);
    }
    memset(g_pads, 0, sizeof(g_pads));
    if (pass == 0) {
      snprintf(buf, sizeof(buf), "l'agguato: cerchio di %.1f m, sbuca %d fotogrammi dopo: %.1f (%.1f), l'eroe vola a %.1f m", (double)r, sprung - mark_at,
               (double)dmg, (double)m2.dmg, (double)flew);
      EXPECT(mark_at >= 0 && fabsf(r - 2.1f) < 0.01f && sprung - mark_at >= 52 && sprung - mark_at <= 58 && fabsf(dmg - m2.dmg) < 0.01f && flew > 2.0f,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "visto il cerchio l'eroe ne esce: niente (%.1f)", (double)dmg);
      EXPECT(mark_at >= 0 && sprung < 0, buf);
    }
  }
  // Half health: three moles, once.
  Monster& m2 = g.mo[k2];
  for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100000;
  m2.hp = m2.hp_max * 0.55f;
  step(2);
  const int above = count_summoned(MO_TALPA);
  m2.hp = m2.hp_max * 0.49f;
  step(2);
  const int called = count_summoned(MO_TALPA);
  m2.hp = m2.hp_max * 0.2f;
  step(30);
  snprintf(buf, sizeof(buf), "sopra meta' vita nessuna talpa (%d); sotto, tre (%d) e poi basta (%d)", above, called, count_summoned(MO_TALPA));
  EXPECT(above == 0 && called == 3 && count_summoned(MO_TALPA) == 3, buf);

  // Left to itself for a minute, with a hero who keeps 7 m from it (out of the circle of an ambush at
  // once): it runs along its lane in turn with the ambush, never two runs in a row.
  start_luna(0, 1, "0");
  const Vec3 c3 = arena(9, 6);
  put(0, c3 + v3(3.0f, 0.0f, 0.0f));
  const int k3 = elite_at(MO_TALPA, c3 + v3(-4.0f, 0.0f, 0.0f));
  int runs = 0, ambushes = 0, last = -1, twice = 0, was_act = EM_NONE, was_state = -1;
  for (int f = 0; f < 3600 && k3 >= 0 && g.mo[k3].alive; ++f) {
    Monster& m3 = g.mo[k3];
    if (dist2d(g.pl[0].pos, m3.pos) < 6.0f && g.pl[0].grounded && m3.state != luna::MOLE_MARK) {
      const Vec3 away = m3.pos + v3(7.0f, 0.0f, 0.0f);
      put(0, level_fits(&g.L, g.zone, away.x, away.z, 0.5f) ? away : m3.pos + v3(-7.0f, 0.0f, 0.0f));
    }
    step_hits();
    m3.hp = m3.hp_max;                                    // (above half health: no moles called)
    if (m3.el_act == luna::EM_DIG && was_act != luna::EM_DIG) {
      twice += last == 1;
      last = 1;
      runs++;
    }
    if (m3.state == luna::MOLE_MARK && was_state != luna::MOLE_MARK) {
      last = 0;
      ambushes++;
    }
    was_act = m3.el_act;
    was_state = m3.state;
  }
  snprintf(buf, sizeof(buf), "un minuto da sola con un eroe a 7 m: corse lungo la corsia %d, agguati %d, due corse di fila %d", runs, ambushes, twice);
  EXPECT(k3 >= 0 && runs >= 3 && ambushes >= 3 && twice == 0, buf);
}

// --- 10) ancient golem --------------------------------------------------------------------------------------

TEST_CASE("10) golem antico: due onde di fila, il macigno a chi sta lontano; a 2/3 e a 1/3 della vita due sputasassi") {
  start_luna(0, 2, "01");
  const Vec3 c = arena(9, 6);
  // Hero 0 at 3.2 m (out of the circle, two waves), hero 1 at 4.5 m: one long jump over both.
  const Vec3 at[2] = { c + v3(3.2f, 0.0f, 0.0f), c + v3(-4.5f, 0.0f, 0.0f) };
  for (int i = 0; i < 2; ++i) put(i, at[i]);
  const int k = elite_at(MO_GOLEM, c);
  if (k < 0) {
    EXPECT(false, "il golem antico arriva");
    return;
  }
  Monster& m = g.mo[k];
  int marks = 0, waves = 0, first_wave = -1, hits0 = 0;
  float took[2] = { 0, 0 }, foot = 0.0f, ring = 0.0f;
  for (int f = 0; f < 320 && (first_wave < 0 || f < first_wave + 125); ++f) {   // (the two stomps: the second wave lasts 80 frames)
    put(0, at[0]);
    if (first_wave < 0) put(1, at[1]);
    if (first_wave >= 0 && f == first_wave + 45) g_pads[1].btn = (uint16_t)(1u << PAD_R2);
    if (first_wave >= 0 && f == first_wave + 65) g_pads[1].btn = 0;
    const int m0 = count_marks(MK_LOB), w0 = count_marks(MK_WAVE);
    const Hits h = step_hits();
    if (count_marks(MK_LOB) > m0) {
      marks++;
      foot = newest(MK_LOB)->r;
      if (marks == 1) shot("golem_antico_piede");
    }
    if (count_marks(MK_WAVE) > w0) {
      waves++;
      ring = newest(MK_WAVE)->r;
      if (first_wave < 0) first_wave = f;
    }
    if (first_wave >= 0 && f == first_wave + 40) shot("golem_antico_due_onde");
    if (h.dmg[0] > 0.0f) hits0++;
    for (int i = 0; i < 2; ++i) took[i] += h.dmg[i];
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "vicino: %d cerchi ai piedi di %.2f m e %d onde fino a %.1f m; a 3,2 m due colpi (%d) da %.1f (%.1f); un salto lungo le "
           "passa tutte e due (%.1f)", marks, (double)foot, waves, (double)ring, hits0, (double)took[0], (double)(m.dmg * 0.6f * 2.0f), (double)took[1]);
  EXPECT(marks == 2 && fabsf(foot - (monster_r(m) + 1.3f)) < 0.01f && waves == 2 && fabsf(ring - 6.5f) < 0.01f && hits0 == 2 &&
             fabsf(took[0] - m.dmg * 0.6f * 2.0f) < 0.02f && took[1] == 0.0f,
         buf);
  // The boulder: a hero 10 m away, alone; it stays, or it walks out of the circle.
  for (int pass = 0; pass < 2; ++pass) {
    start_luna(0, 1, "0");
    const Vec3 c2 = arena(9, 6);
    const Vec3 hero = c2 + v3(5.0f, 0.0f, 0.0f);
    put(0, hero);
    const int kb = elite_at(MO_GOLEM, c2 + v3(-5.0f, 0.0f, 0.0f));
    int lift = -1, mark_at = -1, hit_at = -1;
    float r = 0.0f, took0 = 0.0f, off = 99.0f;
    for (int f = 0; f < 400 && kb >= 0 && (mark_at < 0 || f < mark_at + 140); ++f) {   // (the boulder: then it comes nearer)
      if (pass == 0 || mark_at < 0) put(0, hero);
      const Hits h = step_hits();
      if (lift < 0 && g.mo[kb].el_act == luna::EM_BOULDER) lift = f;
      if (lift >= 0 && f == lift + 30 && pass == 0) shot("golem_antico_macigno");
      if (mark_at < 0 && newest(MK_LOB)) {
        mark_at = f;
        r = newest(MK_LOB)->r;
        off = dist2d(newest(MK_LOB)->pos, hero);
        if (pass == 1) g_pads[0].ly = 1.0f;
      }
      if (mark_at >= 0 && f == mark_at + 30) {
        memset(g_pads, 0, sizeof(g_pads));
        if (pass == 0) shot("golem_antico_macigno_in_volo");
      }
      if (h.dmg[0] > 0.0f) {
        if (hit_at < 0) hit_at = f;
        took0 += h.dmg[0];
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    const float want = kb >= 0 ? g.mo[kb].dmg * 0.9f : 0.0f;
    if (pass == 0) {
      snprintf(buf, sizeof(buf), "a 10 m solleva il macigno (fotogramma %d), lo lancia %d fotogrammi dopo: cerchio di %.1f m sull'eroe (a %.2f m), cade dopo "
               "%d fotogrammi: %.1f (%.1f)", lift, mark_at - lift, (double)r, (double)off, hit_at - mark_at, (double)took0, (double)want);
      EXPECT(lift >= 0 && mark_at - lift >= 40 && mark_at - lift <= 44 && fabsf(r - 1.8f) < 0.01f && off < 0.1f && hit_at - mark_at >= 120 &&
                 fabsf(took0 - want) < 0.01f,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va: il macigno non lo prende (%.1f)", (double)took0);
      EXPECT(mark_at >= 0 && took0 == 0.0f, buf);
    }
  }
  // Reinforcements: two spitters at 2/3 and two more at 1/3.
  start_luna(0, 1, "0");
  const Vec3 c3 = arena(9, 6);
  put(0, c3 + v3(12.0f, 0.0f, 0.0f));
  const int kr = elite_at(MO_GOLEM, c3);
  g.pl[0].invuln = 100000;
  Monster& mr = g.mo[kr];
  mr.cd = 100000;
  mr.hp = mr.hp_max * 0.7f;
  step(2);
  const int n1 = count_summoned(MO_SPUTASASSI);
  mr.hp = mr.hp_max * 0.65f;
  step(2);
  const int n2 = count_summoned(MO_SPUTASASSI);
  mr.hp = mr.hp_max * 0.3f;
  step(2);
  const int n3 = count_summoned(MO_SPUTASASSI);
  step(30);
  snprintf(buf, sizeof(buf), "sputasassi chiamati: sopra i 2/3 %d, sotto %d, sotto 1/3 %d (e restano %d)", n1, n2, n3, count_summoned(MO_SPUTASASSI));
  EXPECT(kr >= 0 && n1 == 0 && n2 == 2 && n3 == 4 && count_summoned(MO_SPUTASASSI) == 4, buf);
}

// --- 11) mini-bosses on foot: they get to every corner ----------------------------------------------------

TEST_CASE("11) mini-boss a piedi: dovunque stia fermo un eroe nell'ultima zona delle mappe della Luna, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_luna(map, 1, "1");                    // (Mochi: the toughest)
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int type = g.L.miniboss;
    if (!in || type < 0 || MONS[type].flying) {
      snprintf(buf, sizeof(buf), "%s: il mini-boss (%s) vola: arriva dappertutto", g.L.name, type >= 0 ? MONS[type].elite_name : "nessuno");
      EXPECT(in && type >= 0 && MONS[type].flying, buf);
      continue;
    }
    // Every cell one walks on at ground level, the hero standing in its middle: the mini-boss comes
    // from where it arrives (the spawn point farthest from the hero) and hits.
    int cells = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
        quiet();
        put(0, p);
        const int k = miniboss_spawn(g, type);
        if (k < 0) {
          missed++;
          continue;
        }
        g.mo[k].rise = 0;
        int f = 0;
        bool hit = false;
        for (; f < 2400 && !hit; ++f) {
          put(0, p);
          const Hits h = step_hits();
          hit = h.dmg[0] > 0.0f;
        }
        cells++;
        frames += f;
        if (!hit) {
          if (!missed) { bx = cx; bz = cz; }
          missed++;
        }
        if (f > slowest) slowest = f;
      }
    snprintf(buf, sizeof(buf), "%s, %s: un eroe fermo in ognuna delle %d caselle dell'ultima zona: colpito ovunque tranne %d (la prima: colonna %d, "
             "riga %d), in media dopo %.1f s, al piu' %.1f s", g.L.name, MONS[type].elite_name, cells, missed, bx + 1, bz + 1,
             cells ? (double)frames / (double)cells / 60.0 : 0.0, (double)slowest / 60.0);
    EXPECT(cells > 100 && missed == 0, buf);
  }
}

// --- 12) triangles -----------------------------------------------------------------------------------------

// Triangles of the moving things of the frame (the map's fixed geometry is not counted).
static int frame_tris(void) {
  static Hud hud;
  FrameDesc fd{};
  view_camera(v, g, CAM_CUT_PLAY);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  int n = 0;
  for (int i = 0; i < fd.nitems; ++i)
    if (!(fd.items[i].flags & ITEM_STATIC) && fd.items[i].mesh) n += fd.items[i].mesh->nt;
  return n;
}

TEST_CASE("12) quanti triangoli: ogni mostro della Luna tra 400 e 1000 in ogni posa, i mini-boss con corona e finiture al piu' 350 in piu'") {
  for (int type = 0; type < MO_NTYPES; ++type) {
    if (MONS[type].world != WORLD_LUNA) continue;
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(type)) continue;
      start_luna(0, 1, "0");
      const Vec3 c = arena(9, 6);
      put(0, c + v3(3.0f, 0.0f, 0.0f));
      const int k = elite ? elite_at(type, c) : spawn_at(type, c);
      for (int f = 0; f < 600 && k >= 0; ++f) {
        put(0, c + v3(3.0f, 0.0f, 0.0f));
        step_hits();
        if (f % 3) continue;
        const int with = frame_tris();
        g.mo[k].alive = false;
        const int without = frame_tris();
        g.mo[k].alive = true;
        most[elite] = with - without > most[elite] ? with - without : most[elite];
        if (!g.mo[k].under) least[elite] = with - without < least[elite] ? with - without : least[elite];
      }
    }
    const bool elite = monster_elite_ok(type);
    snprintf(buf, sizeof(buf), "%s: da %d a %d triangoli%s%s", MONS[type].name, least[0], most[0], elite ? "; il suo mini-boss fino a " : "",
             elite ? "" : "");
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "%d", most[1]);
    EXPECT(least[0] >= 400 && most[0] <= 1000 && (!elite || most[1] <= most[0] + 350), buf);   // (the crown alone is about 180)
  }
}

// --- 13) pictures ------------------------------------------------------------------------------------------

// A free spot of the current zone (no obstacle, crevasse or bush within r) as near as possible to the
// middle of the zone, for the pictures on the maps as they are.
static bool open_spot(float r, Vec3* out) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  float best = 1e30f;
  bool found = false;
  for (int cz = zd.z0; cz <= zd.z1; ++cz)
    for (int cx = zd.x0; cx <= zd.x1; ++cx) {
      const Vec3 p = cell_center(&g.L, cx, cz);
      bool ok = level_fits(&g.L, g.zone, p.x, p.z, r);
      for (int dz = -(int)r; dz <= (int)r && ok; ++dz)
        for (int dx = -(int)r; dx <= (int)r && ok; ++dx) {
          const int t = level_type_at(&g.L, p.x + (float)dx, p.z + (float)dz);
          ok = t == C_FLOOR || t == C_PATH;
        }
      const float d = dist2d(p, mid);
      if (ok && d < best) {
        best = d;
        *out = p;
        found = true;
      }
    }
  return found;
}

TEST_CASE("13) (con --immagini) tutti i mostri della Luna insieme sulle tre mappe") {
  if (!g_shots) return;
  for (int map = 0; map < 3; ++map) {
    // The four, then the three mini-bosses, standing in a row in front of the heroes (the mole out
    // of the ground: one that has just sprung out, still stunned).
    start_luna(map, 2, "01");
    Vec3 c;
    if (!open_spot(3.0f, &c)) continue;
    char name[64];
    for (int pass = 0; pass < 2; ++pass) {
      quiet();
      put(0, c + v3(-1.2f, 0.0f, 2.8f));
      put(1, c + v3(1.2f, 0.0f, 2.8f));
      static const int KIND[4] = { MO_PULCE, MO_TALPA, MO_SPUTASASSI, MO_GOLEM };
      for (int j = 0; j < 4; ++j) {
        if (pass == 1 && !monster_elite_ok(KIND[j])) continue;
        const Vec3 at = c + (pass == 0 ? v3(-3.0f + 2.0f * (float)j, 0.0f, -0.5f) : v3(-3.6f + 2.4f * (float)(j > 2 ? 2 : j), 0.0f, -1.2f));
        const int k = pass == 0 ? spawn_at(KIND[j], at) : elite_at(KIND[j], at);
        if (k < 0) continue;
        Monster& m = g.mo[k];
        m.cd = m.el_cd = 100000;
        m.el_swarm = 100000;
        m.yaw = yaw_of(c.x - at.x, c.z + 2.8f - at.z);
        if (KIND[j] == MO_TALPA) {                        // out of the ground
          m.under = 0;
          m.state = luna::MOLE_OUT;
          m.windup = m.state_t = 100000;
          m.el_cd = 100000;
        }
      }
      for (int f = 0; f < 20; ++f) {
        put(0, c + v3(-1.2f, 0.0f, 2.8f));
        put(1, c + v3(1.2f, 0.0f, 2.8f));
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive && g.mo[k].type != MO_TALPA) {
            g.mo[k].vx = g.mo[k].vz = 0.0f;
            g.mo[k].state_t = 30;                         // (standing, not hopping or walking)
          }
        step_hits();
      }
      snprintf(name, sizeof(name), "%s_luna%d", pass == 0 ? "famiglia" : "mini_boss", map + 1);
      shot(name);
    }
    // The mini-bosses of the map in action: half a minute, a picture every five seconds.
    bool in = true;
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    const int k = in ? miniboss_spawn(g, g.L.miniboss) : -1;
    if (k < 0) continue;
    g.mo[k].rise = 0;
    for (int f = 1; f <= 1800; ++f) {
      top_up();
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      if (g.mo[k].alive) g.mo[k].hp = fmaxf(g.mo[k].hp, g.mo[k].hp_max * 0.6f);
      if (f % 300 == 0) {
        snprintf(name, sizeof(name), "minibossluna%d_%02d", map + 1, f / 300);
        shot(name);
      }
    }
  }
}

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    if (!strcmp(argv[i], "--vicino")) g_close = true;
  }
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  save_open(g_base);
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  // (doctest must not see the options of the program)
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini")) { ++i; continue; }
    if (!strcmp(argv[i], "--vicino")) continue;
    dargv[dargc++] = argv[i];
  }
  const int failed = run_tests(dargc, dargv);
  if (g_shots) swr_shutdown();
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

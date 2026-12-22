// Tests of the monsters and mini-bosses of Jupiter (0.11, slice G1: see docs/pianeti/giove.md and docs/PIANO.md).
// Every monster of Jupiter comes out and acts on the maps of Jupiter, also in a gust, without leaving the grid, ending inside an
// obstacle or getting stuck (the eels never still in a pocket of void far from the heroes, the whales never wedged), always
// over the void while under the clouds; every mini-boss arrives in the last zone and acts; the same fight twice. Then a scene for
// every move (on a stretch of bare ground made in the zone: the maps may change): its mark on the ground comes before its blow,
// standing still in the marked spot hurts (once, as much as it should), leaving it avoids it, and so does jumping where one
// can.
//  - storm ram: 4 to 9 m from its target it paws, the lane of its charge (8 m) marked 0.8 s, then it charges at 9 m/s: whoever
//    stays is hit and thrown aside about 1.5 m (on a bridge over the void: never into it), whoever leaves or jumps is not;
//    against a wall or at the edge of the void it stands dazed 1 s, never over the void; three rams never put two lanes at once
//    on a hero;
//  - lightning eel: it dives into the clouds, swims always over the void, comes up onto the ground of an island near its hero
//    for 2.5 s: the lane of its bolt (9 m) marked 0.8 s, a wall stops it; whoever stays is hit, whoever leaves or jumps is not;
//    back into the clouds; four eels never put two lanes at once on a hero; out of a pocket of void far from the heroes it
//    comes out and goes after them on foot;
//  - wind jellyfish: they float slowly to the nearest hero and sting by touching, one at a time on a hero (never two in the same
//    frame, at most three a second, however many); a gust carries them to the edge of the void, never over it; ten struck down
//    by a bomb, or by Nembo's rain, leave nothing that hurts;
//  - cloud whale: it floats at 1.3 m (the heroes' straight shots hit it), round walls and rocks; born wedged between a wall and
//    a rock it gets out; 3 to 8 m from its target the fan of its blow (8 m) marked 1 s: whoever stays is hit and pushed back 2 m
//    (never into the void), whoever leaves is not (a jump does not take one out of the wind); its touch half its damage;
//  - thunder ram: two charges on two lanes marked one after the other, then the stomp: its circle of 2.5 m marked 0.8 s, then
//    the shock wave: whoever leaves the circle or jumps the wave is not hit; two rams at half health; a hero in a nook too
//    narrow for it gets the stomp;
//  - eel king: it comes up at the edges in turn, never twice at the same one; the lightning that jumps: the lane to the
//    nearest hero within 10 m and from there to the next within 7 m, marked together 0.9 s (never through a wall): whoever
//    stays is hit, whoever leaves or jumps is not; back into the clouds after 7 s out; four jellyfish at 2/3 and at 1/3;
//  - storm whale: the wide blow (6 m, marked 1 s); it sinks into the clouds and comes up under a hero on a circle of 2 m marked
//    1 s: whoever stays is thrown up onto safe ground (never into the void), whoever leaves is not; four jellyfish at 2/3 and
//    at 1/3.
// Together with what Jupiter does: every marked blow leaves a way out on foot, 0.3 s after its mark, without wind and with a gust
// from each of the 8 directions, and on a bridge over the void on foot or with a jump (the whales do not blow at a hero who
// could not walk out of it); whoever an updraft puts down in a blow is not hit before they can move; a monster stunned by Nembo's
// rain drops its move (never a blow without its mark); the thunder ram never pins a hero in a corner; every sound at its moment.
// No push (a charge, a bolt, a blow, a sting, the lightning, the body of a mini-boss) carries a hero into the void; a mini-boss
// gets near enough to hit a hero standing on any cell of the last zones of the maps of Jupiter; how many triangles each monster
// costs; the automatic players beat the mini-bosses and finish the three maps with 1, 2 and 4 players, also with Nembo in the
// team, never all down together (and how long they take, next to Mercury's and Venus's). The game without a frontend (like
// test_rules) and a save in a temporary directory.
//   make build/native/test_giove_mostri && ./build/native/test_giove_mostri [--immagini DIR [--vicino]] [--durate]
// --immagini: also pictures of every monster and mini-boss and of their moves (PPM 640x480, software renderer; the scenes of the
//   moves are on their stretch of bare ground, which the pictures do not show: the map is drawn as it was loaded), on the islands
//   and over the clouds, also in a gust. --vicino: with the camera of GRAFICA as near as it gets.
// --durate: no tests, the maps of Jupiter, of Mercury and of Venus played by 1, 2 and 4 automatic players, with how long their
//   mini-boss lasted from its arrival to its defeat (heroes with EROI1=..., EROI2=..., EROI4=...: their numbers, e.g. EROI2=50 for
//   Nembo and Astro; NEMBO=1: Nembo first in every team; SOLO_GIOVE=1: only the maps of Jupiter; MAPPA=n: only map n, as
//   numbered in what it prints; SEMI=n: n different games each, with what went wrong, SEME=k: only the k-th; TRACCIA_ZONE=1: when each zone, its task and its mini-boss start and end; TRACCIA_DANNI=1: every
//   hit the heroes take, with who is around). TRACCIA_USCITE=1 (tests): the ways out of every move, wind by wind.
#include "game/sim/game_int.h"
#include "game/sim/worlds/giove.h"
#include "game/sim/monsters_int.h"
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

using namespace giove;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the pictures)

static Pad g_pads[MAX_PLAYERS];
static const char* g_shots;        // --immagini
static bool g_close;               // --vicino
static char g_base[64] = "/tmp/pupazzi_test_giove_mostri_XXXXXX";
static char buf[1200];
static int g_snd[NSOUNDS];         // sounds announced by the game (counted by the events below)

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

// No monsters, shots, marks or waves to come: the test decides who is there.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// No gust now nor to come (the scenes of the moves).
static void calm(void) { gust_reset(g); }

// A gust blowing from now towards yaw (the announcement skipped) for `frames` frames.
static void gust_now(float yaw, int frames) {
  gust_reset(g);
  g.gust = GUST_BLOW;
  g.gust_t = 0;
  g.gust_len = frames;
  g.gust_yaw = yaw;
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
  calm();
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
  calm();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return ok && g.screen == SC_PLAY && g.phase == PH_FIGHT && g.L.world == WORLD_GIOVE && g.zone == zone;
}

// Player i standing still at p, on the ground, nothing pushing them.
static void put(int i, Vec3 p) {
  Player& pl = g.pl[i];
  pl.pos = v3(p.x, 0.0f, p.z);
  pl.vx = pl.vz = pl.kx = pl.kz = pl.vy = 0.0f;
  pl.pull_x = pl.pull_z = 0.0f;
  pl.grounded = true;
  pl.tramp_t = 0;
  pl.draft = 0;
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

// A stretch of bare ground in the middle of the current zone (hw columns and hh rows each side, inside the zone): no void, walls,
// rocks, updrafts, crates or things to pick up (for the rules: the drawing stays the map as it was loaded). Its middle.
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

// Cells from (x0, z0) to (x1, z1) (world coordinates: the cells that contain them) made of that type: a wall C_WALL, a rock
// C_ROCK, the void C_PIT.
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

// The newest mark of that kind on the ground (the one with the fewest frames).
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
// Is p (a hero's feet) in a lane marked on the ground (MK_LANE: from its start towards its yaw, len long, r wide on each side),
// their body touching it?
static bool in_lane_mark(const Marker& mk, Vec3 p) {
  const Vec3 d = dir_yaw(mk.yaw);
  const float vx = p.x - mk.pos.x, vz = p.z - mk.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= mk.len + PL_R && fabsf(across) <= mk.r + PL_R;
}
// How many lanes marked on the ground (still filling) cover hero i now.
static int lanes_on(int i) {
  int n = 0;
  for (int k = 0; k < MAX_MARKERS; ++k)
    n += g.mk[k].alive && g.mk[k].kind == MK_LANE && g.mk[k].t <= g.mk[k].fire_at && in_lane_mark(g.mk[k], g.pl[i].pos);
  return n;
}
// How many blows marked on the ground and still to come (lanes, sectors, circles) cover hero i now.
static int blows_on(int i) {
  int n = lanes_on(i);
  const Vec3 p = g.pl[i].pos;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& mk = g.mk[k];
    if (!mk.alive) continue;
    if (mk.kind == MK_LOB && dist2d(mk.pos, p) <= mk.r + PL_R) n++;
    if (mk.kind == MK_SWEEP && mk.t <= mk.fire_at) {
      const float dx = p.x - mk.pos.x, dz = p.z - mk.pos.z, d = sqrtf(dx * dx + dz * dz);
      if (d <= mk.r + PL_R && (d < 0.5f || fabsf(d_wrap_pi(yaw_of(dx, dz) - mk.yaw)) <= marker_sweep_half(mk) + PL_R / d)) n++;
    }
  }
  return n;
}

// Where hero i steps to leave the blows marked over them: of eight directions, the first whose point 1.8 m away is under no mark
// (and on the ground); the stick for it.
static void step_out(int i) {
  const Vec3 p = g.pl[i].pos;
  for (int a = 0; a < 8; ++a) {
    const Vec3 d = dir_yaw((float)a * (D_PI / 4.0f)), q = p + d * 1.8f;
    if (level_hole_at(&g.L, q.x, q.z) || level_blocked(&g.L, p + v3(0, 0.5f, 0), q + v3(0, 0.5f, 0))) continue;
    const Vec3 keep = g.pl[i].pos;
    g.pl[i].pos = q;
    const int n = blows_on(i);
    g.pl[i].pos = keep;
    if (n > 0) continue;
    g_pads[i].lx = d.x;
    g_pads[i].ly = d.z;
    return;
  }
}

// Game screen as the player would see it (640x480, software renderer), with --immagini (the big message of the start of the
// map, which would cover the scene, is put away). With --vicino the camera of GRAFICA as near as it gets.
static void write_ppm(const char* name, const uint32_t* fb) {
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
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_set_gfx(v, g_close ? -2 : 0, 0, false);
  view_camera(v, g, CAM_CUT_PLAY);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

// Hits taken by every hero in a frame: the damage of each (0: none) after one step; the health is then put back.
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

// Hero i jumps (R2 held for 18 frames, from the next step).
static int g_jump[MAX_PLAYERS];
static void jump(int i) { g_jump[i] = 18; }
static Hits step_jump(void) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    g_pads[i].btn = g_jump[i] > 0 ? (uint16_t)(1u << PAD_R2) : 0;
    if (g_jump[i] > 0) g_jump[i]--;
  }
  return step_hits();
}

// Out of place: not a number, outside the grid, or (out of the clouds) with its body in an obstacle. Under the clouds: a swimmer
// always over the void, a flyer (the storm whale diving under the islands) within the rectangle of its zone.
static bool misplaced(const Monster& m) {
  int cx, cz;
  if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) return true;
  if (m.under) {
    const ZoneDef& zd = g.L.zones[g.zone];
    if (MONS[m.type].flying) return m.pos.x < zd.wx0 || m.pos.x > zd.wx1 || m.pos.z < zd.wz0 || m.pos.z > zd.wz1;
    return !mon::lava_under(g, m.pos);
  }
  const int body = MONS[m.type].flying ? BODY_FLY : BODY_WALK;
  return !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, body);
}

// How near a hero a monster of Jupiter waits for its moves: the walkers touch them; an eel at the edge of the clouds and a whale
// that keeps its distance wait within their reach (8 m) for their bolt and their blow.
static float waits_within(const Monster& m) { return m.type == MO_ANGUILLA || m.type == MO_BALENA ? 8.5f : 1.8f + monster_r(m); }

// What happened in a run: monsters out of the grid or inside an obstacle (or not over the void under the clouds), flyers out of
// their zone, monsters gone (the heroes never shoot), hits on the heroes, how far the monsters went in all, the most seen at
// once, frames of the gust; the longest time a monster stayed stuck (in the same place, doing the same thing, with no hero
// within its reach) and which one; the most blows marked at once over a hero.
struct Run {
  int outside, inside, out_zone, gone, hits, most, gust, stuck, stuck_type, blows;
  float walked;
  uint64_t hash;
};

// Frames of the fight with the heroes standing still at their starts (they never go down: their health is put back every frame,
// the hits are counted; they are put back where they were every frame).
static Run fight(int frames) {
  Run r = { 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0.0f, 1469598103934665603ull };
  Vec3 last[MAX_MONSTERS], home[MAX_PLAYERS], anchor[MAX_MONSTERS];
  bool was[MAX_MONSTERS];
  int still[MAX_MONSTERS], what[MAX_MONSTERS], up[MAX_MONSTERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) home[i] = g.pl[i].pos;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    last[k] = anchor[k] = g.mo[k].pos;
    was[k] = g.mo[k].alive;
    still[k] = 0;
    what[k] = -1;
    up[k] = 0;
  }
  for (int f = 0; f < frames; ++f) {
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      hp[i] = g.pl[i].hp;
      if (g.pl[i].active) put(i, home[i]);
    }
    step();
    int alive = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      const Monster& m = g.mo[k];
      if (was[k] && !m.alive) r.gone++;
      if (!was[k] && m.alive) up[k] = 0;
      was[k] = m.alive;
      if (!m.alive) continue;
      up[k] = m.rise > 0 ? 0 : up[k] + 1;                 // (frames out of the ground: the first, before its first step, not checked)
      alive++;
      int cx, cz;
      if (!(m.pos.x == m.pos.x && m.pos.z == m.pos.z && m.pos.y == m.pos.y) || !level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz)) r.outside++;
      else if (up[k] >= 2 && misplaced(m)) {
        r.inside++;
        if (getenv("TRACCIA_FUORI"))
          printf("    f%4d fuori posto: %s%s a %.2f %.2f, stato %d, mossa %d, sotto %d, in alto %.2f\n", f, MONS[m.type].word, m.elite ? "*" : "", (double)m.pos.x,
                 (double)m.pos.z, m.state, m.el_act, m.under, (double)m.fly);
      }
      if (m.rise == 0 && !m.under && MONS[m.type].flying && level_zone_at(&g.L, m.pos.x, m.pos.z) != g.zone) r.out_zone++;
      r.walked += dist2d(m.pos, last[k]);
      last[k] = m.pos;
      bool near = false;
      for (int i = 0; i < MAX_PLAYERS; ++i) near |= g.pl[i].active && dist2d(g.pl[i].pos, m.pos) < waits_within(m);
      const int now = m.state * 64 + m.el_act * 2 + (m.under ? 1 : 0);
      const bool held = MONS[m.type].windborne && gust_on(g);   // (a jellyfish held by the wind at the edge of the void)
      if (near || held || now != what[k] || dist2d(m.pos, anchor[k]) > 0.5f) {
        anchor[k] = m.pos;
        what[k] = now;
        still[k] = 0;
      } else if (++still[k] > r.stuck) {
        r.stuck = still[k];
        r.stuck_type = m.type;
      }
    }
    r.most = alive > r.most ? alive : r.most;
    r.gust += gust_on(g) ? 1 : 0;
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (g.pl[i].active && blows_on(i) > r.blows) r.blows = blows_on(i);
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

static const int TYPES[4] = { MO_ARIETE, MO_ANGUILLA, MO_MEDUSA, MO_BALENA };

TEST_CASE("1) ogni mostro di Giove esce e agisce per 20 secondi sulle tre mappe, anche nella raffica, senza uscire dalla griglia, entrare negli "
          "ostacoli ne' restare bloccato (le anguille mai ferme in una sacca, le balene mai incastrate); sotto le nubi sempre sopra il vuoto") {
  game_init(g);                 // (it reads the maps)
  EXPECT(giove_map(0) >= 0 && giove_map(3) >= 0 && maps_is_boss(giove_map(3)) && giove_map(4) < 0, "le mappe di Giove ci sono: tre e l'arena della macchia");
  int paws = 0, bolts = 0, stings = 0, blows = 0;
  for (int map = 0; map < 3; ++map)
    for (int gust = 0; gust < 2; ++gust)
      for (int t = 0; t < 4; ++t) {
        const int type = TYPES[t];
        const bool in = start_giove(map, 2, "01");
        if (gust) gust_call(g, 900);
        int out = 0;
        for (int k = 0; k < 4; ++k) out += monster_spawn(g, type, false, 0) ? 1 : 0;
        const Run r = fight(1200);
        snprintf(buf, sizeof(buf), "%s, %s%s: %d usciti, 20 s con due eroi fermi: %d colpi agli eroi, %.0f m percorsi in tutto, fuori dalla griglia %d, "
                 "fuori posto %d, fuori dalla zona %d, spariti %d, fermi al piu' %.1f s (%s), al piu' %d colpi segnati insieme su un eroe (%d fotogrammi di "
                 "raffica)", g.L.name, MONS[type].name, gust ? " nella raffica" : "", out, r.hits, (double)r.walked, r.outside, r.inside, r.out_zone, r.gone,
                 (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno", r.blows, r.gust);
        EXPECT(in && out == 4 && r.most >= 1 && r.outside == 0 && r.inside == 0 && r.out_zone == 0 && r.gone == 0 && (r.hits > 0 || r.walked > 4.0f) &&
                   r.stuck < 4 * 60 && r.blows <= 1 && (gust ? r.gust >= 600 : r.gust == 0),
               buf);
        paws += g_snd[SND_RAM_PAW];
        bolts += g_snd[SND_EEL_BOLT];
        stings += g_snd[SND_JELLY_STING];
        blows += g_snd[SND_WHALE_BLOW];
      }
  snprintf(buf, sizeof(buf), "sulle tre mappe: %d cariche annunciate, %d fulmini, %d punture, %d soffi", paws, bolts, stings, blows);
  EXPECT(paws > 0 && bolts > 0 && stings > 0 && blows > 0, buf);
}

TEST_CASE("2) ogni mini-boss di Giove arriva nell'ultima zona della sua mappa e agisce per 20 secondi, anche nella raffica") {
  for (int map = 0; map < 3; ++map)
    for (int gust = 0; gust < 2; ++gust) {
      const bool in = start_giove(map, 2, "01", 2);
      if (gust) gust_call(g, 900);
      const int type = g.L.miniboss;
      const int k = in && type >= 0 ? miniboss_spawn(g, type) : -1;
      if (k >= 0) g.mo[k].rise = 0;
      const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
      const Run r = fight(1200);
      snprintf(buf, sizeof(buf), "%s: %s nella zona 3 (%d)%s, vita %.0f, 20 s: %d colpi agli eroi, %.0f m percorsi, fuori dalla griglia %d, fuori posto "
               "%d, fermo al piu' %.1f s (%s)", g.L.name, type >= 0 ? MONS[type].elite_name : "nessun mini-boss", in, gust ? " nella raffica" : "",
               (double)hp0, r.hits, (double)r.walked, r.outside, r.inside, (double)r.stuck / 60.0, r.stuck_type >= 0 ? MONS[r.stuck_type].name : "nessuno");
      EXPECT(in && k >= 0 && MONS[type].world == WORLD_GIOVE && g.mo[k].alive && g.mo[k].elite && r.outside == 0 && r.inside == 0 &&
                 (r.hits > 0 || r.walked > 4.0f) && r.stuck < 8 * 60,
             buf);
    }
  static const int WANT[3] = { MO_ARIETE, MO_ANGUILLA, MO_BALENA };
  bool ok = true, hp = true;
  for (int map = 0; map < 3; ++map) {
    start_giove(map, 1, "0");
    ok &= g.L.miniboss == WANT[map];
    const float h = MONS[WANT[map]].hp * MONS[WANT[map]].elite_hp_k;
    hp &= h >= 700.0f && h <= 1700.0f;
  }
  EXPECT(ok && hp, "i mini-boss delle mappe: l'ariete del tuono sulle Fasce, il re delle anguille sulle Aurore, la balena del temporale nell'Ovale; con "
                   "una vita tra 700 e 1700");
}

TEST_CASE("3) la stessa lotta due volte: tutti i mostri di Giove insieme, con una raffica, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  int most = 0;
  for (int run = 0; run < 2; ++run) {
    start_giove(1, 2, "05");
    gust_call(g, 600);
    for (int t = 0; t < 4; ++t) {
      monster_spawn(g, TYPES[t], false, 0);
      monster_spawn(g, TYPES[t], false, 0);
    }
    const Run r = fight(1500);
    h[run] = r.hash;
    most = r.blows > most ? r.blows : most;
  }
  snprintf(buf, sizeof(buf), "25 s con due mostri per tipo e una raffica: impronte %016llx e %016llx; al piu' %d colpi segnati insieme su un eroe",
           (unsigned long long)h[0], (unsigned long long)h[1], most);
  EXPECT(h[0] == h[1] && most <= 1, buf);
}

// --- 4) storm ram -----------------------------------------------------------------------------------------------

// A ram 6 m west of hero 0 (east of the middle of a stretch of bare ground), its charge at them. how 0: they stay; 1: they step
// out of the lane when it appears; 2: they jump as it comes (2.1 m from them). ground 0: bare; 1: the hero on a bridge one cell
// wide over the void (the charge throws them aside: onto the bridge, never off it); 2: a wall across the lane 2 m beyond the
// hero; 3: the void across the lane 2 m beyond the hero (the edge of the island). The frame of the mark and its wind-up, the
// lanes marked, the half width of the lane, the damage, how far the hero ended from the line of the lane, whether the hero or
// the ram was ever over the void, the ram's state at the end of its run and how long it stayed in it, its fastest speed.
struct Charged { int marked, wind, lanes, end_state, end_t; float lane_r, dmg, side, fastest; bool over, ram_over; };
static Charged charge_scene(int how, int ground, const char* pic = 0) {
  Charged o = { -1, 0, 0, -1, 0, 0.0f, 0.0f, 0.0f, 0.0f, false, false };
  start_giove(0, 1, "0");
  const Vec3 c = bare(10, 5);
  const Vec3 h = c + v3(3.0f, 0.0f, 0.0f);
  if (ground == 1) {
    cells(h.x - 2.0f, c.z - 3.0f, h.x + 2.0f, c.z - 1.0f, C_PIT);
    cells(h.x - 2.0f, c.z + 1.0f, h.x + 2.0f, c.z + 3.0f, C_PIT);
  }
  if (ground == 2) cells(h.x + 2.0f, c.z - 2.0f, h.x + 2.0f, c.z + 2.0f, C_WALL);
  if (ground == 3) cells(h.x + 2.0f, c.z - 5.0f, h.x + 6.0f, c.z + 5.0f, C_PIT);
  put(0, h);
  const int k = spawn_at(MO_ARIETE, c - v3(3.0f, 0.0f, 0.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  m.yaw = D_HALF_PI;
  memset(g_jump, 0, sizeof(g_jump));
  bool ran = false, jumped = false;
  float line_z = h.z;
  for (int f = 0; f < 400; ++f) {
    if (o.marked < 0 || (how == 0 && !ran)) put(0, h);
    if (how == 2 && !jumped && m.state == RAM_CHARGE && dist2d(m.pos, g.pl[0].pos) < 2.1f) {
      jump(0);
      jumped = true;
    }
    const Vec3 p0 = m.pos;
    const Hits hh = how == 2 ? step_jump() : step_hits();
    const Marker* mk = newest(MK_LANE);
    if (o.marked < 0 && mk) {
      o.marked = f;
      o.wind = mk->fire_at;
      o.lane_r = mk->r;
      line_z = mk->pos.z;
      if (how == 1) g_pads[0].ly = 1.0f;
    }
    if (pic && o.marked >= 0 && f == o.marked + 30) shot(pic);
    if (how == 1 && o.marked >= 0 && f == o.marked + 25) g_pads[0].ly = 0.0f;
    o.lanes = count_marks(MK_LANE) > o.lanes ? count_marks(MK_LANE) : o.lanes;
    if (hh.dmg[0] > 0.0f && o.marked >= 0) o.dmg += hh.dmg[0];
    if (m.state == RAM_CHARGE) {
      ran = true;
      o.fastest = fmaxf(o.fastest, dist2d(m.pos, p0) * 60.0f);
    }
    o.over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    o.ram_over |= level_hole_at(&g.L, m.pos.x, m.pos.z);
    if (ran && m.state != RAM_CHARGE) {
      if (o.end_state < 0) o.end_state = m.state;
      if (m.state == o.end_state) o.end_t++;
      else break;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 30; ++f) {
    step_hits();
    o.over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
  }
  o.side = fabsf(g.pl[0].pos.z - line_z);
  return o;
}

TEST_CASE("4) ariete di tempesta: a 4-9 m raspa con la corsia della carica (8 m) segnata 0,8 s, poi carica a 9 m/s; chi resta e' colpito e spinto di lato "
          "di 1,5 m (su un ponte sopra il vuoto mai giu'), chi esce o salta no; contro un muro o sull'orlo del vuoto resta stordito 1 s, mai nel vuoto; "
          "tre arieti non mettono mai due corsie insieme su un eroe") {
  const float dmg = MONS[MO_ARIETE].dmg;
  Charged s = charge_scene(0, 0, "ariete_carica");
  snprintf(buf, sizeof(buf), "da 6 m: la corsia (larga %.2f per parte) segnata %d fotogrammi prima, %d corsie; chi resta prende %.1f (riga %.1f per la "
           "difficolta'), finisce a %.2f m dalla linea della corsia; la carica a %.1f m/s", (double)s.lane_r, s.wind, s.lanes, (double)s.dmg, (double)dmg,
           (double)s.side, (double)s.fastest);
  EXPECT(s.marked >= 0 && s.wind == RAM_PAW_T && s.lanes == 1 && s.dmg > 0.0f && s.side > 1.2f && s.side < 2.2f && s.fastest > 8.5f && s.fastest < 9.5f,
         buf);
  const Charged l = charge_scene(1, 0), j = charge_scene(2, 0);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia quando compare prende %.1f, chi salta quando arriva %.1f", (double)l.dmg, (double)j.dmg);
  EXPECT(l.marked >= 0 && l.dmg == 0.0f && j.marked >= 0 && j.dmg == 0.0f, buf);
  const Charged b = charge_scene(0, 1);
  snprintf(buf, sizeof(buf), "su un ponte largo una casella sopra il vuoto: colpito (%.1f), sopra il vuoto %s, l'ariete sopra il vuoto %s", (double)b.dmg,
           b.over ? "SI'" : "mai", b.ram_over ? "SI'" : "mai");
  EXPECT(b.dmg > 0.0f && !b.over && !b.ram_over, buf);
  const Charged w = charge_scene(1, 2), e = charge_scene(1, 3);
  snprintf(buf, sizeof(buf), "contro un muro: stato %d (stordito %d) per %d fotogrammi; sull'orlo del vuoto: stato %d per %d fotogrammi, sopra il vuoto %s",
           w.end_state, RAM_DAZED, w.end_t, e.end_state, e.end_t, e.ram_over ? "SI'" : "mai");
  EXPECT(w.end_state == RAM_DAZED && w.end_t >= RAM_DAZED_T - 2 && e.end_state == RAM_DAZED && e.end_t >= RAM_DAZED_T - 2 && !e.ram_over, buf);

  // Three rams round a hero standing still for 20 s: never two lanes at once on them.
  start_giove(0, 1, "0");
  const Vec3 c = bare(10, 6);
  put(0, c);
  for (int n = 0; n < 3; ++n) spawn_at(MO_ARIETE, c + dir_yaw(D_TWO_PI * (float)n / 3.0f + 0.4f) * 6.0f);
  int most = 0, charges = 0, hits = 0;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    const int before = g_snd[SND_RAM_CHARGE];
    hits += step_hits().dmg[0] > 0.0f;
    charges += g_snd[SND_RAM_CHARGE] - before;
    most = lanes_on(0) > most ? lanes_on(0) : most;
  }
  snprintf(buf, sizeof(buf), "tre arieti attorno a un eroe fermo per 20 s: %d cariche, %d colpi, al piu' %d corsie insieme su di lui", charges, hits, most);
  EXPECT(charges >= 3 && most == 1, buf);
}

// --- 5) lightning eel ---------------------------------------------------------------------------------------------

// An eel on the ground of a stretch of bare ground of Le Aurore, a band of void 3 cells wide 3 m south of the middle; hero 0
// 1 m north of the middle (hero 1, with two, behind a wall 2 m beyond them). It dives, swims to the edge near the hero, comes up
// and fires along its lane (or from the ground, before it dives). how 0: the hero stays; 1: they step out of the lane when it
// appears; 2: they jump as it fires; 3: the eel south of hero 0, a wall across the way 2 m beyond them and hero 1 behind it. The damage to each, whether the lane was marked first and
// how long, its length, how many times it went into the clouds and came out, whether it swam always over the void and came out
// onto the ground, the frames it stayed out to shoot.
struct Bolted { int marked, wind, dives, outs, out_t; float dmg[2], len; bool swam, landed; };
static Bolted eel_scene(int how, const char* pic = 0) {
  Bolted o = { -1, 0, 0, 0, -1, { 0.0f, 0.0f }, 0.0f, true, true };
  start_giove(1, how == 3 ? 2 : 1, how == 3 ? "01" : "0");
  const Vec3 c = bare(10, 6);
  cells(c.x - 9.0f, c.z + 3.0f, c.x + 9.0f, c.z + 5.0f, C_PIT);
  const Vec3 h = c + v3(0.0f, 0.0f, -1.0f), h1 = c + v3(0.0f, 0.0f, -4.0f);
  if (how == 3) {
    cells(c.x - 9.0f, c.z - 3.0f, c.x + 9.0f, c.z - 3.0f, C_WALL);
    put(1, h1);
  }
  put(0, h);
  const int k = spawn_at(MO_ANGUILLA, c + v3(how == 3 ? 0.0f : -5.0f, 0.0f, 2.0f));
  if (k < 0) return o;
  Monster& m = g.mo[k];
  memset(g_jump, 0, sizeof(g_jump));
  bool was_under = false, fired = false;
  int out_at = -1;
  for (int f = 0; f < 1200; ++f) {
    if (o.marked < 0 || how == 0 || how == 3) put(0, h);
    if (how == 3) put(1, h1);
    if (how == 2 && m.state == EEL_AIM && m.state_t == 10) jump(0);
    const Hits hh = how == 2 ? step_jump() : step_hits();
    if (m.under) o.swam &= mon::lava_under(g, m.pos);
    if (m.under && !was_under) {
      o.dives++;
      if (out_at >= 0 && o.out_t < 0) o.out_t = f - out_at;
    }
    if (!m.under && was_under) {
      o.outs++;
      out_at = f;
      o.landed &= !level_hole_at(&g.L, m.pos.x, m.pos.z) && level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m) - 0.03f, PL_STEP, BODY_WALK | BODY_PIT);
    }
    was_under = m.under != 0;
    const Marker* mk = newest(MK_LANE);
    if (o.marked < 0 && mk) {
      o.marked = f;
      o.wind = mk->fire_at;
      o.len = mk->len;
      if (how == 1) g_pads[0].lx = 1.0f;
      if (getenv("TRACCIA_ANGUILLA"))
        printf("    f%d corsia da %.2f %.2f verso %.2f, lunga %.2f; anguilla a %.2f %.2f (sotto %d), bersaglio %d; eroi a %.2f %.2f e %.2f %.2f (dal mezzo)\n", f,
               (double)(mk->pos.x - c.x), (double)(mk->pos.z - c.z), (double)mk->yaw, (double)mk->len, (double)(m.pos.x - c.x), (double)(m.pos.z - c.z), m.under,
               m.target, (double)(g.pl[0].pos.x - c.x), (double)(g.pl[0].pos.z - c.z), (double)(g.pl[1].pos.x - c.x), (double)(g.pl[1].pos.z - c.z));
    }
    if (pic && o.marked >= 0 && f == o.marked + 30) shot(pic);
    if (how == 1 && o.marked >= 0 && f == o.marked + 25) g_pads[0].lx = 0.0f;
    if (o.marked >= 0)
      for (int i = 0; i < 2; ++i) o.dmg[i] += hh.dmg[i];
    fired |= m.state == EEL_BOLT;
    if (fired && o.out_t >= 0) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  return o;
}

TEST_CASE("5) anguilla dei fulmini: si tuffa nelle nubi, nuota sempre sopra il vuoto, esce sulla terra di un'isola vicino al suo eroe per 2,5 s; la "
          "corsia del fulmine (9 m) segnata 0,8 s, un muro la ferma; chi resta e' colpito, chi esce o salta no; poi torna sotto; quattro anguille mai "
          "due corsie insieme su un eroe; da una sacca di vuoto lontana esce e insegue a piedi") {
  const Bolted s = eel_scene(0, "anguilla_fulmine");
  snprintf(buf, sizeof(buf), "tuffi %d, uscite %d, sempre sopra il vuoto %s, uscita sulla terra %s, fuori %.1f s; la corsia (%.1f m) segnata %d "
           "fotogrammi prima, chi resta prende %.1f", s.dives, s.outs, s.swam ? "si'" : "NO", s.landed ? "si'" : "NO", (double)s.out_t / 60.0, (double)s.len,
           s.wind, (double)s.dmg[0]);
  EXPECT(s.dives >= 2 && s.outs >= 1 && s.swam && s.landed && s.out_t >= EEL_OUT_T - 10 && s.out_t <= EEL_OUT_T + 40 && s.wind == EEL_AIM_T &&
             s.dmg[0] > 0.0f && s.len > 3.0f && s.len <= EEL_BOLT_LEN + 0.01f,
         buf);
  const Bolted l = eel_scene(1), j = eel_scene(2), w = eel_scene(3);
  snprintf(buf, sizeof(buf), "chi esce dalla corsia prende %.1f, chi salta %.1f; con un muro 2 m dietro l'eroe la corsia e' lunga %.1f m, l'eroe davanti prende "
           "%.1f e quello dietro il muro %.1f", (double)l.dmg[0], (double)j.dmg[0], (double)w.len, (double)w.dmg[0], (double)w.dmg[1]);
  EXPECT(l.marked >= 0 && l.dmg[0] == 0.0f && j.marked >= 0 && j.dmg[0] == 0.0f && w.marked >= 0 && w.dmg[0] > 0.0f && w.dmg[1] == 0.0f &&
             w.len < EEL_BOLT_LEN - 2.0f,
         buf);

  // Four eels round an island (void on every side of it) with a hero in its middle, for 20 s: never two lanes at once on them.
  start_giove(1, 1, "0");
  Vec3 c = bare(10, 7);
  cells(c.x - 9.0f, c.z - 6.0f, c.x + 9.0f, c.z + 6.0f, C_PIT);
  cells(c.x - 3.0f, c.z - 3.0f, c.x + 3.0f, c.z + 3.0f, C_FLOOR);
  put(0, c);
  for (int n = 0; n < 4; ++n) spawn_at(MO_ANGUILLA, c + dir_yaw(D_TWO_PI * (float)n / 4.0f + 0.3f) * 2.5f);
  int most = 0, fired = 0, hits = 0;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    const int before = g_snd[SND_EEL_BOLT];
    hits += step_hits().dmg[0] > 0.0f;
    fired += g_snd[SND_EEL_BOLT] - before;
    most = lanes_on(0) > most ? lanes_on(0) : most;
  }
  snprintf(buf, sizeof(buf), "quattro anguille attorno a un'isola con l'eroe in mezzo, 20 s: %d fulmini, %d colpi, al piu' %d corsie insieme su di lui", fired,
           hits, most);
  EXPECT(fired >= 4 && most == 1, buf);

  // A pocket of void 14 m from the hero (ground all round it), the eel in it: it comes out and goes after them on foot.
  start_giove(1, 1, "0");
  c = bare(10, 7);
  cells(c.x - 9.0f, c.z - 2.0f, c.x - 7.0f, c.z + 2.0f, C_PIT);
  put(0, c + v3(6.0f, 0.0f, 0.0f));
  int k = spawn_at(MO_ANGUILLA, c + v3(-8.0f, 0.0f, 0.0f));
  if (k >= 0) {
    g.mo[k].under = 1;
    g.mo[k].state = EEL_SWIM;
  }
  int near = -1;
  float least = 1e9f;
  for (int f = 0; f < 1200 && k >= 0 && near < 0; ++f) {
    put(0, c + v3(6.0f, 0.0f, 0.0f));
    step_hits();
    const float d = dist2d(g.mo[k].pos, g.pl[0].pos);
    least = fminf(least, d);
    if (!g.mo[k].under && d < EEL_BOLT_LEN) near = f;
  }
  snprintf(buf, sizeof(buf), "un'anguilla in una sacca di vuoto a 14 m dall'eroe: esce e arriva a tiro dopo %.1f s (al piu' vicino %.1f m)", (double)near / 60.0,
           (double)least);
  EXPECT(near >= 0 && near < 600, buf);
}

// --- 6) wind jellyfish --------------------------------------------------------------------------------------------

TEST_CASE("6) meduse del vento: fluttuano piano verso l'eroe piu' vicino e pungono toccando, una alla volta su un eroe (mai due nello stesso fotogramma, "
          "al piu' tre in un secondo, quante che siano); la raffica le porta fino all'orlo del vuoto, mai sopra; dieci abbattute da una bomba o dalla "
          "pioggia di Nembo non lasciano niente che faccia male") {
  // One jellyfish 6 m from a hero: how fast it comes, its sting.
  start_giove(0, 1, "0");
  Vec3 c = bare(9, 6);
  put(0, c);
  int k = spawn_at(MO_MEDUSA, c + v3(6.0f, 0.0f, 0.0f));
  int stung = -1;
  float sting = 0.0f, fastest = 0.0f;
  for (int f = 0; f < 600 && k >= 0 && stung < 0; ++f) {
    put(0, c);
    const Vec3 p0 = g.mo[k].pos;
    const float d = step_hits().dmg[0];
    fastest = fmaxf(fastest, dist2d(g.mo[k].pos, p0) * 60.0f);
    if (d > 0.0f) {
      stung = f;
      sting = d;
    }
  }
  snprintf(buf, sizeof(buf), "una medusa da 6 m: arriva e punge dopo %.1f s (%.1f di danno), al piu' a %.1f m/s (riga %.1f)", (double)stung / 60.0,
           (double)sting, (double)fastest, (double)MONS[MO_MEDUSA].speed);
  EXPECT(stung > 60 && stung < 400 && sting > 0.0f && fastest <= MONS[MO_MEDUSA].speed * 1.3f, buf);

  // 8 and then 12 jellyfish round a hero standing still for 10 s: one sting at a time.
  for (int n = 8; n <= 12; n += 4) {
    start_giove(0, 1, "1");
    c = bare(9, 7);
    put(0, c);
    int made = 0;
    for (int i = 0; i < n; ++i) made += spawn_at(MO_MEDUSA, c + dir_yaw(D_TWO_PI * (float)i / (float)n) * 3.0f) >= 0;
    const float one = MONS[MO_MEDUSA].dmg * diff_dmg(g);
    float total = 0.0f, worst = 0.0f, win[60];
    for (int i = 0; i < 60; ++i) win[i] = 0.0f;
    int most = 0, stings = 0;
    for (int f = 0; f < 600; ++f) {
      put(0, c);
      int before[MAX_MONSTERS];
      for (int q = 0; q < MAX_MONSTERS; ++q) before[q] = g.mo[q].cd;
      const float d = step_hits().dmg[0];
      int now = 0;
      for (int q = 0; q < MAX_MONSTERS; ++q) now += g.mo[q].alive && g.mo[q].type == MO_MEDUSA && g.mo[q].cd > before[q] + 1;
      most = now > most ? now : most;
      stings += now;
      total += d;
      win[f % 60] = d;
      float s = 0.0f;
      for (int i = 0; i < 60; ++i) s += win[i];
      worst = fmaxf(worst, s);
    }
    snprintf(buf, sizeof(buf), "%d meduse attorno a un eroe fermo per 10 s: %d punture (%.0f di danno), al piu' %d nello stesso fotogramma e %.0f in un "
             "secondo (una puntura %.0f)", made, stings, (double)total, most, (double)worst, (double)one);
    EXPECT(made == n && stings > 0 && most <= 1 && worst <= 3.0f * one + 0.01f, buf);
  }

  // A gust (towards +x) carries jellyfish standing still to the edge of the void, never over it.
  start_giove(0, 1, "0");
  c = bare(9, 6);
  cells(c.x + 4.0f, c.z - 4.0f, c.x + 7.0f, c.z + 4.0f, C_PIT);
  put(0, c - v3(7.0f, 0.0f, 0.0f));
  int ks[3];
  for (int q = 0; q < 3; ++q) {
    ks[q] = spawn_at(MO_MEDUSA, c + v3(-1.0f, 0.0f, -1.0f + (float)q));
    if (ks[q] >= 0) {
      g.mo[ks[q]].speed = 0.0f;
      g.mo[ks[q]].cd = 100000;
    }
  }
  gust_now(D_HALF_PI, 100000);
  bool over = false;
  float went = 1e9f;
  for (int f = 0; f < 300; ++f) {
    put(0, c - v3(7.0f, 0.0f, 0.0f));
    step_hits();
    for (int q = 0; q < 3; ++q) over |= ks[q] >= 0 && g.mo[ks[q]].alive && level_hole_at(&g.L, g.mo[ks[q]].pos.x, g.mo[ks[q]].pos.z);
    if (f == 150) shot("meduse_raffica");
  }
  for (int q = 0; q < 3; ++q) went = ks[q] >= 0 ? fminf(went, g.mo[ks[q]].pos.x - (c.x - 1.0f)) : -1.0f;
  calm();
  snprintf(buf, sizeof(buf), "la raffica porta le meduse ferme di almeno %.1f m verso il vuoto (l'orlo a 4,5 m: si fermano dove fra un secondo sarebbero "
           "sopra il vuoto), mai sopra il vuoto %s", (double)went, over ? "NO" : "si'");
  EXPECT(went > 2.0f && !over, buf);

  // Ten jellyfish round a hero struck down together by a bomb, and ten by Nembo's rain: nothing that hurts is left.
  for (int how = 0; how < 2; ++how) {
    start_giove(0, 1, how ? "5" : "1");
    c = bare(9, 7);
    put(0, c);
    for (int n = 0; n < 10; ++n) {
      const int q = spawn_at(MO_MEDUSA, c + dir_yaw(D_TWO_PI * (float)n / 10.0f) * (0.9f + 0.4f * (float)(n % 3)));
      if (q >= 0) g.mo[q].cd = 1000;
    }
    step();
    if (how == 0) {
      explode(g, c, 3.0f, 500.0f, 0, 2.0f, false);
    } else {
      g.pl[0].rain_at = c;
      g.pl[0].rain_r = 3.0f;
      g.pl[0].rain_t = NEMBO_RAIN_BOLTS * NEMBO_RAIN_EVERY;
    }
    float after = 0.0f;
    for (int f = 0; f < 120; ++f) {
      put(0, c);
      after += step_hits().dmg[0];
    }
    int left = 0;
    for (int q = 0; q < MAX_MONSTERS; ++q) left += g.mo[q].alive;
    snprintf(buf, sizeof(buf), "dieci meduse attorno all'eroe abbattute da %s: ne restano %d, %d segni a terra, %.1f di danno dopo", how ? "la pioggia di Nembo" : "una bomba",
             left, count_marks(MK_POOL) + count_marks(MK_LOB) + count_marks(MK_LANE), (double)after);
    EXPECT(left == 0 && count_marks(MK_POOL) + count_marks(MK_LOB) + count_marks(MK_LANE) == 0 && after == 0.0f, buf);
  }
}

// --- 7) cloud whale -----------------------------------------------------------------------------------------------

// A whale 5 m west of hero 0 (kept there), its blow at them. how 0: they stay; 1: they step out of the fan when it appears; 2:
// they jump as it blows. void_behind: the void 1.5 m behind the hero, where the blow pushes. The frame of the mark and its
// wind-up, its radius and half span, the damage, how far back the hero was pushed, whether they were ever over the void.
struct Blown { int marked, wind; float r, half, dmg, back; bool over; };
static Blown blow_scene(int how, bool void_behind, const char* pic = 0) {
  Blown o = { -1, 0, 0.0f, 0.0f, 0.0f, 0.0f, false };
  start_giove(2, 1, "0");
  const Vec3 c = bare(10, 6);
  const Vec3 h = c + v3(2.5f, 0.0f, 0.0f), at = c - v3(2.5f, 0.0f, 0.0f);
  if (void_behind) cells(h.x + 1.6f, c.z - 4.0f, h.x + 5.0f, c.z + 4.0f, C_PIT);
  put(0, h);
  const int k = spawn_at(MO_BALENA, at);
  if (k < 0) return o;
  Monster& m = g.mo[k];
  memset(g_jump, 0, sizeof(g_jump));
  bool blew = false;
  for (int f = 0; f < 600 && !blew; ++f) {
    if (o.marked < 0 || how == 0 || how == 2) {
      if (o.marked < 0 || m.state == WHALE_BLOW) put(0, h);
    }
    m.pos.x = at.x;
    m.pos.z = at.z;
    if (how == 2 && m.state == WHALE_BLOW && m.state_t == 8) jump(0);
    const Hits hh = how == 2 ? step_jump() : step_hits();
    const Marker* mk = newest(MK_SWEEP);
    if (o.marked < 0 && mk) {
      o.marked = f;
      o.wind = mk->fire_at;
      o.r = mk->r;
      o.half = marker_sweep_half(*mk);
      if (how == 1) g_pads[0].ly = 1.0f;
    }
    if (pic && o.marked >= 0 && f == o.marked + 40) shot(pic);
    if (how == 1 && o.marked >= 0 && m.state != WHALE_BLOW) g_pads[0].ly = 0.0f;
    if (o.marked >= 0) o.dmg += hh.dmg[0];
    blew = m.state == WHALE_REST;
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  for (int f = 0; f < 45; ++f) {
    g.mo[k].cd = 1000;
    step_hits();
    o.over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
  }
  o.back = g.pl[0].pos.x - h.x;
  return o;
}

TEST_CASE("7) balena delle nubi: galleggia a 1,3 m (i colpi dritti degli eroi la prendono), gira attorno ai muri e ai massi, nata incastrata ne esce; a "
          "3-8 m il ventaglio del soffio (8 m) segnato 1 s: chi resta e' colpito e spinto indietro di 2 m (mai nel vuoto), chi esce no (saltare non "
          "toglie dal vento); al contatto meta' del danno") {
  const Blown s = blow_scene(0, false, "balena_soffio");
  snprintf(buf, sizeof(buf), "a 5 m: il ventaglio (%.1f m, %.2f per parte) segnato %d fotogrammi prima; chi resta prende %.1f ed e' spinto indietro di %.1f m",
           (double)s.r, (double)s.half, s.wind, (double)s.dmg, (double)s.back);
  EXPECT(s.marked >= 0 && s.wind == WHALE_BLOW_T && fabsf(s.r - WHALE_BLOW_R) < 0.01f && s.dmg > 0.0f && s.back > 1.6f && s.back < 2.5f, buf);
  const Blown l = blow_scene(1, false), j = blow_scene(2, false), e = blow_scene(0, true);
  snprintf(buf, sizeof(buf), "chi esce dal ventaglio prende %.1f; chi salta %.1f; con il vuoto 1,5 m dietro: colpito (%.1f), spinto di %.1f m, sopra il vuoto %s",
           (double)l.dmg, (double)j.dmg, (double)e.dmg, (double)e.back, e.over ? "SI'" : "mai");
  EXPECT(l.marked >= 0 && l.dmg == 0.0f && j.dmg > 0.0f && e.dmg > 0.0f && !e.over && e.back < 1.6f, buf);

  // How high it floats, and the shots of a hero (the automatic player, Astro) reach it.
  start_giove(2, 1, "0");
  Vec3 c = bare(10, 6);
  put(0, c + v3(0.0f, 0.0f, 4.0f));
  int k = spawn_at(MO_BALENA, c - v3(0.0f, 0.0f, 3.0f));
  float lo = 9.0f, hi = -9.0f;
  const float hp0 = k >= 0 ? g.mo[k].hp : 0.0f;
  bot_reset(g);
  for (int f = 0; f < 600 && k >= 0 && g.mo[k].alive; ++f) {
    g.mo[k].cd = 1000;
    if (f >= 120) {
      lo = fminf(lo, g.mo[k].fly);
      hi = fmaxf(hi, g.mo[k].fly);
    }
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 1);
    game_update(g, pads);
    top_up();
  }
  snprintf(buf, sizeof(buf), "la balena galleggia tra %.2f e %.2f m; i colpi di un eroe le tolgono %.0f di %.0f in 10 s", (double)lo, (double)hi,
           (double)(hp0 - (k >= 0 && g.mo[k].alive ? g.mo[k].hp : 0.0f)), (double)hp0);
  EXPECT(k >= 0 && lo > 1.15f && hi < 1.5f && (!g.mo[k].alive || g.mo[k].hp < hp0 * 0.9f), buf);

  // Its touch: half its damage.
  start_giove(2, 1, "0");
  c = bare(10, 6);
  put(0, c);
  k = spawn_at(MO_BALENA, c + v3(0.0f, 0.0f, -0.9f));
  float touch = 0.0f;
  for (int f = 0; f < 30 && k >= 0 && touch == 0.0f; ++f) {
    g.mo[k].pos = c + v3(0.0f, 0.0f, -0.9f);
    put(0, c);
    touch = step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "al contatto la balena fa %.1f (il suo danno %.1f)", (double)touch, (double)(MONS[MO_BALENA].dmg * diff_dmg(g)));
  EXPECT(touch > 0.0f && fabsf(touch - 0.5f * MONS[MO_BALENA].dmg * diff_dmg(g)) < 0.6f, buf);

  // Born between a wall and a rock where only a walker fits: it gets out, then round a wall to its hero on the other side.
  start_giove(2, 1, "0");
  c = bare(10, 7);
  cells(c.x - 1.0f, c.z - 3.0f, c.x - 1.0f, c.z + 3.0f, C_WALL);
  cells(c.x + 1.0f, c.z, c.x + 1.0f, c.z, C_ROCK);
  cells(c.x - 6.0f, c.z - 5.0f, c.x + 6.0f, c.z - 5.0f, C_WALL);
  put(0, c + v3(0.0f, 0.0f, -7.0f));
  k = spawn_at(MO_BALENA, c);
  int fit = -1, there = -1;
  for (int f = 0; f < 1800 && k >= 0 && there < 0; ++f) {
    put(0, c + v3(0.0f, 0.0f, -7.0f));
    g.mo[k].cd = 1000;
    step_hits();
    const Monster& m = g.mo[k];
    if (fit < 0 && level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, monster_r(m), PL_STEP, BODY_FLY)) fit = f;
    if (dist2d(m.pos, g.pl[0].pos) < 6.0f) there = f;
  }
  snprintf(buf, sizeof(buf), "nata tra un muro e un masso: ci sta dopo %d fotogrammi; arriva a 6 m dall'eroe dietro un muro dopo %.1f s", fit, (double)there / 60.0);
  EXPECT(fit >= 0 && fit <= 2 && there >= 0, buf);

  // In a trap: walls on three sides of it, its hero behind the closed end (a whale that only tried to get nearer would stay there);
  // the way out is a gap of two cells, just wider than it.
  start_giove(2, 1, "0");
  c = bare(11, 7);
  cells(c.x - 3.0f, c.z - 3.0f, c.x + 3.0f, c.z - 3.0f, C_WALL);
  cells(c.x - 3.0f, c.z - 3.0f, c.x - 3.0f, c.z + 3.0f, C_WALL);
  cells(c.x + 3.0f, c.z - 3.0f, c.x + 3.0f, c.z + 3.0f, C_WALL);
  cells(c.x - 3.0f, c.z + 3.0f, c.x - 1.0f, c.z + 3.0f, C_ROCK);
  cells(c.x + 2.0f, c.z + 3.0f, c.x + 3.0f, c.z + 3.0f, C_ROCK);
  const Vec3 far = c + v3(0.0f, 0.0f, -6.5f);
  put(0, far);
  k = spawn_at(MO_BALENA, c + v3(0.0f, 0.0f, -1.0f));
  there = -1;
  for (int f = 0; f < 2400 && k >= 0 && there < 0; ++f) {
    put(0, far);
    g.mo[k].cd = 1000;
    step_hits();
    if (dist2d(g.mo[k].pos, far) < 6.0f && !level_blocked(&g.L, g.mo[k].pos + v3(0, 1.0f, 0), far + v3(0, 1.0f, 0))) there = f;
  }
  snprintf(buf, sizeof(buf), "chiusa su tre lati, con un varco di due caselle dalla parte opposta all'eroe: lo raggiunge dopo %.1f s", (double)there / 60.0);
  EXPECT(there >= 0, buf);
}

// --- 8) thunder ram -------------------------------------------------------------------------------------------------

TEST_CASE("8) ariete del tuono: due cariche su due corsie segnate una dopo l'altra, poi la pestata: il cerchio di 2,5 m segnato 0,8 s e l'onda d'urto; "
          "chi esce dal cerchio o salta l'onda non e' colpito; due arieti a meta' vita; un eroe in una nicchia dove non entra prende la pestata") {
  // The two charges and the stomp at a hero standing still 7 m away (or leaving the circle, or jumping the wave).
  for (int how = 0; how < 3; ++how) {
    start_giove(0, 1, "1");
    const Vec3 c = bare(11, 7);
    put(0, c + v3(3.5f, 0.0f, 0.0f));
    const int k = elite_at(MO_ARIETE, c - v3(3.5f, 0.0f, 0.0f));
    int lanes = 0, lane_at[2] = { -1, -1 }, circle = -1, circle_t = 0, wave = -1, f = 0;
    float circle_r = 0.0f, stomp_dmg = 0.0f, charge_dmg = 0.0f;
    bool stomped = false, jumped = false;
    memset(g_jump, 0, sizeof(g_jump));
    for (; f < 900 && k >= 0; ++f) {
      Monster& m = g.mo[k];
      if (lanes == 0) put(0, g.pl[0].pos);
      if (how == 1 && circle >= 0 && f < circle + 30) {   // out of the circle: away from it
        const float dx = g.pl[0].pos.x - m.pos.x, dz = g.pl[0].pos.z - m.pos.z, l = sqrtf(dx * dx + dz * dz);
        g_pads[0].lx = l > 1e-3f ? dx / l : 1.0f;
        g_pads[0].ly = l > 1e-3f ? dz / l : 0.0f;
      } else {
        g_pads[0].lx = g_pads[0].ly = 0.0f;
      }
      if (how == 2 && wave >= 0 && !jumped && f == wave + 3) {
        jump(0);
        jumped = true;
      }
      const Hits hh = how == 2 ? step_jump() : step_hits();
      if (getenv("TRACCIA_TUONO") && how == 0)
        printf("    f%3d st %d act %d sw %d corsie %d eroe a %.2f m (%.1f %.1f) vita %.0f\n", f, m.state, m.el_act, m.el_swarm, count_marks(MK_LANE),
               (double)dist2d(m.pos, g.pl[0].pos), (double)(g.pl[0].pos.x - c.x), (double)(g.pl[0].pos.z - c.z), (double)hh.dmg[0]);
      const Marker* nw = newest(MK_LANE);
      if (nw && nw->t <= 1 && lanes < 2 && (lanes == 0 || f > lane_at[lanes - 1] + 5)) lane_at[lanes++] = f;
      const Marker* lob = newest(MK_LOB);
      if (circle < 0 && lob) {
        circle = f;
        circle_t = lob->life;
        circle_r = lob->r;
        // (the hero in it, 1.6 m from its middle towards the middle of the stretch, wherever the charges ended)
        const float bx = c.x - m.pos.x, bz = c.z - m.pos.z, bl = sqrtf(bx * bx + bz * bz);
        put(0, bl > 0.5f ? v3(m.pos.x + bx / bl * 1.6f, 0.0f, m.pos.z + bz / bl * 1.6f) : m.pos + v3(1.6f, 0.0f, 0.0f));
        if (how == 0) shot("ariete_tuono_pestata");
      }
      if (wave < 0 && count_marks(MK_WAVE) > 0) wave = f;
      if (circle >= 0) stomp_dmg += hh.dmg[0];
      else charge_dmg += hh.dmg[0];
      if (m.el_act == EM_STOMP) stomped = true;
      if (stomped && m.el_act == EM_NONE && f > circle + 60) break;
    }
    memset(g_pads, 0, sizeof(g_pads));
    memset(g_jump, 0, sizeof(g_jump));
    snprintf(buf, sizeof(buf), "%s: due corsie segnate (ai fotogrammi %d e %d), %.1f di danno dalle cariche; il cerchio di %.1f m segnato %d fotogrammi, l'onda "
             "%d fotogrammi dopo il cerchio, %.1f di danno dalla pestata", how == 0 ? "l'eroe resta" : (how == 1 ? "l'eroe esce dal cerchio" : "l'eroe salta l'onda"),
             lane_at[0], lane_at[1], (double)charge_dmg, (double)circle_r, circle_t, wave - circle, (double)stomp_dmg);
    if (how == 0)
      EXPECT(k >= 0 && lanes == 2 && lane_at[1] > lane_at[0] && circle >= 0 && fabsf(circle_r - STOMP_R) < 0.01f && wave - circle >= STOMP_T - 1 &&
                 stomp_dmg > 0.0f,
             buf);
    else
      EXPECT(k >= 0 && circle >= 0 && wave >= 0 && stomp_dmg == 0.0f, buf);
  }
  // Two rams at half health.
  start_giove(0, 1, "0");
  Vec3 c = bare(10, 7);
  put(0, c + v3(-8.0f, 0.0f, 0.0f));
  int k = elite_at(MO_ARIETE, c + v3(6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.6f, 0.45f, 0.2f };
  for (int s = 0; s < 3 && k >= 0; ++s) {
    g.mo[k].hp = g.mo[k].hp_max * HP[s];
    step();
    n[s] = count_summoned(MO_ARIETE);
  }
  snprintf(buf, sizeof(buf), "arieti chiamati: a 60%% della vita %d, a 45%% %d, a 20%% %d", n[0], n[1], n[2]);
  EXPECT(k >= 0 && n[0] == 0 && n[1] == 2 && n[2] == 2, buf);

  // A hero in a nook too narrow for it (walls on three sides, a cell wide): the stomp reaches them.
  start_giove(0, 1, "1");
  c = bare(10, 7);
  cells(c.x - 1.0f, c.z - 1.0f, c.x - 1.0f, c.z, C_WALL);
  cells(c.x + 1.0f, c.z - 1.0f, c.x + 1.0f, c.z, C_WALL);
  cells(c.x, c.z - 1.0f, c.x, c.z - 1.0f, C_WALL);
  put(0, c);
  k = elite_at(MO_ARIETE, c + v3(0.0f, 0.0f, 5.0f));
  int hit = -1;
  bool stomp = false;
  for (int f = 0; f < 1500 && k >= 0 && hit < 0; ++f) {
    put(0, c);
    g.mo[k].cd = 1000;                                   // (only its moves: no touch)
    if (step_hits().dmg[0] > 0.0f) hit = f;
    stomp |= g.mo[k].el_act == EM_STOMP;
  }
  snprintf(buf, sizeof(buf), "un eroe in fondo a una nicchia larga e profonda una casella: la pestata (%s) lo raggiunge dopo %.1f s", stomp ? "si'" : "NO",
           (double)hit / 60.0);
  EXPECT(hit >= 0 && stomp, buf);
}

// --- 9) eel king ---------------------------------------------------------------------------------------------------

TEST_CASE("9) re delle anguille: esce dalle nubi a turno su bordi diversi; il fulmine che salta: la corsia fino all'eroe piu' vicino entro 10 m e da li' al "
          "secondo entro 7 m, segnate insieme 0,9 s (mai attraverso un muro); chi resta e' colpito, chi esce o salta no; torna nelle nubi dopo 7 s fuori; "
          "quattro meduse a 2/3 e a 1/3") {
  // Two heroes on an island with the void all round it, the king in the clouds: where it comes up, its lightning.
  for (int how = 0; how < 3; ++how) {
    start_giove(1, 2, "01");
    const Vec3 c = bare(11, 8);
    cells(c.x - 10.0f, c.z - 7.0f, c.x + 10.0f, c.z + 7.0f, C_PIT);
    cells(c.x - 4.0f, c.z - 3.0f, c.x + 4.0f, c.z + 3.0f, C_FLOOR);
    const Vec3 h0 = c + v3(-1.5f, 0.0f, 0.0f), h1 = c + v3(2.5f, 0.0f, 1.0f);
    put(0, h0);
    put(1, h1);
    const int k = elite_at(MO_ANGUILLA, c + v3(-7.0f, 0.0f, 0.0f));
    if (k >= 0) {
      g.mo[k].under = 1;
      g.mo[k].state = EEL_SWIM;
    }
    int ups = 0, chains = 0, together = 0, wind = 0, longest_out = 0, out_at = -1, marked = -1;
    float apart = 1e9f, dmg[2] = { 0.0f, 0.0f };
    Vec3 last = v3(0.0f, 0.0f, 0.0f);
    bool was_under = true;
    memset(g_jump, 0, sizeof(g_jump));
    for (int f = 0; f < 2400 && k >= 0; ++f) {
      Monster& m = g.mo[k];
      m.el_cd = 100000;                                  // (no jellyfish: it keeps its health)
      if (marked < 0 || how == 0) {
        put(0, h0);
        put(1, h1);
      }
      if (how == 2 && m.el_act == EM_CHAIN && m.state_t == 10) {
        jump(0);
        jump(1);
      }
      const int before = count_marks(MK_LANE);
      const Hits hh = how == 2 ? step_jump() : step_hits();
      const int made = count_marks(MK_LANE) - before;
      if (made > 0) {
        chains++;
        if (made == 2) together++;
        const Marker* mk = newest(MK_LANE);
        wind = mk ? mk->fire_at : 0;
        if (marked < 0) {
          marked = f;
          if (how == 1) {
            step_out(0);
            step_out(1);
          }
          if (how == 0) shot("re_anguille_fulmine");
        }
      }
      if (how == 1 && marked >= 0 && f == marked + 25) memset(g_pads, 0, sizeof(g_pads));
      if (marked >= 0)
        for (int i = 0; i < 2; ++i) dmg[i] += hh.dmg[i];
      if (!m.under && was_under) {
        if (ups > 0) apart = fminf(apart, dist2d(m.pos, last));
        last = m.pos;
        ups++;
        out_at = f;
      }
      if (m.under && !was_under && out_at >= 0) longest_out = f - out_at > longest_out ? f - out_at : longest_out;
      was_under = m.under != 0;
      if (how != 0 && marked >= 0 && f > marked + CHAIN_T + 30) break;
    }
    memset(g_pads, 0, sizeof(g_pads));
    memset(g_jump, 0, sizeof(g_jump));
    if (how == 0) {
      snprintf(buf, sizeof(buf), "40 s: esce %d volte, due uscite di fila ad almeno %.1f m; fuori al piu' %.1f s; %d fulmini (%d con le due corsie insieme, "
               "segnate %d fotogrammi); danni %.1f e %.1f", ups, (double)apart, (double)longest_out / 60.0, chains, together, wind, (double)dmg[0], (double)dmg[1]);
      EXPECT(ups >= 3 && apart >= KING_APART - 0.5f && longest_out <= KING_OUT_T + 120 && chains >= 2 && together >= 1 && wind == CHAIN_T && dmg[0] > 0.0f &&
                 dmg[1] > 0.0f,
             buf);
    } else {
      snprintf(buf, sizeof(buf), "%s: danni %.1f e %.1f", how == 1 ? "i due eroi escono dalle corsie" : "i due eroi saltano il fulmine", (double)dmg[0], (double)dmg[1]);
      EXPECT(marked >= 0 && dmg[0] == 0.0f && dmg[1] == 0.0f, buf);
    }
  }
  // A hero behind a wall is never in its lightning (the other one, seen, is).
  start_giove(1, 2, "01");
  Vec3 c = bare(11, 8);
  cells(c.x + 1.0f, c.z - 3.0f, c.x + 1.0f, c.z + 3.0f, C_WALL);
  put(0, c + v3(-2.0f, 0.0f, 0.0f));
  put(1, c + v3(3.0f, 0.0f, 0.0f));
  int k = elite_at(MO_ANGUILLA, c + v3(-6.0f, 0.0f, 0.0f));
  int chains = 0;
  float behind = 0.0f, seen = 0.0f;
  for (int f = 0; f < 900 && k >= 0; ++f) {
    put(0, c + v3(-2.0f, 0.0f, 0.0f));
    put(1, c + v3(3.0f, 0.0f, 0.0f));
    g.mo[k].el_cd = 100000;
    const int before = count_marks(MK_LANE);
    const Hits hh = step_hits();
    chains += count_marks(MK_LANE) > before;
    seen += hh.dmg[0];
    behind += hh.dmg[1] > 0.0f && g.mo[k].state == EEL_BOLT ? hh.dmg[1] : 0.0f;
  }
  snprintf(buf, sizeof(buf), "un eroe dietro un muro: %d fulmini, l'eroe visto prende %.1f, quello dietro il muro %.1f", chains, (double)seen, (double)behind);
  EXPECT(chains >= 1 && seen > 0.0f && behind == 0.0f, buf);

  // The jellyfish it calls: four at 2/3, four more at 1/3.
  start_giove(1, 1, "0");
  c = bare(10, 7);
  put(0, c + v3(-8.0f, 0.0f, 0.0f));
  k = elite_at(MO_ANGUILLA, c + v3(6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.7f, 0.6f, 0.3f };
  for (int s = 0; s < 3 && k >= 0; ++s) {
    g.mo[k].hp = g.mo[k].hp_max * HP[s];
    step();
    n[s] = count_summoned(MO_MEDUSA);
  }
  snprintf(buf, sizeof(buf), "meduse chiamate dal re: a 70%% della vita %d, a 60%% %d, a 30%% %d", n[0], n[1], n[2]);
  EXPECT(k >= 0 && n[0] == 0 && n[1] == 4 && n[2] == 8, buf);
}

// --- 10) storm whale -----------------------------------------------------------------------------------------------

TEST_CASE("10) balena del temporale: il soffio largo (6 m) segnato 1 s; il tuffo nelle nubi e l'uscita sotto un eroe, sul cerchio di 2 m segnato 1 s: chi "
          "resta e' lanciato su terra sicura (mai nel vuoto), chi esce no; quattro meduse a 2/3 e a 1/3") {
  // The wide blow at a hero standing still 4 m away.
  start_giove(2, 1, "1");
  Vec3 c = bare(11, 7);
  put(0, c + v3(2.0f, 0.0f, 0.0f));
  int k = elite_at(MO_BALENA, c - v3(2.0f, 0.0f, 0.0f));
  int marked = -1, wind = 0;
  float r = 0.0f, half = 0.0f, dmg = 0.0f;
  for (int f = 0; f < 600 && k >= 0; ++f) {
    Monster& m = g.mo[k];
    if (marked < 0) {
      m.el_swarm = 0;                                    // (its blow first)
      m.pos = c - v3(2.0f, 0.0f, 0.0f);
    }
    put(0, c + v3(2.0f, 0.0f, 0.0f));
    const Hits hh = step_hits();
    const Marker* mk = newest(MK_SWEEP);
    if (marked < 0 && mk) {
      marked = f;
      wind = mk->fire_at;
      r = mk->r;
      half = marker_sweep_half(*mk);
    }
    if (marked >= 0) dmg += hh.dmg[0];
    if (marked >= 0 && f == marked + 40) shot("balena_temporale_soffio");
    if (marked >= 0 && f > marked + wind + 5) break;
  }
  snprintf(buf, sizeof(buf), "il soffio largo: %.1f m, %.2f per parte, segnato %d fotogrammi; chi resta prende %.1f", (double)r, (double)half, wind, (double)dmg);
  EXPECT(marked >= 0 && fabsf(r - WIDE_BLOW_R) < 0.01f && fabsf(half - WIDE_BLOW_HALF) < 0.01f && wind == WIDE_BLOW_T && dmg > 0.0f, buf);

  // The dive: the circle under the hero. how 0: they stay (thrown up onto safe ground); 1: they step out of it; with the void
  // round the hero (a peninsula): never into it.
  for (int how = 0; how < 3; ++how) {
    start_giove(2, 1, "1");
    c = bare(11, 7);
    const Vec3 h = c + v3(2.0f, 0.0f, 0.0f);
    if (how == 2) {
      cells(h.x - 1.0f, c.z - 6.0f, h.x + 6.0f, c.z - 2.0f, C_PIT);
      cells(h.x + 2.0f, c.z - 2.0f, h.x + 6.0f, c.z + 6.0f, C_PIT);
    }
    put(0, h);
    k = elite_at(MO_BALENA, c - v3(3.0f, 0.0f, 0.0f));
    int circle = -1, life = 0, landed = -1;
    float cr = 0.0f, off = 0.0f, hit = 0.0f, far = 0.0f;
    bool over = false, thrown = false;
    for (int f = 0; f < 900 && k >= 0; ++f) {
      Monster& m = g.mo[k];
      if (circle < 0) m.el_swarm = 1;                    // (its dive)
      if (circle < 0 || how == 0 || how == 2) {
        if (!thrown) put(0, h);
      }
      if (how == 1 && circle >= 0 && f < circle + 30) g_pads[0].lx = -1.0f;
      else g_pads[0].lx = 0.0f;
      const Hits hh = step_hits();
      const Marker* lob = newest(MK_LOB);
      if (circle < 0 && lob) {
        circle = f;
        life = lob->life;
        cr = lob->r;
        off = dist2d(lob->pos, h);
        if (how == 0) shot("balena_temporale_tuffo");
      }
      if (hh.dmg[0] > 0.0f && circle >= 0) {
        hit += hh.dmg[0];
        thrown = true;
      }
      if (thrown) {
        over |= level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
        far = fmaxf(far, dist2d(g.pl[0].pos, h));
        if (landed < 0 && g.pl[0].grounded && g.pl[0].tramp_t == 0) landed = f;
      }
      if (circle >= 0 && f > circle + life + 90) break;
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: il cerchio di %.1f m (a %.2f m dall'eroe) segnato %d fotogrammi; danno %.1f, lanciato fino a %.1f m, sopra il vuoto %s",
             how == 0 ? "l'eroe resta" : (how == 1 ? "l'eroe esce" : "l'eroe resta, il vuoto attorno"), (double)cr, (double)off, life, (double)hit, (double)far,
             over ? "SI'" : "mai");
    if (how == 1) EXPECT(circle >= 0 && hit == 0.0f, buf);
    else EXPECT(circle >= 0 && fabsf(cr - SURFACE_R) < 0.01f && life >= SURFACE_T && off < 0.5f && hit > 0.0f && far > 1.5f && !over && landed >= 0, buf);
  }

  // The jellyfish it calls: four at 2/3, four more at 1/3.
  start_giove(2, 1, "0");
  c = bare(10, 7);
  put(0, c + v3(-8.0f, 0.0f, 0.0f));
  k = elite_at(MO_BALENA, c + v3(6.0f, 0.0f, 0.0f));
  int n[3] = { 0, 0, 0 };
  static const float HP[3] = { 0.7f, 0.6f, 0.3f };
  for (int s = 0; s < 3 && k >= 0; ++s) {
    g.mo[k].hp = g.mo[k].hp_max * HP[s];
    step();
    n[s] = count_summoned(MO_MEDUSA);
  }
  snprintf(buf, sizeof(buf), "meduse chiamate dalla balena: a 70%% della vita %d, a 60%% %d, a 30%% %d", n[0], n[1], n[2]);
  EXPECT(k >= 0 && n[0] == 0 && n[1] == 4 && n[2] == 8, buf);
}

// --- 11) no push into the void ---------------------------------------------------------------------------------------

// Hero 0 at the middle of a stretch of bare ground with the void from `edge` metres east of it (whole cells) for frames, with
// what the scene does: frames over the void (or down), their farthest x from where they started.
struct Pushed { int over; float far_x; };
static Pushed watch_void(int n, int k, bool keep) {
  Pushed o = { 0, -1e30f };
  const Vec3 c = g.pl[0].pos;
  for (int f = 0; f < n; ++f) {
    if (keep && k >= 0) {
      g.mo[k].cd = 10000;                                // (no move, no touch: only its body)
      g.mo[k].el_cd = 10000;
    }
    step_hits();
    o.over += level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
    o.far_x = fmaxf(o.far_x, g.pl[0].pos.x - c.x);
  }
  return o;
}

TEST_CASE("11) le spinte mai nel vuoto: il fulmine, la puntura, il fulmine che salta, il tocco della balena, il corpo di un mini-boss che spinge un eroe "
          "fermo si fermano sull'orlo") {
  // Each blow from the west at a hero standing still with the void 0.5 m east of them (it pushes them east).
  for (int what = 0; what < 4; ++what) {
    start_giove(what == 2 ? 1 : (what == 3 ? 2 : 1), what == 2 ? 2 : 1, what == 2 ? "01" : "0");
    const Vec3 c = bare(11, 7);
    cells(c.x + 0.6f, c.z - 6.0f, c.x + 5.0f, c.z + 6.0f, C_PIT);
    put(0, c);
    int k = -1;
    if (what == 0) k = spawn_at(MO_ANGUILLA, c - v3(4.0f, 0.0f, 0.0f));
    if (what == 1) k = spawn_at(MO_MEDUSA, c - v3(1.5f, 0.0f, 0.0f));
    if (what == 2) {
      put(1, c - v3(5.0f, 0.0f, 2.0f));
      k = elite_at(MO_ANGUILLA, c - v3(6.0f, 0.0f, 0.0f));
    }
    if (what == 3) k = spawn_at(MO_BALENA, c - v3(1.1f, 0.0f, 0.0f));
    int over = 0, hits = 0;
    float far = -1e30f;
    for (int f = 0; f < 900 && k >= 0; ++f) {
      if (hits == 0) put(0, c);
      if (what == 2) put(1, c - v3(5.0f, 0.0f, 2.0f));
      if (what == 3 && hits == 0) {
        g.mo[k].pos = c - v3(1.0f, 0.0f, 0.0f);
        g.mo[k].state = WHALE_FLOAT;                      // (its touch, not its blow)
        g.mo[k].el_yaw = 0.0f;
      }
      if (what == 2) g.mo[k].el_cd = 100000;
      const Hits hh = step_hits();
      if (hh.dmg[0] > 0.0f) hits++;
      if (hits > 0) {
        over += level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z) || !g.pl[0].alive;
        far = fmaxf(far, g.pl[0].pos.x - c.x);
      }
      if (hits > 0 && f > 600) break;
    }
    static const char* const WHAT[4] = { "il fulmine dell'anguilla", "la puntura della medusa", "il fulmine che salta del re", "il tocco della balena" };
    snprintf(buf, sizeof(buf), "%s spinge verso il vuoto a 0,6 m: colpito %d volte, fino a %.2f m, sopra il vuoto %d fotogrammi", WHAT[what], hits, (double)far, over);
    EXPECT(k >= 0 && hits > 0 && over == 0, buf);
  }
  // A mini-boss on foot walking at a hero standing still with the void 1.5 m behind them (only its body), and the storm whale
  // floating into them: they are shoved to the edge, never over.
  static const int WHO[3] = { MO_ARIETE, MO_ANGUILLA, MO_BALENA };
  for (int e = 0; e < 3; ++e) {
    start_giove(e, 1, "0");
    const Vec3 c = bare(11, 7);
    cells(c.x + 1.6f, c.z - 6.0f, c.x + 6.0f, c.z + 6.0f, C_PIT);
    put(0, c);
    const int k = elite_at(WHO[e], c - v3(3.5f, 0.0f, 0.0f));
    const Pushed p = watch_void(400, k, true);
    snprintf(buf, sizeof(buf), "%s spinge un eroe fermo con il vuoto a 1,5 m: fino a %.2f m, sopra il vuoto %d fotogrammi", k >= 0 ? MONS[WHO[e]].elite_name : "?",
             (double)p.far_x, p.over);
    EXPECT(k >= 0 && p.over == 0, buf);
  }
}

// --- 12) mini-bosses reach every cell ----------------------------------------------------------------------------------

TEST_CASE("12) mini-boss: dovunque stia fermo un eroe nell'ultima zona delle mappe di Giove, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    bool in = start_giove(map, 1, "1", 2);                // (Mochi: the toughest)
    quiet();
    const int type = g.L.miniboss;
    int cells_n = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    // (CELLA=x,z: only that cell, 1-based as printed; TRACCIA_CELLE: the cells missed)
    int only_x = -1, only_z = -1;
    if (getenv("CELLA")) sscanf(getenv("CELLA"), "%d,%d", &only_x, &only_z);
    for (int cz = 0; cz < g.L.H && in && type >= 0; ++cz)
      for (int cx = 0; cx < g.L.W; ++cx) {
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        if (only_x > 0 && (cx + 1 != only_x || cz + 1 != only_z)) continue;
        if (level_draft_at(&g.L, cell_center(&g.L, cx, cz).x, cell_center(&g.L, cx, cz).z) >= 0) continue;   // (an updraft takes them away)
        const Vec3 p = cell_center(&g.L, cx, cz);
        quiet();
        calm();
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
          hit = step_hits().dmg[0] > 0.0f;
          const Monster& e = g.mo[k];
          if (only_x > 0 && f % 30 == 0)
            printf("    f%4d %.1f %.1f (eroe %.1f %.1f, a %.1f m) st %d act %d cd %d elcd %d sotto %d\n", f, (double)e.pos.x, (double)e.pos.z, (double)p.x,
                   (double)p.z, (double)dist2d(e.pos, p), e.state, e.el_act, e.cd, e.el_cd, e.under);
        }
        cells_n++;
        frames += f;
        if (!hit) {
          if (!missed) {
            bx = cx;
            bz = cz;
          }
          if (getenv("TRACCIA_CELLE")) printf("    mancata: colonna %d, riga %d\n", cx + 1, cz + 1);
          missed++;
        }
        if (f > slowest) slowest = f;
      }
    if (only_x > 0) continue;
    snprintf(buf, sizeof(buf), "%s, %s: un eroe fermo in ognuna delle %d caselle dell'ultima zona: colpito ovunque tranne %d (la prima: colonna %d, riga %d), "
             "in media dopo %.1f s, al piu' %.1f s", g.L.name, type >= 0 ? MONS[type].elite_name : "?", cells_n, missed, bx + 1, bz + 1,
             cells_n ? (double)frames / (double)cells_n / 60.0 : 0.0, (double)slowest / 60.0);
    EXPECT(in && cells_n > 100 && missed == 0, buf);
  }
}

// --- 13) triangles -----------------------------------------------------------------------------------------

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

TEST_CASE("13) quanti triangoli: ogni mostro di Giove tra 400 e 1000 in ogni posa fuori dalle nubi (anche la medusa), i mini-boss con corona e finiture al "
          "piu' 350 in piu'") {
  for (int t = 0; t < 4; ++t) {
    const int type = TYPES[t];
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(type)) continue;
      start_giove(type == MO_ANGUILLA ? 1 : (type == MO_BALENA ? 2 : 0), 1, "0");
      const Vec3 c = bare(10, 7);
      if (type == MO_ANGUILLA) cells(c.x - 9.0f, c.z + 4.0f, c.x + 9.0f, c.z + 6.0f, C_PIT);
      if (type == MO_ARIETE) cells(c.x + 9.0f, c.z - 6.0f, c.x + 9.0f, c.z + 6.0f, C_WALL);   // (its charges end dazed against it)
      put(0, c + v3(3.0f, 0.0f, 0.0f));
      const int k = elite ? elite_at(type, c) : spawn_at(type, c);
      for (int f = 0; f < 1500 && k >= 0; ++f) {
        put(0, c + v3(f < 750 ? 3.0f : 7.0f, 0.0f, 0.0f));   // (near and far: every move)
        if (elite && f == 1000) g.mo[k].hp = g.mo[k].hp_max * 0.6f;
        if (f == 300) gust_now(0.4f, 300);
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
    snprintf(buf, sizeof(buf), "%s: da %d a %d triangoli", MONS[type].name, least[0], most[0]);
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "; il suo mini-boss da %d a %d", least[1], most[1]);
    EXPECT(least[0] >= 400 && most[0] <= 1000 && (!elite || most[1] <= most[0] + 350), buf);   // (the crown alone is about 180)
  }
}

// --- 14) pictures ------------------------------------------------------------------------------------------

// A free spot of the current zone (no obstacle nor void within r) as near as possible to the middle of the zone, for the pictures
// on the maps as they are.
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

// A spot of the current zone at the edge of the void, as near as possible to the middle of the zone: *land on the ground (the
// void `side` of it: one of the four, as the map has it) and *cloud the cell of the void beside it.
static bool edge_spot(Vec3* land, Vec3* cloud) {
  const ZoneDef& zd = g.L.zones[g.zone];
  const Vec3 mid = v3(0.5f * (zd.wx0 + zd.wx1), 0.0f, 0.5f * (zd.wz0 + zd.wz1));
  static const int D4[4][2] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
  float best = 1e30f;
  for (int cz = zd.z0 + 2; cz <= zd.z1 - 2; ++cz)
    for (int cx = zd.x0 + 2; cx <= zd.x1 - 2; ++cx) {
      if (g.L.cell[cz][cx] != C_FLOOR) continue;
      for (int s = 0; s < 4; ++s) {
        const int vx = cx + D4[s][0], vz = cz + D4[s][1];
        if (g.L.cell[vz][vx] != C_PIT || g.L.cell[vz + D4[s][1]][vx + D4[s][0]] != C_PIT) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
        if (dist2d(p, mid) < best) {
          best = dist2d(p, mid);
          *land = p;
          *cloud = cell_center(&g.L, vx, vz);
        }
      }
    }
  return best < 1e29f;
}

// A close picture of what is at `at` (with --immagini): the camera `dist` metres away, `pitch` radians above the horizon, from
// the south turned by `turn` radians; without the HUD (the play camera chooses what is drawn: keep the heroes near).
static void closeup(const char* name, Vec3 at, float dist, float pitch = 0.85f, float turn = 0.0f) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
  view_set_gfx(v, 0, 0, false);
  view_camera(v, g, CAM_CUT_PLAY);
  view_build_frame(v, g, &fd, 640, 480, &hud);
  const Vec3 target = at + v3(0.0f, 0.45f, 0.0f);
  const Vec3 eye = target + v3(d_sin(turn) * d_cos(pitch) * dist, d_sin(pitch) * dist, d_cos(turn) * d_cos(pitch) * dist);
  camera_setup(&fd.cam, eye, target, 0.6f, 4.0f / 3.0f, 0.3f, 80.0f);
  fd.hud = 0;
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

// A monster of that kind (its mini-boss with elite) standing at p looking towards yaw, still (nothing it does changes its pose:
// the picture is taken without a step), for the sheets of the poses.
static Monster* pose_at(int type, bool elite, Vec3 p, float yaw) {
  const int k = elite ? elite_at(type, p) : spawn_at(type, p);
  if (k < 0) return 0;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.yaw = yaw;
  m.cd = m.el_cd = 100000;
  m.vx = m.vz = 0.0f;
  m.target = -1;
  if (type == MO_MEDUSA) m.fly = JELLY_HOVER;
  if (type == MO_BALENA) m.fly = WHALE_HOVER + (elite ? ELITE_FLY : 0.0f);
  return &m;
}
static void phase_at(Monster* m, int state, int windup, int t) {
  if (!m) return;
  m->state = state;
  m->windup = windup;
  m->state_t = t;
}

// The sheets of the poses (with --immagini): every monster of Jupiter and its mini-boss, near, in what it does; then the lanes,
// the bolt and the blow over the islands and the clouds, without and with a gust, from the camera of the game (they must read on
// the small screen).
static void pose_sheets(void) {
  start_giove(0, 2, "05");
  Vec3 c;
  if (!open_spot(3.0f, &c) && !open_spot(2.0f, &c)) return;
  const float face = 0.0f;                               // (towards the camera)
  Monster* m;
  // Rams: trotting, pawing (the lane of its charge filling), charging, dazed.
  quiet();
  put(0, c + v3(-1.0f, 0.0f, 3.5f));
  put(1, c + v3(1.0f, 0.0f, 3.5f));
  g.tick = 1000;
  if ((m = pose_at(MO_ARIETE, false, c + v3(-3.0f, 0.0f, -1.0f), face + 0.6f))) {
    m->phase = 0.5f;
    m->vx = 2.0f;
  }
  if ((m = pose_at(MO_ARIETE, false, c + v3(-1.0f, 0.0f, -1.0f), face))) phase_at(m, RAM_PAW, RAM_PAW_T, 14);
  if ((m = pose_at(MO_ARIETE, false, c + v3(1.0f, 0.0f, -1.0f), face - 0.5f))) phase_at(m, RAM_CHARGE, 40, 20);
  if ((m = pose_at(MO_ARIETE, false, c + v3(3.0f, 0.0f, -1.0f), face + 0.3f))) phase_at(m, RAM_DAZED, RAM_DAZED_T, 30);
  closeup("posa_arieti", c + v3(0.0f, 0.0f, -1.0f), 7.0f);
  closeup("posa_arieti_alta", c + v3(0.0f, 0.0f, -1.0f), 7.0f, 1.25f);
  closeup("posa_arieti_lato", c + v3(0.0f, 0.0f, -1.0f), 6.0f, 0.4f, 1.2f);
  // The thunder ram: walking, the stomp (rearing up), pawing.
  quiet();
  if ((m = pose_at(MO_ARIETE, true, c + v3(-3.6f, 0.0f, -1.0f), face + 0.5f))) {
    m->phase = 0.5f;
    m->vx = 2.0f;
  }
  if ((m = pose_at(MO_ARIETE, true, c + v3(0.0f, 0.0f, -1.0f), face))) {
    m->el_act = EM_STOMP;
    phase_at(m, RAM_STOMP, STOMP_T, 16);
  }
  if ((m = pose_at(MO_ARIETE, true, c + v3(3.6f, 0.0f, -1.0f), face - 0.4f))) {
    m->el_act = EM_TWO_CHARGES;
    phase_at(m, RAM_PAW, THUNDER_WIND, 10);
  }
  closeup("posa_ariete_tuono", c + v3(0.0f, 0.0f, -1.0f), 10.0f);
  // Eels: crawling, rising out of the clouds, aiming (its rings lighting up), just after its bolt.
  quiet();
  if ((m = pose_at(MO_ANGUILLA, false, c + v3(-3.0f, 0.0f, -1.0f), face + 0.9f))) {
    m->state = EEL_CRAWL;
    m->phase = 0.7f;
    m->vx = 1.5f;
  }
  if ((m = pose_at(MO_ANGUILLA, false, c + v3(-1.0f, 0.0f, -1.0f), face))) phase_at(m, EEL_RISE, EEL_RISE_T, 6);
  if ((m = pose_at(MO_ANGUILLA, false, c + v3(1.0f, 0.0f, -1.0f), face))) phase_at(m, EEL_AIM, EEL_AIM_T, 14);
  if ((m = pose_at(MO_ANGUILLA, false, c + v3(3.0f, 0.0f, -1.0f), face - 0.4f))) {
    phase_at(m, EEL_BOLT, EEL_OUT_T - 60, EEL_OUT_T - 64);
    m->strafe_t = 2;
  }
  closeup("posa_anguille", c + v3(0.0f, 0.0f, -1.0f), 6.5f);
  closeup("posa_anguille_lato", c + v3(0.0f, 0.0f, -1.0f), 6.0f, 0.35f, 1.0f);
  quiet();
  if ((m = pose_at(MO_ANGUILLA, true, c + v3(-3.0f, 0.0f, -1.0f), face + 0.6f))) {
    m->state = EEL_CRAWL;
    m->phase = 0.4f;
    m->vx = 1.5f;
  }
  if ((m = pose_at(MO_ANGUILLA, true, c + v3(2.0f, 0.0f, -1.0f), face))) {
    m->el_act = EM_CHAIN;
    phase_at(m, EEL_AIM, CHAIN_T, 12);
  }
  closeup("posa_re_anguille", c + v3(0.0f, 0.0f, -1.0f), 8.5f);
  // Jellyfish: floating (four in different beats), one stinging, two carried by the wind.
  quiet();
  for (int j = 0; j < 6; ++j)
    if ((m = pose_at(MO_MEDUSA, false, c + v3(-2.5f + 1.0f * (float)j, 0.0f, -1.0f + 0.4f * (float)(j & 1)), face + 0.4f * (float)j))) {
      m->fly = JELLY_HOVER + 0.08f * (float)(j % 3);
      if (j == 3) phase_at(m, JELLY_STING, 24, 22);
      if (j >= 4) m->vx = 3.0f;
    }
  closeup("posa_meduse", c + v3(0.0f, 0.6f, -1.0f), 5.0f);
  // Whales: floating, swelling before its blow, blowing; the storm whale floating, sinking.
  quiet();
  if ((m = pose_at(MO_BALENA, false, c + v3(-3.4f, 0.0f, -1.5f), face + 0.6f))) m->state = WHALE_FLOAT;
  if ((m = pose_at(MO_BALENA, false, c + v3(0.0f, 0.0f, -1.5f), face))) phase_at(m, WHALE_BLOW, WHALE_BLOW_T, 8);
  if ((m = pose_at(MO_BALENA, false, c + v3(3.4f, 0.0f, -1.5f), face - 0.6f))) phase_at(m, WHALE_REST, 40, 34);
  closeup("posa_balene", c + v3(0.0f, 0.8f, -1.5f), 9.0f);
  closeup("posa_balene_lato", c + v3(0.0f, 0.8f, -1.5f), 8.0f, 0.3f, 1.1f);
  quiet();
  if ((m = pose_at(MO_BALENA, true, c + v3(-3.2f, 0.0f, -2.0f), face + 0.5f))) m->state = WHALE_FLOAT;
  if ((m = pose_at(MO_BALENA, true, c + v3(3.2f, 0.0f, -2.0f), face - 0.3f))) {
    m->el_act = EM_SURFACE;
    phase_at(m, WHALE_SINK, WHALE_SINK_T, 14);
    m->fly = 0.6f;
  }
  for (int t = 0; t < 3; ++t) {
    g.tick = 1000 + (unsigned)t * 7u;
    char name[64];
    snprintf(name, sizeof(name), "posa_balena_temporale_%d", t);
    closeup(name, c + v3(0.0f, 1.0f, -2.0f), 12.0f);
  }
  // Under the clouds: the wake of an eel and of the storm whale, at the edge of an island; an eel springing out, one diving.
  Vec3 land, cloud;
  if (edge_spot(&land, &cloud)) {
    quiet();
    const float out = yaw_of(cloud.x - land.x, cloud.z - land.z);
    if ((m = pose_at(MO_ANGUILLA, false, cloud, out + D_HALF_PI))) {
      m->under = 1;
      m->state = EEL_SWIM;
      m->vx = 2.0f * d_cos(out);
    }
    if ((m = pose_at(MO_ANGUILLA, false, land + dir_yaw(out + D_HALF_PI) * 2.0f, out + D_PI))) phase_at(m, EEL_RISE, EEL_RISE_T, 8);
    if ((m = pose_at(MO_ANGUILLA, false, cloud + dir_yaw(out - D_HALF_PI) * 2.2f, out))) {
      m->under = 1;
      phase_at(m, EEL_SWIM, EEL_DIVE_T, 6);
    }
    put(0, land - dir_yaw(out) * 2.0f);
    put(1, land - dir_yaw(out) * 2.0f + dir_yaw(out + D_HALF_PI) * 1.2f);
    shot("anguille_nubi_gioco");
    closeup("anguille_nubi", land, 6.0f);
  }
  // The moves from the camera of the game, on the islands and over the clouds, without and with a gust: a ram's lane, an eel's
  // lane and its bolt, a whale's fan.
  for (int gust = 0; gust < 2; ++gust) {
    start_giove(0, 2, "05");
    if (!open_spot(3.0f, &c) && !open_spot(2.0f, &c)) break;
    quiet();
    if (gust) gust_now(0.9f, 100000);
    const Vec3 h0 = c + v3(-1.5f, 0.0f, 2.0f), h1 = c + v3(1.5f, 0.0f, 2.0f);
    put(0, h0);
    put(1, h1);
    spawn_at(MO_ARIETE, c + v3(-6.0f, 0.0f, 2.0f));
    spawn_at(MO_ANGUILLA, c + v3(5.5f, 0.0f, 1.0f));
    spawn_at(MO_BALENA, c + v3(0.0f, 0.0f, -3.0f));
    bool bolt = false;
    for (int f = 0; f < 160 && !bolt; ++f) {
      put(0, h0);
      put(1, h1);
      step_hits();
      if (f == 24) shot(gust ? "leggibili_gioco_raffica" : "leggibili_gioco");
      for (int s = 0; s < MAX_SHOTS; ++s) bolt |= f > 24 && g.sh[s].alive && g.sh[s].kind == SK_BOLT;
    }
    shot(gust ? "leggibili_fulmine_raffica" : "leggibili_fulmine");
  }
  calm();
}

TEST_CASE("14) (con --immagini) tutti i mostri di Giove insieme sulle tre mappe, anche nella raffica; le pose da vicino; i mini-boss all'opera") {
  if (!g_shots) return;
  pose_sheets();
  for (int map = 0; map < 3; ++map) {
    // The four, then the three mini-bosses, standing in a row in front of the heroes.
    start_giove(map, 2, "05");
    Vec3 c;
    if (!open_spot(3.0f, &c) && !open_spot(2.0f, &c)) continue;
    char name[64];
    for (int pass = 0; pass < 2; ++pass) {
      quiet();
      put(0, c + v3(-1.2f, 0.0f, 2.8f));
      put(1, c + v3(1.2f, 0.0f, 2.8f));
      for (int j = 0; j < 4; ++j) {
        if (pass == 1 && !monster_elite_ok(TYPES[j])) continue;
        const Vec3 at = c + (pass == 0 ? v3(-3.0f + 2.0f * (float)j, 0.0f, -0.5f) : v3(-3.6f + 3.6f * (float)(j > 2 ? j - 1 : j), 0.0f, -1.5f));
        const int k = pass == 0 ? spawn_at(TYPES[j], at) : elite_at(TYPES[j], at);
        if (k < 0) continue;
        Monster& m = g.mo[k];
        m.cd = m.el_cd = 100000;
        m.yaw = yaw_of(c.x - at.x, c.z + 2.8f - at.z);
      }
      for (int f = 0; f < 20; ++f) {
        put(0, c + v3(-1.2f, 0.0f, 2.8f));
        put(1, c + v3(1.2f, 0.0f, 2.8f));
        for (int k = 0; k < MAX_MONSTERS; ++k)
          if (g.mo[k].alive) {
            g.mo[k].vx = g.mo[k].vz = 0.0f;
            g.mo[k].cd = 100000;
          }
        step_hits();
      }
      snprintf(name, sizeof(name), "%s_giove%d", pass == 0 ? "famiglia" : "mini_boss", map + 1);
      shot(name);
    }
    // The mini-boss of the map in action, with a gust: half a minute, a picture every five seconds.
    bool in = true;
    for (int z = 0; z < 2 && in; ++z) in = enter_next();
    quiet();
    gust_call(g, 600);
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
        snprintf(name, sizeof(name), "minibossgiove%d_%02d", map + 1, f / 300);
        shot(name);
      }
    }
  }
}

// --- 15) and 16) the automatic players ------------------------------------------------------------------------

// A whole map played by n automatic players from its start (a new game: heroes of level 1; the cards on, as in the game), until
// it is completed or `limit` frames: how long, falls, zones replayed, maps restarted from the start, how long its mini-boss
// lasted from its arrival to its defeat (the last time it came; -1: it never came); the whales wedged and the eels still far
// from the heroes (within a metre for five seconds, no hero within 8.5 m: how many times); the times the automatic players
// stayed more than 40 s between two zones (helped: put at the start of the next one; a defect of their way, not of the
// monsters: reported).
struct MapRun { bool won; int frames, deaths, wipes, restarts, mb_frames, wedged, helped, wx, wz; };
static MapRun map_run(int idx, int n, const char* chars, int limit, uint32_t seed = 0) {
  MapRun r = { false, 0, 0, 0, 0, -1, 0, 0, -1, -1 };
  int mb_from = -1, clear_t = 0;
  Vec3 anchor[MAX_MONSTERS];
  int still[MAX_MONSTERS];
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    anchor[k] = v3(0.0f, 0.0f, 0.0f);
    still[k] = 0;
  }
  save_slot_new(0);
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, idx, n, chars);
  g.rng ^= seed * 0x9E3779B9u;                            // (another game on the same map: SEMI)
  if (g.rng == 0u) g.rng = 1u;
  bot_reset(g);
  const bool trace = getenv("TRACCIA_DANNI") != 0, zones = getenv("TRACCIA_ZONE") != 0;
  int zone = -1, phase = -1, boss = -1;
  for (int f = 0; f < limit; ++f) {
    if (zones && (g.zone != zone || g.phase != phase || (miniboss_find(g) >= 0) != (boss >= 0))) {
      printf("    f%6d zona %d fase %d mini-boss %s, vita %.0f\n", f, g.zone + 1, g.phase, miniboss_find(g) >= 0 ? "si" : "no", (double)g.pl[0].hp);
      zone = g.zone;
      phase = g.phase;
      boss = miniboss_find(g);
    }
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    float hp0[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp0[i] = g.pl[i].hp;
    game_update(g, pads);
    for (int i = 0; trace && i < n; ++i) {
      const Player& p = g.pl[i];
      if (!(p.hp < hp0[i] - 0.01f)) continue;
      printf("    f%6d z%d G%d (%.1f %.1f) %3.0f->%3.0f%s |", f, g.zone + 1, i + 1, (double)p.pos.x, (double)p.pos.z, (double)hp0[i], (double)p.hp,
             p.alive ? "" : " GIU'");
      for (int k = 0; k < MAX_MONSTERS; ++k) {
        const Monster& m = g.mo[k];
        if (m.alive && dist2d(m.pos, p.pos) <= 9.0f)
          printf(" %s%s s%d a%d %.1f", MONS[m.type].word, m.elite ? "*" : "", m.state, m.el_act, (double)dist2d(m.pos, p.pos));
      }
      printf("%s\n", gust_on(g) ? " | raffica" : "");
    }
    // Between two zones for more than 40 s: put at the start of the next one.
    clear_t = g.phase == PH_CLEAR ? clear_t + 1 : 0;
    if (clear_t > 2400 && g.zone + 1 < g.L.nzones) {
      for (int i = 0; i < MAX_PLAYERS; ++i)
        if (g.pl[i].active && g.pl[i].alive) g.pl[i].pos = g.L.zones[g.zone + 1].start[i];
      r.helped++;
      clear_t = 0;
      if (zones) printf("    f%6d aiutati: fermi tra la zona %d e la %d\n", f, g.zone + 1, g.zone + 2);
    }
    const bool mb = miniboss_find(g) >= 0;
    if (mb && mb_from < 0) mb_from = f;
    if (!mb && mb_from >= 0) {
      r.mb_frames = f - mb_from;
      mb_from = -1;
    }
    for (int k = 0; k < MAX_MONSTERS; ++k) {             // a whale or an eel still far from the heroes for five seconds
      const Monster& m = g.mo[k];
      bool near = false;
      for (int i = 0; i < n; ++i) near |= g.pl[i].alive && dist2d(g.pl[i].pos, m.pos) < 8.5f;
      if (!m.alive || (m.type != MO_BALENA && m.type != MO_ANGUILLA) || m.rise > 0 || near || dist2d(m.pos, anchor[k]) > 1.0f || g.phase != PH_FIGHT) {
        anchor[k] = m.pos;
        still[k] = 0;
        continue;
      }
      if (++still[k] != 300) continue;
      r.wedged++;
      level_cell(&g.L, m.pos.x, m.pos.z, &r.wx, &r.wz);
      if (zones) printf("    f%6d z%d %s ferma alla casella %d,%d (sotto %d, stato %d)\n", f, g.zone + 1, MONS[m.type].word, r.wx, r.wz, m.under, m.state);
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

TEST_CASE("15) i giocatori automatici battono i mini-boss di Giove, in due, anche con una raffica") {
  for (int map = 0; map < 3; ++map) {
    save_slot_new(0);
    const bool in = start_giove(map, 2, "02", 2);
    g.spawn_wait = 0;                                     // (the waves are over: the mini-boss comes)
    g.wave = g.L.zones[g.zone].nwaves - 1;
    gust_call(g, 300);
    bot_reset(g);
    const int deaths0 = g.deaths;
    int done = -1, seen = -1;
    for (int f = 0; f < 7200 && done < 0; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 2);
      game_update(g, pads);
      if (seen < 0 && miniboss_find(g) >= 0) seen = f;
      if (g.phase == PH_MAP_DONE) done = f;
      if (g.screen != SC_PLAY) break;
    }
    snprintf(buf, sizeof(buf), "%s, %s con 2 giocatori automatici: arriva al fotogramma %d, battuto e mappa completata dopo %d (%.1f minuti), cadute %d, zone "
             "rifatte %d", g.L.name, g.L.miniboss >= 0 ? MONS[g.L.miniboss].elite_name : "?", seen, done, (double)done / 3600.0, g.deaths - deaths0, g.wipes);
    EXPECT(in && seen >= 0 && done > seen && g.deaths - deaths0 <= 2 && g.wipes == 0, buf);
  }
}

TEST_CASE("16) i giocatori automatici finiscono le tre mappe di Giove in 1, 2 e 4, anche con Nembo, senza cadere mai tutti insieme (le durate accanto a "
          "quelle di Mercurio, mini-boss compresi); balene mai incastrate, anguille mai ferme lontane dagli eroi") {
  static const char* const CH[2][3] = { { "0", "01", "0123" }, { "5", "50", "5012" } };
  static const int N[3] = { 1, 2, 4 };
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps: also when this case runs alone)
  int mer[2] = { 1 << 30, 0 }, mer_mb[2] = { 1 << 30, 0 };
  for (int i = 0; i < maps_count(); ++i) {                // Mercury, measured in the same way: for the comparison
    if (maps_world(i) != WORLD_MERCURIO || maps_is_boss(i)) continue;
    for (int p = 0; p < 3; ++p) {
      const MapRun r = map_run(i, N[p], CH[0][p], 40000);
      mer[0] = r.frames < mer[0] ? r.frames : mer[0];
      mer[1] = r.frames > mer[1] ? r.frames : mer[1];
      mer_mb[0] = r.mb_frames < mer_mb[0] ? r.mb_frames : mer_mb[0];
      mer_mb[1] = r.mb_frames > mer_mb[1] ? r.mb_frames : mer_mb[1];
    }
  }
  for (int nembo = 0; nembo < 2; ++nembo)
    for (int k = 0; k < 3; ++k)
      for (int p = 0; p < 3; ++p) {
        const MapRun r = map_run(giove_map(k), N[p], CH[nembo][p], 40000);
        snprintf(buf, sizeof(buf), "%s con %d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti; Mercurio da %.1f a %.1f), cadute %d, zone rifatte %d, "
                 "mappe da capo %d; il mini-boss %.0f s (Mercurio da %.0f a %.0f); balene o anguille ferme lontano %d; aiutati tra due zone %d", g.L.name, N[p],
                 CH[nembo][p], r.won ? "finita" : "NON finita", r.frames, (double)r.frames / 3600.0, (double)mer[0] / 3600.0, (double)mer[1] / 3600.0, r.deaths,
                 r.wipes, r.restarts, (double)r.mb_frames / 60.0, (double)mer_mb[0] / 60.0, (double)mer_mb[1] / 60.0, r.wedged, r.helped);
        EXPECT(r.won && r.wipes == 0 && r.restarts == 0 && r.frames < 24000 && r.mb_frames > 0 && r.wedged == 0, buf);
      }
  game_set_cards_enabled(g, false);
}

// --- 17) to 21) the moves together with what Jupiter does ----------------------------------------------------------------

// The game as it is now, and back to it (the test tries several ways out from the same moment).
static Game* g_kept;
static void keep(void) {
  if (!g_kept) g_kept = (Game*)malloc(sizeof(Game));
  if (g_kept) memcpy(g_kept, &g, sizeof(Game));
}
static void back(void) { if (g_kept) memcpy(&g, g_kept, sizeof(Game)); }

// The marked moves, one by one: whose they are, the states of Monster (and the move of a mini-boss) from the mark to the end of the
// blow, how far from its hero it starts, whether a jump avoids it (part: which of the two charges of the thunder ram).
struct Move {
  const char* name;
  int map, type;
  bool elite;
  int act, first, last;
  float dist;
  bool jump;
  int part;
};
static const Move MOVES[9] = {
  { "la carica dell'ariete", 0, MO_ARIETE, false, 0, RAM_PAW, RAM_CHARGE, 6.0f, true, 0 },
  { "il fulmine dell'anguilla", 1, MO_ANGUILLA, false, 0, EEL_AIM, EEL_AIM, 5.0f, true, 0 },
  { "il soffio della balena", 2, MO_BALENA, false, 0, WHALE_BLOW, WHALE_BLOW, 5.0f, false, 0 },
  { "la carica dell'ariete del tuono", 0, MO_ARIETE, true, EM_TWO_CHARGES, RAM_PAW, RAM_CHARGE, 7.0f, true, 1 },
  { "la sua seconda carica", 0, MO_ARIETE, true, EM_TWO_CHARGES, RAM_PAW, RAM_CHARGE, 7.0f, true, 2 },
  { "la pestata dell'ariete del tuono", 0, MO_ARIETE, true, EM_STOMP, RAM_REST, RAM_STOMP, 1.6f, true, 0 },
  { "il fulmine che salta del re", 1, MO_ANGUILLA, true, EM_CHAIN, EEL_AIM, EEL_AIM, 5.0f, true, 0 },
  { "il soffio largo della balena del temporale", 2, MO_BALENA, true, EM_WIDE_BLOW, WHALE_BLOW, WHALE_BLOW, 4.0f, false, 0 },
  { "il tuffo della balena del temporale", 2, MO_BALENA, true, EM_SURFACE, WHALE_DIVE, WHALE_DIVE, 5.0f, true, 0 },
};
static bool in_move(const Monster& m, const Move& v_) {
  return m.alive && m.state >= v_.first && m.state <= v_.last && m.el_act == (v_.elite ? v_.act : (int)EM_NONE) && (v_.part == 0 || m.el_swarm == v_.part);
}
// 1.6 m from the monster, towards c (the middle of the stretch: always on the ground).
static Vec3 beside(const Monster& m, Vec3 c) {
  const float dx = c.x - m.pos.x, dz = c.z - m.pos.z, l = sqrtf(dx * dx + dz * dz);
  return l > 0.3f ? v3(m.pos.x + dx / l * 1.6f, 0.0f, m.pos.z + dz / l * 1.6f) : m.pos + v3(1.6f, 0.0f, 0.0f);
}

// The monster of that move in front of hero 0, who stands still at h until its blow is marked over them (the first frame of the
// move). Its index (-1: it never came in `limit` frames).
static int until_marked(const Move& mv, Vec3 h, Vec3 from, int limit) {
  const int k = mv.elite ? elite_at(mv.type, from) : spawn_at(mv.type, from);
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  if (mv.act == EM_SURFACE) m.el_swarm = 1;               // (its dive first)
  if (mv.type == MO_BALENA) m.fly = WHALE_HOVER;
  for (int f = 0; f < limit; ++f) {
    put(0, h);
    if (mv.act == EM_STOMP) {                             // (its stomp, after its charges: the hero in its circle)
      put(0, beside(m, h));
      m.cd = 1000;
    }
    step_hits();
    if (in_move(m, mv) && blows_on(0) > 0) return k;
  }
  return -1;
}

// From the moment of the mark: 18 frames still, then the stick at yaw (none: < -10), and a jump at frame jump_at (0: none). Is hero
// 0 untouched, and still on the ground of the island, when the move is over?
static bool gets_away(int k, const Move& mv, float yaw, int jump_at) {
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  bool ok = true;
  for (int f = 0; f < 240 && ok; ++f) {
    if (f == 18 && yaw > -10.0f) {
      const Vec3 d = dir_yaw(yaw);
      g_pads[0].lx = d.x;
      g_pads[0].ly = d.z;
    }
    if (jump_at > 0 && f == jump_at) jump(0);
    const Hits hh = step_jump();
    ok = hh.dmg[0] <= 0.0f && !level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    if (!in_move(g.mo[k], mv)) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  memset(g_jump, 0, sizeof(g_jump));
  return ok;
}

// In how many of the 16 ways of the stick, and of the jumps (standing still, or against the wind), hero 0 gets away from the
// move just marked.
static void ways_out(int k, const Move& mv, int* walk, int* jumps) {
  *walk = *jumps = 0;
  keep();
  for (int a = 0; a < 16; ++a) {
    *walk += gets_away(k, mv, (float)a * (D_PI / 8.0f), 0);
    back();
  }
  for (int f = 24; f <= 90 && mv.jump; f += 3) {
    *jumps += gets_away(k, mv, -99.0f, f);
    back();
    if (!gust_on(g)) continue;
    *jumps += gets_away(k, mv, g.gust_yaw + D_PI, f);
    back();
  }
}

TEST_CASE("17) nessun danno inevitabile, anche nella raffica: da ogni mossa segnata si esce camminando, 0,3 s dopo il segno, senza vento e con il vento "
          "da ognuna delle 8 direzioni; su un ponte di tre caselle sul vuoto si esce o si salta, e il soffio delle balene non parte se il suo eroe non "
          "puo' uscirne") {
  for (const Move& mv : MOVES) {
    int least = 99, seen = 0, stuck_at = -1;
    for (int w = -1; w < 8; ++w) {
      start_giove(mv.map, 1, "0");
      const Vec3 c = bare(13, 8);
      const Vec3 h = c;
      if (w >= 0) gust_now((float)w * (D_PI / 4.0f), 100000);
      const int k = until_marked(mv, h, h - v3(mv.dist, 0.0f, 0.0f), 900);
      if (k < 0) continue;
      seen++;
      int walk, jumps;
      ways_out(k, mv, &walk, &jumps);
      if (walk < least) {
        least = walk;
        stuck_at = w;
      }
      if (getenv("TRACCIA_USCITE")) printf("    %s, vento %d: %d direzioni, %d salti\n", mv.name, w, walk, jumps);
    }
    snprintf(buf, sizeof(buf), "%s: segnata %d volte su 9 (senza vento e con 8 venti), se ne esce camminando in almeno %d direzioni su 16 (la peggiore: "
             "vento %d)", mv.name, seen, least, stuck_at);
    EXPECT((mv.part == 2 ? seen >= 4 : seen == 9) && least >= 1, buf);   // (the second charge: not when its hero could not get out of it)
  }
  // On a bridge three cells wide over the void (one for the whales), 14 m long, the monster along it: out of it walking or with a
  // jump, or no blow at all (the whales, the second charge).
  for (const Move& mv : MOVES) {
    int worst = 99, seen = 0;
    for (int d = 0; d < 4; ++d)                            // the hero at 4 distances
      for (int w = -1; w < 2; ++w) {                       // no wind; along the bridge
        start_giove(mv.map, 1, "0");
        const Vec3 c = bare(13, 8);
        const float side = mv.jump ? 2.0f : 1.0f;          // (one cell wide for the breath of the whales: no room to step aside)
        cells(c.x - 7.0f, c.z - 7.0f, c.x + 7.0f, c.z - side, C_PIT);
        cells(c.x - 7.0f, c.z + side, c.x + 7.0f, c.z + 7.0f, C_PIT);
        if (w >= 0) gust_now(w ? D_HALF_PI : -D_HALF_PI, 100000);
        const float dist = mv.act == EM_STOMP ? mv.dist : fmaxf(2.5f, mv.dist - 2.0f + 1.0f * (float)d);
        const Vec3 h = c + v3(1.0f, 0.0f, 0.0f);
        const int k = until_marked(mv, h, h - v3(dist, 0.0f, 0.0f), 400);
        if (k < 0) continue;
        seen++;
        int walk, jumps;
        ways_out(k, mv, &walk, &jumps);
        if (getenv("TRACCIA_USCITE")) {
          const Monster& m = g.mo[k];
          printf("    ponte, %s, da %.1f m, vento %d: %d direzioni, %d salti (eroe a %.2f %.2f, mostro a %.2f %.2f, verso %.2f, lungo %.2f)\n", mv.name, (double)dist, w,
                 walk, jumps, (double)(g.pl[0].pos.x - c.x), (double)(g.pl[0].pos.z - c.z), (double)(m.pos.x - c.x), (double)(m.pos.z - c.z), (double)m.el_yaw,
                 (double)m.el_len);
        }
        worst = walk + jumps < worst ? walk + jumps : worst;
      }
    snprintf(buf, sizeof(buf), "su un ponte: %s segnata %d volte su 12, con almeno %d modi di uscirne", mv.name, seen, seen ? worst : 0);
    EXPECT(seen == 0 ? !mv.jump || mv.part > 0 : worst >= 1, buf);
  }
}

TEST_CASE("18) chi atterra da una corrente in mezzo a un colpo segnato per un altro non e' colpito prima di potersi muovere (l'altro, che resta, si')") {
  for (const Move& mv : MOVES) {
    if (mv.part == 2) continue;                            // (as the first)
    start_giove(mv.map, 2, "01");
    const Vec3 c = bare(13, 8), h1 = c + v3(2.0f, 0.0f, 0.0f), away = c + v3(0.0f, 0.0f, 7.0f);
    put(0, away);
    // Hero 1 is the one it aims at: for the helper that waits for the mark, they are hero 0 for a moment.
    const int k = mv.elite ? elite_at(mv.type, h1 - v3(mv.dist, 0.0f, 0.0f)) : spawn_at(mv.type, h1 - v3(mv.dist, 0.0f, 0.0f));
    if (mv.type == MO_BALENA && k >= 0) g.mo[k].fly = WHALE_HOVER;
    bool marked = false, landed = false;
    float d0 = 0.0f, d1 = 0.0f;
    int since = 0;
    for (int f = 0; f < 1500 && k >= 0; ++f) {
      Monster& m = g.mo[k];
      if (!landed) put(0, away);
      put(1, h1);
      if (mv.act == EM_STOMP) {
        put(1, beside(m, c));
        m.cd = 1000;
      }
      marked |= in_move(m, mv);
      if (marked && !landed) {
        // The end of a flight, one frame before the blow, beside hero 1 or in the way of the charge.
        const bool ram = mv.first == RAM_PAW;
        const Vec3 spot = ram ? h1 - v3(0.6f, 0.0f, 0.0f) : (mv.act == EM_STOMP ? beside(m, c + v3(0.0f, 0.0f, 0.5f)) : h1 - v3(0.5f, 0.0f, 0.0f));
        const bool now = ram ? m.state == RAM_CHARGE && dist2d(m.pos, spot) < monster_r(m) + 0.8f
                             : m.state == mv.last && m.state_t == 2;   // (the stomp: down again while its wave runs out)
        if (now) {
          Player& p = g.pl[0];
          p.leap_a = spot + v3(0.0f, 0.0f, 4.0f);
          p.leap_b = v3(spot.x, 0.0f, spot.z);
          p.leap_n = DRAFT_FRAMES;
          p.leap_t = DRAFT_FRAMES - (mv.act == EM_STOMP ? 12 : 1);
          p.draft = 1;
          p.grounded = false;
          landed = true;
        }
      }
      const Hits hh = step_hits();
      if (landed) {
        d0 += hh.dmg[0];
        d1 += hh.dmg[1];
        if (++since >= (mv.act == EM_STOMP ? 34 : 16)) break;
      }
    }
    snprintf(buf, sizeof(buf), "%s: chi atterra un fotogramma prima %s, prende %.1f; chi era segnato prende %.1f", mv.name, landed ? "c'e'" : "MANCA", (double)d0,
             (double)d1);
    EXPECT(landed && d0 == 0.0f && d1 > 0.0f, buf);
  }
}

TEST_CASE("19) stordito dalla pioggia di Nembo nel mezzo di una mossa, un mostro la lascia: niente colpo senza il suo segno, poi ricomincia da capo") {
  static const int WHEN[4][2] = { { 0, RAM_PAW }, { 0, RAM_CHARGE }, { 1, EEL_AIM }, { 2, WHALE_BLOW } };
  for (const auto& wh : WHEN) {
    const Move& mv = MOVES[wh[0]];
    start_giove(mv.map, 1, "5");
    const Vec3 c = bare(13, 8), h = c + v3(2.0f, 0.0f, 0.0f);
    put(0, h);
    const int k = spawn_at(mv.type, h - v3(mv.dist, 0.0f, 0.0f));
    int stunned = -1, marked = -1, first = -1, again = 0;
    bool was = false;
    for (int f = 0; f < 1800 && k >= 0; ++f) {
      Monster& m = g.mo[k];
      put(0, h);
      if (stunned < 0 && m.state == wh[1] && m.windup - m.state_t >= 8) {
        monster_stun(g, k, NEMBO_STUN);
        stunned = f;
      }
      const float d = step_hits().dmg[0];
      const bool now = in_move(m, mv) && blows_on(0) > 0;
      if (stunned >= 0 && now && !was) {
        marked = f;
        again++;
      }
      was = now;
      if (stunned >= 0 && d > 0.0f && first < 0) first = f - (marked >= 0 ? marked : f);
    }
    snprintf(buf, sizeof(buf), "%s, stordito nello stato %d: ricomincia %d volte, il primo colpo dopo arriva %d fotogrammi dopo un segno nuovo", mv.name, wh[1], again,
             first);
    EXPECT(stunned >= 0 && again >= 1 && first >= 40, buf);
  }
}

TEST_CASE("20) l'ariete del tuono non chiude un eroe in un angolo: dopo il tocco si fa indietro, e senza posto per la carica pesta (segnato)") {
  start_giove(0, 1, "1");
  const Vec3 c = bare(11, 7);
  cells(c.x - 4.0f, c.z - 4.0f, c.x - 4.0f, c.z + 4.0f, C_WALL);
  cells(c.x - 4.0f, c.z + 4.0f, c.x + 4.0f, c.z + 4.0f, C_WALL);
  const Vec3 h = c + v3(-3.1f, 0.0f, 3.1f);               // (in the corner, against the two walls)
  put(0, h);
  const int k = elite_at(MO_ARIETE, c + v3(1.0f, 0.0f, -1.0f));
  int touches = 0, last = -1, least = 1 << 30, stomps = 0;
  float away = 0.0f, went = 1e9f;
  for (int f = 0; f < 2400 && k >= 0; ++f) {
    Monster& m = g.mo[k];
    put(0, h);
    const int act = m.el_act, st = m.state;
    const Vec3 p0 = m.pos;
    step_hits();
    if (m.state == RAM_BACK && st != RAM_BACK) {
      if (last >= 0 && f - last < least) least = f - last;
      last = f;
      touches++;
      away = 0.0f;
    }
    if (m.state == RAM_BACK) away += dist2d(m.pos, p0);
    if (st == RAM_BACK && m.state != RAM_BACK) went = fminf(went, away);
    stomps += m.el_act == EM_STOMP && act != EM_STOMP;
  }
  snprintf(buf, sizeof(buf), "un eroe fermo in un angolo per 40 s: %d tocchi, mai due in meno di %.1f s, dopo ognuno si fa indietro di almeno %.1f m; %d pestate",
           touches, (double)least / 60.0, (double)went, stomps);
  EXPECT(touches >= 1 && least >= 85 && went > 0.8f && stomps >= 2, buf);
}

TEST_CASE("21) i suoni al loro momento: la raspata con la corsia e il galoppo con la carica, la carica dell'anguilla con il segno e lo schiocco con il "
          "fulmine, il soffio quando soffia, il canto quando si tuffa e quando esce, il tuono con l'onda della pestata, una puntura un suono") {
  struct Cue {
    int map, type;
    bool elite;
    int snd, from, to;
    const char* name;
  };
  static const Cue CUES[] = {        // (from -1: from any other state)
    { 0, MO_ARIETE, false, SND_RAM_PAW, -1, RAM_PAW, "l'ariete raspa" },
    { 0, MO_ARIETE, false, SND_RAM_CHARGE, RAM_PAW, RAM_CHARGE, "l'ariete parte" },
    { 1, MO_ANGUILLA, false, SND_EEL_RISE, -1, EEL_AIM, "l'anguilla segna" },
    { 1, MO_ANGUILLA, false, SND_EEL_BOLT, EEL_AIM, EEL_BOLT, "il fulmine dell'anguilla" },
    { 0, MO_MEDUSA, false, SND_JELLY_STING, -1, JELLY_STING, "la medusa punge" },
    { 2, MO_BALENA, false, SND_WHALE_BLOW, WHALE_BLOW, WHALE_REST, "la balena soffia" },
    { 0, MO_ARIETE, true, SND_THUNDER, RAM_STOMP, RAM_REST, "la pestata" },
    { 1, MO_ANGUILLA, true, SND_EEL_RISE, -1, EEL_AIM, "il re segna" },
    { 1, MO_ANGUILLA, true, SND_EEL_BOLT, EEL_AIM, EEL_BOLT, "il fulmine del re" },
    { 2, MO_BALENA, true, SND_WHALE_BLOW, WHALE_BLOW, WHALE_REST, "il soffio largo" },
    { 2, MO_BALENA, true, SND_WHALE_DIVE, -1, WHALE_SINK, "la balena del temporale si tuffa ed esce" },
  };
  for (const Cue& cue : CUES) {
    start_giove(cue.map, 1, "1");
    const Vec3 c = bare(13, 8), h = c + v3(2.5f, 0.0f, 0.0f);
    put(0, h);
    const int k = cue.elite ? elite_at(cue.type, h - v3(5.5f, 0.0f, 0.0f)) : spawn_at(cue.type, h - v3(5.5f, 0.0f, 0.0f));
    int wrong = 0, times = 0;
    for (int f = 0; f < 1500 && k >= 0; ++f) {
      const int st = g.mo[k].state, before = g_snd[cue.snd];
      put(0, h);
      step_hits();
      const int now = g.mo[k].state;
      bool due = now != st && now == cue.to && (cue.from < 0 || st == cue.from);
      if (cue.snd == SND_WHALE_DIVE) due |= now != st && now == WHALE_RISE;
      times += due;
      wrong += (g_snd[cue.snd] - before) != (due ? 1 : 0);
    }
    snprintf(buf, sizeof(buf), "%s: %d volte, il suono nello stesso fotogramma e una volta sola (%d fuori posto)", cue.name, times, wrong);
    EXPECT(k >= 0 && times >= 1 && wrong == 0, buf);
  }
}

// --durate: the maps of Jupiter, Mercury and Venus with 1, 2 and 4 automatic players (heroes EROI1, EROI2, EROI4; NEMBO=1: Nembo
// first in every team).
static void durations(void) {
  static const char* CH[3] = { "0", "01", "0123" };
  static const int N[3] = { 1, 2, 4 };
  if (getenv("NEMBO")) {
    CH[0] = "5";
    CH[1] = "50";
    CH[2] = "5012";
  }
  if (getenv("EROI1")) CH[0] = getenv("EROI1");
  if (getenv("EROI2")) CH[1] = getenv("EROI2");
  if (getenv("EROI4")) CH[2] = getenv("EROI4");
  const bool only = getenv("SOLO_GIOVE") != 0;
  game_set_cards_enabled(g, true);
  game_init(g);                 // (it reads the maps)
  for (int i = 0; i < maps_count(); ++i) {
    const int w = maps_world(i);
    if (maps_is_boss(i) || !(w == WORLD_GIOVE || (!only && (w == WORLD_MERCURIO || w == WORLD_VENERE)))) continue;
    if (getenv("MAPPA") && atoi(getenv("MAPPA")) != i + 1) continue;
    const int seeds = getenv("SEMI") ? atoi(getenv("SEMI")) : 0;
    for (int p = 0; p < 3; ++p) {
      if (seeds > 0) {                                      // many games: how long, and how many went wrong
        int lo = 1 << 30, hi = 0, mlo = 1 << 30, mhi = 0, lost = 0, falls = 0, wiped = 0, wedged = 0, helped = 0;
        long sum = 0, msum = 0;
        for (int s = 1; s <= seeds; ++s) {
          const MapRun r = map_run(i, N[p], CH[p], 40000, (uint32_t)s);
          lo = r.frames < lo ? r.frames : lo;
          hi = r.frames > hi ? r.frames : hi;
          mlo = r.mb_frames < mlo ? r.mb_frames : mlo;
          mhi = r.mb_frames > mhi ? r.mb_frames : mhi;
          sum += r.frames;
          msum += r.mb_frames;
          lost += !r.won;
          falls += r.deaths;
          wiped += r.wipes > 0 || r.restarts > 0;
          wedged += r.wedged;
          helped += r.helped;
        }
        printf("  mappa %2d (%s), %d giocatori (%s), %d partite: %.1f minuti (da %.1f a %.1f), mini-boss %.0f s (da %.0f a %.0f), cadute %d, partite con "
               "zone rifatte %d, non finite %d, balene o anguille ferme %d, aiutati %d\n", i + 1, g.L.name, N[p], CH[p], seeds, (double)sum / seeds / 3600.0,
               (double)lo / 3600.0, (double)hi / 3600.0, (double)msum / seeds / 60.0, (double)mlo / 60.0, (double)mhi / 60.0, falls, wiped, lost, wedged, helped);
        fflush(stdout);
        continue;
      }
      const MapRun r = map_run(i, N[p], CH[p], 40000, getenv("SEME") ? (uint32_t)atoi(getenv("SEME")) : 0u);
      printf("  mappa %2d (%s), %d giocatori (%s): %s in %5d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d, mini-boss %.0f s, "
             "balene o anguille ferme lontano %d (l'ultima alla casella %d,%d), aiutati tra due zone %d\n", i + 1, g.L.name, N[p], CH[p],
             r.won ? "finita" : "NON finita", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts, (double)r.mb_frames / 60.0, r.wedged, r.wx,
             r.wz, r.helped);
      fflush(stdout);
    }
  }
  game_set_cards_enabled(g, false);
}

int main(int argc, char** argv) {
  bool durate = false;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    if (!strcmp(argv[i], "--vicino")) g_close = true;
    if (!strcmp(argv[i], "--durate")) durate = true;
  }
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
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  // (doctest must not see the options of the program)
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini")) {
      ++i;
      continue;
    }
    if (!strcmp(argv[i], "--vicino") || !strcmp(argv[i], "--durate")) continue;
    dargv[dargc++] = argv[i];
  }
  int failed = 0;
  if (durate) durations();
  else failed = run_tests(dargc, dargv);
  if (g_shots) swr_shutdown();
  game_shutdown(g);
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

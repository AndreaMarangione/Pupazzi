// Tests of the boss of Mars, Phobos and Deimos (0.8, slice M2: see docs/pianeti/marte.md and the head of
// game/sim/worlds/marte_lune.cpp): one boss with one health and two bodies, one moon down in the arena and
// the other up in the sky; every attack marked on the ground before it hurts (the lane of the roll, the
// circle of the jump and of the change, the circle of every meteorite: whoever stays in the mark is hurt,
// whoever leaves it, and jumps the shock wave, is not; no hit at all without a mark half a second old);
// in the air and up in the sky nothing reaches them, while they roar they take a quarter; the phases at
// 2/3 and 1/3 with the card choice and the roar, faster at every phase; never stuck nor out of the arena,
// beaten by 1, 2 and 4 bots, they beat a hero who stands still, the same fight twice. The game without a
// frontend (like test_boss) and a save in a temporary directory. M2 adds here the tests of the final moons.
//   make build/native/test_marte_boss && ./build/native/test_marte_boss [--immagini DIR] [--lotte [N]] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/marte.h"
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

using namespace marte;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_marte_boss_XXXXXX";
static char buf[900];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N

// The numbers of the placeholder moons that the tests check (game/sim/worlds/marte_lune.cpp).
const float FOBOS_R = 1.5f, DEIMOS_R = 0.9f, LAND_R = 2.5f, METEOR_R = 1.1f;
const float ROLL_HIT = 24.0f, LAND_HIT = 22.0f, METEOR_HIT = 18.0f;

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_MARTE && maps_is_boss(i)) return i;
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

static void open_game(const char* dir) {
  save_open(dir);
  if (!save_slot_load(0)) save_slot_new(0);
}

// No monsters, shots or markers: the heroes and the moons remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the moons with n players (characters chars), nobody else around; the moons still for
// now (Boss::cd), the meteorites far off.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_MARTE && g.L.boss == BOSS_FOBOS_DEIMOS;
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
  p.tvx = p.tvz = 0.0f;
  p.tramp_t = 0;
  p.grounded = true;
}

static void pad_to(int i, float dx, float dz) {
  const float l = sqrtf(dx * dx + dz * dz);
  g_pads[i].lx = l > 1e-4f ? dx / l : 0.0f;
  g_pads[i].ly = l > 1e-4f ? dz / l : 0.0f;
}

// Room for a hero at p: open ground of the arena's zone.
static bool room(Vec3 p, float r = PL_R + 0.1f) {
  return level_zone_at(&g.L, p.x, p.z) == g.zone && level_body_ok(&g.L, p.x, p.z, 0.0f, r, PL_STEP, BODY_WALK | BODY_PIT);
}

// Open ground around p within r.
static bool open_ground(Vec3 p, float r) {
  if (!room(p)) return false;
  for (int k = 0; k < 12; ++k)
    for (float s = 0.5f; s <= r + 1e-3f; s += 0.5f)
      if (!room(p + dir_yaw(D_TWO_PI * (float)k / 12.0f) * s)) return false;
  return true;
}

// A spot `d` metres from c on open ground (3 m around it), looking first towards pref (radians) and then
// more and more to its sides.
static bool spot(Vec3 c, float d, float pref, Vec3* out) {
  for (int k = 0; k < 128; ++k) {
    const float a = pref + ((k & 1) ? 1.0f : -1.0f) * (float)((k + 1) / 2) * (D_TWO_PI / 64.0f);
    const Vec3 p = c + dir_yaw(a) * d;
    if (!open_ground(p, 3.0f)) continue;
    *out = p;
    return true;
  }
  return false;
}

// The middle of the arena (its zone).
static Vec3 middle(void) {
  const ZoneDef& z = g.L.zones[g.zone];
  return v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
}

// The moon down at p (a spot where it fits), facing hero 0, still and ready; the sky moon above.
static void moon_at(Vec3 p) {
  Boss& b = g.boss;
  b.pos = v3(p.x, 0.0f, p.z);
  b.act = FD_REST;
  b.act_t = 0;
  b.under = false;
  b.cd = 0;
  b.shots = 100000;                 // no meteorite unless the test wants one
  b.target = 0;
  b.target_t = 0;
}

static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

// Hits taken by every hero in a frame (the health is then put back).
struct Hits { float dmg[MAX_PLAYERS]; };
static Hits step_hits(void) {
  Hits h;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  step();
  for (int i = 0; i < MAX_PLAYERS; ++i) h.dmg[i] = g.pl[i].active ? hp[i] - g.pl[i].hp : 0.0f;
  keep_alive();
  return h;
}

// Hero i jumps when the front of a shock wave is about to reach them.
static void jump_waves(int i) {
  g_pads[i].btn &= (uint16_t)~(1u << PAD_R2);
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& w = g.mk[k];
    if (w.alive && w.kind == MK_WAVE && fabsf(wave_front(w) - dist2d(g.pl[i].pos, w.pos)) < 1.6f) g_pads[i].btn |= (uint16_t)(1u << PAD_R2);
  }
}

// --- fights: whole games with the bots ------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits;
  int acts[FD_COUNT];
  int meteors, switches;
  float boss_hp;
};

static Fight fight(int n, const char* chars, int max_frames, int pre) {
  Fight r;
  memset(&r, 0, sizeof(r));
  game_init(g);
  for (int k = 0; k < pre; ++k) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_update(g, pads);
  }
  game_quick_start(g, boss_map(), n, chars);
  int prev = FD_NONE, prev_t = 0;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && (b.act != prev || b.act_t < prev_t) && b.act >= 0 && b.act < FD_COUNT) r.acts[b.act]++;
    prev = b.alive ? b.act : FD_NONE;
    prev_t = b.act_t;
    for (int k = 0; k < MAX_SHOTS; ++k) r.meteors += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f) r.hits++;
      hp[i] = g.pl[i].hp;
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d luna %d %5.1f %5.1f vita %4.0f az %d/%3d in aria %d fase %d bers %d |", f, b.form, (double)b.pos.x, (double)b.pos.z, (double)b.hp,
             b.act, b.act_t, b.under, b.stage + 1, b.target);
      for (int i = 0; i < n; ++i)
        printf(" G%d %5.1f %5.1f v %3.0f%s", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, (double)g.pl[i].hp, g.pl[i].alive ? "" : "x");
      printf("\n");
    }
    if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE && maps_is_boss(g.map_idx)) {
      r.won = true;
      break;
    }
    if (g.screen != SC_PLAY) break;
  }
  r.deaths = g.deaths;
  r.wipes = g.wipes;
  r.restarts = g.restarts;
  r.boss_hp = g.boss.alive ? g.boss.hp : 0.0f;
  return r;
}

static void print_fight(int n, const char* chars, int k, const Fight& r) {
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti), cadute %d, zone rifatte %d, mappe da capo %d, colpi presi %d;"
         " rotolate %d, salti %d, cambi %d, ruggiti %d, meteoriti %d%s\n",
         n, chars, k + 1, r.won ? "battuti" : "NON battuti", r.frames, (double)r.frames / 3600.0, r.deaths, r.wipes, r.restarts, r.hits, r.acts[FD_ROLL],
         r.acts[FD_JUMP], r.acts[FD_SWITCH], r.acts[FD_ROAR], r.meteors, r.won ? "" : " (limite)");
  fflush(stdout);
}

static void fights(int per) {
  printf("lotte con i giocatori automatici\n");
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 1, "0", 40000 }, { 1, "1", 40000 }, { 1, "2", 40000 },
                             { 1, "3", 40000 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G)
    for (int k = 0; k < per; ++k) {
      open_game(save_dir("lotte"));
      print_fight(gr.n, gr.chars, k, fight(gr.n, gr.chars, gr.limit, 17 * k));
    }
  game_set_cards_enabled(g, false);
}

// --- tests -----------------------------------------------------------------------------------------

TEST_CASE("1) l'arena: Fobos giu' (grande), Deimos su nel cielo sopra l'arena; niente tane ne' tempeste") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  const ZoneDef& z = g.L.zones[g.zone];
  const bool sky_over = b.sky.x > z.wx0 && b.sky.x < z.wx1 && b.sky.z > z.wz0 && b.sky.z < z.wz1;
  snprintf(buf, sizeof(buf), "arena %d: vivo %d, giu' %s (raggio %.1f, altezza %.1f), dentro l'arena e libero %d; il cielo a %.1f m sopra l'arena %d; tane %d, "
           "tempeste ogni %d s", in, b.alive, b.form == FORM_FOBOS ? "Fobos" : "Deimos", (double)boss_r(g), (double)boss_h(g),
           level_fits(&g.L, g.zone, b.pos.x, b.pos.z, boss_r(g) - 0.05f), (double)b.sky.y, sky_over, g.L.ndens, g.L.storm_every);
  EXPECT(in && b.alive && b.form == FORM_FOBOS && boss_r(g) == FOBOS_R && level_fits(&g.L, g.zone, b.pos.x, b.pos.z, boss_r(g) - 0.05f) && b.sky.y > 8.0f &&
             sky_over && g.L.ndens == 0 && g.L.storm_every == 0,
         buf);
}

// Hero 0 6 m in front of the moon down, standing still (with `leave`, as soon as the lane is marked it walks
// away across it). The roll: when the lane appears, its length, the frames to the hit, the damage.
struct Rolled { int mark_at, hit_after; float dmg, len; };
static Rolled roll_scene(bool leave) {
  Rolled o = { -1, -1, 0.0f, 0.0f };
  arena(1, "0");
  const Vec3 c = g.boss.pos;                        // (where the moon starts: room around it)
  Vec3 h;
  if (!spot(c, 6.0f, D_PI, &h)) return o;
  moon_at(c);
  put(0, h);
  const float yaw = yaw_of(h.x - c.x, h.z - c.z);
  boss_force_act(g, FD_ROLL);
  for (int f = 0; f < 300; ++f) {
    if (o.mark_at < 0 || !leave) put(0, h);
    const Marker* mk = newest(MK_LANE);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.len = mk->len;
      if (leave) pad_to(0, d_cos(yaw), -d_sin(yaw));     // across the lane
    }
    if (o.mark_at >= 0 && f == o.mark_at + 35) memset(g_pads, 0, sizeof(g_pads));
    const Hits hh = step_hits();
    if (hh.dmg[0] > 0.0f && o.hit_after < 0) {
      o.hit_after = f - (o.mark_at >= 0 ? o.mark_at : 0);
      o.dmg = hh.dmg[0];
    } else if (hh.dmg[0] > 0.0f) {
      o.dmg += hh.dmg[0];
    }
    if (g.boss.act != FD_ROLL) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("2) la rotolata: la corsia segnata prima; chi ci resta prende il colpo una volta, chi esce no") {
  const Rolled a = roll_scene(false);
  const float dmg = ROLL_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "la corsia (lunga %.1f m) subito; il colpo dopo %d fotogrammi: %.1f di danno (%.1f), una volta", (double)a.len, a.hit_after,
           (double)a.dmg, (double)dmg);
  EXPECT(a.mark_at == 0 && a.len > 6.0f && a.hit_after >= 50 && a.hit_after <= 90 && fabsf(a.dmg - dmg) < 0.01f, buf);
  const Rolled b = roll_scene(true);
  snprintf(buf, sizeof(buf), "visto la corsia l'eroe esce di lato: niente colpo (%.1f di danno)", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);
}

// The jump (or the change, with `change`) onto hero 0, standing still or (with `leave`) walking out of the
// circle as soon as it is marked and jumping the shock wave. The circle: when, how big, how far from the
// hero; the frames to the first hit, the damage.
struct Landed { int mark_at, hit_after; float r, off, dmg; bool waved; };
static Landed land_scene(bool change, bool leave) {
  Landed o = { -1, -1, 0.0f, 99.0f, 0.0f, false };
  arena(1, "0");
  const Vec3 c = g.boss.pos;
  Vec3 h;
  if (!spot(c, 6.0f, D_PI, &h)) return o;
  moon_at(c);
  put(0, h);
  boss_force_act(g, change ? FD_SWITCH : FD_JUMP);
  const int act = g.boss.act;
  Vec3 mid = h;
  for (int f = 0; f < 300; ++f) {
    if (o.mark_at < 0 || !leave) put(0, h);
    const Marker* mk = newest(MK_LOB);
    if (o.mark_at < 0 && mk) {
      o.mark_at = f;
      o.r = mk->r;
      o.off = dist2d(mk->pos, h);
      mid = mk->pos;
      if (leave) pad_to(0, h.x - c.x, h.z - c.z);       // away from the moon and out of the circle
    }
    if (leave && o.mark_at >= 0 && f == o.mark_at + 40) memset(g_pads, 0, sizeof(g_pads));
    if (leave && o.mark_at >= 0 && f > o.mark_at + 40) jump_waves(0);
    const Hits hh = step_hits();
    o.waved |= newest(MK_WAVE) != 0;
    if (hh.dmg[0] > 0.0f && o.hit_after < 0) {
      o.hit_after = f - (o.mark_at >= 0 ? o.mark_at : 0);
      o.dmg = hh.dmg[0];
    } else if (hh.dmg[0] > 0.0f) {
      o.dmg += hh.dmg[0];
    }
    if (g.boss.act != act && f > 120) break;
  }
  (void)mid;
  memset(g_pads, 0, sizeof(g_pads));
  return o;
}

TEST_CASE("3) il salto: il cerchio sotto l'eroe un secondo prima, poi la luna e l'onda d'urto; chi resta e' colpito, chi esce e salta l'onda no") {
  const Landed a = land_scene(false, false);
  const float dmg = LAND_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "il cerchio di %.1f m sull'eroe (a %.2f m) subito; la luna arriva dopo %d fotogrammi: %.1f di danno (almeno %.1f), l'onda %d",
           (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg, a.waved);
  EXPECT(a.mark_at == 0 && fabsf(a.r - LAND_R) < 0.01f && a.off < 0.05f && a.hit_after >= 55 && a.hit_after <= 65 && a.dmg >= dmg - 0.01f && a.waved, buf);
  const Landed b = land_scene(false, true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va e salta l'onda: %.1f di danno", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.hit_after < 0 && b.dmg == 0.0f && b.waved, buf);
}

TEST_CASE("4) il cambio: la luna giu' vola in cielo, l'altra cade sul cerchio segnato con l'onda; in aria niente le tocca; Deimos e' piu' piccolo") {
  const Landed a = land_scene(true, false);
  const float dmg = LAND_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "il cerchio di %.1f m sull'eroe (a %.2f m) subito; Deimos cade dopo %d fotogrammi: %.1f di danno (almeno %.1f), l'onda %d; ora giu' "
           "%s (raggio %.1f)", (double)a.r, (double)a.off, a.hit_after, (double)a.dmg, (double)dmg, a.waved, g.boss.form == FORM_DEIMOS ? "Deimos" : "Fobos",
           (double)boss_r(g));
  EXPECT(a.mark_at == 0 && fabsf(a.r - LAND_R) < 0.01f && a.off < 1.0f && a.hit_after >= 65 && a.hit_after <= 75 && a.dmg >= dmg - 0.01f && a.waved &&
             g.boss.form == FORM_DEIMOS && boss_r(g) == DEIMOS_R,
         buf);
  const Landed b = land_scene(true, true);
  snprintf(buf, sizeof(buf), "visto il cerchio l'eroe se ne va e salta l'onda: %.1f di danno", (double)b.dmg);
  EXPECT(b.mark_at == 0 && b.hit_after < 0 && b.dmg == 0.0f, buf);
  // In the air nothing reaches them; nor does anything reach the moon in the sky; down, all of it; while they
  // roar, a quarter.
  arena(1, "0");
  moon_at(g.boss.pos);
  boss_force_act(g, FD_SWITCH);
  step(20);
  const float h0 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  explode(g, g.boss.pos, 3.0f, 100.0f, 0, 5.0f, true);
  const bool air = g.boss.under && g.boss.hp == h0;
  for (int f = 0; f < 200 && g.boss.act == FD_SWITCH; ++f) step();
  const float h1 = g.boss.hp;
  explode(g, v3(g.boss.sky.x, 0.0f, g.boss.sky.z), 1.0f, 100.0f, 0, 5.0f, true);
  const bool sky = dist2d(g.boss.sky, g.boss.pos) < 2.5f || g.boss.hp == h1;
  damage_boss(g, 100.0f, 0, false);
  const float down = h1 - g.boss.hp;
  boss_force_act(g, FD_ROAR);
  const float h2 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  const float roar = h2 - g.boss.hp;
  snprintf(buf, sizeof(buf), "in aria: vita %s; l'esplosione sotto la luna del cielo non la tocca (%d); giu' 100 ne tolgono %.0f, mentre ruggiscono %.0f",
           air ? "uguale" : "CAMBIATA", sky, (double)down, (double)roar);
  EXPECT(air && sky && fabsf(down - 100.0f) < 0.01f && fabsf(roar - 25.0f) < 0.01f, buf);
}

TEST_CASE("5) le meteoriti dal cielo: ognuna col suo cerchio rosso piu' di un secondo prima; chi resta e' colpito, chi esce no") {
  float took[2] = { 0.0f, 0.0f };
  int lead[2] = { -1, -1 }, meteors[2] = { 0, 0 };
  float r[2] = { 0.0f, 0.0f };
  for (int leave = 0; leave < 2; ++leave) {
    arena(1, "0");
    const Vec3 c = g.boss.pos;
    Vec3 h;
    spot(c, 7.0f, D_PI, &h);
    moon_at(c);
    g.boss.act_t = -1000;                                // resting a long while: only the meteorite
    g.boss.shots = 1;
    put(0, h);
    int mark_at = -1;
    for (int f = 0; f < 200; ++f) {
      if (mark_at < 0 || !leave) put(0, h);
      const Hits hh = step_hits();
      for (int k = 0; k < MAX_SHOTS; ++k) meteors[leave] += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
      g.boss.shots = 100000;
      const Marker* mk = newest(MK_LOB);
      if (mark_at < 0 && mk) {
        mark_at = f;
        r[leave] = mk->r;
        if (leave) pad_to(0, 1.0f, 0.0f);
      }
      if (mark_at >= 0 && f == mark_at + 25) memset(g_pads, 0, sizeof(g_pads));
      if (hh.dmg[0] > 0.0f) {
        took[leave] += hh.dmg[0];
        if (lead[leave] < 0 && mark_at >= 0) lead[leave] = f - mark_at;
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
  }
  const float dmg = METEOR_HIT * diff_dmg(g);
  snprintf(buf, sizeof(buf), "una meteorite (%d) col cerchio di %.1f m: chi resta e' colpito %.0f fotogrammi dopo il cerchio (%.1f di danno, %.1f); "
           "chi esce dal cerchio (%d) prende %.1f", meteors[0], (double)r[0], (double)lead[0], (double)took[0], (double)dmg, meteors[1], (double)took[1]);
  EXPECT(meteors[0] == 1 && meteors[1] == 1 && fabsf(r[0] - METEOR_R) < 0.01f && lead[0] >= 60 && fabsf(took[0] - dmg) < 0.01f && took[1] == 0.0f, buf);
}

// Is the point p (a hero before the step) inside the mark m (a circle, or a lane), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  if (m.kind == MK_LOB) return dist2d(p, m.pos) <= m.r + tol;
  const Vec3 d = dir_yaw(m.yaw);
  const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * d.x + vz * d.z, lat = vx * d.z - vz * d.x;
  return along >= -tol && along <= m.len + tol && fabsf(lat) <= m.r + tol;
}

TEST_CASE("6) nessun colpo delle lune senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  const Vec3 c = middle();
  Vec3 a, b2;
  spot(c, 5.0f, 0.0f, &a);
  spot(c, 8.0f, D_PI, &b2);
  put(0, a);
  put(1, b2);
  static Marker before[MAX_MARKERS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[3] = { 0, 0, 0 }, frames = 9000;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    if (f == frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.6f);
    if (f == 2 * frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.3f);
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
    for (int i = 2; i < 4; ++i) {                      // two heroes wander and jump now and then
      if (f % 50 == 0) {
        lcg = lcg * 1664525u + 1013904223u;
        const float yaw = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        g_pads[i].lx = d_sin(yaw);
        g_pads[i].ly = d_cos(yaw);
        g_pads[i].btn = (lcg & 3u) == 0u ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
      } else if (f % 50 == 20) {
        g_pads[i].btn = 0;
      }
    }
    memcpy(before, g.mk, sizeof(before));
    for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
    float hp[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
    step();
    if (!g.boss.alive) break;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].hp >= hp[i] - 0.5f) continue;
      hits++;
      bool marked = false;
      for (int k = 0; k < MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[k];
        if (!m.alive) continue;
        if (m.kind == MK_WAVE && fabsf(wave_front(m) - dist2d(at[i], m.pos)) < 1.0f) {     // the wave: its ring on the ground, where it runs
          marked = true;
          by_kind[2]++;
        } else if ((m.kind == MK_LOB || m.kind == MK_LANE) && m.t >= 30 && in_mark(m, at[i], PL_R + 0.3f)) {
          marked = true;
          by_kind[m.kind == MK_LANE ? 1 : 0]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, lune: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
        if (getenv("DEBUG_SEGNI")) {
          printf("DBG f%d G%d a %.2f %.2f y %.2f danno %.1f; luna %d a %.2f %.2f az %d/%d aim %.2f %.2f\n", f, i + 1, (double)at[i].x, (double)at[i].z,
                 (double)g.pl[i].pos.y, (double)(hp[i] - g.pl[i].hp), g.boss.form, (double)g.boss.pos.x, (double)g.boss.pos.z, g.boss.act, g.boss.act_t,
                 (double)g.boss.aim.x, (double)g.boss.aim.z);
          for (int k = 0; k < MAX_MARKERS; ++k)
            if (before[k].alive)
              printf("    segno %d tipo %d a %.2f %.2f r %.2f t %d/%d d %.2f\n", k, before[k].kind, (double)before[k].pos.x, (double)before[k].pos.z,
                     (double)before[k].r, before[k].t, before[k].life, (double)dist2d(before[k].pos, at[i]));
        }
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nelle corsie %d, dall'onda %d, senza segno da mezzo secondo %d%s", hits, frames, by_kind[0],
           by_kind[1], by_kind[2], bad, why);
  EXPECT(hits >= 15 && by_kind[0] > 0 && by_kind[1] > 0 && by_kind[2] > 0 && bad == 0, buf);
  memset(g_pads, 0, sizeof(g_pads));
}

// What the moons do in a stretch of frames (heroes kept alive, standing still): the meteorites, the
// attacks between two changes at most, the fastest roll.
struct Cycle { int meteors, per_form, switches; float roll; };
static Cycle watch_cycle(int frames) {
  Cycle c;
  memset(&c, 0, sizeof(c));
  int attacks = 0, prev = g.boss.act, prev_t = g.boss.act_t;
  for (int f = 0; f < frames; ++f) {
    keep_alive();
    const Vec3 p0 = g.boss.pos;
    const int was = g.boss.act;
    step();
    const Boss& b = g.boss;
    for (int k = 0; k < MAX_SHOTS; ++k) c.meteors += g.sh[k].alive && g.sh[k].kind == SK_METEOR && g.sh[k].life == 1;
    if (b.act == FD_ROLL && was == FD_ROLL) c.roll = fmaxf(c.roll, dist2d(p0, b.pos) / DT);
    if (b.act != prev || b.act_t < prev_t) {
      if (b.act == FD_ROLL || b.act == FD_JUMP) attacks++;
      if (b.act == FD_SWITCH) {
        c.switches++;
        attacks = 0;
      }
      c.per_form = attacks > c.per_form ? attacks : c.per_form;
    }
    prev = b.act;
    prev_t = b.act_t;
  }
  return c;
}

TEST_CASE("7) a 2/3 e a 1/3 ruggiscono e vanno piu' veloci: piu' meteoriti, rotolate piu' svelte, cambi piu' spessi") {
  arena(2, "01");
  Boss& b = g.boss;
  for (int f = 0; f < 600 && b.act == FD_NONE; ++f) step();
  b.hp = b.hp_max * 0.66f;
  int roar = -1;
  for (int f = 0; f < 900 && roar < 0; ++f) {
    keep_alive();
    step();
    if (b.act == FD_ROAR) roar = f;
  }
  const bool msg1 = !strcmp(g.msg, "SI ARRABBIANO!") && !strcmp(g.msg2, "le lune vanno più veloci") && b.stage == 1;
  snprintf(buf, sizeof(buf), "a 2/3 finiscono la mossa e ruggiscono (%d fotogrammi dopo), \"%s / %s\", fase %d", roar, g.msg, g.msg2, b.stage + 1);
  EXPECT(roar > 0 && msg1, buf);
  for (int f = 0; f < 200 && b.act == FD_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && b.stage < 2; ++f) {
    keep_alive();
    step();
  }
  snprintf(buf, sizeof(buf), "a 1/3: \"%s\", fase %d", g.msg, b.stage + 1);
  EXPECT(!strcmp(g.msg, "SONO FURIOSE!") && b.stage == 2, buf);
  Cycle c[3];
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    Vec3 p0, p1;                                         // two heroes on open ground near the moon (room for its lanes)
    if (spot(g.boss.pos, 6.0f, 0.0f, &p0)) put(0, p0);
    if (spot(g.boss.pos, 7.0f, D_HALF_PI, &p1)) put(1, p1);
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.5f : 0.2f));
    c[st] = watch_cycle(3600);
  }
  snprintf(buf, sizeof(buf), "fasi 1, 2, 3 in un minuto: meteoriti %d, %d, %d; attacchi tra due cambi al piu' %d, %d, %d; cambi %d, %d, %d; rotolata a %.1f, %.1f, "
           "%.1f m/s", c[0].meteors, c[1].meteors, c[2].meteors, c[0].per_form, c[1].per_form, c[2].per_form, c[0].switches, c[1].switches, c[2].switches,
           (double)c[0].roll, (double)c[1].roll, (double)c[2].roll);
  EXPECT(c[0].meteors < c[1].meteors && c[1].meteors < c[2].meteors && c[0].per_form == 2 && c[2].per_form == 1 && c[0].switches > 0 &&
             c[2].switches > c[0].switches && c[0].roll < c[1].roll && c[1].roll < c[2].roll,
         buf);
}

// Card choice open: everyone takes the card under the cursor, until the game starts again.
static bool choose_cards(void) {
  for (int k = 0; k < 2000 && g.cards_open; ++k) {
    for (int i = 0; i < MAX_PLAYERS; ++i) g_pads[i].btn = (k & 1) ? (uint16_t)(1u << PAD_A) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return !g.cards_open;
}

static int ncards(int i) { return __builtin_popcountll(g.pl[i].cards); }

TEST_CASE("8) carte come col gladiatore: a 2/3 e a 1/3, prima la scelta e poi il ruggito") {
  game_set_cards_enabled(g, false);
  arena(2, "01");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  for (int f = 0; f < 600 && b.act == FD_NONE; ++f) step();
  b.hp = b.hp_max * 0.66f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  bool ok = g.cards_open && g.offer[0].on && g.offer[1].on && b.stage == 0 && b.act != FD_ROAR && g.boss_thirds == 1;
  EXPECT(ok, "a 2/3, finita la mossa: prima la scelta delle carte per tutti, le lune aspettano");
  ok = choose_cards() && ncards(0) == 1 && ncards(1) == 1;
  step();
  snprintf(buf, sizeof(buf), "scelte le carte (G1 %d, G2 %d): ruggiscono adesso, fase %d, \"%s\"", ncards(0), ncards(1), b.stage + 1, g.msg);
  EXPECT(ok && b.stage == 1 && b.act == FD_ROAR && !strcmp(g.msg, "SI ARRABBIANO!"), buf);
  for (int f = 0; f < 200 && b.act == FD_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  ok = g.cards_open && b.stage == 1 && g.boss_thirds == 2 && choose_cards();
  step();
  snprintf(buf, sizeof(buf), "a 1/3: di nuovo le carte (G1 %d, G2 %d), poi \"%s\"", ncards(0), ncards(1), g.msg);
  EXPECT(ok && ncards(0) == 2 && ncards(1) == 2 && b.stage == 2 && b.act == FD_ROAR && !strcmp(g.msg, "SONO FURIOSE!"), buf);
  game_set_cards_enabled(g, false);
}

TEST_CASE("9) 20000 fotogrammi con due eroi che corrono nell'arena: mai bloccate, la luna giu' mai dentro un ostacolo ne' fuori dall'arena") {
  const int n = 20000;
  arena(2, "01");
  const Vec3 c = middle();
  const float R = 7.0f, w = 4.0f / R;
  int acts[FD_COUNT] = { 0 }, inside = 0, outside = 0, longest = 0, air_run = 0, air_max = 0, bad_act = -1, bad_t = 0;
  int jump[MAX_PLAYERS] = { 0 };
  Vec3 last_p[MAX_PLAYERS], bad_at = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) last_p[i] = g.pl[i].pos;
  for (int f = 0; f < n; ++f) {
    if (f == n * 3 / 10) g.boss.hp = g.boss.hp_max * 0.6f;
    if (f == n * 6 / 10) g.boss.hp = g.boss.hp_max * 0.3f;
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {
      Player& p = g.pl[i];
      p.invuln = 2;
      if (!p.alive) continue;
      const float a = w * (float)f * DT + D_PI * (float)i + 0.5f;
      pad_to(i, c.x + R * d_sin(a) - p.pos.x, c.z + R * d_cos(a) - p.pos.z);
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    step();
    const Boss& b = g.boss;
    if (!b.alive) break;
    if (b.act >= 0 && b.act < FD_COUNT && b.act_t == 1) acts[b.act]++;
    if (b.act != FD_NONE && b.act_t > longest) longest = b.act_t;
    air_run = b.under ? air_run + 1 : 0;
    air_max = air_run > air_max ? air_run : air_max;
    if (level_zone_at(&g.L, b.pos.x, b.pos.z) != g.zone) outside++;
    if (!b.under && !level_fits(&g.L, g.zone, b.pos.x, b.pos.z, boss_r(g) - 0.05f)) {
      inside++;
      bad_at = b.pos;
      bad_act = b.act;
      bad_t = b.act_t;
    }
  }
  snprintf(buf, sizeof(buf), "dentro un ostacolo %d volte (%.1f %.1f, azione %d al %d), fuori dall'arena %d; la mossa piu' lunga %d fotogrammi, in aria al "
           "massimo %d di fila", inside, (double)bad_at.x, (double)bad_at.z, bad_act, bad_t, outside, longest, air_max);
  EXPECT(inside == 0 && outside == 0 && longest < 600 && air_max < 120, buf);
  snprintf(buf, sizeof(buf), "mosse: rotolate %d, salti %d, cambi %d, ruggiti %d", acts[FD_ROLL], acts[FD_JUMP], acts[FD_SWITCH], acts[FD_ROAR]);
  EXPECT(acts[FD_ROLL] > 10 && acts[FD_JUMP] > 10 && acts[FD_SWITCH] > 10 && acts[FD_ROAR] == 2, buf);
  memset(g_pads, 0, sizeof(g_pads));
}

TEST_CASE("10) i giocatori automatici le battono: in 4, in 2 e da soli, in un tempo giusto") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 4 * 3600 }, { 2, "01", 5 * 3600 }, { 1, "0", 6 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %.1f minuti (al massimo %d), colpi presi %d, cadute %d; rotolate %d, salti %d, cambi %d, "
             "meteoriti %d", gr.n, gr.chars, r.won ? "battute" : "NON battute", (double)r.frames / 3600.0, gr.limit / 3600, r.hits, r.deaths, r.acts[FD_ROLL],
             r.acts[FD_JUMP], r.acts[FD_SWITCH], r.meteors);
    EXPECT(r.won && r.restarts == 0 && r.acts[FD_ROAR] == 2 && r.acts[FD_ROLL] > 0 && r.acts[FD_JUMP] > 0 && r.acts[FD_SWITCH] > 0 && r.meteors > 0, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("11) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  int f = 0;
  for (; f < 5 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 3 * 3600, buf);
}

TEST_CASE("12) la stessa lotta due volte, fotogramma per fotogramma") {
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "023");
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 5000; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 3);
      game_update(g, pads);
      x = (x ^ game_state_hash(g)) * 1099511628211ull;
    }
    h[run] = x;
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "5000 fotogrammi con 3 giocatori automatici e le carte: impronte %016llx e %016llx", (unsigned long long)h[0],
           (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- screens --------------------------------------------------------------------------------------

// The game screen as a player sees it (640x480, software renderer), in g_shots/NAME.ppm.
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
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
}

// Three heroes around the middle of the arena, invulnerable; the moon down in the middle.
static void scene(void) {
  arena(3, "012");
  const Vec3 c = g.boss.pos;
  static const float A[3] = { 0.3f, 2.2f, -2.0f }, R[3] = { 6.0f, 7.5f, 8.0f };
  for (int i = 0; i < 3; ++i) {
    Vec3 p;
    if (spot(c, R[i], A[i], &p)) put(i, p);
    g.pl[i].invuln = 100000;
    g.pl[i].yaw = yaw_of(c.x - g.pl[i].pos.x, c.z - g.pl[i].pos.z);
  }
  moon_at(c);
  g.boss.face = yaw_of(g.pl[0].pos.x - c.x, g.pl[0].pos.z - c.z);
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  step(10);
  shot("01_fobos_giu_deimos_su");
  scene();
  boss_force_act(g, FD_ROLL);
  step(30);
  shot("02_rotolata_corsia");
  step(35);
  shot("03_rotolata");
  scene();
  boss_force_act(g, FD_JUMP);
  step(30);
  shot("04_salto_cerchio");
  step(32);
  shot("05_salto_onda");
  scene();
  boss_force_act(g, FD_SWITCH);
  step(20);
  shot("06_cambio_sale");
  step(30);
  shot("07_cambio_cade");
  step(25);
  shot("08_deimos_giu");
  scene();
  g.boss.shots = 1;
  step(40);
  shot("09_meteorite");
  scene();
  g.boss.stage = 1;
  boss_force_act(g, FD_ROAR);
  step(20);
  shot("10_ruggito");
  scene();
  g.boss.hp = 0.0f;
  step(10);
  shot("11_sconfitte");
  step(50);
  shot("12_sconfitte_polvere");
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  int per = 0;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    else if (!strcmp(argv[i], "--lotte")) per = (i + 1 < argc && argv[i + 1][0] != '-') ? atoi(argv[++i]) : 1;
    else if (!strcmp(argv[i], "--traccia") && i + 1 < argc) g_trace = atoi(argv[++i]);
  }
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  open_game(save_dir("prove"));
  game_set_cards_enabled(g, false);
  game_init(g);
  if (boss_map() < 0) {
    printf("manca l'arena di Fobos e Deimos\n");
    return 1;
  }
  // (doctest must not see the options of the program)
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini") || !strcmp(argv[i], "--traccia")) { ++i; continue; }
    if (!strcmp(argv[i], "--lotte")) {
      if (i + 1 < argc && argv[i + 1][0] != '-') ++i;
      continue;
    }
    dargv[dargc++] = argv[i];
  }
  const int failed = run_tests(dargc, dargv);
  if (g_shots) pictures();
  if (per > 0) fights(per);
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

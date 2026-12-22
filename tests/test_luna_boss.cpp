// Tests of the Moon's boss, the worm of the craters (0.7, slice L2: see docs/pianeti/luna.md and the
// head of game/sim/worlds/luna_verme.cpp): its arena and its dens, every attack marked on the ground
// before it hurts (the ring of the rise, the circles of the stones, the lane of the slam, the circle of
// the eruption: whoever stays in the mark is hurt, whoever leaves it is not; no hit at all without a mark
// half a second old), under the ground nothing reaches it, lying after the slam it takes more, the phases
// at 2/3 and 1/3 with the fleas and the card choice, faster at every phase, never stuck nor out of its
// arena, beaten by 1, 2 and 4 bots, it beats a hero who stands still, the same fight twice. The game
// without a frontend (like test_boss) and a save in a temporary directory. The tests use the dens the
// arena has, never fixed coordinates.
//   make build/native/test_luna_boss && ./build/native/test_luna_boss [--immagini DIR] [--lotte [N]]
//                                                                  [--ritardo F] [--solo HEROES] [--traccia N]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
// --lotte: also whole fights with 4, 2 and 1 bots (N per group): how long, falls, hits taken, moves.
//   --ritardo F: the bots see the marks on the ground F frames late (like a person). --solo HEROES (for
//   example 01): only that fight, without the tests. --traccia N: one line every N frames.
#include "game/sim/game_int.h"
#include "game/sim/worlds/luna.h"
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

using namespace luna;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_luna_boss_XXXXXX";
static char buf[900];
static const char* g_shots;        // --immagini
static int g_trace;                // --traccia N
static const char* g_only;         // --solo HEROES

// The worm's numbers that the tests check (game/sim/worlds/luna_verme.cpp).
const float RING_R = 0.45f;        // the ring of the rise beyond its radius
const float MORE = 1.0f + PLANET_DMG_UP;                    // (1.0) the Moon is the second planet of the journey (diff_dmg)
const float RISE_HIT = 12.0f * MORE, STONE_HIT = 16.0f * MORE, SLAM_HIT = 30.0f * MORE, ERUPT_HIT = 26.0f * MORE;
const float LANE_HW = 1.2f, ERUPT_CIRCLE = 2.0f;

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_LUNA && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the worm remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The worm's arena with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_LUNA && g.L.boss == BOSS_VERME;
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

// Open ground around p: room for a hero there and all around within r (where whoever is thrown up
// lands on the ground, not on a block).
static bool open_ground(Vec3 p, float r) {
  if (!room(p)) return false;
  for (int k = 0; k < 12; ++k)
    for (float s = 0.5f; s <= r + 1e-3f; s += 0.5f)
      if (!room(p + dir_yaw(D_TWO_PI * (float)k / 12.0f) * s)) return false;
  return true;
}

// A spot `d` metres from c on open ground (within 3 m; with rim, only room for the hero: at the rim of
// a den), looking first towards the direction pref (radians) and then more and more to its sides; with
// room also `extra` metres further on (to walk away).
static bool spot(Vec3 c, float d, float pref, Vec3* out, float extra = 0.0f, float* yaw = 0, bool rim = false) {
  for (int k = 0; k < 128; ++k) {
    const float a = pref + ((k & 1) ? 1.0f : -1.0f) * (float)((k + 1) / 2) * (D_TWO_PI / 64.0f);
    const float dd = d + (k >= 64 ? 1.5f : 0.0f);         // (all around: a little farther)
    const Vec3 u = dir_yaw(a);
    bool ok = rim ? room(c + u * dd) : open_ground(c + u * dd, 3.0f);
    for (float s = dd; s <= dd + extra + 1e-3f && ok; s += 0.25f) ok = room(c + u * s);
    if (!ok) continue;
    d = dd;
    *out = c + u * d;
    if (yaw) *yaw = a;
    return true;
  }
  return false;
}

// The den nearest to the middle of the arena (the most room around it).
static int middle_den(void) {
  const ZoneDef& z = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
  int best = -1;
  float bd = 1e30f;
  for (int d = 0; d < g.L.ndens; ++d) {
    const float dd = dist2d(g.L.dens[d].c, c);
    if (dd < bd) { bd = dd; best = d; }
  }
  return best;
}

static const Marker* find_marker(int kind, Vec3 near, float within) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && dist2d(g.mk[i].pos, near) < within) return &g.mk[i];
  return 0;
}

static int count_fleas(void) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].type == MO_PULCE;
  return n;
}

// Hero i leaves the circles on the ground it stands in (away from their centres), like a bot.
static void dodge_circles(int i) {
  const Player& p = g.pl[i];
  float dx = 0.0f, dz = 0.0f;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_LOB) continue;
    const float d = dist2d(p.pos, m.pos);
    if (d > m.r + PL_R + 0.5f || d < 1e-3f) continue;
    dx += (p.pos.x - m.pos.x) / d;
    dz += (p.pos.z - m.pos.z) / d;
  }
  pad_to(i, dx, dz);
}

// --- fights: whole games with the bots ------------------------------------------------------------

struct Fight {
  bool won;
  int frames, deaths, wipes, restarts, hits;
  int acts[WA_COUNT];
  int hit_by[WA_COUNT + 2];       // hits taken during each move (WA_COUNT: none of them, +1: the fleas)
  int out_frames;                 // frames out of the ground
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
  int prev = WA_NONE, prev_t = 0;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && (b.act != prev || b.act_t < prev_t) && b.act != WA_NONE) r.acts[b.act]++;
    prev = b.alive ? b.act : WA_NONE;
    prev_t = b.act_t;
    if (b.alive && !b.under) r.out_frames++;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f) {
        r.hits++;
        bool flea = false;
        for (int k = 0; k < MAX_MONSTERS; ++k) flea |= g.mo[k].alive && dist2d(g.mo[k].pos, g.pl[i].pos) < 1.2f;
        r.hit_by[flea ? WA_COUNT + 1 : (b.act >= 0 && b.act < WA_COUNT ? b.act : WA_COUNT)]++;
      }
      hp[i] = g.pl[i].hp;
    }
    if (g_trace > 0 && f % g_trace == 0 && b.alive) {
      printf("    f%5d verme %5.1f %5.1f vita %4.0f az %d/%3d sotto %d tana %d fase %d bers %d |", f, (double)b.pos.x, (double)b.pos.z, (double)b.hp,
             b.act, b.act_t, b.under, b.den, b.stage + 1, b.target);
      for (int i = 0; i < n; ++i)
        printf(" G%d %5.1f %5.1f v %3.0f%s", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, (double)g.pl[i].hp, g.pl[i].alive ? "" : "x");
      printf(" mostri %d\n", count_monsters(g));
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
  printf("  %d giocatori (%s), prova %d: %s in %d fotogrammi (%.1f minuti, fuori %.0f%%), cadute %d, zone rifatte %d, mappe da capo %d,"
         " colpi presi %d (uscita %d, sassi %d+%d, schianto %d, eruzione %d, pulci %d); uscite %d, raffiche %d, schianti %d, cacce %d,"
         " eruzioni %d, ruggiti %d%s\n",
         n, chars, k + 1, r.won ? "battuto" : "NON battuto", r.frames, (double)r.frames / 3600.0,
         100.0 * (double)r.out_frames / (double)(r.frames > 0 ? r.frames : 1), r.deaths, r.wipes, r.restarts, r.hits, r.hit_by[WA_RISE],
         r.hit_by[WA_VOLLEY], r.hit_by[WA_COUNT], r.hit_by[WA_SLAM], r.hit_by[WA_ERUPT], r.hit_by[WA_COUNT + 1], r.acts[WA_RISE],
         r.acts[WA_VOLLEY], r.acts[WA_SLAM], r.acts[WA_CHASE], r.acts[WA_ERUPT], r.acts[WA_ROAR], r.won ? "" : " (limite)");
  fflush(stdout);
}

static void fights(int per, int lag) {
  printf("lotte con i giocatori automatici (ritardo %d fotogrammi sui segni a terra)\n", lag);
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 20000 }, { 2, "01", 30000 }, { 2, "23", 30000 }, { 2, "03", 30000 },
                             { 1, "0", 40000 }, { 1, "1", 40000 }, { 1, "2", 40000 }, { 1, "3", 40000 } };
  bot_set_lag(g, lag);
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    if (g_only && strcmp(g_only, gr.chars)) continue;
    for (int k = 0; k < per; ++k) {
      open_game(save_dir("lotte"));
      print_fight(gr.n, gr.chars, k, fight(gr.n, gr.chars, gr.limit, 17 * k));
    }
  }
  bot_set_lag(g, 0);
  game_set_cards_enabled(g, false);
}

// --- tests -----------------------------------------------------------------------------------------

TEST_CASE("1) l'arena del verme: le tane e il verme sotto una di esse") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  bool dens = g.L.ndens >= 2;
  for (int d = 0; d < g.L.ndens; ++d) dens &= g.L.dens[d].n >= 1 && g.L.dens[d].n <= LV_MAX_DEN_CELLS && g.L.dens[d].r > 0.4f;
  const bool at_den = b.den >= 0 && b.den < g.L.ndens && dist2d(b.pos, g.L.dens[b.den].c) < 0.01f;
  snprintf(buf, sizeof(buf), "arena caricata (%d), %d tane; il verme: vivo %d, sotto terra %d, nella tana %d, vita %.0f", in, g.L.ndens,
           b.alive, b.under, b.den, (double)b.hp);
  EXPECT(in && dens && b.alive && b.type == BOSS_VERME && b.under && at_den && b.hp > 0.0f, buf);
  // It waits a moment, then a den trembles and it comes out.
  int out = -1, rise = -1;
  for (int f = 0; f < 400 && out < 0; ++f) {
    step();
    if (rise < 0 && g.boss.act == WA_RISE) rise = f;
    if (!g.boss.under) out = f;
  }
  snprintf(buf, sizeof(buf), "la tana trema al fotogramma %d, il verme esce al %d", rise, out);
  EXPECT(rise >= 60 && out - rise >= 58 && out - rise <= 62, buf);
}

TEST_CASE("2) uscita: la tana trema e fuma un secondo con l'anello rosso; chi resta sull'orlo e' colpito e spinto via, chi se ne va no") {
  arena(2, "01");
  const int d = middle_den();
  const Vec3 c = g.L.dens[d].c;
  Vec3 a, e;
  float ya = 0.0f, ye = 0.0f;
  const bool ok = spot(c, 1.55f, 0.0f, &a, 1.0f, &ya, true) && spot(c, 1.55f, ya + D_PI, &e, 2.5f, &ye, true);
  put(0, a);
  put(1, e);
  g.boss.den = d;
  const bool forced = boss_force_act(g, WA_RISE);
  const Marker* ring = find_marker(MK_LOB, c, 0.05f);
  const bool marked = ring && fabsf(ring->r - (BOSSES[BOSS_VERME].r + RING_R)) < 0.01f && ring->life == g.boss.wind + 1 && g.boss.under;
  snprintf(buf, sizeof(buf), "posti sull'orlo (%d), comincia l'uscita (%d): anello rosso di %.2f m attorno alla tana per %d fotogrammi", ok, forced,
           ring ? (double)ring->r : 0.0, ring ? ring->life : 0);
  EXPECT(ok && forced && marked && g.boss.wind == 60, buf);   // (the ring lasts until the frame it comes out: wind + 1)
  const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
  int out = -1;
  float d0 = 0.0f;
  for (int f = 0; f < 120 && out < 0; ++f) {
    if (f == 20) pad_to(1, e.x - c.x, e.z - c.z);     // the second one sees the den tremble and walks away
    step();
    if (!g.boss.under) {
      out = f + 1;
      d0 = dist2d(g.pl[0].pos, c);
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  step(20);
  snprintf(buf, sizeof(buf), "esce dopo %d fotogrammi: sull'orlo %.0f di danni (spinto da %.1f a %.1f m), chi si e' allontanato %.0f", out,
           (double)(h0 - g.pl[0].hp), (double)d0, (double)dist2d(g.pl[0].pos, c), (double)(h1 - g.pl[1].hp));
  EXPECT(out == 60 && fabsf(h0 - g.pl[0].hp - RISE_HIT) < 0.01f && dist2d(g.pl[0].pos, c) > d0 + 0.5f && g.pl[1].hp == h1, buf);
}

// The stones thrown in a volley: their circles and when they land.
struct Stones {
  int n, marked, min_flight, first_at;
};

static Stones watch_volley(int frames, int dodger) {
  Stones s;
  memset(&s, 0, sizeof(s));
  s.min_flight = 1 << 30;
  s.first_at = -1;
  int born[MAX_SHOTS];
  bool was[MAX_SHOTS];
  for (int i = 0; i < MAX_SHOTS; ++i) {
    born[i] = -1;
    was[i] = g.sh[i].alive;
  }
  for (int f = 0; f < frames; ++f) {
    if (dodger >= 0) dodge_circles(dodger);
    step();
    for (int i = 0; i < MAX_SHOTS; ++i) {
      const Shot& sh = g.sh[i];
      const bool now = sh.alive && sh.kind == SK_STONE && sh.owner == -2;
      if (now && !was[i]) {
        s.n++;
        born[i] = f;
        if (s.first_at < 0) s.first_at = f + 1;
        const Marker* m = find_marker(MK_LOB, sh.dest, 0.05f);
        if (m && fabsf(m->r - sh.r) < 0.01f && m->t <= 1) s.marked++;
      }
      if (!now && was[i] && born[i] >= 0) {
        s.min_flight = fminf(s.min_flight, f - born[i]);
        born[i] = -1;
      }
      was[i] = now;
    }
  }
  return s;
}

TEST_CASE("3) raffica: ogni sasso col suo cerchio rosso quasi due secondi prima; chi sta fermo e' colpito, chi esce dai cerchi no; 3, 5, 7 sassi") {
  int n[3] = { 0, 0, 0 }, wind[3] = { 0, 0, 0 };
  bool marks = true;
  int flight = 1 << 30;
  float still = 0.0f, dodged[3] = { 0, 0, 0 };
  for (int st = 0; st < 3; ++st)
    for (int run = 0; run < 2; ++run) {
      arena(1, "0");
      const int d = middle_den();
      Vec3 p;
      spot(g.L.dens[d].c, 7.0f, 0.0f, &p, 2.0f);
      put(0, p);
      g.boss.den = d;
      g.boss.stage = st;
      g.boss.target = 0;
      boss_force_act(g, WA_VOLLEY);
      const float h0 = g.pl[0].hp;
      const Stones s = watch_volley(420, run ? 0 : -1);
      if (run == 0) {
        n[st] = s.n;
        wind[st] = s.first_at;
        marks &= s.marked == s.n;
        flight = s.min_flight < flight ? s.min_flight : flight;
        if (st == 0) still = h0 - g.pl[0].hp;
      } else {
        dodged[st] = h0 - g.pl[0].hp;
      }
    }
  snprintf(buf, sizeof(buf), "sassi per fase %d, %d, %d (il primo dopo %d, %d, %d fotogrammi), ognuno col cerchio rosso dove cade (%s), in volo almeno %d"
           " fotogrammi", n[0], n[1], n[2], wind[0], wind[1], wind[2], marks ? "si" : "NO", flight);
  EXPECT(n[0] == 3 && n[1] == 5 && n[2] == 7 && wind[2] < wind[0] && marks && flight >= 100, buf);
  snprintf(buf, sizeof(buf), "fermo nei cerchi: %.0f di danni; uscendo dai cerchi: %.0f, %.0f, %.0f", (double)still, (double)dodged[0], (double)dodged[1],
           (double)dodged[2]);
  EXPECT(still >= 2.0f * STONE_HIT - 0.01f && dodged[0] == 0.0f && dodged[1] == 0.0f && dodged[2] == 0.0f, buf);
}

TEST_CASE("4) schianto: la corsia segnata prima; chi ci resta prende 30 e vola di lato, chi esce no; a terra prende il 50% in piu', poi torna") {
  for (int dodge = 0; dodge < 2; ++dodge) {
    arena(1, "1");
    const int d = middle_den();
    const Vec3 c = g.L.dens[d].c;
    g.boss.den = d;
    bool forced = false;
    Vec3 p = c;
    float yaw = 0.0f;
    for (int k = 0; k < 16 && !forced; ++k) {      // a hero 5 m away with a free lane and room at the side
      const float a = D_TWO_PI * (float)k / 16.0f;
      const Vec3 q = c + dir_yaw(a) * 5.0f, side = dir_yaw(a + D_HALF_PI);
      if (!room(q) || !room(q + side * 1.2f) || !room(q + side * 2.4f)) continue;
      put(0, q);
      g.boss.target = 0;
      g.boss.target_t = 0;
      forced = boss_force_act(g, WA_SLAM);
      p = q;
      yaw = a;
    }
    const Boss& b = g.boss;
    const Marker* m = find_marker(MK_LANE, c, 0.05f);
    const float h0 = g.pl[0].hp;
    if (!dodge) {
      snprintf(buf, sizeof(buf), "corsia rossa dalla tana verso l'eroe: larga %.1f m, lunga %.1f m, il colpo dopo %d fotogrammi", m ? (double)(2.0f * m->r) : 0.0,
               m ? (double)m->len : 0.0, b.end_t);
      EXPECT(forced && m && fabsf(d_wrap_pi(m->yaw - yaw)) < 0.01f && fabsf(m->r - LANE_HW) < 0.01f && m->fire_at == b.end_t && b.end_t >= 60 &&
                 b.lane >= 5.0f && b.lane <= 8.0f,
             buf);
    }
    if (dodge) {
      const Vec3 side = dir_yaw(yaw + D_HALF_PI);
      for (int f = 0; f < 12; ++f) step();            // the lane appears: after a moment, sideways out of it
      pad_to(0, side.x, side.z);
      step(24);
      memset(g_pads, 0, sizeof(g_pads));
    }
    for (int f = 0; f < 200 && b.act_t < b.end_t + 1; ++f) step();
    const Vec3 dl = dir_yaw(yaw);
    const float lat = fabsf((g.pl[0].pos.x - c.x) * dl.z - (g.pl[0].pos.z - c.z) * dl.x);
    step(15);
    const float lat2 = fabsf((g.pl[0].pos.x - c.x) * dl.z - (g.pl[0].pos.z - c.z) * dl.x);
    if (!dodge) {
      snprintf(buf, sizeof(buf), "restando nella corsia: %.0f di danni, spinto di lato a %.1f m dalla linea (prima %.1f)", (double)(h0 - g.pl[0].hp), (double)lat2,
               (double)dist2d(p, c + dl * ((p.x - c.x) * dl.x + (p.z - c.z) * dl.z)));
      EXPECT(fabsf(h0 - g.pl[0].hp - SLAM_HIT) < 0.01f && lat2 > LANE_HW + PL_R, buf);
      // Lying with its head at the end of the lane: the hits deal 50% more; then back into its den.
      const float head = dist2d(b.pos, c), hp0 = b.hp;
      damage_boss(g, 100.0f, 0, false);
      const float lying = hp0 - b.hp;
      int back = 0;
      for (; back < 400 && b.act == WA_SLAM && b.act_t < b.end_t + b.cd; ++back) step();
      const float hp1 = b.hp;
      step(4);
      damage_boss(g, 100.0f, 0, false);
      const float pulling = hp1 - b.hp;
      for (int f = 0; f < 200 && b.act == WA_SLAM; ++f) step();
      snprintf(buf, sizeof(buf), "a terra con la testa a %.1f m dalla tana (in fondo alla corsia): 100 ne tolgono %.0f per %d fotogrammi, poi %.0f; "
               "torna nella tana (%.2f m)", (double)head, (double)lying, back, (double)pulling, (double)dist2d(b.pos, c));
      EXPECT(fabsf(head - b.lane) < 0.01f && fabsf(lying - 150.0f) < 0.01f && back >= 85 && fabsf(pulling - 100.0f) < 0.01f && dist2d(b.pos, c) < 0.01f, buf);
    } else {
      snprintf(buf, sizeof(buf), "uscito di lato (a %.1f m dalla linea al colpo): %.0f di danni", (double)lat, (double)(h0 - g.pl[0].hp));
      EXPECT(g.pl[0].hp == h0 && lat > LANE_HW + PL_R, buf);
    }
  }
  // In every phase the lane is there at least 0.6 s before the blow.
  int ends[3];
  for (int st = 0; st < 3; ++st) {
    arena(1, "1");
    g.boss.den = middle_den();
    g.boss.stage = st;
    const Vec3 c = g.L.dens[g.boss.den].c;
    ends[st] = 0;
    for (int k = 0; k < 16; ++k) {
      Vec3 q = c + dir_yaw(D_TWO_PI * (float)k / 16.0f) * 5.0f;
      if (!room(q)) continue;
      put(0, q);
      g.boss.target = 0;
      if (boss_force_act(g, WA_SLAM)) {
        ends[st] = g.boss.end_t;
        break;
      }
    }
  }
  snprintf(buf, sizeof(buf), "corsia segnata per %d, %d, %d fotogrammi prima del colpo nelle tre fasi", ends[0], ends[1], ends[2]);
  EXPECT(ends[0] > ends[1] && ends[1] > ends[2] && ends[2] >= 36, buf);
}

TEST_CASE("5) caccia ed eruzione: il cumulo arriva sotto l'eroe, il cerchio di 2 m si riempie in 0,6 s; fermo: colpito e lanciato; chi scappa o salta no") {
  // The hunt from a den: the mound runs under the hero who stands still, then the circle and the eruption.
  arena(1, "0");
  const int d = middle_den();
  const Vec3 c = g.L.dens[d].c;
  Vec3 p;
  spot(c, 6.0f, 0.0f, &p, 1.0f);
  put(0, p);
  g.boss.den = d;
  g.boss.pos = c;                                      // out of its den, it dives there
  g.boss.target = 0;
  boss_force_act(g, WA_DIVE);
  const float h0 = g.pl[0].hp;
  int under = -1, circle = -1, erupt = -1;
  bool hit_under = false;
  Vec3 at = v3(0, 0, 0);
  for (int f = 0; f < 600 && erupt < 0; ++f) {
    step();
    if (under < 0 && g.boss.under) under = f;
    if (g.boss.under && g.boss.act == WA_CHASE && g.boss.act_t == 10) {
      const float hp = g.boss.hp;
      damage_boss(g, 100.0f, 0, false);
      explode(g, g.boss.pos, 2.0f, 100.0f, 0, 0.0f, false);
      hit_under |= g.boss.hp != hp;
    }
    if (circle < 0 && g.boss.act == WA_ERUPT) {
      circle = f;
      const Marker* m = find_marker(MK_LOB, g.boss.aim, 0.05f);
      if (m && fabsf(m->r - ERUPT_CIRCLE) < 0.01f) at = m->pos;
    }
    if (erupt < 0 && circle >= 0 && !g.boss.under) erupt = f;
  }
  const float dmg = h0 - g.pl[0].hp;
  float top = 0.0f;
  for (int f = 0; f < 40; ++f) {
    step();
    top = fmaxf(top, g.pl[0].pos.y);
  }
  snprintf(buf, sizeof(buf), "sotto terra al %d (i colpi non lo toccano: %s), cerchio di 2 m al %d a %.1f m dall'eroe, eruzione %d fotogrammi dopo: "
           "%.0f di danni, lanciato a %.1f m", under, hit_under ? "NO" : "si", circle, (double)dist2d(at, p), erupt - circle, (double)dmg, (double)top);
  EXPECT(under > 0 && !hit_under && circle - under >= 45 && dist2d(at, p) < 1.0f && erupt - circle == 36 && fabsf(dmg - ERUPT_HIT) < 0.01f &&
             top > 1.5f,
         buf);
  // The same circle under a hero who runs out of it, or jumps, as soon as it appears: nothing.
  for (int how = 0; how < 2; ++how) {
    arena(1, "0");
    float yaw = 0.0f;
    spot(g.L.dens[middle_den()].c, 6.0f, 0.0f, &p, 3.0f, &yaw);
    put(0, p);
    g.boss.target = 0;
    boss_force_act(g, WA_ERUPT);
    const Marker* m = find_marker(MK_LOB, g.boss.aim, 0.05f);
    const float h1 = g.pl[0].hp;
    float air = 0.0f;
    for (int f = 0; f < 60; ++f) {
      if (how == 0 && f == 3) pad_to(0, d_sin(yaw), d_cos(yaw));
      if (how == 1) g_pads[0].btn = (uint16_t)(f >= 12 && f < 40 ? 1u << PAD_R2 : 0u);
      step();
      if (f == 35) air = g.pl[0].pos.y;
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s appena compare il cerchio (%.1f m sotto di lui): %.0f di danni (all'eruzione a %.1f m d'altezza)",
             how ? "salta" : "scappa", m ? (double)m->r : 0.0, (double)(h1 - g.pl[0].hp), (double)air);
    EXPECT(m && g.pl[0].hp == h1 && g.boss.act == WA_ERUPT && !g.boss.under, buf);
  }
}

TEST_CASE("6) sotto terra niente lo raggiunge; fuori si', mentre ruggisce prende un quarto") {
  arena(1, "0");
  const float hp = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  explode(g, g.boss.pos, 3.0f, 100.0f, 0, 5.0f, true);
  // A shot of the hero right through it.
  put(0, g.boss.pos + v3(0.0f, 0.0f, 3.0f));
  g_pads[0].ry = -0.9f;
  g_pads[0].btn = (uint16_t)(1u << PAD_R);
  step(40);
  memset(g_pads, 0, sizeof(g_pads));
  const bool under = g.boss.under && g.boss.hp == hp;
  g.boss.den = middle_den();
  boss_force_act(g, WA_VOLLEY);
  const float h1 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  const float out = h1 - g.boss.hp;
  boss_force_act(g, WA_ROAR);
  const float h2 = g.boss.hp;
  damage_boss(g, 100.0f, 0, false);
  const float roar = h2 - g.boss.hp;
  snprintf(buf, sizeof(buf), "sotto terra (colpi, esplosione, spari): vita %s; fuori 100 ne tolgono %.0f, mentre ruggisce %.0f", under ? "uguale" : "CAMBIATA",
           (double)out, (double)roar);
  EXPECT(under && fabsf(out - 100.0f) < 0.01f && fabsf(roar - 25.0f) < 0.01f, buf);
}

// Is the point p (a hero before the step) inside the mark m (a circle, or a lane), give or take tol?
static bool in_mark(const Marker& m, Vec3 p, float tol) {
  if (m.kind == MK_LOB) return dist2d(p, m.pos) <= m.r + tol;
  const Vec3 d = dir_yaw(m.yaw);
  const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * d.x + vz * d.z, lat = vx * d.z - vz * d.x;
  return along >= -tol && along <= m.len + tol && fabsf(lat) <= m.r + tol;
}

TEST_CASE("7) nessun colpo del verme senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  Vec3 a, b2;
  const int d = middle_den();
  spot(g.L.dens[d].c, 5.0f, 0.0f, &a);
  spot(g.L.dens[d].c, 9.0f, D_PI, &b2);
  put(0, a);
  put(1, b2);
  static Marker before[MAX_MARKERS];
  Vec3 at[MAX_PLAYERS];
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, by_kind[2] = { 0, 0 }, frames = 9000;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    if (f == frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.6f);
    if (f == 2 * frames / 3) g.boss.hp = fminf(g.boss.hp, g.boss.hp_max * 0.3f);
    monsters_clear(g);                                 // only the worm: the fleas have their own marks (their tests)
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
        if (!m.alive || (m.kind != MK_LOB && m.kind != MK_LANE) || m.t < 30) continue;
        if (in_mark(m, at[i], PL_R + 0.3f)) {
          marked = true;
          by_kind[m.kind == MK_LANE ? 1 : 0]++;
        }
      }
      if (!marked) {
        bad++;
        snprintf(why, sizeof(why), " (G%d al fotogramma %d, verme: azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: nei cerchi %d, nelle corsie %d, senza segno da mezzo secondo %d%s", hits, frames, by_kind[0], by_kind[1],
           bad, why);
  EXPECT(hits >= 15 && by_kind[0] > 0 && by_kind[1] > 0 && bad == 0, buf);
  memset(g_pads, 0, sizeof(g_pads));
}

// What the worm does in a stretch of frames (heroes kept alive, standing still): the windups of the
// rises, the attacks at every den, the stones of the volleys, the eruptions before every rise, the
// fastest mound.
struct Cycle {
  int rise_wind, attacks_max, stones_max, erupts_max, rises;
  float mound;
};

static Cycle watch_cycle(int frames) {
  Cycle c;
  memset(&c, 0, sizeof(c));
  int attacks = 0, stones = 0, erupts = 0, prev = g.boss.act, prev_t = g.boss.act_t;
  for (int f = 0; f < frames; ++f) {
    keep_alive();
    const Vec3 p0 = g.boss.pos;
    const int was = g.boss.act;
    const int left = g.boss.shots;
    step();
    const Boss& b = g.boss;
    if (b.act == WA_CHASE && was == WA_CHASE) c.mound = fmaxf(c.mound, dist2d(p0, b.pos) / DT);
    if (b.act != prev || b.act_t < prev_t) {           // a new move (also the same one again)
      if (b.act == WA_RISE) {
        c.rise_wind = b.wind;
        c.rises++;
        c.erupts_max = erupts > c.erupts_max ? erupts : c.erupts_max;
        erupts = 0;
        attacks = 0;
      }
      if (b.act == WA_VOLLEY || b.act == WA_SLAM) attacks++;
      if (b.act == WA_ERUPT) erupts++;
      if (prev == WA_VOLLEY || b.act == WA_VOLLEY) stones = 0;
      c.attacks_max = attacks > c.attacks_max ? attacks : c.attacks_max;
    }
    if (b.act == WA_VOLLEY && b.shots < left) stones += left - b.shots;
    c.stones_max = stones > c.stones_max ? stones : c.stones_max;
    prev = b.act;
    prev_t = b.act_t;
  }
  return c;
}

TEST_CASE("8) a 2/3 e a 1/3 ruggisce, chiama le pulci dalle tane e va piu' veloce: piu' sassi, due attacchi per tana, poi due cacce") {
  arena(2, "01");
  Boss& b = g.boss;
  for (int f = 0; f < 600 && (b.under || b.act == WA_RISE); ++f) step();
  const int act = b.act;
  b.hp = b.hp_max * 0.66f;
  int roar = -1;
  for (int f = 0; f < 900 && roar < 0; ++f) {
    keep_alive();
    step();
    if (b.act == WA_ROAR) roar = f;
  }
  const bool waited = act != WA_ROAR && roar > 0;
  const bool msg1 = !strcmp(g.msg, "SI ARRABBIA!") && b.stage == 1;
  step(31);
  int at_dens = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].type == MO_PULCE)
      for (int d = 0; d < g.L.ndens; ++d) at_dens += dist2d(g.mo[k].pos, g.L.dens[d].c) < 1.0f;
  const int fleas1 = count_fleas();
  snprintf(buf, sizeof(buf), "a 2/3 finisce la sua mossa e ruggisce (%d fotogrammi dopo), \"%s\", fase %d; le pulci: %d, %d alle tane", roar, g.msg, b.stage + 1,
           fleas1, at_dens);
  EXPECT(waited && msg1 && fleas1 == 3 && at_dens == 3, buf);
  for (int f = 0; f < 200 && b.act == WA_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && b.stage < 2; ++f) {
    keep_alive();
    step();
  }
  const bool msg2 = !strcmp(g.msg, "È FURIOSO!");
  step(40);
  const int fleas2 = count_fleas(), mons = count_monsters(g);
  snprintf(buf, sizeof(buf), "a 1/3: \"%s\", fase %d; pulci in campo %d (%d nuove), mostri %d (al massimo 8)", g.msg, b.stage + 1, fleas2, fleas2 - fleas1, mons);
  EXPECT(msg2 && b.stage == 2 && fleas2 - fleas1 == 4 && mons <= 8, buf);
  // Each phase faster than the one before: the same stretch of fight in the three phases.
  Cycle c[3];
  for (int st = 0; st < 3; ++st) {
    arena(2, "01");
    g.boss.stage = st;
    g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.5f : 0.2f));
    c[st] = watch_cycle(3600);
  }
  snprintf(buf, sizeof(buf), "fasi 1, 2, 3: la tana trema %d, %d, %d fotogrammi; attacchi per tana %d, %d, %d; sassi per raffica %d, %d, %d; eruzioni prima "
           "di tornare %d, %d, %d; il cumulo a %.1f, %.1f, %.1f m/s", c[0].rise_wind, c[1].rise_wind, c[2].rise_wind, c[0].attacks_max, c[1].attacks_max,
           c[2].attacks_max, c[0].stones_max, c[1].stones_max, c[2].stones_max, c[0].erupts_max, c[1].erupts_max, c[2].erupts_max, (double)c[0].mound,
           (double)c[1].mound, (double)c[2].mound);
  EXPECT(c[0].rise_wind == 60 && c[1].rise_wind < 60 && c[2].rise_wind < c[1].rise_wind && c[0].attacks_max == 1 && c[1].attacks_max == 2 &&
             c[2].attacks_max == 2 && c[0].stones_max == 3 && c[1].stones_max == 5 && c[2].stones_max == 7 && c[0].erupts_max == 1 &&
             c[1].erupts_max == 1 && c[2].erupts_max == 2 && c[0].mound < c[1].mound && c[1].mound < c[2].mound && c[0].mound > 4.8f,
         buf);
}

// Card choice open: everyone takes the card under the cursor (A on alternate frames, as a person presses
// it), until the game starts again.
static bool choose_cards(void) {
  for (int k = 0; k < 2000 && g.cards_open; ++k) {
    for (int i = 0; i < MAX_PLAYERS; ++i) g_pads[i].btn = (k & 1) ? (uint16_t)(1u << PAD_A) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return !g.cards_open;
}

static int ncards(int i) { return __builtin_popcountll(g.pl[i].cards); }

// The arena (no choice at the start of the map), then with the cards on; the worm out of its den.
static void arena_cards(int n, const char* chars) {
  game_set_cards_enabled(g, false);
  arena(n, chars);
  game_set_cards_enabled(g, true);
  g.boss.den = middle_den();
  boss_force_act(g, WA_VOLLEY);
}

TEST_CASE("9) carte come col gladiatore: a 2/3 e a 1/3, prima la scelta e poi il ruggito; due terzi in una volta, due scelte e un ruggito") {
  arena_cards(2, "01");
  Boss& b = g.boss;
  b.hp = b.hp_max * 0.66f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  bool ok = g.cards_open && g.offer[0].on && g.offer[1].on && b.stage == 0 && b.act != WA_ROAR && g.boss_thirds == 1;
  EXPECT(ok, "a 2/3, finita la raffica: prima la scelta delle carte per tutti, il verme aspetta");
  ok = choose_cards() && ncards(0) == 1 && ncards(1) == 1;
  step();
  snprintf(buf, sizeof(buf), "scelte le carte (G1 %d, G2 %d): ruggisce adesso, fase %d, \"%s\"", ncards(0), ncards(1), b.stage + 1, g.msg);
  EXPECT(ok && b.stage == 1 && b.act == WA_ROAR && !strcmp(g.msg, "SI ARRABBIA!"), buf);
  for (int f = 0; f < 200 && b.act == WA_ROAR; ++f) step();
  b.hp = b.hp_max * 0.32f;
  for (int f = 0; f < 1500 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  ok = g.cards_open && b.stage == 1 && g.boss_thirds == 2;
  ok &= choose_cards();
  step();
  snprintf(buf, sizeof(buf), "a 1/3: di nuovo le carte (G1 %d, G2 %d), poi \"%s\"", ncards(0), ncards(1), g.msg);
  EXPECT(ok && ncards(0) == 2 && ncards(1) == 2 && b.stage == 2 && b.act == WA_ROAR && !strcmp(g.msg, "È FURIOSO!"), buf);
  // Two thirds lost in one go: two choices in a row, one roar.
  arena_cards(1, "0");
  const unsigned seq = g.cards_seq;
  g.boss.hp = g.boss.hp_max * 0.3f;
  for (int f = 0; f < 900 && !g.cards_open; ++f) {
    keep_alive();
    step();
  }
  ok = g.cards_open && choose_cards();
  for (int f = 0; f < 10 && g.boss.act != WA_ROAR; ++f) {
    if (g.cards_open) ok &= choose_cards();
    step();
  }
  snprintf(buf, sizeof(buf), "da 1 a meno di 1/3 in una volta: due scelte di fila (%u, carte %d), poi un ruggito solo (fase %d)", g.cards_seq - seq, ncards(0),
           g.boss.stage + 1);
  EXPECT(ok && g.cards_seq - seq == 2 && ncards(0) == 2 && g.boss.stage == 2 && g.boss.act == WA_ROAR && !strcmp(g.msg, "È FURIOSO!"), buf);
  game_set_cards_enabled(g, false);
}

TEST_CASE("10) 20000 fotogrammi con due eroi che corrono nell'arena: mai bloccato, mai dentro un ostacolo ne' fuori dall'arena") {
  const int n = 20000;
  arena(2, "01");
  const ZoneDef& z = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
  const float R = 7.0f, w = 4.0f / R, r = BOSSES[BOSS_VERME].r;
  int acts[WA_COUNT] = { 0 }, inside = 0, outside = 0, prev = WA_NONE, longest = 0, under_run = 0, under_max = 0, bad_act = -1, bad_t = 0;
  int overlap = 0;                         // a slam or a dive begun with its stones still in the air
  int jump[MAX_PLAYERS] = { 0 };
  Vec3 last_p[MAX_PLAYERS], bad_at = v3(0, 0, 0);
  for (int i = 0; i < MAX_PLAYERS; ++i) last_p[i] = g.pl[i].pos;
  for (int f = 0; f < n; ++f) {
    if (f == n * 3 / 10) g.boss.hp = g.boss.hp_max * 0.6f;      // the phases and the fleas, halfway
    if (f == n * 6 / 10) g.boss.hp = g.boss.hp_max * 0.3f;
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {
      Player& p = g.pl[i];
      p.invuln = 2;
      if (!p.alive) continue;
      const float a = w * (float)f * DT + D_PI * (float)i + 0.5f;
      pad_to(i, c.x + R * d_sin(a) - p.pos.x, c.z + R * d_cos(a) - p.pos.z);
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;    // stuck against something: jump
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    step();
    const Boss& b = g.boss;
    if (!b.alive) break;
    if (b.act != prev && b.act != WA_NONE) acts[b.act]++;
    if ((b.act == WA_SLAM || b.act == WA_DIVE) && b.act_t == 0)
      for (int i = 0; i < MAX_SHOTS; ++i) overlap += g.sh[i].alive && g.sh[i].kind == SK_STONE && g.sh[i].owner == -2;
    prev = b.act;
    if (b.act != WA_NONE && b.act_t > longest) longest = b.act_t;
    under_run = b.under ? under_run + 1 : 0;
    under_max = under_run > under_max ? under_run : under_max;
    if (level_zone_at(&g.L, b.pos.x, b.pos.z) != g.zone) outside++;
    const bool in_den = b.den >= 0 && dist2d(b.pos, g.L.dens[b.den].c) < 0.3f;
    bool tunnel = false;                    // leaving the den it dived into: over the den, never in a wall
    for (int k = 0; k < g.L.ndens; ++k)
      tunnel |= dist2d(b.pos, g.L.dens[k].c) < g.L.dens[k].r + 0.9f && level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, 0.55f, PL_STEP, BODY_FLY);
    bool ok;
    if (b.under) ok = in_den || tunnel || level_fits(&g.L, g.zone, b.pos.x, b.pos.z, 0.55f);         // the mound
    else if (in_den) ok = true;                                                                       // out of its den
    else if (b.act == WA_SLAM) ok = level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, r - 0.05f, PL_STEP, BODY_FLY);   // its head, lying
    else ok = level_fits(&g.L, g.zone, b.pos.x, b.pos.z, r - 0.05f);                                  // out where it erupted
    if (!ok) {
      inside++;
      bad_at = b.pos;
      bad_act = b.act;
      bad_t = b.act_t;
    }
  }
  snprintf(buf, sizeof(buf), "dentro un ostacolo %d volte (%.1f %.1f, azione %d al %d), fuori dall'arena %d; la mossa piu' lunga %d fotogrammi, sotto terra"
           " al massimo %d di fila", inside, (double)bad_at.x, (double)bad_at.z, bad_act, bad_t, outside, longest, under_max);
  EXPECT(inside == 0 && outside == 0 && longest < 600 && under_max < 720, buf);
  snprintf(buf, sizeof(buf), "schianti e tuffi cominciati con i suoi sassi ancora in aria: %d (una cosa che fa male alla volta)", overlap);
  EXPECT(overlap == 0, buf);
  snprintf(buf, sizeof(buf), "mosse: uscite %d, raffiche %d, schianti %d, tuffi %d, cacce %d, eruzioni %d, ritorni %d, ruggiti %d", acts[WA_RISE], acts[WA_VOLLEY],
           acts[WA_SLAM], acts[WA_DIVE], acts[WA_CHASE], acts[WA_ERUPT], acts[WA_BACK], acts[WA_ROAR]);
  EXPECT(acts[WA_RISE] > 20 && acts[WA_VOLLEY] > 5 && acts[WA_SLAM] > 5 && acts[WA_CHASE] > 20 && acts[WA_ERUPT] > 20 && acts[WA_BACK] > 20 &&
             acts[WA_ROAR] == 2,
         buf);
  memset(g_pads, 0, sizeof(g_pads));
}

TEST_CASE("11) i giocatori automatici lo battono: in 4, in 2 e da soli, in un tempo giusto") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 4 * 3600 }, { 2, "01", 5 * 3600 }, { 1, "0", 6 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit, 0);
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %.1f minuti (al massimo %d), fuori %.0f%% del tempo, colpi presi %d, cadute %d", gr.n,
             gr.chars, r.won ? "battuto" : "NON battuto", (double)r.frames / 3600.0, gr.limit / 3600, 100.0 * (double)r.out_frames / (double)r.frames, r.hits,
             r.deaths);
    EXPECT(r.won && r.restarts == 0 && r.acts[WA_ROAR] == 2 && r.acts[WA_SLAM] > 0 && r.acts[WA_VOLLEY] > 0 && r.acts[WA_ERUPT] > 0, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("12) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  int f = 0;
  for (; f < 5 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 3 * 3600, buf);
}

TEST_CASE("13) la stessa lotta due volte, fotogramma per fotogramma") {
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

// Three heroes around the den in the middle of the arena, invulnerable; the worm under that den.
static Vec3 scene(void) {
  arena(3, "012");
  const int d = middle_den();
  const Vec3 c = g.L.dens[d].c;
  static const float A[3] = { 0.3f, 2.2f, -2.0f }, R[3] = { 6.0f, 7.5f, 8.0f };
  for (int i = 0; i < 3; ++i) {
    Vec3 p;
    if (spot(c, R[i], A[i], &p)) put(i, p);
    g.pl[i].invuln = 100000;
    g.pl[i].yaw = yaw_of(c.x - g.pl[i].pos.x, c.z - g.pl[i].pos.z);
  }
  g.boss.den = d;
  g.boss.pos = c;
  g.boss.target = 0;
  g.boss.target_t = 0;
  g.boss.face = yaw_of(g.pl[0].pos.x - c.x, g.pl[0].pos.z - c.z);
  g.msg_t = 0;
  view_camera(v, g, CAM_CUT);
  return c;
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  // The den trembles, the eyes in the hole, it comes out, out of its den.
  scene();
  boss_force_act(g, WA_RISE);
  step(28);
  shot("01_tana_trema");
  step(24);
  shot("02_tana_occhi");
  step(12);
  shot("03_esce");
  step(30);
  shot("04_fuori");
  // Volley: the throat swells, the spit, the stones with their circles.
  scene();
  g.boss.stage = 1;
  boss_force_act(g, WA_VOLLEY);
  step(g.boss.wind - 3);
  shot("05_raffica_carica");
  step(4);
  shot("06_raffica_sputo");
  step(44);
  shot("07_raffica_cerchi");
  // Slam: rearing up with the lane, the fall, lying with the stars, pulling back.
  scene();
  boss_force_act(g, WA_SLAM);
  step(g.boss.wind * 2 / 3);
  shot("08_schianto_corsia");
  step(g.boss.end_t - g.boss.act_t - 3);
  shot("09_schianto_caduta");
  step(14);
  shot("10_schianto_a_terra");
  step(g.boss.end_t + g.boss.cd - g.boss.act_t + 12);
  shot("11_schianto_ritorno");
  // Dive, the mound that runs, the circle of the eruption, the eruption, out.
  scene();
  boss_force_act(g, WA_DIVE);
  step(14);
  shot("12_tuffo");
  for (int k = 0; k < 200 && g.boss.act != WA_CHASE; ++k) step();
  step(22);
  shot("13_cumulo");
  for (int k = 0; k < 300 && g.boss.act != WA_ERUPT; ++k) step();
  step(24);
  shot("14_eruzione_cerchio");
  step(g.boss.wind - g.boss.act_t + 3);
  shot("15_eruzione");
  step(40);
  shot("16_fuori_dopo_eruzione");
  // Roar with the fleas, beaten.
  scene();
  g.boss.stage = 1;
  boss_force_act(g, WA_ROAR);
  step(20);
  shot("17_ruggito");
  step(30);
  shot("18_pulci");
  scene();
  boss_force_act(g, WA_VOLLEY);
  step(20);
  g.boss.hp = 0.0f;
  step(10);
  shot("19_sconfitto");
  step(26);
  shot("20_sconfitto_cade");
  step(30);
  shot("21_sconfitto_sprofonda");
}

int main(int argc, char** argv) {
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  int per = 0, lag = 0;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
    else if (!strcmp(argv[i], "--lotte")) per = (i + 1 < argc && argv[i + 1][0] != '-') ? atoi(argv[++i]) : 1;
    else if (!strcmp(argv[i], "--ritardo") && i + 1 < argc) lag = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--traccia") && i + 1 < argc) g_trace = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--solo") && i + 1 < argc) g_only = argv[++i];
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
    printf("manca l'arena del verme\n");
    return 1;
  }
  const int failed = g_only ? 0 : run_tests(argc, argv);
  if (g_shots) pictures();
  if (per > 0) fights(per, lag);
  game_shutdown(g);
  if (g_shots) swr_shutdown();
  char cmd[160];
  snprintf(cmd, sizeof(cmd), "rm -rf %s", g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

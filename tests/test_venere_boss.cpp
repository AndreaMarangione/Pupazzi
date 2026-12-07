// Tests of the boss of Venus, the lava dragon (0.9, slice V2: see docs/pianeti/venere.md and the head of
// game/sim/worlds/venere_drago.cpp): under the lava nothing reaches it, it swims to the shore near a hero and comes out
// there (the circle marked first: whoever stays in it is thrown up, whoever leaves it is not); out of the lava the
// breath of fire (its sector marked first) and the bubbles of lava (each with its circle); at 2/3 and 1/3 the card
// choice, then the roar and the lava that rises in the arena; in the last phase the flight (high up nothing hits it)
// and the swoop on a marked circle, then it lies there taking more damage; never stuck nor out of the arena; beaten
// by 1, 2 and 4 bots; it beats a hero who stands still; the same fight twice; how many triangles it costs. The game
// without a frontend (like test_boss) and a save in a temporary directory. The tests use the arena as it is, never
// fixed coordinates. V2 adds here the tests of the final dragon.
//   make build/native/test_venere_boss && ./build/native/test_venere_boss [--immagini DIR]
// --immagini: also the screens of the moves (PPM 640x480, software renderer) in DIR.
#include "game/sim/game_int.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/monsters_int.h"
#include "game/view/view.h"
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

using namespace venere;

static Game& g = *game_create();   // the game under test
static View& v = *view_create();   // its view (the events of the sounds and of the camera, the images)

static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_venere_boss_XXXXXX";
static char buf[1200];
static const char* g_shots;        // --immagini

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static int boss_map(void) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_VENERE && maps_is_boss(i)) return i;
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

// No monsters, shots or markers: the heroes and the dragon remain.
static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// The arena of the dragon with n players (characters chars), nobody else around.
static bool arena(int n, const char* chars) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, boss_map(), n, chars);
  step(3);
  quiet();
  for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
  return g.screen == SC_PLAY && g.L.world == WORLD_VENERE && g.L.boss == BOSS_DRAGO;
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
  p.invuln = 0;
}

// Game screen as the player would see it (640x480, software renderer), with --immagini.
static void shot(const char* name) {
  if (!g_shots) return;
  static Hud hud;
  FrameDesc fd{};
  g.msg_t = 0;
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

// The newest mark of that kind on the ground.
static const Marker* newest(int kind) {
  const Marker* best = 0;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == kind && (!best || g.mk[i].t < best->t)) best = &g.mk[i];
  return best;
}

// A spot of the arena for a hero: free ground (no lava, acid or crust) at least `room` metres from anything in the way,
// nearest to the shore of the lake nearest to p.
static bool shore_spot(Vec3 p, Vec3* out) {
  Vec3 sh;
  if (!mon::lava_shore(g, p, &sh)) return false;
  float best = 1e30f;
  bool found = false;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT | BODY_HOT)) continue;
      const Vec3 c = cell_center(&g.L, cx, cz);
      const float d = dist2d(c, sh);
      if (d >= 1.0f && d < best) {
        best = d;
        *out = c;
        found = true;
      }
    }
  return found;
}

// What happened in a fight of the bots.
struct Fight {
  bool won;
  int frames, deaths, restarts, hits, floods;
  int acts[DA_COUNT];
  float boss_hp;
};

static Fight fight(int n, const char* chars, int max_frames) {
  Fight r;
  memset(&r, 0, sizeof(r));
  game_init(g);
  game_quick_start(g, boss_map(), n, chars);
  int prev = DA_NONE, prev_t = 0, prev_flood = FLOOD_NONE;
  float hp[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) hp[i] = g.pl[i].hp;
  for (int f = 0; f < max_frames; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, n);
    game_update(g, pads);
    r.frames = f + 1;
    const Boss& b = g.boss;
    if (b.alive && (b.act != prev || b.act_t < prev_t) && b.act >= 0 && b.act < DA_COUNT) r.acts[b.act]++;
    prev = b.alive ? b.act : DA_NONE;
    prev_t = b.act_t;
    if (g.flood == FLOOD_HIGH && prev_flood != FLOOD_HIGH) r.floods++;
    prev_flood = g.flood;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (g.pl[i].active && g.pl[i].alive && g.pl[i].hp < hp[i] - 0.5f) r.hits++;
      hp[i] = g.pl[i].hp;
    }
    if (g.phase == PH_MAP_DONE) {
      r.won = true;
      break;
    }
  }
  r.deaths = g.deaths;
  r.restarts = g.restarts;
  r.boss_hp = g.boss.hp;
  return r;
}

TEST_CASE("1) l'arena: il drago parte sotto la lava del lago; nell'arena la lava non sale da sola") {
  const bool in = arena(2, "01");
  const Boss& b = g.boss;
  int lava = 0, crust = 0;
  for (int cz = 0; cz < g.L.H; ++cz)
    for (int cx = 0; cx < g.L.W; ++cx) {
      lava += g.L.cell[cz][cx] == C_LAVA;
      crust += g.L.cell[cz][cx] == C_CRUST;
    }
  snprintf(buf, sizeof(buf), "Maat Mons (%d): %d caselle di lava, %d di crosta; il drago (vita %.0f con due eroi) sotto la lava (%d) su una casella di lava "
           "(%d); piena della mappa %d", in, lava, crust, (double)b.hp_max, b.under, mon::lava_under(g, b.pos), g.L.flood_every);
  EXPECT(in && b.alive && b.type == BOSS_DRAGO && b.under && mon::lava_under(g, b.pos) && lava > 40 && crust > 10 && g.L.flood_every == 0 &&
             fabsf(b.hp_max - BOSSES[BOSS_DRAGO].hp * 1.5f) < 1.0f,
         buf);
}

TEST_CASE("2) sotto la lava niente lo tocca; nuota fino alla riva vicino all'eroe ed esce: il cerchio segnato un secondo prima; chi resta e' lanciato "
          "in aria, chi esce no") {
  for (int leave = 0; leave < 2; ++leave) {
    arena(1, "0");
    Boss& b = g.boss;
    Vec3 p;
    const bool spot = shore_spot(g.L.zones[g.zone].start[0], &p);
    put(0, p);
    int mark_at = -1, out_at = -1;
    float r = 0.0f, off = 99.0f, dmg = 0.0f, top = 0.0f;
    bool safe = true;
    for (int f = 0; f < 1500 && out_at < 0; ++f) {
      if (mark_at < 0 || !leave) put(0, p);
      const float hp0 = g.pl[0].hp;
      if (b.under) {
        const float bh = b.hp;
        damage_boss(g, 100.0f, 0, false);
        explode(g, b.pos, 2.0f, 100.0f, 0, 3.0f, false);
        safe &= b.hp == bh;
      }
      step();
      dmg += hp0 - g.pl[0].hp;
      keep_alive();
      top = fmaxf(top, g.pl[0].pos.y);
      const Marker* mk = newest(MK_LOB);
      if (mark_at < 0 && mk && b.act == DA_EMERGE) {
        mark_at = f;
        r = mk->r;
        off = dist2d(mk->pos, p);
        if (leave) {
          const float dx = p.x - mk->pos.x, dz = p.z - mk->pos.z, l = sqrtf(dx * dx + dz * dz);
          g_pads[0].lx = l > 1e-3f ? dx / l : 1.0f;
          g_pads[0].ly = l > 1e-3f ? dz / l : 0.0f;
        }
        shot("drago_ribolle");
      }
      if (mark_at >= 0 && f == mark_at + 40) memset(g_pads, 0, sizeof(g_pads));
      if (mark_at >= 0 && !b.under) out_at = f;
    }
    for (int f = 0; f < 60; ++f) {                     // (thrown up: how high)
      if (!leave) top = fmaxf(top, g.pl[0].pos.y);
      step();
      keep_alive();
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: sotto la lava niente lo tocca (%d); il cerchio di %.1f m a %.1f m dall'eroe, esce %d fotogrammi dopo; l'eroe prende %.1f "
             "e sale fino a %.1f m", leave ? "l'eroe esce dal cerchio" : "l'eroe resta", safe, (double)r, (double)off, out_at - mark_at, (double)dmg,
             (double)top);
    if (leave) EXPECT(spot && safe && mark_at >= 0 && out_at - mark_at == DRAGON_EMERGE_T && dmg == 0.0f, buf);
    else EXPECT(spot && safe && mark_at >= 0 && fabsf(r - 2.5f) < 0.01f && off < 3.0f && out_at - mark_at == DRAGON_EMERGE_T && dmg > 0.0f && top > 0.8f, buf);
  }
}

TEST_CASE("3) il soffio di fuoco: il settore segnato un secondo prima, poi la fiamma; chi resta e' bruciato una volta, chi esce no") {
  for (int leave = 0; leave < 2; ++leave) {
    arena(1, "0");
    Boss& b = g.boss;
    Vec3 p;
    shore_spot(g.L.zones[g.zone].start[0], &p);
    Vec3 sh;
    mon::lava_shore(g, p, &sh);
    b.pos = sh;                                        // out of the lava at the shore near the hero
    put(0, p);
    const bool forced = boss_force_act(g, DA_BREATH);
    int mark_at = -1, hits = 0, first = -1;
    float dmg = 0.0f, half = 0.0f, rr = 0.0f;
    for (int f = 0; f < DRAGON_BREATH_WIND + DRAGON_FLAME_T + 10; ++f) {
      if (mark_at < 0 || !leave) put(0, p);
      const float hp0 = g.pl[0].hp;
      step();
      if (g.pl[0].hp < hp0) {
        hits++;
        if (first < 0) first = f;
        dmg += hp0 - g.pl[0].hp;
      }
      keep_alive();
      const Marker* mk = newest(MK_SWEEP);
      if (mark_at < 0 && mk) {
        mark_at = f;
        half = mk->len;
        rr = mk->r;
        if (leave) {                                   // out of the long and narrow sector: sideways
          const float dx = p.x - b.pos.x, dz = p.z - b.pos.z, l = sqrtf(dx * dx + dz * dz);
          g_pads[0].lx = -dz / l;
          g_pads[0].ly = dx / l;
        }
      }
      if (f == DRAGON_BREATH_WIND + 10) shot("drago_soffio");
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "%s: il settore (%.1f m, mezza ampiezza %.2f) segnato (%d); colpito %d volte, la prima dopo %d fotogrammi, %.1f di danno",
             leave ? "l'eroe si allontana" : "l'eroe resta", (double)rr, (double)half, forced, hits, first, (double)dmg);
    if (leave) EXPECT(forced && mark_at >= 0 && hits == 0, buf);
    else EXPECT(forced && mark_at >= 0 && fabsf(half - DRAGON_BREATH_HALF) < 0.01f && fabsf(rr - DRAGON_BREATH_R) < 0.01f && hits == 1 &&
                    first >= DRAGON_BREATH_WIND - 2,
                buf);
  }
}

TEST_CASE("4) le bolle di lava: ognuna col suo cerchio rosso; chi resta e' colpito e resta la pozza di lava, chi esce no") {
  arena(2, "01");
  Boss& b = g.boss;
  Vec3 sh;
  mon::lava_shore(g, g.L.zones[g.zone].start[0], &sh);
  b.pos = sh;
  const Vec3 p0 = g.L.zones[g.zone].start[0], p1 = g.L.zones[g.zone].start[1];
  put(0, p0);
  put(1, p1);
  boss_force_act(g, DA_BUBBLES);
  int circles = 0, pools = 0;
  float dmg = 0.0f;
  for (int f = 0; f < 200; ++f) {
    put(0, p0);
    put(1, p1);
    const float hp0 = g.pl[0].hp + g.pl[1].hp;
    step();
    dmg += hp0 - g.pl[0].hp - g.pl[1].hp;
    keep_alive();
    for (int k = 0; k < MAX_MARKERS; ++k) circles += g.mk[k].alive && g.mk[k].kind == MK_LOB && g.mk[k].t == 1;
  }
  for (int k = 0; k < MAX_MARKERS; ++k) pools += g.mk[k].alive && g.mk[k].kind == MK_POOL && g.mk[k].pool == POOL_LAVA;
  snprintf(buf, sizeof(buf), "le bolle sugli eroi lontani: %d cerchi, %.1f di danno agli eroi fermi, %d pozze di lava", circles, (double)dmg, pools);
  EXPECT(circles >= 3 && dmg > 0.0f && pools >= 1, buf);
}

static bool choose_cards(void) {
  for (int k = 0; k < 2000 && g.cards_open; ++k) {
    for (int i = 0; i < MAX_PLAYERS; ++i) g_pads[i].btn = (k & 1) ? (uint16_t)(1u << PAD_A) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return !g.cards_open;
}

TEST_CASE("5) a 2/3 e a 1/3: le carte, poi il ruggito e la lava che sale nell'arena; piu' veloce") {
  game_set_cards_enabled(g, false);
  arena(1, "0");
  game_set_cards_enabled(g, true);
  Boss& b = g.boss;
  static const char* const MSG[2] = { "IL DRAGO SI INFURIA!", "IL DRAGO È FURIOSO!" };
  bool ok[2] = { false, false };
  char seen[2][400] = { "", "" };
  for (int phase = 0; phase < 2; ++phase) {
    b.hp = b.hp_max * (phase == 0 ? 0.6f : 0.3f);
    boss_force_act(g, DA_REST);
    for (int f = 0; f < 900 && !g.cards_open; ++f) {
      keep_alive();
      step();
    }
    const bool cards = g.cards_open && choose_cards();
    step();
    const bool roar = b.act == DA_ROAR && b.stage == phase + 1 && !strcmp(g.msg, MSG[phase]);
    snprintf(seen[phase], sizeof(seen[phase]), "%s / %s", g.msg, g.msg2);
    int rose = -1;
    for (int f = 0; f < 900 && rose < 0; ++f) {
      keep_alive();
      g.pl[0].invuln = 100;
      step();
      if (g.flood == FLOOD_HIGH) rose = f;
    }
    for (int f = 0; f < 900 && g.flood != FLOOD_NONE; ++f) {
      keep_alive();
      step();
    }
    ok[phase] = cards && roar && rose > 0;
  }
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "a 2/3: prima le carte, poi \"%s\" e la lava sale (%d); a 1/3 \"%s\" (%d); fase %d", seen[0], ok[0], seen[1], ok[1], b.stage);
  EXPECT(ok[0] && ok[1] && b.stage == 2, buf);
}

TEST_CASE("6) l'ultima fase: il volo (in alto niente lo colpisce), la picchiata sul cerchio segnato con l'onda d'urto, poi a terra prende di piu'") {
  arena(1, "0");
  Boss& b = g.boss;
  b.stage = 2;
  b.hp = b.hp_max * 0.3f;
  Vec3 p;
  shore_spot(g.L.zones[g.zone].start[0], &p);
  put(0, p);
  const bool flew = boss_force_act(g, DA_FLY);
  bool high = false, safe = true, swoop = false, waved = false, grounded = false, more = false;
  float circle = 0.0f;
  for (int f = 0; f < 900; ++f) {
    put(0, p);
    keep_alive();
    if (b.under && b.fly_h >= BOSS_ALOFT) {
      high = true;
      safe &= boss_hurt(g, 10.0f) == 0.0f;
    }
    step();
    const Marker* mk = newest(MK_LOB);
    if (b.act == DA_SWOOP && mk && !swoop) {
      swoop = true;
      circle = dist2d(mk->pos, p);
      shot("drago_picchiata");
    }
    waved |= newest(MK_WAVE) != 0;
    if (b.act == DA_REST && b.crash) {
      grounded = true;
      more = fabsf(boss_hurt(g, 10.0f) - 15.0f) < 0.01f;
      break;
    }
  }
  snprintf(buf, sizeof(buf), "vola (%d) in alto (%d) dove niente lo colpisce (%d); la picchiata (%d) sul cerchio a %.1f m dall'eroe con l'onda (%d); poi a "
           "terra (%d) prende il 50%% in piu' (%d)", flew, high, safe, swoop, (double)circle, waved, grounded, more);
  EXPECT(flew && high && safe && swoop && circle < 3.0f && waved && grounded && more, buf);
}

TEST_CASE("7) 20000 fotogrammi con due eroi che corrono nell'arena: mai bloccato, mai fuori dall'arena ne' dentro un ostacolo quando e' fuori dalla lava") {
  const int n = 20000;
  arena(2, "01");
  const Boss& b = g.boss;
  const ZoneDef& z = g.L.zones[g.zone];
  const Vec3 c = v3(0.5f * (z.wx0 + z.wx1), 0.0f, 0.5f * (z.wz0 + z.wz1));
  int acts[DA_COUNT] = { 0 }, outside = 0, inside = 0, longest = 0, prev = DA_NONE;
  int jump[MAX_PLAYERS] = { 0 };
  Vec3 last_p[MAX_PLAYERS];
  for (int i = 0; i < MAX_PLAYERS; ++i) last_p[i] = g.pl[i].pos;
  for (int f = 0; f < n; ++f) {
    if (f == n * 3 / 10) g.boss.hp = g.boss.hp_max * 0.6f;
    if (f == n * 6 / 10) g.boss.hp = g.boss.hp_max * 0.3f;
    memset(g_pads, 0, sizeof(g_pads));
    for (int i = 0; i < 2; ++i) {
      Player& p = g.pl[i];
      p.invuln = 2;
      if (!p.alive) continue;
      const float a = 0.5f * (float)f * DT + D_PI * (float)i;
      const Vec3 t = c + v3(11.0f * d_sin(a), 0.0f, 9.0f * d_cos(a));
      const float dx = t.x - p.pos.x, dz = t.z - p.pos.z, l = sqrtf(dx * dx + dz * dz);
      if (l > 1e-3f) {
        g_pads[i].lx = dx / l;
        g_pads[i].ly = dz / l;
      }
      if (f % 30 == 0) {
        if (dist2d(p.pos, last_p[i]) < 0.3f) jump[i] = 14;
        last_p[i] = p.pos;
      }
      if (jump[i] > 0 && jump[i]-- > 1) g_pads[i].btn |= 1u << PAD_R2;
    }
    step();
    if (!b.alive) break;
    if (b.act >= 0 && b.act < DA_COUNT && b.act != prev) acts[b.act]++;
    prev = b.act;
    if (b.act != DA_NONE && b.act_t > longest) longest = b.act_t;
    if (level_zone_at(&g.L, b.pos.x, b.pos.z) != g.zone) outside++;
    if (!b.under && b.fly_h <= 0.0f && !level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, boss_r(g) - 0.3f, PL_STEP, BODY_WALK)) inside++;
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "fuori dall'arena %d, dentro un ostacolo %d; la mossa piu' lunga %d fotogrammi; mosse: nuotate %d, uscite %d, soffi %d, bolle %d, "
           "tuffi %d, ruggiti %d, voli %d, picchiate %d", outside, inside, longest, acts[DA_SWIM], acts[DA_EMERGE], acts[DA_BREATH], acts[DA_BUBBLES],
           acts[DA_DIVE], acts[DA_ROAR], acts[DA_FLY], acts[DA_SWOOP]);
  EXPECT(outside == 0 && inside == 0 && longest < 700 && acts[DA_SWIM] > 5 && acts[DA_EMERGE] > 5 && acts[DA_BREATH] + acts[DA_BUBBLES] > 10 &&
             acts[DA_DIVE] > 3 && acts[DA_ROAR] == 2 && acts[DA_FLY] > 0 && acts[DA_SWOOP] > 0,
         buf);
}

TEST_CASE("8) i giocatori automatici lo battono: in 4, in 2 e da soli, in un tempo giusto") {
  struct Group { int n; const char* chars; int limit; };
  static const Group G[] = { { 4, "0123", 6 * 3600 }, { 2, "01", 8 * 3600 }, { 1, "0", 10 * 3600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_game(save_dir("lotte"));
    const Fight r = fight(gr.n, gr.chars, gr.limit);
    snprintf(buf, sizeof(buf), "%d giocatori automatici (%s): %s in %d fotogrammi (%.1f minuti, al massimo %d), colpi presi %d, cadute %d; uscite %d, soffi "
             "%d, bolle %d, voli %d, la lava sale %d volte (vita rimasta %.0f)", gr.n, gr.chars, r.won ? "battuto" : "NON battuto", r.frames,
             (double)r.frames / 3600.0, gr.limit / 3600, r.hits, r.deaths, r.acts[DA_EMERGE], r.acts[DA_BREATH], r.acts[DA_BUBBLES], r.acts[DA_FLY],
             r.floods, (double)r.boss_hp);
    EXPECT(r.won && r.restarts == 0 && r.frames > 3000 && r.acts[DA_ROAR] == 2 && r.acts[DA_EMERGE] > 0 && r.floods == 2, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("9) un eroe che sta fermo perde tutte le vite") {
  arena(1, "0");
  int f = 0;
  for (; f < 8 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 6 * 3600, buf);
}

TEST_CASE("10) la stessa lotta due volte, fotogramma per fotogramma") {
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

// The triangles the dragon draws in this frame (the moving things with it and without it; its shadow and its wake,
// flat on the ground, not counted).
static int dragon_tris(void) {
  static const Mesh* without[4096];
  FrameDesc fd{};
  g.boss.alive = false;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int n = 0;
  for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
  g.boss.alive = true;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int tris = 0;
  for (int i = 0; i < fd.nitems; ++i) {
    const DrawItem& it = fd.items[i];
    if ((it.flags & ITEM_STATIC) || !it.mesh) continue;
    bool common = false, flat = true;
    for (int k = 0; k < n && !common; ++k) common = without[k] == it.mesh;
    for (int k = 1; k < it.mesh->nv && flat; ++k) flat = fabsf(it.mesh->v[k].y - it.mesh->v[0].y) < 0.005f;
    if (!common && !flat) tris += it.mesh->nt;
  }
  return tris;
}

TEST_CASE("11) quanti triangoli: il drago tra 1.000 e 2.500 in ogni posa fuori dalla lava, in aria e sotto") {
  arena(1, "0");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, under = 1 << 30;
  view_camera(v, g, CAM_CUT_PLAY);
  for (int f = 0; f < 3000; ++f) {
    keep_alive();
    g.pl[0].invuln = 100;
    if (f == 1500) {
      b.stage = 2;
      b.hp = b.hp_max * 0.3f;
    }
    step();
    if (f % 10) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = dragon_tris();
    if (b.under && b.fly_h < BOSS_ALOFT) {
      under = t < under ? t : under;
      continue;
    }
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  snprintf(buf, sizeof(buf), "il drago fuori dalla lava o in aria: da %d a %d triangoli; sotto la lava %d", least, most, under);
  EXPECT(least >= 1000 && most <= 2500, buf);
}

int main(int argc, char** argv) {
  for (int i = 1; i < argc; ++i)
    if (!strcmp(argv[i], "--immagini") && i + 1 < argc) g_shots = argv[++i];
  game_set_events(g, view_events(&v));
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) {
    printf("mkdtemp non riuscita\n");
    return 1;
  }
  open_game(save_dir("prove"));
  game_set_cards_enabled(g, false);
  if (g_shots) {
    mkdir(g_shots, 0755);
    swr_init(640, 480);
  }
  int dargc = 0;
  char* dargv[16];
  for (int i = 0; i < argc && dargc < 16; ++i) {
    if (!strcmp(argv[i], "--immagini")) { ++i; continue; }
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

// Tests of the boss of Saturn, the Guardian of the Rings (0.12: see docs/pianeti/saturno.md and the head of
// game/sim/worlds/saturno_guardiano.cpp): it sits over the void in the middle of its arena with its ring of eight blocks turning round
// it; a straight shot stops on the block it meets, or passes between two; half of what gets past the ring is for a block of it; with
// two blocks left the ring gives way, five seconds uncovered (half as much damage again), then the blocks come back; every blow is
// marked before it comes (the lane of the throw, the circles of the rain) or runs on the ground from it (the waves: whoever is in the
// air when they pass takes none); whoever stays is hit, whoever steps out is not, nobody is pushed into the void; heroes who walk out
// of the marks 0.3 s after they appear and jump the waves take nothing, in every phase; at 2/3 and at 1/3 the cards, then "IL
// GUARDIANO MUOVE GLI ANELLI!" and the blocks of the arena slide, half of them, then all; never stuck; beaten by 1, 2 and 4 bots, with
// Anello too; a hero who stands still loses all lives; its message is read before "MAPPA COMPLETATA!"; it does not hide the heroes; at
// most 2,200 triangles; the same fight twice; its messages fit in every language.
//   make build/native/test_saturno_boss && ./build/native/test_saturno_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                          [--solo HEROES] [--traccia N]   (see boss_test.h)
#define BT_WORLD WORLD_SATURNO
#define BT_BOSS BOSS_GUARDIANO
#define BT_ACTS 7
#define BT_BASE "/tmp/pupazzi_test_saturno_boss_XXXXXX"
#include "game/sim/worlds/saturno.h"
#include "boss_test.h"

using namespace saturno;

static const float THROW_HIT = 20.0f, WAVE_HIT = 16.0f, RAIN_HIT = 16.0f;      // (saturno_guardiano.cpp)

static int blocks(void) {
  int n = 0;
  for (int k = 0; k < g.boss.ring_n; ++k) n += g.boss.ring_hp[k] > 0.0f;
  return n;
}

// No move of its own from now on: it sits.
static void sit(void) {
  g.boss.act = GA_SIT;
  g.boss.act_t = 0;
  g.boss.wind = 100000;
}

// The front of the nearest wave still running that has not reached hero i yet: how far it is from them (1e9: none).
static float wave_dist(int i) {
  float best = 1e9f;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_WAVE || ((m.hitmask >> i) & 1u)) continue;
    const float d = dist2d(g.pl[i].pos, m.pos) - wave_front(m);
    if (d > -0.3f && d < best) best = d;
  }
  return best;
}

TEST_CASE("1) l'arena: il Guardiano sopra il vuoto in mezzo, terra tutto attorno, il suo anello di otto blocchi che gira; i blocchi dell'arena fermi finche' "
          "non li chiama") {
  EXPECT(arena(1, "0"), "l'arena del Guardiano degli Anelli con un eroe");
  const Boss& b = g.boss;
  int bx, bz, ring = 0, held = 0;
  const bool cell = level_cell(&g.L, b.pos.x, b.pos.z, &bx, &bz) && g.L.cell[bz][bx] == C_PIT;
  for (int k = 0; k < 8; ++k) {
    bool ground = false;
    for (float r = BOSSES[BOSS_GUARDIANO].ring; r <= LV_RING_NEAR && !ground; r += 0.25f) {
      const Vec3 p = b.pos + dir_yaw((float)k * D_PI * 0.25f) * r;
      int cx, cz;
      ground = level_cell(&g.L, p.x, p.z, &cx, &cz) && !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT);
    }
    ring += ground;
  }
  sit();
  Vec3 at[LV_MAX_SLIDES];
  for (int k = 0; k < g.L.nslides; ++k) at[k] = v3(g.L.slide[k].x, 0, g.L.slide[k].z);
  const float ph = b.phase, x0 = boss_ring_pos(b, 0).x;
  step(600);
  float moved = 0.0f;
  for (int k = 0; k < g.L.nslides; ++k) {
    held += g.L.slide[k].state == SLIDE_HELD;
    moved = fmaxf(moved, dist2d(at[k], v3(g.L.slide[k].x, 0, g.L.slide[k].z)));
  }
  snprintf(buf, sizeof(buf), "sopra il vuoto %s, terra vicina in %d direzioni su 8; %d blocchi attorno (%.2f m), girati di %.2f in 10 s; %d blocchi dell'arena, fermi %d "
           "(spostati %.2f m)", cell ? "si'" : "NO", ring, blocks(), (double)b.ring_r, (double)fabsf(d_wrap_pi(b.phase - ph)), g.L.nslides, held, (double)moved);
  EXPECT(cell && ring == 8 && blocks() == RING_N && b.ring_n == RING_N && x0 != boss_ring_pos(b, 0).x && g.L.nslides == 4 && held == 4 && moved == 0.0f, buf);
}

TEST_CASE("2) l'anello: un colpo dritto si ferma sul blocco che incontra o passa tra due; meta' di quello che passa va a un blocco; con due blocchi rimasti cede: "
          "scoperto 5 secondi (una volta e mezza il danno), poi i blocchi tornano") {
  arena(1, "0");
  Boss& b = g.boss;
  sit();
  // Shots from the south, one every 10 frames, the ring turning: some stop on a block, some get through.
  int on_block = 0, on_boss = 0;
  put(0, on_ring(7.0f, 0.0f));
  for (int t = 0; t < 900 && blocks() > 4; ++t) {
    sit();
    keep_alive();
    if (t % 30 == 0) {
      const Vec3 from = g.pl[0].pos + v3(0, 0.9f, 0), d = normalize(v3(b.pos.x - from.x, 0, b.pos.z - from.z));
      Shot* s = shot_new(g, SK_BULLET, 0, from, d * 26.0f);
      if (s) {
        s->left = 9.0f;
        s->dmg = 10.0f;
        s->r = 0.1f;
      }
    }
    const float hp = b.hp;
    float rh = 0.0f, rh2 = 0.0f;
    for (int k = 0; k < RING_N; ++k) rh += fmaxf(b.ring_hp[k], 0.0f);
    step();
    for (int k = 0; k < RING_N; ++k) rh2 += fmaxf(b.ring_hp[k], 0.0f);
    if (b.hp < hp) {
      on_boss++;
      if (fabsf(hp - b.hp - 5.0f) > 0.01f || rh2 >= rh) on_boss = -1000;
    } else if (rh2 < rh - 9.9f) {
      on_block++;
    }
  }
  snprintf(buf, sizeof(buf), "colpi da 10 da sud mentre l'anello gira: %d fermati da un blocco, %d passati (5 al Guardiano, 5 a un blocco)", on_block, on_boss);
  EXPECT(on_block >= 3 && on_boss >= 3, buf);
  // A bomb on it: half to it, half to the block nearest to the hero.
  for (int k = 0; k < RING_N; ++k) b.ring_hp[k] = 60.0f;
  const float hp1 = b.hp;
  damage_boss(g, 40.0f, 0, false);
  float lost = 0.0f;
  for (int k = 0; k < RING_N; ++k) lost += 60.0f - b.ring_hp[k];
  snprintf(buf, sizeof(buf), "un'esplosione da 40 con l'anello intero: %.0f a lui, %.0f a un blocco", (double)(hp1 - b.hp), (double)lost);
  EXPECT(hp1 - b.hp == 20.0f && lost == 20.0f, buf);
  // Three blocks: it holds; two: it gives way.
  for (int k = 0; k < RING_N; ++k) b.ring_hp[k] = k < 3 ? 50.0f : 0.0f;
  step(3);
  const bool holds = !b.exposed && b.act == GA_SIT;
  b.ring_hp[2] = 0.0f;
  memset(g_snd, 0, sizeof(g_snd));
  step();
  const bool open = b.exposed && b.act == GA_EXPOSED && blocks() == 0 && !strcmp(g.msg, "L'ANELLO È ROTTO!") && g_snd[SND_RING_BREAK] == 1;
  const float hp2 = b.hp;
  damage_boss(g, 40.0f, 0, false);
  const float took = hp2 - b.hp;
  int t = 0;
  for (; t < 1000 && b.exposed; ++t) {
    keep_alive();
    step();
  }
  step(2);
  snprintf(buf, sizeof(buf), "con tre blocchi tiene (%d), con due cede (%d): un colpo da 40 gliene fa %.0f, scoperto per %d fotogrammi, poi %d blocchi", (int)holds, (int)open,
           (double)took, t, blocks());
  EXPECT(holds && open && took == 40.0f * EXPOSED_HURT && t == EXPOSED_T && blocks() == RING_N, buf);
  // The blow it was preparing when the ring gives way does not come, its mark goes away.
  arena(1, "0");
  put(0, on_ring(7.0f, 0.6f));
  boss_force_act(g, GA_THROW);
  step(20);
  bool lane = false, still = false;
  for (int k = 0; k < MAX_MARKERS; ++k) lane |= g.mk[k].alive && g.mk[k].kind == MK_LANE;
  for (int k = 0; k < RING_N; ++k) g.boss.ring_hp[k] = 0.0f;
  step(2);
  for (int k = 0; k < MAX_MARKERS; ++k) still |= g.mk[k].alive && g.mk[k].kind == MK_LANE;
  float hurt = 0.0f;
  for (int k = 0; k < 200; ++k) hurt += step_hits().dmg[0];
  snprintf(buf, sizeof(buf), "l'anello rotto mentre prepara il lancio: la corsia segnata (%d) sparisce (%d), nessun danno (%.0f)", (int)lane, (int)!still, (double)hurt);
  EXPECT(lane && !still && hurt == 0.0f, buf);
}

// Move `act` with hero 0 at r metres from it (how 0: standing still; 1: out of the marks a quarter of a second after they appear; 2:
// jumping when the front of a wave comes): the damage taken, the hits, whether each came with its mark full, whether they went over a hole.
struct Moved { float hit; int hits; bool first, over; };
static Moved move_scene(int act, int wind, float r, int how) {
  Moved m = { 0.0f, 0, true, false };
  arena(2, "01");
  const Vec3 at = on_ring(r, 0.6f);
  put(0, at);
  park_others(0, at);
  g.boss.target = 0;
  g.boss.aggro[0] = 1000.0f;
  g.boss_seq = 0;
  if (!boss_force_act(g, act)) return m;
  int seen = -1;
  for (int t = 0; t < 420; ++t) {
    bool marked = false;
    for (int i = 0; i < MAX_MARKERS; ++i) marked |= g.mk[i].alive && g.mk[i].kind != MK_WAVE && in_mark(g.mk[i], g.pl[0].pos, PL_R);
    if (marked && seen < 0) seen = t;
    memset(&g_pads[0], 0, sizeof(Pad));
    Vec3 d;
    if (how == 1 && way_out(0, 15, &d) > 0) pad_to(0, d.x, d.z);
    if (how == 2 && (wave_dist(0) < 1.5f || !g.pl[0].grounded)) g_pads[0].btn = 1u << PAD_R2;
    const Hits h = step_hits();
    if (h.dmg[0] > 0.01f) {
      m.hit += h.dmg[0];
      m.hits++;
      if (act != GA_WAVES && (seen < 0 || t - seen < wind - 2)) m.first = false;
    }
    m.over |= over_hole(0);
    if (g.boss.act == GA_SIT && t > 10) {
      bool any = false;
      for (int i = 0; i < MAX_MARKERS; ++i) any |= g.mk[i].alive;
      if (!any) break;
      sit();
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return m;
}

TEST_CASE("3) il lancio, le onde e la pioggia: segnati prima; chi resta e' colpito, chi esce dai segni (o salta le onde) no, nessuno nel vuoto") {
  const float k = diff_dmg(g);
  const Moved s0 = move_scene(GA_THROW, THROW_WIND, 7.0f, 0), l0 = move_scene(GA_THROW, THROW_WIND, 7.0f, 1);
  snprintf(buf, sizeof(buf), "il lancio: chi resta prende %.0f in %d colpi (andata e ritorno, %.0f l'uno), solo con la corsia piena %d, nel vuoto %d; chi esce %.0f",
           (double)s0.hit, s0.hits, (double)(THROW_HIT * k), (int)s0.first, (int)s0.over, (double)l0.hit);
  EXPECT(s0.hits >= 1 && s0.hits <= 2 && s0.hit >= THROW_HIT * k - 0.01f && s0.first && !s0.over && l0.hit == 0.0f && !l0.over, buf);
  const Moved s1 = move_scene(GA_WAVES, WAVES_WIND, 7.0f, 0), l1 = move_scene(GA_WAVES, WAVES_WIND, 7.0f, 2);
  snprintf(buf, sizeof(buf), "le onde: chi resta a terra prende %.0f in %d colpi (due onde da %.0f), nel vuoto %d; chi le salta %.0f", (double)s1.hit, s1.hits,
           (double)(WAVE_HIT * k), (int)s1.over, (double)l1.hit);
  EXPECT(s1.hits == 2 && fabsf(s1.hit - 2.0f * WAVE_HIT * k) < 0.05f && !s1.over && l1.hit == 0.0f && !l1.over, buf);
  const Moved s2 = move_scene(GA_RAIN, (int)(1.15f * 60.0f), 7.0f, 0), l2 = move_scene(GA_RAIN, (int)(1.15f * 60.0f), 7.0f, 1);
  snprintf(buf, sizeof(buf), "la pioggia: chi resta prende %.0f in %d colpi (%.0f l'uno), solo con il cerchio pieno %d, nel vuoto %d; chi esce %.0f", (double)s2.hit, s2.hits,
           (double)(RAIN_HIT * k), (int)s2.first, (int)s2.over, (double)l2.hit);
  EXPECT(s2.hits >= 1 && s2.first && !s2.over && l2.hit == 0.0f && !l2.over, buf);
  // By the edge of the void, on every side: nobody is thrown in by any of its blows.
  int in = 0, hit = 0;
  for (int a = 0; a < 12; ++a)
    for (int act = GA_THROW; act <= GA_RAIN; ++act) {
      arena(1, "0");
      const Vec3 u = dir_yaw(D_TWO_PI * (float)a / 12.0f);
      float r = 3.0f;
      while (r < 7.0f && level_pit_near(&g.L, g.boss.pos.x + u.x * r, g.boss.pos.z + u.z * r, 0.2f)) r += 0.05f;
      put(0, g.boss.pos + u * r);
      if (!boss_force_act(g, act)) continue;
      for (int t = 0; t < 260; ++t) {
        hit += step_hits().blow[0];
        in += over_hole(0);
      }
    }
  snprintf(buf, sizeof(buf), "eroi fermi sull'orlo del vuoto in 12 punti, ogni mossa: %d colpi, nel vuoto %d", hit, in);
  EXPECT(hit >= 24 && in == 0, buf);
}

TEST_CASE("4) nessun colpo senza il suo segno sotto l'eroe da almeno mezzo secondo, o un'onda che si vede arrivare (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  put(0, on_ring(5.5f, 0.3f));
  put(1, on_ring(7.0f, 2.6f));
  static Marker before[4][MAX_MARKERS];                // (the last four frames: a circle goes a frame or two before what falls on a block)
  memset(before, 0, sizeof(before));
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, waves = 0, lanes = 0, circles = 0, falls = 0;
  const int frames = 15000;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    g.boss.hp = g.boss.hp_max * (f < frames / 3 ? 1.0f : (f < 2 * frames / 3 ? 0.6f : 0.3f));
    keep_alive();
    for (int i = 0; i < MAX_PLAYERS; ++i) g.pl[i].invuln = 0;
    for (int i = 2; i < 4; ++i) {
      if (f % 50 == 0) {
        lcg = lcg * 1664525u + 1013904223u;
        const float yaw = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        g_pads[i].lx = d_sin(yaw);
        g_pads[i].ly = d_cos(yaw);
      }
      const Player& p = g.pl[i];
      for (float s = 0.3f; s <= 1.21f; s += 0.3f)
        if (level_pit_near(&g.L, p.pos.x + g_pads[i].lx * s, p.pos.z + g_pads[i].ly * s, PL_R + 0.1f)) g_pads[i].lx = g_pads[i].ly = 0.0f;
    }
    memcpy(before[f & 3], g.mk, sizeof(g.mk));
    Vec3 at[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; ++i) at[i] = g.pl[i].pos;
    const Hits h = step_hits();
    if (g.cards_open) choose_cards();
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
      if (!h.blow[i]) continue;
      hits++;
      bool marked = false;
      for (int k = 0; k < 4 * MAX_MARKERS && !marked; ++k) {
        const Marker& m = before[(f + k / MAX_MARKERS) & 3][k % MAX_MARKERS];
        if (!m.alive || m.t < 24) continue;
        if (m.kind == MK_WAVE && fabsf(wave_front(m) - dist2d(at[i], m.pos)) < 1.0f) { marked = true; waves++; }
        else if ((m.kind == MK_LOB || m.kind == MK_LANE) && m.t >= 30 && in_mark(m, at[i], PL_R + 0.3f)) { marked = true; (m.kind == MK_LOB ? circles : lanes)++; }
      }
      if (!marked && !bad++) snprintf(why, sizeof(why), " (G%d al fotogramma %d, azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: corsie %d, cerchi %d, onde %d, senza segno %d%s; nel vuoto %d", hits, frames, lanes, circles, waves, bad, why, falls);
  EXPECT(hits >= 60 && lanes > 0 && circles > 0 && waves > 0 && bad == 0 && falls == 0, buf);
}

TEST_CASE("5) nessun danno inevitabile: due eroi che passeggiano, 0,3 s dopo che un segno compare ne escono per la via piu' corta e saltano le onde: nemmeno un "
          "colpo in ogni fase, anche con i blocchi dell'arena in moto") {
  for (int st = 0; st < 3; ++st) {
    arena(2, "06");
    put(0, on_ring(6.0f, 0.3f));
    put(1, on_ring(7.0f, 2.6f));
    if (st > 0) slides_call(g, st == 1 ? 2 : 4);
    uint32_t lcg = 777u + (uint32_t)st;
    float yaw[2] = { 0.0f, 0.0f };
    int hits = 0, left = 0, falls = 0, moves = 0, prev = -1, waves = 0;
    bool was_in[2] = { false, false };
    char first[160] = "";
    for (int f = 0; f < 12000; ++f) {
      g.boss.stage = g.boss_thirds = st;
      g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
      keep_alive();
      for (int i = 0; i < 2; ++i) {
        memset(&g_pads[i], 0, sizeof(Pad));
        const Player& p = g.pl[i];
        Vec3 d = v3(0, 0, 0);
        const int w = way_out(i, 18, &d);
        left += w != 0 && !was_in[i];
        was_in[i] = w != 0;
        if (wave_dist(i) < 1.5f || (!p.grounded && p.vy > 0.0f)) g_pads[i].btn = 1u << PAD_R2;
        if (w > 0) { pad_to(i, d.x, d.z); continue; }
        if (w != 0) continue;
        if (f % 45 == 0) {
          lcg = lcg * 1664525u + 1013904223u;
          yaw[i] = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        }
        const float dist = dist2d(p.pos, g.boss.pos), k = clampf((6.5f - dist) * 0.25f, -1.0f, 1.0f);
        Vec3 q = dir_yaw(yaw[i]) + normalize(v3(p.pos.x - g.boss.pos.x, 0.0f, p.pos.z - g.boss.pos.z)) * k;
        const Vec3 mate = g.pl[1 - i].pos;                 // (never so far apart that the camera holds them back)
        if (dist2d(mate, p.pos) > 13.0f) q = q + normalize(v3(mate.x - p.pos.x, 0.0f, mate.z - p.pos.z)) * 1.5f;
        q = q * (1.0f / fmaxf(0.01f, sqrtf(q.x * q.x + q.z * q.z)));
        bool ok = f % 90 < 60;
        for (float s = 0.2f; s < 1.0f && ok; s += 0.2f) ok = room(p.pos + q * s, PL_R + 0.1f) && !in_marks(p.pos + q * s, PL_R + 0.1f, 18);
        if (ok) { g_pads[i].lx = 0.6f * q.x; g_pads[i].ly = 0.6f * q.z; }
      }
      if (g.boss.act != prev) {
        moves += g.boss.act == GA_THROW || g.boss.act == GA_WAVES || g.boss.act == GA_RAIN;
        waves += g.boss.act == GA_WAVES;
      }
      prev = g.boss.act;
      const Hits h = step_hits();
      for (int i = 0; i < 2; ++i) {
        falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
        if (h.blow[i] && !hits++)
          snprintf(first, sizeof(first), " (il primo G%d a %.1f %.1f al fotogramma %d, azione %d al %d)", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, f, g.boss.act,
                   g.boss.act_t);
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "fase %d, %d mosse in 200 s (%d volte le onde): usciti da %d segni, colpi presi %d%s, nel vuoto %d", st + 1, moves, waves, left, hits, first, falls);
    EXPECT(moves >= 40 && waves >= 8 && left >= 40 && hits == 0 && falls == 0, buf);
  }
}

TEST_CASE("6) a 2/3 e a 1/3: le carte, poi IL GUARDIANO MUOVE I BLOCCHI! e i blocchi dell'arena partono, meta' e poi tutti; spingono gli eroi senza fargli male") {
  open_game(save_dir("fasi"));
  arena(2, "01");
  game_set_cards_enabled(g, true);
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(6.0f, 2.0f));
  bool ok = true;
  int moving[2] = { 0, 0 };
  char what[2][64] = { "", "" };
  for (int st = 1; st <= 2; ++st) {
    g.boss.hp = g.boss.hp_max * (st == 1 ? 0.6f : 0.3f);
    int f = 0;
    for (; f < 1500 && !g.cards_open; ++f) { keep_alive(); step(); }
    ok &= g.cards_open && g.boss.stage == st - 1;                  // the cards first, the call after them
    choose_cards();
    for (f = 0; f < 300 && g.boss.act != GA_CALL; ++f) { keep_alive(); step(); }
    ok &= g.boss.act == GA_CALL && g.boss.stage == st;
    snprintf(what[st - 1], sizeof(what[0]), "%.60s", g.msg);
    for (f = 0; f < 400; ++f) { keep_alive(); step(); }
    for (int k = 0; k < g.L.nslides; ++k) moving[st - 1] += g.L.slide[k].state != SLIDE_HELD;
  }
  game_set_cards_enabled(g, false);
  snprintf(buf, sizeof(buf), "\"%s\", \"%s\": blocchi in moto %d, poi %d", what[0], what[1], moving[0], moving[1]);
  EXPECT(ok && !strcmp(what[0], "IL GUARDIANO MUOVE I BLOCCHI!") && !strcmp(what[1], what[0]) && moving[0] == 2 && moving[1] == 4, buf);
  // Two heroes standing on the ways of the blocks for two minutes, the Guardian sitting: pushed, never hurt, never into the void.
  arena(4, "0123");
  slides_call(g, 4);
  for (int i = 0; i < 4; ++i) {
    const Slide& s = g.L.slide[i];
    put(i, (s.a + s.b) * 0.5f);
  }
  float hurt = 0.0f, far = 0.0f;
  int in = 0;
  Vec3 at[4];
  for (int i = 0; i < 4; ++i) at[i] = g.pl[i].pos;
  for (int f = 0; f < 7200; ++f) {
    sit();
    const Hits h = step_hits();
    for (int i = 0; i < 4; ++i) {
      hurt += h.dmg[i];
      in += over_hole(i);
      far = fmaxf(far, dist2d(at[i], g.pl[i].pos));
    }
  }
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "quattro eroi fermi sulla strada dei blocchi per due minuti: spostati fino a %.1f m, danni %.0f, nel vuoto %d", (double)far, (double)hurt, in);
  EXPECT(far > 0.8f && hurt == 0.0f && in == 0, buf);
}

TEST_CASE("7) mai bloccato: 20000 fotogrammi con due eroi automatici, una mossa dopo l'altra; aspetta chi e' in aria senza comandi, ma non per sempre") {
  open_game(save_dir("mai"));
  game_init(g);
  game_quick_start(g, boss_map(), 2, "01");
  int moves = 0, longest = 0, still = 0, prev = -1, falls = 0;
  for (int f = 0; f < 20000; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 2);
    game_update(g, pads);
    keep_alive();
    g.boss.hp = g.boss.hp_max * (f < 7000 ? 1.0f : (f < 14000 ? 0.6f : 0.3f));
    if (g.boss.act != prev) moves += g.boss.act != GA_SIT;
    still = g.boss.act == prev ? still + 1 : 0;
    prev = g.boss.act;
    longest = still > longest ? still : longest;
    for (int i = 0; i < 2; ++i) falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
  }
  snprintf(buf, sizeof(buf), "%d mosse, al piu' %d fotogrammi nella stessa, nel vuoto %d", moves, longest, falls);
  EXPECT(moves >= 80 && longest <= 400 && falls == 0, buf);
  arena(1, "0");
  g.boss.act_t = g.boss.wind;
  int wait = 0;
  for (; wait < 600 && g.boss.act == GA_SIT; ++wait) {
    g.pl[0].tramp_t = 20;                              // (thrown up by a trampoline, again and again)
    g.pl[0].grounded = false;
    g.pl[0].pos.y = 2.0f;
    keep_alive();
    step();
  }
  snprintf(buf, sizeof(buf), "con l'unico eroe sempre in aria comincia una mossa dopo %d fotogrammi", wait);
  EXPECT(wait >= 60 && wait <= 200, buf);
  open_game(save_dir("prove"));
}

TEST_CASE("8) i giocatori automatici lo battono: in 4, in 2 e da soli, anche con Anello, in un tempo vicino a quello degli altri boss") {
  struct Group { int n; const char* chars; int lo, hi; };
  static const Group G[] = { { 4, "0123", 3600, 9000 }, { 4, "4560", 3600, 9000 }, { 2, "01", 4300, 10800 }, { 2, "06", 4300, 10800 }, { 1, "0", 4800, 14400 }, { 1, "6", 7200, 21600 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_fight_game(gr.chars, 0);
    const Fight r = fight(gr.n, gr.chars, 40000, 0);
    print_fight(gr.n, gr.chars, 0, r);
    snprintf(buf, sizeof(buf), "%d giocatori (%s): battuto in %.1f minuti (tra %.1f e %.1f), nel vuoto %d, mappe da capo %d", gr.n, gr.chars, (double)r.beaten / 3600.0,
             gr.lo / 3600.0, gr.hi / 3600.0, r.falls, r.restarts);
    EXPECT(r.won && r.beaten >= gr.lo && r.beaten <= gr.hi && r.falls == 0 && r.restarts == 0 && r.exposed >= 3, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("9) un eroe che sta fermo perde tutte le vite; la stessa lotta due volte, fotogramma per fotogramma") {
  arena(1, "0");
  put(0, on_ring(6.0f, 0.0f));
  int f = 0;
  for (; f < 8 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 6 * 3600, buf);
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "026");
    uint64_t x = 1469598103934665603ull;
    for (int k = 0; k < 6000; ++k) {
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
  snprintf(buf, sizeof(buf), "6000 fotogrammi con 3 giocatori automatici (Anello compreso) e le carte: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

TEST_CASE("10) sconfitto, il suo messaggio si legge prima di MAPPA COMPLETATA!: la prima volta \"Anello si unisce a voi!\", poi \"gli anelli tornano quieti\"; niente "
          "colpi dopo, nemmeno dai blocchi in volo o dalle onde") {
  open_game(save_dir("sconfitta"));
  const int wait = BOSSES[BOSS_GUARDIANO].done_wait;
  char big[2][64], small[2][64], last[2][64];
  int done[2], shown[2] = { 0, 0 };
  float hurt = 0.0f;
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, on_ring(6.0f, 0.0f));
    put(1, on_ring(7.0f, 0.5f));
    boss_force_act(g, k ? GA_WAVES : GA_THROW);
    step(k ? WAVES_WIND + 10 : THROW_WIND + 10);        // (a block on its way, a wave running)
    keep_alive();
    g.spawn_wait = 0;
    g.boss.hp = 0.0f;
    step();
    snprintf(big[k], sizeof(big[0]), "%.60s", g.msg);
    snprintf(small[k], sizeof(small[0]), "%.60s", g.msg2);
    done[k] = -1;
    for (int f = 0; f < 600; ++f) {
      if (g.phase == PH_MAP_DONE) {
        done[k] = f;
        snprintf(last[k], sizeof(last[0]), "%.60s", g.msg);
        break;
      }
      shown[k] += g.msg_t > 0 && !strcmp(g.msg, big[0]);
      const float h0 = g.pl[0].hp, h1 = g.pl[1].hp;
      step();
      hurt += fmaxf(0.0f, h0 - g.pl[0].hp) + fmaxf(0.0f, h1 - g.pl[1].hp);
    }
  }
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "\"%s\" / \"%s\", poi \"%s\"; sullo schermo %d e %d fotogrammi prima di \"%s\" (dopo %d e %d); danni dopo la sconfitta %.0f", big[0], small[0], small[1],
           shown[0], shown[1], last[0], done[0], done[1], (double)hurt);
  EXPECT(!strcmp(big[0], "IL GUARDIANO È SCONFITTO!") && !strcmp(small[0], "Anello si unisce a voi!") && !strcmp(small[1], "gli anelli tornano quieti") && done[0] == wait &&
             done[1] == wait && shown[0] == wait && shown[1] == wait && !strcmp(last[0], "MAPPA COMPLETATA!") && hurt == 0.0f,
         buf);
}

// Dynamic triangles of the Guardian and of its ring now (what the frame draws with it and not without it, but the flat marks).
static int guardian_tris(void) {
  static const Mesh* without[4096];
  FrameDesc fd{};
  const bool alive = g.boss.alive;
  const int dead_t = g.boss.dead_t;
  g.boss.alive = false;
  g.boss.dead_t = 0;
  view_build_frame(v, g, &fd, 640, 480, 0);
  int n = 0, tris = 0;
  for (int i = 0; i < fd.nitems && n < 4096; ++i) without[n++] = fd.items[i].mesh;
  g.boss.alive = alive;
  g.boss.dead_t = dead_t;
  view_build_frame(v, g, &fd, 640, 480, 0);
  for (int i = 0; i < fd.nitems; ++i) {
    const DrawItem& it = fd.items[i];
    if ((it.flags & ITEM_STATIC) || !it.mesh) continue;
    bool common = false;
    for (int k = 0; k < n && !common; ++k) common = without[k] == it.mesh;
    if (common) continue;
    if (getenv("PEZZI")) printf("  pezzo %d triangoli\n", it.mesh->nt);
    tris += it.mesh->nt;
  }
  return tris;
}

TEST_CASE("11) quanti triangoli e quanto copre: al piu' 2.200 in ogni posa; nelle lotte gli eroi e i cerchi restano in vista") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, seen[GA_COUNT] = { 0 };
  view_camera(v, g, CAM_CUT_PLAY);
  if (getenv("PEZZI")) guardian_tris();
  for (int f = 0; f < 9000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    b.hp = b.hp_max * (f < 3000 ? 1.0f : (f < 6000 ? 0.6f : 0.3f));
    if (f % 2000 == 1500) for (int k = 0; k < RING_N; ++k) b.ring_hp[k] = 0.0f;
    step();
    if (g.cards_open) choose_cards();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = guardian_tris();
    if (b.act >= 0 && b.act < GA_COUNT) seen[b.act]++;
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  b.hp = 0.0f;
  int dead = 0;
  for (int f = 0; f < 90; ++f) {
    step();
    const int t = f % 10 ? 0 : guardian_tris();
    dead = t > dead ? t : dead;
  }
  bool all = true;
  for (int a = 0; a < GA_COUNT; ++a) all &= seen[a] > 0;
  snprintf(buf, sizeof(buf), "il Guardiano con il suo anello: da %d a %d triangoli, sconfitto %d; ogni mossa vista %d", least, most, dead, (int)all);
  EXPECT(least >= 300 && most <= 2200 && dead > 0 && dead <= 2200 && all, buf);
  // Its body (a cone from 1.7 m on the ground to 0.9 at the top of its head, 4 m) between the camera and a hero, or a circle, in a fight.
  game_init(g);
  game_quick_start(g, boss_map(), 4, "0126");
  int looks = 0, hidden = 0, circles = 0, chid = 0;
  auto hides = [&](const Camera& c, Vec3 q) {
    const Vec3 d = q - c.eye;
    const float len = length(d);
    for (float s = 0.0f; s < len - 0.05f; s += 0.05f) {
      const Vec3 p = c.eye + d * (s / len);
      const float y = p.y - g.boss.pos.y;
      if (y < 4.0f && dist2d(p, g.boss.pos) < 1.7f - 0.2f * y) return true;
    }
    return false;
  };
  for (int f = 0; f < 6000 && g.boss.alive; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 4);
    game_update(g, pads);
    keep_alive();
    g.boss.hp = g.boss.hp_max * (f < 2000 ? 1.0f : (f < 4000 ? 0.6f : 0.3f));
    view_camera(v, g, f == 0 ? CAM_CUT_PLAY : 0);
    if (f % 5 || f < 120) continue;
    FrameDesc fd{};
    view_build_frame(v, g, &fd, 640, 480, 0);
    for (int i = 0; i < 4; ++i) {
      looks++;
      hidden += hides(fd.cam, player_chest(g.pl[i]));
    }
    for (int k = 0; k < MAX_MARKERS; ++k)
      if (g.mk[k].alive && g.mk[k].kind == MK_LOB) {
        circles++;
        chid += hides(fd.cam, g.mk[k].pos + v3(0, 0.03f, 0));
      }
  }
  snprintf(buf, sizeof(buf), "in una lotta con 4 giocatori automatici: eroi coperti %d volte su %d, cerchi %d su %d", hidden, looks, chid, circles);
  EXPECT(looks > 2000 && hidden * 50 <= looks && chid * 50 <= circles + 49, buf);
}

TEST_CASE("12) i suoi messaggi stanno nei 600 pixel della fascia in mezzo, in ogni lingua") {
  static const char* const BIG[3] = { "IL GUARDIANO È SCONFITTO!", "IL GUARDIANO MUOVE I BLOCCHI!", "L'ANELLO È ROTTO!" };
  static const char* const SMALL[4] = { "gli anelli tornano quieti", "Anello si unisce a voi!", "attenti ai blocchi che scivolano", "colpitelo adesso!" };
  char bad[200] = "";
  for (int l = 0; l < NLANGS && !bad[0]; ++l) {
    lang_set(l);
    for (const char* s : BIG)
      if (hud_text_w(HF_T32, tr(s), 3.0f) > 600.0f) snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_T32, tr(s), 3.0f));
    for (const char* s : SMALL)
      if (!bad[0] && hud_text_w(HF_S15, tr(s), 0.5f) > 600.0f) snprintf(bad, sizeof(bad), "%s: \"%s\" %.0f pixel", save_lang_id(l), tr(s), (double)hud_text_w(HF_S15, tr(s), 0.5f));
  }
  lang_set(LANG_IT);
  snprintf(buf, sizeof(buf), "messaggi grandi e righe sotto entro 600 pixel%s%s", bad[0] ? ": troppo largo " : "", bad);
  EXPECT(!bad[0], buf);
}

// Three heroes round it, invulnerable; the Guardian in the stage st.
static void scene(int st = 0) {
  arena(3, "016");
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(6.5f, 2.4f));
  put(2, on_ring(6.5f, -2.2f));
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  g.boss.stage = g.boss_thirds = st;
  g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
  g.boss.target = 0;
  for (int i = 0; i < 3; ++i) g.pl[i].yaw = yaw_of(g.boss.pos.x - g.pl[i].pos.x, g.boss.pos.z - g.pl[i].pos.z);
  step(20);
  view_camera(v, g, CAM_CUT);
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  shot("01_seduto");
  portrait("p01_seduto");
  portrait("p02_di_lato", 1.3f, 3.5f);
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("02_schermo_console");
  view_set_hdmi(v, true);
  scene();
  boss_force_act(g, GA_THROW);
  step(THROW_WIND - 10);
  shot("03_lancio_segnato");
  portrait("p03_lancio");
  step(40);
  shot("04_lancio");
  scene();
  boss_force_act(g, GA_WAVES);
  step(WAVES_WIND - 4);
  portrait("p04_onde");
  step(34);
  shot("05_onde");
  scene(1);
  boss_force_act(g, GA_RAIN);
  step(80);
  shot("06_pioggia");
  scene();
  g.boss.hp = g.boss.hp_max * 0.6f;
  g.boss.act_t = g.boss.wind;
  step(30);
  shot("07_muove_gli_anelli");
  portrait("p05_muove");
  scene();
  boss_force_act(g, GA_EXPOSED);
  step(40);
  shot("08_scoperto");
  portrait("p06_scoperto");
  scene();
  g.boss.hp = 0.0f;
  step(30);
  shot("09_sconfitto");
  portrait("p07_sconfitto");
  step(50);
  portrait("p08_sprofonda");
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

// Tests of the boss of Uranus, the methane yeti (0.13: see docs/pianeti/urano.md and the head of game/sim/worlds/urano_yeti.cpp): it stands on
// top of the cliff among its four pillars; the avalanche runs along lanes marked together that bounce, slick ice behind it, and ends
// dazed against a pillar (every hit counts half as much again); the breath closes in the ice whoever is in its sector and hurts
// nobody; the stomp and its wave, the snowballs; every blow is marked before it comes; heroes who walk out of the marks 0.3 s after
// they appear and jump the waves take nothing, in every phase; at 2/3 and at 1/3 the cards, then "LO YETI GELA TUTTO!" and patches of
// slick ice; never stuck; beaten by 1, 2 and 4 bots, with Rotolo too; a hero who stands still loses all lives; its message is read
// before "MAPPA COMPLETATA!"; it does not hide the heroes; at most 2,600 triangles; the same fight twice; its messages fit in every
// language.
//   make build/native/test_urano_boss && ./build/native/test_urano_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                      [--solo HEROES] [--traccia N]   (see boss_test.h)
#define BT_WORLD WORLD_URANO
#define BT_BOSS BOSS_YETI
#define BT_ACTS 9
#define BT_BASE "/tmp/pupazzi_test_urano_boss_XXXXXX"
#include "game/sim/worlds/urano.h"
#include "boss_test.h"

using namespace urano;

static const float STOMP_HIT = 22.0f, STOMP_WAVE_HIT = 14.0f, BALL_HIT = 13.0f, ROLL_HIT = 24.0f;      // (urano_yeti.cpp)

// No move of its own from now on: it stands where it is.
static void sit(void) {
  g.boss.act = YA_REST;
  g.boss.act_t = -100000;
}

static int ice_patches(void) {
  int n = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == POOL_ICE;
  return n;
}
static int marks(int kind) {
  int n = 0;
  for (int k = 0; k < MAX_MARKERS; ++k) n += g.mk[k].alive && g.mk[k].kind == kind;
  return n;
}

TEST_CASE("1) l'arena: lo yeti in piedi tra i suoi quattro pilastri, il vuoto a nord, il ghiaccio liscio in mezzo; cammina verso l'eroe senza finire nei pilastri") {
  EXPECT(arena(1, "0"), "l'arena dello yeti con un eroe");
  const Boss& b = g.boss;
  int pits = 0;
  for (int z = 0; z < g.L.H; ++z)
    for (int x = 0; x < g.L.W; ++x) pits += g.L.cell[z][x] == C_PIT;
  float near = 1e9f;
  for (int k = 0; k < g.L.nspires; ++k) near = fminf(near, dist2d(b.pos, g.L.spire[k]));
  // A hero behind a pillar, still: it comes round it, never into it.
  const Vec3 t = g.L.spire[0] + v3(-1.9f, 0, -1.0f);
  int bad = 0, f = 0;
  float d = 1e9f;
  for (; f < 1500 && d > boss_r(g) + PL_R + 0.8f; ++f) {
    put(0, t);
    if (b.act != YA_WALK) g.boss.act = YA_WALK;
    g.boss.act_t = 0;
    keep_alive();
    step();
    d = dist2d(b.pos, t);
    bad += !level_body_ok(&g.L, b.pos.x, b.pos.z, 0.0f, boss_r(g) - 0.1f, PL_STEP, BODY_WALK | BODY_PIT);
  }
  snprintf(buf, sizeof(buf), "%d pilastri (il piu' vicino a %.1f m), %d caselle di vuoto, %d di ghiaccio; arriva addosso a chi sta dietro un pilastro in %.1f s, dentro qualcosa %d fotogrammi",
           g.L.nspires, (double)near, pits, g.L.ice_cells, (double)f / 60.0, bad);
  EXPECT(g.L.nspires == 4 && near > 3.0f && pits > 0 && g.L.ice_cells > 30 && f < 1500 && bad == 0, buf);
}

// Move `act` with hero 0 at p (how 0: standing still; 1: out of the marks a quarter of a second after they appear; 2: also jumping when the
// front of a wave comes): the damage taken, the hits, whether each came with its mark full, whether they ended in the ice.
struct Moved { float hit; int hits; bool first, over; int iced, lanes, dazed; };
static Moved move_scene(int act, int wind, Vec3 rel, int how) {
  Moved m = { 0.0f, 0, true, false, 0, 0, 0 };
  arena(2, "01");
  const Vec3 at = g.boss.pos + rel;
  put(0, at);
  put(1, g.boss.pos + v3(rel.x > 0 ? -12.0f : 12.0f, 0, 6.0f));
  g.boss.target = 0;
  g.boss.aggro[0] = 1000.0f;
  g.boss_seq = 0;
  if (!boss_force_act(g, act)) return m;
  int seen = -1;
  for (int t = 0; t < 420; ++t) {
    bool marked = false;
    for (int i = 0; i < MAX_MARKERS; ++i) marked |= g.mk[i].alive && g.mk[i].kind != MK_WAVE && g.mk[i].kind != MK_POOL && in_mark(g.mk[i], g.pl[0].pos, PL_R);
    if (marked && seen < 0) seen = t;
    memset(&g_pads[0], 0, sizeof(Pad));
    Vec3 d;
    if (how >= 1 && way_out(0, 15, &d) > 0) pad_to(0, d.x, d.z);
    if (how == 2 && (wave_dist(0) < 1.5f || !g.pl[0].grounded)) g_pads[0].btn = 1u << PAD_R2;
    const int l = marks(MK_LANE);
    m.lanes = l > m.lanes ? l : m.lanes;
    const Hits h = step_hits();
    g.pl[1].iced = 0;
    m.iced += g.pl[0].iced > 0;
    m.dazed += g.boss.act == YA_DAZED;
    if (h.dmg[0] > 0.01f) {
      m.hit += h.dmg[0];
      m.hits++;
      if (seen < 0 || t - seen < wind - 2) m.first = false;
    }
    m.over |= over_hole(0);
    if ((g.boss.act == YA_WALK || g.boss.act == YA_REST) && t > 10) {
      bool any = false;
      for (int i = 0; i < MAX_MARKERS; ++i) any |= g.mk[i].alive && g.mk[i].kind != MK_POOL;
      if (!any && g.pl[0].iced <= 0) break;
      sit();
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return m;
}

TEST_CASE("2) la valanga: le corsie segnate insieme rimbalzano; chi resta e' colpito, chi esce no; dietro resta il ghiaccio liscio; contro un pilastro lo yeti resta stordito e "
          "prende una volta e mezza il danno") {
  const float k = diff_dmg(g);
  arena(1, "0");
  const Vec3 b0 = g.boss.pos;
  const Moved s = move_scene(YA_ROLL, YETI_ROLL_WIND, v3(3.0f, 0, 5.0f), 0), l = move_scene(YA_ROLL, YETI_ROLL_WIND, v3(3.0f, 0, 5.0f), 1);
  snprintf(buf, sizeof(buf), "chi resta prende %.0f (%.0f), solo con la corsia piena %d; chi esce %.0f; %d corsie insieme", (double)s.hit, (double)(ROLL_HIT * k), (int)s.first, (double)l.hit,
           s.lanes);
  EXPECT(s.hits == 1 && fabsf(s.hit - ROLL_HIT * k) < 0.05f && s.first && l.hit == 0.0f && s.lanes >= 1 && s.lanes <= 2, buf);
  // Towards every pillar, the hero in front of it.
  int crashed = 0, frames = 0, ice = 0;
  float took = 0.0f;
  for (int q = 0; q < 4; ++q) {
    arena(1, "0");
    const Vec3 c = g.L.spire[q];
    Vec3 u = v3(b0.x - c.x, 0, b0.z - c.z);
    u = normalize(u);
    put(0, c + u * (g.L.spire_r[q] + 1.2f));
    g.boss.target = 0;
    if (!boss_force_act(g, YA_ROLL)) continue;
    bool in = false;
    for (int t = 0; t < 700; ++t) {
      keep_alive();
      g.pl[0].invuln = 10;
      step();
      const int n = ice_patches();
      ice = n > ice ? n : ice;
      if (g.boss.act == YA_DAZED && !in) {
        in = true;
        crashed++;
        const float hp = g.boss.hp;
        damage_boss(g, 10.0f, 0, false);
        took = hp - g.boss.hp;
      }
      if (in && g.boss.act != YA_DAZED) break;
      frames += in;
    }
  }
  snprintf(buf, sizeof(buf), "contro i pilastri: stordito %d volte su 4, per %d fotogrammi; un colpo da 10 gli fa %.0f; dietro %d chiazze di ghiaccio", crashed, crashed ? frames / crashed : 0,
           (double)took, ice);
  EXPECT(crashed == 4 && abs(frames / 4 - YETI_DAZED_T) <= 3 && fabsf(took - 10.0f * YETI_DAZED_K) < 0.01f && ice >= 3, buf);
}

TEST_CASE("3) il soffio di metano: chi resta nel settore finisce chiuso nel ghiaccio senza danno, chi esce no, dietro un pilastro si e' al riparo; il compagno lo libera") {
  const Moved s = move_scene(YA_BREATH, BREATH_WIND, v3(0, 0, 4.5f), 0), l = move_scene(YA_BREATH, BREATH_WIND, v3(0, 0, 4.5f), 1);
  // Behind a pillar.
  arena(1, "0");
  const Vec3 c = g.L.spire[2], u = normalize(v3(g.boss.pos.x - c.x, 0, g.boss.pos.z - c.z));
  g.boss.pos = c + u * 3.2f;
  put(0, c - u * 1.9f);
  g.boss.target = 0;
  const bool began = boss_force_act(g, YA_BREATH);
  bool shut = false;
  for (int t = 0; t < 140; ++t) {
    keep_alive();
    step();
    shut |= g.pl[0].iced > 0;
  }
  snprintf(buf, sizeof(buf), "chi resta: chiuso per %d fotogrammi, danno %.0f; chi esce %d fotogrammi; dietro un pilastro (%d) chiuso %d", s.iced, (double)s.hit, l.iced, (int)began, (int)shut);
  EXPECT(s.iced >= ICED_T - 4 && s.hit == 0.0f && l.iced == 0 && l.hit == 0.0f && began && !shut, buf);
}

TEST_CASE("4) il pestone, la sua onda e le palle di neve: segnati prima; chi resta e' colpito, chi esce e salta l'onda no; nessuno nel vuoto, nemmeno sull'orlo") {
  const float k = diff_dmg(g);
  const Moved s0 = move_scene(YA_STOMP, STOMP_WIND, v3(-3.0f, 0, 5.0f), 0), l0 = move_scene(YA_STOMP, STOMP_WIND, v3(-3.0f, 0, 5.0f), 2);
  snprintf(buf, sizeof(buf), "il pestone: chi resta prende %.0f in %d colpi (%.0f e l'onda da %.0f), solo con il cerchio pieno %d; chi esce e salta %.0f", (double)s0.hit, s0.hits,
           (double)(STOMP_HIT * k), (double)(STOMP_WAVE_HIT * k), (int)s0.first, (double)l0.hit);
  EXPECT(s0.hits >= 1 && s0.hit >= STOMP_HIT * k - 0.05f && s0.first && l0.hit == 0.0f, buf);
  const Moved s1 = move_scene(YA_BALLS, 60, v3(0, 0, 8.0f), 0), l1 = move_scene(YA_BALLS, 60, v3(0, 0, 8.0f), 1);
  snprintf(buf, sizeof(buf), "le palle di neve: chi resta prende %.0f in %d colpi (%.0f l'uno), solo con il cerchio pieno %d; chi esce %.0f", (double)s1.hit, s1.hits, (double)(BALL_HIT * k),
           (int)s1.first, (double)l1.hit);
  EXPECT(s1.hits >= 1 && s1.first && l1.hit == 0.0f, buf);
  int in = 0, hit = 0, n = 0;
  static const int ACTS[4] = { YA_ROLL, YA_STOMP, YA_BALLS, YA_BREATH };
  for (int x = 0; x < g.L.W; x += 2)
    for (int z = 1; z < 8; ++z) {
      arena(1, "0");
      if (g.L.cell[z][x] != C_PIT || g.L.cell[z + 1][x] == C_PIT || level_blocks(&g.L, x, z + 1, 0.0f, PL_STEP, BODY_WALK)) continue;
      const Vec3 p = cell_center(&g.L, x, z + 1) + v3(0, 0, -0.3f);
      for (const int act : ACTS) {
        arena(1, "0");
        put(0, p);
        g.boss.pos = p + v3(0, 0, 4.5f);
        if (!level_body_ok(&g.L, g.boss.pos.x, g.boss.pos.z, 0.0f, boss_r(g), PL_STEP, BODY_WALK | BODY_PIT) || !boss_force_act(g, act)) continue;
        n++;
        for (int t = 0; t < 220; ++t) {
          hit += step_hits().blow[0];
          in += over_hole(0);
        }
      }
    }
  snprintf(buf, sizeof(buf), "eroi fermi sull'orlo del vuoto, ogni mossa: %d scene, %d colpi, nel vuoto %d", n, hit, in);
  EXPECT(n >= 12 && hit >= 8 && in == 0, buf);
}

TEST_CASE("5) nessun colpo senza il suo segno sotto l'eroe da almeno mezzo secondo, o un'onda che si vede arrivare (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  put(0, on_ring(5.5f, 0.3f));
  put(1, on_ring(7.0f, 2.6f));
  const Vec3 mid = g.boss.pos + v3(0, 0, 3.0f);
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
    for (int i = 0; i < 2; ++i)                         // (the two who stand: pushed too far they go back)
      if (dist2d(g.pl[i].pos, mid) > 11.0f) put(i, mid + dir_yaw(2.0f * (float)i) * 6.0f);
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
        // (a wave comes out of the blow of the stomp, itself marked more than a second before)
        if (!m.alive || m.t < (m.kind == MK_WAVE ? 8 : 24)) continue;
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

TEST_CASE("6) nessun danno inevitabile: due eroi che passeggiano, 0,3 s dopo che un segno compare ne escono per la via piu' corta e saltano le onde: nemmeno un "
          "colpo in ogni fase, e mai chiusi nel ghiaccio") {
  for (int st = 0; st < 3; ++st) {
    arena(2, "02");
    put(0, on_ring(6.0f, 0.3f));
    put(1, on_ring(7.0f, 2.6f));
    const Vec3 mid = cell_center(&g.L, 20, 18);
    uint32_t lcg = 777u + (uint32_t)st;
    float yaw[2] = { 0.0f, 0.0f };
    int hits = 0, left = 0, falls = 0, moves = 0, prev = -1, waves = 0, iced = 0;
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
        const float dist = dist2d(p.pos, g.boss.pos), k = clampf((5.5f - dist) * 0.3f, 0.0f, 1.2f), far = dist2d(p.pos, mid);
        Vec3 q = dir_yaw(yaw[i]) + normalize(v3(p.pos.x - g.boss.pos.x, 0.0f, p.pos.z - g.boss.pos.z)) * k;
        if (far > 8.0f) q = q + normalize(v3(mid.x - p.pos.x, 0.0f, mid.z - p.pos.z)) * ((far - 8.0f) * 0.5f);   // (not into the corners)
        const Vec3 mate = g.pl[1 - i].pos;                 // (never so far apart that the camera holds them back)
        if (dist2d(mate, p.pos) > 13.0f) q = q + normalize(v3(mate.x - p.pos.x, 0.0f, mate.z - p.pos.z)) * 1.5f;
        q = q * (1.0f / fmaxf(0.01f, sqrtf(q.x * q.x + q.z * q.z)));
        bool ok = f % 90 < 60;
        for (float s = 0.2f; s < 1.0f && ok; s += 0.2f) ok = room(p.pos + q * s, PL_R + 0.1f) && !in_marks(p.pos + q * s, PL_R + 0.1f, 18);
        if (ok) { g_pads[i].lx = 0.6f * q.x; g_pads[i].ly = 0.6f * q.z; }
      }
      if (g.boss.act != prev) {
        moves += g.boss.act == YA_ROLL || g.boss.act == YA_BREATH || g.boss.act == YA_STOMP || g.boss.act == YA_BALLS;
        waves += g.boss.act == YA_STOMP;
      }
      prev = g.boss.act;
      const Hits h = step_hits();
      for (int i = 0; i < 2; ++i) {
        falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
        iced += g.pl[i].iced == ICED_T - 1;
        if (h.blow[i] && !hits++)
          snprintf(first, sizeof(first), " (il primo G%d a %.1f %.1f al fotogramma %d, azione %d al %d)", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, f, g.boss.act,
                   g.boss.act_t);
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "fase %d, %d mosse in 200 s (%d pestoni): usciti da %d segni, colpi presi %d%s, chiusi nel ghiaccio %d, nel vuoto %d", st + 1, moves, waves, left, hits, first, iced, falls);
    EXPECT(moves >= 40 && waves >= 8 && left >= 40 && hits == 0 && iced == 0 && falls == 0, buf);
  }
}

TEST_CASE("7) a 2/3 e a 1/3: le carte, poi LO YETI GELA TUTTO! e le grandi chiazze di ghiaccio liscio in mezzo all'arena, piu' la seconda volta") {
  open_game(save_dir("fasi"));
  arena(2, "01");
  game_set_cards_enabled(g, true);
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(6.0f, 1.2f));
  bool ok = true;
  int ice[2] = { 0, 0 };
  char what[2][64] = { "", "" };
  for (int st = 1; st <= 2; ++st) {
    for (int i = 0; i < MAX_MARKERS; ++i) g.mk[i].alive = false;
    g.boss.hp = g.boss.hp_max * (st == 1 ? 0.6f : 0.3f);
    int f = 0;
    for (; f < 1500 && !g.cards_open; ++f) { keep_alive(); step(); }
    ok &= g.cards_open && g.boss.stage == st - 1;                  // the cards first, the roar after them
    for (int i = 0; i < MAX_MARKERS; ++i) g.mk[i].alive = false;
    choose_cards();
    for (f = 0; f < 300 && g.boss.act != YA_ROAR; ++f) { keep_alive(); step(); }
    ok &= g.boss.act == YA_ROAR && g.boss.stage == st;
    snprintf(what[st - 1], sizeof(what[0]), "%.60s", g.msg);
    ice[st - 1] = ice_patches();
    for (f = 0; f < 200; ++f) { keep_alive(); step(); }
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "\"%s\", \"%s\": %d chiazze, poi %d", what[0], what[1], ice[0], ice[1]);
  EXPECT(ok && !strcmp(what[0], "LO YETI GELA TUTTO!") && !strcmp(what[1], what[0]) && ice[0] == 4 && ice[1] == 6, buf);
}

TEST_CASE("8) mai bloccato: 20000 fotogrammi con due eroi automatici, una mossa dopo l'altra; aspetta chi e' in aria senza comandi, ma non per sempre") {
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
    if (g.boss.act != prev) moves += g.boss.act != YA_WALK && g.boss.act != YA_REST;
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
  for (; wait < 600 && g.boss.act == YA_WALK; ++wait) {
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

TEST_CASE("9) i giocatori automatici lo battono: in 4, in 2 e da soli, anche con Rotolo, in un tempo vicino a quello degli altri boss") {
  struct Group { int n; const char* chars; int lo, hi; };
  static const Group G[] = { { 4, "0123", 3600, 9000 }, { 4, "4567", 3600, 9000 }, { 2, "01", 4300, 10800 }, { 2, "07", 4300, 10800 }, { 1, "0", 4800, 14400 }, { 1, "7", 4800, 16000 } };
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

TEST_CASE("10) un eroe che sta fermo perde tutte le vite; la stessa lotta due volte, fotogramma per fotogramma") {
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
    game_quick_start(g, boss_map(), 3, "027");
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
  snprintf(buf, sizeof(buf), "6000 fotogrammi con 3 giocatori automatici (Rotolo compreso) e le carte: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

TEST_CASE("11) sconfitto, il suo messaggio si legge prima di MAPPA COMPLETATA!: la prima volta \"Rotolo si unisce a voi!\", poi \"sulla rupe torna il silenzio\"; niente "
          "colpi dopo, nemmeno dalle palle in volo o dalle onde") {
  open_game(save_dir("sconfitta"));
  const int wait = BOSSES[BOSS_YETI].done_wait;
  char big[2][64], small[2][64], last[2][64];
  int done[2], shown[2] = { 0, 0 };
  float hurt = 0.0f;
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, on_ring(6.0f, 0.0f));
    put(1, on_ring(7.0f, 0.5f));
    boss_force_act(g, k ? YA_STOMP : YA_BALLS);
    step(k ? STOMP_WIND + 10 : 40);                     // (snowballs on their way, a wave running)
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
  EXPECT(!strcmp(big[0], "LO YETI È SCONFITTO!") && !strcmp(small[0], "Rotolo si unisce a voi!") && !strcmp(small[1], "sulla rupe torna il silenzio") && done[0] == wait &&
             done[1] == wait && shown[0] == wait && shown[1] == wait && !strcmp(last[0], "MAPPA COMPLETATA!") && hurt == 0.0f,
         buf);
}

// Dynamic triangles of the yeti now (what the frame draws with it and not without it, but the flat marks).
static int yeti_tris(void) {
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

TEST_CASE("12) quanti triangoli e quanto copre: al piu' 2.600 in ogni posa; nelle lotte gli eroi e i cerchi restano in vista") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, seen[YA_COUNT] = { 0 };
  view_camera(v, g, CAM_CUT_PLAY);
  if (getenv("PEZZI")) yeti_tris();
  for (int f = 0; f < 9000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    b.hp = b.hp_max * (f < 3000 ? 1.0f : (f < 6000 ? 0.6f : 0.3f));
    if (f % 2000 == 1500) boss_force_act(g, YA_DAZED);
    step();
    if (g.cards_open) choose_cards();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = yeti_tris();
    if (b.act >= 0 && b.act < YA_COUNT) seen[b.act]++;
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  b.hp = 0.0f;
  int dead = 0;
  for (int f = 0; f < 90; ++f) {
    step();
    const int t = f % 10 ? 0 : yeti_tris();
    dead = t > dead ? t : dead;
  }
  bool all = true;
  if (getenv("PEZZI")) for (int a = 0; a < YA_COUNT; ++a) printf("  azione %d: %d\n", a, seen[a]);
  for (int a = 0; a < YA_COUNT; ++a) all &= seen[a] > 0;
  snprintf(buf, sizeof(buf), "lo yeti: da %d a %d triangoli, sconfitto %d; ogni mossa vista %d", least, most, dead, (int)all);
  EXPECT(least >= 300 && most <= 2600 && dead > 0 && dead <= 2600 && all, buf);
  // Its body (1.1 m wide up to its shoulders, 2.6 m, then narrower) between the camera and a hero, or a circle, in a fight.
  game_init(g);
  game_quick_start(g, boss_map(), 4, "0127");
  int looks = 0, hidden = 0, circles = 0, chid = 0;
  auto hides = [&](const Camera& c, Vec3 q) {
    const Vec3 d = q - c.eye;
    const float len = length(d);
    for (float s = 0.0f; s < len - 0.05f; s += 0.05f) {
      const Vec3 p = c.eye + d * (s / len);
      const float y = p.y - g.boss.pos.y;
      if (y < 2.6f && dist2d(p, g.boss.pos) < 1.1f) return true;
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
  EXPECT(looks > 2000 && hidden * 25 <= looks && chid * 10 <= circles + 9, buf);
}

TEST_CASE("13) i suoi messaggi stanno nei 600 pixel della fascia in mezzo, in ogni lingua") {
  static const char* const BIG[3] = { "LO YETI È SCONFITTO!", "LO YETI GELA TUTTO!", "LO YETI È STORDITO!" };
  static const char* const SMALL[4] = { "sulla rupe torna il silenzio", "Rotolo si unisce a voi!", "attenti: si scivola!", "colpitelo adesso!" };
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

// Three heroes round it, invulnerable; the yeti in the stage st.
static void scene(int st = 0) {
  arena(3, "017");
  put(0, on_ring(6.0f, 0.3f));
  put(1, on_ring(6.5f, 1.4f));
  put(2, on_ring(6.5f, -0.9f));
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
  shot("01_cammina");
  portrait("p01_cammina");
  portrait("p02_di_lato", 1.3f, 3.5f);
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("02_schermo_console");
  view_set_hdmi(v, true);
  scene();
  boss_force_act(g, YA_ROLL);
  step(YETI_ROLL_WIND - 20);
  shot("03_valanga_segnata");
  portrait("p03_valanga");
  step(50);
  shot("04_valanga");
  portrait("p04_rotola");
  scene();
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 0;
  boss_force_act(g, YA_BREATH);
  step(BREATH_WIND - 6);
  shot("05_soffio_segnato");
  portrait("p05_inspira");
  step(12);
  shot("06_soffio");
  portrait("p06_soffia");
  scene();
  boss_force_act(g, YA_STOMP);
  step(44);
  portrait("p07_salta");
  step(40);
  shot("07_pestone");
  scene(1);
  boss_force_act(g, YA_BALLS);
  step(50);
  shot("08_palle");
  portrait("p08_palle");
  scene();
  g.boss.hp = g.boss.hp_max * 0.6f;
  boss_force_act(g, YA_ROAR);
  step(40);
  shot("09_gela_tutto");
  portrait("p09_ruggito");
  scene();
  boss_force_act(g, YA_DAZED);
  step(60);
  shot("10_stordito");
  portrait("p10_stordito");
  scene();
  g.boss.hp = 0.0f;
  step(40);
  shot("11_sconfitto");
  portrait("p11_sconfitto");
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

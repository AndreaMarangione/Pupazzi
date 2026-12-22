// Tests of the boss of Neptune, the Kraken (0.14: see docs/pianeti/nettuno.md and the head of game/sim/worlds/nettuno_kraken.cpp): it lies
// under the water, where nothing reaches it, and fights with its tentacles round the pit; each one beaten costs it some health, without
// them it comes up stunned (every hit counts half as much again) and then they come back; the ink hurts a little and slows; every blow
// is marked before it comes; heroes who walk out of the marks 0.3 s after they appear take nothing, in every phase; at 2/3 and at 1/3
// the cards, then "IL KRAKEN SMUOVE IL MARE!", one tentacle more and the currents that turn; never stuck; beaten by 1, 2 and 4 bots, with
// Marea too; a hero who stands still loses all lives; its message is read before "MAPPA COMPLETATA!"; it does not hide the heroes; at
// most 2,600 triangles; the same fight twice; its messages fit in every language.
//   make build/native/test_nettuno_boss && ./build/native/test_nettuno_boss [--immagini DIR] [--lotte [N]] [--ritardo F]
//                                                                          [--solo HEROES] [--traccia N]   (see boss_test.h)
#define BT_WORLD WORLD_NETTUNO
#define BT_BOSS BOSS_KRAKEN
#define BT_ACTS KA_COUNT
#define BT_BASE "/tmp/pupazzi_test_nettuno_boss_XXXXXX"
#include "game/sim/worlds/nettuno.h"
using namespace nettuno;
#include "boss_test.h"

static int arms(void) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].type == MO_TENTACOLO;
  return n;
}
static int marks(int kind, int pool = -1) {
  int n = 0;
  for (int k = 0; k < MAX_MARKERS; ++k) n += g.mk[k].alive && g.mk[k].kind == kind && (pool < 0 || g.mk[k].pool == pool);
  return n;
}
static bool tentacles_out(int frames = 400) {
  int f = 0;
  for (; f < frames && arms() == 0; ++f) keep_alive(), step();
  return arms() > 0;
}
static void arms_down(void) {
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].type == MO_TENTACOLO) damage_monster(g, k, 100000.0f, 0, v3(0, 0, 1), 0.0f, false);
}

TEST_CASE("1) l'arena: la fossa in mezzo e il cerchio di correnti ferme; il Kraken sott'acqua, dove niente lo ferisce; quattro tentacoli attorno alla fossa, sulla terra, lontani l'uno "
          "dall'altro") {
  EXPECT(arena(1, "0"), "l'arena del Kraken con un eroe");
  const Boss& b = g.boss;
  int pits = 0;
  for (int z = 0; z < g.L.H; ++z)
    for (int x = 0; x < g.L.W; ++x) pits += g.L.cell[z][x] == C_PIT;
  const float hp = b.hp;
  damage_boss(g, 50.0f, 0, false);
  const bool safe = b.hp == hp && b.under;
  const bool out = tentacles_out();
  float lo = 99.0f, hi = 0.0f, gap = 99.0f;
  int in = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.type != MO_TENTACOLO) continue;
    const float d = dist2d(m.pos, b.pos);
    lo = fminf(lo, d);
    hi = fmaxf(hi, d);
    in += level_hole_at(&g.L, m.pos.x, m.pos.z);
    for (int q = 0; q < k; ++q)
      if (g.mo[q].alive && g.mo[q].type == MO_TENTACOLO) gap = fminf(gap, dist2d(m.pos, g.mo[q].pos));
  }
  snprintf(buf, sizeof(buf), "%d caselle di fossa, %d di corrente (%s); sott'acqua non lo ferisce niente %d; %d tentacoli tra %.1f e %.1f m dal centro, il piu' vicino a un altro a %.1f m, nella fossa %d", pits,
           g.L.flow_cells, g.tide == TIDE_HELD ? "ferme" : "IN MOTO", (int)safe, arms(), (double)lo, (double)hi, (double)gap, in);
  EXPECT(pits > 12 && g.L.flow_cells > 60 && g.tide == TIDE_HELD && safe && out && arms() == 4 && lo > 2.5f && hi < 6.5f && gap > 3.0f && in == 0, buf);
}

TEST_CASE("2) ogni tentacolo abbattuto gli costa vita; senza tentacoli viene a galla stordito: 7 secondi in cui ogni colpo vale una volta e mezza; poi torna giu' e i tentacoli rispuntano") {
  arena(1, "0");
  tentacles_out();
  const float hp = g.boss.hp;
  int k = 0;
  while (!g.mo[k].alive || g.mo[k].type != MO_TENTACOLO) ++k;
  damage_monster(g, k, 100000.0f, 0, v3(0, 0, 1), 0.0f, false);
  const float one = (hp - g.boss.hp) / g.boss.hp_max;
  arms_down();
  int rise = 0, up = 0, down = 0;
  float took = 0.0f;
  for (int f = 0; f < 1200; ++f) {
    keep_alive();
    step();
    rise += g.boss.act == KA_RISE;
    if (g.boss.act == KA_UP && !up) {
      const float h = g.boss.hp;
      damage_boss(g, 10.0f, 0, false);
      took = h - g.boss.hp;
    }
    up += g.boss.act == KA_UP;
    down += up > 0 && arms() == 0 && g.boss.act != KA_UP;
    if (up > 0 && arms() > 0) break;
  }
  snprintf(buf, sizeof(buf), "un tentacolo gli costa il %.1f%% della vita; emerge in %d fotogrammi, resta %d (un colpo da 10 gli fa %.0f); i tentacoli tornano dopo altri %d (%d)", (double)(one * 100.0f), rise, up,
           (double)took, down, arms());
  EXPECT(fabsf(one - 0.03f) < 0.002f && abs(rise - KRAKEN_RISE_T) <= 2 && abs(up - KRAKEN_UP_T) <= 2 && fabsf(took - 10.0f * KRAKEN_UP_K) < 0.01f && arms() == 4 && down < 200, buf);
}

TEST_CASE("3) l'inchiostro: segnato prima; chi resta prende poco e nella pozza rallenta (Marea no), chi esce niente") {
  const float k = diff_dmg(g);
  float hit[2] = { 0, 0 };
  int slow[3] = { 0, 0, 0 }, pools = 0;
  bool marked = true;
  for (int how = 0; how < 3; ++how) {
    arena(1, how == 2 ? "8" : "0");
    tentacles_out();
    for (int q = 0; q < MAX_MONSTERS; ++q)
      if (g.mo[q].alive) g.mo[q].cd = 100000;
    const Vec3 at = on_ring(8.0f, 0.2f);
    put(0, at);
    g.boss.cd = 1;
    int seen = -1;
    for (int f = 0; f < 150; ++f) {
      memset(&g_pads[0], 0, sizeof(Pad));
      Vec3 d;
      if (how == 1 && way_out(0, 15, &d) > 0) pad_to(0, d.x, d.z);
      if (marks(MK_LOB) && seen < 0) seen = f;
      const Hits h = step_hits();
      if (h.dmg[0] > 0.0f) {
        if (how < 2) hit[how] += h.dmg[0];
        marked &= seen >= 0 && f - seen >= 24;
      }
      slow[how] += g.pl[0].chill_t > 0;
      pools = marks(MK_POOL, POOL_INK) > pools ? marks(MK_POOL, POOL_INK) : pools;
      g.boss.cd = 1000;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "chi resta prende %.0f (%.0f) e rallenta per %d fotogrammi (Marea %d); chi esce %.0f; pozze %d; segnato mezzo secondo prima %d", (double)hit[0], (double)(8.0f * k), slow[0], slow[2],
           (double)hit[1], pools, (int)marked);
  EXPECT(fabsf(hit[0] - 8.0f * k) < 0.05f && hit[1] == 0.0f && slow[0] > 40 && slow[2] == 0 && pools >= 1 && marked, buf);
}

TEST_CASE("4) nessun colpo senza il suo segno sotto l'eroe da almeno mezzo secondo (due eroi fermi, due che vagano, tre fasi)") {
  arena(4, "0123");
  put(0, on_ring(5.5f, 0.3f));
  put(1, on_ring(7.0f, 2.6f));
  const Vec3 mid = g.boss.pos + v3(0, 0, 3.0f);
  tentacles_out();
  static Marker before[4][MAX_MARKERS];                // (the last four frames: a circle goes a frame or two before what falls on a block)
  memset(before, 0, sizeof(before));
  uint32_t lcg = 12345u;
  int hits = 0, bad = 0, fans = 0, lanes = 0, circles = 0, falls = 0;
  const int frames = 15000;
  char why[200] = "";
  for (int f = 0; f < frames; ++f) {
    g.boss.hp = g.boss.hp_max * (f < frames / 3 ? 1.0f : (f < 2 * frames / 3 ? 0.6f : 0.3f));
    if (f % (frames / 3) == 0 && f) arms_down();                     // (the next phase begins when it comes up)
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
        if (!m.alive || m.t < 24) continue;
        if (m.kind == MK_SWEEP && in_mark(m, at[i], PL_R + 0.3f)) { marked = true; fans++; }
        else if ((m.kind == MK_LOB || m.kind == MK_LANE) && m.t >= 30 && in_mark(m, at[i], PL_R + 0.3f)) { marked = true; (m.kind == MK_LOB ? circles : lanes)++; }
      }
      if (!marked && !bad++) snprintf(why, sizeof(why), " (G%d al fotogramma %d, azione %d al %d)", i + 1, f, g.boss.act, g.boss.act_t);
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "%d colpi in %d fotogrammi: corsie %d, cerchi %d, settori %d, senza segno %d%s; nella fossa %d", hits, frames, lanes, circles, fans, bad, why, falls);
  EXPECT(hits >= 60 && lanes > 0 && circles > 0 && fans > 0 && bad == 0 && falls == 0, buf);
}

TEST_CASE("5) nessun danno inevitabile: due eroi che passeggiano, 0,3 s dopo che un segno compare ne escono per la via piu' corta: nemmeno un colpo in ogni fase, e mai "
          "presi da un tentacolo") {
  for (int st = 0; st < 3; ++st) {
    arena(2, "02");
    put(0, on_ring(6.0f, 0.3f));
    put(1, on_ring(7.0f, 2.6f));
    const Vec3 mid = g.boss.pos;
    g.boss.stage = g.boss_thirds = st;
    if (st) tide_call(g, 18);
    tentacles_out();
    uint32_t lcg = 777u + (uint32_t)st;
    float yaw[2] = { 0.0f, 0.0f };
    int hits = 0, left = 0, falls = 0, moves = 0, grabs = 0;
    uint64_t prev = 0;
    bool was_in[2] = { false, false };
    Vec3 way[2] = { v3(0, 0, 0), v3(0, 0, 0) };
    char first[160] = "";
    for (int f = 0; f < 12000; ++f) {
      g.boss.stage = g.boss_thirds = st;
      g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
      keep_alive();
      for (int i = 0; i < 2; ++i) {
        memset(&g_pads[i], 0, sizeof(Pad));
        const Player& p = g.pl[i];
        Vec3 d = v3(0, 0, 0);
        const int w = way_out(i, 18, &d, was_in[i] ? &way[i] : 0);      // (a way chosen is kept: no dithering in the middle of a lane)
        way[i] = d;
        left += w != 0 && !was_in[i];
        was_in[i] = w != 0;
        if (w > 0) { pad_to(i, d.x, d.z); continue; }
        if (w != 0) continue;
        if (f % 45 == 0) {
          lcg = lcg * 1664525u + 1013904223u;
          yaw[i] = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
        }
        const float dist = dist2d(p.pos, g.boss.pos), k = clampf((7.0f - dist) * 0.4f, 0.0f, 1.2f), far = dist2d(p.pos, mid);
        Vec3 q = dir_yaw(yaw[i]) + normalize(v3(p.pos.x - g.boss.pos.x, 0.0f, p.pos.z - g.boss.pos.z)) * k;
        if (far > 9.0f) q = q + normalize(v3(mid.x - p.pos.x, 0.0f, mid.z - p.pos.z)) * ((far - 9.0f) * 0.5f);   // (not into the corners)
        const Vec3 mate = g.pl[1 - i].pos;                 // (never so far apart that the camera holds them back)
        if (dist2d(mate, p.pos) > 13.0f) q = q + normalize(v3(mate.x - p.pos.x, 0.0f, mate.z - p.pos.z)) * 1.5f;
        q = q * (1.0f / fmaxf(0.01f, sqrtf(q.x * q.x + q.z * q.z)));
        bool ok = f % 90 < 60;
        for (float s = 0.2f; s < 1.0f && ok; s += 0.2f) ok = room(p.pos + q * s, PL_R + 0.1f) && walkable(p.pos + q * s, 0.0f) && !in_marks(p.pos + q * s, PL_R + 0.1f, 18);
        if (ok) { g_pads[i].lx = 0.6f * q.x; g_pads[i].ly = 0.6f * q.z; }
      }
      uint64_t busy = 0;
      for (int q = 0; q < MAX_MONSTERS; ++q)
        busy |= g.mo[q].alive && g.mo[q].type == MO_TENTACOLO && (g.mo[q].state == TE_LASH || g.mo[q].state == TE_SWEEP || g.mo[q].state == TE_GRAB) ? 1ull << q : 0;
      for (int q = 0; q < MAX_MONSTERS; ++q) moves += (int)(((busy & ~prev) >> q) & 1);
      prev = busy;
      const Hits h = step_hits();
      for (int i = 0; i < 2; ++i) {
        falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
        grabs += g.pl[i].held == HELD_T - 1;
        if (h.blow[i] && !hits++)
          snprintf(first, sizeof(first), " (il primo G%d a %.1f %.1f al fotogramma %d, azione %d al %d)", i + 1, (double)g.pl[i].pos.x, (double)g.pl[i].pos.z, f, g.boss.act,
                   g.boss.act_t);
      }
    }
    memset(g_pads, 0, sizeof(g_pads));
    snprintf(buf, sizeof(buf), "fase %d, %d mosse in 200 s : usciti da %d segni, colpi presi %d%s, presi da un tentacolo %d, nella fossa %d", st + 1, moves, left, hits, first, grabs, falls);
    EXPECT(moves >= 40 && left >= 40 && hits == 0 && grabs == 0 && falls == 0, buf);
  }
}

TEST_CASE("6) a 2/3 e a 1/3: le carte, poi IL KRAKEN SMUOVE IL MARE!, un tentacolo in piu' ogni volta e le correnti che girano attorno alla fossa e ogni tanto si invertono") {
  open_game(save_dir("fasi"));
  arena(2, "01");
  game_set_cards_enabled(g, true);
  put(0, on_ring(8.0f, 0.3f));
  put(1, on_ring(8.0f, 1.2f));
  tentacles_out();
  bool ok = true;
  int n[2] = { 0, 0 }, turned = 0;
  char what[2][64] = { "", "" };
  for (int st = 1; st <= 2; ++st) {
    arms_down();
    int f = 0;
    for (; f < 300 && g.boss.act != KA_UP; ++f) { keep_alive(); step(); }
    g.boss.hp = g.boss.hp_max * (st == 1 ? 0.6f : 0.3f);
    for (f = 0; f < 1500 && !g.cards_open; ++f) { keep_alive(); step(); }
    ok &= g.cards_open && g.boss.stage == st - 1;                  // the cards first, the roar after them
    choose_cards();
    for (f = 0; f < 400 && g.boss.act != KA_ROAR; ++f) { keep_alive(); step(); }
    ok &= g.boss.act == KA_ROAR && g.boss.stage == st;
    snprintf(what[st - 1], sizeof(what[0]), "%.60s", g.msg);
    ok &= tentacles_out(600);
    n[st - 1] = arms();
    const int t0 = g.tide_turned;
    for (f = 0; f < 1500; ++f) {
      keep_alive();
      step();
      turned += g.tide_turned != t0 && g.tide == TIDE_RUN;
    }
    put(0, on_ring(8.0f, 0.3f));
    put(1, on_ring(8.0f, 1.2f));
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "\"%s\", \"%s\": %d tentacoli, poi %d; le correnti dopo il ruggito girano anche dall'altra parte (%d fotogrammi)", what[0], what[1], n[0], n[1], turned);
  EXPECT(ok && !strcmp(what[0], "IL KRAKEN SMUOVE IL MARE!") && !strcmp(what[1], what[0]) && n[0] == 5 && n[1] == 6 && turned > 60, buf);
}

TEST_CASE("7) mai bloccato: 20000 fotogrammi con due eroi automatici, sempre di nuovo giu', su, stordito") {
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
    if (g.boss.act != prev) moves += g.boss.act == KA_UP;
    still = g.boss.act == prev ? still + 1 : 0;
    prev = g.boss.act;
    longest = still > longest ? still : longest;
    for (int i = 0; i < 2; ++i) falls += level_hole_at(&g.L, g.pl[i].pos.x, g.pl[i].pos.z);
  }
  snprintf(buf, sizeof(buf), "a galla %d volte, al piu' %d fotogrammi nello stesso stato, nella fossa %d", moves, longest, falls);
  EXPECT(moves >= 8 && longest <= 3000 && falls == 0, buf);
  open_game(save_dir("prove"));
}

TEST_CASE("8) i giocatori automatici lo battono: in 4, in 2 e da soli, anche con Marea, in un tempo vicino a quello degli altri boss") {
  struct Group { int n; const char* chars; int lo, hi; };
  static const Group G[] = { { 4, "0123", 3600, 9000 }, { 4, "4568", 3600, 9000 }, { 2, "01", 4300, 12600 }, { 2, "08", 4300, 12600 }, { 1, "0", 4800, 14400 }, { 1, "8", 4800, 16000 } };
  game_set_cards_enabled(g, true);
  for (const Group& gr : G) {
    open_fight_game(gr.chars, 0);
    const Fight r = fight(gr.n, gr.chars, 40000, 0);
    print_fight(gr.n, gr.chars, 0, r);
    snprintf(buf, sizeof(buf), "%d giocatori (%s): battuto in %.1f minuti (tra %.1f e %.1f), nella fossa %d, mappe da capo %d", gr.n, gr.chars, (double)r.beaten / 3600.0,
             gr.lo / 3600.0, gr.hi / 3600.0, r.falls, r.restarts);
    EXPECT(r.won && r.beaten >= gr.lo && r.beaten <= gr.hi && r.falls == 0 && r.restarts == 0 && r.exposed >= 3, buf);
  }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("9) un eroe che sta fermo perde tutte le vite; la stessa lotta due volte, fotogramma per fotogramma") {
  arena(1, "0");
  put(0, on_ring(8.0f, 0.0f));
  int f = 0;
  for (; f < 8 * 3600 && g.restarts == 0; ++f) step();
  snprintf(buf, sizeof(buf), "da solo, fermo senza sparare: vite finite e mappa da capo dopo %.1f minuti (cadute %d)", (double)f / 3600.0, g.deaths);
  EXPECT(g.restarts == 1 && f < 6 * 3600, buf);
  uint64_t h[2] = { 0, 0 };
  game_set_cards_enabled(g, true);
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    game_init(g);
    game_quick_start(g, boss_map(), 3, "028");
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
  snprintf(buf, sizeof(buf), "6000 fotogrammi con 3 giocatori automatici (Marea compresa) e le carte: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

TEST_CASE("10) sconfitto, il suo messaggio si legge prima di MAPPA COMPLETATA!: la prima volta \"Marea si unisce a voi!\", poi \"nell'abisso torna la calma\"; niente "
          "colpi dopo, nemmeno dall'inchiostro in volo o dai tentacoli") {
  open_game(save_dir("sconfitta"));
  const int wait = BOSS_DONE_WAIT;
  char big[2][64], small[2][64], last[2][64];
  int done[2], shown[2] = { 0, 0 };
  float hurt = 0.0f;
  for (int k = 0; k < 2; ++k) {
    arena(2, "01");
    put(0, on_ring(8.0f, 0.0f));
    put(1, on_ring(8.0f, 0.5f));
    tentacles_out();
    for (int q = 0; q < MAX_MONSTERS; ++q)
      if (g.mo[q].alive) g.mo[q].cd = 0;
    g.boss.cd = 1;
    step(20 + 10 * k);                                  // (ink on its way, a tentacle about to strike)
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
  EXPECT(!strcmp(big[0], "IL KRAKEN È SCONFITTO!") && !strcmp(small[0], "Marea si unisce a voi!") && !strcmp(small[1], "nell'abisso torna la calma") && done[0] == wait &&
             done[1] == wait && shown[0] == wait && shown[1] == wait && !strcmp(last[0], "MAPPA COMPLETATA!") && hurt == 0.0f,
         buf);
}

// Dynamic triangles of the Kraken now (what the frame draws with it and not without it, but the flat marks).
static int kraken_tris(void) {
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

TEST_CASE("11) quanti triangoli e quanto copre: al piu' 2.600 in ogni posa; nelle lotte gli eroi e i cerchi restano in vista") {
  arena(2, "01");
  Boss& b = g.boss;
  int most = 0, least = 1 << 30, seen[KA_COUNT] = { 0 };
  tentacles_out();
  view_camera(v, g, CAM_CUT_PLAY);
  if (getenv("PEZZI")) kraken_tris();
  for (int f = 0; f < 9000; ++f) {
    keep_alive();
    for (int i = 0; i < 2; ++i) g.pl[i].invuln = 100;
    b.hp = b.hp_max * (f < 3000 ? 1.0f : (f < 6000 ? 0.6f : 0.3f));
    if (f % 1500 == 300) arms_down();
    step();
    if (g.cards_open) choose_cards();
    if (f % 6) continue;
    view_camera(v, g, CAM_CUT_PLAY);
    const int t = kraken_tris();
    if (b.act >= 0 && b.act < KA_COUNT) seen[b.act]++;
    most = t > most ? t : most;
    least = t < least ? t : least;
  }
  b.hp = 0.0f;
  int dead = 0;
  for (int f = 0; f < 90; ++f) {
    step();
    const int t = f % 10 ? 0 : kraken_tris();
    dead = t > dead ? t : dead;
  }
  bool all = true;
  if (getenv("PEZZI")) for (int a = 0; a < KA_COUNT; ++a) printf("  azione %d: %d\n", a, seen[a]);
  for (int a = KA_DEEP; a < KA_COUNT; ++a) all &= seen[a] > 0;
  snprintf(buf, sizeof(buf), "il Kraken: da %d a %d triangoli, sconfitto %d; ogni mossa vista %d", least, most, dead, (int)all);
  EXPECT(most >= 800 && most <= 2600 && dead > 0 && dead <= 2600 && all, buf);
  // Its head (1.7 m wide up to 2.6 m) between the camera and a hero, or a circle, in a fight (when it is up).
  game_init(g);
  game_quick_start(g, boss_map(), 4, "0128");
  int looks = 0, hidden = 0, circles = 0, chid = 0;
  auto hides = [&](const Camera& c, Vec3 q) {
    const Vec3 d = q - c.eye;
    const float len = length(d);
    for (float s = 0.0f; s < len - 0.05f; s += 0.05f) {
      const Vec3 p = c.eye + d * (s / len);
      const float y = p.y - g.boss.pos.y;
      if (y < 2.6f && dist2d(p, g.boss.pos) < 1.7f) return true;
    }
    return false;
  };
  for (int f = 0; f < 12000 && g.boss.alive; ++f) {
    Pad pads[MAX_PLAYERS];
    memset(pads, 0, sizeof(pads));
    game_bot_pads(g, pads, 4);
    game_update(g, pads);
    keep_alive();
    g.boss.hp = g.boss.hp_max * (f < 4000 ? 1.0f : (f < 8000 ? 0.6f : 0.3f));
    view_camera(v, g, f == 0 ? CAM_CUT_PLAY : 0);
    if (f % 5 || f < 120 || g.boss.act != KA_UP) continue;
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
  EXPECT(looks > 800 && hidden * 25 <= looks && chid * 10 <= circles + 9, buf);
}

TEST_CASE("12) i suoi messaggi stanno nei 600 pixel della fascia in mezzo, in ogni lingua") {
  static const char* const BIG[3] = { "IL KRAKEN È SCONFITTO!", "IL KRAKEN SMUOVE IL MARE!", "IL KRAKEN È STORDITO!" };
  static const char* const SMALL[4] = { "nell'abisso torna la calma", "Marea si unisce a voi!", "le correnti girano attorno alla fossa", "colpitelo adesso!" };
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

// Three heroes round it, invulnerable; the Kraken in the stage st, its tentacles out.
static void scene(int st = 0) {
  arena(3, "018");
  put(0, on_ring(8.0f, 0.3f));
  put(1, on_ring(8.5f, 1.2f));
  put(2, on_ring(8.5f, -0.9f));
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  g.boss.stage = g.boss_thirds = st;
  g.boss.hp = g.boss.hp_max * (st == 0 ? 1.0f : (st == 1 ? 0.6f : 0.3f));
  g.boss.target = 0;
  for (int i = 0; i < 3; ++i) g.pl[i].yaw = yaw_of(g.boss.pos.x - g.pl[i].pos.x, g.boss.pos.z - g.pl[i].pos.z);
  tentacles_out();
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  step(60);
  view_camera(v, g, CAM_CUT);
}
static void one_acts(int mv) {
  for (int q = 0; q < MAX_MONSTERS; ++q)
    if (g.mo[q].alive) g.mo[q].cd = 0, g.mo[q].el_swarm = mv;
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 0;
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  scene();
  shot("01_tentacoli");
  portrait("p01_tentacoli");
  view_set_hdmi(v, false);
  view_camera(v, g, CAM_CUT);
  shot("02_schermo_console");
  view_set_hdmi(v, true);
  scene();
  one_acts(0);
  step(26);
  shot("03_frustata");
  scene();
  one_acts(1);
  step(30);
  shot("04_spazzata");
  scene();
  put(0, on_ring(6.5f, 0.3f));
  one_acts(2);
  for (int f = 0; f < 200 && g.pl[0].held <= 0 && g.pl[1].held <= 0 && g.pl[2].held <= 0; ++f) step();
  step(30);
  shot("05_presa");
  portrait("p05_presa");
  scene(2);
  g.boss.cd = 1;
  step(30);
  shot("06_inchiostro");
  step(60);
  shot("07_pozze");
  scene();
  arms_down();
  for (int i = 0; i < 3; ++i) g.pl[i].invuln = 100000;
  step(40);
  shot("08_emerge");
  step(60);
  shot("09_stordito");
  portrait("p09_stordito");
  portrait("p10_di_lato", 1.3f, 3.5f);
  g.boss.hp = g.boss.hp_max * 0.6f;
  for (int f = 0; f < 200 && g.boss.act != KA_ROAR; ++f) step();
  step(40);
  shot("11_ruggito");
  portrait("p11_ruggito");
  scene();
  arms_down();
  step(100);
  g.boss.hp = 0.0f;
  step(40);
  shot("12_sconfitto");
  portrait("p12_sconfitto");
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

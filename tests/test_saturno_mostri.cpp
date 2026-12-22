// Tests of the monsters and of the mini-bosses of Saturn (0.12: see docs/pianeti/saturno.md and the head of game/sim/worlds/saturno.cpp):
// each of them comes out and acts on the three maps, never out of the zone, in the void or in a wall; every blow is marked before it
// comes and strikes whoever stays, not who steps out of the mark (or jumps the pass and the spikes); the pass of the skaters turns back
// once on a wall and on a block of the rings, its two stretches marked together; the slingers' stone breaks into three pieces, each with
// its circle; the shards dart one at a time on the same hero; the colossus breaks into three shards; the king's three passes, the great
// slinger's row of five stones and its slip away, the three cracks of Cassini and its shell; no damage is unavoidable; nobody is pushed
// into the void; the mini-bosses reach a hero wherever they stand; triangles; the bots beat the mini-bosses and finish the maps, with
// Anello too; the same fight twice.
//   make build/native/test_saturno_mostri && ./build/native/test_saturno_mostri [--immagini DIR]
#define BT_WORLD WORLD_SATURNO
#define BT_BOSS BOSS_GUARDIANO
#define BT_ACTS 7
#define BT_BASE "/tmp/pupazzi_test_saturno_mostri_XXXXXX"
#include "game/sim/worlds/saturno.h"
#include "boss_test.h"

using namespace saturno;

static const int TYPES[4] = { MO_PATTINATORE, MO_FROMBOLIERE, MO_SCHEGGIA, MO_COLOSSO };

// An open plain 31 x 21 in place of the first map (PUPAZZI_MAPS): nothing in the way; a wall to the west of the middle, a block of the
// rings to the east, a pocket of void to the south-west.
static const char* const PIANA =
  "nome: Piana\nmondo: saturno\nstile: anelli\nzona 1: schegge 1\nblocco: 26 6 26 13\n---\n"
  "#################################\n"
  "#..............................p#\n"
  "#...............................#\n"
  "#...............................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#...............................#\n"
  "#...............................#\n"
  "#..OOOO.........................#\n"
  "#..OOOO.........................#\n"
  "#..OOOO.........................#\n"
  "#...............................#\n"
  "#.m..........1.2...............m#\n"
  "#............3.4................#\n"
  "#...............................#\n"
  "#################################\n";

static void plain(bool on) {
  char path[200];
  snprintf(path, sizeof(path), "%s/saturno1.txt", save_dir("mappe"));
  if (on) {
    FILE* f = fopen(path, "wb");
    if (f) {
      fputs(PIANA, f);
      fclose(f);
    }
    setenv("PUPAZZI_MAPS", save_dir("mappe"), 1);
  } else {
    unlink(path);
    unsetenv("PUPAZZI_MAPS");
  }
  maps_init();
}

// The middle of the plain (n heroes parked far away at the south-east, still, untouchable but for the first), the block held.
static Vec3 on_plain(int n, const char* chars) {
  field(0, n, chars);
  for (int i = 0; i < g.L.nslides; ++i) g.L.slide[i].state = SLIDE_HELD;
  const Vec3 c = cell_center(&g.L, 15, 10);
  for (int i = 0; i < n; ++i) put(i, c + v3(10.0f + 1.5f * (float)i, 0, 8.0f));
  return c;
}

static int spawn_at(int type, Vec3 p, bool elite = false) {
  int k = -1;
  if (elite) k = miniboss_spawn(g, type);
  else if (monster_spawn(g, type, false, &p))
    for (int j = 0; j < MAX_MONSTERS; ++j)
      if (g.mo[j].alive && g.mo[j].type == type && dist2d(g.mo[j].pos, p) < 0.01f) k = j;
  if (k < 0) return -1;
  Monster& m = g.mo[k];
  m.pos = v3(p.x, 0.0f, p.z);
  m.last_seen = m.way = m.pos;
  m.rise = 0;
  m.cd = m.el_cd = 0;
  return k;
}

static int count(int type) {
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k) n += g.mo[k].alive && g.mo[k].type == type;
  return n;
}
static int marks(int kind) {
  int n = 0;
  for (int k = 0; k < MAX_MARKERS; ++k) n += g.mk[k].alive && g.mk[k].kind == kind;
  return n;
}

TEST_CASE("1) ogni mostro e ogni mini-boss di Saturno esce e agisce per 20 secondi sulle tre mappe, senza uscire dalla zona, entrare nei muri o nel vuoto") {
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < 4; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      int bad = 0, changes = 0, hits = 0, ran = 0;
      for (int map = 0; map < 3; ++map) {
        field(map, 2, "01", e ? 2 : 0);
        const bool ok = e ? miniboss_spawn(g, TYPES[t]) >= 0 : (monster_spawn(g, TYPES[t], false, 0) && monster_spawn(g, TYPES[t], false, 0));
        ran += ok;
        int prev = -1;
        for (int f = 0; f < 1200; ++f) {
          const Hits h = step_hits();
          hits += h.blow[0] + h.blow[1];
          for (int k = 0; k < MAX_MONSTERS; ++k) {
            const Monster& m = g.mo[k];
            if (!m.alive || m.rise > 0) continue;
            int cx, cz;
            const bool in = level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz) && level_zone_at(&g.L, m.pos.x, m.pos.z) == g.zone;
            const bool pit = !MONS[m.type].flying && level_hole_at(&g.L, m.pos.x, m.pos.z);
            bad += !in || pit || !level_body_ok(&g.L, m.pos.x, m.pos.z, 0.0f, 0.15f, PL_STEP, BODY_FLY);
            if (k == 0 && m.state != prev) changes++;
            if (k == 0) prev = m.state;
          }
        }
      }
      snprintf(buf, sizeof(buf), "%s: uscito su %d mappe, %d cambi di stato, %d colpi, fuori posto %d fotogrammi", e ? MONS[TYPES[t]].elite_name : MONS[TYPES[t]].name, ran,
               changes, hits, bad);
      EXPECT(ran == 3 && changes >= 12 && hits >= 2 && bad == 0, buf);
    }
}

// One blow of monster `type` (a mini-boss with elite) at hero 0, 5 m to the south of it (d): how 0 stays, 1 walks out of the marks a
// quarter of a second after they appear, 2 jumps when `when` frames are left.
struct Blow { float hit; int hits, lanes, circles, seen; bool marked, over; };
static Blow blow_scene(int type, bool elite, float d, int how, int frames, bool (*jump)(const Monster&) = 0) {
  Blow r = { 0.0f, 0, 0, 0, -1, true, false };
  const Vec3 c = on_plain(2, "01");
  put(0, c + v3(0, 0, d));
  const int k = spawn_at(type, c, elite);
  if (k < 0) return r;
  g.mo[k].el_swarm = 0;
  for (int f = 0; f < frames; ++f) {
    const int l = marks(MK_LANE), q = marks(MK_LOB);
    r.lanes = l > r.lanes ? l : r.lanes;
    r.circles = q > r.circles ? q : r.circles;
    bool in = false;
    for (int i = 0; i < MAX_MARKERS; ++i) in |= g.mk[i].alive && g.mk[i].kind != MK_BLAST && in_mark(g.mk[i], g.pl[0].pos, PL_R + 0.1f) && g.mk[i].t >= 24;
    if (in && r.seen < 0) r.seen = f;
    memset(&g_pads[0], 0, sizeof(Pad));
    Vec3 u;
    if (how == 1 && way_out(0, 15, &u) > 0) pad_to(0, u.x, u.z);
    if (how == 2 && ((jump && jump(g.mo[k])) || !g.pl[0].grounded)) g_pads[0].btn = 1u << PAD_R2;
    if (how == 0) put(0, c + v3(0, 0, d));
    const Hits h = step_hits();
    if (h.blow[0]) {
      r.hit += h.dmg[0];
      r.hits++;
      r.marked &= in;
      if (how == 0) break;
    }
    r.over |= over_hole(0);
  }
  memset(g_pads, 0, sizeof(g_pads));
  return r;
}

static bool jump_pass(const Monster& m) { return m.state == SKATE_PASS && dist2d(m.pos, g.pl[0].pos) < 3.2f; }
static bool jump_spikes(const Monster& m) { return m.state == COL_CRACK && m.state_t == 18; }

TEST_CASE("2) ogni colpo e' segnato prima di arrivare: chi resta e' colpito, chi esce dal segno (o salta la passata e gli spuntoni) no") {
  plain(true);
  const float k = diff_dmg(g);
  struct Case { const char* what; int type; float d, dmg; int frames; };
  const Case C[4] = { { "la passata del pattinatore", MO_PATTINATORE, 5.0f, 15.0f, 110 }, { "il sasso del fromboliere", MO_FROMBOLIERE, 7.0f, 14.0f, 180 },
                      { "lo scatto della scheggia", MO_SCHEGGIA, 2.6f, 5.0f, 90 }, { "la pestata del colosso", MO_COLOSSO, 2.2f, 22.0f, 100 } };
  for (const Case& c : C) {
    const Blow s = blow_scene(c.type, false, c.d, 0, 400), l = blow_scene(c.type, false, c.d, 1, c.frames);
    snprintf(buf, sizeof(buf), "%s: chi resta prende %.0f (%.0f), dentro un segno da almeno 24 fotogrammi %s; chi esce %.0f", c.what, (double)s.hit, (double)(c.dmg * k),
             s.marked ? "si'" : "NO", (double)l.hit);
    EXPECT(s.hits == 1 && fabsf(s.hit - c.dmg * k) < 0.05f && s.marked && l.hits == 0 && l.seen >= 0, buf);
  }
  const Blow j = blow_scene(MO_PATTINATORE, false, 5.0f, 2, 110, jump_pass);
  // The crack: beyond the circle, along the lane.
  const Blow cr = blow_scene(MO_COLOSSO, false, 5.0f, 0, 400), cj = blow_scene(MO_COLOSSO, false, 5.0f, 2, 110, jump_spikes);
  snprintf(buf, sizeof(buf), "chi salta la passata prende %.0f; la crepa del colosso a 5 m: chi resta %.0f, chi salta gli spuntoni %.0f", (double)j.hit, (double)cr.hit, (double)cj.hit);
  EXPECT(j.hits == 0 && cr.hits == 1 && fabsf(cr.hit - 22.0f * 0.7f * k) < 0.05f && cj.hits == 0, buf);
  plain(false);
}

TEST_CASE("3) il pattinatore: la passata lunga 9 m, contro un muro o un blocco degli anelli rimbalza una volta, i due tratti segnati insieme; poi si ferma") {
  plain(true);
  for (int what = 0; what < 2; ++what) {
    Vec3 c = on_plain(1, "0");
    // Towards the wall in the west (its face at column 7), towards the block in the east (its face at column 25), a little aslant.
    const Vec3 at = what == 0 ? cell_center(&g.L, 11, 8) : cell_center(&g.L, 21, 6), t = at + v3(what == 0 ? -3.0f : 3.0f, 0, what == 0 ? 1.2f : 0.4f);
    put(0, t);
    const int k = spawn_at(MO_PATTINATORE, at);
    (void)c;
    int lanes = 0, f = 0;
    float len = 0.0f, run = 0.0f;
    bool together = true;
    Vec3 p0 = at, turn = at;
    for (; f < 200; ++f) {
      Monster& m = g.mo[k];
      if (m.state == SKATE_CROUCH && lanes == 0) {
        lanes = marks(MK_LANE);
        len = m.el_len;
        turn = m.chain[1];
        int t0 = -1;
        for (int i = 0; i < MAX_MARKERS; ++i)
          if (g.mk[i].alive && g.mk[i].kind == MK_LANE) {
            together &= t0 < 0 || g.mk[i].t == t0;
            t0 = g.mk[i].t;
          }
      }
      p0 = m.pos;
      put(0, t);
      g.pl[0].invuln = 10;
      step_hits();
      if (m.state == SKATE_PASS || (m.state == SKATE_REST && run > 0.0f && dist2d(p0, m.pos) > 0.1f)) run += dist2d(p0, m.pos);
      if (m.state == SKATE_REST) break;
    }
    const Monster& m = g.mo[k];
    snprintf(buf, sizeof(buf), "contro %s: %d corsie segnate insieme (%d), %.1f m in tutto, percorsi %.1f, girata a %.1f m, finisce a %.1f m dal rimbalzo", what ? "un blocco" : "un muro",
             lanes, (int)together, (double)len, (double)run, (double)dist2d(at, turn), (double)dist2d(turn, m.pos));
    EXPECT(lanes == 2 && together && len > 7.0f && len <= PASS_LEN + 0.01f && fabsf(run - len) < 0.4f && dist2d(turn, m.pos) > 1.4f && m.state == SKATE_REST, buf);
  }
  // In the open: a single straight lane.
  const Vec3 c = on_plain(1, "0");
  put(0, c + v3(0, 0, 5.0f));
  spawn_at(MO_PATTINATORE, c);
  int most = 0;
  for (int f = 0; f < 80; ++f) {
    const int n = marks(MK_LANE);
    most = n > most ? n : most;
    g.pl[0].invuln = 10;
    step();
  }
  EXPECT(most == 1, "in campo aperto una corsia sola");
  plain(false);
}

TEST_CASE("4) il fromboliere: il sasso si rompe in tre pezzi, ognuno con il suo cerchio, oltre il punto dove cade; con un eroe addosso si allontana; tira sopra i muri") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  const Vec3 t = c + v3(0, 0, 8.0f);
  put(0, t);
  const int k = spawn_at(MO_FROMBOLIERE, c);
  int stones = 0, pieces = 0, circles = 0, prev = 0, breaks = 0;
  float nearest = 1e9f;
  for (int f = 0; f < 200; ++f) {
    put(0, t);
    g.pl[0].invuln = 10;
    step_hits();
    int st = 0, ic = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) {
      st += g.sh[i].alive && g.sh[i].kind == SK_SLING;
      ic += g.sh[i].alive && g.sh[i].kind == SK_ICE;
    }
    if (prev == 1 && st == 0) breaks++;
    if (ic == 3 && pieces < 3) {
      circles = 0;
      for (int i = 0; i < MAX_MARKERS; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LOB && g.mk[i].t <= 2) circles++, nearest = fminf(nearest, dist2d(g.mk[i].pos, t));
    }
    stones = st > stones ? st : stones;
    pieces = ic > pieces ? ic : pieces;
    prev = st;
  }
  snprintf(buf, sizeof(buf), "%d sasso, rotto %d volta in %d pezzi, %d cerchi, il piu' vicino a %.1f m da dove cade", stones, breaks, pieces, circles, (double)nearest);
  EXPECT(stones == 1 && breaks >= 1 && pieces == 3 && circles == 3 && nearest > STONE_R && nearest < 3.0f, buf);
  // A hero 2 m away: it backs off.
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 2.0f));
  const int k2 = spawn_at(MO_FROMBOLIERE, c);
  g.mo[k2].cd = 100000;
  for (int f = 0; f < 120; ++f) {
    g.pl[0].invuln = 10;
    step();
  }
  const float away = dist2d(g.mo[k2].pos, g.pl[0].pos);
  // Behind the wall: the stone goes over it.
  c = on_plain(1, "0");
  put(0, cell_center(&g.L, 3, 8));
  spawn_at(MO_FROMBOLIERE, cell_center(&g.L, 10, 8));
  float hurt = 0.0f;
  for (int f = 0; f < 260; ++f) {
    put(0, cell_center(&g.L, 3, 8));
    hurt += step_hits().dmg[0];
  }
  (void)k;
  snprintf(buf, sizeof(buf), "con un eroe a 2 m, dopo 2 secondi e' a %.1f m; a un eroe dietro il muro fa %.0f", (double)away, (double)hurt);
  EXPECT(away > 4.0f && hurt > 0.0f, buf);
  plain(false);
}

TEST_CASE("5) le schegge: girano attorno all'eroe e scattano una alla volta su di lui; il colosso sconfitto si rompe in tre schegge") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  put(0, c);
  for (int k = 0; k < 6; ++k) spawn_at(MO_SCHEGGIA, c + dir_yaw(D_TWO_PI * (float)k / 6.0f) * 4.0f);
  int most = 0, darts = 0, two = 0, last = -100;
  float far = 0.0f;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    int aim = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) aim += g.mo[k].alive && g.mo[k].state == SHARD_AIM;
    most = aim > most ? aim : most;
    const Hits h = step_hits();
    if (h.blow[0]) {
      darts++;
      two += f - last < 12;
      last = f;
    }
    if (f > 200)
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].alive) far = fmaxf(far, dist2d(g.mo[k].pos, c));
  }
  snprintf(buf, sizeof(buf), "sei schegge su un eroe fermo per 20 s: %d colpi, mai due insieme (%d), al piu' %d che mirano, sempre entro %.1f m", darts, two, most, (double)far);
  EXPECT(darts >= 8 && two == 0 && most == 1 && far < 7.0f, buf);
  c = on_plain(1, "0");
  const int k = spawn_at(MO_COLOSSO, c);
  damage_monster(g, k, 100000.0f, 0, v3(0, 0, 1), 0.0f, false);
  step();
  const int n = count(MO_SCHEGGIA);
  bool called = true;
  for (int j = 0; j < MAX_MONSTERS; ++j) called &= !g.mo[j].alive || g.mo[j].summoned;
  snprintf(buf, sizeof(buf), "il colosso sconfitto: %d schegge (niente bonus da loro: %d)", n, (int)called);
  EXPECT(n == 3 && called, buf);
  plain(false);
}

TEST_CASE("6) i mini-boss: tre passate di fila e poi il fiatone; cinque sassi in fila e poi la scivolata; tre crepe a ventaglio, il guscio che cade a meta' vita; i "
          "rinforzi a meta' o a 2/3 e a 1/3") {
  plain(true);
  // The king of the skaters.
  Vec3 c = on_plain(1, "0");
  put(0, c + v3(0, 0, 6.0f));
  int k = spawn_at(MO_PATTINATORE, c, true);
  g.mo[k].el_swarm = 0;
  int passes = 0, prev = -1, pant = 0;
  for (int f = 0; f < 900; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    passes += m.state == SKATE_PASS && prev != SKATE_PASS;
    if (m.state == SKATE_REST && m.el_act == EM_THREE_PASSES) pant++;
    prev = m.state;
    if (pant > 0 && m.state != SKATE_REST) break;
  }
  const int before = count(MO_PATTINATORE);
  g.mo[k].hp = g.mo[k].hp_max * 0.45f;
  step(4);
  const int calls = count(MO_PATTINATORE) - before;
  snprintf(buf, sizeof(buf), "il re dei pattinatori: %d passate di fila, poi fermo %d fotogrammi; a meta' vita chiama %d pattinatori", passes, pant, calls);
  EXPECT(passes == PASSES && pant >= PANT_T - 2 && pant <= PANT_T + 2 && calls == 2, buf);
  // The great slinger.
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 7.0f));
  k = spawn_at(MO_FROMBOLIERE, c, true);
  g.mo[k].el_swarm = 0;
  int stones = 0, slip = 0;
  float d0 = 0.0f, d1 = 0.0f;
  for (int f = 0; f < 600; ++f) {
    g.pl[0].invuln = 10;
    // (its hero walks to and fro: the row runs after them)
    memset(&g_pads[0], 0, sizeof(Pad));
    g_pads[0].lx = (f / 60) & 1 ? 0.8f : -0.8f;
    step_hits();
    const Monster& m = g.mo[k];
    stones = m.el_act == EM_ROW && m.el_swarm > stones ? m.el_swarm : stones;
    if (m.el_act == EM_SLIP) {
      if (!slip) d0 = dist2d(m.pos, g.pl[0].pos);
      slip++;
      d1 = dist2d(m.pos, g.pl[0].pos);
    } else if (slip) {
      break;
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  step(4);
  const int s1 = count(MO_SCHEGGIA);
  g.mo[k].hp = g.mo[k].hp_max * 0.3f;
  step(4);
  const int s2 = count(MO_SCHEGGIA);
  snprintf(buf, sizeof(buf), "il gran fromboliere: %d sassi in fila, poi scivola via per %d fotogrammi (da %.1f a %.1f m); schegge a 2/3 %d, a 1/3 %d", stones, slip, (double)d0,
           (double)d1, s1, s2);
  EXPECT(stones == ROW_N && slip >= 30 && d1 > d0 + 1.5f && s1 == 4 && s2 == 8, buf);
  // The colossus of Cassini.
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 4.0f));
  k = spawn_at(MO_COLOSSO, c, true);
  int lanes = 0;
  for (int f = 0; f < 60; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    const int l = marks(MK_LANE);
    lanes = l > lanes ? l : lanes;
  }
  float hp = g.mo[k].hp;
  damage_monster(g, k, 10.0f, 0, v3(0, 0, 1), 0.0f, false);
  const float in_shell = hp - g.mo[k].hp;
  g.mo[k].hp = g.mo[k].hp_max * 0.45f;
  int shed = 0;
  for (int f = 0; f < 400 && g.mo[k].el_len < 0.5f; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    shed += g.mo[k].el_act == EM_SHED;
  }
  hp = g.mo[k].hp;
  damage_monster(g, k, 10.0f, 0, v3(0, 0, 1), 0.0f, false);
  const float out_shell = hp - g.mo[k].hp;
  snprintf(buf, sizeof(buf), "il colosso di Cassini: %d crepe insieme; un colpo da 10 gli fa %.1f, fuori dal guscio (%d fotogrammi per uscirne) %.1f; schegge a 2/3 %d", lanes,
           (double)in_shell, shed, (double)out_shell, count(MO_SCHEGGIA));
  EXPECT(lanes == 3 && in_shell == 10.0f && fabsf(out_shell - 10.0f * SHED_HURT) < 0.01f && shed >= SHED_T - 2 && count(MO_SCHEGGIA) >= 3, buf);
  plain(false);
}

// n heroes with `who` round them for `frames` on the plain: they stroll and walk out of every mark 0.3 s after it appears, jumping the
// waves; the hits taken.
static int stroll(const int* who, int nwho, bool elite, int frames, int* left, char* first, size_t size) {
  const Vec3 c = on_plain(1, "0");
  put(0, c);
  for (int i = 0; i < nwho; ++i) spawn_at(who[i], c + dir_yaw(1.0f + 2.1f * (float)i) * 6.0f, elite && i == 0);
  uint32_t lcg = 99u;
  float yaw = 0.0f;
  int hits = 0;
  bool was = false;
  *left = 0;
  first[0] = 0;
  for (int f = 0; f < frames; ++f) {
    memset(&g_pads[0], 0, sizeof(Pad));
    for (int k = 0; k < MAX_MONSTERS; ++k) g.mo[k].hp = g.mo[k].hp_max;      // (they never fall)
    const Player& p = g.pl[0];
    Vec3 d = v3(0, 0, 0);
    const int w = way_out(0, 18, &d);
    *left += w != 0 && !was;
    was = w != 0;
    if (w > 0) pad_to(0, d.x, d.z);
    else if (w == 0) {
      if (f % 45 == 0) {
        lcg = lcg * 1664525u + 1013904223u;
        yaw = (float)(lcg >> 8) * (D_TWO_PI / 16777216.0f);
      }
      Vec3 q = dir_yaw(yaw);
      if (dist2d(p.pos, c) > 6.0f) q = normalize(v3(c.x - p.pos.x, 0, c.z - p.pos.z));
      bool ok = f % 90 < 60;
      for (float s = 0.2f; s < 1.0f && ok; s += 0.2f) ok = room(p.pos + q * s) && !in_marks(p.pos + q * s, PL_R + 0.1f, 18);
      if (ok) {
        g_pads[0].lx = 0.6f * q.x;
        g_pads[0].ly = 0.6f * q.z;
      }
    }
    const Hits h = step_hits();
    bool touched = false;                                          // (a body that walks into them is not a blow)
    for (int k = 0; k < MAX_MONSTERS; ++k)
      touched |= g.mo[k].alive && (g.mo[k].state % 4 == 0) && dist2d(g.mo[k].pos, p.pos) < monster_r(g.mo[k]) + PL_R + 0.3f;
    if (h.blow[0] && !touched && !hits++) {
      int n = snprintf(first, size, " (il primo al fotogramma %d;", f);
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].alive) n += snprintf(first + n, size - (size_t)n, " %s stato %d a %.1f m", MONS[g.mo[k].type].word, g.mo[k].state, (double)dist2d(g.mo[k].pos, p.pos));
      snprintf(first + n, size - (size_t)n, ")");
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  return hits;
}

TEST_CASE("7) nessun danno inevitabile: da ogni colpo segnato si esce camminando 0,3 s dopo che il segno compare, con ogni mostro, con due di tipo diverso e con "
          "ogni mini-boss") {
  plain(true);
  struct Case { const char* what; int who[3], n; bool elite; };
  static const Case C[8] = { { "un pattinatore", { MO_PATTINATORE }, 1, false },
                             { "un fromboliere", { MO_FROMBOLIERE }, 1, false },
                             { "tre schegge", { MO_SCHEGGIA, MO_SCHEGGIA, MO_SCHEGGIA }, 3, false },
                             { "un colosso", { MO_COLOSSO }, 1, false },
                             { "un pattinatore, un fromboliere e una scheggia", { MO_PATTINATORE, MO_FROMBOLIERE, MO_SCHEGGIA }, 3, false },
                             { "il re dei pattinatori", { MO_PATTINATORE }, 1, true },
                             { "il gran fromboliere", { MO_FROMBOLIERE }, 1, true },
                             { "il colosso di Cassini", { MO_COLOSSO }, 1, true } };
  for (const Case& c : C) {
    char first[400];
    int left = 0;
    const int hits = stroll(c.who, c.n, c.elite, 7200, &left, first, sizeof(first));
    snprintf(buf, sizeof(buf), "%s, due minuti: uscito da %d segni, colpi presi %d%s", c.what, left, hits, first);
    EXPECT(left >= 10 && hits == 0, buf);
  }
  plain(false);
}

TEST_CASE("8) nessuno e' spinto nel vuoto: eroi fermi sull'orlo del vuoto con ogni mostro e ogni mini-boss attorno") {
  int in = 0, hits = 0, scenes = 0;
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < 4; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      for (int map = 0; map < 3; ++map) {
        field(map, 1, "0", 2);
        // The first four places on the edge of the void of the last zone, one on each side.
        int side = 0;
        for (int cz = 0; cz < g.L.H && side < 4; ++cz)
          for (int cx = 1; cx < g.L.W - 1 && side < 4; ++cx) {
            static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT) || g.L.cell[cz + D[side][1]][cx + D[side][0]] != C_PIT) continue;
            const Vec3 p = cell_center(&g.L, cx, cz) + v3(0.25f * (float)D[side][0], 0, 0.25f * (float)D[side][1]);
            quiet();
            put(0, p);
            Vec3 q = p - v3(4.0f * (float)D[side][0], 0, 4.0f * (float)D[side][1]);
            side++;
            if (!level_body_ok(&g.L, q.x, q.z, 0.0f, 1.4f, PL_STEP, BODY_WALK | BODY_PIT)) q = p + v3(2.0f, 0, 2.0f);
            if (!level_body_ok(&g.L, q.x, q.z, 0.0f, 0.8f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
            if (spawn_at(TYPES[t], q, e) < 0) continue;
            scenes++;
            for (int f = 0; f < 500; ++f) {
              hits += step_hits().blow[0];
              if (level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z)) {
                in++;
                break;
              }
              if (dist2d(g.pl[0].pos, p) > 1.5f) put(0, p);
            }
          }
      }
    }
  snprintf(buf, sizeof(buf), "%d scene, %d colpi, nel vuoto %d", scenes, hits, in);
  EXPECT(scenes >= 24 && hits >= 60 && in == 0, buf);
}

TEST_CASE("9) mini-boss: dovunque stia fermo un eroe nell'ultima zona della sua mappa, ci arriva e lo colpisce, con i blocchi in moto") {
  for (int map = 0; map < 3; ++map) {
    const bool in = field(map, 1, "1", 2);
    const int type = g.L.miniboss;
    int cells = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    for (int cz = 0; cz < g.L.H && in && type >= 0; ++cz)
      for (int cx = (cz * 3) % 4; cx < g.L.W; cx += 4) {               // (one cell in four, a different row each time)
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
        if (level_slide_at(&g.L, p.x, p.z, 1.0f) >= 0) continue;
        int only_x = 0, only_z = 0;                                    // (CELLA=column,row: only that one, with its trace)
        if (getenv("CELLA") && sscanf(getenv("CELLA"), "%d,%d", &only_x, &only_z) == 2 && (cx + 1 != only_x || cz + 1 != only_z)) continue;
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
          hit = step_hits().dmg[0] > 0.0f;
          if (only_x && f % 60 == 0)
            printf("    f%4d %.1f %.1f (eroe %.1f %.1f, a %.1f m) stato %d azione %d cd %d %d strafe_t %d\n", f, (double)g.mo[k].pos.x, (double)g.mo[k].pos.z, (double)p.x, (double)p.z,
                   (double)dist2d(g.mo[k].pos, p), g.mo[k].state, g.mo[k].el_act, g.mo[k].cd, g.mo[k].el_cd, g.mo[k].strafe_t);
        }
        cells++;
        frames += f;
        if (!hit && getenv("TRACCIA_CELLE")) {
          const Monster& m = g.mo[k];
          printf("    mancata: colonna %d, riga %d: %.1f %.1f (eroe %.1f %.1f, a %.1f m) stato %d azione %d cd %d %d v %.1f %.1f; blocchi", cx + 1, cz + 1, (double)m.pos.x, (double)m.pos.z,
                 (double)p.x, (double)p.z, (double)dist2d(m.pos, p), m.state, m.el_act, m.cd, m.el_cd, (double)m.vx, (double)m.vz);
          for (int q = 0; q < g.L.nslides; ++q)
            if (g.L.slide[q].zone == g.zone) printf(" %.1f,%.1f st%d t%d", (double)g.L.slide[q].x, (double)g.L.slide[q].z, g.L.slide[q].state, g.L.slide[q].t);
          printf("\n");
        }
        if (!hit && !missed++) {
          bx = cx;
          bz = cz;
        }
        slowest = f > slowest ? f : slowest;
      }
    snprintf(buf, sizeof(buf), "%s, %s: un eroe fermo in %d caselle dell'ultima zona: colpito ovunque tranne %d (la prima: colonna %d, riga %d), in media dopo %.1f s, al piu' "
             "%.1f s", g.L.name, type >= 0 ? MONS[type].elite_name : "?", cells, missed, bx + 1, bz + 1, cells ? (double)frames / (double)cells / 60.0 : 0.0,
             (double)slowest / 60.0);
    EXPECT(in && cells > 90 && missed == 0, buf);
  }
}

TEST_CASE("10) quanti triangoli: ogni mostro al piu' 1000 in ogni posa (la scheggia 300), i mini-boss 1700") {
  plain(true);
  for (int t = 0; t < 4; ++t) {
    int most[2] = { 0, 0 }, least[2] = { 1 << 30, 1 << 30 };
    for (int elite = 0; elite < 2; ++elite) {
      if (elite && !monster_elite_ok(TYPES[t])) continue;
      const Vec3 c = on_plain(1, "0");
      const int k = spawn_at(TYPES[t], c, elite);
      for (int f = 0; f < 1200 && k >= 0; ++f) {
        put(0, c + v3(f < 600 ? 3.0f : 6.0f, 0.0f, 0.0f));
        if (elite && f == 800) g.mo[k].hp = g.mo[k].hp_max * 0.45f;
        step_hits();
        if (f % 5 || !g.mo[k].alive) continue;
        const int with = frame_tris();
        g.mo[k].alive = false;
        const int n = with - frame_tris();
        g.mo[k].alive = true;
        most[elite] = n > most[elite] ? n : most[elite];
        least[elite] = n < least[elite] ? n : least[elite];
      }
    }
    const bool elite = monster_elite_ok(TYPES[t]);
    snprintf(buf, sizeof(buf), "%s: da %d a %d triangoli", MONS[TYPES[t]].name, least[0], most[0]);
    if (elite) snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "; il suo mini-boss da %d a %d", least[1], most[1]);
    EXPECT(least[0] >= 60 && most[0] <= (TYPES[t] == MO_SCHEGGIA ? 300 : 1000) && (!elite || most[1] <= 1700), buf);
  }
  plain(false);
}

TEST_CASE("11) i giocatori automatici finiscono le tre mappe di Saturno in 1, 2 e 4, anche con Anello, senza cadere mai nel vuoto") {
  struct Group { int n; const char* chars; };
  static const Group G[4] = { { 1, "0" }, { 1, "6" }, { 2, "16" }, { 4, "0123" } };
  game_set_cards_enabled(g, true);
  for (int map = 0; map < 3; ++map)
    for (const Group& gr : G) {
      open_fight_game(gr.chars, map);
      int at = -1;
      for (int i = 0, k = map; i < maps_count(); ++i)
        if (maps_world(i) == WORLD_SATURNO && k-- == 0) at = i;
      game_init(g);
      game_quick_start(g, at, gr.n, gr.chars);
      g_falls = 0;
      plat_set_sink(log_sink);
      int f = 0;
      bool won = false;
      for (; f < 30000 && !won; ++f) {
        Pad pads[MAX_PLAYERS];
        memset(pads, 0, sizeof(pads));
        game_bot_pads(g, pads, gr.n);
        game_update(g, pads);
        won = g.phase == PH_MAP_DONE;
      }
      plat_set_sink(0);
      snprintf(buf, sizeof(buf), "%s in %d (%s): %s in %.1f minuti, cadute %d, nel vuoto %d, zone rifatte %d", g.L.name, gr.n, gr.chars, won ? "finita" : "NON finita",
               (double)f / 3600.0, g.deaths, g_falls, g.wipes);
      EXPECT(won && f >= 4500 && f <= 21600 && (g_falls == 0 || g.deaths == 0) && g.wipes <= 1, buf);
    }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("12) la stessa lotta due volte, fotogramma per fotogramma: tutti i mostri di Saturno insieme, tra i blocchi") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    field(1, 3, "026", 1);
    g.rng = 0x12345678u;
    for (int t = 0; t < 4; ++t)
      for (int k = 0; k < 3; ++k) monster_spawn(g, TYPES[t], false, 0);
    miniboss_spawn(g, MO_PATTINATORE);
    uint64_t x = 1469598103934665603ull;
    for (int f = 0; f < 3000; ++f) {
      Pad pads[MAX_PLAYERS];
      memset(pads, 0, sizeof(pads));
      game_bot_pads(g, pads, 3);
      game_update(g, pads);
      x = (x ^ game_state_hash(g)) * 1099511628211ull;
    }
    h[run] = x;
  }
  open_game(save_dir("prove"));
  snprintf(buf, sizeof(buf), "3000 fotogrammi: impronte %016llx e %016llx", (unsigned long long)h[0], (unsigned long long)h[1]);
  EXPECT(h[0] == h[1], buf);
}

// --- Anello --------------------------------------------------------------------------------------------------------------------

// Hero 0 (Anello) aims from c to the south and throws once; the damage taken by monsters standing at the distances of d[] along the way.
static void throw_ring(const float* d, int n, float* took, float* back_at) {
  const Vec3 c = on_plain(1, "6");
  put(0, c);
  g.pl[0].ammo = pl_ammo_max(g.pl[0]);
  int k[4];
  float hp[4];
  for (int i = 0; i < n; ++i) {
    k[i] = spawn_at(MO_COLOSSO, c + v3(0, 0, d[i]));
    g.mo[k[i]].cd = 100000;
    hp[i] = g.mo[k[i]].hp;
  }
  *back_at = -1.0f;
  for (int f = 0; f < 150; ++f) {
    put(0, c);
    for (int i = 0; i < n; ++i) {
      g.mo[k[i]].pos = c + v3(0, 0, d[i]);
      g.mo[k[i]].cd = 100000;
    }
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
    keep_alive();
    int alive = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) alive += g.sh[i].alive && g.sh[i].kind == SK_RING;
    if (alive == 0 && f > 12 && *back_at < 0.0f) *back_at = (float)f;
  }
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < n; ++i) took[i] = hp[i] - g.mo[k[i]].hp;
}

TEST_CASE("13) Anello: il suo anello va e torna e colpisce chi incontra in tutt'e due i versi, fino a 7 m; gli anelli attorno fanno danno e fermano i colpi dei "
          "mostri; gelati, rallentano; sui blocchi degli anelli sale senza essere spinto") {
  plain(true);
  open_game(save_dir("anello"));
  float took[4], back = 0.0f;
  const float D[3] = { 3.0f, 5.5f, 9.0f };
  throw_ring(D, 3, took, &back);
  snprintf(buf, sizeof(buf), "un lancio: a 3 m %.0f, a 5,5 m %.0f (15 all'andata e 15 al ritorno), a 9 m %.0f; di nuovo in mano dopo %.2f s", (double)took[0], (double)took[1],
           (double)took[2], (double)back / 60.0);
  EXPECT(took[0] == 2.0f * BOOM_DMG && took[1] == 2.0f * BOOM_DMG && took[2] == 0.0f && back > 30.0f && back < 100.0f, buf);
  // The special: five seconds of rings round him.
  Vec3 c = on_plain(2, "60");
  put(0, c);
  Player& p = g.pl[0];
  p.charge = pl_special_cost(p);
  const int k = spawn_at(MO_COLOSSO, c + v3(1.9f, 0, 0));
  const float hp = g.mo[k].hp;
  int frames = 0, stopped = 0, shot_on = 0;
  float hurt = 0.0f;
  for (int f = 0; f < 420; ++f) {
    put(0, c);
    g.mo[k].pos = c + v3(1.9f, 0, 0);
    g.mo[k].cd = 100000;
    g_pads[0].btn = f == 2 || f == 3 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    if (f % 40 == 30 && p.orbit_t > 0) {                         // an arrow at him from the north
      Shot* s = shot_new(g, SK_ARROW, -1, c + v3(0, 0.9f, -6.0f), v3(0, 0, 9.0f));
      if (s) {
        s->left = 12.0f;
        s->dmg = 10.0f;
        s->r = 0.12f;
        shot_on++;
      }
    }
    const float h0 = p.hp;
    step();
    hurt += fmaxf(0.0f, h0 - p.hp);
    keep_alive();
    frames += p.orbit_t > 0;
  }
  memset(g_pads, 0, sizeof(g_pads));
  for (int i = 0; i < MAX_SHOTS; ++i) stopped += g.sh[i].alive && g.sh[i].kind == SK_ARROW;
  snprintf(buf, sizeof(buf), "gli anelli attorno per %.1f s: %.0f a chi tocca; %d frecce tirate, danni a lui %.0f", (double)frames / 60.0, (double)(hp - g.mo[k].hp), shot_on, (double)hurt);
  EXPECT(frames >= ORBIT_FRAMES - 2 && frames <= ORBIT_FRAMES + 2 && hp - g.mo[k].hp >= 9.0f * ORBIT_DMG && hp - g.mo[k].hp <= 11.0f * ORBIT_DMG && shot_on >= 5 && hurt == 0.0f && stopped == 0,
         buf);
  // On the way of a block: Astro is pushed along, Anello finds himself on top of it.
  Vec3 end[2];
  float top[2];
  for (int who = 0; who < 2; ++who) {
    on_plain(1, who ? "6" : "0");
    Slide& s = g.L.slide[0];
    s.state = SLIDE_REST;
    s.t = 1;
    put(0, (s.a + s.b) * 0.5f);
    top[who] = 0.0f;
    for (int f = 0; f < 420; ++f) {
      step();
      keep_alive();
      top[who] = fmaxf(top[who], g.pl[0].pos.y);
    }
    end[who] = g.pl[0].pos;
  }
  snprintf(buf, sizeof(buf), "un blocco che arriva: Astro spinto a z %.1f (in alto fino a %.1f), Anello ci sale (%.1f)", (double)end[0].z, (double)top[0], (double)top[1]);
  EXPECT(top[0] < 0.3f && top[1] >= SLIDE_H - 0.05f, buf);
  open_game(save_dir("prove"));
  plain(false);
}

static void close_up(const char* name, Vec3 c, float yaw, float up, float far) {
  if (!g_shots) return;
  FrameDesc fd{};
  g.msg_t = 0;
  view_camera(v, g, CAM_CUT);
  view_build_frame(v, g, &fd, 640, 480, 0);
  const Vec3 eye = c + dir_yaw(yaw) * far + v3(0, up, 0);
  camera_setup(&fd.cam, eye, c + v3(0, 0.6f, 0), 0.75f, 640.0f / 480.0f, 0.2f, 200.0f);
  RenderStats st;
  write_ppm(name, swr_render(&fd, &st));
}

TEST_CASE("14) (1.0) nessuno resta fermo per strada: da ogni punto della zona arriva a colpire un eroe che non si muove") {
  static const int TY[] = { MO_COLOSSO, MO_PATTINATORE };
  int map = -1;
  for (int i = 0, k = 2; i < maps_count(); ++i)              // the third map of the planet: every kind is there
    if (maps_world(i) == WORLD_SATURNO && k-- == 0) map = i;
  for (int type : TY)
    for (int zone = 0; zone < 3; ++zone) {
      Vec3 a = v3(0, 0, 0), b = v3(0, 0, 0);
      const int bad = never_there(map, zone, type, 12, &a, &b);
      snprintf(buf, sizeof(buf), "%s, zona %d di %s: in un minuto non arriva %d volte su 12 (l'ultima da %.1f %.1f a %.1f %.1f)", MONS[type].name, zone + 1, g.L.name, bad,
               (double)a.x, (double)a.z, (double)b.x, (double)b.z);
      EXPECT(bad == 0, buf);
    }
}

TEST_CASE("15) (1.0) il colosso davanti a un varco di un metro dell'Esagono gira attorno: il suo campo passa solo dove ci sta") {
  int map = -1;
  for (int i = 0, k = 2; i < maps_count(); ++i)
    if (maps_world(i) == WORLD_SATURNO && k-- == 0) map = i;
  game_init(g);
  game_quick_start(g, map, 1, "6");
  step(1);
  EXPECT(gets_there(MO_COLOSSO, 1, v3(11.2f, 0.0f, -30.4f), v3(3.5f, 0.0f, -33.0f)), "tra il muro e la roccia della zona 2 non ci sta: arriva lo stesso all'eroe");
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  plain(true);
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < 4; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      const Vec3 c = on_plain(1, "0");
      const Vec3 at = c + v3(0, 0, TYPES[t] == MO_SCHEGGIA ? 2.6f : (TYPES[t] == MO_COLOSSO ? 3.0f : 6.0f));
      put(0, at);
      const int k = spawn_at(TYPES[t], c, e);
      int shots = 0, prev = -1;
      for (int f = 0; f < 400 && shots < 4 && k >= 0; ++f) {
        put(0, at);
        g.pl[0].invuln = 10;
        step_hits();
        const Monster& m = g.mo[k];
        if (m.state != prev || (shots > 0 && f % 25 == 0)) {
          char name[64];
          snprintf(name, sizeof(name), "%s%d_%s_%d", e ? "b" : "a", t, MONS[TYPES[t]].word, shots++);
          step(8);
          close_up(name, m.pos, 0.5f, e ? 4.0f : 2.6f, e ? 6.5f : 4.0f);
        }
        prev = m.state;
      }
    }
  plain(false);
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

// Tests of the monsters and of the mini-bosses of Neptune (0.14: see docs/pianeti/nettuno.md and the head of game/sim/worlds/nettuno.cpp), of
// the sea currents and of the tide, of the grip of the tentacles and of Marea (game/sim/worlds/nettuno_mare.cpp): each monster comes out
// and acts on the three maps, never out of the zone, in a trench or in a wall; every blow is marked before it comes and strikes whoever
// stays, not who steps out of the mark (or jumps the sweep); a current drags whoever walks on it, not who jumps, and turns with the tide;
// the lights lie lit and burst, the school goes down its lane one after the other and bites at most three times, the crab stops the
// blows from in front until its claw is stuck; the hammerhead's three leaps, the lantern's row and ring, the emperor's claws and its
// armour; no damage is unavoidable; who is held by a tentacle gets out mashing or helped; the mini-bosses reach a hero wherever
// they stand; triangles; the bots beat the mini-bosses and finish the maps, with Marea too; the same fight twice.
//   make build/native/test_nettuno_mostri && ./build/native/test_nettuno_mostri [--immagini DIR]
#define BT_WORLD WORLD_NETTUNO
#define BT_BOSS BOSS_KRAKEN
#define BT_ACTS 6
#define BT_BASE "/tmp/pupazzi_test_nettuno_mostri_XXXXXX"
#include "game/sim/worlds/nettuno.h"
#include "boss_test.h"
#include <string>

using namespace nettuno;

static const int NT = 5;
static const int TYPES[NT] = { MO_SQUALO, MO_LANTERNA, MO_PIRANHA, MO_GRANCHIO, MO_TENTACOLO };

// An open plain 31 x 21 in place of the first map (PUPAZZI_MAPS): a wall to the west of the middle, a current to the east (three cells wide,
// east) and one to the north of it (west), a trench to the south-west.
static const char* const PIANA =
  "nome: Piana\nmondo: nettuno\nstile: diamanti\nmarea: no\nzona 1: piranha 1\n---\n"
  "#################################\n"
  "#..............................p#\n"
  "#..............<<<<<<<<<<<<<....#\n"
  "#..............<<<<<<<<<<<<<....#\n"
  "#.....#........<<<<<<<<<<<<<....#\n"
  "#.....#.........................#\n"
  "#.....#.........................#\n"
  "#.....#...........>>>>>>>>>>>...#\n"
  "#.....#...........>>>>>>>>>>>...#\n"
  "#.....#...........>>>>>>>>>>>...#\n"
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
  snprintf(path, sizeof(path), "%s/nettuno1.txt", save_dir("mappe"));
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

// The middle of the plain (n heroes parked far away at the south-east, still, untouchable but for the first).
static Vec3 on_plain(int n, const char* chars) {
  field(0, n, chars);
  const Vec3 c = cell_center(&g.L, 11, 12);
  for (int i = 0; i < n; ++i) put(i, c + v3(13.0f + 1.5f * (float)i, 0, 8.0f));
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

TEST_CASE("1) ogni mostro e ogni mini-boss di Nettuno esce e agisce per 20 secondi sulle tre mappe, senza uscire dalla zona, entrare nei muri o in una fossa") {
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < NT; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      int bad = 0, changes = 0, hits = 0, ran = 0;
      for (int map = 0; map < 3; ++map) {
        field(map, 2, "01", e ? 2 : 0);
        const bool ok = e ? miniboss_spawn(g, TYPES[t]) >= 0 : (monster_spawn(g, TYPES[t], false, 0) && monster_spawn(g, TYPES[t], false, 0));
        ran += ok;
        if (TYPES[t] == MO_TENTACOLO)                                   // (it does not walk: two of them near the heroes)
          for (int k = 0; k < 2; ++k)
            for (float r = 4.0f; r < 7.0f; r += 0.5f) {
              const Vec3 q = g.pl[0].pos + dir_yaw(D_PI + 0.7f * (float)(2 * k - 1)) * r;
              if (!level_body_ok(&g.L, q.x, q.z, 0.0f, 0.6f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
              g.mo[k].pos = q;
              break;
            }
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
static bool g_sweep_only;               // (the tentacle: only its sweep)
struct Blow { float hit; int hits, lanes, circles, seen; bool marked, over; };
static Blow blow_scene(int type, bool elite, float d, int how, int frames, bool (*jump)(const Monster&) = 0) {
  Blow r = { 0.0f, 0, 0, 0, -1, true, false };
  const Vec3 c = on_plain(2, "01");
  put(0, c + v3(0, 0, d));
  const int k = spawn_at(type, c, elite);
  if (k < 0) return r;
  g.mo[k].el_swarm = g_sweep_only ? 1 : 0;
  g.mo[k].el_cd = 100000;               // (no darting away)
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

static bool jump_sweep(const Monster& m) { return m.state == TE_SWEEP && m.state_t < 12; }
static bool jump_run(const Monster& m) { return m.state == CR_RUN && dist2d(m.pos, g.pl[0].pos) < 2.6f; }

TEST_CASE("2) ogni colpo e' segnato prima di arrivare: chi resta e' colpito, chi esce dal segno (o salta la corsa e la spazzata) no") {
  plain(true);
  const float k = diff_dmg(g);
  struct Case { const char* what; int type; float d, dmg; int frames, move; };
  const Case C[6] = { { "il salto dello squalo", MO_SQUALO, 5.0f, 16.0f, 90, 0 }, { "il lume della lanterna", MO_LANTERNA, 7.0f, 14.0f, 180, 0 },
                      { "il morso del piranha", MO_PIRANHA, 4.0f, 5.0f, 110, 0 }, { "la chela del granchio", MO_GRANCHIO, 2.4f, 22.0f, 90, 0 },
                      { "la corsa del granchio", MO_GRANCHIO, 6.0f, 22.0f, 130, 0 }, { "la frustata del tentacolo", MO_TENTACOLO, 7.0f, 18.0f, 75, 0 } };
  for (const Case& c : C) {
    const Blow s = blow_scene(c.type, false, c.d, 0, 400), l = blow_scene(c.type, false, c.d, 1, c.frames);
    snprintf(buf, sizeof(buf), "%s: chi resta prende %.0f (%.0f), dentro un segno da almeno 24 fotogrammi %s; chi esce %.0f", c.what, (double)s.hit, (double)(c.dmg * k),
             s.marked ? "si'" : "NO", (double)l.hit);
    EXPECT(s.hits == 1 && fabsf(s.hit - c.dmg * k) < 0.05f && s.marked && l.hits == 0 && l.seen >= 0, buf);
  }
  const Blow j = blow_scene(MO_GRANCHIO, false, 6.0f, 2, 130, jump_run);
  g_sweep_only = true;
  const Blow s0 = blow_scene(MO_TENTACOLO, false, 4.0f, 0, 200), s = blow_scene(MO_TENTACOLO, false, 4.0f, 2, 90, jump_sweep);
  g_sweep_only = false;
  snprintf(buf, sizeof(buf), "chi salta la corsa prende %.0f; la spazzata: chi resta %.1f (%.1f), chi la salta %.0f", (double)j.hit, (double)s0.hit, (double)(18.0f * 0.8f * k), (double)s.hit);
  EXPECT(j.hits == 0 && fabsf(s0.hit - 18.0f * 0.8f * k) < 0.05f && s0.marked && s.hits == 0, buf);
  plain(false);
}

// Hero `who` at `from`, still (or running east, dx): how far they go in 60 frames, along x and z.
static Vec3 drift(const char* who, Vec3 from, float dx, bool jump) {
  field(0, 1, who);
  put(0, from);
  for (int f = 0; f < 60; ++f) {
    g_pads[0].lx = dx;
    g_pads[0].btn = jump ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
    step();
    keep_alive();
  }
  memset(g_pads, 0, sizeof(g_pads));
  return g.pl[0].pos - from;
}

TEST_CASE("3) le correnti: trascinano chi ha i piedi a terra, controcorrente si va piano, in salto no; Marea solo dove vuole; i mostri che camminano si', lo squalo ci corre; la marea "
          "le fa girare dopo due secondi di annuncio; le righe e le caselle sbagliate sono rifiutate") {
  plain(true);
  field(0, 1, "0");
  const Vec3 e = cell_center(&g.L, 20, 8), dry = cell_center(&g.L, 10, 14);
  const float still = drift("0", e, 0.0f, false).x, with = drift("0", e, 1.0f, false).x, against = drift("0", e + v3(5, 0, 0), -1.0f, false).x, land = drift("0", dry, 1.0f, false).x,
              m0 = drift("8", e, 0.0f, false).x, m1 = drift("8", e, 1.0f, false).x, m2 = drift("8", e + v3(5, 0, 0), -1.0f, false).x, up = drift("0", e, 0.0f, true).x;
  snprintf(buf, sizeof(buf), "Astro in un secondo: fermo %.2f m (%.1f), a favore %.2f, contro %.2f, sulla sabbia %.2f; saltellando %.2f; Marea ferma %.2f, a favore %.2f, contro %.2f", (double)still,
           (double)FLOW_V, (double)with, (double)against, (double)land, (double)up, (double)m0, (double)m1, (double)m2);
  EXPECT(fabsf(still - FLOW_V) < 0.15f && fabsf(with - land - FLOW_V) < 0.3f && against < -1.8f && against > -3.2f && up < 0.6f * still && fabsf(m0) < 0.1f && fabsf(m1 - with) < 0.4f && m2 < -4.0f, buf);
  // A crab stands firm, a wolf is dragged, a shark rides it.
  float gone[3];
  const int who[3] = { MO_GRANCHIO, MO_LUPO, MO_SQUALO };
  for (int q = 0; q < 3; ++q) {
    field(0, 1, "0");
    put(0, cell_center(&g.L, 3, 20));
    const int k = spawn_at(who[q], e);
    g.mo[k].stun_t = 70;
    for (int f = 0; f < 60; ++f) step(), keep_alive();
    gone[q] = g.mo[k].pos.x - e.x;
  }
  snprintf(buf, sizeof(buf), "in un secondo la corrente sposta un granchio di %.2f m, un lupo di %.2f, uno squalo di %.2f", (double)gone[0], (double)gone[1], (double)gone[2]);
  EXPECT(fabsf(gone[0]) < 0.1f && gone[1] > 1.6f && fabsf(gone[2]) < 0.1f, buf);
  // The tide: announced, still for a while, then the other way.
  field(0, 1, "0");
  put(0, e);
  tide_call(g, 20);
  float back = 0.0f, stop = 0.0f;
  const bool warned = g.tide == TIDE_WARN;
  for (int f = 0; f < TIDE_WARN_FRAMES + 90; ++f) {
    const float x = g.pl[0].pos.x;
    step();
    keep_alive();
    if (f > TIDE_RAMP + 5 && f < TIDE_WARN_FRAMES - 5) stop = fmaxf(stop, fabsf(g.pl[0].pos.x - x));
    if (f > TIDE_WARN_FRAMES + TIDE_RAMP + 2) back = (g.pl[0].pos.x - x) / DT;
  }
  int next = 0;
  for (; next < 1600 && g.tide != TIDE_WARN; ++next) step(), keep_alive();
  snprintf(buf, sizeof(buf), "la corrente gira: annunciata %s, ferma (%.3f m a fotogramma), poi a %.1f m/s dall'altra parte; il giro dopo in %.0f s", warned ? "si'" : "NO", (double)stop, (double)back,
           (double)(next + 90) / 60.0);
  EXPECT(warned && stop < 0.002f && fabsf(back + FLOW_V) < 0.1f && next > 500 && next < 1500, buf);
  plain(false);
  // The maps.
  static Level L;
  char err[200];
  std::string t = PIANA;
  const bool ok = level_parse(&L, t.c_str(), err, sizeof(err));
  t.replace(t.find("marea: no"), 9, "marea: 7");
  const bool bad = level_parse(&L, t.c_str(), err, sizeof(err)), says = strstr(err, "marea vuole") != 0;
  t = PIANA;
  t[t.find("#..OOOO..") + 8] = '>';
  const bool near = level_parse(&L, t.c_str(), err, sizeof(err)), says2 = strstr(err, "la corrente alla colonna") != 0;
  EXPECT(ok && !bad && says && !near && says2, "una mappa con \"marea: 7\" o con una corrente a una casella da una fossa e' rifiutata, con il perche'");
}

TEST_CASE("3b) le frecce delle correnti si vedono in ogni zona delle quattro mappe, anche ferme") {
  for (int map = 0; map < 4; ++map) {
    int seen[4] = { 0, 0, 0, 0 }, zones = 0;
    bool ok = true;
    for (int z = 0; z < (map == 3 ? 1 : 3); ++z) {
      ok &= field(map, 1, "0", z);
      Vec3 c = v3(0, 0, 0);                                         // (in the middle of the currents of the zone)
      int n = 0;
      for (int cz = 0; cz < g.L.H; ++cz)
        for (int cx = 0; cx < g.L.W; ++cx)
          if (g.L.zone[cz][cx] == z && level_flow(&g.L, cx, cz) != FLOW_NONE) c = c + cell_center(&g.L, cx, cz), n++;
      if (n == 0) continue;
      zones++;
      const Vec3 at = map == 3 ? g.pl[0].pos : v3(c.x / (float)n, 0.0f, c.z / (float)n);
      put(0, at);
      step(30);
      FrameDesc fd{};
      view_camera(v, g, CAM_CUT_PLAY);
      view_build_frame(v, g, &fd, 640, 480, 0);
      for (int i = 0; i < fd.nitems; ++i) seen[z] += fd.items[i].mesh == &M.flow_arrow || fd.items[i].mesh == &M.flow_still;
      ok &= seen[z] >= 15;
    }
    snprintf(buf, sizeof(buf), "%s: zone con correnti %d, frecce disegnate %d, %d e %d", g.L.name, zones, seen[0], seen[1], seen[2]);
    EXPECT(ok && zones == (map == 3 ? 1 : 3), buf);
  }
}

TEST_CASE("4) la lanterna: due lumi, uno sotto l'eroe e uno dove sta andando, accesi un secondo sul loro cerchio; con un eroe addosso spegne la lampada e guizza via") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  const Vec3 t = c + v3(-3.0f, 0, 6.0f);
  put(0, t);
  spawn_at(MO_LANTERNA, c);
  int lumi = 0, prev = 0, circles = 0, lit = 0, bursts = 0;
  float ahead = 0.0f;
  for (int f = 0; f < 220; ++f) {
    g_pads[0].lx = 0.5f;                                             // (strolling east)
    keep_alive();
    g.pl[0].invuln = 10;
    step_hits();
    int n = 0;
    for (int i = 0; i < MAX_SHOTS; ++i)
      if (g.sh[i].alive && g.sh[i].kind == SK_LUME) {
        n++;
        lit = g.sh[i].target > lit ? g.sh[i].target : lit;
      }
    if (n > prev) {
      lumi += n - prev;
      for (int i = 0; i < MAX_MARKERS && lumi == 2; ++i)
        if (g.mk[i].alive && g.mk[i].kind == MK_LOB && g.mk[i].t <= 1) ahead = g.mk[i].pos.x - g.pl[0].pos.x;
    }
    bursts += n < prev;
    prev = n;
    const int q = marks(MK_LOB);
    circles = q > circles ? q : circles;
  }
  memset(g_pads, 0, sizeof(g_pads));
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 2.0f));
  const int k2 = spawn_at(MO_LANTERNA, c);
  g.mo[k2].cd = 100000;
  int dark = 0;
  for (int f = 0; f < 60; ++f) {
    g.pl[0].invuln = 10;
    step();
    dark += g.mo[k2].state == LA_DARK;
  }
  const float away = dist2d(g.mo[k2].pos, g.pl[0].pos);
  snprintf(buf, sizeof(buf), "%d lumi, %d cerchi insieme, il secondo %.1f m piu' avanti; accesi %d fotogrammi, %d scoppi; con un eroe a 2 m guizza via (%d fotogrammi, poi a %.1f m)", lumi, circles,
           (double)ahead, lit, bursts, dark, (double)away);
  EXPECT(lumi == 2 && circles == 2 && ahead > 0.8f && lit >= LUME_T - 1 && bursts >= 1 && dark >= 20 && away > 5.0f, buf);
  plain(false);
}

TEST_CASE("5) gli squali girano al largo e saltano oltre un masso; i piranha in fila lungo una corsia sola, al piu' tre morsi; il granchio ferma i colpi da davanti finche' la chela non "
          "resta piantata") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  put(0, c);
  const int s = spawn_at(MO_SQUALO, c + v3(0, 0, 6.0f));
  g.mo[s].cd = 100000;
  float lo = 99.0f, hi = 0.0f, turn = 0.0f, last = 0.0f;
  for (int f = 0; f < 600; ++f) {
    put(0, c);
    g.mo[s].cd = 100000;
    step();
    keep_alive();
    const float d = dist2d(g.mo[s].pos, c), a = yaw_of(g.mo[s].pos.x - c.x, g.mo[s].pos.z - c.z);
    if (f > 180) {
      lo = fminf(lo, d);
      hi = fmaxf(hi, d);
      turn += fabsf(d_wrap_pi(a - last));
    }
    last = a;
  }
  snprintf(buf, sizeof(buf), "uno squalo attorno a un eroe fermo: tra %.1f e %.1f m, %.0f gradi in 7 secondi", (double)lo, (double)hi, (double)(turn * 180.0f / D_PI));
  EXPECT(lo > 3.0f && hi < 6.5f && turn > 2.5f, buf);
  // A school of six on a hero who stands still.
  c = on_plain(1, "0");
  put(0, c);
  for (int k = 0; k < 6; ++k) spawn_at(MO_PIRANHA, c + v3(-0.6f + 0.25f * (float)k, 0, 5.0f + 0.2f * (float)(k & 1)));
  int most = 0, bites = 0, runs = 0, in_run = 0, worst = 0, lanes = 0;
  bool was = false;
  for (int f = 0; f < 1500; ++f) {
    put(0, c);
    int go = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) go += g.mo[k].alive && (g.mo[k].state == PI_AIM || g.mo[k].state == PI_DASH);
    most = go > most ? go : most;
    lanes = marks(MK_LANE) > lanes ? marks(MK_LANE) : lanes;
    if (go && !was) {
      runs++;
      in_run = 0;
    }
    was = go > 0;
    const Hits h = step_hits();
    if (h.blow[0]) {
      bites++;
      worst = ++in_run > worst ? in_run : worst;
    }
  }
  snprintf(buf, sizeof(buf), "sei piranha su un eroe fermo per 25 s: %d passate, fino a %d insieme, %d corsie, %d morsi, al piu' %d per passata", runs, most, lanes, bites, worst);
  EXPECT(runs >= 5 && most == 6 && lanes == 1 && bites >= 8 && worst <= BITERS, buf);
  // The crab: from in front, from behind, with its claw stuck.
  c = on_plain(1, "0");
  const int k = spawn_at(MO_GRANCHIO, c);
  Monster& m = g.mo[k];
  m.yaw = 0.0f;
  float took[3];
  for (int q = 0; q < 3; ++q) {
    put(0, c + v3(0, 0, q == 1 ? -4.0f : 4.0f));
    m.state = q == 2 ? CR_STUCK : CR_WALK;
    const float hp = m.hp;
    damage_monster(g, k, 20.0f, 0, v3(0, 0, 1), 0.0f, false);
    took[q] = hp - m.hp;
  }
  put(0, c + v3(0, 0, 2.4f));
  m.state = 0;
  m.cd = 0;
  int stuck = 0;
  for (int f = 0; f < 260; ++f) {
    g.pl[0].invuln = 10;
    put(0, c + v3(0, 0, 2.4f));
    step_hits();
    stuck += m.state == CR_STUCK;
  }
  snprintf(buf, sizeof(buf), "un colpo da 20 al granchio: da davanti %.0f, da dietro %.0f, con la chela piantata %.0f; piantata %d fotogrammi", (double)took[0], (double)took[1], (double)took[2], stuck);
  EXPECT(fabsf(took[0] - 20.0f * GUARD_K) < 0.01f && took[1] == 20.0f && took[2] == 20.0f && stuck >= STUCK_T - 2 && stuck <= STUCK_T + 2, buf);
  plain(false);
}

TEST_CASE("6) i mini-boss: tre salti di fila e poi il fiatone; cinque lumi in fila, poi l'anello con il varco; le chele a sinistra, a destra e insieme con l'onda, la corazza che si rompe; i "
          "rinforzi") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  put(0, c + v3(0, 0, 5.0f));
  int k = spawn_at(MO_SQUALO, c, true);
  g.mo[k].el_swarm = 0;
  int leaps = 0, prev = -1, pant = 0;
  for (int f = 0; f < 900; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    leaps += m.state == SH_LEAP && prev != SH_LEAP;
    pant += m.state == SH_BEACHED && m.el_act == EM_THREE_BITES && m.el_swarm == BITES;
    prev = m.state;
    if (pant > 0 && m.state != SH_BEACHED) break;
  }
  int before = count(MO_SQUALO);
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  step(4);
  const int c1 = count(MO_SQUALO) - before;
  g.mo[k].hp = g.mo[k].hp_max * 0.3f;
  step(4);
  const int c2 = count(MO_SQUALO) - before;
  snprintf(buf, sizeof(buf), "lo squalo martello: %d salti di fila, poi fermo %d fotogrammi; chiama %d squali a 2/3 e %d in tutto a 1/3", leaps, pant, c1, c2);
  EXPECT(leaps == BITES && pant >= BREATH_T - 2 && pant <= BREATH_T + 2 && c1 == 2 && c2 == 4, buf);
  // The great lantern: the row, then the ring round it.
  c = on_plain(1, "0");
  const Vec3 t = c + v3(0, 0, 4.0f);
  put(0, t);
  k = spawn_at(MO_LANTERNA, c, true);
  int row = 0, ring = 0;
  float gap = 0.0f;
  for (int f = 0; f < 1200 && !ring; ++f) {
    put(0, t);
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    if (m.el_act == EM_LUMI_ROW) row = m.el_swarm > row ? m.el_swarm : row;
    int young = 0;
    float ang[16];
    for (int i = 0; i < MAX_MARKERS; ++i)
      if (g.mk[i].alive && g.mk[i].kind == MK_LOB && g.mk[i].t <= 1 && fabsf(dist2d(g.mk[i].pos, m.pos) - LRING_R) < 0.2f && young < 16) ang[young++] = yaw_of(g.mk[i].pos.x - m.pos.x, g.mk[i].pos.z - m.pos.z);
    if (young < 4) continue;
    ring = young;
    for (int q = 0; q < 360; ++q) {                                 // the widest gap of the ring
      float near = 9.0f;
      for (int i = 0; i < young; ++i) near = fminf(near, fabsf(d_wrap_pi((float)q * D_PI / 180.0f - ang[i])));
      gap = fmaxf(gap, 2.0f * near);
    }
  }
  before = count(MO_PIRANHA);
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  step(4);
  const int fishes = count(MO_PIRANHA) - before;
  snprintf(buf, sizeof(buf), "la gran lanterna: %d lumi in fila, poi %d attorno a se' con un varco di %.0f gradi; chiama %d piranha", row, ring, (double)(gap * 180.0f / D_PI), fishes);
  EXPECT(row == 5 && ring == LRING_N && gap > 1.4f && fishes == 4, buf);
  // The emperor crab: left, right, both and the wave; stuck; the armour.
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 3.0f));
  k = spawn_at(MO_GRANCHIO, c, true);
  int claws = 0, waves = 0, stuck = 0;
  float side[3] = { 0, 0, 0 };
  prev = -1;
  for (int f = 0; f < 700; ++f) {
    put(0, c + v3(0, 0, 3.0f));
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    if (m.state == CR_SLAM && m.el_swarm != prev && claws < 3) {
      side[claws++] = m.chain[0].x - m.pos.x;
      prev = m.el_swarm;
    }
    waves = marks(MK_WAVE) > waves ? marks(MK_WAVE) : waves;
    stuck += m.state == CR_STUCK;
    if (stuck && m.state != CR_STUCK) break;
  }
  const float hp0 = g.mo[k].hp;
  g.mo[k].state = CR_WALK;
  g.mo[k].yaw = yaw_of(g.pl[0].pos.x - g.mo[k].pos.x, g.pl[0].pos.z - g.mo[k].pos.z);
  damage_monster(g, k, 20.0f, 0, v3(0, 0, 1), 0.0f, false);
  const float shut = hp0 - g.mo[k].hp;
  g.mo[k].hp = g.mo[k].hp_max * 0.45f;
  step(2);
  const float hp1 = g.mo[k].hp;
  g.mo[k].state = CR_WALK;
  g.mo[k].yaw = yaw_of(g.pl[0].pos.x - g.mo[k].pos.x, g.pl[0].pos.z - g.mo[k].pos.z);
  damage_monster(g, k, 20.0f, 0, v3(0, 0, 1), 0.0f, false);
  const float open = hp1 - g.mo[k].hp;
  snprintf(buf, sizeof(buf), "il granchio reale: %d pestate (a %.1f, %.1f e %.1f m di lato), %d onda, poi piantato %d fotogrammi; un colpo da 20 da davanti gliene fa %.0f, rotta la corazza %.0f", claws,
           (double)side[0], (double)side[1], (double)side[2], waves, stuck, (double)shut, (double)open);
  EXPECT(claws == 3 && side[0] * side[1] < 0.0f && fabsf(side[2]) < 0.3f && waves == 1 && stuck >= STUCK_T + 18 && fabsf(shut - 20.0f * GUARD_K) < 0.01f && open == 20.0f && !shelled(g.mo[k]), buf);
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
    if (wave_dist(0) < 1.4f || !p.grounded) g_pads[0].btn |= 1u << PAD_R2;      // (the wave of the emperor crab)
    const Hits h = step_hits();
    bool touched = false;                                          // (a body that walks into them is not a blow)
    for (int k = 0; k < MAX_MONSTERS; ++k)
      touched |= g.mo[k].alive && (g.mo[k].state == SH_CIRCLE || g.mo[k].state == LA_SWIM || g.mo[k].state == PI_SCHOOL || g.mo[k].state == CR_WALK) && dist2d(g.mo[k].pos, p.pos) < monster_r(g.mo[k]) + PL_R + 0.3f;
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
  static const Case C[9] = { { "due squali", { MO_SQUALO, MO_SQUALO }, 2, false },
                             { "due lanterne", { MO_LANTERNA, MO_LANTERNA }, 2, false },
                             { "tre piranha", { MO_PIRANHA, MO_PIRANHA, MO_PIRANHA }, 3, false },
                             { "un granchio", { MO_GRANCHIO }, 1, false },
                             { "un tentacolo", { MO_TENTACOLO }, 1, false },
                             { "uno squalo, una lanterna e un piranha", { MO_SQUALO, MO_LANTERNA, MO_PIRANHA }, 3, false },
                             { "lo squalo martello", { MO_SQUALO }, 1, true },
                             { "la gran lanterna", { MO_LANTERNA }, 1, true },
                             { "il granchio reale", { MO_GRANCHIO }, 1, true } };
  for (const Case& c : C) {
    char first[400];
    int left = 0;
    const int hits = stroll(c.who, c.n, c.elite, 7200, &left, first, sizeof(first));
    snprintf(buf, sizeof(buf), "%s, due minuti: uscito da %d segni, colpi presi %d%s", c.what, left, hits, first);
    EXPECT(left >= 10 && hits == 0, buf);
  }
  plain(false);
}

TEST_CASE("8) mini-boss: dovunque stia fermo un eroe nell'ultima zona della sua mappa, ci arriva e lo colpisce") {
  for (int map = 0; map < 3; ++map) {
    const bool in = field(map, 1, "1", 2);
    const int type = g.L.miniboss;
    int cells = 0, missed = 0, slowest = 0, bx = -1, bz = -1;
    long frames = 0;
    for (int cz = 0; cz < g.L.H && in && type >= 0; ++cz)
      for (int cx = (cz * 3) % 4; cx < g.L.W; cx += 4) {               // (one cell in four, a different row each time)
        if (g.L.zone[cz][cx] != g.zone || level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK | BODY_PIT)) continue;
        const Vec3 p = cell_center(&g.L, cx, cz);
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
          printf("    mancata: colonna %d, riga %d: %.1f %.1f (eroe %.1f %.1f, a %.1f m) stato %d azione %d cd %d %d v %.1f %.1f", cx + 1, cz + 1, (double)m.pos.x, (double)m.pos.z,
                 (double)p.x, (double)p.z, (double)dist2d(m.pos, p), m.state, m.el_act, m.cd, m.el_cd, (double)m.vx, (double)m.vz);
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

TEST_CASE("9) quanti triangoli: ogni mostro al piu' 1000 in ogni posa (il piranha 300), i mini-boss 1700") {
  plain(true);
  for (int t = 0; t < NT; ++t) {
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
    EXPECT(least[0] >= 60 && most[0] <= (TYPES[t] == MO_PIRANHA ? 300 : 1000) && (!elite || most[1] <= 1700), buf);
  }
  plain(false);
}

TEST_CASE("10) i giocatori automatici finiscono le tre mappe di Nettuno in 1, 2 e 4, anche con Marea, senza cadere mai in una fossa") {
  struct Group { int n; const char* chars; };
  static const Group G[4] = { { 1, "0" }, { 1, "8" }, { 2, "18" }, { 4, "0123" } };
  game_set_cards_enabled(g, true);
  for (int map = 0; map < 3; ++map)
    for (const Group& gr : G) {
      open_fight_game(gr.chars, map);
      int at = -1;
      for (int i = 0, k = map; i < maps_count(); ++i)
        if (maps_world(i) == WORLD_NETTUNO && k-- == 0) at = i;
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
      snprintf(buf, sizeof(buf), "%s in %d (%s): %s in %.1f minuti, cadute %d, in una fossa %d, zone rifatte %d", g.L.name, gr.n, gr.chars, won ? "finita" : "NON finita",
               (double)f / 3600.0, g.deaths, g_falls, g.wipes);
      EXPECT(won && f >= 4500 && f <= 21600 && (g_falls == 0 || g.deaths == 0) && g.wipes <= 1, buf);
    }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("11) la stessa lotta due volte, fotogramma per fotogramma: tutti i mostri di Nettuno insieme") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    field(1, 3, "028", 1);
    g.rng = 0x12345678u;
    for (int t = 0; t < NT; ++t)
      for (int k = 0; k < 3; ++k) monster_spawn(g, TYPES[t], false, 0);
    miniboss_spawn(g, MO_SQUALO);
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

// --- held by a tentacle, Marea -----------------------------------------------------------------------------------------------------

TEST_CASE("12) la presa: chi resta nel cerchio e' sollevato 4 secondi, perde vita piano (mai l'ultima) e niente altro lo ferisce; si libera premendo il salto o se un compagno colpisce il "
          "tentacolo; mai chi e' solo; poi per due secondi nessuno lo riprende") {
  plain(true);
  int frames[3] = { 0, 0, 0 };
  float lost = 0.0f, hurt = 0.0f, low = 0.0f;
  bool marked = false;
  for (int how = 0; how < 3; ++how) {
    const Vec3 c = on_plain(2, "00");
    put(0, c + v3(0, 0, 5.0f));
    put(1, how == 2 ? c + v3(0, 0, -5.8f) : c + v3(12.0f, 0, 6.0f));
    const int k = spawn_at(MO_TENTACOLO, c);
    g.mo[k].el_swarm = 2;                                           // (the grip next)
    float hp = 0.0f;
    for (int f = 0; f < 420; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      if (how == 1 && g.pl[0].held > 0) g_pads[0].btn = (f / 5) & 1 ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
      if (how == 2 && g.pl[0].held > 0) {
        g_pads[1].ry = 1.0f;
        g_pads[1].btn = 1u << PAD_R;
      }
      if (how == 0 && g.mo[k].state == TE_GRAB) marked |= g.mo[k].state_t < 30 && in_marks(g.pl[0].pos, 0.0f, 0);
      g.pl[1].hp = g.pl[1].hp_max;
      if (how == 0 && g.pl[0].held == 150) {
        const float a = g.pl[0].hp;
        hurt = hurt_player(g, 0, 10.0f, c, 5.0f) ? 10.0f : 0.0f;
        hurt += a - g.pl[0].hp;
        hp = g.pl[0].hp;
      }
      if (how == 0 && g.pl[0].held == 60) g.pl[0].hp = 2.0f;
      step();
      if (g.pl[0].held > 0) frames[how]++;
      if (how == 0 && g.pl[0].held == 62) lost = hp - g.pl[0].hp;
      if (frames[how] && g.pl[0].held <= 0) break;
    }
    if (how == 0) low = g.pl[0].hp;
  }
  memset(g_pads, 0, sizeof(g_pads));
  const bool rest = g.pl[0].held == -HELD_REST || g.pl[0].held < 0;
  snprintf(buf, sizeof(buf), "segnata %s, sollevato %d fotogrammi (altri colpi %.0f, in un secondo e mezzo perde %.0f, con 2 di vita ne restano %.0f); premendo il salto %d; con un compagno che spara al "
           "tentacolo %d; poi al sicuro %s", marked ? "si'" : "NO", frames[0], (double)hurt, (double)lost, (double)low, frames[1], frames[2], rest ? "si'" : "NO");
  EXPECT(marked && frames[0] >= HELD_T - 3 && frames[0] <= HELD_T + 1 && hurt == 0.0f && lost >= 2.0f * HELD_DMG && lost <= 3.0f * HELD_DMG && low == 2.0f && frames[1] < 130 && frames[1] > 40 &&
             frames[2] < 140 && frames[2] > 5 && rest, buf);
  // Alone never.
  const Vec3 c = on_plain(1, "0");
  put(0, c + v3(0, 0, 5.0f));
  const int k = spawn_at(MO_TENTACOLO, c);
  int grabs = 0;
  for (int f = 0; f < 1500; ++f) {
    put(0, c + v3(0, 0, 5.0f));
    step_hits();
    grabs += g.mo[k].state == TE_GRAB;
  }
  EXPECT(grabs == 0, "un eroe solo non e' mai preso");
  plain(false);
}

TEST_CASE("13) Marea: tre bolle che feriscono i mostri e guariscono i compagni; l'onda respinge, ferisce e guarisce una volta ciascuno; le sue carte") {
  plain(true);
  open_game(save_dir("marea"));
  Vec3 c = on_plain(3, "800");
  put(0, c);
  put(1, c + v3(0, 0, 4.0f));
  g.pl[0].ammo = pl_ammo_max(g.pl[0]);
  g.pl[1].hp = 50.0f;
  int bubbles = 0;
  for (int f = 0; f < 80; ++f) {
    put(0, c);
    const float h = g.pl[1].hp;
    put(1, c + v3(0, 0, 4.0f));
    g.pl[1].hp = h;
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
    int n = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == SK_BUBBLE;
    bubbles = n > bubbles ? n : bubbles;
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float healed = g.pl[1].hp - 50.0f;
  const int k = spawn_at(MO_LANTERNA, c + v3(0, 0, 3.0f));
  float hit = g.mo[k].hp;
  put(1, c + v3(12, 0, 6));
  for (int f = 0; f < 60; ++f) {
    put(0, c);
    g.mo[k].pos = c + v3(0, 0, 3.0f);
    g.mo[k].cd = 100000;
    g.mo[k].el_cd = 100000;
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
  }
  memset(g_pads, 0, sizeof(g_pads));
  hit -= g.mo[k].hp;
  snprintf(buf, sizeof(buf), "%d bolle; a un compagno a 4 m ridanno %.0f (%.0f l'una), a una lanterna a 3 m tolgono %.0f", bubbles, (double)healed, (double)SEA_BUBBLE_HEAL, (double)hit);
  EXPECT(bubbles == SEA_BUBBLE_N && healed >= SEA_BUBBLE_HEAL && healed <= 3.0f * SEA_BUBBLE_HEAL && hit >= SEA_BUBBLE_DMG && hit <= 3.0f * SEA_BUBBLE_DMG, buf);
  // The wave: two monsters, a team mate within it and one out of it.
  for (int big = 0; big < 2; ++big) {
    c = on_plain(3, "800");
    put(0, c);
    put(1, c + v3(3.0f, 0, 0));
    put(2, c + v3(6.4f, 0, 0));
    g.pl[0].hp = g.pl[1].hp = g.pl[2].hp = 40.0f;
    if (big) g.pl[0].cards |= card_bit(CA_ONDA_ALTA) | card_bit(CA_ACQUA_CHIARA);
    g.pl[0].charge = pl_special_cost(g.pl[0]);
    const int a = spawn_at(MO_LUPO, c + v3(0, 0, 2.5f)), b = spawn_at(MO_LUPO, c + v3(0, 0, -8.5f));
    g.mo[a].cd = g.mo[b].cd = 100000;
    g.mo[a].stun_t = g.mo[b].stun_t = 100;
    const float ha = g.mo[a].hp, hb = g.mo[b].hp, d0 = dist2d(g.mo[a].pos, c);
    for (int f = 0; f < 60; ++f) {
      g_pads[0].btn = f == 2 || f == 3 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
      step();
    }
    int pool = 0;
    for (int i = 0; i < MAX_MARKERS; ++i) pool += g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == POOL_CLEAR;
    const float h0 = g.pl[0].hp;
    step(120);
    const float more = g.pl[0].hp - h0;
    snprintf(buf, sizeof(buf), "l'onda%s: %.0f a chi e' a 2,5 m (spinto di %.1f m), %.0f a chi e' a 8,5; ridà %.0f a lei, %.0f a chi e' a 3 m, %.0f a chi e' a 6,4; pozze %d (%.0f in due secondi)", big ? " alta" : "",
             (double)(ha - g.mo[a].hp), (double)(dist2d(g.mo[a].pos, c) - d0), (double)(hb - g.mo[b].hp), (double)(h0 - 40.0f), (double)(g.pl[1].hp - 40.0f), (double)(g.pl[2].hp - 40.0f), pool, (double)more);
    EXPECT(ha - g.mo[a].hp == SURGE_DMG && dist2d(g.mo[a].pos, c) - d0 > 0.6f && hb == g.mo[b].hp && h0 - 40.0f >= SURGE_HEAL && g.pl[1].hp - 40.0f == SURGE_HEAL && g.pl[2].hp - 40.0f == (big ? SURGE_HEAL : 0.0f) &&
               pool == big && (big ? more >= 10.0f : more == 0.0f), buf);
  }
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
  static const int TY[] = { MO_GRANCHIO };
  int map = -1;
  for (int i = 0, k = 2; i < maps_count(); ++i)              // the third map of the planet: every kind is there
    if (maps_world(i) == WORLD_NETTUNO && k-- == 0) map = i;
  for (int type : TY)
    for (int zone = 0; zone < 3; ++zone) {
      Vec3 a = v3(0, 0, 0), b = v3(0, 0, 0);
      const int bad = never_there(map, zone, type, 12, &a, &b);
      snprintf(buf, sizeof(buf), "%s, zona %d di %s: in un minuto non arriva %d volte su 12 (l'ultima da %.1f %.1f a %.1f %.1f)", MONS[type].name, zone + 1, g.L.name, bad,
               (double)a.x, (double)a.z, (double)b.x, (double)b.z);
      EXPECT(bad == 0, buf);
    }
}

static void pictures(void) {
  printf("schermate in %s\n", g_shots);
  plain(true);
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < NT; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      const Vec3 c = on_plain(TYPES[t] == MO_TENTACOLO ? 2 : 1, "00");
      const Vec3 at = c + v3(0, 0, TYPES[t] == MO_PIRANHA ? 4.0f : (TYPES[t] == MO_GRANCHIO ? 2.6f : 5.0f));
      put(0, at);
      if (TYPES[t] == MO_PIRANHA)
        for (int q = 1; q < 6; ++q) spawn_at(MO_PIRANHA, c + v3(-0.8f + 0.3f * (float)q, 0, -0.4f * (float)(q & 1)));
      const int k = spawn_at(TYPES[t], c, e);
      int shots = 0, prev = -1;
      for (int f = 0; f < 600 && shots < 4 && k >= 0; ++f) {
        if (g.pl[0].held <= 0) put(0, at);
        g.pl[0].invuln = g.mo[k].state == TE_GRAB ? 0 : 10;
        step_hits();
        const Monster& m = g.mo[k];
        if (m.state != prev || (shots > 0 && f % 25 == 0)) {
          char name[64];
          snprintf(name, sizeof(name), "%s%d_%s_%d", e ? "b" : "a", t, MONS[TYPES[t]].word, shots++);
          step(m.state == SH_LEAP ? 12 : (TYPES[t] == MO_TENTACOLO ? 34 : 14));
          const float big = TYPES[t] == MO_TENTACOLO ? 2.2f : 1.0f;
          close_up(name, m.pos, 0.5f, (e ? 4.0f : 2.6f) * big, (e ? 6.5f : 4.0f) * big);
        }
        prev = m.state;
      }
    }
  // Marea: standing, her bubbles, her wave.
  Vec3 c = on_plain(2, "80");
  put(0, c);
  put(1, c + v3(1.6f, 0, 0));
  g.pl[0].yaw = 0.4f;
  step(6);
  close_up("c_marea_0", c + v3(0.6f, 0, 0), 0.3f, 1.9f, 3.4f);
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  for (int f = 0; f < 16; ++f) {
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
  }
  close_up("c_marea_1", c + v3(0.4f, 0, 1.0f), 0.9f, 2.2f, 4.2f);
  for (int f = 0; f < 18; ++f) {
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    step();
  }
  close_up("c_marea_2", c, 0.5f, 6.0f, 9.0f);
  memset(g_pads, 0, sizeof(g_pads));
  plain(false);
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

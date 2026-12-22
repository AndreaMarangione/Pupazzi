// Tests of the monsters and of the mini-bosses of Uranus (0.13: see docs/pianeti/urano.md and the head of game/sim/worlds/urano.cpp), of the
// slick ice, of the heroes closed in the ice and of Rotolo (game/sim/worlds/urano_gelo.cpp): each monster comes out and acts on the
// three maps, never out of the zone, in a gorge or in a wall; every blow is marked before it comes and strikes whoever stays, not who
// steps out of the mark (or jumps the leap and the slide); on the slick ice one starts slowly and stops two metres further on, Rotolo
// does not slide; who is pushed on it slides away and slams into the wall; the wolves close round their hero and howl, the penguin's
// three snowballs side by side, the bats one at a time and then out of reach, the walrus dazed against a wall; the leader's three
// leaps, the king's giant snowball and row, the great walrus's slide that bounces; no damage is unavoidable; nobody is pushed into a
// gorge; the mini-bosses reach a hero wherever they stand; triangles; the bots beat the mini-bosses and finish the maps, with Rotolo
// too; the same fight twice.
//   make build/native/test_urano_mostri && ./build/native/test_urano_mostri [--immagini DIR]
#define BT_WORLD WORLD_URANO
#define BT_BOSS BOSS_YETI
#define BT_ACTS 9
#define BT_BASE "/tmp/pupazzi_test_urano_mostri_XXXXXX"
#include "game/sim/worlds/urano.h"
#include "boss_test.h"

using namespace urano;

static const int TYPES[4] = { MO_LUPO, MO_PINGUINO, MO_PIPISTRELLO, MO_TRICHECO };

// An open plain 31 x 21 in place of the first map (PUPAZZI_MAPS): nothing in the way; a wall to the west of the middle, a sheet of slick
// ice to the east with a wall behind it, a gorge to the south-west.
static const char* const PIANA =
  "nome: Piana\nmondo: urano\nstile: ariel\nzona 1: pipistrelli 1\n---\n"
  "#################################\n"
  "#..............................p#\n"
  "#...............................#\n"
  "#...............................#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
  "#.....#...........iiiiiiiii#....#\n"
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
  snprintf(path, sizeof(path), "%s/urano1.txt", save_dir("mappe"));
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
  const Vec3 c = cell_center(&g.L, 12, 10);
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

TEST_CASE("1) ogni mostro e ogni mini-boss di Urano esce e agisce per 20 secondi sulle tre mappe, senza uscire dalla zona, entrare nei muri o in una gola") {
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
  g.mo[k].el_cd = 100000;               // (no howl, no belly)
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

static bool jump_leap(const Monster& m) { return m.state == WOLF_LEAP && dist2d(m.pos, g.pl[0].pos) < 3.0f; }
static bool jump_slide(const Monster& m) { return m.state == WAL_SLIDE && dist2d(m.pos, g.pl[0].pos) < 2.5f; }

TEST_CASE("2) ogni colpo e' segnato prima di arrivare: chi resta e' colpito, chi esce dal segno (o salta il balzo e la scivolata) no") {
  plain(true);
  const float k = diff_dmg(g);
  struct Case { const char* what; int type; float d, dmg; int frames; };
  const Case C[5] = { { "il balzo del lupo", MO_LUPO, 4.0f, 14.0f, 90 }, { "la palla di neve del pinguino", MO_PINGUINO, 7.0f, 9.0f, 170 },
                      { "la picchiata del pipistrello", MO_PIPISTRELLO, 3.1f, 5.0f, 90 }, { "le zanne del tricheco", MO_TRICHECO, 2.2f, 22.0f, 90 },
                      { "la scivolata del tricheco", MO_TRICHECO, 6.0f, 22.0f, 130 } };
  for (const Case& c : C) {
    const Blow s = blow_scene(c.type, false, c.d, 0, 400), l = blow_scene(c.type, false, c.d, 1, c.frames);
    snprintf(buf, sizeof(buf), "%s: chi resta prende %.0f (%.0f), dentro un segno da almeno 24 fotogrammi %s; chi esce %.0f", c.what, (double)s.hit, (double)(c.dmg * k),
             s.marked ? "si'" : "NO", (double)l.hit);
    EXPECT(s.hits == 1 && fabsf(s.hit - c.dmg * k) < 0.05f && s.marked && l.hits == 0 && l.seen >= 0, buf);
  }
  const Blow j = blow_scene(MO_LUPO, false, 4.0f, 2, 90, jump_leap), s = blow_scene(MO_TRICHECO, false, 6.0f, 2, 130, jump_slide);
  snprintf(buf, sizeof(buf), "chi salta il balzo prende %.0f, chi salta la scivolata %.0f", (double)j.hit, (double)s.hit);
  EXPECT(j.hits == 0 && s.hits == 0, buf);
  plain(false);
}

// Hero `who` from the west runs east for `run` frames, then lets the stick go: how far they go on; *half: frames to reach half of their speed.
static float coast(const char* who, Vec3 from, int run, int* half) {
  field(0, 1, who);
  put(0, from);
  *half = -1;
  const float v = pl_speed(g.pl[0]);
  for (int f = 0; f < run; ++f) {
    g_pads[0].lx = 1.0f;
    const Vec3 p = g.pl[0].pos;
    step();
    keep_alive();
    if (*half < 0 && dist2d(p, g.pl[0].pos) > 0.5f * v * DT) *half = f;
  }
  memset(g_pads, 0, sizeof(g_pads));
  const Vec3 at = g.pl[0].pos;
  for (int f = 0; f < 240; ++f) {
    step();
    keep_alive();
  }
  return dist2d(at, g.pl[0].pos);
}

TEST_CASE("3) il ghiaccio liscio: si parte piano e ci si ferma due metri piu' in la', mai piu' lontano dell'orlo dei buchi; Rotolo non scivola; chi e' spinto scivola via e "
          "sbatte contro il muro") {
  plain(true);
  int h[3];
  field(0, 1, "0");
  const Vec3 snow = cell_center(&g.L, 9, 14);
  const Vec3 ice = cell_center(&g.L, 18, 8);
  const float a = coast("0", snow, 40, &h[0]), b = coast("0", ice, 40, &h[1]), c = coast("7", ice, 40, &h[2]);
  snprintf(buf, sizeof(buf), "Astro sulla neve si ferma dopo %.2f m (meta' velocita' in %d fotogrammi), sul ghiaccio dopo %.2f (in %d); Rotolo sul ghiaccio %.2f (in %d)", (double)a, h[0],
           (double)b, h[1], (double)c, h[2]);
  EXPECT(a < 0.3f && b > 1.2f && b < 2.2f && c < 0.3f && h[1] > h[0] + 6 && h[2] == h[0], buf);
  EXPECT((float)ICE_OFF + 0.5f > b, "chi lascia la leva sul ghiaccio si ferma prima di un buco (ICE_OFF)");
  // In the air one steers as always; the slide of a hero never ends in a wall.
  field(0, 1, "0");
  put(0, cell_center(&g.L, 25, 8));
  g.pl[0].vx = 5.0f;
  for (int f = 0; f < 120; ++f) step(), keep_alive();
  EXPECT(level_body_ok(&g.L, g.pl[0].pos.x, g.pl[0].pos.z, 0.0f, PL_R - 0.05f, PL_STEP, BODY_WALK), "contro il muro lo scivolone finisce li'");
  // A wolf pushed: on the snow and on the ice, towards the wall.
  float far[2], hurt[2];
  int stun[2];
  for (int w = 0; w < 2; ++w) {
    field(0, 1, "0");
    put(0, cell_center(&g.L, 15, 18));
    const Vec3 p = w ? cell_center(&g.L, 24, 8) : snow;
    const int k = spawn_at(MO_LUPO, p);
    Monster& m = g.mo[k];
    m.cd = 100000;
    m.stun_t = 50;                                                 // (stunned: only the push moves it)
    m.kx = 12.0f;
    m.push_by = 1;
    const float hp = m.hp;
    stun[w] = 0;
    for (int f = 0; f < 50; ++f) {
      step();
      keep_alive();
      stun[w] = m.stun_t > stun[w] ? m.stun_t : stun[w];
      if (m.hp < hp) break;
    }
    far[w] = dist2d(p, m.pos);
    hurt[w] = hp - m.hp;
  }
  snprintf(buf, sizeof(buf), "un lupo spinto: sulla neve %.1f m e %.0f di danno; sul ghiaccio %.1f m, sbatte: %.0f di danno, stordito %d fotogrammi", (double)far[0], (double)hurt[0], (double)far[1],
           (double)hurt[1], stun[1]);
  EXPECT(hurt[0] == 0.0f && fabsf(hurt[1] - SLAM_DMG) < 0.1f && far[1] > 1.2f && stun[1] >= SLAM_STUN - 2, buf);
  plain(false);
}

TEST_CASE("4) il pinguino: tre palle di neve affiancate, ognuna con il suo cerchio, chi e' preso rallenta; con un eroe addosso scivola via sulla pancia; tira sopra i muri") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  const Vec3 t = c + v3(0, 0, 7.0f);
  put(0, t);
  spawn_at(MO_PINGUINO, c);
  int balls = 0, prev = 0, circles = 0, chilled = 0;
  float side = 0.0f;
  for (int f = 0; f < 150; ++f) {
    put(0, t);
    step_hits();
    int n = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == SK_SNOWBALL;
    if (n > prev) balls += n - prev;
    prev = n;
    const int q = marks(MK_LOB);
    circles = q > circles ? q : circles;
    for (int i = 0; i < MAX_MARKERS; ++i)
      if (g.mk[i].alive && g.mk[i].kind == MK_LOB) side = fmaxf(side, fabsf(g.mk[i].pos.x - t.x));
    chilled = g.pl[0].chill_t > chilled ? g.pl[0].chill_t : chilled;
  }
  // The speed of who has been caught.
  field(0, 1, "0");
  put(0, cell_center(&g.L, 9, 14));
  chill_player(g, 0, CHILL_T);
  g_pads[0].lx = 1.0f;
  step(20);
  const float v = g.pl[0].vx;
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "%d palle, %d cerchi insieme, i due di lato a %.1f m; chi e' preso rallenta per %d fotogrammi (a %.1f m/s invece di %.1f)", balls, circles, (double)side, chilled,
           (double)v, (double)pl_speed(g.pl[0]));
  EXPECT(balls == 3 && circles == 3 && fabsf(side - BALL_SIDE) < 0.1f && chilled >= CHILL_T - 1 && fabsf(v - CHILL_K * pl_speed(g.pl[0])) < 0.1f, buf);
  c = on_plain(1, "0");
  put(0, c + v3(0, 0, 2.0f));
  const int k2 = spawn_at(MO_PINGUINO, c);
  g.mo[k2].cd = 100000;
  int belly = 0;
  for (int f = 0; f < 70; ++f) {
    g.pl[0].invuln = 10;
    step();
    belly += g.mo[k2].state == PEN_BELLY;
  }
  const float away = dist2d(g.mo[k2].pos, g.pl[0].pos);
  c = on_plain(1, "0");
  put(0, cell_center(&g.L, 3, 8));
  spawn_at(MO_PINGUINO, cell_center(&g.L, 10, 8));
  float hurt = 0.0f;
  for (int f = 0; f < 260; ++f) {
    put(0, cell_center(&g.L, 3, 8));
    hurt += step_hits().dmg[0];
  }
  snprintf(buf, sizeof(buf), "con un eroe a 2 m scivola via (%d fotogrammi sulla pancia, poi a %.1f m); a un eroe dietro il muro fa %.0f", belly, (double)away, (double)hurt);
  EXPECT(belly >= 20 && away > 5.0f && hurt > 0.0f, buf);
  plain(false);
}

TEST_CASE("5) i lupi circondano l'eroe e ululano (colpiti, tacciono); i pipistrelli scendono uno alla volta e poi risalgono fuori tiro; il tricheco contro un muro resta stordito e "
          "lascia ghiaccio dietro di se'") {
  plain(true);
  // Four wolves that may not leap: each on its own side.
  Vec3 c = on_plain(1, "0");
  put(0, c);
  int w[4];
  for (int k = 0; k < 4; ++k) {
    w[k] = spawn_at(MO_LUPO, c + v3(-1.5f + (float)k, 0, 6.0f));
    g.mo[w[k]].el_cd = 100000;
  }
  for (int f = 0; f < 240; ++f) {
    put(0, c);
    for (int k = 0; k < 4; ++k) g.mo[w[k]].cd = 100000;
    step();
    keep_alive();
  }
  float gap = 9.0f;
  for (int k = 0; k < 4; ++k)
    for (int q = 0; q < k; ++q)
      gap = fminf(gap, fabsf(d_wrap_pi(yaw_of(g.mo[w[k]].pos.x - c.x, g.mo[w[k]].pos.z - c.z) - yaw_of(g.mo[w[q]].pos.x - c.x, g.mo[w[q]].pos.z - c.z))));
  // The howl: they all run faster; struck, the one that howls falls silent.
  int howl[2] = { 0, 0 }, fast[2] = { 0, 0 };
  for (int hit = 0; hit < 2; ++hit) {
    for (int k = 0; k < 4; ++k) g.mo[w[k]].el_cd = k == 0 ? 0 : 100000, g.mo[w[k]].strafe_t = 0, g.mo[w[k]].state = 0;
    for (int f = 0; f < 90; ++f) {
      put(0, c);
      for (int k = 0; k < 4; ++k) g.mo[w[k]].cd = 100000;
      if (hit && howl[1] == 10) damage_monster(g, w[0], 1.0f, 0, v3(0, 0, 1), 0.0f, false);
      step();
      keep_alive();
      howl[hit] += g.mo[w[0]].state == WOLF_HOWL;
    }
    for (int k = 0; k < 4; ++k) fast[hit] += g.mo[w[k]].strafe_t > 0;
  }
  snprintf(buf, sizeof(buf), "quattro lupi: almeno %.0f gradi tra l'uno e l'altro; l'ululato dura %d fotogrammi e ne fa correre %d; colpito dopo 10 tace a %d e non ne corre nessuno (%d)",
           (double)(gap * 180.0f / D_PI), howl[0], fast[0], howl[1], fast[1]);
  EXPECT(gap > 1.1f && howl[0] >= HOWL_T - 2 && fast[0] == 4 && howl[1] <= 14 && fast[1] == 0, buf);
  // Six bats.
  c = on_plain(1, "0");
  put(0, c);
  for (int k = 0; k < 6; ++k) spawn_at(MO_PIPISTRELLO, c + dir_yaw(D_TWO_PI * (float)k / 6.0f) * 4.0f);
  int most = 0, bites = 0, two = 0, last = -100, high = 0;
  float far = 0.0f;
  for (int f = 0; f < 1200; ++f) {
    put(0, c);
    int aim = 0;
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      aim += g.mo[k].alive && (g.mo[k].state == BAT_AIM || g.mo[k].state == BAT_SWOOP);
      high += g.mo[k].alive && g.mo[k].state == BAT_RISE && g.mo[k].fly > 2.8f;
      if (f > 200 && g.mo[k].alive) far = fmaxf(far, dist2d(g.mo[k].pos, c));
    }
    most = aim > most ? aim : most;
    const Hits h = step_hits();
    if (h.blow[0]) {
      bites++;
      two += f - last < 12;
      last = f;
    }
  }
  snprintf(buf, sizeof(buf), "sei pipistrelli su un eroe fermo per 20 s: %d morsi, mai due insieme (%d), al piu' %d che scende, poi in alto (%d fotogrammi), entro %.1f m", bites, two, most, high,
           (double)far);
  EXPECT(bites >= 8 && two == 0 && most == 1 && high > 200 && far < 8.5f, buf);
  // The walrus towards the wall in the west: dazed, more damage, ice behind it.
  c = on_plain(1, "0");
  const Vec3 at = cell_center(&g.L, 13, 8), t = cell_center(&g.L, 8, 8);
  put(0, t);
  const int k = spawn_at(MO_TRICHECO, at);
  int dazed = 0, ice = 0;
  float took = 0.0f;
  for (int f = 0; f < 420; ++f) {
    put(0, t);
    g.pl[0].invuln = 10;
    step_hits();
    int n = 0;
    for (int i = 0; i < MAX_MARKERS; ++i) n += g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == POOL_ICE;
    ice = n > ice ? n : ice;
    if (g.mo[k].state == WAL_DAZED && !dazed++) {
      const float hp = g.mo[k].hp;
      damage_monster(g, k, 10.0f, 0, v3(0, 0, 1), 0.0f, false);
      took = hp - g.mo[k].hp;
    }
    if (dazed && g.mo[k].state != WAL_DAZED) break;
  }
  snprintf(buf, sizeof(buf), "il tricheco contro il muro: stordito %d fotogrammi, un colpo da 10 gli fa %.0f; %d chiazze di ghiaccio dietro", dazed, (double)took, ice);
  EXPECT(dazed >= DAZED_T - 2 && dazed <= DAZED_T + 2 && fabsf(took - 10.0f * DAZED_K) < 0.01f && ice >= 4, buf);
  plain(false);
}

TEST_CASE("6) i mini-boss: tre balzi di fila e poi il fiatone; la palla gigante che cresce, poi cinque palle in fila, e la scivolata; la scivolata che rimbalza due volte e "
          "stordisce solo contro un muro; i rinforzi") {
  plain(true);
  Vec3 c = on_plain(1, "0");
  put(0, c + v3(0, 0, 5.0f));
  int k = spawn_at(MO_LUPO, c, true);
  g.mo[k].el_swarm = 0;
  int leaps = 0, prev = -1, pant = 0;
  for (int f = 0; f < 900; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    leaps += m.state == WOLF_LEAP && prev != WOLF_LEAP;
    if (m.state == WOLF_REST && m.el_act == EM_THREE_LEAPS) pant++;
    prev = m.state;
    if (pant > 0 && m.state != WOLF_REST) break;
  }
  int before = count(MO_LUPO);
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  step(4);
  const int c1 = count(MO_LUPO) - before;
  g.mo[k].hp = g.mo[k].hp_max * 0.3f;
  step(4);
  const int c2 = count(MO_LUPO) - before;
  snprintf(buf, sizeof(buf), "il capobranco: %d balzi di fila, poi fermo %d fotogrammi; chiama %d lupi a 2/3 e %d in tutto a 1/3", leaps, pant, c1, c2);
  EXPECT(leaps == LEAPS && pant >= BREATH_T - 2 && pant <= BREATH_T + 2 && c1 == 2 && c2 == 4, buf);
  // The penguin king: ball, row, ball; it slips away from who comes near.
  c = on_plain(1, "0");
  const Vec3 t = c + v3(0, 0, 7.0f);
  put(0, t);
  k = spawn_at(MO_PINGUINO, c, true);
  int big = 0, row = 0, was = 0;
  float r0 = 9.0f, r1 = 0.0f, gone = 0.0f;
  Vec3 b0 = c;
  for (int f = 0; f < 900 && row < 5; ++f) {
    put(0, t);
    g.pl[0].invuln = 10;
    step_hits();
    int n = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) {
      const Shot& s = g.sh[i];
      if (!s.alive || s.kind != SK_BIGBALL) continue;
      if (!was) b0 = s.pos;
      n++;
      r0 = fminf(r0, s.r);
      r1 = fmaxf(r1, s.r);
      gone = fmaxf(gone, dist2d(b0, s.pos));
    }
    big += n && !was;
    was = n;
    row = g.mo[k].el_act == EM_VOLLEY && g.mo[k].el_swarm > row ? g.mo[k].el_swarm : row;
  }
  g.mo[k].el_cd = 200;
  g.mo[k].cd = 0;
  g.mo[k].el_act = EM_NONE;
  put(0, g.mo[k].pos + v3(0, 0, 2.0f));
  const float d0 = 2.0f;
  int belly = 0;
  for (int f = 0; f < 90; ++f) {
    g.pl[0].invuln = 10;
    step_hits();
    belly += g.mo[k].el_act == EM_BELLY;
  }
  const float d1 = dist2d(g.mo[k].pos, g.pl[0].pos);
  before = count(MO_PIPISTRELLO);
  g.mo[k].hp = g.mo[k].hp_max * 0.6f;
  step(4);
  const int bats = count(MO_PIPISTRELLO) - before;
  snprintf(buf, sizeof(buf), "il re pinguino: %d palla gigante (da %.2f a %.2f m di raggio in %.1f m), poi %d palle in fila; con un eroe a %.0f m scivola via (%d fotogrammi, a %.1f m); chiama %d "
           "pipistrelli", big, (double)r0, (double)r1, (double)gone, row, (double)d0, belly, (double)d1, bats);
  EXPECT(big == 1 && r0 < BIG_R0 + 0.1f && r1 > 0.9f && gone > 6.0f && row == 5 && belly >= 30 && d1 > 5.0f && bats == 4, buf);
  // The great walrus towards the wall in the west, aslant: it bounces, the stretches marked together.
  c = on_plain(1, "0");
  const Vec3 at = cell_center(&g.L, 14, 7);
  put(0, at + v3(-3.8f, 0, 1.4f));
  k = spawn_at(MO_TRICHECO, at, true);
  int lanes = 0, bounces = 0, dazed = 0;
  bool wall = false;
  for (int f = 0; f < 500; ++f) {
    put(0, at + v3(-3.8f, 0, 1.4f));
    g.pl[0].invuln = 10;
    step_hits();
    const Monster& m = g.mo[k];
    if (m.state == WAL_AIM && !lanes) {
      lanes = marks(MK_LANE);
      wall = m.el_fan[1] > 0.5f;
    }
    if (m.state == WAL_SLIDE) bounces = m.el_swarm > bounces ? m.el_swarm : bounces;
    dazed += m.state == WAL_DAZED;
    if (lanes && (m.state == WAL_REST || (dazed && m.state != WAL_DAZED))) break;
  }
  before = count(MO_PINGUINO);
  g.mo[k].hp = g.mo[k].hp_max * 0.45f;
  step(4);
  const int pens = count(MO_PINGUINO) - before;
  snprintf(buf, sizeof(buf), "il gran tricheco: %d corsie segnate insieme, %d rimbalzi, finisce contro un muro %s: stordito %d fotogrammi; a meta' vita chiama %d pinguini", lanes, bounces,
           wall ? "si'" : "no", dazed, pens);
  EXPECT(lanes >= 2 && bounces == lanes - 1 && (wall ? dazed >= DAZED_T - 2 : dazed == 0) && pens == 2, buf);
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
    if (wave_dist(0) < 1.4f || !p.grounded) g_pads[0].btn |= 1u << PAD_R2;      // (the wave of the great walrus)
    const Hits h = step_hits();
    bool touched = false;                                          // (a body that walks into them is not a blow)
    for (int k = 0; k < MAX_MONSTERS; ++k)
      touched |= g.mo[k].alive && (g.mo[k].state == WOLF_STALK || g.mo[k].state == PEN_WALK || g.mo[k].state == BAT_FLUTTER || g.mo[k].state == WAL_WALK) && dist2d(g.mo[k].pos, p.pos) < monster_r(g.mo[k]) + PL_R + 0.3f;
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
  static const Case C[8] = { { "due lupi", { MO_LUPO, MO_LUPO }, 2, false },
                             { "un pinguino", { MO_PINGUINO }, 1, false },
                             { "tre pipistrelli", { MO_PIPISTRELLO, MO_PIPISTRELLO, MO_PIPISTRELLO }, 3, false },
                             { "un tricheco", { MO_TRICHECO }, 1, false },
                             { "un lupo, un pinguino e un pipistrello", { MO_LUPO, MO_PINGUINO, MO_PIPISTRELLO }, 3, false },
                             { "il capobranco", { MO_LUPO }, 1, true },
                             { "il re pinguino", { MO_PINGUINO }, 1, true },
                             { "il gran tricheco", { MO_TRICHECO }, 1, true } };
  for (const Case& c : C) {
    char first[400];
    int left = 0;
    const int hits = stroll(c.who, c.n, c.elite, 7200, &left, first, sizeof(first));
    snprintf(buf, sizeof(buf), "%s, due minuti: uscito da %d segni, colpi presi %d%s", c.what, left, hits, first);
    EXPECT(left >= 10 && hits == 0, buf);
  }
  plain(false);
}

TEST_CASE("8) nessuno e' spinto in una gola: eroi fermi sull'orlo delle gole con ogni mostro e ogni mini-boss attorno") {
  int in = 0, hits = 0, scenes = 0;
  for (int e = 0; e < 2; ++e)
    for (int t = 0; t < 4; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      for (int map = 1; map < 3; ++map) {        // (Ariel has none)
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
  snprintf(buf, sizeof(buf), "%d scene, %d colpi, in una gola %d", scenes, hits, in);
  EXPECT(scenes >= 12 && hits >= 30 && in == 0, buf);
}

TEST_CASE("9) mini-boss: dovunque stia fermo un eroe nell'ultima zona della sua mappa, ci arriva e lo colpisce") {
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

TEST_CASE("10) quanti triangoli: ogni mostro al piu' 1000 in ogni posa (la pipistrello 300), i mini-boss 1700") {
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
    EXPECT(least[0] >= 60 && most[0] <= (TYPES[t] == MO_PIPISTRELLO ? 300 : 1000) && (!elite || most[1] <= 1700), buf);
  }
  plain(false);
}

TEST_CASE("11) i giocatori automatici finiscono le tre mappe di Urano in 1, 2 e 4, anche con Rotolo, senza cadere mai in una gola") {
  struct Group { int n; const char* chars; };
  static const Group G[4] = { { 1, "0" }, { 1, "7" }, { 2, "17" }, { 4, "0123" } };
  game_set_cards_enabled(g, true);
  for (int map = 0; map < 3; ++map)
    for (const Group& gr : G) {
      open_fight_game(gr.chars, map);
      int at = -1;
      for (int i = 0, k = map; i < maps_count(); ++i)
        if (maps_world(i) == WORLD_URANO && k-- == 0) at = i;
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
      snprintf(buf, sizeof(buf), "%s in %d (%s): %s in %.1f minuti, cadute %d, in una gola %d, zone rifatte %d", g.L.name, gr.n, gr.chars, won ? "finita" : "NON finita",
               (double)f / 3600.0, g.deaths, g_falls, g.wipes);
      EXPECT(won && f >= 4500 && f <= 21600 && (g_falls == 0 || g.deaths == 0) && g.wipes <= 1, buf);
    }
  game_set_cards_enabled(g, false);
  open_game(save_dir("prove"));
}

TEST_CASE("12) la stessa lotta due volte, fotogramma per fotogramma: tutti i mostri di Urano insieme") {
  uint64_t h[2] = { 0, 0 };
  for (int run = 0; run < 2; ++run) {
    open_game(save_dir(run ? "det2" : "det1"));
    field(1, 3, "027", 1);
    g.rng = 0x12345678u;
    for (int t = 0; t < 4; ++t)
      for (int k = 0; k < 3; ++k) monster_spawn(g, TYPES[t], false, 0);
    miniboss_spawn(g, MO_LUPO);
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

// --- closed in the ice, Rotolo -----------------------------------------------------------------------------------------------------

TEST_CASE("13) chi e' chiuso nel ghiaccio: fermo 3 secondi e niente lo ferisce; esce prima premendo il salto, o subito se un compagno colpisce il ghiaccio; poi per un secondo e "
          "mezzo nessuno lo richiude; mai chi e' in aria, chi rotola, chi ha lo scudo") {
  plain(true);
  int frames[4] = { 0, 0, 0, 0 };
  float moved = 0.0f, hurt = 0.0f;
  for (int how = 0; how < 4; ++how) {
    const Vec3 c = on_plain(2, how == 3 ? "05" : "00");
    put(0, c);
    put(1, how >= 2 ? c + v3(how == 3 ? 1.8f : 5.0f, 0, 0) : c + v3(0, 0, 8.0f));
    CHECK(freeze_player(g, 0));
    for (int f = 0; f < 260; ++f) {
      memset(g_pads, 0, sizeof(g_pads));
      g_pads[0].lx = how == 0 ? 1.0f : 0.0f;
      if (how == 1) g_pads[0].btn = (f / 5) & 1 ? (uint16_t)(1u << PAD_R2) : (uint16_t)0;
      if (how >= 2 && f >= 20) {
        g_pads[1].rx = -1.0f;
        g_pads[1].btn = 1u << PAD_R;
      }
      if (how == 0 && f == 60) hurt = hurt_player(g, 0, 10.0f, c, 5.0f) ? 10.0f : 0.0f;
      const Vec3 p = g.pl[0].pos;
      step();
      if (g.pl[0].iced <= 0) break;
      frames[how]++;
      moved = fmaxf(moved, dist2d(p, g.pl[0].pos));
    }
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "fermo per %d fotogrammi (si sposta di %.2f, danno %.0f); premendo il salto sei volte al secondo %d; con un compagno che spara da 5 m dal fotogramma 20 %d, con il "
           "fulmine di Nembo da vicino %d", frames[0], (double)moved, (double)hurt, frames[1], frames[2], frames[3]);
  EXPECT(frames[0] >= ICED_T - 3 && frames[0] <= ICED_T + 1 && moved < 0.01f && hurt == 0.0f && frames[1] < 90 && frames[1] > 40 && frames[2] < 70 && frames[3] < 45, buf);
  // Not again at once; not who is in the air, rolls or is untouchable.
  const bool again = freeze_player(g, 0);
  int rest = 0;
  for (; g.pl[0].iced < 0 && rest < 300; ++rest) step();
  const bool later = freeze_player(g, 0);
  field(0, 1, "7");
  put(0, cell_center(&g.L, 12, 10));
  Player& p = g.pl[0];
  p.grounded = false;
  const bool air = freeze_player(g, 0);
  p.grounded = true;
  p.roll_t = 30;
  const bool roll = freeze_player(g, 0);
  p.roll_t = 0;
  p.invuln = 30;
  const bool safe = freeze_player(g, 0);
  snprintf(buf, sizeof(buf), "appena uscito no (%d), dopo %d fotogrammi si' (%d); in aria no (%d), mentre rotola no (%d), intoccabile no (%d)", (int)again, rest, (int)later, (int)air, (int)roll,
           (int)safe);
  EXPECT(!again && rest >= ICED_REST - 2 && rest <= ICED_REST && later && !air && !roll && !safe, buf);
  plain(false);
}

TEST_CASE("14) Rotolo: il pezzo di ghiaccio si frantuma addosso a chi sta dietro; la valanga travolge, rimbalza sui muri, si ferma davanti ai buchi, dimezza il danno; le sue carte") {
  plain(true);
  open_game(save_dir("rotolo"));
  Vec3 c = on_plain(1, "7");
  put(0, c);
  g.pl[0].ammo = pl_ammo_max(g.pl[0]);
  int k[3];
  float hp[3];
  const Vec3 at[3] = { c + v3(0, 0, 3.0f), c + v3(0, 0, 4.9f), c + v3(-1.1f, 0, 4.4f) };
  for (int i = 0; i < 3; ++i) {
    k[i] = spawn_at(MO_TRICHECO, at[i]);
    g.mo[k[i]].cd = 100000;
    hp[i] = g.mo[k[i]].hp;
  }
  int chips = 0;
  for (int f = 0; f < 90; ++f) {
    put(0, c);
    for (int i = 0; i < 3; ++i) g.mo[k[i]].pos = at[i], g.mo[k[i]].cd = 100000, g.mo[k[i]].state = 0;
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
    keep_alive();
    int n = 0;
    for (int i = 0; i < MAX_SHOTS; ++i) n += g.sh[i].alive && g.sh[i].kind == SK_CHIP;
    chips = n > chips ? n : chips;
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float first = hp[0] - g.mo[k[0]].hp, behind = hp[1] - g.mo[k[1]].hp, side = hp[2] - g.mo[k[2]].hp;
  snprintf(buf, sizeof(buf), "un colpo: %.0f a chi e' davanti, %d schegge, %.0f a chi sta dietro e %.0f a chi sta di lato", (double)first, chips, (double)behind, (double)side);
  EXPECT(first == LUMP_DMG && chips == LUMP_CHIPS && behind == CHIP_DMG && side == CHIP_DMG, buf);
  // (1.0) A mini-boss is too big for the chips to fly over it: they hit it too.
  c = on_plain(1, "7");
  put(0, c);
  g.pl[0].ammo = pl_ammo_max(g.pl[0]);
  const Vec3 big = c + v3(0, 0, 3.4f);
  const int e = spawn_at(MO_TRICHECO, big, true);
  const float eh = g.mo[e].hp;
  for (int f = 0; f < 90; ++f) {
    put(0, c);
    g.mo[e].pos = big;
    g.mo[e].el_cd = 100000;
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
    keep_alive();
  }
  memset(g_pads, 0, sizeof(g_pads));
  const float took = eh - g.mo[e].hp;
  snprintf(buf, sizeof(buf), "un colpo a un mini-boss: %.0f (il pezzo %.0f, le schegge %.0f l'una)", (double)took, (double)LUMP_DMG, (double)CHIP_DMG);
  EXPECT(took >= LUMP_DMG + 2.0f * CHIP_DMG && took <= LUMP_DMG + (float)LUMP_CHIPS * CHIP_DMG, buf);
  // The avalanche towards the wall in the west, over a walrus.
  c = cell_center(&g.L, 12, 8);
  field(0, 1, "7");
  put(0, c);
  Player& p = g.pl[0];
  p.charge = pl_special_cost(p);
  const int w = spawn_at(MO_TRICHECO, c + v3(-2.5f, 0, 0));
  g.mo[w].cd = 100000;
  const float h0 = g.mo[w].hp;
  int frames = 0, turns = 0;
  float yaw = 0.0f, top = 0.0f, half = 0.0f;
  bool in = true;
  for (int f = 0; f < 300; ++f) {
    g_pads[0].rx = f < 4 ? -1.0f : 0.0f;
    g_pads[0].btn = f == 2 || f == 3 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    const Vec3 q = p.pos;
    if (p.roll_t == 100) {
      const float a = p.hp;
      hurt_player(g, 0, 20.0f, p.pos + v3(1, 0, 0), 9.0f);
      half = a - p.hp;
      p.hp = p.hp_max;
    }
    step();
    if (p.roll_t <= 0) {
      if (frames) break;
      continue;
    }
    if (frames && fabsf(d_wrap_pi(p.roll_yaw - yaw)) > 1.0f) turns++;
    yaw = p.roll_yaw;
    frames++;
    top = fmaxf(top, dist2d(q, p.pos) / DT);
    in &= !level_hole_at(&g.L, p.pos.x, p.pos.z);
  }
  memset(g_pads, 0, sizeof(g_pads));
  snprintf(buf, sizeof(buf), "la valanga: %d fotogrammi a %.1f m/s, %.0f a chi travolge, %d rimbalzo; un colpo da 20 gliene fa %.0f", frames, (double)top, (double)(h0 - g.mo[w].hp), turns, (double)half);
  EXPECT(frames >= ROLL_FRAMES - 3 && frames <= ROLL_FRAMES + 1 && top > ROLL_V - 0.2f && top < ROLL_V * ROLL_ICE_K + 0.2f && h0 - g.mo[w].hp >= ROLL_DMG && turns >= 1 && fabsf(half - 10.0f) < 0.01f, buf);
  // Towards the gorge: it stops him, he does not fall in.
  field(0, 1, "7");
  put(0, cell_center(&g.L, 11, 16));
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  bool fell = false;
  for (int f = 0; f < 260; ++f) {
    g_pads[0].lx = -1.0f;
    g_pads[0].rx = f < 4 ? -1.0f : 0.0f;
    g_pads[0].btn = f == 2 || f == 3 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    step();
    fell |= !g.pl[0].alive || level_hole_at(&g.L, g.pl[0].pos.x, g.pl[0].pos.z);
    if (f > 10 && g.pl[0].roll_t == 0) break;
  }
  memset(g_pads, 0, sizeof(g_pads));
  EXPECT(in && !fell, "rotolando non cade mai in una gola");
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

TEST_CASE("15) (1.0) nessuno resta fermo per strada: da ogni punto della zona arriva a colpire un eroe che non si muove") {
  static const int TY[] = { MO_TRICHECO, MO_LUPO };
  int map = -1;
  for (int i = 0, k = 2; i < maps_count(); ++i)              // the third map of the planet: every kind is there
    if (maps_world(i) == WORLD_URANO && k-- == 0) map = i;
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
    for (int t = 0; t < 4; ++t) {
      if (e && !monster_elite_ok(TYPES[t])) continue;
      const Vec3 c = on_plain(1, "0");
      const Vec3 at = c + v3(0, 0, TYPES[t] == MO_PIPISTRELLO ? 3.1f : (TYPES[t] == MO_TRICHECO ? 5.0f : 6.0f));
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
  // Rotolo, standing, throwing and rolling; Astro closed in the ice.
  Vec3 c = on_plain(2, "70");
  put(0, c);
  put(1, c + v3(1.6f, 0, 0));
  freeze_player(g, 1);
  g.pl[0].yaw = 0.4f;
  step(6);
  close_up("c_rotolo_0", c + v3(0.8f, 0, 0), 0.3f, 2.2f, 4.2f);
  g.pl[0].charge = pl_special_cost(g.pl[0]);
  for (int f = 0; f < 14; ++f) {
    g_pads[0].ry = 1.0f;
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_R) : (uint16_t)0;
    step();
  }
  close_up("c_rotolo_1", c + v3(0.8f, 0, 1.0f), 0.9f, 2.2f, 4.2f);
  for (int f = 0; f < 14; ++f) {
    g_pads[0].btn = f == 4 || f == 5 ? (uint16_t)(1u << PAD_L) : (uint16_t)0;
    step();
  }
  close_up("c_rotolo_2", g.pl[0].pos, 0.9f, 2.2f, 4.2f);
  memset(g_pads, 0, sizeof(g_pads));
  plain(false);
}

int main(int argc, char** argv) { return boss_main(argc, argv, pictures); }

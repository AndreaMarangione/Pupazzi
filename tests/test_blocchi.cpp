// The blocks of the rings of Saturn that slide (0.12: game/sim/slide.cpp, Level::slide, the "blocco:" lines of a map), on small
// maps written here: their times, how they push whoever is in front of them (never into a wall, never hurting a hero), who
// travels on top of them, the shots that stop on them, the monsters they strike, the paths round them, the checks of the
// map loader.
//   make build/native/test_blocchi && ./build/native/test_blocchi
#include "game/sim/game_int.h"
#include "game/sim/monsters_int.h"
#include "game/sim/maps.h"
#include "game/sim/worlds/giove.h"
#include "platform/plat.h"
#include "game/save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "test.h"

static Game& g = *game_create();
static Pad g_pads[MAX_PLAYERS];
static char g_base[64] = "/tmp/pupazzi_test_blocchi_XXXXXX";
static char buf[400];

static void step(int n = 1) {
  for (int k = 0; k < n; ++k) game_update(g, g_pads);
}

static void quiet(void) {
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  g.spawn_wait = 1000000;
  monsters_clear(g);
  memset(g.sh, 0, sizeof(g.sh));
  memset(g.mk, 0, sizeof(g.mk));
}

// A field of 24 x 14 cells with one block that goes from west to east in its middle (cells 6..7 to 15..16, rows 6 and 7), and
// what each test adds: `row` a row of the grid (from 1) replaced by `cells`.
static const char* const FIELD[14] = {
  "########################", "#......................#", "#......................#", "#......................#", "#......................#",
  "#......................#", "#......................#", "#......................#", "#......................#", "#......................#",
  "#..,,..................#", "#..12.................m#", "#......................#", "########################",
};
static bool field(const char* lines, int nheroes = 1, const char* chars = "0", int row = 0, const char* cells = 0, int row2 = 0, const char* cells2 = 0,
                  int row3 = 0, const char* cells3 = 0, int row4 = 0, const char* cells4 = 0) {
  static char text[2400], err[300];
  int n = snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\n%s---\n", lines);
  for (int r = 0; r < 14; ++r)
    n += snprintf(text + n, sizeof(text) - (size_t)n, "%s\n", r + 1 == row ? cells : (r + 1 == row2 ? cells2 : (r + 1 == row3 ? cells3 : (r + 1 == row4 ? cells4 : FIELD[r]))));
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  game_quick_start(g, 0, nheroes, chars);
  step(3);
  for (int k = 0; k < 400 && g.phase != PH_FIGHT; ++k) step();
  quiet();
  if (!level_parse(&g.L, text, err, sizeof(err))) {
    printf("  mappa: %s\n", err);
    return false;
  }
  level_reset_dynamic(&g.L, -1);
  g.zone = 0;
  g.phase = PH_FIGHT;
  for (int i = 0; i < nheroes; ++i) {
    g.pl[i].pos = g.L.zones[0].start[i];
    g.pl[i].vx = g.pl[i].vz = g.pl[i].vy = 0.0f;
    g.pl[i].grounded = true;
  }
  return true;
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
// (doctest's REQUIRE needs the exceptions: here a case that cannot start says so and ends)
#define NEED(ok) do { if (!(ok)) { EXPECT(false, "la prova non parte: " #ok); return; } } while (0)
static const char* const ONE = "blocco: 7 6 16 6\n";
static bool touches(const Slide& s, Vec3 p, float r) {
  const float dx = fmaxf(fabsf(p.x - s.x) - SLIDE_HALF, 0.0f), dz = fmaxf(fabsf(p.z - s.z) - SLIDE_HALF, 0.0f);
  return dx * dx + dz * dz < (r - 0.01f) * (r - 0.01f);
}
// To the frame when the block sets off.
static void to_go(void) {
  for (int k = 0; k < 600 && g.L.slide[0].state != SLIDE_GO; ++k) step();
}

TEST_CASE("1) il blocco: fermo ai capi, trema un secondo prima, corre a 3 m/s da un capo all'altro e torna, sempre con gli stessi tempi") {
  NEED(field(ONE));
  const Slide& s = g.L.slide[0];
  EXPECT(g.L.nslides == 1 && s.x == s.a.x && s.z == s.a.z && s.b.x - s.a.x == 9.0f && s.b.z == s.a.z, "un blocco, al primo capo, l'altro 9 m a est");
  int warn = 0, go = 0, rest = 0, runs = 0;
  float top = 0.0f, was = s.x, jump = 0.0f;
  g.pl[0].pos = cell_center(&g.L, 3, 11);
  for (int f = 0; f < 3000; ++f) {
    const int st = s.state;
    step();
    warn += s.state == SLIDE_WARN;
    go += s.state == SLIDE_GO;
    rest += s.state == SLIDE_REST;
    runs += st == SLIDE_GO && s.state == SLIDE_REST;
    top = fmaxf(top, fabsf(s.v));
    jump = fmaxf(jump, fabsf(s.x - was));
    was = s.x;
    if (st == SLIDE_GO && s.state == SLIDE_REST && s.x != s.a.x && s.x != s.b.x) runs = -1000;
  }
  snprintf(buf, sizeof(buf), "in 50 secondi %d corse intere, fermo %d, trema %d, in corsa %d fotogrammi; al piu' %.2f m/s e %.3f m a fotogramma", runs, rest, warn, go,
           (double)top, (double)jump);
  EXPECT(runs >= 6 && top > 2.9f && top <= 3.001f && jump <= 0.0501f && warn >= 60 * runs && rest >= 120 * (runs - 1), buf);
  NEED(field(ONE));
  g.pl[0].pos = cell_center(&g.L, 3, 11);
  step(777);
  const uint64_t h = game_state_hash(g);
  const float x = s.x;
  NEED(field(ONE));
  g.pl[0].pos = cell_center(&g.L, 3, 11);
  step(777);
  EXPECT(s.x == x && h != 0, "la stessa corsa da capo: il blocco nello stesso punto");
}

TEST_CASE("2) chi gli sta davanti e' spinto via, senza danno e senza mai finirci dentro; chi e' di lato no") {
  NEED(field(ONE, 2, "00"));
  Player &p = g.pl[0], &q = g.pl[1];
  const Slide& s = g.L.slide[0];
  p.pos = v3(s.a.x + 4.0f, 0.0f, s.a.z + 0.3f);
  q.pos = v3(s.a.x + 5.0f, 0.0f, s.a.z + SLIDE_HALF + PL_R + 0.1f);
  const Vec3 q0 = q.pos;
  const float hp = p.hp;
  bool in = false;
  to_go();
  for (int k = 0; k < 260 && s.state == SLIDE_GO; ++k) {
    step();
    in |= touches(s, p.pos, PL_R) || touches(s, q.pos, PL_R);
  }
  snprintf(buf, sizeof(buf), "spinto per %.1f m fino in fondo (%.2f m davanti al blocco), vita %.0f di %.0f; quello di lato fermo", (double)(p.pos.x - s.a.x - 4.0f),
           (double)(p.pos.x - s.x), (double)p.hp, (double)hp);
  EXPECT(!in && p.hp == hp && p.pos.x > s.b.x + SLIDE_HALF && p.grounded && q.pos.x == q0.x && q.pos.z == q0.z, buf);
}

TEST_CASE("3) contro un muro il blocco fa scivolare l'eroe di lato; in una nicchia senza uscita si ferma, poi torna indietro: mai schiacciati") {
  const Slide& s = g.L.slide[0];
  Player& p = g.pl[0];
  for (int nook = 0; nook < 2; ++nook) {
    // A wall right at the end of its way (columns 16 and 17); the second time closed on the sides too.
    NEED(nook ? field(ONE, 1, "0", 5, "#..............####....#", 8, "#..............####....#", 6, "#................###...#", 7, "#................###...#")
              : field(ONE, 1, "0", 6, "#................#.....#", 7, "#................#.....#"));
    p.pos = v3(s.b.x + SLIDE_HALF - PL_R - 0.02f, 0.0f, s.b.z - 0.2f);
    const float hp = p.hp;
    to_go();
    bool in = false, back = false;
    float near = 1e9f;
    for (int k = 0; k < 420; ++k) {
      step();
      in |= touches(s, p.pos, PL_R) || !level_body_ok(&g.L, p.pos.x, p.pos.z, 0.0f, PL_R - 0.01f, PL_STEP, BODY_WALK);
      near = fminf(near, s.b.x - s.x);
      back |= s.state == SLIDE_GO && s.at == 1 && s.v < -1.0f && near > 0.1f;
    }
    snprintf(buf, sizeof(buf), "%s: il blocco arriva a %.2f m dal capo%s; l'eroe intero, mai dentro (%s), a %.2f m di lato", nook ? "nella nicchia" : "contro il muro",
             (double)near, back ? " e torna indietro" : "", in ? "DENTRO" : "mai", (double)fabsf(p.pos.z - s.b.z));
    EXPECT(!in && p.hp == hp && (nook ? near > 0.3f && back : near == 0.0f && fabsf(p.pos.z - s.b.z) > SLIDE_HALF), buf);
  }
}

TEST_CASE("4) ci si sale saltando, come su una cassa; chi e' sopra viaggia con il blocco da un capo all'altro") {
  NEED(field(ONE));
  Player& p = g.pl[0];
  const Slide& s = g.L.slide[0];
  p.pos = v3(s.a.x, 0.0f, s.a.z + SLIDE_HALF + 0.9f);
  // Towards it holding the jump down.
  g_pads[0].ly = -32767;
  step(3);
  g_pads[0].btn = (uint16_t)(1u << PAD_R2);
  for (int k = 0; k < 60 && !(p.grounded && p.pos.y > 0.9f); ++k) step();
  memset(g_pads, 0, sizeof(g_pads));
  step(10);
  const bool up = p.grounded && fabsf(p.pos.y - SLIDE_H) < 0.01f;
  const float off = p.pos.x - s.x;
  to_go();
  bool held = true;
  for (int k = 0; k < 400 && s.state == SLIDE_GO; ++k) {
    step();
    held &= p.grounded && fabsf(p.pos.y - SLIDE_H) < 0.01f;
  }
  snprintf(buf, sizeof(buf), "salito a %.2f m (%s); in fondo dopo la corsa e' ancora sopra, spostato di %.3f m rispetto al blocco", (double)p.pos.y, up ? "sopra" : "NON SOPRA",
           (double)(p.pos.x - s.x - off));
  EXPECT(up && held && s.x == s.b.x && fabsf(p.pos.x - s.x - off) < 0.02f, buf);
}

TEST_CASE("5) i colpi dritti si fermano sul blocco dove e' adesso, quelli ad arco ci scoppiano sopra; chi vola ci passa sopra") {
  NEED(field(ONE));
  const Slide& s = g.L.slide[0];
  const Vec3 a = v3(s.a.x, 0.6f, s.a.z - 3.0f), b = v3(s.a.x, 0.6f, s.a.z + 3.0f), high = v3(0.0f, 0.7f, 0.0f);
  float t = 0.0f;
  int cx = 0, cz = 0;
  const bool hit = level_trace(&g.L, a, b, &t, &cx, &cz);
  EXPECT(hit && fabsf(t * 6.0f - 2.0f) < 1e-3f && !level_trace(&g.L, a + high, b + high, &t, &cx, &cz), "un colpo a 0,6 m si ferma sul suo lato (a 2 m), uno a 1,3 m passa");
  EXPECT(level_top_at(&g.L, s.x, s.z) == SLIDE_H && level_top_at(&g.L, s.x, s.z + 1.2f) == 0.0f, "un sasso ad arco trova la sua cima, alta 1 m");
  EXPECT(level_walk_blocked(&g.L, a, b, false) && !level_walk_blocked(&g.L, a, b, true), "chi cammina non passa, chi vola si'");
  EXPECT(!level_body_ok(&g.L, s.x + 1.2f, s.z, 0.0f, PL_R, PL_STEP, BODY_WALK) && level_body_ok(&g.L, s.x + 1.2f, s.z, 0.0f, PL_R, PL_STEP, BODY_FLY) &&
             level_body_ok(&g.L, s.x, s.z, SLIDE_H, PL_R, PL_STEP, BODY_WALK) && level_ground(&g.L, s.x, s.z, SLIDE_H, 0.0f) == SLIDE_H,
         "un corpo a terra non ci sta dentro, uno in volo o sopra si'");
  // Once it has gone, nothing is left where it was.
  g.pl[0].pos = cell_center(&g.L, 3, 11);
  to_go();
  for (int k = 0; k < 400 && s.state == SLIDE_GO; ++k) step();
  EXPECT(!level_trace(&g.L, a, b, &t, &cx, &cz) && level_body_ok(&g.L, s.a.x, s.a.z, 0.0f, PL_R, PL_STEP, BODY_WALK), "partito, dove stava si passa e si spara");
}

TEST_CASE("6) i mostri che camminano sono spinti e prendono 20 danni, una volta per corsa; contro uno che prepara un colpo il blocco si ferma") {
  NEED(field(ONE));
  const Slide& s = g.L.slide[0];
  g.pl[0].pos = cell_center(&g.L, 20, 12);
  g.pl[0].invuln = 100000;
  const Vec3 at = v3(s.a.x + 4.0f, 0.0f, s.a.z);
  int k = spawn_at(MO_GUERRIERO, at);
  NEED(k >= 0);
  Monster& m = g.mo[k];
  to_go();
  m.pos = at;                                        // (it had walked away)
  const float hp0 = m.hp;
  float least = m.hp;
  bool in = false;
  for (int f = 0; f < 300 && s.state == SLIDE_GO; ++f) {
    if (fabsf(m.pos.z - s.z) < 1.0f && m.pos.x > s.x) m.pos.z = s.z;   // (it keeps standing in front of it)
    step();
    least = fminf(least, m.hp);
    in |= m.alive && touches(s, m.pos, monster_r(m));
  }
  snprintf(buf, sizeof(buf), "spinto in avanti, mai dentro (%s), %.0f danni in tutta la corsa", in ? "DENTRO" : "mai", (double)(hp0 - least));
  EXPECT(!in && fabsf(hp0 - least - 20.0f) < 0.01f, buf);
  // Winding up a blow (Monster::braced, said again by its step at every frame): the warrior before its swing.
  NEED(field(ONE));
  g.pl[0].invuln = 100000;
  k = spawn_at(MO_ARIETE, at);
  NEED(k >= 0);
  Monster& r = g.mo[k];
  to_go();
  r.pos = at;
  r.cd = r.state = r.state_t = 0;
  g.pl[0].pos = at + v3(6.5f, 0.0f, 0.0f);
  for (int f = 0; f < 60 && r.state != giove::RAM_PAW; ++f) step();
  const Vec3 from = r.pos;
  bool still = r.state == giove::RAM_PAW, stops = false;
  for (int f = 0; f < 200 && r.state == giove::RAM_PAW; ++f) {
    if (s.x < r.pos.x - SLIDE_HALF - monster_r(r) - 0.3f) g.L.slide[0].x = r.pos.x - SLIDE_HALF - monster_r(r) - 0.2f;   // (it gets there at once)
    step();
    still &= r.state != giove::RAM_PAW || dist2d(r.pos, from) < 0.01f;
    stops |= s.stuck > 0;
  }
  EXPECT(still && stops, "un ariete che segna la carica non si sposta: il blocco si ferma contro di lui, il segno a terra resta vero");
}

TEST_CASE("7) i percorsi dei mostri e dei giocatori automatici passano attorno al blocco; un mostro arriva dall'eroe con un blocco in mezzo") {
  NEED(field("blocco: 5 6 18 6\n"));
  const Slide& s = g.L.slide[0];
  Player& p = g.pl[0];
  p.invuln = 100000;
  int hits = 0;
  for (int turn = 0; turn < 6; ++turn) {
    quiet();
    p.pos = v3(s.a.x + 2.0f * (float)turn, 0.0f, s.a.z - 3.5f);
    int k = spawn_at(MO_SCORPIONE, v3(s.a.x + 2.0f * (float)turn, 0.0f, s.a.z + 3.5f));
    NEED(k >= 0);
    g.mo[k].rise = 0;
    for (int f = 0; f < 600; ++f) {
      p.vx = p.vz = 0.0f;
      step();
      if (dist2d(g.mo[k].pos, p.pos) < 1.6f) {
        hits++;
        break;
      }
    }
  }
  snprintf(buf, sizeof(buf), "%d mostri su 6 arrivano dall'eroe entro 10 secondi", hits);
  EXPECT(hits == 6, buf);
}

TEST_CASE("8) le righe \"blocco:\" delle mappe, giuste e sbagliate") {
  static Level lv;
  char err[300], text[2400];
  struct Case { const char* line; int row; const char* cells; bool ok; const char* why; };
  static const Case CASES[] = {
    { "blocco: 7 6 16 6\n", 0, "", true, "" },
    { "blocco: 16 6 7 6\n", 0, "", true, "" },
    { "blocco: 12 3 12 9\n", 0, "", true, "" },
    { "blocco: 7 6\n", 0, "", false, "colonna e riga" },
    { "blocco: 7 6 16 7\n", 0, "", false, "stessa riga" },
    { "blocco: 7 6 9 6\n", 0, "", false, "da 4 a 14" },
    { "blocco: 7 6 23 6\n", 0, "", false, "da 4 a 14" },
    { "blocco: 12 6 23 6\n", 0, "", false, "terreno libero" },
    { "blocco: 7 6 16 6\n", 7, "#.........o............#", false, "terreno libero" },
    { "blocco: 7 6 16 6\n", 6, "#.........+............#", false, "un oggetto" },
    { "blocco: 7 6 16 6\n", 9, "#.........O............#", false, "da un buco" },
    { "blocco: 4 9 12 9\n", 0, "", true, "" },
    { "blocco: 4 10 12 10\n", 0, "", false, "partenza" },
    { "blocco: 10 11 21 11\n", 0, "", false, "uscita dei mostri" },
    { "blocco: 7 6 16 6\nblocco: 12 2 12 9\n", 0, "", false, "un altro blocco" },
    { "blocco: 7 6 16 6\nblocco: 7 8 16 8\n", 0, "", false, "un altro blocco" },
  };
  char bad[400] = "";
  for (const Case& cs : CASES) {
    int n = snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\n%s---\n", cs.line);
    for (int r = 0; r < 14; ++r) n += snprintf(text + n, sizeof(text) - (size_t)n, "%s\n", r + 1 == cs.row ? cs.cells : FIELD[r]);
    const bool ok = level_parse(&lv, text, err, sizeof(err));
    const bool right = cs.ok ? ok : !ok && strstr(err, cs.why);
    if (!right && !bad[0]) snprintf(bad, sizeof(bad), " (sbagliata: \"%.40s\" -> %.200s)", cs.line, ok ? "accettata" : err);
  }
  // The only way between two halves is the way of the block: refused.
  int n = snprintf(text, sizeof(text), "nome: prova\nmondo: terra\nzona 1: scorpioni 1\n%s---\n", ONE);
  for (int r = 0; r < 14; ++r)
    n += snprintf(text + n, sizeof(text) - (size_t)n, "%s\n", r == 0 || r == 13 || r == 5 || r == 6 ? FIELD[r] : (r == 11 ? "#..12......#.........m.#" : "#..........#...........#"));
  const bool open_ = level_parse(&lv, text, err, sizeof(err));
  snprintf(buf, sizeof(buf), "%d righe provate%s; una strada chiusa: %s", (int)(sizeof(CASES) / sizeof(CASES[0])), bad, open_ ? "ACCETTATA" : err);
  EXPECT(!bad[0] && !open_ && strstr(err, "strada di un blocco"), buf);
}

int main(int argc, char** argv) {
  plat_log_open("/dev/null");
  if (!mkdtemp(g_base)) return 1;
  save_open(g_base);
  if (!save_slot_load(0)) save_slot_new(0);
  game_set_cards_enabled(g, false);
  game_init(g);
  return run_tests(argc, argv);
}

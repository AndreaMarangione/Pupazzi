// Map: reading of the text file, zones and gates, collisions, line of sight.
// The geometry to draw is built by the view (game/view/level_mesh.cpp). The words of the planets,
// of the styles, of the monsters and of the bosses come from the registry (game/sim/registry.h).
#include "game/sim/level.h"
#include "game/sim/registry.h"
#include "game/sim/shapes.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {

void fail(char* err, int errlen, const char* fmt, ...) __attribute__((format(printf, 3, 4)));
void fail(char* err, int errlen, const char* fmt, ...) {
  if (!err || errlen <= 0) return;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(err, (size_t)errlen, fmt, ap);
  va_end(ap);
}

void trim(char* s) {
  int n = (int)strlen(s);
  while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = 0;
  int k = 0;
  while (s[k] && isspace((unsigned char)s[k])) k++;
  if (k) memmove(s, s + k, (size_t)(n - k + 1));
}

void lower(char* s) {
  for (; *s; ++s) *s = (char)tolower((unsigned char)*s);
}

// The planet of the whole header (its "mondo:" line, wherever it is, the last one if more; the Earth
// without one; -1 for a word that is no planet): the words listed when a style, a monster or a boss is
// not known are those of this planet even when its line comes after (0.7 review: "stile:" before
// "mondo:" listed the Earth's).
int header_world(const char* text) {
  int world = WORLD_TERRA;
  for (const char* p = text; *p;) {
    const char* e = p;
    while (*e && *e != '\n') e++;
    char t[256];
    const int n = (int)(e - p) < (int)sizeof(t) - 1 ? (int)(e - p) : (int)sizeof(t) - 1;
    memcpy(t, p, (size_t)n);
    t[n] = 0;
    p = *e ? e + 1 : e;
    trim(t);
    if (!strcmp(t, "---")) break;
    char* colon = strchr(t, ':');
    if (!t[0] || t[0] == '#' || !colon) continue;
    *colon = 0;
    char* val = colon + 1;
    trim(t);
    trim(val);
    lower(t);
    lower(val);
    if (!strcmp(t, "mondo")) world = world_by_word(val);
  }
  return world;
}

// "scorpione 3, scarabei 4 | guerriero 1": waves separated by |, groups separated by commas. The
// words of the monsters are those of MONS (singular, plural, and the old ones of hand-made maps:
// monster_by_word); world: the planet of the map, for the words listed when one is not known.
bool parse_waves(ZoneDef* z, char* s, int world, int line, char* err, int errlen) {
  z->nwaves = 0;
  for (char* w = s; w;) {
    char* bar = strchr(w, '|');
    if (bar) *bar = 0;
    if (z->nwaves >= LV_MAX_WAVES) {
      fail(err, errlen, "riga %d: al massimo %d ondate per zona", line, LV_MAX_WAVES);
      return false;
    }
    WaveDef& wd = z->wave[z->nwaves];
    memset(&wd, 0, sizeof(wd));
    for (char* g = w; g;) {
      char* comma = strchr(g, ',');
      if (comma) *comma = 0;
      char name[32];
      int count = 0;
      char tmp[64];
      snprintf(tmp, sizeof(tmp), "%.63s", g);
      trim(tmp);
      if (tmp[0]) {
        if (sscanf(tmp, "%31s %d", name, &count) != 2 || count < 1 || count > 30) {
          fail(err, errlen, "riga %d: gruppo non valido \"%s\" (scrivere per esempio: scorpioni 3)", line, tmp);
          return false;
        }
        lower(name);
        const int type = monster_by_word(name);
        if (type < 0) {
          char known[128];
          fail(err, errlen, "riga %d: mostro sconosciuto \"%s\" (%s)", line, name,
               registry_words(known, sizeof(known), REG_MONSTERS, world));
          return false;
        }
        if (wd.nkinds >= LV_MAX_WAVE_KINDS) {
          fail(err, errlen, "riga %d: al massimo %d gruppi per ondata", line, LV_MAX_WAVE_KINDS);
          return false;
        }
        wd.kind[wd.nkinds] = (uint8_t)type;
        wd.count[wd.nkinds] = (uint8_t)count;
        wd.nkinds++;
      }
      g = comma ? comma + 1 : 0;
    }
    if (wd.nkinds > 0) z->nwaves++;
    w = bar ? bar + 1 : 0;
  }
  return true;
}

bool passable_for_zones(uint8_t c) { return c != C_VOID && c != C_WALL && c != C_TREE && c != C_ROCK && c != C_GATE; }
bool walkable_floor(uint8_t c) { return c == C_FLOOR || c == C_PATH; }
// Cells one can stand on and move on from on foot (jumping onto blocks, platforms and low walls):
// all those of the zones except the water, the cenote and (0.7) the dens.
bool standable(uint8_t c) { return passable_for_zones(c) && c != C_WATER && c != C_PIT && c != C_TARGET && c != C_DEN; }
// Always free on the ground (nothing to climb over, nothing to break).
bool free_ground(uint8_t c) { return c == C_FLOOR || c == C_PATH || c == C_BUSH || c == C_GRASS || c == C_TRAMP; }

const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
const int D8[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };

inline int cell_at(const Level* L, int cx, int cz) {
  return cx < 0 || cz < 0 || cx >= L->W || cz >= L->H ? (int)C_VOID : (int)L->cell[cz][cx];
}
inline int zone_of(const Level* L, int cx, int cz) { return cx < 0 || cz < 0 || cx >= L->W || cz >= L->H ? -1 : L->zone[cz][cx]; }

// Does the cenote (or, 0.7, a den) come within d cells (in all directions, diagonals included)?
bool pit_within(const Level* L, int cx, int cz, int d) {
  for (int z = cz - d; z <= cz + d; ++z)
    for (int x = cx - d; x <= cx + d; ++x)
      if (cell_at(L, x, z) == C_PIT || cell_at(L, x, z) == C_DEN) return true;
  return false;
}

// Leak checks (0.5.1), after zones and gates: everything drawn inside the grid is in the zones;
// the border and the outside (spaces) are closed off by walls; two zones touch only through a
// gate, diagonally too; in every zone every place can be reached on foot (water and the cenote
// cannot be crossed) and so can the exit gate; the low walls have a free side (whoever lands on
// them gets off); the cenote (and, 0.7, the dens 'V') stays away from gates and starts and does
// not touch the capsule; the capsule can be approached on the ground.
bool check_leaks(const Level* L, const char (*grid)[LV_MAX_W + 1], const int* grid_line, const int* start1, char* err, int errlen) {
  const int W = L->W, H = L->H;
  // Trees and boulders are fine in groves too (3x3 and more): the grove just has to touch a
  // zone. It spreads from the cells next to a zone through nearby trees and boulders.
  static uint8_t grove[LV_MAX_H][LV_MAX_W];
  static int16_t qx[LV_MAX_W * LV_MAX_H], qz[LV_MAX_W * LV_MAX_H];
  memset(grove, 0, sizeof(grove));
  int qn = 0;
  for (int cz = 0; cz < H; ++cz)
    for (int cx = 0; cx < W; ++cx) {
      if (L->cell[cz][cx] != C_TREE && L->cell[cz][cx] != C_ROCK) continue;
      bool near = false;
      for (int k = 0; k < 8 && !near; ++k) near = zone_of(L, cx + D8[k][0], cz + D8[k][1]) >= 0;
      if (!near) continue;
      grove[cz][cx] = 1;
      qx[qn] = (int16_t)cx;
      qz[qn] = (int16_t)cz;
      qn++;
    }
  for (int q = 0; q < qn; ++q)
    for (int k = 0; k < 8; ++k) {
      const int x = qx[q] + D8[k][0], z = qz[q] + D8[k][1];
      if (x < 0 || z < 0 || x >= W || z >= H || grove[z][x]) continue;
      if (L->cell[z][x] != C_TREE && L->cell[z][x] != C_ROCK) continue;
      grove[z][x] = 1;
      qx[qn] = (int16_t)x;
      qz[qn] = (int16_t)z;
      qn++;
    }
  for (int cz = 0; cz < H; ++cz)
    for (int cx = 0; cx < W; ++cx) {
      const int c = L->cell[cz][cx];
      const char ch = cx < (int)strlen(grid[cz]) ? grid[cz][cx] : ' ';
      if ((cx == 0 || cz == 0 || cx == W - 1 || cz == H - 1) && c != C_WALL && c != C_VOID) {
        fail(err, errlen, "riga %d, colonna %d: sul bordo serve il muro #", grid_line[cz], cx + 1);
        return false;
      }
      if (c == C_WALL || c == C_VOID) continue;
      for (int k = 0; k < 8; ++k)
        if (cx + D8[k][0] >= 0 && cz + D8[k][1] >= 0 && cx + D8[k][0] < W && cz + D8[k][1] < H &&
            L->cell[cz + D8[k][1]][cx + D8[k][0]] == C_VOID) {
          fail(err, errlen, "riga %d, colonna %d: manca il muro verso il fuori", grid_line[cz], cx + 1);
          return false;
        }
      const int z = L->zone[cz][cx];
      if (c == C_TREE || c == C_ROCK) {
        if (!grove[cz][cx]) {
          fail(err, errlen, "riga %d, colonna %d: '%c' fuori dalle zone", grid_line[cz], cx + 1, ch);
          return false;
        }
        continue;
      }
      if (c == C_GATE) {
        const Gate& gt = L->gates[L->gate_at[cz][cx]];
        int to = -1;
        for (int k = 0; k < L->nzones; ++k)
          if (L->zones[k].entry_gate == L->gate_at[cz][cx]) to = k;
        for (int k = 0; k < 8; ++k) {
          const int o = zone_of(L, cx + D8[k][0], cz + D8[k][1]);
          if (o >= 0 && o != gt.from_zone && o != to) {
            fail(err, errlen, "riga %d, colonna %d: il cancello tocca la zona %d", grid_line[cz], cx + 1, o + 1);
            return false;
          }
        }
        continue;
      }
      if (z < 0) {
        fail(err, errlen, "riga %d, colonna %d: '%c' fuori dalle zone", grid_line[cz], cx + 1, ch);
        return false;
      }
      for (int k = 0; k < 8; ++k) {
        const int o = zone_of(L, cx + D8[k][0], cz + D8[k][1]);
        if (o >= 0 && o != z) {
          fail(err, errlen, "riga %d, colonna %d: la zona %d tocca la %d (serve G)", grid_line[cz], cx + 1, z + 1, o + 1);
          return false;
        }
      }
      if (c == C_LOW) {
        bool side = false;
        for (int k = 0; k < 4; ++k) side |= free_ground((uint8_t)cell_at(L, cx + D4[k][0], cz + D4[k][1]));
        if (!side) {
          fail(err, errlen, "riga %d, colonna %d: muretto = senza un lato libero", grid_line[cz], cx + 1);
          return false;
        }
      }
      if (c == C_PIT || c == C_DEN) {
        const bool den = c == C_DEN;
        bool gate = false, start = false;
        for (int y = cz - 2; y <= cz + 2; ++y)
          for (int x = cx - 2; x <= cx + 2; ++x) {
            if (cell_at(L, x, y) == C_GATE) gate = true;
            if (x >= 0 && y >= 0 && x < W && y < H && x < (int)strlen(grid[y]) && grid[y][x] >= '1' && grid[y][x] <= '4') start = true;
          }
        if (gate || start) {
          if (den) fail(err, errlen, gate ? "riga %d, colonna %d: tana V troppo vicina a un G" : "riga %d, colonna %d: tana V vicino alla partenza",
                        grid_line[cz], cx + 1);
          else fail(err, errlen, gate ? "riga %d, colonna %d: cenote O troppo vicino a un G" : "riga %d, colonna %d: cenote O vicino alla partenza",
                    grid_line[cz], cx + 1);
          return false;
        }
        for (int y = cz - 1; y <= cz + 1; ++y)
          for (int x = cx - 1; x <= cx + 1; ++x)
            if (x >= 0 && y >= 0 && x < W && y < H && L->dyn_at[y][x] >= 0 && L->dyn_at[y][x] == L->capsule_dyn) {
              fail(err, errlen, den ? "riga %d, colonna %d: tana V accanto alla capsula p" : "riga %d, colonna %d: cenote O accanto alla capsula p",
                   grid_line[cz], cx + 1);
              return false;
            }
      }
    }
  // On foot: from where one enters the zone (start 1 or entry gate) one reaches all the cells
  // one can stand on and the exit gate.
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int k = 0; k < L->nzones; ++k) {
    memset(seen, 0, sizeof(seen));
    int qn = 0, qh = 0;
    auto seed = [&](int x, int y) {
      if (zone_of(L, x, y) != k || !standable(L->cell[y][x]) || seen[y][x]) return;
      seen[y][x] = 1;
      q[qn][0] = (int16_t)x;
      q[qn][1] = (int16_t)y;
      qn++;
    };
    const ZoneDef& zd = L->zones[k];
    if (k == 0) {
      seed(start1[0], start1[1]);
    } else {
      const Gate& gt = L->gates[zd.entry_gate];
      for (int y = gt.z0; y <= gt.z1; ++y)
        for (int x = gt.x0; x <= gt.x1; ++x)
          for (int d = 0; d < 4; ++d) seed(x + D4[d][0], y + D4[d][1]);
    }
    while (qh < qn) {
      const int x = q[qh][0], y = q[qh][1];
      qh++;
      for (int d = 0; d < 4; ++d) seed(x + D4[d][0], y + D4[d][1]);
    }
    for (int cz = zd.z0; cz <= zd.z1; ++cz)
      for (int cx = zd.x0; cx <= zd.x1; ++cx)
        if (L->zone[cz][cx] == k && standable(L->cell[cz][cx]) && !seen[cz][cx]) {
          fail(err, errlen, "riga %d, colonna %d: non ci si arriva a piedi", grid_line[cz], cx + 1);
          return false;
        }
    if (zd.exit_gate >= 0) {
      const Gate& gt = L->gates[zd.exit_gate];
      bool reach = false;
      for (int y = gt.z0; y <= gt.z1; ++y)
        for (int x = gt.x0; x <= gt.x1; ++x)
          for (int d = 0; d < 4; ++d) {
            const int nx = x + D4[d][0], ny = y + D4[d][1];
            if (zone_of(L, nx, ny) == k && seen[ny][nx] && free_ground(L->cell[ny][nx])) reach = true;
          }
      if (!reach) {
        fail(err, errlen, "riga %d, colonna %d: al cancello non si arriva a piedi", grid_line[gt.z0], gt.x0 + 1);
        return false;
      }
    }
  }
  if (L->capsule_dyn >= 0) {
    const DynCell& c = L->dyn[L->capsule_dyn];
    bool ok = false;
    for (int d = 0; d < 4; ++d) {
      const int x = c.cx + D4[d][0], y = c.cz + D4[d][1];
      if (zone_of(L, x, y) == L->zone[c.cz][c.cx] && free_ground((uint8_t)cell_at(L, x, y))) ok = true;
    }
    if (!ok) {
      fail(err, errlen, "riga %d, colonna %d: capsula p senza un lato libero", grid_line[c.cz], c.cx + 1);
      return false;
    }
  }
  return true;
}

// Zone tasks (0.6), after zones, gates and the leak checks. Targets 'K' only in a zone with the
// task "abbatti" (1 to LV_MAX_TARGETS), not next to a gate, with a free cell next to them (the
// leak checks have already made sure one gets there on foot). Cart 'k' and track ':' only in a
// zone with the task "scorta": one cart, not next to a gate, and from it a single row of ':' cells
// that never forks nor touches itself, at least LV_MIN_TRACK long. Fills ZoneDef::target and
// ZoneDef::track.
bool check_tasks(Level* L, const char (*grid)[LV_MAX_W + 1], const int* grid_line, char* err, int errlen) {
  const int W = L->W, H = L->H;
  auto ch_at = [&](int x, int y) { return x < 0 || y < 0 || x >= W || y >= H || x >= (int)strlen(grid[y]) ? ' ' : grid[y][x]; };
  auto near_gate = [&](int cx, int cz) {
    for (int y = cz - 1; y <= cz + 1; ++y)
      for (int x = cx - 1; x <= cx + 1; ++x)
        if (cell_at(L, x, y) == C_GATE) return true;
    return false;
  };
  int ncart[LV_MAX_ZONES] = { 0, 0, 0, 0, 0, 0 }, cart[LV_MAX_ZONES][2];
  for (int cz = 0; cz < H; ++cz)
    for (int cx = 0; cx < W; ++cx) {
      const char ch = ch_at(cx, cz);
      if (ch != 'K' && ch != 'k' && ch != ':') continue;
      const int z = L->zone[cz][cx];
      if (z < 0) {
        fail(err, errlen, "riga %d, colonna %d: '%c' fuori dalle zone", grid_line[cz], cx + 1, ch);
        return false;
      }
      ZoneDef& zd = L->zones[z];
      if (ch == 'K') {
        if (zd.task != TASK_ABBATTI) {
          fail(err, errlen, "riga %d, colonna %d: bersaglio K in una zona senza \"compito %d: abbatti\"", grid_line[cz], cx + 1, z + 1);
          return false;
        }
        if (near_gate(cx, cz)) {
          fail(err, errlen, "riga %d, colonna %d: bersaglio K accanto a un cancello", grid_line[cz], cx + 1);
          return false;
        }
        bool side = false;
        for (int k = 0; k < 4; ++k)
          side |= zone_of(L, cx + D4[k][0], cz + D4[k][1]) == z && free_ground((uint8_t)cell_at(L, cx + D4[k][0], cz + D4[k][1]));
        if (!side) {
          fail(err, errlen, "riga %d, colonna %d: al bersaglio K non si arriva (serve una casella libera accanto)", grid_line[cz], cx + 1);
          return false;
        }
        if (zd.ntargets < LV_MAX_TARGETS) zd.target[zd.ntargets] = L->dyn_at[cz][cx];
        zd.ntargets++;
        continue;
      }
      if (zd.task != TASK_SCORTA) {
        fail(err, errlen, "riga %d, colonna %d: %s in una zona senza \"compito %d: scorta\"", grid_line[cz], cx + 1,
             ch == 'k' ? "carro k" : "tracciato :", z + 1);
        return false;
      }
      if (ch == 'k') {
        if (near_gate(cx, cz)) {
          fail(err, errlen, "riga %d, colonna %d: carro k accanto a un cancello", grid_line[cz], cx + 1);
          return false;
        }
        if (ncart[z] == 0) { cart[z][0] = cx; cart[z][1] = cz; }
        ncart[z]++;
      }
    }
  static uint8_t used[LV_MAX_H][LV_MAX_W];
  for (int z = 0; z < L->nzones; ++z) {
    ZoneDef& zd = L->zones[z];
    if (zd.task == TASK_ABBATTI && (zd.ntargets < 1 || zd.ntargets > LV_MAX_TARGETS)) {
      fail(err, errlen, "zona %d, compito abbatti: servono da 1 a %d bersagli K (ce ne sono %d)", z + 1, LV_MAX_TARGETS, zd.ntargets);
      return false;
    }
    if (zd.task != TASK_SCORTA) continue;
    if (ncart[z] != 1) {
      fail(err, errlen, "zona %d, compito scorta: serve un carro k (ce ne sono %d)", z + 1, ncart[z]);
      return false;
    }
    // The track: from the cart, always to the only ':' cell next to the last one that is not
    // part of the track yet. A cell with another neighbour on the track (a fork, a crossing, two
    // stretches side by side) is refused: the cart would not know where to go.
    memset(used, 0, sizeof(used));
    int x = cart[z][0], y = cart[z][1];
    zd.track[0][0] = (int16_t)x;
    zd.track[0][1] = (int16_t)y;
    zd.ntrack = 1;
    used[y][x] = 1;
    for (;;) {
      int nx = -1, ny = -1, nnext = 0, ntouch = 0;
      for (int k = 0; k < 4; ++k) {
        const int ax = x + D4[k][0], ay = y + D4[k][1];
        const char c = ch_at(ax, ay);
        if (c != ':' && c != 'k') continue;
        ntouch++;
        if (c == ':' && !used[ay][ax]) {
          if (nnext == 0) { nx = ax; ny = ay; }
          nnext++;
        }
      }
      // the cart touches only the first cell, the others the one before and the one after
      if (nnext > 1 || ntouch > (zd.ntrack == 1 ? 1 : 2)) {
        fail(err, errlen, "riga %d, colonna %d: il tracciato : si biforca o si tocca (una fila sola di caselle)", grid_line[y], x + 1);
        return false;
      }
      if (nnext == 0) break;
      if (zd.ntrack >= LV_MAX_TRACK) {
        fail(err, errlen, "zona %d: il tracciato del carro è troppo lungo (al massimo %d caselle)", z + 1, LV_MAX_TRACK - 1);
        return false;
      }
      x = nx;
      y = ny;
      used[y][x] = 1;
      zd.track[zd.ntrack][0] = (int16_t)x;
      zd.track[zd.ntrack][1] = (int16_t)y;
      zd.ntrack++;
    }
    if (zd.ntrack == 1) {
      fail(err, errlen, "riga %d, colonna %d: il tracciato : deve partire accanto al carro k", grid_line[cart[z][1]], cart[z][0] + 1);
      return false;
    }
    for (int cz = zd.z0; cz <= zd.z1; ++cz)
      for (int cx = zd.x0; cx <= zd.x1; ++cx)
        if (ch_at(cx, cz) == ':' && L->zone[cz][cx] == z && !used[cz][cx]) {
          fail(err, errlen, "riga %d, colonna %d: pezzo di tracciato : staccato dal carro k", grid_line[cz], cx + 1);
          return false;
        }
    if (zd.ntrack - 1 < LV_MIN_TRACK) {
      fail(err, errlen, "zona %d: il tracciato del carro è corto (%d caselle, almeno %d)", z + 1, zd.ntrack - 1, LV_MIN_TRACK);
      return false;
    }
  }
  return true;
}

// ...and, once the starts of the zones are known: no target and no cart next to where the players
// (re)start.
bool check_task_starts(const Level* L, const int* grid_line, char* err, int errlen) {
  for (int z = 0; z < L->nzones; ++z) {
    const ZoneDef& zd = L->zones[z];
    for (int k = 0; k < zd.ntargets + (zd.ntrack > 0 ? 1 : 0); ++k) {
      const bool cart = k == zd.ntargets;
      const int cx = cart ? zd.track[0][0] : L->dyn[zd.target[k]].cx, cz = cart ? zd.track[0][1] : L->dyn[zd.target[k]].cz;
      const Vec3 c = cell_center(L, cx, cz);
      for (int i = 0; i < 4; ++i)
        if (fabsf(zd.start[i].x - c.x) < 1.5f && fabsf(zd.start[i].z - c.z) < 1.5f) {
          fail(err, errlen, "riga %d, colonna %d: %s accanto alla partenza dei giocatori", grid_line[cz], cx + 1,
               cart ? "carro k" : "bersaglio K");
          return false;
        }
    }
  }
  return true;
}

// (0.6) A mini-boss on foot must be able to get near whoever stands anywhere in its zone: it is
// big, and it does not pass where a monster does (its paths run on nodes half a metre apart: see
// level_fits in level.h). The rule: on the FIT_EDGE grid of the last zone for its radius, with the
// targets of the zone's task down and the crates whole, every cell one walks on at ground level
// must have a node of the largest connected part within MINIBOSS_REACH of its centre. In practice:
// passages at least two cells wide up to every corner, at most one cell deep where it is narrower.
// To be called last, when the level is complete.
bool check_miniboss(Level* L, const int* grid_line, char* err, int errlen) {
  if (L->miniboss < 0 || MONS[L->miniboss].flying) return true;
  static uint8_t fit[LV_MAX_W * 2 * LV_MAX_H * 2];
  static uint16_t queue[LV_MAX_W * 2 * LV_MAX_H * 2];
  const int zone = L->nzones - 1;
  const float r = level_miniboss_r(L->miniboss);
  const int body = monster_walk_body(L->miniboss);       // (0.9) one of another planet keeps away from the lava
  ZoneDef& zd = L->zones[zone];
  float hp[LV_MAX_TARGETS];
  for (int t = 0; t < zd.ntargets; ++t) {       // it comes when the task is done
    hp[t] = L->dyn[zd.target[t]].hp;
    L->dyn[zd.target[t]].hp = 0.0f;
  }
  level_fit_grid(L, zone, r, FIT_EDGE, fit, body);
  level_fit_part(L, fit, -1, queue);
  int bad = 0, bx = 0, bz = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->zone[cz][cx] != zone || level_blocks(L, cx, cz, 0.0f, LV_WALK_STEP, body)) continue;
      const Vec3 c = cell_center(L, cx, cz);
      if (level_fit_near(L, fit, FIT_EDGE, c.x, c.z, MINIBOSS_REACH)) continue;
      if (!bad) { bx = cx; bz = cz; }
      bad++;
    }
  for (int t = 0; t < zd.ntargets; ++t) L->dyn[zd.target[t]].hp = hp[t];
  if (bad) {
    fail(err, errlen,
         "riga %d, colonna %d: il mini-boss non arriva vicino a questa casella (%d in tutto nella zona %d): è largo %.1f m, "
         "i passaggi larghi una casella vanno aperti a 2 caselle o chiusi",
         grid_line[bz], bx + 1, bad, zone + 1, (double)(2.0f * r));
    return false;
  }
  return true;
}

// (0.7) The dens 'V' (the worm's arena on the Moon): every group of V cells that touch by a side is a
// den, of 1 to LV_MAX_DEN_CELLS cells, at most LV_MAX_DENS of them, in the order of their first cell
// (row by row from the north-west); its centre (the average of its cells' centres) and the radius of
// the circle as big as its cells.
bool find_dens(Level* L, const int* grid_line, char* err, int errlen) {
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  memset(seen, 0, sizeof(seen));
  L->ndens = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_DEN || seen[cz][cx]) continue;
      if (L->ndens >= LV_MAX_DENS) {
        fail(err, errlen, "riga %d, colonna %d: troppe tane V (al massimo %d)", grid_line[cz], cx + 1, LV_MAX_DENS);
        return false;
      }
      int qn = 0, qh = 0;
      seen[cz][cx] = 1;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      float sx = 0.0f, sz = 0.0f;
      while (qh < qn) {
        const int x = q[qh][0], z = q[qh][1];
        qh++;
        const Vec3 c = cell_center(L, x, z);
        sx += c.x;
        sz += c.z;
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D4[d][0], nz = z + D4[d][1];
          if (cell_at(L, nx, nz) != C_DEN || seen[nz][nx]) continue;
          seen[nz][nx] = 1;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)nz;
          qn++;
        }
      }
      if (qn > LV_MAX_DEN_CELLS) {
        fail(err, errlen, "riga %d, colonna %d: tana V troppo grande (%d caselle, al massimo %d)", grid_line[cz], cx + 1, qn, LV_MAX_DEN_CELLS);
        return false;
      }
      Den& dn = L->dens[L->ndens++];
      dn.c = v3(sx / (float)qn, 0.0f, sz / (float)qn);
      dn.r = sqrtf((float)qn / D_PI);
      dn.n = qn;
    }
  return true;
}

// (0.11) The updrafts '^' of Jupiter: every group of '^' cells that touch by a side is an updraft, of 1 to LV_MAX_DRAFT_CELLS
// cells, at most LV_MAX_DRAFTS of them, in the order of their first cell (row by row from the north-west), each with its
// "corrente:" line in the same order. Where it lands must be: in the grid and in the zone of the updraft; ground one walks on
// (floor or path: not another updraft, a block, a hole, the lava...), with no hole in the 8 cells round it; across the void
// (the straight way from the middle of the updraft to it passes over at least one hole 'O': it takes whoever enters it to
// another island), from DRAFT_MIN to DRAFT_MAX metres away; with nothing on the way that stops a body as wide as a hero (a
// wall, a rock, a tree, a gate, a target: the flight passes over the low ones, the crates and the platforms). Whoever lands
// there walks back on foot: every cell of a zone one stands on is reached on foot (check_leaks). Fills Level::drafts and
// Level::draft_at (index plus one); the cells '^' come marked 0xFF from the grid.
const float DRAFT_MIN = 3.0f, DRAFT_MAX = 12.0f;
const float DRAFT_WAY_R = 0.35f;                         // half the width of the way of the flight (a hero's body, and a little)

bool draft_way_blocked(const Level* L, Vec3 a, Vec3 b) {
  const float dx = b.x - a.x, dz = b.z - a.z, len = sqrtf(dx * dx + dz * dz);
  if (len < 1e-3f) return false;
  const float ux = dx / len, uz = dz / len;
  const int n = (int)(len / 0.2f) + 1;
  for (int k = 0; k <= n; ++k) {
    const float t = len * (float)k / (float)n;
    for (int s = -1; s <= 1; ++s) {
      const float x = a.x + ux * t - uz * DRAFT_WAY_R * (float)s, z = a.z + uz * t + ux * DRAFT_WAY_R * (float)s;
      int cx, cz;
      if (!level_cell(L, x, z, &cx, &cz)) return true;
      const uint8_t c = L->cell[cz][cx];
      if (c == C_VOID || c == C_WALL || c == C_TREE || c == C_ROCK || c == C_GATE || c == C_TARGET) return true;
    }
  }
  return false;
}

bool find_drafts(Level* L, const int* grid_line, const int (*corr)[3], int ncorr, char* err, int errlen) {
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  memset(seen, 0, sizeof(seen));
  L->ndrafts = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->draft_at[cz][cx] != 0xFF || seen[cz][cx]) continue;
      if (L->ndrafts >= LV_MAX_DRAFTS) {
        fail(err, errlen, "riga %d, colonna %d: troppe correnti ^ (al massimo %d)", grid_line[cz], cx + 1, LV_MAX_DRAFTS);
        return false;
      }
      int qn = 0, qh = 0;
      seen[cz][cx] = 1;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], z = q[qh][1];
        qh++;
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D4[d][0], nz = z + D4[d][1];
          if (nx < 0 || nz < 0 || nx >= L->W || nz >= L->H || seen[nz][nx] || L->draft_at[nz][nx] != 0xFF) continue;
          seen[nz][nx] = 1;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)nz;
          qn++;
        }
      }
      if (qn > LV_MAX_DRAFT_CELLS) {
        fail(err, errlen, "riga %d, colonna %d: corrente ^ troppo grande (%d caselle, al massimo %d)", grid_line[cz], cx + 1, qn,
             LV_MAX_DRAFT_CELLS);
        return false;
      }
      Draft& dr = L->drafts[L->ndrafts++];
      float sx = 0.0f, sz = 0.0f;
      for (int k = 0; k < qn; ++k) {
        dr.cell[k][0] = q[k][0];
        dr.cell[k][1] = q[k][1];
        const Vec3 c = cell_center(L, q[k][0], q[k][1]);
        sx += c.x;
        sz += c.z;
      }
      dr.ncells = qn;
      dr.from = v3(sx / (float)qn, 0.0f, sz / (float)qn);
      dr.zone = L->zone[cz][cx];
    }
  if (ncorr != L->ndrafts) {
    fail(err, errlen, "ci sono %d correnti ^ e %d righe \"corrente:\": una riga per ogni corrente, nell'ordine (riga per riga da nord-ovest)",
         L->ndrafts, ncorr);
    return false;
  }
  for (int k = 0; k < L->ndrafts; ++k) {
    Draft& dr = L->drafts[k];
    const int x = corr[k][0], z = corr[k][1], line = corr[k][2];
    if (x >= L->W || z >= L->H) {
      fail(err, errlen, "riga %d: la corrente %d atterra fuori dalla griglia (colonna %d, riga %d)", line, k + 1, x + 1, z + 1);
      return false;
    }
    if (dr.zone < 0 || L->zone[z][x] != dr.zone) {
      fail(err, errlen, "riga %d: la corrente %d atterra fuori dalla sua zona (la corrente e' nella zona %d)", line, k + 1, dr.zone + 1);
      return false;
    }
    if (!walkable_floor(L->cell[z][x]) || L->draft_at[z][x] != 0) {
      fail(err, errlen, "riga %d: la corrente %d atterra dove non si sta (serve terreno . o , e non un'altra corrente ^)", line, k + 1);
      return false;
    }
    if (pit_within(L, x, z, 1)) {
      fail(err, errlen, "riga %d: la corrente %d atterra accanto al vuoto O (attorno all'arrivo niente buchi)", line, k + 1);
      return false;
    }
    dr.to = cell_center(L, x, z);
    const float len = sqrtf((dr.to.x - dr.from.x) * (dr.to.x - dr.from.x) + (dr.to.z - dr.from.z) * (dr.to.z - dr.from.z));
    if (len < DRAFT_MIN || len > DRAFT_MAX) {
      fail(err, errlen, "riga %d: la corrente %d atterra a %.1f m (da %.0f a %.0f)", line, k + 1, (double)len, (double)DRAFT_MIN, (double)DRAFT_MAX);
      return false;
    }
    bool over_void = false;
    const int n = (int)(len / 0.25f) + 1;
    for (int s = 1; s < n && !over_void; ++s) {
      const float t = (float)s / (float)n;
      over_void = level_pit_at(L, dr.from.x + (dr.to.x - dr.from.x) * t, dr.from.z + (dr.to.z - dr.from.z) * t);
    }
    if (!over_void) {
      fail(err, errlen, "riga %d: la corrente %d non passa sopra il vuoto O (porta a un'altra isola)", line, k + 1);
      return false;
    }
    if (draft_way_blocked(L, dr.from, dr.to)) {
      fail(err, errlen, "riga %d: sulla strada della corrente %d c'e' un muro, una roccia, un albero o un cancello (il volo va libero)", line,
           k + 1);
      return false;
    }
  }
  for (int k = 0; k < L->ndrafts; ++k)
    for (int c = 0; c < L->drafts[k].ncells; ++c) L->draft_at[L->drafts[k].cell[c][1]][L->drafts[k].cell[c][0]] = (uint8_t)(k + 1);
  return true;
}

// (0.12) The blocks that slide ("blocco:" lines; blk: the north-west cell at the two ends, the line of the file). Each one: its
// ends on the same row or column, SLIDE_MIN to SLIDE_MAX cells apart; its whole way (2 cells wide) over free ground (floor or
// path, no updraft) of one zone, with nothing on it (items, spawn points, the starts), a cell away from the rails of the
// escort, from the starts and from the spawn points, two from every hole and three from every gate; the ways of two blocks a
// cell apart at least. And no block ever closes a way: in every zone, whatever is reached on foot is reached without setting
// foot on the ways of the blocks. Fills Level::slide.
const int SLIDE_MIN = 4, SLIDE_MAX = 14;

bool check_slides(Level* L, const int (*blk)[5], int nblk, char* err, int errlen) {
  static uint8_t way[LV_MAX_H][LV_MAX_W];                 // the way of a block (its index plus one)
  memset(way, 0, sizeof(way));
  for (int k = 0; k < nblk; ++k) {
    const int ax = blk[k][0], az = blk[k][1], bx = blk[k][2], bz = blk[k][3], line = blk[k][4];
    const int len = ax == bx ? (bz > az ? bz - az : az - bz) : (bx > ax ? bx - ax : ax - bx);
    if ((ax != bx) == (az != bz) || len < SLIDE_MIN || len > SLIDE_MAX) {
      fail(err, errlen, "riga %d: i due capi del blocco %d vanno sulla stessa riga o sulla stessa colonna, da %d a %d caselle", line, k + 1, SLIDE_MIN,
           SLIDE_MAX);
      return false;
    }
    const int x0 = ax < bx ? ax : bx, z0 = az < bz ? az : bz, x1 = (ax > bx ? ax : bx) + 1, z1 = (az > bz ? az : bz) + 1;
    const int zone = zone_of(L, x0, z0);
    for (int z = z0; z <= z1; ++z)
      for (int x = x0; x <= x1; ++x) {
        const char* why = 0;
        if (zone < 0 || zone_of(L, x, z) != zone || !walkable_floor((uint8_t)cell_at(L, x, z)) || L->draft_at[z][x]) why = "non e' terreno libero";
        else if (way[z][x]) why = "e' sulla strada di un altro blocco";
        else if (pit_within(L, x, z, 2)) why = "e' a meno di 3 caselle da un buco";
        for (int i = 0; i < L->nitems && !why; ++i)
          if (L->items[i].cx == x && L->items[i].cz == z) why = "ha un oggetto sopra";
        if (why) {
          fail(err, errlen, "riga %d: la strada del blocco %d alla colonna %d, riga %d %s", line, k + 1, x + 1, z + 1, why);
          return false;
        }
      }
    for (int z = z0 - 3; z <= z1 + 3; ++z)
      for (int x = x0 - 3; x <= x1 + 3; ++x)
        if (cell_at(L, x, z) == C_GATE) {
          fail(err, errlen, "riga %d: la strada del blocco %d passa a meno di 4 caselle dal cancello alla colonna %d", line, k + 1, x + 1);
          return false;
        }
    const ZoneDef& zd = L->zones[zone];
    const Vec3 lo = cell_center(L, x0 - 1, z0 - 1), hi = cell_center(L, x1 + 1, z1 + 1);
    const char* near = 0;
    for (int i = 0; i < 4 && !near; ++i)
      if (zd.start[i].x > lo.x - 0.6f && zd.start[i].x < hi.x + 0.6f && zd.start[i].z > lo.z - 0.6f && zd.start[i].z < hi.z + 0.6f) near = "una partenza";
    for (int i = 0; i < zd.nspawn && !near; ++i)
      if (zd.spawn[i][0] >= x0 - 1 && zd.spawn[i][0] <= x1 + 1 && zd.spawn[i][1] >= z0 - 1 && zd.spawn[i][1] <= z1 + 1) near = "un'uscita dei mostri m";
    for (int i = 0; i < zd.ntrack && !near; ++i)
      if (zd.track[i][0] >= x0 - 1 && zd.track[i][0] <= x1 + 1 && zd.track[i][1] >= z0 - 1 && zd.track[i][1] <= z1 + 1) near = "i binari";
    for (int z = z0 - 1; z <= z1 + 1 && !near; ++z)
      for (int x = x0 - 1; x <= x1 + 1 && !near; ++x)
        if (x >= 0 && z >= 0 && x < L->W && z < L->H && way[z][x]) near = "la strada di un altro blocco";
    if (near) {
      fail(err, errlen, "riga %d: la strada del blocco %d passa accanto a %s (almeno una casella in mezzo)", line, k + 1, near);
      return false;
    }
    for (int z = z0; z <= z1; ++z)
      for (int x = x0; x <= x1; ++x) way[z][x] = (uint8_t)(k + 1);
    Slide& s = L->slide[L->nslides++];
    s.a = (cell_center(L, ax, az) + cell_center(L, ax + 1, az + 1)) * 0.5f;
    s.b = (cell_center(L, bx, bz) + cell_center(L, bx + 1, bz + 1)) * 0.5f;
    s.zone = zone;
    s.x = s.a.x;
    s.z = s.a.z;
  }
  if (nblk == 0) return true;
  // On foot from the first start of the zone, with the ways of the blocks and without them.
  static uint8_t seen[2][LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  for (int k = 0; k < L->nzones; ++k) {
    for (int pass = 0; pass < 2; ++pass) {
      memset(seen[pass], 0, sizeof(seen[pass]));
      int sx, sz, qn = 0;
      if (!level_cell(L, L->zones[k].start[0].x, L->zones[k].start[0].z, &sx, &sz)) continue;
      seen[pass][sz][sx] = 1;
      q[qn][0] = (int16_t)sx;
      q[qn][1] = (int16_t)sz;
      qn++;
      for (int h = 0; h < qn; ++h)
        for (int d = 0; d < 4; ++d) {
          const int x = q[h][0] + D4[d][0], z = q[h][1] + D4[d][1];
          if (zone_of(L, x, z) != k || seen[pass][z][x] || (pass == 1 && way[z][x])) continue;
          if (level_blocks(L, x, z, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT)) continue;
          seen[pass][z][x] = 1;
          q[qn][0] = (int16_t)x;
          q[qn][1] = (int16_t)z;
          qn++;
        }
    }
    for (int z = 0; z < L->H; ++z)
      for (int x = 0; x < L->W; ++x)
        if (seen[0][z][x] && !seen[1][z][x] && !way[z][x]) {
          fail(err, errlen, "zona %d: alla colonna %d, riga %d si arriva solo passando sulla strada di un blocco (serve un'altra via a piedi)", k + 1,
               x + 1, z + 1);
          return false;
        }
  }
  return true;
}

// Fills zone z starting from the cells in the queue (4 neighbours, does not cross walls and gates).
int flood_zone(Level* L, int z, int16_t (*queue)[2], int qn) {
  int head = 0, n = 0;
  while (head < qn) {
    const int cx = queue[head][0], cz = queue[head][1];
    head++;
    n++;
    static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int k = 0; k < 4; ++k) {
      const int x = cx + D[k][0], y = cz + D[k][1];
      if (x < 0 || y < 0 || x >= L->W || y >= L->H) continue;
      if (L->zone[y][x] >= 0 || !passable_for_zones(L->cell[y][x])) continue;
      L->zone[y][x] = (int8_t)z;
      queue[qn][0] = (int16_t)x;
      queue[qn][1] = (int16_t)y;
      qn++;
    }
  }
  return n;
}

}  // namespace

bool level_parse(Level* L, const char* text, char* err, int errlen) {
  memset(L, 0, sizeof(*L));
  memset(L->gate_at, -1, sizeof(L->gate_at));
  L->capsule_dyn = -1;
  L->boss = BOSS_NONE;
  L->world = WORLD_TERRA;
  L->style = -1;
  snprintf(L->name, sizeof(L->name), "senza nome");
  if (err && errlen > 0) err[0] = 0;

  // --- header and grid ---
  static char grid[LV_MAX_H][LV_MAX_W + 1];
  int grid_line[LV_MAX_H];
  int H = 0, W = 0, line = 0;
  bool in_grid = false;
  bool zone_given[LV_MAX_ZONES] = { false, false, false, false, false, false };
  int task_line[LV_MAX_ZONES] = { 0, 0, 0, 0, 0, 0 };   // line of "compito N" (0: none)
  int miniboss_line = 0;
  L->miniboss = -1;
  bool storm_given = false;                              // (0.8) a "tempesta:" line
  bool flood_given = false;                              // (0.9) a "piena:" line
  bool sun_given = false;                                // (0.10) a "sole:" line
  bool gust_given = false;                               // (0.11) a "raffica:" line
  bool tide_given = false;                               // (0.14) a "marea:" line
  int nblk = 0, blk[LV_MAX_SLIDES][5];                   // (0.12) the "blocco:" lines: the two ends, line of the file
  int ncorr = 0, corr[LV_MAX_DRAFTS][3];                 // (0.11) the "corrente: X Z" lines: column, row, line of the file
  const int words = header_world(text);                  // the planet whose words the messages list
  const char* p = text;
  while (*p) {
    const char* e = p;
    while (*e && *e != '\n') e++;
    line++;
    char buf[256];
    int n = (int)(e - p);
    if (n > (int)sizeof(buf) - 1) n = (int)sizeof(buf) - 1;
    memcpy(buf, p, (size_t)n);
    buf[n] = 0;
    while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == ' ' || buf[n - 1] == '\t')) buf[--n] = 0;
    p = *e ? e + 1 : e;
    if (!in_grid) {
      char t[256];
      snprintf(t, sizeof(t), "%s", buf);
      trim(t);
      if (!t[0] || t[0] == '#') continue;
      if (!strcmp(t, "---")) { in_grid = true; continue; }
      char* colon = strchr(t, ':');
      if (!colon) {
        fail(err, errlen, "riga %d: manca ':' (oppure la riga --- prima della griglia)", line);
        return false;
      }
      *colon = 0;
      char key[64], val[192];
      snprintf(key, sizeof(key), "%.63s", t);
      snprintf(val, sizeof(val), "%.191s", colon + 1);
      trim(key);
      trim(val);
      lower(key);
      int zn = 0;
      char junk = 0;
      if (!strcmp(key, "nome")) {
        snprintf(L->name, sizeof(L->name), "%.39s", val);
      } else if (!strcmp(key, "mondo")) {
        lower(val);
        L->world = world_by_word(val);
        if (L->world < 0) {
          char known[128];
          fail(err, errlen, "riga %d: mondo sconosciuto \"%s\" (%s)", line, val,
               registry_words(known, sizeof(known), REG_WORLDS, 0));
          return false;
        }
      } else if (!strcmp(key, "stile")) {
        lower(val);
        L->style = style_by_word(val);
        if (L->style < 0) {
          char known[128];
          fail(err, errlen, "riga %d: stile sconosciuto \"%s\" (%s)", line, val,
               registry_words(known, sizeof(known), REG_STYLES, words));
          return false;
        }
      } else if (!strcmp(key, "boss")) {
        lower(val);
        L->boss = boss_by_word(val);
        if (L->boss == BOSS_NONE) {
          char known[128];
          fail(err, errlen, "riga %d: boss sconosciuto \"%s\" (%s)", line, val, registry_words(known, sizeof(known), REG_BOSSES, words));
          return false;
        }
      } else if (!strcmp(key, "miniboss")) {
        // (0.6) The giant monster that ends the map: the same words as in the waves.
        lower(val);
        const int type = monster_by_word(val);
        if (!monster_elite_ok(type)) {                 // not a monster, or one that has no giant version
          char known[128];
          fail(err, errlen, "riga %d: mini-boss sconosciuto \"%s\" (%s)", line, val,
               registry_words(known, sizeof(known), REG_MINIBOSSES, words));
          return false;
        }
        L->miniboss = type;
        miniboss_line = line;
      } else if (sscanf(key, "zona %d", &zn) == 1) {
        if (zn < 1 || zn > LV_MAX_ZONES) {
          fail(err, errlen, "riga %d: le zone vanno da 1 a %d", line, LV_MAX_ZONES);
          return false;
        }
        if (!parse_waves(&L->zones[zn - 1], val, words, line, err, errlen)) return false;
        zone_given[zn - 1] = true;
      } else if (sscanf(key, "compito %d %c", &zn, &junk) >= 1) {
        // (0.6) Task of the zone: "abbatti", "resisti S" (seconds), "scorta". Nothing else on the
        // line (0.6: "compito 2: abbatti x" and "compito 2x: abbatti" went through).
        if (sscanf(key, "compito %d %c", &zn, &junk) != 1) {
          fail(err, errlen, "riga %d: \"%s\" non va: si scrive \"compito N\" con il numero della zona (per esempio: compito 2: abbatti)", line, key);
          return false;
        }
        if (zn < 1 || zn > LV_MAX_ZONES) {
          fail(err, errlen, "riga %d: le zone vanno da 1 a %d", line, LV_MAX_ZONES);
          return false;
        }
        if (task_line[zn - 1]) {
          fail(err, errlen, "riga %d: la zona %d ha già un compito (riga %d): uno solo per zona", line, zn, task_line[zn - 1]);
          return false;
        }
        ZoneDef& zd = L->zones[zn - 1];
        lower(val);
        char word[32] = "", arg[32] = "", extra[32] = "";
        const int nw = sscanf(val, "%31s %31s %31s", word, arg, extra);       // the words on the line
        const bool plain = !strcmp(word, "abbatti") || !strcmp(word, "scorta");
        if (plain && nw != 1) {
          fail(err, errlen, "riga %d: dopo \"%s\" non va scritto altro (c'è \"%s\")", line, word, arg);
          return false;
        }
        if (nw == 1 && !strcmp(word, "abbatti")) {
          zd.task = TASK_ABBATTI;
        } else if (nw == 1 && !strcmp(word, "scorta")) {
          zd.task = TASK_SCORTA;
        } else if (nw >= 1 && !strcmp(word, "resisti")) {
          bool digits = arg[0] != 0 && strlen(arg) <= 3;
          for (const char* q = arg; *q; ++q) digits &= *q >= '0' && *q <= '9';
          const int secs = digits ? atoi(arg) : 0;
          if (nw != 2 || secs < 20 || secs > 180) {
            fail(err, errlen, "riga %d: resisti vuole i secondi, da 20 a 180, e nient'altro (per esempio: resisti 60)", line);
            return false;
          }
          zd.task = TASK_RESISTI;
          zd.task_secs = secs;
        } else {
          fail(err, errlen, "riga %d: compito sconosciuto \"%s\" (abbatti, resisti 60, scorta)", line, val);
          return false;
        }
        task_line[zn - 1] = line;
      } else if (!strcmp(key, "tempesta")) {
        // (0.8) Sand storms: "tempesta: OGNI DURATA" (seconds: one every OGNI, +-5, the wind blowing for
        // DURATA after the 3 seconds of the announcement) or "tempesta: no". Without the line, those of
        // the style (MapStyleDef::storm_every, storm_len).
        lower(val);
        int every = 0, len = 0;
        char extra[32] = "";
        const int nw = sscanf(val, "%d %d %31s", &every, &len, extra);
        if (!strcmp(val, "no")) {
          every = len = 0;
        } else if (nw != 2 || every < 20 || every > 120 || len < 3 || len > 20 || every < len + 13) {
          fail(err, errlen, "riga %d: tempesta vuole ogni quanti secondi (da 20 a 120) e quanto dura il vento (da 3 a 20; ogni almeno 13 "
               "piu' della durata), oppure no (per esempio: tempesta: 40 8)", line);
          return false;
        }
        L->storm_every = every;
        L->storm_len = len;
        storm_given = true;
      } else if (!strcmp(key, "piena")) {
        // (0.9) The lava that rises: "piena: OGNI DURATA" (seconds: one every OGNI, +-5, the crust being lava
        // for DURATA after the 3 seconds of the announcement) or "piena: no". Without the line, those of the
        // style (MapStyleDef::flood_every, flood_len).
        lower(val);
        int every = 0, len = 0;
        char extra[32] = "";
        const int nw = sscanf(val, "%d %d %31s", &every, &len, extra);
        if (!strcmp(val, "no")) {
          every = len = 0;
        } else if (nw != 2 || every < 20 || every > 120 || len < 3 || len > 20 || every < len + 13) {
          fail(err, errlen, "riga %d: piena vuole ogni quanti secondi (da 20 a 120) e quanto dura (da 3 a 20; ogni almeno 13 piu' della "
               "durata), oppure no (per esempio: piena: 35 8)", line);
          return false;
        }
        L->flood_every = every;
        L->flood_len = len;
        flood_given = true;
      } else if (!strcmp(key, "sole")) {
        // (0.10) The sun that burns: "sole: OGNI DURATA" (seconds: one flare every OGNI, +-5, lasting DURATA after the 3
        // seconds of the announcement) or "sole: no". Without the line, those of the style (MapStyleDef::sun_every,
        // sun_len).
        lower(val);
        int every = 0, len = 0;
        char extra[32] = "";
        const int nw = sscanf(val, "%d %d %31s", &every, &len, extra);
        if (!strcmp(val, "no")) {
          every = len = 0;
        } else if (nw != 2 || every < 20 || every > 120 || len < 3 || len > 20 || every < len + 13) {
          fail(err, errlen, "riga %d: sole vuole ogni quanti secondi (da 20 a 120) e quanto dura la vampata (da 3 a 20; ogni almeno 13 piu' "
               "della durata), oppure no (per esempio: sole: 40 8)", line);
          return false;
        }
        L->sun_every = every;
        L->sun_len = len;
        sun_given = true;
      } else if (!strcmp(key, "raffica")) {
        // (0.11) The gusts of Jupiter: "raffica: OGNI DURATA" (seconds: one every OGNI, +-5, the wind blowing for DURATA after
        // the 2 seconds of the announcement) or "raffica: no". Without the line, those of the style (MapStyleDef::gust_every,
        // gust_len).
        lower(val);
        int every = 0, len = 0;
        char extra[32] = "";
        const int nw = sscanf(val, "%d %d %31s", &every, &len, extra);
        if (!strcmp(val, "no")) {
          every = len = 0;
        } else if (nw != 2 || every < 15 || every > 120 || len < 2 || len > 12 || every < len + 12) {
          fail(err, errlen, "riga %d: raffica vuole ogni quanti secondi (da 15 a 120) e quanto soffia il vento (da 2 a 12; ogni almeno 12 "
               "piu' della durata), oppure no (per esempio: raffica: 30 4)", line);
          return false;
        }
        L->gust_every = every;
        L->gust_len = len;
        gust_given = true;
      } else if (!strcmp(key, "contro")) {               // (0.15) an arena of Contro
        lower(val);
        if (strcmp(val, "si") && strcmp(val, "sì")) {
          fail(err, errlen, "riga %d: contro vuole soltanto si (un'arena per il 2 contro 2)", line);
          return false;
        }
        L->duel = true;
      } else if (!strcmp(key, "marea")) {
        // (0.14) The tide of Neptune: "marea: OGNI" (seconds, +-5: all the currents of the map turn round) or "marea: no". Without the
        // line, that of the style (MapStyleDef::tide_every).
        lower(val);
        int every = 0;
        char extra[32] = "";
        const int nw = sscanf(val, "%d %31s", &every, extra);
        if (!strcmp(val, "no")) {
          every = 0;
        } else if (nw != 1 || every < 15 || every > 120) {
          fail(err, errlen, "riga %d: marea vuole ogni quanti secondi le correnti girano (da 15 a 120), oppure no (per esempio: marea: 30)", line);
          return false;
        }
        L->tide_every = every;
        tide_given = true;
      } else if (!strcmp(key, "corrente")) {
        // (0.11) Where an updraft '^' takes whoever enters it: "corrente: X Z", the column (1: the first character of a row of
        // the grid) and the row (1: the first row after ---) of the cell where it lands; one line for every updraft, in the
        // order of their first cell (row by row from the north-west). Checked with the grid (find_drafts).
        int x = 0, z = 0;
        char extra[32] = "";
        if (sscanf(val, "%d %d %31s", &x, &z, extra) != 2 || x < 1 || z < 1) {
          fail(err, errlen, "riga %d: corrente vuole la colonna e la riga della griglia dove atterra (da 1; per esempio: corrente: 12 5)", line);
          return false;
        }
        if (ncorr >= LV_MAX_DRAFTS) {
          fail(err, errlen, "riga %d: troppe righe \"corrente:\" (al massimo %d correnti per mappa)", line, LV_MAX_DRAFTS);
          return false;
        }
        corr[ncorr][0] = x - 1;
        corr[ncorr][1] = z - 1;
        corr[ncorr][2] = line;
        ncorr++;
      } else if (!strcmp(key, "blocco")) {
        // (0.12) A block that slides (Saturn): "blocco: X1 Z1 X2 Z2", the column and the row (from 1) of its north-west cell at
        // its two ends. Checked with the grid (check_slides).
        int e[4] = { 0, 0, 0, 0 };
        char extra[32] = "";
        if (sscanf(val, "%d %d %d %d %31s", &e[0], &e[1], &e[2], &e[3], extra) != 4 || e[0] < 1 || e[1] < 1 || e[2] < 1 || e[3] < 1) {
          fail(err, errlen, "riga %d: blocco vuole colonna e riga dell'angolo a nord-ovest ai due capi (da 1; per esempio: blocco: 5 8 13 8)", line);
          return false;
        }
        if (nblk >= LV_MAX_SLIDES) {
          fail(err, errlen, "riga %d: troppe righe \"blocco:\" (al massimo %d blocchi per mappa)", line, LV_MAX_SLIDES);
          return false;
        }
        for (int k = 0; k < 4; ++k) blk[nblk][k] = e[k] - 1;
        blk[nblk][4] = line;
        nblk++;
      } else {
        fail(err, errlen, "riga %d: voce sconosciuta \"%s\" (nome, mondo, stile, boss, miniboss, zona N, compito N, tempesta, piena, sole, "
             "raffica, corrente, blocco)", line, key);
        return false;
      }
      continue;
    }
    if (H >= LV_MAX_H) {
      fail(err, errlen, "la griglia ha più di %d righe", LV_MAX_H);
      return false;
    }
    if (n > LV_MAX_W) {
      fail(err, errlen, "riga %d: la griglia è larga più di %d caselle", line, LV_MAX_W);
      return false;
    }
    memcpy(grid[H], buf, (size_t)n + 1);
    grid_line[H] = line;
    H++;
    if (n > W) W = n;
  }
  while (H > 0 && grid[H - 1][0] == 0) H--;    // empty rows at the bottom
  if (!in_grid) {
    fail(err, errlen, "manca la riga --- che separa l'intestazione dalla griglia");
    return false;
  }
  if (W < 8 || H < 8) {
    fail(err, errlen, "griglia troppo piccola (%dx%d, servono almeno 8x8)", W, H);
    return false;
  }
  L->W = W;
  L->H = H;

  // --- cells ---
  bool have_start[4] = { false, false, false, false };
  int start_c[4][2];
  int nboss = 0;
  memset(L->zone, -1, sizeof(L->zone));
  for (int z = 0; z < LV_MAX_H; ++z)
    for (int x = 0; x < LV_MAX_W; ++x) L->dyn_at[z][x] = -1;
  struct Pending { char ch; int16_t cx, cz; };
  static Pending pend[LV_MAX_W * LV_MAX_H];
  int npend = 0;
  for (int cz = 0; cz < H; ++cz) {
    const int len = (int)strlen(grid[cz]);
    for (int cx = 0; cx < W; ++cx) {
      const char ch = cx < len ? grid[cz][cx] : ' ';
      uint8_t t;
      switch (ch) {
        case ' ': t = C_VOID; break;
        case '.': t = C_FLOOR; break;
        case ',': t = C_PATH; break;
        case '#': t = C_WALL; break;
        case 't': t = C_TREE; break;
        case 'o': t = C_ROCK; break;
        case '=': t = C_LOW; break;
        case 'c': t = C_CRATE; break;
        case 'x': case 'X': case 'p': t = C_BREAK; break;
        case '*': t = C_BUSH; break;
        case '"': t = C_GRASS; break;
        case '~': t = C_WATER; break;
        case 'O': t = C_PIT; break;
        case 'T': t = C_TRAMP; break;
        case 'P': case 'Q': t = C_PLATFORM; break;
        case 'G': t = C_GATE; break;
        case 'K': t = C_TARGET; break;                 // (0.6) target of the task "abbatti"
        case 'V': t = C_DEN; break;                    // (0.7) den of the worm
        case 'L': t = C_LAVA; break;                   // (0.9) Venus: lava, acid, crust
        case 'A': t = C_ACID; break;
        case 'l': t = C_CRUST; break;
        case 'n': t = C_FLOOR; break;                  // (0.10) Mercury: floor in the shade for ever (Level::night)
        case 'i': t = C_FLOOR; break;                  // (0.13) Uranus: slick ice (Level::ice)
        case '>': case '<': case 'u': case 'd': t = C_FLOOR; break;    // (0.14) Neptune: a sea current (Level::flow)
        case '^': t = C_FLOOR; break;                  // (0.11) Jupiter: an updraft (Level::drafts, find_drafts): floor for the rest
        case 'k': case ':': t = C_PATH; break;         // (0.6) the cart's start and its track: paved ground
        case '+': case 'b': case 'm': case 'B': t = C_FLOOR; break;
        case '1': case '2': case '3': case '4': t = C_PATH; break;     // starts: a patch of ground
        default:
          fail(err, errlen, "riga %d, colonna %d: carattere sconosciuto '%c'", grid_line[cz], cx + 1, ch);
          return false;
      }
      L->cell[cz][cx] = t;
      if (cell_hot(t)) L->hot_cells++;
      if (ch == 'n') {
        L->night[cz][cx >> 3] |= (uint8_t)(1u << (cx & 7));
        L->night_cells++;
      }
      if (ch == 'i') {                                 // (0.13) slick ice
        L->ice[cz][cx >> 3] |= (uint8_t)(1u << (cx & 7));
        L->ice_cells++;
      }
      if (ch == '>' || ch == '<' || ch == 'u' || ch == 'd') {     // (0.14) a sea current
        L->flow[cz][cx] = (uint8_t)(ch == '>' ? FLOW_E : (ch == '<' ? FLOW_O : (ch == 'u' ? FLOW_N : FLOW_S)));
        L->flow_cells++;
      }
      if (ch == '^') L->draft_at[cz][cx] = 0xFF;      // (0.11) an updraft: its index once the groups are known (find_drafts)
      if (ch >= '1' && ch <= '4') {
        const int i = ch - '1';
        if (have_start[i]) {
          fail(err, errlen, "riga %d: la partenza del giocatore %c compare due volte", grid_line[cz], ch);
          return false;
        }
        have_start[i] = true;
        start_c[i][0] = cx;
        start_c[i][1] = cz;
      }
      if (ch == 'B') {
        nboss++;
        L->boss_pos = cell_center(L, cx, cz);
      }
      if (ch == '+' || ch == 'b' || ch == 'm' || ch == 'X' || ch == 'Q' || ch == 'x') {
        pend[npend].ch = ch;
        pend[npend].cx = (int16_t)cx;
        pend[npend].cz = (int16_t)cz;
        npend++;
      }
      if (ch == 'p' && L->capsule_dyn >= 0) {
        const DynCell& c = L->dyn[L->capsule_dyn];
        fail(err, errlen, "riga %d, colonna %d: seconda capsula p (la prima è a riga %d): una sola per mappa", grid_line[cz], cx + 1,
             grid_line[c.cz]);
        return false;
      }
      if (t == C_BUSH || t == C_GRASS || t == C_BREAK || t == C_TRAMP || t == C_TARGET) {
        if (L->ndyn >= LV_MAX_DYN) {
          fail(err, errlen, "troppi cespugli, ciuffi d'erba, casse e trampolini (al massimo %d)", LV_MAX_DYN);
          return false;
        }
        DynCell& d = L->dyn[L->ndyn];
        d.type = t;
        d.capsule = ch == 'p';                    // the capsule is a sturdier 'x' crate
        d.cx = (int16_t)cx;
        d.cz = (int16_t)cz;
        d.hp = dyn_hp_max(d);
        if (d.capsule) L->capsule_dyn = (int16_t)L->ndyn;
        L->dyn_at[cz][cx] = (int16_t)L->ndyn;
        L->ndyn++;
      }
    }
  }
  if (!have_start[0]) {
    fail(err, errlen, "manca la partenza del giocatore 1 (carattere 1)");
    return false;
  }
  if (L->duel && (!have_start[1] || !have_start[2] || !have_start[3] || L->boss != BOSS_NONE || L->miniboss >= 0)) {
    fail(err, errlen, "un'arena di Contro vuole le quattro partenze (1 e 2 la base dei rossi, 3 e 4 quella dei blu), senza boss ne' mini-boss");
    return false;
  }
  if (L->boss != BOSS_NONE && nboss != 1) {
    fail(err, errlen, "un'arena con il boss deve avere una casella B (ne ha %d)", nboss);
    return false;
  }
  if (L->boss == BOSS_NONE && nboss > 0) {
    fail(err, errlen, "c'è una casella B ma manca la riga \"boss: gladiatore\"");
    return false;
  }
  // (0.9) B in the middle of a lake (lava on its four sides) is lava itself: the dragon starts under it, and no
  // patch of ground is left in the lake where it was.
  if (nboss == 1) {
    int bx, bz;
    if (level_cell(L, L->boss_pos.x, L->boss_pos.z, &bx, &bz) && bx > 0 && bz > 0 && bx < W - 1 && bz < H - 1 &&
        L->cell[bz - 1][bx] == C_LAVA && L->cell[bz + 1][bx] == C_LAVA && L->cell[bz][bx - 1] == C_LAVA && L->cell[bz][bx + 1] == C_LAVA) {
      L->cell[bz][bx] = C_LAVA;
      L->hot_cells++;
    }
    // (0.11) And B in the middle of the void (holes on its four sides) is the void itself: the Great Red Spot hovers over it,
    // and no patch of ground is left in the void where it was.
    if (level_cell(L, L->boss_pos.x, L->boss_pos.z, &bx, &bz) && bx > 0 && bz > 0 && bx < W - 1 && bz < H - 1 &&
        L->cell[bz - 1][bx] == C_PIT && L->cell[bz + 1][bx] == C_PIT && L->cell[bz][bx - 1] == C_PIT && L->cell[bz][bx + 1] == C_PIT)
      L->cell[bz][bx] = C_PIT;
  }

  // --- zones and gates ---
  static int16_t queue[LV_MAX_W * LV_MAX_H][2];
  int qn = 0;
  L->zone[start_c[0][1]][start_c[0][0]] = 0;
  queue[0][0] = (int16_t)start_c[0][0];
  queue[0][1] = (int16_t)start_c[0][1];
  flood_zone(L, 0, queue, 1);
  for (int i = 1; i < 4; ++i)
    if (have_start[i] && L->zone[start_c[i][1]][start_c[i][0]] != 0) {
      fail(err, errlen, "la partenza %d non è nella stessa zona della partenza 1", i + 1);
      return false;
    }
  L->nzones = 1;
  // Gate components.
  for (int cz = 0; cz < H; ++cz)
    for (int cx = 0; cx < W; ++cx) {
      if (L->cell[cz][cx] != C_GATE || L->gate_at[cz][cx] >= 0) continue;
      if (L->ngates >= LV_MAX_GATES) {
        fail(err, errlen, "troppi cancelli (al massimo %d)", LV_MAX_GATES);
        return false;
      }
      const int gi = L->ngates++;
      Gate& gt = L->gates[gi];
      gt.x0 = gt.x1 = cx;
      gt.z0 = gt.z1 = cz;
      gt.from_zone = -1;
      int gq = 0, gh = 0;
      queue[gq][0] = (int16_t)cx;
      queue[gq][1] = (int16_t)cz;
      gq++;
      L->gate_at[cz][cx] = (int8_t)gi;
      while (gh < gq) {
        const int x = queue[gh][0], y = queue[gh][1];
        gh++;
        if (x < gt.x0) gt.x0 = x;
        if (x > gt.x1) gt.x1 = x;
        if (y < gt.z0) gt.z0 = y;
        if (y > gt.z1) gt.z1 = y;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int k = 0; k < 4; ++k) {
          const int nx = x + D[k][0], ny = y + D[k][1];
          if (nx < 0 || ny < 0 || nx >= W || ny >= H) continue;
          if (L->cell[ny][nx] != C_GATE || L->gate_at[ny][nx] >= 0) continue;
          L->gate_at[ny][nx] = (int8_t)gi;
          queue[gq][0] = (int16_t)nx;
          queue[gq][1] = (int16_t)ny;
          gq++;
        }
      }
    }
  for (int z = 0; z < LV_MAX_ZONES; ++z) L->zones[z].entry_gate = L->zones[z].exit_gate = -1;
  // From zone k, the gate that touches it and is not assigned yet leads to zone k+1.
  for (int k = 0; k < L->nzones; ++k) {
    for (int gi = 0; gi < L->ngates; ++gi) {
      Gate& gt = L->gates[gi];
      if (gt.from_zone >= 0 || L->zones[k].entry_gate == gi) continue;
      bool touches = false;
      qn = 0;
      for (int y = gt.z0 - 1; y <= gt.z1 + 1; ++y)
        for (int x = gt.x0 - 1; x <= gt.x1 + 1; ++x) {
          if (x < 0 || y < 0 || x >= W || y >= H) continue;
          if ((x < gt.x0 || x > gt.x1) && (y < gt.z0 || y > gt.z1)) continue;   // no diagonals
          if (L->zone[y][x] == k) touches = true;
        }
      if (!touches) continue;
      if (L->zones[k].exit_gate >= 0) {
        fail(err, errlen, "la zona %d ha più di un cancello di uscita: le zone vanno in fila", k + 1);
        return false;
      }
      if (L->nzones >= LV_MAX_ZONES) {
        fail(err, errlen, "troppe zone (al massimo %d)", LV_MAX_ZONES);
        return false;
      }
      const int nz = L->nzones;
      // The new zone is filled from a single cell beyond the gate; all the other cells beyond
      // the gate must be reached, otherwise the zone is split into separate pieces (monsters
      // could appear where the players cannot get to).
      int seeds[2 * (LV_MAX_W + LV_MAX_H)][2], ns = 0;
      for (int y = gt.z0 - 1; y <= gt.z1 + 1; ++y)
        for (int x = gt.x0 - 1; x <= gt.x1 + 1; ++x) {
          if (x < 0 || y < 0 || x >= W || y >= H) continue;
          if ((x < gt.x0 || x > gt.x1) && (y < gt.z0 || y > gt.z1)) continue;
          if (L->zone[y][x] >= 0 || !passable_for_zones(L->cell[y][x])) continue;
          if (ns < (int)(sizeof(seeds) / sizeof(seeds[0]))) {
            seeds[ns][0] = x;
            seeds[ns][1] = y;
            ns++;
          }
        }
      if (ns == 0) {
        fail(err, errlen, "il cancello vicino a riga %d, colonna %d non porta da nessuna parte", grid_line[gt.z0], gt.x0 + 1);
        return false;
      }
      L->zone[seeds[0][1]][seeds[0][0]] = (int8_t)nz;
      queue[0][0] = (int16_t)seeds[0][0];
      queue[0][1] = (int16_t)seeds[0][1];
      flood_zone(L, nz, queue, 1);
      for (int q = 1; q < ns; ++q)
        if (L->zone[seeds[q][1]][seeds[q][0]] != nz) {
          fail(err, errlen, "oltre il cancello vicino a riga %d, colonna %d la zona %d è divisa in parti separate",
               grid_line[gt.z0], gt.x0 + 1, nz + 1);
          return false;
        }
      gt.from_zone = k;
      L->zones[k].exit_gate = gi;
      L->zones[nz].entry_gate = gi;
      L->nzones++;
    }
  }
  for (int gi = 0; gi < L->ngates; ++gi)
    if (L->gates[gi].from_zone < 0) {
      fail(err, errlen, "il cancello vicino a riga %d, colonna %d non si raggiunge dalla partenza", grid_line[L->gates[gi].z0],
           L->gates[gi].x0 + 1);
      return false;
    }
  for (int k = 0; k < L->nzones; ++k) {
    if (L->boss == BOSS_NONE && !L->duel && (!zone_given[k] || L->zones[k].nwaves == 0)) {
      fail(err, errlen, "manca la riga \"zona %d: ...\" con i mostri della zona", k + 1);
      return false;
    }
  }
  if (L->boss != BOSS_NONE) {
    int bx, bz;
    if (!level_cell(L, L->boss_pos.x, L->boss_pos.z, &bx, &bz) || L->zone[bz][bx] != L->nzones - 1) {
      fail(err, errlen, "il boss (casella B) deve stare nell'ultima zona della mappa");
      return false;
    }
  }
  // (0.9) A boss that lives in the lava of its arena and comes out onto the shore near the heroes (BossDef::shore: the
  // dragon): where the arena has lava, every cell of it one stands on (cool ground) at most that far from a shore, a cell
  // of lava beside ground one walks on that is not lava nor acid (where it comes out). Otherwise whoever stood far from
  // it would never see it come out (a lake closed by walls, with the acid as its only shore: it stayed in the middle).
  if (L->boss != BOSS_NONE && BOSSES[L->boss].shore > 0.0f) {
    const int bzn = L->nzones - 1;
    static int16_t shores[LV_MAX_W * LV_MAX_H][2];
    static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    int ns = 0, lava = 0;
    for (int cz = 0; cz < H; ++cz)
      for (int cx = 0; cx < W; ++cx) {
        if (L->cell[cz][cx] != C_LAVA) continue;
        lava++;
        for (int k = 0; k < 4; ++k) {
          const int x = cx + D4[k][0], z = cz + D4[k][1];
          if (x < 0 || z < 0 || x >= W || z >= H || L->zone[z][x] != bzn || L->cell[z][x] == C_LAVA || L->cell[z][x] == C_ACID ||
              level_blocks(L, x, z, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT))
            continue;
          shores[ns][0] = (int16_t)cx;
          shores[ns][1] = (int16_t)cz;
          ns++;
          break;
        }
      }
    const float far = BOSSES[L->boss].shore;
    for (int cz = 0; cz < H && lava > 0; ++cz)
      for (int cx = 0; cx < W; ++cx) {
        if (L->zone[cz][cx] != bzn || level_blocks(L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT | BODY_HOT)) continue;
        bool near = false;
        for (int k = 0; k < ns && !near; ++k) {
          const float dx = (float)(shores[k][0] - cx), dz = (float)(shores[k][1] - cz);
          near = dx * dx + dz * dz <= far * far;
        }
        if (near) continue;
        fail(err, errlen, "riga %d, colonna %d: la riva del lago di lava (dove il boss esce) è a più di %.0f m: nell'arena il lago va in mezzo, "
             "con la riva vicina a ogni casella (l'acido non è una riva)", grid_line[cz], cx + 1, (double)far);
        return false;
      }
  }
  // (0.10) A boss that lands on the spires of its arena (BossDef::spires: the winged messenger): the groups of wall
  // standing free in the last zone (1 to 9 cells, at most 3 x 3; the rocks are not spires) with two cells of the arena all
  // round them, the first free ground of the zone, the second no wall (neither the rim of the arena nor another spire), at
  // least as many as it needs, or the arena is refused (maps/LEGGIMI.txt). Where it lands, and where it dives, are its own
  // rules: a spire with no room for its body at its foot it leaves alone (worlds/mercurio_messaggero.cpp).
  if (L->boss != BOSS_NONE && BOSSES[L->boss].spires > 0) {
    const int bzn = L->nzones - 1;
    static uint8_t seen[LV_MAX_H][LV_MAX_W];
    static int16_t q[LV_MAX_W * LV_MAX_H][2];
    static const int D4[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    memset(seen, 0, sizeof(seen));
    L->nspires = 0;
    for (int cz = 0; cz < H; ++cz)
      for (int cx = 0; cx < W; ++cx) {
        const uint8_t c = L->cell[cz][cx];
        if (seen[cz][cx] || c != C_WALL) continue;
        int qn = 0, qh = 0, x0 = cx, x1 = cx, z0 = cz, z1 = cz;
        seen[cz][cx] = 1;
        q[qn][0] = (int16_t)cx;
        q[qn][1] = (int16_t)cz;
        qn++;
        while (qh < qn) {
          const int x = q[qh][0], z = q[qh][1];
          qh++;
          for (int k = 0; k < 4; ++k) {
            const int nx = x + D4[k][0], nz = z + D4[k][1];
            if (nx < 0 || nz < 0 || nx >= W || nz >= H || seen[nz][nx] || L->cell[nz][nx] != C_WALL) continue;
            seen[nz][nx] = 1;
            q[qn][0] = (int16_t)nx;
            q[qn][1] = (int16_t)nz;
            qn++;
            if (nx < x0) x0 = nx;
            if (nx > x1) x1 = nx;
            if (nz < z0) z0 = nz;
            if (nz > z1) z1 = nz;
          }
        }
        if (qn > 9 || x1 - x0 > 2 || z1 - z0 > 2 || L->nspires >= LV_MAX_SPIRES) continue;
        bool free_round = true;
        for (int z = z0 - 2; z <= z1 + 2 && free_round; ++z)
          for (int x = x0 - 2; x <= x1 + 2 && free_round; ++x) {
            if (x >= x0 && x <= x1 && z >= z0 && z <= z1) continue;
            if (x < 0 || z < 0 || x >= W || z >= H) {
              free_round = false;
            } else if (x >= x0 - 1 && x <= x1 + 1 && z >= z0 - 1 && z <= z1 + 1) {   // (the first ring: free ground of the zone)
              free_round = L->zone[z][x] == bzn && !level_blocks(L, x, z, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT);
            } else {                                                                 // (the second: no wall)
              free_round = L->cell[z][x] != C_WALL && L->cell[z][x] != C_VOID && L->cell[z][x] != C_GATE;
            }
          }
        if (!free_round) continue;
        const Vec3 a = cell_center(L, x0, z0), b = cell_center(L, x1, z1);
        L->spire[L->nspires] = v3(0.5f * (a.x + b.x), 0.0f, 0.5f * (a.z + b.z));
        L->spire_r[L->nspires] = 0.5f * sqrtf((float)((x1 - x0 + 1) * (x1 - x0 + 1) + (z1 - z0 + 1) * (z1 - z0 + 1)));
        L->nspires++;
      }
    if (L->nspires < BOSSES[L->boss].spires) {
      fail(err, errlen, "l'arena ha %d guglie (gruppi di muro da 1 a 3 x 3 caselle, con due caselle d'arena tutto attorno): il boss "
           "ne vuole almeno %d", L->nspires, BOSSES[L->boss].spires);
      return false;
    }
  }
  // (0.11) A boss that hovers over the void in the middle of its arena (BossDef::ring: the Great Red Spot): the void all round
  // B within ring metres (nobody stands under its body), and the ring of islands round it: in each of the 8 directions from
  // B, ground of the arena one walks on within LV_RING_NEAR metres (from there everybody's shots reach it: Zolfo's flame too).
  if (L->boss != BOSS_NONE && BOSSES[L->boss].ring > 0.0f) {
    const float ring = BOSSES[L->boss].ring;
    const Vec3 b = L->boss_pos;
    for (int cz = 0; cz < H; ++cz)
      for (int cx = 0; cx < W; ++cx) {
        const Vec3 c = cell_center(L, cx, cz);
        if (L->cell[cz][cx] == C_PIT || (c.x - b.x) * (c.x - b.x) + (c.z - b.z) * (c.z - b.z) > ring * ring) continue;
        fail(err, errlen, "riga %d, colonna %d: nell'arena B va in mezzo al vuoto, con il vuoto O tutto attorno fino a %.1f m", grid_line[cz],
             cx + 1, (double)ring);
        return false;
      }
    static const char* const DIR[8] = { "nord", "nord-est", "est", "sud-est", "sud", "sud-ovest", "ovest", "nord-ovest" };
    constexpr float S = 0.70710678f;
    static constexpr float U[8][2] = { { 0.0f, -1.0f }, { S, -S }, { 1.0f, 0.0f }, { S, S }, { 0.0f, 1.0f }, { -S, S }, { -1.0f, 0.0f }, { -S, -S } };
    for (int d = 0; d < 8; ++d) {
      const float ux = U[d][0], uz = U[d][1];
      bool ground = false;
      for (float r = ring; r <= LV_RING_NEAR && !ground; r += 0.25f) {
        int cx, cz;
        ground = level_cell(L, b.x + ux * r, b.z + uz * r, &cx, &cz) && L->zone[cz][cx] == L->nzones - 1 &&
                 !level_blocks(L, cx, cz, 0.0f, LV_WALK_STEP, BODY_WALK | BODY_PIT);
      }
      if (!ground) {
        fail(err, errlen, "nell'arena serve l'anello di terra attorno al vuoto: a %s di B niente terreno entro %.0f m", DIR[d],
             (double)LV_RING_NEAR);
        return false;
      }
    }
  }
  for (int k = L->nzones; k < LV_MAX_ZONES; ++k)
    if (zone_given[k]) {
      fail(err, errlen, "c'è la riga \"zona %d\" ma la griglia ha solo %d zone", k + 1, L->nzones);
      return false;
    }
  // (0.6) Tasks and mini-boss: only where they make sense.
  for (int k = L->nzones; k < LV_MAX_ZONES; ++k)
    if (task_line[k]) {
      fail(err, errlen, "riga %d: c'è la riga \"compito %d\" ma la griglia ha solo %d zone", task_line[k], k + 1, L->nzones);
      return false;
    }
  if (L->boss != BOSS_NONE && task_line[L->nzones - 1]) {
    fail(err, errlen, "riga %d: nell'arena del boss l'ultima zona non può avere un compito", task_line[L->nzones - 1]);
    return false;
  }
  if (L->boss != BOSS_NONE && L->miniboss >= 0) {
    fail(err, errlen, "riga %d: il mini-boss non va nelle arene del boss", miniboss_line);
    return false;
  }
  // (0.6) Holding out needs somebody to hold out against: in an arena a zone may have no waves.
  for (int k = 0; k < L->nzones; ++k)
    if (L->zones[k].task == TASK_RESISTI && L->zones[k].nwaves == 0) {
      fail(err, errlen, "riga %d: compito resisti nella zona %d, che non ha mostri: serve la riga \"zona %d: ...\"", task_line[k], k + 1, k + 1);
      return false;
    }

  // Extent of the zones.
  for (int k = 0; k < L->nzones; ++k) {
    ZoneDef& zd = L->zones[k];
    zd.x0 = W; zd.z0 = H; zd.x1 = -1; zd.z1 = -1;
  }
  for (int cz = 0; cz < H; ++cz)
    for (int cx = 0; cx < W; ++cx) {
      const int k = L->zone[cz][cx];
      if (k < 0) continue;
      ZoneDef& zd = L->zones[k];
      if (cx < zd.x0) zd.x0 = cx;
      if (cx > zd.x1) zd.x1 = cx;
      if (cz < zd.z0) zd.z0 = cz;
      if (cz > zd.z1) zd.z1 = cz;
    }
  for (int k = 0; k < L->nzones; ++k) {
    ZoneDef& zd = L->zones[k];
    zd.wx0 = (float)zd.x0 - (float)W * 0.5f;
    zd.wx1 = (float)zd.x1 + 1.0f - (float)W * 0.5f;
    zd.wz0 = (float)zd.z0 - (float)H;
    zd.wz1 = (float)zd.z1 + 1.0f - (float)H;
  }
  for (int i = 0; i < L->ndyn; ++i) {
    const int k = L->zone[L->dyn[i].cz][L->dyn[i].cx];
    L->dyn[i].zone = (uint8_t)(k < 0 ? 0 : k);
  }
  // The capsule must be where one can get to and not next to a gate (it would block the way).
  if (L->capsule_dyn >= 0) {
    const DynCell& c = L->dyn[L->capsule_dyn];
    if (L->zone[c.cz][c.cx] < 0) {
      fail(err, errlen, "riga %d, colonna %d: la capsula p è fuori dalle zone raggiungibili", grid_line[c.cz], c.cx + 1);
      return false;
    }
    for (int z = c.cz - 1; z <= c.cz + 1; ++z)
      for (int x = c.cx - 1; x <= c.cx + 1; ++x)
        if (x >= 0 && z >= 0 && x < W && z < H && L->cell[z][x] == C_GATE) {
          fail(err, errlen, "riga %d, colonna %d: la capsula p non può stare accanto a un cancello", grid_line[c.cz], c.cx + 1);
          return false;
        }
  }
  if (!check_leaks(L, grid, grid_line, start_c[0], err, errlen)) return false;
  if (!check_tasks(L, grid, grid_line, err, errlen)) return false;
  if (!find_dens(L, grid_line, err, errlen)) return false;
  if (!find_drafts(L, grid_line, corr, ncorr, err, errlen)) return false;

  // --- items, spawns ---
  // Two passes: first talismans, bombs and monster spawns, then the power-ups in the 'x' crates
  // (0.5.4), which take the slots that are left (a crate outside the zones, or one too many, stays
  // empty).
  for (int pass = 0; pass < 2; ++pass)
  for (int i = 0; i < npend; ++i) {
    const Pending& pd = pend[i];
    const int k = L->zone[pd.cz][pd.cx];
    if ((pd.ch == 'x') != (pass == 1)) continue;
    if (pd.ch == 'x' && (k < 0 || L->nitems >= LV_MAX_ITEMS)) continue;
    if (k < 0) {
      fail(err, errlen, "riga %d, colonna %d: '%c' fuori dalle zone raggiungibili", grid_line[pd.cz], pd.cx + 1, pd.ch);
      return false;
    }
    if (pd.ch == 'm') {
      ZoneDef& zd = L->zones[k];
      if (zd.nspawn < LV_MAX_SPAWN) {
        zd.spawn[zd.nspawn][0] = pd.cx;
        zd.spawn[zd.nspawn][1] = pd.cz;
        zd.nspawn++;
      }
      continue;
    }
    if (L->nitems >= LV_MAX_ITEMS) {
      fail(err, errlen, "troppi talismani e bombe (al massimo %d)", LV_MAX_ITEMS);
      return false;
    }
    MapItem& it = L->items[L->nitems++];
    it.kind = pd.ch == 'b' ? IT_BOMB : (pd.ch == 'x' ? IT_POWER : IT_TALISMAN);
    it.zone = (uint8_t)k;
    it.cx = pd.cx;
    it.cz = pd.cz;
    it.crate = pd.ch == 'X' || pd.ch == 'x' ? L->dyn_at[pd.cz][pd.cx] : (int16_t)-1;
    it.y = pd.ch == 'Q' ? PLAT_H : 0.0f;
  }

  // Starts: zone 1 from cells 1-4 (the missing ones on the free cells nearest to start 1), the
  // other zones just inside the entry gate.
  static int16_t dist[LV_MAX_H][LV_MAX_W];
  {
    ZoneDef& z0 = L->zones[0];
    bool taken[LV_MAX_H][LV_MAX_W];
    memset(taken, 0, sizeof(taken));
    for (int i = 0; i < 4; ++i)
      if (have_start[i]) {
        z0.start[i] = cell_center(L, start_c[i][0], start_c[i][1]);
        taken[start_c[i][1]][start_c[i][0]] = true;
      }
    for (int it = 0; it < L->nitems; ++it) taken[L->items[it].cz][L->items[it].cx] = true;
    for (int y = 0; y < H; ++y)
      for (int x = 0; x < W; ++x) dist[y][x] = -1;
    int qh = 0;
    qn = 1;
    queue[0][0] = (int16_t)start_c[0][0];
    queue[0][1] = (int16_t)start_c[0][1];
    dist[start_c[0][1]][start_c[0][0]] = 0;
    for (int i = 1; i < 4; ++i) {
      if (have_start[i]) continue;
      bool found = false;
      while (qh < qn && !found) {
        const int x = queue[qh][0], y = queue[qh][1];
        qh++;
        if (!taken[y][x] && walkable_floor(L->cell[y][x]) && !pit_within(L, x, y, 1) && !L->draft_at[y][x]) {   // never next to the cenote, (0.11) nor on an updraft
          z0.start[i] = cell_center(L, x, y);
          taken[y][x] = true;
          found = true;
        }
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], ny = y + D[d][1];
          if (nx < 0 || ny < 0 || nx >= W || ny >= H || dist[ny][nx] >= 0 || L->zone[ny][nx] != 0) continue;
          dist[ny][nx] = (int16_t)(dist[y][x] + 1);
          queue[qn][0] = (int16_t)nx;
          queue[qn][1] = (int16_t)ny;
          qn++;
        }
      }
      if (!found) z0.start[i] = z0.start[0];
    }
  }
  for (int k = 1; k < L->nzones; ++k) {
    ZoneDef& zd = L->zones[k];
    const Gate& gt = L->gates[zd.entry_gate];
    for (int y = 0; y < H; ++y)
      for (int x = 0; x < W; ++x) dist[y][x] = -1;
    int qh = 0;
    qn = 0;
    for (int y = gt.z0; y <= gt.z1; ++y)
      for (int x = gt.x0; x <= gt.x1; ++x) {
        dist[y][x] = 0;
        queue[qn][0] = (int16_t)x;
        queue[qn][1] = (int16_t)y;
        qn++;
      }
    int got = 0;
    for (int layer = 2; layer < 12 && got < 4; ++layer) {
      // Free cells at distance "layer" from the gate, starting from the most central one.
      while (qh < qn) {
        const int x = queue[qh][0], y = queue[qh][1];
        if (dist[y][x] >= layer) break;
        qh++;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], ny = y + D[d][1];
          if (nx < 0 || ny < 0 || nx >= W || ny >= H || dist[ny][nx] >= 0) continue;
          if (L->zone[ny][nx] != k) continue;
          dist[ny][nx] = (int16_t)(dist[y][x] + 1);
          queue[qn][0] = (int16_t)nx;
          queue[qn][1] = (int16_t)ny;
          qn++;
        }
      }
      const float gcx = 0.5f * (float)(gt.x0 + gt.x1), gcz = 0.5f * (float)(gt.z0 + gt.z1);
      for (int pick = got; pick < 4; ++pick) {
        int bx = -1, by = -1;
        float bd = 1e30f;
        for (int q = 0; q < qn; ++q) {
          const int x = queue[q][0], y = queue[q][1];
          if (dist[y][x] != layer || !walkable_floor(L->cell[y][x]) || pit_within(L, x, y, 1) || L->draft_at[y][x]) continue;
          bool used = false;
          for (int u = 0; u < got; ++u) {
            const Vec3 c = cell_center(L, x, y);
            if (fabsf(zd.start[u].x - c.x) < 0.5f && fabsf(zd.start[u].z - c.z) < 0.5f) used = true;
          }
          bool item = false;
          for (int it = 0; it < L->nitems; ++it)
            if (L->items[it].cx == x && L->items[it].cz == y) item = true;
          if (used || item) continue;
          const float d = fabsf((float)x - gcx) + fabsf((float)y - gcz);
          if (d < bd) { bd = d; bx = x; by = y; }
        }
        if (bx < 0) break;
        zd.start[got++] = cell_center(L, bx, by);
      }
    }
    if (got == 0) {
      fail(err, errlen, "la zona %d non ha caselle libere vicino al cancello d'ingresso", k + 1);
      return false;
    }
    for (int i = got; i < 4; ++i) zd.start[i] = zd.start[i % got];
  }

  if (!check_task_starts(L, grid_line, err, errlen)) return false;

  // Missing spawns: free cells far from the zone's entrance.
  for (int k = 0; k < L->nzones; ++k) {
    ZoneDef& zd = L->zones[k];
    if (zd.nspawn > 0 || L->duel) continue;      // (0.15: no monsters in an arena of Contro)
    const Vec3 ref = zd.start[0];
    float far = 0.0f;
    for (int y = zd.z0; y <= zd.z1; ++y)
      for (int x = zd.x0; x <= zd.x1; ++x)
        if (L->zone[y][x] == k && walkable_floor(L->cell[y][x])) {
          const Vec3 c = cell_center(L, x, y);
          const float d = fabsf(c.x - ref.x) + fabsf(c.z - ref.z);
          if (d > far) far = d;
        }
    int cand = 0;
    for (int pass = 0; pass < 2; ++pass)
      for (int y = zd.z0; y <= zd.z1; ++y)
        for (int x = zd.x0; x <= zd.x1; ++x) {
          if (L->zone[y][x] != k || !walkable_floor(L->cell[y][x])) continue;
          const Vec3 c = cell_center(L, x, y);
          if (fabsf(c.x - ref.x) + fabsf(c.z - ref.z) < 0.55f * far) continue;
          if (pass == 0) { cand++; continue; }
          const int stride = cand / LV_MAX_SPAWN + 1;
          if ((x * 7 + y * 13) % stride != 0 || zd.nspawn >= LV_MAX_SPAWN) continue;
          zd.spawn[zd.nspawn][0] = (int16_t)x;
          zd.spawn[zd.nspawn][1] = (int16_t)y;
          zd.nspawn++;
        }
    if (zd.nspawn == 0) {
      zd.spawn[0][0] = (int16_t)(zd.x0 + zd.x1) / 2;
      zd.spawn[0][1] = (int16_t)zd.z0;
      zd.nspawn = 1;
    }
  }
  if (L->style < 0) L->style = style_default(L->world, L->boss != BOSS_NONE);   // without a "stile:" line
  if (!storm_given) {                                    // (0.8) without a "tempesta:" line, the style's storms
    L->storm_every = MAP_STYLES[L->style].storm_every;
    L->storm_len = MAP_STYLES[L->style].storm_len;
  }
  if (!flood_given) {                                    // (0.9) without a "piena:" line, the style's
    L->flood_every = MAP_STYLES[L->style].flood_every;
    L->flood_len = MAP_STYLES[L->style].flood_len;
  }
  if (!sun_given) {                                      // (0.10) without a "sole:" line, the style's
    L->sun_every = MAP_STYLES[L->style].sun_every;
    L->sun_len = MAP_STYLES[L->style].sun_len;
  }
  if (!tide_given) L->tide_every = MAP_STYLES[L->style].tide_every;      // (0.14) without a "marea:" line, the style's
  L->tide_held = L->boss != BOSS_NONE && BOSSES[L->boss].calls_tide;
  if (!gust_given) {                                     // (0.11) without a "raffica:" line, the style's
    L->gust_every = MAP_STYLES[L->style].gust_every;
    L->gust_len = MAP_STYLES[L->style].gust_len;
  }
  for (int gi = 0; gi < L->ngates; ++gi) {
    Gate& gt = L->gates[gi];
    gt.open = gt.vel = 0.0f;
    // From west to east or from north to south (a gate of a single cell: where the zones are).
    gt.horiz = gt.z0 == gt.z1 && (gt.x1 > gt.x0 || (gt.z0 > 0 && L->zone[gt.z0 - 1][gt.x0] >= 0) ||
                                  (gt.z1 + 1 < H && L->zone[gt.z1 + 1][gt.x0] >= 0));
    // Which way the leaves open: towards the zone that opens the gate (the cells along the gate,
    // on one side and on the other: the one from which from_zone is touched more often).
    int before = 0, after = 0;
    if (gt.horiz) {
      for (int x = gt.x0; x <= gt.x1; ++x) {
        before += gt.z0 > 0 && L->zone[gt.z0 - 1][x] == gt.from_zone;
        after += gt.z1 + 1 < H && L->zone[gt.z1 + 1][x] == gt.from_zone;
      }
      gt.mx = 0.0f;
      gt.mz = after >= before ? 1.0f : -1.0f;
    } else {
      for (int z = gt.z0; z <= gt.z1; ++z) {
        before += gt.x0 > 0 && L->zone[z][gt.x0 - 1] == gt.from_zone;
        after += gt.x1 + 1 < W && L->zone[z][gt.x1 + 1] == gt.from_zone;
      }
      gt.mz = 0.0f;
      gt.mx = after >= before ? 1.0f : -1.0f;
    }
    // How far each leaf opens: it stops before a wall, a tree, a boulder, a low wall, a block or
    // a crate in front of the gate (custom maps: in the stock ones there is room in front of the
    // gates).
    for (int side = 0; side < 2; ++side) {
      gt.stop[side] = 1.0f;
      for (int k = 1; k <= 30; ++k) {
        Vec3 h, d;
        float len;
        level_gate_leaf(L, gi, side, D_HALF_PI * (float)k / 30.0f, &h, &d, &len);
        const Vec3 n = v3(-d.z, 0.0f, d.x);
        bool hit = false;
        for (float r = 0.05f; r <= len && !hit; r += 0.1f)
          for (int w = -1; w <= 1 && !hit; w += 2) {
            const Vec3 q = h + d * r + n * ((float)w * GATE_LEAF_HALF);
            int cx, cz;
            if (!level_cell(L, q.x, q.z, &cx, &cz)) { hit = true; break; }
            const uint8_t c = L->cell[cz][cx];
            if (c == C_GATE) hit = L->gate_at[cz][cx] != gi;
            else hit = !free_ground(c) && c != C_WATER && c != C_PIT && c != C_DEN && !cell_hot(c);   // (0.9) over the lava too
          }
        if (hit) {
          gt.stop[side] = (float)(k - 1) / 30.0f;
          break;
        }
      }
    }
  }
  if (!check_slides(L, blk, nblk, err, errlen)) return false;   // (0.12) the blocks that slide
  // (0.14) The currents: none carries anybody into a hole (whoever leaves one stops at once).
  for (int z = 0; z < L->H && L->flow_cells > 0; ++z)
    for (int x = 0; x < L->W; ++x) {
      if (level_flow(L, x, z) == FLOW_NONE) continue;
      for (int dz = -FLOW_OFF; dz <= FLOW_OFF; ++dz)
        for (int dx = -FLOW_OFF; dx <= FLOW_OFF; ++dx) {
          const int cx = x + dx, cz = z + dz;
          if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H || (L->cell[cz][cx] != C_PIT && L->cell[cz][cx] != C_DEN)) continue;
          fail(err, errlen, "riga %d: la corrente alla colonna %d e' a meno di %d caselle da un buco", grid_line[z], x + 1, FLOW_OFF + 1);
          return false;
        }
    }
  // (0.13) The slick ice: nobody who lets the stick go on it slides into a hole (a slide ends within two metres).
  for (int z = 0; z < L->H && L->ice_cells > 0; ++z)
    for (int x = 0; x < L->W; ++x) {
      if (!level_ice(L, x, z)) continue;
      for (int dz = -ICE_OFF; dz <= ICE_OFF; ++dz)
        for (int dx = -ICE_OFF; dx <= ICE_OFF; ++dx) {
          const int cx = x + dx, cz = z + dz;
          if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H || (L->cell[cz][cx] != C_PIT && L->cell[cz][cx] != C_DEN)) continue;
          fail(err, errlen, "riga %d: il ghiaccio liscio 'i' alla colonna %d e' a meno di %d caselle da un buco", grid_line[z], x + 1, ICE_OFF + 1);
          return false;
        }
    }
  return check_miniboss(L, grid_line, err, errlen);
}

void level_reset_dynamic(Level* L, int z) {
  for (int i = 0; i < L->ndyn; ++i)
    if (z < 0 || L->dyn[i].zone == z) L->dyn[i].hp = dyn_hp_max(L->dyn[i]);   // the capsule too
  for (int i = 0; i < L->ngates; ++i)
    if (z < 0 || L->gates[i].from_zone >= z) L->gates[i].open = L->gates[i].vel = 0.0f;
  for (int i = 0; i < L->nslides; ++i) {                  // (0.12) the blocks at their first end, one after the other
    Slide& s = L->slide[i];
    if (z >= 0 && s.zone != z) continue;
    s.x = s.a.x;
    s.z = s.a.z;
    s.v = 0.0f;
    s.state = L->boss != BOSS_NONE ? SLIDE_HELD : SLIDE_REST;
    s.at = 0;
    s.t = -SLIDE_APART * (i % 4);
    s.stuck = 0;
    s.hit = 0;
  }
}

// From the end of the passage to the hinge: the leaf, even when open, stays clear of the pillar
// next to the gate (build_gate_frame in level_mesh.cpp), which changes with the style of the map
// (MapStyleDef::gate_hinge).
static float gate_hinge_in(const Level* L) { return MAP_STYLES[L->style >= 0 && L->style < NSTYLES ? L->style : 0].gate_hinge; }

void level_gate_leaf(const Level* L, int gi, int side, float theta, Vec3* hinge, Vec3* dir, float* len, Vec3* closed) {
  const Gate& gt = L->gates[gi];
  const Vec3 a = cell_center(L, gt.x0, gt.z0), b = cell_center(L, gt.x1, gt.z1);
  const bool horiz = gt.horiz;
  // Along the gate (from u0 to u1) and the two ends.
  const Vec3 eu = horiz ? v3(1, 0, 0) : v3(0, 0, 1);
  const float in = gate_hinge_in(L);
  const Vec3 h0 = horiz ? v3(a.x - 0.5f + in, 0, a.z) : v3(a.x, 0, a.z - 0.5f + in);
  const Vec3 h1 = horiz ? v3(b.x + 0.5f - in, 0, b.z) : v3(b.x, 0, b.z + 0.5f - in);
  const Vec3 c = side ? eu * -1.0f : eu;          // when closed: from the hinge towards the centre
  const Vec3 m = v3(gt.mx, 0.0f, gt.mz);
  *hinge = side ? h1 : h0;
  *dir = c * d_cos(theta) + m * d_sin(theta);
  *len = 0.5f * (horiz ? h1.x - h0.x : h1.z - h0.z) - 0.012f;   // a sliver of air in between
  if (closed) *closed = c;
}

Vec3 level_track_point(const Level* L, int z, float s, Vec3* dir) {
  const ZoneDef& zd = L->zones[z];
  if (dir) *dir = v3(0.0f, 0.0f, -1.0f);
  if (zd.ntrack <= 0) return v3(0.0f, 0.0f, 0.0f);
  if (zd.ntrack == 1) return cell_center(L, zd.track[0][0], zd.track[0][1]);
  const float len = (float)(zd.ntrack - 1);
  s = s < 0.0f ? 0.0f : (s > len ? len : s);
  int k = (int)s;
  if (k > zd.ntrack - 2) k = zd.ntrack - 2;
  const Vec3 a = cell_center(L, zd.track[k][0], zd.track[k][1]), b = cell_center(L, zd.track[k + 1][0], zd.track[k + 1][1]);
  if (dir) *dir = b - a;
  return a + (b - a) * (s - (float)k);
}

// --- collisions -------------------------------------------------------------

bool level_cell(const Level* L, float x, float z, int* cx, int* cz) {
  const float fx = x + (float)L->W * 0.5f, fz = z + (float)L->H;
  if (fx < 0.0f || fz < 0.0f) return false;
  const int ix = (int)fx, iz = (int)fz;
  if (ix >= L->W || iz >= L->H) return false;
  *cx = ix;
  *cz = iz;
  return true;
}

int level_type_at(const Level* L, float x, float z) {
  int cx, cz;
  return level_cell(L, x, z, &cx, &cz) ? (int)L->cell[cz][cx] : (int)C_VOID;
}

int level_zone_at(const Level* L, float x, float z) {
  int cx, cz;
  return level_cell(L, x, z, &cx, &cz) ? L->zone[cz][cx] : -1;
}

// --- (0.6) where a big walker passes ---

bool level_fits(const Level* L, int zone, float x, float z, float r, int body) {
  if (level_zone_at(L, x, z) != zone) return false;
  const float fx = x + (float)L->W * 0.5f, fz = z + (float)L->H;
  const int x0 = (int)floorf(fx - r), x1 = (int)floorf(fx + r), z0 = (int)floorf(fz - r), z1 = (int)floorf(fz + r);
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx) {
      if (!level_blocks(L, cx, cz, 0.0f, LV_WALK_STEP, body)) continue;
      const float qx = clampf(fx, (float)cx, (float)cx + 1.0f), qz = clampf(fz, (float)cz, (float)cz + 1.0f);
      const float dx = fx - qx, dz = fz - qz;
      if (dx * dx + dz * dz < r * r) return false;
    }
  return true;
}

int level_fit_at(const Level* L, float off, float x, float z) {
  const float fx = (x + (float)L->W * 0.5f) / FIT_CELL + (0.5f - off), fz = (z + (float)L->H) / FIT_CELL + (0.5f - off);
  if (fx < 0.0f || fz < 0.0f) return -1;
  const int cx = (int)fx, cz = (int)fz;
  if (cx >= L->W * 2 || cz >= L->H * 2) return -1;
  return cz * L->W * 2 + cx;
}

void level_fit_grid(const Level* L, int zone, float r, float off, uint8_t* grid, int body) {
  const int n = L->W * 2 * L->H * 2;
  for (int c = 0; c < n; ++c) {
    const Vec3 p = level_fit_node(L, c, off);
    grid[c] = level_fits(L, zone, p.x, p.z, r, body) ? 1 : 0;
  }
}

// Marks the nodes connected to `from` (which must be 1) and counts them.
static int fit_flood(const Level* L, uint8_t* grid, int from, uint8_t mark, uint16_t* queue) {
  static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
  const int bw = L->W * 2, bh = L->H * 2;
  int head = 0, n = 0;
  queue[n++] = (uint16_t)from;
  grid[from] = mark;
  while (head < n) {
    const int c = queue[head++], cx = c % bw, cz = c / bw;
    for (int j = 0; j < 8; ++j) {
      const int x = cx + DX[j], z = cz + DZ[j];
      if (x < 0 || z < 0 || x >= bw || z >= bh) continue;
      const int nb = z * bw + x;
      if (grid[nb] != 1) continue;
      if (j >= 4 && (!grid[cz * bw + x] || !grid[z * bw + cx])) continue;   // no cutting corners
      grid[nb] = mark;
      queue[n++] = (uint16_t)nb;
    }
  }
  return n;
}

int level_fit_part(const Level* L, uint8_t* grid, int from, uint16_t* queue) {
  const int total = L->W * 2 * L->H * 2;
  for (int c = 0; c < total; ++c)
    if (grid[c]) grid[c] = 1;                // a part marked before is forgotten
  if (from < 0) {
    int best = 0;
    for (int c = 0; c < total; ++c) {
      if (grid[c] != 1) continue;
      const int n = fit_flood(L, grid, c, 3, queue);
      if (n > best) { best = n; from = c; }
    }
    for (int c = 0; c < total; ++c)
      if (grid[c] == 3) grid[c] = 1;
  }
  if (from < 0 || from >= total || grid[from] != 1) return 0;
  return fit_flood(L, grid, from, 2, queue);
}

bool level_fit_near(const Level* L, const uint8_t* grid, float off, float x, float z, float reach) {
  const int bw = L->W * 2, bh = L->H * 2;
  const int cx = (int)floorf((x + (float)L->W * 0.5f) / FIT_CELL), cz = (int)floorf((z + (float)L->H) / FIT_CELL);
  const int k = (int)(reach / FIT_CELL) + 1;
  for (int nz = cz - k; nz <= cz + k; ++nz)
    for (int nx = cx - k; nx <= cx + k; ++nx) {
      if (nx < 0 || nz < 0 || nx >= bw || nz >= bh || grid[nz * bw + nx] != 2) continue;
      const Vec3 p = level_fit_node(L, nz * bw + nx, off);
      const float dx = p.x - x, dz = p.z - z;
      if (dx * dx + dz * dz <= reach * reach) return true;
    }
  return false;
}

float level_miniboss_r(int type) { return MONS[type].r * ELITE_SCALE; }

// The passage opens when the leaves are almost fully open and closes as soon as they start to
// close (0.5.4: they close starting slowly, and in the first frames whoever went back could be
// left on the other side).
static inline bool gate_closed(const Level* L, int cx, int cz) {
  const int gi = L->gate_at[cz][cx];
  return gi < 0 || L->gates[gi].open < 0.95f || L->gates[gi].vel < 0.0f;
}
static inline bool crate_whole(const Level* L, int cx, int cz) {
  const int d = L->dyn_at[cz][cx];
  return d >= 0 && L->dyn[d].hp > 0.0f;
}

float level_walk_top(const Level* L, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return BLOCK_ALL;
  switch (L->cell[cz][cx]) {
    // Water cannot be crossed even by jumping (0.5.1: before, it reached 0.5 m and whoever jumped
    // ended up in it, and from there the pushes made them come out on the other side of walls).
    case C_VOID: case C_WALL: case C_TREE: case C_ROCK: case C_WATER: case C_DEN: return BLOCK_ALL;   // (0.7) the dens like the water
    case C_GATE: return gate_closed(L, cx, cz) ? BLOCK_ALL : 0.0f;
    case C_LOW: return LOW_H;
    case C_CRATE: return CRATE_H;
    case C_BREAK: return crate_whole(L, cx, cz) ? CRATE_H : 0.0f;
    case C_TARGET: return crate_whole(L, cx, cz) ? BLOCK_ALL : 0.0f;   // (0.6) standing: like a wall; down: rubble to walk on
    case C_TRAMP: return TRAMP_H;
    case C_PLATFORM: return PLAT_H;
    default: return 0.0f;       // the cenote too: one walks onto it... and falls in (player.cpp)
  }
}

float level_stand_top(const Level* L, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return BLOCK_ALL;
  const uint8_t c = L->cell[cz][cx];
  if (c == C_WATER || c == C_LOW || c == C_DEN) return 0.0f;
  return level_walk_top(L, cx, cz);
}

float level_shot_top(const Level* L, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return BLOCK_ALL;
  switch (L->cell[cz][cx]) {
    case C_VOID: return BLOCK_ALL;
    case C_WALL: return 2.2f;
    case C_TREE: return 4.0f;
    case C_ROCK: return 1.1f;
    case C_GATE: return gate_closed(L, cx, cz) ? 2.2f : 0.0f;
    case C_CRATE: return CRATE_H;
    case C_BREAK: return crate_whole(L, cx, cz) ? CRATE_H : 0.0f;
    case C_TARGET: return crate_whole(L, cx, cz) ? 2.2f : 0.0f;
    case C_PLATFORM: return PLAT_H;
    default: return 0.0f;
  }
}

float level_solid_top(const Level* L, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return 0.0f;
  switch (L->cell[cz][cx]) {
    case C_WALL: return WALL_H;
    case C_TREE: return TREE_H;
    case C_ROCK: return 1.1f;
    case C_GATE: return gate_closed(L, cx, cz) ? GATE_H : 0.0f;
    case C_LOW: return LOW_H;
    case C_CRATE: return CRATE_H;
    case C_BREAK: return crate_whole(L, cx, cz) ? CRATE_H : 0.0f;
    case C_TARGET: return crate_whole(L, cx, cz) ? TARGET_H : 0.0f;
    case C_PLATFORM: return PLAT_H;
    case C_TRAMP: return TRAMP_H;
    case C_WATER: return WATER_Y;
    default: return 0.0f;
  }
}

// --- (0.12) the blocks that slide: boxes that stand where they are now ---

// Squared distance on the ground between (x, z) and the block at (sx, sz).
static inline float slide_d2(float sx, float sz, float x, float z) {
  const float dx = fmaxf(fabsf(x - sx) - SLIDE_HALF, 0.0f), dz = fmaxf(fabsf(z - sz) - SLIDE_HALF, 0.0f);
  return dx * dx + dz * dz;
}

// Do the blocks stop this body (as the crates: whoever walks with the feet lower than a step from their top)?
static inline bool slides_block(const Level* L, float feet, float step, int body) {
  return L->nslides > 0 && !(body & BODY_FLY) && SLIDE_H > feet + step;
}

int level_slide_at(const Level* L, float x, float z, float r) {
  for (int k = 0; k < L->nslides; ++k)
    if (slide_d2(L->slide[k].x, L->slide[k].z, x, z) <= r * r) return k;
  return -1;
}

int level_slide_way(const Level* L, float x, float z, float r) {
  for (int k = 0; k < L->nslides; ++k) {
    const Slide& s = L->slide[k];
    const float sx = clampf(x, fminf(s.a.x, s.b.x), fmaxf(s.a.x, s.b.x)), sz = clampf(z, fminf(s.a.z, s.b.z), fmaxf(s.a.z, s.b.z));
    if (slide_d2(sx, sz, x, z) <= r * r) return k;
  }
  return -1;
}

float level_top_at(const Level* L, float x, float z) {
  int cx, cz;
  float top = level_cell(L, x, z, &cx, &cz) ? level_solid_top(L, cx, cz) : 0.0f;
  if (L->nslides > 0 && top < SLIDE_H && level_slide_at(L, x, z, 0.0f) >= 0) top = SLIDE_H;
  return top;
}

// The segment from a to b against a block: does it enter its box (its top as a straight shot sees it), and where (0..1)?
static bool slide_trace(const Slide& s, Vec3 a, Vec3 b, float top, float* t_hit) {
  const float d[2] = { b.x - a.x, b.z - a.z }, o[2] = { a.x - s.x, a.z - s.z };
  float t0 = 0.0f, t1 = 1.0f;
  for (int k = 0; k < 2; ++k) {
    if (fabsf(d[k]) < 1e-9f) {
      if (fabsf(o[k]) > SLIDE_HALF) return false;
      continue;
    }
    float ta = (-SLIDE_HALF - o[k]) / d[k], tb = (SLIDE_HALF - o[k]) / d[k];
    if (ta > tb) {
      const float c = ta;
      ta = tb;
      tb = c;
    }
    t0 = fmaxf(t0, ta);
    t1 = fminf(t1, tb);
    if (t0 > t1) return false;
  }
  const float dy = b.y - a.y, y0 = a.y + dy * t0, y1 = a.y + dy * t1;
  if (fminf(y0, y1) >= top) return false;
  *t_hit = y0 >= top && y1 < top && y0 != y1 ? t0 + (t1 - t0) * (y0 - top) / (y0 - y1) : t0;
  return true;
}

float level_ground(const Level* L, float x, float z, float feet, float step) {
  const float fx = x + (float)L->W * 0.5f, fz = z + (float)L->H;
  const float k = 0.12f;
  const int x0 = (int)floorf(fx - k), x1 = (int)floorf(fx + k), z0 = (int)floorf(fz - k), z1 = (int)floorf(fz + k);
  float g = 0.0f;
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx) {
      const float t = level_stand_top(L, cx, cz);
      if (t <= feet + step + 0.001f && t > g) g = t;
    }
  if (L->nslides > 0 && g < SLIDE_H && SLIDE_H <= feet + step + 0.001f && level_slide_at(L, x, z, k) >= 0) g = SLIDE_H;
  return g;
}

bool level_blocks(const Level* L, int cx, int cz, float feet, float step, int body) {
  const bool in = cx >= 0 && cz >= 0 && cx < L->W && cz < L->H;
  const int c = in ? (int)L->cell[cz][cx] : (int)C_VOID;
  if (body & BODY_FLY) {
    if (c == C_WATER || c == C_PIT || c == C_DEN) return false;   // flyers go over the water, the cenote and (0.7) the dens
    return level_walk_top(L, cx, cz) >= FLY_H;
  }
  if ((body & BODY_HOT) && cell_hot(c)) return true;              // (0.9) who keeps away from the lava, the acid and the crust
  if (c == C_PIT) return (body & BODY_PIT) != 0;
  return level_walk_top(L, cx, cz) > feet + step;
}

// Cells touched by the circle (x, z, r): the grid goes from (0, 0) to (W, H) in (fx, fz).
static inline void circle_cells(const Level* L, float x, float z, float r, int* x0, int* z0, int* x1, int* z1) {
  const float fx = x + (float)L->W * 0.5f, fz = z + (float)L->H;
  *x0 = (int)floorf(fx - r);
  *x1 = (int)floorf(fx + r);
  *z0 = (int)floorf(fz - r);
  *z1 = (int)floorf(fz + r);
}

// Squared distance between the grid point (px, pz) and the cell (cx, cz).
static inline float cell_d2(float px, float pz, int cx, int cz) {
  const float qx = clampf(px, (float)cx, (float)cx + 1.0f), qz = clampf(pz, (float)cz, (float)cz + 1.0f);
  return (px - qx) * (px - qx) + (pz - qz) * (pz - qz);
}

void level_push_out(const Level* L, float* x, float* z, float feet, float r, float step, int body) {
  const float ox = (float)L->W * 0.5f, oz = (float)L->H;
  for (int pass = 0; pass < 3; ++pass) {
    int x0, z0, x1, z1;
    circle_cells(L, *x, *z, r, &x0, &z0, &x1, &z1);
    bool moved = false;
    for (int cz = z0; cz <= z1; ++cz)
      for (int cx = x0; cx <= x1; ++cx) {
        if (!level_blocks(L, cx, cz, feet, step, body)) continue;
        const float px = *x + ox, pz = *z + oz;
        const float qx = clampf(px, (float)cx, (float)cx + 1.0f), qz = clampf(pz, (float)cz, (float)cz + 1.0f);
        const float dx = px - qx, dz = pz - qz, d2 = dx * dx + dz * dz;
        if (d2 >= r * r) continue;
        if (d2 > 1e-10f) {
          const float d = sqrtf(d2), k = (r - d) / d;
          *x += dx * k;
          *z += dz * k;
        } else {
          // Centre inside the cell: it exits from the nearest side that faces a free cell. If
          // there is none it stays where it is: never inside another cell that stops it (up to
          // 0.5 it exited from the nearest side anyway, even into a wall, and then out the other
          // side).
          const float side[4] = { px - (float)cx, (float)cx + 1.0f - px, pz - (float)cz, (float)cz + 1.0f - pz };
          const int nb[4][2] = { { cx - 1, cz }, { cx + 1, cz }, { cx, cz - 1 }, { cx, cz + 1 } };
          int best = -1;
          for (int k = 0; k < 4; ++k) {
            if (level_blocks(L, nb[k][0], nb[k][1], feet, step, body)) continue;
            if (best < 0 || side[k] < side[best]) best = k;
          }
          if (best < 0) continue;
          if (best == 0) *x = (float)cx - r - ox;
          else if (best == 1) *x = (float)cx + 1.0f + r - ox;
          else if (best == 2) *z = (float)cz - r - oz;
          else *z = (float)cz + 1.0f + r - oz;
        }
        moved = true;
      }
    if (slides_block(L, feet, step, body))               // (0.12) and out of the blocks that slide
      for (int k = 0; k < L->nslides; ++k) {
        const Slide& s = L->slide[k];
        const float d2 = slide_d2(s.x, s.z, *x, *z);
        if (d2 >= r * r) continue;
        const float dx = *x - s.x, dz = *z - s.z;
        if (d2 > 1e-10f) {
          const float qx = clampf(dx, -SLIDE_HALF, SLIDE_HALF), qz = clampf(dz, -SLIDE_HALF, SLIDE_HALF), d = sqrtf(d2), out = (r - d) / d;
          *x += (dx - qx) * out;
          *z += (dz - qz) * out;
        } else {
          // Its middle inside: out from the nearest side where the ground beside the block is free (none: it stays where it is).
          const float side[4] = { dx + SLIDE_HALF, SLIDE_HALF - dx, dz + SLIDE_HALF, SLIDE_HALF - dz };
          const float e = SLIDE_HALF + r;
          const float to[4][2] = { { s.x - e, *z }, { s.x + e, *z }, { *x, s.z - e }, { *x, s.z + e } };
          int best = -1;
          for (int q = 0; q < 4; ++q) {
            int cx, cz;
            if (!level_cell(L, to[q][0], to[q][1], &cx, &cz) || level_blocks(L, cx, cz, feet, step, body)) continue;
            if (best < 0 || side[q] < side[best]) best = q;
          }
          if (best < 0) continue;
          *x = to[best][0];
          *z = to[best][1];
        }
        moved = true;
      }
    if (!moved) break;
  }
}

bool level_body_ok(const Level* L, float x, float z, float feet, float r, float step, int body) {
  const float px = x + (float)L->W * 0.5f, pz = z + (float)L->H;
  int x0, z0, x1, z1;
  circle_cells(L, x, z, r, &x0, &z0, &x1, &z1);
  // a hair's breadth of tolerance: whoever has just been pushed out is right on the edge
  const float r2 = (r - 0.002f) * (r - 0.002f);
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx)
      if (level_blocks(L, cx, cz, feet, step, body) && cell_d2(px, pz, cx, cz) < r2) return false;
  if (slides_block(L, feet, step, body))
    for (int k = 0; k < L->nslides; ++k)
      if (slide_d2(L->slide[k].x, L->slide[k].z, x, z) < r2) return false;
  return true;
}

bool level_body_guard(const Level* L, float ox, float oz, float* x, float* z, float feet, float r, float step, int body) {
  if (level_body_ok(L, *x, *z, feet, r, step, body)) return true;
  if (level_body_ok(L, *x, oz, feet, r, step, body)) { *z = oz; return false; }
  if (level_body_ok(L, ox, *z, feet, r, step, body)) { *x = ox; return false; }
  *x = ox;
  *z = oz;
  return false;
}

int level_draft_at(const Level* L, float x, float z) {
  int cx, cz;
  if (!level_cell(L, x, z, &cx, &cz)) return -1;
  return (int)L->draft_at[cz][cx] - 1;
}

bool level_pit_at(const Level* L, float x, float z) {
  int cx, cz;
  return level_cell(L, x, z, &cx, &cz) && L->cell[cz][cx] == C_PIT;
}

int level_den_at(const Level* L, float x, float z) {
  int cx, cz;
  if (!level_cell(L, x, z, &cx, &cz) || L->cell[cz][cx] != C_DEN) return -1;
  // The den whose centre is nearest (the dens are small and apart: it is the one of this cell).
  int best = -1;
  float bd = 1e30f;
  for (int d = 0; d < L->ndens; ++d) {
    const float dx = L->dens[d].c.x - x, dz = L->dens[d].c.z - z, dd = dx * dx + dz * dz;
    if (dd < bd) { bd = dd; best = d; }
  }
  return best;
}

bool level_pit_near(const Level* L, float x, float z, float r) {
  const float px = x + (float)L->W * 0.5f, pz = z + (float)L->H;
  int x0, z0, x1, z1;
  circle_cells(L, x, z, r, &x0, &z0, &x1, &z1);
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx)
      if (cx >= 0 && cz >= 0 && cx < L->W && cz < L->H && L->cell[cz][cx] == C_PIT && cell_d2(px, pz, cx, cz) < r * r) return true;
  return false;
}

// Traversal of the cells along the segment (Amanatides-Woo). For every cell it calls
// visit(cx, cz, t_entry, t_exit); it stops when visit returns true.
template <class F> static bool walk_cells(const Level* L, Vec3 a, Vec3 b, F visit) {
  const float ax = a.x + (float)L->W * 0.5f, az = a.z + (float)L->H;
  const float dx = b.x - a.x, dz = b.z - a.z;
  int cx = (int)floorf(ax), cz = (int)floorf(az);
  const int sx = dx > 0.0f ? 1 : -1, sz = dz > 0.0f ? 1 : -1;
  const float inf = 1e30f;
  const float tdx = dx != 0.0f ? fabsf(1.0f / dx) : inf, tdz = dz != 0.0f ? fabsf(1.0f / dz) : inf;
  float tmx = dx != 0.0f ? ((sx > 0 ? (float)(cx + 1) - ax : ax - (float)cx) * tdx) : inf;
  float tmz = dz != 0.0f ? ((sz > 0 ? (float)(cz + 1) - az : az - (float)cz) * tdz) : inf;
  float t = 0.0f;
  for (int guard = 0; guard < 4 * (LV_MAX_W + LV_MAX_H); ++guard) {
    const float tn = fminf(fminf(tmx, tmz), 1.0f);
    if (visit(cx, cz, t, tn)) return true;
    if (tn >= 1.0f) return false;
    t = tn;
    if (tmx < tmz) { cx += sx; tmx += tdx; }
    else { cz += sz; tmz += tdz; }
  }
  return false;
}

bool level_trace(const Level* L, Vec3 a, Vec3 b, float* t_hit, int* hcx, int* hcz) {
  const float dy = b.y - a.y;
  const bool hit = walk_cells(L, a, b, [&](int cx, int cz, float t0, float t1) {
    const float top = level_shot_top(L, cx, cz);
    if (top <= 0.0f) return false;
    const float y0 = a.y + dy * t0, y1 = a.y + dy * t1;
    if (fminf(y0, y1) >= top) return false;
    // It enters the obstacle where the height drops below the top (or at once, if already below).
    float th = t0;
    if (y0 >= top && y1 < top && y0 != y1) th = t0 + (t1 - t0) * (y0 - top) / (y0 - y1);
    *t_hit = th;
    *hcx = cx;
    *hcz = cz;
    return true;
  });
  // (0.12) A block that slides, if it comes before what the cells stop: the cell is the one of the ground under its edge.
  bool block = false;
  for (int k = 0; k < L->nslides; ++k) {
    float t;
    if (!slide_trace(L->slide[k], a, b, SLIDE_H, &t) || ((hit || block) && t >= *t_hit)) continue;
    int cx, cz;
    if (!level_cell(L, a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, &cx, &cz)) continue;
    *t_hit = t;
    *hcx = cx;
    *hcz = cz;
    block = true;
  }
  return hit || block;
}

bool level_walk_blocked(const Level* L, Vec3 a, Vec3 b, bool flying, int extra) {
  const int body = flying ? BODY_FLY : BODY_WALK | BODY_PIT | extra;
  if (slides_block(L, 0.0f, 0.36f, body))                 // (0.12) the blocks that slide, where they are now
    for (int k = 0; k < L->nslides; ++k) {
      float t;
      if (slide_trace(L->slide[k], v3(a.x, 0.0f, a.z), v3(b.x, 0.0f, b.z), SLIDE_H, &t)) return true;
    }
  return walk_cells(L, a, b, [&](int cx, int cz, float, float) { return level_blocks(L, cx, cz, 0.0f, 0.36f, body); });
}

// (0.8) Mars: the sand storms, a common mechanic (docs/pianeti/marte.md). On the maps with storms
// (Level::storm_every > 0: the "tempesta:" line of the map, or the default of its style) one storm every
// storm_every seconds, +-5 (the first one of a map, or of a zone played again, after half of it):
//  - STORM_WARN, 3 seconds: "ARRIVA LA TEMPESTA!", the arrow on the edge of the screen that shows where
//    the wind will come from (the view), the sky turning orange. If another big message is on the screen
//    then (a mini-boss arriving, a life lost, a task, a zone cleared...), the whole storm waits until it
//    is over and STORM_MSG_GAP frames more: neither message hides the other;
//  - STORM_WIND, storm_len seconds: the wind pushes whoever walks at STORM_PUSH m/s where it blows
//    (heroes in player.cpp, monsters in mon::move: always through their normal movement, so never into a
//    wall or a den; the heroes into a ravine yes, the walkers among the monsters avoid them), except in
//    the lee of a windbreak; the monsters see the heroes only within STORM_SIGHT (mon::pick_target) and
//    the heroes the monsters likewise (monster_drawn: the view).
// The lee: the cells up to STORM_LEE cells downwind of whatever is at least 1 m high (walls, rocks, trees,
// blocks, closed gates, standing targets and crates), worked out when the wind starts and kept until it
// stops (a crate broken meanwhile still shelters until the next storm). (0.10) The same rule for any direction and
// depth is lee_cells (game_int.h): the shade of the sun of Mercury is its lee (sun.cpp).
// Everything is game state (Game::storm*), in the hash; on the maps without storms nothing here moves,
// costs a number of the generator or changes the hash: the Earth and the Moon stay as they were.
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <string.h>

namespace {

const int STORM_JITTER = 5;            // seconds, either way, around Level::storm_every
const int STORM_GUST_EVERY = 100;      // frames between two gusts (the sound)
const int STORM_MSG_GAP = 20;          // frames between the end of another big message and the storm's announcement

bool has_storms(const Game& g) { return g.L.storm_every > 0 && g.L.storm_len > 0; }

// Frames to the next announcement, from now: storm_every seconds +-STORM_JITTER (one number of the game's
// generator, in a statement of its own); the first one of a map after half of it. Never before the
// current storm is over and a few seconds of calm.
int storm_wait(Game& g, bool first) {
  const uint32_t r = rng_next(g) % (uint32_t)(2 * STORM_JITTER + 1);
  int secs = (first ? g.L.storm_every / 2 : g.L.storm_every) - STORM_JITTER + (int)r;
  const int least = first ? 10 : STORM_WARN_FRAMES / 60 + g.L.storm_len + 5;
  if (secs < least) secs = least;
  return secs * 60;
}

// A direction on the ground as one of the 8 steps of the grid (the yaw is a multiple of 45 degrees).
void yaw_step(float yaw, int* dx, int* dz) {
  static const int STEP[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };
  int k = (int)floorf(yaw / (D_PI * 0.25f) + 0.5f);
  k = ((k % 8) + 8) % 8;
  *dx = STEP[k][0];
  *dz = STEP[k][1];
}

// Does the cell stop the wind (and, 0.10, the light of the sun)? Whatever stands at least 1 m high (a block 'c' is 1 m).
bool windbreak(const Level* L, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return false;
  return level_solid_top(L, cx, cz) >= CRATE_H - 0.01f;
}

// The cells in the lee of a windbreak, for the wind that starts now.
void lee_build(Game& g) {
  int dx, dz;
  yaw_step(g.storm_yaw, &dx, &dz);
  const int n = lee_cells(&g.L, g.storm_yaw, STORM_LEE, g.storm_lee);
  plat_log("tempesta: il vento soffia verso %d,%d per %d secondi, %d caselle al riparo (fotogramma %u)", dx, dz, g.L.storm_len, n, g.tick);
}

void announce(Game& g) {
  g.storm = STORM_WARN;
  g.storm_t = 0;
  const uint32_t k = rng_next(g) % 8u;                  // where it will blow: one of the 8 directions
  g.storm_yaw = (float)k * (D_PI * 0.25f);
  g.storm_next = storm_wait(g, false);
  show_msg(g, tr("ARRIVA LA TEMPESTA!"), tr("il vento spinge: al riparo dietro i muri"), 0xFFB060, 2, 170);
  ev_sound_ui(g, SND_STORM_COME);
  plat_log("tempesta: annunciata (mappa %d, zona %d, fotogramma %u)", g.map_idx + 1, g.zone + 1, g.tick);
}

}  // namespace

int lee_cells(const Level* L, float yaw, int depth, uint8_t out[LV_MAX_H][(LV_MAX_W + 7) / 8]) {
  memset(out, 0, sizeof(uint8_t) * LV_MAX_H * ((LV_MAX_W + 7) / 8));
  int dx, dz;
  yaw_step(yaw, &dx, &dz);
  int n = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (windbreak(L, cx, cz)) continue;
      bool lee = false;
      for (int s = 1; s <= depth && !lee; ++s) lee = windbreak(L, cx - dx * s, cz - dz * s);
      if (!lee) continue;
      out[cz][cx >> 3] |= (uint8_t)(1u << (cx & 7));
      n++;
    }
  return n;
}

void storm_reset(Game& g) {
  g.storm = STORM_NONE;
  g.storm_t = g.storm_next = 0;
  g.storm_yaw = 0.0f;
  memset(g.storm_lee, 0, sizeof(g.storm_lee));
}

void storm_start(Game& g) {
  storm_reset(g);
  if (has_storms(g)) g.storm_next = storm_wait(g, true);
}

void storm_update(Game& g) {
  if (!has_storms(g)) return;
  if (g.phase == PH_MAP_DONE) {           // the map is won: the storm dies down and no other comes
    if (g.storm != STORM_NONE) {
      g.storm = STORM_NONE;
      g.storm_t = 0;
    }
    return;
  }
  g.storm_t++;
  if (g.storm == STORM_WARN && g.storm_t >= STORM_WARN_FRAMES) {
    g.storm = STORM_WIND;
    g.storm_t = 0;
    lee_build(g);
  } else if (g.storm == STORM_WIND) {
    if (g.storm_t % STORM_GUST_EVERY == 1) ev_sound_ui(g, SND_STORM_GUST);
    if (g.storm_t >= g.L.storm_len * 60) {
      g.storm = STORM_NONE;
      g.storm_t = 0;
      plat_log("tempesta: finita (fotogramma %u)", g.tick);
    }
  }
  if (g.storm_next > 0 && --g.storm_next == 0) {
    if (g.storm != STORM_NONE) {
      g.storm_next = 60;                    // (it does not happen: the wait is longer than a storm)
    } else if (g.msg_t > 0) {               // another big message on the screen: the announcement after it
      g.storm_next = g.msg_t + STORM_MSG_GAP;
      plat_log("tempesta: l'annuncio aspetta la fine del messaggio grande sullo schermo (%d fotogrammi, fotogramma %u)", g.storm_next,
               g.tick);
    } else {
      announce(g);
    }
  }
}

Vec3 storm_dir(const Game& g) { return dir_yaw(g.storm_yaw); }

bool storm_lee_at(const Game& g, float x, float z) {
  int cx, cz;
  if (!level_cell(&g.L, x, z, &cx, &cz)) return false;
  return ((g.storm_lee[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}

bool storm_push(const Game& g, Vec3 p, float* wx, float* wz) {
  if (!storm_on(g) || storm_lee_at(g, p.x, p.z)) return false;
  const Vec3 d = storm_dir(g);
  *wx = d.x * STORM_PUSH;
  *wz = d.z * STORM_PUSH;
  return true;
}

// --- (0.11) Jupiter: the gusts -------------------------------------------------------------------------------------
// The sand storm above made short and strong, without the sand and with its own state (Game::gust*: the storms of Mars
// do not change): on the maps with gusts (Level::gust_every > 0: the "raffica:" line of the map, or the default of its
// style) one every gust_every seconds, +-5 (the first one of a map, or of a zone played again, after half of it):
//  - GUST_WARN, 2 seconds: "ARRIVA UNA RAFFICA!" (small line "al riparo!"), the arrows on the edge of the screen that show
//    where the wind will push, the lee drawn on the ground (the view). The lee is worked out now, as the shade of the sun
//    of Mercury, and kept until the wind stops (a crate broken meanwhile still shelters): what the view draws is what
//    shelters. Its big message keeps its place as the lava's and the sun's (Game::msg_hold): another big message that
//    comes meanwhile waits for its end, and if one is on the screen when it is due, the announcement waits for its end;
//  - GUST_BLOW, gust_len seconds: the wind pushes the heroes out of the lee GUST_PUSH_K times as fast as they run
//    (player.cpp: against it they still advance, slowly; it carries whoever lets it towards the void, which is a fall);
//    never Nembo, nor whoever flies an updraft, a leap or a throw. It carries the flyers that go with it (the jellyfish:
//    MonDef::windborne) at GUST_CARRY m/s, never out over the void, and leaves the walkers, the mini-bosses and the boss
//    alone (mon::move).
// The boss calls a gust when it wants (gust_call), also where the map says no: announced as the others; asked while one
// is announced or blowing, that one lasts as long as asked from then on. With the map won, or its boss just beaten
// (boss_waits), the wind drops and no other comes. Everything is game state (Game::gust*), in the hash only when it is not
// zero; on the maps without gusts nothing here moves, costs a number of the generator or changes the hash: the Earth, the
// Moon, Mars, Venus and Mercury stay as they were.
namespace {

const int GUST_JITTER = 5;             // seconds, either way, around Level::gust_every
const int GUST_MSG_T = 140;            // frames of the big message of the announcement (its 2 seconds, and a moment of the wind)
const int GUST_MSG_GAP = 20;           // frames between the end of another big message and the announcement (and back)
const int GUST_BLOW_EVERY = 30;        // frames between two requests of the sound of the wind (one voice that keeps going)

bool has_gusts(const Game& g) { return g.L.gust_every > 0 && g.L.gust_len > 0; }

// Frames to the next announcement, from now: gust_every seconds +-GUST_JITTER (one number of the game's generator, in a
// statement of its own); the first one of a map after half of it. Never before the current gust is over and a few
// seconds of calm.
int gust_wait(Game& g, bool first) {
  const uint32_t r = rng_next(g) % (uint32_t)(2 * GUST_JITTER + 1);
  int secs = (first ? g.L.gust_every / 2 : g.L.gust_every) - GUST_JITTER + (int)r;
  const int least = first ? 8 : GUST_WARN_FRAMES / 60 + g.L.gust_len + 5;
  if (secs < least) secs = least;
  return secs * 60;
}

void gust_announce(Game& g) {
  g.gust = GUST_WARN;
  g.gust_t = 0;
  const uint32_t k = rng_next(g) % 8u;                    // where it will push: one of the 8 directions
  g.gust_yaw = (float)k * (D_PI * 0.25f);
  if (g.gust_len <= 0) g.gust_len = g.L.gust_len * 60;   // the map's (the boss's, if it asked: gust_call)
  g.gust_next = has_gusts(g) ? gust_wait(g, false) : 0;
  const int n = lee_cells(&g.L, g.gust_yaw, STORM_LEE, g.gust_lee);
  show_msg(g, tr("ARRIVA UNA RAFFICA!"), tr("al riparo!"), 0xBFE8FF, 2, GUST_MSG_T);
  g.msg_hold = GUST_MSG_T + GUST_MSG_GAP;  // (no other big message covers it: they wait, show_msg; lava_update counts it down)
  ev_sound_ui(g, SND_GUST_RISE);
  int dx, dz;
  yaw_step(g.gust_yaw, &dx, &dz);
  plat_log("raffica: annunciata (mappa %d, zona %d: il vento spinge verso %d,%d per %d fotogrammi, %d caselle al riparo; fotogramma %u)",
           g.map_idx + 1, g.zone + 1, dx, dz, g.gust_len, n, g.tick);
}

}  // namespace

void gust_reset(Game& g) {
  g.gust = GUST_NONE;
  g.gust_t = g.gust_next = g.gust_len = 0;
  g.gust_yaw = 0.0f;
  memset(g.gust_lee, 0, sizeof(g.gust_lee));
}

void gust_start(Game& g) {
  gust_reset(g);
  if (has_gusts(g)) g.gust_next = gust_wait(g, true);
}

bool gust_call(Game& g, int frames) {
  if (frames <= 0) return false;
  if (g.gust == GUST_WARN || g.gust == GUST_BLOW) {
    // Announced or blowing already: that one lasts at least as asked, from now (never lost).
    const int want = g.gust == GUST_BLOW ? g.gust_t + 1 + frames : frames;
    if (g.gust_len < want) g.gust_len = want;
    plat_log("raffica: il boss la chiama per %d fotogrammi: quella in corso dura %d fotogrammi (fotogramma %u)", frames, g.gust_len, g.tick);
    return true;
  }
  if (g.gust_len < frames) g.gust_len = frames;   // asked: announced at the next step (after the big message on the screen, if any)
  g.gust_next = 1;
  plat_log("raffica: il boss la chiama per %d fotogrammi (fotogramma %u)", frames, g.tick);
  return true;
}

void gust_update(Game& g) {
  if (g.gust == GUST_NONE && g.gust_next == 0) return;   // (the other planets: nothing here)
  // The map is won, or its boss has just been beaten (boss_waits): the wind drops and no other comes.
  if (g.phase == PH_MAP_DONE || boss_waits(g)) {
    if (g.gust != GUST_NONE)
      plat_log("raffica: il vento cala, %s (fotogramma %u)", g.phase == PH_MAP_DONE ? "la mappa e' vinta" : "il boss e' sconfitto", g.tick);
    g.gust = GUST_NONE;
    g.gust_t = g.gust_next = g.gust_len = 0;
    return;
  }
  g.gust_t++;
  if (g.gust == GUST_WARN) {
    if (g.gust_t >= GUST_WARN_FRAMES) {
      g.gust = GUST_BLOW;
      g.gust_t = 0;
      ev_sound_ui(g, SND_GUST_BLOW);
      plat_log("raffica: il vento soffia (fotogramma %u)", g.tick);
    }
  } else if (g.gust == GUST_BLOW) {
    if (g.gust_t % GUST_BLOW_EVERY == 0) ev_sound_ui(g, SND_GUST_BLOW);
    if (g.gust_t >= g.gust_len) {
      g.gust = GUST_NONE;
      g.gust_t = g.gust_len = 0;
      plat_log("raffica: finita (fotogramma %u)", g.tick);
    }
  } else {
    g.gust_t = 0;
  }
  if (g.gust_next > 0 && --g.gust_next == 0) {
    if (g.gust != GUST_NONE) {
      g.gust_next = 60;                        // (it does not happen with the calendar: the wait is longer than a gust)
    } else if (g.msg_t > 0) {                  // another big message on the screen: the announcement after it
      g.gust_next = g.msg_t + GUST_MSG_GAP;
      plat_log("raffica: l'annuncio aspetta la fine del messaggio grande sullo schermo (%d fotogrammi, fotogramma %u)", g.gust_next, g.tick);
    } else {
      gust_announce(g);
    }
  }
}

Vec3 gust_dir(const Game& g) { return dir_yaw(g.gust_yaw); }

bool gust_lee_at(const Game& g, float x, float z) {
  if (g.gust == GUST_NONE) return false;
  int cx, cz;
  if (!level_cell(&g.L, x, z, &cx, &cz)) return false;
  return ((g.gust_lee[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}

bool gust_push(const Game& g, const Player& p, float run, float* wx, float* wz) {
  if (!gust_on(g) || pl_gustproof(p) || p.tramp_t > 0 || p.leap_n > 0 || p.draft != 0) return false;
  if (gust_lee_at(g, p.pos.x, p.pos.z)) return false;
  const Vec3 d = gust_dir(g);
  const float v = GUST_PUSH_K * run;
  *wx = d.x * v;
  *wz = d.z * v;
  return true;
}

bool gust_carries(const Game& g, const Monster& m, float* wx, float* wz) {
  if (!gust_on(g) || !MONS[m.type].windborne || m.elite || m.under || m.flee > 0) return false;
  const Vec3 d = gust_dir(g);
  // Never out over the void: the point on the ground one second ahead must not be a hole (the jellyfish stop at the edge).
  if (level_hole_at(&g.L, m.pos.x + d.x * GUST_CARRY, m.pos.z + d.z * GUST_CARRY) || level_hole_at(&g.L, m.pos.x + d.x * 0.6f, m.pos.z + d.z * 0.6f))
    return false;
  *wx = d.x * GUST_CARRY;
  *wz = d.z * GUST_CARRY;
  return true;
}

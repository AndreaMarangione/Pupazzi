// (0.10) Mercury: the sun that burns, a common mechanic (docs/pianeti/mercurio.md). On the maps with the sun
// (Level::sun_every > 0: the "sole:" line of the map, or the default of its style) one flare every sun_every seconds,
// +-5 (the first one of a map, or of a zone played again, after half of it):
//  - SUN_WARN, 3 seconds: "ARRIVA IL SOLE!" (small line "all'ombra!"), the arrows on the edge of the screen that show
//    where the light comes from, the sky turning white and the light hard, the shadows on the ground (the view). The
//    shade is worked out now and kept until the flare is over (a crate broken meanwhile still shades): the cells up to
//    SUN_SHADE cells behind whatever stands at least 1 m high, away from the sun (lee_cells: the lee of the storms of
//    Mars with the light in place of the wind), and the cells 'n' of the map, in the shade for ever. If another big
//    message is on the screen then, it waits until it is over and SUN_MSG_GAP frames more; its own big message keeps
//    its place as the lava's (Game::msg_hold: a big message that comes meanwhile waits for its end), so neither hides
//    the other;
//  - SUN_FLARE, sun_len seconds: whoever is out of the shade burns, SUN_DPS a second, also in the air, through the burns
//    of Venus (hot_step in lava.cpp, burn_player: shields, INVINCIBILE, the little flames, the orange numbers, the
//    sizzle, the log). Lesto, the quicksilver of Mercury, never burns in the sun (pl_sunproof); the sun burns no monster.
// The boss calls a flare when it wants (sun_flare), also where the map says no: announced as the others; asked while one
// is announced or flaring, that one lasts as long as asked from then on. With the map won the sun goes down and no
// other comes; also with its boss just beaten (boss_waits), from the step after its defeat: no flare and no burn after the
// victory (the state of the boss starts again at every zone and map, boss_start: the sun comes back on the next map).
// Everything is game state (Game::sun*), in the hash only when it is not zero; on the maps without the sun nothing here
// moves, costs a number of the generator or changes the hash: the Earth, the Moon, Mars and Venus stay as they were.
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <string.h>

namespace {

const int SUN_JITTER = 5;              // seconds, either way, around Level::sun_every
const int SUN_MSG_T = 170;             // frames of the big message of the announcement
const int SUN_MSG_GAP = 20;            // frames between the end of another big message and the announcement (and back)
const int SUN_HUM_EVERY = 30;          // frames between two requests of the hum of the flare (one voice that keeps going)

bool has_sun(const Game& g) { return g.L.sun_every > 0 && g.L.sun_len > 0; }

// Frames to the next announcement, from now: sun_every seconds +-SUN_JITTER (one number of the game's generator, in a
// statement of its own); the first one of a map after half of it. Never before the current flare is over and a few
// seconds of calm.
int sun_wait(Game& g, bool first) {
  const uint32_t r = rng_next(g) % (uint32_t)(2 * SUN_JITTER + 1);
  int secs = (first ? g.L.sun_every / 2 : g.L.sun_every) - SUN_JITTER + (int)r;
  const int least = first ? 10 : SUN_WARN_FRAMES / 60 + g.L.sun_len + 5;
  if (secs < least) secs = least;
  return secs * 60;
}

// The cells in the shade of the sun that comes now: behind whatever stands at least 1 m high, away from the sun, and the
// cells 'n' of the map. How many.
int shade_build(Game& g) {
  int n = lee_cells(&g.L, g.sun_yaw, SUN_SHADE, g.sun_shade);
  if (g.L.night_cells > 0)
    for (int cz = 0; cz < g.L.H; ++cz)
      for (int b = 0; b < (LV_MAX_W + 7) / 8; ++b) {
        const uint8_t add = (uint8_t)(g.L.night[cz][b] & ~g.sun_shade[cz][b]);
        if (!add) continue;
        g.sun_shade[cz][b] |= add;
        for (int k = 0; k < 8; ++k) n += (add >> k) & 1;
      }
  return n;
}

void announce(Game& g) {
  g.sun = SUN_WARN;
  g.sun_t = 0;
  const uint32_t k = rng_next(g) % 8u;                   // where the light comes from: one of the 8 directions
  g.sun_yaw = (float)k * (D_PI * 0.25f);
  if (g.sun_len <= 0) g.sun_len = g.L.sun_len * 60;     // the map's (the boss's, if it asked: sun_flare)
  g.sun_next = has_sun(g) ? sun_wait(g, false) : 0;
  const int n = shade_build(g);
  show_msg(g, tr("ARRIVA IL SOLE!"), tr("all'ombra!"), 0xFFF0A0, 2, SUN_MSG_T);
  g.msg_hold = SUN_MSG_T + SUN_MSG_GAP;    // (no other big message covers it: they wait, show_msg; lava_update counts it down)
  ev_sound_ui(g, SND_SUN_RISE);
  const Vec3 d = sun_dir(g);
  plat_log("sole: annunciato (mappa %d, zona %d: la luce va verso %d,%d, la vampata dura %d fotogrammi, %d caselle all'ombra; fotogramma %u)",
           g.map_idx + 1, g.zone + 1, (int)floorf(d.x + 0.5f), (int)floorf(d.z + 0.5f), g.sun_len, n, g.tick);
}

}  // namespace

void sun_reset(Game& g) {
  g.sun = SUN_NONE;
  g.sun_t = g.sun_next = g.sun_len = 0;
  g.sun_yaw = 0.0f;
  memset(g.sun_shade, 0, sizeof(g.sun_shade));
}

void sun_start(Game& g) {
  sun_reset(g);
  if (has_sun(g)) g.sun_next = sun_wait(g, true);
}

bool sun_flare(Game& g, int frames) {
  if (frames <= 0) return false;
  if (g.sun == SUN_WARN || g.sun == SUN_FLARE) {
    // Announced or flaring already: that one lasts at least as asked, from now (never lost).
    const int want = g.sun == SUN_FLARE ? g.sun_t + 1 + frames : frames;
    if (g.sun_len < want) g.sun_len = want;
    plat_log("sole: il boss lo chiama per %d fotogrammi: la vampata in corso dura %d fotogrammi (fotogramma %u)", frames, g.sun_len, g.tick);
    return true;
  }
  if (g.sun_len < frames) g.sun_len = frames;    // asked: announced at the next step (after the big message on the screen, if any)
  g.sun_next = 1;
  plat_log("sole: il boss lo chiama per %d fotogrammi (fotogramma %u)", frames, g.tick);
  return true;
}

void sun_update(Game& g) {
  if (g.sun == SUN_NONE && g.sun_next == 0) return;      // (the Earth, the Moon, Mars, Venus: nothing here)
  // The map is won, or its boss has just been beaten (boss_waits: the step after its defeat, while its message is read):
  // the sun goes down and no other comes. Never a flare, nor a burn, after the victory.
  if (g.phase == PH_MAP_DONE || boss_waits(g)) {
    if (g.sun != SUN_NONE)
      plat_log("sole: tramonta, %s (fotogramma %u)", g.phase == PH_MAP_DONE ? "la mappa e' vinta" : "il boss e' sconfitto", g.tick);
    g.sun = SUN_NONE;
    g.sun_t = g.sun_next = g.sun_len = 0;
    return;
  }
  g.sun_t++;
  if (g.sun == SUN_WARN) {
    if (g.sun_t >= SUN_WARN_FRAMES) {
      g.sun = SUN_FLARE;
      g.sun_t = 0;
      ev_sound_ui(g, SND_SUN_BURN);
      plat_log("sole: la vampata (fotogramma %u)", g.tick);
    }
  } else if (g.sun == SUN_FLARE) {
    if (g.sun_t % SUN_HUM_EVERY == 0) ev_sound_ui(g, SND_SUN_BURN);
    if (g.sun_t >= g.sun_len) {
      g.sun = SUN_NONE;
      g.sun_t = g.sun_len = 0;
      plat_log("sole: la vampata e' finita (fotogramma %u)", g.tick);
    }
  } else {
    g.sun_t = 0;
  }
  if (g.sun_next > 0 && --g.sun_next == 0) {
    if (g.sun != SUN_NONE) {
      g.sun_next = 60;                       // (it does not happen with the calendar: the wait is longer than a flare)
    } else if (g.msg_t > 0) {                // another big message on the screen: the announcement after it
      g.sun_next = g.msg_t + SUN_MSG_GAP;
      plat_log("sole: l'annuncio aspetta la fine del messaggio grande sullo schermo (%d fotogrammi, fotogramma %u)", g.sun_next, g.tick);
    } else {
      announce(g);
    }
  }
}

Vec3 sun_dir(const Game& g) { return dir_yaw(g.sun_yaw); }

bool sun_shade_at(const Game& g, float x, float z) {
  if (g.sun == SUN_NONE) return false;
  int cx, cz;
  if (!level_cell(&g.L, x, z, &cx, &cz)) return false;
  return ((g.sun_shade[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}

bool sun_burns(const Game& g, const Player& p) {
  return sun_on(g) && !pl_sunproof(p) && !sun_shade_at(g, p.pos.x, p.pos.z);
}

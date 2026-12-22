// (0.9) Venus: the ground that burns and the lava that rises, common mechanics (docs/pianeti/venere.md).
//  - The cells of lava 'L', acid 'A' and crust 'l' are walked on like the floor. Whoever has their feet on
//    the lava burns (LAVA_DPS a second), on the acid goes at half speed (player.cpp) and burns slowly
//    (ACID_DPS); the crust is floor, but while the lava is up (FLOOD_HIGH) it burns like the lava. In the air
//    nothing burns. A burn comes every HOT_EVERY frames while it lasts, the first one as soon as the feet
//    touch it, through the common way of the hits (burn_player: shields, INVINCIBILE, invulnerability, the
//    numbers that add up), with no push and no flash of invulnerability; the log says when one starts and
//    when one stops burning, not every burn.
//  - The pools (MK_POOL, combat.cpp) burn like the ground of their kind; the little cloud of sulfur of the
//    gnats (SULFUR_DPS) also whoever is in the air in it.
//  - Zolfo, the fire of Venus, burns in none of them and is not slowed by the acid (the shots of the monsters
//    do hurt him). The monsters of Venus walk on lava, acid and crust as on the floor (MonDef::hot), those of
//    the other planets keep away from them like from a pit, even when pushed (BODY_HOT, monsters.cpp).
//  - No push carries a hero onto ground that burns more than the one they are on (the floor, then the crust,
//    then what burns now), nor into a pool they are not in (push_burns): the blows, the waves, the bombs (the
//    push of player_update stops there, spent) and the bodies that shove (task_nudge_player), as on the other
//    planets no push throws anybody down a pit. Whoever is on it already can be pushed off it.
//  - The lava that rises, on the maps with it (Level::flood_every > 0: the "piena:" line of the map, or the
//    default of its style): one every flood_every seconds, +-5 (the first one of a map, or of a zone played
//    again, after half of it). FLOOD_WARN, 3 seconds: "LA LAVA SALE!", the cracks of the crust light up (the
//    view); if another big message is on the screen then, it waits until it is over and FLOOD_MSG_GAP frames
//    more, and a big message that comes during it waits for its end and FLOOD_MSG_GAP frames more (show_msg,
//    Game::msg_hold, counted down here for every planet: (0.10) the announcement of the sun of Mercury, sun.cpp,
//    holds the big messages the same way; not when the fight is over: everyone down, the map won): neither hides
//    the other, the danger stays readable. FLOOD_HIGH, flood_len seconds: the crust is lava.
//    FLOOD_COOL, one second: it cools down (it no longer burns). The boss can make it rise when it wants
//    (lava_rise), also where the map says no: asked while one is announced or up, that one lasts as long as asked
//    from then on; while one cools down, a new one rises (never an announcement without its whole flood). With the
//    map won it cools down and no other comes.
// Everything is game state (Game::flood*, msg_hold, msg_wait*, Player::hot, burn_cd), in the hash only when it is
// not zero; on the maps without the ground that burns nothing here moves or costs a number of the generator: the
// Earth, the Moon and Mars stay as they were.
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <string.h>

// (0.10) Mercury: the pools of molten iron (as the lava), the flare of the sun (sun.cpp), the trail of light of the winged
// messenger (as the molten iron).
const float HOT_DPS[NHOT] = { 0.0f, LAVA_DPS, ACID_DPS, LAVA_DPS, LAVA_DPS, ACID_DPS, SULFUR_DPS, LAVA_DPS, SUN_DPS, LAVA_DPS };
const char* const HOT_NAME[NHOT] = { "niente", "lava", "acido", "crosta nella piena", "pozza di lava", "pozza d'acido", "nuvola di zolfo",
                                     "pozza di ferro fuso", "al sole", "scia di luce" };

namespace {

const int FLOOD_JITTER = 5;            // seconds, either way, around Level::flood_every
const int FLOOD_MSG_T = 170;           // frames of the big message of the announcement
const int FLOOD_MSG_GAP = 20;          // frames between the end of another big message and the announcement (and back)
const int FLOOD_BUBBLE_EVERY = 100;    // frames between two sounds of the lava while the crust is lava

bool has_flood(const Game& g) { return g.L.flood_every > 0 && g.L.flood_len > 0; }

// Frames to the next announcement, from now: flood_every seconds +-FLOOD_JITTER (one number of the game's
// generator, in a statement of its own); the first one of a map after half of it. Never before the current
// one is over and a few seconds of calm.
int flood_wait(Game& g, bool first) {
  const uint32_t r = rng_next(g) % (uint32_t)(2 * FLOOD_JITTER + 1);
  int secs = (first ? g.L.flood_every / 2 : g.L.flood_every) - FLOOD_JITTER + (int)r;
  const int least = first ? 10 : FLOOD_WARN_FRAMES / 60 + g.L.flood_len + FLOOD_COOL_FRAMES / 60 + 5;
  if (secs < least) secs = least;
  return secs * 60;
}

// A big message that waited for the end of the announcement (show_msg): now, whole.
void msg_release(Game& g) {
  g.msg_hold = 0;
  const int t = g.msg_wait_t;
  if (t <= 0) return;
  g.msg_wait_t = 0;
  show_msg(g, g.msg_wait, g.msg2_wait, g.msg_wait_rgb, g.msg_wait_size, t);
}

void announce(Game& g) {
  g.flood = FLOOD_WARN;
  g.flood_t = 0;
  g.flood_next = has_flood(g) ? flood_wait(g, false) : 0;
  show_msg(g, tr("LA LAVA SALE!"), tr("via dalla crosta che brilla"), 0xFF9A3A, 2, FLOOD_MSG_T);
  g.msg_hold = FLOOD_MSG_T + FLOOD_MSG_GAP;    // (no other big message covers it: they wait, show_msg)
  ev_sound_ui(g, SND_LAVA_RISE);
  plat_log("lava: sale (mappa %d, zona %d: la crosta e' lava per %d fotogrammi; fotogramma %u)", g.map_idx + 1, g.zone + 1, g.flood_high,
           g.tick);
}

}  // namespace

void lava_reset(Game& g) {
  g.flood = FLOOD_NONE;
  g.flood_t = g.flood_next = g.flood_high = 0;
  if (g.msg_hold > 0) msg_release(g);   // (no announcement any more: what waited for it, now)
}

void lava_start(Game& g) {
  lava_reset(g);
  if (has_flood(g)) g.flood_next = flood_wait(g, true);
}

bool lava_rise(Game& g, int frames) {
  if (frames <= 0) return false;
  if (g.flood == FLOOD_WARN || g.flood == FLOOD_HIGH) {
    // Announced or up already: that one lasts at least as asked, from now (the crust lava `frames` frames at least after
    // this one).
    const int want = g.flood == FLOOD_HIGH ? g.flood_t + 1 + frames : frames;
    if (g.flood_high < want) g.flood_high = want;
    plat_log("lava: il boss la fa salire per %d fotogrammi: la piena in corso dura %d fotogrammi (fotogramma %u)", frames, g.flood_high, g.tick);
    return true;
  }
  if (g.flood == FLOOD_COOL) {    // cooling down: it rises again, a whole new one
    g.flood = FLOOD_NONE;
    g.flood_t = g.flood_high = 0;
  }
  if (g.flood_high < frames) g.flood_high = frames;   // asked: announced at the next step (after the big message on the screen, if any)
  g.flood_next = 1;
  plat_log("lava: il boss la fa salire per %d fotogrammi (fotogramma %u)", frames, g.tick);
  return true;
}

void lava_update(Game& g) {
  if (g.msg_hold > 0 && --g.msg_hold == 0) msg_release(g);     // the announcement is over: the big message that waited
  if (g.flood == FLOOD_NONE && g.flood_next == 0) return;      // (the Earth, the Moon, Mars: nothing here)
  if (g.phase == PH_MAP_DONE) {         // the map is won: the lava cools down and no other comes
    if (g.flood == FLOOD_WARN || g.flood == FLOOD_HIGH) {
      g.flood = FLOOD_COOL;
      g.flood_t = 0;
    }
    if (g.flood == FLOOD_NONE) g.flood_high = 0;     // (nor the one the boss had asked for)
    g.flood_next = 0;
  }
  g.flood_t++;
  switch (g.flood) {
    case FLOOD_WARN:
      if (g.flood_t >= FLOOD_WARN_FRAMES) {
        g.flood = FLOOD_HIGH;
        g.flood_t = 0;
        plat_log("lava: la crosta e' lava (fotogramma %u)", g.tick);
      }
      break;
    case FLOOD_HIGH:
      if (g.flood_t % FLOOD_BUBBLE_EVERY == 1) ev_sound_ui(g, SND_LAVA_BUBBLE);
      if (g.flood_t >= g.flood_high) {
        g.flood = FLOOD_COOL;
        g.flood_t = 0;
      }
      break;
    case FLOOD_COOL:
      if (g.flood_t >= FLOOD_COOL_FRAMES) {
        g.flood = FLOOD_NONE;
        g.flood_t = g.flood_high = 0;
        plat_log("lava: la crosta si e' raffreddata (fotogramma %u)", g.tick);
      }
      break;
    default:
      g.flood_t = 0;
      break;
  }
  if (g.flood_next > 0 && --g.flood_next == 0) {
    if (g.flood != FLOOD_NONE) {
      g.flood_next = 60;                       // (the one before is still cooling down)
    } else if (g.msg_t > 0) {                  // another big message on the screen: the announcement after it
      g.flood_next = g.msg_t + FLOOD_MSG_GAP;
      plat_log("lava: l'annuncio aspetta la fine del messaggio grande sullo schermo (%d fotogrammi, fotogramma %u)", g.flood_next, g.tick);
    } else {
      if (g.flood_high <= 0) g.flood_high = g.L.flood_len * 60;   // the map's (the boss's, if it asked: lava_rise)
      if (g.flood_high > 0) announce(g);                          // (never an announcement without its flood)
    }
  }
}

int hot_ground(const Game& g, float x, float z) {
  if (g.L.hot_cells <= 0) return HOT_NONE;
  switch (level_type_at(&g.L, x, z)) {
    case C_LAVA: return HOT_LAVA;
    case C_ACID: return HOT_ACID;
    case C_CRUST: return g.flood == FLOOD_HIGH ? HOT_CRUST : HOT_NONE;
    default: return HOT_NONE;
  }
}

namespace {

// How much the ground at (x, z) burns, for the pushes: 0 the floor, 1 the crust while the lava is down, 2 the lava, the
// acid, the crust while the lava is up.
int ground_heat(const Game& g, float x, float z) {
  switch (level_type_at(&g.L, x, z)) {
    case C_LAVA:
    case C_ACID: return 2;
    case C_CRUST: return g.flood == FLOOD_HIGH ? 2 : 1;
    default: return 0;
  }
}

}  // namespace

bool push_burns(const Game& g, float x0, float z0, float x1, float z1) {
  const int from = g.L.hot_cells > 0 ? ground_heat(g, x0, z0) : 0;
  if (g.L.hot_cells > 0 && ground_heat(g, x1, z1) > from) return true;
  if (from == 2) return false;                   // (on the lava already: off it is better)
  // A pool (of lava, of acid, a cloud of sulfur) that has (x1, z1) and not (x0, z0).
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_POOL) continue;
    const float r = m.r * pool_fade(m);
    if (dist2d(m.pos, v3(x1, 0.0f, z1)) <= r && dist2d(m.pos, v3(x0, 0.0f, z0)) > r) return true;
  }
  return false;
}

bool acid_slows(const Game& g, const Player& p) {
  if (!p.grounded || pl_fireproof(p)) return false;
  if (g.L.hot_cells > 0 && level_type_at(&g.L, p.pos.x, p.pos.z) == C_ACID) return true;
  return (pools_at(g, p.pos, true) & (1 << POOL_ACID)) != 0;
}

void hot_step(Game& g, int i) {
  Player& p = g.pl[i];
  if (p.burn_cd > 0) p.burn_cd--;
  int hot = HOT_NONE;
  if (p.alive && p.leap_n == 0 && !pl_fireproof(p)) {
    if (p.grounded) hot = hot_ground(g, p.pos.x, p.pos.z);
    const int pools = pools_at(g, p.pos, p.grounded);
    static const int POOL_HOT[NPOOLS] = { HOT_POOL_LAVA, HOT_POOL_ACID, HOT_SULFUR, HOT_POOL_IRON, HOT_POOL_LIGHT, HOT_NONE, HOT_NONE, HOT_NONE };
    for (int k = 0; k < NPOOLS; ++k)
      if (((pools >> k) & 1) && HOT_DPS[POOL_HOT[k]] > HOT_DPS[hot]) hot = POOL_HOT[k];
  }
  // (0.10) Mercury: the flare of the sun out of the shade, also in the air (Zolfo too; never Lesto, sun_burns). Where
  // something burns more, that one.
  if (p.alive && p.leap_n == 0 && sun_burns(g, p) && HOT_DPS[HOT_SUN] > HOT_DPS[hot]) hot = HOT_SUN;
  if (hot != p.hot) {
    if (p.hot == HOT_NONE) {
      p.burn_got = 0.0f;
      plat_log("giocatore %d brucia: %s (fotogramma %u)", i + 1, HOT_NAME[hot], g.tick);
    } else if (hot == HOT_NONE) {
      plat_log("giocatore %d non brucia piu': %.0f di danno (fotogramma %u)", i + 1, (double)p.burn_got, g.tick);
    }
    p.hot = (uint8_t)hot;
  }
  if (hot == HOT_NONE || p.burn_cd > 0) return;
  p.burn_cd = HOT_EVERY;
  // The sizzle: one sound that goes on while the burns come (the sound engine keeps it up, then lets it go).
  if (burn_player(g, i, HOT_DPS[hot] * (float)HOT_EVERY / 60.0f, hot)) ev_sound(g, SND_SIZZLE, p.pos);
}

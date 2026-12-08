// Hero levels and power-ups left by the monsters (0.6).
//
// Levels. Every hero has its experience in the save of the game being played (SaveData::xp, in a LAN
// game the host's: it travels with START like rounds and stars, so every console computes the same
// levels). The team earns experience into one counter of the attempt (xp_add: monsters, mini-boss,
// boss, map finished, stars); when the attempt ends (map finished, map restarted from the start
// after a wipe, players leaving the map) every hero used by an active player gets the whole counter
// (xp_bank). The levels are read from the save when the map starts (levels_map_start) and stay fixed
// until the next start: +4% of maximum health and +3% of damage per level (game_int.h: hero_hp,
// pl_dmg), and at levels 3, 6 and 9 a card of the hero's own (cards.cpp).
//
// Power-ups. A defeated monster that was not summoned sometimes leaves one of the four crate
// power-ups where it fell (drop_from_monster); other code can leave one where it wants (drop_spawn).
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <stdio.h>
#include <string.h>

static_assert(SAVE_HEROES == NCHARS, "save.h e game.h devono avere gli stessi eroi");

const int HERO_XP[HERO_LEVEL_MAX] = { 0, 200, 500, 900, 1400, 2000, 2700, 3500, 4400, 5400 };

namespace {

const int XP_RUN_MAX = 1000000;       // the counter of an attempt never goes beyond this

}  // namespace

// --- levels and experience ------------------------------------------------------------------------

int level_of_xp(uint32_t xp) {
  int lv = 1;
  while (lv < HERO_LEVEL_MAX && xp >= (uint32_t)HERO_XP[lv]) lv++;
  return lv;
}

// MonDef::xp: a tenth of the monster's base health (the one of round 1), rounded, at least 1.
int monster_xp(int type) { return type >= 0 && type < MO_NTYPES ? MONS[type].xp : 0; }

int hero_level(const Game& g, int ch) {
  if (ch < 0 || ch >= NCHARS) return 1;
  if (g.screen == SC_PLAY) return lv_in_use(g, ch);      // in a map: the level it started with
  return level_of_xp(save_data()->xp[ch]);               // in the menus: the saved experience (on the network, the host's)
}

void xp_add(Game& g, int amount) {
  if (amount <= 0) return;
  g.xp_run = g.xp_run > XP_RUN_MAX - amount ? XP_RUN_MAX : g.xp_run + amount;
}

bool xp_bank(Game& g) {
  const int got = g.xp_run;
  g.xp_run = 0;
  if (got <= 0) return false;
  bool used[NCHARS], any = false;
  memset(used, 0, sizeof(used));
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.pl[i].active && g.pl[i].ch < NCHARS) used[g.pl[i].ch] = true;     // two players with the same hero: once
  SaveData* sd = save_data();
  for (int ch = 0; ch < NCHARS; ++ch) {
    if (!used[ch]) continue;
    const uint32_t was = sd->xp[ch] > SAVE_XP_MAX ? SAVE_XP_MAX : sd->xp[ch];
    const uint32_t now = was + (uint32_t)got > SAVE_XP_MAX ? SAVE_XP_MAX : was + (uint32_t)got;
    if (g.xp_gain[ch] == 0) g.xp_before[ch] = was;       // the first time in this visit to the map
    g.xp_gain[ch] += (int)(now - was);
    sd->xp[ch] = now;
    any = true;
    if (level_of_xp(now) != level_of_xp(was))
      plat_log("esperienza: %s +%d (%u): dal livello %d al livello %d", CHARS[ch].name, got, (unsigned)now, level_of_xp(was), level_of_xp(now));
    else
      plat_log("esperienza: %s +%d (%u, livello %d)", CHARS[ch].name, got, (unsigned)now, level_of_xp(now));
  }
  if (!any) plat_log("esperienza: %d punti persi (nessun eroe in partita)", got);
  return any;
}

void xp_map_done(Game& g, uint8_t stars) {
  xp_add(g, XP_MAP + XP_STAR * star_count(stars));
  xp_bank(g);
}

void xp_late_star(Game& g) {
  xp_add(g, XP_STAR);
  if (xp_bank(g)) save_write();
}

void xp_leave(Game& g) {
  if (xp_bank(g)) save_write();
}

void levels_map_start(Game& g, bool again) {
  if (again) {
    // The attempt that ended with everyone down: what it earned goes to the heroes (and to the file:
    // it must not get lost if the console is switched off during the next attempt).
    if (xp_bank(g)) save_write();
  } else {
    g.xp_run = 0;
    memset(g.xp_gain, 0, sizeof(g.xp_gain));
    memset(g.xp_before, 0, sizeof(g.xp_before));
  }
  const SaveData* sd = save_data();
  char buf[160];
  int len = 0;
  buf[0] = 0;
  for (int ch = 0; ch < NCHARS; ++ch) {
    g.hero_lv[ch] = (uint8_t)level_of_xp(sd->xp[ch]);
    // (0.10) The heroes to unlock (Lesto) only when they have some experience or are in the game: the line of the four of
    // the start stays the one of 0.6.
    bool used = ch < NHEROES_START || sd->xp[ch] > 0;
    for (int i = 0; i < MAX_PLAYERS && !used; ++i) used = g.pl[i].active && g.pl[i].ch == ch;
    if (used && len < (int)sizeof(buf)) len += snprintf(buf + len, sizeof(buf) - (size_t)len, "%s%s %d", ch ? ", " : "", CHARS[ch].name, g.hero_lv[ch]);
  }
  plat_log("livelli degli eroi in questa mappa: %s", buf);
}

// --- power-ups left by the monsters -----------------------------------------------------------------

int power_roll(Game& g) {
  // Which power-up: VELOCITA' 30%, FURIA 25%, CARICA 25%, INVINCIBILE 20%.
  const uint32_t r = rng_next(g) % 100u;
  return r < 30u ? PW_SPEED : (r < 55u ? PW_FURY : (r < 80u ? PW_CHARGE : PW_INVINCIBLE));
}

int drops_count(const Game& g) {
  int n = 0;
  for (int i = 0; i < MAX_DROPS; ++i) n += g.drop[i].alive;
  return n;
}

void drops_clear(Game& g) { memset(g.drop, 0, sizeof(g.drop)); }

// A power-up can lie only where a hero can walk: not on water, not over a cenote or a den, not inside an obstacle.
static bool drop_spot_ok(Game& g, Vec3 pos) {
  int cx, cz;
  if (!level_cell(&g.L, pos.x, pos.z, &cx, &cz)) return false;
  const int c = g.L.cell[cz][cx];
  if (c == C_VOID || c == C_WATER || c == C_PIT || c == C_DEN || c == C_LAVA || c == C_ACID) return false;   // (0.9) nor on the lava or the acid
  return !level_blocks(&g.L, cx, cz, 0.0f, PL_STEP, BODY_WALK);
}

bool drop_spawn(Game& g, Vec3 pos, int pw) {
  if (!drop_spot_ok(g, pos)) return false;
  int slot = -1;
  for (int i = 0; i < MAX_DROPS && slot < 0; ++i)
    if (!g.drop[i].alive) slot = i;
  if (slot < 0) return false;                      // already MAX_DROPS on the ground: one more is not left
  if (pw < 0 || pw >= NPOWERS) pw = power_roll(g);
  Drop& d = g.drop[slot];
  d.alive = true;
  d.pw = (uint8_t)pw;
  d.t = 0;
  d.pos = v3(pos.x, level_ground(&g.L, pos.x, pos.z, 0.0f, PL_STEP), pos.z);
  burst(g, v3(d.pos.x, d.pos.y + 0.8f, d.pos.z), 10, PC_GOLD, 3.0f);
  plat_log("bonus a terra (%s) in %.1f, %.1f", PW_LOG[pw], (double)d.pos.x, (double)d.pos.z);
  return true;
}

void drop_from_monster(Game& g, const Monster& m) {
  if (m.summoned || m.type >= MO_NTYPES) return;
  // One number for every defeated monster, whatever comes next: the game stays the same with any compiler.
  const uint32_t r = rng_next(g) % 100u;
  if (r >= (uint32_t)MONS[m.type].drop_pct) return;
  drop_spawn(g, m.pos, -1);
}

void drops_update(Game& g) {
  for (int i = 0; i < MAX_DROPS; ++i) {
    Drop& d = g.drop[i];
    if (!d.alive) continue;
    if (++d.t >= DROP_FRAMES) {                    // nobody took it: it vanishes in a puff
      d.alive = false;
      puff(g, v3(d.pos.x, d.pos.y + 0.7f, d.pos.z), PK_PUFF, PC_WHITE, v3(0, 0.8f, 0), 0.9f, 18);
      continue;
    }
    if (d.t < DROP_POP) continue;                  // first it pops up
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || !pick_reach(g, p, d.pos, d.pos.y)) continue;
      if (!power_take(g, j, d.pw)) continue;       // CARICA with special already ready: left for who needs it
      d.alive = false;
      burst(g, v3(d.pos.x, d.pos.y + 0.7f, d.pos.z), 14, PC_WHITE, 3.0f);
      break;
    }
  }
}

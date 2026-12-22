// Contro (0.15): two against two in an arena of its own (a map with "contro: si"), Game::duel.
//
// How the heroes' blows find the other heroes. Every hero in a duel has a double among the monsters (MO_RIVALE, Game::mo[0..3]): it is
// where the hero is, nobody draws it and it does nothing by itself. Most of the time the doubles are "under the ground" (Monster::under:
// nothing reaches them); while a hero, one of their shots or one of their bombs makes its step (duel_view), the doubles of their rivals
// come up: aim, shots, specials, blasts and the computer's heroes find them exactly as they find a monster, and what a double takes is
// taken by its hero (duel_hit, from damage_monster). Team mates are never hit, never aimed at.
//
// The match: DUEL_READY frames of countdown with everyone still in their base, DUEL_TIME of game, then, level, extra time until the first
// elimination. Whoever falls comes back in their base after DUEL_BACK frames, untouchable for DUEL_SAFE or until they strike. A hero who
// falls by themselves (a hole, the lava) counts for the others. Nothing is saved: no levels, no cards, no experience.
#include "game/sim/game_int.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include <stdio.h>
#include <string.h>

// Made against the monsters, the nine of them are not even against each other: Nembo's lightning never misses and jumps from one rival to
// the other, Anello's ring and Rotolo's avalanche are slow for somebody who dodges. Measured with the matches among computers (each
// hero should win about half of theirs).
const float DUEL_HERO_K[NHEROES] = { 0.95f, 0.9f, 1.0f, 1.2f, 1.25f, 0.5f, 1.45f, 1.4f, 0.9f };

int duel_team(const Game& g, int i) { return i >= 0 && i < MAX_PLAYERS ? g.duel.team[i] : -1; }
bool duel_mates(const Game& g, int i, int j) { return !g.duel.on || duel_team(g, i) == duel_team(g, j); }

int duel_humans(const Game& g) {
  int n = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) n += g.pl[i].active && !g.duel.cpu[i];
  return n;
}

int duel_map(int world) {
  for (int i = maps_count(); i < maps_total(); ++i)
    if (maps_world(i) == world) return i;
  return -1;
}

int duel_place(const Game& g, int i) {
  int n = g.duel.team[i] & 1 ? 2 : 0;
  for (int j = 0; j < i; ++j) n += (g.duel.team[j] & 1) == (g.duel.team[i] & 1);
  return n & 3;
}

// --- menus (screens/contro.cpp, screens/chars.cpp) ---------------------------------------------------

void duel_fill(Game& g) {
  uint8_t* team = g.duel.team;
  int n[2] = { 0, 0 };
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.joined[i]) {
      if (n[team[i] & 1] >= 2) team[i] ^= 1;
      n[team[i] & 1]++;
    }
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (!g.joined[i]) {
      if (n[team[i] & 1] >= 2) team[i] ^= 1;
      n[team[i] & 1]++;
    }
}

bool duel_switch(Game& g, int i) {
  uint8_t* team = g.duel.team;
  // With whom: a place nobody took, otherwise somebody who is not ready yet.
  int with = -1;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (j == i || team[j] == team[i] || (g.joined[j] && g.ready[j])) continue;
    if (with < 0 || (g.joined[with] && !g.joined[j])) with = j;
  }
  if (with < 0) return false;
  team[i] ^= 1;
  team[with] ^= 1;
  return true;
}

void duel_close(Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    if (g.duel.cpu[i]) g.pl[i].active = g.pl[i].alive = false;
    g.duel.cpu[i] = false;
  }
  memset(g.mo, 0, sizeof(g.mo));
  g.duel.on = false;
}

// In the menus the four of them stand in a row, reds and blues, on plain ground with nothing tall in front of them (the camera looks at
// them from the north): an arena has no start they could all stand at. The row with most room in front, then the one nearest to the middle.
// (Found once, when the map is loaded: Duel::menu_at.)
void duel_menu_find(Game& g) {
  const Level& L = g.L;
  const ZoneDef& zd = L.zones[0];
  const float mx = 0.5f * (zd.wx0 + zd.wx1);
  static const int DEEP = 5;
  Vec3 at = v3(mx, 0.0f, zd.wz1 - 0.5f);
  float best = -1e30f;
  for (float z = zd.wz1 - 0.5f; z > zd.wz0; z -= 1.0f)
    for (float x = zd.wx0 + 3.0f; x < zd.wx1 - 2.9f; x += 0.5f) {
      int deep = 0;
      for (bool ok = true; ok && deep < DEEP; deep += ok)
        for (float dx = -2.4f; dx <= 2.5f && ok; dx += 0.8f) {
          int cx, cz;
          if (!level_cell(&L, x + dx, z - (float)deep, &cx, &cz)) { ok = deep > 0; continue; }
          const int c = L.cell[cz][cx];
          ok = deep == 0 ? c == C_FLOOR || c == C_PATH : level_solid_top(&L, cx, cz) < 0.5f && c != C_BUSH && c != C_GRASS;
          for (int it = 0; it < L.nitems && ok && deep == 0; ++it) ok = L.items[it].cx != cx || L.items[it].cz != cz;
        }
      const float score = deep > 0 ? 10.0f * (float)deep - fabsf(x - mx) - 0.5f * (zd.wz1 - z) : -1e29f;
      if (score > best) {
        best = score;
        at = v3(x, 0.0f, z);
      }
    }
  g.duel.menu_at = at;
}
Vec3 duel_menu_spot(const Game& g, int i) {      // (seen from the north: the reds on the left)
  return v3(g.duel.menu_at.x + (1.5f - (float)duel_place(g, i)) * 1.25f, 0.0f, g.duel.menu_at.z);
}

// Where hero i starts and comes back: the starts 1 and 2 of the map are the base of the reds, 3 and 4 that of the blues.
Vec3 duel_spot(const Game& g, int i) {
  int place = 0;
  for (int j = 0; j < i; ++j) place += g.duel.team[j] == g.duel.team[i];
  Vec3 p = g.L.zones[0].start[(g.duel.team[i] ? 2 : 0) + (place & 1)];
  p.y = level_ground(&g.L, p.x, p.z, 0.0f, PL_STEP);
  return p;
}
float duel_facing(const Game& g, int i) { return g.duel.team[i] ? -D_HALF_PI : D_HALF_PI; }

// The doubles as they are now: where the heroes are, with their health; what slowed or stunned them passes to the heroes.
static void duel_sync(Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    Monster& m = g.mo[i];
    if (!p.active || !p.alive) {
      m.alive = false;
      continue;
    }
    if (!m.alive) {
      memset(&m, 0, sizeof(m));
      m.type = MO_RIVALE;
      m.target = -1;
      m.slow_k = 1.0f;
    }
    // Slowed (ice, silver) or stunned (lightning, the wave): the hero goes slowly for a while. Nobody loses the controls.
    const int slow = m.slow_t > m.stun_t ? m.slow_t : m.stun_t;
    if (slow > 0 && p.chill_t < slow) p.chill_t = slow < DUEL_SLOW_MAX ? slow : DUEL_SLOW_MAX;
    m.alive = true;
    m.under = 1;
    m.slow_t = m.stun_t = 0;
    m.slow_k = 1.0f;
    m.kx = m.kz = 0.0f;
    m.pos = v3(p.pos.x, 0.0f, p.pos.z);
    m.last_seen = m.way = m.pos;
    m.vx = p.vx;
    m.vz = p.vz;
    m.yaw = p.yaw;
    m.hp = p.hp;
    m.hp_max = p.hp_max;
    m.rise = 0;
    m.cd = 1000;
    m.shown = 0;
  }
}

void duel_view(Game& g, int owner) {
  if (!g.duel.on) return;
  const bool open = owner >= 0 && owner < MAX_PLAYERS && g.duel.state != DU_READY && g.duel.state != DU_END;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Monster& m = g.mo[i];
    if (!m.alive) continue;
    const Player& p = g.pl[i];
    // Not the team mates, nor who has just come back, nor who is up in the air (a high jump, a trampoline, a leap).
    m.under = !(open && p.alive && g.duel.team[i] != g.duel.team[owner] && p.invuln <= 0 && p.leap_n <= 0 && p.pos.y < DUEL_OVER_Y);
  }
}

// The computer does not aim at who hides in a bush, unless from close by or just after they struck (player_visible_from).
void duel_view_eyes(Game& g, int owner) {
  duel_view(g, owner);
  if (!g.duel.on || owner < 0 || owner >= MAX_PLAYERS) return;
  for (int i = 0; i < MAX_PLAYERS; ++i)
    if (g.mo[i].alive && !g.mo[i].under && !player_visible_from(g, i, g.pl[owner].pos)) g.mo[i].under = 1;
}

void duel_hit(Game& g, int k, float dmg, int owner, Vec3 dir, float knock, bool charges) {
  if (k < 0 || k >= MAX_PLAYERS || owner < 0 || owner >= MAX_PLAYERS || g.duel.state == DU_END) return;
  Player& by = g.pl[owner];
  Player& p = g.pl[k];
  if (!p.active || !p.alive || g.duel.team[k] == g.duel.team[owner]) return;
  if (by.pw_t[PW_FURY] > 0) dmg *= PW_FURY_K;
  dmg *= DUEL_DMG_K * DUEL_HERO_K[by.ch < NHEROES ? by.ch : 0];
  const float before = p.hp;
  g.duel.last_by[k] = (int8_t)(owner + 1);
  g.duel.last_t[k] = DUEL_CREDIT;
  if (!hurt_player(g, k, dmg, p.pos - dir, knock * DUEL_KNOCK_K)) return;
  const float took = before - (p.hp > 0.0f ? p.hp : 0.0f);
  by.dmg_done += took;
  if (charges && by.alive) {
    const float cost = pl_special_cost(by);
    const bool was = by.charge >= cost;
    by.charge = fminf(cost, by.charge + took * DUEL_CHARGE_K);
    if (!was && by.charge >= cost) ev_sound(g, SND_SPECIAL_READY, by.pos);
  }
  g.mo[k].hp = p.hp;
  if (!p.alive) g.mo[k].alive = false;
}

// Hero i has gone down: the point, the message. Returns after how many frames they come back.
int duel_down(Game& g, int i, bool pit) {
  Duel& d = g.duel;
  const int by = d.last_t[i] > 0 ? d.last_by[i] - 1 : -1, team = d.team[i] ^ 1;
  g.mo[i].alive = false;
  d.last_t[i] = 0;
  if (d.state == DU_PLAY || d.state == DU_OVER) {
    d.score[team]++;
    d.flash[team] = 40;
    if (by >= 0 && by != i && d.team[by] == team) {
      g.pl[by].kills++;
      if (g.pl[by].alive) heal_player(g, by, HEAL_KILL);
    }
    plat_log("contro: giocatore %d a terra (%s%s), rossi %d blu %d (fotogramma %u)", i + 1, by >= 0 ? "colpito da " : "da solo", by >= 0 ? CHARS[g.pl[by].ch].name : "", d.score[0],
             d.score[1], g.tick);
    if (d.state == DU_OVER) duel_end(g);
  }
  (void)pit;
  return DUEL_BACK;
}

// Talismans, bombs and crates come back a while after they were taken or broken, a crate only when nobody stands on its rubble.
static void duel_restock(Game& g) {
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (mi.crate >= 0) continue;
    if (g.item_on[it]) {
      g.duel.gone[it] = 0;
    } else if (++g.duel.gone[it] >= DUEL_ITEM_BACK) {
      g.duel.gone[it] = 0;
      g.item_on[it] = true;
      g.item_t[it] = 0;
      const Vec3 c = cell_center(&g.L, mi.cx, mi.cz);
      burst(g, v3(c.x, mi.y + 0.5f, c.z), 8, PC_WHITE, 2.0f);
    }
  }
  for (int d = 0; d < g.L.ndyn; ++d) {
    DynCell& dc = g.L.dyn[d];
    if (dc.type != C_BREAK || dc.capsule) continue;
    if (dc.hp > 0.0f) {
      g.duel.broken[d] = 0;
      continue;
    }
    if (++g.duel.broken[d] < DUEL_CRATE_BACK) continue;
    const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
    bool free = true;
    for (int i = 0; i < MAX_PLAYERS && free; ++i) free = !g.pl[i].active || !g.pl[i].alive || dist2d(g.pl[i].pos, c) > 1.3f;
    if (!free) {
      g.duel.broken[d] = DUEL_CRATE_BACK - 30;
      continue;
    }
    g.duel.broken[d] = 0;
    dc.hp = dyn_hp_max(dc);
    for (int it = 0; it < g.L.nitems; ++it)
      if (g.L.items[it].crate == d) g.item_on[it] = false;
    burst(g, v3(c.x, 0.6f, c.z), 10, PC_WOOD, 2.5f);
  }
}

void duel_respawn(Game& g, int i) {
  Player& p = g.pl[i];
  reset_body(p, duel_spot(g, i));
  p.yaw = duel_facing(g, i);
  p.hp = p.hp_max;
  p.ammo = pl_ammo_max(p);
  p.invuln = DUEL_SAFE;
  g.duel.ammo[i] = p.ammo;
  burst(g, v3(p.pos.x, p.pos.y + 0.6f, p.pos.z), 12, i, 3.0f);
  ev_sound(g, SND_REVIVE, p.pos);
}

// At the start of the map (begin_map): the empty places to the computer, everyone in their base.
void duel_start(Game& g) {
  Duel& d = g.duel;
  int n[2] = { 0, 0 };
  for (int i = 0; i < MAX_PLAYERS; ++i) n[d.team[i] & 1]++;
  if (n[0] != 2)                                            // (a team not chosen, a quick start: one red, one blue, one red...)
    for (int i = 0; i < MAX_PLAYERS; ++i) d.team[i] = (uint8_t)(i & 1);
  d.state = DU_READY;
  d.t = DUEL_READY;
  d.score[0] = d.score[1] = 0;
  d.winner = -1;
  memset(d.gone, 0, sizeof(d.gone));
  memset(d.broken, 0, sizeof(d.broken));
  bot_reset(g);
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    d.last_by[i] = 0;
    d.last_t[i] = 0;
    Player& p = g.pl[i];
    if (!p.active || d.cpu[i]) {
      // A hero nobody has yet, among those that can be played.
      int ch = (int)(rng_next(g) % (uint32_t)NCHARS);
      for (int k = 0; k < NCHARS; ++k) {
        const int c = (ch + k) % NCHARS;
        bool taken = !hero_playable(g, c);
        for (int j = 0; j < MAX_PLAYERS; ++j) taken |= j != i && g.pl[j].active && (j < i || !d.cpu[j]) && g.pl[j].ch == c;
        if (!taken) {
          ch = c;
          break;
        }
      }
      if (!hero_playable(g, ch)) ch = i % NHEROES_START;
      p.active = false;
      player_join(g, i, ch, false);
      d.cpu[i] = true;
    }
    p.hp_max = hero_hp(g, p.ch);
    p.kills = p.deaths = 0;
    p.dmg_done = 0.0f;
    p.charge = 0.0f;
    p.cards = 0;
    p.out = false;
    p.lives = START_LIVES;
    duel_respawn(g, i);
    p.invuln = 0;
  }
  memset(g.mo, 0, sizeof(g.mo));
  duel_sync(g);
  char who[2][64] = { "", "" };
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    char* w = who[d.team[i] & 1];
    const int len = (int)strlen(w);
    snprintf(w + len, sizeof(who[0]) - (size_t)len, "%s%s%s", len ? ", " : "", CHARS[g.pl[i].ch].name, d.cpu[i] ? " (computer)" : "");
  }
  plat_log("=== contro: %s; rossi: %s; blu: %s ===", g.L.name, who[0], who[1]);
}

// The one who plays hero i leaves (or their console goes): the computer takes the hero over.
void duel_leave(Game& g, int i) {
  g.duel.cpu[i] = true;
  plat_log("contro: il computer prende il posto del giocatore %d", i + 1);
}

// Before the heroes' steps: the computer's pads, and nobody moves during the countdown and after the end.
void duel_pads(Game& g, Pad pads[MAX_PLAYERS]) {
  const bool still = g.duel.state == DU_READY || g.duel.state == DU_END;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    if (!g.duel.cpu[i] && !still) continue;
    memset(&pads[i], 0, sizeof(Pad));
    if (still || !g.duel.cpu[i] || !g.pl[i].alive) continue;
    duel_view_eyes(g, i);
    game_bot_pad(g, i, &pads[i]);
    // It does not aim like a machine: a few degrees to one side and to the other, slowly.
    const float t = (float)g.tick * 0.045f + 2.1f * (float)i, off = DUEL_BOT_OFF * (0.65f * d_sin(t) + 0.35f * d_sin(t * 2.7f + 1.0f));
    const float c = d_cos(off), s = d_sin(off), rx = pads[i].rx, ry = pads[i].ry;
    pads[i].rx = rx * c - ry * s;
    pads[i].ry = rx * s + ry * c;
  }
  duel_view(g, -1);
}

void duel_end(Game& g) {
  Duel& d = g.duel;
  if (d.state == DU_END) return;
  d.state = DU_END;
  d.t = 0;
  d.winner = d.score[0] > d.score[1] ? 0 : 1;
  g.phase = PH_MAP_DONE;
  g.phase_t = 0;
  // The best: eliminations, then damage.
  g.mvp = -1;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (g.mvp < 0 || p.kills > g.pl[g.mvp].kills || (p.kills == g.pl[g.mvp].kills && p.dmg_done > g.pl[g.mvp].dmg_done)) g.mvp = i;
  }
  for (int i = 0; i < MAX_SHOTS; ++i) g.sh[i].alive = false;
  for (int i = 0; i < MAX_BOMBS; ++i) g.bo[i].alive = false;
  char sub[224];
  snprintf(sub, sizeof(sub), tr("%d a %d"), d.score[d.winner], d.score[d.winner ^ 1]);
  show_msg(g, d.winner ? tr("VINCONO I BLU!") : tr("VINCONO I ROSSI!"), sub, d.winner ? 0x8FC0FF : 0xFF9A8C, 2, 240);     // (their colour, lighter: it must stand out)
  ev_sound_ui(g, SND_DUEL_END);
  plat_log("contro: finita, rossi %d blu %d (fotogramma %u)", d.score[0], d.score[1], g.tick);
}

// At the end of every step of the game.
void duel_update(Game& g) {
  Duel& d = g.duel;
  duel_view(g, -1);
  for (int k = 0; k < 2; ++k)
    if (d.flash[k] > 0) d.flash[k]--;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (d.last_t[i] > 0) d.last_t[i]--;
    // Untouchable until they strike.
    if (p.alive && p.invuln > 0 && p.ammo < d.ammo[i] - 0.5f) p.invuln = 0;
    d.ammo[i] = p.ammo;
  }
  duel_sync(g);
  if (d.state != DU_END) duel_restock(g);
  switch (d.state) {
    case DU_READY:
      if (d.t % 60 == 0 && d.t > 0) ev_sound_ui(g, SND_DUEL_TICK);
      if (--d.t > 0) break;
      d.state = DU_PLAY;
      d.t = DUEL_TIME;
      show_msg(g, tr("VIA!"), "", 0xFFE14D, 2, 50);
      ev_sound_ui(g, SND_DUEL_GO);
      break;
    case DU_PLAY:
      if (--d.t > 0) {
        if (d.t <= 10 * 60 && d.t % 60 == 0) ev_sound_ui(g, SND_DUEL_TICK);
        break;
      }
      if (d.score[0] != d.score[1]) {
        duel_end(g);
        break;
      }
      d.state = DU_OVER;
      d.t = 0;
      show_msg(g, tr("SUPPLEMENTARI!"), tr("vince la prima eliminazione"), 0xFFE14D, 2, 120);
      ev_sound_ui(g, SND_DUEL_GO);
      plat_log("contro: supplementari (fotogramma %u)", g.tick);
      break;
    case DU_OVER: d.t++; break;
    default: break;
  }
}

void duel_mix(const Game& g, uint64_t* h) {
  const Duel& d = g.duel;
  auto mix = [&](const void* p, size_t n) {
    const uint8_t* b = (const uint8_t*)p;
    for (size_t i = 0; i < n; ++i) *h = (*h ^ b[i]) * 1099511628211ull;
  };
  const int m[3] = { (int)d.on, (int)d.menu, d.arena };
  mix(m, sizeof(m));
  mix(d.team, sizeof(d.team));
  if (!d.on) return;
  const int v[5] = { d.state, d.t, d.score[0], d.score[1], d.winner };
  mix(v, sizeof(v));
  mix(d.gone, sizeof(d.gone[0]) * (size_t)g.L.nitems);
  for (int k = 0; k < g.L.ndyn; ++k)
    if (g.L.dyn[k].type == C_BREAK) mix(&d.broken[k], sizeof(d.broken[k]));
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const int8_t c[3] = { (int8_t)d.cpu[i], d.last_by[i], (int8_t)(d.last_t[i] & 127) };
    mix(c, sizeof(c));
  }
}

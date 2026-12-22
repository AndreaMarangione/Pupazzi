// (0.14) The sea of Neptune, for the whole game: the currents that drag whoever walks on them and the tide that turns them round; the
// tentacle that holds a hero and how they get out of it; the ink and the clear water; Marea, the healer: her bubbles and her wave; the
// lights of the lantern fish. The design is in docs/PIANO.md (Nettuno), the details in docs/pianeti/nettuno.md.
#include "game/sim/worlds/nettuno.h"
#include "platform/plat.h"
#include <string.h>

// --- the currents and the tide --------------------------------------------------------------------------------------------
// Everything is game state (Game::tide*), in the hash only when it is not zero; on the maps without currents nothing here moves, costs a
// number of the generator or changes the hash: the other planets stay as they were.
namespace {
const int TIDE_JITTER = 5, TIDE_MSG_T = 130, TIDE_MSG_GAP = 20;

// Frames to the next announcement: tide_every seconds +-TIDE_JITTER (one number of the game's generator); the first one of a map, or of a
// zone played again, after half of it.
int tide_wait(Game& g, bool first) {
  const uint32_t r = rng_next(g) % (uint32_t)(2 * TIDE_JITTER + 1);
  int secs = (first ? g.L.tide_every / 2 : g.L.tide_every) - TIDE_JITTER + (int)r;
  if (secs < 8) secs = 8;
  return secs * 60;
}

void tide_announce(Game& g) {
  g.tide = TIDE_WARN;
  g.tide_t = 0;
  g.tide_next = g.L.tide_every > 0 ? tide_wait(g, false) + TIDE_WARN_FRAMES : 0;
  show_msg(g, tr("LA CORRENTE GIRA!"), tr("tra poco spinge dall'altra parte"), 0x7FF0E4, 1, TIDE_MSG_T);
  ev_sound_ui(g, SND_TIDE);
  plat_log("marea: la corrente gira (mappa %d, zona %d, fotogramma %u)", g.map_idx + 1, g.zone + 1, g.tick);
}
}  // namespace

void tide_reset(Game& g) { g.tide = g.tide_t = g.tide_next = g.tide_turned = 0; }

void tide_start(Game& g) {
  tide_reset(g);
  if (g.L.flow_cells == 0) return;
  g.tide = g.L.tide_held ? TIDE_HELD : TIDE_RUN;
  g.tide_t = g.L.tide_held ? 0 : TIDE_FULL;
  if (!g.L.tide_held && g.L.tide_every > 0) g.tide_next = tide_wait(g, true);
}

void tide_call(Game& g, int every) {
  if (g.L.flow_cells == 0) return;
  g.L.tide_every = every;
  if (g.tide == TIDE_HELD) {
    g.tide = TIDE_RUN;
    g.tide_t = 0;
    g.tide_next = every > 0 ? every * 60 : 0;
    ev_sound_ui(g, SND_TIDE);
    plat_log("marea: le correnti partono (fotogramma %u)", g.tick);
  } else if (g.tide == TIDE_RUN) {
    tide_announce(g);
  }
}

void tide_update(Game& g) {
  if (g.L.flow_cells == 0 || g.tide == TIDE_HELD) return;
  if (g.tide_t < TIDE_FULL) g.tide_t++;
  if (g.tide == TIDE_WARN && g.tide_t >= TIDE_WARN_FRAMES) {
    g.tide = TIDE_RUN;
    g.tide_t = 0;
    g.tide_turned ^= 1;
  }
  if (g.phase == PH_MAP_DONE || boss_waits(g)) return;        // (won: they go on as they are)
  if (g.tide_next > 0 && --g.tide_next == 0) {
    if (g.tide != TIDE_RUN || g.msg_t > 0) g.tide_next = g.msg_t + TIDE_MSG_GAP;     // another big message on the screen: after it
    else tide_announce(g);
  }
}

float tide_k(const Game& g) {
  if (g.L.flow_cells == 0 || g.tide == TIDE_HELD) return 0.0f;
  if (g.tide == TIDE_WARN) return clampf(1.0f - (float)g.tide_t / (float)TIDE_RAMP, 0.0f, 1.0f);
  return clampf((float)g.tide_t / (float)TIDE_RAMP, 0.0f, 1.0f);
}

bool flow_at(const Game& g, Vec3 p, float* fx, float* fz) {
  int cx, cz;
  if (p.y > 0.3f || !level_cell(&g.L, p.x, p.z, &cx, &cz)) return false;       // (up on a block or on a platform)
  const int f = level_flow(&g.L, cx, cz);
  if (f == FLOW_NONE) return false;
  const float v = FLOW_V * tide_k(g) * (g.tide_turned ? -1.0f : 1.0f);
  if (v == 0.0f) return false;
  *fx = f == FLOW_E ? v : (f == FLOW_O ? -v : 0.0f);
  *fz = f == FLOW_S ? v : (f == FLOW_N ? -v : 0.0f);
  return true;
}

bool flow_push(const Game& g, const Player& p, float* fx, float* fz) {
  if (!p.grounded || p.tramp_t > 0 || p.leap_n > 0 || p.roll_t > 0 || !flow_at(g, p.pos, fx, fz)) return false;
  if (pl_waterborn(p) && p.vx * *fx + p.vz * *fz <= 0.5f) return false;        // Marea: only where she is going
  return true;
}

// --- held by a tentacle ----------------------------------------------------------------------------------------------------

bool grab_player(Game& g, int i, int k) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.held != 0 || p.iced > 0 || !p.grounded || p.leap_n > 0 || p.roll_t > 0 || p.invuln > 0 || p.pw_t[PW_INVINCIBLE] > 0) return false;
  if (card_shield_hit(g, i)) return false;               // SCUDO: the tentacle lets go
  p.held = HELD_T;
  p.held_by = (uint8_t)(k + 1);
  p.held_hp = g.mo[k].hp;
  p.vx = p.vz = p.vy = p.kx = p.kz = 0.0f;
  p.burst_left = 0;
  p.reveal = HELD_T;
  p.sq_v += 3.0f;
  burst(g, player_chest(p), 10, PC_WATER, 3.0f);
  ev_sound(g, SND_GRAB, p.pos);
  plat_log("giocatore %d preso dal tentacolo %d (fotogramma %u)", i + 1, k + 1, g.tick);
  return true;
}

// One step of hero i with p.held not zero: true while a tentacle holds them (nothing else of their step is done).
bool held_step(Game& g, int i, bool mash) {
  Player& p = g.pl[i];
  if (p.held < 0) {
    p.held++;
    return false;
  }
  p.held--;
  if (mash) {
    p.held -= HELD_MASH;
    p.sq_v += 2.2f;
    ev_sound(g, SND_CRATE_HIT, p.pos);
  }
  const Monster& m = g.mo[p.held_by > 0 ? p.held_by - 1 : 0];
  const bool gone = !m.alive || m.type != MO_TENTACOLO || boss_waits(g) || g.phase == PH_MAP_DONE;
  if (gone || p.held_hp - m.hp >= HELD_HP) {
    plat_log("giocatore %d liberato: il tentacolo %s (fotogramma %u)", i + 1, gone ? "non c'e' piu'" : "e' stato colpito", g.tick);
    p.held = 0;
  }
  if (p.held <= 0) {
    p.held = -HELD_REST;
    p.held_by = 0;
    p.reveal = 0;
    p.vy = 0.0f;
    p.land = 8;
    p.sq_v -= 4.0f;
    burst(g, player_chest(p), 8, PC_WATER, 3.0f);
    ev_sound(g, SND_LAND, p.pos);
    return false;
  }
  if (p.held % HELD_EVERY == 0 && p.hp > HELD_DMG) {     // it squeezes: never the last health
    p.hp -= HELD_DMG;
    p.hurt = 8;
    add_float(g, player_chest(p) + v3(0, HELD_UP, 0), 0xFF6A5A, 40 + i, (int)HELD_DMG, 0);
  }
  p.amp = lerpf(p.amp, 0.0f, 0.3f);
  return true;
}

// --- the ink and the clear water -------------------------------------------------------------------------------------------

void water_step(Game& g, int i) {
  Player& p = g.pl[i];
  bool ink = false, clear = false;
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive || m.kind != MK_POOL || (m.pool != POOL_INK && m.pool != POOL_CLEAR) || p.pos.y > m.pos.y + 0.3f) continue;
    if (dist2d(m.pos, p.pos) > m.r * pool_fade(m)) continue;
    ink |= m.pool == POOL_INK;
    clear |= m.pool == POOL_CLEAR;
  }
  if (ink && p.grounded && !pl_waterborn(p) && p.chill_t < 2) p.chill_t = 2;
  if (clear && g.tick % 15u == 0u) heal_player(g, i, CLEAR_HPS * 0.25f);
}

// A jet of ink of the Kraken: where it lands it hurts whoever is in its circle and leaves a pool that slows.
void update_ink(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  if (s.pos.y > 0.0f) return;
  s.alive = false;
  const Vec3 p = v3(s.pos.x, 0.0f, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive || dist2d(q.pos, p) > s.r + PL_R * 0.5f || q.pos.y > 1.1f) continue;
    hurt_player(g, j, s.dmg, p, 2.0f);
  }
  pool_new(g, p, s.r, nettuno::INK_T, POOL_INK);
  burst(g, p + v3(0, 0.2f, 0), 8, PC_INK, 3.5f);
  ev_sound(g, SND_INK, p);
}

// The light of a lantern fish: it flies onto its marked circle, lies there lit for LUME_T frames, then bursts.
void update_lume(Game& g, Shot& s, int) {
  if (s.target == 0) {
    s.vel.y -= grav(g) * DT;
    s.pos = s.pos + s.vel * DT;
    if (s.pos.y > 0.25f) return;
    s.pos.y = 0.25f;
    s.vel = v3(0, 0, 0);
    s.target = 1;
    if (level_hole_at(&g.L, s.pos.x, s.pos.z)) s.alive = false;
    return;
  }
  if (++s.target < LUME_T) return;
  s.alive = false;
  const Vec3 p = v3(s.pos.x, 0.0f, s.pos.z);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive || dist2d(q.pos, p) > s.r + PL_R * 0.5f || q.pos.y > 1.3f) continue;
    hurt_player(g, j, s.dmg, p, 4.0f);
  }
  burst(g, p + v3(0, 0.4f, 0), 10, PC_ENERGY, 4.5f);
  marker_new(g, MK_BLAST, p, s.r, 12);
  add_shake(g, 0.06f);
  ev_sound(g, SND_LUME_BURST, p);
}

// --- Marea -----------------------------------------------------------------------------------------------------------------

// Her bubble: the first team mate with less than full health it touches is healed (it ends there); for the rest a straight shot.
void update_bubble(Game& g, Shot& s, int idx) {
  if (s.owner >= 0 && s.owner < MAX_PLAYERS)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& q = g.pl[j];
      if (j == s.owner || !duel_mates(g, s.owner, j) || !q.active || !q.alive || q.hp >= q.hp_max || dist2d(s.pos, q.pos) > s.r + PL_R || s.pos.y > q.pos.y + 1.7f) continue;
      heal_player(g, j, has_card(g.pl[s.owner], CA_BOLLE_GRANDI) ? SEA_BUBBLE_HEAL_MORE : SEA_BUBBLE_HEAL);
      burst(g, s.pos, 5, PC_WATER, 2.0f);
      ev_sound(g, SND_BUBBLE_POP, s.pos);
      s.alive = false;
      return;
    }
  update_straight(g, s, idx);
}

float surge_reach(const Player& p) { return has_card(p, CA_ONDA_ALTA) ? SURGE_R_MORE : SURGE_R; }
float surge_front(const Player& p) { return surge_reach(p) * clampf((float)p.surge_t / (float)SURGE_FRAMES, 0.0f, 1.0f); }

// One step of her wave: whoever its front has reached takes it once: the monsters and the boss the blow and the push, she and the team
// mates the health.
void surge_step(Game& g, int i) {
  Player& p = g.pl[i];
  p.surge_t++;
  const float front = surge_front(p);
  const Vec3 c = p.surge_at;
  const float dmg = pl_dmg(g, p, SURGE_DMG);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || ((p.dash_hit >> k) & 1u) || dist2d(m.pos, c) > front + monster_r(m)) continue;
    p.dash_hit |= 1ull << k;
    const float d = fmaxf(dist2d(m.pos, c), 0.01f);
    damage_monster(g, k, dmg, i, v3((m.pos.x - c.x) / d, 0.0f, (m.pos.z - c.z) / d), SURGE_KNOCK, false);
    burst(g, v3(m.pos.x, m.pos.y + 0.6f, m.pos.z), 4, PC_WATER, 2.6f);
  }
  if (g.boss.alive && !g.boss.under && !p.dash_boss && dist2d(g.boss.pos, c) < front + boss_r(g)) {
    p.dash_boss = 1;
    damage_boss(g, dmg, i, false);
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive || !duel_mates(g, i, j) || ((p.surge_pl >> j) & 1u) || dist2d(q.pos, c) > front + PL_R) continue;
    p.surge_pl |= (uint8_t)(1u << j);
    heal_player(g, j, SURGE_HEAL);
  }
  if ((p.surge_t & 3) == 0)
    for (int k = 0; k < 6; ++k) {
      const float a = D_TWO_PI * (float)k / 6.0f + (float)p.surge_t * 0.37f;
      puff(g, c + v3(front * d_cos(a), 0.2f, front * d_sin(a)), PK_PUFF, PC_WATER, v3(d_cos(a) * 1.5f, 1.4f, d_sin(a) * 1.5f), 1.0f, 18);
    }
  if (p.surge_t >= SURGE_FRAMES) p.surge_t = 0;
}

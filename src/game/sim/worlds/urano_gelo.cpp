// (0.13) The frost of Uranus, for the whole game: the slick ice under a monster that is pushed (it slides, and whoever ends
// against a wall slams into it), a hero closed in a block of ice (the breath of the methane yeti) and how they come out of it,
// and Rotolo, the ball of ice: his lump that shatters and his avalanche. The slide of the heroes is in their own movement
// (player.cpp, ICE_ACCEL); the design is in docs/PIANO.md (Urano), the details in docs/pianeti/urano.md.
#include "game/sim/worlds/urano.h"
#include "platform/plat.h"
#include <string.h>

// --- the slick ice ------------------------------------------------------------------------------------------------------

bool on_ice(const Game& g, Vec3 p) {
  int cx, cz;
  if (p.y > 0.3f) return false;                          // (up on a block or on a platform)
  if (g.L.ice_cells > 0 && level_cell(&g.L, p.x, p.z, &cx, &cz) && level_ice(&g.L, cx, cz)) return true;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && g.mk[i].kind == MK_POOL && g.mk[i].pool == POOL_ICE && dist2d(g.mk[i].pos, p) <= g.mk[i].r * pool_fade(g.mk[i])) return true;
  return false;
}

bool slips(const Game& g, int j) { return g.pl[j].grounded && !pl_sure_footed(g.pl[j]) && on_ice(g, g.pl[j].pos); }

float ice_steps(int n) {
  float v = 0.0f, s = 0.0f;
  for (int k = 0; k < n; ++k) {
    v += (1.0f - v) * ICE_ACCEL;
    s += v;
  }
  return s;
}

// Whoever slid against something solid in this step (Monster::slam, mon move): the blow, for whoever pushed them, and a second
// stunned. After the monsters have moved, never in the middle of their step.
void ice_slams(Game& g) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.slam) continue;
    m.slam = 0;
    if (!m.alive || m.rise > 0 || m.under) continue;
    const Vec3 c = monster_center(m);
    burst(g, c, 8, PC_SNOW, 3.0f);
    puff(g, v3(m.pos.x, 0.3f, m.pos.z), PK_PUFF, PC_WHITE, v3(0, 0.6f, 0), 1.0f, 18);
    ev_sound(g, SND_CRATE_HIT, m.pos);
    monster_stun(g, k, SLAM_STUN);
    damage_monster(g, k, SLAM_DMG, m.push_by > 0 ? m.push_by - 1 : -1, v3(0, 0, 0), 0.0f, false);
  }
}

void chill_player(Game& g, int i, int frames) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.roll_t > 0 || p.iced > 0) return;
  if (p.chill_t < frames) p.chill_t = frames;
  puff(g, player_chest(p), PK_SNOW, PC_SNOW, v3(0, 0.7f, 0), 0.9f, 18);
}

// A snowball (SK_SNOWBALL), lobbed by a penguin or by the yeti: where it lands it hurts whoever is in its circle (Shot::r) and slows
// them down; into a gorge it falls without hurting anybody.
void update_snowball(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) return;
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) return;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive || dist2d(q.pos, p) > s.r + PL_R * 0.5f || q.pos.y > p.y + 1.1f) continue;
    if (hurt_player(g, j, s.dmg, p, 2.0f)) chill_player(g, j, urano::CHILL_T);
  }
  burst(g, p + v3(0, 0.2f, 0), 7, PC_SNOW, 3.0f);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.5f;
    puff(g, p + v3(0, 0.15f, 0), PK_SNOW, PC_SNOW, v3(d_cos(a) * 1.4f, 0.7f, d_sin(a) * 1.4f), 0.9f, 20);
  }
  marker_new(g, MK_BLAST, p, s.r, 10);
  ev_sound(g, SND_SNOW_HIT, p);
}

// The giant snowball of the penguin king (SK_BIGBALL): it rolls along its marked lane and grows from BIG_R0 to BIG_R1; whoever it meets
// (feet lower than its middle) is hit once and thrown aside; at the end of the lane it bursts.
void update_bigball(Game& g, Shot& s, int) {
  const float step = fminf(length(v3(s.vel.x, 0, s.vel.z)) * DT, s.left), all = fmaxf((float)s.target * 0.01f, 0.1f);
  const Vec3 d = dir_yaw(s.yaw);
  s.pos.x += d.x * step;
  s.pos.z += d.z * step;
  s.left -= step;
  s.r = lerpf(urano::BIG_R0, urano::BIG_R1, clampf(1.0f - s.left / all, 0.0f, 1.0f));
  s.pos.y = s.r;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || ((s.hit >> j) & 1u) || p.pos.y > s.r || dist2d(p.pos, s.pos) > s.r + PL_R * 0.6f) continue;
    s.hit |= 1ull << j;
    const float side = (p.pos.x - s.pos.x) * d.z - (p.pos.z - s.pos.z) * d.x >= 0.0f ? 1.0f : -1.0f;
    if (!hurt_player(g, j, s.dmg, p.pos - d, 0.0f)) continue;
    push_player(g, j, d.z * side * 8.0f, -d.x * side * 8.0f, 0);
    chill_player(g, j, urano::CHILL_T);
  }
  if ((s.life & 3) == 0) puff(g, s.pos - d * s.r - v3(0, s.r * 0.8f, 0), PK_SNOW, PC_SNOW, v3(0, 0.6f, 0), 0.8f, 18);
  if (s.left > 1e-3f) return;
  s.alive = false;
  burst(g, s.pos, 16, PC_SNOW, 5.0f);
  for (int k = 0; k < 8; ++k) {
    const float a = D_TWO_PI * (float)k / 8.0f;
    puff(g, s.pos, PK_SNOW, PC_SNOW, v3(d_cos(a) * 2.4f, 0.6f, d_sin(a) * 2.4f), 1.3f, 26);
  }
  add_shake(g, 0.15f);
  ev_sound(g, SND_SNOW_HIT, s.pos);
}

// --- closed in the ice --------------------------------------------------------------------------------------------------

bool freeze_player(Game& g, int i) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.iced != 0 || !p.grounded || p.leap_n > 0 || p.roll_t > 0 || p.invuln > 0 || p.pw_t[PW_INVINCIBLE] > 0) return false;
  if (card_shield_hit(g, i)) return false;               // SCUDO: the breath is stopped
  p.iced = ICED_T;
  p.vx = p.vz = p.vy = p.kx = p.kz = 0.0f;
  p.burst_left = 0;
  p.reveal = ICED_T;
  p.sq_v -= 3.0f;
  burst(g, player_chest(p), 14, PC_SNOW, 3.0f);
  ev_sound(g, SND_ICED, p.pos);
  plat_log("giocatore %d chiuso nel ghiaccio (fotogramma %u)", i + 1, g.tick);
  return true;
}

namespace {
// A team mate breaks the ice round hero i: a shot of theirs that reaches it (it ends there, unless it is one that goes through),
// or an attack of theirs from close by, whatever it is (the lightning, the flame, a roll).
int mate_breaks(Game& g, int i) {
  const Player& p = g.pl[i];
  for (int k = 0; k < MAX_SHOTS; ++k) {
    Shot& s = g.sh[k];
    if (!s.alive || s.owner < 0 || s.owner >= MAX_PLAYERS || s.owner == i || s.kind == SK_BOLT || s.pos.y > p.pos.y + 2.2f) continue;
    if (dist2d(s.pos, p.pos) > ICED_R + s.r) continue;
    if (s.kind != SK_FLAME && s.kind != SK_RING && s.kind != SK_ROCKET) s.alive = false;
    return s.owner;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (j == i || !q.active || !q.alive || q.iced > 0) continue;
    const float d = dist2d(q.pos, p.pos);
    if ((q.recoil > 0 && d < ICED_NEAR) || (q.roll_t > 0 && d < ICED_R + ROLL_R)) return j;
  }
  return -1;
}
}  // namespace

// One step of hero i with p.iced not zero: true while they are closed in the ice (nothing else of their step is done).
bool iced_step(Game& g, int i, bool mash) {
  Player& p = g.pl[i];
  if (p.iced < 0) {                                      // out of it: for a while nobody freezes them again
    p.iced++;
    return false;
  }
  p.iced--;
  if (mash) {
    p.iced -= ICED_MASH;
    p.sq_v += 2.2f;
    burst(g, player_chest(p), 4, PC_SNOW, 2.2f);
    ev_sound(g, SND_CRATE_HIT, p.pos);
  }
  const int mate = mate_breaks(g, i);
  if (mate >= 0) {
    p.iced = 0;
    plat_log("giocatore %d liberato dal ghiaccio dal giocatore %d (fotogramma %u)", i + 1, mate + 1, g.tick);
  }
  if (p.iced <= 0) {
    p.iced = -ICED_REST;
    p.reveal = 0;
    p.sq_v += 4.0f;
    burst(g, player_chest(p), 16, PC_SNOW, 4.0f);
    ev_sound(g, SND_ICED_OUT, p.pos);
    return false;
  }
  p.vx = p.vz = p.vy = p.kx = p.kz = 0.0f;
  p.pull_x = p.pull_z = 0.0f;
  p.amp = lerpf(p.amp, 0.0f, 0.4f);
  return true;
}

// --- Rotolo -------------------------------------------------------------------------------------------------------------

// His lump of ice (SK_LUMP): a straight shot; where it ends (a monster, a wall, the end of its range) it shatters into LUMP_CHIPS
// chips (SCHEGGE FITTE: LUMP_CHIPS_MORE) that fly on in a fan, over whoever it struck, to whoever is behind. (1.0) Not over a boss or a
// mini-boss, too big for that: the chips hit it too (alone against one he did half of what the others do).
void update_lump(Game& g, Shot& s, int idx) {
  const Vec3 old = s.pos, dir = s.vel;
  const int owner = s.owner;
  update_straight(g, s, idx);
  if (s.alive || owner < 0 || owner >= MAX_PLAYERS) return;
  const Shot was = s;                                    // (its place in the array may go to the first chip)
  const Player& p = g.pl[owner];
  uint64_t near_hit = was.hit;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive && g.mo[k].elite) near_hit &= ~(1ull << k);
    else if (g.mo[k].alive && dist2d(g.mo[k].pos, was.pos) <= monster_r(g.mo[k]) + was.r + 0.1f) near_hit |= 1ull << k;
  const int n = has_card(p, CA_SCHEGGE_FITTE) ? LUMP_CHIPS_MORE : LUMP_CHIPS;
  const float yaw = yaw_of(dir.x, dir.z), k0 = was.dmg / LUMP_DMG;
  for (int c = 0; c < n; ++c) {
    const float a = yaw + CHIP_FAN * (2.0f * (float)c / (float)(n - 1) - 1.0f);
    Shot* q = shot_new(g, SK_CHIP, owner, v3(old.x, old.y, old.z), dir_yaw(a) * CHIP_V);
    if (!q) break;
    q->left = CHIP_LEN;
    q->dmg = CHIP_DMG * k0;
    q->r = 0.13f;
    q->special = was.special;
    q->hit = near_hit;
  }
  burst(g, was.pos, 5, PC_SNOW, 2.6f);
  ev_sound(g, SND_LUMP_BREAK, was.pos);
}

// The avalanche (Player::roll_t): where he rolls to, before his movement: the stick turns him ROLL_TURN radians a second, on slick
// ice he goes ROLL_ICE_K times as fast; nothing pushes him.
void roll_steer(Game& g, int i, float ix, float iy, float mag) {
  Player& p = g.pl[i];
  if (mag > 0.3f) p.roll_yaw = d_wrap_pi(p.roll_yaw + clampf(d_wrap_pi(yaw_of(ix, iy) - p.roll_yaw), -ROLL_TURN * DT, ROLL_TURN * DT));
  const Vec3 d = dir_yaw(p.roll_yaw) * (ROLL_V * (on_ice(g, p.pos) ? ROLL_ICE_K : 1.0f));
  p.vx = d.x;
  p.vz = d.z;
  p.kx = p.kz = 0.0f;
  p.pull_x = p.pull_z = 0.0f;
}

// ...and after it (from: where he was): a wall sends him back off its side; whoever he runs over takes ROLL_DMG, once every
// ROLL_AGAIN frames each, and is thrown off to the side they are on (VALANGA GELATA: they stand stunned a second); what breaks breaks.
void roll_step(Game& g, int i, Vec3 from) {
  Player& p = g.pl[i];
  const float wantx = p.vx * DT, wantz = p.vz * DT;
  bool bounced = false;
  if (fabsf(wantx) > 0.02f && fabsf(p.pos.x - from.x) < 0.3f * fabsf(wantx)) { p.vx = -p.vx; bounced = true; }
  if (fabsf(wantz) > 0.02f && fabsf(p.pos.z - from.z) < 0.3f * fabsf(wantz)) { p.vz = -p.vz; bounced = true; }
  if (bounced) {
    p.roll_yaw = yaw_of(p.vx, p.vz);
    burst(g, p.pos + v3(0, 0.5f, 0), 5, PC_SNOW, 2.5f);
    ev_sound(g, SND_CRATE_HIT, p.pos);
  }
  p.yaw = p.roll_yaw;
  if (p.roll_t % ROLL_AGAIN == 0) {
    p.dash_hit = 0;
    p.dash_boss = 0;
  }
  p.roll_t--;
  const float dmg = pl_dmg(g, p, ROLL_DMG);
  const Vec3 fwd = dir_yaw(p.roll_yaw);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || ((p.dash_hit >> k) & 1u) || dist2d(m.pos, p.pos) > ROLL_R + monster_r(m)) continue;
    if (MONS[m.type].flying && m.fly > p.pos.y + 2.2f) continue;
    p.dash_hit |= 1ull << k;
    const float rx = m.pos.x - p.pos.x, rz = m.pos.z - p.pos.z, side = rx * fwd.z - rz * fwd.x;
    const Vec3 out = normalize(fwd + v3(fwd.z, 0.0f, -fwd.x) * (side >= 0.0f ? 0.9f : -0.9f));
    damage_monster(g, k, dmg, i, out, ROLL_KNOCK, false);
    if (m.alive && has_card(p, CA_VALANGA_GELATA)) monster_stun(g, k, ROLL_STUN);
    burst(g, monster_center(m), 6, PC_SNOW, 3.0f);
    ev_sound(g, SND_CRATE_HIT, m.pos);
  }
  if (g.boss.alive && !g.boss.under && !p.dash_boss && dist2d(g.boss.pos, p.pos) < boss_r(g) + ROLL_R) {
    p.dash_boss = 1;
    damage_boss(g, dmg, i, false);
    burst(g, p.pos + v3(0, 0.8f, 0), 8, PC_SNOW, 3.5f);
  }
  for (int d = 0; d < g.L.ndyn; ++d) {
    const DynCell& dc = g.L.dyn[d];
    if (dc.hp <= 0.0f || (dc.type != C_BREAK && dc.type != C_TARGET) || dc.zone != g.zone) continue;
    if (dist2d(cell_center(&g.L, dc.cx, dc.cz), p.pos) > ROLL_R + 0.55f) continue;
    if (dc.type == C_BREAK) crate_damage(g, d, dmg, from);
    else if (p.roll_t % ROLL_AGAIN == 0) task_target_damage(g, d, dmg, i, false);
  }
  if ((p.roll_t & 3) == 0) puff(g, from + v3(0, 0.15f, 0), PK_SNOW, PC_SNOW, v3(0, 0.5f, 0), 0.9f, 16);
  if (p.roll_t > 0) return;
  p.dash_hit = 0;
  p.dash_boss = 0;
  p.sq_v -= 2.0f;
  p.land = 6;
}

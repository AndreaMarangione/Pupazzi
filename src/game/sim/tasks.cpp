// Zone tasks and the mini-boss that ends a map (0.6).
//
// A zone can have a task ("compito N:" line of the map, level.h): instead of "defeat all the waves"
// the players have something to do, and the zone is clear only when it is done.
//  - TASK_ABBATTI: the targets of the zone (cells 'K': cursed obelisks, totems) are solid and have
//    health; shots, specials and bombs wear them down. While one stands, every standing target
//    calls monsters next to itself (the first time TARGET_CALL_FIRST frames after the zone starts,
//    then every TARGET_CALL_EVERY), unless enough are around already. The waves come as usual.
//    Clear: all the targets down, the waves over, nobody left.
//  - TASK_RESISTI: a countdown runs while the zone is fought and the waves start over after the
//    last one; at zero nothing more comes, whoever is left runs away and the zone is clear.
//  - TASK_SCORTA: the cart moves along its track only with a living hero near it and no monster
//    close; the waves come with its progress, not with the kills. Clear: the cart at the end of the
//    track and nobody left. The cart cannot be damaged and never traps anybody: it moves whoever
//    it finds aside with the care of the swing gates, and where it cannot it passes through them.
// The map can end with a mini-boss ("miniboss:" line): when the last zone is done it is announced
// and then arrives (monsters.cpp); the map is completed when it is defeated. Playing alone, whoever
// falls while it is there finds only the mini-boss again, with its health full: not the waves.
//
// Everything is game state (Game::task_*, cart_*, mb_*, the health of the targets in Level::dyn) and
// advances only with the steps of the game; the game flow (game.cpp) asks here what is due.
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <stdio.h>
#include <string.h>

namespace {

const uint32_t TASK_RGB = 0xFFB03A;      // announcements of the tasks
const int TICK_FRAMES = 5 * 60;          // "resisti": the last seconds tick
const int TASK_MSG_FRAMES = 170;

const ZoneDef& zone_def(const Game& g) { return g.L.zones[g.zone]; }
bool last_zone(const Game& g) { return g.zone == g.L.nzones - 1; }
const MapStyleDef& style_of(const Game& g) { return MAP_STYLES[g.L.style >= 0 && g.L.style < NSTYLES ? g.L.style : 0]; }

Vec3 target_center(const Game& g, int d) { return cell_center(&g.L, g.L.dyn[d].cx, g.L.dyn[d].cz); }

// A big message with its small line ("" or NULL: none), N_ texts translated here.
void say_text(Game& g, const char* big, const char* small, uint32_t rgb, int frames, int number = 0) {
  char sub[224] = "";
  if (small && small[0]) snprintf(sub, sizeof(sub), tr(small), number);      // only "resisti" has a number in it
  show_msg(g, tr(big), sub, rgb, 2, frames);
}

// One of the big messages of the tasks (TM_*), with its small line.
void say(Game& g, int tm, uint32_t rgb, int frames, int number = 0) { say_text(g, TASK_MSG[tm][0], TASK_MSG[tm][1], rgb, frames, number); }

void announce(Game& g) {
  const ZoneDef& zd = zone_def(g);
  switch (zd.task) {
    case TASK_ABBATTI:                     // naming the targets as they are in this style
      say_text(g, style_of(g).targets_come[0], style_of(g).targets_come[1], TASK_RGB, TASK_MSG_FRAMES);
      break;
    case TASK_RESISTI: say(g, TM_HOLD, TASK_RGB, TASK_MSG_FRAMES, zd.task_secs); break;
    case TASK_SCORTA:                      // (0.7) the cart, the rover: as it is in this style
      say_text(g, style_of(g).escort_come[0], style_of(g).escort_come[1], TASK_RGB, TASK_MSG_FRAMES);
      break;
    default: return;
  }
  ev_sound_ui(g, SND_TASK);
}

// The task of the current zone as done: targets down, countdown over, cart at the end of the track.
void set_done(Game& g) {
  const ZoneDef& zd = zone_def(g);
  for (int k = 0; k < zd.ntargets; ++k) g.L.dyn[zd.target[k]].hp = 0.0f;
  g.task_done = true;
  g.task_t = 0;
  g.task_msg_t = 0;
  g.cart_s = level_track_len(&g.L, g.zone);
  g.cart_why = CART_ARRIVED;
}

// Every standing target calls a group next to itself: one kind among those of the zone's waves,
// 3 of the small ones or 1 of the others, while fewer than the cap are alive. (0.7 review) Not the
// big ones (health over TARGET_CALL_HP: golems, terracotta warriors), which come only with the waves
// (a zone that has nothing else calls those): with a golem of 300 every 9 seconds from each antenna, a
// lone player of the Mare della Tranquillità never got the antennas down.
void targets_call(Game& g) {
  const ZoneDef& zd = zone_def(g);
  int kinds[MO_NTYPES], nk = 0;
  for (int pass = 0; pass < 2 && nk == 0; ++pass)
    for (int w = 0; w < zd.nwaves; ++w)
      for (int k = 0; k < zd.wave[w].nkinds; ++k) {
        const int kind = zd.wave[w].kind[k];
        if (pass == 0 && MONS[kind].hp > TARGET_CALL_HP) continue;
        bool have = false;
        for (int j = 0; j < nk; ++j) have |= kinds[j] == kind;
        if (!have && nk < MO_NTYPES) kinds[nk++] = kind;
      }
  if (nk == 0) return;
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  const int cap = TARGET_CAP_BASE + TARGET_CAP_PLAYER * np;
  int called = 0;
  for (int t = 0; t < zd.ntargets; ++t) {
    const DynCell& dc = g.L.dyn[zd.target[t]];
    if (dc.hp <= 0.0f) continue;
    if (count_monsters(g) >= cap) break;
    const int kind = kinds[rng_next(g) % (uint32_t)nk];
    const int n = MONS[kind].hp < 30.0f ? 3 : 1;
    const int body = MONS[kind].flying ? BODY_FLY : monster_walk_body(kind);   // (0.9) one of another planet: not on the lava
    // The free cells around the target, starting from one picked at random.
    static const int D8[8][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 } };
    int cell[8][2], nc = 0;
    for (int k = 0; k < 8; ++k) {
      const int x = dc.cx + D8[k][0], z = dc.cz + D8[k][1];
      if (x < 0 || z < 0 || x >= g.L.W || z >= g.L.H || g.L.zone[z][x] != g.zone) continue;
      if (level_blocks(&g.L, x, z, 0.0f, PL_STEP, body)) continue;
      cell[nc][0] = x;
      cell[nc][1] = z;
      nc++;
    }
    if (nc == 0) continue;
    const int first = (int)(rng_next(g) % (uint32_t)nc);
    for (int k = 0; k < n; ++k) {
      const Vec3 pos = cell_center(&g.L, cell[(first + k) % nc][0], cell[(first + k) % nc][1]);
      called += monster_spawn(g, kind, true, &pos) ? 1 : 0;
    }
    const Vec3 c = target_center(g, zd.target[t]);
    burst(g, v3(c.x, TARGET_H, c.z), 6, PC_FIRE, 3.0f);
  }
  if (called > 0) plat_log("mappa %d, zona %d: i bersagli chiamano %d mostri (fotogramma %u)", g.map_idx + 1, g.zone + 1, called, g.tick);
}

// "resisti": the countdown is over. Nothing more comes and whoever is left runs away.
void countdown_over(Game& g) {
  g.task_done = true;
  memset(g.spawn_left, 0, sizeof(g.spawn_left));
  const ZoneDef& zd = zone_def(g);
  g.wave = zd.nwaves > 0 ? zd.nwaves - 1 : 0;
  g.spawn_wait = 0;                                // the zone is clear as soon as the last one is gone
  int n = 0;
  for (int k = 0; k < MAX_MONSTERS; ++k)
    if (g.mo[k].alive) {
      monster_flee(g, k, 10 + (k * 7) % (FLEE_FRAMES - 9));
      n++;
    }
  // Their shots still in the air and the marks of where they would land go away with them.
  for (int i = 0; i < MAX_SHOTS; ++i)
    if (g.sh[i].alive && g.sh[i].owner < 0) g.sh[i].alive = false;
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (g.mk[i].alive && (g.mk[i].kind == MK_LOB || g.mk[i].kind == MK_WAVE)) g.mk[i].alive = false;
  plat_log("mappa %d, zona %d: tempo finito, scappano %d mostri (fotogramma %u)", g.map_idx + 1, g.zone + 1, n, g.tick);
}

// The cart moves whoever it finds aside (never into an obstacle or a cenote); whoever is in the
// air above it, or in the middle of Mochi's leap, is left alone.
void cart_sweep(Game& g, Vec3 c, Vec3 dir) {
  const float min = CART_R + PL_R;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (!p.active || !p.alive || p.leap_n > 0 || p.pos.y > CART_TOP) continue;
    float dx = p.pos.x - c.x, dz = p.pos.z - c.z;
    float dd = dx * dx + dz * dz;
    if (dd >= min * min) continue;
    if (dd < 1e-6f) {                      // right on its centre: to one side of the track
      dx = (i & 1) ? dir.z : -dir.z;
      dz = (i & 1) ? -dir.x : dir.x;
      dd = dx * dx + dz * dz;
      if (dd < 1e-6f) { dx = 1.0f; dz = 0.0f; dd = 1.0f; }
    }
    const float l = sqrtf(dd);
    task_nudge_player(g, i, c.x + dx / l * min, c.z + dz / l * min);
  }
}

void cart_update(Game& g) {
  const float len = level_track_len(&g.L, g.zone);
  Vec3 dir;
  Vec3 c = level_track_point(&g.L, g.zone, g.cart_s, &dir);
  bool hero = false, blocked = false;
  for (int i = 0; i < MAX_PLAYERS; ++i) hero |= g.pl[i].active && g.pl[i].alive && dist2d(g.pl[i].pos, c) <= CART_HERO_R;
  for (int k = 0; k < MAX_MONSTERS; ++k) blocked |= g.mo[k].alive && !g.mo[k].under && dist2d(g.mo[k].pos, c) <= CART_BLOCK_R;   // (0.7) not those under the ground
  g.cart_why = blocked ? CART_BLOCKED : (hero ? CART_MOVES : CART_ALONE);
  if (g.cart_why == CART_MOVES) {
    g.cart_s += CART_SPEED * DT;
    if ((g.tick & 15u) == 0u)             // a little dust behind the wheels
      puff(g, c - dir * 0.4f + v3(0.0f, 0.08f, 0.0f), PK_PUFF, PC_SAND, v3(-dir.x * 0.4f, 0.3f, -dir.z * 0.4f), 0.5f, 18);
    if (g.cart_s >= len) {
      g.cart_s = len;
      g.cart_why = CART_ARRIVED;
      g.task_done = true;
      c = level_track_point(&g.L, g.zone, g.cart_s, &dir);
      burst(g, c + v3(0.0f, 1.2f, 0.0f), 16, PC_GOLD, 4.0f);
      add_float_text(g, v3(c.x, 2.2f, c.z), 0xFFE14D, N_("ARRIVATO!"));
      ev_sound(g, SND_CART_ARRIVED, c);
      if (count_monsters(g) > 0) say_text(g, style_of(g).escort_done[0], style_of(g).escort_done[1], 0x7CF29A, 120);
      plat_log("mappa %d, zona %d: il carro e' arrivato (fotogramma %u)", g.map_idx + 1, g.zone + 1, g.tick);
    }
    c = level_track_point(&g.L, g.zone, g.cart_s, &dir);
  }
  cart_sweep(g, c, dir);
}

// The mini-boss is announced: it arrives when the announcement is over.
void miniboss_announce(Game& g) {
  say_text(g, MONS[g.L.miniboss].elite_come[0], MONS[g.L.miniboss].elite_come[1], 0xFF8A5C, MB_WARN_FRAMES + 60);
  ev_sound_ui(g, SND_MINIBOSS);
  add_shake(g, 0.2f);
  plat_log("mappa %d: arriva il mini-boss (%s, fotogramma %u)", g.map_idx + 1, MONS[g.L.miniboss].name, g.tick);
}

}  // namespace

const char* const TASK_MSG[TM_COUNT][2] = {
  { N_("RESISTETE!"), N_("tenete duro per %d secondi") },
  { N_("TUTTI ABBATTUTI!"), N_("ora i mostri rimasti") },
};

void tasks_reset(Game& g) {
  g.task_done = false;
  g.task_t = g.task_msg_t = 0;
  g.task_hp = 0.0f;
  g.cart_s = 0.0f;
  g.cart_why = CART_ALONE;
  g.mb_state = MB_NONE;
  g.mb_t = 0;
}

void task_zone_start(Game& g) {
  const ZoneDef& zd = zone_def(g);
  g.task_done = zd.task == TASK_NONE;
  g.task_t = 0;
  g.task_msg_t = 0;
  g.task_hp = 0.0f;
  g.cart_s = 0.0f;
  g.cart_why = CART_ALONE;
  if (!last_zone(g)) g.mb_state = MB_NONE;
  if (g.mb_state != MB_NONE) {
    // The mini-boss had already been called and the zone is replayed (alone, fallen with lives
    // left): the waves and the task do not come back, only the mini-boss, announced again after
    // the message of the restart.
    memset(g.spawn_left, 0, sizeof(g.spawn_left));
    g.wave = zd.nwaves > 0 ? zd.nwaves - 1 : 0;
    set_done(g);
    g.mb_state = MB_WARN;
    g.mb_t = MB_WARN_FRAMES + 80;
    return;
  }
  const int np = count_in_play(g) > 0 ? count_in_play(g) : 1;
  switch (zd.task) {
    case TASK_ABBATTI:
      g.task_hp = TARGET_HP * (0.6f + 0.4f * (float)np) * diff_hp(g);
      for (int k = 0; k < zd.ntargets; ++k) g.L.dyn[zd.target[k]].hp = g.task_hp;
      g.task_t = TARGET_CALL_FIRST;
      break;
    case TASK_RESISTI: g.task_t = zd.task_secs * 60; break;
    default: break;
  }
  // Walking in from the gate the task is announced at once; at the start of the map and when the
  // zone is replayed, after the message that is on the screen.
  if (zd.task != TASK_NONE) {
    g.task_msg_t = g.phase == PH_ENTER ? 1 : 160;
    plat_log("mappa %d, zona %d: compito %s", g.map_idx + 1, g.zone + 1,
             zd.task == TASK_ABBATTI ? "abbatti" : (zd.task == TASK_RESISTI ? "resisti" : "scorta"));
  }
}

void task_zone_keep(Game& g) { set_done(g); }

void task_update(Game& g) {
  if (g.phase != PH_FIGHT && g.phase != PH_ENTER) return;
  if (g.task_msg_t > 0 && --g.task_msg_t == 0 && !g.task_done) announce(g);
  if (g.phase != PH_FIGHT) return;
  const ZoneDef& zd = zone_def(g);
  if (!g.task_done) {
    switch (zd.task) {
      case TASK_ABBATTI:
        if (--g.task_t <= 0) {
          g.task_t = TARGET_CALL_EVERY;
          targets_call(g);
        }
        break;
      case TASK_RESISTI:
        if (g.task_t > 0) g.task_t--;
        if (g.task_t > 0 && g.task_t <= TICK_FRAMES && g.task_t % 60 == 0) ev_sound_ui(g, SND_TICK);
        if (g.task_t == 0) countdown_over(g);
        break;
      case TASK_SCORTA: cart_update(g); break;
      default: break;
    }
  }
  if (g.mb_state == MB_WARN) {
    if (g.mb_t == MB_WARN_FRAMES) miniboss_announce(g);
    if (--g.mb_t <= 0) {
      if (miniboss_spawn(g, g.L.miniboss) >= 0) g.mb_state = MB_FIGHT;
      else g.mb_t = 30;                    // no room right now: it tries again shortly
    }
  } else if (g.mb_state == MB_FIGHT) {
    if (miniboss_find(g) < 0) {            // gone without a last hit (it should not happen): the map does not stay stuck
      g.mb_state = MB_DEAD;
      g.mb_t = 0;
    }
  } else if (g.mb_state == MB_DEAD) {
    if (g.mb_t < 100000) g.mb_t++;
  }
}

bool task_wave_due(Game& g, int alive) {
  const ZoneDef& zd = zone_def(g);
  if (zd.task != TASK_SCORTA || g.task_done || zd.nwaves <= 0) return alive <= 1;
  return g.cart_s * (float)zd.nwaves >= level_track_len(&g.L, g.zone) * (float)(g.wave + 1);
}

// (0.6) Only if there are waves to start over: the maps refuse "resisti" in a zone without waves, and
// a level put together some other way would announce a wave of nobody again and again.
bool task_waves_loop(Game& g) { return zone_def(g).task == TASK_RESISTI && !g.task_done && zone_def(g).nwaves > 0; }

bool task_zone_clear(Game& g) {
  if (!g.task_done) return false;
  if (!last_zone(g) || g.L.miniboss < 0) return true;
  if (g.mb_state == MB_NONE) {
    g.mb_state = MB_WARN;
    g.mb_t = MB_WARN_FRAMES;
    return false;
  }
  return g.mb_state == MB_DEAD && g.mb_t >= MB_DONE_FRAMES;
}

bool task_map_won(const Game& g) { return g.mb_state == MB_DEAD; }

int task_of(const Game& g) { return g.task_done ? (int)TASK_NONE : zone_def(g).task; }

int task_targets_left(const Game& g, int* total) {
  const ZoneDef& zd = zone_def(g);
  int n = 0;
  for (int k = 0; k < zd.ntargets; ++k) n += g.L.dyn[zd.target[k]].hp > 0.0f;
  if (total) *total = zd.ntargets;
  return n;
}

Vec3 task_cart_pos(const Game& g, int zone, Vec3* dir) {
  const float s = zone < g.zone ? level_track_len(&g.L, zone) : (zone > g.zone ? 0.0f : g.cart_s);
  return level_track_point(&g.L, zone, s, dir);
}

void task_target_damage(Game& g, int d, float dmg, int owner, bool charges) {
  DynCell& dc = g.L.dyn[d];
  if (dc.type != C_TARGET || dc.hp <= 0.0f || dc.zone != g.zone || g.task_done) return;
  if (g.phase != PH_FIGHT && g.phase != PH_ENTER) return;       // everyone down: shots still flying do not count
  const bool by_player = owner >= 0 && owner < MAX_PLAYERS;
  if (by_player && g.pl[owner].pw_t[PW_FURY] > 0) dmg *= PW_FURY_K;   // FURIA, as on the monsters
  dc.hp -= dmg;
  const bool sound = g.crate_hit[d] <= 6;      // rapid-fire hits make a single sound
  g.crate_hit[d] = 10;
  const Vec3 c = target_center(g, d);
  if (dmg > 0.0f) add_float(g, v3(c.x, TARGET_H + 0.5f, c.z), charges ? 0xFFFFFF : 0xFFE14D, 400 + d, (int)(dmg + 0.5f), 0);
  if (by_player) {
    Player& p = g.pl[owner];
    p.dmg_done += dmg;
    if (charges) {
      const float cost = pl_special_cost(p);
      const bool was = p.charge >= cost;
      p.charge = fminf(cost, p.charge + dmg);
      if (!was && p.charge >= cost && p.alive) ev_sound(g, SND_SPECIAL_READY, p.pos);
    }
  }
  if (dc.hp > 0.0f) {
    if (dmg >= 4.0f) burst(g, v3(c.x, 1.2f, c.z), 2, PC_STONE, 1.5f);
    if (sound && dmg >= 4.0f) ev_sound(g, SND_CRATE_HIT, c);
    return;
  }
  // Down: rubble and dust where it stood; with the last one the task is done.
  dc.hp = 0.0f;
  burst(g, v3(c.x, 1.4f, c.z), 16, PC_STONE, 4.5f);
  burst(g, v3(c.x, 0.8f, c.z), 10, PC_DARK, 3.5f);
  burst(g, v3(c.x, 2.0f, c.z), 8, PC_FIRE, 4.0f);
  for (int k = 0; k < 6; ++k) puff(g, v3(c.x, 0.5f, c.z), PK_PUFF, PC_SAND, rng_vec(g, 1.6f, 0.8f, 0.8f, 1.6f), 1.4f, 30);
  add_shake(g, 0.3f);
  ev_sound(g, SND_TARGET_DOWN, c);
  const int left = task_targets_left(g);
  plat_log("mappa %d, zona %d: bersaglio abbattuto (riga %d, colonna %d), ne restano %d (fotogramma %u)", g.map_idx + 1, g.zone + 1,
           dc.cz + 1, dc.cx + 1, left, g.tick);
  if (left > 0) {
    add_float_text(g, v3(c.x, TARGET_H + 0.2f, c.z), 0xFFE14D, N_("ABBATTUTO!"));
    return;
  }
  g.task_done = true;
  int pending = count_monsters(g);
  for (int k = 0; k < MO_NTYPES; ++k) pending += g.spawn_left[k];
  if (pending > 0 || g.wave + 1 < zone_def(g).nwaves) say(g, TM_ALL_DOWN, 0x7CF29A, 120);
}

void task_miniboss_down(Game& g, int k, int owner) {
  const Monster& m = g.mo[k];
  (void)owner;
  g.mb_state = MB_DEAD;
  g.mb_t = 0;
  // Whoever it had called runs away, and its moves still marked on the ground disappear with it.
  for (int j = 0; j < MAX_MONSTERS; ++j)
    if (j != k && g.mo[j].alive) monster_flee(g, j, 10 + (j * 7) % (FLEE_FRAMES - 9));
  for (int i = 0; i < MAX_SHOTS; ++i)
    if (g.sh[i].alive && g.sh[i].owner < 0) {
      g.sh[i].alive = false;
      burst(g, g.sh[i].pos, 2, PC_WOOD, 1.5f);
    }
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& mk = g.mk[i];
    if (mk.alive && (mk.kind == MK_LOB || mk.kind == MK_SWEEP || mk.kind == MK_LANE || mk.kind == MK_WAVE)) mk.alive = false;
  }
  const Vec3 c = monster_center(m);
  burst(g, c, 30, PC_GOLD, 6.5f);
  burst(g, c + v3(0.0f, 0.5f, 0.0f), 16, PC_WHITE, 5.0f);
  for (int j = 0; j < 14; ++j) {
    const Vec3 at = c + rng_vec(g, 1.0f, -0.4f, 1.2f, 1.0f);
    const Vec3 vel = rng_vec(g, 3.5f, 0.6f, 2.0f, 3.5f);
    puff(g, at, PK_PUFF, (j & 1) ? PC_SAND : PC_WHITE, vel, 1.5f, 40 + (int)(rng_next(g) % 20u));
  }
  add_shake(g, 0.5f);
  ev_sound_ui(g, SND_MINIBOSS_DOWN);
  say_text(g, MONS[m.type].elite_won, "", 0x7CF29A, MB_DONE_FRAMES + 20);
  xp_add(g, XP_MINIBOSS);
  plat_log("mini-boss sconfitto: %s (mappa %d, fotogramma %u)", MONS[m.type].name, g.map_idx + 1, g.tick);
}

bool task_nudge_player(Game& g, int i, float nx, float nz) {
  Player& p = g.pl[i];
  level_push_out(&g.L, &nx, &nz, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT);             // never into a cenote
  level_body_guard(&g.L, p.pos.x, p.pos.z, &nx, &nz, p.pos.y, PL_R, PL_STEP, BODY_WALK | BODY_PIT);
  if (push_burns(g, p.pos.x, p.pos.z, nx, nz)) return false;   // (0.9) nor onto the lava, the acid, the crust, a pool
  const bool moved = nx != p.pos.x || nz != p.pos.z;
  p.pos.x = nx;
  p.pos.z = nz;
  return moved;
}

void task_test_finish(Game& g) {
  set_done(g);
  if (last_zone(g) && g.L.miniboss >= 0) {
    const int k = miniboss_find(g);
    if (k >= 0) g.mo[k].alive = false;
    g.mb_state = MB_DEAD;
    g.mb_t = MB_DONE_FRAMES;
  }
}

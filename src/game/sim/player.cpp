// Heroes: movement, jump, trampolines, aiming with the right stick, normal shot (R1),
// special (L1), bombs (L2), damage, falls, lives and respawns, joining and leaving the game.
// Astro, Mochi, Marzio and Zolfo (since 0.5) have the weapons and the values of Paglia, Spina,
// Fiocco and Brace.
#include "game/sim/game_int.h"
#include "platform/plat.h"
#include <stdio.h>
#include <string.h>

const CharDef CHARS[NCHARS] = {
  // name, who, role, shot, special, color, health, speed,
  // bar, cost, fire rate, wait, reload, range, aim, width, special cost, special aim, range, width
  { N_("ASTRO"), N_("astronauta della Terra"), N_("equilibrato"), N_("fucilone: raffica di 3 colpi a ventaglio"), N_("3 razzi a ricerca"), 0xE9EEF5,
    100.0f, 5.0f, 5.0f, 1.0f, 22, 30, 100, 8.0f, AIM_FAN, 0.44f, 160.0f, AIM_LINE, 10.0f, 0.6f },
  { N_("MOCHI"), N_("coniglio della Luna"), N_("resistente"), N_("ventaglio di 5 schegge di luna"), N_("salto lunare con le schegge"), 0xD9D6F0,
    140.0f, 4.7f, 4.0f, 1.0f, 28, 30, 88, 5.2f, AIM_FAN, 0.70f, 150.0f, AIM_LOB, 6.5f, 2.3f },
  { N_("MARZIO"), N_("marziano del polo"), N_("controllo"), N_("3 palle di ghiaccio secco che rallentano"), N_("tempesta di sabbia gelata"), 0xE8673C,
    95.0f, 5.0f, 8.0f, 1.0f, 13, 30, 96, 8.5f, AIM_FAN, 0.35f, 140.0f, AIM_AREA, 4.0f, 0.0f },
  { N_("ZOLFO"), N_("fiamma di Venere"), N_("lanciafiamme"), N_("fiamma che attraversa i mostri"), N_("eruzione: 5 bolle di lava"), 0xFFC93C,
    120.0f, 4.8f, 100.0f, 4.2f, 3, 25, 78, 4.2f, AIM_FAN, 0.32f, 180.0f, AIM_LOB, 8.0f, 1.6f },
  // (0.10) Lesto, the quicksilver of Mercury (docs/PIANO.md): the fastest; a burst of 4 straight drops, 8 each, 7.5 m;
  // the dash, 6 m forward through the monsters (60 each), nothing hits him while it lasts. Never burns in the sun.
  { N_("LESTO"), N_("goccia d'argento vivo"), N_("veloce"), N_("raffica di 4 gocce d'argento"), N_("scatto che attraversa i mostri"), 0xC9D3E0,
    90.0f, 5.6f, 5.0f, 1.0f, 22, 30, 96, 7.5f, AIM_LINE, 0.0f, 150.0f, AIM_LINE, 6.0f, 0.6f },
  // (0.11) Nembo, the storm cloud of Jupiter (docs/pianeti/giove.md): his bolt strikes the nearest monster within 7 m in the
  // fan of the aim (14) and jumps to 2 more, each within 4 m of the one before (10 each: nembo_bolt); the rain of lightning,
  // 6 bolts in 1.2 s on a circle of 3 m up to 7 m ahead, 30 each to whoever is in it (update_rain). The gusts never push him.
  { N_("NEMBO"), N_("nuvola di tempesta"), N_("ad area"), N_("fulmine che salta su 3 mostri"), N_("pioggia di fulmini"), 0x8E9CD8,
    100.0f, 4.8f, 8.0f, 1.0f, 14, 30, 96, 7.0f, AIM_FAN, 2.0f * NEMBO_CONE, 160.0f, AIM_LOB, 7.0f, 3.0f },
  // (0.12) Anello, the sprite of the rings of Saturn (docs/PIANO.md): a ring of ice that goes and comes back (13 each way to
  // every monster on its way), 7 m; the rings that turn round him for 5 s (20 every half second to whoever touches them; the
  // shots that come in end there). The blocks that slide do not push him.
  { N_("ANELLO"), N_("folletto degli anelli di ghiaccio"), N_("lanciatore"), N_("anello che va e torna"), N_("gli anelli gli girano attorno"), 0x9FE0F0,
    95.0f, 5.0f, 4.0f, 1.0f, 26, 30, 92, 7.0f, AIM_LINE, 0.0f, 160.0f, AIM_AREA, ORBIT_R, 0.0f },
  // (0.13) Rotolo, the ball of ice of Uranus (docs/PIANO.md): a lump of ice, 5 m, that shatters where it ends over whoever is
  // behind (24, then 8 a chip); the avalanche: he rolls for 3 s, turned by the stick, over the monsters (45 each, every half
  // second). He never slides on slick ice.
  { N_("ROTOLO"), N_("palla di ghiaccio che rotola"), N_("picchiatore"), N_("ghiaccio che si frantuma"), N_("valanga: rotola e travolge"), 0x7FD8E8,
    125.0f, 4.7f, 5.0f, 1.0f, 24, 30, 92, 5.0f, AIM_LINE, 0.0f, 160.0f, AIM_AREA, 1.4f, 0.0f },
  // (0.14) Marea, the sea creature of Neptune, with her trident (docs/PIANO.md): the healer. Three slow, wide bubbles, 7 m (10 each to the
  // monsters, 4 to the team mate one touches); the wave, a circle that grows to 5 m: 40 and a push to the monsters, 35 to her and to the
  // team mates. The currents carry her only where she is going.
  { N_("MAREA"), N_("creatura marina col tridente"), N_("curatrice"), N_("3 bolle: curano i compagni"), N_("onda che respinge e cura"), 0x2FC4B2,
    100.0f, 4.9f, 6.0f, 1.0f, 20, 30, 94, 7.0f, AIM_FAN, 0.40f, 160.0f, AIM_AREA, SURGE_R, 0.0f },
};

// Name, name in the pause menu, threshold, minimum filter cutoff (Hz), beta (Hz per rad/s).
const AimTune AIM_TUNE[NAIMLEVELS] = {
  { "extra morbida", N_("EXTRA MORBIDA"), 0.60f, 0.5f, 0.12f },
  { "morbida", N_("MORBIDA"), 0.55f, 0.8f, 0.20f },
  { "media", N_("MEDIA"), 0.50f, 1.5f, 0.30f },
  { "rapida", N_("RAPIDA"), 0.45f, 3.0f, 0.50f },
};

// A hero on their feet at pos, everything of before forgotten (start of a map, return after a fall; (0.15) Contro).
void reset_body(Player& p, Vec3 pos) {
  p.pos = pos;
  p.vx = p.vz = p.vy = p.kx = p.kz = 0.0f;
  p.grounded = true;
  p.alive = true;
  p.ammo = pl_ammo_max(p);
  p.locked = false;
  p.fire_cd = p.reload_wait = 0;
  p.burst_left = 0;
  p.aim_hold = 0;
  p.aiming = false;
  p.aim_m = 0.0f;
  p.aim_on_n = p.aim_nh = 0;
  p.respawn = 0;
  p.hurt = p.recoil = p.down = p.reveal = p.land = 0;
  p.leap_t = p.leap_n = 0;
  p.blizzard_t = p.flame_t = p.tramp_t = 0;
  p.amp = 0.0f;
  p.sq = p.sq_v = 0.0f;
  p.pull_x = p.pull_z = 0.0f;
  p.hot = 0;                     // (0.9) nothing burns them
  p.burn_cd = 0;
  p.dash_hit = 0;                // (0.10) no dash of Lesto in progress
  p.dash_boss = 0;
  p.draft = p.draft_last = 0;    // (0.11) no updraft carrying them, none to wait for
  p.draft_cd = 0;
  p.rain_t = 0;                  // (0.11) no rain of lightning of Nembo
  p.orbit_t = 0;                 // (0.12) nor the rings of Anello round him
  p.roll_t = p.iced = p.chill_t = 0;   // (0.13) nor the avalanche of Rotolo; out of the ice and of the snow
  p.held = p.surge_t = 0;               // (0.14) nor in the arms of a tentacle, nor the wave of Marea
  p.held_by = 0;
}

namespace {

const int LEAP_FRAMES = 33;
const float TRAMP_VY = 10.0f, TRAMP_SPEED = 5.6f;
const float PULL_EDGE = 0.5f;         // (0.8) a pull towards a point stops this short of a ravine on its way

Vec3 muzzle(const Player& p, float yaw) { return p.pos + dir_yaw(yaw) * 0.42f + v3(0, 0.85f, 0); }


// Does the player's circle fit at (x, z) without touching obstacles, in the right zone (and not
// over the cenote)?
bool spot_ok(Game& g, Vec3 c, int zone, float feet) {
  int cx, cz;
  if (!level_cell(&g.L, c.x, c.z, &cx, &cz)) return false;
  if (zone >= 0 && g.L.zone[cz][cx] != zone) return false;
  if (g.L.cell[cz][cx] == C_WATER || g.L.cell[cz][cx] == C_PIT) return false;
  if (cell_hot(g.L.cell[cz][cx])) return false;      // (0.9) never on the lava, the acid or the crust
  if (g.L.draft_at[cz][cx]) return false;            // (0.11) nor on an updraft (it would launch them at once)
  const float top = level_stand_top(&g.L, cx, cz);
  if (top > feet + PL_STEP + 0.01f) return false;
  if (!level_body_ok(&g.L, c.x, c.z, top, PL_R, PL_STEP, BODY_WALK)) return false;
  if (g.boss.alive && !g.boss.under && dist2d(c, g.boss.pos) < boss_r(g) + PL_R + 0.2f) return false;
  return true;
}

// A free spot near ref: for a player coming back into play (never on the cenote nor next to it).
Vec3 free_spot_near(Game& g, Vec3 ref) {
  static const float OFF[8][2] = { { 1.1f, 0 }, { -1.1f, 0 }, { 0, 1.1f }, { 0, -1.1f },
                                   { 0.85f, 0.85f }, { -0.85f, 0.85f }, { 0.85f, -0.85f }, { -0.85f, -0.85f } };
  const int zone = level_zone_at(&g.L, ref.x, ref.z);
  for (int k = 0; k < 8; ++k) {
    const Vec3 c = v3(ref.x + OFF[k][0], 0.0f, ref.z + OFF[k][1]);
    if (!spot_ok(g, c, zone, 0.0f) || level_pit_near(&g.L, c.x, c.z, PL_R + 0.6f)) continue;
    if (level_ground(&g.L, c.x, c.z, 0.0f, PL_STEP) != 0.0f) continue;
    if (!walk_clear(g, v3(ref.x, 0, ref.z), c, PL_R, false)) continue;
    return c;
  }
  return v3(ref.x, 0.0f, ref.z);
}

// Puts the player next to the nearest standing teammate; false if there is nobody.
bool place_near_group(Game& g, int i) {
  Player& p = g.pl[i];
  int best = -1;
  float bd = 1e30f;
  // During the fight you come back only next to someone who is in the zone (never past a gate).
  const bool in_zone = g.phase == PH_FIGHT;
  Vec3 pos = p.pos;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (j == i || !q.active || !q.alive || q.leap_n > 0) continue;
    if (in_zone && level_zone_at(&g.L, q.pos.x, q.pos.z) != g.zone) continue;
    const float d = dist2d(q.pos, p.pos);
    if (d >= bd) continue;
    const Vec3 c = free_spot_near(g, q.pos);
    if (level_pit_near(&g.L, c.x, c.z, PL_R + 0.6f)) continue;   // teammate at the cenote's edge: another one, or retry
    bd = d;
    best = j;
    pos = c;
  }
  if (best < 0) return false;
  const Player& ref = g.pl[best];
  pos.y = level_ground(&g.L, pos.x, pos.z, ref.pos.y, PL_STEP);
  reset_body(p, pos);
  p.yaw = ref.yaw;
  burst(g, v3(pos.x, pos.y + 0.6f, pos.z), 12, i, 3.0f);
  return true;
}

void respawn_player(Game& g, int i) {
  Player& p = g.pl[i];
  if (g.duel.on) {                                       // (0.15) Contro: in the base of their team
    duel_respawn(g, i);
    return;
  }
  if (!place_near_group(g, i)) {
    p.respawn = 1;     // no free teammate right now (in the air, out of the zone): try again
    return;
  }
  p.hp = p.hp_max * RESPAWN_HP;
  p.invuln = INVULN_FRAMES;
  ev_sound(g, SND_REVIVE, p.pos);
  plat_log("giocatore %d di nuovo in gioco", i + 1);
}

// Nobody moves away from the group further than the camera can frame.
void span_clamp(Game& g, int i, float* nx, float* nz) {
  if (g.duel.on) return;  // (0.15) Contro: the camera stands still, the arena is all in it
  if (g.net) return;      // in a LAN game (0.5.4) each has their own camera: no limit (the gates keep all in the zone)
  float mnx = 1e30f, mxx = -1e30f, mnz = 1e30f, mxz = -1e30f;
  int n = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (j == i || !q.active || !q.alive) continue;
    mnx = fminf(mnx, q.pos.x); mxx = fmaxf(mxx, q.pos.x);
    mnz = fminf(mnz, q.pos.z); mxz = fmaxf(mxz, q.pos.z);
    n++;
  }
  if (!n) return;
  const Player& p = g.pl[i];
  const float lox = mxx - SPAN_X, hix = mnx + SPAN_X, loz = mxz - SPAN_Z, hiz = mnz + SPAN_Z;
  if (*nx > hix) *nx = p.pos.x > hix ? fminf(*nx, p.pos.x) : hix;
  if (*nx < lox) *nx = p.pos.x < lox ? fmaxf(*nx, p.pos.x) : lox;
  if (*nz > hiz) *nz = p.pos.z > hiz ? fminf(*nz, p.pos.z) : hiz;
  if (*nz < loz) *nz = p.pos.z < loz ? fmaxf(*nz, p.pos.z) : loz;
}

void boss_push(Game& g, float* x, float* z, float r) {
  if (!g.boss.alive || g.boss.under) return;      // (0.7) under the ground nobody bumps into it
  const float dx = *x - g.boss.pos.x, dz = *z - g.boss.pos.z, d = sqrtf(dx * dx + dz * dz), min = boss_r(g) + r;
  if (d >= min) return;
  if (d < 1e-4f) { *z += min; return; }
  *x = g.boss.pos.x + dx / d * min;
  *z = g.boss.pos.z + dz / d * min;
}

// The body of the boss shoves a hero at (*x, *z) out of it (boss_push). (0.10) On the maps whose style guards its holes
// (MapStyleDef::pit_guard: Mercury) never into one, as the other pushes (push_falls): the shove stops there, and the hero
// stays where their own step takes them (they walk out of its body). Elsewhere as before (docs/PIANO.md: at 1.0 everywhere,
// with a new reference).
void boss_shove(Game& g, float* x, float* z) {
  float nx = *x, nz = *z;
  boss_push(g, &nx, &nz, PL_R);
  if (push_falls(g, *x, *z, nx, nz)) return;
  *x = nx;
  *z = nz;
}

Shot* fire_shot(Game& g, int i, int kind, float yaw, float speed, float range, float dmg, float r, bool special) {
  Player& p = g.pl[i];
  Vec3 m = muzzle(p, yaw);
  const Vec3 chest = p.pos + v3(0, 0.85f, 0);
  float ht;
  int hx, hz;
  if (level_trace(&g.L, chest, m, &ht, &hx, &hz)) {          // barrel inside an obstacle: shot fizzles out...
    // ...(0.6) unless it is something to break: a target of the zone's task, a crate, the capsule.
    // Pressed against it, the shot starts right in front of it and hits it like any other.
    const int d = hx >= 0 && hz >= 0 && hx < g.L.W && hz < g.L.H ? g.L.dyn_at[hz][hx] : -1;
    if (d < 0 || g.L.dyn[d].hp <= 0.0f) {
      burst(g, m, 2, PC_WHITE, 1.2f);
      return 0;
    }
    m = chest + (m - chest) * (ht > 0.05f ? ht - 0.05f : 0.0f);
  }
  Shot* s = shot_new(g, kind, i, m, dir_yaw(yaw) * speed);
  if (!s) return 0;
  s->left = range;
  s->dmg = pl_dmg(g, p, dmg);                     // 0.6: more at every level of the hero
  s->r = r;
  s->special = special;
  if (!special) card_shot_mods(g, i, s);          // cards: damage, PERFORANTE, RIMBALZO, combos
  return s;
}

// (0.11) A flash of Nembo's lightning from a to b (SK_BOLT: seen for BOLT_FRAMES frames, the damage is done already).
void bolt_flash(Game& g, int owner, Vec3 a, Vec3 b) {
  Shot* s = shot_new(g, SK_BOLT, owner, a, v3(0.0f, 0.0f, 0.0f));
  if (s) s->dest = b;
}

// (0.11) Nembo's bolt (the normal shot). The first one it strikes: the nearest monster (or the boss) whose body is within his
// range in the fan of the aim (half its width on each side), with no wall between his hand and it; then it jumps to the nearest
// other one within NEMBO_HOP of the last (body to body, no wall between them), never twice the same, as many in all as
// pl_chain_n (CATENA LUNGA: 4). NEMBO_DMG_FIRST to the first, NEMBO_DMG_HOP to the others (COLPI PESANTI +25%, more at every
// level: pl_dmg), charging the special as the shots do; the boss with its eye shut loses them (damage_boss). With nobody in the
// fan it goes straight along the aim to the first wall within his range: a crate, a target of the task it meets there takes
// the first hit. The flashes (SK_BOLT): from his hand to the first, from each to the next.
void nembo_bolt(Game& g, int i, float yaw) {
  Player& p = g.pl[i];
  const float range = pl_range(p), half = CHARS[p.ch].aim_w * 0.5f, heavy = has_card(p, CA_PESANTI) ? 1.25f : 1.0f;
  const Vec3 hand = muzzle(p, yaw);
  const int BOSS_T = MAX_MONSTERS;                 // the boss among the candidates: after the monsters
  auto alive_t = [&](int t) {
    if (t == BOSS_T) return g.boss.alive && !g.boss.under;
    const Monster& m = g.mo[t];
    return m.alive && m.rise == 0 && !m.under && m.flee == 0;
  };
  auto at_t = [&](int t) { return t == BOSS_T ? g.boss.pos + v3(0.0f, 1.4f, 0.0f) : monster_center(g.mo[t]); };
  auto r_t = [&](int t) { return t == BOSS_T ? boss_r(g) : monster_r(g.mo[t]); };
  // The first: in the fan, within range of the body's edge, in sight.
  int first = -1;
  float bd = 1e30f;
  for (int t = 0; t <= BOSS_T; ++t) {
    if (!alive_t(t)) continue;
    const Vec3 c = at_t(t);
    const float dx = c.x - p.pos.x, dz = c.z - p.pos.z, d = sqrtf(dx * dx + dz * dz), r = r_t(t);
    if (d - r > range || d >= bd) continue;
    if (d > r + 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - yaw)) > half + r / d) continue;
    if (level_blocked(&g.L, hand, c)) continue;
    bd = d;
    first = t;
  }
  if (first < 0) {
    // Nobody: straight along the aim, to the first wall within range (a crate or a target there takes the hit).
    const Vec3 d = dir_yaw(yaw);
    Vec3 end = hand + d * range;
    float t;
    int hx, hz;
    if (level_trace(&g.L, hand, end, &t, &hx, &hz)) {
      end = hand + (end - hand) * t;
      const int dc = hx >= 0 && hz >= 0 && hx < g.L.W && hz < g.L.H ? g.L.dyn_at[hz][hx] : -1;
      const float dmg = pl_dmg(g, p, NEMBO_DMG_FIRST * heavy);
      if (dc >= 0 && g.L.dyn[dc].type == C_BREAK) crate_damage(g, dc, dmg, hand);
      if (dc >= 0 && g.L.dyn[dc].type == C_TARGET) task_target_damage(g, dc, dmg, i, true);
    }
    bolt_flash(g, i, hand, end);
    burst(g, end, 3, PC_LIGHTNING, 1.5f);
    return;
  }
  uint64_t used = 0;
  bool used_boss = false;
  int cur = first, n = 0;
  Vec3 from = hand;
  const int chain = pl_chain_n(p);
  while (cur >= 0) {
    const Vec3 c = at_t(cur);
    const Vec3 dir = dist2d(from, c) > 1e-3f ? normalize(v3(c.x - from.x, 0.0f, c.z - from.z)) : dir_yaw(yaw);
    const float dmg = pl_dmg(g, p, (n == 0 ? NEMBO_DMG_FIRST : NEMBO_DMG_HOP) * heavy);
    bolt_flash(g, i, from, c);
    if (cur == BOSS_T) {
      used_boss = true;
      damage_boss(g, dmg, i, true);
    } else {
      used |= 1ull << cur;
      damage_monster(g, cur, dmg, i, dir, 0.4f, true);
    }
    burst(g, c, 3, PC_LIGHTNING, 2.0f);
    if (++n >= chain) break;
    // The next: the nearest other one within NEMBO_HOP of this one (body to body), in sight of it.
    int next = -1;
    float nd = 1e30f;
    for (int t = 0; t <= BOSS_T; ++t) {
      if (!alive_t(t) || (t == BOSS_T ? used_boss : ((used >> t) & 1u) != 0)) continue;
      const Vec3 q = at_t(t);
      const float d = dist2d(q, c) - r_t(t) - (cur == BOSS_T ? boss_r(g) : 0.0f);
      if (d > NEMBO_HOP || d >= nd || level_blocked(&g.L, c, q)) continue;
      nd = d;
      next = t;
    }
    from = c;
    cur = next;
  }
}

// (0.12) The rings round Anello (the special), while Player::orbit_t runs: every ORBIT_EVERY frames whoever has their body in the
// band of the rings or within it takes ORBIT_DMG (more at every level; it does not charge the special), the boss and the targets
// of the task too; and at every frame the shots of the monsters and of the bosses that come within the rings, lower than his
// head and a little more, end there.
void update_orbit(Game& g, int i) {
  Player& p = g.pl[i];
  const bool strike = p.orbit_t % ORBIT_EVERY == 0;
  p.orbit_t--;
  if (!p.alive) return;
  for (int k = 0; k < MAX_SHOTS; ++k) {
    Shot& s = g.sh[k];
    if (!s.alive || (s.owner >= 0 && duel_mates(g, i, s.owner)) || s.kind == SK_BOLT || dist2d(s.pos, p.pos) > ORBIT_R + s.r * 0.3f || s.pos.y > p.pos.y + 2.0f) continue;
    s.alive = false;
    burst(g, s.pos, 5, PC_SNOW, 2.5f);
    ev_sound(g, SND_CRATE_HIT, s.pos);
  }
  if (!strike) return;
  const float dmg = pl_dmg(g, p, ORBIT_DMG);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || dist2d(m.pos, p.pos) > ORBIT_R + monster_r(m)) continue;
    const float d = fmaxf(dist2d(m.pos, p.pos), 0.01f);
    damage_monster(g, k, dmg, i, v3((m.pos.x - p.pos.x) / d, 0.0f, (m.pos.z - p.pos.z) / d), 1.0f, false);
    burst(g, v3(m.pos.x, m.pos.y + 0.6f, m.pos.z), 2, PC_SNOW, 1.8f);
  }
  if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p.pos) < boss_r(g) + ORBIT_R) damage_boss(g, dmg, i, false);
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int k = 0; k < zd.ntargets; ++k) {
    const DynCell& dc = g.L.dyn[zd.target[k]];
    if (dc.hp > 0.0f && dist2d(cell_center(&g.L, dc.cx, dc.cz), p.pos) < ORBIT_R + 0.5f) task_target_damage(g, zd.target[k], dmg, i, false);
  }
}

// (0.11) Nembo's rain of lightning (the special), while Player::rain_t runs: a bolt every NEMBO_RAIN_EVERY frames
// (NEMBO_RAIN_BOLTS in all, the first at once) on the circle of rain_r at rain_at: every monster whose body is in it (flying
// too, not under the ground or the clouds), the boss, the targets of the task take NEMBO_RAIN_DMG each (more at every level;
// it does not charge the special); with FULMINI STORDENTI the monsters stand stunned NEMBO_STUN frames (monster_stun: not the
// mini-bosses). The flash falls from the sky on a point of the circle (the same points every time: no number of the
// generator).
void update_rain(Game& g, int i) {
  Player& p = g.pl[i];
  const bool strike = p.rain_t % NEMBO_RAIN_EVERY == 0;
  const int n = NEMBO_RAIN_BOLTS - p.rain_t / NEMBO_RAIN_EVERY;      // which bolt (0 the first) when it strikes
  p.rain_t--;
  if (!strike) return;
  const Vec3 c = p.rain_at;
  const float r = p.rain_r, dmg = pl_dmg(g, p, NEMBO_RAIN_DMG);
  const bool stun = has_card(p, CA_FULMINI_STORDENTI);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || dist2d(m.pos, c) > r + monster_r(m)) continue;
    Vec3 dir = v3(m.pos.x - c.x, 0.0f, m.pos.z - c.z);
    dir = length(dir) > 1e-3f ? normalize(dir) : v3(0.0f, 0.0f, 0.0f);
    damage_monster(g, k, dmg, i, dir, 0.5f, false);
    if (stun && m.alive) monster_stun(g, k, NEMBO_STUN);
  }
  if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, c) <= r + boss_r(g)) damage_boss(g, dmg, i, false);
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int k = 0; k < zd.ntargets; ++k) {
    const DynCell& dc = g.L.dyn[zd.target[k]];
    if (dc.hp > 0.0f && dist2d(cell_center(&g.L, dc.cx, dc.cz), c) <= r + 0.5f) task_target_damage(g, zd.target[k], dmg, i, false);
  }
  const float a = 2.4f * (float)n, rr = r * 0.25f * (float)(n % 3);
  const Vec3 hit = v3(c.x + d_cos(a) * rr, c.y + 0.1f, c.z + d_sin(a) * rr);
  bolt_flash(g, i, hit + v3(0.4f, 9.0f, -0.6f), hit);
  burst(g, hit, 6, PC_LIGHTNING, 3.0f);
  puff(g, hit, PK_PUFF, PC_CLOUD, v3(0.0f, 1.2f, 0.0f), 1.0f, 18);
  add_shake(g, 0.05f);
  ev_sound(g, SND_THUNDER, hit);
}

void attack_normal(Game& g, int i, float yaw) {
  Player& p = g.pl[i];
  const CharDef& cd = CHARS[p.ch];
  const float range = pl_range(p);
  p.ammo -= cd.ammo_cost;
  if (p.ammo < cd.ammo_cost) p.locked = true;    // empty bar: wait until it is full again
  p.fire_cd = cd.fire_frames;
  p.reload_wait = pl_reload_wait(p);
  p.yaw = yaw;
  p.aim_hold = 18;
  p.recoil = 6;
  p.reveal = 60;
  switch (p.ch) {
    case CH_ASTRO:
      p.burst_left = pl_burst_n(p);              // 3 (RAFFICA LUNGA: 4)
      p.burst_cd = 0;
      p.burst_yaw = yaw;
      p.sq_v -= 0.6f;
      break;
    case CH_MOCHI: {
      // Five shards over the fan (SETTE SCHEGGE: seven, in the same fan).
      const int n = pl_shards_n(p);
      for (int k = 0; k < n; ++k)
        fire_shot(g, i, SK_SHARD, yaw + cd.aim_w * ((float)k / (float)(n - 1) - 0.5f), 15.0f, range, 9.0f, 0.12f, false);
      p.sq_v -= 1.2f;
      ev_sound(g, SND_SHARD, p.pos);
      break;
    }
    case CH_MARZIO: {
      // Three snowballs together, spread over the fan: left, center, right (QUARTA PALLA: four).
      const int n = pl_frost_n(p);
      if (n == 3) {
        for (int k = 1; k >= -1; --k) fire_shot(g, i, SK_FROST, yaw + cd.aim_w * 0.5f * (float)k, 14.0f, range, 6.0f, 0.16f, false);
      } else {
        for (int k = 0; k < n; ++k)
          fire_shot(g, i, SK_FROST, yaw + cd.aim_w * (0.5f - (float)k / (float)(n - 1)), 14.0f, range, 6.0f, 0.16f, false);
      }
      p.sq_v -= 0.8f;
      ev_sound(g, SND_FROST, p.pos);
      break;
    }
    case CH_ZOLFO: {
      Shot* s = fire_shot(g, i, SK_FLAME, yaw + rng_s(g) * 0.12f, 9.5f, range, 4.5f, 0.18f, false);
      (void)s;
      ev_sound(g, SND_FLAME, p.pos);
      p.flame_t = 8;
      p.recoil = 2;
      break;
    }
    case CH_LESTO:
      // (0.10) A burst of LESTO_DROPS drops of quicksilver, straight along the aim (player_update fires them).
      p.burst_left = LESTO_DROPS;
      p.burst_cd = 0;
      p.burst_yaw = yaw;
      p.sq_v -= 0.4f;
      ev_sound(g, SND_LESTO_SHOT, p.pos);
      break;
    case CH_MAREA: {
      // (0.14) Three bubbles over the fan of the aim, slow and wide (update_bubble).
      const float w = has_card(p, CA_BOLLE_GRANDI) ? 1.4f : 1.0f;
      for (int k = 0; k < SEA_BUBBLE_N; ++k)
        fire_shot(g, i, SK_BUBBLE, yaw + ((float)k / (float)(SEA_BUBBLE_N - 1) - 0.5f) * cd.aim_w, SEA_BUBBLE_V, range, SEA_BUBBLE_DMG, SEA_BUBBLE_R * w, false);
      ev_sound(g, SND_BUBBLE, p.pos);
      break;
    }
    case CH_ROTOLO:
      // (0.13) The lump of ice that shatters where it ends (update_lump).
      fire_shot(g, i, SK_LUMP, yaw, LUMP_V, range, LUMP_DMG, 0.24f, false);
      p.sq_v -= 0.8f;
      ev_sound(g, SND_LUMP, p.pos);
      break;
    case CH_ANELLO: {
      // (0.12) The ring that comes back (DUE ANELLI: two of them, a little apart, a little lighter).
      const bool two = has_card(p, CA_DUE_ANELLI);
      for (int k = two ? -1 : 0; k <= (two ? 1 : 0); k += 2) {
        Shot* s = fire_shot(g, i, SK_RING, yaw + BOOM_FAN * (float)k, BOOM_V, range, BOOM_DMG * (two ? BOOM_TWO_K : 1.0f), pl_boomerang_r(p), false);
        if (s) s->target = 0;
        if (!two) break;
      }
      p.sq_v -= 0.6f;
      ev_sound(g, SND_ANELLO_SHOT, p.pos);
      break;
    }
    case CH_NEMBO:
      // (0.11) The bolt that jumps from monster to monster (nembo_bolt), at once.
      nembo_bolt(g, i, yaw);
      p.sq_v -= 0.5f;
      ev_sound(g, SND_NEMBO_SHOT, p.pos);
      break;
  }
}

// (0.10) The ground a body of radius r stands on at (x, z): the highest top within it that it can stand on, at most a step
// above `feet` (level_ground for the whole body, not only for the foot: whoever is leaving a platform or a block stands on
// it until the body is off it, as whoever walks off its edge falls only beyond it).
float body_ground(const Level* L, float x, float z, float feet, float r) {
  const float px = x + (float)L->W * 0.5f, pz = z + (float)L->H;
  const int x0 = (int)floorf(px - r), x1 = (int)floorf(px + r), z0 = (int)floorf(pz - r), z1 = (int)floorf(pz + r);
  float top = 0.0f;
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx) {
      const float qx = clampf(px, (float)cx, (float)cx + 1.0f) - px, qz = clampf(pz, (float)cz, (float)cz + 1.0f) - pz;
      if (qx * qx + qz * qz >= r * r) continue;
      const float t = level_stand_top(L, cx, cz);
      if (t <= feet + PL_STEP + 0.001f && t > top) top = t;
    }
  return top;
}

}  // namespace (dash_target is shared with the bots: game_int.h)

// (0.10) Lesto: where the dash ends, along yaw up to pl_dash_len: the farthest point of the zone it gets to in a straight
// line where he can stand without burning (not on the lava, the acid, the crust while the lava is up, a pool). His way at
// the height of his feet, as he walks: off a platform or a block he comes down, up he goes a step at most; a wall, a rock,
// a hole, what stands higher than a step, the camera's limit stop it before. Over what burns the dash passes (nothing
// touches him then).
Vec3 dash_target(Game& g, int i, float yaw) {
  const Player& p = g.pl[i];
  const Vec3 d = dir_yaw(yaw);
  const int zone = level_zone_at(&g.L, p.pos.x, p.pos.z) >= 0 ? level_zone_at(&g.L, p.pos.x, p.pos.z) : g.zone;
  const float len = pl_dash_len(p);
  float feet = level_ground(&g.L, p.pos.x, p.pos.z, p.pos.y, PL_STEP);   // (in a jump: the ground under him, as update_dash)
  Vec3 best = p.pos;
  for (float k = 0.25f; k <= len + 1e-3f; k += 0.25f) {
    const Vec3 c = v3(p.pos.x + d.x * k, 0.0f, p.pos.z + d.z * k);
    if (level_zone_at(&g.L, c.x, c.z) != zone) break;
    float nx = c.x, nz = c.z;
    span_clamp(g, i, &nx, &nz);
    if (nx != c.x || nz != c.z) break;
    feet = body_ground(&g.L, c.x, c.z, feet, PL_R);
    if (!level_body_ok(&g.L, c.x, c.z, feet, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) break;
    const float y = level_ground(&g.L, c.x, c.z, feet, PL_STEP);
    if (hot_ground(g, c.x, c.z) != HOT_NONE || pools_at(g, v3(c.x, y, c.z), true) != 0) continue;
    if (!level_body_ok(&g.L, c.x, c.z, y, PL_R, PL_STEP, BODY_WALK | BODY_PIT)) continue;
    best = v3(c.x, y, c.z);
  }
  return best;
}

namespace {

// Distance on the ground from q to the stretch a-b.
float seg_dist(Vec3 a, Vec3 b, Vec3 q) {
  const float ex = b.x - a.x, ez = b.z - a.z, l2 = ex * ex + ez * ez;
  float t = l2 > 1e-8f ? ((q.x - a.x) * ex + (q.z - a.z) * ez) / l2 : 0.0f;
  t = clampf(t, 0.0f, 1.0f);
  const float dx = a.x + ex * t - q.x, dz = a.z + ez * t - q.z;
  return sqrtf(dx * dx + dz * dz);
}

// Mochi: where the special's leap lands (never inside an obstacle, in water or past a gate).
Vec3 leap_target(Game& g, const Player& p, float yaw) {
  const Vec3 d = dir_yaw(yaw);
  const float want = p.aiming ? fmaxf(1.5f, p.aim_k * CHARS[CH_MOCHI].sp_range) : 4.5f;
  const int zone = level_zone_at(&g.L, p.pos.x, p.pos.z) >= 0 ? level_zone_at(&g.L, p.pos.x, p.pos.z) : g.zone;
  for (float k = want; k > 0.0f; k -= 0.25f) {
    Vec3 c = p.pos + d * k;
    float nx = c.x, nz = c.z;
    span_clamp(g, (int)(&p - g.pl), &nx, &nz);
    if (nx != c.x || nz != c.z) continue;
    const float top = level_ground(&g.L, c.x, c.z, 9.0f, 0.0f);
    if (top > CRATE_H + 0.01f) continue;
    if (!spot_ok(g, c, zone, top)) continue;
    c.y = top;
    return c;
  }
  return p.pos;
}

void special(Game& g, int i, float yaw) {
  Player& p = g.pl[i];
  const CharDef& cd = CHARS[p.ch];
  const Vec3 dash_to = p.ch == CH_LESTO ? dash_target(g, i, yaw) : p.pos;   // (0.10) Lesto: where his dash would end
  if (p.ch == CH_LESTO && dist2d(dash_to, p.pos) < DASH_MIN) return;      // ...nowhere: no dash, and the charge stays
  p.charge = 0.0f;
  p.yaw = yaw;
  p.aim_hold = 24;
  p.reveal = 60;
  p.recoil = 8;
  p.sq_v += 2.0f;
  plat_log("giocatore %d: speciale di %s", i + 1, cd.name);
  switch (p.ch) {
    case CH_ASTRO: {
      // Three rockets: left, centre, right (QUARTO RAZZO: four, two per side).
      const int n = pl_rockets_n(p);
      for (int j = 0; j < n; ++j) {
        const float a = n == 3 ? yaw + 0.55f * (float)(j - 1) : yaw + 0.55f * ((float)j - 0.5f * (float)(n - 1));
        Shot* s = shot_new(g, SK_ROCKET, i, p.pos + v3(0, 1.1f, 0) + dir_yaw(a) * 0.3f, dir_yaw(a) * 6.5f);
        if (!s) break;
        s->left = 190.0f;
        s->dmg = pl_dmg(g, p, 40.0f);
        s->r = 0.3f;
        s->special = true;
        s->yaw = a;
      }
      burst(g, p.pos + v3(0, 1.2f, 0), 10, PC_GREY, 3.0f);   // rocket smoke
      ev_sound(g, SND_ROCKET, p.pos);
      break;
    }
    case CH_MOCHI:
      p.leap_a = p.pos;
      p.leap_b = leap_target(g, p, yaw);
      p.leap_t = 0;
      p.leap_n = LEAP_FRAMES;
      p.grounded = false;
      p.tramp_t = 0;
      for (int k = 0; k < 6; ++k) puff(g, p.pos + v3(0, 0.2f, 0), PK_PUFF, PC_EARTH, rng_vec(g, 2.0f, 0.8f, 0.0f, 2.0f), 1.0f, 20);
      ev_sound(g, SND_LEAP, p.pos);
      break;
    case CH_MARZIO:
      p.blizzard_t = 240;
      ev_sound(g, SND_BLIZZARD, p.pos);
      for (int k = 0; k < 16; ++k) {
        const float a = D_TWO_PI * (float)k / 16.0f;
        puff(g, p.pos + v3(0, 0.8f, 0), PK_SNOW, PC_SNOW, v3(d_cos(a) * 6.0f, 1.0f, d_sin(a) * 6.0f), 1.2f, 30);
      }
      break;
    case CH_ZOLFO: {
      const float dist = p.aiming ? fmaxf(2.0f, p.aim_k * cd.sp_range) : 6.0f;
      const Vec3 start = p.pos + v3(0, 1.1f, 0) + dir_yaw(yaw) * 0.3f;
      const int half = pl_lava_n(p) / 2;            // five bubbles (SETTE BOLLE: seven, a wider fan)
      for (int k = -half; k <= half; ++k) {
        const float a = yaw + 0.2f * (float)k, d = dist * (1.0f - 0.08f * fabsf((float)k));
        Vec3 dest = p.pos + dir_yaw(a) * d;
        dest.y = level_ground(&g.L, dest.x, dest.z, 9.0f, 0.0f);
        const float T = lob_time(g, 0.62f + 0.05f * fabsf((float)k));     // (0.7) as high on every planet
        const Vec3 vel = v3((dest.x - start.x) / T, (dest.y - start.y + 0.5f * grav(g) * T * T) / T, (dest.z - start.z) / T);
        Shot* s = shot_new(g, SK_LAVA, i, start, vel);
        if (!s) break;
        s->dmg = pl_dmg(g, p, 50.0f);
        s->r = 0.22f;
        s->special = true;
        s->dest = dest;
      }
      p.flame_t = 14;
      for (int k = 0; k < 8; ++k) puff(g, start, PK_FLAME, PC_FIRE, rng_vec(g, 2.0f, 3.0f, 0.0f, 2.0f), 1.0f, 16);
      ev_sound(g, SND_ERUPT, p.pos);
      ev_sound(g, SND_LAVA, p.pos);
      break;
    }
    case CH_LESTO:
      // (0.10) The dash: along the ground to dash_target in DASH_FRAMES frames, through the monsters (update_dash); as in
      // Mochi's leap (leap_*) nothing hits him meanwhile.
      p.leap_a = p.pos;
      p.leap_b = dash_to;
      p.leap_t = 0;
      p.leap_n = DASH_FRAMES;
      p.dash_hit = 0;
      p.dash_boss = 0;
      p.tramp_t = 0;
      p.kx = p.kz = 0.0f;
      for (int k = 0; k < 6; ++k) puff(g, p.pos + v3(0, 0.3f, 0), PK_PUFF, PC_QUICKSILVER, rng_vec(g, 1.5f, 0.4f, 0.0f, 1.5f), 0.8f, 16);
      ev_sound(g, SND_LESTO_DASH, p.pos);
      plat_log("giocatore %d: scatto di %.1f m", i + 1, (double)dist2d(p.leap_a, p.leap_b));
      break;
    case CH_MAREA:
      // (0.14) The wave: from where she stands, a circle that grows (surge_step).
      p.surge_t = 1;
      p.surge_at = p.pos;
      p.surge_pl = 0;
      p.dash_hit = 0;
      p.dash_boss = 0;
      p.sq_v -= 2.0f;
      if (has_card(p, CA_ACQUA_CHIARA)) pool_new(g, p.pos, CLEAR_R, CLEAR_T, POOL_CLEAR);
      ev_sound(g, SND_SURGE, p.pos);
      break;
    case CH_ROTOLO:
      // (0.13) The avalanche: he rolls up and goes (roll_steer, roll_step).
      p.roll_t = ROLL_FRAMES + (has_card(p, CA_VALANGA_LUNGA) ? ROLL_LONG : 0);
      p.roll_yaw = yaw;
      p.dash_hit = 0;
      p.dash_boss = 0;
      p.burst_left = 0;
      p.sq_v -= 2.0f;
      ev_sound(g, SND_ROLL, p.pos);
      break;
    case CH_ANELLO:
      // (0.12) The rings turn round him for five seconds (update_orbit).
      p.orbit_t = ORBIT_FRAMES;
      p.sq_v -= 1.0f;
      ev_sound(g, SND_ANELLO_ORBIT, p.pos);
      break;
    case CH_NEMBO: {
      // (0.11) The rain of lightning on the circle of the aim (as far as the stick says, as the lava of Zolfo; GRANDE PIOGGIA:
      // +40% wider): its bolts in update_rain, the first at once.
      const float dist = p.aiming ? fmaxf(2.0f, p.aim_k * cd.sp_range) : 5.0f;
      Vec3 c = p.pos + dir_yaw(yaw) * dist;
      c.y = level_ground(&g.L, c.x, c.z, 9.0f, 0.0f);
      p.rain_at = c;
      p.rain_r = pl_sp_w(p);
      p.rain_t = NEMBO_RAIN_BOLTS * NEMBO_RAIN_EVERY;
      ev_sound(g, SND_NEMBO_RAIN, c);
      plat_log("giocatore %d: pioggia di fulmini a %.1f m, cerchio di %.1f m", i + 1, (double)dist, (double)p.rain_r);
      break;
    }
  }
  card_special_used(g, i);         // SPECIALE GENEROSO
}

// (0.11) Jupiter: is p (where a hero carried by an updraft lands) safe ground of the zone? Their whole body on cells of the
// zone one stands on at ground level (no hole within half a metre, nothing that burns, no trampoline, no updraft, no block,
// no wall), no pool, cobweb or circle of a blow still to come, no lane or sector marked, not in the body of the boss nor of a
// mini-boss.
bool land_safe(const Game& g, Vec3 p, int zone) {
  static const float OFF[5][2] = { { 0.0f, 0.0f }, { PL_R, 0.0f }, { -PL_R, 0.0f }, { 0.0f, PL_R }, { 0.0f, -PL_R } };
  for (const auto& o : OFF) {
    int cx, cz;
    if (!level_cell(&g.L, p.x + o[0], p.z + o[1], &cx, &cz) || g.L.zone[cz][cx] != zone) return false;
    const uint8_t c = g.L.cell[cz][cx];
    if (g.L.draft_at[cz][cx] || c == C_TRAMP || c == C_PIT || c == C_WATER || c == C_DEN || cell_hot(c)) return false;
  }
  if (!level_body_ok(&g.L, p.x, p.z, 0.0f, PL_R, PL_STEP, BODY_WALK | BODY_PIT) || level_pit_near(&g.L, p.x, p.z, PL_R + 0.5f)) return false;
  const Boss& b = g.boss;
  if (b.alive && !b.under && dist2d(p, b.pos) < boss_r(g) + PL_R + 0.3f) return false;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (m.alive && m.elite && !m.under && dist2d(p, m.pos) < monster_r(m) + PL_R + 0.3f) return false;
  }
  for (int k = 0; k < MAX_MARKERS; ++k) {
    const Marker& m = g.mk[k];
    if (!m.alive) continue;
    const float d = dist2d(p, m.pos);
    if ((m.kind == MK_LOB || m.kind == MK_POOL || m.kind == MK_WEB) && d < m.r + PL_R + 0.2f) return false;
    if (m.kind == MK_SWEEP && d < m.r + PL_R + 0.3f) {
      const float half = marker_sweep_half(m) + 0.2f;
      if (d < 0.5f || fabsf(d_wrap_pi(yaw_of(p.x - m.pos.x, p.z - m.pos.z) - m.yaw)) < half + PL_R / d) return false;
    }
    if (m.kind == MK_LANE) {
      const Vec3 u = dir_yaw(m.yaw);
      const float vx = p.x - m.pos.x, vz = p.z - m.pos.z, along = vx * u.x + vz * u.z, across = vx * u.z - vz * u.x;
      if (along > -PL_R - 0.2f && along < m.len + PL_R + 0.2f && fabsf(across) < m.r + PL_R + 0.2f) return false;
    }
  }
  return true;
}

// (0.11) The updraft k takes hero i: its flight from where they are to where it lands (draft_landing) in DRAFT_FRAMES frames,
// from the next step (update_draft: as Mochi's leap, nothing hits them, no wind pushes them).
void draft_take(Game& g, int i, int k) {
  Player& p = g.pl[i];
  p.leap_a = p.pos;
  p.leap_b = draft_landing(g, k);
  p.leap_t = 0;
  p.leap_n = DRAFT_FRAMES;
  p.draft = (uint8_t)(k + 1);
  p.grounded = false;
  p.tramp_t = 0;
  p.vy = 0.0f;
  p.kx = p.kz = 0.0f;
  p.pull_x = p.pull_z = 0.0f;
  if (dist2d(p.leap_a, p.leap_b) > 0.1f) p.yaw = yaw_of(p.leap_b.x - p.leap_a.x, p.leap_b.z - p.leap_a.z);
  p.sq_v += 3.0f;
  for (int j = 0; j < 6; ++j) {
    const float a = D_TWO_PI * (float)j / 6.0f;
    puff(g, p.pos + v3(0.0f, 0.2f, 0.0f), PK_PUFF, PC_CLOUD, v3(d_cos(a) * 1.2f, 2.5f, d_sin(a) * 1.2f), 0.9f, 22);
  }
  ev_sound(g, SND_UPDRAFT, p.pos);
  plat_log("giocatore %d preso dalla corrente %d: atterra a %.1f %.1f (fotogramma %u)", i + 1, k + 1, (double)p.leap_b.x, (double)p.leap_b.z,
           g.tick);
}

// (0.11) The flight of an updraft: along draft_arc from leap_a to leap_b; at the end on the ground where it lands, and the same
// updraft takes them again only after DRAFT_CD frames.
void update_draft(Game& g, int i) {
  Player& p = g.pl[i];
  p.leap_t++;
  const float f = (float)p.leap_t / (float)p.leap_n;
  p.pos = draft_arc(p.leap_a, p.leap_b, f);
  if (p.leap_t < p.leap_n) return;
  p.pos = p.leap_b;
  p.leap_n = p.leap_t = 0;
  p.draft_last = p.draft;
  p.draft = 0;
  p.draft_cd = DRAFT_CD;
  p.grounded = true;
  p.vy = 0.0f;
  p.land = 8;
  p.sq_v -= 3.0f;
  puff(g, v3(p.pos.x, p.pos.y + 0.05f, p.pos.z), PK_PUFF, PC_CLOUD, v3(0, 0.3f, 0), 0.8f, 14);
  ev_sound(g, SND_LAND, p.pos);
}

// (0.10) Lesto's dash: along the ground from leap_a to leap_b; every monster (and the boss) his body goes through takes
// DASH_DMG once (it does not charge the special). At the end, with SCIA D'ARGENTO, the silver trail along the way.
void update_dash(Game& g, int i) {
  Player& p = g.pl[i];
  p.leap_t++;
  const float f = (float)p.leap_t / (float)p.leap_n;
  const Vec3 prev = p.pos;
  p.pos.x = lerpf(p.leap_a.x, p.leap_b.x, f);
  p.pos.z = lerpf(p.leap_a.z, p.leap_b.z, f);
  p.pos.y = level_ground(&g.L, p.pos.x, p.pos.z, prev.y, PL_STEP);
  p.grounded = true;
  p.vy = 0.0f;
  const Vec3 dir = dist2d(p.leap_a, p.leap_b) > 1e-3f ? normalize(v3(p.leap_b.x - p.leap_a.x, 0.0f, p.leap_b.z - p.leap_a.z)) : dir_yaw(p.yaw);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || ((p.dash_hit >> k) & 1u)) continue;
    if (seg_dist(prev, p.pos, m.pos) > monster_r(m) + PL_R) continue;
    p.dash_hit |= 1ull << k;
    damage_monster(g, k, pl_dmg(g, p, DASH_DMG), i, dir, 3.0f, false);
    burst(g, monster_center(m), 6, PC_QUICKSILVER, 3.0f);
  }
  if (!p.dash_boss && g.boss.alive && !g.boss.under && seg_dist(prev, p.pos, g.boss.pos) <= boss_r(g) + PL_R) {
    p.dash_boss = 1;
    damage_boss(g, pl_dmg(g, p, DASH_DMG), i, false);
    burst(g, g.boss.pos + v3(0, 1.2f, 0), 8, PC_QUICKSILVER, 3.5f);
  }
  if ((p.leap_t & 1) == 0) puff(g, prev + v3(0, 0.4f, 0), PK_PUFF, PC_QUICKSILVER, v3(0, 0.4f, 0), 0.7f, 14);
  if (p.leap_t < p.leap_n) return;
  p.pos = p.leap_b;
  p.leap_n = p.leap_t = 0;
  p.dash_hit = 0;
  p.dash_boss = 0;
  p.land = 6;
  p.sq_v -= 2.5f;
  if (has_card(p, CA_SCIA_ARGENTO) && dist2d(p.leap_a, p.leap_b) > 0.5f) trail_new(g, p.leap_a, p.leap_b, TRAIL_FRAMES);
}

// Mochi in the air: arc up to the chosen point, then the ground slam with the ring of shards. (0.10) Lesto: his dash.
void update_leap(Game& g, int i) {
  Player& p = g.pl[i];
  if (p.draft) {                         // (0.11) the flight of an updraft (whoever the hero)
    update_draft(g, i);
    return;
  }
  if (p.ch == CH_LESTO) {
    update_dash(g, i);
    return;
  }
  p.leap_t++;
  const float f = (float)p.leap_t / (float)p.leap_n;
  p.pos.x = lerpf(p.leap_a.x, p.leap_b.x, f);
  p.pos.z = lerpf(p.leap_a.z, p.leap_b.z, f);
  p.pos.y = lerpf(p.leap_a.y, p.leap_b.y, f) + 4.0f * 2.2f * f * (1.0f - f);
  if (p.leap_t < p.leap_n) return;
  p.pos = p.leap_b;
  p.leap_n = p.leap_t = 0;
  p.grounded = true;
  p.vy = 0.0f;
  // (0.11) Over the clouds of Jupiter he stops where he lands: with the speed he had before the leap he slid off the edge
  // of the island into the void. On the other planets as before (at 1.0 everywhere, with a new reference: docs/PIANO.md).
  if (map_style(g.L.style).pit_clouds) p.vx = p.vz = 0.0f;
  p.land = 10;
  p.sq_v -= 6.0f;
  ev_sound(g, SND_SLAM, p.pos);
  // The blast is as wide as the ring of the aim (2.3 m; GRANDE BALZO: +40%), then the ring of
  // shards (12; ANELLO DOPPIO: 18).
  explode(g, p.pos + v3(0, 0.2f, 0), pl_sp_w(p), pl_dmg(g, p, 60.0f), i, 5.5f, false);
  const int ring = pl_ring_n(p);
  for (int k = 0; k < ring; ++k) {
    const float a = D_TWO_PI * (float)k / (float)ring;
    Shot* s = shot_new(g, SK_SHARD, i, p.pos + v3(0, 0.6f, 0) + dir_yaw(a) * 0.3f, dir_yaw(a) * 14.0f);
    if (!s) break;
    s->left = 4.0f;
    s->dmg = pl_dmg(g, p, 9.0f);
    s->r = 0.12f;
    s->special = true;
    s->fx = card_shot_fx(g, i, SK_SHARD);       // combo: these thorns also set on fire or slow down
  }
  for (int k = 0; k < 10; ++k) {
    const float a = D_TWO_PI * (float)k / 10.0f;
    puff(g, p.pos + v3(0, 0.2f, 0), PK_PUFF, PC_EARTH, v3(d_cos(a) * 4.0f, 0.6f, d_sin(a) * 4.0f), 1.2f, 22);
  }
  add_shake(g, 0.25f);
}

void update_blizzard(Game& g, int i) {
  Player& p = g.pl[i];
  p.blizzard_t--;
  const float R = pl_sp_range(p);                 // GRANDE TEMPESTA: wider
  const float dmg = pl_dmg(g, p, 1.5f);
  if (p.blizzard_t % 6 == 0) {
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      Monster& m = g.mo[k];
      if (!m.alive || m.rise > 0 || m.under || dist2d(m.pos, p.pos) > R + monster_r(m)) continue;
      damage_monster(g, k, dmg, i, v3(0, 0, 0), 0.0f, false);
      if (m.alive) {
        m.slow_t = 20;
        m.slow_k = 0.3f;
        card_elem_hit(g, k, i, EL_SNOW);       // VAPORE on burning monsters
      }
    }
    if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p.pos) < R + boss_r(g)) damage_boss(g, dmg, i, false);
    const ZoneDef& zd = g.L.zones[g.zone];       // (0.6) and the targets of the zone's task
    for (int k = 0; k < zd.ntargets; ++k) {
      const DynCell& dc = g.L.dyn[zd.target[k]];
      if (dc.hp > 0.0f && dist2d(cell_center(&g.L, dc.cx, dc.cz), p.pos) < R + 0.5f) task_target_damage(g, zd.target[k], dmg, i, false);
    }
  }
  for (int k = 0; k < 2; ++k) {
    const float a = rng_f(g) * D_TWO_PI, r = 1.0f + rng_f(g) * (R - 1.0f);
    const Vec3 tang = v3(-d_sin(a), 0.0f, d_cos(a)) * 4.0f;
    const float y = 0.3f + rng_f(g) * 1.4f;
    const float size = 0.6f + 0.5f * rng_f(g);
    puff(g, p.pos + v3(d_cos(a) * r, y, d_sin(a) * r), PK_SNOW, PC_SNOW, tang, size, 24);
  }
}

// Coefficient of a low-pass filter at cutoff Hz with steps of DT ("1 euro" filter).
float lowpass_a(float cutoff) {
  const float r = D_TWO_PI * cutoff * DT;
  return r / (r + 1.0f);
}

// Right stick: circular dead zone, filtered direction, aim that stays where it was when the
// stick is released (the spring return does not turn it) and that does not restart on a bounce.
void update_aim(Game& g, int i, const Pad& pad) {
  Player& p = g.pl[i];
  const AimTune& t = aim_tune(g, i);
  // Frames in which the stick was not read (pause, Mochi's leap, down, just joined): start over
  // from scratch, without comparing with the previous stick.
  if (p.aim_tick + 1u != g.ui_tick) {
    p.aiming = false;
    p.aim_m = 0.0f;
    p.aim_nh = p.aim_on_n = 0;
    p.aim_off_t = AIM_REARM;
  }
  p.aim_tick = g.ui_tick;
  const float m = fminf(1.0f, sqrtf(pad.rx * pad.rx + pad.ry * pad.ry));
  const bool falling = m < p.aim_m - AIM_DROP;
  p.aim_m = m;
  if (p.aim_off_t < 100000) p.aim_off_t++;
  if (m > t.on) {
    if (p.aim_on_n < 100000) p.aim_on_n++;
  } else {
    p.aim_on_n = 0;
  }
  if (p.aim_on_n < (p.aim_off_t < AIM_REARM ? 2 : 1)) {
    if (p.aiming) {
      // Stops aiming. If the tilt collapsed within a few frames, the stick was released: the aim
      // goes back to how it was in the frame where the fast drop began (walk back the history as
      // long as each earlier frame was clearly tilted more).
      int best = p.aim_nh > 0 ? 0 : -1;
      while (best >= 0 && best + 1 < p.aim_nh && p.aim_hm[best + 1] > p.aim_hm[best] + 0.05f) best++;
      if (best >= 0 && p.aim_hm[best] - m > AIM_RELEASE) p.aim_yaw = p.yaw = p.aim_hy[best];
      p.aiming = false;
      p.aim_off_t = 0;
      p.aim_nh = 0;
    }
    return;
  }
  const float raw = yaw_of(pad.rx, pad.ry / AIM_FORESHORTEN);
  if (!p.aiming) {
    // Starts aiming: right away where the stick points.
    p.aiming = true;
    p.aim_f = p.aim_yaw = raw;
    p.aim_dx = 0.0f;
    p.aim_k = aim_k_of(m, t.on);
  } else {
    const float d = d_wrap_pi(raw - p.aim_f);
    p.aim_dx += (d / DT - p.aim_dx) * lowpass_a(AIM_D_CUT);
    p.aim_f = d_wrap_pi(p.aim_f + d * lowpass_a(t.min_cut + t.beta * fabsf(p.aim_dx)));
    // While the tilt drops fast (maybe the stick was released) the aim used to turn and shoot
    // stays still; meanwhile the filter keeps following the stick.
    if (!falling) {
      p.aim_yaw = p.aim_f;
      p.aim_k += (aim_k_of(m, t.on) - p.aim_k) * 0.5f;
    }
  }
  for (int k = AIM_HIST - 1; k > 0; --k) {
    p.aim_hy[k] = p.aim_hy[k - 1];
    p.aim_hm[k] = p.aim_hm[k - 1];
  }
  p.aim_hy[0] = p.aim_yaw;
  p.aim_hm[0] = m;
  if (p.aim_nh < AIM_HIST) p.aim_nh++;
}

}  // namespace

Vec3 draft_landing(const Game& g, int k) {
  const Draft& d = g.L.drafts[k];
  if (land_safe(g, d.to, d.zone)) return d.to;
  // Something there: the nearest safe spot round it, every half metre out to DRAFT_NEAR, 12 directions each time.
  for (float r = 0.5f; r <= DRAFT_NEAR + 1e-3f; r += 0.5f)
    for (int a = 0; a < 12; ++a) {
      const float ang = D_TWO_PI * (float)a / 12.0f;
      Vec3 c = v3(d.to.x + d_cos(ang) * r, 0.0f, d.to.z + d_sin(ang) * r);
      if (!land_safe(g, c, d.zone)) continue;
      c.y = level_ground(&g.L, c.x, c.z, 0.0f, PL_STEP);
      return c;
    }
  return d.to;                                     // (nowhere better: its point, ground of the island all the same)
}

void game_set_aim_level(Game& g, int player, int level) {
  if (player < 0 || player >= MAX_PLAYERS || level < 0 || level >= NAIMLEVELS) return;
  g.aim_level[player] = (uint8_t)level;
}

const char* game_aim_name(Game& g, int player) {
  if (player < 0 || player >= MAX_PLAYERS) return "?";
  return aim_tune(g, player).name;
}

Vec3 player_chest(const Player& p) { return v3(p.pos.x, p.pos.y + 0.85f, p.pos.z); }

bool player_visible_from(Game& g, int i, Vec3 from) {
  const Player& p = g.pl[i];
  return !p.hidden || dist2d(p.pos, from) < 3.0f;
}

void push_player(Game& g, int i, float vx, float vz, int frames) {
  (void)frames;
  Player& p = g.pl[i];
  p.kx += vx;
  p.kz += vz;
}

void pull_players(Game& g, Vec3 c, float r, float speed) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (!p.active || !p.alive || !p.grounded || p.leap_n > 0) continue;
    const float dx = c.x - p.pos.x, dz = c.z - p.pos.z, d = sqrtf(dx * dx + dz * dz);
    if (d > r || d < 0.05f) continue;
    const float ux = dx / d, uz = dz / d;
    float v = fminf(speed, d / DT);                // never past the point...
    // ...nor into a ravine on the way to it (the point may be over one: a flyer's): PULL_EDGE short of its edge,
    // as the sand jet's push (marte.cpp).
    for (float s = 0.1f; s <= PULL_EDGE + v * DT; s += 0.1f)
      if (level_pit_at(&g.L, p.pos.x + ux * s, p.pos.z + uz * s)) {
        v = fminf(v, fmaxf(0.0f, s - PULL_EDGE) / DT);
        break;
      }
    p.pull_x += ux * v;
    p.pull_z += uz * v;
  }
}

bool push_falls(const Game& g, float x0, float z0, float x1, float z1) {
  return map_style(g.L.style).pit_guard && level_hole_at(&g.L, x1, z1) && !level_hole_at(&g.L, x0, z0);
}

float pull_player(Game& g, int i, Vec3 c, float speed, float stop) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || !p.grounded || p.leap_n > 0) return 0.0f;
  const float dx = c.x - p.pos.x, dz = c.z - p.pos.z, d = sqrtf(dx * dx + dz * dz);
  if (d <= stop + 0.02f) return 0.0f;
  const float ux = dx / d, uz = dz / d;
  float v = fminf(speed, (d - stop) / DT);           // never closer than `stop`...
  // ...nor into a hole on the way (a crack, a ravine, a den): PULL_EDGE short of its edge, as pull_players.
  for (float s = 0.1f; s <= PULL_EDGE + v * DT; s += 0.1f)
    if (level_hole_at(&g.L, p.pos.x + ux * s, p.pos.z + uz * s)) {
      v = fminf(v, fmaxf(0.0f, s - PULL_EDGE) / DT);
      break;
    }
  if (v <= 0.0f) return 0.0f;
  p.pull_x += ux * v;
  p.pull_z += uz * v;
  return v * DT;
}

void heal_player(Game& g, int i, float amount) {
  Player& p = g.pl[i];
  if (p.hp >= p.hp_max) return;
  const float before = p.hp;
  p.hp = fminf(p.hp_max, p.hp + amount);
  add_float(g, v3(p.pos.x - 0.5f, p.pos.y + PL_H + 1.4f, p.pos.z), 0x5CF08A, 200 + i, (int)(p.hp - before + 0.5f), '+');
}

static void player_down(Game& g, int i, bool pit);

bool hurt_player(Game& g, int i, float dmg, Vec3 from, float knock) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.invuln > 0 || p.leap_n > 0) return false;
  if (p.pw_t[PW_INVINCIBLE] > 0) {     // INVINCIBILE (crate power-up): the hit bounces off, no damage nor knockback
    if (((g.tick + (unsigned)i) & 7u) == 0u) burst(g, player_chest(p), 5, PC_GOLD, 2.5f);   // sparks, not on every hit
    return false;
  }
  if (p.iced > 0 || p.held > 0) return false;        // (0.13) closed in the ice, (0.14) held up by a tentacle: nothing gets to them
  if (card_shield_hit(g, i)) return false;   // SCUDO: this hit is stopped completely
  if (p.roll_t > 0) { dmg *= 0.5f; knock = 0.0f; }     // (0.13) Rotolo's avalanche: half of it, and nothing stops him
  p.hp -= dmg;
  p.hurt = 10;
  p.reveal = 60;
  p.sq_v -= 2.5f;
  Vec3 d = v3(p.pos.x - from.x, 0.0f, p.pos.z - from.z);
  if (length(d) > 1e-3f) {
    d = normalize(d);
    p.kx += d.x * knock;
    p.kz += d.z * knock;
  }
  add_float(g, v3(p.pos.x + 0.5f, p.pos.y + PL_H + 1.4f, p.pos.z), 0xFF5A4A, 100 + i, (int)(dmg + 0.5f), '-');
  if (p.hp > 0.0f) {
    ev_sound(g, SND_HURT, p.pos);
    return true;
  }
  player_down(g, i, false);
  return true;
}

bool burn_player(Game& g, int i, float dmg, int hot) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.invuln > 0 || p.leap_n > 0 || p.pw_t[PW_INVINCIBLE] > 0 || p.iced > 0 || p.held > 0) return false;
  if (card_shield_hit(g, i)) return false;   // SCUDO: this burn is stopped
  // The numbers add up as burns of the same spell (Player::burn_got): each shows its share of the rounded total.
  const int shown0 = (int)(p.burn_got + 0.5f);
  p.burn_got += dmg;
  const int shown = (int)(p.burn_got + 0.5f) - shown0;
  p.hp -= dmg;
  p.reveal = 60;
  p.sq_v -= 0.5f;
  if (shown > 0) add_float(g, v3(p.pos.x + 0.5f, p.pos.y + PL_H + 1.4f, p.pos.z), BURN_RGB, 400 + i, shown, '-');
  (void)hot;
  if (p.hp > 0.0f) return true;
  plat_log("giocatore %d bruciato: %s", i + 1, HOT_NAME[hot >= 0 && hot < NHOT ? hot : 0]);
  player_down(g, i, false);
  return true;
}

void player_launch(Game& g, int i, float height, float vx, float vz) {
  Player& p = g.pl[i];
  if (!p.active || !p.alive || p.leap_n > 0 || !p.grounded || height <= 0.0f) return;
  // As the trampoline: no jump cut while launched (tramp_t > 0), carried along (tvx, tvz) until
  // landing (then tramp_t goes negative for a while, as after a trampoline).
  p.vy = sqrtf(2.0f * grav(g) * height);
  p.grounded = false;
  p.tvx = vx;
  p.tvz = vz;
  p.tramp_t = 1;
  p.sq_v += 4.0f;
}

// Fell into the cenote (0.5.1): water splashes and then the same as going down (lives, respawn
// next to a teammate, everyone down, messages), even if they were invulnerable or had the SCUDO.
// While down they sink slowly (player_update) and disappear under the water of the pit. (0.7) Into a
// dry pit (a crevasse of the Moon) dust instead of water, the style's sound, word and message
// (MapStyleDef::pit_*).
static void player_fall(Game& g, int i) {
  Player& p = g.pl[i];
  const MapStyleDef& st = map_style(g.L.style);
  for (int k = 0; k < 10; ++k) {
    const float a = D_TWO_PI * (float)k / 10.0f;
    if (st.pit_water) puff(g, p.pos + v3(0.0f, -0.6f, 0.0f), PK_PUFF, PC_WHITE, v3(d_cos(a) * 1.6f, 3.2f + 0.3f * (float)(k & 1), d_sin(a) * 1.6f), 0.7f, 26);
    else puff(g, p.pos + v3(0.0f, -0.3f, 0.0f), PK_PUFF, st.pit_dust, v3(d_cos(a) * 1.2f, 2.2f + 0.3f * (float)(k & 1), d_sin(a) * 1.2f), 0.9f, 32);
  }
  burst(g, p.pos + v3(0.0f, -0.4f, 0.0f), 8, st.pit_water ? (int)PC_SNOW : (int)PC_BASALT, 3.0f);
  add_float_text(g, v3(p.pos.x, 1.6f, p.pos.z), 0xBFEFFF, st.pit_word);
  ev_sound(g, st.pit_sound, p.pos);   // the cenote: the plop in the water comes after 0.75 s (no SND_DOWN on top)
  plat_log("giocatore %d caduto %s", i + 1, st.pit_name);
  p.hp = 0.0f;
  p.kx = p.kz = p.vx = p.vz = 0.0f;
  player_down(g, i, true);
}

// Down (health gone or fell into the cenote): lives, respawn, messages.
static void player_down(Game& g, int i, bool pit) {
  Player& p = g.pl[i];
  if (!pit) ev_sound(g, SND_DOWN, p.pos);
  p.hp = 0.0f;
  p.alive = false;
  p.pos.y = level_ground(&g.L, p.pos.x, p.pos.z, p.pos.y, PL_STEP);   // hit mid-jump: down to the ground
  p.vy = 0.0f;
  p.down = 0;
  p.blizzard_t = p.burst_left = p.tramp_t = 0;
  p.rain_t = 0;                                         // (0.11) Nembo's rain stops with him
  p.orbit_t = 0;                                        // (0.12) and the rings round Anello
  p.roll_t = p.iced = p.chill_t = 0;                    // (0.13) and Rotolo's avalanche
  p.held = p.surge_t = 0;                                // (0.14) and Marea's wave
  p.hot = 0;                                            // (0.9) nothing burns whoever is down
  p.burn_cd = 0;
  for (int k = 0; k < NPW_TIMED; ++k) p.pw_t[k] = 0;   // power-ups end with the fall
  p.deaths++;
  g.deaths++;
  burst(g, v3(p.pos.x, p.pos.y + 0.7f, p.pos.z), 16, i, 4.0f);
  if (g.duel.on) {                                      // (0.15) Contro: a point for the others, back in a while
    p.out = false;
    p.respawn = duel_down(g, i, pit);
    return;
  }
  // Every fall costs a life. With no lives left they stay out: alone, the map is restarted from the
  // start; with more players they don't come back (all down together: game.cpp restarts the map).
  if (p.lives > 0) p.lives--;
  p.out = p.lives == 0;
  p.respawn = p.out ? 0 : RESPAWN_FRAMES;
  plat_log("giocatore %d a terra (mappa %d, zona %d): vite rimaste %d", i + 1, g.map_idx + 1, g.zone + 1, p.lives);
  if (count_active(g) < 2) return;       // alone: zone replayed or map restarted (game.cpp)
  char big[160], small[224];
  if (p.out) {
    snprintf(big, sizeof(big), pit ? tr(map_style(g.L.style).pit_fall) : tr("G%d SENZA VITE!"), i + 1);
    snprintf(small, sizeof(small), "%s", pit ? tr("senza vite: resta fuori fino alla fine") : tr("resta fuori fino alla fine della mappa"));
    plat_log("giocatore %d senza vite: resta fuori fino alla fine della mappa (o finche' non ricomincia)", i + 1);
  } else {
    snprintf(big, sizeof(big), pit ? tr(map_style(g.L.style).pit_fall) : tr("G%d A TERRA!"), i + 1);
    if (p.lives == 1) snprintf(small, sizeof(small), "%s", tr("resta 1 vita: rientra tra 5 secondi"));
    else snprintf(small, sizeof(small), tr("restano %d vite: rientra tra 5 secondi"), p.lives);
  }
  show_msg(g, big, small, PLAYER_RGB[i], 2, p.out ? 150 : 100);
}

void player_join(Game& g, int i, int ch, bool mid_game) {
  Player& p = g.pl[i];
  memset(&p, 0, sizeof(p));
  p.active = true;
  p.ch = (uint8_t)ch;
  p.hp_max = p.hp = hero_hp(g, ch);              // 0.6: with the hero's level in use in this map
  p.speed = CHARS[ch].speed;
  p.ammo = CHARS[ch].ammo_max;
  p.yaw = D_PI;
  p.lives = START_LIVES;
  if (!mid_game) return;
  p.pos = g.L.zones[g.zone].start[i];
  // A player who had already joined in this attempt at the map gets back the lives they had
  // (leaving and joining again doesn't refill them).
  if (g.lives_kept[i] >= 0) {
    p.lives = g.lives_kept[i];
    if (g.vita_kept[i]) p.cards |= card_bit(CA_VITA);    // already taken: not offered again
  }
  if (g.stats_kept[i]) {
    p.kills = g.kills_kept[i];
    p.deaths = g.deaths_kept[i];
    p.dmg_done = g.dmg_kept[i];
  }
  plat_log("giocatore %d entra in partita con %s (mappa %d, zona %d, vite %d)", i + 1, CHARS[ch].name, g.map_idx + 1, g.zone + 1,
           p.lives);
  if (p.lives <= 0) {
    // Out of lives: stays out until the end of the map, as if they had gone down.
    p.out = true;
    p.alive = false;
    p.down = OUT_VANISH;
    plat_log("giocatore %d e' senza vite: entra quando la mappa ricomincia o alla prossima", i + 1);
    return;
  }
  if (place_near_group(g, i)) {
    p.invuln = INVULN_FRAMES;
  } else {
    // Nobody standing: joins at the next restart of the zone.
    p.alive = false;
    p.respawn = 60;
  }
}

void player_leave(Game& g, int i) {
  Player& p = g.pl[i];
  if (!p.active) return;
  if (g.duel.on && g.screen == SC_PLAY) {        // (0.15) Contro: the computer takes the hero over
    duel_leave(g, i);
    return;
  }
  // 0.6: the last one leaves the map: the attempt ends here, and what it earned goes to their hero.
  if (g.screen == SC_PLAY && count_active(g) == 1) xp_leave(g);
  if (p.alive) burst(g, v3(p.pos.x, p.pos.y + 0.6f, p.pos.z), 14, i, 3.0f);
  p.active = false;
  p.alive = false;
  if (g.screen == SC_PLAY) {
    // If they join again: in this attempt with these lives (and VITA EXTRA already taken), in this
    // map with their statistics.
    g.lives_kept[i] = p.lives;
    g.vita_kept[i] = has_card(p, CA_VITA);
    g.stats_kept[i] = true;
    g.kills_kept[i] = p.kills;
    g.deaths_kept[i] = p.deaths;
    g.dmg_kept[i] = p.dmg_done;
  }
  card_lose_all(g, i);
  plat_log("giocatore %d lascia la partita (vite %d)", i + 1, p.lives);
}

void players_gather(Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (!p.active || p.alive) continue;
    int best = -1;
    float bd = 1e30f;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& q = g.pl[j];
      if (j == i || !q.active || !q.alive) continue;
      const float d = dist2d(q.pos, p.pos);
      if (d < bd) { bd = d; best = j; }
    }
    if (best < 0) {
      // Nobody standing (alone, or everyone down when the map ends): to the start of the zone, so
      // nobody stays at the bottom of a cenote for the celebration and the statistics.
      Vec3 pos = g.L.zones[g.zone].start[i];
      pos.y = level_ground(&g.L, pos.x, pos.z, 0.0f, PL_STEP);
      p.pos = pos;
      continue;
    }
    Vec3 pos = free_spot_near(g, g.pl[best].pos);
    pos.y = level_ground(&g.L, pos.x, pos.z, g.pl[best].pos.y, PL_STEP);
    p.pos = pos;
    p.yaw = g.pl[best].yaw;
  }
}

void place_players(Game& g, int z) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    Player& p = g.pl[i];
    if (!p.active || p.out) continue;   // a player out of lives stays out
    reset_body(p, g.L.zones[z].start[i]);
    p.hp = p.hp_max;
    p.yaw = D_PI;                // everyone faces forward (toward north)
    p.invuln = 60;
  }
}

void player_update(Game& g, int i, const Pad& raw) {
  Player& p = g.pl[i];
  if (!p.active) return;

  // Controller that stays stuck in the same state (not at rest) for 30 seconds: it is ignored
  // until new input arrives (for example a button left "pressed" in a LAN game).
  const bool same = raw.btn == p.last_pad.btn && raw.lx == p.last_pad.lx && raw.ly == p.last_pad.ly &&
                    raw.rx == p.last_pad.rx && raw.ry == p.last_pad.ry;
  // At rest: no button, left stick centered, right stick far from the aim threshold (a right
  // stick that stays a bit off-center at rest doesn't count as stuck input).
  const bool idle = raw.btn == 0 && raw.lx == 0.0f && raw.ly == 0.0f && raw.rx * raw.rx + raw.ry * raw.ry < 0.25f * 0.25f;
  if (same && !idle && i >= g.bots && !(g.duel.on && g.duel.cpu[i])) {
    if (p.same_t < FROZEN_FRAMES) p.same_t++;
    if (p.same_t >= FROZEN_FRAMES && !p.frozen) {
      p.frozen = true;
      plat_log("giocatore %d: comandi fermi da 30 secondi, il personaggio si ferma", i + 1);
    }
  } else {
    if (p.frozen) plat_log("giocatore %d: comandi di nuovo attivi", i + 1);
    p.frozen = false;
    p.same_t = 0;
  }
  p.last_pad = raw;
  Pad pad = raw;
  if (p.frozen) memset(&pad, 0, sizeof(pad));
  const uint16_t pressed = (uint16_t)(pad.btn & ~p.prev_btn);
  p.prev_btn = pad.btn;

  if (!p.alive) {
    if (p.down < 100000) p.down++;
    // Fell into the cenote: sinks down to below the water of the pit.
    if (p.pos.y > PIT_WATER_Y - 1.2f && level_pit_at(&g.L, p.pos.x, p.pos.z)) p.pos.y -= p.pos.y > PIT_WATER_Y ? 0.07f : 0.02f;
    // Out of lives: after a while vanishes in a puff (the icon at the top stays, grey with the X).
    if (p.out && p.down == OUT_VANISH) {
      puff(g, p.pos + v3(0, 0.5f, 0), PK_PUFF, PC_WHITE, v3(0, 0.8f, 0), 1.3f, 24);
      burst(g, p.pos + v3(0, 0.6f, 0), 10, PC_GREY, 2.5f);
    }
    if (!p.out && p.respawn > 0 && g.phase != PH_WIPE && --p.respawn == 0) respawn_player(g, i);
    return;
  }
  if (p.invuln > 0) p.invuln--;
  // Crate power-ups (0.5.4): time runs only during play (it stops in the pause and with the cards).
  for (int k = 0; k < NPW_TIMED; ++k)
    if (p.pw_t[k] > 0 && --p.pw_t[k] == 0) ev_sound(g, SND_POWER_END, p.pos);
  if (p.hurt > 0) p.hurt--;
  if (p.recoil > 0) p.recoil--;
  if (p.aim_hold > 0) p.aim_hold--;
  if (p.reveal > 0) p.reveal--;
  if (p.land > 0) p.land--;
  if (p.flame_t > 0) p.flame_t--;
  if (p.tramp_t < 0) p.tramp_t++;
  if (p.draft_cd > 0 && --p.draft_cd == 0) p.draft_last = 0;   // (0.11) the updraft that carried them can take them again
  // Squash & stretch: a damped spring around the normal shape.
  p.sq_v += (-320.0f * p.sq - 16.0f * p.sq_v) * DT;
  p.sq += p.sq_v * DT;
  p.sq = clampf(p.sq, -0.4f, 0.4f);
  if (p.blizzard_t > 0) update_blizzard(g, i);
  if (p.orbit_t > 0) update_orbit(g, i);         // (0.12) the rings round Anello
  if (p.surge_t > 0) surge_step(g, i);            // (0.14) Marea's wave
  if (p.rain_t > 0) update_rain(g, i);           // (0.11) Nembo's rain of lightning (also while he flies an updraft)

  if (p.leap_n > 0) {
    update_leap(g, i);
    return;
  }
  if (p.iced != 0 && iced_step(g, i, (pressed & (1u << PAD_R2)) != 0)) return;      // (0.13) closed in the ice
  if (p.held != 0 && held_step(g, i, (pressed & (1u << PAD_R2)) != 0)) return;      // (0.14) held by a tentacle

  // Left stick or d-pad: movement. Right stick: aim.
  float ix = pad.lx, iy = pad.ly;
  if (pad.btn & (1u << PAD_LEFT)) ix -= 1.0f;
  if (pad.btn & (1u << PAD_RIGHT)) ix += 1.0f;
  if (pad.btn & (1u << PAD_UP)) iy -= 1.0f;
  if (pad.btn & (1u << PAD_DOWN)) iy += 1.0f;
  float mag = sqrtf(ix * ix + iy * iy);
  if (mag > 1.0f) { ix /= mag; iy /= mag; mag = 1.0f; }
  update_aim(g, i, pad);
  const bool jump = (pad.btn & (1u << PAD_R2)) != 0;   // jump: R2 (held, higher)
  const bool fire = (pad.btn & (1u << PAD_R)) != 0;
  const CharDef& cd = CHARS[p.ch];
  float run = pl_speed(p);              // PASSO SVELTO
  // (0.8) in a cobweb (Mars), (0.9) on the acid (Venus: a cell or a pool, not Zolfo), feet on the ground: half speed
  if (p.grounded && (web_at(g, p.pos) || acid_slows(g, p))) run *= 0.5f;
  if (p.chill_t > 0) {                  // (0.13) caught in the snow
    p.chill_t--;
    run *= CHILL_K;
  }

  // Movement: speed that reaches the requested one almost immediately (no sliding); (0.13) on slick ice little by little.
  const bool slick = p.grounded && on_ice(g, p.pos) && !pl_sure_footed(p);
  const float acc = slick ? ICE_ACCEL : PL_ACCEL;
  if (p.tramp_t > 0) {
    p.vx = p.tvx;
    p.vz = p.tvz;
  } else {
    p.vx += (ix * run - p.vx) * acc;
    p.vz += (iy * run - p.vz) * acc;
    if (fabsf(p.vx) < 0.01f) p.vx = 0.0f;
    if (fabsf(p.vz) < 0.01f) p.vz = 0.0f;
  }
  if (p.roll_t > 0) roll_steer(g, i, ix, iy, mag);     // (0.13) Rotolo's avalanche
  float mvx = (p.vx + p.kx) * DT, mvz = (p.vz + p.kz) * DT;
  bool pushed = p.kx != 0.0f || p.kz != 0.0f;
  // (0.8) Mars: the wind of a storm (not in the lee of a windbreak) and the pull towards a point, through
  // the same movement: never into a wall, a den or an obstacle; into a ravine yes, as a fall.
  float wx, wz;
  if (storm_push(g, p.pos, &wx, &wz)) {
    mvx += wx * DT;
    mvz += wz * DT;
    pushed = true;
  }
  if (p.pull_x != 0.0f || p.pull_z != 0.0f) {
    mvx += p.pull_x * DT;
    mvz += p.pull_z * DT;
    p.pull_x = p.pull_z = 0.0f;
    pushed = true;
  }
  // (0.14) Neptune: a sea current under their feet (never into a hole: the map has none near it).
  float cx, cz;
  if (g.L.flow_cells > 0 && flow_push(g, p, &cx, &cz)) {
    mvx += cx * DT;
    mvz += cz * DT;
    pushed = true;
  }
  // (0.11) Jupiter: the wind of a gust (out of the lee; never Nembo, nor whoever flies), GUST_PUSH_K times their own run: against
  // it they still advance. Unlike the other pushes it carries them into the void, which is a fall (it was announced, and the
  // lee is there); never onto what burns.
  float gx = 0.0f, gz = 0.0f;
  const bool gusted = gust_push(g, p, run, &gx, &gz);
  if (gusted) {
    mvx += gx * DT;
    mvz += gz * DT;
  }
  const float mv = sqrtf(mvx * mvx + mvz * mvz);
  if (mv > 0.22f) { mvx *= 0.22f / mv; mvz *= 0.22f / mv; }
  p.kx *= slick ? ICE_KICK : 0.82f;
  p.kz *= slick ? ICE_KICK : 0.82f;
  if (fabsf(p.kx) < 0.01f) p.kx = 0.0f;
  if (fabsf(p.kz) < 0.01f) p.kz = 0.0f;
  float nx = p.pos.x + mvx, nz = p.pos.z + mvz;
  span_clamp(g, i, &nx, &nz);
  // Map finished: celebration, and the cenotes stop you like walls (no more falling in).
  // (0.13) Rotolo's avalanche the same.
  const int body = g.phase == PH_MAP_DONE || p.roll_t > 0 ? (BODY_WALK | BODY_PIT) : BODY_WALK;
  level_push_out(&g.L, &nx, &nz, p.pos.y, PL_R, PL_STEP, body);
  boss_shove(g, &nx, &nz);                             // (0.10) on Mercury never into a crack
  level_body_guard(&g.L, p.pos.x, p.pos.z, &nx, &nz, p.pos.y, PL_R, PL_STEP, body);   // 0.5.1: never inside an obstacle
  // (0.9) Venus: a push (a blow, a wave, a bomb, the wind) never carries a hero onto ground that burns more than the one
  // they are on, nor into a pool (push_burns, lava.cpp): there it stops, spent, and only their own step counts. (On the
  // Earth, the Moon and Mars nothing burns: never.)
  if ((pushed || gusted) &&
      (push_burns(g, p.pos.x, p.pos.z, nx, nz) || (pushed && push_falls(g, p.pos.x, p.pos.z, nx, nz)))) {   // (0.10) nor into a crack
    float sx = p.vx * DT, sz = p.vz * DT;
    // (0.11) The gust still blows (into the void too), not onto what burns.
    if (gusted && !push_burns(g, p.pos.x, p.pos.z, p.pos.x + sx + gx * DT, p.pos.z + sz + gz * DT)) {
      sx += gx * DT;
      sz += gz * DT;
    }
    const float sv = sqrtf(sx * sx + sz * sz);
    if (sv > 0.22f) { sx *= 0.22f / sv; sz *= 0.22f / sv; }
    nx = p.pos.x + sx;
    nz = p.pos.z + sz;
    span_clamp(g, i, &nx, &nz);
    level_push_out(&g.L, &nx, &nz, p.pos.y, PL_R, PL_STEP, body);
    boss_shove(g, &nx, &nz);
    level_body_guard(&g.L, p.pos.x, p.pos.z, &nx, &nz, p.pos.y, PL_R, PL_STEP, body);
    p.kx = p.kz = 0.0f;
  }
  if (slick) {                                         // (0.13) against a wall the slide ends there
    if (fabsf(nx - p.pos.x) < 0.2f * fabsf(p.vx) * DT) p.vx *= 0.5f;
    if (fabsf(nz - p.pos.z) < 0.2f * fabsf(p.vz) * DT) p.vz *= 0.5f;
  }
  const float moved = sqrtf((nx - p.pos.x) * (nx - p.pos.x) + (nz - p.pos.z) * (nz - p.pos.z));
  const float speed = moved / DT;
  p.phase = d_wrap_pi(p.phase + moved * 3.4f);
  p.amp = lerpf(p.amp, speed > 0.3f ? 0.75f * clampf(speed / run, 0.0f, 1.0f) : 0.0f, 0.25f);

  // Where they look: where they aim, or where they just attacked, or where they go.
  if (p.aiming) {
    p.yaw = p.aim_yaw;
  } else if (p.aim_hold == 0 && mag > 0.15f && p.tramp_t <= 0) {
    const float diff = d_wrap_pi(yaw_of(ix, iy) - p.yaw);
    p.yaw = d_wrap_pi(p.yaw + clampf(diff, -PL_TURN * DT, PL_TURN * DT));
  }

  // Jump (R2): holding it down goes higher.
  if ((pressed & (1u << PAD_R2)) && p.grounded) {
    p.vy = PL_JUMP_V;
    p.grounded = false;
    p.sq_v += 3.5f;
    ev_sound(g, SND_JUMP, p.pos);
  }
  if (!jump && !p.grounded && p.tramp_t <= 0 && p.vy > 2.5f) p.vy = 2.5f;
  if (!p.grounded) p.vy -= grav(g) * DT;
  float ny = p.pos.y + p.vy * DT;
  const float gnd = level_ground(&g.L, nx, nz, p.pos.y, PL_STEP);
  if (ny <= gnd) {
    if (!p.grounded && p.vy < -4.0f) {
      p.sq_v -= clampf(-p.vy * 0.45f, 1.5f, 5.0f);
      p.land = 8;
      puff(g, v3(nx, gnd + 0.05f, nz), PK_PUFF, PC_WHITE, v3(0, 0.3f, 0), 0.6f, 12);
      ev_sound(g, SND_LAND, p.pos);
    }
    ny = gnd;
    p.vy = 0.0f;
    p.grounded = true;
    if (p.tramp_t > 0) p.tramp_t = -20;
  } else if (p.grounded) {
    if (p.pos.y - gnd <= 0.18f) ny = gnd;          // small height difference: stays on the ground
    else { p.grounded = false; p.vy = 0.0f; }       // walked off an edge: falls
  }
  const Vec3 rolled_from = p.pos;
  p.pos = v3(nx, ny, nz);
  if (p.roll_t > 0) roll_step(g, i, rolled_from);      // (0.13) Rotolo's avalanche: whoever he runs over, the walls
  // Cenote: on the ground with the center over the pit you fall in (jumping over it, no).
  if (g.phase != PH_MAP_DONE && p.grounded && p.pos.y < 0.05f && level_pit_at(&g.L, p.pos.x, p.pos.z)) {
    player_fall(g, i);
    return;
  }
  // (0.11) Jupiter: an updraft takes whoever enters it (on the ground, in a jump, coming down from a platform: feet below
  // DRAFT_TOP), not the same one again before DRAFT_CD frames after it carried them; its flight from the next step.
  if (g.L.ndrafts > 0 && g.phase != PH_MAP_DONE && p.pos.y < DRAFT_TOP) {
    const int k = level_draft_at(&g.L, p.pos.x, p.pos.z);
    if (k >= 0 && !(p.draft_cd > 0 && p.draft_last == k + 1)) draft_take(g, i, k);
  }
  // (0.9) Venus: the lava, the acid, the crust while the lava is up, the pools (lava.cpp).
  hot_step(g, i);
  water_step(g, i);                    // (0.14) Neptune: the ink, the clear water
  if (!p.alive) return;

  // Trampoline: launches far in the direction you are going.
  if (p.grounded && p.tramp_t == 0 && p.pos.y <= TRAMP_H + 0.02f && level_type_at(&g.L, p.pos.x, p.pos.z) == C_TRAMP) {
    const Vec3 d = mag > 0.15f ? normalize(v3(ix, 0.0f, iy)) : dir_yaw(p.yaw);
    p.tvx = d.x * TRAMP_SPEED;
    p.tvz = d.z * TRAMP_SPEED;
    p.vy = TRAMP_VY;
    p.grounded = false;
    p.tramp_t = 1;
    p.sq_v += 5.0f;
    ev_sound(g, SND_TRAMP, p.pos);
    int cx, cz;
    if (level_cell(&g.L, p.pos.x, p.pos.z, &cx, &cz) && g.L.dyn_at[cz][cx] >= 0) g.tramp_t[g.L.dyn_at[cz][cx]] = 20;
    plat_log("giocatore %d sul trampolino", i + 1);
  }

  // Normal shot: a bar that refills by itself shortly after the last attack. If it empties
  // completely, you can attack again only once it is full again.
  if (p.fire_cd > 0) p.fire_cd--;
  if (p.reload_wait > 0) {
    p.reload_wait--;
  } else if (p.ammo < pl_ammo_max(p)) {
    const float full = pl_ammo_max(p);               // SERBATOIO GRANDE: a bigger bar, full in the same time
    p.ammo += full / pl_reload_frames(p);            // RICARICA LAMPO
    if (p.ammo >= full) { p.ammo = full; p.locked = false; }
  }
  const float attack_yaw = p.aiming ? p.aim_yaw : p.yaw;
  if (fire && p.roll_t == 0 && !p.locked && p.fire_cd == 0 && p.ammo >= cd.ammo_cost) attack_normal(g, i, attack_yaw);
  if (p.burst_left > 0 && --p.burst_cd <= 0) {
    if (p.ch == CH_LESTO) {
      // (0.10) Lesto: the drops of the burst one after the other, straight along the aim of the burst.
      fire_shot(g, i, SK_DROP, p.burst_yaw, 17.0f, pl_range(p), 8.0f, 0.11f, false);
      p.burst_left--;
      p.burst_cd = 3;
    } else {
      // Astro: the three shots of the burst sweep the fan (left, center, right); the four of RAFFICA
      // LUNGA the same fan.
      const int n = pl_burst_n(p);
      const float side = n == 3 ? 0.5f * (float)(p.burst_left - 2) : (float)(p.burst_left - 1) / (float)(n - 1) - 0.5f;
      fire_shot(g, i, SK_BULLET, p.burst_yaw + cd.aim_w * side, 18.0f, pl_range(p), 12.0f, 0.12f, false);
      ev_sound(g, SND_BULLET, p.pos);
      p.burst_left--;
      p.burst_cd = 4;
    }
  }
  if ((pressed & (1u << PAD_L)) && p.roll_t == 0 && p.charge >= pl_special_cost(p)) special(g, i, attack_yaw);
  if (pressed & (1u << PAD_L2)) {   // bomb: L2
    if (bomb_drop(g, i)) p.sq_v -= 1.5f;
  }

  const int t = level_type_at(&g.L, p.pos.x, p.pos.z);
  p.hidden = (t == C_BUSH || t == C_GRASS) && p.reveal == 0 && p.pos.y < 0.5f;
}

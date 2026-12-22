// Shots, damage, explosions, bombs, talismans, breakable crates (with power-ups since 0.5.4) and
// effects (particles, damage numbers, marks on the ground, screen shake).
#include "game/sim/game_int.h"
#include "game/sim/monsters_int.h"
#include "game/sim/worlds/saturno.h"
#include "platform/plat.h"
#include <stdio.h>
#include <string.h>

const char* const PW_NAME[NPOWERS] = { N_("VELOCITÀ!"), N_("FURIA!"), N_("INVINCIBILE!"), N_("CARICA!") };
const char* const PW_LOG[NPOWERS] = { "velocita'", "furia", "invincibile", "carica" };
static const int PW_SND[NPOWERS] = { SND_POWER_SPEED, SND_POWER_FURY, SND_POWER_INVINCIBLE, SND_POWER_CHARGE };

namespace {

const float BOMB_RADIUS = 3.0f, BOMB_DMG = 110.0f, BOMB_KNOCK = 9.0f;
const int BOMB_FUSE = 180;
const float PICK_DIST = 0.75f;
const float MAGNET_DIST = 3.0f;       // CALAMITA

// Push and colour of each kind of shot: its row in SHOTS (below, with the ways the shots move).
float shot_knock(int kind) { return SHOTS[kind].knock; }
int shot_col(const Shot& s) { return SHOTS[s.kind].col; }

Bomb* bomb_new(Game& g) {
  for (int i = 0; i < MAX_BOMBS; ++i)
    if (!g.bo[i].alive) {
      memset(&g.bo[i], 0, sizeof(Bomb));
      return &g.bo[i];
    }
  return 0;
}

// A map bomb hit by someone: it is lit and explodes after 3 seconds.
void light_item_bomb(Game& g, int it, int owner, int fuse) {
  if (!g.item_on[it]) return;
  Bomb* b = bomb_new(g);
  if (!b) return;
  g.item_on[it] = false;
  const MapItem& mi = g.L.items[it];
  b->alive = true;
  b->lit = true;
  b->owner = (int8_t)owner;
  b->item = (int8_t)it;
  b->pos = cell_center(&g.L, mi.cx, mi.cz);
  b->pos.y = mi.y;
  b->fuse = fuse;
}

}  // namespace

namespace {

void kill_monster(Game& g, int k, int owner) {
  Monster& m = g.mo[k];
  m.alive = false;
  g.kills++;
  // Defeated: pieces of its color, sparks and a puff.
  const Vec3 c = monster_center(m);
  burst(g, c + v3(0, 0.4f, 0), 6, PC_GOLD, 3.5f);
  burst(g, c, 8, MONS[m.type].col, 3.5f);          // pieces in the colour of its kind
  burst(g, c, 4, PC_WHITE, 3.0f);
  for (int i = 0; i < 3; ++i) puff(g, c, PK_PUFF, PC_WHITE, rng_vec(g, 1.5f, 1.0f, 1.0f, 1.5f), 0.8f, 20);
  if (MONS[m.type].shake > 0.0f) add_shake(g, MONS[m.type].shake);     // a big one falls: the ground shakes
  ev_sound(g, SND_DEFEAT, m.pos);
  if (owner >= 0 && owner < MAX_PLAYERS) {
    Player& p = g.pl[owner];
    p.kills++;
    if (p.alive) heal_player(g, owner, has_card(p, CA_MERENDA) ? HEAL_KILL * 2.0f : HEAL_KILL);
  }
  // 0.6: experience for the team and, every now and then, a power-up where it fell (not from the
  // monsters called in by a boss, a target or a mini-boss); the mini-boss always leaves one.
  if (!m.summoned) {
    xp_add(g, monster_xp(m.type));
    if (m.elite) drop_spawn(g, m.pos, -1);
    else drop_from_monster(g, m);
  }
  if (m.elite) task_miniboss_down(g, k, owner);      // (0.6) the mini-boss of the map: the map is won
  if (MONS[m.type].defeated) MONS[m.type].defeated(g, m);   // (0.9) what it leaves (the gnats of Venus: their cloud)
}

// RIMBALZO: walls, boulders and trees send the shots back.
bool bounces_on(Game& g, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H) return false;
  const int c = g.L.cell[cz][cx];
  return c == C_WALL || c == C_ROCK || c == C_TREE;
}

// Reflects the shot off the face of cell (cx, cz) through which it entered at hp: the one nearest
// to the point among the faces the shot is heading toward.
void bounce_shot(Game& g, Shot& s, Vec3 hp, int cx, int cz) {
  const float gx = hp.x + (float)g.L.W * 0.5f, gz = hp.z + (float)g.L.H;
  const float fx = s.vel.x > 0.0f ? fabsf(gx - (float)cx) : (s.vel.x < 0.0f ? fabsf(gx - (float)(cx + 1)) : 1e30f);
  const float fz = s.vel.z > 0.0f ? fabsf(gz - (float)cz) : (s.vel.z < 0.0f ? fabsf(gz - (float)(cz + 1)) : 1e30f);
  if (fx <= fz) s.vel.x = -s.vel.x;
  else s.vel.z = -s.vel.z;
  const Vec3 d = normalize(v3(s.vel.x, 0.0f, s.vel.z));
  s.pos = v3(hp.x + d.x * 0.03f, hp.y, hp.z + d.z * 0.03f);
  s.yaw = yaw_of(s.vel.x, s.vel.z);
  s.bounce--;
}

}  // namespace

void update_straight(Game& g, Shot& s, int) {
  const Vec3 old = s.pos;
  const float speed = length(s.vel);
  s.pos = s.pos + s.vel * DT;
  s.left -= speed * DT;
  if (s.kind == SK_FLAME) {
    s.r += 0.012f;
    s.vel = s.vel * 0.985f;
  }
  float t;
  int hx, hz;
  if (level_trace(&g.L, old, s.pos, &t, &hx, &hz)) {
    const Vec3 hp = old + (s.pos - old) * t;
    if (s.bounce > 0 && bounces_on(g, hx, hz)) {
      bounce_shot(g, s, hp, hx, hz);
      burst(g, hp, 2, shot_col(s), 1.2f);
    } else {
      if (s.owner >= 0 && hx >= 0 && hz >= 0 && hx < g.L.W && hz < g.L.H) {
        const int d = g.L.dyn_at[hz][hx];
        if (d >= 0 && g.L.dyn[d].type == C_BREAK) crate_damage(g, d, s.kind == SK_FLAME ? s.dmg * 0.6f : s.dmg, old);
        if (d >= 0 && g.L.dyn[d].type == C_TARGET) task_target_damage(g, d, s.dmg, s.owner, !s.special);   // (0.6) target of the zone's task
      }
      card_shot_blast(g, s, hp, -1);            // COLPI ESPLOSIVI
      s.alive = false;
      if (s.kind == SK_FLAME) puff(g, hp, PK_FLAME, PC_FIRE, v3(0, 1.0f, 0), 0.8f, 14);
      else burst(g, hp, 3, shot_col(s), 1.5f);
      return;
    }
  }
  if (s.left <= 0.0f || s.pos.y < 0.02f) {
    s.alive = false;
    if (s.kind == SK_FROST) puff(g, s.pos, PK_SNOW, PC_SNOW, v3(0, 0.5f, 0), 0.9f, 16);
    else if (s.kind != SK_FLAME) burst(g, s.pos, 2, shot_col(s), 1.0f);
    return;
  }
  // Map bombs: any shot lights them.
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (!g.item_on[it] || mi.kind != IT_BOMB) continue;
    const Vec3 bp = cell_center(&g.L, mi.cx, mi.cz);
    if (dist2d(bp, s.pos) > 0.3f + s.r || s.pos.y > mi.y + 0.9f) continue;
    light_item_bomb(g, it, s.owner >= 0 ? s.owner : -1, BOMB_FUSE);
    if (s.kind != SK_FLAME) { s.alive = false; return; }
  }
  if (s.owner >= 0) {
    const Vec3 dir = normalize(v3(s.vel.x, 0.0f, s.vel.z));
    const int block = boss_ring_at(g, s.pos, s.r);            // (0.12) a block of the ring round the boss stops it
    if (block >= 0) {
      boss_ring_hit(g, block, s.dmg, s.owner, !s.special);
      card_shot_blast(g, s, s.pos, -1);
      burst(g, s.pos, 2, shot_col(s), 1.8f);
      s.alive = false;
      return;
    }
    for (int k = 0; k < MAX_MONSTERS; ++k) {
      Monster& m = g.mo[k];
      if (!m.alive || m.rise > 0 || m.under || ((s.hit >> k) & 1u)) continue;     // (0.7) under the ground: the shot passes over
      if (dist2d(s.pos, m.pos) > monster_r(m) + s.r) continue;
      const bool fl = MONS[m.type].flying;
      // (0.6) a flying mini-boss is bigger: so is the height at which the shots find it
      const float tall = m.elite ? ELITE_SCALE : 1.0f;
      const float base = fl ? m.fly - 0.6f * tall : -0.3f, top = fl ? m.fly + 0.5f * tall : monster_h(m) + 0.8f;
      if (s.pos.y < base || s.pos.y > top) continue;
      damage_monster(g, k, s.dmg, s.owner, dir, shot_knock(s.kind), !s.special);
      if (s.kind == SK_FROST && m.alive) {
        m.slow_t = 90;
        m.slow_k = (s.fx & SFX_DEEP) ? FROST_SLOW_DEEP : FROST_SLOW;      // GELO PROFONDO: -60% instead of -40%
        puff(g, s.pos, PK_SNOW, PC_SNOW, v3(0, 0.6f, 0), 1.0f, 18);
      }
      if (m.alive) card_shot_hit(g, k, s);        // combo: burns, slowdown, vapor
      card_shot_blast(g, s, s.pos, k);            // COLPI ESPLOSIVI: the monsters around
      if (s.kind == SK_FLAME) {
        s.hit |= 1ull << k;
        continue;
      }
      if (s.pierce > 0) {                       // PERFORANTE: goes past this monster
        s.pierce--;
        s.hit |= 1ull << k;
        burst(g, s.pos, 2, shot_col(s), 1.5f);
        continue;
      }
      burst(g, s.pos, 3, shot_col(s), 2.0f);
      s.alive = false;
      return;
    }
    if (g.boss.alive && !g.boss.under && !s.hit_boss && dist2d(s.pos, g.boss.pos) < boss_r(g) + s.r && s.pos.y < boss_h(g)) {
      damage_boss(g, s.dmg, s.owner, !s.special);
      card_shot_blast(g, s, s.pos, -1);
      if (s.kind == SK_FLAME) s.hit_boss = true;
      else if (s.pierce > 0) {
        s.pierce--;
        s.hit_boss = true;
      } else {
        burst(g, s.pos, 3, shot_col(s), 2.0f);
        s.alive = false;
      }
    }
    return;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive) continue;
    if (dist2d(s.pos, p.pos) > PL_R + s.r) continue;
    if (s.pos.y < p.pos.y - 0.1f || s.pos.y > p.pos.y + PL_H + 0.1f) continue;
    hurt_player(g, j, s.dmg, old, 2.5f);
    burst(g, s.pos, 4, shot_col(s), 2.0f);
    s.alive = false;
    return;
  }
}

namespace {

// (0.6) The standing target of the current zone's task nearest to p (within 16 m), for the rockets.
bool rocket_target(Game& g, Vec3 p, Vec3* out) {
  const ZoneDef& zd = g.L.zones[g.zone];
  float bd = 16.0f;
  bool found = false;
  for (int k = 0; k < zd.ntargets; ++k) {
    const DynCell& dc = g.L.dyn[zd.target[k]];
    if (dc.hp <= 0.0f) continue;
    const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
    const float d = dist2d(c, p);
    if (d < bd) { bd = d; *out = v3(c.x, 1.0f, c.z); found = true; }
  }
  return found;
}

// Astro's rockets: they spread out, then each one chases a different monster.
void update_crow(Game& g, Shot& s, int idx) {
  if (s.life > 10) {
    bool ok = false;
    // (0.7) Who is under the ground is no target: the rocket looks for another one.
    if (s.target >= 0) ok = g.mo[s.target].alive && g.mo[s.target].rise == 0 && !g.mo[s.target].under;
    else if (s.target == -2) ok = g.boss.alive && !g.boss.under;
    if (!ok) {
      int best = -1;
      float bd = 16.0f;
      for (int pass = 0; pass < 2 && best < 0; ++pass)
        for (int k = 0; k < MAX_MONSTERS; ++k) {
          const Monster& m = g.mo[k];
          if (!m.alive || m.rise > 0 || m.under) continue;
          bool taken = false;
          if (pass == 0)
            for (int o = 0; o < MAX_SHOTS; ++o)
              if (o != idx && g.sh[o].alive && g.sh[o].kind == SK_ROCKET && g.sh[o].target == k) taken = true;
          if (taken) continue;
          const float d = dist2d(m.pos, s.pos);
          if (d < bd) { bd = d; best = k; }
        }
      if (best >= 0) s.target = best;
      else s.target = g.boss.alive && !g.boss.under ? -2 : -1;
    }
    // (0.6) Nobody to chase: the nearest standing target of the zone's task, if there is one.
    Vec3 tgt = v3(0, 0, 0);
    const bool to_target = s.target == -1 && rocket_target(g, s.pos, &tgt);
    if (s.target != -1 || to_target) {
      const Vec3 tp = to_target ? tgt : (s.target >= 0 ? monster_center(g.mo[s.target]) : g.boss.pos + v3(0, 2.0f, 0));
      const float want = yaw_of(tp.x - s.pos.x, tp.z - s.pos.z);
      const float diff = d_wrap_pi(want - s.yaw);
      s.yaw = d_wrap_pi(s.yaw + clampf(diff, -6.0f * DT, 6.0f * DT));
      s.pos.y += clampf(tp.y - s.pos.y, -2.0f * DT, 2.0f * DT);
    }
  }
  const float speed = fminf(12.0f, 6.5f + 0.12f * (float)s.life);
  s.vel = dir_yaw(s.yaw) * speed;
  s.pos = s.pos + s.vel * DT;
  if ((s.life & 3) == 0) puff(g, s.pos, PK_PUFF, PC_WHITE, v3(0, 0.3f, 0), 0.5f, 18);   // rocket smoke trail
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under) continue;
    if (dist2d(s.pos, m.pos) > monster_r(m) + 0.35f) continue;
    damage_monster(g, k, s.dmg, s.owner, dir_yaw(s.yaw), 2.0f, false);
    burst(g, s.pos, 8, PC_FIRE, 3.0f);
    s.alive = false;
    return;
  }
  if (g.boss.alive && !g.boss.under && dist2d(s.pos, g.boss.pos) < boss_r(g) + 0.3f) {
    damage_boss(g, s.dmg, s.owner, false);
    burst(g, s.pos, 8, PC_FIRE, 3.0f);
    s.alive = false;
    return;
  }
  // (0.6) A standing target in the way: the rocket bursts on it.
  int tcx, tcz;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &tcx, &tcz) && g.L.cell[tcz][tcx] == C_TARGET && s.pos.y < TARGET_H) {
    const int d = g.L.dyn_at[tcz][tcx];
    if (d >= 0 && g.L.dyn[d].hp > 0.0f) {
      task_target_damage(g, d, s.dmg, s.owner, false);
      burst(g, s.pos, 8, PC_FIRE, 3.0f);
      s.alive = false;
      return;
    }
  }
  if (--s.left <= 0.0f) {
    s.alive = false;
    burst(g, s.pos, 6, PC_GREY, 2.0f);
  }
}

// Lobbed shots: Zolfo's lava bubbles and the gladiator's javelins.
void update_lob(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  bool hit = s.pos.y <= top;
  if (!hit && s.kind == SK_LAVA && g.boss.alive && !g.boss.under && dist2d(s.pos, g.boss.pos) < boss_r(g) && s.pos.y < boss_h(g)) hit = true;
  if (!hit) {
    if ((s.life & 1) == 0) puff(g, s.pos, s.kind == SK_LAVA ? PK_FLAME : PK_PUFF, s.kind == SK_LAVA ? PC_FIRE : PC_WHITE, v3(0, 0, 0), s.kind == SK_LAVA ? 0.5f : 0.35f, 12);
    return;
  }
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (s.kind == SK_LAVA) {
    explode(g, p, 1.6f, s.dmg, s.owner, 3.5f, false, EL_FIRE);
    return;
  }
  // Javelin: hurts nearby players.
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > 1.4f + PL_R || q.pos.y > p.y + 1.6f) continue;
    hurt_player(g, j, s.dmg, p, 5.0f);
  }
  burst(g, p + v3(0, 0.2f, 0), 10, PC_SAND, 4.0f);       // planted javelin: sand and dust
  for (int k = 0; k < 5; ++k) puff(g, p + v3(0, 0.3f, 0), PK_PUFF, PC_SAND, rng_vec(g, 2.0f, 1.0f, 0.0f, 2.0f), 1.1f, 24);
  Marker* mk = marker_new(g, MK_BLAST, p, 1.4f, 12);
  (void)mk;
  add_shake(g, 0.08f);
  ev_sound(g, SND_JAVELIN, p);
}

// Arrows of the terracotta archers: lobbed like the javelins (they pass over low walls and crates),
// with a light trail. Where they land they hurt whoever is in the red circle (radius s.r), raise a
// bit of dust and stay stuck in the ground for ARROW_STUCK frames: negative life, counting up to 0
// (shots_update raises it by one every frame; the drawing code sinks it at the end).
const int ARROW_STUCK = 40;

void update_arrow(Game& g, Shot& s, int) {
  if (s.life <= 0) {
    if (s.life == 0) s.alive = false;
    return;
  }
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) {
    if ((s.life & 1) == 0) puff(g, s.pos, PK_PUFF, PC_WHITE, v3(0, 0, 0), 0.32f, 12);
    return;
  }
  if (level_pit_at(&g.L, s.pos.x, s.pos.z)) {   // landed in the cenote: disappears down the pit
    s.alive = false;
    return;
  }
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > s.r + PL_R || q.pos.y > p.y + 1.2f) continue;
    hurt_player(g, j, s.dmg, p, 2.5f);
  }
  burst(g, p + v3(0, 0.1f, 0), 3, PC_SAND, 1.6f);
  for (int k = 0; k < 3; ++k) puff(g, p + v3(0, 0.15f, 0), PK_PUFF, PC_SAND, rng_vec(g, 0.9f, 0.5f, 0.0f, 0.9f), 0.55f, 18);
  ev_sound(g, SND_ARROW_LAND, p);
  s.pos = p;
  s.life = -ARROW_STUCK;
}

// (0.7) Lobbed stones of the Moon (spitters, the worm, the ancient golem's boulder): they fly like the
// javelins, with a trail of dust. Where they land they hurt whoever is in their red circle (radius
// s.r) and burst into pebbles and dust, the bigger the more they shake; into a pit or a den they fall
// without hurting anybody.
void update_stone(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) {
    if ((s.life & 3) == 0) puff(g, s.pos, PK_PUFF, PC_REGOLITH, v3(0, 0, 0), 0.25f + 0.15f * s.r, 14);
    return;
  }
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) {          // down a crevasse or a den
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(0, 1.2f, 0), 0.8f, 20);
    return;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > s.r + PL_R || q.pos.y > p.y + 1.2f) continue;
    hurt_player(g, j, s.dmg, p, 3.0f + 1.5f * s.r);
  }
  burst(g, p + v3(0, 0.2f, 0), 4 + (int)(4.0f * s.r), PC_BASALT, 2.5f + s.r);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.4f;
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, PC_REGOLITH, v3(d_cos(a) * 1.5f * s.r, 0.8f, d_sin(a) * 1.5f * s.r), 0.7f + 0.3f * s.r, 26);
  }
  marker_new(g, MK_BLAST, p, s.r, 12);
  add_shake(g, 0.04f * s.r);
  ev_sound(g, SND_STONE_LAND, p);
}

// (0.8) Meteorites of Mars (the moon in the sky of Phobos and Deimos): like the stones, with a trail of
// sparks and red dust; where they land they hurt whoever is in their red circle (radius s.r), down a
// ravine they fall without hurting anybody.
void update_meteor(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) {
    if ((s.life & 1) == 0) puff(g, s.pos, (s.life & 2) ? PK_FLAME : PK_PUFF, (s.life & 2) ? PC_FIRE : PC_MARS_DUST, v3(0, 0, 0), 0.3f + 0.2f * s.r, 14);
    return;
  }
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) {
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, PC_MARS_DUST, v3(0, 1.2f, 0), 0.8f, 20);
    return;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > s.r + PL_R || q.pos.y > p.y + 1.2f) continue;
    hurt_player(g, j, s.dmg, p, 3.0f + 1.5f * s.r);
  }
  burst(g, p + v3(0, 0.2f, 0), 4 + (int)(4.0f * s.r), PC_BASALT, 2.5f + s.r);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.4f;
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, PC_MARS_DUST, v3(d_cos(a) * 1.5f * s.r, 0.8f, d_sin(a) * 1.5f * s.r), 0.7f + 0.3f * s.r, 26);
  }
  marker_new(g, MK_BLAST, p, s.r, 12);
  add_shake(g, 0.05f * s.r);
  ev_sound(g, SND_METEOR, p);
}

// (0.9) Venus: the drop of acid (SK_ACID) and the bubble of lava (SK_MAGMA). Lobbed like the stones, with a
// trail of green drops or of flames; where they land they hurt whoever is in their red circle (radius s.r) and
// leave a pool of their kind as wide as it (on the lava: nothing more, it is lava already); down a hole they
// fall without hurting anybody.
void land_pool_shot(Game& g, Shot& s, bool acid) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) {
    if ((s.life & 1) == 0) puff(g, s.pos, acid ? PK_PUFF : PK_FLAME, acid ? PC_ACID : PC_FIRE, v3(0, 0, 0), 0.3f + 0.15f * s.r, 12);
    return;
  }
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) {
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, acid ? PC_ACID : PC_ASH, v3(0, 1.2f, 0), 0.8f, 20);
    return;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > s.r + PL_R || q.pos.y > p.y + 1.2f) continue;
    hurt_player(g, j, s.dmg, p, 2.0f + s.r);
  }
  burst(g, p + v3(0, 0.2f, 0), 4 + (int)(3.0f * s.r), acid ? PC_ACID : PC_MAGMA, 2.5f + s.r);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.4f;
    puff(g, p + v3(0, 0.2f, 0), acid ? PK_PUFF : PK_FLAME, acid ? PC_ACID : PC_FIRE, v3(d_cos(a) * 1.2f * s.r, 0.8f, d_sin(a) * 1.2f * s.r),
         0.6f + 0.3f * s.r, 22);
  }
  if (level_type_at(&g.L, p.x, p.z) != C_LAVA) pool_new(g, p, s.r, acid ? ACID_POOL_T : MAGMA_POOL_T, acid ? POOL_ACID : POOL_LAVA);
  add_shake(g, 0.03f * s.r);
  ev_sound(g, acid ? SND_ACID_SPLASH : SND_SIZZLE, p);
}
void update_acid(Game& g, Shot& s, int) { land_pool_shot(g, s, true); }
void update_magma(Game& g, Shot& s, int) { land_pool_shot(g, s, false); }

// (0.10) The rocket fist of the iron golems of Mercury (fist_new): out along its lane Shot::left metres (to its end or to
// the first wall), then back along it to where it started (Shot::dest); Shot::bounce 0 on the way out, 1 on the way back,
// Shot::hit the heroes it has hit on this leg. Whoever it finds (not over it: it can be jumped) takes the hit and is
// pushed out of the lane on the side they were on: once on the way out, once on the way back. Not whoever was thrown up
// and cannot get out of its way (Player::tramp_t: in the air without control, or back on the ground for a moment), as the
// blows along the lanes of the monsters of Mercury and the flames of Venus: the fist goes on (it may find them later).
void update_fist(Game& g, Shot& s, int) {
  const float speed = length(s.vel);
  const Vec3 d = speed > 1e-4f ? s.vel * (1.0f / speed) : v3(0.0f, 0.0f, 1.0f);
  const float step = fminf(speed * DT, s.left);
  s.pos = s.pos + d * step;
  s.left -= step;
  s.yaw = yaw_of(d.x, d.z);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || ((s.hit >> j) & 1u) || p.tramp_t != 0) continue;
    if (p.pos.y > s.pos.y - 0.15f || p.pos.y + PL_H < s.pos.y) continue;     // jumped over it
    if (dist2d(s.pos, p.pos) > PL_R + s.r) continue;
    s.hit |= 1ull << j;
    const float side = (p.pos.x - s.dest.x) * d.z - (p.pos.z - s.dest.z) * d.x;
    const Vec3 n = side >= 0.0f ? v3(d.z, 0.0f, -d.x) : v3(-d.z, 0.0f, d.x);
    if (hurt_player(g, j, s.dmg, p.pos - n - d * 0.3f, 7.0f)) burst(g, s.pos, 6, PC_IRON, 3.0f);
    add_shake(g, 0.08f);
  }
  if ((s.life & 1) == 0) puff(g, s.pos - d * 0.3f, (s.life & 2) ? PK_FLAME : PK_PUFF, (s.life & 2) ? PC_FIRE : PC_GREY, v3(0, 0.3f, 0), 0.4f, 12);
  if (s.left > 1e-4f) return;
  if (s.bounce == 0) {                   // the end of its lane: back along the same one
    s.bounce = 1;
    s.vel = s.vel * -1.0f;
    s.left = dist2d(s.pos, s.dest);
    s.hit = 0;
    burst(g, s.pos, 4, PC_IRON, 2.0f);
    return;
  }
  s.alive = false;                       // back where it started from
  burst(g, s.pos, 3, PC_IRON, 1.5f);
  ev_sound(g, SND_FIST_RETURN, s.pos);
}

// (0.11) Jupiter: a flash of lightning from pos to Shot::dest, seen for BOLT_FRAMES frames (its damage was done when it was
// fired: Nembo's bolt and rain, the lightning of the eels, of the eel king, of the boss). It stands still and hits nothing.
void update_bolt(Game& g, Shot& s, int) {
  (void)g;
  if (s.life >= BOLT_FRAMES) s.alive = false;
}

// (0.11) Jupiter: a block of ice lobbed by the Great Red Spot, as the stones of the Moon: where it lands it hurts whoever is
// in its red circle (radius s.r) and bursts into splinters of ice; into the void it falls without hurting anybody.
void update_ice(Game& g, Shot& s, int) {
  s.vel.y -= grav(g) * DT;
  s.pos = s.pos + s.vel * DT;
  int cx, cz;
  float top = 0.0f;
  if (level_cell(&g.L, s.pos.x, s.pos.z, &cx, &cz)) top = fmaxf(0.0f, level_top_at(&g.L, s.pos.x, s.pos.z));
  if (s.pos.y > top) {
    if ((s.life & 3) == 0) puff(g, s.pos, PK_SNOW, PC_SNOW, v3(0, 0, 0), 0.25f + 0.15f * s.r, 14);
    return;
  }
  s.alive = false;
  const Vec3 p = v3(s.pos.x, top, s.pos.z);
  if (level_hole_at(&g.L, p.x, p.z)) {
    puff(g, p + v3(0, 0.2f, 0), PK_PUFF, PC_CLOUD, v3(0, 1.2f, 0), 0.8f, 20);
    return;
  }
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& q = g.pl[j];
    if (!q.active || !q.alive) continue;
    if (dist2d(q.pos, p) > s.r + PL_R || q.pos.y > p.y + 1.2f) continue;
    hurt_player(g, j, s.dmg, p, 3.0f + 1.5f * s.r);
  }
  burst(g, p + v3(0, 0.2f, 0), 4 + (int)(4.0f * s.r), PC_SNOW, 2.5f + s.r);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.4f;
    puff(g, p + v3(0, 0.2f, 0), PK_SNOW, PC_SNOW, v3(d_cos(a) * 1.5f * s.r, 0.8f, d_sin(a) * 1.5f * s.r), 0.7f + 0.3f * s.r, 26);
  }
  marker_new(g, MK_BLAST, p, s.r, 12);
  add_shake(g, 0.04f * s.r);
  ev_sound(g, SND_ICE_DEBRIS, p);
}

}  // namespace

float fist_reach(const Game& g, Vec3 from, float yaw, float len) {
  const Vec3 d = dir_yaw(yaw);
  float t;
  int hx, hz;
  if (!level_trace(&g.L, from, from + d * len, &t, &hx, &hz)) return len;
  return fmaxf(0.0f, len * t - 0.3f);
}

Shot* fist_new(Game& g, int owner, Vec3 from, float yaw, float len, float speed, float dmg) {
  const float reach = fist_reach(g, from, yaw, len);
  Shot* s = shot_new(g, SK_FIST, owner, from, dir_yaw(yaw) * speed);
  if (!s) return 0;
  s->left = reach;
  s->dest = from;
  s->dmg = dmg;
  s->r = 0.35f;
  s->yaw = yaw;
  s->bounce = 0;
  s->hit = 0;
  ev_sound(g, SND_FIST_LAUNCH, from);
  return s;
}

// (0.12) Saturn: the ice slingers' stone (SK_SLING): as a block of ice where it lands, then it breaks into three pieces (SK_ICE)
// that land PIECE_FAR metres further on, fanned out round the way it came (Shot::yaw), each on its own circle marked while it
// flies; a piece only where there is ground of the zone, and nobody already under another mark.
void update_sling(Game& g, Shot& s, int i) {
  const float yaw = s.yaw, dmg = s.dmg;
  const int owner = s.owner;
  update_ice(g, s, i);
  if (s.alive) return;
  const Vec3 at = v3(s.pos.x, 0.0f, s.pos.z);
  for (int k = -1; k <= 1; ++k) {
    const Vec3 c = at + dir_yaw(yaw + 0.95f * (float)k) * saturno::PIECE_FAR;
    int cx, cz;
    if (!level_cell(&g.L, c.x, c.z, &cx, &cz) || g.L.zone[cz][cx] != g.zone || level_hole_at(&g.L, c.x, c.z) || level_top_at(&g.L, c.x, c.z) > 1.05f) continue;
    if (level_blocked(&g.L, at + v3(0, 1.2f, 0), c + v3(0, 1.2f, 0))) continue;
    mon::lob(g, SK_ICE, owner, at + v3(0, 0.4f, 0), c, saturno::PIECE_T, dmg * 0.6f, saturno::PIECE_R, saturno::PIECE_R);
  }
}

// (0.12) Anello's ring (SK_RING): out along its way until its range is over or something stops it (what breaks takes its blow, as
// from any other shot), then back to his hand, following him; every monster it passes over takes its damage once on the way out
// and once on the way back, the boss too. Coming back a wall ends it, and so does its thrower going down.
void update_ring(Game& g, Shot& s, int) {
  if (s.owner < 0 || s.owner >= MAX_PLAYERS || !g.pl[s.owner].active || !g.pl[s.owner].alive || s.life > RING_LIFE) {
    s.alive = false;
    burst(g, s.pos, 3, shot_col(s), 1.5f);
    return;
  }
  const Player& p = g.pl[s.owner];
  const Vec3 old = s.pos, hand = player_chest(p);
  if (s.target == 1) {
    const Vec3 to = hand - s.pos;
    const float d = length(to);
    if (d < 0.45f) {                                 // caught
      s.alive = false;
      return;
    }
    s.vel = to * (BOOM_V * 1.1f / d);
  }
  s.pos = s.pos + s.vel * DT;
  s.yaw += 0.35f;
  float t;
  int hx, hz;
  bool turn = false;
  if (level_trace(&g.L, old, s.pos, &t, &hx, &hz)) {
    const Vec3 hp = old + (s.pos - old) * t;
    if (hx >= 0 && hz >= 0 && hx < g.L.W && hz < g.L.H) {
      const int d = g.L.dyn_at[hz][hx];
      if (d >= 0 && g.L.dyn[d].type == C_BREAK) crate_damage(g, d, s.dmg, old);
      if (d >= 0 && g.L.dyn[d].type == C_TARGET) task_target_damage(g, d, s.dmg, s.owner, !s.special);
    }
    burst(g, hp, 3, shot_col(s), 1.5f);
    if (s.target == 1) {
      s.alive = false;
      return;
    }
    const Vec3 back = normalize(old - hp);
    s.pos = v3(hp.x + back.x * 0.05f, hp.y, hp.z + back.z * 0.05f);
    turn = true;
  } else if (s.target == 0) {
    s.left -= BOOM_V * DT;
    turn = s.left <= 0.0f;
  }
  for (int it = 0; it < g.L.nitems; ++it) {          // (the bombs of the map: it lights them and goes on)
    const MapItem& mi = g.L.items[it];
    if (!g.item_on[it] || mi.kind != IT_BOMB) continue;
    if (dist2d(cell_center(&g.L, mi.cx, mi.cz), s.pos) <= 0.3f + s.r && s.pos.y <= mi.y + 0.9f) light_item_bomb(g, it, s.owner, BOMB_FUSE);
  }
  const Vec3 dir = normalize(v3(s.vel.x, 0.0f, s.vel.z));
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under || ((s.hit >> k) & 1u) || dist2d(s.pos, m.pos) > monster_r(m) + s.r) continue;
    const bool fl = MONS[m.type].flying;
    const float tall = m.elite ? ELITE_SCALE : 1.0f;
    const float base = fl ? m.fly - 0.6f * tall : -0.3f, top = fl ? m.fly + 0.5f * tall : monster_h(m) + 0.8f;
    if (s.pos.y < base || s.pos.y > top) continue;
    s.hit |= 1ull << k;
    damage_monster(g, k, s.dmg, s.owner, dir, shot_knock(s.kind), !s.special);
    burst(g, s.pos, 2, shot_col(s), 1.5f);
    if (m.alive && has_card(p, CA_ANELLI_GELATI) && (m.slow_t <= 0 || m.slow_k >= BOOM_SLOW)) {
      m.slow_k = BOOM_SLOW;
      if (m.slow_t < BOOM_SLOW_T) m.slow_t = BOOM_SLOW_T;
      puff(g, s.pos, PK_SNOW, PC_SNOW, v3(0, 0.6f, 0), 0.8f, 14);
    }
  }
  const int block = boss_ring_at(g, s.pos, s.r);              // a block of the ring round the boss: it cuts it, once on each way (Shot::
  if (block >= 0 && !s.bounce) {                              // bounce), and goes on: he knows the rings
    s.bounce = 1;
    boss_ring_hit(g, block, s.dmg, s.owner, !s.special);
    burst(g, s.pos, 2, shot_col(s), 1.5f);
  }
  if (g.boss.alive && !g.boss.under && !s.hit_boss && dist2d(s.pos, g.boss.pos) < boss_r(g) + s.r && s.pos.y < boss_h(g)) {
    s.hit_boss = true;
    damage_boss(g, s.dmg, s.owner, !s.special);
    burst(g, s.pos, 2, shot_col(s), 1.5f);
  }
  if (turn) {                                        // back to his hand: whoever it meets again takes it again
    s.target = 1;
    s.hit = 0;
    s.hit_boss = false;
    s.bounce = 0;
  }
}

// The kinds of shot, in the order of ShotKind: push on the monster hit, colour of the sparks, how
// it moves.
const ShotDef SHOTS[NSHOTKINDS] = {
  { 0.6f,  PC_ENERGY, update_straight },    // SK_BULLET
  { 0.0f,  PC_GREY,   update_crow },        // SK_ROCKET (its push is in update_crow)
  { 1.2f,  PC_MOON,   update_straight },    // SK_SHARD
  { 0.8f,  PC_SNOW,   update_straight },    // SK_FROST
  { 0.15f, PC_FIRE,   update_straight },    // SK_FLAME
  { 0.0f,  PC_FIRE,   update_lob },         // SK_LAVA
  { 0.0f,  PC_WOOD,   update_arrow },       // SK_ARROW
  { 0.0f,  PC_BRONZE, update_lob },         // SK_JAVELIN
  { 0.0f,  PC_BASALT, update_stone },       // SK_STONE (0.7, the Moon)
  { 0.0f,  PC_BASALT, update_meteor },      // SK_METEOR (0.8, Mars: Phobos and Deimos)
  { 0.0f,  PC_STONE,  update_straight },    // SK_SPLINTER (0.8, Mars: the ring of Deimos)
  { 0.0f,  PC_ACID,   update_acid },        // SK_ACID (0.9, Venus: the acid spitters' drop)
  { 0.0f,  PC_MAGMA,  update_magma },       // SK_MAGMA (0.9, Venus: the bubble of lava of the monsters and of the dragon)
  { 0.0f,  PC_IRON,   update_fist },        // SK_FIST (0.10, Mercury: the rocket fist of the iron golems)
  { 0.0f,  PC_STONE,  update_straight },    // SK_FEATHER (0.10, Mercury: a feather of the winged messenger)
  { 0.5f,  PC_QUICKSILVER, update_straight },   // SK_DROP (0.10: Lesto's drop of quicksilver)
  { 0.0f,  PC_LIGHTNING, update_bolt },     // SK_BOLT (0.11, Jupiter: a flash of lightning)
  { 0.0f,  PC_SNOW,   update_ice },         // SK_ICE (0.11, Jupiter: a block of ice of the Great Red Spot)
  { 0.4f,  PC_SNOW,   update_ring },        // SK_RING (0.12, Saturn: Anello's ring of ice)
  { 0.0f,  PC_SNOW,   update_sling },       // SK_SLING (0.12, Saturn: the ice slingers' stone, it breaks in three)
  { 0.0f,  PC_SNOW,   update_fist },        // SK_BLOCK (0.12, Saturn: a block of the ring of the Guardian, out and back)
  { 1.6f,  PC_SNOW,   update_lump },        // SK_LUMP (0.13, Uranus: Rotolo's lump of ice, worlds/urano_gelo.cpp)
  { 0.8f,  PC_SNOW,   update_straight },    // SK_CHIP (0.13, a chip of it)
  { 0.0f,  PC_SNOW,   update_snowball },    // SK_SNOWBALL (0.13, the penguins' and the yeti's)
  { 0.0f,  PC_SNOW,   update_bigball },     // SK_BIGBALL (0.13, the penguin king's giant snowball)
  { 1.4f,  PC_WATER,   update_bubble },      // SK_BUBBLE (0.14, Neptune: Marea's bubble, worlds/nettuno_mare.cpp)
  { 0.0f,  PC_WATER,   update_lume },        // SK_LUME (0.14, the lantern fish's light: it stays lit on its circle, then bursts)
  { 0.0f,  PC_WATER,   update_ink },         // SK_INK (0.14, a jet of ink of the Kraken: where it lands a pool)
};

// --- effects --------------------------------------------------------------------

void add_shake(Game& g, float a) {
  if (a > g.shake) g.shake = a > 0.6f ? 0.6f : a;
}

void puff(Game& g, Vec3 p, int kind, int col, Vec3 vel, float size, int life) {
  int slot = -1;
  for (int i = 0; i < MAX_PARTICLES; ++i)
    if (!g.pa[i].alive) { slot = i; break; }
  if (slot < 0) return;
  Particle& q = g.pa[slot];
  q.alive = true;
  q.kind = (uint8_t)kind;
  q.col = (uint8_t)col;
  q.life = q.life0 = life;
  q.pos = p;
  q.vel = vel;
  q.size = size;
  q.spin = rng_f(g) * D_TWO_PI;
}

void burst(Game& g, Vec3 p, int n, int col, float speed) {
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * rng_f(g), s = speed * (0.4f + 0.6f * rng_f(g));
    const float vy = 2.0f + 3.0f * rng_f(g);
    const float size = 0.7f + 0.6f * rng_f(g);
    const int life = 22 + (int)(rng_next(g) % 24u);
    puff(g, p, PK_CUBE, col, v3(d_cos(a) * s, vy, d_sin(a) * s), size, life);
  }
}

// key identifies the target: a number that appeared recently on the same target is updated
// instead of adding another one on top (sign: '-', '+' or 0 for no sign). A number shown stays within
// FLOAT_MAX: in the game it never gets near it, but the tests defeat monsters with absurd damage, over
// and over on the same target, and the sum must not overflow.
static const int FLOAT_MAX = 999999;
static int float_clamp(long long v) { return (int)(v > FLOAT_MAX ? FLOAT_MAX : (v < -FLOAT_MAX ? -FLOAT_MAX : v)); }
void add_float(Game& g, Vec3 p, uint32_t rgb, int key, int value, char sign) {
  int slot = -1, oldest = 1 << 30;
  value = float_clamp(value);
  for (int i = 0; i < MAX_FLOATS; ++i) {
    FloatText& f = g.ft[i];
    if (f.alive && f.key == key && f.life > 30 && f.rgb == rgb) { slot = i; value = float_clamp((long long)value + f.value); break; }
  }
  if (slot < 0)
    for (int i = 0; i < MAX_FLOATS; ++i) {
      if (!g.ft[i].alive) { slot = i; break; }
      if (g.ft[i].life < oldest) { oldest = g.ft[i].life; slot = i; }
    }
  FloatText& f = g.ft[slot];
  f.alive = true;
  f.life = 48;
  f.key = key;
  f.value = value;
  f.rgb = rgb;
  f.pos = p;
  if (sign) snprintf(f.txt, sizeof(f.txt), "%c%d", sign, value);
  else snprintf(f.txt, sizeof(f.txt), "%d", value);
}

void add_float_text(Game& g, Vec3 p, uint32_t rgb, const char* txt) {
  int slot = 0, oldest = 1 << 30;
  for (int i = 0; i < MAX_FLOATS; ++i) {
    if (!g.ft[i].alive) { slot = i; break; }
    if (g.ft[i].life < oldest) { oldest = g.ft[i].life; slot = i; }
  }
  FloatText& f = g.ft[slot];
  f.alive = true;
  f.life = 70;
  f.key = -1;          // not added up with any number
  f.value = 0;
  f.rgb = rgb;
  f.pos = p;
  snprintf(f.txt, sizeof(f.txt), "%s", txt);
}

namespace {
const int HELP_PERIOD = 170;        // how often it calls for help (frames)
const float HELP_DIST = 10.0f;      // ...if someone is within this distance
}

void explorer_rescue(Game& g, Vec3 c) {
  if (g.explorer_free) return;
  g.explorer_free = true;
  g.expl_t = 0;
  g.expl_pos = v3(c.x, 0.0f, c.z);
  g.expl_yaw = 0.0f;
  burst(g, v3(c.x, 0.8f, c.z), 18, PC_GOLD, 4.5f);
  burst(g, v3(c.x, 0.6f, c.z), 10, PC_GREY, 3.5f);
  add_float_text(g, v3(c.x, 1.9f, c.z), 0xFFE14D, N_("GRAZIE!"));
  show_msg(g, tr("ESPLORATORE SALVATO!"), tr("una stella in più per questa mappa"), 0xFFE14D, 2, 150);
  ev_sound(g, SND_RESCUE, c);
  if (g.phase == PH_MAP_DONE) stars_late_explorer(g);     // the map was already finished: the star comes anyway
  plat_log("esploratore salvato (mappa %d, zona %d)", g.map_idx + 1, g.zone + 1);
}

void explorer_update(Game& g) {
  if (g.L.capsule_dyn < 0) return;
  const DynCell& dc = g.L.dyn[g.L.capsule_dyn];
  const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
  if (!g.explorer_free) {
    // In the capsule: calls for help when someone passes close enough.
    if (g.help_t > 0) { g.help_t--; return; }
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || dist2d(p.pos, c) > HELP_DIST) continue;
      add_float_text(g, v3(c.x, 1.7f, c.z), 0xFFFFFF, N_("AIUTO!"));
      ev_sound(g, SND_HELP, c);
      g.help_t = HELP_PERIOD;
      break;
    }
    return;
  }
  if (g.expl_t < 0) return;
  // Free: jumps out, celebrates, then hops away toward the start of the map.
  g.expl_t++;
  if (g.expl_t > 70) {
    const Vec3 home = g.L.zones[0].start[0];
    const Vec3 d = v3(home.x - g.expl_pos.x, 0.0f, home.z - g.expl_pos.z);
    const float l = length(d);
    if (l > 0.5f) {
      float nx = g.expl_pos.x + d.x / l * 2.6f * DT, nz = g.expl_pos.z + d.z / l * 2.6f * DT;
      level_push_out(&g.L, &nx, &nz, 0.0f, 0.25f, PL_STEP, BODY_WALK | BODY_PIT);
      level_body_guard(&g.L, g.expl_pos.x, g.expl_pos.z, &nx, &nz, 0.0f, 0.25f, PL_STEP, BODY_WALK | BODY_PIT);
      g.expl_pos.x = nx;
      g.expl_pos.z = nz;
      g.expl_yaw = yaw_of(d.x, d.z);
    }
  } else {
    g.expl_yaw = 0.0f;     // toward the camera
  }
  if (g.expl_t >= 220) {
    puff(g, v3(g.expl_pos.x, 0.5f, g.expl_pos.z), PK_PUFF, PC_WHITE, v3(0, 0.8f, 0), 1.0f, 20);
    burst(g, v3(g.expl_pos.x, 0.6f, g.expl_pos.z), 8, PC_GOLD, 3.0f);
    g.expl_t = -1;
  }
}

Marker* marker_new(Game& g, int kind, Vec3 pos, float r, int life) {
  for (int i = 0; i < MAX_MARKERS; ++i)
    if (!g.mk[i].alive) {
      Marker& m = g.mk[i];
      memset(&m, 0, sizeof(m));
      m.alive = true;
      m.kind = (uint8_t)kind;
      m.pos = pos;
      m.r = r;
      m.life = life;
      return &m;
    }
  return 0;
}

Marker* wave_new(Game& g, Vec3 c, float r, int frames, float dmg) {
  Marker* m = marker_new(g, MK_WAVE, v3(c.x, c.y, c.z), r, frames > 1 ? frames : 1);
  if (m) m->dmg = dmg;
  return m;
}

Marker* web_new(Game& g, Vec3 c, float r, int frames) {
  return marker_new(g, MK_WEB, v3(c.x, level_ground(&g.L, c.x, c.z, 0.0f, PL_STEP), c.z), r, frames > 1 ? frames : 1);
}

bool web_at(const Game& g, Vec3 p) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (m.alive && m.kind == MK_WEB && p.y <= m.pos.y + 0.3f && dist2d(m.pos, p) <= m.r) return true;
  }
  return false;
}

Marker* pool_new(Game& g, Vec3 c, float r, int frames, int kind) {
  if (level_hole_at(&g.L, c.x, c.z) || kind < 0 || kind >= NPOOLS) return 0;
  int n = 0, oldest = -1;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_POOL) continue;
    n++;
    if (oldest < 0 || m.t > g.mk[oldest].t) oldest = i;
  }
  if (n >= MAX_POOLS && oldest >= 0) g.mk[oldest].alive = false;     // the oldest gives way
  Marker* m = marker_new(g, MK_POOL, v3(c.x, level_ground(&g.L, c.x, c.z, 0.0f, PL_STEP), c.z), r, frames > 1 ? frames : 1);
  if (m) m->pool = (uint8_t)kind;
  return m;
}

Marker* trail_new(Game& g, Vec3 a, Vec3 b, int frames) {
  const float len = dist2d(a, b);
  Marker* m = marker_new(g, MK_TRAIL, v3(a.x, level_ground(&g.L, a.x, a.z, a.y, PL_STEP), a.z), 0.6f, frames > 1 ? frames : 1);
  if (!m) return 0;
  m->yaw = yaw_of(b.x - a.x, b.z - a.z);
  m->len = len;
  return m;
}

int pools_at(const Game& g, Vec3 p, bool grounded) {
  int bits = 0;
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_POOL || dist2d(m.pos, p) > m.r * pool_fade(m)) continue;
    if (m.pool == POOL_SULFUR) {
      if (m.t >= SULFUR_GROW && p.y <= m.pos.y + SULFUR_TOP) bits |= 1 << POOL_SULFUR;
    } else if (grounded && p.y <= m.pos.y + 0.3f) {
      bits |= 1 << m.pool;
    }
  }
  return bits;
}

namespace {

// (0.7) Shock waves: whoever is on the ground (feet within WAVE_TOP of the wave's level) while the
// front passes under them takes the wave's damage, once, and is pushed away from its centre. The front
// is a band WAVE_BAND wide on each side of wave_front, plus the hero's radius.
const float WAVE_TOP = 0.3f, WAVE_BAND = 0.15f, WAVE_KNOCK = 6.0f;

void wave_step(Game& g, Marker& m) {
  const float front = wave_front(m);
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!p.active || !p.alive || ((m.hitmask >> j) & 1u) || !p.grounded || p.pos.y > m.pos.y + WAVE_TOP) continue;
    if (fabsf(dist2d(p.pos, m.pos) - front) > PL_R + WAVE_BAND) continue;
    m.hitmask |= (uint8_t)(1u << j);
    hurt_player(g, j, m.dmg, m.pos, WAVE_KNOCK);
  }
}

// (0.10) Lesto's silver trail: the monsters on the ground on it (their centre within its width of the stretch) go slower
// while they are on it and a little after (a slowdown as the ice's, never weaker than one they already have).
void trail_step(Game& g, const Marker& m) {
  const Vec3 d = dir_yaw(m.yaw);
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& o = g.mo[k];
    if (!o.alive || o.rise > 0 || o.under || MONS[o.type].flying) continue;
    const float vx = o.pos.x - m.pos.x, vz = o.pos.z - m.pos.z, along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
    if (along < -m.r || along > m.len + m.r || fabsf(across) > m.r + monster_r(o)) continue;
    if (o.slow_t <= 0 || o.slow_k >= TRAIL_SLOW) {
      o.slow_k = TRAIL_SLOW;
      if (o.slow_t < 20) o.slow_t = 20;
    }
  }
}

}  // namespace

// Cracks already marked: the stones spring up at their time whatever their maker is doing meanwhile.
// Whoever stands between two marks (or where the three cracks of the gladiator's last phase start
// together) is hit only once: the cracks made in the same frame (the same attack: they have the same
// age) take note of whoever one of them hits.
void cracks_update(Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_ROOT || m.done || m.t < m.fire_at) continue;
    m.done = true;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (!p.active || !p.alive || p.pos.y > 1.0f || ((m.hitmask >> j) & 1u)) continue;
      if (dist2d(p.pos, m.pos) > m.r + PL_R * 0.5f) continue;
      for (int k = 0; k < MAX_MARKERS; ++k)
        if (g.mk[k].alive && g.mk[k].kind == MK_ROOT && g.mk[k].t == m.t) g.mk[k].hitmask |= (uint8_t)(1u << j);
      hurt_player(g, j, m.dmg, m.pos, 4.0f);
      g.pl[j].kx *= 0.5f;
    }
    burst(g, m.pos + v3(0, 0.3f, 0), 4, PC_STONE, 2.5f);
    add_shake(g, 0.03f);
  }
}

void effects_update(Game& g) {
  for (int i = 0; i < MAX_PARTICLES; ++i) {
    Particle& q = g.pa[i];
    if (!q.alive) continue;
    if (--q.life <= 0) { q.alive = false; continue; }
    q.spin += 0.25f;
    switch (q.kind) {
      case PK_CUBE: case PK_LEAF: case PK_SPARK:
        q.vel.y -= (q.kind == PK_LEAF ? 4.0f : grav(g)) * DT;
        if (q.kind == PK_LEAF) { q.vel.x *= 0.96f; q.vel.z *= 0.96f; }
        q.pos = q.pos + q.vel * DT;
        if (q.pos.y < 0.05f && q.kind != PK_SPARK) {
          q.pos.y = 0.05f;
          q.vel.y = -q.vel.y * 0.35f;
          q.vel.x *= 0.6f;
          q.vel.z *= 0.6f;
        }
        break;
      default:
        q.vel = q.vel * 0.93f;
        q.vel.y += (q.kind == PK_SNOW ? -0.6f : 0.9f) * DT;
        q.pos = q.pos + q.vel * DT;
        break;
    }
  }
  for (int i = 0; i < MAX_FLOATS; ++i) {
    FloatText& f = g.ft[i];
    if (!f.alive) continue;
    if (--f.life <= 0) { f.alive = false; continue; }
    f.pos.y += 1.3f * DT;
  }
  for (int i = 0; i < MAX_MARKERS; ++i) {
    Marker& m = g.mk[i];
    if (m.alive && m.kind == MK_WAVE && g.screen == SC_PLAY) wave_step(g, m);     // (0.7) shock waves
    if (m.alive && m.kind == MK_TRAIL && g.screen == SC_PLAY) trail_step(g, m);   // (0.10) Lesto's silver trail
    if (m.alive && ++m.t >= m.life) m.alive = false;
  }
  if (g.msg_t > 0) g.msg_t--;
  g.shake *= 0.86f;
  if (g.shake < 0.004f) g.shake = 0.0f;
  // Bushes and tall grass get squashed when someone walks through them.
  for (int d = 0; d < g.L.ndyn; ++d) {
    const DynCell& dc = g.L.dyn[d];
    if (g.crate_hit[d] > 0) g.crate_hit[d]--;
    if (g.tramp_t[d] > 0) g.tramp_t[d]--;
    if (dc.type != C_BUSH && dc.type != C_GRASS) continue;
    const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
    float want = 0.0f;
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& p = g.pl[j];
      if (p.active && p.alive && fabsf(p.pos.x - c.x) < 0.85f && fabsf(p.pos.z - c.z) < 0.85f && p.pos.y < 0.6f) want = 1.0f;
    }
    g.squash[d] += (want - g.squash[d]) * 0.18f;
  }
}

// --- damage -----------------------------------------------------------------------

// FURIA (crate power-up): that player's damage is doubled, whatever deals it.
static float fury(Game& g, float dmg, int owner) {
  return owner >= 0 && owner < MAX_PLAYERS && g.pl[owner].pw_t[PW_FURY] > 0 ? dmg * PW_FURY_K : dmg;
}

void damage_monster(Game& g, int k, float dmg, int owner, Vec3 dir, float knock, bool charges) {
  Monster& m = g.mo[k];
  if (!m.alive || m.flee > 0) return;        // (0.6) whoever is running away is nobody's kill
  if (m.under) return;                       // (0.7) under the ground nothing reaches it
  if (m.type == MO_RIVALE) { duel_hit(g, k, dmg, owner, dir, knock, charges); return; }     // (0.15) Contro: it is the hero who takes it
  // (0.6) Everyone down, the zone is about to start again with the mini-boss at full health: like
  // the boss, it takes nothing more (a fire that still burns, a bomb in flight would defeat it now,
  // with its experience and its power-up, and then it would be back).
  if (m.elite && g.phase == PH_WIPE) return;
  dmg = fury(g, dmg, owner);
  if (MONS[m.type].guard) dmg = MONS[m.type].guard(g, m, dmg, owner);   // (0.14) the side that stops the blows (the crab)
  if (MONS[m.type].hurt) dmg = MONS[m.type].hurt(g, m, dmg);   // (0.8) what it really takes (Mars's rover stunned: more)
  m.hp -= dmg;
  if (m.hp < 0.05f) m.hp = 0.0f;             // (1.0) life (+3% a planet) and blows (+3% a level) in proportion: no crumb left by the rounding asks for one blow more
  const int hurt = dmg >= 4.0f ? 8 : 2;      // small, continuous damage (blizzard): just a twitch
  if (m.hurt < hurt) m.hurt = hurt;
  m.shown = 150;
  m.reveal = 60;
  m.sq_v -= dmg >= 4.0f ? 2.0f : 0.3f;
  const float kk = m.elite ? 0.1f : MONS[m.type].push;   // a mini-boss hardly moves; the others as their kind does
  m.kx += dir.x * knock * kk;
  m.kz += dir.z * knock * kk;
  if (MONS[m.type].planted) m.kx = m.kz = 0.0f;                         // (0.14) the tentacle: nothing moves it
  if (knock > 0.0f) m.push_by = (int8_t)(owner >= 0 && owner < MAX_PLAYERS ? owner + 1 : 0);   // who pushed it (cenote, monsters.cpp)
  if (dmg > 0.0f)
    add_float(g, v3(m.pos.x, m.pos.y + (MONS[m.type].flying ? m.fly + 0.5f : monster_h(m) + 0.4f), m.pos.z), charges ? 0xFFFFFF : 0xFFE14D,
              1 + k, (int)(dmg + 0.5f), 0);
  if (owner >= 0 && dmg >= 4.0f && m.hp > 0.0f) ev_sound(g, SND_HIT, m.pos);   // small, continuous damage makes no noise
  if (owner >= 0 && owner < MAX_PLAYERS) {
    Player& p = g.pl[owner];
    p.dmg_done += dmg;
    if (charges) {
      const float cost = pl_special_cost(p);     // SUPER CARICA
      const bool was = p.charge >= cost;
      p.charge = fminf(cost, p.charge + dmg);
      if (!was && p.charge >= cost && p.alive) ev_sound(g, SND_SPECIAL_READY, p.pos);
    }
  }
  if (m.hp <= 0.0f) kill_monster(g, k, owner);
}

Vec3 boss_ring_pos(const Boss& b, int k) {
  const float a = b.phase + D_TWO_PI * (float)k / (float)(b.ring_n > 0 ? b.ring_n : 1);
  return v3(b.pos.x + d_sin(a) * b.ring_r, 0.0f, b.pos.z + d_cos(a) * b.ring_r);
}

int boss_ring_at(const Game& g, Vec3 p, float r) {
  const Boss& b = g.boss;
  if (b.ring_n <= 0 || !b.alive || p.y > 2.2f) return -1;
  const float d = dist2d(p, b.pos);
  if (d > b.ring_r + b.ring_half + r || d < b.ring_r - b.ring_half - r) return -1;
  for (int k = 0; k < b.ring_n; ++k)
    if (b.ring_hp[k] > 0.0f && dist2d(p, boss_ring_pos(b, k)) < b.ring_half + r) return k;
  return -1;
}

void boss_ring_hit(Game& g, int k, float dmg, int owner, bool charges) {
  Boss& b = g.boss;
  if (k < 0 || k >= b.ring_n || b.ring_hp[k] <= 0.0f || g.phase == PH_WIPE) return;
  dmg = fury(g, dmg, owner);
  b.ring_hp[k] -= dmg;
  const Vec3 p = boss_ring_pos(b, k);
  add_float(g, p + v3(0, 1.9f, 0), 0x9FE0F0, 100 + k, (int)(dmg + 0.5f), 0);
  if (owner >= 0 && owner < MAX_PLAYERS) {
    Player& q = g.pl[owner];
    b.aggro[owner] += 0.5f * dmg;
    q.dmg_done += dmg;
    if (charges) {
      const bool was = q.charge >= pl_special_cost(q);
      q.charge = fminf(pl_special_cost(q), q.charge + dmg);
      if (!was && q.charge >= pl_special_cost(q) && q.alive) ev_sound(g, SND_SPECIAL_READY, q.pos);
    }
  }
  if (b.ring_hp[k] > 0.0f) {
    if (dmg >= 4.0f) ev_sound(g, SND_CRATE_HIT, p);
    return;
  }
  b.ring_hp[k] = 0.0f;
  burst(g, p + v3(0, 0.8f, 0), 10, PC_SNOW, 4.0f);
  for (int j = 0; j < 4; ++j) puff(g, p + v3(0, 0.6f, 0), PK_SNOW, PC_SNOW, rng_vec(g, 2.0f, 0.5f, 1.0f, 2.0f), 0.9f, 24);
  ev_sound(g, SND_CRATE_BREAK, p);
}

void damage_boss(Game& g, float dmg, int owner, bool charges) {
  Boss& b = g.boss;
  if (!b.alive || g.phase == PH_WIPE) return;   // everyone down: restarting, shots in flight don't count
  if (b.under) return;                          // (0.7) under the ground nothing reaches it
  dmg = fury(g, dmg, owner);
  if (b.shut) {
    // (0.11) Its eye is shut (the Great Red Spot): the hit is lost in the wind. Its grey numbers (not the white or the yellow
    // ones of a hit that counts, nor added to them), nothing to its health, to the special, to its aggro.
    if (dmg > 0.0f) add_float(g, v3(b.pos.x, 4.8f, b.pos.z + 1.0f), 0x9A9A9A, 91, (int)(dmg + 0.5f), 0);
    return;
  }
  // (0.12) The ring round it still holds: half of what gets past it (a shot between two blocks, a bomb, the lightning, a leap) is
  // for the block nearest to whoever struck.
  if (b.ring_n > 0 && !b.exposed) {
    const Vec3 from = owner >= 0 && owner < MAX_PLAYERS ? g.pl[owner].pos : b.pos;
    int near = -1;
    for (int k = 0; k < b.ring_n; ++k)
      if (b.ring_hp[k] > 0.0f && (near < 0 || dist2d(from, boss_ring_pos(b, k)) < dist2d(from, boss_ring_pos(b, near)))) near = k;
    if (near >= 0) {
      dmg *= 0.5f;
      boss_ring_hit(g, near, dmg, -1, false);
    }
  }
  dmg = boss_hurt(g, dmg);           // what it really takes now (the gladiator: little while roaring, more when stunned)
  b.hp -= dmg;
  if (owner >= 0 && owner < MAX_PLAYERS) b.aggro[owner] += dmg;   // whoever hits him hard gets chased
  if (b.hurt == 0 && dmg >= 4.0f) ev_sound(g, SND_HIT, b.pos);
  b.hurt = 6;
  b.shown = 150;
  b.sq_v -= 0.6f;
  add_float(g, v3(b.pos.x, 4.8f, b.pos.z + 1.0f), charges ? 0xFFFFFF : 0xFFE14D, 90, (int)(dmg + 0.5f), 0);
  if (owner >= 0 && owner < MAX_PLAYERS) {
    Player& p = g.pl[owner];
    p.dmg_done += dmg;
    if (charges) {
      const bool was = p.charge >= pl_special_cost(p);
      p.charge = fminf(pl_special_cost(p), p.charge + dmg);
      if (!was && p.charge >= pl_special_cost(p) && p.alive) ev_sound(g, SND_SPECIAL_READY, p.pos);
    }
  }
}

void explode(Game& g, Vec3 p, float radius, float dmg, int owner, float knock, bool big, int elem) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.under) continue;
    const float d = dist2d(m.pos, p) - monster_r(m);
    if (d > radius) continue;
    const float f = 1.0f - 0.5f * clampf(d / radius, 0.0f, 1.0f);
    Vec3 dir = v3(m.pos.x - p.x, 0.0f, m.pos.z - p.z);
    dir = length(dir) > 1e-3f ? normalize(dir) : dir_yaw(rng_f(g) * D_TWO_PI);
    damage_monster(g, k, dmg * f, owner, dir, knock * f, false);
    if (elem != EL_NONE && m.alive) card_elem_hit(g, k, owner, elem);   // VAPORE
  }
  if (g.boss.alive && !g.boss.under && dist2d(g.boss.pos, p) - boss_r(g) < radius) damage_boss(g, dmg * (big ? 0.7f : 1.0f), owner, false);
  if (big)
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      const Player& q = g.pl[j];
      if (!q.active || !q.alive) continue;
      const float d = dist2d(q.pos, p);
      if (d > radius) continue;
      Vec3 dir = v3(q.pos.x - p.x, 0.0f, q.pos.z - p.z);
      dir = length(dir) > 1e-3f ? normalize(dir) : dir_yaw(rng_f(g) * D_TWO_PI);
      const float f = 1.0f - 0.6f * clampf(d / radius, 0.0f, 1.0f);
      push_player(g, j, dir.x * knock * f, dir.z * knock * f, 0);
    }
  // The other nearby bombs are lit and explode right after.
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (g.item_on[it] && mi.kind == IT_BOMB && dist2d(cell_center(&g.L, mi.cx, mi.cz), p) < radius + 0.4f) light_item_bomb(g, it, owner, 15);
  }
  for (int i = 0; i < MAX_BOMBS; ++i) {
    Bomb& b = g.bo[i];
    if (b.alive && b.fuse > 15 && dist2d(b.pos, p) < radius + 0.4f) b.fuse = 15;
  }
  // Crates.
  const int r = (int)ceilf(radius);
  int pcx, pcz;
  if (level_cell(&g.L, p.x, p.z, &pcx, &pcz))
    for (int z = pcz - r; z <= pcz + r; ++z)
      for (int x = pcx - r; x <= pcx + r; ++x) {
        if (x < 0 || z < 0 || x >= g.L.W || z >= g.L.H) continue;
        const int d = g.L.dyn_at[z][x];
        if (d < 0 || (g.L.dyn[d].type != C_BREAK && g.L.dyn[d].type != C_TARGET)) continue;
        if (dist2d(cell_center(&g.L, x, z), p) >= radius + 0.5f) continue;
        if (g.L.dyn[d].type == C_TARGET) task_target_damage(g, d, dmg, owner, false);   // (0.6) a bomb: its normal damage
        else crate_damage(g, d, big ? 250.0f : dmg, p);
      }
  marker_new(g, MK_BLAST, v3(p.x, p.y, p.z), radius, big ? 16 : 12);
  const int n = big ? 16 : 8;
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n, s = radius * (2.0f + 2.0f * rng_f(g));
    const float vy = 1.5f + 2.0f * rng_f(g);
    const int life = 18 + (int)(rng_next(g) % 10u);
    puff(g, p + v3(0, 0.4f, 0), PK_FLAME, PC_FIRE, v3(d_cos(a) * s, vy, d_sin(a) * s), big ? 1.6f : 1.0f, life);
  }
  for (int k = 0; k < n / 2; ++k)
  {
    const Vec3 at = p + rng_vec(g, 0.5f, 0.5f, 0.0f, 0.5f);
    puff(g, at, PK_PUFF, PC_GREY, rng_vec(g, 2.0f, 2.0f, 1.0f, 2.0f), big ? 1.8f : 1.1f, 34);
  }
  burst(g, p + v3(0, 0.3f, 0), big ? 10 : 5, PC_DARK, 6.0f);
  add_shake(g, big ? 0.45f : 0.15f);
  ev_sound(g, big ? SND_EXPLODE : SND_EXPLODE_SMALL, p);
}

// --- bombs, talismans, crates -----------------------------------------------------

bool bomb_drop(Game& g, int i) {
  Player& p = g.pl[i];
  if (p.bombs <= 0) return false;
  Bomb* b = bomb_new(g);
  if (!b) return false;
  p.bombs--;
  b->alive = true;
  b->lit = true;
  b->owner = (int8_t)i;
  b->item = -1;
  b->pos = p.pos;
  b->vy = 0.0f;
  b->fuse = BOMB_FUSE;
  ev_sound(g, SND_BOMB_DROP, p.pos);
  plat_log("giocatore %d lascia una bomba (ne restano %d)", i + 1, p.bombs);
  return true;
}

void bombs_update(Game& g) {
  for (int i = 0; i < MAX_BOMBS; ++i) {
    Bomb& b = g.bo[i];
    if (!b.alive) continue;
    const float gnd = level_ground(&g.L, b.pos.x, b.pos.z, b.pos.y, 0.05f);
    if (b.pos.y > gnd) {
      b.vy -= grav(g) * DT;
      b.pos.y = fmaxf(gnd, b.pos.y + b.vy * DT);
    } else {
      b.vy = 0.0f;
    }
    if ((b.fuse & 3) == 0) puff(g, b.pos + v3(0.06f, 0.55f, 0), PK_SPARK, PC_GOLD, rng_vec(g, 1.0f, 2.0f, 0.0f, 1.0f), 0.5f, 8);
    if (--b.fuse > 0) continue;
    b.alive = false;
    const int before = g.kills;
    float radius = BOMB_RADIUS, dmg = BOMB_DMG;
    if (b.item < 0 && b.owner >= 0 && b.owner < MAX_PLAYERS && has_card(g.pl[b.owner], CA_BOMBE)) {
      radius *= 1.35f;                                // BOMBE GIGANTI: only those dropped by the card holder
      dmg *= 1.5f;
    }
    if (g.duel.on) duel_view(g, b.owner);       // (0.15)
    explode(g, b.pos + v3(0, 0.3f, 0), radius, dmg, b.owner, BOMB_KNOCK, true);
    plat_log("bomba esplosa (accesa da %d): %d mostri sconfitti", b.owner + 1, g.kills - before);
  }
}

void items_reset(Game& g, int zone) {
  for (int it = 0; it < g.L.nitems; ++it) {
    const MapItem& mi = g.L.items[it];
    if (zone >= 0 && mi.zone != zone) continue;
    g.item_on[it] = mi.crate < 0;
    g.item_t[it] = 0;
  }
  for (int i = 0; i < MAX_BOMBS; ++i) g.bo[i].alive = false;
}

bool pick_reach(Game& g, const Player& p, Vec3 c, float y) {
  const float d = dist2d(p.pos, c);
  // CALAMITA: also from 3 meters, if nothing gets in the way.
  if (d > PICK_DIST && !(has_card(p, CA_CALAMITA) && d <= MAGNET_DIST &&
                         !level_blocked(&g.L, player_chest(p), v3(c.x, y + 0.5f, c.z)))) return false;
  return fabsf(p.pos.y - y) <= 0.8f;
}

void items_update(Game& g) {
  for (int it = 0; it < g.L.nitems; ++it) {
    if (!g.item_on[it]) continue;
    g.item_t[it]++;
    const MapItem& mi = g.L.items[it];
    const Vec3 c = cell_center(&g.L, mi.cx, mi.cz);
    for (int j = 0; j < MAX_PLAYERS; ++j) {
      Player& p = g.pl[j];
      if (!p.active || !p.alive) continue;
      if (!pick_reach(g, p, c, mi.y)) continue;
      if (mi.kind == IT_TALISMAN) {
        if (p.hp >= p.hp_max) continue;
        g.item_on[it] = false;
        heal_player(g, j, HEAL_TALISMAN);
        burst(g, v3(c.x, mi.y + 0.7f, c.z), 14, PC_GREEN, 3.0f);
        ev_sound(g, SND_PICK_TALISMAN, c);
        plat_log("giocatore %d prende un talismano (vita %d)", j + 1, (int)p.hp);
      } else if (mi.kind == IT_POWER) {
        if (g.item_t[it] < 20) continue;             // first it pops out of the crate
        if (!power_take(g, j, g.item_pw[it])) continue;  // CARICA with special already ready: left for who needs it
        g.item_on[it] = false;
        burst(g, v3(c.x, mi.y + 0.7f, c.z), 14, PC_WHITE, 3.0f);
      } else {
        if (p.bombs >= pl_bombs_cap(p)) continue;     // BOMBAROLO: up to 4
        g.item_on[it] = false;
        p.bombs++;
        ev_sound(g, SND_PICK_BOMB, c);
        plat_log("giocatore %d raccoglie una bomba (ne ha %d)", j + 1, p.bombs);
        burst(g, v3(c.x, mi.y + 0.4f, c.z), 8, PC_GOLD, 2.5f);
        add_float(g, v3(p.pos.x, p.pos.y + PL_H + 1.2f, p.pos.z), 0xFFE14D, 300 + j, p.bombs, '+');
      }
      break;
    }
  }
  drops_update(g);      // 0.6: the power-ups left by the monsters (levels.cpp)
}

void crate_damage(Game& g, int d, float dmg, Vec3 from) {
  DynCell& dc = g.L.dyn[d];
  if (dc.type != C_BREAK || dc.hp <= 0.0f) return;
  dc.hp -= dmg;
  const bool sound = g.crate_hit[d] <= 6;      // rapid-fire hits make a single sound
  g.crate_hit[d] = 10;
  const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
  if (dc.hp > 0.0f) {
    (void)from;
    burst(g, v3(c.x, 0.7f, c.z), 2, dc.capsule ? PC_WHITE : PC_WOOD, 1.5f);
    if (sound) ev_sound(g, dc.capsule ? SND_CAPSULE_HIT : SND_CRATE_HIT, c);
    return;
  }
  dc.hp = 0.0f;
  ev_sound(g, SND_CRATE_BREAK, c);
  if (dc.capsule) {
    explorer_rescue(g, c);
    return;
  }
  burst(g, v3(c.x, 0.5f, c.z), 14, PC_WOOD, 4.0f);
  for (int k = 0; k < 4; ++k) puff(g, v3(c.x, 0.4f, c.z), PK_PUFF, PC_EARTH, rng_vec(g, 1.0f, 1.2f, 0.0f, 1.0f), 1.2f, 26);
  int pw = -1;
  for (int it = 0; it < g.L.nitems; ++it)
    if (g.L.items[it].crate == d) {
      g.item_on[it] = true;
      g.item_t[it] = 0;
      if (g.L.items[it].kind == IT_POWER) {
        pw = power_roll(g);      // VELOCITA' 30%, FURIA 25%, CARICA 25%, INVINCIBILE 20%
        g.item_pw[it] = (uint8_t)pw;
        burst(g, v3(c.x, 0.8f, c.z), 10, PC_GOLD, 3.0f);
      }
    }
  if (pw >= 0) plat_log("cassa rotta (riga %d, colonna %d): bonus %s", dc.cz + 1, dc.cx + 1, PW_LOG[pw]);
  else plat_log("cassa rotta (riga %d, colonna %d)", dc.cz + 1, dc.cx + 1);
}

// Player j takes power-up pw: VELOCITA', FURIA and INVINCIBILE restart from full, CARICA fills
// the special. false if they don't need it (CARICA with the special already ready).
bool power_take(Game& g, int j, int pw) {
  Player& p = g.pl[j];
  if (pw < 0 || pw >= NPOWERS) return false;
  if (pw == PW_CHARGE) {
    const float cost = pl_special_cost(p);
    if (p.charge >= cost) return false;
    p.charge = cost;
  } else {
    p.pw_t[pw] = PW_FRAMES[pw];
  }
  ev_sound(g, PW_SND[pw], p.pos);
  add_float_text(g, v3(p.pos.x, p.pos.y + PL_H + 1.0f, p.pos.z), PW_RGB[pw], PW_NAME[pw]);
  plat_log("giocatore %d prende il bonus %s", j + 1, PW_LOG[pw]);
  return true;
}

// --- shots --------------------------------------------------------------------------

Shot* shot_new(Game& g, int kind, int owner, Vec3 pos, Vec3 vel) {
  for (int i = 0; i < MAX_SHOTS; ++i)
    if (!g.sh[i].alive) {
      Shot& s = g.sh[i];
      memset(&s, 0, sizeof(s));
      s.alive = true;
      s.kind = (uint8_t)kind;
      s.owner = (int8_t)owner;
      s.pos = pos;
      s.vel = vel;
      s.yaw = yaw_of(vel.x, vel.z);
      s.target = -1;
      return &s;
    }
  return 0;
}

void shots_update(Game& g) {
  for (int i = 0; i < MAX_SHOTS; ++i) {
    Shot& s = g.sh[i];
    if (!s.alive) continue;
    s.life++;
    if (g.duel.on) duel_view(g, s.owner);       // (0.15) Contro: it finds the rivals of whoever fired it
    SHOTS[s.kind].update(g, s, i);
  }
}

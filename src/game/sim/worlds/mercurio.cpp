// Mercury (0.10): its monsters (sun lizards, crystals, sparks, iron golems) and their mini-bosses (the sun monitor, the
// prism, the glowing golem). Their rows are in MONS (worlds/registry.cpp), the states they share with their drawings
// in worlds/mercurio.h; what they share with the monsters of the other planets is in monsters.cpp (namespace mon,
// monsters_int.h: beam_len, bounce_move), the tongue that pulls in player.cpp (pull_player), the rocket fist and the
// pools of molten iron in combat.cpp (fist_new, pool_new with POOL_IRON). The design is in docs/PIANO.md (Mercurio).
//
// Every blow of theirs is marked on the ground before it comes, and each one asks something different of the heroes.
// The sun burns no monster: in its flare the lizards run faster, the crystals charge sooner, the prism fans five beams.
// Whoever has been thrown up (a trampoline) has no control until they land: until they have been back on the ground for
// a moment (thrown(), a third of a second) no tongue, beam or tail finds them, no blow is aimed at them and no spark
// stings them, so that the next blow is always one they can see coming.
//  - sun lizard (the runner): it runs in spurts, darting a little to one side and then to the other, and stops a moment
//    between two with its head up, like the real lizards (never for good against an obstacle: blocked, it darts the
//    other way, then straight along the paths). Within 3 m, seen straight, it stops: the short lane of its tongue is
//    marked 0.5 s, then the tongue lashes along it: whoever is in it is hit and pulled 1.2 m towards it (pull_player:
//    never into a crack or a ravine, against a wall or an obstacle, onto a pool; out of the shade in the flare, yes).
//    Step out of the lane, or jump it. One tongue at a time on the same hero. Whoever touches it is hurt a little.
//  - crystal (the shooter): it glides slowly, keeping 7-10 m from its target (backing off from one who comes near,
//    drifting sideways in between), and behind a wall it comes round until its target sees it. It charges and glows,
//    the long lane of its beam marked 0.8 s (in the flare 0.5 s), then the beam along the lane for an instant, as far as
//    the first wall: step out of the lane, or jump it. One beam at a time on the same hero (several crystals never make
//    a grid of beams with no way out: a crystal waits while another one's lane covers its target or has just fired at
//    it).
//  - sparks (the swarm): little electric balls that fly straight and bounce off the walls and the edges of the zone like
//    marbles (bounce_move: always inside the zone, never stuck in a corner), at every bounce towards the nearest hero
//    when the way to them is free (behind a wall or a rock, on as a marble), and out of a pocket along a free way after
//    a few bounces one quickly after the other: never back and forth in it; they sting whoever they touch and bounce off
//    them too, one sting at a time on a hero (as the gnats of Venus). Struck down they leave nothing that hurts (a bomb that
//    strikes ten of them down hurts nobody).
//  - iron golem (the big one): slow and very heavy (the hits barely push it), as wide as the golems of the Moon; at 2-8
//    m, seen straight, its arm drawn back with the lane of its fist marked 0.7 s, then the rocket fist along it and back
//    along the same one (fist_new: whoever stays in the middle is hit twice, whoever leaves the lane never); it waits for
//    it braced. Its lane ends 2.5 m past its target (FIST_BEYOND: hit on its way out, one has almost half a second to
//    leave it before it comes back), so never at a hero with a wall just behind them. Whoever touches it takes half its
//    damage, and it steps back (nobody stays pinned between it and a wall). One fist at a time on the same hero, and a
//    moment between two.
// The mini-bosses are their giant, crowned versions with one move more; they call their reinforcements as those of Mars
// and of Venus do, and each one reaches a hero in a nook too narrow for it (near it for a second and a half without
// being able to touch them: stuck(); the glowing golem also unable to get nearer) with a move of its own: the tail, the
// beams, the fists. Their bodies never shove a hero into a crack or a pool (task_nudge_player, push_burns), nor do their
// blows push anybody into one on the maps of Mercury (push_falls).
//  - sun monitor: the lizard's spurts, bigger; its long tongue (6 m, its lane marked 1 s: whoever it catches is pulled
//    1.8 m); its tail all round itself (EM_TAIL_SPIN: the circle of TAIL_R marked 0.8 s, then the whip: whoever is in it
//    is hit and swept away; jumping, it passes below), at a hero near it or in a nook. Three lizards at half health.
//  - prism: it keeps its distance as the crystals do; three beams in a fan (five in the flare), each along its own lane
//    marked: one stands between two of them, or out of the fan; every third attack a beam that turns slowly across the
//    sector marked in front of it (EM_BEAM_SWEEP: step out of the sector, or jump the beam when it comes). Four sparks
//    round it at 2/3 and at 1/3 of its health.
//  - glowing golem: two rocket fists one after the other (EM_DOUBLE_FIST: the second aimed again, its lane marked
//    again; each with 0.6 of its damage); then it glows red-hot (EM_MOLTEN) and for 4 s, where it stamps, leaves pools
//    of molten iron (POOL_IRON, IRON_POOL_T: 3 s; they burn as the lava): never under a hero (they are born under its
//    body). An iron golem at 2/3 and one at 1/3. Its fists at a hero in a nook only when there is no room for its body
//    by them (room_by), and it steps back after its touch as the iron golems do.
//
// Phases that a drawing follows keep their length in Monster::windup and count down in Monster::state_t (mercurio.h).
// Other fields the monsters of Mercury use:
//  - lizards: strafe the side of the spurt; strafe_t, running, the frames it has been blocked; los, los_t whether they
//    see their target straight; el_yaw, el_len the lane of the tongue, el_run how far the tongue went, hitmask whom it
//    caught;
//  - crystals: strafe the side they drift to; el_yaw, el_len the lane of the beam; the prism's el_run the beams of its
//    fan, el_swarm its attacks since its last turning beam, strafe the way that beam turns;
//  - sparks: cdx, cdz the direction of their flight; strafe_t the frames since their last bounce; state_t the bounces
//    one quickly after the other, strafe the side of their next turn out of a pocket; hitmask the hero of their last sting;
//  - golems: el_yaw, el_len the lane of the fist; cdx, cdz the way of their step back (GOLEM_BACK); the glowing golem's
//    el_run the fists thrown (EM_DOUBLE_FIST) or the metres walked since its last pool (EM_MOLTEN);
//  - the mini-bosses: strafe_t, walking, the frames near their target without being able to touch it (stuck).
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"
#include "platform/plat.h"

namespace mercurio {

using namespace mon;

namespace {

// --- what the monsters of Mercury share ---------------------------------------------------------------------

// A blow along the ground (the tongue, the beam, the tail) finds whoever has their feet at most this high: jumping, it
// passes below.
const float GROUND_TOP = 0.4f;
// The tongue and the beam start this high (what stops them: beam_len).
const float TONGUE_Y = 0.35f;
const int EL_SWARM_CAP = 8;          // the prism's sparks: only with fewer monsters than this (and its sparks) around

bool in_play(const Game& g, int j) { return g.pl[j].active && g.pl[j].alive; }
float slow_of(const Monster& m) { return m.elite ? elite_slow(m) : (m.slow_t > 0 ? m.slow_k : 1.0f); }
// Thrown up and not yet able to get out of the way: in the air without control (Player::tramp_t > 0) or back on the
// ground for less than 20 frames (tramp_t < 0, counting up to 0).
bool thrown(const Player& p) { return p.tramp_t != 0; }
// A hero a blow can be aimed at: in play and not thrown up.
bool aimable(const Game& g, int j) { return j >= 0 && in_play(g, j) && !thrown(g.pl[j]); }

// Is p (a hero's feet) in the lane from `from` towards yaw, len long and 2 * half wide (their body touching it)?
bool in_lane(Vec3 from, float yaw, float len, float half, Vec3 p) {
  const Vec3 d = dir_yaw(yaw);
  const float vx = p.x - from.x, vz = p.z - from.z;
  const float along = vx * d.x + vz * d.z, across = vx * d.z - vz * d.x;
  return along >= -PL_R && along <= len + PL_R && fabsf(across) <= half + PL_R;
}

// A blow along a lane (the tongue, the beam): whoever has their feet on the ground in it (not who jumps over it, nor who
// was thrown up and could not get out of it) and is not in `skip` takes dmg, once, pushed along the lane by knock. The
// bits of whom it hit.
uint8_t lane_hit(Game& g, Vec3 from, float yaw, float len, float half, float dmg, float knock, uint8_t skip = 0) {
  const Vec3 d = dir_yaw(yaw);
  uint8_t hit = 0;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (((skip >> j) & 1u) || !aimable(g, j) || p.pos.y > from.y + GROUND_TOP || !in_lane(from, yaw, len, half, p.pos)) continue;
    if (!hurt_player(g, j, dmg, p.pos - d, 0.0f)) continue;
    if (knock > 0.0f) push_player(g, j, d.x * knock, d.z * knock, 0);
    hit |= (uint8_t)(1u << j);
  }
  return hit;
}

// Whether it sees its target straight from the height `eye` (Monster::los), looked at again every 6 frames
// (Monster::los_t); no target, nothing seen.
void look(Game& g, Monster& m, float eye) {
  if (m.target < 0) {
    m.los = false;
    return;
  }
  if (--m.los_t > 0) return;
  m.los_t = 6;
  m.los = !level_blocked(&g.L, m.pos + v3(0, eye, 0), player_chest(g.pl[m.target]));
}

// Does hero j see it? The straight line from the hero's chest to the middle of its body (the one the automatic players
// shoot along) is free.
bool seen_by(const Game& g, const Monster& m, int j) { return j >= 0 && !level_blocked(&g.L, player_chest(g.pl[j]), monster_center(m)); }

// Is p (a hero's feet) where a blow is marked on the ground already: in a lane (MK_LANE: a tongue, a beam, a fist) or in
// the sector of the prism's turning beam (MK_SWEEP), their body touching it? Then no other lane blow is aimed at them: one
// at a time on the same hero, whoever throws it (several crystals, lizards or golems never make a grid with no way out).
bool marked_at(const Game& g, Vec3 p) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& mk = g.mk[i];
    if (!mk.alive) continue;
    if (mk.kind == MK_LANE && in_lane(mk.pos, mk.yaw, mk.len, mk.r, p)) return true;
    if (mk.kind == MK_SWEEP) {
      const float dx = p.x - mk.pos.x, dz = p.z - mk.pos.z, dl = sqrtf(dx * dx + dz * dz);
      if (dl <= mk.r + PL_R && (dl < 0.3f || fabsf(d_wrap_pi(yaw_of(dx, dz) - mk.yaw)) <= marker_sweep_half(mk) + PL_R / dl)) return true;
    }
  }
  return false;
}

// The lane marked on the ground from `from` towards yaw: it fills in `wind` frames and stays `stay` more.
Marker* lane_mark(Game& g, Vec3 from, float yaw, float len, float half, int wind, int stay) {
  Marker* mk = marker_new(g, MK_LANE, v3(from.x, from.y, from.z), half, wind + stay);
  if (mk) {
    mk->yaw = yaw;
    mk->len = len;
    mk->fire_at = wind;
  }
  return mk;
}

// The yaw from the monster to p.
float yaw_to(const Monster& m, Vec3 p) { return yaw_of(p.x - m.pos.x, p.z - m.pos.z); }

// A phase of `t` frames that the drawing follows (Monster::windup, counting down in Monster::state_t).
void phase(Monster& m, int state, int t) {
  m.state = state;
  m.windup = m.state_t = t > 0 ? t : 1;
}

// Near its target for a while without being able to touch it (Monster::strafe_t counts the frames, walking): a hero in a
// nook too narrow for a mini-boss on foot. Checked twice a second, after a second and a half.
bool stuck(Monster& m, float d) {
  m.strafe_t = m.target >= 0 && d < 4.0f && d > monster_r(m) + PL_R + 0.12f ? m.strafe_t + 1 : 0;   // (0.12: touch_damage's reach)
  return m.strafe_t >= 90 && m.strafe_t % 30 == 0;
}

// Its touch: whoever it touches (not who was thrown up) takes dmg, pushed away by knock; then cd frames of pause
// (Monster::cd, shared with its moves: they come first). Whom it touched (-1: nobody).
int touch(Game& g, Monster& m, float dmg, float knock, int cd) {
  if (m.cd > 0) return -1;
  const float top = MONS[m.type].flying ? m.fly + 0.5f : 0.8f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!aimable(g, j) || p.pos.y > top || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.12f) continue;
    hurt_player(g, j, dmg, m.pos, knock);
    m.cd = cd;
    return j;
  }
  return -1;
}

// The hero nearest to p that a blow can be aimed at (in the current zone), -1 none.
int nearest_hero(const Game& g, Vec3 p) {
  int best = -1;
  float bd = 1e30f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!aimable(g, j) || level_zone_at(&g.L, g.pl[j].pos.x, g.pl[j].pos.z) != g.zone) continue;
    const float d = dist2d(g.pl[j].pos, p);
    if (d < bd) {
      bd = d;
      best = j;
    }
  }
  return best;
}

// --- sun lizard and sun monitor -----------------------------------------------------------------------------

// Lizard: spurts of SPURT_MIN frames (plus up to SPURT_RAND), still PAUSE_MIN (plus up to PAUSE_RAND) between two; each
// spurt darts DART_A radians to one side of its way and the next to the other (straight within DART_NEAR of its target);
// blocked BLOCK_T frames in a spurt (it hardly moved), the other side, then straight along the paths. In the flare of
// the sun FLARE_K times as fast, and its pauses FLARE_PAUSE as long. Within LIZARD_REACH of its target, seen straight,
// the tongue (TONGUE_* in mercurio.h), then LIZARD_REST_T still and LIZARD_CD before the next. Whoever touches it takes
// TOUCH_K of its damage.
const int SPURT_MIN = 22, SPURT_RAND = 18, PAUSE_MIN = 10, PAUSE_RAND = 16, BLOCK_T = 10;
const float DART_A = 0.45f, DART_NEAR = 4.5f, DART_LOOK = 1.2f, FLARE_K = 1.3f, FLARE_PAUSE = 0.6f;
const float LIZARD_REACH = 3.0f, TOUCH_K = 0.4f, LIZARD_KNOCK = 3.0f;
const int LIZARD_REST_T = 24, LIZARD_CD = 90;
const int PULL_T = (int)(PULL_DIST / PULL_V * 60.0f + 0.5f), LONG_PULL_T = (int)(LONG_PULL / PULL_V * 60.0f + 0.5f);
// The sun monitor: its long tongue within LONG_FROM of its target (LONG_* in mercurio.h), MONITOR_CD after it; its tail
// (TAIL_* in mercurio.h) at a hero within TAIL_NEAR of it, every TAIL_EVERY frames (or at once at a hero in a nook within
// its reach): TAIL_K of its damage, swept away by TAIL_KNOCK.
const float LONG_FROM = 5.6f, TAIL_NEAR = 2.3f, TAIL_K = 1.0f, TAIL_KNOCK = 10.0f;
const int MONITOR_CD = 90, TAIL_EVERY = 240;

// Is a blow already marked over hero j (marked_at), or is another lizard (or the sun monitor) aiming its tongue at them or
// pulling them? Then a lizard waits: the tongues at one hero come one at a time, each one with its lane to get out of.
bool tongue_at(const Game& g, const Monster& m, int j) {
  if (marked_at(g, g.pl[j].pos)) return true;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o == &m || !o.alive || o.type != MO_LUCERTOLA) continue;
    if ((o.state == LIZARD_AIM && o.target == j) || (o.state == LIZARD_PULL && ((o.hitmask >> j) & 1u))) return true;
  }
  return false;
}

// The tongue aimed at its target, d away (len at most, half wide, marked `wind` frames): its lane as far as the walls let
// it; false (nothing) if a wall stops it before the hero.
bool tongue_aim(Game& g, Monster& m, float d, float len, float half, int wind) {
  const Vec3 t = g.pl[m.target].pos;
  const float yaw = yaw_to(m, t), free = beam_len(g, m.pos, yaw, len, TONGUE_Y);
  if (free < d - PL_R) return false;
  m.el_yaw = yaw;
  m.el_len = free;
  m.el_run = 0.0f;
  m.hitmask = 0;
  lane_mark(g, m.pos, yaw, free, half, wind, 4);
  phase(m, LIZARD_AIM, wind);
  m.vx = m.vz = 0.0f;
  m.sq_v += 2.0f;
  return true;
}

// The tongue lashes along its lane: whoever is in it is hit (Monster::hitmask: to be pulled); el_run how far it went (to
// the nearest it caught, or to the end of its lane).
void tongue_lash(Game& g, Monster& m, float half) {
  m.hitmask = lane_hit(g, m.pos, m.el_yaw, m.el_len, half, m.dmg, 0.0f);
  m.el_run = m.el_len;
  for (int j = 0; j < MAX_PLAYERS; ++j)
    if ((m.hitmask >> j) & 1u) m.el_run = fminf(m.el_run, dist2d(g.pl[j].pos, m.pos));
  const Vec3 d = dir_yaw(m.el_yaw);
  puff(g, m.pos + d * m.el_run + v3(0, 0.5f, 0), PK_PUFF, PC_CRATER, v3(0, 0.6f, 0), m.elite ? 0.6f : 0.4f, 12);
  ev_sound(g, SND_LIZARD_TONGUE, m.pos);
  m.sq_v -= 2.0f;
}

// Those the tongue caught are pulled towards the monster (never nearer than its body: pull_player); how far the tongue
// still reaches out (the drawing: to the nearest).
void tongue_pull(Game& g, Monster& m) {
  const float stop = monster_r(m) + PL_R + 0.25f;
  float reach = 0.0f;
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    if (!((m.hitmask >> j) & 1u)) continue;
    if (!in_play(g, j)) {
      m.hitmask &= (uint8_t)~(1u << j);
      continue;
    }
    pull_player(g, j, m.pos, PULL_V, stop);
    const float d = dist2d(g.pl[j].pos, m.pos);
    reach = reach > 0.0f ? fminf(reach, d) : d;
  }
  if (reach > 0.0f) m.el_run = reach;
}

// One step of a tongue, while there is one (false: it is running). The lane filling (its mouth opening), the lash and
// the pull (pull_t frames), a moment still.
bool tongue_step(Game& g, Monster& m, float half, int pull_t) {
  switch (m.state) {
    case LIZARD_AIM:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 10.0f);
      if (--m.state_t > 0) return true;
      m.yaw = m.el_yaw;
      tongue_lash(g, m, half);
      phase(m, LIZARD_PULL, pull_t);
      return true;
    case LIZARD_PULL:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      tongue_pull(g, m);
      if (--m.state_t > 0) return true;
      m.hitmask = 0;
      phase(m, LIZARD_REST, LIZARD_REST_T);
      return true;
    case LIZARD_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (m.target >= 0) face_to(m, g.pl[m.target].pos, 6.0f);
      if (--m.state_t > 0) return true;
      m.state = LIZARD_RUN;
      m.windup = m.state_t = 0;
      return true;
    default:
      return false;
  }
}

// The dart of a spurt: the way it wants to go (dvx, dvz) turned DART_A towards the side of this spurt (Monster::strafe),
// never towards a wall, a rock or a hole (the other side, or straight).
void dart(Game& g, Monster& m, float* dvx, float* dvz) {
  const float l = sqrtf(*dvx * *dvx + *dvz * *dvz);
  if (l < 1e-3f) return;
  const float c = d_cos(DART_A), s = d_sin(DART_A), r = monster_r(m);
  for (int t = 0; t < 2; ++t) {
    const float a = m.strafe >= 0.0f ? s : -s;
    const float x = *dvx * c + *dvz * a, z = *dvz * c - *dvx * a;
    const Vec3 to = v3(m.pos.x + x / l * DART_LOOK, 0.0f, m.pos.z + z / l * DART_LOOK);
    if (walk_clear(g, m.pos, to, r, false) && !level_pit_near(&g.L, to.x, to.z, r + 0.15f)) {
      *dvx = x;
      *dvz = z;
      return;
    }
    m.strafe = -m.strafe;
  }
}

// One step of the run in spurts (LIZARD_RUN, LIZARD_PAUSE; also the sun monitor's, on its own paths): towards `to` at
// spd while a spurt lasts, still while a pause lasts, near: within `near` of it it does not press on.
void spurts(Game& g, Monster& m, int k, Vec3 to, float spd, float near) {
  const bool flare = sun_on(g);
  if (m.state == LIZARD_PAUSE) {
    move(g, m, 0.0f, 0.0f, 0.35f, false);
    if (m.target >= 0) face_to(m, g.pl[m.target].pos, 5.0f);
    if (--m.state_t > 0) return;
    const int run = SPURT_MIN + (int)(rng_next(g) % (uint32_t)SPURT_RAND);
    phase(m, LIZARD_RUN, m.elite ? run + run / 2 : run);
    m.strafe = -m.strafe;                          // the next spurt darts to the other side
    m.strafe_t = m.elite ? m.strafe_t : 0;
    return;
  }
  if (m.state != LIZARD_RUN || m.windup <= 0) {   // (just out of the ground, after a move, forced)
    m.state = LIZARD_RUN;
    m.windup = m.state_t = SPURT_MIN;
  }
  float dvx = 0.0f, dvz = 0.0f;
  const float d = dist2d(to, m.pos);
  if (d > near) {
    if (m.elite) elite_steer(g, m, to, spd, &dvx, &dvz);
    else steer(g, m, to, spd, &dvx, &dvz);
    if (!m.elite && d > DART_NEAR && m.strafe_t < BLOCK_T) dart(g, m, &dvx, &dvz);
  }
  const float moved = move(g, m, dvx, dvz, 0.35f, true);
  // Blocked (it hardly moved while it wanted to): first the other side, then straight along the paths.
  if (!m.elite) {
    const bool want = dvx * dvx + dvz * dvz > 0.01f;
    if (want && moved < spd * DT * 0.3f) {
      if (++m.strafe_t == BLOCK_T / 2) m.strafe = -m.strafe;
    } else if (moved > spd * DT * 0.6f && m.strafe_t > 0 && m.strafe_t < BLOCK_T) {
      m.strafe_t = 0;
    }
  }
  if (((g.tick + (unsigned)k) & 7u) == 0u && moved > 1e-3f) ev_sound(g, SND_LIZARD_RUN, m.pos);
  if (--m.state_t > 0) return;
  const int pause = PAUSE_MIN + (int)(rng_next(g) % (uint32_t)PAUSE_RAND);
  phase(m, LIZARD_PAUSE, flare ? (int)((float)pause * FLARE_PAUSE) : (m.elite ? pause + pause / 2 : pause));
}

// --- crystal and prism ------------------------------------------------------------------------------------------

// Crystal: it keeps CRYSTAL_BAND from its target (nearer when farther than its far end, backing off from a hero nearer
// than `near`, drifting sideways at SIDE_K of its speed in between, round its target when it does not see it); within
// CRYSTAL_RANGE, seen straight, with no other blow marked over that hero, it charges (CRYSTAL_*_T in mercurio.h), then
// the beam: its damage, pushed BEAM_KNOCK along the lane; CRYSTAL_DIM_T still, CRYSTAL_CD before the next. Its lane
// stays on the ground BEAM_SHOW_T frames after the beam: the next beam at that hero comes after it. Whoever touches it
// takes CRYSTAL_TOUCH_K of its damage.
struct Band { float min, max, near; };
const Band CRYSTAL_BAND = { 7.0f, 10.0f, 5.0f };
const float SIDE_K = 0.45f, CRYSTAL_RANGE = 10.0f, BEAM_KNOCK = 3.0f, CRYSTAL_TOUCH_K = 0.5f;
const int CRYSTAL_DIM_T = 30, CRYSTAL_CD = 150;
// The prism: it keeps PRISM_BAND (a little nearer than the crystals: with 7-10 m the automatic players took 41-43 s to
// beat it, 1 and 2 of them); its fan within PRISM_RANGE (FAN_WIND, PRISM_FAN_A in mercurio.h), PRISM_CD after it; every
// SWEEP_EVERY attacks the turning beam at a target within its reach (SWEEP_* in mercurio.h), also at once at a hero in a
// nook it sees.
const Band PRISM_BAND = { 6.0f, 9.0f, 4.0f };
const float PRISM_RANGE = 10.0f;
const int PRISM_CD = 110, SWEEP_EVERY = 3;

// Is a beam coming at hero j (a blow marked over them, or another crystal charging at them)? Then a crystal waits: one
// beam at a time on the same hero.
bool beam_busy(const Game& g, const Monster& self, int j) {
  if (marked_at(g, g.pl[j].pos)) return true;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (o.alive && &o != &self && o.type == MO_CRISTALLO && o.state == CRYSTAL_CHARGE && o.target == j) return true;
  }
  return false;
}

// The light of a beam along its lane (the beam itself is drawn by the view: these are the sparkles where it ends).
void beam_flash(Game& g, Vec3 from, float yaw, float len) {
  const Vec3 d = dir_yaw(yaw), end = from + d * len + v3(0, BEAM_Y, 0);
  for (int s = 0; s < 4; ++s) {
    const float a = yaw + 1.57f * (float)s;
    puff(g, end, PK_SPARK, PC_CRYSTAL, v3(d_sin(a) * 1.2f, 1.0f, d_cos(a) * 1.2f), 0.45f, 14);
  }
}

// Round its target, at distance d from it, on its side (Monster::strafe: which way), at k of spd, pulled towards the
// middle of its band: the way (dvx, dvz); false (nothing) if something is in that way, and the other side next time.
bool circle(Game& g, Monster& m, const Band& b, float dx, float dz, float d, float spd, float k, float* dvx, float* dvz) {
  const float s = m.strafe >= 0.0f ? 1.0f : -1.0f, ux = -dz / d * s, uz = dx / d * s;
  const float in = clampf((0.5f * (b.min + b.max) - d) * 0.3f, -0.4f, 0.4f);
  const float wx = ux + dx / d * in, wz = uz + dz / d * in, wl = sqrtf(wx * wx + wz * wz);
  const Vec3 ahead = v3(m.pos.x + wx / wl * (monster_r(m) + 0.8f), 0.0f, m.pos.z + wz / wl * (monster_r(m) + 0.8f));
  if (level_zone_at(&g.L, ahead.x, ahead.z) != g.zone || !walk_clear(g, m.pos, ahead, monster_r(m), false) ||
      level_pit_near(&g.L, ahead.x, ahead.z, monster_r(m))) {
    m.strafe = -s;
    return false;
  }
  *dvx = wx / wl * spd * k;
  *dvz = wz / wl * spd * k;
  return true;
}

// Keeping its distance on the ground from t (d away): nearer when too far; round its target when its target cannot see it
// (a wall between them: it goes round until it is seen, so that it can shoot and be shot; with both ways closed, nearer
// along the paths; the prism along its own paths, to the place near its target from where it sees it best), however near
// it is; seen, backing off from a hero too near, drifting slowly round it in between.
void keep_away(Game& g, Monster& m, const Band& b, Vec3 t, float d, float spd) {
  float dvx = 0.0f, dvz = 0.0f;
  const bool tgt = m.target >= 0, seen = tgt && m.los && seen_by(g, m, m.target);
  const float dx = m.pos.x - t.x, dz = m.pos.z - t.z;
  if (!tgt || d > b.max || d < 1e-3f ||
      (!seen && (m.elite || (!circle(g, m, b, dx, dz, d, spd, 1.0f, &dvx, &dvz) && !circle(g, m, b, dx, dz, d, spd, 1.0f, &dvx, &dvz))))) {
    if (m.elite) elite_steer(g, m, t, spd, &dvx, &dvz);
    else steer(g, m, t, spd, &dvx, &dvz);
  } else if (seen && d < b.near) {
    const float keep = 0.5f * (b.min + b.max);     // towards the middle of its band, on its side
    if (m.elite) elite_steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), spd, &dvx, &dvz);
    else steer(g, m, v3(t.x + dx / d * keep, 0.0f, t.z + dz / d * keep), spd, &dvx, &dvz);
  } else if (seen) {
    circle(g, m, b, dx, dz, d, spd, SIDE_K, &dvx, &dvz);   // (in its band: a slow drift)
  }
  move(g, m, dvx, dvz, 0.12f, !tgt);
  if (tgt) face_to(m, t, 3.0f);
}

// The glow of a crystal charging: sparkles rising from its tip.
void charge_glow(Game& g, const Monster& m) {
  if ((m.state_t % (m.elite ? 4 : 6)) == 0)
    puff(g, m.pos + v3(0, monster_h(m) * 0.85f, 0), PK_SPARK, PC_CRYSTAL, v3(0.3f * d_sin((float)m.state_t), 0.8f, 0.3f * d_cos((float)m.state_t)),
         m.elite ? 0.5f : 0.3f, 14);
}

// The yaw of the beam w of a fan of n round el_yaw.
float fan_yaw(const Monster& m, int w, int n) { return m.el_yaw + PRISM_FAN_A * (float)(w - n / 2); }

// --- spark ---------------------------------------------------------------------------------------------------

// Spark: it stings whoever it touches (feet lower than its middle + 0.5) with its damage and SPARK_KNOCK, then
// SPARK_CD frames before it can sting again, and bounces off them. Flying RETARGET_T frames without a bounce (an open
// zone), it turns towards the nearest hero with a crackle, as at a bounce. It turns towards them only if its body has a
// free way to them for AIM_FREE metres (or as far as they are), looked at every AIM_STEP. Bouncing QUICK_N times in a
// row each less than QUICK_T frames after the last one (between a rock and a cliff, straight up and down; between a
// corner and a rock in front of it), it turns towards a free way (spark_out; Monster::state_t counts them). One sting at a
// time on a hero, as the gnats of Venus: for STING_GAP frames after a sting no other spark stings them (it flies on
// through them), at most three stings a second however many there are (the review: three in one frame, 48 in a second).
const float SPARK_KNOCK = 2.0f, AIM_FREE = 2.5f, AIM_STEP = 0.25f;
const int SPARK_CD = 45, RETARGET_T = 120, QUICK_T = 24, QUICK_N = 3, STING_GAP = 20;

// Has another spark stung hero j less than STING_GAP frames ago (its pause after that sting, Monster::cd, still longer
// than SPARK_CD - STING_GAP; Monster::hitmask: whom it stung)?
bool stung_lately(const Game& g, const Monster& m, int j) {
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (&o != &m && o.alive && o.type == MO_SCINTILLA && ((o.hitmask >> j) & 1u) && o.cd > SPARK_CD - STING_GAP) return true;
  }
  return false;
}

// Is the way (ux, uz) (a unit vector) free for the body of spark m for `run` metres, looked at every AIM_STEP, inside its
// zone?
bool way_free(const Game& g, const Monster& m, float ux, float uz, float run) {
  const float r = monster_r(m);
  const ZoneDef& zd = g.L.zones[g.zone];
  for (int s = 1; (float)s * AIM_STEP <= run; ++s) {
    const float x = m.pos.x + ux * ((float)s * AIM_STEP), z = m.pos.z + uz * ((float)s * AIM_STEP);
    if (x - r < zd.wx0 || x + r > zd.wx1 || z - r < zd.wz0 || z + r > zd.wz1 || !level_body_ok(&g.L, x, z, 0.0f, r, PL_STEP, BODY_FLY)) return false;
  }
  return true;
}

// Out of a pocket: its way turned a quarter of a turn to one side or the other, else an eighth, three eighths or half a
// turn: the first that is free for a metre and a half (else as it was). Between a corner and a rock in front of it, the
// way out is often only along one of the walls.
void spark_out(const Game& g, Monster& m) {
  const float side = (m.strafe >= 0.0f) ? 1.0f : -1.0f, h = 0.70710678f;
  static const float TURN[7][2] = { { 0.0f, 1.0f }, { 0.0f, -1.0f }, { h, h }, { h, -h }, { -h, h }, { -h, -h }, { -1.0f, 0.0f } };   // (cos, sin)
  for (int t = 0; t < 7; ++t) {
    const float c = TURN[t][0], s = TURN[t][1] * side;
    const float ux = m.cdx * c - m.cdz * s, uz = m.cdx * s + m.cdz * c;
    if (!way_free(g, m, ux, uz, 1.5f)) continue;
    m.cdx = ux;
    m.cdz = uz;
    m.strafe = -m.strafe;                          // (the other side next time)
    return;
  }
}

// Turned towards the nearest hero (as it is now), from where it is, if the way is free for its body (AIM_FREE above):
// a hero behind a wall, a rock or round a corner, it keeps the way it bounced, as a marble. Aiming at them it would go
// back into the wall it has just hit, or into the pocket it has just come out of, and bounce there for ever (a spark
// between a coil, a rock and a cliff of Le Rupi did).
void spark_aim(const Game& g, Monster& m) {
  const int j = nearest_hero(g, m.pos);
  if (j < 0) return;
  const float dx = g.pl[j].pos.x - m.pos.x, dz = g.pl[j].pos.z - m.pos.z, l = sqrtf(dx * dx + dz * dz);
  if (l < 0.1f || !way_free(g, m, dx / l, dz / l, fminf(l, AIM_FREE))) return;
  m.cdx = dx / l;
  m.cdz = dz / l;
}

// --- iron golem and glowing golem -------------------------------------------------------------------------------

// Iron golem: the fist at a target FIST_MIN to FIST_MAX metres away (seen straight, nothing in the way short of it),
// GOLEM_REST_T still after it, GOLEM_CD before the next; whoever touches it takes GOLEM_TOUCH_K of its damage, pushed
// GOLEM_KNOCK, then GOLEM_TOUCH_CD frames before its next touch or fist (the same for the glowing golem).
const float FIST_MIN = 2.0f, FIST_MAX = 8.0f, GOLEM_TOUCH_K = 0.5f, GOLEM_KNOCK = 5.0f;
const int GOLEM_REST_T = 30, GOLEM_CD = 220, GOLEM_TOUCH_CD = 120;
// The glowing golem: the second fist FIST2_GAP frames after the first one is back; its molten walk (MOLTEN_* in
// mercurio.h) right after the two fists, or on its own every MOLTEN_EVERY frames at a hero too near for the fists;
// GLOW_CD after it. Heavy, it walks on into a hero it reaches (GOLEM_PRESS into their body): it shoves them (never into
// a crack or a pool: separate, task_nudge_player).
const int FIST2_GAP = 12, MOLTEN_EVERY = 480, GLOW_CD = 120;
const float GOLEM_PRESS = 0.15f;
// Both: a fist only if its lane can go on FIST_BEYOND past its target (mercurio.h: with a wall just behind them, the fist
// coming back would hit them again at once, before they could leave the lane: on Le Cavita' a hero against the wall took
// two blows in 7 frames), except at a hero in a nook. After their touch a step back (GOLEM_BACK) of BACK_T frames at
// BACK_K of their speed, away from whoever they touched, then still BACK_WAIT frames, until the pause of their touch is
// over (their next blow most likely their fist, marked): a hero against a wall, in a corner or by the drill they escort
// is never pinned there by a golem that touches them again and again (on Le Cavita' the glowing golem kept a hero in a
// corner of its plain).
const float BACK_K = 1.0f;
const int BACK_T = 30, BACK_WAIT = 90;
// The glowing golem's fists hit with ELITE_FIST_K of its damage (two fists, each of them out and back: whoever stays in
// their lanes could take four; with the whole of it, the lightest hero alone fell to one of them out and back).
const float ELITE_FIST_K = 0.6f;

// Is another golem's fist coming at hero j (a blow marked over them: its lane stays as long as the fist flies, or another
// golem aiming at them, or one whose fist has just come back from them: GOLEM_REST)? Then a golem waits: one fist at a
// time on the same hero, and a moment between two.
bool fist_at(const Game& g, const Monster& self, int j) {
  if (marked_at(g, g.pl[j].pos)) return true;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& o = g.mo[k];
    if (o.alive && &o != &self && o.type == MO_GOLEM_FERRO && (o.state == GOLEM_AIM || o.state == GOLEM_FIST || o.state == GOLEM_REST) &&
        o.target == j)
      return true;
  }
  return false;
}

// Where the fist starts from: the front of the golem, at FIST_Y.
Vec3 fist_from(const Monster& m) { return m.pos + dir_yaw(m.el_yaw) * (monster_r(m) * 0.5f) + v3(0, FIST_Y, 0); }

// The lane of a fist marked towards yaw, to FIST_BEYOND past its target d away (at a hero in a nook, nook: as long as it
// can be; always as far as the walls let it), `wind` frames, staying while the fist flies.
void fist_aim(Game& g, Monster& m, float yaw, int wind, float d, bool nook) {
  m.el_yaw = m.yaw = yaw;
  m.el_len = fist_reach(g, m.pos + v3(0, FIST_Y, 0), yaw, nook ? FIST_LEN : fminf(d + FIST_BEYOND, FIST_LEN));
  lane_mark(g, m.pos, yaw, m.el_len, FIST_HALF, wind, (int)(2.0f * m.el_len / FIST_V * 60.0f) + 8);
  phase(m, GOLEM_AIM, wind);
  m.vx = m.vz = 0.0f;
}

// The fist from the golem's arm along the lane already marked (Monster::el_yaw, el_len): its front reaches the end of the
// lane; the golem waits for it, braced, as long as it takes to go and come back.
void fist_throw(Game& g, Monster& m) {
  const float len = fmaxf(0.1f, m.el_len - monster_r(m) * 0.5f - 0.35f);
  fist_new(g, -1, fist_from(m), m.el_yaw, len, FIST_V, m.elite ? m.dmg * ELITE_FIST_K : m.dmg);
  m.sq_v -= 3.0f;
  add_shake(g, m.elite ? 0.12f : 0.06f);
  phase(m, GOLEM_FIST, (int)(2.0f * len / FIST_V * 60.0f) + 4);
}

// Can a fist reach the target d away along its way (no wall short of them)?
// Can a fist reach the target d away along its way and fly on FIST_BEYOND past them (as far as its lane goes)? In a nook
// (nook) reaching them is enough.
bool fist_way(const Game& g, const Monster& m, Vec3 t, float d, bool nook) {
  const float reach = fist_reach(g, m.pos + v3(0, FIST_Y, 0), yaw_to(m, t), FIST_LEN);
  return reach >= (nook ? d - PL_R : d + FIST_BEYOND);
}

// Is there room for its body by p (a hero's feet), where it could touch them: one of eight places round p, in the zone?
bool room_by(const Game& g, const Monster& m, Vec3 p) {
  const float r = monster_r(m), at = r + PL_R + 0.05f;
  for (int k = 0; k < 8; ++k) {
    const Vec3 q = p + dir_yaw(D_TWO_PI * (float)k / 8.0f) * at;
    if (level_zone_at(&g.L, q.x, q.z) == g.zone && level_body_ok(&g.L, q.x, q.z, 0.0f, r, PL_STEP, body_of(m))) return true;
  }
  return false;
}

// A step back after its touch, away from hero j (Monster::cdx, cdz: the way it goes).
void back_off(const Game& g, Monster& m, int j) {
  const float dx = m.pos.x - g.pl[j].pos.x, dz = m.pos.z - g.pl[j].pos.z, l = sqrtf(dx * dx + dz * dz);
  m.cdx = l > 1e-3f ? dx / l : -d_sin(m.yaw);
  m.cdz = l > 1e-3f ? dz / l : -d_cos(m.yaw);
  phase(m, GOLEM_BACK, BACK_T + BACK_WAIT);
}

// One step of the step back, while there is one (false: it walks); how far it went (the glowing golem's pools count it).
bool step_back(Game& g, Monster& m, float spd, float* moved) {
  if (m.state != GOLEM_BACK) return false;
  const float k = m.windup - m.state_t < BACK_T ? spd * BACK_K : 0.0f;   // (back, then still)
  *moved = move(g, m, m.cdx * k, m.cdz * k, 0.2f, false);
  if (m.target >= 0) face_to(m, g.pl[m.target].pos, 3.0f);
  if (--m.state_t <= 0) {
    m.state = GOLEM_WALK;
    m.windup = m.state_t = 0;
  }
  return true;
}

// One step of a fist, while there is one (false: it walks): the arm drawn back with the lane filling, the fist out and
// back, a moment still.
bool fist_step(Game& g, Monster& m) {
  switch (m.state) {
    case GOLEM_AIM:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      face_yaw(m, m.el_yaw, 6.0f);
      if (--m.state_t > 0) return true;
      m.yaw = m.el_yaw;
      fist_throw(g, m);
      return true;
    case GOLEM_FIST:
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if (--m.state_t > 0) return true;
      phase(m, GOLEM_REST, m.elite && m.el_act == EM_DOUBLE_FIST && m.el_run < 2.0f ? FIST2_GAP : GOLEM_REST_T);
      return true;
    case GOLEM_REST:
      move(g, m, 0.0f, 0.0f, 0.3f, false);
      if (--m.state_t > 0) return true;
      m.state = GOLEM_WALK;
      m.windup = m.state_t = 0;
      return true;
    default:
      return false;
  }
}

// Heavy steps: the sound, every 36 frames while it walks.
void steps(Game& g, const Monster& m, int k) {
  if ((g.tick + (unsigned)k * 7u) % 36u == 0u && (m.vx * m.vx + m.vz * m.vz) > 0.01f) ev_sound(g, SND_IRON_STEP, m.pos);
}

}  // namespace

float sweep_yaw(const Monster& m) {
  const float s = m.strafe >= 0.0f ? 1.0f : -1.0f;
  if (m.state != CRYSTAL_SWEEP || m.windup <= 0) return m.el_yaw - s * SWEEP_HALF;
  const float u = clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f);
  return m.el_yaw + s * SWEEP_HALF * (2.0f * u - 1.0f);
}

// --- monsters ---------------------------------------------------------------------------------------

void lizard(Game& g, Monster& m, int k) {
  if (m.state != LIZARD_AIM && m.state != LIZARD_PULL) pick_target(g, m, k);   // (in its lash it keeps its aim)
  look(g, m, TONGUE_Y);
  if (tongue_step(g, m, TONGUE_HALF, PULL_T)) return;
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  // The tongue first (its touch would put it off: they share Monster::cd), otherwise the run and its touch.
  if (m.target >= 0 && m.cd == 0 && d <= LIZARD_REACH && m.los && aimable(g, m.target) && !tongue_at(g, m, m.target) &&
      tongue_aim(g, m, d, TONGUE_LEN, TONGUE_HALF, LIZARD_AIM_T)) {
    m.cd = (int)((float)LIZARD_CD / shoot_scale(g)) + LIZARD_AIM_T + PULL_T + LIZARD_REST_T;
    return;
  }
  spurts(g, m, k, to, m.speed * slow_of(m) * (sun_on(g) ? FLARE_K : 1.0f), monster_r(m) + PL_R);
  if (m.state == LIZARD_RUN) touch(g, m, m.dmg * TOUCH_K, LIZARD_KNOCK, 48);
}

void crystal(Game& g, Monster& m, int k) {
  if (m.state != CRYSTAL_CHARGE) pick_target(g, m, k);
  look(g, m, BEAM_Y);
  if (m.state == CRYSTAL_CHARGE) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    face_yaw(m, m.el_yaw, 6.0f);
    charge_glow(g, m);
    if (--m.state_t > 0) return;
    m.el_len = fminf(m.el_len, beam_len(g, m.pos, m.el_yaw, BEAM_LEN, BEAM_Y));   // (as far as the walls let it now)
    lane_hit(g, m.pos, m.el_yaw, m.el_len, BEAM_HALF, m.dmg, BEAM_KNOCK);
    beam_flash(g, m.pos, m.el_yaw, m.el_len);
    ev_sound(g, SND_CRYSTAL_BEAM, m.pos);
    m.sq_v -= 2.0f;
    phase(m, CRYSTAL_BEAM, CRYSTAL_DIM_T);
    m.cd = (int)((float)CRYSTAL_CD / shoot_scale(g));
    return;
  }
  if (m.state == CRYSTAL_BEAM) {
    move(g, m, 0.0f, 0.0f, 0.3f, false);
    if (--m.state_t > 0) return;
  }
  m.state = CRYSTAL_KEEP;                          // (and state 0: just out of the ground, forced)
  m.windup = m.state_t = 0;
  const Vec3 t = goal_of(g, m);
  const float d = dist2d(t, m.pos);
  keep_away(g, m, CRYSTAL_BAND, t, d, m.speed * slow_of(m));
  if (m.target >= 0 && m.cd == 0 && m.los && d <= CRYSTAL_RANGE && aimable(g, m.target) && !beam_busy(g, m, m.target)) {
    const float yaw = yaw_to(m, g.pl[m.target].pos), len = beam_len(g, m.pos, yaw, BEAM_LEN, BEAM_Y);
    if (len >= d - PL_R) {
      const int wind = sun_on(g) ? CRYSTAL_FLARE_T : CRYSTAL_CHARGE_T;
      m.el_yaw = yaw;
      m.el_len = len;
      lane_mark(g, m.pos, yaw, len, BEAM_HALF, wind, BEAM_SHOW_T);
      ev_sound(g, SND_CRYSTAL_CHARGE, m.pos);
      phase(m, CRYSTAL_CHARGE, wind);
      m.vx = m.vz = 0.0f;
      return;
    }
  }
  touch(g, m, m.dmg * CRYSTAL_TOUCH_K, 3.0f, 60);
}

void spark(Game& g, Monster& m, int k) {
  pick_target(g, m, k);
  m.fly += (SPARK_HOVER + 0.12f * d_sin((float)g.tick * 0.31f + (float)k) - m.fly) * 0.2f;
  if (m.state != SPARK_FLY || (m.cdx == 0.0f && m.cdz == 0.0f)) {     // (just out of the ground: towards the nearest hero)
    m.state = SPARK_FLY;
    m.cdx = d_sin(m.yaw);
    m.cdz = d_cos(m.yaw);
    spark_aim(g, m);
    m.strafe_t = 0;
  }
  bool turned = bounce_move(g, m, &m.cdx, &m.cdz, m.speed * slow_of(m));
  if (turned) m.state_t = m.strafe_t < QUICK_T ? m.state_t + 1 : 0;   // (bounces quick one after the other)
  if (!turned && ++m.strafe_t >= RETARGET_T) turned = true;
  if (turned) {
    spark_aim(g, m);
    if (m.state_t >= QUICK_N) {                    // in a pocket: out of it
      spark_out(g, m);
      m.state_t = 0;
    }
    m.strafe_t = 0;
    ev_sound(g, SND_SPARK_BOUNCE, m.pos);
    puff(g, m.pos + v3(0, m.fly, 0), PK_SPARK, PC_ENERGY, v3(0, 0.5f, 0), 0.3f, 10);
  }
  m.yaw = yaw_of(m.cdx, m.cdz);
  if (m.cd > 0) return;
  // The sting: whoever it touches (not who was thrown up, nor who another spark has just stung), then it bounces off them.
  for (int j = 0; j < MAX_PLAYERS; ++j) {
    const Player& p = g.pl[j];
    if (!aimable(g, j) || p.pos.y > m.fly + 0.5f || dist2d(p.pos, m.pos) > monster_r(m) + PL_R + 0.1f || stung_lately(g, m, j)) continue;
    if (hurt_player(g, j, m.dmg, m.pos, SPARK_KNOCK)) ev_sound(g, SND_SPARK_ZAP, m.pos);
    burst(g, v3(m.pos.x, m.fly, m.pos.z), 4, PC_ENERGY, 2.5f);
    m.cd = SPARK_CD;
    m.hitmask = (uint8_t)(1u << j);
    m.sq_v += 3.0f;
    const float dx = m.pos.x - p.pos.x, dz = m.pos.z - p.pos.z, l = sqrtf(dx * dx + dz * dz);
    if (l > 0.05f) {
      m.cdx = dx / l;
      m.cdz = dz / l;
    } else {
      m.cdx = -m.cdx;
      m.cdz = -m.cdz;
    }
    m.strafe_t = 0;
    break;
  }
}

void iron_golem(Game& g, Monster& m, int k) {
  if (m.state != GOLEM_AIM && m.state != GOLEM_FIST) pick_target(g, m, k);
  look(g, m, FIST_Y);
  if (fist_step(g, m)) return;
  float back = 0.0f;
  if (step_back(g, m, m.speed * slow_of(m), &back)) return;
  m.state = GOLEM_WALK;                            // (and state 0: just out of the ground, forced)
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > monster_r(m) + PL_R + 0.1f) steer(g, m, to, m.speed * slow_of(m), &dvx, &dvz);
  move(g, m, dvx, dvz, 0.15f, true);
  steps(g, m, k);
  if (m.target >= 0 && m.cd == 0 && m.los && d >= FIST_MIN && d <= FIST_MAX && aimable(g, m.target) && !fist_at(g, m, m.target) &&
      fist_way(g, m, to, d, false)) {
    fist_aim(g, m, yaw_to(m, to), GOLEM_AIM_T, d, false);
    m.cd = (int)((float)GOLEM_CD / shoot_scale(g)) + GOLEM_AIM_T + (int)(2.0f * (d + FIST_BEYOND) / FIST_V * 60.0f) + GOLEM_REST_T;
    return;
  }
  const int j = touch(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK, GOLEM_TOUCH_CD);
  if (j >= 0) back_off(g, m, j);
}

// --- mini-bosses ---------------------------------------------------------------------------------------

void sun_monitor(Game& g, Monster& m, int k) {
  const float r = monster_r(m);
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  look(g, m, TONGUE_Y + 0.2f);
  if (!(m.calls & 1u) && m.hp < m.hp_max * 0.5f) {
    m.calls |= 1u;
    elite_call(g, m, MO_LUCERTOLA, 3, false);
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_TAIL_SPIN) {
    // Crouched with the tail drawn round, the circle filling (TAIL_WIND); the whip all round (TAIL_SWEEP).
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    const int t = m.windup - m.state_t;
    if (t == TAIL_WIND) {
      const Vec3 c = v3(m.pos.x, m.pos.y, m.pos.z);
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const Player& p = g.pl[j];
        if (!aimable(g, j) || p.pos.y > c.y + GROUND_TOP || dist2d(p.pos, c) > TAIL_R + PL_R * 0.5f) continue;
        hurt_player(g, j, m.dmg * TAIL_K, c, TAIL_KNOCK);
      }
      for (int s = 0; s < 8; ++s) {
        const float a = D_TWO_PI * (float)s / 8.0f;
        puff(g, c + v3(d_cos(a) * TAIL_R * 0.8f, 0.2f, d_sin(a) * TAIL_R * 0.8f), PK_PUFF, PC_CRATER, v3(d_cos(a) * 2.0f, 0.6f, d_sin(a) * 2.0f), 0.8f, 22);
      }
      add_shake(g, 0.2f);
      ev_sound(g, SND_BOSS_SWEEP, m.pos);          // (the whip all round: the gladiator's sweeping blow, heavy)
      m.sq_v -= 3.0f;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = LIZARD_RUN;
    m.windup = m.state_t = 0;
    m.el_cd = (int)((float)TAIL_EVERY / shoot_scale(g));
    if (m.cd < 30) m.cd = 30;
    return;
  }
  if (m.el_act == EM_LONG_TONGUE) {
    if (tongue_step(g, m, LONG_HALF, LONG_PULL_T) && m.state != LIZARD_RUN) return;
    m.el_act = EM_NONE;
    m.cd = (int)((float)MONITOR_CD / shoot_scale(g));
    m.state = LIZARD_RUN;
    m.windup = m.state_t = 0;
    return;
  }
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  spurts(g, m, k, to, m.speed * elite_slow(m) * (sun_on(g) ? FLARE_K : 1.0f), r + PL_R);
  const bool nook = stuck(m, d);
  // Its moves first (its touch would put them off: they share Monster::cd), otherwise its touch. The tail: at a hero near
  // it (any of them), when its time comes, or at once at its target in a nook within its reach.
  if (m.cd == 0) {
    bool tail = false;
    for (int j = 0; j < MAX_PLAYERS && !tail; ++j)
      tail = aimable(g, j) && dist2d(g.pl[j].pos, m.pos) <= r + TAIL_NEAR && m.el_cd <= 0;
    if (nook && aimable(g, m.target) && d <= TAIL_R + PL_R * 0.5f - 0.1f) tail = true;
    if (tail) {
      m.el_act = EM_TAIL_SPIN;
      m.el_t = 0;
      phase(m, LIZARD_TAIL, TAIL_WIND + TAIL_SWEEP);
      m.vx = m.vz = 0.0f;
      marker_new(g, MK_LOB, v3(m.pos.x, m.pos.y, m.pos.z), TAIL_R, TAIL_WIND + 2);   // (still on the ground in the frame of the whip)
      ev_sound(g, SND_SCORPION, m.pos);            // (its tail drawn round: the scorpion raising its tail)
      return;
    }
    // The long tongue: at its target within reach, seen straight (or in a nook it sees).
    if (m.target >= 0 && m.los && aimable(g, m.target) && (d <= LONG_FROM || nook) && !tongue_at(g, m, m.target) &&
        tongue_aim(g, m, d, LONG_TONGUE, LONG_HALF, LONG_AIM_T)) {
      m.el_act = EM_LONG_TONGUE;
      m.el_t = 0;
      ev_sound(g, SND_LIZARD_TONGUE, m.pos);
      return;
    }
  }
  if (m.state == LIZARD_RUN) touch(g, m, m.dmg * TOUCH_K, 4.0f, 48);
}

void prism(Game& g, Monster& m, int k) {
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  look(g, m, BEAM_Y);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 4) elite_call(g, m, MO_SCINTILLA, 4 * (third - m.calls), true);
    m.calls = (uint8_t)third;
  }
  if (m.el_act == EM_BEAM_FAN) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if (m.state == CRYSTAL_CHARGE) {
      charge_glow(g, m);
      if (--m.state_t > 0) return;
      // The fan: each beam along its lane (a hero is hit by one of them at most), as far as the walls let it now and no
      // farther than its lane was marked (Monster::el_fan: a crate broken meanwhile does not lengthen it; the view draws it
      // as long).
      const int n = (int)m.el_run;
      uint8_t hit = 0;
      for (int w = 0; w < n && w < MAX_FAN; ++w) {
        const float a = fan_yaw(m, w, n), len = fminf(m.el_fan[w], beam_len(g, m.pos, a, BEAM_LEN, BEAM_Y));
        m.el_fan[w] = len;
        hit |= lane_hit(g, m.pos, a, len, BEAM_HALF, m.dmg, BEAM_KNOCK, hit);
        beam_flash(g, m.pos, a, len);
      }
      ev_sound(g, SND_CRYSTAL_BEAM, m.pos);
      m.sq_v -= 3.0f;
      phase(m, CRYSTAL_BEAM, CRYSTAL_DIM_T);
      return;
    }
    if (--m.state_t > 0) return;
    m.el_act = EM_NONE;
    m.state = CRYSTAL_KEEP;
    m.windup = m.state_t = 0;
    for (int w = 0; w < MAX_FAN; ++w) m.el_fan[w] = 0.0f;
    m.cd = (int)((float)PRISM_CD / shoot_scale(g));
    return;
  }
  if (m.el_act == EM_BEAM_SWEEP) {
    brace(m);
    move(g, m, 0.0f, 0.0f, 0.4f, false);
    if (m.state == CRYSTAL_CHARGE) {
      charge_glow(g, m);
      face_yaw(m, sweep_yaw(m), 6.0f);
      if (--m.state_t > 0) return;
      phase(m, CRYSTAL_SWEEP, SWEEP_T);
      m.hitmask = 0;
      ev_sound(g, SND_CRYSTAL_BEAM, m.pos);
    }
    if (m.state == CRYSTAL_SWEEP) {
      // The beam where it points now: whoever it crosses, in the marked sector (their body touching it), is hit once.
      const float a = sweep_yaw(m), len = beam_len(g, m.pos, a, SWEEP_LEN, BEAM_Y);
      uint8_t out = m.hitmask;
      for (int j = 0; j < MAX_PLAYERS; ++j) {
        const float dx = g.pl[j].pos.x - m.pos.x, dz = g.pl[j].pos.z - m.pos.z, dl = sqrtf(dx * dx + dz * dz);
        if (dl > 0.3f && fabsf(d_wrap_pi(yaw_of(dx, dz) - m.el_yaw)) > SWEEP_HALF + PL_R / dl) out |= (uint8_t)(1u << j);
      }
      m.hitmask |= lane_hit(g, m.pos, a, len, BEAM_HALF, m.dmg, BEAM_KNOCK, out);
      m.yaw = a;
      if ((m.state_t % 6) == 0) beam_flash(g, m.pos, a, len);
      if ((m.state_t % 30) == 0) ev_sound(g, SND_CRYSTAL_BEAM, m.pos);
      if (--m.state_t > 0) return;
      m.el_act = EM_NONE;
      m.state = CRYSTAL_KEEP;
      m.windup = m.state_t = 0;
      m.hitmask = 0;
      m.cd = (int)((float)PRISM_CD / shoot_scale(g));
      return;
    }
    m.el_act = EM_NONE;                            // (forced out of its sweep)
    m.state = CRYSTAL_KEEP;
    return;
  }
  m.state = CRYSTAL_KEEP;                          // (and state 0: just arrived, forced)
  m.windup = m.state_t = 0;
  if (m.el_swarm < 0 || m.el_swarm > SWEEP_EVERY) m.el_swarm = 0;   // (its count of attacks: ELITE_SWARM_EVERY when it arrives)
  const Vec3 t = goal_of(g, m);
  const float d = dist2d(t, m.pos);
  keep_away(g, m, PRISM_BAND, t, d, m.speed * elite_slow(m));
  const bool nook = stuck(m, d);
  if (m.target < 0 || m.cd > 0 || !m.los || !aimable(g, m.target) || d > PRISM_RANGE || beam_busy(g, m, m.target)) {
    touch(g, m, m.dmg * CRYSTAL_TOUCH_K, 4.0f, 60);
    return;
  }
  const Vec3 tp = g.pl[m.target].pos;
  if (beam_len(g, m.pos, yaw_to(m, tp), BEAM_LEN, BEAM_Y) < d - PL_R) return;
  m.el_yaw = yaw_to(m, tp);
  m.el_t = 0;
  m.vx = m.vz = 0.0f;
  if ((m.el_swarm >= SWEEP_EVERY - 1 || nook) && d <= SWEEP_LEN - 0.5f) {
    // The turning beam (at a target within its reach): its sector marked (it glows until the beam has gone across it: the
    // bots keep out of it).
    m.el_act = EM_BEAM_SWEEP;
    m.el_swarm = 0;
    m.strafe = m.strafe >= 0.0f ? -1.0f : 1.0f;    // (the other way round each time)
    Marker* mk = marker_new(g, MK_SWEEP, v3(m.pos.x, m.pos.y, m.pos.z), SWEEP_LEN, SWEEP_WIND + SWEEP_T + 6);
    if (mk) {
      mk->yaw = m.el_yaw;
      mk->len = SWEEP_HALF;
      mk->fire_at = SWEEP_WIND;
      mk->dmg = m.dmg;
    }
    phase(m, CRYSTAL_CHARGE, SWEEP_WIND);
    ev_sound(g, SND_CRYSTAL_CHARGE, m.pos);
    return;
  }
  // The fan: three beams (five in the flare), each lane marked (and how long: Monster::el_fan).
  const int n = sun_on(g) ? 5 : 3;
  static_assert(5 <= MAX_FAN, "the prism's fan: a length for each lane");
  m.el_act = EM_BEAM_FAN;
  m.el_run = (float)n;
  if (m.el_swarm < SWEEP_EVERY - 1) m.el_swarm++;
  for (int w = 0; w < n; ++w) {
    const float a = fan_yaw(m, w, n);
    m.el_fan[w] = beam_len(g, m.pos, a, BEAM_LEN, BEAM_Y);
    lane_mark(g, m.pos, a, m.el_fan[w], BEAM_HALF, FAN_WIND, BEAM_SHOW_T);
  }
  phase(m, CRYSTAL_CHARGE, FAN_WIND);
  ev_sound(g, SND_CRYSTAL_CHARGE, m.pos);
}

void glowing_golem(Game& g, Monster& m, int k) {
  const float r = monster_r(m);
  if (m.el_act == EM_NONE) elite_target(g, m, k);
  look(g, m, FIST_Y + 0.3f);
  const int third = m.hp < m.hp_max / 3.0f ? 2 : (m.hp < m.hp_max * 2.0f / 3.0f ? 1 : 0);
  if (third > m.calls) {
    if (count_monsters(g) < EL_SWARM_CAP + 2) elite_call(g, m, MO_GOLEM_FERRO, third - m.calls, false);
    m.calls = (uint8_t)third;
  }
  if (m.el_cd > 0) m.el_cd--;
  if (m.el_act == EM_DOUBLE_FIST) {
    if (fist_step(g, m)) {
      if (m.state == GOLEM_FIST && m.state_t == m.windup - 1) m.el_run += 1.0f;   // (a fist has just gone)
      return;
    }
    // The second fist, aimed again where its target is now (if it can still reach them); then the molten walk.
    const Vec3 t = m.target >= 0 ? g.pl[m.target].pos : m.last_seen;
    const float d = dist2d(t, m.pos);
    if (m.el_run < 2.0f && m.target >= 0 && aimable(g, m.target) && d >= 1.2f && d <= FIST_MAX && fist_way(g, m, t, d, false)) {
      fist_aim(g, m, yaw_to(m, t), FIST2_AIM_T, d, false);
      return;
    }
    m.el_act = EM_MOLTEN;
    m.el_t = 0;
    m.el_run = 0.0f;
    phase(m, GOLEM_GLOW, MOLTEN_WIND);
    ev_sound(g, SND_MOLTEN, m.pos);
    return;
  }
  if (m.el_act == EM_MOLTEN) {
    ++m.el_t;
    if (m.state == GOLEM_GLOW) {
      brace(m);
      move(g, m, 0.0f, 0.0f, 0.4f, false);
      if ((m.el_t % 6) == 0) puff(g, m.pos + v3(0, monster_h(m) * 0.6f, 0), PK_FLAME, PC_MOLTEN, v3(0, 1.2f, 0), 0.8f, 18);
      if (--m.state_t > 0) return;
      m.state = GOLEM_WALK;
      m.windup = m.state_t = 0;
      m.el_t = 0;
      m.el_run = MOLTEN_STEP;                      // (the first pool at once, where it stands)
    }
    // Red-hot, after its target (or stepping back after its touch): a pool of molten iron where it stamps, every
    // MOLTEN_STEP metres.
    float back = 0.0f;
    if (step_back(g, m, m.speed * elite_slow(m), &back)) {
      m.el_run += back;
    } else {
      const Vec3 to = goal_of(g, m);
      float dvx = 0.0f, dvz = 0.0f;
      if (dist2d(to, m.pos) > r + PL_R - GOLEM_PRESS) elite_steer(g, m, to, m.speed * elite_slow(m), &dvx, &dvz);
      m.el_run += move(g, m, dvx, dvz, 0.15f, true);
    }
    steps(g, m, k);
    if (m.el_run >= MOLTEN_STEP) {
      m.el_run = 0.0f;
      if (pool_new(g, v3(m.pos.x, m.pos.y, m.pos.z), IRON_R, IRON_POOL_T, POOL_IRON)) {
        ev_sound(g, SND_IRON_STEP, m.pos);
        puff(g, m.pos + v3(0, 0.2f, 0), PK_FLAME, PC_MOLTEN, v3(0, 0.9f, 0), 0.7f, 16);
      }
    }
    if ((m.el_t % 9) == 0) puff(g, m.pos + v3(0, monster_h(m) * 0.7f, 0), PK_FLAME, PC_MOLTEN, v3(0, 1.0f, 0), 0.6f, 16);
    if (m.state != GOLEM_BACK) {
      const int j = touch(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK, GOLEM_TOUCH_CD);
      if (j >= 0) back_off(g, m, j);
    }
    if (m.el_t < MOLTEN_T) return;
    m.el_act = EM_NONE;
    m.el_run = 0.0f;
    m.el_cd = (int)((float)MOLTEN_EVERY / shoot_scale(g));
    m.cd = (int)((float)GLOW_CD / shoot_scale(g));
    return;
  }
  if (fist_step(g, m)) return;                     // (a fist of a hero in a nook)
  float back = 0.0f;
  if (step_back(g, m, m.speed * elite_slow(m), &back)) return;
  m.state = GOLEM_WALK;                            // (and state 0: just arrived, forced)
  const Vec3 to = goal_of(g, m);
  const float d = dist2d(to, m.pos);
  float dvx = 0.0f, dvz = 0.0f;
  if (d > r + PL_R - GOLEM_PRESS) elite_steer(g, m, to, m.speed * elite_slow(m), &dvx, &dvz);
  const float walked = move(g, m, dvx, dvz, 0.15f, true);
  steps(g, m, k);
  // A hero in a nook: near it for a while, it can get no nearer and there is no room for its body by them (slow as it
  // is, coming from 4 m it is near them for more than a second and a half, and it may get caught on a rock: then it goes
  // round; its fists at a hero with a wall just behind them only in a nook).
  const bool nook = stuck(m, d) && walked < m.speed * elite_slow(m) * DT * 0.5f && m.target >= 0 && !room_by(g, m, g.pl[m.target].pos);
  if (m.target >= 0 && m.cd == 0 && aimable(g, m.target)) {
    // The two fists: at its target within their reach, seen straight; also at once at a hero in a nook it sees.
    if (m.los && ((d >= FIST_MIN && d <= FIST_MAX) || (nook && d >= 1.2f)) && fist_way(g, m, to, d, nook)) {
      m.el_act = EM_DOUBLE_FIST;
      m.el_t = 0;
      m.el_run = 0.0f;
      fist_aim(g, m, yaw_to(m, to), GOLEM_AIM_T, d, nook);
      return;
    }
    // Its molten walk on its own, at a hero too near for its fists, when its time comes.
    if (m.el_cd <= 0 && d < FIST_MIN + 0.5f) {
      m.el_act = EM_MOLTEN;
      m.el_t = 0;
      m.el_run = 0.0f;
      phase(m, GOLEM_GLOW, MOLTEN_WIND);
      ev_sound(g, SND_MOLTEN, m.pos);
      return;
    }
  }
  const int j = touch(g, m, m.dmg * GOLEM_TOUCH_K, GOLEM_KNOCK + 1.0f, GOLEM_TOUCH_CD);
  if (j >= 0) back_off(g, m, j);
}

}  // namespace mercurio

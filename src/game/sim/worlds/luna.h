// The Moon (0.7): the functions its rows in MONS and BOSSES point to (worlds/registry.cpp), and the
// states its creatures share with their drawings (view/worlds/luna.cpp, luna_verme.cpp). The monsters
// and the mini-bosses are in worlds/luna.cpp, the worm of the craters in worlds/luna_verme.cpp. The
// design is in docs/PIANO.md (Luna), the division of the work in docs/pianeti/luna.md.
#pragma once
#include "game/sim/registry.h"

namespace luna {

// --- monsters: one step of monster k (MonDef::update) ----------------------------------------------
void flea(Game& g, Monster& m, int k);            // swarm: it hops, passes crevasses and low walls, pounces on its target
void mole(Game& g, Monster& m, int k);            // ambush: it runs under the ground and springs out under a hero
void spitter(Game& g, Monster& m, int k);         // thrower: almost still, three slow lobbed stones from 7-10 m
void golem(Game& g, Monster& m, int k);           // big one: it stomps and a shock wave runs out along the ground

// --- mini-bosses (MonDef::elite_update) ----------------------------------------------------------------
void flea_queen(Game& g, Monster& m, int k);      // the queen flea: the great leap with its wave; it calls the fleas
void giant_mole(Game& g, Monster& m, int k);      // the giant mole: a bigger circle, it digs along a marked lane; it calls the moles
void ancient_golem(Game& g, Monster& m, int k);   // the ancient golem: two waves in a row, a boulder at whoever is far; it calls the spitters

// --- the worm of the craters (BossDef) -------------------------------------------------------------------
void worm_start(Game& g);
void worm_update(Game& g);
bool worm_force_act(Game& g, int act);            // tests: act is WA_*
float worm_hurt(const Game& g, float dmg);
bool worm_on_lane(const Game& g);

// --- states shared by the rules and the drawings ---------------------------------------------------------
// Monster::state of the Moon's monsters. The states of mon (S_APPROACH 0, S_WINDUP 1, S_CHARGE 2,
// S_RECOVER 3, monsters_int.h) stay free for whoever wants them; a monster that has just come out of the
// ground, one that runs away and a mini-boss forced by the tests are in state 0. Where a drawing needs
// to know how far a phase has got, the monster keeps its length in Monster::windup and counts down in
// Monster::state_t (the drawing reads 1 - state_t / windup).
enum {
  FLEA_HOP = 0,         // hopping after its target (Monster::fly: the height of the hop)
  FLEA_CROUCH = 4,      // within 2.5 m: it crouches a moment, the spot where it will land is marked
  FLEA_POUNCE,          // the leap onto the marked spot: it hurts whoever is there when it lands
  FLEA_LAND,            // just landed: a moment still
  MOLE_UNDER = 8,       // under the ground (Monster::under): the mound of dust that runs
  MOLE_MARK,            // stopped under a hero: the circle where it will spring out fills (0.7 s)
  MOLE_OUT,             // out: stunned at first, then it scratches whoever is next to it (2.5 s)
  MOLE_DIVE,            // it dives back under the ground
  SPIT_KEEP = 12,       // keeping its distance (it backs off slowly if a hero comes near)
  SPIT_LOAD,            // it fills its cheeks: the three stones come soon
  SPIT_THROW,           // the three stones, one after the other, each with its mark
  GOLEM_WALK = 16,      // slow, after its target
  GOLEM_RAISE,          // it raises its foot: the circle at its feet fills (0.8 s)
  GOLEM_STOMP,          // the stomp: the wave runs out; then a moment still
};

// Monster::el_act of the Moon's mini-bosses (after EM_NONE, EM_SLAM and EM_DIVE of the Earth, game_int.h).
enum {
  EM_LEAP = 8,          // queen flea: the great leap, with the circle where it lands and the wave
  EM_DIG,               // giant mole: it digs at a run along a marked lane (MK_LANE), under the ground
  EM_WAVES,             // ancient golem: two stomps, two waves in a row
  EM_BOULDER,           // ancient golem: a boulder (SK_STONE with a bigger Shot::r) at whoever is far
};

// Boss::act of the worm of the craters. The den it is in or going to is Boss::den (Level::dens), the
// point of an eruption or of a slam Boss::aim, the stones still to come in a volley Boss::shots; under
// the ground Boss::under is set (shots, bombs and specials pass, nobody bumps into it, the bots and the
// rockets leave it alone).
enum {
  WA_NONE = -1,
  WA_RISE = 0,          // a den trembles and smokes (1 s), then it comes out of it
  WA_VOLLEY,            // a volley of lobbed stones (3, 5, 7 according to the phase), each with its mark
  WA_SLAM,              // it slams down along a lane marked towards a hero (MK_LANE) and lies there a moment
  WA_DIVE,              // it dives back under the ground
  WA_CHASE,             // under the ground it chases a hero (the mound that runs)
  WA_ERUPT,             // under the hero: the circle (2 m, 0.6 s), then it erupts; it stays out two seconds
  WA_BACK,              // under the ground back to a den
  WA_ROAR,              // at 2/3 and at 1/3 of its health: it roars and calls the fleas out of the dens
  WA_COUNT
};

}  // namespace luna

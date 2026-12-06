// The Earth (worlds/terra.cpp): the functions its rows in MONS and BOSSES point to (registry.cpp).
#pragma once
#include "game/sim/registry.h"

namespace terra {

// Monsters: one step of monster k (MonDef::update).
void scorpion(Game& g, Monster& m, int k);        // runner: it charges in a straight line
void archer(Game& g, Monster& m, int k);          // shooter: slow lobbed arrows, one shot out of two a burst of three
void scarab(Game& g, Monster& m, int k);          // swarm: it flies in zigzag and stings
void warrior(Game& g, Monster& m, int k);         // big one: a slow, heavy blow in front of itself
// Mini-bosses (MonDef::elite_update).
void royal_scorpion(Game& g, Monster& m, int k);
void general(Game& g, Monster& m, int k);         // the terracotta general, giant warrior
void golden_scarab(Game& g, Monster& m, int k);
// The giant Gladiator of the Colosseum (BossDef).
void gladiator_start(Game& g);
void gladiator_update(Game& g);
bool gladiator_force_act(Game& g, int act);       // act: BA_*
float gladiator_hurt(const Game& g, float dmg);
bool gladiator_on_lane(const Game& g);

}  // namespace terra

// Measures, timings and colors that the rules share with the drawings: the colors of the players,
// of the power-ups and of the particles, where an arrow starts and how long an archer takes to draw
// the bow, where the gladiator's feet are and how wide its sweep is. The game uses them for its
// rules and effects; the models (game/view/models.h) are built on the same numbers.
#pragma once
#include <stdint.h>

#define NSETS 5        // colors of the 4 players + gray
extern const uint32_t PLAYER_RGB[NSETS];
extern const uint32_t PW_RGB[4];       // power-up colors: light blue (VELOCITA'), red (FURIA), gold (INVINCIBILE), purple (CARICA)

// Particle colors (0..3 = player colors). Since 0.5: spit (greenish white), scorpion armor (amber,
// since 0.5.1), clay of the warriors and of the archers, scarab, wool (cream white), sand, stone,
// bronze, moon crystals, shotgun energy, sulfur. Since 0.7, the Moon: regolith (the pale grey dust of
// the ground), basalt (dark grey rock: stones, golems), chitin (the violet of fleas and worm), alien
// glow (antennas, the crystals of the hidden side). Since 0.8, Mars: its red dust (storms, crevasses,
// what it raises), rust (the rovers, the probe), the pink white of the polar ice. Since 0.9, Venus: the
// glowing orange of the lava (bubbles, salamanders), the green of the acid, the dark ash of its rock. Since 0.10,
// Mercury: Lesto's quicksilver, iron (the golems, the rocket fists), molten iron, the pale glow of the crystals and the
// sparks, the grey dust of its craters. Since 0.11, Jupiter: the cream of its clouds (the void, the islands of cloud), the
// electric blue of the lightning (Nembo, the eels), the red of the hurricane (the Great Red Spot). Since 0.14,
// Neptune: the blue-green of the sea (the bubbles, the lights, the wave of Marea), the black of the ink of the Kraken.
enum { PC_WHITE = 4, PC_GOLD, PC_GREEN, PC_GREY, PC_WOOD, PC_STRAW, PC_SNOW, PC_FIRE, PC_DARK, PC_LEAF,
       PC_RED, PC_EARTH, PC_SPIT, PC_SCORPION, PC_CLAY, PC_SCARAB,
       PC_WOOL, PC_SAND, PC_STONE, PC_BRONZE, PC_MOON, PC_ENERGY, PC_SULFUR,
       PC_REGOLITH, PC_BASALT, PC_CHITIN, PC_ALIEN,
       PC_MARS_DUST, PC_RUST, PC_POLAR,
       PC_MAGMA, PC_ACID, PC_ASH,
       PC_QUICKSILVER, PC_IRON, PC_MOLTEN, PC_CRYSTAL, PC_CRATER,
       PC_CLOUD, PC_LIGHTNING, PC_HURRICANE, PC_WATER, PC_INK, NPCOL };
// (0.9) The orange of the numbers of the burns (the lava, the acid, the pools of Venus) and of the flames on
// whoever burns.
const uint32_t BURN_RGB = 0xFFA030;

// Terracotta archer. Where the arrow starts from (coordinates of the kneeling archer: the center
// of the nocked arrow at full draw, next to the bow hand).
const float ARCHER_NOCK_Y = 1.3f, ARCHER_NOCK_Z = 0.25f;
// Frames to kneel and draw the bow, and after the shot to stand up again (rules and drawing).
const int ARCHER_DRAW_FRAMES = 36, ARCHER_REST_FRAMES = 24;

// Giant gladiator: hips (the feet stamp the ground there) and the sweep, half of its span (140
// degrees): ground mark and rules.
const float BOSS_HIP_X = 0.42f;
const float BOSS_SWEEP_HALF = 1.22f;

// Mini-bosses (0.6): how much bigger than their kind they are, drawn and for the collisions; the
// golden scarab flies ELITE_FLY higher than the scarabs. The swing of the terracotta general covers
// half a turn (ELITE_SWEEP_HALF on each side; the mark on the ground is MK_SWEEP with this in len).
const float ELITE_SCALE = 1.9f;
const float ELITE_FLY = 0.3f;
const float ELITE_SWEEP_HALF = 1.5707964f, ELITE_SWEEP_R = 3.2f;
const float ELITE_SLAM_R = 3.0f;

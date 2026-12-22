// The look tables (0.7): one row for every monster, boss and shot of the rules, in the order of their
// ids (MO_*, BOSS_*, SK_*). The functions are in the file of their planet (worlds/terra.cpp...) and
// declared in view/draw_int.h. See docs/pianeti/creature.md.
#include "game/view/draw_int.h"

namespace look {

const MonsterLook MONSTER_LOOKS[] = {   // (one row less or more than MO_NTYPES: it does not compile, see below)
  // build          build_elite           draw            top    bar_w  shadow  mb_notches
  { build_scorpion, build_scorpion_elite, draw_scorpion,  1.1f,  24.0f, 2,      1 },   // MO_SCORPIONE (royal scorpion)
  { build_archer,   0,                    draw_archer,    1.7f,  24.0f, 1,      0 },   // MO_ARCIERE
  { build_scarab,   build_scarab_elite,   draw_scarab,    0.6f,  24.0f, 0,      0 },   // MO_SCARABEO (golden scarab)
  { build_warrior,  build_warrior_elite,  draw_warrior,   2.15f, 40.0f, 2,      2 },   // MO_GUERRIERO (terracotta general)
  // The Moon (0.7): the flea flies (its bar follows its hops), the spitter's eyes stand on stalks; the
  // queen flea calls on a timer, the giant mole at half health, the ancient golem at 2/3 and 1/3.
  { build_flea,     build_flea_elite,     draw_flea,      0.75f, 20.0f, 0,      0 },   // MO_PULCE (queen flea)
  { build_mole,     build_mole_elite,     draw_mole,      0.85f, 24.0f, 1,      1 },   // MO_TALPA (giant mole)
  { build_spitter,  0,                    draw_spitter,   1.1f,  24.0f, 1,      0 },   // MO_SPUTASASSI
  { build_golem,    build_golem_elite,    draw_golem,     2.05f, 40.0f, 2,      2 },   // MO_GOLEM (ancient golem)
  // Mars (0.8): the devil flies (its bar follows it); the sand spitter's head comes out of the sand up to
  // about 1 m, the rover's antenna up to 1.7; the giant spider calls at half health, the great dust devil on
  // a timer, the armoured rover at 2/3 and 1/3.
  { build_spider,   build_spider_elite,   draw_spider,    0.75f, 24.0f, 1,      1 },   // MO_RAGNO (giant spider)
  { build_sand_spitter, 0,                draw_sand_spitter, 1.1f, 24.0f, 1,    0 },   // MO_SPUTASABBIA
  { build_devil,    build_devil_elite,    draw_devil,     0.6f,  20.0f, 0,      0 },   // MO_DIAVOLETTO (great dust devil)
  { build_rover,    build_rover_elite,    draw_rover,     1.6f,  40.0f, 2,      2 },   // MO_ROVER (armoured rover)
  // Venus (0.9): the gnat flies (its bar follows it); under the lava the salamander shows only its crest; the fire
  // salamander calls at half health, the acid flower and the mountain turtle at 2/3 and 1/3.
  { build_salamander, build_salamander_elite, draw_salamander, 0.75f, 24.0f, 1,  1 },   // MO_SALAMANDRA (fire salamander)
  { build_acid_spitter, build_acid_spitter_elite, draw_acid_spitter, 1.15f, 24.0f, 1, 2 },   // MO_SPUTACIDO (acid flower)
  { build_gnat,     0,                    draw_gnat,      0.5f,  20.0f, 0,      0 },   // MO_MOSCERINO
  { build_turtle,   build_turtle_elite,   draw_turtle,    1.45f, 40.0f, 2,      2 },   // MO_TARTARUGA (mountain turtle)
  // Mercury (0.10): the spark flies (its bar follows it); the sun monitor calls at half health, the prism and the glowing
  // golem at 2/3 and 1/3.
  { build_lizard,   build_lizard_elite,   draw_lizard,    0.65f, 24.0f, 1,      1 },   // MO_LUCERTOLA (sun monitor)
  { build_crystal,  build_crystal_elite,  draw_crystal,   1.3f,  24.0f, 1,      2 },   // MO_CRISTALLO (prism)
  { build_spark,    0,                    draw_spark,     0.5f,  20.0f, 0,      0 },   // MO_SCINTILLA
  { build_iron_golem, build_iron_golem_elite, draw_iron_golem, 2.1f, 40.0f, 2,  2 },   // MO_GOLEM_FERRO (glowing golem)
  // Jupiter (0.11): the jellyfish and the whale fly (their bars follow them); under the clouds the eel shows only its wake; the
  // thunder ram calls at half health, the eel king and the storm whale at 2/3 and 1/3.
  { build_ram,      build_ram_elite,      draw_ram,       1.2f,  24.0f, 1,      1 },   // MO_ARIETE (thunder ram)
  { build_eel,      build_eel_elite,      draw_eel,       0.9f,  24.0f, 1,      2 },   // MO_ANGUILLA (eel king)
  { build_jelly,    0,                    draw_jelly,     0.5f,  20.0f, 0,      0 },   // MO_MEDUSA
  { build_whale,    build_whale_elite,    draw_whale,     1.9f,  40.0f, 2,      2 },   // MO_BALENA (storm whale)
  // Saturn (0.12): the shard flies (its bar follows it); the king of the skaters calls at half health, the great slinger and the
  // colossus of Cassini at 2/3 and 1/3.
  { build_skater,   build_skater_elite,   draw_skater,    1.45f, 24.0f, 1,      1 },   // MO_PATTINATORE (king of the skaters)
  { build_slinger,  build_slinger_elite,  draw_slinger,   1.4f,  24.0f, 1,      2 },   // MO_FROMBOLIERE (great slinger)
  { build_shard,    0,                    draw_shard_mob, 0.5f,  20.0f, 0,      0 },   // MO_SCHEGGIA
  { build_colossus, build_colossus_elite, draw_colossus,  2.0f,  40.0f, 2,      2 },   // MO_COLOSSO (colossus of Cassini)
  { build_wolf,     build_wolf_elite,     draw_wolf,      1.4f,  22.0f, 0,      2 },   // MO_LUPO (0.13, Uranus; the leader of the pack)
  { build_penguin,  build_penguin_elite,  draw_penguin,   1.45f, 22.0f, 0,      2 },   // MO_PINGUINO (the penguin king)
  { build_bat,      0,                    draw_bat,       0.5f,  20.0f, 0,      0 },   // MO_PIPISTRELLO
  { build_walrus,   build_walrus_elite,   draw_walrus,    1.7f,  40.0f, 2,      1 },   // MO_TRICHECO (the great walrus)
  { build_shark,    build_shark_elite,    draw_shark,     1.2f,  24.0f, 1,      2 },   // MO_SQUALO (0.14, Neptune; the hammerhead)
  { build_lantern,  build_lantern_elite,  draw_lantern,   0.8f,  22.0f, 0,      2 },   // MO_LANTERNA (the great lantern; it swims in mid water)
  { build_piranha,  0,                    draw_piranha,   0.5f,  18.0f, 0,      0 },   // MO_PIRANHA
  { build_crab,     build_crab_elite,     draw_crab,      1.45f, 40.0f, 2,      2 },   // MO_GRANCHIO (the emperor crab)
  { build_tentacle, 0,                    draw_tentacle,  3.2f,  36.0f, 1,      0 },   // MO_TENTACOLO (the arms of the Kraken)
};

static_assert(sizeof(MONSTER_LOOKS) / sizeof(MONSTER_LOOKS[0]) == MO_NTYPES, "a row for every MO_* id of game/sim/level.h");

const BossLook BOSS_LOOKS[] = {
  // build          draw             dead_frames  bar_notches  gloom          air_north
  { build_gladiator, draw_gladiator, 72,          2,           0,             0.0f },    // BOSS_GLADIATORE
  { build_worm,      draw_worm,      100,         2,           0,             0.0f },    // BOSS_VERME (0.7): it screams, collapses
                                                                                         // and sinks
  { build_moons,     draw_moons,     100,         2,           moons_gloom,   0.0f },    // BOSS_FOBOS_DEIMOS (0.8): the one in the sky
                                                                                         // falls, both crumble into the dust; the
                                                                                         // eclipse darkens all
  { build_dragon,    draw_dragon,    100,         2,           0,             0.0f },    // BOSS_DRAGO (0.9): it sinks in the lava
                                                                                         // (on the ground it crumbles into it)
  { build_messenger, draw_messenger, 100,         2,           0,             0.8f },    // BOSS_MESSAGGERO (0.10): it falls and
                                                                                         // vanishes in a burst of quicksilver; in
                                                                                         // the air its body at 1.45 + 0.8 fly_h
  { build_spot,      draw_spot,      100,         2,           0,             0.0f },    // BOSS_MACCHIA (0.11): it sinks into the
                                                                                         // clouds and fades
  { build_guardian,  draw_guardian,  140,         2,           0,             0.0f },    // BOSS_GUARDIANO (0.12): it bows and sinks
                                                                                         // into the dark, its blocks after it
  { build_yeti,      draw_yeti,      130,         2,           0,             0.5f },    // BOSS_YETI (0.13): it falls on its face and
                                                                                         // sinks into the snow
  { build_kraken,    draw_kraken,    130,         2,           0,             0.0f },    // BOSS_KRAKEN (0.14): it goes down into the abyss
};
const int NBOSS_LOOKS = (int)(sizeof(BOSS_LOOKS) / sizeof(BOSS_LOOKS[0]));
static_assert(sizeof(BOSS_LOOKS) / sizeof(BOSS_LOOKS[0]) == NBOSSES, "a row for every BOSS_* id of game/sim/level.h");

const ShotLook SHOT_LOOKS[] = {
  // build          draw          shadow
  { 0,              draw_bullet,  0.0f },   // SK_BULLET   (Astro)
  { 0,              draw_rocket,  0.6f },   // SK_ROCKET   (Astro)
  { 0,              draw_shard,   0.0f },   // SK_SHARD    (Mochi)
  { 0,              draw_frost,   0.0f },   // SK_FROST    (Marzio)
  { 0,              draw_flame,   0.0f },   // SK_FLAME    (Zolfo)
  { 0,              draw_lava,    0.6f },   // SK_LAVA     (Zolfo)
  { build_arrow,    draw_arrow,   0.0f },   // SK_ARROW    (terracotta archer: its shadow is in draw_arrow)
  { build_javelin,  draw_javelin, 0.6f },   // SK_JAVELIN  (Gladiator)
  { build_stone,    draw_stone,   0.0f },   // SK_STONE    (0.7, the Moon: its shadow is in draw_stone)
  { build_meteor,   draw_meteor,  0.0f },   // SK_METEOR   (0.8, Phobos and Deimos: its shadow is in draw_meteor)
  { 0,              draw_splinter, 0.0f },  // SK_SPLINTER (0.8, Deimos's ring: built with the meteorite, its shadow in draw_splinter)
  { build_acid_drop, draw_acid_drop, 0.5f }, // SK_ACID     (0.9, Venus: the acid spitters' drop)
  { 0,              draw_magma,   0.6f },   // SK_MAGMA    (0.9, Venus: the bubble of lava; built with the drop)
  { build_fist,     draw_fist,    0.6f },   // SK_FIST     (0.10, Mercury: the rocket fist of the iron golems)
  { build_feather,  draw_feather, 0.4f },   // SK_FEATHER  (0.10, Mercury: the messenger's feathers)
  { 0,              draw_drop,    0.0f },   // SK_DROP     (0.10, Lesto: his drop of quicksilver, built with the heroes')
  { 0,              draw_bolt,    0.0f },   // SK_BOLT     (0.11, Jupiter: a flash of lightning, common: built with Nembo)
  { build_ice,      draw_ice,     0.5f },   // SK_ICE      (0.11, Jupiter: a block of ice of the Great Red Spot)
  { 0,              draw_ring,    0.7f },   // SK_RING     (0.12, Anello: his ring of ice, built with the heroes')
  { build_sling_stone, draw_sling_stone, 0.5f }, // SK_SLING    (0.12, Saturn: the slingers' stone)
  { 0,              draw_ring_block, 0.9f }, // SK_BLOCK    (0.12, Saturn: a block of the Guardian's ring, built with it)
  { 0,              draw_lump,    0.6f },   // SK_LUMP     (0.13, Rotolo: his lump of ice, built with the heroes')
  { 0,              draw_chip,    0.0f },   // SK_CHIP     (0.13, a chip of it)
  { build_snowball, draw_snowball, 0.5f },  // SK_SNOWBALL (0.13, Uranus: the penguins' and the yeti's snowballs)
  { 0,              draw_bigball, 0.0f },   // SK_BIGBALL  (0.13, the penguin king's giant snowball: its shadow is in draw_bigball)
  { 0,              draw_bubble,  0.0f },   // SK_BUBBLE   (0.14, Marea: her bubble, built with the heroes')
  { build_lume,     draw_lume,    0.4f },   // SK_LUME     (0.14, Neptune: a light of the lantern fish)
  { build_ink,      draw_ink,     0.5f },   // SK_INK      (0.14, a jet of ink of the Kraken)
};
static_assert(sizeof(SHOT_LOOKS) / sizeof(SHOT_LOOKS[0]) == NSHOTKINDS, "a row for every SK_* id of game/sim/game_int.h");

}  // namespace look

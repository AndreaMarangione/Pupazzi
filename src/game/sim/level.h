// Map: grid of 1-metre cells read from a text file, zones separated by gates, collisions and
// line of sight computed on the cells. Its geometry for drawing is built by the view
// (game/view/level_mesh.h).
//
// Coordinates: column cx goes from west to east, row cz from north (row 0) to south. The world
// has X towards east and Z towards south: cell (cx, cz) has its centre at
//   x = cx - W/2 + 0.5,  z = cz - H + 0.5
// so the map lies between x = -W/2 and +W/2 and between z = -H and 0; the players start at the
// bottom (south).
#pragma once
#include "engine/vmath.h"

#define LV_MAX_W 48
#define LV_MAX_H 96
#define LV_MAX_ZONES 6
#define LV_MAX_GATES 6
#define LV_MAX_SPAWN 32
#define LV_MAX_ITEMS 64
#define LV_MAX_WAVES 4
#define LV_MAX_WAVE_KINDS 4
#define LV_MAX_DYN 480          // bushes, tall grass, breakable crates, trampolines, targets of the tasks
#define LV_MAX_TARGETS 6        // (0.6) targets 'K' of a zone with the task "abbatti"
#define LV_MAX_TRACK 64         // (0.6) cells of the cart's track in a zone with the task "scorta" (the start 'k' included)
#define LV_MIN_TRACK 8          // ...and at least this many ':' cells
// Scenery drawn around the map (0.5.1): how much the play camera can show beyond the border
// walls, at 30 m with the players at the corners (see view/camera.cpp, CAM_OVER_*): sideways up to
// 14 m (at the top the framing is wider), 13 m to the north, 10 m to the south. Beyond that there is
// only flat ground and, towards the south (menus) and the north (end of map), a few far-off
// silhouettes. Sized for the pitch of 0.98; with the camera more from the side chosen in GRAFICA
// (0.5.6) and the group spread out, a little flat ground can show at the top corners.
#define LV_MARGIN_X 14          // scenery cells to the west and to the east
#define LV_MARGIN_N 13          // ...to the north
#define LV_MARGIN_S 10          // ...to the south
#define LV_CHUNK 8              // the static geometry is split into blocks of 8x8 cells
#define LV_MAX_CHUNKS ((LV_MAX_W + 2 * LV_MARGIN_X + LV_CHUNK - 1) / LV_CHUNK * ((LV_MAX_H + LV_MARGIN_N + LV_MARGIN_S + LV_CHUNK - 1) / LV_CHUNK))
#define LV_MAX_SCENERY 96       // pieces of the distant scenery: ground beyond the border and 24 m tiles (pyramids, hills...)
#define LV_MAX_DENS 8           // (0.7) dens 'V' of a map (the worm's arena on the Moon)...
#define LV_MAX_DEN_CELLS 12     // ...each of 1 to this many cells
#define LV_MAX_SPIRES 8         // (0.10) spires of an arena (Mercury's: where the winged messenger lands)
#define LV_MAX_DRAFTS 16        // (0.11) updrafts of a map (Jupiter: '^', each with its "corrente:" line)...
#define LV_MAX_DRAFT_CELLS 9    // ...each of 1 to this many cells
#define LV_MAX_SLIDES 8         // (0.12) blocks of the rings that slide along their groove (Saturn: the "blocco:" lines)

// Cells of the grid. What they look like depends on the map's style (level_mesh.cpp):
// for example the wall is sandstone in Piramidi and grey bricks in Muraglia.
enum CellType {
  C_VOID = 0,   // ' '  outside the map
  C_FLOOR,      // '.'  ground (sand, lawn, arena)
  C_PATH,       // ','  paved path
  C_WALL,       // '#'  high wall: cannot be climbed over
  C_TREE,       // 't'  tree (palm, pine...)
  C_ROCK,       // 'o'  boulder, ruin, broken column
  C_LOW,        // '='  low wall: can be jumped over, shots pass
  C_CRATE,      // 'c'  1 m block: can be climbed onto by jumping
  C_BREAK,      // 'x'  amphora or crate that breaks when hit, with a power-up inside (0.5.4); 'X' with a talisman, 'p' capsule with the explorer
  C_BUSH,       // '*'  bush: hides the players
  C_GRASS,      // '"'  tall grass, papyrus, bamboo: hides everyone
  C_WATER,      // '~'  water: cannot be crossed, not even by jumping; shots pass (flyers pass over it)
  C_TRAMP,      // 'T'  trampoline
  C_PLATFORM,   // 'P'  raised platform ('Q' with a talisman on top)
  C_GATE,       // 'G'  gate between two zones
  C_PIT,        // 'O'  cenote: deep pit; whoever ends up over it while on the ground falls in (0.5.1)
  C_TARGET,     // 'K'  (0.6) target of the task "abbatti" (cursed obelisk, totem): solid while it stands, then rubble
  C_DEN,        // 'V'  (0.7) den of the worm of the craters (Level::dens): like the water for whoever walks or jumps
                //      (it cannot be crossed nor stood on), shots and flyers pass over it
  // (0.9) Venus: the ground that burns (game/sim/lava.cpp). One walks on it as on the floor; whoever has
  // their feet on it burns, except Zolfo; the monsters of Venus walk on it as on the floor, those of the
  // other planets keep away from it like from a pit, even when pushed (BODY_HOT).
  C_LAVA,       // 'L'  lava: burns (LAVA_DPS)
  C_ACID,       // 'A'  acid: half speed and a slow burn (ACID_DPS)
  C_CRUST,      // 'l'  crust: floor, which burns like the lava while the lava rises (Game::flood)
  C_NTYPES
};
// (0.9) Lava, acid or crust: the ground that burns (Venus).
static inline bool cell_hot(int c) { return c == C_LAVA || c == C_ACID || c == C_CRUST; }
// Dynamic objects (they get squashed, break, bounce): their meshes are in the map's style, built
// by the view (level_mesh.cpp) and drawn by game_draw.cpp (origin on the ground at the centre of
// the cell, within the cell's metre).
// (0.6) DM_TARGET: a standing target of the task "abbatti" (cursed obelisk in Piramidi, a totem
// elsewhere), DM_TARGET_GLOW0..2 its glowing signs from dim to bright (the drawing pulses between
// them), DM_RUBBLE what is left when it is down.
enum { DM_BUSH = 0, DM_GRASS, DM_CRATE, DM_CRATE_TAL, DM_TRAMP, DM_TARGET, DM_TARGET_GLOW0, DM_TARGET_GLOW1, DM_TARGET_GLOW2, DM_RUBBLE,
       DM_COUNT };

// The worlds are the planets (17/10), in the order of the journey.
enum { WORLD_TERRA = 0, WORLD_LUNA, WORLD_MARTE, WORLD_VENERE, WORLD_MERCURIO, WORLD_GIOVE, WORLD_SATURNO,
       WORLD_URANO, WORLD_NETTUNO, NWORLDS };
// Map style ("stile:" line of the file): colours, walls, objects, scenery and music. The order
// stays that of 0.5 (game.cpp picks the music by index): Chichen Itza (0.5.1) took the place of
// Machu Picchu. What the rules know of each style is its row in MAP_STYLES (game/sim/registry.h).
// A new planet adds its styles at the end (0.7: the Moon's four, "stile: tranquillita"...).
enum { STYLE_PIRAMIDI = 0, STYLE_CHICHENITZA, STYLE_MURAGLIA, STYLE_COLOSSEO,
       STYLE_TRANQUILLITA, STYLE_CRATERI, STYLE_LATO_NASCOSTO, STYLE_TANA,      // 0.7, the Moon
       STYLE_DUNE, STYLE_CANYON, STYLE_POLO, STYLE_OLIMPO,                      // 0.8, Mars
       STYLE_CUPOLE, STYLE_VALLIS, STYLE_MAXWELL, STYLE_MAAT,                   // 0.9, Venus
       STYLE_RUPI, STYLE_TERMINATORE, STYLE_CAVITA, STYLE_CALORIS,              // 0.10, Mercury
       STYLE_FASCE, STYLE_AURORE, STYLE_OVALE, STYLE_MACCHIA,                   // 0.11, Jupiter
       STYLE_ANELLI, STYLE_ENCELADO, STYLE_ESAGONO, STYLE_CASSINI,              // 0.12, Saturn
       STYLE_ARIEL, STYLE_TITANIA, STYLE_MIRANDA, STYLE_VERONA,                 // 0.13, Uranus
       STYLE_DIAMANTI, STYLE_TRITONE, STYLE_MACCHIA_SCURA, STYLE_ABISSO,         // 0.14, Neptune
       NSTYLES };
// Map items: talisman (heals), bomb to pick up, power-up hidden in an 'x' crate (0.5.4: which one
// is decided when the crate breaks, see PW_* in game_int.h).
enum { IT_TALISMAN = 0, IT_BOMB = 1, IT_POWER = 2 };
// Monsters the maps can call in the waves, and bosses of the arenas, planet after planet (a new one
// goes at the end: the order is part of the game). Since 0.5.1 the runner (MO_SCORPIONE) is the
// scorpion and the shooter (MO_ARCIERE) the terracotta archer. Words of the map files, values and
// functions of each are its row in MONS or in BOSSES (game/sim/registry.h): the map loader reads
// from there the body radius of each kind and which ones fly (the maps with a mini-boss are checked
// for its size: 0.6, level_fits and the functions after it).
enum { MO_SCORPIONE = 0, MO_ARCIERE, MO_SCARABEO, MO_GUERRIERO,
       MO_PULCE, MO_TALPA, MO_SPUTASASSI, MO_GOLEM,                              // 0.7, the Moon
       MO_RAGNO, MO_SPUTASABBIA, MO_DIAVOLETTO, MO_ROVER,                        // 0.8, Mars
       MO_SALAMANDRA, MO_SPUTACIDO, MO_MOSCERINO, MO_TARTARUGA,                  // 0.9, Venus
       MO_LUCERTOLA, MO_CRISTALLO, MO_SCINTILLA, MO_GOLEM_FERRO,                 // 0.10, Mercury
       MO_ARIETE, MO_ANGUILLA, MO_MEDUSA, MO_BALENA,                             // 0.11, Jupiter
       MO_PATTINATORE, MO_FROMBOLIERE, MO_SCHEGGIA, MO_COLOSSO,                  // 0.12, Saturn
       MO_LUPO, MO_PINGUINO, MO_PIPISTRELLO, MO_TRICHECO,                        // 0.13, Uranus
       MO_SQUALO, MO_LANTERNA, MO_PIRANHA, MO_GRANCHIO, MO_TENTACOLO,            // 0.14, Neptune (the tentacles are the Kraken's)
       MO_NTYPES,
       MO_RIVALE = MO_NTYPES };                                                  // 0.15, Contro: the double of a hero (duel.cpp); not a kind of monster
enum { BOSS_NONE = -1, BOSS_GLADIATORE = 0,
       BOSS_VERME,                                                               // 0.7, the Moon: the worm of the craters
       BOSS_FOBOS_DEIMOS,                                                        // 0.8, Mars: Phobos and Deimos, one boss with two bodies
       BOSS_DRAGO,                                                               // 0.9, Venus: the lava dragon, it swims in the lava and flies
       BOSS_MESSAGGERO,                                                          // 0.10, Mercury: the winged messenger, it flies and lands on the spires
       BOSS_MACCHIA,                                                             // 0.11, Jupiter: the Great Red Spot, a hurricane with an eye that opens
       BOSS_GUARDIANO,                                                           // 0.12, Saturn: the Guardian of the Rings, its ring of blocks round it
       BOSS_YETI,                                                                // 0.13, Uranus: the methane yeti, it rolls and freezes
       BOSS_KRAKEN,                                                              // 0.14, Neptune: the Kraken, under the water; its tentacles are monsters
       NBOSSES };
// The step whoever walks climbs without jumping (PL_STEP in the game).
constexpr float LV_WALK_STEP = 0.36f;
// (0.11) The arena of a boss over the void (BossDef::ring, the Great Red Spot): in each of the 8 directions from its cell B,
// ground one walks on at most this far from it (the ring round the void: from there the shots of every hero reach it).
constexpr float LV_RING_NEAR = 6.0f;
// Zone tasks (0.6, "compito N:" line of the file): destroy the targets 'K' the monsters come from;
// hold out for task_secs seconds; escort the cart along its track (from 'k' along the ':' cells).
// The track cells are paved path (C_PATH) for the collisions: the track is in ZoneDef.
enum { TASK_NONE = 0, TASK_ABBATTI, TASK_RESISTI, TASK_SCORTA };

const float WALL_H = 1.6f, TREE_H = 3.0f, ROCK_H = 1.3f, LOW_H = 0.55f, CRATE_H = 1.0f;
const float PLAT_H = 0.8f, GATE_H = 1.7f, TRAMP_H = 0.15f, WATER_Y = -0.14f;
const float PIT_WATER_Y = -2.6f; // water at the bottom of the cenote (whoever falls in disappears under it)
const float BLOCK_ALL = 99.0f;   // "infinite" height: not even by jumping
const float TARGET_H = 2.4f;     // (0.6) a standing target, for lobbed shots (nobody gets on it: it stops like a wall)
const float FLY_H = 1.3f;        // flyers pass over everything that is lower
// Bodies for the collisions (last argument of level_push_out, level_body_ok and level_body_guard):
// BODY_WALK whoever walks, also when jumping (water always stops them); BODY_FLY whoever flies
// (only bumps into what is higher than FLY_H, passes over water and cenote); BODY_PIT, together
// with BODY_WALK, for whoever avoids the cenote like a wall (walking monsters, unless pushed; the
// explorer). false and true still count as "walk" and "fly". (0.9) BODY_HOT, together with BODY_WALK,
// for whoever keeps away from the lava, the acid and the crust like from a wall: the walkers of the other
// planets, always (pushed too), and the paths of whoever wants to avoid them (the bots).
enum { BODY_WALK = 0, BODY_FLY = 1, BODY_PIT = 2, BODY_HOT = 4 };
const float CRATE_HP = 50.0f, CAPSULE_HP = 3.0f * CRATE_HP;   // the explorer's capsule is a sturdier crate
// (0.6) Health of a target with one player in round 1: the game scales it when the zone starts
// (players in play, round of the planet: tasks.cpp).
const float TARGET_HP = 240.0f;

struct WaveDef {
  int nkinds;
  uint8_t kind[LV_MAX_WAVE_KINDS];     // MO_*
  uint8_t count[LV_MAX_WAVE_KINDS];
};

struct ZoneDef {
  int x0, z0, x1, z1;                  // extreme cells (inclusive)
  float wx0, wx1, wz0, wz1;            // outer edges in world coordinates
  int nwaves;
  WaveDef wave[LV_MAX_WAVES];
  int nspawn;
  int16_t spawn[LV_MAX_SPAWN][2];      // spawn cells of the monsters
  int entry_gate, exit_gate;           // entry and exit gate (-1 none)
  Vec3 start[4];                       // where the players (re)start in the zone
  // Task of the zone (0.6).
  int task;                            // TASK_*
  int task_secs;                       // TASK_RESISTI: seconds to hold out
  int ntargets;                        // TASK_ABBATTI: targets, as indices in dyn[]
  int16_t target[LV_MAX_TARGETS];
  int ntrack;                          // TASK_SCORTA: cells of the track in order, from the cart's start
  int16_t track[LV_MAX_TRACK][2];
};

// Swing gates (0.5.4; before, they sank into the ground): two leaves with their hinges at the two
// ends of the gate. They open by swinging 90 degrees towards the zone that opens them (from_zone:
// whoever plays in it sees them open towards themselves, and whoever is in front of the leaves is
// pushed away) and they close again behind the players when they are all in the next zone,
// slamming (on the side of from_zone, empty by then).
struct Gate {
  int x0, z0, x1, z1;                  // cells of the gate
  int from_zone;                       // it opens when this zone is clear
  bool horiz;                          // from west to east (the zones are to the north and to the south)
  float open;                          // 0 closed .. 1 open: leaves turned by gate_theta(open)
  float vel;                           // how much open changes every frame (game.cpp, update_gates)
  float mx, mz;                        // towards from_zone, perpendicular to the gate: the leaves open on that side
  float stop[2];                       // how far each leaf opens (1: fully; less if there is an obstacle)
};
#define GATE_LEAF_HALF 0.1f            // half the thickness of the leaves (for the pushes)
struct MapItem {
  uint8_t kind, zone;
  int16_t cx, cz;
  int16_t crate;                       // talisman or power-up inside a crate: index in dyn[], otherwise -1
  float y;                             // height of the surface it stands on
};
// hp: breakable crates and (0.6) targets of the tasks (C_TARGET); capsule 1: the explorer's capsule 'p'
struct DynCell { uint8_t type, zone, capsule; int16_t cx, cz; float hp; };
// (0.7) A den 'V' of the worm (the Moon's arena): a group of V cells that touch by a side (1 to
// LV_MAX_DEN_CELLS). Its centre on the ground (the average of the cells' centres), the radius of the
// circle as big as its cells (sqrt(cells / pi)), how many cells.
struct Den { Vec3 c; float r; int n; };
static inline float dyn_hp_max(const DynCell& d) { return d.type == C_TARGET ? TARGET_HP : (d.capsule ? CAPSULE_HP : CRATE_HP); }
// (0.11) An updraft of Jupiter: a group of cells '^' (floor for everything else) that touch by a side, 1 to
// LV_MAX_DRAFT_CELLS of them, in the order of their first cell (row by row from the north-west), and where it takes whoever
// enters it: the "corrente: X Z" line of the same order (level_parse checks it: on safe ground of another island across the
// void, in its zone, the way free). from: the middle of its cells on the ground; to: the landing point (the centre of that
// cell, on the ground); its cells.
struct Draft {
  Vec3 from, to;
  int zone, ncells;
  int16_t cell[LV_MAX_DRAFT_CELLS][2];
};

// (0.12) A block of the rings of Saturn ("blocco: X1 Z1 X2 Z2" line: the column and the row of its north-west cell at its two
// ends): a box of ice of 2 x 2 cells, SLIDE_H high (as a crate: one climbs onto it by jumping, straight shots stop on it, flyers
// pass over it), that slides along its groove from one end to the other and back. The way of its middle goes from a to b (on
// the same row or column); (x, z) is its middle now, v its speed along the way (towards b positive, m/s). state: SLIDE_REST
// still at an end (at: 0 at a, 1 at b), SLIDE_WARN about to go (it trembles, its groove lights up), SLIDE_GO on its way to the
// other end, SLIDE_HELD still for good in the arena of a boss until it calls them (slides_call); t the frames in the state; stuck the frames it has stood against somebody who has no way out; hit the monsters
// it has struck in this run (bits). How it moves is in slide.cpp; the collisions here take it where it is.
enum { SLIDE_REST = 0, SLIDE_WARN, SLIDE_GO, SLIDE_HELD };
const float SLIDE_H = CRATE_H, SLIDE_HALF = 1.0f;
constexpr int SLIDE_APART = 60;        // at the start of a zone they set off one after the other, this many frames apart
struct Slide {
  Vec3 a, b;
  float x, z, v;
  int zone, state, at, t, stuck;
  uint64_t hit;
};

struct Level {
  char name[40];                       // name shown in the menus
  char id[24];                         // file name (without .txt)
  int world, boss, style;
  int miniboss;                        // (0.6) "miniboss:" line: MO_* of the giant monster that ends the map, -1 none
  int W, H;
  uint8_t cell[LV_MAX_H][LV_MAX_W];
  int8_t zone[LV_MAX_H][LV_MAX_W];     // -1 outside the zones
  int16_t dyn_at[LV_MAX_H][LV_MAX_W];  // index in dyn[] or -1
  int8_t gate_at[LV_MAX_H][LV_MAX_W];  // gate of the G cell or -1
  int nzones;
  ZoneDef zones[LV_MAX_ZONES];
  int ngates;
  Gate gates[LV_MAX_GATES];
  int nitems;
  MapItem items[LV_MAX_ITEMS];
  int ndyn;
  DynCell dyn[LV_MAX_DYN];
  int16_t capsule_dyn;                 // capsule with the explorer: index in dyn[], -1 if the map has none
  Vec3 boss_pos;
  int ndens;                           // (0.7) dens 'V', in the order of the grid (the first cell from the north-west)
  Den dens[LV_MAX_DENS];
  // (0.8) Sand storms of the map ("tempesta: OGNI DURATA" line, or the default of its style, MapStyleDef):
  // one every storm_every seconds (+-5, the first one after half of it), the wind blowing for storm_len
  // seconds after the 3 seconds of the announcement; 0: none (the Earth, the Moon, the arenas).
  int storm_every, storm_len;
  // (0.9) The lava that rises on the map ("piena: OGNI DURATA" line, or the default of its style): one every
  // flood_every seconds (+-5, the first one after half of it), the crust being lava for flood_len seconds after
  // the 3 seconds of the announcement; 0: none (the Earth, the Moon, Mars, the arena of Venus, where the
  // dragon makes it rise). hot_cells: how many cells of lava, acid and crust the map has (0: none).
  int flood_every, flood_len;
  int hot_cells;
  // (0.10) The sun that burns on the map ("sole: OGNI DURATA" line, or the default of its style): one every sun_every
  // seconds (+-5, the first one after half of it), the flare lasting sun_len seconds after the 3 seconds of the
  // announcement; 0: none (the Earth, the Moon, Mars, Venus, the arena of Mercury, where the boss calls it). The cells
  // 'n', in the shade for ever (the night side of the Terminator): floor for everything else, but the flare never burns
  // there (bit cx of row cz; night_cells: how many, 0 none).
  int sun_every, sun_len;
  int night_cells;
  uint8_t night[LV_MAX_H][(LV_MAX_W + 7) / 8];
  // (0.10) The spires of an arena whose boss lands on them (BossDef::spires: the winged messenger of Mercury): the groups
  // of 1 to 9 cells of wall, at most 3 x 3, standing free in the zone (two cells of the arena round them: the first ground of
  // the zone one walks on, the second no wall), in the order of the grid; their centre on the ground and the radius of the
  // circle round them (half the diagonal of their box). Only for those arenas (0 elsewhere).
  int nspires;
  Vec3 spire[LV_MAX_SPIRES];
  float spire_r[LV_MAX_SPIRES];
  // (0.11) The gusts of Jupiter on the map ("raffica: OGNI DURATA" line, or the default of its style): one every gust_every
  // seconds (+-5, the first one after half of it), the wind blowing gust_len seconds after the 2 seconds of the announcement;
  // 0: none (the other planets, the arena of Jupiter, where the boss calls them: gust_call).
  int gust_every, gust_len;
  // (0.11) The updrafts of the map ('^' and their "corrente:" lines; Draft above): how many, each one, and the updraft of every
  // cell (its index plus one, 0 none: a Level cleared to zero has none).
  int ndrafts;
  Draft drafts[LV_MAX_DRAFTS];
  uint8_t draft_at[LV_MAX_H][LV_MAX_W];
  // (0.13) The slick ice of Uranus: the cells 'i' (floor for everything else; whoever walks on them with the feet on the ground keeps
  // sliding: on_ice, player.cpp), at least two cells from every hole. bit cx of row cz; ice_cells: how many, 0 none.
  int ice_cells;
  uint8_t ice[LV_MAX_H][(LV_MAX_W + 7) / 8];
  // (0.14) The sea currents of Neptune: the cells '>' '<' 'u' 'd' (floor for everything else), at least FLOW_OFF cells from every
  // hole. flow: FLOW_* of every cell, 0 none; flow_cells: how many. The tide ("marea: OGNI" line, or the default of the style): every
  // tide_every seconds (+-5) all the currents of the map turn round; 0: never by themselves. tide_held: they stand still until
  // somebody starts them (the arena of the Kraken: tide_call).
  int flow_cells, tide_every;
  bool tide_held;
  bool duel;                    // (0.15) an arena of Contro ("contro: si"): no monsters, the starts 1-2 and 3-4 are the bases of the two teams
  uint8_t flow[LV_MAX_H][LV_MAX_W];
  // (0.12) The blocks that slide ("blocco:" lines, in their order): how many, each one (Slide above).
  int nslides;
  Slide slide[LV_MAX_SLIDES];
};
// (0.10) Is the cell (cx, cz) in the shade for ever (a cell 'n')? Outside the grid no.
static inline bool level_night(const Level* L, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < L->W && cz < L->H && ((L->night[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}
// (0.13) No hole within this many cells of slick ice (level_parse).
const int ICE_OFF = 2;
// (0.13) Is the cell (cx, cz) slick ice (a cell 'i')? Outside the grid no.
static inline bool level_ice(const Level* L, int cx, int cz) {
  return L->ice_cells > 0 && cx >= 0 && cz >= 0 && cx < L->W && cz < L->H && ((L->ice[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}
// (0.14) The way of a sea current (Level::flow): east, west, north, south; none within FLOW_OFF cells of a hole (level_parse).
enum { FLOW_NONE = 0, FLOW_E, FLOW_O, FLOW_N, FLOW_S };
const int FLOW_OFF = 2;
static inline int level_flow(const Level* L, int cx, int cz) {
  return L->flow_cells > 0 && cx >= 0 && cz >= 0 && cx < L->W && cz < L->H ? (int)L->flow[cz][cx] : FLOW_NONE;
}
// (0.11) The updraft of the cell (cx, cz): its index in Level::drafts, -1 none (and outside the grid).
static inline int level_draft(const Level* L, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < L->W && cz < L->H ? (int)L->draft_at[cz][cx] - 1 : -1;
}

// Reads a map from the text. false (with the reason in err) if the text is not valid.
bool level_parse(Level* L, const char* text, char* err, int errlen);
// Puts crates and gates back as at the start of the map (z < 0) or only those of zone z.
void level_reset_dynamic(Level* L, int z);
// Gate leaves (0.5.4): how far leaf side is turned (radians, from 0 closed to pi/2 open). The
// motion (it starts slowly, slams when closing) is done by update_gates on open.
static inline float gate_theta(const Gate& gt, int side) {
  float o = gt.open < gt.stop[side] ? gt.open : gt.stop[side];
  if (o < 0.0f) o = 0.0f;
  return D_HALF_PI * o;
}
// Leaf side (0: at end u0, that is west or north; 1: at the other one) of gate gi turned by
// theta: hinge (on the ground), direction from the hinge to the tip and length (from the hinge to
// the centre of the gate). closed: the direction when closed (from the hinge towards the centre
// of the gate).
void level_gate_leaf(const Level* L, int gi, int side, float theta, Vec3* hinge, Vec3* dir, float* len, Vec3* closed = 0);

static inline Vec3 cell_center(const Level* L, int cx, int cz) {
  return v3((float)cx - (float)L->W * 0.5f + 0.5f, 0.0f, (float)cz - (float)L->H + 0.5f);
}
// Cell that contains (x, z); false if outside the grid.
bool level_cell(const Level* L, float x, float z, int* cx, int* cz);
int level_type_at(const Level* L, float x, float z);   // C_VOID outside the grid
// Height of the cell's obstacles for the various uses (they take crates and gates into account):
float level_walk_top(const Level* L, int cx, int cz);  // for walkers (99 = never: water too)
float level_stand_top(const Level* L, int cx, int cz); // surface one stands on (water and fences: 0)
float level_shot_top(const Level* L, int cx, int cz);  // for straight shots and sight
float level_solid_top(const Level* L, int cx, int cz); // true height (lobbed shots)
// (0.12) The true height of what stands at the point (x, z): the cell's (level_solid_top), or the block that slides there now.
float level_top_at(const Level* L, float x, float z);
// (0.12) The block that slides over the point (x, z) now, r metres round it too: its index in Level::slide, -1 none.
int level_slide_at(const Level* L, float x, float z, float r);
// (0.12) Is the point (x, z) on the way of a block (from one end to the other, r metres round it too)? Its index, -1 none.
int level_slide_way(const Level* L, float x, float z, float r);
// Height on which someone rests with their feet at height feet, climbing steps up to step.
float level_ground(const Level* L, float x, float z, float feet, float step);
// Does the cell stop the body (BODY_*) with its feet at height feet that climbs steps up to step?
// Outside the grid everything stops.
bool level_blocks(const Level* L, int cx, int cz, float feet, float step, int body);
// Pushes a circle of radius r with its feet at height feet out of the obstacles. It never pushes
// it into a cell that stops it: if the centre is inside an obstacle it exits from the nearest side
// that faces a free cell, and if there is none it stays where it is (level_body_guard handles it).
void level_push_out(const Level* L, float* x, float* z, float feet, float r, float step, int body);
// Does the circle of radius r at (x, z) touch no cell that stops the body?
bool level_body_ok(const Level* L, float x, float z, float feet, float r, float step, int body);
// Final guard of every move (0.5.1), to be called after level_push_out and the other pushes:
// if at (*x, *z) the body touches an obstacle it tries (*x, oz), then (ox, *z) (sliding along the
// walls), otherwise it goes back to (ox, oz). true if the new position was taken as it was.
bool level_body_guard(const Level* L, float ox, float oz, float* x, float* z, float feet, float r, float step, int body);
// Cenote: is the point (x, z) over a pit cell? (Whoever stands on it on the ground falls in.)
bool level_pit_at(const Level* L, float x, float z);
// Does a cell of the cenote come within r of the point (x, z)?
bool level_pit_near(const Level* L, float x, float z, float r);
// (0.7) The den 'V' whose cells contain the point (x, z): its index in Level::dens, -1 if none.
int level_den_at(const Level* L, float x, float z);
// (0.7) A hole in the ground under (x, z): a pit 'O' or a den 'V' (what lands there falls in).
static inline bool level_hole_at(const Level* L, float x, float z) { return level_pit_at(L, x, z) || level_den_at(L, x, z) >= 0; }
// (0.11) The updraft whose cells contain (x, z): its index in Level::drafts, -1 none.
int level_draft_at(const Level* L, float x, float z);
// First obstacle for a straight shot from a to b: true if there is one, with the fraction of the
// path and the cell.
bool level_trace(const Level* L, Vec3 a, Vec3 b, float* t, int* hcx, int* hcz);
static inline bool level_blocked(const Level* L, Vec3 a, Vec3 b) { float t; int x, z; return level_trace(L, a, b, &t, &x, &z); }
// True if a walking (or flying) monster cannot go in a straight line from a to b (walkers also
// avoid the cenote; (0.9) with BODY_HOT in extra, the lava, the acid and the crust too).
bool level_walk_blocked(const Level* L, Vec3 a, Vec3 b, bool flying, int extra = 0);
// (0.9) The kind of cell under (x, z) (C_VOID outside the grid) is lava, acid or crust?
static inline bool level_hot_at(const Level* L, float x, float z) { return cell_hot(level_type_at(L, x, z)); }
// Zone of the cell that contains (x, z), -1 if none.
int level_zone_at(const Level* L, float x, float z);
// (0.6) Where a big walker passes: the gladiator and the mini-bosses on foot walk on a grid of
// nodes half a metre apart (FIT_CELL: 2 per cell, row by row from the north-west corner of the
// map), and the maps with a mini-boss are checked on the same grid, so that what the map check
// promises is what the game does. `off` says where the nodes are in their half-metre squares:
//  - FIT_MID, in the middle: the gladiator's, since 0.5.1;
//  - FIT_EDGE, on the north-west corner, that is on the edges and in the centres of the cells: the
//    mini-bosses'. A passage two cells wide has a row of these nodes right in its middle, one
//    metre from both sides, where the royal scorpion (0.80 m of radius) and the general (0.91)
//    fit. With the nodes in the middle of the squares (as at first) the nearest ones were 0.75 m from a
//    side: every passage two cells wide was closed for them.
// Does a walker of radius r fit at (x, z): inside the zone, touching no cell that stops whoever
// walks (the cenote too)?
constexpr float FIT_CELL = 0.5f, FIT_MID = 0.5f, FIT_EDGE = 0.0f;
// (0.9) body: the walker's (BODY_WALK | BODY_PIT, with BODY_HOT for the walkers of the other planets: see
// monster_walk_body in registry.h).
bool level_fits(const Level* L, int zone, float x, float z, float r, int body = BODY_WALK | BODY_PIT);
static inline Vec3 level_fit_node(const Level* L, int n, float off) {
  return v3(-(float)L->W * 0.5f + ((float)(n % (L->W * 2)) + off) * FIT_CELL, 0.0f, -(float)L->H + ((float)(n / (L->W * 2)) + off) * FIT_CELL);
}
// The node nearest to (x, z); -1 outside the grid.
int level_fit_at(const Level* L, float off, float x, float z);
// grid[2W * 2H]: 1 for the nodes where it fits, 0 for the others.
void level_fit_grid(const Level* L, int zone, float r, float off, uint8_t* grid, int body = BODY_WALK | BODY_PIT);
// Marks with 2 the connected part of the grid that contains node `from` (steps to the 8 neighbours,
// never cutting the corner of a node where it does not fit); from < 0: the largest part (the first
// one from the north-west between equals). Returns how many nodes it has (0: none). queue: room for
// 2W * 2H numbers.
int level_fit_part(const Level* L, uint8_t* grid, int from, uint16_t* queue);
// Is there a node of the marked part (2) within `reach` of (x, z)?
bool level_fit_near(const Level* L, const uint8_t* grid, float off, float x, float z, float reach);
// Mini-boss on foot: its radius, and how near to the centre of a cell (or, in the game, to a hero)
// one of the nodes of its part must be for it to hit whoever stands there: MINIBOSS_REACH. The map
// check (level_parse): on the FIT_EDGE grid of the last zone for its radius, with the task's targets
// down and the crates whole, every cell one walks on at ground level has a node of the largest part
// within MINIBOSS_REACH of its centre. A mini-boss that flies needs no check.
constexpr float MINIBOSS_REACH = 1.6f;
float level_miniboss_r(int type);
// (0.6) Cart's track of zone z: the point s metres from the start (clamped to the track) and the
// direction the cart moves in there; the length of the track in metres (0 if the zone has none).
Vec3 level_track_point(const Level* L, int z, float s, Vec3* dir);
static inline float level_track_len(const Level* L, int z) { return L->zones[z].ntrack > 1 ? (float)(L->zones[z].ntrack - 1) : 0.0f; }

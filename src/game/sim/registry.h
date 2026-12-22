// The registry of the planets (0.7): what the rules know about every planet, map style, monster
// and boss, one row each (the tables are in game/sim/worlds/registry.cpp; the functions the rows
// point to are in the file of their planet: game/sim/worlds/terra.cpp...). Nothing else in
// game/sim switches on a kind: the map loader takes the words of the map files from here, the game
// takes values and functions, the bots take what they need to know to keep away.
//  - a planet: its row in WORLDS (the id is WORLD_* in level.h);
//  - a map style: an id STYLE_* in level.h and its row in MAP_STYLES;
//  - a monster: an id MO_* in level.h, its row in MONS and its functions in the planet's file;
//  - a boss: an id BOSS_* in level.h, its row in BOSSES and its functions in the planet's file.
// How to add the rules of a planet: docs/pianeti/regole.md.
#pragma once
#include "game/sim/level.h"

struct Game;
struct Monster;

// --- planets ----------------------------------------------------------------------------------

struct WorldDef {
  const char* word;        // "mondo:" line of the map files
  const char* name;        // in capitals, for the menus and the log (N_)
  float gravity;           // m/s^2: jumps, lobbed shots, bombs, particles (grav() in game_int.h)
  // (0.7) What is special on the planet, in a few words (N_; "": nothing): the small line of the big
  // message at the start of its maps (not of the arena), in place of "pronti... via!".
  const char* hint;
};
extern const WorldDef WORLDS[NWORLDS];
int world_by_word(const char* s);          // WORLD_* of that word, -1 if there is none
// "TERRA", "LUNA"... as before the registry: WORLD_NAMES[w] is WORLDS[w].name.
struct WorldNames { const char* operator[](int w) const { return WORLDS[w].name; } };
inline constexpr WorldNames WORLD_NAMES{};

// --- map styles -------------------------------------------------------------------------------

// A map without a "stile:" line takes the style of its planet marked STYLE_DEF_MAP, an arena the
// one marked STYLE_DEF_ARENA (style_default).
enum { STYLE_DEF_NONE = 0, STYLE_DEF_MAP, STYLE_DEF_ARENA };
struct MapStyleDef {
  const char* word;        // "stile:" line of the map files
  uint8_t world;           // its planet (WORLD_*)
  uint8_t dflt;            // STYLE_DEF_*
  // From the end of a gate's passage to the hinge of the leaf: the leaf, even when open, stays
  // clear of the pillar next to the gate (build_gate_frame in level_mesh.cpp).
  float gate_hinge;
  uint8_t gate_dust;       // PC_*: the dust raised by a gate that slams
  // The task "abbatti" is announced naming its targets as they are in this style (cursed obelisks,
  // totems...): big line and small line (N_).
  const char* targets_come[2];
  // (0.7) The escort of the task "scorta" as it is in this style (the cart, the rover): its
  // announcement and the message when it arrives (with monsters still around), big line and small
  // line (N_). Its label in the HUD and its look are the view's (StyleInfo, Style::escort).
  const char* escort_come[2];
  const char* escort_done[2];
  // (0.7) The pits 'O' of this style: the cenote has water at the bottom (whoever falls in splashes),
  // a crevasse is dry (dust of colour pit_dust, PC_*). The sound (SoundId), the word that rises
  // where one falls in and the big line of the message (with "%d", the player: N_); (0.8) its name in
  // the log, in Italian and never translated, (0.9) with its article ("caduto ...": nel cenote, nel
  // crepaccio, nel burrone, nella voragine).
  bool pit_water;
  uint8_t pit_dust;
  int pit_sound;
  const char* pit_word;
  const char* pit_fall;
  const char* pit_name;
  // (0.8) Sand storms on the maps of this style that have no "tempesta:" line (Level::storm_every,
  // storm_len): one every storm_every seconds (+-5), the wind blowing for storm_len seconds; 0: none
  // (the Earth, the Moon; on Mars the dunes, the canyon and the pole have them, the arena does not).
  int storm_every, storm_len;
  // (0.9) The lava that rises on the maps of this style that have no "piena:" line (Level::flood_every,
  // flood_len): one every flood_every seconds (+-5), the crust being lava for flood_len seconds; 0: none (the
  // Earth, the Moon, Mars; on Venus the domes and the valley often, Maxwell more rarely, the arena never:
  // there the dragon makes it rise, lava_rise).
  int flood_every, flood_len;
  // (0.10) The sun that burns on the maps of this style that have no "sole:" line (Level::sun_every, sun_len): one flare
  // every sun_every seconds (+-5), lasting sun_len seconds; 0: none (the Earth, the Moon, Mars, Venus; on Mercury the
  // cliffs, the terminator and the hollows, not the arena: there the messenger calls it, sun_flare).
  int sun_every, sun_len;
  // (0.10) No push carries a hero into a hole ('O', 'V') on the maps of this style (push_falls: Mercury, its cracks), not even
  // the body of the boss that shoves whoever is in it (boss_shove in player.cpp); false: as before (on the Moon a shock wave
  // can push a hero into a crevasse, and everywhere the body of a boss: docs/PIANO.md, with a new reference).
  bool pit_guard;
  // (0.11) The gusts of Jupiter on the maps of this style that have no "raffica:" line (Level::gust_every, gust_len): one
  // every gust_every seconds (+-5), the wind blowing gust_len seconds; 0: none (the other planets; on Jupiter the belts, the
  // auroras and the white oval have them, the arena does not: there the Great Red Spot calls them, gust_call).
  int gust_every, gust_len;
  // (0.11) The holes 'O' of this style are the void of the clouds of Jupiter: one swims in it as in the lava (Monster::under,
  // Boss::under: mon::swim and the attrezzi of the lava, monsters_int.h), the view draws the sea of clouds under the islands.
  bool pit_clouds;
  // (0.14) The tide of Neptune on the maps of this style that have no "marea:" line (Level::tide_every): every so many seconds (+-5) all
  // the currents turn round; 0: never (the other planets; in the arena of the Kraken it is he who starts them).
  int tide_every = 0;
};
extern const MapStyleDef MAP_STYLES[NSTYLES];
int style_by_word(const char* s);          // STYLE_* of that word, -1 if there is none
int style_default(int world, bool arena);  // without a "stile:" line (a planet with no styles yet: those of the Earth)
// The row of style s (STYLE_*; out of range the first one).
static inline const MapStyleDef& map_style(int s) { return MAP_STYLES[s >= 0 && s < NSTYLES ? s : 0]; }

// --- monsters ---------------------------------------------------------------------------------

struct MonDef {
  const char* name;        // for the log
  // Words of the map files ("zona N:" and "miniboss:" lines): singular, plural and up to two old
  // words that still work in hand-made maps (0: none).
  const char* word;
  const char* plural;
  const char* alias[2];
  uint8_t world;           // its planet (WORLD_*)
  float hp, speed, dmg;    // in round 1 (the rounds: diff_hp, diff_speed, diff_dmg)
  float r, h;              // body: radius and height
  bool flying;             // it flies over water, cenotes and what is lower than FLY_H
  // Defeated: experience for the team, chance in hundredths of leaving a power-up, colour of its
  // pieces (PC_*), screen shake (0: none).
  int xp, drop_pct;
  uint8_t col;
  float shake;
  float push;              // how much the pushes of the hits move it (1: as they are)
  int spawn_cd;            // frames before the next monster of the wave comes out, after one of these
  int cd, cd_rand;         // first pause before it attacks: cd frames, plus up to cd_rand - 1 at random (0: none)
  // For the bots: how much one of these counts among the monsters around, and the distance under
  // which they back off from it (0: only the one that suits their weapon).
  int threat;
  float bot_keep;
  void (*update)(Game& g, Monster& m, int k);     // one step of monster k (it is alive and has risen)
  // Mini-boss, the giant version that ends a map ("miniboss:" line). elite_hp_k: its health as a
  // multiple of the monster's (0: this kind has no mini-boss); its name, its announcement (big line
  // and small line) and the big line when it is beaten (N_); one step of it.
  float elite_hp_k;
  const char* elite_name;
  const char* elite_come[2];
  const char* elite_won;
  void (*elite_update)(Game& g, Monster& m, int k);
  // (0.8) The damage it really takes from a hit of dmg (0: all of it): Mars's rover stunned against a
  // wall takes more. Called by damage_monster for the monster and for its mini-boss.
  float (*hurt)(const Game& g, const Monster& m, float dmg);
  // (0.9) It walks on the lava, the acid and the crust as on the floor, and does not burn (the monsters of
  // Venus); false: on foot it keeps away from them like from a pit, even when pushed (BODY_HOT).
  bool hot;
  // (0.9) What it leaves when it is defeated (0: nothing; the gnats of Venus their cloud of sulfur). Called
  // by the common code when it falls (shots, bombs, burns, a pit), not when it runs away.
  void (*defeated)(Game& g, const Monster& m);
  // (0.11) It flies with the wind: the gusts of Jupiter carry it (the jellyfish), never out over the void (gust_carries in
  // storm.cpp, through mon::move). false: the gusts leave it alone (the walkers, the other flyers).
  bool windborne;
  // (0.14) Neptune. guard: the damage it really takes from a hit of dmg by hero `owner` (-1: nobody), for whoever has a side that
  // stops the blows (the armoured crab, from in front); applied before hurt; 0: none. undrifted: no current drags it (the shark, that
  // rides them, the crab, well planted). planted: it stays where it came out and nothing moves it (the tentacle).
  float (*guard)(const Game& g, const Monster& m, float dmg, int owner) = 0;
  bool undrifted = false;
  bool planted = false;
};
extern const MonDef MONS[MO_NTYPES + 1];   // (0.15) the last one: MO_RIVALE, the double of a hero in Contro
int monster_by_word(const char* s);        // MO_* of that word (singular, plural or old), -1 if there is none
static inline bool monster_elite_ok(int type) { return type >= 0 && type < MO_NTYPES && MONS[type].elite_hp_k > 0.0f; }
// (0.9) The body of a walker of that kind for the collisions and the paths (BODY_*): the walkers of the other
// planets keep away from the lava, the acid and the crust of Venus.
static inline int monster_walk_body(int type) { return BODY_WALK | BODY_PIT | (MONS[type].hot ? 0 : BODY_HOT); }
// "SCORPIONE REALE"... as before the registry (N_; NULL for the kinds that have none):
// MINIBOSS_NAME[type] is MONS[type].elite_name.
struct MinibossNames { const char* operator[](int type) const { return MONS[type].elite_name; } };
inline constexpr MinibossNames MINIBOSS_NAME{};

// --- bosses -----------------------------------------------------------------------------------

struct BossDef {
  const char* word;        // "boss:" line of the map files
  const char* name;        // for the log
  uint8_t world;           // its planet (WORLD_*)
  float r, h;              // body: radius, and up to which height the shots find it
  float hp;                // health alone in round 1 (times 0.5 + 0.5 per player, times the round)
  // It enters its arena: g.boss is cleared and already has type, alive and health (boss_start).
  // (0.7) While Boss::under is set it is under the ground: shots, bombs and specials pass, nobody
  // bumps into it, the bots and the rockets leave it alone (as with Monster::under).
  void (*start)(Game& g);
  void (*update)(Game& g);                          // every step of the game in its map, also after its defeat
  bool (*force_act)(Game& g, int act);              // tests: it starts that action of its own at once (false: it cannot)
  float (*hurt)(const Game& g, float dmg);          // the damage it really takes from a hit of dmg (0: all of it)
  bool (*on_lane)(const Game& g);                   // is it running along the lane marked on the ground (MK_LANE)? (0: never)
  // (0.9) It lives in the lava of its arena and comes out onto the shore near the heroes (the dragon): where the arena
  // has lava, every cell one stands on must be at most this many metres from a shore of it, or the map is refused
  // (level_parse). 0: no such need.
  float shore;
  // (0.10) It lands on the spires of its arena (the winged messenger): the arena must have at least this many (free
  // standing groups of wall with two cells of the arena round them, Level::spire), or the map is refused (level_parse). 0: no
  // such need.
  int spires;
  // (0.10) Frames from its defeat to "MAPPA COMPLETATA!" (Boss::dead_t counts them; less than 1000): its big message (and its
  // small line: what the defeat brings, "Lesto si unisce a voi!") stays on the screen and its fall is seen, then the map is
  // won. Meanwhile the team has won already (boss_waits: whoever falls does not make the zone start again), no other big
  // message waits for it and the sun goes down (sun.cpp). 0: "MAPPA COMPLETATA!" in the same step, as before (the bosses of
  // the Earth, the Moon, Mars and Venus: their message is covered; docs/PIANO.md, for every boss at 1.0).
  int done_wait;
  // (0.11) It hovers over the void in the middle of its arena (the Great Red Spot): its cell B and every cell within this many
  // metres of it must be the void (O), and in each of the 8 directions from B ground one walks on within LV_RING_NEAR metres of
  // it (the ring of islands round it, from where everybody's shots reach it), or the map is refused (level_parse). 0: no such
  // need.
  float ring;
  bool calls_tide = false;  // (0.14) the currents of its arena stand still until it starts them (the Kraken: tide_call)
};
extern const BossDef BOSSES[NBOSSES];
int boss_by_word(const char* s);           // BOSS_* of that word, BOSS_NONE if there is none

// The words of the map files, for the messages of the map loader ("scorpione, arciere..."): what
// (REG_*) of planet world: its styles, its monsters, those with a mini-boss, its bosses (a planet that
// has none of them yet, or world < 0: those of every planet); REG_WORLDS the planets that already have
// a map style. Returns out.
enum { REG_WORLDS = 0, REG_STYLES, REG_MONSTERS, REG_MINIBOSSES, REG_BOSSES };
const char* registry_words(char* out, int n, int what, int world);

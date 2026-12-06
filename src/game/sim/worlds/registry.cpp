// The registry of the planets (0.7, see game/sim/registry.h): the tables of the planets, of the
// map styles, of the monsters and of the bosses. A new planet adds its rows here (in the order of
// its ids in level.h) and its functions in a file of its own next to this one.
#include "game/sim/game_int.h"
#include "game/sim/worlds/terra.h"
#include <stdio.h>
#include <string.h>

// Planets, in the order of the journey (WORLD_*). Until a planet arrives with its own rules its
// gravity is the Earth's.
const WorldDef WORLDS[NWORLDS] = {
  // word        name            gravity
  { "terra",     N_("TERRA"),    22.0f },
  { "luna",      N_("LUNA"),     22.0f },
  { "marte",     N_("MARTE"),    22.0f },
  { "venere",    N_("VENERE"),   22.0f },
  { "mercurio",  N_("MERCURIO"), 22.0f },
  { "giove",     N_("GIOVE"),    22.0f },
  { "saturno",   N_("SATURNO"),  22.0f },
  { "urano",     N_("URANO"),    22.0f },
  { "nettuno",   N_("NETTUNO"),  22.0f },
};

// Map styles (STYLE_*): word, planet, the default of which maps, gates (hinge, dust), the
// announcement of the task "abbatti". Its targets are cursed obelisks in the Piramidi maps and
// totems in the others (what level_mesh.cpp draws). The turret of Muraglia reaches further into the
// passage of a gate, the pillar of Colosseo less.
const MapStyleDef MAP_STYLES[NSTYLES] = {
  { "piramidi",    WORLD_TERRA, STYLE_DEF_MAP,   0.18f, PC_SAND,
    { N_("ABBATTETE GLI OBELISCHI!"), N_("chiamano i mostri finché restano in piedi") } },
  { "chichenitza", WORLD_TERRA, STYLE_DEF_NONE,  0.22f, PC_EARTH,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") } },
  { "muraglia",    WORLD_TERRA, STYLE_DEF_NONE,  0.34f, PC_STONE,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") } },
  { "colosseo",    WORLD_TERRA, STYLE_DEF_ARENA, 0.12f, PC_SAND,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") } },
};

// Monsters (MO_*). Every row, in the order of MonDef:
//   name for the log; words of the map files: singular, plural, old words; planet;
//   health, speed, damage; body radius and height; flies;
//   defeated: experience, power-up chance (hundredths), colour of the pieces, screen shake; push factor;
//   frames to the next spawn of the wave; first pause, plus up to this many frames at random;
//   bots: weight among the monsters around, distance they keep from it; its step;
//   mini-boss: health factor (0: none), name, its announcement (big and small line), the big line
//   when it is beaten, its step.
// The experience is a tenth of the health, rounded.
const MonDef MONS[MO_NTYPES] = {
  // The Earth. Since 0.5.1 the runner is the scorpion and the shooter the terracotta archer: the
  // old words (sciacallo, lama) still work in hand-made maps.
  { "scorpione", "scorpione", "scorpioni", { "sciacallo", "sciacalli" }, WORLD_TERRA,
    70.0f, 3.4f, 18.0f, 0.42f, 1.0f, false,
    7, 5, PC_SCORPION, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.5f, terra::scorpion,
    14.0f, N_("SCORPIONE REALE"), { N_("ARRIVA LO SCORPIONE REALE!"), N_("battetelo per finire la mappa") },
    N_("SCORPIONE REALE SCONFITTO!"), terra::royal_scorpion },
  { "arciere di terracotta", "arciere", "arcieri", { "lama", 0 }, WORLD_TERRA,
    50.0f, 2.3f, 14.0f, 0.42f, 0.8f, false,
    5, 5, PC_CLAY, 0.0f, 1.0f,
    14, 50, 40,
    1, 0.0f, terra::archer,
    0.0f, 0, { 0, 0 }, 0, 0 },
  { "scarabeo", "scarabeo", "scarabei", { 0, 0 }, WORLD_TERRA,
    18.0f, 4.4f, 6.0f, 0.26f, 0.5f, true,
    2, 2, PC_SCARAB, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, terra::scarab,
    40.0f, N_("SCARABEO D'ORO"), { N_("ARRIVA LO SCARABEO D'ORO!"), N_("battetelo per finire la mappa") },
    N_("SCARABEO D'ORO SCONFITTO!"), terra::golden_scarab },
  { "guerriero di terracotta", "guerriero", "guerrieri", { 0, 0 }, WORLD_TERRA,
    280.0f, 2.1f, 28.0f, 0.48f, 1.8f, false,
    28, 12, PC_CLAY, 0.12f, 0.35f,
    14, 30, 0,
    2, 0.0f, terra::warrior,
    6.0f, N_("GENERALE DI TERRACOTTA"), { N_("ARRIVA IL GENERALE!"), N_("battetelo per finire la mappa") },
    N_("GENERALE SCONFITTO!"), terra::general },
};

// Bosses (BOSS_*). Every row, in the order of BossDef: word of the "boss:" line; name for the log;
// planet; body radius, height up to which the shots find it; health alone in round 1; start, step,
// test hook, damage taken, running along its lane.
const BossDef BOSSES[NBOSSES] = {
  { "gladiatore", "gladiatore gigante", WORLD_TERRA, 1.25f, 4.5f, 4200.0f,
    terra::gladiator_start, terra::gladiator_update, terra::gladiator_force_act, terra::gladiator_hurt, terra::gladiator_on_lane },
};

int world_by_word(const char* s) {
  for (int k = 0; k < NWORLDS; ++k)
    if (!strcmp(s, WORLDS[k].word)) return k;
  return -1;
}

int style_by_word(const char* s) {
  for (int k = 0; k < NSTYLES; ++k)
    if (!strcmp(s, MAP_STYLES[k].word)) return k;
  return -1;
}

int style_default(int world, bool arena) {
  const int want = arena ? STYLE_DEF_ARENA : STYLE_DEF_MAP;
  for (int pass = 0; pass < 2; ++pass)                 // the one of its planet, otherwise the Earth's
    for (int k = 0; k < NSTYLES; ++k)
      if (MAP_STYLES[k].dflt == want && MAP_STYLES[k].world == (pass == 0 ? world : (int)WORLD_TERRA)) return k;
  return 0;
}

int monster_by_word(const char* s) {
  for (int k = 0; k < MO_NTYPES; ++k) {
    const MonDef& d = MONS[k];
    if (!strcmp(s, d.word) || !strcmp(s, d.plural)) return k;
    for (const char* a : d.alias)
      if (a && !strcmp(s, a)) return k;
  }
  return -1;
}

int boss_by_word(const char* s) {
  for (int k = 0; k < NBOSSES; ++k)
    if (!strcmp(s, BOSSES[k].word)) return k;
  return BOSS_NONE;
}

const char* registry_words(char* out, int n, int what, int world) {
  int len = 0;
  if (n > 0) out[0] = 0;
  auto add = [&](const char* word) {
    if (len < n) len += snprintf(out + len, (size_t)(n - len), "%s%s", len ? ", " : "", word);
  };
  switch (what) {
    case REG_WORLDS:                                   // the planets in the game: those that have a map style
      for (int w = 0; w < NWORLDS; ++w) {
        bool in = false;
        for (int k = 0; k < NSTYLES; ++k) in |= MAP_STYLES[k].world == w;
        if (in) add(WORLDS[w].word);
      }
      break;
    case REG_STYLES:
      for (int k = 0; k < NSTYLES; ++k)
        if (MAP_STYLES[k].world == world) add(MAP_STYLES[k].word);
      break;
    case REG_MONSTERS:
    case REG_MINIBOSSES:
      for (int k = 0; k < MO_NTYPES; ++k)
        if (MONS[k].world == world && (what == REG_MONSTERS || monster_elite_ok(k))) add(MONS[k].word);
      break;
    default:
      for (int k = 0; k < NBOSSES; ++k)
        if (BOSSES[k].world == world) add(BOSSES[k].word);
      break;
  }
  return out;
}

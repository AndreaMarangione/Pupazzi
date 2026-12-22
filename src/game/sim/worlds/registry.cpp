// The registry of the planets (0.7, see game/sim/registry.h): the tables of the planets, of the
// map styles, of the monsters and of the bosses. A new planet adds its rows here (in the order of
// its ids in level.h) and its functions in a file of its own next to this one.
#include "game/sim/game_int.h"
#include "game/sim/worlds/terra.h"
#include "game/sim/worlds/luna.h"
#include "game/sim/worlds/marte.h"
#include "game/sim/worlds/venere.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/worlds/giove.h"
#include "game/sim/worlds/saturno.h"
#include "game/sim/worlds/urano.h"
#include "game/sim/worlds/nettuno.h"
#include <stdio.h>
#include <string.h>

// Planets, in the order of the journey (WORLD_*). Until a planet arrives with its own rules its
// gravity is the Earth's. (0.7) The Moon's gravity is 2/5 of the Earth's in the game (the real one
// would be 1/6: with it a jump would last 4 seconds): jumps 2.5 times as high and as long (2.9 m, 1.6 s).
// (0.8) Mars keeps the Earth's (its novelty is the wind: the sand storms). (0.9) Venus too (its novelty is the
// ground that burns: lava, acid, crust, the lava that rises). (0.10) Mercury too (its novelty is the sun that burns: in
// the shade one does not). (0.11) Jupiter too (its novelty is the islands over the void of the clouds: the updrafts that
// launch from one to the other, the gusts that push towards the void).
const WorldDef WORLDS[NWORLDS] = {
  // word        name            gravity  what is special there (start of its maps)
  { "terra",     N_("TERRA"),    22.0f,   "" },
  { "luna",      N_("LUNA"),     8.8f,    N_("gravità bassa: i salti vanno più in alto") },
  { "marte",     N_("MARTE"),    22.0f,   N_("tempeste di sabbia: al riparo dietro i muri") },
  { "venere",    N_("VENERE"),   22.0f,   N_("lava e acido bruciano: saltateli") },
  { "mercurio",  N_("MERCURIO"), 22.0f,   N_("al sole si brucia: all'ombra!") },
  { "giove",     N_("GIOVE"),    22.0f,   N_("le raffiche spingono verso il vuoto: al riparo!") },
  { "saturno",   N_("SATURNO"),  22.0f,   N_("i blocchi di ghiaccio scivolano: attenti al solco!") },
  { "urano",     N_("URANO"),    22.0f,   N_("il ghiaccio liscio fa scivolare: piano!") },
  { "nettuno",   N_("NETTUNO"),  22.0f,   N_("le correnti trascinano: seguite le frecce!") },
};

// Map styles (STYLE_*). Every row, in the order of MapStyleDef: word, planet, the default of which
// maps, gates (hinge, dust); the announcement of the task "abbatti"; the escort of the task "scorta"
// (its announcement, its arrival); the pits 'O' (water at the bottom, dust, sound, the word that
// rises, the big line, (0.8) the name in the log, with its article); (0.8) the sand storms of its maps (every
// how many seconds, for how many: 0 none); (0.9) the lava that rises on its maps (every how many seconds, for
// how many: 0 none), whether no push carries a hero into a hole there (Mercury, Jupiter); (0.11) the gusts of its maps
// (every how many seconds, for how many: 0 none), whether its holes are the void of the clouds (Jupiter). The targets of
// "abbatti" are cursed
// obelisks in the Piramidi maps and totems
// in the others (what level_mesh.cpp draws). The turret of Muraglia reaches further into the passage
// of a gate, the pillar of Colosseo less. On the Earth the escort is the cart and the pits are
// cenotes; on the Moon (0.7) the targets are alien antennas, the escort is the rover and the pits
// are dry crevasses.
const MapStyleDef MAP_STYLES[NSTYLES] = {
  { "piramidi",    WORLD_TERRA, STYLE_DEF_MAP,   0.18f, PC_SAND,
    { N_("ABBATTETE GLI OBELISCHI!"), N_("chiamano i mostri finché restano in piedi") },
    { N_("SCORTATE IL CARRO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL CARRO È ARRIVATO!"), N_("ora i mostri rimasti") },
    true, PC_EARTH, SND_SPLASH, N_("SPLASH!"), N_("G%d È CADUTO NEL CENOTE!"), "nel cenote", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "chichenitza", WORLD_TERRA, STYLE_DEF_NONE,  0.22f, PC_EARTH,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") },
    { N_("SCORTATE IL CARRO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL CARRO È ARRIVATO!"), N_("ora i mostri rimasti") },
    true, PC_EARTH, SND_SPLASH, N_("SPLASH!"), N_("G%d È CADUTO NEL CENOTE!"), "nel cenote", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "muraglia",    WORLD_TERRA, STYLE_DEF_NONE,  0.34f, PC_STONE,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") },
    { N_("SCORTATE IL CARRO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL CARRO È ARRIVATO!"), N_("ora i mostri rimasti") },
    true, PC_EARTH, SND_SPLASH, N_("SPLASH!"), N_("G%d È CADUTO NEL CENOTE!"), "nel cenote", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "colosseo",    WORLD_TERRA, STYLE_DEF_ARENA, 0.12f, PC_SAND,
    { N_("ABBATTETE I TOTEM!"), N_("chiamano i mostri finché restano in piedi") },
    { N_("SCORTATE IL CARRO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL CARRO È ARRIVATO!"), N_("ora i mostri rimasti") },
    true, PC_EARTH, SND_SPLASH, N_("SPLASH!"), N_("G%d È CADUTO NEL CENOTE!"), "nel cenote", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  // The Moon (0.7): the airlock doors of the old base between two pylons (the hinge as on the Earth:
  // the pylons end where the passage begins), regolith dust (basalt on the far side), the alien
  // antennas, the rover, the dry crevasses. The texts are in lang/luna.txt.
  { "tranquillita", WORLD_LUNA, STYLE_DEF_MAP,   0.18f, PC_REGOLITH,
    { N_("ABBATTETE LE ANTENNE!"), N_("le antenne aliene chiamano i mostri") },
    { N_("SCORTATE IL ROVER!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL ROVER È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_REGOLITH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL CREPACCIO!"), "nel crepaccio", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "crateri",      WORLD_LUNA, STYLE_DEF_NONE,  0.18f, PC_REGOLITH,
    { N_("ABBATTETE LE ANTENNE!"), N_("le antenne aliene chiamano i mostri") },
    { N_("SCORTATE IL ROVER!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL ROVER È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_REGOLITH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL CREPACCIO!"), "nel crepaccio", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "lato_nascosto", WORLD_LUNA, STYLE_DEF_NONE, 0.18f, PC_BASALT,
    { N_("ABBATTETE LE ANTENNE!"), N_("le antenne aliene chiamano i mostri") },
    { N_("SCORTATE IL ROVER!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL ROVER È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_BASALT, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL CREPACCIO!"), "nel crepaccio", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  { "tana",         WORLD_LUNA, STYLE_DEF_ARENA, 0.18f, PC_REGOLITH,
    { N_("ABBATTETE LE ANTENNE!"), N_("le antenne aliene chiamano i mostri") },
    { N_("SCORTATE IL ROVER!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL ROVER È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_REGOLITH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL CREPACCIO!"), "nel crepaccio", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  // Mars (0.8): the targets of "abbatti" are the spiders' nests, the escort is a little probe that walks,
  // the pits 'O' are dry ravines of red dust (the Moon's sound of the fall). A storm every 40 seconds
  // (+-5), the wind blowing for 8, on the three maps; none in the caldera of the arena. The texts are in
  // lang/marte.txt.
  { "dune",         WORLD_MARTE, STYLE_DEF_MAP,   0.18f, PC_MARS_DUST,
    { N_("ABBATTETE I NIDI!"), N_("i nidi dei ragni chiamano i mostri") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_MARS_DUST, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL BURRONE!"), "nel burrone", 40, 8, 0, 0, 0, 0, false, 0, 0, false },
  { "canyon",       WORLD_MARTE, STYLE_DEF_NONE,  0.18f, PC_MARS_DUST,
    { N_("ABBATTETE I NIDI!"), N_("i nidi dei ragni chiamano i mostri") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_MARS_DUST, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL BURRONE!"), "nel burrone", 40, 8, 0, 0, 0, 0, false, 0, 0, false },
  { "polo",         WORLD_MARTE, STYLE_DEF_NONE,  0.18f, PC_POLAR,
    { N_("ABBATTETE I NIDI!"), N_("i nidi dei ragni chiamano i mostri") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_MARS_DUST, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL BURRONE!"), "nel burrone", 40, 8, 0, 0, 0, 0, false, 0, 0, false },
  { "olimpo",       WORLD_MARTE, STYLE_DEF_ARENA, 0.18f, PC_MARS_DUST,
    { N_("ABBATTETE I NIDI!"), N_("i nidi dei ragni chiamano i mostri") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_MARS_DUST, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL BURRONE!"), "nel burrone", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  // Venus (0.9): the targets of "abbatti" are the chimneys of sulfur the gnats come out of, the escort is the
  // probe balloon with its gondola, the pits 'O' are dry chasms of ash (the Moon's sound of the fall). The lava
  // rises every 35 seconds (+-5) for 8 on the domes, every 30 in the valley (it rises often there), every 50 on
  // Maxwell Montes; in the arena only when the dragon wants it. No sand storms. The texts are in lang/venere.txt.
  { "cupole",       WORLD_VENERE, STYLE_DEF_MAP,   0.18f, PC_ASH,
    { N_("ABBATTETE I CAMINI!"), N_("i camini di zolfo fanno uscire i moscerini") },
    { N_("SCORTATE IL PALLONE!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL PALLONE È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_ASH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA VORAGINE!"), "nella voragine", 0, 0, 35, 8, 0, 0, false, 0, 0, false },
  { "vallis",       WORLD_VENERE, STYLE_DEF_NONE,  0.18f, PC_ASH,
    { N_("ABBATTETE I CAMINI!"), N_("i camini di zolfo fanno uscire i moscerini") },
    { N_("SCORTATE IL PALLONE!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL PALLONE È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_ASH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA VORAGINE!"), "nella voragine", 0, 0, 30, 8, 0, 0, false, 0, 0, false },
  { "maxwell",      WORLD_VENERE, STYLE_DEF_NONE,  0.18f, PC_ASH,
    { N_("ABBATTETE I CAMINI!"), N_("i camini di zolfo fanno uscire i moscerini") },
    { N_("SCORTATE IL PALLONE!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL PALLONE È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_ASH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA VORAGINE!"), "nella voragine", 0, 0, 50, 8, 0, 0, false, 0, 0, false },
  { "maat",         WORLD_VENERE, STYLE_DEF_ARENA, 0.18f, PC_ASH,
    { N_("ABBATTETE I CAMINI!"), N_("i camini di zolfo fanno uscire i moscerini") },
    { N_("SCORTATE IL PALLONE!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL PALLONE È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_ASH, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA VORAGINE!"), "nella voragine", 0, 0, 0, 0, 0, 0, false, 0, 0, false },
  // Mercury (0.10): the targets of "abbatti" are the alien coils that charge the sparks, the escort is the drill that goes
  // looking for the ice in the craters in the shade, the pits 'O' are dry cracks of grey dust (the Moon's sound of the
  // fall). The sun burns every 40 seconds (+-5) for 8 on the cliffs, every 30 on the terminator (it comes often there),
  // every 45 in the hollows; in the basin of Caloris only when the messenger calls it. The texts are in lang/mercurio.txt.
  { "rupi",         WORLD_MERCURIO, STYLE_DEF_MAP,   0.18f, PC_CRATER,
    { N_("ABBATTETE LE BOBINE!"), N_("le bobine caricano le scintille") },
    { N_("SCORTATE LA TRIVELLA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA TRIVELLA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CRATER, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA CREPA!"), "nella crepa", 0, 0, 0, 0, 40, 8, true, 0, 0, false },
  { "terminatore",  WORLD_MERCURIO, STYLE_DEF_NONE,  0.18f, PC_CRATER,
    { N_("ABBATTETE LE BOBINE!"), N_("le bobine caricano le scintille") },
    { N_("SCORTATE LA TRIVELLA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA TRIVELLA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CRATER, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA CREPA!"), "nella crepa", 0, 0, 0, 0, 30, 8, true, 0, 0, false },
  { "cavita",       WORLD_MERCURIO, STYLE_DEF_NONE,  0.18f, PC_CRATER,
    { N_("ABBATTETE LE BOBINE!"), N_("le bobine caricano le scintille") },
    { N_("SCORTATE LA TRIVELLA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA TRIVELLA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CRATER, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA CREPA!"), "nella crepa", 0, 0, 0, 0, 45, 8, true, 0, 0, false },
  { "caloris",      WORLD_MERCURIO, STYLE_DEF_ARENA, 0.18f, PC_CRATER,
    { N_("ABBATTETE LE BOBINE!"), N_("le bobine caricano le scintille") },
    { N_("SCORTATE LA TRIVELLA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA TRIVELLA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CRATER, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NELLA CREPA!"), "nella crepa", 0, 0, 0, 0, 0, 0, true, 0, 0, false },
  // Jupiter (0.11): the targets of "abbatti" are the nests the jellyfish are born from, the escort is the probe that goes down
  // into the clouds, the pits 'O' are the void of the clouds round the islands (one swims in it: pit_clouds; no push of a
  // monster or of the boss carries a hero into it: pit_guard; the Moon's sound of the fall). A gust every 30 seconds (+-5) on
  // the belts, every 25 on the auroras (they come more often at the pole), every 35 on the white oval, the wind blowing 4
  // seconds; in the arena of the Great Red Spot only when it calls one (gust_call). The texts are in lang/giove.txt.
  { "fasce",        WORLD_GIOVE, STYLE_DEF_MAP,   0.18f, PC_CLOUD,
    { N_("ABBATTETE I NIDI!"), N_("i nidi fanno nascere le meduse") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CLOUD, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 30, 4, true },
  { "aurore",       WORLD_GIOVE, STYLE_DEF_NONE,  0.18f, PC_CLOUD,
    { N_("ABBATTETE I NIDI!"), N_("i nidi fanno nascere le meduse") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CLOUD, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 25, 4, true },
  { "ovale",        WORLD_GIOVE, STYLE_DEF_NONE,  0.18f, PC_CLOUD,
    { N_("ABBATTETE I NIDI!"), N_("i nidi fanno nascere le meduse") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_CLOUD, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 35, 4, true },
  { "macchia",      WORLD_GIOVE, STYLE_DEF_ARENA, 0.18f, PC_CLOUD,
    { N_("ABBATTETE I NIDI!"), N_("i nidi fanno nascere le meduse") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_HURRICANE, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  // Saturn (0.12): the targets of "abbatti" are the magnets that hold the rings together (the shards are born from them), the escort is
  // a sledge on its rails, the pits 'O' are the dark between the rings (drawn as the void of Jupiter, pit_clouds, with the colours
  // of space; no push carries a hero into it: pit_guard). No storm, lava, sun nor gust: its novelty are the blocks that slide (the
  // "blocco:" lines). The texts are in lang/saturno.txt.
  { "anelli",       WORLD_SATURNO, STYLE_DEF_MAP,  0.18f, PC_SNOW,
    { N_("ABBATTETE I MAGNETI!"), N_("i magneti fanno nascere le schegge") },
    { N_("SCORTATE LA SLITTA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SLITTA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "encelado",     WORLD_SATURNO, STYLE_DEF_NONE, 0.18f, PC_SNOW,
    { N_("ABBATTETE I MAGNETI!"), N_("i magneti fanno nascere le schegge") },
    { N_("SCORTATE LA SLITTA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SLITTA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "esagono",      WORLD_SATURNO, STYLE_DEF_NONE, 0.18f, PC_SNOW,
    { N_("ABBATTETE I MAGNETI!"), N_("i magneti fanno nascere le schegge") },
    { N_("SCORTATE LA SLITTA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SLITTA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "cassini",      WORLD_SATURNO, STYLE_DEF_ARENA, 0.18f, PC_SNOW,
    { N_("ABBATTETE I MAGNETI!"), N_("i magneti fanno nascere le schegge") },
    { N_("SCORTATE LA SLITTA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SLITTA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  // Uranus (0.13): the targets of "abbatti" are the ice dens of the bats, the escort the probe (the first one that came here, in
  // 1986), the pits 'O' its gorges full of methane fog (drawn as the void of Jupiter, pit_clouds, with their colours; no push carries
  // a hero into them: pit_guard). Its novelty is the slick ice (the cells 'i'). The texts are in lang/urano.txt.
  { "ariel",       WORLD_URANO, STYLE_DEF_MAP,  0.18f, PC_SNOW,
    { N_("ABBATTETE LE TANE!"), N_("le tane fanno nascere i pipistrelli") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "titania",     WORLD_URANO, STYLE_DEF_NONE, 0.18f, PC_SNOW,
    { N_("ABBATTETE LE TANE!"), N_("le tane fanno nascere i pipistrelli") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "miranda",     WORLD_URANO, STYLE_DEF_NONE, 0.18f, PC_SNOW,
    { N_("ABBATTETE LE TANE!"), N_("le tane fanno nascere i pipistrelli") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  { "verona",      WORLD_URANO, STYLE_DEF_ARENA, 0.18f, PC_SNOW,
    { N_("ABBATTETE LE TANE!"), N_("le tane fanno nascere i pipistrelli") },
    { N_("SCORTATE LA SONDA!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("LA SONDA È ARRIVATA!"), N_("ora i mostri rimasti") },
    false, PC_SNOW, SND_CREVASSE, N_("GIÙ!"), N_("G%d È CADUTO NEL VUOTO!"), "nel vuoto", 0, 0, 0, 0, 0, 0, true, 0, 0, true },
  // Neptune (0.14): the targets of "abbatti" are the corals the piranhas come out of, the escort the bathyscaphe, the pits 'O' its trenches
  // (drawn as the void of Jupiter, pit_clouds, with their colours; no push carries a hero into them: pit_guard). Its novelty is the
  // currents (the cells '>' '<' 'u' 'd') and the tide that turns them round every tide_every seconds (the last number; in the arena it is the
  // Kraken who starts them). The texts are in lang/nettuno.txt.
  { "diamanti",    WORLD_NETTUNO, STYLE_DEF_MAP,  0.18f, PC_WATER,
    { N_("ABBATTETE I CORALLI!"), N_("i coralli fanno nascere i piranha") },
    { N_("SCORTATE IL BATISCAFO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL BATISCAFO È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_WATER, SND_PLUNGE, N_("GIÙ!"), N_("G%d È CADUTO NELL'ABISSO!"), "nell'abisso", 0, 0, 0, 0, 0, 0, true, 0, 0, true, 30 },
  { "tritone",     WORLD_NETTUNO, STYLE_DEF_NONE, 0.18f, PC_WATER,
    { N_("ABBATTETE I CORALLI!"), N_("i coralli fanno nascere i piranha") },
    { N_("SCORTATE IL BATISCAFO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL BATISCAFO È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_WATER, SND_PLUNGE, N_("GIÙ!"), N_("G%d È CADUTO NELL'ABISSO!"), "nell'abisso", 0, 0, 0, 0, 0, 0, true, 0, 0, true, 25 },
  { "macchia_scura", WORLD_NETTUNO, STYLE_DEF_NONE, 0.18f, PC_WATER,
    { N_("ABBATTETE I CORALLI!"), N_("i coralli fanno nascere i piranha") },
    { N_("SCORTATE IL BATISCAFO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL BATISCAFO È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_WATER, SND_PLUNGE, N_("GIÙ!"), N_("G%d È CADUTO NELL'ABISSO!"), "nell'abisso", 0, 0, 0, 0, 0, 0, true, 0, 0, true, 30 },
  { "abisso",      WORLD_NETTUNO, STYLE_DEF_ARENA, 0.18f, PC_WATER,
    { N_("ABBATTETE I CORALLI!"), N_("i coralli fanno nascere i piranha") },
    { N_("SCORTATE IL BATISCAFO!"), N_("avanza con un eroe vicino e nessun mostro addosso") },
    { N_("IL BATISCAFO È ARRIVATO!"), N_("ora i mostri rimasti") },
    false, PC_WATER, SND_PLUNGE, N_("GIÙ!"), N_("G%d È CADUTO NELL'ABISSO!"), "nell'abisso", 0, 0, 0, 0, 0, 0, true, 0, 0, true, 0 },
};

static void rival_step(Game&, Monster&, int) {}

// Monsters (MO_*). Every row, in the order of MonDef:
//   name for the log; words of the map files: singular, plural, old words; planet;
//   health, speed, damage; body radius and height; flies;
//   defeated: experience, power-up chance (hundredths), colour of the pieces, screen shake; push factor;
//   frames to the next spawn of the wave; first pause, plus up to this many frames at random;
//   bots: weight among the monsters around, distance they keep from it; its step;
//   mini-boss: health factor (0: none), name, its announcement (big and small line), the big line
//   when it is beaten, its step; (0.8) the damage it really takes (0: all of it); (0.9) whether it walks on
//   the lava, the acid and the crust (the monsters of Venus), what it leaves when it is defeated (0: nothing); (0.11)
//   whether the gusts carry it (the jellyfish of Jupiter).
// The experience is a tenth of the health, rounded.
const MonDef MONS[MO_NTYPES + 1] = {
  // The Earth. Since 0.5.1 the runner is the scorpion and the shooter the terracotta archer: the
  // old words (sciacallo, lama) still work in hand-made maps.
  { "scorpione", "scorpione", "scorpioni", { "sciacallo", "sciacalli" }, WORLD_TERRA,
    70.0f, 3.4f, 18.0f, 0.42f, 1.0f, false,
    7, 5, PC_SCORPION, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.5f, terra::scorpion,
    14.0f, N_("SCORPIONE REALE"), { N_("ARRIVA LO SCORPIONE REALE!"), N_("battetelo per finire la mappa") },
    N_("SCORPIONE REALE SCONFITTO!"), terra::royal_scorpion, 0, false, 0, false },
  { "arciere di terracotta", "arciere", "arcieri", { "lama", 0 }, WORLD_TERRA,
    50.0f, 2.3f, 14.0f, 0.42f, 0.8f, false,
    5, 5, PC_CLAY, 0.0f, 1.0f,
    14, 50, 40,
    1, 0.0f, terra::archer,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "scarabeo", "scarabeo", "scarabei", { 0, 0 }, WORLD_TERRA,
    18.0f, 4.4f, 6.0f, 0.26f, 0.5f, true,
    2, 2, PC_SCARAB, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, terra::scarab,
    40.0f, N_("SCARABEO D'ORO"), { N_("ARRIVA LO SCARABEO D'ORO!"), N_("battetelo per finire la mappa") },
    N_("SCARABEO D'ORO SCONFITTO!"), terra::golden_scarab, 0, false, 0, false },
  { "guerriero di terracotta", "guerriero", "guerrieri", { 0, 0 }, WORLD_TERRA,
    280.0f, 2.1f, 28.0f, 0.48f, 1.8f, false,
    28, 12, PC_CLAY, 0.12f, 0.35f,
    14, 30, 0,
    2, 0.0f, terra::warrior,
    6.0f, N_("GENERALE DI TERRACOTTA"), { N_("ARRIVA IL GENERALE!"), N_("battetelo per finire la mappa") },
    N_("GENERALE SCONFITTO!"), terra::general, 0, false, 0, false },
  // The Moon (0.7, docs/PIANO.md). The flea hops (its row flies: crevasses, dens and low walls pass
  // under it) and its damage is that of its pounce; the mole's is that of springing out under a hero
  // (its scratch a share of it); the spitter keeps its distance and lobs stones (SK_STONE, damage dmg
  // each); the golem's is its foot (whoever touches it takes half), its shock wave carries
  // GOLEM_WAVE_DMG (worlds/luna.cpp). The mini-bosses have about the health of the Earth's: the queen
  // flea that of the golden scarab, the giant mole of the royal scorpion, the ancient golem of the
  // general. The bots keep away from a mole out of the ground (its scratch).
  { "pulce lunare", "pulce", "pulci", { 0, 0 }, WORLD_LUNA,
    16.0f, 4.6f, 6.0f, 0.26f, 0.5f, true,
    2, 2, PC_CHITIN, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, luna::flea,
    45.0f, N_("PULCE REGINA"), { N_("ARRIVA LA PULCE REGINA!"), N_("battetela per finire la mappa") },
    N_("PULCE REGINA SCONFITTA!"), luna::flea_queen, 0, false, 0, false },
  { "talpa dei crateri", "talpa", "talpe", { 0, 0 }, WORLD_LUNA,
    75.0f, 3.2f, 18.0f, 0.42f, 0.8f, false,
    8, 5, PC_REGOLITH, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.5f, luna::mole,
    13.0f, N_("TALPA GIGANTE"), { N_("ARRIVA LA TALPA GIGANTE!"), N_("battetela per finire la mappa") },
    N_("TALPA GIGANTE SCONFITTA!"), luna::giant_mole, 0, false, 0, false },
  { "sputasassi", "sputasassi", "sputasassi", { 0, 0 }, WORLD_LUNA,
    60.0f, 2.2f, 14.0f, 0.42f, 0.9f, false,
    6, 5, PC_ALIEN, 0.0f, 1.0f,
    14, 50, 40,
    1, 0.0f, luna::spitter,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "golem di regolite", "golem", "golem", { 0, 0 }, WORLD_LUNA,
    300.0f, 1.9f, 28.0f, 0.48f, 2.0f, false,
    30, 12, PC_BASALT, 0.14f, 0.3f,
    14, 30, 0,
    2, 0.0f, luna::golem,
    5.6f, N_("GOLEM ANTICO"), { N_("ARRIVA IL GOLEM ANTICO!"), N_("battetelo per finire la mappa") },
    N_("GOLEM ANTICO SCONFITTO!"), luna::ancient_golem, 0, false, 0, false },
  // Mars (0.8, docs/PIANO.md; worlds/marte.cpp). The spider's damage is that of its leap (it runs at 4.2 m/s
  // in zig-zag: about 3.4 towards its target), the sand spitter's that of its jet of sand (lane_blow); the
  // dust devils fly (ravines and low walls pass under them), their damage is their touch, and in the wind
  // they go faster; the rover's is its charge (whoever touches it takes half, its drill 0.8), stunned
  // against a wall it takes more (marte::rover_hurt). Mini-bosses with about the health of the others: the
  // great dust devil that of the golden scarab, the armoured rover that of the general (its two charges hit
  // 3/4 of its damage, its drill all round 0.8: with the sand spitters it calls, two heroes went down
  // together under the whole of it); the giant spider half as much again as the royal scorpion (x24, 1440:
  // it stands still a while in every leap, and with x16 the automatic players beat it in 14-18 s, against
  // the 21-41 of the others; tests/test_marte_mostri 15). The giant spider and the armoured rover
  // are as wide as the giant mole and the ancient golem: the maps of Mars are checked for them (level_parse).
  { "ragno delle dune", "ragno", "ragni", { 0, 0 }, WORLD_MARTE,
    60.0f, 4.2f, 14.0f, 0.42f, 0.7f, false,
    6, 5, PC_SAND, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.5f, marte::spider,
    24.0f, N_("RAGNO GIGANTE"), { N_("ARRIVA IL RAGNO GIGANTE!"), N_("battete il ragno per finire la mappa") },
    N_("RAGNO GIGANTE SCONFITTO!"), marte::giant_spider, 0, false, 0, false },
  { "verme sputasabbia", "sputasabbia", "sputasabbia", { 0, 0 }, WORLD_MARTE,
    55.0f, 3.0f, 16.0f, 0.42f, 0.8f, false,
    6, 5, PC_MARS_DUST, 0.0f, 1.0f,
    14, 50, 40,
    1, 0.0f, marte::sand_spitter,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "diavoletto di polvere", "diavoletto", "diavoletti", { 0, 0 }, WORLD_MARTE,
    14.0f, 4.4f, 5.0f, 0.28f, 0.6f, true,
    1, 2, PC_MARS_DUST, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, marte::devil,
    50.0f, N_("DIAVOLO DI POLVERE"), { N_("ARRIVA IL DIAVOLO DI POLVERE!"), N_("battetelo per finire la mappa") },
    N_("DIAVOLO DI POLVERE SCONFITTO!"), marte::dust_devil, 0, false, 0, false },
  { "rover impazzito", "rover", "rover", { 0, 0 }, WORLD_MARTE,
    300.0f, 1.9f, 28.0f, 0.48f, 1.4f, false,
    30, 12, PC_RUST, 0.14f, 0.3f,
    14, 30, 0,
    2, 0.0f, marte::rover,
    5.6f, N_("ROVER CORAZZATO"), { N_("ARRIVA IL ROVER CORAZZATO!"), N_("battetelo per finire la mappa") },
    N_("ROVER CORAZZATO SCONFITTO!"), marte::armored_rover, marte::rover_hurt, false, 0, false },
  // Venus (0.9, docs/PIANO.md; worlds/venere.cpp). Its monsters walk on the lava, the acid and the crust as on
  // the floor (hot). The salamander's damage is that of its breath (its touch a share of it), the acid spitter's
  // that of a drop (SK_ACID: whoever is in its circle; then the pool of acid), the gnats' their sting (they fly:
  // lava, acid and low walls pass under them; when they fall they leave their little cloud of sulfur), the
  // turtle's its foot (its bubbles of lava SK_MAGMA the same, then the pools of lava). Mini-bosses measured with
  // the automatic players against those of Mars (tests/test_venere_mostri 15 and --durate): the fire salamander 990;
  // the acid flower 1000, 6-9 m from its target where it can be seen (with 1100, 7-10 m away and behind the walls
  // too, one automatic player alone took from 37 to 95 s); the mountain turtle 1152, an acid spitter at each third
  // (with 1680, as the armoured rover, and two spitters: 45 s in two, 54 s alone: its 4 s in the shell, the pools of
  // lava of its bubbles round a hero). With these 13-31 s in 1, 2 and 4, against the 12-38 of Mars. The mountain
  // turtle is as wide as the ancient golem and the armoured rover: the maps of Venus are checked for it
  // (level_parse). In its shell it takes nothing (turtle_hurt).
  { "salamandra di lava", "salamandra", "salamandre", { 0, 0 }, WORLD_VENERE,
    55.0f, 4.4f, 14.0f, 0.42f, 0.7f, false,
    6, 5, PC_MAGMA, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.0f, venere::salamander,
    18.0f, N_("SALAMANDRA DI FUOCO"), { N_("ECCO LA SALAMANDRA DI FUOCO!"), N_("battetela per finire la mappa") },
    N_("SALAMANDRA SCONFITTA!"), venere::fire_salamander, 0, true, 0, false },
  { "sputacido", "sputacido", "sputacido", { 0, 0 }, WORLD_VENERE,
    50.0f, 1.3f, 12.0f, 0.42f, 1.0f, false,
    5, 5, PC_ACID, 0.0f, 0.6f,
    14, 50, 40,
    1, 0.0f, venere::acid_spitter,
    20.0f, N_("FIORE D'ACIDO"), { N_("ARRIVA IL FIORE D'ACIDO!"), N_("battete il fiore per finire la mappa") },
    N_("FIORE D'ACIDO SCONFITTO!"), venere::acid_flower, 0, true, 0, false },
  { "moscerino di zolfo", "moscerino", "moscerini", { 0, 0 }, WORLD_VENERE,
    12.0f, 4.4f, 5.0f, 0.26f, 0.5f, true,
    1, 2, PC_SULFUR, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, venere::gnat,
    0.0f, 0, { 0, 0 }, 0, 0, 0, true, venere::gnat_defeated, false },
  { "tartaruga vulcano", "tartaruga", "tartarughe", { 0, 0 }, WORLD_VENERE,
    320.0f, 1.2f, 28.0f, 0.48f, 1.4f, false,
    32, 12, PC_ASH, 0.14f, 0.3f,
    14, 30, 0,
    2, 0.0f, venere::turtle,
    3.6f, N_("TARTARUGA MONTAGNA"), { N_("ECCO LA TARTARUGA MONTAGNA!"), N_("battetela per finire la mappa") },
    N_("TARTARUGA SCONFITTA!"), venere::mountain_turtle, venere::turtle_hurt, true, 0, false },
  // Mercury (0.10, docs/PIANO.md; worlds/mercurio.cpp). The sun does not burn them (nor does it burn any monster). The
  // lizard's damage is that of its tongue (its touch a share of it), the crystal's that of its beam, the sparks' their
  // touch (they fly: low walls and cracks pass under them), the iron golem's its rocket fist (whoever touches it takes
  // half). The health of the mini-bosses (sun monitor 880, prism 800, glowing golem 900, alone in round 1) and the
  // iron golem's damage were measured with the automatic players (tests/test_mercurio_mostri.cpp, 15) on the three maps
  // of M3, 1, 2 and 4 of them, also with Lesto, and every hero alone: in 2 and in 4 the maps take 2.4-3.2 minutes and
  // the mini-bosses 11-28 s, as on Venus (1.8-3.2 minutes, 12-36 s) and on Mars (1.7-3.7, 12-38 s); alone 3.1-4.3
  // minutes and 12-52 s (the longest with Marzio and Lesto, who hurt the least), with nobody ever falling. The glowing
  // golem is as wide as the ancient golem, the armoured rover and the mountain turtle: the maps of Mercury are checked
  // for it (level_parse).
  { "lucertola del sole", "lucertola", "lucertole", { 0, 0 }, WORLD_MERCURIO,
    55.0f, 4.6f, 12.0f, 0.42f, 0.6f, false,
    6, 5, PC_CRATER, 0.0f, 1.0f,
    14, 30, 0,
    1, 3.0f, mercurio::lizard,
    16.0f, N_("VARANO DEL SOLE"), { N_("ARRIVA IL VARANO DEL SOLE!"), N_("battetelo per finire la mappa") },
    N_("VARANO DEL SOLE SCONFITTO!"), mercurio::sun_monitor, 0, false, 0, false },
  { "cristallo", "cristallo", "cristalli", { 0, 0 }, WORLD_MERCURIO,
    50.0f, 1.4f, 16.0f, 0.42f, 1.1f, false,
    5, 5, PC_CRYSTAL, 0.0f, 0.6f,
    14, 50, 40,
    1, 0.0f, mercurio::crystal,
    16.0f, N_("PRISMA"), { N_("ARRIVA IL PRISMA!"), N_("battetelo per finire la mappa") },
    N_("PRISMA SCONFITTO!"), mercurio::prism, 0, false, 0, false },
  { "scintilla", "scintilla", "scintille", { 0, 0 }, WORLD_MERCURIO,
    10.0f, 4.0f, 4.0f, 0.24f, 0.45f, true,
    1, 2, PC_CRYSTAL, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, mercurio::spark,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "golem di ferro", "golem_ferro", "golem_ferro", { 0, 0 }, WORLD_MERCURIO,
    300.0f, 1.6f, 25.0f, 0.48f, 2.0f, false,
    30, 12, PC_IRON, 0.14f, 0.25f,
    14, 30, 0,
    2, 0.0f, mercurio::iron_golem,
    3.0f, N_("GOLEM ROVENTE"), { N_("ARRIVA IL GOLEM ROVENTE!"), N_("battetelo per finire la mappa") },
    N_("GOLEM ROVENTE SCONFITTO!"), mercurio::glowing_golem, 0, false, 0, false },
  // Jupiter (0.11, docs/pianeti/giove.md; worlds/giove.cpp). The ram's damage is that of its charge along a marked lane
  // (whoever touches it takes a share), the eel's that of its bolt (it swims in the clouds: nothing reaches it there), the
  // jellyfish's its sting (they fly, and the gusts carry them: windborne), the whale's its blow (it flies over the islands and
  // the void; the automatic players keep 3 m from it, as from a ram: its touch hurts). The numbers measured with the automatic
  // players as on Mercury (test_giove_mostri --durate, SEMI=20, on the maps of slice G3): on average maps of 2.6 to 4.2 minutes
  // alone (whoever the hero) and of 2.1 to 2.8 by 2 and 4, mini-bosses of 17 to 50 s, with about the health of those of Venus and
  // Mercury (the thunder ram 900, the eel king 990, the storm whale 1080).
  { "ariete di tempesta", "ariete", "arieti", { 0, 0 }, WORLD_GIOVE,
    90.0f, 3.4f, 18.0f, 0.45f, 1.1f, false,
    9, 6, PC_CLOUD, 0.06f, 0.6f,
    14, 30, 0,
    1, 3.0f, giove::ram,
    10.0f, N_("ARIETE DEL TUONO"), { N_("ARRIVA L'ARIETE DEL TUONO!"), N_("battetelo per finire la mappa") },
    N_("ARIETE DEL TUONO SCONFITTO!"), giove::thunder_ram, 0, false, 0, false },
  { "anguilla dei fulmini", "anguilla", "anguille", { 0, 0 }, WORLD_GIOVE,
    45.0f, 3.0f, 16.0f, 0.38f, 0.6f, false,
    5, 5, PC_LIGHTNING, 0.0f, 1.0f,
    14, 50, 40,
    1, 0.0f, giove::eel,
    22.0f, N_("RE DELLE ANGUILLE"), { N_("ARRIVA IL RE DELLE ANGUILLE!"), N_("battetelo per finire la mappa") },
    N_("RE DELLE ANGUILLE SCONFITTO!"), giove::eel_king, 0, false, 0, false },
  { "medusa del vento", "medusa", "meduse", { 0, 0 }, WORLD_GIOVE,
    12.0f, 2.2f, 5.0f, 0.28f, 0.6f, true,
    1, 2, PC_CLOUD, 0.0f, 1.6f,
    6, 30, 0,
    1, 0.0f, giove::jelly,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, true },
  { "balena delle nubi", "balena", "balene", { 0, 0 }, WORLD_GIOVE,
    360.0f, 1.1f, 22.0f, 0.75f, 1.6f, true,
    36, 12, PC_CLOUD, 0.14f, 0.25f,
    14, 30, 0,
    2, 3.0f, giove::whale,
    3.0f, N_("BALENA DEL TEMPORALE"), { N_("LA BALENA DEL TEMPORALE!"), N_("battetela per finire la mappa") },
    N_("BALENA DEL TEMPORALE VINTA!"), giove::storm_whale, 0, false, 0, false },
  // Saturn (0.12, docs/pianeti/saturno.md; worlds/saturno.cpp). The skater's damage is that of its pass along a marked lane (whoever
  // touches it takes a share), the slinger's that of its stone (its pieces six tenths), the shards' their dart (they fly), the
  // colossus's its pound (the crack seven tenths); defeated it breaks into three shards. Mini-bosses of about the health of
  // those of Jupiter.
  { "pattinatore degli anelli", "pattinatore", "pattinatori", { 0, 0 }, WORLD_SATURNO,
    60.0f, 4.0f, 15.0f, 0.38f, 1.2f, false,
    6, 5, PC_SNOW, 0.0f, 1.0f,
    14, 40, 30,
    1, 0.0f, saturno::skater,
    15.0f, N_("RE DEI PATTINATORI"), { N_("ARRIVA IL RE DEI PATTINATORI!"), N_("battetelo per finire la mappa") },
    N_("RE DEI PATTINATORI SCONFITTO!"), saturno::skater_king, 0, false, 0, false },
  { "fromboliere di ghiaccio", "fromboliere", "frombolieri", { 0, 0 }, WORLD_SATURNO,
    42.0f, 2.8f, 14.0f, 0.38f, 1.2f, false,
    4, 6, PC_SNOW, 0.0f, 1.0f,
    16, 60, 50,
    1, 0.0f, saturno::slinger,
    22.0f, N_("GRAN FROMBOLIERE"), { N_("ARRIVA IL GRAN FROMBOLIERE!"), N_("battetelo per finire la mappa") },
    N_("GRAN FROMBOLIERE SCONFITTO!"), saturno::great_slinger, 0, false, 0, false },
  { "scheggia degli anelli", "scheggia", "schegge", { 0, 0 }, WORLD_SATURNO,
    11.0f, 3.4f, 5.0f, 0.24f, 0.6f, true,
    1, 2, PC_SNOW, 0.0f, 1.6f,
    6, 50, 40,
    1, 0.0f, saturno::shard,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "colosso di ghiaccio", "colosso", "colossi", { 0, 0 }, WORLD_SATURNO,
    340.0f, 1.2f, 22.0f, 0.7f, 1.7f, false,
    34, 12, PC_SNOW, 0.16f, 0.25f,
    20, 30, 0,
    2, 3.0f, saturno::colossus,
    3.6f, N_("COLOSSO DI CASSINI"), { N_("ARRIVA IL COLOSSO DI CASSINI!"), N_("battetelo per finire la mappa") },
    N_("COLOSSO DI CASSINI SCONFITTO!"), saturno::cassini, saturno::cassini_hurt, false, saturno::colossus_defeated, false },
  // Uranus (0.13, docs/pianeti/urano.md; worlds/urano.cpp). The wolf's damage is that of its leap (whoever touches it takes a share), the
  // penguin's that of one snowball, the bats' their bite (they fly), the walrus's that of its tusks and of its slide; dazed against a
  // wall it takes half as much again. Mini-bosses of about the health of those of Saturn.
  { "lupo del gelo", "lupo", "lupi", { 0, 0 }, WORLD_URANO,
    58.0f, 4.2f, 14.0f, 0.38f, 1.0f, false,
    6, 5, PC_SNOW, 0.0f, 1.0f,
    12, 40, 40,
    1, 0.0f, urano::wolf,
    15.5f, N_("CAPOBRANCO"), { N_("ARRIVA IL CAPOBRANCO!"), N_("battetelo per finire la mappa") },
    N_("CAPOBRANCO SCONFITTO!"), urano::pack_leader, 0, false, 0, false },
  { "pinguino lanciapalle", "pinguino", "pinguini", { 0, 0 }, WORLD_URANO,
    44.0f, 2.6f, 9.0f, 0.36f, 1.1f, false,
    4, 6, PC_SNOW, 0.0f, 1.0f,
    16, 60, 50,
    1, 0.0f, urano::penguin,
    21.0f, N_("RE PINGUINO"), { N_("ARRIVA IL RE PINGUINO!"), N_("battetelo per finire la mappa") },
    N_("RE PINGUINO SCONFITTO!"), urano::penguin_king, 0, false, 0, false },
  { "pipistrello del gelo", "pipistrello", "pipistrelli", { 0, 0 }, WORLD_URANO,
    10.0f, 3.6f, 5.0f, 0.24f, 0.5f, true,
    1, 2, PC_SNOW, 0.0f, 1.6f,
    6, 50, 40,
    1, 0.0f, urano::bat,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "tricheco di metano", "tricheco", "trichechi", { 0, 0 }, WORLD_URANO,
    350.0f, 1.3f, 22.0f, 0.7f, 1.3f, false,
    35, 12, PC_SNOW, 0.16f, 0.3f,
    20, 40, 0,
    2, 3.0f, urano::walrus,
    3.6f, N_("GRAN TRICHECO"), { N_("ARRIVA IL GRAN TRICHECO!"), N_("battetelo per finire la mappa") },
    N_("GRAN TRICHECO SCONFITTO!"), urano::great_walrus, urano::walrus_hurt, false, 0, false },
  // Neptune (0.14, docs/pianeti/nettuno.md; worlds/nettuno.cpp). The shark's damage is that of its bite as it lands (whoever touches it takes
  // a share), the lantern's that of one light, the piranhas' one bite, the crab's that of its claw and of its run; from in front of its
  // big claw the blows do a third (guard). The tentacle is planted where it came out: the arms of the Kraken, but a map can have it too.
  { "squalo delle correnti", "squalo", "squali", { 0, 0 }, WORLD_NETTUNO,
    64.0f, 4.4f, 16.0f, 0.4f, 1.0f, false,
    6, 5, PC_WATER, 0.0f, 1.0f,
    12, 40, 40,
    1, 0.0f, nettuno::shark,
    14.5f, N_("SQUALO MARTELLO"), { N_("ARRIVA LO SQUALO MARTELLO!"), N_("battetelo per finire la mappa") },
    N_("SQUALO MARTELLO SCONFITTO!"), nettuno::hammerhead, 0, false, 0, false, 0, true },
  { "pesce lanterna", "lanterna", "lanterne", { 0, 0 }, WORLD_NETTUNO,
    46.0f, 2.8f, 14.0f, 0.36f, 0.8f, true,
    5, 6, PC_WATER, 0.0f, 1.0f,
    16, 60, 50,
    1, 0.0f, nettuno::lantern,
    21.0f, N_("GRAN LANTERNA"), { N_("ARRIVA LA GRAN LANTERNA!"), N_("battetela per finire la mappa") },
    N_("GRAN LANTERNA SCONFITTA!"), nettuno::great_lantern, 0, false, 0, false },
  { "piranha", "piranha", "piranha", { 0, 0 }, WORLD_NETTUNO,
    11.0f, 3.8f, 5.0f, 0.24f, 0.4f, true,
    1, 2, PC_WATER, 0.0f, 1.6f,
    6, 50, 40,
    1, 0.0f, nettuno::piranha,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false },
  { "granchio corazzato", "granchio", "granchi", { 0, 0 }, WORLD_NETTUNO,
    340.0f, 1.4f, 22.0f, 0.68f, 1.1f, false,
    34, 12, PC_CLAY, 0.16f, 0.3f,
    20, 40, 0,
    2, 3.0f, nettuno::crab,
    3.8f, N_("GRANCHIO REALE"), { N_("ARRIVA IL GRANCHIO REALE!"), N_("battetelo per finire la mappa") },
    N_("GRANCHIO REALE SCONFITTO!"), nettuno::emperor_crab, 0, false, 0, false, nettuno::crab_guard, true },
  { "tentacolo", "tentacolo", "tentacoli", { 0, 0 }, WORLD_NETTUNO,
    240.0f, 0.5f, 18.0f, 0.5f, 2.6f, false,
    24, 10, PC_WATER, 0.12f, 0.0f,
    20, 60, 0,
    2, 3.0f, nettuno::tentacle,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, nettuno::tentacle_defeated, false, 0, true, true },
  // (0.15) Not a kind of monster: the double of a hero in Contro (duel.cpp), where the blows of the rivals find them. No map has it.
  { "rivale", "", "", { 0, 0 }, WORLD_TERRA,
    100.0f, 0.0f, 0.0f, 0.42f, 1.2f, false,
    0, 0, PC_WHITE, 0.0f, 0.0f,
    0, 0, 0,
    1, 0.0f, rival_step,
    0.0f, 0, { 0, 0 }, 0, 0, 0, false, 0, false, 0, true, true },
};

// Bosses (BOSS_*). Every row, in the order of BossDef: word of the "boss:" line; name for the log;
// planet; body radius, height up to which the shots find it; health alone in round 1; start, step,
// test hook, damage taken, running along its lane; (0.9) how near the shore of its lava; (0.10) how many spires its
// arena needs, the frames from its defeat to "MAPPA COMPLETATA!"; (0.11) how far round B the void of its arena goes.
const BossDef BOSSES[NBOSSES] = {
  { "gladiatore", "gladiatore gigante", WORLD_TERRA, 1.25f, 4.5f, 4200.0f,
    terra::gladiator_start, terra::gladiator_update, terra::gladiator_force_act, terra::gladiator_hurt, terra::gladiator_on_lane,
    0.0f, 0, 0, 0.0f },
  // The worm of the craters (0.7, worlds/luna_verme.cpp): out of the ground two thirds of the time, with
  // less health than the gladiator; the bots beat it in about as long (1 to 3 minutes, tests/test_luna_boss).
  { "verme", "verme dei crateri", WORLD_LUNA, 1.3f, 4.2f, 3800.0f,
    luna::worm_start, luna::worm_update, luna::worm_force_act, luna::worm_hurt, luna::worm_on_lane, 0.0f, 0, 0, 0.0f },
  // Phobos and Deimos (0.8, worlds/marte_lune.cpp): one boss with one health and two bodies, one down in the
  // arena and the other up in the sky; the radius and the height of the row are Phobos's (the big one),
  // Deimos's are in Boss::body_r, body_h while it is down.
  { "fobos_deimos", "FOBOS E DEIMOS", WORLD_MARTE, 1.5f, 3.2f, 4200.0f,
    marte::moons_start, marte::moons_update, marte::moons_force_act, marte::moons_hurt, marte::moons_on_lane, 0.0f, 0, 0, 0.0f },
  // The lava dragon (0.9, worlds/venere_drago.cpp): under the lava most of the time (nothing reaches it), it comes out
  // at the shore near a hero for 4-5 s (the breath, the tail, the bubbles of lava), then it dives back; at 2/3 and 1/3
  // the cards, its roar and the lava that rises; in its last phase it also flies (Boss::fly_h: high up nothing hits it)
  // and swoops down on a marked circle, then it lies dazed (it takes 50% more). (Review of 0.9) The shore of its lake at
  // most 9 m from every cell where one stands, or the arena is refused (maps/LEGGIMI.txt).
  { "drago", "DRAGO DI LAVA", WORLD_VENERE, 1.4f, 4.0f, 4600.0f,
    venere::dragon_start, venere::dragon_update, venere::dragon_force_act, venere::dragon_hurt, venere::dragon_on_lane, 9.0f, 0, 0, 0.0f },
  // The winged messenger (0.10, worlds/mercurio_messaggero.cpp): it flies round the basin (Boss::fly_h: high up nothing hits
  // it, its shadow on the ground) and lands on one of the four spires of the arena: there it can be hit for 4-5 s, with
  // its feathers in a fan and its dive along a marked lane; at 2/3 and 1/3 the cards, "IL MESSAGGERO ACCELERA!" and the
  // flare of the sun in the arena (sun_flare). Beaten, 150 frames before "MAPPA COMPLETATA!": its message and what it brings
  // ("Lesto si unisce a voi!") are read, its fall (100 frames: BossLook::dead_frames) is seen.
  { "messaggero", "MESSAGGERO ALATO", WORLD_MERCURIO, 1.3f, 3.6f, 4800.0f,
    mercurio::messenger_start, mercurio::messenger_update, mercurio::messenger_force_act, mercurio::messenger_hurt, mercurio::messenger_on_lane,
    0.0f, 4, 150, 0.0f },
  // The Great Red Spot (0.11, worlds/giove_macchia.cpp): a living hurricane in the middle of its arena, over the void, that
  // turns and drifts slowly round the middle; its vortex pulls the heroes gently; the hits pass only while its eye is open
  // (Boss::shut: grey numbers when it is shut; 4 s every 8-9 s: the bots beat it in about as long as the messenger,
  // tests/test_giove_boss); its arms of storm, its lightning on marked circles, its blocks of ice; at 2/3 and 1/3 the
  // cards, "LA MACCHIA ROSSA SI GONFIA!" and a gust in the arena (gust_call). Beaten, 150 frames before "MAPPA COMPLETATA!"
  // ("Nembo si unisce a voi!", as the messenger's). Its arena: the void all round B within 3.5 m, the ring of islands within 6 m
  // of it.
  { "macchia", "GRANDE MACCHIA ROSSA", WORLD_GIOVE, 2.6f, 5.0f, 5000.0f,
    giove::spot_start, giove::spot_update, giove::spot_force_act, giove::spot_hurt, giove::spot_on_lane,
    0.0f, 0, 150, 3.5f },
  // The Guardian of the Rings (0.12, worlds/saturno_guardiano.cpp): a giant of ice and gold in the dark in the middle of its arena, its
  // ring of eight blocks turning round it: the straight shots stop on them and break them, or pass between two (Boss::ring_*);
  // the ring broken, five seconds uncovered (half as much damage again); it throws a block out and back along a lane, sends rings
  // of shock, rains blocks of ice; at 2/3 and 1/3 the cards, "IL GUARDIANO MUOVE I BLOCCHI!" and the blocks of the arena slide
  // (slides_call). Beaten, 150 frames before "MAPPA COMPLETATA!" ("Anello si unisce a voi!").
  { "guardiano", "GUARDIANO DEGLI ANELLI", WORLD_SATURNO, saturno::GUARD_R, 5.0f, 6600.0f,
    saturno::guardian_start, saturno::guardian_update, saturno::guardian_force_act, saturno::guardian_hurt, saturno::guardian_on_lane,
    0.0f, 0, 150, 3.5f },
  // The methane yeti (0.13, worlds/urano_yeti.cpp): a big white giant on top of Verona Rupes. It rolls along marked lanes that bounce and
  // is dazed when it ends against one of the four pillars of ice of its arena (Level::spire: half as much damage again); its
  // breath closes the heroes in the ice; it stomps, it throws snowballs; at 2/3 and 1/3 the cards, "LO YETI GELA TUTTO!" and
  // patches of slick ice. Beaten, 150 frames before "MAPPA COMPLETATA!" ("Rotolo si unisce a voi!").
  { "yeti", "YETI DI METANO", WORLD_URANO, 1.4f, 3.6f, 7600.0f,
    urano::yeti_start, urano::yeti_update, urano::yeti_force_act, urano::yeti_hurt, urano::yeti_on_lane,
    0.0f, 4, 150, 0.0f },
  // The Kraken (0.14, worlds/nettuno_kraken.cpp): in the pit in the middle of its arena (ring: as the Great Red Spot and the Guardian). It
  // fights with its tentacles, planted round the edge (MO_TENTACOLO), from under the water; without them it comes up stunned and
  // takes half as much again; at 2/3 and 1/3 the cards, "IL KRAKEN SMUOVE IL MARE!" and the currents of the arena (calls_tide). Beaten, 150
  // frames before "MAPPA COMPLETATA!" ("Marea si unisce a voi!").
  { "kraken", "KRAKEN", WORLD_NETTUNO, 1.8f, 3.6f, 8200.0f,
    nettuno::kraken_start, nettuno::kraken_update, nettuno::kraken_force_act, nettuno::kraken_hurt, 0,
    0.0f, 0, 150, 3.5f, true },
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
  if (what == REG_WORLDS) {                            // the planets in the game: those that have a map style
    for (int w = 0; w < NWORLDS; ++w) {
      bool in = false;
      for (int k = 0; k < NSTYLES; ++k) in |= MAP_STYLES[k].world == w;
      if (in) add(WORLDS[w].word);
    }
    return out;
  }
  // The planet's own words; a planet that has none yet (its maps take those of the Earth: Marte...)
  // or no planet (world < 0), the words of every planet (0.7 review: the list came out empty).
  for (int pass = 0; pass < 2 && len == 0; ++pass) {
    auto mine = [&](int w) { return pass == 1 || w == world; };
    switch (what) {
      case REG_STYLES:
        for (int k = 0; k < NSTYLES; ++k)
          if (mine(MAP_STYLES[k].world)) add(MAP_STYLES[k].word);
        break;
      case REG_MONSTERS:
      case REG_MINIBOSSES:
        for (int k = 0; k < MO_NTYPES; ++k)
          if (mine(MONS[k].world) && (what == REG_MONSTERS || monster_elite_ok(k))) add(MONS[k].word);
        break;
      default:
        for (int k = 0; k < NBOSSES; ++k)
          if (mine(BOSSES[k].world)) add(BOSSES[k].word);
        break;
    }
  }
  return out;
}

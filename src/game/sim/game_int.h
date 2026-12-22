// Internal state of the game, shared between the modules: rules and flow (game.cpp), characters
// (player.cpp), shots, bombs and effects (combat.cpp), monsters and bosses (monsters.cpp for what
// is common to every planet, worlds/ for each planet's own; their tables in registry.h), paths
// (flow.cpp), menus (menu.cpp), drawing (game_draw.cpp) and bots (bot.cpp).
// Everything advances in fixed steps of 1/60 of a second and uses only the math of dmath.h: the
// same game, bit for bit, on every processor.
#pragma once
#include "game/game.h"
#include "engine/lang.h"
#include "game/sim/level.h"
#include "game/sim/registry.h"
#include "game/sim/shapes.h"
#include "engine/audio.h"
#include "game/save.h"

#define MAX_MONSTERS 56          // <= 64: shots that pass through remember the ones they hit in a uint64_t
#define MAX_SHOTS 256
#define MAX_PARTICLES 420
#define MAX_FLOATS 40
#define MAX_BOMBS 24
#define MAX_MARKERS 160
#define MAX_BOMBS_CARRIED 3
#define MAX_FAN 5                // (0.10) blows of a fan marked on the ground at most (the prism's beams, the messenger's feathers)

const float DT = 1.0f / 60.0f;
// Gravity is the one of the map's planet (0.7): grav(g), below, from WORLDS in registry.h.
const float AIM_FORESHORTEN = 0.83f;    // sin of the camera's tilt: aim "as on the screen"

// --- characters ---------------------------------------------------------------

const float PL_R = 0.32f, PL_H = 1.4f, PL_STEP = LV_WALK_STEP;
// (0.13) On slick ice a hero gets to the speed they want, and stops, ICE_ACCEL a step instead of PL_ACCEL (about two metres to
// stop); what pushes them wears off at ICE_KICK instead of 0.82 a step.
const float ICE_ACCEL = 0.045f, ICE_KICK = 0.93f;
const float PL_ACCEL = 0.40f, PL_JUMP_V = 7.1f, PL_TURN = 20.0f;
const float HEAL_KILL = 8.0f, HEAL_TALISMAN = 35.0f;
const int RESPAWN_FRAMES = 300, INVULN_FRAMES = 90;
const float RESPAWN_HP = 0.6f;
// Lives (17/10): 3 each per map (VITA EXTRA: one more). Playing alone, every fall replays the
// zone and the last one restarts the map from the start; with more players whoever falls comes
// back after RESPAWN_FRAMES while they have lives, then stays out (out) until the end of the map;
// everyone down at once: map restarted from the start.
const int START_LIVES = 3;
const int OUT_VANISH = 100;       // whoever is left out of lives vanishes in a puff after this many frames down
const int WIPE_ZONE_FRAMES = 150, WIPE_MAP_FRAMES = 180;   // after "down": zone replayed / map restarted from the start
// Rounds (17/10): every planet has its own round (save.h); beating the boss with at least
// GIRO_STARS stars of the current round opens the next round, harder, and the stars start again
// from zero.
const int GIRO_STARS = 10;
const float SPAN_X = 31.0f, SPAN_Z = 21.0f;   // how far apart the players can get: what the camera frames at 30 m (17/10)
// Power-ups in the 'x' crates (0.5.4, decided with Andrea on 29/10): breaking a crate makes a
// random one pop out, and whoever walks over it takes it. VELOCITA' (+40% for 10 s), FURIA (double
// damage for 10 s), INVINCIBILE (no damage for 6 s; not SCUDO, which is a card), CARICA (special
// ready at once).
enum { PW_SPEED = 0, PW_FURY, PW_INVINCIBLE, PW_CHARGE, NPOWERS };
const int NPW_TIMED = 3;                      // the first three have a duration (Player::pw_t); CARICA is instant
const int PW_FRAMES[NPW_TIMED] = { 600, 600, 360 };
const float PW_SPEED_K = 1.4f, PW_FURY_K = 2.0f;
const int PW_WARN = 120;                      // in the last 2 seconds the power-up blinks
extern const char* const PW_NAME[NPOWERS];    // "VELOCITA'!"... (N_, for add_float_text)
extern const char* const PW_LOG[NPOWERS];     // "velocita'"... (for the log)
const int FROZEN_FRAMES = 30 * 60;            // controller stuck in the same state: the character stops

enum { AIM_LINE = 0, AIM_FAN, AIM_LOB, AIM_AREA };

// Aim with the right stick (player.cpp). Every player chooses in the pause how responsive it is:
//  - on: tilt beyond which the player aims (circular dead zone);
//  - min_cut, beta: filter on the direction (modelled on the "1 euro" filter). When the stick
//    points where the aim already is, the cutoff is min_cut Hz (the jitter goes away); the farther
//    the stick is from the aim, the higher the cutoff: beta Hz for every radian per second at which
//    the aim would have to move to reach it (wide flicks stay fast).
enum { AIM_XSOFT = 0, AIM_SOFT, AIM_MEDIUM, AIM_QUICK, NAIMLEVELS };
const int AIM_DEFAULT = AIM_SOFT;   // chosen by Andrea on 15/10
struct AimTune { const char* name; const char* label; float on, min_cut, beta; };
extern const AimTune AIM_TUNE[NAIMLEVELS];
const float AIM_FULL = 0.95f;     // tilt that counts as "full" (full range for lobbed shots)
const float AIM_DROP = 0.10f;     // the tilt drops by more than this in one frame: maybe the stick was let go
const float AIM_RELEASE = 0.3f;   // ...and if over the last AIM_HIST frames it dropped by more than this, it really was
const int AIM_HIST = 4;
const float AIM_D_CUT = 5.0f;     // filter on the aim's speed (Hz)
const int AIM_REARM = 12;         // after letting it go, for this many frames 2 readings in a row are needed
static inline float aim_k_of(float m, float on) { return clampf((m - on) / (AIM_FULL - on), 0.15f, 1.0f); }

struct CharDef {
  const char* name;        // name in capitals for the menus
  const char* who;         // who they are
  const char* role;        // role in the team
  const char* normal;      // normal shot, in short
  const char* special;     // special, in short
  uint32_t color;
  float hp, speed;
  float ammo_max;          // notches of the bar (Zolfo: fuel)
  float ammo_cost;         // what one attack costs
  int fire_frames;         // between one attack and the next while holding R1
  int reload_wait;         // the bar starts refilling this many frames after the last attack
  int reload_frames;       // from empty to full
  float range;             // range of the normal shot
  uint8_t aim;             // shape of the aim strip of the normal shot
  float aim_w;             // width of the strip or opening of the fan
  float special_cost;      // damage to deal with the normal shot to charge the special
  uint8_t aim_sp;          // shape of the special's aim
  float sp_range, sp_w;
};
extern const CharDef CHARS[NCHARS];

// --- monsters -----------------------------------------------------------------
// MonDef and MONS, the table of the monsters of every planet, are in registry.h (0.7).

// --- shots --------------------------------------------------------------------

enum ShotKind {
  SK_BULLET = 0,   // Astro: shot of the big rifle
  SK_ROCKET,       // Astro, special: rocket that homes in on the monsters
  SK_SHARD,        // Mochi: moon shard (also those of the special)
  SK_FROST,        // Marzio: slowing ball of dry ice
  SK_FLAME,        // Zolfo: flame that passes through the monsters
  SK_LAVA,         // Zolfo, special: lobbed lava bubble
  SK_ARROW,         // terracotta archer: slow lobbed arrow
  SK_JAVELIN,      // giant gladiator: lobbed javelin
  // (0.7) The Moon: lobbed stone of the spitters, of the worm, of the ancient golem (its boulder).
  // Shot::r is the radius of its red circle: whoever is in it when it lands is hurt; the stone is
  // drawn as big as 0.3 r (a boulder: a bigger r).
  SK_STONE,
  // (0.8) Mars: a meteorite dropped by the moon in the sky (Fobos and Deimos): lobbed with lob_time, Shot::r
  // the radius of its red circle (whoever is in it when it lands is hurt, as with SK_STONE); a slow
  // splinter of Deimos's ring (a straight shot that hurts the heroes it touches).
  SK_METEOR, SK_SPLINTER,
  // (0.9) Venus: the drop of acid of the acid spitters and the bubble of lava of the monsters and of the
  // dragon (SK_LAVA stays Zolfo's). Both lobbed with lob_time, Shot::r the radius of their red circle:
  // whoever is in it when they land is hurt, and there they leave a pool (pool_new) of acid for ACID_POOL_T
  // frames or of lava for MAGMA_POOL_T, as wide as the circle.
  SK_ACID, SK_MAGMA,
  // (0.10) Mercury: the rocket fist of the iron golems (fist_new: it flies along its lane, marked first, and back along
  // the same one to where it started; it hits whoever it finds once on the way out and once on the way back, pushing
  // them out of the lane); a feather of the winged messenger (a straight shot of the boss along its spoke, marked first,
  // like the splinters of Deimos); Lesto's drop of quicksilver (his straight shot).
  SK_FIST, SK_FEATHER, SK_DROP,
  // (0.11) Jupiter: a flash of lightning from pos to Shot::dest, seen for a few frames (BOLT_FRAMES; the damage is done when
  // it is fired: Nembo's bolt and his rain, the eel's and the eel king's, the boss's); a block of ice lobbed by the Great Red
  // Spot (as SK_STONE: Shot::r the radius of its red circle, whoever is in it when it lands is hurt).
  SK_BOLT, SK_ICE,
  // (0.12) Saturn: Anello's ring of ice, a boomerang (ring_throw: straight along the aim as far as its range, or as far as
  // something stops it, then back to his hand; it goes through the monsters and strikes each one once on the way out and once
  // on the way back). Shot::target 1: on its way back.
  SK_RING,
  // The ice slingers' stone (lobbed as SK_STONE: Shot::r the radius of its red circle; where it lands it breaks into three
  // pieces, SK_ICE, that land a little further on along Shot::yaw, on their own circles); a block of the ring of the Guardian
  // (as SK_FIST: out along its marked lane and back, once on each hero each way).
  SK_SLING, SK_BLOCK,
  // (0.13) Uranus: Rotolo's lump of ice (it shatters where it ends) and its chips; the snowballs of the penguins and of the yeti
  // (lobbed: whoever is in their circle goes slower for a while); the giant snowball of the penguin king, that rolls along its
  // marked lane and grows (Shot::target: its whole way, in centimetres).
  SK_LUMP, SK_CHIP, SK_SNOWBALL, SK_BIGBALL,
  // (0.14) Neptune: Marea's bubble (straight, slow and wide: it hurts the monsters, heals the first team mate it touches); the light of
  // a lantern fish (lobbed: it lies lit on its circle for LUME_T frames, then bursts: Shot::r its circle, Shot::target the frames since
  // it landed); a jet of ink of the Kraken (lobbed: where it lands a pool of ink).
  SK_BUBBLE, SK_LUME, SK_INK,
  NSHOTKINDS
};
const int BOLT_FRAMES = 8;           // (0.11) how long a flash of lightning (SK_BOLT) is seen
struct Shot;
// What the rules know of each kind of shot (0.7; the table is in combat.cpp, next to the ways a
// shot moves): a new kind is an id here, its row there and, if none of those ways will do, a
// function of its own.
struct ShotDef {
  float knock;             // how hard it pushes the monster it hits (straight shots)
  uint8_t col;             // PC_*: the sparks where it ends
  void (*update)(Game& g, Shot& s, int i);     // one step of shot i: it flies, hits, ends
};
extern const ShotDef SHOTS[NSHOTKINDS];

enum { PH_FIGHT = 0, PH_ENTER, PH_CLEAR, PH_MAP_DONE, PH_WIPE };
// SC_NET: GIOCO IN RETE (create or join); SC_LOBBY: waiting room (0.5.4, only on this console:
// the LAN game starts afterwards, from COME SI GIOCA?).
// SC_ARENA, SC_DUEL (0.15): Contro, the choice of the arena and the end of a match. SC_FINALE (1.0): the party after the Kraken.
enum { SC_TITLE = 0, SC_MODE, SC_MAPS, SC_CHARS, SC_PLAY, SC_STATS, SC_SLOTS, SC_LANG, SC_NAME, SC_NET, SC_LOBBY, SC_ARENA, SC_DUEL, SC_FINALE, NSCREENS };
// First screen (0.5.3): new game, load, LAN game (0.5.4), manage saves, language, quit.
enum { TI_NEW = 0, TI_LOAD, TI_NET, TI_MANAGE, TI_LANG, TI_QUIT, TITLE_ITEMS };
// Saves screen: to load one, to manage them (duplicate, delete) or, with a new game and the slots
// full, to choose which one to overwrite; on the network (0.5.4), which one to host the game with.
// Popups on top: actions, confirmation.
// SL_JOIN (0.5.6): joining a LAN game to save it here too, with all the slots full: which one to replace.
enum { SL_LOAD = 0, SL_MANAGE, SL_OVERWRITE, SL_NET, SL_JOIN };
enum { SP_NONE = 0, SP_ACTIONS, SP_DELETE, SP_OVERWRITE };
// Items of the actions popup (0.5.4: also RINOMINA).
enum { SA_COPY = 0, SA_RENAME, SA_DELETE, SA_COUNT };
// Keyboard for the game's name (0.5.4): new game (before creating it), new name, new game to be
// created on the network.
enum { NM_NEW = 0, NM_RENAME, NM_NET };
// Pause items: resume, controls (0.5.2: opens the box with the buttons), aim, graphics (0.5.6: opens
// the GRAFICA popup; antialiasing before), music, sound effects, leave the game, back to the menu.
enum { PS_RESUME = 0, PS_CONTROLS, PS_AIM, PS_GFX, PS_MUSIC, PS_SFX, PS_LEAVE, PS_MENU, PAUSE_ITEMS };
// Items of the GRAFICA popup (0.5.6), settings of this console: camera distance and pitch,
// antialiasing, resolution, details, TV margin.
enum { GF_DIST = 0, GF_PITCH, GF_AA, GF_RES, GF_DETAIL, GF_MARGIN, GFX_ITEMS };

struct Player {
  bool active, alive, grounded, frozen, hidden;
  uint8_t ch;
  Vec3 pos;                   // point on the ground between the feet
  float vx, vz, vy, yaw;
  float hp, hp_max, speed;
  float ammo; bool locked;
  int fire_cd, reload_wait;
  float charge;               // damage dealt with the normal shot since the last special
  int burst_left, burst_cd;   // Astro: shots of the burst still to be fired
  float burst_yaw;
  bool aiming;                // right stick tilted
  float aim_yaw, aim_k;       // where the aim points (to turn, shoot and draw) and how far the stick is tilted (0..1)
  float aim_f, aim_dx;        // filter state: filtered direction and its speed (rad/s)
  float aim_m;                // stick tilt in the previous frame
  float aim_hy[AIM_HIST], aim_hm[AIM_HIST];   // last frames of aim: direction and tilt
  int aim_nh;
  int aim_on_n;               // readings in a row beyond the threshold
  int aim_off_t;              // frames since aiming stopped
  unsigned aim_tick;          // last frame in which the stick was read
  int aim_hold;               // stays turned towards where it attacked
  int bombs;
  int respawn, invuln, hurt, recoil, down, reveal, land;
  float phase, amp;           // walk
  float sq, sq_v;             // squash & stretch: 0 = normal shape
  int leap_t, leap_n;         // Mochi: leap of the special (frames elapsed / total)
  Vec3 leap_a, leap_b;
  int blizzard_t;             // Marzio: storm active
  int flame_t;                // Zolfo: is spitting fire
  int tramp_t;                // launched by a trampoline
  float tvx, tvz;
  float kx, kz;               // push from an explosion or a strong hit (it fades)
  uint16_t prev_btn;
  Pad last_pad;
  int same_t;
  // Stats of the current map.
  int kills, deaths;
  float dmg_done;
  // Popup to join a game that has already started.
  bool joining;
  int join_pick;
  // Cards of the current map (cards.cpp).
  uint64_t cards;             // cards taken (CA_* bits; 64 since 0.6: with the level cards they are more than 32)
  bool shield;                // SCUDO charged: the next hit is stopped
  // Lives of the current map.
  int lives;                  // lives left (falling takes one away)
  bool out;                   // out of lives: down until the end of the map (or until it restarts)
  // Crate power-ups (0.5.4): frames left of VELOCITA', FURIA, INVINCIBILE (0: none).
  int pw_t[NPW_TIMED];
  // (0.8) Pulled towards a point (pull_players: Mars, the great dust devil), m/s: added to the next step
  // of their movement, then cleared.
  float pull_x, pull_z;
  // (0.9) Venus (lava.cpp): what burns them now (HOT_*: the lava, the acid, the crust while the lava is up,
  // a pool; HOT_NONE nothing), frames before the next burn can come (one every HOT_EVERY at most), and
  // how much this burn has taken so far (for the numbers that add up and for the log).
  uint8_t hot;
  int burn_cd;
  float burn_got;
  // (0.10) Lesto's dash (the special, in leap_a .. leap_b over leap_n frames, as Mochi's leap: nothing hits him while it
  // lasts): the monsters it has already gone through (bit k) and whether it has gone through the boss.
  uint64_t dash_hit;
  uint8_t dash_boss;
  // (0.11) Jupiter: the updraft carrying them now (its index in Level::drafts plus one; 0 none), along leap_a .. leap_b over
  // leap_n frames as Mochi's leap (nothing hits them, no wind pushes them); the updraft that carried them last (plus one) and the
  // frames before that one can take them again (draft_cd).
  uint8_t draft, draft_last;
  int draft_cd;
  // (0.11) Nembo's rain of lightning (the special): frames still to come (0: none), where its circle is and how wide.
  int rain_t;
  // (0.12) Anello's rings turning round him (the special): frames still to go (0: none).
  int orbit_t;
  // (0.13) Rotolo's avalanche (the special): frames still to go (0: none) and which way he rolls; whom he has just run over is in
  // dash_hit and dash_boss.
  int roll_t;
  float roll_yaw;
  // (0.13) Closed in a block of ice (freeze_player: the breath of the methane yeti of Uranus): frames still to go; below zero, just
  // out of it: the frames in which nobody can close them in it again.
  int iced;
  // (0.14) Held by a tentacle of the Kraken (grab_player): frames still to go; below zero, just let go: the frames in which none takes them
  // again. held_by: the tentacle (its place in Game::mo plus one), held_hp its health when it took them.
  int held;
  uint8_t held_by;
  float held_hp;
  // (0.14) Marea's wave (the special): the frames since it began (0: none), from where; whom it has reached is in dash_hit, dash_boss
  // and surge_pl (a bit per hero).
  int surge_t;
  Vec3 surge_at;
  uint8_t surge_pl;
  int chill_t;                // (0.13) caught by a snowball or bitten by a frost bat: frames in which they still go at CHILL_K of their speed
  Vec3 rain_at;
  float rain_r;
};

struct Monster {
  bool alive, direct, los, summoned;
  uint8_t type;
  int8_t target;
  Vec3 pos;                   // feet (for those who fly, the point on the ground below)
  float vx, vz, kx, kz, yaw, fly;
  float hp, hp_max, speed, dmg;
  int rise, cd, windup, hurt, shown, repath, state, state_t, strafe_t, reveal, slow_t, los_t;
  float strafe, phase, slow_k, sq, sq_v;
  float cdx, cdz;             // scorpion: direction of the charge; archer: where it aims (x, z)
  uint8_t hitmask;            // players already hit in this charge or swipe; archer: bit 0, the next shot is a burst
  // (0.7) Under the ground (the Moon's moles): no shot, rocket, explosion, bomb, special, burn or card
  // reaches it, the rockets and the bots do not aim at it, it bumps into nobody and hurts nobody by
  // touching (touch_damage); it moves on the walkers' paths (it does not pass under the pits). Its
  // own moves (lane_run) still hit.
  uint8_t under;
  Vec3 last_seen;
  int burn_t;                 // combo cards: keeps burning for this many frames
  int8_t burn_by;             // ...set alight by this player
  int vapor_t;                // VAPORE: frames before it can burst again
  int8_t push_by;             // player of the last push, plus one (0 none): the kill is theirs if it falls into the cenote
  // (0.6) Zone tasks and mini-boss.
  int flee;                   // it runs away (countdown over, mini-boss beaten): frames before it vanishes in a puff (0: it stays)
  uint8_t elite;              // mini-boss: the giant version of its type (ELITE_SCALE bigger, stronger, one more move)
  uint8_t calls;              // mini-boss: thirds or halves of its health for which it has already called reinforcements
  int el_act, el_t;           // mini-boss: extra move in progress (EM_*) and frames since it began
  int el_cd, el_swarm;        // mini-boss: frames before the next extra move; golden scarab: before the next swarm
  float el_yaw, el_len, el_run;   // mini-boss: direction of the move; lane of the charge or dive: metres, metres covered
  // (0.10) mini-boss: the lanes of its fan of blows, how long each one was marked on the ground (the prism of Mercury: its
  // beams go no farther, also if a crate in one breaks meanwhile; the view draws them as long). 0: none.
  float el_fan[MAX_FAN];
  Vec3 way;                   // mini-boss on foot: where its own path field takes it
  // (0.8) In this step it holds its ground against the wind of a storm (mon::brace: a move marked on the
  // ground, which must stay on its mark): cleared before every step of the monster (monsters_update).
  uint8_t braced;
  // (0.11) The lightning that jumps (mon::chain_plan: the eel king of Jupiter): the points of its lanes marked on the ground,
  // from where it starts to the heroes it hops to (nchain of them after the first; 0: none), as they were when marked.
  Vec3 chain[4];
  uint8_t nchain;
  // (0.11) Stunned (monster_stun: Nembo's rain with FULMINI STORDENTI): frames still standing still, its step skipped.
  int stun_t;
  uint8_t slam;               // (0.13) pushed on slick ice it has just come up against something (ice_slams, then 0 again)
};
// Extra moves of the mini-bosses (Monster::el_act): tail slam of the royal scorpion (ring around it),
// dive of the golden scarab (lane). The charge of the royal scorpion and the swing of the terracotta
// general are the moves of their kind (Monster::state), marked on the ground.
enum { EM_NONE = 0, EM_SLAM, EM_DIVE };

// Giant gladiator (0.5.1): chases the target and fights. Actions (worlds/terra.cpp; the poses are in
// game_draw.cpp): lobbed javelins, ground slam (the crack along a line), reinforcements from the
// trapdoors, slash in front of itself, shield charge, stunned after a charge into an obstacle.
enum { BA_NONE = -1, BA_JAVELIN = 0, BA_SLAM, BA_SUMMON, BA_SWEEP, BA_RUSH, BA_STUN, BA_COUNT };
const float BOSS_SWEEP_R = 4.0f;                            // slash: 4 m sector in front (BOSS_SWEEP_HALF in models.h)
const float BOSS_LANE_HW = 1.25f;                           // charge: half width of the lane (its radius)
const float BOSS_STUN_DMG = 1.5f;                           // stunned: hits deal 50% more
const int BOSS_STUN_FRAMES = 90;

struct Boss {
  bool alive;
  int type;
  Vec3 pos;
  float hp, hp_max;
  int stage;                  // 0, 1, 2: faster and faster
  int cd, act, act_t, hurt, shown, roar;   // cd: pause before the next attack
  float sq, sq_v, sway;
  int target;                 // player it chases (-1 none)
  int target_t;               // frames with the same target
  float aggro[MAX_PLAYERS];   // recent damage of each player (it fades): whoever hits hard gets chased
  float face;                 // where it faces: slash and charge start on this side
  float vx, vz;               // walking velocity
  // Current action: wind-up (shorter at every stage), direction, charge.
  int wind;                   // wind-up frames (until the hit)
  float act_yaw;              // direction of the attack
  float lane, run;            // charge: metres of the lane, metres already covered
  int end_t;                  // charge: act_t at which the run ended (then the recovery)
  bool crash;                 // charge: the lane ends against an obstacle
  uint8_t hitmask;            // players already hit by this attack
  int last[2];                // last two attacks (no long repetitions)
  int alt;                    // mid and long range choices: the charge and the other attack in turn
  int idle_t;                 // frames ready to attack without an attack suited to the distance
  int queued;                 // attack right after this one (javelins after a charge), BA_NONE none
  // Walk: straight or towards the path's waypoint, "stuck" check and side step.
  Vec3 way, check;
  int check_t, side_t, stuck_n;
  float side;
  int repath;
  bool direct;
  // Drawing (they change only with the game): walking step, frames since the defeat (it falls
  // and vanishes in the dust).
  float phase, amp;
  int dead_t;
  // (0.7) Bosses that go under the ground (the Moon's worm): under it, out of reach as a monster with
  // Monster::under (shots, bombs and specials pass, nobody bumps into it, bots and rockets leave it
  // alone); the den it is in or going to (Level::dens); stones still to come in a volley; the point
  // of the attack being prepared (an eruption, the end of a slam). Cleared by boss_start.
  bool under;
  int den, shots;
  Vec3 aim;
  // (0.8) Bosses with two bodies (Mars: Phobos and Deimos, one health): which body is down in the arena
  // (form), its size when it is not that of the row (body_r, body_h: the radius and the height of
  // boss_r and boss_h; 0: BossDef::r, h) and where the other one is, up in the sky (sky: nothing hits
  // it; the view draws it there and the meteorites start from there). Cleared by boss_start.
  int form;
  float body_r, body_h;
  Vec3 sky;
  // (0.9) A boss with one body that flies (Venus: the dragon): how high above the ground it is now (0: on it),
  // set with boss_fly: from BOSS_ALOFT up nothing hits it and nobody bumps into it (Boss::under); the view
  // draws it there with its shadow on the ground. (Boss::sky is the other body of a boss with two.)
  float fly_h;
  // (0.10) The spokes of its fan of blows, how long each one was marked on the ground (the feathers of the winged messenger
  // fly no farther, also if a crate on one breaks meanwhile). 0: none. Cleared by boss_start.
  float fan_len[MAX_FAN];
  // (0.11) Its eye is shut (the Great Red Spot of Jupiter): the hits reach it but are lost in the wind (damage_boss: grey
  // numbers, no damage, no charge of the special, nothing to its aggro). 0: they pass (every other boss). Unlike Boss::under
  // the shots stop on it. Cleared by boss_start.
  uint8_t shut;
  // (0.12) The ring of blocks that turns round it (the Guardian of the Rings of Saturn): ring_n blocks (0: none, every other boss)
  // at ring_r from its middle, ring_half each, evenly round it from Boss::phase on; ring_hp what is left of each one. The heroes'
  // straight shots stop on the one they meet and break it (boss_ring_at, boss_ring_hit); they pass between two of them. exposed:
  // its core is uncovered (BossDef::hurt: it takes more). Cleared by boss_start.
  int ring_n;
  float ring_r, ring_half, ring_hp[8];
  uint8_t exposed;
  // (0.13) The way of its avalanche (the methane yeti of Uranus): the corners of its lanes marked on the ground, path_n stretches (0:
  // none), path_i the one it is rolling along. Cleared by boss_start.
  Vec3 path[4];
  uint8_t path_n, path_i;
};

struct Shot {
  bool alive;
  uint8_t kind;
  int8_t owner;               // 0..3 players, -1 monsters, -2 boss
  Vec3 pos, vel;
  float left;                 // metres left (straight shots)
  float dmg, r, yaw;
  int life, target;
  Vec3 dest;                  // lobbed shots: landing point
  uint64_t hit;               // monsters already hit (shots that pass through)
  bool hit_boss;
  bool special;               // shot of a special: does not charge the special
  uint8_t fx;                 // combo cards: SFX_BURN sets on fire, SFX_SLOW slows
  uint8_t pierce, bounce;     // PERFORANTE: monsters it can still pass through; RIMBALZO: bounces left
};
// 0.6, level cards: SFX_DEEP, Marzio's ice ball slows more (GELO PROFONDO); SFX_BLAST, Astro's
// rifle shot bursts where it hits (COLPI ESPLOSIVI).
enum { SFX_BURN = 1, SFX_SLOW = 2, SFX_DEEP = 4, SFX_BLAST = 8 };

struct Bomb {
  bool alive, lit;
  int8_t owner;               // who dropped or lit it (-1 none)
  int8_t item;                // bomb of the map: index of the item, -1 dropped by a player
  Vec3 pos;
  float vy;
  int fuse;
};

enum { PK_CUBE = 0, PK_PUFF, PK_SPARK, PK_LEAF, PK_FLAME, PK_SNOW };
struct Particle {
  bool alive;
  uint8_t col, kind;
  int life, life0;
  Vec3 pos, vel;
  float size, spin;
};

// Ground marks: where a lobbed shot lands, where a boss attack is about to spring up, explosions...
// Gladiator (0.5.1): MK_SWEEP the slash sector (centre pos, radius r, direction yaw), MK_LANE the
// charge lane (from pos towards yaw, len long, half width r); they fill up until fire_at.
// MK_ROOT: a crack (radius r, direction yaw) that opens at open_at; at fire_at its stones spring up
// and whoever stands on it (feet below 1 m) takes the damage it carries (dmg), once per attack: a hero
// hit by a crack is not hit again by the other cracks made in the same frame (cracks_update). Any
// planet can use it.
// (0.7) MK_WAVE: a shock wave (the Moon's golems): a ring that runs out on the ground from pos to the
// radius r in `life` frames; whoever is on the ground when its front passes under them takes dmg,
// once per wave (hitmask), and is pushed away from pos; jumping over it, it passes below. Made with
// wave_new; the bots jump over it.
// (0.8) MK_WEB: a cobweb on the ground (Mars: the spiders), a circle of radius r at pos for `life` frames:
// whoever has their feet on the ground inside it walks at half speed (player.cpp), the monsters do not
// care. Made with web_new.
// (0.9) MK_POOL: a pool on the ground (Venus), a circle of radius r at pos for `life` frames, of lava, of
// acid or a little cloud of sulfur (Marker::pool, POOL_*): it burns the heroes as the ground of the same
// kind (lava.cpp); the cloud of sulfur also whoever is in the air. Made with pool_new.
// (0.10) MK_TRAIL: Lesto's silver trail (the card SCIA D'ARGENTO: his dash leaves it), from pos towards yaw, len long and
// r wide on each side, for `life` frames: the monsters on the ground on it go slower (trail_step, combat.cpp). The heroes
// do not care.
enum { MK_LOB = 0, MK_ROOT, MK_RING, MK_BLAST, MK_SWEEP, MK_LANE, MK_WAVE, MK_WEB, MK_POOL, MK_TRAIL };
struct Marker {
  bool alive;
  uint8_t kind;
  Vec3 pos;
  float r;
  int t, life;                // t: frames elapsed
  int fire_at;                // cracks: when the stones spring up; slash and charge: when the hit starts
  int open_at;                // cracks: when the crack opens
  bool done;
  bool crash;                 // charge: the lane ends against an obstacle (it crashes there)
  float yaw, len;             // cracks, slash, charge: direction; charge: length (m); slash (0.6): half of its span if not
                              // the gladiator's (radians; 0: BOSS_SWEEP_HALF)
  float dmg;                  // (0.7) shock wave, crack: the damage it carries; (0.9) a sector (MK_SWEEP) of a flame that burns
                              // from fire_at until the mark fades (the breaths of Venus): its damage (0: a blow at fire_at)
  uint8_t hitmask;            // ...and the players it has already hit (a crack: hit by its attack)
  uint8_t pool;               // (0.9) a pool (MK_POOL): of what (POOL_*)
};
// (0.7) Shock wave: where its front is now (metres from the centre).
static inline float wave_front(const Marker& m) { return m.life > 0 ? m.r * (float)m.t / (float)m.life : m.r; }
// Half of the span of a slash mark.
static inline float marker_sweep_half(const Marker& m) { return m.len > 0.0f ? m.len : BOSS_SWEEP_HALF; }

// Damage and healing numbers: hits close together on the same target add up.
struct FloatText { bool alive; int life, key, value; uint32_t rgb; Vec3 pos; char txt[16]; };

// Power-ups left by the monsters (0.6, levels.cpp): every now and then a defeated monster leaves one
// of the four crate power-ups where it fell; it is taken by walking over it like those of the
// crates, blinks in its last DROP_WARN frames and disappears after DROP_FRAMES. At most MAX_DROPS
// lie on the ground at a time.
#define MAX_DROPS 4
const int DROP_FRAMES = 12 * 60, DROP_WARN = 3 * 60;
const int DROP_POP = 20;                      // it pops up for this many frames before it can be taken (as out of a crate)
// The chance in hundredths for each monster is MonDef::drop_pct (registry.h).
struct Drop {
  bool alive;
  uint8_t pw;                 // PW_*
  int t;                      // frames since it appeared
  Vec3 pos;                   // on the ground
};
// Is it drawn in this frame (tick: ui_tick)? In its last DROP_WARN frames it blinks, faster in the last third.
static inline bool drop_shown(const Drop& d, unsigned tick) {
  const int left = DROP_FRAMES - d.t;
  return left >= DROP_WARN || ((tick >> (left < DROP_WARN / 3 ? 2 : 3)) & 1u) == 0u;
}

// Player buttons for the menus: nav is the direction just chosen (0 none, 1 up, 2 down,
// 3 left, 4 right), with auto-repeat while held down.
enum { NAV_NONE = 0, NAV_UP, NAV_DOWN, NAV_LEFT, NAV_RIGHT };
struct PadState { uint16_t btn, prev; float lx, ly; int nav, nav_t, navdir; };

// --- cards (cards.cpp) ----------------------------------------------------------
// At the start of every map and after every cleared zone (if another one follows) every player
// chooses 1 card out of 3; they last until the end of the map. The combos go to a character only
// if another player uses the given teammate.
enum CardId {
  CA_NONE = 0,
  CA_BOMBAROLO, CA_PASSO, CA_PELLE, CA_RICARICA, CA_SUPER, CA_PESANTI, CA_GITTATA, CA_MERENDA,
  CA_SCUDO, CA_VITA, CA_CALAMITA, CA_BOMBE, CA_GENEROSO, CA_PERFORANTE, CA_RIMBALZO,
  CA_COLPI_FUOCO, CA_COLPI_GELO, CA_SCHEGGE_FUOCO, CA_SCHEGGE_GELO, CA_VAPORE,   // combo
  // 0.6, level cards: three for each hero, in the order of CH_*, unlocked at levels 3, 6 and 9
  // (card_hero, card_level). A new hero adds its three at the end.
  CA_RAFFICA, CA_QUARTO_RAZZO, CA_ESPLOSIVI,                 // Astro
  CA_SETTE_SCHEGGE, CA_GRANDE_BALZO, CA_ANELLO_DOPPIO,       // Mochi
  CA_GELO_PROFONDO, CA_GRANDE_TEMPESTA, CA_QUARTA_PALLA,     // Marzio
  CA_SERBATOIO, CA_SETTE_BOLLE, CA_FIAMMA_LUNGA,             // Zolfo
  CA_GOCCE_RIMBALZO, CA_SCATTO_LUNGO, CA_SCIA_ARGENTO,       // (0.10) Lesto
  CA_CATENA_LUNGA, CA_GRANDE_PIOGGIA, CA_FULMINI_STORDENTI,  // (0.11) Nembo
  CA_ANELLO_GRANDE, CA_DUE_ANELLI, CA_ANELLI_GELATI,         // (0.12) Anello
  CA_SCHEGGE_FITTE, CA_VALANGA_LUNGA, CA_VALANGA_GELATA,     // (0.13) Rotolo
  CA_BOLLE_GRANDI, CA_ONDA_ALTA, CA_ACQUA_CHIARA,            // (0.14) Marea
  NCARDS
};
const int CA_LEVEL_FIRST = CA_RAFFICA;
static_assert(NCARDS == CA_LEVEL_FIRST + 3 * NCHARS, "tre carte di livello per ogni eroe, nell'ordine degli eroi");
static_assert(NCARDS <= 64, "le carte prese stanno in un uint64_t (Player::cards)");
// Level card: whose it is and from which level it is offered (0: not a level card).
static inline bool card_is_level(int c) { return c >= CA_LEVEL_FIRST && c < NCARDS; }
static inline int card_hero(int c) { return card_is_level(c) ? (c - CA_LEVEL_FIRST) / 3 : -1; }
static inline int card_level(int c) { return card_is_level(c) ? 3 * ((c - CA_LEVEL_FIRST) % 3 + 1) : 0; }
// The card that hero ch unlocks at level lv (3, 6 or 9), CA_NONE at the other levels.
static inline int level_card(int ch, int lv) {
  return ch >= 0 && ch < NCHARS && lv >= 3 && lv <= 9 && lv % 3 == 0 ? CA_LEVEL_FIRST + 3 * ch + lv / 3 - 1 : CA_NONE;
}
struct CardDef {
  const char* name;        // as it is shown (capitals)
  const char* desc;        // description (ASCII)
  const char* brief;       // shorter, for the narrow boxes of 4 players (NULL: desc)
  bool combo;
};
extern const CardDef CARDS[NCARDS];
struct CardOffer {
  uint8_t card[3];
  int8_t n, sel;           // cards offered, item the cursor is on
  bool on, done;           // has an offer (was in the game when it opened) / has already chosen
  bool shown;              // (0.5.4) pressed A on the "RITIRA LE TUE CARTE" banner: sees their cards
};
const int CARDS_CLOSE_FRAMES = 20;   // when everyone has chosen, it closes after this long
const int CARDS_CLEAR_DELAY = 40;    // zone cleared: "ZONA LIBERA!" is shown, then the cards
const int CARDS_TIMEOUT = 60 * 60;   // whoever does not choose within a minute (pad off?) takes the one under the cursor
const int CARDS_BANNER_MIN = 15;     // (0.5.4) the banner has been up this long before A counts: no choices by mistake
enum { EL_NONE = 0, EL_FIRE, EL_SNOW };   // fire or snow shots (for VAPORE)

// Grid of the distance fields (flow.cpp): half-metre cells over the whole map.
#define FLOW_W (LV_MAX_W * 2)
#define FLOW_H (LV_MAX_H * 2)
#define FLOW_FAR 0xFFFF
#define FLOW_BLOCK 0xFFFE      // (0.9) a blocked cell, in the field itself (flow_build)

// Bots (bot.cpp): what each automatic player is doing.
struct Bot {
  Vec3 last, goal;
  int check_t, side_t, jump_t, strafe_t, field_t, menu_t;
  float side, strafe;
  int orbit_t;                        // gladiator: frames before the direction of circling around it can change
  float orbit;                        // ...and the direction (+1 / -1)
  bool l1_prev, a_prev, field_ok;
  unsigned card_seq;                  // card choice already seen
  int card_t, card_want, card_wait;
  int cage_t;                         // how long they have been trying to open the explorer's capsule
  int heal_t, heal_off;               // how long they have been chasing a talisman / for how long to leave them alone
  int flood_seen;                     // (0.9) the phase of the lava that rises when the field was built (FLOOD_*)
  Vec3 camp;                          // (1.0) the zone done, nobody around: where they have been for camp_t frames without getting a metre away...
  int camp_t, trust_t;                // ...and for how long they follow the path without turning at the edges (trust_t)
  bool field_cost;                    // (0.9) ...and whether it crosses the ground that burns (FLOW_HOT_COST: no other way)
  uint16_t field[FLOW_W * FLOW_H];
};

// A save as the slot screens show it (game/screens/slots.cpp): the farthest planet reached with its
// round, the stars of that round, the open maps, the play time.
struct SlotView { int state, world, giro, stars, smax, open, total; uint32_t seconds; char name[SAVE_NAME_LEN]; };

// State that outlives game_init (until 0.5.4 it lived in module variables): session settings, caches
// that are rebuilt when needed, what this console sees of the network, the menus' notices. game_init
// keeps it; game_create sets its defaults.
struct GameSession {
  // game.cpp
  bool settings_dirty;          // pause settings to be saved
  NetView net_view;             // what is on the network (network pages)
  int net_req, net_req_arg;     // request of the menus to the core (NR_*)
  int net_local;                // player of this console in a LAN game (-1: none)
  int net_wait;                 // frames this console has been waiting for the network
  uint8_t net_silent;           // consoles that have not answered for a while
  bool quit;                    // Exit chosen from the title
  GameEvents events;            // who listens to the game (game_set_events)
  // bot.cpp
  Bot bot[MAX_PLAYERS];
  int bot_lag;                  // tests: the marks on the ground are seen this many frames late (bot_set_lag)
  // (0.10) The paths of the bots towards the shade of the sun that is coming (one field for all of them: towards the
  // nearest cell in the shade of the zone), built again for another map (sun_field_at: its level_serial) or zone, another
  // shade (sun_field_shade: the Game::sun_shade it was built for; each sun works out its own when it is announced, also
  // from the same side after the crates or the coils went down) or other crates and targets standing in the way
  // (sun_field_crates: mon::crates_whole).
  uint16_t sun_field[FLOW_W * FLOW_H];
  bool sun_field_ok;
  unsigned sun_field_at;
  int sun_field_zone;
  int sun_field_crates;
  uint8_t sun_field_shade[LV_MAX_H][(LV_MAX_W + 7) / 8];
  // (0.11) The same towards the lee of the gust that is coming (Game::gust_lee), with the updrafts as shortcuts: built again
  // for another map or zone, another lee, other crates and targets standing.
  uint16_t gust_field[FLOW_W * FLOW_H];
  bool gust_field_ok;
  unsigned gust_field_at;
  int gust_field_zone;
  int gust_field_crates;
  uint8_t gust_field_lee[LV_MAX_H][(LV_MAX_W + 7) / 8];
  // flow.cpp: blocked cells (1 blocked, 2 free but next to an obstacle, 0 free) and grid size
  uint8_t flow_blk[FLOW_W * FLOW_H];
  int flow_w, flow_h;
  // monsters.cpp: distance field towards the players, and the one of the big walkers (the gladiator,
  // the mini-bosses on foot: free cells, steps to the target, Dijkstra heap)
  uint16_t mon_flow[FLOW_W * FLOW_H];
  bool mon_flow_ok;
  int mon_flow_t;
  // (0.9) The same towards the players going round the lava, the acid and the crust: for the walkers of the
  // other planets on a map that has them (built only then: mon_flow_cold_ok).
  uint16_t mon_flow_cold[FLOW_W * FLOW_H];
  bool mon_flow_cold_ok;
  // (1.0) And for the walkers wider than a metre (MON_WIDE: the colossus, the walrus, the crab), where they fit: the common field took
  // them into the gaps one metre wide, and there they stayed (built only with one of them in play).
  uint16_t mon_flow_wide[FLOW_W * FLOW_H];
  bool mon_flow_wide_ok;
  uint8_t boss_free[FLOW_W * FLOW_H];
  uint16_t boss_field[FLOW_W * FLOW_H];
  int16_t boss_hpos[FLOW_W * FLOW_H];
  uint16_t boss_heap[FLOW_W * FLOW_H];
  int boss_hn, boss_bw, boss_bh, boss_free_t, boss_field_t, boss_crates;
  float boss_off;               // (0.6) where the nodes of boss_free are in their squares (FIT_MID, FIT_EDGE in level.h)
  int boss_body;                // (0.9) the body of the big walker of boss_free (BODY_*; 0: BODY_WALK | BODY_PIT)
  bool boss_field_ok;
  Vec3 boss_goal;
  // cards.cpp
  bool cards_on;                // game_set_cards_enabled: for the whole session
  // menu.cpp
  int info_t;                   // temporary notice in the menus
  char info[256];
  int net_err_seen;             // network errors already shown (NetView::error_seq)
  bool lobby_join;              // the waiting room is the one of a console that joined
  SlotView slot_view[SAVE_SLOTS];
  uint32_t level_serial;        // grows at every map load: the views build the geometry of the new one
};

// (0.15) Contro (duel.cpp).
enum { DU_READY = 0, DU_PLAY, DU_OVER, DU_END };
struct Duel {
  bool on, menu;
  int arena;                    // planet of the arena under the cursor (WORLD_*)
  uint8_t team[MAX_PLAYERS];
  bool cpu[MAX_PLAYERS];
  int state, t, winner;
  int score[2], flash[2];
  int8_t last_by[MAX_PLAYERS];
  int last_t[MAX_PLAYERS];
  float ammo[MAX_PLAYERS];
  int16_t gone[LV_MAX_ITEMS], broken[LV_MAX_DYN];
  Vec3 menu_at;                 // where the four of them stand in the menus (duel_menu_find)
};

struct Game {
  // Screens and menus.
  int screen, screen_t;
  int menu_sel, menu_owner;
  bool joined[MAX_PLAYERS], ready[MAX_PLAYERS];
  int pick[MAX_PLAYERS];
  int chars_t;
  int map_sel, map_shown, map_load_t;
  char map_note[120];
  int slots_mode, slots_sel, slots_pop, slots_pop_sel;   // saves (SL_*, slot under the cursor, SP_*, popup item)
  int lang_sel;
  int name_mode, name_slot, name_row, name_col;          // name keyboard (NM_*, slot, key under the cursor)
  bool name_overwrite;                                   // new game in place of another one (B goes back to the slots)
  char name_buf[SAVE_NAME_LEN];
  int pause_owner, pause_sel;
  bool paused;
  // LAN play (0.5.4): LAN game (the same on all the consoles), slots with a console connected,
  // "finire la partita in rete?" popup; game found under the cursor (waiting room).
  bool net;
  uint8_t net_consoles;
  bool net_pop;
  int lobby_sel;
  // (0.5.6) "Salvare la partita anche su questa console?" over the games found: the chosen game and
  // the slot where it would go (the one that already has it, or the first free one; -1 all full).
  bool lobby_pop;
  uint64_t join_id;
  uint32_t join_session;
  int join_slot;
  bool join_linked;
  bool pause_help;            // the controls box is open in the pause
  bool pause_gfx;             // (0.5.6) the GRAFICA popup is open in the pause...
  int gfx_sel;                // ...with this item selected (GF_*)
  uint8_t aim_level[MAX_PLAYERS];   // aim chosen by each player in the pause (AIM_XSOFT...)
  int aa_max, aa_level, aa_cap;     // antialiasing (graphics only): the renderer's maximum samples (0: none) /
                                    // pause choice (0, 1 the best, 4, 8) / session cap (8 or 4)
  // Campaign. loop: round of the current map's planet, from 0 (taken from the save when the map
  // starts; the monsters have more health, damage and speed at every round).
  int map_idx, loop;
  bool level_ok;
  Level L;
  Player pl[MAX_PLAYERS];
  Monster mo[MAX_MONSTERS];
  Boss boss;
  Shot sh[MAX_SHOTS];
  Bomb bo[MAX_BOMBS];
  Particle pa[MAX_PARTICLES];
  FloatText ft[MAX_FLOATS];
  Marker mk[MAX_MARKERS];
  bool item_on[LV_MAX_ITEMS];
  int item_t[LV_MAX_ITEMS];
  uint8_t item_pw[LV_MAX_ITEMS];  // power-up that came out of that crate (PW_*), decided when it breaks
  float squash[LV_MAX_DYN];     // bushes and grass flattened by whoever walks through them
  int crate_hit[LV_MAX_DYN];    // crates just hit (they wobble)
  int tramp_t[LV_MAX_DYN];      // trampolines just used
  bool start_tap[MAX_PLAYERS];  // START pressed and released at once (from the core)
  int bots;                     // the first "bots" players are driven by the computer (tests)
  Vec3 last_vis[MAX_PLAYERS];   // where the monsters last saw each player
  int boss_seq;                 // boss attacks made so far (for the alternation)
  int zone, phase, phase_t;
  int wave, spawn_left[MO_NTYPES], spawn_cd, spawn_wait, enemies_left;
  uint32_t rng;
  unsigned tick, ui_tick;       // ui_tick advances also in the pause and in the menus
  int time_frames;              // frames towards the next second of play time of the active save
  PadState in[MAX_PLAYERS];
  float shake;                  // screen shake (explosions, slams): the view adds it to its camera
  float gate_want[LV_MAX_GATES];
  char msg[160], msg2[224];        // already in the chosen language (tr when the message is made)
  int msg_t, msg_size;
  uint32_t msg_rgb;
  int kills, deaths, wipes, maps_done;
  int restarts;                 // maps restarted from the start in this session
  bool wipe_cleared;
  bool wipe_map;                // PH_WIPE: at the end the map restarts from the start (otherwise only the zone)
  int mvp;
  int lives_kept[MAX_PLAYERS];  // lives of whoever left the game in this attempt (-1: nobody)
  bool vita_kept[MAX_PLAYERS];  // ...and whether they had taken VITA EXTRA (rejoining does not give it back)
  // Stats of whoever left the game in this map (also before a map restart): they get them back
  // when rejoining.
  bool stats_kept[MAX_PLAYERS];
  int kills_kept[MAX_PLAYERS], deaths_kept[MAX_PLAYERS];
  float dmg_kept[MAX_PLAYERS];
  // Cards: while the choice is open the game stays still as in the pause (ui_tick advances).
  bool cards_open;
  int cards_t;                  // frames since everyone chose
  int cards_age;                // frames since the choice opened
  int cards_due;                // zone just cleared: frames before the choice opens
  unsigned cards_seq;           // choices opened so far (for the bots)
  int boss_thirds;              // (0.5.6) thirds of the gladiator's health already rewarded with a choice in this map
  int boss_card_due;            // (0.5.6) thirds it has just lost: the choice opens at the end of the step (0 none)
  CardOffer offer[MAX_PLAYERS];
  // Hidden capsule with the explorer, and stars of the current map.
  bool explorer_free;           // capsule opened in this map
  int expl_t;                   // frames since they came out (-1: still in the capsule)
  Vec3 expl_pos;
  float expl_yaw;
  int help_t;                   // how long until they call "aiuto!" again
  int map_wipes;                // times the map restarted from the start in this visit (star 3)
  uint8_t stars_got, stars_new; // stars won at the end of the map / the new ones for the save
  uint8_t stars_had;            // stars of the map in the save before this time
  // Planet boss beaten: outcome of the round, for the end-of-map screen.
  bool giro_done;               // the round has been checked (end of the arena)
  bool giro_up;                 // next round opened (the planet's stars start again from zero)
  int giro_stars, giro_was;     // stars of the planet in the round just finished; that round
  // --- 0.6: zone tasks and mini-boss -----------------------------------------------------------
  // One zone of every map has a task instead of "clear the zone" (destroy the targets the monsters
  // come from, hold out for a while, escort the cart) and the last zone ends with a mini-boss.
  // State of the task and of the mini-boss of the current zone: fields below this comment.
  bool task_done;               // the task of the current zone is done (true also in a zone without a task)
  int task_t;                   // "resisti": frames left of the countdown; "abbatti": frames before the targets' next call
  int task_msg_t;               // frames before the task is announced (after the message of the map or of the restart; 0: done)
  float task_hp;                // "abbatti": health of a whole target in this attempt (players in play, round)
  float cart_s;                 // "scorta": metres covered by the cart along its track
  int cart_why;                 // ...whether it moves or why it does not (CART_*), for the HUD and the bots
  int mb_state;                 // mini-boss of the map (MB_*)
  int mb_t;                     // ...frames left of its announcement (MB_WARN) or elapsed since its defeat (MB_DEAD)

  // --- 0.6: hero levels, level cards, power-ups dropped by the monsters -------------------------
  // Every hero has a level (1-10) from the experience saved in the game being played; the levels
  // are read when the map starts and do not change during it. Experience earned by the team in
  // this attempt, levels in use, loose power-ups: fields below this comment.
  uint8_t hero_lv[NCHARS];      // level in use of each hero in this map (0: no map started yet, counts as 1)
  int xp_run;                   // experience earned by the team in this attempt, not yet given to the heroes
  // For the end-of-map screen (they do not change the game): experience each hero got in this visit
  // to the map (every attempt of it) and the experience it had before.
  int xp_gain[NCHARS];
  uint32_t xp_before[NCHARS];
  Drop drop[MAX_DROPS];         // power-ups left by the monsters, lying on the ground

  // --- 0.6: menus --------------------------------------------------------------------------------
  // Planet under the cursor in SCEGLI LA MAPPA and whatever else the new menus need: fields below
  // this comment.
  // Menu state like map_sel and pick: it changes only with the pads, the same on every console of a
  // LAN game. planet_sel: planet (WORLD_*) under the cursor in SCEGLI LA MAPPA; when it has maps,
  // map_sel is one of them. hero_cur: hero (0..NHEROES-1) under each player's cursor in CHI GIOCA?,
  // which also goes over the heroes still to unlock; pick stays the last playable one it was on.
  int planet_sel;
  int hero_cur[MAX_PLAYERS];

  // --- 0.8: Mars, the sand storm (storm.cpp) --------------------------------------------------------
  // Only on the maps with storms (Level::storm_every > 0; elsewhere all of this stays zero): the phase
  // (STORM_*), frames since it began, frames before the next announcement (it counts down in every
  // phase: one storm every storm_every seconds, +-5), where the wind pushes (a yaw: its direction on the
  // ground) and, worked out when the wind starts, the cells in the lee of a windbreak (bit cx of row cz).
  int storm, storm_t, storm_next;
  float storm_yaw;
  uint8_t storm_lee[LV_MAX_H][(LV_MAX_W + 7) / 8];

  // --- 0.9: Venus, the lava that rises (lava.cpp) ----------------------------------------------------
  // On the maps with it (Level::flood_every > 0) and when the boss makes it rise (lava_rise; elsewhere all of
  // this stays zero): the phase (FLOOD_*), frames since it began, frames before the next announcement of the
  // map's calendar (it counts down in every phase), how many frames the crust stays lava in this one.
  int flood, flood_t, flood_next, flood_high;
  // Its big message keeps its place (msg_hold frames: its own and a moment more): a big message that comes meanwhile
  // waits (show_msg: the newest one, its texts, colour, size and frames in msg_wait*), then comes whole (lava_update).
  int msg_hold, msg_wait_t, msg_wait_size;
  uint32_t msg_wait_rgb;
  char msg_wait[160], msg2_wait[224];

  // --- 0.10: Mercury, the sun that burns (sun.cpp) ----------------------------------------------------
  // On the maps with it (Level::sun_every > 0) and when the boss calls it (sun_flare; elsewhere all of this stays zero):
  // the phase (SUN_*), frames since it began, frames before the next announcement of the map's calendar (it counts down
  // in every phase), how many frames the flare lasts this time, where the light goes (a yaw: one of the 8 directions on
  // the ground) and, worked out when it is announced, the cells in the shade (bit cx of row cz: up to SUN_SHADE cells
  // behind whatever stands at least 1 m high, as the lee of a storm, and the cells 'n' of the map).
  int sun, sun_t, sun_next, sun_len;
  float sun_yaw;
  uint8_t sun_shade[LV_MAX_H][(LV_MAX_W + 7) / 8];

  // --- 0.11: Jupiter, the gusts (storm.cpp) ------------------------------------------------------------
  // On the maps with them (Level::gust_every > 0) and when the boss calls one (gust_call; elsewhere all of this stays zero):
  // the phase (GUST_*), frames since it began, frames before the next announcement of the map's calendar (it counts down in
  // every phase), how many frames the wind blows this time, where it pushes (a yaw: one of the 8 directions on the ground)
  // and, worked out when it is announced, the cells in the lee of a windbreak (bit cx of row cz: up to STORM_LEE cells behind
  // whatever stands at least 1 m high, as the lee of a sand storm of Mars).
  int gust, gust_t, gust_next, gust_len;
  float gust_yaw;
  // --- 0.14: Neptune, the tide (worlds/nettuno_mare.cpp) ------------------------------------------------
  // On the maps with currents (Level::flow_cells > 0; elsewhere all of this stays zero): tide TIDE_*, tide_t the frames in that state (up
  // to TIDE_FULL), tide_next the frames to the next announcement (0: none), tide_turned 1 while the currents run the other way round.
  int tide, tide_t, tide_next, tide_turned;
  uint8_t gust_lee[LV_MAX_H][(LV_MAX_W + 7) / 8];

  // --- 0.15: Contro, two against two (duel.cpp) ----------------------------------------------------------
  // on: the map in play is an arena of Contro (Level::duel); elsewhere all of the rest stays as the menus left it and the game never
  // reads it. menu: the menus are those of Contro (the arena and the teams). team: 0 red, 1 blue; cpu: the computer plays that hero.
  // state DU_*, t: frames left (DU_OVER: frames of extra time); score of the two teams; last_by, last_t: who struck a hero last (player
  // + 1) and for how many more frames a fall is theirs; ammo: to see who has just struck; flash: a point just scored (HUD); gone, broken:
  // for how many frames an item has been taken, a crate broken (they come back).
  Duel duel;

  GameSession session;          // keep it last: game_init clears everything before it
};




// Events (game.h): the game announces, the view of this console listens. Output only: nothing in the
// game depends on them.
static inline void ev_sound(const Game& g, int id, Vec3 pos) {
  if (g.session.events.sound_at) g.session.events.sound_at(g.session.events.ctx, id, pos);
}
static inline void ev_sound_ui(const Game& g, int id) {
  if (g.session.events.sound_ui) g.session.events.sound_ui(g.session.events.ctx, id);
}
static inline void ev_camera(const Game& g, int how) {
  if (g.session.events.camera) g.session.events.camera(g.session.events.ctx, g, how);
}

// Gravity of the planet of the map in play, in m/s^2 (0.7): the Earth's 22, as GRAVITY was until 0.6.
static inline float grav(const Game& g) { return WORLDS[g.L.world >= 0 && g.L.world < NWORLDS ? g.L.world : 0].gravity; }
// (0.7) Lobbed shots rise as high on every planet: a lob that on the Earth flies for T seconds flies
// for this long on the planet of the map (longer where gravity is lower: on the Moon 1.58 times). On
// the Earth the factor is exactly 1 (the game stays the same). Every lob is launched with it: mon::lob
// for monsters and bosses, the heroes' lobs in player.cpp.
static inline float lob_time(const Game& g, float T) { return T * sqrtf(WORLDS[WORLD_TERRA].gravity / grav(g)); }

static inline uint64_t card_bit(int c) { return 1ull << c; }
static inline bool has_card(const Player& p, int c) { return ((p.cards >> c) & 1u) != 0u; }
// Character values with the cards: used by the game, the drawing (aim, bars) and the bots.
// Without the card they stay exactly those of CHARS.
static inline float pl_speed(const Player& p) {
  const float s = has_card(p, CA_PASSO) ? CHARS[p.ch].speed * 1.15f : CHARS[p.ch].speed;
  return p.pw_t[PW_SPEED] > 0 ? s * PW_SPEED_K : s;   // VELOCITA' (crate power-up)
}
static inline float pl_range(const Player& p) {
  const float r = has_card(p, CA_GITTATA) ? CHARS[p.ch].range * 1.25f : CHARS[p.ch].range;
  if (has_card(p, CA_ANELLO_GRANDE)) return r * 1.3f;          // (0.12) ANELLO GRANDE (Anello, level 3)
  return has_card(p, CA_FIAMMA_LUNGA) ? r * 1.3f : r;          // FIAMMA LUNGA (Zolfo, level 9)
}
// Level cards (0.6): how many shots, how wide, how much. Without the card, the numbers of 0.5.
static inline int pl_burst_n(const Player& p) { return has_card(p, CA_RAFFICA) ? 4 : 3; }            // Astro: shots of a burst
static inline int pl_rockets_n(const Player& p) { return has_card(p, CA_QUARTO_RAZZO) ? 4 : 3; }     // Astro: rockets of the special
static inline int pl_shards_n(const Player& p) { return has_card(p, CA_SETTE_SCHEGGE) ? 7 : 5; }     // Mochi: shards of a shot
static inline int pl_ring_n(const Player& p) { return has_card(p, CA_ANELLO_DOPPIO) ? 18 : 12; }     // Mochi: shards of the leap
static inline int pl_frost_n(const Player& p) { return has_card(p, CA_QUARTA_PALLA) ? 4 : 3; }       // Marzio: ice balls of a shot
static inline int pl_lava_n(const Player& p) { return has_card(p, CA_SETTE_BOLLE) ? 7 : 5; }         // Zolfo: bubbles of the eruption
// (0.10) Lesto: how far his dash goes (SCATTO LUNGO: +50%), the drops that bounce once on walls, rocks and trees
// (GOCCE A RIMBALZO), the silver trail of the dash (SCIA D'ARGENTO).
static inline float pl_dash_len(const Player& p) { return has_card(p, CA_SCATTO_LUNGO) ? CHARS[CH_LESTO].sp_range * 1.5f : CHARS[CH_LESTO].sp_range; }
const int LESTO_DROPS = 4;                                  // drops of a burst
const float DASH_MIN = 0.5f;                                // a shorter dash (a wall, a hole right ahead) does not start: the charge stays
const float DASH_DMG = 60.0f;                               // to every monster (and to the boss) the dash goes through
const int DASH_FRAMES = 14;                                 // how long the dash lasts (whatever its length)
const int TRAIL_FRAMES = 180;                               // how long the silver trail stays (3 s)
const float TRAIL_SLOW = 0.5f;                              // ...and the speed it leaves to the monsters on it
const float FROST_SLOW = 0.6f, FROST_SLOW_DEEP = 0.4f;    // Marzio's ice: speed left to the monster (GELO PROFONDO: -60%)
const float BLAST_SHOT_K = 0.4f, BLAST_SHOT_R = 1.2f;     // COLPI ESPLOSIVI: share of the shot's damage, within this many metres
// (0.11) Nembo, the storm cloud of Jupiter. His bolt: on the monster (or the boss, a target of the task, a crate) nearest within
// his range in the cone of the aim (NEMBO_CONE on each side; none: straight along the aim, to the first wall), NEMBO_DMG_FIRST,
// then it hops to the nearest one within NEMBO_HOP of the last, never twice on the same, NEMBO_DMG_HOP each, as many in all as
// pl_chain_n (CATENA LUNGA: 4 instead of 3). His rain of lightning (the special): NEMBO_RAIN_BOLTS bolts, one every
// NEMBO_RAIN_EVERY frames, on the circle of the aim (pl_sp_w: GRANDE PIOGGIA +40%), each NEMBO_RAIN_DMG to whoever is in it
// (FULMINI STORDENTI: the monsters stunned NEMBO_STUN frames, monster_stun). The gusts never push him (pl_gustproof).
static inline int pl_chain_n(const Player& p) { return has_card(p, CA_CATENA_LUNGA) ? 4 : 3; }
const float NEMBO_CONE = 0.8f, NEMBO_HOP = 4.0f, NEMBO_DMG_FIRST = 14.0f, NEMBO_DMG_HOP = 10.0f, NEMBO_RAIN_DMG = 30.0f;
const int NEMBO_RAIN_BOLTS = 6, NEMBO_RAIN_EVERY = 12, NEMBO_STUN = 60;
// (0.12) Anello, the sprite of the rings of Saturn. His ring: BOOM_V metres a second out and back, BOOM_R wide (ANELLO GRANDE:
// +50%, and 30% farther), BOOM_DMG to every monster (and to the boss) on the way out and again on the way back; with DUE ANELLI
// two of them, BOOM_FAN radians on each side of the aim, BOOM_TWO_K of the damage each; ANELLI GELATI: whoever they strike goes
// at BOOM_SLOW of its speed for BOOM_SLOW_T frames. The special: the rings turn round him for ORBIT_FRAMES frames, ORBIT_R from
// him: every ORBIT_EVERY frames ORBIT_DMG to whoever touches them, and the shots of the monsters and of the bosses that come
// within them end there. A block that slides does not push him: he hops onto it (slide.cpp).
const float BOOM_V = 15.0f, BOOM_R = 0.42f, BOOM_DMG = 15.0f, BOOM_FAN = 0.2f, BOOM_TWO_K = 0.75f, BOOM_SLOW = 0.6f;
const int BOOM_SLOW_T = 120, RING_LIFE = 180;
const float ORBIT_R = 1.8f, ORBIT_DMG = 20.0f;
const int ORBIT_FRAMES = 300, ORBIT_EVERY = 30;
static inline float pl_boomerang_r(const Player& p) { return has_card(p, CA_ANELLO_GRANDE) ? BOOM_R * 1.5f : BOOM_R; }
// Width of the special's aim: for Mochi the radius of the blast where the leap lands (GRANDE BALZO: +40%); (0.11) for Nembo the
// radius of his rain of lightning (GRANDE PIOGGIA: +40%).
static inline float pl_sp_w(const Player& p) {
  return has_card(p, CA_GRANDE_BALZO) || has_card(p, CA_GRANDE_PIOGGIA) ? CHARS[p.ch].sp_w * 1.4f : CHARS[p.ch].sp_w;
}
// Range of the special: for Marzio the radius of the storm (GRANDE TEMPESTA: +30%).
static inline float pl_sp_range(const Player& p) {
  return has_card(p, CA_GRANDE_TEMPESTA) ? CHARS[p.ch].sp_range * 1.3f : CHARS[p.ch].sp_range;
}
// The bar of the normal shot (SERBATOIO GRANDE: Zolfo's fuel, +50%).
static inline float pl_ammo_max(const Player& p) {
  return has_card(p, CA_SERBATOIO) ? CHARS[p.ch].ammo_max * 1.5f : CHARS[p.ch].ammo_max;
}
// (0.9) Zolfo, the fire of Venus: the lava, the acid, the crust and the pools neither burn nor slow him (the
// shots of the monsters do hurt him).
static inline bool pl_fireproof(const Player& p) { return p.ch == CH_ZOLFO; }
// Hero levels (0.6): the level in use in this map and what it gives. At level 1 the factors are
// exactly 1: the game is the one without levels.
static inline int lv_in_use(const Game& g, int ch) { return ch >= 0 && ch < NCHARS && g.hero_lv[ch] > 1 ? g.hero_lv[ch] : 1; }
static inline float level_hp_k(int lv) { return 1.0f + 0.04f * (float)(lv - 1); }
static inline float level_dmg_k(int lv) { return 1.0f + 0.03f * (float)(lv - 1); }
static inline float hero_hp(const Game& g, int ch) { return CHARS[ch].hp * level_hp_k(lv_in_use(g, ch)); }
// Damage dmg dealt by player p's hero (shots, special, burns: not the bombs).
static inline float pl_dmg(const Game& g, const Player& p, float dmg) { return dmg * level_dmg_k(lv_in_use(g, p.ch)); }
static inline float pl_special_cost(const Player& p) {
  return has_card(p, CA_SUPER) ? CHARS[p.ch].special_cost * 0.65f : CHARS[p.ch].special_cost;
}
static inline int pl_reload_wait(const Player& p) {
  return has_card(p, CA_RICARICA) ? (CHARS[p.ch].reload_wait * 3 + 2) / 5 : CHARS[p.ch].reload_wait;
}
static inline float pl_reload_frames(const Player& p) {
  return has_card(p, CA_RICARICA) ? (float)CHARS[p.ch].reload_frames * 0.6f : (float)CHARS[p.ch].reload_frames;
}
static inline int pl_bombs_cap(const Player& p) { return has_card(p, CA_BOMBAROLO) ? 4 : MAX_BOMBS_CARRIED; }

static inline int aim_level_of(const Game& g, int i) { const int l = g.aim_level[i]; return l < (int)NAIMLEVELS ? l : AIM_DEFAULT; }
static inline const AimTune& aim_tune(const Game& g, int i) { return AIM_TUNE[aim_level_of(g, i)]; }

static inline uint32_t rng_next(Game& g) {
  uint32_t x = g.rng;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  return g.rng = x;
}
static inline float rng_f(Game& g) { return (float)(rng_next(g) >> 8) * (1.0f / 16777216.0f); }   // [0, 1)
static inline float rng_s(Game& g) { return rng_f(g) * 2.0f - 1.0f; }                             // [-1, 1)
// Random vector (x and z in [-sx, sx) and [-sz, sz), y in [y0, y0 + sy)). The calls to the
// generator always go in separate statements: the evaluation order of a function's arguments is
// not fixed by C++ and two compilers would give different games.
static inline Vec3 rng_vec(Game& g, float sx, float y0, float sy, float sz) {
  const float x = rng_s(g) * sx;
  const float y = y0 + rng_f(g) * sy;
  const float z = rng_s(g) * sz;
  return v3(x, y, z);
}
static inline float dist2d(Vec3 a, Vec3 b) {
  const float dx = a.x - b.x, dz = a.z - b.z;
  return sqrtf(dx * dx + dz * dz);
}
static inline Vec3 dir_yaw(float yaw) { return v3(d_sin(yaw), 0.0f, d_cos(yaw)); }
static inline float yaw_of(float dx, float dz) { return d_atan2(dx, dz); }
static inline bool pad_down(Game& g, int i, int b) { return (g.in[i].btn >> b) & 1u; }
static inline bool pad_pressed(Game& g, int i, int b) { return ((g.in[i].btn & ~g.in[i].prev) >> b) & 1u; }

// --- game.cpp ---
int count_active(Game& g);
int count_alive(Game& g);
int count_in_play(Game& g);      // active and not yet out of lives
int count_monsters(const Game& g);
// The big message in the middle of the screen for `frames` frames. (0.9) While the announcement of the lava that rises
// is on the screen it waits for its end (Game::msg_hold), unless the fight is over (everyone down, the map won).
void show_msg(Game& g, const char* big, const char* small, uint32_t rgb, int size, int frames);
float diff_hp(Game& g);          // monster multipliers according to the campaign round
float diff_dmg(Game& g);
const float PLANET_DMG_UP = 0.08f, PLANET_HP_UP = 0.03f;     // (1.0) more for each planet after the Earth
float planet_hp(Game& g);
float diff_speed(Game& g);
void start_map(Game& g, int idx);      // loads the map and starts from zone 1
void game_request_quit(Game& g);
bool load_map_preview(Game& g, int idx);
Vec3 finale_spot(const Game& g, int hero);   // (1.0) where each of the nine heroes stands at the end of the journey
Vec3 menu_spot(const Game& g, int i);        // where player i's character stands in the menus
void settings_changed(Game& g);  // aim, antialiasing or volumes changed (already in save_data): written when the pause closes
void stars_late_explorer(Game& g);   // explorer rescued when the map was already finished (end-of-map party)
// Planets and rounds (data in the save, maps from maps.h).
int world_giro(int w);            // round of planet w, from 1
int world_maps(int w);            // maps of planet w in the campaign
int world_stars(int w);           // stars of planet w in the current round
int giro_need(int w);             // stars needed for the next round of planet w (GIRO_STARS with 4 maps)
int world_first_map(int w);       // index of the planet's first map (-1 if it has none)
int map_in_world(int i);          // position of map i in its planet (0 = the first)
bool map_unlocked(int i);         // can map i be played?
int star_count(uint8_t s);        // how many stars in a SAVE_STAR_* mask
// WORLD_NAMES[w] ("TERRA", "LUNA"...) is in registry.h: the names are in the table of the planets.
// --- hero levels (0.6; levels.cpp) ---
// Level of hero ch (CH_*) in the game being played, from 1 to HERO_LEVEL_MAX: fixed for the whole map
// (during a map: the level read when it started; in the menus: the one of the saved experience, which
// in a LAN game is the host's).
const int HERO_LEVEL_MAX = 10;
int hero_level(const Game& g, int ch);
// Experience earned by the team (every hero in play gets it when the attempt ends).
const int XP_MINIBOSS = 100, XP_BOSS = 300, XP_MAP = 100, XP_STAR = 30;
void xp_add(Game& g, int amount);
extern const int HERO_XP[HERO_LEVEL_MAX];   // total experience needed for levels 1..10
int level_of_xp(uint32_t xp);               // level (1..HERO_LEVEL_MAX) with that much experience
int monster_xp(int type);                   // experience for a defeated monster of that type (MO_*)
// The attempt is over (map finished, restarted from the start, or left): every hero used by an
// active player gets the experience of the attempt (once per hero), which starts again from zero.
// Only in memory: the caller writes the save. True if some hero got something.
bool xp_bank(Game& g);
void xp_map_done(Game& g, uint8_t stars);   // map finished: experience for the map and its stars, then to the heroes
void xp_late_star(Game& g);                 // one more star during the party (the explorer rescued late)
void xp_leave(Game& g);                     // the players leave the map (menu, title, end of the LAN game): to the heroes, and saved
void levels_map_start(Game& g, bool again); // map start (again: from the start after a wipe): the levels in use are read
// Power-ups left by the monsters.
void drop_from_monster(Game& g, const Monster& m);   // a monster was defeated: maybe it leaves one
// Leaves a power-up at pos: pw PW_* or negative for a random one (weights of the crates, game RNG).
// False if it cannot (already MAX_DROPS on the ground; water, cenote or not walkable there).
bool drop_spawn(Game& g, Vec3 pos, int pw);
void drops_update(Game& g);                 // who walks over them takes them; they expire
void drops_clear(Game& g);                  // zone replayed, map changed
int drops_count(const Game& g);
int power_roll(Game& g);                    // PW_* at random (VELOCITA' 30, FURIA 25, CARICA 25, INVINCIBILE 20): one RNG call
// --- player.cpp ---
void player_join(Game& g, int i, int ch, bool mid_game);
void player_leave(Game& g, int i);
void players_gather(Game& g);    // end of map: whoever is down (or out of lives) joins the teammates for the party
void player_update(Game& g, int i, const Pad& pad);
void place_players(Game& g, int z);
Vec3 player_chest(const Player& p);
bool player_visible_from(Game& g, int i, Vec3 from);
Vec3 dash_target(Game& g, int i, float yaw);   // (0.10) Lesto: where his dash towards yaw would end (the bots ask too)
// The hit of dmg from `from`, pushing away with knock. True if it landed (not invulnerable, not
// INVINCIBILE, not stopped by SCUDO, not in Mochi's leap): only then does a hit throw them up
// (player_launch).
bool hurt_player(Game& g, int i, float dmg, Vec3 from, float knock);
// (0.7) Hero i thrown into the air (a monster springing out under them, an eruption): up to `height`
// metres above where they are, on every planet (the push depends on the gravity), carried along
// (vx, vz) m/s without control while in the air, like by a trampoline. Nothing if they are already in
// the air.
void player_launch(Game& g, int i, float height, float vx, float vz);
// (0.9) A burn of dmg from the ground (hot: HOT_*, lava.cpp): through the common way of the hits (not while
// invulnerable, INVINCIBILE, in Mochi's leap; SCUDO stops it), with no push and no flash of invulnerability,
// and its orange numbers that add up. True if it landed.
bool burn_player(Game& g, int i, float dmg, int hot);
void heal_player(Game& g, int i, float amount);
void push_player(Game& g, int i, float vx, float vz, int frames);
// (0.8) Every hero on the ground within r of c is pulled towards c at `speed` m/s in this step (call it at
// every step of the pull): through their normal movement, so never into a wall (Player::pull_x, pull_z);
// never past c, and never into a ravine on the way (it stops half a metre short of its edge).
void pull_players(Game& g, Vec3 c, float r, float speed);
// (0.11) Jupiter, the updrafts ('^', Level::drafts): whoever enters one (on the ground, in a jump, coming down from a platform:
// feet below DRAFT_TOP) is carried along its arc to where it lands in DRAFT_FRAMES frames, DRAFT_PEAK higher than where it
// starts or lands, untouchable (as in Mochi's leap: Player::leap_*, Player::draft) and out of the wind; the same updraft takes
// them again only after DRAFT_CD frames. The monsters do not use them. Where it lands: draft_landing.
const int DRAFT_FRAMES = 60, DRAFT_CD = 40;
const float DRAFT_PEAK = 2.6f, DRAFT_TOP = 2.4f;
// Where the flight of an updraft from a to b is at f (0..1): straight over the ground, and up along a parabola whose top is
// DRAFT_PEAK over the middle of its two ends (the view draws the arc marked on the updraft with it: what is seen is the flight).
static inline Vec3 draft_arc(Vec3 a, Vec3 b, float f) {
  const float h = DRAFT_PEAK + 0.5f * fabsf(b.y - a.y);
  return v3(a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f + 4.0f * h * f * (1.0f - f), a.z + (b.z - a.z) * f);
}
// Where updraft k lands whoever it takes now: its point (Draft::to), or, with something there that hurts or holds (a pool, the
// mark of a blow still to come, the body of the boss or of a mini-boss, another updraft), the nearest safe spot round it on
// the same ground, within DRAFT_NEAR. Always ground one walks away from, never a hole.
const float DRAFT_NEAR = 2.5f;
Vec3 draft_landing(const Game& g, int k);
// (0.10) The same for hero i alone, wherever they are (on the ground): pulled towards c at `speed` m/s in this step, never
// closer to c than `stop` metres (the body of whoever pulls), never into a wall (their movement), a hole on the way
// (half a metre short of its edge), onto ground that burns or into a pool (push_burns, their movement). The tongue of
// Mercury's lizards: call it at every step of the pull. Returns how far it pulls them in this step (0: nothing).
float pull_player(Game& g, int i, Vec3 c, float speed, float stop);
// --- combat.cpp ---
Shot* shot_new(Game& g, int kind, int owner, Vec3 pos, Vec3 vel);
void shots_update(Game& g);
void damage_monster(Game& g, int k, float dmg, int owner, Vec3 dir, float knock, bool charges);
void damage_boss(Game& g, float dmg, int owner, bool charges);
// (0.12) The block of the boss's ring that a shot of radius r at p touches (Boss::ring_*): its index, -1 none. boss_ring_pos: the
// middle of block k now, on the ground. boss_ring_hit: that block takes dmg from hero `owner` (it charges the special as a hit on
// the boss does); with no health left it breaks.
int boss_ring_at(const Game& g, Vec3 p, float r);
Vec3 boss_ring_pos(const Boss& b, int k);
void boss_ring_hit(Game& g, int k, float dmg, int owner, bool charges);
// elem: EL_FIRE for Zolfo's lava (VAPORE on slowed monsters), EL_NONE for the rest.
void explode(Game& g, Vec3 p, float radius, float dmg, int owner, float knock, bool big, int elem = EL_NONE);
bool bomb_drop(Game& g, int i);
void bombs_update(Game& g);
void items_reset(Game& g, int zone);   // zone < 0: the whole map
void items_update(Game& g);
void crate_damage(Game& g, int d, float dmg, Vec3 from);
bool power_take(Game& g, int player, int pw);   // PW_* power-up to the player (false: CARICA they do not need)
// Can player p pick up what lies at c on a surface at height y? Walking over it, or from 3 m with CALAMITA.
bool pick_reach(Game& g, const Player& p, Vec3 c, float y);
void burst(Game& g, Vec3 p, int n, int col, float speed);
void puff(Game& g, Vec3 p, int kind, int col, Vec3 vel, float size, int life);
void add_float(Game& g, Vec3 p, uint32_t rgb, int key, int value, char sign);
void add_float_text(Game& g, Vec3 p, uint32_t rgb, const char* txt);   // rising text (at most 15 bytes: the Italian text, translated when drawn)
void explorer_update(Game& g);   // the explorer calls for help; then, once rescued, celebrates and leaves
void explorer_rescue(Game& g, Vec3 c); // capsule opened: the explorer's star
void add_shake(Game& g, float a);
Marker* marker_new(Game& g, int kind, Vec3 pos, float r, int life);
// (0.7) A shock wave (MK_WAVE) from c (on the ground) out to radius r in `frames` frames, carrying dmg.
Marker* wave_new(Game& g, Vec3 c, float r, int frames, float dmg);
// (0.8) A cobweb (MK_WEB) of radius r at c, for `frames` frames; is the point p (on the ground) inside one?
Marker* web_new(Game& g, Vec3 c, float r, int frames);
bool web_at(const Game& g, Vec3 p);
// (0.9) A pool (MK_POOL) of radius r at c (on the ground), for `frames` frames, of kind POOL_*: at most
// MAX_POOLS at a time (the oldest gives way); none down a hole. The pools that burn whoever stands at p, as
// bits (1 << POOL_*): those of lava and of acid only with the feet on the ground (grounded, at p.y), the cloud
// of sulfur also in the air, up to SULFUR_TOP over it, once it has puffed up (SULFUR_GROW frames: whoever has just
// struck a gnat down next to them has the time to step out of it). A pool burns as far as it is drawn: in its
// last POOL_FADE frames (SULFUR_FADE for the cloud) it shrinks away, and so does the circle that burns.
// (0.10) POOL_IRON: the molten iron that the glowing golem of Mercury leaves where it stamps: it burns as the lava, with
// its own colour. POOL_LIGHT: the trail of light the winged messenger leaves along its dive in its last phase: white and
// gold, it burns as the molten iron.
// (0.13) POOL_ICE: ground frozen for a while (Uranus: the walrus's slide, the yeti): it hurts nobody, whoever walks on it slides.
// (0.14) POOL_INK: the ink of the Kraken (whoever walks in it goes slower); POOL_CLEAR: the clear water Marea's wave leaves (ACQUA CHIARA:
// it heals the heroes in it). Neither hurts anybody.
enum { POOL_LAVA = 0, POOL_ACID, POOL_SULFUR, POOL_IRON, POOL_LIGHT, POOL_ICE, POOL_INK, POOL_CLEAR, NPOOLS };
const int MAX_POOLS = 12;
const int ACID_POOL_T = 300, MAGMA_POOL_T = 180;   // the pools of SK_ACID (5 s) and of SK_MAGMA (3 s)
const int IRON_POOL_T = 180;                       // (0.10) a pool of molten iron (3 s)
const float SULFUR_TOP = 3.0f;
const int SULFUR_GROW = 20;
const int POOL_FADE = 40, SULFUR_FADE = 30;
// How much of its radius a pool still has (1 until its last POOL_FADE / SULFUR_FADE frames, then down to 0).
inline float pool_fade(const Marker& m) {
  const float left = (float)(m.life - m.t), span = (float)(m.pool == POOL_SULFUR ? SULFUR_FADE : POOL_FADE);
  return left >= span ? 1.0f : (left <= 0.0f ? 0.0f : left / span);
}
Marker* pool_new(Game& g, Vec3 c, float r, int frames, int kind);
int pools_at(const Game& g, Vec3 p, bool grounded);
// (0.10) The rocket fist (SK_FIST) of owner (-1 monsters, -2 boss) from `from` (at its height) towards yaw: out along its
// lane, `len` metres (or to the first wall), at `speed` m/s, then back along the same lane to where it started. Whoever
// it finds (feet below it, not over it: it can be jumped) takes dmg once on the way out and once on the way back, and is
// pushed out of the lane on the side they were on. Mark the lane on the ground first (MK_LANE, as long as the fist goes:
// fist_reach). NULL if there is no room for another shot.
Shot* fist_new(Game& g, int owner, Vec3 from, float yaw, float len, float speed, float dmg);
float fist_reach(const Game& g, Vec3 from, float yaw, float len);   // how far it goes before the first wall
// (0.10) Lesto's silver trail (MK_TRAIL) from a to b, `frames` long: the monsters on it go slower.
Marker* trail_new(Game& g, Vec3 a, Vec3 b, int frames);
// The cracks (MK_ROOT) of every planet whose stones spring up now hit, with the damage they carry
// (until the 0.7 review it was the gladiator's step that did it, with his damage). Every step of play,
// right before the boss's.
void cracks_update(Game& g);
void effects_update(Game& g);
// --- monsters.cpp ---
bool monster_spawn(Game& g, int type, bool summoned, const Vec3* where);
void monsters_update(Game& g);
void monsters_clear(Game& g);
float monster_r(const Monster& m);
float monster_h(const Monster& m);
Vec3 monster_center(const Monster& m);
bool monster_drawn(const Game& g, const Monster& m);   // hidden in the tall grass (0.8: or in a storm) far from the players?
// The boss of the map (0.7: each one is a row of BOSSES in registry.h, with its functions in the
// file of its planet; these pass to the one of g.boss.type).
void boss_start(Game& g);
void boss_update(Game& g);
float boss_r(const Game& g);               // body radius of the boss of this map
float boss_h(const Game& g);               // ...and up to which height the shots find it
float boss_hurt(const Game& g, float dmg); // the damage it really takes now from a hit of dmg
bool boss_on_lane(const Game& g);          // is it running along its lane marked on the ground? (the bots: behind it there is no risk)
bool boss_force_act(Game& g, int act);           // tests: starts action act towards the target right away
// (0.10) Has the boss of the map just been beaten, and does it wait before "MAPPA COMPLETATA!" (BOSS_DONE_WAIT: its big
// message, its fall)? The map is won already. Always false for the bosses with no wait (the Earth, the Moon, Mars, Venus).
bool boss_waits(const Game& g);
// (0.9) A boss that flies (Boss::fly_h): h metres above the ground; from BOSS_ALOFT up nothing hits it and
// nobody bumps into it (Boss::under), lower it is hit as on the ground.
const float BOSS_ALOFT = 2.0f;
void boss_fly(Game& g, float h);
// The giant gladiator (worlds/terra.cpp). boss_r(): its radius, as before the registry (tests).
float boss_r(void);
float boss_speed(Game& g);                 // the gladiator's walking speed in the current stage (m/s)
Vec3 boss_javelin_start(const Boss& b); // where the javelins start from (the drawing starts from the hand)
// Mini-bosses (0.6): the giant, crowned version of a monster that ends a map ("miniboss:" line).
// MINIBOSS_NAME[type] ("SCORPIONE REALE"...) is in registry.h, with the rest of what makes one.
float miniboss_hp(Game& g, int type);            // its health with the players in play and the round of the planet
int miniboss_spawn(Game& g, int type);           // it arrives at the spawn point farthest from the players; its index, -1 if it cannot
int miniboss_find(const Game& g);                // index of the living mini-boss, -1 if there is none
bool miniboss_force(Game& g, int k);             // tests: mini-boss k starts its marked move towards the nearest player right away
void monster_flee(Game& g, int k, int frames);   // monster k runs away and vanishes in a puff after this many frames (no kill)
// (0.11) Monster k is stunned for `frames` frames (Nembo's rain with FULMINI STORDENTI): it stands still and its step is
// skipped; whatever move it had begun is dropped (it starts again from its first state, as one just come out: never a blow
// without its mark). Not a mini-boss (too big), nor one under the ground or running away.
void monster_stun(Game& g, int k, int frames);
// --- tasks.cpp (0.6): zone tasks and mini-boss of the map ---
// Targets to destroy ("abbatti"): the first call TARGET_CALL_FIRST frames after the zone starts,
// then every TARGET_CALL_EVERY, while fewer than TARGET_CAP_BASE + TARGET_CAP_PLAYER per player are alive.
const int TARGET_CALL_FIRST = 240, TARGET_CALL_EVERY = 540, TARGET_CAP_BASE = 5, TARGET_CAP_PLAYER = 2;
// (0.7 review) The targets do not call the kinds with more health than this (golems, warriors): only
// the waves bring them.
const float TARGET_CALL_HP = 150.0f;
// Cart to escort ("scorta"): it moves at CART_SPEED with a hero within CART_HERO_R and no monster within CART_BLOCK_R.
const float CART_SPEED = 1.0f, CART_HERO_R = 3.5f, CART_BLOCK_R = 2.0f, CART_R = 0.55f, CART_TOP = 1.0f;
enum { CART_MOVES = 0, CART_ALONE, CART_BLOCKED, CART_ARRIVED };
const int FLEE_FRAMES = 40;                      // countdown over: the monsters left are gone within this many frames
// Mini-boss of the map: not yet called; announced (it arrives when mb_t runs out); in the zone; beaten.
enum { MB_NONE = 0, MB_WARN, MB_FIGHT, MB_DEAD };
const int MB_WARN_FRAMES = 90, MB_DONE_FRAMES = 100;   // announcement; from its defeat to "MAPPA COMPLETATA!"
const float MB_SPAWN_MIN = 3.0f;                       // (0.6) the mini-boss never appears nearer than this to a hero
// Big messages of the tasks, each with its small line ("": none): N_, translated when shown. Those
// that change with the planet are in its rows of the registry (0.7): the targets of "abbatti"
// (MapStyleDef::targets_come), the escort of "scorta" and its arrival (MapStyleDef::escort_come,
// escort_done), the arrival and the defeat of a mini-boss (MonDef::elite_come, elite_won).
enum { TM_HOLD = 0, TM_ALL_DOWN, TM_COUNT };
extern const char* const TASK_MSG[TM_COUNT][2];
void tasks_reset(Game& g);                       // new map (or the map from the start): no task done, no mini-boss called
void task_zone_start(Game& g);                   // a zone starts (begin_zone): its task from scratch
void task_zone_keep(Game& g);                    // zone replayed when it was already cleared: its task stays done
void task_update(Game& g);                       // every step of the game: targets, countdown, cart, mini-boss
bool task_wave_due(Game& g, int alive);          // is it time for the next wave? (kills; "scorta": the cart's progress)
bool task_waves_loop(Game& g);                   // "resisti": after the last wave the first one comes again
bool task_zone_clear(Game& g);                   // waves over and nobody left: is the zone (or the map) really done?
bool task_map_won(const Game& g);                // mini-boss beaten: the map is won, whoever falls now
int task_of(const Game& g);                      // task of the current zone still to be done (TASK_*; TASK_NONE if done or none)
int task_targets_left(const Game& g, int* total = 0);   // "abbatti": targets still standing in the current zone
Vec3 task_cart_pos(const Game& g, int zone, Vec3* dir = 0);   // where the cart of that zone is (for the rules and the drawing)
// A player's shot, special or bomb hit target d (index in dyn[]); charges: it charges the special, like a hit on a monster.
void task_target_damage(Game& g, int d, float dmg, int owner, bool charges);
void task_miniboss_down(Game& g, int k, int owner);   // the mini-boss (monster k) has just been defeated by owner
bool task_nudge_player(Game& g, int i, float nx, float nz);   // moves a player aside with the care of the gates (and, 0.9, never onto what burns more: push_burns); true if moved
void task_test_finish(Game& g);                  // tests: the task of the current zone done at once, and no mini-boss to come
bool duel_layout_ok(char* why, int n);
bool contro_layout_ok(char* why, int n);
bool finale_layout_ok(char* why, int n);
bool task_layout_ok(Game& g, char* why, int n);  // tests: task line and mini-boss bar fit in their places in the current language
// --- storm.cpp (0.8, Mars): the sand storms ---
// On the maps with storms (Level::storm_every > 0) one storm every storm_every seconds (+-5: one number
// of the game's generator, in a statement of its own, when a storm is announced; the first one of a map
// after half of it; with another big message on the screen, after that): STORM_WARN for STORM_WARN_FRAMES
// (the big message, the arrow), then STORM_WIND for storm_len seconds. The wind pushes whoever walks at
// STORM_PUSH m/s, unless they are in the lee of a windbreak (walls, rocks, trees, blocks and whatever is at
// least 1 m high, up to STORM_LEE cells upwind), and during it the monsters see the heroes, and the heroes
// the monsters, only within STORM_SIGHT.
enum { STORM_NONE = 0, STORM_WARN, STORM_WIND };
const int STORM_WARN_FRAMES = 180, STORM_LEE = 3;
const float STORM_PUSH = 1.5f, STORM_SIGHT = 7.0f;
void storm_reset(Game& g);                       // no storm at all (map preview, LAN game from scratch)
void storm_start(Game& g);                       // a map starts or a zone is replayed: no storm, the next one after half the period
void storm_update(Game& g);                      // every step of play
static inline bool storm_on(const Game& g) { return g.storm == STORM_WIND; }    // the wind blows
Vec3 storm_dir(const Game& g);                   // where the wind pushes (on the ground, length 1)
bool storm_lee_at(const Game& g, float x, float z);   // during the wind: is (x, z) in the lee of a windbreak?
// The wind's push at p in m/s: false (and nothing) without wind or in the lee.
bool storm_push(const Game& g, Vec3 p, float* wx, float* wz);
// During the wind: are a and b too far apart to see each other (more than STORM_SIGHT)?
static inline bool storm_hides(const Game& g, Vec3 a, Vec3 b) { return storm_on(g) && dist2d(a, b) > STORM_SIGHT; }
// --- lava.cpp (0.9, Venus): the ground that burns, the lava that rises, the pools ---
// What burns a hero (Player::hot): the lava (LAVA_DPS a second), the acid (ACID_DPS, and half speed), the
// crust while the lava is up (as the lava), the pools of lava and of acid (as their ground), the cloud of
// sulfur (SULFUR_DPS, also in the air). One burn every HOT_EVERY frames while it lasts (the first one as
// soon as the feet touch it). Zolfo burns in none of them. (0.10) Mercury: a pool of molten iron (as the lava;
// Zolfo neither), the flare of the sun out of the shade (SUN_DPS, also in the air; Zolfo yes, Lesto never: sun.cpp), a pool
// of the trail of light of the winged messenger (as the molten iron; "scia di luce" in the log).
enum { HOT_NONE = 0, HOT_LAVA, HOT_ACID, HOT_CRUST, HOT_POOL_LAVA, HOT_POOL_ACID, HOT_SULFUR, HOT_POOL_IRON, HOT_SUN, HOT_POOL_LIGHT,
       NHOT };
const float LAVA_DPS = 20.0f, ACID_DPS = 8.0f, SULFUR_DPS = 10.0f, SUN_DPS = 6.0f;
const int HOT_EVERY = 15;
extern const float HOT_DPS[NHOT];                // damage a second of each HOT_*
extern const char* const HOT_NAME[NHOT];         // ...and its name in the log ("lava", "acido"...)
// The lava that rises (on the maps with it, Level::flood_every > 0, or when the boss wants it): one every
// flood_every seconds (+-5: one number of the game's generator, in a statement of its own, when it is
// announced; the first one of a map after half of it; with another big message on the screen, after that):
// FLOOD_WARN for FLOOD_WARN_FRAMES (the big message, the cracks of the crust light up), FLOOD_HIGH while the
// crust is lava (flood_len seconds, or what lava_rise said), FLOOD_COOL for FLOOD_COOL_FRAMES (it cools down:
// it no longer burns).
enum { FLOOD_NONE = 0, FLOOD_WARN, FLOOD_HIGH, FLOOD_COOL };
const int FLOOD_WARN_FRAMES = 180, FLOOD_COOL_FRAMES = 60;
void lava_reset(Game& g);                        // nothing rises (map preview, LAN game from scratch)
void lava_start(Game& g);                        // a map starts or a zone is replayed: the next one after half the period
void lava_update(Game& g);                       // every step of play: the calendar
void hot_step(Game& g, int i);                   // every step of hero i (player.cpp, after it moved): what burns them, and the burn
// (0.13) Is p (feet on the ground) on slick ice: a cell 'i' of the map or ground frozen for a while (POOL_ICE)?
bool on_ice(const Game& g, Vec3 p);
// (0.13) A monster pushed on slick ice slides on (ICE_WEAR a step instead of 0.85); whoever ends against something solid faster
// than SLAM_V slams into it: SLAM_DMG for whoever pushed them and SLAM_STUN frames stunned (ice_slams, after the monsters' step).
const float ICE_WEAR = 0.955f, SLAM_V = 1.6f, SLAM_DMG = 25.0f;
const int SLAM_STUN = 60;
// Does hero j slide where they stand? What is marked under them on the ground must then wait ICE_MORE frames longer: starting on the
// ice they need that much more to walk out of it. ice_steps: how far they get in n frames from a standstill, in steps of their full speed.
const int ICE_MORE = 28;
bool slips(const Game& g, int j);
float ice_steps(int n);
void ice_slams(Game& g);
// (0.13) Caught in the snow: hero i goes at CHILL_K of their speed for `frames` (the longest one counts).
const float CHILL_K = 0.6f;
void chill_player(Game& g, int i, int frames);
void update_snowball(Game& g, Shot& s, int idx);
void update_bigball(Game& g, Shot& s, int idx);
// (0.13) A hero closed in a block of ice for ICED_T frames: still, and nothing hurts them. Every press of the jump takes ICED_MASH
// frames off; a team mate's shot that reaches the ice, or any attack of theirs within ICED_NEAR metres, breaks it at once. Then
// for ICED_REST frames nobody can close them in again. freeze_player: false if they cannot be (in the air, rolling, untouchable, SCUDO).
const int ICED_T = 180, ICED_MASH = 14, ICED_REST = 90;
const float ICED_R = 0.7f, ICED_NEAR = 2.2f;
bool freeze_player(Game& g, int i);
bool iced_step(Game& g, int i, bool mash);
// (0.13) Rotolo, the ball of ice of Uranus. His lump (SK_LUMP) of LUMP_DMG shatters where it ends into LUMP_CHIPS chips (SK_CHIP,
// CHIP_DMG each, CHIP_LEN metres, over a fan of CHIP_FAN radians on each side). The avalanche: he rolls for ROLL_FRAMES frames
// (VALANGA LUNGA: ROLL_LONG more) at ROLL_V metres a second, turned by the stick, and takes half of the damage; ROLL_DMG to
// whoever he runs over, once every ROLL_AGAIN frames each. A hole stops him like a wall.
const float LUMP_V = 14.0f, LUMP_DMG = 24.0f, CHIP_V = 11.0f, CHIP_LEN = 2.4f, CHIP_DMG = 8.0f, CHIP_FAN = 0.6f;
const int LUMP_CHIPS = 3, LUMP_CHIPS_MORE = 5;
const float ROLL_V = 8.0f, ROLL_ICE_K = 1.25f, ROLL_TURN = 4.5f, ROLL_R = 0.75f, ROLL_DMG = 45.0f, ROLL_KNOCK = 8.0f;
const int ROLL_FRAMES = 180, ROLL_LONG = 90, ROLL_AGAIN = 30, ROLL_STUN = 60;
void roll_steer(Game& g, int i, float ix, float iy, float mag);
void roll_step(Game& g, int i, Vec3 from);
void update_straight(Game& g, Shot& s, int idx);
void update_lump(Game& g, Shot& s, int idx);
bool acid_slows(const Game& g, const Player& p); // is hero p on the acid (a cell or a pool) with the feet on the ground, not Zolfo?
// The boss makes the lava rise now (even where the map says no), the crust staying lava for `frames` frames:
// announced as the others (it waits for the big message on the screen). If one is announced or up already, that one
// lasts at least as asked from now (never an announcement without its whole flood); if one is cooling down, it rises
// again. False only with frames <= 0.
bool lava_rise(Game& g, int frames);
static inline bool flood_on(const Game& g) { return g.flood == FLOOD_HIGH; }      // the crust is lava now
// Does the ground at (x, z) burn now whoever has their feet on it (the lava, the acid, the crust while the lava
// is up)? The HOT_* of it, HOT_NONE if not.
int hot_ground(const Game& g, float x, float z);
// Would a push that moves a hero from (x0, z0) to (x1, z1) carry them onto ground that burns more than the one they are
// on, or into a pool they are not in? The ground in three steps: the floor, the crust (it burns when the lava rises),
// what burns now (the lava, the acid, the crust while the lava is up). No push does that: the blows, the waves, the
// bodies that shove (player.cpp, task_nudge_player), as no push throws anybody down a pit; whoever is already on it
// can be pushed off it. Always false where nothing burns (the Earth, the Moon, Mars).
bool push_burns(const Game& g, float x0, float z0, float x1, float z1);
// (0.10; since 1.0 on every planet) Would that push carry the hero into a hole (a crack, a ravine, a den, the cenote) they are not over?
// The blows, the waves, the bodies that shove (also the boss's, boss_shove in player.cpp) stop there, as with push_burns. Not in
// Contro (0.15): there a push into a hole is the push's own point.
bool push_falls(const Game& g, float x0, float z0, float x1, float z1);
// --- sun.cpp (0.10, Mercury): the sun that burns ---
// On the maps with the sun (Level::sun_every > 0) one flare every sun_every seconds (+-5: one number of the game's
// generator, in a statement of its own, when it is announced, and one more for where the light comes from; the first
// one of a map after half of it; with another big message on the screen, after that): SUN_WARN for SUN_WARN_FRAMES (the
// big message, the arrows, the sky turning white, the shadows on the ground), then SUN_FLARE for sun_len seconds:
// whoever is out of the shade burns (SUN_DPS, also in the air, through the burns of Venus: hot_step), Lesto never, the
// monsters never. The shade: the cells up to SUN_SHADE cells behind whatever stands at least 1 m high, away from the
// sun (the lee of the storms of Mars, with the light in place of the wind), and the cells 'n' of the map, worked out
// when it is announced. Its announcement keeps its place as the lava's (Game::msg_hold): no other big message covers it.
enum { SUN_NONE = 0, SUN_WARN, SUN_FLARE };
const int SUN_WARN_FRAMES = 180, SUN_SHADE = 3;
void sun_reset(Game& g);                         // no sun at all (map preview, LAN game from scratch)
void sun_start(Game& g);                         // a map starts or a zone is replayed: no sun, the next one after half the period
void sun_update(Game& g);                        // every step of play
static inline bool sun_on(const Game& g) { return g.sun == SUN_FLARE; }      // the flare: out of the shade one burns
Vec3 sun_dir(const Game& g);                     // where the light goes (on the ground, length 1)
// Announced or flaring: is (x, z) in the shade? (Outside a sun: false.)
bool sun_shade_at(const Game& g, float x, float z);
// In the flare: does the sun burn hero p now? Out of the shade, also in the air; never Lesto (pl_sunproof).
bool sun_burns(const Game& g, const Player& p);
// The boss calls a flare now (even where the map says no), lasting `frames` frames: announced as the others (it waits for
// the big message on the screen). If one is announced or flaring already, that one lasts at least as asked from now
// (never lost); false only with frames <= 0.
bool sun_flare(Game& g, int frames);
// Lesto, the quicksilver of Mercury, never burns in the sun (in the lava, the acid, the pools he does).
static inline bool pl_sunproof(const Player& p) { return p.ch == CH_LESTO; }
// The cells within `depth` cells behind whatever stands at least 1 m high (walls, rocks, trees, blocks, closed gates,
// standing targets and crates), for something that goes towards yaw (the wind of a storm, the light of the sun), as bits
// (cx of row cz); how many (storm.cpp: the lee of the storms of Mars, and the shade of the sun).
int lee_cells(const Level* L, float yaw, int depth, uint8_t out[LV_MAX_H][(LV_MAX_W + 7) / 8]);
// --- storm.cpp (0.11, Jupiter): the gusts ---
// The sand storm of Mars, short and strong, without the sand (the same calendar and the same lee, with the numbers of the
// style): on the maps with gusts (Level::gust_every > 0) one every gust_every seconds (+-5: one number of the game's generator,
// in a statement of its own, when it is announced, and one more for where it blows; the first one of a map after half of it;
// with another big message on the screen, after that): GUST_WARN for GUST_WARN_FRAMES ("ARRIVA UNA RAFFICA!", the arrows on the
// edge of the screen, the lee drawn on the ground: worked out now, as the shade of the sun, and kept until the wind stops),
// then GUST_BLOW for gust_len seconds. The wind pushes the heroes GUST_PUSH_K times as fast as they run (against it they still
// advance, slowly; the void is a fall: that is why it is announced and the lee is there), except Nembo (pl_gustproof), whoever
// stands in the lee (up to STORM_LEE cells behind whatever stands at least 1 m high), whoever an updraft or a blow has thrown in
// the air (they fly their flight, and land where it was worked out); it carries at GUST_CARRY m/s the flyers that go with the
// wind (MonDef::windborne: the jellyfish), never out over the void; it leaves the walkers, the mini-bosses and the boss alone.
// Its announcement keeps its place as the lava's and the sun's (Game::msg_hold): no other big message covers it. With the map
// won, or its boss just beaten (boss_waits), the wind drops and no other comes.
enum { GUST_NONE = 0, GUST_WARN, GUST_BLOW };
const int GUST_WARN_FRAMES = 120;
const float GUST_PUSH_K = 0.6f, GUST_CARRY = 2.0f;
void gust_reset(Game& g);                        // no gust at all (map preview, LAN game from scratch)
void gust_start(Game& g);                        // a map starts or a zone is replayed: no gust, the next one after half the period
void gust_update(Game& g);                       // every step of play
// (0.12) The blocks that slide (slide.cpp): every step of play, before the heroes move. Nothing on the maps without them.
void slides_update(Game& g);
// The blocks of an arena stand still (SLIDE_HELD) until its boss calls them: from now on the first n of the map slide (the
// Guardian of the Rings of Saturn: half of them at 2/3 of its health, all at 1/3). How many slide now.
int slides_call(Game& g, int n);
static inline bool gust_on(const Game& g) { return g.gust == GUST_BLOW; }      // the wind blows
Vec3 gust_dir(const Game& g);                    // where the wind pushes (on the ground, length 1)
bool gust_lee_at(const Game& g, float x, float z);   // announced or blowing: is (x, z) in the lee? (Outside a gust: false.)
// The push of the wind on hero p, who runs at `run` m/s now (after a cobweb, the acid): false (and nothing) without the wind,
// in the lee, for Nembo, for whoever is thrown in the air (Player::tramp_t) or flies an updraft or a leap.
bool gust_push(const Game& g, const Player& p, float run, float* wx, float* wz);
// What the wind does to monster m in this step (m/s): only to those that fly with it (MonDef::windborne), never towards a hole.
bool gust_carries(const Game& g, const Monster& m, float* wx, float* wz);
// The boss calls a gust now (even where the map says no), the wind blowing `frames` frames: announced as the others (it waits
// for the big message on the screen). If one is announced or blowing already, that one lasts at least as asked from now
// (never lost); false only with frames <= 0.
bool gust_call(Game& g, int frames);
// Nembo, the storm cloud of Jupiter, rides the wind: the gusts never push him.
static inline bool pl_gustproof(const Player& p) { return p.ch == CH_NEMBO; }
// (0.14) Neptune, the last planet (worlds/nettuno_mare.cpp). The sea currents (Level::flow): whoever has the feet on one is dragged at
// FLOW_V metres a second (heroes, monsters that walk; not in a jump). The tide turns: TIDE_WARN frames of announcement, the currents
// slow down and stop, then run the other way round; TIDE_HELD: still until somebody starts them (the arena of the Kraken: tide_call).
enum { TIDE_RUN = 0, TIDE_WARN, TIDE_HELD };
const int TIDE_WARN_FRAMES = 120, TIDE_RAMP = 30, TIDE_FULL = 1000;
const float FLOW_V = 2.4f;
void tide_reset(Game& g);
void tide_start(Game& g);                        // a map starts or a zone is replayed: as drawn, the first turn after half the period
void tide_update(Game& g);                       // every step of play
void tide_call(Game& g, int every);              // the boss: the currents start (or turn now), then turn every `every` seconds
float tide_k(const Game& g);                     // how fast they run now, from 0 (still) to 1
bool flow_at(const Game& g, Vec3 p, float* fx, float* fz);   // the current under feet at p, metres a second (false: none, or still)
// Marea lives in the water: a current carries her only where she is going.
static inline bool pl_waterborn(const Player& p) { return p.ch == CH_MAREA; }
bool flow_push(const Game& g, const Player& p, float* fx, float* fz);
// A hero held by the tentacle k: HELD_T frames lifted off the ground, nothing else gets to them, HELD_DMG every HELD_EVERY frames (never the
// last health); every press of the jump takes HELD_MASH frames off, HELD_HP of damage to the tentacle (or its end) lets them go at once.
// Then for HELD_REST frames no tentacle takes them. grab_player: false if they cannot be taken (in the air, rolling, untouchable, SCUDO).
const int HELD_T = 240, HELD_MASH = 12, HELD_REST = 120, HELD_EVERY = 30;
const float HELD_DMG = 3.0f, HELD_HP = 40.0f, HELD_UP = 1.5f;
bool grab_player(Game& g, int i, int k);
bool held_step(Game& g, int i, bool mash);
// (0.15) Contro (duel.cpp): the countdown, the length of a match, how long who falls stays out and is then untouchable, for how long a
// fall (a hole, the lava) is of whoever struck last, all in frames; of the damage of the heroes DUEL_DMG_K, of their pushes DUEL_KNOCK_K;
// higher than DUEL_OVER_Y nothing reaches a hero; who is slowed or stunned goes slowly for DUEL_SLOW_MAX at most.
const int DUEL_READY = 180, DUEL_TIME = 120 * 60, DUEL_BACK = 180, DUEL_SAFE = 120, DUEL_CREDIT = 300, DUEL_SLOW_MAX = 90;
const int DUEL_ITEM_BACK = 1200, DUEL_CRATE_BACK = 1500;     // talismans and bombs, crates: how long before they are there again
const float DUEL_DMG_K = 0.62f, DUEL_KNOCK_K = 0.5f, DUEL_CHARGE_K = 1.4f, DUEL_OVER_Y = 1.25f;
const float DUEL_BOT_OFF = 0.2f;     // how far the computer's aim wanders (radians)
void reset_body(Player& p, Vec3 pos);                        // player.cpp
extern const float DUEL_HERO_K[];                            // what each hero does to another, on top of DUEL_DMG_K
const uint32_t DUEL_RGB[2] = { 0xE8463C, 0x3C82E8 };         // the colours of players 1 and 2 (ui::PLAYER): the rings are theirs
inline int duel_hue(const Game& g, int i) { return g.duel.on || g.duel.menu ? g.duel.team[i] & 1 : i; }   // colour of hero i on screen
int duel_team(const Game& g, int i);
bool duel_mates(const Game& g, int i, int j);                // outside Contro everybody is
int duel_humans(const Game& g);
int duel_place(const Game& g, int i);                        // 0, 1 the reds, 2, 3 the blues, in the order of the players
void duel_fill(Game& g);                                      // menus: the places nobody took go where a team has less than two
bool duel_switch(Game& g, int i);                             // ...player i to the other team (false: nobody can make room)
void duel_close(Game& g);                                     // the arena is left: its computers too
void duel_menu_find(Game& g);
Vec3 duel_menu_spot(const Game& g, int i);
int duel_map(int world);                                      // the arena of a planet (index of the maps), -1 if there is none
Vec3 duel_spot(const Game& g, int i);
float duel_facing(const Game& g, int i);
void duel_start(Game& g);
void duel_view(Game& g, int owner);                          // what follows is of hero `owner`: only their rivals can be hit (-1: nobody)
void duel_view_eyes(Game& g, int owner);                     // ...and seen (the computer)
void duel_pads(Game& g, Pad pads[MAX_PLAYERS]);
void duel_hit(Game& g, int k, float dmg, int owner, Vec3 dir, float knock, bool charges);
int duel_down(Game& g, int i, bool pit);
void duel_respawn(Game& g, int i);
void duel_leave(Game& g, int i);
void duel_update(Game& g);
void duel_end(Game& g);
void duel_mix(const Game& g, uint64_t* h);

// Marea, the sea creature of Neptune, the healer. Her bubbles (SK_BUBBLE): SEA_BUBBLE_N of SEA_BUBBLE_DMG, or SEA_BUBBLE_HEAL to the team mate they
// touch (BOLLE GRANDI: SEA_BUBBLE_HEAL_MORE, wider). The wave: a circle that grows to SURGE_R metres in SURGE_FRAMES frames (ONDA ALTA:
// SURGE_R_MORE), SURGE_DMG and a push to whoever it reaches, SURGE_HEAL to her and to the team mates; ACQUA CHIARA: a pool of clear water
// where it began, CLEAR_T frames, CLEAR_HPS a second.
const int SEA_BUBBLE_N = 3, SURGE_FRAMES = 26, CLEAR_T = 300;
const float SEA_BUBBLE_V = 9.0f, SEA_BUBBLE_DMG = 10.0f, SEA_BUBBLE_R = 0.3f, SEA_BUBBLE_HEAL = 4.0f, SEA_BUBBLE_HEAL_MORE = 6.0f;
const float SURGE_R = 5.0f, SURGE_R_MORE = 7.0f, SURGE_DMG = 40.0f, SURGE_KNOCK = 11.0f, SURGE_HEAL = 35.0f, CLEAR_R = 2.4f, CLEAR_HPS = 8.0f;
float surge_reach(const Player& p);               // the radius of her wave with her cards
float surge_front(const Player& p);               // where it is now
void surge_step(Game& g, int i);
void water_step(Game& g, int i);                 // the pools of ink and of clear water under hero i
const int LUME_T = 60;
void update_bubble(Game& g, Shot& s, int idx);
void update_lume(Game& g, Shot& s, int idx);
void update_ink(Game& g, Shot& s, int idx);
// (0.13) Who never slides on slick ice: Rotolo.
static inline bool pl_sure_footed(const Player& p) { return p.ch == CH_ROTOLO; }

// --- flow.cpp ---
// Distance field on a grid of half-metre cells: the monsters follow it to reach the players
// going around the obstacles, the bots to go where they want.
// (0.9) hot: what the lava, the acid and the crust are for this field: ground like the rest (FLOW_HOT_FREE,
// the monsters of Venus), walls (FLOW_HOT_BLOCK, the walkers of the other planets), the lava and the acid walls
// and the crust a wall only from the announcement of the lava until it has cooled down (FLOW_HOT_AVOID: the
// bots), ground that costs much more (FLOW_HOT_COST: the bots, where there is no way without it; the crust a
// wall while the lava rises, as above).
enum { FLOW_HOT_FREE = 0, FLOW_HOT_BLOCK, FLOW_HOT_COST, FLOW_HOT_AVOID };
void flow_build(Game& g, uint16_t* field, const Vec3* goals, int ngoals, int zone, int hot = FLOW_HOT_FREE,
                bool drafts = false, float wide = 0.0f);   // (1.0) wide: the radius of a body that needs more than a metre of room   // zone < 0: the whole map
// (0.11) drafts: the updrafts of Jupiter are in the field as what they are (the bots): one enters an updraft cell only to be
// carried to where it lands, a step of DRAFT_COST (about the time of the flight) from there; one never walks across it. Without
// them (the monsters, which do not use them) the updrafts are floor.
bool flow_dir(Game& g, const uint16_t* field, float x, float z, float* dx, float* dz);
// (0.9) Does the field get to (x, z): from its half-metre cell, or from one next to it if that one is blocked?
bool flow_reaches(Game& g, const uint16_t* field, float x, float z);
// (0.9) extra: BODY_HOT for whoever keeps away from the lava, the acid and the crust.
bool walk_clear(Game& g, Vec3 a, Vec3 b, float r, bool flying, int extra = 0);
// --- LAN play (game.cpp; see net.h) ---
const NetView& net_view(const Game& g);   // what is on the network (from the core, only for the network pages)
void net_req(Game& g, int req, int arg);  // request to the core (NR_*): it picks it up after game_update
int net_local(const Game& g);             // player of this console in a LAN game, -1 outside one
// On the network only those with a console connected count (for the "premete un tasto" notices).
static inline bool net_console(const Game& g, int i) { return !g.net || ((g.net_consoles >> i) & 1u) != 0u; }
int net_wait_frames(const Game& g);       // how many frames this console has been waiting for the network (HUD only)
uint8_t net_silent(const Game& g);        // consoles that have not answered for a while (HUD only)
// --- screens (game/screens: the menus as states, the pause, the card choice) ---
void go_screen(Game& g, int s);           // change screen (SC_*)
void screens_update(Game& g);             // a step of the current screen (not SC_PLAY)
void screens_hud(const Game& g, Hud* h);  // what the current screen draws (not SC_PLAY)
void menu_info(Game& g, const char* s);   // notice in the menus in place of the footer (2 seconds)
// (0.6) The heroes of the solar system, one per planet in the order of the journey (hero h comes
// from planet h): the first NCHARS are in CHARS, the others arrive with their planets and until
// then are shown closed in CHI GIOCA? (game/screens/chars.cpp).
const int NHEROES = NWORLDS;
bool hero_playable(const Game& g, int hero);   // the unlock rule: can hero (0..NHEROES-1) be played now?
int hero_or_playable(const Game& g, int hero, int player);   // hero if playable, otherwise one that is: what may enter a game
// Planets in the map menu (game/screens/map_select.cpp): not in the game yet, closed until the boss
// of the planet before is beaten, open.
enum { PLANET_CLOSED = 0, PLANET_OPEN };
int planet_state(int w);
// Tests, in the current language: the texts of SCEGLI LA MAPPA (the planet under the cursor) and of
// CHI GIOCA? (heroes under the cursors, also closed; levels) fit in their places.
bool maps_layout_ok(const Game& g, char* why, int n);
bool chars_layout_ok(const Game& g, char* why, int n);
const char* net_error_text(Game& g, int e, char* buf, int n);   // what to say for a network error (NE_*)
void play_menus_update(Game& g);  // pause and join popups, during the game
void play_menus_hud(const Game& g, Hud* h);
// --- game_draw.cpp ---
bool to_screen(const Camera& c, Vec3 p, int* sx, int* sy);
// Face of hero ch (drawings from tools/make_font.py) in a square of side 8 * size from (x, y):
// true colours, dimmed (down) or grey (out of lives).
enum { FACE_NORMAL = 0, FACE_DOWN, FACE_OUT };   // look of the faces (ui::face)
// --- bot.cpp ---
void bot_reset(Game& g);
void bot_set_lag(Game& g, int frames);   // tests: the bots react late to the marks on the ground, like a person
// --- cards.cpp ---
bool cards_enabled(Game& g);
void cards_map_start(Game& g);           // new map (or map restarted from the start): all the cards go away
void cards_offer(Game& g);               // opens the choice (if the cards are enabled) for whoever still has lives
void cards_zone_cleared(Game& g);        // zone cleared and another one follows: the choice opens shortly
// (0.5.6) The gladiator has lost `thirds` thirds of its health (1 or 2): if one of them has not been
// rewarded yet in this map, opens the choice for it. True if the choice is now open.
bool cards_boss_third(Game& g, int thirds);
void cards_zone_start(Game& g);          // start (or new start) of a zone: the shields recharge
void card_take(Game& g, int i, int c);   // the player i takes the card c
void cards_update(Game& g);              // choice open: everyone's cursors and confirmations, then it closes
void cards_hud(const Game& g, Hud* h);               // boxes of the choice (in place of the pause)
void card_lose_all(Game& g, int i);            // whoever leaves the game loses their cards
uint8_t card_shot_fx(Game& g, int i, int kind);       // SFX_* of player i's shots of this kind
void card_shot_mods(Game& g, int i, Shot* s);         // normal shot just fired: damage, PERFORANTE, RIMBALZO, combo
void card_shot_hit(Game& g, int k, const Shot& s);    // a player's shot hit monster k (still alive)
// COLPI ESPLOSIVI (0.6): the rifle shot s bursts at `at`: part of its damage to the monsters around
// (not to monster skip, the one it hit; -1 none).
void card_shot_blast(Game& g, const Shot& s, Vec3 at, int skip);
void card_elem_hit(Game& g, int k, int owner, int elem);   // fire or snow on monster k: maybe VAPORE
void card_burn_tick(Game& g, int k);                  // burning monster: damage and little flames
bool card_shield_hit(Game& g, int i);                 // SCUDO: true if the hit is stopped
void card_special_used(Game& g, int i);               // SPECIALE GENEROSO
bool cards_layout_ok(Game& g, char* why, int n, bool all = false);   // tests: names and descriptions fit in the boxes (all: writes them all)
// Tests (0.5.6), in the current language: the texts of GRAFICA (pause item, popup) and of the LAN
// game saved also on the console that joins (question, slots, waiting room) fit in their places.
bool gfx_layout_ok(Game& g, char* why, int n);
bool join_layout_ok(char* why, int n);
// Tests (0.6), in the current language: the experience on the end-of-map screen (level, "LIVELLO n!",
// bar, points, new card) fits in the rows of the table, also with four players.
bool stats_layout_ok(char* why, int n);

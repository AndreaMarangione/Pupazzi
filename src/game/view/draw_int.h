// Internals of the drawing of the creatures (0.7): what the files of the planets (view/worlds/*.cpp)
// need from the common code, and the tables that tell the common code how each monster, boss and
// shot is built and drawn. How to add the creatures of a planet: docs/pianeti/creature.md.
//
// The common code (models.cpp: meshes; game_draw.cpp: poses, drawing and HUD) never asks for a
// type (MO_*, BOSS_*, SK_*): it reads the rows of MONSTER_LOOKS, BOSS_LOOKS and SHOT_LOOKS
// (worlds/looks.cpp), indexed by the ids of the rules. A planet file keeps its meshes in a struct of
// its own and has the build and draw functions that the rows point to.
#pragma once
#include "game/sim/game_int.h"
#include "game/view/models.h"

namespace look {

// --- mesh building (models.cpp) --------------------------------------------------------------
// Rounded shapes added to the builder B, which begin() empties and end() turns into a mesh; all
// facing +Z with the origin at the feet. outline() adds the dark "inverted hull" to the triangles
// added since the last outline() or skip_outline().

const uint32_t INK = 0x1B1622;        // outline of characters and monsters
const float OL = 0.03f;               // outline thickness

extern MeshBuilder B;                 // builder in use

void begin(void);
Mesh end(void);
// Finishes the mesh into *dst and frees it together with the models (models_free): the meshes of
// the planet files are built this way.
void end(Mesh* dst);
void outline(float t = OL, uint32_t c = INK);
void skip_outline(void);
void unlit(bool on);

void ell(float x, float y, float z, float rx, float ry, float rz, uint32_t c, int su = 8, int sv = 5);
void ball(float x, float y, float z, float r, uint32_t c, int su = 6, int sv = 4);
void bbox(float x0, float y0, float z0, float x1, float y1, float z1, float bev, uint32_t c);
// Cylinder or cone (r1 = 0) from the base along direction dir.
void cyl(Vec3 base, Vec3 dir, float r0, float r1, float len, uint32_t c, int seg = 6);
void cone(Vec3 base, Vec3 dir, float r, float len, uint32_t c, int seg = 5);
// Rotated ellipsoid: semi-axes r along the local axes, then the rotation rot.
void ell_rot(Vec3 c, Vec3 r, const Xform& rot, uint32_t col, int su = 6, int sv = 4);
// Open prism (no caps) from a to b, for bars and wires: the ends finish inside other pieces.
void tube(Vec3 a, Vec3 b, float r, uint32_t c, int seg = 6);
// Box with half-sizes h centered at c, rotated by rot.
void box_rot(Vec3 c, Vec3 h, const Xform& rot, uint32_t col, float bev = 0.0f);
// Cartoon highlight dot (eyes, glass, metals): white and unlit.
void shine(float x, float y, float z, float r, uint32_t c = 0xFFFFFF);
// Cartoon eye: white with the pupil and the highlight dot, facing +Z.
void eye(float x, float y, float z, float r, float pupil, uint32_t white = 0xFFFFFF, uint32_t pup = 0x1A1520, bool hi = true);
// Triangle facing away from ctr (toward ctr if in = true).
void tri_from(int i0, int i1, int i2, Vec3 ctr, uint32_t c, bool in = false);
// Ellipsoid shell with a round opening around the direction hole (cosine of the opening hc;
// hc > 1: no opening). in = true: the inner wall, which is seen through the opening.
void shell(Vec3 c, Vec3 r, int su, int sv, Vec3 hole, float hc, uint32_t col, bool in);
// Torus around the local Y axis (radius R, thickness rt), placed by xf.
void torus(const Xform& xf, float R, float rt, int su, int sv, uint32_t col);
// Convex polygon (x, y) extruded along Z from z0 to z1, placed by xf.
void prism(const float (*p)[2], int n, float z0, float z1, const Xform& xf, uint32_t col);
// Blade with a rhombus cross-section along +Z: from the base (z0, half width w0) to the tip at z2,
// width w1 at z1, spine thickness h (along X). Two tones of light: it reads as metal.
void blade(float z0, float w0, float z1, float w1, float z2, float h, const Xform& xf, uint32_t col);
// Surface of revolution closed at both ends: pr[k] = (y, radius); the axis bends by (bx, bz) with
// the square of the height above y_bend; zk squashes the sections along Z. Placed by xf. cols (if
// given): one color for each band between two points of the profile (n - 1).
void lathe(const float (*pr)[2], int n, int seg, float bx, float bz, float y_bend, float zk, const Xform& xf, uint32_t col,
           const uint32_t* cols = 0);
// Horizontal quad facing up (marks on the ground).
void flat_quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint32_t col);
Mesh flat_ring(float r0, float r1, int seg, uint32_t c, float y = 0.03f);
Mesh flat_disc(float r, int seg, uint32_t c, float y = 0.02f);

// --- poses and drawing (game_draw.cpp) -------------------------------------------------------
// Everything that is drawn goes into the frame with push, in order: the order of the pushes is the
// order of the drawing.

void push(const Mesh* m, const Xform& xf, uint8_t flash = 0, uint8_t dim = 0, uint32_t flags = 0);

inline Xform at(float x, float y, float z, float yaw) { return xf_mul(xf_translate(v3(x, y, z)), xf_rot_y(yaw)); }
inline Xform at(Vec3 p, float yaw) { return at(p.x, p.y, p.z, yaw); }
inline Xform part(const Xform& root, float x, float y, float z, float pitch) {
  return xf_mul(root, xf_mul(xf_translate(v3(x, y, z)), xf_rot_x(pitch)));
}
inline Xform scaled(const Xform& x, float sx, float sy, float sz) { return xf_mul(x, xf_scale(sx, sy, sz)); }
inline Xform ground_at(Vec3 p, float s) { return xf_mul(xf_translate(p), xf_scale(s, 1.0f, s)); }
// Arm hanging from the pivot (x, y, z): first tilted sideways by roll (around Z, positive towards
// +X: outwards for the arm on the right, towards the body for the one on the left), then raised by
// pitch.
inline Xform limb(const Xform& root, float x, float y, float z, float pitch, float roll) {
  return xf_mul(root, xf_mul(xf_translate(v3(x, y, z)), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))));
}
// Rotation around a point (coordinates of the piece).
inline Xform about(Vec3 p, const Xform& r) { return xf_mul(xf_translate(p), xf_mul(r, xf_translate(p * -1.0f))); }
// Piece hung from the pivot p, dangling (along -Y) towards q.
inline Xform hang(Vec3 p, Vec3 q) { return xf_mul(xf_translate(p), xf_align_y(normalize(p - q))); }
inline float smooth01(float x) {
  x = clampf(x, 0.0f, 1.0f);
  return x * x * (3.0f - 2.0f * x);
}
// From 0 at t0 to 1 at t1, smoothly (the phases of an action).
inline float span(float t, float t0, float t1) { return smooth01((t - t0) / (t1 - t0)); }
// Arm of two pieces with lengths a and b from the shoulder s to the hand h (moved closer if it is
// too far): the elbow, on the side of hint.
Vec3 elbow_ik(Vec3 s, Vec3* h, float a, float b, Vec3 hint);

// Height of the ground under p (the walkable surface just below it).
float ground_under(const Game& g, Vec3 p);
// Disc shadow of size k (0 small, 1 medium, 2 large, 3 boss) in the tone of the map's ground; none
// with low details (0: push skips it).
const Mesh* shadow(const Game& g, int k);
// (0.10) ...of whoever stands at p: on the cells 'n' of perpetual shade (Mercury, a dark blue floor) a cold dark blue one.
const Mesh* shadow_at(const Game& g, int k, Vec3 p);
// The shadow of a monster: the size of its row (MonsterLook::shadow), where it stands (shadow_at).
const Mesh* monster_shadow(const Game& g, const Monster& m);
// (0.9) Venus. The wake of a swimmer under the lava (Monster::under, Boss::under): blobs of brighter lava and
// bubbles around p and behind it (vx, vz: its velocity), `size` its width; it moves with the time of the game. The
// shadow on the ground of something high in the air (a boss that flies), h metres up, r its radius: smaller and
// lighter the higher it is.
void push_lava_wake(const Game& g, Vec3 p, float vx, float vz, float size, int seed);
void push_air_shadow(const Game& g, Vec3 p, float h, float r);

// The common meshes stay in Models (M, models.h): the crown of the mini-bosses (M.crown), the "!"
// (M.alert), the little stars of the stunned (M.stars), the glows (M.glow[PC_*]), the marks on the
// ground any monster or boss may use (M.mark_lob, M.mark_sector*, M.mark_half*, M.mark_lane_*,
// M.mark_crack*, M.mark_impact, M.ring...), the shots of the heroes.

// --- look tables (worlds/looks.cpp) ----------------------------------------------------------

// Monster (MO_*). draw: its body with the animations, its mini-boss details (m.elite: trims and
// crown) and its shadow; flash: white of the hit; rise: 0..1 how far it still is under the ground
// (it climbs out of the mark M.mark_rise, already drawn); sy, sxz: squash and stretch, already
// multiplied by ELITE_SCALE for a mini-boss.
typedef void (*MonsterDrawFn)(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
struct MonsterLook {
  void (*build)(void);          // its meshes (models_build, in the order of the table)
  void (*build_elite)(void);    // the meshes of its mini-boss (trims), 0 none: after the common crown
  MonsterDrawFn draw;
  float top;                    // top of its drawing on the ground (health bar, flame of the burning), m
  float bar_w;                  // width of its health bar, pixels at 640x480
  int shadow;                   // size of its shadow (see shadow)
  int mb_notches;               // its mini-boss's bar at the top: notches at equal steps (where it calls reinforcements)
};
extern const MonsterLook MONSTER_LOOKS[];   // MO_NTYPES rows (checked in worlds/looks.cpp)

// Boss (BOSS_*, Boss::type). draw: the whole boss with its pose and its shadow (flash: hit; dim:
// fading while it vanishes after the defeat).
struct BossLook {
  void (*build)(void);
  void (*draw)(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
  int dead_frames;              // after the defeat it is drawn for dead_t 1..dead_frames - 1
  int bar_notches;              // its bar at the top: notches at equal steps (the stages)
  // (0.8) How dark it makes everything now, while alive, from 0 to 1 (the eclipse of Phobos and Deimos):
  // view_build_frame turns the sky to a dark red-violet and puts a dark veil over the world, with the marks
  // on the ground drawn over it as in a storm. 0: never.
  float (*gloom)(const Game& g, const Boss& b);
  // (0.10) While it flies (Boss::fly_h > 0) its body is drawn high over its shadow, and the camera, which looks down from the
  // south, sees it north of the shadow by about 0.7 times the height of the body: the box the camera keeps in its framing
  // with the heroes (camera.cpp) reaches north of the shadow air_north times fly_h (as far as the heroes still fit). 0: the
  // box round its shadow, as for the dragon of Venus.
  float air_north;
};
extern const BossLook BOSS_LOOKS[];
extern const int NBOSS_LOOKS;
static inline const BossLook* boss_look(int type) { return type >= 0 && type < NBOSS_LOOKS ? &BOSS_LOOKS[type] : 0; }

// Shot (ShotKind).
struct ShotLook {
  void (*build)(void);          // its meshes, 0: they are common (the heroes' shots, models.cpp)
  void (*draw)(const Game& g, const Shot& s);
  float shadow;                 // small shadow under it (scale of shadow 0, pushed after draw), 0 none
};
extern const ShotLook SHOT_LOOKS[];   // NSHOTKINDS rows (checked in worlds/looks.cpp)

// --- the heroes' shots (game_draw.cpp) ---------------------------------------------------------
void draw_bullet(const Game& g, const Shot& s);
void draw_rocket(const Game& g, const Shot& s);
void draw_shard(const Game& g, const Shot& s);
void draw_frost(const Game& g, const Shot& s);
void draw_flame(const Game& g, const Shot& s);
void draw_lava(const Game& g, const Shot& s);
void draw_drop(const Game& g, const Shot& s);   // (0.10) Lesto's drop of quicksilver (SK_DROP)
void draw_lump(const Game& g, const Shot& s);   // (0.13) Rotolo's lump of ice (SK_LUMP) and its chips (SK_CHIP)
void draw_chip(const Game& g, const Shot& s);
void draw_bubble(const Game& g, const Shot& s);   // (0.14) Marea's bubble (SK_BUBBLE)
void draw_ring(const Game& g, const Shot& s);   // (0.12) Anello's ring of ice (SK_RING)
void draw_bolt(const Game& g, const Shot& s);   // (0.11) a flash of lightning (SK_BOLT: Nembo's, the eels', the boss's)

// --- Terra (worlds/terra.cpp) ------------------------------------------------------------------
void build_scorpion(void);
void build_scorpion_elite(void);
void draw_scorpion(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_archer(void);
void draw_archer(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_scarab(void);
void build_scarab_elite(void);
void draw_scarab(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_warrior(void);
void build_warrior_elite(void);
void draw_warrior(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_gladiator(void);
void draw_gladiator(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void build_arrow(void);
void draw_arrow(const Game& g, const Shot& s);
void build_javelin(void);
void draw_javelin(const Game& g, const Shot& s);

// --- Luna (0.7): worlds/luna.cpp (monsters, slice L1), worlds/luna_verme.cpp (the worm, slice L2),
// worlds/luna_sasso.cpp (the lobbed stone SK_STONE, common) ---------------------------------------
void build_flea(void);
void build_flea_elite(void);
void draw_flea(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_mole(void);
void build_mole_elite(void);
void draw_mole(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_spitter(void);
void draw_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_golem(void);
void build_golem_elite(void);
void draw_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_worm(void);
void draw_worm(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void build_stone(void);
void draw_stone(const Game& g, const Shot& s);

// --- Marte (0.8): worlds/marte.cpp (monsters, slice M1), worlds/marte_lune.cpp (Phobos and Deimos and
// their shots SK_METEOR and SK_SPLINTER, slice M2) ---------------------------------------------------
void build_spider(void);
void build_spider_elite(void);
void draw_spider(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_sand_spitter(void);
void draw_sand_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_devil(void);
void build_devil_elite(void);
void draw_devil(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_rover(void);
void build_rover_elite(void);
void draw_rover(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_moons(void);
void draw_moons(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
float moons_gloom(const Game& g, const Boss& b);
void build_meteor(void);
void draw_meteor(const Game& g, const Shot& s);
void draw_splinter(const Game& g, const Shot& s);

// --- Venere (0.9): worlds/venere.cpp (monsters and their shots SK_ACID and SK_MAGMA, slice V1),
// worlds/venere_drago.cpp (the lava dragon, slice V2) ---------------------------------------------------
void build_salamander(void);
void build_salamander_elite(void);
void draw_salamander(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_acid_spitter(void);
void build_acid_spitter_elite(void);
void draw_acid_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_gnat(void);
void draw_gnat(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_turtle(void);
void build_turtle_elite(void);
void draw_turtle(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_acid_drop(void);
void draw_acid_drop(const Game& g, const Shot& s);
void draw_magma(const Game& g, const Shot& s);
void build_dragon(void);
void draw_dragon(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);

// --- Mercurio (0.10): worlds/mercurio.cpp (monsters and the rocket fist SK_FIST, slice M1),
// worlds/mercurio_messaggero.cpp (the winged messenger and its feathers SK_FEATHER, slice M2) -----------------------
void build_lizard(void);
void build_lizard_elite(void);
void draw_lizard(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_crystal(void);
void build_crystal_elite(void);
void draw_crystal(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_spark(void);
void draw_spark(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_iron_golem(void);
void build_iron_golem_elite(void);
void draw_iron_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_fist(void);
void draw_fist(const Game& g, const Shot& s);
void build_messenger(void);
void draw_messenger(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void build_feather(void);
void draw_feather(const Game& g, const Shot& s);

// --- Giove (0.11): worlds/giove.cpp (monsters, slice G1), worlds/giove_macchia.cpp (the Great Red Spot and its blocks of ice
// SK_ICE, slice G2) -----------------------------------------------------------------------------------------------------------
void build_ram(void);
void build_ram_elite(void);
void draw_ram(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_eel(void);
void build_eel_elite(void);
void draw_eel(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_jelly(void);
void draw_jelly(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_whale(void);
void build_whale_elite(void);
void draw_whale(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_spot(void);
void draw_spot(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void build_ice(void);
void draw_ice(const Game& g, const Shot& s);

// --- Saturno (0.12): worlds/saturno.cpp (monsters, the slingers' stone SK_SLING), worlds/saturno_guardiano.cpp (the Guardian of the
// Rings and the blocks of its ring, SK_BLOCK) -----------------------------------------------------------------------------------
void build_skater(void);
void build_skater_elite(void);
void draw_skater(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_slinger(void);
void build_slinger_elite(void);
void draw_slinger(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_shard(void);
void draw_shard_mob(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_colossus(void);
void build_colossus_elite(void);
void draw_colossus(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_sling_stone(void);
void draw_sling_stone(const Game& g, const Shot& s);
void build_guardian(void);
void draw_guardian(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);
void draw_ring_block(const Game& g, const Shot& s);

// --- Urano (0.13): worlds/urano.cpp (monsters, the snowballs SK_SNOWBALL and SK_BIGBALL), worlds/urano_yeti.cpp (the methane yeti) ------
void build_wolf(void);
void build_wolf_elite(void);
void draw_wolf(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_penguin(void);
void build_penguin_elite(void);
void draw_penguin(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_bat(void);
void draw_bat(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_walrus(void);
void build_walrus_elite(void);
void draw_walrus(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_snowball(void);
void draw_snowball(const Game& g, const Shot& s);
void draw_bigball(const Game& g, const Shot& s);
void build_yeti(void);
void draw_yeti(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);

// --- Nettuno (0.14): worlds/nettuno.cpp (monsters, the tentacle, the lights SK_LUME, the ink SK_INK), worlds/nettuno_kraken.cpp (the Kraken) -----------
void build_shark(void);
void build_shark_elite(void);
void draw_shark(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_lantern(void);
void build_lantern_elite(void);
void draw_lantern(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_piranha(void);
void draw_piranha(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_crab(void);
void build_crab_elite(void);
void draw_crab(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_tentacle(void);
void draw_tentacle(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz);
void build_lume(void);
void draw_lume(const Game& g, const Shot& s);
void build_ink(void);
void draw_ink(const Game& g, const Shot& s);
void build_kraken(void);
void draw_kraken(const Game& g, const Boss& b, uint8_t flash, uint8_t dim);

}  // namespace look

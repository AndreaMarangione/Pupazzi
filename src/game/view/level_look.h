// (0.7) Map styles: what a planet's file (src/game/view/worlds/<planet>_styles.cpp) needs to give its
// maps their look. Internal to the building of the map geometry (level_mesh.cpp): the rest of the
// view sees only StyleInfo (level_mesh.h).
//
// A style is a row of data (palette and parameters) plus plain function pointers (hooks) for the
// pieces that change from style to style; a NULL hook means the common default, written in
// level_mesh.cpp. The rows are registered in worlds/styles.cpp, in the order of the STYLE_* ids
// (game/sim/level.h). Everything here runs while the view builds a map: the variety comes from the
// hash functions of the cells (hash2, hf, hs, fbm), never from the game's random number generator.
// The order in which a hook emits vertices and triangles is part of the result (images are
// compared bit by bit between versions): changing it changes the pictures.
#pragma once
#include "game/view/level_mesh.h"
#include <stddef.h>   // NULL: a hook left to the common default

namespace mapstyle {

// --- hashes, noise and colours ------------------------------------------------------------------

uint32_t hash2(int x, int y, int s);
float hf(int x, int y, int s);                        // [0, 1)
float hs(int x, int y, int s);                        // [-1, 1)
float vnoise(float x, float z, int seed);             // value noise, smooth, in [0, 1]
float fbm(float x, float z, int seed, float scale);   // two octaves: patches of about "scale" meters
uint32_t mix(uint32_t a, uint32_t b, float t);        // 0xRRGGBB from a (t = 0) to b (t = 1)
uint32_t lighten(uint32_t c, float t);                // towards white (t > 0) or black (t < 0)

// --- mesh building ------------------------------------------------------------------------------

// Triangle with its face towards "facing"; drops the degenerate ones.
void tri_f(MeshBuilder* mb, Vec3 a, Vec3 b, Vec3 c, Vec3 facing, uint32_t col);
void quad_f(MeshBuilder* mb, Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, Vec3 facing, uint32_t col);
// Fan of a convex polygon (p[0] is the pivot, at most 48 points), with shared vertices.
void fan_f(MeshBuilder* mb, const Vec3* p, int n, Vec3 facing, uint32_t col);
void quad_up(MeshBuilder* mb, float x0, float z0, float x1, float z1, float y, uint32_t c);   // horizontal, facing up
void unlit(MeshBuilder* mb, bool on);                 // the triangles added from here on ignore the light

// Piece of mesh built around the origin, then put in its place (rotated and scaled).
struct Part { int v0, t0; };
Part part(const MeshBuilder* mb);
void place(MeshBuilder* mb, Part p, Vec3 pos, float yaw, float s);
void place_xf(MeshBuilder* mb, Part p, const Xform& xf);
void outline(MeshBuilder* mb, Part p, float t, uint32_t c);   // dark hull of thickness t around the piece

// Box with beveled edges (bev > 0) and the outline (t > 0).
void obox(MeshBuilder* mb, Vec3 mn, Vec3 mx, float bev, uint32_t c, uint32_t line, float t);
// Box without the bottom (10 triangles): for details resting on something.
void box5(MeshBuilder* mb, Vec3 mn, Vec3 mx, uint32_t c);
// Cylinder without the caps from a to b (trunks, poles): 2 * seg triangles.
void pipe(MeshBuilder* mb, Vec3 a, Vec3 b, float r0, float r1, int seg, uint32_t c);
// Leaf with one side only (palm fronds, bamboo, ferns), from a to tip: 4 triangles.
void frond(MeshBuilder* mb, Vec3 a, Vec3 tip, float w, float droop, uint32_t c, uint32_t c2);
// Dome: upper half of an ellipsoid with its base on the plane y = c.y (dunes, hills, fog, canopies).
void dome(MeshBuilder* mb, Vec3 c, float rx, float hgt, float rz, int seg, int rings, uint32_t col);
float dome_h(Vec3 c, float rx, float hgt, float rz, float x, float z);   // its height at (x, z), -1 outside
// Pyramid with a rectangular base and the tip (the top capk of the height) in another color.
void pyramid(MeshBuilder* mb, Vec3 c, float hx, float hz, float hgt, uint32_t col, uint32_t cap, float capk, uint32_t line, float t);
// Square-based prism that narrows towards the top, without a bottom (obelisks, distant towers).
void taper_box(MeshBuilder* mb, Vec3 c, float h0, float h1, float y0, float y1, uint32_t col);
// Truncated pyramid from the rectangle [x0, x1] x [z0, z1] at y0 to the one inset by "in" at y1: 10 triangles.
void tier(MeshBuilder* mb, float x0, float z0, float x1, float z1, float in, float y0, float y1, uint32_t col, uint32_t top);

// --- small decorations --------------------------------------------------------------------------

void tuft(MeshBuilder* mb, Vec3 at, float hgt, uint32_t c, uint32_t h);            // three blades of grass
void flower(MeshBuilder* mb, Vec3 at, uint32_t petal, uint32_t heart);             // flat, on the ground
void pebble(MeshBuilder* mb, Vec3 at, float s, uint32_t c);                         // flat stone
// Tuft of n grass blades (two faces per blade), hg (+ up to hv) tall, w wide, around the origin.
void blades(MeshBuilder* mb, int n, float r, float hg, float hv, float w, uint32_t c0, uint32_t c1, int seed);

// --- build context ------------------------------------------------------------------------------

// Ground types (the key of a cell is type * 4 + tone). (0.9) TK_HOT: the ground that burns of Venus, its tone
// HOT_LAVA_T, HOT_ACID_T or HOT_CRUST_T (the colours: style_lava, style_acid, style_crust of level_mesh.h).
enum { TK_FLOOR = 0, TK_PATH, TK_BED, TK_DIRT, TK_WATER, TK_WALL, TK_PLAT, TK_OUT, TK_PIT, TK_PAVE, TK_BLOCK, TK_HOT, TK_NKINDS };
enum { HOT_LAVA_T = 0, HOT_ACID_T, HOT_CRUST_T, SLICK_ICE_T };   // (0.13) the slick ice of Uranus 'i', level with the ground (style_ice)
const int NKEYS = TK_NKINDS * 4;
const int EW_MAX = LV_MAX_W + 2 * LV_MARGIN_X, EH_MAX = LV_MAX_H + LV_MARGIN_N + LV_MARGIN_S;

struct Style;

// The map being built. The extended grid is the map plus the landscape around it (LV_MARGIN_*).
struct Build {
  const Level* L;
  LevelMeshes* out;       // where the meshes go
  const Style* S;
  int MW, MN, ew, eh;     // margin to the west and to the north, size of the extended grid (map + landscape)
  bool pits;              // the map has the cenote: the plane under everything sinks below its water
  float ox, oz;           // world = extended grid + (ox, oz)
  uint8_t key[EH_MAX][EW_MAX];
  float ky[NKEYS];        // height of the surface
  uint32_t krgb[NKEYS];
  uint8_t kprio[NKEYS];   // which one stays joined at checkerboard crossings
  float kround[NKEYS];    // radius of the corners
  float far_y;            // height of the distant ground
  // Wall blocks of at least 2x2 cells: pyramids, obelisks, huts, towers, statues.
  int nblocks;
  int16_t blk[64][4];     // x, z, w, h (map cells)
  int8_t blk_at[LV_MAX_H][LV_MAX_W];   // block of each map cell, -1 none
};
extern Build B;

inline int kkind(int k) { return k >> 2; }
inline int cell_or_void(const Level* L, int cx, int cz) {   // C_VOID outside the map
  if (cx < 0 || cz < 0 || cx >= L->W || cz >= L->H) return C_VOID;
  return L->cell[cz][cx];
}
inline int cell_ext(int i, int j) { return cell_or_void(B.L, i - B.MW, j - B.MN); }   // cell of the extended grid
inline int keyat(int i, int j) {
  i = i < 0 ? 0 : (i >= B.ew ? B.ew - 1 : i);
  j = j < 0 ? 0 : (j >= B.eh ? B.eh - 1 : j);
  return B.key[j][i];
}
inline Vec3 wpos(float ex, float y, float ez) { return v3(ex + B.ox, y, ez + B.oz); }
// Center of the map cell (cx, cz) in world coordinates.
inline Vec3 ccenter(int cx, int cz) { return cell_center(B.L, cx, cz); }
int dist_out(int i, int j);               // distance (cells, Chebyshev) of a cell of the extended grid from the map; 0 inside
int key_world(float x, float z);          // ground key at the world point (x, z)
bool outside_kind(int k);                 // landscape or paving outside the map

// --- edge profiles ------------------------------------------------------------------------------

// Cross-section swept along the edge between a high surface and a low one (walls, platforms, banks):
// points from the bottom up, offset outwards (towards the low side) and height, a color per
// segment; optionally the dark outline (a hull a little further out).
struct Profile {
  int n;
  float o[16], y[16];      // offset outwards (towards the low side) and height
  uint32_t c[15];
  uint8_t ul[15];          // unlit segment
  int nh;                  // outline: points (0 = none)
  float ho[4], hy[4];
  uint32_t hc;
};
void pf_pt(Profile* p, float o, float y);                                   // first point
void pf_seg(Profile* p, float o, float y, uint32_t c, bool ul = false);     // segment up to the point (o, y)
void pf_hull(Profile* p, float t, uint32_t c, float omax, float ybot, float ytop);

// --- distant scenery ----------------------------------------------------------------------------

void map_box(float* cx, float* cz, float* hx, float* hz);   // center of the map's rectangle and half sizes (world)
// Builder for a landscape shape at (x, z): the chunk that contains it, or a 24 m tile beyond the
// extended grid (the renderer culls the pieces outside the framing).
MeshBuilder* scene_mb(float x, float z);
bool in_ring(float x, float z, float r);     // on the strip around the map that the play camera sees
bool far_seen(float x, float z, float r);    // beyond it, seen by the menus (south) or the end of the map (north)
bool shown(float x, float z, float r);       // one of the two: build it only if true
float out_dist(float x, float z);            // distance (world) from the map's rectangle, 0 inside

// --- pieces with a common default ---------------------------------------------------------------

// Tree with a round crown (the default tree) and boulder (the default 'o' cell); s scale, h hash.
void round_tree(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed);
void boulder(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed);

// Low wall '=': continuous runs towards the low or high walls next to it. low_wall_shape works out
// the shape (t: half thickness), low_wall_draw draws the runs and the coping.
struct LowWall {
  bool w, e, n, s, any;   // neighbors that are walls
  float t, top;           // half thickness, height
  float x0, x1, z0, z1;   // central piece (extended towards west and east)
};
LowWall low_wall_shape(int cx, int cz, Vec3 c, float t);
void low_wall_draw(MeshBuilder* mb, const Style& S, Vec3 c, const LowWall& lw);

// A wall block (at least 2x2 cells, see Build::blk) on which a style puts a large set piece.
struct BlockRect {
  int bx, bz, bw, bh;      // map cells
  float x0, z0, x1, z1;    // world rectangle
  Vec3 mid;                // its center on the ground
  float shortest;          // shorter side (cells)
};

// One leaf of a gate (gi, side), built with the hinge at the origin: s runs from the hinge towards
// the center of the gate (up to len), w across the leaf (half thickness).
struct GateLeaf {
  MeshBuilder* mb;
  const Style* S;
  int gi, side;
  bool horiz;              // west-east gate
  float sg, len;
  Vec3 P(float s, float y, float w) const { return horiz ? v3(sg * s, y, w) : v3(w, y, sg * s); }
  // Box from s0 to s1, y0 to y1, w thick on each side; bevel and outline (0: none).
  void box(float s0, float s1, float y0, float y1, float w, uint32_t col, float bev, float t) const;
  // Pyramid at s, y: half sizes along and across the leaf, height.
  void tip(float s, float y, float hs_, float hw, float hgt, uint32_t col, float t) const;
};

// Colours of the targets of the task "abbatti": outline and glowing signs (DM_TARGET_GLOW0..2).
const uint32_t TARGET_INK = 0x1B1622;
extern const uint32_t TARGET_GLOW[3];
// Glowing sign on face 0..3 (+Z, +X, -Z, -X) of a target: at height y, u sideways on the face, half
// sizes hw x hh, out: distance of the face from the axis.
void glow_quad(MeshBuilder* mb, int face, float y, float u, float hw, float hh, float out, uint32_t col);
// Jade green of the crate (DM_CRATE_TAL) with the talisman inside.
const uint32_t CRATE_MARK = 0x3CE07A;

// --- the style ----------------------------------------------------------------------------------

struct Style {
  StyleInfo info;          // music, mark over the task targets, HUD text (level_mesh.h)
  // Palette.
  // ground: base color of the types and how much the tones vary
  uint32_t floor, path, bed, dirt, water, water_deep, out, out2, pave;
  float floor_var, out_var;
  uint32_t foam, bank;
  // walls
  uint32_t wall, wall_top, wall_dark, wall_band, wall_band2, wall_trim, wall_line;
  float wall_round;
  // platforms
  uint32_t plat_side, plat_top, plat_trim;
  float plat_round;
  // objects
  uint32_t trunk, trunk_dark, leaf0, leaf1, leaf_line;
  uint32_t rock, rock_dark, rock_line;
  uint32_t low, low_top;
  uint32_t block, block_top;
  uint32_t deco0, deco1, deco2;
  uint32_t gate, gate_dark, gate_metal;
  uint32_t outline;

  // Parameters.
  float floor_patch;       // size of the tone patches of the floor (m)
  int out_plain;           // outside the map, from this distance (cells) the ground has a single tone
  bool out_paved;          // outside the map paving (TK_PAVE) instead of landscape
  bool path_band;          // dark band along the edges of the paths
  bool plat_patches;       // platforms in two tones, in patches
  float block_y;           // wall blocks (2x2 and more): height of their base; 0 = they stay walls
  uint32_t block_base;     // color of the top of that base
  uint32_t track_sleeper;  // sleepers of the cart's track
  bool reeds;              // reeds along the banks
  float margin_trees;      // trees on the strip around the map (probability); 0 = nothing on the strip
  uint32_t margin_tuft;    // tufts on that strip
  uint32_t bush0, bush1, bush_line, bush_flower;   // DM_BUSH: three humps, outline, flowers (0: none)
  uint32_t tramp_body, tramp_skin;                  // DM_TRAMP: drum
  uint32_t target_stone, target_band, target_band2; // DM_TARGET (totem) and DM_RUBBLE

  // Hooks: NULL is the common default (in brackets).
  // Tree 'T' and the trees on the strip; s scale, h hash, detailed: in the map (else far, cheaper). [round_tree]
  void (*tree)(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed);
  // Boulder / ruin 'o' at the center c of the map cell (cx, cz). [boulder]
  void (*rock_cell)(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h);
  // Low wall '='. [low_wall_shape with t = 0.17, low_wall_draw]
  void (*low_wall)(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h);
  // 1 m block 'c'. [stone block with its top, and block_face]
  void (*block_cell)(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h);
  // Carving on the default block, around the origin (the face towards the camera is +Z). [none]
  void (*block_face)(MeshBuilder* mb, const Style& S);
  // Small decoration at "at" on a free floor or path cell (ccell: C_FLOOR or C_PATH). [a pebble now and then]
  void (*ground_deco)(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell);
  // Mark on the ground where the monsters come out (spawn points of the zones). [none]
  void (*spawn_mark)(MeshBuilder* mb, const Style& S, Vec3 c);
  // Large set piece on a wall block (pyramids, temples, towers, statues). [none]
  void (*block_piece)(MeshBuilder* mb, const Style& S, const BlockRect& r);
  // Profiles of the edges of walls, platforms and pits (ybot: bottom, yh: top). [plain wall with a
  // band and a cornice; stone podium; rock wall of the cenote]
  void (*wall_profile)(Profile* p, const Style& S, float ybot, float yh);
  void (*plat_profile)(Profile* p, const Style& S, float ybot, float yh);
  void (*pit_profile)(Profile* p, const Style& S, float yh);
  // Details along a straight wall edge from p0 to p1 (u its direction, n the normal towards the low
  // side); inner: the side of a border wall that faces the map. [none]
  void (*wall_dressing)(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner);
  // Details along a straight edge of a pit. [none]
  void (*pit_dressing)(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n);
  // Distant landscape: shapes put with scene_mb where shown() says. [none]
  void (*landscape)(const Style& S);
  // Gates: a leaf; a post on each side (base on the ground, on the wall cell next to the passage);
  // what stands over the passage (mid on the ground, yaw 0 for west-east gates, span its width).
  // [iron railing; plain stone jamb; none]
  void (*gate_leaf)(const GateLeaf& g);
  void (*gate_post)(MeshBuilder* mb, const Style& S, Vec3 base);
  void (*gate_top)(MeshBuilder* mb, const Style& S, Vec3 mid, float yaw, float span);
  // Moving objects (LevelMeshes::dyn), origin on the ground at the center of the cell. [bush0/1 and
  // bush_flower; tall grass; terracotta amphora; drum of tramp_body and tramp_skin; carved totem of
  // target_stone with glowing eyes]
  void (*bush)(MeshBuilder* mb, const Style& S);
  void (*grass)(MeshBuilder* mb, const Style& S);
  void (*crate)(MeshBuilder* mb, const Style& S, bool talisman);
  void (*tramp)(MeshBuilder* mb, const Style& S);
  // Target of the task "abbatti": d is DM_TARGET or one of DM_TARGET_GLOW0..2 (the signs, unlit, in
  // TARGET_GLOW[d - DM_TARGET_GLOW0]); DM_RUBBLE stays common.
  void (*target)(MeshBuilder* mb, const Style& S, int d);
  // (0.7) A den 'V' (Level::dens, the worm's arena): centre c on the ground, radius r (the circle as big
  // as its cells), how many cells. It goes into the chunk of the map that holds its centre. [a dark hole
  // with a rim of broken ground]
  void (*den)(MeshBuilder* mb, const Style& S, Vec3 c, float r, int cells);
  // (0.7) The escort of the task "scorta" (LevelMeshes::escort), piece by piece: ESC_BODY (origin on the
  // ground at its centre, front +Z), ESC_WHEEL (centre at the origin, axle along X: the drawing puts
  // four at +-CART_WHEEL_X, CART_WHEEL_Y, +-CART_WHEEL_Z of models.h and turns them with the way covered
  // over CART_WHEEL_R), ESC_LOAD (origin at its base, put at CART_IDOL_Y on the body). [the Earth's
  // wooden cart with the golden idol, models.cpp]
  void (*escort)(MeshBuilder* mb, const Style& S, int piece);
};

// The style with id s (STYLE_*, worlds/styles.cpp); out of range the first one.
const Style& style_of(int s);

}  // namespace mapstyle

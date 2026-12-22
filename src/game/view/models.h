// Cartoon-style models: rounded shapes, solid colors, dark outline.
// Built once by the first view (view_create) and shared (the GPU renderer recognizes them by their id).
#pragma once
#include "game/game.h"
#include "game/sim/shapes.h"

// Character: the body has its origin at the feet and faces +Z; arms and legs hang from their
// pivots (they extend towards -Y) and are animated by rotating them.
struct CharMesh {
  Mesh body, arm_l, arm_r, leg, accent[4];
  Mesh fx;               // part that moves by itself: Zolfo's flame, Marzio's antennae, Mochi's ear
  Vec3 fx_at;            // its pivot (body coordinates)
  float sh_x, sh_y;      // shoulders at (+-sh_x, sh_y)
  float hip_x, hip_y;    // hips at (+-hip_x, hip_y)
  float arm_len;         // hand at -arm_len from the pivot
  float top;             // above the head
  float rest_r, swing_r; // right arm: tilt at rest and how much it swings when walking (Astro's shotgun)
  Vec3 tip;              // where the shot's flash starts (shotgun muzzle or hand), in the right arm's coordinate system
};

// Rotation that takes the local axes X, Y, Z onto x, y, z (orthonormal, right-handed).
static inline Xform xf_axes(Vec3 x, Vec3 y, Vec3 z) {
  Xform r = xf_identity();
  r.r[0] = x.x; r.r[1] = y.x; r.r[2] = z.x;
  r.r[3] = x.y; r.r[4] = y.y; r.r[5] = z.y;
  r.r[6] = x.z; r.r[7] = y.z; r.r[8] = z.z;
  return r;
}
// Explorer's capsule: it takes up one cell (origin on the ground at the center); the explorer
// stands on the floor, CAPSULE_FLOOR high, moved by CAPSULE_EXPLORER_Z towards the back.
const float CAPSULE_FLOOR = 0.22f, CAPSULE_EXPLORER_Z = -0.02f;
const float CAPSULE_LIGHT_Y = 1.3f;    // small light on top of the antenna (blinks)
enum { NCLOSED = 5 };          // heroes still to unlock (0.6): Lesto (until the boss of Mercury is beaten), Nembo, Anello, Rotolo, Marea
struct Models {
  CharMesh ch[NCHARS];
  // Heroes still to unlock, as CHI GIOCA? shows them: a dark shape each (origin at the feet, facing
  // +Z) and the question mark that floats in front of it (origin at its foot; closed_mark: where,
  // in the shape's coordinates).
  Mesh closed[NCLOSED], qmark;
  Vec3 closed_mark[NCLOSED];
  // (The monsters, the bosses and the shots of each planet are in its own file, view/worlds/*.cpp.)
  // The heroes' shots (facing +Z).
  Mesh bullet, rocket, rocket_fire, shard, frost, frost_mist, lava;
  Mesh talisman, talisman_glow, bomb, bomb_spark;
  // Crate power-ups (0.5.4, PW_* in game_int.h): spinning coin with the power-up's picture on both
  // faces (center at the origin, faces towards +-Z) and ring on the ground (from 0.62 to 0.74 m: it
  // is scaled).
  Mesh pw_coin[4], pw_ring[4];
  Mesh shadow[4];        // small, medium, large, boss (on grass)
  Mesh shadow_tone[3][4];  // the same shadows on sand and on stone (the drawing chooses based on the map's ground);
                           // (0.9) and dark on basalt (StyleAir::dark_shadows)
  Mesh ring[4], ring_big[4];
  Mesh aim_dash[4], aim_ring[4];
  Mesh mark_lob, mark_fill, mark_crack, mark_crack_glow, rock_spikes, mark_rise, mark_blast;
  // (0.7) Shock wave (MK_WAVE): one piece of its front (1 long along X, the tangent; 1 wide along Z, across
  // the front; raised a little, bright and unlit: the drawing puts the pieces around the circle) and the
  // thin ring where it ends (radius 1: it is scaled).
  Mesh mark_wave, mark_wave_edge;
  // (0.8) Mars: a cobweb on the ground (MK_WEB: radius 1, it is scaled) and a streak of the sand that runs
  // in a storm's wind (1 long along +Z, light, unlit: the view puts them in the air around the framing).
  Mesh mark_web, sand_streak;
  // Gladiator's marks (0.5.1). Sweep sector: radius 1, towards +Z (edge, fill, flash of the hit).
  // Charge lane towards +Z: fill 2 wide and 1 long and arrows to be scaled, edges 1 long (only the
  // length is scaled), end 2 wide, impact mark where he crashes.
  Mesh mark_sector, mark_sector_fill, mark_sector_hit, mark_swoosh;   // mark_swoosh: white trail of the sword (arc)
  Mesh mark_lane_fill, mark_lane_edge, mark_lane_end, mark_chevron, mark_impact;
  Mesh blast, muzzle, alert, snow_ring, stars, smoke;   // (bushes, tall grass, crates, trampolines: LevelMeshes::dyn)
  Mesh capsule, capsule_open;  // explorer's capsule, closed and open
  Mesh capsule_light;          // antenna light (drawn intermittently)
  Mesh explorer;               // the capsule's explorer, arms up; origin at the feet
  Mesh cube[NPCOL], ball[NPCOL], glow[NPCOL];
  // (0.6) Zone tasks and mini-bosses. The cart to escort (origin on the ground at its centre, front
  // +Z), one of its wheels (centre at the origin, axle along X: at +-CART_WHEEL_X, CART_WHEEL_Y,
  // +-CART_WHEEL_Z) and the golden idol it carries (origin at its base, at CART_IDOL_Y on the cart).
  Mesh cart, cart_wheel, idol;
  Mesh task_mark;              // arrow pointing down (tip at the origin) above the targets and the cart
  Mesh task_ring;              // ring on the ground around a target (radius 1: it is scaled)
  Mesh cart_ring[3];           // ring of the heroes' distance around the cart: it moves, nobody near, monsters in the way
  Mesh crown;                  // crown of the mini-bosses (origin at the centre of its base: it is scaled); their trims: planet files
  Mesh mark_half, mark_half_fill, mark_half_hit;   // the general's swing: half a disc towards +Z (radius 1)
  // (0.9) Venus. The narrow sectors of the breaths (MK_SWEEP whose half span is one of SWEEP_SPANS: meshes of
  // their own, so that the mark is exactly where the flame hits; radius 1 towards +Z: edge, fill, flash). The
  // pools (MK_POOL, radius 1: it is scaled; POOL_LAVA, POOL_ACID unlit discs, POOL_SULFUR a little cloud of
  // yellow puffs). On the ground that burns (game_draw.cpp, push_hot): a blob of glowing lava (radius 1, flat),
  // a bubble of acid (radius 1), the glowing cracks of a cell of crust (1 x 1, centred at the origin) and a quarter
  // of a cell of crust turned to lava (from the origin to the corner +X +Z), square or with the outer corner round.
  Mesh mark_span[3], mark_span_fill[3], mark_span_hit[3];
  Mesh pool[8], lava_blob, acid_bubble, crust_glow, crust_lava, crust_lava_round;   // pool: one per POOL_* (models.cpp checks it)
  // (0.10) Mercury (build_mercury, after Venus): Lesto's drop of quicksilver (SK_DROP, facing +Z, radius 1: it is
  // scaled), a piece of his silver trail (MK_TRAIL: 1 long along +Z, 1 wide, flat, unlit: it is scaled) and the shade
  // of the sun on the ground is the view's (View::sun_shade); the pool of molten iron is pool[POOL_IRON], the pool of the
  // trail of light of the winged messenger pool[POOL_LIGHT] (white and gold; the messenger's drawing adds its glow). The
  // shadows on the cells 'n' of perpetual shade (Level::night): cold and dark blue, in the sizes of `shadow`.
  Mesh drop, trail;
  Mesh shadow_night[4];
  // (0.11) Jupiter (build_jupiter, after Mercury): a flash of lightning (SK_BOLT: a zigzag 1 long along +Y, unlit: it is stretched
  // from where it starts to where it strikes), a streak of the wind of a gust (1 long along +Z, light, unlit: the view puts them
  // over the islands, as the sand of Mars), a wisp of an updraft (a small cloud that rises from its cells), a dot of the arc
  // marked on it, the ring where it lands (radius 1), the circle of Nembo's rain of lightning (radius 1: it is scaled). The lee
  // of a gust on the ground is the view's (View::gust_lee).
  Mesh bolt, gust_streak, draft_wisp, draft_dot, draft_ring, rain_ring;
  // (0.12) Saturn: Anello's ring of ice (radius 1, lying flat: it is scaled), the ring of blocks of ice that turns round him, a
  // block that slides (its middle on the ground), the two runners of its groove (1 long along +X: scaled), the stop at its ends,
  // the chevron that lights up on it when the block is about to go (along +X).
  Mesh ice_ring, orbit_ring, slide_block, slide_rail, slide_stop, slide_chevron;
  // (0.13) Uranus: Rotolo rolled up (his avalanche), his lump of ice (radius 1) and a chip of it (along +Z), the block of ice that closes a
  // hero up to the neck (their feet at the origin).
  Mesh roll_ball, lump, chip, iced;
  Mesh shadow_snow[4];        // the shadows on snow (StyleAir::dark_shadows 2)
  Mesh accent_roll[4];        // the band of the player's colour round him while he rolls
  // (0.14) Neptune: Marea's bubble (radius 1), the crest of her wave (a ring of radius 1), an arrow of the currents (one cell, along +Z, on the
  // ground), dimmer when the tide has it still.
  Mesh bubble, surge, flow_arrow, flow_still;
};
// (0.9) The half spans (radians) of the narrow sectors with meshes of their own (Models::mark_span): the breaths
// of the monsters and of the boss of Venus (game/sim/worlds/venere.h). sweep_span: the index of a half span in
// it, -1 for any other (the sectors of the other planets: drawn as before).
enum { NSWEEP_SPANS = 3 };
extern const float SWEEP_SPANS[NSWEEP_SPANS];
int sweep_span(float half);
const float CART_WHEEL_X = 0.45f, CART_WHEEL_Y = 0.22f, CART_WHEEL_Z = 0.3f, CART_WHEEL_R = 0.22f, CART_IDOL_Y = 0.5f;

extern Models M;
extern const uint32_t PARTICLE_RGB[NPCOL];

void models_build(void);
void models_free(void);
uint32_t rgb_mix(uint32_t a, uint32_t b, float t);

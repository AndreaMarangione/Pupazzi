// Geometry of a map (level_mesh.cpp), in the style of the map: ground, walls and fixed obstacles
// in chunks of 8x8 cells, the distant scenery, the meshes of the dynamic objects and the gate
// leaves. Owned by the view, which builds it again when the game loads another map.
#pragma once
#include "game/sim/level.h"
#include "engine/mesh.h"

// (0.7) The pieces of the escort of the task "scorta" (LevelMeshes::escort).
enum { ESC_BODY = 0, ESC_WHEEL, ESC_LOAD, ESC_COUNT };

struct LevelMeshes {
  int nchunks;
  Mesh chunk[LV_MAX_CHUNKS];           // ground, walls, fixed obstacles, nearby scenery (blocks of 8x8 cells)
  int nscenery;
  Mesh scenery[LV_MAX_SCENERY];        // distant scenery: first the large shapes, from scenery_ground the ground beyond the border
  int scenery_ground;                  // (0.5.6) with low details only the ground is drawn
  Mesh dyn[DM_COUNT];                  // bush, tall grass, crate, crate with the talisman, trampoline; (0.6) target, its signs, rubble
  Mesh gate_leaf[LV_MAX_GATES][2];     // closed leaves of each gate, with the hinge at the origin
  // (0.7) The escort of the task "scorta" as the style wants it (ESC_*, Style::escort in level_look.h):
  // body, one wheel, its load; with no triangles (nt == 0) the Earth's cart of models.h.
  Mesh escort[ESC_COUNT];
};

// Builds the geometry of map L in out (freeing first what was there).
void level_build_mesh(const Level& L, LevelMeshes* out);
void level_meshes_free(LevelMeshes* m);

// (0.9) The air and the ground that burns of a style (Venus; the styles of the other planets leave it {}): the
// sky (sky_top, sky_bot; 0: the blue one of the game), a veil over the world (0xAARRGGBB, alpha 0: none: the
// dense, warm and yellow air of Venus; the marks on the ground stay clear over it), the colours of the lava, of
// its glow, of the acid and of the crust with its cracks (0: the common ones, level_mesh.cpp and game_draw.cpp);
// dark_shadows: the shadows are dark basalt, not in the tone of the ground (on the dark basalt of Venus the warm
// "sand" tone came out lighter than the ground, and the green one of the grass came out green).
// (0.10) Mercury: the colour of the shade of the sun on the ground (shade, and its softer edge shade_soft), of the cells in
// perpetual shade 'n' (night: 0, a darker and bluer floor) and of the sky in the flare of the sun (sun_sky: the black sky
// whitens towards it and the hard light comes from the sun); 0: the colours of style_shade, style_shade_soft and
// style_sun_sky (a hand-made map with the sun on a style of another planet).
// (0.11) Jupiter: the three colours of the sea of clouds in stripes under the islands (sea0, sea1, sea2: drawn at the bottom of
// the void 'O' of the styles whose holes are the clouds, MapStyleDef::pit_clouds), the colour of the auroras in the sky of the
// pole (aurora: 0 none; the landscape of the style draws them) and of the lee of a gust on the ground (lee: 0, style_lee: a
// darker, colder floor); 0: the colours of style_sea and style_lee (a hand-made map with "raffica:" on a style of another
// planet).
struct StyleAir {
  uint32_t sky_top, sky_bot, veil;
  uint32_t lava, lava_glow, acid, crust, crack;
  uint8_t dark_shadows;      // 1: dark basalt; (0.13) 2: cold blue-grey, for the snow of Uranus
  uint32_t shade, shade_soft, night, sun_sky;
  uint32_t sea0, sea1, sea2, aurora, lee;
  uint32_t ice = 0;          // (0.13) the slick ice of Uranus
  uint32_t flow = 0;         // (0.14) the sea currents of Neptune
};
// (0.7) What the rest of the view reads from a map style (the styles: level_look.h, worlds/*_styles.cpp).
struct StyleInfo {
  int music;               // MusicId played on the maps of the style
  float target_mark_top;   // height of the glow over a target of the task "abbatti" (game_draw.cpp)
  const char* targets_text;   // HUD line of those targets, "... %d/%d", untranslated (N_): pass it to tr()
  const char* escort_text;    // (0.7) HUD label of the escort of the task "scorta" ("CARRO", "ROVER"), N_: pass it to tr()
  StyleAir air;               // (0.9) the sky, the veil, the colours of the ground that burns
};
// (0.9) The drawn surface of the lava and of the acid: a little below the ground (the rules have it level with it).
const float HOT_SURFACE_Y = -0.07f;
// (0.9) How many quarter turns the cracks of the crust of cell (cx, cz) are turned (the dark ones of the ground and
// the glowing ones of Models::crust_glow: xf_rot_y(-D_HALF_PI * turns)).
int crust_turn(int cx, int cz);
// (0.9) The colours of the ground that burns for a style (those of its StyleAir, or the common ones where 0).
uint32_t style_lava(int style);
uint32_t style_lava_glow(int style);
uint32_t style_acid(int style);
uint32_t style_crust(int style);
uint32_t style_crack(int style);
uint32_t style_flow(int style);    // (0.14) the colour of the sea currents '>' '<' 'u' 'd' (sea blue where 0)
uint32_t style_ice(int style);     // (0.13) the colour of the slick ice 'i' (pale blue-green where 0)
uint32_t style_night(int style);   // (0.10) the colour of the cells in perpetual shade 'n' (a darker, bluer floor where 0)
// (0.10) The colours of the sun (those of StyleAir, or, where 0, dark blue from the floor and Mercury's white sky): the sun
// is drawn on a map of any style that has it (a hand-made map with "sole:").
uint32_t style_shade(int style);
uint32_t style_shade_soft(int style);
uint32_t style_sun_sky(int style);
// (0.11) Jupiter: the colour k (0, 1, 2) of the stripes of the sea of clouds (cream, ochre, rust where 0), of the lee of a gust
// on the ground (a darker, colder floor where 0, so that a map with "raffica:" on a style of another planet shows it too).
uint32_t style_sea(int style, int k);
uint32_t style_lee(int style);
const StyleInfo& level_style_info(int style);   // out of range: the first style

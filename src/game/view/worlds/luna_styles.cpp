// (0.7) The look of the maps of the Moon: the styles Mare della Tranquillita', Crateri, Lato nascosto
// and the worm's den (Tana), with the palette, the parameters and the hooks of level_look.h.
// Registered in worlds/styles.cpp.
//
// PLACEHOLDER (slice L3, see docs/pianeti/luna.md): four grey palettes, an alien antenna for the
// task "abbatti" and a small rover for "scorta"; every other hook is the common default (the dens 'V'
// too: a dark hole with its rim). L3 replaces this file (craters, rocks, gates, landscapes, its own
// dens and rover) keeping the four rows and their order.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// PLACEHOLDER: alien antenna (target of "abbatti"): a pole on a round base, a dish turned up and a
// glowing tip; the signs (DM_TARGET_GLOW0..2) are the rings of the pole and the tip.
void antenna_target(MeshBuilder* mb, const Style& S, int d) {
  const uint32_t metal = S.target_stone, dark = lighten(metal, -0.3f);
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.42f, 0.36f, 0.18f, 10, dark);
    pipe(mb, v3(0, 0.18f, 0), v3(0, 1.9f, 0), 0.09f, 0.06f, 8, metal);
    dome(mb, v3(0, 1.75f, 0), 0.48f, 0.2f, 0.48f, 10, 2, lighten(metal, 0.15f));
    outline(mb, p, 0.04f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) mb_cylinder(mb, v3(0, 0.55f + 0.35f * (float)k, 0), 0.105f, 0.105f, 0.07f, 8, col);
  mb_ellipsoid(mb, v3(0, 2.05f, 0), v3(0.14f, 0.14f, 0.14f), 6, 3, col);
  unlit(mb, false);
}

// PLACEHOLDER: the rover of "scorta": a white body with a solar panel, four big wheels and a dish
// (its load) in place of the Earth's cart.
void rover(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.4f, 0.22f, -0.55f), v3(0.4f, 0.5f, 0.55f), 0.05f, 0xE8EAEE);
      mb_bevel_box(mb, v3(-0.46f, 0.5f, -0.4f), v3(0.46f, 0.54f, 0.3f), 0.01f, 0x2C4A8C);   // solar panel
      outline(mb, p, 0.035f, S.outline);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      const Xform r = xf_rot_z(D_HALF_PI);
      const Part w = part(mb);
      mb_cylinder(mb, v3(0, -0.06f, 0), 0.22f, 0.22f, 0.12f, 10, 0x3A3D44);
      place_xf(mb, w, r);
      outline(mb, p, 0.025f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      pipe(mb, v3(0, 0, 0), v3(0, 0.45f, 0), 0.04f, 0.03f, 6, 0x9AA0AA);
      dome(mb, v3(0, 0.4f, 0), 0.3f, 0.12f, 0.3f, 10, 2, 0xF2F4F8);
      outline(mb, p, 0.03f, S.outline);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_TRANQUILLITA, LOOK_CRATERI, LOOK_LATO_NASCOSTO, LOOK_TANA;

// The palette rows follow the order of Style (level_look.h): ground, water (the bottom of the
// crevasses), walls, platforms, objects, gates; then the parameters and the hooks.
#define LUNA_COMMON_ROWS                                                                                              \
  0xE4F0F0, 0x6E6A66,                                                                                                 \
  0x8A8680, 0xB2AEA6, 0x5C5954, 0x6FD8C0, 0x4A4E57, 0xC8C4BC, 0x4A4743, 0.12f,                                        \
  0x8E8A84, 0xB4B0A8, 0xC8C4BC, 0.10f,                                                                                \
  0x6A6660, 0x4A4743, 0x7FE0C8, 0x5CC4AE, 0x1F3D36,                                                                   \
  0x8C8882, 0x6A6660, 0x3A3734,                                                                                       \
  0x9A968E, 0xB8B4AC,                                                                                                 \
  0x9A968E, 0xB8B4AC,                                                                                                 \
  0xD0CCC4, 0x6FD8C0, 0xE8C04A,                                                                                       \
  0xC8CCD4, 0x6A6E78, 0x4A4E57,                                                                                       \
  0x24222A,                                                                                                           \
  6.0f, 4, false, false, false, 0.0f, 0xB8B4AC, 0x6A6E78, false,                                                      \
  0.0f, 0x8E8A84, 0x7FA89A, 0x93BCAE, 0x1F3530, 0, 0x6A6E78, 0xD8DCE4, 0x8C929C, 0x6FD8C0, 0x9AF5D8,                  \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,                                                                     \
  NULL, NULL, NULL, NULL, NULL, NULL,                                                                                 \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, antenna_target,                                                           \
  NULL, rover

const Style LOOK_TRANQUILLITA = {
  { MUS_TRANQUILLITA, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER") },
  // PLACEHOLDER: light regolith of the plains of the Mare della Tranquillita'.
  0xB4B1AA, 0xC8C4BC, 0x8E8A84, 0x7C7872, 0x2A2A38, 0x16161E, 0xA6A39C, 0x9A968F, 0xBAB6AE, 0.05f, 0.06f,
  LUNA_COMMON_ROWS,
};

const Style LOOK_CRATERI = {
  { MUS_CRATERI, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER") },
  // PLACEHOLDER: warmer grey regolith, more contrast between the patches.
  0xA89F92, 0xC2B9AC, 0x887F74, 0x766E64, 0x2A2A38, 0x16161E, 0x9C9488, 0x8E867B, 0xB2AA9E, 0.08f, 0.08f,
  LUNA_COMMON_ROWS,
};

const Style LOOK_LATO_NASCOSTO = {
  { MUS_LATO_NASCOSTO, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER") },
  // PLACEHOLDER: dark basalt of the far side.
  0x6E6C72, 0x868490, 0x5A5860, 0x4E4C54, 0x1E1E28, 0x101016, 0x64626A, 0x5A5860, 0x7A7884, 0.05f, 0.06f,
  LUNA_COMMON_ROWS,
};

const Style LOOK_TANA = {
  { MUS_TANA, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER") },
  // PLACEHOLDER: the floor of a big crater, the worm's den.
  0x9A958C, 0xB0AA9F, 0x7E796F, 0x6C675E, 0x2A2A38, 0x16161E, 0x8E897F, 0x827D73, 0xA8A398, 0.07f, 0.07f,
  LUNA_COMMON_ROWS,
};

#undef LUNA_COMMON_ROWS

}  // namespace mapstyle

// (0.10) The look of the maps of Mercury: the styles Le Rupi (the long cliffs of Mercury, the scarps), Il Terminatore
// (the line between the day and the night: half of the map in the perpetual shade 'n'), Le Cavita' (the hollows, the
// bright pits of Mercury) and the basin of Caloris (the arena of the winged messenger, with its four spires), with the
// palette, the parameters and the hooks of level_look.h, and the air of Mercury (StyleAir: the black sky that whitens in
// the flare of the sun, the dark blue shade on the ground, the bluer floor of the perpetual shade). Registered in
// worlds/styles.cpp.
//
// PLACEHOLDER (slice M3, see docs/pianeti/mercurio.md): four simple palettes of grey rock under a black sky; a coil for
// the task "abbatti" and a drill on wheels for "scorta"; dark cracks for the pits 'O'; every other hook is the common
// default. M3 replaces this file (scarps, craters, spires, rocks, gates, landscapes with the huge white sun, its own coil
// and drill) keeping the four rows and their order.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// PLACEHOLDER: the coil (target of "abbatti"): a dark iron pole wound with copper, a ball on top; the signs
// (DM_TARGET_GLOW0..2) are three rings of light along it.
void coil_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.5f, 0.42f, 0.25f, 10, S.target_stone);
    mb_cylinder(mb, v3(0, 0.25f, 0), 0.18f, 0.18f, 1.4f, 8, 0x4A4E56);
    for (int k = 0; k < 5; ++k) mb_cylinder(mb, v3(0, 0.4f + 0.22f * (float)k, 0), 0.3f, 0.3f, 0.12f, 10, S.target_band);
    mb_ellipsoid(mb, v3(0, 1.8f, 0), v3(0.26f, 0.26f, 0.26f), 8, 5, 0xC8D0DC);
    outline(mb, p, 0.04f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) mb_ring(mb, v3(0, 0.52f + 0.44f * (float)k, 0), 0.31f, 0.36f, 10, col);
  unlit(mb, false);
}

// PLACEHOLDER: the drill of "scorta": a cart of grey metal (its body), four wheels, the drill bit standing on it (its
// load).
void drill(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.4f, 0.22f, -0.5f), v3(0.4f, 0.5f, 0.5f), 0.05f, 0x8A9098);
      mb_bevel_box(mb, v3(-0.42f, 0.46f, -0.52f), v3(0.42f, 0.52f, 0.52f), 0.02f, 0xE8B83A);   // its yellow band
      outline(mb, p, 0.03f, S.outline);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0, 0.38f, 0.51f), v3(0.07f, 0.07f, 0.03f), 5, 3, 0x7CF29A);        // its light
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.07f, 0.22f, 0.22f), 8, 4, 0x3A3E44);
      mb_bevel_box(mb, v3(-0.075f, -0.03f, -0.18f), v3(0.075f, 0.03f, 0.18f), 0.0f, 0x6A7078);   // a spoke: it turns
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_cylinder(mb, v3(0, 0, 0), 0.24f, 0.24f, 0.3f, 10, 0x5C6068);                       // the motor
      mb_cylinder(mb, v3(0, 0.3f, 0), 0.2f, 0.02f, 0.9f, 10, 0xC8D0DC);                      // the bit
      for (int k = 0; k < 3; ++k) mb_cylinder(mb, v3(0, 0.38f + 0.25f * (float)k, 0), 0.19f - 0.05f * (float)k, 0.15f - 0.05f * (float)k, 0.08f, 10, 0x8A9098);
      outline(mb, p, 0.03f, S.outline);
      break;
    }
  }
}

// PLACEHOLDER: a crack in the rock (the pits 'O'): from the black bottom (a wide strip, so that the deep ground of the
// common code, the water of the cenotes, never shows) dark walls closing in going down, the grey lip at the top.
void crack_pit(Profile* p, const Style& S, float yh) {
  const float yb = PIT_WATER_Y + 0.08f;
  pf_pt(p, 2.7f, yb);
  pf_seg(p, 0.66f, yb, 0x08080C, true);
  pf_seg(p, 0.46f, -1.6f, 0x16171C, true);
  pf_seg(p, 0.3f, -1.05f, 0x2A2C32, true);
  pf_seg(p, 0.13f, -0.45f, 0x3E4048);
  pf_seg(p, 0.03f, -0.06f, S.bank);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_RUPI, LOOK_TERMINATORE, LOOK_CAVITA, LOOK_CALORIS;

// The palette rows follow the order of Style (level_look.h): ground (9 colours and 2 variations), foam and bank,
// walls, platforms, objects, gates, outline; then the parameters and the hooks, the same for the four styles.
#define MERCURIO_COMMON_ROWS                                                                                          \
  0xD8DCE2, 0x4A4C52,                                                                                                 \
  0x6E6A66, 0x8A8680, 0x4A4744, 0x7A7672, 0x565350, 0x9A968E, 0x2E2C2A, 0.18f,                                        \
  0x6A6662, 0x86827C, 0x9A968E, 0.12f,                                                                                \
  0x4A4642, 0x302E2C, 0x8A8680, 0x6E6A66, 0x3A3836,                                                                   \
  0x76726C, 0x52504C, 0x242220,                                                                                       \
  0x6A6662, 0x86827C,                                                                                                 \
  0x6A6662, 0x86827C,                                                                                                 \
  0xC8C4BC, 0xE0DCD4, 0xB8B4AC,                                                                                       \
  0x8A9098, 0x4A4E56, 0xA8AEB6,                                                                                       \
  0x1A1A1E,                                                                                                           \
  6.0f, 4, false, false, false, 0.0f, 0x86827C, 0x4A4642, false,                                                      \
  0.0f, 0, 0x7A766E, 0x9A968E, 0x2A2826, 0, 0x6A6662, 0xE0DCD4, 0x5C6068, 0xC87A3A, 0x1A1A1E,                         \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,                                                                     \
  NULL, NULL, crack_pit, NULL, NULL, NULL,                                                                            \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, coil_target,                                                              \
  NULL, drill

// The air of Mercury (StyleAir): the black sky (not 0: that is the blue one) that whitens in the flare, no veil, the
// common colours of what burns, the dark blue shade of the sun with its softer edge, the bluer floor of the perpetual
// shade (0: style_night).
#define MERCURIO_AIR(SHADE, SOFT, NIGHT) { 0x05060A, 0x14161C, 0, 0, 0, 0, 0, 0, true, SHADE, SOFT, NIGHT, 0xF4F2EA }

const Style LOOK_RUPI = {
  { MUS_RUPI, 2.4f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x1E2A44, 0x3A4458, 0) },
  // PLACEHOLDER: the grey rock of the scarps, a little warm.
  0x8A8680, 0x9A968E, 0x7E7A74, 0x6E6A66, 0x3A3836, 0x2A2826, 0x827E78, 0x787470, 0xA8A49C, 0.06f, 0.07f,
  MERCURIO_COMMON_ROWS,
};

const Style LOOK_TERMINATORE = {
  { MUS_TERMINATORE, 2.4f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x1A2440, 0x343E54, 0x2A3248) },
  // PLACEHOLDER: the darker rock of the line between the day and the night.
  0x76726E, 0x86827C, 0x6A6662, 0x5E5A56, 0x3A3836, 0x2A2826, 0x706C68, 0x66625E, 0x96928A, 0.06f, 0.07f,
  MERCURIO_COMMON_ROWS,
};

const Style LOOK_CAVITA = {
  { MUS_CAVITA, 2.4f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x1E2A44, 0x3A4458, 0) },
  // PLACEHOLDER: the light rock of the hollows, bluish.
  0x9A9CA2, 0xAAACB2, 0x8E9096, 0x7E8086, 0x3A3836, 0x2A2826, 0x929498, 0x888A90, 0xB8BAC0, 0.06f, 0.07f,
  MERCURIO_COMMON_ROWS,
};

const Style LOOK_CALORIS = {
  { MUS_CALORIS, 2.4f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x1E2A44, 0x3A4458, 0) },
  // PLACEHOLDER: the warm brown-grey floor of the basin of Caloris.
  0x8E8278, 0x9E9288, 0x82766C, 0x72685E, 0x3A3836, 0x2A2826, 0x867A70, 0x7C7066, 0xAC9E92, 0.06f, 0.07f,
  MERCURIO_COMMON_ROWS,
};

#undef MERCURIO_AIR
#undef MERCURIO_COMMON_ROWS

}  // namespace mapstyle

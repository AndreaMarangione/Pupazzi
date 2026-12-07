// (0.9) The look of the maps of Venus: the styles Le Cupole (the pancake domes of lava), Baltis Vallis (the
// longest channel of lava of the solar system), Maxwell Montes (the highest mountains of Venus, with the "metal
// snow" on their tops) and the caldera of Maat Mons (Maat, the arena of the lava dragon), with the palette, the
// parameters and the hooks of level_look.h, and the air of Venus (StyleAir: the yellow sky, the dense warm veil,
// the colours of the lava, of the acid and of the crust). Registered in worlds/styles.cpp.
//
// PLACEHOLDER (slice V3, see docs/pianeti/venere.md): four simple palettes of dark basalt under a yellow sky; a
// chimney of sulfur for the task "abbatti" and a probe balloon with its gondola for "scorta"; dry chasms of ash for
// the pits 'O'; every other hook is the common default. V3 replaces this file (domes, channels, mountains, rocks,
// gates, landscapes, its own chimney and balloon) keeping the four rows and their order.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// PLACEHOLDER: the chimney of sulfur (target of "abbatti"): a cone of dark rock crusted with yellow sulfur at its
// mouth; the signs (DM_TARGET_GLOW0..2) are three vents glowing on its sides.
void chimney_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.62f, 0.32f, 1.6f, 10, S.target_stone);
    mb_cylinder(mb, v3(0, 1.55f, 0), 0.36f, 0.44f, 0.22f, 10, S.target_band);     // the crust of sulfur at the mouth
    dome(mb, v3(0, 0, 0), 0.8f, 0.35f, 0.8f, 10, 2, S.target_stone);
    outline(mb, p, 0.04f, TARGET_INK);
    unlit(mb, true);
    mb_disc(mb, v3(0, 1.78f, 0), 0.28f, 8, 0x2A1A0A);
    unlit(mb, false);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.3f, y = 0.5f + 0.35f * (float)k;
    const float r = 0.6f - 0.17f * (float)k;
    mb_ellipsoid(mb, v3(d_cos(a) * r, y, d_sin(a) * r), v3(0.1f, 0.08f, 0.1f), 5, 3, col);
  }
  unlit(mb, false);
}

// PLACEHOLDER: the probe balloon of "scorta": the gondola (its body), four little propellers in place of the wheels
// (they turn with the way covered), the white balloon above it (its load).
void balloon(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.36f, 0.3f, -0.42f), v3(0.36f, 0.6f, 0.42f), 0.05f, 0xD8D4CC);   // the gondola
      mb_bevel_box(mb, v3(-0.4f, 0.26f, -0.46f), v3(0.4f, 0.32f, 0.46f), 0.02f, 0xC08A3A);   // its gold foil bottom
      for (int k = 0; k < 4; ++k) {                                       // the ropes up to the balloon
        const float x = (k & 1) ? 0.3f : -0.3f, z = (k & 2) ? 0.36f : -0.36f;
        pipe(mb, v3(x, 0.6f, z), v3(x * 0.5f, 1.05f, z * 0.5f), 0.015f, 0.015f, 3, 0x5A524A);
      }
      outline(mb, p, 0.03f, S.outline);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0, 0.48f, 0.43f), v3(0.07f, 0.07f, 0.03f), 5, 3, 0x7CF29A);      // its light
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.03f, -0.2f, -0.03f), v3(0.03f, 0.2f, 0.03f), 0.0f, 0x4A4642);   // two blades: they turn
      mb_bevel_box(mb, v3(-0.03f, -0.03f, -0.2f), v3(0.03f, 0.03f, 0.2f), 0.0f, 0x4A4642);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.05f, 0.05f, 0.05f), 5, 3, 0xC08A3A);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0.95f, 0), v3(0.62f, 0.72f, 0.62f), 10, 6, 0xF2EEE6);        // the balloon
      mb_ellipsoid(mb, v3(0, 0.95f, 0), v3(0.64f, 0.08f, 0.64f), 10, 2, 0xE8742A);        // its band
      outline(mb, p, 0.035f, S.outline);
      break;
    }
  }
}

// PLACEHOLDER: a dry chasm of ash (the pits 'O'): dark walls of basalt down to the dark bottom.
void chasm_pit(Profile* p, const Style& S, float yh) {
  pf_pt(p, 0.0f, PIT_WATER_Y - 0.12f);
  pf_seg(p, 0.0f, -1.6f, 0x1A1210, true);
  pf_seg(p, 0.0f, -0.7f, 0x2E2420, true);
  pf_seg(p, 0.0f, -0.12f, 0x4A3A32);
  pf_seg(p, 0.0f, yh, S.bank);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_CUPOLE, LOOK_VALLIS, LOOK_MAXWELL, LOOK_MAAT;

// The palette rows follow the order of Style (level_look.h): ground (9 colours and 2 variations), foam and bank,
// walls, platforms, objects, gates, outline; then the parameters and the hooks, the same for the four styles.
#define VENERE_COMMON_ROWS                                                                                            \
  0xF0D8A0, 0x3A2C26,                                                                                                 \
  0x5A4A42, 0x7A685A, 0x3A2E2A, 0x6A564A, 0x4A3A34, 0x8A7664, 0x2A201C, 0.18f,                                        \
  0x5E4E44, 0x7E6C5C, 0x8E7A66, 0.12f,                                                                                \
  0x4A3E36, 0x2E2620, 0xC8A84A, 0xA8902E, 0x3A3018,                                                                   \
  0x6A5A50, 0x4A3E38, 0x221A16,                                                                                       \
  0x5E4E44, 0x7A6858,                                                                                                 \
  0x5E4E44, 0x7A6858,                                                                                                 \
  0xE0C890, 0xF2E0B0, 0xE8C04A,                                                                                       \
  0x8A8078, 0x4A4642, 0x9A9690,                                                                                       \
  0x1E1410,                                                                                                           \
  6.0f, 4, false, false, false, 0.0f, 0x7A6858, 0x4A3E36, false,                                                      \
  0.0f, 0, 0x8A7A3A, 0xA89648, 0x2A2410, 0, 0x6A5A50, 0xE8DCC0, 0x4A3A32, 0xE8D04A, 0x1A120C,                         \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,                                                                     \
  NULL, NULL, chasm_pit, NULL, NULL, NULL,                                                                            \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, chimney_target,                                                           \
  NULL, balloon

// The air of Venus (StyleAir): the sky, the veil, the lava, its glow, the acid, the crust and its cracks.
#define VENERE_AIR(SKY_TOP, SKY_BOT, VEIL) { SKY_TOP, SKY_BOT, VEIL, 0xFF6A1A, 0xFFC04A, 0x7CC83A, 0x3E302A, 0x1A1210 }

const Style LOOK_CUPOLE = {
  { MUS_CUPOLE, 2.0f, N_("CAMINI %d/%d"), N_("PALLONE"), VENERE_AIR(0xD8962E, 0xF4D67A, 0x30F0C860) },
  // PLACEHOLDER: the dark basalt plain of the domes, a little ochre.
  0x7A6652, 0x8C7860, 0x6E5C4A, 0x5E4E40, 0x3A2A20, 0x2A1E16, 0x726050, 0x685646, 0x9A8670, 0.06f, 0.07f,
  VENERE_COMMON_ROWS,
};

const Style LOOK_VALLIS = {
  { MUS_VALLIS, 2.0f, N_("CAMINI %d/%d"), N_("PALLONE"), VENERE_AIR(0xD0802A, 0xF0C86A, 0x34F0B850) },
  // PLACEHOLDER: the darker, redder rock along the channel of lava.
  0x6E5448, 0x806452, 0x624A40, 0x544038, 0x3A2A20, 0x2A1E16, 0x684E44, 0x5E463C, 0x8E7260, 0.07f, 0.07f,
  VENERE_COMMON_ROWS,
};

const Style LOOK_MAXWELL = {
  { MUS_MAXWELL, 2.0f, N_("CAMINI %d/%d"), N_("PALLONE"), VENERE_AIR(0xDCA040, 0xF6DE90, 0x2CF2D070) },
  // PLACEHOLDER: the light rock of the mountains.
  0x9A8C7C, 0xAC9E8A, 0x8C7E6E, 0x7C6E60, 0x3A2A20, 0x2A1E16, 0x928474, 0x887A6A, 0xBCAE98, 0.06f, 0.07f,
  VENERE_COMMON_ROWS,
};

const Style LOOK_MAAT = {
  { MUS_MAAT, 2.0f, N_("CAMINI %d/%d"), N_("PALLONE"), VENERE_AIR(0xC8702A, 0xEEB65A, 0x38F0A040) },
  // PLACEHOLDER: the dark basalt of the caldera of Maat Mons.
  0x5A4840, 0x6A564A, 0x4E3E38, 0x46383A, 0x3A2A20, 0x2A1E16, 0x56443C, 0x4C3C34, 0x7A6656, 0.06f, 0.07f,
  VENERE_COMMON_ROWS,
};

#undef VENERE_AIR
#undef VENERE_COMMON_ROWS

}  // namespace mapstyle

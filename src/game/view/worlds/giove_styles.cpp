// (0.11) The look of the maps of Jupiter: the styles Le Fasce (the belts: islands of ochre rock over the clouds in stripes),
// Le Aurore (the pole: a dark sky with the auroras), L'Ovale Bianco (the white oval storm) and the arena of the Great Red Spot,
// with the palette, the parameters and the hooks of level_look.h, and the air of Jupiter (StyleAir: the sky, the three colours
// of the sea of clouds in stripes under the islands, the auroras, the lee of the gusts on the ground). Registered in
// worlds/styles.cpp.
//
// PLACEHOLDER (slice G3, see docs/pianeti/giove.md): four simple palettes; a nest of the jellyfish for the task "abbatti" and a
// probe on wheels for "scorta"; the edge of the islands going down into the clouds for the pits 'O'; the auroras of the pole as
// a few curtains of light far to the north; every other hook is the common default. G3 replaces this file keeping the four rows
// and their order.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// PLACEHOLDER: the nest of the jellyfish (target of "abbatti"): a bowl of woven grey cloud on a stalk of rock, an egg of light in
// it; the signs (DM_TARGET_GLOW0..2) are three rings of light round the bowl.
void nest_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.45f, 0.3f, 0.6f, 9, S.target_stone);
    mb_cylinder(mb, v3(0, 0.6f, 0), 0.3f, 0.6f, 0.7f, 10, S.target_band);
    mb_ellipsoid(mb, v3(0, 1.35f, 0), v3(0.3f, 0.36f, 0.3f), 8, 5, 0xE8DCF8);
    outline(mb, p, 0.04f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) mb_ring(mb, v3(0, 0.75f + 0.25f * (float)k, 0), 0.55f + 0.05f * (float)k, 0.62f + 0.05f * (float)k, 10, col);
  unlit(mb, false);
}

// PLACEHOLDER: the probe of "scorta": a body of white metal with an orange band (its body), four wheels, the dish of its antenna
// standing on it (its load).
void probe(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.42f, 0.22f, -0.5f), v3(0.42f, 0.55f, 0.5f), 0.06f, 0xE8E8EC);
      mb_bevel_box(mb, v3(-0.44f, 0.5f, -0.52f), v3(0.44f, 0.56f, 0.52f), 0.02f, 0xF07A2A);
      outline(mb, p, 0.03f, S.outline);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.07f, 0.22f, 0.22f), 8, 4, 0x3A3E4A);
      mb_bevel_box(mb, v3(-0.075f, -0.03f, -0.18f), v3(0.075f, 0.03f, 0.18f), 0.0f, 0x8A909A);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_cylinder(mb, v3(0, 0, 0), 0.05f, 0.05f, 0.5f, 6, 0x8A909A);
      mb_cylinder(mb, v3(0, 0.5f, 0), 0.08f, 0.36f, 0.18f, 10, 0xF2F2F6);
      outline(mb, p, 0.03f, S.outline);
      break;
    }
  }
}

// PLACEHOLDER: the edge of an island over the void of the clouds: its rock goes down and back under the island, darker, into
// the sea of clouds at the bottom (TK_PIT: the stripes of style_sea).
void cloud_pit(Profile* p, const Style& S, float yh) {
  pf_pt(p, -0.35f, PIT_WATER_Y - 0.12f);
  pf_seg(p, -0.25f, -1.6f, mix(S.bank, 0x1A1424, 0.55f));
  pf_seg(p, 0.0f, -0.5f, mix(S.bank, 0x1A1424, 0.25f));
  pf_seg(p, 0.0f, yh, S.bank);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// PLACEHOLDER: the auroras of the pole: curtains of light far to the north, green and blue (StyleAir::aurora).
void aurora_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const uint32_t c0 = S.info.air.aurora ? S.info.air.aurora : 0x5CF0A0, c1 = 0x4AA8F0;
  for (int k = 0; k < 10; ++k) {
    const float x = cx - hx - 6.0f + (2.0f * hx + 12.0f) * ((float)k + 0.5f) / 10.0f, z = cz - hz - 16.0f - 4.0f * hf(k, 0, 77);
    if (!shown(x, z, 8.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    const float w = 3.2f, y0 = 5.0f + 3.0f * hf(k, 1, 77), y1 = y0 + 7.0f + 3.0f * hf(k, 2, 77);
    quad_f(mb, v3(x - w, y0, z), v3(x + w, y0, z + 1.5f), v3(x + w, y1, z + 1.5f), v3(x - w, y1, z), v3(0, 0, 1), (k & 1) ? c1 : c0);
    unlit(mb, false);
  }
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_FASCE, LOOK_AURORE, LOOK_OVALE, LOOK_MACCHIA;

// The air of Jupiter (StyleAir): its sky, no veil, the common colours of what burns, the shadows in the tone of the ground, the
// sea of clouds in stripes, the auroras (0 none), the lee of the gusts on the ground (0: style_lee).
#define GIOVE_AIR(SKY_TOP, SKY_BOT, SEA0, SEA1, SEA2, AURORA) \
  { SKY_TOP, SKY_BOT, 0, 0, 0, 0, 0, 0, false, 0, 0, 0, 0, SEA0, SEA1, SEA2, AURORA, 0 }

// The rows after the ground follow the order of Style (level_look.h): foam and bank (the edge of the islands), walls (the crags
// of storm rock), platforms, objects (trunk and leaves: none on Jupiter; the rocks: the shelters from the gusts), gates, the
// outline; then the parameters and the hooks, the same for the four styles.
#define GIOVE_COMMON_ROWS                                                                                              \
  0xF4EEE2, 0x7A6A5C,                                                                                                  \
  0x6E6474, 0x8A8092, 0x4A4352, 0x7A7082, 0x5E5668, 0x968CA0, 0x2E2834, 0.3f,                                          \
  0x7A6E66, 0x9A8E84, 0x5E544C, 0.2f,                                                                                  \
  0x6A5A4A, 0x4A3E34, 0xC8D8E8, 0xA8BCD8, 0x2A2E3A,                                                                    \
  0x7E7484, 0x5A5262, 0x2A2632,                                                                                        \
  0x8A8090, 0xA49AAC,                                                                                                  \
  0x7E7484, 0x9A90A2,                                                                                                  \
  0xE8E2D6, 0xD9A440, 0x3C6EC8,                                                                                        \
  0x8A909A, 0x4A4E56, 0xC8D0DC,                                                                                        \
  0x1C1A22,                                                                                                            \
  7.0f, 4, false, false, false, 0.0f, 0x7E7484, 0x4A4744, false,                                                       \
  0.0f, 0, 0xC8C0D8, 0xA8A0B8, 0x2A2632, 0, 0x4A4E56, 0xC8D0DC, 0x5A5262, 0xB8ACC8, 0x3A3442,                          \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,                                                                      \
  NULL, NULL, cloud_pit, NULL, NULL

const Style LOOK_FASCE = {
  { MUS_FASCE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(0xD89A6A, 0xF6E2C0, 0xF2E2C4, 0xD8A866, 0xB8643A, 0) },
  // PLACEHOLDER: islands of pale ochre rock over the belts.
  0xC8B496, 0xD6C4A6, 0xB8A486, 0xA89478, 0x2A2C32, 0x1A1B20, 0xBCA88C, 0xB09C80, 0xDCCCB0, 0.06f, 0.06f,
  GIOVE_COMMON_ROWS, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, nest_target,
  NULL, probe,
};

const Style LOOK_AURORE = {
  { MUS_AURORE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(0x060A1A, 0x1A3448, 0xC8D8E8, 0x8AA8C8, 0x4A6A9A, 0x5CF0A0) },
  // PLACEHOLDER: islands of blue-grey rock with frost under the dark sky of the pole.
  0xA8B4C4, 0xB8C4D2, 0x96A2B4, 0x8892A4, 0x2A2C32, 0x1A1B20, 0x9CA8B8, 0x929EB0, 0xC4CEDC, 0.06f, 0.06f,
  GIOVE_COMMON_ROWS, aurora_far,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, nest_target,
  NULL, probe,
};

const Style LOOK_OVALE = {
  { MUS_OVALE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(0x8AA4C8, 0xE8EEF6, 0xF8F6F2, 0xE8DCC8, 0xC8A880, 0) },
  // PLACEHOLDER: islands of light grey rock by the white storm.
  0xD2D0CC, 0xDEDCD8, 0xC4C2BE, 0xB4B2AE, 0x2A2C32, 0x1A1B20, 0xC8C6C2, 0xBEBCB8, 0xE6E4E0, 0.05f, 0.05f,
  GIOVE_COMMON_ROWS, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, nest_target,
  NULL, probe,
};

const Style LOOK_MACCHIA = {
  { MUS_MACCHIA, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(0x4A1410, 0xC8583A, 0xB83A2A, 0xE87A3A, 0xF4D2A8, 0) },
  // PLACEHOLDER: the ring of dark rock round the hurricane red.
  0x8A6E64, 0x9A7E72, 0x7A6058, 0x6E564E, 0x2A2C32, 0x1A1B20, 0x82685E, 0x786058, 0xA48A7E, 0.06f, 0.06f,
  GIOVE_COMMON_ROWS, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, nest_target,
  NULL, probe,
};

#undef GIOVE_AIR
#undef GIOVE_COMMON_ROWS

}  // namespace mapstyle

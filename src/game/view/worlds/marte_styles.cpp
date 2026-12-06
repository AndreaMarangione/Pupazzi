// (0.8) The look of the maps of Mars: the styles Dune Rosse, Valles Marineris (canyon), Polo Nord and the
// caldera of Olympus Mons (Olimpo, the arena of Phobos and Deimos), with the palette, the parameters and the
// hooks of level_look.h. Registered in worlds/styles.cpp.
//
// PLACEHOLDER (slice M3, see docs/pianeti/marte.md): four simple palettes, red, ochre, white and dark
// basalt; a spiders' nest for the task "abbatti" and a small probe for "scorta"; every other hook is the
// common default (the ravines 'O' too: dry, their bottom in the dark red of the palette). M3 replaces
// this file (dunes, layered canyon walls, ice, rocks, gates, landscapes, its own nest and probe) keeping
// the four rows and their order.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// PLACEHOLDER: spiders' nest (target of "abbatti"): a mound of sand wrapped in white silk, with dark
// holes; the signs (DM_TARGET_GLOW0..2) are three clutches of glowing eggs on it.
void nest_target(MeshBuilder* mb, const Style& S, int d) {
  const uint32_t silk = S.target_stone, sand = S.target_band;
  if (d == DM_TARGET) {
    const Part p = part(mb);
    dome(mb, v3(0, 0, 0), 0.78f, 1.1f, 0.78f, 10, 3, sand);
    dome(mb, v3(0, 0.05f, 0), 0.62f, 1.35f, 0.62f, 10, 3, silk);
    for (int k = 0; k < 4; ++k) {
      const float a = D_HALF_PI * (float)k + 0.4f, ca = d_cos(a), sa = d_sin(a);
      pipe(mb, v3(ca * 0.95f, 0.0f, sa * 0.95f), v3(ca * 0.2f, 1.3f, sa * 0.2f), 0.025f, 0.02f, 4, silk);   // the threads
    }
    outline(mb, p, 0.04f, TARGET_INK);
    unlit(mb, true);
    for (int k = 0; k < 3; ++k) {                        // the holes the spiders come out of
      const float a = D_TWO_PI * (float)k / 3.0f + 1.0f;
      mb_ellipsoid(mb, v3(d_cos(a) * 0.52f, 0.42f, d_sin(a) * 0.52f), v3(0.13f, 0.1f, 0.13f), 6, 2, 0x1A0E0A);
    }
    unlit(mb, false);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f;
    for (int e = 0; e < 3; ++e) {
      const Vec3 egg = v3(d_cos(a) * 0.4f + 0.08f * (float)(e - 1), 0.9f + 0.05f * (float)e, d_sin(a) * 0.4f);
      mb_ellipsoid(mb, egg, v3(0.07f, 0.09f, 0.07f), 5, 3, col);
    }
  }
  unlit(mb, false);
}

// PLACEHOLDER: the probe of "scorta": a body of gold foil with a white deck, four wheels and a dish on a
// mast (its load) in place of the Earth's cart.
void probe(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.38f, 0.22f, -0.5f), v3(0.38f, 0.52f, 0.5f), 0.05f, 0xE0B040);
      mb_bevel_box(mb, v3(-0.42f, 0.52f, -0.46f), v3(0.42f, 0.57f, 0.4f), 0.01f, 0xF2F0EA);   // the deck
      outline(mb, p, 0.035f, S.outline);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      const Xform r = xf_rot_z(D_HALF_PI);
      const Part w = part(mb);
      mb_cylinder(mb, v3(0, -0.06f, 0), 0.22f, 0.22f, 0.12f, 10, 0x3A3632);
      place_xf(mb, w, r);
      outline(mb, p, 0.025f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      pipe(mb, v3(0, 0, 0), v3(0, 0.5f, 0), 0.04f, 0.03f, 6, 0x9AA0AA);
      dome(mb, v3(0, 0.45f, 0), 0.32f, 0.12f, 0.32f, 10, 2, 0xF2F4F8);
      outline(mb, p, 0.03f, S.outline);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0, 0.62f, 0), v3(0.05f, 0.05f, 0.05f), 5, 3, 0x7CF29A);   // its light
      unlit(mb, false);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_DUNE, LOOK_CANYON, LOOK_POLO, LOOK_OLIMPO;

// The palette rows follow the order of Style (level_look.h): ground, water (the bottom of the ravines),
// walls, platforms, objects, gates; then the parameters and the hooks.
#define MARTE_COMMON_ROWS                                                                                             \
  0xF0D8C8, 0x8A4A2E,                                                                                                 \
  0xA85A36, 0xC87A4E, 0x7A3E24, 0xD8A070, 0x6A3420, 0xE0B48A, 0x5A2E1C, 0.14f,                                        \
  0xAE6440, 0xCC845A, 0xE0B48A, 0.10f,                                                                                \
  0x6A4A3A, 0x4A3228, 0xB8C86A, 0x98A850, 0x3A3A1E,                                                                   \
  0x9A5234, 0x743C26, 0x3E2014,                                                                                       \
  0xB06842, 0xCC8A60,                                                                                                 \
  0xB06842, 0xCC8A60,                                                                                                 \
  0xE0C8A8, 0xF2E4D0, 0xE8C04A,                                                                                       \
  0xD8D4CE, 0x6A6E78, 0x4A4E57,                                                                                       \
  0x2A1610,                                                                                                           \
  6.0f, 4, false, false, false, 0.0f, 0xCC8A60, 0x6A6E78, false,                                                      \
  0.0f, 0xA85A36, 0xB07850, 0xC08A60, 0x4A2A1A, 0, 0x6A6E78, 0xD8DCE4, 0xF0E8DC, 0xB8703E, 0xFFB46A,                  \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,                                                                     \
  NULL, NULL, NULL, NULL, NULL, NULL,                                                                                 \
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, nest_target,                                                              \
  NULL, probe

const Style LOOK_DUNE = {
  { MUS_DUNE, 2.0f, N_("NIDI %d/%d"), N_("SONDA") },
  // PLACEHOLDER: red sand of the dunes.
  0xC8693E, 0xD88A5A, 0xA8552F, 0x9A4A2A, 0x4A2418, 0x2A120C, 0xBE6238, 0xB05A34, 0xD8946A, 0.06f, 0.08f,
  MARTE_COMMON_ROWS,
};

const Style LOOK_CANYON = {
  { MUS_CANYON, 2.0f, N_("NIDI %d/%d"), N_("SONDA") },
  // PLACEHOLDER: ochre floor of the great canyon.
  0xB8763E, 0xCC9058, 0x96602F, 0x8A5228, 0x3E2414, 0x22140C, 0xAE6E3A, 0xA06232, 0xC8925E, 0.08f, 0.08f,
  MARTE_COMMON_ROWS,
};

const Style LOOK_POLO = {
  { MUS_POLO, 2.0f, N_("NIDI %d/%d"), N_("SONDA") },
  // PLACEHOLDER: ice of the north pole, pink with dust.
  0xE8E0DA, 0xD8B8A4, 0xC8A898, 0xB88870, 0x3A2A30, 0x1E161A, 0xF0EAE6, 0xE0D0C8, 0xD8C4B8, 0.05f, 0.06f,
  MARTE_COMMON_ROWS,
};

const Style LOOK_OLIMPO = {
  { MUS_OLIMPO, 2.0f, N_("NIDI %d/%d"), N_("SONDA") },
  // PLACEHOLDER: dark basalt of the caldera of Olympus Mons.
  0x7A4A3A, 0x8E5A44, 0x5E3A2E, 0x6A3E2E, 0x3A1A12, 0x1E0C08, 0x6E4234, 0x623A2E, 0x9A6A52, 0.06f, 0.07f,
  MARTE_COMMON_ROWS,
};

#undef MARTE_COMMON_ROWS

}  // namespace mapstyle

// (0.13) The look of the maps of Uranus: the styles Ariel (the brightest of its moons: broad valleys with smooth bottoms, white snow and
// pale teal ice), Titania (dirty ice, rose and grey, a great canyon), Miranda (the moon broken and put together again: steps and
// furrows, dark, under green auroras) and the arena of the yeti, La Rupe di Verona (the top of the highest cliff of the solar
// system), with their palettes, parameters and hooks (level_look.h), and their air (StyleAir: the sky, the slick ice, the three
// colours of the fog at the bottom of the gorges). Registered in worlds/styles.cpp.
//
// What says "Uranus" from the play camera: snow and dark rock under a sea-green sky, the planet on the horizon lying on its side,
// its thin rings upright. The slick ice 'i' is bright turquoise, with strokes of light all the same way (common: level_mesh.cpp).
// The rocks 'o' are dark boulders with a cap of snow; the trees 't' firs of ice, cones one over the other; the walls dark cliffs with
// a thick edge of snow and icicles hanging from it; the blocks of wall pillars of ice (the four of the arena: the yeti is dazed
// against them); the gorges 'O' go down in steps into a teal fog. The targets of "abbatti" are the dens of the bats (a mound of
// snow with a mouth of icicles, eyes in the dark); the escort of "scorta" the old probe (a great white dish, a golden disc, a
// long arm) on its sledge.
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the pieces of the escort
#include "engine/audio.h"
#include "engine/lang.h"

namespace mapstyle {
extern const Style LOOK_ARIEL, LOOK_TITANIA, LOOK_MIRANDA, LOOK_VERONA;
}

namespace {

using namespace mapstyle;

enum { K_ARIEL = 0, K_TITANIA, K_MIRANDA, K_VERONA };
int kind_of(const Style& S) { return &S == &LOOK_TITANIA ? K_TITANIA : (&S == &LOOK_MIRANDA ? K_MIRANDA : (&S == &LOOK_VERONA ? K_VERONA : K_ARIEL)); }

// What Style has no row for: the steps of the gorges (three bands), the snow on everything and its shadow, the icicles, the hole where
// the monsters come out, the far landscape (two).
struct Tone { uint32_t cliff0, cliff1, cliff2, snow, snow2, icicle, hole, far0, far1; };
const Tone TONES[4] = {
  { 0x9EC4CE, 0x5E8E9E, 0x2E5666, 0xF6FCFE, 0xCFE6EE, 0xA8E4EE, 0x244854, 0xEAF6F8, 0xC8E2E8 },   // Ariel
  { 0xC0A6B0, 0x86707E, 0x4C4050, 0xFAF2F4, 0xDCC8D0, 0xC8D8EC, 0x3A2E3C, 0xE6D8DE, 0xC6B2BC },   // Titania
  { 0x6E8C98, 0x466070, 0x22323E, 0xDCF0F0, 0x9CBCC4, 0x7FE8D0, 0x14242C, 0x5E7A86, 0x466070 },   // Miranda
  { 0x86AEC2, 0x4C7890, 0x20465C, 0xF2FAFE, 0xBCDCEA, 0x9CE4F2, 0x16303E, 0xCFE4EE, 0x9ABCCC },   // La Rupe di Verona
};
const Tone& tone(const Style& S) { return TONES[kind_of(S)]; }

// 'o': a dark boulder with a cap of snow.
void snow_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Tone& T = tone(S);
  const Vec3 at = c + v3(0.07f * hs(cx, cz, 41), 0, 0.07f * hs(cx, cz, 42));
  const float s = 1.0f + 0.12f * hs(cx, cz, 43);
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.42f * s, 0), v3(0.5f * s, 0.55f * s, 0.46f * s), 7, 3, S.rock);
  mb_ellipsoid(mb, v3(0.26f * s, 0.24f * s, 0.2f * s), v3(0.28f * s, 0.3f * s, 0.26f * s), 5, 3, S.rock_dark);
  outline(mb, p, 0.034f, S.rock_line);
  dome(mb, v3(-0.02f, 0.6f * s, -0.02f), 0.47f * s, 0.44f * s, 0.44f * s, 7, 2, T.snow);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if ((h >> 4) % 3u == 0u) dome(mb, at + v3(0.5f, 0, 0.34f), 0.2f, 0.12f, 0.17f, 6, 1, T.snow2);
}

// 't': a fir of ice: three cones one over the other, snow on every edge.
void ice_fir(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Tone& T = tone(S);
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.13f * s, 0.0f, 1.5f * s, 5, S.trunk_dark);
  const float lean = 0.04f * hs((int)h, 3, 9);
  for (int k = 0; k < 3; ++k) {
    const float y = (0.42f + 0.72f * (float)k) * s, r = (0.72f - 0.19f * (float)k) * s;
    mb_cylinder(mb, v3(lean * (float)k, y, 0), r, 0.0f, 1.04f * s, 8, (k & 1) ? S.leaf1 : S.leaf0);
  }
  if (detailed) outline(mb, p, 0.035f, S.leaf_line);
  for (int k = 0; k < 3 && detailed; ++k)
    mb_cylinder(mb, v3(lean * (float)k, (0.84f + 0.72f * (float)k) * s, 0), (0.72f - 0.19f * (float)k) * 0.64f * s, 0.0f, (k == 2 ? 0.7f : 0.66f) * s, 8, T.snow);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
}

void frost_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const Tone& T = tone(S);
  const uint32_t v = h % 9u;
  if (ccell == C_PATH) {
    if (v < 3) pebble(mb, at, 0.7f, S.rock_dark);
    return;
  }
  if (v < 3) dome(mb, at, 0.38f, 0.1f, 0.28f, 7, 1, T.snow);                       // a drift of snow
  else if (v == 3) pebble(mb, at, 0.95f, S.rock_dark);
  else if (v == 4) {                                                             // an icicle standing out of the snow
    mb_cylinder(mb, at, 0.07f, 0.01f, 0.36f, 5, T.icicle);
    mb_cylinder(mb, at + v3(0.12f, 0, 0.05f), 0.05f, 0.01f, 0.22f, 5, T.icicle);
  } else if (v == 5) {                                                           // footprints of something with claws
    unlit(mb, false);
    for (int k = 0; k < 2; ++k) mb_disc(mb, at + v3(0.16f * (float)k - 0.08f, 0.012f, 0.22f * (float)k), 0.075f, 6, lighten(S.floor, -0.14f));
  }
}

void frost_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const Tone& T = tone(S);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.026f, 0), 0.42f, 8, T.hole);
  unlit(mb, false);
  for (int k = 0; k < 7; ++k) {
    const float a = D_TWO_PI * (float)k / 7.0f + 0.3f;
    dome(mb, c + v3(0.47f * d_cos(a), -0.02f, 0.47f * d_sin(a)), 0.17f, 0.13f, 0.17f, 6, 1, (k & 1) ? T.snow : T.snow2);
  }
}

// --- the edges ------------------------------------------------------------------------------------------------------------------

// A dark cliff with bands of ice and a thick edge of snow that hangs over it.
void frost_wall(Profile* p, const Style& S, float ybot, float yh) {
  const Tone& T = tone(S);
  if (ybot < -0.5f) {
    pf_pt(p, 0.45f, ybot);
    pf_seg(p, 0.2f, -1.2f, T.cliff2);
    pf_seg(p, 0.24f, 0.0f, S.wall_dark);
  } else {
    pf_pt(p, 0.24f, ybot);
    pf_seg(p, 0.24f, 0.0f, S.wall_dark);
  }
  pf_seg(p, 0.16f, 0.5f, S.wall_dark);
  pf_seg(p, 0.12f, 0.6f, S.wall_band);
  pf_seg(p, 0.1f, 1.1f, S.wall);
  pf_seg(p, 0.06f, 1.18f, S.wall_band2);
  pf_seg(p, 0.06f, yh - 0.36f, S.wall);
  pf_seg(p, 0.17f, yh - 0.3f, T.snow2);
  pf_seg(p, 0.14f, yh - 0.06f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.24f, ybot > -0.5f ? ybot : 0.0f, yh);
}

// The edge of a gorge: a lip of snow, then steps of ice down into the fog.
void frost_pit(Profile* p, const Style& S, float yh) {
  const Tone& T = tone(S);
  pf_pt(p, -0.3f, PIT_WATER_Y);
  pf_seg(p, -0.22f, -1.6f, T.cliff2);
  pf_seg(p, -0.06f, -1.55f, T.cliff1);
  pf_seg(p, -0.06f, -0.95f, T.cliff2);
  pf_seg(p, 0.02f, -0.9f, T.cliff1);
  pf_seg(p, 0.0f, -0.22f, T.cliff0);
  pf_seg(p, 0.03f, -0.16f, T.snow2);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.03f, -0.25f, yh);
}

void frost_plat(Profile* p, const Style& S, float ybot, float yh) {
  const Tone& T = tone(S);
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.08f, 0.14f, S.plat_trim);
  pf_seg(p, 0.03f, yh - 0.2f, S.plat_side);
  pf_seg(p, 0.1f, yh - 0.16f, T.snow2);
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// --- the wall blocks: pillars of ice -----------------------------------------------------------------------------------------------

void frost_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const Tone& T = tone(S);
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.5f * fminf(r.x1 - r.x0, r.z1 - r.z0);
  const Vec3 c = r.mid + v3(0, S.block_y - 0.03f, 0);
  const bool arena = kind_of(S) == K_VERONA;
  const Part p = part(mb);
  dome(mb, c, R + 0.12f, 0.34f, R + 0.1f, 9, 2, T.snow);
  const float H = arena ? 3.6f : 2.2f + 0.5f * hf((int)h, 1, 7);
  static const float W[5] = { 0.72f, 0.56f, 0.62f, 0.46f, 0.3f };                 // a column that narrows and swells: water that froze
  for (int k = 0; k < 4; ++k)
    mb_cylinder(mb, c + v3(0, H * (float)k / 4.0f, 0), R * W[k], R * W[k + 1], H / 4.0f + 0.01f, 8, (k & 1) ? S.wall_band : lighten(S.wall_band, 0.12f));
  dome(mb, c + v3(0, H - 0.03f, 0), R * 0.42f, 0.36f, R * 0.42f, 8, 2, T.snow);
  for (int k = 0; k < 5; ++k) {                                                  // smaller columns round its foot
    const float a = D_TWO_PI * (float)k / 5.0f + 0.4f + 0.3f * hs((int)h, k, 7);
    mb_cylinder(mb, c + v3(0.68f * R * d_cos(a), 0, 0.68f * R * d_sin(a)), 0.2f * R, 0.05f, 0.7f + 0.7f * hf((int)h, k, 8), 6, (k & 1) ? T.icicle : S.wall_band);
  }
  outline(mb, p, 0.045f, S.outline);
  if (!arena) return;
  for (int k = 0; k < 3; ++k) {                                                  // glints down the pillar
    const float y = 0.9f + 0.8f * (float)k, w = R * 0.62f;
    quad_f(mb, c + v3(-0.16f, y, w), c + v3(-0.06f, y, w), c + v3(0.02f, y + 0.5f, w), c + v3(-0.08f, y + 0.5f, w), v3(0, 0, 1), 0xFFFFFF);
  }
}

// --- the landscape -----------------------------------------------------------------------------------------------------------------

// Hills of snow, dark rocks and firs of ice on the strip the play camera sees and beyond; on Miranda steps and furrows.
void snow_field(const Style& S) {
  const Tone& T = tone(S);
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const int kind = kind_of(S);
  for (int gz = -18; gz <= 18; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 4.8f + 1.9f * hs(gx, gz, 801), z = cz + (float)gz * 4.8f + 1.9f * hs(gx, gz, 802), d = out_dist(x, z);
      if (d < 2.4f || hf(gx, gz, 804) > 0.6f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 56.0f || !far_seen(x, z, 4.0f))) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t v = hash2(gx, gz, 806) % 7u;
      const float s = (strip ? 1.0f : (v < 4 ? 2.6f : 1.3f)) * (0.7f + 0.7f * hf(gx, gz, 803));
      if (z > cz + hz + 14.0f && v >= 4 && v < 6 && x < cx - 8.0f) continue;     // to the south the planet over them (the menus)
      if (v < 4) dome(mb, v3(x, -0.05f, z), 1.3f * s, 0.36f * s, 1.0f * s, strip ? 6 : 8, 1, (v & 1u) ? T.far0 : T.far1);
      else if (v < 6 && kind != K_MIRANDA) {
        mb_cylinder(mb, v3(x, 0, z), 0.62f * s, 0.05f, 1.5f * s, 7, (v & 1u) ? S.leaf0 : S.leaf1);
        mb_cylinder(mb, v3(x, 0.8f * s, z), 0.42f * s, 0.04f, 1.1f * s, 7, T.snow);
      } else {
        dome(mb, v3(x, -0.1f, z), 0.7f * s, 0.62f * s, 0.6f * s, 7, 2, S.rock_dark);
        dome(mb, v3(x, 0.26f * s, z), 0.5f * s, 0.34f * s, 0.42f * s, 7, 1, T.snow);
      }
    }
  if (kind != K_MIRANDA) return;
  for (int k = 0; k < 18; ++k) {                                                 // the furrows of Miranda: long parallel ridges
    const float x = cx - hx - 4.0f - 2.1f * (float)(k % 9), side = k < 9 ? 1.0f : -1.0f;
    for (int j = -8; j <= 8; ++j) {
      const float z = cz + (float)j * 6.0f, px = side > 0.0f ? x : 2.0f * cx - x;
      if (out_dist(px, z) < 1.6f || !shown(px, z, 3.0f)) continue;
      MeshBuilder* mb = scene_mb(px, z);
      quad_f(mb, v3(px - 0.5f, 0.02f, z - 3.0f), v3(px, 0.42f, z - 3.0f), v3(px, 0.42f, z + 3.0f), v3(px - 0.5f, 0.02f, z + 3.0f), v3(-1, 1, 0), (k & 1) ? T.far0 : T.far1);
      quad_f(mb, v3(px, 0.42f, z - 3.0f), v3(px + 0.5f, 0.02f, z - 3.0f), v3(px + 0.5f, 0.02f, z + 3.0f), v3(px, 0.42f, z + 3.0f), v3(1, 1, 0), S.rock_dark);
    }
  }
}

void start_and_end(bool south, float* x, float* z) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  *x = south ? st.x : 0.5f * (zl.wx0 + zl.wx1);
  *z = south ? st.z : zl.wz0;
}

// Uranus over the horizon (south: the menus, to the side of the title; north: the end of the map): a smooth disc, pale turquoise, lying
// on its side, its thin rings upright round it, a few stars.
void lying_planet(bool south, float size, uint32_t dark) {
  float bx, bz;
  start_and_end(south, &bx, &bz);
  const float z = south ? bz + 96.0f : bz - 50.0f, xc = south ? bx - 38.0f : bx + 14.0f, yc = south ? 2.0f + 0.85f * size : 3.0f + 1.05f * size;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  for (int k = 0; k < 34; ++k) {
    const float x = xc - 80.0f + 160.0f * hf(k, 1, 901), y = 6.0f + 32.0f * hf(k, 2, 901), s = 0.13f + 0.15f * hf(k, 3, 901);
    if (!far_seen(x, z, 2.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    const float zz = z - face.z * 1.2f;
    quad_f(mb, v3(x - s, y, zz), v3(x, y - s, zz), v3(x + s, y, zz), v3(x, y + s, zz), face, 0xE6FFF8);
    unlit(mb, false);
  }
  if (!far_seen(xc, z, size)) return;
  MeshBuilder* mb = scene_mb(xc, z);
  unlit(mb, true);
  static const uint32_t BELT[6] = { 0x8CDCE0, 0xA8ECEC, 0xBCF4F0, 0xA8ECEC, 0x92DEE2, 0x7CCCD6 };
  const int n = 6;
  for (int b = 0; b < n; ++b) {                              // belts upright: it lies on its side
    const float a0 = -D_HALF_PI + D_PI * (float)b / (float)n, a1 = -D_HALF_PI + D_PI * (float)(b + 1) / (float)n;
    const float x0 = xc + size * d_sin(a0), x1 = xc + size * d_sin(a1), r0 = size * d_cos(a0), r1 = size * d_cos(a1);
    quad_f(mb, v3(x0, yc - r0, z), v3(x1, yc - r1, z), v3(x1, yc + r1, z), v3(x0, yc + r0, z), face, b < 4 ? BELT[b] : mix(BELT[b], dark, b == 4 ? 0.25f : 0.5f));
  }
  static const float RING[3][2] = { { 1.5f, 1.54f }, { 1.66f, 1.69f }, { 1.84f, 1.93f } };
  for (int q = 0; q < 3; ++q)
    for (int k = 0; k < 28; ++k) {
      const float a0 = D_TWO_PI * (float)k / 28.0f, a1 = D_TWO_PI * (float)(k + 1) / 28.0f;
      const bool front = d_sin(0.5f * (a0 + a1)) < 0.0f;
      const float zz = z - face.z * (front ? 0.6f : -0.6f);
      auto at = [&](float a, float r) { return v3(xc + size * r * (0.2f * d_sin(a) + 0.12f * d_cos(a)), yc + size * r * d_cos(a), zz); };
      quad_f(mb, at(a0, RING[q][0]), at(a0, RING[q][1]), at(a1, RING[q][1]), at(a1, RING[q][0]), face, q == 2 ? 0xE8FBFF : 0xB8D8E4);
    }
  unlit(mb, false);
}

// The auroras of Miranda: tall curtains of green light, far away.
void auroras(bool south) {
  float bx, bz;
  start_and_end(south, &bx, &bz);
  const float z0 = south ? bz + 88.0f : bz - 46.0f;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  for (int q = 0; q < 2; ++q)
    for (int k = 0; k < 16; ++k) {
      const float u0 = (float)k / 16.0f, u1 = (float)(k + 1) / 16.0f, x0 = bx - 60.0f + 120.0f * u0, x1 = bx - 60.0f + 120.0f * u1;
      if (!far_seen(0.5f * (x0 + x1), z0, 5.0f)) continue;
      MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), z0);
      unlit(mb, true);
      const float y0 = 9.0f + 7.0f * (float)q + 3.0f * d_sin(6.0f * u0 + 2.0f * (float)q), y1 = 9.0f + 7.0f * (float)q + 3.0f * d_sin(6.0f * u1 + 2.0f * (float)q);
      const float h = 5.0f + 2.0f * d_sin(9.0f * u0), z = z0 - face.z * (0.5f * (float)q);
      quad_f(mb, v3(x0, y0, z), v3(x1, y1, z), v3(x1, y1 + 0.45f * h, z), v3(x0, y0 + 0.45f * h, z), face, q ? 0x3FB0A0 : 0x5CE0B0);
      quad_f(mb, v3(x0, y0 + 0.45f * h, z), v3(x1, y1 + 0.45f * h, z), v3(x1, y1 + h, z), v3(x0, y0 + h, z), face, q ? 0x246A78 : 0x2F8C86);
      unlit(mb, false);
    }
}

// Banks of fog far below in the gorges, only over their cells.
void gorge_fog(const Style& S) {
  const Tone& T = tone(S);
  const Level* L = B.L;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PIT || hf(cx, cz, 611) > 0.34f) continue;
      const Vec3 c = ccenter(cx, cz);
      MeshBuilder* mb = scene_mb(c.x, c.z);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(c.x, PIT_WATER_Y + 0.02f, c.z), v3(0.46f, 0.12f, 0.3f), 7, 2, mix(T.cliff1, T.snow, 0.3f * hf(cx, cz, 612)));
      unlit(mb, false);
    }
}

void ariel_far(const Style& S) { gorge_fog(S); snow_field(S); lying_planet(true, 6.0f, 0x1E4C5C); lying_planet(false, 11.0f, 0x1E4C5C); }
void titania_far(const Style& S) { gorge_fog(S); snow_field(S); lying_planet(true, 4.6f, 0x3A2C44); lying_planet(false, 7.0f, 0x3A2C44); }
void miranda_far(const Style& S) { gorge_fog(S); snow_field(S); auroras(true); auroras(false); lying_planet(true, 6.6f, 0x0A1A22); lying_planet(false, 13.0f, 0x0A1A22); }
void verona_far(const Style& S) { gorge_fog(S); snow_field(S); lying_planet(true, 7.0f, 0x103040); lying_planet(false, 14.0f, 0x103040); }

// --- the things -----------------------------------------------------------------------------------------------------------------------

// The den of the bats (target of "abbatti"): a mound of snow over dark rock with a round mouth full of icicles; the signs: the eyes that
// look out of it.
void den_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    dome(mb, v3(0, 0, 0), 0.6f, 1.55f, 0.56f, 9, 4, S.target_stone);
    dome(mb, v3(0, 0.82f, -0.04f), 0.5f, 0.92f, 0.46f, 9, 3, 0xF4FAFC);
    mb_ellipsoid(mb, v3(0, 0.72f, 0.4f), v3(0.36f, 0.4f, 0.16f), 9, 4, S.target_band2);
    outline(mb, p, 0.045f, TARGET_INK);
    mb_ellipsoid(mb, v3(0, 0.7f, 0.5f), v3(0.29f, 0.33f, 0.1f), 9, 3, 0x0E1420);
    for (int k = 0; k < 5; ++k) {                            // the icicles of its mouth
      const float x = -0.2f + 0.1f * (float)k;
      const float y = 1.03f - 0.8f * x * x;
      pipe(mb, v3(x, y, 0.58f), v3(x, y - 0.2f - 0.1f * (float)(k & 1), 0.59f), 0.045f, 0.006f, 5, 0xC8F2FA);
    }
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int s = -1; s <= 1; s += 2) {
    mb_ellipsoid(mb, v3(0.1f * (float)s, 0.68f, 0.61f), v3(0.05f, 0.07f, 0.02f), 6, 3, col);
    mb_ellipsoid(mb, v3(0.06f * (float)s - 0.02f, 0.5f, 0.6f), v3(0.026f, 0.036f, 0.02f), 5, 3, col);
  }
  mb_ring(mb, v3(0, 0.02f, 0), 0.62f, 0.7f, 12, col);
  unlit(mb, false);
}

// The old probe (escort): a sledge under it, its ten-sided body with the golden disc, its load the great white dish turned to the sky with
// the horn in the middle and the long arm with the instruments.
void old_probe(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.4f, 0.24f, -0.52f), v3(0.4f, 0.34f, 0.5f), 0.03f, 0x8A96A8);
      for (int s = -1; s <= 1; s += 2) {
        mb_bevel_box(mb, v3(0.36f * (float)s - 0.05f, 0.08f, -0.56f), v3(0.36f * (float)s + 0.05f, 0.16f, 0.5f), 0.02f, 0xD8DEE6);
        pipe(mb, v3(0.36f * (float)s, 0.12f, 0.48f), v3(0.36f * (float)s, 0.36f, 0.7f), 0.05f, 0.04f, 5, 0xD8DEE6);
      }
      mb_cylinder(mb, v3(0, 0.34f, 0), 0.32f, 0.32f, 0.26f, 10, 0xE8D8A0);
      outline(mb, p, 0.03f, S.outline);
      mb_ellipsoid(mb, v3(0, 0.47f, 0.325f), v3(0.1f, 0.1f, 0.02f), 10, 3, 0xFFC93C);        // the golden disc
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.06f, 0.14f, 0.14f), 7, 4, 0x3A4250);
      mb_box(mb, v3(-0.065f, -0.03f, -0.11f), v3(0.065f, 0.03f, 0.11f), 0x8A96A8);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_cylinder(mb, v3(0, 0.1f, 0), 0.12f, 0.2f, 0.12f, 9, 0x8A96A8);
      mb_cylinder(mb, v3(0, 0.22f, 0), 0.16f, 0.56f, 0.18f, 14, 0xF4F6F8);
      for (int k = 0; k < 3; ++k) {
        const float a = D_TWO_PI * (float)k / 3.0f;
        pipe(mb, v3(0.4f * d_cos(a), 0.36f, 0.4f * d_sin(a)), v3(0, 0.66f, 0), 0.018f, 0.018f, 4, 0x8A96A8);
      }
      mb_ellipsoid(mb, v3(0, 0.68f, 0), v3(0.07f, 0.06f, 0.07f), 6, 3, 0xD8DEE6);
      pipe(mb, v3(-0.2f, 0.12f, -0.1f), v3(-0.72f, 0.2f, -0.3f), 0.025f, 0.02f, 4, 0xB4BECC);
      mb_bevel_box(mb, v3(-0.84f, 0.12f, -0.4f), v3(-0.68f, 0.28f, -0.22f), 0.02f, 0x4A5468);
      pipe(mb, v3(0.2f, 0.12f, -0.1f), v3(0.62f, 0.16f, -0.36f), 0.03f, 0.03f, 4, 0xB4BECC);
      mb_cylinder(mb, v3(0.66f, 0.04f, -0.38f), 0.07f, 0.07f, 0.24f, 7, 0x3A4250);
      outline(mb, p, 0.025f, S.outline);
      break;
    }
  }
}

// Gates: two panels of frosted planks with a bar of ice.
void frost_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  const int n = 4;
  for (int k = 0; k < n; ++k)
    g.box(0.06f + (g.len - 0.06f) * (float)k / (float)n + 0.01f, 0.06f + (g.len - 0.06f) * (float)(k + 1) / (float)n - 0.01f, -0.02f, 1.5f + 0.1f * (float)(k & 1), 0.07f, S.gate, 0.02f, 0.03f);
  g.box(0.08f, g.len - 0.04f, 0.3f, 0.4f, 0.1f, S.gate_metal, 0.0f, 0.0f);
  g.box(0.08f, g.len - 0.04f, 1.14f, 1.24f, 0.1f, S.gate_metal, 0.0f, 0.0f);
}

}  // namespace

namespace mapstyle {

// The air of Uranus (StyleAir): the sky, no veil, the shadows of the creatures cold blue-grey, the three colours of the fog in the gorges, the slick
// ice.
#define URANO_AIR(SKY_TOP, SKY_BOT, SEA0, SEA1, SEA2, ICE) { SKY_TOP, SKY_BOT, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, SEA0, SEA1, SEA2, 0, 0, ICE }

// The hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece; wall_profile, plat_profile,
// pit_profile, wall_dressing, pit_dressing; after the landscape: gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target; den,
// escort.
#define URANO_HOOKS ice_fir, snow_rock, NULL, NULL, NULL, frost_deco, frost_spawn, frost_piece, frost_wall, frost_plat, frost_pit, NULL, NULL
#define URANO_THINGS frost_leaf, NULL, NULL, NULL, NULL, NULL, NULL, den_target, NULL, old_probe

// The palette rows follow the order of Style (level_look.h).
const Style LOOK_ARIEL = {
  { MUS_ARIEL, 1.9f, N_("TANE %d/%d"), N_("SONDA"), URANO_AIR(0x2C7C94, 0xBFF0EC, 0x3A7486, 0x4E8C9C, 0x2C5E70, 0x7FDCE6) },
  // Ariel: white snow with a breath of teal in it, the paths trodden grey-blue; dark teal rock, snow on every edge.
  0xDCEAEC, 0xAFC8CE, 0xC2DADE, 0xAEC6CC, 0x2A2C32, 0x1A1B20, 0xD2E6EA, 0xC2DAE0, 0xF4FAFC, 0.035f, 0.04f,
  0xF4F8FC, 0x9EC4CE,
  0x5C8492, 0xF6FCFE, 0x3C5E6C, 0x8CC8D4, 0x79AEBC, 0xDCEEF2, 0x1C3642, 0.35f,
  0x6E98A6, 0xEAF6F8, 0x4C7482, 0.2f,
  0x7AC0CC, 0x4A8896, 0x8CD4DC, 0x5EB0BE, 0x1C3642,
  0x5E7E8A, 0x456470, 0x16303A,
  0x6E98A6, 0xEAF6F8,
  0x8CB8C4, 0xEAF6F8,
  0xE0604A, 0xFFE8D0, 0x3C5E6C,
  0xB4794A, 0x6E4A34, 0x9CE0EA,
  0x142A34,
  6.0f, 4, false, false, false, 0.08f, 0xA8C8D0, 0x6E5A48, false,
  0.0f, 0, 0xE6F4F6, 0xB8DCE2, 0x2E5662, 0, 0x3C5E6C, 0xEAF6F8, 0x54707C, 0x9CE0EA, 0x2E424C,
  URANO_HOOKS, ariel_far,
  URANO_THINGS,
};

const Style LOOK_TITANIA = {
  { MUS_TITANIA, 1.9f, N_("TANE %d/%d"), N_("SONDA"), URANO_AIR(0x4A4468, 0xE2BECB, 0x5A4860, 0x6E5C74, 0x483A50, 0x9CC8EA) },
  // Titania: dirty snow, rose and grey; the rock plum; the slick ice a colder blue, to stand out.
  0xD8C6CC, 0xB49EA8, 0xC4B0B8, 0xAE9AA4, 0x2A2C32, 0x1A1B20, 0xCCB8C0, 0xBCA8B2, 0xF0E4E8, 0.045f, 0.05f,
  0xF4F0F2, 0xC0A6B0,
  0x806A7C, 0xF6ECF0, 0x5A4A5A, 0xC4A2B0, 0xA68A9A, 0xE2D0D8, 0x2A2030, 0.3f,
  0x98828F, 0xEADCE2, 0x6E5A68, 0.18f,
  0xA8B8D8, 0x7484A8, 0xB8CAE6, 0x8C9EC4, 0x2A2C44,
  0x84707E, 0x64545F, 0x2A2030,
  0x98828F, 0xEADCE2,
  0xB09AA6, 0xEADCE2,
  0x4E9CB4, 0xDFF4F8, 0x5A4A5A,
  0xA8724E, 0x664638, 0xB8D4EE,
  0x221A28,
  6.0f, 4, false, false, false, 0.08f, 0xB49EA8, 0x5E4C44, false,
  0.0f, 0, 0xE6D8DE, 0xC2AEB8, 0x4A3A46, 0, 0x5A4A5A, 0xEADCE2, 0x6E5C6A, 0xB8D4EE, 0x3E3242,
  URANO_HOOKS, titania_far,
  URANO_THINGS,
};

const Style LOOK_MIRANDA = {
  { MUS_MIRANDA, 1.9f, N_("TANE %d/%d"), N_("SONDA"), URANO_AIR(0x081820, 0x1E5A5E, 0x163844, 0x1E4A56, 0x102A34, 0x5FD0C8) },
  // Miranda: ash-blue snow in the half-light, dark basalt with bright furrows, the ice glowing teal under the auroras.
  0x94A9B0, 0x74898F, 0x7E949B, 0x6A8088, 0x2A2C32, 0x1A1B20, 0x6E858E, 0x5E747E, 0xC2D8DC, 0.055f, 0.06f,
  0xDCECEE, 0x6E8C98,
  0x44606E, 0xC6DEE2, 0x2A3E4A, 0x7FB8B8, 0x5A8890, 0xA6C6CC, 0x101E26, 0.12f,
  0x567482, 0xB4CED4, 0x3A5462, 0.12f,
  0x5CB4B0, 0x357874, 0x6CCCC0, 0x469C96, 0x0E262C,
  0x4C6672, 0x364C58, 0x0E1C24,
  0x567482, 0xB4CED4,
  0x6A8894, 0xB4CED4,
  0x7FE8D0, 0xD8FFF4, 0x2A3E4A,
  0x7C6452, 0x4A3A32, 0x7FE8D0,
  0x0C1820,
  6.0f, 4, false, false, false, 0.08f, 0x5E7680, 0x46382E, false,
  0.0f, 0, 0xA8C4CA, 0x7E9CA4, 0x1C3038, 0, 0x2A3E4A, 0xB4CED4, 0x44606E, 0x7FE8D0, 0x22343E,
  URANO_HOOKS, miranda_far,
  URANO_THINGS,
};

const Style LOOK_VERONA = {
  { MUS_VERONA, 1.9f, N_("TANE %d/%d"), N_("SONDA"), URANO_AIR(0x0E3448, 0x7CC4CE, 0x24505E, 0x30626F, 0x1A3E4C, 0x6FD6E8) },
  // La Rupe di Verona: blue slate under a thin snow (the pale yeti and the red marks stand out on it), pillars of clear ice.
  0x8FA9BA, 0x748FA2, 0x7C96A8, 0x688294, 0x2A2C32, 0x1A1B20, 0xA6C0CC, 0x94B0BE, 0xDCEEF4, 0.05f, 0.05f,
  0xF4F8FC, 0x86AEC2,
  0x4C7088, 0xF0F8FC, 0x2E4C60, 0x7CC8E0, 0x6A98B0, 0xCFE4EE, 0x10242E, 0.3f,
  0x5E8298, 0xD2E8F0, 0x40607A, 0.18f,
  0x6CB4CC, 0x3F7C94, 0x7CC8DC, 0x54A0B8, 0x122A36,
  0x4E6E82, 0x3A5668, 0x10222C,
  0x5E8298, 0xD2E8F0,
  0x7494A8, 0xD2E8F0,
  0xE0604A, 0xFFE8D0, 0x2E4C60,
  0x9A6A48, 0x5A3E30, 0x8CDCEC,
  0x0E1E28,
  6.0f, 4, false, false, false, 0.08f, 0x748FA2, 0x5A4A3E, false,
  0.0f, 0, 0xB8D2DE, 0x8CACBC, 0x1C3644, 0, 0x2E4C60, 0xD2E8F0, 0x44647A, 0x8CDCEC, 0x24384A,
  URANO_HOOKS, verona_far,
  URANO_THINGS,
};

#undef URANO_AIR
#undef URANO_HOOKS
#undef URANO_THINGS

}  // namespace mapstyle

// (0.10) The look of the maps of Mercury: the styles Le Rupi (the long lobate scarps of Mercury, cliffs in steps across a
// grey plain full of craters), Il Terminatore (the line between the day and the night: the night side of the map in the
// shade for ever, blue and cold), Le Cavita' (the hollows, the bright pits that glitter on the floors of the craters) and
// the basin of Caloris (the arena of the winged messenger, with its ring ridges and its four spires), with their palettes,
// parameters and hooks (level_look.h), and the air of Mercury (StyleAir: the black sky that whitens in the flare of the
// sun, the dark blue shade on the ground, the floor of the perpetual shade). Registered in worlds/styles.cpp.
//
// What says "Mercury" from the play camera: grey rock under a black sky, every patch of floor dotted with craters (small
// ones drawn on the ground, the rims of the bigger ones raised, '=', with a central peak where an 'o' stands in the
// middle), angular boulders of ejecta, cracks that are dark gashes with a pale lip of dust; the scarps (the walls) are
// cliffs in steps, a lit tread on every step, scree at their foot; the hard light makes everything sharp. On Il
// Terminatore the night side is a dark blue floor with frost glittering on it, its rocks darker and frosted; in Le Cavita'
// the rock is light and bluish, the hollows (the path cells) are bright bluish-white floors that glitter, with crystals;
// Caloris is the brown-grey floor of the great basin, its rim in terraces all round it, the four spires of layered rock
// where the messenger lands. The targets of "abbatti" are alien coils of dark metal wound with copper, crackling with
// electricity (they charge the sparks); the escort of "scorta" is the drill, a robot on four wheels under its white
// sunshade, its drill bit standing on it; the crates are canisters of supplies under a little white sunshade; the gates
// are leaves of white sunshield on a dark frame, between two pylons with their lamp. Beyond the border the plain of
// craters, the scarps far away, the night going on to the east of Il Terminatore, the terraces of the rim of Caloris; far
// to the south, where the menus look, the black sky with the stars and the sun, huge and white (on Il Terminatore half
// set on the horizon).
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the drill's pieces
#include "engine/audio.h"
#include "engine/lang.h"
#include <string.h>

namespace mapstyle {
extern const Style LOOK_RUPI, LOOK_TERMINATORE, LOOK_CAVITA, LOOK_CALORIS;
}

namespace {

using namespace mapstyle;

enum { K_RUPI = 0, K_TERMINATORE, K_CAVITA, K_CALORIS };
int kind_of(const Style& S) {
  return &S == &LOOK_TERMINATORE ? K_TERMINATORE : (&S == &LOOK_CAVITA ? K_CAVITA : (&S == &LOOK_CALORIS ? K_CALORIS : K_RUPI));
}

// Glowing colours (unlit): the black sky and its stars, the sun and its corona, the frost of the night and the ice of the
// crater in the shade, the glitter of the hollows, the electricity of the coils; the metal, the foil and the white
// sunshades of the things of the explorers.
const uint32_t SPACE = 0x04050A;
const uint32_t SUN_DISC = 0xFFFDF4, SUN_RIM = 0xFFF0D6;
const uint32_t FROST = 0xE8F4FF, FROST_BLUE = 0xA4C2EE;
const uint32_t GLINT = 0xFFFFFF, GLINT_BLUE = 0xCFE6FF;
const uint32_t SPARK = 0x8AF0FF, SPARK_HOT = 0xEAFDFF;
const uint32_t COPPER = 0xC8783A, COPPER_HI = 0xE8A064, COPPER_DARK = 0x8A4A22;
const uint32_t ALIEN = 0x2E3240, ALIEN_HI = 0x4C5266;
const uint32_t METAL = 0xC9CED6, METAL_DARK = 0x6E7480, FOIL = 0xD9A440, FOIL_DARK = 0xA8792A;
const uint32_t SHIELD = 0xF4F2EC, SHIELD_SHADE = 0xCFCBC2, HAZARD = 0xE8742A, LAMP = 0xFFC861, LAMP_GREEN = 0x7CF29A;

// --- helpers --------------------------------------------------------------------------------------

// Knocks the vertices from v0 on out of shape by up to j (the faces stay joined): rocks, rubble.
void jitter(MeshBuilder* mb, int v0, float j, uint32_t h) {
  for (int i = v0; i < mb->nv; ++i) {
    mb->v[i].x += j * hs((int)h, i, 11);
    mb->v[i].y += 0.6f * j * hs((int)h, i, 12);
    mb->v[i].z += j * hs((int)h, i, 13);
  }
}

// Is the world point (x, z) on a cell of perpetual shade 'n'?
bool night_at(float x, float z) {
  int cx, cz;
  return level_cell(B.L, x, z, &cx, &cz) && level_night(B.L, cx, cz);
}

// An angular boulder of Mercury of size s at "at": a low-poly lump knocked out of shape (the hard light makes its facets),
// a smaller stone leaning on it; outline only when detailed.
void crag(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed, uint32_t col) {
  const Part p = part(mb);
  const float k = 0.7f + 0.35f * hf((int)h, 1, 21);
  mb_ellipsoid(mb, v3(0, 0.24f * s * k, 0), v3(0.52f * s, 0.42f * s * k, 0.42f * s), 6, 3, col);
  jitter(mb, p.v0, 0.09f * s, h);
  if (detailed) {
    const int v1 = mb->nv;
    mb_ellipsoid(mb, v3(0.42f * s, 0.07f * s, 0.24f * s), v3(0.2f * s, 0.15f * s, 0.17f * s), 5, 2, S.rock_dark);
    jitter(mb, v1, 0.035f * s, h + 7u);
  }
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// A small crater on the ground: a bright rim that catches the light around a darker floor, the shadow of the rim on the
// side the light comes from.
void crater_decal(MeshBuilder* mb, Vec3 at, float r, uint32_t ground, int seg) {
  mb_disc(mb, at + v3(0, 0.02f, 0), r * 0.74f, seg, lighten(ground, -0.1f));
  mb_ring(mb, at + v3(0, 0.022f, 0), r * 0.74f, r, seg, lighten(ground, 0.12f));
  Vec3 c[7];
  c[0] = at + v3(0.16f * r, 0.024f, 0.18f * r);
  for (int k = 0; k < 6; ++k) {
    const float a = -0.35f + 2.05f * (float)k / 5.0f;          // the arc towards +x +z (the light)
    c[k + 1] = at + v3(0.72f * r * d_cos(a), 0.024f, 0.72f * r * d_sin(a));
  }
  fan_f(mb, c, 7, v3(0, 1, 0), lighten(ground, -0.2f));
}

// A raised crater on the plain around the map: the rim rises from the floor and slopes down outside; with a bright floor
// (the hollows of Le Cavita') where `hollow` is not 0.
void crater_rim(MeshBuilder* mb, float x, float z, float r, float hgt, uint32_t ground, int seg, uint32_t hollow) {
  const uint32_t in = lighten(ground, -0.06f), out = lighten(ground, 0.05f), flr = hollow ? hollow : lighten(ground, -0.12f);
  Vec3 f[24];
  f[0] = v3(x, -0.02f, z);
  for (int k = 0; k < seg; ++k) {
    const float a0 = D_TWO_PI * (float)k / (float)seg, a1 = D_TWO_PI * (float)(k + 1) / (float)seg;
    const float c0 = d_cos(a0), s0 = d_sin(a0), c1 = d_cos(a1), s1 = d_sin(a1);
    const Vec3 i0 = v3(x + 0.7f * r * c0, -0.02f, z + 0.7f * r * s0), i1 = v3(x + 0.7f * r * c1, -0.02f, z + 0.7f * r * s1);
    const Vec3 t0 = v3(x + r * c0, hgt, z + r * s0), t1 = v3(x + r * c1, hgt, z + r * s1);
    const Vec3 o0 = v3(x + 1.45f * r * c0, 0.0f, z + 1.45f * r * s0), o1 = v3(x + 1.45f * r * c1, 0.0f, z + 1.45f * r * s1);
    quad_f(mb, i0, i1, t1, t0, v3(-(c0 + c1), 1.2f, -(s0 + s1)), in);
    quad_f(mb, t0, t1, o1, o0, v3(c0 + c1, 1.6f, s0 + s1), out);
    if (k + 1 < 24) f[k + 1] = i0;
  }
  fan_f(mb, f, seg + 1 < 24 ? seg + 1 : 24, v3(0, 1, 0), flr);
}

// Glints (unlit): n little diamonds lying on a surface around "at" (radius r): the glitter of the hollows (white and pale
// blue), the frost of the night (cold white and blue).
void glints(MeshBuilder* mb, Vec3 at, float r, int n, uint32_t h, uint32_t c0, uint32_t c1) {
  unlit(mb, true);
  for (int k = 0; k < n; ++k) {
    const float a = 2.4f * (float)k + (float)(h % 7u), d = r * (0.2f + 0.8f * hf((int)h, k, 31));
    const Vec3 c = at + v3(d * d_cos(a), 0.016f + 0.006f * (float)(k & 1), d * d_sin(a));
    const float s = 0.035f + 0.03f * hf((int)h, k, 32);
    quad_f(mb, c + v3(-s, 0, 0), c + v3(0, 0, -s * 0.7f), c + v3(s, 0, 0), c + v3(0, 0, s * 0.7f), v3(0, 1, 0), (k & 1) ? c0 : c1);
  }
  unlit(mb, false);
}

// A crystal: a four-sided prism with its point, from b along dir (unit), len long and w thick, its faces in two tones.
void crystal(MeshBuilder* mb, Vec3 b, Vec3 dir, float len, float w, uint32_t c0, uint32_t c1) {
  const Vec3 hint = fabsf(dir.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0);
  const Vec3 e1 = normalize(cross(dir, hint)), e2 = cross(e1, dir);
  const Vec3 m = b + dir * (len * 0.72f), tip = b + dir * len;
  Vec3 lo[4], hi[4];
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.4f;
    const Vec3 o = e1 * d_cos(a) + e2 * d_sin(a);
    lo[k] = b + o * w;
    hi[k] = m + o * (w * 0.85f);
  }
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    quad_f(mb, lo[k], lo[k1], hi[k1], hi[k], (lo[k] + lo[k1]) * 0.5f - b, (k & 1) ? c0 : c1);
    tri_f(mb, hi[k], hi[k1], tip, (hi[k] + hi[k1]) * 0.5f - m + dir * 0.3f, (k & 1) ? lighten(c0, 0.2f) : c1);
  }
}

// A bright hollow on the ground at "at": an irregular pale-blue patch, lighter in the middle, with its glitter.
void hollow_patch(MeshBuilder* mb, const Style& S, Vec3 at, float r, uint32_t h) {
  Vec3 pts[10];
  pts[0] = at + v3(0, 0.014f, 0);
  for (int k = 0; k < 9; ++k) {
    const float a = D_TWO_PI * (float)k / 8.0f, rr = r * (0.75f + 0.3f * hf((int)h, k % 8, 41));
    pts[k + 1] = at + v3(rr * d_cos(a), 0.014f, rr * d_sin(a) * 0.85f);
  }
  fan_f(mb, pts, 10, v3(0, 1, 0), S.path);
  mb_disc(mb, at + v3(0.1f * r, 0.018f, -0.05f * r), 0.45f * r, 6, lighten(S.path, 0.1f));
  glints(mb, at, 0.8f * r, 3, h, GLINT, GLINT_BLUE);
}

// --- 't': pinnacles of rock (on the night side with the frost), crystal spires in the hollows ---------------------

void pinnacle(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const bool night = kind_of(S) == K_TERMINATORE && night_at(at.x, at.z);
  if (kind_of(S) == K_CAVITA) {           // a spire of glittering crystals on a mound of light rock
    dome(mb, at + v3(0, -0.03f, 0), 0.7f * s, 0.3f * s, 0.62f * s, detailed ? 7 : 5, 1, S.trunk_dark);
    crystal(mb, at + v3(0, 0.1f, 0), normalize(v3(0.05f * hs((int)h, 1, 2), 1.0f, 0.04f)), 2.6f * s, 0.26f * s, S.leaf0, S.leaf1);
    crystal(mb, at + v3(0.3f * s, 0.05f, 0.12f * s), normalize(v3(0.45f, 1.0f, 0.2f)), 1.5f * s, 0.17f * s, S.leaf1, S.leaf0);
    crystal(mb, at + v3(-0.28f * s, 0.05f, 0.1f * s), normalize(v3(-0.4f, 1.0f, 0.25f)), 1.2f * s, 0.15f * s, S.leaf0, S.trunk);
    if (detailed) glints(mb, at, 0.6f * s, 3, h, GLINT, GLINT_BLUE);
    return;
  }
  const Part p = part(mb);
  const int seg = detailed ? 6 : 5;
  const uint32_t c0 = night ? lighten(S.trunk_dark, -0.25f) : S.trunk_dark, c1 = night ? lighten(S.trunk, -0.3f) : S.trunk;
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.6f * s, 0.42f * s, 0.9f * s, seg, c0);
  mb_cylinder(mb, v3(0.04f * s, 0.85f * s, 0), 0.42f * s, 0.26f * s, 0.9f * s, seg, c1);
  mb_cylinder(mb, v3(0.07f * s, 1.7f * s, 0.02f * s), 0.27f * s, 0.0f, 0.8f * s, seg, night ? lighten(S.leaf0, -0.3f) : S.leaf0);
  jitter(mb, p.v0, 0.07f * s, h);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.04f, S.rock_line);
  if (detailed && night) glints(mb, at + v3(0, 0.02f, 0), 0.8f * s, 4, h, FROST, FROST_BLUE);
  if (detailed) crag(mb, S, at + v3(0.55f * s, 0, 0.38f * s), 0.42f * s, h + 5u, false, c0);
}

// --- 'o': boulders, the central peaks of the craters ---------------------------------------------------------

// Is the rock at (cx, cz) in the middle of a crater: rims '=' two or three cells away in at least three of the four
// directions?
bool crater_middle(int cx, int cz) {
  int sides = 0;
  static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  for (int d = 0; d < 4; ++d) {
    bool rim = false;
    for (int s = 2; s <= 3; ++s) rim |= cell_or_void(B.L, cx + D[d][0] * s, cz + D[d][1] * s) == C_LOW;
    sides += rim;
  }
  return sides >= 3;
}

// The central peak of a crater: a cone of rock with its shoulders, lit on the side of the light.
void central_peak(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h) {
  mb_disc(mb, at + v3(0, 0.012f, 0), 1.9f, 12, lighten(S.floor, -0.1f));     // the floor of the crater, darker
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.62f, 0.0f, 1.55f, 7, S.rock);
  jitter(mb, p.v0, 0.07f, h);
  const int v1 = mb->nv;
  mb_cylinder(mb, v3(0.38f, -0.05f, 0.2f), 0.36f, 0.0f, 0.85f, 6, S.rock_dark);
  mb_cylinder(mb, v3(-0.34f, -0.05f, 0.16f), 0.32f, 0.0f, 0.7f, 6, lighten(S.rock, 0.05f));
  jitter(mb, v1, 0.04f, h + 3u);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  outline(mb, p, 0.035f, S.rock_line);
}

void merc_rock_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.1f * hs(cx, cz, 41), 0, 0.1f * hs(cx, cz, 42));
  const float s = 1.12f + 0.2f * hs(cx, cz, 43);
  const int kd = kind_of(S);
  if (crater_middle(cx, cz)) {
    central_peak(mb, S, c, h);
    return;
  }
  if (kd == K_TERMINATORE && night_at(c.x, c.z)) {    // a dark rock of the night, the frost on it and around it
    crag(mb, S, at, s, h, true, lighten(S.rock, -0.32f));
    dome(mb, at + v3(0.04f * s, 0.34f * s, 0.0f), 0.26f * s, 0.06f * s, 0.22f * s, 6, 1, FROST_BLUE);
    glints(mb, at, 0.75f, 4, h, FROST, FROST_BLUE);
    return;
  }
  crag(mb, S, at, s, h, true, (h & 4u) ? S.rock : lighten(S.rock, 0.05f));
  if (kd == K_CAVITA) {                                // a bright hollow at its foot
    hollow_patch(mb, S, at + v3(0.45f, 0, 0.42f), 0.32f, h);
  } else if ((h >> 3) % 3u == 0u) {
    crag(mb, S, at + v3(-0.42f, 0, 0.3f), 0.4f, h + 11u, false, S.rock_dark);
  } else if ((h >> 3) % 3u == 1u) {
    pebble(mb, at + v3(0.44f, 0, 0.36f), 1.2f, S.rock_dark);
    pebble(mb, at + v3(0.58f, 0, 0.1f), 0.8f, S.rock);
  }
}

// --- '=': the rims of the craters, the ring ridges of Caloris ---------------------------------------------------

// The mound of a cell reaches towards the cells next to it that are also rims (or walls), also on the diagonals, so that
// they merge into the ring of a crater: a low rounded mound, lighter on top where it catches the light, ejecta at its
// foot. In Caloris a wrinkle ridge: the mound with a sharper crest along it.
void merc_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.2f);
  const float ex = (lw.w || lw.e) ? 0.8f : 0.66f, ez = (lw.n || lw.s) ? 0.8f : 0.66f;
  const float ox = (lw.e && !lw.w ? 0.12f : 0.0f) - (lw.w && !lw.e ? 0.12f : 0.0f);
  const float oz = (lw.s && !lw.n ? 0.12f : 0.0f) - (lw.n && !lw.s ? 0.12f : 0.0f);
  dome(mb, c + v3(ox, -0.05f, oz), ex, LOW_H + 0.06f, ez, 10, 2, S.low);
  for (int dz = -1; dz <= 1; dz += 2)             // towards the neighbours on the diagonals: a saddle that joins them
    for (int dx = -1; dx <= 1; dx += 2)
      if (cell_or_void(B.L, cx + dx, cz + dz) == C_LOW && cell_or_void(B.L, cx + dx, cz) != C_LOW && cell_or_void(B.L, cx, cz + dz) != C_LOW)
        dome(mb, c + v3(0.5f * (float)dx, -0.05f, 0.5f * (float)dz), 0.52f, LOW_H - 0.02f, 0.52f, 8, 2, S.low_top);
  if (kind_of(S) == K_CALORIS) {                   // the crest of the wrinkle ridge
    const bool along_x = lw.w || lw.e || !(lw.n || lw.s);
    const Vec3 a = c + (along_x ? v3(-0.5f, LOW_H + 0.02f, 0.0f) : v3(0.0f, LOW_H + 0.02f, -0.5f));
    const Vec3 b = c + (along_x ? v3(0.5f, LOW_H + 0.02f, 0.0f) : v3(0.0f, LOW_H + 0.02f, 0.5f));
    const Vec3 d = along_x ? v3(0, 0, 0.05f) : v3(0.05f, 0, 0);
    quad_f(mb, a - d, b - d, b + d + v3(0, 0.05f, 0), a + d + v3(0, 0.05f, 0), v3(0.3f, 1, 0.4f), lighten(S.low_top, 0.06f));
  }
  if ((h & 3u) == 0u) pebble(mb, c + v3(0.55f * hs(cx, cz, 5), 0, 0.55f * hs(cx, cz, 6)), 1.0f, S.rock_dark);
}

// --- 'c': blocks; ground decorations; where the monsters come out --------------------------------------------------

// 'c': a block of rock broken square, its edges worn, a little crater on its top (on the night side, frosted).
void merc_block(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.08f * hs(cx, cz, 61);
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.1f, S.block);
  jitter(mb, p.v0, 0.025f, h);
  outline(mb, p, 0.035f, S.outline);
  place(mb, p, c, yaw, 1.0f);
  box5(mb, c + v3(-0.36f, CRATE_H - 0.02f, -0.36f), c + v3(0.36f, CRATE_H + 0.015f, 0.36f), S.block_top);
  crater_decal(mb, c + v3(0.08f, CRATE_H + 0.0f, -0.05f), 0.22f, S.block_top, 7);
  if (kind_of(S) == K_TERMINATORE && night_at(c.x, c.z)) glints(mb, c + v3(0, CRATE_H + 0.01f, 0), 0.3f, 3, h, FROST, FROST_BLUE);
}

// A crack in the floor: a jagged dark line.
void floor_crack(MeshBuilder* mb, Vec3 at, float len, float yaw, uint32_t h, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x), up = v3(0, 0.015f, 0);
  Vec3 a = at - f * (0.5f * len);
  for (int k = 0; k < 3; ++k) {
    const Vec3 b = a + f * (len / 3.0f) + sd * (0.12f * hs((int)h, k, 3));
    const float w = 0.03f + 0.02f * hf((int)h, k, 4);
    quad_f(mb, a - sd * w + up, a + sd * w + up, b + sd * (w * 0.6f) + up, b - sd * (w * 0.6f) + up, v3(0, 1, 0), col);
    a = b;
  }
}

// The fine lines of the smooth plains (the path of Le Rupi and of Caloris): the wrinkles of the old lava, bowed.
void plain_wrinkle(MeshBuilder* mb, Vec3 at, float yaw, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x);
  const Vec3 m = at + v3(0, 0.014f, 0);
  const Vec3 p0 = m - sd * 0.42f - f * 0.1f, p1 = m + f * 0.06f, p2 = m + sd * 0.42f - f * 0.1f;
  quad_f(mb, p0, p1, p1 + f * 0.05f, p0 + f * 0.04f, v3(0, 1, 0), col);
  quad_f(mb, p1, p2, p2 + f * 0.04f, p1 + f * 0.05f, v3(0, 1, 0), col);
}

void merc_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const uint32_t v = h % 8u;
  const int kd = kind_of(S);
  if (ccell == C_PATH) {
    if (kd == K_CAVITA) {                       // the floor of a hollow: its glitter
      glints(mb, at, 0.45f, 3, h, GLINT, GLINT_BLUE);
      if (v < 2) mb_disc(mb, at + v3(0, 0.013f, 0), 0.2f + 0.1f * hf((int)h, 2, 3), 6, lighten(S.path, 0.1f));
    } else if (v < 5) {
      plain_wrinkle(mb, at, (float)(h % 31u) * 0.2f, lighten(S.path, -0.1f));
    }
    return;
  }
  if (kd == K_TERMINATORE && night_at(at.x, at.z)) {   // the frost of the night side
    glints(mb, at, 0.5f, 3 + (int)(v & 1u), h, FROST, FROST_BLUE);
    if (v < 2) mb_disc(mb, at + v3(0, 0.013f, 0), 0.24f + 0.1f * hf((int)h, 2, 3), 6, lighten(style_night(B.L->style), 0.12f));
    return;
  }
  if (kd == K_CAVITA && v < 3) {
    hollow_patch(mb, S, at, 0.3f + 0.12f * hf((int)h, 2, 3), h);
    return;
  }
  if (v < 2) crater_decal(mb, at, 0.28f + 0.14f * hf((int)h, 2, 3), S.floor, 7);
  else if (v < 4) {
    pebble(mb, at, 1.1f, S.rock_dark);
    pebble(mb, at + v3(0.22f, 0, 0.1f), 0.7f, S.rock);
  } else if (v == 4) {
    floor_crack(mb, at, 0.9f, (float)(h % 31u) * 0.2f, h, lighten(S.floor, -0.3f));
  }
}

// Where the monsters come out: a dark pit in the floor with its rim of bright ejecta, and the sparks that crackle in it.
void merc_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const uint32_t h = hash2((int)(c.x * 4.0f), (int)(c.z * 4.0f), 77);
  mb_ring(mb, c + v3(0, 0.026f, 0), 0.3f, 0.56f, 9, lighten(S.floor, 0.14f));
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.03f, 0), 0.32f, 9, 0x0C0D12);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + hf((int)h, k, 3);
    const Vec3 p = c + v3(0.18f * d_cos(a), 0.035f, 0.18f * d_sin(a));
    quad_f(mb, p + v3(-0.04f, 0, 0), p + v3(0, 0, -0.06f), p + v3(0.04f, 0, 0), p + v3(0, 0, 0.06f), v3(0, 1, 0), k ? SPARK : SPARK_HOT);
  }
  unlit(mb, false);
  for (int j = 0; j < 4; ++j) {
    const float a = D_TWO_PI * (float)j / 4.0f + hf((int)h, j, 4);
    pebble(mb, c + v3(0.66f * d_cos(a), 0, 0.66f * d_sin(a)), 1.0f, S.rock_dark);
  }
}

// --- set pieces on the wall blocks ---------------------------------------------------------------------

// The old lander of Le Rupi (a block of 3 x 3 and more): a body of gold foil on four legs with their pads, the radiators,
// a dish and, over it all, its great white sunshade on its mast (on Mercury the sun is the danger), tilted towards the
// south where the sun was; the footprints of its explorers around it.
void lander(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0), hz = 0.5f * (r.z1 - r.z0), R = fminf(hx, hz);
  const Part p = part(mb);
  // four legs with their pads
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.785f;
    const Vec3 foot = v3((R - 0.15f) * d_cos(a), 0.04f, (R - 0.15f) * d_sin(a)), hip = v3(0.55f * d_cos(a), 1.0f, 0.55f * d_sin(a));
    pipe(mb, foot, hip, 0.06f, 0.05f, 5, METAL_DARK);
    mb_cylinder(mb, foot + v3(0, -0.04f, 0), 0.22f, 0.18f, 0.07f, 7, METAL);
  }
  // the body, its foil and its radiators
  mb_bevel_box(mb, v3(-0.75f, 0.95f, -0.65f), v3(0.75f, 1.75f, 0.65f), 0.06f, FOIL);
  mb_box(mb, v3(-0.77f, 1.05f, -0.4f), v3(-0.72f, 1.6f, 0.4f), METAL);
  mb_box(mb, v3(0.72f, 1.05f, -0.4f), v3(0.77f, 1.6f, 0.4f), METAL);
  mb_bevel_box(mb, v3(-0.55f, 1.75f, -0.45f), v3(0.55f, 1.95f, 0.45f), 0.04f, FOIL_DARK);
  // the mast and the sunshade: a wide white dish turned down, tilted
  pipe(mb, v3(0, 1.95f, 0), v3(0.1f, 2.6f, 0.15f), 0.05f, 0.04f, 5, METAL_DARK);
  outline(mb, p, 0.035f, S.outline);
  const Part q = part(mb);
  const int N = 12;
  const float SR = 0.9f * R;
  const int top = mb_vert(mb, v3(0, 0.22f, 0));
  int ring = mb->nv;
  for (int k = 0; k < N; ++k) mb_vert(mb, v3(SR * d_cos(D_TWO_PI * (float)k / (float)N), 0.0f, SR * d_sin(D_TWO_PI * (float)k / (float)N)));
  for (int k = 0; k < N; ++k) {
    mb_tri(mb, top, ring + (k + 1) % N, ring + k, (k & 1) ? SHIELD : SHIELD_SHADE);
    mb_tri(mb, top, ring + k, ring + (k + 1) % N, 0xA8A49C);     // its underside, in its own shade
  }
  place_xf(mb, q, xf_mul(xf_translate(v3(0.1f, 2.6f, 0.15f)), xf_mul(xf_rot_x(0.22f), xf_rot_z(-0.12f))));
  outline(mb, q, 0.03f, S.outline);
  // a dish on its side and the green light of the explorers
  const Part d = part(mb);
  mb_ellipsoid(mb, v3(0, 0, 0), v3(0.32f, 0.08f, 0.32f), 8, 2, METAL);
  pipe(mb, v3(0, -0.05f, 0), v3(0, -0.35f, 0), 0.03f, 0.03f, 4, METAL_DARK);
  place_xf(mb, d, xf_mul(xf_translate(v3(-0.6f, 2.25f, 0.5f)), xf_rot_x(-0.7f)));
  unlit(mb, true);
  mb_ellipsoid(mb, v3(0.4f, 1.5f, 0.66f), v3(0.07f, 0.07f, 0.03f), 5, 3, LAMP_GREEN);
  unlit(mb, false);
  place_xf(mb, p, xf_mul(xf_translate(r.mid + v3(0, S.block_y - 0.04f, 0)), xf_rot_y(0.2f * hs((int)h, 1, 2))));
  // the boot prints around it, on the free ground
  for (int k = 0; k < 3; ++k) {
    const float a = 1.3f + 2.1f * (float)k + 0.4f * hf((int)h, k, 3);
    const Vec3 at = r.mid + v3((hx + 0.7f) * d_cos(a), 0.0f, (hz + 0.7f) * d_sin(a));
    if (level_type_at(B.L, at.x, at.z) != C_FLOOR) continue;
    const Vec3 f = v3(d_cos(a + 1.4f), 0, d_sin(a + 1.4f)), s = v3(f.z, 0, -f.x);
    for (int j = 0; j < 4; ++j) {
      const Vec3 c = at + f * (0.34f * (float)j) + s * ((j & 1) ? 0.09f : -0.09f) + v3(0, 0.018f, 0);
      quad_f(mb, c - f * 0.11f - s * 0.04f, c - f * 0.11f + s * 0.04f, c + f * 0.1f + s * 0.05f, c + f * 0.1f - s * 0.05f, v3(0, 1, 0),
             lighten(S.floor, -0.16f));
    }
  }
}

// A megablock (any block of the plains): a great slab of rock thrown out of a crater, its faces broken, a small crater on
// its top, boulders at its foot; on the night side frosted.
void megablock(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.08f, hz = 0.5f * (r.z1 - r.z0) + 0.08f;
  const float H = 1.7f + 0.25f * r.shortest;
  const bool night = night_at(r.mid.x, r.mid.z + hz + 0.6f);
  const uint32_t col = night ? lighten(S.wall, -0.3f) : S.wall;
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-hx, -0.05f, -hz), v3(hx, H, hz), 0.28f, col);
  jitter(mb, p.v0, 0.12f, h);
  const int v1 = mb->nv;
  mb_bevel_box(mb, v3(-0.6f * hx, H - 0.1f, -0.55f * hz), v3(0.5f * hx, H + 0.35f, 0.5f * hz), 0.15f, lighten(col, 0.05f));
  jitter(mb, v1, 0.08f, h + 3u);
  outline(mb, p, 0.05f, S.outline);
  place(mb, p, r.mid + v3(0, S.block_y - 0.04f, 0), 0.15f * hs((int)h, 1, 2), 1.0f);
  crater_decal(mb, r.mid + v3(-0.1f * hx, H + 0.35f + S.block_y - 0.02f, -0.05f * hz), 0.3f, lighten(col, 0.05f), 8);
  if (night) glints(mb, r.mid + v3(0, H + 0.38f, 0), 0.4f * hx, 5, h, FROST, FROST_BLUE);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.6f + 0.4f * hs(r.bx, k, 9);
    const Vec3 at = r.mid + v3((hx + 0.35f) * d_cos(a), 0, (hz + 0.35f) * d_sin(a));
    if (level_type_at(B.L, at.x, at.z) == C_FLOOR) crag(mb, S, at, 0.45f + 0.15f * hf(r.bx, k, 8), h + (uint32_t)k, false, S.rock_dark);
  }
}

// A knob of Le Cavita' (any block): a rounded hill of light rock, its flanks eaten by the hollows (bright patches that
// glitter), a crystal or two.
void knob(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.25f, hz = 0.5f * (r.z1 - r.z0) + 0.25f;
  const float H = 1.75f + 0.3f * r.shortest;
  const Part p = part(mb);
  dome(mb, v3(0, -0.05f, 0), hx, H, hz, 10, 4, S.wall);
  jitter(mb, p.v0, 0.04f, h);
  outline(mb, p, 0.05f, S.outline);
  place(mb, p, r.mid + v3(0, S.block_y - 0.04f, 0), 0.0f, 1.0f);
  // the hollows on its flanks (on the dome, a little out of it) and the glitter
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.5f + 0.3f * hs((int)h, k, 6), t = 0.55f + 0.15f * hf((int)h, k, 7);
    const float x = hx * t * d_cos(a), z = hz * t * d_sin(a);
    const float y = dome_h(v3(0, -0.05f, 0), hx, H, hz, x, z);
    if (y < 0.0f) continue;
    const Vec3 c = r.mid + v3(x, y + S.block_y - 0.01f, z), n = normalize(v3(x / (hx * hx), (y + 0.05f) / (H * H), z / (hz * hz)));
    const Vec3 u = normalize(cross(n, v3(0, 1, 0.01f))), w = cross(n, u);
    const float rr = 0.32f + 0.1f * hf((int)h, k, 8);
    Vec3 pts[8];
    pts[0] = c + n * 0.03f;
    for (int j = 0; j < 7; ++j) {
      const float b = D_TWO_PI * (float)j / 6.0f;
      pts[j + 1] = c + n * 0.03f + u * (rr * d_cos(b)) + w * (0.8f * rr * d_sin(b));
    }
    fan_f(mb, pts, 8, n, S.path);
    unlit(mb, true);
    quad_f(mb, c + n * 0.05f + u * 0.06f, c + n * 0.05f + w * 0.05f, c + n * 0.05f - u * 0.06f, c + n * 0.05f - w * 0.05f, n, GLINT);
    unlit(mb, false);
  }
  crystal(mb, r.mid + v3(0.2f * hx, H * 0.9f + S.block_y, -0.1f * hz), normalize(v3(0.2f, 1.0f, 0.1f)), 0.7f, 0.1f, S.leaf0, S.leaf1);
}

// A spire of Caloris (any block): a tall pinnacle of layered rock rising well over the walls, darker bands of the old
// flows across it, broken into steps, its top sharp; boulders at its foot. The messenger lands at its foot.
void spire(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.5f * fminf(r.x1 - r.x0, r.z1 - r.z0) + 0.15f;
  const Part p = part(mb);
  const uint32_t band[5] = { S.wall_dark, S.wall, S.wall_band, S.wall, S.wall_band2 };
  float y = -0.05f, rr = R;
  for (int k = 0; k < 5; ++k) {                   // the layers, each a little narrower, set back
    const float hh = 0.74f - 0.05f * (float)k, r1 = rr * (k == 4 ? 0.0f : 0.86f);
    mb_cylinder(mb, v3(0.05f * hs((int)h, k, 3), y, 0.05f * hs((int)h, k, 4)), rr, r1, hh, 8, band[k]);
    y += hh;
    rr = r1 * 0.98f;
  }
  jitter(mb, p.v0, 0.07f, h);
  outline(mb, p, 0.05f, S.outline);
  place(mb, p, r.mid + v3(0, S.block_y - 0.04f, 0), (float)(h % 628u) * 0.01f, 1.0f);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.9f + 0.4f * hs(r.bx, k, 9);
    const Vec3 at = r.mid + v3((R + 0.3f) * d_cos(a), 0, (R + 0.3f) * d_sin(a));
    if (level_type_at(B.L, at.x, at.z) == C_FLOOR) crag(mb, S, at, 0.4f + 0.12f * hf(r.bx, k, 8), h + (uint32_t)k, false, S.rock_dark);
  }
}

void rupi_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.shortest >= 3.0f) lander(mb, S, r);
  else megablock(mb, S, r);
}

// --- edges of walls, platforms and cracks ----------------------------------------------------------------

// The scarps of Le Rupi: a cliff in steps (gradoni), a lit tread on every step, the scree at its foot, the plateau above.
void rupi_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.36f, ybot);
  pf_seg(p, 0.36f, 0.05f, lighten(S.floor, -0.12f));
  pf_seg(p, 0.27f, 0.5f, S.wall_dark);
  pf_seg(p, 0.19f, 0.54f, S.wall_band);
  pf_seg(p, 0.14f, 1.0f, S.wall);
  pf_seg(p, 0.07f, 1.04f, S.wall_band);
  pf_seg(p, 0.03f, 1.5f, S.wall_band2);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.36f, ybot, yh);
}

// The terminator: darker cliffs in steps, the treads catching the low light.
void terminatore_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.3f, ybot);
  pf_seg(p, 0.3f, 0.06f, lighten(S.floor, -0.14f));
  pf_seg(p, 0.2f, 0.62f, S.wall_dark);
  pf_seg(p, 0.13f, 0.66f, S.wall_band);
  pf_seg(p, 0.08f, 1.2f, S.wall);
  pf_seg(p, 0.03f, 1.24f, S.wall_band);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.3f, ybot, yh);
}

// The walls of the craters of Le Cavita': light rock, a bright band of the hollows eating into it, the rim rounded.
void cavita_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.24f, ybot);
  pf_seg(p, 0.24f, 0.06f, S.path);
  pf_seg(p, 0.16f, 0.4f, S.wall_dark);
  pf_seg(p, 0.1f, 0.48f, S.wall_band);
  pf_seg(p, 0.07f, 0.56f, lighten(S.path, 0.06f));
  pf_seg(p, 0.06f, 1.2f, S.wall);
  pf_seg(p, 0.03f, 1.42f, S.wall_band2);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.24f, ybot, yh);
}

// The rim of Caloris: layers of the old flows of the basin, brown and grey, a lit ledge halfway.
void caloris_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.26f, ybot);
  pf_seg(p, 0.26f, 0.06f, lighten(S.floor, -0.12f));
  pf_seg(p, 0.18f, 0.34f, S.wall_dark);
  pf_seg(p, 0.14f, 0.62f, S.wall_band2);
  pf_seg(p, 0.08f, 0.66f, S.wall_band);
  pf_seg(p, 0.06f, 1.12f, S.wall);
  pf_seg(p, 0.03f, 1.4f, S.wall_band2);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.26f, ybot, yh);
}

void merc_wall(Profile* p, const Style& S, float ybot, float yh) {
  switch (kind_of(S)) {
    case K_TERMINATORE: terminatore_wall(p, S, ybot, yh); break;
    case K_CAVITA: cavita_wall(p, S, ybot, yh); break;
    case K_CALORIS: caloris_wall(p, S, ybot, yh); break;
    default: rupi_wall(p, S, ybot, yh); break;
  }
}

// A terrace (the lower step of a scarp): a ledge of rock, its edge lit.
void merc_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.14f, ybot);
  pf_seg(p, 0.14f, 0.06f, lighten(S.floor, -0.12f));
  pf_seg(p, 0.08f, 0.62f, S.plat_side);
  pf_seg(p, 0.05f, 0.68f, S.plat_trim);
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.14f, ybot, yh);
}

// A crack in the rock: from the black bottom (a wide strip, so that the deep ground of the common code, the water of the
// cenotes, never shows) the dark walls close in going down, jagged, the pale lip of dust at the top.
void merc_pit(Profile* p, const Style& S, float yh) {
  const float yb = PIT_WATER_Y + 0.08f;
  pf_pt(p, 2.7f, yb);
  pf_seg(p, 0.7f, yb, 0x06070A, true);
  pf_seg(p, 0.5f, -1.7f, 0x101218, true);
  pf_seg(p, 0.36f, -1.2f, 0x22242A, true);
  pf_seg(p, 0.26f, -0.8f, lighten(S.wall_dark, -0.25f));
  pf_seg(p, 0.12f, -0.42f, S.wall_dark);
  pf_seg(p, 0.04f, -0.08f, S.bank);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// At the foot of the walls facing the map: the scree fallen from them; on the night side the frost, in Le Cavita' the
// hollows eating the foot of the walls.
void merc_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  const Vec3 mid = (p0 + p1) * 0.5f;
  if (outside_kind(key_world(mid.x + n.x * 0.6f, mid.z + n.z * 0.6f))) return;   // the side towards the landscape
  const int kd = kind_of(S);
  for (float t = 0.8f; t < len - 0.4f; t += 3.0f) {
    const Vec3 c = p0 + u * t + n * 0.42f;
    const uint32_t h = hash2((int)(c.x * 3.0f), (int)(c.z * 3.0f), 151);
    if ((h & 3u) == 0u) continue;
    if (level_type_at(B.L, c.x + n.x * 0.3f, c.z + n.z * 0.3f) != C_FLOOR) continue;
    if (kd == K_TERMINATORE && night_at(c.x + n.x * 0.3f, c.z + n.z * 0.3f)) {
      const Part p = part(mb);
      dome(mb, v3(0, -0.04f, 0), 0.32f, 0.12f, 0.6f, 6, 1, FROST_BLUE);
      place_xf(mb, p, xf_mul(xf_translate(c), xf_rot_y(d_atan2(u.x, u.z))));
      glints(mb, c, 0.35f, 2, h, FROST, FROST_BLUE);
      continue;
    }
    if (kd == K_CAVITA && (h & 3u) == 1u) {
      hollow_patch(mb, S, c, 0.34f, h);
      continue;
    }
    crag(mb, S, c, 0.28f + 0.14f * hf((int)h, 1, 2), h, false, (h & 4u) ? S.wall_dark : S.rock_dark);
    if ((h & 8u) != 0u) pebble(mb, c + u * 0.4f + n * 0.15f, 1.0f, S.rock_dark);
  }
}

// Along the lip of the cracks: dust heaped up and stones about to fall (on the night side, frost).
void merc_pit_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.4f) return;
  const Vec3 u = d * (1.0f / len);
  for (float t = 0.3f + 0.4f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.2f; t += 0.9f) {
    const Vec3 c = p0 + u * t - n * 0.2f;
    const uint32_t h = hash2((int)(c.x * 5.0f), (int)(c.z * 5.0f), 153);
    if (kind_of(S) == K_TERMINATORE && night_at(c.x, c.z)) {
      if (h % 2u == 0u) glints(mb, c, 0.2f, 2, h, FROST, FROST_BLUE);
      continue;
    }
    if (h % 4u == 0u) crag(mb, S, c + n * 0.12f, 0.3f + 0.1f * hf((int)h, 1, 2), h, false, S.rock_dark);   // over the edge
    else if (h % 4u == 1u) pebble(mb, c, 1.1f, S.rock_dark);
    else if (h % 4u == 2u) mb_disc(mb, c + v3(0, 0.012f, 0), 0.2f, 6, lighten(S.pave, 0.04f));
  }
}

// --- the distant landscape -----------------------------------------------------------------------------

// The black sky to the south, where the menus look (the character choice shows the horizon under the title): a wall of
// black far away with its stars, the distant ground against it, and the sun of Mercury, huge and white, with its corona
// (on the terminator half set on the horizon). Built only where the menus see it.
void merc_sky(const Style& S, bool setting, uint32_t ridge) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const float z = st.z + 104.0f;
  for (int k = -4; k < 4; ++k) {
    const float x0 = st.x + 24.0f * (float)k, x1 = x0 + 24.0f;
    if (!far_seen(0.5f * (x0 + x1), z, 14.0f)) continue;
    MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), z);
    unlit(mb, true);
    quad_f(mb, v3(x0, -4.0f, z), v3(x1, -4.0f, z), v3(x1, 26.0f, z), v3(x0, 26.0f, z), v3(0, 0, -1), SPACE);
    for (int i = 0; i < 14; ++i) {
      const float sx = x0 + 24.0f * hf(k, i, 851), sy = 4.0f + 16.0f * hf(k, i, 852), s = 0.14f + 0.18f * hf(k, i, 853);
      const uint32_t col = (i % 5) == 0 ? 0xFFE9B8 : ((i % 7) == 0 ? 0xB8D4FF : 0xF2F4FF);
      const float zz = z - 0.1f;
      quad_f(mb, v3(sx - s, sy, zz), v3(sx, sy - s, zz), v3(sx + s, sy, zz), v3(sx, sy + s, zz), v3(0, 0, -1), col);
    }
    // the distant ground: a jagged line of crater rims and scarps against the sky, and a nearer one a little darker
    for (int row = 0; row < 2; ++row) {
      const float zr = z - 6.0f - 10.0f * (float)row, top = row ? 0.9f : 1.5f;
      const uint32_t col = row ? lighten(ridge, -0.12f) : ridge;
      for (int i = 0; i < 6; ++i) {
        const float xa = x0 + 4.0f * (float)i, xb = xa + 4.0f;
        const float ya = 0.4f + top * hf(k * 6 + i, 3 + row, 871), yb = 0.4f + top * hf(k * 6 + i + 1, 3 + row, 871);
        quad_f(mb, v3(xa, -2.0f, zr), v3(xb, -2.0f, zr), v3(xb, yb, zr), v3(xa, ya, zr), v3(0, 0, -1), col);
      }
    }
    unlit(mb, false);
  }
  // the sun: huge, white, its corona fading into the black (rings of light); setting, its lower half under the horizon
  const Vec3 c = v3(st.x + 30.0f, setting ? 0.4f : 3.2f, z - 0.3f);
  if (!far_seen(c.x, z, 9.0f)) return;
  MeshBuilder* mb = scene_mb(c.x, z);
  unlit(mb, true);
  static const float RR[5] = { 9.5f, 7.6f, 6.2f, 5.0f, 4.4f };
  static const uint32_t RC[5] = { 0x161614, 0x3E3C36, 0x9C988C, SUN_RIM, SUN_DISC };
  for (int r = 0; r < 5; ++r) {
    Vec3 pts[22];
    pts[0] = c + v3(0, 0, -0.04f * (float)r);
    for (int k = 0; k < 21; ++k) {
      const float a = D_TWO_PI * (float)k / 20.0f;
      float y = RR[r] * d_sin(a);
      if (setting && c.y + y < -0.5f) y = -0.5f - c.y;     // under the horizon: cut flat (the ground hides it)
      pts[k + 1] = pts[0] + v3(RR[r] * d_cos(a), y, 0.0f);
    }
    fan_f(mb, pts, 22, v3(0, 0, -1), RC[r]);
  }
  unlit(mb, false);
}

// The plain of craters around the map: craters with their raised rims and low swells on the strip the play camera sees
// (few and cheap: they are part of the map's geometry), bigger ones far away where the menus and the end of the map look,
// boulders; with `hollow` the floors of the craters bright (Le Cavita').
void crater_plain(const Style& S, float crater_p, float crater_big, uint32_t hollow) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const uint32_t ground = S.out;
  for (int gz = -22; gz <= 22; ++gz)
    for (int gx = -14; gx <= 14; ++gx) {
      const float x = cx + (float)gx * 4.6f + 1.8f * hs(gx, gz, 801), z = cz + (float)gz * 4.6f + 1.8f * hs(gx, gz, 802);
      const float d = out_dist(x, z);
      const float r = 0.9f + crater_big * hf(gx, gz, 803) * hf(gx, gz, 806);
      if (d < 1.45f * r + 1.6f || hf(gx, gz, 804) > crater_p) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 60.0f || !far_seen(x, z, 1.5f * r))) continue;
      const float rr = strip ? r : r * 1.8f;
      crater_rim(scene_mb(x, z), x, z, rr, 0.12f + 0.06f * rr, ground, strip ? 8 : 12, hollow);
    }
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 6.5f + 2.6f * hs(gx, gz, 811), z = cz + (float)gz * 6.5f + 2.6f * hs(gx, gz, 812);
      const float d = out_dist(x, z);
      if (d < 3.0f || hf(gx, gz, 813) > 0.42f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 70.0f || !far_seen(x, z, 6.0f))) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t h = hash2(gx, gz, 814);
      if (h % 3u == 0u) {
        const float s = strip ? 2.5f : 6.0f;
        const float hgt = (strip ? 0.4f : 1.4f) * (0.6f + hf(gx, gz, 816));
        dome(mb, v3(x, -0.1f, z), s * (1.0f + hf(gx, gz, 815)), hgt, s * (0.7f + 0.6f * hf(gx, gz, 817)), 8, 2,
             lighten(ground, 0.04f * hs(gx, gz, 818)));
      } else if (strip) {
        crag(mb, S, v3(x, 0, z), 0.6f + 0.7f * hf(gx, gz, 819), h, false, S.rock);
      }
    }
}

// More craters on the floor of the map itself, bigger than the decorations: on a loose grid, only where all the cells
// under them are free ground (not on the night side: there the frost).
void map_craters(const Style& S, float p) {
  const Level* L = B.L;
  for (int gz = 0; gz * 3 < L->H; ++gz)
    for (int gx = 0; gx * 3 < L->W; ++gx) {
      if (hf(gx, gz, 821) > p) continue;
      const Vec3 c = cell_center(L, gx * 3 + 1, gz * 3 + 1) + v3(0.8f * hs(gx, gz, 822), 0, 0.8f * hs(gx, gz, 823));
      const float r = 0.55f + 0.75f * hf(gx, gz, 824);
      bool ok = true;
      for (int k = 0; k < 9 && ok; ++k) {
        const float x = c.x + r * (float)(k % 3 - 1), z = c.z + r * (float)(k / 3 - 1);
        ok = level_type_at(L, x, z) == C_FLOOR && !night_at(x, z);
      }
      if (ok) crater_decal(scene_mb(c.x, c.z), c, r, S.floor, 10);
    }
}

// Scarps far away: long cliffs in steps winding across the plain, where the menus and the end of the map look.
void far_scarps(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int k = 0; k < 6; ++k) {
    const float side = (k & 1) ? 1.0f : -1.0f;
    float x = cx - 70.0f + 25.0f * (float)k + 6.0f * hs(k, 1, 541), z = side > 0.0f ? cz + hz + 18.0f + 14.0f * hf(k, 2, 541) : cz - hz - 18.0f - 14.0f * hf(k, 2, 541);
    for (int s = 0; s < 6; ++s) {
      const float nx = x + 4.5f, nz = z + 1.6f * hs(k, s, 542);
      if (far_seen(0.5f * (x + nx), 0.5f * (z + nz), 4.0f) && !in_ring(x, z, 2.0f)) {
        MeshBuilder* mb = scene_mb(0.5f * (x + nx), 0.5f * (z + nz));
        const float H = 1.6f + 0.6f * hf(k, s, 543);
        const Vec3 f = v3(0, 0, side);   // the face of the scarp looks towards the map
        quad_f(mb, v3(x, -0.2f, z), v3(nx, -0.2f, nz), v3(nx, 0.5f * H, nz - side * 0.6f), v3(x, 0.5f * H, z - side * 0.6f), f * -1.0f + v3(0, 0.3f, 0),
               S.wall_dark);
        quad_f(mb, v3(x, 0.5f * H, z - side * 0.6f), v3(nx, 0.5f * H, nz - side * 0.6f), v3(nx, 0.55f * H, nz - side * 1.0f),
               v3(x, 0.55f * H, z - side * 1.0f), v3(0, 1, 0), S.wall_band);
        quad_f(mb, v3(x, 0.55f * H, z - side * 1.0f), v3(nx, 0.55f * H, nz - side * 1.0f), v3(nx, H, nz - side * 1.5f), v3(x, H, z - side * 1.5f),
               f * -1.0f + v3(0, 0.3f, 0), S.wall);
        quad_f(mb, v3(x, H, z - side * 1.5f), v3(nx, H, nz - side * 1.5f), v3(nx, H - 0.2f, nz - side * 6.0f), v3(x, H - 0.2f, z - side * 6.0f), v3(0, 1, 0),
               S.wall_top);
      }
      x = nx;
      z = nz;
    }
  }
}

void rupi_far(const Style& S) {
  crater_plain(S, 0.26f, 3.6f, 0);
  map_craters(S, 0.26f);
  far_scarps(S);
  merc_sky(S, false, 0x6E6A64);
}

// The night going on to the east of the map (Il Terminatore): the ground beyond the east wall, where the night side of the
// map touches it, a dark blue floor on the strip and beyond, with the frost glittering on it.
void night_beyond(const Style& S) {
  const uint32_t col = style_night(B.L->style);
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const float x0 = cx + hx + 0.02f;
  for (int s = 0; s < 22; ++s) {
    const float za = cz - hz - 6.0f + 4.0f * (float)s, zb = za + 4.0f;
    // the line of the terminator out there: it wanders a little west and east
    const float w0 = 1.2f + 1.0f * hf(s, 1, 551), w1 = 1.2f + 1.0f * hf(s + 1, 1, 551);
    for (int b = 0; b < 4; ++b) {
      const float xa = x0 + 3.0f * (float)b - (b ? 0.0f : w0 - 1.2f), xb = xa + 3.0f;
      if (!shown(0.5f * (xa + xb), 0.5f * (za + zb), 3.0f)) continue;
      MeshBuilder* mb = scene_mb(0.5f * (xa + xb), 0.5f * (za + zb));
      quad_f(mb, v3(xa - (b ? 0.0f : w1 - w0), 0.006f, zb), v3(xb, 0.006f, zb), v3(xb, 0.006f, za), v3(xa, 0.006f, za), v3(0, 1, 0), col);
      if (b < 3 && in_ring(0.5f * (xa + xb), 0.5f * (za + zb), 0.0f)) glints(mb, v3(0.5f * (xa + xb), 0.0f, 0.5f * (za + zb)), 1.3f, 3, hash2(s, b, 552),
                                                                     FROST, FROST_BLUE);
    }
  }
}

void terminatore_far(const Style& S) {
  crater_plain(S, 0.24f, 3.4f, 0);
  map_craters(S, 0.22f);
  night_beyond(S);
  merc_sky(S, true, 0x4E4C4A);
}

void cavita_far(const Style& S) {
  crater_plain(S, 0.34f, 3.8f, S.path);
  map_craters(S, 0.24f);
  merc_sky(S, false, 0x7A7E86);
}

// The rim of the basin of Caloris around the arena: terraces of rock that rise going out from the arena's wall (an ellipse
// that holds all of it), with boulders fallen on them; low to the south, where the rim is broken and the menus look out at
// the black sky and the sun.
void basin_rim(const Style& S) {
  const Level* L = B.L;
  int x0 = L->W, x1 = -1, z0 = L->H, z1 = -1;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx)
      if (L->cell[cz][cx] == C_WALL && B.blk_at[cz][cx] < 0) {
        x0 = cx < x0 ? cx : x0;
        x1 = cx > x1 ? cx : x1;
        z0 = cz < z0 ? cz : z0;
        z1 = cz > z1 ? cz : z1;
      }
  if (x1 < 0) return;
  const Vec3 a = ccenter(x0, z0), b = ccenter(x1, z1);
  const float ecx = 0.5f * (a.x + b.x), ecz = 0.5f * (a.z + b.z);
  float A = 0.5f * (b.x - a.x) + 0.5f, Bz = 0.5f * (b.z - a.z) + 0.5f, k2 = 1.0f;
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx) {
      if (L->cell[cz][cx] != C_WALL) continue;
      const Vec3 c = ccenter(cx, cz);
      for (int q = 0; q < 4; ++q) {
        const float u = (c.x + ((q & 1) ? 0.5f : -0.5f) - ecx) / A, w = (c.z + ((q & 2) ? 0.5f : -0.5f) - ecz) / Bz;
        k2 = fmaxf(k2, u * u + w * w);
      }
    }
  const float k = sqrtf(k2);
  A *= k;
  Bz *= k;
  const int N = 44, T = 4;
  const float depth = 1.8f, rise = 0.75f, base = WALL_H + 0.05f;
  for (int i = 0; i < N; ++i) {
    const float t0 = D_TWO_PI * (float)i / (float)N, t1 = D_TWO_PI * (float)(i + 1) / (float)N, tm = 0.5f * (t0 + t1);
    const float c0 = d_cos(t0), s0 = d_sin(t0), c1 = d_cos(t1), s1 = d_sin(t1);
    const float south = clampf((d_sin(tm) - 0.2f) / 0.65f, 0.0f, 1.0f);              // +z is south
    const float lift = 1.0f - 0.9f * south * south * (3.0f - 2.0f * south);
    auto P = [&](float extra, float c, float sn, float y) { return v3(ecx + (A + extra) * c, y, ecz + (Bz + extra) * sn); };
    MeshBuilder* mb = scene_mb(ecx + (A + 3.0f) * d_cos(tm), ecz + (Bz + 3.0f) * d_sin(tm));
    const Vec3 inward = v3(-(c0 + c1), 0, -(s0 + s1) * A / Bz);
    for (int t = 0; t < T; ++t) {
      const float r0 = 0.2f + depth * (float)t, r1 = r0 + depth, y = base * lift + rise * lift * (float)t, yt = y + rise * lift;
      const uint32_t riser = (t & 1) ? S.wall : S.wall_band2, tread = lighten(S.out, (t & 1) ? -0.03f : 0.03f);
      quad_f(mb, P(r0, c0, s0, y - 0.6f), P(r0, c1, s1, y - 0.6f), P(r0, c1, s1, yt), P(r0, c0, s0, yt), inward + v3(0, 0.15f, 0), riser);
      quad_f(mb, P(r0, c0, s0, yt), P(r0, c1, s1, yt), P(r1, c1, s1, yt), P(r1, c0, s0, yt), v3(0, 1, 0), tread);
    }
    const uint32_t h = hash2(i, 7, 861);
    if (h % 3u == 0u) {
      const int t = (int)((h >> 4) % (uint32_t)T);
      const float r = 0.2f + depth * ((float)t + 0.5f), y = base * lift + rise * lift * (float)(t + 1);
      crag(mb, S, P(r, d_cos(tm), d_sin(tm), y), 0.6f + 0.5f * hf(i, 7, 862), h, false, S.rock);
    }
  }
}

void caloris_far(const Style& S) {
  basin_rim(S);
  crater_plain(S, 0.14f, 3.0f, 0);
  map_craters(S, 0.3f);
  merc_sky(S, false, 0x5E544A);
}

// --- gates ---------------------------------------------------------------------------------------------

// A leaf of sunshield: a dark frame and the panels of white ceramic cloth that keep the sun out, quilted in squares, the
// strip of gold foil at the foot and a little round window.
void shield_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, len, -0.02f, 1.62f, 0.09f, S.gate, 0.02f, 0.035f);
  int k = 0;
  for (float s = 0.12f; s < len - 0.2f; s += 0.34f, ++k)          // the quilting of the cloth, a hair out of the panel
    for (int r = 0; r < 3; ++r)
      g.box(s, s + 0.3f, 0.52f + 0.36f * (float)r, 0.84f + 0.36f * (float)r, 0.1f, ((k + r) & 1) ? S.gate : SHIELD_SHADE, 0.0f, 0.0f);
  g.box(0.08f, len - 0.04f, 0.06f, 0.4f, 0.105f, FOIL, 0.0f, 0.0f);
  g.box(0.08f, len - 0.04f, 0.42f, 0.48f, 0.11f, S.gate_metal, 0.0f, 0.0f);
  g.box(len - 0.05f, len, -0.02f, 1.63f, 0.1f, S.gate_dark, 0.0f, 0.0f);
}

// A pylon beside the passage: a mast of dark metal on its foot of rock slabs, a little white sunshade on its top over the
// lamp.
void pylon(MeshBuilder* mb, const Style& S, Vec3 base) {
  const Part p = part(mb);
  const uint32_t h = hash2((int)(base.x * 3.0f), (int)(base.z * 3.0f), 41);
  mb_bevel_box(mb, v3(-0.4f, -0.02f, -0.38f), v3(0.4f, 0.4f, 0.38f), 0.06f, S.rock);
  jitter(mb, p.v0, 0.03f, h);
  mb_box(mb, v3(-0.14f, 0.4f, -0.14f), v3(0.14f, 2.0f, 0.14f), S.gate_dark);
  mb_box(mb, v3(-0.17f, 0.9f, -0.17f), v3(0.17f, 1.0f, 0.17f), S.gate_metal);
  mb_box(mb, v3(-0.17f, 1.55f, -0.17f), v3(0.17f, 1.65f, 0.17f), S.gate_metal);
  pipe(mb, v3(0, 2.0f, 0), v3(0, 2.35f, 0), 0.03f, 0.03f, 4, METAL_DARK);
  outline(mb, p, 0.04f, S.outline);
  // the sunshade: a little white cone turned down
  const int top = mb_vert(mb, base + v3(0, 2.52f, 0));
  const int ring = mb->nv;
  for (int k = 0; k < 8; ++k) mb_vert(mb, base + v3(0.42f * d_cos(D_TWO_PI * (float)k / 8.0f), 2.32f, 0.42f * d_sin(D_TWO_PI * (float)k / 8.0f)));
  for (int k = 0; k < 8; ++k) {
    mb_tri(mb, top, ring + (k + 1) % 8, ring + k, (k & 1) ? SHIELD : SHIELD_SHADE);
    mb_tri(mb, top, ring + k, ring + (k + 1) % 8, 0xA8A49C);
  }
  place(mb, p, base, 0.0f, 1.0f);
  unlit(mb, true);
  mb_ellipsoid(mb, base + v3(0, 2.16f, 0), v3(0.1f, 0.1f, 0.1f), 6, 3, LAMP);
  unlit(mb, false);
}

// --- moving objects ------------------------------------------------------------------------------------

// '*': a heap of stones, broken rock and dust (in Le Cavita' a cluster of glittering crystals on its bright crust).
void merc_bush(MeshBuilder* mb, const Style& S) {
  if (kind_of(S) == K_CAVITA) {
    const Part p = part(mb);
    dome(mb, v3(0, 0, 0), 0.44f, 0.14f, 0.42f, 7, 1, S.bush1);
    outline(mb, p, 0.03f, S.bush_line);
    for (int k = 0; k < 7; ++k) {
      const float a = 0.9f * (float)k + 0.3f, lean = 0.25f + 0.35f * hf(k, 3, 7), rr = k == 0 ? 0.0f : 0.16f;
      const Vec3 d = k == 0 ? v3(0, 1, 0) : normalize(v3(lean * d_cos(a), 1.0f, lean * d_sin(a)));
      crystal(mb, v3(rr * d_cos(a), 0.05f, rr * d_sin(a)), d, (k == 0 ? 0.75f : 0.4f + 0.3f * hf(k, 4, 7)), k == 0 ? 0.09f : 0.065f, S.bush0,
              S.bush_flower);
    }
    return;
  }
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.5f, 0.12f, 0.46f, 7, 1, S.bush1);
  for (int k = 0; k < 5; ++k) {
    const float a = 1.3f * (float)k + 0.4f, rr = k == 0 ? 0.0f : 0.24f;
    const Part q = part(mb);
    const float s = k == 0 ? 0.32f : 0.2f + 0.05f * (float)(k & 1);
    mb_ellipsoid(mb, v3(0, s * 0.6f, 0), v3(s, s * 0.8f, s * 0.9f), 5, 3, (k & 1) ? S.bush0 : lighten(S.bush0, -0.08f));
    jitter(mb, q.v0, 0.04f, 31u + (uint32_t)k);
    place(mb, q, v3(rr * d_cos(a), k == 0 ? 0.05f : 0.0f, rr * d_sin(a)), a, 1.0f);
  }
  outline(mb, p, 0.03f, S.bush_line);
}

// '"': blades of rock broken by the cold and the heat, standing tall enough to hide whoever is behind them (in Le Cavita'
// tall crystals).
void merc_grass(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.12f, 0.46f, 7, 1, S.bush1);
  outline(mb, p, 0.03f, S.bush_line);
  const bool cav = kind_of(S) == K_CAVITA;
  for (int k = 0; k < 6; ++k) {
    const float a = 2.4f * (float)k + 0.3f, rr = 0.08f + 0.26f * hf(k, 7, 2);
    const Vec3 d = normalize(v3(0.22f * d_cos(a), 1.0f, 0.22f * d_sin(a)));
    const float len = 0.85f + 0.45f * hf(k, 7, 3);
    if (cav) crystal(mb, v3(rr * d_cos(a), 0.03f, rr * d_sin(a)), d, len, 0.055f, S.bush0, S.bush_flower);
    else crystal(mb, v3(rr * d_cos(a), 0.0f, rr * d_sin(a)), d, len, 0.09f, (k & 1) ? S.bush0 : lighten(S.bush0, -0.1f), S.rock_dark);
  }
}

// 'x', 'X': a canister of supplies left by the explorers: a drum of silver foil on its ring, a little white sunshade over
// it, the band (green with the talisman inside).
void canister(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.38f, 0.38f, 0.08f, 8, METAL_DARK);
  mb_cylinder(mb, v3(0, 0.08f, 0), 0.33f, 0.33f, 0.62f, 8, METAL);
  pipe(mb, v3(0, 0.7f, 0), v3(0, 0.82f, 0), 0.04f, 0.04f, 4, METAL_DARK);
  outline(mb, p, 0.035f, S.outline);
  pipe(mb, v3(0, 0.3f, 0), v3(0, 0.44f, 0), 0.338f, 0.338f, 8, tal ? mark : FOIL);
  const int top = mb_vert(mb, v3(0, 0.98f, 0));
  const int ring = mb->nv;
  for (int k = 0; k < 8; ++k) mb_vert(mb, v3(0.46f * d_cos(D_TWO_PI * (float)k / 8.0f), 0.8f, 0.46f * d_sin(D_TWO_PI * (float)k / 8.0f)));
  for (int k = 0; k < 8; ++k) {
    mb_tri(mb, top, ring + (k + 1) % 8, ring + k, (k & 1) ? SHIELD : SHIELD_SHADE);
    mb_tri(mb, top, ring + k, ring + (k + 1) % 8, 0xA8A49C);
  }
  if (tal) {
    unlit(mb, true);
    mb_ellipsoid(mb, v3(0, 0.56f, 0.34f), v3(0.07f, 0.07f, 0.03f), 5, 3, mark);
    unlit(mb, false);
  }
}

// 'T': a spring pad: a plate of metal on its springs, the ring around it.
void spring_pad(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.48f, 0.44f, 0.08f, 10, S.tramp_body);
  outline(mb, p, 0.03f, S.outline);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.4f;
    pipe(mb, v3(0.28f * d_cos(a), 0.08f, 0.28f * d_sin(a)), v3(0.28f * d_cos(a), 0.14f, 0.28f * d_sin(a)), 0.06f, 0.06f, 4, METAL_DARK);
  }
  mb_cylinder(mb, v3(0, 0.12f, 0), 0.4f, 0.4f, 0.04f, 10, S.tramp_skin);
  unlit(mb, true);
  mb_ring(mb, v3(0, 0.165f, 0), 0.16f, 0.24f, 10, LAMP);
  unlit(mb, false);
}

// The alien coil (target of "abbatti"): a tripod of dark alien metal, a column wound with copper in its rings, the torus
// and the ball on top where the sparks are charged; the signs that pulse are the electric rings along the coil and the
// ball (unlit, in TARGET_GLOW).
const float COIL_TOP = 2.3f;
void coil_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    for (int k = 0; k < 3; ++k) {                  // the tripod
      const float a = D_TWO_PI * (float)k / 3.0f + 0.5f;
      pipe(mb, v3(0.55f * d_cos(a), 0.0f, 0.55f * d_sin(a)), v3(0.12f * d_cos(a), 0.62f, 0.12f * d_sin(a)), 0.08f, 0.06f, 5, S.target_stone);
      mb_cylinder(mb, v3(0.55f * d_cos(a), -0.02f, 0.55f * d_sin(a)), 0.14f, 0.1f, 0.06f, 6, ALIEN_HI);
    }
    mb_cylinder(mb, v3(0, 0.55f, 0), 0.26f, 0.2f, 0.18f, 8, ALIEN_HI);
    mb_cylinder(mb, v3(0, 0.7f, 0), 0.16f, 0.16f, 1.25f, 8, S.target_stone);
    for (int k = 0; k < 6; ++k)                     // the windings of copper
      mb_cylinder(mb, v3(0, 0.8f + 0.19f * (float)k, 0), 0.27f - 0.012f * (float)k, 0.27f - 0.012f * (float)k, 0.12f, 9,
                  (k & 1) ? S.target_band : COPPER_DARK);
    mb_cylinder(mb, v3(0, 1.95f, 0), 0.3f, 0.36f, 0.08f, 10, ALIEN_HI);   // the torus, as a flat ring
    mb_ellipsoid(mb, v3(0, COIL_TOP - 0.12f, 0), v3(0.2f, 0.2f, 0.2f), 8, 5, METAL);
    outline(mb, p, 0.045f, TARGET_INK);
    for (int k = 0; k < 6; ++k) {                   // the bright edges of the windings
      const float y = 0.92f + 0.19f * (float)k;
      mb_ring(mb, v3(0, y, 0), 0.24f, 0.28f - 0.012f * (float)k, 9, COPPER_HI);
    }
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) mb_ring(mb, v3(0, 0.95f + 0.36f * (float)k, 0), 0.29f, 0.35f, 9, col);
  mb_ring(mb, v3(0, 2.04f, 0), 0.36f, 0.46f, 10, col);
  mb_ellipsoid(mb, v3(0, COIL_TOP - 0.12f, 0), v3(0.12f, 0.12f, 0.12f), 6, 3, col);
  unlit(mb, false);
}

// The drill of "scorta": a robot on four wheels with their cleats (its body: a white box of the explorers with its gold
// band, the light at its front, a little white sunshade on its mast), the drill tower standing on it (its load: the motor
// and the drill bit with its spiral, swaying as it goes).
void drill(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.38f, 0.2f, -0.5f), v3(0.38f, 0.5f, 0.5f), 0.05f, SHIELD);
      mb_bevel_box(mb, v3(-0.4f, 0.24f, -0.52f), v3(0.4f, 0.3f, 0.52f), 0.02f, FOIL);
      for (int s = -1; s <= 1; s += 2)                // the axles
        for (int f = -1; f <= 1; f += 2)
          pipe(mb, v3(0.3f * (float)s, CART_WHEEL_Y, CART_WHEEL_Z * (float)f), v3((CART_WHEEL_X - 0.06f) * (float)s, CART_WHEEL_Y, CART_WHEEL_Z * (float)f),
               0.03f, 0.03f, 4, METAL_DARK);
      pipe(mb, v3(-0.28f, 0.5f, -0.36f), v3(-0.28f, 1.35f, -0.36f), 0.025f, 0.025f, 4, METAL_DARK);   // the mast
      outline(mb, p, 0.03f, S.outline);
      const int top = mb_vert(mb, v3(-0.28f, 1.48f, -0.36f));
      const int ring = mb->nv;
      for (int k = 0; k < 8; ++k)
        mb_vert(mb, v3(-0.28f + 0.42f * d_cos(D_TWO_PI * (float)k / 8.0f), 1.32f, -0.36f + 0.42f * d_sin(D_TWO_PI * (float)k / 8.0f)));
      for (int k = 0; k < 8; ++k) {
        mb_tri(mb, top, ring + (k + 1) % 8, ring + k, (k & 1) ? SHIELD : SHIELD_SHADE);
        mb_tri(mb, top, ring + k, ring + (k + 1) % 8, 0xA8A49C);
      }
      box5(mb, v3(-0.39f, 0.38f, -0.51f), v3(0.39f, 0.43f, 0.51f), HAZARD);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0.18f, 0.4f, 0.51f), v3(0.06f, 0.06f, 0.03f), 5, 3, LAMP_GREEN);
      mb_ellipsoid(mb, v3(-0.18f, 0.4f, 0.51f), v3(0.06f, 0.06f, 0.03f), 5, 3, LAMP);
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.08f, 0.22f, 0.22f), 8, 4, 0x3A3E44);
      for (int k = 0; k < 4; ++k) {                   // the cleats: they turn
        const float a = D_HALF_PI * (float)k;
        const Vec3 c = v3(0, 0.2f * d_cos(a), 0.2f * d_sin(a));
        mb_box(mb, c - v3(0.085f, 0.035f, 0.035f), c + v3(0.085f, 0.035f, 0.035f), 0x6A7078);
      }
      mb_cylinder(mb, v3(0.085f, -0.08f, 0), 0.08f, 0.08f, 0.0f, 6, METAL);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      // the drill tower: a lattice mast standing on the front of the body, the motor at its top, the drill bit with its
      // spiral hanging from the motor down in front of the robot, pointing at the ground where the ice is
      const Part p = part(mb);
      for (int k = 0; k < 4; ++k) {
        const float x = (k & 1) ? 0.12f : -0.12f, z = (k & 2) ? 0.42f : 0.18f;
        pipe(mb, v3(x, 0.0f, z), v3(x * 0.6f, 1.05f, 0.3f + (z - 0.3f) * 0.6f), 0.022f, 0.02f, 3, METAL_DARK);
      }
      for (int k = 0; k < 3; ++k) {                  // the rungs
        const float y = 0.25f + 0.28f * (float)k, w = 0.12f - 0.016f * (float)k;
        mb_box(mb, v3(-w, y, 0.17f), v3(w, y + 0.03f, 0.43f), METAL);
      }
      mb_bevel_box(mb, v3(-0.16f, 1.02f, 0.12f), v3(0.16f, 1.3f, 0.48f), 0.04f, HAZARD);       // the motor
      outline(mb, p, 0.025f, S.outline);
      const Part q = part(mb);
      mb_cylinder(mb, v3(0, 0, 0), 0.03f, 0.03f, 0.55f, 5, METAL);                           // the shaft
      mb_cylinder(mb, v3(0, 0.55f, 0), 0.12f, 0.0f, 0.38f, 8, METAL);                        // the bit
      for (int k = 0; k < 3; ++k) mb_ring(mb, v3(0, 0.6f + 0.1f * (float)k, 0), 0.03f, 0.13f - 0.035f * (float)k, 8, COPPER);
      outline(mb, q, 0.02f, S.outline);
      place_xf(mb, q, xf_mul(xf_translate(v3(0, 1.02f, 0.62f)), xf_rot_x(D_PI)));
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0, 1.18f, 0.49f), v3(0.05f, 0.05f, 0.02f), 5, 3, SPARK);
      unlit(mb, false);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

// The palette rows follow the order of Style (level_look.h): ground (floor, path: the smooth plains, the hollows of Le
// Cavita'; bed, dirt under the rocks and the coils, water (none on Mercury: dark), the outside, out2, pave: the lip of the
// cracks), foam and bank, walls (the scarps, the walls of the craters, the rim of Caloris), platforms (the terraces at the
// foot of the scarps), objects (trunk and leaves: the pinnacles; the crystals in Le Cavita'), gates, the outline; then the
// parameters and the hooks, the same for the four styles.
#define MERCURIO_HOOKS                                                                                                 \
  pinnacle, merc_rock_cell, merc_low_wall, merc_block, NULL, merc_deco, merc_spawn

// The air of Mercury (StyleAir): the black sky (not 0: that is the blue one) that whitens towards the white of the flare,
// no veil, the common colours of what burns, dark shadows (the stone tone of the common code is lighter than the floor of
// the night), the dark blue shade of the sun with its softer edge, the floor of the perpetual shade.
#define MERCURIO_AIR(SKY_BOT, SHADE, SOFT, NIGHT) { 0x05060A, SKY_BOT, 0, 0, 0, 0, 0, 0, true, SHADE, SOFT, NIGHT, 0xF4F2EA }

const Style LOOK_RUPI = {
  { MUS_RUPI, 2.6f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x16181E, 0x1C2846, 0x36425C, 0) },
  // Le Rupi: the grey rock of Mercury, a little warm, the smooth plains lighter; the scarps in steps, their treads lit,
  // the plateau over them lighter still.
  0x9A958E, 0xA8A39B, 0x8C8882, 0x827E78, 0x2A2C32, 0x1A1B20, 0x948F88, 0x8A857E, 0xB4AFA6, 0.06f, 0.06f,
  0xE8E4DC, 0x5A5752,
  0x7A766F, 0x9A958D, 0x4E4B47, 0x8E8981, 0x66625C, 0xA29D95, 0x3A3835, 0.32f,
  0x76726C, 0x928E86, 0x5E5A55, 0.2f,
  0x7A766F, 0x5A5652, 0x9A958E, 0x86827B, 0x2A2826,
  0x8A857E, 0x5E5B57, 0x2A2826,
  0x9C9790, 0xB2ADA5,
  0x847F79, 0xA29D95,
  0xE8E2D6, 0xD9A440, 0x3C6EC8,
  SHIELD, 0x34363C, 0xA8AEB8,
  0x1C1B1A,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  7.0f, 4, false, false, false, 0.08f, 0x76726C, 0x4A4744, false,
  0.0f, 0, 0x8E8A84, 0x6E6A65, 0x2A2826, 0, 0x4A4E56, 0xC8D0DC, ALIEN, COPPER, 0x3A3E4A,
  // hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece
  MERCURIO_HOOKS, rupi_piece,
  // wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing, landscape
  merc_wall, merc_plat, merc_pit, merc_wall_dressing, merc_pit_dressing, rupi_far,
  // gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target
  shield_leaf, pylon, NULL, merc_bush, merc_grass, canister, spring_pad, coil_target,
  // (0.7) den, escort
  NULL, drill,
};

const Style LOOK_TERMINATORE = {
  { MUS_TERMINATORE, 2.6f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x101420, 0x1A2242, 0x323C58, 0x3A4560) },
  // Il Terminatore: the darker rock of the line between the day and the night (the low light), the floor of the night side
  // dark blue (StyleAir::night), the scarps darker, the rocks of the night darker still and frosted (the hooks).
  0x86817A, 0x948F88, 0x78736D, 0x6E6A65, 0x2A2C32, 0x1A1B20, 0x7E7A73, 0x76716B, 0xA29D95, 0.06f, 0.06f,
  0xE8E4DC, 0x4E4B47,
  0x6A6661, 0x86827B, 0x423F3C, 0x7E7A73, 0x58554F, 0x928D85, 0x302E2C, 0.32f,
  0x68645F, 0x847F78, 0x524F4A, 0.2f,
  0x6A6661, 0x4C4946, 0x8A857E, 0x76726C, 0x222120,
  0x706C66, 0x504D49, 0x222120,
  0x7E7A74, 0x98938C,
  0x6E6A65, 0x88837C,
  0xE8E2D6, 0xD9A440, 0x3C6EC8,
  SHIELD, 0x34363C, 0xA8AEB8,
  0x161514,
  7.0f, 4, false, false, false, 0.08f, 0x66625D, 0x4A4744, false,
  0.0f, 0, 0x7C7872, 0x5E5A56, 0x222120, 0, 0x4A4E56, 0xC8D0DC, ALIEN, COPPER, 0x3A3E4A,
  MERCURIO_HOOKS, megablock,
  merc_wall, merc_plat, merc_pit, merc_wall_dressing, merc_pit_dressing, terminatore_far,
  shield_leaf, pylon, NULL, merc_bush, merc_grass, canister, spring_pad, coil_target,
  NULL, drill,
};

const Style LOOK_CAVITA = {
  { MUS_CAVITA, 2.6f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x16181E, 0x223052, 0x3E4C68, 0x2E3A56) },
  // Le Cavita': the light, bluish rock of the floors of the craters, the hollows (the path) bright bluish white, the walls
  // of the craters light with the hollows eating into them, the crystals white and pale blue (the leaves and the bushes);
  // the floor of the crater in the shade where the drill goes deep blue (StyleAir::night).
  0xA0A4AC, 0xC8D6E8, 0x949AA2, 0x8A9098, 0x2A2C32, 0x1A1B20, 0x9A9EA6, 0x9298A0, 0xBEC6D2, 0.05f, 0.05f,
  0xF0F4FA, 0x6A7078,
  0x8C929C, 0xB0B8C4, 0x5E646E, 0xA2AAB6, 0x7A808A, 0xBCC4D0, 0x3A3E46, 0.34f,
  0x8A909A, 0xA8B0BC, 0x6A7078, 0.22f,
  0x9AA2AE, 0x747C88, 0xE4F0FF, 0xB8D2F2, 0x2A2E36,
  0x9298A2, 0x6A707A, 0x2A2E36,
  0xA4AAB4, 0xC4CCD6,
  0x969CA6, 0xB4BCC6,
  0xE8E2D6, 0xD9A440, 0x3C6EC8,
  SHIELD, 0x34363C, 0xA8AEB8,
  0x1E2026,
  6.0f, 4, false, false, false, 0.08f, 0x8A9098, 0x4A4E56, false,
  0.0f, 0, 0xE8F2FF, 0x9AA2AE, 0x2A2E36, 0xB8D6FA, 0x4A4E56, 0xC8D0DC, ALIEN, COPPER, 0x3A3E4A,
  MERCURIO_HOOKS, knob,
  merc_wall, merc_plat, merc_pit, merc_wall_dressing, merc_pit_dressing, cavita_far,
  shield_leaf, pylon, NULL, merc_bush, merc_grass, canister, spring_pad, coil_target,
  NULL, drill,
};

const Style LOOK_CALORIS = {
  { MUS_CALORIS, 2.6f, N_("BOBINE %d/%d"), N_("TRIVELLA"), MERCURIO_AIR(0x16181E, 0x1C2846, 0x363E56, 0) },
  // Caloris: the warm brown-grey floor of the great basin, the smooth plains of its old lava lighter, the rim in layers of
  // brown and grey, the spires in bands, the ring ridges lighter on their crest.
  0x8E8478, 0x9C9286, 0x82786C, 0x786E63, 0x2A2C32, 0x1A1B20, 0x887E72, 0x7E746A, 0xA89E92, 0.06f, 0.06f,
  0xE8E4DC, 0x5A5249,
  0x7A6F64, 0x988D80, 0x4E453D, 0x8E8376, 0x66594D, 0xA89C8E, 0x352E29, 0.32f,
  0x766C61, 0x928779, 0x5E554B, 0.2f,
  0x7A6F64, 0x5A5148, 0x988D80, 0x847A6E, 0x2A2420,
  0x82786C, 0x5E554C, 0x2A2420,
  0x968C80, 0xB0A699,
  0x82786C, 0x9C9286,
  0xE8E2D6, 0xD9A440, 0x3C6EC8,
  SHIELD, 0x34363C, 0xA8AEB8,
  0x1E1A16,
  7.0f, 4, false, false, false, 0.08f, 0x786E63, 0x4A4744, false,
  0.0f, 0, 0x908678, 0x70675C, 0x2A2420, 0, 0x4A4E56, 0xC8D0DC, ALIEN, COPPER, 0x3A3E4A,
  MERCURIO_HOOKS, spire,
  merc_wall, merc_plat, merc_pit, merc_wall_dressing, merc_pit_dressing, caloris_far,
  shield_leaf, pylon, NULL, merc_bush, merc_grass, canister, spring_pad, coil_target,
  NULL, drill,
};

#undef MERCURIO_AIR
#undef MERCURIO_HOOKS

}  // namespace mapstyle

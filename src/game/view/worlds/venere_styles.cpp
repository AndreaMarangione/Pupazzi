// (0.9) The look of the maps of Venus: the styles Le Cupole (the pancake domes of lava), Baltis Vallis (the
// longest channel of lava of the solar system), Maxwell Montes (the highest mountains of Venus, with the "metal
// snow" on their tops) and the caldera of Maat Mons (Maat, the arena of the lava dragon), with their palettes,
// parameters and hooks (level_look.h), and the air of Venus (StyleAir: the yellow, dense sky, the warm veil, the
// colours of the lava, of the acid and of the crust). Registered in worlds/styles.cpp.
//
// What says "Venus" from the play camera: plates of basalt under an orange light, cracks where the lava still
// glows, crusts and crystals of yellow sulfur, fumaroles breathing pale fumes; the pancake domes, wide and low
// with their summit pit and their cracked tops, on the plain of Le Cupole; the channel of lava between its
// layered levees, its bridges of basalt and its tumuli (Baltis Vallis); light rock, crags and peaks with the
// "metal snow" that glitters on the heights, lakes of green acid in the valleys (Maxwell Montes); the black and
// red caldera of Maat Mons, its walls of lava with the seams still glowing, under a reddened sky. The targets of
// "abbatti" are chimneys of sulfur that smoke, the escort of "scorta" is a probe balloon with its gondola that
// floats along its rails; the crates are landers of the old Venera probes. Beyond the border the plain with its
// domes, the channel that goes on and gets lost in the distance, the mountains, the rim of the caldera with its
// smoke; far to the south, where the menus look, the thick yellow clouds with the sun a pale glow in them.
// Lava, acid and crust are drawn by the common view (level_mesh.cpp, game_draw.cpp) in the colours of StyleAir:
// orange-yellow lava (never the red of the marks of the blows), bright green acid, crust much darker than the
// floor with its black cracks.
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the balloon's pieces
#include "engine/audio.h"
#include "engine/lang.h"
#include <string.h>

namespace mapstyle {
extern const Style LOOK_CUPOLE, LOOK_VALLIS, LOOK_MAXWELL, LOOK_MAAT;
}

namespace {

using namespace mapstyle;

enum { K_CUPOLE = 0, K_VALLIS, K_MAXWELL, K_MAAT };
int kind_of(const Style& S) {
  return &S == &LOOK_VALLIS ? K_VALLIS : (&S == &LOOK_MAXWELL ? K_MAXWELL : (&S == &LOOK_MAAT ? K_MAAT : K_CUPOLE));
}

// Glowing colours (unlit): the lava in the cracks (orange-yellow: never the red of the marks), the sulfur that
// catches the light, the glints of the metal snow, the fumes; the metal and the paint of the probes.
const uint32_t LAVA = 0xFF9024, LAVA_HOT = 0xFFC850, LAVA_DIM = 0xC85A1C;
const uint32_t SULFUR = 0xE8C832, SULFUR_HI = 0xFFEE7A, SULFUR_DARK = 0xA88A22;
const uint32_t SNOW = 0xDCE4EC, SNOW_SHADE = 0xA8B6C8, GLINT = 0xFFFFFF, GLINT_BLUE = 0xCFE6FF;
const uint32_t FUME = 0xF2E8C4, FUME_SHADE = 0xD6C89A;
const uint32_t METAL = 0xC9CED6, METAL_DARK = 0x6E7480, FOIL = 0xD9A440, FOIL_DARK = 0xA8792A;
const uint32_t PAINT = 0xEEEAE2, HAZARD = 0xE8742A, LAMP = 0xFFC861, LAMP_GREEN = 0x7CF29A, TILE = 0x34363C, TILE_HI = 0x4C4F57;

// --- helpers --------------------------------------------------------------------------------------

// Knocks the vertices from v0 on out of shape by up to j (the faces stay joined): rocks, rubble.
void jitter(MeshBuilder* mb, int v0, float j, uint32_t h) {
  for (int i = v0; i < mb->nv; ++i) {
    mb->v[i].x += j * hs((int)h, i, 11);
    mb->v[i].y += 0.6f * j * hs((int)h, i, 12);
    mb->v[i].z += j * hs((int)h, i, 13);
  }
}

// A lump of basalt of size s at "at": low and wide (the rocks of Venus are plates and slabs more than
// boulders), knocked out of shape; a smaller stone leaning on it; outline only when detailed.
void lump(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed, uint32_t col) {
  const Part p = part(mb);
  const float k = 0.62f + 0.3f * hf((int)h, 1, 21);
  mb_ellipsoid(mb, v3(0, 0.22f * s * k, 0), v3(0.55f * s, 0.4f * s * k, 0.44f * s), 6, 3, col);
  jitter(mb, p.v0, 0.08f * s, h);
  if (detailed) {
    const int v1 = mb->nv;
    mb_ellipsoid(mb, v3(0.44f * s, 0.06f * s, 0.2f * s), v3(0.22f * s, 0.14f * s, 0.18f * s), 5, 2, S.rock_dark);
    jitter(mb, v1, 0.03f * s, h + 7u);
  }
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// A crack in the ground where the lava still glows: a jagged line of segments (unlit), the hot core inside.
void glow_crack(MeshBuilder* mb, Vec3 at, float len, float yaw, uint32_t h, uint32_t dim, uint32_t core) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x), up = v3(0, 0.016f, 0), up2 = v3(0, 0.02f, 0);
  unlit(mb, true);
  Vec3 a = at - f * (0.5f * len);
  for (int k = 0; k < 4; ++k) {
    const Vec3 b = a + f * (0.25f * len) + sd * (0.13f * hs((int)h, k, 3));
    const float w = 0.045f + 0.025f * hf((int)h, k, 4);
    quad_f(mb, a - sd * w + up, a + sd * w + up, b + sd * (w * 0.7f) + up, b - sd * (w * 0.7f) + up, v3(0, 1, 0), dim);
    quad_f(mb, a - sd * (w * 0.35f) + up2, a + sd * (w * 0.35f) + up2, b + sd * (w * 0.25f) + up2, b - sd * (w * 0.25f) + up2, v3(0, 1, 0),
           k == 1 ? LAVA_HOT : core);
    a = b;
  }
  unlit(mb, false);
}

// A crystal: a four-sided prism with its point, from b along dir (unit), len long and w thick, its faces in
// two tones (sulfur, the metal snow, the crystals of the caldera).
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

// A crust of sulfur on the ground at "at": a pale yellow patch with a few little crystals.
void sulfur_crust(MeshBuilder* mb, Vec3 at, float r, uint32_t h) {
  mb_disc(mb, at + v3(0, 0.013f, 0), r, 7, SULFUR_DARK);
  mb_disc(mb, at + v3(0.15f * r * hs((int)h, 1, 2), 0.018f, 0.15f * r * hs((int)h, 2, 2)), 0.62f * r, 6, SULFUR);
  for (int k = 0; k < 2; ++k) {
    const float a = 3.1f * (float)k + (float)(h % 5u);
    const Vec3 b = at + v3(0.45f * r * d_cos(a), 0.0f, 0.45f * r * d_sin(a));
    crystal(mb, b, normalize(v3(0.35f * d_cos(a), 1.0f, 0.35f * d_sin(a))), 0.12f + 0.08f * hf((int)h, k, 3), 0.03f, SULFUR, SULFUR_HI);
  }
}

// Glints of the metal snow (unlit): n little diamonds lying on a surface around "at" (radius r, height y).
void glints(MeshBuilder* mb, Vec3 at, float r, int n, uint32_t h) {
  unlit(mb, true);
  for (int k = 0; k < n; ++k) {
    const float a = 2.4f * (float)k + (float)(h % 7u), d = r * (0.2f + 0.8f * hf((int)h, k, 31));
    const Vec3 c = at + v3(d * d_cos(a), 0.012f + 0.01f * (float)(k & 1), d * d_sin(a));
    const float s = 0.035f + 0.025f * hf((int)h, k, 32);
    quad_f(mb, c + v3(-s, 0, 0), c + v3(0, 0, -s * 0.7f), c + v3(s, 0, 0), c + v3(0, 0, s * 0.7f), v3(0, 1, 0), (k & 1) ? GLINT : GLINT_BLUE);
  }
  unlit(mb, false);
}

// Puffs of fumes rising from "at" (unlit: the gas glows a little in the light of Venus), n of them, the lowest
// of radius r.
void fumes(MeshBuilder* mb, Vec3 at, float r, int n, uint32_t h) {
  unlit(mb, true);
  float y = 0.2f * r;
  for (int k = 0; k < n; ++k) {
    const float rr = r * (1.0f + 0.35f * (float)k);
    const Vec3 c = at + v3(0.18f * (float)k * hs((int)h, k, 41), y + rr * 0.6f, 0.12f * (float)k * hs((int)h, k, 42));
    mb_ellipsoid(mb, c, v3(rr, rr * 0.7f, rr), 6, 3, (k & 1) ? FUME_SHADE : FUME);
    y += rr * 1.1f;
  }
  unlit(mb, false);
}

// A rounded rectangle (the outline of the domes and of the peaks): point k of n, half sizes hx, hz, round in
// its corners (a superellipse of exponent 4, with sqrtf: the same on every machine).
Vec3 squircle(int k, int n, float hx, float hz) {
  const float a = D_TWO_PI * (float)k / (float)n, c = d_cos(a), s = d_sin(a);
  return v3(hx * (c < 0.0f ? -1.0f : 1.0f) * sqrtf(fabsf(c)), 0.0f, hz * (s < 0.0f ? -1.0f : 1.0f) * sqrtf(fabsf(s)));
}

// --- 't': spikes of basalt, spatter pillars, crags with the metal snow, columns of obsidian ----------------

// Spike of basalt of the plains: a jagged blade of dark rock pushed up by the lava, leaning, a smaller one beside
// it, the yellow sulfur at its foot.
void basalt_spike(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  const int seg = detailed ? 5 : 4;
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.5f * s, 0.0f, 2.3f * s, seg, S.trunk);
  jitter(mb, p.v0, 0.07f * s, h);
  const int v1 = mb->nv;
  mb_cylinder(mb, v3(0.42f * s, -0.05f, 0.16f * s), 0.3f * s, 0.0f, 1.25f * s, seg, S.trunk_dark);
  jitter(mb, v1, 0.05f * s, h + 3u);
  mb_ellipsoid(mb, v3(0, 0.05f, 0), v3(0.62f * s, 0.2f * s, 0.55f * s), seg + 1, 2, S.rock_dark);
  place_xf(mb, p, xf_mul(xf_translate(at), xf_mul(xf_rot_y((float)(h % 628u) * 0.01f), xf_rot_z(0.14f * hs((int)h, 2, 3)))));
  if (detailed) {
    outline(mb, p, 0.035f, S.rock_line);
    sulfur_crust(mb, at + v3(-0.35f * s, 0, 0.3f * s), 0.32f * s, h);
  }
}

// Spatter pillar of the channel: lumps of lava thrown up and stuck one on the other while still soft, darker
// at the foot, a seam still glowing in one of them.
void spatter_pillar(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  float y = 0.0f, r = 0.55f * s;
  const int n = 3;
  for (int k = 0; k < n; ++k) {
    const float hh = (0.55f - 0.05f * (float)k) * s;
    const int v0 = mb->nv;
    mb_ellipsoid(mb, v3(0.06f * s * hs((int)h, k, 5), y + 0.5f * hh, 0.06f * s * hs((int)h, k, 6)), v3(r, 0.62f * hh, r * 0.92f), 6, 3,
                 (k & 1) ? S.trunk : (k ? S.leaf0 : S.trunk_dark));
    jitter(mb, v0, 0.05f * s, h + (uint32_t)k);
    y += hh * 0.86f;
    r *= 0.8f;
  }
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) {
    outline(mb, p, 0.035f, S.rock_line);
    glow_crack(mb, at + v3(0, 0.52f * s, 0.5f * s), 0.4f * s, D_HALF_PI, h, LAVA_DIM, LAVA);
  }
}

// Crag of Maxwell Montes: a spire of light rock in two or three steps, the metal snow on its top glittering.
void crag(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  const int seg = detailed ? 6 : 5;
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.62f * s, 0.42f * s, 0.9f * s, seg, S.trunk_dark);
  mb_cylinder(mb, v3(0.05f * s, 0.85f * s, 0), 0.42f * s, 0.26f * s, 0.9f * s, seg, S.trunk);
  mb_cylinder(mb, v3(0.08f * s, 1.7f * s, 0.02f * s), 0.27f * s, 0.0f, 0.75f * s, seg, S.leaf0);    // the snowy tip
  jitter(mb, p.v0, 0.06f * s, h);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.04f, S.rock_line);
  if (detailed) glints(mb, at + v3(0.06f * s, 1.75f * s, 0.05f * s), 0.22f * s, 3, h);
  if (detailed) lump(mb, S, at + v3(0.55f * s, 0, 0.38f * s), 0.45f * s, h + 5u, false, S.rock);
}

// Columns of obsidian of the caldera: a cluster of black prisms, the lava glowing in the cracks at their foot.
void obsidian(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  for (int k = 0; k < 4; ++k) {
    const float a = 1.7f * (float)k + 0.4f, rr = k == 0 ? 0.0f : 0.32f * s;
    const float hg = (k == 0 ? 2.5f : 1.1f + 0.6f * hf((int)h, k, 3)) * s;
    const Vec3 b = v3(rr * d_cos(a), -0.05f, rr * d_sin(a));
    mb_cylinder(mb, b, 0.25f * s, 0.18f * s, hg, 6, (k & 1) ? S.trunk : S.trunk_dark);
    mb_cylinder(mb, b + v3(0, hg, 0), 0.18f * s, 0.0f, 0.22f * s, 6, S.leaf0);
  }
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) {
    outline(mb, p, 0.035f, S.rock_line);
    glow_crack(mb, at + v3(0.1f, 0, 0.45f * s), 0.7f * s, 1.2f, h, LAVA_DIM, LAVA);
  }
}

void venus_tree(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  switch (kind_of(S)) {
    case K_VALLIS: spatter_pillar(mb, S, at, s, h, detailed); break;
    case K_MAXWELL: crag(mb, S, at, s, h, detailed); break;
    case K_MAAT: obsidian(mb, S, at, s, h, detailed); break;
    default: basalt_spike(mb, S, at, s, h, detailed); break;
  }
}

// --- 'o': rocks ---------------------------------------------------------------------------------------

// Plates of basalt tilted one on the other (the floor of the channel broke when the crust moved).
void tilted_plates(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  const Part p = part(mb);
  for (int k = 0; k < 3; ++k) {
    const Part q = part(mb);
    const float w = (0.5f - 0.1f * (float)k) * s, d = (0.42f - 0.06f * (float)k) * s;
    mb_box(mb, v3(-w, -0.06f, -d), v3(w, 0.1f * s, d), k == 1 ? S.rock : (k ? S.wall_band : S.rock_dark));
    place_xf(mb, q, xf_mul(xf_translate(v3(0.22f * s * (float)(k - 1), 0.18f * s * (float)k, 0.1f * s * hs((int)h, k, 3))),
                           xf_mul(xf_rot_y(0.8f * hs((int)h, k, 4)), xf_rot_z(0.35f * (float)(k - 1) + 0.15f * hs((int)h, k, 5)))));
  }
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  outline(mb, p, 0.035f, S.rock_line);
}

// Two slabs of rock on the ground, one leaning on the other (cheap: the rubble at the foot of the walls and of the
// set pieces).
void slabs(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  const Part p = part(mb);
  box5(mb, v3(-0.42f * s, -0.04f, -0.3f * s), v3(0.38f * s, 0.1f * s, 0.32f * s), S.rock_dark);
  const Part q = part(mb);
  box5(mb, v3(-0.3f * s, -0.04f, -0.24f * s), v3(0.3f * s, 0.08f * s, 0.24f * s), S.rock);
  place_xf(mb, q, xf_mul(xf_translate(v3(0.2f * s, 0.1f * s, 0.05f * s)), xf_rot_z(-0.35f)));
  place(mb, p, at, (float)((h >> 7) % 628u) * 0.01f, 1.0f);
}

// Boulder of light rock of the mountains, the metal snow on its top.
void snowy_boulder(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  lump(mb, S, at, s, h, true, (h & 4u) ? S.rock : lighten(S.rock, 0.06f));
  dome(mb, at + v3(0.04f * s, 0.34f * s, 0.0f), 0.3f * s, 0.07f * s, 0.25f * s, 6, 1, SNOW);
  glints(mb, at + v3(0.04f * s, 0.4f * s, 0.0f), 0.24f * s, 3, h);
}

// Volcanic bomb of the caldera: a lump of basalt cracked open, the lava still glowing in its cracks.
void lava_bomb(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  lump(mb, S, at, s, h, true, S.rock);
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = 2.1f * (float)k + (float)(h % 7u);
    const Vec3 o = at + v3(0.36f * s * d_cos(a), 0.22f * s, 0.3f * s * d_sin(a));
    const Vec3 t = v3(-d_sin(a), 0.0f, d_cos(a)) * (0.16f * s), up = v3(0, 0.13f * s, 0);
    quad_f(mb, o - t, o + t + up * 0.4f, o + t * 0.6f + up, o - t * 0.5f + up * 0.7f, v3(d_cos(a), 0.3f, d_sin(a)), k == 0 ? LAVA_HOT : LAVA);
  }
  unlit(mb, false);
}

void venus_rock_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.1f * hs(cx, cz, 41), 0, 0.1f * hs(cx, cz, 42));
  const float s = 1.12f + 0.2f * hs(cx, cz, 43);
  switch (kind_of(S)) {
    case K_VALLIS: tilted_plates(mb, S, at, s, h); return;
    case K_MAXWELL: snowy_boulder(mb, S, at, s, h); return;
    case K_MAAT: lava_bomb(mb, S, at, s, h); return;
    default:
      lump(mb, S, at, s, h, true, (h & 4u) ? S.rock : lighten(S.rock, 0.05f));
      if ((h >> 3) % 3u == 0u) lump(mb, S, at + v3(-0.38f, 0, 0.3f), 0.42f, h + 11u, false, S.rock_dark);
      else if ((h >> 3) % 3u == 1u) sulfur_crust(mb, at + v3(0.42f, 0, 0.34f), 0.24f, h);
      return;
  }
}

// --- '=': ropy ridges, levees, ridges of broken rock ---------------------------------------------------

// The mound of a cell reaches towards the cells next to it that are also ridges (or walls), so that they merge.
// Le Cupole and the caldera: a ridge of ropy lava (pahoehoe), its folds across it, the seam glowing in the
// caldera; Baltis Vallis: a levee of the channel, in layers; Maxwell Montes: a ridge of broken slabs of light
// rock with the metal snow.
void venus_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.2f);
  const float ex = (lw.w || lw.e) ? 0.8f : 0.6f, ez = (lw.n || lw.s) ? 0.8f : 0.6f;
  const float ox = (lw.e && !lw.w ? 0.12f : 0.0f) - (lw.w && !lw.e ? 0.12f : 0.0f);
  const float oz = (lw.s && !lw.n ? 0.12f : 0.0f) - (lw.n && !lw.s ? 0.12f : 0.0f);
  const int kd = kind_of(S);
  if (kd == K_VALLIS) {
    // a levee: two layers in steps, wider at the foot, along the run (and its arms to the north and south)
    const float x0 = lw.x0 - c.x, x1 = lw.x1 - c.x;
    const Part p = part(mb);
    tier(mb, x0 - 0.06f, -0.34f, x1 + 0.06f, 0.34f, 0.08f, -0.04f, 0.28f, S.low, lighten(S.low, 0.05f));
    tier(mb, x0 + 0.02f, -0.24f, x1 - 0.02f, 0.24f, 0.08f, 0.28f, LOW_H + 0.04f, S.wall_band, S.low_top);
    if (lw.n) {
      tier(mb, -0.34f, -0.5f, 0.34f, 0.0f, 0.08f, -0.04f, 0.28f, S.low, lighten(S.low, 0.05f));
      tier(mb, -0.24f, -0.5f, 0.24f, 0.0f, 0.08f, 0.28f, LOW_H + 0.04f, S.wall_band, S.low_top);
    }
    if (lw.s) {
      tier(mb, -0.34f, 0.0f, 0.34f, 0.5f, 0.08f, -0.04f, 0.28f, S.low, lighten(S.low, 0.05f));
      tier(mb, -0.24f, 0.0f, 0.24f, 0.5f, 0.08f, 0.28f, LOW_H + 0.04f, S.wall_band, S.low_top);
    }
    place(mb, p, c, 0.0f, 1.0f);
    outline(mb, p, 0.03f, S.outline);
    return;
  }
  if (kd == K_MAXWELL) {
    dome(mb, c + v3(ox, -0.05f, oz), ex, 0.2f, ez, 7, 1, lighten(S.low, -0.1f));
    for (int k = 0; k < 3; ++k) {
      const Vec3 at = c + v3(0.3f * hs(cx + k, cz, 7), 0.1f, 0.3f * hs(cx, cz + k, 8));
      lump(mb, S, at, 0.55f + 0.12f * hf(cx, cz, 9 + k), h + (uint32_t)k * 13u, false, k == 1 ? S.low_top : S.low);
    }
    dome(mb, c + v3(0.05f * hs(cx, cz, 4), 0.38f, 0.0f), 0.3f, 0.08f, 0.26f, 6, 1, SNOW);
    glints(mb, c + v3(0, 0.45f, 0), 0.25f, 2, h);
    return;
  }
  dome(mb, c + v3(ox, -0.06f, oz), ex + 0.1f, 0.18f, ez + 0.1f, 8, 1, lighten(S.low, -0.14f));
  dome(mb, c + v3(ox, -0.05f, oz), ex, LOW_H + 0.08f, ez, 8, 2, S.low);
  // the folds of the ropy lava across the ridge, bowed the way it flowed
  const bool along_x = lw.w || lw.e || !(lw.n || lw.s);
  for (int k = -1; k <= 1; ++k) {
    const float t = 0.28f * (float)k + 0.06f * hs(cx, cz, 10 + k);
    const Vec3 a = c + (along_x ? v3(t, 0, -0.42f) : v3(-0.42f, 0, t)), m = c + (along_x ? v3(t + 0.1f, 0, 0) : v3(0, 0, t + 0.1f));
    const Vec3 b = c + (along_x ? v3(t, 0, 0.42f) : v3(0.42f, 0, t));
    const float ya = 0.3f, ym = LOW_H + 0.1f, w = 0.035f;
    const Vec3 d = along_x ? v3(w, 0, 0) : v3(0, 0, w);
    quad_f(mb, a + v3(0, ya, 0) - d, a + v3(0, ya, 0) + d, m + v3(0, ym, 0) + d, m + v3(0, ym, 0) - d, v3(0, 1, 0), lighten(S.low, -0.22f));
    quad_f(mb, m + v3(0, ym, 0) - d, m + v3(0, ym, 0) + d, b + v3(0, ya, 0) + d, b + v3(0, ya, 0) - d, v3(0, 1, 0), lighten(S.low, -0.22f));
  }
  if (kd == K_MAAT) {   // the seam of the ridge glows
    unlit(mb, true);
    const Vec3 a = c + (along_x ? v3(-0.45f, LOW_H + 0.06f, 0.05f * hs(cx, cz, 5)) : v3(0.05f * hs(cx, cz, 5), LOW_H + 0.06f, -0.45f));
    const Vec3 b = c + (along_x ? v3(0.45f, LOW_H + 0.06f, 0.05f * hs(cx, cz, 6)) : v3(0.05f * hs(cx, cz, 6), LOW_H + 0.06f, 0.45f));
    const Vec3 d = along_x ? v3(0, 0, 0.04f) : v3(0.04f, 0, 0);
    quad_f(mb, a - d, b - d, b + d, a + d, v3(0, 1, 0), LAVA);
    unlit(mb, false);
  }
}

// --- 'c': blocks; ground decorations; where the monsters come out --------------------------------------

// 'c': a block of basalt with the cracks on its top (Le Cupole), in layers (Baltis Vallis), of light rock under
// the metal snow (Maxwell Montes), three columns of basalt cut flat (the caldera).
void venus_block(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.08f * hs(cx, cz, 61);
  const int kd = kind_of(S);
  const Part p = part(mb);
  if (kd == K_MAAT) {
    for (int k = 0; k < 3; ++k) {
      const float a = D_TWO_PI * (float)k / 3.0f + 0.3f;
      const Vec3 b = v3(0.22f * d_cos(a), -0.03f, 0.22f * d_sin(a));
      mb_cylinder(mb, b, 0.27f, 0.27f, CRATE_H + 0.03f, 6, (k & 1) ? S.block : lighten(S.block, -0.08f));
    }
    outline(mb, p, 0.035f, S.outline);
    place(mb, p, c, yaw, 1.0f);
    return;
  }
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.09f, S.block);
  jitter(mb, p.v0, 0.022f, h);
  outline(mb, p, 0.035f, S.outline);
  if (kd == K_VALLIS) {
    box5(mb, v3(-0.475f, 0.28f, -0.475f), v3(0.475f, 0.38f, 0.475f), S.wall_band);
    box5(mb, v3(-0.47f, 0.62f, -0.47f), v3(0.47f, 0.7f, 0.47f), S.wall_band2);
  }
  box5(mb, v3(-0.36f, CRATE_H - 0.02f, -0.36f), v3(0.36f, CRATE_H + 0.015f, 0.36f), kd == K_MAXWELL ? SNOW : S.block_top);
  place(mb, p, c, yaw, 1.0f);
  if (kd == K_CUPOLE) {
    for (int k = 0; k < 2; ++k) {             // the cracks on its top
      const float a = 0.9f * (float)k + 0.3f * hs(cx, cz, 62 + k);
      const Vec3 f = v3(d_cos(a), 0, d_sin(a)) * 0.3f, sd = v3(-d_sin(a), 0, d_cos(a)) * 0.025f, y = v3(c.x, CRATE_H + 0.02f, c.z);
      quad_f(mb, y - f - sd, y - f + sd, y + f + sd, y + f - sd, v3(0, 1, 0), lighten(S.block, -0.35f));
    }
  }
  if (kd == K_MAXWELL) glints(mb, c + v3(0, CRATE_H + 0.02f, 0), 0.3f, 3, h);
}

// The ropes of an old flow of smooth lava (the path of Le Cupole): three arcs bowed the way it flowed.
void lava_ropes(MeshBuilder* mb, Vec3 at, float yaw, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x);
  for (int k = 0; k < 3; ++k) {
    const Vec3 m = at + f * (0.22f * (float)(k - 1)) + v3(0, 0.014f, 0);
    const Vec3 p0 = m - sd * 0.32f - f * 0.08f, p1 = m + f * 0.05f, p2 = m + sd * 0.32f - f * 0.08f;
    quad_f(mb, p0, p1, p1 + f * 0.05f, p0 + f * 0.04f, v3(0, 1, 0), col);
    quad_f(mb, p1, p2, p2 + f * 0.04f, p1 + f * 0.05f, v3(0, 1, 0), col);
  }
}

// The seams between the slabs of basalt of a bridge or of a way of slabs: a cross of darker lines.
void slab_seams(MeshBuilder* mb, Vec3 at, uint32_t h, uint32_t col) {
  const float a = 0.3f * hs((int)h, 1, 2);
  const Vec3 f = v3(d_cos(a), 0, d_sin(a)) * 0.45f, sd = v3(-d_sin(a), 0, d_cos(a)) * 0.02f, y = v3(0, 0.014f, 0);
  quad_f(mb, at - f - sd + y, at - f + sd + y, at + f + sd + y, at + f - sd + y, v3(0, 1, 0), col);
  const Vec3 g = v3(-d_sin(a), 0, d_cos(a)) * 0.3f, gd = v3(d_cos(a), 0, d_sin(a)) * 0.02f, o = f * (0.3f * hs((int)h, 3, 4));
  quad_f(mb, at + o - gd + y, at + o + gd + y, at + o + g + gd + y, at + o + g - gd + y, v3(0, 1, 0), col);
}

void venus_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const uint32_t v = h % 8u;
  const int kd = kind_of(S);
  if (ccell == C_PATH) {
    switch (kd) {
      case K_CUPOLE: lava_ropes(mb, at, (float)(h % 31u) * 0.2f, lighten(S.path, -0.14f)); break;
      case K_MAXWELL:
        if (v < 4) glints(mb, at, 0.4f, 3, h);
        else pebble(mb, at, 0.8f, lighten(S.path, -0.12f));
        break;
      default: slab_seams(mb, at, h, lighten(S.path, -0.18f)); break;
    }
    return;
  }
  switch (kd) {
    case K_CUPOLE:
      if (v < 3) glow_crack(mb, at, 0.9f, (float)(h % 31u) * 0.2f, h, LAVA_DIM, LAVA);
      else if (v < 5) {
        pebble(mb, at, 1.1f, S.rock_dark);
        pebble(mb, at + v3(0.22f, 0, 0.1f), 0.7f, S.rock);
      } else if (v == 5) {
        sulfur_crust(mb, at, 0.28f, h);
      }
      return;
    case K_VALLIS:
      if (v < 3) {                             // a streak of the old flows, along the channel
        const Vec3 f = v3(0.1f * hs((int)h, 1, 3), 0, 1.0f) * 0.6f, sd = v3(0.05f, 0, 0);
        quad_f(mb, at - f - sd + v3(0, 0.013f, 0), at - f + sd + v3(0, 0.013f, 0), at + f + sd * 0.4f + v3(0, 0.013f, 0),
               at + f - sd * 0.4f + v3(0, 0.013f, 0), v3(0, 1, 0), lighten(S.floor, -0.12f));
      } else if (v < 5) {
        pebble(mb, at, 1.1f, S.rock_dark);
      } else if (v == 5) {
        glow_crack(mb, at, 0.7f, (float)(h % 31u) * 0.2f, h, LAVA_DIM, LAVA);
      }
      return;
    case K_MAXWELL:
      if (v < 3) {                             // a patch of the metal snow, glittering
        mb_disc(mb, at + v3(0, 0.012f, 0), 0.22f + 0.1f * hf((int)h, 2, 3), 6, SNOW);
        glints(mb, at, 0.25f, 2, h);
      } else if (v < 5) {
        pebble(mb, at, 1.1f, S.rock_dark);
        pebble(mb, at + v3(-0.2f, 0, 0.14f), 0.8f, S.rock);
      }
      return;
    default:
      if (v < 3) glow_crack(mb, at, 1.0f, (float)(h % 31u) * 0.2f, h, LAVA_DIM, LAVA);
      else if (v < 5) mb_disc(mb, at + v3(0, 0.012f, 0), 0.3f + 0.1f * hf((int)h, 2, 3), 7, lighten(S.floor, 0.1f));   // ash
      else if (v == 5) pebble(mb, at, 1.2f, S.rock_dark);
      return;
  }
}

// Where the monsters come out: a vent in the ground, dark, the glow of the lava deep down; around it a ring of
// sulfur (the plains, the channel), of the metal snow (the mountains), of scoria (the caldera).
void venus_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const uint32_t h = hash2((int)(c.x * 4.0f), (int)(c.z * 4.0f), 77);
  const int kd = kind_of(S);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.03f, 0), 0.32f, 9, 0x140A08);
  mb_disc(mb, c + v3(0, 0.034f, 0), 0.13f, 7, kd == K_MAAT ? LAVA_HOT : LAVA);
  unlit(mb, false);
  if (kd == K_MAXWELL) {
    mb_ring(mb, c + v3(0, 0.028f, 0), 0.32f, 0.52f, 9, SNOW);
    glints(mb, c, 0.55f, 4, h);
    return;
  }
  if (kd == K_MAAT) {
    mb_ring(mb, c + v3(0, 0.028f, 0), 0.32f, 0.52f, 9, lighten(S.floor, -0.25f));
    for (int j = 0; j < 5; ++j) {
      const float a = D_TWO_PI * (float)j / 5.0f + hf((int)h, j, 3);
      pebble(mb, c + v3(0.58f * d_cos(a), 0, 0.58f * d_sin(a)), 1.1f, lighten(S.floor, -0.3f));
    }
    return;
  }
  mb_ring(mb, c + v3(0, 0.028f, 0), 0.32f, 0.46f, 9, SULFUR_DARK);
  mb_ring(mb, c + v3(0, 0.03f, 0), 0.46f, 0.58f, 9, SULFUR);
}

// --- set pieces on the wall blocks ---------------------------------------------------------------------

// A pancake dome of Le Cupole (any block): a dome of thick lava that spread and set, wide and low, steep at its
// edge and flat on its top, its outline a rounded rectangle as big as the block (a little beyond the cells, so
// that it covers them); on its top the shallow summit pit, the fractures in rings and the radial cracks where the
// lava still glows; rubble at its foot.
void pancake(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.2f, hz = 0.5f * (r.z1 - r.z0) + 0.2f, rad = fminf(hx, hz);
  const float H = fminf(1.25f + 0.08f * r.shortest, 1.6f), pr = 0.34f * rad;
  const int N = 16;
  // the profile from the foot up, a rounded edge: inset from the outline and height; the last ring is the rim of
  // the summit pit
  const float PIN[5] = { 0.0f, 0.1f, 0.3f, 0.62f, rad - pr };
  static const float PY[5] = { -0.06f, 0.42f, 0.78f, 0.96f, 1.0f };
  const uint32_t PC[4] = { S.wall_dark, S.wall, S.wall_band, S.wall_top };
  const Part p = part(mb);
  int ring[5];
  for (int j = 0; j < 5; ++j) {
    ring[j] = mb->nv;
    for (int k = 0; k < N; ++k) {
      // between an ellipse and a rounded rectangle: round, yet it covers most of its cells
      const float ax = j == 4 ? pr * hx / rad : hx - PIN[j], az = j == 4 ? pr * hz / rad : hz - PIN[j];
      const float a = D_TWO_PI * (float)k / (float)N;
      const Vec3 q = squircle(k, N, ax, az) * 0.55f + v3(ax * d_cos(a), 0.0f, az * d_sin(a)) * 0.45f;
      mb_vert(mb, v3(q.x, PY[j] * H + (j == 3 ? 0.03f * hs((int)h, k, j) : 0.0f), q.z));
    }
  }
  for (int j = 0; j < 4; ++j)
    for (int k = 0; k < N; ++k) {
      const int k1 = (k + 1) % N;
      mb_quad(mb, ring[j] + k, ring[j + 1] + k, ring[j + 1] + k1, ring[j] + k1, PC[j]);
    }
  outline(mb, p, 0.05f, S.outline);
  // the summit pit: a shallow bowl in the middle of the top
  const int bottom = mb_vert(mb, v3(0, H - 0.16f, 0));
  for (int k = 0; k < N; ++k) mb_tri(mb, ring[4] + k, bottom, ring[4] + (k + 1) % N, lighten(S.wall_dark, -0.1f));
  // the fractures in a ring at the edge of the top (dark), the radial cracks that glow
  for (int k = 0; k < N; k += 2) {
    const Vec3 a = squircle(k, N, hx - 0.66f, hz - 0.66f), b = squircle(k + 1, N, hx - 0.66f, hz - 0.66f);
    const Vec3 sd = normalize(a) * 0.03f, y = v3(0, 0.965f * H + 0.012f, 0);
    quad_f(mb, a - sd + y, a + sd + y, b + sd + y, b - sd + y, v3(0, 1, 0), lighten(S.wall_top, -0.3f));
  }
  unlit(mb, true);
  const int nc = 5 + (int)(h % 3u);
  for (int k = 0; k < nc; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.4f * hf((int)h, k, 7)) / (float)nc;
    const Vec3 u = v3(d_cos(a), 0, d_sin(a)), sd = v3(-u.z, 0, u.x);
    Vec3 q0 = u * (pr * 1.05f);
    const float reach = (k & 1 ? 0.72f : 0.88f) * rad;
    for (int s = 0; s < 3; ++s) {
      const Vec3 q1 = u * (pr * 1.05f + (reach - pr) * (float)(s + 1) / 3.0f) + sd * (0.08f * hs((int)h, k * 3 + s, 8));
      const float w = 0.05f - 0.012f * (float)s;
      const float y = H + 0.016f;
      quad_f(mb, q0 - sd * w + v3(0, y, 0), q0 + sd * w + v3(0, y, 0), q1 + sd * (w * 0.7f) + v3(0, y, 0), q1 - sd * (w * 0.7f) + v3(0, y, 0),
             v3(0, 1, 0), s == 0 ? LAVA_HOT : (s == 1 ? LAVA : LAVA_DIM));
      q0 = q1;
    }
  }
  unlit(mb, false);
  place_xf(mb, p, xf_translate(r.mid + v3(0, S.block_y - 0.04f, 0)));
  // rubble at its foot, on the free ground
  for (int k = 0; k < 4; ++k) {
    const Vec3 q = squircle(k * 6 + (int)(h % 6u), 24, hx + 0.25f, hz + 0.25f);
    const Vec3 at = r.mid + q;
    if (level_type_at(B.L, at.x, at.z) == C_FLOOR) slabs(mb, S, at, 0.6f + 0.2f * hf(r.bx, k, 9), h + (uint32_t)k);
  }
}

// A tumulus of Baltis Vallis (any block): a mound the lava pushed up from below, its crust split open along its
// back, the lava glowing deep in the cleft; slabs fallen at its foot.
void tumulus(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.1f, hz = 0.5f * (r.z1 - r.z0) + 0.1f, H = 1.3f + 0.2f * r.shortest;
  const bool along_x = hx >= hz;
  const Part p = part(mb);
  for (int s = -1; s <= 1; s += 2) {          // the two halves of the split crust
    const Part q = part(mb);
    mb_ellipsoid(mb, v3(0, 0, 0), v3(along_x ? hx : hx * 0.55f, H, along_x ? hz * 0.55f : hz), 8, 3, (s < 0) ? S.wall : lighten(S.wall, 0.05f));
    jitter(mb, q.v0, 0.06f, h + (uint32_t)(s + 2));
    const Vec3 off = along_x ? v3(0, 0, 0.42f * hz * (float)s) : v3(0.42f * hx * (float)s, 0, 0);
    place_xf(mb, q, xf_mul(xf_translate(off + v3(0, -0.1f, 0)), along_x ? xf_rot_x(-0.12f * (float)s) : xf_rot_z(0.12f * (float)s)));
  }
  outline(mb, p, 0.045f, S.outline);
  unlit(mb, true);                              // the cleft, the lava deep in it
  const float L = (along_x ? hx : hz) * 0.8f;
  for (int k = 0; k < 4; ++k) {
    const float t0 = -L + 2.0f * L * (float)k / 4.0f, t1 = -L + 2.0f * L * (float)(k + 1) / 4.0f;
    const float w0 = 0.12f + 0.06f * hf((int)h, k, 3), w1 = 0.12f + 0.06f * hf((int)h, k + 1, 3), y = H * 0.82f - 0.12f;
    const Vec3 a = along_x ? v3(t0, y, 0) : v3(0, y, t0), b = along_x ? v3(t1, y, 0) : v3(0, y, t1);
    const Vec3 sa = along_x ? v3(0, 0, w0) : v3(w0, 0, 0), sb = along_x ? v3(0, 0, w1) : v3(w1, 0, 0);
    quad_f(mb, a - sa, a + sa, b + sb, b - sb, v3(0, 1, 0), (k & 1) ? LAVA : LAVA_HOT);
  }
  unlit(mb, false);
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.0f, 1.0f);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.7f + 0.4f * hs(r.bx, k, 9);
    const Vec3 at = r.mid + v3((hx + 0.25f) * d_cos(a), 0, (hz + 0.25f) * d_sin(a));
    if (level_type_at(B.L, at.x, at.z) == C_FLOOR) slabs(mb, S, at, 0.7f, h + (uint32_t)k);
  }
}

// A peak of Maxwell Montes (any block): a mountain of light rock rising well over the walls, its faces in light
// and in shade, a shoulder lower down, the metal snow on its summit glittering.
void peak(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.1f, hz = 0.5f * (r.z1 - r.z0) + 0.1f;
  const float H = 2.1f + 0.42f * r.shortest + 0.3f * hf(r.bx, r.bz, 6);
  const int N = 9;
  static const float RS[5] = { 1.04f, 0.84f, 0.6f, 0.36f, 0.14f };
  static const float RY[5] = { -0.05f, 0.3f, 0.56f, 0.78f, 0.93f };
  const Vec3 top = v3(0.15f * hx * hs((int)h, 1, 2), H, 0.12f * hz * hs((int)h, 2, 2));
  const Part p = part(mb);
  int ring[5];
  for (int j = 0; j < 5; ++j) {
    ring[j] = mb->nv;
    for (int k = 0; k < N; ++k) {
      const Vec3 q = squircle(k, N, hx * RS[j], hz * RS[j]);
      const float jag = j == 0 ? 0.0f : 0.2f * hs((int)h, k * 5 + j, 3);
      mb_vert(mb, top * (RY[j] * (j ? 1.0f : 0.0f)) + v3(q.x * (1.0f + jag), RY[j] * H, q.z * (1.0f + jag)));
    }
  }
  const int apex = mb_vert(mb, top);
  for (int j = 0; j < 4; ++j)
    for (int k = 0; k < N; ++k) {
      const int k1 = (k + 1) % N;
      // faces turned to the light (south-east) lighter, the others in shade; the snow from the third ring up
      const Vec3 mid = squircle(k, N, 1.0f, 1.0f) + squircle(k1, N, 1.0f, 1.0f);
      const bool lit = mid.x * 0.35f + mid.z * 0.4f > 0.0f;
      const uint32_t col = j >= 3 || (j == 2 && (k & 1)) ? (lit ? SNOW : SNOW_SHADE) : (lit ? S.wall : S.wall_dark);
      mb_quad(mb, ring[j] + k, ring[j + 1] + k, ring[j + 1] + k1, ring[j] + k1, col);
    }
  for (int k = 0; k < N; ++k) mb_tri(mb, ring[4] + k, ring[4] + (k + 1) % N, apex, SNOW);
  // a shoulder, a lower peak leaning on it
  const Part q = part(mb);
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.55f * fminf(hx, hz), 0.0f, 0.55f * H, 6, S.wall_band);
  jitter(mb, q.v0, 0.1f, h + 9u);
  place(mb, q, v3(0.55f * hx * (h & 1u ? 1.0f : -1.0f), 0.0f, 0.45f * hz), 0.3f, 1.0f);
  outline(mb, p, 0.05f, S.outline);
  place(mb, p, r.mid + v3(0, S.block_y - 0.04f, 0), 0.0f, 1.0f);
  glints(mb, r.mid + top * 0.86f + v3(0, S.block_y - 0.02f, 0), 0.35f * fminf(hx, hz), 5, h);
}

// A spatter cone of the caldera (any block): a little volcano of scoria, the lava in its mouth and running down
// a crack on its side.
void spatter_cone(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.55f * r.shortest + 0.25f, H = 0.75f * r.shortest + 0.6f;
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, -0.05f, 0), R, 0.38f * R, H, 9, S.wall);
  mb_cylinder(mb, v3(0, -0.05f, 0), R * 1.08f, R * 0.85f, 0.35f, 9, S.wall_dark);
  jitter(mb, p.v0, 0.06f, h);
  outline(mb, p, 0.045f, S.outline);
  unlit(mb, true);
  mb_disc(mb, v3(0, H - 0.04f, 0), 0.32f * R, 9, LAVA_HOT);
  mb_ring(mb, v3(0, H - 0.03f, 0), 0.32f * R, 0.38f * R, 9, LAVA);
  for (int k = 0; k < 4; ++k) {
    const float t0 = (float)k / 4.0f, t1 = (float)(k + 1) / 4.0f;
    const float r0 = 0.38f * R + (R - 0.38f * R) * t0, r1 = 0.38f * R + (R - 0.38f * R) * t1;
    const float a0 = 1.4f + 0.15f * hs((int)h, k, 3), a1 = 1.4f + 0.15f * hs((int)h, k + 1, 3);
    const Vec3 A = v3(r0 * d_cos(a0) * 1.01f, H - 0.05f - (H - 0.3f) * t0, r0 * d_sin(a0) * 1.01f);
    const Vec3 Bp = v3(r1 * d_cos(a1) * 1.01f, H - 0.05f - (H - 0.3f) * t1, r1 * d_sin(a1) * 1.01f);
    const Vec3 sd = v3(-d_sin(a0), 0, d_cos(a0)) * 0.06f;
    quad_f(mb, A - sd, A + sd, Bp + sd, Bp - sd, v3(d_cos(a0), 0.4f, d_sin(a0)), k & 1 ? LAVA : LAVA_HOT);
  }
  unlit(mb, false);
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.0f, 1.0f);
}

// --- edges of walls, platforms and chasms --------------------------------------------------------------

// Cliff of the plains: dark basalt in the thin layers of the flows one on the other, the rubble at its foot, the
// top worn round.
void cupole_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.24f, ybot);
  pf_seg(p, 0.24f, 0.05f, lighten(S.floor, -0.1f));
  pf_seg(p, 0.08f, 0.52f, S.wall_dark);
  pf_seg(p, 0.11f, 0.6f, S.wall_band);
  pf_seg(p, 0.05f, 1.0f, S.wall);
  pf_seg(p, 0.09f, 1.08f, S.wall_band2);
  pf_seg(p, 0.03f, 1.46f, lighten(S.wall, 0.04f));
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.24f, ybot, yh);
}

// The banks of the channel: bold layers of the old flows, red-brown, ochre and dark, a stratum glowing faintly
// low down where the lava still seeps.
void vallis_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.2f, ybot);
  pf_seg(p, 0.2f, 0.2f, S.wall_dark);
  pf_seg(p, 0.08f, 0.26f, 0x8A3A1E);
  pf_seg(p, 0.08f, 0.54f, S.wall_band2);
  pf_seg(p, 0.12f, 0.6f, S.wall_band);
  pf_seg(p, 0.06f, 0.9f, S.wall);
  pf_seg(p, 0.09f, 1.18f, S.wall_band);
  pf_seg(p, 0.03f, 1.48f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.2f, ybot, yh);
}

// Cliff of the mountains: light rock in steps, the metal snow along its top.
void maxwell_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.18f, ybot);
  pf_seg(p, 0.18f, 0.1f, S.wall_dark);
  pf_seg(p, 0.1f, 0.42f, S.wall);
  pf_seg(p, 0.12f, 0.48f, S.wall_band);
  pf_seg(p, 0.06f, 1.2f, lighten(S.wall, 0.06f));
  pf_seg(p, 0.07f, 1.3f, SNOW_SHADE);
  pf_seg(p, 0.0f, yh, SNOW);
  pf_hull(p, 0.045f, S.outline, 0.18f, ybot, yh);
}

// Wall of the caldera: black lava in flows piled one on the other, the seams still glowing red.
void maat_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.18f, ybot);
  pf_seg(p, 0.18f, 0.2f, S.wall_dark);
  pf_seg(p, 0.1f, 0.25f, 0x9A3014, true);
  pf_seg(p, 0.08f, 0.62f, S.wall);
  pf_seg(p, 0.12f, 0.68f, 0x7A2A18);
  pf_seg(p, 0.06f, 1.06f, S.wall_band2);
  pf_seg(p, 0.04f, 1.46f, S.wall);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.18f, ybot, yh);
}

void venus_wall(Profile* p, const Style& S, float ybot, float yh) {
  switch (kind_of(S)) {
    case K_VALLIS: vallis_wall(p, S, ybot, yh); break;
    case K_MAXWELL: maxwell_wall(p, S, ybot, yh); break;
    case K_MAAT: maat_wall(p, S, ybot, yh); break;
    default: cupole_wall(p, S, ybot, yh); break;
  }
}

// Terrace of slabs: a darker foot, a layer, the edge (on the mountains a lip of the metal snow).
void venus_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.1f, 0.12f, S.wall_dark);
  pf_seg(p, 0.06f, 0.36f, S.plat_side);
  pf_seg(p, 0.09f, 0.42f, S.plat_trim);
  pf_seg(p, 0.04f, 0.48f, S.wall_line, true);
  pf_seg(p, 0.04f, 0.7f, lighten(S.plat_side, 0.06f));
  pf_seg(p, kind_of(S) == K_MAXWELL ? 0.05f : 0.0f, yh, kind_of(S) == K_MAXWELL ? SNOW : S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// A chasm of ash: from the dark bottom (a wide strip, so that the deep ground of the common code never shows)
// the walls of grey ash and dark rock close in going down; deep down the faint red of the heat; at the top the
// crumbling lip.
void venus_pit(Profile* p, const Style& S, float yh) {
  const float yb = PIT_WATER_Y + 0.08f;
  pf_pt(p, 2.7f, yb);
  pf_seg(p, 0.66f, yb, 0x2A0E08, true);
  pf_seg(p, 0.46f, -1.7f, 0x4A1A0E, true);
  pf_seg(p, 0.32f, -1.15f, 0x2A2220, true);
  pf_seg(p, 0.15f, -0.5f, 0x5A524C);
  pf_seg(p, 0.04f, -0.08f, 0x8A827A);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// At the foot of the walls facing the map: slabs fallen from them; on the plains a crust of sulfur, on the
// mountains a drift of the metal snow, in the caldera the glow of the lava under the wall.
void venus_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  const Vec3 mid = (p0 + p1) * 0.5f;
  if (outside_kind(key_world(mid.x + n.x * 0.6f, mid.z + n.z * 0.6f))) return;   // the side towards the landscape
  const int kd = kind_of(S);
  for (float t = 0.9f; t < len - 0.5f; t += 3.4f) {
    const Vec3 c = p0 + u * t + n * 0.3f;
    const uint32_t h = hash2((int)(c.x * 3.0f), (int)(c.z * 3.0f), 151);
    if ((h & 3u) == 0u) continue;
    if (level_type_at(B.L, c.x + n.x * 0.4f, c.z + n.z * 0.4f) != C_FLOOR) continue;   // not over the lava, the paths
    if ((h & 3u) == 1u) {
      if (kd == K_MAAT) {
        glow_crack(mb, c + n * 0.1f, 0.8f, d_atan2(u.x, u.z), h, LAVA_DIM, LAVA);
        continue;
      }
      if (kd == K_MAXWELL) {
        const Part p = part(mb);
        dome(mb, v3(0, -0.04f, 0), 0.45f, 0.3f, 0.85f, 7, 1, SNOW);
        place_xf(mb, p, xf_mul(xf_translate(c + n * 0.05f), xf_rot_y(d_atan2(u.x, u.z))));
        glints(mb, c + n * 0.1f + v3(0, 0.2f, 0), 0.3f, 2, h);
        continue;
      }
      if (kd == K_CUPOLE) {
        sulfur_crust(mb, c + n * 0.1f, 0.34f, h);
        continue;
      }
    }
    if (kd == K_VALLIS) slabs(mb, S, c, 0.8f + 0.3f * hf((int)h, 1, 2), h);
    else lump(mb, S, c, 0.3f + 0.14f * hf((int)h, 1, 2), h, false, S.wall_dark);
  }
}

// Along the lip of the chasms: grey ash heaped up and slabs about to fall.
void venus_pit_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.4f) return;
  const Vec3 u = d * (1.0f / len);
  for (float t = 0.3f + 0.4f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.2f; t += 0.85f) {
    const Vec3 c = p0 + u * t - n * 0.2f;
    const uint32_t h = hash2((int)(c.x * 5.0f), (int)(c.z * 5.0f), 153);
    if (h % 3u == 0u) pebble(mb, c, 1.1f, S.rock_dark);
    else if (h % 3u == 1u) mb_disc(mb, c + v3(0, 0.012f, 0), 0.2f, 6, 0x8A827A);
  }
}

// --- the distant landscape -----------------------------------------------------------------------------

// The sky of Venus to the south, where the menus look (the character choice shows the horizon under the title):
// a wall far away in bands of thick cloud, pale near the horizon and deeper higher up, with the sun a pale glow
// in them and the distant ground against it (unlit, like the sky). Built only where the menus see it.
void venus_sky(const uint32_t* band, uint32_t sun, uint32_t ridge) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const float z = st.z + 104.0f;
  static const float BY[6] = { -4.0f, 2.0f, 4.2f, 6.6f, 9.4f, 30.0f };
  for (int k = -4; k < 4; ++k) {
    const float x0 = st.x + 24.0f * (float)k, x1 = x0 + 24.0f;
    if (!far_seen(0.5f * (x0 + x1), z, 14.0f)) continue;
    MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), z);
    unlit(mb, true);
    for (int b = 0; b < 5; ++b) {
      // the clouds in waves: the top edge of each band rises and falls
      const float ya = BY[b + 1] + (b < 4 ? 0.5f * hs(k, b, 881) : 0.0f), yb = BY[b + 1] + (b < 4 ? 0.5f * hs(k + 1, b, 881) : 0.0f);
      const float za = BY[b] + (b > 0 ? 0.5f * hs(k, b - 1, 881) : 0.0f), zb = BY[b] + (b > 0 ? 0.5f * hs(k + 1, b - 1, 881) : 0.0f);
      quad_f(mb, v3(x0, za, z), v3(x1, zb, z), v3(x1, yb, z), v3(x0, ya, z), v3(0, 0, -1), band[b]);
    }
    // the distant ground: a jagged line against the sky, and a nearer one a little darker
    for (int row = 0; row < 2; ++row) {
      const float zr = z - 6.0f - 10.0f * (float)row, top = row ? 1.0f : 1.6f;
      const uint32_t col = row ? lighten(ridge, -0.1f) : ridge;
      for (int i = 0; i < 6; ++i) {
        const float xa = x0 + 4.0f * (float)i, xb = xa + 4.0f;
        const float ya = 0.5f + top * hf(k * 6 + i, 3 + row, 871), yb = 0.5f + top * hf(k * 6 + i + 1, 3 + row, 871);
        quad_f(mb, v3(xa, -2.0f, zr), v3(xb, -2.0f, zr), v3(xb, yb, zr), v3(xa, ya, zr), v3(0, 0, -1), col);
      }
    }
    unlit(mb, false);
  }
  // the sun: a pale glow in the clouds, wide and soft
  const Vec3 c = v3(st.x - 30.0f, 7.8f, z - 0.3f);
  if (!far_seen(c.x, z, 6.0f)) return;
  MeshBuilder* mb = scene_mb(c.x, z);
  unlit(mb, true);
  for (int r = 0; r < 3; ++r) {
    Vec3 pts[18];
    const float rr = 4.2f - 1.3f * (float)r;
    pts[0] = c + v3(0, 0, -0.05f * (float)r);
    for (int k = 0; k < 17; ++k) pts[k + 1] = pts[0] + v3(rr * d_cos(D_TWO_PI * (float)k / 16.0f), 0.7f * rr * d_sin(D_TWO_PI * (float)k / 16.0f), 0.0f);
    fan_f(mb, pts, 18, v3(0, 0, -1), mix(band[3], sun, 0.35f + 0.3f * (float)r));
  }
  unlit(mb, false);
}

// A pancake dome far away on the plain at (x, z), of radius s: flat on top, steep at its rounded edge, its summit
// pit (lit, in the colours of the walls; or hazy and unlit when it is very far).
void far_dome(MeshBuilder* mb, float x, float z, float s, uint32_t side, uint32_t top, int seg) {
  mb_cylinder(mb, v3(x, -0.2f, z), s, 0.9f * s, 0.2f * s, seg, lighten(side, -0.06f));
  mb_cylinder(mb, v3(x, 0.0f, z), 0.9f * s, 0.7f * s, 0.14f * s, seg, side);
  dome(mb, v3(x, 0.14f * s, z), 0.7f * s, 0.04f * s, 0.7f * s, seg, 1, top);
  mb_disc(mb, v3(x, 0.185f * s, z), 0.22f * s, seg, lighten(top, -0.3f));
}

// The plain of Le Cupole around the map: domes, rocks and spikes on the strip; further away, where the menus look,
// the great domes on the plain, a river of lava winding across it and the fumes rising, the farthest domes in the
// haze under the yellow sky; the river of lava that comes from under the east wall goes on beyond it.
void cupole_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const uint32_t haze = 0xE8B060;
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -11; gx <= 11; ++gx) {
      const float x = cx + (float)gx * 7.5f + 2.8f * hs(gx, gz, 601), z = cz + (float)gz * 7.5f + 2.8f * hs(gx, gz, 602);
      const float d = out_dist(x, z);
      if (d < 3.0f || d > 100.0f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (hf(gx, gz, 603) > (strip ? 0.42f : 0.6f)) continue;
      if (!strip && !far_seen(x, z, 8.0f)) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t h = hash2(gx, gz, 604);
      if (strip) {
        if (h % 3u == 0u) far_dome(mb, x, z, 1.8f + 0.8f * hf(gx, gz, 605), S.wall, S.wall_top, 8);
        else if (h % 3u == 1u) basalt_spike(mb, S, v3(x, 0, z), 0.9f + 0.3f * hf(gx, gz, 606), h, false);
        else lump(mb, S, v3(x, 0, z), 0.8f + 0.6f * hf(gx, gz, 606), h, false, S.rock);
      } else if (d < 55.0f) {
        if (h % 4u == 3u) fumes(mb, v3(x, 0, z), 0.9f + 0.6f * hf(gx, gz, 606), 3, h);
        else far_dome(mb, x, z, 3.0f + 3.5f * hf(gx, gz, 605), mix(S.wall, haze, 0.2f), mix(S.wall_top, haze, 0.2f), 12);
      } else {
        unlit(mb, true);                         // hazy far away
        far_dome(mb, x, z, 6.0f + 6.0f * hf(gx, gz, 605), mix(S.wall, haze, 0.55f), mix(S.wall_top, haze, 0.5f), 12);
        unlit(mb, false);
      }
    }
  // a river of lava winding across the plain to the south, where the menus look
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + B.L->zones[0].start[k] * 0.25f;
  float rx = st.x + 26.0f, rz = st.z + 16.0f;
  for (int k = 0; k < 18; ++k) {
    const float nx = rx - 2.6f + 3.0f * d_sin(0.7f * (float)k), nz = rz + 5.0f;
    if (far_seen(0.5f * (rx + nx), 0.5f * (rz + nz), 3.0f) && !in_ring(rx, rz, 1.0f)) {
      MeshBuilder* mb = scene_mb(0.5f * (rx + nx), 0.5f * (rz + nz));
      const float w = 0.9f + 0.02f * (float)k;
      quad_f(mb, v3(rx - w - 0.8f, 0.01f, rz), v3(nx - w - 0.8f, 0.01f, nz), v3(nx + w + 0.8f, 0.01f, nz), v3(rx + w + 0.8f, 0.01f, rz), v3(0, 1, 0),
             style_crust(STYLE_CUPOLE));
      unlit(mb, true);
      quad_f(mb, v3(rx - w, 0.02f, rz), v3(nx - w, 0.02f, nz), v3(nx + w, 0.02f, nz), v3(rx + w, 0.02f, rz), v3(0, 1, 0), style_lava(STYLE_CUPOLE));
      quad_f(mb, v3(rx - 0.3f * w, 0.03f, rz), v3(nx - 0.3f * w, 0.03f, nz), v3(nx + 0.3f * w, 0.03f, nz), v3(rx + 0.3f * w, 0.03f, rz), v3(0, 1, 0),
             LAVA_HOT);
      unlit(mb, false);
    }
    rx = nx;
    rz = nz;
  }
  // the river of lava beyond the east wall, where the map's comes from (a ribbon that glows, its banks of crust)
  const Level* L = B.L;
  for (int cz2 = 1; cz2 + 1 < L->H; ++cz2) {
    if (L->cell[cz2][L->W - 2] != C_LAVA || L->cell[cz2 - 1][L->W - 2] == C_LAVA) continue;
    int n = 0;
    while (cz2 + n < L->H && L->cell[cz2 + n][L->W - 2] == C_LAVA) n++;
    const Vec3 a = ccenter(L->W - 1, cz2);
    const float w = 0.5f * (float)n;
    for (int s = 0; s < 6; ++s) {
      const float x0 = a.x + 0.45f + 2.0f * (float)s, x1 = x0 + 2.0f;
      const float zc0 = a.z - 0.5f + w + 0.6f * hs(s, cz2, 611), zc1 = a.z - 0.5f + w + 0.6f * hs(s + 1, cz2, 611);
      if (!in_ring(0.5f * (x0 + x1), zc0, 0.0f)) break;
      MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), zc0);
      quad_f(mb, v3(x0, 0.005f, zc0 - w - 0.6f), v3(x1, 0.005f, zc1 - w - 0.6f), v3(x1, 0.005f, zc1 + w + 0.6f), v3(x0, 0.005f, zc0 + w + 0.6f),
             v3(0, 1, 0), style_crust(STYLE_CUPOLE));
      unlit(mb, true);
      quad_f(mb, v3(x0, 0.01f, zc0 - w), v3(x1, 0.01f, zc1 - w), v3(x1, 0.01f, zc1 + w), v3(x0, 0.01f, zc0 + w), v3(0, 1, 0),
             style_lava(STYLE_CUPOLE));
      quad_f(mb, v3(x0, 0.015f, zc0 - 0.12f), v3(x1, 0.015f, zc1 - 0.12f), v3(x1, 0.015f, zc1 + 0.12f), v3(x0, 0.015f, zc0 + 0.12f), v3(0, 1, 0),
             LAVA_HOT);
      unlit(mb, false);
    }
    cz2 += n;
  }
  static const uint32_t BAND[5] = { 0xF4D888, 0xF0C870, 0xE8B456, 0xE0A040, 0xD8962E };
  venus_sky(BAND, 0xFFF8E0, 0xB88A58);
}

// The lava of the channel beyond the map, where it leaves it to the south and to the north: a ribbon that glows
// between its banks of crust and its levees, winding away until it is lost in the distance.
void channel_beyond(const Style& S, int row, float dir) {
  const Level* L = B.L;
  int x0 = -1, x1 = -1;
  for (int cx = 1; cx + 1 < L->W; ++cx)
    if (L->cell[row][cx] == C_LAVA) {
      if (x0 < 0) x0 = cx;
      x1 = cx;
    }
  if (x0 < 0) return;
  const Vec3 a = ccenter(x0, row), b = ccenter(x1, row);
  float xc = 0.5f * (a.x + b.x), z = a.z + dir * 0.5f;
  const float w = 0.5f * (b.x - a.x) + 0.5f;
  for (int s = 0; s < 40; ++s) {
    const float len = s < 8 ? 2.0f : 4.0f;
    const float xn = xc + (s < 2 ? 0.0f : 1.2f * d_sin(0.35f * (float)s + (dir > 0.0f ? 0.0f : 2.0f))), zn = z + dir * len;
    if (!shown(0.5f * (xc + xn), 0.5f * (z + zn), 4.0f) || out_dist(xc, z) > 110.0f) {
      xc = xn;
      z = zn;
      continue;
    }
    MeshBuilder* mb = scene_mb(0.5f * (xc + xn), 0.5f * (z + zn));
    const float far = out_dist(xc, z);
    const float wl = w * (far > 20.0f ? 1.3f : 1.0f);
    // the banks: crust, then the levees in two layers
    quad_f(mb, v3(xc - wl - 1.0f, 0.004f, z), v3(xn - wl - 1.0f, 0.004f, zn), v3(xn + wl + 1.0f, 0.004f, zn), v3(xc + wl + 1.0f, 0.004f, z), v3(0, 1, 0),
           style_crust(STYLE_VALLIS));
    for (int side = -1; side <= 1; side += 2) {
      const float e0 = xc + (float)side * (wl + 1.0f), e1 = xn + (float)side * (wl + 1.0f);
      const float f0 = e0 + (float)side * 1.1f, f1 = e1 + (float)side * 1.1f;
      quad_f(mb, v3(e0, 0.0f, z), v3(e1, 0.0f, zn), v3(f1, 0.55f, zn), v3(f0, 0.55f, z), v3(-(float)side, 1.0f, 0), S.low);
      quad_f(mb, v3(f0, 0.55f, z), v3(f1, 0.55f, zn), v3(f1 + (float)side * 0.9f, 0.0f, zn), v3(f0 + (float)side * 0.9f, 0.0f, z),
             v3((float)side, 1.0f, 0), S.wall_band);
    }
    unlit(mb, true);
    quad_f(mb, v3(xc - wl, 0.01f, z), v3(xn - wl, 0.01f, zn), v3(xn + wl, 0.01f, zn), v3(xc + wl, 0.01f, z), v3(0, 1, 0), style_lava(STYLE_VALLIS));
    quad_f(mb, v3(xc - 0.25f * wl, 0.015f, z), v3(xn - 0.25f * wl, 0.015f, zn), v3(xn + 0.25f * wl, 0.015f, zn), v3(xc + 0.25f * wl, 0.015f, z),
           v3(0, 1, 0), LAVA_HOT);
    unlit(mb, false);
    xc = xn;
    z = zn;
  }
}

// Baltis Vallis: the channel goes on to the south and to the north; on the plain around it low terraces of the
// old flows, tumuli and spatter pillars; the bridges of the map get their parapets of basalt blocks.
void vallis_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const Level* L = B.L;
  channel_beyond(S, L->H - 2, 1.0f);
  channel_beyond(S, 1, -1.0f);
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 6.5f + 2.4f * hs(gx, gz, 621), z = cz + (float)gz * 6.5f + 2.4f * hs(gx, gz, 622);
      const float d = out_dist(x, z);
      if (d < 3.0f || d > 85.0f || hf(gx, gz, 623) > 0.4f || fabsf(x - cx) < 9.0f) continue;   // (the channel goes on in the middle)
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && !far_seen(x, z, 6.0f)) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t h = hash2(gx, gz, 624);
      const float s = strip ? 1.0f : 2.4f;
      if (h % 3u == 0u) {                        // a low terrace of an old flow, in two layers
        const Part p = part(mb);
        tier(mb, -3.0f * s, -1.2f * s, 3.0f * s, 1.2f * s, 0.3f * s, -0.2f, 0.35f * s, S.wall_band2, lighten(S.floor, -0.04f));
        tier(mb, -2.2f * s, -0.8f * s, 2.0f * s, 0.7f * s, 0.25f * s, 0.35f * s, 0.65f * s, S.wall_band, S.wall_top);
        place(mb, p, v3(x, 0, z), 0.5f * hs(gx, gz, 625), 1.0f);
      } else if (h % 3u == 1u) {
        spatter_pillar(mb, S, v3(x, 0, z), (strip ? 0.9f : 1.8f) + 0.3f * hf(gx, gz, 626), h, false);
      } else if (strip) {
        slabs(mb, S, v3(x, 0, z), 1.0f + 0.5f * hf(gx, gz, 626), h);
      }
    }
  // the bridges: where a crossing of slabs passes over the lava, the seams of its slabs, its sides of dark basalt
  // going down into the lava and the low curbs along its edges (low: they stop nobody, they show where it ends)
  for (int cz2 = 1; cz2 + 1 < L->H; ++cz2)
    for (int cx2 = 1; cx2 + 1 < L->W; ++cx2) {
      const int c = L->cell[cz2][cx2];
      if (c != C_PATH && c != C_FLOOR) continue;
      if (L->cell[cz2][cx2 - 1] == C_WALL || L->cell[cz2][cx2 + 1] == C_WALL) continue;
      const Vec3 m0 = ccenter(cx2, cz2);
      bool over = false;
      for (int s = -1; s <= 1; s += 2) {
        if (L->cell[cz2 + s][cx2] != C_LAVA) continue;                  // the lava along the bridge's edge (north, south)
        over = true;
        const uint32_t h = hash2(cx2, cz2, 631 + s);
        MeshBuilder* mb = scene_mb(m0.x, m0.z);
        const float ez = m0.z + 0.52f * (float)s;
        quad_f(mb, v3(m0.x - 0.5f, 0.02f, ez), v3(m0.x + 0.5f, 0.02f, ez), v3(m0.x + 0.5f, -0.3f, ez), v3(m0.x - 0.5f, -0.3f, ez), v3(0, 0.2f, (float)s),
               S.wall_dark);
        const Vec3 m = m0 + v3(0, 0, 0.43f * (float)s);
        const Part p = part(mb);
        box5(mb, v3(-0.42f, -0.06f, -0.065f), v3(0.42f, 0.12f + 0.05f * hf(cx2, cz2, 632), 0.065f), (h & 1u) ? S.block : S.wall_band);
        jitter(mb, p.v0, 0.02f, h);
        place(mb, p, m, 0.05f * hs(cx2, cz2, 633), 1.0f);
      }
      if (over) slab_seams(scene_mb(m0.x, m0.z), m0, hash2(cx2, cz2, 634), lighten(S.path, -0.2f));
    }
  static const uint32_t BAND[5] = { 0xF2D07E, 0xEDBE66, 0xE4A84E, 0xDA9236, 0xD0802A };
  venus_sky(BAND, 0xFFF4D8, 0xA87048);
}

// A mountain at (x, z) of size s: a cone of light rock with its crags, the faces in light and in shade, the metal
// snow on its upper part (far away it fades into the haze).
void mountain(MeshBuilder* mb, const Style& S, float x, float z, float s, uint32_t h, float haze_k) {
  const int N = 7;
  const float H = s * (0.9f + 0.35f * hf((int)h, 1, 2));
  const Vec3 top = v3(x + 0.2f * s * hs((int)h, 2, 3), H, z + 0.15f * s * hs((int)h, 3, 3));
  Vec3 base[8], mid[8];
  for (int k = 0; k < N; ++k) {
    const float a = D_TWO_PI * (float)k / (float)N + 0.3f * hs((int)h, k, 4);
    const float rr = s * (0.9f + 0.25f * hf((int)h, k, 5));
    base[k] = v3(x + rr * d_cos(a), -0.3f, z + rr * d_sin(a));
    mid[k] = base[k] + (top - base[k]) * (0.5f + 0.12f * hf((int)h, k, 8)) + v3(0.12f * s * hs((int)h, k, 6), 0, 0.12f * s * hs((int)h, k, 7));
  }
  const uint32_t haze = 0xECC27C;
  for (int k = 0; k < N; ++k) {
    const int k1 = (k + 1) % N;
    const Vec3 out = (base[k] + base[k1]) * 0.5f - v3(x, 0, z);
    const bool lit = out.x * 0.35f + out.z * 0.4f > 0.0f;
    const uint32_t rock = mix(lit ? S.wall : S.wall_dark, haze, haze_k), snow = mix(lit ? SNOW : SNOW_SHADE, haze, 0.6f * haze_k);
    quad_f(mb, base[k], base[k1], mid[k1], mid[k], out + v3(0, 0.5f, 0), rock);
    tri_f(mb, mid[k], mid[k1], top, out + v3(0, 0.8f, 0), snow);
  }
}

// Maxwell Montes: crags and mountains around the map, the great peaks with their snow far to the south and to
// the north.
void maxwell_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 7.0f + 2.6f * hs(gx, gz, 641), z = cz + (float)gz * 7.0f + 2.6f * hs(gx, gz, 642);
      const float d = out_dist(x, z);
      if (d < 3.5f || d > 95.0f || hf(gx, gz, 643) > 0.5f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && !far_seen(x, z, 10.0f)) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t h = hash2(gx, gz, 644);
      if (strip) {
        if (h % 3u == 0u) crag(mb, S, v3(x, 0, z), 1.0f + 0.4f * hf(gx, gz, 645), h, false);
        else mountain(mb, S, x, z, 2.0f + 1.6f * hf(gx, gz, 645), h, 0.0f);
      } else {
        mountain(mb, S, x, z, 5.0f + 6.0f * hf(gx, gz, 645), h, clampf((d - 15.0f) / 80.0f, 0.0f, 0.6f));
      }
    }
  static const uint32_t BAND[5] = { 0xF6E2A0, 0xF2D486, 0xECC26C, 0xE4AE54, 0xDCA040 };
  venus_sky(BAND, 0xFFFAE8, 0xC8A070);
}

// The rim of the caldera of Maat Mons around the arena: walls of black lava rising in terraces from the arena's
// wall (an ellipse that holds all of it), the seams still glowing, the fumes rising from the cracks; low to the
// south, where the rim is broken and the menus look out at the reddened sky.
void caldera_rim(const Style& S) {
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
  const float depth = 1.8f, rise = 1.1f, base = WALL_H + 0.05f;
  for (int i = 0; i < N; ++i) {
    const float t0 = D_TWO_PI * (float)i / (float)N, t1 = D_TWO_PI * (float)(i + 1) / (float)N, tm = 0.5f * (t0 + t1);
    const float c0 = d_cos(t0), s0 = d_sin(t0), c1 = d_cos(t1), s1 = d_sin(t1);
    const float south = clampf((d_sin(tm) - 0.2f) / 0.65f, 0.0f, 1.0f);              // +z is south
    const float lift = 1.0f - 0.92f * south * south * (3.0f - 2.0f * south);
    auto P = [&](float extra, float c, float sn, float y) { return v3(ecx + (A + extra) * c, y, ecz + (Bz + extra) * sn); };
    MeshBuilder* mb = scene_mb(ecx + (A + 3.0f) * d_cos(tm), ecz + (Bz + 3.0f) * d_sin(tm));
    const Vec3 inward = v3(-(c0 + c1), 0, -(s0 + s1) * A / Bz);
    for (int t = 0; t < T; ++t) {
      const float r0 = 0.2f + depth * (float)t, r1 = r0 + depth, y = base * lift + rise * lift * (float)t, yt = y + rise * lift;
      const uint32_t riser = (t & 1) ? S.wall : S.wall_band, tread = lighten(S.out, (t & 1) ? -0.04f : 0.02f);
      quad_f(mb, P(r0, c0, s0, y - 0.6f), P(r0, c1, s1, y - 0.6f), P(r0, c1, s1, yt), P(r0, c0, s0, yt), inward + v3(0, 0.15f, 0), riser);
      quad_f(mb, P(r0, c0, s0, yt), P(r0, c1, s1, yt), P(r1, c1, s1, yt), P(r1, c0, s0, yt), v3(0, 1, 0), tread);
      if (((uint32_t)i * 5u + (uint32_t)t * 3u) % 5u == 0u) {     // a seam of lava along the riser
        unlit(mb, true);
        const float ym = y + 0.35f * rise * lift;
        quad_f(mb, P(r0 - 0.02f, c0, s0, ym), P(r0 - 0.02f, c1, s1, ym), P(r0 - 0.02f, c1, s1, ym + 0.12f), P(r0 - 0.02f, c0, s0, ym + 0.12f), inward,
               (t & 1) ? LAVA : 0xE0501C);
        unlit(mb, false);
      }
    }
    const uint32_t h = hash2(i, 7, 861);
    if (h % 4u == 0u && lift > 0.5f) {           // fumes rising from a crack of the rim
      const int t = (int)((h >> 4) % (uint32_t)T);
      const float r = 0.2f + depth * ((float)t + 0.5f), y = base * lift + rise * lift * (float)(t + 1);
      fumes(mb, P(r, d_cos(tm), d_sin(tm), y), 0.45f + 0.2f * hf(i, 7, 862), 3, h);
    } else if (h % 4u == 1u) {
      const int t = (int)((h >> 4) % (uint32_t)T);
      const float r = 0.2f + depth * ((float)t + 0.5f), y = base * lift + rise * lift * (float)(t + 1);
      lava_bomb(mb, S, P(r, d_cos(tm), d_sin(tm), y), 0.7f + 0.5f * hf(i, 7, 862), h);
    }
  }
}

void maat_far(const Style& S) {
  caldera_rim(S);
  static const uint32_t BAND[5] = { 0xE8A858, 0xDC9046, 0xCE783A, 0xBE6230, 0xB0502A };
  venus_sky(BAND, 0xFFE0B0, 0x5A2A22);
}

// --- gates ---------------------------------------------------------------------------------------------

// A leaf of the heat shield gate: a frame of dark metal and the panels of ceramic tiles of a heat shield, black
// and grey; the band of hazard paint at the foot, a little round window of thick glass.
void shield_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, len, -0.02f, 1.62f, 0.09f, S.gate, 0.02f, 0.035f);
  int k = 0;
  for (float s = 0.12f; s < len - 0.2f; s += 0.3f, ++k)        // the tiles, in two rows, a little out of the panel
    for (int r = 0; r < 3; ++r) g.box(s, s + 0.26f, 0.52f + 0.36f * (float)r, 0.84f + 0.36f * (float)r, 0.1f, ((k + r) & 1) ? TILE : TILE_HI, 0.0f, 0.0f);
  int j = 0;
  for (float s = 0.1f; s < len - 0.18f; s += 0.36f, ++j) g.box(s, s + 0.17f, 0.04f, 0.4f, 0.105f, (j & 1) ? 0x2A2A30 : S.deco1, 0.0f, 0.0f);
  g.box(0.08f, len - 0.04f, 0.42f, 0.48f, 0.11f, S.gate_metal, 0.0f, 0.0f);
  g.box(len - 0.05f, len, -0.02f, 1.63f, 0.1f, S.gate_dark, 0.0f, 0.0f);
}

// A pillar of slabs of basalt piled up beside the passage, the beacon on its top (an orange lamp in its cage);
// on the mountains the metal snow on the slabs.
void slab_post(MeshBuilder* mb, const Style& S, Vec3 base) {
  const Part p = part(mb);
  const uint32_t h = hash2((int)(base.x * 3.0f), (int)(base.z * 3.0f), 41);
  float y = 0.0f;
  for (int k = 0; k < 4; ++k) {
    const float hh = 0.46f + 0.06f * hf((int)h, k, 2), w = 0.52f - 0.05f * (float)k;
    const Part q = part(mb);
    mb_box(mb, v3(-w, 0.0f, -w * 0.9f), v3(w, hh, w * 0.9f), (k & 1) ? S.wall : S.wall_band);
    place(mb, q, v3(0.04f * hs((int)h, k, 3), y, 0.04f * hs((int)h, k, 4)), 0.25f * hs((int)h, k, 5), 1.0f);
    y += hh;
  }
  pipe(mb, v3(0, y, 0), v3(0, y + 0.45f, 0), 0.04f, 0.035f, 4, METAL_DARK);
  for (int k = 0; k < 2; ++k) {                // the cage of the lamp
    const float a = D_PI * (float)k + 0.4f;
    pipe(mb, v3(0.1f * d_cos(a), y + 0.45f, 0.1f * d_sin(a)), v3(0.1f * d_cos(a), y + 0.75f, 0.1f * d_sin(a)), 0.015f, 0.015f, 3, METAL_DARK);
  }
  mb_cylinder(mb, v3(0, y + 0.75f, 0), 0.14f, 0.06f, 0.08f, 6, METAL_DARK);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
  if (kind_of(S) == K_MAXWELL) {
    dome(mb, base + v3(0, y + 0.01f, 0), 0.32f, 0.08f, 0.3f, 6, 1, SNOW);
    glints(mb, base + v3(0, y + 0.06f, 0), 0.25f, 2, h);
  }
  unlit(mb, true);
  mb_ellipsoid(mb, base + v3(0, y + 0.6f, 0), v3(0.08f, 0.1f, 0.08f), 6, 3, LAMP);
  unlit(mb, false);
}

// --- moving objects ------------------------------------------------------------------------------------

// '*': a cluster of sulfur crystals on its crust (on the mountains the crystals of the metal snow, in the caldera
// the red crystals of realgar).
void venus_bush(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.44f, 0.16f, 0.42f, 7, 1, S.bush1);
  outline(mb, p, 0.03f, S.bush_line);
  for (int k = 0; k < 7; ++k) {
    const float a = 0.9f * (float)k + 0.3f, lean = 0.25f + 0.35f * hf(k, 3, 7), rr = k == 0 ? 0.0f : 0.16f;
    const Vec3 d = k == 0 ? v3(0, 1, 0) : normalize(v3(lean * d_cos(a), 1.0f, lean * d_sin(a)));
    crystal(mb, v3(rr * d_cos(a), 0.06f, rr * d_sin(a)), d, (k == 0 ? 0.75f : 0.4f + 0.3f * hf(k, 4, 7)), k == 0 ? 0.09f : 0.065f, S.bush0,
            S.bush_flower);
  }
}

// '"': a fumarole: a low cone of crust with its rim of sulfur and the fumes rising from it, tall enough to hide
// whoever is behind them; on the mountains tall blades of the metal frost.
void venus_grass(MeshBuilder* mb, const Style& S) {
  if (kind_of(S) == K_MAXWELL) {
    const Part p = part(mb);
    dome(mb, v3(0, 0, 0), 0.46f, 0.12f, 0.46f, 7, 1, S.bush1);
    outline(mb, p, 0.03f, S.bush_line);
    for (int k = 0; k < 7; ++k) {
      const float a = 2.4f * (float)k + 0.3f, rr = 0.1f + 0.28f * hf(k, 7, 2);
      crystal(mb, v3(rr * d_cos(a), 0.03f, rr * d_sin(a)), normalize(v3(0.25f * d_cos(a), 1.0f, 0.25f * d_sin(a))), 0.8f + 0.4f * hf(k, 7, 3), 0.05f,
              S.bush0, S.bush_flower);
    }
    return;
  }
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, -0.02f, 0), 0.46f, 0.2f, 0.3f, 8, S.bush1);
  outline(mb, p, 0.03f, S.bush_line);
  mb_ring(mb, v3(0, 0.285f, 0), 0.12f, 0.22f, 8, SULFUR);
  unlit(mb, true);
  mb_disc(mb, v3(0, 0.29f, 0), 0.12f, 8, kind_of(S) == K_MAAT ? LAVA : 0x3A2A10);
  unlit(mb, false);
  fumes(mb, v3(0, 0.28f, 0), 0.2f, 3, 7);
}

// 'x', 'X': a lander of the old Venera probes: the sphere of the pressure vessel on its landing ring, the disc of
// the airbrake around its neck, the little antenna; the band and the light green with the talisman inside.
void venera(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.42f, 0.36f, 0.14f, 8, METAL_DARK);            // the landing ring
  mb_ellipsoid(mb, v3(0, 0.42f, 0), v3(0.34f, 0.32f, 0.34f), 8, 4, FOIL);     // the pressure vessel
  mb_cylinder(mb, v3(0, 0.62f, 0), 0.44f, 0.44f, 0.05f, 8, PAINT);            // the airbrake
  mb_cylinder(mb, v3(0, 0.67f, 0), 0.12f, 0.08f, 0.16f, 6, METAL);
  outline(mb, p, 0.035f, S.outline);
  pipe(mb, v3(0, 0.38f, 0), v3(0, 0.5f, 0), 0.352f, 0.344f, 8, tal ? mark : FOIL_DARK);
  pipe(mb, v3(0.06f, 0.82f, 0), v3(0.08f, 1.02f, 0), 0.012f, 0.01f, 3, METAL_DARK);
  if (tal) {
    unlit(mb, true);
    mb_ellipsoid(mb, v3(0, 0.88f, 0), v3(0.07f, 0.07f, 0.07f), 5, 3, mark);
    unlit(mb, false);
  }
}

// 'T': a vent with its grate: whoever steps on it is thrown far by the hot gas.
void vent_pad(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.48f, 0.44f, 0.1f, 10, S.tramp_body);
  outline(mb, p, 0.03f, S.outline);
  unlit(mb, true);
  mb_disc(mb, v3(0, 0.105f, 0), 0.32f, 10, LAVA);
  unlit(mb, false);
  for (int k = -2; k <= 2; ++k) box5(mb, v3(-0.32f, 0.1f, 0.12f * (float)k - 0.025f), v3(0.32f, 0.16f, 0.12f * (float)k + 0.025f), METAL_DARK);
  mb_ring(mb, v3(0, 0.12f, 0), 0.34f, 0.46f, 10, S.tramp_skin);
}

// The chimney of sulfur (target of "abbatti"): a tall chimney of rock that the fumes built on its mound of yellow
// crust, sulfur on its flared mouth and in streaks down its sides, the fumes rising from it; the signs that pulse
// are the vents glowing on its sides and the ring of its mouth.
const float CHIMNEY_TOP = 2.26f;
void chimney_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, -0.04f, 0), 0.84f, 0.5f, 0.38f, 9, S.target_band2);          // the mound
    mb_cylinder(mb, v3(0, 0.3f, 0), 0.5f, 0.28f, 1.56f, 9, S.target_stone);             // the chimney
    mb_cylinder(mb, v3(0, 1.82f, 0), 0.29f, 0.42f, CHIMNEY_TOP - 1.82f, 9, S.target_band);   // its flared mouth
    jitter(mb, p.v0, 0.03f, 41u);
    outline(mb, p, 0.045f, TARGET_INK);
    mb_ring(mb, v3(0, 0.35f, 0), 0.5f, 0.74f, 9, SULFUR_DARK);                         // the crust on the mound
    for (int k = 0; k < 5; ++k) {                // the streaks of sulfur down its sides
      const float a = D_TWO_PI * (float)k / 5.0f + 0.5f, r0 = 0.3f, r1 = 0.43f;
      const Vec3 u = v3(d_cos(a), 0, d_sin(a)), sd = v3(-u.z, 0, u.x) * 0.055f;
      const Vec3 t0 = u * r0 + v3(0, 1.84f, 0), t1 = u * r1 + v3(0, 1.05f - 0.25f * (float)(k & 1), 0);
      quad_f(mb, t0 - sd, t0 + sd, t1 + sd * 0.4f, t1 - sd * 0.4f, u, SULFUR);
    }
    unlit(mb, true);
    mb_disc(mb, v3(0, CHIMNEY_TOP - 0.01f, 0), 0.3f, 9, 0x2A1A0A);
    unlit(mb, false);
    fumes(mb, v3(0, CHIMNEY_TOP - 0.05f, 0), 0.24f, 3, 9);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {                  // the vents on its sides
    const float a = D_TWO_PI * (float)k / 3.0f + 1.2f, y = 0.62f + 0.4f * (float)k, r = 0.48f - 0.06f * (float)k;
    mb_ellipsoid(mb, v3(d_cos(a) * r, y, d_sin(a) * r), v3(0.1f, 0.075f, 0.1f), 5, 3, col);
  }
  mb_ring(mb, v3(0, CHIMNEY_TOP + 0.005f, 0), 0.3f, 0.42f, 9, col);
  unlit(mb, false);
}

// The probe balloon of "scorta": the gondola floating low over its rails (its body, with the shadow under it),
// four little propellers on their arms in place of the wheels (they turn with the way covered), the balloon above
// with its bands, held by its ropes (its load: it sways as it goes).
void balloon(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.3f, 0.32f, -0.4f), v3(0.3f, 0.62f, 0.4f), 0.07f, PAINT);   // the gondola, off the ground
      mb_bevel_box(mb, v3(-0.33f, 0.28f, -0.43f), v3(0.33f, 0.36f, 0.43f), 0.03f, FOIL);
      for (int s = -1; s <= 1; s += 2)        // the arms of the propellers
        for (int f = -1; f <= 1; f += 2)
          pipe(mb, v3(0.26f * (float)s, 0.36f, CART_WHEEL_Z * (float)f), v3((CART_WHEEL_X - 0.04f) * (float)s, CART_WHEEL_Y, CART_WHEEL_Z * (float)f),
               0.025f, 0.025f, 4, METAL_DARK);
      for (int k = 0; k < 4; ++k) {           // the ropes up to the balloon
        const float x = (k & 1) ? 0.24f : -0.24f, z = (k & 2) ? 0.32f : -0.32f;
        pipe(mb, v3(x, 0.62f, z), v3(x * 0.45f, CART_IDOL_Y + 0.45f, z * 0.45f), 0.012f, 0.012f, 3, 0x5A524A);
      }
      outline(mb, p, 0.03f, S.outline);
      box5(mb, v3(-0.31f, 0.46f, -0.41f), v3(0.31f, 0.52f, 0.41f), HAZARD);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0, 0.5f, 0.41f), v3(0.06f, 0.06f, 0.03f), 5, 3, LAMP_GREEN);
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.06f, 0.05f, 0.05f), 6, 3, METAL_DARK);
      for (int k = 0; k < 3; ++k) {           // three blades in the plane across the axle: they turn
        const float a = D_TWO_PI * (float)k / 3.0f;
        const Vec3 u = v3(0, d_cos(a), d_sin(a)), sd = v3(0, -d_sin(a), d_cos(a)) * 0.045f;
        quad_f(mb, u * 0.03f - sd, u * 0.03f + sd, u * 0.19f + sd * 0.6f, u * 0.19f - sd * 0.6f, v3(1, 0, 0), METAL);
        quad_f(mb, u * 0.03f - sd, u * 0.19f - sd * 0.6f, u * 0.19f + sd * 0.6f, u * 0.03f + sd, v3(-1, 0, 0), METAL_DARK);
      }
      outline(mb, p, 0.018f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 1.02f, 0), v3(0.6f, 0.66f, 0.6f), 10, 6, 0xF4F0E6);       // the balloon
      mb_cylinder(mb, v3(0, 0.36f, 0), 0.08f, 0.16f, 0.12f, 8, METAL_DARK);           // its neck
      outline(mb, p, 0.035f, S.outline);
      for (int k = 0; k < 2; ++k)               // its bands, orange and gold
        pipe(mb, v3(0, 0.82f + 0.36f * (float)k, 0), v3(0, 0.9f + 0.36f * (float)k, 0), k ? 0.56f : 0.6f, k ? 0.52f : 0.605f, 10,
             k ? FOIL : HAZARD);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

// The palette rows follow the order of Style (level_look.h): ground (floor, path: the old smooth flow of the
// plains, the slabs of the bridges and of the ways, the trail of the mountains; bed, dirt under the rocks and the
// chimneys, water (none on Venus: dark), the outside, out2, pave: the lip of the chasms of ash), foam and bank,
// walls, platforms (terraces of slabs), objects (trunk and leaves: the spikes, the spatter, the crags, the
// obsidian), gates, the outline; then the parameters and the hooks, the same for the four styles.
#define VENERE_HOOKS                                                                                                   \
  venus_tree, venus_rock_cell, venus_low_wall, venus_block, NULL, venus_deco, venus_spawn

// The air of Venus (StyleAir): the sky, the veil, the lava, its glow, the acid, the crust and its cracks; the dark
// shadows on the basalt.
#define VENERE_AIR(SKY_TOP, SKY_BOT, VEIL, LAVA_C, GLOW_C, ACID_C, CRUST_C, CRACK_C) \
  { SKY_TOP, SKY_BOT, VEIL, LAVA_C, GLOW_C, ACID_C, CRUST_C, CRACK_C, true, 0, 0, 0, 0, 0, 0, 0, 0, 0 }

const Style LOOK_CUPOLE = {
  { MUS_CUPOLE, 2.8f, N_("CAMINI %d/%d"), N_("PALLONE"),
    VENERE_AIR(0xD8962E, 0xF4D67A, 0x30F0C860, 0xFF8C1E, 0xFFD050, 0x6CD838, 0x2E2420, 0x0E0806) },
  // Le Cupole: warm grey basalt under the orange light (the crust much darker), the old smooth flow lighter and
  // greyer, the domes darker with a lighter top.
  0x7A6250, 0x8E7C6A, 0x705A48, 0x604E3E, 0x2A1A12, 0x1A100A, 0x765E4A, 0x6C5644, 0x9C8672, 0.08f, 0.06f,
  0xF0D8C8, 0x5A4638,
  0x5E4C42, 0x7A685A, 0x3A2E28, 0x6E5A4C, 0x4E3E36, 0x8A786A, 0x2A201A, 0.3f,
  0x6A584C, 0x8A7868, 0x4E3E34, 0.22f,
  0x4A3C34, 0x332822, 0x5E4E44, 0x6A584C, 0x1E1612,
  0x6E5C50, 0x4A3C34, 0x241A16,
  0x6A5A4E, 0x8A7868,
  0x62524A, 0x7E6C5E,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0x4A4C54, 0x24262C, 0x8A8E96,
  0x1E1410,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  6.0f, 4, false, true, false, 0.08f, 0x6E5A4C, 0x4A3C34, false,
  0.0f, 0, SULFUR, SULFUR_DARK, 0x3A2E10, SULFUR_HI, 0x4A3C34, SULFUR, 0x6A5848, SULFUR, 0x4A3A30,
  // hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece
  VENERE_HOOKS, pancake,
  // wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing, landscape
  venus_wall, venus_plat, venus_pit, venus_wall_dressing, venus_pit_dressing, cupole_far,
  // gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target
  shield_leaf, slab_post, NULL, venus_bush, venus_grass, venera, vent_pad, chimney_target,
  // (0.7) den, escort
  NULL, balloon,
};

const Style LOOK_VALLIS = {
  { MUS_VALLIS, 2.8f, N_("CAMINI %d/%d"), N_("PALLONE"),
    VENERE_AIR(0xD0802A, 0xF0C86A, 0x34F0B850, 0xFF8A1C, 0xFFCC4C, 0x6CD838, 0x2C1E1A, 0x0C0604) },
  // Baltis Vallis: the red-brown basalt of the plain along the channel, the slabs of the bridges and of the ways
  // greyer, the banks and the levees in bold layers of red-brown, ochre and dark.
  0x8A6A56, 0x9A8676, 0x7E604E, 0x6E5242, 0x2A1A12, 0x1A100A, 0x84664F, 0x785C48, 0xA48670, 0.06f, 0.06f,
  0xF0D8C8, 0x5A4034,
  0x7A5444, 0x9A7860, 0x3E2A22, 0xA87A52, 0x5A3A2C, 0xB89070, 0x2A1A14, 0.26f,
  0x7A5A48, 0x9A7C66, 0x5A4034, 0.2f,
  0x5A3E32, 0x3A2820, 0x6E4E3E, 0x7A5A48, 0x22160F,
  0x7A6050, 0x52402F, 0x281A12,
  0x6E5040, 0x8E7058,
  0x7A5A48, 0x96785F,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0x4A4C54, 0x24262C, 0x8A8E96,
  0x22140E,
  6.0f, 4, false, true, false, 0.08f, 0x6E5242, 0x4A3A30, false,
  0.0f, 0, SULFUR, SULFUR_DARK, 0x3A2E10, SULFUR_HI, 0x4A3C34, SULFUR, 0x6E5444, SULFUR, 0x4A3428,
  VENERE_HOOKS, tumulus,
  venus_wall, venus_plat, venus_pit, venus_wall_dressing, venus_pit_dressing, vallis_far,
  shield_leaf, slab_post, NULL, venus_bush, venus_grass, venera, vent_pad, chimney_target,
  NULL, balloon,
};

const Style LOOK_MAXWELL = {
  { MUS_MAXWELL, 2.8f, N_("CAMINI %d/%d"), N_("PALLONE"),
    VENERE_AIR(0xDCA040, 0xF6DE90, 0x2CF2D070, 0xFF9426, 0xFFD458, 0x5CE030, 0x3A3030, 0x100A08) },
  // Maxwell Montes: light rock, beige and grey, the trail paler, the cliffs and the peaks in steps of light rock
  // with the metal snow on their tops (lit: SNOW in the hooks), the crags with their snowy tips.
  0xB0A08A, 0xC4B8A4, 0xA49480, 0x948470, 0x22201C, 0x14120E, 0xAC9C86, 0xA0907A, 0xCABCA6, 0.05f, 0.05f,
  0xF0E8D8, 0x7A6C5A,
  0x9C8E7C, 0xB8AC98, 0x6C6052, 0xA89A86, 0x84786A, 0xC8BCA8, 0x4A4036, 0.3f,
  0xA09280, 0xBEB29E, 0x7C705E, 0.22f,
  0x9C8E7C, 0x7A6E60, SNOW, SNOW_SHADE, 0x3A342C,
  0xA89A88, 0x7E7262, 0x3A342C,
  0x9A8C7A, 0xB4A894,
  0x9C8E7C, 0xB8AC98,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0xD8DCE2, 0x6E7480, 0xA8AEB8,
  0x2A241E,
  6.0f, 4, false, true, false, 0.08f, 0xA49480, 0x6E6254, false,
  0.0f, 0, SNOW, 0x8E8270, 0x3A342C, GLINT, 0x6E6254, SNOW, 0x7A6A58, SULFUR, 0x4A3C30,
  VENERE_HOOKS, peak,
  venus_wall, venus_plat, venus_pit, venus_wall_dressing, venus_pit_dressing, maxwell_far,
  shield_leaf, slab_post, NULL, venus_bush, venus_grass, venera, vent_pad, chimney_target,
  NULL, balloon,
};

const Style LOOK_MAAT = {
  { MUS_MAAT, 2.8f, N_("CAMINI %d/%d"), N_("PALLONE"),
    VENERE_AIR(0xB85A2A, 0xEAA454, 0x38F09848, 0xFF8A1C, 0xFFC448, 0x6CD838, 0x221614, 0x0A0403) },
  // Maat Mons: the floor of the caldera, black basalt warmed by the red light (not too dark: whoever plays and the
  // dragon must stand out), the walls of black lava with the seams still glowing, the obsidian.
  0x5E4A44, 0x6E5A52, 0x56443E, 0x4E3C36, 0x2A140E, 0x1A0C08, 0x5A4640, 0x52403A, 0x7A6258, 0.06f, 0.06f,
  0xF0D8C8, 0x3A2620,
  0x3A2A26, 0x5A443C, 0x1E1412, 0x4E3830, 0x2E201C, 0x6E5246, 0x140C0A, 0.3f,
  0x46342E, 0x624A40, 0x2E201C, 0.22f,
  0x2A2026, 0x1A1418, 0x3A2E36, 0x4A3A30, 0x0E0A0C,
  0x4A3832, 0x2E221E, 0x140C0A,
  0x3E2E28, 0x5A443A,
  0x3E2E2A, 0x5A463E,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0x4A4C54, 0x24262C, 0x8A8E96,
  0x140A08,
  7.0f, 4, false, false, false, 0.08f, 0x4E3C36, 0x3A2E28, false,
  0.0f, 0, 0xE04A2A, 0x5A2A20, 0x2A1010, 0xFF8A5A, 0x3A2E28, LAVA, 0x4E3C34, SULFUR, 0x2A1C16,
  VENERE_HOOKS, spatter_cone,
  venus_wall, venus_plat, venus_pit, venus_wall_dressing, venus_pit_dressing, maat_far,
  shield_leaf, slab_post, NULL, venus_bush, venus_grass, venera, vent_pad, chimney_target,
  NULL, balloon,
};

#undef VENERE_AIR
#undef VENERE_HOOKS

}  // namespace mapstyle

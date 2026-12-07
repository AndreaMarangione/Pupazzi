// (0.8) The look of the maps of Mars: the styles Dune Rosse, Valles Marineris (canyon), Polo Nord and the
// caldera of Olympus Mons (Olimpo, the arena of Phobos and Deimos), with their palettes, parameters and
// hooks (level_look.h). Registered in worlds/styles.cpp.
//
// What says "Mars" from the play camera: rust-red sand that the wind has combed into ripples and dune
// crests, rocks polished by the wind with a tail of sand in their lee, cliffs of rock in layers, dry
// ravines of red dust; the old lander of an expedition with its parachute still on the sand (Dune Rosse);
// the terraces, the mesas and the needles of the great canyon (Valles Marineris); white ice dusted with
// pink, crevasses, wind-carved snow ridges and the domes of a base with its antennas (Polo Nord); the dark
// basalt of the caldera with the lava still glowing in its cracks, the spatter cones and the columns of
// basalt (Olimpo). The spiders' nests are the targets of "abbatti", the escort of "scorta" is a little
// probe that walks on three-spoked wheels. Beyond the border the dunes, the canyon walls, the ice cap or
// the rim of the caldera; far to the south, where the menus look, the butterscotch sky of Mars (with the
// two moons over the caldera).
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*: where the drawing puts the probe's wheels
#include "engine/audio.h"
#include "engine/lang.h"
#include <string.h>

namespace mapstyle {
extern const Style LOOK_DUNE, LOOK_CANYON, LOOK_POLO, LOOK_OLIMPO;
}

namespace {

using namespace mapstyle;

enum { K_DUNE = 0, K_CANYON, K_POLO, K_OLIMPO };
int kind_of(const Style& S) {
  return &S == &LOOK_CANYON ? K_CANYON : (&S == &LOOK_POLO ? K_POLO : (&S == &LOOK_OLIMPO ? K_OLIMPO : K_DUNE));
}

// Glowing colours (unlit): the lava in the cracks of the caldera, the lights of the probe and of the base.
const uint32_t LAVA = 0xFF5A1C, LAVA_HOT = 0xFFB040, LAVA_DIM = 0xB8341A;
const uint32_t LAMP_GREEN = 0x7CF29A, LAMP_RED = 0xFF4A3A, LAMP_AMBER = 0xFFC861;
const uint32_t METAL = 0xC9CED6, METAL_DARK = 0x7E848E, FOIL = 0xD9A440, FOIL_DARK = 0xA8792A;
const uint32_t PAINT = 0xEEEAE2, HAZARD = 0xE8742A, SILK = 0xF2EEE6, SILK_SHADE = 0xCFC6B8;
// The wind that made the dunes, the ripples and the tails of sand behind the rocks: it blows from the
// south-east to the north-west (only the drawing: the storms of the game blow where they want). So the
// play camera, which looks north, sees the sunny windward slopes of the crests, and their slip faces in
// shadow turn away from it (seen from the south, a dark slip face would look like a trench).
const float WIND_X = -0.62f, WIND_Z = -0.78f;

// --- helpers --------------------------------------------------------------------------------------

// Knocks the vertices from v0 on out of shape by up to j (the faces stay joined): rocks, rubble.
void jitter(MeshBuilder* mb, int v0, float j, uint32_t h) {
  for (int i = v0; i < mb->nv; ++i) {
    mb->v[i].x += j * hs((int)h, i, 11);
    mb->v[i].y += 0.6f * j * hs((int)h, i, 12);
    mb->v[i].z += j * hs((int)h, i, 13);
  }
}

// Rock of Mars of size s at "at": a low-poly lump knocked out of shape, darker at its foot where the dust
// does not reach; a smaller stone leaning on it; outline only when detailed.
void mars_rock(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed, uint32_t col) {
  const Part p = part(mb);
  const float k = 0.7f + 0.3f * hf((int)h, 1, 21);
  mb_ellipsoid(mb, v3(0, 0.27f * s * k, 0), v3(0.52f * s, 0.42f * s * k, 0.4f * s), 6, 3, col);
  jitter(mb, p.v0, 0.08f * s, h);
  if (detailed) {
    const int v1 = mb->nv;
    mb_ellipsoid(mb, v3(0.42f * s, 0.07f * s, 0.22f * s), v3(0.2f * s, 0.15f * s, 0.17f * s), 5, 2, S.rock_dark);
    jitter(mb, v1, 0.03f * s, h + 7u);
  }
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// The tail of sand the wind leaves in the lee of an obstacle of radius r at "at": a long low mound that
// thins out downwind (it stays on the ground of the map: no further than len).
void sand_tail(MeshBuilder* mb, Vec3 at, float r, float len, uint32_t col) {
  const Part p = part(mb);
  dome(mb, v3(0, -0.02f, 0.45f * len), 0.75f * r, 0.16f + 0.08f * r, 0.55f * len, 7, 1, col);
  place(mb, p, at, d_atan2(WIND_X, WIND_Z), 1.0f);
}

// Ripples of sand at "at": three arcs across the wind, bowed downwind, each one a lit crest and a shadow on
// its lee side.
void ripples(MeshBuilder* mb, Vec3 at, float r, uint32_t ground, uint32_t h) {
  const Vec3 u = v3(-WIND_Z, 0, WIND_X), w = v3(WIND_X, 0, WIND_Z);   // along the crests, downwind
  const uint32_t dark = lighten(ground, -0.12f), lit = lighten(ground, 0.07f);
  for (int k = 0; k < 3; ++k) {
    const Vec3 m = at + w * (0.28f * (float)k - 0.28f) + v3(0, 0.014f, 0);
    const float l = r * (0.7f + 0.3f * hf((int)h, k, 5));
    const Vec3 p0 = m - u * l, p1 = m + w * 0.12f, p2 = m + u * l;
    quad_f(mb, p0, p1, p1 + w * 0.08f, p0 + w * 0.05f, v3(0, 1, 0), dark);
    quad_f(mb, p1, p2, p2 + w * 0.05f, p1 + w * 0.08f, v3(0, 1, 0), dark);
    quad_f(mb, p0 - w * 0.05f, p1 - w * 0.06f, p1, p0, v3(0, 1, 0), lit);
    quad_f(mb, p1 - w * 0.06f, p2 - w * 0.05f, p2, p1, v3(0, 1, 0), lit);
  }
}

// Box of strata: from y0 to y1, w x d, its sides banded in the colours cols[] from the bottom up (n bands),
// each band a little set back; the top in "top". Without the bottom. Centered on the origin.
void strata(MeshBuilder* mb, float w, float d, float y0, float y1, const uint32_t* cols, int n, uint32_t top, float set) {
  const float bh = (y1 - y0) / (float)n;
  for (int k = 0; k < n; ++k) {
    const float in = set * (float)((k * 7) % 3), hw = 0.5f * w - in, hd = 0.5f * d - in;
    const float ya = y0 + bh * (float)k, yb = ya + bh;
    box5(mb, v3(-hw, ya, -hd), v3(hw, yb, hd), cols[k % n]);
  }
  quad_up(mb, -0.5f * w + set, -0.5f * d + set, 0.5f * w - set, 0.5f * d - set, y1 + 0.005f, top);
}

// Shard of ice from b along dir (unit), len long and w thick: a four-sided prism with its point, faces in
// two tones (lit: the sun makes it sparkle).
void ice_shard(MeshBuilder* mb, Vec3 b, Vec3 dir, float len, float w, uint32_t c0, uint32_t c1) {
  const Vec3 hint = fabsf(dir.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0);
  const Vec3 e1 = normalize(cross(dir, hint)), e2 = cross(e1, dir);
  const Vec3 m = b + dir * (len * 0.7f), tip = b + dir * len;
  Vec3 lo[4], hi[4];
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.4f;
    const Vec3 o = e1 * d_cos(a) + e2 * d_sin(a);
    lo[k] = b + o * w;
    hi[k] = m + o * (w * 0.8f);
  }
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    const Vec3 out = (lo[k] + lo[k1]) * 0.5f - b;
    quad_f(mb, lo[k], lo[k1], hi[k1], hi[k], out, (k & 1) ? c0 : c1);
    tri_f(mb, hi[k], hi[k1], tip, (hi[k] + hi[k1]) * 0.5f - m + dir * 0.3f, (k & 1) ? lighten(c0, 0.25f) : c1);
  }
}

// A crack of lava on the dark ground: a jagged line of glowing segments (unlit), the hot core inside.
void lava_crack(MeshBuilder* mb, Vec3 at, float len, float yaw, uint32_t h) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x);
  unlit(mb, true);
  Vec3 a = at - f * (0.5f * len);
  for (int k = 0; k < 4; ++k) {
    const Vec3 b = a + f * (0.25f * len) + sd * (0.12f * hs((int)h, k, 3));
    const float w = 0.05f + 0.025f * hf((int)h, k, 4);
    quad_f(mb, a - sd * w + v3(0, 0.016f, 0), a + sd * w + v3(0, 0.016f, 0), b + sd * (w * 0.7f) + v3(0, 0.016f, 0),
           b - sd * (w * 0.7f) + v3(0, 0.016f, 0),
           v3(0, 1, 0), LAVA_DIM);
    quad_f(mb, a - sd * (w * 0.4f) + v3(0, 0.02f, 0), a + sd * (w * 0.4f) + v3(0, 0.02f, 0), b + sd * (w * 0.3f) + v3(0, 0.02f, 0),
           b - sd * (w * 0.3f) + v3(0, 0.02f, 0), v3(0, 1, 0), k == 1 ? LAVA_HOT : LAVA);
    a = b;
  }
  unlit(mb, false);
}

// Does a disc of radius r at "at" lie on free ground of the map (floor or path: not over a ravine, a wall
// or an object)?
bool clear_ground(Vec3 at, float r) {
  for (int k = 0; k < 9; ++k) {
    const int t = level_type_at(B.L, at.x + r * (float)(k % 3 - 1), at.z + r * (float)(k / 3 - 1));
    if (t != C_FLOOR && t != C_PATH) return false;
  }
  return true;
}

// --- 't': hoodoos, needles, ice spires, columns ----------------------------------------------------

// Hoodoo of the dunes: a stem of soft rock worn thin by the sand the wind carries, banded, under a harder
// cap of rock; the sand heaped at its foot and its tail downwind.
void hoodoo(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  if (detailed) sand_tail(mb, at, 0.55f * s, 2.0f, lighten(S.floor, 0.04f));
  const Part p = part(mb);
  const int seg = detailed ? 7 : 5;
  mb_cylinder(mb, v3(0, -0.05f, 0), 0.58f * s, 0.42f * s, 0.45f * s, seg, S.trunk_dark);
  mb_cylinder(mb, v3(0, 0.4f * s, 0), 0.42f * s, 0.3f * s, 0.7f * s, seg, S.trunk);
  mb_cylinder(mb, v3(0, 1.1f * s, 0), 0.3f * s, 0.36f * s, 0.55f * s, seg, lighten(S.trunk, 0.07f));
  mb_cylinder(mb, v3(0, 1.65f * s, 0), 0.36f * s, 0.26f * s, 0.45f * s, seg, S.trunk);
  jitter(mb, p.v0, 0.04f * s, h);
  const int v1 = mb->nv;
  mb_ellipsoid(mb, v3(0.06f * s, 2.22f * s, 0), v3(0.68f * s, 0.26f * s, 0.6f * s), seg, 3, S.leaf0);
  jitter(mb, v1, 0.06f * s, h + 5u);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// Needle of the canyon: a tall pinnacle in strata of ochre and red, narrower going up, its top broken.
void needle(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  const uint32_t c[4] = { S.wall_dark, S.wall_band, S.wall, S.wall_band2 };
  const int seg = detailed ? 6 : 5;
  float y = -0.05f, r = 0.6f * s;
  for (int k = 0; k < 5; ++k) {               // the strata, one on the other (no caps in between: they do not show)
    const float hh = (0.62f - 0.05f * (float)k) * s, r1 = r * (k & 1 ? 0.8f : 0.92f);
    pipe(mb, v3(0, y, 0), v3(0, y + hh, 0), r, r1, seg, c[k & 3]);
    y += hh;
    r = r1 * (k & 1 ? 1.08f : 0.95f);
  }
  mb_cylinder(mb, v3(0, y, 0), r, 0.5f * r, 0.3f * s, seg, S.wall_top);
  jitter(mb, p.v0, 0.05f * s, h);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.04f, S.rock_line);
  if (detailed) mars_rock(mb, S, at + v3(0.5f * s, 0, 0.35f * s), 0.42f * s, h + 3u, false, S.rock_dark);
}

// Ice spire of the pole (the "penitents" the sun carves out of the ice): blades of ice leaning together on
// a mound of snow, the pink dust in their folds.
void ice_spire(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  dome(mb, at + v3(0, -0.03f, 0), 0.72f * s, 0.28f * s, 0.66f * s, detailed ? 8 : 6, 1, lighten(S.floor, 0.04f));
  ice_shard(mb, at + v3(0, 0.1f, 0), normalize(v3(0.06f * hs((int)h, 1, 2), 1.0f, 0.05f)), 2.7f * s, 0.26f * s, S.leaf0, S.leaf1);
  ice_shard(mb, at + v3(0.3f * s, 0.05f, 0.12f * s), normalize(v3(0.45f, 1.0f, 0.2f)), 1.6f * s, 0.18f * s, S.leaf1, S.leaf0);
  ice_shard(mb, at + v3(-0.28f * s, 0.05f, 0.1f * s), normalize(v3(-0.4f, 1.0f, 0.25f)), 1.3f * s, 0.16f * s, S.leaf0, S.trunk);
  if (detailed) ice_shard(mb, at + v3(0.05f * s, 0.05f, -0.3f * s), normalize(v3(0.1f, 1.0f, -0.5f)), 1.1f * s, 0.14f * s, S.trunk,
                          S.leaf1);
}

// Column of basalt of the caldera: a cluster of hexagonal prisms of different heights (the lava cracked
// that way as it cooled).
void basalt_columns(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  for (int k = 0; k < 4; ++k) {
    const float a = 1.7f * (float)k + 0.4f, rr = k == 0 ? 0.0f : 0.3f * s;
    const float hg = (k == 0 ? 2.4f : 1.2f + 0.5f * hf((int)h, k, 3)) * s;
    const Vec3 b = v3(rr * d_cos(a), -0.05f, rr * d_sin(a));
    mb_cylinder(mb, b, 0.24f * s, 0.24f * s, hg, 6, (k & 1) ? S.trunk : S.trunk_dark);
    mb_cylinder(mb, b + v3(0, hg, 0), 0.24f * s, 0.2f * s, 0.06f * s, 6, S.leaf0);
  }
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

void mars_tree(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  switch (kind_of(S)) {
    case K_CANYON: needle(mb, S, at, s, h, detailed); break;
    case K_POLO: ice_spire(mb, S, at, s, h, detailed); break;
    case K_OLIMPO: basalt_columns(mb, S, at, s, h, detailed); break;
    default: hoodoo(mb, S, at, s, h, detailed); break;
  }
}

// --- 'o': rocks; on the pole the gear of the base -------------------------------------------------------

// The base of the pole around its great dome: the 'o' cells within 4 cells of a wall block of at least 3 x 3.
bool near_base(int cx, int cz) {
  for (int b = 0; b < B.nblocks; ++b) {
    const int bx = B.blk[b][0], bz = B.blk[b][1], bw = B.blk[b][2], bh = B.blk[b][3];
    if (bw < 3 || bh < 3) continue;
    if (cx >= bx - 4 && cx <= bx + bw + 3 && cz >= bz - 4 && cz <= bz + bh + 3) return true;
  }
  return false;
}

// Gear of the base: the antenna mast with its dish and its light, or a rack of solar panels tilted to the
// low sun, or the tanks of fuel on their skids.
void base_gear(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h) {
  const Part p = part(mb);
  const int v = (int)(h % 3u);
  if (v == 0) {
    mb_cylinder(mb, v3(0, 0, 0), 0.3f, 0.26f, 0.12f, 6, METAL_DARK);
    pipe(mb, v3(0, 0.1f, 0), v3(0, 2.3f, 0), 0.06f, 0.045f, 5, METAL);
    for (int k = 0; k < 3; ++k) {
      const float a = D_TWO_PI * (float)k / 3.0f;
      pipe(mb, v3(0, 1.4f, 0), v3(0.55f * d_cos(a), 0.0f, 0.55f * d_sin(a)), 0.012f, 0.012f, 3, METAL_DARK);   // the guy wires
    }
    const Part q = part(mb);
    dome(mb, v3(0, 0, 0), 0.36f, 0.14f, 0.36f, 8, 2, PAINT);
    place_xf(mb, q, xf_mul(xf_translate(v3(0, 1.75f, 0.1f)), xf_rot_x(1.1f)));
    outline(mb, p, 0.03f, S.outline);
    unlit(mb, true);
    mb_ellipsoid(mb, v3(0, 2.36f, 0), v3(0.07f, 0.07f, 0.07f), 5, 3, LAMP_RED);
    unlit(mb, false);
  } else if (v == 1) {
    pipe(mb, v3(-0.35f, 0, 0), v3(-0.35f, 0.62f, 0), 0.04f, 0.04f, 4, METAL_DARK);
    pipe(mb, v3(0.35f, 0, 0), v3(0.35f, 0.62f, 0), 0.04f, 0.04f, 4, METAL_DARK);
    const Part q = part(mb);
    mb_box(mb, v3(-0.62f, -0.03f, -0.4f), v3(0.62f, 0.03f, 0.4f), METAL);
    place_xf(mb, q, xf_mul(xf_translate(v3(0, 0.7f, 0)), xf_rot_x(0.75f)));
    outline(mb, p, 0.03f, S.outline);
    const Part r = part(mb);
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 2; ++j) {
        const float x = -0.45f + 0.3f * (float)i, z = -0.18f + 0.36f * (float)j;
        quad_up(mb, x - 0.13f, z - 0.16f, x + 0.13f, z + 0.16f, 0.035f, ((i + j) & 1) ? 0x22304E : 0x34507E);
      }
    place_xf(mb, r, xf_mul(xf_translate(v3(0, 0.7f, 0)), xf_rot_x(0.75f)));
  } else {
    for (int k = 0; k < 2; ++k) {
      const float x = -0.27f + 0.54f * (float)k;
      const Part q = part(mb);
      mb_cylinder(mb, v3(0, -0.5f, 0), 0.25f, 0.25f, 1.0f, 8, k ? PAINT : 0xD8DDE4);
      dome(mb, v3(0, 0.5f, 0), 0.25f, 0.14f, 0.25f, 8, 1, PAINT);
      place_xf(mb, q, xf_mul(xf_translate(v3(x, 0.38f, 0)), xf_rot_x(D_HALF_PI)));
    }
    mb_box(mb, v3(-0.6f, 0.0f, -0.6f), v3(0.6f, 0.1f, 0.6f), METAL_DARK);
    outline(mb, p, 0.03f, S.outline);
    box5(mb, v3(-0.53f, 0.3f, -0.51f), v3(0.53f, 0.46f, -0.45f), HAZARD);
  }
  place(mb, p, at, (float)((h >> 6) % 100u) * 0.01f - 0.5f, 1.0f);
}

// Block of ice of the pole: a chunk of clear ice with its facets, bluer at the foot, pink dust on top.
void ice_block(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.46f * s, -0.04f, -0.4f * s), v3(0.46f * s, 0.95f * s, 0.4f * s), 0.12f * s, S.rock);
  jitter(mb, p.v0, 0.07f * s, h);
  const int v1 = mb->nv;
  taper_box(mb, v3(0.4f * s, 0, 0.3f * s), 0.24f * s, 0.18f * s, -0.04f, 0.5f * s, S.rock_dark);
  jitter(mb, v1, 0.05f * s, h + 2u);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
  dome(mb, at + v3(0.05f * s, 0.86f * s, 0), 0.3f * s, 0.07f, 0.26f * s, 6, 1, lighten(S.floor, -0.06f));
}

// Boulder of the canyon: a block of layered rock fallen from the walls, its strata tilted.
void canyon_boulder(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.2f * s, 0), v3(0.56f * s, 0.32f * s, 0.46f * s), 6, 3, S.rock_dark);
  pipe(mb, v3(0, 0.34f * s, 0), v3(0, 0.46f * s, 0), 0.5f * s, 0.46f * s, 6, S.wall_band);
  mb_ellipsoid(mb, v3(0.04f * s, 0.6f * s, -0.02f * s), v3(0.46f * s, 0.32f * s, 0.4f * s), 6, 3, S.rock);
  jitter(mb, p.v0, 0.06f * s, h);
  place_xf(mb, p, xf_mul(xf_translate(at), xf_mul(xf_rot_y((float)((h >> 9) % 628u) * 0.01f), xf_rot_z(0.12f * hs((int)h, 3, 4)))));
  outline(mb, p, 0.035f, S.rock_line);
}

// Volcanic bomb of the caldera: a lump of basalt cracked open, the lava still glowing in its cracks.
void lava_bomb(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  mars_rock(mb, S, at, s, h, true, S.rock);
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = 2.1f * (float)k + (float)(h % 7u);
    const Vec3 o = at + v3(0.34f * s * d_cos(a), 0.3f * s, 0.3f * s * d_sin(a));
    const Vec3 t = v3(-d_sin(a), 0.0f, d_cos(a)) * (0.16f * s), up = v3(0, 0.14f * s, 0);
    quad_f(mb, o - t, o + t + up * 0.4f, o + t * 0.6f + up, o - t * 0.5f + up * 0.7f, v3(d_cos(a), 0.3f, d_sin(a)),
           k == 0 ? LAVA_HOT : LAVA);
  }
  unlit(mb, false);
}

void mars_rock_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.1f * hs(cx, cz, 41), 0, 0.1f * hs(cx, cz, 42));
  const float s = 1.12f + 0.2f * hs(cx, cz, 43);
  switch (kind_of(S)) {
    case K_POLO:
      if (near_base(cx, cz)) base_gear(mb, S, c, h);
      else ice_block(mb, S, at, s, h, true);
      return;
    case K_CANYON: canyon_boulder(mb, S, at, s, h); return;
    case K_OLIMPO: lava_bomb(mb, S, at, s, h); return;
    default: {
      // a rock polished by the sand, with its tail of sand downwind (when there is room for it)
      const Vec3 tail = at + v3(WIND_X, 0, WIND_Z) * 0.9f;
      if (level_type_at(B.L, tail.x, tail.z) == C_FLOOR) sand_tail(mb, at, 0.55f * s, 1.6f, lighten(S.floor, 0.05f));
      mars_rock(mb, S, at, s, h, true, (h & 4u) ? S.rock : lighten(S.rock, 0.06f));
      if ((h >> 3) % 3u == 0u) mars_rock(mb, S, at + v3(-0.36f, 0, 0.28f), 0.42f, h + 11u, false, S.rock_dark);
      return;
    }
  }
}

// --- '=': dune crests, ledges of rubble, ridges of snow, ridges of lava --------------------------------

// The mound of a cell reaches into those of the cells next to it (also on the diagonal), so that they
// merge into a ridge. Dunes: a gentle windward face and the steep slip face in shadow, the sharp crest;
// the pole: sastrugi, ridges of hard snow carved by the wind; the caldera: a ropy ridge of cooled lava
// with the glow in its seam; the canyon: a ledge of rubble.
void mars_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.2f);
  const float ex = (lw.w || lw.e) ? 0.8f : 0.62f, ez = (lw.n || lw.s) ? 0.8f : 0.62f;
  const float ox = (lw.e && !lw.w ? 0.12f : 0.0f) - (lw.w && !lw.e ? 0.12f : 0.0f);
  const float oz = (lw.s && !lw.n ? 0.12f : 0.0f) - (lw.n && !lw.s ? 0.12f : 0.0f);
  const int kd = kind_of(S);
  if (kd == K_CANYON) {
    dome(mb, c + v3(ox, -0.05f, oz), ex, 0.22f, ez, 8, 1, lighten(S.low, -0.12f));
    for (int k = 0; k < 3; ++k) {
      const Vec3 at = c + v3(0.3f * hs(cx + k, cz, 7), 0.12f, 0.3f * hs(cx, cz + k, 8));
      mars_rock(mb, S, at, 0.5f + 0.12f * hf(cx, cz, 9 + k), h + (uint32_t)k * 13u, false, k == 1 ? S.low_top : S.low);
    }
    return;
  }
  if (kd == K_DUNE || kd == K_POLO) {
    // A sharp ridge: towards every neighbour that is also a crest (or a wall) half a ridge with a triangular
    // section, so that the cells of a run make one ridge; the face towards the wind in the sun, the slip face
    // in shadow; a mound in the middle that joins the halves (and is the whole crest of a cell on its own).
    const float hw = 0.56f, top = LOW_H + 0.06f;
    const uint32_t sun = S.low, shade = lighten(S.low, kd == K_POLO ? -0.12f : -0.16f);
    dome(mb, c + v3(0, -0.03f, 0), hw, top, hw, 8, 1, S.low_top);
    for (int k = 0; k < 8; ++k) {
      static const int D8[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
      const int t = cell_or_void(B.L, cx + D8[k][0], cz + D8[k][1]);
      if (t != C_LOW && !(t == C_WALL && (k & 1) == 0)) continue;
      if (k & 1) {                              // a diagonal only where the two sides between are not crests
        const int a = cell_or_void(B.L, cx + D8[k][0], cz), b = cell_or_void(B.L, cx, cz + D8[k][1]);
        if (a == C_LOW || b == C_LOW) continue;
      }
      const Vec3 dir = normalize(v3((float)D8[k][0], 0, (float)D8[k][1])), sd = v3(-dir.z, 0, dir.x);
      const float len = (k & 1) ? 0.71f : 0.5f;
      const Vec3 r0 = c + v3(0, top, 0), r1 = c + dir * len + v3(0, top, 0);
      for (int s = -1; s <= 1; s += 2) {
        const Vec3 g0 = c + sd * (hw * (float)s) + v3(0, -0.03f, 0), g1 = c + dir * len + sd * (hw * (float)s) + v3(0, -0.03f, 0);
        const Vec3 out = sd * (float)s + v3(0, 0.9f, 0);
        quad_f(mb, g0, g1, r1, r0, out, out.x * WIND_X + out.z * WIND_Z > 0.0f ? shade : sun);
      }
    }
    if (kd == K_POLO && h % 2u == 0u) ice_shard(mb, c + v3(0.15f * hs(cx, cz, 5), 0.3f, 0.12f * hs(cx, cz, 6)),
                                                normalize(v3(0.3f, 1.0f, -0.2f)), 0.45f, 0.06f,
                                               S.leaf0, S.leaf1);
    return;
  }
  dome(mb, c + v3(ox, -0.06f, oz), ex + 0.1f, 0.18f, ez + 0.1f, 8, 1, lighten(S.low, -0.14f));
  dome(mb, c + v3(ox, -0.05f, oz), ex, LOW_H + 0.08f, ez, 8, 2, S.low);
  // the caldera: the seam of the ridge glows
  unlit(mb, true);
  const Vec3 a = c + v3(-0.4f * (lw.w || lw.e ? 1.0f : 0.5f), LOW_H + 0.035f, 0.05f * hs(cx, cz, 5));
  const Vec3 b = c + v3(0.4f * (lw.w || lw.e ? 1.0f : 0.5f), LOW_H + 0.035f, 0.05f * hs(cx, cz, 6));
  quad_f(mb, a + v3(0, 0, -0.04f), b + v3(0, 0, -0.04f), b + v3(0, 0, 0.04f), a + v3(0, 0, 0.04f), v3(0, 1, 0), LAVA);
  unlit(mb, false);
}

// --- 'c': blocks; ground decorations; where the monsters come out --------------------------------------

// 'c': a block of layered sandstone (dunes, canyon), of clear ice (the pole), three columns of basalt cut
// flat (the caldera).
void mars_block(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.08f * hs(cx, cz, 61);
  const int kd = kind_of(S);
  const Part p = part(mb);
  if (kd == K_OLIMPO) {
    for (int k = 0; k < 3; ++k) {
      const float a = D_TWO_PI * (float)k / 3.0f + 0.3f;
      const Vec3 b = v3(0.22f * d_cos(a), -0.03f, 0.22f * d_sin(a));
      mb_cylinder(mb, b, 0.27f, 0.27f, CRATE_H + 0.03f, 6, (k & 1) ? S.block : lighten(S.block, -0.08f));
    }
    outline(mb, p, 0.035f, S.outline);
    place(mb, p, c, yaw, 1.0f);
    return;
  }
  if (kd == K_POLO) {
    mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.12f, S.block);
    jitter(mb, p.v0, 0.02f, h);
    outline(mb, p, 0.035f, S.outline);
    box5(mb, v3(-0.32f, CRATE_H - 0.02f, -0.32f), v3(0.32f, CRATE_H + 0.03f, 0.32f), S.block_top);
    box5(mb, v3(-0.47f, 0.42f, -0.2f), v3(0.47f, 0.5f, 0.2f), lighten(S.block, -0.1f));   // a seam of dust in the ice
    place(mb, p, c, yaw, 1.0f);
    return;
  }
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.08f, S.block);
  jitter(mb, p.v0, 0.025f, h);
  outline(mb, p, 0.035f, S.outline);
  box5(mb, v3(-0.475f, 0.3f, -0.475f), v3(0.475f, 0.4f, 0.475f), lighten(S.block, -0.1f));   // the strata
  box5(mb, v3(-0.47f, 0.64f, -0.47f), v3(0.47f, 0.7f, 0.47f), lighten(S.block, 0.08f));
  box5(mb, v3(-0.36f, CRATE_H - 0.02f, -0.36f), v3(0.36f, CRATE_H + 0.015f, 0.36f), S.block_top);
  place(mb, p, c, yaw, 1.0f);
}

// Tracks of the old rover on the sand: two treads with their ribs, along yaw.
void tread_marks(MeshBuilder* mb, Vec3 at, float yaw, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), s = v3(f.z, 0, -f.x);
  for (int side = -1; side <= 1; side += 2) {
    const Vec3 o = at + s * (0.32f * (float)side) + v3(0, 0.015f, 0);
    for (int k = -1; k <= 1; ++k) {
      const Vec3 c = o + f * (0.3f * (float)k);
      quad_f(mb, c - f * 0.1f - s * 0.08f, c - f * 0.1f + s * 0.08f, c + f * 0.04f + s * 0.08f, c + f * 0.04f - s * 0.08f, v3(0, 1, 0),
             col);
    }
  }
}

// A marker of the trail of the base (the pole): a pole with its orange flag.
void trail_flag(MeshBuilder* mb, Vec3 at, uint32_t h) {
  pipe(mb, at, at + v3(0, 0.9f, 0), 0.018f, 0.015f, 3, METAL_DARK);
  const float a = (float)(h % 10u) * 0.1f;
  const Vec3 t = at + v3(0, 0.86f, 0), d = v3(d_cos(a) * 0.3f, -0.04f, d_sin(a) * 0.3f);
  tri_f(mb, t, t + d, t + v3(0, -0.18f, 0), v3(-d.z, 0, d.x), HAZARD);
  tri_f(mb, t, t + v3(0, -0.18f, 0), t + d, v3(d.z, 0, -d.x), lighten(HAZARD, -0.15f));
}

void mars_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const uint32_t v = h % 8u;
  const int kd = kind_of(S);
  if (ccell == C_PATH) {
    switch (kd) {
      case K_DUNE: tread_marks(mb, at, d_atan2(WIND_X, WIND_Z) * 0.3f + 0.4f * hs((int)h, 1, 3), lighten(S.path, -0.1f)); break;
      case K_POLO: if (v < 3) trail_flag(mb, at, h); break;
      case K_CANYON:                       // the rounded pebbles of the dry riverbed
        pebble(mb, at, 1.0f, lighten(S.path, 0.12f));
        pebble(mb, at + v3(0.25f, 0, -0.1f), 0.8f, lighten(S.path, -0.12f));
        break;
      default: if (v < 3) lava_crack(mb, at, 0.7f, (float)(h % 31u) * 0.2f, h); break;
    }
    return;
  }
  switch (kd) {
    case K_DUNE:
      if (v < 4) ripples(mb, at, 0.55f, S.floor, h);
      else if (v < 6) {
        pebble(mb, at, 1.0f, S.rock_dark);
        pebble(mb, at + v3(0.22f, 0, 0.1f), 0.7f, S.rock);
      }
      return;
    case K_CANYON:
      if (v < 3) {
        pebble(mb, at, 1.2f, S.rock_dark);
        pebble(mb, at + v3(-0.2f, 0, 0.14f), 0.8f, S.rock);
      } else if (v == 3) {
        ripples(mb, at, 0.4f, S.floor, h);
      }
      return;
    case K_POLO:
      if (v < 3) {                         // a swirl of pink dust on the ice
        mb_disc(mb, at + v3(0, 0.012f, 0), 0.32f + 0.12f * hf((int)h, 2, 3), 7, lighten(S.dirt, 0.12f));
      } else if (v < 5) {
        ice_shard(mb, at, normalize(v3(0.3f * hs((int)h, 1, 9), 1.0f, 0.3f * hs((int)h, 2, 9))), 0.3f, 0.05f, S.leaf0, S.leaf1);
      }
      return;
    default:
      if (v < 3) lava_crack(mb, at, 0.9f, (float)(h % 31u) * 0.2f, h);
      else if (v < 5) pebble(mb, at, 1.1f, S.rock_dark);
      return;
  }
}

// Where the monsters come out. Dunes and canyon: the burrow of the spiders, a dark hole lined with silk,
// the threads running out on the sand; the pole: a hole in the ice, blue inside, the frost around; the
// caldera: a vent, dark, with the glow deep down and a ring of scoria.
void mars_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const uint32_t h = hash2((int)(c.x * 4.0f), (int)(c.z * 4.0f), 77);
  const int kd = kind_of(S);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.03f, 0), 0.3f, 9, kd == K_POLO ? 0x1E2E4A : 0x140C0A);
  if (kd == K_OLIMPO) mb_disc(mb, c + v3(0, 0.034f, 0), 0.14f, 7, LAVA);
  unlit(mb, false);
  if (kd == K_POLO) {
    mb_ring(mb, c + v3(0, 0.028f, 0), 0.3f, 0.5f, 9, 0xFFFFFF);
    for (int j = 0; j < 3; ++j) {
      const float a = D_HALF_PI * (float)j + hf((int)h, j, 3);
      ice_shard(mb, c + v3(0.5f * d_cos(a), 0, 0.5f * d_sin(a)), normalize(v3(0.4f * d_cos(a), 1.0f, 0.4f * d_sin(a))), 0.28f, 0.05f,
                S.leaf0, S.leaf1);
    }
    return;
  }
  if (kd == K_OLIMPO) {
    mb_ring(mb, c + v3(0, 0.028f, 0), 0.3f, 0.52f, 9, lighten(S.floor, -0.2f));
    for (int j = 0; j < 5; ++j) {
      const float a = D_TWO_PI * (float)j / 5.0f + hf((int)h, j, 3);
      pebble(mb, c + v3(0.55f * d_cos(a), 0, 0.55f * d_sin(a)), 1.1f, lighten(S.floor, -0.3f));
    }
    return;
  }
  mb_ring(mb, c + v3(0, 0.028f, 0), 0.3f, 0.44f, 9, SILK_SHADE);
  for (int j = 0; j < 4; ++j) {                 // the threads of silk
    const float a = D_TWO_PI * (float)j / 4.0f + 0.7f * hf((int)h, j, 3), l = 0.8f + 0.4f * hf((int)h, j, 4);
    const Vec3 u = v3(d_cos(a), 0, d_sin(a)), sd = v3(-u.z, 0, u.x) * 0.018f;
    const Vec3 a0 = c + u * 0.42f + v3(0, 0.022f, 0), a1 = c + u * l + v3(0, 0.022f, 0);
    quad_f(mb, a0 - sd, a0 + sd, a1 + sd * 0.4f, a1 - sd * 0.4f, v3(0, 1, 0), SILK);
  }
}

// --- set pieces on the wall blocks ---------------------------------------------------------------------

// The old lander of the dunes (3 x 3 and more): a six-sided body in gold foil on three legs with their
// round feet, the white deck with the dish of the antenna and the mast of the weather station, the arm
// that dug in the sand; half buried by the sand on its lee side. On the sand next to it, the parachute that
// brought it down, spread out, with its cords.
void lander(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const Part p = part(mb);
  const float y0 = 0.62f, y1 = 1.12f;
  mb_cylinder(mb, v3(0, y0, 0), 0.95f, 0.95f, y1 - y0, 6, FOIL);
  mb_cylinder(mb, v3(0, y0 + 0.2f, 0), 0.97f, 0.97f, 0.08f, 6, FOIL_DARK);
  mb_cylinder(mb, v3(0, y1, 0), 0.9f, 0.8f, 0.1f, 6, PAINT);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.5f;
    const Vec3 d = v3(d_cos(a), 0, d_sin(a));
    const Vec3 top = d * 0.75f + v3(0, y0 + 0.1f, 0), knee = d * 1.15f + v3(0, 0.45f, 0), foot = d * 1.3f + v3(0, 0.08f, 0);
    pipe(mb, top, knee, 0.06f, 0.06f, 5, METAL);
    pipe(mb, knee, foot, 0.05f, 0.045f, 5, METAL);
    mb_cylinder(mb, foot - v3(0, 0.1f, 0), 0.22f, 0.18f, 0.08f, 7, METAL_DARK);
  }
  // the fins of the generator on the side, the arm reaching down to a trench in the sand
  for (int k = 0; k < 4; ++k) box5(mb, v3(-1.12f, y0 + 0.08f + 0.09f * (float)k, -0.32f), v3(-0.93f, y0 + 0.12f + 0.09f * (float)k, 0.32f),
                                   METAL_DARK);
  pipe(mb, v3(0.5f, y1 + 0.05f, 0.55f), v3(0.95f, 0.85f, 1.05f), 0.035f, 0.035f, 4, METAL);
  pipe(mb, v3(0.95f, 0.85f, 1.05f), v3(1.12f, 0.12f, 1.35f), 0.03f, 0.03f, 4, METAL);
  mb_box(mb, v3(1.02f, 0.02f, 1.27f), v3(1.22f, 0.16f, 1.45f), METAL_DARK);
  // the weather mast and the camera
  pipe(mb, v3(-0.45f, y1 + 0.1f, 0.35f), v3(-0.45f, y1 + 0.95f, 0.35f), 0.025f, 0.025f, 4, METAL_DARK);
  mb_box(mb, v3(-0.65f, y1 + 0.9f, 0.32f), v3(-0.25f, y1 + 0.95f, 0.38f), METAL);
  mb_cylinder(mb, v3(0.2f, y1 + 0.1f, 0.5f), 0.1f, 0.1f, 0.45f, 6, METAL_DARK);
  outline(mb, p, 0.04f, S.outline);
  // the dish, turned to the sky where the Earth was
  pipe(mb, v3(0.25f, y1 + 0.1f, -0.4f), v3(0.25f, y1 + 0.55f, -0.4f), 0.03f, 0.03f, 4, METAL_DARK);
  const Part q = part(mb);
  dome(mb, v3(0, 0, 0), 0.48f, 0.12f, 0.48f, 9, 2, PAINT);
  place_xf(mb, q, xf_mul(xf_translate(v3(0.25f, y1 + 0.5f, -0.4f)), xf_rot_x(-2.3f)));
  unlit(mb, true);
  mb_ellipsoid(mb, v3(0.2f, y1 + 0.6f, 0.5f), v3(0.06f, 0.06f, 0.06f), 5, 3, LAMP_AMBER);
  unlit(mb, false);
  place(mb, p, r.mid + v3(0, S.block_y - 0.12f, 0), 0.3f, 1.2f);
  // the sand the wind heaped against it, on its lee side (behind it, seen from the play camera)
  dome(mb, r.mid + v3(0.9f * WIND_X, -0.05f, 0.9f * WIND_Z), 1.5f, 0.55f, 1.2f, 8, 2, lighten(S.floor, 0.05f));
  // the parachute: a spread disc of orange and white gores lying on free sand near the block, its cords
  const float px = r.x1 + 2.2f, pz = r.mid.z + 1.6f;
  if (clear_ground(v3(px, 0, pz), 1.3f)) {
    const Vec3 pc = v3(px, 0.03f, pz);
    for (int k = 0; k < 8; ++k) {
      const float a0 = D_TWO_PI * (float)k / 8.0f, a1 = D_TWO_PI * (float)(k + 1) / 8.0f;
      const Vec3 p0 = pc + v3(1.15f * d_cos(a0), 0.05f * (float)(k & 1), 0.85f * d_sin(a0));
      const Vec3 p1 = pc + v3(1.15f * d_cos(a1), 0.05f * (float)((k + 1) & 1), 0.85f * d_sin(a1));
      tri_f(mb, pc + v3(0, 0.1f, 0), p0, p1, v3(0, 1, 0), (k & 1) ? PAINT : HAZARD);
    }
    for (int k = 0; k < 3; ++k) {
      const Vec3 a = pc + v3(-1.1f, 0, -0.3f + 0.3f * (float)k), b = v3(r.x1 - 0.1f, 0.6f, r.mid.z + 0.2f * (float)(k - 1));
      const Vec3 sd = v3(0, 0, 0.015f);
      quad_f(mb, a - sd, a + sd, b + sd, b - sd, v3(0, 1, 0), SILK_SHADE);
    }
  }
}

// A yardang of the dunes (2 x 2): a long ridge of rock shaped by the wind like an upturned hull, blunt
// where the wind comes from and tapering downwind, in bands of red rock.
void yardang(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const Part p = part(mb);
  const float s = 0.55f * (r.shortest + 0.4f);
  mb_ellipsoid(mb, v3(0, 0.6f * s, 0), v3(1.05f * s, 1.05f * s, 1.6f * s), 8, 4, S.wall);
  jitter(mb, p.v0, 0.07f * s, h);
  const int v1 = mb->nv;
  mb_ellipsoid(mb, v3(0, 0.2f * s, -0.15f * s), v3(1.18f * s, 0.5f * s, 1.7f * s), 8, 2, S.wall_band2);
  jitter(mb, v1, 0.05f * s, h + 3u);
  const int v2 = mb->nv;
  mb_ellipsoid(mb, v3(0, 1.55f * s, -0.3f * s), v3(0.6f * s, 0.32f * s, 0.9f * s), 7, 2, S.wall_band);
  jitter(mb, v2, 0.05f * s, h + 4u);
  place(mb, p, r.mid + v3(0, S.block_y, 0), d_atan2(WIND_X, WIND_Z), 1.0f);
  outline(mb, p, 0.045f, S.outline);
  sand_tail(mb, r.mid + v3(WIND_X, 0, WIND_Z) * (1.1f * s), 1.0f * s, 1.5f, lighten(S.floor, 0.05f));
}

// A butte of the canyon (any block): a tower of rock in strata, flat on top, rising over the walls, with
// the scree at its foot.
void butte(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float w = r.x1 - r.x0 - 0.15f, d = r.z1 - r.z0 - 0.15f;
  const float hgt = 2.2f + 0.5f * r.shortest + 0.4f * hf(r.bx, r.bz, 7);
  const uint32_t c[6] = { S.wall_dark, S.wall_band2, S.wall, S.wall_band, S.wall_band2, S.wall };
  const Part p = part(mb);
  strata(mb, w, d, 0.0f, hgt, c, 6, S.wall_top, 0.06f);
  jitter(mb, p.v0, 0.04f, h);
  outline(mb, p, 0.045f, S.outline);
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.04f * hs(r.bx, r.bz, 3), 1.0f);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.6f + 0.4f * hs(r.bx, k, 9);
    const Vec3 at = r.mid + v3((0.5f * w + 0.15f) * d_cos(a), 0, (0.5f * d + 0.15f) * d_sin(a));
    mars_rock(mb, S, at + v3(0, S.block_y, 0), 0.38f + 0.15f * hf(r.bz, k, 8), h + (uint32_t)k, false, S.rock_dark);
  }
}

// The great dome of the base of the pole (3 x 3 and more): a white dome on a ring wall, its panels marked,
// the ring of windows lit from inside, the airlock tunnel to the south, the antenna and the flag on top.
void base_dome(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const float R = 0.5f * r.shortest + 0.1f;
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), R, R, 0.55f, 14, 0xD9DEE6);
  dome(mb, v3(0, 0.55f, 0), R, 0.95f * R, R, 14, 4, PAINT);
  // the tunnel of the airlock, towards the camera
  const Part t = part(mb);
  mb_cylinder(mb, v3(0, -0.45f, 0), 0.42f, 0.42f, 0.9f, 8, 0xD9DEE6);
  place_xf(mb, t, xf_mul(xf_translate(v3(0, 0.42f, R + 0.25f)), xf_rot_x(D_HALF_PI)));
  mb_box(mb, v3(-0.3f, 0.0f, R + 0.68f), v3(0.3f, 0.75f, R + 0.74f), METAL_DARK);
  // the antenna on the top
  pipe(mb, v3(0.2f * R, 1.4f * R, 0), v3(0.2f * R, 1.4f * R + 0.9f, 0), 0.03f, 0.025f, 4, METAL_DARK);
  outline(mb, p, 0.045f, S.outline);
  // the seams of the panels and the band of hazard paint at the foot
  for (int k = 0; k < 7; ++k) {
    const float a = D_TWO_PI * (float)k / 7.0f + 0.2f;
    const Vec3 u = v3(d_cos(a), 0, d_sin(a));
    for (int j = 0; j < 3; ++j) {
      const float t0 = D_HALF_PI * (float)j / 3.0f, t1 = D_HALF_PI * (float)(j + 1) / 3.0f;
      const Vec3 a0 = u * (R * 1.005f * d_cos(t0)) + v3(0, 0.55f + 0.95f * R * 1.005f * d_sin(t0), 0);
      const Vec3 a1 = u * (R * 1.005f * d_cos(t1)) + v3(0, 0.55f + 0.95f * R * 1.005f * d_sin(t1), 0);
      const Vec3 sd = v3(-u.z, 0, u.x) * 0.025f;
      quad_f(mb, a0 - sd, a0 + sd, a1 + sd, a1 - sd, a0 + a1, 0xB8C0CC);
    }
  }
  for (int k = 0; k < 14; ++k) {
    const float a0 = D_TWO_PI * (float)k / 14.0f, a1 = D_TWO_PI * (float)(k + 1) / 14.0f;
    const Vec3 u0 = v3(d_cos(a0), 0, d_sin(a0)) * (R + 0.01f), u1 = v3(d_cos(a1), 0, d_sin(a1)) * (R + 0.01f);
    quad_f(mb, u0 + v3(0, 0.04f, 0), u1 + v3(0, 0.04f, 0), u1 + v3(0, 0.16f, 0), u0 + v3(0, 0.16f, 0), u0 + u1,
           (k & 1) ? HAZARD : 0x2A2A30);
  }
  unlit(mb, true);
  for (int k = 0; k < 9; ++k) {
    const float a = D_PI * (float)k / 8.0f;                 // the windows, on the half towards the camera
    const Vec3 u = v3(d_cos(a), 0, d_sin(a)), sd = v3(-u.z, 0, u.x);
    const Vec3 c = u * (R + 0.012f) + v3(0, 0.36f, 0);
    quad_f(mb, c - sd * 0.12f - v3(0, 0.07f, 0), c + sd * 0.12f - v3(0, 0.07f, 0), c + sd * 0.12f + v3(0, 0.07f, 0),
           c - sd * 0.12f + v3(0, 0.07f, 0), u,
           LAMP_AMBER);
  }
  mb_ellipsoid(mb, v3(0.2f * R, 1.4f * R + 0.95f, 0), v3(0.07f, 0.07f, 0.07f), 5, 3, LAMP_RED);
  unlit(mb, false);
  // the flag of the base on its pole
  pipe(mb, v3(-0.35f * R, 1.3f * R, 0.2f), v3(-0.35f * R, 1.3f * R + 1.1f, 0.2f), 0.025f, 0.02f, 4, METAL);
  const Vec3 ft = v3(-0.35f * R, 1.3f * R + 1.05f, 0.2f);
  quad_f(mb, ft, ft + v3(0.6f, 0, 0), ft + v3(0.6f, -0.36f, 0), ft + v3(0, -0.36f, 0), v3(0, 0, 1), 0x2F6FD0);
  quad_f(mb, ft + v3(0, -0.12f, 0.005f), ft + v3(0.6f, -0.12f, 0.005f), ft + v3(0.6f, -0.24f, 0.005f), ft + v3(0, -0.24f, 0.005f),
         v3(0, 0, 1), PAINT);
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.0f, 1.0f);
}

// A module of the base (2 x 2): a white cylinder lying on its skids, with its round window and a dish.
void base_module(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const float L = r.x1 - r.x0 - 0.2f, R = 0.62f;
  const Part p = part(mb);
  const Part q = part(mb);
  mb_cylinder(mb, v3(0, -0.5f * L, 0), R, R, L, 10, PAINT);
  place_xf(mb, q, xf_mul(xf_translate(v3(0, R + 0.18f, 0)), xf_rot_z(D_HALF_PI)));
  for (int s = -1; s <= 1; s += 2) mb_box(mb, v3(-0.5f * L, 0.0f, (float)s * 0.45f - 0.07f), v3(0.5f * L, 0.22f, (float)s * 0.45f + 0.07f),
                                          METAL_DARK);
  pipe(mb, v3(0.3f, 2.0f * R + 0.15f, 0), v3(0.3f, 2.0f * R + 0.55f, 0), 0.025f, 0.025f, 4, METAL_DARK);
  const Part d = part(mb);
  dome(mb, v3(0, 0, 0), 0.3f, 0.1f, 0.3f, 8, 1, PAINT);
  place_xf(mb, d, xf_mul(xf_translate(v3(0.3f, 2.0f * R + 0.55f, 0)), xf_rot_x(-2.4f)));
  outline(mb, p, 0.04f, S.outline);
  box5(mb, v3(-0.5f * L + 0.05f, R + 0.12f, R - 0.02f), v3(0.5f * L - 0.05f, R + 0.24f, R + 0.04f), 0x3C6EC8);
  // the round window on the side towards the camera, lit from inside
  unlit(mb, true);
  Vec3 wnd[10];
  wnd[0] = v3(0.0f, R + 0.55f, 0.9f * R + 0.02f);
  for (int k = 0; k < 9; ++k) {
    const float a = D_TWO_PI * (float)k / 8.0f;
    wnd[k + 1] = wnd[0] + v3(0.16f * d_cos(a), 0.16f * d_sin(a), 0.0f);
  }
  fan_f(mb, wnd, 10, v3(0, 0, 1), LAMP_AMBER);
  unlit(mb, false);
  place_xf(mb, p, xf_translate(r.mid + v3(0, S.block_y, 0)));
}

// A spatter cone of the caldera (any block): a little volcano of scoria, the lava glowing in its mouth and
// running down a crack on its side.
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
  for (int k = 0; k < 4; ++k) {                  // the crack on the side towards the camera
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

void dune_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 3 && r.bh >= 3) lander(mb, S, r);
  else yardang(mb, S, r);
}
void polo_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 3 && r.bh >= 3) base_dome(mb, S, r);
  else base_module(mb, S, r);
}

// --- edges of walls, platforms and ravines --------------------------------------------------------------

// Cliff of the dunes: red sandstone in the layers the old dunes left, the talus of sand at its foot, the
// top worn round.
void dune_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.26f, ybot);
  pf_seg(p, 0.26f, 0.05f, lighten(S.floor, -0.04f));
  pf_seg(p, 0.1f, 0.26f, S.wall_dark);
  pf_seg(p, 0.08f, 0.6f, S.wall);
  pf_seg(p, 0.11f, 0.66f, S.wall_band);
  pf_seg(p, 0.05f, 0.74f, S.wall_line, true);
  pf_seg(p, 0.05f, 1.06f, lighten(S.wall, 0.05f));
  pf_seg(p, 0.09f, 1.14f, S.wall_band2);
  pf_seg(p, 0.04f, 1.2f, S.wall_line, true);
  pf_seg(p, 0.04f, 1.46f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.26f, ybot, yh);
}

// Wall of the canyon: the strata of the great canyon, bold, red and ochre and brown, the scree at its foot.
void canyon_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.2f, ybot);
  pf_seg(p, 0.2f, 0.08f, S.wall_dark);
  pf_seg(p, 0.08f, 0.28f, S.wall_dark);
  pf_seg(p, 0.08f, 0.5f, S.wall_band2);
  pf_seg(p, 0.12f, 0.56f, S.wall_band);
  pf_seg(p, 0.06f, 0.82f, S.wall);
  pf_seg(p, 0.1f, 0.88f, S.wall_trim);
  pf_seg(p, 0.05f, 1.12f, S.wall_band2);
  pf_seg(p, 0.08f, 1.2f, S.wall_band);
  pf_seg(p, 0.03f, 1.44f, S.wall);
  pf_seg(p, 0.05f, 1.5f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.2f, ybot, yh);
}

// Cliff of ice: the layers of the polar cap, white and pink with dust, the cold shadow at the foot.
void polo_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.14f, ybot);
  pf_seg(p, 0.14f, 0.1f, S.wall_dark);
  pf_seg(p, 0.08f, 0.32f, S.wall);
  pf_seg(p, 0.08f, 0.4f, S.wall_band);
  pf_seg(p, 0.07f, 0.66f, lighten(S.wall, 0.08f));
  pf_seg(p, 0.07f, 0.72f, S.wall_band2);
  pf_seg(p, 0.05f, 1.0f, S.wall);
  pf_seg(p, 0.05f, 1.08f, S.wall_band);
  pf_seg(p, 0.03f, 1.36f, lighten(S.wall, 0.1f));
  pf_seg(p, 0.08f, 1.5f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.14f, ybot, yh);
}

// Wall of the caldera: dark lava in flows piled one on the other, a seam still glowing low down.
void olimpo_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.18f, ybot);
  pf_seg(p, 0.18f, 0.06f, S.wall_dark);
  pf_seg(p, 0.1f, 0.2f, S.wall_dark);
  pf_seg(p, 0.1f, 0.26f, LAVA_DIM, true);
  pf_seg(p, 0.08f, 0.58f, S.wall);
  pf_seg(p, 0.12f, 0.66f, S.wall_band);
  pf_seg(p, 0.06f, 0.96f, S.wall_band2);
  pf_seg(p, 0.1f, 1.04f, S.wall_band);
  pf_seg(p, 0.04f, 1.38f, S.wall);
  pf_seg(p, 0.06f, 1.48f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.18f, ybot, yh);
}

void mars_wall(Profile* p, const Style& S, float ybot, float yh) {
  switch (kind_of(S)) {
    case K_CANYON: canyon_wall(p, S, ybot, yh); break;
    case K_POLO: polo_wall(p, S, ybot, yh); break;
    case K_OLIMPO: olimpo_wall(p, S, ybot, yh); break;
    default: dune_wall(p, S, ybot, yh); break;
  }
}

// Terrace or ledge: a darker foot, a stratum, the edge (on the pole a lip of snow).
void mars_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.1f, 0.12f, S.wall_dark);
  pf_seg(p, 0.06f, 0.36f, S.plat_side);
  pf_seg(p, 0.09f, 0.42f, S.plat_trim);
  pf_seg(p, 0.04f, 0.48f, S.wall_line, true);
  pf_seg(p, 0.04f, 0.7f, lighten(S.plat_side, 0.06f));
  pf_seg(p, kind_of(S) == K_POLO ? 0.05f : 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// Ravine: from the dark bottom of dust (a wide strip, so that the deep ground of the common code never
// shows) the walls in layers close in going down, darker and darker; at the top the crumbling lip. On the
// pole a crevasse: blue ice going down into the dark, the white lip.
void mars_pit(Profile* p, const Style& S, float yh) {
  const float yb = PIT_WATER_Y + 0.08f;
  const bool ice = kind_of(S) == K_POLO;
  pf_pt(p, 2.7f, yb);
  pf_seg(p, 0.66f, yb, ice ? 0x0C1428 : 0x1A0A06, true);
  pf_seg(p, 0.46f, -1.6f, ice ? 0x1C3258 : 0x2E120A, true);
  pf_seg(p, 0.3f, -1.05f, ice ? 0x3A6494 : lighten(S.wall_dark, -0.35f), true);
  pf_seg(p, 0.13f, -0.45f, ice ? 0x86AEDA : lighten(S.wall_band2, -0.15f));
  pf_seg(p, 0.03f, -0.06f, ice ? 0xD2E6F8 : S.wall_band);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// At the foot of the walls facing the map: stones fallen from them; on the dunes the sand the wind piled
// against them, on the pole drifts of snow; in the caldera the glow of the lava under the wall.
void mars_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  const Vec3 mid = (p0 + p1) * 0.5f;
  if (outside_kind(key_world(mid.x + n.x * 0.6f, mid.z + n.z * 0.6f))) return;   // the side towards the landscape
  const int kd = kind_of(S);
  for (float t = 0.9f; t < len - 0.5f; t += 3.1f) {
    const Vec3 c = p0 + u * t + n * 0.3f;
    const uint32_t h = hash2((int)(c.x * 3.0f), (int)(c.z * 3.0f), 151);
    if ((h & 3u) == 0u) continue;
    if (kd == K_DUNE || kd == K_POLO) {
      if ((h & 3u) == 1u && level_type_at(B.L, c.x + n.x * 0.5f, c.z + n.z * 0.5f) == C_FLOOR) {
        const Part p = part(mb);
        dome(mb, v3(0, -0.04f, 0), 0.5f, 0.38f, 0.95f, 7, 1, kd == K_POLO ? 0xFFFFFF : lighten(S.floor, 0.05f));
        place_xf(mb, p, xf_mul(xf_translate(c + n * 0.05f), xf_rot_y(d_atan2(u.x, u.z))));
        continue;
      }
    }
    if (kd == K_OLIMPO && (h & 3u) == 1u) {
      lava_crack(mb, c + n * 0.1f, 0.8f, d_atan2(u.x, u.z), h);
      continue;
    }
    if (kd == K_POLO) ice_shard(mb, c, normalize(v3(n.x * 0.5f, 1.0f, n.z * 0.5f)), 0.4f + 0.2f * hf((int)h, 1, 2), 0.07f, S.leaf0,
                                S.leaf1);
    else mars_rock(mb, S, c, 0.3f + 0.14f * hf((int)h, 1, 2), h, false, S.wall_dark);
  }
}

// Along the lip of the ravines: stones and pebbles about to fall; on the pole shards of ice.
void mars_pit_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.4f) return;
  const Vec3 u = d * (1.0f / len);
  const bool ice = kind_of(S) == K_POLO;
  for (float t = 0.3f + 0.4f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.2f; t += 0.85f) {
    const Vec3 c = p0 + u * t - n * 0.18f;
    const uint32_t h = hash2((int)(c.x * 5.0f), (int)(c.z * 5.0f), 153);
    if (ice) {
      if (h % 3u != 0u) ice_shard(mb, c, normalize(v3(-n.x * 0.4f, 1.0f, -n.z * 0.4f) + u * (0.3f * hs((int)h, 1, 2))),
                                  0.3f + 0.15f * hf((int)h, 2, 3), 0.05f,
                                  S.leaf0, S.leaf1);
    } else if (h % 3u == 0u) {
      pebble(mb, c, 1.1f, S.rock_dark);
    } else if (h % 3u == 1u) {
      pebble(mb, c, 0.7f, S.rock);
    }
  }
}

// --- the distant landscape -----------------------------------------------------------------------------

// The sky of Mars to the south, where the menus look (the character choice shows the horizon under the
// title): a wall far away in bands, pale at the horizon and butterscotch higher up, with the distant hills
// against it, hazy with dust (unlit, like the sky); the small pale sun with its bluish halo; over the
// caldera, on the two sides of the title, the two moons: Phobos big and lumpy, Deimos small. Built only
// where the menus see it.
void mars_sky(const Style& S, bool moons, uint32_t ridge) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const float z = st.z + 104.0f;
  static const uint32_t BAND[5] = { 0xEBC9A0, 0xE3BA8E, 0xDAAB7E, 0xCF9C70, 0xC28C62 };
  static const float BY[6] = { -4.0f, 2.2f, 4.4f, 6.8f, 9.5f, 30.0f };
  for (int k = -4; k < 4; ++k) {
    const float x0 = st.x + 24.0f * (float)k, x1 = x0 + 24.0f;
    if (!far_seen(0.5f * (x0 + x1), z, 14.0f)) continue;
    MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), z);
    unlit(mb, true);
    for (int b = 0; b < 5; ++b) quad_f(mb, v3(x0, BY[b], z), v3(x1, BY[b], z), v3(x1, BY[b + 1], z), v3(x0, BY[b + 1], z), v3(0, 0, -1),
                                       BAND[b]);
    // the far hills: a jagged line against the sky, and a nearer one a little darker
    for (int row = 0; row < 2; ++row) {
      const float zr = z - 6.0f - 10.0f * (float)row, top = row ? 1.2f : 1.9f;
      const uint32_t col = row ? lighten(ridge, -0.08f) : ridge;
      for (int i = 0; i < 6; ++i) {
        const float xa = x0 + 4.0f * (float)i, xb = xa + 4.0f;
        const float ya = 0.6f + top * hf(k * 6 + i, 3 + row, 871), yb = 0.6f + top * hf(k * 6 + i + 1, 3 + row, 871);
        quad_f(mb, v3(xa, -2.0f, zr), v3(xb, -2.0f, zr), v3(xb, yb, zr), v3(xa, ya, zr), v3(0, 0, -1), col);
      }
    }
    unlit(mb, false);
  }
  MeshBuilder* mb = 0;
  auto disc = [&](Vec3 c, float rx, float ry, uint32_t col, int seg) {
    Vec3 pts[20];
    pts[0] = c;
    for (int k = 0; k < seg && k < 19; ++k)
      pts[k + 1] = c + v3(rx * d_cos(D_TWO_PI * (float)k / (float)(seg - 1)), ry * d_sin(D_TWO_PI * (float)k / (float)(seg - 1)), 0.0f);
    fan_f(mb, pts, seg + 1 < 20 ? seg + 1 : 20, v3(0, 0, -1), col);
  };
  if (!moons) {
    const Vec3 sun = v3(st.x + 40.0f, 6.2f, z - 0.3f);
    if (!far_seen(sun.x, z, 4.0f)) return;
    mb = scene_mb(sun.x, z);
    unlit(mb, true);
    disc(sun, 1.9f, 1.9f, 0xD6CBC0, 16);                     // the halo, bluish around the sun of Mars
    disc(sun + v3(0, 0, -0.05f), 1.2f, 1.2f, 0xC2D4E0, 14);
    disc(sun + v3(0, 0, -0.1f), 0.6f, 0.6f, 0xFFFBF0, 12);
    unlit(mb, false);
    return;
  }
  // Phobos to the right of the title (looking south the right is west), Deimos to its left
  const Vec3 ph = v3(st.x - 42.0f, 5.3f, z - 0.4f), de = v3(st.x + 38.0f, 5.9f, z - 0.4f);
  if (far_seen(ph.x, z, 5.0f)) {
    mb = scene_mb(ph.x, z);
    unlit(mb, true);
    disc(ph, 3.0f, 2.4f, 0x9A8676, 16);
    disc(ph + v3(0.8f, 0.4f, -0.05f), 0.75f, 0.55f, 0x7A685A, 9);      // the great crater (Stickney)
    disc(ph + v3(-1.0f, -0.7f, -0.05f), 0.45f, 0.35f, 0x82705F, 8);
    disc(ph + v3(-1.5f, 0.0f, -0.08f), 1.4f, 2.0f, 0x6A5A4C, 10);      // the shadow side
    unlit(mb, false);
  }
  if (far_seen(de.x, z, 3.0f)) {
    mb = scene_mb(de.x, z);
    unlit(mb, true);
    disc(de, 1.3f, 1.1f, 0xB2A292, 12);
    disc(de + v3(-0.5f, 0.0f, -0.05f), 0.65f, 0.95f, 0x84766A, 9);
    unlit(mb, false);
  }
}

// Barchan dune of the landscape at (x, z): a crescent of sand with its horns downwind, the sunny windward
// back and the slip face in shadow.
void barchan(MeshBuilder* mb, float x, float z, float s, uint32_t sand, int seg) {
  const float yaw = d_atan2(WIND_X, WIND_Z);
  const Part p = part(mb);
  dome(mb, v3(0, -0.1f, 0), 2.6f * s, 1.0f * s, 2.0f * s, seg, 2, lighten(sand, 0.03f));
  for (int k = -1; k <= 1; k += 2) dome(mb, v3(1.9f * s * (float)k, -0.1f, 1.4f * s), 1.0f * s, 0.45f * s, 1.7f * s, 6, 1, sand);
  tri_f(mb, v3(-1.9f * s, 0.0f, 0.6f * s), v3(1.9f * s, 0.0f, 0.6f * s), v3(0, 0.95f * s, 0.15f * s), v3(0, 0.6f, 1),
        lighten(sand, -0.12f));
  place(mb, p, v3(x, 0, z), yaw, 1.0f);
}

void dune_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  // dunes on the strip around the map (small) and beyond, where the menus and the end of the map look
  for (int gz = -18; gz <= 18; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 7.0f + 2.6f * hs(gx, gz, 501), z = cz + (float)gz * 7.0f + 2.6f * hs(gx, gz, 502);
      const float d = out_dist(x, z), s = d > 14.0f ? 1.6f + 0.6f * hf(gx, gz, 503) : 0.8f + 0.3f * hf(gx, gz, 503);
      if (d < 3.4f * s + 1.5f || d > 80.0f || hf(gx, gz, 505) > 0.6f) continue;
      if (!shown(x, z, 3.0f * s)) continue;
      barchan(scene_mb(x, z), x, z, s, lighten(S.out, 0.04f * hs(gx, gz, 507)), d > 14.0f ? 9 : 7);
    }
  // rocks and wind-carved hoodoos scattered on the strip
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 5.5f + 2.0f * hs(gx, gz, 511), z = cz + (float)gz * 5.5f + 2.0f * hs(gx, gz, 512);
      const float d = out_dist(x, z);
      if (d < 2.5f || hf(gx, gz, 513) > 0.3f || !in_ring(x, z, 0.0f)) continue;
      const uint32_t h = hash2(gx, gz, 514);
      if (h % 4u == 0u) hoodoo(scene_mb(x, z), S, v3(x, 0, z), 0.9f + 0.3f * hf(gx, gz, 515), h, false);
      else mars_rock(scene_mb(x, z), S, v3(x, 0, z), 0.7f + 0.6f * hf(gx, gz, 515), h, false, S.rock);
    }
  // mesas far to the south, under the sky
  for (int k = 0; k < 5; ++k) {
    const float x = cx - 60.0f + 30.0f * (float)k + 8.0f * hs(k, 1, 521), z = cz + hz + 70.0f + 12.0f * hf(k, 2, 521);
    if (!far_seen(x, z, 10.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    const float w = 9.0f + 6.0f * hf(k, 3, 521), hgt = 2.2f + 2.0f * hf(k, 4, 521);
    unlit(mb, true);                              // hazy with dust, far away
    tier(mb, x - w, z - 4.0f, x + w, z + 4.0f, 2.2f, -0.5f, hgt, mix(S.wall, 0xE3BA8E, 0.5f), mix(S.wall_top, 0xE3BA8E, 0.5f));
    unlit(mb, false);
  }
  mars_sky(S, false, 0xD49C74);
}

// The walls of the great canyon: terraces of layered rock that rise going away from the map on the west
// and on the east (the floor of the canyon goes on to the north and to the south), seen beside the map by
// the play camera; far away to the south the canyon goes on between its walls.
void canyon_side(const Style& S, float x_edge, float dir, float z0, float z1) {
  const int T = 4;
  const uint32_t c[4] = { S.wall_band2, S.wall, S.wall_band, S.wall_dark };
  for (float z = z0; z < z1; z += 6.0f) {
    const float za = z, zb = z + 6.0f, zm = 0.5f * (za + zb);
    for (int t = 0; t < T; ++t) {
      const float wob = 0.8f * hs((int)(za * 0.2f), t, 531 + (int)(dir > 0.0f));
      const float xa = x_edge + dir * (1.5f + 3.2f * (float)t + wob), xb = xa + dir * 3.2f;
      const float y0 = 1.2f + 2.4f * (float)t, y1 = y0 + 2.4f;
      if (!shown(0.5f * (xa + xb), zm, 6.0f)) continue;
      MeshBuilder* mb = scene_mb(0.5f * (xa + xb), zm);
      quad_f(mb, v3(xa, y0 - 2.6f, za), v3(xa, y0 - 2.6f, zb), v3(xa, y1, zb), v3(xa, y1, za), v3(-dir, 0.1f, 0), c[t & 3]);
      quad_f(mb, v3(xa, y1 - 0.9f, za), v3(xa, y1 - 0.9f, zb), v3(xa - dir * 0.02f, y1 - 0.6f, zb), v3(xa - dir * 0.02f, y1 - 0.6f, za),
             v3(-dir, 0.1f, 0),
             lighten(c[t & 3], 0.1f));
      quad_f(mb, v3(xa, y1, za), v3(xa, y1, zb), v3(xb, y1, zb), v3(xb, y1, za), v3(0, 1, 0), lighten(S.out, -0.04f * (float)t));
    }
  }
}

void canyon_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const float z0 = cz - hz - 70.0f, z1 = cz + hz + 110.0f;
  canyon_side(S, cx - hx - 5.0f, -1.0f, z0, z1);
  canyon_side(S, cx + hx + 5.0f, 1.0f, z0, z1);
  // boulders and needles on the floor around the map
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 5.0f + 2.0f * hs(gx, gz, 541), z = cz + (float)gz * 5.0f + 2.0f * hs(gx, gz, 542);
      const float d = out_dist(x, z);
      if (d < 2.5f || hf(gx, gz, 543) > 0.32f || fabsf(x - cx) > hx + 4.5f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 70.0f || !far_seen(x, z, 3.0f))) continue;
      const uint32_t h = hash2(gx, gz, 544);
      if (h % 3u == 0u) needle(scene_mb(x, z), S, v3(x, 0, z), strip ? 1.0f : 1.8f, h, false);
      else mars_rock(scene_mb(x, z), S, v3(x, 0, z), (strip ? 0.8f : 1.6f) * (0.7f + 0.6f * hf(gx, gz, 545)), h, false, S.rock);
    }
  // the mesas down the canyon to the south
  for (int k = 0; k < 4; ++k) {
    const float x = cx - 30.0f + 20.0f * (float)k + 5.0f * hs(k, 1, 551), z = cz + hz + 45.0f + 25.0f * hf(k, 2, 551);
    if (!far_seen(x, z, 8.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    const float w = 4.0f + 3.0f * hf(k, 3, 551), hgt = 3.0f + 3.0f * hf(k, 4, 551);
    unlit(mb, true);                              // hazy with dust, far away
    tier(mb, x - w, z - w, x + w, z + w, 0.8f, -0.5f, 0.45f * hgt, mix(S.wall_band2, 0xE3BA8E, 0.45f), mix(S.wall_band, 0xE3BA8E, 0.45f));
    tier(mb, x - w + 0.8f, z - w + 0.8f, x + w - 0.8f, z + w - 0.8f, 0.8f, 0.45f * hgt, hgt, mix(S.wall, 0xE3BA8E, 0.45f),
         mix(S.wall_top, 0xE3BA8E, 0.45f));
    unlit(mb, false);
  }
  mars_sky(S, false, 0xC8906A);
}

// The polar cap around the map: low scarps of ice in layers (the troughs that wind round the cap), drifts,
// spires; far to the south the scarps go on, white and pink, under the pale sky.
void polo_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int gz = -18; gz <= 18; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 6.0f + 2.4f * hs(gx, gz, 561), z = cz + (float)gz * 6.0f + 2.4f * hs(gx, gz, 562);
      const float d = out_dist(x, z);
      if (d < 3.0f || d > 75.0f || hf(gx, gz, 563) > 0.5f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && !far_seen(x, z, 6.0f)) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t h = hash2(gx, gz, 564);
      const float s = strip ? 1.0f : 2.2f;
      if (h % 3u == 0u) {
        // a scarp of ice in layers, curved
        const float yaw = 0.6f * hs(gx, gz, 565), w = 3.5f * s, hgt = (0.6f + 0.5f * hf(gx, gz, 566)) * s;
        const Part p = part(mb);
        tier(mb, -w, -1.2f * s, w, 1.2f * s, 0.3f * s, -0.2f, 0.5f * hgt, S.wall_band, lighten(S.floor, 0.03f));
        tier(mb, -w + 0.4f * s, -0.9f * s, w - 0.4f * s, 0.7f * s, 0.3f * s, 0.5f * hgt, hgt, S.wall, S.wall_top);
        place(mb, p, v3(x, 0, z), yaw, 1.0f);
      } else if (h % 3u == 1u) {
        dome(mb, v3(x, -0.08f, z), 2.4f * s, 0.5f * s, 1.4f * s, 8, 1, lighten(S.out, 0.05f));
      } else if (strip) {
        ice_spire(mb, S, v3(x, 0, z), 0.8f + 0.4f * hf(gx, gz, 567), h, false);
      }
    }
  mars_sky(S, false, 0xE2D0CE);
}

// The rim of the caldera around the arena: walls of dark lava rising in terraces from the arena's wall (an
// ellipse that holds all of it), with the seams of lava still glowing and the boulders fallen on them; low
// to the south, where the rim is broken and the menus look out at the sky with the two moons.
void caldera_rim(const Style& S) {
  const Level* L = B.L;
  int x0 = L->W, x1 = -1, z0 = L->H, z1 = -1;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx)
      if (L->cell[cz][cx] == C_WALL && B.blk_at[cz][cx] < 0) {
        x0 = cx < x0 ? cx : x0; x1 = cx > x1 ? cx : x1;
        z0 = cz < z0 ? cz : z0; z1 = cz > z1 ? cz : z1;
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
  const float depth = 1.8f, rise = 1.0f, base = WALL_H + 0.05f;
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
      if (((uint32_t)i * 5u + (uint32_t)t * 3u) % 7u == 0u) {     // a seam of lava along the riser
        unlit(mb, true);
        const float ym = y + 0.35f * rise * lift;
        quad_f(mb, P(r0 - 0.02f, c0, s0, ym), P(r0 - 0.02f, c1, s1, ym), P(r0 - 0.02f, c1, s1, ym + 0.12f),
               P(r0 - 0.02f, c0, s0, ym + 0.12f), inward, LAVA);
        unlit(mb, false);
      }
    }
    const uint32_t h = hash2(i, 7, 861);
    if (h % 3u == 0u) {
      const int t = (int)((h >> 4) % (uint32_t)T);
      const float r = 0.2f + depth * ((float)t + 0.5f), y = base * lift + rise * lift * (float)(t + 1);
      mars_rock(mb, S, P(r, d_cos(tm), d_sin(tm), y), 0.7f + 0.6f * hf(i, 7, 862), h, false, S.rock);
    }
  }
}

void olimpo_far(const Style& S) {
  caldera_rim(S);
  mars_sky(S, true, 0xA27660);
}

// --- gates ---------------------------------------------------------------------------------------------

// A leaf of the storm shutter: panels of corrugated metal in a dark frame, the stripes of hazard paint at
// the foot, a little window; on the pole the white door of the base with the blue band.
void shutter_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, len, -0.02f, 1.62f, 0.09f, S.gate, 0.02f, 0.035f);
  for (float s = 0.16f; s < len - 0.08f; s += 0.16f) g.box(s - 0.03f, s + 0.03f, 0.48f, 1.56f, 0.1f, lighten(S.gate, -0.12f), 0.0f, 0.0f);
  int k = 0;
  for (float s = 0.1f; s < len - 0.18f; s += 0.36f, ++k) g.box(s, s + 0.17f, 0.04f, 0.4f, 0.105f, (k & 1) ? 0x2A2A30 : S.deco1, 0.0f, 0.0f);
  if (len > 0.8f) g.box(0.5f * len - 0.16f, 0.5f * len + 0.16f, 1.12f, 1.36f, 0.11f, 0x2A3850, 0.0f, 0.0f);
  g.box(0.08f, len - 0.04f, 0.42f, 0.48f, 0.11f, S.gate_metal, 0.0f, 0.0f);
  g.box(len - 0.05f, len, -0.02f, 1.63f, 0.1f, S.gate_dark, 0.0f, 0.0f);
}

// A pillar of flat stones piled up beside the passage, with the pole of the windsock on top (the sock
// points where the wind of the dunes goes); on the pole a mast of the base with its light.
void cairn_post(MeshBuilder* mb, const Style& S, Vec3 base) {
  const Part p = part(mb);
  const uint32_t h = hash2((int)(base.x * 3.0f), (int)(base.z * 3.0f), 41);
  float y = 0.0f;
  for (int k = 0; k < 4; ++k) {
    const float hh = 0.5f + 0.08f * hf((int)h, k, 2), w = 0.5f - 0.04f * (float)k;
    const Part q = part(mb);
    taper_box(mb, v3(0, 0, 0), w, w - 0.06f, 0.0f, hh, (k & 1) ? S.wall : S.wall_band);
    place(mb, q, v3(0.04f * hs((int)h, k, 3), y, 0.04f * hs((int)h, k, 4)), 0.2f * hs((int)h, k, 5), 1.0f);
    y += hh;
  }
  pipe(mb, v3(0, y, 0), v3(0, y + 1.0f, 0), 0.035f, 0.03f, 4, METAL_DARK);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
  // the windsock: a cone in bands of orange and white
  const Part s = part(mb);
  const float yaw = d_atan2(WIND_X, WIND_Z);
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw));
  for (int k = 0; k < 3; ++k) {
    const Vec3 a = f * (0.06f + 0.28f * (float)k), b = f * (0.06f + 0.28f * (float)(k + 1));
    pipe(mb, a + v3(0, -0.02f * (float)k, 0), b + v3(0, -0.02f * (float)(k + 1), 0), 0.15f - 0.035f * (float)k,
         0.15f - 0.035f * (float)(k + 1), 6,
         (k & 1) ? PAINT : HAZARD);
  }
  place(mb, s, base + v3(0, y + 0.86f, 0), 0.0f, 1.0f);
  if (kind_of(S) == K_POLO) {
    unlit(mb, true);
    mb_ellipsoid(mb, base + v3(0, y + 1.08f, 0), v3(0.09f, 0.09f, 0.09f), 5, 3, LAMP_RED);
    unlit(mb, false);
  }
}

// --- moving objects ------------------------------------------------------------------------------------

// '*': a dry shrub of the dunes (a tangle of bare twigs, rust and ochre, round as a tumbleweed); on the pole
// a cluster of ice crystals; in the caldera crystals of sulphur.
void mars_bush(MeshBuilder* mb, const Style& S) {
  const int kd = kind_of(S);
  if (kd == K_POLO || kd == K_OLIMPO) {
    const Part p = part(mb);
    dome(mb, v3(0, 0, 0), 0.42f, 0.16f, 0.4f, 7, 1, S.bush1);
    outline(mb, p, 0.03f, S.bush_line);
    for (int k = 0; k < 6; ++k) {
      const float a = 1.05f * (float)k + 0.3f, lean = 0.3f + 0.3f * hf(k, 3, 7);
      const Vec3 d = normalize(v3(lean * d_cos(a), 1.0f, lean * d_sin(a)));
      ice_shard(mb, v3(0.14f * d_cos(a), 0.06f, 0.14f * d_sin(a)), d, 0.5f + 0.3f * hf(k, 4, 7), 0.07f, S.bush0, S.bush_flower);
    }
    return;
  }
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.38f, 0), v3(0.46f, 0.36f, 0.44f), 7, 3, S.bush0);
  mb_ellipsoid(mb, v3(0.2f, 0.3f, 0.16f), v3(0.28f, 0.26f, 0.27f), 5, 3, S.bush1);
  outline(mb, p, 0.035f, S.bush_line);
  for (int k = 0; k < 9; ++k) {                 // the twigs sticking out of the tangle
    const float a = 2.4f * (float)k, e = 0.3f + 0.5f * hf(k, 1, 7);
    const Vec3 d = normalize(v3(d_cos(a), e, d_sin(a)));
    pipe(mb, v3(0, 0.38f, 0) + d * 0.3f, v3(0, 0.38f, 0) + d * (0.58f + 0.12f * hf(k, 2, 7)), 0.022f, 0.01f, 3, S.bush_line);
  }
  if (S.bush_flower)
    for (int k = 0; k < 3; ++k) pebble(mb, v3(0.3f * d_cos(2.1f * (float)k), 0.6f, 0.28f * d_sin(2.1f * (float)k)), 0.5f, S.bush_flower);
}

// '"': tall dry stalks that hide everyone; on the pole blades of frost.
void mars_grass(MeshBuilder* mb, const Style& S) {
  const int kd = kind_of(S);
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.12f, 0.46f, 7, 1, S.bush1);
  outline(mb, p, 0.03f, S.bush_line);
  if (kd == K_POLO) {
    for (int k = 0; k < 7; ++k) {
      const float a = 2.4f * (float)k + 0.3f, rr = 0.1f + 0.28f * hf(k, 7, 2);
      ice_shard(mb, v3(rr * d_cos(a), 0.03f, rr * d_sin(a)), normalize(v3(0.25f * d_cos(a), 1.0f, 0.25f * d_sin(a))),
                0.8f + 0.4f * hf(k, 7, 3), 0.05f, S.bush0,
                S.bush_flower);
    }
    return;
  }
  blades(mb, 13, 0.42f, 0.8f, 0.35f, 0.06f, S.bush0, S.bush_flower, 7);
}

// 'x', 'X': a supply pod dropped from orbit, white with the orange band (the green band and the green light
// with the talisman inside), its little fins; on the pole an insulated crate of the base.
void supply_pod(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  const Part p = part(mb);
  if (kind_of(S) == K_POLO) {
    mb_bevel_box(mb, v3(-0.4f, 0.0f, -0.34f), v3(0.4f, 0.82f, 0.34f), 0.05f, PAINT);
    outline(mb, p, 0.035f, S.outline);
    box5(mb, v3(-0.41f, 0.3f, -0.35f), v3(0.41f, 0.48f, 0.35f), tal ? mark : 0x3C6EC8);
    box5(mb, v3(-0.3f, 0.82f, -0.24f), v3(0.3f, 0.88f, 0.24f), METAL_DARK);
  } else {
    mb_cylinder(mb, v3(0, 0, 0), 0.34f, 0.36f, 0.62f, 10, PAINT);
    dome(mb, v3(0, 0.62f, 0), 0.36f, 0.24f, 0.36f, 10, 2, 0xD8DCE2);
    outline(mb, p, 0.035f, S.outline);
    pipe(mb, v3(0, 0.26f, 0), v3(0, 0.42f, 0), 0.372f, 0.364f, 10, tal ? mark : HAZARD);
    for (int k = 0; k < 3; ++k) {
      const float a = D_TWO_PI * (float)k / 3.0f + 0.3f;
      const Vec3 u = v3(d_cos(a), 0, d_sin(a));
      tri_f(mb, u * 0.34f, u * 0.5f, u * 0.34f + v3(0, 0.3f, 0), v3(-u.z, 0, u.x), METAL_DARK);
      tri_f(mb, u * 0.34f, u * 0.34f + v3(0, 0.3f, 0), u * 0.5f, v3(u.z, 0, -u.x), METAL_DARK);
    }
  }
  if (tal) {
    unlit(mb, true);
    mb_ellipsoid(mb, v3(0, 0.9f, 0), v3(0.07f, 0.07f, 0.07f), 5, 3, mark);
    unlit(mb, false);
  }
}

// 'T': a spring pad of the expedition.
void spring_pad(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.47f, 0.44f, 0.07f, 10, METAL_DARK);
  outline(mb, p, 0.03f, S.outline);
  for (int k = 0; k < 3; ++k) mb_cylinder(mb, v3(0, 0.07f + 0.025f * (float)k, 0), 0.3f, 0.3f, 0.015f, 8, METAL);
  mb_cylinder(mb, v3(0, 0.15f, 0), 0.46f, 0.46f, 0.045f, 10, S.tramp_body);
  unlit(mb, true);
  mb_ring(mb, v3(0, 0.2f, 0), 0.17f, 0.27f, 10, S.tramp_skin);
  unlit(mb, false);
}

// The spiders' nest (target of "abbatti"): a mound of sand wrapped in white silk, the threads spun round
// it and tied to the ground, the dark mouths of the tunnels; the signs that pulse are the clutches of eggs
// in the silk and the eyes of a spider in each mouth.
const float NEST_TOP = 1.35f;
void nest_target(MeshBuilder* mb, const Style& S, int d) {
  const uint32_t silk = S.target_stone, sand = S.target_band, dark = S.target_band2;
  if (d == DM_TARGET) {
    const Part p = part(mb);
    dome(mb, v3(0, -0.02f, 0), 0.8f, 0.55f, 0.76f, 10, 2, sand);
    dome(mb, v3(0.02f, 0.2f, -0.02f), 0.6f, NEST_TOP - 0.2f, 0.58f, 10, 3, silk);
    for (int k = 0; k < 5; ++k) {                 // the guy threads to the ground
      const float a = D_TWO_PI * (float)k / 5.0f + 0.4f, ca = d_cos(a), sa = d_sin(a);
      pipe(mb, v3(ca * 0.98f, 0.0f, sa * 0.98f), v3(ca * 0.3f, 1.0f, sa * 0.3f), 0.022f, 0.018f, 3, SILK_SHADE);
    }
    outline(mb, p, 0.04f, TARGET_INK);
    for (int k = 0; k < 3; ++k) {                 // threads wound round the mound
      const float y = 0.45f + 0.25f * (float)k, u = (y - 0.2f) / (NEST_TOP - 0.2f);   // on the silk dome
      const float r = 0.6f * sqrtf(fmaxf(0.0f, 1.0f - u * u)) + 0.015f;
      pipe(mb, v3(0, y, 0), v3(0, y + 0.03f, 0), r, r * 0.98f, 10, SILK_SHADE);
    }
    unlit(mb, true);
    for (int k = 0; k < 3; ++k) {                 // the mouths of the tunnels
      const float a = D_TWO_PI * (float)k / 3.0f + 1.0f;
      mb_ellipsoid(mb, v3(d_cos(a) * 0.66f, 0.26f, d_sin(a) * 0.64f), v3(0.16f, 0.12f, 0.16f), 6, 2, dark);
    }
    unlit(mb, false);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 1.0f + D_PI / 3.0f;
    const float ca = d_cos(a), sa = d_sin(a);
    for (int e = 0; e < 3; ++e) {
      const Vec3 egg = v3(ca * 0.5f + 0.09f * (float)(e - 1) * sa, 0.78f + 0.07f * (float)(e & 1), sa * 0.5f - 0.09f * (float)(e - 1) * ca);
      mb_ellipsoid(mb, egg, v3(0.075f, 0.095f, 0.075f), 5, 3, col);
    }
    const float b = a - D_PI / 3.0f;              // the eyes in the mouth of the tunnel
    for (int s = -1; s <= 1; s += 2) {
      const Vec3 e = v3(d_cos(b) * 0.76f + 0.05f * (float)s * -d_sin(b), 0.3f, d_sin(b) * 0.74f + 0.05f * (float)s * d_cos(b));
      mb_ellipsoid(mb, e, v3(0.03f, 0.03f, 0.03f), 4, 2, col);
    }
  }
  mb_ellipsoid(mb, v3(0, NEST_TOP + 0.02f, 0), v3(0.1f, 0.08f, 0.1f), 6, 3, col);
  unlit(mb, false);
}

// The probe of "scorta": a little robot that walks on three-spoked wheels (each spoke a curved leg with its
// foot, so that turning they step), a body in gold foil with the white deck and the two wings of solar
// panels; its load is the head on the mast, with the two eyes of the cameras and the light that blinks.
void probe(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.34f, 0.28f, -0.46f), v3(0.34f, 0.56f, 0.46f), 0.06f, FOIL);
      mb_bevel_box(mb, v3(-0.37f, 0.54f, -0.44f), v3(0.37f, 0.6f, 0.42f), 0.02f, PAINT);
      for (int s = -1; s <= 1; s += 2)        // the axles
        pipe(mb, v3(0.3f * (float)s, CART_WHEEL_Y + 0.02f, -CART_WHEEL_Z),
             v3((CART_WHEEL_X - 0.05f) * (float)s, CART_WHEEL_Y, -CART_WHEEL_Z), 0.035f, 0.035f, 4,
             METAL_DARK);
      for (int s = -1; s <= 1; s += 2)
        pipe(mb, v3(0.3f * (float)s, CART_WHEEL_Y + 0.02f, CART_WHEEL_Z), v3((CART_WHEEL_X - 0.05f) * (float)s, CART_WHEEL_Y, CART_WHEEL_Z),
             0.035f, 0.035f, 4,
             METAL_DARK);
      outline(mb, p, 0.035f, S.outline);
      for (int s = -1; s <= 1; s += 2) {      // the solar wings, a little raised
        const Part w = part(mb);
        mb_box(mb, v3(0.0f, -0.02f, -0.36f), v3(0.42f, 0.02f, 0.36f), METAL_DARK);
        place_xf(mb, w, xf_mul(xf_translate(v3(0.36f * (float)s, 0.6f, 0.0f)), xf_rot_z(0.22f * (float)s + (s < 0 ? D_PI : 0.0f))));
        const Part c = part(mb);
        for (int i = 0; i < 2; ++i)
          for (int j = 0; j < 3; ++j) quad_up(mb, 0.03f + 0.2f * (float)i, -0.33f + 0.23f * (float)j, 0.2f + 0.2f * (float)i,
                                              -0.12f + 0.23f * (float)j, 0.025f,
                                              ((i + j) & 1) ? 0x22304E : 0x34507E);
        place_xf(mb, c, xf_mul(xf_translate(v3(0.36f * (float)s, 0.6f, 0.0f)), xf_rot_z(0.22f * (float)s + (s < 0 ? D_PI : 0.0f))));
      }
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      const Part w = part(mb);
      mb_cylinder(mb, v3(0, -0.07f, 0), 0.07f, 0.07f, 0.14f, 6, METAL);
      for (int k = 0; k < 3; ++k) {            // the three legs, bent like a hook, with their feet
        const float a = D_TWO_PI * (float)k / 3.0f;
        const Vec3 u = v3(d_cos(a), 0, d_sin(a)), t = v3(-d_sin(a), 0, d_cos(a));
        const Vec3 m = u * (0.6f * CART_WHEEL_R) + t * 0.05f, e = u * CART_WHEEL_R + t * 0.08f;
        pipe(mb, u * 0.05f, m, 0.035f, 0.03f, 4, METAL_DARK);
        pipe(mb, m, e, 0.03f, 0.025f, 4, METAL_DARK);
        mb_box(mb, e - v3(0.03f, 0.06f, 0.03f), e + v3(0.03f, 0.06f, 0.03f), 0x3A3632);
      }
      place_xf(mb, w, xf_rot_z(D_HALF_PI));
      outline(mb, p, 0.022f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      pipe(mb, v3(0, 0.08f, -0.2f), v3(0, 0.5f, -0.2f), 0.03f, 0.03f, 5, METAL_DARK);
      mb_bevel_box(mb, v3(-0.17f, 0.48f, -0.32f), v3(0.17f, 0.66f, -0.12f), 0.03f, PAINT);
      pipe(mb, v3(0.1f, 0.66f, -0.28f), v3(0.14f, 0.95f, -0.3f), 0.012f, 0.01f, 3, METAL);
      outline(mb, p, 0.03f, S.outline);
      unlit(mb, true);
      for (int s = -1; s <= 1; s += 2) {        // the two eyes of the cameras, looking ahead
        Vec3 e[8];
        e[0] = v3(0.075f * (float)s, 0.57f, -0.115f);
        for (int k = 0; k < 7; ++k) {
          const float a = D_TWO_PI * (float)k / 6.0f;
          e[k + 1] = v3(0.075f * (float)s + 0.045f * d_cos(a), 0.57f + 0.045f * d_sin(a), -0.115f);
        }
        fan_f(mb, e, 8, v3(0, 0, 1), 0x1E3A6E);
        const float gx = 0.075f * (float)s;
        quad_f(mb, v3(gx + 0.01f, 0.585f, -0.113f), v3(gx + 0.03f, 0.585f, -0.113f), v3(gx + 0.03f, 0.605f, -0.113f),
               v3(gx + 0.01f, 0.605f, -0.113f),
               v3(0, 0, 1), 0xFFFFFF);
      }
      mb_ellipsoid(mb, v3(0.14f, 0.97f, -0.3f), v3(0.04f, 0.04f, 0.04f), 5, 3, LAMP_GREEN);
      unlit(mb, false);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

// The palette rows follow the order of Style (level_look.h): ground (floor, path: the old rover's tracks, the
// dry riverbed, the trail of the base; bed, dirt under the rocks and the nests, water (none on Mars: dark),
// the outside, out2, pave: the lip of the ravines), foam and bank, walls, platforms (terraces and ledges),
// objects (trunk and leaves: the stems and caps of the hoodoos, the needles, the ice, the basalt), gates,
// the outline; then the parameters and the hooks, the same for the four styles.
#define MARTE_HOOKS                                                                                                   \
  mars_tree, mars_rock_cell, mars_low_wall, mars_block, NULL, mars_deco, mars_spawn

const Style LOOK_DUNE = {
  { MUS_DUNE, 2.0f, N_("NIDI %d/%d"), N_("SONDA"), {} },
  // Le Dune Rosse: rust-red sand, darker where the old rover packed it, a light lip on the ravines.
  0xC8693E, 0xAE5834, 0xB85E38, 0xA6532F, 0x3A1A10, 0x24100A, 0xC4683F, 0xB65E37, 0xE09068, 0.05f, 0.05f,
  0xF0D8C8, 0x8A4A2E,
  0xA24E2E, 0xC46E48, 0x6E2E1A, 0xB65E38, 0x8A3E24, 0xD08A5E, 0x55220F, 0.3f,
  0xAE5A36, 0xCE7C52, 0x8E4426, 0.22f,
  0xB06440, 0x8A4A2E, 0xC27A52, 0xD8A070, 0x40180C,
  0x9A4A2C, 0x6E2C18, 0x3A160A,
  0xCC7244, 0xE08C5C,
  0xA8522F, 0xC46C44,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0xD8D4CE, 0x5E626C, 0xA8ADB5,
  0x2A120A,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  6.0f, 4, false, false, false, 0.08f, 0xB65E38, 0x6E4A3A, false,
  0.0f, 0, 0x9E5A34, 0xB8743E, 0x3A1A0C, 0, 0xE8742A, 0xF0F2F5, SILK, 0xB86A40, 0x1A0C08,
  // hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece
  MARTE_HOOKS, dune_piece,
  // wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing, landscape
  mars_wall, mars_plat, mars_pit, mars_wall_dressing, mars_pit_dressing, dune_far,
  // gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target
  shutter_leaf, cairn_post, NULL, mars_bush, mars_grass, supply_pod, spring_pad, nest_target,
  // (0.7) den, escort
  NULL, probe,
};

const Style LOOK_CANYON = {
  { MUS_CANYON, 2.0f, N_("NIDI %d/%d"), N_("SONDA"), {} },
  // Valles Marineris: the ochre floor of the canyon, the dry riverbed paler with its pebbles, red cliffs in
  // bold strata of ochre, red and brown.
  0xC07E48, 0xCC9662, 0xB07040, 0xA0643A, 0x3A1A10, 0x24100A, 0xBA7A46, 0xAC6E40, 0xDCA676, 0.06f, 0.06f,
  0xF0D8C8, 0x8A5A36,
  0xA65A38, 0xC07E50, 0x5E2C1A, 0xC88250, 0x7C3A22, 0xD8A06C, 0x4A2010, 0.24f,
  0xB06A40, 0xC88C58, 0x8A4A2A, 0.2f,
  0xB06A40, 0x7C3A22, 0xC27E50, 0xD49A68, 0x40200C,
  0x9C5434, 0x6E3420, 0x3A180A,
  0xA86440, 0xC0825A,
  0xAA6038, 0xC88A5C,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0xD8D4CE, 0x5E626C, 0xA8ADB5,
  0x2A140A,
  6.0f, 4, false, false, false, 0.08f, 0xB07040, 0x6E4A3A, false,
  0.0f, 0, 0xA06A3A, 0xBA8448, 0x3A200C, 0, 0xE8742A, 0xF0F2F5, SILK, 0xC08050, 0x1A0C08,
  MARTE_HOOKS, butte,
  mars_wall, mars_plat, mars_pit, mars_wall_dressing, mars_pit_dressing, canyon_far,
  shutter_leaf, cairn_post, NULL, mars_bush, mars_grass, supply_pod, spring_pad, nest_target,
  NULL, probe,
};

const Style LOOK_POLO = {
  { MUS_POLO, 2.0f, N_("NIDI %d/%d"), N_("SONDA"), {} },
  // Il Polo Nord: white ice with a pink tint of dust, the packed trail of the base pinker, cliffs of ice in
  // layers of white and pink, the crevasses with a bright white lip; the ice blocks and spires bluish.
  0xEDE2E0, 0xDCC6C2, 0xE6D4D2, 0xD2B4B0, 0x1E2A44, 0x121A30, 0xEADFDD, 0xE0D2D0, 0xFBF8F8, 0.035f, 0.04f,
  0xFFFFFF, 0xB8A4A4,
  0xC8D4E2, 0xF6F4F6, 0x8EA2BC, 0xE2BEBA, 0xB4928F, 0xFFFFFF, 0x7C6E7A, 0.32f,
  0xD6DEE8, 0xF4F0F2, 0xB4BED0, 0.26f,
  0xB8CCE2, 0x96B0CE, 0xDCEAF6, 0xC4DAF0, 0x3A4A62,
  0xBCD0E6, 0x90A8C6, 0x44546C,
  0xF4EEEE, 0xFFFFFF,
  0xC6DAEE, 0xEEF6FC,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0xF0F2F5, 0x5E6A7A, 0xA8B2C0,
  0x3A3444,
  6.0f, 4, false, false, false, 0.08f, 0xE4D8D6, 0x8A7E80, false,
  0.0f, 0, 0xE6F2FC, 0xB4CCE6, 0x3A4A62, 0xFFFFFF, 0xE8742A, 0xF0F2F5, SILK, 0xD2B8B4, 0x1A1418,
  MARTE_HOOKS, polo_piece,
  mars_wall, mars_plat, mars_pit, mars_wall_dressing, mars_pit_dressing, polo_far,
  shutter_leaf, cairn_post, NULL, mars_bush, mars_grass, supply_pod, spring_pad, nest_target,
  NULL, probe,
};

const Style LOOK_OLIMPO = {
  { MUS_OLIMPO, 2.0f, N_("NIDI %d/%d"), N_("SONDA"), {} },
  // Il Monte Olimpo: the floor of the caldera, basalt dusted with red (not too dark: whoever plays and the
  // moons must stand out), the walls of dark lava with the seams still glowing, the columns of basalt.
  0x7A5546, 0x6A4A3E, 0x6E4C40, 0x5E4036, 0x2A140E, 0x1A0C08, 0x6E4C40, 0x644438, 0x96705C, 0.06f, 0.06f,
  0xF0D8C8, 0x4A3028,
  0x4E3832, 0x6C4E44, 0x2C1E1A, 0x5E443C, 0x3C2A26, 0x80604E, 0x1E1210, 0.3f,
  0x58403A, 0x765648, 0x3E2C26, 0.22f,
  0x4A3A36, 0x3A2C28, 0x6E5246, 0x5E463C, 0x1E1412,
  0x50403A, 0x342622, 0x1A100E,
  0x4A3630, 0x6A4C40,
  0x4C3C38, 0x6A5248,
  0xEDE6DA, 0xE8742A, 0x3C6EC8,
  0xD8D4CE, 0x5E626C, 0xA8ADB5,
  0x1A0E0A,
  7.0f, 4, false, false, false, 0.08f, 0x6E4C40, 0x4A3A36, false,
  0.0f, 0, 0xF2D24A, 0x8C6A3A, 0x3A2A10, 0xFFF0A0, 0xE8742A, 0xF0F2F5, SILK, 0x8A6250, 0x1A0C08,
  MARTE_HOOKS, spatter_cone,
  mars_wall, mars_plat, mars_pit, mars_wall_dressing, mars_pit_dressing, olimpo_far,
  shutter_leaf, cairn_post, NULL, mars_bush, mars_grass, supply_pod, spring_pad, nest_target,
  NULL, probe,
};

#undef MARTE_HOOKS

}  // namespace mapstyle

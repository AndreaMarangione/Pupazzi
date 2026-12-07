// (0.7) The look of the maps of the Moon: the styles Mare della Tranquillita', Crateri, Lato nascosto
// and the worm's den (Tana), with their palettes, parameters and hooks (level_look.h). Registered in
// worlds/styles.cpp.
//
// What says "Moon" from the play camera: grey regolith dotted with small craters, angular boulders,
// crevasses that are dark gashes with a bright lip of ejecta, cliffs of layered rock; the old probe
// with its flag and its instruments (Tranquillita'), crater rims and smooth crater floors (Crateri),
// glowing crystals and alien plants on dark basalt (Lato nascosto: a dark mood, but whatever matters
// in the game stays bright), the worm's dens in the floor of a great crater (Tana). Beyond the border
// the cratered plain goes on; far to the south, where the menus look, the black sky with the stars
// and the Earth (not on the far side, which never sees it).
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*: where the drawing puts the rover's wheels
#include "engine/audio.h"
#include "engine/lang.h"
#include <string.h>

namespace mapstyle {
extern const Style LOOK_TRANQUILLITA, LOOK_CRATERI, LOOK_LATO_NASCOSTO, LOOK_TANA;
}

namespace {

using namespace mapstyle;

// Glowing colours (unlit): the crystals and the alien plants of the far side, the lights of the base.
const uint32_t GLOW_CYAN = 0x8AFBEF, GLOW_TEAL = 0x3FD8CC, GLOW_VIOLET = 0xC9A2FF, GLOW_AMBER = 0xFFC861;
const uint32_t SPACE = 0x04050B;              // the black sky
const uint32_t METAL = 0xC9CED6, METAL_DARK = 0x8C929C, FOIL = 0xD9A440, FOIL_DARK = 0xA8792A;

bool far_side(const Style& S) { return &S == &LOOK_LATO_NASCOSTO; }

// --- helpers ------------------------------------------------------------------------------------

// Knocks the vertices from v0 on out of shape by up to j (the faces stay joined): rocks, rubble.
void jitter(MeshBuilder* mb, int v0, float j, uint32_t h) {
  for (int i = v0; i < mb->nv; ++i) {
    mb->v[i].x += j * hs((int)h, i, 11);
    mb->v[i].y += 0.6f * j * hs((int)h, i, 12);
    mb->v[i].z += j * hs((int)h, i, 13);
  }
}

// Angular moon boulder of size s at "at": a low-poly ellipsoid knocked out of shape (the cartoon light
// makes its facets), a smaller stone leaning on it; outline only when detailed.
void moon_rock(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed, uint32_t col) {
  const Part p = part(mb);
  const float k = 0.75f + 0.35f * hf((int)h, 1, 21);
  mb_ellipsoid(mb, v3(0, 0.25f * s * k, 0), v3(0.5f * s, 0.44f * s * k, 0.42f * s), 6, 3, col);
  jitter(mb, p.v0, 0.085f * s, h);
  if (detailed) {
    const int v1 = mb->nv;
    mb_ellipsoid(mb, v3(0.4f * s, 0.08f * s, 0.24f * s), v3(0.2f * s, 0.16f * s, 0.18f * s), 5, 2, S.rock_dark);
    jitter(mb, v1, 0.035f * s, h + 7u);
  }
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// Small crater on the ground: a bright rim that catches the sun around a darker floor, with the shadow
// of the rim on the side the light comes from.
void crater_decal(MeshBuilder* mb, Vec3 at, float r, uint32_t ground, int seg) {
  mb_disc(mb, at + v3(0, 0.02f, 0), r * 0.74f, seg, lighten(ground, -0.08f));
  mb_ring(mb, at + v3(0, 0.022f, 0), r * 0.74f, r, seg, lighten(ground, 0.11f));
  Vec3 c[7];
  c[0] = at + v3(0.16f * r, 0.024f, 0.18f * r);
  for (int k = 0; k < 6; ++k) {
    const float a = -0.35f + 2.05f * (float)k / 5.0f;          // the arc towards +x +z (the light)
    c[k + 1] = at + v3(0.72f * r * d_cos(a), 0.024f, 0.72f * r * d_sin(a));
  }
  fan_f(mb, c, 7, v3(0, 1, 0), lighten(ground, -0.17f));
}

// Raised crater on the plain around the map: the rim rises from the floor and slopes down outside.
void crater_rim(MeshBuilder* mb, float x, float z, float r, float hgt, uint32_t ground, int seg) {
  const uint32_t in = lighten(ground, -0.04f), out = lighten(ground, 0.05f), flr = lighten(ground, -0.1f);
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

// Shard of crystal from b along dir (unit), len long and w thick: a four-sided prism with its point,
// faces in two tones (unlit: it shines).
void shard(MeshBuilder* mb, Vec3 b, Vec3 dir, float len, float w, uint32_t c0, uint32_t c1) {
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
  unlit(mb, true);
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    const Vec3 out = (lo[k] + lo[k1]) * 0.5f - b;
    quad_f(mb, lo[k], lo[k1], hi[k1], hi[k], out, (k & 1) ? c0 : c1);
    tri_f(mb, hi[k], hi[k1], tip, (hi[k] + hi[k1]) * 0.5f - m + dir * 0.3f, (k & 1) ? lighten(c0, 0.2f) : c1);
  }
  unlit(mb, false);
}

// Bowl of a dish antenna, radius rr and depth dep, axis +Y: inside light, back darker.
void dish_bowl(MeshBuilder* mb, float rr, float dep, int seg, uint32_t inside, uint32_t back) {
  for (int j = 0; j < seg; ++j) {
    const float a0 = D_TWO_PI * (float)j / (float)seg, a1 = D_TWO_PI * (float)(j + 1) / (float)seg, am = 0.5f * (a0 + a1);
    for (int k = 0; k < 2; ++k) {
      const float r0 = rr * (float)k * 0.5f, r1 = rr * (float)(k + 1) * 0.5f;
      const float y0 = dep * (r0 / rr) * (r0 / rr), y1 = dep * (r1 / rr) * (r1 / rr);
      const Vec3 A = v3(r0 * d_cos(a0), y0, r0 * d_sin(a0)), Bv = v3(r0 * d_cos(a1), y0, r0 * d_sin(a1));
      const Vec3 C = v3(r1 * d_cos(a1), y1, r1 * d_sin(a1)), D = v3(r1 * d_cos(a0), y1, r1 * d_sin(a0));
      const Vec3 up = v3(-d_cos(am) * 0.5f, 1.0f, -d_sin(am) * 0.5f);
      quad_f(mb, A, Bv, C, D, up, inside);
      quad_f(mb, A, Bv, C, D, up * -1.0f, back);
    }
  }
}

// Boot prints: n steps along yaw from "at", left and right.
void footprints(MeshBuilder* mb, Vec3 at, float yaw, int n, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), s = v3(f.z, 0, -f.x);
  for (int k = 0; k < n; ++k) {
    const Vec3 c = at + f * (0.34f * (float)k) + s * ((k & 1) ? 0.09f : -0.09f) + v3(0, 0.018f, 0);
    quad_f(mb, c - f * 0.11f - s * 0.04f, c - f * 0.11f + s * 0.04f, c + f * 0.1f + s * 0.05f, c + f * 0.1f - s * 0.05f, v3(0, 1, 0), col);
  }
}

// --- rocks, spires, ruins of the 'o' and 't' cells -------------------------------------------------

// The old base around the probe: the 'o' cells within 4 cells of a wall block of at least 3 x 3 (the
// probe stands on it). Its index, -1 if none; *flag: this one is the flag (of the base's rocks, the
// one furthest to the south-east, where the play camera sees it best).
int base_of(int cx, int cz, bool* flag) {
  *flag = false;
  for (int b = 0; b < B.nblocks; ++b) {
    const int bx = B.blk[b][0], bz = B.blk[b][1], bw = B.blk[b][2], bh = B.blk[b][3];
    if (bw < 3 || bh < 3) continue;
    const int x0 = bx - 4, z0 = bz - 4, x1 = bx + bw + 3, z1 = bz + bh + 3;
    if (cx < x0 || cx > x1 || cz < z0 || cz > z1) continue;
    int best = -1;
    for (int z = z0; z <= z1; ++z)
      for (int x = x0; x <= x1; ++x)
        if (cell_or_void(B.L, x, z) == C_ROCK && (x + z) * 64 + x > best) best = (x + z) * 64 + x;
    *flag = (cx + cz) * 64 + cx == best;
    return b;
  }
  return -1;
}

// The flag of the old expedition: a pole with the crossbar that keeps the cloth stretched (there is
// no wind up here), white with an orange band and a little blue planet; a mound of regolith at its foot.
void flag(MeshBuilder* mb, const Style& S, Vec3 at) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.3f, 0.1f, 0.3f, 7, 1, lighten(S.floor, -0.07f));
  pipe(mb, v3(0, 0, 0), v3(0, 2.05f, 0), 0.032f, 0.026f, 5, 0xE6E8EC);
  pipe(mb, v3(0, 1.98f, 0), v3(0.98f, 1.98f, 0), 0.02f, 0.02f, 4, 0xE6E8EC);
  outline(mb, p, 0.025f, S.outline);
  const float y0 = 1.36f, y1 = 1.96f, x1 = 0.98f, e = 0.008f;
  quad_f(mb, v3(0.03f, y0, 0), v3(x1, y0, 0), v3(x1, y1, 0), v3(0.03f, y1, 0), v3(0, 0, 1), 0xF4F4F0);
  quad_f(mb, v3(0.03f, y0, 0), v3(x1, y0, 0), v3(x1, y1, 0), v3(0.03f, y1, 0), v3(0, 0, -1), 0xDCDCD6);
  quad_f(mb, v3(0.03f, y0, e), v3(x1, y0, e), v3(x1, y0 + 0.13f, e), v3(0.03f, y0 + 0.13f, e), v3(0, 0, 1), 0xE8742A);
  Vec3 pl[9];
  pl[0] = v3(0.52f, 1.68f, 2.0f * e);
  for (int k = 0; k < 8; ++k) {
    const float a = D_TWO_PI * (float)k / 7.0f;
    pl[k + 1] = v3(0.52f + 0.13f * d_cos(a), 1.68f + 0.13f * d_sin(a), 2.0f * e);
  }
  fan_f(mb, pl, 9, v3(0, 0, 1), 0x2F6FD0);
  const float e3 = 3.0f * e;   // the planet's ring
  quad_f(mb, v3(0.3f, 1.66f, e3), v3(0.74f, 1.62f, e3), v3(0.75f, 1.65f, e3), v3(0.3f, 1.69f, e3), v3(0, 0, 1), 0xF2C94C);
  place(mb, p, at, -0.3f, 1.0f);
}

// Instruments of the old base around the probe: the mirror array (a panel of prisms turned up to
// the Earth) or the seismometer (a drum in gold foil with two solar wings).
void instrument(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h) {
  const Part p = part(mb);
  if (h & 2u) {
    mb_box(mb, v3(-0.05f, 0.0f, -0.05f), v3(0.05f, 0.38f, 0.05f), METAL_DARK);
    const Part q = part(mb);
    mb_box(mb, v3(-0.44f, -0.035f, -0.32f), v3(0.44f, 0.035f, 0.32f), 0xB8BDC6);
    place_xf(mb, q, xf_mul(xf_translate(v3(0, 0.44f, 0)), xf_rot_x(-0.5f)));
    outline(mb, p, 0.025f, S.outline);
    const Part r = part(mb);
    unlit(mb, true);
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 3; ++j) {
        const float x = -0.33f + 0.22f * (float)i, z = -0.21f + 0.21f * (float)j;
        quad_up(mb, x - 0.08f, z - 0.075f, x + 0.08f, z + 0.075f, 0.04f, ((i + j) & 1) ? 0x2A3650 : 0x41557A);
      }
    unlit(mb, false);
    place_xf(mb, r, xf_mul(xf_translate(v3(0, 0.44f, 0)), xf_rot_x(-0.5f)));
  } else {
    mb_cylinder(mb, v3(0, 0, 0), 0.25f, 0.21f, 0.48f, 8, FOIL);
    mb_cylinder(mb, v3(0, 0.48f, 0), 0.17f, 0.05f, 0.16f, 8, 0xE8E8E4);
    for (int s = -1; s <= 1; s += 2) mb_box(mb, v3(s < 0 ? -0.66f : 0.22f, 0.3f, -0.2f), v3(s < 0 ? -0.22f : 0.66f, 0.34f, 0.2f), 0x2C3E6E);
    outline(mb, p, 0.025f, S.outline);
  }
  place(mb, p, at, (float)((h >> 6) % 100u) * 0.01f - 0.5f, 1.0f);
}

// The light a crystal throws on the dark ground around it: a pool a little lighter and colder than the
// floor (unlit), a brighter ring close to it. It stops short of a crevasse, a den or water next to it
// (it would float over the hole).
void light_pool(MeshBuilder* mb, const Style& S, Vec3 at, float r) {
  const Level* L = B.L;
  int cx, cz;
  if (level_cell(L, at.x, at.z, &cx, &cz))
    for (int z = cz - 3; z <= cz + 3; ++z)
      for (int x = cx - 3; x <= cx + 3; ++x) {
        const int t = cell_or_void(L, x, z);
        if (t != C_PIT && t != C_DEN && t != C_WATER) continue;
        const Vec3 c = cell_center(L, x, z);
        const float dx = fmaxf(fabsf(at.x - c.x) - 0.5f, 0.0f), dz = fmaxf(fabsf(at.z - c.z) - 0.5f, 0.0f);
        r = fminf(r, sqrtf(dx * dx + dz * dz) - 0.05f);
      }
  if (r < 0.3f) return;
  unlit(mb, true);
  mb_disc(mb, at + v3(0, 0.008f, 0), r, 10, mix(S.floor, GLOW_TEAL, 0.16f));
  mb_disc(mb, at + v3(0, 0.011f, 0), r * 0.62f, 9, mix(S.floor, GLOW_TEAL, 0.27f));
  unlit(mb, false);
}

// Crystal cluster on a dark rock: three to five shards of light leaning out of it.
void crystal_cluster(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h) {
  moon_rock(mb, S, at, 0.85f * s, h, true, S.rock);
  const int n = 3 + (int)(h % 3u);
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n + 0.5f * hs((int)h, k, 31);
    const float lean = 0.22f + 0.32f * hf((int)h, k, 32), len = (0.55f + 0.6f * hf((int)h, k, 33)) * s;
    const Vec3 d = normalize(v3(lean * d_cos(a), 1.0f, lean * d_sin(a)));
    const bool violet = ((h >> 4) + (uint32_t)k) % 5u == 0u;
    shard(mb, at + v3(0.13f * s * d_cos(a), 0.2f * s, 0.13f * s * d_sin(a)), d, len, 0.085f * s, violet ? GLOW_VIOLET : GLOW_CYAN,
          violet ? 0x9A6FE0 : GLOW_TEAL);
  }
}

// 'o': boulders; around the old probe its instruments and the flag; crystals on the far side.
void luna_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.1f * hs(cx, cz, 41), 0, 0.1f * hs(cx, cz, 42));
  if (far_side(S)) {
    light_pool(mb, S, c, 1.35f);
    crystal_cluster(mb, S, at, 1.0f + 0.15f * hs(cx, cz, 43), h);
    return;
  }
  bool is_flag = false;
  if (&S == &LOOK_TRANQUILLITA && base_of(cx, cz, &is_flag) >= 0) {
    if (is_flag) flag(mb, S, c);
    else instrument(mb, S, c, h);
    return;
  }
  moon_rock(mb, S, at, 1.15f + 0.2f * hs(cx, cz, 43), h, true, (h & 4u) ? S.rock : lighten(S.rock, 0.05f));
  if ((h >> 3) % 3u == 0u) moon_rock(mb, S, at + v3(-0.32f, 0, 0.3f), 0.45f, h + 11u, false, S.rock_dark);
}

// 't': a pinnacle of rock; on the far side a spire of crystal (tall, it lights the way).
void luna_spire(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  if (far_side(S)) {
    if (detailed) light_pool(mb, S, at, 1.7f);
    moon_rock(mb, S, at, 0.95f * s, h, detailed, S.rock_dark);
    const Vec3 up = normalize(v3(0.08f * hs((int)h, 1, 3), 1.0f, 0.08f * hs((int)h, 2, 3)));
    shard(mb, at + v3(0, 0.15f, 0), up, 2.7f * s, 0.2f * s, GLOW_CYAN, GLOW_TEAL);
    shard(mb, at + v3(0.22f * s, 0.1f, 0.1f * s), normalize(v3(0.5f, 1.0f, 0.2f)), 1.3f * s, 0.12f * s, GLOW_VIOLET, 0x9A6FE0);
    shard(mb, at + v3(-0.2f * s, 0.1f, -0.06f * s), normalize(v3(-0.45f, 1.0f, -0.25f)), 1.0f * s, 0.1f * s, GLOW_CYAN, GLOW_TEAL);
    return;
  }
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 1.2f * s, 0), v3(0.42f * s, 1.3f * s, 0.38f * s), 6, 4, S.rock);
  jitter(mb, p.v0, 0.09f * s, h);
  const int v1 = mb->nv;
  mb_ellipsoid(mb, v3(0.1f * s, 0.25f * s, 0), v3(0.62f * s, 0.4f * s, 0.55f * s), 6, 2, S.rock_dark);
  jitter(mb, v1, 0.08f * s, h + 3u);
  place(mb, p, at, (float)(h % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

// --- low walls, blocks, decorations -----------------------------------------------------------------

// '=': a ridge of regolith with stones on it (on the far side with small crystals). The mound of a cell
// reaches into those of the cells next to it (also on the diagonal): they merge into a ridge, or into
// the rim of a crater; the dark foot shows its edge.
void luna_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.2f);
  const float ex = (lw.w || lw.e) ? 0.78f : 0.6f, ez = (lw.n || lw.s) ? 0.78f : 0.6f;
  const float ox = (lw.e && !lw.w ? 0.12f : 0.0f) - (lw.w && !lw.e ? 0.12f : 0.0f);
  const float oz = (lw.s && !lw.n ? 0.12f : 0.0f) - (lw.n && !lw.s ? 0.12f : 0.0f);
  dome(mb, c + v3(ox, -0.06f, oz), ex + 0.08f, 0.2f, ez + 0.08f, 8, 1, lighten(S.low, -0.16f));
  dome(mb, c + v3(ox, -0.05f, oz), ex, LOW_H + 0.05f, ez, 8, 2, S.low);
  if (far_side(S)) {
    const Vec3 b = c + v3(0.1f * hs(cx, cz, 5), 0.35f, 0.1f * hs(cx, cz, 6));
    if (h % 3u == 0u) shard(mb, b, normalize(v3(0.3f * hs(cx, cz, 7), 1.0f, 0.2f)), 0.55f, 0.07f, GLOW_CYAN, GLOW_TEAL);
    return;
  }
  if (h % 2u == 0u) moon_rock(mb, S, c + v3(0.15f * hs(cx, cz, 5), LOW_H - 0.1f, 0.12f * hs(cx, cz, 6)), 0.34f, h, false, S.low_top);
}

// 'c': equipment box in gold foil with its white top (Tranquillita'), elsewhere a block of basalt (with
// a vein of crystal on the far side).
void luna_block(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.08f * hs(cx, cz, 61);
  if (&S == &LOOK_TRANQUILLITA) {
    const Part p = part(mb);
    mb_bevel_box(mb, v3(-0.45f, -0.02f, -0.42f), v3(0.45f, CRATE_H, 0.42f), 0.04f, FOIL);
    outline(mb, p, 0.035f, S.outline);
    for (int k = 0; k < 3; ++k) {   // creases of the foil on the faces towards the camera
      const float x = -0.3f + 0.27f * (float)k + 0.05f * hs(cx + k, cz, 62);
      box5(mb, v3(x - 0.02f, 0.06f, 0.415f), v3(x + 0.02f, 0.94f, 0.43f), FOIL_DARK);
    }
    box5(mb, v3(-0.36f, CRATE_H - 0.02f, -0.33f), v3(0.36f, CRATE_H + 0.02f, 0.33f), 0xE8EAEE);
    box5(mb, v3(-0.12f, CRATE_H + 0.02f, -0.1f), v3(0.12f, CRATE_H + 0.08f, 0.1f), METAL_DARK);
    place(mb, p, c, yaw, 1.0f);
    return;
  }
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.1f, S.block);
  jitter(mb, p.v0, 0.025f, h);
  outline(mb, p, 0.035f, S.outline);
  box5(mb, v3(-0.34f, CRATE_H - 0.03f, -0.34f), v3(0.34f, CRATE_H + 0.015f, 0.34f), S.block_top);
  if (far_side(S)) {
    unlit(mb, true);
    quad_f(mb, v3(-0.3f, 0.2f, 0.47f), v3(-0.18f, 0.2f, 0.47f), v3(0.25f, 0.85f, 0.47f), v3(0.12f, 0.85f, 0.47f), v3(0, 0, 1), GLOW_TEAL);
    unlit(mb, false);
  }
  place(mb, p, c, yaw, 1.0f);
}

// Small decorations on free ground: little craters, stones; on the trails of Tranquillita' the boot
// prints of the old crew.
void luna_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const uint32_t v = h % 8u;
  if (ccell == C_PATH) {
    if (&S == &LOOK_TRANQUILLITA) footprints(mb, at + v3(0, 0, -0.3f), (float)((h >> 5) % 8u) * 0.15f - 0.5f, 3, lighten(S.path, -0.13f));
    else if (v < 3) pebble(mb, at, 0.8f, lighten(S.path, -0.15f));
    return;
  }
  const float r = 0.2f + 0.22f * hf((int)h, 3, 7);
  int cx, cz;
  bool open = level_cell(B.L, at.x, at.z, &cx, &cz);         // the crater stays on this cell's ground
  if (open)
    for (int k = 0; k < 9; ++k) {
      const Vec3 c = cell_center(B.L, cx + k % 3 - 1, cz + k / 3 - 1);
      const bool near = fabsf(at.x - c.x) < 0.5f + r && fabsf(at.z - c.z) < 0.5f + r;
      if (near && level_type_at(B.L, c.x, c.z) != C_FLOOR && level_type_at(B.L, c.x, c.z) != C_PATH) open = false;
    }
  if (v < 4 && open) crater_decal(mb, at, r, S.floor, 8);
  else if (v < 6) {
    pebble(mb, at, 1.1f, S.rock_dark);
    pebble(mb, at + v3(0.22f, 0, 0.12f), 0.7f, S.rock);
  } else if (far_side(S)) {
    shard(mb, at, normalize(v3(0.3f * hs((int)h, 1, 9), 1.0f, 0.3f * hs((int)h, 2, 9))), 0.3f, 0.04f, GLOW_CYAN, GLOW_TEAL);
  } else {
    pebble(mb, at, 0.8f, S.rock);
  }
}

// Where the monsters come out: a burrow, a dark hole with the regolith heaved around it.
void burrow(MeshBuilder* mb, const Style& S, Vec3 c) {
  const uint32_t h = hash2((int)(c.x * 4.0f), (int)(c.z * 4.0f), 77);
  const float k = far_side(S) ? 0.16f : -0.16f;      // in the dark the heaved ring is lighter than the ground
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.03f, 0), 0.3f, 9, 0x100F16);
  unlit(mb, false);
  mb_ring(mb, c + v3(0, 0.028f, 0), 0.3f, 0.5f, 9, lighten(S.floor, k));
  for (int j = 0; j < 4; ++j) {
    const float a = D_HALF_PI * (float)j + hf((int)h, j, 3);
    pebble(mb, c + v3(0.52f * d_cos(a), 0, 0.52f * d_sin(a)), 1.0f, lighten(S.floor, 1.4f * k));
  }
}

// --- set pieces on the wall blocks -------------------------------------------------------------------

// The old probe on its four legs, in gold foil, with the deck, the dish and the ladder down to the
// south; the boot prints of the old crew around it.
void probe(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const Part p = part(mb);
  const float y0 = 0.68f, y1 = 1.42f;
  mb_cylinder(mb, v3(0, y0, 0), 0.95f, 0.95f, y1 - y0, 8, FOIL);
  mb_cylinder(mb, v3(0, y0 + 0.3f, 0), 0.975f, 0.975f, 0.09f, 8, FOIL_DARK);
  mb_cylinder(mb, v3(0, y1, 0), 0.82f, 0.62f, 0.18f, 8, 0xDCE0E6);
  mb_cylinder(mb, v3(0, y0 - 0.34f, 0), 0.26f, 0.42f, 0.34f, 8, 0x4E5158);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + D_PI * 0.25f;
    const Vec3 d = v3(d_cos(a), 0, d_sin(a));
    const Vec3 top = d * 0.82f + v3(0, y0 + 0.52f, 0), knee = d * 1.16f + v3(0, 0.5f, 0), foot = d * 1.26f + v3(0, 0.09f, 0);
    pipe(mb, top, knee, 0.06f, 0.06f, 6, METAL);
    pipe(mb, knee, foot, 0.05f, 0.045f, 6, METAL);
    pipe(mb, d * 0.78f + v3(0, y0 + 0.02f, 0), knee, 0.03f, 0.03f, 4, METAL_DARK);
    mb_cylinder(mb, foot - v3(0, 0.09f, 0), 0.2f, 0.16f, 0.07f, 8, 0xB0B5BE);
  }
  // the ladder on the south leg's side
  for (int s = -1; s <= 1; s += 2) pipe(mb, v3(0.16f * (float)s, 0.1f, 1.08f), v3(0.16f * (float)s, y0 + 0.1f, 0.9f), 0.025f, 0.025f, 4, METAL);
  outline(mb, p, 0.04f, S.outline);
  for (int k = 0; k < 4; ++k) {
    const float t = (float)(k + 1) / 5.0f;
    box5(mb, v3(-0.16f, 0.1f + t * y0, 1.08f - t * 0.18f - 0.02f), v3(0.16f, 0.13f + t * y0, 1.08f - t * 0.18f + 0.02f), METAL_DARK);
  }
  // the dish on its mast, turned up to the Earth
  pipe(mb, v3(0.35f, y1 + 0.16f, -0.25f), v3(0.35f, y1 + 0.75f, -0.25f), 0.025f, 0.025f, 4, METAL_DARK);
  const Part q = part(mb);
  dish_bowl(mb, 0.34f, 0.12f, 8, 0xF0F2F5, METAL_DARK);
  place_xf(mb, q, xf_mul(xf_translate(v3(0.35f, y1 + 0.75f, -0.25f)), xf_rot_x(0.55f)));
  // a lamp still blinking on the deck
  unlit(mb, true);
  mb_ellipsoid(mb, v3(-0.42f, y1 + 0.24f, 0.32f), v3(0.07f, 0.07f, 0.07f), 5, 3, GLOW_AMBER);
  unlit(mb, false);
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.0f, 1.0f);
  // boot prints: three trails out of the ladder
  const Vec3 start = r.mid + v3(0, 0, 0.5f * (r.z1 - r.z0) + 0.35f);
  for (int t = 0; t < 3; ++t) {
    Vec3 at = start + v3(0.35f * (float)(t - 1), 0, 0);
    float yaw = -0.9f + 0.9f * (float)t;
    for (int k = 0; k < 7; ++k) {
      const int ty = level_type_at(B.L, at.x, at.z);
      if (ty == C_FLOOR || ty == C_PATH) footprints(mb, at, yaw, 2, lighten(S.floor, -0.12f));
      at = at + v3(d_sin(yaw), 0, d_cos(yaw)) * 0.75f;
      yaw += 0.35f * hs(t, k, 91);
    }
  }
}

// The radio telescope of the far side (the rover's destination): the mount and the great dish turned
// to the sky, with the feed held by three struts and a light at its tip.
void telescope(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const Part p = part(mb);
  const float rr = 0.42f * (r.shortest + 0.6f);
  obox(mb, v3(-0.55f, 0.0f, -0.5f), v3(0.55f, 0.9f, 0.5f), 0.04f, METAL_DARK, S.outline, 0.0f);
  pipe(mb, v3(0, 0.9f, 0), v3(0, 1.45f, 0), 0.18f, 0.16f, 6, METAL);
  outline(mb, p, 0.04f, S.outline);
  const Part q = part(mb);
  dish_bowl(mb, rr, 0.32f * rr, 10, 0xE8ECF2, 0x7E8494);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.5f;
    pipe(mb, v3(0.9f * rr * d_cos(a), 0.3f * rr, 0.9f * rr * d_sin(a)), v3(0, 0.95f * rr, 0), 0.025f, 0.025f, 4, METAL_DARK);
  }
  mb_cylinder(mb, v3(0, 0.88f * rr, 0), 0.13f, 0.1f, 0.2f, 6, METAL);
  unlit(mb, true);
  mb_ellipsoid(mb, v3(0, 0.88f * rr + 0.28f, 0), v3(0.08f, 0.08f, 0.08f), 5, 3, GLOW_VIOLET);
  unlit(mb, false);
  place_xf(mb, q, xf_mul(xf_translate(v3(0, 1.55f, 0)), xf_rot_x(0.6f)));
  place(mb, p, r.mid + v3(0, S.block_y, 0), 0.0f, 1.0f);
}

// A great crystal of the far side on a smaller block: a crown of shards around a tall one.
void giant_crystal(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  light_pool(mb, S, r.mid, 0.5f * (r.x1 - r.x0) + 1.3f);
  moon_rock(mb, S, r.mid, 1.6f, h, true, S.rock_dark);
  shard(mb, r.mid + v3(0, 0.3f, 0), normalize(v3(0.1f, 1.0f, 0.05f)), 3.1f, 0.3f, GLOW_CYAN, GLOW_TEAL);
  for (int k = 0; k < 5; ++k) {
    const float a = D_TWO_PI * (float)k / 5.0f + 0.3f;
    const Vec3 d = normalize(v3(0.55f * d_cos(a), 1.0f, 0.55f * d_sin(a)));
    shard(mb, r.mid + v3(0.35f * d_cos(a), 0.25f, 0.35f * d_sin(a)), d, 1.2f + 0.5f * hf((int)h, k, 8), 0.16f, (k & 1) ? GLOW_VIOLET : GLOW_CYAN,
          (k & 1) ? 0x9A6FE0 : GLOW_TEAL);
  }
}

// A great boulder on the other blocks: a heap of faceted rocks as big as the block.
void big_boulder(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float s = 0.62f * (r.shortest + 0.4f);
  moon_rock(mb, S, r.mid, 2.0f * s, h, true, S.rock);
  moon_rock(mb, S, r.mid + v3(0.5f * s, 0, 0.55f * s), 0.9f * s, h + 5u, true, lighten(S.rock, 0.05f));
  moon_rock(mb, S, r.mid + v3(-0.6f * s, 0, 0.4f * s), 0.7f * s, h + 9u, true, S.rock_dark);
}

void tranquillita_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 3 && r.bh >= 3) probe(mb, S, r);
  else big_boulder(mb, S, r);
}
void lato_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 3 && r.bh >= 3) telescope(mb, S, r);
  else giant_crystal(mb, S, r);
}

// --- edges of walls, platforms and crevasses ----------------------------------------------------------

// Cliff of layered rock: rubble at the foot, two strata that jut out with their shadow line, the
// broken top edge.
void luna_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.16f, ybot);
  pf_seg(p, 0.16f, 0.1f, S.wall_dark);
  pf_seg(p, 0.1f, 0.24f, S.wall_dark);
  pf_seg(p, 0.08f, 0.62f, S.wall);
  pf_seg(p, 0.12f, 0.7f, S.wall_band);
  pf_seg(p, 0.06f, 0.78f, S.wall_line, true);
  pf_seg(p, 0.05f, 1.12f, lighten(S.wall, 0.05f));
  pf_seg(p, 0.09f, 1.2f, S.wall_band2);
  pf_seg(p, 0.03f, 1.27f, S.wall_line, true);
  pf_seg(p, 0.02f, 1.5f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.16f, ybot, yh);
}

// Ledge of rock: a darker foot, a stratum, the rough top edge.
void luna_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.1f, 0.12f, S.wall_dark);
  pf_seg(p, 0.06f, 0.4f, S.plat_side);
  pf_seg(p, 0.09f, 0.46f, S.plat_trim);
  pf_seg(p, 0.03f, 0.5f, S.wall_line, true);
  pf_seg(p, 0.03f, 0.72f, lighten(S.plat_side, 0.06f));
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// Crevasse: a dark gash. From the black bottom (a wide strip at the bottom, so that the deep ground of
// the common code never shows, even in the craters five cells wide) the walls close in going down,
// darker and darker (unlit down there, in the shadow); at the top the thin lip of bright ejecta.
void luna_pit(Profile* p, const Style& S, float yh) {
  const float yb = PIT_WATER_Y + 0.08f;
  pf_pt(p, 2.7f, yb);
  pf_seg(p, 0.66f, yb, 0x07070C, true);
  pf_seg(p, 0.44f, -1.6f, 0x101018, true);
  pf_seg(p, 0.16f, -0.62f, lighten(S.wall_dark, -0.42f), true);
  pf_seg(p, 0.03f, -0.08f, lighten(S.wall_dark, 0.1f));
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// At the foot of the cliffs facing the map, a stone now and then (fallen from them).
void luna_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  const Vec3 mid = (p0 + p1) * 0.5f;
  if (outside_kind(key_world(mid.x + n.x * 0.6f, mid.z + n.z * 0.6f))) return;   // the side towards the landscape
  for (float t = 0.9f; t < len - 0.5f; t += 3.1f) {
    const Vec3 c = p0 + u * t + n * 0.24f;
    const uint32_t h = hash2((int)(c.x * 3.0f), (int)(c.z * 3.0f), 151);
    if ((h & 3u) < 2u) continue;
    moon_rock(mb, S, c, 0.3f + 0.12f * hf((int)h, 1, 2), h, false, S.wall_dark);
  }
}

// Along the lip of the crevasses: stones; on the far side crystals that shine (the crevasses must be
// seen in the dark).
void luna_pit_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.4f) return;
  const Vec3 u = d * (1.0f / len);
  int k = 0;
  for (float t = 0.3f + 0.4f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.2f; t += 0.9f, ++k) {
    const Vec3 c = p0 + u * t - n * 0.16f;
    const uint32_t h = hash2((int)(c.x * 5.0f), (int)(c.z * 5.0f), 153);
    if (far_side(S)) {
      const Vec3 d = normalize(v3(n.x * 0.6f, 1.0f, n.z * 0.6f) + u * (0.3f * hs((int)h, 1, 2)));
      if (h % 3u != 0u) shard(mb, c, d, 0.32f + 0.18f * hf((int)h, 2, 3), 0.05f, GLOW_CYAN, GLOW_TEAL);
    } else if (h % 3u == 0u) {
      pebble(mb, c, 1.0f, S.rock_dark);
    }
  }
}

// --- the distant landscape ----------------------------------------------------------------------------

// The black sky to the south, where the menus look (the character choice shows the horizon at the
// top of the screen): a wall of black far away with its stars, the Earth (or, from the far side, the
// band of the Milky Way). Built only where the menus see it.
void sky_south(const Style& S, bool earth) {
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
    for (int i = 0; i < 16; ++i) {
      const float sx = x0 + 24.0f * hf(k, i, 851), sy = 3.2f + 16.0f * hf(k, i, 852), s = 0.16f + 0.2f * hf(k, i, 853);
      const uint32_t col = (i % 5) == 0 ? 0xFFE9B8 : ((i % 7) == 0 ? 0xB8D4FF : 0xF2F4FF);
      const float zz = z - 0.1f;
      quad_f(mb, v3(sx - s, sy, zz), v3(sx, sy - s, zz), v3(sx + s, sy, zz), v3(sx, sy + s, zz), v3(0, 0, -1), col);
    }
    if (!earth) {   // the Milky Way, a faint band across the sky
      const float zz = z - 0.05f, ya = 4.0f + 0.12f * (x0 - st.x + 96.0f), yb = 4.0f + 0.12f * (x1 - st.x + 96.0f);
      quad_f(mb, v3(x0, ya, zz), v3(x1, yb, zz), v3(x1, yb + 3.2f, zz), v3(x0, ya + 3.2f, zz), v3(0, 0, -1), 0x161B30);
      const float zc = zz - 0.02f;   // its brighter core
      quad_f(mb, v3(x0, ya + 0.9f, zc), v3(x1, yb + 0.9f, zc), v3(x1, yb + 2.1f, zc), v3(x0, ya + 2.1f, zc), v3(0, 0, -1), 0x23293F);
    }
    unlit(mb, false);
  }
  if (!earth) return;
  // The Earth, to the right of the title (looking south the right is west): a disc of ocean with the
  // continents and the clouds, the night side darker, the thin halo of its air.
  const Vec3 ec = v3(st.x - 44.0f, 5.7f, z - 0.4f);
  if (!far_seen(ec.x, z, 6.0f)) return;
  MeshBuilder* mb = scene_mb(ec.x, z);
  unlit(mb, true);
  const float R = 3.1f;
  auto disc = [&](Vec3 c, float rx, float ry, float dz, uint32_t col, int seg) {
    Vec3 pts[20];
    pts[0] = c + v3(0, 0, -dz);
    for (int k = 0; k < seg && k < 19; ++k)
      pts[k + 1] = c + v3(rx * d_cos(D_TWO_PI * (float)k / (float)(seg - 1)), ry * d_sin(D_TWO_PI * (float)k / (float)(seg - 1)), -dz);
    fan_f(mb, pts, seg + 1 < 20 ? seg + 1 : 20, v3(0, 0, -1), col);
  };
  disc(ec, R * 1.07f, R * 1.07f, 0.0f, 0x6FA8E8, 18);           // the halo
  disc(ec, R, R, 0.04f, 0x2F6FD0, 18);                         // the ocean
  disc(ec + v3(0.9f, 0.9f, 0), 1.1f, 0.8f, 0.08f, 0x5E9E4A, 9);  // continents
  disc(ec + v3(-0.6f, -0.7f, 0), 0.9f, 1.2f, 0.08f, 0x6FA552, 9);
  disc(ec + v3(1.3f, -1.2f, 0), 0.6f, 0.5f, 0.08f, 0xC9B27A, 8);
  disc(ec + v3(-0.2f, 2.3f, 0), 1.4f, 0.45f, 0.1f, 0xF4F7FA, 9);  // clouds and the ice
  disc(ec + v3(0.6f, -0.1f, 0), 1.6f, 0.22f, 0.1f, 0xF4F7FA, 8);
  disc(ec + v3(-1.0f, 0.6f, 0), 1.0f, 0.2f, 0.1f, 0xEEF2F6, 8);
  // the night side: a crescent of shadow on the east (screen left)
  Vec3 sh[12];
  for (int k = 0; k < 11; ++k) {
    const float a = -D_HALF_PI + D_PI * (float)k / 10.0f;
    sh[k] = ec + v3(R * 1.005f * d_cos(a), R * 1.005f * d_sin(a), -0.14f);
  }
  for (int k = 0; k + 1 < 11; ++k) {
    const float a0 = -D_HALF_PI + D_PI * (float)k / 10.0f, a1 = -D_HALF_PI + D_PI * (float)(k + 1) / 10.0f;
    const Vec3 i0 = ec + v3(R * 0.35f * d_cos(a0), R * 1.005f * d_sin(a0), -0.14f);
    const Vec3 i1 = ec + v3(R * 0.35f * d_cos(a1), R * 1.005f * d_sin(a1), -0.14f);
    quad_f(mb, i0, i1, sh[k + 1], sh[k], v3(0, 0, -1), 0x0E1A34);
  }
  unlit(mb, false);
}

// The plain around the map: craters with their rims and low swells of regolith on the strip the play
// camera sees (they are part of the map's geometry: few and cheap), bigger ones far away where the
// menus and the end of the map look; on the far side crystals poking out here and there.
void moon_far(const Style& S, float crater_p, float crater_big, int crystals, bool earth) {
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
      crater_rim(scene_mb(x, z), x, z, rr, 0.12f + 0.06f * rr, ground, strip ? 8 : 12);
    }
  // swells and boulders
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
        const float hgt = (strip ? 0.45f : 1.6f) * (0.6f + hf(gx, gz, 816));
        const uint32_t col = lighten(ground, 0.04f * hs(gx, gz, 818));
        dome(mb, v3(x, -0.1f, z), s * (1.0f + hf(gx, gz, 815)), hgt, s * (0.7f + 0.6f * hf(gx, gz, 817)), 8, 2, col);
      } else if (strip) {
        if (crystals > 0 && h % 3u == 1u) crystal_cluster(mb, S, v3(x, 0, z), 0.9f + 0.4f * hf(gx, gz, 819), h);
        else moon_rock(mb, S, v3(x, 0, z), 0.6f + 0.7f * hf(gx, gz, 819), h, false, S.rock);
      }
    }
  sky_south(S, earth);
}

// More craters on the floor of the map itself, bigger than the decorations: on a loose grid, only
// where all the cells under them are free ground.
void map_craters(const Style& S, float p) {
  const Level* L = B.L;
  for (int gz = 0; gz * 3 < L->H; ++gz)
    for (int gx = 0; gx * 3 < L->W; ++gx) {
      if (hf(gx, gz, 821) > p) continue;
      const Vec3 c = cell_center(L, gx * 3 + 1, gz * 3 + 1) + v3(0.8f * hs(gx, gz, 822), 0, 0.8f * hs(gx, gz, 823));
      const float r = 0.55f + 0.75f * hf(gx, gz, 824);
      bool ok = true;
      for (int k = 0; k < 9 && ok; ++k) {
        const int t = level_type_at(L, c.x + r * (float)(k % 3 - 1), c.z + r * (float)(k / 3 - 1));
        ok = t == C_FLOOR;
      }
      if (ok) crater_decal(scene_mb(c.x, c.z), c, r, S.floor, 10);
    }
  // and on the ledges (the platforms 'P'), a few small ones
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PLATFORM || hf(cx, cz, 825) > 0.22f) continue;
      bool mid = true;                         // only in the middle of a ledge (not on its edge)
      for (int k = 0; k < 9 && mid; ++k) mid = cell_or_void(L, cx + k % 3 - 1, cz + k / 3 - 1) == C_PLATFORM;
      if (!mid) continue;
      const Vec3 c = cell_center(L, cx, cz) + v3(0.25f * hs(cx, cz, 826), PLAT_H, 0.25f * hs(cx, cz, 827));
      crater_decal(scene_mb(c.x, c.z), c, 0.32f + 0.15f * hf(cx, cz, 828), S.plat_top, 8);
    }
}

// The deep craters (Crateri): around every group of pits that is round enough, the raised rim of
// bright ejecta, round even where the cells make steps.
void pit_rims(const Style& S) {
  const Level* L = B.L;
  static uint8_t seen[LV_MAX_H][LV_MAX_W];
  static int16_t q[LV_MAX_W * LV_MAX_H][2];
  memset(seen, 0, sizeof(seen));
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PIT || seen[cz][cx]) continue;
      int qn = 0, qh = 0, x0 = cx, x1 = cx, z0 = cz, z1 = cz;
      float sx = 0.0f, sz = 0.0f;
      seen[cz][cx] = 1;
      q[qn][0] = (int16_t)cx;
      q[qn][1] = (int16_t)cz;
      qn++;
      while (qh < qn) {
        const int x = q[qh][0], z = q[qh][1];
        qh++;
        const Vec3 c = cell_center(L, x, z);
        sx += c.x;
        sz += c.z;
        x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
        z0 = z < z0 ? z : z0; z1 = z > z1 ? z : z1;
        static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
        for (int d = 0; d < 4; ++d) {
          const int nx = x + D[d][0], nz = z + D[d][1];
          if (cell_or_void(L, nx, nz) != C_PIT || seen[nz][nx]) continue;
          seen[nz][nx] = 1;
          q[qn][0] = (int16_t)nx;
          q[qn][1] = (int16_t)nz;
          qn++;
        }
      }
      const int w = x1 - x0 + 1, hh = z1 - z0 + 1;
      if (qn < 5 || w > 2 * hh || hh > 2 * w || (float)qn < 0.55f * (float)(w * hh)) continue;   // a crevasse, not a crater
      const Vec3 c = v3(sx / (float)qn, 0.0f, sz / (float)qn);
      float r = 0.0f;
      for (int k = 0; k < qn; ++k) {
        const Vec3 p = cell_center(L, q[k][0], q[k][1]);
        r = fmaxf(r, sqrtf((p.x - c.x) * (p.x - c.x) + (p.z - c.z) * (p.z - c.z)) + 0.45f);
      }
      MeshBuilder* mb = scene_mb(c.x, c.z);
      const int seg = 18;
      for (int k = 0; k < seg; ++k) {
        const float a0 = D_TWO_PI * (float)k / (float)seg, a1 = D_TWO_PI * (float)(k + 1) / (float)seg;
        const float c0 = d_cos(a0), s0 = d_sin(a0), c1 = d_cos(a1), s1 = d_sin(a1);
        const float ri = r + 0.12f, rt = r + 0.42f, ro = r + 1.05f, ht = 0.2f + 0.04f * hs(k, cx, 829);
        const Vec3 i0 = v3(c.x + ri * c0, 0.01f, c.z + ri * s0), i1 = v3(c.x + ri * c1, 0.01f, c.z + ri * s1);
        const Vec3 t0 = v3(c.x + rt * c0, ht, c.z + rt * s0), t1 = v3(c.x + rt * c1, ht, c.z + rt * s1);
        const Vec3 o0 = v3(c.x + ro * c0, 0.0f, c.z + ro * s0), o1 = v3(c.x + ro * c1, 0.0f, c.z + ro * s1);
        quad_f(mb, i0, i1, t1, t0, v3(-(c0 + c1), 1.3f, -(s0 + s1)), lighten(S.pave, -0.05f));
        quad_f(mb, t0, t1, o1, o0, v3(c0 + c1, 1.6f, s0 + s1), lighten(S.pave, 0.04f));
      }
    }
}

void tranquillita_far(const Style& S) {
  moon_far(S, 0.26f, 3.2f, 0, true);
  map_craters(S, 0.3f);
}
void crateri_far(const Style& S) {
  moon_far(S, 0.36f, 4.5f, 0, true);
  map_craters(S, 0.32f);
  pit_rims(S);
}
void lato_far(const Style& S) {
  moon_far(S, 0.22f, 3.0f, 1, false);
  map_craters(S, 0.2f);
}
// The wall of the great crater around the worm's basin: terraces of rock that rise going out from the
// arena's wall (an ellipse that holds all of it), with boulders fallen on them; low to the south, where
// the crater is broken and the menus look out at the sky.
void crater_terraces(const Style& S) {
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
  const float depth = 1.7f, rise = 0.6f, base = WALL_H + 0.05f;
  for (int i = 0; i < N; ++i) {
    const float t0 = D_TWO_PI * (float)i / (float)N, t1 = D_TWO_PI * (float)(i + 1) / (float)N, tm = 0.5f * (t0 + t1);
    const float c0 = d_cos(t0), s0 = d_sin(t0), c1 = d_cos(t1), s1 = d_sin(t1);
    const float south = fmaxf(0.0f, d_sin(tm)), lift = 1.0f - 0.8f * south * south;   // +z is south
    auto P = [&](float extra, float c, float sn, float y) { return v3(ecx + (A + extra) * c, y, ecz + (Bz + extra) * sn); };
    MeshBuilder* mb = scene_mb(ecx + (A + 3.0f) * d_cos(tm), ecz + (Bz + 3.0f) * d_sin(tm));
    const Vec3 inward = v3(-(c0 + c1), 0, -(s0 + s1) * A / Bz);
    for (int t = 0; t < T; ++t) {
      const float r0 = 0.2f + depth * (float)t, r1 = r0 + depth, y = base * lift + rise * lift * (float)t, yt = y + rise * lift;
      const uint32_t riser = (t & 1) ? S.wall : S.wall_band, tread = lighten(S.out, (t & 1) ? -0.03f : 0.02f);
      quad_f(mb, P(r0, c0, s0, y - 0.6f), P(r0, c1, s1, y - 0.6f), P(r0, c1, s1, yt), P(r0, c0, s0, yt), inward + v3(0, 0.15f, 0), riser);
      quad_f(mb, P(r0, c0, s0, yt), P(r0, c1, s1, yt), P(r1, c1, s1, yt), P(r1, c0, s0, yt), v3(0, 1, 0), tread);
    }
    const uint32_t h = hash2(i, 7, 861);
    if (h % 3u == 0u) {
      const int t = (int)((h >> 4) % (uint32_t)T);
      const float r = 0.2f + depth * ((float)t + 0.5f), y = base * lift + rise * lift * (float)(t + 1);
      moon_rock(mb, S, P(r, d_cos(tm), d_sin(tm), y), 0.6f + 0.5f * hf(i, 7, 862), h, false, S.rock);
    }
  }
}

void tana_far(const Style& S) {
  crater_terraces(S);
  moon_far(S, 0.12f, 3.5f, 0, true);
  map_craters(S, 0.25f);
}

// --- gates ------------------------------------------------------------------------------------------

// A leaf of the airlock door of the old base: a white panel in a dark frame, the ribs, the orange
// warning stripes and the porthole.
void airlock_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  g.box(-0.1f, 0.1f, -0.05f, 1.76f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, len, -0.02f, 1.62f, 0.09f, S.gate, 0.03f, 0.035f);
  g.box(0.08f, len - 0.04f, 0.26f, 0.36f, 0.11f, S.gate_metal, 0.01f, 0.0f);
  g.box(0.08f, len - 0.04f, 1.3f, 1.4f, 0.11f, S.gate_metal, 0.01f, 0.0f);
  for (float s = 0.2f; s < len - 0.25f; s += 0.38f) g.box(s, s + 0.17f, 0.56f, 0.86f, 0.105f, S.deco1, 0.0f, 0.0f);
  if (len > 0.8f) g.box(0.5f * len - 0.14f, 0.5f * len + 0.14f, 1.02f, 1.2f, 0.1f, 0x1C2738, 0.0f, 0.0f);
  g.box(len - 0.05f, len, -0.02f, 1.63f, 0.1f, S.gate_dark, 0.0f, 0.0f);
}

// The pylons at the sides of the passage, with a beacon on top.
void pylon(MeshBuilder* mb, const Style& S, Vec3 base) {
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.42f, 0.0f, -0.48f), v3(0.42f, WALL_H + 0.62f, 0.48f), 0.05f, S.gate_metal);
  box5(mb, v3(-0.45f, WALL_H - 0.05f, -0.51f), v3(0.45f, WALL_H + 0.18f, 0.51f), S.deco1);
  mb_cylinder(mb, v3(0, WALL_H + 0.62f, 0), 0.16f, 0.12f, 0.12f, 6, S.gate_dark);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
  const Part q = part(mb);
  unlit(mb, true);
  mb_ellipsoid(mb, v3(0, WALL_H + 0.86f, 0), v3(0.13f, 0.14f, 0.13f), 6, 3, far_side(S) ? GLOW_CYAN : GLOW_AMBER);
  unlit(mb, false);
  place(mb, q, base, 0.0f, 1.0f);
}

// Over the passage a light truss between the pylons (high: the gate shows under it).
void truss(MeshBuilder* mb, const Style& S, Vec3 mid, float yaw, float span) {
  const Part p = part(mb);
  const float hw = 0.5f * span + 0.35f, y0 = 2.18f, y1 = 2.5f;
  mb_box(mb, v3(-hw, y0, -0.08f), v3(hw, y0 + 0.07f, 0.08f), S.gate_metal);
  mb_box(mb, v3(-hw, y1, -0.08f), v3(hw, y1 + 0.07f, 0.08f), S.gate_metal);
  for (float x = -hw; x < hw - 0.1f; x += 0.5f) {
    const Vec3 a = v3(x, y0 + 0.04f, 0.0f), b = v3(x + 0.5f, y1 + 0.03f, 0.0f);
    pipe(mb, a, b, 0.025f, 0.025f, 3, S.gate_dark);
  }
  place(mb, p, mid, yaw, 1.0f);
  outline(mb, p, 0.03f, S.outline);
}

// --- moving objects ---------------------------------------------------------------------------------

// '*': an alien plant (the far side is full of them; up here a few): bulbs on short stalks with glowing
// tips.
void alien_plant(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.22f, 0.44f, 8, 2, S.bush0);
  for (int k = 0; k < 5; ++k) {
    const float a = 1.26f * (float)k + 0.3f, rr = 0.22f + 0.06f * (float)(k & 1);
    mb_ellipsoid(mb, v3(rr * d_cos(a), 0.36f + 0.08f * (float)(k % 3), rr * d_sin(a)), v3(0.17f, 0.2f, 0.17f), 6, 3, (k & 1) ? S.bush1 : S.bush0);
  }
  outline(mb, p, 0.035f, S.bush_line);
  unlit(mb, true);
  for (int k = 0; k < 5; ++k) {
    const float a = 1.26f * (float)k + 0.3f, rr = 0.22f + 0.06f * (float)(k & 1);
    mb_ellipsoid(mb, v3(rr * d_cos(a), 0.55f + 0.08f * (float)(k % 3), rr * d_sin(a)), v3(0.07f, 0.07f, 0.07f), 4, 2, S.bush_flower);
  }
  unlit(mb, false);
}

// '"': tall alien stalks that hide everyone, with glowing tips.
void alien_stalks(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.12f, 0.46f, 7, 1, S.bush0);
  outline(mb, p, 0.03f, S.bush_line);
  blades(mb, 12, 0.42f, 0.85f, 0.35f, 0.06f, S.bush1, S.bush0, 7);
  unlit(mb, true);
  for (int k = 0; k < 6; ++k) {
    const float a = 2.4f * (float)k + 0.3f, rr = 0.2f + 0.2f * hf(k, 7, 2);
    const Vec3 tip = v3((rr + 0.15f) * d_cos(a), 0.95f + 0.25f * hf(k, 7, 3), (rr + 0.15f) * d_sin(a));
    mb_ellipsoid(mb, tip, v3(0.05f, 0.07f, 0.05f), 4, 2, S.bush_flower);
  }
  unlit(mb, false);
}

// 'x', 'X': a supply canister, white with the orange band (the green band and the green light with
// the talisman inside).
void canister(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.36f, 0.36f, 0.78f, 10, 0xE6E8EC);
  mb_cylinder(mb, v3(0, 0.78f, 0), 0.36f, 0.27f, 0.1f, 10, 0xB8BDC6);
  outline(mb, p, 0.035f, S.outline);
  pipe(mb, v3(0, 0.28f, 0), v3(0, 0.46f, 0), 0.375f, 0.375f, 10, tal ? mark : S.deco1);
  pipe(mb, v3(0, 0.06f, 0), v3(0, 0.12f, 0), 0.372f, 0.372f, 10, METAL_DARK);
  box5(mb, v3(-0.1f, 0.88f, -0.05f), v3(0.1f, 0.94f, 0.05f), METAL_DARK);
  if (tal) {
    unlit(mb, true);
    mb_disc(mb, v3(0, 0.885f, 0.12f), 0.08f, 7, mark);
    mb_disc(mb, v3(0, 0.885f, -0.12f), 0.08f, 7, mark);
    unlit(mb, false);
  }
}

// 'T': a spring pad of the old base.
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

// Alien antenna (target of "abbatti"): three bent legs of dark violet metal, the mast, a ring-shaped
// dish turned to the sky and the orb at the top; the signs that pulse are the rings on the mast, the
// orb and the lights at the feet.
const float AN_TOP = 2.15f;
void antenna_target(MeshBuilder* mb, const Style& S, int d) {
  const uint32_t metal = S.target_stone, metal2 = lighten(metal, 0.22f), dark = lighten(metal, -0.35f);
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.34f, 0.26f, 0.22f, 6, dark);           // the pod it grows out of
    for (int k = 0; k < 3; ++k) {
      const float a = D_TWO_PI * (float)k / 3.0f + 0.52f;
      const Vec3 u = v3(d_cos(a), 0, d_sin(a));
      pipe(mb, u * 0.43f, u * 0.36f + v3(0, 0.55f, 0), 0.08f, 0.065f, 5, metal);
      pipe(mb, u * 0.36f + v3(0, 0.55f, 0), v3(0, 1.0f, 0), 0.065f, 0.06f, 5, metal);
    }
    pipe(mb, v3(0, 0.2f, 0), v3(0, AN_TOP, 0), 0.15f, 0.08f, 6, metal);
    const Part q = part(mb);
    dish_bowl(mb, 0.56f, 0.18f, 8, metal2, dark);
    place_xf(mb, q, xf_mul(xf_translate(v3(0, 1.62f, 0)), xf_rot_x(-0.4f)));
    outline(mb, p, 0.045f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float r = 0.16f - 0.015f * (float)k;
    mb_cylinder(mb, v3(0, 0.62f + 0.32f * (float)k, 0), r, r - 0.01f, 0.09f, 8, col);
  }
  mb_ellipsoid(mb, v3(0, AN_TOP + 0.12f, 0), v3(0.17f, 0.17f, 0.17f), 7, 4, col);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.52f;
    mb_ellipsoid(mb, v3(0.43f * d_cos(a), 0.1f, 0.43f * d_sin(a)), v3(0.07f, 0.05f, 0.07f), 5, 2, col);
  }
  unlit(mb, false);
}

// 'V': the worm's den. A rim of heaved, broken ground around a black throat that goes down, the cracks
// running out on the floor, a dim red glow deep inside (something lives there).
void worm_den(MeshBuilder* mb, const Style& S, Vec3 c, float r, int cells) {
  const int SEG = 14;
  const float ri = r * 0.74f, rm = r * 1.0f, ro = r * 1.32f;
  const uint32_t rim = lighten(S.floor, -0.16f), rim2 = lighten(S.floor, -0.06f), wall = lighten(S.floor, -0.5f);
  Vec3 hole[SEG + 2];
  hole[0] = v3(c.x, 0.02f, c.z);
  for (int k = 0; k <= SEG; ++k) {
    const float a = D_TWO_PI * (float)k / (float)SEG;
    hole[k + 1] = v3(c.x + d_cos(a) * ri * 0.86f, 0.02f, c.z + d_sin(a) * ri * 0.86f);
  }
  unlit(mb, true);
  fan_f(mb, hole, SEG + 2, v3(0, 1, 0), 0x0A080E);
  mb_ring(mb, v3(c.x, 0.025f, c.z), ri * 0.5f, ri * 0.62f, SEG, 0x3A1424);
  unlit(mb, false);
  for (int k = 0; k < SEG; ++k) {
    const float a0 = D_TWO_PI * (float)k / (float)SEG, a1 = D_TWO_PI * (float)(k + 1) / (float)SEG;
    const float j0 = 0.08f * hs(k, (int)(c.x * 4.0f), 3), j1 = 0.08f * hs((k + 1) % SEG, (int)(c.x * 4.0f), 3);
    auto at = [&](float a, float r, float y) { return v3(c.x + d_cos(a) * r, y, c.z + d_sin(a) * r); };
    const Vec3 i0 = at(a0, ri, 0.2f + j0), i1 = at(a1, ri, 0.2f + j1), m0 = at(a0, rm, 0.3f + j0), m1 = at(a1, rm, 0.3f + j1);
    const Vec3 o0 = at(a0, ro, 0.0f), o1 = at(a1, ro, 0.0f), d0 = at(a0, ri * 0.86f, -0.5f), d1 = at(a1, ri * 0.86f, -0.5f);
    quad_f(mb, i0, i1, m1, m0, v3(0, 1, 0), (k & 1) ? rim : rim2);
    quad_f(mb, m0, m1, o1, o0, v3(d_cos(a0), 1.2f, d_sin(a0)), (k & 1) ? rim2 : rim);
    quad_f(mb, i0, i1, d1, d0, v3(c.x - i0.x, 0.0f, c.z - i0.z), wall);
  }
  for (int k = 0; k < 6; ++k) {
    const uint32_t h = hash2((int)(c.x * 8.0f), (int)(c.z * 8.0f), 900 + k);
    const float a = D_TWO_PI * ((float)k + 0.5f * hf((int)h, 1, 2)) / 6.0f;
    const Vec3 u = v3(d_cos(a), 0, d_sin(a)), sd = v3(-u.z, 0, u.x);
    const float l = 0.7f + 0.6f * hf((int)h, 2, 3);
    const Vec3 a0 = v3(c.x, 0.016f, c.z) + u * (ro - 0.1f), a1 = a0 + u * l + sd * (0.25f * hs((int)h, 3, 4));
    quad_f(mb, a0 - sd * 0.05f, a0 + sd * 0.05f, a1 + sd * 0.01f, a1 - sd * 0.01f, v3(0, 1, 0), lighten(S.floor, -0.3f));
    moon_rock(mb, S, v3(c.x, 0.15f, c.z) + u * (rm + 0.1f) + sd * 0.3f, 0.32f + 0.15f * hf((int)h, 4, 5), h, false, rim);
  }
}

// The rover of "scorta": a tub of white metal on four wire wheels, gold foil below, the camera mast with
// its two round eyes at the front; it carries a crystal of the far side in its cradle.
void rover(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.34f, 0.24f, -0.52f), v3(0.34f, 0.5f, 0.5f), 0.06f, 0xDCE0E6);
      mb_box(mb, v3(-0.35f, 0.22f, -0.5f), v3(0.35f, 0.33f, 0.48f), FOIL);
      for (int s = -1; s <= 1; s += 2)
        for (int w = -1; w <= 1; w += 2) {
          const float x = (float)s * CART_WHEEL_X, z = (float)w * CART_WHEEL_Z;
          mb_box(mb, v3(x - 0.08f, 0.45f, z - 0.24f), v3(x + 0.08f, 0.49f, z + 0.24f), METAL_DARK);
        }
      pipe(mb, v3(0, 0.5f, 0.34f), v3(0, 0.9f, 0.38f), 0.03f, 0.03f, 5, METAL_DARK);
      mb_bevel_box(mb, v3(-0.15f, 0.86f, 0.3f), v3(0.15f, 1.02f, 0.44f), 0.02f, 0xEEF0F3);
      outline(mb, p, 0.035f, S.outline);
      unlit(mb, true);
      for (int s = -1; s <= 1; s += 2) {
        Vec3 e[8];
        e[0] = v3(0.065f * (float)s, 0.94f, 0.447f);
        for (int k = 0; k < 7; ++k) {
          const float a = D_TWO_PI * (float)k / 6.0f;
          e[k + 1] = v3(0.065f * (float)s + 0.045f * d_cos(a), 0.94f + 0.045f * d_sin(a), 0.447f);
        }
        fan_f(mb, e, 8, v3(0, 0, 1), 0x1E3A6E);
        const float gx = 0.065f * (float)s;   // the glint
        quad_f(mb, v3(gx + 0.01f, 0.955f, 0.449f), v3(gx + 0.03f, 0.955f, 0.449f), v3(gx + 0.03f, 0.975f, 0.449f), v3(gx + 0.01f, 0.975f, 0.449f),
               v3(0, 0, 1), 0xFFFFFF);
      }
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      const Part w = part(mb);
      mb_cylinder(mb, v3(0, -0.06f, 0), CART_WHEEL_R, CART_WHEEL_R, 0.12f, 10, 0x3A3E46);
      mb_cylinder(mb, v3(0, -0.07f, 0), 0.08f, 0.08f, 0.14f, 6, METAL);
      place_xf(mb, w, xf_rot_z(D_HALF_PI));
      outline(mb, p, 0.025f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_box(mb, v3(-0.26f, 0.0f, -0.4f), v3(0.26f, 0.08f, 0.1f), METAL_DARK);
      for (int s = -1; s <= 1; s += 2) pipe(mb, v3(0.22f * (float)s, 0.06f, -0.15f), v3(0.18f * (float)s, 0.34f, -0.15f), 0.02f, 0.02f, 4, METAL);
      outline(mb, p, 0.025f, S.outline);
      shard(mb, v3(0, 0.05f, -0.15f), normalize(v3(0.1f, 1.0f, 0.05f)), 0.62f, 0.1f, GLOW_CYAN, GLOW_TEAL);
      shard(mb, v3(0.08f, 0.05f, -0.1f), normalize(v3(0.6f, 1.0f, 0.3f)), 0.36f, 0.06f, GLOW_VIOLET, 0x9A6FE0);
      shard(mb, v3(-0.08f, 0.05f, -0.2f), normalize(v3(-0.5f, 1.0f, -0.2f)), 0.32f, 0.06f, GLOW_CYAN, GLOW_TEAL);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

// The palette rows follow the order of Style (level_look.h): ground (floor, path: the trails and the
// crater floors, bed, dirt under rocks and antennas, water (no water on the Moon: dark pools), the
// outside, pave: the bright lip around the crevasses), walls (the cliffs), platforms (the ledges),
// objects, gates; then the parameters and the hooks, the same for the four styles.
#define LUNA_HOOKS                                                                                                    \
  luna_spire, luna_rock, luna_low_wall, luna_block, NULL, luna_deco, burrow

const Style LOOK_TRANQUILLITA = {
  { MUS_TRANQUILLITA, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER"), {} },
  // Mare della Tranquillita': a light warm grey regolith, darker trails of boot prints, bright lips.
  0xB3AEA4, 0x9B968C, 0x8E8A80, 0x9C978C, 0x2A2A34, 0x1C1C24, 0xABA69B, 0x9F9A8F, 0xD2CDC3, 0.05f, 0.06f,
  0xE4F0F0, 0x7A766E,
  0x908B83, 0xAAA59C, 0x66625C, 0x7E7A73, 0x625E59, 0xB4AFA6, 0x4C4945, 0.3f,
  0x928E86, 0xB7B2A9, 0xC6C1B8, 0.24f,
  0x8A857D, 0x6B6760, 0xA9A49B, 0x9A958C, 0x3A3835,
  0x9B968D, 0x76726B, 0x36332F,
  0x8E8A82, 0xA6A198,
  0xD9A440, 0xE8EAEE,
  0xE8E8E4, 0xE47A2C, 0x3C6EC8,
  0xE3E6EA, 0x5E636C, 0x9DA3AD,
  0x25242A,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  6.0f, 4, false, false, false, 0.1f, 0xA29D93, 0x9B968C, false,
  0.0f, 0, 0x7E8CA6, 0x96A6C2, 0x272C3A, 0xB9F2FF, 0xE47A2C, 0xF0F2F5, 0x4A3F5E, 0x6E5A92, 0x3E3450,
  // hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece
  LUNA_HOOKS, tranquillita_piece,
  // wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing, landscape
  luna_wall, luna_plat, luna_pit, luna_wall_dressing, luna_pit_dressing, tranquillita_far,
  // gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target
  airlock_leaf, pylon, truss, alien_plant, alien_stalks, canister, spring_pad, antenna_target,
  // (0.7) den, escort
  worm_den, rover,
};

const Style LOOK_CRATERI = {
  { MUS_CRATERI, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER"), {} },
  // I crateri: rougher and a little warmer, more contrast; the crater floors smooth and darker.
  0xA49C90, 0x8A8378, 0x857E73, 0x8E877C, 0x2A2A34, 0x1C1C24, 0x9C9488, 0x90897D, 0xC7BFB2, 0.08f, 0.08f,
  0xE4F0F0, 0x726B62,
  0x847D73, 0x9F978B, 0x5E5850, 0x766F66, 0x58524B, 0xAAA295, 0x45403A, 0.32f,
  0x887F74, 0xACA498, 0xBAB2A5, 0.26f,
  0x847D73, 0x655F57, 0xA0988C, 0x8F887C, 0x37332E,
  0x938B7F, 0x6C655C, 0x332F2A,
  0x8A8277, 0xA29A8E,
  0x6E6A66, 0x87827D,
  0xE8E8E4, 0xE47A2C, 0x3C6EC8,
  0xE3E6EA, 0x5E636C, 0x9DA3AD,
  0x26231F,
  6.0f, 4, false, false, false, 0.1f, 0x958E82, 0x8A8378, false,
  0.0f, 0, 0x7E8CA6, 0x96A6C2, 0x272C3A, 0xB9F2FF, 0xE47A2C, 0xF0F2F5, 0x4A3F5E, 0x6E5A92, 0x3E3450,
  LUNA_HOOKS, NULL,
  luna_wall, luna_plat, luna_pit, luna_wall_dressing, luna_pit_dressing, crateri_far,
  airlock_leaf, pylon, truss, alien_plant, alien_stalks, canister, spring_pad, antenna_target,
  worm_den, rover,
};

const Style LOOK_LATO_NASCOSTO = {
  { MUS_LATO_NASCOSTO, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER"), {} },
  // Il lato nascosto: blue-grey basalt in the dark, still light enough for whoever moves on it; the
  // lips of the crevasses with a cold tint, the crystals and the plants shine.
  0x56596B, 0x4B4E5F, 0x444757, 0x4C4F60, 0x1C1E2A, 0x12131C, 0x4D5061, 0x464959, 0x7D89AF, 0.06f, 0.06f,
  0xE4F0F0, 0x3A3C4C,
  0x45485A, 0x54576A, 0x313340, 0x3E4152, 0x353746, 0x63677B, 0x26272F, 0.32f,
  0x474A5C, 0x5E6276, 0x6A6E84, 0.26f,
  0x45485A, 0x353746, 0x54576A, 0x4B4E60, 0x1E1F27,
  0x4E5162, 0x3A3C4A, 0x1A1B22,
  0x46495A, 0x585B6E,
  0x3E4152, 0x505366,
  0xE8E8E4, 0xE47A2C, 0x3C6EC8,
  0xCFD4DC, 0x4A4F5A, 0x8B919C,
  0x141419,
  6.0f, 4, false, false, false, 0.1f, 0x4F5265, 0x4B4E5F, false,
  0.0f, 0, 0x3D4A68, 0x4E5E82, 0x161B28, 0x8AFBEF, 0xE47A2C, 0xF0F2F5, 0x4A3F5E, 0x6E5A92, 0x3E3450,
  LUNA_HOOKS, lato_piece,
  luna_wall, luna_plat, luna_pit, luna_wall_dressing, luna_pit_dressing, lato_far,
  airlock_leaf, pylon, truss, alien_plant, alien_stalks, canister, spring_pad, antenna_target,
  worm_den, rover,
};

const Style LOOK_TANA = {
  { MUS_TANA, 2.6f, N_("ANTENNE %d/%d"), N_("ROVER"), {} },
  // La tana del verme: the floor of a great crater, a darker brownish regolith, gnawed by the worm.
  0x968C80, 0x837A6F, 0x7E766B, 0x857C71, 0x2A2A34, 0x1C1C24, 0x8E857A, 0x83796E, 0xB4AA9C, 0.07f, 0.07f,
  0xE4F0F0, 0x6A6259,
  0x7C7369, 0x968D81, 0x574F47, 0x6C645B, 0x4F4842, 0x9E9588, 0x403A34, 0.34f,
  0x807769, 0xA0978A, 0xAEA598, 0.26f,
  0x7C7369, 0x5E574F, 0x968D81, 0x877E73, 0x332E29,
  0x8A8175, 0x655D54, 0x2F2A25,
  0x82796E, 0x9A9185,
  0x6A635B, 0x837B71,
  0xE8E8E4, 0xE47A2C, 0x3C6EC8,
  0xE3E6EA, 0x5E636C, 0x9DA3AD,
  0x241F1B,
  8.0f, 4, false, false, false, 0.1f, 0x8A8175, 0x837A6F, false,
  0.0f, 0, 0x7E8CA6, 0x96A6C2, 0x272C3A, 0xB9F2FF, 0xE47A2C, 0xF0F2F5, 0x4A3F5E, 0x6E5A92, 0x3E3450,
  LUNA_HOOKS, NULL,
  luna_wall, luna_plat, luna_pit, luna_wall_dressing, luna_pit_dressing, tana_far,
  airlock_leaf, pylon, truss, alien_plant, alien_stalks, canister, spring_pad, antenna_target,
  worm_den, rover,
};

#undef LUNA_HOOKS

}  // namespace mapstyle

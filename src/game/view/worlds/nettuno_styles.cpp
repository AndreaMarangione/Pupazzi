// (0.14) The look of the maps of Neptune: the styles Il Mare di Diamanti (it rains diamonds on Neptune: a pale blue sea bed with gems and
// white coral), Tritone (the moon that goes round the wrong way: ground like the rind of a melon, geysers of black nitrogen), La Macchia
// Scura (the deepest and darkest water, plants that glow) and the arena of the Kraken, L'Abisso, with their palettes, parameters and
// hooks (level_look.h), and their air (StyleAir: the colour of the water above, the currents, the three colours of the bottom of the
// trenches). Registered in worlds/styles.cpp.
//
// What says "Neptune" from the play camera: sand under blue water, kelp that stands in ribbons, corals. The currents are bands of deep
// blue with pale arrows sliding on them (drawn by push_flows). The rocks 'o' are stones with brain coral and sponges; the trees 't'
// clumps of kelp; the walls reefs with a band of coral; the blocks of wall the great things of each map (gems, a geyser, glowing
// mushrooms, broken columns); the trenches 'O' go down in steps into the dark. The targets of "abbatti" are the red corals the
// piranhas come out of; the escort of "scorta" the yellow bathyscaphe.
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the pieces of the escort
#include "engine/audio.h"
#include "engine/lang.h"

namespace mapstyle {
extern const Style LOOK_DIAMANTI, LOOK_TRITONE, LOOK_MACCHIA_SCURA, LOOK_ABISSO;
}

namespace {

using namespace mapstyle;

enum { K_DIAMANTI = 0, K_TRITONE, K_MACCHIA, K_ABISSO };
int kind_of(const Style& S) { return &S == &LOOK_TRITONE ? K_TRITONE : (&S == &LOOK_MACCHIA_SCURA ? K_MACCHIA : (&S == &LOOK_ABISSO ? K_ABISSO : K_DIAMANTI)); }

// What Style has no row for: the steps of the trenches (three bands), the coral of the rocks and of the walls (two), the sponges, what glows
// (gems, mushrooms), the hole the monsters come out of, the far landscape (two).
struct Tone { uint32_t cliff0, cliff1, cliff2, coral, coral2, sponge, glow, glow2, hole, far0, far1; };
const Tone TONES[4] = {
  { 0x7FB2CC, 0x3F7898, 0x1C4466, 0xF4F0F6, 0xF2B8C8, 0xFFC46A, 0xBFF6FF, 0xF6D8FF, 0x1E4460, 0x8CBCD4, 0x6CA2C0 },   // Il Mare di Diamanti
  { 0xB0A878, 0x72704E, 0x3C4438, 0xE8A07A, 0xD8786A, 0xE6D08A, 0x8CE8D8, 0x3A3A44, 0x3A3A30, 0xA8A47C, 0x86885E },   // Tritone
  { 0x4A5E96, 0x2A3A6A, 0x141E44, 0x8C5AC8, 0x5AA8D8, 0xC86AB0, 0x6CFFE0, 0xFF8CE8, 0x101834, 0x36487C, 0x283864 },   // La Macchia Scura
  { 0x6A9AA8, 0x38687C, 0x163A50, 0xD87A6A, 0xE8A888, 0xC8B46A, 0x7FF0E4, 0xFFE08A, 0x142E3C, 0x4E8496, 0x386878 },   // L'Abisso
};
const Tone& tone(const Style& S) { return TONES[kind_of(S)]; }

// 'o': a stone with a brain coral on it and a couple of sponges.
void reef_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Tone& T = tone(S);
  const Vec3 at = c + v3(0.07f * hs(cx, cz, 41), 0, 0.07f * hs(cx, cz, 42));
  const float s = 1.0f + 0.12f * hs(cx, cz, 43);
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.36f * s, 0), v3(0.52f * s, 0.5f * s, 0.46f * s), 7, 3, S.rock);
  dome(mb, v3(-0.06f, 0.56f * s, 0.02f), 0.4f * s, 0.46f * s, 0.38f * s, 8, 2, (h & 1u) ? T.coral : T.coral2);
  outline(mb, p, 0.034f, S.rock_line);
  const uint32_t v = (h >> 4) % 3u;
  for (uint32_t k = 0; k < v; ++k) mb_cylinder(mb, v3(0.34f - 0.62f * (float)k, 0.1f, 0.3f - 0.1f * (float)k), 0.08f, 0.12f, 0.42f + 0.16f * (float)k, 6, T.sponge);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
}

// 't': a clump of kelp: ribbons that rise and lean all the same way, pods at the foot; in the dark they have a glowing edge.
void kelp(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Tone& T = tone(S);
  const bool glows = kind_of(S) == K_MACCHIA;
  const int n = detailed ? 6 : 4, N = detailed ? 5 : 3;
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n + (float)(h % 7u), r = 0.16f * s, H = (2.3f + 0.7f * hf((int)h, k, 5)) * s, w = 0.13f * s;
    const Vec3 b = at + v3(r * d_cos(a), 0, r * d_sin(a)), side = v3(d_cos(a * 1.7f), 0, d_sin(a * 1.7f)) * w, nn = v3(-side.z, 0.3f * w, side.x) * (1.0f / w);
    Vec3 p0 = b;
    float w0 = 1.0f;
    for (int j = 1; j <= N; ++j) {
      const float t = (float)j / (float)N;
      const Vec3 p1 = b + v3(0.45f * s * t * t + 0.12f * s * d_sin(6.0f * t + (float)k * 1.9f), H * t, 0.14f * s * d_sin(5.0f * t + (float)k));
      const float w1 = t < 1.0f ? 1.0f - 0.3f * t : 0.05f;
      const uint32_t c = (j + k) & 1 ? S.leaf0 : S.leaf1;
      quad_f(mb, p0 - side * w0, p0 + side * w0, p1 + side * w1, p1 - side * w1, nn, c);
      quad_f(mb, p0 + side * w0, p0 - side * w0, p1 - side * w1, p1 + side * w1, nn * -1.0f, c);
      p0 = p1;
      w0 = w1;
    }
    if (glows && detailed) {
      unlit(mb, true);
      mb_ellipsoid(mb, p0, v3(0.07f, 0.09f, 0.07f), 5, 3, k & 1 ? T.glow : T.glow2);
      unlit(mb, false);
    }
  }
  if (detailed) {
    const Part p = part(mb);
    dome(mb, v3(0, -0.02f, 0), 0.34f * s, 0.22f * s, 0.3f * s, 7, 1, S.trunk_dark);
    outline(mb, p, 0.03f, S.leaf_line);
    place(mb, p, at, 0.0f, 1.0f);
  }
}

void sea_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const Tone& T = tone(S);
  const int kind = kind_of(S);
  const uint32_t v = h % 9u;
  const float a = (float)((h >> 8) % 628u) * 0.01f;
  if (ccell == C_PATH) {
    if (v < 3) pebble(mb, at, 0.7f, S.rock_dark);
    return;
  }
  if (v < 2) {                                                                    // a starfish
    for (int k = 0; k < 5; ++k) {
      const float b = a + D_TWO_PI * (float)k / 5.0f;
      const Vec3 d = v3(d_cos(b), 0, d_sin(b)), s = v3(d.z, 0, -d.x) * 0.055f, o = at + v3(0, 0.02f, 0);
      tri_f(mb, o - s, o + s, o + d * 0.2f, v3(0, 1, 0), T.coral2);
    }
  } else if (v == 2 || v == 3) {
    dome(mb, at, 0.4f, 0.09f, 0.3f, 7, 1, lighten(S.floor, 0.12f));                 // a ripple of sand
  } else if (v == 4) {
    pebble(mb, at, 0.95f, S.rock_dark);
  } else if (v == 5) {                                                            // sponges, or a gem, or a little mushroom that glows
    if (kind == K_DIAMANTI) {
      unlit(mb, true);
      mb_cylinder(mb, at + v3(0, 0.1f, 0), 0.09f, 0.0f, 0.13f, 5, T.glow);
      unlit(mb, false);
      mb_cylinder(mb, at, 0.03f, 0.09f, 0.1f, 5, T.glow2);
    } else if (kind == K_MACCHIA) {
      mb_cylinder(mb, at, 0.03f, 0.03f, 0.2f, 4, T.coral2);
      unlit(mb, true);
      dome(mb, at + v3(0, 0.18f, 0), 0.12f, 0.08f, 0.12f, 6, 1, (h & 16u) ? T.glow : T.glow2);
      unlit(mb, false);
    } else {
      mb_cylinder(mb, at, 0.05f, 0.08f, 0.26f, 5, T.sponge);
      mb_cylinder(mb, at + v3(0.13f, 0, 0.05f), 0.04f, 0.06f, 0.17f, 5, T.sponge);
    }
  } else if (v == 6) {                                                            // a shell
    dome(mb, at, 0.12f, 0.09f, 0.1f, 6, 1, T.coral);
  }
}

void sand_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const Tone& T = tone(S);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.026f, 0), 0.42f, 9, T.hole);
  unlit(mb, false);
  for (int k = 0; k < 7; ++k) {
    const float a = D_TWO_PI * (float)k / 7.0f + 0.3f;
    dome(mb, c + v3(0.48f * d_cos(a), -0.02f, 0.48f * d_sin(a)), 0.18f, 0.11f, 0.18f, 6, 1, (k & 1) ? lighten(S.floor, 0.1f) : lighten(S.floor, -0.08f));
  }
}

// --- the edges ------------------------------------------------------------------------------------------------------------------

// A reef: dark rock below, a band of coral, ledges, sand on top.
void reef_wall(Profile* p, const Style& S, float ybot, float yh) {
  const Tone& T = tone(S);
  if (ybot < -0.5f) {
    pf_pt(p, 0.45f, ybot);
    pf_seg(p, 0.2f, -1.2f, T.cliff2);
    pf_seg(p, 0.24f, 0.0f, S.wall_dark);
  } else {
    pf_pt(p, 0.24f, ybot);
    pf_seg(p, 0.24f, 0.0f, S.wall_dark);
  }
  pf_seg(p, 0.14f, 0.45f, S.wall_dark);
  pf_seg(p, 0.2f, 0.56f, S.wall_band);
  pf_seg(p, 0.16f, 0.8f, S.wall_band2);
  pf_seg(p, 0.06f, 0.88f, S.wall);
  pf_seg(p, 0.04f, yh - 0.34f, S.wall);
  pf_seg(p, 0.13f, yh - 0.26f, S.wall_band);
  pf_seg(p, 0.1f, yh - 0.06f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.24f, ybot > -0.5f ? ybot : 0.0f, yh);
}

// The edge of a trench: a lip of sand, then steps of rock down into the dark.
void trench(Profile* p, const Style& S, float yh) {
  const Tone& T = tone(S);
  pf_pt(p, -0.34f, PIT_WATER_Y);
  pf_seg(p, -0.24f, -1.55f, T.cliff2);
  pf_seg(p, -0.08f, -1.45f, T.cliff1);
  pf_seg(p, -0.08f, -0.9f, T.cliff2);
  pf_seg(p, 0.02f, -0.82f, T.cliff1);
  pf_seg(p, 0.0f, -0.2f, T.cliff0);
  pf_seg(p, 0.03f, -0.14f, lighten(S.pave, 0.12f));
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.03f, -0.25f, yh);
}

void reef_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.08f, 0.14f, S.plat_trim);
  pf_seg(p, 0.03f, yh - 0.2f, S.plat_side);
  pf_seg(p, 0.09f, yh - 0.16f, S.wall_band);
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// --- the great things on the blocks of wall ----------------------------------------------------------------------------------------

void gem(MeshBuilder* mb, Vec3 at, Vec3 dir, float r, float len, uint32_t c0, uint32_t c1) {
  const Vec3 d = normalize(dir), mid = at + d * (len * 0.62f), tip = at + d * len;
  const Vec3 x = normalize(v3(d.y, -d.x, 0.13f)), z = v3(x.y * d.z - x.z * d.y, x.z * d.x - x.x * d.z, x.x * d.y - x.y * d.x);
  for (int k = 0; k < 6; ++k) {
    const float a0 = D_TWO_PI * (float)k / 6.0f, a1 = D_TWO_PI * (float)(k + 1) / 6.0f;
    const Vec3 u0 = x * d_cos(a0) + z * d_sin(a0), u1 = x * d_cos(a1) + z * d_sin(a1), n = u0 + u1;
    quad_f(mb, at + u0 * (r * 0.7f), at + u1 * (r * 0.7f), mid + u1 * r, mid + u0 * r, n, (k & 1) ? c0 : c1);
    tri_f(mb, mid + u0 * r, mid + u1 * r, tip, n + d, (k & 1) ? lighten(c0, 0.2f) : c0);
  }
}

void sea_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const Tone& T = tone(S);
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.5f * fminf(r.x1 - r.x0, r.z1 - r.z0);
  const Vec3 c = r.mid + v3(0, S.block_y - 0.03f, 0);
  const Part p = part(mb);
  switch (kind_of(S)) {
    case K_DIAMANTI:                                                              // a cluster of great gems
      dome(mb, c, R + 0.1f, 0.3f, R + 0.1f, 9, 1, lighten(S.floor, 0.1f));
      gem(mb, c, v3(0.08f, 1.0f, 0.05f), 0.42f * R + 0.1f, 2.5f + 0.4f * hf((int)h, 1, 7), T.glow, 0xE8FCFF);
      gem(mb, c + v3(0.42f * R, 0, 0.3f * R), v3(0.5f, 1.0f, 0.3f), 0.26f * R + 0.06f, 1.5f, T.glow2, 0xF8ECFF);
      gem(mb, c + v3(-0.45f * R, 0, 0.35f * R), v3(-0.5f, 1.0f, 0.35f), 0.24f * R + 0.06f, 1.3f, T.glow, 0xE8FCFF);
      gem(mb, c + v3(-0.1f, 0, -0.5f * R), v3(-0.1f, 1.0f, -0.5f), 0.25f * R + 0.06f, 1.7f, T.glow2, 0xF8ECFF);
      break;
    case K_TRITONE: {                                                             // a geyser: a cone with a black plume that leans
      dome(mb, c, R + 0.12f, 0.34f, R + 0.1f, 9, 1, S.rock);
      mb_cylinder(mb, c + v3(0, 0.1f, 0), 0.74f * R, 0.3f * R, 1.15f, 9, S.rock);
      mb_cylinder(mb, c + v3(0, 1.2f, 0), 0.32f * R, 0.36f * R, 0.16f, 9, T.coral);
      for (int k = 0; k < 5; ++k)
        mb_ellipsoid(mb, c + v3(0.12f * (float)(k * k) * 0.5f, 1.5f + 0.52f * (float)k, 0), v3(0.2f + 0.1f * (float)k, 0.32f, 0.2f + 0.09f * (float)k), 7, 3, (k & 1) ? T.glow2 : lighten(T.glow2, 0.15f));
      break;
    }
    case K_MACCHIA:                                                               // three great mushrooms with glowing caps
      dome(mb, c, R + 0.1f, 0.3f, R + 0.1f, 9, 1, S.rock);
      for (int k = 0; k < 3; ++k) {
        const float a = D_TWO_PI * (float)k / 3.0f + 0.5f, q = k == 0 ? 0.0f : 0.5f * R, H = 2.5f - 0.6f * (float)k;
        const Vec3 b = c + v3(q * d_cos(a), 0, q * d_sin(a));
        mb_cylinder(mb, b, 0.17f, 0.11f, H, 6, T.coral2);
        dome(mb, b + v3(0, H - 0.06f, 0), 0.7f - 0.13f * (float)k, 0.42f, 0.7f - 0.13f * (float)k, 9, 2, k & 1 ? T.sponge : T.coral);
      }
      break;
    default:                                                                      // a broken column of a drowned temple, coral on it
      dome(mb, c, R + 0.1f, 0.26f, R + 0.1f, 9, 1, S.rock);
      mb_cylinder(mb, c + v3(0, 0.1f, 0), 0.62f * R, 0.62f * R, 0.24f, 10, S.block_top);
      mb_cylinder(mb, c + v3(0, 0.34f, 0), 0.48f * R, 0.42f * R, 1.7f + 0.5f * hf((int)h, 2, 7), 9, S.block);
      dome(mb, c + v3(0.3f * R, 0.3f, 0.36f * R), 0.26f, 0.3f, 0.24f, 7, 2, T.coral);
      break;
  }
  outline(mb, p, 0.045f, S.outline);
  if (kind_of(S) != K_MACCHIA) return;
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {                                                   // the light under the caps and their dots
    const float a = D_TWO_PI * (float)k / 3.0f + 0.5f, q = k == 0 ? 0.0f : 0.5f * R, H = 2.5f - 0.6f * (float)k;
    const Vec3 b = c + v3(q * d_cos(a), H + 0.24f, q * d_sin(a));
    for (int j = 0; j < 4; ++j) {
      const float e = 0.6f + D_HALF_PI * (float)j;
      mb_ellipsoid(mb, b + v3((0.42f - 0.08f * (float)k) * d_cos(e), 0.0f, (0.42f - 0.08f * (float)k) * d_sin(e)), v3(0.09f, 0.07f, 0.09f), 5, 3, (j + k) & 1 ? T.glow : T.glow2);
    }
  }
  unlit(mb, false);
}

// --- the landscape -----------------------------------------------------------------------------------------------------------------

void sea_field(const Style& S) {
  const Tone& T = tone(S);
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  const int kind = kind_of(S);
  for (int gz = -18; gz <= 18; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 4.8f + 1.9f * hs(gx, gz, 801), z = cz + (float)gz * 4.8f + 1.9f * hs(gx, gz, 802), d = out_dist(x, z);
      if (d < 2.4f || hf(gx, gz, 804) > 0.62f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 56.0f || !far_seen(x, z, 4.0f))) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const uint32_t v = hash2(gx, gz, 806) % 8u, h = hash2(gx, gz, 807);
      const float s = (strip ? 1.0f : 2.4f) * (0.7f + 0.7f * hf(gx, gz, 803));
      if (v < 4) dome(mb, v3(x, -0.05f, z), 1.4f * s, 0.34f * s, 1.1f * s, strip ? 6 : 8, 1, (v & 1u) ? T.far0 : T.far1);
      else if (v < 6) kelp(mb, S, v3(x, -0.05f, z), 0.85f * (strip ? 1.0f : 1.7f), h, false);
      else if (v == 6 || kind == K_ABISSO) {
        dome(mb, v3(x, -0.1f, z), 0.7f * s, 0.6f * s, 0.6f * s, 7, 2, S.rock_dark);
        dome(mb, v3(x + 0.2f * s, 0.2f * s, z), 0.4f * s, 0.42f * s, 0.36f * s, 7, 1, (h & 1u) ? T.coral : T.coral2);
      } else if (kind == K_DIAMANTI) {
        gem(mb, v3(x, -0.1f, z), v3(0.3f * hs(gx, gz, 808), 1.0f, 0.2f), 0.3f * s, 1.5f * s, T.glow, 0xE8FCFF);
      } else if (kind == K_TRITONE) {
        mb_cylinder(mb, v3(x, 0, z), 0.7f * s, 0.25f * s, 0.8f * s, 7, S.rock);
        for (int k = 0; k < 4; ++k) mb_ellipsoid(mb, v3(x + 0.18f * s * (float)(k * k), (1.0f + 0.7f * (float)k) * s, z), v3((0.2f + 0.12f * (float)k) * s, 0.4f * s, 0.2f * s), 6, 2, (k & 1) ? T.glow2 : lighten(T.glow2, 0.2f));
      } else {
        mb_cylinder(mb, v3(x, 0, z), 0.12f * s, 0.08f * s, 1.3f * s, 5, T.coral2);
        unlit(mb, true);
        dome(mb, v3(x, 1.25f * s, z), 0.55f * s, 0.34f * s, 0.55f * s, 8, 1, (h & 1u) ? lighten(T.glow, -0.35f) : lighten(T.glow2, -0.35f));
        unlit(mb, false);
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

// Shafts of light that come down through the water, far away, all leaning the same way; on Triton Neptune itself, blue, with its dark spot.
void shafts(bool south, uint32_t c, int n) {
  float bx, bz;
  start_and_end(south, &bx, &bz);
  const float z = south ? bz + 92.0f : bz - 48.0f;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  for (int k = 0; k < n; ++k) {
    const float x = bx - 62.0f + 124.0f * ((float)k + 0.6f * hf(k, 1, 911)) / (float)n, w = 1.2f + 2.6f * hf(k, 2, 911), h = 26.0f + 14.0f * hf(k, 3, 911), lean = 7.0f;
    if (!far_seen(x, z, 6.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    quad_f(mb, v3(x - w, 0.0f, z), v3(x + w, 0.0f, z), v3(x + w * 0.5f + lean, h, z), v3(x - w * 0.5f + lean, h, z), face, c);
    unlit(mb, false);
  }
}

void blue_planet(bool south, float size, uint32_t dark) {
  float bx, bz;
  start_and_end(south, &bx, &bz);
  const float z = south ? bz + 96.0f : bz - 50.0f, xc = south ? bx - 38.0f : bx + 14.0f, yc = south ? 2.0f + 0.85f * size : 3.0f + 1.05f * size;
  if (!far_seen(xc, z, size)) return;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  MeshBuilder* mb = scene_mb(xc, z);
  unlit(mb, true);
  static const uint32_t BELT[7] = { 0x2C58B8, 0x3A6ED0, 0x4C86E4, 0x3F78DA, 0x5C98F0, 0x3A6ED0, 0x2A50A8 };
  for (int b = 0; b < 7; ++b) {
    const float a0 = -D_HALF_PI + D_PI * (float)b / 7.0f, a1 = -D_HALF_PI + D_PI * (float)(b + 1) / 7.0f;
    const float y0 = yc + size * d_sin(a0), y1 = yc + size * d_sin(a1), r0 = size * d_cos(a0), r1 = size * d_cos(a1);
    quad_f(mb, v3(xc - r0, y0, z), v3(xc + r0, y0, z), v3(xc + r1, y1, z), v3(xc - r1, y1, z), face, b < 5 ? BELT[b] : mix(BELT[b], dark, 0.2f));
  }
  mb_ellipsoid(mb, v3(xc - 0.25f * size, yc - 0.1f * size, z + face.z * 0.4f), v3(0.3f * size, 0.14f * size, 0.02f), 10, 3, 0x1C3A86);
  mb_ellipsoid(mb, v3(xc + 0.1f * size, yc + 0.22f * size, z + face.z * 0.4f), v3(0.34f * size, 0.03f * size, 0.02f), 8, 2, 0xE8F4FF);
  unlit(mb, false);
}

// Banks of dark water far below in the trenches, only over their cells.
void trench_fog(const Style& S) {
  const Tone& T = tone(S);
  const Level* L = B.L;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PIT || hf(cx, cz, 611) > 0.3f) continue;
      const Vec3 c = ccenter(cx, cz);
      MeshBuilder* mb = scene_mb(c.x, c.z);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(c.x, PIT_WATER_Y + 0.02f, c.z), v3(0.46f, 0.12f, 0.3f), 7, 2, mix(T.cliff2, T.cliff1, 0.35f * hf(cx, cz, 612)));
      unlit(mb, false);
    }
}

void diamanti_far(const Style& S) { trench_fog(S); sea_field(S); shafts(true, 0x6CB4D8, 9); shafts(false, 0x6CB4D8, 9); }
void tritone_far(const Style& S) { trench_fog(S); sea_field(S); blue_planet(true, 6.4f, 0x0E1C3A); blue_planet(false, 11.0f, 0x0E1C3A); }
void macchia_far(const Style& S) { trench_fog(S); sea_field(S); shafts(true, 0x1C2C62, 5); shafts(false, 0x1C2C62, 5); }
void abisso_far(const Style& S) { trench_fog(S); sea_field(S); shafts(true, 0x2C7488, 7); shafts(false, 0x2C7488, 7); }

// --- the things -----------------------------------------------------------------------------------------------------------------------

// The coral the piranhas come out of (target of "abbatti"): a red trunk with branches and round holes; the signs: a light in every hole.
void coral_target(MeshBuilder* mb, const Style& S, int d) {
  static const float HOLE[4][3] = { { 0.0f, 0.62f, 0.4f }, { -0.26f, 1.02f, 0.24f }, { 0.28f, 1.1f, 0.2f }, { 0.02f, 1.36f, 0.22f } };
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_ellipsoid(mb, v3(0, 0.55f, 0), v3(0.48f, 0.62f, 0.42f), 9, 5, S.target_stone);
    pipe(mb, v3(-0.1f, 0.8f, 0), v3(-0.42f, 1.5f, -0.04f), 0.2f, 0.13f, 7, S.target_stone);
    pipe(mb, v3(0.12f, 0.8f, 0), v3(0.44f, 1.6f, -0.06f), 0.2f, 0.13f, 7, S.target_stone);
    pipe(mb, v3(0, 0.9f, 0), v3(0.0f, 1.85f, 0.02f), 0.22f, 0.14f, 7, S.target_stone);
    pipe(mb, v3(-0.34f, 1.3f, -0.03f), v3(-0.66f, 1.62f, 0.0f), 0.11f, 0.08f, 6, S.target_stone);
    pipe(mb, v3(0.36f, 1.36f, -0.05f), v3(0.62f, 1.78f, 0.05f), 0.11f, 0.08f, 6, S.target_stone);
    outline(mb, p, 0.045f, TARGET_INK);
    mb_ellipsoid(mb, v3(-0.42f, 1.52f, -0.04f), v3(0.17f, 0.12f, 0.17f), 7, 3, S.target_band);
    mb_ellipsoid(mb, v3(0.44f, 1.62f, -0.06f), v3(0.17f, 0.12f, 0.17f), 7, 3, S.target_band);
    mb_ellipsoid(mb, v3(0, 1.87f, 0.02f), v3(0.18f, 0.13f, 0.18f), 7, 3, S.target_band);
    for (const auto& q : HOLE) mb_ellipsoid(mb, v3(q[0], q[1], q[2]), v3(0.13f, 0.14f, 0.05f), 8, 3, S.target_band2);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (const auto& q : HOLE) mb_ellipsoid(mb, v3(q[0], q[1], q[2] + 0.045f), v3(0.07f, 0.075f, 0.02f), 6, 3, col);
  mb_ring(mb, v3(0, 0.02f, 0), 0.62f, 0.7f, 12, col);
  unlit(mb, false);
}

// The bathyscaphe (escort): a yellow ball with a great porthole and two lamps on a frame with wheels, the bell of its hatch and the propeller on top.
void bathyscaphe(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.42f, 0.2f, -0.56f), v3(0.42f, 0.32f, 0.54f), 0.03f, 0x4A5A6E);
      mb_ellipsoid(mb, v3(0, 0.66f, 0), v3(0.5f, 0.46f, 0.56f), 12, 7, 0xFFC93C);
      pipe(mb, v3(-0.36f, 0.42f, 0.36f), v3(-0.42f, 0.46f, 0.62f), 0.08f, 0.1f, 6, 0x8A96A8);
      pipe(mb, v3(0.36f, 0.42f, 0.36f), v3(0.42f, 0.46f, 0.62f), 0.08f, 0.1f, 6, 0x8A96A8);
      outline(mb, p, 0.032f, S.outline);
      mb_ellipsoid(mb, v3(0, 0.72f, 0.46f), v3(0.27f, 0.25f, 0.13f), 12, 4, 0x6A7688);        // the porthole and its glass
      mb_ellipsoid(mb, v3(0, 0.72f, 0.52f), v3(0.2f, 0.18f, 0.1f), 11, 4, 0x9CF0F4);
      unlit(mb, true);
      mb_disc(mb, v3(0, 0, 0), 0.001f, 3, 0xFFFFFF);
      mb_ellipsoid(mb, v3(-0.42f, 0.46f, 0.62f), v3(0.075f, 0.075f, 0.03f), 7, 3, 0xFFF6C0);
      mb_ellipsoid(mb, v3(0.42f, 0.46f, 0.62f), v3(0.075f, 0.075f, 0.03f), 7, 3, 0xFFF6C0);
      unlit(mb, false);
      for (int k = 0; k < 2; ++k) mb_box(mb, v3(-0.505f, 0.6f + 0.1f * (float)k, -0.2f), v3(0.505f, 0.63f + 0.1f * (float)k, 0.1f), 0xD8762A);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.06f, 0.14f, 0.14f), 7, 4, 0x2E3A4A);
      mb_box(mb, v3(-0.065f, -0.03f, -0.11f), v3(0.065f, 0.03f, 0.11f), 0x8A96A8);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_cylinder(mb, v3(0, 0.38f, -0.04f), 0.2f, 0.18f, 0.18f, 9, 0xD8762A);
      mb_cylinder(mb, v3(0, 0.56f, -0.04f), 0.23f, 0.12f, 0.08f, 9, 0x8A96A8);
      pipe(mb, v3(0, 0.62f, -0.04f), v3(0, 0.92f, -0.04f), 0.022f, 0.022f, 5, 0x8A96A8);
      mb_bevel_box(mb, v3(-0.34f, 0.84f, -0.08f), v3(0.34f, 0.88f, 0.0f), 0.01f, 0xE8EEF4);
      outline(mb, p, 0.025f, S.outline);
      break;
    }
  }
}

// Gates: two panels of planks from a wreck, bound in bronze, barnacles on them.
void wreck_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  const int n = 4;
  for (int k = 0; k < n; ++k)
    g.box(0.06f + (g.len - 0.06f) * (float)k / (float)n + 0.01f, 0.06f + (g.len - 0.06f) * (float)(k + 1) / (float)n - 0.01f, -0.02f, 1.44f + 0.12f * (float)((k * 3) % 4 == 1), 0.07f, S.gate, 0.02f, 0.03f);
  g.box(0.08f, g.len - 0.04f, 0.32f, 0.42f, 0.1f, S.gate_metal, 0.0f, 0.0f);
  g.box(0.08f, g.len - 0.04f, 1.06f, 1.16f, 0.1f, S.gate_metal, 0.0f, 0.0f);
}

}  // namespace

namespace mapstyle {

// The air of Neptune (StyleAir): the water above, no veil, the shadows, the three colours of the bottom of the trenches, the currents.
#define NETTUNO_AIR(SKY_TOP, SKY_BOT, SEA0, SEA1, SEA2, SHADOWS, FLOW) { SKY_TOP, SKY_BOT, 0, 0, 0, 0, 0, 0, SHADOWS, 0, 0, 0, 0, SEA0, SEA1, SEA2, 0, 0, 0, FLOW }

// The hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece; wall_profile, plat_profile,
// pit_profile, wall_dressing, pit_dressing; after the landscape: gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target; den,
// escort.
#define NETTUNO_HOOKS kelp, reef_rock, NULL, NULL, NULL, sea_deco, sand_spawn, sea_piece, reef_wall, reef_plat, trench, NULL, NULL
#define NETTUNO_THINGS wreck_leaf, NULL, NULL, NULL, NULL, NULL, NULL, coral_target, NULL, bathyscaphe

// The palette rows follow the order of Style (level_look.h).
const Style LOOK_DIAMANTI = {
  { MUS_DIAMANTI, 2.1f, N_("CORALLI %d/%d"), N_("BATISCAFO"), NETTUNO_AIR(0x1E6CA8, 0x8CD0EC, 0x1E4C74, 0x2A6290, 0x16385A, 2, 0x3C9CC8) },
  // Il Mare di Diamanti: pale blue sand, white and pink coral on slate-blue rock, gems.
  0xC2DCE4, 0x9CC0D0, 0xAED0D8, 0x98BECC, 0x2A2C32, 0x1A1B20, 0x9CC4D6, 0x86B2C8, 0xDCEEF2, 0.04f, 0.045f,
  0xE8F6FA, 0x7FB2CC,
  0x5A86A4, 0xC2DCE4, 0x34587A, 0xF2B8C8, 0xD88CA6, 0xDCEEF2, 0x14304A, 0.35f,
  0x6A96B0, 0xD2E8EE, 0x46708C, 0.2f,
  0x3E8A6A, 0x2C6450, 0x58B088, 0x3F9270, 0x12382E,
  0x62849C, 0x46667E, 0x142C40,
  0x6A96B0, 0xD2E8EE,
  0x8CB4C8, 0xE4F2F6,
  0xF2B8C8, 0xFFF2D8, 0x34587A,
  0xA87848, 0x684830, 0xE0B050,
  0x10283C,
  6.0f, 4, false, false, false, 0.08f, 0x8CB4C8, 0x5E5048, false,
  0.0f, 0, 0x58B088, 0x3F9270, 0x164A3A, 0xFFC4D8, 0x34587A, 0xE4F2F6, 0xD8485A, 0xFF9AA0, 0x3A1220,
  NETTUNO_HOOKS, diamanti_far,
  NETTUNO_THINGS,
};

const Style LOOK_TRITONE = {
  { MUS_TRITONE, 2.1f, N_("CORALLI %d/%d"), N_("BATISCAFO"), NETTUNO_AIR(0x121C3C, 0x5C86A8, 0x2E3830, 0x3E4A3C, 0x20281F, 0, 0x3F9CB4) },
  // Tritone: the rind of a melon, sand green and straw, orange-pink coral, rock of moss and ash; the water a dark blue sky.
  0xD0C89C, 0xAEA67C, 0xBEB88C, 0xA8A278, 0x2A2C32, 0x1A1B20, 0xA8A47C, 0x949268, 0xE4DEB8, 0.055f, 0.06f,
  0xF0ECD0, 0xB0A878,
  0x7E8260, 0xD0C89C, 0x54583E, 0xE8A07A, 0xC47A62, 0xE4DEB8, 0x26281C, 0.35f,
  0x96946C, 0xDCD6AC, 0x6C6C4C, 0.2f,
  0x5E8C46, 0x44682E, 0x84B45C, 0x639444, 0x1E3414,
  0x7C7C5E, 0x5C5E44, 0x26281C,
  0x96946C, 0xDCD6AC,
  0xAEA87C, 0xE8E2BE,
  0xE8A07A, 0xFFE8C0, 0x54583E,
  0xA87848, 0x684830, 0x8CE8D8,
  0x20221A,
  6.0f, 4, false, false, false, 0.08f, 0xAEA67C, 0x5E5040, false,
  0.0f, 0, 0x84B45C, 0x639444, 0x26421C, 0xFFB07A, 0x54583E, 0xE8E2BE, 0xD0483E, 0xFF9A7A, 0x34140E,
  NETTUNO_HOOKS, tritone_far,
  NETTUNO_THINGS,
};

const Style LOOK_MACCHIA_SCURA = {
  { MUS_MACCHIA_SCURA, 2.1f, N_("CORALLI %d/%d"), N_("BATISCAFO"), NETTUNO_AIR(0x060A20, 0x1C3470, 0x0E1636, 0x16224C, 0x0A1028, 1, 0x2C6CB8) },
  // La Macchia Scura: indigo sand in the half-light, violet and blue corals, everything that lives glows.
  0x7686B2, 0x5E6E9A, 0x68789E, 0x546492, 0x2A2C32, 0x1A1B20, 0x44568A, 0x384878, 0x9AA8D0, 0.055f, 0.06f,
  0xC0D0F0, 0x4A5E96,
  0x3A4A82, 0x7686B2, 0x222E5C, 0x8C5AC8, 0x5E3C9C, 0x8E9CC8, 0x0C1230, 0.15f,
  0x485A92, 0x8E9CC8, 0x303E70, 0.12f,
  0x2E8C8C, 0x1E5E66, 0x3CB0A8, 0x2A8C8C, 0x0A2A34,
  0x42528A, 0x2E3C6A, 0x0C1230,
  0x485A92, 0x8E9CC8,
  0x5E70A8, 0xA2B0DA,
  0x6CFFE0, 0xFF8CE8, 0x222E5C,
  0x86624E, 0x503A34, 0x6CFFE0,
  0x0A0E26,
  6.0f, 4, false, false, false, 0.08f, 0x546492, 0x483C40, false,
  0.0f, 0, 0x3CB0A8, 0x2A8C8C, 0x0E3A42, 0xFF8CE8, 0x222E5C, 0xA2B0DA, 0xC83A6E, 0xFF8CB8, 0x1E0C24,
  NETTUNO_HOOKS, macchia_far,
  NETTUNO_THINGS,
};

const Style LOOK_ABISSO = {
  { MUS_ABISSO, 2.1f, N_("CORALLI %d/%d"), N_("BATISCAFO"), NETTUNO_AIR(0x0A2C44, 0x3C94A4, 0x0C2838, 0x143C50, 0x081C2A, 2, 0x2C88AC) },
  // L'Abisso: grey-teal sand round the pit (the violet Kraken, its magenta arms and the red marks stand out on it), broken columns.
  0x9AB8BA, 0x7C9CA0, 0x8AA8AA, 0x74969A, 0x2A2C32, 0x1A1B20, 0x5E8C9A, 0x4C7A8A, 0xB8D2D2, 0.05f, 0.05f,
  0xD8ECEC, 0x6A9AA8,
  0x3E6A7C, 0x9AB8BA, 0x244658, 0xD87A6A, 0xB45C54, 0xB8D2D2, 0x0C2030, 0.3f,
  0x527E8E, 0xAECACC, 0x365E70, 0.18f,
  0x35866A, 0x24604C, 0x4CA884, 0x368A6C, 0x0E342A,
  0x4A7282, 0x345664, 0x0E2430,
  0x527E8E, 0xAECACC,
  0xA8B4A0, 0xD2DCC4,
  0xE8A888, 0xFFE8C8, 0x244658,
  0x9A7048, 0x5E4632, 0xD8B25A,
  0x0C1E2A,
  6.0f, 4, false, false, false, 0.08f, 0x7C9CA0, 0x54483E, false,
  0.0f, 0, 0x4CA884, 0x368A6C, 0x144032, 0xFFB89A, 0x244658, 0xD2DCC4, 0xC83A4E, 0xFF8C8C, 0x2A1018,
  NETTUNO_HOOKS, abisso_far,
  NETTUNO_THINGS,
};

#undef NETTUNO_AIR
#undef NETTUNO_HOOKS
#undef NETTUNO_THINGS

}  // namespace mapstyle

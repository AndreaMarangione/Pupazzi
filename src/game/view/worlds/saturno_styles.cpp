// (0.12) The look of the maps of Saturn: the styles Gli Anelli (broad pieces of the rings, cream and blue-grey ice over the dark of
// space, the planet huge on the horizon), Encelado (the white moon: snow, blue cracks, geysers far away), L'Esagono (the storm with
// six sides at the pole: gold and blue cloud, walls like prisms) and the arena of the Guardian, La Divisione di Cassini (a disc of
// dark ice in the gap between two rings), with their palettes, parameters and hooks (level_look.h), and their air (StyleAir: the
// sky, the three colours of what lies at the bottom of the void). Registered in worlds/styles.cpp.
//
// What says "Saturn" from the play camera: ice, hard and bright, with facets and glints; the pits 'O' are the dark between the
// rings, their edges broken slabs of ice going down into space, bands of ring dust far below. The rocks 'o' are clusters of ice
// crystals; the walls cliffs of layered ice; the blocks of wall great prisms (six sides on the Hexagon); the paths ',' polished
// ice. The grooves of the blocks that slide and the blocks themselves are common (game_draw.cpp, push_slides). The targets of
// "abbatti" are the magnets that hold the rings together (a horseshoe of red and steel on a pedestal, arcs of light between its
// tips); the escort of "scorta" a sledge loaded with crates of instruments.
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the pieces of the escort
#include "engine/audio.h"
#include "engine/lang.h"

namespace mapstyle {
extern const Style LOOK_ANELLI, LOOK_ENCELADO, LOOK_ESAGONO, LOOK_CASSINI;
}

namespace {

using namespace mapstyle;

enum { K_ANELLI = 0, K_ENCELADO, K_ESAGONO, K_CASSINI };
int kind_of(const Style& S) { return &S == &LOOK_ENCELADO ? K_ENCELADO : (&S == &LOOK_ESAGONO ? K_ESAGONO : (&S == &LOOK_CASSINI ? K_CASSINI : K_ANELLI)); }

// What Style has no row for: the slabs of the edges going down into the dark (three bands), the glints of the ice (two, unlit),
// the hole where the monsters come out, the dust of the rings far below (two, unlit), the billows of the far landscape (two).
struct Tone { uint32_t cliff0, cliff1, cliff2, glint0, glint1, hole, dust0, dust1, far0, far1; };
const Tone TONES[4] = {
  { 0xB8C6D6, 0x7E90AA, 0x46546E, 0xFFFFFF, 0xFFE9B8, 0x2A3448, 0xC8A870, 0x8A9CB8, 0xD8CFC0, 0xC2CCDA },   // Gli Anelli
  { 0xC6E0F0, 0x82B4D6, 0x3E6E9C, 0xFFFFFF, 0xBFEAFF, 0x3A6484, 0x9CC8E4, 0x6C9CC4, 0xEEF6FC, 0xD6E8F4 },   // Encelado
  { 0xC9A86A, 0x8E6E44, 0x4C3E38, 0xFFF3C8, 0x9CC8F0, 0x3A3030, 0xE0B860, 0x4C6EA0, 0xD6B476, 0x6E86AC },   // L'Esagono
  { 0x7488A4, 0x46587A, 0x232E48, 0xDDF2FF, 0xFFD98A, 0x141C2C, 0xD8B46C, 0x5E78A0, 0x55688A, 0x3E4E6E },   // La Divisione di Cassini
};
const Tone& tone(const Style& S) { return TONES[kind_of(S)]; }

// A crystal: a prism of `sides` sides with its point, from b along dir (unit), len long and w thick, its faces in two tones.
void crystal(MeshBuilder* mb, Vec3 b, Vec3 dir, float len, float w, int sides, uint32_t c0, uint32_t c1) {
  const Vec3 hint = fabsf(dir.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0), e1 = normalize(cross(dir, hint)), e2 = cross(e1, dir);
  const Vec3 m = b + dir * (len * 0.74f), tip = b + dir * len;
  Vec3 lo[6], hi[6];
  for (int k = 0; k < sides; ++k) {
    const float a = D_TWO_PI * (float)k / (float)sides + 0.4f;
    const Vec3 o = e1 * d_cos(a) + e2 * d_sin(a);
    lo[k] = b + o * w;
    hi[k] = m + o * (w * 0.86f);
  }
  for (int k = 0; k < sides; ++k) {
    const int k1 = (k + 1) % sides;
    quad_f(mb, lo[k], lo[k1], hi[k1], hi[k], (lo[k] + lo[k1]) * 0.5f - b, (k & 1) ? c0 : c1);
    tri_f(mb, hi[k], hi[k1], tip, (hi[k] + hi[k1]) * 0.5f - m + dir * 0.3f, (k & 1) ? lighten(c0, 0.18f) : lighten(c1, 0.1f));
  }
}

// Glints (unlit): little diamonds lying round "at".
void glints(MeshBuilder* mb, Vec3 at, float r, int n, uint32_t h, uint32_t c0, uint32_t c1) {
  unlit(mb, true);
  for (int k = 0; k < n; ++k) {
    const float a = 2.4f * (float)k + (float)(h % 7u), d = r * (0.2f + 0.8f * hf((int)h, k, 31)), s = 0.035f + 0.03f * hf((int)h, k, 32);
    const Vec3 c = at + v3(d * d_cos(a), 0.016f + 0.006f * (float)(k & 1), d * d_sin(a));
    quad_f(mb, c + v3(-s, 0, 0), c + v3(0, 0, -s * 0.7f), c + v3(s, 0, 0), c + v3(0, 0, s * 0.7f), v3(0, 1, 0), (k & 1) ? c0 : c1);
  }
  unlit(mb, false);
}

// 'o': a cluster of crystals of ice, a little over a metre high: three leaning out of a mound.
void ice_cluster(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  dome(mb, v3(0, -0.02f, 0), 0.48f * s, 0.34f * s, 0.44f * s, 7, 2, S.rock_dark);
  crystal(mb, v3(0, 0.1f, 0), normalize(v3(0.08f * hs((int)h, 1, 3), 1.0f, 0.06f)), 1.05f * s, 0.24f * s, 5, S.rock, lighten(S.rock, 0.12f));
  crystal(mb, v3(0.2f * s, 0.08f, 0.08f * s), normalize(v3(0.65f, 1.0f, 0.2f)), 0.78f * s, 0.16f * s, 5, S.rock_dark, S.rock);
  if (detailed) crystal(mb, v3(-0.2f * s, 0.08f, 0.1f * s), normalize(v3(-0.6f, 1.0f, 0.35f)), 0.66f * s, 0.15f * s, 5, S.rock, lighten(S.rock, 0.1f));
  if (detailed) outline(mb, p, 0.03f, S.rock_line);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
}
void saturn_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.07f * hs(cx, cz, 41), 0, 0.07f * hs(cx, cz, 42));
  ice_cluster(mb, S, at, 1.06f + 0.12f * hs(cx, cz, 43), h, true);
  if ((h >> 4) % 3u == 0u) pebble(mb, at + v3(0.52f, 0, 0.36f), 1.0f, S.rock_dark);
}
// 't': a tall spire of ice.
void ice_spire(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  crystal(mb, at + v3(0, -0.05f, 0), normalize(v3(0.05f * hs((int)h, 1, 2), 1.0f, 0.03f)), 2.9f * s, 0.32f * s, 6, S.trunk, S.leaf0);
  if (!detailed) return;
  crystal(mb, at + v3(0.3f * s, -0.05f, 0.12f * s), normalize(v3(0.42f, 1.0f, 0.2f)), 1.5f * s, 0.18f * s, 5, S.leaf1, S.trunk);
  crystal(mb, at + v3(-0.26f * s, -0.05f, 0.1f * s), normalize(v3(-0.4f, 1.0f, 0.25f)), 1.2f * s, 0.16f * s, 5, S.trunk_dark, S.leaf0);
}

void saturn_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const Tone& T = tone(S);
  const uint32_t v = h % 9u;
  if (ccell == C_PATH) {
    if (v < 4) glints(mb, at, 0.4f, 3, h, T.glint0, T.glint1);
    return;
  }
  if (v < 2) glints(mb, at, 0.45f, 3, h, T.glint0, T.glint1);
  else if (v == 2) {                                        // a crack in the ice: three thin strokes
    const float yaw = (float)(h % 31u) * 0.2f;
    Vec3 a = at;
    for (int k = 0; k < 3; ++k) {
      const Vec3 d = v3(d_sin(yaw + 0.7f * hs((int)h, k, 8)), 0, d_cos(yaw + 0.7f * hs((int)h, k, 8))), sd = v3(d.z, 0, -d.x) * 0.022f, b = a + d * 0.34f, up = v3(0, 0.012f, 0);
      quad_f(mb, a - sd + up, a + sd + up, b + sd * 0.6f + up, b - sd * 0.6f + up, v3(0, 1, 0), lighten(S.floor, -0.2f));
      a = b;
    }
  } else if (v == 3) {                                      // a splinter of ice sticking out
    crystal(mb, at, normalize(v3(0.4f * hs((int)h, 1, 9), 1.0f, 0.3f)), 0.32f, 0.07f, 4, S.rock, lighten(S.rock, 0.12f));
  } else if (v == 4) {
    pebble(mb, at, 0.9f, S.rock_dark);
  } else if (v == 5 && kind_of(S) == K_ENCELADO) {           // a drift of snow
    dome(mb, at, 0.36f, 0.09f, 0.26f, 7, 1, lighten(S.floor, 0.05f));
  }
}

void saturn_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const Tone& T = tone(S);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.026f, 0), 0.42f, 8, T.hole);
  unlit(mb, false);
  for (int k = 0; k < 5; ++k) {
    const float a = D_TWO_PI * (float)k / 5.0f + 0.3f;
    crystal(mb, c + v3(0.46f * d_cos(a), -0.02f, 0.46f * d_sin(a)), normalize(v3(0.7f * d_cos(a), 1.0f, 0.7f * d_sin(a))), 0.24f, 0.07f, 4, S.rock_dark, S.rock);
  }
}

// --- the edges ---------------------------------------------------------------------------------------------------------------

// A cliff of layered ice: steps in and out, a bright lip on top.
void saturn_wall(Profile* p, const Style& S, float ybot, float yh) {
  if (ybot < -0.5f) {
    pf_pt(p, 0.45f, ybot);
    pf_seg(p, 0.2f, -1.2f, tone(S).cliff2);
    pf_seg(p, 0.26f, 0.0f, S.wall_dark);
  } else {
    pf_pt(p, 0.26f, ybot);
    pf_seg(p, 0.26f, 0.0f, S.wall_dark);
  }
  pf_seg(p, 0.24f, 0.34f, S.wall_dark);
  pf_seg(p, 0.14f, 0.42f, S.wall_band);
  pf_seg(p, 0.16f, 0.84f, S.wall);
  pf_seg(p, 0.07f, 0.92f, S.wall_band2);
  pf_seg(p, 0.09f, yh - 0.16f, S.wall);
  pf_seg(p, 0.05f, yh - 0.04f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.26f, ybot > -0.5f ? ybot : 0.0f, yh);
}

// The broken edge of the ring over the dark: slabs of ice going down and back, darker and darker.
void saturn_pit(Profile* p, const Style& S, float yh) {
  const Tone& T = tone(S);
  pf_pt(p, -0.25f, PIT_WATER_Y);
  pf_seg(p, -0.2f, -1.5f, T.cliff2);
  pf_seg(p, -0.04f, -1.4f, T.cliff2);
  pf_seg(p, -0.08f, -0.8f, T.cliff1);
  pf_seg(p, 0.02f, -0.72f, T.cliff1);
  pf_seg(p, 0.0f, -0.14f, T.cliff0);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.02f, -0.25f, yh);
}

void saturn_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.1f, ybot);
  pf_seg(p, 0.1f, 0.1f, S.plat_trim);
  pf_seg(p, 0.05f, 0.62f, S.plat_side);
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.1f, ybot, yh);
}

// --- the wall blocks: great prisms ------------------------------------------------------------------------------------------------

void saturn_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.5f * fminf(r.x1 - r.x0, r.z1 - r.z0);
  const Vec3 c = r.mid + v3(0, S.block_y - 0.03f, 0);
  const bool hexa = kind_of(S) == K_ESAGONO;
  const Part p = part(mb);
  dome(mb, c, R + 0.12f, 0.4f, R + 0.08f, 8, 2, S.wall_dark);
  if (hexa) {                                               // columns with six sides, of different heights, side by side
    static const float AT[4][3] = { { 0.0f, 0.0f, 2.4f }, { 0.62f, 0.1f, 1.7f }, { -0.55f, 0.35f, 1.3f }, { -0.1f, -0.62f, 1.9f } };
    for (int k = 0; k < 4; ++k) {
      const Vec3 b = c + v3(AT[k][0] * R, 0, AT[k][1] * R);
      mb_cylinder(mb, b, 0.42f * R, 0.42f * R, AT[k][2] + 0.3f * hf((int)h, k, 7), 6, (k & 1) ? S.wall : S.wall_band);
    }
    outline(mb, p, 0.045f, S.outline);
    return;
  }
  crystal(mb, c + v3(0, 0.1f, 0), normalize(v3(0.05f, 1.0f, 0.02f)), 2.5f + 0.5f * R, 0.46f * R, 6, S.wall, S.wall_top);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.5f + 0.3f * hs((int)h, k, 7);
    crystal(mb, c + v3(0.55f * R * d_cos(a), 0.05f, 0.55f * R * d_sin(a)), normalize(v3(0.5f * d_cos(a), 1.0f, 0.5f * d_sin(a))), 1.1f + 0.7f * hf((int)h, k, 8),
            0.26f * R, 5, (k & 1) ? S.wall_band : S.wall, S.wall_top);
  }
  outline(mb, p, 0.045f, S.outline);
}

// --- the landscape ------------------------------------------------------------------------------------------------------------------

// Mounds and splinters of ice on the strip the play camera sees and beyond.
void ice_field(const Style& S) {
  const Tone& T = tone(S);
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int gz = -18; gz <= 18; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 4.8f + 1.9f * hs(gx, gz, 801), z = cz + (float)gz * 4.8f + 1.9f * hs(gx, gz, 802), d = out_dist(x, z);
      if (d < 2.4f || hf(gx, gz, 804) > 0.58f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 56.0f || !far_seen(x, z, 4.0f))) continue;
      MeshBuilder* mb = scene_mb(x, z);
      const float s = (strip ? 1.0f : 2.6f) * (0.7f + 0.7f * hf(gx, gz, 803));
      if (hash2(gx, gz, 806) % (strip ? 3u : 9u)) dome(mb, v3(x, -0.05f, z), 1.2f * s, 0.32f * s, 0.95f * s, strip ? 6 : 8, 1, (hash2(gx, gz, 807) & 1u) ? T.far0 : T.far1);
      else crystal(mb, v3(x, -0.1f, z), normalize(v3(0.35f * hs(gx, gz, 808), 1.0f, 0.2f)), 1.5f * s, 0.24f * s, 5, T.far1, T.far0);
    }
}

// The dust of the rings far below, in the dark of the void: long flat bands going from one side of the map to the other, only over
// its cells.
void ring_dust(const Style& S) {
  const Tone& T = tone(S);
  const Level* L = B.L;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PIT) continue;
      const Vec3 c = ccenter(cx, cz);
      const int band = (cz + (cx >> 3)) % 5;
      if (band != 0 && band != 2 && band != 3) continue;
      MeshBuilder* mb = scene_mb(c.x, c.z);
      unlit(mb, true);
      const float w = band == 0 ? 0.26f : (band == 2 ? 0.1f : 0.17f), y = PIT_WATER_Y + 0.05f + 0.01f * (float)band, off = 0.2f * hs(cx, cz, 9);
      quad_f(mb, v3(c.x - 0.5f, y, c.z - w + off), v3(c.x + 0.5f, y, c.z - w + off), v3(c.x + 0.5f, y, c.z + w + off), v3(c.x - 0.5f, y, c.z + w + off), v3(0, 1, 0),
             band == 2 ? T.dust1 : T.dust0);
      if (hf(cx, cz, 611) < 0.3f) {                         // a chip of ice floating on it
        const float s = 0.09f + 0.12f * hf(cx, cz, 612);
        const Vec3 q = c + v3(0.3f * hs(cx, cz, 613), 0, 0.3f * hs(cx, cz, 614));
        quad_f(mb, v3(q.x - s, y + 0.03f, q.z), v3(q.x, y + 0.03f, q.z - s), v3(q.x + s, y + 0.03f, q.z), v3(q.x, y + 0.03f, q.z + s), v3(0, 1, 0), lighten(T.dust1, 0.25f));
      }
      unlit(mb, false);
    }
}

// Saturn itself over the horizon (south: the menus, to the side of the title; north: the end of the map): its disc in belts and its
// rings across it, tilted. `size` its radius; with stars round it.
void planet(const Style& S, bool south, float size, uint32_t dark) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  const float z = south ? st.z + 96.0f : zl.wz0 - 50.0f, xc = south ? st.x - 39.0f : 0.5f * (zl.wx0 + zl.wx1) + 14.0f, yc = 1.5f + 0.85f * size;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  (void)S;
  for (int k = 0; k < 40; ++k) {                           // the stars
    const float x = xc - 80.0f + 160.0f * hf(k, 1, 901), y = 4.0f + 34.0f * hf(k, 2, 901), s = 0.14f + 0.16f * hf(k, 3, 901);
    if (!far_seen(x, z, 2.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    const float zz = z - face.z * 1.2f;
    quad_f(mb, v3(x - s, y, zz), v3(x, y - s, zz), v3(x + s, y, zz), v3(x, y + s, zz), face, 0xE8F0FF);
    unlit(mb, false);
  }
  if (!far_seen(xc, z, size)) return;
  MeshBuilder* mb = scene_mb(xc, z);
  unlit(mb, true);
  static const uint32_t BELT[7] = { 0xC9A25E, 0xE8CE92, 0xD8B470, 0xF2E0B0, 0xDDBB78, 0xE8CE92, 0xC09A5A };
  const int n = 7;
  for (int b = 0; b < n; ++b) {
    const float a0 = -D_HALF_PI + D_PI * (float)b / (float)n, a1 = -D_HALF_PI + D_PI * (float)(b + 1) / (float)n;
    const float y0 = yc + size * d_sin(a0), y1 = yc + size * d_sin(a1), r0 = size * d_cos(a0), r1 = size * d_cos(a1);
    quad_f(mb, v3(xc - r0, y0, z), v3(xc + 0.35f * r0, y0, z), v3(xc + 0.35f * r1, y1, z), v3(xc - r1, y1, z), face, BELT[b]);
    quad_f(mb, v3(xc + 0.35f * r0, y0, z), v3(xc + r0, y0, z), v3(xc + r1, y1, z), v3(xc + 0.35f * r1, y1, z), face, mix(BELT[b], dark, 0.45f));   // its night side
  }
  static const float RING[3][2] = { { 1.35f, 1.62f }, { 1.68f, 2.0f }, { 2.08f, 2.3f } };
  static const uint32_t RC[3] = { 0xCDB890, 0xF0E2C0, 0xB8A27C };
  for (int q = 0; q < 3; ++q)
    for (int k = 0; k < 24; ++k) {
      const float a0 = D_TWO_PI * (float)k / 24.0f, a1 = D_TWO_PI * (float)(k + 1) / 24.0f;
      const bool front = d_sin(0.5f * (a0 + a1)) < 0.0f;       // the near half passes in front of the disc, the far one behind
      const float zz = z - face.z * (front ? 0.6f : -0.6f), tilt = 0.2f;
      auto at = [&](float a, float r) { return v3(xc + size * r * d_cos(a), yc + size * r * (0.24f * d_sin(a) + tilt * d_cos(a) * 0.6f), zz); };
      quad_f(mb, at(a0, RING[q][0]), at(a0, RING[q][1]), at(a1, RING[q][1]), at(a1, RING[q][0]), face, RC[q]);
    }
  unlit(mb, false);
}

// The geysers of Enceladus: tall pale plumes far away.
void geysers(bool south) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  const float z0 = south ? st.z + 60.0f : zl.wz0 - 36.0f, xc = south ? st.x : 0.5f * (zl.wx0 + zl.wx1);
  for (int k = 0; k < 6; ++k) {
    const float x = xc - 44.0f + 17.0f * (float)k + 5.0f * hs(k, 1, 77), z = z0 + 7.0f * hs(k, 2, 77);
    if (!far_seen(x, z, 5.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    const float h = 12.0f + 8.0f * hf(k, 3, 77);
    for (int j = 0; j < 4; ++j) {
      const float u = (float)j / 3.0f;
      mb_ellipsoid(mb, v3(x + 0.6f * hs(k, j, 78), h * (0.15f + 0.8f * u), z), v3(0.5f + 2.2f * u, h * 0.2f, 0.5f + 1.6f * u), 7, 3, mix(0xF4FAFF, 0xA8CCE4, u));
    }
    unlit(mb, false);
  }
}

void anelli_far(const Style& S) { ring_dust(S); ice_field(S); planet(S, true, 6.5f, 0x1A1E34); planet(S, false, 10.0f, 0x1A1E34); }
void encelado_far(const Style& S) { ring_dust(S); ice_field(S); planet(S, true, 4.6f, 0x141A30); planet(S, false, 7.0f, 0x141A30); geysers(true); geysers(false); }
void esagono_far(const Style& S) { ring_dust(S); ice_field(S); }
void cassini_far(const Style& S) { ring_dust(S); ice_field(S); planet(S, true, 7.2f, 0x0E1226); planet(S, false, 12.0f, 0x0E1226); }

// --- the things ------------------------------------------------------------------------------------------------------------------------

// The magnet (target of "abbatti"): a horseshoe of red metal with steel tips upright on a pedestal of ice; the signs: arcs of light
// between its tips.
void magnet_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_cylinder(mb, v3(0, 0, 0), 0.52f, 0.4f, 0.4f, 8, S.target_stone);
    mb_cylinder(mb, v3(0, 0.4f, 0), 0.26f, 0.26f, 0.3f, 7, S.target_band2);
    const int n = 8;
    for (int k = 0; k < n; ++k) {                           // the bend of the horseshoe, then its two legs up
      const float a0 = D_PI + D_PI * (float)k / (float)n, a1 = D_PI + D_PI * (float)(k + 1) / (float)n;
      pipe(mb, v3(0.42f * d_cos(a0), 1.14f + 0.42f * d_sin(a0), 0), v3(0.42f * d_cos(a1), 1.14f + 0.42f * d_sin(a1), 0), 0.17f, 0.17f, 6, S.target_band);
    }
    for (int s = -1; s <= 1; s += 2) {
      pipe(mb, v3(0.42f * (float)s, 1.12f, 0), v3(0.42f * (float)s, 1.7f, 0), 0.17f, 0.17f, 6, S.target_band);
      pipe(mb, v3(0.42f * (float)s, 1.7f, 0), v3(0.42f * (float)s, 2.05f, 0), 0.18f, 0.18f, 6, 0xDCE4EC);
    }
    outline(mb, p, 0.045f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int q = 0; q < 2; ++q) {
    Vec3 a = v3(-0.28f, 1.85f + 0.12f * (float)q, 0.0f);
    for (int k = 1; k <= 4; ++k) {
      const Vec3 b = v3(-0.28f + 0.14f * (float)k, 1.85f + 0.12f * (float)q + ((k & 1) ? 0.13f : -0.05f) * (k < 4 ? 1.0f : 0.0f), (k & 1) ? 0.05f : -0.05f);
      pipe(mb, a, b, 0.035f, 0.035f, 4, col);
      a = b;
    }
  }
  mb_ring(mb, v3(0, 0.42f, 0), 0.42f, 0.5f, 10, col);
  unlit(mb, false);
}

// The sledge (escort): its body two runners turned up in front under a bed of planks, its "wheels" the rollers that hold the rails,
// its load two crates of instruments with a dish.
void sledge(MeshBuilder* mb, const Style& S, int piece) {
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.42f, 0.32f, -0.56f), v3(0.42f, 0.44f, 0.52f), 0.03f, 0xB4703A);
      for (int s = -1; s <= 1; s += 2) {
        mb_bevel_box(mb, v3(0.34f * (float)s - 0.05f, 0.08f, -0.58f), v3(0.34f * (float)s + 0.05f, 0.16f, 0.5f), 0.02f, 0xD8DEE6);
        pipe(mb, v3(0.34f * (float)s, 0.12f, 0.48f), v3(0.34f * (float)s, 0.42f, 0.72f), 0.05f, 0.04f, 5, 0xD8DEE6);
        for (int f = -1; f <= 1; f += 2) pipe(mb, v3(0.34f * (float)s, 0.14f, 0.34f * (float)f), v3(0.3f * (float)s, 0.34f, 0.34f * (float)f), 0.035f, 0.035f, 4, 0x8A96A8);
      }
      outline(mb, p, 0.03f, S.outline);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0.24f, 0.4f, 0.54f), v3(0.05f, 0.05f, 0.03f), 5, 3, 0xFFC861);
      mb_ellipsoid(mb, v3(-0.24f, 0.4f, 0.54f), v3(0.05f, 0.05f, 0.03f), 5, 3, 0xFFC861);
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.06f, 0.15f, 0.15f), 7, 4, 0x3A4250);
      mb_box(mb, v3(-0.065f, -0.03f, -0.12f), v3(0.065f, 0.03f, 0.12f), 0x8A96A8);
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.34f, 0.0f, -0.4f), v3(0.3f, 0.36f, 0.06f), 0.04f, 0xF2F2F4);
      mb_box(mb, v3(-0.35f, 0.14f, -0.41f), v3(0.31f, 0.21f, 0.07f), 0xF07A2A);
      mb_bevel_box(mb, v3(-0.24f, 0.0f, 0.1f), v3(0.28f, 0.26f, 0.42f), 0.03f, 0x5E8CB4);
      mb_cylinder(mb, v3(0.0f, 0.36f, -0.17f), 0.03f, 0.03f, 0.22f, 5, 0x8A96A8);
      mb_cylinder(mb, v3(0.0f, 0.56f, -0.17f), 0.05f, 0.24f, 0.12f, 9, 0xE6ECF2);
      outline(mb, p, 0.025f, S.outline);
      break;
    }
  }
}

// Gates: two panels of clear ice in a golden frame.
void ice_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  g.box(-0.1f, 0.1f, -0.05f, 1.74f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, g.len, -0.02f, 1.6f, 0.08f, S.gate, 0.03f, 0.035f);
  g.box(0.08f, g.len - 0.04f, 0.3f, 0.38f, 0.095f, S.gate_metal, 0.0f, 0.0f);
  g.box(0.08f, g.len - 0.04f, 1.2f, 1.28f, 0.095f, S.gate_metal, 0.0f, 0.0f);
}

}  // namespace

namespace mapstyle {

// The air of Saturn (StyleAir): the sky, no veil, the common colours of what burns, the shadows of the creatures dark (blue-grey
// ground: in the tone of the floor they would come out green), the three colours of the dark at the bottom of the void.
#define SATURNO_AIR(SKY_TOP, SKY_BOT, SEA0, SEA1, SEA2) { SKY_TOP, SKY_BOT, 0, 0, 0, 0, 0, 0, true, 0, 0, 0, 0, SEA0, SEA1, SEA2, 0, 0 }

// The hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece; wall_profile, plat_profile,
// pit_profile, wall_dressing, pit_dressing; after the landscape: gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target; den,
// escort.
#define SATURNO_HOOKS ice_spire, saturn_rock, NULL, NULL, NULL, saturn_deco, saturn_spawn, saturn_piece, saturn_wall, saturn_plat, saturn_pit, NULL, NULL
#define SATURNO_THINGS ice_leaf, NULL, NULL, NULL, NULL, NULL, NULL, magnet_target, NULL, sledge

// The palette rows follow the order of Style (level_look.h).
const Style LOOK_ANELLI = {
  { MUS_ANELLI, 2.4f, N_("MAGNETI %d/%d"), N_("SLITTA"), SATURNO_AIR(0x070A18, 0x2A2F4E, 0x0C1020, 0x141A30, 0x0A0D1A) },
  // Gli Anelli: ice cream and blue-grey, the paths bluer, the lip bright; cliffs of cold blue ice with a band of gold.
  0xC9CDD2, 0xA9C4DA, 0xB6BCC6, 0xA6AEBC, 0x2A2C32, 0x1A1B20, 0xB4BAC6, 0xA6AEBC, 0xE6EAEE, 0.045f, 0.05f,
  0xF4F8FC, 0xB8C6D6,
  0x9FB4CC, 0xDDE8F2, 0x6A7E9A, 0xC9A86A, 0x86A0BE, 0xF0F4F8, 0x26324A, 0.25f,
  0x9CB0C8, 0xCAD8E6, 0x7E92AE, 0.18f,
  0xA8CBE4, 0x7CA6C8, 0xD6ECFA, 0x9CC4E0, 0x26384E,
  0x9CCBE8, 0x5F93BC, 0x1E3850,
  0x9FB4CC, 0xC8D8E8,
  0xA8C4DC, 0xD6E6F2,
  0xC9A86A, 0xE8D49A, 0x5F7FA6,
  0xBFE0F2, 0x3E4C66, 0xE0B24C,
  0x18202E,
  6.0f, 4, false, false, false, 0.08f, 0x8FA2BC, 0x5E5042, false,
  0.0f, 0, 0xC8E0F0, 0xA4C6DE, 0x26384E, 0, 0x5F7FA6, 0xD6E6F2, 0x7E92AE, 0xD0383C, 0x4A5A76,
  SATURNO_HOOKS, anelli_far,
  SATURNO_THINGS,
};

const Style LOOK_ENCELADO = {
  { MUS_ENCELADO, 2.4f, N_("MAGNETI %d/%d"), N_("SLITTA"), SATURNO_AIR(0x05091C, 0x1E3560, 0x0E2744, 0x16385E, 0x0A1C34) },
  // Encelado: snow, a little blue in it, the paths blue ice; the cracks and the cliffs deep blue.
  0xD6E2EC, 0x93BEDC, 0xBCD0E0, 0xA6C0D4, 0x2A2C32, 0x1A1B20, 0xC6D6E4, 0xB6CAdc, 0xF2F8FC, 0.035f, 0.04f,
  0xF4F8FC, 0x9CC4E0,
  0x8CB8DA, 0xEEF6FC, 0x4E80AE, 0x6CA0CC, 0x7AACD2, 0xF8FCFF, 0x1A3452, 0.35f,
  0x9CC2DE, 0xE0EEF8, 0x74A2C6, 0.2f,
  0x8CC4E8, 0x5C9CCB, 0xC2E6FA, 0x80BCE2, 0x1A3452,
  0x7FBFE6, 0x3F7FB2, 0x143250,
  0x9CC2DE, 0xDCECF8,
  0x9CCAE6, 0xE2F2FA,
  0x6CA0CC, 0xC2E6FA, 0x3F7FB2,
  0xB8E2F8, 0x34506E, 0xDCE8F2,
  0x142234,
  6.0f, 4, false, false, false, 0.08f, 0x8CB0CC, 0x54616E, false,
  0.0f, 0, 0xE6F2FA, 0xC2DCEE, 0x2A4A68, 0, 0x3F7FB2, 0xE2F2FA, 0x74A2C6, 0xD0383C, 0x34506E,
  SATURNO_HOOKS, encelado_far,
  SATURNO_THINGS,
};

const Style LOOK_ESAGONO = {
  { MUS_ESAGONO, 2.4f, N_("MAGNETI %d/%d"), N_("SLITTA"), SATURNO_AIR(0x2A3A66, 0xD6B476, 0x3A5080, 0x54709E, 0x2A3A62) },
  // L'Esagono: a floor of gold cloud pressed hard, the paths blue; the walls prisms of blue and gold.
  0xCDB282, 0x8AA4C6, 0xB89E72, 0xA88E64, 0x2A2C32, 0x1A1B20, 0xBCA274, 0xAA9068, 0xEAD8AE, 0.045f, 0.05f,
  0xF4EEE2, 0xC9A86A,
  0x6E88B2, 0xA8C0DE, 0x46587E, 0xD6B060, 0x5A729C, 0xC4D6EC, 0x1C2640, 0.12f,
  0x8AA0C2, 0xB6C8E0, 0x64789C, 0.12f,
  0x8CA8CE, 0x5E7AA6, 0xC2D4EC, 0x86A2CA, 0x1C2640,
  0x7EA2D2, 0x4A6CA0, 0x18264A,
  0x8AA0C2, 0xB6C8E0,
  0x8AA8D0, 0xC4D6EC,
  0xD6B060, 0xF0DCA0, 0x46587E,
  0xBCD2EE, 0x38405A, 0xE0B24C,
  0x1C1A22,
  6.0f, 4, false, false, false, 0.08f, 0x9C8660, 0x54483A, false,
  0.0f, 0, 0xD8C49A, 0xBCA474, 0x4A3E2C, 0, 0x46587E, 0xC4D6EC, 0x64789C, 0xD0383C, 0x38405A,
  SATURNO_HOOKS, esagono_far,
  SATURNO_THINGS,
};

const Style LOOK_CASSINI = {
  { MUS_CASSINI, 2.4f, N_("MAGNETI %d/%d"), N_("SLITTA"), SATURNO_AIR(0x04060F, 0x1C2440, 0x080C18, 0x10162A, 0x060911) },
  // La Divisione di Cassini: dark slate ice (the red marks and the golden Guardian stand out on it), its lip light; the cliffs
  // of the ring behind with bands of gold.
  0x76859C, 0x93A8C2, 0x687790, 0x5C6A84, 0x2A2C32, 0x1A1B20, 0x5A6880, 0x4E5C74, 0xB4C4D8, 0.05f, 0.05f,
  0xF4F8FC, 0x7488A4,
  0x5E7494, 0x9CB2CC, 0x34445E, 0xC09A52, 0x4A5E7E, 0xB8CADE, 0x141C2E, 0.25f,
  0x62789A, 0x8CA2BE, 0x46587A, 0.18f,
  0x7CA0C6, 0x4E74A0, 0xB0CCE6, 0x6E94BC, 0x141C2E,
  0x7FB0D6, 0x44709C, 0x12263E,
  0x62789A, 0x92A8C4,
  0x7894B6, 0xB0C6DE,
  0xC09A52, 0xE8CE8C, 0x34445E,
  0x9CC4E2, 0x2E3A52, 0xE0B24C,
  0x0E1420,
  6.0f, 4, false, false, false, 0.08f, 0x4E5E7A, 0x40382E, false,
  0.0f, 0, 0x92A8C4, 0x7288A6, 0x1C283C, 0, 0x34445E, 0xB0C6DE, 0x46587A, 0xD0383C, 0x2E3A52,
  SATURNO_HOOKS, cassini_far,
  SATURNO_THINGS,
};

#undef SATURNO_AIR
#undef SATURNO_HOOKS
#undef SATURNO_THINGS

}  // namespace mapstyle

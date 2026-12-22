// (0.11) The look of the maps of Jupiter: the styles Le Fasce (the belts: wide islands of compact cloud, cream and ochre, between
// the belts of the void), Le Aurore (the pole: smaller islands of pale ice under the dark sky with the green and blue auroras),
// L'Ovale Bianco (the islands round the white oval storm, grey-blue) and the arena of the Great Red Spot (the ring of islands
// round the eye of the hurricane, over the red void that turns), with their palettes, parameters and hooks (level_look.h), and
// the air of Jupiter (StyleAir: the sky, the three colours of the sea of clouds in stripes at the bottom of the void, the
// auroras, the lee of the gusts on the ground). Registered in worlds/styles.cpp.
//
// What says "Jupiter" from the play camera: islands floating over a sea of clouds in stripes. The void 'O' is a drop: the lip
// of every island is lighter, its side goes down and back under the island in layers that darken (the cliff of compact cloud
// and ice), its shade and the billows of the clouds lie at its foot, the stripes of the sea far below with their puffs, darker
// than the islands (on L'Ovale Bianco the other way round: the storm down there is white, the islands and their lip slate, the
// bridges dark blue: nothing one walks on is as light as the void); over the white storm and in the hurricane the arms of a
// spiral lie on the sea (still: the map's geometry does not move). The walls are banks of high clouds, in rolls; the rocks 'o' are
// boulders of ice (what shelters from the gusts: at least a metre high, on their own cell); the blocks of wall are towers of
// cumulus (on the Aurore spires of ice). The bridges and the paths ',' are ice; the updrafts '^' are vents in the ground with
// their swirl. The targets of "abbatti" are the nests of the jellyfish (a bowl of woven cloud on its stalk, the eggs glowing in
// it); the escort of "scorta" is the probe that goes down into the clouds (its heat shield, on a little carriage that runs on
// the rails); the crates are capsules of supplies with their aerial; the gates are panels of frosted ice between two lightning
// rods. Beyond the border the cloud deck with its billows; far away the towers of cumulus and the belts on the horizon (south,
// where the menus look; north, where the end of the map looks), the auroras of the pole, the white oval storm, the red walls of
// the hurricane.
#include "game/view/level_look.h"
#include "game/view/models.h"       // CART_WHEEL_*, CART_IDOL_Y: where the drawing puts the probe's pieces
#include "engine/audio.h"
#include "engine/lang.h"

namespace mapstyle {
extern const Style LOOK_FASCE, LOOK_AURORE, LOOK_OVALE, LOOK_MACCHIA;
}

namespace {

using namespace mapstyle;

enum { K_FASCE = 0, K_AURORE, K_OVALE, K_MACCHIA };
int kind_of(const Style& S) {
  return &S == &LOOK_AURORE ? K_AURORE : (&S == &LOOK_OVALE ? K_OVALE : (&S == &LOOK_MACCHIA ? K_MACCHIA : K_FASCE));
}

// The colours of a style that Style has no row for: the cliff of the islands going down into the clouds (upper band, middle,
// the shaded underside), the billows of the clouds at its foot, the shade of the island on the clouds down there (unlit), the hole
// of the vents and of the spawn points, the glints of the ice (two, unlit), the metal of the lightning rods and of the probe, the
// light that crackles on them (unlit), the swirl of the sea over the storms (two: 0 none).
struct Tone {
  uint32_t cliff0, cliff1, cliff2, skirt, shade, hole, glint0, glint1, metal, metal_dark, spark, swirl0, swirl1;
};
const Tone TONES[4] = {
  // Le Fasce: ochre and rust layers going down to the cream billows; white and pale blue glints of ice
  { 0xD9BC8E, 0xB98552, 0x84502F, 0xF0DDBC, 0x7A4E34, 0x5A3A26, 0xFFFFFF, 0xD6ECFF, 0x8C96A6, 0x3C4350, 0xA8F0FF, 0, 0 },
  // Le Aurore: the ice going down blue into the dark, the billows bluish; the glints of the auroras, green and blue
  { 0x9AB0C8, 0x5E7A9A, 0x2E4462, 0x4A6688, 0x0A1322, 0x0C1626, 0x8CFFC8, 0x7CD0FF, 0x7E8A9C, 0x30384A, 0x8CFFC8, 0, 0 },
  // L'Ovale Bianco: slate going down dark to the white billows of the storm; over it the white spiral
  { 0x7A889C, 0x56647A, 0x384458, 0xF4F6F8, 0x9AA8BC, 0x2A3442, 0xFFFFFF, 0xD8E8FF, 0x8C96A6, 0x3C4350, 0xA8F0FF, 0xFFFFFF, 0xA4B4C8 },
  // La Grande Macchia Rossa: dark rock going down to maroon, the billows rust; over the void the spiral of the hurricane
  { 0x7A625E, 0x5A3E3C, 0x3A2224, 0xA8462C, 0x300C0A, 0x1E0A0A, 0xFFE2C8, 0xFFB890, 0x8C8690, 0x3A3438, 0xFFD27A, 0xD2622E, 0x6E1E16 },
};
const Tone& tone(const Style& S) { return TONES[kind_of(S)]; }

// The aurora's second colour (the first is StyleAir::aurora): blue.
const uint32_t AURORA_BLUE = 0x4AA8F0;
// Things of the explorers: the white panels, the orange band, the green and amber lights, the gold of the heat shield.
const uint32_t PANEL = 0xF2F2F4, PANEL_SHADE = 0xC9CDD4, HAZARD = 0xF07A2A, LAMP = 0xFFC861, LAMP_GREEN = 0x7CF29A;
const uint32_t SHIELD = 0xB8864A, SHIELD_DARK = 0x7A5634;

// --- helpers --------------------------------------------------------------------------------------

// Knocks the vertices from v0 on out of shape by up to j (the faces stay joined): ice, rough clouds.
void jitter(MeshBuilder* mb, int v0, float j, uint32_t h) {
  for (int i = v0; i < mb->nv; ++i) {
    mb->v[i].x += j * hs((int)h, i, 11);
    mb->v[i].y += 0.6f * j * hs((int)h, i, 12);
    mb->v[i].z += j * hs((int)h, i, 13);
  }
}

// A crystal of ice: a four-sided prism with its point, from b along dir (unit), len long and w thick, its faces in two tones.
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

// Glints (unlit): n little diamonds lying on a surface around "at" (radius r): the ice that catches the light.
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

// A streak of the wind on the ground: three thin pieces along a gentle bow, from "at" towards yaw.
void streak(MeshBuilder* mb, Vec3 at, float len, float yaw, float bow, uint32_t col) {
  const Vec3 f = v3(d_sin(yaw), 0, d_cos(yaw)), sd = v3(f.z, 0, -f.x), up = v3(0, 0.014f, 0);
  Vec3 a = at - f * (0.5f * len) + up;
  for (int k = 0; k < 3; ++k) {
    const float t = (float)(k + 1) / 3.0f;
    const Vec3 b = at - f * (0.5f * len) + f * (len * t) + sd * (bow * 4.0f * t * (1.0f - t)) + up;
    const float w = 0.035f * (1.0f - 0.5f * t);
    quad_f(mb, a - sd * w, a + sd * w, b + sd * (w * 0.7f), b - sd * (w * 0.7f), v3(0, 1, 0), col);
    a = b;
  }
}

// A swirl lying flat at "at" (height y): n arms that turn round its middle, from r0 to r1, in the colour col (unlit).
void swirl(MeshBuilder* mb, Vec3 at, float y, float r0, float r1, int n, float turn, float w, uint32_t col) {
  unlit(mb, true);
  for (int k = 0; k < n; ++k) {
    const float a0 = D_TWO_PI * (float)k / (float)n;
    Vec3 pa = at + v3(r0 * d_cos(a0), y, r0 * d_sin(a0));
    for (int s = 1; s <= 4; ++s) {
      const float t = (float)s / 4.0f, r = r0 + (r1 - r0) * t, a = a0 + turn * t;
      const Vec3 pb = at + v3(r * d_cos(a), y, r * d_sin(a));
      const Vec3 d = pb - pa, sd = normalize(v3(-d.z, 0, d.x)) * (w * (1.0f - 0.6f * t));
      quad_f(mb, pa - sd, pa + sd, pb + sd * 0.8f, pb - sd * 0.8f, v3(0, 1, 0), col);
      pa = pb;
    }
  }
  unlit(mb, false);
}

// --- 'o': the boulders of ice (they shelter from the gusts) ----------------------------------------------------

// A boulder of ice of size s at "at": a faceted lump a little over a metre high, its frosted top lighter, a shard of ice leaning
// on it; outline only when detailed. On the Aurore the glints of the auroras on its top; in the hurricane dark rock with a crest
// of ice.
void ice_boulder(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Tone& T = tone(S);
  const int kd = kind_of(S);
  const Part p = part(mb);
  const float k = 0.92f + 0.18f * hf((int)h, 1, 21), yaw = (float)((h >> 9) % 628u) * 0.01f;
  mb_ellipsoid(mb, v3(0, 0.5f * s * k, 0), v3(0.5f * s, 0.6f * s * k, 0.44f * s), 6, 3, S.rock);
  jitter(mb, p.v0, 0.08f * s, h);
  place(mb, p, at, yaw, 1.0f);
  if (!detailed) return;
  outline(mb, p, 0.035f, S.rock_line);
  const Part q = part(mb);                 // the frosted top, inside the outline
  mb_ellipsoid(mb, v3(0.04f * s, 0.94f * s * k, 0.02f * s), v3(0.3f * s, 0.15f * s, 0.27f * s), 5, 2,
               kd == K_MACCHIA ? 0xE6D8D4 : lighten(S.rock, 0.16f));
  jitter(mb, q.v0, 0.03f * s, h + 3u);
  place(mb, q, at, yaw, 1.0f);
  const float a = (float)(h % 628u) * 0.01f;
  const Vec3 base = at + v3(0.42f * s * d_cos(a), 0.0f, 0.42f * s * d_sin(a));
  crystal(mb, base, normalize(v3(0.5f * d_cos(a), 1.0f, 0.5f * d_sin(a))), 0.62f * s, 0.11f * s, S.rock_dark, lighten(S.rock_dark, 0.18f));
  if (kd == K_AURORE) glints(mb, at + v3(0, 1.02f * s * k, 0), 0.22f * s, 3, h, T.glint0, T.glint1);
}

void giove_rock_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Vec3 at = c + v3(0.08f * hs(cx, cz, 41), 0, 0.08f * hs(cx, cz, 42));
  ice_boulder(mb, S, at, 1.08f + 0.14f * hs(cx, cz, 43), h, true);
  if ((h >> 4) % 3u == 0u) pebble(mb, at + v3(0.5f, 0, 0.38f), 1.1f, S.rock_dark);
}

// --- 't': spires of ice (for the maps made by hand) ---------------------------------------------------------------

void ice_spire(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const float lean = 0.06f * hs((int)h, 1, 2);
  crystal(mb, at + v3(0, -0.05f, 0), normalize(v3(lean, 1.0f, 0.04f)), 2.9f * s, 0.3f * s, S.trunk, S.leaf0);
  if (!detailed) return;
  crystal(mb, at + v3(0.3f * s, -0.05f, 0.12f * s), normalize(v3(0.45f, 1.0f, 0.2f)), 1.6f * s, 0.18f * s, S.leaf1, S.trunk);
  crystal(mb, at + v3(-0.26f * s, -0.05f, 0.1f * s), normalize(v3(-0.4f, 1.0f, 0.25f)), 1.3f * s, 0.16f * s, S.trunk_dark, S.leaf0);
  dome(mb, at + v3(0, -0.02f, 0), 0.55f * s, 0.16f * s, 0.5f * s, 6, 1, S.trunk_dark);
}

// --- '=': a ridge of compact cloud; 'c': a block of ice ----------------------------------------------------------

void giove_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.22f);
  const float ex = (lw.w || lw.e) ? 0.78f : 0.62f, ez = (lw.n || lw.s) ? 0.78f : 0.62f;
  const Part p = part(mb);
  dome(mb, c + v3(0, -0.04f, 0), ex, LOW_H + 0.05f, ez, 9, 2, S.low);
  dome(mb, c + v3(0.12f * hs(cx, cz, 3), LOW_H * 0.45f, 0.1f * hs(cx, cz, 4)), 0.4f, 0.22f, 0.36f, 6, 1, S.low_top);
  jitter(mb, p.v0, 0.03f, h);
  outline(mb, p, 0.03f, S.outline);
}

void giove_block(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.08f * hs(cx, cz, 61);
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.09f, S.block);
  jitter(mb, p.v0, 0.02f, h);
  outline(mb, p, 0.035f, S.outline);
  place(mb, p, c, yaw, 1.0f);
  box5(mb, c + v3(-0.36f, CRATE_H - 0.02f, -0.36f), c + v3(0.36f, CRATE_H + 0.015f, 0.36f), S.block_top);
  glints(mb, c + v3(0, CRATE_H + 0.01f, 0), 0.3f, 2, h, tone(S).glint0, tone(S).glint1);
}

// --- the ground: decorations, the vents of the updrafts, where the monsters come out --------------------------------

void giove_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const Tone& T = tone(S);
  const uint32_t v = h % 8u;
  const float yaw = (float)(h % 31u) * 0.2f;
  if (ccell == C_PATH) {                   // the ice of the bridges and of the paths: its cracks and glints
    if (v < 3) streak(mb, at, 0.8f, yaw, 0.08f, lighten(S.path, -0.2f));
    else if (v < 5) glints(mb, at, 0.4f, 3, h, T.glint0, T.glint1);
    return;
  }
  if (v < 2) {                             // a tuft of cloud on the ground
    dome(mb, at, 0.26f + 0.08f * hf((int)h, 2, 3), 0.12f, 0.22f, 6, 1, lighten(S.floor, 0.07f));
    dome(mb, at + v3(0.2f, 0, 0.1f), 0.15f, 0.08f, 0.13f, 5, 1, lighten(S.floor, 0.04f));
  } else if (v < 4) {                      // the streaks the wind leaves on the compact cloud
    streak(mb, at, 1.0f, yaw, 0.12f, lighten(S.floor, -0.08f));
  } else if (v == 4) {
    glints(mb, at, 0.45f, 3, h, T.glint0, T.glint1);
  } else if (v == 5) {                     // bits of ice
    pebble(mb, at, 0.9f, S.rock_dark);
    pebble(mb, at + v3(0.2f, 0, 0.12f), 0.6f, S.rock);
  }
}

// Where the monsters come out: a hole in the cloud turning in a swirl, the puffs round its lip.
void giove_spawn(MeshBuilder* mb, const Style& S, Vec3 c) {
  const Tone& T = tone(S);
  const uint32_t h = hash2((int)(c.x * 4.0f), (int)(c.z * 4.0f), 77);
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.028f, 0), 0.42f, 9, T.hole);
  unlit(mb, false);
  swirl(mb, c, 0.032f, 0.08f, 0.4f, 3, 2.2f, 0.05f, lighten(T.hole, 0.35f));
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + hf((int)h, k, 4);
    dome(mb, c + v3(0.52f * d_cos(a), 0, 0.52f * d_sin(a)), 0.2f, 0.1f, 0.17f, 5, 1, lighten(S.floor, 0.08f));
  }
}

// The vent of an updraft: a ring of ice round a dark hole where the air rises, the swirl in it (the wisps that rise and the arc
// of the flight are the common drawing's). One on every cell of the updraft.
void vent(MeshBuilder* mb, const Style& S, Vec3 c) {
  const Tone& T = tone(S);
  mb_ring(mb, c + v3(0, 0.022f, 0), 0.34f, 0.47f, 10, lighten(S.path, 0.05f));
  unlit(mb, true);
  mb_disc(mb, c + v3(0, 0.024f, 0), 0.34f, 10, T.hole);
  unlit(mb, false);
  swirl(mb, c, 0.028f, 0.05f, 0.3f, 3, 2.6f, 0.045f, lighten(S.path, 0.1f));
}

// --- the edges: cloud banks, the cliffs of the islands into the void -------------------------------------------------

// A bank of high clouds: rolls one over the other, the shaded underside of each lighter on top; standing over the void it goes
// down into the clouds.
void giove_wall(Profile* p, const Style& S, float ybot, float yh) {
  if (ybot < -0.5f) {
    pf_pt(p, 0.5f, ybot);
    pf_seg(p, 0.12f, -1.4f, tone(S).cliff2);
    pf_seg(p, 0.3f, 0.0f, S.wall_dark);
  } else {
    pf_pt(p, 0.3f, ybot);
    pf_seg(p, 0.3f, 0.0f, S.wall_dark);
  }
  pf_seg(p, 0.34f, 0.22f, S.wall_dark);
  pf_seg(p, 0.2f, 0.46f, S.wall_band2);
  pf_seg(p, 0.32f, 0.8f, S.wall);
  pf_seg(p, 0.16f, 1.02f, S.wall_band);
  pf_seg(p, 0.2f, 1.32f, S.wall_trim);
  pf_seg(p, 0.06f, 1.54f, S.wall_top);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.34f, ybot > -0.5f ? ybot : 0.0f, yh);
}

// A ledge of ice (the platforms of the maps made by hand).
void giove_plat(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.12f, ybot);
  pf_seg(p, 0.12f, 0.08f, S.plat_trim);
  pf_seg(p, 0.06f, 0.62f, S.plat_side);
  pf_seg(p, 0.03f, 0.7f, lighten(S.plat_side, 0.08f));
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.12f, ybot, yh);
}

// The edge of an island over the void of the clouds: the lip (lighter), the side going down and back under the island in
// layers that darken (the shade under it), its shade on the clouds at its foot (the billows of pit_dressing lap it).
void giove_pit(Profile* p, const Style& S, float yh) {
  const Tone& T = tone(S);
  pf_pt(p, 1.05f, PIT_WATER_Y + 0.03f);
  pf_seg(p, 0.3f, PIT_WATER_Y + 0.03f, T.shade, true);
  pf_seg(p, -0.1f, -1.8f, T.cliff2);
  pf_seg(p, -0.2f, -1.2f, T.cliff1);
  pf_seg(p, -0.1f, -0.6f, T.cliff0);
  pf_seg(p, 0.0f, -0.16f, S.bank);
  pf_seg(p, 0.0f, yh, S.pave);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// Along the faces of the banks that look at the map: billows of cloud against them, a little out of the profile.
void giove_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  const Vec3 mid = (p0 + p1) * 0.5f;
  if (outside_kind(key_world(mid.x + n.x * 0.6f, mid.z + n.z * 0.6f))) return;   // the side towards the cloud deck
  const bool along_x = fabsf(u.x) > 0.5f;
  for (float t = 0.9f; t < len - 0.4f; t += 2.7f) {
    const Vec3 c = p0 + u * t + n * 0.24f;
    const uint32_t h = hash2((int)(c.x * 3.0f), (int)(c.z * 3.0f), 151);
    if ((h & 3u) == 0u) continue;
    const float r = 0.36f + 0.16f * hf((int)h, 1, 2), y = 0.45f + 0.6f * hf((int)h, 2, 3);
    const Part p = part(mb);
    mb_ellipsoid(mb, c + v3(0, y, 0), along_x ? v3(r * 1.35f, r * 0.8f, r * 0.7f) : v3(r * 0.7f, r * 0.8f, r * 1.35f), 5, 3,
                 (h & 4u) ? S.wall : S.wall_trim);
    jitter(mb, p.v0, 0.04f, h);
  }
}

// Along the edges of the void: the billows of the sea of clouds at the foot of the cliffs.
void giove_pit_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  const Tone& T = tone(S);
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.4f) return;
  const Vec3 u = d * (1.0f / len);
  for (float t = 0.35f + 0.5f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.2f; t += 1.5f) {
    const uint32_t h = hash2((int)((p0.x + u.x * t) * 5.0f), (int)((p0.z + u.z * t) * 5.0f), 153);
    if (h % 5u == 0u) continue;
    const Vec3 c = p0 + u * t + n * (0.6f + 0.35f * hf((int)h, 1, 2));
    const float r = 0.42f + 0.3f * hf((int)h, 2, 3);
    dome(mb, v3(c.x, PIT_WATER_Y + 0.02f, c.z), r, 0.24f + 0.16f * hf((int)h, 3, 4), r * 0.85f, 8, 1,
         (h & 1u) ? T.skirt : lighten(T.skirt, -0.07f));
  }
}

// --- the wall blocks: towers of cumulus, spires of ice ---------------------------------------------------------------

// A tower of cumulus on a block of wall: rolls of cloud one on the other, each narrower, the head round, puffs at the sides.
void cumulus(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float hx = 0.5f * (r.x1 - r.x0) + 0.1f, hz = 0.5f * (r.z1 - r.z0) + 0.1f;
  const float H = 0.6f + 0.25f * r.shortest;
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.55f, 0), v3(hx + 0.12f, 0.75f, hz + 0.12f), 7, 3, S.wall_dark);
  mb_ellipsoid(mb, v3(0.1f * hx, 1.35f + 0.3f * H, -0.05f * hz), v3(hx * 0.88f, 0.8f, hz * 0.88f), 7, 3, S.wall);
  mb_ellipsoid(mb, v3(-0.08f * hx, 2.2f + 0.6f * H, 0.05f * hz), v3(hx * 0.66f, 0.7f, hz * 0.66f), 6, 3, S.wall_top);
  jitter(mb, p.v0, 0.05f, h);
  outline(mb, p, 0.05f, S.outline);
  for (int k = 0; k < 2; ++k) {             // puffs at its sides, inside the outline
    const float a = D_PI * (float)k + hf((int)h, k, 6);
    mb_ellipsoid(mb, v3(hx * 0.8f * d_cos(a), 1.0f + 0.6f * (float)k, hz * 0.8f * d_sin(a)), v3(0.5f, 0.42f, 0.5f), 5, 3, S.wall_trim);
  }
  place(mb, p, r.mid + v3(0, S.block_y - 0.04f, 0), 0.0f, 1.0f);
}

// A cluster of spires of ice (the Aurore): tall crystals leaning out of a mound of ice, the glints of the auroras on them.
void ice_spires(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  const uint32_t h = hash2(r.bx, r.bz, 5);
  const float R = 0.5f * fminf(r.x1 - r.x0, r.z1 - r.z0);
  const Vec3 c = r.mid + v3(0, S.block_y - 0.03f, 0);
  const Part p = part(mb);
  dome(mb, c, R + 0.1f, 0.5f, R + 0.05f, 8, 2, S.wall_dark);
  outline(mb, p, 0.04f, S.outline);
  crystal(mb, c + v3(0, 0.2f, 0), normalize(v3(0.05f, 1.0f, 0.03f)), 2.6f + 0.5f * R, 0.42f * R, S.wall, S.wall_top);
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.5f + 0.3f * hs((int)h, k, 7);
    crystal(mb, c + v3(0.55f * R * d_cos(a), 0.1f, 0.55f * R * d_sin(a)), normalize(v3(0.45f * d_cos(a), 1.0f, 0.45f * d_sin(a))),
            1.2f + 0.6f * hf((int)h, k, 8), 0.24f * R, (k & 1) ? S.wall_band : S.wall_trim, S.wall_top);
  }
  glints(mb, c + v3(0, 0.52f, 0), 0.6f * R, 4, h, tone(S).glint0, tone(S).glint1);
}

void giove_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (kind_of(S) == K_AURORE) ice_spires(mb, S, r);
  else cumulus(mb, S, r);
}

// --- the landscape ---------------------------------------------------------------------------------------------------

// The vents of the updrafts on their cells (the ground decorations do not reach every cell).
void draft_vents(const Style& S) {
  const Level* L = B.L;
  for (int k = 0; k < L->ndrafts; ++k)
    for (int c = 0; c < L->drafts[k].ncells; ++c) {
      const Vec3 at = ccenter(L->drafts[k].cell[c][0], L->drafts[k].cell[c][1]);
      vent(scene_mb(at.x, at.z), S, at);
    }
}

// The cloud deck around the map: low billows on the strip the play camera sees (few and cheap: they are part of the map's
// geometry), towers of cumulus far away where the menus and the end of the map look.
void cloud_deck(const Style& S, uint32_t c0, uint32_t c1, uint32_t tower, uint32_t tower_top) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int gz = -20; gz <= 20; ++gz)
    for (int gx = -13; gx <= 13; ++gx) {
      const float x = cx + (float)gx * 4.4f + 1.8f * hs(gx, gz, 801), z = cz + (float)gz * 4.4f + 1.8f * hs(gx, gz, 802);
      const float d = out_dist(x, z);
      if (d < 2.4f || hf(gx, gz, 804) > 0.62f) continue;
      const bool strip = in_ring(x, z, 0.0f);
      if (!strip && (d > 60.0f || !far_seen(x, z, 4.0f))) continue;
      const float r = (strip ? 1.3f : 3.0f) * (0.8f + 0.6f * hf(gx, gz, 803));
      dome(scene_mb(x, z), v3(x, -0.05f, z), r, (strip ? 0.45f : 1.2f) * (0.7f + 0.6f * hf(gx, gz, 805)), r * 0.8f, strip ? 7 : 9, strip ? 1 : 2,
           (hash2(gx, gz, 806) & 1u) ? c0 : c1);
    }
  for (int k = 0; k < 14; ++k) {             // the towers of cumulus, far away
    const float side = (k & 1) ? 1.0f : -1.0f;
    const float x = cx - 60.0f + 9.0f * (float)k + 5.0f * hs(k, 1, 541);
    const float z = side > 0.0f ? cz + hz + 26.0f + 18.0f * hf(k, 2, 541) : cz - hz - 22.0f - 14.0f * hf(k, 2, 541);
    if (!far_seen(x, z, 6.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    const float s = 2.6f + 1.6f * hf(k, 3, 541);
    mb_ellipsoid(mb, v3(x, 0.8f * s, z), v3(1.6f * s, 1.0f * s, 1.3f * s), 8, 3, tower);
    mb_ellipsoid(mb, v3(x + 0.3f * s, 2.2f * s, z), v3(1.1f * s, 0.9f * s, 1.0f * s), 8, 3, tower);
    mb_ellipsoid(mb, v3(x - 0.2f * s, 3.3f * s, z + 0.1f * s), v3(0.75f * s, 0.7f * s, 0.7f * s), 7, 3, tower_top);
  }
}

// Bands of the belts on the horizon (seen from the menus to the south, from the end of the map to the north): long strips of
// colour one over the other, unlit, behind the cloud deck; with `sun` the small white sun of Jupiter over them.
void horizon(const Style& S, bool south, const uint32_t* band, int nband, bool sun) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  const float z = south ? st.z + 100.0f : zl.wz0 - 52.0f, cxm = south ? st.x : 0.5f * (zl.wx0 + zl.wx1);
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  for (int k = -4; k < 4; ++k) {
    const float x0 = cxm + 24.0f * (float)k, x1 = x0 + 24.0f;
    if (!far_seen(0.5f * (x0 + x1), z, 14.0f)) continue;
    MeshBuilder* mb = scene_mb(0.5f * (x0 + x1), z);
    unlit(mb, true);
    for (int b = 0; b < nband; ++b) {         // each band waves a little along x
      const float y0 = -2.0f + 2.6f * (float)b, y1 = y0 + 2.6f;
      for (int i = 0; i < 4; ++i) {
        const float xa = x0 + 6.0f * (float)i, xb = xa + 6.0f;
        const float wa = 0.6f * hs(k * 4 + i, b, 571), wb = 0.6f * hs(k * 4 + i + 1, b, 571);
        quad_f(mb, v3(xa, y0 + (b ? wa : 0.0f), z), v3(xb, y0 + (b ? wb : 0.0f), z), v3(xb, y1 + wb, z), v3(xa, y1 + wa, z), face, band[b]);
      }
    }
    unlit(mb, false);
  }
  if (!sun || !far_seen(cxm + 20.0f, z, 4.0f)) return;
  MeshBuilder* mb = scene_mb(cxm + 20.0f, z);
  unlit(mb, true);
  Vec3 pts[14];
  pts[0] = v3(cxm + 20.0f, 2.6f * (float)nband + 3.0f, z - face.z * 0.2f);
  for (int k = 0; k < 13; ++k) {
    const float a = D_TWO_PI * (float)k / 12.0f;
    pts[k + 1] = pts[0] + v3(0.9f * d_cos(a), 0.9f * d_sin(a), 0.0f);
  }
  fan_f(mb, pts, 14, face, 0xFFFDF2);
  unlit(mb, false);
}

// The curtains of the auroras (Le Aurore): tall ribbons of light that wave, green at the bottom and blue at the top, unlit,
// in the sky to the south (the menus) and to the north (the end of the map), and a few low over the cloud deck at the sides.
void auroras(const Style& S, bool south) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  const float z = south ? st.z + 90.0f : zl.wz0 - 46.0f, cxm = south ? st.x : 0.5f * (zl.wx0 + zl.wx1);
  const uint32_t green = S.info.air.aurora ? S.info.air.aurora : 0x5CF0A0;
  const Vec3 face = v3(0, 0, south ? -1.0f : 1.0f);
  for (int c = 0; c < 4; ++c) {
    const float xc = cxm - 42.0f + 26.0f * (float)c + 8.0f * hs(c, 1, 77), zc = z + 6.0f * hs(c, 2, 77);
    if (!far_seen(xc, zc, 16.0f)) continue;
    MeshBuilder* mb = scene_mb(xc, zc);
    unlit(mb, true);
    const float y0 = 4.0f + 3.0f * hf(c, 3, 77), hh = 9.0f + 5.0f * hf(c, 4, 77);
    for (int i = 0; i < 8; ++i) {
      const float xa = xc - 12.0f + 3.0f * (float)i, xb = xa + 3.0f;
      const float wa = 2.2f * d_sin(0.7f * (float)i + (float)c), wb = 2.2f * d_sin(0.7f * (float)(i + 1) + (float)c);
      const float za = zc + wa, zb = zc + wb;
      quad_f(mb, v3(xa, y0, za), v3(xb, y0, zb), v3(xb, y0 + 0.45f * hh, zb), v3(xa, y0 + 0.45f * hh, za), face, (i & 1) ? green : lighten(green, -0.12f));
      quad_f(mb, v3(xa, y0 + 0.45f * hh, za), v3(xb, y0 + 0.45f * hh, zb), v3(xb, y0 + hh, zb), v3(xa, y0 + hh, za), face,
             (i & 1) ? AURORA_BLUE : lighten(AURORA_BLUE, -0.15f));
    }
    unlit(mb, false);
  }
}

// The spiral of a storm over the sea of clouds (L'Ovale Bianco: the white oval; the arena: the hurricane): arms that turn round
// the middle of the void of every zone, lying a hair over the sea, only over the cells of the void. c: the middle of the storm.
void storm_spiral(const Style& S, Vec3 c, float rmax, int arms, float turn) {
  const Tone& T = tone(S);
  const Level* L = B.L;
  for (int k = 0; k < arms; ++k) {
    const float a0 = D_TWO_PI * (float)k / (float)arms;
    for (int s = 0; s < 14; ++s) {
      const float t0 = (float)s / 14.0f, t1 = (float)(s + 1) / 14.0f;
      const float r0 = 0.6f + rmax * t0, r1 = 0.6f + rmax * t1, aa = a0 + turn * t0, ab = a0 + turn * t1;
      const Vec3 pa = c + v3(r0 * d_cos(aa), 0, r0 * d_sin(aa)), pb = c + v3(r1 * d_cos(ab), 0, r1 * d_sin(ab));
      const Vec3 m = (pa + pb) * 0.5f;
      int cx, cz;
      if (!level_cell(L, m.x, m.z, &cx, &cz) || L->cell[cz][cx] != C_PIT) continue;
      const Vec3 d = pb - pa, sd = normalize(v3(-d.z, 0, d.x)) * (0.32f + 0.5f * t0);
      const float y = PIT_WATER_Y + 0.025f;
      MeshBuilder* mb = scene_mb(m.x, m.z);
      unlit(mb, true);
      quad_f(mb, v3(pa.x, y, pa.z) - sd, v3(pa.x, y, pa.z) + sd, v3(pb.x, y, pb.z) + sd, v3(pb.x, y, pb.z) - sd, v3(0, 1, 0), (s & 1) ? T.swirl0 : T.swirl1);
      unlit(mb, false);
    }
  }
}

// The billows of the sea of clouds all over the floor of the void: low puffs here and there (one cell in `p`), a little lighter
// than the stripe they lie on (the colour of the ground under them), so that what is down there reads as clouds.
void sea_billows(float p, float lift) {
  const Level* L = B.L;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) {
      if (L->cell[cz][cx] != C_PIT || hf(cx, cz, 611) > p) continue;
      const Vec3 c = ccenter(cx, cz) + v3(0.3f * hs(cx, cz, 612), 0, 0.3f * hs(cx, cz, 613));
      const float r = 0.45f + 0.35f * hf(cx, cz, 614);
      dome(scene_mb(c.x, c.z), v3(c.x, PIT_WATER_Y - 0.02f, c.z), r, 0.16f + 0.16f * hf(cx, cz, 615), r * 0.8f, 8, 1,
           lighten(B.krgb[key_world(c.x, c.z)], lift));
    }
}

// The light of the auroras on the sea of clouds (Le Aurore): long ribbons that wave from west to east, green and blue (unlit,
// soft: half the colour of the sea under them), lying on the clouds down in the void, only over its cells.
void aurora_ribbons(const Style& S) {
  const Level* L = B.L;
  const uint32_t sea = S.info.air.sea0 ? S.info.air.sea0 : 0x22385A;
  const uint32_t green = mix(S.info.air.aurora ? S.info.air.aurora : 0x5CF0A0, sea, 0.4f), blue = mix(AURORA_BLUE, sea, 0.4f);
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  for (int k = 0; k < 10; ++k) {
    const float z0 = cz - hz + 3.0f + 6.6f * (float)k + 2.0f * hs(k, 1, 621);
    for (int s = 0; s < 2 * (int)hx; ++s) {
      const float xa = cx - hx + (float)s, xb = xa + 1.0f;
      const float za = z0 + 1.6f * d_sin(0.35f * xa + (float)k), zb = z0 + 1.6f * d_sin(0.35f * xb + (float)k);
      int mx, mz;
      if (!level_cell(L, 0.5f * (xa + xb), 0.5f * (za + zb), &mx, &mz) || L->cell[mz][mx] != C_PIT) continue;
      MeshBuilder* mb = scene_mb(0.5f * (xa + xb), 0.5f * (za + zb));
      const float y = PIT_WATER_Y + 0.05f, w = 0.3f + 0.1f * d_sin(0.5f * xa + 2.0f * (float)k);
      unlit(mb, true);
      quad_f(mb, v3(xa, y, za - w), v3(xb, y, zb - w), v3(xb, y, zb + w), v3(xa, y, za + w), v3(0, 1, 0), (k & 1) ? blue : green);
      unlit(mb, false);
    }
  }
}

// The middle of the void of zone z (the average of its cells), how far its cells reach from it; false if it has none.
bool void_middle(int z, Vec3* c, float* reach) {
  const Level* L = B.L;
  float sx = 0.0f, sz = 0.0f;
  int n = 0;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx)
      if (L->zone[cz][cx] == z && L->cell[cz][cx] == C_PIT) {
        const Vec3 p = ccenter(cx, cz);
        sx += p.x;
        sz += p.z;
        n++;
      }
  if (n == 0) return false;
  *c = v3(sx / (float)n, 0.0f, sz / (float)n);
  *reach = 0.0f;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx)
      if (L->zone[cz][cx] == z && L->cell[cz][cx] == C_PIT) *reach = fmaxf(*reach, length(ccenter(cx, cz) - *c));
  return true;
}

void fasce_far(const Style& S) {
  draft_vents(S);
  sea_billows(0.3f, 0.1f);
  cloud_deck(S, 0xEEDDBE, 0xE2C9A2, 0xF2E4CC, 0xFFF6E6);
  static const uint32_t BANDS[5] = { 0xC98A55, 0xE8CFA4, 0xB06A3C, 0xF2E0C0, 0xD9A86A };
  horizon(S, true, BANDS, 5, true);
  horizon(S, false, BANDS, 5, false);
}

void aurore_far(const Style& S) {
  draft_vents(S);
  sea_billows(0.18f, 0.08f);
  aurora_ribbons(S);
  cloud_deck(S, 0x8296B0, 0x6E84A2, 0x9CB0C8, 0xC0D0E2);
  static const uint32_t BANDS[3] = { 0x22344E, 0x2C4462, 0x1A2A40 };
  horizon(S, true, BANDS, 3, false);
  horizon(S, false, BANDS, 3, false);
  auroras(S, true);
  auroras(S, false);
}

void ovale_far(const Style& S) {
  draft_vents(S);
  sea_billows(0.25f, 0.06f);
  cloud_deck(S, 0xC4CEDA, 0xB2BECC, 0xE4EAF0, 0xF8FAFC);
  for (int z = 0; z < B.L->nzones; ++z) {
    Vec3 c;
    float reach;
    if (void_middle(z, &c, &reach)) storm_spiral(S, c, reach, 3, 3.4f);
  }
  static const uint32_t BANDS[4] = { 0x9AAEC6, 0xE6ECF2, 0xB8C6D6, 0xF6F8FA };
  horizon(S, true, BANDS, 4, true);
  horizon(S, false, BANDS, 4, false);
}

void macchia_far(const Style& S) {
  sea_billows(0.25f, 0.08f);
  cloud_deck(S, 0x9A3A22, 0x7E2C1C, 0xB84A2A, 0xD8743E);
  if (B.L->boss != BOSS_NONE) storm_spiral(S, B.L->boss_pos, 13.0f, 4, 3.0f);
  static const uint32_t BANDS[5] = { 0x5A1A14, 0x9A3420, 0xC8542C, 0x7A2418, 0xE07A3A };
  horizon(S, true, BANDS, 5, false);
  horizon(S, false, BANDS, 5, false);
}

// --- gates: panels of frosted ice between two lightning rods ----------------------------------------------------------

void ice_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  g.box(-0.1f, 0.1f, -0.05f, 1.72f, 0.12f, S.gate_dark, 0.03f, 0.035f);           // the frame of storm metal
  g.box(0.05f, len, -0.02f, 1.6f, 0.08f, S.gate, 0.02f, 0.035f);                 // the panel of ice
  for (float s = 0.35f; s < len - 0.2f; s += 0.55f) g.box(s, s + 0.05f, 0.1f, 1.5f, 0.09f, S.gate_metal, 0.0f, 0.0f);   // its ribs
  g.box(0.08f, len - 0.04f, 0.72f, 0.8f, 0.095f, S.gate_metal, 0.0f, 0.0f);
  g.box(len - 0.05f, len, -0.02f, 1.62f, 0.1f, S.gate_dark, 0.0f, 0.0f);
}

void lightning_rod(MeshBuilder* mb, const Style& S, Vec3 base) {
  const Tone& T = tone(S);
  const Part p = part(mb);
  box5(mb, v3(-0.34f, -0.02f, -0.34f), v3(0.34f, 0.3f, 0.34f), S.rock);                        // a foot of ice
  pipe(mb, v3(0, 0.28f, 0), v3(0, 2.15f, 0), 0.13f, 0.09f, 6, T.metal_dark);                  // the pole
  outline(mb, p, 0.035f, S.outline);
  place(mb, p, base, 0.0f, 1.0f);
  for (int k = 0; k < 2; ++k)                                                                     // the copper coil
    pipe(mb, base + v3(0, 0.78f + 0.42f * (float)k, 0), base + v3(0, 1.0f + 0.42f * (float)k, 0), 0.165f, 0.165f, 6, 0xC8783A);
  pipe(mb, base + v3(0, 2.12f, 0), base + v3(0, 2.55f, 0), 0.035f, 0.005f, 4, T.metal);       // the rod
  unlit(mb, true);
  mb_ellipsoid(mb, base + v3(0, 2.18f, 0), v3(0.13f, 0.13f, 0.13f), 5, 3, T.spark);           // the light that crackles
  unlit(mb, false);
}

// --- moving objects ------------------------------------------------------------------------------------------------

// '*': a low puff of cloud (it hides whoever is in it).
void cloud_bush(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.34f, 0), v3(0.5f, 0.34f, 0.46f), 7, 3, S.bush0);
  mb_ellipsoid(mb, v3(0.24f, 0.46f, 0.16f), v3(0.28f, 0.24f, 0.26f), 5, 3, S.bush1);
  mb_ellipsoid(mb, v3(-0.22f, 0.44f, -0.12f), v3(0.27f, 0.25f, 0.26f), 5, 3, S.bush1);
  outline(mb, p, 0.035f, S.bush_line);
}

// '"': wisps of cloud standing tall (they hide everyone).
void cloud_wisps(MeshBuilder* mb, const Style& S) {
  const Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.16f, 0.46f, 7, 1, S.bush1);
  outline(mb, p, 0.03f, S.bush_line);
  for (int k = 0; k < 5; ++k) {
    const float a = 2.4f * (float)k + 0.3f, rr = 0.1f + 0.22f * hf(k, 7, 2);
    const float hgt = 0.8f + 0.4f * hf(k, 7, 3);
    for (int j = 0; j < 3; ++j)
      mb_ellipsoid(mb, v3(rr * d_cos(a), hgt * (0.25f + 0.33f * (float)j), rr * d_sin(a)), v3(0.13f - 0.025f * (float)j, 0.16f, 0.13f - 0.025f * (float)j),
                   5, 2, (j & 1) ? S.bush0 : S.bush1);
  }
}

// 'x', 'X': a capsule of supplies dropped from orbit: a white box with rounded edges, its orange band (green with the
// talisman), frost on its top, the aerial with its light.
void supply(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.36f, 0.0f, -0.32f), v3(0.36f, 0.76f, 0.32f), 0.09f, PANEL);
  mb_box(mb, v3(-0.37f, 0.3f, -0.33f), v3(0.37f, 0.44f, 0.33f), tal ? mark : HAZARD);
  outline(mb, p, 0.035f, S.outline);
  box5(mb, v3(-0.28f, 0.75f, -0.24f), v3(0.28f, 0.79f, 0.24f), kind_of(S) == K_MACCHIA ? 0xE6D8D4 : S.rock);   // the frost
  pipe(mb, v3(0.22f, 0.78f, 0.18f), v3(0.22f, 1.1f, 0.18f), 0.015f, 0.01f, 4, PANEL_SHADE);
  unlit(mb, true);
  mb_ellipsoid(mb, v3(0.22f, 1.12f, 0.18f), v3(0.04f, 0.04f, 0.04f), 5, 3, tal ? mark : LAMP);
  if (tal) mb_ellipsoid(mb, v3(0, 0.37f, 0.335f), v3(0.07f, 0.07f, 0.02f), 5, 3, mark);
  unlit(mb, false);
}

// 'T': a vent that throws up (the trampoline): a ring of ice round a swirl, a lip of metal.
void vent_pad(MeshBuilder* mb, const Style& S) {
  const Tone& T = tone(S);
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), 0.48f, 0.44f, 0.1f, 10, S.tramp_body);
  outline(mb, p, 0.03f, S.outline);
  mb_cylinder(mb, v3(0, 0.1f, 0), 0.4f, 0.4f, 0.03f, 10, S.tramp_skin);
  swirl(mb, v3(0, 0, 0), 0.135f, 0.05f, 0.36f, 3, 2.4f, 0.05f, T.spark);
}

// The nest of the jellyfish (target of "abbatti"): a mound of woven cloud, the stalk wrapped in bands, the bowl at its top with
// the eggs in it and the threads hanging over its rim. The signs that pulse are the hearts of the eggs and the ring of the rim
// (unlit, in TARGET_GLOW).
const float NEST_TOP = 2.2f;
void nest_target(MeshBuilder* mb, const Style& S, int d) {
  if (d == DM_TARGET) {
    const Part p = part(mb);
    dome(mb, v3(0, -0.02f, 0), 0.62f, 0.46f, 0.6f, 8, 2, S.target_stone);
    mb_cylinder(mb, v3(0, 0.3f, 0), 0.26f, 0.2f, 1.0f, 7, S.target_stone);
    for (int k = 0; k < 3; ++k) mb_cylinder(mb, v3(0, 0.45f + 0.3f * (float)k, 0), 0.27f, 0.25f, 0.1f, 7, S.target_band);
    mb_cylinder(mb, v3(0, 1.28f, 0), 0.24f, 0.72f, 0.5f, 10, S.target_band2);                // the bowl
    mb_cylinder(mb, v3(0, 1.74f, 0), 0.72f, 0.76f, 0.07f, 10, S.target_band);
    for (int k = 0; k < 3; ++k) {                                                          // the eggs
      const float a = D_TWO_PI * (float)k / 3.0f + 0.4f;
      mb_ellipsoid(mb, v3(0.3f * d_cos(a), 1.86f, 0.3f * d_sin(a)), v3(0.22f, 0.27f, 0.22f), 7, 4, 0xEADCFA);
    }
    mb_ellipsoid(mb, v3(0, NEST_TOP - 0.18f, 0), v3(0.2f, 0.25f, 0.2f), 7, 4, 0xF4ECFF);
    outline(mb, p, 0.045f, TARGET_INK);
    for (int k = 0; k < 6; ++k) {                                                          // the threads over the rim
      const float a = D_TWO_PI * (float)k / 6.0f + 0.2f;
      const Vec3 top = v3(0.74f * d_cos(a), 1.78f, 0.74f * d_sin(a)), low = v3(0.82f * d_cos(a), 1.1f + 0.2f * (float)(k & 1), 0.82f * d_sin(a));
      pipe(mb, top, low, 0.035f, 0.015f, 3, S.target_band2);
    }
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.4f;
    mb_ellipsoid(mb, v3(0.3f * d_cos(a), 1.88f, 0.3f * d_sin(a)), v3(0.1f, 0.13f, 0.1f), 5, 3, col);
  }
  mb_ring(mb, v3(0, 1.815f, 0), 0.66f, 0.8f, 10, col);
  unlit(mb, false);
}

// The probe of "scorta": a little carriage that runs on the rails (its body: a frame of dark metal on its axles, the white
// panels with the orange band, the lights at the front), the probe it takes to the clouds (its load: the heat shield, a wide
// cone of gold and brown, the descent module of white metal on it, the parachute's can and the aerial).
void probe(MeshBuilder* mb, const Style& S, int piece) {
  const Tone& T = tone(S);
  switch (piece) {
    case ESC_BODY: {
      const Part p = part(mb);
      mb_bevel_box(mb, v3(-0.4f, 0.18f, -0.5f), v3(0.4f, 0.34f, 0.5f), 0.04f, T.metal_dark);
      mb_bevel_box(mb, v3(-0.34f, 0.34f, -0.42f), v3(0.34f, 0.48f, 0.42f), 0.04f, PANEL);
      for (int s = -1; s <= 1; s += 2)
        for (int f = -1; f <= 1; f += 2)
          pipe(mb, v3(0.3f * (float)s, CART_WHEEL_Y, CART_WHEEL_Z * (float)f), v3((CART_WHEEL_X - 0.06f) * (float)s, CART_WHEEL_Y, CART_WHEEL_Z * (float)f),
               0.03f, 0.03f, 4, T.metal);
      outline(mb, p, 0.03f, S.outline);
      box5(mb, v3(-0.35f, 0.4f, -0.43f), v3(0.35f, 0.45f, 0.43f), HAZARD);
      unlit(mb, true);
      mb_ellipsoid(mb, v3(0.2f, 0.3f, 0.51f), v3(0.05f, 0.05f, 0.03f), 5, 3, LAMP_GREEN);
      mb_ellipsoid(mb, v3(-0.2f, 0.3f, 0.51f), v3(0.05f, 0.05f, 0.03f), 5, 3, LAMP);
      unlit(mb, false);
      break;
    }
    case ESC_WHEEL: {
      const Part p = part(mb);
      mb_ellipsoid(mb, v3(0, 0, 0), v3(0.07f, 0.22f, 0.22f), 8, 4, 0x3A3E4A);
      for (int k = 0; k < 3; ++k) {                       // the spokes: they turn
        const float a = D_TWO_PI * (float)k / 3.0f;
        mb_box(mb, v3(-0.075f, 0.16f * d_cos(a) - 0.03f, 0.16f * d_sin(a) - 0.03f), v3(0.075f, 0.16f * d_cos(a) + 0.03f, 0.16f * d_sin(a) + 0.03f),
               T.metal);
      }
      outline(mb, p, 0.02f, S.outline);
      break;
    }
    default: {
      const Part p = part(mb);
      mb_cylinder(mb, v3(0, 0, 0), 0.5f, 0.2f, 0.3f, 12, SHIELD);                // the heat shield, wide
      mb_cylinder(mb, v3(0, 0.0f, 0), 0.52f, 0.5f, 0.05f, 12, SHIELD_DARK);
      mb_cylinder(mb, v3(0, 0.28f, 0), 0.3f, 0.28f, 0.26f, 10, PANEL);           // the descent module
      mb_cylinder(mb, v3(0, 0.36f, 0), 0.31f, 0.31f, 0.06f, 10, HAZARD);
      mb_cylinder(mb, v3(0, 0.54f, 0), 0.26f, 0.1f, 0.12f, 9, PANEL_SHADE);
      mb_cylinder(mb, v3(0.1f, 0.62f, 0.0f), 0.08f, 0.08f, 0.12f, 7, T.metal);   // the parachute's can
      outline(mb, p, 0.025f, S.outline);
      pipe(mb, v3(-0.12f, 0.6f, 0.05f), v3(-0.18f, 1.05f, 0.1f), 0.012f, 0.008f, 3, PANEL_SHADE);   // the aerial
      unlit(mb, true);
      mb_ellipsoid(mb, v3(-0.18f, 1.06f, 0.1f), v3(0.035f, 0.035f, 0.035f), 5, 3, T.spark);
      unlit(mb, false);
      break;
    }
  }
}

}  // namespace

namespace mapstyle {

// The air of Jupiter (StyleAir): its sky (seen from the menus and at the end of a map), no veil, the common colours of what
// burns, DARK the shadows of the creatures (false: in the tone of the ground; true, on the blue-grey islands of the pole and of the
// white oval: the dark ones, StyleAir::dark_shadows, or they would come out green as on the grass), the sea of clouds in its three
// stripes, the auroras (0 none), the lee of the gusts on the ground.
#define GIOVE_AIR(DARK, SKY_TOP, SKY_BOT, SEA0, SEA1, SEA2, AURORA, LEE) \
  { SKY_TOP, SKY_BOT, 0, 0, 0, 0, 0, 0, DARK, 0, 0, 0, 0, SEA0, SEA1, SEA2, AURORA, LEE }

// The hooks, the same for the four styles (the landscape apart): tree, rock_cell, low_wall, block_cell, block_face,
// ground_deco, spawn_mark, block_piece; wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing.
#define GIOVE_HOOKS                                                                                                     \
  ice_spire, giove_rock_cell, giove_low_wall, giove_block, NULL, giove_deco, giove_spawn, giove_piece,                \
  giove_wall, giove_plat, giove_pit, giove_wall_dressing, giove_pit_dressing
// ...and after the landscape: gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target; den, escort.
#define GIOVE_THINGS ice_leaf, lightning_rod, NULL, cloud_bush, cloud_wisps, supply, vent_pad, nest_target, NULL, probe

// The palette rows follow the order of Style (level_look.h): ground (floor: the compact cloud of the islands; path: the ice of
// the bridges and the paths; bed, dirt under the rocks and the nests; water (none on Jupiter: dark); out: the cloud deck around
// the map, out2; pave: the lip of the islands over the void), foam and bank (the top band of their cliff), walls (the banks of
// high clouds), platforms (ledges of ice), objects (trunk and leaves: the spires of ice; the boulders of ice; the ridges of
// cloud; the blocks of ice; three colours; gates: the panel of ice, the frame, the ribs), the outline; then the parameters.
const Style LOOK_FASCE = {
  { MUS_FASCE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(false, 0xC38E5E, 0xF4E2C4, 0xCFAC7A, 0xB87C40, 0x8E4628, 0, 0x8E92C6) },
  // Le Fasce: the islands of compact cloud cream and ochre, their lip lighter; the bridges of pale ice; the banks of clouds
  // white and cream with the folds ochre; the boulders of ice pale blue (they stand out on the cream).
  0xE6D3B0, 0xCFE0EA, 0xD8C29C, 0xC9AE86, 0x2A2C32, 0x1A1B20, 0xE9D9BC, 0xDCC8A6, 0xF7EEDC, 0.05f, 0.05f,
  0xF4EEE2, 0xD6B888,
  0xF1E6D2, 0xFBF4E6, 0xC6AE8A, 0xE2CFAE, 0xD4BC94, 0xF7EEDD, 0x8A7458, 0.35f,
  0xC8B596, 0xE2D2B4, 0xB49C78, 0.2f,
  0xBFD4E2, 0x8FB0C8, 0xE6F2FA, 0xB4CEE0, 0x3A4A5C,
  0xD6E3EC, 0xA4BCD0, 0x3A4656,
  0xE4D2B2, 0xF2E6D0,
  0xCFE0EC, 0xEEF6FB,
  0xC0783E, 0xD8A052, 0x8A4A2A,
  0xD8ECF8, 0x3A4250, 0x8A96A8,
  0x2A2018,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  6.0f, 4, false, false, false, 0.08f, 0xD8C6A6, 0x6A5A4A, false,
  0.0f, 0, 0xF6EEE0, 0xE4D4BA, 0x6A5A48, 0, 0x8A96A8, 0xCFE0EC, 0xB8A6C8, 0x8A6AA8, 0x5A4A6E,
  GIOVE_HOOKS, fasce_far,
  GIOVE_THINGS,
};

const Style LOOK_AURORE = {
  { MUS_AURORE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(true, 0x03060F, 0x14284A, 0x22385A, 0x1A5462, 0x14223A, 0x5CF0A0, 0x8C98CA) },
  // Le Aurore: the islands of pale ice under the dark sky, bluish; the bridges of glassy ice, bluer; the banks of the clouds of
  // the pole grey-blue; the spires of ice; everything a little darker and colder than on the belts.
  0xB9C8D8, 0x96BCD8, 0xA8B8CA, 0x98A8BC, 0x2A2C32, 0x1A1B20, 0x8A9CB4, 0x7C8EA8, 0xDCE8F2, 0.05f, 0.05f,
  0xF4EEE2, 0x9AB0C8,
  0xA4B4C8, 0xC6D4E2, 0x5E6C80, 0x8C9CB2, 0x7A8AA2, 0xB8C6D6, 0x3A4456, 0.35f,
  0x8C9CB2, 0xB4C4D6, 0x6E7E94, 0.2f,
  0xB8D2EA, 0x84A4C4, 0xE4F2FC, 0xA8C8E4, 0x2E3A4C,
  0xD4E6F4, 0x9CB8D4, 0x2E3A4C,
  0xA8B8CA, 0xC8D6E4,
  0xC4DCEE, 0xE8F4FC,
  0x5CF0A0, 0x4AA8F0, 0x2E4462,
  0xC8E4F6, 0x30384A, 0x7E8A9C,
  0x161C28,
  6.0f, 4, false, false, false, 0.08f, 0x9CACC0, 0x4A5262, false,
  0.0f, 0, 0xD0DCEA, 0xA8B8CC, 0x3A4456, 0, 0x7E8A9C, 0xC4DCEE, 0x9C90C0, 0x6E5EA0, 0x463C66,
  GIOVE_HOOKS, aurore_far,
  GIOVE_THINGS,
};

const Style LOOK_OVALE = {
  { MUS_OVALE, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(true, 0x6E86A8, 0xDCE4EE, 0xF2F5F8, 0xD6DEE8, 0xB2C0D0, 0, 0x56647C) },
  // L'Ovale Bianco: the islands of slate grey-blue cloud round the white storm (darker than it: the void is the light down
  // there), their lip darker still, the bridges of dark blue ice (nothing that one walks on is white like the storm); the
  // banks of the storm white and grey; under the islands the light void that turns (the white spiral over the sea).
  0x8E9CB0, 0x6A80A0, 0x8494A8, 0x7A889C, 0x2A2C32, 0x1A1B20, 0xC4CED8, 0xB4BECA, 0x74829A, 0.05f, 0.05f,
  0xF4EEE2, 0x5C6A82,
  0xDDE4EC, 0xF4F7FA, 0x8E9AAC, 0xC8D2DE, 0xB4C0CE, 0xEAEFF4, 0x4E5868, 0.35f,
  0x9CA8B8, 0xC4CED8, 0x7C889A, 0.2f,
  0xC4D6E8, 0x8EA6C0, 0xEAF4FC, 0xB4CCE2, 0x34404E,
  0xC6D4E2, 0x94A8C0, 0x34404E,
  0xB4BECC, 0xD0D8E2,
  0xC8DAEA, 0xEAF2FA,
  0x6E86A8, 0xF4F6F8, 0x46526A,
  0xD8E8F4, 0x3A4250, 0x8A96A8,
  0x1E242E,
  6.0f, 4, false, false, false, 0.08f, 0xA8B2C0, 0x343C4A, false,
  0.0f, 0, 0xE6ECF2, 0xC4CEDA, 0x4E5868, 0, 0x8A96A8, 0xC8DAEA, 0xAAA0C8, 0x7A6AA8, 0x4E4470,
  GIOVE_HOOKS, ovale_far,
  GIOVE_THINGS,
};

const Style LOOK_MACCHIA = {
  { MUS_MACCHIA, 2.4f, N_("NIDI %d/%d"), N_("SONDA"), GIOVE_AIR(false, 0x1A0608, 0x6E2616, 0x7A2418, 0xB24A26, 0x4E1612, 0, 0x46384E) },
  // La Grande Macchia Rossa: the ring of islands of dark rose-grey rock round the eye (the red marks stand out on it), their lip
  // lighter; the bridges of pale salt ice; the banks of the hurricane red and orange; the boulders dark with their crest of ice;
  // under it all the red void that turns.
  0x9A8682, 0xCDBEB6, 0x8E7A76, 0x7E6A66, 0x2A2C32, 0x1A1B20, 0x8E3A24, 0x7A3020, 0xB6A29C, 0.05f, 0.05f,
  0xF4EEE2, 0x7E6662,
  0xC2583A, 0xE88A5A, 0x6A2418, 0xA8462C, 0x8E3622, 0xD87048, 0x3A120C, 0.35f,
  0x8A7672, 0xAA9690, 0x6A5652, 0.2f,
  0xD8C4C0, 0xA8908C, 0xF2E6E2, 0xC8B4B0, 0x3A2A2A,
  0x6A5A5C, 0x4A3C3E, 0x221618,
  0x8E7A76, 0xA8948E,
  0xD4C4C2, 0xF0E6E4,
  0xD2622E, 0xF0A050, 0x6E1E16,
  0xF0E2DE, 0x3A3438, 0x8C8690,
  0x1E1414,
  6.0f, 4, false, false, false, 0.08f, 0x8A7672, 0x4A3A36, false,
  0.0f, 0, 0xC8B4B0, 0xA8948E, 0x3A2A2A, 0, 0x8C8690, 0xD4C4C2, 0xA890B0, 0x7A5A8A, 0x4A3A5A,
  GIOVE_HOOKS, macchia_far,
  GIOVE_THINGS,
};

#undef GIOVE_AIR
#undef GIOVE_HOOKS
#undef GIOVE_THINGS

}  // namespace mapstyle

// (0.7) The look of the maps of Terra: the styles Piramidi, Chichen Itza, Grande Muraglia and
// Colosseo (palette, parameters and hooks of level_look.h), with their trees, ruins, set pieces on
// the wall blocks, gates, moving objects and distant landscapes. Registered in worlds/styles.cpp.
#include "game/view/level_look.h"
#include "engine/audio.h"
#include "engine/lang.h"

namespace {

using namespace mapstyle;

// --- trees --------------------------------------------------------------------------------------

// Date palm: slightly crooked segmented trunk, tuft of drooping fronds.
void palm(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const float lean = 0.16f + 0.24f * (float)(h % 100u) / 100.0f, yaw = (float)((h >> 8) % 628u) * 0.01f;
  const Vec3 dir = v3(lean * d_cos(yaw), 1.0f, lean * d_sin(yaw));
  const int segs = detailed ? 3 : 2;
  const float hgt = 2.7f * s;
  Vec3 prev = at;
  const Part pt = part(mb);
  for (int i = 0; i < segs; ++i) {
    const float t1 = (float)(i + 1) / (float)segs, t0 = (float)i / (float)segs;
    const Vec3 nx = at + v3(dir.x * hgt * t1 * t1, hgt * t1, dir.z * hgt * t1 * t1);
    pipe(mb, prev, nx, (0.18f - 0.06f * t0) * s, (0.16f - 0.06f * t1) * s, detailed ? 6 : 4, (i & 1) ? S.trunk : S.trunk_dark);
    prev = nx;
  }
  if (detailed) outline(mb, pt, 0.03f, S.outline);
  const Vec3 top = prev;
  const int nf = detailed ? 8 : 6;
  for (int i = 0; i < nf; ++i) {
    const float a = yaw + D_TWO_PI * (float)i / (float)nf + 0.2f * hs((int)h, i, 3);
    const float l = (1.3f + 0.3f * hf((int)h, i, 4)) * s;
    const Vec3 tip = top + v3(l * d_cos(a), -0.6f * s - 0.3f * s * hf((int)h, i, 5), l * d_sin(a));
    frond(mb, top + v3(0, 0.06f, 0), tip, 0.22f * s, 0.34f * s, (i & 1) ? S.leaf0 : S.leaf1, (i & 1) ? S.leaf1 : lighten(S.leaf0, 0.08f));
  }
  if (detailed) mb_ellipsoid(mb, top + v3(0.06f * s, -0.14f * s, 0.04f * s), v3(0.17f * s, 0.13f * s, 0.17f * s), 5, 2, S.deco0);
}

// Chinese pine: branches in flat layers.
void pine(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part pt = part(mb);
  const float lean = 0.12f * hs((int)h, 1, 9);
  pipe(mb, at, at + v3(lean, 2.5f * s, 0.08f * hs((int)h, 2, 9)), 0.16f * s, 0.09f * s, detailed ? 5 : 4, S.trunk);
  if (detailed) outline(mb, pt, 0.03f, S.outline);
  const Part pc = part(mb);
  const int layers = detailed ? 3 : 2;
  for (int i = 0; i < layers; ++i) {
    const float t = (float)i / (float)(layers - 1);
    const float y = (1.3f + 1.15f * t) * s, r = (1.05f - 0.45f * t) * s;
    const float ox = 0.25f * s * hs((int)h, i, 7), oz = 0.25f * s * hs((int)h, i, 8);
    mb_ellipsoid(mb, at + v3(lean * t + ox, y, oz), v3(r, 0.27f * s, r * 0.85f), detailed ? 7 : 6, 2, (i & 1) ? S.leaf0 : S.leaf1);
  }
  if (detailed) outline(mb, pc, 0.045f, S.leaf_line);
}

// Ceiba (Chichen Itza): straight, light trunk with buttress roots, wide and flat crown.
void ceiba(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part pt = part(mb);
  const float hgt = 2.35f * s;
  const Vec3 top = at + v3(0.07f * hs((int)h, 1, 9) * s, hgt, 0.07f * hs((int)h, 2, 9) * s);
  pipe(mb, at, top, 0.2f * s, 0.13f * s, detailed ? 6 : 4, S.trunk);
  if (detailed) {
    for (int k = 0; k < 3; ++k) {   // buttress roots: three blades
      const float a = (float)(h % 628u) * 0.01f + D_TWO_PI * (float)k / 3.0f;
      const Vec3 d = v3(d_cos(a), 0.0f, d_sin(a));
      const Vec3 b0 = at + d * (0.1f * s), b1 = at + d * (0.55f * s), t = at + d * (0.08f * s) + v3(0, 0.75f * s, 0);
      tri_f(mb, b0, b1, t, v3(-d.z, 0, d.x), S.trunk_dark);
      tri_f(mb, b0, t, b1, v3(d.z, 0, -d.x), S.trunk_dark);
    }
    outline(mb, pt, 0.03f, S.outline);
  }
  const Part pc = part(mb);
  mb_ellipsoid(mb, top + v3(0, 0.2f * s, 0), v3(1.3f * s, 0.42f * s, 1.2f * s), detailed ? 9 : 7, detailed ? 3 : 2, (h & 1u) ? S.leaf0 : S.leaf1);
  if (detailed) mb_ellipsoid(mb, top + v3(0.35f * s, 0.5f * s, -0.2f * s), v3(0.72f * s, 0.32f * s, 0.66f * s), 7, 2, S.leaf0);
  if (detailed) outline(mb, pc, 0.045f, S.leaf_line);
}

// Chichen Itza: ceibas and now and then a palm.
void jungle_tree(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  if ((h >> 5) % 5u < 3u) ceiba(mb, S, at, s, h, detailed);
  else palm(mb, S, at, s * 1.05f, h, detailed);
}

// Cypress of the Colosseo: the round tree's trunk, a tall and narrow crown.
void cypress(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part pt = part(mb);
  pipe(mb, at, at + v3(0, 1.35f * s, 0), 0.17f * s, 0.12f * s, detailed ? 6 : 4, S.trunk);
  if (detailed) outline(mb, pt, 0.03f, S.outline);
  const Part pc = part(mb);
  mb_ellipsoid(mb, at + v3(0, 2.2f * s, 0), v3(0.5f * s, 1.45f * s, 0.5f * s), detailed ? 7 : 5, detailed ? 5 : 4, S.leaf1);
  if (detailed) outline(mb, pc, 0.045f, S.leaf_line);
}

// --- ruins and statues of the 'o' cells -----------------------------------------------------------

// Column drum, standing or lying on the ground, with hinted fluting (7 sides).
void column_drum(MeshBuilder* mb, const Style& S, Vec3 at, float r, float hgt, bool lying, float yaw, uint32_t c) {
  const Part p = part(mb);
  mb_cylinder(mb, v3(0, 0, 0), r, r, hgt, 7, c);
  if (lying) place_xf(mb, p, xf_mul(xf_translate(at + v3(0, r * 0.92f, 0)), xf_mul(xf_rot_y(yaw), xf_mul(xf_rot_z(D_HALF_PI), xf_translate(v3(0, -hgt * 0.5f, 0))))));
  else place(mb, p, at, yaw, 1.0f);
  outline(mb, p, 0.03f, S.rock_line);
}

// Sphinx on a pedestal, facing yaw: lying lion's body, head with the striped headdress.
void sphinx(MeshBuilder* mb, const Style& S, Vec3 at, float yaw, float sc) {
  const Part p = part(mb);
  const uint32_t st = lighten(S.rock, 0.06f), dk = S.rock_dark;
  mb_box(mb, v3(-0.36f, 0.0f, -0.48f), v3(0.36f, 0.26f, 0.48f), dk);                 // pedestal
  mb_box(mb, v3(-0.22f, 0.26f, -0.44f), v3(0.22f, 0.56f, 0.18f), st);                // lying body
  mb_box(mb, v3(-0.19f, 0.26f, 0.12f), v3(-0.05f, 0.38f, 0.46f), st);                // front paws
  mb_box(mb, v3(0.05f, 0.26f, 0.12f), v3(0.19f, 0.38f, 0.46f), st);
  mb_box(mb, v3(-0.16f, 0.5f, 0.02f), v3(0.16f, 1.02f, 0.3f), st);                   // chest and head
  mb_box(mb, v3(-0.22f, 0.72f, -0.02f), v3(0.22f, 1.07f, 0.22f), S.wall_band);       // headdress
  mb_box(mb, v3(-0.23f, 0.5f, 0.06f), v3(-0.15f, 0.84f, 0.2f), S.wall_band);         // side bands
  mb_box(mb, v3(0.15f, 0.5f, 0.06f), v3(0.23f, 0.84f, 0.2f), S.wall_band);
  mb_box(mb, v3(-0.13f, 0.66f, 0.2f), v3(0.13f, 0.98f, 0.34f), st);                  // face
  outline(mb, p, 0.03f, S.rock_line);
  // gold stripes on the headdress and curled tail
  mb_box(mb, v3(-0.225f, 0.98f, -0.025f), v3(0.225f, 1.0f, 0.225f), 0xF2C94C);
  mb_box(mb, v3(-0.225f, 0.86f, -0.025f), v3(0.225f, 0.88f, 0.225f), 0xF2C94C);
  mb_box(mb, v3(0.1f, 0.26f, -0.47f), v3(0.24f, 0.33f, -0.3f), st);
  place(mb, p, at, yaw, sc);
}

// Broken statue: huge head fallen to the ground.
void fallen_head(MeshBuilder* mb, const Style& S, Vec3 at, float yaw) {
  const Part p = part(mb);
  mb_box(mb, v3(-0.42f, 0.0f, -0.38f), v3(0.42f, 0.62f, 0.26f), S.wall_band);
  mb_box(mb, v3(-0.27f, 0.04f, 0.1f), v3(0.27f, 0.58f, 0.44f), lighten(S.rock, 0.06f));
  mb_box(mb, v3(-0.07f, 0.2f, 0.4f), v3(0.07f, 0.36f, 0.52f), S.rock);
  place_xf(mb, p, xf_mul(xf_translate(at), xf_mul(xf_rot_y(yaw), xf_rot_z(0.3f))));
  outline(mb, p, 0.03f, S.rock_line);
  const Part q = part(mb);
  mb_box(mb, v3(-0.43f, 0.3f, -0.39f), v3(0.43f, 0.34f, 0.27f), 0xF2C94C);
  place_xf(mb, q, xf_mul(xf_translate(at), xf_mul(xf_rot_y(yaw), xf_rot_z(0.3f))));
}

// Chac Mool: figure reclining on its elbows, knees raised, the offering plate on its belly.
void chac_mool(MeshBuilder* mb, const Style& S, Vec3 at, float yaw) {
  const Part p = part(mb);
  const uint32_t st = S.rock, dk = S.rock_dark;
  mb_box(mb, v3(-0.44f, 0.0f, -0.3f), v3(0.44f, 0.16f, 0.3f), dk);                       // plinth
  mb_box(mb, v3(-0.36f, 0.16f, -0.19f), v3(0.08f, 0.36f, 0.19f), st);                    // torso
  mb_box(mb, v3(-0.44f, 0.28f, -0.16f), v3(-0.22f, 0.6f, 0.16f), st);                    // raised shoulders
  mb_box(mb, v3(-0.47f, 0.5f, -0.13f), v3(-0.25f, 0.76f, 0.13f), lighten(st, 0.06f));    // head
  mb_box(mb, v3(0.04f, 0.16f, -0.18f), v3(0.23f, 0.56f, -0.04f), st);                    // knees
  mb_box(mb, v3(0.04f, 0.16f, 0.04f), v3(0.23f, 0.56f, 0.18f), st);
  mb_box(mb, v3(0.23f, 0.16f, -0.18f), v3(0.4f, 0.3f, 0.18f), st);                       // feet
  outline(mb, p, 0.03f, S.rock_line);
  mb_cylinder(mb, v3(-0.13f, 0.36f, 0.0f), 0.16f, 0.19f, 0.06f, 7, S.deco2);              // the plate
  place(mb, p, at, yaw, 1.15f);
}

// Head of the feathered serpent (Kukulkan): large stone head with open jaws, facing yaw.
void serpent_head(MeshBuilder* mb, const Style& S, Vec3 at, float yaw, float sc) {
  const Part p = part(mb);
  const uint32_t st = S.rock, dk = S.rock_dark;
  mb_box(mb, v3(-0.34f, 0.0f, -0.42f), v3(0.34f, 0.16f, 0.36f), dk);                     // base
  mb_box(mb, v3(-0.3f, 0.16f, -0.4f), v3(0.3f, 0.66f, 0.1f), st);                        // skull
  mb_box(mb, v3(-0.26f, 0.16f, 0.1f), v3(0.26f, 0.3f, 0.5f), st);                        // jaw
  mb_box(mb, v3(-0.28f, 0.42f, 0.06f), v3(0.28f, 0.62f, 0.5f), st);                      // snout
  mb_box(mb, v3(-0.33f, 0.62f, -0.38f), v3(0.33f, 0.74f, 0.02f), lighten(st, 0.07f));    // feathers above the eyes
  outline(mb, p, 0.03f, S.rock_line);
  mb_box(mb, v3(-0.21f, 0.3f, 0.3f), v3(0.21f, 0.42f, 0.49f), 0x2A2420);                 // open mouth
  mb_box(mb, v3(-0.23f, 0.5f, -0.02f), v3(-0.12f, 0.59f, 0.08f), 0x2A2420);              // eyes
  mb_box(mb, v3(0.12f, 0.5f, -0.02f), v3(0.23f, 0.59f, 0.08f), 0x2A2420);
  mb_box(mb, v3(-0.05f, 0.31f, 0.46f), v3(0.05f, 0.34f, 0.64f), S.wall_band2);           // tongue
  place(mb, p, at, yaw, sc);
}

// Stela: stone slab with glyphs painted on its face.
void stela(MeshBuilder* mb, const Style& S, Vec3 at, float yaw) {
  const Part p = part(mb);
  mb_box(mb, v3(-0.36f, 0.0f, -0.2f), v3(0.36f, 0.14f, 0.2f), S.rock_dark);
  mb_box(mb, v3(-0.27f, 0.14f, -0.12f), v3(0.27f, 1.36f, 0.12f), S.rock);
  outline(mb, p, 0.03f, S.rock_line);
  for (int k = 0; k < 3; ++k) {
    const float y = 0.34f + 0.33f * (float)k;
    mb_box(mb, v3(-0.2f, y, 0.12f), v3(-0.02f, y + 0.22f, 0.135f), k == 1 ? S.wall_band2 : S.rock_dark);
    mb_box(mb, v3(0.02f, y, 0.12f), v3(0.2f, y + 0.22f, 0.135f), k == 1 ? S.rock_dark : S.wall_band);
  }
  place(mb, p, at, yaw, 1.0f);
}

// Column of the Temple of the Warriors (the Thousand Columns): square pillar with carved warriors.
void maya_column(MeshBuilder* mb, const Style& S, Vec3 at) {
  const Part p = part(mb);
  mb_box(mb, v3(-0.32f, 0.0f, -0.32f), v3(0.32f, 0.12f, 0.32f), S.rock_dark);
  mb_box(mb, v3(-0.24f, 0.12f, -0.24f), v3(0.24f, 1.42f, 0.24f), S.rock);
  mb_box(mb, v3(-0.32f, 1.42f, -0.32f), v3(0.32f, 1.56f, 0.32f), S.wall_trim);
  outline(mb, p, 0.03f, S.rock_line);
  unlit(mb, true);
  for (int k = 0; k < 2; ++k) {
    const float y = 0.32f + 0.52f * (float)k;
    quad_f(mb, v3(-0.17f, y, 0.243f), v3(0.17f, y, 0.243f), v3(0.17f, y + 0.36f, 0.243f), v3(-0.17f, y + 0.36f, 0.243f), v3(0, 0, 1),
           k ? S.wall_band : S.rock_line);
  }
  unlit(mb, false);
  place(mb, p, at, 0.0f, 1.0f);
}

// 'o' in Piramidi: sphinxes, column drums, blocks and fallen heads.
void piramidi_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Level* L = B.L;
  const float yaw = (float)((h >> 9) % 628u) * 0.01f;
  const Vec3 at = c + v3(0.08f * hs(cx, cz, 41), 0, 0.08f * hs(cx, cz, 42));
  // Next to the path: a sphinx facing the path (the avenue of sphinxes).
  int px = 0, pz = 0;
  for (int r = 1; r <= 2 && !px && !pz; ++r) {
    if (cell_or_void(L, cx + r, cz) == C_PATH) px = 1;
    else if (cell_or_void(L, cx - r, cz) == C_PATH) px = -1;
    else if (cell_or_void(L, cx, cz + r) == C_PATH) pz = 1;
    else if (cell_or_void(L, cx, cz - r) == C_PATH) pz = -1;
  }
  if (px || pz) {
    sphinx(mb, S, c, d_atan2((float)px, (float)pz), 1.2f);
    return;
  }
  const uint32_t v = h % 4u;
  if (v == 0) {
    column_drum(mb, S, at, 0.3f, 0.8f, false, yaw, S.rock);
    column_drum(mb, S, at + v3(0, 0.8f, 0), 0.36f, 0.12f, false, yaw, S.rock_dark);
  } else if (v == 1) {
    obox(mb, at + v3(-0.42f, 0, -0.36f), at + v3(0.38f, 0.55f, 0.36f), 0.0f, S.rock, S.rock_line, 0.03f);
    const Part p = part(mb);
    mb_box(mb, v3(-0.28f, 0.0f, -0.22f), v3(0.28f, 0.4f, 0.22f), S.rock_dark);
    place(mb, p, at + v3(0.04f, 0.55f, 0.02f), yaw * 0.3f, 1.0f);
    outline(mb, p, 0.03f, S.rock_line);
  } else if (v == 2) {
    fallen_head(mb, S, at, yaw);
  } else {
    column_drum(mb, S, at, 0.3f, 0.95f, true, yaw, S.rock);
    column_drum(mb, S, at + v3(0.12f, 0.0f, -0.28f), 0.24f, 0.3f, false, yaw, S.rock_dark);
  }
}

// 'o' in the Colosseo: columns standing, lying and broken.
void colosseo_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = (float)((h >> 9) % 628u) * 0.01f;
  const Vec3 at = c + v3(0.08f * hs(cx, cz, 41), 0, 0.08f * hs(cx, cz, 42));
  const uint32_t v = h % 3u;
  if (v == 0) {
    column_drum(mb, S, at, 0.32f, 1.1f, false, yaw, S.rock);
    obox(mb, at + v3(-0.36f, 1.1f, -0.36f), at + v3(0.36f, 1.25f, 0.36f), 0.0f, S.rock_dark, S.rock_line, 0.03f);
  } else if (v == 1) {
    column_drum(mb, S, at, 0.3f, 0.95f, true, yaw, S.rock);
    column_drum(mb, S, at + v3(0.15f, 0.0f, 0.25f), 0.2f, 0.25f, false, yaw, S.rock_dark);
  } else {
    obox(mb, at + v3(-0.45f, 0, -0.35f), at + v3(0.45f, 0.5f, 0.35f), 0.0f, S.rock_dark, S.rock_line, 0.03f);
    column_drum(mb, S, at + v3(0, 0.5f, 0), 0.24f, 0.35f, false, yaw, S.rock);
  }
}

// 'o' in Chichen Itza.
void chichen_rock(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const Level* L = B.L;
  const float yaw = (float)((h >> 9) % 628u) * 0.01f;
  const Vec3 at = c + v3(0.08f * hs(cx, cz, 41), 0, 0.08f * hs(cx, cz, 42));
  // Columns in a row (o.o): the Thousand Columns. Next to a path: serpent head facing the
  // path. Elsewhere Chac Mool or stelae.
  const bool row = cell_or_void(L, cx + 2, cz) == C_ROCK || cell_or_void(L, cx - 2, cz) == C_ROCK ||
                   cell_or_void(L, cx, cz + 2) == C_ROCK || cell_or_void(L, cx, cz - 2) == C_ROCK;
  if (row) {
    maya_column(mb, S, c);
    return;
  }
  int px = 0, pz = 0;
  for (int r = 1; r <= 2 && !px && !pz; ++r) {
    if (cell_or_void(L, cx, cz + r) == C_PATH) pz = 1;
    else if (cell_or_void(L, cx + r, cz) == C_PATH) px = 1;
    else if (cell_or_void(L, cx - r, cz) == C_PATH) px = -1;
    else if (cell_or_void(L, cx, cz - r) == C_PATH) pz = -1;
  }
  if (px || pz) {
    if (h % 3u == 0) chac_mool(mb, S, c, d_atan2((float)px, (float)pz) + D_HALF_PI);
    else serpent_head(mb, S, c, d_atan2((float)px, (float)pz), 1.15f);
    return;
  }
  if (h % 2u) stela(mb, S, at, 0.2f * hs(cx, cz, 44));
  else chac_mool(mb, S, at, yaw);
}

// --- low walls, blocks, ground decorations ----------------------------------------------------------

// Piramidi: a lone '=' is a column drum.
void piramidi_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.17f);
  if (!lw.any) {
    // Column drums in a row (or a single one).
    column_drum(mb, S, c + v3(0.06f * hs(cx, cz, 2), 0, 0.06f * hs(cx, cz, 3)), 0.34f, LOW_H, false, (float)(h % 628u) * 0.01f, S.low);
    return;
  }
  low_wall_draw(mb, S, c, lw);
}

// Muraglia: thicker, with merlons on the long runs.
void muraglia_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.2f);
  low_wall_draw(mb, S, c, lw);
  const float t = lw.t, top = lw.top;
  if (lw.x1 - lw.x0 > 0.9f) {
    for (int k = 0; k < 2; ++k) {
      const float mx = c.x - 0.25f + 0.5f * (float)k;
      box5(mb, v3(mx - 0.1f, top, c.z - t), v3(mx + 0.1f, top + 0.16f, c.z + t), S.low);
    }
  }
}

// Chichen Itza: the ball court.
void chichen_low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const LowWall lw = low_wall_shape(cx, cz, c, 0.17f);
  low_wall_draw(mb, S, c, lw);
  const Level* L = B.L;
  const bool n = lw.n, s = lw.s;
  const float top = lw.top;
  // Ball court: halfway along a long low wall (at least 5 cells in a row) the stone ring, turned
  // towards the camera.
  int a = 0, b = 0;
  const bool vert = n || s;
  while (cell_or_void(L, cx - (vert ? 0 : a + 1), cz - (vert ? a + 1 : 0)) == C_LOW) a++;
  while (cell_or_void(L, cx + (vert ? 0 : b + 1), cz + (vert ? b + 1 : 0)) == C_LOW) b++;
  if (a + b + 1 >= 5 && (a == b || a == b + 1)) {
    const Part p = part(mb);
    mb_box(mb, v3(-0.07f, top - 0.02f, -0.07f), v3(0.07f, top + 0.16f, 0.07f), S.low_top);
    for (int side = 0; side < 2; ++side) {
      const Part q = part(mb);
      mb_ring(mb, v3(0, 0, 0), 0.11f, 0.27f, 10, side ? S.low : lighten(S.low, 0.06f));
      place_xf(mb, q, xf_mul(xf_translate(v3(0, top + 0.4f, side ? -0.02f : 0.02f)), xf_rot_x(side ? -D_HALF_PI : D_HALF_PI)));
    }
    place(mb, p, c, 0.0f, 1.0f);
    outline(mb, p, 0.025f, S.outline);
  }
}

// Colosseo: wooden crate of the gladiators' supplies.
void gladiator_crate(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  const float yaw = 0.07f * hs(cx, cz, 61);
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.45f, 0.0f, -0.45f), v3(0.45f, CRATE_H, 0.45f), 0.05f, S.block);
  outline(mb, p, 0.035f, S.outline);
  for (int k = 0; k < 2; ++k) {
    const float y = k ? 0.72f : 0.22f;
    mb_box(mb, v3(-0.465f, y, -0.465f), v3(0.465f, y + 0.08f, 0.465f), S.trunk_dark);
  }
  mb_box(mb, v3(-0.46f, CRATE_H - 0.01f, -0.06f), v3(0.46f, CRATE_H + 0.01f, 0.06f), S.trunk_dark);
  place(mb, p, c, yaw, 1.0f);
}

// Chichen Itza: carved block, two glyphs on the face towards the camera.
void carved_face(MeshBuilder* mb, const Style& S) {
  unlit(mb, true);
  for (int k = 0; k < 2; ++k) {
    const float x = -0.34f + 0.38f * (float)k;
    quad_f(mb, v3(x, 0.22f, 0.465f), v3(x + 0.3f, 0.22f, 0.465f), v3(x + 0.3f, 0.7f, 0.465f), v3(x, 0.7f, 0.465f), v3(0, 0, 1), S.rock_line);
    quad_f(mb, v3(x + 0.07f, 0.32f, 0.468f), v3(x + 0.23f, 0.32f, 0.468f), v3(x + 0.23f, 0.6f, 0.468f), v3(x + 0.07f, 0.6f, 0.468f), v3(0, 0, 1),
           k ? S.wall_band2 : S.wall_band);
  }
  unlit(mb, false);
}

void piramidi_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) {
  const uint32_t v = h % 8u;
  if (ccell == C_PATH) { if (v < 3) pebble(mb, at, 0.8f, lighten(S.path, -0.12f)); return; }
  if (v < 3) pebble(mb, at, 1.0f, S.rock_dark);
  else if (v < 6) tuft(mb, at, 0.22f, 0xA9A24E, h);
  else pebble(mb, at, 0.7f, S.rock);
}

// Grass, flowers and stones of the jungle and of the hills (petal: the flowers' second color).
void green_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell, uint32_t petal) {
  const uint32_t v = h % 8u;
  if (ccell == C_PATH) { if (v < 3) pebble(mb, at, 0.8f, lighten(S.path, -0.15f)); return; }
  if (v < 2) flower(mb, at, (h >> 4) & 1u ? 0xFFF4C8 : petal, 0xE8913A);
  else if (v < 6) tuft(mb, at, 0.25f, lighten(S.floor, -0.25f), h);
  else pebble(mb, at, 0.9f, S.rock);
}
void chichen_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) { green_deco(mb, S, at, h, ccell, 0xF25A3A); }
void muraglia_deco(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h, int ccell) { green_deco(mb, S, at, h, ccell, 0xF7A8C8); }

// Wooden trapdoor in the sand (the points the monsters come out of, in the Colosseo).
void trapdoor(MeshBuilder* mb, const Style& S, Vec3 c) {
  const float y = 0.028f;
  const Part p = part(mb);
  mb_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, y, 0.46f), S.gate_dark);
  for (int k = 0; k < 4; ++k) {
    const float x0 = -0.42f + 0.215f * (float)k;
    mb_box(mb, v3(x0, y, -0.42f), v3(x0 + 0.19f, y + 0.02f, 0.42f), k & 1 ? S.gate : lighten(S.gate, 0.06f));
  }
  mb_box(mb, v3(-0.44f, y + 0.02f, -0.3f), v3(0.44f, y + 0.035f, -0.22f), S.gate_metal);
  mb_box(mb, v3(-0.44f, y + 0.02f, 0.22f), v3(0.44f, y + 0.035f, 0.3f), S.gate_metal);
  place(mb, p, c, 0.0f, 1.0f);
}

// --- set pieces on the wall blocks ----------------------------------------------------------------

void obelisk(MeshBuilder* mb, const Style& S, Vec3 c, float y0, float hgt, float w, uint32_t col) {
  const Part p = part(mb);
  taper_box(mb, c, w, w * 0.62f, y0, y0 + hgt, col);
  pyramid(mb, c + v3(0, y0 + hgt, 0), w * 0.62f, w * 0.62f, w * 0.9f, 0xF2C94C, 0xF2C94C, 0.5f, 0, 0.0f);
  outline(mb, p, 0.05f, S.outline);
}

// Merlons along the edge of a rectangle [x0, x1] x [z0, z1] at height y.
void merlons(MeshBuilder* mb, const Style& S, float x0, float z0, float x1, float z1, float y, float hgt) {
  const float w = 0.3f, d = 0.16f, step = 0.62f;
  const Part p = part(mb);
  for (int side = 0; side < 4; ++side) {
    const bool hx = side < 2;
    const float a0 = hx ? x0 : z0, a1 = hx ? x1 : z1;
    const int n = (int)((a1 - a0) / step + 0.5f);
    if (n < 1) continue;
    const float st = (a1 - a0) / (float)n;
    for (int i = 0; i < n; ++i) {
      if (side >= 2 && (i == 0 || i == n - 1)) continue;   // the corners are made by the long sides
      const float u = a0 + st * ((float)i + 0.5f);
      Vec3 mn, mx;
      if (hx) {
        const float z = side == 0 ? z0 : z1 - d;
        mn = v3(u - 0.5f * w, y, z); mx = v3(u + 0.5f * w, y + hgt, z + d);
      } else {
        const float x = side == 2 ? x0 : x1 - d;
        mn = v3(x, y, u - 0.5f * w); mx = v3(x + d, y + hgt, u + 0.5f * w);
      }
      box5(mb, mn, mx, S.wall);
    }
  }
  outline(mb, p, 0.03f, S.outline);
}

// Watchtower of the Muraglia on top of a wall block.
void watch_tower(MeshBuilder* mb, const Style& S, float x0, float z0, float x1, float z1, bool big) {
  const float y0 = WALL_H, k = 0.32f;
  const float rx0 = x0 + k, rz0 = z0 + k, rx1 = x1 - k, rz1 = z1 - k, top = y0 + 1.05f;
  obox(mb, v3(rx0, y0 - 0.05f, rz0), v3(rx1, top, rz1), 0.03f, lighten(S.wall, 0.04f), S.outline, 0.04f);
  // loopholes on the south side, and cornice
  unlit(mb, true);
  for (float x = rx0 + 0.45f; x < rx1 - 0.3f; x += 0.7f)
    quad_f(mb, v3(x - 0.09f, y0 + 0.35f, rz1 + 0.004f), v3(x + 0.09f, y0 + 0.35f, rz1 + 0.004f), v3(x + 0.09f, y0 + 0.75f, rz1 + 0.004f),
           v3(x - 0.09f, y0 + 0.75f, rz1 + 0.004f), v3(0, 0, 1), 0x2A2826);
  unlit(mb, false);
  box5(mb, v3(rx0 - 0.06f, top - 0.04f, rz0 - 0.06f), v3(rx1 + 0.06f, top + 0.08f, rz1 + 0.06f), S.wall_trim);
  merlons(mb, S, rx0 - 0.06f, rz0 - 0.06f, rx1 + 0.06f, rz1 + 0.06f, top + 0.08f, 0.32f);
  if (!big) return;
  // pavilion with a tiled roof and upturned eaves
  const float px0 = rx0 + 0.45f, pz0 = rz0 + 0.45f, px1 = rx1 - 0.45f, pz1 = rz1 - 0.45f, py = top + 0.08f;
  for (int c = 0; c < 4; ++c) {
    const float x = (c & 1) ? px1 - 0.08f : px0 + 0.08f, z = (c & 2) ? pz1 - 0.08f : pz0 + 0.08f;
    obox(mb, v3(x - 0.07f, py, z - 0.07f), v3(x + 0.07f, py + 0.85f, z + 0.07f), 0.0f, S.gate, S.outline, 0.025f);
  }
  const Part p = part(mb);
  const float e = 0.35f, ry = py + 0.85f, ridge = ry + 0.75f;
  const Vec3 c0 = v3(px0 - e, ry + 0.12f, pz0 - e), c1 = v3(px1 + e, ry + 0.12f, pz0 - e), c2 = v3(px1 + e, ry + 0.12f, pz1 + e), c3 = v3(px0 - e, ry + 0.12f, pz1 + e);
  const Vec3 m0 = v3(0.5f * (px0 + px1), ry - 0.02f, pz0 - e), m1 = v3(px1 + e, ry - 0.02f, 0.5f * (pz0 + pz1));
  const Vec3 m2 = v3(0.5f * (px0 + px1), ry - 0.02f, pz1 + e), m3 = v3(px0 - e, ry - 0.02f, 0.5f * (pz0 + pz1));
  const Vec3 apex = v3(0.5f * (px0 + px1), ridge, 0.5f * (pz0 + pz1));
  tri_f(mb, c0, m0, apex, v3(0, 1, -1), S.gate_dark);
  tri_f(mb, m0, c1, apex, v3(0, 1, -1), S.gate_dark);
  tri_f(mb, c1, m1, apex, v3(1, 1, 0), S.gate_dark);
  tri_f(mb, m1, c2, apex, v3(1, 1, 0), S.gate_dark);
  tri_f(mb, c2, m2, apex, v3(0, 1, 1), lighten(S.gate_dark, 0.08f));
  tri_f(mb, m2, c3, apex, v3(0, 1, 1), lighten(S.gate_dark, 0.08f));
  tri_f(mb, c3, m3, apex, v3(-1, 1, 0), S.gate_dark);
  tri_f(mb, m3, c0, apex, v3(-1, 1, 0), S.gate_dark);
  outline(mb, p, 0.04f, S.outline);
  mb_ellipsoid(mb, apex + v3(0, 0.08f, 0), v3(0.12f, 0.14f, 0.12f), 5, 3, S.deco1);
}

// Marble statue on a pedestal (Colosseo): figure with a spear.
void statue(MeshBuilder* mb, const Style& S, Vec3 c, float y0, float yaw) {
  const Part p = part(mb);
  const uint32_t m = 0xF2EDE2, m2 = 0xDCD5C6;
  mb_cylinder(mb, v3(0, y0, 0), 0.42f, 0.3f, 1.3f, 8, m2);                      // robe
  mb_ellipsoid(mb, v3(0, y0 + 1.55f, 0), v3(0.36f, 0.34f, 0.26f), 7, 4, m);       // shoulders and torso
  mb_ellipsoid(mb, v3(0, y0 + 2.08f, 0.02f), v3(0.19f, 0.22f, 0.19f), 6, 4, m);   // head
  mb_ellipsoid(mb, v3(0, y0 + 2.18f, -0.03f), v3(0.21f, 0.12f, 0.2f), 6, 3, 0xC9B98E);   // laurel wreath
  mb_cylinder(mb, v3(0.4f, y0 + 1.5f, 0.05f), 0.08f, 0.07f, 0.55f, 5, m);         // raised arm
  outline(mb, p, 0.04f, S.outline);
  const Part q = part(mb);
  mb_cylinder(mb, v3(0.48f, y0 + 0.35f, 0.05f), 0.035f, 0.035f, 2.4f, 4, 0xB08A40);   // spear
  mb_cylinder(mb, v3(0.48f, y0 + 2.75f, 0.05f), 0.08f, 0.0f, 0.3f, 4, 0xD9B860);
  place(mb, p, c, yaw, 1.0f);
  place(mb, q, c, yaw, 1.0f);
}

// Staircase on the side (sx, sz) of a Maya temple: from the foot (center m0, height y0) to the top
// (m1, y1), w wide, with the steps marked and the balustrades; serpent: Kukulkan's heads at the
// bottom.
void maya_stair(MeshBuilder* mb, const Style& S, Vec3 m0, Vec3 m1, Vec3 side, float w, bool serpent, float yaw) {
  const Vec3 h = side * (0.5f * w);
  const Vec3 up = m1 - m0;
  const Vec3 facing = normalize(cross(side, up));
  quad_f(mb, m0 - h, m0 + h, m1 + h, m1 - h, facing.y < 0.0f ? facing * -1.0f : facing, lighten(S.wall_top, -0.02f));
  unlit(mb, true);
  const int ns = 9;
  for (int k = 1; k < ns; ++k) {
    const float t = (float)k / (float)ns;
    const Vec3 a = m0 + up * t + v3(0, 0.012f, 0), b = m0 + up * (t + 0.035f) + v3(0, 0.012f, 0);
    quad_f(mb, a - h * 0.96f, a + h * 0.96f, b + h * 0.96f, b - h * 0.96f, v3(0, 1, 0), S.wall_dark);
  }
  unlit(mb, false);
  for (int k = -1; k <= 1; k += 2) {   // balustrades
    const Vec3 e0 = m0 + h * (float)k, e1 = m1 + h * (float)k, o = side * (0.14f * (float)k);
    quad_f(mb, e0 + v3(0, 0.12f, 0), e1 + v3(0, 0.12f, 0), e1 + o + v3(0, 0.12f, 0), e0 + o + v3(0, 0.12f, 0), v3(0, 1, 0), S.wall_trim);
    quad_f(mb, e0 + o, e1 + o, e1 + o + v3(0, 0.12f, 0), e0 + o + v3(0, 0.12f, 0), side * (float)k, S.wall);
    if (serpent) serpent_head(mb, S, e0 + o * 0.5f, yaw, 0.62f);
  }
}

// El Castillo (Chichen Itza), on top of a large wall block: tiers, staircases in the middle of the
// visible sides (south with the serpent heads, east, west) and the temple on top with the doors.
void el_castillo(MeshBuilder* mb, const Style& S, float x0, float z0, float x1, float z1) {
  const Part p = part(mb);
  const float w = x1 - x0, d = z1 - z0, sh = fminf(w, d);
  const int tiers = 5;
  const float th = 0.62f, step_in = sh * 0.075f;
  float y = 0.7f;
  for (int k = 0; k < tiers; ++k) {
    const float e = 0.1f + step_in * (float)k;
    tier(mb, x0 + e, z0 + e, x1 - e, z1 - e, 0.07f, y, y + th, lighten(S.wall, (k & 1) ? -0.13f : -0.07f), S.wall_top);
    y += th;
  }
  const float et = 0.1f + step_in * (float)(tiers - 1) + 0.07f;   // edge of the top level
  const float xm = 0.5f * (x0 + x1), zm = 0.5f * (z0 + z1), sw = 0.24f * sh;
  maya_stair(mb, S, v3(xm, 0.7f, z1 + 0.05f), v3(xm, y, z1 - et), v3(1, 0, 0), sw, true, 0.0f);
  maya_stair(mb, S, v3(x1 + 0.05f, 0.7f, zm), v3(x1 - et, y, zm), v3(0, 0, 1), sw, false, 0.0f);
  maya_stair(mb, S, v3(x0 - 0.05f, 0.7f, zm), v3(x0 + et, y, zm), v3(0, 0, -1), sw, false, 0.0f);
  // temple on top: body, frieze, roof
  const float tw = 0.36f * w, td = 0.36f * d;
  obox(mb, v3(xm - 0.5f * tw, y, zm - 0.5f * td), v3(xm + 0.5f * tw, y + 0.95f, zm + 0.5f * td), 0.0f, S.wall, S.outline, 0.0f);
  box5(mb, v3(xm - 0.5f * tw - 0.06f, y + 0.95f, zm - 0.5f * td - 0.06f), v3(xm + 0.5f * tw + 0.06f, y + 1.25f, zm + 0.5f * td + 0.06f), S.wall_band);
  box5(mb, v3(xm - 0.5f * tw - 0.1f, y + 1.25f, zm - 0.5f * td - 0.1f), v3(xm + 0.5f * tw + 0.1f, y + 1.36f, zm + 0.5f * td + 0.1f), S.wall_trim);
  outline(mb, p, 0.05f, S.outline);
  unlit(mb, true);   // three doors facing south and the fret on the frieze
  for (int k = -1; k <= 1; ++k) {
    const float xc = xm + (float)k * tw * 0.3f, hw = k ? 0.12f : 0.18f;
    quad_f(mb, v3(xc - hw, y + 0.02f, zm + 0.5f * td + 0.005f), v3(xc + hw, y + 0.02f, zm + 0.5f * td + 0.005f),
           v3(xc + hw, y + 0.72f, zm + 0.5f * td + 0.005f), v3(xc - hw, y + 0.72f, zm + 0.5f * td + 0.005f), v3(0, 0, 1), 0x2A2420);
  }
  for (float x = xm - 0.5f * tw; x < xm + 0.5f * tw - 0.2f; x += 0.4f)
    quad_f(mb, v3(x, y + 1.02f, zm + 0.5f * td + 0.065f), v3(x + 0.2f, y + 1.02f, zm + 0.5f * td + 0.065f), v3(x + 0.2f, y + 1.18f, zm + 0.5f * td + 0.065f),
           v3(x, y + 1.18f, zm + 0.5f * td + 0.065f), v3(0, 0, 1), S.wall_band2);
  unlit(mb, false);
}

// Small Maya temple on top of a small block: two tiers, the temple with the columns in front (to
// the south) and the crest on the roof.
void maya_temple(MeshBuilder* mb, const Style& S, float x0, float z0, float x1, float z1, uint32_t h) {
  const Part p = part(mb);
  const float w = x1 - x0, d = z1 - z0;
  tier(mb, x0 + 0.08f, z0 + 0.08f, x1 - 0.08f, z1 - 0.08f, 0.06f, 0.7f, 1.25f, S.wall, S.wall_top);
  const float xm = 0.5f * (x0 + x1), zm = 0.5f * (z0 + z1), y = 1.25f;
  const float tw = w - 0.6f, td = d - 0.7f;
  obox(mb, v3(xm - 0.5f * tw, y, zm - 0.5f * td - 0.05f), v3(xm + 0.5f * tw, y + 0.9f, zm + 0.5f * td - 0.25f), 0.0f, S.wall, S.outline, 0.0f);
  box5(mb, v3(xm - 0.5f * tw - 0.08f, y + 0.9f, zm - 0.5f * td - 0.13f), v3(xm + 0.5f * tw + 0.08f, y + 1.18f, zm + 0.5f * td + 0.08f), S.wall_band);
  box5(mb, v3(xm - 0.5f * tw - 0.12f, y + 1.18f, zm - 0.5f * td - 0.17f), v3(xm + 0.5f * tw + 0.12f, y + 1.28f, zm + 0.5f * td + 0.12f), S.wall_trim);
  // portico columns (between the body and the south edge)
  const int nc = w >= 3.5f ? 4 : 2;
  for (int k = 0; k < nc; ++k) {
    const float xc = xm - 0.5f * tw + 0.15f + (tw - 0.3f) * (float)k / (float)(nc - 1);
    mb_box(mb, v3(xc - 0.09f, y, zm + 0.5f * td - 0.05f), v3(xc + 0.09f, y + 0.9f, zm + 0.5f * td + 0.08f), S.rock);
  }
  if ((h & 3u) != 0) box5(mb, v3(xm - 0.25f * tw, y + 1.28f, zm - 0.06f), v3(xm + 0.25f * tw, y + 1.75f, zm + 0.06f), S.wall_top);   // crest
  outline(mb, p, 0.045f, S.outline);
  unlit(mb, true);
  quad_f(mb, v3(xm - 0.2f, y + 0.02f, zm + 0.5f * td - 0.245f), v3(xm + 0.2f, y + 0.02f, zm + 0.5f * td - 0.245f),
         v3(xm + 0.2f, y + 0.7f, zm + 0.5f * td - 0.245f), v3(xm - 0.2f, y + 0.7f, zm + 0.5f * td - 0.245f), v3(0, 0, 1), 0x2A2420);
  unlit(mb, false);
  maya_stair(mb, S, v3(xm, 0.7f, z1 + 0.05f), v3(xm, y, z1 - 0.14f), v3(1, 0, 0), fminf(1.0f, 0.4f * w), false, 0.0f);
}

void piramidi_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 3 && r.bh >= 3) {
    pyramid(mb, r.mid + v3(0, 0.55f, 0), 0.5f * (r.x1 - r.x0) - 0.18f, 0.5f * (r.z1 - r.z0) - 0.18f, 0.66f * r.shortest + 0.4f,
            S.wall, 0xF2C94C, 0.12f, S.outline, 0.05f);
  } else {
    obelisk(mb, S, r.mid, 0.55f, 2.6f + 0.6f * r.shortest, 0.42f, 0xC98B73);
  }
}
void chichen_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  if (r.bw >= 5 && r.bh >= 5) el_castillo(mb, S, r.x0, r.z0, r.x1, r.z1);
  else maya_temple(mb, S, r.x0, r.z0, r.x1, r.z1, hash2(r.bx, r.bz, 9));
}
void muraglia_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) {
  watch_tower(mb, S, r.x0, r.z0, r.x1, r.z1, r.bw >= 3 && r.bh >= 3);
}
void colosseo_piece(MeshBuilder* mb, const Style& S, const BlockRect& r) { statue(mb, S, r.mid, 0.9f, 0.3f * hs(r.bx, r.bz, 3)); }

// --- edges of walls and platforms -----------------------------------------------------------------

void piramidi_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.04f, ybot);
  pf_seg(p, 0.04f, 0.22f, S.wall);
  pf_seg(p, 0.05f, 0.24f, S.wall_dark);
  pf_seg(p, 0.05f, 1.06f, S.wall);
  pf_seg(p, 0.06f, 1.08f, S.wall_dark);
  pf_seg(p, 0.06f, 1.24f, S.wall_band);
  pf_seg(p, 0.05f, 1.26f, S.wall_dark);
  pf_seg(p, 0.05f, 1.34f, S.wall);
  pf_seg(p, 0.12f, 1.47f, S.wall_trim);
  pf_seg(p, 0.12f, 1.53f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.12f, ybot, yh);
}
void chichen_wall(Profile* p, const Style& S, float ybot, float yh) {
  // Maya wall: battered base, smooth body, painted frieze between two cornices (the stepped
  // fret is drawn by wall_dressing), protruding top cornice
  pf_pt(p, 0.13f, ybot);
  pf_seg(p, 0.13f, 0.14f, S.wall_dark);
  pf_seg(p, 0.06f, 0.52f, S.wall);
  pf_seg(p, 0.06f, 0.56f, S.wall_line, true);
  pf_seg(p, 0.05f, 0.92f, lighten(S.wall, 0.04f));
  pf_seg(p, 0.08f, 0.96f, S.wall_trim);
  pf_seg(p, 0.08f, 1.00f, S.wall_trim);
  pf_seg(p, 0.07f, 1.30f, S.wall_band);
  pf_seg(p, 0.10f, 1.34f, S.wall_trim);
  pf_seg(p, 0.10f, 1.40f, S.wall_trim);
  pf_seg(p, 0.06f, 1.44f, S.wall_line, true);
  pf_seg(p, 0.06f, 1.54f, S.wall);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.13f, ybot, yh);
}
void muraglia_wall(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.06f, ybot);
  pf_seg(p, 0.06f, 0.36f, S.wall_dark);
  pf_seg(p, 0.05f, 0.38f, S.wall_line, true);
  pf_seg(p, 0.05f, 0.76f, S.wall);
  pf_seg(p, 0.05f, 0.78f, S.wall_line, true);
  pf_seg(p, 0.05f, 1.16f, S.wall);
  pf_seg(p, 0.07f, 1.20f, S.wall_line);
  pf_seg(p, 0.07f, 1.30f, S.wall_trim);
  pf_seg(p, 0.0f, 1.33f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall);
  pf_hull(p, 0.045f, S.outline, 0.07f, ybot, yh);
}
void muraglia_plat(Profile* p, const Style& S, float ybot, float yh) {   // wall walk: bricks and a low curb on the edges
  pf_pt(p, 0.05f, ybot);
  pf_seg(p, 0.05f, 0.24f, S.wall_dark);
  pf_seg(p, 0.05f, 0.26f, S.wall_line, true);
  pf_seg(p, 0.05f, 0.52f, S.plat_side);
  pf_seg(p, 0.05f, 0.54f, S.wall_line, true);
  pf_seg(p, 0.05f, yh + 0.13f, S.plat_side);
  pf_seg(p, -0.11f, yh + 0.13f, S.wall_trim);
  pf_seg(p, -0.11f, yh, lighten(S.plat_side, -0.08f));
  pf_hull(p, 0.04f, S.outline, 0.05f, ybot, yh + 0.13f);
}
void chichen_plat(Profile* p, const Style& S, float ybot, float yh) {    // tiered platform: a low step, then the wall up to the top
  pf_pt(p, 0.16f, ybot);
  pf_seg(p, 0.16f, 0.34f, S.plat_side);
  pf_seg(p, 0.17f, 0.38f, S.plat_trim);
  pf_seg(p, 0.04f, 0.38f, S.plat_top);
  pf_seg(p, 0.04f, 0.42f, S.wall_line, true);
  pf_seg(p, 0.035f, 0.74f, lighten(S.plat_side, 0.05f));
  pf_seg(p, 0.07f, 0.78f, S.plat_trim);
  pf_seg(p, 0.0f, yh, S.plat_top);
  pf_hull(p, 0.04f, S.outline, 0.17f, ybot, yh);
}

void muraglia_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  if (inner) {
    // towards the map a low, continuous parapet
    const Vec3 a = p0 - n * 0.16f, b = p1 - n * 0.02f;
    box5(mb, v3(fminf(a.x, b.x), WALL_H - 0.02f, fminf(a.z, b.z)), v3(fmaxf(a.x, b.x), WALL_H + 0.16f, fmaxf(a.z, b.z)), S.wall_trim);
    // and now and then a turret on top of the border wall (only cosmetic: nobody climbs the wall)
    for (float t = 3.5f; t < len - 1.0f; t += 9.0f) {
      const Vec3 c = p0 + u * t - n * 0.5f;
      if (fabsf(fmodf(fabsf(c.x) * 0.37f + fabsf(c.z) * 0.61f, 1.0f)) > 0.8f) continue;
      const Part q = part(mb);
      mb_box(mb, v3(-0.62f, WALL_H - 0.05f, -0.62f), v3(0.62f, WALL_H + 0.9f, 0.62f), lighten(S.wall, 0.04f));
      box5(mb, v3(-0.68f, WALL_H + 0.9f, -0.68f), v3(0.68f, WALL_H + 1.0f, 0.68f), S.wall_trim);
      pyramid(mb, v3(0, WALL_H + 1.0f, 0), 0.85f, 0.85f, 0.6f, S.gate_dark, lighten(S.gate_dark, 0.1f), 0.25f, 0, 0.0f);
      place(mb, q, c, 0.0f, 1.0f);
      outline(mb, q, 0.04f, S.outline);
    }
    return;
  }
  // merlons with the loopholes on the outer side (and on both sides of the walls inside the map)
  const int nm = (int)(len / 0.7f + 0.5f);
  if (nm < 1) return;
  const float step = len / (float)nm;
  for (int i = 0; i < nm; ++i) {
    const Vec3 c = p0 + u * (step * ((float)i + 0.5f)) - n * 0.1f;
    const float ex = fabsf(u.x) * 0.19f + fabsf(n.x) * 0.09f, ez = fabsf(u.z) * 0.19f + fabsf(n.z) * 0.09f;
    box5(mb, v3(c.x - ex, WALL_H - 0.02f, c.z - ez), v3(c.x + ex, WALL_H + 0.32f, c.z + ez), (i & 1) ? S.wall : lighten(S.wall, 0.05f));
  }
}
void piramidi_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  if (n.z <= 0.5f) return;
  // Vertical joints of the blocks, staggered per course, on the visible side.
  unlit(mb, true);
  for (int row = 0; row < 2; ++row) {
    const float y0 = row ? 0.26f : 0.66f, y1 = row ? 0.64f : 1.04f;
    const float ph = row ? 0.0f : 0.55f;
    for (float t = ph + 0.35f; t < len - 0.1f; t += 1.1f) {
      const Vec3 c = p0 + u * t + n * 0.062f;
      quad_f(mb, c + v3(0, y0, 0), c + u * 0.035f + v3(0, y0, 0), c + u * 0.035f + v3(0, y1, 0), c + v3(0, y1, 0), n, S.wall_dark);
    }
  }
  unlit(mb, false);
}
void chichen_wall_dressing(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n, Vec3 u, float len, bool inner) {
  if (n.z <= 0.5f) return;
  // Stepped fret on the painted frieze, on the visible side: for every half meter a red step
  // (low, up, high) on the blue background.
  unlit(mb, true);
  const int nu = (int)(len / 0.52f);
  const float st = nu > 0 ? len / (float)nu : len;
  for (int k = 0; k < nu; ++k) {
    const Vec3 c = p0 + u * (st * (float)k + 0.06f) + n * 0.074f;
    auto bar = [&](float t0, float t1, float y0, float y1) {
      quad_f(mb, c + u * t0 + v3(0, y0, 0), c + u * t1 + v3(0, y0, 0), c + u * t1 + v3(0, y1, 0), c + u * t0 + v3(0, y1, 0), n, S.wall_band2);
    };
    bar(0.0f, 0.30f, 1.04f, 1.10f);
    bar(0.24f, 0.30f, 1.10f, 1.26f);
    bar(0.24f, 0.46f, 1.20f, 1.26f);
  }
  unlit(mb, false);
}

// Lianas hanging down the visible wall of the cenote (towards south): slightly crooked green strips.
void lianas(MeshBuilder* mb, const Style& S, Vec3 p0, Vec3 p1, Vec3 n) {
  if (n.z < 0.5f) return;
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.3f) return;
  const Vec3 u = d * (1.0f / len);
  int k = 0;
  for (float t = 0.2f + 0.3f * hf((int)(p0.x * 7.0f), (int)(p0.z * 7.0f), 1); t < len - 0.1f; t += 0.45f + 0.4f * hf(k, (int)(p0.z * 5.0f), 2), ++k) {
    const float l = 0.9f + 1.0f * hf(k, (int)(p0.x * 5.0f), 3), w = 0.07f + 0.04f * hf(k, 1, 4);
    const Vec3 a = p0 + u * t + n * 0.012f, b = a + u * (0.08f * hs(k, 2, 5)) + v3(0, -0.5f * l, 0);
    const Vec3 c = b + u * (0.06f * hs(k, 3, 6)) + v3(0, -0.5f * l, 0);
    const uint32_t col = (k & 1) ? 0x4E9E3E : 0x3E8A34;
    quad_f(mb, a - u * w + v3(0, 0.02f, 0), a + u * w + v3(0, 0.02f, 0), b + u * w, b - u * w, n, col);
    quad_f(mb, b - u * w, b + u * w, c + u * (w * 0.5f), c - u * (w * 0.5f), n, lighten(col, -0.08f));
    tri_f(mb, b + u * w, b + u * (w + 0.12f) + v3(0, 0.08f, 0), b + u * w + v3(0, -0.1f, 0), n, 0x4FA040);   // a leaf
  }
}

// --- distant landscapes ---------------------------------------------------------------------------

void desert_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  // Low dunes on the strip (away from the walls) and the ones seen by the menus and the map's end.
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 7.0f + 2.5f * hs(gx, gz, 501), z = cz + (float)gz * 7.0f + 2.5f * hs(gx, gz, 502);
      const float d = out_dist(x, z);
      const float rx = 3.0f + 2.5f * hf(gx, gz, 503), rz = 1.8f + 1.2f * hf(gx, gz, 504);
      if (d < rx + 2.5f || d > 70.0f || hf(gx, gz, 505) > 0.55f) continue;
      const float s = d > 14.0f ? 1.6f : 1.0f;
      if (!shown(x, z, rx * s)) continue;
      MeshBuilder* mb = scene_mb(x, z);
      dome(mb, v3(x, 0.0f, z), rx * s, (0.55f + 0.7f * hf(gx, gz, 506)) * s, rz * s, 9, 2, lighten(S.out, hs(gx, gz, 507) * 0.03f));
    }
  // The three great pyramids to the south (seen from the character selection).
  const float zs = cz + hz;
  struct Pyr { float x, z, half, h; };
  const Pyr P[3] = { { cx - 22.0f, zs + 58.0f, 17.0f, 21.0f }, { cx + 14.0f, zs + 72.0f, 15.0f, 19.0f }, { cx + 40.0f, zs + 52.0f, 8.0f, 10.0f } };
  for (int k = 0; k < 3; ++k) {
    if (!far_seen(P[k].x, P[k].z, P[k].half)) continue;
    MeshBuilder* mb = scene_mb(P[k].x, P[k].z);
    pyramid(mb, v3(P[k].x, 0.0f, P[k].z), P[k].half, P[k].half, P[k].h, S.wall, k == 1 ? 0xF4E6C4 : S.wall_top, k == 1 ? 0.2f : 0.08f, S.outline, 0.12f);
  }
  // Sparse palms on the strip and in the menus.
  for (int gz = -16; gz <= 16; ++gz)
    for (int gx = -10; gx <= 10; ++gx) {
      const float x = cx + (float)gx * 3.2f + 1.2f * hs(gx, gz, 511), z = cz + (float)gz * 3.2f + 1.2f * hs(gx, gz, 512);
      const float d = out_dist(x, z);
      if (d < 3.0f || d > 40.0f || hf(gx, gz, 513) > 0.035f || !shown(x, z, 2.0f)) continue;
      palm(scene_mb(x, z), S, v3(x, 0.0f, z), 1.1f + 0.4f * hf(gx, gz, 514), hash2(gx, gz, 515), false);
    }
}

// Yucatan jungle (Chichen Itza): a dense and cheap band of round canopies (domes in three greens,
// without outlines) on the strip around the map, with a few taller ceibas poking out.
// Beyond 22 m nothing is needed: from the menus (low camera) the near canopy covers all the rest.
void jungle_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  static const uint32_t CAN[3] = { 0x3E8E3C, 0x337E35, 0x4A9C42 };
  for (int gz = -20; gz <= 20; ++gz)
    for (int gx = -12; gx <= 12; ++gx) {
      const float x = cx + (float)gx * 4.4f + 1.6f * hs(gx, gz, 701), z = cz + (float)gz * 4.4f + 1.6f * hs(gx, gz, 702);
      const float d = out_dist(x, z);
      const float r = 2.6f + 1.5f * hf(gx, gz, 703);
      if (d < r * 0.55f + 1.4f || d > 22.0f || !shown(x, z, r)) continue;
      const float hgt = (d < 4.0f ? 1.6f : 2.4f) + 1.4f * hf(gx, gz, 704);
      MeshBuilder* mb = scene_mb(x, z);
      dome(mb, v3(x, 0.0f, z), r, hgt, r * (0.85f + 0.2f * hf(gx, gz, 705)), 7, 2, CAN[hash2(gx, gz, 706) % 3u]);
      if (hf(gx, gz, 707) < 0.12f && d > 5.0f) {   // ceiba poking out above the canopy
        const Vec3 t = v3(x + 0.8f * hs(gx, gz, 708), hgt + 1.6f, z);
        pipe(mb, v3(t.x, hgt - 0.5f, t.z), t, 0.18f, 0.14f, 4, S.trunk);
        mb_ellipsoid(mb, t + v3(0, 0.25f, 0), v3(2.2f, 0.6f, 2.0f), 7, 2, CAN[(hash2(gx, gz, 709) + 1u) % 3u]);
      }
    }
}

// Height of the Muraglia's distant hills (also to rest the wall on them).
struct Hill { float x, z, rx, h, rz; };
Hill g_hill[24];
int g_nhill;
float hills_h(float x, float z) {
  float best = 0.0f;
  for (int k = 0; k < g_nhill; ++k) {
    const float h = dome_h(v3(g_hill[k].x, 0.0f, g_hill[k].z), g_hill[k].rx, g_hill[k].h, g_hill[k].rz, x, z);
    if (h > best) best = h;
  }
  return best;
}

void wall_far(const Style& S) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  // Low near hills (the Muraglia runs over them) and large distant ones: only the visible ones.
  g_nhill = 0;
  for (int k = 0; k < 14 && g_nhill < 24; ++k) {
    const float a = D_TWO_PI * (float)k / 14.0f + 0.2f * hs(k, 1, 531);
    Hill& h = g_hill[g_nhill++];
    h.x = cx + (hx + 25.0f) * d_cos(a);
    h.z = cz + (hz + 27.0f) * d_sin(a);
    h.rx = 13.0f + 6.0f * hf(k, 3, 533);
    h.rz = 9.0f + 4.0f * hf(k, 4, 534);
    h.h = 2.2f + 2.4f * hf(k, 5, 535);
  }
  for (int k = 0; k < 10 && g_nhill < 24; ++k) {
    const float a = D_TWO_PI * (float)k / 10.0f + 0.3f;
    Hill& h = g_hill[g_nhill++];
    h.x = cx + (hx + 62.0f) * d_cos(a);
    h.z = cz + (hz + 62.0f) * d_sin(a);
    h.rx = 22.0f + 8.0f * hf(k, 6, 536);
    h.rz = 16.0f + 6.0f * hf(k, 7, 537);
    h.h = 9.0f + 8.0f * hf(k, 8, 538);
  }
  for (int k = 0; k < g_nhill; ++k) {
    const Hill& h = g_hill[k];
    if (!shown(h.x, h.z, fmaxf(h.rx, h.rz) * 0.8f)) continue;
    MeshBuilder* mb = scene_mb(h.x, h.z);
    dome(mb, v3(h.x, 0.0f, h.z), h.rx, h.h, h.rz, 12, 3, k & 1 ? 0x7DB357 : 0x8BBE5E);
  }
  // The Muraglia winding over the hills to the south, with the towers (seen from the menus).
  Vec3 prev = v3(0, 0, 0);
  const int n = 16;
  for (int i = 0; i <= n; ++i) {
    const float t = (float)i / (float)n;
    const float x = cx - 70.0f + 140.0f * t, z = cz + hz + 27.0f + 6.0f * d_sin(t * 7.0f);
    const Vec3 cur = v3(x, hills_h(x, z), z);
    if (i > 0 && far_seen(0.5f * (prev.x + cur.x), 0.5f * (prev.z + cur.z), 6.0f)) {
      const Vec3 m = (prev + cur) * 0.5f;
      const Vec3 d = cur - prev;
      const float len = sqrtf(d.x * d.x + d.z * d.z);
      MeshBuilder* mb = scene_mb(m.x, m.z);
      const Part p = part(mb);
      box5(mb, v3(-0.5f * len - 0.1f, -1.2f, -0.9f), v3(0.5f * len + 0.1f, 2.5f, 0.9f), S.wall);
      outline(mb, p, 0.1f, S.outline);
      for (int q = 0; q < 2; ++q) box5(mb, v3(-0.5f * len + (float)q * len * 0.5f + 0.4f, 2.5f, 0.45f), v3(-0.5f * len + (float)q * len * 0.5f + 1.3f, 3.1f, 0.9f), S.wall_trim);
      const Xform xf = xf_mul(xf_translate(v3(m.x, fminf(prev.y, cur.y), m.z)), xf_rot_y(-d_atan2(d.z, d.x)));
      place_xf(mb, p, xf);
      if (i % 4 == 0) {
        const Part q2 = part(mb);
        box5(mb, v3(-1.8f, -1.2f, -1.8f), v3(1.8f, 4.6f, 1.8f), lighten(S.wall, 0.04f));
        pyramid(mb, v3(0, 4.6f, 0), 2.0f, 2.0f, 1.5f, S.gate_dark, S.gate_dark, 0.0f, 0, 0.0f);
        place(mb, q2, v3(cur.x, cur.y, cur.z), 0.0f, 1.0f);
        outline(mb, q2, 0.1f, S.outline);
      }
    }
    prev = cur;
  }
  // Fog between the hills, and sparse pines.
  for (int k = 0; k < 10; ++k) {
    const float a = D_TWO_PI * (float)k / 10.0f + 0.4f;
    const float x = cx + (hx + 40.0f) * d_cos(a), z = cz + (hz + 36.0f) * d_sin(a);
    if (!far_seen(x, z, 14.0f)) continue;
    MeshBuilder* mb = scene_mb(x, z);
    unlit(mb, true);
    dome(mb, v3(x, 1.5f, z), 14.0f, 1.2f, 5.0f, 9, 2, 0xEEF3F4);
    unlit(mb, false);
  }
  for (int k = 0; k < 30; ++k) {
    const float a = D_TWO_PI * hf(k, 11, 541), r = 1.0f + 0.5f * hf(k, 12, 542);
    const float x = cx + (hx + 13.0f) * r * d_cos(a), z = cz + (hz + 13.0f) * r * d_sin(a);
    if (!shown(x, z, 1.5f)) continue;
    pine(scene_mb(x, z), S, v3(x, hills_h(x, z) - 0.2f, z), 1.3f + 0.5f * hf(k, 13, 543), hash2(k, 14, 544), false);
  }
}

// Stands and facade of the Colosseo around the arena (ellipse of the arena walls).
void colosseum_far(const Style& S) {
  const Level* L = B.L;
  int x0 = L->W, x1 = -1, z0 = L->H, z1 = -1;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx)
      if (L->cell[cz][cx] == C_WALL && B.blk_at[cz][cx] < 0) {
        if (cx < x0) x0 = cx;
        if (cx > x1) x1 = cx;
        if (cz < z0) z0 = cz;
        if (cz > z1) z1 = cz;
      }
  if (x1 < 0) return;
  const Vec3 a = ccenter(x0, z0), b = ccenter(x1, z1);
  const float ecx = 0.5f * (a.x + b.x), ecz = 0.5f * (a.z + b.z);
  float A = 0.5f * (b.x - a.x) + 0.5f, Bz = 0.5f * (b.z - a.z) + 0.5f;   // outer edge of the wall
  // The ellipse must contain all the arena walls, whatever shape it has (even rectangular).
  float k2 = 1.0f;
  for (int cz = z0; cz <= z1; ++cz)
    for (int cx = x0; cx <= x1; ++cx) {
      if (L->cell[cz][cx] != C_WALL || B.blk_at[cz][cx] >= 0) continue;
      const Vec3 c = ccenter(cx, cz);
      for (int q = 0; q < 4; ++q) {
        const float u = (c.x + ((q & 1) ? 0.5f : -0.5f) - ecx) / A, w = (c.z + ((q & 2) ? 0.5f : -0.5f) - ecz) / Bz;
        if (u * u + w * w > k2) k2 = u * u + w * w;
      }
    }
  const float k = sqrtf(k2) > 1.06f ? sqrtf(k2) - 0.04f : 1.0f;
  A *= k;
  Bz *= k;
  const int N = 56;
  const int TIERS = 6;
  const float depth = 1.45f, rise = 0.85f, base = WALL_H + 0.3f;
  for (int i = 0; i < N; ++i) {
    const float t0 = D_TWO_PI * (float)i / (float)N, t1 = D_TWO_PI * (float)(i + 1) / (float)N;
    const float c0 = d_cos(t0), s0 = d_sin(t0), c1 = d_cos(t1), s1 = d_sin(t1);
    auto P = [&](float extra, float c, float sn, float y) { return v3(ecx + (A + extra) * c, y, ecz + (Bz + extra) * sn); };
    const float xm = ecx + A * d_cos(0.5f * (t0 + t1)), zm = ecz + Bz * d_sin(0.5f * (t0 + t1));
    MeshBuilder* mb = scene_mb(xm + 5.0f * d_cos(0.5f * (t0 + t1)), zm + 5.0f * d_sin(0.5f * (t0 + t1)));
    const Vec3 inward = v3(-(c0 + c1), 0, -(s0 + s1) * A / Bz);
    // podium: ledge above the arena wall, with the parapet
    const float e0 = -0.75f;
    quad_f(mb, P(e0, c0, s0, base), P(e0, c1, s1, base), P(0.9f, c1, s1, base), P(0.9f, c0, s0, base), v3(0, 1, 0), S.wall_top);
    quad_f(mb, P(e0, c0, s0, base - 0.3f), P(e0, c1, s1, base - 0.3f), P(e0, c1, s1, base), P(e0, c0, s0, base), inward, S.wall_band);
    // tiers
    for (int k = 0; k < TIERS; ++k) {
      const float r0 = 0.9f + depth * (float)k, r1 = r0 + depth, y = base + rise * (float)k, yt = y + rise;
      const uint32_t riser = (k & 1) ? S.wall : lighten(S.wall, 0.05f), tread = (k & 1) ? S.wall_top : lighten(S.wall_top, -0.04f);
      quad_f(mb, P(r0, c0, s0, y), P(r0, c1, s1, y), P(r0, c1, s1, yt), P(r0, c0, s0, yt), inward, riser);
      quad_f(mb, P(r0, c0, s0, yt), P(r0, c1, s1, yt), P(r1, c1, s1, yt), P(r1, c0, s0, yt), v3(0, 1, 0), tread);
      // entrances (vomitoria) now and then, on the third row
      if (k == 2 && (i % 4) == 1) {
        unlit(mb, true);
        const Vec3 q0 = P(r0 - 0.01f, c0, s0, y), q1 = P(r0 - 0.01f, c1, s1, y);
        const Vec3 m0 = q0 + (q1 - q0) * 0.28f, m1 = q0 + (q1 - q0) * 0.72f;
        quad_f(mb, m0 + v3(0, 0.05f, 0), m1 + v3(0, 0.05f, 0), m1 + v3(0, rise - 0.05f, 0), m0 + v3(0, rise - 0.05f, 0), inward, 0x3A3026);
        unlit(mb, false);
      }
    }
    // outer wall with the arcades (inner side in bands, cornice on top)
    const float rw = 0.9f + depth * (float)TIERS, yb = base + rise * (float)TIERS, yt = yb + 3.6f;
    quad_f(mb, P(rw, c0, s0, yb), P(rw, c1, s1, yb), P(rw, c1, s1, yt), P(rw, c0, s0, yt), inward, S.wall);
    unlit(mb, true);
    {
      const Vec3 q0 = P(rw - 0.01f, c0, s0, yb), q1 = P(rw - 0.01f, c1, s1, yb);
      const Vec3 m0 = q0 + (q1 - q0) * 0.25f, m1 = q0 + (q1 - q0) * 0.75f;
      quad_f(mb, m0 + v3(0, 0.3f, 0), m1 + v3(0, 0.3f, 0), m1 + v3(0, 1.9f, 0), m0 + v3(0, 1.9f, 0), inward, 0x4A3E32);
    }
    unlit(mb, false);
    quad_f(mb, P(rw - 0.25f, c0, s0, yt), P(rw - 0.25f, c1, s1, yt), P(rw + 0.8f, c1, s1, yt), P(rw + 0.8f, c0, s0, yt), v3(0, 1, 0), S.wall_trim);
    quad_f(mb, P(rw - 0.25f, c0, s0, yt - 0.25f), P(rw - 0.25f, c1, s1, yt - 0.25f), P(rw - 0.25f, c1, s1, yt), P(rw - 0.25f, c0, s0, yt), inward, S.wall_trim);
    // (the outer facade with the arcades is gone: all the cameras are inside the arena)
  }
}

// --- gates ----------------------------------------------------------------------------------------

void piramidi_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  // Cedar leaf with the planks, the painted bands and the bronze straps of the hinges.
  g.box(-0.1f, 0.1f, -0.05f, 1.72f, 0.11f, S.gate_dark, 0.03f, 0.035f);
  g.box(-0.12f, 0.12f, 1.72f, 1.8f, 0.13f, 0xF2C94C, 0.02f, 0.03f);
  g.box(0.06f, len, -0.05f, 1.62f, 0.09f, S.gate, 0.04f, 0.035f);
  for (float s = 0.56f; s < len - 0.2f; s += 0.5f) g.box(s - 0.02f, s + 0.02f, 0.0f, 1.6f, 0.1f, S.gate_dark, 0.0f, 0.0f);
  g.box(0.08f, len - 0.04f, 1.25f, 1.42f, 0.11f, S.wall_band, 0.02f, 0.0f);
  g.box(0.08f, len - 0.04f, 0.25f, 0.38f, 0.11f, S.wall_band2, 0.02f, 0.0f);
  const float strap = fminf(0.6f, len - 0.08f);
  g.box(-0.12f, strap, 0.08f, 0.18f, 0.12f, 0xF2C94C, 0.01f, 0.0f);
  g.box(-0.12f, strap, 1.48f, 1.58f, 0.12f, 0xF2C94C, 0.01f, 0.0f);
  g.box(len - 0.05f, len, -0.05f, 1.63f, 0.1f, S.gate_dark, 0.01f, 0.0f);
}
void chichen_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  const int gi = g.gi, side = g.side;
  // Palisade of pointed stakes tied by two painted crossbars (Maya red and Maya blue), with
  // the jade studs; the hinge post is a log.
  {
    const Part p = part(g.mb);
    pipe(g.mb, g.P(0.0f, -0.1f, 0.0f), g.P(0.0f, 1.66f, 0.0f), 0.12f, 0.12f, 8, S.gate_dark);
    pipe(g.mb, g.P(0.0f, 1.66f, 0.0f), g.P(0.0f, 1.9f, 0.0f), 0.12f, 0.0f, 8, S.gate_dark);
    outline(g.mb, p, 0.03f, S.outline);
  }
  int k = 0;
  for (float s = 0.3f; s < len - 0.1f; s += 0.33f, ++k) {
    const float top = 1.48f + 0.08f * hs(k, gi * 2 + side, 3);
    const uint32_t col = (k & 1) ? S.gate_dark : S.gate;
    g.box(s - 0.14f, s + 0.14f, -0.1f, top, 0.1f, col, 0.05f, 0.03f);
    g.tip(s, top, 0.14f, 0.1f, 0.18f, col, 0.03f);
  }
  g.box(-0.06f, len - 0.02f, 0.32f, 0.46f, 0.14f, S.wall_band2, 0.02f, 0.0f);
  g.box(-0.06f, len - 0.02f, 1.08f, 1.22f, 0.14f, S.wall_band, 0.02f, 0.0f);
  for (float s = 0.6f; s < len - 0.2f; s += 0.6f) g.box(s - 0.05f, s + 0.05f, 1.1f, 1.2f, 0.16f, S.deco1, 0.0f, 0.0f);
}
void muraglia_leaf(const GateLeaf& g) {
  const Style& S = *g.S;
  const float len = g.len;
  // Leaf of the red main gate: rows of gold studs, the door knocker with the ring near the
  // edge where it closes.
  g.box(-0.09f, 0.09f, -0.1f, 1.72f, 0.12f, S.gate_dark, 0.03f, 0.035f);
  g.box(0.05f, len, -0.1f, 1.65f, 0.1f, S.gate, 0.04f, 0.035f);
  for (int row = 0; row < 4; ++row)
    for (float s = 0.32f; s < len - 0.45f; s += 0.32f) {
      const float y = 0.32f + 0.34f * (float)row;
      g.box(s - 0.045f, s + 0.045f, y - 0.045f, y + 0.045f, 0.13f, S.deco1, 0.0f, 0.0f);
    }
  if (len > 0.7f) {
    g.box(len - 0.36f, len - 0.16f, 0.95f, 1.15f, 0.12f, S.deco1, 0.01f, 0.0f);
    g.box(len - 0.35f, len - 0.17f, 0.68f, 0.71f, 0.125f, S.deco1, 0.0f, 0.0f);
    g.box(len - 0.35f, len - 0.32f, 0.68f, 0.9f, 0.125f, S.deco1, 0.0f, 0.0f);
    g.box(len - 0.2f, len - 0.17f, 0.68f, 0.9f, 0.125f, S.deco1, 0.0f, 0.0f);
  }
  g.box(len - 0.035f, len, -0.1f, 1.66f, 0.105f, S.gate_dark, 0.0f, 0.0f);
}

void piramidi_post(MeshBuilder* mb, const Style& S, Vec3 base) {
  // Pink granite obelisk on the wall next to the gate.
  const Part p = part(mb);
  mb_box(mb, v3(-0.46f, 0.0f, -0.52f), v3(0.46f, WALL_H + 0.25f, 0.52f), S.wall_trim);
  taper_box(mb, v3(0, 0, 0), 0.3f, 0.19f, WALL_H + 0.25f, WALL_H + 2.9f, 0xC98B73);
  pyramid(mb, v3(0, WALL_H + 2.9f, 0), 0.19f, 0.19f, 0.32f, 0xF2C94C, 0xF2C94C, 0.5f, 0, 0.0f);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
  const Part q = part(mb);
  box5(mb, v3(-0.47f, WALL_H - 0.05f, -0.53f), v3(0.47f, WALL_H + 0.08f, 0.53f), S.wall_band);
  place(mb, q, base, 0.0f, 1.0f);
}
void chichen_post(MeshBuilder* mb, const Style& S, Vec3 base) {
  // Stone pillar next to the passage, with the painted frieze at the top.
  const Part p = part(mb);
  mb_box(mb, v3(-0.46f, 0.0f, -0.5f), v3(0.46f, 2.05f, 0.5f), S.wall);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
  const Part q = part(mb);
  box5(mb, v3(-0.49f, 1.45f, -0.53f), v3(0.49f, 1.8f, 0.53f), S.wall_band);
  box5(mb, v3(-0.52f, 2.05f, -0.56f), v3(0.52f, 2.16f, 0.56f), S.wall_trim);
  place(mb, q, base, 0.0f, 1.0f);
}
void muraglia_post(MeshBuilder* mb, const Style& S, Vec3 base) {
  // Turret next to the main gate, with a four-sided tiled roof.
  const Part p = part(mb);
  mb_box(mb, v3(-0.62f, 0.0f, -0.62f), v3(0.62f, 2.55f, 0.62f), lighten(S.wall, 0.04f));
  box5(mb, v3(-0.68f, 2.55f, -0.68f), v3(0.68f, 2.68f, 0.68f), S.wall_trim);
  for (int c4 = 0; c4 < 4; ++c4) {
    const float x = (c4 & 1) ? 0.45f : -0.45f, z = (c4 & 2) ? 0.45f : -0.45f;
    mb_box(mb, v3(x - 0.06f, 2.68f, z - 0.06f), v3(x + 0.06f, 3.15f, z + 0.06f), S.gate);
  }
  pyramid(mb, v3(0, 3.15f, 0), 0.95f, 0.95f, 0.75f, S.gate_dark, lighten(S.gate_dark, 0.1f), 0.25f, 0, 0.0f);
  place(mb, p, base, 0.0f, 1.0f);
  outline(mb, p, 0.04f, S.outline);
}
void maya_arch(MeshBuilder* mb, const Style& S, Vec3 mid, float yaw, float span) {
  // Maya corbel arch (false vault): from the two pillars the stones jut out in steps towards the
  // center and close in a triangle with the capstone. Thin and above the gate, which shows
  // underneath.
  const Part p = part(mb);
  const float hw = 0.5f * span, y0 = 2.05f, n = 5.0f, ch = 0.36f;
  for (int k = 0; k < 5; ++k) {
    const float in = hw * (float)(k + 1) / (n + 0.6f), out = hw + 0.9f - 0.42f * (float)k;
    const float ya = y0 + ch * (float)k, yb = ya + ch;
    for (int sd = -1; sd <= 1; sd += 2) {
      const float a = (float)sd * out, b = (float)sd * (hw - in);
      mb_box(mb, v3(fminf(a, b), ya, -0.24f), v3(fmaxf(a, b), yb, 0.24f), (k & 1) ? S.wall : lighten(S.wall, 0.04f));
    }
  }
  const float yk = y0 + ch * 5.0f;
  mb_box(mb, v3(-0.42f * hw - 0.25f, yk - 0.02f, -0.27f), v3(0.42f * hw + 0.25f, yk + 0.3f, 0.27f), S.wall_trim);
  mb_box(mb, v3(-0.42f * hw - 0.15f, yk + 0.06f, -0.29f), v3(0.42f * hw + 0.15f, yk + 0.24f, 0.29f), S.wall_band2);
  place(mb, p, mid, yaw, 1.0f);
  outline(mb, p, 0.04f, S.outline);
}
void muraglia_beam(MeshBuilder* mb, const Style& S, Vec3 mid, float yaw, float span) {
  // red beam with the sign between the two turrets
  const Part p = part(mb);
  mb_box(mb, v3(-0.5f * span - 0.1f, 2.25f, -0.1f), v3(0.5f * span + 0.1f, 2.45f, 0.1f), S.gate);
  mb_box(mb, v3(-0.42f, 2.05f, -0.12f), v3(0.42f, 2.62f, 0.12f), S.gate_dark);
  place(mb, p, mid, yaw, 1.0f);
  outline(mb, p, 0.035f, S.outline);
  const Part q = part(mb);
  mb_box(mb, v3(-0.3f, 2.17f, -0.13f), v3(0.3f, 2.5f, 0.13f), S.deco1);
  // two red lanterns hanging from the beam
  for (int k = 0; k < 2; ++k) {
    const float x = (k ? 1.0f : -1.0f) * (0.5f * span - 0.45f);
    mb_cylinder(mb, v3(x, 1.95f, 0.0f), 0.015f, 0.015f, 0.3f, 3, 0x2A2622);
    mb_ellipsoid(mb, v3(x, 1.82f, 0.0f), v3(0.17f, 0.21f, 0.17f), 6, 4, S.deco0);
    mb_cylinder(mb, v3(x, 1.99f, 0.0f), 0.08f, 0.08f, 0.04f, 6, S.deco1);
    mb_cylinder(mb, v3(x, 1.6f, 0.0f), 0.08f, 0.08f, 0.04f, 6, S.deco1);
  }
  place(mb, q, mid, yaw, 1.0f);
}

// --- moving objects -------------------------------------------------------------------------------

void papyrus(MeshBuilder* mb, const Style& S) {
  // papyrus: smooth stems and the umbrella tuft on top
  Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.46f, 0.16f, 0.46f, 7, 1, 0x557F2E);
  outline(mb, p, 0.03f, 0x24360F);
  for (int k = 0; k < 9; ++k) {
    const float a = 2.4f * (float)k, rr = 0.06f + 0.32f * (float)((k * 7) % 5) / 4.0f;
    const float x = rr * d_cos(a), z = rr * d_sin(a), hg = 1.05f + 0.3f * (float)((k * 3) % 4) / 3.0f;
    const Vec3 b = v3(x, 0.05f, z), t = v3(x + 0.1f * d_cos(a), hg, z + 0.1f * d_sin(a));
    const Vec3 sd = v3(-d_sin(a), 0, d_cos(a)) * 0.028f;
    tri_f(mb, b - sd, b + sd, t, v3(d_cos(a), 0.1f, d_sin(a)), 0x5E9A33);
    tri_f(mb, b - sd, t, b + sd, v3(-d_cos(a), 0.1f, -d_sin(a)), 0x4A7E28);
    for (int f = 0; f < 4; ++f) {
      const float fa = a + D_TWO_PI * (float)f / 4.0f + 0.4f;
      const Vec3 e = t + v3(0.2f * d_cos(fa), 0.07f, 0.2f * d_sin(fa));
      const Vec3 sd2 = v3(-d_sin(fa), 0, d_cos(fa)) * 0.07f;
      tri_f(mb, t, e + sd2, e - sd2, v3(0, 1, 0), (f & 1) ? 0x9ACD52 : 0x86BC44);
    }
  }
}
void bamboo(MeshBuilder* mb, const Style& S) {
  // bamboo: canes with the nodes and the leaves on top
  Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.45f, 0.14f, 0.45f, 7, 1, 0x4E7E30);
  outline(mb, p, 0.03f, 0x1E3A12);
  for (int k = 0; k < 5; ++k) {
    const float a = 2.5f * (float)k + 0.4f, rr = 0.1f + 0.25f * (float)((k * 5) % 4) / 3.0f;
    const float x = rr * d_cos(a), z = rr * d_sin(a), hg = 1.3f + 0.35f * (float)((k * 3) % 4) / 3.0f;
    pipe(mb, v3(x, 0.0f, z), v3(x + 0.05f * d_cos(a), hg, z + 0.05f * d_sin(a)), 0.05f, 0.04f, 4, (k & 1) ? 0x7CB84A : 0x6AA63E);
    pipe(mb, v3(x, 0.55f, z), v3(x, 0.6f, z), 0.06f, 0.06f, 4, 0x4E8A30);
    for (int f = 0; f < 2; ++f) {
      const float fa = a + 2.2f * (float)f + 0.6f;
      frond(mb, v3(x, hg - 0.08f, z), v3(x + 0.42f * d_cos(fa), hg - 0.3f, z + 0.42f * d_sin(fa)), 0.08f, 0.05f, 0x7AB84E, 0x62A23E);
    }
  }
}
void ferns(MeshBuilder* mb, const Style& S) {
  // jungle ferns: long fronds that open out from the center and droop
  Part p = part(mb);
  dome(mb, v3(0, 0, 0), 0.4f, 0.16f, 0.4f, 7, 1, 0x2E7A32);
  outline(mb, p, 0.03f, 0x123A16);
  for (int k = 0; k < 9; ++k) {
    const float a = 2.4f * (float)k + 0.3f, l = 0.62f + 0.18f * (float)((k * 5) % 3) / 2.0f;
    const Vec3 base = v3(0.05f * d_cos(a), 0.12f, 0.05f * d_sin(a));
    const Vec3 tip = v3(l * d_cos(a), 0.55f + 0.25f * (float)((k * 3) % 4) / 3.0f, l * d_sin(a));
    frond(mb, base, tip, 0.12f, 0.32f, (k & 1) ? 0x3E9A3A : 0x4FAE44, (k & 1) ? 0x2E8430 : 0x3E9A3A);
  }
}
void maya_vase(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  // Maya vase of painted terracotta: wide belly, low neck, cream and black bands (jade green
  // with the talisman)
  const uint32_t clay = S.deco0, dark = mix(S.deco0, 0x000000, 0.3f);
  Part p = part(mb);
  mb_ellipsoid(mb, v3(0, 0.4f, 0), v3(0.42f, 0.4f, 0.42f), 8, 4, clay);
  pipe(mb, v3(0, 0.0f, 0), v3(0, 0.08f, 0), 0.2f, 0.26f, 8, dark);
  pipe(mb, v3(0, 0.74f, 0), v3(0, 0.9f, 0), 0.26f, 0.3f, 8, clay);
  outline(mb, p, 0.035f, 0x3A1E10);
  pipe(mb, v3(0, 0.46f, 0), v3(0, 0.6f, 0), 0.43f, 0.405f, 8, tal ? mark : 0xEAD9B0);
  pipe(mb, v3(0, 0.6f, 0), v3(0, 0.65f, 0), 0.405f, 0.385f, 8, 0x2A1E16);
  pipe(mb, v3(0, 0.86f, 0), v3(0, 0.91f, 0), 0.305f, 0.31f, 8, 0x2A1E16);
  if (tal) {
    unlit(mb, true);
    mb_disc(mb, v3(0, 0.88f, 0), 0.2f, 7, mark);
    unlit(mb, false);
  }
}
void lacquered_crate(MeshBuilder* mb, const Style& S, bool tal) {
  const uint32_t mark = CRATE_MARK;
  // red-lacquered wooden crate, dark corners and a plaque (jade green with the talisman)
  Part p = part(mb);
  mb_bevel_box(mb, v3(-0.45f, 0.0f, -0.45f), v3(0.45f, 0.92f, 0.45f), 0.05f, 0xB8432F);
  outline(mb, p, 0.035f, 0x2A0E08);
  for (int k = 0; k < 2; ++k) {
    const float y = k ? 0.72f : 0.12f;
    mb_box(mb, v3(-0.465f, y, -0.465f), v3(0.465f, y + 0.08f, 0.465f), 0x3A2A22);
  }
  box5(mb, v3(-0.13f, 0.34f, 0.455f), v3(0.13f, 0.58f, 0.478f), tal ? mark : 0xE8B53A);
  box5(mb, v3(-0.13f, 0.34f, -0.478f), v3(0.13f, 0.58f, -0.455f), tal ? mark : 0xE8B53A);
  if (tal) {
    unlit(mb, true);
    quad_f(mb, v3(0, 0.925f, -0.17f), v3(-0.14f, 0.925f, 0.0f), v3(0, 0.925f, 0.17f), v3(0.14f, 0.925f, 0.0f), v3(0, 1, 0), mark);
    unlit(mb, false);
  }
}

// Piramidi: a cursed obelisk, dark stone on a plinth, the tip and the signs carved on its four
// faces glowing.
const float TG_Y0 = 0.3f, TG_Y1 = 2.15f, TG_W0 = 0.3f, TG_W1 = 0.19f;     // the obelisk's shaft

void obelisk_target(MeshBuilder* mb, const Style& S, int d) {
  const uint32_t stone = S.target_stone, stone2 = lighten(stone, 0.12f);
  if (d == DM_TARGET) {
    const Part p = part(mb);
    mb_bevel_box(mb, v3(-0.42f, 0.0f, -0.42f), v3(0.42f, 0.16f, 0.42f), 0.04f, stone2);      // plinth, two steps
    mb_bevel_box(mb, v3(-0.35f, 0.16f, -0.35f), v3(0.35f, TG_Y0, 0.35f), 0.03f, stone);
    taper_box(mb, v3(0, 0, 0), TG_W0, TG_W1, TG_Y0, TG_Y1, stone);
    pyramid(mb, v3(0, TG_Y1, 0), TG_W1, TG_W1, 0.36f, stone2, TARGET_GLOW[1], 0.45f, 0, 0.0f);
    outline(mb, p, 0.045f, TARGET_INK);
    return;
  }
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int f = 0; f < 4; ++f) {
    auto w = [&](float y) { return TG_W0 + (TG_W1 - TG_W0) * (y - TG_Y0) / (TG_Y1 - TG_Y0) + 0.014f; };
    glow_quad(mb, f, 0.62f, 0.0f, 0.15f, 0.035f, w(0.62f), col);                  // a bar
    glow_quad(mb, f, 0.86f, -0.08f, 0.04f, 0.07f, w(0.86f), col);                 // two strokes
    glow_quad(mb, f, 0.86f, 0.08f, 0.04f, 0.07f, w(0.86f), col);
    glow_quad(mb, f, 1.14f, 0.0f, 0.085f, 0.085f, w(1.14f), col);                 // the eye
    glow_quad(mb, f, 1.42f, (f & 1) ? 0.05f : -0.05f, 0.035f, 0.09f, w(1.42f), col);
    glow_quad(mb, f, 1.68f, 0.0f, 0.1f, 0.03f, w(1.68f), col);
    glow_quad(mb, f, 1.9f, 0.0f, 0.04f, 0.045f, w(1.9f), col);
  }
  unlit(mb, false);
}

}  // namespace

namespace mapstyle {

extern const Style LOOK_PIRAMIDI, LOOK_CHICHENITZA, LOOK_MURAGLIA, LOOK_COLOSSEO;

const Style LOOK_PIRAMIDI = {
  { MUS_PIRAMIDI, 2.55f, N_("OBELISCHI %d/%d"), N_("CARRO"), {} },
  // Piramidi: warm sand, limestone slabs, sandstone, turquoise water.
  0xE8C489, 0xF1E2C2, 0xB7B66A, 0xD6AE72, 0x3DAAD3, 0x2E8FC0, 0xEDC98E, 0xE2B978, 0xD9C7A2, 0.05f, 0.06f,
  0xE4F7FF, 0xB98E57,
  0xCF9455, 0xF4E4C4, 0x9C6E3E, 0x2F6FB0, 0xC4483A, 0xF8EACD, 0x8E6436, 0.10f,
  0xD5A86E, 0xEEDAB2, 0xF8EACD, 0.10f,
  0x9C6B3D, 0x734C2B, 0x5DA73E, 0x4A9233, 0x1F3D16,
  0xD3AB74, 0xB48A57, 0x5E4326,
  0xD8B07A, 0xEBCB97,
  0xDDB27A, 0xEECB95,
  0xC77B47, 0x8E6436, 0x5A8A3A,
  0xD5A86E, 0x8E6436, 0x5B5F66,
  0x4A321C,
  // parameters: floor_patch, out_plain, out_paved, path_band, plat_patches, block_y, block_base, track_sleeper, reeds,
  // margin_trees, margin_tuft, bush0, bush1, bush_line, bush_flower, tramp_body, tramp_skin, target_stone, target_band, target_band2
  7.0f, 5, false, true, false, 0.55f, 0xF8EACD, 0x7A5230, true,
  0.012f, 0xA9A24E, 0x8DA25A, 0xA5B86C, 0x2E3818, 0xEBD36A, 0xC77B47, 0xF2E6C8, 0x4A4458, 0xC77B47, 0x8E6436,
  // hooks: tree, rock_cell, low_wall, block_cell, block_face, ground_deco, spawn_mark, block_piece
  palm, piramidi_rock, piramidi_low_wall, NULL, NULL, piramidi_deco, NULL, piramidi_piece,
  // wall_profile, plat_profile, pit_profile, wall_dressing, pit_dressing, landscape
  piramidi_wall, NULL, NULL, piramidi_wall_dressing, lianas, desert_far,
  // gate_leaf, gate_post, gate_top, bush, grass, crate, tramp, target
  piramidi_leaf, piramidi_post, NULL, NULL, papyrus, NULL, NULL, obelisk_target,
  // (0.7) den, escort
  NULL, NULL,
};

const Style LOOK_CHICHENITZA = {
  { MUS_CHICHENITZA, 2.5f, N_("TOTEM %d/%d"), N_("CARRO"), {} },
  // Chichen Itza: jungle grass, plazas and sacbe of light limestone, Maya stone with painted
  // friezes (Maya red and Maya blue), dark green cenote.
  0x6CB24A, 0xE6DFC9, 0x5C9C3C, 0x7C6C4A, 0x3DA79E, 0x2C8C86, 0x4C8E39, 0x447F33, 0xD9D1BB, 0.06f, 0.05f,
  0xE4F7F0, 0x8A7A5A,
  0xCDC4A8, 0xE0D8BF, 0x8E856E, 0x3E9DB0, 0xB0412E, 0xEAE3CC, 0x6E6650, 0.10f,
  0xC4BBA0, 0xDCD4BB, 0xEAE3CC, 0.06f,
  0x8C7C64, 0x6A5C48, 0x3E9A3E, 0x2E8434, 0x143A1A,
  0xC2BAA0, 0x948C74, 0x4A4436,
  0xC9C0A4, 0xDDD5BC,
  0xCBC2A6, 0xDFD7BF,
  0xC2683A, 0x2FB08A, 0xE8C04A,
  0x8A5A34, 0x5A3A22, 0x4A4E50,
  0x2A2820,
  7.0f, 2, false, true, false, 0.7f, 0xE0D8BF, 0x7A5230, true,
  0.0f, 0xA9A24E, 0x3E9441, 0x4DA84A, 0x16301A, 0xF2553A, 0xB0412E, 0xE8D9A8, 0x6A6C62, 0xC2683A, 0x2FB08A,
  jungle_tree, chichen_rock, chichen_low_wall, NULL, carved_face, chichen_deco, NULL, chichen_piece,
  chichen_wall, chichen_plat, NULL, chichen_wall_dressing, lianas, jungle_far,
  chichen_leaf, chichen_post, maya_arch, NULL, ferns, maya_vase, NULL, NULL,
  NULL, NULL,
};

const Style LOOK_MURAGLIA = {
  { MUS_MURAGLIA, 2.5f, N_("TOTEM %d/%d"), N_("CARRO"), {} },
  // Grande Muraglia: green hills, gray bricks, pines, bamboo.
  0x92C766, 0xC9BB98, 0x9DB85C, 0x8A7754, 0x48A9CC, 0x3690BA, 0x84BB5C, 0x76AC52, 0xB7B3A8, 0.05f, 0.07f,
  0xE4F7FF, 0x8C8678,
  0x9A9792, 0xB2AFA8, 0x6C6A66, 0xB33A2E, 0x7E7C78, 0xC5C1B9, 0x55534F, 0.08f,
  0x9C9993, 0xB8B4AB, 0xC9C5BC, 0.08f,
  0x6B4A33, 0x4E3523, 0x3A7D45, 0x2E6B3A, 0x163020,
  0x9B968C, 0x7C776E, 0x35322D,
  0x9A9792, 0xB2AFA8,
  0xA19D95, 0xB9B5AC,
  0xC0392B, 0xE8B53A, 0x2E2A26,
  0xB33A2E, 0x4A4E57, 0x3A3D44,
  0x262624,
  7.0f, 5, false, true, true, 0.0f, 0xB2AFA8, 0x6B4A33, false,
  0.02f, 0x638C45, 0x3E9441, 0x4DA84A, 0x16301A, 0, 0xC0392B, 0xF2E6C8, 0x5E5A66, 0xC0392B, 0xE8B53A,   // margin_tuft: lighten(out, -0.25)
  pine, NULL, muraglia_low_wall, NULL, NULL, muraglia_deco, NULL, muraglia_piece,
  muraglia_wall, muraglia_plat, NULL, muraglia_wall_dressing, lianas, wall_far,
  muraglia_leaf, muraglia_post, muraglia_beam, NULL, bamboo, lacquered_crate, NULL, NULL,
  NULL, NULL,
};

const Style LOOK_COLOSSEO = {
  { MUS_COLOSSEO, 2.5f, N_("TOTEM %d/%d"), N_("CARRO"), {} },
  // Colosseo: light arena sand, travertine, marble.
  0xEAD8AA, 0xE0CB98, 0xC6BA78, 0xCFB282, 0x4AAFD3, 0x3A96C0, 0xD9C9A4, 0xCDBB94, 0xD8CCB2, 0.04f, 0.05f,
  0xE4F7FF, 0xB09872,
  0xD6C8AA, 0xEFE7D6, 0x9C8D70, 0xA34A3A, 0x7A2E26, 0xF4EEE0, 0x8C7C60, 0.5f,
  0xD2C4A6, 0xE9E0CC, 0xF4EEE0, 0.08f,
  0x6E5A3A, 0x4E3E26, 0x2F6B3A, 0x3E7D45, 0x16301C,
  0xE4DCCB, 0xC2B8A3, 0x5A5244,
  0xD6C8AA, 0xEFE7D6,
  0x9A6A40, 0xB27C4C,
  0xC77B47, 0xA34A3A, 0x6B6E73,
  0x8B5E3C, 0x5A3A22, 0x50545A,
  0x3A3026,
  10.0f, 5, true, false, false, 0.9f, 0xEFE7D6, 0x7A5230, false,
  0.0f, 0xA9A24E, 0x3F7A3A, 0x4E8C45, 0x16301A, 0, 0xC77B47, 0xF2E6C8, 0x6A6C62, 0xC77B47, 0xA34A3A,
  cypress, colosseo_rock, NULL, gladiator_crate, NULL, NULL, trapdoor, colosseo_piece,
  NULL, NULL, NULL, NULL, lianas, colosseum_far,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL,
};

}  // namespace mapstyle

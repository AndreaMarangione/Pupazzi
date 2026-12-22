// Static geometry of the map in the map's style. The styles (palette, parameters and the hooks for
// what changes from style to style: trees, ruins, set pieces, gates, moving objects, landscapes) are
// described in level_look.h and written one file per planet in worlds/*_styles.cpp; here is what all
// the styles have in common, with the defaults of the hooks.
//
// Ground without a checkerboard: every cell, including those of the surrounding landscape, has a
// "key" (surface type and tone). The ground is built on the dual grid, 1 m squares centered on the
// corners of the cells: where the keys change the corners are rounded (radius up to half a meter: a
// lone water cell becomes a circle, the steps of a diagonal a wave), where they don't change the
// squares merge into large rectangles. The tones come from a low-frequency noise (patches a few
// meters wide, little contrast). The different heights (walls, platforms, water) are joined by a
// profile that runs along the rounded edge (cornices, bands, banks, foam). Collisions stay on the
// cells (level.cpp): the shapes deviate from the cells by at most about 0.2 m.
//
// The geometry is split into chunks of 8x8 cells (the renderer culls the ones outside the
// framing); the distant scenery is in LevelMeshes::scenery. Around the map (0.5.1) only the strip that the
// play camera can show is drawn (LV_MARGIN_*: cheap ground and few silhouettes); beyond it, flat
// ground and a few large shapes only where the menus (to the south) and the end of the map (to the
// north) see it. Bushes, tall grass, crates and trampolines are moving objects: their meshes are
// built here (LevelMeshes::dyn), game_draw.cpp draws them. None of this touches the game state: the
// variety comes from hash functions of the cells, never from the game's random number generator.
#include "game/view/level_look.h"
#include "game/sim/registry.h"
#include <stdlib.h>
#include <string.h>

namespace mapstyle {

Build B;
const uint32_t TARGET_GLOW[3] = { 0x8E3CC8, 0xC552F2, 0xF58AFF };

// --- utilities -------------------------------------------------------------------------------

uint32_t hash2(int x, int y, int s) {
  uint32_t h = (uint32_t)x * 374761393u ^ (uint32_t)y * 668265263u ^ (uint32_t)s * 2246822519u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
float hf(int x, int y, int s) { return (float)(hash2(x, y, s) & 0xFFFFFFu) * (1.0f / 16777216.0f); }   // [0, 1)
float hs(int x, int y, int s) { return hf(x, y, s) * 2.0f - 1.0f; }                                    // [-1, 1)

// Value noise, smooth, in [0, 1].
float vnoise(float x, float z, int seed) {
  const float fx = floorf(x), fz = floorf(z);
  const int ix = (int)fx, iz = (int)fz;
  float tx = x - fx, tz = z - fz;
  tx = tx * tx * (3.0f - 2.0f * tx);
  tz = tz * tz * (3.0f - 2.0f * tz);
  const float a = hf(ix, iz, seed), b = hf(ix + 1, iz, seed), c = hf(ix, iz + 1, seed), d = hf(ix + 1, iz + 1, seed);
  return lerpf(lerpf(a, b, tx), lerpf(c, d, tx), tz);
}
// Two octaves: patches of about "scale" meters.
float fbm(float x, float z, int seed, float scale) {
  return 0.68f * vnoise(x / scale, z / scale, seed) + 0.32f * vnoise(x / (scale * 0.41f), z / (scale * 0.41f), seed + 101);
}

uint32_t mix(uint32_t a, uint32_t b, float t) {
  uint32_t o = 0;
  for (int sh = 16; sh >= 0; sh -= 8) {
    const float ca = (float)((a >> sh) & 255), cb = (float)((b >> sh) & 255);
    float v = ca + (cb - ca) * t + 0.5f;
    v = v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v);
    o |= (uint32_t)v << sh;
  }
  return o;
}
uint32_t lighten(uint32_t c, float t) { return t >= 0.0f ? mix(c, 0xFFFFFF, t) : mix(c, 0x000000, -t); }

// Triangle with its face towards "facing"; drops the degenerate ones.
void tri_f(MeshBuilder* mb, Vec3 a, Vec3 b, Vec3 c, Vec3 facing, uint32_t col) {
  const Vec3 n = cross(b - a, c - a);
  if (dot(n, n) < 1e-12f) return;
  const int ia = mb_vert(mb, a), ib = mb_vert(mb, b), ic = mb_vert(mb, c);
  if (dot(n, facing) < 0.0f) mb_tri(mb, ia, ic, ib, col);
  else mb_tri(mb, ia, ib, ic, col);
}
void quad_f(MeshBuilder* mb, Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, Vec3 facing, uint32_t col) {
  tri_f(mb, p0, p1, p2, facing, col);
  tri_f(mb, p0, p2, p3, facing, col);
}
// Fan of a convex polygon (p[0] is the pivot), with shared vertices.
void fan_f(MeshBuilder* mb, const Vec3* p, int n, Vec3 facing, uint32_t col) {
  if (n < 3) return;
  int idx[48];
  if (n > 48) n = 48;
  for (int i = 0; i < n; ++i) idx[i] = -1;
  idx[0] = mb_vert(mb, p[0]);
  for (int i = 1; i + 1 < n; ++i) {
    const Vec3 nn = cross(p[i] - p[0], p[i + 1] - p[0]);
    if (dot(nn, nn) < 1e-12f) continue;
    if (idx[i] < 0) idx[i] = mb_vert(mb, p[i]);
    if (idx[i + 1] < 0) idx[i + 1] = mb_vert(mb, p[i + 1]);
    if (dot(nn, facing) < 0.0f) mb_tri(mb, idx[0], idx[i + 1], idx[i], col);
    else mb_tri(mb, idx[0], idx[i], idx[i + 1], col);
  }
}
void quad_up(MeshBuilder* mb, float x0, float z0, float x1, float z1, float y, uint32_t c) {
  quad_f(mb, v3(x0, y, z0), v3(x1, y, z0), v3(x1, y, z1), v3(x0, y, z1), v3(0, 1, 0), c);
}
void unlit(MeshBuilder* mb, bool on) { mb->flags = on ? (uint8_t)(mb->flags | TRI_UNLIT) : (uint8_t)(mb->flags & ~TRI_UNLIT); }

// Piece of mesh built around the origin, then put in its place (rotated and scaled).
Part part(const MeshBuilder* mb) { Part p; p.v0 = mb->nv; p.t0 = mb->nt; return p; }
void place(MeshBuilder* mb, Part p, Vec3 pos, float yaw, float s) {
  mb_apply(mb, p.v0, p.t0, xf_mul(xf_translate(pos), xf_mul(xf_rot_y(yaw), xf_scale(s, s, s))));
}
void place_xf(MeshBuilder* mb, Part p, const Xform& xf) { mb_apply(mb, p.v0, p.t0, xf); }
void outline(MeshBuilder* mb, Part p, float t, uint32_t c) { mb_outline(mb, p.t0, t, c); }

// Box with beveled edges and the outline.
void obox(MeshBuilder* mb, Vec3 mn, Vec3 mx, float bev, uint32_t c, uint32_t line, float t) {
  const Part p = part(mb);
  if (bev > 0.0f) mb_bevel_box(mb, mn, mx, bev, c);
  else mb_box(mb, mn, mx, c);
  if (t > 0.0f) outline(mb, p, t, line);
}
// Box without the bottom (10 triangles): for details resting on something.
void box5(MeshBuilder* mb, Vec3 mn, Vec3 mx, uint32_t c) {
  const Vec3 q[8] = { v3(mn.x, mn.y, mn.z), v3(mx.x, mn.y, mn.z), v3(mx.x, mn.y, mx.z), v3(mn.x, mn.y, mx.z),
                      v3(mn.x, mx.y, mn.z), v3(mx.x, mx.y, mn.z), v3(mx.x, mx.y, mx.z), v3(mn.x, mx.y, mx.z) };
  int i[8];
  for (int k = 0; k < 8; ++k) i[k] = mb_vert(mb, q[k]);
  mb_quad(mb, i[4], i[7], i[6], i[5], c);   // +Y
  mb_quad(mb, i[1], i[5], i[6], i[2], c);   // +X
  mb_quad(mb, i[0], i[3], i[7], i[4], c);   // -X
  mb_quad(mb, i[3], i[2], i[6], i[7], c);   // +Z
  mb_quad(mb, i[0], i[4], i[5], i[1], c);   // -Z
}

// Cylinder without the caps (trunks, poles): 2 * seg triangles.
void pipe(MeshBuilder* mb, Vec3 a, Vec3 b, float r0, float r1, int seg, uint32_t c) {
  const Vec3 d = normalize(b - a);
  const Vec3 h = fabsf(d.y) < 0.9f ? v3(0, 1, 0) : v3(1, 0, 0);
  const Vec3 e1 = normalize(cross(d, h)), e2 = cross(e1, d);
  const int base = mb->nv;
  for (int j = 0; j < seg; ++j) {
    const float ph = D_TWO_PI * (float)j / (float)seg, cp = d_cos(ph), sp = d_sin(ph);
    mb_vert(mb, a + e1 * (r0 * cp) + e2 * (r0 * sp));
    mb_vert(mb, b + e1 * (r1 * cp) + e2 * (r1 * sp));
  }
  const Vec3 mid = (a + b) * 0.5f;
  for (int j = 0; j < seg; ++j) {
    const int j1 = (j + 1) % seg;
    const int a0 = base + 2 * j, a1 = base + 2 * j1, b0 = a0 + 1, b1 = a1 + 1;
    const Vec3 out = (mb->v[a0] + mb->v[a1]) * 0.5f - mid;
    const Vec3 n = cross(mb->v[a1] - mb->v[a0], mb->v[b0] - mb->v[a0]);
    if (dot(n, out) >= 0.0f) { mb_tri(mb, a0, a1, b1, c); mb_tri(mb, a0, b1, b0, c); }
    else { mb_tri(mb, a0, b1, a1, c); mb_tri(mb, a0, b0, b1, c); }
  }
}

// Palm frond with one side only (it is seen from above): 4 triangles.
void frond(MeshBuilder* mb, Vec3 a, Vec3 tip, float w, float droop, uint32_t c, uint32_t c2) {
  const Vec3 d = tip - a;
  Vec3 side = normalize(cross(d, v3(0, 1, 0)));
  if (dot(side, side) < 0.5f) side = v3(1, 0, 0);
  const Vec3 mid = a + d * 0.45f + v3(0, droop, 0);
  const Vec3 l = mid + side * w, r = mid - side * w;
  const Vec3 up = v3(0, 1, 0);
  tri_f(mb, a, l, mid, up, c);
  tri_f(mb, a, mid, r, up, c2);
  tri_f(mb, mid, l, tip, up, c);
  tri_f(mb, mid, tip, r, up, c2);
}

// Dome: upper half of an ellipsoid with its base on the plane y = c.y (dunes, hills, fog).
void dome(MeshBuilder* mb, Vec3 c, float rx, float hgt, float rz, int seg, int rings, uint32_t col) {
  const int top = mb_vert(mb, c + v3(0, hgt, 0));
  const int first = mb->nv;
  for (int k = 1; k <= rings; ++k) {
    const float th = D_HALF_PI * (float)k / (float)rings, st = d_sin(th), ct = d_cos(th);
    for (int j = 0; j < seg; ++j) {
      const float ph = D_TWO_PI * (float)j / (float)seg;
      mb_vert(mb, c + v3(rx * st * d_cos(ph), hgt * ct, rz * st * d_sin(ph)));
    }
  }
  for (int j = 0; j < seg; ++j) {
    const int j1 = (j + 1) % seg;
    mb_tri(mb, top, first + j1, first + j, col);
    for (int k = 0; k + 1 < rings; ++k) {
      const int a0 = first + k * seg + j, a1 = first + k * seg + j1, b0 = a0 + seg, b1 = a1 + seg;
      mb_tri(mb, a0, a1, b1, col);
      mb_tri(mb, a0, b1, b0, col);
    }
  }
}
// Height of a dome at the point (x, z), -1 outside.
float dome_h(Vec3 c, float rx, float hgt, float rz, float x, float z) {
  const float u = (x - c.x) / rx, w = (z - c.z) / rz, d2 = u * u + w * w;
  if (d2 >= 1.0f) return -1.0f;
  return c.y + hgt * sqrtf(1.0f - d2);
}

// Pyramid with a rectangular base and the tip in another color.
void pyramid(MeshBuilder* mb, Vec3 c, float hx, float hz, float hgt, uint32_t col, uint32_t cap, float capk, uint32_t line, float t) {
  const Part p = part(mb);
  const Vec3 apex = c + v3(0, hgt, 0);
  const Vec3 b[4] = { c + v3(-hx, 0, -hz), c + v3(hx, 0, -hz), c + v3(hx, 0, hz), c + v3(-hx, 0, hz) };
  int ib[4], it[4];
  for (int k = 0; k < 4; ++k) ib[k] = mb_vert(mb, b[k]);
  for (int k = 0; k < 4; ++k) it[k] = mb_vert(mb, b[k] + (apex - b[k]) * (1.0f - capk));
  const int ia = mb_vert(mb, apex);
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    mb_tri(mb, ib[k], it[k1], ib[k1], col);
    mb_tri(mb, ib[k], it[k], it[k1], col);
    mb_tri(mb, it[k], ia, it[k1], cap);
  }
  if (t > 0.0f) outline(mb, p, t, line);
}

// Square-based prism that narrows towards the top, without a bottom (obelisks, distant towers).
void taper_box(MeshBuilder* mb, Vec3 c, float h0, float h1, float y0, float y1, uint32_t col) {
  int lo[4], hi[4];
  const float sx[4] = { -1, 1, 1, -1 }, sz[4] = { -1, -1, 1, 1 };
  for (int k = 0; k < 4; ++k) lo[k] = mb_vert(mb, c + v3(sx[k] * h0, y0, sz[k] * h0));
  for (int k = 0; k < 4; ++k) hi[k] = mb_vert(mb, c + v3(sx[k] * h1, y1, sz[k] * h1));
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    mb_tri(mb, lo[k], hi[k1], lo[k1], col);
    mb_tri(mb, lo[k], hi[k], hi[k1], col);
  }
  mb_tri(mb, hi[0], hi[2], hi[1], col);
  mb_tri(mb, hi[0], hi[3], hi[2], col);
}

// Tier: truncated pyramid from the rectangle [x0, x1] x [z0, z1] at height y0 to the one inset by
// "in" at height y1 (sides with the color col, top surface with top): 10 triangles.
void tier(MeshBuilder* mb, float x0, float z0, float x1, float z1, float in, float y0, float y1, uint32_t col, uint32_t top) {
  const Vec3 b[4] = { v3(x0, y0, z0), v3(x1, y0, z0), v3(x1, y0, z1), v3(x0, y0, z1) };
  const Vec3 t[4] = { v3(x0 + in, y1, z0 + in), v3(x1 - in, y1, z0 + in), v3(x1 - in, y1, z1 - in), v3(x0 + in, y1, z1 - in) };
  const Vec3 out[4] = { v3(0, 0, -1), v3(1, 0, 0), v3(0, 0, 1), v3(-1, 0, 0) };
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    quad_f(mb, b[k], b[k1], t[k1], t[k], out[k] + v3(0, 0.2f, 0), k == 2 ? col : lighten(col, k == 0 ? -0.08f : -0.03f));
  }
  quad_f(mb, t[0], t[1], t[2], t[3], v3(0, 1, 0), top);
}

void tuft(MeshBuilder* mb, Vec3 at, float hgt, uint32_t c, uint32_t h) {
  for (int k = 0; k < 3; ++k) {
    const float a = (float)k * 2.1f + (float)(h % 7u);
    const float dx = 0.07f * d_cos(a), dz = 0.07f * d_sin(a);
    const Vec3 b0 = at + v3(-dz, 0.0f, dx), b1 = at + v3(dz, 0.0f, -dx), tip = at + v3(dx * 1.8f, hgt, dz * 1.8f);
    tri_f(mb, b0, b1, tip, v3(dz, 0.3f, -dx) * -1.0f, c);
    tri_f(mb, b0, tip, b1, v3(dz, 0.3f, -dx), mix(c, 0x000000, 0.15f));
  }
}
void flower(MeshBuilder* mb, Vec3 at, uint32_t petal, uint32_t heart) {
  unlit(mb, true);
  mb_disc(mb, at + v3(0, 0.03f, 0), 0.1f, 5, petal);
  mb_disc(mb, at + v3(0, 0.035f, 0), 0.04f, 4, heart);
  unlit(mb, false);
}
void pebble(MeshBuilder* mb, Vec3 at, float s, uint32_t c) {
  // flat stone: four faces pointing up
  const Vec3 top = at + v3(0.02f * s, 0.08f * s, 0.0f);
  const Vec3 q[4] = { at + v3(-0.12f * s, 0, -0.02f * s), at + v3(0.0f, 0, -0.1f * s), at + v3(0.13f * s, 0, 0.01f * s), at + v3(0.01f * s, 0, 0.09f * s) };
  for (int k = 0; k < 4; ++k) tri_f(mb, q[k], q[(k + 1) & 3], top, (q[k] + q[(k + 1) & 3]) * 0.5f - at + v3(0, 0.2f, 0), k & 1 ? c : lighten(c, 0.1f));
}

// Tuft of grass blades (two faces per blade), hg tall, w wide, around the origin.
void blades(MeshBuilder* mb, int n, float r, float hg, float hv, float w, uint32_t c0, uint32_t c1, int seed) {
  for (int k = 0; k < n; ++k) {
    const float a = 2.4f * (float)k + 0.3f * hs(k, seed, 1), rr = r * (0.25f + 0.75f * hf(k, seed, 2));
    const float x = rr * d_cos(a), z = rr * d_sin(a), h = hg + hv * hf(k, seed, 3);
    const uint32_t c = (k & 1) ? c0 : c1;
    const Vec3 b = v3(x, 0.03f, z), t = v3(x + 0.18f * d_cos(a), h, z + 0.18f * d_sin(a));
    const Vec3 sd = v3(-d_sin(a), 0, d_cos(a)) * w;
    tri_f(mb, b - sd, b + sd, t, v3(d_cos(a), 0.3f, d_sin(a)), c);
    tri_f(mb, b - sd, t, b + sd, v3(-d_cos(a), 0.3f, -d_sin(a)), mix(c, 0x000000, 0.18f));
  }
}

void glow_quad(MeshBuilder* mb, int face, float y, float u, float hw, float hh, float out, uint32_t col) {
  // face 0..3: +Z, +X, -Z, -X; u: sideways on the face; out: distance of the face from the axis
  const float nx = face == 1 ? 1.0f : (face == 3 ? -1.0f : 0.0f), nz = face == 0 ? 1.0f : (face == 2 ? -1.0f : 0.0f);
  const float tx = nz, tz = -nx;
  const Vec3 c = v3(nx * out + tx * u, y, nz * out + tz * u), t = v3(tx * hw, 0.0f, tz * hw), up = v3(0.0f, hh, 0.0f);
  quad_f(mb, c - t - up, c + t - up, c + t + up, c - t + up, v3(nx, 0.0f, nz), col);
}

// --- build context -------------------------------------------------------------------------------

// Distance (in cells, Chebyshev) of a cell of the extended grid from the map; 0 inside.
int dist_out(int i, int j) {
  const int cx = i - B.MW, cz = j - B.MN;
  int dx = cx < 0 ? -cx : (cx >= B.L->W ? cx - B.L->W + 1 : 0);
  int dz = cz < 0 ? -cz : (cz >= B.L->H ? cz - B.L->H + 1 : 0);
  return dx > dz ? dx : dz;
}

// Ground key at the world point (x, z).
int key_world(float x, float z) { return keyat((int)floorf(x - B.ox), (int)floorf(z - B.oz)); }
bool outside_kind(int k) { const int kd = kkind(k); return kd == TK_OUT || kd == TK_PAVE; }

// --- profiles along the edges ----------------------------------------------------------------

void pf_pt(Profile* p, float o, float y) { p->o[p->n] = o; p->y[p->n] = y; p->n++; }
void pf_seg(Profile* p, float o, float y, uint32_t c, bool ul) {   // segment up to the point (o, y)
  p->c[p->n - 1] = c;
  p->ul[p->n - 1] = ul ? 1 : 0;
  pf_pt(p, o, y);
}
void pf_hull(Profile* p, float t, uint32_t c, float omax, float ybot, float ytop) {
  p->nh = 3;
  p->ho[0] = omax + t; p->hy[0] = ybot;
  p->ho[1] = omax + t; p->hy[1] = ytop - 0.06f;
  p->ho[2] = t * 0.6f; p->hy[2] = ytop + t;
  p->hc = c;
}

// --- distant scenery -----------------------------------------------------------------------------

// Center of the map's rectangle and half sizes (world).
void map_box(float* cx, float* cz, float* hx, float* hz) {
  *cx = 0.0f;
  *cz = -0.5f * (float)B.L->H;
  *hx = 0.5f * (float)B.L->W;
  *hz = 0.5f * (float)B.L->H;
}

// The landscape shapes go into the chunk of cells that contains them (inside the extended grid) or
// into 24 m tiles beyond it: the renderer culls the pieces outside the framing.
namespace {
const int TILE_N = 9;
const float TILE = 24.0f;
MeshBuilder g_cmb[LV_MAX_CHUNKS];   // one builder per chunk
int g_ncx, g_ncz;
MeshBuilder g_tile[TILE_N * TILE_N];
}  // namespace
MeshBuilder* scene_mb(float x, float z) {
  const float ex = x - B.ox, ez = z - B.oz;
  if (ex >= 0.0f && ez >= 0.0f && ex < (float)B.ew && ez < (float)B.eh) {
    const int kx = (int)ex / LV_CHUNK, kz = (int)ez / LV_CHUNK;
    return &g_cmb[kz * g_ncx + kx];
  }
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  int tx = (int)floorf((x - cx) / TILE + 0.5f * (float)TILE_N), tz = (int)floorf((z - cz) / TILE + 0.5f * (float)TILE_N);
  tx = tx < 0 ? 0 : (tx >= TILE_N ? TILE_N - 1 : tx);
  tz = tz < 0 ? 0 : (tz >= TILE_N ? TILE_N - 1 : tz);
  return &g_tile[tz * TILE_N + tx];
}

// On the strip around the map (the one the play camera sees)?
bool in_ring(float x, float z, float r) {
  const float ex = x - B.ox, ez = z - B.oz;
  return ex > -r && ez > -r && ex < (float)B.ew + r && ez < (float)B.eh + r;
}

// Beyond the strip the landscape is seen only from the menus, which look south from the start of
// zone 1 with the low camera (the character selection sees up to the horizon, 120 m), and from the
// end of the map, which looks north from where the players are in the last zone (pitched at 0.5:
// beyond 60 m from the eye nothing is visible any more); about 32 degrees to each side (view/camera.cpp,
// view_camera). Here with a margin: 40 degrees to each side (tan 0.84). Whatever does not fall
// in these wedges is not built.
bool far_seen(float x, float z, float r) {
  const Level* L = B.L;
  Vec3 st = v3(0, 0, 0);
  for (int k = 0; k < 4; ++k) st = st + L->zones[0].start[k] * 0.25f;
  const float mz = st.z - 6.5f;                           // eye of the menus, a little north of the start
  if (z + r > mz && fabsf(x - st.x) < 0.84f * (z - mz) + r + 1.0f && z - r - mz < 122.0f) return true;
  const ZoneDef& zl = L->zones[L->nzones - 1];
  const float ez = zl.wz1 + 6.5f, ex = 0.5f * (zl.wx0 + zl.wx1), ehx = 0.5f * (zl.wx1 - zl.wx0);
  if (z - r < ez && fabsf(x - ex) < ehx + 0.84f * (ez - z) + r && ez - (z + r) < 62.0f) return true;
  return false;
}
bool shown(float x, float z, float r) { return in_ring(x, z, r) || far_seen(x, z, r); }

// Distance (world) from the map's rectangle: 0 inside.
float out_dist(float x, float z) {
  float cx, cz, hx, hz;
  map_box(&cx, &cz, &hx, &hz);
  return fmaxf(fabsf(x - cx) - hx, fabsf(z - cz) - hz);
}

// --- pieces with a common default ------------------------------------------------------------------

// Tree with a round crown.
void round_tree(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part pt = part(mb);
  pipe(mb, at, at + v3(0, 1.35f * s, 0), 0.17f * s, 0.12f * s, detailed ? 6 : 4, S.trunk);
  if (detailed) outline(mb, pt, 0.03f, S.outline);
  const Part pc = part(mb);
  const float yaw = (float)(h % 628u) * 0.01f;
  mb_ellipsoid(mb, at + v3(0, 1.85f * s, 0), v3(0.95f * s, 0.78f * s, 0.95f * s), detailed ? 8 : 6, detailed ? 4 : 3, (h & 1u) ? S.leaf0 : S.leaf1);
  if (detailed)
    mb_ellipsoid(mb, at + v3(0.32f * s * d_cos(yaw), 2.4f * s, 0.32f * s * d_sin(yaw)), v3(0.55f * s, 0.46f * s, 0.55f * s), 6, 3, S.leaf0);
  if (detailed) outline(mb, pc, 0.045f, S.leaf_line);
}

// Irregular boulder (squashed ellipsoid and a stone next to it).
void boulder(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  const Part p = part(mb);
  const float k = 0.85f + 0.3f * (float)(h % 100u) / 100.0f;
  mb_ellipsoid(mb, v3(0, 0.36f * s * k, 0), v3(0.52f * s, 0.5f * s * k, 0.44f * s), detailed ? 6 : 5, 3, S.rock);
  if (detailed) mb_ellipsoid(mb, v3(0.32f * s, 0.16f * s, 0.24f * s), v3(0.24f * s, 0.22f * s, 0.22f * s), 5, 2, S.rock_dark);
  place(mb, p, at, (float)((h >> 9) % 628u) * 0.01f, 1.0f);
  if (detailed) outline(mb, p, 0.035f, S.rock_line);
}

LowWall low_wall_shape(int cx, int cz, Vec3 c, float t) {
  const Level* L = B.L;
  auto lowish = [&](int a, int b) { const int k = cell_or_void(L, a, b); return k == C_LOW || k == C_WALL; };
  LowWall lw;
  lw.w = lowish(cx - 1, cz);
  lw.e = lowish(cx + 1, cz);
  lw.n = lowish(cx, cz - 1);
  lw.s = lowish(cx, cz + 1);
  lw.any = lw.w || lw.e || lw.n || lw.s;
  lw.t = t;
  lw.top = LOW_H;
  // central piece and arms towards the neighbors
  lw.x0 = c.x - t; lw.x1 = c.x + t; lw.z0 = c.z - t; lw.z1 = c.z + t;
  if (lw.w || !lw.any) lw.x0 = c.x - 0.5f;
  if (lw.e || !lw.any) lw.x1 = c.x + 0.5f;
  return lw;
}

void low_wall_draw(MeshBuilder* mb, const Style& S, Vec3 c, const LowWall& lw) {
  const bool n = lw.n, s = lw.s;
  const float t = lw.t, top = lw.top, x0 = lw.x0, x1 = lw.x1, z0 = lw.z0, z1 = lw.z1;
  const uint32_t col = S.low, ctop = S.low_top;
  if (x1 - x0 > 2.0f * t + 0.01f) obox(mb, v3(x0, -0.05f, z0), v3(x1, top - 0.06f, z1), 0.0f, col, S.outline, 0.03f);
  if (n) obox(mb, v3(c.x - t, -0.05f, c.z - 0.5f), v3(c.x + t, top - 0.06f, c.z), 0.0f, col, S.outline, 0.03f);
  if (s) obox(mb, v3(c.x - t, -0.05f, c.z), v3(c.x + t, top - 0.06f, c.z + 0.5f), 0.0f, col, S.outline, 0.03f);
  if (!(x1 - x0 > 2.0f * t + 0.01f) && !n && !s) obox(mb, v3(x0, -0.05f, z0), v3(x1, top - 0.06f, z1), 0.0f, col, S.outline, 0.03f);
  // coping
  const float ct = t + 0.04f;
  if (x1 - x0 > 2.0f * t + 0.01f) box5(mb, v3(x0, top - 0.07f, c.z - ct), v3(x1, top, c.z + ct), ctop);
  if (n) box5(mb, v3(c.x - ct, top - 0.07f, c.z - 0.5f), v3(c.x + ct, top, c.z), ctop);
  if (s) box5(mb, v3(c.x - ct, top - 0.07f, c.z), v3(c.x + ct, top, c.z + 0.5f), ctop);
}

void GateLeaf::box(float s0, float s1, float y0, float y1, float w, uint32_t col, float bev, float t) const {
  const Vec3 a = P(s0, y0, -w), b = P(s1, y1, w);
  obox(mb, v3(fminf(a.x, b.x), y0, fminf(a.z, b.z)), v3(fmaxf(a.x, b.x), y1, fmaxf(a.z, b.z)), bev, col, S->outline, t);
}
void GateLeaf::tip(float s, float y, float hs_, float hw, float hgt, uint32_t col, float t) const {
  pyramid(mb, P(s, y, 0.0f), horiz ? hs_ : hw, horiz ? hw : hs_, hgt, col, col, 0.0f, S->outline, t);
}

namespace {

// --- ground keys ------------------------------------------------------------------------------

// (0.9) Height of the drawn surface of the lava and of the acid (a little below the ground: the rules have it
// level with the floor), and whether a ground key glows (the lava: unlit).
const float HOT_Y = HOT_SURFACE_Y;
inline bool glows(int k) { return kkind(k) == TK_HOT && (k & 3) == HOT_LAVA_T; }

void setup_keys(void) {
  const Style& S = *B.S;
  const uint32_t base[TK_NKINDS] = { S.floor, S.path, S.bed, S.dirt, S.water, S.wall_top, S.plat_top, S.out, S.out2, S.pave, S.wall_top, S.floor };
  for (int k = 0; k < NKEYS; ++k) {
    const int kind = kkind(k), tone = k & 3;
    float y = 0.0f, rr = 0.5f;
    int prio = 1;
    uint32_t c = base[kind];
    switch (kind) {
      case TK_FLOOR:   // (0.10) tone 3: the perpetual shade 'n' of Mercury, darker and bluer (style_night)
        prio = 2;
        c = tone == 3 ? style_night(B.L->style) : lighten(c, (float)(tone - 1) * S.floor_var);
        break;
      case TK_OUT: prio = 1; c = lighten(c, (float)(tone - 1) * S.out_var); break;
      case TK_PIT:                 // cenote water, down at the bottom; (0.11) the sea of clouds in its three stripes (Jupiter)
        y = PIT_WATER_Y; prio = 7; rr = 0.18f;
        c = map_style(B.L->style).pit_clouds ? style_sea(B.L->style, tone > 2 ? 2 : tone) : (tone ? 0x1E4234 : 0x24493A);
        break;
      case TK_PAVE: prio = 3; c = lighten(c, (float)(tone - 1) * 0.04f); break;
      case TK_PATH: prio = 5; c = lighten(c, tone ? -0.035f : 0.0f); break;
      case TK_BED: prio = 4; break;
      case TK_DIRT: prio = 4; c = lighten(c, tone ? -0.06f : 0.0f); break;
      case TK_WATER: y = WATER_Y; prio = 7; c = tone ? S.water_deep : S.water; break;
      case TK_WALL: y = WALL_H; prio = 9; rr = S.wall_round; c = lighten(c, tone == 1 ? -0.09f : (tone == 2 ? 0.07f : 0.0f)); break;
      case TK_PLAT: y = PLAT_H; prio = 8; rr = S.plat_round; c = lighten(c, tone ? -0.04f : 0.0f); break;
      case TK_BLOCK:   // base of the wall blocks (pyramids, statues, the first tier of the Maya temples)
        y = S.block_y > 0.0f ? S.block_y : WALL_H;
        prio = 9; rr = 0.06f;
        c = S.block_base; break;
      case TK_HOT:     // (0.9) lava and acid a little below the ground, the crust level with it
        y = tone >= HOT_CRUST_T ? 0.0f : HOT_Y;
        prio = tone >= HOT_CRUST_T ? 4 : 7;
        rr = tone == HOT_CRUST_T ? 0.3f : 0.45f;
        c = tone == SLICK_ICE_T ? (B.L->ice_cells > 0 ? style_ice(B.L->style) : style_flow(B.L->style)) : tone == HOT_LAVA_T ? style_lava(B.L->style) : (tone == HOT_ACID_T ? style_acid(B.L->style) : style_crust(B.L->style));
        break;
    }
    B.ky[k] = y;
    B.krgb[k] = c;
    B.kprio[k] = (uint8_t)(prio * 4 + tone);
    B.kround[k] = rr;
  }
}

int tone3(float n) { return n < 0.40f ? 0 : (n < 0.62f ? 1 : 2); }

// Wall blocks (solid rectangles of at least 2x2 cells), largest first.
void find_blocks(void) {
  const Level* L = B.L;
  B.nblocks = 0;
  memset(B.blk_at, -1, sizeof(B.blk_at));
  for (int pass = 0; pass < 2; ++pass)
    for (int cz = 0; cz < L->H; ++cz)
      for (int cx = 0; cx < L->W; ++cx) {
        if (L->cell[cz][cx] != C_WALL || B.blk_at[cz][cx] >= 0) continue;
        int w = 0;
        while (cx + w < L->W && L->cell[cz][cx + w] == C_WALL && B.blk_at[cz][cx + w] < 0 && w < 8) w++;
        int h = 1;
        for (bool ok = true; ok && cz + h < L->H && h < 8;) {
          for (int a = 0; a < w; ++a)
            if (L->cell[cz + h][cx + a] != C_WALL || B.blk_at[cz + h][cx + a] >= 0) { ok = false; break; }
          if (ok) h++;
        }
        // on the first pass only the large blocks (3x3 and more), on the second also the 2x2 ones
        const int need = pass == 0 ? 3 : 2;
        if (w < need || h < need || B.nblocks >= 64) continue;
        // the block must be detached from the other walls on its sides (not a piece of thick wall)
        int touching = 0;
        for (int a = -1; a <= w; ++a) {
          if (cell_or_void(L, cx + a, cz - 1) == C_WALL) touching++;
          if (cell_or_void(L, cx + a, cz + h) == C_WALL) touching++;
        }
        for (int b2 = 0; b2 < h; ++b2) {
          if (cell_or_void(L, cx - 1, cz + b2) == C_WALL) touching++;
          if (cell_or_void(L, cx + w, cz + b2) == C_WALL) touching++;
        }
        if (touching > 2) continue;
        for (int b2 = 0; b2 < h; ++b2)
          for (int a = 0; a < w; ++a) B.blk_at[cz + b2][cx + a] = (int8_t)B.nblocks;
        B.blk[B.nblocks][0] = (int16_t)cx; B.blk[B.nblocks][1] = (int16_t)cz;
        B.blk[B.nblocks][2] = (int16_t)w; B.blk[B.nblocks][3] = (int16_t)h;
        B.nblocks++;
      }
}

// (0.11) The stripe of the sea of clouds a cell 'O' shows at the world point (wx, wz): 0, 1, 2 (the colours of style_sea), in
// bands from west to east that wave a little, as the belts of Jupiter; 0 on the styles whose holes are not the clouds (the
// cenote: one water).
int cloud_stripe(float wx, float wz) {
  if (!map_style(B.L->style).pit_clouds) return 0;
  const float z = wz + 1.4f * vnoise(wx * 0.16f, wz * 0.05f, 517);
  const int k = (int)floorf(z / 2.2f) % 3;
  return k < 0 ? k + 3 : k;
}

// Key of every cell of the extended grid.
void compute_keys(void) {
  find_blocks();
  for (int j = 0; j < B.eh; ++j)
    for (int i = 0; i < B.ew; ++i) {
      const int c = cell_ext(i, j);
      const float wx = (float)i + B.ox, wz = (float)j + B.oz;
      int kind = TK_FLOOR, tone = tone3(fbm(wx, wz, 11, B.S->floor_patch));
      switch (c) {
        case C_VOID: {
          // Outside: a few patches near the walls, then a single tone (they merge into large
          // rectangles and cost little); or the paving (out_paved).
          kind = TK_OUT;
          const int d = dist_out(i, j);
          tone = d >= B.S->out_plain ? 1 : tone3(fbm(wx, wz, 23, 10.0f));
          if (B.S->out_paved) { kind = TK_PAVE; tone = 1; }
          break;
        }
        case C_PIT: kind = TK_PIT; tone = cloud_stripe(wx, wz); break;   // (0.11) the stripes of the clouds (0 elsewhere)
        case C_FLOOR: case C_BUSH: {
          // rim of light limestone around the cenote; (0.10) the perpetual shade 'n' (Mercury) first: the night is drawn as
          // the night also by a crack (it was the light rim there: 95 of the 564 cells 'n' of the Terminator)
          bool rim = false;
          for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) rim |= cell_ext(i + dx, j + dz) == C_PIT;
          if (level_ice(B.L, i - B.MW, j - B.MN) || level_flow(B.L, i - B.MW, j - B.MN) != FLOW_NONE) { kind = TK_HOT; tone = SLICK_ICE_T; }   // (0.13) slick ice, (0.14) a current
          else if (level_night(B.L, i - B.MW, j - B.MN)) tone = 3;
          else if (rim) { kind = TK_PAVE; tone = fbm(wx, wz, 43, 2.0f) < 0.5f ? 1 : 2; }
          break;
        }
        case C_PATH: case C_GATE: kind = TK_PATH; tone = fbm(wx, wz, 31, 5.0f) < 0.5f ? 0 : 1; break;
        case C_GRASS: kind = TK_BED; tone = 0; break;
        case C_TREE: case C_ROCK: case C_TARGET: kind = TK_DIRT; tone = 0; break;   // (0.6) bare ground under a target of the tasks
        case C_WATER: {
          kind = TK_WATER;
          bool inner = true;
          for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx)
              if (cell_ext(i + dx, j + dz) != C_WATER && dist_out(i + dx, j + dz) == 0) inner = false;
          tone = inner ? 1 : 0;
          break;
        }
        case C_WALL: {
          kind = TK_WALL;
          tone = 0;
          const int b2 = B.blk_at[j - B.MN][i - B.MW];
          if (b2 >= 0 && B.S->block_y > 0.0f) kind = TK_BLOCK;
          break;
        }
        case C_PLATFORM:   // wall walk in patches, the stone podiums in a single color
          kind = TK_PLAT;
          tone = B.S->plat_patches && fbm(wx, wz, 41, 3.0f) > 0.56f ? 1 : 0;
          break;
        case C_LAVA: kind = TK_HOT; tone = HOT_LAVA_T; break;     // (0.9) Venus: the ground that burns
        case C_ACID: kind = TK_HOT; tone = HOT_ACID_T; break;
        case C_CRUST: kind = TK_HOT; tone = HOT_CRUST_T; break;
        default: break;
      }
      B.key[j][i] = (uint8_t)(kind * 4 + tone);
    }
}

// --- profiles along the edges ----------------------------------------------------------------

// Default wall: plain, with a band between two thin lines and a protruding cornice.
void wall_profile_default(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.05f, ybot);
  pf_seg(p, 0.05f, 0.16f, S.wall_dark);
  pf_seg(p, 0.03f, 0.20f, S.wall_trim);
  pf_seg(p, 0.03f, 1.10f, S.wall);
  pf_seg(p, 0.035f, 1.12f, S.wall_line);
  pf_seg(p, 0.035f, 1.30f, S.wall_band);
  pf_seg(p, 0.03f, 1.32f, S.wall_line);
  pf_seg(p, 0.03f, 1.42f, S.wall);
  pf_seg(p, 0.11f, 1.50f, S.wall_trim);
  pf_seg(p, 0.11f, 1.55f, S.wall_trim);
  pf_seg(p, 0.0f, yh, S.wall_top);
  pf_hull(p, 0.045f, S.outline, 0.11f, ybot, yh);
}
// Default platform: stone podium, base, bands and a small raised border around the top.
void plat_profile_default(Profile* p, const Style& S, float ybot, float yh) {
  pf_pt(p, 0.07f, ybot);
  pf_seg(p, 0.07f, 0.12f, S.wall_dark);
  pf_seg(p, 0.035f, 0.16f, S.plat_trim);
  pf_seg(p, 0.035f, 0.40f, S.plat_side);
  pf_seg(p, 0.035f, 0.42f, S.wall_line, true);
  pf_seg(p, 0.035f, 0.66f, lighten(S.plat_side, 0.04f));
  pf_seg(p, 0.08f, 0.70f, S.plat_trim);
  pf_seg(p, 0.08f, yh + 0.045f, S.plat_trim);
  pf_seg(p, -0.07f, yh + 0.045f, S.plat_trim);
  pf_seg(p, -0.07f, yh, lighten(S.plat_side, -0.06f));
  pf_hull(p, 0.04f, S.outline, 0.08f, ybot, yh + 0.045f);
}
// Default pit, the cenote:
  // Cenote: from the dark water at the bottom the rock wall rises in layers, lighter and lighter
  // (unlit down at the bottom: it is in shadow), up to the limestone rim. The rim is the edge of
  // the cell: no overhangs above the pit (whoever stands over it with their center falls).
void pit_profile_default(Profile* p, const Style& S, float yh) {
  pf_pt(p, 0.0f, PIT_WATER_Y - 0.12f);
  pf_seg(p, 0.0f, -1.85f, 0x2C3A2C, true);
  pf_seg(p, 0.0f, -1.25f, 0x4A5440, true);
  pf_seg(p, 0.0f, -1.18f, 0x3A4232, true);
  pf_seg(p, 0.0f, -0.62f, 0x8C8670);
  pf_seg(p, 0.0f, -0.56f, 0x6E6A56, true);
  pf_seg(p, 0.0f, -0.10f, 0xB8B096);
  pf_seg(p, 0.0f, yh, 0xE2DAC2);
  pf_hull(p, 0.03f, S.outline, 0.0f, -0.25f, yh);
}

// Profile of the edge between the high side (key hi) and the low one (lo). false: nothing to draw.
bool make_profile(Profile* p, int hi, int lo) {
  const Style& S = *B.S;
  memset(p, 0, sizeof(*p));
  const int kh = kkind(hi), kl = kkind(lo);
  const float yh = B.ky[hi], yl = B.ky[lo];
  if (kh == TK_PATH && fabsf(yh - yl) < 0.001f) {
    // dark band along the edge of the path, just above the ground
    pf_pt(p, 0.0f, 0.016f);
    pf_seg(p, -0.12f, 0.016f, lighten(B.krgb[hi], -0.13f));
    return true;
  }
  if (yh <= yl + 0.001f) return false;
  const float ybot = yl - 0.12f;
  if (kh == TK_WALL) {
    if (S.wall_profile) S.wall_profile(p, S, ybot, yh);
    else wall_profile_default(p, S, ybot, yh);
    return true;
  }
  if (kh == TK_PLAT) {
    if (S.plat_profile) S.plat_profile(p, S, ybot, yh);
    else plat_profile_default(p, S, ybot, yh);
    return true;
  }
  if (kh == TK_BLOCK) {   // base of pyramids, obelisks and statues
    pf_pt(p, 0.05f, ybot);
    pf_seg(p, 0.05f, yh - 0.16f, S.wall);
    pf_seg(p, 0.09f, yh - 0.12f, S.wall_trim);
    pf_seg(p, 0.09f, yh - 0.05f, S.wall_trim);
    pf_seg(p, 0.0f, yh, B.krgb[hi]);
    pf_hull(p, 0.04f, S.outline, 0.09f, ybot, yh);
    return true;
  }
  if (kl == TK_PIT) {
    if (S.pit_profile) S.pit_profile(p, S, yh);
    else pit_profile_default(p, S, yh);
    return true;
  }
  if (kl == TK_WATER) {   // shore: foam just above the water, and the bank
    pf_pt(p, 0.13f, WATER_Y + 0.014f);
    pf_seg(p, 0.0f, WATER_Y + 0.014f, S.foam, true);
    pf_seg(p, 0.0f, yh, S.bank);
    return true;
  }
  if (kl == TK_HOT) {     // (0.9) bank of the lava or of the acid: a glowing line at the bottom, then the dark rock
    const bool lava = (lo & 3) == HOT_LAVA_T;
    pf_pt(p, 0.08f, yl + 0.01f);
    pf_seg(p, 0.0f, yl + 0.012f, lava ? style_lava_glow(B.L->style) : lighten(style_acid(B.L->style), 0.3f), true);
    pf_seg(p, 0.0f, yh, style_crust(B.L->style));
    return true;
  }
  // ground step (landscape)
  pf_pt(p, 0.0f, ybot);
  pf_seg(p, 0.0f, yh, S.bank);
  return true;
}

// Sweeps the profile along a polyline pt[0..n-1] with the normals nr[] (towards the low side).
void sweep(MeshBuilder* mb, const Profile& p, const Vec3* pt, const Vec3* nr, int n) {
  for (int k = 0; k + 1 < p.n; ++k) {
    const float do_ = p.o[k + 1] - p.o[k], dy = p.y[k + 1] - p.y[k];
    unlit(mb, p.ul[k] != 0);
    for (int i = 0; i + 1 < n; ++i) {
      const Vec3 a0 = pt[i] + nr[i] * p.o[k] + v3(0, p.y[k], 0), a1 = pt[i + 1] + nr[i + 1] * p.o[k] + v3(0, p.y[k], 0);
      const Vec3 b0 = pt[i] + nr[i] * p.o[k + 1] + v3(0, p.y[k + 1], 0), b1 = pt[i + 1] + nr[i + 1] * p.o[k + 1] + v3(0, p.y[k + 1], 0);
      const Vec3 nm = normalize(nr[i] + nr[i + 1]);
      const Vec3 facing = nm * dy + v3(0, -do_, 0);
      quad_f(mb, a0, a1, b1, b0, facing, p.c[k]);
    }
  }
  unlit(mb, false);
  if (p.nh >= 2) {
    // Outline: the same loop a little further out, flipped and dark (it shows only on the edge).
    unlit(mb, true);
    for (int k = 0; k + 1 < p.nh; ++k) {
      const float do_ = p.ho[k + 1] - p.ho[k], dy = p.hy[k + 1] - p.hy[k];
      for (int i = 0; i + 1 < n; ++i) {
        const Vec3 a0 = pt[i] + nr[i] * p.ho[k] + v3(0, p.hy[k], 0), a1 = pt[i + 1] + nr[i + 1] * p.ho[k] + v3(0, p.hy[k], 0);
        const Vec3 b0 = pt[i] + nr[i] * p.ho[k + 1] + v3(0, p.hy[k + 1], 0), b1 = pt[i + 1] + nr[i + 1] * p.ho[k + 1] + v3(0, p.hy[k + 1], 0);
        const Vec3 nm = normalize(nr[i] + nr[i + 1]);
        const Vec3 facing = (nm * dy + v3(0, -do_, 0)) * -1.0f;
        quad_f(mb, a0, a1, b1, b0, facing, p.hc);
      }
    }
    unlit(mb, false);
  }
}

// --- ground on the dual grid -----------------------------------------------------------------

// Straight edge piece (half a cell side) to be merged with the aligned neighbors.
struct Straight {
  uint8_t axis;     // 0: along x (horizontal side), 1: along z
  int8_t sgn;       // the low side is on the + side (south or east) or on the - side
  uint8_t hi, lo;
  float line, a, b; // fixed coordinate and interval along the axis (extended grid)
};
Straight g_st[2048];
int g_nst;

// Points of the arc that rounds the corner of the quarter (sx, sz) around the vertex (vx, vz):
// from P1 (on the vertical side) to P2 (on the horizontal side), center at (vx + r sx, vz + r sz).
void arc_pts(Vec3* out, float vx, float vz, float y, float r, float sx, float sz, int nseg) {
  for (int i = 0; i <= nseg; ++i) {
    const float t = D_HALF_PI * (float)i / (float)nseg;
    out[i] = wpos(vx + r * sx - r * sx * d_cos(t), y, vz + r * sz - r * sz * d_sin(t));
  }
}

// Edge of the paved path towards ground at the same height: a thin dark band.
bool path_band(int a, int b) {
  const int ka = kkind(a), kb = kkind(b);
  if (!B.S->path_band || ka != TK_PATH || kb == TK_PATH) return false;
  return kb == TK_FLOOR || kb == TK_BED || kb == TK_DIRT || kb == TK_OUT;
}
// "High" side of the edge between a and b (the profile starts from it): 1 if a, -1 if b, 0 none.
int edge_side(int a, int b) {
  if (B.ky[a] > B.ky[b] + 0.001f) return 1;
  if (B.ky[b] > B.ky[a] + 0.001f) return -1;
  if (path_band(a, b)) return 1;
  if (path_band(b, a)) return -1;
  return 0;
}

// Arc edge between the key inside the arc and the one outside: the profile right away.
void edge_arc(MeshBuilder* mb, int inside, int outside, float vx, float vz, float r, float sx, float sz, int nseg) {
  int hi, lo;
  bool convex;
  const int side = edge_side(inside, outside);
  if (side > 0) { hi = inside; lo = outside; convex = true; }
  else if (side < 0) { hi = outside; lo = inside; convex = false; }
  else return;
  Profile pf;
  if (!make_profile(&pf, hi, lo)) return;
  Vec3 pt[8], nr[8];
  arc_pts(pt, vx, vz, 0.0f, r, sx, sz, nseg);
  for (int i = 0; i <= nseg; ++i) {
    const float t = D_HALF_PI * (float)i / (float)nseg;
    const Vec3 u = v3(-sx * d_cos(t), 0.0f, -sz * d_sin(t));
    nr[i] = convex ? u : u * -1.0f;
  }
  sweep(mb, pf, pt, nr, nseg + 1);
}

// Straight edge: it goes into the list and is merged with the aligned pieces with the same profile.
void edge_straight(int ka, int kb, uint8_t axis, float line, float a, float b, int sgn_b) {
  // ka on the "-" side, kb on the "+" side of the perpendicular axis
  if (b - a < 1e-4f) return;
  int hi, lo, sgn;
  const int side = edge_side(ka, kb);
  if (side > 0) { hi = ka; lo = kb; sgn = sgn_b; }
  else if (side < 0) { hi = kb; lo = ka; sgn = -sgn_b; }
  else return;
  if (g_nst >= (int)(sizeof(g_st) / sizeof(g_st[0]))) return;
  Straight& s = g_st[g_nst++];
  s.axis = axis; s.sgn = (int8_t)sgn; s.hi = (uint8_t)hi; s.lo = (uint8_t)lo; s.line = line; s.a = a; s.b = b;
}

// The profile depends only on the type and the height of the low side, not on its tone.
inline int lo_class(int k) { return kkind(k) == TK_HOT ? 64 + k : kkind(k); }   // (0.9) the banks of lava and of acid differ

int cmp_straight(const void* pa, const void* pb) {
  const Straight& a = *(const Straight*)pa;
  const Straight& b = *(const Straight*)pb;
  if (a.axis != b.axis) return a.axis - b.axis;
  if (a.line != b.line) return a.line < b.line ? -1 : 1;
  if (a.sgn != b.sgn) return a.sgn - b.sgn;
  if (a.hi != b.hi) return a.hi - b.hi;
  if (lo_class(a.lo) != lo_class(b.lo)) return lo_class(a.lo) - lo_class(b.lo);
  return a.a < b.a ? -1 : (a.a > b.a ? 1 : 0);
}

void wall_dressing(MeshBuilder* mb, Vec3 p0, Vec3 p1, Vec3 n, int hi, int lo);

void flush_straights(MeshBuilder* mb) {
  qsort(g_st, (size_t)g_nst, sizeof(Straight), cmp_straight);
  for (int i = 0; i < g_nst;) {
    int j = i;
    float b = g_st[i].b;
    while (j + 1 < g_nst && g_st[j + 1].axis == g_st[i].axis && g_st[j + 1].line == g_st[i].line && g_st[j + 1].sgn == g_st[i].sgn &&
           g_st[j + 1].hi == g_st[i].hi && lo_class(g_st[j + 1].lo) == lo_class(g_st[i].lo) && fabsf(g_st[j + 1].a - b) < 1e-4f) {
      j++;
      b = g_st[j].b;
    }
    const Straight& s = g_st[i];
    Profile pf;
    if (make_profile(&pf, s.hi, s.lo)) {
      Vec3 pt[2], nr[2];
      if (s.axis == 0) {
        pt[0] = wpos(s.a, 0, s.line); pt[1] = wpos(b, 0, s.line);
        nr[0] = nr[1] = v3(0, 0, (float)s.sgn);
      } else {
        pt[0] = wpos(s.line, 0, s.a); pt[1] = wpos(s.line, 0, b);
        nr[0] = nr[1] = v3((float)s.sgn, 0, 0);
      }
      sweep(mb, pf, pt, nr, 2);
      wall_dressing(mb, pt[0], pt[1], nr[0], s.hi, s.lo);
      if (kkind(s.lo) == TK_PIT && B.S->pit_dressing) B.S->pit_dressing(mb, *B.S, pt[0], pt[1], nr[0]);
    }
    i = j + 1;
  }
  g_nst = 0;
}

// Fine grid (half a meter) of the chunk being built: the quarters without rounding are marked
// here and at the end they are merged into rectangles (also along the walls and the paths).
const int FINE = 2 * (LV_CHUNK + 1);
int16_t g_fine[FINE][FINE];
int g_fvi0, g_fvj0;

// Dual square around the vertex (vi, vj) of the extended grid: q[0] NW, q[1] NE, q[2] SW, q[3] SE.
// A quarter different from both of its side neighbors is a corner: it is rounded, and the fillet
// takes the neighbors' key. In checkerboards the pair with the highest priority stays joined.
void dual_square(MeshBuilder* mb, int vi, int vj, const int q[4]) {
  bool rnd[4] = { false, false, false, false };
  int fil[4] = { 0, 0, 0, 0 };
  float rad[4] = { 0, 0, 0, 0 };
  int nseg[4] = { 3, 3, 3, 3 };
  for (int s = 0; s < 4; ++s) {
    const int a = s ^ 1, b = s ^ 2, d = s ^ 3;
    if (q[a] == q[b] && q[b] == q[d] && q[s] != q[a]) { rnd[s] = true; fil[s] = q[a]; }
  }
  const bool e03 = q[0] == q[3], e12 = q[1] == q[2];
  if (!rnd[0] && !rnd[1] && !rnd[2] && !rnd[3]) {
    if (e03 && e12 && q[0] != q[1]) {
      if (B.kprio[q[0]] > B.kprio[q[1]]) { rnd[1] = rnd[2] = true; fil[1] = fil[2] = q[0]; }
      else { rnd[0] = rnd[3] = true; fil[0] = fil[3] = q[1]; }
    } else if (e03 && !e12 && q[1] != q[0] && q[2] != q[0]) {
      rnd[1] = rnd[2] = true; fil[1] = fil[2] = q[0];
    } else if (e12 && !e03 && q[0] != q[1] && q[3] != q[1]) {
      rnd[0] = rnd[3] = true; fil[0] = fil[3] = q[1];
    }
  }
  for (int s = 0; s < 4; ++s)
    if (rnd[s]) {
      const float r0 = B.kround[q[s]], r1 = B.kround[fil[s]];
      rad[s] = r0 < r1 ? r0 : r1;
      nseg[s] = rad[s] < 0.2f ? 1 : (kkind(q[s]) == kkind(fil[s]) ? 2 : 3);   // small corners: a bevel; between two tones less is enough
    }
  const float vx = (float)vi, vz = (float)vj;
  for (int s = 0; s < 4; ++s) {
    const int cx = vi - 1 + (s & 1), cz = vj - 1 + (s >> 1);
    if (cx < 0 || cz < 0 || cx >= B.ew || cz >= B.eh) continue;   // outside the extended grid
    if (!rnd[s]) {
      g_fine[2 * (vj - g_fvj0) + (s >> 1)][2 * (vi - g_fvi0) + (s & 1)] = (int16_t)q[s];
      continue;
    }
    const float sx = (s & 1) ? 1.0f : -1.0f, sz = (s & 2) ? 1.0f : -1.0f, r = rad[s];
    const float y = B.ky[q[s]];
    Vec3 pts[16];
    int n = 0;
    pts[n++] = wpos(vx + 0.5f * sx, y, vz + 0.5f * sz);   // center of the cell
    pts[n++] = wpos(vx, y, vz + 0.5f * sz);
    arc_pts(pts + n, vx, vz, y, r, sx, sz, nseg[s]);
    n += nseg[s] + 1;
    pts[n++] = wpos(vx + 0.5f * sx, y, vz);
    if (glows(q[s])) unlit(mb, true);
    fan_f(mb, pts, n, v3(0, 1, 0), B.krgb[q[s]]);
    if (glows(q[s])) unlit(mb, false);
    // the corner's fillet, in the color of what is around it
    const float yf = B.ky[fil[s]];
    Vec3 fp[8];
    fp[0] = wpos(vx, yf, vz);
    arc_pts(fp + 1, vx, vz, yf, r, sx, sz, nseg[s]);
    if (glows(fil[s])) unlit(mb, true);
    fan_f(mb, fp, nseg[s] + 2, v3(0, 1, 0), B.krgb[fil[s]]);
    if (glows(fil[s])) unlit(mb, false);
    edge_arc(mb, q[s], fil[s], vx, vz, r, sx, sz, nseg[s]);
  }
  // Sides between different quarters (the part not absorbed by a rounding).
  // vertical: N between 0 and 1, S between 2 and 3; horizontal: W between 0 and 2, E between 1 and 3
  static const int SP[4][3] = { { 0, 1, -1 }, { 2, 3, 1 }, { 0, 2, -1 }, { 1, 3, 1 } };
  for (int k = 0; k < 4; ++k) {
    const int a = SP[k][0], b = SP[k][1], dir = SP[k][2];
    if (q[a] == q[b]) continue;
    float r0 = rnd[a] ? rad[a] : (rnd[b] ? rad[b] : 0.0f);
    if (r0 >= 0.499f) continue;
    if (k < 2) {
      // vertical side x = vx, from vz towards vz + 0.5 * dir; a to the west, b to the east
      if (vi <= 0 || vi >= B.ew) continue;
      const float z0 = dir < 0 ? vz - 0.5f : vz + r0, z1 = dir < 0 ? vz - r0 : vz + 0.5f;
      edge_straight(q[a], q[b], 1, vx, fmaxf(z0, 0.0f), fminf(z1, (float)B.eh), 1);
    } else {
      if (vj <= 0 || vj >= B.eh) continue;
      const float x0 = dir < 0 ? vx - 0.5f : vx + r0, x1 = dir < 0 ? vx - r0 : vx + 0.5f;
      edge_straight(q[a], q[b], 0, vz, fmaxf(x0, 0.0f), fminf(x1, (float)B.ew), 1);
    }
  }
}

// Ground of a chunk: vertices [vi0, vi1) x [vj0, vj1).
void build_ground(MeshBuilder* mb, int vi0, int vj0, int vi1, int vj1) {
  const int nw = 2 * (vi1 - vi0), nh = 2 * (vj1 - vj0);
  g_fvi0 = vi0;
  g_fvj0 = vj0;
  for (int j = 0; j < nh; ++j)
    for (int i = 0; i < nw; ++i) g_fine[j][i] = -1;
  for (int vj = vj0; vj < vj1; ++vj)
    for (int vi = vi0; vi < vi1; ++vi) {
      const int q[4] = { keyat(vi - 1, vj - 1), keyat(vi, vj - 1), keyat(vi - 1, vj), keyat(vi, vj) };
      if (q[0] == q[1] && q[0] == q[2] && q[0] == q[3]) {
        for (int s = 0; s < 4; ++s) {
          const int cx = vi - 1 + (s & 1), cz = vj - 1 + (s >> 1);
          if (cx < 0 || cz < 0 || cx >= B.ew || cz >= B.eh) continue;
          g_fine[2 * (vj - vj0) + (s >> 1)][2 * (vi - vi0) + (s & 1)] = (int16_t)q[0];
        }
        continue;
      }
      dual_square(mb, vi, vj, q);
    }
  // Rectangles as large as possible on the fine grid.
  for (int j = 0; j < nh; ++j)
    for (int i = 0; i < nw; ++i) {
      const int k = g_fine[j][i];
      if (k < 0) continue;
      int w = 1, h = 1;
      while (i + w < nw && g_fine[j][i + w] == k) w++;
      for (bool ok = true; ok && j + h < nh;) {
        for (int a = 0; a < w; ++a)
          if (g_fine[j + h][i + a] != k) { ok = false; break; }
        if (ok) h++;
      }
      for (int b = 0; b < h; ++b)
        for (int a = 0; a < w; ++a) g_fine[j + b][i + a] = -1;
      const float x0 = (float)vi0 - 0.5f + 0.5f * (float)i, x1 = x0 + 0.5f * (float)w;
      const float z0 = (float)vj0 - 0.5f + 0.5f * (float)j, z1 = z0 + 0.5f * (float)h;
      if (glows(k)) unlit(mb, true);
      quad_up(mb, x0 + B.ox, z0 + B.oz, x1 + B.ox, z1 + B.oz, B.ky[k], B.krgb[k]);
      if (glows(k)) unlit(mb, false);
    }
  flush_straights(mb);
}

// --- wall decorations -------------------------------------------------------------------------

// Details along the straight edges of the walls (the style's wall_dressing).
void wall_dressing(MeshBuilder* mb, Vec3 p0, Vec3 p1, Vec3 n, int hi, int lo) {
  if (kkind(hi) != TK_WALL) return;
  const Style& S = *B.S;
  if (!S.wall_dressing) return;
  const Vec3 d = p1 - p0;
  const float len = length(d);
  if (len < 0.2f) return;
  const Vec3 u = d * (1.0f / len);
  const Vec3 mid = (p0 + p1) * 0.5f;
  // border wall: on the other side there is the landscape (this is the side facing the map)
  const bool inner = outside_kind(key_world(mid.x - n.x * 1.5f, mid.z - n.z * 1.5f)) && !outside_kind(lo);
  S.wall_dressing(mb, S, p0, p1, n, u, len, inner);
}

// --- static objects of the cells ----------------------------------------------------------------

void tree_at(MeshBuilder* mb, const Style& S, Vec3 at, float s, uint32_t h, bool detailed) {
  if (S.tree) S.tree(mb, S, at, s, h, detailed);
  else round_tree(mb, S, at, s, h, detailed);
}

// Boulder / ruin of the 'o' cell.
void rock_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  if (S.rock_cell) {
    S.rock_cell(mb, S, cx, cz, c, h);
    return;
  }
  const Vec3 at = c + v3(0.08f * hs(cx, cz, 41), 0, 0.08f * hs(cx, cz, 42));
  boulder(mb, S, at, 1.2f + 0.15f * hs(cx, cz, 43), h, true);
}

// Low wall '='.
void low_wall(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  if (S.low_wall) S.low_wall(mb, S, cx, cz, c, h);
  else low_wall_draw(mb, S, c, low_wall_shape(cx, cz, c, 0.17f));
}

// 1 m block 'c': by default a stone block with its top, carved by the style's block_face.
void block_cell(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, uint32_t h) {
  if (S.block_cell) {
    S.block_cell(mb, S, cx, cz, c, h);
    return;
  }
  const float yaw = 0.07f * hs(cx, cz, 61);
  const Part p = part(mb);
  mb_bevel_box(mb, v3(-0.46f, -0.02f, -0.46f), v3(0.46f, CRATE_H, 0.46f), 0.07f, S.block);
  place(mb, p, c, yaw, 1.0f);
  outline(mb, p, 0.035f, S.outline);
  const Part q = part(mb);
  box5(mb, v3(-0.38f, CRATE_H - 0.02f, -0.38f), v3(0.38f, CRATE_H + 0.012f, 0.38f), S.block_top);
  if (S.block_face) S.block_face(mb, S);
  place(mb, q, c, yaw, 1.0f);
}

// --- scattered decorations ---------------------------------------------------------------------

void reeds(MeshBuilder* mb, const Style& S, Vec3 at, uint32_t h) {
  for (int k = 0; k < 4; ++k) {
    const float a = (float)k * 1.7f + (float)(h % 5u);
    const Vec3 b = at + v3(0.12f * d_cos(a), 0, 0.12f * d_sin(a));
    const float hg = 0.45f + 0.2f * hf((int)h, k, 3);
    const Vec3 tip = b + v3(0.1f * d_cos(a), hg, 0.1f * d_sin(a));
    const Vec3 side = v3(-d_sin(a), 0, d_cos(a)) * 0.035f;
    tri_f(mb, b - side, b + side, tip, v3(d_cos(a), 0.2f, d_sin(a)), (k & 1) ? S.leaf0 : S.leaf1);
    tri_f(mb, b - side, tip, b + side, v3(-d_cos(a), 0.2f, -d_sin(a)), mix(S.leaf1, 0x000000, 0.2f));
  }
}

// Small decoration on a free ground cell (in groups, driven by the noise).
void ground_deco(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 c, int ccell) {
  const float cl = fbm(c.x, c.z, 77, 5.0f);
  if (cl < 0.52f) return;
  const uint32_t h = hash2(cx, cz, 91);
  const float p = (cl - 0.52f) * 1.6f;
  if (hf(cx, cz, 92) > p) return;
  const Vec3 at = c + v3(0.35f * hs(cx, cz, 93), 0, 0.35f * hs(cx, cz, 94));
  const uint32_t v = h % 8u;
  if (S.ground_deco) S.ground_deco(mb, S, at, h, ccell);
  else if (v < 2) pebble(mb, at, 0.8f, S.rock_dark);
}

// (0.13) The slick ice: slanting strokes of light all the same way, now and then a thin crack.
void ice_shine(MeshBuilder* mb, const Style& S, int cx, int cz, Vec3 at) {
  const uint32_t c = style_ice(B.L->style), h = hash2(cx, cz, 131);
  (void)S;
  if (h % 5u < 2u) {
    const float l = 0.3f + 0.25f * hf(cx, cz, 132), w = 0.035f + 0.02f * hf(cx, cz, 133);
    for (int k = 0; k < 2; ++k) {
      const Vec3 o = at + v3(0.25f * hs(cx, cz, 134) + 0.13f * (float)k, 0.014f, 0.2f * hs(cx, cz, 135)), d = v3(0.7f, 0, -0.7f) * (l * (k ? 0.6f : 1.0f)), s = v3(w, 0, w) * 0.7f;
      quad_f(mb, o - d * 0.5f - s, o + d * 0.5f - s, o + d * 0.5f + s, o - d * 0.5f + s, v3(0, 1, 0), mix(c, 0xFFFFFF, 0.55f));
    }
  } else if (h % 5u == 4u) {
    Vec3 a = at + v3(0.3f * hs(cx, cz, 136), 0.012f, 0.3f * hs(cx, cz, 137));
    float yaw = 6.28f * hf(cx, cz, 138);
    for (int k = 0; k < 3; ++k) {
      yaw += 0.8f * hs(cx, cz, 139 + k);
      const Vec3 d = v3(d_sin(yaw), 0, d_cos(yaw)), s = v3(d.z, 0, -d.x) * 0.018f, b = a + d * 0.32f;
      quad_f(mb, a - s, a + s, b + s * 0.6f, b - s * 0.6f, v3(0, 1, 0), lighten(c, -0.22f));
      a = b;
    }
  }
}

// Static objects of the chunk of map cells [cx0, cx1) x [cz0, cz1).
// (0.6) Track of the cart to escort: on every cell two rails and a few sleepers towards the cells
// before and after it (the track cells are paved path for the ground); where it starts and where
// it ends, a buffer beam.
const float RAIL_OFF = 0.27f, RAIL_W = 0.04f, RAIL_H = 0.08f;

// Box (or, flat, only its top) from a to b along (dx, dz) from the centre c of the cell, off to
// the side and w wide on each side of that.
void track_box(MeshBuilder* mb, Vec3 c, int dx, int dz, float a, float b, float off, float w, float y1, uint32_t col, bool flat) {
  const float ax = (float)dx, az = (float)dz, px = -az, pz = ax;
  const float x0 = c.x + ax * a + px * (off - w), x1 = c.x + ax * b + px * (off + w);
  const float z0 = c.z + az * a + pz * (off - w), z1 = c.z + az * b + pz * (off + w);
  const Vec3 mn = v3(fminf(x0, x1), 0.0f, fminf(z0, z1)), mx = v3(fmaxf(x0, x1), y1, fmaxf(z0, z1));
  if (flat) quad_up(mb, mn.x, mn.z, mx.x, mx.z, y1, col);
  else box5(mb, mn, mx, col);
}

void track_cell(MeshBuilder* mb, const ZoneDef& zd, int k) {
  const uint32_t rail = 0x55504E, sleeper = B.S->track_sleeper, beam = 0xC0392B;
  const Vec3 c = ccenter(zd.track[k][0], zd.track[k][1]);
  int dir[2][2], nd = 0;
  if (k > 0) { dir[nd][0] = zd.track[k - 1][0] - zd.track[k][0]; dir[nd][1] = zd.track[k - 1][1] - zd.track[k][1]; nd++; }
  if (k + 1 < zd.ntrack) { dir[nd][0] = zd.track[k + 1][0] - zd.track[k][0]; dir[nd][1] = zd.track[k + 1][1] - zd.track[k][1]; nd++; }
  for (int h = 0; h < nd; ++h) {
    const int dx = dir[h][0], dz = dir[h][1];
    const int ox = nd == 2 ? dir[1 - h][0] : -dx, oz = nd == 2 ? dir[1 - h][1] : -dz;     // where the other half goes
    const bool straight = ox == -dx && oz == -dz;
    for (int s = -1; s <= 1; s += 2) {
      // Across: (-dz, dx). In a bend the rail on the inside starts where it meets the other
      // half's, the one on the outside goes round the corner.
      const float off = RAIL_OFF * (float)s;
      const int inner = s * (-dz * ox + dx * oz);
      const float from = straight ? (nd == 2 ? 0.0f : -0.3f) : (inner > 0 ? RAIL_OFF - RAIL_W : -RAIL_OFF - RAIL_W);
      track_box(mb, c, dx, dz, from, 0.5f, off, RAIL_W, RAIL_H, rail, false);
    }
    track_box(mb, c, dx, dz, 0.11f, 0.23f, 0.0f, 0.4f, 0.03f, sleeper, true);
    track_box(mb, c, dx, dz, 0.36f, 0.48f, 0.0f, 0.4f, 0.03f, sleeper, true);
    if (nd == 1) track_box(mb, c, dx, dz, -0.4f, -0.3f, 0.0f, 0.38f, 0.22f, beam, false);     // buffer at the two ends
  }
}

// (0.7) Default den 'V': a dark hole, a rim of broken ground a little raised around it and a few clods.
void den_default(MeshBuilder* mb, const Style& S, Vec3 c, float r) {
  const int SEG = 16;
  const float ri = r * 0.8f, ro = r * 1.08f;
  const uint32_t rim = lighten(S.floor, -0.2f), rim_top = lighten(S.floor, -0.08f);
  Vec3 hole[SEG + 2];
  hole[0] = v3(c.x, 0.03f, c.z);
  for (int k = 0; k <= SEG; ++k) {
    const float a = D_TWO_PI * (float)k / (float)SEG;
    hole[k + 1] = v3(c.x + d_cos(a) * ri, 0.035f, c.z + d_sin(a) * ri);
  }
  unlit(mb, true);
  fan_f(mb, hole, SEG + 2, v3(0, 1, 0), 0x16121C);
  unlit(mb, false);
  for (int k = 0; k < SEG; ++k) {
    const float a0 = D_TWO_PI * (float)k / (float)SEG, a1 = D_TWO_PI * (float)(k + 1) / (float)SEG;
    const Vec3 i0 = v3(c.x + d_cos(a0) * ri, 0.07f, c.z + d_sin(a0) * ri), i1 = v3(c.x + d_cos(a1) * ri, 0.07f, c.z + d_sin(a1) * ri);
    const Vec3 o0 = v3(c.x + d_cos(a0) * ro, 0.015f, c.z + d_sin(a0) * ro), o1 = v3(c.x + d_cos(a1) * ro, 0.015f, c.z + d_sin(a1) * ro);
    quad_f(mb, i0, o0, o1, i1, v3(0, 1, 0), (k & 1) ? rim : rim_top);
    const Vec3 d0 = v3(c.x + d_cos(a0) * ri * 0.97f, -0.25f, c.z + d_sin(a0) * ri * 0.97f);
    const Vec3 d1 = v3(c.x + d_cos(a1) * ri * 0.97f, -0.25f, c.z + d_sin(a1) * ri * 0.97f);
    quad_f(mb, i0, i1, d1, d0, v3(c.x - i0.x, 0.0f, c.z - i0.z), lighten(rim, -0.25f));   // the inner wall of the hole
  }
  const int nc = 3 + (int)(r * 4.0f);
  for (int k = 0; k < nc; ++k) {
    const uint32_t h = hash2((int)(c.x * 8.0f), (int)(c.z * 8.0f), 900 + k);
    const float a = D_TWO_PI * ((float)k + 0.6f * (float)(h & 255u) / 255.0f) / (float)nc, d = ro + 0.12f + 0.25f * (float)((h >> 8) & 255u) / 255.0f;
    pebble(mb, v3(c.x + d_cos(a) * d, 0.0f, c.z + d_sin(a) * d), 0.9f + 0.6f * (float)((h >> 16) & 255u) / 255.0f, rim);
  }
}

// (0.9) The dark cracks of a cell of crust (they light up when the lava rises: game_draw.cpp, Models::crust_glow
// drawn over them, turned the same way: a quarter of a turn by the cell's hash).
void crust_cracks(MeshBuilder* mb, int cx, int cz, Vec3 c) {
  static const float CR[5][4] = { { -0.45f, -0.3f, -0.05f, -0.05f }, { -0.05f, -0.05f, 0.4f, -0.38f }, { -0.05f, -0.05f, 0.08f, 0.45f },
                                  { 0.08f, 0.45f, -0.35f, 0.3f }, { 0.4f, -0.38f, 0.45f, 0.2f } };
  const int turn = crust_turn(cx, cz);
  const uint32_t col = style_crack(B.L->style);
  for (const auto& r : CR) {
    float x0 = r[0], z0 = r[1], x1 = r[2], z1 = r[3];
    for (int t = 0; t < turn; ++t) {
      const float a = x0, b = x1;
      x0 = -z0; z0 = a;
      x1 = -z1; z1 = b;
    }
    const float dx = x1 - x0, dz = z1 - z0, l = sqrtf(dx * dx + dz * dz), nx = -dz / l * 0.05f, nz = dx / l * 0.05f;
    quad_f(mb, v3(c.x + x0 - nx, 0.012f, c.z + z0 - nz), v3(c.x + x0 + nx, 0.012f, c.z + z0 + nz), v3(c.x + x1 + nx, 0.012f, c.z + z1 + nz),
           v3(c.x + x1 - nx, 0.012f, c.z + z1 - nz), v3(0, 1, 0), col);
  }
}

void build_cells(MeshBuilder* mb, int cx0, int cz0, int cx1, int cz1) {
  const Level* L = B.L;
  const Style& S = *B.S;
  for (int z = 0; z < L->nzones; ++z)
    for (int k = 0; k < L->zones[z].ntrack; ++k) {
      const int tx = L->zones[z].track[k][0], tz = L->zones[z].track[k][1];
      if (tx >= cx0 && tx < cx1 && tz >= cz0 && tz < cz1) track_cell(mb, L->zones[z], k);
    }
  for (int cz = cz0; cz < cz1; ++cz)
    for (int cx = cx0; cx < cx1; ++cx) {
      const int c = cell_or_void(L, cx, cz);
      if (c == C_VOID) continue;
      const Vec3 at = ccenter(cx, cz);
      const uint32_t h = hash2(cx, cz, 1);
      switch (c) {
        case C_TREE: {
          const Vec3 p = at + v3(0.12f * hs(cx, cz, 5), 0, 0.12f * hs(cx, cz, 6));
          tree_at(mb, S, p, 1.0f + 0.12f * hs(cx, cz, 7), h, true);
          break;
        }
        case C_ROCK: rock_cell(mb, S, cx, cz, at, h); break;
        case C_LOW: low_wall(mb, S, cx, cz, at, h); break;
        case C_CRATE: block_cell(mb, S, cx, cz, at, h); break;
        case C_FLOOR: case C_PATH:
          if (level_ice(L, cx, cz)) ice_shine(mb, S, cx, cz, at);      // (0.13) the strokes of light on the slick ice
          else if (level_flow(L, cx, cz) == FLOW_NONE) ground_deco(mb, S, cx, cz, at, c);
          break;
        case C_CRUST: crust_cracks(mb, cx, cz, at); break;     // (0.9) the dark cracks of the crust
        default: break;
      }
    }
  if (S.spawn_mark)
    for (int z = 0; z < L->nzones; ++z)
      for (int i = 0; i < L->zones[z].nspawn; ++i) {
        const int sx = L->zones[z].spawn[i][0], sz = L->zones[z].spawn[i][1];
        if (sx >= cx0 && sx < cx1 && sz >= cz0 && sz < cz1) S.spawn_mark(mb, S, ccenter(sx, sz));
      }
  // (0.7) The dens 'V' of the worm's arena: each one in the chunk that holds its centre.
  for (int d = 0; d < L->ndens; ++d) {
    const Den& dn = L->dens[d];
    int dcx, dcz;
    if (!level_cell(L, dn.c.x, dn.c.z, &dcx, &dcz) || dcx < cx0 || dcx >= cx1 || dcz < cz0 || dcz >= cz1) continue;
    if (S.den) S.den(mb, S, dn.c, dn.r, dn.n);
    else den_default(mb, S, dn.c, dn.r);
  }
  // Reeds along the banks: where the noise wants them, on the free cells next to the water.
  if (S.reeds)
    for (int cz = cz0; cz < cz1; ++cz)
      for (int cx = cx0; cx < cx1; ++cx) {
        if (cell_or_void(L, cx, cz) != C_FLOOR) continue;
        bool wet = false;
        for (int k = 0; k < 4; ++k) {
          static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
          if (cell_or_void(L, cx + D[k][0], cz + D[k][1]) == C_WATER) wet = true;
        }
        if (!wet || hf(cx, cz, 71) > 0.45f) continue;
        reeds(mb, S, ccenter(cx, cz) + v3(0.3f * hs(cx, cz, 72), 0, 0.3f * hs(cx, cz, 73)), hash2(cx, cz, 74));
      }
}

// Light glints scattered on the open water (also the water that continues outside the map).
void water_glints(MeshBuilder* mb, int i0, int j0, int i1, int j1) {
  unlit(mb, true);
  for (int j = j0; j < j1; ++j)
    for (int i = i0; i < i1; ++i) {
      const int k = B.key[j][i];
      const bool pit = kkind(k) == TK_PIT;
      if ((kkind(k) != TK_WATER || (k & 3) == 0) && !pit) continue;
      if (pit && !map_style(B.L->style).pit_water) continue;          // (0.7) a dry crevasse: no glints at the bottom
      if (hf(i, j, 601) > (pit ? 0.35f : 0.22f)) continue;
      const float x = (float)i + 0.2f + 0.6f * hf(i, j, 602) + B.ox, z = (float)j + 0.3f + 0.4f * hf(i, j, 603) + B.oz;
      const float l = 0.18f + 0.16f * hf(i, j, 604), y = (pit ? PIT_WATER_Y : WATER_Y) + 0.012f;
      quad_f(mb, v3(x - l, y, z), v3(x + l, y, z), v3(x + l - 0.06f, y, z + 0.035f), v3(x - l + 0.06f, y, z + 0.035f), v3(0, 1, 0), pit ? 0x5E8F6A : 0xE6F7FF);
    }
  unlit(mb, false);
}

// --- near landscape (cells outside the map) ------------------------------------------------------

// A few small, cheap things on the strip around the map (the large silhouettes, dunes, hills and
// the jungle canopy, come from the style's landscape): tufts, stones, the odd sparse palm or pine.
// Nothing against the border walls; nothing at all if the style has no trees there (margin_trees).
void build_margin(MeshBuilder* mb, int i0, int j0, int i1, int j1) {
  const Style& S = *B.S;
  if (S.margin_trees <= 0.0f) return;
  for (int j = j0; j < j1; ++j)
    for (int i = i0; i < i1; ++i) {
      if (cell_ext(i, j) != C_VOID) continue;
      const int d = dist_out(i, j);
      if (d < 2 || d > 11) continue;
      // nothing right next to the cells of the map (inside the grid)
      bool near = false;
      for (int dz = -1; dz <= 1 && !near; ++dz)
        for (int dx = -1; dx <= 1; ++dx)
          if (cell_ext(i + dx, j + dz) != C_VOID) { near = true; break; }
      if (near) continue;
      const float wx = (float)i + B.ox + 0.5f, wz = (float)j + B.oz + 0.5f;
      const uint32_t h = hash2(i, j, 301);
      const float cl = fbm(wx, wz, 303, 6.0f);
      const float r = hf(i, j, 302);
      const Vec3 at = v3(wx + 0.6f * hs(i, j, 304), 0.0f, wz + 0.6f * hs(i, j, 305));
      const float tree_p = S.margin_trees * (cl > 0.5f ? 1.6f : 0.3f);
      if (r < tree_p) tree_at(mb, S, at, 0.9f + 0.35f * hf(i, j, 306), h, false);
      else if (r < tree_p + 0.015f) boulder(mb, S, at, 0.8f + 0.5f * hf(i, j, 307), h, false);
      else if (r < tree_p + 0.06f && cl > 0.45f) tuft(mb, at, 0.27f, S.margin_tuft, h);
    }
}

// --- large shapes -------------------------------------------------------------------------------

// Structures on top of the wall blocks whose center is in the chunk of cells [cx0, cx1) x [cz0, cz1).
void build_blocks_in(MeshBuilder* mb, int cx0, int cz0, int cx1, int cz1) {
  const Style& S = *B.S;
  if (!S.block_piece) return;
  for (int b = 0; b < B.nblocks; ++b) {
    const int bx = B.blk[b][0], bz = B.blk[b][1], bw = B.blk[b][2], bh = B.blk[b][3];
    const int mx = bx + bw / 2, mz = bz + bh / 2;
    if (mx < cx0 || mx >= cx1 || mz < cz0 || mz >= cz1) continue;
    const Vec3 a = ccenter(bx, bz), c = ccenter(bx + bw - 1, bz + bh - 1);
    const float x0 = a.x - 0.5f, z0 = a.z - 0.5f, x1 = c.x + 0.5f, z1 = c.z + 0.5f;
    const Vec3 mid = v3(0.5f * (x0 + x1), 0.0f, 0.5f * (z0 + z1));
    const float shortest = (float)(bw < bh ? bw : bh);
    BlockRect r;
    r.bx = bx; r.bz = bz; r.bw = bw; r.bh = bh;
    r.x0 = x0; r.z0 = z0; r.x1 = x1; r.z1 = z1;
    r.mid = mid;
    r.shortest = shortest;
    S.block_piece(mb, S, r);
  }
}

void build_landscape(void) {
  if (B.S->landscape) B.S->landscape(*B.S);
  for (int k = 0; k < TILE_N * TILE_N; ++k) {
    MeshBuilder* mb = &g_tile[k];
    if (mb->nt == 0 || B.out->nscenery >= LV_MAX_SCENERY) { free(mb->v); free(mb->t); mb_init(mb); continue; }
    B.out->scenery[B.out->nscenery++] = mb_finish(mb);
  }
}

// --- gates ---------------------------------------------------------------------------------------

// Leaves (0.5.4: swing gates, before that a portcullis that went down into the ground): each one
// with the hinge at the origin and, when closed, along +X (the leaf at end u0) or -X (the one at
// end u1) for the west-east gates, along Z for the north-south ones. game_draw.cpp turns them.
void build_gate_leaf(int gi, int side) {
  const Style& S = *B.S;
  const Level* L = B.L;
  const Gate& gt = L->gates[gi];
  Vec3 hinge, dir;
  float len;
  level_gate_leaf(L, gi, side, 0.0f, &hinge, &dir, &len);
  const float sg = side ? -1.0f : 1.0f;
  const bool horiz = gt.horiz;
  MeshBuilder mb;
  mb_init(&mb);
  // s: from the hinge towards the center of the gate; w: half thickness.
  GateLeaf g;
  g.mb = &mb;
  g.S = &S;
  g.gi = gi;
  g.side = side;
  g.horiz = horiz;
  g.sg = sg;
  g.len = len;
  if (S.gate_leaf) {
    S.gate_leaf(g);
  } else {
    // Iron railing with spear-point tips, two dark crossbars.
    g.box(-0.08f, 0.08f, 0.0f, 1.72f, 0.08f, S.gate_metal, 0.02f, 0.03f);
    g.tip(0.0f, 1.72f, 0.08f, 0.08f, 0.2f, 0xF2C94C, 0.03f);
    for (float s = 0.32f; s < len - 0.3f; s += 0.48f) {
      g.box(s - 0.07f, s + 0.07f, 0.0f, 1.6f, 0.07f, S.gate_metal, 0.02f, 0.03f);
      g.tip(s, 1.6f, 0.07f, 0.06f, 0.17f, S.gate_metal, 0.03f);
    }
    g.box(len - 0.14f, len, 0.0f, 1.6f, 0.07f, S.gate_metal, 0.02f, 0.03f);
    g.tip(len - 0.07f, 1.6f, 0.07f, 0.06f, 0.17f, S.gate_metal, 0.03f);
    g.box(-0.06f, len, 0.30f, 0.44f, 0.1f, S.gate_dark, 0.02f, 0.03f);
    g.box(-0.06f, len, 1.12f, 1.26f, 0.1f, S.gate_dark, 0.02f, 0.03f);
  }
  B.out->gate_leaf[gi][side] = mb_finish(&mb);
}

// Static parts around the gates (obelisks, jambs, towers): they stay even with the gate open.
// They stand on the wall cells next to the gate; no roofs over the passage, which would hide the
// gate from the camera.
void build_gate_frame(MeshBuilder* mb, int gi) {
  const Level* L = B.L;
  const Style& S = *B.S;
  const Gate& gt = L->gates[gi];
  const Vec3 a = cell_center(L, gt.x0, gt.z0), b = cell_center(L, gt.x1, gt.z1);
  const bool horiz = gt.horiz;
  const float u0 = horiz ? a.x - 0.5f : a.z - 0.5f, u1 = horiz ? b.x + 0.5f : b.z + 0.5f;
  const float c = horiz ? a.z : a.x;
  auto P = [&](float u, float y, float w) { return horiz ? v3(u, y, c + w) : v3(c + w, y, u); };
  for (int side = 0; side < 2; ++side) {
    const float u = side ? u1 + 0.42f : u0 - 0.42f;
    const Vec3 base = P(u, 0.0f, 0.0f);
    if (S.gate_post) S.gate_post(mb, S, base);
    else obox(mb, base + v3(-0.32f, 0, -0.32f), base + v3(0.32f, 2.2f, 0.32f), 0.04f, S.wall_trim, S.outline, 0.04f);
  }
  const float um = 0.5f * (u0 + u1), span = u1 - u0;
  if (S.gate_top) S.gate_top(mb, S, P(um, 0.0f, 0.0f), horiz ? 0.0f : D_HALF_PI, span);
}

// --- moving objects in the map's style ------------------------------------------------------------

// (0.6) Target of the task "abbatti": by default a totem of three carved blocks, with glowing eyes and
// mouth (the style's target hook can replace it). The signs are separate meshes in three brightnesses
// (the drawing pulses between them); DM_RUBBLE is the stump and the pieces left when it is down.
void build_target(MeshBuilder* mb, int d) {
  const Style& S = *B.S;
  const uint32_t stone = S.target_stone, stone2 = lighten(stone, 0.12f);
  const uint32_t ink = TARGET_INK;
  if (d == DM_RUBBLE) {
    const Part p = part(mb);
    taper_box(mb, v3(0, 0, 0), 0.4f, 0.36f, 0.0f, 0.16f, stone2);
    taper_box(mb, v3(0.03f, 0, -0.02f), 0.27f, 0.2f, 0.16f, 0.36f, stone);
    outline(mb, p, 0.035f, ink);
    for (int k = 0; k < 5; ++k) {
      const float a = 1.3f * (float)k + 0.4f, r = 0.36f + 0.05f * (float)(k & 1);
      const Part q = part(mb);
      mb_bevel_box(mb, v3(-0.11f, 0.0f, -0.08f), v3(0.11f, 0.13f + 0.03f * (float)(k % 3), 0.08f), 0.03f, k & 1 ? stone : stone2);
      place(mb, q, v3(r * d_cos(a), 0.0f, r * d_sin(a)), a * 1.7f, 0.9f + 0.1f * (float)(k % 2));
    }
    return;
  }
  if (S.target) {
    S.target(mb, S, d);
    return;
  }
  if (d == DM_TARGET) {
    const Part p = part(mb);
    const uint32_t band = S.target_band, band2 = S.target_band2;
    mb_bevel_box(mb, v3(-0.4f, 0.0f, -0.4f), v3(0.4f, 0.2f, 0.4f), 0.04f, stone2);
    mb_bevel_box(mb, v3(-0.32f, 0.2f, -0.32f), v3(0.32f, 0.9f, 0.32f), 0.05f, stone);
    mb_bevel_box(mb, v3(-0.36f, 0.9f, -0.36f), v3(0.36f, 1.02f, 0.36f), 0.03f, band);
    mb_bevel_box(mb, v3(-0.3f, 1.02f, -0.3f), v3(0.3f, 1.62f, 0.3f), 0.05f, stone2);
    mb_bevel_box(mb, v3(-0.62f, 1.62f, -0.16f), v3(0.62f, 1.76f, 0.16f), 0.04f, band2);       // the wings
    mb_bevel_box(mb, v3(-0.3f, 1.76f, -0.3f), v3(0.3f, 2.24f, 0.3f), 0.06f, stone);
    pyramid(mb, v3(0, 2.24f, 0), 0.22f, 0.22f, 0.24f, band, band, 0.0f, 0, 0.0f);
    outline(mb, p, 0.045f, ink);
    return;
  }
  // The glowing signs, unlit, a hair's breadth out of the faces.
  const uint32_t col = TARGET_GLOW[d - DM_TARGET_GLOW0];
  unlit(mb, true);
  for (int f = 0; f < 4; ++f) {
    glow_quad(mb, f, 2.04f, -0.12f, 0.06f, 0.055f, 0.312f, col);                  // eyes of the top face
    glow_quad(mb, f, 2.04f, 0.12f, 0.06f, 0.055f, 0.312f, col);
    glow_quad(mb, f, 1.86f, 0.0f, 0.13f, 0.03f, 0.312f, col);
    glow_quad(mb, f, 1.36f, 0.0f, 0.09f, 0.09f, 0.312f, col);                     // the sign on the middle block
    glow_quad(mb, f, 0.55f, -0.1f, 0.035f, 0.16f, 0.332f, col);
    glow_quad(mb, f, 0.55f, 0.1f, 0.035f, 0.16f, 0.332f, col);
  }
  unlit(mb, false);
}

void build_dyn_meshes(void) {
  const Style& S = *B.S;
  for (int d = 0; d < DM_COUNT; ++d) {
    MeshBuilder mb;
    mb_init(&mb);
    switch (d) {
      case DM_BUSH: {
        if (S.bush) {
          S.bush(&mb, S);
          break;
        }
        // round bush with three humps (with flowers if the style has them)
        const uint32_t c0 = S.bush0, c1 = S.bush1;
        Part p = part(&mb);
        mb_ellipsoid(&mb, v3(0, 0.4f, 0), v3(0.48f, 0.4f, 0.45f), 7, 3, c0);
        mb_ellipsoid(&mb, v3(0.24f, 0.35f, 0.2f), v3(0.3f, 0.3f, 0.29f), 5, 3, c1);
        mb_ellipsoid(&mb, v3(-0.24f, 0.37f, -0.14f), v3(0.29f, 0.31f, 0.29f), 5, 3, c1);
        outline(&mb, p, 0.04f, S.bush_line);
        if (S.bush_flower) {
          const uint32_t fl = S.bush_flower;
          for (int k = 0; k < 4; ++k) {
            const float a = 1.6f * (float)k + 0.3f;
            pebble(&mb, v3(0.33f * d_cos(a), 0.56f + 0.06f * (float)(k & 1), 0.31f * d_sin(a)), 0.55f, fl);
          }
        }
        break;
      }
      case DM_GRASS: {
        if (S.grass) {
          S.grass(&mb, S);
          break;
        }
        // tall grass
        Part p = part(&mb);
        dome(&mb, v3(0, 0, 0), 0.46f, 0.14f, 0.46f, 7, 1, 0x9AA048);
        outline(&mb, p, 0.03f, 0x3A3A14);
        blades(&mb, 14, 0.42f, 0.75f, 0.3f, 0.07f, 0xB9C460, 0xA2AE4E, 7);
        break;
      }
      case DM_CRATE: case DM_CRATE_TAL: {
        const bool tal = d == DM_CRATE_TAL;
        if (S.crate) {
          S.crate(&mb, S, tal);
          break;
        }
        const uint32_t mark = CRATE_MARK;
        // terracotta amphora (painted green and with the gems if the talisman is inside)
        const uint32_t clay = S.deco0, dark = mix(S.deco0, 0x000000, 0.25f);
        Part p = part(&mb);
        mb_ellipsoid(&mb, v3(0, 0.44f, 0), v3(0.37f, 0.44f, 0.37f), 7, 4, clay);
        pipe(&mb, v3(0, 0.0f, 0), v3(0, 0.1f, 0), 0.16f, 0.2f, 7, dark);
        pipe(&mb, v3(0, 0.8f, 0), v3(0, 0.95f, 0), 0.15f, 0.12f, 7, clay);
        mb_cylinder(&mb, v3(0, 0.93f, 0), 0.2f, 0.2f, 0.07f, 7, lighten(clay, 0.1f));
        outline(&mb, p, 0.035f, 0x3A1E10);
        pipe(&mb, v3(0.13f, 0.88f, 0), v3(0.3f, 0.62f, 0), 0.04f, 0.04f, 4, dark);
        pipe(&mb, v3(-0.13f, 0.88f, 0), v3(-0.3f, 0.62f, 0), 0.04f, 0.04f, 4, dark);
        pipe(&mb, v3(0, 0.47f, 0), v3(0, 0.6f, 0), 0.382f, 0.37f, 7, tal ? mark : S.wall_band);
        if (tal) {
          unlit(&mb, true);
          for (int k = 0; k < 4; ++k) {
            const float a = D_HALF_PI * (float)k + 0.4f;
            const Vec3 c = v3(0.37f * d_cos(a), 0.33f, 0.37f * d_sin(a)), o = v3(d_cos(a), 0, d_sin(a));
            const Vec3 t = v3(-d_sin(a), 0, d_cos(a));
            quad_f(&mb, c + o * 0.02f + v3(0, 0.07f, 0), c + o * 0.02f + t * 0.06f, c + o * 0.02f + v3(0, -0.07f, 0), c + o * 0.02f - t * 0.06f, o, mark);
          }
          mb_disc(&mb, v3(0, 1.005f, 0), 0.13f, 7, mark);
          unlit(&mb, false);
        }
        break;
      }
      case DM_TARGET: case DM_TARGET_GLOW0: case DM_TARGET_GLOW1: case DM_TARGET_GLOW2: case DM_RUBBLE:
        build_target(&mb, d);
        break;
      case DM_TRAMP: {
        if (S.tramp) {
          S.tramp(&mb, S);
          break;
        }
        // trampoline: a drum (stretched skin, painted band, pegs)
        const uint32_t skin = S.tramp_skin, body = S.tramp_body;
        Part p = part(&mb);
        mb_cylinder(&mb, v3(0, 0, 0), 0.44f, 0.46f, 0.22f, 10, body);
        outline(&mb, p, 0.035f, 0x3A1E10);
        mb_cylinder(&mb, v3(0, 0.215f, 0), 0.475f, 0.475f, 0.05f, 10, skin);
        for (int k = 0; k < 5; ++k) {
          const float a = D_TWO_PI * (float)k / 5.0f + 0.3f;
          box5(&mb, v3(0.455f * d_cos(a) - 0.035f, 0.03f, 0.455f * d_sin(a) - 0.035f), v3(0.455f * d_cos(a) + 0.035f, 0.2f, 0.455f * d_sin(a) + 0.035f), S.deco1);
        }
        unlit(&mb, true);
        mb_ring(&mb, v3(0, 0.27f, 0), 0.17f, 0.27f, 10, S.deco1);
        unlit(&mb, false);
        break;
      }
      default: break;
    }
    B.out->dyn[d] = mb_finish(&mb);
  }
}

// (0.7) The escort of the task "scorta" when the style has its own (Style::escort), only if a zone of
// the map has the task; otherwise LevelMeshes::escort stays empty and the Earth's cart is drawn.
void build_escort(void) {
  const Style& S = *B.S;
  if (!S.escort) return;
  bool any = false;
  for (int z = 0; z < B.L->nzones; ++z) any |= B.L->zones[z].ntrack > 0;
  if (!any) return;
  for (int k = 0; k < ESC_COUNT; ++k) {
    MeshBuilder mb;
    mb_init(&mb);
    S.escort(&mb, S, k);
    B.out->escort[k] = mb_finish(&mb);
  }
}

// --- distant scenery -----------------------------------------------------------------------------

// Ground beyond the extended grid: four large rectangles at the height of the edge, without
// overlaps, as far as the menu cameras reach (120 m); under everything a plane of the same color
// as the ground, which covers any one-pixel cracks between the pieces of the ground (with the
// cenote it lies below its water).
void build_far_ground(void) {
  const float x0 = B.ox, x1 = (float)B.ew + B.ox, z0 = B.oz, z1 = (float)B.eh + B.oz;
  const float F = 130.0f;
  const uint32_t c = B.krgb[keyat(0, 0)];
  const float rects[4][4] = { { -F, -F, F, z0 }, { -F, z1, F, F }, { -F, z0, x0, z1 }, { x1, z0, F, z1 } };
  for (int r = 0; r < 4; ++r) {
    if (B.out->nscenery >= LV_MAX_SCENERY) return;
    MeshBuilder mb;
    mb_init(&mb);
    quad_up(&mb, rects[r][0], rects[r][1], rects[r][2], rects[r][3], B.far_y, c);
    B.out->scenery[B.out->nscenery++] = mb_finish(&mb);
  }
  if (B.out->nscenery >= LV_MAX_SCENERY) return;
  MeshBuilder mb;
  mb_init(&mb);
  quad_up(&mb, x0, z0, x1, z1, B.pits ? PIT_WATER_Y - 0.6f : B.far_y - 0.45f, B.krgb[TK_FLOOR * 4 + 1]);
  B.out->scenery[B.out->nscenery++] = mb_finish(&mb);
}

}  // namespace

}  // namespace mapstyle

using namespace mapstyle;

const StyleInfo& level_style_info(int style) { return style_of(style).info; }

// (0.9) The colours of the ground that burns: the style's (StyleAir), or the common ones.
uint32_t style_lava(int style) { const uint32_t c = style_of(style).info.air.lava; return c ? c : 0xFF6A1A; }
uint32_t style_lava_glow(int style) { const uint32_t c = style_of(style).info.air.lava_glow; return c ? c : 0xFFC04A; }
uint32_t style_acid(int style) { const uint32_t c = style_of(style).info.air.acid; return c ? c : 0x6CC834; }
uint32_t style_crust(int style) { const uint32_t c = style_of(style).info.air.crust; return c ? c : 0x3A2E2A; }
uint32_t style_crack(int style) { const uint32_t c = style_of(style).info.air.crack; return c ? c : 0x1A1210; }
uint32_t style_flow(int style) { const uint32_t c = style_of(style).info.air.flow; return c ? c : 0x2F7FA8; }
uint32_t style_ice(int style) { const uint32_t c = style_of(style).info.air.ice; return c ? c : 0x9CDCE8; }
uint32_t style_night(int style) {
  const Style& S = style_of(style);
  return S.info.air.night ? S.info.air.night : mix(lighten(S.floor, -0.35f), 0x1A2A4A, 0.35f);
}
// (0.10) The sun on a map of a style that has no colours for it (a hand-made map with "sole:" and a style of the Earth, the
// Moon, Mars or Venus): a dark blue shade from its floor, its softer edge a quarter of the way back to the floor, the sky
// whitening towards Mercury's.
uint32_t style_shade(int style) {
  const Style& S = style_of(style);
  return S.info.air.shade ? S.info.air.shade : mix(lighten(S.floor, -0.7f), 0x18244A, 0.6f);
}
uint32_t style_shade_soft(int style) {
  const Style& S = style_of(style);
  return S.info.air.shade_soft ? S.info.air.shade_soft : mix(style_shade(style), S.floor, 0.25f);
}
uint32_t style_sun_sky(int style) {
  const uint32_t c = style_of(style).info.air.sun_sky;
  return c ? c : 0xF4F2EA;
}
uint32_t style_sea(int style, int k) {
  const StyleAir& a = style_of(style).info.air;
  const uint32_t c = k == 0 ? a.sea0 : (k == 1 ? a.sea1 : a.sea2);
  static const uint32_t DEF[3] = { 0xF2E2C4, 0xD8A866, 0xB8643A };   // cream, ochre, rust
  return c ? c : DEF[k < 0 || k > 2 ? 0 : k];
}
uint32_t style_lee(int style) {
  const Style& S = style_of(style);
  return S.info.air.lee ? S.info.air.lee : mix(lighten(S.floor, -0.45f), 0x2A4A6A, 0.45f);
}
int crust_turn(int cx, int cz) { return (int)(hash2(cx, cz, 91) & 3u); }

void level_meshes_free(LevelMeshes* m) {
  for (int i = 0; i < m->nchunks; ++i) mesh_free(&m->chunk[i]);
  m->nchunks = 0;
  for (int i = 0; i < m->nscenery; ++i) mesh_free(&m->scenery[i]);
  m->nscenery = m->scenery_ground = 0;
  for (int i = 0; i < DM_COUNT; ++i) mesh_free(&m->dyn[i]);
  for (int i = 0; i < ESC_COUNT; ++i) mesh_free(&m->escort[i]);
  for (int i = 0; i < LV_MAX_GATES; ++i) {
    mesh_free(&m->gate_leaf[i][0]);
    mesh_free(&m->gate_leaf[i][1]);
  }
}

void level_build_mesh(const Level& level, LevelMeshes* out) {
  level_meshes_free(out);
  const Level* L = &level;
  B.L = L;
  B.out = out;
  B.S = &style_of(L->style);
  B.MW = LV_MARGIN_X;
  B.MN = LV_MARGIN_N;
  B.ew = L->W + 2 * LV_MARGIN_X;
  B.eh = L->H + LV_MARGIN_N + LV_MARGIN_S;
  B.ox = -(float)B.MW - (float)L->W * 0.5f;
  B.oz = -(float)B.MN - (float)L->H;
  B.far_y = 0.0f;
  B.pits = false;
  for (int cz = 0; cz < L->H; ++cz)
    for (int cx = 0; cx < L->W; ++cx) B.pits |= L->cell[cz][cx] == C_PIT;
  setup_keys();
  compute_keys();
  g_nst = 0;

  g_ncx = (B.ew + LV_CHUNK - 1) / LV_CHUNK;
  g_ncz = (B.eh + LV_CHUNK - 1) / LV_CHUNK;
  for (int k = 0; k < g_ncx * g_ncz && k < LV_MAX_CHUNKS; ++k) mb_init(&g_cmb[k]);
  for (int k = 0; k < TILE_N * TILE_N; ++k) mb_init(&g_tile[k]);
  for (int kz = 0; kz < g_ncz; ++kz)
    for (int kx = 0; kx < g_ncx; ++kx) {
      if (kz * g_ncx + kx >= LV_MAX_CHUNKS) break;
      MeshBuilder& mb = g_cmb[kz * g_ncx + kx];
      const int i0 = kx * LV_CHUNK, j0 = kz * LV_CHUNK;
      const int i1 = i0 + LV_CHUNK < B.ew ? i0 + LV_CHUNK : B.ew, j1 = j0 + LV_CHUNK < B.eh ? j0 + LV_CHUNK : B.eh;
      // vertices: the last chunk of every row also takes the vertex of the outer edge
      build_ground(&mb, i0, j0, i1 == B.ew ? B.ew + 1 : i1, j1 == B.eh ? B.eh + 1 : j1);
      build_cells(&mb, i0 - B.MW, j0 - B.MN, i1 - B.MW, j1 - B.MN);
      build_blocks_in(&mb, i0 - B.MW, j0 - B.MN, i1 - B.MW, j1 - B.MN);
      build_margin(&mb, i0, j0, i1, j1);
      water_glints(&mb, i0, j0, i1, j1);
      for (int gi = 0; gi < L->ngates; ++gi) {
        const Gate& gt = L->gates[gi];
        const int gx = (gt.x0 + gt.x1) / 2 + B.MW, gz = (gt.z0 + gt.z1) / 2 + B.MN;
        if (gx >= i0 && gx < i1 && gz >= j0 && gz < j1) build_gate_frame(&mb, gi);
      }
    }
  build_landscape();
  for (int k = 0; k < g_ncx * g_ncz && k < LV_MAX_CHUNKS; ++k) {
    MeshBuilder& mb = g_cmb[k];
    if (mb.nt == 0) {
      free(mb.v);
      free(mb.t);
      mb_init(&mb);
      continue;
    }
    out->chunk[out->nchunks++] = mb_finish(&mb);
  }
  out->scenery_ground = out->nscenery;
  build_far_ground();
  build_dyn_meshes();
  build_escort();
  for (int gi = 0; gi < L->ngates; ++gi) {
    build_gate_leaf(gi, 0);
    build_gate_leaf(gi, 1);
  }
}

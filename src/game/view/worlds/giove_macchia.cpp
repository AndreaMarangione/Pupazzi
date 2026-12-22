// Giove (Jupiter, 0.11): the look of the Great Red Spot, the boss of La Grande Macchia Rossa, and of its blocks of ice
// (SK_ICE). Its rows are in worlds/looks.cpp (BOSS_LOOKS, SHOT_LOOKS), its actions (MA_*), the times it shares with the rules
// and what each field of Boss means for it in game/sim/worlds/giove.h; its rules in game/sim/worlds/giove_macchia.cpp. Its
// marks on the ground (the sectors of its arms, the circles of the lightning and of the ice) are the common ones
// (game_draw.cpp, push_markers).
//
// An original living hurricane seen from above, low over the red void, in the cartoon style with a dark outline: a wide
// disc of clouds in bands of crimson, red, orange and cream that turns on itself (Boss::phase), three raised ribbons of
// white cloud curling along its spiral arms (they trail behind the turn) and the bands streaked lighter along them. Round its
// edge the clouds fray: torn wisps stick out of the rim and turn a little slower than the disc, shreds tear off and fade. In
// the middle the wall of the eye, a raised ring of white and cream cloud that turns faster, and in it the eye: a big white
// eye with a glowing golden iris that looks at the hero it is after (Boss::face). Shut (Boss::shut), an eyelid of pink cloud
// with puffs on it covers it, the dark line where it closes and three lashes: a sleeping eye; it trembles before the eye
// opens, rolls back over the top in EYE_LID_T frames and rolls down again at the end; while the eye is open a ring of light
// shines round its wall. Lightning flickers in its clouds, often while it calls the bolts and while it swells. While its arms
// of storm wind up it spins faster and its ribbons reach out; when they strike, streaks of wind sweep along their sectors.
// It swells while it roars (Boss::roar) and bounces when it throws (Boss::sq). Beaten, its eye shuts in peace, it slows down
// to a stop and sinks into the clouds, flattening, and fades. Low and wide: everything stays within the solid that
// tests/test_giove_boss.cpp checks (PROFILE: 2.95 m round its middle, as high as its eye in the middle and lower and lower
// towards its edge, swollen as much as it swells), so that it never covers the heroes nor the circles on the ground round it.
// Triangles: about 1,250-1,560 in every pose (tests/test_giove_boss.cpp, case 17: at most 1,800).
#include "game/view/draw_int.h"
#include "game/sim/worlds/giove.h"

namespace look {

using namespace giove;

namespace {

struct MacchiaMeshes {
  Mesh body;            // the disc of clouds: its edge and its belly, its top in bands streaked along the spirals (origin: its middle)
  Mesh arms;            // the ribbons of cloud along its three spiral arms
  Mesh wall;            // the wall of the eye: a ring of white and cream cloud round the middle
  Mesh fringe;          // the frayed edge: torn wisps along its rim
  Mesh shred;           // a wisp tearing off the rim (1 long along +Z: it is scaled)
  Mesh eye;             // the ball of the eye: white, looking along +Z (origin: its middle)
  Mesh iris;            // its golden iris, the pupil and a glint (the eye's coordinates; not drawn when it is shut: under the lid)
  Mesh lid;             // the eyelid of cloud over the front of the eye (shut: in the eye's coordinates)
  Mesh spark;           // a flash of lightning in its clouds (flat, unlit, 1 long along +Z)
  Mesh flash;           // the light of the flash on the clouds round it (flat, unlit, a star of radius 1)
  Mesh halo;            // the ring of light round the wall of the open eye (flat, unlit, radius 1)
  Mesh gust;            // the streaks of wind of an arm of storm that strikes (flat, unlit, along +Z from its middle)
  Mesh ice;             // a block of ice (SK_ICE: its middle at the origin, about 1.4 across: it is scaled)
};
MacchiaMeshes MA;

const uint32_t OUTLINE = 0x2A0A0C;
const uint32_t CRIMSON = 0xA2281C, RED = 0xC93E27, ORANGE = 0xE8692F, CREAM = 0xF6CF9A, PEACH = 0xEE8A42, DEEP = 0x8A2018;
const uint32_t WHITE = 0xFFF3E0, STREAK = 0xFFE3BC, TAIL = 0xF8C690, BELLY = 0x6E1C16;
const uint32_t LID = 0xE9BFB2, LID_PUFF = 0xF6DCD2, LASH = 0x2A0A0C;
const uint32_t ICE = 0xBFE6FA, ICE2 = 0xE4F7FF, ICE_INK = 0x23506E;

// The top of the disc from its rim to its middle: (radius, height above its middle); the colour of each band (from the rim
// inwards: between two points of the profile, the last one round the middle under the eye).
const int NTOP = 8;
const float TOP[NTOP][2] = { { 2.62f, 0.0f }, { 2.48f, 0.14f }, { 2.2f, 0.27f }, { 1.86f, 0.38f },
                             { 1.5f, 0.47f },  { 1.14f, 0.54f }, { 0.7f, 0.5f },  { 0.0f, 0.44f } };
const uint32_t BAND[NTOP - 1] = { CRIMSON, RED, ORANGE, CREAM, PEACH, RED, DEEP };
const int SEG = 20;                                   // round the disc
const float EDGE_LOW_R = 2.58f, EDGE_LOW_Y = -0.22f, BELLY_Y = -0.46f;
// The spiral arms: three, trailing behind the turn by ARM_TWIST radians a metre; their ribbons from ARM_IN to ARM_OUT, ARM_W
// wide on each side and ARM_H high at the wall of the eye, thinner and lower outwards.
const float ARM_TWIST = 1.25f, ARM_IN = 1.0f, ARM_OUT = 2.55f, ARM_W = 0.24f, ARM_H = 0.13f;
// The wall of the eye (a ring of radius WALL_R, its section WALL_T, WALL_Y up), the eye (radius EYE_R, its middle EYE_Y up,
// looking EYE_UP radians up), its lid (LID_R round the middle of the eye, over the front of it as far as 100 degrees from
// where it looks, the cosine of 80 degrees from behind it: LID_EDGE; rolled back LID_ROLL radians when it is open).
const float WALL_R = 1.12f, WALL_T = 0.24f, WALL_Y = 0.6f;
const float EYE_R = 0.78f, EYE_Y = 0.64f, EYE_UP = 0.75f;
const float LID_R = 0.9f, LID_EDGE = 0.17f, LID_ROLL = 2.2f;
// How much it swells at the top of its roar, how much it breathes, how far its squash goes (only up and down).
const float SWELL_K = 0.1f, BREATH = 0.012f, SQ_MAX = 0.06f;
// How much slower than the disc its frayed edge turns (radians a second).
const float EDGE_LAG = 0.12f;

float top_at(float r) {
  if (r >= TOP[0][0]) return TOP[0][1];
  for (int k = 0; k + 1 < NTOP; ++k)
    if (r >= TOP[k + 1][0]) return lerpf(TOP[k][1], TOP[k + 1][1], (TOP[k][0] - r) / (TOP[k][0] - TOP[k + 1][0]));
  return TOP[NTOP - 1][1];
}

// The yaw of spiral arm i at radius r (in its own coordinates).
float arm_line(int i, float r) { return D_TWO_PI * (float)i / 3.0f - ARM_TWIST * (r - ARM_IN); }

// The colour of a piece of its top at yaw a and radius r in the band of colour c: lighter on the streak that follows an arm.
uint32_t streak_col(uint32_t c, float a, float r) {
  float s = 3.0f * (a + ARM_TWIST * (r - ARM_IN)) / D_TWO_PI + 0.12f;
  s -= floorf(s);
  return s < 0.3f ? rgb_mix(c, STREAK, 0.35f) : c;
}

void build_body(void) {
  // Its edge and its belly first (the outline goes round them: its silhouette), then its top.
  int up[SEG], lo[SEG];
  for (int j = 0; j < SEG; ++j) {
    const Vec3 d = dir_yaw(D_TWO_PI * (float)j / (float)SEG);
    up[j] = mb_vert(&B, d * TOP[0][0] + v3(0.0f, TOP[0][1], 0.0f));
    lo[j] = mb_vert(&B, d * EDGE_LOW_R + v3(0.0f, EDGE_LOW_Y, 0.0f));
  }
  const int bot = mb_vert(&B, v3(0.0f, BELLY_Y, 0.0f));
  for (int j = 0; j < SEG; ++j) {
    const int j1 = (j + 1) % SEG;
    tri_from(up[j], lo[j], lo[j1], v3(0.0f, -0.1f, 0.0f), CRIMSON);
    tri_from(up[j], lo[j1], up[j1], v3(0.0f, -0.1f, 0.0f), CRIMSON);
    tri_from(bot, lo[j1], lo[j], v3(0.0f, 0.3f, 0.0f), BELLY);
  }
  outline(0.07f, OUTLINE);
  int ring[NTOP - 1][SEG];
  for (int k = 0; k < NTOP - 1; ++k)
    for (int j = 0; j < SEG; ++j) ring[k][j] = mb_vert(&B, dir_yaw(D_TWO_PI * (float)j / (float)SEG) * TOP[k][0] + v3(0.0f, TOP[k][1], 0.0f));
  const int mid = mb_vert(&B, v3(0.0f, TOP[NTOP - 1][1], 0.0f));
  const Vec3 below = v3(0.0f, -6.0f, 0.0f);
  for (int j = 0; j < SEG; ++j) {
    const int j1 = (j + 1) % SEG;
    const float a = D_TWO_PI * ((float)j + 0.5f) / (float)SEG;
    for (int k = 0; k + 2 < NTOP; ++k) {
      const uint32_t c = k >= 1 && k <= 4 ? streak_col(BAND[k], a, 0.5f * (TOP[k][0] + TOP[k + 1][0])) : BAND[k];
      tri_from(ring[k][j], ring[k + 1][j], ring[k + 1][j1], below, c);
      tri_from(ring[k][j], ring[k + 1][j1], ring[k][j1], below, c);
    }
    tri_from(mid, ring[NTOP - 2][j1], ring[NTOP - 2][j], below, BAND[NTOP - 2]);
  }
  skip_outline();
}

// The ribbons of the arms: along each arm a ridge of cloud with its two edges on the top of the disc, from under the wall of
// the eye to the rim, thinner, lower and warmer outwards.
void build_arms(void) {
  const int n = 8;
  const Vec3 below = v3(0.0f, -6.0f, 0.0f);
  for (int i = 0; i < 3; ++i) {
    int l[n + 1], m[n + 1], rt[n + 1];
    for (int s = 0; s <= n; ++s) {
      const float u = (float)s / (float)n, r = ARM_IN + (ARM_OUT - ARM_IN) * u;
      const Vec3 c = dir_yaw(arm_line(i, r)) * r, ahead = dir_yaw(arm_line(i, r + 0.05f)) * (r + 0.05f);
      const Vec3 t = normalize(ahead - c), side = v3(t.z, 0.0f, -t.x);
      const float w = ARM_W * (1.0f - 0.75f * u) + 0.02f, h = ARM_H * (1.0f - 0.6f * u);
      const Vec3 pl = c + side * w, pr = c - side * w;
      l[s] = mb_vert(&B, v3(pl.x, top_at(length(pl)) + 0.01f, pl.z));
      rt[s] = mb_vert(&B, v3(pr.x, top_at(length(pr)) + 0.01f, pr.z));
      m[s] = mb_vert(&B, v3(c.x, top_at(r) + h, c.z));
    }
    for (int s = 0; s < n; ++s) {
      const uint32_t col = s < 3 ? WHITE : (s < 6 ? STREAK : TAIL);
      tri_from(l[s], m[s], m[s + 1], below, col);
      tri_from(l[s], m[s + 1], l[s + 1], below, col);
      tri_from(m[s], rt[s], rt[s + 1], below, col);
      tri_from(m[s], rt[s + 1], m[s + 1], below, col);
    }
  }
  skip_outline();
}

// The wall of the eye: a ring with a section like a ridge (outer side, top, inner side, bottom); its outer slope white and
// cream in turn round it (so that its turning is seen), its inner slope peach round the eye.
void build_wall(void) {
  const int su = 16, sv = 4;
  const int fv = B.nv;
  for (int j = 0; j < su; ++j) {
    const Vec3 d = dir_yaw(D_TWO_PI * (float)j / (float)su);
    for (int k = 0; k < sv; ++k) {
      const float th = D_TWO_PI * (float)k / (float)sv;
      mb_vert(&B, d * (WALL_R + WALL_T * d_cos(th)) + v3(0.0f, WALL_Y + 0.8f * WALL_T * d_sin(th), 0.0f));
    }
  }
  for (int j = 0; j < su; ++j) {
    const int j1 = (j + 1) % su;
    const Vec3 ctr = dir_yaw(D_TWO_PI * ((float)j + 0.5f) / (float)su) * WALL_R + v3(0.0f, WALL_Y, 0.0f);
    for (int k = 0; k < sv; ++k) {
      const int k1 = (k + 1) % sv;
      const uint32_t c = k == 0 ? (((j >> 1) & 1) ? CREAM : WHITE) : (k == 1 ? PEACH : RED);
      const int a = fv + j * sv + k, b = fv + j1 * sv + k, cc = fv + j1 * sv + k1, d = fv + j * sv + k1;
      tri_from(a, b, cc, ctr, c);
      tri_from(a, cc, d, ctr, c);
    }
  }
  outline(0.045f, OUTLINE);
}

// The frayed edge: torn wisps sticking out of the rim, long round it and turned a little outwards, in the colours of the rim.
void build_fringe(void) {
  static const uint32_t COL[3] = { CRIMSON, RED, 0xF0A070 };
  const int n = 11;
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.35f * (float)(k % 3)) / (float)n, r = 2.58f + 0.03f * (float)((k * 7) % 3);
    const float along = 0.4f + 0.1f * (float)((k * 5) % 3);
    ell_rot(dir_yaw(a) * r + v3(0.0f, 0.03f, 0.0f), v3(0.19f, 0.1f, along), xf_rot_y(a + D_HALF_PI + 0.25f), COL[k % 3], 5, 2);
  }
  outline(0.045f, OUTLINE);
}

// The eyelid: a cap of cloud over the front of the eye (the eye looks along +Z), three puffs on it, the dark line where it
// closes, sagging a little in the middle, and three lashes hanging from it.
void build_lid(void) {
  shell(v3(0.0f, 0.0f, 0.0f), v3(LID_R, LID_R * 0.95f, LID_R), 10, 5, v3(0.0f, 0.0f, -1.0f), LID_EDGE, LID, false);
  static const float PUFF[3][3] = { { 0.0f, 0.78f, 0.62f }, { 0.55f, 0.6f, 0.58f }, { -0.55f, 0.6f, 0.58f } };
  for (const auto& p : PUFF) {
    const Vec3 d = normalize(v3(p[0], p[1], p[2]));
    ell(d.x * LID_R * 0.92f, d.y * LID_R * 0.92f, d.z * LID_R * 0.92f, 0.3f, 0.2f, 0.3f, LID_PUFF, 5, 3);
  }
  outline(0.05f, OUTLINE);
  const int n = 6;
  Vec3 q[n + 1];
  for (int s = 0; s <= n; ++s) {
    const float f = -0.95f + 1.9f * (float)s / (float)n;
    q[s] = normalize(v3(d_sin(f), -0.08f - 0.12f * d_cos(1.6f * f), d_cos(f))) * (LID_R * 0.97f + 0.02f);
  }
  for (int s = 0; s < n; ++s) tube(q[s], q[s + 1], 0.035f, LASH, 4);
  for (int s = 1; s < n; s += 2) cone(q[s], normalize(normalize(q[s]) * 0.6f + v3(0.0f, -0.8f, 0.0f)), 0.035f, 0.17f, LASH, 3);
  skip_outline();
}

}  // namespace

void build_spot(void) {
  begin();
  build_body();
  end(&MA.body);
  begin();
  build_arms();
  end(&MA.arms);
  begin();
  build_wall();
  end(&MA.wall);
  begin();
  build_fringe();
  end(&MA.fringe);
  begin();
  ell(0.0f, 0.0f, 0.0f, 0.4f, 1.0f, 1.0f, 0xF8D8B8, 5, 2);       // (scaled: 0.1 high, about 0.3 long)
  outline(0.12f, OUTLINE);
  end(&MA.shred);
  // The eye: white where its lid covers it when it is shut, the colour of the lid behind (so that nothing white is seen of the
  // shut eye).
  begin();
  shell(v3(0.0f, 0.0f, 0.0f), v3(EYE_R, EYE_R * 0.94f, EYE_R), 12, 5, v3(0.0f, 0.0f, -1.0f), LID_EDGE, 0xFFFAF2, false);
  shell(v3(0.0f, 0.0f, 0.0f), v3(EYE_R, EYE_R * 0.94f, EYE_R), 12, 5, v3(0.0f, 0.0f, 1.0f), -LID_EDGE, LID, false);
  outline(0.045f, OUTLINE);
  end(&MA.eye);
  // The iris glowing, round from the front (its poles along +Z), a darker ring round it, the upright pupil, a glint.
  begin();
  unlit(true);
  ell_rot(v3(0.0f, 0.0f, 0.64f), v3(0.47f, 0.1f, 0.47f), xf_rot_x(D_HALF_PI), 0xC8501C, 14, 2);
  ell_rot(v3(0.0f, 0.0f, 0.67f), v3(0.38f, 0.14f, 0.38f), xf_rot_x(D_HALF_PI), 0xFFB52A, 12, 2);
  unlit(false);
  ell_rot(v3(0.0f, 0.0f, 0.75f), v3(0.14f, 0.09f, 0.25f), xf_rot_x(D_HALF_PI), 0x1A0808, 8, 2);
  skip_outline();
  shine(-0.13f, 0.16f, 0.77f, 0.065f);
  end(&MA.iris);
  begin();
  build_lid();
  end(&MA.lid);
  // A flash of lightning: a zigzag from its start to its end along +Z.
  begin();
  unlit(true);
  {
    static const float ZZ[6][2] = { { 0.0f, 0.0f }, { 0.14f, 0.22f }, { -0.06f, 0.42f }, { 0.12f, 0.62f }, { -0.04f, 0.82f }, { 0.05f, 1.0f } };
    const float w = 0.075f;
    for (int k = 0; k < 5; ++k)
      flat_quad(v3(ZZ[k][0] - w, 0.0f, ZZ[k][1]), v3(ZZ[k][0] + w, 0.0f, ZZ[k][1]), v3(ZZ[k + 1][0] + w, 0.0f, ZZ[k + 1][1]),
                v3(ZZ[k + 1][0] - w, 0.0f, ZZ[k + 1][1]), k & 1 ? 0xFFF6B8 : 0xFFFFFF);
  }
  unlit(false);
  end(&MA.spark);
  begin();
  unlit(true);
  {
    const int c = mb_vert(&B, v3(0.0f, 0.0f, 0.0f)), n = 7;
    for (int k = 0; k < n; ++k) {
      const float a0 = D_TWO_PI * (float)k / (float)n, a1 = D_TWO_PI * ((float)k + 0.5f) / (float)n, a2 = D_TWO_PI * (float)(k + 1) / (float)n;
      const int p0 = mb_vert(&B, dir_yaw(a0)), p1 = mb_vert(&B, dir_yaw(a1) * 0.45f), p2 = mb_vert(&B, dir_yaw(a2));
      tri_from(c, p0, p1, v3(0.0f, -1.0f, 0.0f), 0xFFF0A0);
      tri_from(c, p1, p2, v3(0.0f, -1.0f, 0.0f), 0xFFF0A0);
    }
  }
  unlit(false);
  end(&MA.flash);
  begin();
  unlit(true);
  mb_ring(&B, v3(0.0f, 0.0f, 0.0f), 1.0f, 1.14f, 24, 0xFFE07A);
  unlit(false);
  end(&MA.halo);
  // The streaks of wind of an arm: three arcs round its middle, thin at their ends.
  begin();
  unlit(true);
  {
    static const float RS[3] = { 3.7f, 5.8f, 7.8f };
    const int n = 6;
    for (int i = 0; i < 3; ++i)
      for (int s = 0; s < n; ++s) {
        const float a0 = -0.3f + 0.6f * (float)s / (float)n, a1 = -0.3f + 0.6f * (float)(s + 1) / (float)n;
        const float w0 = 0.1f * d_sin(D_PI * (float)s / (float)n) + 0.02f, w1 = 0.1f * d_sin(D_PI * (float)(s + 1) / (float)n) + 0.02f;
        flat_quad(dir_yaw(a0) * (RS[i] - w0), dir_yaw(a0) * (RS[i] + w0), dir_yaw(a1) * (RS[i] + w1), dir_yaw(a1) * (RS[i] - w1), 0xFFF0D8);
      }
  }
  unlit(false);
  end(&MA.gust);
}

// A block of ice: a rough chunk of pale blue with a smaller one stuck on it, a dark blue outline and two glints.
void build_ice(void) {
  begin();
  box_rot(v3(0.0f, 0.0f, 0.0f), v3(0.62f, 0.52f, 0.56f), xf_mul(xf_rot_y(0.35f), xf_rot_x(0.18f)), ICE, 0.16f);
  box_rot(v3(0.22f, 0.36f, 0.08f), v3(0.32f, 0.26f, 0.3f), xf_mul(xf_rot_y(-0.5f), xf_rot_z(0.45f)), ICE2, 0.09f);
  outline(0.07f, ICE_INK);
  shine(-0.22f, 0.3f, 0.52f, 0.09f);
  shine(0.32f, 0.62f, 0.22f, 0.06f);
  end(&MA.ice);
}

namespace {

// How far its eye is open (0 shut .. 1 open): the lid rolls back in the first EYE_LID_T frames it is open and down again in
// the last ones (Boss::idle_t: how long it stays open this time; Boss::check_t: how long still).
float eye_open(const Boss& b) {
  if (b.shut) return 0.0f;
  return smooth01(fminf((float)(b.idle_t - b.check_t), (float)b.check_t) / (float)EYE_LID_T);
}

// Lightning in its clouds: now and then a flash on its top (riding with it, in its coordinates: body), at a place and with a
// length the game's clock picks; often while it calls the bolts and while it swells.
void draw_sparks(const Game& g, const Boss& b, const Xform& body) {
  static const int SLOW[3] = { 47, 61, 73 }, FAST[3] = { 13, 17, 23 };
  const bool storm = b.alive && (b.roar > 0 || b.act == MA_BOLTS);
  for (int k = 0; k < (storm ? 3 : 2); ++k) {
    const uint32_t per = (uint32_t)(storm ? FAST[k] : SLOW[k]), t = g.tick + (uint32_t)(19 * k);
    if (t % per >= 5u) continue;
    uint32_t h = (t / per) * 2654435761u + (uint32_t)k * 40503u;
    h ^= h >> 13;
    h *= 0x5BD1E995u;
    h ^= h >> 15;
    const float a = D_TWO_PI * (float)(h & 1023u) / 1024.0f, r = 1.5f + 0.8f * (float)((h >> 10) & 255u) / 255.0f;
    const float len = 0.5f + 0.3f * (float)((h >> 18) & 15u) / 15.0f, turn = D_TWO_PI * (float)((h >> 22) & 63u) / 64.0f;
    const Vec3 p = dir_yaw(a) * r + v3(0.0f, top_at(r) + 0.1f, 0.0f);
    if (t % per < 2u)                                  // (its light on the clouds round it, the first two frames)
      push(&MA.flash, xf_mul(body, xf_mul(xf_translate(p + dir_yaw(turn) * (0.5f * len) - v3(0.0f, 0.01f, 0.0f)), xf_mul(xf_rot_y(turn * 1.3f), xf_scale(0.42f, 1.0f, 0.42f)))));
    push(&MA.spark, xf_mul(body, xf_mul(xf_translate(p), xf_mul(xf_rot_y(turn), xf_scale(len, 1.0f, len)))));
  }
}

// The streaks of wind of its arms that strike now: over each sector of its arms just fired (the common MK_SWEEP of radius
// ARM_R, for the few frames it stays after its blow), sweeping along it the way it turns.
void draw_arm_gusts(const Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive || m.kind != MK_SWEEP || fabsf(m.r - ARM_R) > 0.01f || fabsf(marker_sweep_half(m) - ARM_HALF) > 0.002f || m.t < m.fire_at) continue;
    const float u = clampf((float)(m.t - m.fire_at) / 6.0f, 0.0f, 1.0f);
    push(&MA.gust, at(m.pos.x, m.pos.y + 0.08f, m.pos.z, m.yaw + 0.7f * ARM_HALF * (2.0f * u - 1.0f)));
  }
}

}  // namespace

// The disc turns (Boss::phase; faster while its arms wind up and while it swells), the wall of the eye faster, the frayed edge
// slower; its eye looks at its target, under its lid while it is shut; it swells while it roars. Beaten, it calms down and
// sinks into the clouds.
void draw_spot(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  float sink = 0.0f, flat = 1.0f, spin = b.phase;
  if (!b.alive) {
    const float k = span((float)b.dead_t, 6.0f, 96.0f);
    sink = 2.1f * k;
    flat = 1.0f - 0.5f * k;
    spin += 1.4f * span((float)b.dead_t, 0.0f, 70.0f);           // (it slows down to a stop)
  }
  const float swell = b.alive && b.roar > 0 ? d_sin(D_PI * (1.0f - (float)b.roar / (float)SWELL_T)) : 0.0f;
  const float s = 1.0f + SWELL_K * swell + BREATH * d_sin(tk * 0.07f);
  const float sy = s * flat * (1.0f + clampf(b.sq, -SQ_MAX, SQ_MAX));
  const Vec3 c = v3(b.pos.x, b.pos.y - sink, b.pos.z);
  const Xform size = xf_scale(s, sy, s);
  const Xform body = xf_mul(at(c, spin), size);
  push(&MA.body, body, flash, dim);
  float reach = 1.0f;                                              // (its arms of storm winding up: the ribbons reach out)
  if (b.alive && b.act == MA_ARMS && b.wind > 0) reach += 0.05f * smooth01((float)b.act_t / (float)b.wind);
  push(&MA.arms, xf_mul(body, xf_scale(reach, 1.0f, reach)), flash, dim);
  // The wall of the eye half as fast again (Boss::phase goes from pi back to -pi: half a turn of the wall, which looks the same,
  // its colours come round every quarter); the frayed edge, all different round it, behind the disc by an angle that only grows
  // with the clock of the game (EDGE_LAG radians a second, until it is beaten): a fraction of the phase would jump at every turn.
  push(&MA.wall, xf_mul(at(c, spin * 1.5f), size), flash, dim);
  const uint32_t clock = b.alive ? g.tick : g.tick - (uint32_t)b.dead_t;
  const float edge = spin - EDGE_LAG * DT * (float)clock;
  push(&MA.fringe, xf_mul(at(c, edge), size), flash, dim);
  if (b.alive)                                                     // shreds tearing off the rim, drifting out and fading
    for (int k = 0; k < 3; ++k) {
      const float u = (float)((g.tick + 32u * (uint32_t)k) % 96u) / 96.0f;
      const float a = edge + 2.1f * (float)k + 0.4f - 0.5f * u, r = 2.42f + 0.42f * u, len = 0.34f * (1.0f - u);
      if (len < 0.03f) continue;
      const Vec3 p = c + dir_yaw(a) * (r * s) + v3(0.0f, (top_at(2.5f) + 0.04f + 0.06f * u) * sy, 0.0f);
      push(&MA.shred, xf_mul(at(p, a + D_HALF_PI + 0.3f), xf_scale(0.3f * len / 0.34f * s, 0.1f * (1.0f - u) * sy, len * s)), flash, dim);
    }
  // The eye and its lid (they do not turn with the disc: the eye looks where it wants, up towards the sky a little).
  const float open = b.alive ? eye_open(b) : 0.0f;
  const float tremble = b.alive && b.shut && b.check_t < 45 ? 1.0f - (float)b.check_t / 45.0f : 0.0f;
  const Xform eye = xf_mul(xf_mul(at(c, 0.0f), size), xf_mul(xf_translate(v3(0.0f, EYE_Y, 0.0f)), xf_mul(xf_rot_y(b.face), xf_rot_x(-EYE_UP))));
  push(&MA.eye, eye, flash, dim);
  if (open > 0.0f) push(&MA.iris, eye, flash, dim);
  if (open < 0.97f) {
    const float roll = LID_ROLL * open + 0.08f * tremble * d_sin(tk * 1.7f);
    push(&MA.lid, xf_mul(eye, xf_rot_x(-roll)), flash, dim);
  }
  if (open > 0.0f) {                                               // the ring of light round the wall of the open eye
    const float k = (1.46f + 0.06f * d_sin(tk * 0.25f)) * open;
    push(&MA.halo, xf_mul(xf_mul(at(c, 0.0f), size), xf_mul(xf_translate(v3(0.0f, top_at(1.55f) + 0.03f, 0.0f)), xf_scale(k, 1.0f, k))));
  }
  if (b.alive) {
    draw_sparks(g, b, body);
    draw_arm_gusts(g);
  }
}

// A block of ice tumbling in its flight.
void draw_ice(const Game& g, const Shot& s) {
  (void)g;
  const float k = 0.44f * s.r;
  push(&MA.ice, scaled(xf_mul(at(s.pos, (float)s.life * 0.13f), xf_rot_x((float)s.life * 0.09f)), k, k, k));
}

}  // namespace look

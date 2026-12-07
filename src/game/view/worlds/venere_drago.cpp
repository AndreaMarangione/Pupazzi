// Venere (Venus, 0.9): the look of the lava dragon, the boss of Maat Mons. Its row is in worlds/looks.cpp (BOSS_LOOKS),
// its actions (DA_*), the times it shares with the rules and what each field of Boss means for it in
// game/sim/worlds/venere.h; its rules in game/sim/worlds/venere_drago.cpp. Its bubbles of lava are the monsters' SK_MAGMA
// (worlds/venere.cpp).
//
// An original cartoon dragon of lava: dark scales of basalt with orange cracks that glow, a big head with two horns of
// basalt bent backwards, eyes that burn (yellow, orange when it is angry, red when it is furious), a long neck of
// segments with glowing seams between them, a chest with glowing plates that swells before the breath, wings of rock
// folded on its back and, in the flight, open with a membrane of fire, a tail of segments with a spiked club. Its body
// is a few pieces posed along two curves in its own coordinates (the neck and the tail: cubic Béziers) that every move
// bends. Under the lava only its wake of bubbles shows (only on the lava: under a bridge nothing) and the tips of the
// spines of its back; when it is about to come out its eyes glow under the boiling lava and the spines rise. It comes
// out dripping lava, half sunk in it at the shore; it looks at its target, breathes, swells its chest and pulls its
// head back before the breath, then thrusts it forward with the jaw wide open and the fire out of its mouth; cocks its
// tail before the blow and sweeps it; rears its head and spits the bubbles one by one; roars at the sky with the wings
// half open, shaking; dives head first. In the air its wings beat with the membrane of fire, its shadow on the ground;
// in the swoop it folds them back and dives; down, it lies flat and dazed with the stars around its head. Angry, its
// eyes change colour and little flames run on its back. Beaten, it collapses and sinks in the lava (on the ground it
// cools and crumbles into the ground). Triangles: about as many as the big bosses (1,200-1,800 out of the lava).
#include "game/view/draw_int.h"
#include "game/view/level_mesh.h"
#include "game/sim/worlds/venere.h"

namespace look {

namespace {

struct DragonMeshes {
  Mesh body;            // the torso with the spines and the cracks of its back (origin on the ground under its middle, +Z forward)
  Mesh chest;           // the chest with its glowing plates (the same origin; it swells before the breath)
  Mesh legs;            // the four legs (the same origin; tucked in the flight, hidden in the lava)
  Mesh neck, tail;      // a segment of the neck, of the tail (Y along the curve, +Z up), with the glowing seam at its root
  Mesh tail_tip;        // the spiked club at the end of the tail (Y along the tail)
  Mesh head, jaw;       // the head (origin at the end of the neck, the snout towards +Z) and its jaw (origin at its hinge)
  Mesh eyes[3];         // the eyes that burn: yellow, orange (angry), red (furious), in the head's coordinates
  Mesh wing[2];         // the bones of each wing (0 right, 1 left; origin at the shoulder, open along +-X)
  Mesh web[2][2];       // ...their membrane: [side][0 of rock, folded; 1 of fire, in the flight]
  Mesh back;            // under the lava: the tips of the spines of its back
  Mesh shade;           // ...and its dark shape under the surface (flat, radius 1: it is scaled)
  Mesh fire;            // the fire out of its mouth (along +Z, 1 long, 1 wide at the end: it is scaled)
  Mesh drop;            // a drop of lava dripping off it (unlit)
};
DragonMeshes DV;

const uint32_t SCALE = 0x5E3632, SCALE2 = 0x7A463A, SCALE3 = 0x44282A, BELLY = 0x9C5238, HORN = 0x302A30, HORN2 = 0x948A8E;
const uint32_t GLOW = 0xFF7A1E, GLOW2 = 0xFFC048, TOOTH = 0xF2E4C6, MOUTH = 0xFF5A1E, WEB_DARK = 0x50282A;
const uint32_t EYE_COL[3] = { 0xFFE24A, 0xFF9A24, 0xFF3A22 };

// Where its pieces are, in its own coordinates (origin on the ground under its middle, +Z forward).
const Vec3 NECK0 = { 0.0f, 1.72f, 1.0f };      // the root of the neck, on the chest
const Vec3 TAIL0 = { 0.0f, 1.02f, -1.45f };    // the root of the tail
const Vec3 SHOULDER = { 0.6f, 1.72f, 0.3f };   // the right shoulder of the wings (the left one: -x)
const Vec3 JAW_HINGE = { 0.0f, -0.06f, 0.22f }; // the hinge of the jaw, in the head's coordinates
const Vec3 MOUTH_AT = { 0.0f, 0.0f, 1.25f };   // the tip of the mouth, in the head's coordinates
const int NECK_SEGS = 3, TAIL_SEGS = 3;
const float SIZE = 1.3f;                       // it is drawn this much bigger than its coordinates (its body: about boss_r)
const float LAVA_SINK = 0.45f;                 // how far it is sunk in the lava at the shore (its legs under it), before SIZE

// A two-sided triangle (the membranes of the wings).
void tri2(Vec3 a, Vec3 b, Vec3 c, uint32_t col) {
  const int i0 = mb_vert(&B, a), i1 = mb_vert(&B, b), i2 = mb_vert(&B, c);
  const Vec3 n = normalize(cross(b - a, c - a)), mid = (a + b + c) * (1.0f / 3.0f);
  tri_from(i0, i1, i2, mid - n, col);
  tri_from(i0, i1, i2, mid + n, col);
}

// The points of the right wing, open (the left one: x mirrored): shoulder, elbow, wrist, the tips of three fingers,
// where the membrane joins the flank.
const Vec3 W_EL = { 1.3f, 0.42f, -0.12f }, W_WR = { 2.5f, 0.24f, -0.42f };
const Vec3 W_F[3] = { { 3.6f, -0.18f, -0.5f }, { 3.15f, -0.42f, -1.3f }, { 2.25f, -0.5f, -1.85f } };
const Vec3 W_BACK = { 0.15f, -0.12f, -1.35f };

Vec3 mirror(Vec3 v, float s) { return v3(v.x * s, v.y, v.z); }

void build_wing(int side) {
  const float s = side ? -1.0f : 1.0f;
  const Vec3 o = v3(0, 0, 0), el = mirror(W_EL, s), wr = mirror(W_WR, s);
  begin();
  tube(o, el, 0.11f, SCALE2, 4);                                            // the arm of rock
  tube(el, wr, 0.085f, SCALE2, 4);
  for (int k = 0; k < 3; ++k) {
    const Vec3 f = mirror(W_F[k], s);
    cone(wr, f - wr, 0.07f - 0.01f * (float)k, length(f - wr), SCALE3, 3);   // the fingers
  }
  cone(wr, v3(0.2f * s, 1.0f, 0.3f), 0.06f, 0.3f, HORN2, 3);               // the claw at the wrist
  outline(0.035f);
  end(&DV.wing[side]);
  for (int fire = 0; fire < 2; ++fire) {
    begin();
    if (fire) unlit(true);
    const Vec3 f0 = mirror(W_F[0], s), f1 = mirror(W_F[1], s), f2 = mirror(W_F[2], s), bk = mirror(W_BACK, s);
    tri2(wr, f0, f1, fire ? GLOW2 : WEB_DARK);
    tri2(wr, f1, f2, fire ? 0xFFA03A : WEB_DARK);
    tri2(el, wr, f2, fire ? 0xFF8A2A : 0x5A2E2E);
    tri2(el, f2, bk, fire ? GLOW : 0x5A2E2E);
    tri2(o, el, bk, fire ? 0xE8502A : 0x482426);
    if (fire) unlit(false);
    end(&DV.web[side][fire]);
  }
}

}  // namespace

void build_dragon(void) {
  // The torso of dark scales with the spines of basalt on its back and three glowing cracks.
  begin();
  ell(0, 1.1f, -0.3f, 0.86f, 0.68f, 1.3f, SCALE, 10, 5);
  for (int k = 0; k < 3; ++k)
    cone(v3(0, 1.72f - 0.04f * (float)k, 0.25f - 0.55f * (float)k), v3(0, 1.0f, -0.55f), 0.17f - 0.02f * (float)k, 0.52f - 0.07f * (float)k, HORN, 4);
  outline(0.05f);
  unlit(true);
  ell_rot(v3(0.42f, 1.7f, -0.5f), v3(0.24f, 0.03f, 0.05f), xf_rot_y(0.6f), GLOW, 4, 2);
  ell_rot(v3(-0.4f, 1.71f, 0.0f), v3(0.24f, 0.03f, 0.05f), xf_rot_y(-0.5f), GLOW, 4, 2);
  ell_rot(v3(0.16f, 1.65f, -1.05f), v3(0.22f, 0.03f, 0.05f), xf_rot_y(1.2f), GLOW, 4, 2);
  ell_rot(v3(-0.5f, 1.55f, -0.85f), v3(0.2f, 0.03f, 0.05f), xf_rot_y(-1.0f), GLOW2, 4, 2);
  ell_rot(v3(0.6f, 1.5f, 0.15f), v3(0.18f, 0.03f, 0.05f), xf_rot_y(0.2f), GLOW2, 4, 2);
  unlit(false);
  skip_outline();
  end(&DV.body);
  // The chest, with three plates that glow (they glow more and swell before the breath).
  begin();
  ell(0, 1.36f, 0.6f, 0.78f, 0.76f, 0.7f, SCALE2, 6, 4);
  outline(0.05f);
  unlit(true);
  ell(0, 1.12f, 1.22f, 0.36f, 0.1f, 0.1f, GLOW, 5, 2);
  ell(0, 1.38f, 1.28f, 0.32f, 0.09f, 0.09f, GLOW2, 5, 2);
  ell(0, 1.62f, 1.2f, 0.26f, 0.08f, 0.08f, GLOW, 5, 2);
  unlit(false);
  skip_outline();
  end(&DV.chest);
  // The legs: short and thick, the front ones a little forward.
  begin();
  for (int s = -1; s <= 1; s += 2) {
    ell(0.7f * (float)s, 0.48f, 0.76f, 0.26f, 0.5f, 0.3f, SCALE3, 4, 3);
    ell(0.8f * (float)s, 0.52f, -1.0f, 0.34f, 0.54f, 0.44f, SCALE3, 4, 3);
  }
  outline(0.045f);
  end(&DV.legs);
  // A segment of the neck and of the tail: a ring of scales, the glowing seam at its root (between two segments).
  begin();
  ell(0, 0, 0, 0.36f, 0.4f, 0.34f, SCALE, 6, 4);
  outline(0.045f);
  unlit(true);
  ell(0, -0.33f, 0, 0.33f, 0.08f, 0.31f, GLOW, 6, 2);
  unlit(false);
  skip_outline();
  end(&DV.neck);
  begin();
  ell(0, 0, 0, 0.34f, 0.44f, 0.3f, SCALE, 6, 3);
  outline(0.045f);
  unlit(true);
  ell(0, -0.37f, 0, 0.31f, 0.07f, 0.27f, GLOW, 6, 2);
  unlit(false);
  skip_outline();
  end(&DV.tail);
  // The club at the end of the tail with its spikes of basalt.
  begin();
  ell(0, 0.12f, 0, 0.27f, 0.36f, 0.24f, SCALE2, 5, 3);
  cone(v3(0.18f, 0.18f, 0), v3(1.0f, 0.4f, 0.0f), 0.09f, 0.32f, HORN, 3);
  cone(v3(-0.18f, 0.18f, 0), v3(-1.0f, 0.4f, 0.0f), 0.09f, 0.32f, HORN, 3);
  cone(v3(0, 0.12f, 0.18f), v3(0, 0.3f, 1.0f), 0.1f, 0.36f, HORN, 3);
  outline(0.04f);
  end(&DV.tail_tip);
  // The head: a wide skull, the snout, a heavy brow, two horns of basalt bent backwards (a light tip), spikes on the
  // cheeks and on its nape, the upper teeth, the nostrils that glow.
  begin();
  ell(0, 0.16f, 0.26f, 0.5f, 0.38f, 0.52f, SCALE, 7, 4);
  ell(0, 0.06f, 0.84f, 0.34f, 0.22f, 0.44f, SCALE2, 6, 3);
  ell(0, 0.45f, 0.56f, 0.46f, 0.1f, 0.17f, SCALE3, 6, 2);
  for (int s = -1; s <= 1; s += 2) {
    const float x = (float)s;
    cyl(v3(0.28f * x, 0.4f, 0.1f), v3(0.34f * x, 0.42f, -1.0f), 0.14f, 0.085f, 0.62f, HORN, 4);
    cone(v3(0.48f * x, 0.64f, -0.44f), v3(0.18f * x, 1.0f, -0.55f), 0.09f, 0.46f, HORN2, 4);
    cone(v3(0.42f * x, 0.06f, 0.3f), v3(1.0f * x, -0.15f, -0.65f), 0.07f, 0.3f, HORN, 3);
  }
  cone(v3(0, 0.44f, -0.12f), v3(0, 0.55f, -1.0f), 0.1f, 0.36f, HORN, 3);
  outline(0.045f);
  for (int s = -1; s <= 1; s += 2) {
    cone(v3(0.17f * (float)s, -0.08f, 1.02f), v3(0, -1.0f, 0.1f), 0.05f, 0.16f, TOOTH, 3);
    cone(v3(0.25f * (float)s, -0.06f, 0.72f), v3(0, -1.0f, 0.05f), 0.055f, 0.18f, TOOTH, 3);
  }
  unlit(true);
  ell(0.12f, 0.19f, 1.24f, 0.06f, 0.04f, 0.035f, GLOW2, 4, 2);
  ell(-0.12f, 0.19f, 1.24f, 0.06f, 0.04f, 0.035f, GLOW2, 4, 2);
  unlit(false);
  skip_outline();
  end(&DV.head);
  // The eyes, high on the head under the brow, burning: yellow, orange, red; a dark slit in each.
  for (int c = 0; c < 3; ++c) {
    begin();
    unlit(true);
    for (int s = -1; s <= 1; s += 2) {
      ell(0.29f * (float)s, 0.35f, 0.68f, 0.13f, 0.09f, 0.08f, EYE_COL[c], 5, 3);
      ell(0.29f * (float)s, 0.35f, 0.75f, 0.025f, 0.075f, 0.03f, 0x2A0A08, 4, 2);
    }
    unlit(false);
    end(&DV.eyes[c]);
  }
  // The jaw (origin at its hinge): the chin, two lower teeth, the fire inside the mouth.
  begin();
  ell(0, -0.1f, 0.44f, 0.4f, 0.14f, 0.5f, BELLY, 6, 3);
  outline(0.04f);
  for (int s = -1; s <= 1; s += 2) cone(v3(0.19f * (float)s, 0.0f, 0.74f), v3(0, 1.0f, 0.1f), 0.05f, 0.13f, TOOTH, 3);
  unlit(true);
  ell(0, 0.02f, 0.44f, 0.3f, 0.05f, 0.4f, MOUTH, 6, 2);
  unlit(false);
  skip_outline();
  end(&DV.jaw);
  build_wing(0);
  build_wing(1);
  // Under the lava: the tips of three spines of its back.
  begin();
  for (int k = 0; k < 3; ++k) cone(v3(0, 0.0f, 0.55f - 0.6f * (float)k), v3(0, 1.0f, -0.55f), 0.17f - 0.02f * (float)k, 0.5f - 0.06f * (float)k, HORN, 4);
  outline(0.045f);
  end(&DV.back);
  begin();
  unlit(true);
  mb_disc(&B, v3(0, 0, 0), 1.0f, 12, 0xA8300E);
  mb_disc(&B, v3(0, 0.004f, 0.15f), 0.62f, 10, 0x7A1E0A);
  unlit(false);
  end(&DV.shade);
  // The fire of the breath out of its mouth: a widening cone, orange outside, yellow in the core.
  begin();
  unlit(true);
  cyl(v3(0, 0, 0), v3(0, 0, 1), 0.18f, 1.0f, 1.0f, 0xFF6A1A, 6);
  cyl(v3(0, 0, 0.02f), v3(0, 0, 1), 0.1f, 0.62f, 0.96f, 0xFFD24A, 6);
  unlit(false);
  end(&DV.fire);
  begin();
  unlit(true);
  ell(0, 0, 0, 0.09f, 0.16f, 0.09f, 0xFF8A24, 4, 3);
  unlit(false);
  end(&DV.drop);
}

namespace {

// --- poses ---------------------------------------------------------------------------------------------------------------

Vec3 bez(const Vec3* p, float t) {
  const float u = 1.0f - t;
  return p[0] * (u * u * u) + p[1] * (3.0f * u * u * t) + p[2] * (3.0f * u * t * t) + p[3] * (t * t * t);
}
Vec3 bez_d(const Vec3* p, float t) {
  const float u = 1.0f - t;
  return (p[1] - p[0]) * (3.0f * u * u) + (p[2] - p[1]) * (6.0f * u * t) + (p[3] - p[2]) * (3.0f * t * t);
}
Vec3 lerpv(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }

// The pose of the dragon: where its body is and how it is turned (yaw, pitch: nose down +), its squash; the curves of
// its neck and of its tail in its own coordinates; its head (turned and bent down + relative to its body), its jaw; its
// wings (open, raised, beating), its chest (swollen), its legs (tucked), its eyes; the fire, the drops, the stars.
struct DragonPose {
  Vec3 at;
  float yaw, pitch, roll, sq;
  Vec3 neck[4], tail[4];
  float head_yaw, head_pitch, jaw;
  float open, lift, sweep;            // the wings: 0 folded .. 1 open; raised (radians); swept back (radians)
  bool web_fire;                      // the membrane of fire (in the flight)
  float chest, tuck, shake;
  float blink;
  int eyes;
  float fire;                         // the fire of the breath (0 none .. 1), along fire_yaw (world)
  float fire_yaw;
  float drip;                         // lava dripping off it (0 .. 1)
  bool stars, legs;
};

const Vec3 NECK_CALM[4] = { NECK0, { 0.0f, 2.55f, 1.35f }, { 0.0f, 3.25f, 1.45f }, { 0.0f, 3.55f, 1.95f } };
const Vec3 TAIL_CALM[4] = { TAIL0, { 0.0f, 0.78f, -2.4f }, { 0.0f, 0.52f, -3.2f }, { 0.0f, 0.42f, -3.95f } };

void set_neck(DragonPose* p, Vec3 n1, Vec3 n2, Vec3 n3) {
  p->neck[0] = NECK0;
  p->neck[1] = n1;
  p->neck[2] = n2;
  p->neck[3] = n3;
}

// The tail turned by a (radians, + to its left as seen from behind: towards -X... around Y) from straight behind, and
// swaying by sway metres.
void set_tail(DragonPose* p, float a, float sway, float lift) {
  const float c = d_cos(a), s = d_sin(a);
  for (int k = 0; k < 4; ++k) {
    Vec3 v = TAIL_CALM[k] - TAIL0;
    v.x += sway * (float)(k * k) / 9.0f;
    v.y += lift * (float)k / 3.0f;
    p->tail[k] = TAIL0 + v3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c);
  }
}

int stage_of(const Boss& b) { return b.stage < 0 ? 0 : (b.stage > 2 ? 2 : b.stage); }

// Blinking from the game's clock: shut for 6 frames about every 4 seconds.
float blink_of(const Game& g) {
  const int t = (int)(g.tick % 230u);
  return t < 6 ? fabsf((float)t - 2.5f) / 2.5f : 1.0f;
}

// The calm pose: in place, breathing, its neck up and its head towards its target, the tail swaying, the wings folded.
DragonPose calm_pose(const Game& g, const Boss& b) {
  DragonPose p;
  const float tk = (float)g.tick, br = 0.04f * d_sin(tk * 0.07f);
  p.at = v3(b.pos.x, 0.0f, b.pos.z);
  p.yaw = b.face;
  p.pitch = p.roll = 0.0f;
  p.sq = b.sq;
  set_neck(&p, NECK_CALM[1] + v3(0, br, 0), NECK_CALM[2] + v3(0, br * 1.5f, 0), NECK_CALM[3] + v3(0, br * 2.0f, 0));
  set_tail(&p, 0.0f, 0.45f * d_sin(tk * 0.045f), 0.0f);
  p.head_yaw = 0.0f;
  p.head_pitch = 0.42f;
  p.jaw = 0.08f + 0.04f * d_sin(tk * 0.07f);
  p.open = 0.0f;
  p.lift = p.sweep = 0.0f;
  p.web_fire = false;
  p.chest = p.tuck = p.shake = 0.0f;
  p.blink = blink_of(g);
  p.eyes = stage_of(b);
  p.fire = 0.0f;
  p.fire_yaw = b.face;
  p.drip = 0.0f;
  p.stars = false;
  p.legs = true;
  if (b.target >= 0 && b.target < MAX_PLAYERS && g.pl[b.target].active) {   // the head towards its target
    const Vec3 t = g.pl[b.target].pos;
    p.head_yaw = clampf(d_wrap_pi(yaw_of(t.x - b.pos.x, t.z - b.pos.z) - b.face), -0.7f, 0.7f);
  }
  return p;
}

// The pose from the move in progress (alive, out of the lava or in the air).
DragonPose dragon_pose(const Game& g, const Boss& b) {
  DragonPose p = calm_pose(g, b);
  const float tk = (float)g.tick, t = (float)b.act_t, wind = (float)(b.wind > 0 ? b.wind : 1);
  switch (b.act) {
    case venere::DA_BREATH:
      if (t < wind) {                               // the chest swells, the head goes back and up, smoke at the nostrils
        const float u = smooth01(t / wind);
        set_neck(&p, lerpv(NECK_CALM[1], v3(0, 2.75f, 1.05f), u), lerpv(NECK_CALM[2], v3(0, 3.55f, 0.95f), u),
                 lerpv(NECK_CALM[3], v3(0, 4.0f, 1.25f), u));
        p.head_pitch = lerpf(0.42f, -0.35f, u);
        p.head_yaw *= 1.0f - u;
        p.chest = u;
        p.jaw = 0.04f;
        p.shake = 0.03f * span(t, wind - 18.0f, wind);
      } else {                                      // thrust forward, the jaw wide open, the fire
        const float s = t - wind, k = span(s, 0.0f, 6.0f) * (1.0f - span(s, (float)venere::DRAGON_FLAME_T - 10.0f, (float)venere::DRAGON_FLAME_T));
        set_neck(&p, lerpv(NECK_CALM[1], v3(0, 2.35f, 1.7f), k), lerpv(NECK_CALM[2], v3(0, 2.75f, 2.45f), k),
                 lerpv(NECK_CALM[3], v3(0, 2.55f, 3.15f), k));
        p.head_pitch = lerpf(0.42f, 0.38f, k);
        p.head_yaw *= 1.0f - k;
        p.jaw = lerpf(0.1f, 0.85f, k);
        p.chest = 0.4f * (1.0f - k);
        p.fire = k;
        p.fire_yaw = b.act_yaw;
        p.shake = 0.02f * k;
      }
      break;
    case venere::DA_TAIL:
      if (t < wind) {                               // the tail cocked to its left and raised, the body leaning, the head looking back
        const float u = smooth01(t / wind);
        set_tail(&p, -1.25f * u, 0.0f, 0.7f * u);
        p.roll = 0.1f * u;
        p.head_yaw = 0.9f * u;
        p.head_pitch = 0.3f;
        p.shake = 0.02f * span(t, wind - 12.0f, wind);
      } else {                                      // the sweep from its left to its right, then back
        const float s = t - wind, f = clampf(s / (float)venere::DRAGON_TAIL_SWEEP, 0.0f, 1.0f);
        const float back = span(s, (float)venere::DRAGON_TAIL_SWEEP + 2.0f, (float)venere::DRAGON_TAIL_SWEEP + 10.0f);
        set_tail(&p, lerpf(-1.25f, 1.3f, smooth01(f)) * (1.0f - back), 0.0f, 0.7f * (1.0f - f));
        p.roll = lerpf(0.1f, -0.12f, f) * (1.0f - back);
        p.head_yaw = lerpf(0.9f, -0.5f, f) * (1.0f - back);
      }
      break;
    case venere::DA_BUBBLES: {                      // the head up, the mouth open; at every bubble it snaps forward
      const float u = smooth01(t / wind);
      float snap = 0.0f;
      if (b.end_t >= 0) {
        const float s = t - (float)b.end_t;
        snap = s < 3.0f ? s / 3.0f : fmaxf(0.0f, 1.0f - (s - 3.0f) / 8.0f);
      }
      set_neck(&p, lerpv(NECK_CALM[1], v3(0, 2.8f, 1.1f), u), lerpv(NECK_CALM[2], v3(0, 3.6f, 1.15f), u) + v3(0, 0, 0.5f * snap),
               lerpv(NECK_CALM[3], v3(0, 4.05f, 1.55f), u) + v3(0, -0.2f * snap, 0.7f * snap));
      p.head_pitch = lerpf(0.42f, -0.25f, u) + 0.35f * snap;
      p.jaw = 0.3f * u + 0.6f * snap;
      p.chest = 0.3f * u;
      break;
    }
    case venere::DA_ROAR: {                         // the head to the sky, the jaw wide, the wings half open and raised, shaking
      const float u = span(t, 0.0f, 12.0f) * (1.0f - span(t, wind - 14.0f, wind));
      set_neck(&p, lerpv(NECK_CALM[1], v3(0, 2.75f, 1.05f), u), lerpv(NECK_CALM[2], v3(0, 3.7f, 1.0f), u),
               lerpv(NECK_CALM[3], v3(0, 4.35f, 1.35f), u));
      p.head_pitch = lerpf(0.42f, -0.8f, u);
      p.head_yaw *= 1.0f - u;
      p.jaw = lerpf(p.jaw, 1.0f, u);
      p.open = 0.55f * u;
      p.lift = 0.5f * u;
      p.chest = 0.6f * u;
      p.shake = 0.07f * u;
      p.eyes = 2;
      break;
    }
    case venere::DA_DIVE: {                         // head first into the lava (from the air: falling into it)
      const float u = smooth01(t / wind);
      set_neck(&p, lerpv(NECK_CALM[1], v3(0, 2.0f, 1.8f), u), lerpv(NECK_CALM[2], v3(0, 1.7f, 2.5f), u),
               lerpv(NECK_CALM[3], v3(0, 0.9f, 2.9f), u));
      p.head_pitch = lerpf(0.42f, 1.25f, u);
      p.head_yaw *= 1.0f - u;
      p.pitch = 0.45f * u;
      p.jaw = 0.0f;
      if (b.fly_h > 0.05f) {
        p.open = 1.0f - u;
        p.web_fire = true;
        p.tuck = 1.0f;
      }
      break;
    }
    case venere::DA_FLY:
    case venere::DA_SWOOP: {
      const float h = b.fly_h;
      p.at.y = h;
      p.tuck = clampf(h / 1.2f, 0.0f, 1.0f);
      p.web_fire = true;
      set_neck(&p, v3(0, 2.05f, 1.65f), v3(0, 2.3f, 2.4f), v3(0, 2.3f, 3.1f));
      set_tail(&p, 0.25f * d_sin(tk * 0.09f), 0.0f, 0.35f);
      p.head_pitch = 0.45f;
      p.jaw = 0.2f;
      if (b.act == venere::DA_FLY) {               // the wings open and beating, harder while it climbs
        p.open = clampf(0.35f + h / 1.5f, 0.0f, 1.0f);
        p.lift = (h < venere::DRAGON_FLY_H - 0.1f ? 0.65f : 0.45f) * d_sin(tk * 0.24f);
        p.pitch = h < venere::DRAGON_FLY_H - 0.1f ? -0.15f : 0.0f;
        p.roll = 0.18f;                            // banking round the fight
      } else {                                      // the swoop: the wings swept back, nose down, the jaw open
        const float f = clampf(t / wind, 0.0f, 1.0f);
        p.open = 1.0f - 0.45f * f;
        p.sweep = 0.75f * f;
        p.lift = 0.35f * f;
        p.pitch = 0.55f * span(f, 0.3f, 0.8f);
        p.jaw = 0.3f + 0.5f * f;
        p.head_pitch = 0.6f;
      }
      break;
    }
    case venere::DA_DAZED: {                        // flat on the ground, the wings spread, the neck on the ground, the stars
      const float u = span(t, 0.0f, 8.0f) * (1.0f - span(t, wind - 14.0f, wind));
      p.at.y -= 0.32f * u;
      set_neck(&p, lerpv(NECK_CALM[1], v3(0, 1.25f, 1.85f), u), lerpv(NECK_CALM[2], v3(0, 0.75f, 2.6f), u),
               lerpv(NECK_CALM[3], v3(0, 0.62f, 3.3f), u));
      set_tail(&p, 0.3f * u, 0.0f, -0.25f * u);
      p.head_pitch = lerpf(0.42f, 0.05f, u);
      p.head_yaw = 0.35f * u * d_sin(t * 0.08f);
      p.jaw = 0.35f * u;
      p.open = 0.9f * u;
      p.lift = -0.25f * u;
      p.blink = fminf(p.blink, 1.0f - 0.65f * u);
      p.stars = u > 0.5f;
      p.tuck = 0.0f;
      break;
    }
    default:
      break;
  }
  if (b.hurt > 0) p.blink = fminf(p.blink, 0.45f);   // hit: it squints
  return p;
}

// --- drawing -------------------------------------------------------------------------------------------------------------

// A frame along a curve: Y along t (the tangent), X towards side.
Xform along(Vec3 c, Vec3 t, Vec3 side) {
  const Vec3 ty = normalize(t), tz = normalize(cross(side, ty)), tx = cross(ty, tz);
  return xf_mul(xf_translate(c), xf_axes(tx, ty, tz));
}

// The segments of a curve (its points in the dragon's coordinates, root: its frame), from radius k0 to k1.
void push_curve(const Xform& root, const Vec3* p, int n, const Mesh* m, float k0, float k1, float seg_len, uint8_t flash, uint8_t dim) {
  const Vec3 side = normalize(xf_dir(root, v3(1, 0, 0)));
  for (int k = 0; k < n; ++k) {
    const float t = ((float)k + 0.5f) / (float)n, s = lerpf(k0, k1, t) * SIZE;
    const Vec3 c = xf_point(root, bez(p, t)), d = xf_dir(root, bez_d(p, t));
    const float gap = length(xf_point(root, bez(p, t + 0.5f / (float)n)) - xf_point(root, bez(p, t - 0.5f / (float)n)));
    const float sl = clampf(gap / (seg_len * SIZE), 0.9f, 1.8f);   // stretched where the curve is long: the segments still touch
    push(m, xf_mul(along(c, d, side), xf_scale(s, s * sl, s)), flash, dim);
  }
}

void draw_body(const Game& g, const Boss& b, const DragonPose& p, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  Vec3 c = p.at;
  if (p.shake > 0.0f) c = c + v3(p.shake * d_sin(tk * 2.3f), 0.0f, p.shake * d_sin(tk * 1.9f + 1.0f));
  const float sq = 1.0f + p.sq;
  const Xform root = xf_mul(xf_mul(at(c, p.yaw), xf_mul(xf_rot_x(p.pitch), xf_rot_z(p.roll))),
                            xf_scale(SIZE / sqrtf(sq), SIZE * sq, SIZE / sqrtf(sq)));
  push(&DV.body, root, flash, dim);
  const float ch = 1.0f + 0.22f * p.chest;
  push(&DV.chest, xf_mul(root, about(v3(0, 1.36f, 0.6f), xf_scale(ch, ch, ch))), flash, dim);
  if (p.legs) {
    if (p.tuck > 0.01f) push(&DV.legs, xf_mul(root, about(v3(0, 1.0f, 0), xf_mul(xf_rot_x(-0.9f * p.tuck), xf_scale(1.0f, 1.0f - 0.35f * p.tuck, 1.0f)))), flash, dim);
    else push(&DV.legs, root, flash, dim);
  }
  // The neck, thinner towards the head; the head at its end, turned and bent; the jaw; the eyes.
  push_curve(root, p.neck, NECK_SEGS, &DV.neck, 1.08f, 0.82f, 0.62f, flash, dim);
  const Vec3 n3 = xf_point(root, p.neck[3]);
  const Vec3 nd = normalize(xf_dir(root, bez_d(p.neck, 1.0f)));
  const float hy = p.yaw + p.head_yaw;
  const Vec3 hf = normalize(v3(d_sin(hy) * d_cos(p.head_pitch), -d_sin(p.head_pitch), d_cos(hy) * d_cos(p.head_pitch)));
  const Vec3 hside = normalize(v3(d_cos(hy), 0.0f, -d_sin(hy)));
  const Vec3 hu = normalize(cross(hf, hside));
  const Vec3 head_at = n3 + nd * (0.18f * SIZE);
  const Xform head = xf_mul(xf_translate(head_at), xf_mul(xf_axes(hside, hu, hf), xf_scale(1.3f * SIZE, 1.3f * SIZE, 1.3f * SIZE)));
  push(&DV.head, head, flash, dim);
  push(&DV.jaw, xf_mul(head, xf_mul(xf_translate(JAW_HINGE), xf_rot_x(clampf(p.jaw, 0.0f, 1.0f) * 0.75f))), flash, dim);
  const float bl = clampf(p.blink, 0.08f, 1.0f);
  push(&DV.eyes[p.eyes < 0 ? 0 : (p.eyes > 2 ? 2 : p.eyes)], xf_mul(head, about(v3(0, 0.35f, 0.7f), xf_scale(1.0f, bl, 1.0f))), 0, dim);
  // The tail, thinner towards its club.
  push_curve(root, p.tail, TAIL_SEGS, &DV.tail, 1.08f, 0.78f, 0.72f, flash, dim);
  {
    const Vec3 t3 = xf_point(root, p.tail[3]), td = xf_dir(root, bez_d(p.tail, 1.0f));
    push(&DV.tail_tip, xf_mul(along(t3 - normalize(td) * (0.1f * SIZE), td, normalize(xf_dir(root, v3(1, 0, 0)))), xf_scale(1.05f * SIZE, 1.05f * SIZE, 1.05f * SIZE)),
         flash, dim);
  }
  // The wings: from folded on its back (swept back, raised, short) to open (beating).
  for (int side = 0; side < 2; ++side) {
    const float s = side ? -1.0f : 1.0f, o = clampf(p.open, 0.0f, 1.0f);
    const float sweep = lerpf(1.45f, 0.12f, o) + p.sweep, lift = lerpf(0.95f, p.lift, o), fold = lerpf(0.5f, 1.0f, o);
    const Xform w = xf_mul(root, xf_mul(xf_translate(mirror(SHOULDER, s)), xf_mul(xf_rot_y(s * sweep), xf_mul(xf_rot_z(s * lift), xf_scale(fold, 1.0f, 1.0f)))));
    push(&DV.wing[side], w, flash, dim);
    push(&DV.web[side][p.web_fire ? 1 : 0], w, p.web_fire ? 0 : flash, dim);
  }
  // The fire of the breath out of its mouth, flickering, along the sector.
  if (p.fire > 0.01f) {
    const Vec3 mouth = xf_point(head, MOUTH_AT);
    const float len = 3.0f * p.fire * (1.0f + 0.08f * d_sin(tk * 1.7f)), wd = 1.0f * p.fire * (1.0f + 0.1f * d_sin(tk * 2.3f));
    const Vec3 dir = dir_yaw(p.fire_yaw), fd = normalize(v3(dir.x, -0.22f, dir.z));
    push(&DV.fire, xf_mul(xf_translate(mouth), xf_mul(xf_axes(normalize(cross(v3(0, 1, 0), fd)), cross(fd, normalize(cross(v3(0, 1, 0), fd))), fd), xf_scale(wd, wd, len))));
    for (int k = 0; k < 4; ++k) {                   // glowing puffs along the sector, running out
      const float u = fmodf(tk * 0.045f + 0.25f * (float)k, 1.0f), d = 2.0f + u * (venere::DRAGON_BREATH_R - 2.5f);
      const float a = p.fire_yaw + venere::DRAGON_BREATH_HALF * 0.6f * d_sin(tk * 0.13f + 1.7f * (float)k);
      const Vec3 q = v3(b.pos.x, 0.0f, b.pos.z) + dir_yaw(a) * d + v3(0, 0.5f + 0.4f * u, 0);
      const float gs = (2.5f + 4.0f * u) * p.fire;
      push(&M.glow[(k & 1) ? PC_FIRE : PC_GOLD], scaled(at(q, tk * 0.2f), gs, gs, gs));
    }
  }
  // Smoke and sparks at the nostrils while the chest swells; little flames on its back when it is angry.
  if (p.chest > 0.05f) {
    const Vec3 nose = xf_point(head, v3(0, 0.25f, 1.25f));
    const float gs = 1.2f + 1.6f * p.chest * (0.6f + 0.4f * d_sin(tk * 0.9f));
    push(&M.glow[PC_FIRE], scaled(at(nose, tk * 0.3f), gs, gs, gs));
  }
  const int st = stage_of(b);
  if (st > 0 && dim == 0 && !p.stars) {            // (dazed, they go out)
    for (int k = 0; k < 2 * st; ++k) {
      const float z = 0.45f - 0.45f * (float)k, u = fmodf(tk * 0.05f + 0.37f * (float)k, 1.0f);
      const Vec3 q = xf_point(root, v3(0.1f * d_sin(tk * 0.2f + (float)k), 2.1f - 0.05f * (float)k + 0.5f * u, z));
      const float gs = (2.4f - 1.8f * u) * (st > 1 ? 1.2f : 1.0f);
      push(&M.glow[u < 0.5f ? PC_GOLD : PC_FIRE], scaled(at(q, 0.0f), gs, gs * 1.4f, gs));
    }
  }
  // Lava dripping off it as it comes out of the lake.
  if (p.drip > 0.01f) {
    static const float DRIP[5][3] = { { 0.0f, 3.2f, 1.6f }, { 0.55f, 1.8f, 0.3f }, { -0.6f, 1.7f, -0.4f }, { 0.3f, 2.4f, 1.2f }, { -0.2f, 1.5f, 0.9f } };
    for (int k = 0; k < 5; ++k) {
      const float u = fmodf((1.0f - p.drip) * 2.5f + 0.23f * (float)k, 1.0f);
      const Vec3 q = xf_point(root, v3(DRIP[k][0], DRIP[k][1] * (1.0f - u), DRIP[k][2]));
      const float ds = 1.0f + 0.6f * p.drip;
      push(&DV.drop, scaled(at(q, 0.0f), ds, ds * (1.0f + u), ds));
    }
  }
  if (p.stars) {                                    // dazed: the little stars round its head
    const Vec3 top = xf_point(head, v3(0, 1.0f, 0.3f));
    for (int q = 0; q < 3; ++q) {
      const float a = tk * 0.16f + (float)q * (D_TWO_PI / 3.0f);
      push(&M.stars, scaled(at(top.x + 1.1f * d_cos(a), top.y + 0.15f * d_sin(a * 2.0f), top.z + 1.1f * d_sin(a), a * 1.5f), 4.6f, 4.6f, 4.6f));
    }
  }
}

// Under the lava: the wake of bubbles (only on the lava) and the tips of its spines; about to come out, the lava boils
// on its circle, the spines rise and its eyes glow under the surface.
void draw_under(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  if (level_type_at(&g.L, b.pos.x, b.pos.z) != C_LAVA) return;   // (under a bridge or a strip of rock: nothing shows)
  const float tk = (float)g.tick;
  float rise = 0.0f;
  if (b.act == venere::DA_EMERGE && b.wind > 0) rise = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
  const float v = b.act == venere::DA_SWIM ? 3.0f : 0.0f;
  push_lava_wake(g, b.pos, d_sin(b.face) * v, d_cos(b.face) * v, (1.3f + 0.6f * rise) * SIZE, 7);
  if (rise > 0.0f) {                                // boiling: more blobs around the circle
    for (int k = 0; k < 3; ++k) {
      const float a = tk * 0.05f + 2.1f * (float)k, r = 1.6f * rise;
      push_lava_wake(g, b.pos + v3(d_cos(a) * r, 0.0f, d_sin(a) * r), 0.0f, 0.0f, (0.7f + 0.5f * rise) * SIZE, 11 + k);
    }
  }
  const float bob = 0.06f * d_sin(tk * 0.15f);
  push(&DV.shade, xf_mul(at(b.pos.x, HOT_SURFACE_Y + 0.02f, b.pos.z, b.face), xf_scale(1.15f * SIZE, 1.0f, 2.3f * SIZE)));   // its dark shape
  push(&DV.back, scaled(at(b.pos.x, HOT_SURFACE_Y - 0.22f + 0.6f * rise + bob, b.pos.z, b.face), SIZE, SIZE, SIZE), flash, dim);
  for (int k = 0; k < 3; ++k) {                     // bubbles popping in its wake
    const float u = fmodf(tk * 0.03f + 0.33f * (float)k, 1.0f);
    const Vec3 q = v3(b.pos.x, HOT_SURFACE_Y + 0.1f, b.pos.z) - dir_yaw(b.face) * ((1.5f + 2.2f * u) * SIZE) + v3(d_cos(b.face) * 0.5f * d_sin(tk * 0.1f + (float)k), 0, -d_sin(b.face) * 0.5f * d_sin(tk * 0.1f + (float)k));
    const float bs = (1.0f - u) * 3.0f;
    push(&M.glow[(k & 1) ? PC_GOLD : PC_FIRE], scaled(at(q, 0.0f), bs, 0.7f * bs, bs));
  }
  if (rise > 0.45f) {                               // its eyes glowing under the surface, ahead of the spines
    const float e = (rise - 0.45f) / 0.55f;
    const Vec3 f = dir_yaw(b.face);
    const float k = SIZE * (1.3f + 0.4f * e);
    const Xform eyes = xf_mul(at(b.pos.x + f.x * 2.4f, HOT_SURFACE_Y - 0.25f + 0.25f * e, b.pos.z + f.z * 2.4f, b.face),
                              xf_mul(xf_scale(k, 1.0f, k), xf_translate(v3(0, -0.35f, -0.68f))));
    push(&DV.eyes[stage_of(b)], eyes, 0, dim);
  }
}

}  // namespace

void draw_dragon(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  if (b.alive && b.under && b.fly_h < BOSS_ALOFT && b.act != venere::DA_FLY) {   // under the lava
    draw_under(g, b, flash, dim);
    return;
  }
  const bool lava = level_type_at(&g.L, b.pos.x, b.pos.z) == C_LAVA;
  DragonPose p = b.alive ? dragon_pose(g, b) : calm_pose(g, b);
  const bool air = b.fly_h > 0.05f;
  if (!air && lava) p.legs = false;
  // How deep it is in the lava: sunk at the shore (rising as it comes out, sinking as it dives).
  float sink = 0.0f;
  if (lava && !air) sink = (LAVA_SINK + (1.0f - clampf(b.amp, 0.0f, 1.0f)) * 3.4f) * SIZE;
  if (b.alive && b.act == venere::DA_DIVE && air) sink = 0.0f;
  if (b.alive && !air && b.check_t < 90 && lava) p.drip = 1.0f - (float)b.check_t / 90.0f;
  if (!b.alive) {                                   // beaten: a last roar, it collapses, then it sinks or crumbles
    const float t = (float)b.dead_t, fall = span(t, 14.0f, 40.0f);
    set_neck(&p, lerpv(v3(0, 2.75f, 1.05f), v3(0, 1.3f, 1.8f), fall), lerpv(v3(0, 3.7f, 1.0f), v3(0, 0.8f, 2.6f), fall),
             lerpv(v3(0, 4.35f, 1.35f), v3(0, 0.6f, 3.3f), fall));
    p.head_pitch = lerpf(-0.8f, 0.1f, fall);
    p.jaw = lerpf(1.0f, 0.3f, fall);
    p.open = 0.6f * (1.0f - fall);
    p.lift = 0.4f * (1.0f - fall);
    p.blink = t < 30.0f ? 1.0f : 0.1f;
    p.shake = 0.08f * (1.0f - fall);
    p.eyes = 2;
    p.legs = !lava;
    sink = ((lava ? LAVA_SINK : 0.0f) + (lava ? 3.6f : 2.6f) * span(t, 44.0f, 98.0f)) * SIZE;
  }
  p.at.y -= sink;
  if (b.alive && !air && b.act == venere::DA_DIVE) p.at.y -= 2.6f * SIZE * smooth01((float)b.act_t / (float)(b.wind > 0 ? b.wind : 1));
  draw_body(g, b, p, flash, dim);
  // Its shadow: in the air smaller the higher it is; on the ground a large one; in the lava the lava swirls round it.
  if (air) push_air_shadow(g, b.pos, b.fly_h, 2.3f * SIZE);
  else if (!lava) push(shadow(g, 3), xf_mul(at(b.pos.x, 0.0f, b.pos.z, b.face), xf_scale(1.4f * SIZE, 1.0f, 2.0f * SIZE)));
  else push_lava_wake(g, b.pos, 0.0f, 0.0f, 1.6f * SIZE, 3);
}

}  // namespace look

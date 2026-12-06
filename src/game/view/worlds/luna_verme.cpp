// Luna (Moon, 0.7): the look of the worm of the craters, the boss of La tana del verme. Its row is in
// worlds/looks.cpp (BOSS_LOOKS), its rules and its actions (WA_*) in game/sim/worlds/luna_verme.cpp and
// luna.h; how it uses the fields of Boss is written at the head of the rules.
//
// A long worm of pink flesh armoured with rocky plates, a big head with a wide mouth (a jaw that
// drops), glowing amber eyes under heavy brows and a crest of rock. Its body is a row of segments
// along a curve (a cubic Bezier from inside the ground to its neck) that every move bends: upright
// and swaying out of its den, rearing back and crashing down along the lane of the slam, lying with
// the stars around its head, snapping its head forward at every stone, roaring at the sky, sinking
// into the ground, falling and sinking when it is beaten. Under the ground it is the mound of regolith
// that runs; the den it is about to come out of trembles (pebbles hopping on the rim, cracks that
// spread, its eyes glowing in the dark of the hole); where it is about to erupt the ground swells and
// cracks inside the red circle. Triangles: about as many as the gladiator's.
#include "game/view/draw_int.h"
#include "game/sim/worlds/luna.h"

namespace look {

namespace {

struct WormMeshes {
  Mesh seg[2];          // body segments (two kinds, in turn): Y along the body, +Z the belly
  Mesh head, jaw;       // head (origin at the neck, mouth towards +Z) and lower jaw (origin at its hinge)
  Mesh mound, furrow;   // the mound of regolith that runs under the ground, the broken ground it leaves behind
  Mesh pebble;          // a pebble hopping on the rim of a trembling den, or on swelling ground
  Mesh cracks;          // dark cracks spreading on the ground (radius 1: it is scaled)
  Mesh hole;            // the broken ground where it came out away from its dens (radius 1)
  Mesh glow;            // its two eyes glowing in the dark of a den
};
WormMeshes WV;

const int SEGS = 11;                            // segments of the body along the curve
const float SEG_R = 0.86f;                      // their radius (the first ones; thinner towards the head)
const Vec3 JAW_HINGE = { 0.0f, 0.18f, 0.14f };  // the hinge of the jaw in the head's coordinates
const float HEAD_K = 1.12f;                     // the head, bigger than the body
const float STAND = 4.05f;                      // height of its neck when it stands out of its den
const float LIE_Y = 0.78f;                      // height of its body lying on the ground
const float PITCH = 0.22f;                      // its head bent down a little, looking at the heroes

const uint32_t FLESH = 0xE58F9A, FLESH2 = 0xC9707F, BELLY = 0xF7C7BE, PLATE = 0x8C8379, PLATE2 = 0xA39A8F, PLATE3 = 0x6B635C;
const uint32_t MOUTH = 0x5E1626, TONGUE = 0xE0566C, TOOTH = 0xF7EFDF, AMBER = 0xFFC23A, PUPIL = 0x1E1016, CRYSTAL = 0x9AF5D8;
const uint32_t REGO = 0xB9B1A3, REGO2 = 0x948B7E, CRACK = 0x2B2420, SOIL = 0x8A7D6C, SOIL2 = 0xA49683;

// A rocky plate: a flattened, faceted ellipsoid (few sides: it reads as stone).
void plate(Vec3 c, Vec3 r, const Xform& rot, uint32_t col) { ell_rot(c, r, rot, col, 5, 3); }

}  // namespace

// --- meshes ----------------------------------------------------------------------------------------

void build_worm(void) {
  // Segments: a fat ring of flesh, two rocky plates on the back (-Z) and, every other one, a spike of
  // rock on the ridge; the light belly towards +Z (inside the outline of the flesh).
  for (int s = 0; s < 2; ++s) {
    begin();
    ell(0, 0, 0, SEG_R, 0.5f, SEG_R, FLESH, 8, 4);
    for (int k = -1; k <= 1; k += 2) {
      const float a = D_PI + (float)k * (s ? 0.62f : 0.72f);           // around the back
      const Xform rot = xf_mul(xf_rot_y(a), xf_rot_x(-0.12f));
      plate(v3(d_sin(a) * 0.62f, 0.06f, d_cos(a) * 0.62f), v3(0.46f, 0.42f, 0.3f), rot, k < 0 ? PLATE : PLATE2);
    }
    if (s) cone(v3(0, 0.05f, -0.78f), v3(0, 0.45f, -1.0f), 0.17f, 0.42f, PLATE3, 4);
    outline(0.045f);
    ell(0, 0, 0.38f, 0.6f, 0.38f, 0.5f, s ? BELLY : 0xF2BDB3, 6, 3);
    skip_outline();
    end(&WV.seg[s]);
  }

  // Head: a wide skull of flesh, rocky plates and a crest on the back of it, two big glowing eyes
  // bulging on top under angry brows of rock (seen from above), the upper lip with its big teeth over
  // the jaw, the nostrils, the dark roof of the mouth (seen when the jaw drops), two alien crystals.
  begin();
  ell(0, 0.48f, 0.55f, 1.1f, 0.6f, 1.05f, FLESH, 10, 5);                  // skull
  ell(0, 0.22f, 1.05f, 1.0f, 0.22f, 0.58f, FLESH2, 9, 3);                 // upper lip
  plate(v3(0, 0.88f, -0.05f), v3(0.62f, 0.3f, 0.5f), xf_rot_x(-0.3f), PLATE);         // plates on the back of the head
  for (int k = -1; k <= 1; k += 2) {
    plate(v3((float)k * 0.66f, 0.74f, 0.0f), v3(0.3f, 0.3f, 0.42f), xf_rot_z((float)k * 0.5f), PLATE2);
    plate(v3((float)k * 1.02f, 0.4f, 0.5f), v3(0.18f, 0.32f, 0.42f), xf_rot_z((float)k * 0.25f), PLATE);   // cheeks
    plate(v3((float)k * 0.47f, 1.27f, 0.66f), v3(0.36f, 0.12f, 0.24f), xf_mul(xf_rot_y(-(float)k * 0.25f), xf_rot_z((float)k * 0.42f)), PLATE3);   // brows
  }
  for (int k = 0; k < 3; ++k)                                             // crest
    cone(v3(0, 1.08f - 0.1f * (float)k, 0.12f - 0.36f * (float)k), v3(0, 1.0f, -0.7f), 0.2f - 0.03f * (float)k, 0.6f - 0.1f * (float)k, PLATE3, 5);
  outline(0.05f);
  for (int k = 0; k < 6; ++k) {                                           // upper teeth, over the jaw
    const float x = -0.62f + 0.248f * (float)k, z = 1.5f - 0.45f * x * x;
    cone(v3(x, 0.12f, z), v3(0, -1.0f, 0.12f), 0.1f, 0.32f, TOOTH, 4);
  }
  ell(0, 0.08f, 0.85f, 0.84f, 0.1f, 0.55f, MOUTH, 8, 3);                 // roof of the mouth
  for (int k = -1; k <= 1; k += 2) ell((float)k * 0.2f, 0.62f, 1.46f, 0.07f, 0.05f, 0.05f, MOUTH, 4, 2);   // nostrils
  outline(0.025f);
  unlit(true);
  for (int k = -1; k <= 1; k += 2) {
    ell((float)k * 0.47f, 1.06f, 0.82f, 0.27f, 0.25f, 0.25f, AMBER, 8, 4);          // glowing eyes
    ell((float)k * 0.47f, 1.18f, 1.0f, 0.06f, 0.1f, 0.12f, PUPIL, 5, 3);           // ...and their slits
    ell((float)k * 0.3f, 0.92f, 0.1f, 0.08f, 0.06f, 0.1f, CRYSTAL, 4, 2);          // crystals in the plates
  }
  unlit(false);
  shine(-0.55f, 1.27f, 0.86f, 0.05f);
  shine(0.39f, 1.27f, 0.86f, 0.05f);
  skip_outline();
  end(&WV.head);

  // Lower jaw: the wide chin with the light underside, the tongue and the lower teeth (hinge at the
  // origin).
  begin();
  ell(0, -0.16f, 0.68f, 0.96f, 0.3f, 0.82f, FLESH, 9, 4);
  ell(0, -0.3f, 0.66f, 0.7f, 0.18f, 0.6f, BELLY, 7, 3);
  outline(0.045f);
  for (int k = 0; k < 5; ++k) {
    const float x = -0.52f + 0.26f * (float)k, z = 1.3f - 0.55f * x * x;
    cone(v3(x, 0.02f, z), v3(0, 1.0f, 0.1f), 0.08f, 0.22f, TOOTH, 4);
  }
  outline(0.02f);
  ell(0, 0.06f, 0.62f, 0.64f, 0.1f, 0.56f, MOUTH, 7, 3);
  ell(0, 0.12f, 0.68f, 0.38f, 0.08f, 0.46f, TONGUE, 6, 3);
  skip_outline();
  end(&WV.jaw);

  // Mound: a dome of freshly turned regolith, darker than the ground, longer forwards, with clods.
  begin();
  ell(0, -0.05f, 0.1f, 1.3f, 0.62f, 1.5f, SOIL, 9, 4);
  ell(0, 0.32f, 0.28f, 0.7f, 0.32f, 0.78f, SOIL2, 7, 3);
  outline(0.055f);
  for (int k = 0; k < 7; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.3f) / 7.0f, r = 1.25f + 0.14f * (float)(k & 1);
    ell(d_sin(a) * r, 0.06f, 0.1f + d_cos(a) * r * 1.15f, 0.24f, 0.16f, 0.24f, (k & 1) ? REGO2 : PLATE3, 4, 2);
  }
  outline(0.03f);
  unlit(true);
  for (int k = 0; k < 4; ++k) {                                           // cracks on top
    const float a = 0.5f + 1.57f * (float)k;
    const Vec3 c = v3(d_sin(a) * 0.36f, 0.57f, 0.28f + d_cos(a) * 0.4f);
    box_rot(c, v3(0.05f, 0.04f, 0.3f), xf_mul(xf_rot_y(a), xf_rot_x(0.3f)), CRACK);
  }
  unlit(false);
  skip_outline();
  end(&WV.mound);

  // Furrow: the broken ground it leaves behind (1 long towards +Z, 1 wide: it is scaled).
  begin();
  flat_quad(v3(-0.5f, 0.02f, -0.5f), v3(-0.38f, 0.02f, 0.5f), v3(0.38f, 0.02f, 0.5f), v3(0.5f, 0.02f, -0.5f), SOIL);
  for (int k = 0; k < 3; ++k) {
    const float z = -0.35f + 0.33f * (float)k, x = 0.18f * (float)((k % 2) * 2 - 1);
    ell(x, 0.02f, z, 0.12f, 0.08f, 0.1f, REGO2, 4, 2);
  }
  end(&WV.furrow);

  begin();
  ell(0, 0, 0, 0.2f, 0.15f, 0.18f, PLATE2, 5, 3);
  ell(0.06f, 0.05f, 0.04f, 0.12f, 0.1f, 0.12f, PLATE, 4, 2);
  outline(0.025f);
  end(&WV.pebble);

  // Cracks: eight dark wedges from near the centre to the edge, a little above the ground.
  begin();
  unlit(true);
  for (int k = 0; k < 8; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.25f * (float)(k & 1)) / 8.0f, w = 0.09f, r0 = 0.25f, r1 = (k & 1) ? 0.8f : 1.0f;
    const Vec3 d = v3(d_sin(a), 0, d_cos(a)), sd = v3(d.z, 0, -d.x);
    const Vec3 mid = d * (0.5f * (r0 + r1)) + sd * (0.08f * (float)((k % 3) - 1));
    flat_quad(d * r0 + sd * w + v3(0, 0.045f, 0), mid + sd * w * 0.8f + v3(0, 0.045f, 0), mid - sd * w * 0.8f + v3(0, 0.045f, 0),
              d * r0 - sd * w + v3(0, 0.045f, 0), CRACK);
    flat_quad(mid + sd * w * 0.8f + v3(0, 0.045f, 0), d * r1 + v3(0, 0.045f, 0), d * r1 + v3(0, 0.046f, 0), mid - sd * w * 0.8f + v3(0, 0.045f, 0), CRACK);
  }
  unlit(false);
  end(&WV.cracks);

  // Broken ground: a dark hole with a rim of clods (where it bursts out away from its dens).
  begin();
  unlit(true);
  ell(0, 0.0f, 0, 0.82f, 0.02f, 0.82f, 0x1C1418, 10, 2);
  unlit(false);
  for (int k = 0; k < 9; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.4f * (float)(k & 1)) / 9.0f;
    ell(d_sin(a) * 0.95f, 0.05f, d_cos(a) * 0.95f, 0.26f, 0.16f, 0.22f, (k & 1) ? REGO2 : REGO, 4, 2);
  }
  outline(0.03f);
  end(&WV.hole);

  begin();
  unlit(true);
  for (int k = -1; k <= 1; k += 2) ell((float)k * 0.36f, 0, 0, 0.16f, 0.13f, 0.1f, AMBER, 6, 3);
  unlit(false);
  end(&WV.glow);
}

// --- poses -----------------------------------------------------------------------------------------

namespace {

// The worm's pose: the curve of its body from inside the ground to the neck, where its head looks
// (hf, unit) and its top (hu, unit, at right angles), how open its mouth is, how swollen its throat,
// how far below its pose it has sunk, how much it trembles, and whether it is dizzy.
struct WormPose {
  Vec3 p[4];
  Vec3 hf, hu;
  float jaw, swell, sink, shake;
  bool stars;
};

Vec3 lerpv(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
Vec3 bezier(const Vec3* p, float t) {
  const float u = 1.0f - t;
  return p[0] * (u * u * u) + p[1] * (3.0f * u * u * t) + p[2] * (3.0f * u * t * t) + p[3] * (t * t * t);
}
Vec3 bezier_d(const Vec3* p, float t) {
  const float u = 1.0f - t;
  return (p[1] - p[0]) * (3.0f * u * u) + (p[2] - p[1]) * (6.0f * u * t) + (p[3] - p[2]) * (3.0f * t * t);
}

// The head looking along f lowered by pitch (radians; negative: up).
void head_dir(WormPose* w, Vec3 f, float pitch) {
  const Vec3 up = v3(0, 1, 0);
  w->hf = normalize(f * d_cos(pitch) - up * d_sin(pitch));
  w->hu = normalize(up * d_cos(pitch) + f * d_sin(pitch));
}

// Standing out of its den at base c, looking along f, swaying (tick: the drawing's clock).
void pose_upright(WormPose* w, Vec3 c, Vec3 f, float tick) {
  const Vec3 up = v3(0, 1, 0), side = v3(f.z, 0, -f.x);
  const float sway = 0.22f * d_sin(tick * 0.035f), breath = 0.06f * d_sin(tick * 0.06f);
  w->p[0] = c - up * 1.6f;
  w->p[1] = c + up * 1.3f - f * 0.25f + side * (0.5f * sway);
  w->p[2] = c + up * 3.25f - f * 0.6f + side * sway;
  w->p[3] = c + up * (STAND + breath) + f * 0.2f + side * (0.4f * sway);
  head_dir(w, f, PITCH);
  w->jaw = 0.2f + 0.07f * d_sin(tick * 0.06f);      // the mouth a little open: the teeth and the dark inside
  w->swell = w->sink = w->shake = 0.0f;
  w->stars = false;
}

// Reared up and leaning back (u: 0..1), ready to crash down along f.
void pose_rear(WormPose* w, Vec3 c, Vec3 f, float u, float tick) {
  pose_upright(w, c, f, tick);
  const Vec3 up = v3(0, 1, 0);
  w->p[1] = w->p[1] - f * (0.45f * u);
  w->p[2] = c + up * (3.25f + 0.7f * u) - f * (0.6f + 1.1f * u);
  w->p[3] = c + up * (STAND + 1.05f * u) - f * (-0.2f + 1.6f * u);
  head_dir(w, f, PITCH - 0.95f * u);
  w->jaw = 0.06f + 0.75f * u;
}

// Lying along f with its head run metres from the base c.
void pose_lying(WormPose* w, Vec3 c, Vec3 f, float run) {
  const Vec3 up = v3(0, 1, 0);
  const float r = fmaxf(run, 1.2f);
  w->p[0] = c - up * 1.6f;
  w->p[1] = c + up * 0.45f + f * 0.55f;
  w->p[2] = c + up * LIE_Y + f * (r * 0.5f);
  w->p[3] = c + up * LIE_Y + f * (r - 0.95f);
  head_dir(w, f, 0.1f);
  w->jaw = 0.22f;
  w->swell = w->sink = w->shake = 0.0f;
  w->stars = false;
}

void pose_mix(WormPose* w, const WormPose& a, const WormPose& b, float t) {
  for (int k = 0; k < 4; ++k) w->p[k] = lerpv(a.p[k], b.p[k], t);
  w->hf = normalize(lerpv(a.hf, b.hf, t));
  w->hu = normalize(lerpv(a.hu, b.hu, t));
  w->jaw = lerpf(a.jaw, b.jaw, t);
  w->swell = lerpf(a.swell, b.swell, t);
  w->sink = lerpf(a.sink, b.sink, t);
  w->shake = lerpf(a.shake, b.shake, t);
  w->stars = t < 0.5f ? a.stars : b.stars;
}

Vec3 den_centre(const Game& g, const Boss& b) { return b.den >= 0 && b.den < g.L.ndens ? g.L.dens[b.den].c : b.pos; }

// Where its body comes out of the ground: its den, or where it is (out of the ground away from them).
Vec3 base_of(const Game& g, const Boss& b) {
  if (b.act == luna::WA_SLAM) return den_centre(g, b);
  return v3(b.pos.x, 0.0f, b.pos.z);
}

// The slam: rearing up (until the windup ends), falling, lying, pulling back into the den.
void pose_slam(WormPose* w, const Boss& b, Vec3 c, Vec3 f, float tick) {
  const float t = (float)b.act_t, wind = (float)(b.wind > 0 ? b.wind : 1), hit = (float)b.end_t;
  if (t < wind) {
    pose_rear(w, c, f, smooth01(t / wind), tick);
    w->shake = t > wind - 14.0f ? 0.03f : 0.0f;
    return;
  }
  WormPose rear, lie;
  pose_rear(&rear, c, f, 1.0f, tick);
  pose_lying(&lie, c, f, b.lane);
  if (t < hit) {                                    // falling, faster and faster
    const float u = clampf((t - wind) / fmaxf(hit - wind, 1.0f), 0.0f, 1.0f);
    pose_mix(w, rear, lie, u * u);
    return;
  }
  pose_lying(w, c, f, b.run);
  if (t < hit + (float)b.cd) {                      // lying, dizzy: the stars, the mouth half open
    w->stars = true;
    w->jaw = 0.3f + 0.08f * d_sin(t * 0.2f);
    w->shake = 0.012f * d_sin(t * 0.9f);
    if (t < hit + 10.0f) w->sink = -0.12f * (1.0f - (t - hit) / 10.0f);   // a little bounce on the impact
    return;
  }
  WormPose up;                                      // pulling back: it gets up again as its head comes back
  pose_upright(&up, c, f, tick);
  const float k = 1.0f - clampf(b.run / fmaxf(b.lane, 0.1f), 0.0f, 1.0f);
  pose_mix(w, *w, up, k * k);
}

// The volley: it pulls its head back while its throat swells, then at every stone the head snaps
// forward with the mouth wide open.
void pose_volley(WormPose* w, const Boss& b, Vec3 c, Vec3 f, float tick) {
  pose_upright(w, c, f, tick);
  const float t = (float)b.act_t, wind = (float)(b.wind > 0 ? b.wind : 1);
  float back = t < wind ? smooth01(t / wind) : 0.0f, snap = 0.0f;
  if (t >= wind) {
    const float s = t - (float)b.end_t;
    snap = s < 3.0f ? s / 3.0f : fmaxf(0.0f, 1.0f - (s - 3.0f) / 9.0f);
    if (b.shots > 0) back = fmaxf(back, clampf((s - 8.0f) / 6.0f, 0.0f, 0.6f));   // ready for the next one
  }
  w->p[3] = w->p[3] - f * (0.55f * back) + f * (0.6f * snap) + v3(0, 0.25f * back, 0);
  w->p[2] = w->p[2] - f * (0.25f * back);
  head_dir(w, f, PITCH - 0.45f * back + 0.45f * snap);
  w->jaw = 0.06f + 0.95f * snap;
  w->swell = b.shots > 0 ? 0.35f * fmaxf(back, t < wind ? smooth01(t / wind) : 0.0f) : 0.0f;
}

// The whole pose from the state of the worm (alive).
void worm_pose(const Game& g, const Boss& b, WormPose* w) {
  const float tick = (float)g.tick;
  const Vec3 f = dir_yaw(b.face), c = base_of(g, b);
  switch (b.act) {
    case luna::WA_SLAM:
      pose_slam(w, b, c, f, tick);
      break;
    case luna::WA_VOLLEY:
      pose_volley(w, b, c, f, tick);
      break;
    case luna::WA_ROAR: {
      pose_upright(w, c, f, tick);
      const float t = (float)b.act_t, u = span(t, 0.0f, 10.0f) * (1.0f - span(t, (float)b.wind - 12.0f, (float)b.wind));
      w->p[3] = w->p[3] + v3(0, 0.45f * u, 0) - f * (0.3f * u);
      head_dir(w, f, lerpf(PITCH, -0.75f, u));
      w->jaw = lerpf(w->jaw, 1.0f, u);
      w->shake = 0.07f * u;
      break;
    }
    case luna::WA_ERUPT: {                          // just burst out: mouth wide open, then looking around
      pose_upright(w, c, f, tick);
      const float s = (float)(b.act_t - b.wind);
      w->jaw = lerpf(w->jaw, 0.95f, 1.0f - span(s, 4.0f, 26.0f));
      head_dir(w, f, lerpf(PITCH, -0.4f, 1.0f - span(s, 4.0f, 26.0f)));
      break;
    }
    case luna::WA_DIVE: {                           // it arches its head down and sinks
      pose_upright(w, c, f, tick);
      const float u = 1.0f - b.amp;
      w->p[3] = w->p[3] + f * (0.9f * u);
      head_dir(w, f, PITCH + 1.1f * u);
      w->jaw = 0.0f;
      break;
    }
    default:
      pose_upright(w, c, f, tick);
      break;
  }
  if (b.amp < 1.0f) w->sink += (1.0f - b.amp) * (STAND + 1.8f);     // coming out of the ground, or diving
}

// Beaten: a scream at the sky, then it collapses along where it faces and sinks into the ground.
void dead_pose(const Game& g, const Boss& b, WormPose* w) {
  const float t = (float)b.dead_t, tick = (float)g.tick;
  const Vec3 f = dir_yaw(b.face), c = base_of(g, b);
  const bool lying = b.act == luna::WA_SLAM && b.act_t >= b.end_t;
  WormPose scream, down;
  pose_lying(&down, c, f, lying ? fmaxf(b.run, 1.2f) : 6.0f);
  if (lying) {
    scream = down;
    head_dir(&scream, f, -0.5f);
    scream.jaw = 1.0f;
  } else {
    pose_upright(&scream, c, f, tick);
    scream.p[3] = scream.p[3] + v3(0, 0.4f, 0);
    head_dir(&scream, f, -0.8f);
    scream.jaw = 1.0f;
  }
  scream.shake = 0.09f;
  const float fall = span(t, 16.0f, 40.0f);
  pose_mix(w, scream, down, fall * fall);
  w->jaw = lerpf(1.0f, 0.5f, fall);
  w->sink = 3.0f * span(t, 46.0f, 96.0f);
  w->stars = false;
}

// Small hops of a pebble k (the drawing's clock): 0..1.
float hop(float tick, int k, float speed) { return fabsf(d_sin(tick * speed + (float)k * 1.9f)); }

// The ground trembling around c within r (u: how strong, 0..1): pebbles hopping, cracks spreading.
void trembling(const Game& g, Vec3 c, float r, float u, int npeb, float crack_r) {
  const float tick = (float)g.tick;
  if (crack_r > 0.05f) push(&WV.cracks, xf_mul(at(c.x, 0.0f, c.z, (float)((int)(c.x * 7.0f + c.z * 3.0f) % 7)), xf_scale(crack_r, 1.0f, crack_r)));
  for (int k = 0; k < npeb; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.35f * (float)(k & 1)) / (float)npeb, rr = r + 0.18f * (float)(k % 3);
    const float y = 0.05f + 0.32f * u * hop(tick, k, 0.42f + 0.05f * (float)(k % 4));
    push(&WV.pebble, xf_mul(at(c.x + d_sin(a) * rr, y, c.z + d_cos(a) * rr, a + tick * 0.1f * u), xf_scale(1.0f + 0.3f * (float)(k & 1), 1.0f, 1.0f)));
  }
}

// Under the ground: the den about to open, the mound that runs, the ground swelling where it erupts.
void draw_under(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tick = (float)g.tick;
  const Vec3 f = dir_yaw(b.face);
  if (b.act == luna::WA_RISE || b.act == luna::WA_NONE) {
    if (b.act != luna::WA_RISE) return;
    const Vec3 c = den_centre(g, b);
    const float r = b.den >= 0 && b.den < g.L.ndens ? g.L.dens[b.den].r : 1.0f;
    const float u = clampf((float)b.act_t / (float)(b.wind > 0 ? b.wind : 1), 0.0f, 1.0f);
    trembling(g, c, r + 0.25f, 0.4f + 0.6f * u, 9, r + 0.4f + 1.1f * u);
    if (u > 0.45f) {                                // its eyes glow in the dark of the hole, coming up
      const float e = (u - 0.45f) / 0.55f;
      const float k = 1.1f + 1.0f * e;
      push(&WV.glow, scaled(at(c.x + f.x * 0.25f, 0.06f, c.z + f.z * 0.25f, b.face), k, 0.6f, k));
    }
    return;
  }
  if (b.act == luna::WA_ERUPT) {                    // inside the red circle the ground swells and cracks
    const float u = clampf((float)b.act_t / (float)(b.wind > 0 ? b.wind : 1), 0.0f, 1.0f);
    const float sh = 0.05f * u * d_sin(tick * 2.3f);
    trembling(g, b.aim, 1.0f, 0.5f + 0.5f * u, 7, 0.7f + 1.2f * u);
    push(&WV.mound, scaled(at(b.pos.x + sh, 0.0f, b.pos.z, b.face), 0.55f + 0.2f * u, 0.8f + 0.6f * u, 0.55f + 0.2f * u), flash, dim);
    return;
  }
  // The mound that runs (not while it is still in the hole of a den).
  if (level_den_at(&g.L, b.pos.x, b.pos.z) >= 0) return;
  const float ph = b.phase;
  const float bob = 0.12f * fabsf(d_sin(ph * 3.0f)), wob = 0.06f * d_sin(ph * 5.0f);
  for (int k = 0; k < 3; ++k) {                     // the broken ground behind it
    const Vec3 p = b.pos - f * (1.6f + 1.0f * (float)k);
    if (level_den_at(&g.L, p.x, p.z) < 0) push(&WV.furrow, scaled(at(p.x, 0.0f, p.z, b.face), 1.1f - 0.25f * (float)k, 1.0f, 1.0f));
  }
  push(&WV.mound, scaled(at(b.pos.x, 0.0f, b.pos.z, b.face), 1.0f + wob, 1.0f + bob, 1.0f - wob), flash, dim);
  for (int k = 0; k < 3; ++k) {                     // clods kicked up in front of it
    const float a = b.face + 0.9f * (float)(k - 1), s = hop(ph * 1.3f, k, 1.0f);
    const Vec3 p = b.pos + dir_yaw(a) * (1.25f + 0.25f * s) + v3(0, 0.05f + 0.35f * s, 0);
    push(&WV.pebble, at(p, ph * 2.0f + (float)k));
  }
  push(shadow(g, 1), xf_mul(xf_translate(v3(b.pos.x, 0.005f, b.pos.z)), xf_scale(1.2f, 1.0f, 1.2f)));
}

// The body along its curve, the head with its jaw, the stars of the dizzy one, the shadow.
void draw_body(const Game& g, const Boss& b, const WormPose& w, uint8_t flash, uint8_t dim) {
  const Vec3 down = v3(0, -w.sink, 0);
  const Vec3 f = dir_yaw(b.face), side = v3(f.z, 0, -f.x);
  const Vec3 sh = side * (w.shake * d_sin((float)g.tick * 1.9f));
  const float sq = 1.0f + 0.5f * b.sq;
  for (int k = 0; k < SEGS; ++k) {
    const float t = ((float)k + 0.5f) / (float)SEGS;
    const Vec3 c = bezier(w.p, t) + down + sh * t;
    if (c.y < -0.95f) continue;                     // still under the ground
    const Vec3 ty = normalize(bezier_d(w.p, t)), tz = normalize(cross(side, ty)), tx = cross(ty, tz);
    float s = 1.06f - 0.16f * t;
    if (k >= SEGS - 3) s *= 1.0f + w.swell * (float)(k - SEGS + 4) / 3.0f;   // the throat, swollen with stones
    // Stretched along the body where it is long (lying), so that the segments still touch.
    const float gap = length(bezier(w.p, t + 0.5f / (float)SEGS) - bezier(w.p, t - 0.5f / (float)SEGS));
    const float sl = clampf(gap / 0.82f, 1.0f, 1.7f);
    push(&WV.seg[k & 1], xf_mul(xf_translate(c), xf_mul(xf_axes(tx, ty, tz), xf_scale(s, s * sq * sl, s))), flash, dim);
  }
  const Vec3 neck = w.p[3] + down + sh;
  if (neck.y > -1.6f) {
    const Xform hx = xf_mul(xf_translate(neck), xf_mul(xf_axes(cross(w.hu, w.hf), w.hu, w.hf), xf_scale(HEAD_K, HEAD_K, HEAD_K)));
    push(&WV.head, hx, flash, dim);
    push(&WV.jaw, xf_mul(hx, xf_mul(xf_translate(JAW_HINGE), xf_rot_x(clampf(w.jaw, 0.0f, 1.05f)))), flash, dim);
    if (w.stars) {
      const Vec3 top = xf_point(hx, v3(0, 1.6f, 0.5f));
      for (int q = 0; q < 4; ++q) {
        const float a = (float)g.tick * 0.16f + (float)q * D_HALF_PI;
        push(&M.stars, scaled(at(top.x + 1.0f * d_cos(a), top.y + 0.15f * d_sin(a * 2.0f), top.z + 1.0f * d_sin(a), a * 1.5f), 4.2f, 4.2f, 4.2f));
      }
    }
  }
}

}  // namespace

void draw_worm(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  if (b.alive && b.under) {
    draw_under(g, b, flash, dim);
    return;
  }
  WormPose w;
  if (b.alive) worm_pose(g, b, &w);
  else dead_pose(g, b, &w);
  const Vec3 c = base_of(g, b);
  const bool den = b.den >= 0 && b.den < g.L.ndens && dist2d(c, g.L.dens[b.den].c) < 0.5f;
  if (!den && w.sink < STAND) push(&WV.hole, xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(1.15f, 1.0f, 1.15f)));
  if (b.alive && b.act == luna::WA_ERUPT && b.act_t < b.wind + 10) trembling(g, c, 1.0f, 1.0f, 7, 1.9f);
  draw_body(g, b, w, flash, dim);
  if (w.sink > STAND + 1.0f) return;
  // Shadows: at its base, and under its head and its body when it lies on the ground.
  push(shadow(g, 3), xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(1.15f, 1.0f, 1.15f)));
  const Vec3 head = w.p[3] + w.hf * 0.6f;
  if (head.y - w.sink < 2.0f && dist2d(head, c) > 1.5f) {
    push(shadow(g, 3), xf_translate(v3(head.x, 0.0f, head.z)));
    const Vec3 mid = bezier(w.p, 0.6f);
    push(shadow(g, 2), xf_translate(v3(mid.x, 0.0f, mid.z)));
  }
}

}  // namespace look

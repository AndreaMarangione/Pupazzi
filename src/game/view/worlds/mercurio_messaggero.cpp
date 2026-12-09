// Mercurio (Mercury, 0.10): the look of the winged messenger, the boss of Caloris, and of its feathers (SK_FEATHER). Its
// row is in worlds/looks.cpp (BOSS_LOOKS), its actions (MS_*), the times it shares with the rules and what each field of
// Boss means for it in game/sim/worlds/mercurio.h; its rules in game/sim/worlds/mercurio_messaggero.cpp.
//
// An original great bird of polished metal: a sleek body of steel with a chest like a mirror and a gold collar, a sharp
// head with a long gold beak, two little gold blades swept back from its temples and eyes that glow (gold, orange when it
// speeds up, red in its last phase); wings of blades, each one a row of six long metal blades on an arm with a gold
// leading edge, that fan open and close; a tail of five blades in a fan; legs of gold with black talons. The light of the
// sun runs on the metal: where a wing or the chest turns towards the camera with the light behind it, a glint flashes
// (brighter in the sun's flare, all over it while it basks). In the air its wings beat, its legs are tucked and its
// shadow is on the ground; it hovers north of its circle with its wings and tail spread, and comes down onto it braking,
// talons out, gripping the rock as it lands. Landed it stands upright with its wings folded along its body, the tail
// fan towards its spire. Before the feathers it spreads its wings wide and high, the blades fanned and flashing, and
// throws them forward; before the dive it gathers (crouched, wings tight, head low) and then skims low along its lane
// with the wings swept back; crying to the sun it spreads its wings to the sky and shakes; basking it holds them open
// to the light; dazed it staggers, the wings drooping, the stars round its head. Beaten, it falls and fades in a burst of
// quicksilver. The trail of light of its last phase: bright streaks along the pools of its dive. Triangles: about as many
// as the big bosses (1,200-1,800).
#include "game/view/draw_int.h"
#include "game/sim/worlds/mercurio.h"

namespace look {

namespace {

struct MessengerMeshes {
  Mesh torso;           // body, chest, neck, thighs, gold collar (origin at the middle of its body, +Z forward)
  Mesh head, jaw;       // the head with the upper beak and its little blades (origin at the neck); the lower beak (at its hinge)
  Mesh eyes[3];         // the glowing eyes, in the head's coordinates: gold, orange (faster), red (last phase)
  Mesh arm[2];          // the arm of each wing with its gold leading edge (0 right, along +X; 1 left, along -X; origin at the shoulder)
  Mesh blade[2];        // a blade of the wings (flat, 1 long along +Z from its root): silver, steel
  Mesh tail;            // a blade of the tail (flat, 1 long along +Z)
  Mesh shank;           // a leg: 1 long along -Y from the joint (it is scaled)
  Mesh talons[2];       // the talons, open and gripping (origin at the ankle, toes towards +Z)
  Mesh glint;           // a glint of the sun (a flat four-pointed star facing +Z, both sides, unlit)
  Mesh disc;            // the glow of a pool of its trail of light (flat, unlit, radius 1)
  Mesh feather;         // a feather (SK_FEATHER), 1 long along +Z, centred at the origin
  Mesh streak;          // a bright streak of its trail of light (flat, unlit, 1 long along +Z, 1 wide)
};
MessengerMeshes MM;

const uint32_t STEEL = 0x8E9BB0, STEEL2 = 0x6C7890, SILVER = 0xD2DAE6, MIRROR = 0xEEF3FA, GOLD = 0xE8B648, GOLD2 = 0xB88A2E;
const uint32_t TALON = 0x2A2630;
const uint32_t EYE_COL[3] = { 0xFFF0A0, 0xFFA040, 0xFF4A34 };

// Where its pieces are, in its own coordinates (the middle of its body; +Z forward, +Y up).
const Vec3 NECK = { 0.0f, 0.62f, 0.86f };      // the head's pivot
const Vec3 SHOULDER = { 0.44f, 0.3f, 0.22f };  // the right wing's shoulder (the left one: -x)
const Vec3 HIP = { 0.26f, -0.42f, 0.04f };     // the right hip (the left one: -x)
const Vec3 TAIL_ROOT = { 0.0f, 0.02f, -0.95f };
const Vec3 JAW_HINGE = { 0.0f, 0.0f, 0.36f };  // in the head's coordinates
const float BODY_Y = 1.45f;                    // the middle of its body above the ground, standing
const float FLY_K = 0.8f;                      // in the air: BODY_Y + Boss::fly_h times this
const float THIGH = 0.55f, SHIN = 0.78f;       // the two pieces of a leg
const int NBLADES = 6, NTAIL = 5;
const float BLADE_ROOT[NBLADES] = { 0.2f, 0.45f, 0.7f, 0.95f, 1.2f, 1.42f };    // along the arm
const float BLADE_LEN[NBLADES] = { 0.85f, 1.0f, 1.15f, 1.3f, 1.42f, 1.5f };
const float TAIL_LEN[NTAIL] = { 1.0f, 1.15f, 1.25f, 1.15f, 1.0f };

Vec3 mirror(Vec3 v, float s) { return v3(v.x * s, v.y, v.z); }

}  // namespace

// The meshes, all in its own coordinates: the body with its neck and thighs, the head, the jaw, the eyes, the arms of
// the wings, two blades for the wings and one for the tail, a leg, the talons open and gripping, a glint; the feather and
// a streak of light.
void build_messenger(void) {
  begin();
  ell(0.0f, 0.06f, -0.08f, 0.52f, 0.5f, 1.0f, STEEL, 9, 5);                 // the back
  ell(0.0f, -0.1f, 0.26f, 0.46f, 0.47f, 0.72f, SILVER, 8, 4);               // the chest
  ell(0.0f, 0.42f, 0.72f, 0.27f, 0.32f, 0.3f, STEEL, 6, 4);                 // the neck
  for (int s = -1; s <= 1; s += 2) ell(0.27f * (float)s, -0.4f, 0.02f, 0.17f, 0.24f, 0.21f, STEEL2, 5, 3);   // the thighs
  outline(0.045f);
  ell(0.0f, 0.3f, 0.66f, 0.32f, 0.11f, 0.26f, GOLD, 8, 2);                   // the gold collar
  ell(0.0f, -0.08f, 0.62f, 0.3f, 0.36f, 0.3f, MIRROR, 6, 3);                // the mirror of the chest
  outline(0.035f);
  shine(0.16f, 0.12f, 0.92f, 0.09f);
  shine(-0.12f, 0.38f, 0.2f, 0.07f);
  end(&MM.torso);
  // The head: a sharp skull, the upper beak, two little gold blades swept back from its temples and one on its crown.
  begin();
  ell(0.0f, 0.12f, 0.1f, 0.25f, 0.24f, 0.36f, SILVER, 7, 4);
  cone(v3(0.0f, 0.06f, 0.38f), v3(0.0f, -0.12f, 1.0f), 0.12f, 0.58f, GOLD, 5);
  outline(0.035f);
  for (int s = -1; s <= 1; s += 2)
    blade(0.0f, 0.05f, 0.18f, 0.09f, 0.5f, 0.02f, xf_mul(xf_translate(v3(0.21f * (float)s, 0.22f, 0.02f)), xf_mul(xf_rot_y(D_PI - 0.35f * (float)s), xf_rot_x(-0.5f))),
          GOLD);
  blade(0.0f, 0.05f, 0.2f, 0.08f, 0.45f, 0.02f, xf_mul(xf_translate(v3(0.0f, 0.34f, -0.05f)), xf_mul(xf_rot_y(D_PI), xf_rot_x(-0.75f))), GOLD);
  outline(0.025f);
  shine(0.08f, 0.3f, 0.22f, 0.06f);
  end(&MM.head);
  begin();
  cone(v3(0, 0, 0), v3(0.0f, -0.08f, 1.0f), 0.085f, 0.42f, GOLD2, 5);
  outline(0.03f);
  end(&MM.jaw);
  for (int c = 0; c < 3; ++c) {                   // narrow slits that glow, a white core in each
    begin();
    unlit(true);
    for (int s = -1; s <= 1; s += 2) {
      ell_rot(v3(0.17f * (float)s, 0.17f, 0.3f), v3(0.075f, 0.04f, 0.05f), xf_rot_y(0.5f * (float)s), EYE_COL[c], 5, 2);
      ell(0.18f * (float)s, 0.175f, 0.33f, 0.025f, 0.02f, 0.02f, 0xFFFFFF, 4, 2);
    }
    unlit(false);
    end(&MM.eyes[c]);
  }
  // The arm of each wing: a bone of steel from the shoulder to the wrist with its gold leading edge, the coverts on it.
  for (int side = 0; side < 2; ++side) {
    const float s = side ? -1.0f : 1.0f;
    begin();
    ell(0.75f * s, 0.0f, 0.04f, 0.8f, 0.08f, 0.2f, STEEL, 8, 3);
    ell(0.62f * s, -0.02f, -0.18f, 0.66f, 0.05f, 0.3f, SILVER, 7, 2);
    outline(0.03f);
    tube(v3(0.06f * s, 0.03f, 0.22f), v3(1.48f * s, 0.0f, 0.1f), 0.045f, GOLD, 4);
    end(&MM.arm[side]);
  }
  // The blades: flat (their width along X, thin along Y), from the root at the origin to the tip at +Z 1.
  for (int k = 0; k < 2; ++k) {
    begin();
    blade(0.0f, 0.06f, 0.5f, 0.12f, 1.0f, 0.022f, xf_rot_z(D_HALF_PI), k ? STEEL : SILVER);
    outline(0.022f);
    end(&MM.blade[k]);
  }
  begin();
  blade(0.0f, 0.07f, 0.62f, 0.15f, 1.0f, 0.024f, xf_rot_z(D_HALF_PI), SILVER);
  outline(0.022f);
  end(&MM.tail);
  begin();
  tube(v3(0, 0, 0), v3(0, -1.0f, 0), 0.055f, GOLD2, 5);
  end(&MM.shank);
  for (int k = 0; k < 2; ++k) {                   // three toes forward and one back, each with its black talon
    begin();
    const float spread = k ? 0.35f : 0.65f, bend = k ? 1.1f : 0.2f;
    for (int t = -1; t <= 1; ++t) {
      const Vec3 d = dir_yaw(spread * (float)t);
      const Vec3 knuckle = v3(d.x * 0.2f, 0.02f, d.z * 0.2f);
      tube(v3(0, 0, 0), knuckle, 0.035f, GOLD2, 3);
      cone(knuckle, v3(d.x, -bend * 0.6f, d.z), 0.035f, 0.2f, TALON, 3);
    }
    tube(v3(0, 0, 0), v3(0.0f, 0.02f, -0.14f), 0.033f, GOLD2, 3);
    cone(v3(0.0f, 0.02f, -0.14f), v3(0.0f, -bend * 0.6f, -1.0f), 0.033f, 0.16f, TALON, 3);
    end(&MM.talons[k]);
  }
  begin();
  unlit(true);
  {
    const int c = mb_vert(&B, v3(0, 0, 0));
    for (int k = 0; k < 4; ++k) {                  // four thin points round a bright middle, seen from both sides
      const float a = D_HALF_PI * (float)k, w = 0.045f;
      const int tip = mb_vert(&B, v3(0.24f * d_cos(a), 0.24f * d_sin(a), 0.0f));
      const int l = mb_vert(&B, v3(w * d_cos(a + D_HALF_PI), w * d_sin(a + D_HALF_PI), 0.0f));
      tri_from(c, l, tip, v3(0, 0, -1), 0xFFFFFF);
      tri_from(c, l, tip, v3(0, 0, 1), 0xFFFFFF);
    }
  }
  unlit(false);
  end(&MM.glint);
  begin();
  unlit(true);
  mb_disc(&B, v3(0, 0.05f, 0), 1.0f, 12, 0xFFD878);
  mb_disc(&B, v3(0, 0.055f, 0), 0.55f, 10, 0xFFF4D0);
  unlit(false);
  end(&MM.disc);
  begin();
  blade(-0.5f, 0.05f, 0.05f, 0.11f, 0.5f, 0.02f, xf_rot_z(D_HALF_PI), SILVER);
  outline(0.02f);
  tube(v3(0.0f, 0.0f, -0.55f), v3(0.0f, 0.0f, -0.25f), 0.018f, GOLD, 3);
  end(&MM.feather);
  begin();
  unlit(true);
  flat_quad(v3(-0.5f, 0.06f, 0.0f), v3(0.5f, 0.06f, 0.0f), v3(0.5f, 0.06f, 1.0f), v3(-0.5f, 0.06f, 1.0f), 0xFFE9A0);
  flat_quad(v3(-0.22f, 0.065f, 0.0f), v3(0.22f, 0.065f, 0.0f), v3(0.22f, 0.065f, 1.0f), v3(-0.22f, 0.065f, 1.0f), 0xFFFDF0);
  unlit(false);
  end(&MM.streak);
}

namespace {

// --- poses ---------------------------------------------------------------------------------------------------------------

// The pose of the bird: where the middle of its body is and how it is turned (yaw; pitch: nose down +; roll), its squash;
// its wings (open, raised, beating, swept back; the blades fanned), its tail (fanned, raised), its head (turned, bent down
// +; the beak open), its legs (tucked, reaching forward; the talons gripping), its eyes, the glints, the stars.
struct BirdPose {
  Vec3 at;
  float yaw, pitch, roll, sq;
  float open, lift, beat, sweep, fan;
  float tail, tail_up, tail_yaw;
  float head_yaw, head_pitch, beak;
  float tuck, reach, grip;
  float shake;
  int eyes;
  float blink, glow;
  bool stars;
};

int stage_of(const Boss& b) { return b.stage < 0 ? 0 : (b.stage > 2 ? 2 : b.stage); }

// Blinking from the game's clock: shut for 6 frames about every 4 seconds.
float blink_of(const Game& g) {
  const int t = (int)(g.tick % 250u);
  return t < 6 ? fabsf((float)t - 2.5f) / 2.5f : 1.0f;
}

// Standing landed: upright, the wings folded along its body, the tail down towards its spire, the head to its target.
BirdPose stand_pose(const Game& g, const Boss& b) {
  BirdPose p;
  const float tk = (float)g.tick, br = 0.03f * d_sin(tk * 0.06f);
  p.at = v3(b.pos.x, BODY_Y + br, b.pos.z);
  p.yaw = b.face;
  p.pitch = -0.32f;
  p.roll = 0.0f;
  p.sq = b.sq;
  p.open = 0.0f;
  p.lift = p.beat = p.sweep = 0.0f;
  p.fan = 0.0f;
  p.tail = 0.15f;
  p.tail_up = 0.0f;
  p.tail_yaw = 0.0f;
  p.head_yaw = 0.0f;
  p.head_pitch = 0.28f + 0.05f * d_sin(tk * 0.05f);
  p.beak = 0.0f;
  p.tuck = 0.0f;
  p.reach = 0.0f;
  p.grip = 1.0f;
  p.shake = 0.0f;
  p.eyes = stage_of(b);
  p.blink = blink_of(g);
  p.glow = 0.0f;
  p.stars = false;
  if (b.target >= 0 && b.target < MAX_PLAYERS && g.pl[b.target].active) {   // the head towards its target
    const Vec3 t = g.pl[b.target].pos;
    p.head_yaw = clampf(d_wrap_pi(yaw_of(t.x - b.pos.x, t.z - b.pos.z) - b.face), -0.8f, 0.8f);
  }
  if (b.den >= 0 && b.den < g.L.nspires) {         // the tail fan towards its spire, resting on it
    const Vec3 s = g.L.spire[b.den];
    p.tail_yaw = clampf(d_wrap_pi(yaw_of(s.x - b.pos.x, s.z - b.pos.z) - (b.face + D_PI)), -0.9f, 0.9f);
    p.tail = 0.45f;
  }
  return p;
}

// In the air: the wings open and beating, the legs tucked, the body level, the tail a little fanned.
void flight(BirdPose* p, const Game& g, const Boss& b, float h) {
  const float tk = (float)g.tick;
  p->at.y = BODY_Y + h * FLY_K;
  p->pitch = 0.08f;
  p->open = 1.0f;
  p->fan = 0.65f;
  p->beat = 0.55f * d_sin(tk * 0.32f);
  p->lift = 0.1f;
  p->tuck = 1.0f;
  p->grip = 1.0f;
  p->tail = 0.45f;
  p->tail_up = 0.0f;
  p->tail_yaw = 0.0f;
  p->head_pitch = 0.15f;
}

// The pose from the move in progress (alive).
BirdPose bird_pose(const Game& g, const Boss& b) {
  BirdPose p = stand_pose(g, b);
  const float tk = (float)g.tick, t = (float)b.act_t, wind = (float)(b.wind > 0 ? b.wind : 1);
  switch (b.act) {
    case mercurio::MS_NONE:
    case mercurio::MS_FLY:
      flight(&p, g, b, b.fly_h);
      break;
    case mercurio::MS_LAND: {
      const float drop = wind - (float)mercurio::LAND_DROP;
      flight(&p, g, b, b.fly_h);
      if (t < drop) {                               // hovering: the wings wide, beating, the tail fanned
        p.fan = 0.85f;
        p.tail = 0.8f;
        p.pitch = -0.25f;
        p.beat = 0.6f * d_sin(tk * 0.36f);
        p.head_pitch = 0.5f;
      } else {                                      // down onto it braking: wings raised and back, talons out, tail spread
        const float u = clampf((t - drop) / (float)mercurio::LAND_DROP, 0.0f, 1.0f);
        p.pitch = lerpf(-0.25f, -0.6f, u);
        p.beat = 0.0f;
        p.lift = 0.55f * u;
        p.sweep = 0.45f * u;
        p.fan = 1.0f;
        p.tail = 1.0f;
        p.tail_up = -0.3f * u;
        p.tuck = 1.0f - u;
        p.reach = u;
        p.grip = 0.0f;
        p.head_pitch = 0.3f;
        p.at.y = BODY_Y + b.fly_h * FLY_K;
      }
      break;
    }
    case mercurio::MS_PERCH:
    case mercurio::MS_BASK: {
      const float land = clampf((float)b.check_t / 24.0f, 0.0f, 1.0f);   // just landed: the wings settle, the talons grip
      if (land < 1.0f) {
        p.open = 1.0f - smooth01(land);
        p.lift = 0.5f * (1.0f - land);
        p.fan = 1.0f - land;
        p.grip = smooth01(land * 2.0f);
        p.at.y -= 0.18f * d_sin(land * D_PI);
      }
      if (b.act == mercurio::MS_BASK) {             // its wings open to the light, the head up, the metal glowing
        const float u = span(t, 0.0f, 30.0f);
        p.open = fmaxf(p.open, 0.9f * u);
        p.fan = fmaxf(p.fan, 0.85f * u);
        p.lift = 0.35f * u + 0.04f * d_sin(tk * 0.08f);
        p.sweep = -0.1f * u;
        p.tail = 0.9f * u + p.tail * (1.0f - u);
        p.head_pitch = lerpf(p.head_pitch, -0.35f, u);
        p.head_yaw *= 1.0f - 0.5f * u;
        p.glow = u;
      }
      break;
    }
    case mercurio::MS_FEATHERS:
      if (t < wind) {                               // the wings spread wide and high, the blades fanning and flashing
        const float u = smooth01(t / wind);
        p.open = u;
        p.fan = u;
        p.lift = 0.6f * u;
        p.sweep = 0.25f * u;
        p.tail = 0.3f + 0.6f * u;
        p.pitch = -0.32f + 0.12f * u;
        p.beak = 0.5f * u;
        p.head_yaw *= 1.0f - u;
        p.head_pitch = 0.2f;
        p.shake = 0.02f * span(t, wind - 12.0f, wind);
        p.glow = 0.6f * u;
      } else {                                      // thrown forward, then folded again
        const float s = t - wind, k = 1.0f - span(s, 2.0f, 12.0f);
        p.open = k;
        p.fan = k;
        p.lift = 0.6f * k;
        p.sweep = -0.6f * span(s, 0.0f, 3.0f) * k;
        p.pitch = -0.2f + 0.15f * k;
        p.beak = 0.6f * k;
        p.head_pitch = 0.35f;
      }
      break;
    case mercurio::MS_DIVE:
      if (t < wind) {                               // gathered: crouched, the wings tight, the head low along its lane
        const float u = smooth01(t / 18.0f);
        p.at.y = BODY_Y - 0.45f * u;
        p.pitch = lerpf(-0.32f, 0.3f, u);
        p.open = 0.0f;
        p.sweep = 0.2f * u;
        p.tail = 0.0f;
        p.tail_up = 0.2f * u;
        p.head_yaw *= 1.0f - u;
        p.head_pitch = lerpf(p.head_pitch, 0.1f, u);
        p.grip = 1.0f;
        p.shake = 0.025f * span(t, wind - 16.0f, wind);
      } else {                                      // low and fast along it, the wings swept back, the legs tucked
        p.at.y = 1.25f;
        p.pitch = 0.18f;
        p.open = 0.55f;
        p.sweep = 0.85f;
        p.lift = 0.15f;
        p.beat = 0.08f * d_sin(tk * 0.9f);
        p.fan = 0.2f;
        p.tail = 0.1f;
        p.tail_up = 0.0f;
        p.tail_yaw = 0.0f;
        p.tuck = 1.0f;
        p.head_yaw = 0.0f;
        p.head_pitch = 0.05f;
        p.beak = 0.3f;
      }
      break;
    case mercurio::MS_RISE: {                       // up: strong beats, the legs dangling, then tucked
      const float u = clampf(t / wind, 0.0f, 1.0f);
      p.at.y = BODY_Y + b.fly_h * FLY_K;
      p.open = 1.0f;
      p.fan = 0.8f;
      p.beat = 0.7f * d_sin(tk * 0.42f);
      p.lift = 0.15f;
      p.pitch = lerpf(-0.45f, 0.0f, u);
      p.tuck = u;
      p.tail = 0.7f;
      p.tail_up = -0.2f;
      p.tail_yaw = 0.0f;
      p.beak = 0.5f * (1.0f - u);
      break;
    }
    case mercurio::MS_ACCEL: {                      // the wings to the sky, the beak wide, shaking, the metal flashing
      const float u = span(t, 0.0f, 10.0f) * (1.0f - span(t, wind - 12.0f, wind));
      p.open = u;
      p.fan = u;
      p.lift = 0.9f * u;
      p.sweep = -0.15f * u;
      p.tail = 0.3f + 0.7f * u;
      p.pitch = lerpf(-0.32f, -0.55f, u);
      p.head_pitch = lerpf(p.head_pitch, -0.9f, u);
      p.head_yaw *= 1.0f - u;
      p.beak = u;
      p.shake = 0.05f * u;
      p.glow = u;
      p.eyes = 2;
      break;
    }
    case mercurio::MS_DAZED: {                      // staggering, the wings drooping to the ground, the head bobbing, the stars
      const float u = span(t, 0.0f, 8.0f) * (1.0f - span(t, wind - 12.0f, wind));
      p.at.y -= 0.25f * u;
      p.roll = 0.24f * u * d_sin(t * 0.11f);
      p.pitch = lerpf(-0.32f, 0.12f, u);
      p.open = 0.45f * u;
      p.lift = -0.55f * u;
      p.fan = 0.3f * u;
      p.tail = 0.5f;
      p.tail_up = -0.2f * u;
      p.head_pitch = lerpf(p.head_pitch, 0.6f, u) + 0.2f * u * d_sin(t * 0.17f);
      p.head_yaw = 0.4f * u * d_sin(t * 0.09f);
      p.beak = 0.3f * u;
      p.blink = fminf(p.blink, 1.0f - 0.6f * u);
      p.stars = u > 0.5f;
      break;
    }
    default:
      break;
  }
  if (b.hurt > 0) p.blink = fminf(p.blink, 0.45f);   // hit: it squints
  return p;
}

// --- drawing -------------------------------------------------------------------------------------------------------------

// A glint of the sun on the metal at p (world) whose face looks along n: bright where the light, mirrored by that face,
// goes towards the camera (which looks down from the south); `extra` more all the same (the flare, basking).
void glint_at(const Game& g, Vec3 p, Vec3 n, float extra, float size, int seed) {
  Vec3 l = v3(0.35f, 0.85f, 0.4f);
  if (g.sun != SUN_NONE) {                         // the light from the sun
    const Vec3 d = dir_yaw(g.sun_yaw);
    l = v3(-d.x * 0.62f, 0.78f, -d.z * 0.62f);
  }
  l = normalize(l);
  n = normalize(n);
  const Vec3 r = n * (2.0f * dot(n, l)) - l, eye = v3(0.0f, 0.83f, 0.56f);
  float k = clampf(dot(r, eye), 0.0f, 1.0f);
  k = k * k * k * k * k * k;
  k = fmaxf(k, extra * (0.55f + 0.45f * d_sin((float)g.tick * 0.21f + 1.7f * (float)seed)));
  if (k < 0.12f) return;
  const float s = size * k;
  push(&MM.glint, xf_mul(xf_translate(p), xf_mul(xf_rot_x(-0.98f), xf_mul(xf_rot_z((float)g.tick * 0.05f + (float)seed), xf_scale(s, s, s)))));
}

void draw_bird(const Game& g, const Boss& b, const BirdPose& p, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  Vec3 c = p.at;
  if (p.shake > 0.0f) c = c + v3(p.shake * d_sin(tk * 2.3f), 0.0f, p.shake * d_sin(tk * 1.9f + 1.0f));
  const float sq = 1.0f + p.sq;
  const Xform body = xf_mul(xf_mul(at(c, p.yaw), xf_mul(xf_rot_x(p.pitch), xf_rot_z(p.roll))), xf_scale(1.0f / sqrtf(sq), sq, 1.0f / sqrtf(sq)));
  push(&MM.torso, body, flash, dim);
  // The head on its neck, turned and bent; the jaw; the eyes.
  const Xform head = xf_mul(body, xf_mul(xf_translate(NECK), xf_mul(xf_rot_y(p.head_yaw), xf_rot_x(p.head_pitch - p.pitch * 0.6f))));
  push(&MM.head, head, flash, dim);
  push(&MM.jaw, xf_mul(head, xf_mul(xf_translate(JAW_HINGE), xf_rot_x(clampf(p.beak, 0.0f, 1.0f) * 0.55f))), flash, dim);
  push(&MM.eyes[p.eyes < 0 ? 0 : (p.eyes > 2 ? 2 : p.eyes)], xf_mul(head, about(v3(0.0f, 0.17f, 0.3f), xf_scale(1.0f, clampf(p.blink, 0.1f, 1.0f), 1.0f))), 0,
       dim);
  // The wings: folded along its body (swept back, the blades closed along the arm) .. open (sideways, beating, fanned).
  const float o = clampf(p.open, 0.0f, 1.0f);
  for (int side = 0; side < 2; ++side) {
    const float s = side ? -1.0f : 1.0f;
    const float fold = lerpf(1.42f, 0.0f, o) + p.sweep, up = lerpf(0.18f, p.lift + p.beat, o);
    const Xform wing = xf_mul(body, xf_mul(xf_translate(mirror(SHOULDER, s)), xf_mul(xf_rot_y(s * fold), xf_rot_z(s * up))));
    push(&MM.arm[side], wing, flash, dim);
    for (int k = 0; k < NBLADES; ++k) {
      // A blade from its root on the arm: closed it lies along the arm (outwards), open it trails back and fans out.
      const float closed = D_HALF_PI - 0.12f - 0.02f * (float)k;
      const float fanned = 0.12f + (0.12f + 0.95f * clampf(p.fan, 0.0f, 1.0f)) * (float)k / (float)(NBLADES - 1);
      const float a = lerpf(closed, fanned, o);
      const Vec3 root = v3(BLADE_ROOT[k] * s, -0.02f - 0.004f * (float)k, -0.05f - 0.02f * (float)k);
      const float len = BLADE_LEN[k] * lerpf(0.82f, 1.0f, o);
      const Xform bl = xf_mul(wing, xf_mul(xf_translate(root), xf_mul(xf_rot_y(D_PI - s * a), xf_scale(1.0f, 1.0f, len))));
      push(&MM.blade[k & 1], bl, flash, dim);
    }
    if (dim == 0) {                                  // the sun on the wing: a glint where it mirrors the light to the camera
      const Vec3 n = xf_dir(wing, v3(0, 1, 0));
      glint_at(g, xf_point(wing, v3(1.1f * s, 0.05f, -0.35f)), n, p.glow, 3.2f, side);
    }
  }
  // The tail: five blades in a fan, turned and raised.
  const Xform tail = xf_mul(body, xf_mul(xf_translate(TAIL_ROOT), xf_mul(xf_rot_y(p.tail_yaw), xf_rot_x(p.tail_up))));
  for (int k = 0; k < NTAIL; ++k) {
    const float a = (float)(k - NTAIL / 2) * (0.07f + 0.3f * clampf(p.tail, 0.0f, 1.0f));
    push(&MM.tail, xf_mul(tail, xf_mul(xf_rot_y(D_PI + a), xf_mul(xf_translate(v3(0.0f, 0.01f * (float)k, 0.0f)), xf_scale(1.0f, 1.0f, TAIL_LEN[k])))), flash, dim);
  }
  // The legs: from the hips down to the ground under them (or tucked under the tail in the air, or reaching forward to
  // land), the knee bending backwards; the talons gripping or open. Worked out in the world: the feet on the ground do not
  // tilt with the body.
  const Xform level = at(v3(c.x, 0.0f, c.z), p.yaw);
  for (int side = 0; side < 2; ++side) {
    const float s = side ? -1.0f : 1.0f;
    const Vec3 wh = xf_point(body, mirror(HIP, s));
    Vec3 wf = xf_point(level, v3(0.24f * s, 0.02f, 0.12f));
    if (p.tuck > 0.0f) wf = wf + (xf_point(body, v3(0.2f * s, -0.62f, -0.55f)) - wf) * clampf(p.tuck, 0.0f, 1.0f);
    if (p.reach > 0.0f) wf = wf + (xf_point(body, v3(0.26f * s, -1.25f, 0.6f)) - wf) * clampf(p.reach, 0.0f, 1.0f);
    const Vec3 wk = elbow_ik(wh, &wf, THIGH, SHIN, xf_dir(level, v3(0.0f, -0.2f, -1.0f)));
    push(&MM.shank, xf_mul(hang(wh, wk), xf_scale(1.25f, length(wk - wh), 1.25f)), flash, dim);
    push(&MM.shank, xf_mul(hang(wk, wf), xf_scale(1.0f, length(wf - wk), 1.0f)), flash, dim);
    push(&MM.talons[p.grip > 0.5f ? 1 : 0], at(wf, p.yaw + 0.15f * s), flash, dim);
  }
  if (dim == 0) {                                    // the chest mirrors the sun too
    glint_at(g, xf_point(body, v3(0.12f, 0.0f, 0.85f)), xf_dir(body, v3(0.0f, 0.3f, 1.0f)), p.glow * 0.8f, 2.6f, 5);
    if (p.glow > 0.3f) glint_at(g, xf_point(head, v3(0.0f, 0.3f, 0.2f)), xf_dir(head, v3(0, 1, 0)), p.glow * 0.6f, 2.0f, 7);
  }
  if (p.stars) {                                     // dazed: the little stars round its head
    const Vec3 top = xf_point(head, v3(0.0f, 0.75f, 0.1f));
    for (int q = 0; q < 3; ++q) {
      const float a = tk * 0.16f + (float)q * (D_TWO_PI / 3.0f);
      push(&M.stars, scaled(at(top.x + 0.9f * d_cos(a), top.y + 0.12f * d_sin(a * 2.0f), top.z + 0.9f * d_sin(a), a * 1.5f), 4.2f, 4.2f, 4.2f));
    }
  }
}

// Its trail of light (the last phase): on the pools of its dive (POOL_LIGHT), a glow on each and a bright streak from each to
// the next one, as wide as the two pools together burn there and shrinking with them (pool_fade: they burn as far as they
// are drawn).
void draw_trail(const Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& a = g.mk[i];
    if (!a.alive || a.kind != MK_POOL || a.pool != POOL_LIGHT) continue;
    const float ra = a.r * pool_fade(a) * clampf((float)(a.t + 1) / 8.0f, 0.0f, 1.0f);
    if (ra < 0.05f) continue;
    const float pulse = 0.85f + 0.15f * d_sin((float)g.tick * 0.3f + (float)i);
    push(&MM.disc, scaled(at(a.pos.x, a.pos.y, a.pos.z, 0.0f), 0.6f * ra * pulse, 1.0f, 0.6f * ra * pulse));
    for (int j = i + 1; j < MAX_MARKERS; ++j) {
      const Marker& b = g.mk[j];
      if (!b.alive || b.kind != MK_POOL || b.pool != POOL_LIGHT) continue;
      const float rb = b.r * pool_fade(b) * clampf((float)(b.t + 1) / 8.0f, 0.0f, 1.0f), r = fminf(ra, rb), d = dist2d(a.pos, b.pos);
      if (d < 0.05f || d >= 2.0f * r) continue;
      const float half = 0.9f * sqrtf(r * r - 0.25f * d * d);   // (half the width both burn at, midway)
      push(&MM.streak, xf_mul(at(a.pos.x, fmaxf(a.pos.y, b.pos.y), a.pos.z, yaw_of(b.pos.x - a.pos.x, b.pos.z - a.pos.z)),
                              xf_scale(2.0f * half * pulse, 1.0f, d)));
    }
  }
}

}  // namespace

// The bird in the pose of its move; in the air its shadow on the ground, landed its shadow under it; its trail of light.
// Beaten, it falls (from the air, or where it stands), its wings collapsing, and fades.
void draw_messenger(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  draw_trail(g);
  BirdPose p = b.alive ? bird_pose(g, b) : stand_pose(g, b);
  if (!b.alive) {
    const float t = (float)b.dead_t, fall = span(t, 4.0f, 34.0f);
    p.at.y = lerpf(BODY_Y + b.fly_h * FLY_K, 0.55f, fall);
    p.open = 0.7f * (1.0f - fall);
    p.lift = 0.6f * (1.0f - fall) - 0.4f * fall;
    p.fan = 0.5f;
    p.pitch = lerpf(-0.6f, 0.5f, fall);
    p.roll = 0.5f * fall;
    p.head_pitch = lerpf(-0.8f, 0.8f, fall);
    p.beak = 1.0f - fall;
    p.blink = t < 30.0f ? 1.0f : 0.1f;
    p.shake = 0.06f * (1.0f - fall);
    p.eyes = 2;
    p.tuck = 0.0f;
  }
  draw_bird(g, b, p, flash, dim);
  if (b.fly_h > 0.3f && b.alive) push_air_shadow(g, b.pos, p.at.y, 2.4f);
  else push(shadow(g, 3), xf_mul(at(b.pos.x, 0.0f, b.pos.z, b.face), xf_scale(1.5f, 1.0f, 1.9f)));
}

void build_feather(void) {}   // built with the messenger (MM.feather)

// A feather: a blade of metal flying point first along its spoke, spinning a little on itself, the sun flashing on it.
void draw_feather(const Game& g, const Shot& s) {
  const float l = length(s.vel), yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  const Xform x = xf_mul(at(s.pos, yaw), xf_mul(xf_rot_z((float)s.life * 0.35f), xf_scale(1.0f, 1.0f, 0.95f)));
  push(&MM.feather, x);
  if (((s.life >> 2) & 3) == 0)
    push(&MM.glint, xf_mul(xf_translate(s.pos + v3(0.0f, 0.15f, 0.0f)), xf_mul(xf_rot_x(-0.98f), xf_mul(xf_rot_z((float)s.life * 0.2f), xf_scale(1.6f, 1.6f, 1.6f)))));
}

}  // namespace look

// Urano (Uranus, 0.13): the look of the methane yeti, the boss of La Rupe di Verona. Its row is in worlds/looks.cpp, its actions (YA_*)
// and the times it shares with the rules in game/sim/worlds/urano.h, its rules in game/sim/worlds/urano_yeti.cpp.
//
// A giant of shaggy fur, white with teal shadows, broad shoulders, long arms down to the ground with dark blue hands, short legs; a dark
// blue face with a heavy brow, two bright eyes, an underbite with two tusks, two curled horns the colour of the sea. It walks
// swinging its arms, on its knuckles; it beats its chest and roars; it draws its breath in, its cheeks glowing green, and blows; it
// crouches and leaps with its fists together over its head; rolled up it is a great ball of fur and snow with the horns showing;
// against a pillar it sits dazed, its tongue out, the little stars over it; beaten it falls on its face and sinks into the snow.
#include "game/view/draw_int.h"
#include "game/sim/worlds/urano.h"

namespace look {

using namespace urano;

namespace {

struct YetiMeshes {
  Mesh body;         // trunk (origin on the ground)
  Mesh head;         // pivot at the neck
  Mesh jaw;          // the lower jaw with its tusks (pivot under the cheeks)
  Mesh arm, fore;    // upper arm (pivot at the shoulder), forearm with its fist (pivot at the elbow), hanging along -Y
  Mesh leg;          // a leg (pivot at the hip)
  Mesh ball;         // rolled up (its middle at the origin, radius 1)
  Mesh puff;         // the green breath in its mouth (unlit)
};
YetiMeshes YE;

const uint32_t FUR = 0xF2F8FC, FUR2 = 0xC2E0EA, FUR3 = 0x86BCCC, SKIN = 0x2E4A7E, SKIN2 = 0x466AA6, HORN = 0x2FA39A, HORN2 = 0x7FE0D0, EYE = 0xFFE45A, EDGE = 0x18304A, TUSK = 0xFFF6DC;
const float SH_X = 1.02f, SH_Y = 2.35f, NECK_Y = 2.45f, NECK_Z = 0.42f, ARM_L = 0.85f, HIP_X = 0.45f, HIP_Y = 0.85f;

// Tufts of fur hanging along a circle of radius r round (0, y, 0), n of them, from angle a0 to a1.
void tufts(float y, float rx, float rz, int n, float a0, float a1, float len, uint32_t c) {
  for (int k = 0; k < n; ++k) {
    const float a = lerpf(a0, a1, n > 1 ? (float)k / (float)(n - 1) : 0.5f), s = d_sin(a), z = d_cos(a);
    cone(v3(rx * s, y, rz * z), v3(0.5f * s, -1.0f, 0.5f * z), 0.17f, len * (k & 1 ? 0.8f : 1.0f), c, 4);
  }
}

float prog(const Boss& b, int t) { return clampf((float)b.act_t / (float)(t > 0 ? t : 1), 0.0f, 1.0f); }

}  // namespace

void build_yeti(void) {
  begin();
  ell(0, 1.85f, 0.0f, 1.0f, 0.82f, 0.72f, FUR, 10, 6);
  ell(0, 1.15f, -0.02f, 0.72f, 0.6f, 0.58f, FUR, 8, 4);
  tufts(1.35f, 0.82f, 0.6f, 7, 0.0f, D_TWO_PI * 0.857f, 0.55f, FUR2);
  outline(0.055f, EDGE);
  tufts(0.95f, 0.68f, 0.54f, 7, 0.45f, D_TWO_PI * 0.93f, 0.44f, FUR3);
  ell(0, 1.72f, 0.42f, 0.56f, 0.5f, 0.36f, SKIN2, 8, 4);                          // the bare chest
  ell(-0.24f, 1.92f, 0.66f, 0.2f, 0.15f, 0.1f, SKIN, 6, 3);
  ell(0.24f, 1.92f, 0.66f, 0.2f, 0.15f, 0.1f, SKIN, 6, 3);
  skip_outline();
  end(&YE.body);
  begin();
  ball(0, 0.22f, 0.1f, 0.52f, FUR, 9, 5);
  for (int s = -1; s <= 1; s += 2) {                                               // the horns: three pieces that curl up
    const float f = (float)s;
    tube(v3(0.36f * f, 0.45f, 0.08f), v3(0.68f * f, 0.55f, 0.1f), 0.15f, HORN, 5);
    tube(v3(0.68f * f, 0.55f, 0.1f), v3(0.84f * f, 0.82f, 0.18f), 0.12f, HORN, 5);
    cone(v3(0.84f * f, 0.8f, 0.18f), v3(-0.25f * f, 1.0f, 0.25f), 0.115f, 0.38f, HORN2, 5);
  }
  cone(v3(0, 0.68f, 0.05f), v3(0.0f, 1.0f, -0.4f), 0.2f, 0.36f, FUR2, 5);          // the crest
  outline(0.045f, EDGE);
  tufts(0.12f, 0.5f, 0.42f, 5, 0.9f, D_TWO_PI - 0.9f, 0.4f, FUR2);
  ell(0, 0.2f, 0.42f, 0.38f, 0.34f, 0.24f, SKIN, 8, 4);                          // the face
  ell(0, 0.4f, 0.55f, 0.36f, 0.09f, 0.14f, FUR2, 9, 3);                           // the brow
  ell(-0.15f, 0.26f, 0.63f, 0.09f, 0.075f, 0.05f, EYE, 7, 4);
  ell(0.15f, 0.26f, 0.63f, 0.09f, 0.075f, 0.05f, EYE, 7, 4);
  ball(-0.14f, 0.255f, 0.675f, 0.034f, 0x101624, 5, 3);
  ball(0.14f, 0.255f, 0.675f, 0.034f, 0x101624, 5, 3);
  ell(0, 0.13f, 0.67f, 0.09f, 0.055f, 0.05f, SKIN2, 6, 3);                         // the nose
  skip_outline();
  end(&YE.head);
  begin();
  ell(0, -0.02f, 0.16f, 0.31f, 0.13f, 0.2f, SKIN2, 7, 3);
  cone(v3(-0.18f, 0.04f, 0.3f), v3(-0.1f, 1.0f, 0.15f), 0.055f, 0.22f, TUSK, 5);
  cone(v3(0.18f, 0.04f, 0.3f), v3(0.1f, 1.0f, 0.15f), 0.055f, 0.22f, TUSK, 5);
  outline(0.035f, EDGE);
  ell(0, 0.065f, 0.2f, 0.2f, 0.04f, 0.11f, 0x101624, 8, 2);
  skip_outline();
  end(&YE.jaw);
  begin();
  ell(0, -0.36f, 0, 0.3f, 0.52f, 0.3f, FUR, 7, 4);
  outline(0.045f, EDGE);
  tufts(-0.5f, 0.24f, 0.24f, 5, 0.0f, D_TWO_PI * 0.8f, 0.36f, FUR2);
  skip_outline();
  end(&YE.arm);
  begin();
  ell(0, -0.35f, 0.02f, 0.27f, 0.46f, 0.27f, FUR, 7, 4);
  ball(0, -0.92f, 0.06f, 0.29f, SKIN, 7, 4);
  outline(0.045f, EDGE);
  tufts(-0.5f, 0.22f, 0.22f, 5, 0.3f, D_TWO_PI * 0.85f, 0.3f, FUR3);
  for (int k = 0; k < 3; ++k) ell(-0.16f + 0.16f * (float)k, -1.04f, 0.26f, 0.085f, 0.12f, 0.1f, SKIN2, 4, 2);
  skip_outline();
  end(&YE.fore);
  begin();
  ell(0, -0.28f, 0, 0.3f, 0.42f, 0.32f, FUR, 7, 4);
  ell(0, -0.76f, 0.14f, 0.27f, 0.12f, 0.4f, SKIN, 7, 3);
  outline(0.045f, EDGE);
  tufts(-0.36f, 0.24f, 0.26f, 5, 0.0f, D_TWO_PI * 0.8f, 0.3f, FUR3);
  skip_outline();
  end(&YE.leg);
  begin();                                                                         // rolled up: fur, snow stuck to it, the horns
  ball(0, 0, 0, 0.92f, FUR, 11, 7);
  static const float S[14][3] = { { 1, 0.2f, 0.1f }, { -1, 0.1f, -0.2f }, { 0.2f, 1, 0.2f }, { -0.1f, -1, 0.3f }, { 0.1f, 0.3f, 1 }, { 0.2f, -0.2f, -1 }, { 0.7f, 0.7f, 0.3f }, { -0.7f, 0.6f, 0.5f },
                                  { 0.6f, -0.7f, 0.5f }, { -0.6f, -0.7f, -0.4f }, { 0.6f, 0.4f, -0.8f }, { -0.6f, 0.5f, -0.7f }, { -0.5f, -0.4f, 0.8f }, { 0.8f, -0.4f, -0.5f } };
  for (int k = 0; k < 14; ++k) {
    const Vec3 d = normalize(v3(S[k][0], S[k][1], S[k][2]));
    cone(d * 0.78f, normalize(d + v3(0.0f, -0.35f, -0.35f)), 0.24f, 0.42f, k % 3 ? FUR2 : FUR3, 4);
  }
  for (int s = -1; s <= 1; s += 2) cone(v3(0.62f * (float)s, 0.3f, 0.55f), v3(0.8f * (float)s, 0.5f, 0.6f), 0.14f, 0.46f, HORN, 6);
  outline(0.05f, EDGE);
  end(&YE.ball);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, 0x8CF0D0, 7, 4);
  unlit(false);
  end(&YE.puff);
}

void draw_yeti(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  (void)dim;
  const float tk = (float)g.tick;
  const float sq = b.sq, sy = 1.0f + sq, sxz = 1.0f - 0.45f * sq;
  // Rolled up.
  if (b.alive && b.act == YA_ROLL && b.act_t >= b.wind - 14) {
    const float in = clampf((float)(b.act_t - (b.wind - 14)) / 14.0f, 0.0f, 1.0f), r = YETI_ROLL_R * (0.8f + 0.2f * in) * 1.06f;
    push(&YE.ball, scaled(xf_mul(at(b.pos.x, b.pos.y + r * 0.95f, b.pos.z, b.act_yaw), xf_rot_x(b.phase)), r * sxz, r * sy, r * sxz), flash);
    push(&M.glow[PC_SNOW], scaled(at(b.pos.x - 1.1f * d_sin(b.act_yaw), b.pos.y + 0.5f, b.pos.z - 1.1f * d_cos(b.act_yaw), 0.0f), 5.0f, 3.0f, 5.0f));
    push(shadow(g, 3), scaled(at(b.pos.x, b.pos.y, b.pos.z, 0.0f), 0.95f, 1.0f, 0.95f));
    return;
  }
  const float run = b.act == YA_WALK ? clampf(b.amp, 0.0f, 1.0f) : 0.0f, sw = d_sin(b.phase);
  float lean = 0.16f, head = 0.0f, turn = 0.0f, jaw = 0.12f, crouch = 0.0f, sink = 0.0f, fall = 0.0f, rollz = 0.05f * sw * run;
  float ax[2] = { 0.35f * sw * run - 0.1f, -0.35f * sw * run - 0.1f }, az = 0.22f, el = -0.35f, green = 0.0f;
  float legs = 0.4f * sw * run;
  bool stars = false;
  if (!b.alive) {
    const float t = (float)b.dead_t;
    fall = smooth01(t / 34.0f) * 1.45f;
    sink = 1.7f * smooth01((t - 70.0f) / 55.0f);
    jaw = 0.5f;
    ax[0] = ax[1] = -1.2f * smooth01(t / 30.0f);
  } else {
    switch (b.act) {
      case YA_ROLL: {                                                               // about to roll: down on its knuckles, its head in
        const float u = smooth01(prog(b, b.wind - 14) * 1.6f);
        lean = 0.16f + 0.75f * u;
        head = 0.5f * u;
        crouch = 0.35f * u;
        ax[0] = ax[1] = -0.9f * u;
        rollz = 0.05f * d_sin(tk * 0.8f) * u;
        flash = flash ? flash : (((b.act_t >> 2) & 1) ? 90 : 0);
        break;
      }
      case YA_BREATH: {
        const float u = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f), out = b.act_t >= b.wind ? 1.0f - clampf((float)(b.act_t - b.wind) / 24.0f, 0.0f, 1.0f) : 0.0f;
        lean = 0.16f - 0.42f * smooth01(u * 1.4f) + 0.85f * (b.act_t >= b.wind ? 1.0f : 0.0f) * (0.4f + 0.6f * out);
        head = -0.3f * u + (b.act_t >= b.wind ? 0.35f : 0.0f);
        jaw = b.act_t >= b.wind ? 0.75f : 0.1f + 0.15f * u;
        green = b.act_t >= b.wind ? out : u;
        ax[0] = ax[1] = 0.55f * u;
        az = 0.6f;
        if (b.act_t < b.wind) flash = flash ? flash : (((b.act_t >> 2) & 1) ? 70 : 0);
        break;
      }
      case YA_STOMP: {
        const int up = b.wind - (STOMP_WIND - 22);                                   // (in the air from here on)
        const float u = clampf((float)(b.act_t - up) / (float)(b.wind - up), 0.0f, 1.0f), c = clampf((float)b.act_t / (float)up, 0.0f, 1.0f);
        if (b.act_t < up) {
          crouch = 0.45f * smooth01(c);
          lean = 0.5f * c;
          ax[0] = ax[1] = 0.6f * c;
        } else {
          lean = -0.2f + 0.9f * u;
          ax[0] = ax[1] = -2.8f + 1.4f * smooth01((u - 0.7f) / 0.3f);
          az = -0.1f;
          el = -0.2f;
          legs = 0.6f;
        }
        jaw = 0.5f;
        break;
      }
      case YA_BALLS: {
        const float u = clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
        ax[1] = -2.6f + 2.2f * (b.wind <= 20 ? smooth01(1.0f - u) : 0.0f);
        lean = 0.05f;
        turn = 0.25f;
        break;
      }
      case YA_ROAR: {
        const float beat = d_sin(tk * 0.55f);
        lean = -0.18f;
        head = -0.35f;
        jaw = 0.7f + 0.1f * d_sin(tk * 1.3f);
        ax[0] = -0.75f + 0.45f * beat;
        ax[1] = -0.75f - 0.45f * beat;
        az = -0.35f;
        el = -1.7f;
        break;
      }
      case YA_DAZED: {
        const float u = prog(b, b.wind);
        crouch = 0.55f * (u < 0.9f ? 1.0f : (1.0f - u) / 0.1f);
        lean = 0.3f + 0.05f * d_sin(tk * 0.12f);
        head = 0.35f + 0.08f * d_sin(tk * 0.16f);
        turn = 0.2f * d_sin(tk * 0.1f);
        jaw = 0.55f;
        ax[0] = ax[1] = 0.1f;
        az = 0.5f;
        legs = -1.0f * (u < 0.9f ? 1.0f : (1.0f - u) / 0.1f);
        stars = true;
        break;
      }
      case YA_REST: {
        const float u = prog(b, 26);
        crouch = 0.3f * (1.0f - u);
        lean = 0.16f + 0.3f * (1.0f - u);
        ax[0] = ax[1] = -0.5f * (1.0f - u);
        break;
      }
      default:
        head = 0.04f * d_sin(tk * 0.07f);
        break;
    }
  }
  const float y = b.pos.y + b.fly_h - sink - crouch + 0.06f * fabsf(sw) * run;
  const Xform root = scaled(xf_mul(xf_mul(at(b.pos.x, y, b.pos.z, b.face), xf_rot_x(fall)), xf_rot_z(rollz)), sxz, sy, sxz);
  const Xform top = xf_mul(root, about(v3(0, HIP_Y, 0), xf_rot_x(lean)));
  push(&YE.body, top, flash);
  const Xform hd = xf_mul(part(top, 0.0f, NECK_Y, NECK_Z, head - lean * 0.7f), xf_rot_y(turn));
  push(&YE.head, hd, flash);
  push(&YE.jaw, part(hd, 0.0f, 0.0f, 0.36f, jaw), flash);
  for (int s = 0; s < 2; ++s) {
    const float f = s ? 1.0f : -1.0f;
    const Xform a = limb(top, SH_X * f, SH_Y, 0.05f, ax[s] - lean, az * f);
    push(&YE.arm, a, flash);
    push(&YE.fore, part(a, 0.0f, -ARM_L, 0.0f, el), flash);
    push(&YE.leg, limb(root, HIP_X * f, HIP_Y + crouch * 0.4f, 0.0f, legs * (b.act == YA_DAZED || b.act == YA_STOMP ? 1.0f : f), 0.12f * f), flash);
  }
  if (green > 0.02f) {
    const Vec3 mouth = xf_point(hd, v3(0, -0.02f, 0.72f));
    const float r = 0.12f + 0.2f * green;
    push(&YE.puff, scaled(at(mouth, tk * 0.1f), r, r * 0.8f, r));
    push(&M.glow[PC_SNOW], scaled(at(mouth, 0.0f), 3.0f * green, 2.4f * green, 3.0f * green));
  }
  if (stars) push(&M.stars, scaled(at(b.pos.x, y + 3.5f, b.pos.z, tk * 0.18f), 1.6f, 1.6f, 1.6f));
  if (b.fly_h > 0.05f) push_air_shadow(g, b.pos, b.fly_h, 1.4f);
  else if (sink < 1.0f) push(shadow(g, 3), at(b.pos.x, b.pos.y, b.pos.z, 0.0f));
}

}  // namespace look

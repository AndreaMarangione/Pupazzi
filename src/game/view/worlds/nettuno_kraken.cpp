// Nettuno (Neptune, 0.14): the look of the Kraken: a great violet head in the pit, spotted, two huge golden eyes under heavy brows, a beard
// of short arms round its beak. Under the water only the top of its eyes comes up when it spits; without tentacles it rises, dizzy,
// the little stars over it; beaten it sinks into the abyss. Its tentacles are monsters (worlds/nettuno.cpp). States and numbers in
// game/sim/worlds/nettuno.h.
#include "game/view/draw_int.h"
#include "game/sim/worlds/nettuno.h"

namespace look {

namespace {
const uint32_t KR_SKIN = 0x7A3AA0, KR_SKIN2 = 0x9C58C4, KR_SPOT = 0x5A2680, KR_EYE = 0xFFD23C, KR_DARK = 0x24102E, KR_BEAK = 0xE8B04A, KR_PALE = 0xD8A8E8;
struct KrakenMeshes {
  Mesh head, lid, beard;      // the head (origin at the level of the water when it is up), an eyelid (pivot in the eye), an arm of the beard (pivot at its root, -Y)
};
KrakenMeshes KR;
}  // namespace

void build_kraken(void) {
  begin();
  ell(0, 1.75f, -0.35f, 1.5f, 1.75f, 1.45f, KR_SKIN, 13, 8);                       // the mantle, leaning back
  ell(0, 0.7f, 0.2f, 1.65f, 1.0f, 1.35f, KR_SKIN, 13, 6);
  cone(v3(-1.05f, 2.35f, -0.5f), v3(-1.0f, 0.5f, -0.3f), 0.45f, 0.95f, KR_SKIN2, 5);   // two fins at its sides
  cone(v3(1.05f, 2.35f, -0.5f), v3(1.0f, 0.5f, -0.3f), 0.45f, 0.95f, KR_SKIN2, 5);
  outline(0.07f, KR_DARK);
  static const float P[7][4] = { { -0.55f, 2.9f, 0.45f, 0.3f }, { 0.35f, 3.1f, 0.3f, 0.24f }, { 0.85f, 2.5f, 0.5f, 0.26f }, { -0.95f, 2.2f, 0.5f, 0.22f }, { 0.05f, 2.45f, 0.95f, 0.2f }, { -0.2f, 3.35f, -0.2f, 0.26f }, { 0.55f, 3.0f, -0.6f, 0.3f } };
  for (int k = 0; k < 7; ++k) ell(P[k][0], P[k][1], P[k][2], P[k][3], P[k][3] * 0.9f, P[k][3] * 0.6f, KR_SPOT, 7, 3);
  for (int s = -1; s <= 1; s += 2) {
    ell(0.78f * (float)s, 1.15f, 1.12f, 0.44f, 0.42f, 0.26f, KR_EYE, 10, 5);
    ell(0.74f * (float)s, 1.12f, 1.33f, 0.13f, 0.32f, 0.08f, KR_DARK, 7, 4);        // slit pupils
    ell(0.62f * (float)s, 1.3f, 1.37f, 0.08f, 0.08f, 0.04f, 0xFFFFFF, 5, 3);
    ell(1.2f * (float)s, 0.55f, 0.8f, 0.24f, 0.18f, 0.2f, KR_PALE, 6, 3);
  }
  cone(v3(0, 0.62f, 1.35f), v3(0, -0.75f, 1.0f), 0.3f, 0.5f, KR_BEAK, 6);            // the beak
  cone(v3(0, 0.3f, 1.3f), v3(0, 0.25f, 1.0f), 0.22f, 0.32f, 0xC08832, 5);
  skip_outline();
  end(&KR.head);
  begin();                                                                         // the brow over an eye
  ell(0, 0.3f, 0.1f, 0.5f, 0.2f, 0.3f, KR_SKIN2, 9, 4);
  outline(0.05f, KR_DARK);
  end(&KR.lid);
  begin();
  cone(v3(0, 0.1f, 0), v3(0, -1.0f, 0.12f), 0.2f, 1.15f, KR_SKIN2, 6);
  outline(0.05f, KR_DARK);
  end(&KR.beard);
}

void draw_kraken(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  using namespace nettuno;
  (void)dim;
  const float tk = (float)g.tick;
  float y = -5.2f, brow = 0.15f, pitch = 0.0f, roll = 0.0f, arms = 0.2f;
  bool stars = false;
  const float t = (float)b.act_t, w = (float)(b.wind > 0 ? b.wind : 1), u = clampf(t / w, 0.0f, 1.0f);
  const float up = 0.05f * d_sin(tk * 0.05f), sunk = -5.2f, eyes = -1.75f;
  if (!b.alive) {
    const float d = clampf((float)b.dead_t / 120.0f, 0.0f, 1.0f);
    y = -5.5f * d * d;
    roll = 0.35f * smooth01(d * 1.5f);
    pitch = -0.2f * d;
    brow = 0.5f;
    if (b.dead_t > 130) return;
  } else {
    switch (b.act) {
      case KA_RISE: y = lerpf(sunk, 0.0f, smooth01(u)); arms = 0.9f; break;
      case KA_UP: {
        y = up - 0.12f;
        roll = 0.14f * d_sin(tk * 0.06f);
        pitch = 0.12f + 0.05f * d_sin(tk * 0.09f);
        brow = 0.45f + 0.06f * d_sin(tk * 0.11f);
        stars = true;
        break;
      }
      case KA_SINK: y = lerpf(0.0f, sunk, smooth01(u)); arms = 0.8f; break;
      case KA_ROAR:
        y = up + 0.1f;
        pitch = -0.25f * d_sin(clampf(u * 1.3f, 0.0f, 1.0f) * D_PI);
        brow = -0.25f;
        arms = 0.6f + 0.4f * d_sin(tk * 0.7f);
        break;
      default: {
        // Under the water: its eyes come up while it is about to spit, and a moment after.
        const float k = b.cd < 60 ? smooth01((60.0f - (float)b.cd) / 40.0f) : smooth01(((float)b.cd - (float)INK_EVERY * 0.5f - 20.0f) / 40.0f) * (b.cd > INK_EVERY * 2 / 3 ? 1.0f : 0.0f);
        y = lerpf(sunk, eyes, b.shots > 0 ? 0.0f : k) + up;
        brow = -0.1f;
        break;
      }
    }
  }
  if (y < -4.6f) return;
  const float sq = b.sq;
  const Xform root = scaled(xf_mul(at(b.pos.x, y, b.pos.z, b.face), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))), 1.0f - 0.5f * sq, 1.0f + sq, 1.0f - 0.5f * sq);
  push(&KR.head, root, flash);
  for (int s = -1; s <= 1; s += 2)
    push(&KR.lid, xf_mul(root, xf_mul(xf_translate(v3(0.78f * (float)s, 1.2f - brow * 0.25f, 1.08f)), xf_mul(xf_rot_z(0.3f * (float)s * (brow > 0.3f ? -0.6f : 1.0f)), xf_rot_x(brow)))), flash);
  for (int k = 0; k < 7; ++k) {
    const float a = -1.35f + 0.45f * (float)k;
    push(&KR.beard, xf_mul(root, xf_mul(xf_translate(v3(1.35f * d_sin(a), 0.25f, 0.25f + 1.05f * d_cos(a))), xf_mul(xf_rot_y(a), xf_rot_x(-arms - 0.18f * d_sin(tk * 0.08f + (float)k * 1.4f))))), flash);
  }
  if (stars) push(&M.stars, scaled(at(b.pos.x, 4.2f, b.pos.z, tk * 0.12f), 2.4f, 2.0f, 2.4f));
}

}  // namespace look

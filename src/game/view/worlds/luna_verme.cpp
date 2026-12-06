// Luna (Moon, 0.7): the look of the worm of the craters, the boss of La tana del verme. Its row is in
// worlds/looks.cpp (BOSS_LOOKS), its actions (WA_*) in game/sim/worlds/luna.h.
//
// PLACEHOLDER of the contract of the Moon (docs/pianeti/luna.md, slice L2): a column of segments with
// a head that comes out of the ground; under the ground (Boss::under) only the mound of regolith that
// runs. The final worm is written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/luna.h"

namespace look {

namespace {

struct WormMeshes {
  Mesh seg, head, mound;
};
WormMeshes WV;

const int WORM_SEGS = 6;
const float WORM_SEG_DY = 0.62f;

}  // namespace

// PLACEHOLDER: pale ringed segments, a head with a dark round mouth and pale teeth; the mound.
void build_worm(void) {
  const uint32_t skin = 0xB8A8B4, band = 0x8E7C8C, mouth = 0x1E1018, tooth = 0xF2EAD8;
  begin();
  ell(0, 0, 0, 0.78f, 0.4f, 0.78f, skin, 10, 5);
  ell(0, 0.18f, 0, 0.8f, 0.08f, 0.8f, band, 10, 2);
  outline(0.035f);
  end(&WV.seg);
  begin();
  ell(0, 0.2f, 0, 0.72f, 0.62f, 0.72f, skin, 10, 6);
  outline(0.035f);
  ell(0, 0.3f, 0.5f, 0.42f, 0.38f, 0.2f, mouth, 8, 4);
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    cone(v3(0.32f * d_cos(a), 0.3f + 0.3f * d_sin(a), 0.58f), v3(-d_cos(a), -d_sin(a), 0.4f), 0.06f, 0.16f, tooth, 4);
  }
  skip_outline();
  end(&WV.head);
  begin();
  ell(0, 0.0f, 0.0f, 1.3f, 0.45f, 1.3f, 0x9E968A, 10, 4);
  for (int k = 0; k < 7; ++k) {
    const float a = 0.9f * (float)k;
    ball(1.15f * d_cos(a), 0.06f, 1.15f * d_sin(a), 0.16f, 0x7E766A, 4, 2);
  }
  outline(0.03f);
  end(&WV.mound);
}

// How far out of the ground it is (0: all under, 1: all out).
static float worm_out(const Boss& b, int dead_frames) {
  if (!b.alive) return 1.0f - clampf((float)b.dead_t / (float)(dead_frames > 1 ? dead_frames : 2), 0.0f, 1.0f);
  if (b.under) return 0.0f;
  if (b.act == luna::WA_DIVE) return 1.0f - clampf((float)b.act_t / 30.0f, 0.0f, 1.0f);
  if (b.act == luna::WA_ERUPT) return clampf((float)(b.act_t - b.wind) / 10.0f, 0.0f, 1.0f);
  return 1.0f;
}

void draw_worm(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float out = worm_out(b, 72);
  if (out <= 0.0f) {
    if (!b.alive) return;
    // Under the ground: the mound (it trembles while it is about to come out).
    const bool rising = b.act == luna::WA_RISE || (b.act == luna::WA_NONE);
    const float shake = rising ? 0.08f * d_sin((float)g.tick * 1.7f) : 0.0f;
    push(&WV.mound, scaled(at(b.pos.x + shake, 0.0f, b.pos.z, b.face), 1.0f, 1.0f + 0.1f * d_sin((float)g.tick * 0.3f), 1.0f), 0, dim);
    return;
  }
  const float sink = (1.0f - out) * (WORM_SEG_DY * (float)WORM_SEGS + 1.0f);
  const float sq = 1.0f + b.sq;
  Vec3 top = v3(b.pos.x, 0.0f, b.pos.z);
  for (int i = 0; i < WORM_SEGS; ++i) {
    const float t = (float)i / (float)(WORM_SEGS - 1);
    const Vec3 c = v3(b.pos.x + b.sway * 6.0f * t * t, (0.3f + WORM_SEG_DY * (float)i) * sq - sink, b.pos.z);
    if (c.y < -0.4f) continue;
    const float s = 1.0f - 0.08f * t;
    push(&WV.seg, scaled(at(c, b.face + 0.3f * (float)i), s, s, s), flash, dim);
    top = c;
  }
  const Vec3 h = v3(top.x, top.y + 0.55f, top.z);
  if (h.y > -0.3f) push(&WV.head, xf_mul(at(h, b.face), xf_rot_x(0.35f)), flash, dim);
  push(shadow(g, 3), xf_mul(xf_translate(v3(b.pos.x, 0.0f, b.pos.z)), xf_scale(1.1f, 1.0f, 1.1f)));
}

}  // namespace look

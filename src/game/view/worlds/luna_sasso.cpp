// Luna (Moon, 0.7): the look of the lobbed stone SK_STONE, shared by the Moon's monsters (the
// spitters, the ancient golem's boulder) and by the worm: one lumpy rock of grey-brown regolith with
// a few darker pits, turning as it flies, as big as 0.3 times Shot::r (the radius of its red circle:
// a boulder is bigger), with its shadow on the ground. Its row is in worlds/looks.cpp (SHOT_LOOKS).
// Part of the contract of the Moon (docs/pianeti/luna.md): final, common to the slices.
#include "game/view/draw_int.h"

namespace look {

namespace {

Mesh stone;                      // radius about 1 around the origin: it is scaled
const float STONE_DRAW_K = 0.3f; // drawn radius / Shot::r

}  // namespace

void build_stone(void) {
  const uint32_t rock = 0x8F8576, rock2 = 0xA39A8A, pit = 0x5C564C;
  begin();
  ell(0.0f, 0.0f, 0.0f, 1.0f, 0.86f, 0.94f, rock, 7, 4);
  ell(0.42f, 0.28f, 0.2f, 0.6f, 0.52f, 0.58f, rock2, 6, 3);
  ell(-0.38f, -0.2f, 0.3f, 0.62f, 0.5f, 0.56f, rock, 6, 3);
  ell(0.1f, -0.32f, -0.42f, 0.58f, 0.5f, 0.52f, rock2, 6, 3);
  outline(0.07f);
  ell(0.55f, 0.52f, 0.45f, 0.16f, 0.06f, 0.16f, pit, 4, 2);
  ell(-0.6f, 0.3f, -0.4f, 0.14f, 0.05f, 0.13f, pit, 4, 2);
  ell(0.2f, -0.1f, 0.9f, 0.12f, 0.12f, 0.05f, pit, 4, 2);
  skip_outline();
  end(&stone);
}

void draw_stone(const Game& g, const Shot& s) {
  const float k = STONE_DRAW_K * s.r, spin = (float)s.life * 0.13f;
  push(&stone, xf_mul(at(s.pos, s.yaw + spin), xf_mul(xf_rot_x(spin * 1.3f), xf_scale(k, k, k))));
  const float gy = ground_under(g, v3(s.pos.x, 9.0f, s.pos.z));
  const float sh = clampf(1.0f - (s.pos.y - gy) / 12.0f, 0.45f, 1.0f) * 2.2f * k;
  push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, gy + 0.01f, s.pos.z)), xf_scale(sh, 1.0f, sh)));
}

}  // namespace look

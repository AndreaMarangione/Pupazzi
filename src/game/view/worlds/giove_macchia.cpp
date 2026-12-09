// Giove (Jupiter, 0.11): the look of the Great Red Spot and of its blocks of ice (SK_ICE). Its row is in worlds/looks.cpp; the
// states it shares with the rules (Boss::shut: its eye; Boss::phase: how far it has turned; MA_*) in game/sim/worlds/giove.h.
// Its marks on the ground (the arms, the circles of the lightning and of the ice) are the common ones (game_draw.cpp).
//
// PLACEHOLDER of the contract of Jupiter (docs/pianeti/giove.md, slice G2): a disc of red and orange bands that turns, the eye in
// the middle under a lid of cloud when it is shut; it swells while it roars, it fades away beaten. The final look is written in
// this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/giove.h"

namespace look {

namespace {

struct MacchiaMeshes {
  Mesh bands;                                      // the hurricane: bands of red and orange round the middle (origin on its axis)
  Mesh eye, lid;                                   // the eye in the middle, and the lid of cloud that shuts it
  Mesh ice;                                        // a block of ice (SK_ICE: its middle at the origin, radius about 1: it is scaled)
};
MacchiaMeshes MA;

}  // namespace

// PLACEHOLDER. GRANDE MACCHIA ROSSA: rings of red, orange and cream round its eye, raised in the middle, with blobs of cloud
// along a spiral.
void build_spot(void) {
  static const uint32_t BAND[5] = { 0xB83A2A, 0xD8582E, 0xE87A3A, 0xF0A060, 0xF4D2A8 };
  begin();
  for (int k = 0; k < 5; ++k) torus(xf_translate(v3(0, 0.4f + 0.18f * (float)k, 0)), 2.4f - 0.42f * (float)k, 0.28f, 18, 4, BAND[k]);
  for (int k = 0; k < 12; ++k) {
    const float a = 0.55f * (float)k, r = 0.8f + 0.16f * (float)k;
    ell(r * d_cos(a), 0.55f, r * d_sin(a), 0.32f, 0.18f, 0.26f, BAND[k % 5], 6, 3);
  }
  outline(0.05f, 0x3A0E0A);
  end(&MA.bands);
  begin();
  ell(0, 1.4f, 0, 0.55f, 0.35f, 0.55f, 0xFFF6E8, 10, 5);
  outline(0.04f, 0x3A0E0A);
  unlit(true);
  ell(0, 1.62f, 0.12f, 0.24f, 0.18f, 0.24f, 0x1A0A0A, 8, 4);
  ball(0.08f, 1.74f, 0.22f, 0.06f, 0xFFFFFF, 4, 2);
  unlit(false);
  skip_outline();
  end(&MA.eye);
  begin();
  ell(0, 1.45f, 0, 0.62f, 0.4f, 0.62f, 0xC84A34, 10, 5);
  ell(0, 1.7f, 0, 0.4f, 0.2f, 0.4f, 0xE87A3A, 8, 3);
  outline(0.04f, 0x3A0E0A);
  end(&MA.lid);
}

// PLACEHOLDER. A block of ice: a pale blue rough cube with a white edge.
void build_ice(void) {
  begin();
  box_rot(v3(0, 0, 0), v3(0.7f, 0.6f, 0.65f), xf_rot_y(0.3f), 0xBFE4F6, 0.12f);
  box_rot(v3(0.15f, 0.25f, 0.1f), v3(0.4f, 0.35f, 0.4f), xf_rot_x(0.4f), 0xE4F6FF, 0.08f);
  outline(0.05f, 0x2A4A6A);
  end(&MA.ice);
}

// PLACEHOLDER. The Spot turns (Boss::phase), swells while it roars and while its eye is open breathes; its eye open or under
// its lid; beaten, it sinks and fades.
void draw_spot(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float t = (float)g.tick * 0.05f;
  const float swell = 1.0f + 0.12f * (b.roar > 0 ? 1.0f : 0.0f) + 0.03f * d_sin(t * 1.3f) + b.sq;
  float sink = 0.0f;
  if (!b.alive) sink = 0.03f * (float)b.dead_t;
  const Xform root = scaled(at(b.pos.x, b.pos.y - sink, b.pos.z, b.phase), swell, 1.0f, swell);
  push(&MA.bands, root, flash, dim);
  if (b.shut) push(&MA.lid, scaled(at(b.pos.x, b.pos.y - sink, b.pos.z, b.phase * 0.5f), swell, 1.0f, swell), flash, dim);
  else push(&MA.eye, scaled(at(b.pos.x, b.pos.y - sink, b.pos.z, b.face), swell, 1.0f + 0.05f * d_sin(t * 3.0f), swell), flash, dim);
}

void draw_ice(const Game& g, const Shot& s) {
  const float k = 0.3f * s.r;
  push(&MA.ice, scaled(xf_mul(at(s.pos, (float)s.life * 0.15f), xf_rot_x((float)s.life * 0.1f)), k, k, k));
}

}  // namespace look

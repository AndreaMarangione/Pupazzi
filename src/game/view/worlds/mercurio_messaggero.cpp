// Mercurio (Mercury, 0.10): the look of the winged messenger, the boss of Caloris, and of its feathers (SK_FEATHER).
// Its row is in worlds/looks.cpp (BOSS_LOOKS), its actions (MS_*) and what each field of Boss means for it in
// game/sim/worlds/mercurio.h.
//
// PLACEHOLDER of the contract of Mercury (docs/pianeti/mercurio.md, slice M2): a big bird of silver and gold with a
// winged helmet. In the air its wings beat and its shadow is on the ground (push_air_shadow); landed at the foot of a
// spire the wings are folded; the fan of feathers opens its wings wide (flashing while the spokes fill); in the dive the
// wings are swept back. The final messenger is written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/mercurio.h"

namespace look {

namespace {

struct MessengerMeshes {
  Mesh body, head, wing, feather;
};
MessengerMeshes MM;

const float BODY_Y = 1.3f;                    // the middle of the body above the ground, landed

}  // namespace

// PLACEHOLDER. The body (origin in its middle), the head with its golden winged helmet (pivot at the neck), one wing
// (hinge at the origin, along +X), a feather (SK_FEATHER, facing +Z, 1 long: it is scaled).
void build_messenger(void) {
  const uint32_t silver = 0xC8D0DC, silver2 = 0x9AA4B4, gold = 0xF2C230, beak = 0xE8A030;
  begin();
  ell(0, 0, 0, 0.62f, 0.75f, 0.55f, silver, 10, 6);
  ell(0, -0.2f, 0.2f, 0.45f, 0.5f, 0.35f, 0xE8ECF2, 8, 4);            // breast
  cone(v3(0, -0.2f, -0.45f), v3(0, -0.3f, -1.0f), 0.35f, 0.8f, silver2, 6);   // tail
  for (int s = -1; s <= 1; s += 2) {                                   // legs and talons
    tube(v3((float)s * 0.25f, -0.6f, 0.05f), v3((float)s * 0.3f, -BODY_Y + 0.08f, 0.1f), 0.07f, gold, 5);
    ell((float)s * 0.3f, -BODY_Y + 0.05f, 0.18f, 0.14f, 0.05f, 0.2f, gold, 6, 2);
  }
  outline(0.05f);
  end(&MM.body);
  begin();
  ell(0, 0.25f, 0.05f, 0.32f, 0.3f, 0.32f, silver, 9, 5);
  cone(v3(0, 0.2f, 0.33f), v3(0, -0.2f, 1.0f), 0.12f, 0.3f, beak, 6);
  ell(0, 0.45f, 0.0f, 0.34f, 0.16f, 0.34f, gold, 9, 3);               // the helmet
  for (int s = -1; s <= 1; s += 2)                                     // its little wings
    ell_rot(v3((float)s * 0.36f, 0.55f, -0.05f), v3(0.22f, 0.05f, 0.1f), xf_rot_z((float)s * 0.5f), 0xFFF2C8, 6, 2);
  outline(0.04f);
  eye(-0.15f, 0.3f, 0.26f, 0.07f, 0.04f, 0xFFF6A0);
  eye(0.15f, 0.3f, 0.26f, 0.07f, 0.04f, 0xFFF6A0);
  skip_outline();
  end(&MM.head);
  begin();
  {
    static const float W[6][2] = { { 0.0f, 0.3f }, { 1.0f, 0.5f }, { 2.2f, 0.3f }, { 2.6f, -0.2f }, { 1.6f, -0.6f }, { 0.3f, -0.5f } };
    const Vec3 a = v3(W[0][0], 0.0f, W[0][1]);
    for (int k = 1; k < 5; ++k) {
      const Vec3 b = v3(W[k][0], 0.0f, W[k][1]), c = v3(W[k + 1][0], 0.0f, W[k + 1][1]);
      const int i0 = mb_vert(&B, a), i1 = mb_vert(&B, b), i2 = mb_vert(&B, c);
      tri_from(i0, i1, i2, v3(0, -1, 0), (k & 1) ? 0xD8DEE8 : 0xB8C2D0);
      tri_from(i0, i1, i2, v3(0, 1, 0), (k & 1) ? 0xD8DEE8 : 0xB8C2D0);
    }
    for (int k = 0; k < 4; ++k) ell(0.7f + 0.5f * (float)k, 0.02f, -0.45f + 0.05f * (float)k, 0.22f, 0.03f, 0.12f, gold, 5, 2);
  }
  outline(0.03f);
  end(&MM.wing);
  begin();
  ell(0, 0, 0, 0.06f, 0.015f, 0.5f, 0xF2F4F8, 6, 2);
  tube(v3(0, 0, -0.55f), v3(0, 0, 0.5f), 0.012f, 0xC8A040, 3);
  outline(0.015f);
  end(&MM.feather);
}

// In the air its wings beat (the shadow on the ground); landed they are folded; the fan of feathers spreads them wide,
// flashing while its spokes fill; in the dive they are swept back. After its defeat it falls and fades.
void draw_messenger(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  const bool dying = !b.alive;
  const float fall = dying ? clampf((float)b.dead_t / 60.0f, 0.0f, 1.0f) : 0.0f;
  const float y = b.fly_h * (1.0f - fall) + BODY_Y - 0.6f * fall;
  const float sq = 1.0f + b.sq;
  float spread = 0.15f, beat = 0.0f, pitch = 0.0f;
  if (b.fly_h > 0.3f && !dying) {
    beat = 0.7f * d_sin(tk * (b.act == mercurio::MS_DIVE ? 0.0f : 0.35f));
    spread = 1.0f;
  }
  if (b.act == mercurio::MS_FEATHERS) {
    spread = 1.2f;
    if (b.act_t < b.wind && ((b.act_t >> 2) & 1)) flash = flash ? flash : 110;
  } else if (b.act == mercurio::MS_DIVE) {
    spread = 0.5f;
    pitch = b.act_t >= b.wind ? 0.35f : -0.15f;
    if (b.act_t < b.wind && ((b.act_t >> 2) & 1)) flash = flash ? flash : 110;
  } else if (b.act == mercurio::MS_ACCEL) {
    spread = 1.3f;
    beat = 0.5f * d_sin(tk * 0.6f);
  }
  const Xform root = xf_mul(at(b.pos.x, y, b.pos.z, b.face), xf_mul(xf_rot_x(pitch), xf_scale(1.0f / sqrtf(sq), sq, 1.0f / sqrtf(sq))));
  push(&MM.body, root, flash, dim);
  push(&MM.head, xf_mul(root, xf_mul(xf_translate(v3(0, 0.75f, 0.3f)), xf_rot_x(-0.1f + 0.05f * d_sin(tk * 0.05f)))), flash, dim);
  for (int s = -1; s <= 1; s += 2) {
    const float a = (spread >= 0.99f ? 0.0f : -1.2f * (1.0f - spread)) + beat;
    const Xform wing = xf_mul(root, xf_mul(xf_translate(v3((float)s * 0.45f, 0.35f, -0.05f)),
                                           xf_mul(xf_rot_y(s > 0 ? 0.0f : D_PI), xf_rot_z(a))));
    push(&MM.wing, wing, flash, dim);
  }
  if (b.fly_h > 0.3f) push_air_shadow(g, b.pos, y, 1.6f);
  else push(shadow(g, 3), xf_translate(v3(b.pos.x, 0.0f, b.pos.z)));
}

void build_feather(void) {}   // built with the messenger (MM.feather)

void draw_feather(const Game& g, const Shot& s) {
  const float l = length(s.vel), yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  push(&MM.feather, xf_mul(at(s.pos, yaw), xf_rot_z((float)s.life * 0.3f)));
}

}  // namespace look

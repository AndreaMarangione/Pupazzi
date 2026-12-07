// Venere (Venus, 0.9): the look of the lava dragon, the boss of Maat Mons. Its row is in worlds/looks.cpp
// (BOSS_LOOKS), its actions (DA_*) and what each field of Boss means for it in game/sim/worlds/venere.h. Its bubbles
// of lava are the monsters' SK_MAGMA (worlds/venere.cpp).
//
// PLACEHOLDER of the contract of Venus (docs/pianeti/venere.md, slice V2): a dragon of dark rock with glowing cracks.
// Under the lava only its wake of bubbles and the spines of its back; out of the lava a long neck rises from the body
// that stays in the lava (half sunk at the shore), the head turned to its target, wings folded; in the air the whole
// dragon with its wings open and its shadow on the ground. The final dragon is written in this file.
#include "game/view/draw_int.h"
#include "game/view/level_mesh.h"
#include "game/sim/worlds/venere.h"

namespace look {

namespace {

struct DragonMeshes {
  Mesh body, neck, head, jaw, wing, spines;
};
DragonMeshes DV;

const float NECK_LEN = 2.4f;                  // the neck, from the shoulders to the head
const float BODY_Y = 0.75f;                   // the middle of the body above the lava, out of it

}  // namespace

// PLACEHOLDER. A long dragon of dark basalt with orange cracks: the body (origin in its middle), the neck (along
// +Y from its base, 1 long: it is scaled), the head with horns and yellow eyes (pivot at the neck), the lower jaw,
// one wing (hinge at the origin, along +X), the spines of its back.
void build_dragon(void) {
  const uint32_t rock = 0x3A2A2A, rock2 = 0x54383A, glow = 0xFF8A2A, belly = 0x7A4A32, horn = 0xE8D8B8, eye_c = 0xFFE04A;
  begin();
  ell(0, 0, 0, 1.0f, 0.75f, 1.5f, rock, 12, 7);
  ell(0, -0.25f, 0.1f, 0.85f, 0.5f, 1.3f, belly, 10, 4);
  cone(v3(0, 0.0f, -1.3f), v3(0, -0.1f, -1.0f), 0.55f, 1.8f, rock2, 8);     // tail
  for (int s = -1; s <= 1; s += 2) ell((float)s * 0.85f, -0.45f, 0.6f, 0.28f, 0.35f, 0.3f, rock2, 7, 4);   // fore legs
  outline(0.06f);
  unlit(true);
  for (int k = 0; k < 4; ++k)
    box_rot(v3(0.3f * (float)((k & 1) * 2 - 1), 0.6f, 0.6f - 0.5f * (float)k), v3(0.3f, 0.02f, 0.04f), xf_rot_y(0.6f * (float)((k & 1) * 2 - 1)), glow);
  unlit(false);
  skip_outline();
  end(&DV.body);
  begin();
  cyl(v3(0, 0, 0), v3(0, 1, 0), 0.42f, 0.3f, 1.0f, rock, 8);
  outline(0.05f);
  end(&DV.neck);
  begin();
  ell(0, 0.1f, 0.3f, 0.42f, 0.32f, 0.55f, rock, 10, 5);
  ell(0, 0.02f, 0.75f, 0.3f, 0.18f, 0.3f, rock2, 8, 4);                      // snout
  for (int s = -1; s <= 1; s += 2) cone(v3((float)s * 0.25f, 0.35f, 0.05f), v3((float)s * 0.4f, 0.6f, -1.0f), 0.1f, 0.6f, horn, 5);
  outline(0.05f);
  unlit(true);
  ell(-0.24f, 0.25f, 0.62f, 0.09f, 0.06f, 0.05f, eye_c, 6, 3);
  ell(0.24f, 0.25f, 0.62f, 0.09f, 0.06f, 0.05f, eye_c, 6, 3);
  ell(-0.1f, 0.08f, 1.03f, 0.05f, 0.03f, 0.02f, glow, 4, 2);               // nostrils
  ell(0.1f, 0.08f, 1.03f, 0.05f, 0.03f, 0.02f, glow, 4, 2);
  unlit(false);
  skip_outline();
  end(&DV.head);
  begin();
  ell(0, -0.12f, 0.55f, 0.26f, 0.08f, 0.42f, belly, 8, 3);
  outline(0.04f);
  unlit(true);
  ell(0, -0.06f, 0.6f, 0.18f, 0.03f, 0.3f, glow, 6, 2);                    // the fire in its mouth
  unlit(false);
  skip_outline();
  end(&DV.jaw);
  begin();
  {
    static const float W[5][2] = { { 0.0f, 0.0f }, { 1.2f, 0.6f }, { 2.4f, 0.2f }, { 1.9f, -0.7f }, { 0.6f, -0.9f } };
    const Vec3 a = v3(W[0][0], 0.0f, W[0][1]);
    for (int k = 1; k < 4; ++k) {
      const Vec3 b = v3(W[k][0], 0.0f, W[k][1]), c = v3(W[k + 1][0], 0.0f, W[k + 1][1]);
      const int i0 = mb_vert(&B, a), i1 = mb_vert(&B, b), i2 = mb_vert(&B, c);
      tri_from(i0, i1, i2, v3(0, -1, 0), (k & 1) ? 0x6A3A34 : 0x5A2E2A);
      tri_from(i0, i1, i2, v3(0, 1, 0), (k & 1) ? 0x6A3A34 : 0x5A2E2A);
    }
    tube(v3(0, 0, 0), v3(1.2f, 0.05f, 0.6f), 0.06f, rock, 4);
    tube(v3(1.2f, 0.05f, 0.6f), v3(2.4f, 0.0f, 0.2f), 0.05f, rock, 4);
  }
  outline(0.03f);
  end(&DV.wing);
  begin();
  for (int k = 0; k < 6; ++k) cone(v3(0, 0.0f, 1.0f - 0.45f * (float)k), v3(0, 1.0f, -0.35f), 0.16f, 0.5f - 0.04f * (float)k, 0x2A1E1E, 4);
  outline(0.04f);
  end(&DV.spines);
}

// Under the lava: the wake and the spines; out of it: the body in the lava (or on the ground where it swooped down),
// the neck up and the head turned to its target (the breath: the head low and the jaw open; the roar: up); in the air
// the whole dragon with the wings beating. Sinking in the lava after the defeat.
void draw_dragon(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  const bool dying = !b.alive;
  const float sink = dying ? clampf((float)b.dead_t / 100.0f, 0.0f, 1.0f) : 0.0f;
  if (b.alive && b.under && b.fly_h < BOSS_ALOFT) {          // under the lava
    push_lava_wake(g, b.pos, d_sin(b.face) * 3.0f, d_cos(b.face) * 3.0f, 1.3f, 7);
    const float rise = b.act == venere::DA_EMERGE && b.wind > 0 ? clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f) : 0.0f;
    push(&DV.spines, at(b.pos.x, HOT_SURFACE_Y - 0.25f + 0.4f * rise, b.pos.z, b.face), flash, dim);
    return;
  }
  const float fly = b.fly_h;
  const bool aloft = fly > 0.05f;
  const bool lava = !aloft && level_type_at(&g.L, b.pos.x, b.pos.z) == C_LAVA;
  float body_y = aloft ? fly + BODY_Y : (lava ? HOT_SURFACE_Y + 0.15f : BODY_Y);
  if (b.act == venere::DA_DIVE && b.wind > 0 && !aloft) body_y -= 1.2f * clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f);
  body_y -= 2.0f * sink;
  const float sq = 1.0f + b.sq;
  const Xform root = xf_mul(at(b.pos.x, body_y, b.pos.z, b.face), xf_scale(1.0f / sqrtf(sq), sq, 1.0f / sqrtf(sq)));
  push(&DV.body, root, flash, dim);
  push(&DV.spines, xf_mul(root, xf_translate(v3(0, 0.6f, 0))), flash, dim);
  // The neck: up and forwards; the head at its end.
  float lean = 0.35f, head_pitch = 0.15f, jaw = 0.0f;
  if (b.act == venere::DA_BREATH) {
    const bool flame = b.act_t >= b.wind;
    lean = flame ? 0.9f : 0.2f;
    head_pitch = flame ? 0.35f : -0.25f;
    jaw = flame ? 0.6f : 0.2f;
    if (!flame && ((b.act_t >> 2) & 1)) flash = flash ? flash : 110;
  } else if (b.act == venere::DA_ROAR) {
    lean = 0.05f;
    head_pitch = -0.6f;
    jaw = 0.7f;
  } else if (b.act == venere::DA_BUBBLES) {
    lean = 0.15f;
    head_pitch = -0.4f;
    jaw = 0.35f + 0.25f * d_sin(tk * 0.4f);
  }
  const Xform neck_base = xf_mul(root, xf_mul(xf_translate(v3(0, 0.4f, 1.1f)), xf_rot_x(lean)));
  push(&DV.neck, xf_mul(neck_base, xf_scale(1.0f, NECK_LEN, 1.0f)), flash, dim);
  const Xform head = xf_mul(neck_base, xf_mul(xf_translate(v3(0, NECK_LEN, 0)), xf_rot_x(head_pitch - lean + 0.1f * d_sin(tk * 0.05f))));
  push(&DV.head, head, flash, dim);
  push(&DV.jaw, xf_mul(head, about(v3(0, -0.05f, 0.2f), xf_rot_x(jaw))), flash, dim);
  // The wings: folded on the ground, beating in the air.
  const float beat = aloft ? 0.5f * d_sin(tk * 0.25f) : 0.0f, open = aloft ? 0.0f : 1.2f;
  for (int s = -1; s <= 1; s += 2) {
    const Xform w = xf_mul(root, xf_mul(xf_translate(v3((float)s * 0.7f, 0.55f, 0.2f)), xf_mul(xf_rot_y(s > 0 ? 0.0f : D_PI), xf_rot_z(beat + open))));
    push(&DV.wing, w, flash, dim);
  }
  if (aloft) push_air_shadow(g, b.pos, fly, 1.6f);
  else if (!lava) push(shadow(g, 3), xf_mul(xf_translate(v3(b.pos.x, 0.0f, b.pos.z)), xf_scale(1.2f, 1.0f, 1.6f)));
  if (lava) push_lava_wake(g, b.pos, 0.0f, 0.0f, 1.0f, 3);
}

}  // namespace look

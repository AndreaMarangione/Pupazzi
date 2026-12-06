// Marte (Mars, 0.8): the look of Phobos and Deimos, the boss of La Caldera del Monte Olimpo, and of their
// shots (the meteorite SK_METEOR, the splinter SK_SPLINTER). Their rows are in worlds/looks.cpp
// (BOSS_LOOKS, SHOT_LOOKS), their actions (FD_*) and what each field of Boss means for them in
// game/sim/worlds/marte.h.
//
// PLACEHOLDER of the contract of Mars (docs/pianeti/marte.md, slice M2): two lumpy moons with a face,
// Phobos big and dark, Deimos small and light. The one that is down (Boss::form) is drawn on the ground,
// rolling along its lane, or in the arc of its jump; the other one up at Boss::sky; in a change the one
// going up and the one coming down are in the air. The final moons are written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/marte.h"

namespace look {

namespace {

struct MoonMeshes {
  Mesh moon[2];                 // FORM_FOBOS, FORM_DEIMOS: the centre of the body at the origin
  Mesh meteor, splinter;
};
MoonMeshes MV;

const float MOON_R[2] = { 1.55f, 0.95f };   // drawn radius of each (about boss_r of the rules)
const float JUMP_H = 5.0f;                  // height of the arc of a jump (m)
const float METEOR_DRAW_K = 0.45f;          // drawn radius of a meteorite / Shot::r

// A lumpy moon of radius r: the body, lumps, craters, a face (angry eyes and brows, the mouth).
void moon_mesh(Mesh* dst, float r, uint32_t rock, uint32_t rock2, uint32_t pit, int lumps) {
  begin();
  ell(0, 0, 0, r, r * 0.93f, r * 1.06f, rock, 10, 6);
  for (int k = 0; k < lumps; ++k) {
    const float a = 2.1f * (float)k + 0.4f, e = 0.5f * d_sin(1.7f * (float)k);
    ell(r * 0.55f * d_cos(a), r * 0.55f * e, r * 0.55f * d_sin(a) - 0.1f * r, r * 0.6f, r * 0.5f, r * 0.55f, (k & 1) ? rock2 : rock, 7, 4);
  }
  outline(0.05f);
  for (int k = 0; k < 5; ++k) {                       // craters, on the top half and the back
    const float a = 1.3f * (float)k + 2.0f, e = 0.35f + 0.25f * d_sin(2.3f * (float)k);
    const Vec3 n = normalize(v3(d_cos(a), e, d_sin(a) - 0.4f));
    ell_rot(n * (r * 0.98f), v3(r * 0.22f, r * 0.05f, r * 0.22f), xf_align_y(n), pit, 6, 2);
  }
  eye(-0.3f * r, 0.22f * r, 0.9f * r, 0.2f * r, 0.09f * r);
  eye(0.3f * r, 0.22f * r, 0.9f * r, 0.2f * r, 0.09f * r);
  box_rot(v3(-0.3f * r, 0.46f * r, 0.88f * r), v3(0.2f * r, 0.04f * r, 0.05f * r), xf_rot_z(-0.35f), 0x2A1E1A);   // angry brows
  box_rot(v3(0.3f * r, 0.46f * r, 0.88f * r), v3(0.2f * r, 0.04f * r, 0.05f * r), xf_rot_z(0.35f), 0x2A1E1A);
  ell(0, -0.3f * r, 0.95f * r, 0.32f * r, 0.08f * r, 0.08f * r, 0x2A1E1A, 8, 2);   // the mouth
  skip_outline();
  end(dst);
}

// Where the moon `form` is drawn now: its centre and whether it is on the ground (rolling, resting).
Vec3 moon_at(const Boss& b, int form, bool* ground) {
  const float r = MOON_R[form];
  const Vec3 down = v3(b.pos.x, r * 0.95f, b.pos.z);
  *ground = false;
  if (b.act == marte::FD_JUMP && form == b.form) {   // crouched for a third of the move, then in the air from check to aim
    const float u = b.wind > 0 ? clampf(((float)b.act_t / (float)b.wind - 1.0f / 3.0f) * 1.5f, 0.0f, 1.0f) : 1.0f;
    if (u <= 0.0f) {
      *ground = true;
      return down;
    }
    const Vec3 p = b.check + (b.aim - b.check) * u;
    return v3(p.x, r * 0.95f + JUMP_H * 4.0f * u * (1.0f - u), p.z);
  }
  if (b.act == marte::FD_SWITCH) {                   // the first half: this one up into the sky; the second: the other down
    const float u = b.wind > 0 ? clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f) : 1.0f;
    const bool going_up = u < 0.5f;
    if (form == b.form) {
      const Vec3 from = going_up ? v3(b.check.x, r * 0.95f, b.check.z) : b.sky, to = going_up ? b.sky : v3(b.aim.x, r * 0.95f, b.aim.z);
      const float f = going_up ? smooth01(u * 2.0f) : smooth01(u * 2.0f - 1.0f);
      return from + (to - from) * f;
    }
    return b.sky;
  }
  if (form != b.form) return b.sky;
  *ground = true;
  return down;
}

}  // namespace

// PLACEHOLDER: Phobos dark grey-brown with deep craters, Deimos smaller, smooth and light.
void build_moons(void) {
  moon_mesh(&MV.moon[marte::FORM_FOBOS], MOON_R[marte::FORM_FOBOS], 0x7E6E62, 0x6A5C52, 0x4A3E38, 3);
  moon_mesh(&MV.moon[marte::FORM_DEIMOS], MOON_R[marte::FORM_DEIMOS], 0xB8A690, 0xA8967E, 0x8A7864, 2);
}

void draw_moons(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  const float out = b.alive ? 1.0f : 1.0f - clampf((float)b.dead_t / 100.0f, 0.0f, 1.0f);   // they crumble into the dust
  for (int form = 0; form < 2; ++form) {
    bool ground;
    const Vec3 c = moon_at(b, form, &ground);
    const float r = MOON_R[form], sq = ground ? 1.0f + b.sq : 1.0f, s = out;
    Xform xf;
    if (ground) {                                   // facing its target, rolling along the lane
      const float wide = s / sqrtf(sq), roll = b.act == marte::FD_ROLL ? b.phase : 0.0f;
      xf = xf_mul(at(c.x, c.y * sq * s, c.z, b.face), xf_mul(xf_rot_x(roll), xf_scale(wide, s * sq, wide)));
    } else {                                        // in the air or in the sky: turning slowly
      const float turn = b.face + 0.004f * tk * (float)(form + 1), tip = 0.2f * d_sin(tk * 0.01f + (float)form);
      xf = xf_mul(at(c, turn), xf_mul(xf_rot_x(tip), xf_scale(s, s, s)));
    }
    push(&MV.moon[form], xf, form == b.form ? flash : 0, dim);
    if (ground || c.y < 6.0f) push(shadow(g, 3), xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(r * 0.75f * s, 1.0f, r * 0.75f * s)));
  }
}

// --- shots -------------------------------------------------------------------------------------

// PLACEHOLDER: the meteorite, a lumpy dark red rock with glowing cracks, and the splinter, a sharp pale
// shard of Deimos.
void build_meteor(void) {
  begin();
  ell(0, 0, 0, 1.0f, 0.86f, 0.94f, 0x6A2E22, 7, 4);
  ell(0.4f, 0.26f, 0.2f, 0.6f, 0.5f, 0.56f, 0x86402A, 6, 3);
  ell(-0.36f, -0.2f, 0.3f, 0.6f, 0.5f, 0.54f, 0x6A2E22, 6, 3);
  outline(0.07f);
  unlit(true);
  ell(0.5f, 0.55f, 0.42f, 0.2f, 0.06f, 0.18f, 0xFFB03A, 4, 2);
  ell(-0.55f, 0.32f, -0.4f, 0.18f, 0.05f, 0.16f, 0xFF7A2A, 4, 2);
  ell(0.15f, -0.1f, 0.92f, 0.14f, 0.14f, 0.05f, 0xFFB03A, 4, 2);
  unlit(false);
  skip_outline();
  end(&MV.meteor);
  begin();
  cone(v3(0, 0, 0), v3(0, 0, 1), 0.1f, 0.42f, 0xE8E0D4, 4);
  cone(v3(0, 0, 0), v3(0, 0, -1), 0.1f, 0.16f, 0xB8AEA0, 4);
  outline(0.025f);
  end(&MV.splinter);
}

void draw_meteor(const Game& g, const Shot& s) {
  const float k = METEOR_DRAW_K * s.r, spin = (float)s.life * 0.15f;
  push(&MV.meteor, xf_mul(at(s.pos, s.yaw + spin), xf_mul(xf_rot_x(spin * 1.2f), xf_scale(k, k, k))));
  const float l = length(s.vel);
  if (l > 0.1f) {                                     // the fiery trail behind it
    const Vec3 back = s.vel * (-1.0f / l);
    for (int t = 1; t <= 2; ++t) {
      const float f = 1.6f - 0.4f * (float)t;
      const float gs = f * k * 2.0f;
      push(&M.glow[t == 1 ? PC_FIRE : PC_GOLD], scaled(at(s.pos + back * (0.45f * (float)t * k), 0.0f), gs, gs, gs));
    }
  }
  const float gy = ground_under(g, v3(s.pos.x, 9.0f, s.pos.z));
  const float sh = clampf(1.0f - (s.pos.y - gy) / 12.0f, 0.45f, 1.0f) * 2.2f * k;
  push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, gy + 0.01f, s.pos.z)), xf_scale(sh, 1.0f, sh)));
}

void draw_splinter(const Game& g, const Shot& s) {
  push(&MV.splinter, xf_mul(at(s.pos, s.yaw), xf_rot_z((float)s.life * 0.3f)));
}

}  // namespace look

// Urano (Uranus, 0.13): the look of its creatures. The meshes and the poses of the four monsters (frost wolf, snowballing penguin, frost
// bat, methane walrus) and of their three mini-bosses (the leader of the pack, the penguin king, the great walrus), the snowballs
// (SK_SNOWBALL, SK_BIGBALL). The rows that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states shared
// with the rules in game/sim/worlds/urano.h.
//
// On the pale blue-green ice of Uranus everything that moves is dark or warm: the wolf slate blue, white muzzle and chest, a bushy
// tail, eyes of amber; the penguin nearly black with a white belly, orange beak and feet and a red bobble hat; the bat violet with
// pink ears and wings; the walrus chestnut with a pale snout, whiskers and long ivory tusks. The leader of the pack has a great
// white mane and a torn ear, the penguin king a golden scarf, the great walrus tusks bound in gold. Every move is shown before it
// lands: the wolf crouches, the penguin lifts a snowball over its head, the bat hangs still with open wings, the walrus rears up
// or drops on its belly; they flash meanwhile.
#include "game/view/draw_int.h"
#include "game/sim/worlds/urano.h"

namespace look {

namespace {

const uint32_t WO_FUR = 0x40557E, WO_FUR2 = 0x5E77A6, WO_WHITE = 0xE8F0F8, WO_DARK = 0x1C2438, WO_EYE = 0xFFC23C, WO_MANE = 0xF4F8FC;
const uint32_t PE_BLACK = 0x26304A, PE_WHITE = 0xF6F8FA, PE_BEAK = 0xFF9A2E, PE_HAT = 0xD8404E, PE_HAT2 = 0xFFF2E0, PE_GOLD = 0xFFC93C;
const uint32_t BA_BODY = 0x6A4AA8, BA_WING = 0xC07AD8, BA_EAR = 0xF0A0D0, BA_EYE = 0xFFF07A;
const uint32_t WA_HIDE = 0x8A5A48, WA_HIDE2 = 0xA87460, WA_SNOUT = 0xE2BFA4, WA_TUSK = 0xFFF6DC, WA_DARK = 0x3A2420, WA_GOLD = 0xFFC93C;
const uint32_t SNOW = 0xF6FBFF, SNOW2 = 0xCDE6F4;

struct UranoMeshes {
  Mesh wo_body, wo_head, wo_leg, wo_tail;        // wolf: trunk (origin on the ground), head (pivot at the neck), a leg (pivot at the
                                                 // hip), the tail (pivot at its root, along -Z)
  Mesh wo_mane;                                  // the leader's mane (with the trunk)
  Mesh pe_body, pe_wing, pe_foot, pe_scarf;      // penguin: body with its head, a wing (pivot at the shoulder), a foot, the king's scarf
  Mesh ba_body, ba_wing;                         // bat: body (origin in its middle), the left wing (pivot at the body, along -X)
  Mesh wa_body, wa_head, wa_flip, wa_tail;       // walrus: trunk, head (pivot at the neck), a front flipper (pivot at the shoulder), the tail
  Mesh wa_gold;                                  // the great walrus's gold on its tusks (with the head)
  Mesh ball;                                     // a snowball (radius 1)
  Mesh big;                                      // the giant one (radius 1): stones and twigs in it
};
UranoMeshes UR;

float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

const float WO_HIP_Y = 0.42f, WO_NECK_Y = 0.72f, WO_NECK_Z = 0.36f;
const float PE_SH_X = 0.27f, PE_SH_Y = 0.72f;
const float WA_NECK_Y = 0.82f, WA_NECK_Z = 0.5f, WA_SH_X = 0.52f;

void ground_shadow(const Game& g, const Monster& m, float es) {
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

}  // namespace

// --- meshes --------------------------------------------------------------------------------------------------------------------

void build_wolf(void) {
  begin();
  ell(0, 0.6f, 0.12f, 0.2f, 0.22f, 0.3f, WO_FUR, 8, 5);                            // chest and rump
  ell(0, 0.58f, -0.24f, 0.17f, 0.18f, 0.24f, WO_FUR, 8, 4);
  cone(v3(-0.08f, 0.76f, 0.1f), v3(-0.3f, 0.8f, -0.7f), 0.1f, 0.24f, WO_FUR2, 4);   // the tufts on its back
  cone(v3(0.08f, 0.76f, 0.02f), v3(0.3f, 0.8f, -0.7f), 0.1f, 0.24f, WO_FUR2, 4);
  outline(0.026f, WO_DARK);
  ell(0, 0.52f, 0.28f, 0.14f, 0.15f, 0.15f, WO_WHITE, 7, 3);                       // the white chest
  skip_outline();
  end(&UR.wo_body);
  begin();                                                                         // the head, looking along +Z
  ell(0, 0.12f, 0.08f, 0.17f, 0.16f, 0.18f, WO_FUR, 8, 5);
  cone(v3(-0.1f, 0.22f, 0.03f), v3(-0.25f, 1.0f, -0.1f), 0.07f, 0.2f, WO_FUR, 4);
  cone(v3(0.1f, 0.22f, 0.03f), v3(0.25f, 1.0f, -0.1f), 0.07f, 0.2f, WO_FUR, 4);
  cone(v3(0, 0.07f, 0.2f), v3(0, -0.12f, 1.0f), 0.1f, 0.26f, WO_WHITE, 6);          // the muzzle
  outline(0.024f, WO_DARK);
  ball(0, 0.05f, 0.43f, 0.036f, WO_DARK, 5, 3);
  ell(-0.12f, 0.05f, 0.14f, 0.07f, 0.07f, 0.09f, WO_WHITE, 6, 3);
  ell(0.12f, 0.05f, 0.14f, 0.07f, 0.07f, 0.09f, WO_WHITE, 6, 3);
  ell(-0.075f, 0.165f, 0.225f, 0.036f, 0.026f, 0.02f, WO_EYE, 5, 3);
  ell(0.075f, 0.165f, 0.225f, 0.036f, 0.026f, 0.02f, WO_EYE, 5, 3);
  skip_outline();
  end(&UR.wo_head);
  begin();
  tube(v3(0, 0.02f, 0), v3(0, -0.34f, 0.0f), 0.055f, WO_FUR, 5);
  ell(0, -0.38f, 0.03f, 0.065f, 0.045f, 0.09f, WO_WHITE, 5, 3);
  outline(0.02f, WO_DARK);
  end(&UR.wo_leg);
  begin();
  ell(0, 0, -0.2f, 0.085f, 0.085f, 0.22f, WO_FUR2, 6, 4);
  cone(v3(0, 0, -0.34f), v3(0, 0.05f, -1.0f), 0.07f, 0.16f, WO_WHITE, 5);
  outline(0.022f, WO_DARK);
  end(&UR.wo_tail);
}

void build_wolf_elite(void) {
  begin();
  for (int k = 0; k < 9; ++k) {                                                     // the mane: a crown of white tufts round its neck
    const float a = D_TWO_PI * (float)k / 9.0f;
    const Vec3 d = v3(d_sin(a), d_cos(a), -0.45f);
    cone(v3(0, 0.68f, 0.3f) + v3(d_sin(a) * 0.12f, d_cos(a) * 0.12f, 0), d, 0.11f, 0.26f, WO_MANE, 4);
  }
  outline(0.022f, WO_DARK);
  end(&UR.wo_mane);
}

void build_penguin(void) {
  begin();
  ell(0, 0.48f, 0, 0.28f, 0.4f, 0.25f, PE_BLACK, 9, 6);
  ball(0, 0.92f, 0.02f, 0.21f, PE_BLACK, 9, 5);
  cone(v3(0, 1.06f, -0.01f), v3(0.1f, 1.0f, -0.12f), 0.19f, 0.26f, PE_HAT, 7);      // the bobble hat
  outline(0.028f, 0x141A2A);
  ell(0, 0.44f, 0.09f, 0.21f, 0.32f, 0.19f, PE_WHITE, 8, 5);                       // the white belly and face
  ell(-0.075f, 0.93f, 0.13f, 0.09f, 0.1f, 0.1f, PE_WHITE, 7, 3);
  ell(0.075f, 0.93f, 0.13f, 0.09f, 0.1f, 0.1f, PE_WHITE, 7, 3);
  eye(-0.075f, 0.95f, 0.225f, 0.04f, 0.026f);
  eye(0.075f, 0.95f, 0.225f, 0.04f, 0.026f);
  cone(v3(0, 0.875f, 0.2f), v3(0, -0.12f, 1.0f), 0.055f, 0.16f, PE_BEAK, 5);
  torus(xf_translate(v3(0, 1.07f, -0.01f)), 0.19f, 0.045f, 10, 4, PE_HAT2);
  ball(0.03f, 1.33f, -0.04f, 0.065f, PE_HAT2, 6, 4);
  skip_outline();
  end(&UR.pe_body);
  begin();
  ell(0, -0.19f, 0, 0.055f, 0.22f, 0.1f, PE_BLACK, 6, 4);
  outline(0.022f, 0x141A2A);
  end(&UR.pe_wing);
  begin();
  ell(0, 0.03f, 0.06f, 0.09f, 0.035f, 0.13f, PE_BEAK, 6, 2);
  outline(0.018f, 0x141A2A);
  end(&UR.pe_foot);
}

void build_penguin_elite(void) {
  begin();
  torus(xf_translate(v3(0, 0.77f, 0.02f)), 0.21f, 0.06f, 12, 4, PE_GOLD);
  bbox(0.06f, 0.42f, 0.24f, 0.18f, 0.76f, 0.29f, 0.02f, PE_GOLD);
  outline(0.02f, 0x141A2A);
  end(&UR.pe_scarf);
}

void build_bat(void) {
  begin();
  ball(0, 0, 0, 0.155f, BA_BODY, 8, 5);
  cone(v3(-0.08f, 0.1f, 0), v3(-0.35f, 1.0f, 0.1f), 0.065f, 0.19f, BA_BODY, 4);
  cone(v3(0.08f, 0.1f, 0), v3(0.35f, 1.0f, 0.1f), 0.065f, 0.19f, BA_BODY, 4);
  outline(0.02f, 0x24163E);
  cone(v3(-0.085f, 0.11f, 0.02f), v3(-0.35f, 1.0f, 0.25f), 0.036f, 0.13f, BA_EAR, 3);
  cone(v3(0.085f, 0.11f, 0.02f), v3(0.35f, 1.0f, 0.25f), 0.036f, 0.13f, BA_EAR, 3);
  ell(-0.06f, 0.03f, 0.135f, 0.036f, 0.045f, 0.022f, BA_EYE, 5, 3);
  ell(0.06f, 0.03f, 0.135f, 0.036f, 0.045f, 0.022f, BA_EYE, 5, 3);
  cone(v3(-0.03f, -0.05f, 0.14f), v3(0, -1, 0.1f), 0.014f, 0.06f, 0xFFFFFF, 3);
  cone(v3(0.03f, -0.05f, 0.14f), v3(0, -1, 0.1f), 0.014f, 0.06f, 0xFFFFFF, 3);
  skip_outline();
  end(&UR.ba_body);
  begin();                                                                         // a wing: a thin fan of three bones
  static const float W[4][2] = { { -0.2f, 0.16f }, { -0.5f, 0.12f }, { -0.46f, -0.08f }, { -0.26f, -0.12f } };
  for (int k = 0; k < 3; ++k) {
    const Vec3 a = v3(-0.08f, 0.02f, 0), b = v3(W[k][0], 0.0f, W[k][1]), c = v3(W[k + 1][0], 0.0f, W[k + 1][1]), d = (b + c) * 0.5f;
    flat_quad(a, b, d, c, BA_WING);
  }
  tube(v3(-0.08f, 0.02f, 0), v3(-0.5f, 0.01f, 0.12f), 0.017f, BA_BODY, 3);
  tube(v3(-0.08f, 0.02f, 0), v3(-0.46f, 0.01f, -0.08f), 0.013f, BA_BODY, 3);
  end(&UR.ba_wing);
}

void build_walrus(void) {
  begin();
  ell(0, 0.55f, 0.08f, 0.52f, 0.5f, 0.6f, WA_HIDE, 10, 6);
  ell(0, 0.36f, -0.5f, 0.38f, 0.32f, 0.5f, WA_HIDE, 9, 5);
  outline(0.036f, WA_DARK);
  for (int k = 0; k < 3; ++k) torus(xf_mul(xf_translate(v3(0, 0.52f - 0.05f * (float)k, 0.1f - 0.28f * (float)k)), xf_rot_x(D_HALF_PI)), 0.5f - 0.05f * (float)k, 0.022f, 12, 3, WA_HIDE2);
  skip_outline();
  end(&UR.wa_body);
  begin();
  ball(0, 0.14f, 0.1f, 0.33f, WA_HIDE, 10, 6);
  ell(-0.13f, 0.0f, 0.36f, 0.17f, 0.14f, 0.14f, WA_SNOUT, 8, 4);                   // the two cheeks of the snout
  ell(0.13f, 0.0f, 0.36f, 0.17f, 0.14f, 0.14f, WA_SNOUT, 8, 4);
  cone(v3(-0.13f, -0.08f, 0.4f), v3(-0.08f, -1.0f, 0.12f), 0.055f, 0.5f, WA_TUSK, 6);
  cone(v3(0.13f, -0.08f, 0.4f), v3(0.08f, -1.0f, 0.12f), 0.055f, 0.5f, WA_TUSK, 6);
  outline(0.034f, WA_DARK);
  ell(0, 0.12f, 0.45f, 0.07f, 0.05f, 0.04f, WA_DARK, 6, 3);
  eye(-0.14f, 0.24f, 0.36f, 0.055f, 0.034f);
  eye(0.14f, 0.24f, 0.36f, 0.055f, 0.034f);
  tube(v3(-0.24f, 0.36f, 0.32f), v3(-0.07f, 0.33f, 0.4f), 0.03f, WA_DARK, 4);
  tube(v3(0.24f, 0.36f, 0.32f), v3(0.07f, 0.33f, 0.4f), 0.03f, WA_DARK, 4);
  for (int s = -1; s <= 1; s += 2)                                                  // the whiskers
    for (int k = 0; k < 3; ++k) tube(v3(0.2f * (float)s, 0.02f - 0.05f * (float)k, 0.45f), v3(0.4f * (float)s, 0.05f - 0.09f * (float)k, 0.5f), 0.011f, 0xFFFFFF, 3);
  skip_outline();
  end(&UR.wa_head);
  begin();
  ell(0.0f, -0.3f, 0.1f, 0.1f, 0.3f, 0.17f, WA_HIDE2, 7, 4);
  outline(0.03f, WA_DARK);
  end(&UR.wa_flip);
  begin();
  ell(-0.17f, 0.12f, -0.2f, 0.15f, 0.06f, 0.24f, WA_HIDE2, 6, 3);
  ell(0.17f, 0.12f, -0.2f, 0.15f, 0.06f, 0.24f, WA_HIDE2, 6, 3);
  outline(0.028f, WA_DARK);
  end(&UR.wa_tail);
}

void build_walrus_elite(void) {
  begin();
  for (int s = -1; s <= 1; s += 2) {
    torus(xf_mul(xf_translate(v3(0.126f * (float)s, -0.16f, 0.41f)), xf_rot_x(-0.1f)), 0.055f, 0.026f, 9, 3, WA_GOLD);
    torus(xf_mul(xf_translate(v3(0.11f * (float)s, -0.32f, 0.43f)), xf_rot_x(-0.1f)), 0.042f, 0.022f, 9, 3, WA_GOLD);
  }
  outline(0.014f, WA_DARK);
  end(&UR.wa_gold);
}

void build_snowball(void) {
  begin();
  ball(0, 0, 0, 1.0f, SNOW, 9, 6);
  outline(0.12f, 0x3E6A88);
  ell(0.45f, -0.3f, 0.6f, 0.4f, 0.35f, 0.35f, SNOW2, 6, 3);
  ell(-0.5f, 0.3f, -0.5f, 0.42f, 0.4f, 0.4f, SNOW2, 6, 3);
  skip_outline();
  end(&UR.ball);
  begin();
  ball(0, 0, 0, 1.0f, SNOW, 14, 9);
  outline(0.05f, 0x3E6A88);
  static const float P[6][3] = { { 0.6f, 0.5f, 0.55f }, { -0.7f, 0.2f, 0.6f }, { 0.1f, -0.85f, 0.45f }, { -0.4f, 0.75f, -0.45f }, { 0.75f, -0.2f, -0.55f }, { -0.3f, -0.4f, -0.8f } };
  for (int k = 0; k < 6; ++k) ell(P[k][0], P[k][1], P[k][2], 0.32f, 0.28f, 0.3f, SNOW2, 7, 3);
  tube(v3(0.3f, 0.8f, 0.3f), v3(0.55f, 1.18f, 0.5f), 0.035f, 0x6A4A34, 4);          // a twig, two stones
  tube(v3(-0.6f, -0.5f, 0.5f), v3(-0.95f, -0.75f, 0.75f), 0.035f, 0x6A4A34, 4);
  ball(-0.2f, 0.4f, 0.88f, 0.1f, 0x5A6478, 5, 3);
  ball(0.5f, -0.6f, 0.6f, 0.12f, 0x5A6478, 5, 3);
  skip_outline();
  end(&UR.big);
}

// --- poses -------------------------------------------------------------------------------------------------------------------------

// Wolf: a trot, a gallop when it runs, the tail low; it crouches with its rump up before the leap, then it flies stretched out; it
// sits back and lifts its muzzle to the sky to howl. The leader out of breath stands with its head down, the little stars over it.
void draw_wolf(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace urano;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 3.2f, 0.0f, 1.0f), ph = m.phase * 1.7f;
  float front = 0.85f * d_sin(ph) * run, back = 0.85f * d_sin(ph + 2.2f) * run, pitch = 0.06f * d_sin(ph) * run, down = 0.0f, up = 0.0f;
  float head = 0.05f * d_sin(tk * 0.07f + (float)k), tail = -0.5f + 0.5f * run, spread = 0.18f * run;
  bool stars = false;
  switch (m.state) {
    case WOLF_CROUCH: {
      const float u = smooth01(progress(m) * 2.6f);
      down = 0.13f * u;
      pitch = 0.22f * u;
      front = -0.75f * u;
      back = 0.35f * u;
      head = -0.3f * u;
      tail = 0.3f + 0.25f * d_sin(tk * 0.9f);
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case WOLF_LEAP: {
      const float u = clampf(m.el_len > 0.1f ? m.el_run / m.el_len : 1.0f, 0.0f, 1.0f);
      up = 1.0f * 4.0f * u * (1.0f - u) * 0.62f;
      pitch = -0.5f * (1.0f - 2.0f * u) * 0.8f;
      front = -1.3f;
      back = 1.2f;
      tail = 0.4f;
      break;
    }
    case WOLF_REST:
      if (m.elite) {
        head = 0.5f + 0.1f * d_sin(tk * 0.3f);
        down = 0.05f;
        stars = progress(m) < 0.92f;
      } else {
        down = 0.08f * (1.0f - progress(m));
      }
      front = back = 0.0f;
      break;
    case WOLF_HOWL: {
      const float u = smooth01(progress(m) * 3.0f);
      pitch = -0.42f * u;
      head = -0.95f * u;
      back = -0.4f * u;
      tail = -0.7f;
      flash = wind_flash(flash, m.state_t, 60);
      break;
    }
    default:
      break;
  }
  const float y = m.pos.y - 1.2f * rise * es + (up - down) * es + 0.04f * fabsf(d_sin(ph)) * run * es;
  const Xform root = scaled(at(m.pos.x, y, m.pos.z, m.yaw), sxz, sy, sxz);
  const Xform top = xf_mul(root, about(v3(0, WO_HIP_Y + 0.1f, 0), xf_rot_x(pitch)));
  push(&UR.wo_body, top, flash);
  if (m.elite) push(&UR.wo_mane, top, flash);
  const Xform hd = part(top, 0.0f, WO_NECK_Y, WO_NECK_Z, head - pitch * 0.6f);
  push(&UR.wo_head, hd, flash);
  if (m.elite) push(&M.crown, xf_mul(hd, xf_mul(xf_translate(v3(0.0f, 0.25f, 0.04f)), xf_scale(0.5f, 0.5f, 0.5f))), flash);
  push(&UR.wo_tail, part(top, 0.0f, 0.66f, -0.44f, tail), flash);
  for (int s = -1; s <= 1; s += 2) {
    push(&UR.wo_leg, limb(top, 0.12f * (float)s, WO_HIP_Y, 0.26f, front + spread * (float)s, 0.0f), flash);
    push(&UR.wo_leg, limb(top, 0.11f * (float)s, WO_HIP_Y, -0.32f, back - spread * (float)s, 0.0f), flash);
  }
  if (m.strafe_t > 0 && !m.elite && ((g.tick + (unsigned)k * 5u) & 7u) < 4u)          // running faster: frost at its feet
    push(&M.glow[PC_ENERGY], scaled(at(m.pos.x - 0.3f * d_sin(m.yaw), m.pos.y + 0.2f, m.pos.z - 0.3f * d_cos(m.yaw), 0.0f), 1.3f, 0.8f, 1.3f));
  if (stars) push(&M.stars, at(m.pos.x, m.pos.y + 1.3f * es, m.pos.z, tk * 0.2f));
  if (m.state == WOLF_HOWL) {                                                      // the howl: rings that open round it
    const float u = progress(m);
    for (int q = 0; q < 2; ++q) {
      const float f = u * 1.6f - 0.5f * (float)q;
      if (f <= 0.02f || f >= 1.0f) continue;
      push(&M.snow_ring, xf_mul(at(m.pos.x, m.pos.y + 0.05f, m.pos.z, tk * 0.03f), xf_scale(3.2f * f, 1.0f, 3.2f * f)));
    }
  }
  ground_shadow(g, m, es);
}

// Penguin: it waddles from one foot to the other, wings out; it lifts a snowball over its head with both wings and throws it; on its
// belly it slides head first, wings back. The king pushes a snowball bigger and bigger in front of it.
void draw_penguin(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace urano;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 1.8f, 0.0f, 1.0f), sw = d_sin(m.phase * 2.2f);
  float roll = 0.22f * sw * run, pitch = 0.0f, wing = 0.35f + 0.15f * d_sin(tk * 0.1f + (float)k), arms = 0.0f;
  bool ball = false, belly = false;
  float grow = 0.0f;
  switch (m.state) {
    case PEN_THROW: {
      const float u = progress(m);
      arms = -2.9f;
      ball = m.el_swarm < (m.elite ? 5 : 3);
      if (m.el_swarm > 0) arms = -2.9f + 1.2f * (1.0f - u);
      pitch = -0.12f;
      flash = wind_flash(flash, m.state_t, 90);
      break;
    }
    case PEN_BELLY:
      belly = true;
      break;
    case PEN_PUSH: {
      const float u = progress(m);
      arms = -1.45f;
      pitch = 0.25f;
      grow = smooth01(u * 1.2f);
      flash = wind_flash(flash, m.state_t, 90);
      break;
    }
    case PEN_REST:
      pitch = 0.15f * (1.0f - progress(m));
      break;
    default:
      break;
  }
  const float y = m.pos.y - 1.3f * rise * es + 0.03f * fabsf(sw) * run * es + (belly ? 0.26f * es : 0.0f);
  const Xform base = at(m.pos.x, y, m.pos.z, m.yaw);
  const Xform root = belly ? scaled(xf_mul(base, xf_mul(xf_rot_x(1.42f), xf_translate(v3(0, -0.5f, -0.05f)))), sxz, sy, sxz)
                           : scaled(xf_mul(base, xf_mul(xf_rot_x(pitch), xf_rot_z(roll))), sxz, sy, sxz);
  push(&UR.pe_body, root, flash);
  if (m.elite) {
    push(&UR.pe_scarf, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 1.12f, 0.0f)), xf_scale(0.72f, 0.72f, 0.72f))), flash);
  }
  for (int s = -1; s <= 1; s += 2) {
    push(&UR.pe_wing, limb(root, PE_SH_X * (float)s, PE_SH_Y, 0.0f, belly ? 0.7f : arms, (belly ? 0.5f : wing) * (float)s * (arms < -1.0f ? -0.3f : 1.0f)), flash);
    if (!belly) push(&UR.pe_foot, scaled(xf_mul(base, xf_translate(v3(0.12f * (float)s * es, fmaxf(0.0f, sw * (float)s) * 0.06f * run * es, 0.02f))), sxz, sy, sxz), flash);
  }
  if (ball) push(&UR.ball, scaled(xf_mul(root, xf_translate(v3(0, 1.62f, 0.06f))), 0.2f, 0.2f, 0.2f));
  if (grow > 0.02f) {
    const float r = BIG_R0 * grow;
    const Vec3 d = dir_yaw(m.yaw);
    push(&UR.big, scaled(xf_mul(at(m.pos.x + d.x * (monster_r(m) + 0.2f), m.pos.y + r, m.pos.z + d.z * (monster_r(m) + 0.2f), m.yaw), xf_rot_x(grow * 2.0f)), r, r, r));
  }
  ground_shadow(g, m, es);
}

// Bat: its wings beat all the time; before the swoop it hangs still, wings wide, its eyes flashing; swooping, wings folded back.
void draw_bat(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace urano;
  const float tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  float beat = 0.75f * d_sin(tk * 0.62f + (float)k * 1.9f), pitch = 0.1f, back = 0.0f;
  if (m.state == BAT_AIM) {
    beat = 0.55f + 0.1f * d_sin(tk * 1.4f);
    pitch = -0.35f * progress(m);
    flash = wind_flash(flash, m.state_t, 140);
  } else if (m.state == BAT_SWOOP) {
    beat = 0.35f;
    back = 0.7f;
    pitch = 0.5f;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch)), sxz * 1.15f, sy * 1.15f, sxz * 1.15f);
  push(&UR.ba_body, root, flash);
  push(&UR.ba_wing, xf_mul(root, xf_mul(xf_rot_y(-back), xf_rot_z(-beat))), flash);
  push(&UR.ba_wing, xf_mul(root, xf_mul(xf_mul(xf_rot_y(D_PI + back), xf_scale(1.0f, 1.0f, 1.0f)), xf_rot_z(-beat))), flash);
  if (m.rise == 0 && !level_pit_at(&g.L, m.pos.x, m.pos.z))
    push(monster_shadow(g, m), xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)) + 0.01f, m.pos.z)));
}

// Walrus: it hauls itself along on its flippers; it rears its head up before the tusks come down; flat on its belly, its flippers back,
// before and while it slides; dazed it lies on its side, the little stars over it.
void draw_walrus(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace urano;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 1.3f, 0.0f, 1.0f), sw = d_sin(m.phase * 1.3f);
  float pitch = -0.1f + 0.1f * sw * run, head = 0.05f * d_sin(tk * 0.06f + (float)k), flip = 0.55f * sw * run, low = 0.0f, roll = 0.0f, tail = 0.15f * sw;
  bool stars = false;
  switch (m.state) {
    case WAL_TUSKS: {
      const float u = progress(m), up = smooth01(u * 1.7f), dn = smooth01((u - 0.9f) / 0.1f);
      pitch = -0.5f * up + 0.7f * dn;
      head = -0.55f * up + 0.9f * dn;
      flip = -0.5f * up;
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case WAL_AIM: {
      const float u = smooth01(progress(m) * 2.0f);
      low = 0.16f * u;
      pitch = 0.04f + 0.03f * d_sin(tk * 0.9f) * u;
      head = -0.35f * u;
      flip = 1.3f * u;
      tail = 0.5f * d_sin(tk * 0.7f) * u;
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case WAL_SLIDE:
      low = 0.18f;
      pitch = 0.02f;
      head = -0.4f;
      flip = 1.45f;
      break;
    case WAL_DAZED: {
      const float u = progress(m);
      roll = 0.5f * (u < 0.85f ? 1.0f : (1.0f - u) / 0.15f);
      low = 0.05f;
      head = 0.35f + 0.1f * d_sin(tk * 0.25f);
      flip = 0.4f;
      stars = true;
      break;
    }
    case WAL_REST:
      pitch = 0.2f * (1.0f - progress(m));
      head = 0.4f * (1.0f - progress(m));
      break;
    default:
      break;
  }
  const float y = m.pos.y - 1.4f * rise * es - low * es + 0.04f * fabsf(sw) * run * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_z(roll)), sxz, sy, sxz);
  const Xform top = xf_mul(root, about(v3(0, 0.3f, -0.4f), xf_rot_x(pitch)));
  push(&UR.wa_body, top, flash);
  const Xform hd = part(top, 0.0f, WA_NECK_Y, WA_NECK_Z, head - pitch * 0.5f);
  push(&UR.wa_head, hd, flash);
  if (m.elite) {
    push(&UR.wa_gold, hd, flash);
    push(&M.crown, xf_mul(hd, xf_mul(xf_translate(v3(0.0f, 0.4f, 0.08f)), xf_scale(0.85f, 0.85f, 0.85f))), flash);
  }
  push(&UR.wa_flip, limb(top, -WA_SH_X, 0.42f, 0.28f, flip, -0.5f), flash);
  push(&UR.wa_flip, limb(top, WA_SH_X, 0.42f, 0.28f, m.state == WAL_WALK ? -flip : flip, 0.5f), flash);
  push(&UR.wa_tail, part(root, 0.0f, 0.12f, -0.92f, tail), flash);
  if (stars) push(&M.stars, at(m.pos.x, m.pos.y + 1.7f * es, m.pos.z, tk * 0.2f));
  ground_shadow(g, m, es);
}

void draw_snowball(const Game& g, const Shot& s) {
  (void)g;
  const float k = 0.24f * s.r + (s.owner == -2 ? 0.08f : 0.0f);
  push(&UR.ball, scaled(xf_mul(at(s.pos, (float)s.life * 0.2f), xf_rot_x((float)s.life * 0.16f)), k, k, k));
}

void draw_bigball(const Game& g, const Shot& s) {
  push(&UR.big, scaled(xf_mul(at(s.pos, s.yaw), xf_rot_x((float)s.life * urano::BIG_SPEED / 60.0f / fmaxf(s.r, 0.3f))), s.r, s.r, s.r));
  push(shadow(g, 2), scaled(at(s.pos.x, 0.01f, s.pos.z, 0.0f), s.r * 1.5f, 1.0f, s.r * 1.5f));
}

}  // namespace look

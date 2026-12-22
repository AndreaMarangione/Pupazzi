// Saturno (Saturn, 0.12): the look of its creatures. The meshes and the poses of the four monsters (ring skater, ice slinger, shard of
// the rings, ice colossus) and of their three mini-bosses (king of the skaters, great slinger, colossus of Cassini), the stone of
// the slingers (SK_SLING; its pieces are blocks of ice, SK_ICE) . The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h; the states shared with the rules in game/sim/worlds/saturno.h.
//
// On the pale ice of Saturn everything that moves is dark or warm: the skater slim, night blue with an orange scarf that streams
// behind it and bright steel under its feet; the slinger squat in a wine red cloak with a hood, its sling turning over its head;
// the shards sharp splinters of cyan ice with two black eyes; the colossus a heap of great blocks of blue ice with veins of gold,
// fists as big as its head. The king of the skaters wears a longer scarf, golden, and golden blades; the great slinger a golden
// hem; Cassini plates of dark rock over its ice, which come off at half its health: then its core shows, orange. Every move is
// shown before it lands: the skater crouches, the sling turns faster, the shard glitters, the arms go up; they flash meanwhile.
#include "game/view/draw_int.h"
#include "game/sim/worlds/saturno.h"

namespace look {

namespace {

const uint32_t SK_BODY = 0x2E4A8C, SK_BODY2 = 0x4468B4, SK_VISOR = 0x9CF0FF, SK_SCARF = 0xFF7A32, SK_STEEL = 0xE6F2FA, SK_GOLD = 0xFFC93C;
const uint32_t SL_CLOAK = 0x8E3150, SL_CLOAK2 = 0xB44668, SL_FACE = 0x241A2C, SL_EYE = 0xFFE27A, SL_ROPE = 0x5A4634, SL_BOOT = 0x3A2A38;
const uint32_t SH_ICE = 0x58C6EA, SH_ICE2 = 0xBFF0FF, SH_EYE = 0x141A28;
const uint32_t CO_ICE = 0x7FB4DA, CO_ICE2 = 0xA9D6EE, CO_DARK = 0x4C7EA8, CO_GOLD = 0xFFC93C, CO_EYE = 0xFFE27A, CO_ROCK = 0x4A4256, CO_ROCK2 = 0x625872;
const uint32_t CO_CORE = 0xFF8A2A, STONE_ICE = 0xA8E2F6;

struct SaturnoMeshes {
  Mesh sk_body, sk_leg, sk_arm, sk_scarf;        // skater: torso and head (origin on the ground), a leg with its blade (pivot at the
                                                 // hip), an arm (pivot at the shoulder), a piece of the scarf (from its root, along -Z)
  Mesh king_leg, king_scarf;                     // the king's: golden
  Mesh sl_body, sl_foot, sl_arm, sl_rope;        // slinger: cloak and hood, a boot, the arm, the rope with its stone (pivot at the hand,
                                                 // along +X)
  Mesh great_hem;                                // the great slinger's golden hem
  Mesh shard;                                    // a shard (origin in its middle)
  Mesh co_body, co_head, co_arm, co_foot;        // colossus: trunk, head (pivot at the neck), arm with its fist (pivot at the shoulder)
  Mesh cas_plates, cas_core;                     // Cassini: the plates of rock over it; the core that shows without them
  Mesh stone;                                    // the slingers' stone (radius 1)
  Mesh spike;                                    // a spike of the crack (1 high, pivot on the ground)
};
SaturnoMeshes SA;

float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

const float SK_HIP_X = 0.12f, SK_HIP_Y = 0.52f, SK_SH_X = 0.24f, SK_SH_Y = 0.92f;
const float SL_SH_X = 0.3f, SL_SH_Y = 0.86f, SL_ROPE_L = 0.62f;
const float CO_SH_X = 0.66f, CO_SH_Y = 1.32f, CO_NECK_Y = 1.5f, CO_HIP_X = 0.3f;

void skater_leg(Mesh* dst, uint32_t blade) {
  begin();
  tube(v3(0, 0.02f, 0), v3(0, -0.42f, 0.02f), 0.062f, SK_BODY, 5);
  ell(0, -0.44f, 0.05f, 0.075f, 0.06f, 0.13f, SK_BODY2, 6, 3);
  outline(0.024f);
  bbox(-0.014f, -0.55f, -0.2f, 0.014f, -0.48f, 0.27f, 0.0f, blade);          // the blade, long, turned up in front
  tube(v3(0, -0.52f, 0.26f), v3(0, -0.42f, 0.33f), 0.014f, blade, 4);
  outline(0.014f);
  end(dst);
}

void scarf(Mesh* dst, uint32_t c) {
  begin();
  bbox(-0.08f, -0.03f, -0.34f, 0.08f, 0.03f, 0.02f, 0.02f, c);
  outline(0.02f);
  end(dst);
}

void colossus_arm(Mesh* dst) {
  begin();
  tube(v3(0, 0, 0), v3(0, -0.5f, 0.02f), 0.15f, CO_ICE, 6);
  box_rot(v3(0, -0.74f, 0.05f), v3(0.25f, 0.25f, 0.25f), xf_rot_y(0.2f), CO_ICE2, 0.07f);                       // the fist
  box_rot(v3(0.0f, 0.03f, 0), v3(0.22f, 0.16f, 0.2f), xf_rot_z(0.2f), CO_ICE2, 0.05f);                          // the shoulder
  outline(0.035f);
  bbox(-0.17f, -0.7f, 0.29f, 0.17f, -0.66f, 0.315f, 0.0f, CO_GOLD);                                             // the vein of gold on it
  skip_outline();
  end(dst);
}

// The marks of the crack while its spikes come up (COL_REST just after it): called by the colossus that made it.
void push_spikes(const Monster& m, int n, float u) {
  using namespace saturno;
  const float k = u < 0.2f ? u / 0.2f : clampf(1.0f - (u - 0.55f) / 0.45f, 0.0f, 1.0f);
  if (k <= 0.02f) return;
  const Vec3 c = m.pos + dir_yaw(m.el_yaw) * (POUND_AHEAD * (m.elite ? 1.3f : 1.0f));
  for (int q = 0; q < n; ++q) {
    const float y = m.el_yaw + CRACK_FAN * ((float)q - 0.5f * (float)(n - 1));
    const Vec3 d = dir_yaw(y), side = v3(d.z, 0.0f, -d.x);
    for (float s = 0.5f; s < m.el_fan[q]; s += 0.62f) {
      const int i = (int)(s * 10.0f);
      const float off = 0.22f * (float)((i % 3) - 1), h = (0.55f + 0.3f * (float)(i % 4) / 3.0f) * k;
      push(&SA.spike, xf_mul(at(c + d * s + side * off, 0.7f * (float)i), xf_mul(xf_rot_z(0.18f * (float)((i % 3) - 1)), xf_scale(1.0f, h, 1.0f))));
    }
  }
}

}  // namespace

// --- meshes ------------------------------------------------------------------------------------------------------------------

void build_skater(void) {
  begin();
  ell(0, 0.76f, 0.02f, 0.2f, 0.3f, 0.16f, SK_BODY, 8, 5);
  ell(0, 0.56f, 0.0f, 0.18f, 0.12f, 0.15f, SK_BODY2, 7, 3);
  ball(0, 1.2f, 0.05f, 0.2f, SK_BODY, 8, 5);
  cone(v3(0, 1.3f, 0.0f), v3(0, 0.65f, -0.8f), 0.1f, 0.36f, SK_BODY2, 5);         // the crest, swept back
  outline(0.028f);
  ell(0, 1.2f, 0.215f, 0.15f, 0.05f, 0.04f, SK_VISOR, 8, 3);                      // the visor: one bright slit
  torus(xf_translate(v3(0, 1.0f, 0.03f)), 0.15f, 0.055f, 10, 4, SK_SCARF);
  skip_outline();
  end(&SA.sk_body);
  skater_leg(&SA.sk_leg, SK_STEEL);
  begin();
  tube(v3(0, 0, 0), v3(0, -0.32f, 0.02f), 0.05f, SK_BODY2, 5);
  ball(0, -0.36f, 0.03f, 0.065f, SK_STEEL, 5, 3);
  outline(0.022f);
  end(&SA.sk_arm);
  scarf(&SA.sk_scarf, SK_SCARF);
  begin();                                                                        // (with the monsters': the spikes of the cracks)
  cone(v3(0, 0, 0), v3(0, 1, 0), 0.2f, 1.0f, 0xBFEAFA, 5);
  outline(0.035f);
  end(&SA.spike);
}

void build_skater_elite(void) {
  skater_leg(&SA.king_leg, SK_GOLD);
  scarf(&SA.king_scarf, SK_GOLD);
}

void build_slinger(void) {
  static const float CLOAK[7][2] = { { 0.1f, 0.0f }, { 0.12f, 0.34f }, { 0.35f, 0.33f }, { 0.7f, 0.27f }, { 0.92f, 0.23f }, { 1.02f, 0.14f }, { 1.05f, 0.0f } };
  begin();
  lathe(CLOAK, 7, 10, 0.0f, 0.0f, 0.0f, 0.9f, xf_identity(), SL_CLOAK);
  ball(0, 1.06f, 0.02f, 0.25f, SL_CLOAK, 9, 5);                                   // the hood
  cone(v3(0, 1.2f, -0.06f), v3(0, 0.7f, -0.9f), 0.15f, 0.3f, SL_CLOAK, 6);        // its tip
  outline(0.03f);
  ell(0, 1.05f, 0.17f, 0.17f, 0.17f, 0.1f, SL_FACE, 8, 4);                        // the dark in it, two eyes
  ell(-0.07f, 1.07f, 0.262f, 0.036f, 0.045f, 0.02f, SL_EYE, 5, 3);
  ell(0.07f, 1.07f, 0.262f, 0.036f, 0.045f, 0.02f, SL_EYE, 5, 3);
  torus(xf_translate(v3(0, 0.88f, 0.0f)), 0.23f, 0.05f, 12, 4, SL_CLOAK2);        // the collar
  cone(v3(0, 0.9f, 0.2f), v3(0, -1.0f, 0.12f), 0.08f, 0.3f, 0xD8F2FA, 5);         // the beard of ice
  skip_outline();
  end(&SA.sl_body);
  begin();
  ell(0, 0.06f, 0.03f, 0.1f, 0.07f, 0.15f, SL_BOOT, 6, 3);
  outline(0.022f);
  end(&SA.sl_foot);
  begin();
  tube(v3(0, 0, 0), v3(0, -0.3f, 0.02f), 0.075f, SL_CLOAK2, 5);
  ball(0, -0.34f, 0.03f, 0.075f, SL_FACE, 5, 3);
  outline(0.024f);
  end(&SA.sl_arm);
  begin();
  tube(v3(0, 0, 0), v3(SL_ROPE_L, 0, 0), 0.018f, SL_ROPE, 4);
  ell(SL_ROPE_L + 0.1f, 0, 0, 0.15f, 0.12f, 0.14f, STONE_ICE, 6, 3);
  outline(0.02f);
  end(&SA.sl_rope);
}

void build_slinger_elite(void) {
  begin();
  torus(xf_mul(xf_translate(v3(0, 0.15f, 0.0f)), xf_scale(1.0f, 1.0f, 0.9f)), 0.335f, 0.045f, 14, 4, SK_GOLD);
  torus(xf_translate(v3(0, 0.62f, 0.0f)), 0.275f, 0.03f, 12, 4, SK_GOLD);
  outline(0.016f);
  end(&SA.great_hem);
}

void build_shard(void) {
  begin();
  cone(v3(0, 0.0f, 0), v3(0, 1.0f, 0.12f), 0.17f, 0.34f, SH_ICE, 5);
  cone(v3(0, 0.0f, 0), v3(0, -1.0f, 0.0f), 0.17f, 0.24f, SH_ICE, 5);
  cone(v3(0.05f, 0.02f, -0.04f), v3(0.8f, 0.5f, -0.4f), 0.09f, 0.24f, SH_ICE2, 4);
  cone(v3(-0.05f, 0.02f, -0.04f), v3(-0.8f, 0.45f, -0.4f), 0.09f, 0.24f, SH_ICE2, 4);
  outline(0.024f);
  ell(-0.055f, 0.05f, 0.145f, 0.033f, 0.05f, 0.02f, SH_EYE, 5, 3);
  ell(0.055f, 0.05f, 0.145f, 0.033f, 0.05f, 0.02f, SH_EYE, 5, 3);
  shine(-0.045f, 0.075f, 0.165f, 0.012f);
  shine(0.065f, 0.075f, 0.165f, 0.012f);
  skip_outline();
  end(&SA.shard);
}

void build_colossus(void) {
  begin();
  box_rot(v3(0, 1.0f, 0), v3(0.5f, 0.42f, 0.34f), xf_rot_y(0.0f), CO_ICE, 0.12f);
  box_rot(v3(0, 0.55f, 0), v3(0.36f, 0.24f, 0.28f), xf_rot_y(0.1f), CO_DARK, 0.08f);
  box_rot(v3(-0.26f, 1.36f, -0.08f), v3(0.22f, 0.2f, 0.22f), xf_mul(xf_rot_y(0.3f), xf_rot_z(0.3f)), CO_ICE2, 0.06f);
  box_rot(v3(0.27f, 1.36f, -0.08f), v3(0.22f, 0.2f, 0.22f), xf_mul(xf_rot_y(-0.3f), xf_rot_z(-0.3f)), CO_ICE2, 0.06f);
  outline(0.04f);
  static const float V[5][2] = { { -0.3f, 1.3f }, { -0.1f, 1.08f }, { -0.2f, 0.92f }, { 0.08f, 0.8f }, { 0.02f, 0.64f } };
  for (int k = 0; k < 4; ++k) tube(v3(V[k][0], V[k][1], 0.345f), v3(V[k + 1][0], V[k + 1][1], 0.345f), 0.026f, CO_GOLD, 4);   // the vein of gold
  tube(v3(-0.1f, 1.08f, 0.345f), v3(0.26f, 1.2f, 0.345f), 0.022f, CO_GOLD, 4);
  skip_outline();
  end(&SA.co_body);
  begin();
  box_rot(v3(0, 0.1f, 0.06f), v3(0.21f, 0.18f, 0.2f), xf_identity(), CO_ICE2, 0.06f);
  bbox(-0.22f, 0.16f, 0.1f, 0.22f, 0.26f, 0.3f, 0.03f, CO_ICE);                    // the brow
  outline(0.034f);
  ell(-0.09f, 0.1f, 0.27f, 0.045f, 0.035f, 0.02f, CO_EYE, 5, 3);
  ell(0.09f, 0.1f, 0.27f, 0.045f, 0.035f, 0.02f, CO_EYE, 5, 3);
  skip_outline();
  end(&SA.co_head);
  colossus_arm(&SA.co_arm);
  begin();
  box_rot(v3(0, 0.16f, 0.04f), v3(0.2f, 0.17f, 0.25f), xf_identity(), CO_DARK, 0.05f);
  outline(0.034f);
  end(&SA.co_foot);
}

void build_colossus_elite(void) {
  begin();                                                                         // the plates of rock: chest, back, shoulders
  box_rot(v3(0, 1.06f, 0.33f), v3(0.44f, 0.3f, 0.08f), xf_rot_x(-0.08f), CO_ROCK, 0.05f);
  box_rot(v3(0, 1.02f, -0.34f), v3(0.46f, 0.36f, 0.09f), xf_rot_x(0.05f), CO_ROCK, 0.05f);
  box_rot(v3(-0.47f, 1.44f, -0.02f), v3(0.27f, 0.12f, 0.28f), xf_rot_z(0.35f), CO_ROCK2, 0.05f);
  box_rot(v3(0.47f, 1.44f, -0.02f), v3(0.27f, 0.12f, 0.28f), xf_rot_z(-0.35f), CO_ROCK2, 0.05f);
  for (int s = -1; s <= 1; s += 2) cone(v3(0.5f * (float)s, 1.5f, -0.02f), v3(0.4f * (float)s, 1.0f, -0.2f), 0.1f, 0.3f, CO_ROCK2, 5);
  outline(0.03f);
  end(&SA.cas_plates);
  begin();                                                                         // the core, burning in its chest
  unlit(true);
  ell(0, 1.02f, 0.34f, 0.2f, 0.22f, 0.06f, CO_CORE, 8, 4);
  ell(0, 1.02f, 0.375f, 0.11f, 0.12f, 0.05f, 0xFFE27A, 7, 3);
  unlit(false);
  end(&SA.cas_core);
}

void build_sling_stone(void) {
  begin();
  box_rot(v3(0, 0, 0), v3(0.62f, 0.52f, 0.56f), xf_mul(xf_rot_y(0.4f), xf_rot_x(0.2f)), STONE_ICE, 0.2f);
  outline(0.08f, 0x23506E);
  shine(-0.2f, 0.32f, 0.5f, 0.1f);
  end(&SA.stone);
}

// --- poses -----------------------------------------------------------------------------------------------------------------------

// Skater: leaning into its glide, one leg pushing out behind and to the side after the other, the arms swinging with them, the scarf
// streaming; it crouches low with its arms back before the pass, then it goes flat out; after it brakes sideways. The king out
// of breath stands bent, the little stars over it.
void draw_skater(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace saturno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float sp = sqrtf(m.vx * m.vx + m.vz * m.vz), run = clampf(sp / 3.0f, 0.0f, 1.0f), sw = d_sin(m.phase * 1.0f + 0.05f * tk * run);
  float lean = 0.28f * run, crouch = 0.0f, push_l = fmaxf(0.0f, sw) * 0.8f * run, push_r = fmaxf(0.0f, -sw) * 0.8f * run, arms = 0.7f * sw * run, roll = 0.12f * sw * run;
  float back = 0.0f;
  bool stars = false;
  switch (m.state) {
    case SKATE_CROUCH: {
      const float u = smooth01(progress(m) * 3.0f);
      crouch = 0.2f * u;
      lean = 0.55f * u;
      push_r = 0.7f * u;
      arms = 0.0f;
      back = 1.2f * u;
      roll = 0.0f;
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case SKATE_PASS:
      crouch = 0.22f;
      lean = 0.75f;
      push_r = 0.9f;
      back = 1.5f;
      arms = 0.0f;
      roll = 0.0f;
      break;
    case SKATE_REST: {
      const float u = progress(m);
      if (m.elite) {
        lean = 0.5f + 0.08f * d_sin(tk * 0.2f);
        crouch = 0.1f;
        stars = u < 0.9f;
      } else {
        lean = -0.2f * (1.0f - u);
        roll = 0.25f * (1.0f - u);
      }
      push_l = push_r = 0.0f;
      break;
    }
    default:
      break;
  }
  const float y = m.pos.y - 1.3f * rise * es - crouch * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_z(roll)), sxz, sy, sxz);
  const Xform top = xf_mul(root, about(v3(0, SK_HIP_Y, 0), xf_rot_x(lean)));
  push(&SA.sk_body, top, flash);
  const Mesh* leg = m.elite ? &SA.king_leg : &SA.sk_leg;
  const float up = crouch / es;
  push(leg, xf_mul(root, xf_mul(xf_translate(v3(-SK_HIP_X, SK_HIP_Y + up, 0)), xf_mul(xf_rot_x(push_l), xf_rot_z(-0.3f * push_l)))), flash);
  push(leg, xf_mul(root, xf_mul(xf_translate(v3(SK_HIP_X, SK_HIP_Y + up, 0)), xf_mul(xf_rot_x(push_r), xf_rot_z(0.3f * push_r)))), flash);
  push(&SA.sk_arm, limb(top, -SK_SH_X, SK_SH_Y, 0.02f, back - arms, -0.35f), flash);
  push(&SA.sk_arm, limb(top, SK_SH_X, SK_SH_Y, 0.02f, back + arms, 0.35f), flash);
  // The scarf: pieces one after the other from the neck, more and more loose.
  Xform s = xf_mul(top, xf_translate(v3(0.05f, 1.0f, -0.13f)));
  const int n = m.elite ? 5 : 3;
  for (int i = 0; i < n; ++i) {
    const float sag = -0.55f * (1.0f - run) + 0.12f * d_sin(tk * (0.16f + 0.1f * run) + (float)(i + k));
    s = xf_mul(s, xf_mul(xf_rot_x(-sag * (i == 0 ? 1.4f : 0.5f) - (i == 0 ? lean : 0.0f)), xf_rot_y(0.2f * d_sin(tk * 0.13f + 0.9f * (float)i + (float)k))));
    push(m.elite ? &SA.king_scarf : &SA.sk_scarf, s, flash);
    s = xf_mul(s, xf_translate(v3(0, 0, -0.32f)));
  }
  if (m.elite) push(&M.crown, xf_mul(top, xf_mul(xf_translate(v3(0.0f, 1.36f, 0.06f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  if (stars) push(&M.stars, at(m.pos.x, m.pos.y + 1.6f * es, m.pos.z, tk * 0.2f));
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Slinger: it waddles in its cloak; swinging, its arm up and the sling turning over its head faster and faster; then the arm comes
// down with the stone gone.
void draw_slinger(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace saturno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 2.0f, 0.0f, 1.0f), sw = d_sin(m.phase * 2.0f);
  float arm = 0.2f * sw * run, tilt = 0.05f * sw * run, lean = 0.0f;
  bool sling = false;
  float turn = 0.0f;
  if (m.state == SLING_SWING) {
    const float u = progress(m);
    arm = -2.7f;
    sling = true;
    turn = tk * 0.55f + 6.0f * u * u;
    lean = -0.08f;
    flash = wind_flash(flash, m.state_t, 90);
  } else if (m.state == SLING_REST) {
    const float u = progress(m);
    arm = -2.7f + 2.9f * smooth01(u * 1.6f);
    lean = 0.16f * (1.0f - u);
  }
  const float y = m.pos.y - 1.2f * rise * es + 0.03f * fabsf(sw) * run * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_mul(xf_rot_x(lean), xf_rot_z(tilt))), sxz, sy, sxz);
  push(&SA.sl_body, root, flash);
  for (int s = -1; s <= 1; s += 2) push(&SA.sl_foot, xf_mul(root, xf_translate(v3(0.13f * (float)s, 0.0f, 0.1f * sw * run * (float)s))), flash);
  push(&SA.sl_arm, limb(root, -SL_SH_X, SL_SH_Y, 0.03f, -0.2f * sw * run, -0.3f), flash);
  const Xform a = limb(root, SL_SH_X, SL_SH_Y, 0.03f, arm, 0.3f);
  push(&SA.sl_arm, a, flash);
  if (sling) {
    const Vec3 hand = xf_point(a, v3(0, -0.34f, 0.03f));
    push(&SA.sl_rope, scaled(xf_mul(xf_mul(xf_translate(hand), xf_rot_y(turn)), xf_rot_z(0.12f)), es, es, es));
  }
  if (m.elite) {
    push(&SA.great_hem, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 1.27f, 0.03f)), xf_scale(0.75f, 0.75f, 0.75f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Shard: it spins slowly as it goes round, its points glinting; still and glittering before its dart, then point first.
void draw_shard_mob(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace saturno;
  const float tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  float pitch = 0.1f * d_sin(tk * 0.1f + (float)k), roll = 0.15f * d_sin(tk * 0.07f + 2.0f * (float)k);
  if (m.state == SHARD_AIM) {
    pitch = 0.5f * progress(m);
    roll = 0.2f * d_sin(tk * 1.1f);
    flash = wind_flash(flash, m.state_t, 130);
  } else if (m.state == SHARD_DART) {
    pitch = 1.35f;
    roll = tk * 0.5f;
  }
  push(&SA.shard, scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_mul(xf_rot_x(pitch), xf_rot_y(roll))), sxz, sy, sxz), flash);
  if (((g.tick + (unsigned)k * 7u) % (m.state == SHARD_AIM ? 6u : 40u)) < 3u)
    push(&M.glow[PC_SNOW], scaled(at(m.pos.x, y + 0.2f, m.pos.z, 0.0f), 1.0f, 1.0f, 1.0f));
  if (m.rise == 0 && !level_pit_at(&g.L, m.pos.x, m.pos.z))
    push(monster_shadow(g, m), xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)) + 0.01f, m.pos.z)));
}

// Colossus: heavy steps from one side to the other; both arms high over its head before the pound (flashing), then down onto the
// ground; its fists stay in the ice while the spikes come up. Cassini shakes its plates off, then its core shows.
void draw_colossus(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace saturno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 1.2f, 0.0f, 1.0f), sw = d_sin(m.phase * 1.4f);
  const bool shed = m.elite && m.el_len > 0.5f;
  float arm = 0.0f, lean = 0.04f, roll = 0.07f * sw * run, head = 0.0f, shake = 0.0f;
  bool both = false;
  switch (m.state) {
    case COL_RAISE: {
      const float u = progress(m);
      arm = -2.8f * smooth01(u * 1.7f);
      lean = -0.16f * smooth01(u * 1.7f);
      head = -0.2f * u;
      both = true;
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case COL_CRACK:
      arm = -0.95f;
      lean = 0.42f;
      both = true;
      break;
    case COL_REST: {
      const float u = smooth01(progress(m));
      arm = -0.95f * (1.0f - u);
      lean = 0.42f * (1.0f - u) + 0.04f;
      both = true;
      break;
    }
    case COL_SHED:
      shake = 0.05f * d_sin(tk * 2.1f);
      arm = -0.5f;
      both = true;
      flash = wind_flash(flash, m.state_t, 130);
      break;
    default:
      break;
  }
  const float y = m.pos.y - 1.8f * rise * es + 0.05f * fabsf(sw) * run * es, slim = shed ? 0.86f : 1.0f;
  const Xform root = scaled(xf_mul(at(m.pos.x + shake, y, m.pos.z, m.yaw), xf_rot_z(roll)), sxz * slim, sy, sxz * slim);
  const Xform top = xf_mul(root, about(v3(0, 0.5f, 0), xf_rot_x(lean)));
  push(&SA.co_body, top, flash);
  push(&SA.co_head, part(top, 0.0f, CO_NECK_Y - 0.06f, 0.12f, head), flash);
  const float sa = both ? 0.0f : 0.35f * sw * run;
  push(&SA.co_arm, limb(top, -CO_SH_X, CO_SH_Y, 0.02f, arm - sa, both ? 0.12f : -0.1f), flash);
  push(&SA.co_arm, limb(top, CO_SH_X, CO_SH_Y, 0.02f, arm + sa, both ? -0.12f : 0.1f), flash);
  push(&SA.co_foot, xf_mul(root, xf_translate(v3(-CO_HIP_X, 0.1f * fmaxf(0.0f, sw) * run, 0.16f * sw * run))), flash);
  push(&SA.co_foot, xf_mul(root, xf_translate(v3(CO_HIP_X, 0.1f * fmaxf(0.0f, -sw) * run, -0.16f * sw * run))), flash);
  if (m.elite) {
    if (shed) {
      push(&SA.cas_core, top);
      const float s = 5.0f + 0.8f * d_sin(tk * 0.2f);
      push(&M.glow[PC_FIRE], scaled(at(xf_point(top, v3(0, 1.02f, 0.4f)), 0.0f), s, s, s));
    } else {
      push(&SA.cas_plates, top, flash);
    }
    push(&M.crown, xf_mul(top, xf_mul(xf_translate(v3(0.0f, CO_NECK_Y + 0.16f, 0.16f)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
  }
  if (m.state == COL_REST && m.nchain > 0) push_spikes(m, m.nchain, progress(m));
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

void draw_sling_stone(const Game& g, const Shot& s) {
  const float k = 0.42f * s.r;
  push(&SA.stone, scaled(xf_mul(at(s.pos, (float)s.life * 0.2f), xf_rot_x((float)s.life * 0.16f)), k, k, k));
}

}  // namespace look

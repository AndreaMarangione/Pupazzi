// Giove (Jupiter, 0.11): the look of its creatures. The meshes and the poses of the four monsters (storm ram, lightning eel,
// wind jellyfish, cloud whale) and the trims of their three mini-bosses (thunder ram, eel king, storm whale). The rows that
// point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states shared with the rules in
// game/sim/worlds/giove.h. The flash of lightning of every bolt (SK_BOLT) is common (game_draw.cpp: draw_bolt).
//
// PLACEHOLDERS of the contract of Jupiter (docs/pianeti/giove.md, slice G1): simple shapes that show what the monster is doing
// (every move flashes while its mark fills, as on the other planets; under the clouds only its wake). The final looks are
// written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/giove.h"

namespace look {

namespace {

// Jupiter's monsters' meshes (built by the functions below, freed with the models).
struct GioveMeshes {
  Mesh ram_body, ram_head;                        // ram: woolly cloud body on four legs (origin on the ground), the head with its
                                                  // curled horns (pivot at the neck)
  Mesh eel;                                       // eel: its long body of glowing segments (origin at its middle, along +Z)
  Mesh jelly;                                     // jellyfish: the dome and its tentacles (origin in the middle of the dome)
  Mesh whale;                                     // whale: the huge body with its fins (origin in its middle)
  Mesh trim_ram, trim_eel, trim_whale;            // the mini-bosses' trims
};
GioveMeshes GI;

const float RAM_NECK_Y = 0.75f, RAM_NECK_Z = 0.4f;    // the ram's head hangs from here (body coordinates)

// The wake of a swimmer under the clouds: puffs of cloud that rise round it and behind it (the time of the game).
void push_cloud_wake(const Game& g, Vec3 p, float vx, float vz, float size, int seed) {
  const float tk = (float)g.tick;
  const float sp = sqrtf(vx * vx + vz * vz);
  const float bx = sp > 0.1f ? -vx / sp : 0.0f, bz = sp > 0.1f ? -vz / sp : 0.0f;
  for (int k = 0; k < 4; ++k) {
    const float u = fmodf(tk * 0.03f + 0.25f * (float)k + 0.13f * (float)seed, 1.0f);
    const Vec3 q = v3(p.x + bx * size * 1.6f * u + 0.2f * d_sin(tk * 0.05f + (float)k), -0.2f + 0.5f * u, p.z + bz * size * 1.6f * u);
    const float s = (1.4f + 1.2f * size) * (1.0f - 0.6f * u);
    push(&M.glow[PC_CLOUD], scaled(at(q, 0.0f), s, s * 0.6f, s));
  }
  push(&M.glow[PC_LIGHTNING], scaled(at(v3(p.x, 0.0f, p.z), tk * 0.2f), size * 1.2f, 0.4f, size * 1.2f));
}

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PLACEHOLDER. ARIETE DI TEMPESTA: a woolly body of grey storm cloud on four dark legs, a dark face with yellow curled horns.
void build_ram(void) {
  const uint32_t wool = 0xC8CED8, wool2 = 0xA8B0BE, leg = 0x3A3E4A;
  begin();
  ell(0, 0.62f, 0, 0.36f, 0.3f, 0.48f, wool, 9, 5);
  for (int k = 0; k < 4; ++k) ball(0.2f * (float)((k & 1) * 2 - 1), 0.8f, 0.25f - 0.25f * (float)(k >> 1), 0.2f, wool2, 6, 4);
  for (int s = -1; s <= 1; s += 2)
    for (int f = 0; f < 2; ++f) cyl(v3((float)s * 0.18f, 0.0f, f ? 0.28f : -0.28f), v3(0, 1, 0), 0.06f, 0.07f, 0.42f, leg, 5);
  outline();
  end(&GI.ram_body);
  begin();
  ell(0, 0.0f, 0.12f, 0.14f, 0.15f, 0.2f, 0x4A4E5C, 8, 4);
  for (int s = -1; s <= 1; s += 2)
    torus(xf_mul(xf_translate(v3((float)s * 0.16f, 0.08f, 0.05f)), xf_rot_z((float)s * 1.3f)), 0.1f, 0.04f, 8, 4, 0xF2C230);
  outline();
  eye(-0.07f, 0.05f, 0.28f, 0.035f, 0.02f, 0xFFE14D);
  eye(0.07f, 0.05f, 0.28f, 0.035f, 0.02f, 0xFFE14D);
  skip_outline();
  end(&GI.ram_head);
}

// PLACEHOLDER. ANGUILLA DEI FULMINI: a long body of blue segments with a glowing yellow line, a flat head with white eyes.
void build_eel(void) {
  begin();
  for (int k = 0; k < 6; ++k) ell(0, 0, -0.5f + 0.2f * (float)k, 0.12f - 0.01f * (float)k, 0.1f, 0.13f, k == 5 ? 0x3A4ACC : 0x4A5ADC, 7, 4);
  outline();
  unlit(true);
  for (int k = 0; k < 5; ++k) ball(0, 0.09f, -0.45f + 0.2f * (float)k, 0.035f, 0xFFE14D, 4, 2);
  unlit(false);
  eye(-0.06f, 0.05f, 0.55f, 0.03f, 0.018f);
  eye(0.06f, 0.05f, 0.55f, 0.03f, 0.018f);
  skip_outline();
  end(&GI.eel);
}

// PLACEHOLDER. MEDUSA DEL VENTO: a pale violet dome with a lighter rim and four thin tentacles below.
void build_jelly(void) {
  begin();
  unlit(true);
  ell(0, 0.05f, 0, 0.26f, 0.18f, 0.26f, 0xD8C8F2, 8, 4);
  ell(0, -0.02f, 0, 0.28f, 0.05f, 0.28f, 0xF2EAFF, 8, 2);
  for (int k = 0; k < 4; ++k) {
    const float a = D_TWO_PI * (float)k / 4.0f + 0.4f;
    tube(v3(0.12f * d_cos(a), -0.02f, 0.12f * d_sin(a)), v3(0.16f * d_cos(a), -0.42f, 0.16f * d_sin(a)), 0.02f, 0xB8A8E2, 4);
  }
  unlit(false);
  end(&GI.jelly);
}

// PLACEHOLDER. BALENA DELLE NUBI: a huge body of cream and ochre cloud, a lighter belly, two fins, a tail, small eyes.
void build_whale(void) {
  begin();
  ell(0, 0, 0, 0.7f, 0.6f, 1.2f, 0xE8D8B8, 10, 6);
  ell(0, -0.25f, 0.1f, 0.6f, 0.35f, 1.0f, 0xF6EEDC, 9, 4);
  for (int s = -1; s <= 1; s += 2)
    ell_rot(v3((float)s * 0.75f, -0.1f, 0.2f), v3(0.4f, 0.06f, 0.22f), xf_rot_z((float)s * 0.3f), 0xC8A878, 6, 3);
  ell_rot(v3(0, 0.1f, -1.3f), v3(0.6f, 0.08f, 0.25f), xf_identity(), 0xC8A878, 6, 3);
  outline(0.04f);
  eye(-0.4f, 0.12f, 0.9f, 0.07f, 0.04f);
  eye(0.4f, 0.12f, 0.9f, 0.07f, 0.04f);
  skip_outline();
  end(&GI.whale);
}

void build_ram_elite(void) {      // PLACEHOLDER: golden lightning on its wool (the thunder ram)
  begin();
  unlit(true);
  for (int k = 0; k < 3; ++k) tube(v3(-0.25f + 0.25f * (float)k, 0.95f, 0.1f), v3(-0.18f + 0.25f * (float)k, 0.7f, 0.3f), 0.03f, 0xFFE14D, 4);
  unlit(false);
  end(&GI.trim_ram);
}

void build_eel_elite(void) {      // PLACEHOLDER: a crest of golden spikes along its back (the eel king)
  begin();
  for (int k = 0; k < 5; ++k) cone(v3(0, 0.08f, -0.4f + 0.2f * (float)k), v3(0, 1, 0.2f), 0.04f, 0.12f, 0xF2C230, 4);
  end(&GI.trim_eel);
}

void build_whale_elite(void) {    // PLACEHOLDER: dark storm stripes on its back (the storm whale)
  begin();
  for (int k = 0; k < 3; ++k) ell(0, 0.45f, 0.6f - 0.5f * (float)k, 0.45f, 0.1f, 0.15f, 0x4A4E6A, 8, 2);
  end(&GI.trim_whale);
}

// --- monsters: poses -----------------------------------------------------------------------

// PLACEHOLDER. Ram: it trots; while the lane of its charge fills it paws, its head down (flashing); charging it leans forward;
// dazed its head hangs and the little stars turn over it.
void draw_ram(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float head = 0.15f * d_sin(m.phase * 2.0f), lean = 0.0f;
  bool paw = m.state == giove::RAM_PAW || (m.elite && m.el_act == giove::EM_TWO_CHARGES && m.el_t <= 42);
  const bool charge = m.state == giove::RAM_CHARGE || (m.elite && m.el_act == giove::EM_TWO_CHARGES && m.el_t > 42);
  if (paw) {
    head = 0.4f;
    if ((g.tick >> 2) & 1) flash = flash ? flash : 110;
  } else if (charge) {
    head = 0.5f;
    lean = 0.15f;
  } else if (m.state == giove::RAM_DAZED) {
    head = 0.7f;
  }
  if (m.elite && m.el_act == giove::EM_STOMP && ((g.tick >> 2) & 1)) flash = flash ? flash : 110;
  const float yaw = paw || charge ? m.el_yaw : m.yaw;
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 0.8f * rise * es, m.pos.z, yaw), xf_rot_x(lean)), sxz, sy, sxz);
  push(&GI.ram_body, root, flash);
  const Xform neck = part(root, 0.0f, RAM_NECK_Y, RAM_NECK_Z, head);
  push(&GI.ram_head, neck, flash);
  if (m.elite) {
    push(&GI.trim_ram, root, flash);
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0, 0.15f, 0.08f)), xf_scale(0.45f, 0.45f, 0.45f))), flash);
  }
  if (m.state == giove::RAM_DAZED) push(&M.stars, at(m.pos.x, m.pos.y + 1.3f * es, m.pos.z, (float)g.tick * 0.2f));
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
  (void)k;
}

// PLACEHOLDER. Eel: under the clouds only its wake; out of them it rears up out of the edge, its head towards its bolt (flashing
// while its lane fills).
void draw_eel(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  if (m.under) {
    push_cloud_wake(g, m.pos, m.vx, m.vz, 0.6f * es, k);
    return;
  }
  const bool aim = m.state == giove::EEL_OUT || (m.elite && m.el_act == giove::EM_CHAIN);
  if (aim && ((g.tick >> 2) & 1)) flash = flash ? flash : 110;
  const float yaw = m.state == giove::EEL_OUT ? m.el_yaw : m.yaw;
  const float sway = 0.2f * d_sin((float)g.tick * 0.12f + (float)k);
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y + 0.35f * es - 0.5f * rise * es, m.pos.z, yaw + sway), xf_rot_x(aim ? -0.6f : -0.2f)),
                            sxz, sy, sxz);
  push(&GI.eel, root, flash);
  if (m.elite) {
    push(&GI.trim_eel, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.12f, 0.5f)), xf_scale(0.35f, 0.35f, 0.35f))), flash);
  }
  if (aim) push(&M.glow[PC_LIGHTNING], scaled(at(xf_point(root, v3(0, 0.05f, 0.6f)), 0.0f), 1.2f, 1.2f, 1.2f));
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Jellyfish: it floats and pulses, its tentacles sway; it flashes when it stings.
void draw_jelly(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float t = (float)g.tick * 0.1f + (float)k;
  const float pulse = 1.0f + 0.08f * d_sin(t * 1.5f);
  if (m.state == giove::JELLY_STING && m.state_t > 16) flash = flash ? flash : 140;
  const Xform root = scaled(at(m.pos.x, m.fly - 0.6f * rise, m.pos.z, m.yaw + 0.3f * d_sin(t * 0.4f)), sxz * pulse, sy / pulse, sxz * pulse);
  push(&GI.jelly, root, flash);
  if (m.rise == 0) push(monster_shadow(g, m), xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)), m.pos.z)));
}

// PLACEHOLDER. Whale: it floats slowly, swaying; while the fan of its blow fills it rears its head (flashing); under the clouds
// (the storm whale diving) only its wake.
void draw_whale(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  if (m.under) {
    push_cloud_wake(g, m.pos, m.vx, m.vz, 1.2f * es, k);
    return;
  }
  const bool blow = m.state == giove::WHALE_BLOW || (m.elite && m.el_act == giove::EM_WIDE_BLOW);
  if (blow && ((g.tick >> 2) & 1)) flash = flash ? flash : 110;
  const float t = (float)g.tick * 0.05f + (float)k;
  const float yaw = blow ? m.el_yaw : m.yaw;
  const Xform root = scaled(xf_mul(at(m.pos.x, m.fly + 0.1f * d_sin(t) - rise, m.pos.z, yaw), xf_rot_x(blow ? -0.25f : 0.05f * d_sin(t * 0.7f))),
                            sxz, sy, sxz);
  push(&GI.whale, root, flash);
  if (m.elite) {
    push(&GI.trim_whale, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.55f, 0.5f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)), m.pos.z)), es, 1.0f, es));
}

}  // namespace look

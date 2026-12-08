// Mercurio (Mercury, 0.10): the look of its creatures. The meshes and the poses of the four monsters (lizard, crystal,
// spark, iron golem), the trims of their three mini-bosses (sun monitor, prism, glowing golem) and the rocket fist of
// the golems (SK_FIST). The rows that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states
// shared with the rules in game/sim/worlds/mercurio.h.
//
// PLACEHOLDERS of the contract of Mercury (docs/pianeti/mercurio.md, slice M1): simple shapes that show what the
// monster is doing (every move flashes while it winds up, as on the other planets; the tongue and the beam are drawn
// along their lanes). The final looks are written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"

namespace look {

namespace {

// Mercury's monsters' meshes (built by the functions below, freed with the models).
struct MercurioMeshes {
  Mesh lizard_body, lizard_head, tongue;          // lizard: body with legs and tail (origin on the ground), head (pivot at the
                                                  // neck), the tongue (1 long along +Z: it is scaled)
  Mesh crystal_base, crystal_top, beam;           // crystal: the rock it glides on, the cluster (origin at its base), the beam
                                                  // (1 long along +Z, 1 wide: it is scaled)
  Mesh spark;                                     // spark: the ball with its spikes (origin in its middle)
  Mesh golem_body, golem_arm, golem_stump;        // iron golem: body and head (origin on the ground), an arm with its fist (pivot
                                                  // at the shoulder), the arm without the fist (it is flying)
  Mesh trim_lizard, trim_crystal, trim_golem;     // the mini-bosses' trims
  Mesh fist;                                      // the rocket fist (SK_FIST, facing +Z)
};
MercurioMeshes ME;

const float LIZ_NECK_Y = 0.22f, LIZ_NECK_Z = 0.3f;     // the lizard's head hangs from here (body coordinates)
const float CRYSTAL_TOP_Y = 0.3f;                       // the cluster stands on its rock here
const float GOLEM_SH_X = 0.62f, GOLEM_SH_Y = 1.45f;     // the golem's shoulders

float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PLACEHOLDER. LUCERTOLA: a quick lizard of grey-ochre stone with darker bands, four thin legs, a long tail; a pointed
// head with orange eyes; its pink tongue lashes out along its lane.
void build_lizard(void) {
  const uint32_t skin = 0x8A8070, band = 0x5E564C, belly = 0xB8AE98, eye_c = 0xFFA030;
  begin();
  ell(0, 0.2f, -0.05f, 0.16f, 0.12f, 0.32f, skin, 9, 5);
  for (int k = 0; k < 3; ++k) ell(0, 0.27f, 0.12f - 0.14f * (float)k, 0.15f, 0.05f, 0.04f, band, 7, 2);
  ell(0, 0.15f, -0.05f, 0.13f, 0.07f, 0.27f, belly, 8, 3);
  cone(v3(0, 0.18f, -0.33f), v3(0, -0.1f, -1.0f), 0.1f, 0.6f, skin, 6);
  for (int s = -1; s <= 1; s += 2)
    for (int f = 0; f < 2; ++f) {
      const float z = f ? 0.14f : -0.18f;
      tube(v3((float)s * 0.13f, 0.17f, z), v3((float)s * 0.27f, 0.03f, z + 0.05f), 0.035f, skin, 5);
    }
  outline();
  end(&ME.lizard_body);
  begin();
  ell(0, 0.0f, 0.12f, 0.12f, 0.08f, 0.18f, skin, 8, 4);
  cone(v3(0, -0.01f, 0.26f), v3(0, 0, 1), 0.07f, 0.12f, skin, 6);
  outline();
  eye(-0.08f, 0.05f, 0.18f, 0.035f, 0.02f, eye_c);
  eye(0.08f, 0.05f, 0.18f, 0.035f, 0.02f, eye_c);
  skip_outline();
  end(&ME.lizard_head);
  begin();
  unlit(true);
  box_rot(v3(0, 0, 0.5f), v3(0.035f, 0.02f, 0.5f), xf_identity(), 0xF07090);
  ball(0, 0, 1.0f, 0.07f, 0xFF8AA8, 5, 3);
  end(&ME.tongue);
}

// PLACEHOLDER. CRISTALLO: a cluster of pale blue prisms on a dark rock that glides over the ground; it glows white
// while it charges.
void build_crystal(void) {
  const uint32_t rock = 0x4A4848, rock2 = 0x343232;
  begin();
  ell(0, 0.15f, 0, 0.42f, 0.18f, 0.38f, rock, 9, 4);
  ell(0.1f, 0.06f, 0.05f, 0.36f, 0.08f, 0.32f, rock2, 8, 2);
  outline();
  end(&ME.crystal_base);
  begin();
  static const float SPIKES[5][4] = { { 0.0f, 0.0f, 0.0f, 0.95f }, { 0.18f, 0.08f, 0.5f, 0.6f }, { -0.18f, 0.05f, -0.45f, 0.65f },
                                      { 0.05f, -0.18f, 0.35f, 0.5f }, { -0.06f, 0.18f, -0.3f, 0.45f } };
  for (const auto& sp : SPIKES) {
    const Vec3 dir = normalize(v3(sp[2] * 0.5f, 1.0f, sp[1] * 0.8f));
    cyl(v3(sp[0], 0.0f, sp[1]), dir, 0.11f, 0.11f, sp[3] * 0.75f, 0xA8D8F2, 6);
    cone(v3(sp[0], 0.0f, sp[1]) + dir * (sp[3] * 0.75f), dir, 0.11f, sp[3] * 0.25f, 0xD8F2FF, 6);
  }
  outline(0.025f, 0x2A4A6A);
  end(&ME.crystal_top);
  begin();
  unlit(true);
  box_rot(v3(0, 0, 0.5f), v3(0.5f, 0.06f, 0.5f), xf_identity(), 0xE8FAFF);
  box_rot(v3(0, 0, 0.5f), v3(0.25f, 0.08f, 0.5f), xf_identity(), 0xFFFFFF);
  end(&ME.beam);
}

// PLACEHOLDER. SCINTILLA: a little ball of light, yellow-white, with short spikes of electricity.
void build_spark(void) {
  begin();
  unlit(true);
  ball(0, 0, 0, 0.16f, 0xFFF6B0, 7, 4);
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    const Vec3 d = normalize(v3(d_cos(a), 0.4f * (float)((k & 1) * 2 - 1), d_sin(a)));
    cone(d * 0.12f, d, 0.05f, 0.16f, 0xFFE05A, 4);
  }
  end(&ME.spark);
}

// PLACEHOLDER. GOLEM DI FERRO: a heavy block of dark iron with rivets, a small head with a glowing slit, two huge arms;
// the right fist flies (SK_FIST) and comes back.
void build_iron_golem(void) {
  const uint32_t iron = 0x5C6068, iron2 = 0x464A52, rivet = 0x8A9098, glow = 0xFFB050;
  begin();
  bbox(-0.48f, 0.45f, -0.34f, 0.48f, 1.55f, 0.34f, 0.08f, iron);
  bbox(-0.3f, 1.55f, -0.24f, 0.3f, 1.95f, 0.24f, 0.06f, iron2);
  for (int s = -1; s <= 1; s += 2) bbox((float)s * 0.3f - 0.14f, 0.0f, -0.2f, (float)s * 0.3f + 0.14f, 0.5f, 0.22f, 0.04f, iron2);
  outline(0.04f);
  for (int k = 0; k < 4; ++k) ball(-0.3f + 0.2f * (float)k, 1.42f, 0.345f, 0.035f, rivet, 4, 2);
  unlit(true);
  bbox(-0.18f, 1.72f, 0.24f, 0.18f, 1.78f, 0.26f, 0.0f, glow);
  unlit(false);
  skip_outline();
  end(&ME.golem_body);
  begin();
  cyl(v3(0, 0, 0), v3(0, -1, 0), 0.16f, 0.14f, 0.75f, iron2, 6);
  bbox(-0.2f, -1.12f, -0.2f, 0.2f, -0.72f, 0.24f, 0.05f, iron);
  outline(0.035f);
  end(&ME.golem_arm);
  begin();
  cyl(v3(0, 0, 0), v3(0, -1, 0), 0.16f, 0.14f, 0.75f, iron2, 6);
  outline(0.035f);
  unlit(true);
  ball(0, -0.76f, 0, 0.1f, glow, 5, 3);
  unlit(false);
  end(&ME.golem_stump);
}

void build_lizard_elite(void) {        // PLACEHOLDER: a golden crest along the back (the sun monitor)
  begin();
  for (int k = 0; k < 5; ++k) cone(v3(0, 0.3f, 0.2f - 0.12f * (float)k), v3(0, 1.0f, -0.3f), 0.04f, 0.14f, 0xF2C230, 4);
  end(&ME.trim_lizard);
}

void build_crystal_elite(void) {      // PLACEHOLDER: a ring of golden prisms round the cluster (the prism)
  begin();
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    cone(v3(0.35f * d_cos(a), 0.0f, 0.35f * d_sin(a)), normalize(v3(d_cos(a), 2.0f, d_sin(a))), 0.06f, 0.35f, 0xF2C230, 4);
  }
  end(&ME.trim_crystal);
}

void build_iron_golem_elite(void) {   // PLACEHOLDER: glowing seams of molten iron on the body (the glowing golem)
  begin();
  unlit(true);
  for (int k = 0; k < 3; ++k) bbox(-0.49f, 0.7f + 0.3f * (float)k, 0.33f, 0.49f, 0.74f + 0.3f * (float)k, 0.36f, 0.0f, 0xFF8A2A);
  unlit(false);
  end(&ME.trim_golem);
}

// --- monsters: poses -----------------------------------------------------------------------

// PLACEHOLDER. Lizard: its tail swings as it runs, its head up in its pauses; while its lane fills it crouches
// (flashing), then the tongue along the lane and back while it pulls.
void draw_lizard(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float head = 0.1f * d_sin(m.phase * 2.0f), crouch = 0.0f, tongue = 0.0f;
  if (m.state == mercurio::LIZARD_PAUSE) head = -0.3f;
  else if (m.state == mercurio::LIZARD_AIM) {
    crouch = 0.06f * progress(m);
    head = 0.1f;
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == mercurio::LIZARD_PULL) {
    tongue = m.el_len * (m.windup > 0 ? (float)m.state_t / (float)m.windup : 0.0f);
  }
  const float yaw = m.state == mercurio::LIZARD_AIM || m.state == mercurio::LIZARD_PULL ? m.el_yaw : m.yaw + 0.12f * d_sin(m.phase);
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.5f * rise * es - crouch, m.pos.z, yaw), sxz, sy, sxz);
  push(&ME.lizard_body, root, flash);
  const Xform neck = part(root, 0.0f, LIZ_NECK_Y, LIZ_NECK_Z, head);
  push(&ME.lizard_head, neck, flash);
  if (tongue > 0.05f) push(&ME.tongue, xf_mul(at(m.pos.x, m.pos.y + 0.25f, m.pos.z, m.el_yaw), xf_scale(1.0f, 1.0f, tongue)));
  if (m.elite) {
    push(&ME.trim_lizard, root, flash);
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0, 0.08f, 0.1f)), xf_scale(0.5f, 0.5f, 0.5f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// The flash of a beam along its lane (a crystal's, or each of the prism's fan), the first BEAM_SHOW_T frames after it.
void push_beams(const Game& g, const Monster& m) {
  if (m.state != mercurio::CRYSTAL_BEAM || m.windup - m.state_t > mercurio::BEAM_SHOW_T) return;
  const float k = 1.0f - (float)(m.windup - m.state_t) / (float)mercurio::BEAM_SHOW_T;
  const int n = m.elite ? (int)m.el_run : 1;
  for (int w = 0; w < n; ++w) {
    const float a = m.elite ? m.el_yaw + mercurio::PRISM_FAN_A * (float)(w - n / 2) : m.el_yaw;
    const float len = m.elite ? mon::beam_len(g, m.pos, a, mercurio::BEAM_LEN, mercurio::BEAM_Y) : m.el_len;
    push(&ME.beam, xf_mul(at(m.pos.x, m.pos.y + mercurio::BEAM_Y, m.pos.z, a), xf_scale(2.0f * mercurio::BEAM_HALF * k, 1.0f, len)));
  }
}

// PLACEHOLDER. Crystal: it bobs gently over its rock; it glows (flashing faster and faster) while it charges, then the
// beam flashes along its lane.
void draw_crystal(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float lift = 0.04f * d_sin(tk * 0.07f + (float)k);
  if (m.state == mercurio::CRYSTAL_CHARGE) {
    const float u = m.elite ? clampf((float)m.el_t / 60.0f, 0.0f, 1.0f) : progress(m);
    lift += 0.1f * u;
    if (((g.tick >> (u > 0.6f ? 1 : 2)) & 1u) != 0u) flash = flash ? flash : (uint8_t)(90 + 120 * u);
  }
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.9f * rise * es, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&ME.crystal_base, root, flash);
  const Xform top = xf_mul(root, xf_translate(v3(0, CRYSTAL_TOP_Y + lift, 0)));
  push(&ME.crystal_top, top, flash);
  if (m.elite) {
    push(&ME.trim_crystal, top, flash);
    push(&M.crown, xf_mul(top, xf_mul(xf_translate(v3(0, 0.78f, 0)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  push_beams(g, m);
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Spark: it buzzes in the air, turning, with a glow round it.
void draw_spark(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const float s = 1.0f + 0.12f * d_sin(tk * 0.9f + (float)k);
  push(&ME.spark, xf_mul(at(m.pos.x, y, m.pos.z, tk * 0.3f + (float)k), xf_scale(s * sxz, s * sy, s * sxz)), flash);
  push(&M.glow[PC_ENERGY], scaled(at(m.pos.x, y, m.pos.z, 0.0f), 1.3f * s, 1.3f * s, 1.3f * s));
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.4f, 1.0f, 0.4f)));
}

// PLACEHOLDER. Iron golem: it plods, its arms swinging; the right arm drawn back while its lane fills (flashing), the
// stump while the fist flies.
void draw_iron_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float arm_r = 0.35f * d_sin(m.phase), arm_l = -0.35f * d_sin(m.phase);
  bool stump = false;
  if (m.state == mercurio::GOLEM_AIM) {
    arm_r = 0.9f * progress(m);
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == mercurio::GOLEM_FIST) {
    arm_r = -D_HALF_PI;
    stump = true;
  }
  const float yaw = m.state == mercurio::GOLEM_AIM || m.state == mercurio::GOLEM_FIST ? m.el_yaw : m.yaw;
  const Xform root = scaled(at(m.pos.x, m.pos.y - 2.0f * rise * es, m.pos.z, yaw), sxz, sy, sxz);
  push(&ME.golem_body, root, flash);
  push(stump ? &ME.golem_stump : &ME.golem_arm, part(root, GOLEM_SH_X, GOLEM_SH_Y, 0.0f, arm_r), flash);
  push(&ME.golem_arm, part(root, -GOLEM_SH_X, GOLEM_SH_Y, 0.0f, arm_l), flash);
  if (m.elite) {
    push(&ME.trim_golem, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.96f, 0)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// --- shots ---------------------------------------------------------------------------------------

// PLACEHOLDER: the rocket fist, a block of dark iron with its knuckles and a flame behind.
void build_fist(void) {
  begin();
  bbox(-0.22f, -0.2f, -0.2f, 0.22f, 0.2f, 0.22f, 0.05f, 0x5C6068);
  for (int k = 0; k < 4; ++k) ball(-0.15f + 0.1f * (float)k, 0.08f, 0.22f, 0.05f, 0x7A8088, 4, 2);
  outline(0.035f);
  unlit(true);
  cone(v3(0, 0, -0.2f), v3(0, 0, -1), 0.12f, 0.3f, 0xFFB050, 5);
  unlit(false);
  end(&ME.fist);
}

// The knuckles always away from the golem: on the way back (Shot::bounce 1) it flies backwards.
void draw_fist(const Game& g, const Shot& s) {
  const float l = length(s.vel), yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  push(&ME.fist, at(s.pos, s.bounce ? d_wrap_pi(yaw + D_PI) : yaw));
}

}  // namespace look

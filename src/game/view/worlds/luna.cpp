// Luna (Moon, 0.7): the look of its creatures. The meshes and the poses of the four monsters (lunar
// flea, crater mole, spitter, regolith golem) and the trims of their three mini-bosses (queen flea,
// giant mole, ancient golem). The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h; the states shared with the rules in game/sim/worlds/luna.h.
//
// PLACEHOLDERS of the contract of the Moon (docs/pianeti/luna.md, slice L1): simple shapes that show
// what the monster is doing (a mole under the ground is a mound that runs). The final looks are
// written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/luna.h"

namespace look {

namespace {

// Moon's meshes (built by the functions below, freed with the models).
struct LunaMeshes {
  Mesh flea_body, flea_leg;                    // flea: body, one hind leg (pivot at the origin, towards -Z)
  Mesh mole_body, mole_mound;                  // mole: out of the ground; the mound of earth while it is under
  Mesh spitter_body, spitter_cheeks;           // spitter: body; the cheeks (scaled while it loads)
  Mesh golem_body, golem_arm;                  // golem: body; one arm (hanging from the shoulder, along -Y)
  Mesh trim_flea, trim_mole, trim_golem;       // the mini-bosses' trims, on the body of their kind
};
LunaMeshes LU;

const float GOLEM_SH_X = 0.62f, GOLEM_SH_Y = 1.55f, GOLEM_ARM = 0.9f;

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PLACEHOLDER. PULCE: violet chitin, round abdomen, small head with red eyes, two big hind legs.
void build_flea(void) {
  const uint32_t chitin = 0xB07CC0, chitin2 = 0x8A5A9E, dark = 0x2A1A30;
  begin();
  ell(0, 0.0f, -0.05f, 0.17f, 0.14f, 0.2f, chitin, 6, 4);
  ell(0, 0.02f, 0.15f, 0.1f, 0.09f, 0.09f, chitin2, 5, 3);
  outline(0.02f);
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 2; ++k) tube(v3((float)s * 0.08f, -0.05f, 0.12f - 0.1f * (float)k), v3((float)s * 0.2f, -0.18f, 0.16f - 0.1f * (float)k), 0.014f, dark, 3);
  unlit(true);
  ball(-0.04f, 0.04f, 0.23f, 0.022f, 0xFF4A3A, 4, 2);
  ball(0.04f, 0.04f, 0.23f, 0.022f, 0xFF4A3A, 4, 2);
  unlit(false);
  skip_outline();
  end(&LU.flea_body);
  begin();
  tube(v3(0, 0, 0), v3(0, 0.16f, -0.16f), 0.03f, chitin2, 4);
  tube(v3(0, 0.16f, -0.16f), v3(0, -0.15f, -0.24f), 0.022f, dark, 4);
  outline(0.015f);
  end(&LU.flea_leg);
}

// PLACEHOLDER. TALPA: grey-brown fur, big digging claws, pink nose; the mound of regolith.
void build_mole(void) {
  const uint32_t fur = 0x7A6A5E, fur2 = 0x5E5048, claw = 0xE8DCC8, nose = 0xF29AAE;
  begin();
  ell(0, 0.38f, 0.0f, 0.36f, 0.34f, 0.46f, fur, 8, 5);
  ell(0, 0.36f, 0.4f, 0.2f, 0.18f, 0.18f, fur2, 6, 4);
  for (int s = -1; s <= 1; s += 2) ell((float)s * 0.3f, 0.22f, 0.32f, 0.14f, 0.05f, 0.12f, claw, 5, 3);
  outline();
  ball(0, 0.38f, 0.58f, 0.05f, nose, 4, 3);
  skip_outline();
  end(&LU.mole_body);
  begin();
  ell(0, 0.0f, 0.0f, 0.5f, 0.28f, 0.5f, 0x9E968A, 7, 3);
  for (int k = 0; k < 5; ++k) {
    const float a = 1.25f * (float)k;
    ball(0.42f * d_cos(a), 0.04f, 0.42f * d_sin(a), 0.09f, 0x7E766A, 4, 2);
  }
  outline(0.025f);
  end(&LU.mole_mound);
}

// PLACEHOLDER. SPUTASASSI: alien green round body on short legs, a wide mouth; the cheeks.
void build_spitter(void) {
  const uint32_t skin = 0x6FCB9A, skin2 = 0x4EA67A, mouth = 0x2A1820;
  begin();
  ell(0, 0.5f, 0.0f, 0.36f, 0.4f, 0.34f, skin, 8, 5);
  for (int s = -1; s <= 1; s += 2) cyl(v3((float)s * 0.16f, 0.0f, 0.0f), v3(0, 1, 0), 0.08f, 0.08f, 0.2f, skin2, 5);
  outline();
  ell(0, 0.48f, 0.3f, 0.14f, 0.06f, 0.06f, mouth, 5, 2);
  eye(-0.12f, 0.72f, 0.27f, 0.07f, 0.035f);
  eye(0.12f, 0.72f, 0.27f, 0.07f, 0.035f);
  skip_outline();
  end(&LU.spitter_body);
  begin();
  ell(-0.24f, 0.5f, 0.16f, 0.13f, 0.12f, 0.12f, skin2, 5, 3);
  ell(0.24f, 0.5f, 0.16f, 0.13f, 0.12f, 0.12f, skin2, 5, 3);
  outline(0.02f);
  end(&LU.spitter_cheeks);
}

// PLACEHOLDER. GOLEM: blocks of grey regolith with glowing alien cracks; two heavy arms.
void build_golem(void) {
  const uint32_t rock = 0x8C8882, rock2 = 0x6E6A66, glow = 0x9AF5D8;
  begin();
  bbox(-0.45f, 0.75f, -0.32f, 0.45f, 1.7f, 0.32f, 0.08f, rock);
  bbox(-0.25f, 1.7f, -0.22f, 0.25f, 2.05f, 0.22f, 0.06f, rock2);
  for (int s = -1; s <= 1; s += 2) bbox((float)s * 0.32f - 0.14f, 0.0f, -0.18f, (float)s * 0.32f + 0.14f, 0.8f, 0.18f, 0.05f, rock2);
  outline(0.04f);
  unlit(true);
  bbox(-0.14f, 1.85f, 0.215f, -0.05f, 1.9f, 0.23f, 0.0f, glow);
  bbox(0.05f, 1.85f, 0.215f, 0.14f, 1.9f, 0.23f, 0.0f, glow);
  bbox(-0.03f, 0.95f, 0.315f, 0.03f, 1.5f, 0.33f, 0.0f, glow);
  unlit(false);
  skip_outline();
  end(&LU.golem_body);
  begin();
  bbox(-0.15f, -GOLEM_ARM, -0.15f, 0.15f, 0.1f, 0.15f, 0.05f, rock2);
  bbox(-0.2f, -GOLEM_ARM - 0.25f, -0.2f, 0.2f, -GOLEM_ARM + 0.05f, 0.2f, 0.06f, rock);
  outline(0.035f);
  end(&LU.golem_arm);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

void build_flea_elite(void) {          // PLACEHOLDER: a golden band on the abdomen
  begin();
  ell(0, 0.02f, -0.05f, 0.175f, 0.05f, 0.205f, 0xF2C230, 6, 2);
  end(&LU.trim_flea);
}

void build_mole_elite(void) {          // PLACEHOLDER: a miner's helmet with its lamp
  begin();
  ell(0, 0.52f, 0.36f, 0.2f, 0.1f, 0.18f, 0xF2C230, 6, 3);
  unlit(true);
  ball(0, 0.58f, 0.53f, 0.05f, 0xFFF4B0, 4, 2);
  unlit(false);
  end(&LU.trim_mole);
}

void build_golem_elite(void) {         // PLACEHOLDER: glowing shoulder stones
  begin();
  unlit(true);
  bbox(-0.55f, 1.6f, -0.2f, -0.3f, 1.8f, 0.2f, 0.03f, 0x9AF5D8);
  bbox(0.3f, 1.6f, -0.2f, 0.55f, 1.8f, 0.2f, 0.03f, 0x9AF5D8);
  unlit(false);
  end(&LU.trim_golem);
}

// --- monsters: poses -----------------------------------------------------------------------

// PLACEHOLDER. Flea: at the height of its hops (Monster::fly), the hind legs stretch as it rises.
void draw_flea(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const Xform root = scaled(at(m.pos.x, y, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&LU.flea_body, root, flash);
  const float kick = clampf((y - 0.55f) * 1.5f, 0.0f, 1.0f);
  for (int s = -1; s <= 1; s += 2) push(&LU.flea_leg, part(root, (float)s * 0.13f, 0.0f, -0.1f, -0.9f * kick), flash);
  if (m.elite) {
    push(&LU.trim_flea, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.1f, 0.15f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.7f * es, 1.0f, 0.7f * es)));
}

// PLACEHOLDER. Mole: under the ground only the mound that runs (it trembles before it springs out);
// out of it, the body.
void draw_mole(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  if (m.under) {
    const float shake = (m.state == luna::MOLE_MARK) ? 0.06f * d_sin((float)g.tick * 2.1f) : 0.0f;
    push(&LU.mole_mound, scaled(at(m.pos.x + shake, 0.0f, m.pos.z, m.yaw), es, es * (1.0f + 0.15f * d_sin((float)g.tick * 0.4f + (float)k)), es), flash);
    return;
  }
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.8f * rise * es, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&LU.mole_body, root, flash);
  if (m.elite) {
    push(&LU.trim_mole, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.72f, 0.0f)), xf_scale(1.0f, 1.0f, 1.0f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Spitter: the cheeks swell while it loads, the body jerks when it spits.
void draw_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float cheek = 0.4f;
  if (m.state == luna::SPIT_LOAD) {
    cheek = 0.4f + 0.8f * (1.0f - (float)m.state_t / 40.0f);
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 90;
  } else if (m.state == luna::SPIT_THROW) {
    cheek = 0.9f;
  }
  const float bob = 0.03f * d_sin(m.phase * 2.0f);
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.9f * rise * es + bob, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&LU.spitter_body, root, flash);
  push(&LU.spitter_cheeks, xf_mul(root, about(v3(0, 0.5f, 0.16f), xf_scale(cheek, cheek, cheek))), flash);
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Golem: swings its arms while it walks; to stomp it raises both and brings them down.
void draw_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float arm_r = d_sin(m.phase) * 0.4f, arm_l = -d_sin(m.phase) * 0.4f;
  if (m.state == 1 || (m.elite && m.el_act == luna::EM_WAVES && m.el_t < 48)) {
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
    arm_r = arm_l = -2.6f;
  } else if (m.state == 3) {
    arm_r = arm_l = -0.6f;
  }
  const Xform root = scaled(at(m.pos.x, m.pos.y - 2.0f * rise * es, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&LU.golem_body, root, flash);
  push(&LU.golem_arm, part(root, GOLEM_SH_X, GOLEM_SH_Y, 0.0f, arm_r), flash);
  push(&LU.golem_arm, part(root, -GOLEM_SH_X, GOLEM_SH_Y, 0.0f, arm_l), flash);
  if (m.elite) {
    push(&LU.trim_golem, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 2.05f, 0.0f)), xf_scale(1.5f, 1.5f, 1.5f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

}  // namespace look

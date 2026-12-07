// Venere (Venus, 0.9): the look of its creatures. The meshes and the poses of the four monsters (lava salamander,
// acid spitter, sulfur gnat, volcano turtle), the trims of their three mini-bosses (fire salamander, acid flower,
// mountain turtle) and the shots of the monsters (the drop of acid SK_ACID, the bubble of lava SK_MAGMA). The rows
// that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states shared with the rules in
// game/sim/worlds/venere.h.
//
// PLACEHOLDERS of the contract of Venus (docs/pianeti/venere.md, slice V1): simple shapes that show what the monster
// is doing (a salamander under the lava is its crest with a wake of bubbles; every move flashes while it winds up,
// as on the other planets). The final looks are written in this file.
#include "game/view/draw_int.h"
#include "game/view/level_mesh.h"
#include "game/sim/worlds/venere.h"

namespace look {

namespace {

// Venus's meshes (built by the functions below, freed with the models).
struct VenereMeshes {
  Mesh sala_body, sala_head, sala_throat, sala_crest;   // salamander: body with legs and tail (origin on the ground), head (pivot
                                                        // at the neck), the throat that swells, the crest seen over the lava
  Mesh acid_roots, acid_bulb;                           // acid spitter: the roots (origin on the ground), the bulb (origin at its base)
  Mesh gnat_body, gnat_wing;                            // gnat: the body (origin in its middle), one wing (hinge at the origin, along +X)
  Mesh turtle_shell, turtle_head, turtle_legs;          // turtle: the shell with its volcano (origin on the ground), head, legs
  Mesh trim_sala, trim_acid, trim_turtle;               // the mini-bosses' trims, on the body (the acid flower's: on the bulb)
  Mesh acid_drop, magma;                                // the shots: radius 1 (they are scaled by Shot::r)
};
VenereMeshes VE;

const float SALA_NECK_Y = 0.3f, SALA_NECK_Z = 0.32f;   // the salamander's head hangs from here (body coordinates)
const float ACID_BULB_Y = 0.42f;                       // the acid spitter's bulb stands on its roots here
const float TURTLE_HEAD_Y = 0.42f, TURTLE_HEAD_Z = 0.62f, TURTLE_CRATER_Y = 1.32f;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: venere.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PLACEHOLDER. SALAMANDRA DI LAVA: a long lizard of dark red rock with glowing orange cracks and yellow spots, four
// short legs and a thick tail; a wide head with small yellow eyes; the throat (orange) swells before the breath.
// Under the lava only its crest of dark spines shows.
void build_salamander(void) {
  const uint32_t skin = 0x8E2A1E, skin2 = 0xB4402A, glow = 0xFFA030, spot = 0xFFD45A, belly = 0x5A1A14;
  begin();
  ell(0, 0.26f, -0.05f, 0.2f, 0.16f, 0.36f, skin, 9, 5);                 // body
  ell(0, 0.2f, -0.05f, 0.17f, 0.1f, 0.3f, belly, 8, 3);                  // belly
  cone(v3(0, 0.24f, -0.36f), v3(0, -0.15f, -1.0f), 0.13f, 0.55f, skin2, 7);   // tail
  for (int s = -1; s <= 1; s += 2)
    for (int f = 0; f < 2; ++f) {                                        // four short legs
      const float z = f ? 0.15f : -0.2f;
      ell((float)s * 0.2f, 0.12f, z, 0.07f, 0.12f, 0.07f, skin2, 6, 3);
      ell((float)s * 0.25f, 0.03f, z + 0.04f, 0.08f, 0.035f, 0.1f, skin, 6, 2);
    }
  outline();
  unlit(true);
  for (int k = 0; k < 4; ++k) ball(0.08f * (float)((k & 1) * 2 - 1), 0.4f, 0.12f - 0.13f * (float)k, 0.035f, spot, 5, 2);   // spots
  for (int k = 0; k < 3; ++k) box_rot(v3(0.0f, 0.415f, -0.02f - 0.12f * (float)k), v3(0.12f, 0.008f, 0.012f), xf_rot_y(0.5f * (float)(k - 1)), glow);
  unlit(false);
  skip_outline();
  end(&VE.sala_body);
  begin();
  ell(0, 0.0f, 0.12f, 0.16f, 0.1f, 0.2f, skin, 8, 4);                    // head, from the neck forwards
  ell(0, -0.04f, 0.2f, 0.13f, 0.05f, 0.14f, belly, 7, 2);                 // jaw
  outline();
  eye(-0.09f, 0.07f, 0.2f, 0.04f, 0.022f, 0xFFE45C);
  eye(0.09f, 0.07f, 0.2f, 0.04f, 0.022f, 0xFFE45C);
  skip_outline();
  end(&VE.sala_head);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, 0xFF8A2A, 7, 4);                                    // the throat (radius 1: it is scaled)
  end(&VE.sala_throat);
  begin();
  for (int k = 0; k < 5; ++k) cone(v3(0, 0.0f, 0.3f - 0.15f * (float)k), v3(0, 1.0f, -0.4f), 0.06f, 0.2f - 0.02f * (float)k, 0x3A1612, 4);
  ell(0, 0.0f, 0.0f, 0.12f, 0.04f, 0.42f, skin, 7, 2);
  outline(0.02f);
  end(&VE.sala_crest);
}

// PLACEHOLDER. SPUTACIDO: a fleshy green bulb with purple veins on a tangle of five dark roots; a round mouth on top,
// ringed with teeth, two eyes on its front; it swells before it spits.
void build_acid_spitter(void) {
  const uint32_t root = 0x3E2A2A, root2 = 0x58403A, bulb = 0x6CC040, vein = 0x8A4AA0, mouth = 0x2A1A10, tooth = 0xF2EEDA;
  begin();
  for (int k = 0; k < 5; ++k) {
    const float a = D_TWO_PI * (float)k / 5.0f + 0.3f;
    const Vec3 top = v3(0.1f * d_cos(a), ACID_BULB_Y + 0.05f, 0.1f * d_sin(a)), knee = v3(0.3f * d_cos(a), 0.2f, 0.3f * d_sin(a));
    const Vec3 foot = v3(0.46f * d_cos(a), 0.0f, 0.46f * d_sin(a));
    tube(top, knee, 0.06f, (k & 1) ? root : root2, 5);
    tube(knee, foot, 0.05f, root, 5);
    ball(foot.x, 0.02f, foot.z, 0.06f, root2, 5, 2);
  }
  ell(0, ACID_BULB_Y - 0.02f, 0, 0.16f, 0.1f, 0.16f, root2, 7, 3);
  outline(0.025f);
  end(&VE.acid_roots);
  begin();
  ell(0, 0.3f, 0, 0.34f, 0.32f, 0.34f, bulb, 10, 6);                      // the bulb (origin at its base)
  outline();
  for (int k = 0; k < 4; ++k) {                                          // veins
    const float a = D_HALF_PI * (float)k + 0.6f;
    box_rot(v3(0.3f * d_cos(a), 0.3f, 0.3f * d_sin(a)), v3(0.02f, 0.2f, 0.02f), xf_mul(xf_rot_y(-a), xf_rot_z(0.2f)), vein);
  }
  ell(0, 0.6f, 0.02f, 0.15f, 0.05f, 0.15f, mouth, 8, 2);                  // the mouth on top
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    cone(v3(0.15f * d_cos(a), 0.6f, 0.02f + 0.15f * d_sin(a)), v3(-d_cos(a), 0.6f, -d_sin(a)), 0.025f, 0.07f, tooth, 3);
  }
  eye(-0.12f, 0.36f, 0.3f, 0.07f, 0.035f);
  eye(0.12f, 0.36f, 0.3f, 0.07f, 0.035f);
  skip_outline();
  end(&VE.acid_bulb);
}

// PLACEHOLDER. MOSCERINO DI ZOLFO: a fat little yellow fly with dark stripes, big red eyes, a stinger and four
// transparent-looking wings (light grey) that beat. The origin is in the middle of the body (Monster::fly).
void build_gnat(void) {
  const uint32_t body = 0xF2D23A, stripe = 0x4A3A1A, eye_c = 0xE8382A, leg = 0x3A2E1A;
  begin();
  ell(0, 0, -0.06f, 0.14f, 0.13f, 0.19f, body, 9, 5);                     // abdomen
  ell(0, 0.02f, 0.12f, 0.1f, 0.1f, 0.09f, body, 8, 4);                     // thorax and head
  cone(v3(0, -0.02f, -0.24f), v3(0, -0.2f, -1.0f), 0.04f, 0.12f, stripe, 5);   // stinger
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 3; ++k) tube(v3((float)s * 0.06f, -0.06f, 0.08f - 0.07f * (float)k), v3((float)s * 0.16f, -0.18f, 0.1f - 0.09f * (float)k), 0.012f, leg, 3);
  outline(0.02f);
  for (int k = 0; k < 2; ++k) ell(0, 0.0f, -0.08f - 0.08f * (float)k, 0.145f, 0.135f, 0.03f, stripe, 9, 2);   // stripes
  unlit(true);
  ell(-0.07f, 0.06f, 0.19f, 0.055f, 0.06f, 0.04f, eye_c, 6, 3);
  ell(0.07f, 0.06f, 0.19f, 0.055f, 0.06f, 0.04f, eye_c, 6, 3);
  unlit(false);
  shine(-0.08f, 0.09f, 0.225f, 0.014f);
  shine(0.06f, 0.09f, 0.225f, 0.014f);
  skip_outline();
  end(&VE.gnat_body);
  begin();
  ell(0.17f, 0.0f, 0.0f, 0.17f, 0.012f, 0.08f, 0xE6EEF2, 8, 2);
  outline(0.012f);
  end(&VE.gnat_wing);
}

// PLACEHOLDER. TARTARUGA VULCANO: a big turtle of grey-brown rock; its shell is a little volcano with a glowing
// crater on top and lava running down a crack; a wrinkled head and four thick legs.
void build_turtle(void) {
  const uint32_t shell = 0x5E4E46, shell2 = 0x4A3C36, skin = 0x8A7A62, lava = 0xFF7A1A, crater = 0x2A1A14;
  begin();
  ell(0, 0.42f, 0, 0.62f, 0.4f, 0.7f, shell, 10, 5);                      // the shell
  ell(0, 0.24f, 0, 0.66f, 0.1f, 0.74f, shell2, 10, 2);                     // its rim
  cyl(v3(0, 0.7f, -0.05f), v3(0, 1, 0), 0.3f, 0.12f, TURTLE_CRATER_Y - 0.7f, shell2, 7);   // the volcano
  outline(0.04f);
  ell(0, TURTLE_CRATER_Y, -0.05f, 0.11f, 0.02f, 0.11f, crater, 8, 2);
  unlit(true);
  ell(0, TURTLE_CRATER_Y + 0.005f, -0.05f, 0.08f, 0.02f, 0.08f, lava, 6, 2);   // the glow in the crater
  box_rot(v3(0.16f, 1.0f, 0.08f), v3(0.025f, 0.22f, 0.02f), xf_mul(xf_rot_y(0.5f), xf_rot_z(-0.5f)), lava);   // lava down a crack
  unlit(false);
  for (int k = 0; k < 6; ++k) {                                          // plates on the shell
    const float a = D_TWO_PI * (float)k / 6.0f;
    ell(0.42f * d_cos(a), 0.58f, 0.48f * d_sin(a), 0.16f, 0.06f, 0.16f, shell2, 5, 2);
  }
  skip_outline();
  end(&VE.turtle_shell);
  begin();
  ell(0, 0.0f, 0.1f, 0.17f, 0.14f, 0.2f, skin, 8, 5);
  outline(0.03f);
  eye(-0.09f, 0.06f, 0.24f, 0.045f, 0.025f);
  eye(0.09f, 0.06f, 0.24f, 0.045f, 0.025f);
  ell(0, -0.05f, 0.28f, 0.08f, 0.015f, 0.02f, 0x3A2A1E, 6, 2);
  skip_outline();
  end(&VE.turtle_head);
  begin();
  for (int s = -1; s <= 1; s += 2)
    for (int f = -1; f <= 1; f += 2) ell((float)s * 0.48f, 0.14f, (float)f * 0.44f, 0.14f, 0.16f, 0.15f, skin, 6, 3);
  outline(0.03f);
  end(&VE.turtle_legs);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

void build_salamander_elite(void) {    // PLACEHOLDER: golden spines along the back
  begin();
  for (int k = 0; k < 5; ++k) cone(v3(0, 0.38f, 0.22f - 0.14f * (float)k), v3(0, 1.0f, -0.3f), 0.045f, 0.16f, 0xF2C230, 4);
  end(&VE.trim_sala);
}

void build_acid_spitter_elite(void) {  // PLACEHOLDER: golden petals around the bulb (the acid flower)
  begin();
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    ell_rot(v3(0.34f * d_cos(a), 0.52f, 0.34f * d_sin(a)), v3(0.12f, 0.03f, 0.2f), xf_mul(xf_rot_y(D_HALF_PI - a), xf_rot_x(-0.5f)), 0xF2C230, 6, 2);
  }
  end(&VE.trim_acid);
}

void build_turtle_elite(void) {        // PLACEHOLDER: a golden rim round the shell and golden plates
  begin();
  torus(xf_translate(v3(0, 0.27f, 0)), 0.68f, 0.04f, 14, 3, 0xF2C230);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.5f;
    ell(0.45f * d_cos(a), 0.62f, 0.5f * d_sin(a), 0.12f, 0.05f, 0.12f, 0xF2C230, 6, 2);
  }
  end(&VE.trim_turtle);
}

// --- monsters: poses -----------------------------------------------------------------------

// PLACEHOLDER. Salamander: its tail swings as it runs; under the lava only its crest and the wake; the throat swells
// (flashing) while its sector fills, the head up and the mouth open in the flame. The fire salamander under the
// ground (EM_DIVE_UNDER) is a mound of ash that runs to its circle.
void draw_salamander(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  if (m.under) {
    push_lava_wake(g, m.pos, m.vx, m.vz, 0.5f * es, k);
    const float bob = 0.04f * d_sin(tk * 0.3f + (float)k);
    push(&VE.sala_crest, scaled(at(m.pos.x, HOT_SURFACE_Y + bob, m.pos.z, m.yaw), es, es, es), flash);
    return;
  }
  float pitch = 0.0f, throat = 0.0f, head = 0.1f * d_sin(m.phase * 2.0f);
  if (m.state == venere::SALA_PUFF) {
    const float u = m.elite ? clampf((float)m.el_t / (float)venere::FIRE_BREATH_WIND, 0.0f, 1.0f) : progress(m);
    throat = 0.6f + 0.6f * u;
    head = -0.2f * u;
    if (((m.elite ? m.el_t : m.state_t) >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == venere::SALA_BREATH) {
    throat = 0.5f;
    head = -0.35f;
    pitch = -0.05f;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 0.5f * rise * es, m.pos.z, m.yaw + 0.12f * d_sin(m.phase)), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&VE.sala_body, root, flash);
  const Xform neck = part(root, 0.0f, SALA_NECK_Y, SALA_NECK_Z, head);
  push(&VE.sala_head, neck, flash);
  if (throat > 0.0f) push(&VE.sala_throat, xf_mul(neck, xf_mul(xf_translate(v3(0, -0.07f, 0.12f)), xf_scale(0.09f * throat, 0.07f * throat, 0.1f * throat))));
  if (m.elite) {
    push(&VE.trim_sala, root, flash);
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0, 0.1f, 0.08f)), xf_scale(0.55f, 0.55f, 0.55f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Acid spitter: the bulb sways on its roots; it swells while it aims (flashing), squashes when it spits.
void draw_acid_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float swell = 1.0f, lean = 0.08f * d_sin(tk * 0.06f + (float)k);
  if (m.state == venere::ACID_AIM) {
    const float u = m.elite ? clampf((float)m.el_t / 36.0f, 0.0f, 1.0f) : progress(m);
    swell = 1.0f + 0.25f * u;
    lean = -0.2f * u;
    if (((m.elite ? m.el_t : m.state_t) >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == venere::ACID_SPIT) {
    const float u = m.elite ? clampf((float)(m.el_t - 36) / 24.0f, 0.0f, 1.0f) : progress(m);
    swell = 0.85f + 0.15f * u;
    lean = 0.25f * (1.0f - u);
  }
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.8f * rise * es, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&VE.acid_roots, root, flash);
  const Xform bulb = xf_mul(part(root, 0.0f, ACID_BULB_Y, 0.0f, lean), xf_scale(swell, swell * (2.0f - swell * 0.95f), swell));
  push(&VE.acid_bulb, bulb, flash);
  if (m.elite) {
    push(&VE.trim_acid, bulb, flash);
    push(&M.crown, xf_mul(bulb, xf_mul(xf_translate(v3(0, 0.66f, 0)), xf_scale(0.7f, 0.7f, 0.7f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Gnat: it bobs in the air with its wings beating fast.
void draw_gnat(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const Xform root = scaled(xf_mul(at(m.pos.x, y + 0.04f * d_sin(tk * 0.5f + (float)k), m.pos.z, m.yaw), xf_rot_x(0.15f)), sxz, sy, sxz);
  push(&VE.gnat_body, root, flash);
  const float beat = 0.6f * d_sin(tk * 2.6f + (float)k);
  for (int s = -1; s <= 1; s += 2)
    for (int w = 0; w < 2; ++w) {
      const Xform wing = xf_mul(root, xf_mul(xf_translate(v3((float)s * 0.06f, 0.1f, 0.06f - 0.1f * (float)w)),
                                             xf_mul(xf_rot_y(s > 0 ? -0.3f * (float)w : D_PI + 0.3f * (float)w), xf_rot_x((float)s * beat))));
      push(&VE.gnat_wing, wing, flash);
    }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.5f * es, 1.0f, 0.5f * es)));
}

// PLACEHOLDER. Turtle: it plods with its legs; the crater flashes and smokes before the eruption, the shell jumps
// with it. The mountain turtle closed in its shell (TURTLE_SHELL) hides head and legs; in its roll the shell turns.
void draw_turtle(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float lift = 0.0f, roll = 0.0f;
  bool hidden = false;
  if (m.state == venere::TURTLE_SMOKE) {
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
    sy *= 1.0f - 0.06f * progress(m);
  } else if (m.state == venere::TURTLE_ERUPT) {
    lift = 0.08f * (1.0f - progress(m));
  } else if (m.state == venere::TURTLE_SHELL) {
    hidden = true;
    if ((m.state_t >> 3) & 1) flash = flash ? flash : 60;
  } else if (m.state == venere::TURTLE_ROLL) {
    hidden = true;
    roll = m.el_run * 2.0f;
    if (m.state_t > 0 && ((m.state_t >> 2) & 1)) flash = flash ? flash : 110;
  }
  const Xform base = at(m.pos.x, m.pos.y - 1.2f * rise * es + lift * es + (hidden ? -0.12f * es : 0.0f), m.pos.z, m.yaw);
  const Xform root = scaled(xf_mul(base, about(v3(0, 0.45f, 0), xf_rot_x(roll))), sxz, sy, sxz);
  push(&VE.turtle_shell, root, flash);
  if (!hidden) {
    push(&VE.turtle_head, part(root, 0.0f, TURTLE_HEAD_Y, TURTLE_HEAD_Z + 0.03f * d_sin(m.phase), 0.1f * d_sin(tk * 0.05f + (float)k)), flash);
    push(&VE.turtle_legs, xf_mul(root, xf_translate(v3(0.0f, 0.02f * fabsf(d_sin(m.phase * 2.0f)), 0.0f))), flash);
  }
  if (m.elite) {
    push(&VE.trim_turtle, root, flash);
    if (!hidden) push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, TURTLE_CRATER_Y + 0.02f, -0.05f)), xf_scale(0.9f, 0.9f, 0.9f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// --- shots ---------------------------------------------------------------------------------------

// PLACEHOLDER: the drop of acid, a green drop with a lighter core; the bubble of lava, a glowing orange ball with
// dark spots of crust.
void build_acid_drop(void) {
  begin();
  ball(0, 0, 0, 1.0f, 0x7CD63A, 7, 4);
  cone(v3(0, 0, -0.6f), v3(0, 0, -1), 0.6f, 0.9f, 0x7CD63A, 6);
  outline(0.08f);
  unlit(true);
  ball(0.25f, 0.3f, 0.5f, 0.35f, 0xD8FF9A, 5, 3);
  unlit(false);
  end(&VE.acid_drop);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, 0xFF8A2A, 8, 5);
  unlit(false);
  for (int k = 0; k < 4; ++k) {
    const float a = 1.6f * (float)k;
    const Vec3 n = normalize(v3(d_cos(a), 0.4f * d_sin(2.1f * (float)k), d_sin(a)));
    ell_rot(n * 0.95f, v3(0.32f, 0.08f, 0.32f), xf_align_y(n), 0x4A2A1E, 5, 2);
  }
  end(&VE.magma);
}

void draw_acid_drop(const Game& g, const Shot& s) {
  const float k = 0.3f * s.r;
  const float l = length(s.vel);
  const float yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  const float pitch = l > 0.1f ? -d_atan2(s.vel.y, sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z)) : 0.0f;
  push(&VE.acid_drop, xf_mul(at(s.pos, yaw), xf_mul(xf_rot_x(pitch), xf_scale(k, k, k))));
}

void draw_magma(const Game& g, const Shot& s) {
  const float k = 0.32f * s.r * (1.0f + 0.08f * d_sin((float)s.life * 0.7f)), spin = (float)s.life * 0.12f;
  push(&VE.magma, xf_mul(at(s.pos, s.yaw + spin), xf_mul(xf_rot_x(spin), xf_scale(k, k, k))));
  push(&M.glow[PC_FIRE], scaled(at(s.pos, 0.0f), 2.6f * k, 2.6f * k, 2.6f * k));
}

}  // namespace look

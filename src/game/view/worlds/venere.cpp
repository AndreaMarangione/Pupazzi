// Venere (Venus, 0.9): the look of its creatures. The meshes and the poses of the four monsters (lava salamander,
// acid spitter, sulfur gnat, volcano turtle), the trims of their three mini-bosses (fire salamander, acid flower,
// mountain turtle) and the shots of the monsters (the drop of acid SK_ACID, the bubble of lava SK_MAGMA, also the
// dragon's). The rows that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states shared with
// the rules in game/sim/worlds/venere.h (what each field means for each monster: the head of
// game/sim/worlds/venere.cpp).
//
// Seen from the play camera they must read at a glance on the brown basalt of Venus, on its orange lava and on its
// green acid: each has its own colour and its own shape from above, with the dark outline of the other planets. The
// salamander is a long charcoal lizard spotted with glowing orange, with a crest of dark spines tipped with fire, big
// yellow eyes on top of a flat head and a throat that glows (under the lava only its crest and its eyes show); the
// acid spitter a fat green bulb with purple veins on a tangle of dark roots, with a purple mouth on top and two slit
// eyes; the sulfur gnat a small fat yellow fly with dark stripes, big red eyes and wings that buzz; the volcano turtle
// a stocky grey-olive turtle whose shell of basalt plates is a little volcano, with lava running down it. Every move
// is shown before it lands, as on the other planets: the salamander's throat swells, the spitter's bulb swells, the
// gnat tilts forward to dart in, the volcano smokes and glows; all of them flash while they wind up.
//   The mini-bosses: the fire salamander burns along its back; the acid flower opens a ring of magenta petals round its
// bulb (wide open, its mouth to the sky, in its rain); the mountain turtle carries a taller volcano frosted with the
// "metal snow" of Maxwell Montes.
//   The drop of acid is a bright lime drop with a thick dark outline and a white shine (it reads on the lava and on the
// acid alike); the bubble of lava a glowing ball with dark plates of crust and the same outline.
#include "game/view/draw_int.h"
#include "game/view/level_mesh.h"
#include "game/sim/worlds/venere.h"

namespace look {

namespace {

// Pivots of the parts (body coordinates, front +Z, origin on the ground). The salamander's head hangs from its neck
// (SALA_NECK_*), its jaw from the hinge under the head (SALA_JAW_*), its legs from the hips (SALA_HIP_*: x to the
// side, z front and back), its tail from the root of the tail (SALA_TAIL_*). The spitter's bulb stands on its roots at
// ACID_BULB_Y, its mouth is on top of the bulb (ACID_MOUTH_Y over the bulb's base). The gnat's origin is the middle of
// its body (Monster::fly), its wings hinge at GNAT_WING_*. The turtle's head hangs from TURTLE_HEAD_*, its legs from
// TURTLE_HIP_*, the crater is TURTLE_CRATER_Y high.
const float SALA_NECK_Y = 0.27f, SALA_NECK_Z = 0.34f, SALA_JAW_Y = -0.04f, SALA_JAW_Z = 0.05f;
const float SALA_HIP_X = 0.17f, SALA_HIP_Y = 0.2f, SALA_HIP_ZF = 0.2f, SALA_HIP_ZB = -0.2f;
const float SALA_TAIL_Y = 0.22f, SALA_TAIL_Z = -0.32f;
const float ACID_BULB_Y = 0.36f, ACID_MOUTH_Y = 0.62f;
const float GNAT_WING_Y = 0.09f, GNAT_WING_Z = 0.05f;
const float TURTLE_HEAD_Y = 0.36f, TURTLE_HEAD_Z = 0.58f, TURTLE_CRATER_Y = 1.28f;
const float TURTLE_HIP_X = 0.48f, TURTLE_HIP_Y = 0.28f, TURTLE_HIP_Z = 0.36f;

// Colours.
const uint32_t SAL_SKIN = 0x302428, SAL_SKIN2 = 0x4A3430, SAL_BELLY = 0xE8742A, SAL_SPOT = 0xFFB43A, SAL_SPOT2 = 0xFFE070;
const uint32_t SAL_CREST = 0x7A2418, SAL_TIP = 0xFF8A2A, SAL_EYE = 0xFFE45C, SAL_PUPIL = 0x1A1014, SAL_MOUTH = 0xB8281E;
const uint32_t SAL_THROAT = 0xFF8A2A, SAL_ASH = 0x5E5250, SAL_ASH2 = 0x7A6E68;
const uint32_t ACI_BULB = 0x5DAA3A, ACI_BULB2 = 0x9CD84E, ACI_VEIN = 0x7A3E8E, ACI_MOUTH = 0x6E1E3E, ACI_LIP = 0xB04478;
const uint32_t ACI_TOOTH = 0xF4F0DC, ACI_ROOT = 0x4A3428, ACI_ROOT2 = 0x6A4A36, ACI_LEAF = 0x3E7A2E, ACI_DROP = 0xC8FF5A;
const uint32_t ACI_EYE = 0xF4F070, ACI_PETAL = 0xE05AB0, ACI_PETAL2 = 0xFFC2E6;
const uint32_t GNA_BODY = 0xF5D63A, GNA_BODY2 = 0xE8B828, GNA_STRIPE = 0x3A2E1A, GNA_EYE = 0xE8382A, GNA_WING = 0xEAF4FF, GNA_LEG = 0x3A2E1A;
const uint32_t TUR_SHELL = 0x4E4248, TUR_PLATE = 0x6A5C5E, TUR_SKIN = 0x8A8466, TUR_SKIN2 = 0x6E6A50, TUR_BEAK = 0x3A2E26;
const uint32_t TUR_LAVA = 0xFF8A1A, TUR_LAVA2 = 0xFFD050, TUR_CRATER = 0x2A1E1A, TUR_SNOW = 0xDDE4EE, TUR_SMOKE = 0xD2CCC8;
const uint32_t GOLD = 0xF2C230, GOLD_INK = 0x5A3A08, FLAME = 0xFF9A2A, FLAME2 = 0xFFE070;

// Venus's meshes (built by the functions below, freed with the models).
struct VenereMeshes {
  Mesh sala_body, sala_head, sala_jaw, sala_throat, sala_leg[2], sala_tail;   // salamander: body (origin on the ground), head
                                                        // (pivot at the neck), jaw (pivot at its hinge), the throat that swells (radius
                                                        // 1: it is scaled), a leg (left, right: pivot at the hip), the tail (pivot at its root)
  Mesh sala_crest, sala_peek, sala_mound;               // the crest of spines (body frame), the eyes and the back seen over the lava, the
                                                        // mound of ash of the fire salamander under the ground
  Mesh acid_roots[2], acid_bulb, acid_mouth, acid_drip; // acid spitter: roots in two sets (they step in turn), the bulb (origin at its
                                                        // base), its mouth (it opens), a drop hanging from the mouth
  Mesh gnat_body, gnat_wing;                            // gnat: the body (origin in its middle), one wing (hinge at the origin, along +X)
  Mesh turtle_shell, turtle_head, turtle_leg, turtle_puff;   // turtle: the shell with its volcano (origin on the ground), head (pivot
                                                        // at the neck), a leg (pivot at the hip), a puff of smoke (radius 1: it is scaled)
  Mesh trim_sala, trim_petals, trim_turtle;             // the mini-bosses' trims: the flames of the fire salamander (body frame), the
                                                        // petals of the acid flower (bulb frame), the big volcano of the mountain turtle
  Mesh acid_drop, magma;                                // the shots: radius 1 (they are scaled by Shot::r)
};
VenereMeshes VE;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: venere.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
// Flashing while it winds up, as on the other planets (every four frames, unless the hit flashes it).
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

// One leg of the salamander from its hip (side sx): a short thick leg out and down to the splayed foot, flat on the
// ground (SALA_HIP_Y under the hip).
void sala_leg(float sx) {
  const Vec3 foot = v3(sx * 0.17f, -SALA_HIP_Y + 0.04f, 0.04f);
  tube(v3(0, 0.02f, 0), foot, 0.062f, SAL_SKIN2, 4);
  ell(foot.x + sx * 0.01f, foot.y - 0.01f, foot.z + 0.03f, 0.075f, 0.03f, 0.085f, SAL_SKIN, 4, 2);
}

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// SALAMANDRA DI LAVA (the runner): a long charcoal lizard as big as a dog, with an orange belly, glowing orange and
// yellow spots on its back, a crest of dark spines tipped with fire, a thick tail; a wide flat head with two big
// yellow eyes on top (slit pupils), a jaw that opens on a red mouth, a throat that swells and glows before its breath.
// Under the lava only its crest and the top of its head show, with the eyes.
void build_salamander(void) {
  begin();
  ell(0, 0.25f, -0.04f, 0.22f, 0.13f, 0.34f, SAL_SKIN, 8, 4);             // body
  ell(0, 0.26f, 0.22f, 0.16f, 0.11f, 0.16f, SAL_SKIN, 6, 4);              // shoulders
  ell(0, 0.18f, -0.02f, 0.18f, 0.07f, 0.3f, SAL_BELLY, 7, 3);             // belly
  outline();
  unlit(true);
  static const float SPOTS[5][3] = { { -0.1f, 0.34f, 0.12f }, { 0.11f, 0.34f, 0.0f }, { -0.12f, 0.32f, -0.13f }, { 0.1f, 0.32f, -0.24f },
                                     { 0.09f, 0.31f, 0.25f } };
  for (int k = 0; k < 5; ++k) ell(SPOTS[k][0], SPOTS[k][1], SPOTS[k][2], 0.05f, 0.02f, 0.055f, (k & 1) ? SAL_SPOT2 : SAL_SPOT, 4, 2);
  unlit(false);
  skip_outline();
  end(&VE.sala_body);
  begin();                                                                // the crest: spines along the back, tipped with fire
  for (int k = 0; k < 5; ++k) {
    const float z = 0.3f - 0.14f * (float)k, h = 0.14f - 0.015f * (float)k;
    cone(v3(0, 0.35f - 0.01f * (float)k, z), v3(0, 1.0f, -0.35f), 0.055f, h, SAL_CREST, 4);
  }
  outline(0.022f);
  unlit(true);
  for (int k = 0; k < 5; ++k) {
    const float z = 0.3f - 0.14f * (float)k, h = 0.14f - 0.015f * (float)k;
    cone(v3(0, 0.35f - 0.01f * (float)k + h * 0.6f, z - h * 0.21f), v3(0, 1.0f, -0.35f), 0.026f, h * 0.48f, SAL_TIP, 3);
  }
  unlit(false);
  skip_outline();
  end(&VE.sala_crest);
  begin();                                                                // head (neck frame): wide and flat, eyes on top
  ell(0, 0.02f, 0.13f, 0.17f, 0.085f, 0.19f, SAL_SKIN, 6, 4);
  ell(0, 0.0f, 0.27f, 0.13f, 0.055f, 0.1f, SAL_SKIN2, 6, 3);
  outline();
  for (int s = -1; s <= 1; s += 2) {
    unlit(true);
    ell((float)s * 0.095f, 0.085f, 0.13f, 0.055f, 0.05f, 0.05f, SAL_EYE, 6, 3);   // big yellow eyes, slit pupils
    unlit(false);
    ell((float)s * 0.098f, 0.1f, 0.172f, 0.011f, 0.038f, 0.01f, SAL_PUPIL, 4, 2);
    shine((float)s * 0.095f - 0.018f, 0.12f, 0.17f, 0.012f);
  }
  skip_outline();
  end(&VE.sala_head);
  begin();                                                                // jaw (hinge frame): the lower jaw, the red mouth inside
  ell(0, -0.02f, 0.14f, 0.12f, 0.04f, 0.15f, SAL_SKIN2, 6, 3);
  outline(0.022f);
  unlit(true);
  ell(0, 0.01f, 0.16f, 0.09f, 0.015f, 0.11f, SAL_MOUTH, 5, 2);
  unlit(false);
  skip_outline();
  end(&VE.sala_jaw);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, SAL_THROAT, 6, 3);                                  // the throat (radius 1: it is scaled)
  ball(0.2f, 0.3f, 0.6f, 0.45f, SAL_SPOT2, 4, 2);                         // ...its glow
  unlit(false);
  end(&VE.sala_throat);
  for (int side = 0; side < 2; ++side) {
    begin();
    sala_leg(side ? 1.0f : -1.0f);
    outline(0.02f);
    end(&VE.sala_leg[side]);
  }
  begin();                                                                // tail (root frame): two pieces tapering, glowing tip
  cyl(v3(0, 0, 0), v3(0, -0.12f, -1.0f), 0.12f, 0.07f, 0.34f, SAL_SKIN, 5);
  cone(v3(0, -0.04f, -0.33f), v3(0, -0.1f, -1.0f), 0.07f, 0.32f, SAL_SKIN, 5);
  outline(0.022f);
  unlit(true);
  ell(0, -0.03f, -0.28f, 0.03f, 0.03f, 0.05f, SAL_SPOT, 4, 2);
  unlit(false);
  skip_outline();
  end(&VE.sala_tail);
  begin();                                                                // over the lava: the top of the head with its eyes
  ell(0, 0.0f, 0.0f, 0.15f, 0.05f, 0.2f, SAL_SKIN, 6, 3);
  ell(-0.085f, 0.04f, 0.05f, 0.055f, 0.045f, 0.055f, SAL_SKIN, 5, 3);
  ell(0.085f, 0.04f, 0.05f, 0.055f, 0.045f, 0.055f, SAL_SKIN, 5, 3);
  outline(0.022f);
  unlit(true);
  ell(-0.09f, 0.065f, 0.075f, 0.04f, 0.035f, 0.03f, SAL_EYE, 5, 2);
  ell(0.09f, 0.065f, 0.075f, 0.04f, 0.035f, 0.03f, SAL_EYE, 5, 2);
  unlit(false);
  ell(-0.09f, 0.068f, 0.1f, 0.008f, 0.025f, 0.006f, SAL_PUPIL, 4, 2);
  ell(0.09f, 0.068f, 0.1f, 0.008f, 0.025f, 0.006f, SAL_PUPIL, 4, 2);
  skip_outline();
  end(&VE.sala_peek);
  begin();                                                                // the mound of ash, with cracks that glow
  ell(0, 0.0f, -0.02f, 0.42f, 0.22f, 0.5f, SAL_ASH, 7, 3);
  ell(0, 0.12f, -0.08f, 0.12f, 0.16f, 0.34f, SAL_ASH2, 5, 3);
  outline(0.025f);
  unlit(true);
  for (int k = 0; k < 3; ++k)
    box_rot(v3(0.12f * (float)(k - 1), 0.2f, 0.15f - 0.12f * (float)k), v3(0.1f, 0.012f, 0.014f), xf_rot_y(0.6f * (float)(k - 1)), SAL_SPOT);
  unlit(false);
  skip_outline();
  end(&VE.sala_mound);
}

// SPUTACIDO (the shooter): a fat fleshy bulb, green with a paler belly and purple veins, on a tangle of five dark roots
// (in two sets: they step in turn as it creeps), three leaves at its foot; on top a purple mouth ringed with teeth
// (it opens to spit), a drop of acid always hanging from it; two yellow slit eyes on its front.
void build_acid_spitter(void) {
  for (int set = 0; set < 2; ++set) {
    begin();
    for (int k = set; k < 5; k += 2) {                                    // arched roots: up out of the knot, then down to the ground
      const float a = D_TWO_PI * (float)k / 5.0f + 0.3f, ca = d_cos(a), sa = d_sin(a);
      const Vec3 top = v3(0.12f * ca, ACID_BULB_Y - 0.02f, 0.12f * sa), knee = v3(0.32f * ca, 0.3f, 0.32f * sa), foot = v3(0.5f * ca, 0.0f, 0.5f * sa);
      tube(top, knee, 0.065f, (k & 1) ? ACI_ROOT : ACI_ROOT2, 4);
      tube(knee, foot, 0.05f, ACI_ROOT, 4);
      ell(foot.x, 0.02f, foot.z, 0.07f, 0.03f, 0.07f, ACI_ROOT2, 4, 2);
    }
    if (set == 0) {
      ell(0, ACID_BULB_Y - 0.05f, 0, 0.17f, 0.09f, 0.17f, ACI_ROOT2, 6, 3);   // the knot the roots come out of
      for (int l = 0; l < 3; ++l) {                                            // three leaves at its foot
        const float a = D_TWO_PI * (float)l / 3.0f + 0.9f;
        ell_rot(v3(0.24f * d_cos(a), 0.22f, 0.24f * d_sin(a)), v3(0.07f, 0.02f, 0.18f), xf_mul(xf_rot_y(D_HALF_PI - a), xf_rot_x(-0.35f)), ACI_LEAF, 5, 2);
      }
    }
    outline(0.022f);
    end(&VE.acid_roots[set]);
  }
  begin();                                                                // the bulb (origin at its base)
  ell(0, 0.28f, 0, 0.33f, 0.3f, 0.33f, ACI_BULB, 9, 5);
  ell(0, 0.24f, 0.13f, 0.22f, 0.2f, 0.21f, ACI_BULB2, 7, 4);             // the paler belly, in front
  outline();
  for (int k = 0; k < 3; ++k) {                                           // veins running up the sides and the back
    const float a = 2.1f * (float)k + 2.2f;
    box_rot(v3(0.3f * d_cos(a), 0.3f, 0.3f * d_sin(a)), v3(0.018f, 0.16f, 0.018f), xf_mul(xf_rot_y(-a), xf_rot_z(0.25f)), ACI_VEIN);
  }
  for (int s = -1; s <= 1; s += 2) {                                      // two slit eyes on its front
    ell((float)s * 0.11f, 0.38f, 0.28f, 0.062f, 0.05f, 0.03f, ACI_EYE, 6, 3);
    ell((float)s * 0.11f, 0.38f, 0.305f, 0.012f, 0.042f, 0.008f, SAL_PUPIL, 4, 2);
    shine((float)s * 0.11f - 0.02f, 0.405f, 0.305f, 0.011f);
    box_rot(v3((float)s * 0.11f, 0.44f, 0.27f), v3(0.065f, 0.014f, 0.016f), xf_rot_z((float)s * -0.35f), ACI_VEIN);   // grumpy brows
  }
  skip_outline();
  end(&VE.acid_bulb);
  begin();                                                                // the mouth (its middle on top of the bulb)
  torus(xf_identity(), 0.12f, 0.042f, 7, 3, ACI_LIP);
  outline(0.02f);
  ell(0, -0.01f, 0, 0.1f, 0.03f, 0.1f, ACI_MOUTH, 6, 2);
  for (int k = 0; k < 5; ++k) {                                           // teeth all round, pointing in and up
    const float a = D_TWO_PI * ((float)k + 0.5f) / 5.0f;
    cone(v3(0.1f * d_cos(a), 0.01f, 0.1f * d_sin(a)), v3(-d_cos(a), 0.7f, -d_sin(a)), 0.022f, 0.06f, ACI_TOOTH, 3);
  }
  skip_outline();
  end(&VE.acid_mouth);
  begin();                                                                // a drop of acid hanging from the lip
  unlit(true);
  ball(0, -0.04f, 0, 0.045f, ACI_DROP, 5, 3);
  cone(v3(0, -0.02f, 0), v3(0, 1, 0), 0.03f, 0.05f, ACI_DROP, 4);
  unlit(false);
  end(&VE.acid_drip);
}

// MOSCERINO DI ZOLFO (the swarm): a small fat yellow fly, a round striped abdomen, its thorax and head, two big red
// eyes, a dark stinger, six thin legs; four pale wings that buzz. The origin is in the middle of its body
// (Monster::fly).
void build_gnat(void) {
  begin();
  ell(0, -0.01f, -0.09f, 0.13f, 0.12f, 0.16f, GNA_BODY, 8, 4);            // abdomen
  ell(0, 0.01f, 0.07f, 0.09f, 0.085f, 0.08f, GNA_BODY2, 7, 4);            // thorax
  ell(0, 0.0f, 0.17f, 0.075f, 0.07f, 0.065f, GNA_BODY, 7, 4);             // head
  cone(v3(0, -0.03f, -0.23f), v3(0, -0.25f, -1.0f), 0.04f, 0.11f, GNA_STRIPE, 5);   // stinger
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 3; ++k)
      tube(v3((float)s * 0.05f, -0.05f, 0.1f - 0.06f * (float)k), v3((float)s * 0.14f, -0.17f, 0.12f - 0.08f * (float)k), 0.012f, GNA_LEG, 3);
  outline(0.022f);
  for (int k = 0; k < 2; ++k) ell(0, -0.005f, -0.06f - 0.09f * (float)k, 0.133f, 0.123f, 0.028f, GNA_STRIPE, 8, 2);   // stripes
  unlit(true);
  for (int s = -1; s <= 1; s += 2) ell((float)s * 0.055f, 0.03f, 0.2f, 0.048f, 0.055f, 0.04f, GNA_EYE, 6, 3);   // big red eyes
  unlit(false);
  shine(-0.07f, 0.06f, 0.235f, 0.013f);
  shine(0.04f, 0.06f, 0.235f, 0.013f);
  for (int s = -1; s <= 1; s += 2)                                        // two little feelers
    tube(v3((float)s * 0.025f, 0.05f, 0.22f), v3((float)s * 0.06f, 0.13f, 0.27f), 0.009f, GNA_LEG, 3);
  skip_outline();
  end(&VE.gnat_body);
  begin();                                                                // a wing (hinge at the origin, along +X)
  ell(0.15f, 0.0f, -0.02f, 0.15f, 0.01f, 0.07f, GNA_WING, 7, 2);
  outline(0.012f, 0x6A7A88);
  end(&VE.gnat_wing);
}

// TARTARUGA VULCANO (the big one): a stocky turtle with grey-olive skin; its shell of basalt plates rises into a
// little volcano, with a glowing crater on top and lava running down its sides; a beaked head with heavy brows and
// small eyes; four thick legs with blunt claws.
void build_turtle(void) {
  begin();
  ell(0, 0.42f, -0.04f, 0.6f, 0.36f, 0.64f, TUR_SHELL, 10, 5);            // the shell
  ell(0, 0.22f, -0.04f, 0.64f, 0.09f, 0.68f, TUR_PLATE, 9, 2);            // its rim
  cyl(v3(0, 0.6f, -0.08f), v3(0, 1, 0), 0.32f, 0.12f, TURTLE_CRATER_Y - 0.6f, TUR_SHELL, 8);   // the volcano
  cone(v3(0, 0.25f, -0.62f), v3(0, -0.2f, -1.0f), 0.08f, 0.16f, TUR_SKIN2, 4);                  // the little tail
  outline(0.035f);
  for (int k = 0; k < 5; ++k) {                                           // plates on the shell
    const float a = D_TWO_PI * (float)k / 5.0f + 0.3f;
    ell_rot(v3(0.44f * d_sin(a), 0.54f, 0.46f * d_cos(a) - 0.04f), v3(0.17f, 0.05f, 0.17f), xf_rot_x(0.5f * d_cos(a)), TUR_PLATE, 5, 2);
  }
  ell(0, TURTLE_CRATER_Y - 0.005f, -0.08f, 0.12f, 0.03f, 0.12f, TUR_CRATER, 7, 2);   // the crater
  unlit(true);
  ell(0, TURTLE_CRATER_Y + 0.008f, -0.08f, 0.09f, 0.02f, 0.09f, TUR_LAVA2, 6, 2);    // the lava in it
  for (int k = 0; k < 3; ++k) {                                           // lava running down the volcano and the shell
    const float a = 2.1f * (float)k + 0.4f, ca = d_cos(a), sa = d_sin(a);
    box_rot(v3(0.2f * sa, 0.96f, 0.2f * ca - 0.08f), v3(0.042f, 0.24f, 0.024f), xf_mul(xf_rot_y(a), xf_rot_x(0.38f)), TUR_LAVA);
    box_rot(v3(0.41f * sa, 0.62f, 0.41f * ca - 0.08f), v3(0.036f, 0.13f, 0.022f), xf_mul(xf_rot_y(a), xf_rot_x(0.95f)), TUR_LAVA);
  }
  unlit(false);
  skip_outline();
  end(&VE.turtle_shell);
  begin();                                                                // head (neck frame): big, with a hooked beak
  ell(0, 0.0f, 0.14f, 0.19f, 0.15f, 0.22f, TUR_SKIN, 7, 4);
  cone(v3(0, -0.03f, 0.3f), v3(0, -0.4f, 1.0f), 0.09f, 0.11f, TUR_BEAK, 5);
  outline(0.03f);
  for (int s = -1; s <= 1; s += 2) {
    ell((float)s * 0.09f, 0.08f, 0.29f, 0.045f, 0.05f, 0.03f, 0xFFFFFF, 5, 3);   // small eyes under heavy brows
    ell((float)s * 0.09f, 0.075f, 0.31f, 0.022f, 0.026f, 0.012f, SAL_PUPIL, 4, 2);
    box_rot(v3((float)s * 0.09f, 0.13f, 0.29f), v3(0.065f, 0.02f, 0.022f), xf_rot_z((float)s * -0.25f), TUR_SKIN2);
  }
  skip_outline();
  end(&VE.turtle_head);
  begin();                                                                // a leg (hip frame), thick, with blunt claws
  ell(0, -0.1f, 0.03f, 0.14f, 0.17f, 0.14f, TUR_SKIN, 5, 3);
  outline(0.03f);
  for (int k = 0; k < 2; ++k) ell(0.06f * (float)(2 * k - 1), -TURTLE_HIP_Y + 0.02f, 0.15f, 0.035f, 0.025f, 0.035f, TUR_PLATE, 4, 2);
  skip_outline();
  end(&VE.turtle_leg);
  begin();                                                                // a puff of smoke, round and pale (as the capsule's)
  ball(0, 0, 0, 1.0f, TUR_SMOKE, 7, 4);
  end(&VE.turtle_puff);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

// Fire salamander: flames all along its back, tongues of fire round its spines (they flicker: the drawing scales them).
void build_salamander_elite(void) {
  begin();
  unlit(true);
  for (int k = 0; k < 4; ++k) {
    const float z = 0.24f - 0.15f * (float)k, h = 0.26f - 0.03f * (float)k;
    cone(v3(0.07f * (float)((k & 1) * 2 - 1), 0.33f, z), v3(0.15f * (float)((k & 1) * 2 - 1), 1.0f, -0.4f), 0.075f, h, FLAME, 4);
    cone(v3(0.06f * (float)((k & 1) * 2 - 1), 0.34f, z), v3(0.12f * (float)((k & 1) * 2 - 1), 1.0f, -0.4f), 0.04f, h * 0.7f, FLAME2, 3);
  }
  unlit(false);
  end(&VE.trim_sala);
}

// Acid flower: a ring of six magenta petals with pale tips round the bulb, under its mouth (they open wide in its rain:
// the drawing spreads them).
void build_acid_spitter_elite(void) {
  begin();
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f + 0.26f, ca = d_cos(a), sa = d_sin(a);
    ell_rot(v3(0.33f * ca, 0.52f, 0.33f * sa), v3(0.12f, 0.025f, 0.21f), xf_mul(xf_rot_y(D_HALF_PI - a), xf_rot_x(-0.55f)), ACI_PETAL, 5, 2);
  }
  outline(0.018f, 0x5A1A40);
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f + 0.26f, ca = d_cos(a), sa = d_sin(a);
    ell_rot(v3(0.45f * ca, 0.6f, 0.45f * sa), v3(0.06f, 0.02f, 0.07f), xf_mul(xf_rot_y(D_HALF_PI - a), xf_rot_x(-0.55f)), ACI_PETAL2, 3, 2);
  }
  skip_outline();
  end(&VE.trim_petals);
}

// Mountain turtle: a taller volcano on its shell, its peak frosted with the metal snow of Maxwell Montes, and more lava
// running down it.
void build_turtle_elite(void) {
  begin();
  cyl(v3(0, TURTLE_CRATER_Y - 0.06f, -0.05f), v3(0, 1, 0), 0.16f, 0.1f, 0.3f, TUR_SHELL, 7);
  outline(0.035f);
  unlit(true);
  ell(0, TURTLE_CRATER_Y + 0.25f, -0.05f, 0.075f, 0.02f, 0.075f, TUR_LAVA2, 6, 2);
  for (int k = 0; k < 3; ++k) {                                           // the metal snow on the peak, glittering
    const float a = 2.1f * (float)k + 1.4f;
    ell(0.12f * d_sin(a), TURTLE_CRATER_Y + 0.16f, 0.12f * d_cos(a) - 0.05f, 0.05f, 0.03f, 0.05f, TUR_SNOW, 4, 2);
  }
  for (int k = 0; k < 2; ++k) {
    const float a = 2.6f * (float)k + 1.4f;
    box_rot(v3(0.15f * d_sin(a), TURTLE_CRATER_Y + 0.08f, 0.15f * d_cos(a) - 0.05f), v3(0.022f, 0.14f, 0.02f), xf_mul(xf_rot_y(a), xf_rot_x(0.3f)), TUR_LAVA);
  }
  unlit(false);
  skip_outline();
  end(&VE.trim_turtle);
}

// --- monsters: poses -----------------------------------------------------------------------

// Salamander: its legs step in turn as it runs (the diagonal ones together), its body and tail swing, the head bobs.
// Winding up its breath it stops, raises its head and its throat swells, glowing and flashing; in the flame the head
// lunges, the jaw wide open. Under the lava only its crest and its eyes over the wake of bubbles; the fire salamander
// under the ground a mound of ash running to its circle. Just out of the lava it shakes itself (the first moment).
void draw_salamander(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  if (m.under) {
    int cx, cz;
    const bool lava = level_cell(&g.L, m.pos.x, m.pos.z, &cx, &cz) && g.L.cell[cz][cx] == C_LAVA;
    if (!lava) {                                           // (the fire salamander under the ground)
      const float bob = 1.0f + 0.12f * d_sin(tk * 0.5f + (float)k);
      push(&VE.sala_mound, scaled(at(m.pos.x, 0.0f, m.pos.z, m.yaw), es, es * bob, es), flash);
      return;
    }
    push_lava_wake(g, m.pos, m.vx, m.vz, 0.55f * es, k);
    const float bob = 0.03f * d_sin(tk * 0.3f + (float)k), y = HOT_SURFACE_Y - 0.33f * es + bob;
    const Xform root = scaled(at(m.pos.x, y, m.pos.z, m.yaw), es, es, es);
    push(&VE.sala_crest, root, flash);
    push(&VE.sala_peek, xf_mul(root, xf_translate(v3(0.0f, 0.31f, SALA_NECK_Z + 0.1f))), flash);
    return;
  }
  const float step = d_sin(m.phase * 2.0f), run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 2.0f, 0.0f, 1.0f);
  float pitch = 0.0f, head = 0.08f * d_sin(m.phase * 2.0f + 0.5f), jaw = 0.0f, throat = 0.0f, sway = 0.12f * step * run, lift = 0.0f;
  if (m.state == venere::SALA_PUFF) {
    const float u = smooth01(progress(m) * 1.4f);
    throat = 0.45f + 0.75f * u + 0.05f * d_sin(tk * 1.3f);
    head = -0.35f * u;
    pitch = -0.12f * u;
    jaw = 0.15f * u;
    sway = 0.0f;
    flash = wind_flash(flash, m.state_t, 110);
  } else if (m.state == venere::SALA_BREATH) {
    const float u = progress(m);
    throat = 0.9f * (1.0f - u) + 0.3f;
    head = 0.12f;
    pitch = 0.06f;
    jaw = 0.75f;
    sway = 0.0f;
    lift = 0.0f;
  } else if (m.state == venere::SALA_REST && m.windup > 0) {
    const float u = progress(m);
    sway = 0.2f * d_sin(tk * 1.1f) * (1.0f - u);           // shaking itself
    jaw = 0.1f * (1.0f - u);
  }
  const float y = m.pos.y - 0.45f * rise * es + lift;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw + sway), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&VE.sala_body, root, flash);
  push(&VE.sala_crest, root, flash);
  for (int s = 0; s < 2; ++s)                              // the legs: front left with back right, front right with back left
    for (int f = 0; f < 2; ++f) {
      const float ph = (s == f ? step : -step) * run, sx = s ? 1.0f : -1.0f;
      const Xform hip = xf_translate(v3(sx * SALA_HIP_X, SALA_HIP_Y + 0.04f * fmaxf(0.0f, ph), f ? SALA_HIP_ZB : SALA_HIP_ZF));
      push(&VE.sala_leg[s], xf_mul(root, xf_mul(hip, xf_rot_y(0.45f * ph * sx))), flash);
    }
  push(&VE.sala_tail, xf_mul(root, xf_mul(xf_translate(v3(0.0f, SALA_TAIL_Y, SALA_TAIL_Z)), xf_rot_y(-1.6f * sway + 0.1f * d_sin(tk * 0.1f + (float)k)))), flash);
  const Xform neck = part(root, 0.0f, SALA_NECK_Y, SALA_NECK_Z, head);
  push(&VE.sala_head, neck, flash);
  const Xform hinge = xf_mul(neck, xf_mul(xf_translate(v3(0.0f, SALA_JAW_Y, SALA_JAW_Z)), xf_rot_x(jaw)));
  push(&VE.sala_jaw, hinge, flash);
  if (throat > 0.0f) push(&VE.sala_throat, xf_mul(neck, xf_mul(xf_translate(v3(0.0f, -0.07f, 0.11f)), xf_scale(0.16f * throat, 0.08f * throat, 0.12f * throat))));
  if (m.state == venere::SALA_BREATH) push(&M.glow[PC_FIRE], xf_mul(hinge, xf_mul(xf_translate(v3(0.0f, 0.02f, 0.3f)), xf_scale(1.3f, 1.0f, 1.6f))));
  if (m.elite) {
    const float fl = 1.0f + 0.18f * d_sin(tk * 0.9f + (float)k) + (m.state == venere::SALA_BREATH ? 0.3f : 0.0f);
    push(&VE.trim_sala, xf_mul(root, about(v3(0.0f, 0.33f, 0.0f), xf_scale(1.0f, fl, 1.0f))), flash);
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0, 0.14f, 0.08f)), xf_scale(0.5f, 0.5f, 0.5f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Acid spitter: the bulb sways on its roots, which step in turn as it creeps; the drop of acid hangs and swings from
// its mouth. Aiming, the bulb swells, flashing, and leans back with its mouth puckered; spitting it lunges with its
// mouth wide, then squashes. The acid flower opens its petals and, in its rain, turns its mouth to the sky (wide open),
// pumping with every drop.
void draw_acid_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float step = d_sin(m.phase * 2.4f), moving = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 0.6f, 0.0f, 1.0f);
  float swell = 1.0f, lean = 0.07f * d_sin(tk * 0.06f + (float)k), mouth = 1.0f, petals = 1.0f, up = 0.0f;
  if (m.state == venere::ACID_AIM) {
    const float u = smooth01(progress(m));
    swell = 1.0f + 0.22f * u + 0.03f * d_sin(tk * 1.5f);
    lean = -0.25f * u;
    mouth = 1.0f - 0.35f * u;
    flash = wind_flash(flash, m.state_t, 110);
    if (m.elite && m.el_act == venere::EM_ACID_RAIN) {     // turning up to the sky before its rain
      lean = -0.9f * u;
      up = u;
      petals = 1.0f + 0.5f * u;
    }
  } else if (m.state == venere::ACID_SPIT) {
    const float u = progress(m), lunge = clampf(1.0f - u * 4.0f, 0.0f, 1.0f);
    swell = 0.86f + 0.14f * u;
    lean = 0.35f * lunge;
    mouth = 1.0f + 0.5f * lunge;
  } else if (m.state == venere::ACID_RAIN) {
    const int t = m.windup - m.state_t, gap = 9;
    const float pump = t < 7 * gap ? clampf(1.0f - (float)(t % gap) / 5.0f, 0.0f, 1.0f) : 0.0f;
    swell = 1.05f + 0.12f * pump;
    lean = -0.9f;
    up = 1.0f;
    mouth = 1.3f + 0.3f * pump;
    petals = 1.5f;
  }
  const Xform base = scaled(at(m.pos.x, m.pos.y - 0.8f * rise * es, m.pos.z, m.yaw), sxz, sy, sxz);
  for (int s = 0; s < 2; ++s) {                            // the roots: one set up while the other pushes
    const float ph = (s ? -step : step) * moving;
    push(&VE.acid_roots[s], xf_mul(base, xf_mul(xf_translate(v3(0.0f, 0.04f * fmaxf(0.0f, ph), 0.0f)), xf_rot_y(0.12f * ph))), flash);
  }
  const Xform bulb = xf_mul(part(base, 0.0f, ACID_BULB_Y, 0.0f, lean), xf_scale(swell, swell * (2.0f - swell * 0.95f), swell));
  push(&VE.acid_bulb, bulb, flash);
  const Xform lip = xf_mul(bulb, xf_mul(xf_translate(v3(0.0f, ACID_MOUTH_Y, 0.02f)), xf_scale(mouth, 1.0f, mouth)));
  push(&VE.acid_mouth, lip, flash);
  if (up < 0.5f) {                                         // the drop hanging from the lip, swinging
    const float sw = 0.25f * d_sin(tk * 0.12f + (float)k);
    push(&VE.acid_drip, xf_mul(lip, xf_mul(xf_translate(v3(0.0f, -0.01f, 0.13f)), xf_rot_x(sw))));
  }
  if (m.elite) {
    const Xform open = xf_mul(bulb, about(v3(0.0f, 0.52f, 0.0f), xf_scale(petals, 1.0f - 0.25f * (petals - 1.0f), petals)));
    push(&VE.trim_petals, open, flash);
    push(&M.crown, xf_mul(lip, xf_mul(xf_translate(v3(0.0f, 0.05f, -0.16f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Gnat: it bobs in the air with its four wings buzzing (a blur of two poses), tilting forward as it flies; darting in
// to sting, nose down with its stinger forward and its wings faster.
void draw_gnat(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const bool dart = m.state == venere::GNAT_DART;
  const float y = (m.rise > 0 ? m.fly * (1.0f - rise) : m.fly) + 0.05f * d_sin(tk * 0.45f + (float)k);
  const float tilt = dart ? 0.45f : 0.18f + 0.08f * d_sin(tk * 0.2f + (float)k);
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(tilt)), sxz, sy, sxz);
  push(&VE.gnat_body, root, flash);
  const float beat = (((g.tick + (unsigned)k) >> (dart ? 0 : 1)) & 1u) ? 0.55f : -0.25f;
  for (int s = -1; s <= 1; s += 2)
    for (int w = 0; w < 2; ++w) {
      const float spread = s > 0 ? -0.25f - 0.35f * (float)w : D_PI + 0.25f + 0.35f * (float)w;
      const Xform wing = xf_mul(root, xf_mul(xf_translate(v3((float)s * 0.04f, GNAT_WING_Y, GNAT_WING_Z - 0.06f * (float)w)),
                                             xf_mul(xf_rot_y(spread), xf_rot_x((float)s * beat * (w ? 0.8f : 1.0f)))));
      push(&VE.gnat_wing, wing, flash);
    }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, y, m.pos.z)) + 0.01f, m.pos.z)), xf_scale(0.5f * es, 1.0f, 0.5f * es)));
}

// Turtle: it plods with its legs (the diagonal ones together), its head nodding. Before its eruption it plants itself,
// head pulled in, the shell trembling and flashing; at every bubble the shell kicks down. The mountain turtle closed in
// its shell (TURTLE_SHELL) hides its head and its legs and flashes now and then; in its roll it tumbles along its lane
// (flashing while the lane fills).
void draw_turtle(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float step = d_sin(m.phase * 1.6f), moving = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 0.5f, 0.0f, 1.0f);
  float lift = 0.0f, roll = 0.0f, shake = 0.0f, neck = 0.0f, nod = 0.06f * d_sin(m.phase * 1.6f + 0.6f);
  bool hidden = false;
  if (m.state == venere::TURTLE_SMOKE) {
    const float u = progress(m);
    flash = wind_flash(flash, m.state_t, 110);
    shake = 0.025f * u * d_sin(tk * 2.7f);
    neck = -0.12f * smooth01(u * 3.0f);
    sy *= 1.0f - 0.05f * u;
  } else if (m.state == venere::TURTLE_ERUPT) {
    const int t = m.windup - m.state_t, n = m.elite ? 5 : 3;
    const float kick = t < n * venere::ERUPT_GAP ? clampf(1.0f - (float)(t % venere::ERUPT_GAP) / 6.0f, 0.0f, 1.0f) : 0.0f;
    sy *= 1.0f - 0.07f * kick;
    neck = -0.12f;
    nod = -0.1f;
  } else if (m.state == venere::TURTLE_SHELL) {
    hidden = true;
    if ((m.state_t >> 3) & 1) flash = flash ? flash : 60;
  } else if (m.state == venere::TURTLE_ROLL) {
    hidden = true;
    roll = m.el_run / (0.45f * es);
    if (m.state_t > 0) flash = wind_flash(flash, m.state_t, 110);
    lift = 0.05f * fabsf(d_sin(roll));
  }
  const Xform base = at(m.pos.x + shake, m.pos.y - 1.2f * rise * es + lift * es + (hidden ? -0.14f * es : 0.0f), m.pos.z, m.yaw);
  const Xform root = scaled(xf_mul(base, about(v3(0, 0.45f, 0), xf_rot_x(roll))), sxz, sy, sxz);
  push(&VE.turtle_shell, root, flash);
  const Xform head = part(root, 0.0f, TURTLE_HEAD_Y, TURTLE_HEAD_Z + neck + 0.025f * d_sin(m.phase * 1.6f), nod);
  if (!hidden) {
    push(&VE.turtle_head, head, flash);
    for (int s = 0; s < 2; ++s)
      for (int f = 0; f < 2; ++f) {
        const float ph = (s == f ? step : -step) * moving, sx = s ? 1.0f : -1.0f, fz = f ? -TURTLE_HIP_Z : TURTLE_HIP_Z;
        const Xform hip = xf_translate(v3(sx * TURTLE_HIP_X, TURTLE_HIP_Y + 0.035f * fmaxf(0.0f, ph), fz + 0.05f * ph));
        push(&VE.turtle_leg, xf_mul(root, hip), flash);
      }
  }
  if (m.elite) {
    push(&VE.trim_turtle, root, flash);
    if (!hidden) push(&M.crown, xf_mul(head, xf_mul(xf_translate(v3(0.0f, 0.13f, 0.1f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  // The crater glows brighter while it smokes and erupts; its smoke: a wisp now and then while it walks, thick puffs
  // rising fast while it smokes and erupts (none in its shell).
  const bool fuming = m.state == venere::TURTLE_SMOKE || m.state == venere::TURTLE_ERUPT;
  const float top = TURTLE_CRATER_Y + (m.elite ? 0.3f : 0.0f);
  if (fuming) {
    const float gl = 0.9f + 0.25f * d_sin(tk * 0.8f);
    push(&M.glow[PC_FIRE], xf_mul(root, xf_mul(xf_translate(v3(0.0f, top + 0.08f, -0.05f)), xf_scale(gl, 0.8f * gl, gl))));
  }
  const int puffs = hidden ? 0 : fuming ? 3 : 1;
  for (int p = 0; p < puffs; ++p) {
    const float u = fmodf(tk / (fuming ? 30.0f : 80.0f) + (float)p / (float)puffs + 0.37f * (float)k, 1.0f);
    const float s = (fuming ? 0.2f : 0.1f) * (0.45f + 0.55f * u) * (u < 0.75f ? 1.0f : (1.0f - u) * 4.0f);
    const Vec3 at_ = v3(0.07f * d_sin(u * 6.0f + (float)(k + p)), top + 0.1f + (fuming ? 1.0f : 0.6f) * u, -0.08f);
    push(&VE.turtle_puff, xf_mul(root, xf_mul(xf_translate(at_), xf_scale(s, s, s))));
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// --- shots ---------------------------------------------------------------------------------------

// The drop of acid: a bright lime teardrop with a paler core, a white shine and a thick dark outline (it reads on the
// lava and on the acid alike). The bubble of lava: a glowing orange ball with dark plates of crust and the same outline.
void build_acid_drop(void) {
  begin();
  ball(0, 0, 0, 1.0f, 0xB8F03A, 7, 4);
  cone(v3(0, 0, -0.6f), v3(0, 0, -1), 0.62f, 1.0f, 0xB8F03A, 6);
  outline(0.14f, 0x1B2A10);
  unlit(true);
  ball(0.0f, 0.1f, 0.15f, 0.62f, 0xE6FF8A, 5, 3);
  ball(-0.32f, 0.42f, 0.55f, 0.2f, 0xFFFFFF, 4, 2);
  unlit(false);
  skip_outline();
  end(&VE.acid_drop);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, 0xFF8A2A, 8, 4);
  unlit(false);
  outline(0.12f, 0x2A1010);
  for (int k = 0; k < 5; ++k) {
    const float a = 1.6f * (float)k;
    const Vec3 n = normalize(v3(d_cos(a), 0.5f * d_sin(2.1f * (float)k), d_sin(a)));
    ell_rot(n * 0.92f, v3(0.38f, 0.1f, 0.34f), xf_align_y(n), 0x3A2420, 5, 2);
  }
  unlit(true);
  ball(-0.3f, 0.45f, 0.3f, 0.25f, 0xFFE07A, 4, 2);
  unlit(false);
  skip_outline();
  end(&VE.magma);
}

void draw_acid_drop(const Game& g, const Shot& s) {
  const float k = 0.34f * s.r;
  const float l = length(s.vel);
  const float yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  const float pitch = l > 0.1f ? -d_atan2(s.vel.y, sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z)) : 0.0f;
  const float wob = 1.0f + 0.1f * d_sin((float)s.life * 0.9f);
  push(&VE.acid_drop, xf_mul(at(s.pos, yaw), xf_mul(xf_rot_x(pitch), xf_scale(k * wob, k / wob, k))));
}

void draw_magma(const Game& g, const Shot& s) {
  const float k = 0.34f * s.r * (1.0f + 0.08f * d_sin((float)s.life * 0.7f)), spin = (float)s.life * 0.12f;
  push(&VE.magma, xf_mul(at(s.pos, s.yaw + spin), xf_mul(xf_rot_x(spin), xf_scale(k, k, k))));
  push(&M.glow[PC_FIRE], scaled(at(s.pos, 0.0f), 2.4f * k, 2.4f * k, 2.4f * k));
}

}  // namespace look

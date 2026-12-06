// Terra (Earth): the look of its creatures. The meshes and the poses of the four monsters (scorpion,
// terracotta archer, scarab, terracotta warrior), the trims of their three mini-bosses (royal
// scorpion, golden scarab, terracotta general), the giant Gladiator and the shots that are only
// theirs (arrows, javelins). The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h. (Until 0.6 all of this was in models.cpp and game_draw.cpp.)
#include "game/view/draw_int.h"

namespace look {

namespace {

// Pivots of the monsters' and the boss's parts (body coordinates, origin at the feet, front +Z).
// Scorpion: 4 legs per side at (+-SCORPION_LEG_X, SCORPION_LEG_Y, SCORPION_LEG_Z0 + k * SCORPION_LEG_DZ),
// the leg mesh points towards +X (on the left it is turned by half a turn); claws on the shoulders
// (+-SCORPION_CLAW_X, ...), with the movable finger on the pivot (+-SCORPION_FINGER_X, ...) of the
// claw's coordinate system; tail: SCORPION_SEGS segments SCORPION_SEG long along +Z of their own
// coordinate system, chained from the base, then the sting (tip at SCORPION_STING_TIP of its own
// coordinate system).
const float SCORPION_LEG_X = 0.15f, SCORPION_LEG_Y = 0.27f, SCORPION_LEG_Z0 = 0.17f, SCORPION_LEG_DZ = -0.135f;
const float SCORPION_CLAW_X = 0.16f, SCORPION_CLAW_Y = 0.31f, SCORPION_CLAW_Z = 0.30f;
const float SCORPION_FINGER_X = 0.085f, SCORPION_FINGER_Y = 0.07f, SCORPION_FINGER_Z = 0.5f;
const float SCORPION_TAIL_Y = 0.38f, SCORPION_TAIL_Z = -0.58f, SCORPION_SEG = 0.17f;
const int SCORPION_SEGS = 4;
const Vec3 SCORPION_STING_TIP = { 0.0f, 0.13f, 0.3f };
// Terracotta archer: bow arm (left, one piece) and arm that draws the string (right: upper arm and
// forearm), two-piece legs (thigh and shin) to kneel.
// The bow has the grip at the origin, the tips towards +-Y and the string behind (towards -Z) at
// ARCHER_STRING_Z; it is held with the left hand (at -ARCHER_ARM along the arm).
const float ARCHER_SH_X = 0.26f, ARCHER_SH_Y = 1.2f, ARCHER_ARM = 0.5f, ARCHER_UPPER = 0.25f, ARCHER_FORE = 0.25f;
const float ARCHER_HIP_X = 0.11f, ARCHER_HIP_Y = 0.7f, ARCHER_THIGH = 0.33f;   // hips (and knee at -ARCHER_THIGH)
const float ARCHER_STRING_Z = -0.14f, ARCHER_BOW_TIP = 0.58f;
// (Where the arrow starts and the draw timings: ARCHER_NOCK_*, ARCHER_*_FRAMES in game/sim/shapes.h.)
const float WARRIOR_SH_X = 0.5f, WARRIOR_SH_Y = 1.36f, WARRIOR_ARM = 0.62f, WARRIOR_HIP_X = 0.2f, WARRIOR_HIP_Y = 0.62f;
const float BOSS_SH_X = 1.02f, BOSS_SH_Y = 3.3f, BOSS_ARM = 1.45f, BOSS_HIP_Y = 1.5f;   // BOSS_HIP_X in shapes.h
const float BOSS_NECK_Y = 3.55f;
// Scabbard at the gladiator's left hip (boss coordinates), in the gladius's coordinate system
// (blade towards +Z): the gladius sits there while he throws the javelins.
Xform boss_scabbard(void) {
  const Vec3 z = normalize(v3(-0.22f, -1.0f, -0.3f));
  const Vec3 y = normalize(v3(0, 0, 1) - z * z.z);
  Xform t = xf_axes(cross(y, z), y, z);
  t.p = v3(-0.8f, 2.25f, 0.28f);
  return t;
}

// Terra's meshes (built by the functions below, freed with the models).
struct TerraMeshes {
  Mesh scorpion_body, scorpion_leg, scorpion_claw_l, scorpion_claw_r, scorpion_finger_l, scorpion_finger_r;   // scorpion
  Mesh scorpion_tail[SCORPION_SEGS], scorpion_sting;             // ...segmented tail and sting
  Mesh archer_body, archer_arm_l, archer_upper_r, archer_fore_r, archer_thigh, archer_shin;   // terracotta archer
  Mesh bow, bow_string;                                          // ...bow and half string (from one tip to the hand)
  Mesh scarab_body, scarab_wing_l, scarab_wing_r;                // scarab
  Mesh warrior_body, warrior_arm_l, warrior_arm_r, warrior_leg, halberd;   // terracotta warrior
  // Boss: the giant Gladiator. Gladius and shield have the grip at the origin.
  Mesh boss_body, boss_head, boss_arm_l, boss_arm_r, boss_leg_l, boss_leg_r, boss_sword, boss_shield;
  Mesh arrow, javelin;                                           // shots (facing +Z)
  Mesh trim_scorpion, trim_warrior, trim_scarab;                 // golden trims of the mini-bosses, on the body of their kind
};
TerraMeshes T;

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// SCORPIONE (runner, since 0.5.1 in place of the jackal): amber desert scorpion, flat and wide:
// segmented abdomen with dark bands (visible from above), carapace with small black eyes, two big
// pincers held forward with the movable finger separate, 8 small dark legs (a single mesh drawn 8
// times), segmented tail that arches over the back and dark stinger with a glowing fire-red tip.
// SCORPION_* pivots above.
const uint32_t SC_AMBER = 0xE8892A, SC_AMBER2 = 0xF6A93E, SC_BAND = 0x8A4418, SC_DARK = 0x4A2210, SC_STING = 0x2E1A12;
void build_scorpion(void) {
  const uint32_t black = 0x17121A;
  begin();
  {
    // Abdomen along Z, from the tail (back) to the carapace: flattened-hexagon sections, dark bands
    // between one segment and the next.
    static const float ABD[9][2] = { { 0.0f, 0.0f }, { 0.1f, 0.17f }, { 0.16f, 0.19f }, { 0.29f, 0.235f }, { 0.35f, 0.245f },
                                     { 0.47f, 0.27f }, { 0.53f, 0.275f }, { 0.67f, 0.262f }, { 0.76f, 0.0f } };
    static const uint32_t ABD_C[8] = { SC_AMBER, SC_BAND, SC_AMBER, SC_BAND, SC_AMBER, SC_BAND, SC_AMBER, SC_AMBER };
    lathe(ABD, 9, 6, 0.0f, 0.0f, 1.0f, 0.5f, xf_mul(xf_translate(v3(0, 0.3f, -0.64f)), xf_rot_x(D_HALF_PI)), 0, ABD_C);
  }
  ell(0, 0.32f, 0.2f, 0.215f, 0.13f, 0.2f, SC_AMBER2, 7, 3);          // carapace: y 0.19..0.45
  outline();
  ball(-0.05f, 0.44f, 0.27f, 0.04f, black, 4, 2);                     // small black eyes atop the carapace
  ball(0.05f, 0.44f, 0.27f, 0.04f, black, 4, 2);
  skip_outline();
  end(&T.scorpion_body);

  // Right leg (toward +X from the hip pivot): goes up to the knee and down to the foot on the ground.
  // Thin and dark, no outline: from afar it is an ink stroke like the outline (and costs half).
  begin();
  tube(v3(-0.03f, 0.0f, 0.0f), v3(0.19f, 0.13f, 0.0f), 0.045f, SC_BAND, 3);
  cone(v3(0.19f, 0.13f, 0.0f), v3(0.16f, -0.4f, 0.0f), 0.045f, 0.43f, SC_BAND, 3);
  skip_outline();
  end(&T.scorpion_leg);

  // Pincers (shoulder frame): arm outward, forearm forward, big hand and dark fixed finger on the
  // outside; the movable finger (on the inside) is separate and opens by rotating on its pivot.
  for (int side = 0; side < 2; ++side) {
    const float sx = side ? 1.0f : -1.0f;
    begin();
    tube(v3(0, 0, 0), v3(sx * 0.2f, 0.04f, 0.08f), 0.048f, SC_AMBER, 3);
    tube(v3(sx * 0.2f, 0.04f, 0.08f), v3(sx * 0.17f, 0.06f, 0.31f), 0.052f, SC_AMBER, 3);
    ell_rot(v3(sx * 0.145f, 0.07f, 0.41f), v3(0.11f, 0.085f, 0.15f), xf_rot_y(-0.18f * sx), SC_AMBER2, 6, 3);
    cone(v3(sx * 0.185f, 0.07f, 0.5f), v3(-sx * 0.3f, 0.0f, 1.0f), 0.045f, 0.2f, SC_DARK, 4);
    outline();
    end(side ? &T.scorpion_claw_r : &T.scorpion_claw_l);
    begin();
    cone(v3(0, 0, -0.02f), v3(sx * 0.22f, 0.0f, 1.0f), 0.042f, 0.19f, SC_DARK, 4);
    outline(0.025f);
    end(side ? &T.scorpion_finger_r : &T.scorpion_finger_l);
  }

  // Tail segments along +Z (they touch a little), ever thinner and darker toward the tip.
  for (int k = 0; k < SCORPION_SEGS; ++k) {
    const float w = 0.1f - 0.008f * (float)k;
    begin();
    ell_rot(v3(0, 0, 0.5f * SCORPION_SEG), v3(w, 0.62f * SCORPION_SEG, w * 0.9f), xf_rot_x(D_HALF_PI),
            rgb_mix(SC_AMBER, SC_BAND, 0.12f * (float)k), 5, 3);
    outline();
    end(&T.scorpion_tail[k]);
  }
  // Stinger: swollen bulb and dark hook bending toward the inside of the curve (+Y), glowing tip.
  begin();
  ell_rot(v3(0, 0.0f, 0.1f), v3(0.085f, 0.115f, 0.08f), xf_rot_x(D_HALF_PI), SC_DARK, 5, 3);
  cone(v3(0, 0.03f, 0.18f), v3(0, 0.75f, 1.0f), 0.045f, 0.17f, SC_STING, 4);
  outline();
  unlit(true);
  ball(SCORPION_STING_TIP.x, SCORPION_STING_TIP.y - 0.01f, SCORPION_STING_TIP.z - 0.01f, 0.05f, 0xFF4A1E, 4, 2);
  unlit(false);
  outline(0.02f, 0x5A1408);
  end(&T.scorpion_sting);
}

// ARCIERE DI TERRACOTTA (shooter, since 0.5.1 in place of the llama): companion of the warrior in
// the army of Xi'an, of the same clay but slimmer: knee-length robe, small plated armor with the
// rivets, bun on top of the head on the right side, glowing eyes, quiver on the back with the red
// and white arrow feathers (visible from above). The bow (dark wood, curled bronze tips) is held
// in the left hand; the right one draws the string. To shoot he kneels like the kneeling archer of
// Xi'an: that is why the right arm and the legs are in two pieces.
// ARCHER_* pivots above.
void build_archer(void) {
  const uint32_t clay = 0xC67C4E, clay2 = 0xA45E38, clay3 = 0xDC9A6C, armor = 0x7C4A33, rivet = 0xE3AE80;
  const uint32_t hair = 0x6B3C26, robe = 0xB46C45, glow = 0xFFD24A, leather = 0x5E3A24;
  const uint32_t feather = 0xE8402E, feather2 = 0xF6E8D0;
  begin();
  cyl(v3(0, 0.44f, 0), v3(0, 1, 0), 0.25f, 0.2f, 0.44f, robe, 7);     // robe: y 0.44..0.88
  ell(0, 1.0f, 0, 0.255f, 0.27f, 0.185f, armor, 7, 4);                // small armor: y 0.73..1.27
  ell(-0.25f, 1.16f, 0, 0.1f, 0.075f, 0.115f, armor, 5, 2);           // pauldrons
  ell(0.25f, 1.16f, 0, 0.1f, 0.075f, 0.115f, armor, 5, 2);
  ell(0, 1.4f, 0.02f, 0.145f, 0.16f, 0.145f, clay3, 6, 4);            // head: y 1.24..1.56
  ell(0, 1.46f, -0.025f, 0.155f, 0.12f, 0.145f, hair, 6, 3);          // tied-up hair
  ell_rot(v3(0.065f, 1.6f, -0.03f), v3(0.075f, 0.065f, 0.07f), xf_rot_z(-0.5f), hair, 5, 3);   // bun on the right
  // Leather quiver on the back, slanted (opening at the top right), with the arrow feathers.
  cyl(v3(-0.08f, 0.74f, -0.21f), v3(0.24f, 1.0f, -0.12f), 0.075f, 0.085f, 0.62f, leather, 5);
  {
    const Vec3 top = v3(-0.08f, 0.74f, -0.21f) + normalize(v3(0.24f, 1.0f, -0.12f)) * 0.62f;
    for (int k = 0; k < 3; ++k) {
      const Vec3 b = top + v3(0.045f * (float)(k - 1), 0.0f, 0.03f * (float)((k + 1) % 3 - 1));
      const Vec3 d = normalize(v3(0.24f + 0.15f * (float)(k - 1), 1.0f, -0.12f + 0.1f * (float)(k - 1)));
      ell_rot(b + d * 0.1f, v3(0.045f, 0.085f, 0.02f), xf_align_y(d), (k & 1) ? feather2 : feather, 4, 2);
    }
  }
  outline();
  // Plates, rivets, belt, bun ribbon, quiver strap.
  ell(0, 0.92f, 0, 0.245f, 0.014f, 0.178f, clay2, 7, 2);
  ell(0, 1.09f, 0, 0.245f, 0.014f, 0.178f, clay2, 7, 2);
  for (int c = -1; c <= 1; c += 2) {
    const float y = 1.0f, a = 0.33f * (float)c;
    ball(0.255f * d_sin(a), y, 0.185f * d_cos(a), 0.024f, rivet, 4, 2);
  }
  ell(0, 0.8f, 0, 0.215f, 0.045f, 0.165f, clay2, 7, 2);              // belt
  ball(0.08f, 1.665f, -0.035f, 0.035f, feather, 4, 2);                // red ribbon
  tube(v3(-0.24f, 1.18f, 0.06f), v3(0.2f, 0.78f, 0.16f), 0.024f, leather, 4);
  // Face: glowing eyes, stern eyebrows, nose, small mustache.
  unlit(true);
  ell(-0.055f, 1.43f, 0.15f, 0.03f, 0.014f, 0.018f, glow, 5, 2);
  ell(0.055f, 1.43f, 0.15f, 0.03f, 0.014f, 0.018f, glow, 5, 2);
  unlit(false);
  ell_rot(v3(-0.058f, 1.465f, 0.143f), v3(0.045f, 0.013f, 0.018f), xf_rot_z(-0.3f), hair, 4, 2);
  ell_rot(v3(0.058f, 1.465f, 0.143f), v3(0.045f, 0.013f, 0.018f), xf_rot_z(0.3f), hair, 4, 2);
  ell(0, 1.385f, 0.165f, 0.024f, 0.036f, 0.024f, clay3, 4, 2);
  ell_rot(v3(-0.038f, 1.34f, 0.152f), v3(0.042f, 0.013f, 0.016f), xf_rot_z(0.35f), hair, 4, 2);
  ell_rot(v3(0.038f, 1.34f, 0.152f), v3(0.042f, 0.013f, 0.016f), xf_rot_z(-0.35f), hair, 4, 2);
  skip_outline();
  end(&T.archer_body);

  // Left arm (the bow arm): sleeve, forearm with the fist closed on the grip.
  begin();
  ell(0, -0.17f, 0, 0.085f, 0.19f, 0.085f, robe, 6, 3);
  ell(0, -0.4f, 0.01f, 0.072f, 0.125f, 0.072f, clay, 5, 3);
  outline();
  tube(v3(0, -0.29f, 0.01f), v3(0, -0.37f, 0.01f), 0.082f, armor, 5);   // bracer
  skip_outline();
  end(&T.archer_arm_l);
  // Right arm: upper arm (up to the elbow) and forearm with the fist holding the string.
  begin();
  ell(0, -0.13f, 0, 0.085f, 0.16f, 0.085f, robe, 6, 3);
  outline();
  end(&T.archer_upper_r);
  begin();
  ell(0, -0.12f, 0.0f, 0.068f, 0.14f, 0.068f, clay, 5, 3);
  ball(0, -0.25f, 0.0f, 0.072f, clay3, 5, 2);
  outline();
  end(&T.archer_fore_r);
  // Legs: thigh (trousers) and shin with the shoe.
  begin();
  ell(0, -0.165f, 0, 0.09f, 0.2f, 0.09f, robe, 5, 2);
  outline();
  end(&T.archer_thigh);
  begin();
  ell(0, -0.15f, 0.0f, 0.075f, 0.18f, 0.075f, clay2, 5, 3);
  ell(0, -0.3f, 0.05f, 0.085f, 0.05f, 0.13f, armor, 5, 2);
  outline();
  end(&T.archer_shin);

  // Bow: grip at the origin, dark wood limbs that bend toward the string (-Z) and curled bronze
  // tips; the string (separate) goes from the tips to the right hand.
  begin();
  {
    const uint32_t wood = 0x4E3020, bronze = 0xD49A3A, wrap = 0xD8402E;
    static const float LIMB[4][2] = { { 0.0f, 0.04f }, { 0.22f, -0.02f }, { 0.42f, -0.09f }, { ARCHER_BOW_TIP, ARCHER_STRING_Z } };
    for (int s = -1; s <= 1; s += 2) {
      const float sy = (float)s;
      for (int k = 0; k < 3; ++k)
        tube(v3(0, sy * LIMB[k][0], LIMB[k][1]), v3(0, sy * LIMB[k + 1][0], LIMB[k + 1][1]), 0.044f - 0.007f * (float)k, wood, 3);
      cone(v3(0, sy * (ARCHER_BOW_TIP - 0.03f), ARCHER_STRING_Z), v3(0, sy * 0.6f, 1.0f), 0.034f, 0.15f, bronze, 3);   // curl
    }
    tube(v3(0, -0.085f, 0.04f), v3(0, 0.085f, 0.04f), 0.052f, wrap, 5);   // grip wrapped in red
    outline(0.028f);
  }
  end(&T.bow);
  // Half string: a wire 1 long along +Y (the drawing code stretches it from a tip to the hand).
  begin();
  tube(v3(0, 0, 0), v3(0, 1, 0), 0.009f, 0xF2E6C8, 3);
  end(&T.bow_string);
}

// SCARABEO (swarm): metallic turquoise shell with gold trims, open elytra, gold horn, small glowing
// red eyes, small dark legs; the thin wings flap separately.
void build_scarab(void) {
  const uint32_t shell = 0x1FB59E, shell2 = 0x14806F, gold = 0xF2C230, dark = 0x1D2A2C, wing = 0xE4F2EC;
  begin();
  ell(0, -0.02f, -0.03f, 0.13f, 0.09f, 0.2f, dark, 5, 3);             // body under the elytra
  ell(0, 0.03f, 0.13f, 0.12f, 0.075f, 0.09f, shell2, 5, 3);           // thorax shield
  ell(0, 0.0f, 0.24f, 0.075f, 0.06f, 0.06f, dark, 4, 3);              // head
  ell_rot(v3(-0.1f, 0.07f, -0.06f), v3(0.1f, 0.04f, 0.19f), xf_mul(xf_rot_z(0.45f), xf_rot_x(-0.15f)), shell, 6, 4);   // elytra
  ell_rot(v3(0.1f, 0.07f, -0.06f), v3(0.1f, 0.04f, 0.19f), xf_mul(xf_rot_z(-0.45f), xf_rot_x(-0.15f)), shell, 6, 4);
  cone(v3(0, 0.02f, 0.27f), v3(0, 0.75f, 1.0f), 0.035f, 0.13f, gold, 4);   // horn
  outline(0.022f);
  for (int s = -1; s <= 1; s += 2) {
    const float sx = (float)s;
    ell_rot(v3(sx * 0.105f, 0.106f, -0.06f), v3(0.022f, 0.012f, 0.17f), xf_mul(xf_rot_z(-0.45f * sx), xf_rot_x(-0.15f)), gold, 4, 2);
    for (int k = 0; k < 3; ++k) {
      const float z = 0.08f - 0.09f * (float)k;
      tube(v3(sx * 0.07f, -0.05f, z), v3(sx * 0.17f, -0.16f, z - 0.04f + 0.03f * (float)k), 0.014f, dark, 3);
    }
  }
  ell(0, 0.075f, 0.14f, 0.06f, 0.02f, 0.04f, gold, 4, 2);
  unlit(true);
  ball(-0.045f, 0.02f, 0.285f, 0.022f, 0xFF4A3A, 4, 2);
  ball(0.045f, 0.02f, 0.285f, 0.022f, 0xFF4A3A, 4, 2);
  unlit(false);
  skip_outline();
  end(&T.scarab_body);
  for (int s = 0; s < 2; ++s) {
    const float sx = s ? 1.0f : -1.0f;
    begin();
    ell(sx * 0.2f, 0.05f, -0.09f, 0.19f, 0.012f, 0.085f, wing, 6, 2);
    outline(0.012f, 0x5A8A90);
    end(s ? &T.scarab_wing_r : &T.scarab_wing_l);
  }
}

// GUERRIERO DI TERRACOTTA (big one): walking clay statue, plated armor with the rivets, tied-up hair
// with the bun on the side, mustache, glowing eyes, a few cracks. Arms, legs and halberd are
// separate (WARRIOR_* pivots above).
void build_warrior(void) {
  const uint32_t clay = 0xC67C4E, clay2 = 0xA45E38, clay3 = 0xDC9A6C, armor = 0x7C4A33, rivet = 0xE3AE80;
  const uint32_t hair = 0x6B3C26, robe = 0xB46C45, glow = 0xFFD24A, crack = 0x4A2A1A;
  begin();
  cyl(v3(0, 0.40f, 0), v3(0, 1, 0), 0.37f, 0.30f, 0.5f, robe, 9);    // long robe: y 0.40..0.90
  ell(0, 1.12f, 0, 0.42f, 0.42f, 0.31f, clay, 8, 5);                 // torso: y 0.70..1.54
  ell(0, 1.07f, 0, 0.445f, 0.31f, 0.33f, armor, 8, 4);              // armor: y 0.76..1.38
  ell(-0.45f, 1.33f, 0, 0.17f, 0.11f, 0.18f, armor, 6, 3);           // pauldrons
  ell(0.45f, 1.33f, 0, 0.17f, 0.11f, 0.18f, armor, 6, 3);
  ell(0, 1.66f, 0.02f, 0.2f, 0.22f, 0.2f, clay3, 7, 5);              // head: y 1.44..1.88
  ell(0, 1.73f, -0.03f, 0.21f, 0.17f, 0.2f, hair, 7, 3);             // tied-up hair
  ball(0.09f, 1.93f, -0.03f, 0.09f, hair, 5, 3);                      // bun on the side
  outline();
  // Rows of plates with the rivets, belt.
  ell(0, 0.97f, 0, 0.432f, 0.016f, 0.322f, clay2, 8, 2);
  ell(0, 1.17f, 0, 0.432f, 0.016f, 0.322f, clay2, 8, 2);
  for (int r = 0; r < 3; ++r) {
    const float y = 0.88f + 0.2f * (float)r;
    const float ry = (y - 1.07f) / 0.31f, k = sqrtf(fmaxf(0.0f, 1.0f - ry * ry));
    for (int c = -1; c <= 1; c += 2) {
      const float a = 0.3f * (float)c;
      ball(0.445f * k * d_sin(a), y, 0.33f * k * d_cos(a), 0.026f, rivet, 4, 2);
    }
  }
  ell(-0.2f, 1.66f, 0.0f, 0.03f, 0.05f, 0.035f, clay3, 4, 2);        // ears
  ell(0.2f, 1.66f, 0.0f, 0.03f, 0.05f, 0.035f, clay3, 4, 2);
  ell(0, 0.86f, 0, 0.36f, 0.05f, 0.29f, clay2, 8, 2);               // belt
  bbox(-0.06f, 0.82f, 0.27f, 0.06f, 0.9f, 0.3f, 0.0f, rivet);        // buckle
  ball(0.09f, 1.85f, -0.03f, 0.05f, clay2, 5, 3);                     // bun ribbon
  // Face: glowing eyes, stern eyebrows, nose, drooping mustache, mouth.
  unlit(true);
  ell(-0.072f, 1.69f, 0.202f, 0.036f, 0.016f, 0.02f, glow, 5, 2);
  ell(0.072f, 1.69f, 0.202f, 0.036f, 0.016f, 0.02f, glow, 5, 2);
  unlit(false);
  ell_rot(v3(-0.075f, 1.73f, 0.195f), v3(0.056f, 0.015f, 0.02f), xf_rot_z(-0.28f), hair, 4, 2);
  ell_rot(v3(0.075f, 1.73f, 0.195f), v3(0.056f, 0.015f, 0.02f), xf_rot_z(0.28f), hair, 4, 2);
  ell(0, 1.635f, 0.225f, 0.03f, 0.045f, 0.03f, clay3, 4, 3);
  ell_rot(v3(-0.05f, 1.585f, 0.208f), v3(0.058f, 0.017f, 0.02f), xf_rot_z(0.4f), hair, 4, 2);
  ell_rot(v3(0.05f, 1.585f, 0.208f), v3(0.058f, 0.017f, 0.02f), xf_rot_z(-0.4f), hair, 4, 2);
  ell(0, 1.548f, 0.2f, 0.035f, 0.008f, 0.012f, crack, 4, 2);
  // Cracks in the clay.
  box_rot(v3(-0.2f, 1.25f, 0.27f), v3(0.006f, 0.07f, 0.01f), xf_mul(xf_rot_y(-0.6f), xf_rot_z(0.4f)), crack);
  box_rot(v3(-0.23f, 1.17f, 0.25f), v3(0.006f, 0.05f, 0.01f), xf_mul(xf_rot_y(-0.6f), xf_rot_z(-0.5f)), crack);
  skip_outline();
  end(&T.warrior_body);
  for (int s = 0; s < 2; ++s) {
    begin();
    ell(0, -0.2f, 0, 0.12f, 0.24f, 0.12f, robe, 6, 3);               // sleeve
    ell(0, -0.46f, 0.01f, 0.105f, 0.15f, 0.105f, clay, 5, 3);        // forearm
    ball(0, -0.62f, 0.03f, 0.1f, clay3, 5, 3);                        // fist
    outline();
    cyl(v3(0, -0.4f, 0.01f), v3(0, -1, 0), 0.115f, 0.11f, 0.1f, armor, 6);   // bracer
    skip_outline();
    end(s ? &T.warrior_arm_r : &T.warrior_arm_l);
  }
  begin();
  cyl(v3(0, 0, 0), v3(0, -1, 0), 0.13f, 0.11f, 0.48f, robe, 6);       // trousers
  ell(0, -0.535f, 0.05f, 0.135f, 0.085f, 0.19f, armor, 5, 3);         // shoe
  outline();
  end(&T.warrior_leg);
  // Halberd (ji): grip at the origin, shaft along +Y, crescent blade toward +Z.
  begin();
  {
    const uint32_t pole = 0x5B3A22, bronze = 0xD49A3A, tassel = 0xD8402E;
    cyl(v3(0, -0.75f, 0), v3(0, 1, 0), 0.035f, 0.035f, 2.4f, pole, 6);
    cone(v3(0, 1.62f, 0), v3(0, 1, 0), 0.07f, 0.42f, bronze, 4);
    cone(v3(0, 1.45f, -0.02f), v3(0, 0.25f, -1.0f), 0.04f, 0.16f, bronze, 4);
    static const float AXE[5][2] = { { 0.02f, 1.32f }, { 0.3f, 1.22f }, { 0.4f, 1.42f }, { 0.3f, 1.62f }, { 0.02f, 1.56f } };
    prism(AXE, 5, -0.025f, 0.025f, xf_rot_y(-D_HALF_PI), bronze);
    cyl(v3(0, 1.28f, 0), v3(0, 1, 0), 0.055f, 0.055f, 0.06f, bronze, 6);
    cone(v3(0, -0.75f, 0), v3(0, -1, 0), 0.045f, 0.08f, bronze, 4);
    outline(0.022f);
    ell(0, 1.17f, 0, 0.065f, 0.12f, 0.065f, tassel, 6, 3);            // red tassel
    outline(0.02f);
  }
  end(&T.halberd);
}

// --- boss: the giant Gladiator, meshes -------------------------------------------------------

const uint32_t GL_SKIN = 0xD9976A, GL_SKIN2 = 0xC07E55, GL_BRONZE = 0xD9A040, GL_BRONZE2 = 0xA8742A, GL_RED = 0xCC2830;
const uint32_t GL_LEATHER = 0x7A4A2C, GL_GOLD = 0xF2C230, GL_STEEL = 0xDDE5EE, GL_DARK = 0x24160E, GL_CLOTH = 0xF0E6D2;
const uint32_t GL_WOOD = 0x8A5A32, GL_IRON = 0x6A6E78;

// Almost 5 m tall: muscular chest, bronze belt, kilt with the leather strips, quiver with the
// javelins on the back, scabbard at the hip. Head (bronze helmet with the red crest and the grated
// visor), arms, legs, gladius and shield are separate pieces (BOSS_* pivots above).
void build_gladiator(void) {
  begin();
  cyl(v3(0, 1.22f, 0), v3(0, 1, 0), 0.8f, 0.68f, 0.66f, GL_CLOTH, 10);   // kilt: y 1.22..1.88
  for (int k = 0; k < 10; ++k) {                                        // leather strips
    const float a = D_TWO_PI * ((float)k + 0.5f) / 10.0f;
    const Vec3 p = v3(0.79f * d_sin(a), 1.47f, 0.79f * d_cos(a));
    box_rot(p, v3(0.15f, 0.26f, 0.03f), xf_mul(xf_rot_y(a), xf_rot_x(-0.12f)), GL_LEATHER);
  }
  cyl(v3(0, 1.82f, 0), v3(0, 1, 0), 0.74f, 0.74f, 0.3f, GL_BRONZE, 10);   // belt: y 1.82..2.12
  ell(0, 2.78f, 0, 0.98f, 0.8f, 0.62f, GL_SKIN, 11, 6);                // torso: y 1.98..3.58
  ell(-0.34f, 3.0f, 0.4f, 0.38f, 0.27f, 0.22f, GL_SKIN, 7, 4);         // pecs
  ell(0.34f, 3.0f, 0.4f, 0.38f, 0.27f, 0.22f, GL_SKIN, 7, 4);
  ell(0, 2.48f, 0.42f, 0.42f, 0.4f, 0.2f, GL_SKIN, 7, 3);             // belly
  cyl(v3(0, 3.38f, -0.03f), v3(0, 1, 0), 0.36f, 0.32f, 0.3f, GL_SKIN, 8);   // neck
  ell(1.0f, 3.42f, 0, 0.44f, 0.25f, 0.44f, GL_BRONZE, 8, 4);           // pauldron of the sword arm
  cyl(v3(0.35f, 2.15f, -0.66f), v3(0.28f, 1.0f, -0.12f), 0.2f, 0.22f, 1.15f, GL_LEATHER, 8);   // quiver
  {
    const int fv = B.nv, ft = B.nt;                                      // scabbard (gladius inside: see boss_scabbard)
    bbox(-0.085f, -0.21f, 0.1f, 0.085f, 0.21f, 1.75f, 0.0f, GL_LEATHER);
    cone(v3(0, 0, 1.74f), v3(0, 0, 1), 0.16f, 0.28f, GL_BRONZE, 4);
    mb_apply(&B, fv, ft, boss_scabbard());
  }
  outline(0.05f);
  // Javelins in the quiver.
  for (int k = 0; k < 3; ++k) {
    const Vec3 b = v3(0.62f + 0.09f * (float)(k - 1), 3.2f, -0.8f + 0.06f * (float)(k - 1));
    const Vec3 d = normalize(v3(0.3f + 0.08f * (float)(k - 1), 1.0f, -0.12f));
    cyl(b, d, 0.035f, 0.035f, 0.9f, GL_WOOD, 5);
    cone(b + d * 0.9f, d, 0.07f, 0.24f, GL_BRONZE, 4);
  }
  outline(0.03f);
  // Leather strap on the chest, with the studs; navel, rivets and belt buckle.
  {
    const Vec3 sp[4] = { v3(0.9f, 3.35f, 0.18f), v3(0.42f, 3.02f, 0.66f), v3(-0.32f, 2.5f, 0.66f), v3(-0.82f, 2.2f, 0.3f) };
    for (int k = 0; k < 3; ++k) tube(sp[k], sp[k + 1], 0.07f, GL_LEATHER, 6);
    for (int k = 0; k < 3; ++k) {
      const Vec3 c = (sp[k] + sp[k + 1]) * 0.5f;
      ball(c.x, c.y, c.z + 0.05f, 0.045f, GL_GOLD, 4, 2);
    }
  }
  ell(0, 2.3f, 0.6f, 0.04f, 0.05f, 0.02f, GL_SKIN2, 4, 2);
  for (int k = 0; k < 8; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.5f) / 8.0f;
    ball(0.75f * d_sin(a), 1.97f, 0.75f * d_cos(a), 0.055f, GL_BRONZE2, 4, 2);
  }
  bbox(-0.17f, 1.86f, 0.7f, 0.17f, 2.08f, 0.78f, 0.03f, GL_GOLD);
  skip_outline();
  end(&T.boss_body);

  // Head: helmet (galea) with a wide brim, grated visor with the glowing eyes, red crest.
  begin();
  ell(0, 4.05f, 0.0f, 0.47f, 0.45f, 0.47f, GL_BRONZE, 10, 5);         // dome: y 3.60..4.50
  cyl(v3(0, 3.95f, 0.0f), v3(0, 1, 0), 0.7f, 0.64f, 0.07f, GL_BRONZE, 10);   // brim
  ell(0, 3.78f, 0.16f, 0.42f, 0.32f, 0.36f, GL_BRONZE2, 9, 4);        // visor: y 3.46..4.10
  ell(0, 4.47f, -0.04f, 0.1f, 0.12f, 0.46f, GL_BRONZE, 6, 4);         // crest support
  ell(0, 4.8f, -0.1f, 0.16f, 0.4f, 0.66f, GL_RED, 7, 6);              // crest: y 4.40..5.20
  outline(0.045f);
  for (int k = 0; k < 5; ++k) {                                         // crest tufts
    const float a = -1.2f + 0.6f * (float)k;
    ball(0, 4.8f + 0.36f * d_cos(a), -0.1f + 0.6f * d_sin(a), 0.14f, GL_RED, 4, 3);
  }
  outline(0.03f);
  ell(-0.16f, 3.88f, 0.48f, 0.11f, 0.085f, 0.06f, GL_DARK, 6, 3);     // eye holes
  ell(0.16f, 3.88f, 0.48f, 0.11f, 0.085f, 0.06f, GL_DARK, 6, 3);
  unlit(true);
  ell(-0.16f, 3.88f, 0.52f, 0.075f, 0.055f, 0.02f, 0xFF5A2A, 5, 2);
  ell(0.16f, 3.88f, 0.52f, 0.075f, 0.055f, 0.02f, 0xFF5A2A, 5, 2);
  unlit(false);
  for (int r = 0; r < 2; ++r)                                          // grating
    for (int c = -2; c <= 2; c += (r ? 1 : 2)) {
      const float x = 0.085f * (float)c, y = 3.72f - 0.1f * (float)r;
      const float ry = (y - 3.78f) / 0.32f, rx = x / 0.42f;
      const float z = 0.16f + 0.36f * sqrtf(fmaxf(0.0f, 1.0f - ry * ry - rx * rx));
      ball(x, y, z, 0.026f, GL_DARK, 4, 2);
    }
  ell(0, 3.6f, 0.45f, 0.06f, 0.06f, 0.03f, GL_GOLD, 5, 2);
  shine(-0.22f, 4.3f, 0.3f, 0.05f, 0xFFF2C0);
  skip_outline();
  end(&T.boss_head);

  // Sword arm: muscle, sleeve of bronze bands, fist. Shield arm: wristband.
  for (int s = 0; s < 2; ++s) {
    begin();
    ell(0, -0.42f, 0, 0.3f, 0.5f, 0.3f, GL_SKIN, 8, 4);
    if (s) {
      for (int k = 0; k < 4; ++k)
        cyl(v3(0, -0.52f - 0.2f * (float)k, 0.01f), v3(0, -1, 0), 0.27f - 0.012f * (float)k, 0.255f - 0.012f * (float)k, 0.18f,
            (k & 1) ? GL_BRONZE2 : GL_BRONZE, 8);
    } else {
      ell(0, -0.95f, 0.02f, 0.25f, 0.35f, 0.25f, GL_SKIN, 7, 4);
      cyl(v3(0, -1.08f, 0.02f), v3(0, -1, 0), 0.24f, 0.23f, 0.2f, GL_LEATHER, 8);
    }
    ell(0, -1.45f, 0.05f, 0.25f, 0.22f, 0.25f, GL_SKIN, 7, 4);         // fist
    outline(0.045f);
    end(s ? &T.boss_arm_r : &T.boss_arm_l);
  }
  // Legs: thigh, bronze greave (left) or cloth wrappings (right), sandal.
  for (int s = 0; s < 2; ++s) {
    begin();
    ell(0, -0.3f, 0.0f, 0.3f, 0.45f, 0.3f, GL_SKIN, 7, 4);
    if (s == 0) {
      cyl(v3(0, -0.68f, 0.03f), v3(0, -1, 0), 0.28f, 0.22f, 0.62f, GL_BRONZE, 8);
    } else {
      ell(0, -0.95f, 0.02f, 0.24f, 0.4f, 0.24f, GL_SKIN, 7, 3);
      for (int k = 0; k < 2; ++k) cyl(v3(0, -0.74f - 0.24f * (float)k, 0.02f), v3(0, -1, 0), 0.25f, 0.24f, 0.12f, GL_CLOTH, 7);
    }
    ell(0, -1.38f, 0.12f, 0.25f, 0.13f, 0.37f, GL_LEATHER, 7, 3);
    outline(0.045f);
    end(s ? &T.boss_leg_r : &T.boss_leg_l);
  }
  // Gladius: grip at the origin, blade toward +Z (wide along Y, thin along X).
  begin();
  cyl(v3(0, 0, -0.3f), v3(0, 0, 1), 0.075f, 0.075f, 0.42f, GL_LEATHER, 6);
  ball(0, 0, -0.34f, 0.12f, GL_GOLD, 6, 4);
  bbox(-0.12f, -0.27f, 0.1f, 0.12f, 0.27f, 0.21f, 0.04f, GL_GOLD);
  blade(0.2f, 0.15f, 1.45f, 0.13f, 1.85f, 0.05f, xf_identity(), GL_STEEL);
  outline(0.035f);
  shine(0.0f, 0.06f, 0.85f, 0.04f);
  skip_outline();
  end(&T.boss_sword);
  // Shield (scutum): curved, red with the gold rim, bronze boss and two gold lightning bolts.
  // Grip at the origin, front toward +Z.
  begin();
  {
    const float R = 1.15f, A = 0.48f, y0 = -0.88f, y1 = 0.88f, th = 0.08f, zc = 0.4f - R;
    const int N = 6;
    int fr[N + 1][2], bk[N + 1][2];
    for (int k = 0; k <= N; ++k) {
      const float a = -A + 2.0f * A * (float)k / (float)N, sa = d_sin(a), ca = d_cos(a);
      fr[k][0] = mb_vert(&B, v3(R * sa, y0, zc + R * ca));
      fr[k][1] = mb_vert(&B, v3(R * sa, y1, zc + R * ca));
      bk[k][0] = mb_vert(&B, v3((R - th) * sa, y0, zc + (R - th) * ca));
      bk[k][1] = mb_vert(&B, v3((R - th) * sa, y1, zc + (R - th) * ca));
    }
    const Vec3 ctr = v3(0, 0, zc + R - 0.5f * th);
    for (int k = 0; k < N; ++k) {
      tri_from(fr[k][0], fr[k + 1][0], fr[k + 1][1], ctr, GL_RED);
      tri_from(fr[k][0], fr[k + 1][1], fr[k][1], ctr, GL_RED);
      tri_from(bk[k][0], bk[k + 1][0], bk[k + 1][1], ctr, GL_LEATHER);
      tri_from(bk[k][0], bk[k + 1][1], bk[k][1], ctr, GL_LEATHER);
      tri_from(fr[k][1], fr[k + 1][1], bk[k + 1][1], ctr, GL_RED);
      tri_from(fr[k][1], bk[k + 1][1], bk[k][1], ctr, GL_RED);
      tri_from(fr[k][0], fr[k + 1][0], bk[k + 1][0], ctr, GL_RED);
      tri_from(fr[k][0], bk[k + 1][0], bk[k][0], ctr, GL_RED);
    }
    for (int e = 0; e <= N; e += N) {
      tri_from(fr[e][0], fr[e][1], bk[e][1], ctr, GL_RED);
      tri_from(fr[e][0], bk[e][1], bk[e][0], ctr, GL_RED);
    }
    outline(0.04f);
    // Gold rim, boss, lightning bolts.
    for (int k = 0; k < N; ++k)
      for (int e = 0; e < 2; ++e) {
        const float a0 = -A + 2.0f * A * (float)k / (float)N, a1 = -A + 2.0f * A * (float)(k + 1) / (float)N, y = e ? y1 : y0;
        tube(v3(R * d_sin(a0), y, zc + R * d_cos(a0)), v3(R * d_sin(a1), y, zc + R * d_cos(a1)), 0.05f, GL_GOLD, 4);
      }
    for (int e = -1; e <= 1; e += 2) {
      const float a = A * (float)e;
      tube(v3(R * d_sin(a), y0, zc + R * d_cos(a)), v3(R * d_sin(a), y1, zc + R * d_cos(a)), 0.05f, GL_GOLD, 4);
    }
    ell(0, 0, 0.4f, 0.2f, 0.2f, 0.14f, GL_BRONZE, 8, 4);
    bbox(-0.04f, -0.8f, 0.39f, 0.04f, 0.8f, 0.425f, 0.0f, GL_GOLD);
    for (int e = -1; e <= 1; e += 2)
      for (int k = 0; k < 3; ++k) {
        const float a = 0.27f * (float)e, y = 0.4f - 0.3f * (float)k;
        box_rot(v3(R * d_sin(a), y, zc + R * d_cos(a) + 0.01f), v3(0.025f, 0.16f, 0.02f),
                xf_mul(xf_rot_y(a), xf_rot_z((k & 1) ? -0.7f : 0.7f)), GL_GOLD);
      }
    shine(-0.07f, 0.07f, 0.54f, 0.04f);
    skip_outline();
  }
  end(&T.boss_shield);
}

// --- mini-bosses: golden trims (built after the common crown) -----------------------------------

// Royal scorpion: gold bands on the abdomen in place of the dark ones and a gold plate on the carapace.
void build_scorpion_elite(void) {
  const uint32_t gold = 0xF2C230, gold2 = 0xC9972A;
  begin();
  ell(0, 0.3f, -0.51f, 0.19f, 0.105f, 0.04f, gold, 8, 3);
  ell(0, 0.3f, -0.32f, 0.25f, 0.135f, 0.04f, gold, 8, 3);
  ell(0, 0.3f, -0.14f, 0.285f, 0.15f, 0.04f, gold, 8, 3);
  ell(0, 0.42f, 0.17f, 0.15f, 0.045f, 0.14f, gold2, 7, 2);
  end(&T.trim_scorpion);
}

// Terracotta general: golden pauldrons, belt and breastplate boss, red plume on the back of the head.
void build_warrior_elite(void) {
  const uint32_t gold = 0xF2C230;
  begin();
  ell(-0.45f, 1.37f, 0, 0.185f, 0.09f, 0.195f, gold, 6, 3);
  ell(0.45f, 1.37f, 0, 0.185f, 0.09f, 0.195f, gold, 6, 3);
  ell(0, 0.86f, 0, 0.375f, 0.06f, 0.305f, gold, 8, 2);
  ell(0, 1.18f, 0.3f, 0.1f, 0.1f, 0.05f, gold, 6, 3);
  ell(0, 1.18f, 0.335f, 0.045f, 0.045f, 0.03f, 0xD8402E, 5, 2);
  ell(0, 1.78f, -0.2f, 0.06f, 0.2f, 0.1f, 0xD8402E, 5, 3);
  end(&T.trim_warrior);
}

// Golden scarab: gold shell (elytra and thorax shield) over the turquoise one.
void build_scarab_elite(void) {
  const uint32_t gold = 0xF2C230, gold2 = 0xC9972A, gold_ink = 0x5A3A08;
  begin();
  ell_rot(v3(-0.1f, 0.074f, -0.06f), v3(0.108f, 0.046f, 0.2f), xf_mul(xf_rot_z(0.45f), xf_rot_x(-0.15f)), gold, 6, 4);
  ell_rot(v3(0.1f, 0.074f, -0.06f), v3(0.108f, 0.046f, 0.2f), xf_mul(xf_rot_z(-0.45f), xf_rot_x(-0.15f)), gold, 6, 4);
  ell(0, 0.034f, 0.13f, 0.127f, 0.082f, 0.097f, gold2, 5, 3);
  outline(0.022f, gold_ink);
  end(&T.trim_scarab);
}

// --- shots ---------------------------------------------------------------------------------

// Arrow of the terracotta archer (toward +Z, origin at the middle): light shaft, bronze tip, three
// red and white feathers (thin, no outline). Bigger than real: it must be readable from 30 m.
void build_arrow(void) {
  begin();
  tube(v3(0, 0, -0.55f), v3(0, 0, 0.36f), 0.032f, 0xE8C088, 4);
  cyl(v3(0, 0, 0.33f), v3(0, 0, 1), 0.065f, 0.0f, 0.22f, 0xD49A3A, 4);
  outline(0.024f);
  for (int k = 0; k < 3; ++k) {
    const float a = D_TWO_PI * (float)k / 3.0f + 0.5f, ca = d_cos(a), sa = d_sin(a);
    const uint32_t c = k ? 0xE8402E : 0xF6E8D0;
    const int p0 = mb_vert(&B, v3(0.025f * ca, 0.025f * sa, -0.56f)), p1 = mb_vert(&B, v3(0.12f * ca, 0.12f * sa, -0.5f));
    const int p2 = mb_vert(&B, v3(0.025f * ca, 0.025f * sa, -0.22f));
    mb_tri(&B, p0, p1, p2, c);                 // the two faces of the feather
    mb_tri(&B, p0, p2, p1, c);
  }
  skip_outline();
  end(&T.arrow);
}

// The gladiator's javelin: wooden shaft, iron neck, bronze tip (toward +Z).
void build_javelin(void) {
  begin();
  cyl(v3(0, 0, -1.0f), v3(0, 0, 1), 0.052f, 0.052f, 1.5f, GL_WOOD, 5);
  cyl(v3(0, 0, 0.5f), v3(0, 0, 1), 0.03f, 0.03f, 0.35f, GL_IRON, 4);
  cyl(v3(0, 0, 0.45f), v3(0, 0, 1), 0.068f, 0.068f, 0.09f, GL_BRONZE, 6);
  cone(v3(0, 0, 0.83f), v3(0, 0, 1), 0.09f, 0.24f, GL_BRONZE, 4);
  outline(0.025f);
  end(&T.javelin);
}

// --- monsters: poses -----------------------------------------------------------------------


// Scorpion: little legs scuttling in alternating pairs, pinching claws, arched tail.
void draw_scorpion(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  rise *= m.elite ? ELITE_SCALE : 1.0f;     // it sinks as deep as it is big
  const float tk = (float)g.tick;
  float yaw = m.yaw, pitch = 0.0f, y = m.pos.y - 1.1f * rise;
  float ph = m.phase * 1.2f, step = 0.3f, lift = 0.4f;
  // Tail: tilt of the base (0 flat backwards, pi/2 straight up) and bend of every joint.
  float tail0 = 0.95f, bend = 0.62f, sting = 0.62f, sway = 0.08f * d_sin(tk * 0.05f + (float)k * 1.7f);
  // Claws: outwards (spread), downwards (droop), fingers open (open).
  float spread = 0.06f * d_sin(ph), droop = 0.0f, open = 0.1f + 0.1f * d_sin(tk * 0.09f + (float)k * 2.0f);
  bool glow = false, stunned = false;
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  if (m.elite && m.el_act == EM_SLAM) {       // (0.6) royal scorpion, tail slam: the tail goes straight up, claws wide
    const float u = smooth01((float)m.el_t / 28.0f);
    tail0 = lerpf(tail0, 1.5f, u);
    bend = lerpf(bend, 0.16f, u) + 0.05f * d_sin(tk * 1.7f);
    sting = lerpf(sting, 0.25f, u);
    spread = 0.45f * u;
    open = 0.7f;
    flash = ((m.el_t >> 2) & 1) ? 120 : flash;
    glow = true;
  } else if (m.state == 1) {                  // winding up: tail high and quivering, claws wide open, "!"
    const float u = smooth01((1.0f - (float)m.state_t / 32.0f) * 3.0f);
    const float tw = 0.07f * d_sin(tk * 1.9f);
    tail0 = lerpf(tail0, 1.3f, u);
    bend = lerpf(bend, 0.42f, u) + tw;
    sting = lerpf(sting, 0.3f, u) - tw;
    spread = 0.5f * u;
    droop = -0.35f * u;
    open = lerpf(open, 0.75f, u);
    pitch = -0.1f * u;
    y += 0.03f * u;
    flash = ((m.state_t >> 2) & 1) ? 120 : flash;
    glow = true;
    push(&M.alert, at(m.pos.x, 1.55f * es + 0.05f * fabsf(d_sin(tk * 0.35f)), m.pos.z, 0.0f));
  } else if (m.state == 2) {                  // charge: low, claws forward, sting pointed forward
    ph = m.phase * 0.8f;
    step = 0.45f;
    tail0 = 1.4f;
    bend = 0.55f;
    sting = 0.6f;
    spread = -0.12f;
    droop = 0.1f;
    open = 0.3f;
    pitch = 0.07f;
    y -= 0.06f;
    glow = true;
  } else if (m.state == 3 && m.state_t > 24) {   // stunned against an obstacle: tail on the ground, claws limp
    stunned = true;
    yaw += 0.12f * d_sin(tk * 0.3f);
    tail0 = -0.22f + 0.05f * d_sin(tk * 0.21f);
    bend = 0.07f;
    sting = 0.25f;
    spread = 0.25f;
    droop = 0.3f;
    open = 0.45f;
    y -= 0.04f;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, yaw), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&T.scorpion_body, root, flash);
  // Legs: outwards, the front ones bent forward and the back ones backward; in alternating pairs
  // (right 1 with left 2...) they move forward lifting and backward resting on the ground.
  static const float LEG_A[4] = { 0.8f, 0.28f, -0.22f, -0.7f };
  for (int s = -1; s <= 1; s += 2)
    for (int l = 0; l < 4; ++l) {
      const float off = ((l + (s > 0)) & 1) ? D_PI : 0.0f;
      const float a = LEG_A[l] + step * d_sin(ph + off), up = lift * fmaxf(0.0f, d_cos(ph + off)) * fminf(1.0f, step * 3.0f);
      const Xform hip = xf_translate(v3((float)s * SCORPION_LEG_X, SCORPION_LEG_Y, SCORPION_LEG_Z0 + SCORPION_LEG_DZ * (float)l));
      const Xform r = xf_mul(xf_rot_y(s > 0 ? -a : D_PI + a), xf_rot_z(up * 0.5f));
      push(&T.scorpion_leg, xf_mul(root, xf_mul(hip, r)), flash);
    }
  // Claws and movable fingers.
  for (int s = -1; s <= 1; s += 2) {
    const float sx = (float)s;
    const Xform c = xf_mul(root, xf_mul(xf_translate(v3(sx * SCORPION_CLAW_X, SCORPION_CLAW_Y, SCORPION_CLAW_Z)),
                                        xf_mul(xf_rot_y(sx * spread), xf_rot_x(droop))));
    push(s > 0 ? &T.scorpion_claw_r : &T.scorpion_claw_l, c, flash);
    push(s > 0 ? &T.scorpion_finger_r : &T.scorpion_finger_l,
         xf_mul(c, xf_mul(xf_translate(v3(sx * SCORPION_FINGER_X, SCORPION_FINGER_Y, SCORPION_FINGER_Z)), xf_rot_y(-sx * open))), flash);
  }
  // Tail: segments chained from the base, each one bent towards the inside of the curve.
  Xform t = xf_mul(root, xf_mul(xf_translate(v3(0, SCORPION_TAIL_Y, SCORPION_TAIL_Z)), xf_mul(xf_rot_y(D_PI + sway), xf_rot_x(-tail0))));
  for (int s = 0; s < SCORPION_SEGS; ++s) {
    push(&T.scorpion_tail[s], t, flash);
    t = xf_mul(t, xf_mul(xf_translate(v3(0, 0, SCORPION_SEG)), xf_rot_x(-(s + 1 < SCORPION_SEGS ? bend : sting))));
  }
  push(&T.scorpion_sting, t, flash);
  const Vec3 tip = xf_point(t, SCORPION_STING_TIP);
  if (glow) {
    const float f = 0.55f + 0.2f * d_sin(tk * 0.8f);
    push(&M.glow[PC_FIRE], scaled(at(tip, 0.0f), f, f, f));
  }
  if (stunned) {
    const Vec3 head = xf_point(root, v3(0, 0.62f, 0.25f));
    for (int q = 0; q < 3; ++q) {
      const float a = tk * 0.2f + (float)q * 2.1f;
      push(&M.stars, at(head.x + 0.3f * d_cos(a), head.y + 0.05f * d_sin(a * 2.0f), head.z + 0.3f * d_sin(a), a * 1.5f));
    }
  }
  if (m.elite) {                              // (0.6) royal scorpion: gold bands and the crown on the carapace
    push(&T.trim_scorpion, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.43f, 0.2f)), xf_scale(0.95f, 0.95f, 0.95f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(at(m.pos.x, 0.0f, m.pos.z, m.yaw), es, 1.0f, es));
}

// Terracotta archer. It walks with the bow in the left hand; to shoot it kneels (right knee on the
// ground), turns sideways, raises the bow towards the sky and draws the string to the chin with the
// arrow nocked; once loosed, the string vibrates and the hand goes back, then it lowers the bow and
// stands up again.
void draw_archer(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  rise *= m.elite ? ELITE_SCALE : 1.0f;
  float kneel = 0.0f, raise = 0.0f, pull = 0.0f, rel = 0.0f;
  if (m.windup > 0) {
    const float u = 1.0f - (float)m.windup / (float)ARCHER_DRAW_FRAMES;
    kneel = smooth01(u / 0.3f);
    raise = smooth01((u - 0.1f) / 0.5f);
    pull = smooth01((u - 0.3f) / 0.55f);
    if (u > 0.3f) flash = ((m.windup >> 2) & 1) ? 90 : flash;
  } else if (m.state == 3) {
    const float r = (float)m.state_t / (float)ARCHER_REST_FRAMES;
    kneel = smooth01(r / 0.55f);
    raise = smooth01((r - 0.3f) / 0.45f);
    rel = smooth01((r - 0.5f) / 0.5f);
  }
  const float sw = d_sin(m.phase) * (1.0f - kneel);      // step
  const float twist = 1.0f * raise, lean = -0.12f * raise, elev = 0.7f;
  const Xform root = scaled(at(m.pos.x, m.pos.y - 1.7f * rise - 0.3f * kneel, m.pos.z, m.yaw + twist), sxz, sy, sxz);
  const Xform ub = about(v3(0, ARCHER_HIP_Y, 0), xf_rot_x(lean));       // torso (in root's coordinate system)
  push(&T.archer_body, xf_mul(root, ub), flash);
  // Legs: when walking they swing bending the knee; when kneeling the left one goes forward with
  // the foot on the ground, the right one has the knee on the ground and the shin stretched behind.
  for (int s = -1; s <= 1; s += 2) {
    const float leg = (float)s * sw;
    float thigh = 0.5f * leg, knee = 0.12f + 0.45f * fmaxf(0.0f, -d_cos(m.phase + (s > 0 ? D_PI : 0.0f))) * (1.0f - kneel);
    thigh = lerpf(thigh, s < 0 ? -1.45f : -0.15f, kneel);
    knee = lerpf(knee, s < 0 ? 1.45f : 1.62f, kneel);
    const Xform th = part(root, (float)s * ARCHER_HIP_X, ARCHER_HIP_Y, 0.0f, thigh);
    push(&T.archer_thigh, th, flash);
    push(&T.archer_shin, xf_mul(th, xf_mul(xf_translate(v3(0, -ARCHER_THIGH, 0)), xf_rot_x(knee))), flash);
  }
  // Everything in root's coordinate system (already turned by twist). When aiming, the arrow goes
  // from the chin (where the right hand draws the string) towards the target and upwards, and
  // passes through the bow hand: the left arm points where this line meets the sphere of its length.
  const float L = ARCHER_ARM - 0.04f;                    // from the shoulder to the grip
  const Vec3 sl = xf_point(ub, v3(-ARCHER_SH_X, ARCHER_SH_Y, 0.02f)), sr = xf_point(ub, v3(ARCHER_SH_X, ARCHER_SH_Y, 0.0f));
  const Vec3 dir = v3(-d_sin(twist) * d_cos(elev), d_sin(elev), d_cos(twist) * d_cos(elev));
  const Vec3 chin = xf_point(ub, v3(0.05f, 1.36f, 0.1f));
  Vec3 aim;
  {
    const Vec3 w = chin - sl;
    const float b = dot(dir, w), disc = b * b - dot(w, w) + L * L;
    aim = chin + dir * (-b + sqrtf(fmaxf(0.0f, disc))) - sl;
  }
  const Vec3 down = v3(0.0f, -d_cos(0.35f * sw), -d_sin(0.35f * sw));   // at rest: it dangles and swings
  const Vec3 adir = normalize(down + (normalize(aim) - down) * raise);
  const Vec3 hand_l = sl + adir * L;
  push(&T.archer_arm_l, xf_mul(root, hang(sl, hand_l)), flash);
  // Bow in the fist: at rest along the arm, when aiming straight on the line of the arrow.
  Vec3 bz = normalize(v3(0, 0, 1) + (dir - v3(0, 0, 1)) * raise);
  Vec3 by = normalize(adir * -1.0f + (normalize(v3(0, 1, 0) - dir * dir.y) + adir) * raise);
  by = normalize(by - bz * dot(by, bz));
  Xform bow = xf_axes(cross(by, bz), by, bz);
  bow.p = hand_l;
  push(&T.bow, xf_mul(root, bow), flash);
  // String drawn to the chin (after the shot it vibrates), arrow nocked: three in a fan if the shot
  // is a burst (m.hitmask, bit 0, see shoot_arrow).
  const float full = -length(chin - hand_l);
  float nz = lerpf(ARCHER_STRING_Z, full, pull);
  if (rel > 0.0f) nz += 0.05f * rel * d_sin((float)g.ui_tick * 2.6f);
  const Vec3 nock = xf_point(bow, v3(0, 0, nz));
  for (int s = -1; s <= 1; s += 2) {
    const Vec3 a = xf_point(bow, v3(0, (float)s * ARCHER_BOW_TIP, ARCHER_STRING_Z)), d = nock - a;
    push(&T.bow_string, xf_mul(root, xf_mul(xf_translate(a), xf_mul(xf_align_y(normalize(d)), xf_scale(1.0f, length(d), 1.0f)))), flash);
  }
  if (pull > 0.05f) {
    const Xform nk = xf_mul(bow, xf_translate(v3(0, 0, nz)));
    const int n = (m.hitmask & 1u) ? 3 : 1;
    for (int a = 0; a < n; ++a)
      push(&T.arrow, xf_mul(root, xf_mul(nk, xf_mul(xf_rot_y(0.16f * (float)(a - n / 2)), xf_translate(v3(0, 0, 0.55f))))), flash);
  }
  // Right arm: the hand goes to the string (after the shot it stays there and moves back a little),
  // the elbow high and back; when walking it dangles. In two pieces from the shoulder to the hand.
  const Vec3 rest = sr + v3(0.03f, -0.46f, 0.08f + 0.18f * sw);
  const Vec3 grip = xf_point(bow, v3(0.02f, 0.0f, (rel > 0.0f ? full - 0.1f * rel : nz) - 0.02f));
  Vec3 hand = rest + (grip - rest) * smooth01(raise * 1.4f);
  const Vec3 hint = normalize(v3(0.25f, 0.0f, -1.0f) + (v3(0.45f, 0.5f, 0.0f) - dir) * raise);
  const Vec3 el = elbow_ik(sr, &hand, ARCHER_UPPER, ARCHER_FORE, hint);
  push(&T.archer_upper_r, xf_mul(root, hang(sr, el)), flash);
  push(&T.archer_fore_r, xf_mul(root, hang(el, hand)), flash);
  if (m.rise == 0) push(monster_shadow(g, m), xf_translate(v3(m.pos.x, 0.0f, m.pos.z)));
}

// Scarab: flies with the wings flapping; the golden scarab dives nose down along its lane.
void draw_scarab(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  const float tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const bool dive = m.elite && m.el_act == EM_DIVE;          // golden scarab: nose down along its lane
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(dive ? 0.5f : 0.15f)), sxz, sy, sxz);
  if (dive && ((m.el_t >> 2) & 1)) flash = 110;
  push(&T.scarab_body, root, flash);
  const float w = 0.55f * d_sin(tk * 1.9f + (float)k);
  push(&T.scarab_wing_r, xf_mul(root, xf_rot_z(w)), flash);
  push(&T.scarab_wing_l, xf_mul(root, xf_rot_z(-w)), flash);
  if (m.elite) {
    push(&T.trim_scarab, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.1f, 0.15f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.7f * es, 1.0f, 0.7f * es)));
}

// Terracotta warrior: holds the halberd upright; to strike it raises it above the head with both
// hands and brings it down in front of itself, then raises it again slowly.
void draw_warrior(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float tall = 1.0f, arm_r = 0.1f + d_sin(m.phase) * 0.12f, arm_l = -d_sin(m.phase) * 0.45f, roll = 0.0f;
  float halb = 0.12f, lean = 0.0f;
  if (m.state == 1) {
    const float k2 = 1.0f - (float)m.state_t / (m.elite ? 36.0f : 30.0f);
    flash = ((m.state_t >> 2) & 1) ? 110 : flash;
    if (k2 < 0.8f) {
      const float u = smooth01(k2 / 0.8f);
      tall = 1.0f + 0.07f * u;
      arm_r = arm_l = -2.75f * u;
      roll = 0.72f * u;
      halb = 0.12f - 1.1f * u;
      lean = -0.1f * u;
    } else {
      const float u = (k2 - 0.8f) / 0.2f;
      tall = 1.07f - 0.1f * u;
      arm_r = arm_l = -2.75f + 1.45f * u;
      roll = 0.72f;
      halb = -0.98f + 3.0f * u;
      lean = -0.1f + 0.32f * u;
    }
  } else if (m.state == 3) {
    const float e = smooth01((float)m.state_t / 30.0f * 1.4f);   // 1 right after the blow, then 0
    tall = 1.0f - 0.03f * e;
    arm_r = arm_l = -1.3f * e;
    roll = 0.72f * e;
    halb = 0.12f + 1.9f * e;
    lean = 0.22f * e;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 1.8f * rise * es, m.pos.z, m.yaw), xf_rot_x(lean)), sxz, sy * tall, sxz);
  push(&T.warrior_body, root, flash);
  if (m.elite) {                          // terracotta general: golden armour and the crown
    push(&T.trim_warrior, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.88f, -0.01f)), xf_scale(1.55f, 1.55f, 1.55f))), flash);
  }
  const Xform ar = limb(xf_identity(), WARRIOR_SH_X, WARRIOR_SH_Y, 0.05f, arm_r, -roll);
  push(&T.warrior_arm_r, xf_mul(root, ar), flash);
  push(&T.warrior_arm_l, limb(root, -WARRIOR_SH_X, WARRIOR_SH_Y, 0.05f, arm_l, roll), flash);
  push(&T.halberd, xf_mul(root, xf_mul(xf_translate(xf_point(ar, v3(0, -WARRIOR_ARM, 0.04f))), xf_rot_x(halb))), flash);
  push(&T.warrior_leg, part(root, -WARRIOR_HIP_X, WARRIOR_HIP_Y, 0.0f, d_sin(m.phase) * 0.6f), flash);
  push(&T.warrior_leg, part(root, WARRIOR_HIP_X, WARRIOR_HIP_Y, 0.0f, -d_sin(m.phase) * 0.6f), flash);
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// --- boss: poses ---------------------------------------------------------------------------

// Pose of the giant Gladiator, computed only from its state (walk, action in progress, roar,
// defeat). In an anonymous namespace like the other types of this file: only this file sees it.
namespace {
struct BossPose {
  float lean, twist, drop;      // torso forward/back (on the feet), turned, lowered (m)
  float arm_r, arm_l;           // sword arm and shield arm (like the characters: -pi/2 forward)
  float roll_r, roll_l;         // arms outwards (+) or towards the body (-); with the arm forward
                                // (arm -pi/2) the roll takes it sideways, horizontal (the sweep)
  float head;                   // head: up (-) or down (+)
  float wrist;                  // gladius relative to the arm (pi/2: along the arm)
  float leg_l, leg_r;
  float shield;                 // shield turned forward, in front of the chest (0..1, the charge)
  bool sword;                   // gladius in hand (otherwise in the scabbard, while throwing)
  bool javelin;                 // javelin in hand
  bool stars;                   // stunned: little stars around the helmet
};
}  // namespace

const float BOSS_ACT_THROW = 30.0f;            // "standard" frame of the javelin throw
const float BOSS_REST_R = -0.35f, BOSS_REST_L = -0.8f, BOSS_REST_ROLL_L = -0.3f, BOSS_REST_WRIST = 0.55f;

// Time of the "standard" action: in the advanced phases the wind-up (b.wind frames) is shorter,
// so the pose goes through it faster up to the blow (nom); after the blow it runs the same.
static float act_time(const Boss& b, float nom) {
  const float t = (float)b.act_t, w = (float)(b.wind > 0 ? b.wind : 1);
  return t < w ? t * nom / w : nom + (t - w);
}

// Pose of the run with the shield in front (u: how far it is lowered, s: running step).
static void rush_pose(BossPose* p, float u, float s, float run) {
  p->drop = 0.42f * u + 0.06f * run * fabsf(s);
  p->lean = 0.3f * u + 0.12f * run;
  p->head = 0.2f * u;
  p->arm_l = lerpf(BOSS_REST_L, -1.45f, u);
  p->roll_l = lerpf(BOSS_REST_ROLL_L, -0.78f, u);
  p->shield = u;
  p->arm_r = lerpf(BOSS_REST_R, 0.35f, u) + 0.15f * run * s;
  p->roll_r = 0.28f * u;
  p->wrist = lerpf(BOSS_REST_WRIST, 1.25f, u);
  p->leg_l = lerpf(-0.3f * u, 0.85f * s, run);
  p->leg_r = lerpf(0.45f * u, -0.85f * s, run);
}

static void boss_pose(const Game& g, const Boss& b, BossPose* p) {
  const float br = d_sin((float)g.tick * 0.05f);           // breathing
  p->lean = 0.0f; p->twist = 0.0f; p->drop = 0.03f * br;
  p->arm_r = BOSS_REST_R + 0.05f * br; p->arm_l = BOSS_REST_L; p->roll_r = 0.0f; p->roll_l = BOSS_REST_ROLL_L;
  p->head = 0.0f; p->wrist = BOSS_REST_WRIST; p->leg_l = p->leg_r = 0.0f;
  p->shield = 0.0f;
  p->sword = true; p->javelin = false; p->stars = false;
  if (!b.alive) {
    // Defeated: buckles at the knees, collapses forward and sinks into the dust.
    const float t = (float)b.dead_t;
    const float kneel = span(t, 0.0f, 20.0f), fall = span(t, 20.0f, 44.0f), sink = span(t, 40.0f, 72.0f);
    p->drop = 0.9f * kneel + 2.2f * sink;
    p->lean = 0.22f * kneel + 1.2f * fall * fall;
    p->leg_l = p->leg_r = -1.1f * kneel;
    p->arm_r = lerpf(BOSS_REST_R, 0.25f, kneel);
    p->arm_l = lerpf(BOSS_REST_L, 0.1f, kneel);
    p->roll_r = 0.3f * kneel;
    p->roll_l = 0.2f * kneel;
    p->head = 0.4f * kneel;
    p->wrist = lerpf(BOSS_REST_WRIST, 1.5f, kneel);
    return;
  }
  if (b.roar > 0) {
    // Roar between one phase and the next: arms wide and up, head back.
    const float u = span((float)(70 - b.roar), 0.0f, 10.0f) * span((float)b.roar, 0.0f, 10.0f);
    p->arm_r = lerpf(p->arm_r, -2.2f, u);
    p->arm_l = lerpf(p->arm_l, -2.2f, u);
    p->roll_r = 0.8f * u;
    p->roll_l = 0.8f * u;
    p->head = -0.45f * u;
    p->lean = -0.1f * u;
    return;
  }
  switch (b.act) {
    case BA_NONE: {
      // Heavy walk: legs and arms in alternating steps (sword with the left leg, shield with the
      // right), the torso going up and down and turning a little, the crest swaying.
      const float s = d_sin(b.phase), a = clampf(b.amp, 0.0f, 1.2f);
      p->leg_l = 0.6f * s * a;
      p->leg_r = -0.6f * s * a;
      p->arm_r += 0.3f * s * a;
      p->arm_l -= 0.2f * s * a;
      p->roll_l += 0.06f * fabsf(s) * a;            // the shield bobs
      p->drop += 0.1f * a * fabsf(s);
      p->twist = -0.09f * s * a;
      p->lean = 0.06f * a;
      p->head = 0.05f * a * d_sin(b.phase * 2.0f + 0.6f);
      break;
    }
    case BA_JAVELIN: {
      // Javelins: takes a javelin from the quiver, cocks it behind the head and throws it.
      const float t = act_time(b, BOSS_ACT_THROW);
      p->sword = false;
      const float reach = span(t, 0.0f, 8.0f), cock = span(t, 24.0f, 30.0f), follow = span(t, 30.0f, 35.0f), back = span(t, 35.0f, 44.0f);
      float a = lerpf(BOSS_REST_R, -3.55f, reach);
      a = lerpf(a, -2.3f, cock);
      a = lerpf(a, -1.1f, follow);
      p->arm_r = lerpf(a, BOSS_REST_R, back);
      p->twist = lerpf(-0.35f * reach, 0.25f, cock) * (1.0f - back);
      p->lean = (lerpf(-0.08f * reach, 0.14f, cock)) * (1.0f - back);
      p->head = -0.1f * reach * (1.0f - cock);
      p->arm_l = lerpf(BOSS_REST_L, -1.3f, reach * (1.0f - back));
      p->javelin = t >= 5.0f && t < BOSS_ACT_THROW;
      break;
    }
    case BA_SLAM: {
      // Ground slam: sword up in an instant and down to the ground along the line of the crack.
      const float t = act_time(b, 14.0f);
      const float up = span(t, 0.0f, 10.0f), slam = span(t, 10.0f, 16.0f), rec = span(t, 40.0f, 60.0f);
      float a = lerpf(BOSS_REST_R, -3.0f, up);
      a = lerpf(a, -0.5f, slam);
      p->arm_r = lerpf(a, BOSS_REST_R, rec);
      p->roll_r = -0.62f * slam * (1.0f - rec);
      p->wrist = lerpf(BOSS_REST_WRIST, 1.2f, up) * (1.0f - rec) + BOSS_REST_WRIST * rec;
      p->lean = (lerpf(-0.12f * up, 0.36f, slam)) * (1.0f - rec);
      p->drop = (0.32f * slam) * (1.0f - rec);
      p->head = (-0.15f * up + 0.25f * slam) * (1.0f - rec);
      p->twist = 0.12f * slam * (1.0f - rec);
      p->arm_l = lerpf(BOSS_REST_L, -0.4f, up * (1.0f - rec));
      p->roll_l = lerpf(BOSS_REST_ROLL_L, 0.5f, up * (1.0f - rec));
      if (t > 16.0f && t < 40.0f) p->arm_r += 0.03f * d_sin(t * 2.5f);
      break;
    }
    case BA_SUMMON: {
      // Calls the reinforcements: sword and shield up, head back.
      const float t = (float)b.act_t;
      const float u = span(t, 0.0f, 12.0f) * (1.0f - span(t, 30.0f, 40.0f));
      p->arm_r = lerpf(BOSS_REST_R, -2.9f, u);
      p->arm_l = lerpf(BOSS_REST_L, -2.6f, u);
      p->roll_r = 0.35f * u;
      p->roll_l = 0.35f * u;
      p->head = -0.4f * u;
      p->lean = -0.12f * u;
      p->wrist = lerpf(BOSS_REST_WRIST, 1.4f, u);
      break;
    }
    case BA_SWEEP: {
      // Sweep: arm almost horizontal with the sword brought back to the side (with the arm
      // forward, roll turns it horizontal; the torso winds up and lowers), then the wide, low
      // sword stroke from right to left in front of itself, and the recovery.
      const float t = act_time(b, 33.0f);
      const float load = span(t, 0.0f, 24.0f), cut = span(t, 31.0f, 37.0f), rec = span(t, 46.0f, 71.0f);
      const float k = (1.0f - rec), shake = t > 24.0f && t < 31.0f ? 0.03f * d_sin(t * 2.7f) : 0.0f;
      p->arm_r = lerpf(lerpf(BOSS_REST_R, -1.45f, load), -1.25f, cut) * k + BOSS_REST_R * rec;
      p->roll_r = (lerpf(1.9f * load, -1.15f, cut) + shake) * k;
      p->wrist = lerpf(BOSS_REST_WRIST, 1.45f, load) * k + BOSS_REST_WRIST * rec;
      p->twist = lerpf(0.45f * load, -0.5f, cut) * k;
      p->lean = lerpf(-0.06f * load, 0.24f, cut) * k;
      p->drop += (0.24f * load + 0.14f * cut) * k;
      p->head = lerpf(-0.08f * load, 0.15f, cut) * k;
      p->arm_l = lerpf(BOSS_REST_L, -0.45f, load * k);
      p->roll_l = lerpf(BOSS_REST_ROLL_L, 0.45f, load * k);
      p->leg_l = -0.25f * load * k;
      p->leg_r = 0.2f * load * k;
      break;
    }
    case BA_RUSH: {
      if (b.act_t < b.wind) {
        // Crouches behind the shield, one leg back for the push, scraping the sand.
        const float u = span((float)b.act_t, 0.0f, (float)b.wind * 0.45f);
        rush_pose(p, u, 0.0f, 0.0f);
        p->leg_r += 0.22f * u * d_sin((float)b.act_t * 0.75f);
        p->head = 0.2f * u + 0.04f * d_sin((float)b.act_t * 0.75f);
      } else if (b.run < b.lane) {
        rush_pose(p, 1.0f, d_sin(b.phase), 1.0f);      // runs head down behind the shield
      } else {
        // Run ended without crashing: brakes by digging in its feet, then straightens up.
        const float u = 1.0f - span((float)(b.act_t - b.end_t), 6.0f, 28.0f);
        rush_pose(p, u, 0.0f, 0.0f);
        p->lean = lerpf(0.0f, -0.1f, u);
        p->leg_l = -0.35f * u;
        p->leg_r = -0.1f * u;
      }
      break;
    }
    case BA_STUN: {
      // Stunned: the knees give way, the torso slumps and sways, arms down, the little stars.
      const float t = (float)b.act_t, w = (float)b.wind;
      const float u = span(t, 0.0f, 8.0f) * (1.0f - span(t, w - 16.0f, w));
      const float wob = d_sin(t * 0.21f);
      p->drop = 0.3f * u + 0.05f * u * wob;
      p->lean = 0.2f * u;
      p->head = 0.42f * u;
      p->twist = 0.12f * u * wob;
      p->leg_l = -0.55f * u;
      p->leg_r = -0.4f * u;
      p->arm_r = lerpf(p->arm_r, 0.15f, u);
      p->roll_r = 0.15f * u;
      p->wrist = lerpf(BOSS_REST_WRIST, 1.45f, u);
      p->arm_l = lerpf(BOSS_REST_L, 0.05f, u);
      p->roll_l = lerpf(BOSS_REST_ROLL_L, 0.3f, u);
      p->stars = t < w - 10.0f;
      break;
    }
    default: break;
  }
}

// The giant Gladiator with its pose, weapons and shadow (alive, or falling after the defeat).
void draw_gladiator(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  BossPose p;
  boss_pose(g, b, &p);
  const float sy = 1.0f + b.sq * 0.5f, sxz = 1.0f - 0.25f * b.sq;
  const Xform base = scaled(xf_mul(at(b.pos + v3(0, -p.drop, 0), b.face), xf_rot_x(p.lean)), sxz, sy, sxz);
  // Legs (not turned with the torso), then the torso turned at the hips with head, arms and weapons.
  push(&T.boss_leg_l, part(base, -BOSS_HIP_X, BOSS_HIP_Y, 0.0f, p.leg_l), flash, dim);
  push(&T.boss_leg_r, part(base, BOSS_HIP_X, BOSS_HIP_Y, 0.0f, p.leg_r), flash, dim);
  const Xform up = xf_mul(base, about(v3(0, BOSS_HIP_Y, 0), xf_mul(xf_rot_y(p.twist), xf_rot_z(b.sway))));
  push(&T.boss_body, up, flash, dim);
  push(&T.boss_head, xf_mul(up, about(v3(0, BOSS_NECK_Y, 0), xf_mul(xf_rot_y(-0.6f * p.twist), xf_rot_x(p.head)))), flash, dim);
  const Xform ar = limb(xf_identity(), BOSS_SH_X, BOSS_SH_Y, 0.0f, p.arm_r, p.roll_r);
  const Xform al = limb(xf_identity(), -BOSS_SH_X, BOSS_SH_Y, 0.0f, p.arm_l, -p.roll_l);
  push(&T.boss_arm_r, xf_mul(up, ar), flash, dim);
  push(&T.boss_arm_l, xf_mul(up, al), flash, dim);
  const Vec3 hand_r = xf_point(ar, v3(0, -BOSS_ARM, 0.05f)), hand_l = xf_point(al, v3(0, -BOSS_ARM, 0.05f));
  if (p.sword) {
    push(&T.boss_sword, xf_mul(up, xf_mul(ar, xf_mul(xf_translate(v3(0, -BOSS_ARM, 0.05f)), xf_rot_x(p.wrist)))), flash, dim);
  } else {
    push(&T.boss_sword, xf_mul(up, boss_scabbard()), flash, dim);      // in the scabbard: the hilt shows
  }
  if (p.javelin) push(&T.javelin, xf_mul(up, xf_mul(xf_translate(hand_r), xf_rot_x(-0.2f))), flash, dim);   // almost horizontal: visible from above
  // Shield: turned a little outwards, straight in front during the charge.
  const float sh_yaw = -0.25f * (1.0f - p.shield), sh_tilt = -0.25f * (p.arm_l - BOSS_REST_L) * (1.0f - p.shield);
  push(&T.boss_shield, xf_mul(up, xf_mul(xf_translate(hand_l), xf_mul(xf_rot_y(sh_yaw), xf_rot_x(sh_tilt)))), flash, dim);
  if (p.stars) {
    // Stunned: four big stars circling around the helmet.
    const Vec3 c = xf_point(up, v3(0, BOSS_NECK_Y + 1.15f, 0.1f));
    for (int q = 0; q < 4; ++q) {
      const float a = (float)b.act_t * 0.16f + (float)q * D_HALF_PI;
      push(&M.stars, scaled(at(c.x + 1.0f * d_cos(a), c.y + 0.15f * d_sin(a * 2.0f), c.z + 1.0f * d_sin(a), a * 1.5f), 4.6f, 4.6f, 4.6f));
    }
  }
  if (b.alive) push(shadow(g, 3), xf_translate(v3(b.pos.x, 0.0f, b.pos.z)));
}

// The gladiator's hand when it releases the javelins (boss coordinates): the drawn ones start there.
static Vec3 boss_throw_hand(const Game& g, const Boss& b) {
  Boss t = b;
  t.alive = true;
  t.roar = 0;
  t.act = BA_JAVELIN;
  t.act_t = t.wind = b.act == BA_JAVELIN && b.wind > 0 ? b.wind : (int)BOSS_ACT_THROW;
  BossPose p;
  boss_pose(g, t, &p);
  const Xform base = xf_mul(at(b.pos + v3(0, -p.drop, 0), b.face), xf_rot_x(p.lean));
  const Xform up = xf_mul(base, about(v3(0, BOSS_HIP_Y, 0), xf_rot_y(p.twist)));
  return xf_point(xf_mul(up, limb(xf_identity(), BOSS_SH_X, BOSS_SH_Y, 0.0f, p.arm_r, p.roll_r)), v3(0, -BOSS_ARM, 0.05f));
}

// --- shots: drawing ------------------------------------------------------------------------

// Archer's arrow: in flight, tilted along the parabola; stuck in the ground (life <= 0, see
// update_arrow) it stays with the tip in the ground and in the end sinks in. The arrows already
// start from the drawn bow (ARCHER_NOCK_*, shoot_arrow).
void draw_arrow(const Game& g, const Shot& s) {
  const float hv = sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z);
  const Xform r = xf_mul(at(s.pos, s.yaw), xf_rot_x(-d_atan2(s.vel.y, hv)));
  if (s.life > 0) {
    push(&T.arrow, r);
    push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, ground_under(g, v3(s.pos.x, 9.0f, s.pos.z)) + 0.01f, s.pos.z)),
                           xf_scale(0.55f, 1.0f, 0.55f)));
  } else {
    const float sink = 0.32f + 0.3f * clampf(1.0f + (float)s.life / 8.0f, 0.0f, 1.0f);
    push(&T.arrow, xf_mul(r, xf_translate(v3(0, 0, sink - 0.55f))));
  }
}

// Javelin: tilted along the trajectory, tip forward. The ones just thrown by the gladiator start
// from the drawn hand: for the first frames they are moved a little towards it (only in the
// drawing; the game makes them start from boss_javelin_start, launch_javelins).
void draw_javelin(const Game& g, const Shot& s) {
  Vec3 p = s.pos;
  if (s.owner == -2 && s.life < 12) {
    const Boss& b = g.boss;
    const Vec3 hand = boss_throw_hand(g, b);
    const float u = 1.0f - (float)s.life / 12.0f;
    p = p + (hand - boss_javelin_start(b)) * (u * u);
  }
  const float hv = sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z);
  push(&T.javelin, xf_mul(at(p, s.yaw), xf_rot_x(-d_atan2(s.vel.y, hv))));
}

}  // namespace look

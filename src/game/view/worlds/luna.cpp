// Luna (Moon, 0.7): the look of its creatures. The meshes and the poses of the four monsters (lunar
// flea, crater mole, spitter, regolith golem) and the trims of their three mini-bosses (queen flea,
// giant mole, ancient golem). The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h; the states shared with the rules in game/sim/worlds/luna.h (what each field means
// for each monster: the head of game/sim/worlds/luna.cpp).
//
// Seen from the play camera they must read at a glance on the grey ground of the Moon: each has its
// own colour (the flea violet, the mole warm brown with a pink nose, the spitter green with violet
// crystals, the golem dark slate with glowing cracks) and its own shape from above (the flea's big
// hind legs, the mole's pale claws and its mound, the spitter's eyes on stalks, the golem's bulk).
// Every move is shown before it lands: the flea flattens and quivers before its pounce, the mole's
// mound swells and shakes over the circle, the spitter's cheeks swell, the golem lifts its foot; all
// of them flash while they wind up, as the Earth's monsters do.
#include "game/view/draw_int.h"
#include "game/sim/worlds/luna.h"

namespace look {

namespace {

// Pivots of the parts (body coordinates, front +Z). The flea's body has its origin in its middle
// (Monster::fly is the height of the middle of the body): the legs reach FLEA_REST down, to the
// ground; its hind legs hang from (+-FLEA_HIP_X, FLEA_HIP_Y, FLEA_HIP_Z). The mole's claws from its
// shoulders (+-MOLE_SH_X, MOLE_SH_Y, MOLE_SH_Z). The golem's arms from (+-GOLEM_SH_X, GOLEM_SH_Y), the
// fist at -GOLEM_ARM along them; its legs from (+-GOLEM_HIP_X, GOLEM_HIP_Y), the foot GOLEM_HIP_Y down.
const float FLEA_REST = 0.42f;                 // as FleaKind::rest in worlds/luna.cpp (the queen: as big as her scale)
const float FLEA_HIP_X = 0.13f, FLEA_HIP_Y = -0.02f, FLEA_HIP_Z = -0.1f;
const float MOLE_SH_X = 0.27f, MOLE_SH_Y = 0.36f, MOLE_SH_Z = 0.26f;
const float GOLEM_SH_X = 0.66f, GOLEM_SH_Y = 1.5f, GOLEM_ARM = 0.92f, GOLEM_HIP_X = 0.27f, GOLEM_HIP_Y = 0.7f;

// Colours.
const uint32_t FL_SKIN = 0xB46BD6, FL_SKIN2 = 0x8549AE, FL_BELLY = 0xEBC3F5, FL_DARK = 0x2E1838, FL_TIP = 0xFFE45C;
const uint32_t MO_FUR = 0xB27A4C, MO_FUR2 = 0x8A5734, MO_CREAM = 0xF2DEB8, MO_PINK = 0xFF8FAA, MO_CLAW = 0xF7EFDF;
const uint32_t MO_LENS = 0x1F2A3A, MO_BRASS = 0xD9A040, MO_DIRT = 0xA48C6C, MO_DIRT2 = 0x6E5C46;   // (the mound: freshly dug, darker than the ground)
const uint32_t SP_SKIN = 0x4FC79E, SP_SKIN2 = 0x2E9677, SP_BELLY = 0xF2E8AA, SP_MOUTH = 0x5E1830, SP_CRYSTAL = 0xA77BF0, SP_CRYSTAL2 = 0xDCCBFF;
const uint32_t GO_ROCK = 0x666C80, GO_ROCK2 = 0x8D93A6, GO_DARK = 0x464B5C, GO_GLOW = 0x8CF5E6;
const uint32_t GOLD = 0xF2C230, GOLD_INK = 0x5A3A08;

// Moon's meshes (built by the functions below, freed with the models).
struct LunaMeshes {
  Mesh flea_body, flea_leg[2];                 // flea: body (origin in its middle), the hind legs (left, right: pivot at the hip)
  Mesh mole_body, mole_claw[2], mole_mound;    // mole: body, the claws (left, right: pivot at the shoulder), the mound under the ground
  Mesh spitter_body, spitter_cheeks;           // spitter: body; the cheeks (they swell)
  Mesh golem_body, golem_arm, golem_leg;       // golem: body, an arm (pivot at the shoulder), a leg (pivot at the hip)
  Mesh boulder;                                // the ancient golem's boulder, held over its head before the throw
  Mesh trim_flea, trim_mole_claw, trim_golem;  // the mini-bosses' trims, on the body (and the claws) of their kind
};
LunaMeshes LU;

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PULCE LUNARE (the swarm): a round violet flea as big as a cat, with a light belly, two darker bands
// on the abdomen, big cartoon eyes, two antennae with yellow tips, four thin front legs; the two big
// hind legs (thick thigh, thin shin) stick out behind and above it: from above, a violet ball with a
// V at its back. The legs are separate: they stretch when it jumps.
void build_flea(void) {
  begin();
  ell_rot(v3(0, 0.05f, -0.08f), v3(0.23f, 0.2f, 0.27f), xf_rot_x(-0.25f), FL_SKIN, 8, 5);       // abdomen, tilted up at the back
  ell(0, 0.02f, 0.15f, 0.16f, 0.15f, 0.15f, FL_SKIN, 7, 4);                                     // head
  ell(0, -0.08f, 0.0f, 0.17f, 0.09f, 0.21f, FL_BELLY, 6, 3);                                   // belly
  outline(0.022f);
  ell_rot(v3(0, 0.055f, -0.12f), v3(0.235f, 0.205f, 0.04f), xf_rot_x(-0.25f), FL_SKIN2, 8, 2);  // bands
  ell_rot(v3(0, 0.08f, -0.24f), v3(0.18f, 0.16f, 0.035f), xf_rot_x(-0.25f), FL_SKIN2, 7, 2);
  eye(-0.07f, 0.1f, 0.26f, 0.065f, 0.032f);
  eye(0.07f, 0.1f, 0.26f, 0.065f, 0.032f);
  cone(v3(0, -0.04f, 0.28f), v3(0, -0.8f, 0.6f), 0.025f, 0.13f, FL_DARK, 3);                   // proboscis
  for (int s = -1; s <= 1; s += 2) {
    const float sx = (float)s;
    tube(v3(sx * 0.05f, 0.14f, 0.21f), v3(sx * 0.13f, 0.37f, 0.3f), 0.014f, FL_DARK, 3);        // antennae
    tube(v3(sx * 0.08f, -0.07f, 0.14f), v3(sx * 0.17f, -FLEA_REST, 0.22f), 0.016f, FL_DARK, 3); // front legs, down to the ground
    tube(v3(sx * 0.09f, -0.08f, 0.03f), v3(sx * 0.22f, -FLEA_REST, 0.03f), 0.016f, FL_DARK, 3);
  }
  unlit(true);
  ball(-0.13f, 0.38f, 0.3f, 0.04f, FL_TIP, 4, 2);
  ball(0.13f, 0.38f, 0.3f, 0.04f, FL_TIP, 4, 2);
  unlit(false);
  skip_outline();
  end(&LU.flea_body);
  // Hind legs: from the hip the thick thigh goes up, out and back to the knee, the thin shin comes
  // down to the foot on the ground.
  for (int side = 0; side < 2; ++side) {
    const float sx = side ? 1.0f : -1.0f;
    begin();
    const Vec3 knee = v3(sx * 0.08f, 0.24f, -0.2f), foot = v3(sx * 0.11f, -FLEA_REST - FLEA_HIP_Y, -0.24f);
    ell_rot(knee * 0.5f, v3(0.06f, length(knee) * 0.55f, 0.06f), xf_align_y(normalize(knee)), FL_SKIN2, 5, 3);
    outline(0.02f);
    tube(knee, foot, 0.018f, FL_DARK, 3);
    ell(foot.x, foot.y + 0.01f, foot.z + 0.02f, 0.03f, 0.018f, 0.045f, FL_DARK, 4, 2);
    skip_outline();
    end(&LU.flea_leg[side]);
  }
}

// TALPA DEI CRATERI (the ambush): a plump mole of warm brown fur (from above it stands out on the grey),
// cream face and belly, a big pink nose, round goggles of a miner on its forehead, small pink feet and
// tail; its two pale shovel claws are separate (they dig, scratch, droop when it is stunned). Under the
// ground it is a mound of pale regolith that runs, with its pink nose peeking out in front.
void build_mole(void) {
  begin();
  ell(0, 0.4f, -0.04f, 0.38f, 0.36f, 0.42f, MO_FUR, 8, 5);                 // body: y 0.04..0.76
  ell(0, 0.42f, 0.3f, 0.25f, 0.24f, 0.22f, MO_FUR, 7, 4);                  // head
  ell(0, 0.36f, 0.48f, 0.13f, 0.11f, 0.14f, MO_CREAM, 6, 3);               // snout
  ell(0, 0.3f, 0.12f, 0.3f, 0.24f, 0.3f, MO_CREAM, 7, 3);                  // belly
  outline();
  ell(0, 0.68f, -0.08f, 0.2f, 0.08f, 0.3f, MO_FUR2, 6, 2);                 // darker stripe on the back
  ball(0, 0.39f, 0.63f, 0.075f, MO_PINK, 5, 3);                            // the nose
  for (int s = -1; s <= 1; s += 2) {
    const float sx = (float)s;
    cyl(v3(sx * 0.09f, 0.55f, 0.43f), v3(sx * 0.15f, 0.25f, 1.0f), 0.065f, 0.065f, 0.04f, MO_BRASS, 6);   // goggles: rim
    ell(sx * 0.095f, 0.555f, 0.47f, 0.05f, 0.05f, 0.02f, MO_LENS, 5, 2);                                 // ...and lens
    ell(sx * 0.2f, 0.06f, 0.05f, 0.09f, 0.05f, 0.13f, MO_PINK, 5, 2);                                   // feet
  }
  tube(v3(-0.12f, 0.56f, 0.4f), v3(-0.26f, 0.5f, 0.2f), 0.018f, MO_FUR2, 3);      // strap of the goggles
  tube(v3(0.12f, 0.56f, 0.4f), v3(0.26f, 0.5f, 0.2f), 0.018f, MO_FUR2, 3);
  cone(v3(0, 0.22f, -0.42f), v3(0, -0.2f, -1.0f), 0.04f, 0.16f, MO_PINK, 4);     // tail
  shine(-0.075f, 0.575f, 0.488f, 0.016f);
  shine(0.115f, 0.575f, 0.488f, 0.016f);
  skip_outline();
  end(&LU.mole_body);
  // Claws (shoulder frame, hanging along -Y and forward): a pink palm with three big pale claws.
  for (int side = 0; side < 2; ++side) {
    const float sx = side ? 1.0f : -1.0f;
    begin();
    ell(sx * 0.04f, -0.1f, 0.08f, 0.09f, 0.12f, 0.08f, MO_FUR, 5, 3);
    ell(sx * 0.05f, -0.2f, 0.14f, 0.11f, 0.05f, 0.1f, MO_PINK, 5, 2);
    for (int c = -1; c <= 1; ++c) cone(v3(sx * 0.05f + 0.06f * (float)c, -0.21f, 0.18f), v3(0.15f * (float)c, -0.35f, 1.0f), 0.032f, 0.16f, MO_CLAW, 3);
    outline(0.02f);
    end(&LU.mole_claw[side]);
  }
  // The mound (origin on the ground in its middle, front +Z): a dome of pale regolith with clods
  // around, the nose in front.
  begin();
  ell(0, 0.0f, -0.05f, 0.46f, 0.3f, 0.56f, MO_DIRT, 8, 3);
  for (int k = 0; k < 6; ++k) {
    const float a = 0.5f + 1.05f * (float)k;
    ball(0.44f * d_cos(a), 0.05f, -0.05f + 0.52f * d_sin(a), 0.1f, MO_DIRT2, 4, 2);
  }
  outline(0.025f);
  ball(0, 0.12f, 0.48f, 0.075f, MO_PINK, 5, 3);
  skip_outline();
  end(&LU.mole_mound);
}

// SPUTASASSI (the thrower): a squat green alien that eats rocks, as wide as it is tall, with a pale
// belly, a wide dark mouth, two eyes on short stalks on top (from above: two white dots) and three
// violet crystals on its back; four stubby legs. Its cheeks are separate: they swell with the stones.
void build_spitter(void) {
  begin();
  ell(0, 0.42f, 0.0f, 0.42f, 0.38f, 0.4f, SP_SKIN, 8, 5);                  // body: y 0.04..0.80
  ell(0, 0.33f, 0.16f, 0.3f, 0.24f, 0.26f, SP_BELLY, 7, 3);                // belly
  for (int k = 0; k < 4; ++k) {                                            // legs
    const float x = (k & 1) ? 0.2f : -0.2f, z = (k & 2) ? 0.16f : -0.18f;
    cyl(v3(x, 0.0f, z), v3(0, 1, 0), 0.08f, 0.08f, 0.14f, SP_SKIN2, 5);
  }
  for (int s = -1; s <= 1; s += 2) tube(v3((float)s * 0.11f, 0.7f, 0.06f), v3((float)s * 0.18f, 1.0f, 0.1f), 0.04f, SP_SKIN, 4);   // eye stalks
  outline();
  ell(0, 0.4f, 0.34f, 0.22f, 0.07f, 0.09f, SP_MOUTH, 6, 2);                // the mouth
  ell(0, 0.62f, -0.2f, 0.15f, 0.06f, 0.15f, SP_SKIN2, 6, 2);               // spots
  ell(0.26f, 0.52f, -0.08f, 0.08f, 0.05f, 0.09f, SP_SKIN2, 4, 2);
  ell(-0.27f, 0.45f, -0.14f, 0.07f, 0.04f, 0.08f, SP_SKIN2, 4, 2);
  skip_outline();
  for (int k = 0; k < 3; ++k) {                                            // crystals on its back
    const float a = -0.55f + 0.55f * (float)k;
    const Vec3 b = v3(0.2f * d_sin(a), 0.66f, -0.18f - 0.06f * (float)(k & 1));
    cone(b, v3(0.4f * d_sin(a), 1.0f, -0.55f), 0.075f, 0.3f - 0.06f * (float)(k & 1), k == 1 ? SP_CRYSTAL2 : SP_CRYSTAL, 4);
  }
  outline(0.022f, 0x2A1450);
  for (int s = -1; s <= 1; s += 2) eye((float)s * 0.18f, 1.06f, 0.12f, 0.11f, 0.05f);
  skip_outline();
  end(&LU.spitter_body);
  // Cheeks: two round pouches at the sides of the mouth (scaled around their middle: they swell).
  begin();
  ell(-0.27f, 0.44f, 0.2f, 0.14f, 0.13f, 0.13f, SP_SKIN, 6, 3);
  ell(0.27f, 0.44f, 0.2f, 0.14f, 0.13f, 0.13f, SP_SKIN, 6, 3);
  outline(0.02f);
  end(&LU.spitter_cheeks);
}

// GOLEM DI REGOLITE (the big one): a two-metre heap of dark slate rocks held together by glowing
// cracks: a massive chest with paler rocks on the shoulders, a small head sunk between them with two
// glowing eyes, a glowing forked crack on the chest; arms and short legs separate (it lifts a foot to stomp).
// From above: a dark block with two pale shoulder rocks and the glow. The boulder of the ancient golem.
void build_golem(void) {
  begin();
  bbox(-0.48f, 0.68f, -0.34f, 0.48f, 1.62f, 0.36f, 0.14f, GO_ROCK);         // chest: y 0.68..1.62
  bbox(-0.38f, 0.6f, -0.28f, 0.38f, 0.86f, 0.3f, 0.0f, GO_DARK);           // hips
  ell(-0.56f, 1.52f, 0.0f, 0.3f, 0.24f, 0.3f, GO_ROCK2, 6, 3);             // shoulder rocks
  ell(0.56f, 1.52f, 0.0f, 0.3f, 0.24f, 0.3f, GO_ROCK2, 6, 3);
  bbox(-0.21f, 1.55f, -0.12f, 0.21f, 1.92f, 0.26f, 0.07f, GO_ROCK2);       // head
  outline(0.04f);
  unlit(true);
  bbox(-0.15f, 1.72f, 0.255f, -0.05f, 1.78f, 0.272f, 0.0f, GO_GLOW);       // eyes
  bbox(0.05f, 1.72f, 0.255f, 0.15f, 1.78f, 0.272f, 0.0f, GO_GLOW);
  {                                                                        // the crack across the chest: a trunk that forks
    static const float C[4][4] = { { 0.0f, 1.52f, 0.03f, 1.2f }, { 0.03f, 1.2f, -0.2f, 0.92f }, { 0.03f, 1.2f, 0.24f, 0.98f },
                                   { -0.2f, 0.92f, -0.27f, 0.76f } };
    for (int k = 0; k < 4; ++k) {
      const Vec3 a = v3(C[k][0], C[k][1], 0.362f), b = v3(C[k][2], C[k][3], 0.362f), d = b - a;
      box_rot((a + b) * 0.5f, v3(0.035f, length(d) * 0.5f + 0.02f, 0.008f), xf_rot_z(-d_atan2(d.x, d.y)), GO_GLOW);
    }
  }
  bbox(-0.36f, 1.62f, -0.06f, -0.3f, 1.64f, 0.06f, 0.0f, GO_GLOW);        // cracks between the rocks, seen from above
  bbox(0.3f, 1.62f, -0.06f, 0.36f, 1.64f, 0.06f, 0.0f, GO_GLOW);
  unlit(false);
  skip_outline();
  end(&LU.golem_body);
  begin();                                                                 // arm: a rock and a big fist
  ell(0, -0.32f, 0, 0.2f, 0.36f, 0.2f, GO_ROCK, 6, 3);
  bbox(-0.22f, -GOLEM_ARM - 0.2f, -0.22f, 0.22f, -GOLEM_ARM + 0.24f, 0.22f, 0.08f, GO_ROCK2);
  outline(0.035f);
  unlit(true);
  bbox(-0.12f, -0.55f, 0.18f, 0.12f, -0.52f, 0.2f, 0.0f, GO_GLOW);         // a glowing seam at the elbow
  unlit(false);
  skip_outline();
  end(&LU.golem_arm);
  begin();                                                                 // leg: a pillar and a wide foot
  bbox(-0.17f, -0.5f, -0.17f, 0.17f, 0.02f, 0.17f, 0.0f, GO_DARK);
  bbox(-0.22f, -GOLEM_HIP_Y, -0.22f, 0.22f, -0.46f, 0.28f, 0.07f, GO_ROCK);
  outline(0.035f);
  end(&LU.golem_leg);
  begin();                                                                 // boulder: as big as the one in flight
  ell(0, 0, 0, 0.55f, 0.47f, 0.52f, 0x8F8576, 7, 4);
  ell(0.22f, 0.15f, 0.1f, 0.32f, 0.28f, 0.3f, 0xA39A8A, 5, 3);
  ell(-0.2f, -0.1f, 0.16f, 0.33f, 0.27f, 0.3f, 0x8F8576, 5, 3);
  outline(0.04f);
  end(&LU.boulder);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

// Queen flea: a white ruff around her neck and a golden band on her abdomen (the crown on her head).
void build_flea_elite(void) {
  begin();
  torus(xf_mul(xf_translate(v3(0, 0.05f, 0.07f)), xf_rot_x(D_HALF_PI - 0.3f)), 0.15f, 0.04f, 8, 3, 0xFFF8F0);
  outline(0.012f, 0x6A5A80);
  ell_rot(v3(0, 0.06f, -0.15f), v3(0.24f, 0.21f, 0.035f), xf_rot_x(-0.25f), GOLD, 8, 2);
  outline(0.012f, GOLD_INK);
  end(&LU.trim_flea);
}

// Giant mole: golden claws (over each of its claws).
void build_mole_elite(void) {
  begin();
  for (int c = -1; c <= 1; ++c) cone(v3(0.06f * (float)c, -0.21f, 0.2f), v3(0.15f * (float)c, -0.35f, 1.0f), 0.036f, 0.15f, GOLD, 3);
  outline(0.015f, GOLD_INK);
  end(&LU.trim_mole_claw);
}

// Ancient golem: clusters of glowing crystals on its shoulders and a glowing rune on its chest.
void build_golem_elite(void) {
  begin();
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 3; ++k) {
      const float a = 0.9f * (float)k - 0.9f;
      const Vec3 b = v3((float)s * (0.56f + 0.1f * d_sin(a)), 1.68f, 0.12f * d_cos(a + 1.0f));
      cone(b, v3((float)s * 0.35f + 0.25f * d_sin(a), 1.0f, 0.3f * d_cos(a)), 0.07f, 0.34f - 0.06f * (float)k, k == 1 ? 0xB9FFF4 : 0x7FE9FF, 4);
    }
  outline(0.02f, 0x10404A);
  unlit(true);
  torus(xf_mul(xf_translate(v3(0, 1.22f, 0.37f)), xf_rot_x(D_HALF_PI)), 0.16f, 0.025f, 8, 3, GO_GLOW);
  unlit(false);
  end(&LU.trim_golem);
}

// --- monsters: poses -----------------------------------------------------------------------

// Lunar flea and queen flea. Standing, the legs reach the ground; crouched (before a pounce) it flattens,
// folds its hind legs and quivers, flashing; in the air its hind legs kick back at the start, then
// it tucks them and reaches down to land, nose up while it rises and down while it falls; its shadow
// stays on the ground and shrinks as it rises. The queen's great leap: she flattens more, and flies
// with her legs spread.
void draw_flea(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const bool leap = m.elite && m.el_act == luna::EM_LEAP;
  float y = m.rise > 0 ? m.pos.y + FLEA_REST * es * (1.0f - rise) - 0.15f * es * rise : m.fly;
  float pitch = 0.0f, legs = 0.0f, yaw = m.yaw, flat = 0.0f;
  switch (m.state) {
    case luna::FLEA_CROUCH: {
      const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f;
      flat = (leap ? 0.4f : 0.28f) * smooth01(u * 3.0f);
      legs = 0.5f * smooth01(u * 3.0f);
      yaw += 0.08f * d_sin(tk * 2.3f + (float)k);
      pitch = 0.15f * smooth01(u * 3.0f);
      if ((m.state_t >> 2) & 1) flash = flash ? flash : (leap ? 150 : 110);
      break;
    }
    case luna::FLEA_LAND: {
      const float u = m.windup > 0 ? (float)m.state_t / (float)m.windup : 0.0f;
      flat = 0.2f * smooth01(u * 1.5f);
      legs = 0.3f * u;
      break;
    }
    default:
      if (m.windup > 0) {                                   // in the air (a hop, a pounce)
        const float u = 1.0f - (float)m.state_t / (float)m.windup;
        legs = u < 0.25f ? -1.0f + 2.0f * u : (u < 0.7f ? -0.5f + 0.5f * (u - 0.25f) / 0.45f : -0.35f * (u - 0.7f) / 0.3f);
        pitch = -0.45f * (1.0f - 2.0f * u);
        if (m.state == luna::FLEA_POUNCE && leap) legs *= 1.4f;
      } else {                                              // standing: it breathes, the antennae sway
        flat = 0.03f * d_sin(tk * 0.25f + (float)k * 1.3f);
      }
      break;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, yaw), xf_rot_x(pitch)), sxz * (1.0f + 0.5f * flat), sy * (1.0f - flat),
                            sxz * (1.0f + 0.3f * flat));
  push(&LU.flea_body, root, flash);
  for (int s = 0; s < 2; ++s) push(&LU.flea_leg[s], part(root, (s ? 1.0f : -1.0f) * FLEA_HIP_X, FLEA_HIP_Y, FLEA_HIP_Z, legs), flash);
  if (m.elite) {
    push(&LU.trim_flea, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.15f, 0.15f)), xf_scale(0.7f, 0.7f, 0.7f))), flash);
  }
  const float up = fmaxf(0.0f, y - m.pos.y - FLEA_REST * es), sh = 0.75f * es * clampf(1.0f - up * 0.25f, 0.5f, 1.0f);
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, m.pos.y + 0.012f, m.pos.z)), xf_scale(sh, 1.0f, sh)));
}

// Crater mole. Under the ground: the mound that runs (it bobs; over its circle it swells and shakes;
// along the giant mole's lane it stretches and races). Out: it pops out of its hole with its claws up,
// stays dizzy with the stars over its head, raises its claws to scratch (flashing) and swipes, waves
// them; it dives nose first, digging. The giant mole digs in the same way before its run.
void draw_mole(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  if (m.under || (m.rise > 0 && !m.elite)) {
    float sw = 1.0f, sh = 1.0f + 0.12f * d_sin(tk * 0.45f + (float)k * 1.9f), sl = 1.0f, dx = 0.0f;
    if (m.rise > 0) sh = 1.0f - rise;                     // it comes up from the ground as a mound
    if (m.state == luna::MOLE_MARK) {                     // over its circle: it swells and shakes
      const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f;
      sw = 1.0f + 0.25f * u;
      sh = 1.0f + 0.5f * u + 0.1f * d_sin(tk * 1.7f);
      dx = 0.05f * (1.0f + u) * d_sin(tk * 2.6f);
      if ((m.state_t >> 2) & 1) flash = 90;
    } else if (m.elite && m.el_act == luna::EM_DIG) {     // racing along its lane
      sl = 1.45f;
      sh = 1.1f + 0.15f * d_sin(tk * 1.2f);
    }
    const Xform root = scaled(at(m.pos.x + dx, 0.0f, m.pos.z, m.yaw), sxz * sw, sy * sh, sxz * sw * sl);
    push(&LU.mole_mound, root, flash);
    return;
  }
  float y = m.pos.y - 0.85f * rise * es, pitch = 0.0f, roll = 0.0f, yaw = m.yaw;
  float claw_p = -0.35f + 0.25f * d_sin(m.phase * 2.0f), claw_spread = 0.15f, alt = 0.0f;
  bool stars = false;
  const float out_u = m.windup > 0 ? (float)(m.windup - m.state_t) : 99.0f;     // frames since it sprang out
  if (m.state == luna::MOLE_DIVE) {                       // into the ground nose first, digging (the giant mole before its run too)
    const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f;
    pitch = 1.1f * smooth01(u * 1.6f);
    y -= 0.85f * es * smooth01((u - 0.3f) / 0.7f);
    claw_p = -1.4f;
    alt = 0.9f * d_sin(tk * 1.3f);
    if (m.elite && m.el_act == luna::EM_DIG && ((m.state_t >> 2) & 1)) flash = flash ? flash : 120;
  } else if (m.state == luna::MOLE_OUT) {
    if (out_u < 14.0f) {                                  // out of its hole with a hop, claws up
      const float u = out_u / 14.0f;
      y += 0.45f * es * d_sin(D_PI * u);
      claw_p = -2.6f;
      claw_spread = 0.6f;
    }
    if (m.el_cd > 0) {                                    // dizzy
      stars = out_u >= 10.0f;
      roll = 0.14f * d_sin(tk * 0.21f);
      yaw += 0.18f * d_sin(tk * 0.13f);
      if (out_u >= 14.0f) {
        claw_p = 0.15f;
        claw_spread = 0.35f;
      }
    } else if (m.el_t > 0) {                              // raising its claws to scratch
      const float u = smooth01((float)m.el_t / 18.0f);
      claw_p = -0.35f - 2.3f * u;
      claw_spread = 0.15f + 0.4f * u;
      pitch = -0.2f * u;
      if ((m.el_t >> 2) & 1) flash = flash ? flash : 120;
    } else if (m.cd > 38) {                               // the swipe
      const float u = clampf((float)(m.cd - 38) / 12.0f, 0.0f, 1.0f);
      claw_p = -0.35f + 0.5f * u;
      claw_spread = -0.25f * u;
      pitch = 0.2f * u;
    }
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, yaw), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))), sxz, sy, sxz);
  push(&LU.mole_body, root, flash);
  for (int s = 0; s < 2; ++s) {
    const float sx = s ? 1.0f : -1.0f, p = claw_p + (s ? alt : -alt);
    const Xform c = limb(root, sx * MOLE_SH_X, MOLE_SH_Y, MOLE_SH_Z, p, sx * claw_spread);
    push(&LU.mole_claw[s], c, flash);
    if (m.elite) push(&LU.trim_mole_claw, xf_mul(c, xf_translate(v3(sx * 0.05f, 0.0f, 0.0f))), flash);
  }
  if (m.elite) push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.62f, 0.26f)), xf_scale(0.9f, 0.9f, 0.9f))), flash);
  if (stars) {
    const Vec3 head = xf_point(root, v3(0, 0.78f, 0.3f));
    for (int q = 0; q < 3; ++q) {
      const float a = tk * 0.2f + (float)q * 2.1f;
      push(&M.stars, at(head.x + 0.3f * es * d_cos(a), head.y + 0.05f * d_sin(a * 2.0f), head.z + 0.3f * es * d_sin(a), a * 1.5f));
    }
  }
  if (m.rise == 0 && y > m.pos.y - 0.4f * es) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Spitter. It waddles when it walks (backing off); to load, its cheeks swell and it leans back,
// flashing; it lunges forward at every stone it spits (the cheeks a third smaller each time), then
// settles back.
void draw_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float cheek = 1.0f, pitch = 0.0f, roll = 0.08f * d_sin(m.phase * 1.2f), bob = 0.02f * d_sin(tk * 0.12f + (float)k);
  if (m.state == luna::SPIT_LOAD) {
    const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f;
    cheek = 1.0f + 0.9f * smooth01(u * 1.3f);
    pitch = -0.28f * smooth01(u * 1.5f);
    bob = 0.03f * d_sin(tk * 1.1f) * u;
    if (u > 0.35f && ((m.state_t >> 2) & 1)) flash = flash ? flash : 110;
  } else if (m.state == luna::SPIT_THROW) {
    const float lunge = m.windup > 0 ? smooth01((float)(m.state_t - (m.windup - 7)) / 7.0f) : 0.0f;   // just spat
    cheek = 1.0f + 0.3f * (float)m.hitmask;
    pitch = -0.2f + 0.5f * lunge;
  } else if (m.state == luna::SPIT_KEEP && m.windup > 0 && m.state_t > 0) {   // settling after the last stone
    pitch = 0.25f * (float)m.state_t / (float)m.windup;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 0.9f * rise * es + bob, m.pos.z, m.yaw), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))), sxz, sy, sxz);
  push(&LU.spitter_body, root, flash);
  push(&LU.spitter_cheeks, xf_mul(root, about(v3(0, 0.44f, 0.2f), xf_scale(1.0f + 0.25f * (cheek - 1.0f), cheek, cheek))), flash);
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Regolith golem. It walks heavily, swinging its arms; to stomp it lifts a knee high (the ancient
// golem the other one for its second stomp), opens its arms and leans back, its cracks flashing;
// then the foot comes down with a jolt. The ancient golem tears a boulder out of the ground and holds
// it over its head before the throw.
void draw_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  const float sw = d_sin(m.phase * 0.55f);
  float leg[2] = { 0.45f * sw, -0.45f * sw }, arm[2] = { -0.35f * sw, 0.35f * sw }, open = 0.08f;   // (open: the arms away from the body)
  float lean = 0.0f, tilt = 0.0f, drop = 0.0f;
  bool boulder = false;
  Vec3 hold = v3(0, 0, 0);
  const bool lifting = m.elite && m.el_act == luna::EM_BOULDER;
  if (m.state == luna::GOLEM_RAISE && lifting) {          // it tears the boulder out and lifts it over its head
    const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f;
    const float a = -0.9f - 1.9f * smooth01(u * 1.4f);
    arm[0] = arm[1] = a;
    open = -0.12f;
    lean = -0.15f * smooth01(u * 1.4f);
    leg[0] = leg[1] = 0.0f;
    boulder = true;
    hold = v3(0, GOLEM_SH_Y - GOLEM_ARM * d_cos(a) + 0.15f, -GOLEM_ARM * d_sin(a));
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 100;
  } else if (m.state == luna::GOLEM_RAISE) {              // a knee high, arms open, leaning back
    const float u = m.windup > 0 ? 1.0f - (float)m.state_t / (float)m.windup : 1.0f, v = smooth01(u * 1.6f);
    const int s = m.elite && m.el_t == 1 ? 0 : 1;         // which foot
    leg[s] = -1.25f * v;
    leg[1 - s] = 0.12f * v;
    arm[0] = arm[1] = -0.6f * v;
    open = 0.08f + 0.85f * v;
    lean = -0.14f * v;
    tilt = (s ? 0.1f : -0.1f) * v;
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == luna::GOLEM_STOMP) {              // the foot down: a jolt, then it recovers
    const float since = (float)(m.windup - m.state_t);
    const float j = clampf(1.0f - since / 10.0f, 0.0f, 1.0f);
    drop = 0.12f * j;
    lean = 0.1f * j;
    arm[0] = arm[1] = lifting ? -1.2f * clampf(1.0f - since / 16.0f, 0.0f, 1.0f) : 0.2f * j;
    open = 0.08f + 0.3f * j;
    leg[0] = leg[1] = 0.0f;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 2.0f * rise * es - drop * es, m.pos.z, m.yaw), xf_mul(xf_rot_x(lean), xf_rot_z(tilt))), sxz,
                            sy, sxz);
  push(&LU.golem_body, root, flash);
  for (int s = 0; s < 2; ++s) {
    const float sx = s ? 1.0f : -1.0f;
    push(&LU.golem_arm, limb(root, sx * GOLEM_SH_X, GOLEM_SH_Y, 0.0f, arm[s], sx * open), flash);
    push(&LU.golem_leg, part(root, sx * GOLEM_HIP_X, GOLEM_HIP_Y, 0.0f, leg[s]), flash);
  }
  if (boulder) push(&LU.boulder, xf_mul(root, xf_translate(hold)), flash);
  if (m.elite) {
    push(&LU.trim_golem, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.92f, 0.07f)), xf_scale(1.35f, 1.35f, 1.35f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

}  // namespace look

// Mercurio (Mercury, 0.10): the look of its creatures. The meshes and the poses of the four monsters (sun lizard,
// crystal, spark, iron golem), the trims of their three mini-bosses (sun monitor, prism, glowing golem) and the rocket
// fist of the golems (SK_FIST). The rows that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the
// states shared with the rules in game/sim/worlds/mercurio.h (what each field means for each monster: the head of
// game/sim/worlds/mercurio.cpp).
//
// Seen from the play camera they must read at a glance on the grey rock of Mercury, in its blinding sun and in its dark
// blue shade: each has its own colour and its own shape from above, with the dark outline of the other planets. The sun
// lizard is low and long, of a warm orange with dark bands across its back and a pale yellow belly, a long tail in two
// pieces that swings as it runs, big eyes bulging on top of its head and a jaw that opens on its pink tongue; the
// crystal a dark rock with two grumpy eyes, gliding over the ground with a cluster of pale blue crystals on its back
// that turns slowly; the spark a little ball of yellow light with a dark outline and a tiny face, crackling with blue
// bolts, a streak of light behind it (it grows back after every bounce); the iron golem a heavy block of blue steel
// plates with brass rivets, a slit of orange light for its eyes and two big fists, one of them a rocket: it comes off
// the arm, flies along its lane and back. Every move is shown before it lands, as on the other planets: the lizard
// crouches and opens its mouth, the crystal rises, shakes and glows, the golem draws its arm back with the fist
// glowing; all of them flash while they wind up.
//   The mini-bosses: the sun monitor has a crest of red spines tipped with gold along its back, and its whip spins it
// round with a swirl of dust where its tail goes; the prism's crystals have faces of all the colours of the rainbow,
// and so has its fan of beams; the glowing golem has cracks of glowing iron all over its body, and in its molten walk
// it is red-hot from head to foot.
//   The beams: a white core in a bright colour with a dark edge, as wide as their lane (they read on the light rock in
// the sun and on the shade alike); the rocket fist a steel fist with brass knuckles and a flame, as big as the fist of
// the golem that threw it, with a glow behind it.
#include "game/view/draw_int.h"
#include "game/sim/worlds/mercurio.h"
#include "game/sim/monsters_int.h"

namespace look {

namespace {

// Pivots of the parts (body coordinates, front +Z, origin on the ground). The lizard's head hangs from its neck
// (LIZ_NECK_*), its jaw from the hinge under the head (LIZ_JAW_*: head coordinates), its legs from the hips (LIZ_HIP_*:
// x to the side, z front and back), its tail from its root (LIZ_TAIL_*), the tip of the tail from the joint
// (LIZ_JOINT_*: coordinates of the tail); its mouth is LIZ_MOUTH_Z in front of the neck and LIZ_MOUTH_Y over the
// ground. The crystal's rock hovers CRY_HOVER over the ground, its cluster stands on it at CRY_TOP_Y. The golem's arms
// hang from (+-GOL_SH_X, GOL_SH_Y), the fist GOL_ARM down them; its legs from (+-GOL_HIP_X, GOL_HIP_Y), the foot
// GOL_HIP_Y down.
const float LIZ_NECK_Y = 0.24f, LIZ_NECK_Z = 0.3f, LIZ_JAW_Y = -0.035f, LIZ_JAW_Z = 0.06f;
const float LIZ_HIP_X = 0.14f, LIZ_HIP_Y = 0.17f, LIZ_HIP_ZF = 0.17f, LIZ_HIP_ZB = -0.19f;
const float LIZ_TAIL_Y = 0.19f, LIZ_TAIL_Z = -0.3f, LIZ_JOINT_Y = -0.043f, LIZ_JOINT_Z = -0.357f;
const float LIZ_MOUTH_Z = 0.27f, LIZ_MOUTH_Y = 0.2f;
const float CRY_HOVER = 0.05f, CRY_TOP_Y = 0.36f;
const float GOL_SH_X = 0.62f, GOL_SH_Y = 1.46f, GOL_ARM = 0.9f, GOL_HIP_X = 0.22f, GOL_HIP_Y = 0.56f;

// Colours.
const uint32_t LIZ_SKIN = 0xEE8E2C, LIZ_SKIN2 = 0xCC6A24, LIZ_BAND = 0x6E3820, LIZ_BELLY = 0xF6DA8A, LIZ_MOUTH = 0xB8283C;
const uint32_t LIZ_TONGUE = 0xFF5A8C, LIZ_TONGUE2 = 0xFF8FB4, LIZ_PUPIL = 0x1A1014, MON_CREST = 0xD63A2A, MON_TIP = 0xFFD23A;
const uint32_t CRY_ROCK = 0x4A4C5C, CRY_ROCK2 = 0x5E6070, CRY_PUPIL = 0x101828, CRY_INK = 0x14324C, PRISM_INK = 0x2A1A48;
// The faces of the crystals in turn, and those of the prism (each colour list twice: a crystal may start anywhere in it).
const uint32_t CRY_ICE[6] = { 0x86E2F4, 0xC8F6FF, 0x58C2E2, 0x86E2F4, 0xC8F6FF, 0x58C2E2 };
const uint32_t PRISM_FACES[12] = { 0xFF5A5A, 0xFFA23A, 0xFFE24A, 0x5ADE78, 0x4AA4FF, 0xB27AFF,
                                   0xFF5A5A, 0xFFA23A, 0xFFE24A, 0x5ADE78, 0x4AA4FF, 0xB27AFF };
const uint32_t SPK_CORE = 0xFFF2A0, SPK_EYE = 0x2A1640, SPK_BOLT = 0x4ADCFF, SPK_BOLT2 = 0xBFF4FF;
const uint32_t HOT_GLOW = 0xFFB83A;
// The beams: their colour and their dark edge; the crystal's, then the five of the prism's fan.
const uint32_t BEAM_RGB[6][2] = { { 0x40DCFF, 0x14286A }, { 0xFF4A5E, 0x5A0E22 }, { 0xFFD43A, 0x5A3A08 },
                                  { 0x48EC6E, 0x0C4A1E }, { 0x4A9CFF, 0x0E2458 }, { 0xC46EFF, 0x3A0E5E } };

// The iron golem's colours (its iron, the darker iron of its head and shoulders, the plate on its chest, its joints,
// its rivets, the light of its eyes), and the glowing golem's red-hot ones.
struct GolemColours { uint32_t iron, iron2, plate, dark, rivet, eye; };
const GolemColours IRON = { 0x6E7E98, 0x5A6882, 0x93A2BA, 0x3C4456, 0xE2AA4A, 0xFFB040 };
const GolemColours RED_HOT = { 0xB8442A, 0x96341E, 0xF08A3A, 0x5A2016, 0xFFE27A, 0xFFF4B0 };

// Mercury's meshes (built by the functions below, freed with the models).
struct MercurioMeshes {
  Mesh liz_body, liz_head, liz_jaw, liz_leg[2], liz_tail[2];   // lizard: body (origin on the ground), head (pivot at the
                                                // neck), jaw (pivot at its hinge), a leg (left, right: pivot at the hip), the
                                                // tail (pivot at its root) and its tip (pivot at the joint)
  Mesh tongue, tongue_tip;                      // the tongue (1 long along +Z: it is scaled) and its sticky tip
  Mesh mon_crest, whip;                         // the sun monitor: its crest (body frame); the dust of its whip (a flat arc
                                                // of radius 1 from +Z backwards: it is scaled)
  Mesh cry_rock, cry_top, prism_top;            // crystal: the rock with its eyes (origin on the ground), the cluster (origin
                                                // at its base: it turns); the prism's, with its faces of all the colours
  Mesh beam[6];                                 // a beam (1 long along +Z, 1 wide: it is scaled): BEAM_RGB
  Mesh sparkle;                                 // the light gathering over a crystal that charges (a star of three rays:
                                                // it is scaled)
  Mesh spark, spark_bolts[2], spark_trail;      // spark: the ball with its face (origin in its middle), its crackle (two
                                                // shapes in turn), its streak (behind it along -Z: it is scaled)
  Mesh gol_body, gol_arm, gol_stump, gol_leg;   // iron golem: body and head (origin on the ground), an arm with its fist
                                                // (pivot at the shoulder), the arm without the fist (it flies), a leg (pivot
                                                // at the hip)
  Mesh hot_body, hot_arm, hot_stump, hot_leg;   // the glowing golem red-hot (its molten walk)
  Mesh gol_cracks;                              // the glowing golem's cracks of glowing iron (body frame)
  Mesh fist;                                    // the rocket fist (SK_FIST, facing +Z)
};
MercurioMeshes ME;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: mercurio.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
// Flashing while it winds up, as on the other planets (every four frames, unless the hit flashes it).
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

// A crystal: n faces round, of radius r, from y = 0 up to h, and its point tip higher over it, placed by xf; its faces in
// turn the colours of cols (nc of them), those of its point a little lighter. No bottom: it grows out of the rock. The
// faces share their corners (the outline goes round it whole).
void gem(int n, float r, float h, float tip, const Xform& xf, const uint32_t* cols, int nc) {
  const int fv = B.nv, ft = B.nt;
  const Vec3 ctr = v3(0.0f, 0.5f * h, 0.0f);
  const int top = mb_vert(&B, v3(0.0f, h + tip, 0.0f));
  for (int k = 0; k < n; ++k) {
    const float a = D_TWO_PI * (float)k / (float)n;
    mb_vert(&B, v3(r * d_cos(a), 0.0f, r * d_sin(a)));
    mb_vert(&B, v3(r * d_cos(a), h, r * d_sin(a)));
  }
  for (int k = 0; k < n; ++k) {
    const int a0 = top + 1 + 2 * k, a1 = top + 1 + 2 * ((k + 1) % n);
    const uint32_t c = cols[k % nc];
    tri_from(a0, a1, a1 + 1, ctr, c);
    tri_from(a0, a1 + 1, a0 + 1, ctr, c);
    tri_from(a0 + 1, a1 + 1, top, ctr, rgb_mix(c, 0xFFFFFF, 0.3f));
  }
  mb_apply(&B, fv, ft, xf);
}

// A layer of a beam: a box from z = 0 to len along +Z, hw on each side of x = 0, from y0 to y1, without its bottom (the
// beams are seen from above).
void slab(float hw, float y0, float y1, float len, uint32_t c) {
  int i[8];
  for (int k = 0; k < 8; ++k) i[k] = mb_vert(&B, v3((k & 1) ? hw : -hw, (k & 2) ? y1 : y0, (k & 4) ? len : 0.0f));
  const Vec3 ctr = v3(0.0f, 0.5f * (y0 + y1), 0.5f * len);
  tri_from(i[2], i[3], i[7], ctr, c);                    // the top
  tri_from(i[2], i[7], i[6], ctr, c);
  tri_from(i[1], i[3], i[7], ctr, c);                    // the sides
  tri_from(i[1], i[7], i[5], ctr, c);
  tri_from(i[0], i[2], i[6], ctr, c);
  tri_from(i[0], i[6], i[4], ctr, c);
  tri_from(i[0], i[1], i[3], ctr, c);                    // the two ends
  tri_from(i[0], i[3], i[2], ctr, c);
  tri_from(i[4], i[5], i[7], ctr, c);
  tri_from(i[4], i[7], i[6], ctr, c);
}

// A crack of glowing iron on a face of the golem: from (a0, b0) to (a1, b1) on the plane `at` across the axis `axis` (0:
// x, the sides; 2: z, the front and the back), the other two coordinates (y, z) or (x, y).
void crack(int axis, float at, float a0, float b0, float a1, float b1) {
  if (axis == 2) {
    const Vec3 a = v3(a0, b0, at), b = v3(a1, b1, at), d = b - a;
    box_rot((a + b) * 0.5f, v3(0.028f, length(d) * 0.5f + 0.02f, 0.012f), xf_rot_z(-d_atan2(d.x, d.y)), HOT_GLOW);
  } else {
    const Vec3 a = v3(at, a0, b0), b = v3(at, a1, b1), d = b - a;
    box_rot((a + b) * 0.5f, v3(0.012f, length(d) * 0.5f + 0.02f, 0.028f), xf_rot_x(d_atan2(d.z, d.y)), HOT_GLOW);
  }
}

// The iron golem's parts in a palette: body and head, the arm with its fist and without, the leg.
void golem_parts(const GolemColours& c, Mesh* body, Mesh* arm, Mesh* stump, Mesh* leg) {
  begin();                                                                // body and head (origin on the ground)
  bbox(-0.46f, 0.74f, -0.32f, 0.46f, 1.6f, 0.34f, 0.08f, c.iron);         // the chest: a block of riveted plates
  bbox(-0.34f, 0.5f, -0.26f, 0.34f, 0.78f, 0.28f, 0.0f, c.dark);          // the hips
  bbox(-0.22f, 1.57f, -0.16f, 0.22f, 1.92f, 0.24f, 0.06f, c.iron2);       // the head, small, sunk between the shoulders
  bbox(-0.34f, 0.98f, 0.3f, 0.34f, 1.44f, 0.4f, 0.0f, c.plate);           // the plate on its chest
  outline(0.04f);
  unlit(true);
  bbox(-0.15f, 1.73f, 0.235f, 0.15f, 1.8f, 0.255f, 0.0f, c.eye);          // the slit of its eyes
  unlit(false);
  for (int k = 0; k < 4; ++k) ball((k & 1) ? 0.27f : -0.27f, (k & 2) ? 1.37f : 1.05f, 0.4f, 0.045f, c.rivet, 4, 2);   // rivets
  for (int s = -1; s <= 1; s += 2) {
    ball((float)s * 0.22f, 0.64f, 0.28f, 0.04f, c.rivet, 4, 2);
    ball((float)s * 0.36f, 1.48f, 0.34f, 0.04f, c.rivet, 4, 2);
  }
  skip_outline();
  end(body);
  for (int whole = 1; whole >= 0; --whole) {                              // an arm with its fist, and without (the fist flies)
    begin();
    bbox(-0.2f, -0.2f, -0.22f, 0.2f, 0.16f, 0.22f, 0.0f, c.iron2);         // the shoulder block
    cyl(v3(0, -0.14f, 0), v3(0, -1, 0), 0.12f, 0.12f, 0.36f, c.dark, 5);   // the upper arm
    bbox(-0.15f, -0.72f, -0.15f, 0.15f, -0.46f, 0.15f, 0.0f, c.iron);      // the forearm
    if (whole) bbox(-0.22f, -GOL_ARM - 0.22f, -0.22f, 0.22f, -GOL_ARM + 0.2f, 0.24f, 0.06f, c.iron);   // the fist
    outline(0.035f);
    if (whole) {
      ball(-0.1f, -GOL_ARM - 0.06f, 0.24f, 0.045f, c.rivet, 4, 2);       // its knuckles: two big rivets
      ball(0.1f, -GOL_ARM - 0.06f, 0.24f, 0.045f, c.rivet, 4, 2);
    } else {
      unlit(true);
      ell(0, -0.73f, 0, 0.11f, 0.04f, 0.11f, c.eye, 6, 3);                // where the fist was: the socket, glowing
      unlit(false);
    }
    skip_outline();
    end(whole ? arm : stump);
  }
  begin();                                                                // a leg: a short pillar and a heavy foot
  bbox(-0.15f, -0.42f, -0.15f, 0.15f, 0.04f, 0.15f, 0.0f, c.dark);
  bbox(-0.2f, -GOL_HIP_Y, -0.22f, 0.2f, -0.38f, 0.3f, 0.0f, c.iron);
  outline(0.035f);
  end(leg);
}

// The light of the beams along their lanes: the crystal's for an instant after it fired (BEAM_SHOW_T frames: full, then
// thinner and thinner), each of the prism's fan in its colour (as long as it went: Monster::el_fan), the prism's turning
// beam where it points now (sweep_yaw, as far as the walls let it). As wide as their lanes.
void push_beams(const Game& g, const Monster& m) {
  using namespace mercurio;
  if (m.state == CRYSTAL_SWEEP) {
    const float a = sweep_yaw(m), len = mon::beam_len(g, m.pos, a, SWEEP_LEN, BEAM_Y);
    const float w = 2.0f * BEAM_HALF * (0.9f + 0.1f * d_sin((float)g.tick * 0.9f));
    push(&ME.beam[0], xf_mul(at(m.pos.x, m.pos.y + BEAM_Y, m.pos.z, a), xf_scale(w, 1.0f, len)));
    return;
  }
  if (m.state != CRYSTAL_BEAM) return;
  const int age = m.windup - m.state_t;
  if (age > BEAM_SHOW_T) return;
  const float k = age < 4 ? 1.0f : clampf(1.0f - (float)(age - 4) / (float)(BEAM_SHOW_T - 3), 0.0f, 1.0f);
  const int n = m.elite ? (int)m.el_run : 1;
  for (int w = 0; w < n && w < MAX_FAN; ++w) {
    const float a = m.elite ? m.el_yaw + PRISM_FAN_A * (float)(w - n / 2) : m.el_yaw;
    const float len = m.elite ? m.el_fan[w] : m.el_len;
    const int c = m.elite ? 1 + (n > 1 ? (w * 4) / (n - 1) : 0) : 0;
    push(&ME.beam[c], xf_mul(at(m.pos.x, m.pos.y + BEAM_Y, m.pos.z, a), xf_scale(2.0f * BEAM_HALF * k, 1.0f, len)));
  }
}

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// LUCERTOLA DEL SOLE (the runner): a low, long lizard of a warm orange with dark bands across its back and a pale yellow
// belly; four short legs splayed out, a long tail in two pieces; a wedge-shaped head with two big eyes bulging on top
// and a jaw that opens on a red mouth; its pink tongue with a sticky tip (it is scaled along its lane).
void build_lizard(void) {
  begin();                                                                // the body (origin on the ground)
  ell(0, 0.2f, -0.03f, 0.17f, 0.11f, 0.31f, LIZ_SKIN, 8, 4);
  ell(0, 0.22f, 0.23f, 0.12f, 0.09f, 0.13f, LIZ_SKIN, 6, 4);              // shoulders and neck
  ell(0, 0.14f, -0.02f, 0.15f, 0.07f, 0.27f, LIZ_BELLY, 6, 3);
  outline();
  for (int k = 0; k < 3; ++k) {                                           // dark bands across its back, down its sides
    const float z = 0.13f - 0.15f * (float)k, f = sqrtf(1.0f - (z + 0.03f) * (z + 0.03f) / (0.31f * 0.31f));
    ell(0, 0.215f, z, 0.17f * f + 0.012f, 0.11f * f - 0.005f, 0.045f, LIZ_BAND, 6, 3);
  }
  skip_outline();
  end(&ME.liz_body);
  for (int side = 0; side < 2; ++side) {                                  // a leg (hip frame): out and down to the splayed foot
    const float sx = side ? 1.0f : -1.0f;
    const Vec3 foot = v3(sx * 0.16f, -LIZ_HIP_Y + 0.03f, 0.04f);
    begin();
    tube(v3(0, 0.02f, 0), foot, 0.045f, LIZ_SKIN2, 4);
    ell(foot.x + sx * 0.02f, foot.y - 0.005f, foot.z + 0.03f, 0.07f, 0.025f, 0.075f, LIZ_SKIN, 5, 2);
    outline(0.02f);
    end(&ME.liz_leg[side]);
  }
  begin();                                                                // the tail (root frame), thick, going down a little
  cyl(v3(0, 0, 0.03f), v3(0, -0.12f, -1.0f), 0.1f, 0.07f, 0.4f, LIZ_SKIN, 6);
  outline(0.025f);
  end(&ME.liz_tail[0]);
  begin();                                                                // its tip (joint frame), long and thin
  cone(v3(0, 0, 0.02f), v3(0, -0.04f, -1.0f), 0.07f, 0.52f, LIZ_SKIN, 6);
  outline(0.022f);
  ell(0, 0.0f, -0.12f, 0.066f, 0.066f, 0.04f, LIZ_BAND, 6, 3);            // a band round it
  skip_outline();
  end(&ME.liz_tail[1]);
  begin();                                                                // head (neck frame): skull, snout, the eyes on top
  ell(0, 0.02f, 0.11f, 0.12f, 0.075f, 0.15f, LIZ_SKIN, 6, 4);
  ell(0, -0.005f, 0.23f, 0.085f, 0.05f, 0.09f, LIZ_SKIN, 5, 3);
  for (int s = -1; s <= 1; s += 2) ell((float)s * 0.075f, 0.085f, 0.12f, 0.05f, 0.055f, 0.045f, 0xFFFFFF, 5, 3);
  outline();
  for (int s = -1; s <= 1; s += 2) {
    ell((float)s * 0.08f, 0.09f, 0.155f, 0.024f, 0.03f, 0.014f, LIZ_PUPIL, 4, 2);
    shine((float)s * 0.08f - 0.012f, 0.108f, 0.165f, 0.01f);
  }
  skip_outline();
  end(&ME.liz_head);
  begin();                                                                // the jaw (hinge frame), the red mouth inside
  ell(0, -0.015f, 0.12f, 0.08f, 0.03f, 0.13f, LIZ_BELLY, 6, 2);
  outline(0.02f);
  unlit(true);
  ell(0, 0.01f, 0.13f, 0.06f, 0.012f, 0.1f, LIZ_MOUTH, 5, 2);
  unlit(false);
  skip_outline();
  end(&ME.liz_jaw);
  begin();                                                                // the tongue (1 long along +Z)
  cyl(v3(0, 0, 0), v3(0, 0, 1), 0.05f, 0.05f, 1.0f, LIZ_TONGUE, 5);
  outline(0.018f);
  end(&ME.tongue);
  begin();                                                                // its sticky tip
  ball(0, 0, 0, 0.085f, LIZ_TONGUE2, 6, 3);
  outline(0.022f);
  end(&ME.tongue_tip);
}

// CRISTALLO (the shooter): a dark rock with two grumpy eyes, gliding just over the ground, and on its back a cluster of
// pale blue crystals (they turn slowly, they glow while it charges); its beam a white core in cyan with a dark edge.
void build_crystal(void) {
  begin();                                                                // the rock (origin on the ground)
  ell(0, 0.2f, 0, 0.4f, 0.22f, 0.36f, CRY_ROCK, 10, 5);
  ell(-0.14f, 0.3f, -0.1f, 0.24f, 0.16f, 0.22f, CRY_ROCK2, 8, 4);
  ell(0.17f, 0.27f, -0.06f, 0.2f, 0.14f, 0.2f, CRY_ROCK, 6, 3);
  for (int s = -1; s <= 1; s += 2) ell((float)s * 0.125f, 0.26f, 0.3f, 0.08f, 0.08f, 0.06f, 0xFFFFFF, 6, 3);   // the eyes
  outline();
  for (int s = -1; s <= 1; s += 2) {
    ell((float)s * 0.118f, 0.25f, 0.35f, 0.036f, 0.046f, 0.016f, CRY_PUPIL, 4, 2);
    shine((float)s * 0.118f - 0.016f, 0.276f, 0.362f, 0.013f);
    box_rot(v3((float)s * 0.125f, 0.36f, 0.31f), v3(0.085f, 0.02f, 0.035f), xf_rot_z((float)s * 0.36f), CRY_ROCK2);   // grumpy brows
  }
  skip_outline();
  end(&ME.cry_rock);
  begin();                                                                // the cluster (origin at its base on the rock)
  gem(6, 0.15f, 0.5f, 0.24f, xf_identity(), CRY_ICE, 3);
  static const float SMALL[4][3] = { { 0.2f, 0.06f, 0.36f }, { -0.18f, 0.1f, 0.3f }, { 0.04f, -0.2f, 0.26f }, { -0.1f, -0.14f, 0.22f } };
  for (int k = 0; k < 4; ++k) {                                           // four smaller ones leaning out round it
    const Vec3 at_ = v3(SMALL[k][0], -0.05f, SMALL[k][1]);
    const Xform lean = xf_mul(xf_translate(at_), xf_align_y(normalize(v3(at_.x * 2.2f, 1.0f, at_.z * 2.2f))));
    gem(5, 0.085f, SMALL[k][2], 0.13f, lean, CRY_ICE + (k % 3), 3);
  }
  outline(0.025f, CRY_INK);
  end(&ME.cry_top);
  begin();                                                                // the light gathering over it: a star of three rays
  unlit(true);
  ell(0, 0, 0, 0.2f, 0.028f, 0.028f, 0xBFF0FF, 4, 2);
  ell(0, 0, 0, 0.028f, 0.24f, 0.028f, 0xBFF0FF, 4, 2);
  ell(0, 0, 0, 0.028f, 0.028f, 0.2f, 0xBFF0FF, 4, 2);
  ball(0, 0, 0, 0.065f, 0xFFFFFF, 4, 2);
  unlit(false);
  end(&ME.sparkle);
  for (int c = 0; c < 6; ++c) {                                           // the beams: dark edge, colour, white core
    begin();
    unlit(true);
    slab(0.5f, -0.05f, 0.05f, 1.0f, BEAM_RGB[c][1]);
    slab(0.36f, -0.07f, 0.08f, 1.01f, BEAM_RGB[c][0]);
    slab(0.15f, -0.09f, 0.11f, 1.02f, 0xFFFFFF);
    unlit(false);
    end(&ME.beam[c]);
  }
}

// SCINTILLA (the swarm): a little ball of yellow light with a thick dark outline and a tiny face looking where it flies;
// blue bolts crackle round it (two shapes in turn, spinning); a streak of light behind it, yellow fading to blue.
void build_spark(void) {
  begin();
  unlit(true);
  ball(0, 0, 0, 0.15f, SPK_CORE, 10, 6);
  unlit(false);
  outline(0.035f);
  for (int s = -1; s <= 1; s += 2) {                                      // its eyes, looking where it flies
    ell((float)s * 0.055f, 0.035f, 0.13f, 0.03f, 0.045f, 0.016f, SPK_EYE, 4, 3);
    shine((float)s * 0.055f - 0.01f, 0.05f, 0.146f, 0.009f);
  }
  shine(0.07f, 0.09f, 0.08f, 0.028f);
  skip_outline();
  end(&ME.spark);
  for (int v = 0; v < 2; ++v) {                                           // the crackle: six little lightning bolts, sharp zigzags
    begin();
    unlit(true);
    for (int k = 0; k < 6; ++k) {
      const float a = D_TWO_PI * ((float)k + 0.5f * (float)v) / 6.0f, e = 0.6f * (float)((k + v) % 3 - 1);
      const Vec3 d = normalize(v3(d_cos(a), e, d_sin(a))), side = normalize(v3(-d_sin(a), 0.0f, d_cos(a)));
      const float z = ((k + v) & 1) ? 1.0f : -1.0f;      // which way it zigzags first
      const Vec3 p0 = d * 0.13f, p1 = d * 0.22f + side * (0.07f * z), p2 = d * 0.3f - side * (0.05f * z);
      const Vec3 p3 = d * 0.42f + side * (0.03f * z);
      const uint32_t c = (k & 1) ? SPK_BOLT2 : SPK_BOLT;
      tube(p0, p1, 0.026f, c, 3);
      tube(p1, p2, 0.021f, c, 3);
      cone(p2, p3 - p2, 0.021f, length(p3 - p2), c, 3);
    }
    unlit(false);
    end(&ME.spark_bolts[v]);
  }
  begin();                                                                // the streak behind it (along -Z)
  unlit(true);
  for (int k = 0; k < 5; ++k) {
    const float u = (float)k / 4.0f, r = 0.12f * (1.0f - 0.7f * u);
    ell(0, 0, -0.14f - 0.2f * (float)k, r, r, 0.13f, rgb_mix(0xFFF0A0, 0x6AD4FF, u), 6, 3);
  }
  unlit(false);
  end(&ME.spark_trail);
}

// GOLEM DI FERRO (the big one): a heavy block of blue steel plates with brass rivets, a small head sunk between its
// shoulders with a slit of orange light for its eyes, two short legs with heavy feet, two big fists with brass
// knuckles; one of them a rocket (SK_FIST): the arm without it shows the socket glowing.
void build_iron_golem(void) { golem_parts(IRON, &ME.gol_body, &ME.gol_arm, &ME.gol_stump, &ME.gol_leg); }

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

// Sun monitor: a crest of red spines tipped with gold along its back (body frame); the swirl of dust of its whip (an arc
// from its tail backwards, radius 1: it is scaled to the reach of the tail).
void build_lizard_elite(void) {
  begin();
  for (int k = 0; k < 5; ++k) {
    const float z = 0.3f - 0.14f * (float)k, h = 0.17f - 0.015f * (float)k;
    cone(v3(0, 0.29f - 0.006f * (float)k, z), v3(0, 1.0f, -0.3f), 0.05f, h, MON_CREST, 4);
  }
  outline(0.02f);
  unlit(true);
  for (int k = 0; k < 5; ++k) {
    const float z = 0.3f - 0.14f * (float)k, h = 0.17f - 0.015f * (float)k;
    const Vec3 d = normalize(v3(0, 1.0f, -0.3f));
    cone(v3(0, 0.29f - 0.006f * (float)k, z) + d * (h * 0.55f), d, 0.024f, h * 0.5f, MON_TIP, 3);
  }
  unlit(false);
  skip_outline();
  end(&ME.mon_crest);
  begin();
  unlit(true);
  for (int k = 0; k < 8; ++k) {
    const float a0 = -2.0f * (float)k / 8.0f, a1 = -2.0f * (float)(k + 1) / 8.0f;
    const float w0 = 0.5f + 0.05f * (float)k, w1 = 0.5f + 0.05f * (float)(k + 1);
    flat_quad(v3(w0 * d_sin(a0), 0.05f, w0 * d_cos(a0)), v3(d_sin(a0), 0.05f, d_cos(a0)), v3(d_sin(a1), 0.05f, d_cos(a1)),
              v3(w1 * d_sin(a1), 0.05f, w1 * d_cos(a1)), rgb_mix(0xF4ECD8, 0xB4AC9C, (float)k / 7.0f));
  }
  unlit(false);
  end(&ME.whip);
}

// Prism: its cluster with faces of all the colours of the rainbow (it takes the place of the crystal's).
void build_crystal_elite(void) {
  begin();
  gem(6, 0.15f, 0.5f, 0.24f, xf_identity(), PRISM_FACES, 6);
  static const float SMALL[4][3] = { { 0.2f, 0.06f, 0.36f }, { -0.18f, 0.1f, 0.3f }, { 0.04f, -0.2f, 0.26f }, { -0.1f, -0.14f, 0.22f } };
  for (int k = 0; k < 4; ++k) {
    const Vec3 at_ = v3(SMALL[k][0], -0.05f, SMALL[k][1]);
    const Xform lean = xf_mul(xf_translate(at_), xf_align_y(normalize(v3(at_.x * 2.2f, 1.0f, at_.z * 2.2f))));
    gem(5, 0.085f, SMALL[k][2], 0.13f, lean, PRISM_FACES + k, 5);
  }
  outline(0.025f, PRISM_INK);
  end(&ME.prism_top);
}

// Glowing golem: cracks of glowing iron on its chest, its back, its sides and its head (body frame); its parts red-hot
// (its molten walk).
void build_iron_golem_elite(void) {
  begin();
  unlit(true);
  crack(2, 0.405f, -0.2f, 1.42f, -0.05f, 1.22f);                         // on the plate of its chest: a trunk that forks
  crack(2, 0.405f, -0.05f, 1.22f, -0.15f, 1.03f);
  crack(2, 0.405f, -0.05f, 1.22f, 0.14f, 1.1f);
  crack(2, 0.345f, 0.3f, 0.96f, 0.17f, 0.8f);                             // under it
  crack(2, -0.325f, -0.3f, 1.5f, 0.0f, 1.2f);                             // on its back
  crack(2, -0.325f, 0.0f, 1.2f, 0.26f, 0.9f);
  crack(2, -0.325f, 0.0f, 1.2f, -0.22f, 0.94f);
  crack(0, 0.465f, 1.45f, 0.12f, 1.05f, -0.1f);                           // on its sides
  crack(0, -0.465f, 1.35f, -0.15f, 0.95f, 0.08f);
  crack(2, 0.245f, 0.14f, 1.86f, 0.06f, 1.81f);                           // on its head, over its eyes
  unlit(false);
  end(&ME.gol_cracks);
  golem_parts(RED_HOT, &ME.hot_body, &ME.hot_arm, &ME.hot_stump, &ME.hot_leg);
}

// --- monsters: poses -----------------------------------------------------------------------

// Lizard: in its spurts its legs step in turn (the diagonal ones together), its body and its tail swing; in its pauses
// it stands still with its head up and does a push-up or two, as the real ones do. Aiming its tongue it crouches with
// its head low and its mouth opening, flashing, the tip of its tail twitching; then the tongue along its lane to
// whoever it caught (it pulls them in), or out and back. The sun monitor coils with its tail drawn round (flashing),
// then whips it all round spinning on itself, a swirl of dust where the tail goes.
void draw_lizard(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace mercurio;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 2.0f, 0.0f, 1.0f), step = d_sin(m.phase * 2.0f);
  float yaw = m.yaw, sway = 0.2f * step * run, pitch = 0.0f, lift = 0.0f, jaw = 0.0f, tongue = 0.0f;
  float head = 0.06f * d_sin(m.phase * 2.0f + 0.8f) * run;
  float tail0 = -1.4f * sway + 0.08f * d_sin(tk * 0.07f + (float)k), tail1 = -1.1f * sway + 0.12f * d_sin(tk * 0.09f + (float)k);
  bool whip = false;
  switch (m.state) {
    case LIZARD_PAUSE: {
      const float u = progress(m);
      head = -0.32f;
      pitch = -0.1f;
      lift = 0.035f * fmaxf(0.0f, d_sin(u * 4.0f * D_PI));
      break;
    }
    case LIZARD_AIM: {
      const float u = smooth01(progress(m) * 1.4f);
      lift = -0.035f * u;
      pitch = 0.05f * u;
      head = 0.1f * u;
      jaw = 0.4f * u;
      tail1 += 0.25f * u * d_sin(tk * 0.8f);
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case LIZARD_PULL:
      yaw = m.el_yaw;
      head = 0.05f;
      jaw = 0.6f;
      tongue = m.hitmask ? m.el_run : m.el_run * (m.windup > 0 ? (float)m.state_t / (float)m.windup : 0.0f);
      break;
    case LIZARD_REST:
      jaw = 0.4f * (1.0f - progress(m));
      break;
    case LIZARD_TAIL: {
      const int t = m.windup - m.state_t;
      sway = 0.0f;
      if (t < TAIL_WIND) {
        const float u = smooth01((float)t / 18.0f);
        yaw = m.yaw - 0.4f * u;
        tail0 = 0.85f * u;
        tail1 = 0.8f * u + 0.1f * u * d_sin(tk * 0.9f);
        lift = -0.03f * u;
        head = -0.12f * u;
        flash = wind_flash(flash, m.state_t, 110);
      } else {
        const float u = smooth01((float)(t - TAIL_WIND) / (float)TAIL_SWEEP);
        yaw = m.yaw - 0.4f + (D_TWO_PI + 0.4f) * u;
        tail0 = -0.25f;
        tail1 = -0.2f;
        whip = true;
      }
      break;
    }
    default:
      break;
  }
  const float y = m.pos.y - 0.45f * rise * es + lift * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, yaw + sway), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&ME.liz_body, root, flash);
  for (int s = 0; s < 2; ++s)                              // the legs: front left with back right, front right with back left
    for (int f = 0; f < 2; ++f) {
      const float ph = (s == f ? step : -step) * run, sx = s ? 1.0f : -1.0f;
      const Xform hip = xf_translate(v3(sx * LIZ_HIP_X, LIZ_HIP_Y + 0.035f * fmaxf(0.0f, ph), f ? LIZ_HIP_ZB : LIZ_HIP_ZF));
      push(&ME.liz_leg[s], xf_mul(root, xf_mul(hip, xf_rot_y(0.5f * ph * sx))), flash);
    }
  const Xform t0 = xf_mul(root, xf_mul(xf_translate(v3(0.0f, LIZ_TAIL_Y, LIZ_TAIL_Z)), xf_rot_y(tail0)));
  push(&ME.liz_tail[0], t0, flash);
  push(&ME.liz_tail[1], xf_mul(t0, xf_mul(xf_translate(v3(0.0f, LIZ_JOINT_Y, LIZ_JOINT_Z)), xf_rot_y(tail1))), flash);
  const Xform neck = part(root, 0.0f, LIZ_NECK_Y, LIZ_NECK_Z, head);
  push(&ME.liz_head, neck, flash);
  push(&ME.liz_jaw, xf_mul(neck, xf_mul(xf_translate(v3(0.0f, LIZ_JAW_Y, LIZ_JAW_Z)), xf_rot_x(jaw))), flash);
  if (tongue > 0.0f) {                                     // from its mouth along its lane, as far as it reaches
    const Vec3 d = dir_yaw(m.el_yaw);
    const float from = (LIZ_NECK_Z + LIZ_MOUTH_Z) * es, to = fmaxf(tongue, from), ty = y + LIZ_MOUTH_Y * es;
    push(&ME.tongue, xf_mul(at(m.pos.x + d.x * from, ty, m.pos.z + d.z * from, m.el_yaw), xf_scale(es, es, to - from)), flash);
    push(&ME.tongue_tip, scaled(at(m.pos.x + d.x * to, ty, m.pos.z + d.z * to, m.el_yaw), es, es, es), flash);
  }
  if (m.elite) {
    push(&ME.mon_crest, root, flash);
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0.0f, 0.07f, 0.0f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
    if (whip) push(&ME.whip, xf_mul(at(m.pos.x, m.pos.y, m.pos.z, yaw + D_PI), xf_scale(TAIL_R, 1.0f, TAIL_R)));
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Crystal: it bobs gently over the ground, its cluster turning slowly. Charging, it rises and shakes, its crystals
// flashing faster and faster, a light gathering over them; the beam (or the prism's fan) flashes along its lane and the
// crystals go dull for a moment. The prism's turning beam: it glows, its beam sweeping its sector.
void draw_crystal(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace mercurio;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float bob = 0.03f * d_sin(tk * 0.07f + (float)k), lift = 0.0f, shake = 0.0f, glow = 0.0f;
  uint8_t dim = 0;
  if (m.state == CRYSTAL_CHARGE) {
    const float u = progress(m);
    lift = 0.1f * smooth01(u);
    shake = 0.02f * u * d_sin(tk * 2.1f);
    glow = 0.5f + 1.1f * u + 0.15f * d_sin(tk * 0.8f);
    if (!flash && ((g.tick >> (u > 0.6f ? 1 : 2)) & 1u)) flash = (uint8_t)(70.0f + 130.0f * u);
  } else if (m.state == CRYSTAL_BEAM) {
    const int age = m.windup - m.state_t;
    dim = (uint8_t)(190.0f * (1.0f - progress(m)));
    glow = age <= BEAM_SHOW_T ? 2.0f * (1.0f - (float)age / (float)BEAM_SHOW_T) : 0.0f;
    lift = 0.1f * (1.0f - smooth01(progress(m) * 2.0f));
  } else if (m.state == CRYSTAL_SWEEP) {
    glow = 1.4f + 0.25f * d_sin(tk * 0.9f);
    lift = 0.1f;
    if (!flash && ((g.tick >> 2) & 1u)) flash = 60;
  }
  const float y = m.pos.y - 1.1f * rise * es + (CRY_HOVER + bob + lift) * es;
  const Xform base = scaled(at(m.pos.x + shake * es, y, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&ME.cry_rock, base, flash);
  const Xform top = xf_mul(base, xf_mul(xf_translate(v3(0.0f, CRY_TOP_Y, 0.0f)), xf_rot_y(tk * 0.012f + (float)k)));
  push(m.elite ? &ME.prism_top : &ME.cry_top, top, flash, dim);
  if (m.elite) push(&M.crown, xf_mul(top, xf_mul(xf_translate(v3(0.0f, 0.56f, 0.0f)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
  if (glow > 0.0f) {
    const Xform star = xf_mul(xf_translate(v3(0.0f, CRY_TOP_Y + 0.86f, 0.0f)), xf_mul(xf_rot_y(tk * 0.15f), xf_scale(glow, glow, glow)));
    push(&ME.sparkle, xf_mul(base, star));
  }
  push_beams(g, m);
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Spark: it pulses as it flies, its face looking where it goes, its bolts crackling (two shapes in turn, spinning), its
// streak behind it growing back after every bounce (Monster::strafe_t: the frames since its last one). Just after it
// stung (Monster::cd) it swells and its bolts are bigger. Its shadow on the ground under it.
void draw_spark(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const float zap = clampf((float)m.cd / 45.0f, 0.0f, 1.0f);
  const float pulse = 1.0f + 0.1f * d_sin(tk * 0.9f + (float)k) + 0.25f * zap;
  const Xform root = at(m.pos.x, y, m.pos.z, m.yaw);
  push(&ME.spark, xf_mul(root, xf_scale(pulse * sxz, pulse * sy, pulse * sxz)), flash);
  const float bs = 1.0f + 0.4f * zap;
  const Xform spin = xf_mul(at(m.pos.x, y, m.pos.z, tk * 0.35f + (float)k), xf_scale(bs * sxz, bs * sy, bs * sxz));
  push(&ME.spark_bolts[((g.tick + (unsigned)k * 5u) / 3u) & 1u], spin);
  const float tl = clampf((float)m.strafe_t / 12.0f, 0.3f, 1.0f);
  push(&ME.spark_trail, xf_mul(root, xf_scale(sxz, sy, tl * sxz)));
  const float gy = ground_under(g, v3(m.pos.x, y, m.pos.z)) + 0.01f;
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, gy, m.pos.z)), xf_scale(0.55f, 1.0f, 0.55f)));
}

// Iron golem: it plods, its legs and its arms swinging, its body dipping at every step. Aiming its fist it draws its arm
// back with its shoulders turned, the fist glowing (the rocket lighting up), flashing; then it thrusts the arm forward
// and down, braced, without its fist (it flies along its lane), and brings it down once the fist is back. The glowing
// golem before its molten walk opens its arms and trembles, flashing between its iron and its red-hot self; then it
// walks red-hot, glowing.
void draw_iron_golem(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace mercurio;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float moving = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 0.8f, 0.0f, 1.0f), sw = d_sin(m.phase);
  float leg[2] = { 0.42f * sw * moving, -0.42f * sw * moving }, arm[2] = { -0.3f * sw * moving, 0.3f * sw * moving };
  float roll[2] = { 0.0f, 0.0f }, open = 0.06f, lean = 0.0f, twist = 0.0f, drop = 0.05f * fabsf(sw) * moving, shake = 0.0f, fire = 0.0f;
  bool stump = false;
  const bool molten = m.elite && m.el_act == EM_MOLTEN;
  bool hot = molten && m.state != GOLEM_GLOW && (m.el_t < MOLTEN_T - 30 || ((g.tick >> 2) & 1u));
  switch (m.state) {
    case GOLEM_AIM: {
      const float u = smooth01(progress(m) * 1.3f);
      arm[1] = 1.15f * u;
      arm[0] = -0.4f * u;
      roll[1] = 0.15f * u;
      twist = -0.3f * u;
      lean = -0.04f * u;
      leg[0] = 0.3f * u;
      leg[1] = -0.3f * u;
      drop = 0.025f * u;
      fire = u;
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case GOLEM_FIST:
      arm[1] = -1.15f;
      roll[1] = -0.3f;
      arm[0] = 0.35f;
      twist = 0.25f;
      lean = 0.16f;
      leg[0] = -0.35f;
      leg[1] = 0.3f;
      drop = 0.04f;
      stump = true;
      break;
    case GOLEM_REST: {
      const float u = 1.0f - smooth01(progress(m));
      arm[1] = -1.15f * u;
      roll[1] = -0.3f * u;
      arm[0] = 0.35f * u;
      twist = 0.25f * u;
      lean = 0.16f * u;
      leg[0] = -0.35f * u;
      leg[1] = 0.3f * u;
      drop = 0.04f * u;
      break;
    }
    case GOLEM_GLOW: {
      const float u = progress(m), v = smooth01(u * 2.0f);
      open = 0.06f + 0.5f * v;
      arm[0] = arm[1] = -0.25f * v;
      leg[0] = 0.2f;
      leg[1] = -0.2f;
      shake = 0.03f * u * d_sin(tk * 2.9f);
      hot = (int)(g.tick % 8u) < (int)(9.0f * u);
      flash = wind_flash(flash, m.state_t, 90);
      break;
    }
    default:
      break;
  }
  const float y = m.pos.y - 2.0f * rise * es - drop * es;
  const Xform root = scaled(xf_mul(at(m.pos.x + shake * es, y, m.pos.z, m.yaw + twist), xf_rot_x(lean)), sxz, sy, sxz);
  push(hot ? &ME.hot_body : &ME.gol_body, root, flash);
  for (int s = 0; s < 2; ++s) {
    const float sx = s ? 1.0f : -1.0f;
    const Xform sh = limb(root, sx * GOL_SH_X, GOL_SH_Y, 0.0f, arm[s], sx * open + roll[s]);
    const bool gone = s == 1 && stump;
    push(gone ? (hot ? &ME.hot_stump : &ME.gol_stump) : (hot ? &ME.hot_arm : &ME.gol_arm), sh, flash);
    if (s == 1 && fire > 0.0f) {
      const float f = (0.8f + 1.4f * fire) * (1.0f + 0.15f * d_sin(tk * 1.7f));
      push(&M.glow[PC_FIRE], xf_mul(sh, xf_mul(xf_translate(v3(0.0f, -GOL_ARM, 0.0f)), xf_scale(f, f, f))));
    }
    push(hot ? &ME.hot_leg : &ME.gol_leg, part(root, sx * GOL_HIP_X, GOL_HIP_Y, 0.0f, leg[s]), flash);
  }
  if (m.elite) {
    push(&ME.gol_cracks, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 1.91f, 0.03f)), xf_scale(1.3f, 1.3f, 1.3f))), flash);
    if (molten) {
      const float gl = (hot ? 1.3f : 0.8f) * (1.0f + 0.15f * d_sin(tk * 0.7f + (float)k));
      push(&M.glow[PC_MOLTEN], xf_mul(root, xf_mul(xf_translate(v3(0.0f, 1.22f, 0.43f)), xf_scale(gl, gl, 0.5f * gl))));
    }
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// --- shots ---------------------------------------------------------------------------------------

// The rocket fist: a steel fist with brass knuckles (forward, +Z), its wrist the rocket, with a flame behind it.
void build_fist(void) {
  begin();
  bbox(-0.22f, -0.2f, -0.2f, 0.22f, 0.22f, 0.24f, 0.06f, IRON.iron);
  cyl(v3(0, 0, -0.18f), v3(0, 0, -1), 0.16f, 0.13f, 0.2f, IRON.dark, 6);
  outline(0.04f);
  for (int k = 0; k < 3; ++k) ball(-0.13f + 0.13f * (float)k, 0.08f, 0.24f, 0.045f, IRON.rivet, 4, 2);
  unlit(true);
  cone(v3(0, 0, -0.38f), v3(0, 0, -1), 0.13f, 0.34f, 0xFFA03A, 6);
  cone(v3(0, 0, -0.38f), v3(0, 0, -1), 0.07f, 0.5f, 0xFFF0A0, 5);
  unlit(false);
  skip_outline();
  end(&ME.fist);
}

// The knuckles always away from the golem: on the way back (Shot::bounce 1) it flies backwards. As big as the fists of
// the golem it comes from (the one braced where it started, Shot::dest: the glowing golem's are bigger), with a glow at
// its wrist.
void draw_fist(const Game& g, const Shot& s) {
  float es = 1.0f;
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (m.alive && m.elite && m.type == MO_GOLEM_FERRO && dist2d(m.pos, s.dest) < monster_r(m) * 0.5f + 0.3f) {
      es = ELITE_SCALE;
      break;
    }
  }
  const float l = length(s.vel), yaw = l > 0.1f ? yaw_of(s.vel.x, s.vel.z) : s.yaw;
  const float face = s.bounce ? d_wrap_pi(yaw + D_PI) : yaw, kk = 1.15f * es;
  push(&ME.fist, xf_mul(at(s.pos, face), xf_scale(kk, kk, kk)));
  const Vec3 back = s.pos - dir_yaw(face) * (0.42f * kk);
  const float gl = (s.bounce ? 1.4f : 2.0f) * kk * (1.0f + 0.15f * d_sin((float)s.life * 1.3f));
  push(&M.glow[PC_FIRE], xf_mul(at(back, 0.0f), xf_scale(gl, 0.8f * gl, gl)));
}

}  // namespace look

// Marte (Mars, 0.8): the look of its creatures. The meshes and the poses of the four monsters (dune
// spider, sand spitter, dust devil, mad rover) and the trims of their three mini-bosses (giant spider,
// great dust devil, armoured rover). The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h; the states shared with the rules in game/sim/worlds/marte.h (what each field means for
// each monster: the head of game/sim/worlds/marte.cpp).
//
// Seen from the play camera they must read at a glance on the red and ochre ground of Mars (and on the
// white ice of the pole): each has its own colour and its own shape from above. The spider is pale sand
// with dark stripes and eight dark legs that step in turn; the sand spitter a pale ringed worm with a red
// mouth full of teeth (under the sand, a mound with a crest that runs); the dust devil a light whirl of
// dust with two big eyes; the rover an old white rover gone mad, with six dark wheels, a blue panel, a red
// eye and its drill in front. Every move is shown before it lands, as on the Earth and the Moon: the spider
// rears up with its front legs high, the sand spitter leans back with its mouth swelling, the rover's
// engine shakes it and its drill turns; all of them flash while they wind up.
#include "game/view/draw_int.h"
#include "game/sim/worlds/marte.h"

namespace look {

namespace {

// Pivots of the parts (body coordinates, front +Z). The spider's legs hang from its hips, at SPIDER_HIP_Y over
// the ground; its two front legs are separate (they rise when it rears up), the other six in two sets of three
// that step in turn. The sand spitter's head hangs from its neck, SAND_NECK_Y up, the mouth from the front of
// the head. The devil's origin is the middle of its whirl (Monster::fly): the whirl goes down to the ground and
// its eyes are DEVIL_EYE_Y over the middle. The rover's wheels turn on their axles (ROVER_WHEEL_*); its drill
// turns about its own axis, from ROVER_DRILL_Y high and ROVER_DRILL_Z forward.
const float SPIDER_HIP_Y = 0.36f;
const float SAND_NECK_Y = 0.6f;
const float DEVIL_EYE_Y = 0.15f;
const float ROVER_WHEEL_R = 0.19f, ROVER_WHEEL_X = 0.44f, ROVER_WHEEL_Z = 0.4f;
const float ROVER_DRILL_Y = 0.36f, ROVER_DRILL_Z = 0.62f;

// Colours.
const uint32_t SPI_SKIN = 0xEBC98A, SPI_SKIN2 = 0xD9A95E, SPI_STRIPE = 0x6B3A1E, SPI_LEG = 0x3B2418;
const uint32_t SPI_RED = 0xFF3A2A, SPI_FANG = 0xF7EEDC;
const uint32_t SAND_SKIN = 0xF2DDB4, SAND_BAND = 0xD9957E, SAND_BELLY = 0xFFF2DA, SAND_MOUTH = 0x5A1020, SAND_LIP = 0xE0707A;
const uint32_t SAND_TOOTH = 0xFFFBEE, SAND_HEAP = 0xE0A060, SAND_HEAP2 = 0xB87038;
const uint32_t DEV_DUST = 0xE8B878, DEV_DUST2 = 0xC98A4E, DEV_DUST3 = 0xF7DCA8, DEV_DARK = 0x4A2410;
const uint32_t ROV_WHITE = 0xE4DED2, ROV_RUST = 0xC0602E, ROV_DARK = 0x2E2A2A, ROV_PANEL = 0x2E4C8E, ROV_PANEL2 = 0x7FA8E8;
const uint32_t ROV_METAL = 0x9A968E, ROV_STEEL = 0xC8CCD2, ROV_HAZARD = 0xF2C230, ROV_EYE = 0xFF2A1E;
const uint32_t GOLD = 0xF2C230, GOLD_INK = 0x5A3A08;

// Mars's meshes (built by the functions below, freed with the models).
struct MarteMeshes {
  Mesh spider_body, spider_front[2], spider_legs[2];   // spider: body (origin on the ground); front legs (left, right: pivot at
                                                       // the hip); the other six in two sets of three (they step in turn)
  Mesh sand_body, sand_head, sand_mouth, sand_mound;   // sand spitter: the column out of the sand, the head (pivot at the
                                                       // neck), its mouth (it opens), the mound under the sand
  Mesh devil_whirl, devil_face, devil_stone;           // dust devil: the whirl (it spins), its face (eyes), a stone of the tornado
  Mesh rover_body, rover_wheel, rover_drill;           // rover: the body, one wheel (axle along X), the drill (axis along Z)
  Mesh trim_spider, trim_devil, trim_rover, rover_skirt;   // the mini-bosses' trims; the armoured rover's drill all round
};
MarteMeshes MA;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: marte.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
// Flashing while it winds up, as on the other planets (every four frames, unless the hit flashes it).
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

// One leg of the spider, from its hip (on the side sx) up to the knee and down to the foot on the ground.
void spider_leg(float sx, float hz, float fz) {
  const Vec3 hip = v3(sx * 0.13f, 0.0f, hz), knee = v3(sx * 0.4f, 0.22f, hz + (fz - hz) * 0.45f), foot = v3(sx * 0.62f, -SPIDER_HIP_Y, fz);
  tube(hip, knee, 0.034f, SPI_LEG, 3);
  tube(knee, foot, 0.027f, SPI_LEG, 3);
  ball(knee.x, knee.y, knee.z, 0.04f, SPI_LEG, 4, 2);
}

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// RAGNO DELLE DUNE (the runner): a pale sand spider as big as a dog, a round abdomen with two dark stripes
// and a small head-and-thorax in front with two big cartoon eyes, four little red ones over them and two pale
// fangs; eight dark legs with their knees high. From above: a light oval with stripes and a dark star of legs.
void build_spider(void) {
  begin();
  ell(0, 0.42f, -0.26f, 0.3f, 0.25f, 0.34f, SPI_SKIN, 8, 5);              // abdomen
  ell(0, 0.36f, 0.14f, 0.19f, 0.15f, 0.19f, SPI_SKIN2, 7, 4);             // head and thorax
  outline();
  ell(0, 0.5f, -0.22f, 0.28f, 0.14f, 0.075f, SPI_STRIPE, 8, 2);           // stripes on the abdomen
  ell(0, 0.47f, -0.4f, 0.23f, 0.12f, 0.065f, SPI_STRIPE, 8, 2);
  eye(-0.075f, 0.42f, 0.29f, 0.06f, 0.03f);
  eye(0.075f, 0.42f, 0.29f, 0.06f, 0.03f);
  unlit(true);
  for (int s = -1; s <= 1; s += 2) {                                      // the little red eyes over them
    ball((float)s * 0.14f, 0.42f, 0.25f, 0.022f, SPI_RED, 4, 2);
    ball((float)s * 0.045f, 0.51f, 0.26f, 0.02f, SPI_RED, 4, 2);
  }
  unlit(false);
  for (int s = -1; s <= 1; s += 2) {
    cone(v3((float)s * 0.05f, 0.28f, 0.29f), v3((float)s * 0.2f, -0.8f, 0.5f), 0.032f, 0.13f, SPI_FANG, 4);      // fangs
    tube(v3((float)s * 0.1f, 0.3f, 0.26f), v3((float)s * 0.16f, 0.12f, 0.42f), 0.022f, SPI_LEG, 3);             // palps
  }
  skip_outline();
  end(&MA.spider_body);
  // Front legs (hip frame: pivot on the side of the thorax): long, reaching forward.
  for (int side = 0; side < 2; ++side) {
    begin();
    spider_leg(side ? 1.0f : -1.0f, 0.0f, 0.5f);
    outline(0.018f);
    end(&MA.spider_front[side]);
  }
  // The other six (body frame, hips at SPIDER_HIP_Y): set 0 the second and the fourth on the left and the
  // third on the right, set 1 the others.
  for (int set = 0; set < 2; ++set) {
    begin();
    for (int i = 1; i < 4; ++i) {
      const float sx = ((i + set) & 1) ? 1.0f : -1.0f, hz = 0.16f - 0.1f * (float)i, fz = 0.42f - 0.36f * (float)i;
      const int fv = B.nv, ft = B.nt;
      spider_leg(sx, hz, fz);
      mb_apply(&B, fv, ft, xf_translate(v3(0.0f, SPIDER_HIP_Y, 0.0f)));
    }
    outline(0.018f);
    end(&MA.spider_legs[set]);
  }
}

// SPUTASABBIA (the shooter): a pale sand worm that comes out of the ground: a column of three ringed
// segments with a light belly, a round head with two eyes on top and a wide red mouth ringed with teeth (it
// opens wide to spit); at its foot the ring of sand where it came out. Under the sand, a mound of sand with
// a crest along the way it goes.
void build_sand_spitter(void) {
  begin();
  for (int k = 0; k < 3; ++k) {
    const float f = (float)k;
    ell(0, 0.1f + 0.19f * f, -0.02f * f, 0.3f - 0.035f * f, 0.15f, 0.28f - 0.03f * f, (k & 1) ? SAND_BAND : SAND_SKIN, 8, 4);
  }
  outline();
  for (int k = 0; k < 3; ++k) ell(0, 0.12f + 0.19f * (float)k, 0.2f - 0.035f * (float)k, 0.17f, 0.1f, 0.08f, SAND_BELLY, 6, 2);
  torus(xf_translate(v3(0, 0.02f, 0)), 0.36f, 0.08f, 10, 3, SAND_HEAP2);  // the ring of sand where it came out
  skip_outline();
  end(&MA.sand_body);
  begin();                                                                // head (neck frame)
  ell(0, 0.14f, 0.0f, 0.25f, 0.23f, 0.25f, SAND_SKIN, 8, 5);
  ell(0, 0.33f, -0.04f, 0.15f, 0.06f, 0.16f, SAND_BAND, 6, 2);            // a band over the crown
  outline();
  eye(-0.1f, 0.3f, 0.15f, 0.065f, 0.032f);
  eye(0.1f, 0.3f, 0.15f, 0.065f, 0.032f);
  skip_outline();
  end(&MA.sand_head);
  begin();                                                                // mouth (origin at its middle, on the front of the head)
  torus(xf_rot_x(D_HALF_PI), 0.13f, 0.045f, 8, 3, SAND_LIP);              // the lips
  outline(0.02f);
  ell(0, 0.0f, -0.01f, 0.12f, 0.11f, 0.04f, SAND_MOUTH, 6, 3);
  for (int k = 0; k < 6; ++k) {                                           // teeth all round, pointing in
    const float a = D_TWO_PI * ((float)k + 0.5f) / 6.0f;
    cone(v3(0.11f * d_cos(a), 0.11f * d_sin(a), 0.02f), v3(-d_cos(a), -d_sin(a), 0.25f), 0.024f, 0.065f, SAND_TOOTH, 3);
  }
  skip_outline();
  end(&MA.sand_mouth);
  begin();                                                                // the mound (origin on the ground in its middle)
  ell(0, 0.0f, -0.04f, 0.46f, 0.26f, 0.54f, SAND_HEAP, 8, 3);
  ell(0, 0.13f, -0.06f, 0.11f, 0.2f, 0.4f, SAND_HEAP2, 6, 3);             // the crest, along the way it goes
  outline(0.025f);
  for (int k = 0; k < 5; ++k) {                                           // clods around it
    const float a = 0.7f + 1.2f * (float)k;
    ball(0.44f * d_cos(a), 0.04f, -0.04f + 0.5f * d_sin(a), 0.085f, SAND_HEAP2, 4, 2);
  }
  skip_outline();
  end(&MA.sand_mound);
}

// DIAVOLETTO DI POLVERE (the swarm): a little whirl of light dust, a funnel from a point on the ground up to
// a wide top, with streaks of darker dust wound round it and specks flying round; two big eyes in its upper
// part and two little tufts on top like horns (it is a little devil). The whirl spins, the eyes do not.
void build_devil(void) {
  begin();
  {
    // The funnel: from the ground (-fly) up to its top, a band of colour each step.
    static const float PR[6][2] = { { -0.95f, 0.0f }, { -0.85f, 0.07f }, { -0.5f, 0.15f }, { -0.1f, 0.25f }, { 0.28f, 0.33f },
                                    { 0.36f, 0.0f } };
    static const uint32_t COLS[5] = { DEV_DUST2, DEV_DUST2, DEV_DUST, DEV_DUST, DEV_DUST3 };
    lathe(PR, 6, 9, 0.0f, 0.0f, 0.0f, 1.0f, xf_identity(), DEV_DUST, COLS);
  }
  outline(0.02f);
  for (int k = 0; k < 3; ++k) {                                           // streaks wound round it, tilted
    const float y = -0.55f + 0.32f * (float)k, r = 0.14f + 0.075f * (float)k;
    torus(xf_mul(xf_translate(v3(0, y, 0)), xf_rot_z(0.28f - 0.14f * (float)k)), r, 0.028f, 9, 2, DEV_DUST2);
  }
  for (int k = 0; k < 5; ++k) {                                           // specks flying round it
    const float a = 1.3f * (float)k, r = 0.3f + 0.05f * (float)(k & 1), y = -0.6f + 0.22f * (float)k;
    ball(r * d_cos(a), y, r * d_sin(a), 0.035f, DEV_DUST2, 4, 2);
  }
  skip_outline();
  end(&MA.devil_whirl);
  begin();                                                                // face: it looks where the devil goes
  for (int s = -1; s <= 1; s += 2)                                        // the two tufts on top
    cone(v3((float)s * 0.13f, 0.32f, 0.0f), v3((float)s * 0.45f, 1.0f, 0.15f), 0.07f, 0.17f, DEV_DUST2, 4);
  outline(0.018f);
  eye(-0.11f, DEVIL_EYE_Y, 0.31f, 0.085f, 0.042f);
  eye(0.11f, DEVIL_EYE_Y, 0.31f, 0.085f, 0.042f);
  box_rot(v3(-0.11f, DEVIL_EYE_Y + 0.11f, 0.33f), v3(0.07f, 0.016f, 0.012f), xf_rot_z(-0.35f), DEV_DARK);   // cheeky brows
  box_rot(v3(0.11f, DEVIL_EYE_Y + 0.11f, 0.33f), v3(0.07f, 0.016f, 0.012f), xf_rot_z(0.35f), DEV_DARK);
  ell(0, DEVIL_EYE_Y - 0.13f, 0.3f, 0.075f, 0.024f, 0.02f, DEV_DARK, 6, 2);                                 // the grin
  skip_outline();
  end(&MA.devil_face);
  begin();                                                                // a stone of the great dust devil's tornado
  ell(0, 0, 0, 0.2f, 0.15f, 0.17f, 0xA8765E, 5, 3);
  outline(0.025f);
  end(&MA.devil_stone);
}

// ROVER IMPAZZITO (the big one): an old exploration rover gone mad: a white chassis with rust patches and a
// yellow and black bumper, a blue solar panel on top, a mast with the camera head and its one big red eye
// (and a dead one), a whip antenna with a red tip; six dark wheels; in front, on its arm, the drill.
void build_rover(void) {
  begin();
  bbox(-0.36f, 0.26f, -0.58f, 0.36f, 0.64f, 0.5f, 0.06f, ROV_WHITE);       // chassis
  bbox(-0.32f, 0.12f, 0.46f, 0.32f, 0.36f, 0.62f, 0.0f, ROV_HAZARD);       // bumper
  bbox(-0.1f, 0.3f, 0.48f, 0.1f, 0.42f, 0.66f, 0.0f, ROV_METAL);           // the drill's arm
  cyl(v3(0.0f, 0.64f, 0.22f), v3(0, 1, 0), 0.05f, 0.04f, 0.46f, ROV_METAL, 5);   // mast
  bbox(-0.19f, 1.08f, 0.1f, 0.19f, 1.34f, 0.4f, 0.04f, ROV_WHITE);         // camera head
  outline(0.035f);
  bbox(-0.44f, 0.65f, -0.62f, 0.44f, 0.69f, 0.08f, 0.0f, ROV_PANEL);       // solar panel
  bbox(-0.44f, 0.692f, -0.28f, 0.44f, 0.698f, -0.25f, 0.0f, ROV_PANEL2);   // ...its lines
  bbox(-0.02f, 0.692f, -0.62f, 0.02f, 0.698f, 0.08f, 0.0f, ROV_PANEL2);
  bbox(-0.37f, 0.34f, -0.36f, -0.355f, 0.54f, 0.06f, 0.0f, ROV_RUST);      // rust patches on the sides and in front
  bbox(0.355f, 0.38f, -0.2f, 0.37f, 0.58f, 0.3f, 0.0f, ROV_RUST);
  bbox(-0.28f, 0.48f, 0.495f, -0.06f, 0.6f, 0.51f, 0.0f, ROV_RUST);
  for (int k = -1; k <= 1; k += 2)                                        // stripes
    bbox(0.09f * (float)k - 0.04f, 0.14f, 0.625f, 0.09f * (float)k + 0.04f, 0.34f, 0.63f, 0.0f, ROV_DARK);
  unlit(true);
  cyl(v3(0.07f, 1.21f, 0.39f), v3(0, 0, 1), 0.085f, 0.085f, 0.04f, ROV_EYE, 8);   // the mad red eye
  unlit(false);
  cyl(v3(-0.1f, 1.21f, 0.39f), v3(0, 0, 1), 0.05f, 0.05f, 0.03f, ROV_DARK, 6);    // the dead one
  shine(0.04f, 1.25f, 0.435f, 0.022f);
  tube(v3(-0.14f, 1.34f, 0.2f), v3(-0.24f, 1.7f, 0.12f), 0.014f, ROV_DARK, 3);    // whip antenna
  unlit(true);
  ball(-0.24f, 1.72f, 0.12f, 0.04f, ROV_EYE, 4, 2);
  unlit(false);
  skip_outline();
  end(&MA.rover_body);
  begin();                                                                // wheel: centre at the origin, axle along X
  cyl(v3(-0.07f, 0.0f, 0.0f), v3(1, 0, 0), ROVER_WHEEL_R, ROVER_WHEEL_R, 0.14f, ROV_DARK, 6);
  outline(0.025f);
  bbox(-0.075f, -0.045f, -0.11f, 0.075f, 0.045f, 0.11f, 0.0f, ROV_METAL); // the hub (it shows the wheel turning)
  skip_outline();
  end(&MA.rover_wheel);
  begin();                                                                // drill: from its base along +Z
  cyl(v3(0, 0, 0), v3(0, 0, 1), 0.12f, 0.1f, 0.08f, ROV_METAL, 6);
  cone(v3(0, 0, 0.06f), v3(0, 0, 1), 0.12f, 0.42f, ROV_STEEL, 6);
  outline(0.025f);
  for (int k = 0; k < 3; ++k) {                                           // the thread, a turn each
    const float z = 0.13f + 0.1f * (float)k, r = 0.1f - 0.025f * (float)k;
    box_rot(v3(0, r * 0.7f, z), v3(r * 0.9f, 0.012f, 0.022f), xf_rot_z(0.9f * (float)k), ROV_DARK);
  }
  skip_outline();
  end(&MA.rover_drill);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

// Giant spider: a golden hourglass on its abdomen and golden tips on its fangs (the crown on its head).
void build_spider_elite(void) {
  begin();
  cone(v3(0, 0.66f, -0.34f), v3(0, 0.25f, 1.0f), 0.085f, 0.13f, GOLD, 6);
  cone(v3(0, 0.69f, -0.08f), v3(0, -0.25f, -1.0f), 0.085f, 0.13f, GOLD, 6);
  for (int s = -1; s <= 1; s += 2) cone(v3((float)s * 0.075f, 0.2f, 0.36f), v3((float)s * 0.2f, -0.8f, 0.5f), 0.02f, 0.05f, GOLD, 4);
  outline(0.014f, GOLD_INK);
  end(&MA.trim_spider);
}

// Great dust devil: a golden band round its whirl (the crown floats over its tufts; the stones of its
// tornado are its move's).
void build_devil_elite(void) {
  begin();
  torus(xf_translate(v3(0, 0.05f, 0)), 0.27f, 0.03f, 8, 2, GOLD);
  end(&MA.trim_devil);
}

// Armoured rover: dark armour plates on its sides, steel spikes on its bumper; the drill all round it, a
// ring of drill bits round its wheels (lowered and spun when it drills all round).
void build_rover_elite(void) {
  const uint32_t armour = 0x4A4E57;
  begin();
  for (int s = -1; s <= 1; s += 2) bbox((float)s * 0.415f - 0.035f, 0.3f, -0.5f, (float)s * 0.415f + 0.035f, 0.6f, 0.46f, 0.0f, armour);
  outline(0.02f);
  for (int k = -1; k <= 1; ++k) cone(v3(0.2f * (float)k, 0.26f, 0.62f), v3(0, 0, 1), 0.045f, 0.15f, ROV_STEEL, 4);
  end(&MA.trim_rover);
  begin();                                                                // the ring of bits: origin at its middle
  torus(xf_identity(), 0.64f, 0.04f, 10, 2, ROV_METAL);
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * ((float)k + 0.5f) / 6.0f;
    cone(v3(0.64f * d_cos(a), 0.0f, 0.64f * d_sin(a)), v3(d_cos(a), -0.1f, d_sin(a)), 0.05f, 0.18f, ROV_STEEL, 3);
  }
  end(&MA.rover_skirt);
}

// --- monsters: poses -----------------------------------------------------------------------

// Spider: its legs step in turn as it runs (the zig-zag turns its body this way and that); reared up before
// its leap, the front of its body up and its front legs high and waving, flashing; in the leap low and
// stretched, in an arc; squashed when it lands. The giant spider crouches over the circle of its great leap,
// flashing, then flies there in a high arc (from Monster::way to cdx, cdz).
void draw_spider(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float step = d_sin(m.phase * 2.2f);
  float y = m.pos.y - 0.75f * rise * es, pitch = 0.0f, front = 0.0f, splay = 0.0f, legs = 0.0f;
  if (m.state == marte::SPIDER_REAR) {
    const float u = smooth01(progress(m) * 3.0f);
    pitch = -0.5f * u;
    front = -1.3f * u + 0.25f * u * d_sin(tk * 0.9f + (float)k);
    legs = 0.06f * d_sin(tk * 2.1f);
    flash = wind_flash(flash, m.state_t, 110);
  } else if (m.state == marte::SPIDER_LEAP) {
    const float f = m.el_len > 0.01f ? clampf(m.el_run / m.el_len, 0.0f, 1.0f) : 0.5f;
    y += 0.45f * es * d_sin(D_PI * f);
    pitch = 0.25f - 0.4f * f;
    front = -0.6f;
    splay = 0.35f;
  } else if (m.state == marte::SPIDER_LAND) {
    const float u = progress(m);
    sy *= 0.8f + 0.2f * smooth01(u * 2.0f);
    splay = 0.3f * (1.0f - u);
  }
  if (m.elite && m.el_act == marte::EM_GREAT_LEAP) {
    const float total = dist2d(m.way, v3(m.cdx, 0.0f, m.cdz)), f = total > 0.01f ? clampf(dist2d(m.way, m.pos) / total, 0.0f, 1.0f) : 0.0f;
    if (f <= 0.0f) {                                      // crouched over its circle
      sy *= 0.8f;
      splay = 0.3f;
      front = -0.4f;
      flash = wind_flash(flash, m.el_t, 130);
    } else {                                              // in the air
      y += 3.0f * 4.0f * f * (1.0f - f);
      pitch = 0.4f - 0.8f * f;
      front = -0.8f;
      splay = 0.4f;
    }
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&MA.spider_body, root, flash);
  for (int s = 0; s < 2; ++s) {                           // front legs: they step with the set of their side, and rise
    const float sx = s ? 1.0f : -1.0f, lift = 0.05f * fmaxf(0.0f, s ? -step : step);
    const Xform hip = xf_translate(v3(sx * 0.02f, SPIDER_HIP_Y + lift, 0.2f));
    push(&MA.spider_front[s], xf_mul(root, xf_mul(hip, xf_rot_x(front + legs * sx))), flash);
  }
  for (int set = 0; set < 2; ++set) {
    const float ph = set ? -step : step, lift = 0.06f * fmaxf(0.0f, ph);
    const Xform swing = xf_mul(xf_rot_y(0.14f * ph), xf_scale(1.0f + splay, 1.0f, 1.0f));
    push(&MA.spider_legs[set], xf_mul(root, xf_mul(xf_translate(v3(0.0f, lift, 0.0f)), swing)), flash);
  }
  if (m.elite) {
    push(&MA.trim_spider, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.5f, 0.12f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Sand spitter: under the sand only the mound that runs (it bobs; as it comes up out of the ground it grows);
// out of it the column with the head. It pops out leaning back with its mouth swelling while its lane fills
// (flashing), lunges with the jet with its mouth wide, then sways looking at its target, and sinks back.
void draw_sand_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  if (m.under || m.rise > 0) {
    const float grow = m.rise > 0 ? 1.0f - rise : 1.0f;
    const float bob = 1.0f + 0.15f * d_sin(tk * 0.4f + (float)k);
    const Xform root = scaled(at(m.pos.x, 0.0f, m.pos.z, m.yaw), es * grow, es * grow * bob, es * grow);
    push(&MA.sand_mound, root, flash);
    return;
  }
  float sink = 0.0f, lean = 0.08f * d_sin(tk * 0.07f + (float)k), mouth = 1.0f, sway = 0.05f * d_sin(tk * 0.05f + (float)k);
  if (m.state == marte::SAND_AIM) {
    const float u = progress(m);
    sink = 1.0f - smooth01(u * 4.0f);                     // out of the sand in the first quarter
    lean = -0.4f * smooth01(u * 2.0f);
    mouth = 1.0f + 0.45f * u;
    sway = 0.0f;
    flash = wind_flash(flash, m.state_t, 110);
  } else if (m.state == marte::SAND_JET) {
    const float u = progress(m), lunge = clampf(1.0f - u * 8.0f, 0.0f, 1.0f);   // the lunge of the jet
    lean = lean * (1.0f - lunge) + 0.5f * lunge;
    mouth = 1.0f + 0.5f * lunge;
  } else if (m.state == marte::SAND_DIVE) {
    sink = smooth01(progress(m));
    lean = 0.3f * sink;
    mouth = 0.8f;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, m.pos.y - 0.9f * sink * es, m.pos.z, m.yaw), xf_rot_z(sway)), sxz, sy, sxz);
  push(&MA.sand_body, root, flash);
  const Xform head = part(root, 0.0f, SAND_NECK_Y, 0.0f, lean);
  push(&MA.sand_head, head, flash);
  push(&MA.sand_mouth, xf_mul(head, xf_mul(xf_translate(v3(0.0f, 0.12f, 0.24f)), xf_scale(mouth, mouth, 1.0f))), flash);
  if (sink < 0.5f) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Dust devil: the whirl spins under its face (faster in a storm's wind and when it darts in, leaning towards
// its target), wobbling; the great dust devil swells while its circle is marked and spins wide and fast while
// it pulls, its stones whirling round it.
void draw_devil(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const bool pull = m.elite && m.el_act == marte::EM_PULL;
  const bool dart = m.cd == 0 && m.target >= 0 && dist2d(g.pl[m.target].pos, m.pos) < 4.5f;
  float speed = storm_on(g) ? 0.6f : 0.42f, wide = 1.0f, tall = 1.0f, lean = 0.0f;
  if (dart) {
    speed = 0.75f;
    lean = 0.25f;
  }
  if (pull) {
    const float u = clampf((float)m.el_t / (float)marte::PULL_WARN, 0.0f, 1.0f);
    speed = 0.6f + 0.5f * u;
    wide = 1.0f + 0.4f * u;
    tall = 1.0f + 0.15f * u;
    lean = 0.0f;
    if (m.el_t < marte::PULL_WARN) flash = wind_flash(flash, m.el_t, 120);
  }
  const float spin = tk * speed + (float)k * 1.7f, wob = 0.06f * d_sin(tk * 0.13f + (float)k);
  const Xform base = xf_mul(xf_translate(v3(m.pos.x, y, m.pos.z)), xf_mul(xf_rot_y(m.yaw), xf_rot_x(lean)));
  push(&MA.devil_whirl, xf_mul(base, xf_mul(xf_rot_z(wob), xf_mul(xf_rot_y(spin), xf_scale(sxz * wide, sy * tall, sxz * wide)))), flash);
  const float bob = 0.03f * d_sin(tk * 0.3f + (float)k);
  const Xform face = scaled(xf_mul(base, xf_translate(v3(0.0f, bob, 0.0f))), sxz, sy * tall, sxz);
  push(&MA.devil_face, face, flash);
  if (m.elite) {
    push(&MA.trim_devil, xf_mul(base, xf_mul(xf_rot_y(spin), xf_scale(sxz * wide, sy * tall, sxz * wide))), flash);
    push(&M.crown, xf_mul(face, xf_mul(xf_translate(v3(0, 0.42f, -0.02f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  if (pull)
    for (int s = 0; s < marte::DEVIL_STONES; ++s) {
      const Vec3 st = marte::devil_stone(m.pos, m.el_t, s);
      const Xform tumble = xf_mul(xf_rot_y(tk * 0.3f + (float)s), xf_rot_x(tk * 0.2f));
      push(&MA.devil_stone, xf_mul(xf_translate(v3(st.x, st.y + 0.18f, st.z)), tumble));
    }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.7f * es * wide, 1.0f, 0.7f * es * wide)));
}

// Rover: the wheels turn as it drives; marking its lane the engine shakes it and its wheels spin on the spot
// (flashing), in the charge it rears a little; stunned against a wall it leans, its antenna wobbling, with
// the stars. Its drill turns while its sector fills (flashing), faster when it bites. The armoured rover
// lowers the ring of bits round its wheels and spins it while its circle fills, faster when it bites.
void draw_rover(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float dx = 0.0f, pitch = 0.0f, roll = 0.0f, wheel = m.phase * 2.6f, drill = tk * 0.15f, push_out = 0.0f;
  bool stars = false;
  if (m.state == marte::ROVER_AIM) {
    dx = 0.03f * d_sin(tk * 2.9f);
    wheel = tk * 0.6f;
    pitch = -0.04f * progress(m);
    flash = wind_flash(flash, m.state_t, 110);
  } else if (m.state == marte::ROVER_CHARGE) {
    pitch = -0.1f;
    wheel = tk * 0.9f;
  } else if (m.state == marte::ROVER_STUN) {
    roll = 0.12f * d_sin(tk * 0.2f);
    pitch = 0.08f;
    stars = true;
  } else if (m.state == marte::ROVER_DRILL) {
    const int t = m.windup - m.state_t;                   // frames since it began: it bites at DRILL_WIND
    const bool before = t < marte::DRILL_WIND;
    drill = tk * (before ? 0.5f + 0.02f * (float)t : 1.6f);
    pitch = 0.06f;
    push_out = before ? 0.06f * (float)t / (float)marte::DRILL_WIND : 0.14f;
    if (before) flash = wind_flash(flash, m.state_t, 110);
  }
  const bool ring = m.elite && m.el_act == marte::EM_DRILL_RING;
  if (ring && m.el_t < marte::RING_WIND) flash = wind_flash(flash, m.el_t, 130);
  const Xform tilt = xf_mul(xf_rot_x(pitch), xf_rot_z(roll));
  const Xform root = scaled(xf_mul(at(m.pos.x + dx, m.pos.y - 1.4f * rise * es, m.pos.z, m.yaw), tilt), sxz, sy, sxz);
  push(&MA.rover_body, root, flash);
  for (int s = -1; s <= 1; s += 2)
    for (int w = -1; w <= 1; ++w) {
      const Vec3 axle = v3((float)s * ROVER_WHEEL_X, ROVER_WHEEL_R, (float)w * ROVER_WHEEL_Z);
      push(&MA.rover_wheel, xf_mul(root, xf_mul(xf_translate(axle), xf_rot_x(wheel))), flash);
    }
  push(&MA.rover_drill, xf_mul(root, xf_mul(xf_translate(v3(0.0f, ROVER_DRILL_Y, ROVER_DRILL_Z + push_out)), xf_rot_z(drill))), flash);
  if (m.elite) {
    push(&MA.trim_rover, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.34f, 0.25f)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
    // The ring of bits round its wheels: it spins and opens out when it drills all round.
    const float out = ring ? smooth01((float)m.el_t / 12.0f) : 0.0f, turn = ring ? tk * (m.el_t < marte::RING_WIND ? 0.3f : 0.9f) : 0.0f;
    const Xform spin = xf_mul(xf_rot_y(turn), xf_scale(1.0f + 0.2f * out, 1.0f, 1.0f + 0.2f * out));
    push(&MA.rover_skirt, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 0.2f, -0.04f)), spin)), flash);
  }
  if (stars) {
    const Vec3 top = v3(m.pos.x, m.pos.y + 1.55f * es, m.pos.z);
    for (int s = 0; s < 3; ++s) {
      const float a = tk * 0.15f + D_TWO_PI * (float)s / 3.0f;
      push(&M.stars, at(top.x + 0.3f * es * d_cos(a), top.y + 0.05f * d_sin(a * 2.0f), top.z + 0.3f * es * d_sin(a), a * 1.5f));
    }
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

}  // namespace look

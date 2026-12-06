// Marte (Mars, 0.8): the look of its creatures. The meshes and the poses of the four monsters (dune
// spider, sand spitter, dust devil, mad rover) and the trims of their three mini-bosses (giant spider,
// great dust devil, armoured rover). The rows that point here are in worlds/looks.cpp; the helpers in
// view/draw_int.h; the states shared with the rules in game/sim/worlds/marte.h.
//
// PLACEHOLDERS of the contract of Mars (docs/pianeti/marte.md, slice M1): simple shapes that show what
// the monster is doing (a sand spitter under the sand is a mound that runs; every move flashes while it
// winds up, as on the other planets). The final looks are written in this file.
#include "game/view/draw_int.h"
#include "game/sim/worlds/marte.h"

namespace look {

namespace {

// Mars's meshes (built by the functions below, freed with the models).
struct MarteMeshes {
  Mesh spider_body, spider_legs[2];            // spider: body (origin on the ground); the legs in two sets of four (they step in turn)
  Mesh sand_body, sand_head, sand_mound;       // sand spitter: the column out of the sand, its head (pivot at the neck), the mound
  Mesh devil_whirl, devil_head;                // dust devil: the whirl (origin in the middle of the body: it spins), the head
  Mesh rover_body, rover_wheel;                // rover: the body (origin on the ground), one wheel (axle along X, centre at the origin)
  Mesh trim_spider, trim_devil, trim_rover;    // the mini-bosses' trims, on the body (the devil's: on its head)
};
MarteMeshes MA;

const float SAND_NECK_Y = 0.62f;               // the sand spitter's head hangs from here (body coordinates)
const float DEVIL_HEAD_Y = 0.16f;              // the devil's head over the middle of its whirl
const float ROVER_WHEEL_R = 0.2f, ROVER_WHEEL_X = 0.43f, ROVER_WHEEL_Z = 0.4f;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: marte.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// PLACEHOLDER. RAGNO DELLE DUNE: a pale ochre spider with dark stripes on its round abdomen, two big
// cartoon eyes and four little red ones, two fangs; eight dark legs, in two sets of four.
void build_spider(void) {
  const uint32_t skin = 0xE6B866, stripe = 0x8C5A2E, leg = 0x4E3220, fang = 0xF2EAD8;
  begin();
  ell(0, 0.4f, -0.22f, 0.27f, 0.23f, 0.31f, skin, 8, 5);                 // abdomen
  ell(0, 0.34f, 0.15f, 0.18f, 0.14f, 0.18f, skin, 7, 4);                 // head and thorax
  outline();
  ell(0, 0.47f, -0.2f, 0.25f, 0.13f, 0.07f, stripe, 8, 2);                // stripes on the abdomen
  ell(0, 0.45f, -0.36f, 0.2f, 0.11f, 0.06f, stripe, 8, 2);
  eye(-0.07f, 0.42f, 0.29f, 0.055f, 0.028f);
  eye(0.07f, 0.42f, 0.29f, 0.055f, 0.028f);
  unlit(true);
  for (int s = -1; s <= 1; s += 2) {
    ball((float)s * 0.13f, 0.4f, 0.25f, 0.02f, 0xFF4030, 4, 2);
    ball((float)s * 0.04f, 0.5f, 0.26f, 0.018f, 0xFF4030, 4, 2);
  }
  unlit(false);
  for (int s = -1; s <= 1; s += 2) cone(v3((float)s * 0.05f, 0.27f, 0.3f), v3(0, -0.8f, 0.4f), 0.03f, 0.12f, fang, 4);
  skip_outline();
  end(&MA.spider_body);
  // The legs: from the side of the thorax up to the knee and down to the ground. Set 0: the first and
  // third on the left, the second and fourth on the right; set 1 the others.
  for (int set = 0; set < 2; ++set) {
    begin();
    for (int i = 0; i < 4; ++i) {
      const float s = ((i + set) & 1) ? 1.0f : -1.0f, z = 0.24f - 0.15f * (float)i, fz = 0.45f - 0.42f * (float)i;
      const Vec3 hip = v3(s * 0.12f, 0.33f, z), knee = v3(s * 0.38f, 0.56f, z + (fz - z) * 0.4f), foot = v3(s * 0.6f, 0.0f, fz);
      tube(hip, knee, 0.032f, leg, 3);
      tube(knee, foot, 0.026f, leg, 3);
    }
    outline(0.018f);
    end(&MA.spider_legs[set]);
  }
}

// PLACEHOLDER. SPUTASABBIA: a pale sand worm that comes out of the ground: a column of three ringed
// segments with a light belly, a round head with a wide dark mouth ringed with teeth and two eyes on
// top; under the sand, a mound of red sand with a crest.
void build_sand_spitter(void) {
  const uint32_t skin = 0xEAD3A2, band = 0xC98E7A, belly = 0xF6EAD0, mouth = 0x5A1420, tooth = 0xFFF8E8;
  const uint32_t sand = 0xC8794A, sand2 = 0xA85E38;
  begin();
  for (int k = 0; k < 3; ++k) {
    const float f = (float)k;
    ell(0, 0.08f + 0.2f * f, 0.0f, 0.3f - 0.035f * f, 0.16f, 0.28f - 0.03f * f, (k & 1) ? band : skin, 8, 4);
  }
  outline();
  for (int k = 0; k < 3; ++k) ell(0, 0.1f + 0.2f * (float)k, 0.2f - 0.03f * (float)k, 0.17f, 0.1f, 0.08f, belly, 6, 3);
  torus(xf_translate(v3(0, 0.02f, 0)), 0.36f, 0.07f, 10, 3, sand2);       // the ring of sand where it came out
  skip_outline();
  end(&MA.sand_body);
  begin();
  ell(0, 0.12f, 0.04f, 0.24f, 0.22f, 0.24f, skin, 8, 5);
  outline();
  torus(xf_mul(xf_translate(v3(0, 0.1f, 0.24f)), xf_rot_x(D_HALF_PI)), 0.13f, 0.045f, 8, 3, band);   // the lips
  ell(0, 0.1f, 0.25f, 0.12f, 0.11f, 0.04f, mouth, 6, 3);
  for (int k = 0; k < 6; ++k) {
    const float a = D_TWO_PI * (float)k / 6.0f;
    cone(v3(0.11f * d_cos(a), 0.1f + 0.11f * d_sin(a), 0.26f), v3(-d_cos(a), -d_sin(a), 0.2f), 0.022f, 0.06f, tooth, 3);
  }
  eye(-0.09f, 0.3f, 0.14f, 0.06f, 0.03f);
  eye(0.09f, 0.3f, 0.14f, 0.06f, 0.03f);
  skip_outline();
  end(&MA.sand_head);
  begin();
  ell(0, 0.0f, 0.0f, 0.5f, 0.26f, 0.5f, sand, 8, 3);
  ell(0, 0.12f, 0.0f, 0.12f, 0.2f, 0.36f, sand2, 6, 3);                    // the crest, along the way it goes
  for (int k = 0; k < 5; ++k) {
    const float a = 1.25f * (float)k;
    ball(0.42f * d_cos(a), 0.04f, 0.42f * d_sin(a), 0.09f, sand2, 4, 2);
  }
  outline(0.025f);
  end(&MA.sand_mound);
}

// PLACEHOLDER. DIAVOLETTO: a little whirl of red dust (four rings, wider at the top) with a red head,
// two dark horns and yellow eyes. The origin is in the middle of the body (Monster::fly).
void build_devil(void) {
  const uint32_t dust = 0xD9844A, dust2 = 0xF0B27A, head = 0xE04A2E, horn = 0x3A1810;
  begin();
  for (int k = 0; k < 4; ++k) {
    const float y = -0.42f + 0.14f * (float)k, r = 0.08f + 0.07f * (float)k;
    torus(xf_mul(xf_translate(v3(0.03f * (float)(k & 1), y, 0)), xf_rot_z(0.12f * (float)(k - 1))), r, 0.045f + 0.01f * (float)k, 10, 3,
          (k & 1) ? dust2 : dust);
  }
  end(&MA.devil_whirl);
  begin();
  ell(0, DEVIL_HEAD_Y, 0.0f, 0.17f, 0.15f, 0.16f, head, 8, 5);
  for (int s = -1; s <= 1; s += 2)
    cone(v3((float)s * 0.1f, DEVIL_HEAD_Y + 0.1f, -0.02f), v3((float)s * 0.5f, 1.0f, -0.2f), 0.045f, 0.14f, horn, 5);
  outline(0.02f);
  unlit(true);
  ell(-0.06f, DEVIL_HEAD_Y + 0.02f, 0.14f, 0.04f, 0.05f, 0.02f, 0xFFE45C, 5, 3);
  ell(0.06f, DEVIL_HEAD_Y + 0.02f, 0.14f, 0.04f, 0.05f, 0.02f, 0xFFE45C, 5, 3);
  unlit(false);
  ell(0, DEVIL_HEAD_Y - 0.07f, 0.14f, 0.07f, 0.025f, 0.02f, horn, 6, 2);   // the grin
  skip_outline();
  end(&MA.devil_head);
}

// PLACEHOLDER. ROVER IMPAZZITO: an old rover gone mad: a white chassis with rust patches, a solar
// panel, a bumper in front, a mast with a camera head and two red eyes; six dark wheels.
void build_rover(void) {
  const uint32_t white = 0xD8D0C4, rust = 0xA4502A, dark = 0x34302E, panel = 0x2C3E6C, metal = 0x8E8A86;
  begin();
  bbox(-0.36f, 0.28f, -0.58f, 0.36f, 0.66f, 0.58f, 0.06f, white);          // chassis
  bbox(-0.3f, 0.12f, 0.5f, 0.3f, 0.38f, 0.7f, 0.05f, metal);               // bumper
  outline(0.035f);
  bbox(-0.42f, 0.66f, -0.6f, 0.42f, 0.7f, 0.1f, 0.0f, panel);              // solar panel
  bbox(-0.37f, 0.36f, -0.3f, -0.355f, 0.56f, 0.2f, 0.0f, rust);            // rust patches on the sides
  bbox(0.355f, 0.4f, -0.1f, 0.37f, 0.6f, 0.4f, 0.0f, rust);
  cyl(v3(0.0f, 0.66f, 0.3f), v3(0, 1, 0), 0.05f, 0.05f, 0.5f, metal, 6);  // mast
  skip_outline();
  bbox(-0.2f, 1.12f, 0.18f, 0.2f, 1.38f, 0.44f, 0.04f, white);             // camera head
  outline(0.03f);
  unlit(true);
  for (int s = -1; s <= 1; s += 2) cyl(v3((float)s * 0.09f, 1.25f, 0.43f), v3(0, 0, 1), 0.06f, 0.06f, 0.04f, 0xFF3A2A, 8);
  unlit(false);
  tube(v3(-0.14f, 1.38f, 0.3f), v3(-0.2f, 1.62f, 0.26f), 0.015f, dark, 3);   // antenna
  skip_outline();
  end(&MA.rover_body);
  begin();
  cyl(v3(-0.07f, 0.0f, 0.0f), v3(1, 0, 0), ROVER_WHEEL_R, ROVER_WHEEL_R, 0.14f, dark, 8);
  outline(0.025f);
  bbox(-0.075f, -0.04f, -0.04f, 0.075f, 0.04f, 0.04f, 0.0f, metal);       // the hub (it shows the wheel turning)
  skip_outline();
  end(&MA.rover_wheel);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

void build_spider_elite(void) {        // PLACEHOLDER: a golden hourglass on the abdomen
  begin();
  cone(v3(0, 0.62f, -0.3f), v3(0, 0, 1), 0.08f, 0.12f, 0xF2C230, 6);
  cone(v3(0, 0.62f, -0.06f), v3(0, 0, -1), 0.08f, 0.12f, 0xF2C230, 6);
  end(&MA.trim_spider);
}

void build_devil_elite(void) {         // PLACEHOLDER: golden horns and a golden ring round the whirl
  begin();
  for (int s = -1; s <= 1; s += 2)
    cone(v3((float)s * 0.1f, DEVIL_HEAD_Y + 0.1f, -0.02f), v3((float)s * 0.5f, 1.0f, -0.2f), 0.05f, 0.18f, 0xF2C230, 6);
  torus(xf_translate(v3(0, -0.02f, 0)), 0.3f, 0.03f, 10, 3, 0xF2C230);
  end(&MA.trim_devil);
}

void build_rover_elite(void) {         // PLACEHOLDER: dark armour plates on the sides, spikes on the bumper
  const uint32_t armour = 0x4A4E57;
  begin();
  for (int s = -1; s <= 1; s += 2) bbox((float)s * 0.41f - 0.05f, 0.3f, -0.5f, (float)s * 0.41f + 0.05f, 0.62f, 0.5f, 0.0f, armour);
  for (int k = -1; k <= 1; ++k) cone(v3(0.2f * (float)k, 0.25f, 0.7f), v3(0, 0, 1), 0.05f, 0.16f, 0xD8DCE4, 4);
  end(&MA.trim_rover);
}

// --- monsters: poses -----------------------------------------------------------------------

// PLACEHOLDER. Spider: its legs step in turn; reared up before the leap (the front up, flashing), low
// and stretched in the leap, squashed when it lands. The giant spider crouches over the circle of its
// great leap, then flies there in an arc (from Monster::way to cdx, cdz).
void draw_spider(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  float y = m.pos.y - 0.7f * rise * es, pitch = 0.0f, step = d_sin(m.phase * 2.0f);
  if (m.state == marte::SPIDER_REAR) {
    pitch = -0.55f * smooth01(progress(m) * 3.0f);
    step = 0.4f * d_sin((float)g.tick * 2.3f);
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == marte::SPIDER_LEAP) {
    pitch = 0.2f;
    y += 0.2f * es;
    step = 1.0f;
  } else if (m.state == marte::SPIDER_LAND) {
    sy *= 0.85f;
  }
  if (m.elite && m.el_act == marte::EM_GREAT_LEAP) {
    const float total = dist2d(m.way, v3(m.cdx, 0.0f, m.cdz)), f = total > 0.01f ? clampf(dist2d(m.way, m.pos) / total, 0.0f, 1.0f) : 0.0f;
    if (f <= 0.0f) {                                    // crouched over its circle
      sy *= 0.85f;
      if ((m.el_t >> 2) & 1) flash = flash ? flash : 110;
    } else {
      y += 3.0f * 4.0f * f * (1.0f - f);
      pitch = 0.3f;
    }
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch)), sxz, sy, sxz);
  push(&MA.spider_body, root, flash);
  for (int set = 0; set < 2; ++set) {
    const float lift = 0.05f * fmaxf(0.0f, set ? -step : step);
    push(&MA.spider_legs[set], xf_mul(root, xf_translate(v3(0.0f, lift, 0.0f))), flash);
  }
  if (m.elite) {
    push(&MA.trim_spider, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.47f, 0.15f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Sand spitter: under the sand only the mound that runs; out of it the column with the
// head: it pops out, leans back with its mouth swelling while its lane fills (flashing), lunges with
// the jet, then sways looking at its target, and sinks back.
void draw_sand_spitter(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  if (m.under) {
    const Xform root = scaled(at(m.pos.x, 0.0f, m.pos.z, m.yaw), es, es * (1.0f + 0.15f * d_sin(tk * 0.4f + (float)k)), es);
    push(&MA.sand_mound, root, flash);
    return;
  }
  float sink = rise, lean = 0.1f * d_sin(tk * 0.08f + (float)k), mouth = 1.0f;
  if (m.state == marte::SAND_AIM) {
    const float u = progress(m);
    sink = fmaxf(sink, 1.0f - smooth01(u * 4.0f));       // out of the sand in the first quarter
    lean = -0.35f * smooth01(u * 2.0f);
    mouth = 1.0f + 0.35f * u;
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == marte::SAND_JET && progress(m) < 0.1f) {   // the lunge of the jet
    lean = 0.45f;
    mouth = 1.3f;
  } else if (m.state == marte::SAND_DIVE) {
    sink = smooth01(progress(m));
  }
  const Xform root = scaled(at(m.pos.x, m.pos.y - 0.9f * sink * es, m.pos.z, m.yaw), sxz, sy, sxz);
  push(&MA.sand_body, root, flash);
  push(&MA.sand_head, xf_mul(part(root, 0.0f, SAND_NECK_Y, 0.0f, lean), xf_scale(mouth, mouth, mouth)), flash);
  if (sink < 0.5f) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

// PLACEHOLDER. Dust devil: the whirl spins under its head (faster in a storm's wind); the great dust
// devil spins faster and wider while it pulls.
void draw_devil(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const bool pull = m.elite && m.el_act == marte::EM_PULL;
  const float spin = tk * (pull ? 0.9f : (storm_on(g) ? 0.6f : 0.4f)) + (float)k * 1.7f, wide = pull ? 1.3f : 1.0f;
  const Xform base = xf_translate(v3(m.pos.x, y, m.pos.z));
  push(&MA.devil_whirl, xf_mul(base, xf_mul(xf_rot_y(spin), xf_scale(sxz * wide, sy, sxz * wide))), flash);
  const float bob = 0.03f * d_sin(tk * 0.3f + (float)k);
  const Xform head = scaled(xf_mul(base, xf_mul(xf_translate(v3(0.0f, bob, 0.0f)), xf_rot_y(m.yaw))), sxz, sy, sxz);
  push(&MA.devil_head, head, flash);
  if (m.elite) {
    push(&MA.trim_devil, head, flash);
    push(&M.crown, xf_mul(head, xf_mul(xf_translate(v3(0, DEVIL_HEAD_Y + 0.13f, 0.0f)), xf_scale(0.55f, 0.55f, 0.55f))), flash);
  }
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.6f * es, 1.0f, 0.6f * es)));
}

// PLACEHOLDER. Rover: the wheels turn as it drives; marking its lane the engine shakes it (flashing),
// in the charge it rears a little; stunned against a wall it leans, its eyes out, with the stars.
void draw_rover(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  float dx = 0.0f, pitch = 0.0f, roll = 0.0f, wheel = m.phase * 2.0f;
  bool stars = false;
  if (m.state == marte::ROVER_AIM) {
    dx = 0.03f * d_sin(tk * 2.9f);
    wheel = tk * 0.6f;
    if ((m.state_t >> 2) & 1) flash = flash ? flash : 110;
  } else if (m.state == marte::ROVER_CHARGE) {
    pitch = -0.08f;
    wheel = tk * 0.9f;
  } else if (m.state == marte::ROVER_STUN) {
    roll = 0.12f * d_sin(tk * 0.2f);
    pitch = 0.06f;
    stars = true;
  }
  const Xform tilt = xf_mul(xf_rot_x(pitch), xf_rot_z(roll));
  const Xform root = scaled(xf_mul(at(m.pos.x + dx, m.pos.y - 1.4f * rise * es, m.pos.z, m.yaw), tilt), sxz, sy, sxz);
  push(&MA.rover_body, root, flash);
  for (int s = -1; s <= 1; s += 2)
    for (int w = -1; w <= 1; ++w) {
      const Vec3 axle = v3((float)s * ROVER_WHEEL_X, ROVER_WHEEL_R, (float)w * ROVER_WHEEL_Z);
      push(&MA.rover_wheel, xf_mul(root, xf_mul(xf_translate(axle), xf_rot_x(wheel))), flash);
    }
  if (m.elite) {
    push(&MA.trim_rover, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.38f, 0.31f)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
  }
  if (stars) {
    const Vec3 top = v3(m.pos.x, m.pos.y + 1.55f * es, m.pos.z);
    for (int s = 0; s < 3; ++s) {
      const float a = tk * 0.15f + D_TWO_PI * (float)s / 3.0f;
      push(&M.stars, at(top.x + 0.3f * es * d_cos(a), top.y + 0.05f * d_sin(a * 2.0f), top.z + 0.3f * es * d_sin(a), a * 1.5f));
    }
  }
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
}

}  // namespace look

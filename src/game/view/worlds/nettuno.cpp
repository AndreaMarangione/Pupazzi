// Nettuno (Neptune, 0.14): the look of its creatures. The meshes and the poses of the monsters (current shark, lantern fish, piranha, armoured
// crab, the tentacle of the Kraken) and of the three mini-bosses (the hammerhead, the great lantern, the emperor crab), the light of the
// lanterns (SK_LUME), the jet of ink (SK_INK). The rows that point here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states
// shared with the rules in game/sim/worlds/nettuno.h.
//
// On the blue sea bed what moves is warm or bright: the shark steel blue with a pale belly and a red mouth; the lantern fish dark plum with
// a glowing yellow lamp and a mouth full of teeth; the piranhas orange and red; the crab vermilion with a great ivory claw; the tentacles
// magenta with pink suckers. The hammerhead has its wide head and a scar, the great lantern three lamps, the emperor crab golden plates
// on its shell (gone once its armour is broken). Every move is shown before it lands: the shark sinks into the sand, the lamp of the
// lantern swells, the piranhas line up, the crab lifts its claw, the tentacle leans back.
#include "game/view/draw_int.h"
#include "game/sim/worlds/nettuno.h"

namespace look {

namespace {

const uint32_t SH_BLUE = 0x4A6C94, SH_BLUE2 = 0x35506E, SH_PALE = 0xE6EEF2, SH_DARK = 0x16202E, SH_RED = 0xD8485A;
const uint32_t LA_BODY = 0x5A3A6E, LA_BODY2 = 0x7C4E90, LA_FIN = 0xC07AB8, LA_LAMP = 0xFFF07A, LA_DARK = 0x1E1228, LA_TOOTH = 0xFFF8E8;
const uint32_t PI_RED = 0xF0642E, PI_BELLY = 0xFFD070, PI_FIN = 0xB02E3A, PI_DARK = 0x3A1218;
const uint32_t CR_RED = 0xE0482E, CR_RED2 = 0xB83222, CR_IVORY = 0xFFE4BC, CR_DARK = 0x3A120E, CR_GOLD = 0xFFC93C;
const uint32_t TE_SKIN = 0xB03A8E, TE_SKIN2 = 0xD45EAE, TE_SUCK = 0xFFC4DC, TE_DARK = 0x34102C;

struct NettunoMeshes {
  Mesh sh_body, sh_tail, sh_fin, sh_jaw, sh_hammer;   // shark: trunk (origin in its middle), tail (pivot at its root, -Z), a side fin (pivot
                                                      // at the body, -X), the jaw (pivot at the back of the mouth), the hammer (with the trunk)
  Mesh la_body, la_fin, la_rod, la_lamp, la_jaw;      // lantern: body, a fin (as above), the rod (pivot on the forehead), the lamp (radius 1), the jaw
  Mesh la_more;                                       // the great one's two other rods, their lamps on them
  Mesh pi_body, pi_tail;
  Mesh cr_body, cr_leg, cr_big, cr_thumb, cr_small, cr_gold;   // crab: shell with its eyes, a leg (pivot at the shell, -X), the big claw (pivot at its
                                                      // elbow, along +Z) and its thumb, the small one, the golden plates
  Mesh te_seg, te_tip;                                // tentacle: a stretch (along +Y from 0 to 1, radius 1) with its suckers, the tip
  Mesh lume, ink;
};
NettunoMeshes NE;

float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

const float LA_ROD_Y = 0.24f, LA_ROD_Z = 0.12f;
const float CR_CLAW_X = 0.44f, CR_CLAW_Y = 0.52f, CR_CLAW_Z = 0.3f;

void ground_shadow(const Game& g, const Monster& m, float es) {
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}
void swimmer_shadow(const Game& g, const Monster& m, float es) {
  if (m.rise == 0 && !level_pit_at(&g.L, m.pos.x, m.pos.z))
    push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)) + 0.01f, m.pos.z)), es, 1.0f, es));
}

}  // namespace

// --- meshes --------------------------------------------------------------------------------------------------------------------

void build_shark(void) {
  begin();                                                                         // looking along +Z
  ell(0, 0, 0.06f, 0.24f, 0.22f, 0.5f, SH_BLUE, 9, 6);
  cone(v3(0, 0.02f, 0.36f), v3(0, 0.06f, 1.0f), 0.2f, 0.42f, SH_BLUE, 8);
  cone(v3(0, 0.14f, -0.02f), v3(0, 1.0f, -0.55f), 0.13f, 0.42f, SH_BLUE2, 4);      // the fin on its back
  outline(0.028f, SH_DARK);
  ell(0, -0.09f, 0.12f, 0.19f, 0.15f, 0.44f, SH_PALE, 8, 3);
  ell(-0.17f, 0.05f, 0.42f, 0.045f, 0.05f, 0.045f, 0xFFFFFF, 6, 3);
  ell(0.17f, 0.05f, 0.42f, 0.045f, 0.05f, 0.045f, 0xFFFFFF, 6, 3);
  ball(-0.2f, 0.05f, 0.445f, 0.028f, SH_DARK, 5, 3);
  ball(0.2f, 0.05f, 0.445f, 0.028f, SH_DARK, 5, 3);
  for (int s = -1; s <= 1; s += 2)
    for (int k = 0; k < 2; ++k) tube(v3(0.225f * (float)s, 0.08f, 0.2f - 0.07f * (float)k), v3(0.225f * (float)s, -0.06f, 0.2f - 0.07f * (float)k), 0.012f, SH_DARK, 3);
  skip_outline();
  end(&NE.sh_body);
  begin();
  cone(v3(0, 0, 0.06f), v3(0, 0, -1), 0.13f, 0.44f, SH_BLUE, 7);
  cone(v3(0, 0.02f, -0.28f), v3(0, 1.0f, -0.6f), 0.085f, 0.36f, SH_BLUE2, 4);
  cone(v3(0, -0.02f, -0.28f), v3(0, -1.0f, -0.7f), 0.07f, 0.24f, SH_BLUE2, 4);
  outline(0.024f, SH_DARK);
  end(&NE.sh_tail);
  begin();
  cone(v3(0, 0, 0), v3(-1.0f, -0.15f, -0.5f), 0.1f, 0.4f, SH_BLUE2, 4);
  outline(0.022f, SH_DARK);
  end(&NE.sh_fin);
  begin();
  ell(0, -0.035f, 0.17f, 0.13f, 0.05f, 0.2f, SH_PALE, 8, 3);
  outline(0.02f, SH_DARK);
  ell(0, 0.005f, 0.16f, 0.1f, 0.02f, 0.16f, SH_RED, 7, 2);
  for (int k = 0; k < 5; ++k) {
    const float a = -0.9f + 0.45f * (float)k;
    cone(v3(0.105f * d_sin(a), 0.0f, 0.16f + 0.17f * d_cos(a)), v3(0, 1, 0), 0.022f, 0.055f, 0xFFFFFF, 3);
  }
  skip_outline();
  end(&NE.sh_jaw);
}

void build_shark_elite(void) {
  begin();                                                                         // the hammer across its head, an eye at each end
  ell(0, 0.05f, 0.62f, 0.52f, 0.09f, 0.14f, SH_BLUE, 10, 4);
  outline(0.026f, SH_DARK);
  for (int s = -1; s <= 1; s += 2) {
    ball(0.49f * (float)s, 0.06f, 0.66f, 0.07f, 0xFFFFFF, 6, 4);
    ball(0.52f * (float)s, 0.06f, 0.7f, 0.04f, SH_DARK, 5, 3);
  }
  tube(v3(-0.2f, 0.15f, 0.62f), v3(-0.06f, 0.14f, 0.74f), 0.014f, SH_RED, 3);         // the scar
  tube(v3(-0.17f, 0.13f, 0.7f), v3(-0.09f, 0.15f, 0.64f), 0.012f, SH_RED, 3);
  skip_outline();
  end(&NE.sh_hammer);
}

void build_lantern(void) {
  begin();
  ball(0, 0, 0, 0.32f, LA_BODY, 9, 6);
  cone(v3(0, 0, -0.24f), v3(0, 0.1f, -1.0f), 0.17f, 0.34f, LA_BODY, 6);
  cone(v3(0, 0.06f, -0.46f), v3(0, 0.8f, -0.7f), 0.08f, 0.24f, LA_FIN, 4);
  cone(v3(0, -0.02f, -0.46f), v3(0, -0.8f, -0.7f), 0.08f, 0.22f, LA_FIN, 4);
  outline(0.028f, LA_DARK);
  ell(0, -0.02f, 0.2f, 0.25f, 0.13f, 0.14f, LA_DARK, 9, 4);                         // the mouth, wide open
  for (int k = 0; k < 6; ++k) cone(v3(-0.19f + 0.076f * (float)k, 0.085f, 0.29f - 0.012f * (float)((k - 2) * (k - 3))), v3(0, -1, 0.1f), 0.028f, 0.12f, LA_TOOTH, 3);
  ell(0.13f, 0.17f, 0.22f, 0.075f, 0.08f, 0.05f, 0xFFFFFF, 7, 4);
  ell(-0.13f, 0.17f, 0.22f, 0.06f, 0.065f, 0.05f, 0xFFFFFF, 7, 4);
  ball(0.135f, 0.17f, 0.265f, 0.03f, LA_DARK, 5, 3);
  ball(-0.125f, 0.17f, 0.262f, 0.026f, LA_DARK, 5, 3);
  for (int k = 0; k < 4; ++k) ball(-0.2f + 0.13f * (float)k, 0.24f - 0.05f * (float)(k & 1), -0.1f - 0.05f * (float)(k & 1), 0.035f, LA_BODY2, 4, 3);
  skip_outline();
  end(&NE.la_body);
  begin();                                                                         // the lower jaw (pivot at the back of the mouth)
  ell(0, -0.07f, 0.16f, 0.26f, 0.09f, 0.2f, LA_BODY2, 9, 3);
  outline(0.024f, LA_DARK);
  for (int k = 0; k < 5; ++k) cone(v3(-0.17f + 0.085f * (float)k, -0.02f, 0.31f - 0.01f * (float)((k - 2) * (k - 2))), v3(0, 1, 0.1f), 0.026f, 0.13f, LA_TOOTH, 3);
  skip_outline();
  end(&NE.la_jaw);
  begin();
  cone(v3(0, 0, 0), v3(-1.0f, 0.1f, -0.4f), 0.1f, 0.3f, LA_FIN, 4);
  outline(0.02f, LA_DARK);
  end(&NE.la_fin);
  begin();
  tube(v3(0, 0, 0), v3(0, 0.26f, 0.12f), 0.022f, LA_BODY2, 4);
  tube(v3(0, 0.26f, 0.12f), v3(0, 0.3f, 0.36f), 0.018f, LA_BODY2, 4);
  outline(0.012f, LA_DARK);
  end(&NE.la_rod);
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, LA_LAMP, 8, 5);
  ball(-0.25f, 0.35f, 0.5f, 0.35f, 0xFFFFFF, 5, 3);
  unlit(false);
  end(&NE.la_lamp);
}

void build_lantern_elite(void) {
  begin();
  for (int s = -1; s <= 1; s += 2) {
    tube(v3(0.14f * (float)s, 0.2f, 0.02f), v3(0.34f * (float)s, 0.42f, 0.1f), 0.02f, LA_BODY2, 4);
    tube(v3(0.34f * (float)s, 0.42f, 0.1f), v3(0.42f * (float)s, 0.4f, 0.3f), 0.016f, LA_BODY2, 4);
  }
  outline(0.012f, LA_DARK);
  unlit(true);
  for (int s = -1; s <= 1; s += 2) ball(0.42f * (float)s, 0.36f, 0.33f, 0.065f, LA_LAMP, 6, 4);
  unlit(false);
  skip_outline();
  end(&NE.la_more);
}

void build_piranha(void) {
  begin();
  ell(0, 0, 0, 0.1f, 0.15f, 0.2f, PI_RED, 7, 5);
  cone(v3(0, 0.1f, -0.02f), v3(0, 1.0f, -0.5f), 0.07f, 0.15f, PI_FIN, 4);
  outline(0.02f, PI_DARK);
  ell(0, -0.055f, 0.03f, 0.085f, 0.09f, 0.16f, PI_BELLY, 6, 3);
  ell(-0.08f, 0.04f, 0.11f, 0.025f, 0.035f, 0.03f, 0xFFFFFF, 5, 3);
  ell(0.08f, 0.04f, 0.11f, 0.025f, 0.035f, 0.03f, 0xFFFFFF, 5, 3);
  ball(-0.098f, 0.035f, 0.12f, 0.016f, PI_DARK, 4, 2);
  ball(0.098f, 0.035f, 0.12f, 0.016f, PI_DARK, 4, 2);
  for (int k = 0; k < 3; ++k) cone(v3(-0.04f + 0.04f * (float)k, -0.05f, 0.18f), v3(0, 1.0f, 0.2f), 0.014f, 0.06f, 0xFFFFFF, 3);
  skip_outline();
  end(&NE.pi_body);
  begin();
  cone(v3(0, 0, 0.1f), v3(0, 0, -1), 0.05f, 0.18f, PI_RED, 5);
  cone(v3(0, 0, -0.04f), v3(0, 0.75f, -0.8f), 0.045f, 0.15f, PI_FIN, 3);
  cone(v3(0, 0, -0.04f), v3(0, -0.75f, -0.8f), 0.045f, 0.15f, PI_FIN, 3);
  outline(0.016f, PI_DARK);
  end(&NE.pi_tail);
}

void build_crab(void) {
  begin();
  ell(0, 0.5f, 0, 0.56f, 0.28f, 0.42f, CR_RED, 10, 4);
  tube(v3(-0.15f, 0.62f, 0.3f), v3(-0.18f, 0.9f, 0.36f), 0.035f, CR_RED2, 5);         // the eyes on their stalks
  tube(v3(0.15f, 0.62f, 0.3f), v3(0.18f, 0.9f, 0.36f), 0.035f, CR_RED2, 5);
  outline(0.034f, CR_DARK);
  ell(0, 0.36f, 0.06f, 0.46f, 0.16f, 0.36f, CR_IVORY, 8, 3);
  ball(-0.18f, 0.94f, 0.37f, 0.085f, 0xFFFFFF, 6, 3);
  ball(0.18f, 0.94f, 0.37f, 0.085f, 0xFFFFFF, 6, 3);
  ball(-0.17f, 0.94f, 0.43f, 0.042f, CR_DARK, 5, 3);
  ball(0.17f, 0.94f, 0.43f, 0.042f, CR_DARK, 5, 3);
  tube(v3(-0.12f, 0.45f, 0.415f), v3(0.12f, 0.45f, 0.415f), 0.02f, CR_DARK, 4);       // the mouth
  for (int k = 0; k < 5; ++k) {                                                    // bumps on the shell
    const float a = -1.2f + 0.6f * (float)k;
    ball(0.34f * d_sin(a), 0.72f - 0.03f * fabsf(a), -0.08f - 0.1f * d_cos(a), 0.06f, CR_RED2, 4, 3);
  }
  skip_outline();
  end(&NE.cr_body);
  begin();                                                                         // a leg: out and up, then down to a point
  tube(v3(0, 0, 0), v3(-0.3f, 0.12f, 0), 0.05f, CR_RED2, 4);
  cone(v3(-0.29f, 0.13f, 0), v3(-0.35f, -1.0f, 0), 0.05f, 0.5f, CR_RED, 4);
  outline(0.022f, CR_DARK);
  end(&NE.cr_leg);
  begin();                                                                         // the big claw: arm, then the hand forwards
  tube(v3(0, 0, 0), v3(0.12f, 0.02f, 0.28f), 0.08f, CR_RED2, 6);
  ell(0.12f, 0.04f, 0.56f, 0.21f, 0.23f, 0.31f, CR_IVORY, 8, 4);
  cone(v3(0.2f, 0.02f, 0.76f), v3(-0.35f, 0.0f, 1.0f), 0.12f, 0.36f, CR_IVORY, 6);
  outline(0.032f, CR_DARK);
  ell(0.12f, 0.12f, 0.5f, 0.17f, 0.17f, 0.24f, CR_RED, 8, 3);
  skip_outline();
  end(&NE.cr_big);
  begin();                                                                         // its thumb (pivot inside the hand)
  cone(v3(0, 0, 0), v3(0.3f, 0.0f, 1.0f), 0.1f, 0.34f, CR_IVORY, 6);
  outline(0.028f, CR_DARK);
  end(&NE.cr_thumb);
  begin();
  tube(v3(0, 0, 0), v3(-0.06f, 0.0f, 0.2f), 0.055f, CR_RED2, 5);
  ell(-0.05f, 0.0f, 0.34f, 0.1f, 0.1f, 0.16f, CR_RED, 7, 4);
  cone(v3(-0.09f, 0, 0.44f), v3(0.25f, 0, 1.0f), 0.05f, 0.18f, CR_IVORY, 4);
  cone(v3(0.0f, 0, 0.44f), v3(-0.2f, 0, 1.0f), 0.045f, 0.16f, CR_IVORY, 4);
  outline(0.022f, CR_DARK);
  end(&NE.cr_small);
}

void build_crab_elite(void) {
  begin();                                                                         // the golden armour: plates over the shell, spikes
  ell(0, 0.56f, -0.03f, 0.6f, 0.28f, 0.42f, CR_GOLD, 11, 4);
  for (int k = 0; k < 5; ++k) {
    const float a = -1.3f + 0.65f * (float)k;
    cone(v3(0.42f * d_sin(a), 0.72f, -0.1f - 0.16f * d_cos(a)), v3(d_sin(a), 1.2f, -0.6f * d_cos(a)), 0.08f, 0.24f, 0xFFF0B4, 5);
  }
  outline(0.03f, 0x5A3208);
  torus(xf_translate(v3(0, 0.55f, -0.02f)), 0.56f, 0.03f, 12, 3, 0xD8902A);
  skip_outline();
  end(&NE.cr_gold);
}

// A stretch of a tentacle, along +Y from 0 to 1 (radius 1: scaled by the pose), a sucker on its inner side (+Z).
void build_tentacle(void) {
  begin();
  cyl(v3(0, -0.06f, 0), v3(0, 1, 0), 1.0f, 0.93f, 1.12f, TE_SKIN, 7);
  outline(0.16f, TE_DARK);
  ell(0, 0.5f, 0.84f, 0.38f, 0.2f, 0.3f, TE_SUCK, 5, 3);
  ell(0, 0.5f, -0.5f, 0.72f, 0.5f, 0.6f, TE_SKIN2, 6, 3);
  skip_outline();
  end(&NE.te_seg);
  begin();
  ell(0, 0.35f, 0, 0.95f, 0.75f, 0.95f, TE_SKIN2, 7, 4);
  outline(0.16f, TE_DARK);
  ell(0, 0.4f, 0.6f, 0.4f, 0.3f, 0.45f, TE_SUCK, 6, 3);
  skip_outline();
  end(&NE.te_tip);
}

void build_lume(void) {
  begin();
  unlit(true);
  ball(0, 0, 0, 1.0f, 0xFFF07A, 8, 5);
  ball(0, 0, 0, 1.0f, 0xFFFFFF, 4, 2);
  unlit(false);
  end(&NE.lume);
}
void build_ink(void) {
  begin();
  ball(0, 0, 0, 1.0f, 0x2A2044, 7, 5);
  ell(-0.3f, 0.4f, 0.5f, 0.3f, 0.24f, 0.24f, 0x5E4A90, 5, 3);
  end(&NE.ink);
}

// --- poses -------------------------------------------------------------------------------------------------------------------------

// Shark: it swims low over the sand, its body bending from side to side; it sinks into it before the leap (only the fin and the eyes out),
// flies in an arc with its mouth wide open, then lies on its side and flaps. The hammerhead out of breath the same, longer.
void draw_shark(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace nettuno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 4.0f, 0.0f, 1.0f), sw = d_sin(tk * (0.16f + 0.14f * run) + (float)k * 1.7f);
  float y = 0.36f * es, pitch = 0.0f, roll = 0.08f * sw, jaw = 0.12f, bend = 0.4f * sw;
  bool stars = false;
  switch (m.state) {
    case SH_DIVE: {
      const float u = smooth01(progress(m) * 1.8f);
      y -= 0.34f * es * u;
      pitch = 0.1f * u;
      bend = 0.7f * d_sin(tk * 0.9f) * u;
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case SH_LEAP: {
      const float u = 1.0f - (float)m.state_t / (float)BITE_FLY;
      y += m.fly * 0.8f;
      pitch = -0.95f + 1.95f * u;
      jaw = u < 0.85f ? 0.85f : 0.1f;
      bend = 0.5f * d_sin(tk * 0.7f);
      break;
    }
    case SH_BEACHED: {
      const float u = progress(m);
      roll = 1.1f * (u < 0.8f ? 1.0f : (1.0f - u) / 0.2f);
      y -= 0.08f * es;
      bend = 0.8f * d_sin(tk * 0.5f) * (1.0f - u);
      jaw = 0.35f + 0.2f * d_sin(tk * 0.35f);
      stars = m.elite && u < 0.92f;
      break;
    }
    default:
      break;
  }
  y += m.pos.y - 1.0f * rise * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))), sxz, sy, sxz);
  push(&NE.sh_body, xf_mul(root, xf_rot_y(-bend * 0.25f)), flash);
  if (m.elite) {
    push(&NE.sh_hammer, xf_mul(root, xf_rot_y(-bend * 0.25f)), flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 0.2f, 0.3f)), xf_scale(0.55f, 0.55f, 0.55f))), flash);
  }
  push(&NE.sh_jaw, xf_mul(root, xf_mul(xf_translate(v3(0, -0.07f, 0.34f)), xf_rot_x(jaw))), flash);
  push(&NE.sh_tail, xf_mul(root, xf_mul(xf_translate(v3(0, 0.02f, -0.4f)), xf_rot_y(bend))), flash);
  push(&NE.sh_fin, xf_mul(root, xf_mul(xf_translate(v3(-0.19f, -0.06f, 0.12f)), xf_rot_z(0.25f + 0.15f * sw))), flash);
  push(&NE.sh_fin, xf_mul(root, xf_mul(xf_translate(v3(0.19f, -0.06f, 0.12f)), xf_mul(xf_rot_z(-0.25f + 0.15f * sw), xf_rot_y(D_PI - 0.92f)))), flash);
  if (stars) push(&M.stars, at(m.pos.x, m.pos.y + 1.1f * es, m.pos.z, tk * 0.2f));
  ground_shadow(g, m, es);
}

// Lantern fish: it hangs in mid water, its fins beating, the lamp swaying in front of its face; the lamp swells before it throws; lamp out,
// it darts away as a dark shape.
void draw_lantern(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace nettuno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float y = (m.rise > 0 ? m.fly * (1.0f - rise) : m.fly) + 0.1f * es;
  float lamp = 0.11f + 0.01f * d_sin(tk * 0.2f + (float)k), rod = 0.12f * d_sin(tk * 0.07f + (float)k * 2.0f), jaw = 0.12f + 0.05f * d_sin(tk * 0.09f), beat = 0.5f * d_sin(tk * 0.24f + (float)k), pitch = 0.0f;
  bool lit = true;
  if (m.state == LA_THROW) {
    const float u = progress(m);
    lamp = 0.11f + 0.08f * u;
    rod = -0.5f * u;
    jaw = 0.5f;
    flash = wind_flash(flash, m.state_t, 80);
  } else if (m.state == LA_DARK) {
    lit = false;
    pitch = 0.3f;
    beat = 0.9f * d_sin(tk * 0.8f);
    flash = 0;
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch)), sxz * 1.1f, sy * 1.1f, sxz * 1.1f);
  push(&NE.la_body, root, flash);
  push(&NE.la_jaw, xf_mul(root, xf_mul(xf_translate(v3(0, -0.08f, 0.08f)), xf_rot_x(jaw))), flash);
  push(&NE.la_fin, xf_mul(root, xf_mul(xf_translate(v3(-0.28f, -0.04f, 0.0f)), xf_rot_z(beat * 0.6f))), flash);
  push(&NE.la_fin, xf_mul(root, xf_mul(xf_translate(v3(0.28f, -0.04f, 0.0f)), xf_mul(xf_rot_z(-beat * 0.6f), xf_rot_y(D_PI - 0.8f)))), flash);
  const Xform rx = xf_mul(root, xf_mul(xf_translate(v3(0, LA_ROD_Y, LA_ROD_Z)), xf_rot_x(rod)));
  push(&NE.la_rod, rx, flash);
  if (m.elite) {
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 0.3f, -0.08f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
    if (lit) push(&NE.la_more, root, flash);
  }
  if (lit) {
    const Xform lx = xf_mul(rx, xf_translate(v3(0, 0.27f, 0.4f)));
    push(&NE.la_lamp, scaled(lx, lamp, lamp, lamp));
  }
  swimmer_shadow(g, m, es);
}

// Piranha: a quick tail; lined up before the dash, all their heads low.
void draw_piranha(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace nettuno;
  const float tk = (float)g.tick, y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  float tail = 0.6f * d_sin(tk * 0.55f + (float)k * 2.1f), pitch = 0.0f;
  if (m.state == PI_AIM) {
    tail = 0.9f * d_sin(tk * 1.3f + (float)k);
    pitch = 0.15f;
    flash = wind_flash(flash, m.state_t, 130);
  } else if (m.state == PI_DASH) {
    tail = 1.0f * d_sin(tk * 1.5f + (float)k);
  }
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch)), sxz * 1.2f, sy * 1.2f, sxz * 1.2f);
  push(&NE.pi_body, root, flash);
  push(&NE.pi_tail, xf_mul(root, xf_mul(xf_translate(v3(0, 0, -0.18f)), xf_rot_y(tail))), flash);
  swimmer_shadow(g, m, 1.0f);
}

// Crab: six legs that go sideways, the big claw held in front as a shield, opening and closing; it goes up over its shell before it comes
// down, then it stays planted in the sand; running it holds it back.
void draw_crab(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace nettuno;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 1.6f, 0.0f, 1.0f), ph = m.phase * 2.6f;
  float claw = 0.1f + 0.05f * d_sin(tk * 0.08f + (float)k), thumb = 0.25f + 0.15f * d_sin(tk * 0.12f), side = 0.0f, low = 0.0f, tilt = 0.0f, lift = 0.0f;
  bool stuck = false;
  switch (m.state) {
    case CR_SLAM: {
      const float u = progress(m), up = smooth01(u * 1.6f), dn = smooth01((u - 0.92f) / 0.08f);
      claw = -1.7f * up + 2.3f * dn;
      lift = 0.35f * up * (1.0f - dn);
      thumb = 0.8f * up;
      tilt = -0.2f * up + 0.3f * dn;
      if (m.elite && m.el_act == EM_CLAWS) side = m.el_swarm == 0 ? 0.5f : (m.el_swarm == 1 ? -0.5f : 0.0f);
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case CR_STUCK: {
      const float u = progress(m);
      claw = 0.62f + 0.06f * d_sin(tk * 0.9f) * (u > 0.4f ? 1.0f : 0.2f);
      tilt = 0.1f + 0.05f * d_sin(tk * 0.45f);
      stuck = true;
      break;
    }
    case CR_AIM:
      low = 0.1f * smooth01(progress(m) * 2.0f);
      claw = -0.5f;
      side = -0.6f;
      flash = wind_flash(flash, m.state_t, 100);
      break;
    case CR_RUN:
      low = 0.08f;
      claw = -0.6f;
      side = -0.6f;
      break;
    default:
      break;
  }
  const float y = m.pos.y - 1.3f * rise * es - low * es + 0.03f * fabsf(d_sin(ph)) * run * es;
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(tilt)), sxz, sy, sxz);
  push(&NE.cr_body, root, flash);
  if (m.elite) {
    if (shelled(m)) push(&NE.cr_gold, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, shelled(m) ? 0.82f : 0.76f, 0.02f)), xf_scale(0.8f, 0.8f, 0.8f))), flash);
  }
  for (int s = -1; s <= 1; s += 2)
    for (int q = 0; q < 3; ++q) {
      const float st = d_sin(ph + 2.1f * (float)q + (s > 0 ? 1.0f : 0.0f)) * run;
      const Xform lx = xf_mul(root, xf_mul(xf_translate(v3(0.44f * (float)s, 0.42f, 0.18f - 0.22f * (float)q)), xf_mul(xf_rot_y((s > 0 ? D_PI : 0.0f) + (0.35f - 0.35f * (float)q) * (float)-s), xf_rot_z(0.25f * st))));
      push(&NE.cr_leg, lx, flash);
    }
  const Xform cx = xf_mul(root, xf_mul(xf_translate(v3(CR_CLAW_X - 0.1f, CR_CLAW_Y + lift, CR_CLAW_Z)), xf_mul(xf_rot_y(-0.35f + side), xf_rot_x(claw))));
  push(&NE.cr_big, cx, flash);
  push(&NE.cr_thumb, xf_mul(cx, xf_mul(xf_translate(v3(-0.02f, 0.02f, 0.72f)), xf_rot_y(-thumb))), flash);
  push(&NE.cr_small, xf_mul(root, xf_mul(xf_translate(v3(-CR_CLAW_X + 0.06f, CR_CLAW_Y - 0.06f, CR_CLAW_Z)), xf_mul(xf_rot_y(0.3f), xf_rot_x(0.1f + 0.1f * d_sin(tk * 0.1f))))), flash);
  if (stuck) push(&M.stars, at(m.pos.x, m.pos.y + 1.35f * es, m.pos.z, tk * 0.2f));
  ground_shadow(g, m, es);
}

// Tentacle: a curve from its foot in the sand to its tip through a bend, in stretches that narrow. It sways; it leans back before the lash
// and falls along its lane; for the sweep it bends low and goes round; for the grip its tip hangs over the circle; holding, it is wound
// round the hero up there.
void draw_tentacle(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace nettuno;
  const float tk = (float)g.tick, u = progress(m), up = 1.0f - rise;
  const Vec3 base = v3(m.pos.x, m.pos.y - 0.2f, m.pos.z), f = dir_yaw(m.yaw), s = v3(f.z, 0.0f, -f.x);
  const float w1 = d_sin(tk * 0.045f + (float)k * 1.3f), w2 = d_sin(tk * 0.062f + (float)k * 2.1f);
  Vec3 mid = base + v3(0, 1.7f * up, 0) + s * (0.35f * w1) - f * 0.25f, tip = base + v3(0, 2.7f * up, 0) + s * (0.55f * w2) + f * (0.45f + 0.2f * w1);
  auto toward = [](Vec3 a, Vec3 b, float q) { return a + (b - a) * q; };
  switch (m.state) {
    case TE_LASH: {
      const float lean = smooth01(u * 1.6f), dn = smooth01((u - 0.9f) / 0.1f);
      const Vec3 bm = base + v3(0, 2.0f, 0) - f * 0.9f, bt = base + v3(0, 3.0f, 0) - f * 1.5f;
      mid = toward(toward(mid, bm, lean), base + f * (m.el_len * 0.45f) + v3(0, 0.7f, 0), dn);
      tip = toward(toward(tip, bt, lean), base + f * m.el_len + v3(0, 0.35f, 0), dn);
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case TE_SWEEP: {
      const float lean = smooth01(u * 1.6f), dn = smooth01((u - 0.85f) / 0.15f);
      const float a = m.el_yaw + (0.8f - 1.6f * dn);
      const Vec3 d = dir_yaw(lean > 0.0f ? a : m.yaw);
      mid = toward(mid, base + d * 2.0f + v3(0, 0.75f, 0), lean);
      tip = toward(tip, base + d * (SWEEP_R - 0.6f) + v3(0, 0.45f, 0), lean);
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case TE_GRAB: {
      const float lean = smooth01(u * 1.8f), dn = smooth01((u - 0.9f) / 0.1f);
      const Vec3 c = m.chain[0];
      mid = toward(mid, toward(base, c, 0.45f) + v3(0, 3.0f, 0), lean);
      tip = toward(tip, c + v3(0, 2.2f - 1.8f * dn, 0), lean);
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case TE_HOLD: {
      const int j = (int)m.el_len;
      if (j >= 0 && j < MAX_PLAYERS) {
        const Vec3 h = g.pl[j].pos + v3(0.06f * w1, HELD_UP + 0.55f + 0.1f * w2, 0);
        mid = toward(base, h, 0.5f) + v3(0, 1.3f, 0);
        tip = h;
      }
      break;
    }
    case TE_REST: {
      const float q = smooth01(u);
      mid = toward(base + f * 1.6f + v3(0, 0.6f, 0), mid, q);
      tip = toward(base + f * 3.0f + v3(0, 0.4f, 0), tip, q);
      break;
    }
    default:
      break;
  }
  const int N = 8;
  Vec3 a = base;
  const float fat = (sxz * 0.5f + 0.5f) * 0.34f;
  (void)sy;
  for (int q = 1; q <= N; ++q) {
    const float t = (float)q / (float)N, r = fat * (1.0f - 0.72f * ((float)q - 0.5f) / (float)N);
    const Vec3 b = (base * (1.0f - t) + mid * t) * (1.0f - t) + (mid * (1.0f - t) + tip * t) * t;
    Vec3 y = b - a;
    const float l = fmaxf(length(y), 0.02f);
    y = y * (1.0f / l);
    Vec3 x = v3(y.y * f.z - y.z * f.y, y.z * f.x - y.x * f.z, y.x * f.y - y.y * f.x);      // (across: never along the stretch)
    const float xl = length(x);
    x = xl > 0.05f ? x * (1.0f / xl) : s;
    const Vec3 z = v3(x.y * y.z - x.z * y.y, x.z * y.x - x.x * y.z, x.x * y.y - x.y * y.x);
    Xform xf = xf_axes(x * r, y * l, z * r);
    xf.p = a;
    push(&NE.te_seg, xf, flash);
    if (q == N) {
      Xform tp = xf_axes(x * r, y * r, z * r);
      tp.p = b;
      push(&NE.te_tip, tp, flash);
    }
    a = b;
  }
  ground_shadow(g, m, 1.2f);
}

// The light: it glows, and beats faster and faster while it lies on its circle.
void draw_lume(const Game& g, const Shot& s) {
  const float t = (float)s.target, b = s.target > 0 ? 0.5f + 0.5f * d_sin(t * (0.2f + 0.012f * t)) : 0.5f, r = 0.15f + 0.06f * b;
  push(&NE.lume, scaled(at(s.pos, (float)g.tick * 0.05f), r, r, r));
  push(&M.glow[PC_GOLD], scaled(at(s.pos, 0.0f), 3.0f + 2.5f * b, 3.0f + 2.5f * b, 3.0f + 2.5f * b));
}
void draw_ink(const Game& g, const Shot& s) {
  (void)g;
  push(&NE.ink, scaled(at(s.pos, (float)s.life * 0.1f), 0.24f, 0.3f, 0.24f));
}

}  // namespace look

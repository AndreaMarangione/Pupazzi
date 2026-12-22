// Saturno (Saturn, 0.12): the look of the Guardian of the Rings, the boss of La Divisione di Cassini, and of the blocks of its ring
// (also the one it throws, SK_BLOCK). Its rows are in worlds/looks.cpp, its actions (GA_*) and the times it shares with the rules
// in game/sim/worlds/saturno.h, its rules in game/sim/worlds/saturno_guardiano.cpp.
//
// A giant of ice and gold that sits in the dark, seen from the waist up over the void: a broad chest of blue ice with the core of
// gold in it, shoulders like two blocks, two long arms, a head with a crown of thin golden rings, two calm eyes. Round it its ring:
// eight blocks of pale ice on a band of dust of gold, turning (Boss::phase). It turns to the hero it is after; it draws an arm back
// and throws; it raises both arms and strikes the void (the waves); it lifts them open while the blocks rain or when it calls those
// of the arena; its ring broken it slumps, its core uncovered and burning, the little stars over its head; beaten it bows its head
// and sinks into the dark, its blocks after it.
#include "game/view/draw_int.h"
#include "game/sim/worlds/saturno.h"

namespace look {

using namespace saturno;

namespace {

struct GuardianoMeshes {
  Mesh chest;        // the trunk (origin on the ground: it comes up from the dark below)
  Mesh core, core_on;// the core of gold in its chest: covered, uncovered (unlit)
  Mesh head;         // pivot at the neck
  Mesh halo;         // the thin rings of its crown (round the head: they turn)
  Mesh arm, fore;    // upper arm (pivot at the shoulder), forearm with its hand (pivot at the elbow), hanging along -Y
  Mesh block;        // a block of the ring (its middle at the origin)
  Mesh dust;         // the band of dust the blocks run on (radius 1, flat)
};
GuardianoMeshes GU;

const uint32_t ICE = 0x6FA6D2, ICE2 = 0xA6D4EE, DEEP = 0x3E6A96, GOLD = 0xFFC93C, GOLD2 = 0xC8902A, EDGE = 0x142234;
const float SH_X = 1.25f, SH_Y = 2.45f, NECK_Y = 2.95f, ARM_L = 0.95f;

}  // namespace

void build_guardian(void) {
  begin();
  box_rot(v3(0, 2.05f, 0), v3(1.0f, 0.72f, 0.62f), xf_identity(), ICE, 0.2f);
  box_rot(v3(0, 1.1f, 0), v3(0.7f, 0.5f, 0.5f), xf_identity(), DEEP, 0.0f);
  box_rot(v3(0, 0.3f, 0), v3(0.5f, 0.5f, 0.38f), xf_identity(), DEEP, 0.0f);
  cone(v3(0, 0.0f, 0), v3(0, -1.0f, 0), 0.5f, 1.4f, DEEP, 7);
  for (int s = -1; s <= 1; s += 2) box_rot(v3(1.12f * (float)s, 2.62f, 0.0f), v3(0.46f, 0.36f, 0.46f), xf_mul(xf_rot_z(-0.22f * (float)s), xf_rot_y(0.2f)), ICE2, 0.1f);
  outline(0.06f, EDGE);
  for (int s = -1; s <= 1; s += 2) {                                               // the collar and the bands of gold
    tube(v3(0.1f * (float)s, 1.45f, 0.63f), v3(0.62f * (float)s, 2.6f, 0.6f), 0.05f, GOLD, 5);
    tube(v3(0.62f * (float)s, 2.6f, 0.6f), v3(0.95f * (float)s, 2.7f, 0.3f), 0.05f, GOLD, 5);
  }
  torus(xf_mul(xf_translate(v3(0, 1.5f, 0)), xf_scale(1.0f, 1.0f, 0.78f)), 0.72f, 0.09f, 10, 3, GOLD2);
  skip_outline();
  end(&GU.chest);
  begin();
  ell(0, 2.02f, 0.62f, 0.26f, 0.3f, 0.09f, GOLD2, 8, 4);
  outline(0.03f, EDGE);
  end(&GU.core);
  begin();
  unlit(true);
  ell(0, 2.02f, 0.64f, 0.34f, 0.4f, 0.12f, 0xFF9A2E, 9, 4);
  ell(0, 2.02f, 0.72f, 0.2f, 0.24f, 0.08f, 0xFFF0A0, 8, 4);
  unlit(false);
  end(&GU.core_on);
  begin();
  box_rot(v3(0, 0.32f, 0.04f), v3(0.4f, 0.38f, 0.36f), xf_identity(), ICE2, 0.13f);
  box_rot(v3(0, 0.02f, 0.12f), v3(0.26f, 0.14f, 0.26f), xf_identity(), ICE, 0.0f);   // the chin
  bbox(-0.42f, 0.42f, 0.22f, 0.42f, 0.56f, 0.46f, 0.0f, GOLD);                     // the golden brow
  outline(0.05f, EDGE);
  for (int s = -1; s <= 1; s += 2) {
    ell(0.17f * (float)s, 0.31f, 0.41f, 0.1f, 0.075f, 0.03f, 0x17324A, 7, 3);
    ell(0.17f * (float)s, 0.31f, 0.435f, 0.06f, 0.05f, 0.025f, 0x9CF0FF, 6, 3);
  }
  skip_outline();
  end(&GU.head);
  begin();
  torus(xf_mul(xf_translate(v3(0, 0.72f, 0)), xf_rot_x(0.18f)), 0.58f, 0.05f, 14, 3, GOLD);
  torus(xf_mul(xf_translate(v3(0, 0.86f, 0)), xf_rot_x(-0.12f)), 0.42f, 0.04f, 12, 3, GOLD2);
  end(&GU.halo);
  begin();
  tube(v3(0, 0.05f, 0), v3(0, -ARM_L, 0), 0.26f, ICE, 7);
  outline(0.05f, EDGE);
  torus(xf_translate(v3(0, -0.5f, 0)), 0.28f, 0.055f, 9, 3, GOLD2);
  end(&GU.arm);
  begin();
  tube(v3(0, 0.06f, 0), v3(0, -0.72f, 0.02f), 0.23f, ICE2, 7);
  box_rot(v3(0, -0.98f, 0.04f), v3(0.33f, 0.3f, 0.31f), xf_rot_y(0.15f), ICE, 0.1f);
  outline(0.05f, EDGE);
  bbox(-0.24f, -0.94f, 0.35f, 0.24f, -0.88f, 0.38f, 0.0f, GOLD);
  skip_outline();
  end(&GU.fore);
  begin();
  box_rot(v3(0, 0, 0), v3(0.46f, 0.42f, 0.4f), xf_rot_y(0.1f), 0x9CCCE6, 0.12f);
  outline(0.05f, EDGE);
  flat_quad(v3(-0.27f, 0.435f, -0.22f), v3(-0.31f, 0.435f, 0.25f), v3(0.27f, 0.435f, 0.3f), v3(0.33f, 0.435f, -0.18f), 0xE2F6FC);   // its frosty top
  end(&GU.block);
  begin();
  unlit(true);
  for (int k = 0; k < 24; ++k) {
    const float a0 = D_TWO_PI * (float)k / 24.0f, a1 = a0 + D_TWO_PI / 24.0f * (0.35f + 0.5f * (float)((k * 7) % 5) / 4.0f);
    const float r0 = 0.94f + 0.03f * (float)(k % 3), r1 = r0 + 0.035f;
    flat_quad(v3(r0 * d_sin(a0), 0, r0 * d_cos(a0)), v3(r1 * d_sin(a0), 0, r1 * d_cos(a0)), v3(r1 * d_sin(a1), 0, r1 * d_cos(a1)), v3(r0 * d_sin(a1), 0, r0 * d_cos(a1)),
              k & 1 ? 0xE8C878 : 0xB8D8EA);
  }
  unlit(false);
  end(&GU.dust);
}

void draw_guardian(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  float sink = 0.0f, bow = 0.0f, lean = 0.0f, bob = 0.06f * d_sin(tk * 0.035f);
  float al = 0.25f, ar = 0.25f, el = -0.5f, er = -0.5f, ol = 0.12f, orr = 0.12f;      // arms: pitch forward (negative: up), elbow, out to the side
  const float u = b.wind > 0 ? clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f) : 1.0f;
  if (!b.alive) {
    const float k = span((float)b.dead_t, 10.0f, 100.0f);
    sink = 4.2f * k * k;
    bow = 0.6f * span((float)b.dead_t, 0.0f, 40.0f);
    al = ar = 0.1f;
    el = er = -0.1f;
  } else {
    switch (b.act) {
      case GA_THROW:
        if (b.act_t < b.wind) {                                                       // the right arm drawn back, then the throw
          ar = 0.25f + 1.0f * smooth01(u * 1.4f);
          er = -1.3f * smooth01(u * 1.4f);
          lean = -0.1f * u;
          flash = flash ? flash : (((b.act_t >> 2) & 1) ? 70 : 0);
        } else {
          const float f = span((float)(b.act_t - b.wind), 0.0f, 8.0f);
          ar = lerpf(1.25f, -1.4f, f);
          er = lerpf(-1.3f, -0.1f, f);
          lean = 0.18f * f;
        }
        break;
      case GA_WAVES: {
        const float up = smooth01(u * 1.3f), down = span((float)b.act_t, (float)b.wind - 5.0f, (float)b.wind);
        al = ar = lerpf(0.25f, -2.6f, up * (1.0f - down)) + 0.2f * down;
        el = er = -0.4f * (1.0f - up);
        lean = -0.14f * up * (1.0f - down) + 0.3f * down;
        flash = flash ? flash : (((b.act_t >> 2) & 1) ? 60 : 0);
        break;
      }
      case GA_RAIN:
      case GA_CALL:
        al = ar = -1.2f + 0.12f * d_sin(tk * 0.2f);
        el = er = -0.9f;
        ol = orr = 0.75f;
        lean = -0.08f;
        break;
      case GA_EXPOSED:
        al = ar = 0.5f;
        el = er = -0.15f;
        bow = -0.3f + 0.06f * d_sin(tk * 0.12f);                                      // fallen back: its core towards the sky
        lean = -0.42f;
        bob = -0.2f;
        break;
      case GA_MEND:
        al = ar = lerpf(0.5f, -0.9f, smooth01(u));
        ol = orr = 0.5f * u;
        bow = -0.3f * (1.0f - u);
        lean = -0.42f * (1.0f - u);
        break;
      default:
        break;
    }
  }
  const float s = 1.0f + (b.roar > 0 ? 0.04f * d_sin(tk * 0.9f) : 0.0f), sy = s * (1.0f + clampf(b.sq, -0.08f, 0.08f));
  const Vec3 c = v3(b.pos.x, b.pos.y - 0.7f + bob - sink, b.pos.z);
  const Xform root = xf_mul(at(c, b.face), xf_mul(xf_scale(s, sy, s), about(v3(0, 1.2f, 0), xf_rot_x(lean))));
  push(&GU.chest, root, flash, dim);
  if (b.exposed) {
    const float k = 1.25f + 0.15f * d_sin(tk * 0.3f);                                  // the core beats
    push(&GU.core_on, xf_mul(root, about(v3(0, 2.02f, 0.62f), xf_scale(k, k, 1.0f))));
  } else {
    push(&GU.core, root, flash, dim);
  }
  const Xform head = part(root, 0.0f, NECK_Y - 0.1f, 0.1f, bow);
  push(&GU.head, head, flash, dim);
  push(&GU.halo, xf_mul(head, xf_rot_y(tk * 0.02f)), flash, dim);
  for (int k = 0; k < 2; ++k) {
    const float sx = k ? 1.0f : -1.0f;
    const Xform a = limb(root, sx * SH_X, SH_Y, 0.0f, k ? ar : al, sx * (k ? orr : ol));
    push(&GU.arm, a, flash, dim);
    push(&GU.fore, part(a, 0.0f, -ARM_L, 0.0f, k ? er : el), flash, dim);
  }
  if (b.exposed && b.act == GA_EXPOSED) push(&M.stars, at(b.pos.x, 3.6f, b.pos.z, tk * 0.2f));
  // Its ring: the band of dust, the blocks that are left, each bobbing and turning on itself; coming back they rise from the dark;
  // when it is beaten they go down after it.
  const float drift = b.alive ? 0.0f : span((float)b.dead_t, 20.0f, 140.0f);
  const float come = b.alive && b.act == GA_MEND ? smooth01(u) : 1.0f;
  if (drift < 0.9f && !b.exposed) {
    const float r = b.ring_r * (1.0f - 0.2f * drift);
    push(&GU.dust, xf_mul(at(b.pos.x, 0.5f - 2.0f * drift, b.pos.z, b.phase), xf_scale(r * come, 1.0f, r * come)));
  }
  for (int k = 0; k < b.ring_n; ++k) {
    if (b.ring_hp[k] <= 0.0f) continue;
    const float a = b.phase + D_TWO_PI * (float)k / (float)b.ring_n, r = b.ring_r * (1.0f - 0.2f * drift);
    const float y = 0.62f + 0.08f * d_sin(tk * 0.06f + 1.3f * (float)k) - 2.6f * (1.0f - come) - 4.0f * drift * drift;
    push(&GU.block, xf_mul(at(b.pos.x + d_sin(a) * r, y, b.pos.z + d_cos(a) * r, a + 0.02f * tk), xf_scale(1.15f, 1.15f, 1.15f)), 0, dim);
  }
}

// The block it throws, tumbling along its lane.
void draw_ring_block(const Game& g, const Shot& s) {
  push(&GU.block, xf_mul(at(s.pos.x, s.pos.y + 0.05f, s.pos.z, (float)s.life * 0.2f), xf_mul(xf_rot_x((float)s.life * 0.13f), xf_scale(1.3f, 1.3f, 1.3f))));
}

}  // namespace look

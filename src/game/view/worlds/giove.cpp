// Giove (Jupiter, 0.11): the look of its creatures. The meshes and the poses of the four monsters (storm ram, lightning eel,
// wind jellyfish, cloud whale) and the trims of their three mini-bosses (thunder ram, eel king, storm whale). The rows that point
// here are in worlds/looks.cpp; the helpers in view/draw_int.h; the states shared with the rules in game/sim/worlds/giove.h (what
// each field means for each monster: the head of game/sim/worlds/giove.cpp). The flash of every bolt (SK_BOLT: the eels', the
// lightning that jumps of the eel king) is common (game_draw.cpp: draw_bolt).
//
// Seen from the play camera they must read at a glance on the islands of Jupiter and over its sea of clouds (the cream, ochre and
// rust of the belts, the blue of the pole, the white of the oval), also in the gusts: each has its own colour and its own shape
// from above, with the dark outline of the other planets. The storm ram is a stocky ram of grey storm wool with puffs of it on
// its back, a dark face, two horns of compact white cloud curled round as a real ram's and dark hooves; the lightning eel long
// and dark blue, rings of pale blue light round its body that light up one after the other, from its tail to its head, before
// it shoots, and electric whiskers; the wind jellyfish a pale lilac bell with its violet insides seen through it, two little black
// eyes, its tentacles swaying and trailing behind it in the wind; the cloud whale a huge whale of cloud in the cream, ochre and
// rust stripes of the belts of Jupiter, puffs of cloud on its back, a blowhole that puffs now and then. Every move is shown
// before it lands, as on the other planets: the ram lowers its horns and paws the ground, the eel rears up as its rings light
// up, the whale swells up; all of them flash while they wind up.
//   The mini-bosses: the thunder ram's horns are of dark storm cloud striped with lightning, sparks crackling round them, and in
// its stomp it rears up on its hind legs; the eel king's rings are golden and a ring of sparks crackles round its crown; the
// storm whale is dark as a thundercloud with lightning flickering in its body, and it sinks into the clouds where it floats and
// comes up under a hero. Under the clouds (Monster::under) an eel or the diving storm whale shows only its wake: its dark shape
// just under the rim of the islands (seen past their edge), its light through the clouds, puffs of cloud breaking over it.
#include "game/view/draw_int.h"
#include "game/sim/worlds/giove.h"

namespace look {

namespace {

// Pivots of the parts (body coordinates, front +Z). The ram stands on the ground: its legs hang from its hips (RAM_HIP_*: x to
// the side, z front and back), its head from its neck (RAM_NECK_*). The eel lies on the ground: EEL_N pieces EEL_SEG long, from
// the tail to the neck, their axis EEL_Y over the ground (its head at the end of the last one). The jellyfish and the whale have
// their origin in their middle (Monster::fly): the jellyfish's tentacles hang from a ring of radius JELLY_TENT_R just under its
// bell; the whale's fins from (+-WHALE_FIN_X, WHALE_FIN_Y, WHALE_FIN_Z), its tail from (0, 0, WHALE_TAIL_Z), its blowhole on top
// at (0, WHALE_HOLE_Y, WHALE_HOLE_Z).
const float RAM_HIP_X = 0.17f, RAM_HIP_Y = 0.44f, RAM_HIP_ZF = 0.25f, RAM_HIP_ZB = -0.27f;
const float RAM_NECK_Y = 0.8f, RAM_NECK_Z = 0.38f;
enum { EEL_N = 7 };
const float EEL_SEG = 0.2f, EEL_Y = 0.1f;
const float EEL_TAPER[EEL_N] = { 1.0f, 0.82f, 0.92f, 1.0f, 1.0f, 0.95f, 0.88f };   // (the first is the tail's own mesh)
enum { JELLY_TENTS = 6 };
const float JELLY_TENT_R = 0.19f, JELLY_TENT_Y = -0.03f;
const float WHALE_FIN_X = 0.55f, WHALE_FIN_Y = -0.14f, WHALE_FIN_Z = 0.32f, WHALE_TAIL_Z = -1.15f;
const float WHALE_HOLE_Y = 0.6f, WHALE_HOLE_Z = 0.62f;
// The profile of the whale's body along its length (z from its tail to its nose, radius; squashed in height by 0.82).
const float WHALE_PR[9][2] = { { -1.35f, 0.0f }, { -1.15f, 0.15f }, { -0.8f, 0.36f }, { -0.35f, 0.58f }, { 0.12f, 0.71f },
                               { 0.6f, 0.73f }, { 0.95f, 0.61f }, { 1.2f, 0.37f }, { 1.31f, 0.0f } };
// Under the clouds: the height of the wake over the void, just under the rim of the islands (the camera sees it past their edge;
// the sea of clouds is far below), and over an island (the storm whale passing under it): on the ground.
const float WAKE_Y = -0.3f, WAKE_GROUND_Y = 0.03f;

// Colours.
const uint32_t RAM_WOOL = 0x8C92AA, RAM_WOOL2 = 0xB2B8CC, RAM_FACE = 0x3C4054, RAM_MUZZLE = 0x5A5E74, RAM_LEG = 0x464A5E;
const uint32_t RAM_HOOF = 0x24222C, RAM_PUPIL = 0x1A1622;
const uint32_t HORN_CLOUD[2] = { 0xF4F0E8, 0xD8D2C8 };                       // compact cloud, in two tones (its lumps)
const uint32_t HORN_THUNDER[2] = { 0x3A3462, 0xFFE14D };                      // dark storm cloud striped with lightning
const bool HORN_THUNDER_GLOW[2] = { false, true };
const uint32_t SPARK = 0xFFF2A0, SPARK2 = 0x9AE4FF;
const uint32_t EEL_BODY = 0x3644A8, EEL_BELLY = 0x8A96E6, EEL_FIN = 0x5A6AD8, EEL_STRIPE = 0x8EEAFF, KING_STRIPE = 0xFFD64A;
const uint32_t EEL_PUPIL = 0x101030;
const uint32_t JELLY_BELL = 0xEDC6F2, JELLY_TOP = 0xE0B2EE, JELLY_RIM = 0xFBF0FF, JELLY_UNDER = 0xC59AD8, JELLY_ORGAN = 0x9A46C8;
const uint32_t JELLY_ARM = 0xFF8EC4, JELLY_TENT = 0xDCBCEE, JELLY_EYE = 0x1A1630;
// The whale's bands, from the tip of its tail to its nose (the belts of Jupiter), its fins and puffs; the storm whale's.
const uint32_t WHALE_BANDS[8] = { 0xE8D2A8, 0xE2B474, 0xF4ECDC, 0xC8825A, 0xF4ECDC, 0xE2B474, 0xF4ECDC, 0xF8F2E6 };
const uint32_t STORM_BANDS[8] = { 0x4E5272, 0x3A3C5A, 0x5C6082, 0x34364E, 0x5C6082, 0x3A3C5A, 0x5C6082, 0x666A8C };
const uint32_t WHALE_FINC = 0xE2C69A, WHALE_PUFF = 0xFCF8F0, STORM_FINC = 0x4A4E6C, STORM_PUFF = 0x70748E, WHALE_DARK = 0x3A2A34;
const uint32_t STORM_DARK = 0x16141E, WHALE_PUPIL = 0x1A1520;
const uint32_t UNDER_SHADE = 0x2E3266;                                         // a swimmer's dark shape under the clouds

// Jupiter's monsters' meshes (built by the functions below, freed with the models).
struct GioveMeshes {
  Mesh ram_body, ram_leg, ram_head;          // ram: body (origin on the ground), a leg (pivot at the hip), the head with its
                                             // horns (pivot at the neck)
  Mesh thunder_head, thunder_sparks[2];      // the thunder ram: its head with the horns of thunder, the sparks round them (two
                                             // shapes in turn: neck frame)
  Mesh eel_seg, eel_tail, eel_head;          // eel: a piece of its body (from its joint along +Z), the tail with its fin, the head
                                             // (pivot at the neck)
  Mesh eel_stripe, king_stripe;              // the ring of light round a piece (the eel king's golden)
  Mesh king_sparks[2];                       // the sparks round the eel king's crown (two shapes in turn: head frame)
  Mesh jelly_bell, jelly_tent, jelly_arms;   // jellyfish: the bell with its insides and eyes (origin in its middle), a tentacle
                                             // (pivot at its root, hanging along -Y), the frilly arms under the bell
  Mesh whale_body, whale_fin[2], whale_tail; // whale: the body with eyes, mouth and blowhole (origin in its middle), a fin (left,
                                             // right: pivot at the shoulder), the tail (pivot at its root)
  Mesh whale_mouth;                          // the mouth open (just after the blow)
  Mesh storm_body, storm_fin[2], storm_tail; // the storm whale, dark
  Mesh storm_bolts[2];                       // the lightning in its body (two shapes in turn: body frame)
  Mesh under_shade;                          // the dark shape of a swimmer under the clouds (radius 1: it is scaled)
};
GioveMeshes GI;

// How far a phase has got (Monster::windup, counting down in Monster::state_t: giove.h).
float progress(const Monster& m) { return m.windup > 0 ? clampf(1.0f - (float)m.state_t / (float)m.windup, 0.0f, 1.0f) : 1.0f; }
// Flashing while it winds up, as on the other planets (every four frames, unless the hit flashes it).
uint8_t wind_flash(uint8_t flash, int t, uint8_t k) { return flash ? flash : (((t >> 2) & 1) ? k : 0); }

// A horn of compact cloud that curls round as a ram's does (head frame): a lumpy tube swept along a spiral in the side plane of
// the head, from `base` up and back, down behind the cheek and forward under it, drifting out to the side (side -1: left, +1:
// right), from the thickness r0 at its root to a third of it at its tip. Its pieces in turn the colours of cols (nc of them),
// unlit where glow says so (the thunder ram's lightning).
void curl_horn(Vec3 base, float side, float r0, const uint32_t* cols, const bool* glow, int nc) {
  enum { N = 7, SEG = 5 };
  const float th0 = 0.6f, th1 = 0.6f + 1.7f * D_PI, rho0 = 0.15f, rho1 = 0.07f;
  const Vec3 c = base - v3(0.0f, rho0 * d_sin(th0), rho0 * d_cos(th0));
  Vec3 p[N];
  for (int i = 0; i < N; ++i) {
    const float t = (float)i / (float)(N - 1), th = th0 + (th1 - th0) * t, rho = rho0 + (rho1 - rho0) * t;
    p[i] = c + v3(side * 0.11f * t, rho * d_sin(th), rho * d_cos(th));
  }
  int ring[N];
  for (int i = 0; i < N; ++i) {
    const Vec3 tng = normalize(p[i < N - 1 ? i + 1 : i] - p[i > 0 ? i - 1 : i]);
    const Vec3 u = normalize(v3(1.0f, 0.0f, 0.0f) - tng * tng.x), w = cross(tng, u);
    const float r = r0 * (1.0f - 0.62f * (float)i / (float)(N - 1)) * ((i & 1) ? 0.86f : 1.08f);
    ring[i] = B.nv;
    for (int j = 0; j < SEG; ++j) {
      const float a = D_TWO_PI * (float)j / (float)SEG;
      mb_vert(&B, p[i] + u * (r * d_cos(a)) + w * (r * d_sin(a)));
    }
  }
  for (int i = 0; i + 1 < N; ++i) {
    unlit(glow && glow[i % nc]);
    const Vec3 mid = (p[i] + p[i + 1]) * 0.5f;
    for (int j = 0; j < SEG; ++j) {
      const int j1 = (j + 1) % SEG, a0 = ring[i] + j, a1 = ring[i] + j1, b0 = ring[i + 1] + j, b1 = ring[i + 1] + j1;
      tri_from(a0, a1, b1, mid, cols[i % nc]);
      tri_from(a0, b1, b0, mid, cols[i % nc]);
    }
  }
  unlit(glow && glow[(N - 2) % nc]);
  const int tip = mb_vert(&B, p[N - 1] + normalize(p[N - 1] - p[N - 2]) * (r0 * 0.5f));
  for (int j = 0; j < SEG; ++j) tri_from(ring[N - 1] + j, ring[N - 1] + (j + 1) % SEG, tip, p[N - 1], cols[(N - 2) % nc]);
  unlit(false);
}

// A little zigzag of lightning from a to b in n pieces, kicked by `kick` along `side` one way and the other (unlit: the caller).
void zigzag(Vec3 a, Vec3 b, Vec3 side, int n, float kick, float r, uint32_t c) {
  Vec3 p = a;
  for (int i = 1; i <= n; ++i) {
    const Vec3 q = a + (b - a) * ((float)i / (float)n) + (i < n ? side * ((i & 1) ? kick : -kick) : v3(0.0f, 0.0f, 0.0f));
    tube(p, q, r, c, 3);
    p = q;
  }
}

// The ram's head (neck frame: the muzzle towards +Z) with its horns.
void ram_head(Mesh* dst, const uint32_t* horn, const bool* glow, int nh) {
  begin();
  ell(0, 0.05f, 0.13f, 0.15f, 0.14f, 0.17f, RAM_FACE, 6, 3);                // the skull, long
  ell(0, -0.03f, 0.27f, 0.1f, 0.09f, 0.1f, RAM_MUZZLE, 5, 3);               // the muzzle
  for (int s = -1; s <= 1; s += 2) curl_horn(v3((float)s * 0.09f, 0.16f, 0.1f), (float)s, 0.062f, horn, glow, nh);
  outline();
  for (int s = -1; s <= 1; s += 2) {                                         // the eyes, small and fierce
    ell((float)s * 0.08f, 0.1f, 0.27f, 0.05f, 0.048f, 0.024f, 0xFFFFFF, 4, 2);
    ell((float)s * 0.073f, 0.094f, 0.29f, 0.024f, 0.028f, 0.012f, RAM_PUPIL, 4, 2);
  }
  skip_outline();
  end(dst);
}

// A ring of light round a piece of the eel (along +Z, as the piece): a short band a little wider than the body, round its
// middle.
void eel_ring(Mesh* dst, uint32_t c) {
  begin();
  unlit(true);
  const int fv = B.nv, ft = B.nt;
  tube(v3(0.0f, 0.0f, 0.5f * EEL_SEG - 0.035f), v3(0.0f, 0.0f, 0.5f * EEL_SEG + 0.035f), 0.13f, c, 6);
  mb_apply(&B, fv, ft, xf_scale(1.0f, 0.86f, 1.0f));
  unlit(false);
  end(dst);
}

// The cloud whale's body (origin in its middle, its head towards +Z): a body of revolution in the colours of its bands (cols: 8
// of them, from the tip of its tail to its nose), puffs of cloud on its back, its eyes on the sides of its head, the line of its
// mouth and its blowhole; its fins and its tail.
void whale_parts(const uint32_t* cols, uint32_t fin, uint32_t puff, uint32_t dark, Mesh* body, Mesh* fins, Mesh* tail) {
  begin();
  lathe(WHALE_PR, 9, 12, 0.0f, 0.0f, 0.0f, 0.82f, xf_rot_x(D_HALF_PI), cols[0], cols);
  ball(0.0f, 0.52f, 0.1f, 0.25f, puff, 6, 4);                                // the puffs of cloud on its back
  ball(0.17f, 0.42f, -0.36f, 0.21f, puff, 6, 4);
  ball(-0.12f, 0.3f, -0.76f, 0.17f, puff, 6, 4);
  outline(0.04f);
  for (int s = -1; s <= 1; s += 2) {                                         // the eyes on the sides of its head
    const float sx = (float)s, a = sx * 1.05f;
    ell_rot(v3(sx * 0.6f, 0.1f, 0.82f), v3(0.12f, 0.14f, 0.06f), xf_rot_y(a), 0xFFFFFF, 5, 3);
    ell_rot(v3(sx * 0.64f, 0.09f, 0.865f), v3(0.06f, 0.075f, 0.03f), xf_rot_y(a), WHALE_PUPIL, 4, 2);
    shine(sx * 0.652f, 0.14f, 0.88f, 0.022f);
  }
  unlit(true);
  ell(0.0f, -0.15f, 0.8f, 0.66f, 0.025f, 0.55f, dark, 8, 2);                // the line of its mouth, round its head
  ell(0.0f, WHALE_HOLE_Y, WHALE_HOLE_Z, 0.07f, 0.03f, 0.05f, dark, 5, 2);    // its blowhole
  unlit(false);
  skip_outline();
  end(body);
  for (int s = 0; s < 2; ++s) {                                              // a fin (shoulder frame), out to its side
    const float sx = s ? 1.0f : -1.0f;
    begin();
    ell_rot(v3(sx * 0.25f, 0.0f, -0.07f), v3(0.33f, 0.045f, 0.15f), xf_rot_y(sx * 0.5f), fin, 6, 2);
    outline(0.03f);
    end(&fins[s]);
  }
  begin();                                                                   // the tail (root frame): its stalk and its flukes
  ell(0.0f, 0.0f, -0.18f, 0.13f, 0.1f, 0.3f, cols[1], 6, 3);
  for (int s = -1; s <= 1; s += 2)
    ell_rot(v3((float)s * 0.3f, 0.0f, -0.48f), v3(0.36f, 0.04f, 0.15f), xf_rot_y((float)s * 0.5f), fin, 6, 2);
  outline(0.03f);
  end(tail);
}

// The radius of the whale's body at z (its profile, as in whale_parts), and a point on its surface there at the angle a round
// its axis (0: its back; the body is squashed in height), `out` metres outside it.
float whale_r(float z) {
  for (int k = 0; k < 8; ++k) {
    const float *a = WHALE_PR[k], *b = WHALE_PR[k + 1];
    if (z <= b[0]) return a[1] + (b[1] - a[1]) * (z - a[0]) / (b[0] - a[0]);
  }
  return 0.0f;
}
Vec3 on_whale(float z, float a, float out) {
  const float r = whale_r(z) + out;
  return v3(r * d_sin(a), 0.82f * r * d_cos(a), z);
}

// The wake of a swimmer under the clouds (Monster::under): its dark shape (len long, wide across, turned to yaw) gliding just
// under the rim of the islands, or on the ground where it passes under an island; the light of it through the clouds (the
// glow of `light`, a PC_* colour) and puffs of cloud breaking over it and behind it as it swims (the time of the game).
void push_cloud_wake(const Game& g, Vec3 p, float yaw, float vx, float vz, float len, float wide, int seed, int light) {
  const float tk = (float)g.tick, sp = sqrtf(vx * vx + vz * vz);
  const float y = level_pit_at(&g.L, p.x, p.z) ? WAKE_Y : WAKE_GROUND_Y;
  const Vec3 back = sp > 0.1f ? v3(-vx / sp, 0.0f, -vz / sp) : v3(-d_sin(yaw), 0.0f, -d_cos(yaw));
  push(&GI.under_shade, xf_mul(at(p.x, y, p.z, yaw + 0.12f * d_sin(tk * 0.12f + (float)seed)), xf_scale(wide, 1.0f, len)));
  for (int k = 0; k < 3; ++k) {
    const float u = fmodf(tk * 0.025f + 0.33f * (float)k + 0.17f * (float)seed, 1.0f);
    const float d = len * (0.15f + 0.9f * u), side = 0.5f * wide * d_sin(tk * 0.07f + 2.1f * (float)k);
    const Vec3 q = v3(p.x + back.x * d - back.z * side, y + 0.1f + 0.3f * u, p.z + back.z * d + back.x * side);
    const float s = (2.2f + 4.0f * wide) * (1.0f - 0.5f * u);
    push(&M.glow[PC_CLOUD], scaled(at(q, 0.0f), s, 0.6f * s, s));
  }
  const float fl = 0.85f + 0.25f * d_sin(tk * 0.5f + (float)seed);
  push(&M.glow[light], xf_mul(at(p.x, y + 0.06f, p.z, yaw), xf_scale(8.0f * wide * fl, 0.5f, 6.0f * len * fl)));
  for (int k = -1; k <= 1; ++k) {                         // its light in spots along it, flickering
    if (((g.tick / 4u + (unsigned)(seed + k + 1)) % 3u) == 0u) continue;
    const Vec3 q = v3(p.x + d_sin(yaw) * len * 0.6f * (float)k, y + 0.12f, p.z + d_cos(yaw) * len * 0.6f * (float)k);
    push(&M.glow[light], scaled(at(q, 0.0f), 5.0f * wide, 1.0f, 5.0f * wide));
  }
}

// The shadow of a flyer on the ground under it, `s` times its size (none over the void of the clouds: it falls far below).
void flyer_shadow(const Game& g, const Monster& m, float s) {
  if (level_pit_at(&g.L, m.pos.x, m.pos.z)) return;
  const float y = ground_under(g, v3(m.pos.x, 9.0f, m.pos.z)) + 0.01f;
  push(monster_shadow(g, m), xf_mul(xf_translate(v3(m.pos.x, y, m.pos.z)), xf_scale(s, 1.0f, s)));
}

}  // namespace

// --- monsters: meshes ---------------------------------------------------------------------

// ARIETE DI TEMPESTA (the charger): a stocky ram of grey storm wool, puffs of it on its back and its chest, four dark legs with
// darker hooves; a dark face with a lighter muzzle, small fierce eyes and two horns of compact white cloud curled round.
void build_ram(void) {
  begin();                                                                    // the body (origin on the ground)
  ell(0, 0.66f, -0.02f, 0.33f, 0.27f, 0.47f, RAM_WOOL, 8, 3);
  for (int k = 0; k < 4; ++k) ball((k & 1) ? 0.16f : -0.16f, 0.86f, (k & 2) ? -0.2f : 0.15f, 0.2f, RAM_WOOL2, 6, 4);
  ball(0, 0.6f, 0.34f, 0.21f, RAM_WOOL, 6, 3);                                // the chest
  ball(0, 0.78f, -0.49f, 0.12f, RAM_WOOL2, 5, 2);                             // the tuft of its tail
  outline();
  end(&GI.ram_body);
  begin();                                                                    // a leg (hip frame): down to the hoof
  tube(v3(0, 0.02f, 0), v3(0, -0.36f, 0.01f), 0.055f, RAM_LEG, 4);
  ell(0, -0.39f, 0.02f, 0.07f, 0.05f, 0.08f, RAM_HOOF, 5, 2);
  outline(0.022f);
  end(&GI.ram_leg);
  ram_head(&GI.ram_head, HORN_CLOUD, 0, 2);
}

// ANGUILLA DEI FULMINI (the shooter): a long dark blue body in pieces, a ring of pale blue light round each, a thin tail with its
// fin; a broad flat head with a pale jaw, gill fins, round eyes on top and two electric whiskers.
void build_eel(void) {
  begin();                                                                    // a piece of its body (from its joint, along +Z)
  ell(0, 0, 0.5f * EEL_SEG, 0.12f, 0.1f, 0.66f * EEL_SEG, EEL_BODY, 6, 3);
  outline(0.022f);
  end(&GI.eel_seg);
  begin();                                                                    // the tail: thinner, with its fin
  ell(0, 0, 0.55f * EEL_SEG, 0.1f, 0.085f, 0.75f * EEL_SEG, EEL_BODY, 6, 3);
  ell(0, 0.02f, -0.02f, 0.016f, 0.11f, 0.13f, EEL_FIN, 4, 2);
  outline(0.02f);
  end(&GI.eel_tail);
  eel_ring(&GI.eel_stripe, EEL_STRIPE);
  begin();                                                                    // the head (neck frame)
  ell(0, 0.02f, 0.1f, 0.12f, 0.09f, 0.15f, EEL_BODY, 6, 4);
  ell(0, -0.04f, 0.12f, 0.095f, 0.045f, 0.12f, EEL_BELLY, 5, 3);             // the jaw
  for (int s = -1; s <= 1; s += 2)
    ell_rot(v3((float)s * 0.12f, 0.0f, 0.0f), v3(0.07f, 0.014f, 0.05f), xf_rot_z((float)s * -0.35f), EEL_FIN, 4, 2);   // gill fins
  outline(0.022f);
  for (int s = -1; s <= 1; s += 2) {
    ell((float)s * 0.06f, 0.09f, 0.16f, 0.04f, 0.04f, 0.03f, 0xFFFFFF, 5, 3);
    ell((float)s * 0.062f, 0.1f, 0.185f, 0.018f, 0.022f, 0.012f, EEL_PUPIL, 4, 2);
  }
  skip_outline();
  unlit(true);
  for (int s = -1; s <= 1; s += 2) {                                          // the electric whiskers
    tube(v3((float)s * 0.05f, -0.02f, 0.22f), v3((float)s * 0.14f, -0.05f, 0.3f), 0.012f, EEL_STRIPE, 3);
    tube(v3((float)s * 0.14f, -0.05f, 0.3f), v3((float)s * 0.2f, -0.02f, 0.27f), 0.01f, EEL_STRIPE, 3);
  }
  unlit(false);
  end(&GI.eel_head);
  begin();                                                                    // the dark shape of a swimmer under the clouds
  unlit(true);
  ell(0, 0, 0, 1.0f, 0.01f, 1.0f, UNDER_SHADE, 8, 2);
  unlit(false);
  end(&GI.under_shade);
}

// MEDUSA DEL VENTO (the swarm): a pale lilac bell with a white rim, its violet insides seen through it (four petals round its top),
// two little black eyes; pink frilly arms under it and six thin wavy tentacles that sway.
void build_jelly(void) {
  begin();                                                                    // the bell (origin in its middle)
  static const float PR[6][2] = { { -0.01f, 0.0f }, { -0.045f, 0.29f }, { 0.03f, 0.3f },
                                  { 0.12f, 0.26f }, { 0.18f, 0.16f }, { 0.2f, 0.0f } };
  static const uint32_t COLS[5] = { JELLY_UNDER, JELLY_RIM, JELLY_BELL, JELLY_BELL, JELLY_TOP };
  lathe(PR, 6, 12, 0.0f, 0.0f, 0.0f, 1.0f, xf_identity(), JELLY_BELL, COLS);
  outline(0.025f);
  unlit(true);
  for (int k = 0; k < 4; ++k) {                                               // its insides, through the bell
    const float a = D_HALF_PI * (float)k + 0.785f;
    const Xform turn = xf_mul(xf_rot_y(a), xf_rot_x(0.12f));
    ell_rot(v3(0.08f * d_sin(a), 0.196f, 0.08f * d_cos(a)), v3(0.038f, 0.012f, 0.066f), turn, JELLY_ORGAN, 5, 2);
  }
  unlit(false);
  for (int s = -1; s <= 1; s += 2) {                                          // two little black eyes
    ell((float)s * 0.085f, 0.07f, 0.262f, 0.034f, 0.046f, 0.016f, JELLY_EYE, 4, 2);
    shine((float)s * 0.085f - 0.011f, 0.088f, 0.276f, 0.012f);
  }
  skip_outline();
  end(&GI.jelly_bell);
  begin();                                                                    // a tentacle (root frame, hanging along -Y), wavy
  for (int k = 0; k < 5; ++k) {                                          // (a gentle S, thinner and thinner)
    const Vec3 a = v3(0.018f * d_sin(1.6f * (float)k), -0.11f * (float)k, 0);
    const Vec3 b = v3(0.018f * d_sin(1.6f * (float)(k + 1)), -0.11f * (float)(k + 1), 0);
    tube(a, b, 0.016f - 0.0022f * (float)k, JELLY_TENT, 3);
  }
  outline(0.011f);
  end(&GI.jelly_tent);
  begin();                                                                    // the frilly arms under the bell
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k;
    const Xform turn = xf_mul(xf_rot_y(a), xf_rot_x(0.1f));
    ell_rot(v3(0.05f * d_sin(a), -0.24f, 0.05f * d_cos(a)), v3(0.028f, 0.24f, 0.055f), turn, JELLY_ARM, 4, 2);
  }
  outline(0.014f);
  end(&GI.jelly_arms);
}

// BALENA DELLE NUBI (the big one): a huge whale of cloud in the cream, ochre and rust stripes of the belts of Jupiter, puffs of
// white cloud on its back, its eyes on the sides of its head, the line of its mouth round it, a blowhole on top; two fins, a
// tail with broad flukes; its mouth open (after the blow).
void build_whale(void) {
  whale_parts(WHALE_BANDS, WHALE_FINC, WHALE_PUFF, WHALE_DARK, &GI.whale_body, GI.whale_fin, &GI.whale_tail);
  begin();
  unlit(true);
  ell(0.0f, -0.13f, 1.18f, 0.24f, 0.14f, 0.1f, WHALE_DARK, 6, 3);
  unlit(false);
  end(&GI.whale_mouth);
}

// --- mini-bosses: trims (built after the common crown) ----------------------------------------

// Thunder ram: its head with horns of dark storm cloud striped with lightning; the sparks crackling round them (two shapes).
void build_ram_elite(void) {
  ram_head(&GI.thunder_head, HORN_THUNDER, HORN_THUNDER_GLOW, 2);
  for (int v = 0; v < 2; ++v) {
    begin();
    unlit(true);
    const float k = v ? -1.0f : 1.0f;
    for (int s = -1; s <= 1; s += 2) {
      const float sx = (float)s;
      const Vec3 a = v3(sx * 0.16f, 0.24f, -0.06f), b = v3(sx * (0.3f + 0.04f * k), 0.36f + 0.04f * k, -0.12f + 0.08f * k);
      zigzag(a, b, v3(0, 0, 1), 3, 0.04f * k, 0.014f, SPARK);
    }
    zigzag(v3(-0.13f, 0.27f, -0.03f + 0.04f * k), v3(0.13f, 0.27f, -0.03f - 0.04f * k), v3(0, 1, 0), 3, 0.05f, 0.012f, SPARK2);
    unlit(false);
    end(&GI.thunder_sparks[v]);
  }
}

// Eel king: golden rings of light; a ring of sparks crackling round its crown (two shapes, turned).
void build_eel_elite(void) {
  eel_ring(&GI.king_stripe, KING_STRIPE);
  for (int v = 0; v < 2; ++v) {
    begin();
    unlit(true);
    for (int k = 0; k < 5; ++k) {
      const float a = D_TWO_PI * ((float)k + 0.5f * (float)v) / 5.0f;
      const Vec3 d = v3(d_sin(a), 0.0f, d_cos(a)), side = v3(d_cos(a), 0.0f, -d_sin(a));
      const Vec3 p = d * 0.075f + v3(0, 0.04f, 0), q = d * 0.17f + v3(0, 0.1f + 0.03f * (float)(k & 1), 0);
      zigzag(p, q, side, 2, 0.025f, 0.012f, (k & 1) ? SPARK : SPARK2);
    }
    unlit(false);
    end(&GI.king_sparks[v]);
  }
}

// Storm whale: the same whale dark as a thundercloud, and the lightning that flickers in it (two shapes in turn on its back and
// its flanks).
void build_whale_elite(void) {
  whale_parts(STORM_BANDS, STORM_FINC, STORM_PUFF, STORM_DARK, &GI.storm_body, GI.storm_fin, &GI.storm_tail);
  for (int v = 0; v < 2; ++v) {
    begin();
    unlit(true);
    for (int b = 0; b < 3; ++b) {
      const float a0 = (b == 0 ? 0.25f : (b == 1 ? -1.0f : 1.15f)) * (v ? -1.0f : 1.0f), z0 = 0.55f - 0.45f * (float)b + 0.15f * (float)v;
      Vec3 p = on_whale(z0, a0, 0.02f);
      for (int i = 1; i <= 4; ++i) {
        const float z = z0 - 0.17f * (float)i, a = a0 + ((i & 1) ? 0.32f : -0.12f) * (a0 >= 0.0f ? 1.0f : -1.0f);
        const Vec3 q = on_whale(z, a, 0.02f);
        tube(p, q, 0.05f - 0.006f * (float)i, i < 3 ? 0xFFF6C0 : 0xFFE14D, 3);
        p = q;
      }
    }
    unlit(false);
    end(&GI.storm_bolts[v]);
  }
}

// --- monsters: poses -----------------------------------------------------------------------

// Ram: it trots with purpose, its legs stepping in diagonal pairs, its head nodding. Before its charge it lowers its horns
// and paws the ground with a front hoof, back on its haunches (flashing); in the charge it gallops low with its head down, its
// legs reaching out together and gathering; against a wall it stands dazed, its head hanging and swaying, the little stars
// turning over it. The thunder ram rears up on its hind legs for its stomp, its front hooves kicking (flashing), and comes
// down with the wave; sparks crackle round its horns.
void draw_ram(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace giove;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 2.0f, 0.0f, 1.0f), sw = d_sin(m.phase * 2.0f);
  float leg[4] = { 0.5f * sw * run, -0.5f * sw * run, -0.5f * sw * run, 0.5f * sw * run };   // front left, front right, back
  float head = 0.08f * d_sin(m.phase * 4.0f) * run, lean = 0.0f, lift = 0.04f * fabsf(sw) * run, rear = 0.0f, wob = 0.0f, roll = 0.0f;
  bool stars = false;
  switch (m.state) {
    case RAM_PAW: {
      const float u = smooth01(progress(m) * 2.5f);
      head = 0.5f * u;
      lean = -0.06f * u;
      leg[0] = 0.1f * u;
      leg[1] = -0.55f * u + 0.5f * u * d_sin(tk * 0.45f);              // pawing the ground
      leg[2] = leg[3] = 0.25f * u;
      lift = -0.04f * u;
      flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    case RAM_CHARGE: {
      const float s = d_sin(tk * 0.6f + (float)k);
      head = 0.55f;
      lean = 0.12f;
      leg[0] = -0.75f * s;
      leg[1] = -0.75f * s - 0.15f;
      leg[2] = 0.75f * s + 0.15f;
      leg[3] = 0.75f * s;
      lift = 0.07f * fabsf(s);
      break;
    }
    case RAM_DAZED:
      head = 0.65f;
      wob = 0.3f * d_sin(tk * 0.18f);
      roll = 0.06f * d_sin(tk * 0.18f + 1.0f);
      stars = true;
      break;
    case RAM_REST: {
      const float u = 1.0f - progress(m);
      head = (m.elite && m.el_act == EM_STOMP ? 0.35f : 0.5f) * u;
      if (m.elite && m.el_act == EM_STOMP) lift = -0.05f * u;
      break;
    }
    case RAM_STOMP: {
      const float u = progress(m), up = smooth01(u / 0.55f);
      rear = u < 0.8f ? 0.75f * up : 0.75f * (1.0f - (u - 0.8f) / 0.2f);
      leg[0] = -1.0f + 0.35f * d_sin(tk * 0.5f);
      leg[1] = -1.0f + 0.35f * d_sin(tk * 0.5f + 2.0f);
      leg[2] = leg[3] = 0.35f * up;
      head = -0.3f * up;
      if (u < 0.8f) flash = wind_flash(flash, m.state_t, 110);
      break;
    }
    default:
      break;
  }
  const float y = m.pos.y - 1.1f * rise * es + lift * es;
  Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_mul(xf_rot_x(lean), xf_rot_z(roll))), sxz, sy, sxz);
  if (rear > 0.0f) root = xf_mul(root, about(v3(0.0f, RAM_HIP_Y, RAM_HIP_ZB), xf_rot_x(-rear)));
  push(&GI.ram_body, root, flash);
  for (int f = 0; f < 4; ++f)
    push(&GI.ram_leg, part(root, (f & 1) ? RAM_HIP_X : -RAM_HIP_X, RAM_HIP_Y, f < 2 ? RAM_HIP_ZF : RAM_HIP_ZB, leg[f]), flash);
  const Xform neck = xf_mul(root, xf_mul(xf_translate(v3(0.0f, RAM_NECK_Y, RAM_NECK_Z)), xf_mul(xf_rot_y(wob), xf_rot_x(head))));
  push(m.elite ? &GI.thunder_head : &GI.ram_head, neck, flash);
  if (m.elite) {
    push(&M.crown, xf_mul(neck, xf_mul(xf_translate(v3(0.0f, 0.17f, 0.1f)), xf_scale(0.55f, 0.55f, 0.55f))), flash);
    if (((g.tick + (unsigned)k * 5u) & 7u) < 6u) push(&GI.thunder_sparks[(g.tick / 3u) & 1u], neck);
  }
  if (stars) push(&M.stars, at(m.pos.x, m.pos.y + 1.25f * es, m.pos.z, tk * 0.2f));
  if (m.rise == 0) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Eel: on the ground it slithers in an S; out of the clouds it springs up onto the edge, rears up with its head where its bolt
// starts and its rings of light charging one after the other from its tail to its head, flashing, a light gathering at its
// mouth; after its bolt its rings go dark a moment, its head jerks back. It dives into the clouds head first; under them only its
// wake. The eel king the same with golden rings, the sparks crackling round its crown.
void draw_eel(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace giove;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick;
  const bool diving = m.under && m.state == EEL_SWIM && m.state_t > 0 && m.windup > 1;
  if (m.under) push_cloud_wake(g, m.pos, m.yaw, m.vx, m.vz, 0.85f * es, 0.26f * es, k, PC_LIGHTNING);
  if (m.under && !diving) return;
  const float run = clampf(sqrtf(m.vx * m.vx + m.vz * m.vz) / 1.5f, 0.0f, 1.0f);
  float rear = 0.0f, wave = 0.22f + 0.2f * run, ph = m.phase * 2.0f + 0.05f * tk, hp = 0.0f, dy = 0.0f, dz = 0.0f, pitch = 0.0f;
  float charge = -1.0f;                                       // how far its rings have lit up (0..1; -1 not charging)
  uint8_t dim = 0;
  switch (m.state) {
    case EEL_RISE: {                                          // springing up out of the clouds behind it onto the edge
      const float u = progress(m);
      rear = m.elite ? 0.6f * d_sin(D_PI * u) : smooth01(u * 1.3f);   // (the king then crawls, an eel aims)
      dy = -0.75f * (1.0f - u) * (1.0f - u);
      dz = -0.55f * (1.0f - u);
      wave = 0.1f;
      break;
    }
    case EEL_AIM: {
      charge = progress(m);
      rear = 1.0f;
      wave = 0.06f;
      hp = 0.12f;
      flash = wind_flash(flash, m.state_t, 90);
      break;
    }
    case EEL_BOLT: {
      const float u = progress(m);
      const int age = m.windup - m.state_t;
      rear = m.strafe_t == 2 && !m.elite ? 1.0f - 0.6f * smooth01(u) : 1.0f - smooth01(u);   // (out of the clouds: then it dives)
      hp = age < 10 ? -0.35f * (1.0f - (float)age / 10.0f) : 0.0f;
      dim = (uint8_t)(170.0f * (1.0f - smooth01((float)age / 40.0f)));
      wave = 0.08f;
      break;
    }
    default:
      break;
  }
  if (diving) {                                               // head first into the clouds
    const float u = progress(m);
    rear = 0.0f;
    wave = 0.15f;
    pitch = 0.35f + 0.6f * u;
    dy = -1.3f * u;
  }
  // The spine: the joints from the tail to the neck (body frame), each piece's heading and pitch; the joint in its middle on the
  // origin. Its front pieces rear up (REAR: their pitch at the most).
  static const float REAR[EEL_N] = { 0.0f, 0.0f, 0.0f, 0.45f, 0.95f, 1.3f, 1.45f };
  Vec3 at_[EEL_N + 1];
  float yw[EEL_N], pt[EEL_N];
  Vec3 p = v3(0.0f, EEL_Y, 0.0f);
  for (int i = 0; i < EEL_N; ++i) {
    const float up = REAR[i] * rear;
    yw[i] = wave * d_sin(ph - 1.1f * (float)i) * (1.0f - 0.85f * clampf(up, 0.0f, 1.0f));
    pt[i] = up;
    at_[i] = p;
    p = p + v3(d_sin(yw[i]) * d_cos(pt[i]), d_sin(pt[i]), d_cos(yw[i]) * d_cos(pt[i])) * EEL_SEG;
  }
  at_[EEL_N] = p;
  const float mx = 0.5f * (at_[3].x + at_[4].x), mz = 0.5f * (at_[3].z + at_[4].z);
  const float y = m.pos.y - 0.5f * rise * es + dy * es;
  const Xform lie = xf_mul(xf_translate(v3(-mx, 0.0f, dz - mz)), xf_rot_x(pitch));
  const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), lie), sxz, sy, sxz);
  const Mesh* ring = m.elite ? &GI.king_stripe : &GI.eel_stripe;
  for (int i = 0; i < EEL_N; ++i) {
    const Xform piece = xf_mul(root, xf_mul(at(at_[i], yw[i]), xf_mul(xf_rot_x(-pt[i]), xf_scale(EEL_TAPER[i], EEL_TAPER[i], 1.0f))));
    push(i == 0 ? &GI.eel_tail : &GI.eel_seg, piece, flash);
    uint8_t lit = 0;
    if (charge >= 0.0f && charge * 1.25f > (float)(i + 1) / (float)EEL_N)
      lit = (uint8_t)(130.0f + 120.0f * charge * (((g.tick >> 1) & 1u) ? 1.0f : 0.7f));
    push(ring, piece, lit, lit ? 0 : dim);
  }
  const Xform head = xf_mul(root, xf_mul(at(at_[EEL_N], yw[EEL_N - 1]), xf_rot_x(hp)));
  push(&GI.eel_head, head, flash);
  if (charge >= 0.0f) {                                       // the light gathering at its mouth
    const float s = (0.4f + 1.2f * charge) * (1.0f + 0.15f * d_sin(tk * 1.3f));
    push(&M.glow[PC_LIGHTNING], xf_mul(head, xf_mul(xf_translate(v3(0.0f, 0.0f, 0.3f)), xf_scale(s, s, s))));
  }
  if (m.elite) {
    push(&M.crown, xf_mul(head, xf_mul(xf_translate(v3(0.0f, 0.1f, 0.07f)), xf_scale(0.5f, 0.5f, 0.5f))), flash);
    if (((g.tick + (unsigned)k * 3u) % 10u) < 8u)
      push(&GI.king_sparks[(g.tick / 3u) & 1u], xf_mul(head, xf_mul(xf_translate(v3(0.0f, 0.1f, 0.07f)), xf_rot_y(tk * 0.05f))));
  }
  if (m.rise == 0 && !m.under) push(monster_shadow(g, m), scaled(xf_translate(v3(m.pos.x, m.pos.y, m.pos.z)), es, 1.0f, es));
}

// Jellyfish: it pulses, its bell squeezing and letting go, its tentacles swaying and trailing behind it as it floats (far behind
// it when a gust carries it); stinging, its tentacles flare out and it flashes.
void draw_jelly(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace giove;
  const float tk = (float)g.tick * 0.1f + 1.7f * (float)k;
  const float beat = d_sin(tk * 0.8f), c = beat > 0.0f ? beat * beat : 0.0f;
  const float sp = sqrtf(m.vx * m.vx + m.vz * m.vz);
  float spread = 0.02f + 0.08f * (1.0f - c);
  if (m.state == JELLY_STING) {
    const float u = progress(m);
    spread += 0.7f * (1.0f - smooth01(u * 3.0f));
    if (u < 0.35f && !flash) flash = 170;
  }
  const float y = (m.rise > 0 ? m.fly * (1.0f - rise) : m.fly) + 0.04f * c, yaw = m.yaw + 0.25f * d_sin(tk * 0.3f);
  const Xform root = scaled(at(m.pos.x, y, m.pos.z, yaw), sxz * (1.0f - 0.1f * c), sy * (1.0f + 0.12f * c), sxz * (1.0f - 0.1f * c));
  push(&GI.jelly_bell, root, flash);
  push(&GI.jelly_arms, xf_mul(root, xf_rot_y(0.3f * d_sin(tk * 0.5f))), flash);
  const float trail = clampf(sp * 0.3f, 0.0f, 1.2f);
  const Vec3 back = sp > 0.05f ? v3(-m.vx / sp, 0.0f, -m.vz / sp) : v3(0.0f, 0.0f, 0.0f);
  for (int j = 0; j < JELLY_TENTS; ++j) {
    const float a = D_TWO_PI * (float)j / (float)JELLY_TENTS + 0.3f, wa = a + yaw;
    const Vec3 base = xf_point(root, v3(JELLY_TENT_R * d_sin(a), JELLY_TENT_Y, JELLY_TENT_R * d_cos(a)));
    const Vec3 out = v3(d_sin(wa), 0.0f, d_cos(wa)), tng = v3(d_cos(wa), 0.0f, -d_sin(wa));
    const float s = 0.18f * d_sin(tk * 1.3f + 1.9f * (float)j);
    const Vec3 dir = normalize(v3(0.0f, -1.0f, 0.0f) + out * (spread + 0.3f * s) + tng * (0.6f * s) + back * trail);
    push(&GI.jelly_tent, hang(base, base + dir), flash);
  }
  if (m.rise == 0) flyer_shadow(g, m, 1.0f);
}

// Whale: it floats slowly, its tail beating up and down, its fins rowing, now and then a puff of cloud from its blowhole.
// Before its blow it swells up, its head rising and its fins spread (flashing); then it blows, its mouth open, and goes back to
// its size. The storm whale the same, dark, lightning flickering in its body (lighting it up); before its dive it tips its
// head down and sinks into the clouds, a ring of cloud closing over it; under them only its wake; it comes up nose first.
void draw_whale(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
  using namespace giove;
  const float es = m.elite ? ELITE_SCALE : 1.0f, tk = (float)g.tick * 0.045f + 1.3f * (float)k;
  if (m.under) {
    push_cloud_wake(g, m.pos, m.yaw, m.vx, m.vz, 1.5f * es, 0.6f * es, k, m.elite ? PC_LIGHTNING : PC_CLOUD);
    return;
  }
  float swell = 1.0f, pitch = 0.04f * d_sin(tk * 1.6f - 0.5f), fin = 0.25f * d_sin(tk * 1.6f + 1.0f), tail = 0.28f * d_sin(tk * 1.6f);
  float cover = 0.0f;                                         // the ring of cloud closing over it as it sinks (0..1)
  bool mouth = false, spout = m.state == WHALE_FLOAT;
  switch (m.state) {
    case WHALE_BLOW: {
      const float u = progress(m);
      swell = 1.0f + 0.22f * smooth01(u * 1.3f);
      pitch = -0.1f * u;
      fin += 0.5f * u;
      tail *= 1.0f - 0.6f * u;
      flash = wind_flash(flash, m.state_t, 100);
      break;
    }
    case WHALE_REST: {
      const float u = progress(m);
      swell = 0.88f + 0.12f * smooth01(u);
      mouth = u < 0.6f;
      pitch = 0.06f * (1.0f - u);
      break;
    }
    case WHALE_SINK: {
      const float u = progress(m);
      pitch = 0.4f * smooth01(u * 1.5f);
      cover = u;
      flash = wind_flash(flash, m.state_t, 90);
      break;
    }
    case WHALE_RISE: {
      const float u = progress(m);
      pitch = -0.35f * (1.0f - u);
      cover = 1.0f - u;
      break;
    }
    default:
      break;
  }
  const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
  const Xform base = xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(pitch));
  const Xform root = scaled(base, sxz * swell, sy * swell, sxz * (0.6f + 0.4f * swell));
  // The lightning in the storm whale: now and then (more often while it winds up), lighting up its body.
  const bool storm = m.elite, wind = m.state == WHALE_BLOW || m.state == WHALE_SINK;
  const unsigned beat = (g.tick + (unsigned)k * 11u) % (wind ? 9u : 23u);
  const bool bolt = storm && (beat < 3u || (beat >= 6u && beat < 7u));
  const uint8_t lit = flash ? flash : (bolt ? 55 : 0);
  push(storm ? &GI.storm_body : &GI.whale_body, root, lit);
  for (int s = 0; s < 2; ++s) {
    const float sx = s ? 1.0f : -1.0f;
    const Xform sh = xf_mul(root, xf_mul(xf_translate(v3(sx * WHALE_FIN_X, WHALE_FIN_Y, WHALE_FIN_Z)), xf_rot_z(sx * fin)));
    push(storm ? &GI.storm_fin[s] : &GI.whale_fin[s], sh, lit);
  }
  push(storm ? &GI.storm_tail : &GI.whale_tail, part(root, 0.0f, 0.0f, WHALE_TAIL_Z, tail), lit);
  if (mouth) push(&GI.whale_mouth, root);
  if (bolt) push(&GI.storm_bolts[(g.tick / 2u) & 1u], root);
  if (storm) push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0.0f, 0.5f, 0.86f)), xf_scale(0.8f, 0.8f, 0.8f))), lit);
  if (spout) {                                                // a puff from its blowhole now and then
    const unsigned t = (g.tick + (unsigned)k * 97u) % 260u;
    if (t < 45u) {
      const float u = (float)t / 45.0f;
      for (int j = 0; j < 3; ++j) {
        const float v = clampf(u * 1.6f - 0.25f * (float)j, 0.0f, 1.0f);
        if (v <= 0.0f) continue;
        const Vec3 q = xf_point(root, v3(0.0f, WHALE_HOLE_Y + 0.1f + 0.7f * v, WHALE_HOLE_Z - 0.1f * v));
        const float s = (1.2f + 1.6f * v) * (1.0f - 0.5f * v * v) * es;
        push(&M.glow[storm ? PC_LIGHTNING : PC_CLOUD], scaled(at(q, 0.0f), s, s, s));
      }
    }
  }
  if (cover > 0.0f) {                                         // the clouds closing over it where it sinks
    const float gy = level_pit_at(&g.L, m.pos.x, m.pos.z) ? WAKE_Y : WAKE_GROUND_Y;
    for (int j = 0; j < 6; ++j) {
      const float a = D_TWO_PI * (float)j / 6.0f + (float)g.tick * 0.02f;
      const float r = (0.6f + 0.6f * (1.0f - cover)) * es, s = (2.0f + 3.0f * cover) * es;
      push(&M.glow[PC_CLOUD], scaled(at(m.pos.x + r * d_sin(a), gy + 0.25f * es, m.pos.z + r * d_cos(a), 0.0f), s, 0.7f * s, s));
    }
  }
  if (m.rise == 0) flyer_shadow(g, m, es * clampf(1.0f - 0.25f * (y - 1.3f), 0.6f, 1.1f));
}

}  // namespace look

// Marte (Mars, 0.8): the look of Phobos and Deimos, the boss of Il Monte Olimpo, and of their shots (the
// meteorite SK_METEOR, the splinter SK_SPLINTER). Their rows are in worlds/looks.cpp (BOSS_LOOKS,
// SHOT_LOOKS), their rules and their actions (FD_*) in game/sim/worlds/marte_lune.cpp and marte.h, where it
// is written how they use the fields of Boss.
//
// Two lumpy moons with a face. Phobos is big, grey-brown and full of craters, with its great crater Stickney
// for a mouth, stony teeth on its rim; Deimos is small, lighter and smoother, with big eyes and a small grumpy
// mouth. Their bodies are a sphere pushed out by lumps and dug by craters (each face coloured by how deep it
// is); the eyes, the pupils, the brows and the mouth are pieces of their own, set on that surface, so that
// they blink, look at their target, frown and open their mouth. The moon down rocks and leans back before
// rolling, rolls (and squashes against the wall where it bounces), crouches, somersaults in its jump and
// squashes when it lands; Deimos crouches and trembles before each dash, tumbles along it stretched, spins
// faster and faster before its ring. The moon in the sky, smaller (far away: marte::SKY_SCALE), hovers turning
// slowly, its face towards the camera and its eyes on the heroes, its shadow on the ground, and opens its mouth
// at every meteorite it spits. In the change one flies up getting smaller, the other falls getting bigger. In
// the eclipse the moon in the sky comes over the other one, as big as it: both darken, their eyes burn red, a
// ring of light around the one above, the shadow of the eclipse spreads on the ground, and the sky and the whole
// world darken under a dark red-violet veil, the marks on the ground clear over it (moons_gloom, BossLook::gloom
// in view_build_frame). Beaten, the one in the sky falls and both crumble into the dust. Triangles: each moon
// about as many as a big character.
#include "game/view/draw_int.h"
#include "game/sim/worlds/marte.h"

namespace look {

namespace {

struct MoonMeshes {
  Mesh body[2];          // FORM_FOBOS, FORM_DEIMOS: the lumpy body, centre at the origin, its face towards +Z
  Mesh whites[2];        // the whites of both eyes, origin between them (they blink: scaled in Y)
  Mesh pupils[2];        // both pupils with their highlights, the same origin (they look around)
  Mesh mad[2];           // both eyes burning red (unlit), the same origin: furious, in the eclipse
  Mesh brow[2][2];       // the rocky brows (left, right), origin at the middle of each (they frown: lowered, turned)
  Mesh mouth[2];         // the dark inside of the mouth, origin at its middle (it opens: scaled)
  Mesh teeth;            // Phobos: stony teeth on the upper rim of Stickney
  Mesh meteor, splinter;
  Mesh umbra, umbra_rim, corona;   // the eclipse: its shadow on the ground (radius 1), its edge, the ring of light
  // The shadow of a moon (radius 1) and the edge of the one of the moon in the sky: dark on the dark rock of the
  // caldera (the common ones, in the tone of the floor, came out lighter than it there).
  Mesh shade, shade_rim;
};
MoonMeshes MV;

const float MOON_R[2] = { 1.55f, 0.95f };   // drawn radius of each (about boss_r of the rules)
const float JUMP_H = 5.0f;                  // height of the arc of a jump (m)
const float METEOR_DRAW_K = 0.42f;          // drawn radius of a meteorite / Shot::r
const float UMBRA_R = 9.0f;                 // the shadow of the eclipse at its widest (m)
const float SKY_ROLL = -0.22f;              // the moon in the sky: its face a little up, towards the camera

const uint32_t PUPIL = 0x1A1520, FIRE_RED = 0xFF4A24, FIRE_GOLD = 0xFFD84A, INSIDE = 0x241216, TOOTH = 0xE2D8C4;

// A dent of a moon's body: towards dir, within the cone whose cosine is cosr; a crater when depth < 0 (with
// its rim raised by rim), a lump when depth > 0. Fractions of the radius.
struct Dent { float x, y, z, cosr, depth, rim; };

const Dent FOBOS_DENTS[] = {
  { 0.0f, -0.09f, 1.0f, 0.88f, -0.27f, 0.10f },   // Stickney: the mouth
  { 0.3f, 0.9f, -0.2f, 0.93f, -0.12f, 0.06f }, { -0.55f, 0.75f, -0.4f, 0.95f, -0.10f, 0.05f },
  { 0.85f, 0.35f, -0.45f, 0.94f, -0.11f, 0.05f },
  { -0.9f, 0.1f, 0.3f, 0.95f, -0.10f, 0.05f }, { 0.1f, 0.45f, -0.9f, 0.92f, -0.12f, 0.06f }, { 0.9f, -0.35f, 0.35f, 0.96f, -0.08f, 0.04f },
  { -0.4f, -0.8f, -0.4f, 0.93f, -0.10f, 0.05f }, { -0.2f, 0.95f, 0.35f, 0.97f, -0.08f, 0.04f },
  { 0.75f, 0.55f, 0.1f, 0.88f, 0.07f, 0.0f }, { -0.75f, 0.5f, -0.1f, 0.9f, 0.06f, 0.0f }, { 0.0f, -0.7f, -0.7f, 0.85f, 0.08f, 0.0f },
};
const Dent DEIMOS_DENTS[] = {
  { 0.5f, 0.8f, -0.3f, 0.92f, -0.10f, 0.05f }, { -0.6f, 0.2f, -0.75f, 0.93f, -0.09f, 0.04f }, { 0.2f, -0.6f, -0.8f, 0.94f, -0.08f, 0.04f },
  { -0.6f, 0.6f, 0.2f, 0.86f, 0.06f, 0.0f }, { 0.7f, -0.2f, 0.1f, 0.85f, 0.07f, 0.0f }, { 0.0f, 0.2f, -1.0f, 0.8f, 0.08f, 0.0f },
};

// Each moon's rock: its dents, its stretch (side, up, front), its segments around and from pole to pole.
struct RockDef { const Dent* dents; int n; Vec3 stretch; int su, sv; };
const RockDef ROCK[2] = {
  { FOBOS_DENTS, (int)(sizeof(FOBOS_DENTS) / sizeof(FOBOS_DENTS[0])), { 1.08f, 0.92f, 1.0f }, 20, 12 },
  { DEIMOS_DENTS, (int)(sizeof(DEIMOS_DENTS) / sizeof(DEIMOS_DENTS[0])), { 1.0f, 0.9f, 0.96f }, 18, 11 },
};

// Where the pieces of each face point from the centre (body coordinates), and how big an eye is (m). The eyes
// are high on the face: the camera looks down at the moons.
struct FaceDef { Vec3 eye, brow, mouth; float eye_r; };
const FaceDef FACE[2] = {
  { { 0.38f, 1.0f, 1.0f }, { 0.36f, 1.42f, 1.0f }, { 0.0f, -0.09f, 1.0f }, 0.27f },   // Phobos: the mouth is Stickney
  { { 0.36f, 0.85f, 1.0f }, { 0.35f, 1.3f, 1.0f }, { 0.0f, -0.05f, 1.0f }, 0.22f },   // Deimos
};
// ...and where they are on its surface (build_moons): the middle between the eyes and, from it, the right eye;
// the right brow; the mouth.
struct FaceAt { Vec3 eyes, eye, brow, mouth; };
FaceAt FA[2];

// How far out the body goes towards n (unit): 1 plus the lumps, minus the craters, plus their rims.
float rock_at(Vec3 n, const RockDef& rd) {
  float k = 1.0f;
  for (int i = 0; i < rd.n; ++i) {
    const Dent& d = rd.dents[i];
    const float c = dot(n, normalize(v3(d.x, d.y, d.z))), t = (1.0f - c) / (1.0f - d.cosr);   // 0 in the middle, 1 at the edge
    if (d.depth > 0.0f) {
      if (t < 1.0f) k += d.depth * (1.0f - t) * (1.0f - t);
      continue;
    }
    if (t < 1.0f) k += d.depth * (1.0f - t);
    const float rt = fabsf(t - 1.0f);
    if (rt < 0.5f) k += d.rim * (1.0f - rt / 0.5f);
  }
  return k;
}

// The point of the surface of moon f towards dir (body coordinates).
Vec3 surface(int f, Vec3 dir) {
  const RockDef& rd = ROCK[f];
  const Vec3 n = normalize(dir);
  return v3(n.x * rd.stretch.x, n.y * rd.stretch.y, n.z * rd.stretch.z) * (MOON_R[f] * rock_at(n, rd));
}

// A flat disc (r0 = 0) or ring on the ground at height y, unlit, kept with the meshes of the planet files
// (freed with the models).
void flat(Mesh* dst, float r0, float r1, int seg, uint32_t col, float y) {
  begin();
  unlit(true);
  if (r0 > 0.0f) mb_ring(&B, v3(0, y, 0), r0, r1, seg, col);
  else mb_disc(&B, v3(0, y, 0), r1, seg, col);
  unlit(false);
  end(dst);
}

// A rotation that turns +Z towards dir.
Xform facing(Vec3 dir) {
  const Vec3 n = normalize(dir);
  return xf_mul(xf_rot_y(yaw_of(n.x, n.z)), xf_rot_x(-d_atan2(n.y, sqrtf(n.x * n.x + n.z * n.z))));
}

// The lumpy rock of moon f: the sphere of su x sv faces stretched, pushed out and dug by the dents; each face
// coloured by how far out it is (crater floors pit, low ground dark, rims light), speckled.
void rock_body(int f, uint32_t base, uint32_t dark, uint32_t light, uint32_t pit) {
  const RockDef& rd = ROCK[f];
  const int su = rd.su, sv = rd.sv, first = B.nv;
  float h[512];
  int nh = 0;
  auto vert = [&](Vec3 n) {
    if (nh < 512) h[nh++] = rock_at(n, rd);
    mb_vert(&B, surface(f, n));
  };
  vert(v3(0, 1, 0));
  for (int k = 1; k < sv; ++k) {
    const float th = D_PI * (float)k / (float)sv, st = d_sin(th), ct = d_cos(th);
    for (int j = 0; j < su; ++j) {
      const float ph = D_TWO_PI * (float)j / (float)su;
      vert(v3(st * d_cos(ph), ct, st * d_sin(ph)));
    }
  }
  vert(v3(0, -1, 0));
  const int top = first, ring0 = first + 1, bottom = first + 1 + (sv - 1) * su;
  int nt = 0;
  auto tri = [&](int a, int b2, int c) {
    const float k = (h[a - first] + h[b2 - first] + h[c - first]) * (1.0f / 3.0f) - 1.0f;
    uint32_t col = k < -0.07f ? pit : (k < -0.02f ? dark : (k > 0.05f ? light : base));
    const uint32_t hs = ((uint32_t)nt * 2654435761u) >> 27;           // a speckle: some faces a little darker
    if (hs < 7u) col = rgb_mix(col, dark, 0.35f + 0.08f * (float)hs);
    tri_from(a, b2, c, v3(0, 0, 0), col);
    nt++;
  };
  for (int j = 0; j < su; ++j) {
    const int j1 = (j + 1) % su;
    tri(top, ring0 + j, ring0 + j1);
    for (int k = 0; k + 2 < sv; ++k) {
      const int a0 = ring0 + k * su + j, a1 = ring0 + k * su + j1;
      tri(a0, a0 + su, a1 + su);
      tri(a0, a1 + su, a1);
    }
    tri(bottom, ring0 + (sv - 2) * su + j1, ring0 + (sv - 2) * su + j);
  }
}

// The face of moon f set on its surface (FA[f]), then its eyes (whites, pupils, burning ones, around the
// middle between them) and its brows (each around its middle).
void build_face(int f, uint32_t white, uint32_t rock) {
  const FaceDef& fd = FACE[f];
  const float r = fd.eye_r;
  const Vec3 er = surface(f, fd.eye) * 0.96f, el = surface(f, v3(-fd.eye.x, fd.eye.y, fd.eye.z)) * 0.96f;
  FaceAt& fa = FA[f];
  fa.eyes = (er + el) * 0.5f;
  fa.eye = er - fa.eyes;
  fa.brow = surface(f, fd.brow);
  fa.mouth = surface(f, fd.mouth);
  for (int part = 0; part < 3; ++part) {
    begin();
    if (part == 2) unlit(true);
    for (int s = -1; s <= 1; s += 2) {
      const Vec3 c = v3(fa.eye.x * (float)s, fa.eye.y, fa.eye.z);
      const Xform rot = facing(v3(fd.eye.x * (float)s, fd.eye.y, fd.eye.z));
      if (part == 0) {
        ell_rot(c, v3(r, r * 1.12f, r * 0.62f), rot, white, 7, 4);
      } else if (part == 1) {
        ell_rot(c + xf_point(rot, v3(0.0f, -r * 0.08f, r * 0.4f)), v3(r * 0.48f, r * 0.56f, r * 0.3f), rot, PUPIL, 6, 3);
        const Vec3 hi = c + xf_point(rot, v3(-r * 0.16f, r * 0.12f, r * 0.64f));
        shine(hi.x, hi.y, hi.z, r * 0.15f);
      } else {
        ell_rot(c + xf_point(rot, v3(0.0f, -r * 0.05f, r * 0.4f)), v3(r * 0.62f, r * 0.62f, r * 0.32f), rot, FIRE_RED, 6, 3);
        ell_rot(c + xf_point(rot, v3(0.0f, -r * 0.05f, r * 0.6f)), v3(r * 0.26f, r * 0.3f, r * 0.14f), rot, FIRE_GOLD, 5, 2);
      }
    }
    if (part == 0) outline(0.035f);
    if (part == 2) unlit(false);
    end(part == 0 ? &MV.whites[f] : (part == 1 ? &MV.pupils[f] : &MV.mad[f]));
  }
  for (int s = 0; s < 2; ++s) {                         // a ridge of rock over each eye, its inner end a little lower
    const float side = s ? 1.0f : -1.0f;
    begin();
    const Xform rot = xf_mul(facing(v3(fd.brow.x * side, fd.brow.y, fd.brow.z)), xf_rot_z(side * 0.18f));
    ell_rot(v3(0, 0, 0), v3(r * 1.15f, r * 0.28f, r * 0.34f), rot, rock, 6, 3);
    outline(0.035f);
    end(&MV.brow[f][s]);
  }
}

}  // namespace

void build_moons(void) {
  // Phobos: a potato longer from side to side, craters on its top, its back and its sides, a few lumps,
  // Stickney low on its face (the mouth), the eyes above it where the rock is smooth.
  begin();
  rock_body(marte::FORM_FOBOS, 0x8A7F74, 0x72675E, 0xA2978A, 0x564C45);
  outline(0.05f);
  end(&MV.body[marte::FORM_FOBOS]);
  build_face(marte::FORM_FOBOS, 0xFFFDF4, 0x4E443D);
  {
    const Xform rot = facing(FACE[marte::FORM_FOBOS].mouth);
    begin();                                            // the inside of Stickney: dark, deep
    unlit(true);
    ell_rot(v3(0, 0, 0), v3(0.62f, 0.34f, 0.12f), rot, INSIDE, 8, 3);
    unlit(false);
    end(&MV.mouth[marte::FORM_FOBOS]);
    begin();                                            // three stony teeth on its upper rim, pointing down into it
    for (int k = -1; k <= 1; ++k) {
      const Vec3 base = surface(marte::FORM_FOBOS, v3(0.22f * (float)k, 0.36f - 0.04f * (float)(k * k), 1.0f)) * 0.98f;
      cone(base, FA[marte::FORM_FOBOS].mouth - base + v3(0.0f, 0.0f, 0.25f), 0.09f, 0.26f, TOOTH, 4);
    }
    outline(0.025f);
    end(&MV.teeth);
  }
  // Deimos: a small potato, smoother, three shallow craters and soft lumps; its face takes more of it.
  begin();
  rock_body(marte::FORM_DEIMOS, 0xC4B6A0, 0xAC9E88, 0xD8CCB8, 0x8C7E6A);
  outline(0.04f);
  end(&MV.body[marte::FORM_DEIMOS]);
  build_face(marte::FORM_DEIMOS, 0xFFFFFF, 0x847462);
  begin();                                              // a small grumpy mouth
  unlit(true);
  ell_rot(v3(0, 0, 0), v3(0.22f, 0.07f, 0.07f), facing(FACE[marte::FORM_DEIMOS].mouth), INSIDE, 8, 3);
  unlit(false);
  end(&MV.mouth[marte::FORM_DEIMOS]);
  // The eclipse: its shadow, its reddish edge, the ring of light around the moon above.
  flat(&MV.umbra, 0.0f, 1.0f, 24, 0x2A1C1A, 0.012f);
  flat(&MV.umbra_rim, 0.93f, 1.0f, 32, 0x7A3424, 0.014f);
  begin();
  unlit(true);
  mb_ring(&B, v3(0, 0, 0), 1.0f, 1.18f, 24, 0xFFD27A);
  mb_ring(&B, v3(0, 0.01f, 0), 1.18f, 1.3f, 24, 0xFF8A3A);
  unlit(false);
  end(&MV.corona);
  flat(&MV.shade, 0.0f, 1.0f, 18, 0x3E2822, 0.02f);
  flat(&MV.shade_rim, 0.84f, 1.0f, 18, 0x2A1813, 0.024f);
}

namespace {

// The pose of one moon: where its middle is, where it faces, how it is turned forwards (rolling, looking up
// or down) and around itself (spinning), its squash (up, sideways, forwards), its face.
struct MoonPose {
  Vec3 c;
  float yaw, roll, spin;
  float tall, wide, along;
  bool ground;                  // on the ground (squashed from its base)
  float blink;                  // 1 open, 0 shut
  float frown;                  // 0 calm, 1 furious
  float mouth;                  // 0 shut, 1 wide open
  float look_x, look_y;         // where the pupils look (-1..1)
  bool mad;                     // the eyes burn
  float shake;
  float sink, shrink;           // beaten: into the ground, smaller
  float size;                   // 1 down, marte::SKY_SCALE far up in the sky
};

float clamp1(float x) { return clampf(x, -1.0f, 1.0f); }

// Blinking from the drawing's clock, each moon on its own: shut for 6 frames about every 3 seconds.
float blink_of(float tick, int form) {
  const int t = ((int)tick + form * 97) % 190;
  return t < 6 ? fabsf((float)t - 2.5f) / 2.5f : 1.0f;
}

bool has_target(const Game& g, const Boss& b) { return b.target >= 0 && b.target < MAX_PLAYERS && g.pl[b.target].active; }

// The pupils towards the hero the boss is after, seen from the moon at c facing yaw.
void look_at(const Game& g, const Boss& b, Vec3 c, float yaw, MoonPose* p) {
  if (!has_target(g, b)) return;
  const Vec3 t = g.pl[b.target].pos;
  p->look_x = clamp1(d_wrap_pi(yaw_of(t.x - c.x, t.z - c.z) - yaw) * 0.9f);
  p->look_y = clamp1(-0.3f - 0.08f * (c.y - 1.0f));
}

MoonPose base_pose(const Game& g, const Boss& b, int form) {
  MoonPose p;
  p.c = v3(0, 0, 0);
  p.yaw = b.face;
  p.roll = p.spin = 0.0f;
  p.tall = p.wide = p.along = 1.0f;
  p.ground = false;
  p.blink = blink_of((float)g.tick, form);
  p.frown = 0.25f + 0.3f * (float)(b.stage < 0 ? 0 : (b.stage > 2 ? 2 : b.stage));
  p.mouth = 0.0f;
  p.look_x = p.look_y = 0.0f;
  p.mad = b.stage >= 2;
  p.shake = 0.0f;
  p.sink = p.shrink = 0.0f;
  p.size = 1.0f;
  return p;
}

// The moon down on the ground at its place, squashed by Boss::sq from its base.
void on_ground(const Boss& b, int form, MoonPose* p) {
  const float sq = 1.0f + b.sq;
  p->tall = sq;
  p->wide = p->along = 1.0f / sqrtf(sq);
  p->c = v3(b.pos.x, MOON_R[form] * 0.95f * sq, b.pos.z);
  p->ground = true;
}

// The moon down, alive, doing its move.
MoonPose pose_down(const Game& g, const Boss& b, int form) {
  MoonPose p = base_pose(g, b, form);
  on_ground(b, form, &p);
  const float r = MOON_R[form], tk = (float)g.tick, t = (float)b.act_t, wind = (float)(b.wind > 0 ? b.wind : 1);
  switch (b.act) {
    case marte::FD_ROLL:
      if (t < wind) {                               // rocking, harder and harder, then leaning back
        p.roll = 0.13f * d_sin(t * 0.45f) * span(t, 0.0f, wind * 0.6f) - 0.38f * span(t, wind - 14.0f, wind);
        p.frown += 0.35f;
        p.shake = 0.02f * span(t, wind * 0.5f, wind);
      } else {
        p.roll = b.phase;
        p.mouth = 0.35f;
        p.along *= 1.06f;
      }
      break;
    case marte::FD_JUMP: {                          // crouched, a somersault in the air from check to aim
      const float u = clampf((t / wind - 1.0f / 3.0f) * 1.5f, 0.0f, 1.0f);
      if (u > 0.0f) {
        const Vec3 q = b.check + (b.aim - b.check) * u;
        p.c = v3(q.x, r * 0.95f + JUMP_H * 4.0f * u * (1.0f - u), q.z);
        p.ground = false;
        p.roll = D_TWO_PI * smooth01(u);
        if (dist2d(b.aim, b.check) > 0.1f) p.yaw = yaw_of(b.aim.x - b.check.x, b.aim.z - b.check.z);
        p.tall = 1.08f;
        p.wide = p.along = 0.96f;
        p.mouth = 0.6f;
      } else {
        p.frown += 0.3f;
        p.look_y = -0.6f;
      }
      break;
    }
    case marte::FD_DASH: {
      const float td = (float)(b.act_t - b.end_t);
      p.yaw = b.act_yaw;
      p.frown = 1.0f;
      if (td < wind) {                              // crouched on its lane, trembling, glaring
        p.roll = d_wrap_pi(b.phase) * (1.0f - span(td, 0.0f, 12.0f));
        p.shake = 0.03f * span(td, wind * 0.4f, wind);
        p.tall *= 1.0f - 0.12f * span(td, 0.0f, wind);
        p.wide *= 1.0f + 0.06f * span(td, 0.0f, wind);
        p.c.y = r * 0.95f * p.tall;
      } else {                                      // tumbling along it, stretched
        p.roll = b.phase;
        p.along = 1.22f;
        p.wide = p.tall = 0.9f;
        p.c.y = r * 0.95f * 0.9f;
      }
      break;
    }
    case marte::FD_RING: {                          // spinning faster and faster, then slowing down
      const float s = fminf(t, wind);
      p.spin = 0.0028f * s * s * s / wind;
      if (t > wind) p.spin += 0.0084f * wind * wind * (t - wind) * fmaxf(0.0f, 1.0f - (t - wind) / 80.0f);
      p.mouth = 0.8f * span(t, wind - 10.0f, wind) * (1.0f - span(t, wind + 10.0f, wind + 40.0f));
      p.frown = 0.9f;
      if (t < wind) p.blink = 0.35f;                // eyes screwed up while it spins
      p.shake = t < wind ? 0.025f * span(t, wind * 0.5f, wind) : 0.0f;
      break;
    }
    case marte::FD_REST:
      p.roll = d_wrap_pi(b.phase) * (1.0f - span(t, 0.0f, 16.0f));   // after a roll or a dash: back upright
      p.tall *= 1.0f + 0.015f * d_sin(tk * 0.07f + (float)form);    // breathing
      break;
    case marte::FD_ROAR: {                          // the eclipse: it rises a little and roars, shaking
      const float a = (float)marte::ROAR_ALIGN, z = (float)marte::ROAR_BACK;
      const float up = span(t, 0.0f, a) * (1.0f - span(t, z, z + 14.0f));
      p.c.y += 1.1f * up;
      p.ground = up < 0.05f;
      p.mad = true;
      p.frown = 1.0f;
      p.mouth = span(t, a - 6.0f, a) * (1.0f - span(t, z - 10.0f, z));
      p.shake = 0.05f * up;
      p.roll = -0.25f * up;                         // looking up at the other one
      break;
    }
    default:
      break;
  }
  if (b.act != marte::FD_DASH && b.act != marte::FD_ROAR && b.act != marte::FD_JUMP) look_at(g, b, p.c, p.yaw, &p);
  if (b.hurt > 0) {                                 // hit: it squints and frowns
    p.blink = fminf(p.blink, 0.45f);
    p.frown = fmaxf(p.frown, 0.8f);
  }
  return p;
}

// The moon in the sky: at Boss::sky, smaller (far away), bobbing, turning a little, its face towards the camera
// and its eyes on the heroes; its mouth open for a moment at every meteorite it spits. In the eclipse, as it
// comes over the other one, as big as it (close), and smaller again going back (in the rest after it).
MoonPose pose_sky(const Game& g, const Boss& b, int form) {
  MoonPose p = base_pose(g, b, form);
  const float tk = (float)g.tick;
  p.c = b.sky + v3(0.0f, 0.15f * d_sin(tk * 0.05f + 1.0f), 0.0f);
  p.size = marte::SKY_SCALE;
  if (b.act == marte::FD_ROAR || b.act == marte::FD_REST)
    p.size += (1.0f - marte::SKY_SCALE) * (1.0f - span(dist2d(b.sky, b.pos), 0.5f, 3.0f));
  float to = 0.0f;
  if (has_target(g, b)) to = yaw_of(g.pl[b.target].pos.x - p.c.x, g.pl[b.target].pos.z - p.c.z);
  p.yaw = 0.45f * d_wrap_pi(to) + 0.18f * d_sin(tk * 0.013f + (float)form);
  p.roll = SKY_ROLL;
  p.look_x = clamp1(d_wrap_pi(to - p.yaw) * 0.9f);
  p.look_y = -0.9f;
  for (int i = 0; i < MAX_SHOTS; ++i) {
    const Shot& s = g.sh[i];
    if (s.alive && s.kind == SK_METEOR && s.owner == -2 && s.life < 16) p.mouth = fmaxf(p.mouth, 1.0f - (float)s.life / 16.0f);
  }
  if (b.act == marte::FD_ROAR) {
    const float t = (float)b.act_t, a = (float)marte::ROAR_ALIGN, z = (float)marte::ROAR_BACK;
    p.mad = true;
    p.frown = 1.0f;
    p.yaw *= 1.0f - span(t, 0.0f, a);
    p.mouth = fmaxf(p.mouth, span(t, a - 6.0f, a) * (1.0f - span(t, z - 10.0f, z)));
    p.shake = 0.05f * span(t, a - 10.0f, a) * (1.0f - span(t, z, z + 10.0f));
  }
  return p;
}

// The change: the moon down flies up from where it was to the sky in the first half, the other one falls
// from the sky onto its circle in the second (Boss::form is already the falling one then).
MoonPose pose_switch(const Game& g, const Boss& b, int form) {
  if (form != b.form) return pose_sky(g, b, form);
  const float u = b.wind > 0 ? clampf((float)b.act_t / (float)b.wind, 0.0f, 1.0f) : 1.0f;
  MoonPose p = base_pose(g, b, form);
  const float r = MOON_R[form];
  const Vec3 low = u < 0.5f ? v3(b.check.x, r * 0.95f, b.check.z) : v3(b.aim.x, r * 0.95f, b.aim.z);
  if (u < 0.5f) {                                   // up, turning over once, smaller and smaller
    const float f = smooth01(u * 2.0f);
    p.c = low + (b.sky - low) * f;
    p.roll = SKY_ROLL * f + D_TWO_PI * f;
    p.tall = 1.0f + 0.15f * d_sin(f * D_PI);
    p.mouth = 0.4f;
    p.size = 1.0f + (marte::SKY_SCALE - 1.0f) * f;
  } else {                                          // down, faster and faster, bigger and bigger
    const float f = (u - 0.5f) * 2.0f, ff = f * f;
    p.c = b.sky + (low - b.sky) * ff;
    p.roll = SKY_ROLL * (1.0f - ff);
    p.size = marte::SKY_SCALE + (1.0f - marte::SKY_SCALE) * ff;
    p.yaw = b.face;
    p.mouth = 0.7f;
    p.look_y = -0.8f;
    p.tall = 1.0f + 0.12f * f;
    p.wide = p.along = 1.0f - 0.05f * f;
  }
  return p;
}

// Beaten: the moon in the sky falls next to the other one, both shake and crumble into the ground.
MoonPose pose_dead(const Game& g, const Boss& b, int form) {
  MoonPose p = base_pose(g, b, form);
  const float t = (float)b.dead_t, r = MOON_R[form];
  if (form == b.form) {
    on_ground(b, form, &p);
  } else {
    const Vec3 side = dir_yaw(b.face + D_HALF_PI) * (MOON_R[0] + MOON_R[1] + 0.3f);
    const Vec3 land = v3(b.pos.x + side.x, r * 0.95f, b.pos.z + side.z);
    const float f = clampf(t / 26.0f, 0.0f, 1.0f);
    p.c = b.sky + (land - b.sky) * (f * f);
    p.ground = f >= 1.0f;
    p.roll = SKY_ROLL * (1.0f - f) + 2.0f * f;
    p.size = marte::SKY_SCALE + (1.0f - marte::SKY_SCALE) * f;
    if (t > 26.0f && t < 36.0f) {                   // the thud
      p.tall = 1.0f - 0.2f * d_sin((t - 26.0f) / 10.0f * D_PI);
      p.wide = p.along = 1.0f / sqrtf(p.tall);
    }
  }
  p.blink = t < 30.0f ? 1.0f : 0.15f;              // eyes screwed up
  p.frown = 0.0f;
  p.mouth = t < 40.0f ? 1.0f : 0.5f;
  p.mad = false;
  p.look_x = p.look_y = 0.0f;
  p.shake = 0.04f * span(t, 20.0f, 40.0f);
  p.sink = 2.2f * r * span(t, 44.0f, 96.0f);
  p.shrink = 0.25f * span(t, 40.0f, 90.0f);
  return p;
}

// One moon in its pose: the body, the face (the whites, the pupils or the burning eyes, the brows, the
// mouth), its shadow on the ground (smaller the higher it is). Returns where its middle is drawn.
Vec3 draw_moon(const Game& g, int form, const MoonPose& p, uint8_t flash, uint8_t dim) {
  const float r = MOON_R[form], tk = (float)g.tick, k = (1.0f - p.shrink) * p.size;
  Vec3 c = p.c;
  if (p.ground) c.y = r * 0.95f * p.tall * k;
  c.y -= p.sink;
  if (p.shake > 0.0f) c = c + v3(p.shake * d_sin(tk * 2.1f + (float)form), 0.0f, p.shake * d_sin(tk * 1.7f + 1.0f));
  const Xform turn = xf_mul(xf_rot_x(p.roll), xf_rot_y(p.spin));
  const Xform root = xf_mul(at(c, p.yaw), xf_mul(xf_scale(p.wide * k, p.tall * k, p.along * k), turn));
  push(&MV.body[form], root, flash, dim);
  const FaceDef& fd = FACE[form];
  const FaceAt& fa = FA[form];
  const Xform eyes = xf_mul(root, xf_translate(fa.eyes));
  const float bl = clampf(p.blink, 0.06f, 1.0f);
  push(&MV.whites[form], xf_mul(eyes, xf_scale(1.0f, bl, 1.0f)), flash, dim);
  if (bl > 0.3f) {
    if (p.mad) {
      push(&MV.mad[form], xf_mul(eyes, xf_scale(1.0f, bl, 1.0f)));
    } else {
      const float px = fd.eye_r * 0.32f * p.look_x, py = fd.eye_r * 0.3f * p.look_y;
      const float ps = 1.0f - 0.25f * clampf(p.frown - 0.5f, 0.0f, 1.0f);   // furious: smaller pupils
      push(&MV.pupils[form], xf_mul(eyes, xf_mul(xf_translate(v3(px, py, 0.0f)), xf_scale(ps, bl * ps, 1.0f))), flash, dim);
    }
  }
  const float fr = clampf(p.frown, 0.0f, 1.0f);
  for (int s = 0; s < 2; ++s) {                     // the brows: lower and turned at their inner end when it frowns
    const float side = s ? 1.0f : -1.0f;
    const Vec3 b = v3(fa.brow.x * side, fa.brow.y - fd.eye_r * 0.35f * fr, fa.brow.z);
    push(&MV.brow[form][s], xf_mul(root, xf_mul(xf_translate(b), xf_rot_z(side * 0.5f * fr))), flash, dim);
  }
  const float mo = clampf(p.mouth, 0.0f, 1.0f);
  if (form == marte::FORM_FOBOS) {                  // Stickney opens wider and deeper; the teeth go up
    const Xform open = xf_mul(xf_translate(fa.mouth * (1.0f + 0.02f - 0.05f * mo)), xf_scale(1.0f + 0.3f * mo, 1.0f + 1.2f * mo, 1.0f));
    push(&MV.mouth[form], xf_mul(root, open), 0, dim);
    push(&MV.teeth, xf_mul(root, xf_translate(v3(0.0f, 0.12f * mo, 0.0f))), flash, dim);
  } else {                                          // shut it is a grumpy line, open an "O"
    const Xform open = xf_mul(xf_translate(fa.mouth * 0.99f), xf_scale(1.0f - 0.35f * mo, 0.55f + 2.6f * mo, 1.0f));
    push(&MV.mouth[form], xf_mul(root, open), 0, dim);
  }
  if (!shadow(g, 3)) return c;                      // (low details: no shadows)
  const float gy = ground_under(g, v3(c.x, 9.0f, c.z));
  const float hh = fmaxf(0.0f, c.y - r * k * 0.95f - gy);
  const float s = r * k * clampf(1.0f - 0.04f * hh, 0.66f, 1.0f) * (1.0f - clampf(p.sink / (1.6f * r), 0.0f, 1.0f));   // (sinking: it goes)
  if (s < 0.05f) return c;
  const Xform at_g = xf_mul(xf_translate(v3(c.x, gy, c.z)), xf_scale(s, 1.0f, s));
  push(&MV.shade, at_g);
  if (hh > 3.0f) push(&MV.shade_rim, at_g);         // high up: its shadow with an edge, where the meteorites come from
  return c;
}

}  // namespace

namespace {

// How far the eclipse is, from 0 to 1: full while the two moons are aligned.
float eclipse_of(const Boss& b) {
  if (!b.alive || b.act != marte::FD_ROAR) return 0.0f;
  const float t = (float)b.act_t, a = (float)marte::ROAR_ALIGN, z = (float)marte::ROAR_BACK;
  return span(t, a - 12.0f, a + 8.0f) * (1.0f - span(t, z - 6.0f, z + 14.0f));
}

}  // namespace

// The eclipse darkens the sky and the world (BossLook::gloom).
float moons_gloom(const Game& g, const Boss& b) { return eclipse_of(b); }

void draw_moons(const Game& g, const Boss& b, uint8_t flash, uint8_t dim) {
  const float tk = (float)g.tick;
  // The eclipse: while the two moons are aligned the shadow spreads on the ground under them, the moons
  // darken (their eyes burn), a ring of light around the one above, turned towards the camera; the sky and
  // the world darken (moons_gloom).
  const float ecl = eclipse_of(b);
  if (ecl > 0.01f) {
    const Xform u = xf_mul(xf_translate(v3(b.pos.x, 0.0f, b.pos.z)), xf_scale(UMBRA_R * ecl, 1.0f, UMBRA_R * ecl));
    push(&MV.umbra, u);
    push(&MV.umbra_rim, u);
  }
  const uint8_t dark = (uint8_t)fmaxf((float)dim, 150.0f * ecl);
  for (int form = 0; form < 2; ++form) {
    MoonPose p;
    if (!b.alive) p = pose_dead(g, b, form);
    else if (b.act == marte::FD_SWITCH) p = pose_switch(g, b, form);
    else p = form == b.form ? pose_down(g, b, form) : pose_sky(g, b, form);
    const Vec3 c = draw_moon(g, form, p, form == b.form ? flash : 0, dark);
    if (form != b.form && ecl > 0.01f) {
      const float s = MOON_R[form] * p.size * (1.0f + 0.06f * d_sin(tk * 0.4f)) * ecl;
      push(&MV.corona, xf_mul(xf_translate(c), xf_mul(xf_rot_x(D_HALF_PI - 0.98f), xf_scale(s, 1.0f, s))));
    }
  }
}

// --- shots -------------------------------------------------------------------------------------

// The meteorite: a lumpy dark red rock with glowing cracks (its trail of fire is drawn with it); the
// splinter: a sharp pale chip of Deimos, a faceted bipyramid along +Z.
void build_meteor(void) {
  begin();
  ell(0, 0, 0, 1.0f, 0.86f, 0.94f, 0x6A2E22, 7, 4);
  ell(0.42f, 0.28f, 0.2f, 0.6f, 0.52f, 0.58f, 0x86402A, 6, 3);
  ell(-0.38f, -0.2f, 0.3f, 0.6f, 0.5f, 0.54f, 0x5A261C, 6, 3);
  ell(0.1f, -0.3f, -0.42f, 0.58f, 0.5f, 0.52f, 0x7A3826, 6, 3);
  outline(0.07f);
  unlit(true);
  ell(0.5f, 0.55f, 0.42f, 0.22f, 0.06f, 0.18f, 0xFFB03A, 4, 2);
  ell(-0.55f, 0.32f, -0.4f, 0.2f, 0.05f, 0.16f, 0xFF7A2A, 4, 2);
  ell(0.15f, -0.1f, 0.92f, 0.16f, 0.16f, 0.05f, 0xFFB03A, 4, 2);
  ell(-0.2f, 0.75f, -0.1f, 0.18f, 0.05f, 0.14f, 0xFFD04A, 4, 2);
  unlit(false);
  skip_outline();
  end(&MV.meteor);
  begin();
  const int tip = mb_vert(&B, v3(0, 0, 0.44f)), tail = mb_vert(&B, v3(0, 0, -0.2f));
  int ring[4];
  for (int k = 0; k < 4; ++k) {
    const float a = D_HALF_PI * (float)k + 0.4f;
    ring[k] = mb_vert(&B, v3(d_cos(a) * ((k & 1) ? 0.085f : 0.12f), d_sin(a) * 0.1f, 0.04f));
  }
  for (int k = 0; k < 4; ++k) {
    const int k1 = (k + 1) & 3;
    tri_from(tip, ring[k], ring[k1], v3(0, 0, 0.05f), (k & 1) ? 0xEDE6DA : 0xCABFAC);
    tri_from(tail, ring[k1], ring[k], v3(0, 0, 0.0f), (k & 1) ? 0xB2A692 : 0x9A8E7C);
  }
  outline(0.025f);
  end(&MV.splinter);
}

void draw_meteor(const Game& g, const Shot& s) {
  const float k = METEOR_DRAW_K * s.r, spin = (float)s.life * 0.15f;
  push(&MV.meteor, xf_mul(at(s.pos, s.yaw + spin), xf_mul(xf_rot_x(spin * 1.2f), xf_scale(k, k, k))));
  const float l = length(s.vel);
  if (l > 0.1f) {                                     // the trail of fire behind it, longer the faster it falls
    const Vec3 back = s.vel * (-1.0f / l);
    const float stretch = clampf(l / 12.0f, 0.5f, 1.6f);
    static const int COL[4] = { PC_GOLD, PC_FIRE, PC_FIRE, PC_RED };
    for (int t = 0; t < 4; ++t) {
      const float gs = (1.5f - 0.3f * (float)t) * k * 1.9f;
      push(&M.glow[COL[t]], scaled(at(s.pos + back * ((0.35f + 0.5f * (float)t) * k * stretch), (float)s.life * 0.3f), gs, gs, gs));
    }
  }
  if (!shadow(g, 0)) return;                          // (low details: no shadows)
  const float gy = ground_under(g, v3(s.pos.x, 9.0f, s.pos.z));
  const float sh = clampf(1.0f - (s.pos.y - gy) / 12.0f, 0.45f, 1.0f) * 0.7f * k;
  push(&MV.shade, xf_mul(xf_translate(v3(s.pos.x, gy + 0.004f, s.pos.z)), xf_scale(sh, 1.0f, sh)));
}

void draw_splinter(const Game& g, const Shot& s) {
  push(&MV.splinter, xf_mul(at(s.pos, s.yaw), xf_mul(xf_rot_z((float)s.life * 0.35f), xf_scale(1.5f, 1.5f, 1.5f))));
  push(&M.glow[PC_STONE], scaled(at(s.pos - dir_yaw(s.yaw) * 0.5f, 0.0f), 1.2f, 1.2f, 1.2f));   // a little dust behind it
  if (!shadow(g, 0)) return;                          // (low details: no shadows)
  const float gy = ground_under(g, v3(s.pos.x, 2.0f, s.pos.z));
  push(&MV.shade, xf_mul(xf_translate(v3(s.pos.x, gy + 0.004f, s.pos.z)), xf_scale(0.24f, 1.0f, 0.24f)));
}

}  // namespace look

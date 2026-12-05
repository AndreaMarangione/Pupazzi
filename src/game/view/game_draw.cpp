// Drawing: scene objects with their animations, camera and the game HUD.
#include "game/sim/game_int.h"
#include "game/view/view.h"
#include "game/view/models.h"
#include "game/sim/maps.h"
#include "platform/plat.h"
#include "platform/sysinfo.h"
#include "engine/ui.h"
#include <stdio.h>
#include <string.h>


namespace {

enum { MAX_ITEMS = 3072 };
const int HELP_FLASH = 150;    // the capsule has just called for help: light steadily on
DrawItem g_items[MAX_ITEMS];
int g_n;
Vec3 g_view;          // center of the framing: far objects are not even sent to the renderer
const LevelMeshes* g_lm;   // geometry of the map of the view being drawn
bool g_low;           // (0.5.6) low details: no shadows, no distant landscape, half the particles

void push(const Mesh* m, const Xform& xf, uint8_t flash = 0, uint8_t dim = 0, uint32_t flags = 0) {
  if (g_n >= MAX_ITEMS || !m || !m->nt) return;
  DrawItem& it = g_items[g_n++];
  it.mesh = m;
  it.xf = xf;
  it.flags = flags;
  it.flash = flash;
  it.dim = dim;
}

Xform at(float x, float y, float z, float yaw) { return xf_mul(xf_translate(v3(x, y, z)), xf_rot_y(yaw)); }
Xform at(Vec3 p, float yaw) { return at(p.x, p.y, p.z, yaw); }
Xform part(const Xform& root, float x, float y, float z, float pitch) {
  return xf_mul(root, xf_mul(xf_translate(v3(x, y, z)), xf_rot_x(pitch)));
}
Xform scaled(const Xform& x, float sx, float sy, float sz) { return xf_mul(x, xf_scale(sx, sy, sz)); }
Xform ground_at(Vec3 p, float s) { return xf_mul(xf_translate(p), xf_scale(s, 1.0f, s)); }

// Rough culling of the moving objects far from the framing (then the renderers cull the ones
// outside the field of view): a rectangle around the framed point that contains the ground
// visible with the play camera at distance d (v.cull_*, from view_camera; at the pitch of 0.98:
// sideways about 0.93 d, towards the camera 0.45 d, at the far end 0.86 d, at 21 m 19.5 - 9.2 - 18.1).
bool near_view(const View& v, const Game& g, Vec3 p, float margin) {
  const float d = fmaxf(v.cam_dist, 17.0f);
  return fabsf(p.x - g_view.x) < v.cull_x * d + margin && p.z - g_view.z < v.cull_s * d + margin && g_view.z - p.z < v.cull_n * d + margin;
}

float ground_under(const Game& g, Vec3 p) { return level_ground(&g.L, p.x, p.z, p.y, PL_STEP); }

// Disc shadow of size k (small, medium, large, boss) in the tone of the map's ground: grass,
// sand or stone, chosen once per map from the average color of the floor. None with low details.
const Mesh* shadow(const Game& g, int k) {
  if (g_low) return 0;
  static uint32_t seen = 0;
  static int tone = -1;
  if (g_lm->nchunks > 0 && g_lm->chunk[0].id != seen) {
    seen = g_lm->chunk[0].id;
    float r = 0.0f, gr = 0.0f, bl = 0.0f, n = 0.0f;
    for (int c = 0; c < g_lm->nchunks; ++c) {
      const Mesh& m = g_lm->chunk[c];
      for (int i = 0; i < m.nt; ++i) {
        const MeshTri& t = m.t[i];
        if (t.n.y < 0.95f || fabsf(m.v[t.a].y) > 0.05f) continue;
        r += (float)t.r; gr += (float)t.g; bl += (float)t.bl; n += 1.0f;
      }
    }
    tone = -1;
    if (n > 0.0f && gr < r * 1.05f) tone = r > bl * 1.35f ? 0 : 1;   // not green: sand (warm) or stone
  }
  return tone < 0 ? &M.shadow[k] : &M.shadow_tone[tone][k];
}

// --- characters -------------------------------------------------------------------------

struct Anim {
  float sq;           // squash & stretch
  float swing;        // walk (-1..1)
  float recoil;       // attack with the right arm (0..1)
  bool air;           // in the air
  bool both;          // both arms forward (Zolfo spitting fire)
  bool aim;           // aim or burst in progress: whoever has the weapon in the arm (Astro) keeps it pointed
  float cheer;        // arms up (victory, 0..1)
  float down;         // down (0..1)
  float t;            // time of the parts that move by themselves (flame, antennae, ear)
  uint8_t flash, dim;
};

// Part that moves by itself (CharMesh.fx), around its pivot: Zolfo's flame flickers, Marzio's
// antennae bounce, Mochi's folded ear bobs.
Xform fx_motion(int ch, const CharMesh& c, const Anim& a) {
  float rz, rx, sy = 1.0f, sxz = 1.0f;
  switch (ch) {
    case CH_ZOLFO: {
      const float f = d_sin(a.t * 2.3f) + 0.5f * d_sin(a.t * 5.3f + 1.0f);
      sy = 1.0f + 0.06f * f;
      sxz = 1.0f - 0.03f * f;
      rz = 0.07f * d_sin(a.t * 1.3f);
      rx = -0.05f * d_sin(a.t * 0.9f + 0.5f) - 0.12f * fabsf(a.swing);
      break;
    }
    case CH_MARZIO:
      rz = 0.1f * d_sin(a.t * 1.9f);
      rx = 0.1f * d_sin(a.t * 1.3f) + 0.22f * a.swing;
      break;
    default:
      rz = 0.16f * d_sin(a.t * 1.4f) + 0.25f * a.swing;
      rx = 0.12f * d_sin(a.t * 0.9f);
      break;
  }
  if (a.air) rx -= 0.35f;
  const Vec3 p = c.fx_at;
  return xf_mul(xf_translate(p), xf_mul(xf_rot_z(rz), xf_mul(xf_rot_x(rx), xf_mul(xf_scale(sxz, sy, sxz), xf_translate(p * -1.0f)))));
}

// Draws a character; in tip[0] and tip[1] it puts where the shots of the two arms start (muzzle
// of Astro's shotgun, or the hand), for the flashes.
void draw_char(int ch, int col, Vec3 pos, float yaw, const Anim& a, Vec3* tip = 0) {
  const CharMesh& c = M.ch[ch];
  const float sy = 1.0f + a.sq, sxz = 1.0f - 0.5f * a.sq;
  Xform root;
  if (a.down > 0.0f) {
    root = xf_mul(xf_mul(xf_translate(pos + v3(0, 0.28f * a.down, 0)), xf_rot_y(yaw)), xf_rot_x(-D_HALF_PI * a.down));
  } else {
    root = scaled(at(pos, yaw), sxz, sy, sxz);
  }
  push(&c.body, root, a.flash, a.dim);
  push(&c.accent[col], root, a.flash, a.dim);
  if (c.fx.nt) push(&c.fx, xf_mul(root, fx_motion(ch, c, a)), a.flash, a.dim);
  float arm_r, arm_l, leg_l, leg_r;
  if (a.down > 0.0f) {
    arm_r = -2.4f; arm_l = -2.6f; leg_l = 0.25f; leg_r = -0.2f;
  } else if (a.air) {
    arm_r = arm_l = -2.5f; leg_l = 0.45f; leg_r = -0.3f;
  } else {
    arm_l = a.swing * 0.9f;
    arm_r = c.rest_r - a.swing * c.swing_r;
    leg_l = -a.swing;
    leg_r = a.swing;
  }
  if (a.aim && c.rest_r < 0.0f && a.down <= 0.0f) arm_r = -D_HALF_PI;   // shotgun pointed
  if (a.recoil > 0.0f) arm_r = -D_HALF_PI - 0.5f * a.recoil;
  if (a.both) arm_r = arm_l = -D_HALF_PI;
  if (a.cheer > 0.0f) {
    arm_r = lerpf(arm_r, -2.9f, a.cheer);
    arm_l = lerpf(arm_l, -2.9f, a.cheer);
  }
  const Xform xr = part(root, c.sh_x, c.sh_y, 0.0f, arm_r), xl = part(root, -c.sh_x, c.sh_y, 0.0f, arm_l);
  push(&c.arm_r, xr, a.flash, a.dim);
  push(&c.arm_l, xl, a.flash, a.dim);
  push(&c.leg, part(root, -c.hip_x, c.hip_y, 0.0f, leg_l), a.flash, a.dim);
  push(&c.leg, part(root, c.hip_x, c.hip_y, 0.0f, leg_r), a.flash, a.dim);
  if (tip) {
    tip[0] = xf_point(xr, c.tip);
    tip[1] = xf_point(xl, v3(-c.tip.x, c.tip.y, c.tip.z));
  }
  // Dry ice smoking at Marzio's feet, sparks rising from Zolfo's flame.
  if (a.down <= 0.0f && (ch == CH_MARZIO || ch == CH_ZOLFO)) {
    for (int k = 0; k < 2; ++k) {
      const float u = a.t * 0.06f + 0.5f * (float)k, f = u - floorf(u);
      if (ch == CH_MARZIO) {
        const Vec3 q = xf_point(root, v3((k ? 0.2f : -0.22f) + 0.08f * f, 0.12f + 0.45f * f, (k ? -0.1f : 0.12f)));
        const float s = 1.3f * (1.0f - f) + 0.3f;
        push(&M.glow[PC_SNOW], scaled(at(q, 0.0f), s, s * 0.8f, s));
      } else {
        const Vec3 q = xf_point(root, v3((k ? 0.12f : -0.1f) + 0.06f * d_sin(f * 9.0f), 1.35f + 0.55f * f, -0.05f));
        const float s = 0.45f * (1.0f - f) + 0.1f;
        push(&M.glow[f < 0.5f ? PC_SULFUR : PC_FIRE], scaled(at(q, 0.0f), s, s, s));
      }
    }
  }
}

void push_aim(const Game& g, int i) {
  const Player& p = g.pl[i];
  const CharDef& cd = CHARS[p.ch];
  const float y = p.pos.y + 0.02f, range = pl_range(p);   // LUNGA GITTATA: the strip is as long as the shot's range
  auto dashes = [&](float yaw, float from, float to) {
    const Vec3 d = dir_yaw(yaw);
    for (float s = from; s < to - 0.15f; s += 0.6f) push(&M.aim_dash[i], at(p.pos.x + d.x * s, y, p.pos.z + d.z * s, yaw));
  };
  if (cd.aim == AIM_FAN) {
    dashes(p.aim_yaw - cd.aim_w * 0.5f, 0.5f, range);
    dashes(p.aim_yaw + cd.aim_w * 0.5f, 0.5f, range);
  } else {
    dashes(p.aim_yaw, 0.6f, range);
  }
  if (p.charge < pl_special_cost(p)) return;
  // Charged special: where it lands.
  // With the level cards (0.6): the ring of GRANDE BALZO and of GRANDE TEMPESTA is wider.
  if (cd.aim_sp == AIM_LOB) {
    const float dist = fmaxf(p.ch == CH_MOCHI ? 1.5f : 2.0f, p.aim_k * cd.sp_range), w = pl_sp_w(p);
    const Vec3 t = p.pos + dir_yaw(p.aim_yaw) * dist;
    push(&M.aim_ring[3], xf_mul(xf_translate(v3(t.x, ground_under(g, v3(t.x, 9.0f, t.z)) , t.z)), xf_scale(w, 1.0f, w)));
  } else if (cd.aim_sp == AIM_AREA) {
    const float r = pl_sp_range(p);
    push(&M.aim_ring[3], xf_mul(xf_translate(v3(p.pos.x, y, p.pos.z)), xf_scale(r, 1.0f, r)));
  }
}

void push_player(const View& v, const Game& g, int i) {
  const Player& p = g.pl[i];
  if (!p.active || (p.out && p.down >= OUT_VANISH)) return;   // out of lives: vanished in a puff
  Anim a;
  memset(&a, 0, sizeof(a));
  if (!p.alive) {
    a.down = clampf((float)p.down / 12.0f, 0.0f, 1.0f);
    a.dim = 150;
    a.t = (float)g.ui_tick * 0.1f + (float)i * 1.7f;
    draw_char(p.ch, i, p.pos, p.yaw, a);
    return;
  }
  a.t = (float)g.ui_tick * 0.1f + (float)i * 1.7f;
  if (p.hurt > 0) a.flash = 170;
  else if (p.invuln > 0 && ((g.ui_tick >> 2) & 1u)) a.flash = 110;
  a.sq = p.sq + 0.015f * d_sin((float)g.ui_tick * 0.1f + (float)i);
  a.swing = d_sin(p.phase) * p.amp;
  a.air = !p.grounded;
  a.recoil = (float)p.recoil / 8.0f;
  a.both = p.flame_t > 0;
  a.aim = (p.aiming && !p.frozen) || p.burst_left > 0 || p.aim_hold > 0;
  if (g.screen == SC_PLAY && g.phase == PH_MAP_DONE) a.cheer = 1.0f;
  const float bob = p.grounded ? 0.03f * fabsf(a.swing) : 0.0f;
  Vec3 tip[2];
  draw_char(p.ch, i, p.pos + v3(0, bob, 0), p.yaw, a, tip);
  const float gy = ground_under(g, p.pos);
  push(shadow(g, 0), xf_translate(v3(p.pos.x, gy, p.pos.z)));
  push(&M.ring[i], xf_translate(v3(p.pos.x, gy, p.pos.z)));
  if (p.shield) {
    // SCUDO: a pulsing bubble in the player's color, that is a ring facing the camera around the
    // body and one crosswise at belly height.
    const float k = 1.1f + 0.06f * d_sin((float)g.ui_tick * 0.16f + (float)i * 1.3f);
    const Vec3 c = v3(p.pos.x, p.pos.y + 0.7f, p.pos.z);
    push(&M.ring_big[i], scaled(xf_mul(xf_translate(c), xf_rot_x(D_HALF_PI - v.cam_pitch)), k, k, k));
    push(&M.ring_big[i], scaled(xf_mul(at(c + v3(0, -0.15f, 0), (float)g.ui_tick * 0.04f), xf_rot_x(0.35f)), k * 1.05f, k, k * 1.05f));
  }
  // Crate power-ups (0.5.4): a ring in the power-up's color at the feet; VELOCITA' leaves a light
  // blue trail, FURIA has flames on the hands, INVINCIBILE a golden bubble. They blink in the last
  // 2 seconds.
  for (int k = 0; k < NPW_TIMED; ++k) {
    const int t = p.pw_t[k];
    if (t <= 0 || (t < PW_WARN && ((g.ui_tick >> 3) & 1u))) continue;
    const float pulse = 0.85f + 0.08f * d_sin((float)g.ui_tick * 0.25f + (float)k);
    push(&M.pw_ring[k], xf_mul(xf_translate(v3(p.pos.x, gy + 0.01f * (float)k, p.pos.z)), xf_scale(pulse, 1.0f, pulse)));
    if (k == PW_SPEED) {
      const float speed = sqrtf(p.vx * p.vx + p.vz * p.vz);
      if (speed > 0.5f)
        for (int j = 1; j <= 3; ++j) {
          const Vec3 q = p.pos + v3(-p.vx / speed * 0.35f * (float)j, 0.35f, -p.vz / speed * 0.35f * (float)j);
          const float s = 1.1f - 0.25f * (float)j;
          push(&M.glow[PC_ENERGY], scaled(at(q, 0.0f), s, s * 0.7f, s));
        }
    } else if (k == PW_FURY) {
      for (int h = 0; h < 2; ++h) {
        const float s = 1.0f + 0.3f * d_sin((float)g.ui_tick * 1.3f + (float)h * 2.1f);
        push(&M.glow[PC_FIRE], scaled(at(tip[h], 0.0f), s, s, s));
      }
    } else {
      const float s = 1.12f + 0.05f * d_sin((float)g.ui_tick * 0.2f);
      const Vec3 cc = v3(p.pos.x, p.pos.y + 0.7f, p.pos.z);
      push(&M.pw_ring[k], scaled(xf_mul(xf_translate(cc), xf_rot_x(D_HALF_PI - v.cam_pitch)), s, s, s));
      push(&M.pw_ring[k], scaled(xf_mul(at(cc + v3(0, -0.15f, 0), (float)g.ui_tick * 0.05f), xf_rot_x(0.35f)), s * 1.05f, s, s * 1.05f));
    }
  }
  if (p.aiming && !p.frozen) push_aim(g, i);
  if (p.blizzard_t > 0) {
    const float r = pl_sp_range(p);          // GRANDE TEMPESTA: wider
    const float k = p.blizzard_t > 20 ? 1.0f : (float)p.blizzard_t / 20.0f;
    push(&M.snow_ring, xf_mul(at(p.pos.x, gy, p.pos.z, (float)g.tick * 0.05f), xf_scale(r * k, 1.0f, r * k)));
  }
  if (p.leap_n > 0) {
    push(&M.aim_ring[i], xf_mul(xf_translate(v3(p.leap_b.x, p.leap_b.y + 0.02f, p.leap_b.z)), xf_scale(1.0f, 1.0f, 1.0f)));
  }
  // Shot flashes: at the shotgun's muzzle for every shot of Astro's burst (shots just fired), at
  // the hand for Mochi's shards and Marzio's ice, small flames on Zolfo's hands.
  switch (p.ch) {
    case CH_ASTRO:
      for (int k = 0; k < MAX_SHOTS; ++k) {
        const Shot& s = g.sh[k];
        if (s.alive && s.owner == i && s.kind == SK_BULLET && s.life <= 2) {
          const float f = s.life <= 1 ? 1.0f : 0.7f;
          push(&M.muzzle, scaled(at(tip[0], s.yaw), f, f, f));
        }
      }
      break;
    case CH_MOCHI:
    case CH_MARZIO:
      if (p.recoil > 4) {
        const float k = 1.4f + 0.3f * (float)(p.recoil - 4);
        push(&M.glow[p.ch == CH_MOCHI ? PC_MOON : PC_SNOW], scaled(at(tip[0], 0.0f), k, k, k));
      }
      break;
    default:
      if (p.flame_t > 0)
        for (int h = 0; h < 2; ++h) {
          const float k = 1.0f + 0.35f * d_sin((float)g.ui_tick * 1.7f + (float)h * 2.0f);
          push(&M.glow[PC_SULFUR], scaled(at(tip[h], 0.0f), k, k, k));
        }
      break;
  }
}

// --- monsters and boss ---------------------------------------------------------------

// Arm hanging from the pivot (x, y, z): first tilted sideways by roll (around Z, positive towards
// +X: outwards for the arm on the right, towards the body for the one on the left), then raised by
// pitch.
Xform limb(const Xform& root, float x, float y, float z, float pitch, float roll) {
  return xf_mul(root, xf_mul(xf_translate(v3(x, y, z)), xf_mul(xf_rot_x(pitch), xf_rot_z(roll))));
}
// Rotation around a point (coordinates of the piece).
Xform about(Vec3 p, const Xform& r) { return xf_mul(xf_translate(p), xf_mul(r, xf_translate(p * -1.0f))); }
float smooth01(float x) {
  x = clampf(x, 0.0f, 1.0f);
  return x * x * (3.0f - 2.0f * x);
}

// Top of the drawing of a monster on the ground (not the height of the rules, MONS: the scorpion's
// tail, the archer who is almost as tall as the warrior).
static float monster_draw_top(const Monster& m) {
  static const float TOP[MO_NTYPES] = { 1.1f, 1.7f, 0.6f, 2.15f };
  return m.pos.y + (m.elite ? TOP[m.type] * ELITE_SCALE : TOP[m.type]);
}

// Arm of two pieces with lengths a and b from the shoulder s to the hand h (moved closer if it is
// too far): the elbow, on the side of hint.
Vec3 elbow_ik(Vec3 s, Vec3* h, float a, float b, Vec3 hint) {
  Vec3 d = *h - s;
  float l = length(d);
  const float lmax = (a + b) * 0.995f;
  if (l > lmax) {
    d = d * (lmax / l);
    l = lmax;
    *h = s + d;
  }
  if (l < 1e-3f) return s + hint * a;
  const Vec3 u = d * (1.0f / l);
  const float x = (a * a - b * b + l * l) / (2.0f * l);
  Vec3 w = hint - u * dot(hint, u);
  w = length(w) > 1e-4f ? normalize(w) : v3(u.y, -u.x, 0.0f);
  return s + u * x + w * sqrtf(fmaxf(0.0f, a * a - x * x));
}
// Piece hung from the pivot p, dangling (along -Y) towards q.
Xform hang(Vec3 p, Vec3 q) { return xf_mul(xf_translate(p), xf_align_y(normalize(p - q))); }

// Scorpion: little legs scuttling in alternating pairs, pinching claws, arched tail.
void draw_scorpion(const Game& g, const Monster& m, int k, uint8_t flash, float rise, float sy, float sxz) {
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
  push(&M.scorpion_body, root, flash);
  // Legs: outwards, the front ones bent forward and the back ones backward; in alternating pairs
  // (right 1 with left 2...) they move forward lifting and backward resting on the ground.
  static const float LEG_A[4] = { 0.8f, 0.28f, -0.22f, -0.7f };
  for (int s = -1; s <= 1; s += 2)
    for (int l = 0; l < 4; ++l) {
      const float off = ((l + (s > 0)) & 1) ? D_PI : 0.0f;
      const float a = LEG_A[l] + step * d_sin(ph + off), up = lift * fmaxf(0.0f, d_cos(ph + off)) * fminf(1.0f, step * 3.0f);
      const Xform hip = xf_translate(v3((float)s * SCORPION_LEG_X, SCORPION_LEG_Y, SCORPION_LEG_Z0 + SCORPION_LEG_DZ * (float)l));
      const Xform r = xf_mul(xf_rot_y(s > 0 ? -a : D_PI + a), xf_rot_z(up * 0.5f));
      push(&M.scorpion_leg, xf_mul(root, xf_mul(hip, r)), flash);
    }
  // Claws and movable fingers.
  for (int s = -1; s <= 1; s += 2) {
    const float sx = (float)s;
    const Xform c = xf_mul(root, xf_mul(xf_translate(v3(sx * SCORPION_CLAW_X, SCORPION_CLAW_Y, SCORPION_CLAW_Z)),
                                        xf_mul(xf_rot_y(sx * spread), xf_rot_x(droop))));
    push(s > 0 ? &M.scorpion_claw_r : &M.scorpion_claw_l, c, flash);
    push(s > 0 ? &M.scorpion_finger_r : &M.scorpion_finger_l,
         xf_mul(c, xf_mul(xf_translate(v3(sx * SCORPION_FINGER_X, SCORPION_FINGER_Y, SCORPION_FINGER_Z)), xf_rot_y(-sx * open))), flash);
  }
  // Tail: segments chained from the base, each one bent towards the inside of the curve.
  Xform t = xf_mul(root, xf_mul(xf_translate(v3(0, SCORPION_TAIL_Y, SCORPION_TAIL_Z)), xf_mul(xf_rot_y(D_PI + sway), xf_rot_x(-tail0))));
  for (int s = 0; s < SCORPION_SEGS; ++s) {
    push(&M.scorpion_tail[s], t, flash);
    t = xf_mul(t, xf_mul(xf_translate(v3(0, 0, SCORPION_SEG)), xf_rot_x(-(s + 1 < SCORPION_SEGS ? bend : sting))));
  }
  push(&M.scorpion_sting, t, flash);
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
    push(&M.trim_scorpion, root, flash);
    push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.43f, 0.2f)), xf_scale(0.95f, 0.95f, 0.95f))), flash);
  }
  if (m.rise == 0) push(shadow(g, 2), scaled(at(m.pos.x, 0.0f, m.pos.z, m.yaw), es, 1.0f, es));
}

// Terracotta archer. It walks with the bow in the left hand; to shoot it kneels (right knee on the
// ground), turns sideways, raises the bow towards the sky and draws the string to the chin with the
// arrow nocked; once loosed, the string vibrates and the hand goes back, then it lowers the bow and
// stands up again.
void draw_archer(const Game& g, const Monster& m, uint8_t flash, float rise, float sy, float sxz) {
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
  push(&M.archer_body, xf_mul(root, ub), flash);
  // Legs: when walking they swing bending the knee; when kneeling the left one goes forward with
  // the foot on the ground, the right one has the knee on the ground and the shin stretched behind.
  for (int s = -1; s <= 1; s += 2) {
    const float leg = (float)s * sw;
    float thigh = 0.5f * leg, knee = 0.12f + 0.45f * fmaxf(0.0f, -d_cos(m.phase + (s > 0 ? D_PI : 0.0f))) * (1.0f - kneel);
    thigh = lerpf(thigh, s < 0 ? -1.45f : -0.15f, kneel);
    knee = lerpf(knee, s < 0 ? 1.45f : 1.62f, kneel);
    const Xform th = part(root, (float)s * ARCHER_HIP_X, ARCHER_HIP_Y, 0.0f, thigh);
    push(&M.archer_thigh, th, flash);
    push(&M.archer_shin, xf_mul(th, xf_mul(xf_translate(v3(0, -ARCHER_THIGH, 0)), xf_rot_x(knee))), flash);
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
  push(&M.archer_arm_l, xf_mul(root, hang(sl, hand_l)), flash);
  // Bow in the fist: at rest along the arm, when aiming straight on the line of the arrow.
  Vec3 bz = normalize(v3(0, 0, 1) + (dir - v3(0, 0, 1)) * raise);
  Vec3 by = normalize(adir * -1.0f + (normalize(v3(0, 1, 0) - dir * dir.y) + adir) * raise);
  by = normalize(by - bz * dot(by, bz));
  Xform bow = xf_axes(cross(by, bz), by, bz);
  bow.p = hand_l;
  push(&M.bow, xf_mul(root, bow), flash);
  // String drawn to the chin (after the shot it vibrates), arrow nocked: three in a fan if the shot
  // is a burst (m.hitmask, bit 0, see shoot_arrow).
  const float full = -length(chin - hand_l);
  float nz = lerpf(ARCHER_STRING_Z, full, pull);
  if (rel > 0.0f) nz += 0.05f * rel * d_sin((float)g.ui_tick * 2.6f);
  const Vec3 nock = xf_point(bow, v3(0, 0, nz));
  for (int s = -1; s <= 1; s += 2) {
    const Vec3 a = xf_point(bow, v3(0, (float)s * ARCHER_BOW_TIP, ARCHER_STRING_Z)), d = nock - a;
    push(&M.bow_string, xf_mul(root, xf_mul(xf_translate(a), xf_mul(xf_align_y(normalize(d)), xf_scale(1.0f, length(d), 1.0f)))), flash);
  }
  if (pull > 0.05f) {
    const Xform nk = xf_mul(bow, xf_translate(v3(0, 0, nz)));
    const int n = (m.hitmask & 1u) ? 3 : 1;
    for (int a = 0; a < n; ++a)
      push(&M.arrow, xf_mul(root, xf_mul(nk, xf_mul(xf_rot_y(0.16f * (float)(a - n / 2)), xf_translate(v3(0, 0, 0.55f))))), flash);
  }
  // Right arm: the hand goes to the string (after the shot it stays there and moves back a little),
  // the elbow high and back; when walking it dangles. In two pieces from the shoulder to the hand.
  const Vec3 rest = sr + v3(0.03f, -0.46f, 0.08f + 0.18f * sw);
  const Vec3 grip = xf_point(bow, v3(0.02f, 0.0f, (rel > 0.0f ? full - 0.1f * rel : nz) - 0.02f));
  Vec3 hand = rest + (grip - rest) * smooth01(raise * 1.4f);
  const Vec3 hint = normalize(v3(0.25f, 0.0f, -1.0f) + (v3(0.45f, 0.5f, 0.0f) - dir) * raise);
  const Vec3 el = elbow_ik(sr, &hand, ARCHER_UPPER, ARCHER_FORE, hint);
  push(&M.archer_upper_r, xf_mul(root, hang(sr, el)), flash);
  push(&M.archer_fore_r, xf_mul(root, hang(el, hand)), flash);
  if (m.rise == 0) push(shadow(g, 1), xf_translate(v3(m.pos.x, 0.0f, m.pos.z)));
}

// Body of the monster with its animations.
void draw_monster(const Game& g, const Monster& m, int k) {
  uint8_t flash = m.hurt > 0 ? (uint8_t)(m.hurt >= 4 ? 200 : 70) : 0;
  // (0.6) A mini-boss is its kind drawn ELITE_SCALE bigger, with a crown and golden trims.
  const float es = m.elite ? ELITE_SCALE : 1.0f;
  const float rise = m.rise > 0 ? fminf((float)m.rise / (m.elite ? 60.0f : 36.0f), 1.0f) : 0.0f;
  if (m.rise > 0) {
    push(&M.mark_rise, scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
    flash = 0;
  }
  const float sy = (1.0f + m.sq) * es, sxz = (1.0f - 0.5f * m.sq) * es;
  const float tk = (float)g.tick;
  switch (m.type) {
    case MO_SCORPIONE: draw_scorpion(g, m, k, flash, rise * es, sy, sxz); break;
    case MO_ARCIERE: draw_archer(g, m, flash, rise * es, sy, sxz); break;
    case MO_SCARABEO: {
      const float y = m.rise > 0 ? m.fly * (1.0f - rise) : m.fly;
      const bool dive = m.elite && m.el_act == EM_DIVE;          // golden scarab: nose down along its lane
      const Xform root = scaled(xf_mul(at(m.pos.x, y, m.pos.z, m.yaw), xf_rot_x(dive ? 0.5f : 0.15f)), sxz, sy, sxz);
      if (dive && ((m.el_t >> 2) & 1)) flash = 110;
      push(&M.scarab_body, root, flash);
      const float w = 0.55f * d_sin(tk * 1.9f + (float)k);
      push(&M.scarab_wing_r, xf_mul(root, xf_rot_z(w)), flash);
      push(&M.scarab_wing_l, xf_mul(root, xf_rot_z(-w)), flash);
      if (m.elite) {
        push(&M.trim_scarab, root, flash);
        push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 0.1f, 0.15f)), xf_scale(0.6f, 0.6f, 0.6f))), flash);
      }
      push(shadow(g, 0), xf_mul(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), xf_scale(0.7f * es, 1.0f, 0.7f * es)));
      break;
    }
    default: {
      // Terracotta warrior: holds the halberd upright; to strike it raises it above the head with
      // both hands and brings it down in front of itself, then raises it again slowly.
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
      push(&M.warrior_body, root, flash);
      if (m.elite) {                          // terracotta general: golden armour and the crown
        push(&M.trim_warrior, root, flash);
        push(&M.crown, xf_mul(root, xf_mul(xf_translate(v3(0, 1.88f, -0.01f)), xf_scale(1.55f, 1.55f, 1.55f))), flash);
      }
      const Xform ar = limb(xf_identity(), WARRIOR_SH_X, WARRIOR_SH_Y, 0.05f, arm_r, -roll);
      push(&M.warrior_arm_r, xf_mul(root, ar), flash);
      push(&M.warrior_arm_l, limb(root, -WARRIOR_SH_X, WARRIOR_SH_Y, 0.05f, arm_l, roll), flash);
      push(&M.halberd, xf_mul(root, xf_mul(xf_translate(xf_point(ar, v3(0, -WARRIOR_ARM, 0.04f))), xf_rot_x(halb))), flash);
      push(&M.warrior_leg, part(root, -WARRIOR_HIP_X, WARRIOR_HIP_Y, 0.0f, d_sin(m.phase) * 0.6f), flash);
      push(&M.warrior_leg, part(root, WARRIOR_HIP_X, WARRIOR_HIP_Y, 0.0f, -d_sin(m.phase) * 0.6f), flash);
      if (m.rise == 0) push(shadow(g, 2), scaled(xf_translate(v3(m.pos.x, 0.0f, m.pos.z)), es, 1.0f, es));
      break;
    }
  }
  if (m.slow_t > 0 && m.rise == 0) {
    const float r = monster_r(m) * 1.6f;
    push(&M.snow_ring, xf_mul(at(m.pos.x, MONS[m.type].flying ? 0.02f : 0.04f, m.pos.z, (float)g.tick * 0.1f), xf_scale(r, 1.0f, r)));
  }
  if (m.burn_t > 0 && m.rise == 0) {
    // Combo cards: whoever is burning has a small flame flickering on the head (besides the sparks).
    const float fl = 1.0f + 0.25f * d_sin((float)g.ui_tick * 0.9f + (float)k * 1.7f);
    const float top = MONS[m.type].flying ? m.fly + 0.3f : monster_draw_top(m) - 0.15f;
    push(&M.glow[PC_FIRE], scaled(at(m.pos.x, top, m.pos.z, (float)g.ui_tick * 0.3f), 2.0f * fl, 2.6f * fl, 2.0f * fl));
    push(&M.glow[PC_GOLD], scaled(at(m.pos.x, top + 0.2f * fl, m.pos.z, 0.0f), 1.1f, 1.5f * fl, 1.1f));
  }
}

void push_monster(const View& v, const Game& g, int k) {
  const Monster& m = g.mo[k];
  if (!m.alive || !near_view(v, g, m.pos, 2.0f)) return;
  if (!monster_drawn(g, m)) return;
  draw_monster(g, m, k);
}

// Pose of the giant Gladiator, computed only from its state (walk, action in progress, roar,
// defeat).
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

const float BOSS_ACT_THROW = 30.0f;            // "standard" frame of the javelin throw
const float BOSS_REST_R = -0.35f, BOSS_REST_L = -0.8f, BOSS_REST_ROLL_L = -0.3f, BOSS_REST_WRIST = 0.55f;

float span(float t, float t0, float t1) { return smooth01((t - t0) / (t1 - t0)); }

// Time of the "standard" action: in the advanced phases the wind-up (b.wind frames) is shorter,
// so the pose goes through it faster up to the blow (nom); after the blow it runs the same.
float act_time(const Boss& b, float nom) {
  const float t = (float)b.act_t, w = (float)(b.wind > 0 ? b.wind : 1);
  return t < w ? t * nom / w : nom + (t - w);
}

// Pose of the run with the shield in front (u: how far it is lowered, s: running step).
void rush_pose(BossPose* p, float u, float s, float run) {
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

void boss_pose(const Game& g, const Boss& b, BossPose* p) {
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

void push_boss(const Game& g) {
  const Boss& b = g.boss;
  const bool dying = !b.alive && b.dead_t > 0 && b.dead_t < 72;
  if (!b.alive && !dying) return;
  // Hit: strong flash only in the first frames (four players hit it all the time: it must keep its
  // own colors), it flashes while roaring.
  uint8_t flash = b.hurt >= 5 ? 70 : (b.hurt > 0 ? 25 : 0);
  if (b.roar > 0 && ((b.roar >> 3) & 1)) flash = 90;
  uint8_t dim = 0;
  if (dying) {
    flash = b.dead_t < 8 ? 200 : 0;
    dim = (uint8_t)clampf((float)(b.dead_t - 8) * 4.0f, 0.0f, 150.0f);
  }
  BossPose p;
  boss_pose(g, b, &p);
  const float sy = 1.0f + b.sq * 0.5f, sxz = 1.0f - 0.25f * b.sq;
  const Xform base = scaled(xf_mul(at(b.pos + v3(0, -p.drop, 0), b.face), xf_rot_x(p.lean)), sxz, sy, sxz);
  // Legs (not turned with the torso), then the torso turned at the hips with head, arms and weapons.
  push(&M.boss_leg_l, part(base, -BOSS_HIP_X, BOSS_HIP_Y, 0.0f, p.leg_l), flash, dim);
  push(&M.boss_leg_r, part(base, BOSS_HIP_X, BOSS_HIP_Y, 0.0f, p.leg_r), flash, dim);
  const Xform up = xf_mul(base, about(v3(0, BOSS_HIP_Y, 0), xf_mul(xf_rot_y(p.twist), xf_rot_z(b.sway))));
  push(&M.boss_body, up, flash, dim);
  push(&M.boss_head, xf_mul(up, about(v3(0, BOSS_NECK_Y, 0), xf_mul(xf_rot_y(-0.6f * p.twist), xf_rot_x(p.head)))), flash, dim);
  const Xform ar = limb(xf_identity(), BOSS_SH_X, BOSS_SH_Y, 0.0f, p.arm_r, p.roll_r);
  const Xform al = limb(xf_identity(), -BOSS_SH_X, BOSS_SH_Y, 0.0f, p.arm_l, -p.roll_l);
  push(&M.boss_arm_r, xf_mul(up, ar), flash, dim);
  push(&M.boss_arm_l, xf_mul(up, al), flash, dim);
  const Vec3 hand_r = xf_point(ar, v3(0, -BOSS_ARM, 0.05f)), hand_l = xf_point(al, v3(0, -BOSS_ARM, 0.05f));
  if (p.sword) {
    push(&M.boss_sword, xf_mul(up, xf_mul(ar, xf_mul(xf_translate(v3(0, -BOSS_ARM, 0.05f)), xf_rot_x(p.wrist)))), flash, dim);
  } else {
    push(&M.boss_sword, xf_mul(up, boss_scabbard()), flash, dim);      // in the scabbard: the hilt shows
  }
  if (p.javelin) push(&M.javelin, xf_mul(up, xf_mul(xf_translate(hand_r), xf_rot_x(-0.2f))), flash, dim);   // almost horizontal: visible from above
  // Shield: turned a little outwards, straight in front during the charge.
  const float sh_yaw = -0.25f * (1.0f - p.shield), sh_tilt = -0.25f * (p.arm_l - BOSS_REST_L) * (1.0f - p.shield);
  push(&M.boss_shield, xf_mul(up, xf_mul(xf_translate(hand_l), xf_mul(xf_rot_y(sh_yaw), xf_rot_x(sh_tilt)))), flash, dim);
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
Vec3 boss_throw_hand(const Game& g, const Boss& b) {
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

// --- world ------------------------------------------------------------------------------

// Explorer's capsule: closed with him inside hopping and the antenna light blinking; then open,
// empty, with a wisp of smoke.
void push_capsule(const Game& g, const DynCell& dc, int d, Vec3 c) {
  if (dc.hp > 0.0f) {
    const float hit = (float)g.crate_hit[d] / 10.0f;
    const float wob = 0.05f * hit * d_sin((float)g.crate_hit[d] * 2.0f);
    const Xform cx = at(c, wob);
    push(&M.capsule, cx, hit > 0.0f ? 120 : 0);
    if ((((g.ui_tick + (unsigned)d * 7u) / 18u) & 1u) || g.help_t > HELP_FLASH) push(&M.capsule_light, cx);
    const float t = (float)g.ui_tick * 0.12f + (float)d;
    push(&M.explorer, scaled(at(c.x, c.y + CAPSULE_FLOOR + 0.05f * fabsf(d_sin(t)), c.z + CAPSULE_EXPLORER_Z, 0.3f * d_sin(t * 0.4f)),
                             1.0f, 1.0f + 0.04f * d_sin(t * 2.0f), 1.0f));
  } else {
    push(&M.capsule_open, at(c, 0.0f));
    for (int k = 0; k < 3; ++k) {
      const float u = fmodf((float)g.ui_tick * 0.006f + (float)k / 3.0f, 1.0f);
      const float s = 1.0f + 2.6f * u * (1.0f - u) + 0.6f * u;
      push(&M.smoke, scaled(at(c.x + 0.12f * d_sin(u * 5.0f + (float)k), c.y + 0.55f + 1.4f * u, c.z - 0.05f, 0.0f), s, s, s));
    }
  }
}

void push_world(const View& v, const Game& g) {
  for (int i = 0; i < v.lm.nchunks; ++i) push(&v.lm.chunk[i], xf_identity(), 0, 0, ITEM_STATIC);
  for (int i = g_low ? v.lm.scenery_ground : 0; i < v.lm.nscenery; ++i) push(&v.lm.scenery[i], xf_identity(), 0, 0, ITEM_STATIC);   // distant scenery
  // Swing gates (0.5.4): each leaf turns around its hinge, starting from the closed position.
  for (int i = 0; i < g.L.ngates; ++i)
    for (int side = 0; side < 2; ++side) {
      Vec3 h, d, c;
      float len;
      level_gate_leaf(&g.L, i, side, gate_theta(g.L.gates[i], side), &h, &d, &len, &c);
      if (!near_view(v, g, h, 2.5f)) continue;
      const float co = c.x * d.x + c.z * d.z, si = c.z * d.x - c.x * d.z;   // rotation around Y that takes c to d
      Xform xf = xf_translate(h);
      xf.r[0] = co;
      xf.r[2] = si;
      xf.r[6] = -si;
      xf.r[8] = co;
      push(&v.lm.gate_leaf[i][side], xf);
    }
  // Bushes, tall grass, crates and trampolines with the meshes of the map's style (level_mesh.cpp):
  // turned and a little bigger or smaller depending on the cell, so they don't look lined up.
  for (int d = 0; d < g.L.ndyn; ++d) {
    const DynCell& dc = g.L.dyn[d];
    const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
    if (!near_view(v, g, c, 1.0f)) continue;
    uint32_t hh = (uint32_t)dc.cx * 374761393u ^ (uint32_t)dc.cz * 668265263u;
    hh = (hh ^ (hh >> 13)) * 1274126177u;
    hh ^= hh >> 16;
    const float yaw = (float)(hh % 628u) * 0.01f, k = 0.92f + 0.16f * (float)((hh >> 10) % 100u) / 100.0f;
    switch (dc.type) {
      case C_BUSH: {
        const float s = g.squash[d];
        push(&v.lm.dyn[DM_BUSH], scaled(at(c, yaw), k * (1.0f + 0.15f * s), k * (1.0f - 0.55f * s), k * (1.0f + 0.15f * s)));
        break;
      }
      case C_GRASS: {
        const float s = g.squash[d];
        const float w = 0.05f * d_sin((float)g.ui_tick * 0.05f + (float)(dc.cx + dc.cz));
        push(&v.lm.dyn[DM_GRASS], scaled(xf_mul(at(c, yaw), xf_rot_x(w)), 1.0f + 0.1f * s, k * (1.0f - 0.6f * s), 1.0f + 0.1f * s));
        break;
      }
      case C_BREAK: {
        if (dc.capsule) {
          push_capsule(g, dc, d, c);
          break;
        }
        if (dc.hp <= 0.0f) break;
        bool tal = false;
        for (int it = 0; it < g.L.nitems; ++it) tal |= g.L.items[it].crate == d;
        const float hit = (float)g.crate_hit[d] / 10.0f;
        const float wob = 0.06f * hit * d_sin((float)g.crate_hit[d] * 2.0f);
        const float tilt = 0.004f * (float)((int)((hh >> 4) % 100u) - 50);   // slightly: the square crates stay inside the cell
        push(&v.lm.dyn[tal ? DM_CRATE_TAL : DM_CRATE], scaled(at(c, tilt + wob), 1.0f + 0.05f * hit, 1.0f - 0.05f * hit, 1.0f + 0.05f * hit),
             hit > 0.0f ? 120 : 0);
        break;
      }
      case C_TARGET: {
        // (0.6) Target of the task "abbatti": standing, with its signs that pulse (faster when it is
        // about to call monsters) and, while the task is on, a flame at the tip, an arrow above and
        // a ring at its foot; down, its rubble.
        if (dc.hp <= 0.0f) {
          push(&v.lm.dyn[DM_RUBBLE], at(c, yaw));
          break;
        }
        const bool on = g.screen == SC_PLAY && dc.zone == g.zone && task_of(g) == TASK_ABBATTI;
        const bool calling = on && g.phase == PH_FIGHT && g.task_t < 70;
        const float hit = (float)g.crate_hit[d] / 10.0f;
        const float wob = 0.035f * hit * d_sin((float)g.crate_hit[d] * 2.0f);
        const Xform xf = xf_mul(at(c, 0.0f), xf_rot_z(wob));
        push(&v.lm.dyn[DM_TARGET], xf, hit > 0.0f ? 120 : 0);
        const float ph = (float)g.ui_tick * (calling ? 0.35f : 0.07f) + (float)(hh % 64u) * 0.1f, pu = d_sin(ph);
        push(&v.lm.dyn[DM_TARGET_GLOW0 + (pu > 0.35f ? 2 : (pu > -0.35f ? 1 : 0))], xf);
        if (on) {
          const float top = g.L.style == STYLE_PIRAMIDI ? 2.55f : 2.5f, fl = 1.5f + 0.4f * pu + (calling ? 0.8f : 0.0f);
          push(&M.glow[PC_MOON], scaled(at(c.x, top, c.z, (float)g.ui_tick * 0.2f), fl, fl * 1.25f, fl));
          push(&M.task_mark, scaled(at(c.x, 3.05f + 0.12f * d_sin((float)g.ui_tick * 0.09f), c.z, (float)g.ui_tick * 0.05f), 1.0f, 1.0f, 1.0f));
          const float r = 0.82f + 0.05f * pu;
          push(&M.task_ring, xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(r, 1.0f, r)));
        }
        push(shadow(g, 2), xf_translate(v3(c.x, 0.0f, c.z)));
        break;
      }
      case C_TRAMP: {
        const float t = (float)g.tramp_t[d] / 20.0f;
        const float s = t > 0.0f ? 0.35f * d_sin(t * D_PI * 2.0f) * t : 0.0f;
        push(&v.lm.dyn[DM_TRAMP], scaled(at(c, yaw), 1.0f - 0.5f * s, 1.0f + s, 1.0f - 0.5f * s));
        break;
      }
      default: break;
    }
  }
  // (0.6) The cart to escort, wherever its zone has got it to: the wheels turn with the way covered,
  // the idol sways a little; while the task is on, the arrow above it and around it the ring of
  // the distance within which a hero makes it move (green: it moves; white: nobody near; red:
  // monsters in the way).
  for (int z = 0; z < g.L.nzones; ++z) {
    if (g.L.zones[z].ntrack <= 0) continue;
    Vec3 dir;
    const Vec3 c = task_cart_pos(g, z, &dir);
    if (!near_view(v, g, c, CART_HERO_R + 1.0f)) continue;
    const bool here = g.screen == SC_PLAY && z == g.zone, on = here && task_of(g) == TASK_SCORTA;
    const float s = z < g.zone ? level_track_len(&g.L, z) : (here ? g.cart_s : 0.0f);
    const bool moving = on && g.phase == PH_FIGHT && g.cart_why == CART_MOVES;
    const float yaw = yaw_of(dir.x, dir.z), jolt = moving ? 0.012f * d_sin(s * 9.0f) : 0.0f;
    const Xform root = at(c.x, jolt, c.z, yaw);
    push(&M.cart, root);
    for (int w = 0; w < 4; ++w)
      push(&M.cart_wheel, xf_mul(root, xf_mul(xf_translate(v3((w & 1) ? CART_WHEEL_X : -CART_WHEEL_X, CART_WHEEL_Y, (w & 2) ? CART_WHEEL_Z : -CART_WHEEL_Z)),
                                              xf_rot_x(s / CART_WHEEL_R))));
    push(&M.idol, xf_mul(root, xf_mul(xf_translate(v3(0.0f, CART_IDOL_Y, 0.0f)), xf_rot_z(moving ? 0.04f * d_sin(s * 6.0f) : 0.0f))));
    push(shadow(g, 2), xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(1.25f, 1.0f, 1.25f)));
    if (on) {
      push(&M.task_mark, at(c.x, 1.75f + 0.1f * d_sin((float)g.ui_tick * 0.09f), c.z, (float)g.ui_tick * 0.05f));
      const int why = g.cart_why == CART_BLOCKED ? 2 : (g.cart_why == CART_ALONE ? 1 : 0);
      push(&M.cart_ring[why], xf_mul(xf_translate(v3(c.x, 0.0f, c.z)), xf_scale(CART_HERO_R, 1.0f, CART_HERO_R)));
      if (why == 2 && ((g.ui_tick / 8u) & 1u)) push(&M.cart_ring[2], xf_mul(xf_translate(v3(c.x, 0.005f, c.z)), xf_scale(CART_BLOCK_R, 1.0f, CART_BLOCK_R)));
    }
  }
  // The map's talismans and bombs.
  for (int it = 0; it < g.L.nitems; ++it) {
    if (!g.item_on[it]) continue;
    const MapItem& mi = g.L.items[it];
    const Vec3 c = cell_center(&g.L, mi.cx, mi.cz);
    if (!near_view(v, g, c, 1.0f)) continue;
    const float pop = clampf((float)g.item_t[it] / 15.0f, 0.0f, 1.0f);
    if (mi.kind == IT_TALISMAN) {
      const float ph = (float)g.ui_tick * 0.06f + (float)it * 2.0f;
      const float s = pop * (1.0f + 0.25f * (1.0f - pop));
      push(&M.talisman, scaled(at(c.x, mi.y + 0.75f + 0.12f * d_sin(ph) + 0.6f * (1.0f - pop), c.z, (float)g.ui_tick * 0.05f), s, s, s));
      push(&M.talisman_glow, xf_mul(xf_translate(v3(c.x, mi.y, c.z)), xf_scale(1.0f + 0.15f * d_sin(ph * 2.0f), 1.0f, 1.0f + 0.15f * d_sin(ph * 2.0f))));
    } else if (mi.kind == IT_POWER) {
      // Crate power-ups (0.5.4): the coin jumps out of the broken crate, then bobs turned towards
      // the camera (from above an upright coin would be seen edge-on).
      const int k = g.item_pw[it] < NPOWERS ? g.item_pw[it] : 0;
      const float ph = (float)g.ui_tick * 0.07f + (float)it * 1.3f;
      const float u = clampf((float)g.item_t[it] / 20.0f, 0.0f, 1.0f);       // jump: in 20 frames
      const float y = mi.y + 0.85f + 0.1f * d_sin(ph) + 1.2f * u * (1.0f - u) * 2.0f;
      const float s = (0.4f + 0.6f * u) * 1.35f;
      const Xform face = xf_mul(xf_rot_x(-v.cam_pitch), xf_rot_y(0.5f * d_sin(ph * 0.8f)));
      push(&M.pw_coin[k], scaled(xf_mul(xf_translate(v3(c.x, y, c.z)), face), s, s, s));
      const float r = 0.62f + 0.06f * d_sin(ph * 2.0f);
      push(&M.pw_ring[k], xf_mul(xf_translate(v3(c.x, mi.y, c.z)), xf_scale(r, 1.0f, r)));
      push(shadow(g, 0), xf_translate(v3(c.x, mi.y, c.z)));
    } else {
      push(&M.bomb, at(c.x, mi.y, c.z, 0.6f));
      push(shadow(g, 0), xf_translate(v3(c.x, mi.y, c.z)));
    }
  }
  // Power-ups left by the monsters (0.6): the same coin as out of the crates (it pops up, then bobs
  // turned towards the camera); in its last seconds it blinks, faster and faster.
  for (int i = 0; i < MAX_DROPS; ++i) {
    const Drop& d = g.drop[i];
    if (!d.alive || !drop_shown(d, g.ui_tick) || !near_view(v, g, d.pos, 1.0f)) continue;
    const int k = d.pw < NPOWERS ? d.pw : 0;
    const float ph = (float)g.ui_tick * 0.07f + (float)i * 1.3f + 0.7f;
    const float u = clampf((float)d.t / (float)DROP_POP, 0.0f, 1.0f);
    const float y = d.pos.y + 0.85f + 0.1f * d_sin(ph) + 1.2f * u * (1.0f - u) * 2.0f;
    const float s = (0.4f + 0.6f * u) * 1.35f;
    const Xform face = xf_mul(xf_rot_x(-v.cam_pitch), xf_rot_y(0.5f * d_sin(ph * 0.8f)));
    push(&M.pw_coin[k], scaled(xf_mul(xf_translate(v3(d.pos.x, y, d.pos.z)), face), s, s, s));
    const float r = 0.62f + 0.06f * d_sin(ph * 2.0f);
    push(&M.pw_ring[k], xf_mul(xf_translate(d.pos), xf_scale(r, 1.0f, r)));
    push(shadow(g, 0), xf_translate(d.pos));
  }
  for (int i = 0; i < MAX_BOMBS; ++i) {
    const Bomb& b = g.bo[i];
    if (!b.alive) continue;
    // BOMBE GIGANTI: the bombs dropped by whoever has the card look bigger.
    const float big = b.item < 0 && b.owner >= 0 && b.owner < MAX_PLAYERS && has_card(g.pl[b.owner], CA_BOMBE) ? 1.3f : 1.0f;
    const float k = big * (b.fuse < 60 ? 1.0f + 0.18f * fabsf(d_sin((float)b.fuse * 0.5f))
                                       : 1.0f + 0.08f * fabsf(d_sin((float)b.fuse * 0.2f)));
    const uint8_t fl = (b.fuse < 60 ? ((b.fuse >> 2) & 1) : ((b.fuse >> 4) & 1)) ? 160 : 0;
    push(&M.bomb, scaled(at(b.pos, 0.6f), k, k, k), fl);
    push(&M.bomb_spark, at(b.pos + v3(0.09f * k, 0.55f * k, 0.0f), 0.0f));
    push(shadow(g, 0), xf_translate(v3(b.pos.x, ground_under(g, b.pos), b.pos.z)));
  }
}

// The rescued explorer: jumps for joy in front of the capsule, then hops away.
void push_explorer(const View& v, const Game& g) {
  if (g.expl_t < 0 || !near_view(v, g, g.expl_pos, 2.0f)) return;
  const float t = (float)g.expl_t;
  const float hop = g.expl_t < 70 ? 0.45f * fabsf(d_sin(t * 0.16f)) : 0.22f * fabsf(d_sin(t * 0.38f));
  const float shrink = g.expl_t > 200 ? clampf((float)(220 - g.expl_t) / 20.0f, 0.0f, 1.0f) : 1.0f;
  const float sq = g.expl_t < 70 ? 0.08f * d_sin(t * 0.32f) : 0.0f;
  push(&M.explorer, scaled(at(g.expl_pos.x, ground_under(g, g.expl_pos) + hop, g.expl_pos.z, g.expl_yaw), shrink * (1.0f - 0.5f * sq),
                           shrink * (1.0f + sq), shrink * (1.0f - 0.5f * sq)));
  push(shadow(g, 0), xf_translate(v3(g.expl_pos.x, ground_under(g, g.expl_pos), g.expl_pos.z)));
  if (g.expl_t < 70 && (g.expl_t / 5) % 2 == 0)
    push(&M.stars, at(g.expl_pos.x, ground_under(g, g.expl_pos) + hop + 1.05f, g.expl_pos.z, t * 0.2f));
}

// Shots. The javelins just thrown by the gladiator start from the drawn hand: for the first frames
// they are moved a little towards it (only in the drawing; the game makes them start from
// boss_javelin_start, launch_javelins). The archers' arrows already start from the drawn bow
// (ARCHER_NOCK_*, shoot_arrow).
void push_shots(const View& v, const Game& g) {
  const Boss& b = g.boss;
  bool hand_ok = false;
  Vec3 hand = v3(0, 0, 0);
  for (int i = 0; i < MAX_SHOTS; ++i) {
    const Shot& s = g.sh[i];
    if (!s.alive || !near_view(v, g, s.pos, 1.0f)) continue;
    switch (s.kind) {
      case SK_BULLET: push(&M.bullet, at(s.pos, s.yaw)); break;
      case SK_SHARD: push(&M.shard, xf_mul(at(s.pos, s.yaw), xf_rot_z((float)s.life * 0.35f))); break;
      case SK_FROST:
        push(&M.frost, at(s.pos, (float)s.life * 0.3f));
        push(&M.frost_mist, xf_mul(at(s.pos, -(float)s.life * 0.22f), xf_rot_x(0.35f)));
        break;
      case SK_ARROW: {
        // Archer's arrow: in flight, tilted along the parabola; stuck in the ground (life <= 0, see
        // update_arrow) it stays with the tip in the ground and in the end sinks in.
        const float hv = sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z);
        const Xform r = xf_mul(at(s.pos, s.yaw), xf_rot_x(-d_atan2(s.vel.y, hv)));
        if (s.life > 0) {
          push(&M.arrow, r);
          push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, ground_under(g, v3(s.pos.x, 9.0f, s.pos.z)) + 0.01f, s.pos.z)),
                                 xf_scale(0.55f, 1.0f, 0.55f)));
        } else {
          const float sink = 0.32f + 0.3f * clampf(1.0f + (float)s.life / 8.0f, 0.0f, 1.0f);
          push(&M.arrow, xf_mul(r, xf_translate(v3(0, 0, sink - 0.55f))));
        }
        break;
      }
      case SK_FLAME: {
        const float f = clampf((float)s.life / 26.0f, 0.0f, 1.0f);
        const int col = f < 0.22f ? PC_SULFUR : (f < 0.45f ? PC_GOLD : (f < 0.75f ? PC_FIRE : PC_RED));
        const float k = s.r / 0.12f;
        push(&M.glow[col], scaled(at(s.pos, (float)s.life * 0.4f), k, k, k));
        break;
      }
      case SK_LAVA: push(&M.lava, xf_mul(at(s.pos, s.yaw), xf_rot_x((float)s.life * 0.25f))); break;
      case SK_JAVELIN: {
        // Tilted along the trajectory, tip forward.
        Vec3 p = s.pos;
        if (s.owner == -2 && s.life < 12) {
          if (!hand_ok) { hand = boss_throw_hand(g, b); hand_ok = true; }
          const float u = 1.0f - (float)s.life / 12.0f;
          p = p + (hand - boss_javelin_start(b)) * (u * u);
        }
        const float hv = sqrtf(s.vel.x * s.vel.x + s.vel.z * s.vel.z);
        push(&M.javelin, xf_mul(at(p, s.yaw), xf_rot_x(-d_atan2(s.vel.y, hv))));
        break;
      }
      case SK_ROCKET: {
        const Xform root = xf_mul(at(s.pos, s.yaw), xf_rot_z((float)s.life * 0.3f));
        push(&M.rocket, root);
        const float fl = 1.0f + 0.3f * d_sin((float)s.life * 2.3f);
        push(&M.rocket_fire, xf_mul(root, about(v3(0, 0, -0.26f), xf_scale(1.0f, 1.0f, fl))));
        break;
      }
      default: break;
    }
    if (s.kind == SK_LAVA || s.kind == SK_JAVELIN || s.kind == SK_ROCKET)
      push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, ground_under(g, v3(s.pos.x, 9.0f, s.pos.z)) + 0.01f, s.pos.z)), xf_scale(0.6f, 1.0f, 0.6f)));
  }
}

void push_markers(const Game& g) {
  for (int i = 0; i < MAX_MARKERS; ++i) {
    const Marker& m = g.mk[i];
    if (!m.alive) continue;
    const float f = m.life > 0 ? (float)m.t / (float)m.life : 0.0f;
    switch (m.kind) {
      case MK_LOB:
        push(&M.mark_lob, ground_at(m.pos, m.r));
        push(&M.mark_fill, ground_at(m.pos - v3(0, 0.005f, 0), m.r * f));
        break;
      case MK_ROOT: {
        // The gladiator's ground slam: the crack runs from the sword outwards (every mark opens at
        // open_at, the ones near him first), the line inside glows brighter and brighter, then the
        // pointed rocks spring up.
        const float yaw = m.yaw;
        if (m.t < m.fire_at) {
          if (m.t < m.open_at) break;
          push(&M.mark_crack, at(m.pos, yaw));
          const int left = m.fire_at - m.t;
          const float w = left < 16 ? 1.3f + 0.7f * fabsf(d_sin((float)m.t * 0.8f)) : 0.7f + 0.6f * (1.0f - (float)left / 70.0f);
          push(&M.mark_crack_glow, scaled(at(m.pos, yaw), w, 1.0f, 1.0f));
        } else {
          const int dt = m.t - m.fire_at, left = m.life - m.t;
          const float h = clampf((float)dt / 4.0f, 0.0f, 1.0f) * clampf((float)left / 8.0f, 0.0f, 1.0f);
          push(&M.mark_crack, at(m.pos, yaw));
          push(&M.rock_spikes, scaled(at(m.pos, yaw + (float)i * 1.3f), 1.0f, h, 1.0f));
        }
        break;
      }
      case MK_SWEEP: {
        // Sweep: the sector in front of the gladiator fills from the center towards the edge; when
        // it is full the sword stroke comes and for a few frames it stays clear where it hit.
        const Xform base = at(m.pos.x, m.pos.y, m.pos.z, m.yaw);
        const bool half = marker_sweep_half(m) > 1.4f;       // (0.6) the terracotta general's swing: half a turn
        if (m.t < m.fire_at) {
          const float k = m.fire_at > 0 ? (float)m.t / (float)m.fire_at : 1.0f;
          push(half ? &M.mark_half : &M.mark_sector, scaled(base, m.r, 1.0f, m.r));
          push(half ? &M.mark_half_fill : &M.mark_sector_fill, scaled(base, m.r * k, 1.0f, m.r * k));
        } else if (m.t < m.fire_at + 6) {
          push(half ? &M.mark_half_hit : &M.mark_sector_hit, scaled(base, m.r, 1.0f, m.r));
          // The sword's trail at the height of the blade, widening and dropping as it fades.
          if (m.t < m.fire_at + 4) {
            const float u = (float)(m.t - m.fire_at) / 4.0f, r = m.r * (0.8f + 0.12f * u);
            push(&M.mark_swoosh, scaled(at(m.pos.x, m.pos.y + 1.7f - 0.5f * u, m.pos.z, m.yaw), r, 1.0f, r));
          }
        }
        break;
      }
      case MK_LANE: {
        // Charge: the lane from the gladiator forwards, edges and arrows, fills while he winds up
        // and stays while he runs; where there is an obstacle, at the end, the impact mark.
        const Xform base = at(m.pos.x, m.pos.y, m.pos.z, m.yaw);
        const float k = m.fire_at > 0 ? clampf((float)m.t / (float)m.fire_at, 0.0f, 1.0f) : 1.0f;
        push(&M.mark_lane_fill, xf_mul(base, xf_scale(m.r, 1.0f, m.len * k)));
        for (int s = -1; s <= 1; s += 2) push(&M.mark_lane_edge, xf_mul(base, xf_mul(xf_translate(v3((float)s * m.r, 0, 0)), xf_scale(1.0f, 1.0f, m.len))));
        push(&M.mark_lane_end, xf_mul(base, xf_mul(xf_translate(v3(0, 0, m.len)), xf_scale(m.r, 1.0f, 1.0f))));
        // Arrows scrolling towards the end (faster while he runs).
        const float step = 2.2f, run = fmodf((float)m.t * (m.t < m.fire_at ? 0.04f : 0.12f), 1.0f) * step;
        for (float z = 1.6f + run; z < m.len - 0.6f; z += step) push(&M.mark_chevron, xf_mul(base, xf_mul(xf_translate(v3(0, 0, z)), xf_scale(m.r, 1.0f, 1.0f))));
        if (m.crash) push(&M.mark_impact, xf_mul(base, xf_translate(v3(0, 0, m.len))));
        break;
      }
      case MK_BLAST: {
        if (m.t < 5) {
          const float k = m.r * (0.35f + 0.13f * (float)m.t);
          push(&M.blast, scaled(at(m.pos + v3(0, 0.3f, 0), 0.0f), k, k * 0.8f, k));
        }
        push(&M.mark_blast, ground_at(v3(m.pos.x, 0.0f, m.pos.z) + v3(0, ground_under(g, m.pos), 0), m.r * (0.4f + 0.6f * f)));
        break;
      }
      default:
        push(&M.aim_ring[0], ground_at(m.pos, m.r));
        break;
    }
  }
}

void push_particles(const Game& g) {
  for (int i = 0; i < MAX_PARTICLES; ++i) {
    const Particle& q = g.pa[i];
    if (!q.alive || (g_low && (i & 1))) continue;
    const float f = (float)q.life / (float)(q.life0 > 0 ? q.life0 : 1);
    switch (q.kind) {
      case PK_CUBE: {
        const float k = q.size * (f < 0.3f ? f / 0.3f : 1.0f);
        push(&M.cube[q.col], scaled(xf_mul(at(q.pos, q.spin), xf_rot_x(q.spin * 0.7f)), k, k, k));
        break;
      }
      case PK_LEAF:
        push(&M.cube[q.col], scaled(xf_mul(at(q.pos, q.spin), xf_rot_x(0.4f * d_sin(q.spin))), q.size * 1.2f, q.size * 0.25f, q.size * 0.8f));
        break;
      case PK_SPARK: {
        const float k = 0.5f * q.size;
        push(&M.glow[q.col], scaled(at(q.pos, 0.0f), k, k, k));
        break;
      }
      case PK_FLAME: {
        const int col = f > 0.66f ? PC_GOLD : (f > 0.33f ? PC_FIRE : PC_RED);
        const float k = q.size * (0.4f + 0.8f * f);
        push(&M.glow[col], scaled(at(q.pos, q.spin), k, k, k));
        break;
      }
      case PK_SNOW: {
        const float k = 0.45f * q.size;
        push(&M.glow[PC_SNOW], scaled(at(q.pos, 0.0f), k, k, k));
        break;
      }
      default: {
        const float k = q.size * (0.5f + 0.7f * (1.0f - f)) * (f < 0.25f ? f / 0.25f : 1.0f);
        push(&M.ball[q.col], scaled(at(q.pos, q.spin), k, k, k));
        break;
      }
    }
  }
}

// A hero still to unlock (0.6), k-th of M.closed: its dark shape, breathing, and the question mark
// that floats in front of it, bobbing and swaying.
static_assert(NCLOSED >= NHEROES - NCHARS, "a shape for every hero still to unlock");
void draw_closed(int k, Vec3 pos, float yaw, float t) {
  const float sq = 0.035f * d_sin(t * 1.5f);
  const Xform root = at(pos, yaw);
  push(&M.closed[k], scaled(root, 1.0f - 0.5f * sq, 1.0f + sq, 1.0f - 0.5f * sq));
  const Vec3 q = xf_point(root, M.closed_mark[k] + v3(0.0f, 0.04f * d_sin(t * 1.9f), 0.0f));
  push(&M.qmark, scaled(at(q, yaw + 0.45f * d_sin(t * 1.1f)), 1.25f, 1.25f, 1.25f));
}

// Menu: the characters at the map's start, facing the camera.
void push_menu_chars(const Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    int ch = i;
    bool show = true, ready = false;
    if (g.screen == SC_CHARS) {
      show = g.joined[i];
      ch = g.hero_cur[i];           // the hero under the cursor: also one still to unlock
      ready = g.ready[i];
    }
    if (!show) continue;
    const Vec3 base = menu_spot(g, i);
    if (ch < 0 || ch >= NCHARS || !hero_playable(g, ch)) {
      // Closed: its shape (the heroes already in CHARS have none: the first one).
      const int k = ch >= NCHARS && ch < NHEROES ? ch - NCHARS : 0;
      const float t = (float)g.ui_tick * 0.08f + (float)i * 1.7f;
      draw_closed(k < NCLOSED ? k : 0, base, D_PI + 0.2f * d_sin(t * 0.3f), t);
      push(shadow(g, 0), xf_translate(base));
      push(&M.ring_big[i], xf_translate(base));
      continue;
    }
    Anim a;
    memset(&a, 0, sizeof(a));
    const float t = (float)g.ui_tick * 0.08f + (float)i * 1.7f;
    a.t = (float)g.ui_tick * 0.1f + (float)i * 1.7f;
    float hop = 0.0f;
    if (ready) {
      hop = 0.35f * fabsf(d_sin(t * 1.2f));
      a.cheer = 1.0f;
    } else if (g.screen == SC_TITLE && ((g.ui_tick / 90u + (unsigned)i) % 4u) == 0u) {
      hop = 0.3f * fabsf(d_sin((float)(g.ui_tick % 90u) / 90.0f * D_PI));
      a.air = hop > 0.05f;
    }
    a.sq = 0.03f * d_sin(t * 1.5f);
    a.swing = 0.15f * d_sin(t);
    draw_char(ch, i, base + v3(0, hop, 0), D_PI + 0.25f * d_sin(t * 0.3f), a);
    push(shadow(g, 0), xf_translate(base));
    if (g.screen == SC_CHARS) push(&M.ring_big[i], xf_translate(base));
  }
}

void push_stats_chars(const Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    Anim a;
    memset(&a, 0, sizeof(a));
    const float t = (float)g.ui_tick * 0.1f + (float)i * 1.3f;
    a.t = t;
    a.cheer = 1.0f;
    const float hop = (i == g.mvp ? 0.45f : 0.25f) * fabsf(d_sin(t));
    a.sq = 0.06f * d_sin(t * 2.0f);
    const Vec3 base = v3(p.pos.x, ground_under(g, p.pos), p.pos.z);
    draw_char(p.ch, i, base + v3(0, hop, 0), 0.0f, a);
    push(shadow(g, 0), xf_translate(base));
    push(i == g.mvp ? &M.ring_big[i] : &M.ring[i], xf_translate(base));
  }
  if (g.explorer_free) {
    float n = 0.0f, mx = -1e30f;
    Vec3 s = v3(0, 0, 0);
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (g.pl[i].active) { s = s + g.pl[i].pos; n += 1.0f; mx = fmaxf(mx, g.pl[i].pos.x); }
    if (n > 0.0f) {
      const Vec3 base = v3(mx + 1.1f, 0.0f, s.z / n + 0.3f);
      const float t = (float)g.ui_tick * 0.13f;
      const Vec3 pos = v3(base.x, ground_under(g, v3(base.x, s.y / n + 0.5f, base.z)), base.z);
      push(&M.explorer, at(pos + v3(0, 0.3f * fabsf(d_sin(t)), 0), 0.25f * d_sin(t * 0.5f)));
      push(shadow(g, 0), xf_translate(pos));
    }
  }
}

// --- HUD (0.5.2: Orbita style, in pixels at 640x480) -------------------------------------
// Inside the margin of TV sets: 24 pixels at the sides, 16 above and below.

const float HX = 24.0f, HY = 16.0f;

bool blink(const Game& g, unsigned period) { return ((g.ui_tick / period) & 1u) != 0; }
inline uint32_t O(uint32_t rgb) { return HUD_OPAQUE(rgb); }
inline uint32_t A(uint32_t rgb, float a) { return hud_a(rgb, a); }

// Color partway between a and b (t from 0 at a to 1 at b).
uint32_t mix_rgb(uint32_t a, uint32_t b, float t) {
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    const float ca = (float)((a >> s) & 255u), cb = (float)((b >> s) & 255u);
    out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << s;
  }
  return out;
}

// Text over the game: with a dark shadow, to stand out from any background.
void stext(Hud* h, float x, float cy, int face, uint32_t rgb, const char* s, float track = 0.0f, int align = -1) {
  const float o = hud_face_size(face) >= 25 ? 2.0f : 1.0f;
  ui::text(h, x + o, cy + o, face, A(ui::SCRIM, 0.85f), s, track, align);
  ui::text(h, x, cy, face, O(rgb), s, track, align);
}

// World point -> pixels at 640x480.
bool to_px(const Camera& cam, Vec3 p, float* x, float* y) {
  int sx, sy;
  if (!to_screen(cam, p, &sx, &sy)) return false;
  *x = (float)sx * 2.0f;
  *y = (float)sy * 2.0f;
  return true;
}

void player_bars(const Game& g, Hud* h, const Camera& cam, int i) {
  const Player& p = g.pl[i];
  const CharDef& cd = CHARS[p.ch];
  float sx, sy;
  if (!to_px(cam, v3(p.pos.x, p.pos.y + M.ch[p.ch].top + 0.15f, p.pos.z), &sx, &sy)) return;
  // Thin bars above the head: health, shot (notches, or fuel for Zolfo), special.
  const float W = 48.0f, x0 = sx - W * 0.5f, y0 = sy - 22.0f;
  hud_box(h, x0 - 2.0f, y0 - 2.0f, W + 4.0f, 17.0f, 3.0f, A(ui::SCRIM, 0.8f));
  hud_box(h, x0 - 19.0f, y0 - 2.0f, 15.0f, 17.0f, 3.0f, O(ui::PLAYER[i]));
  const char num[2] = { (char)('1' + i), 0 };
  ui::text(h, x0 - 11.5f, y0 + 6.5f, HF_B11, O(i == 3 ? 0x06102E : 0xFFFFFF), num, 0.0f, 0);
  const float hw = clampf(p.hp / p.hp_max, 0.0f, 1.0f) * W;
  hud_rect(h, x0, y0, hw, 6.0f, p.hurt > 0 ? 0xFFFFFF : (p.hp < p.hp_max * 0.3f && blink(g, 8) ? 0xFF5A4A : 0x5CE07A));
  hud_rect(h, x0 + hw, y0, W - hw, 6.0f, 0x2E1E3A);
  const uint32_t ac = p.locked ? 0xC04A3A : ui::L1;
  if (cd.ammo_max <= 10.0f) {
    const int n = (int)cd.ammo_max;
    const float gap = 1.0f, seg = (W - gap * (float)(n - 1)) / (float)n;
    for (int k = 0; k < n; ++k) {
      const float fill = clampf(p.ammo - (float)k, 0.0f, 1.0f);
      const float x = x0 + (float)k * (seg + gap);
      hud_rect(h, x, y0 + 7.0f, seg, 3.0f, ui::OFF);
      if (fill > 0.0f) hud_rect(h, x, y0 + 7.0f, seg * fill, 3.0f, fill >= 1.0f ? ac : 0x9A6A3A);
    }
  } else {
    hud_rect(h, x0, y0 + 7.0f, W, 3.0f, ui::OFF);
    hud_rect(h, x0, y0 + 7.0f, clampf(p.ammo / pl_ammo_max(p), 0.0f, 1.0f) * W, 3.0f, ac);   // SERBATOIO GRANDE: a bigger bar
  }
  const float cost = pl_special_cost(p);   // SUPER CARICA: the bar fills sooner
  const bool ready = p.charge >= cost;
  hud_rect(h, x0, y0 + 11.0f, clampf(p.charge / cost, 0.0f, 1.0f) * W, 2.0f, ready && blink(g, 6) ? 0xFFFFFF : ui::STAR);
  if (ready) {
    hud_box(h, x0 + W + 4.0f, y0 - 2.0f, 21.0f, 17.0f, 3.0f, O(blink(g, 6) ? 0xFFFFFF : ui::STAR));
    ui::text(h, x0 + W + 14.5f, y0 + 6.5f, HF_B10, O(ui::ON), "L1", 0.0f, 0);
  }
  for (int k = 0; k < p.bombs; ++k) {
    hud_box(h, x0 + 2.0f + (float)k * 9.0f, y0 - 11.0f, 7.0f, 7.0f, 2.0f, O(0x1E1C24));
    hud_rect(h, x0 + 5.0f + (float)k * 9.0f, y0 - 12.5f, 2.0f, 2.0f, 0xFF8A2A);
  }
  if (p.frozen) stext(h, sx, y0 - 22.0f, HF_B12, ui::A2, tr("COMANDI FERMI"), 1.0f, 0);
}

// Player panels at the top left: the hero's face in a frame of the player's color and below it the
// hearts of the lives. When down the face dims and a red bar empties over the 5 seconds of the
// respawn; out of lives the face is gray with an X. They are there even when playing alone.
// Returns where they end on the right.
const float CARD = 40.0f, CARD_STEP = 46.0f;

float player_icons(const Game& g, Hud* h) {
  float x = HX;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    const bool down = !p.alive && !p.out, out = p.out;
    const uint32_t c = out ? 0x6A6470 : (down ? mix_rgb(ui::PLAYER[i], 0x101418, 0.45f) : ui::PLAYER[i]);
    // In a LAN game (0.5.4) the panel of this console has a white border.
    if (i == net_local(g)) hud_frame(h, x - 2.0f, HY - 2.0f, CARD + 4.0f, CARD + 4.0f, 8.0f, 2.0f, 0xFFFFFFFFu);
    hud_box_grad(h, x, HY, CARD, CARD, 7.0f, O(c), O(mix_rgb(c, 0x101418, 0.4f)), 135.0f);
    hud_box(h, x, HY, CARD, CARD, 7.0f, ui::SOLID, 2.0f);
    ui::face(h, x + 5.0f, HY + 5.0f, 30, p.ch, out ? 2 : (down ? 1 : 0));
    if (out) {
      hud_icon(h, HI_CROSS30, x + 6.0f, HY + 6.0f, O(0x101418));
      hud_icon(h, HI_CROSS30, x + 5.0f, HY + 5.0f, O(0xFF4A3A));
    } else if (down) {
      // Red respawn bar: full on going down, empty on coming back (stopped if the zone is replayed).
      const float k = clampf((float)p.respawn / (float)RESPAWN_FRAMES, 0.0f, 1.0f);
      hud_rect(h, x + 4.0f, HY + CARD - 10.0f, CARD - 8.0f, 6.0f, 0x101418);
      hud_rect(h, x + 5.0f, HY + CARD - 9.0f, (CARD - 10.0f) * k, 4.0f, 0xFF2E2E);
    }
    // LAN game: their console hasn't answered for a while (the network icon blinks over the face).
    if ((net_silent(g) >> i) & 1u) {
      if (blink(g, 10)) {
        hud_box(h, x + CARD - 21.0f, HY + 1.0f, 20.0f, 16.0f, 3.0f, A(0x101418, 0.85f));
        hud_icon(h, HI_WIFI, x + CARD - 20.0f, HY + 2.0f, O(0xFF4A3A));
      }
    }
    // Crate power-ups (0.5.4): below the hearts the picture of every active power-up and how much
    // of it is left (it blinks in the last 2 seconds).
    int nb = 0;
    for (int k = 0; k < NPW_TIMED; ++k) nb += p.pw_t[k] > 0;
    if (nb > 0 && p.alive) {
      float px = x + CARD * 0.5f - (16.0f * (float)nb - 2.0f) * 0.5f;
      for (int k = 0; k < NPW_TIMED; ++k) {
        const int t = p.pw_t[k];
        if (t <= 0) continue;
        const bool off = t < PW_WARN && ((g.ui_tick >> 3) & 1u);
        hud_icon(h, HI_PW0 + k, px + 1.0f, HY + CARD + 19.0f, A(ui::SCRIM, 0.9f));
        hud_icon(h, HI_PW0 + k, px, HY + CARD + 18.0f, off ? A(PW_RGB[k], 0.35f) : O(PW_RGB[k]));
        hud_rect(h, px, HY + CARD + 34.0f, 14.0f, 2.0f, 0x101418);
        hud_rect(h, px, HY + CARD + 34.0f, 14.0f * clampf((float)t / (float)PW_FRAMES[k], 0.0f, 1.0f), 2.0f, PW_RGB[k]);
        px += 16.0f;
      }
    }
    // Lives: full hearts for the ones left, empty for the ones lost (3, or 4 with VITA EXTRA).
    int total = START_LIVES + (has_card(p, CA_VITA) ? 1 : 0);
    if (p.lives > total) total = p.lives;
    const int shown = total < 5 ? total : 5;
    const float step = total > 3 ? 10.0f : 13.0f;
    const float hx = x + CARD * 0.5f - step * (float)(shown - 1) * 0.5f - 6.0f, hy = HY + CARD + 3.0f;
    for (int k = 0; k < shown; ++k) {
      const bool full = k < p.lives;
      const float cx = hx + step * (float)k;
      hud_icon(h, HI_HEART, cx + 1.0f, hy + 1.0f, A(ui::SCRIM, 0.85f));
      hud_icon(h, HI_HEART, cx, hy, O(full ? (out ? 0x9AA2AA : 0xFF4A5A) : 0x2E2238));
      if (!full) hud_icon(h, HI_HEART_EMPTY, cx, hy, O(0x8A7E96));
    }
    x += CARD_STEP;
  }
  return x - (CARD_STEP - CARD);
}

// Top line, to the right of the panels: planet and map, round, zone, monsters left; in the arena
// the boss's health instead of the zone.
void top_line(const Game& g, Hud* h, float x) {
  char buf[128];
  const float cy = HY + 14.0f;
  const int w = g.L.world >= 0 && g.L.world < NWORLDS ? g.L.world : 0;
  if (maps_is_boss(g.map_idx)) snprintf(buf, sizeof(buf), tr("%s · BOSS"), tr(WORLD_NAMES[w]));
  else snprintf(buf, sizeof(buf), "%s %d", tr(WORLD_NAMES[w]), map_in_world(g.map_idx) + 1);
  stext(h, x, cy, HF_B13, ui::L1, buf, 1.5f);
  x += hud_text_w(HF_B13, buf, 1.5f) + 10.0f;
  snprintf(buf, sizeof(buf), tr("GIRO %d"), g.loop + 1);
  hud_frame(h, x + 1.0f, cy - 8.5f, hud_text_w(HF_B11, buf, 1.5f) + 15.0f, 19.0f, 0, 1.5f, A(ui::SCRIM, 0.6f));
  x += ui::tag(h, x, cy, buf, ui::FTX, HF_B11, 1.5f, 6.0f, 19.0f) + 12.0f;
  float xr = 640.0f - HX;
  const SysBattery bat = sys_battery(plat_now_ms());
  if (bat.present) xr -= 70.0f;                    // the battery (0.5.4) at the far right
  if (g.phase == PH_CLEAR) {
    const char* go = tr("VAI AVANTI");
    const float tw = hud_text_w(HF_B13, go, 1.5f);
    if (blink(g, 20)) {
      stext(h, xr - 14.0f, cy, HF_B13, ui::L1, go, 1.5f, 1);
      ui::chev(h, xr - 8.0f, cy - 6.0f, true, ui::L1);
    }
    xr -= tw + 26.0f;
  } else if (g.phase == PH_FIGHT && !g.boss.alive) {
    // (0.6) holding out, the waves start over: only the monsters around are counted
    snprintf(buf, sizeof(buf), tr("MOSTRI %d"), task_of(g) == TASK_RESISTI ? count_monsters(g) : g.enemies_left);
    stext(h, xr, cy, HF_B13, ui::A2, buf, 1.5f, 1);
    xr -= hud_text_w(HF_B13, buf, 1.5f) + 12.0f;
  } else if (g.boss.alive && count_monsters(g) > 0) {
    snprintf(buf, sizeof(buf), "+%d", count_monsters(g));
    stext(h, xr, cy, HF_B13, ui::A2, buf, 1.0f, 1);
    xr -= hud_text_w(HF_B13, buf, 1.0f) + 10.0f;
  }
  if (g.boss.alive || (g.L.boss != BOSS_NONE && g.phase != PH_MAP_DONE)) {
    const Boss& b = g.boss;
    const float x0 = x, W = fmaxf(xr - x0, 80.0f), y0 = cy - 7.0f;
    hud_box(h, x0 - 2.0f, y0 - 2.0f, W + 4.0f, 18.0f, 5.0f, A(ui::SCRIM, 0.85f));
    const float k = clampf(b.hp / (b.hp_max > 0.0f ? b.hp_max : 1.0f), 0.0f, 1.0f), fw = floorf(k * W + 0.5f);
    if (fw > 0.0f) {
      if (b.hurt > 0) hud_box(h, x0, y0, fw, 14.0f, 4.0f, 0xFFFFFFFFu);
      else hud_box_grad(h, x0, y0, fw, 14.0f, 4.0f, O(ui::L1), O(ui::L2), 90.0f);
    }
    hud_rect(h, x0 + floorf(W / 3.0f), y0, 2.0f, 14.0f, 0x18081E);
    hud_rect(h, x0 + floorf(2.0f * W / 3.0f), y0, 2.0f, 14.0f, 0x18081E);
  } else {
    snprintf(buf, sizeof(buf), tr("ZONA %d/%d"), g.zone + 1, g.L.nzones);
    stext(h, x, cy, HF_B13, ui::TX, buf, 1.5f);
  }
}

// --- (0.6) zone tasks and mini-boss -------------------------------------------------------------
// Second line at the top, to the right of the player panels and under the line with map, round and
// zone: what the task of the zone asks and how far it is (targets left, time left, the cart's way
// and why it is standing still), or the mini-boss with its name and its health.
const float TASK_CY = HY + 40.0f, TASK_BAR_W = 110.0f, TASK_PIP = 14.0f, TASK_BOSS_BAR = 110.0f;
const uint32_t TASK_COL = 0xFFB03A, TASK_WARM = 0xFF6A4A, TASK_GLOW = 0xC552F2;

const char* task_targets_text(const Game& g) { return g.L.style == STYLE_PIRAMIDI ? tr("OBELISCHI %d/%d") : tr("TOTEM %d/%d"); }
const char* cart_hint(int why) { return why == CART_BLOCKED ? tr("mostri addosso") : (why == CART_ALONE ? tr("nessuno vicino") : ""); }

void task_bar(Hud* h, float x, float cy, float w, float k, uint32_t rgb) {
  hud_box(h, x - 2.0f, cy - 7.0f, w + 4.0f, 14.0f, 4.0f, A(ui::SCRIM, 0.85f));
  const float fw = floorf(clampf(k, 0.0f, 1.0f) * w + 0.5f);
  if (fw > 0.0f) hud_box(h, x, cy - 5.0f, fw, 10.0f, 3.0f, O(rgb));
}

void task_line(const Game& g, Hud* h, float x) {
  char buf[96];
  const float cy = TASK_CY, xr = 640.0f - HX;
  const int mb = miniboss_find(g);
  if (g.mb_state == MB_FIGHT && mb >= 0) {
    // Mini-boss: its name and the bar of its health, with a notch where it calls reinforcements.
    const Monster& m = g.mo[mb];
    const char* name = tr(MINIBOSS_NAME[m.type]);
    stext(h, x, cy, HF_B13, 0xFFE14D, name, 1.5f);
    const float x0 = x + hud_text_w(HF_B13, name, 1.5f) + 12.0f, W = fmaxf(xr - x0, 60.0f), y0 = cy - 7.0f;
    hud_box(h, x0 - 2.0f, y0 - 2.0f, W + 4.0f, 18.0f, 5.0f, A(ui::SCRIM, 0.85f));
    const float k = clampf(m.hp / (m.hp_max > 0.0f ? m.hp_max : 1.0f), 0.0f, 1.0f), fw = floorf(k * W + 0.5f);
    if (fw > 0.0f) {
      if (m.hurt > 0) hud_box(h, x0, y0, fw, 14.0f, 4.0f, 0xFFFFFFFFu);
      else hud_box_grad(h, x0, y0, fw, 14.0f, 4.0f, O(0xFFD23C), O(0xF0762A), 90.0f);
    }
    if (m.type == MO_SCORPIONE) hud_rect(h, x0 + floorf(W / 2.0f), y0, 2.0f, 14.0f, 0x18081E);
    if (m.type == MO_GUERRIERO) {
      hud_rect(h, x0 + floorf(W / 3.0f), y0, 2.0f, 14.0f, 0x18081E);
      hud_rect(h, x0 + floorf(2.0f * W / 3.0f), y0, 2.0f, 14.0f, 0x18081E);
    }
    return;
  }
  if (g.phase != PH_FIGHT && g.phase != PH_ENTER) return;
  const ZoneDef& zd = g.L.zones[g.zone];
  switch (task_of(g)) {
    case TASK_ABBATTI: {
      // "OBELISCHI 2/3" and a small bar for each one: how much of it is left.
      int total = 0;
      const int left = task_targets_left(g, &total);
      snprintf(buf, sizeof(buf), task_targets_text(g), left, total);
      stext(h, x, cy, HF_B13, TASK_COL, buf, 1.5f);
      float px = x + hud_text_w(HF_B13, buf, 1.5f) + 10.0f;
      for (int k = 0; k < zd.ntargets; ++k, px += TASK_PIP) {
        const float hp = g.L.dyn[zd.target[k]].hp, f = clampf(hp / (g.task_hp > 0.0f ? g.task_hp : 1.0f), 0.0f, 1.0f);
        hud_box(h, px, cy - 8.0f, 10.0f, 16.0f, 2.0f, A(ui::SCRIM, 0.85f));
        if (hp > 0.0f) hud_rect(h, px + 2.0f, cy + 6.0f - floorf(12.0f * f + 0.5f), 6.0f, floorf(12.0f * f + 0.5f), g.crate_hit[zd.target[k]] > 0 ? 0xFFFFFF : TASK_GLOW);
        else hud_rect(h, px + 2.0f, cy + 4.0f, 6.0f, 2.0f, 0x6A6470);
      }
      break;
    }
    case TASK_RESISTI: {
      // "RESISTETE 0:47" and the bar of the time left; the last 5 seconds in a warm colour, blinking.
      const int s = (g.task_t + 59) / 60;
      snprintf(buf, sizeof(buf), tr("RESISTETE %d:%d%d"), s / 60, (s % 60) / 10, s % 10);
      const bool last = g.task_t <= 5 * 60;
      const uint32_t col = last ? (blink(g, 8) ? 0xFFFFFF : TASK_WARM) : TASK_COL;
      stext(h, x, cy, HF_B13, col, buf, 1.5f);
      task_bar(h, x + hud_text_w(HF_B13, buf, 1.5f) + 12.0f, cy, TASK_BAR_W, (float)g.task_t / (float)(zd.task_secs > 0 ? zd.task_secs * 60 : 1),
               last ? TASK_WARM : TASK_COL);
      break;
    }
    case TASK_SCORTA: {
      // "CARRO", the bar of its way (with a notch where the next waves come) and why it stands still.
      const char* label = tr("CARRO");
      stext(h, x, cy, HF_B13, TASK_COL, label, 1.5f);
      const float bx = x + hud_text_w(HF_B13, label, 1.5f) + 12.0f, len = level_track_len(&g.L, g.zone);
      const bool stuck = g.phase == PH_FIGHT && g.cart_why != CART_MOVES;
      task_bar(h, bx, cy, TASK_BAR_W, len > 0.0f ? g.cart_s / len : 0.0f, stuck ? (g.cart_why == CART_BLOCKED ? TASK_WARM : 0xD8D8D8) : 0x7CF29A);
      for (int w = 1; w < zd.nwaves; ++w) hud_rect(h, bx + floorf(TASK_BAR_W * (float)w / (float)zd.nwaves), cy - 5.0f, 2.0f, 10.0f, 0x18081E);
      if (stuck && (g.cart_why != CART_BLOCKED || blink(g, 12)))
        stext(h, bx + TASK_BAR_W + 12.0f, cy, HF_S13, g.cart_why == CART_BLOCKED ? TASK_WARM : ui::TX, cart_hint(g.cart_why), 0.5f);
      break;
    }
    default: break;
  }
}

// Arrow on the edge of the screen towards a point of the world that is outside the framing (the
// cart to escort, the targets still standing), like the ones towards the teammates in a LAN game.
void edge_arrow(Hud* h, const Camera& cam, Vec3 q, uint32_t rgb) {
  const float X0 = 40.0f, X1 = 600.0f, Y0 = 96.0f, Y1 = 428.0f, CX = 320.0f, CY = 262.0f;
  const float* m = cam.vp.m;
  const float cx = m[0] * q.x + m[4] * q.y + m[8] * q.z + m[12];
  const float cy = m[1] * q.x + m[5] * q.y + m[9] * q.z + m[13];
  const float cw = m[3] * q.x + m[7] * q.y + m[11] * q.z + m[15];
  float dx, dy;
  if (cw > 0.05f) {
    const float sx = (cx / cw * 0.5f + 0.5f) * 640.0f, sy = (0.5f - cy / cw * 0.5f) * 480.0f;
    if (sx >= 24.0f && sx <= 616.0f && sy >= 80.0f && sy <= 456.0f) return;   // in sight
    dx = sx - CX;
    dy = sy - CY;
  } else {
    dx = -cx;
    dy = cy;
  }
  const float l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-3f) return;
  dx /= l;
  dy /= l;
  float t = 1e30f;
  if (dx > 1e-4f) t = fminf(t, (X1 - CX) / dx);
  if (dx < -1e-4f) t = fminf(t, (X0 - CX) / dx);
  if (dy > 1e-4f) t = fminf(t, (Y1 - CY) / dy);
  if (dy < -1e-4f) t = fminf(t, (Y0 - CY) / dy);
  const float ax = CX + dx * t, ay = CY + dy * t;
  int k = (int)floorf(atan2f(dy, dx) / (3.14159265f / 4.0f) + 0.5f);
  k = ((k % 8) + 8) % 8;
  hud_icon(h, HI_ARW0 + k, ax - 10.0f + 1.0f, ay - 10.0f + 1.0f, A(ui::SCRIM, 0.9f));
  hud_icon(h, HI_ARW0 + k, ax - 10.0f, ay - 10.0f, O(rgb));
}

void task_arrows(const Game& g, Hud* h, const Camera& cam) {
  if (g.phase != PH_FIGHT && g.phase != PH_ENTER) return;
  const ZoneDef& zd = g.L.zones[g.zone];
  switch (task_of(g)) {
    case TASK_ABBATTI:
      for (int k = 0; k < zd.ntargets; ++k) {
        const DynCell& dc = g.L.dyn[zd.target[k]];
        if (dc.hp <= 0.0f) continue;
        const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
        edge_arrow(h, cam, v3(c.x, 1.2f, c.z), TASK_GLOW);
      }
      break;
    case TASK_SCORTA: {
      const Vec3 c = task_cart_pos(g, g.zone);
      edge_arrow(h, cam, v3(c.x, 0.8f, c.z), TASK_COL);
      break;
    }
    default: break;
  }
}

// In a LAN game (0.5.4) every console frames its own hero: for every teammate off screen an arrow
// in their color on the edge, pointing at them, with their number.
void mate_arrows(const Game& g, Hud* h, const Camera& cam) {
  const int me = net_local(g);
  if (me < 0) return;
  const float X0 = 40.0f, X1 = 600.0f, Y0 = 96.0f, Y1 = 428.0f, CX = 320.0f, CY = 262.0f;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (i == me || !p.active || (p.out && p.down >= OUT_VANISH)) continue;
    const Vec3 q = v3(p.pos.x, p.pos.y + 0.9f, p.pos.z);
    const float* m = cam.vp.m;
    const float cx = m[0] * q.x + m[4] * q.y + m[8] * q.z + m[12];
    const float cy = m[1] * q.x + m[5] * q.y + m[9] * q.z + m[13];
    const float cw = m[3] * q.x + m[7] * q.y + m[11] * q.z + m[15];
    float dx, dy;
    if (cw > 0.05f) {
      const float sx = (cx / cw * 0.5f + 0.5f) * 640.0f, sy = (0.5f - cy / cw * 0.5f) * 480.0f;
      if (sx >= 24.0f && sx <= 616.0f && sy >= 80.0f && sy <= 456.0f) continue;   // visible
      dx = sx - CX;
      dy = sy - CY;
    } else {                                   // behind the camera: on the opposite side
      dx = -cx;
      dy = cy;
    }
    const float l = sqrtf(dx * dx + dy * dy);
    if (l < 1e-3f) continue;
    dx /= l;
    dy /= l;
    // Where the ray from the center leaves the box.
    float t = 1e30f;
    if (dx > 1e-4f) t = fminf(t, (X1 - CX) / dx);
    if (dx < -1e-4f) t = fminf(t, (X0 - CX) / dx);
    if (dy > 1e-4f) t = fminf(t, (Y1 - CY) / dy);
    if (dy < -1e-4f) t = fminf(t, (Y0 - CY) / dy);
    const float ax = CX + dx * t, ay = CY + dy * t;
    int k = (int)floorf(atan2f(dy, dx) / (3.14159265f / 4.0f) + 0.5f);
    k = ((k % 8) + 8) % 8;
    const uint32_t col = p.alive ? ui::PLAYER[i] : mix_rgb(ui::PLAYER[i], 0x101418, 0.45f);
    hud_icon(h, HI_ARW0 + k, ax - 10.0f + 1.0f, ay - 10.0f + 1.0f, A(ui::SCRIM, 0.9f));
    hud_icon(h, HI_ARW0 + k, ax - 10.0f, ay - 10.0f, O(col));
    // The teammate's number, a little further in.
    const float gw = ui::gp_w(i);
    ui::gp(h, ax - dx * 26.0f - gw * 0.5f, ay - dy * 26.0f, i);
  }
}

// LAN game, on the consoles waiting for the host's frames: "rete lenta".
void net_wait_badge(const Game& g, Hud* h) {
  if (net_wait_frames(g) < 12) return;
  const char* t = tr("rete lenta...");
  const float w = 18.0f + 8.0f + hud_text_w(HF_S13, t, 0.5f) + 24.0f, x = 320.0f - w * 0.5f, cy = 480.0f - HY - 44.0f;
  hud_box(h, x, cy - 13.0f, w, 26.0f, 6.0f, A(ui::SCRIM, 0.85f));
  hud_icon(h, HI_WIFI, x + 12.0f, cy - 7.0f, O(blink(g, 10) ? 0xFF4A3A : ui::L1));
  ui::text(h, x + 38.0f, cy, HF_S13, O(ui::TX), t, 0.5f);
}

// Big message in the center, on a dark band that fades out at the sides.
void center_msg(const Game& g, Hud* h) {
  const float cy = 140.0f, has2 = g.msg2[0] ? 1.0f : 0.0f;
  const float bh = 54.0f + 26.0f * has2, by = cy - 30.0f;
  hud_box_grad(h, 0, by, 320, bh, 0, A(ui::SCRIM, 0.0f), A(ui::SCRIM, 0.6f), 90.0f);
  hud_box_grad(h, 320, by, 320, bh, 0, A(ui::SCRIM, 0.6f), A(ui::SCRIM, 0.0f), 90.0f);
  const float base = hud_mid(HF_T32, cy);
  char big[192], sub[256];
  ui::fit(big, sizeof(big), g.msg, HF_T32, 3.0f, 600.0f, "...");   // the names of custom maps
  hud_text(h, 320, base + 2.0f, HF_T32, O(ui::TDROP), big, 3.0f, 0);
  hud_text_glow(h, 320, base, HF_T32, ui::TGLOW, big, 3.0f, 0);
  hud_text(h, 320, base, HF_T32, O(g.msg_rgb), big, 3.0f, 0);
  if (g.msg2[0]) stext(h, 320, cy + 32.0f, HF_S15, ui::TX, ui::fit(sub, sizeof(sub), g.msg2, HF_S15, 0.5f, 600.0f), 0.5f, 0);
}

void build_play_hud(const Game& g, Hud* h, const Camera& cam) {
  char buf[64];
  // Above the monsters that were hit: how much health is left.
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.shown <= 0 || !monster_drawn(g, m) || m.elite) continue;   // (0.6) the mini-boss has its bar at the top
    float sx, sy;
    const float top = MONS[m.type].flying ? m.fly + 0.45f : monster_draw_top(m) + 0.1f;
    if (!to_px(cam, v3(m.pos.x, top, m.pos.z), &sx, &sy)) continue;
    const float W = m.type == MO_GUERRIERO ? 40.0f : 24.0f, w = clampf(m.hp / m.hp_max, 0.0f, 1.0f) * W;
    hud_rect(h, sx - W * 0.5f - 1.0f, sy - 5.0f, W + 2.0f, 5.0f, 0x18081E);
    hud_rect(h, sx - W * 0.5f, sy - 4.0f, w, 3.0f, 0xFF5040);
  }
  // (0.6) Above the targets of the task that have been hit: how much of them is left.
  if (task_of(g) == TASK_ABBATTI && g.task_hp > 0.0f) {
    const ZoneDef& zd = g.L.zones[g.zone];
    for (int k = 0; k < zd.ntargets; ++k) {
      const DynCell& dc = g.L.dyn[zd.target[k]];
      if (dc.hp <= 0.0f || dc.hp >= g.task_hp) continue;
      const Vec3 c = cell_center(&g.L, dc.cx, dc.cz);
      float sx, sy;
      if (!to_px(cam, v3(c.x, 2.75f, c.z), &sx, &sy)) continue;
      const float W = 40.0f, w = clampf(dc.hp / g.task_hp, 0.0f, 1.0f) * W;
      hud_rect(h, sx - W * 0.5f - 1.0f, sy - 5.0f, W + 2.0f, 5.0f, 0x18081E);
      hud_rect(h, sx - W * 0.5f, sy - 4.0f, w, 3.0f, TASK_GLOW);
    }
  }
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    if (p.alive) {
      player_bars(g, h, cam, i);
    } else if (p.respawn > 0 && g.phase != PH_WIPE) {
      float sx, sy;
      if (to_px(cam, v3(p.pos.x, p.pos.y + 1.0f, p.pos.z), &sx, &sy)) {
        snprintf(buf, sizeof(buf), "%d", (p.respawn + 59) / 60);
        stext(h, sx, sy - 24.0f, HF_T32, ui::PLAYER[i], buf, 0.0f, 0);
      }
    }
  }
  for (int i = 0; i < MAX_FLOATS; ++i) {
    const FloatText& f = g.ft[i];
    if (!f.alive) continue;
    float sx, sy;
    if (to_px(cam, f.pos, &sx, &sy)) stext(h, sx, sy + 8.0f, HF_B13, f.rgb, tr(f.txt), 1.0f, 0);   // numbers: they stay as they are
  }

  // At the top: the player panels on the left, then the line with map, round, zone and monsters.
  int n = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) n += g.pl[i].active;
  // Not under the pause and the cards: it would clash with the titles (and the game is stopped).
  if (!g.paused && !g.cards_open) {
    ui::scrim_top(h, 96.0f);
    const float right = n > 0 ? player_icons(g, h) : HX - 12.0f;
    top_line(g, h, right + 12.0f);
    task_line(g, h, right + 12.0f);      // (0.6) task of the zone, or the mini-boss
  }

  // Big messages in the center (not under the cards: they show afterwards, the game is stopped).
  if (g.msg_t > 0 && !g.paused && !g.cards_open) center_msg(g, h);
  bool waiting = false, joining = false;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    waiting |= !g.pl[i].active && !g.pl[i].joining && net_console(g, i);
    joining |= g.pl[i].joining;
  }
  if (!g.paused && !g.cards_open && !joining && waiting && g.zone == 0 && g.tick < 900 && g.map_idx == 0) {
    const char* msg = tr("altri giocatori: premete un tasto");
    const float cy = 480.0f - HY - 11.0f;
    float ww = 4.0f + hud_text_w(HF_S13, msg, 1.0f);
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (!g.pl[i].active && net_console(g, i)) ww += 30.0f;
    ui::scrim_bottom(h, 70.0f);
    float x = 320.0f - ww * 0.5f;
    for (int i = 0; i < MAX_PLAYERS; ++i)
      if (!g.pl[i].active && net_console(g, i)) x += ui::gp(h, x, cy, i) + 6.0f;
    stext(h, x + 4.0f, cy, HF_S13, ui::FTX, msg, 1.0f);
  }
  if (!g.paused && !g.cards_open) {
    task_arrows(g, h, cam);
    mate_arrows(g, h, cam);
    net_wait_badge(g, h);
  }
  if (g.cards_open) cards_hud(g, h);      // card choice instead of the pause and the windows for joining
  else play_menus_hud(g, h);
  // The console's battery at the top right, always (also in pause and with the cards).
  const SysBattery bat = sys_battery(plat_now_ms());
  if (bat.present) ui::battery(h, 640.0f - HX, HY + 14.0f, bat.percent, bat.charging, g.ui_tick);
}

}  // namespace

// --- shared functions ------------------------------------------------------------------

// Tests (0.6), in the current language: the task line and the mini-boss bar fit to the right of
// four player panels, and the big messages of the tasks and of the mini-bosses fit in the band in
// the middle without being cut.
bool task_layout_ok(Game& g, char* why, int n) {
  const float x = HX + 4.0f * CARD_STEP - (CARD_STEP - CARD) + 12.0f, room = 640.0f - HX - x;
  char buf[256];
  auto bad = [&](const char* what, const char* text, float w, float max) {
    snprintf(why, (size_t)n, "%s \"%s\": %.0f pixel su %.0f", what, text, (double)w, (double)max);
    return false;
  };
  for (int style = 0; style < 2; ++style) {
    snprintf(buf, sizeof(buf), style ? tr("TOTEM %d/%d") : tr("OBELISCHI %d/%d"), LV_MAX_TARGETS, LV_MAX_TARGETS);
    const float w = hud_text_w(HF_B13, buf, 1.5f) + 10.0f + TASK_PIP * (float)LV_MAX_TARGETS;
    if (w > room) return bad("riga del compito", buf, w, room);
  }
  snprintf(buf, sizeof(buf), tr("RESISTETE %d:%d%d"), 3, 0, 0);
  float w = hud_text_w(HF_B13, buf, 1.5f) + 12.0f + TASK_BAR_W + 2.0f;
  if (w > room) return bad("riga del compito", buf, w, room);
  for (int why_k = CART_ALONE; why_k <= CART_BLOCKED; ++why_k) {
    snprintf(buf, sizeof(buf), "%s + %s", tr("CARRO"), cart_hint(why_k));
    w = hud_text_w(HF_B13, tr("CARRO"), 1.5f) + 12.0f + TASK_BAR_W + 12.0f + hud_text_w(HF_S13, cart_hint(why_k), 0.5f);
    if (w > room) return bad("riga del compito", buf, w, room);
  }
  for (int t = 0; t < MO_NTYPES; ++t) {
    if (!MINIBOSS_NAME[t]) continue;
    w = hud_text_w(HF_B13, tr(MINIBOSS_NAME[t]), 1.5f) + 12.0f + TASK_BOSS_BAR;
    if (w > room) return bad("barra del mini-boss", tr(MINIBOSS_NAME[t]), w, room);
  }
  for (int k = 0; k < TM_COUNT; ++k) {
    w = hud_text_w(HF_T32, tr(TASK_MSG[k][0]), 3.0f);
    if (w > 600.0f) return bad("messaggio grande", tr(TASK_MSG[k][0]), w, 600.0f);
    if (!TASK_MSG[k][1][0]) continue;
    snprintf(buf, sizeof(buf), tr(TASK_MSG[k][1]), 180);
    w = hud_text_w(HF_S15, buf, 0.5f);
    if (w > 600.0f) return bad("riga sotto il messaggio", buf, w, 600.0f);
  }
  (void)g;
  if (n > 0) why[0] = 0;
  return true;
}

// World point -> the HUD's virtual 320x240 grid.
bool to_screen(const Camera& c, Vec3 p, int* sx, int* sy) {
  const float* m = c.vp.m;
  const float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12];
  const float y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13];
  const float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
  if (w < 0.1f) return false;
  const float fx = (x / w * 0.5f + 0.5f) * 320.0f, fy = (0.5f - y / w * 0.5f) * 240.0f;
  if (fx < -40.0f || fx > 360.0f || fy < -40.0f || fy > 280.0f) return false;
  *sx = (int)fx;
  *sy = (int)fy;
  return true;
}

void view_build_frame(View& v, const Game& g, FrameDesc* fd, int w, int h, Hud* hud) {
  // A map just loaded (or none any more): its geometry.
  if (v.lm_serial != g.session.level_serial) {
    v.lm_serial = g.session.level_serial;
    if (g.level_ok) level_build_mesh(g.L, &v.lm);
    else level_meshes_free(&v.lm);
  }
  g_lm = &v.lm;
  g_low = v.low_detail;
  g_n = 0;
  g_view = v.cam_target;
  if (g.level_ok) {
    push_world(v, g);
    if (g.screen == SC_PLAY) {
      for (int i = 0; i < MAX_PLAYERS; ++i) push_player(v, g, i);
      for (int k = 0; k < MAX_MONSTERS; ++k) push_monster(v, g, k);
      push_explorer(v, g);
      push_boss(g);
      push_shots(v, g);
      push_markers(g);
    } else if (g.screen == SC_STATS) {
      push_stats_chars(g);
    } else {
      push_menu_chars(g);
    }
    push_particles(g);
  }
  Vec3 target = v.cam_target;
  if (g.shake > 0.0f) {
    const float t = (float)g.ui_tick;
    target = target + v3(d_sin(t * 1.7f) * g.shake, d_sin(t * 2.3f + 1.0f) * g.shake * 0.6f, d_sin(t * 1.3f + 2.0f) * g.shake * 0.5f);
  }
  const Vec3 eye = target + v3(0.0f, d_sin(v.cam_pitch), v.cam_back ? -d_cos(v.cam_pitch) : d_cos(v.cam_pitch)) * v.cam_dist;
  camera_setup(&fd->cam, eye, target, CAM_FOVY, 4.0f / 3.0f, 0.5f, 120.0f);
  fd->w = w;
  fd->h = h;
  fd->items = g_items;
  fd->nitems = g_n;
  fd->light = normalize(v3(0.35f, 0.85f, 0.40f));
  fd->sky_top = 0x6FB8F0;
  fd->sky_bot = 0xDCF0FF;
  fd->hud = hud;
  if (!hud) return;
  hud_reset(hud);
  if (g.screen == SC_PLAY) build_play_hud(g, hud, fd->cam);
  else screens_hud(g, hud);
  // Characters the game can't draw (they show as '?'; names of custom maps, or texts changed
  // without regenerating the glyphs): once in the log.
  static bool missing_logged = false;
  const int miss = hud_missing(true);
  if (miss > 0 && !missing_logged) {
    missing_logged = true;
    plat_log("testo con caratteri che il gioco non sa disegnare (%d, lingua %s): si vedono come ?", miss, save_lang_id(lang_get()));
  }
}

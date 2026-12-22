// Drawing: scene objects with their animations, camera and the game HUD. The creatures of each planet
// (monsters, bosses, their shots) are drawn by its own file, view/worlds/*.cpp, through the rows of
// worlds/looks.cpp; the helpers they share are here (draw_int.h).
#include "game/sim/game_int.h"
#include "game/view/view.h"
#include "game/view/draw_int.h"
#include "game/view/level_mesh.h"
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

}  // namespace

namespace look {

void push(const Mesh* m, const Xform& xf, uint8_t flash, uint8_t dim, uint32_t flags) {
  if (g_n >= MAX_ITEMS || !m || !m->nt) return;
  DrawItem& it = g_items[g_n++];
  it.mesh = m;
  it.xf = xf;
  it.flags = flags;
  it.flash = flash;
  it.dim = dim;
}

float ground_under(const Game& g, Vec3 p) { return level_ground(&g.L, p.x, p.z, p.y, PL_STEP); }

// Disc shadow of size k (small, medium, large, boss) in the tone of the map's ground: grass,
// sand or stone, chosen once per map from the average color of the floor. None with low details; (0.9) dark
// basalt where the style wants them (StyleAir::dark_shadows: Venus).
const Mesh* shadow(const Game& g, int k) {
  if (g_low) return 0;
  const int dark = level_style_info(g.L.style).air.dark_shadows;
  if (dark) return dark == 2 ? &M.shadow_snow[k] : &M.shadow_tone[2][k];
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

// (0.10) The shadow of size k of whoever stands at p: on a cell 'n' of perpetual shade (Mercury: a dark blue floor) a cold dark
// blue one (Models::shadow_night), elsewhere that of shadow. Only on the maps with cells 'n' (Level::night_cells).
const Mesh* shadow_at(const Game& g, int k, Vec3 p) {
  const Mesh* m = shadow(g, k);
  if (!m || g.L.night_cells <= 0) return m;
  int cx, cz;
  return level_cell(&g.L, p.x, p.z, &cx, &cz) && level_night(&g.L, cx, cz) ? &M.shadow_night[k] : m;
}

const Mesh* monster_shadow(const Game& g, const Monster& m) { return shadow_at(g, MONSTER_LOOKS[m.type].shadow, m.pos); }

// (0.9) The wake of a swimmer under the lava: three blobs of brighter lava that pulse around it and behind it, and a
// bubble that swells and bursts now and then (the time of the game: they stand still in the pause).
void push_lava_wake(const Game& g, Vec3 p, float vx, float vz, float size, int seed) {
  const float tk = (float)g.tick, sp = sqrtf(vx * vx + vz * vz);
  const Vec3 back = sp > 0.1f ? v3(-vx / sp, 0.0f, -vz / sp) : v3(0, 0, 0);
  for (int k = 0; k < 3; ++k) {
    const float a = tk * 0.07f + 2.1f * (float)k + (float)seed, d = 0.25f * size + 0.45f * size * (float)k;
    const Vec3 q = v3(p.x + back.x * d + 0.2f * size * d_cos(a), HOT_SURFACE_Y, p.z + back.z * d + 0.2f * size * d_sin(a));
    const float s = size * (0.55f - 0.12f * (float)k) * (1.0f + 0.2f * d_sin(tk * 0.2f + (float)k));
    push(&M.lava_blob, xf_mul(at(q, a), xf_scale(s, 1.0f, s)));
  }
  const float u = fmodf(tk * 0.025f + 0.37f * (float)seed, 1.0f);
  const float bs = 0.18f * size * u * (u < 0.85f ? 1.0f : (1.0f - u) / 0.15f);
  if (bs > 0.01f) push(&M.glow[PC_MAGMA], scaled(at(p.x + 0.2f * size, HOT_SURFACE_Y + 0.05f, p.z - 0.1f * size, 0.0f), 4.0f * bs, 2.6f * bs, 4.0f * bs));
}

// (0.9) The shadow of something high in the air, under it on the ground: smaller the higher it is.
void push_air_shadow(const Game& g, Vec3 p, float h, float r) {
  const float k = r * clampf(1.1f - h / 12.0f, 0.4f, 1.0f);
  push(shadow(g, 3), xf_mul(xf_translate(v3(p.x, ground_under(g, v3(p.x, 9.0f, p.z)) + 0.01f, p.z)), xf_scale(k, 1.0f, k)));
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

}  // namespace look

using namespace look;

namespace {

// Rough culling of the moving objects far from the framing (then the renderers cull the ones
// outside the field of view): a rectangle around the framed point that contains the ground
// visible with the play camera at distance d (v.cull_*, from view_camera; at the pitch of 0.98:
// sideways about 0.93 d, towards the camera 0.45 d, at the far end 0.86 d, at 21 m 19.5 - 9.2 - 18.1).
bool near_view(const View& v, const Game& g, Vec3 p, float margin) {
  const float d = fmaxf(v.cam_dist, 17.0f);
  return fabsf(p.x - g_view.x) < v.cull_x * d + margin && p.z - g_view.z < v.cull_s * d + margin && g_view.z - p.z < v.cull_n * d + margin;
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
    for (float s = from; s < to - 0.15f; s += 0.6f) push(&M.aim_dash[duel_hue(g, i)], at(p.pos.x + d.x * s, y, p.pos.z + d.z * s, yaw));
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

// (0.9) A hero who burns (Player::hot): little flames that flicker up from the feet to the chest, orange on the lava
// and on the crust, green on the acid, yellow in the cloud of sulfur (the time of the game).
void push_burning(const Game& g, const Player& p, int i) {
  const int col = (p.hot == HOT_ACID || p.hot == HOT_POOL_ACID) ? PC_ACID
                  : (p.hot == HOT_SULFUR || p.hot == HOT_SUN) ? PC_SULFUR      // (0.10) Mercury: the sun, the molten iron,
                  : (p.hot == HOT_POOL_IRON ? PC_MOLTEN                        // the trail of light (gold)
                  : (p.hot == HOT_POOL_LIGHT ? PC_GOLD : PC_FIRE));
  const float tk = (float)g.tick;
  for (int k = 0; k < 3; ++k) {
    const float u = fmodf(tk * 0.05f + 0.33f * (float)k + 0.21f * (float)i, 1.0f), a = 2.1f * (float)k + tk * 0.03f;
    const Vec3 q = v3(p.pos.x + 0.2f * d_cos(a), p.pos.y + 0.1f + 0.9f * u, p.pos.z + 0.2f * d_sin(a));
    const float s = 1.3f * (1.0f - u) + 0.3f;
    push(&M.glow[col], scaled(at(q, 0.0f), s, s * 1.4f, s));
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
    draw_char(p.ch, duel_hue(g, i), p.pos, p.yaw, a);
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
  // (0.14) Held by a tentacle: lifted off the ground, kicking.
  const float held = p.held > 0 ? HELD_UP * clampf((float)(HELD_T - p.held) / 14.0f, 0.0f, 1.0f) + 0.1f * d_sin((float)g.tick * 0.11f) : 0.0f;
  if (p.held > 0) {
    a.swing = 0.9f * d_sin((float)g.tick * 0.5f);
    a.aim = false;
  }
  const float bob = p.held > 0 ? held : (p.grounded ? 0.03f * fabsf(a.swing) : 0.0f);
  Vec3 tip[2] = { p.pos + v3(0, 0.7f, 0), p.pos + v3(0, 0.7f, 0) };
  if (p.roll_t > 0) {                  // (0.13) Rotolo's avalanche: rolled up, turning as he goes (the way made is in p.phase)
    const float s = 1.0f + 0.04f * d_sin((float)g.tick * 0.9f), u = clampf((float)p.roll_t / 10.0f, 0.75f, 1.0f);
    push(&M.roll_ball, scaled(xf_mul(at(p.pos.x, p.pos.y + 0.6f * u, p.pos.z, p.roll_yaw), xf_rot_x((float)g.tick * 0.24f)), s * u * 1.1f, s * u * 1.1f, s * u * 1.1f), a.flash);
    push(&M.accent_roll[duel_hue(g, i)], scaled(at(p.pos.x, p.pos.y + 0.6f, p.pos.z, p.roll_yaw), u, u, u), a.flash);
    push(&M.glow[PC_SNOW], scaled(at(p.pos.x - 0.6f * d_sin(p.roll_yaw), p.pos.y + 0.3f, p.pos.z - 0.6f * d_cos(p.roll_yaw), 0.0f), 2.2f, 1.2f, 2.2f));
  } else {
    if (p.iced > 0) {                  // (0.13) closed in the ice: still, shaking as they press to get out, the ice round them
      a.swing = 0.0f;
      a.aim = false;
      a.flash = 0;
      push(&M.iced, scaled(at(p.pos.x + 0.02f * d_sin((float)g.tick * 1.3f) * clampf(p.sq_v, -2.0f, 2.0f), p.pos.y, p.pos.z, p.yaw), 1.05f, 1.05f, 1.05f), p.iced < 40 && ((p.iced >> 2) & 1) ? 90 : 0);
    }
    draw_char(p.ch, duel_hue(g, i), p.pos + v3(0, bob, 0), p.yaw, a, tip);
  }
  if (p.surge_t > 0) {                 // (0.14) Marea's wave: the crest where its front is, lower and lower
    const float u = (float)p.surge_t / (float)SURGE_FRAMES, r = surge_front(p);
    push(&M.surge, scaled(at(p.surge_at.x, ground_under(g, p.surge_at), p.surge_at.z, (float)g.tick * 0.05f), r, 1.5f * (1.0f - 0.55f * u), r));
  }
  if (p.chill_t > 0 && ((g.tick >> 2) & 3u) == 0u) push(&M.glow[PC_SNOW], scaled(at(p.pos.x, p.pos.y + 0.35f, p.pos.z, 0.0f), 2.0f, 1.0f, 2.0f));   // (0.13) snow on them
  const float gy = ground_under(g, p.pos);
  push(shadow_at(g, 0, p.pos), xf_translate(v3(p.pos.x, gy, p.pos.z)));   // (0.10) cold on the cells 'n' (the night)
  if (g.duel.on) push(&M.ring_big[duel_hue(g, i)], xf_translate(v3(p.pos.x, gy, p.pos.z)));   // (0.15) Contro: the ring of the team, larger
  else push(&M.ring[i], xf_translate(v3(p.pos.x, gy, p.pos.z)));
  if (p.shield) {
    // SCUDO: a pulsing bubble in the player's color, that is a ring facing the camera around the
    // body and one crosswise at belly height.
    const float k = 1.1f + 0.06f * d_sin((float)g.ui_tick * 0.16f + (float)i * 1.3f);
    const Vec3 c = v3(p.pos.x, p.pos.y + 0.7f, p.pos.z);
    push(&M.ring_big[duel_hue(g, i)], scaled(xf_mul(xf_translate(c), xf_rot_x(D_HALF_PI - v.cam_pitch)), k, k, k));
    push(&M.ring_big[duel_hue(g, i)], scaled(xf_mul(at(c + v3(0, -0.15f, 0), (float)g.ui_tick * 0.04f), xf_rot_x(0.35f)), k * 1.05f, k, k * 1.05f));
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
  if (p.hot != HOT_NONE) push_burning(g, p, i);   // (0.9) Venus: what burns them
  if (p.aiming && !p.frozen) push_aim(g, i);
  if (p.blizzard_t > 0) {
    const float r = pl_sp_range(p);          // GRANDE TEMPESTA: wider
    const float k = p.blizzard_t > 20 ? 1.0f : (float)p.blizzard_t / 20.0f;
    push(&M.snow_ring, xf_mul(at(p.pos.x, gy, p.pos.z, (float)g.tick * 0.05f), xf_scale(r * k, 1.0f, r * k)));
  }
  if (p.leap_n > 0) {
    push(&M.aim_ring[duel_hue(g, i)], xf_mul(xf_translate(v3(p.leap_b.x, p.leap_b.y + 0.02f, p.leap_b.z)), xf_scale(1.0f, 1.0f, 1.0f)));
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
    case CH_NEMBO:   // (0.11) a crackle of light at the hand for every bolt just fired; the circle of his rain of lightning
      for (int k = 0; k < MAX_SHOTS; ++k) {
        const Shot& s = g.sh[k];
        if (s.alive && s.owner == i && s.kind == SK_BOLT && s.life <= 2) push(&M.glow[PC_LIGHTNING], scaled(at(tip[0], 0.0f), 1.3f, 1.3f, 1.3f));
      }
      if (p.rain_t > 0) {
        const float k = clampf((float)p.rain_t / 10.0f, 0.0f, 1.0f);
        push(&M.rain_ring, xf_mul(at(p.rain_at.x, p.rain_at.y, p.rain_at.z, (float)g.tick * 0.05f), xf_scale(p.rain_r * k, 1.0f, p.rain_r * k)));
        for (int j = 0; j < 3; ++j) {
          const float a = (float)g.tick * 0.03f + 2.1f * (float)j;
          push(&M.glow[PC_CLOUD], scaled(at(p.rain_at.x + 0.6f * p.rain_r * d_cos(a), p.rain_at.y + 7.0f, p.rain_at.z + 0.6f * p.rain_r * d_sin(a), 0.0f),
                                         3.0f, 1.6f, 3.0f));
        }
      }
      break;
    case CH_ANELLO:   // (0.12) a glimmer of frost at the hand when a ring leaves; the rings of ice turning round him (update_orbit)
      if (p.recoil > 4) push(&M.glow[PC_SNOW], scaled(at(tip[0], 0.0f), 1.5f, 1.5f, 1.5f));
      if (p.orbit_t > 0) {
        const float k = clampf(fminf((float)p.orbit_t, (float)(ORBIT_FRAMES - p.orbit_t)) / 12.0f, 0.0f, 1.0f), tk = (float)g.tick;
        const float r = ORBIT_R * k;
        push(&M.orbit_ring, xf_mul(xf_mul(xf_translate(v3(p.pos.x, p.pos.y + 0.55f, p.pos.z)), xf_mul(xf_rot_z(0.14f), xf_rot_y(tk * 0.09f))), xf_scale(r, 1.4f * k, r)));
        push(&M.orbit_ring, xf_mul(xf_mul(xf_translate(v3(p.pos.x, p.pos.y + 0.8f, p.pos.z)), xf_mul(xf_rot_x(-0.16f), xf_rot_y(-tk * 0.12f))),
                                    xf_scale(0.72f * r, 1.1f * k, 0.72f * r)));
        push(&M.snow_ring, xf_mul(at(p.pos.x, gy, p.pos.z, tk * 0.05f), xf_scale(r, 1.0f, r)));
      }
      break;
    case CH_LESTO:   // (0.10) a gleam of quicksilver at the hand for every drop just fired; the streak of the dash
      for (int k = 0; k < MAX_SHOTS; ++k) {
        const Shot& s = g.sh[k];
        if (s.alive && s.owner == i && s.kind == SK_DROP && s.life <= 2) push(&M.glow[PC_QUICKSILVER], scaled(at(tip[0], 0.0f), 1.2f, 1.2f, 1.2f));
      }
      if (p.leap_n > 0)
        for (int j = 1; j <= 4; ++j) {
          const Vec3 q = p.pos + (p.leap_a - p.pos) * (0.2f * (float)j) + v3(0, 0.45f, 0);
          const float k = 1.4f - 0.22f * (float)j;
          push(&M.glow[PC_QUICKSILVER], scaled(at(q, 0.0f), k, k * 0.8f, k));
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

// Top of the drawing of a monster on the ground (MonsterLook::top: not the height of the rules,
// MONS: the scorpion's tail, the archer who is almost as tall as the warrior).
float monster_draw_top(const Monster& m) {
  const float top = MONSTER_LOOKS[m.type].top;
  return m.pos.y + (m.elite ? top * ELITE_SCALE : top);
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
  MONSTER_LOOKS[m.type].draw(g, m, k, flash, rise, sy, sxz);
  if (m.stun_t > 0 && m.rise == 0 && !m.under) {   // (0.11) stunned (Nembo's rain): the little stars turn over its head
    const float top = MONS[m.type].flying ? m.fly + 0.5f : monster_draw_top(m) + 0.1f;
    push(&M.stars, at(m.pos.x, top, m.pos.z, (float)g.tick * 0.2f));
  }
  if (m.slow_t > 0 && m.rise == 0 && !m.under) {
    const float r = monster_r(m) * 1.6f;
    push(&M.snow_ring, xf_mul(at(m.pos.x, MONS[m.type].flying ? 0.02f : 0.04f, m.pos.z, (float)g.tick * 0.1f), xf_scale(r, 1.0f, r)));
  }
  if (m.burn_t > 0 && m.rise == 0 && !m.under) {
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

// The boss of the map (BossLook): alive, or falling after the defeat.
void push_boss(const Game& g) {
  const Boss& b = g.boss;
  const BossLook* bl = boss_look(b.type);
  if (!bl) return;
  const bool dying = !b.alive && b.dead_t > 0 && b.dead_t < bl->dead_frames;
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
  bl->draw(g, b, flash, dim);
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
          const float top = level_style_info(g.L.style).target_mark_top, fl = 1.5f + 0.4f * pu + (calling ? 0.8f : 0.0f);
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
    // (0.7) The escort of the map's style (the rover...) when it has its own meshes, else the cart.
    const bool own = v.lm.escort[ESC_BODY].nt > 0;
    push(own ? &v.lm.escort[ESC_BODY] : &M.cart, root);
    for (int w = 0; w < 4; ++w)
      push(own ? &v.lm.escort[ESC_WHEEL] : &M.cart_wheel,
           xf_mul(root, xf_mul(xf_translate(v3((w & 1) ? CART_WHEEL_X : -CART_WHEEL_X, CART_WHEEL_Y, (w & 2) ? CART_WHEEL_Z : -CART_WHEEL_Z)),
                               xf_rot_x(s / CART_WHEEL_R))));
    push(own ? &v.lm.escort[ESC_LOAD] : &M.idol,
         xf_mul(root, xf_mul(xf_translate(v3(0.0f, CART_IDOL_Y, 0.0f)), xf_rot_z(moving ? 0.04f * d_sin(s * 6.0f) : 0.0f))));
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

}  // namespace

// The heroes' shots (their rows in SHOT_LOOKS).
namespace look {

void draw_bullet(const Game& g, const Shot& s) { push(&M.bullet, at(s.pos, s.yaw)); }
void draw_shard(const Game& g, const Shot& s) { push(&M.shard, xf_mul(at(s.pos, s.yaw), xf_rot_z((float)s.life * 0.35f))); }
void draw_frost(const Game& g, const Shot& s) {
  push(&M.frost, at(s.pos, (float)s.life * 0.3f));
  push(&M.frost_mist, xf_mul(at(s.pos, -(float)s.life * 0.22f), xf_rot_x(0.35f)));
}
void draw_flame(const Game& g, const Shot& s) {
  const float f = clampf((float)s.life / 26.0f, 0.0f, 1.0f);
  const int col = f < 0.22f ? PC_SULFUR : (f < 0.45f ? PC_GOLD : (f < 0.75f ? PC_FIRE : PC_RED));
  const float k = s.r / 0.12f;
  push(&M.glow[col], scaled(at(s.pos, (float)s.life * 0.4f), k, k, k));
}
void draw_lava(const Game& g, const Shot& s) { push(&M.lava, xf_mul(at(s.pos, s.yaw), xf_rot_x((float)s.life * 0.25f))); }
void draw_drop(const Game& g, const Shot& s) { push(&M.drop, xf_mul(at(s.pos, s.yaw), xf_scale(s.r, s.r, s.r * 1.3f))); }   // (0.10) Lesto
// (0.14) Marea's bubble: it wobbles as it goes.
void draw_bubble(const Game& g, const Shot& s) {
  const float w = 0.12f * d_sin((float)g.tick * 0.35f + s.pos.x);
  push(&M.bubble, scaled(at(s.pos, s.yaw), s.r * (1.0f + w), s.r * (1.0f - w), s.r * (1.0f + w)));
}
// (0.13) Rotolo's lump of ice, tumbling, and a chip of it, point first.
void draw_lump(const Game& g, const Shot& s) { (void)g; push(&M.lump, xf_mul(xf_mul(at(s.pos, s.yaw), xf_rot_x((float)s.life * 0.3f)), xf_scale(s.r * 1.25f, s.r * 1.25f, s.r * 1.25f))); }
void draw_chip(const Game& g, const Shot& s) { (void)g; push(&M.chip, xf_mul(at(s.pos, s.yaw), xf_scale(0.13f, 0.13f, 0.17f))); }
// (0.12) Anello's ring of ice, spinning flat, a little tilted; a glimmer behind it on its way back.
void draw_ring(const Game& g, const Shot& s) {
  push(&M.ice_ring, xf_mul(xf_mul(xf_translate(s.pos), xf_rot_x(0.22f)), xf_mul(xf_rot_y((float)s.life * 0.55f), xf_scale(s.r, s.r, s.r))));
  if (s.target == 1) push(&M.glow[PC_SNOW], scaled(at(s.pos - s.vel * 0.02f, 0.0f), 1.3f, 0.8f, 1.3f));
}
// (0.11) A flash of lightning from where it starts to where it strikes (Shot::dest), turned half a turn every other frame (it
// crackles), and the light where it strikes.
void draw_bolt(const Game& g, const Shot& s) {
  const Vec3 d = s.dest - s.pos;
  const float len = length(d);
  if (len < 1e-3f) return;
  const Xform turn = xf_rot_y((s.life & 1) ? D_PI : 0.0f);
  push(&M.bolt, xf_mul(xf_mul(xf_mul(xf_translate(s.pos), xf_align_y(d * (1.0f / len))), turn), xf_scale(1.0f, len, 1.0f)));
  const float k = 1.4f + 0.4f * (float)(BOLT_FRAMES - s.life) / (float)BOLT_FRAMES;
  push(&M.glow[PC_LIGHTNING], scaled(at(s.dest, 0.0f), k, k, k));
}
void draw_rocket(const Game& g, const Shot& s) {
  const Xform root = xf_mul(at(s.pos, s.yaw), xf_rot_z((float)s.life * 0.3f));
  push(&M.rocket, root);
  const float fl = 1.0f + 0.3f * d_sin((float)s.life * 2.3f);
  push(&M.rocket_fire, xf_mul(root, about(v3(0, 0, -0.26f), xf_scale(1.0f, 1.0f, fl))));
}

}  // namespace look

namespace {

// Shots (ShotLook): each one with its drawing, and the small shadow under the ones that have it.
void push_shots(const View& v, const Game& g) {
  for (int i = 0; i < MAX_SHOTS; ++i) {
    const Shot& s = g.sh[i];
    if (!s.alive || !near_view(v, g, s.pos, 1.0f) || s.kind >= NSHOTKINDS) continue;
    const ShotLook& sl = SHOT_LOOKS[s.kind];
    sl.draw(g, s);
    if (sl.shadow > 0.0f)
      push(shadow(g, 0), xf_mul(xf_translate(v3(s.pos.x, ground_under(g, v3(s.pos.x, 9.0f, s.pos.z)) + 0.01f, s.pos.z)),
                             xf_scale(sl.shadow, 1.0f, sl.shadow)));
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
        const Xform base = at(m.pos.x, m.pos.y, m.pos.z, m.yaw);
        const int sp = sweep_span(marker_sweep_half(m));
        if (sp >= 0) {
          // (0.9) A breath of Venus: its sector fills, then glows for as long as the flame lasts.
          if (m.t < m.fire_at) {
            const float k = m.fire_at > 0 ? (float)m.t / (float)m.fire_at : 1.0f;
            push(&M.mark_span[sp], scaled(base, m.r, 1.0f, m.r));
            push(&M.mark_span_fill[sp], scaled(base, m.r * k, 1.0f, m.r * k));
          } else if (m.t < m.life - 4) {
            const float k = 0.92f + 0.08f * d_sin((float)g.tick * 0.9f);
            push(&M.mark_span_hit[sp], scaled(base, m.r * k, 1.0f, m.r * k));
          }
          break;
        }
        // Sweep: the sector in front of the gladiator fills from the center towards the edge; when
        // it is full the sword stroke comes and for a few frames it stays clear where it hit.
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
      case MK_WAVE: {
        // (0.7) Shock wave: the thin ring where it ends and its front, a raised band of bright pieces
        // around the circle as wide as the stretch where it hurts (game/sim/combat.cpp), running out.
        push(&M.mark_wave_edge, ground_at(m.pos, m.r));
        const float front = wave_front(m);
        if (front < 0.05f) break;
        int n = (int)(front * 6.0f);
        n = n < 8 ? 8 : (n > 48 ? 48 : n);
        const float len = D_TWO_PI * front / (float)n * 1.08f;
        for (int k = 0; k < n; ++k) {
          const float a = D_TWO_PI * (float)k / (float)n, ca = d_cos(a), sa = d_sin(a);
          const Vec3 p = v3(m.pos.x + ca * front, m.pos.y, m.pos.z + sa * front);
          push(&M.mark_wave, scaled(at(p, yaw_of(ca, sa)), len, 1.0f - 0.4f * f, 0.7f));
        }
        break;
      }
      case MK_POOL: {
        // (0.9) A pool: it spreads in the first frames and shrinks away in its last two thirds of a second, exactly
        // as the circle that burns (pool_fade); the little cloud of sulfur puffs up (SULFUR_GROW: it does not burn
        // yet) and breathes.
        float k = clampf((float)(m.t + 1) / 8.0f, 0.0f, 1.0f) * pool_fade(m);
        if (m.pool == POOL_SULFUR) {
          k = clampf((float)(m.t + 1) / (float)SULFUR_GROW, 0.2f, 1.0f) * pool_fade(m);
          const float b = 1.0f + 0.06f * d_sin((float)g.tick * 0.2f + (float)i);
          if (k > 0.02f) push(&M.pool[POOL_SULFUR], xf_mul(at(m.pos.x, m.pos.y, m.pos.z, (float)i * 0.7f + (float)g.tick * 0.01f),
                                                          xf_scale(m.r * k * b, m.r * k, m.r * k * b)));
          break;
        }
        const float turn = m.pool == POOL_ICE ? 0.0f : (float)i * 0.7f;      // (0.13: the strokes of light on the ice all the same way)
        if (k > 0.02f && m.pool < NPOOLS) push(&M.pool[m.pool], xf_mul(at(m.pos.x, m.pos.y + (m.pool == POOL_ICE ? 0.0012f * (float)(i & 7) : 0.0f), m.pos.z, turn), xf_scale(m.r * k, 1.0f, m.r * k)));
        break;
      }
      case MK_WEB: {
        // (0.8) Cobweb: it spreads in the first frames and shrinks away in the last second.
        const int left = m.life - m.t;
        const float k = clampf((float)(m.t + 1) / 8.0f, 0.0f, 1.0f) * clampf((float)left / 60.0f, 0.0f, 1.0f);
        if (k > 0.02f) push(&M.mark_web, xf_mul(at(m.pos.x, m.pos.y, m.pos.z, (float)i * 0.7f), xf_scale(m.r * k, 1.0f, m.r * k)));
        break;
      }
      case MK_TRAIL: {
        // (0.10) Lesto's silver trail (SCIA D'ARGENTO): it shrinks away in its last second.
        const float k = clampf((float)(m.life - m.t) / 60.0f, 0.0f, 1.0f);
        if (k > 0.02f && m.len > 0.05f) push(&M.trail, xf_mul(at(m.pos.x, m.pos.y, m.pos.z, m.yaw), xf_scale(2.0f * m.r * k, 1.0f, m.len)));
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

// Does the crust that turns to lava go on into the cell (cx, cz)? (the lava and the crust; off the map: no)
bool crust_goes_on(const Game& g, int cx, int cz) {
  if (cx < 0 || cz < 0 || cx >= g.L.W || cz >= g.L.H) return false;
  const int c = g.L.cell[cz][cx];
  return c == C_LAVA || c == C_CRUST;
}

// A cell of crust turned to lava, in four quarters: the corners where the crust ends on both sides round like the
// banks of the lava, the others square (whole square cells made steps next to the round banks).
void push_crust_lava(const Game& g, int cx, int cz, Vec3 ctr) {
  for (int k = 0; k < 4; ++k) {
    const Xform r = xf_rot_y(D_HALF_PI * (float)k);
    const Vec3 corner = xf_dir(r, v3(1.0f, 0.0f, 1.0f));      // the corner this quarter reaches
    const int sx = corner.x > 0.0f ? 1 : -1, sz = corner.z > 0.0f ? 1 : -1;
    const bool round = !crust_goes_on(g, cx + sx, cz) && !crust_goes_on(g, cx, cz + sz);
    push(round ? &M.crust_lava_round : &M.crust_lava, xf_mul(xf_translate(v3(ctr.x, 0.0f, ctr.z)), r));
  }
}

// (0.9) The ground that burns of Venus near the framing (only on the maps that have it): blobs of brighter lava that
// move on the lava, bubbles of acid that swell and burst; the cracks of the crust light up while the lava rises
// (FLOOD_WARN: they blink faster and faster) and the crust is lava while it is up (FLOOD_HIGH), its cracks
// still glowing while it cools (FLOOD_COOL). Everything moves with the time of the game (Game::tick).
void push_hot(const View& v, const Game& g) {
  if (g.L.hot_cells <= 0 || g.screen != SC_PLAY) return;
  const float tk = (float)g.tick;
  const float d = fmaxf(v.cam_dist, 17.0f);
  const float ox = (float)g.L.W * 0.5f, oz = (float)g.L.H;        // world (x, z) = cell + (0.5 - ox, 0.5 - oz): cell_center
  const int x0 = (int)floorf(g_view.x - v.cull_x * d - 1.0f + ox), x1 = (int)floorf(g_view.x + v.cull_x * d + 1.0f + ox);
  const int z0 = (int)floorf(g_view.z - v.cull_n * d - 1.0f + oz), z1 = (int)floorf(g_view.z + v.cull_s * d + 1.0f + oz);
  bool crack = false, lava = false;
  if (g.flood == FLOOD_WARN) {
    const int period = g.flood_t < FLOOD_WARN_FRAMES / 2 ? 24 : (g.flood_t < FLOOD_WARN_FRAMES * 5 / 6 ? 12 : 6);
    crack = (g.flood_t / period) % 2 == 0;
  } else if (g.flood == FLOOD_HIGH) {
    lava = crack = true;
  } else if (g.flood == FLOOD_COOL) {
    crack = (g.flood_t / 8) % 2 == 0;
  }
  for (int cz = z0 < 0 ? 0 : z0; cz <= z1 && cz < g.L.H; ++cz)
    for (int cx = x0 < 0 ? 0 : x0; cx <= x1 && cx < g.L.W; ++cx) {
      const int c = g.L.cell[cz][cx];
      if (!cell_hot(c)) continue;
      uint32_t h = (uint32_t)cx * 374761393u ^ (uint32_t)cz * 668265263u;
      h = (h ^ (h >> 13)) * 1274126177u;
      h ^= h >> 16;
      const Vec3 ctr = cell_center(&g.L, cx, cz);
      const float ph = (float)(h % 628u) * 0.01f;
      if (c == C_LAVA || (c == C_CRUST && lava)) {
        if (c == C_CRUST) push_crust_lava(g, cx, cz, ctr);
        if ((h & 1u) == 0u && !g_low) {                  // a blob of brighter lava that wanders round the cell
          const float a = tk * 0.012f + ph, s = 0.22f + 0.06f * d_sin(tk * 0.05f + ph);
          const float y = c == C_LAVA ? HOT_SURFACE_Y : 0.005f;
          push(&M.lava_blob, xf_mul(at(ctr.x + 0.25f * d_cos(a), y, ctr.z + 0.25f * d_sin(a * 1.3f), a), xf_scale(s, 1.0f, s)));
        }
      } else if (c == C_ACID) {
        if ((h % 3u) == 0u && !g_low) {                  // a bubble that swells and bursts
          const float u = fmodf(tk * 0.012f + ph * 0.16f, 1.0f), s = 0.09f * u * (u < 0.9f ? 1.0f : 0.0f);
          if (s > 0.005f) push(&M.acid_bubble, xf_mul(at(ctr.x + 0.25f * d_cos(ph), HOT_SURFACE_Y + 0.02f, ctr.z + 0.25f * d_sin(ph), 0.0f), xf_scale(s, s, s)));
        }
      }
      if (c == C_CRUST && crack) push(&M.crust_glow, xf_mul(xf_translate(v3(ctr.x, 0.0f, ctr.z)), xf_rot_y(-D_HALF_PI * (float)crust_turn(cx, cz))));
    }
}

// (0.8) How strong the storm looks now, from 0 (none) to 1 (the wind at full): while it is announced the
// sky turns orange and a light veil comes; the wind brings it to full in 40 frames and it calms down in its
// last second.
const uint32_t STORM_HAZE_TOP = 0xC0743E, STORM_HAZE_BOT = 0xDCA066;   // the veil: ochre far away, lighter nearer

float storm_look(const Game& g) {
  if (g.screen != SC_PLAY || g.storm == STORM_NONE) return 0.0f;
  if (g.storm == STORM_WARN) return 0.35f * clampf((float)g.storm_t / (float)STORM_WARN_FRAMES, 0.0f, 1.0f);
  const int len = g.L.storm_len * 60;
  return clampf(0.35f + 0.65f * (float)g.storm_t / 40.0f, 0.0f, 1.0f) * clampf((float)(len - g.storm_t) / 60.0f, 0.0f, 1.0f);
}

// (0.8) How dark the boss makes everything now, from 0 to 1 (BossLook::gloom: the eclipse of Phobos and
// Deimos): the sky towards a dark red-violet, a dark veil over the world (the light goes down) with the marks
// on the ground drawn over it, as in a storm.
const uint32_t GLOOM_SKY_TOP = 0x1E0C26, GLOOM_SKY_BOT = 0x4A1A30;    // the sky darkened
const uint32_t GLOOM_HAZE_TOP = 0x16081E, GLOOM_HAZE_BOT = 0x2A0E1C;  // the veil: darker far away
const float GLOOM_ALPHA_TOP = 0.62f, GLOOM_ALPHA_BOT = 0.5f;

float boss_gloom(const Game& g) {
  if (g.screen != SC_PLAY || !g.boss.alive) return 0.0f;
  const BossLook* bl = boss_look(g.boss.type);
  return bl && bl->gloom ? clampf(bl->gloom(g, g.boss), 0.0f, 1.0f) : 0.0f;
}

// A veil of the colour rgb with the alpha a over the veil under (0xAARRGGBB, alpha 0: none), as one veil.
uint32_t veil_over(uint32_t under, uint32_t rgb, float a) {
  const float ua = (float)(under >> 24) / 255.0f, oa = a + ua * (1.0f - a);
  if (oa <= 0.0f) return 0;
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    const float c = ((float)((rgb >> s) & 255u) * a + (float)((under >> s) & 255u) * ua * (1.0f - a)) / oa;
    out |= (uint32_t)(c + 0.5f) << s;
  }
  return out | (uint32_t)(oa * 255.0f + 0.5f) << 24;
}

// (0.8) The sand that runs in the wind of a storm: streaks in the air around the framing, going where the
// wind blows (k: how strong, storm_look). Where each one is comes from its number and from the time of the
// game (Game::tick: it stands still with the game, in the pause and while the cards are chosen), never from
// the game's generator.
void push_sand(const View& v, const Game& g, float k) {
  if (k <= 0.0f) return;
  const Vec3 d = dir_yaw(g.storm_yaw);
  const float yaw = g.storm_yaw, t = (float)g.tick / 60.0f;
  const int n = (int)((g_low ? 40.0f : 80.0f) * k);
  const float SX = 32.0f, SZ = 26.0f;                          // the box around the framed point, metres
  for (int i = 0; i < n; ++i) {
    uint32_t h = (uint32_t)i * 2654435761u + 0x9E3779B9u;
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    const float u = (float)(h & 1023u) / 1023.0f, w = (float)((h >> 10) & 1023u) / 1023.0f, y = (float)((h >> 20) & 255u) / 255.0f;
    const float speed = 9.0f + 5.0f * y, run = t * speed;
    // A point of the box that moves with the wind and comes back in on the other side.
    float x = (u - 0.5f) * SX + d.x * run, z = (w - 0.5f) * SZ + d.z * run;
    x -= SX * floorf(x / SX + 0.5f);
    z -= SZ * floorf(z / SZ + 0.5f);
    const Vec3 p = v3(g_view.x + x, 0.15f + 2.2f * y * y, g_view.z + z - 3.0f);
    const float len = 0.8f + 1.4f * (1.0f - y);
    push(&M.sand_streak, scaled(at(p, yaw), 1.0f, 1.0f, len * (0.6f + 0.4f * k)));
  }
}

// (0.11) Jupiter: how strong the gust looks now, from 0 (none) to 1 (the wind at full): while it is announced a few streaks
// come, the wind brings them to full in 20 frames and they die down in its last half second.
float gust_look(const Game& g) {
  if (g.screen != SC_PLAY || g.gust == GUST_NONE) return 0.0f;
  if (g.gust == GUST_WARN) return 0.25f * clampf((float)g.gust_t / (float)GUST_WARN_FRAMES, 0.0f, 1.0f);
  return clampf(0.25f + 0.75f * (float)g.gust_t / 20.0f, 0.0f, 1.0f) * clampf((float)(g.gust_len - g.gust_t) / 30.0f, 0.0f, 1.0f);
}

// (0.11) The streaks of the wind of a gust over the islands, going where it pushes (k: how strong, gust_look); as the sand of
// Mars, from their number and the time of the game, never from the game's generator.
void push_gust(const Game& g, float k) {
  if (k <= 0.0f) return;
  const Vec3 d = dir_yaw(g.gust_yaw);
  const float yaw = g.gust_yaw, t = (float)g.tick / 60.0f;
  const int n = (int)((g_low ? 30.0f : 60.0f) * k);
  const float SX = 32.0f, SZ = 26.0f;
  for (int i = 0; i < n; ++i) {
    uint32_t h = (uint32_t)i * 2246822519u + 0x7F4A7C15u;
    h ^= h >> 15;
    h *= 2654435761u;
    h ^= h >> 13;
    const float u = (float)(h & 1023u) / 1023.0f, w = (float)((h >> 10) & 1023u) / 1023.0f, y = (float)((h >> 20) & 255u) / 255.0f;
    const float speed = 13.0f + 6.0f * y, run = t * speed;
    float x = (u - 0.5f) * SX + d.x * run, z = (w - 0.5f) * SZ + d.z * run;
    x -= SX * floorf(x / SX + 0.5f);
    z -= SZ * floorf(z / SZ + 0.5f);
    const Vec3 p = v3(g_view.x + x, 0.3f + 2.4f * y, g_view.z + z - 3.0f);
    push(&M.gust_streak, scaled(at(p, yaw), 1.0f, 1.0f, (1.2f + 1.6f * (1.0f - y)) * (0.5f + 0.5f * k)));
  }
}

// (0.11) Jupiter: the updrafts near the framing: wisps of cloud that rise from their cells, the arc of their flight marked with
// dots (draft_arc: the flight itself) and a light that runs along it, the ring where they land; everything moves with the time
// of the game.
// (0.14) Neptune: the arrows of the sea currents, sliding along with the water (one every two cells, near what the camera looks at); while the
// tide turns they slow down, stop and blink, then they run the other way.
void push_flows(const View& v, const Game& g) {
  static const float YAW[5] = { 0.0f, D_HALF_PI, -D_HALF_PI, D_PI, 0.0f };
  const float k = tide_k(g), turned = g.tide_turned ? 1.0f : 0.0f;
  const Vec3 o = cell_center(&g.L, 0, 0);
  const int cx0 = (int)floorf(v.cam_target.x - o.x + 0.5f), cz0 = (int)floorf(v.cam_target.z - o.z + 0.5f);      // (cells of a metre)
  const bool still = g.tide == TIDE_HELD || (g.tide == TIDE_WARN && g.tide_t > TIDE_RAMP);
  if (g.tide == TIDE_WARN && still && ((g.tick >> 3) & 1u)) return;
  const float slide = k > 0.0f && !still ? (float)(g.tick % 50u) / 50.0f : 0.5f;
  for (int cz = cz0 - 13; cz <= cz0 + 13; ++cz)
    for (int cx = cx0 - 17; cx <= cx0 + 17; ++cx) {
      const int f = level_flow(&g.L, cx, cz);
      if (f == FLOW_NONE || ((f <= FLOW_O ? cx : cz) & 1)) continue;
      const float yaw = YAW[f] + turned * D_PI;
      const Vec3 p = cell_center(&g.L, cx, cz) + dir_yaw(yaw) * (2.0f * slide - 1.0f);
      push(still ? &M.flow_still : &M.flow_arrow, scaled(at(p.x, 0.0f, p.z, yaw), 1.0f, 1.0f, still ? 1.0f : 0.8f + 0.4f * k));
    }
}

void push_drafts(const View& v, const Game& g) {
  const float tk = (float)g.tick;
  for (int k = 0; k < g.L.ndrafts; ++k) {
    const Draft& d = g.L.drafts[k];
    if (!near_view(v, g, d.from, 12.0f)) continue;
    for (int c = 0; c < d.ncells; ++c) {
      const Vec3 ctr = cell_center(&g.L, d.cell[c][0], d.cell[c][1]);
      for (int j = 0; j < 3; ++j) {
        const float u = fmodf(tk * 0.018f + 0.33f * (float)j + 0.17f * (float)c, 1.0f);
        const float s = 1.2f * (1.0f - 0.7f * u) + 0.2f;
        push(&M.draft_wisp, scaled(at(ctr.x + 0.25f * d_sin(tk * 0.04f + (float)(j + c)), 0.1f + 2.6f * u, ctr.z + 0.2f * d_cos(tk * 0.05f + (float)j),
                                      tk * 0.02f),
                                   s, s * 0.7f, s));
      }
    }
    const Vec3 a = v3(d.from.x, 0.3f, d.from.z), b = v3(d.to.x, 0.3f, d.to.z);
    for (int j = 1; j < 12; ++j) push(&M.draft_dot, xf_translate(draft_arc(a, b, (float)j / 12.0f)));
    const float run = fmodf(tk * 0.012f, 1.0f);
    push(&M.glow[PC_CLOUD], scaled(at(draft_arc(a, b, run), 0.0f), 1.1f, 1.1f, 1.1f));
    const float r = 0.55f + 0.05f * d_sin(tk * 0.1f + (float)k);
    push(&M.draft_ring, xf_mul(xf_translate(v3(d.to.x, ground_under(g, v3(d.to.x, 0.5f, d.to.z)), d.to.z)), xf_scale(r, 1.0f, r)));
  }
}

// (0.12) The blocks of the rings that slide: the block where it is (Slide::x, z; it trembles before it goes), the runners of its
// groove from one end to the other with the stops, and, while it is about to go and while it goes, the chevrons lit up on the
// groove one after the other the way it goes. Everything moves with the time of the game.
void push_slides(const View& v, const Game& g) {
  const float tk = (float)g.tick;
  for (int k = 0; k < g.L.nslides; ++k) {
    const Slide& s = g.L.slide[k];
    const Vec3 mid = (s.a + s.b) * 0.5f;
    if (!near_view(v, g, mid, 14.0f)) continue;
    const bool ew = s.a.z == s.b.z;
    const float len = dist2d(s.a, s.b);
    const Vec3 west = ew ? (s.a.x < s.b.x ? s.a : s.b) : (s.a.z < s.b.z ? s.a : s.b);
    const float yaw = ew ? 0.0f : -D_HALF_PI;                          // (+X of the mesh along the groove, towards east or south)
    push(&M.slide_rail, xf_mul(at(west, yaw), xf_scale(len, 1.0f, 1.0f)));
    push(&M.slide_stop, at(west, yaw));
    push(&M.slide_stop, at(west + (ew ? v3(len, 0, 0) : v3(0, 0, len)), yaw));
    if (s.state != SLIDE_REST) {
      const Vec3 to = s.at ? s.a : s.b, from = v3(s.x, 0.0f, s.z);
      const float left = dist2d(from, to);
      const Vec3 u = left > 0.01f ? (to - from) * (1.0f / left) : v3(1, 0, 0);
      const int n = (int)(left / 1.2f);
      for (int j = 0; j < n; ++j) {
        if (((g.tick / 6u) + (unsigned)(3 * 64 - j)) % 3u != 0u) continue;
        push(&M.slide_chevron, at(from + u * (SLIDE_HALF + 0.3f + 1.2f * (float)j), yaw_of(u.x, u.z) - D_HALF_PI));
      }
    }
    const float tremble = s.state == SLIDE_WARN ? 0.025f * (float)s.t / 60.0f : 0.0f;
    push(&M.slide_block, at(s.x + tremble * d_sin(tk * 1.9f), 0.0f, s.z + tremble * d_sin(tk * 2.3f + 1.0f), 0.0f));
  }
}

// A hero still to unlock (0.6), k-th of M.closed: its dark shape, breathing, and the question mark
// that floats in front of it, bobbing and swaying.
static_assert(NCLOSED >= NHEROES - NHEROES_START, "a shape for every hero still to unlock");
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
      show = g.joined[i] || g.duel.menu;
      ch = g.hero_cur[i];           // the hero under the cursor: also one still to unlock
      ready = g.ready[i];
    }
    if (!show) continue;
    const Vec3 base = menu_spot(g, i);
    if (g.screen == SC_CHARS && g.duel.menu && !g.joined[i]) {       // (0.15) Contro: a place of the computer, whoever it will be
      const float t = (float)g.ui_tick * 0.08f + (float)i * 1.7f;
      push(&M.qmark, scaled(at(base + v3(0.0f, 0.75f + 0.05f * d_sin(t * 0.7f), 0.0f), D_PI + 0.45f * d_sin(t * 0.4f)), 1.5f, 1.5f, 1.5f));
      push(&M.ring_big[duel_hue(g, i)], xf_translate(base));
      continue;
    }
    if (ch < 0 || ch >= NCHARS || !hero_playable(g, ch)) {
      // Closed: its shape (M.closed[k] is hero NHEROES_START + k: Lesto's too, 0.10, until he is unlocked).
      const int k = ch >= NHEROES_START && ch < NHEROES ? ch - NHEROES_START : 0;
      const float t = (float)g.ui_tick * 0.08f + (float)i * 1.7f;
      draw_closed(k < NCLOSED ? k : 0, base, D_PI + 0.2f * d_sin(t * 0.3f), t);
      push(shadow(g, 0), xf_translate(base));
      push(&M.ring_big[duel_hue(g, i)], xf_translate(base));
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
    draw_char(ch, duel_hue(g, i), base + v3(0, hop, 0), D_PI + 0.25f * d_sin(t * 0.3f), a);
    push(shadow(g, 0), xf_translate(base));
    if (g.screen == SC_CHARS) push(&M.ring_big[duel_hue(g, i)], xf_translate(base));
  }
}

// (0.15) The end of a match of Contro: the four of them in a row, facing the camera; the winners cheer.
void push_duel_chars(const Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    const bool won = duel_team(g, i) == g.duel.winner;
    Anim a;
    memset(&a, 0, sizeof(a));
    const float t = (float)g.ui_tick * 0.1f + (float)i * 1.3f;
    a.t = t;
    a.cheer = won ? 1.0f : 0.0f;
    a.swing = won ? 0.0f : 0.1f * d_sin(t * 0.5f);
    a.sq = won ? 0.06f * d_sin(t * 2.0f) : -0.08f + 0.02f * d_sin(t * 0.6f);
    const float hop = won ? (i == g.mvp ? 0.45f : 0.28f) * fabsf(d_sin(t)) : 0.0f;
    const Vec3 base = menu_spot(g, i);
    draw_char(p.ch, duel_hue(g, i), base + v3(0, hop, 0), D_PI, a);
    push(shadow(g, 0), xf_translate(base));
    push(&M.ring_big[duel_hue(g, i)], xf_translate(base));
  }
}

// (1.0) The party at the end of the journey (SC_FINALE): the nine heroes on the Moon in two rows, cheering at the camera; the fireworks in
// the black sky behind them, each one a point that climbs, bursts and falls (drawn from the time alone: the game knows nothing of them).
void push_finale(const Game& g) {
  const float tk = (float)g.ui_tick;
  for (int i = 0; i < NCHARS; ++i) {
    Anim a;
    memset(&a, 0, sizeof(a));
    const float t = tk * 0.09f + (float)i * 1.3f;
    a.t = t;
    a.cheer = 1.0f;
    a.sq = 0.06f * d_sin(t * 2.0f);
    const Vec3 base = finale_spot(g, i);
    draw_char(i, i & 3, base + v3(0, 0.35f * fabsf(d_sin(t)), 0), D_PI, a);
    push(shadow(g, 0), xf_translate(base));
  }
  static const uint8_t COL[6] = { PC_GOLD, PC_ENERGY, PC_FIRE, PC_GREEN, PC_SNOW, PC_LIGHTNING };
  const Vec3 c = finale_spot(g, 2);
  for (int k = 0; k < 5; ++k) {
    const float len = 150.0f, since = tk + 31.0f * (float)k, u = fmodf(since, len) / len;
    const unsigned turn = (unsigned)(since / len) * 7u + (unsigned)k * 3u;
    const float x = c.x + (float)((int)(turn * 5u % 13u) - 6) * 1.25f, top = 5.4f + 0.4f * (float)(turn % 5u), z = c.z + 13.0f + 0.7f * (float)(turn % 4u);
    const Mesh* glow = &M.glow[COL[turn % 6u]];
    if (u < 0.3f) {                                      // it climbs
      const float s = 1.6f;
      push(glow, scaled(at(v3(x, top * (1.0f - (1.0f - u / 0.3f) * (1.0f - u / 0.3f)), z), 0.0f), s, s, s));
      continue;
    }
    const float v = (u - 0.3f) / 0.7f, r = 2.3f * (1.0f - (1.0f - v) * (1.0f - v)), s = 1.7f * (1.0f - v * v);
    for (int j = 0; j < 16; ++j) {
      const float a = D_TWO_PI * (float)j / 16.0f, ring = j & 1 ? 1.0f : 0.62f;
      push(glow, scaled(at(v3(x + r * ring * d_cos(a), top + r * ring * d_sin(a) - 1.6f * v * v, z), 0.0f), s, s, s));
    }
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
  hud_box(h, x0 - 19.0f, y0 - 2.0f, 15.0f, 17.0f, 3.0f, O(ui::PLAYER[duel_hue(g, i)]));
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

// (0.15) Contro: the board in the middle at the top. The two reds and their score, the time, the score of the blues and the two of them;
// under every face how many they have knocked down; who is down has the bar of the return. The last ten seconds blink; in extra time
// the clock says so.
const float DB_BOX = 58.0f, DB_TIME = 96.0f, DB_GAP = 8.0f;
const float DB_W = 2.0f * (2.0f * CARD_STEP - (CARD_STEP - CARD) + DB_GAP + DB_BOX) + DB_TIME;
const float DB_X = 320.0f - DB_W * 0.5f;

void duel_board(const Game& g, Hud* h) {
  const Duel& d = g.duel;
  char buf[64];
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    const int place = duel_place(g, i), team = duel_team(g, i);
    const float x = team ? DB_X + DB_W - 2.0f * CARD_STEP + (CARD_STEP - CARD) + CARD_STEP * (float)(place - 2) : DB_X + CARD_STEP * (float)place;
    const uint32_t c = p.alive ? DUEL_RGB[team] : mix_rgb(DUEL_RGB[team], 0x101418, 0.45f);
    if (i == net_local(g)) hud_frame(h, x - 2.0f, HY - 2.0f, CARD + 4.0f, CARD + 4.0f, 8.0f, 2.0f, 0xFFFFFFFFu);
    hud_box_grad(h, x, HY, CARD, CARD, 7.0f, O(c), O(mix_rgb(c, 0x101418, 0.4f)), 135.0f);
    hud_box(h, x, HY, CARD, CARD, 7.0f, ui::SOLID, 2.0f);
    ui::face(h, x + 5.0f, HY + 5.0f, 30, p.ch, p.alive ? 0 : 1);
    if (!p.alive) {
      const float k = clampf((float)p.respawn / (float)DUEL_BACK, 0.0f, 1.0f);
      hud_rect(h, x + 4.0f, HY + CARD - 10.0f, CARD - 8.0f, 6.0f, 0x101418);
      hud_rect(h, x + 5.0f, HY + CARD - 9.0f, (CARD - 10.0f) * k, 4.0f, 0xFF2E2E);
    }
    if (((net_silent(g) >> i) & 1u) && blink(g, 10)) {
      hud_box(h, x + CARD - 21.0f, HY + 1.0f, 20.0f, 16.0f, 3.0f, A(0x101418, 0.85f));
      hud_icon(h, HI_WIFI, x + CARD - 20.0f, HY + 2.0f, O(0xFF4A3A));
    }
    // Who plays it: the number of the player, or PC.
    const char num[2] = { (char)('1' + i), 0 };
    const char* tag = d.cpu[i] ? "PC" : num;
    const float tw = d.cpu[i] ? 20.0f : 14.0f;
    hud_box(h, x - 3.0f, HY - 3.0f, tw, 14.0f, 3.0f, O(c));
    ui::text(h, x - 3.0f + tw * 0.5f, HY + 4.0f, HF_B10, O(0xFFFFFF), tag, 0.0f, 0);
    snprintf(buf, sizeof(buf), "%d", p.kills);
    stext(h, x + CARD * 0.5f, HY + CARD + 10.0f, HF_B13, ui::TX, buf, 0.0f, 0);
    // Power-ups of the crates: their pictures, under the number.
    int nb = 0;
    for (int k = 0; k < NPW_TIMED; ++k) nb += p.pw_t[k] > 0;
    if (nb > 0 && p.alive) {
      float px = x + CARD * 0.5f - (16.0f * (float)nb - 2.0f) * 0.5f;
      for (int k = 0; k < NPW_TIMED; ++k) {
        const int t = p.pw_t[k];
        if (t <= 0) continue;
        const bool off = t < PW_WARN && ((g.ui_tick >> 3) & 1u);
        hud_icon(h, HI_PW0 + k, px + 1.0f, HY + CARD + 21.0f, A(ui::SCRIM, 0.9f));
        hud_icon(h, HI_PW0 + k, px, HY + CARD + 20.0f, off ? A(PW_RGB[k], 0.35f) : O(PW_RGB[k]));
        px += 16.0f;
      }
    }
  }
  for (int t = 0; t < 2; ++t) {
    const float x = t ? 320.0f + DB_TIME * 0.5f : 320.0f - DB_TIME * 0.5f - DB_BOX;
    const bool pop = d.flash[t] > 0 && ((d.flash[t] >> 2) & 1);
    hud_box_grad(h, x, HY, DB_BOX, CARD, 7.0f, O(pop ? 0xFFFFFF : DUEL_RGB[t]), O(pop ? 0xFFFFFF : mix_rgb(DUEL_RGB[t], 0x101418, 0.35f)), 90.0f);
    snprintf(buf, sizeof(buf), "%d", d.score[t]);
    ui::text(h, x + DB_BOX * 0.5f, HY + CARD * 0.5f, HF_T32, O(pop ? DUEL_RGB[t] : 0xFFFFFF), buf, 0.0f, 0);
  }
  hud_box(h, 320.0f - DB_TIME * 0.5f + 4.0f, HY, DB_TIME - 8.0f, CARD, 7.0f, A(ui::SCRIM, 0.85f));
  if (d.state == DU_OVER) {
    ui::text(h, 320.0f, HY + CARD * 0.5f, HF_B16, O(blink(g, 20) ? ui::A2 : ui::TX), tr("OLTRE"), 1.0f, 0);
  } else {
    const int left = d.state == DU_READY ? DUEL_TIME : (d.state == DU_PLAY ? d.t : 0), sec = (left + 59) / 60;
    snprintf(buf, sizeof(buf), "%d:%d%d", sec / 60, sec % 60 / 10, sec % 60 % 10);
    ui::text(h, 320.0f, HY + CARD * 0.5f, HF_T25, O(sec <= 10 && d.state == DU_PLAY && blink(g, 15) ? 0xFF5A4A : ui::TX), buf, 1.0f, 0);
  }
  // The countdown, in the middle of the arena.
  if (d.state == DU_READY && d.t <= DUEL_READY && !g.paused) {
    snprintf(buf, sizeof(buf), "%d", (d.t + 59) / 60);
    ui::title(h, 320.0f, 208.0f, HF_T44, buf, 0.0f);
  }
}

// How opaque the player panels are: a hero in the north-west corner of a zone ends up under them, and there they let him through (from
// 1 down to TILES_SEEN as his bars go under; right: where the panels end).
const float TILES_SEEN = 0.3f;
float tiles_k(const Game& g, const Camera& cam, float right) {
  float k = 1.0f;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    float sx, sy;
    if (!p.active || !p.alive || !to_px(cam, v3(p.pos.x, p.pos.y + M.ch[p.ch].top + 0.15f, p.pos.z), &sx, &sy)) continue;
    const float under = clampf((HY + 105.0f - sy) / 25.0f, 0.0f, 1.0f) * clampf((right + 45.0f - sx) / 25.0f, 0.0f, 1.0f);
    k = fminf(k, 1.0f - (1.0f - TILES_SEEN) * under);
  }
  return k;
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
    const BossLook* bl = boss_look(b.alive ? b.type : g.L.boss);
    const int n = bl ? bl->bar_notches : 0;
    for (int j = 1; j <= n; ++j) hud_rect(h, x0 + floorf((float)j * W / (float)(n + 1)), y0, 2.0f, 14.0f, 0x18081E);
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

const char* task_targets_text(const Game& g) { return tr(level_style_info(g.L.style).targets_text); }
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
    const int n = MONSTER_LOOKS[m.type].mb_notches;
    for (int j = 1; j <= n; ++j) hud_rect(h, x0 + floorf((float)j * W / (float)(n + 1)), y0, 2.0f, 14.0f, 0x18081E);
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
      // "CARRO" (the escort of the style: "ROVER"...), the bar of its way (with a notch where the next
      // waves come) and why it stands still.
      const char* label = tr(level_style_info(g.L.style).escort_text);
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

// (0.8) A storm announced or blowing (Mars): two arrows on the edge of the screen where the wind comes from,
// pointing where it blows (they blink while it is announced).
void edge_pair(const Game& g, Hud* h, const Camera& cam, float yaw, uint32_t rgb);
void wind_arrows(const Game& g, Hud* h, const Camera& cam) {
  if (g.storm == STORM_NONE || (g.storm == STORM_WARN && blink(g, 8))) return;
  edge_pair(g, h, cam, g.storm_yaw, 0xFFB060);
}

// (0.11) A gust announced or blowing (Jupiter): the same two arrows where the wind comes from, pointing where it pushes (they
// blink while it is announced).
void gust_arrows(const Game& g, Hud* h, const Camera& cam) {
  if (g.gust == GUST_NONE || (g.gust == GUST_WARN && blink(g, 8))) return;
  edge_pair(g, h, cam, g.gust_yaw, 0xBFE8FF);
}

// (0.10) The sun announced or burning (Mercury): the same two arrows where its light comes from, pointing where it goes
// (towards the shade: it falls on the far side of the walls).
void sun_arrows(const Game& g, Hud* h, const Camera& cam) {
  if (g.sun == SUN_NONE || (g.sun == SUN_WARN && blink(g, 8))) return;
  edge_pair(g, h, cam, g.sun_yaw, 0xFFF0A0);
}

// Two arrows on the edge of the screen on the side something comes from, pointing where it goes (towards yaw).
void edge_pair(const Game& g, Hud* h, const Camera& cam, float yaw, uint32_t rgb) {
  const Vec3 c = g_view, d = dir_yaw(yaw);
  float ax0, ay0, ax1, ay1;
  if (!to_px(cam, c, &ax0, &ay0) || !to_px(cam, c + d * 2.0f, &ax1, &ay1)) return;
  float dx = ax1 - ax0, dy = ay1 - ay0;
  const float l = sqrtf(dx * dx + dy * dy);
  if (l < 1e-3f) return;
  dx /= l;
  dy /= l;
  const float X0 = 40.0f, X1 = 600.0f, Y0 = 110.0f, Y1 = 428.0f, CX = 320.0f, CY = 262.0f;
  float t = 1e30f;                                    // from the middle towards where the wind comes from
  if (-dx > 1e-4f) t = fminf(t, (X1 - CX) / -dx);
  if (-dx < -1e-4f) t = fminf(t, (X0 - CX) / -dx);
  if (-dy > 1e-4f) t = fminf(t, (Y1 - CY) / -dy);
  if (-dy < -1e-4f) t = fminf(t, (Y0 - CY) / -dy);
  int k = (int)floorf(atan2f(dy, dx) / (3.14159265f / 4.0f) + 0.5f);
  k = ((k % 8) + 8) % 8;
  const float sway = 4.0f * d_sin((float)g.ui_tick * 0.25f);
  for (int s = -1; s <= 1; s += 2) {
    const float ax = CX - dx * (t - 4.0f + sway) - dy * 16.0f * (float)s, ay = CY - dy * (t - 4.0f + sway) + dx * 16.0f * (float)s;
    hud_icon(h, HI_ARW0 + k, ax - 10.0f + 1.0f, ay - 10.0f + 1.0f, A(ui::SCRIM, 0.9f));
    hud_icon(h, HI_ARW0 + k, ax - 10.0f, ay - 10.0f, O(rgb));
  }
}

void build_play_hud(const Game& g, Hud* h, const Camera& cam) {
  char buf[64];
  // Above the monsters that were hit: how much health is left.
  for (int k = 0; k < MAX_MONSTERS; ++k) {
    const Monster& m = g.mo[k];
    if (!m.alive || m.rise > 0 || m.shown <= 0 || !monster_drawn(g, m) || m.elite || m.under) continue;   // (0.6) the mini-boss has its bar at the top; (0.7) none under the ground
    float sx, sy;
    const float top = MONS[m.type].flying ? m.fly + 0.45f : monster_draw_top(m) + 0.1f;
    if (!to_px(cam, v3(m.pos.x, top, m.pos.z), &sx, &sy)) continue;
    const float W = MONSTER_LOOKS[m.type].bar_w, w = clampf(m.hp / m.hp_max, 0.0f, 1.0f) * W;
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
        stext(h, sx, sy - 24.0f, HF_T32, ui::PLAYER[duel_hue(g, i)], buf, 0.0f, 0);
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
    if (g.duel.on) {
      duel_board(g, h);                  // (0.15) Contro: teams, score, time
    } else {
      const int c0 = h->n, s0 = h->ns;
      const float right = n > 0 ? player_icons(g, h) : HX - 12.0f;
      hud_fade(h, c0, s0, tiles_k(g, cam, right));
      top_line(g, h, right + 12.0f);
      task_line(g, h, right + 12.0f);    // (0.6) task of the zone, or the mini-boss
    }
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
    if (!g.duel.on) mate_arrows(g, h, cam);      // (0.15: in Contro they are all in the picture)
    wind_arrows(g, h, cam);      // (0.8) a storm
    sun_arrows(g, h, cam);       // (0.10) the sun
    gust_arrows(g, h, cam);      // (0.11) a gust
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

// Tests (0.15), in the current language: the board of Contro stays within the TV margin and clear of the battery, OLTRE in its box, the big
// messages of the match in the band.
bool duel_layout_ok(char* why, int n) {
  auto bad = [&](const char* what, float w, float max) {
    snprintf(why, (size_t)n, "contro, %s: %.0f pixel su %.0f", what, (double)w, (double)max);
    return false;
  };
  if (n > 0) why[0] = 0;
  if (DB_X < HX || DB_X + DB_W > 640.0f - HX - 70.0f) return bad("tabellone", DB_X + DB_W, 640.0f - HX - 70.0f);
  if (hud_text_w(HF_T32, "88", 0.0f) > DB_BOX - 6.0f) return bad("punteggio", hud_text_w(HF_T32, "88", 0.0f), DB_BOX - 6.0f);
  if (hud_text_w(HF_B16, tr("OLTRE"), 1.0f) > DB_TIME - 14.0f) return bad(tr("OLTRE"), hud_text_w(HF_B16, tr("OLTRE"), 1.0f), DB_TIME - 14.0f);
  if (hud_text_w(HF_T25, "8:88", 1.0f) > DB_TIME - 14.0f) return bad("tempo", hud_text_w(HF_T25, "8:88", 1.0f), DB_TIME - 14.0f);
  static const char* const BIG[4] = { "VINCONO I ROSSI!", "VINCONO I BLU!", "SUPPLEMENTARI!", "VIA!" };
  for (const char* m : BIG)
    if (hud_text_w(HF_T32, tr(m), 3.0f) > 600.0f) return bad(tr(m), hud_text_w(HF_T32, tr(m), 3.0f), 600.0f);
  static const char* const SMALL[2] = { "vince chi elimina di più", "vince la prima eliminazione" };
  for (const char* m : SMALL)
    if (hud_text_w(HF_S15, tr(m), 0.5f) > 600.0f) return bad(tr(m), hud_text_w(HF_S15, tr(m), 0.5f), 600.0f);
  return true;
}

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
  // (0.7) The targets and the escort of every map style.
  for (int style = 0; style < NSTYLES; ++style) {
    snprintf(buf, sizeof(buf), tr(level_style_info(style).targets_text), LV_MAX_TARGETS, LV_MAX_TARGETS);
    const float w = hud_text_w(HF_B13, buf, 1.5f) + 10.0f + TASK_PIP * (float)LV_MAX_TARGETS;
    if (w > room) return bad("riga del compito", buf, w, room);
  }
  snprintf(buf, sizeof(buf), tr("RESISTETE %d:%d%d"), 3, 0, 0);
  float w = hud_text_w(HF_B13, buf, 1.5f) + 12.0f + TASK_BAR_W + 2.0f;
  if (w > room) return bad("riga del compito", buf, w, room);
  for (int style = 0; style < NSTYLES; ++style)
    for (int why_k = CART_ALONE; why_k <= CART_BLOCKED; ++why_k) {
      const char* label = tr(level_style_info(style).escort_text);
      snprintf(buf, sizeof(buf), "%s + %s", label, cart_hint(why_k));
      w = hud_text_w(HF_B13, label, 1.5f) + 12.0f + TASK_BAR_W + 12.0f + hud_text_w(HF_S13, cart_hint(why_k), 0.5f);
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

// (0.10) Mercury: the shade of the sun on the ground, as View::sun_shade: what the game protects (Game::sun_shade), on every
// cell of it one stands on (also the rubble of a crate broken and of a coil knocked down before the sun came: ground in the
// shade), in three layers by how far behind its wall a cell is now (lee_cells 1, 2, 3 cells deep; 1 for a cell whose wall
// went down after the announcement: it shades till the flare is over), with a softer edge where the shade ends, inside the
// cell it protects (towards the cells in the sun; against a wall none); the cells 'n' out of the lee of a wall are the
// floor of the night (level_mesh.cpp). Built again when the shade of the game changes or another map is loaded
// (View::sun_key).
namespace {

uint32_t sun_shade_key(const View& v, const Game& g) {
  if (!g.level_ok || g.sun == SUN_NONE) return 0;
  uint32_t bits;
  memcpy(&bits, &g.sun_yaw, sizeof(bits));
  uint32_t h = ((v.lm_serial * 2654435761u) ^ (bits * 40503u)) * 16777619u;
  const uint8_t* s = &g.sun_shade[0][0];
  for (size_t i = 0; i < sizeof(g.sun_shade); ++i) h = (h ^ s[i]) * 16777619u;
  return h | 1u;
}

bool shade_bit(const uint8_t b[LV_MAX_H][(LV_MAX_W + 7) / 8], const Level& L, int cx, int cz) {
  return cx >= 0 && cz >= 0 && cx < L.W && cz < L.H && ((b[cz][cx >> 3] >> (cx & 7)) & 1u) != 0u;
}

uint8_t g_lee[4][LV_MAX_H][(LV_MAX_W + 7) / 8];   // (scratch of sun_shade_build: the cells 0, 1, 2, 3 behind a wall)

// The layer (1, 2, 3) the shade of cell (cx, cz) is drawn in; 0: not drawn (in the sun, a cell 'n' out of the lee of a wall,
// a cell nobody stands on).
int shade_layer(const Game& g, int cx, int cz) {
  const Level& L = g.L;
  if (!shade_bit(g.sun_shade, L, cx, cz)) return 0;
  const int c = L.cell[cz][cx];
  const bool ground = c == C_FLOOR || c == C_PATH || c == C_BUSH || c == C_GRASS || c == C_PLATFORM || c == C_CRUST || c == C_TRAMP ||
                      (c == C_GATE && level_stand_top(&L, cx, cz) <= 0.01f) ||                       // (not on a closed gate)
                      ((c == C_BREAK || c == C_TARGET) && level_walk_top(&L, cx, cz) <= 0.01f);   // (rubble)
  if (!ground || (level_night(&L, cx, cz) && !shade_bit(g_lee[3], L, cx, cz))) return 0;
  return shade_bit(g_lee[1], L, cx, cz) ? 1 : (shade_bit(g_lee[2], L, cx, cz) ? 2 : (shade_bit(g_lee[3], L, cx, cz) ? 3 : 1));
}

// The shade of cell (cx, cz) in layer d, into the mesh being built: on each side towards a cell in the sun (not a wall) the
// softer edge inside this cell; towards a deeper layer the softer edge on it (it protects too: while the shade grows, then
// under its own shade).
void shade_cell(const Game& g, int cx, int cz, int d, uint32_t core_rgb, uint32_t edge_rgb) {
  const Level& L = g.L;
  const float EDGE = 0.16f;
  static const int SIDE[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
  const Vec3 ctr = cell_center(&L, cx, cz);
  const float x0 = ctr.x - 0.5f, z0 = ctr.z - 0.5f, x1 = x0 + 1.0f, z1 = z0 + 1.0f;
  const float y = level_stand_top(&L, cx, cz), yc = y + 0.014f, ye = y + 0.01f;
  bool soft[4];
  for (int s = 0; s < 4; ++s) {
    const int nx = cx + SIDE[s][0], nz = cz + SIDE[s][1];
    soft[s] = !shade_bit(g.sun_shade, L, nx, nz) && level_solid_top(&L, nx, nz) < CRATE_H - 0.01f;
    if (soft[s] || shade_layer(g, nx, nz) <= d) continue;
    if (s == 0) flat_quad(v3(x0 - EDGE, ye, z0), v3(x0, ye, z0), v3(x0, ye, z1), v3(x0 - EDGE, ye, z1), edge_rgb);
    if (s == 1) flat_quad(v3(x1, ye, z0), v3(x1 + EDGE, ye, z0), v3(x1 + EDGE, ye, z1), v3(x1, ye, z1), edge_rgb);
    if (s == 2) flat_quad(v3(x0, ye, z0 - EDGE), v3(x1, ye, z0 - EDGE), v3(x1, ye, z0), v3(x0, ye, z0), edge_rgb);
    if (s == 3) flat_quad(v3(x0, ye, z1), v3(x1, ye, z1), v3(x1, ye, z1 + EDGE), v3(x0, ye, z1 + EDGE), edge_rgb);
  }
  const float a0 = soft[0] ? x0 + EDGE : x0, a1 = soft[1] ? x1 - EDGE : x1, b0 = soft[2] ? z0 + EDGE : z0, b1 = soft[3] ? z1 - EDGE : z1;
  flat_quad(v3(a0, yc, b0), v3(a1, yc, b0), v3(a1, yc, b1), v3(a0, yc, b1), core_rgb);
  if (soft[0]) flat_quad(v3(x0, ye, z0), v3(a0, ye, z0), v3(a0, ye, z1), v3(x0, ye, z1), edge_rgb);
  if (soft[1]) flat_quad(v3(a1, ye, z0), v3(x1, ye, z0), v3(x1, ye, z1), v3(a1, ye, z1), edge_rgb);
  if (soft[2]) flat_quad(v3(a0, ye, z0), v3(a1, ye, z0), v3(a1, ye, b0), v3(a0, ye, b0), edge_rgb);
  if (soft[3]) flat_quad(v3(a0, ye, b1), v3(a1, ye, b1), v3(a1, ye, z1), v3(a0, ye, z1), edge_rgb);
}

void sun_shade_build(View& v, const Game& g) {
  const uint32_t key = sun_shade_key(v, g);
  if (key == v.sun_key) return;
  for (auto& layer : v.sun_shade)
    for (Mesh& m : layer) mesh_free(&m);
  v.sun_key = key;
  if (!key) return;
  const uint32_t core_rgb = style_shade(g.L.style), edge_rgb = style_shade_soft(g.L.style);   // (any style: a map with "sole:")
  const Level& L = g.L;
  memset(g_lee[0], 0, sizeof(g_lee[0]));
  for (int d = 1; d <= 3; ++d) lee_cells(&L, g.sun_yaw, d, g_lee[d]);
  for (int d = 1; d <= 3; ++d)
    for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {     // (a block of LV_CHUNK x LV_CHUNK cells: the renderers leave it out off the screen)
      const int bx0 = (k % VIEW_SUN_COLS) * LV_CHUNK, bz0 = (k / VIEW_SUN_COLS) * LV_CHUNK;
      bool any = false;
      for (int cz = bz0; cz < bz0 + LV_CHUNK && cz < L.H && !any; ++cz)
        for (int cx = bx0; cx < bx0 + LV_CHUNK && cx < L.W && !any; ++cx) any = shade_layer(g, cx, cz) == d;
      if (!any) continue;
      begin();
      unlit(true);
      for (int cz = bz0; cz < bz0 + LV_CHUNK && cz < L.H; ++cz)
        for (int cx = bx0; cx < bx0 + LV_CHUNK && cx < L.W; ++cx)
          if (shade_layer(g, cx, cz) == d) shade_cell(g, cx, cz, d, core_rgb, edge_rgb);
      v.sun_shade[d - 1][k] = end();
    }
}

// (0.11) Jupiter: the lee of the gust on the ground, as View::gust_lee: what the game protects (Game::gust_lee), on every cell of
// it one stands on (whole cells: the hero whose middle is in one is out of the wind), in the colour of style_lee (any style: a
// map with "raffica:"); in the blocks of the shade of the sun. Built again when the lee of the game changes or another map is
// loaded (View::gust_key).
uint32_t gust_lee_key(const View& v, const Game& g) {
  if (!g.level_ok || g.gust == GUST_NONE) return 0;
  uint32_t bits;
  memcpy(&bits, &g.gust_yaw, sizeof(bits));
  uint32_t h = ((v.lm_serial * 2654435761u) ^ (bits * 40503u) ^ 0x6A09E667u) * 16777619u;
  const uint8_t* s = &g.gust_lee[0][0];
  for (size_t i = 0; i < sizeof(g.gust_lee); ++i) h = (h ^ s[i]) * 16777619u;
  return h | 1u;
}

bool lee_ground(const Game& g, int cx, int cz) {
  const Level& L = g.L;
  if (!shade_bit(g.gust_lee, L, cx, cz)) return false;
  const int c = L.cell[cz][cx];
  return c == C_FLOOR || c == C_PATH || c == C_BUSH || c == C_GRASS || c == C_PLATFORM || c == C_CRUST || c == C_TRAMP ||
         (c == C_GATE && level_stand_top(&L, cx, cz) <= 0.01f) || ((c == C_BREAK || c == C_TARGET) && level_walk_top(&L, cx, cz) <= 0.01f);
}

void gust_lee_build(View& v, const Game& g) {
  const uint32_t key = gust_lee_key(v, g);
  if (key == v.gust_key) return;
  for (Mesh& m : v.gust_lee) mesh_free(&m);
  v.gust_key = key;
  if (!key) return;
  const uint32_t rgb = style_lee(g.L.style);
  const Level& L = g.L;
  for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) {
    const int bx0 = (k % VIEW_SUN_COLS) * LV_CHUNK, bz0 = (k / VIEW_SUN_COLS) * LV_CHUNK;
    bool any = false;
    for (int cz = bz0; cz < bz0 + LV_CHUNK && cz < L.H && !any; ++cz)
      for (int cx = bx0; cx < bx0 + LV_CHUNK && cx < L.W && !any; ++cx) any = lee_ground(g, cx, cz);
    if (!any) continue;
    begin();
    unlit(true);
    for (int cz = bz0; cz < bz0 + LV_CHUNK && cz < L.H; ++cz)
      for (int cx = bx0; cx < bx0 + LV_CHUNK && cx < L.W; ++cx) {
        if (!lee_ground(g, cx, cz)) continue;
        const Vec3 ctr = cell_center(&L, cx, cz);
        const float y = level_stand_top(&L, cx, cz) + 0.016f;
        flat_quad(v3(ctr.x - 0.5f, y, ctr.z - 0.5f), v3(ctr.x + 0.5f, y, ctr.z - 0.5f), v3(ctr.x + 0.5f, y, ctr.z + 0.5f),
                  v3(ctr.x - 0.5f, y, ctr.z + 0.5f), rgb);
      }
    v.gust_lee[k] = end();
  }
}

// How many layers of the shade show now: while the sun is announced it grows from the walls, in the flare all of it.
int sun_shade_layers(const Game& g) {
  if (g.sun == SUN_FLARE) return 3;
  if (g.sun != SUN_WARN) return 0;
  return 1 + (int)(2.999f * clampf((float)g.sun_t / (float)SUN_WARN_FRAMES, 0.0f, 1.0f));
}

// How far the sun has risen (0 none, 1 in the flare): the sky whitens and the light comes from it.
float sun_look(const Game& g) {
  if (g.sun == SUN_FLARE) return 1.0f;
  if (g.sun != SUN_WARN) return 0.0f;
  return clampf((float)g.sun_t / (float)SUN_WARN_FRAMES, 0.0f, 1.0f);
}

}  // namespace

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
  // (0.8) A sand storm (Mars): the veil over the world, with the marks on the ground and the running sand
  // drawn over it (they come last: haze_from); a boss that darkens everything (the eclipse, BossLook::gloom):
  // its dark veil, over the storm's if there is one; without them everything as before.
  const float storm = g.level_ok ? storm_look(g) : 0.0f;
  const float gloom = g.level_ok ? boss_gloom(g) : 0.0f;
  // (0.9) The air of a style (Venus: StyleAir): its sky and its veil, in play (0: the blue sky, no veil).
  const StyleAir air = g.level_ok ? level_style_info(g.L.style).air : StyleAir{};
  const uint32_t veil = g.screen == SC_PLAY ? air.veil : 0;
  fd->haze_top = fd->haze_bot = 0;
  fd->haze_from = 0;
  if (g.level_ok) sun_shade_build(v, g);   // (0.10) Mercury: the shade of the sun, when it comes from another side
  if (g.level_ok) gust_lee_build(v, g);    // (0.11) Jupiter: the lee of the gust, when it comes
  if (g.level_ok) {
    push_world(v, g);
    push_hot(v, g);           // (0.9) Venus: what moves on the ground that burns
    if (g.screen == SC_PLAY && v.sun_key)    // (0.10) Mercury: the shade of the sun, above the ground, below the marks
      for (int d = 0; d < sun_shade_layers(g); ++d)
        for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) push(&v.sun_shade[d][k], xf_identity());   // (the empty blocks: not pushed)
    if (g.screen == SC_PLAY && v.gust_key)   // (0.11) Jupiter: the lee of the gust, above the ground, below the marks
      for (int k = 0; k < VIEW_SUN_CHUNKS; ++k) push(&v.gust_lee[k], xf_identity());
    if (g.screen == SC_PLAY && g.L.ndrafts > 0) push_drafts(v, g);   // (0.11) the updrafts
    if (g.screen == SC_PLAY && g.L.flow_cells > 0) push_flows(v, g);  // (0.14) the sea currents
    if ((g.screen == SC_PLAY || g.screen == SC_ARENA) && g.L.nslides > 0) push_slides(v, g);   // (0.12) the blocks that slide
    if (g.screen == SC_PLAY) {
      for (int i = 0; i < MAX_PLAYERS; ++i) push_player(v, g, i);
      for (int k = 0; k < MAX_MONSTERS; ++k)
        if (g.mo[k].type != MO_RIVALE) push_monster(v, g, k);        // (0.15: the doubles of the heroes in Contro are not drawn)
      push_explorer(v, g);
      push_boss(g);
      push_shots(v, g);
      push_gust(g, gust_look(g));   // (0.11) Jupiter: the wind of a gust
      if (storm > 0.0f || gloom > 0.0f || veil != 0) {
        push_particles(g);
        fd->haze_from = g_n;
        if (storm > 0.0f) {
          fd->haze_top = hud_a(STORM_HAZE_TOP, 0.62f * storm);
          fd->haze_bot = hud_a(STORM_HAZE_BOT, 0.34f * storm);
        }
        if (veil != 0) {                    // (0.9) the dense, warm air of Venus (lighter nearer), under a storm's
          const float va = (float)(veil >> 24) / 255.0f;
          fd->haze_top = storm > 0.0f ? veil_over(hud_a(veil & 0xFFFFFFu, va), STORM_HAZE_TOP, 0.62f * storm) : hud_a(veil & 0xFFFFFFu, va);
          fd->haze_bot = storm > 0.0f ? veil_over(hud_a(veil & 0xFFFFFFu, 0.55f * va), STORM_HAZE_BOT, 0.34f * storm) : hud_a(veil & 0xFFFFFFu, 0.55f * va);
        }
        if (gloom > 0.0f) {
          fd->haze_top = veil_over(fd->haze_top, GLOOM_HAZE_TOP, GLOOM_ALPHA_TOP * gloom);
          fd->haze_bot = veil_over(fd->haze_bot, GLOOM_HAZE_BOT, GLOOM_ALPHA_BOT * gloom);
        }
        push_markers(g);
        if (storm > 0.0f) push_sand(v, g, storm);
      } else {
        push_markers(g);
      }
    } else if (g.screen == SC_STATS) {
      push_stats_chars(g);
    } else if (g.screen == SC_DUEL) {
      push_duel_chars(g);
    } else if (g.screen == SC_FINALE) {
      push_finale(g);
    } else if (g.screen != SC_ARENA) {
      push_menu_chars(g);
    }
    if (storm <= 0.0f && gloom <= 0.0f && veil == 0) push_particles(g);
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
  fd->sky_top = air.sky_top ? air.sky_top : 0x6FB8F0;   // (0.9) the yellow sky of Venus
  fd->sky_bot = air.sky_top ? air.sky_bot : 0xDCF0FF;
  if (g.screen == SC_FINALE) fd->sky_top = fd->sky_bot = 0x070311;      // (1.0) the camera looks up over the edge of the Moon's black sky
  if (storm > 0.0f) {                       // (0.8) an orange sky in a storm
    const float k = clampf(storm * 1.6f, 0.0f, 1.0f);
    fd->sky_top = mix_rgb(0x6FB8F0, 0xC0703A, k);
    fd->sky_bot = mix_rgb(0xDCF0FF, 0xF2B67A, k);
  }
  if (gloom > 0.0f) {                       // (0.8) a dark red-violet sky in the eclipse
    fd->sky_top = mix_rgb(fd->sky_top, GLOOM_SKY_TOP, gloom);
    fd->sky_bot = mix_rgb(fd->sky_bot, GLOOM_SKY_BOT, gloom);
  }
  // (0.10) Mercury: the black sky whitens, the hard light comes from the sun (on a hand-made map with "sole:" and the style
  // of another planet its sky whitens towards Mercury's: style_sun_sky).
  const float sun = g.level_ok && g.screen == SC_PLAY ? sun_look(g) : 0.0f;
  if (sun > 0.0f) {
    const uint32_t white = style_sun_sky(g.L.style);
    fd->sky_top = mix_rgb(fd->sky_top, white, 0.35f * sun);
    fd->sky_bot = mix_rgb(fd->sky_bot, white, 0.8f * sun);
    const Vec3 d = dir_yaw(g.sun_yaw);
    fd->light = normalize(fd->light + (v3(-d.x * 0.62f, 0.78f, -d.z * 0.62f) - fd->light) * sun);
  }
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

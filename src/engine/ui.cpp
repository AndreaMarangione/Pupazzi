#include "engine/ui.h"
#include "engine/lang.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace ui {

const uint32_t PLAYER[4] = { 0xE8463C, 0x3C82E8, 0x3FC04A, 0xF2C230 };

namespace {

inline uint32_t A(uint32_t rgb, float a) { return hud_a(rgb, a); }
inline uint32_t O(uint32_t rgb) { return HUD_OPAQUE(rgb); }
inline uint32_t clear_of(uint32_t argb) { return argb & 0xFFFFFFu; }   // same color, transparent

uint32_t mix(uint32_t a, uint32_t b, float t) {
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    const float ca = (float)((a >> s) & 255u), cb = (float)((b >> s) & 255u);
    out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << s;
  }
  return out;
}

// Gray of the same brightness (squeezed a bit toward the middle), like the faces of whoever is out.
uint32_t gray(uint32_t c) {
  const unsigned r = (c >> 16) & 255u, g = (c >> 8) & 255u, b = c & 255u;
  const unsigned v = 60u + (r * 77u + g * 150u + b * 29u) / 256u * 100u / 255u;
  return (v << 16) | (v << 8) | v;
}

uint32_t alpha_mul(uint32_t argb, float a) {
  const float al = (float)(argb >> 24) * a;
  return ((uint32_t)(al + 0.5f) << 24) | (argb & 0xFFFFFFu);
}

const float SKEW = 0.2679f;   // tan(15 degrees): the slanted notches of the mockups (skewX(-15deg))

}  // namespace

void scrim_top(Hud* h, float hh) { hud_box_grad(h, 0, 0, 640, hh, 0, A(SCRIM, 0.7f), A(SCRIM, 0.0f), 180.0f); }
void scrim_bottom(Hud* h, float hh) { hud_box_grad(h, 0, 480.0f - hh, 640, hh, 0, A(SCRIM, 0.0f), A(SCRIM, 0.72f), 180.0f); }
void overlay(Hud* h, float a) { hud_box(h, 0, 0, 640, 480, 0, A(SCRIM, a)); }

namespace {

// Code point that ends at s[len - 1] (and where it starts).
uint32_t cp_before(const char* s, int len, int* start) {
  int i = len - 1;
  while (i > 0 && ((unsigned char)s[i] & 0xC0u) == 0x80u) --i;
  const char* p = s + i;
  *start = i;
  return hud_utf8_next(p);
}

// Chinese and Japanese: no line break before closing punctuation and small kana,
// nor after opening punctuation.
bool no_start(uint32_t c) {
  static const uint32_t L[] = { 0x3001, 0x3002, 0xFF0C, 0xFF0E, 0xFF01, 0xFF1F, 0xFF1A, 0xFF1B, 0xFF09, 0x300D, 0x300F, 0x3011,
                                0x3015, 0x3009, 0x300B, 0x30FC, 0x3005, 0x3041, 0x3043, 0x3045, 0x3047, 0x3049, 0x3063, 0x3083,
                                0x3085, 0x3087, 0x308E, 0x30A1, 0x30A3, 0x30A5, 0x30A7, 0x30A9, 0x30C3, 0x30E3, 0x30E5, 0x30E7,
                                0x30EE, 0x30F5, 0x30F6, 0x30FB, 0x301C, 0x2026, '!', '?', ':', ';', ',', '.', ')', '%' };
  for (uint32_t x : L)
    if (x == c) return true;
  return false;
}
bool no_end(uint32_t c) { return c == 0xFF08 || c == 0x300C || c == 0x300E || c == 0x3010 || c == 0x3014 || c == 0x3008 || c == 0x300A; }

float width_of(const char* s, int n, int face, float track) {
  char tmp[WRAP_LEN * 2];
  if (n > (int)sizeof(tmp) - 1) n = (int)sizeof(tmp) - 1;
  memcpy(tmp, s, (size_t)n);
  tmp[n] = 0;
  return hud_text_w(face, tmp, track);
}

}  // namespace

const char* fit(char* dst, int n, const char* s, int face, float track, float w, const char* ell) {
  snprintf(dst, (size_t)n, "%s", s);
  if (hud_text_w(face, dst, track) <= w) return dst;
  const int el = (int)strlen(ell);
  int len = (int)strlen(dst);
  while (len > 0) {
    // Remove a whole character; a Hindi word goes away entirely (half of it cannot be composed).
    int start;
    const bool deva = hud_is_deva(cp_before(dst, len, &start));
    len = start;
    while (deva && len > 0) {
      const bool more = hud_is_deva(cp_before(dst, len, &start));
      if (!more) break;
      len = start;
    }
    while (len > 0 && dst[len - 1] == ' ') --len;
    if (len + el + 1 > n) continue;
    memcpy(dst + len, ell, (size_t)el + 1);
    if (hud_text_w(face, dst, track) <= w) return dst;
  }
  snprintf(dst, (size_t)n, "%s", ell);
  return dst;
}

int wrap(const char* s, float w, int face, float track, char (*out)[WRAP_LEN], int max, bool* cut) {
  int n = 0;
  if (cut) *cut = false;
  while (*s == ' ') ++s;
  while (*s && n < max) {
    // Where a line can break: at spaces and between two Chinese or Japanese characters. The line
    // is the longest that fits in w; the next line starts after the spaces.
    int best = 0, best_next = 0;
    uint32_t prev = 0;
    for (const char* p = s;;) {
      const char* q = p;
      const uint32_t c = *p ? hud_utf8_next(q) : 0;
      int end = -1, next = -1;
      if (!c) {
        end = next = (int)(p - s);
      } else if (c == ' ') {
        end = (int)(p - s);
        const char* t = p;
        while (*t == ' ') ++t;
        next = (int)(t - s);
      } else if (p > s && hud_is_cjk(prev) && hud_is_cjk(c) && !no_start(c) && !no_end(prev)) {
        end = next = (int)(p - s);
      }
      if (end > 0) {
        if (end >= WRAP_LEN - 1 || (best > 0 && width_of(s, end, face, track) > w)) break;
        best = end;
        best_next = next;
        if (best > 0 && width_of(s, end, face, track) > w) break;      // the first one is already too long
      }
      if (!c) break;
      if (c == ' ') {
        while (*q == ' ') ++q;
        prev = ' ';
      } else {
        prev = c;
      }
      p = q;
    }
    if (best == 0 || width_of(s, best, face, track) > w) {
      // Already the first piece is wider than the line: it is split where the line ends and the rest
      // goes below (nothing is lost); a Hindi word, composed as a whole, is not split: the dots.
      // In any case cut says so (in the tests it is a text to shorten).
      if (cut) *cut = true;
      int run = 0;
      bool deva = false;
      for (const char* p = s; *p && *p != ' ';) {
        const char* q = p;
        deva |= hud_is_deva(hud_utf8_next(q));
        if ((int)(q - s) >= WRAP_LEN - 1) break;
        run = (int)(q - s);
        p = q;
      }
      best = deva ? run : 0;
      for (const char* p = s; !deva && (int)(p - s) < run;) {
        const char* q = p;
        hud_utf8_next(q);
        if (best > 0 && width_of(s, (int)(q - s), face, track) > w) break;
        best = (int)(q - s);
        p = q;
      }
      if (best == 0) {
        const char* q = s;
        hud_utf8_next(q);
        best = (int)(q - s);
      }
      best_next = best;
      while (s[best_next] == ' ') ++best_next;
    }
    if (s[best_next] && n == max - 1) {             // not everything fits: the last line with the dots
      fit(out[n], WRAP_LEN, s, face, track, w);
      if (cut) *cut = true;
      return n + 1;
    }
    char line[WRAP_LEN];
    memcpy(line, s, (size_t)best);
    line[best] = 0;
    fit(out[n], WRAP_LEN, line, face, track, w);
    ++n;
    s += best_next;
    while (*s == ' ') ++s;
  }
  if (*s && cut) *cut = true;
  return n;
}

void text(Hud* h, float x, float cy, int face, uint32_t argb, const char* s, float track, int align) {
  hud_text(h, x, hud_mid(face, cy), face, argb, s, track, align);
}

void title(Hud* h, float cx, float top, int face, const char* s, float track, bool deco, float alpha) {
  const float size = (float)hud_face_size(face), cy = top + size * 0.5f, base = hud_mid(face, cy);
  const float tw = hud_text_w(face, s, track);
  float tx = cx - tw * 0.5f;
  if (deco) {
    const float total = tw + 2.0f * (6.0f + 12.0f + 34.0f + 12.0f);
    float x = cx - total * 0.5f;
    for (int side = 0; side < 2; ++side) {
      const float dot = side == 0 ? x : x + total - 6.0f;
      const float ln = side == 0 ? x + 18.0f : x + total - 18.0f - 34.0f;
      hud_ellipse(h, dot + 3.0f, cy, 3.0f, 3.0f, A(L1, 0.8f * alpha), 8.0f);
      hud_ellipse(h, dot + 3.0f, cy, 3.0f, 3.0f, A(L1, alpha));
      if (side == 0) hud_box_grad(h, ln, cy - 1.0f, 34.0f, 2.0f, 0, A(L1, 0.0f), A(L1, alpha), 90.0f);
      else hud_box_grad(h, ln, cy - 1.0f, 34.0f, 2.0f, 0, A(L1, alpha), A(L1, 0.0f), 90.0f);
    }
    tx = x + 64.0f;
  }
  hud_text(h, tx, base + 2.0f, face, A(TDROP, alpha), s, track);
  hud_text_glow(h, tx, base, face, alpha_mul(TGLOW, alpha), s, track);
  hud_text(h, tx, base, face, A(0xFFFFFF, alpha), s, track);
}

// Panels as in the mockups (almost opaque background over the gradient border, which barely shows
// through), but in only two passes: the background already blended with the border, opaque,
// reaching one pixel under the frame, then the frame. The same result without drawing the whole
// inside twice.
void panel(Hud* h, float x, float y, float w, float hh, float cut, uint32_t fill, bool glow, float bw) {
  if (glow) hud_glow(h, x, y, w, hh, cut, 10.0f, GLOW);
  const float fa = (float)(fill >> 24) / 255.0f;
  hud_box_grad(h, x, y, w, hh, cut, O(mix(L1, fill, fa)), O(mix(L2, fill, fa)), 135.0f, bw - 1.0f);
  hud_frame_grad(h, x, y, w, hh, cut, bw, O(L1), O(L2), 135.0f);
}

void panel_off(Hud* h, float x, float y, float w, float hh, float cut, uint32_t border, uint32_t fill) {
  hud_box(h, x, y, w, hh, cut, O(mix(border, fill, (float)(fill >> 24) / 255.0f)), 0.5f);
  hud_frame(h, x, y, w, hh, cut, 1.5f, O(border));
}

void card_sel(Hud* h, float x, float y, float w, float hh, float cut) {
  hud_glow(h, x, y, w, hh, cut, 10.0f, GLOW);
  hud_box_grad(h, x, y, w, hh, cut, O(CARD_A), O(CARD_B), 160.0f, 1.0f);
  hud_frame_grad(h, x, y, w, hh, cut, 2.0f, O(L1), O(L2), 135.0f);
}

void bar_sel(Hud* h, float x, float y, float w, float hh, float cut, bool glow) {
  if (glow) hud_glow(h, x, y, w, hh, cut, 10.0f, GLOW);
  hud_box_grad(h, x, y, w, hh, cut, O(L1), O(L2), 90.0f);
}

void button(Hud* h, float cx, float y, float w, float hh, const char* s, int face, float track, bool sel) {
  const float x = cx - w * 0.5f;
  if (sel) {
    bar_sel(h, x, y, w, hh, 12.0f, true);
  } else {
    hud_box(h, x, y, w, hh, 12.0f, BASE);
    hud_frame(h, x, y, w, hh, 12.0f, 1.5f, O(DIM));
  }
  text(h, cx, y + hh * 0.5f, face, O(sel ? ON : BTX), s, track, 0);
}

void sep(Hud* h, float x, float y, float w) {
  hud_box_grad(h, x, y, w * 0.5f, 1.0f, 0, clear_of(SEPC), SEPC, 90.0f);
  hud_box_grad(h, x + w * 0.5f, y, w * 0.5f, 1.0f, 0, SEPC, clear_of(SEPC), 90.0f);
}

float key(Hud* h, float x, float cy, const char* s, uint32_t color) {
  hud_ring(h, x + 11.0f, cy, 11.0f, 11.0f, 1.5f, O(color));
  text(h, x + 11.0f, cy, HF_B12, O(color), s, 0.0f, 0);
  return 22.0f;
}

void footer(Hud* h, const char* const* items, int n) {
  const float cy = 480.0f - SAFE_Y - 11.0f;
  float x = SAFE_X;
  for (int i = 0; i + 1 < n; i += 2) {
    if (i > 0) x += 8.0f;
    x += (items[i][1] ? keycap(h, x, cy, items[i], true) : key(h, x, cy, items[i])) + 7.0f;   // START: rectangular button
    text(h, x, cy, HF_S14, O(FTX), items[i + 1], 0.5f);
    x += hud_text_w(HF_S14, items[i + 1], 0.5f) + 7.0f;
  }
}

void version(Hud* h, const char* v) { text(h, 640.0f - SAFE_X, 480.0f - SAFE_Y - 11.0f, HF_S13, A(FTX, 0.75f), v, 1.0f, 1); }

float tag(Hud* h, float x, float cy, const char* s, uint32_t color, int face, float track, float padx, float hh, int align) {
  const float w = hud_text_w(face, s, track) + 2.0f * padx + 3.0f;
  if (align == 0) x -= w * 0.5f;
  else if (align == 1) x -= w;
  hud_frame(h, x, cy - hh * 0.5f, w, hh, 0, 1.5f, O(color));
  text(h, x + w * 0.5f, cy, face, O(color), s, track, 0);
  return w;
}

float gp_w(int player, int face) {
  char buf[16];
  snprintf(buf, sizeof(buf), tr("G%d"), (player & 3) + 1);
  return fmaxf(24.0f, hud_text_w(face, buf, 0.5f) + 8.0f);
}

float gp(Hud* h, float x, float cy, int player, int face, uint32_t rgb) {
  char buf[16];
  snprintf(buf, sizeof(buf), tr("G%d"), (player & 3) + 1);     // G1 in Italian, P1 in English...
  const float w = gp_w(player, face);
  hud_box(h, x, cy - 9.0f, w, 18.0f, 4.0f, O(rgb ? rgb : PLAYER[player & 3]));
  text(h, x + w * 0.5f, cy, face, O((player & 3) == 3 && !rgb ? 0x06102E : 0xFFFFFF), buf, 0.5f, 0);
  return w;
}

float keycap(Hud* h, float x, float cy, const char* s, bool small) {
  const int face = small ? HF_B10 : HF_B12;
  const float track = small ? 1.0f : 0.5f, hh = small ? 22.0f : 24.0f;
  const float w = fmaxf(34.0f, hud_text_w(face, s, track) + 17.0f);
  hud_frame(h, x, cy - hh * 0.5f, w, hh, 5.0f, 1.5f, O(L1));
  text(h, x + w * 0.5f, cy, face, O(L1), s, track, 0);
  return w;
}

float battery(Hud* h, float right, float cy, int percent, bool charging, unsigned tick) {
  const float BW = 22.0f, BH = 12.0f, x = right - BW - 2.0f, y = cy - BH * 0.5f;
  const float k = (float)(percent < 0 ? 0 : (percent > 100 ? 100 : percent)) / 100.0f;
  const bool low = percent < 15 && !charging;
  const uint32_t fill = low ? 0xFF4A3A : (percent < 30 && !charging ? L1 : 0x7CF29A);
  // Shadow, body, terminal and charge.
  hud_box(h, x - 1.0f, y - 1.0f, BW + 5.0f, BH + 2.0f, 3.0f, A(SCRIM, 0.55f));
  hud_frame(h, x, y, BW, BH, 2.5f, 1.5f, O(FTX));
  hud_box(h, x + BW, cy - 3.0f, 2.0f, 6.0f, 0.0f, O(FTX));
  const float fw = floorf((BW - 5.0f) * k + 0.5f);
  if (fw > 0.0f && (!low || ((tick / 20u) & 1u) == 0u)) hud_box(h, x + 2.5f, y + 2.5f, fw, BH - 5.0f, 1.0f, O(fill));
  if (charging) {
    // Lightning bolt: two skewed parallelograms, outlined in dark.
    hud_para(h, x + 8.0f, y - 1.0f, 6.0f, 7.5f, -0.45f, O(SCRIM));
    hud_para(h, x + 8.5f, y + 6.5f, 6.0f, 6.5f, -0.45f, O(SCRIM));
    hud_para(h, x + 9.0f, y + 0.0f, 4.0f, 6.5f, -0.45f, O(0xFFE14D));
    hud_para(h, x + 9.5f, y + 6.0f, 4.0f, 5.5f, -0.45f, O(0xFFE14D));
  }
  char buf[16];
  snprintf(buf, sizeof(buf), "%d%%", percent);
  const float tw = hud_text_w(HF_B12, buf, 0.5f);
  text(h, x - 6.0f + 1.0f, cy + 1.0f, HF_B12, A(SCRIM, 0.85f), buf, 0.5f, 1);
  text(h, x - 6.0f, cy, HF_B12, O(low ? 0xFF4A3A : FTX), buf, 0.5f, 1);
  return BW + 2.0f + 6.0f + tw;
}

float stick(Hud* h, float x, float cy, const char* s) {
  hud_ring(h, x + 13.0f, cy, 13.0f, 13.0f, 1.5f, O(L1));
  hud_ellipse(h, x + 13.0f, cy, 6.5f, 6.5f, KCFILL);
  text(h, x + 13.0f, cy, HF_B11, O(L1), s, 0.0f, 0);
  return 26.0f;
}

void face(Hud* h, float x, float y, int px, int ch, int look, float a) {
  static const uint32_t RGB[9][3] = {
    { 0xE9EEF5, 0x24324A, 0x9ED8FF },   // Astro: helmet, visor, reflection
    { 0xE4E0F4, 0xF59AB8, 0x2A2230 },   // Mochi: head and ears, pink, eyes and nose
    { 0xE8673C, 0xFFFFFF, 0x1E1A28 },   // Marzio: head and antennae, eye, pupil and mouth
    { 0xFF7A2A, 0xFFE14D, 0x5A1A08 },   // Zolfo: flame, heart of the flame, ember eyes
    { 0xC9D3E0, 0xFFFFFF, 0x2A3040 },   // (0.10) Lesto: the drop of quicksilver, its light streak, eyes and smile
    { 0x8E9CD8, 0xFFE14D, 0x1C2240 },   // (0.11) Nembo: the storm cloud, its lightning, the eyes
    { 0xF4E3D0, 0x9FE0F0, 0x1B2A38 },   // (0.12) Anello: head and ears, the cap and the ring of ice, eyes and smile
    { 0xA8E4F0, 0x2F7FA8, 0x142A38 },   // (0.13) Rotolo: the ball of ice, its spikes and brows, eyes and grin
    { 0x3FD0BE, 0xFFB85C, 0x103038 },   // (0.14) Marea: her blue-green skin, fins and coral crown, the eyes
  };
  if (ch < 0 || ch > 8) return;
  const int base = px <= 20 ? HI_FACE20_0 : (px <= 24 ? HI_FACE24_0 : (px <= 30 ? HI_FACE30_0 : HI_FACE40_0));
  for (int l = 0; l < 3; ++l) {
    uint32_t c = RGB[ch][l];
    if (look == 1) c = mix(c, 0x161A22, 0.5f);
    else if (look == 2) c = gray(c);
    hud_icon(h, base + 3 * ch + l, x, y, A(c, a));
  }
}

void avatar(Hud* h, float x, float y, int ch, bool gray_) {
  const float a = gray_ ? 0.45f : 1.0f;
  hud_ellipse(h, x + 16.0f, y + 16.0f, 16.0f, 16.0f, A(gray_ ? gray(AVBG) : AVBG, a));
  hud_ring(h, x + 16.0f, y + 16.0f, 16.0f, 16.0f, 1.5f, A(gray_ ? gray(L1) : L1, a));
  face(h, x + 4.0f, y + 4.0f, 24, ch, gray_ ? 2 : 0, a);
}

void star(Hud* h, int icon, float x, float y, bool on, uint32_t off_color) {
  if (on) {
    hud_icon(h, icon, x, y, O(STAR));
  } else {
    // empty: the outline (at small sizes) or the unlit star
    const int outline = icon == HI_STAR16 ? HI_STAR16O : icon;
    hud_icon(h, outline, x, y, (off_color >> 24) ? off_color : O(off_color));
  }
}

float stars3(Hud* h, float x, float cy, unsigned got, bool on_sel) {
  for (int k = 0; k < 3; ++k)
    star(h, HI_STAR16, x + 19.0f * (float)k, cy - 8.0f, ((got >> k) & 1u) != 0, on_sel ? A(ON, 0.45f) : O(DIM2));
  return 54.0f;
}

void segs(Hud* h, float x, float cy, int n, int filled, float w, float hh, uint32_t on, uint32_t off, bool glow) {
  for (int i = 0; i < n; ++i) {
    const float px = x + (float)i * (w + 2.0f);
    if (i < filled) {
      if (glow) {
        HudShape s;
        memset(&s, 0, sizeof(s));
        s.type = HS_PARA; s.x = px; s.y = cy - hh * 0.5f; s.w = w; s.h = hh; s.skew = SKEW; s.soft = 6.0f;
        s.c0 = s.c1 = A(on, 0.55f);
        hud_shape(h, s);
      }
      hud_para(h, px, cy - hh * 0.5f, w, hh, SKEW, O(on));
    } else {
      hud_para(h, px, cy - hh * 0.5f, w, hh, SKEW, O(off));
    }
  }
}

void toggle(Hud* h, float x, float cy, bool on) {
  const uint32_t c = on ? L1 : DIM2;
  hud_frame(h, x, cy - 9.0f, 34.0f, 18.0f, 5.0f, 1.5f, O(c));
  hud_box(h, on ? x + 19.5f : x + 4.5f, cy - 4.5f, 10.0f, 9.0f, 0, O(c));
}

void planet(Hud* h, float x, float y, int w, float a) {
  switch (w) {
    case 1: hud_icon(h, HI_PL_BODY, x, y, A(0xBFC5D2, a)); hud_icon(h, HI_PL_CRATERS, x, y, A(0x9097A8, a)); break;
    case 2: hud_icon(h, HI_PL_BODY, x, y, A(0xE5533D, a)); hud_icon(h, HI_PL_STREAK, x, y, A(0xB83A28, a)); break;
    case 3: hud_icon(h, HI_PL_BODY, x, y, A(0xF2C46B, a)); break;
    case 4: hud_icon(h, HI_PL_BODY, x, y, A(0xA89A8C, a)); hud_icon(h, HI_PL_SPOT, x, y, A(0x857868, a)); break;
    case 5: hud_icon(h, HI_PL_BODY, x, y, A(0xE8A15C, a)); hud_icon(h, HI_PL_BANDS, x, y, A(0xB8763A, a)); break;
    case 6: hud_icon(h, HI_SAT_BODY, x, y, A(0xE9D08A, a)); hud_icon(h, HI_SAT_RING, x, y, A(0xCDB06A, a)); break;
    case 7: hud_icon(h, HI_PL_BODY, x, y, A(0x7FD8E8, a)); break;
    case 8: hud_icon(h, HI_PL_BODY, x, y, A(0x4D74E8, a)); break;
    default: hud_icon(h, HI_PL_BODY, x, y, A(0x2F6FE0, a)); break;
  }
}

void earth(Hud* h, float x, float y) {
  hud_icon(h, HI_EARTH_SEA, x, y, O(0x2F6FE0));
  hud_icon(h, HI_EARTH_LAND, x, y, O(0x3FC04A));
  hud_icon(h, HI_EARTH_RING, x, y, A(L1, 0.7f));
}

// --- the nine planets (0.6) -------------------------------------------------------------------
// Drawings of tools/make_font.py: every layer is placed from the planet's centre. The round planets
// share the disc (and, big, shade and highlight) and have up to three layers of their own; Saturn
// and Uranus have their own globe, between the far half of the rings and the near one.
namespace {

struct PlanetLook {
  uint32_t body;
  int n;                         // layers over the disc
  int16_t small[3], big[3];      // their drawings, as a badge and big (-1: too fine for the badge)
  uint32_t rgb[3];
};
const PlanetLook LOOK[9] = {
  { 0x2F6FE0, 0, { -1, -1, -1 }, { -1, -1, -1 }, { 0, 0, 0 } },                                                        // Terra: earth()
  { 0xC9CED9, 2, { HI_PS_LUNA_A, -1, -1 }, { HI_PB_LUNA_A, HI_PB_LUNA_B, -1 }, { 0x9AA1B2, 0xEEF1F7, 0 } },             // Luna
  { 0xE5633D, 2, { HI_PS_MARTE_A, HI_PS_MARTE_B, -1 }, { HI_PB_MARTE_A, HI_PB_MARTE_B, -1 }, { 0xB23C2A, 0xFBF1E9, 0 } },      // Marte
  { 0xF0CD82, 2, { HI_PS_VENERE_A, HI_PS_VENERE_B, -1 }, { HI_PB_VENERE_A, HI_PB_VENERE_B, -1 }, { 0xFBE9BE, 0xD9A152, 0 } },  // Venere
  { 0xA89A8C, 2, { HI_PS_MERC_A, -1, -1 }, { HI_PB_MERC_A, HI_PB_MERC_B, -1 }, { 0x7E7163, 0xC9BDAE, 0 } },             // Mercurio
  { 0xEBC08E, 3, { HI_PS_GIOVE_A, -1, HI_PS_GIOVE_C }, { HI_PB_GIOVE_A, HI_PB_GIOVE_B, HI_PB_GIOVE_C }, { 0xB8703F, 0xF8E6C8, 0xD9482E } },   // Giove
  { 0xEAD38F, 0, { -1, -1, -1 }, { -1, -1, -1 }, { 0xCDAF68, 0xF1E2B8, 0 } },                                           // Saturno: belts, rings
  { 0x7FD8E8, 0, { -1, -1, -1 }, { -1, -1, -1 }, { 0xB5EEF5, 0xE4FAFC, 0 } },                                           // Urano: belt, ring
  { 0x3F63E0, 2, { HI_PS_NETT_A, HI_PS_NETT_B, -1 }, { HI_PB_NETT_A, HI_PB_NETT_B, -1 }, { 0x2A3FA8, 0x9DB8FF, 0 } },   // Nettuno
};
const uint32_t PLANET_FADE = 0x241236;      // not reachable yet: the colours go 55% of the way to this plum
const uint32_t PLANET_SHADE = 0x4D1A0A28u, PLANET_LIGHT = 0x59FFFFFFu;   // night side (30%) and highlight (35%)

inline uint32_t faded(uint32_t rgb, bool dim) { return O(dim ? mix(rgb, PLANET_FADE, 0.55f) : rgb); }

// Saturn (w = 6) or Uranus (7): far half of the rings, globe with its belts, near half.
void ringed(Hud* h, float cx, float cy, int w, bool big, bool dim) {
  const PlanetLook& L = LOOK[w];
  const bool sat = w == 6;
  const int ring = big ? (sat ? HI_PB_SAT_RING : HI_PB_URA_RING) : (sat ? HI_PS_SAT_RING : HI_PS_URA_RING);
  const int ring_f = big ? (sat ? HI_PB_SAT_RING_F : HI_PB_URA_RING_F) : (sat ? HI_PS_SAT_RING_F : HI_PS_URA_RING_F);
  const int disc = big ? (sat ? HI_PB_SAT_DISC : HI_PB_URA_DISC) : (sat ? HI_PS_SAT_DISC : HI_PS_URA_DISC);
  const int band = big ? (sat ? HI_PB_SAT_BAND : HI_PB_URA_BAND) : (sat ? HI_PS_SAT_BAND : HI_PS_URA_BAND);
  hud_icon(h, ring, cx, cy, faded(L.rgb[1], dim));
  hud_icon(h, disc, cx, cy, faded(L.body, dim));
  hud_icon(h, band, cx, cy, faded(L.rgb[0], dim));
  if (big) hud_icon(h, sat ? HI_PB_SAT_SHADE : HI_PB_URA_SHADE, cx, cy, PLANET_SHADE);
  hud_icon(h, ring_f, cx, cy, faded(L.rgb[1], dim));
}

}  // namespace

uint32_t planet_color(int w) { return LOOK[w >= 0 && w < 9 ? w : 0].body; }

void planet_badge(Hud* h, float x, float y, int w, bool dim) {
  if (w < 0 || w > 8) w = 0;
  x = floorf(x + 0.5f);
  y = floorf(y + 0.5f);
  const float cx = x + 13.0f, cy = y + 13.0f;
  if (w == 0) {
    hud_icon(h, HI_EARTH_SEA, x, y, faded(0x2F6FE0, dim));
    hud_icon(h, HI_EARTH_LAND, x, y, faded(0x3FC04A, dim));
  } else if (w == 6 || w == 7) {
    ringed(h, cx, cy, w, false, dim);
  } else {
    const PlanetLook& L = LOOK[w];
    hud_icon(h, HI_PS_DISC, cx, cy, faded(L.body, dim));
    for (int k = 0; k < L.n; ++k)
      if (L.small[k] >= 0) hud_icon(h, L.small[k], cx, cy, faded(L.rgb[k], dim));
  }
  hud_icon(h, HI_EARTH_RING, x, y, dim ? O(mix(L1, PLANET_FADE, 0.72f)) : A(L1, 0.7f));
}

void planet_big(Hud* h, float cx, float cy, int w) {
  if (w < 1 || w > 8) return;
  cx = floorf(cx + 0.5f);
  cy = floorf(cy + 0.5f);
  const PlanetLook& L = LOOK[w];
  const float r = w == 6 ? 36.0f : (w == 7 ? 38.0f : 50.0f);
  hud_ellipse(h, cx, cy, r + 2.0f, r + 2.0f, A(L.body, 0.30f), 12.0f);     // halo
  if (w == 6 || w == 7) {
    ringed(h, cx, cy, w, true, false);
    return;
  }
  hud_icon(h, HI_PB_DISC, cx, cy, O(L.body));
  for (int k = 0; k < L.n; ++k) hud_icon(h, L.big[k], cx, cy, O(L.rgb[k]));
  hud_icon(h, HI_PB_SHADE, cx, cy, PLANET_SHADE);
  hud_icon(h, HI_PB_LIGHT, cx, cy, PLANET_LIGHT);
}

void lock(Hud* h, float x, float y, bool big, uint32_t color) {
  hud_icon(h, big ? HI_LOCK24 : HI_LOCK14, x, y, (color >> 24) ? color : O(color));
}

void globe(Hud* h, float cx, float cy, uint32_t color) {
  const uint32_t c = (color >> 24) ? color : O(color);
  hud_ring(h, cx, cy, 7.5f, 7.5f, 1.5f, c);
  hud_ring(h, cx, cy, 3.2f, 7.5f, 1.3f, c);
  hud_box(h, cx - 7.0f, cy - 0.65f, 14.0f, 1.3f, 0.0f, c);
}

void chev(Hud* h, float x, float y, bool right, uint32_t color) {
  hud_icon(h, right ? HI_CHEV_R : HI_CHEV_L, x, y, (color >> 24) ? color : O(color));
}

}  // namespace ui

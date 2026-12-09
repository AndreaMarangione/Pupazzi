// Map choice: the nine planets of the journey (0.6), the maps of the one under the cursor with its
// round and its stars. Left and right (L1 and R1 too) change planet, up and down the map inside it;
// a planet whose maps are not in the game yet shows its big drawing and IN ARRIVO, one that is still
// closed its maps in grey and which boss opens it.
#include "game/screens/screens.h"
#include <stdio.h>
#include <string.h>

namespace screens {

namespace {

// The k-th map of planet w (-1 if it has fewer).
int world_map_at(int w, int k) {
  for (int i = 0; i < maps_count(); ++i)
    if (maps_world(i) == w && k-- == 0) return i;
  return -1;
}

// Where things go (pixels at 640x480). The panel keeps its size whatever planet is under the cursor
// (as many rows as the planet with most maps, at least the four of today), so the strip of the
// planets stays where it is while the cursor runs along it.
struct MapsLayout {
  int rows;
  float PX, PY, PW, PH, IX, IW;
  float head, sep1, list, under, sep2, strip;   // tops: header, first line, map rows, line under them, second line, strip
  float body_h;                                 // map rows and the line under them
  float s0, pitch;                              // centre of the strip's first planet, distance between two
};

const float TITLE_Y = 28.0f, ROW_H = 36.0f, ROW_STEP = 38.0f, STRIP_H = 34.0f, BADGE = 26.0f;

MapsLayout maps_layout(void) {
  MapsLayout m;
  m.rows = 4;
  for (int w = 0; w < NWORLDS; ++w)
    if (world_maps(w) > m.rows) m.rows = world_maps(w);
  m.PX = 120.0f; m.PW = 400.0f; m.PY = 72.0f;
  m.IX = m.PX + 14.0f; m.IW = m.PW - 28.0f;
  m.head = m.PY + 12.0f;
  m.sep1 = m.head + 30.0f + 9.0f;
  m.list = m.sep1 + 7.0f;
  m.under = m.list + ROW_STEP * (float)m.rows - 2.0f + 12.0f;
  m.body_h = m.under + 20.0f - m.list;
  m.sep2 = m.under + 20.0f + 11.0f;
  m.strip = m.sep2 + 9.0f;
  m.PH = m.strip + STRIP_H + 11.0f - m.PY;
  m.pitch = (m.IW - 44.0f) / (float)NWORLDS;
  m.s0 = m.IX + 22.0f + m.pitch * 0.5f;
  return m;
}

// Label of the planet's state at the right of its name: the round, CHIUSO, IN ARRIVO.
struct Chip { char text[64]; uint32_t color; };
Chip planet_chip(int w) {
  Chip c;
  const int st = planet_state(w);
  if (st == PLANET_OPEN) { snprintf(c.text, sizeof(c.text), tr("GIRO %d"), world_giro(w)); c.color = ui::L1; }
  else if (st == PLANET_CLOSED) { snprintf(c.text, sizeof(c.text), "%s", tr("CHIUSO")); c.color = ui::L2; }
  else { snprintf(c.text, sizeof(c.text), "%s", tr("IN ARRIVO")); c.color = ui::A2; }
  return c;
}
const int CHIP_FACE = HF_B13;
const float CHIP_TRACK = 2.0f, CHIP_PAD = 8.0f, CHIP_H = 23.0f;
float chip_w(const Chip& c) { return hud_text_w(CHIP_FACE, c.text, CHIP_TRACK) + 2.0f * CHIP_PAD + 3.0f; }

// Where the name of map i starts in its row (after the number or the BOSS label) and how wide it can
// be: up to the stars or, for a closed map, up to CHIUSA.
float row_name_x(const MapsLayout& m, int i) {
  return m.IX + 10.0f + (maps_is_boss(i) ? hud_text_w(HF_B12, tr("BOSS"), 1.0f) + 2.0f * 5.0f + 3.0f + 10.0f : 32.0f);
}
float row_name_room(const MapsLayout& m, int i) {
  const float right = m.IX + m.IW - 12.0f - (map_unlocked(i) ? 54.0f : fmaxf(54.0f, hud_text_w(HF_S13, tr("CHIUSA"), 1.0f)));
  return right - 10.0f - row_name_x(m, i);
}
// (0.11) The face of the name of a map in its row: S17, or S15 for a name too long for it (LA GRANDE MACCHIA ROSSA, beside BOSS
// and CHIUSA). Every name of before fits in S17: their rows are drawn as they were.
int row_name_face(const char* name, float room) { return hud_text_w(HF_S17, name, 0.8f) <= room ? HF_S17 : HF_S15; }

// What a closed planet says under its maps: which boss opens it.
void closed_text(char* buf, int n, int w) {
  snprintf(buf, (size_t)n, tr("si apre battendo il boss di %s"), tr(WORLD_NAMES[w > 0 && w < NWORLDS ? w - 1 : 0]));
}

// The footer's buttons; on a planet that is not in the game yet there is nothing to play.
int footer_items(const char* it[6], bool play) {
  int n = 0;
  it[n++] = "←→"; it[n++] = tr("pianeta");
  if (play) { it[n++] = "A"; it[n++] = tr("gioca"); }
  it[n++] = "B"; it[n++] = tr("indietro");
  return n;
}

// A few stars behind the big planet: x and y in thousandths of the box, radius in tenths of a pixel,
// opacity in hundredths.
const int16_t STARS[][4] = {
  { 42, 130, 12, 80 },  { 118, 520, 9, 55 },  { 75, 820, 13, 70 },  { 190, 300, 8, 45 },  { 160, 700, 10, 60 },
  { 248, 105, 10, 60 }, { 262, 880, 8, 50 },  { 330, 610, 7, 40 },  { 385, 70, 8, 45 },   { 610, 80, 9, 50 },
  { 665, 900, 9, 55 },  { 700, 420, 7, 40 },  { 742, 160, 12, 75 }, { 775, 730, 10, 60 }, { 835, 330, 8, 50 },
  { 858, 580, 13, 80 }, { 905, 860, 9, 55 },  { 932, 110, 10, 60 }, { 965, 470, 8, 45 },  { 480, 940, 7, 40 },
};

}  // namespace

// Opening the map choice: the cursor is on the planet of the map it was on.
void maps_enter(Game& g) {
  if (g.map_sel < 0 || g.map_sel >= maps_count()) g.map_sel = 0;
  const int w = maps_world(g.map_sel);
  g.planet_sel = w >= 0 && w < NWORLDS ? w : 0;
}

void maps_update(Game& g) {
  // The first player who moves decides; L1 and R1 change planet like left and right.
  int nav = NAV_NONE;
  for (int i = 0; i < MAX_PLAYERS && nav == NAV_NONE; ++i) {
    nav = g.in[i].nav;
    if (nav == NAV_NONE && pad_pressed(g, i, PAD_L)) nav = NAV_LEFT;
    if (nav == NAV_NONE && pad_pressed(g, i, PAD_R)) nav = NAV_RIGHT;
  }
  if (g.planet_sel < 0 || g.planet_sel >= NWORLDS) g.planet_sel = 0;
  const int nm = world_maps(g.planet_sel);
  // The map under the cursor always belongs to the planet under the cursor, when that has maps.
  if (nm > 0 && maps_world(g.map_sel) != g.planet_sel) { g.map_sel = world_first_map(g.planet_sel); g.map_load_t = 0; }
  if (nav == NAV_LEFT || nav == NAV_RIGHT) {
    // The journey has a first and a last planet: at the ends the cursor stops (it does not wrap).
    const int w = g.planet_sel + (nav == NAV_RIGHT ? 1 : -1);
    if (w >= 0 && w < NWORLDS) {
      g.planet_sel = w;
      ev_sound_ui(g, SND_UI_MOVE);
      // The map cursor goes to the planet's first map and the preview follows; a planet without
      // maps keeps behind it the map that was there.
      const int first = world_first_map(w);
      if (first >= 0) { g.map_sel = first; g.map_load_t = 0; }
    }
  } else if ((nav == NAV_UP || nav == NAV_DOWN) && nm > 0) {
    // Inside the planet, wrapping as before.
    const int to = world_map_at(g.planet_sel, (map_in_world(g.map_sel) + (nav == NAV_DOWN ? 1 : nm - 1)) % nm);
    if (to >= 0) { g.map_sel = to; g.map_load_t = 0; }
    ev_sound_ui(g, SND_UI_MOVE);
  }
  if (g.map_shown != g.map_sel && ++g.map_load_t > 10) {
    load_map_preview(g, g.map_sel);
    ev_camera(g, CAM_CUT);
  }
  int who;
  if (any_confirm(g, &who)) {
    char buf[160];
    const int w = g.planet_sel;
    if (world_maps(w) == 0) {            // a planet that is not in the game yet: nothing to play
      ev_sound_ui(g, SND_UI_BACK);
      snprintf(buf, sizeof(buf), tr("%s arriva con una delle prossime versioni"), tr(WORLD_NAMES[w]));
      info(g, buf);
      return;
    }
    if (!map_unlocked(g.map_sel)) {
      ev_sound_ui(g, SND_UI_BACK);
      if (map_in_world(g.map_sel) > 0 && world_first_map(w) >= 0 && map_unlocked(world_first_map(w))) {
        info(g, tr("si apre finendo la mappa prima"));
      } else if (w > 0 && w < NWORLDS) {
        closed_text(buf, sizeof(buf), w);
        info(g, buf);
      } else {
        info(g, tr("mappa chiusa"));
      }
      return;
    }
    ev_sound_ui(g, SND_UI_OK);
    load_map_preview(g, g.map_sel);
    go_screen(g, SC_CHARS);
  } else if (any_back(g)) {
    ev_sound_ui(g, SND_UI_BACK);
    go_screen(g, SC_MODE);
  }
}

Giro giro_of(int w) {
  Giro r;
  r.stars = world_stars(w);
  r.max = 3 * world_maps(w);
  r.need = giro_need(w);
  r.giro = world_giro(w);
  r.last = r.giro >= SAVE_GIRO_MAX;
  r.ready = !r.last && r.stars >= r.need;
  return r;
}

void giro_text(char* buf, int n, const Giro& gr) {
  if (gr.last) snprintf(buf, (size_t)n, tr("GIRO %d, L'ULTIMO"), gr.giro);
  else if (gr.ready) snprintf(buf, (size_t)n, tr("BOSS → GIRO %d"), gr.giro + 1);
  else snprintf(buf, (size_t)n, tr("%d → GIRO %d"), gr.need, gr.giro + 1);
}

void maps_hud(const Game& g, Hud* h) {
  char buf[160], name[160];
  ui::scrim_top(h);
  ui::scrim_bottom(h);
  ui::title(h, 320, TITLE_Y, HF_T32, tr("SCEGLI LA MAPPA"), 3.0f);
  const MapsLayout m = maps_layout();
  const int w = g.planet_sel >= 0 && g.planet_sel < NWORLDS ? g.planet_sel : 0;
  const int st = planet_state(w);
  const float IX = m.IX, IW = m.IW;
  ui::panel(h, m.PX, m.PY, m.PW, m.PH);
  // The planet under the cursor: its drawing, its name, its round (or CHIUSO, IN ARRIVO).
  ui::planet_badge(h, IX + 4.0f, m.head + 2.0f, w);
  const Chip chip = planet_chip(w);
  const float cw = ui::tag(h, IX + IW - 4.0f, m.head + 15.0f, chip.text, chip.color, CHIP_FACE, CHIP_TRACK, CHIP_PAD, CHIP_H, 1);
  ui::fit(name, sizeof(name), tr(WORLD_NAMES[w]), HF_B22, 3.0f, IW - 4.0f - cw - 12.0f - 40.0f);
  ui::text(h, IX + 40.0f, m.head + 15.0f, HF_B22, O(ui::TX), name, 3.0f);
  ui::sep(h, IX, m.sep1, IW);
  if (st == PLANET_SOON) {
    // Not in the game yet: the planet seen from space.
    hud_box(h, IX, m.list, IW, m.body_h, 10.0f, A(0x0E0518, 0.55f));
    hud_frame(h, IX, m.list, IW, m.body_h, 10.0f, 1.0f, A(ui::DIM2, 0.55f));
    for (const int16_t* s : STARS) {
      const float sx = IX + 6.0f + (IW - 12.0f) * (float)s[0] * 0.001f, sy = m.list + 6.0f + (m.body_h - 12.0f) * (float)s[1] * 0.001f;
      const float r = (float)s[2] * 0.1f;
      hud_ellipse(h, sx, sy, r, r, A(ui::TX, (float)s[3] * 0.01f));
    }
    ui::planet_big(h, IX + IW * 0.5f, m.list + m.body_h * 0.5f, w);
  } else {
    // The maps of the planet.
    float y = m.list;
    for (int k = 0; k < world_maps(w); ++k) {
      const int i = world_map_at(w, k);
      const bool sel = i == g.map_sel, open = map_unlocked(i);
      const float cy = y + 18.0f;
      if (sel) ui::bar_sel(h, IX, y, IW, ROW_H);
      const uint32_t tc = O(sel ? ui::ON : (open ? ui::TX : ui::DIS));
      float nx = IX + 10.0f;
      if (maps_is_boss(i)) {
        nx += ui::tag(h, nx, cy, tr("BOSS"), sel ? ui::ON : (st == PLANET_OPEN ? ui::A2 : ui::DIS), HF_B12, 1.0f, 5.0f, 20.0f) + 10.0f;
      } else {
        snprintf(buf, sizeof(buf), "%02d", map_in_world(i) + 1);
        ui::text(h, nx, cy, HF_S13, O(sel ? ui::ON : (st == PLANET_OPEN ? ui::L1 : ui::DIS)), buf);
        nx += 32.0f;
      }
      hud_upper(buf, tr(maps_name(i)), sizeof(buf));
      const float room = row_name_room(m, i);
      const int face = row_name_face(buf, room);
      ui::fit(name, sizeof(name), buf, face, 0.8f, room);
      ui::text(h, nx, cy, face, tc, name, 0.8f);
      if (open) ui::stars3(h, IX + IW - 12.0f - 54.0f, cy, save_stars(maps_id(i)), sel);
      else ui::text(h, IX + IW - 12.0f, cy, HF_S13, tc, tr("CHIUSA"), 1.0f, 1);
      y += ROW_STEP;
    }
    const float cy = m.under + 10.0f;
    if (st == PLANET_OPEN) {
      // Stars of the round: how many are needed for the next round.
      const Giro gr = giro_of(w);
      ui::star(h, HI_STAR15, IX + 6.0f, cy - 7.5f, true);
      snprintf(buf, sizeof(buf), "%d/%d", gr.stars, gr.max);
      ui::text(h, IX + 31.0f, cy, HF_S14, O(ui::TX), buf, 1.0f);
      const float lx = IX + 31.0f + hud_text_w(HF_S14, buf, 1.0f) + 10.0f;
      giro_text(buf, sizeof(buf), gr);
      ui::text(h, IX + IW - 6.0f, cy, HF_S13, O(gr.ready ? ui::L1 : ui::MU), buf, 1.0f, 1);
      const float rx = IX + IW - 6.0f - hud_text_w(HF_S13, buf, 1.0f) - 10.0f;
      const int segs = gr.last ? (gr.max < 12 ? gr.max : 12) : (gr.need < 12 ? gr.need : 12);
      const int fill = gr.stars < segs ? gr.stars : segs;
      const float sw = 16.0f * (float)segs - 2.0f;
      if (segs > 0 && rx - lx >= sw) ui::segs(h, lx + (rx - lx - sw) * 0.5f, cy, segs, fill, 14.0f, 10.0f, ui::STAR, ui::OFF, true);
    } else {
      // Closed: which boss opens it.
      closed_text(buf, sizeof(buf), w);
      ui::lock(h, IX + 7.0f, cy - 7.0f, false, ui::L2);
      ui::text(h, IX + 31.0f, cy, HF_S13, O(ui::MU), ui::fit(name, sizeof(name), buf, HF_S13, 0.5f, IW - 31.0f - 6.0f), 0.5f);
    }
  }
  // The journey: the nine planets in order, the one under the cursor in its frame, those not yet
  // reachable faded; the arrows at the two ends go out where the journey ends.
  ui::sep(h, IX, m.sep2, IW);
  const float scy = m.strip + STRIP_H * 0.5f;
  ui::chev(h, IX + 4.0f, scy - 6.0f, false, w > 0 ? ui::L1 : ui::DIM);
  ui::chev(h, IX + IW - 12.0f, scy - 6.0f, true, w < NWORLDS - 1 ? ui::L1 : ui::DIM);
  for (int k = 0; k + 1 < NWORLDS; ++k) {     // the road between one planet and the next
    const float x = m.s0 + m.pitch * ((float)k + 0.5f);
    hud_box(h, x - 2.5f, scy - 1.0f, 5.0f, 2.0f, 0.0f, planet_state(k + 1) == PLANET_OPEN ? A(ui::L1, 0.75f) : O(ui::DIM));
  }
  for (int k = 0; k < NWORLDS; ++k) {
    const float cx = floorf(m.s0 + m.pitch * (float)k + 0.5f);
    if (k == w) ui::card_sel(h, cx - STRIP_H * 0.5f, m.strip, STRIP_H, STRIP_H, 8.0f);
    ui::planet_badge(h, cx - BADGE * 0.5f, scy - BADGE * 0.5f, k, k != w && planet_state(k) != PLANET_OPEN);
  }
  // Notices in place of the footer: a custom map with a problem, a closed map or planet.
  const bool note = st != PLANET_SOON && maps_note(g.map_sel)[0] && g.session.info_t <= 0;
  if (note) {
    toast(h, maps_note(g.map_sel), ui::A2);
  } else if (g.session.info_t > 0) {
    toast(h, g.session.info, ui::L1);
  } else {
    const char* it[6];
    ui::footer(h, it, footer_items(it, st != PLANET_SOON));
  }
  ui::version(h, PUPAZZI_VERSION);
}

}  // namespace screens

using namespace screens;

int planet_state(int w) {
  const int first = world_first_map(w);
  if (w < 0 || w >= NWORLDS || first < 0) return PLANET_SOON;
  return map_unlocked(first) ? PLANET_OPEN : PLANET_CLOSED;      // the first map opens with the boss of the planet before
}

// Tests: in the current language, with the planet under the cursor, everything is inside the margin
// for TV sets and inside the panel, and no text is cut or covers another.
bool maps_layout_ok(const Game& g, char* why, int n) {
  const MapsLayout m = maps_layout();
  const int w = g.planet_sel;
  char buf[160], name[160];
  why[0] = 0;
  auto bad = [&](const char* what, const char* s) {
    if (!why[0]) snprintf(why, (size_t)n, "%s: %s", what, s);
    return false;
  };
  if (w < 0 || w >= NWORLDS) return bad("pianeta fuori dai limiti", "");
  if (m.PX < ui::SAFE_X || m.PX + m.PW > 640.0f - ui::SAFE_X || m.PY < TITLE_Y + 32.0f + 8.0f) return bad("riquadro fuori dal margine", "");
  // Under the panel there is room for the footer and for a notice of three lines.
  if (m.PY + m.PH > 480.0f - ui::SAFE_Y - (12.0f + 18.0f * 3.0f) - 4.0f) return bad("riquadro sopra gli avvisi", "");
  // Title.
  const char* title = tr("SCEGLI LA MAPPA");
  if (hud_text_w(HF_T32, title, 3.0f) + 2.0f * 64.0f > 640.0f - 2.0f * ui::SAFE_X) return bad("titolo largo", title);
  // Header: name and label, neither cut.
  const Chip chip = planet_chip(w);
  const char* pn = tr(WORLD_NAMES[w]);
  if (hud_text_w(HF_B22, pn, 3.0f) > m.IW - 4.0f - chip_w(chip) - 12.0f - 40.0f) return bad("nome del pianeta largo", pn);
  const int st = planet_state(w);
  if (st != PLANET_SOON) {
    for (int k = 0; k < world_maps(w); ++k) {
      const int i = world_map_at(w, k);
      hud_upper(buf, tr(maps_name(i)), sizeof(buf));
      if (hud_text_w(row_name_face(buf, row_name_room(m, i)), buf, 0.8f) > row_name_room(m, i)) return bad("nome della mappa largo", buf);
    }
    if (st == PLANET_OPEN) {
      const Giro gr = giro_of(w);
      snprintf(buf, sizeof(buf), "%d/%d", gr.max, gr.max);
      giro_text(name, sizeof(name), gr);
      if (31.0f + hud_text_w(HF_S14, buf, 1.0f) + 10.0f + hud_text_w(HF_S13, name, 1.0f) + 10.0f + 6.0f > m.IW)
        return bad("stelle del giro larghe", name);
    } else {
      closed_text(buf, sizeof(buf), w);
      if (hud_text_w(HF_S13, buf, 0.5f) > m.IW - 31.0f - 6.0f) return bad("riga del pianeta chiuso larga", buf);
    }
  } else {
    // The big drawing with its halo inside its box (Uranus is the tallest, Saturn the widest).
    if (m.body_h < 126.0f + 2.0f * 20.0f || m.IW < 144.0f + 2.0f * 20.0f) return bad("disegno grande fuori dal riquadro", pn);
  }
  // Strip: the nine planets and the two arrows inside the panel, the frame of one not over the next planet.
  if (m.pitch < BADGE + 6.0f || STRIP_H * 0.5f > m.pitch - BADGE * 0.5f - 2.0f) return bad("pianeti della striscia troppo fitti", "");
  const float s_left = m.s0 - STRIP_H * 0.5f, s_right = m.s0 + m.pitch * (float)(NWORLDS - 1) + STRIP_H * 0.5f;
  if (s_left < m.IX + 4.0f + 8.0f + 2.0f || s_right > m.IX + m.IW - 12.0f - 2.0f) return bad("striscia sopra le frecce", "");
  // Footer: buttons and texts up to the version number.
  const char* it[6];
  const int ni = footer_items(it, true);
  float fw = 0.0f;
  for (int k = 0; k + 1 < ni; k += 2) {
    if (k > 0) fw += 8.0f;
    fw += (it[k][1] ? fmaxf(34.0f, hud_text_w(HF_B10, it[k], 1.0f) + 17.0f) : 22.0f) + 7.0f + hud_text_w(HF_S14, it[k + 1], 0.5f) + 7.0f;
  }
  if (ui::SAFE_X + fw + 8.0f > 640.0f - ui::SAFE_X - hud_text_w(HF_S13, PUPAZZI_VERSION, 1.0f)) return bad("piede largo", it[1]);
  // Notices: at most three lines (toast), none cut.
  char L[3][ui::WRAP_LEN];
  bool cut = false;
  snprintf(buf, sizeof(buf), tr("%s arriva con una delle prossime versioni"), tr(WORLD_NAMES[w]));
  ui::wrap(buf, 440.0f, HF_S14, 0.5f, L, 3, &cut);
  if (cut) return bad("avviso tagliato", buf);
  closed_text(buf, sizeof(buf), w);
  ui::wrap(buf, 440.0f, HF_S14, 0.5f, L, 3, &cut);
  if (cut) return bad("avviso tagliato", buf);
  return true;
}

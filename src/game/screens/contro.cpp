// Contro (0.15): the choice of the arena (one for each planet, all of them open) and the end of a match. In between, CHI GIOCA? with the
// teams (chars.cpp) and the game (sim/duel.cpp).
#include "game/screens/screens.h"
#include <stdio.h>
#include <string.h>

namespace screens {

namespace {

// What each arena has of its planet, one line under its name.
const char* const ARENA_TXT[NWORLDS] = {
  N_("erba alta per nascondersi, il cenote in mezzo"),
  N_("i salti sono altissimi"),
  N_("ogni tanto arriva la tempesta di sabbia"),
  N_("il fiume di lava: si passa saltando o sui ponti"),
  N_("quando sorge il sole, tutti all'ombra!"),
  N_("le raffiche spingono giù tra le nubi"),
  N_("due blocchi di ghiaccio vanno su e giù"),
  N_("in mezzo si scivola"),
  N_("le correnti trascinano, e ogni tanto girano"),
};

// The panel at the bottom of the choice: the arena shows above it.
const float PW = 476.0f, PX = 320.0f - PW * 0.5f, PH = 116.0f, PY = 480.0f - ui::SAFE_Y - 22.0f - 8.0f - PH;
const float IX = PX + 14.0f, IW = PW - 28.0f, STRIP_H = 34.0f, BADGE = 26.0f, STRIP_Y = PY + PH - STRIP_H - 9.0f;
const float PITCH = (IW - 44.0f) / (float)NWORLDS, S0 = IX + 22.0f + PITCH * 0.5f;

int footer_items(const char* it[6]) {
  it[0] = "←→"; it[1] = tr("pianeta");
  it[2] = "A"; it[3] = tr("gioca");
  it[4] = "B"; it[5] = tr("indietro");
  return 6;
}

// The table at the end of a match.
const float TW = 484.0f, TX0 = 320.0f - TW * 0.5f, TY = 112.0f, ROW = 27.0f, HEAD = 30.0f;
const float COL[3] = { TX0 + TW - 184.0f, TX0 + TW - 96.0f, TX0 + TW - 16.0f };
const float COL_W[3] = { 92.0f, 76.0f, 68.0f };
const char* const COL_NAME[3] = { N_("ELIMINATI"), N_("DANNI"), N_("CADUTE") };
const int DUEL_WAIT = 30;            // before A works: whoever was still striking does not start another match by mistake

}  // namespace

void arena_enter(Game& g) {
  g.duel.menu = true;
  if (g.duel.arena < 0 || g.duel.arena >= NWORLDS) g.duel.arena = 0;
  const int m = duel_map(g.duel.arena);
  if (m >= 0) load_map_preview(g, m);
}

void arena_update(Game& g) {
  // The first player who moves decides; L1 and R1 like left and right.
  int nav = NAV_NONE;
  for (int i = 0; i < MAX_PLAYERS && nav == NAV_NONE; ++i) {
    nav = g.in[i].nav;
    if (nav == NAV_NONE && pad_pressed(g, i, PAD_L)) nav = NAV_LEFT;
    if (nav == NAV_NONE && pad_pressed(g, i, PAD_R)) nav = NAV_RIGHT;
  }
  if (nav == NAV_LEFT || nav == NAV_RIGHT) {
    const int w = g.duel.arena + (nav == NAV_RIGHT ? 1 : -1);
    if (w >= 0 && w < NWORLDS && duel_map(w) >= 0) {
      g.duel.arena = w;
      g.map_load_t = 0;
      ev_sound_ui(g, SND_UI_MOVE);
    }
  }
  const int m = duel_map(g.duel.arena);
  if (m >= 0 && g.map_shown != m && ++g.map_load_t > 10) {
    load_map_preview(g, m);
    ev_camera(g, CAM_CUT);
  }
  int who;
  if (any_confirm(g, &who)) {
    ev_sound_ui(g, SND_UI_OK);
    if (m < 0) return;
    load_map_preview(g, m);
    g.map_sel = m;
    go_screen(g, SC_CHARS);
  } else if (any_back(g)) {
    ev_sound_ui(g, SND_UI_BACK);
    g.duel.menu = false;
    go_screen(g, SC_MODE);
    g.menu_sel = 1;
  }
}

void arena_hud(const Game& g, Hud* h) {
  char buf[160], name[160];
  ui::scrim_top(h);
  ui::scrim_bottom(h, 170.0f);
  ui::title(h, 320, 28.0f, HF_T32, tr("SCEGLI L'ARENA"), 3.0f);
  const int w = g.duel.arena >= 0 && g.duel.arena < NWORLDS ? g.duel.arena : 0, m = duel_map(w);
  ui::panel(h, PX, PY, PW, PH);
  ui::planet_badge(h, IX + 4.0f, PY + 12.0f, w);
  const float wn = hud_text_w(HF_S13, tr(WORLD_NAMES[w]), 2.0f);
  hud_upper(buf, tr(maps_name(m >= 0 ? m : 0)), sizeof(buf));
  ui::text(h, IX + 40.0f, PY + 25.0f, HF_B22, O(ui::TX), ui::fit(name, sizeof(name), buf, HF_B22, 1.5f, IW - 40.0f - wn - 18.0f), 1.5f);
  ui::text(h, IX + IW - 4.0f, PY + 25.0f, HF_S13, O(ui::L1), tr(WORLD_NAMES[w]), 2.0f, 1);
  ui::text(h, IX + 40.0f, PY + 50.0f, HF_S14, O(ui::MU), ui::fit(name, sizeof(name), tr(ARENA_TXT[w]), HF_S14, 0.5f, IW - 44.0f), 0.5f);
  ui::sep(h, IX, STRIP_Y - 7.0f, IW);
  const float scy = STRIP_Y + STRIP_H * 0.5f;
  ui::chev(h, IX + 4.0f, scy - 6.0f, false, w > 0 ? ui::L1 : ui::DIM);
  ui::chev(h, IX + IW - 12.0f, scy - 6.0f, true, w < NWORLDS - 1 ? ui::L1 : ui::DIM);
  for (int k = 0; k < NWORLDS; ++k) {
    const float cx = floorf(S0 + PITCH * (float)k + 0.5f);
    if (k == w) ui::card_sel(h, cx - STRIP_H * 0.5f, STRIP_Y, STRIP_H, STRIP_H, 8.0f);
    ui::planet_badge(h, cx - BADGE * 0.5f, scy - BADGE * 0.5f, k, duel_map(k) < 0);
  }
  if (g.session.info_t > 0) {
    toast(h, g.session.info, ui::L1);
  } else {
    const char* it[6];
    ui::footer(h, it, footer_items(it));
  }
  ui::version(h, PUPAZZI_VERSION);
}

// --- the end of a match -------------------------------------------------------------------------------

void duel_end_update(Game& g) {
  if (g.screen_t < DUEL_WAIT) return;
  int who;
  if (any_confirm(g, &who)) {                 // again, same arena, same teams; the computer changes its heroes
    ev_sound_ui(g, SND_UI_OK);
    plat_log("contro: la rivincita (giocatore %d)", who + 1);
    start_map(g, g.map_idx);
  } else if (any_back(g)) {
    ev_sound_ui(g, SND_UI_BACK);
    go_screen(g, SC_ARENA);
  }
}

void duel_end_hud(const Game& g, Hud* h) {
  const Duel& d = g.duel;
  char buf[96], name[128];
  const int win = d.winner == 1 ? 1 : 0;
  ui::scrim_top(h);
  ui::scrim_bottom(h);
  ui::title(h, 320, 20, HF_T32, win ? tr("VINCONO I BLU!") : tr("VINCONO I ROSSI!"), 3.0f);
  // The score: red box, blue box, always in the same order as in the game.
  for (int t = 0; t < 2; ++t) {
    const float x = t ? 320.0f + 8.0f : 320.0f - 8.0f - 60.0f;
    hud_box(h, x, 66.0f, 60.0f, 36.0f, 7.0f, t == win ? O(DUEL_RGB[t]) : A(DUEL_RGB[t], 0.45f));
    snprintf(buf, sizeof(buf), "%d", d.score[t]);
    ui::text(h, x + 30.0f, 84.0f, HF_T25, O(t == win ? 0xFFFFFF : ui::MU), buf, 0.0f, 0);
  }
  const float TH = HEAD + ROW * 4.0f + 8.0f;
  ui::panel(h, TX0, TY, TW, TH);
  for (int k = 0; k < 3; ++k)
    ui::text(h, COL[k], TY + 16.0f, HF_S12, O(ui::MU), ui::fit(name, sizeof(name), tr(COL_NAME[k]), HF_S12, 1.0f, COL_W[k]), 1.0f, 1);
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    const int team = duel_team(g, i), place = duel_place(g, i);
    const float y = TY + HEAD + ROW * (float)place, cy = y + ROW * 0.5f;
    hud_box(h, TX0 + 8.0f, y + 1.0f, TW - 16.0f, ROW - 2.0f, 5.0f, A(DUEL_RGB[team], team == win ? 0.34f : 0.16f));
    if (i == g.mvp) ui::star(h, HI_STAR16, TX0 + 14.0f, cy - 8.0f, true);
    ui::face(h, TX0 + 36.0f, cy - 10.0f, 20, p.ch, 0);
    ui::text(h, TX0 + 64.0f, cy, HF_S15, O(i == g.mvp ? ui::L1 : ui::TX), ui::fit(name, sizeof(name), tr(CHARS[p.ch].name), HF_S15, 1.0f, 108.0f), 1.0f);
    if (d.cpu[i]) snprintf(buf, sizeof(buf), "PC");
    else snprintf(buf, sizeof(buf), tr("G%d"), i + 1);
    ui::text(h, TX0 + 64.0f + hud_text_w(HF_S15, name, 1.0f) + 9.0f, cy + 1.0f, HF_B10, O(ui::MU), buf, 0.5f);
    const int v[3] = { p.kills, (int)(p.dmg_done + 0.5f), p.deaths };
    for (int k = 0; k < 3; ++k) {
      snprintf(buf, sizeof(buf), "%d", v[k]);
      ui::text(h, COL[k], cy, HF_S16, O(i == g.mvp ? ui::L1 : ui::TX), buf, 0.5f, 1);
    }
  }
  if (g.screen_t >= DUEL_WAIT) footer(g, h, tr("rivincita"), tr("un'altra arena"));
}

}  // namespace screens

using namespace screens;

// Tests, in the current language: the panel of the choice and the table of the end inside the TV margin, nothing cut.
bool contro_layout_ok(char* why, int n) {
  char buf[160];
  why[0] = 0;
  auto bad = [&](const char* what, const char* s) {
    if (!why[0]) snprintf(why, (size_t)n, "contro, %s: %s", what, s);
    return false;
  };
  if (PX < ui::SAFE_X || PX + PW > 640.0f - ui::SAFE_X) return bad("riquadro fuori dal margine", "");
  if (hud_text_w(HF_T32, tr("SCEGLI L'ARENA"), 3.0f) + 2.0f * 64.0f > 640.0f - 2.0f * ui::SAFE_X) return bad("titolo largo", tr("SCEGLI L'ARENA"));
  for (int w = 0; w < NWORLDS; ++w) {
    const int m = duel_map(w);
    if (m < 0) return bad("manca l'arena", WORLD_NAMES[w]);
    hud_upper(buf, tr(maps_name(m)), sizeof(buf));
    if (hud_text_w(HF_B22, buf, 1.5f) > IW - 40.0f - hud_text_w(HF_S13, tr(WORLD_NAMES[w]), 2.0f) - 18.0f) return bad("nome largo", buf);
    if (hud_text_w(HF_S14, tr(ARENA_TXT[w]), 0.5f) > IW - 44.0f) return bad("riga larga", tr(ARENA_TXT[w]));
  }
  if (PITCH < BADGE + 6.0f) return bad("pianeti troppo fitti", "");
  for (int k = 0; k < 3; ++k)
    if (hud_text_w(HF_S12, tr(COL_NAME[k]), 1.0f) > COL_W[k]) return bad("intestazione larga", tr(COL_NAME[k]));
  for (int c = 0; c < NCHARS; ++c)
    if (hud_text_w(HF_S15, tr(CHARS[c].name), 1.0f) > 108.0f || TX0 + 64.0f + hud_text_w(HF_S15, tr(CHARS[c].name), 1.0f) + 9.0f + 22.0f > COL[0] - COL_W[0])
      return bad("nome largo nella tabella", tr(CHARS[c].name));
  static const char* const T[2] = { "VINCONO I ROSSI!", "VINCONO I BLU!" };
  for (const char* t : T)
    if (hud_text_w(HF_T32, tr(t), 3.0f) > 640.0f - 2.0f * ui::SAFE_X - 128.0f) return bad("titolo largo", tr(t));
  return true;
}

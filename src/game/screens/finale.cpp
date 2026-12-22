// The end of the journey (1.0): after the statistics of the Kraken's map the nine heroes have their party on the Moon, with the Earth in the
// sky; what the game being played has done so far, and what there is still to do. Every time the Kraken is beaten; A goes on.
#include "game/screens/screens.h"
#include <stdio.h>
#include <string.h>

namespace screens {

namespace {

const int FINALE_WAIT = 90;          // before A works: the A of the statistics does not skip it
const float PW = 520.0f, PX = 320.0f - PW * 0.5f, PH = 70.0f, PY = 480.0f - ui::SAFE_Y - 22.0f - 8.0f - PH;

// The three numbers: stars of the rounds being played, planets beyond their first round, time of play.
struct Tally { int stars, max, rounds; };
Tally tally(void) {
  Tally t = { 0, 0, 0 };
  for (int w = 0; w < NWORLDS; ++w) {
    const Giro gr = giro_of(w);
    t.stars += gr.stars;
    t.max += gr.max;
    t.rounds += gr.giro > 1;
  }
  return t;
}
void next_text(char* buf, int n, const Tally& t) {
  if (t.rounds < NWORLDS) snprintf(buf, (size_t)n, "%s", tr("ogni pianeta ha ancora i suoi giri: mostri più forti, stelle da capo"));
  else snprintf(buf, (size_t)n, "%s", tr("e adesso provate CONTRO: due contro due"));
}

}  // namespace

void finale_enter(Game& g) {
  const int m = world_first_map(WORLD_LUNA);
  if (m >= 0) load_map_preview(g, m);
  plat_log("il viaggio e' finito: la festa sulla Luna");
}

void finale_update(Game& g) {
  if (g.screen_t < FINALE_WAIT) return;
  int who;
  if (any_confirm(g, &who) || any_back(g)) {
    ev_sound_ui(g, SND_UI_OK);
    go_screen(g, SC_MAPS);
  }
}

void finale_hud(const Game& g, Hud* h) {
  char buf[256], t[64];
  ui::scrim_top(h);
  ui::scrim_bottom(h, 150.0f);
  ui::title(h, 320, 26, HF_T32, tr("IL VIAGGIO È COMPIUTO!"), 3.0f);
  ui::fit(buf, sizeof(buf), tr("nove pianeti, nove eroi, un solo sistema solare"), HF_S15, 0.5f, 576.0f);
  ui::text(h, 321, 81, HF_S15, A(ui::SCRIM, 0.9f), buf, 0.5f, 0);
  ui::text(h, 320, 80, HF_S15, O(ui::FTX), buf, 0.5f, 0);
  const Tally y = tally();
  ui::panel(h, PX, PY, PW, PH);
  // Stars and time, in the middle of the first row; what comes next in the second.
  snprintf(buf, sizeof(buf), "%d/%d", y.stars, y.max);
  play_time(t, sizeof(t), save_data()->seconds);
  const float w1 = 24.0f + hud_text_w(HF_B16, buf, 1.0f), w2 = hud_text_w(HF_B16, t, 1.0f), gap = 34.0f, x0 = 320.0f - 0.5f * (w1 + gap + w2);
  ui::star(h, HI_STAR16, x0, PY + 14.0f, true);
  ui::text(h, x0 + 24.0f, PY + 22.0f, HF_B16, O(ui::TX), buf, 1.0f);
  ui::text(h, x0 + w1 + gap, PY + 22.0f, HF_B16, O(ui::TX), t, 1.0f);
  char s[256];
  next_text(s, sizeof(s), y);
  ui::text(h, 320.0f, PY + 49.0f, HF_S14, O(ui::L1), ui::fit(buf, sizeof(buf), s, HF_S14, 0.5f, PW - 32.0f), 0.5f, 0);
  if (g.screen_t >= FINALE_WAIT) {
    const char* it[2] = { "A", tr("avanti") };
    ui::footer(h, it, 2);
  }
  ui::version(h, PUPAZZI_VERSION);
}

}  // namespace screens

using namespace screens;

// Tests, in the current language: nothing cut.
bool finale_layout_ok(char* why, int n) {
  char s[256];
  why[0] = 0;
  auto bad = [&](const char* what, const char* t) {
    snprintf(why, (size_t)n, "finale, %s: %s", what, t);
    return false;
  };
  if (hud_text_w(HF_T32, tr("IL VIAGGIO È COMPIUTO!"), 3.0f) + 2.0f * 64.0f > 640.0f - 2.0f * ui::SAFE_X) return bad("titolo largo", tr("IL VIAGGIO È COMPIUTO!"));
  if (hud_text_w(HF_S15, tr("nove pianeti, nove eroi, un solo sistema solare"), 0.5f) > 576.0f) return bad("riga larga", tr("nove pianeti, nove eroi, un solo sistema solare"));
  for (int k = 0; k < 2; ++k) {
    Tally t = { 0, 0, k ? NWORLDS : 0 };
    next_text(s, sizeof(s), t);
    if (hud_text_w(HF_S14, s, 0.5f) > PW - 32.0f) return bad("riga larga", s);
  }
  return true;
}

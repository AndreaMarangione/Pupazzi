// End of a map: statistics, experience of the heroes (0.6), stars and the round.
#include "game/screens/screens.h"
#include <stdio.h>
#include <string.h>

namespace screens {

// End of the map: the stars appear one at a time (with their sound), then the round; A works
// after the last star.
const int STAR_T0 = 40, STAR_STEP = 26, STATS_READY = STAR_T0 + 2 * STAR_STEP + 12;
// 0.6, experience: right after the stars the bar of every hero fills up to what it earned (XP_FRAMES,
// with a light ticking); when it passes a level, "LIVELLO n!" and a fanfare. The row of a hero that
// unlocked a card (levels 3, 6 and 9) then shows, in turn every XP_TURN frames, its numbers and
// "NUOVA CARTA:" with the card's name.
const int XP_T0 = STATS_READY + 8, XP_FRAMES = 60, XP_POP = 24, XP_TURN = 110;

// The three panels are as wide as the TV margin allows (since 0.6: the rows of the table also hold
// the experience). A row of the table: star of the best one, little face, G1, name, the experience
// block (level, bar, points earned), then the three numbers.
const float TX0 = ui::SAFE_X, TW = 640.0f - 2.0f * ui::SAFE_X, TY = 92.0f;
const float XB = TX0 + 184.0f, XW = 192.0f;          // experience block: from XB, XW wide
const float BAR_X = XB + 90.0f, BAR_W = 46.0f;       // the bar inside it (the level on its left, the points on its right)
const float COL[3] = { TX0 + TW - 146.0f, TX0 + TW - 80.0f, TX0 + TW - 16.0f };   // the three numbers, right-aligned
const float COL_W[3] = { 70.0f, 60.0f, 56.0f };      // room for their headings

namespace {

// Experience of hero ch before this visit to the map and what the visit gave.
uint32_t xp_before(const Game& g, int ch) { return g.xp_gain[ch] > 0 ? g.xp_before[ch] : save_data()->xp[ch]; }

// What the bar shows at frame t of the screen: it runs from the experience of before to the one of
// now, fast at first and then slower.
uint32_t xp_at(const Game& g, int ch, int t) {
  const uint32_t before = xp_before(g, ch), gain = (uint32_t)(g.xp_gain[ch] > 0 ? g.xp_gain[ch] : 0);
  if (t <= XP_T0) return before;
  if (t >= XP_T0 + XP_FRAMES) return before + gain;
  const float f = 1.0f - (float)(t - XP_T0) / (float)XP_FRAMES;
  return before + (uint32_t)((float)gain * (1.0f - f * f));
}

struct XpRow {
  int gain, shown;          // points earned in the visit; how many of them the count has reached
  int lv0, lv1, lv;         // level before, after, and the one of the bar now
  float frac;               // how full the bar is (towards the next level; full at the last one)
  int card;                 // card unlocked (CA_*), CA_NONE if none
  int up_t;                 // frame at which the bar passed its last level so far (-1: none yet)
};

XpRow xp_row(const Game& g, int ch, int t) {
  XpRow r;
  const uint32_t before = xp_before(g, ch), now = xp_at(g, ch, t);
  r.gain = g.xp_gain[ch] > 0 ? g.xp_gain[ch] : 0;
  r.shown = (int)(now - before);
  r.lv0 = level_of_xp(before);
  r.lv1 = level_of_xp(before + (uint32_t)r.gain);
  r.lv = level_of_xp(now);
  if (r.lv >= HERO_LEVEL_MAX) {
    r.frac = 1.0f;
  } else {
    const int lo = HERO_XP[r.lv - 1], hi = HERO_XP[r.lv];
    r.frac = clampf((float)((int)now - lo) / (float)(hi - lo), 0.0f, 1.0f);
  }
  r.card = CA_NONE;
  for (int lv = r.lv1; lv > r.lv0 && r.card == CA_NONE; --lv) r.card = level_card(ch, lv);
  r.up_t = -1;
  if (r.lv > r.lv0)
    for (int k = t < XP_T0 + XP_FRAMES ? t : XP_T0 + XP_FRAMES; k > XP_T0 && level_of_xp(xp_at(g, ch, k)) == r.lv; --k) r.up_t = k;
  return r;
}

// The experience block of a row, centered on cy. False when it is the turn of the card just
// unlocked, which takes the row from here to its end (the numbers are not drawn then).
bool xp_block(const Game& g, Hud* h, int ch, float cy) {
  char buf[96], name[96];
  const int t = g.screen_t;
  const XpRow r = xp_row(g, ch, t);
  const int rest = t - XP_T0 - XP_FRAMES;
  if (r.card != CA_NONE && rest >= XP_TURN && (rest / XP_TURN) % 2 == 1) {
    const float x = XB + hud_text_w(HF_B11, tr("NUOVA CARTA:"), 1.0f) + 8.0f;
    ui::text(h, XB, cy, HF_B11, O(ui::A2), tr("NUOVA CARTA:"), 1.0f);
    ui::text(h, x, cy, HF_S15, O(ui::TX), ui::fit(name, sizeof(name), tr(CARDS[r.card].name), HF_S15, 0.5f, COL[2] - x), 0.5f);
    return false;
  }
  if (r.lv > r.lv0) {
    // Level gained: it blinks white for a moment, then stays.
    snprintf(buf, sizeof(buf), tr("LIVELLO %d!"), r.lv);
    const bool pop = r.up_t >= 0 && t - r.up_t < XP_POP && ((t - r.up_t) / 4) % 2 == 0;
    ui::tag(h, XB, cy, buf, pop ? 0xFFFFFF : ui::L1, HF_B11, 1.0f, 5.0f, 19.0f);
  } else {
    snprintf(buf, sizeof(buf), tr("LIV. %d"), r.lv);
    ui::text(h, XB, cy, HF_S13, O(ui::MU), buf, 0.5f);
  }
  hud_rect(h, BAR_X, cy - 4.0f, BAR_W, 8.0f, ui::OFF);
  if (r.frac > 0.0f) hud_box_grad(h, BAR_X, cy - 4.0f, fmaxf(2.0f, BAR_W * r.frac), 8.0f, 0.0f, O(ui::L1), O(ui::L2), 90.0f);
  if (r.gain > 0) {
    snprintf(buf, sizeof(buf), "+%d", r.shown);
    ui::text(h, XB + XW, cy, HF_S13, O(t >= XP_T0 ? ui::TX : ui::DIS), buf, 0.5f, 1);
  }
  return true;
}

}  // namespace

void stats_update(Game& g) {
  for (int k = 0; k < 3; ++k)
    if (g.screen_t == STAR_T0 + STAR_STEP * k && ((g.stars_got >> k) & 1)) ev_sound_ui(g, SND_STAR);
  if (g.screen_t == STATS_READY && g.giro_up) ev_sound_ui(g, SND_ZONE_CLEAR);
  // 0.6: the experience being counted, and the fanfare when a hero's bar passes a level.
  if (g.screen_t > XP_T0 && g.screen_t <= XP_T0 + XP_FRAMES) {
    bool any = false, up = false;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
      if (!g.pl[i].active || g.xp_gain[g.pl[i].ch] <= 0) continue;
      const int ch = g.pl[i].ch;
      any = true;
      up |= level_of_xp(xp_at(g, ch, g.screen_t)) > level_of_xp(xp_at(g, ch, g.screen_t - 1));
    }
    if (up) ev_sound_ui(g, SND_LEVEL_UP);
    else if (any && g.screen_t < XP_T0 + XP_FRAMES && (g.screen_t - XP_T0) % 5 == 1) ev_sound_ui(g, SND_XP);
  }
  if (g.screen_t < STATS_READY) return;
  int who;
  // (1.0) The Kraken beaten: the journey is over, the party before anything else.
  if (maps_is_boss(g.map_idx) && maps_world(g.map_idx) == NWORLDS - 1 && (any_confirm(g, &who) || any_back(g))) {
    ev_sound_ui(g, SND_UI_OK);
    go_screen(g, SC_FINALE);
    return;
  }
  if (any_confirm(g, &who)) {
    ev_sound_ui(g, SND_UI_OK);
    // Forward in the campaign: the next map of the same planet (with this one finished, it is
    // open). After the boss of a planet it goes to the next planet, if it already exists, otherwise
    // back to the first map of this one.
    const int w = maps_world(g.map_idx);
    int next = -1;
    for (int i = g.map_idx + 1; i < maps_count() && next < 0; ++i)
      if (maps_world(i) == w) next = i;
    if (next < 0) next = g.map_idx + 1;
    if (next >= maps_count() || !map_unlocked(next)) {
      const int first = world_first_map(w);
      next = first >= 0 ? first : 0;
      plat_log("si torna alla prima mappa di %s (giro %d)", WORLD_NAMES[w >= 0 && w < NWORLDS ? w : 0], world_giro(w));
    }
    g.map_sel = next;
    load_map_preview(g, next);
    go_screen(g, SC_CHARS);
  } else if (any_back(g)) {
    ev_sound_ui(g, SND_UI_BACK);
    go_screen(g, SC_MAPS);
  }
}

void stats_hud(const Game& g, Hud* h) {
  char buf[256], name[128];
  const bool boss = maps_is_boss(g.map_idx);
  const int w = maps_world(g.map_idx), wn = w >= 0 && w < NWORLDS ? w : 0;
  const char* wname = tr(WORLD_NAMES[wn]);
  ui::scrim_top(h);
  ui::scrim_bottom(h);
  ui::title(h, 320, 22, HF_T32, boss ? tr("BOSS SCONFITTO!") : tr("MAPPA COMPLETATA!"), 3.0f);
  hud_upper(buf, tr(g.L.name), sizeof(buf));
  ui::fit(name, sizeof(name), buf, HF_S15, 2.0f, 576.0f);
  ui::text(h, 321, 75, HF_S15, A(ui::SCRIM, 0.9f), name, 2.0f, 0);
  ui::text(h, 320, 74, HF_S15, O(ui::FTX), name, 2.0f, 0);
  // Table: everyone who played (also whoever ended up out of lives).
  int rows = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) rows += g.pl[i].active;
  const float TH = 34.0f + 28.0f * (float)rows + 6.0f;
  ui::panel(h, TX0, TY, TW, TH);
  static const char* const HEAD[3] = { N_("SCONFITTI"), N_("DANNI"), N_("CADUTE") };
  for (int k = 0; k < 3; ++k) {
    char col[64];
    ui::text(h, COL[k], TY + 18.0f, HF_S12, O(ui::MU), ui::fit(col, sizeof(col), tr(HEAD[k]), HF_S12, 1.0f, COL_W[k]), 1.0f, 1);
  }
  ui::text(h, XB, TY + 18.0f, HF_S12, O(ui::MU), ui::fit(name, sizeof(name), tr("ESPERIENZA"), HF_S12, 1.0f, XW), 1.0f);
  float y = TY + 34.0f;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const Player& p = g.pl[i];
    if (!p.active) continue;
    const float cy = y + 14.0f;
    const bool mvp = i == g.mvp;
    if (mvp) ui::star(h, HI_STAR16, TX0 + 12.0f, cy - 8.0f, true);
    ui::face(h, TX0 + 34.0f, cy - 10.0f, 20, p.ch, 0);
    float x = TX0 + 60.0f;
    x += ui::gp(h, x, cy, i) + 8.0f;
    ui::text(h, x, cy, HF_S15, O(mvp ? ui::L1 : ui::TX), ui::fit(name, sizeof(name), tr(CHARS[p.ch].name), HF_S15, 1.0f, XB - 8.0f - x), 1.0f);
    const int v[3] = { p.kills, (int)(p.dmg_done + 0.5f), p.deaths };
    const bool numbers = xp_block(g, h, p.ch, cy);     // false: it is the turn of the new card, over the whole row
    for (int k = 0; k < 3 && numbers; ++k) {
      snprintf(buf, sizeof(buf), "%d", v[k]);
      ui::text(h, COL[k], cy, HF_S16, O(mvp ? ui::L1 : ui::TX), buf, 0.5f, 1);
    }
    y += 28.0f;
  }
  // Map stars, one at a time: those taken now "pop"; NUOVA! if it was not there in the round.
  static const char* const STAR_TXT[3] = { N_("mappa finita"), N_("esploratore salvato"), N_("senza ricominciare la mappa") };
  const float SY = TY + TH + 12.0f;
  ui::panel(h, TX0, SY, TW, 106.0f);
  for (int k = 0; k < 3; ++k) {
    const float cy = SY + 23.0f + 30.0f * (float)k;
    const bool shown = g.screen_t >= STAR_T0 + STAR_STEP * k;
    const bool got = shown && ((g.stars_got >> k) & 1);
    const float pop = got ? clampf((float)(g.screen_t - STAR_T0 - STAR_STEP * k) / 8.0f, 0.0f, 1.0f) : 1.0f;
    const int icon = pop >= 1.0f ? HI_STAR22 : (pop > 0.66f ? HI_STAR26 : (pop > 0.33f ? HI_STAR30 : HI_STAR34));
    const float s = (float)hud_icon_w(icon);
    ui::star(h, icon, TX0 + 34.0f - s * 0.5f, cy - s * 0.5f, got, O(ui::DIM2));
    ui::text(h, TX0 + 60.0f, cy, HF_S15, O(got ? ui::TX : ui::MU), tr(STAR_TXT[k]), 0.5f);
    if (got && ((g.stars_new >> k) & 1)) ui::tag(h, TX0 + TW - 16.0f, cy, tr("NUOVA!"), ui::A2, HF_B11, 1.5f, 6.0f, 21.0f, 1);
  }
  // The round of the planet: after the boss, how it went; otherwise the stars of the round.
  if (g.screen_t >= STATS_READY) {
    const float GY = SY + 106.0f + 12.0f;
    const float pop = clampf((float)(g.screen_t - STATS_READY) / 10.0f, 0.0f, 1.0f);
    if (boss && g.giro_done && g.giro_up) {
      ui::panel(h, TX0, GY, TW, 52.0f, 16.0f, ui::BASE, true);
      snprintf(buf, sizeof(buf), tr("GIRO %d APERTO!"), g.giro_was + 1);
      ui::text(h, 320, GY + 17.0f + 3.0f * (1.0f - pop), HF_B22, O(ui::L1), buf, 3.0f, 0);
      snprintf(buf, sizeof(buf), tr("%s: stelle da capo, mostri più forti"), wname);
      ui::text(h, 320, GY + 40.0f, HF_S13, O(ui::TX), buf, 0.5f, 0);
    } else {
      ui::panel(h, TX0, GY, TW, 52.0f);
      if (boss && g.giro_done) {
        if (g.giro_was >= SAVE_GIRO_MAX) {
          snprintf(buf, sizeof(buf), tr("%s: giro %d, l'ultimo!"), wname, g.giro_was);
          ui::text(h, 320, GY + 26.0f, HF_S15, O(ui::L1), buf, 0.5f, 0);
        } else {
          snprintf(buf, sizeof(buf), tr("per il giro %d servono %d stelle: ne hai %d"), g.giro_was + 1, giro_need(wn), g.giro_stars);
          ui::text(h, 320, GY + 17.0f, HF_S14, O(ui::L2), buf, 0.5f, 0);
          ui::text(h, 320, GY + 37.0f, HF_S13, O(ui::MU), tr("rifai le mappe per le stelle che mancano"), 0.5f, 0);
        }
      } else {
        const Giro gr = giro_of(w);
        snprintf(buf, sizeof(buf), tr("%s · GIRO %d"), wname, world_giro(w));
        ui::text(h, TX0 + 20.0f, GY + 26.0f, HF_B13, O(ui::L1), buf, 2.0f);
        ui::star(h, HI_STAR15, TX0 + 200.0f, GY + 18.5f, true);
        snprintf(buf, sizeof(buf), "%d/%d", gr.stars, gr.max);
        ui::text(h, TX0 + 222.0f, GY + 26.0f, HF_S14, O(ui::TX), buf, 1.0f);
        giro_text(buf, sizeof(buf), gr);
        ui::text(h, TX0 + TW - 20.0f, GY + 26.0f, HF_S13, O(gr.ready ? ui::L1 : ui::MU), buf, 1.0f, 1);
      }
    }
    const char* it[4] = { "A", tr("avanti"), "B", tr("mappe") };
    ui::footer(h, it, 4);
  }
}

}  // namespace screens

// Tests, in the current language: the experience of the end-of-map screen fits in its block (level,
// "LIVELLO n!", the bar, the points, the new card), the heroes' names next to it, and with four
// players the screen stays above the footer, inside the TV margin.
bool stats_layout_ok(char* why, int n) {
  using namespace screens;
  char buf[96];
  why[0] = 0;
  const float name_x = TX0 + 60.0f + ui::gp_w(3) + 8.0f;
  for (int ch = 0; ch < NCHARS; ++ch)
    if (name_x + hud_text_w(HF_S15, tr(CHARS[ch].name), 1.0f) > XB - 8.0f) {
      snprintf(why, (size_t)n, "il nome %s arriva a %.1f, sopra l'esperienza (da %.1f)", CHARS[ch].name,
               (double)(name_x + hud_text_w(HF_S15, tr(CHARS[ch].name), 1.0f)), (double)XB);
      return false;
    }
  if (hud_text_w(HF_S12, tr("ESPERIENZA"), 1.0f) > XW) {
    snprintf(why, (size_t)n, "ESPERIENZA non sta sopra il suo blocco (%.1f pixel)", (double)hud_text_w(HF_S12, tr("ESPERIENZA"), 1.0f));
    return false;
  }
  for (int lv = 1; lv <= HERO_LEVEL_MAX; ++lv) {
    snprintf(buf, sizeof(buf), tr("LIVELLO %d!"), lv);
    const float tag = hud_text_w(HF_B11, buf, 1.0f) + 2.0f * 5.0f + 3.0f;
    snprintf(buf, sizeof(buf), tr("LIV. %d"), lv);
    const float label = hud_text_w(HF_S13, buf, 0.5f);
    if (XB + fmaxf(tag, label) > BAR_X - 4.0f) {
      snprintf(why, (size_t)n, "livello %d: la scritta (%.1f o %.1f pixel) arriva sopra la barra", lv, (double)tag, (double)label);
      return false;
    }
  }
  if (BAR_X + BAR_W + 4.0f + hud_text_w(HF_S13, "+99999", 0.5f) > XB + XW || XB + XW + 8.0f + hud_text_w(HF_S16, "999", 0.5f) > COL[0]) {
    snprintf(why, (size_t)n, "i punti di esperienza non stanno tra la barra e i mostri sconfitti");
    return false;
  }
  const float card_x = XB + hud_text_w(HF_B11, tr("NUOVA CARTA:"), 1.0f) + 8.0f;
  for (int c = CA_LEVEL_FIRST; c < NCARDS; ++c)
    if (card_x + hud_text_w(HF_S15, tr(CARDS[c].name), 0.5f) > COL[2]) {
      snprintf(why, (size_t)n, "NUOVA CARTA: %s non sta nella riga (arriva a %.1f, la riga finisce a %.1f)", CARDS[c].name,
               (double)(card_x + hud_text_w(HF_S15, tr(CARDS[c].name), 0.5f)), (double)COL[2]);
      return false;
    }
  // Four players: table, stars and round, then the footer (its buttons are 22 pixels tall).
  const float bottom = TY + 34.0f + 28.0f * (float)MAX_PLAYERS + 6.0f + 12.0f + 106.0f + 12.0f + 52.0f;
  if (TX0 < ui::SAFE_X || TX0 + TW > 640.0f - ui::SAFE_X || bottom > 480.0f - ui::SAFE_Y - 22.0f) {
    snprintf(why, (size_t)n, "con 4 giocatori la schermata arriva a %.0f, sopra i tasti in basso o fuori dal margine", (double)bottom);
    return false;
  }
  return true;
}

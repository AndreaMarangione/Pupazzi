// Hero choice: everyone with their own pad. Since 0.6 the cursor runs over all the nine heroes of
// the solar system: after the ones that can be played come, closed, those that arrive with their
// planets (which boss unlocks them; A says no), and every playable hero shows its level.
#include "game/screens/screens.h"
#include <stdio.h>
#include <string.h>

// The nine heroes are all in CHARS (each came with its planet, from 0.10 to 0.14) and hero_playable decides when it can be
// played. (0.10) Lesto, of Mercury: until the boss of
// Mercury is beaten the menu shows him closed as before, with the same name and the same line. (0.11) Nembo,
// of Jupiter, the same: closed until the Great Red Spot is beaten; (0.12) Anello, of Saturn, until the Guardian of the Rings is; (0.13)
// Rotolo, of Uranus, until the methane yeti is; (0.14) Marea, of Neptune, until the Kraken is.
static_assert(NCHARS == NHEROES, "nove eroi, tutti in CHARS");

// The unlock rule, the only place that says which heroes can be played: the four of the start always;
// the others (in CHARS since their planet is in the game: Lesto, 0.10) once the boss of their planet has
// been beaten (hero h comes from planet h). The game knows it from the progress being played (in a LAN
// game the host's, which travels with START): beating the boss of planet h opens planet h + 1, finishes
// its map (its first star: the last planet has no next one to open) and a later round of planet h means
// the same (the stars of a new round start from zero).
bool hero_playable(const Game& g, int hero) {
  (void)g;
  if (hero < 0 || hero >= NCHARS) return false;
  if (hero < NHEROES_START) return true;
  const SaveData* sd = save_data();
  if ((hero + 1 < NWORLDS && sd->maps_open[hero + 1] > 0) || (hero < NWORLDS && sd->giro[hero] > 1)) return true;
  for (int i = 0; i < maps_count(); ++i)
    if (maps_is_boss(i) && maps_world(i) == hero && (save_stars(maps_id(i)) & SAVE_STAR_DONE)) return true;
  return false;
}

// What may enter a game: hero itself if it can be played, otherwise the first playable one from
// the player's own place on (never a closed hero, whatever the menus hold).
int hero_or_playable(const Game& g, int hero, int player) {
  if (hero_playable(g, hero)) return hero;
  for (int k = 0; k < NHEROES; ++k) {
    const int c = ((player < 0 ? 0 : player) + k) % NHEROES;
    if (hero_playable(g, c)) return c;
  }
  return 0;
}

namespace screens {

const int CHARS_START_DELAY = 50;

namespace {

int hero_at(const Game& g, int i) { return g.hero_cur[i] >= 0 && g.hero_cur[i] < NHEROES ? g.hero_cur[i] : 0; }
const char* hero_name(int hero) { return CHARS[hero].name; }
const char* hero_who(int hero) { return CHARS[hero].who; }

// "si sblocca battendo il boss di MERCURIO": hero h comes from planet h.
void unlock_text(char* buf, int n, int hero) { snprintf(buf, (size_t)n, tr("si sblocca battendo il boss di %s"), tr(WORLD_NAMES[hero])); }
// The notice when A is pressed on a closed hero (in place of the footer): one line.
void unlock_notice(char* buf, int n, int hero) {
  snprintf(buf, (size_t)n, tr("%s si sblocca battendo il boss di %s"), tr(hero_name(hero)), tr(WORLD_NAMES[hero]));
}
void level_text(char* buf, int n, int level) { snprintf(buf, (size_t)n, tr("LIV. %d"), level); }

// Label with the level: next to the name above the heads (big) and in the player's box (small).
const int LV_FACE = HF_B12, LV_FACE_S = HF_B10;
const float LV_TRACK = 1.0f, LV_PAD = 6.0f, LV_H = 20.0f, LV_TRACK_S = 0.5f, LV_PAD_S = 4.0f, LV_H_S = 16.0f;
float level_w(const char* s, bool small) {
  return hud_text_w(small ? LV_FACE_S : LV_FACE, s, small ? LV_TRACK_S : LV_TRACK) + 2.0f * (small ? LV_PAD_S : LV_PAD) + 3.0f;
}

// The panel above the heads: who the hero under the cursor of player `show` is. First line: player,
// name, level (or CHIUSO), who they are; second line: shot and special, or which boss unlocks them.
struct Who {
  bool open;
  const char* name;
  char who[256], level[48], line2[256];
  const char *normal, *special;
  float w1, w2, W, X;          // natural widths of the two lines, panel
  float who_room, special_room, line2_room;
};
const float WHO_Y = 94.0f, WHO_H = 60.0f, WHO_MIN = 420.0f, WHO_MAX = 576.0f, WHO_PAD = 20.0f;

void who_of(const Game& g, int show, Who* p) {
  const int hero = hero_at(g, show);
  p->open = hero_playable(g, hero);
  p->name = tr(hero_name(hero));
  p->normal = p->special = "";
  p->line2[0] = 0;
  const float gpw = ui::gp_w(show), nw = hud_text_w(HF_B22, p->name, 2.0f);
  float chip;
  if (p->open) {
    const CharDef& cd = CHARS[hero];
    snprintf(p->who, sizeof(p->who), "%s · %s", tr(cd.who), tr(cd.role));
    level_text(p->level, sizeof(p->level), hero_level(g, hero));
    chip = level_w(p->level, false);
    p->normal = tr(cd.normal);
    p->special = tr(cd.special);
    // buttons 34 wide
    p->w2 = 2.0f * (34.0f + 8.0f) + hud_text_w(HF_S13, p->normal, 0.3f) + 20.0f + hud_text_w(HF_S13, p->special, 0.3f) + 2.0f;
  } else {
    snprintf(p->who, sizeof(p->who), "%s", tr(hero_who(hero)));
    snprintf(p->level, sizeof(p->level), "%s", tr("CHIUSO"));
    chip = level_w(p->level, false);
    unlock_text(p->line2, sizeof(p->line2), hero);
    p->w2 = 12.0f + 9.0f + hud_text_w(HF_S13, p->line2, 0.3f) + 2.0f;     // the lock, then the text
  }
  const float head = gpw + 10.0f + nw + 10.0f + chip + 12.0f;
  p->w1 = head + hud_text_w(HF_S13, p->who, 0.5f);
  p->W = fminf(fmaxf(fmaxf(p->w1, p->w2) + 2.0f * WHO_PAD, WHO_MIN), WHO_MAX);
  p->X = floorf(320.0f - p->W * 0.5f);
  p->who_room = p->W - 2.0f * WHO_PAD - head;
  p->special_room = p->W - 2.0f * WHO_PAD - (2.0f * (34.0f + 8.0f) + hud_text_w(HF_S13, p->normal, 0.3f) + 20.0f);
  p->line2_room = p->W - 2.0f * WHO_PAD - (12.0f + 9.0f);
}

// A team's colour made lighter, for its name over the landscape.
uint32_t rgb_light(uint32_t c) {
  uint32_t out = 0;
  for (int s = 0; s <= 16; s += 8) {
    const uint32_t v = (c >> s) & 255u;
    out |= (v + (255u - v) * 2u / 5u) << s;
  }
  return out;
}

// One box per player, at the bottom.
const float BOX_Y = 346.0f, BOX_W = 134.0f, BOX_H = 82.0f;
float box_x(int i) { return 32.5f + 147.0f * (float)i; }

int footer_items(const char* it[8], bool duel) {
  int n = 0;
  it[n++] = "←→"; it[n++] = tr("personaggio");
  if (duel) { it[n++] = "↑↓"; it[n++] = tr("squadra"); }      // (0.15) Contro
  it[n++] = "A"; it[n++] = tr("pronto");
  it[n++] = "B"; it[n++] = tr("esci");
  return n;
}

// (0.15) Contro: the boxes stand in the order of the teams, the reds on the left and the blues on the right; between them "VS".
int box_at(const Game& g, int i) { return g.duel.menu ? duel_place(g, i) : i; }
uint32_t team_rgb(const Game& g, int i) { return g.duel.menu ? DUEL_RGB[g.duel.team[i] & 1] : 0u; }     // 0: the colour of the player

}  // namespace

// Opening the hero choice: whoever already plays starts from their hero; nobody is ready yet. Every
// cursor starts on a hero that can be played.
void chars_enter(Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    g.ready[i] = false;
    g.joined[i] = g.pl[i].active;
    if (g.pl[i].active) g.pick[i] = g.pl[i].ch;
    g.pick[i] = hero_or_playable(g, g.pick[i], i);
    g.hero_cur[i] = g.pick[i];
  }
  g.chars_t = 0;
  if (g.duel.menu) {                    // (0.15) Contro: one red, one blue, one red, one blue, until they change
    if (g.duel.team[0] + g.duel.team[1] + g.duel.team[2] + g.duel.team[3] != 2)
      for (int i = 0; i < MAX_PLAYERS; ++i) g.duel.team[i] = (uint8_t)(i & 1);
    duel_fill(g);
  }
}

void chars_update(Game& g) {
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    if (!g.joined[i]) {
      if (confirm(g, i)) {
        g.joined[i] = true;
        g.ready[i] = false;
        g.hero_cur[i] = g.pick[i] = hero_or_playable(g, g.pick[i], i);
        if (g.duel.menu) duel_fill(g);
        ev_sound_ui(g, SND_UI_OK);
      }
      continue;
    }
    if (!g.ready[i]) {
      if (g.duel.menu && (g.in[i].nav == NAV_UP || g.in[i].nav == NAV_DOWN)) {       // (0.15) Contro: to the other team
        if (duel_switch(g, i)) {
          ev_sound_ui(g, SND_UI_MOVE);
        } else {
          ev_sound_ui(g, SND_UI_BACK);
          info(g, tr("l'altra squadra è al completo"));
        }
      }
      // The cursor goes around all the heroes, closed ones included; pick follows it only onto
      // those that can be played, so what the game reads is always a playable hero.
      const int step = g.in[i].nav == NAV_LEFT ? NHEROES - 1 : (g.in[i].nav == NAV_RIGHT ? 1 : 0);
      if (step) {
        g.hero_cur[i] = (hero_at(g, i) + step) % NHEROES;
        if (hero_playable(g, g.hero_cur[i])) g.pick[i] = g.hero_cur[i];
        ev_sound_ui(g, SND_UI_MOVE);
      }
      if (confirm(g, i)) {
        const int hero = hero_at(g, i);
        if (hero_playable(g, hero)) {
          g.pick[i] = hero;
          g.ready[i] = true;
          ev_sound_ui(g, SND_UI_OK);
        } else {                        // closed: no, and which boss unlocks it
          char buf[200];
          unlock_notice(buf, sizeof(buf), hero);
          info(g, buf);
          ev_sound_ui(g, SND_UI_BACK);
        }
      } else if (back(g, i)) {
        ev_sound_ui(g, SND_UI_BACK);
        g.joined[i] = false;
        if (g.pl[i].active) player_leave(g, i);
        bool any = false;
        for (int j = 0; j < MAX_PLAYERS; ++j) any |= g.joined[j];
        if (!any) { go_screen(g, g.duel.menu ? SC_ARENA : SC_MAPS); return; }
      }
    } else if (back(g, i)) {
      g.ready[i] = false;
      ev_sound_ui(g, SND_UI_BACK);
    }
  }
  int joined = 0, ready = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    joined += g.joined[i];
    ready += g.joined[i] && g.ready[i];
  }
  if (joined > 0 && ready == joined) {
    if (++g.chars_t >= CHARS_START_DELAY) {
      for (int i = 0; i < MAX_PLAYERS; ++i) {
        if (g.joined[i]) player_join(g, i, hero_or_playable(g, g.pick[i], i), false);   // the only way from this menu into a game
        else if (g.pl[i].active) player_leave(g, i);
      }
      start_map(g, g.map_sel);
    }
  } else {
    g.chars_t = 0;
  }
}

void chars_hud(const Game& g, Hud* h) {
  char buf[256], name[128];
  ui::scrim_top(h);
  ui::scrim_bottom(h, 160.0f);
  ui::title(h, 320, 22, HF_T38, tr("CHI GIOCA?"), 3.0f);
  hud_upper(name, tr(g.L.name), sizeof(name));
  const int w = maps_world(g.map_sel);
  if (g.duel.menu) snprintf(buf, sizeof(buf), "%s · %s", name, tr(WORLD_NAMES[w >= 0 && w < NWORLDS ? w : 0]));
  else snprintf(buf, sizeof(buf), tr("%s · %s · GIRO %d"), name, tr(WORLD_NAMES[w >= 0 && w < NWORLDS ? w : 0]), world_giro(w));
  {
    char fitted[256];
    ui::fit(fitted, sizeof(fitted), buf, HF_S15, 2.0f, 576.0f);
    ui::text(h, 321, 81, HF_S15, A(ui::SCRIM, 0.9f), fitted, 2.0f, 0);
    ui::text(h, 320, 80, HF_S15, O(ui::FTX), fitted, 2.0f, 0);
  }
  // The hero of whoever chooses first: who it is, level, attack and special.
  int show = -1;
  for (int i = 0; i < MAX_PLAYERS && show < 0; ++i)
    if (g.joined[i] && !g.ready[i]) show = i;
  if (show >= 0) {
    Who p;
    who_of(g, show, &p);
    const float X = p.X, W = p.W;
    char fitted[256];
    ui::panel(h, X, WHO_Y, W, WHO_H, 12.0f);
    float x = X + WHO_PAD;
    x += ui::gp(h, x, 112, show, HF_B11, team_rgb(g, show)) + 10.0f;
    ui::text(h, x, 112, HF_B22, O(p.open ? ui::TX : ui::MU), p.name, 2.0f);
    x += hud_text_w(HF_B22, p.name, 2.0f) + 10.0f;
    x += ui::tag(h, x, 112, p.level, p.open ? ui::L1 : ui::L2, LV_FACE, LV_TRACK, LV_PAD, LV_H) + 12.0f;
    ui::text(h, x, 113, HF_S13, O(ui::MU), ui::fit(fitted, sizeof(fitted), p.who, HF_S13, 0.5f, p.who_room), 0.5f);
    x = X + WHO_PAD;
    if (p.open) {
      x += ui::keycap(h, x, 137, "R1", false) + 8.0f;
      ui::text(h, x, 137, HF_S13, O(ui::TX), p.normal, 0.3f);
      x += hud_text_w(HF_S13, p.normal, 0.3f) + 20.0f;
      x += ui::keycap(h, x, 137, "L1", false) + 8.0f;
      ui::text(h, x, 137, HF_S13, O(ui::L1), ui::fit(fitted, sizeof(fitted), p.special, HF_S13, 0.3f, p.special_room), 0.3f);
    } else {
      ui::lock(h, x, 137.0f - 7.0f, false, ui::L2);
      ui::text(h, x + 12.0f + 9.0f, 137, HF_S13, O(ui::TX), ui::fit(fitted, sizeof(fitted), p.line2, HF_S13, 0.3f, p.line2_room), 0.3f);
    }
  }
  // One box per player, at the bottom.
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    const float x = box_x(box_at(g, i)), y = BOX_Y, W = BOX_W, H = BOX_H, cx = x + W * 0.5f;
    if (g.duel.menu) {                            // (0.15) Contro: the colour of the team, over the box
      const uint32_t c = DUEL_RGB[g.duel.team[i] & 1];
      hud_box(h, x + 10.0f, y - 7.0f, W - 20.0f, 5.0f, 2.0f, O(c));
    }
    if (!g.joined[i]) {
      ui::panel_off(h, x, y, W, H, 12.0f);
      ui::gp(h, x + 12.0f, y + 16.0f, i, HF_B11, team_rgb(g, i));
      if (g.duel.menu) ui::text(h, x + W - 12.0f, y + 16.0f, HF_S12, O(ui::MU), "PC", 1.0f, 1);      // the computer, until somebody comes
      if (!net_console(g, i)) {                   // LAN game: no console in this place
        ui::text(h, cx, y + 52.0f, HF_S13, O(ui::DIS), tr("nessuna console"), 0.5f, 0);
        continue;
      }
      if (blinking(g, 20)) {
        const char* t = tr("entra");
        const float kw = 22.0f + 7.0f + hud_text_w(HF_S13, t, 0.5f);
        ui::key(h, cx - kw * 0.5f, y + 52.0f, "A");
        ui::text(h, cx - kw * 0.5f + 29.0f, y + 52.0f, HF_S13, O(ui::MU), t, 0.5f);
      }
      continue;
    }
    const int hero = hero_at(g, i);
    const bool open = hero_playable(g, hero);
    if (g.ready[i]) ui::card_sel(h, x, y, W, H, 12.0f);
    else ui::panel(h, x, y, W, H, 12.0f);
    const float gw = ui::gp(h, x + 12.0f, y + 16.0f, i, HF_B11, team_rgb(g, i));
    if (open) {
      // The hero's face and, between the player's label and the face, its level.
      ui::face(h, x + W - 12.0f - 24.0f, y + 5.0f, 24, hero, 0);
      level_text(buf, sizeof(buf), hero_level(g, hero));
      ui::tag(h, x + 12.0f + gw + 6.0f, y + 16.0f, buf, ui::L1, LV_FACE_S, LV_TRACK_S, LV_PAD_S, LV_H_S);
    } else {
      ui::lock(h, x + W - 12.0f - 22.0f, y + 5.0f, true, ui::L2);
    }
    const char* nm = tr(hero_name(hero));
    ui::text(h, cx, y + 46.0f, HF_B16, O(open ? ui::TX : ui::MU), nm, 2.0f, 0);
    if (!g.ready[i]) {
      const float nw = hud_text_w(HF_B16, nm, 2.0f);
      ui::chev(h, cx - nw * 0.5f - 18.0f, y + 40.0f, false, ui::L1);
      ui::chev(h, cx + nw * 0.5f + 10.0f, y + 40.0f, true, ui::L1);
      if (open) {
        const char* t = tr("pronto");
        const float kw = 22.0f + 7.0f + hud_text_w(HF_S13, t, 0.5f);
        ui::key(h, cx - kw * 0.5f, y + 66.0f, "A");
        ui::text(h, cx - kw * 0.5f + 29.0f, y + 66.0f, HF_S13, O(ui::MU), t, 0.5f);
      } else {
        ui::text(h, cx, y + 66.0f, HF_B13, O(ui::L2), tr("CHIUSO"), 2.0f, 0);
      }
    } else {
      ui::text(h, cx, y + 66.0f, HF_B13, O(ui::L1), tr("PRONTO!"), 2.0f, 0);
    }
  }
  if (g.duel.menu) {                              // the names of the teams, between the boxes and the heroes
    for (int t = 0; t < 2; ++t) {
      const float x = 0.5f * (box_x(2 * t) + box_x(2 * t + 1) + BOX_W);
      ui::text(h, x + 1.0f, BOX_Y - 18.0f + 1.0f, HF_B16, A(ui::SCRIM, 0.9f), t ? tr("BLU") : tr("ROSSI"), 4.0f, 0);
      ui::text(h, x, BOX_Y - 18.0f, HF_B16, O(rgb_light(DUEL_RGB[t])), t ? tr("BLU") : tr("ROSSI"), 4.0f, 0);
    }
  }
  if (g.chars_t > 0) ui::title(h, 320, 234, HF_T44, tr("SI PARTE!"), 6.0f, false);
  // Footer, or the notice of a closed hero in its place.
  if (g.session.info_t > 0) {
    toast(h, g.session.info, ui::L1);
  } else {
    const char* it[8];
    ui::footer(h, it, footer_items(it, g.duel.menu));
  }
}

}  // namespace screens

using namespace screens;

// Tests: in the current language, with the heroes under the cursors of whoever has joined (closed
// ones too) and the levels at their widest, no text is cut or leaves its box.
bool chars_layout_ok(const Game& g, char* why, int n) {
  char buf[256];
  why[0] = 0;
  auto bad = [&](const char* what, const char* s) {
    if (!why[0]) snprintf(why, (size_t)n, "%s: %s", what, s);
    return false;
  };
  const char* title = tr("CHI GIOCA?");
  if (hud_text_w(HF_T38, title, 3.0f) + 2.0f * 64.0f > 640.0f - 2.0f * ui::SAFE_X) return bad("titolo largo", title);
  char lv[48];
  level_text(lv, sizeof(lv), HERO_LEVEL_MAX);
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    if (!g.joined[i]) continue;
    const int hero = hero_at(g, i);
    const bool open = hero_playable(g, hero);
    // The panel above the heads, as if this player were the one it shows.
    Who p;
    who_of(g, i, &p);
    if (p.X < ui::SAFE_X || p.X + p.W > 640.0f - ui::SAFE_X) return bad("riquadro dell'eroe fuori dal margine", p.name);
    const float extra = open ? level_w(lv, false) - level_w(p.level, false) : 0.0f;     // room for the highest level
    if (p.w1 + fmaxf(extra, 0.0f) + 2.0f * WHO_PAD > WHO_MAX) return bad("chi e' l'eroe: tagliato", p.who);
    if (hud_text_w(HF_S13, open ? p.special : p.line2, 0.3f) > (open ? p.special_room : p.line2_room))
      return bad(open ? "speciale tagliato" : "riga dello sblocco tagliata", open ? p.special : p.line2);
    // The player's box: label, level and face in a row; the name between the arrows; the last line.
    const float x = box_x(i), gw = ui::gp_w(i);
    if (x < ui::SAFE_X || x + BOX_W > 640.0f - ui::SAFE_X || BOX_Y + BOX_H > 480.0f - ui::SAFE_Y - 22.0f - 4.0f)
      return bad("riquadro del giocatore fuori posto", "");
    if (open && x + 12.0f + gw + 6.0f + level_w(lv, true) > x + BOX_W - 12.0f - 24.0f - 3.0f) return bad("livello sopra la faccia", lv);
    const char* nm = tr(hero_name(hero));
    if (hud_text_w(HF_B16, nm, 2.0f) + 2.0f * 18.0f > BOX_W - 8.0f) return bad("nome largo nel riquadro", nm);
    const char* last = open ? tr("pronto") : tr("CHIUSO");
    const float lw = open ? 22.0f + 7.0f + hud_text_w(HF_S13, last, 0.5f) : hud_text_w(HF_B13, last, 2.0f);
    if (lw > BOX_W - 16.0f || hud_text_w(HF_B13, tr("PRONTO!"), 2.0f) > BOX_W - 16.0f) return bad("ultima riga larga nel riquadro", last);
    // The notice of a closed hero: one line, so that it stays under the boxes.
    if (!open) {
      unlock_notice(buf, sizeof(buf), hero);
      if (hud_text_w(HF_S14, buf, 0.5f) > 440.0f) return bad("avviso dell'eroe chiuso su piu' righe", buf);
    }
  }
  const char* it[8];
  const int ni = footer_items(it, g.duel.menu);
  float fw = 0.0f;
  for (int k = 0; k + 1 < ni; k += 2) {
    if (k > 0) fw += 8.0f;
    fw += (it[k][1] ? fmaxf(34.0f, hud_text_w(HF_B10, it[k], 1.0f) + 17.0f) : 22.0f) + 7.0f + hud_text_w(HF_S14, it[k + 1], 0.5f) + 7.0f;
  }
  if (ui::SAFE_X + fw > 640.0f - ui::SAFE_X) return bad("piede largo", it[1]);
  if (hud_text_w(HF_B16, tr("ROSSI"), 4.0f) > 2.0f * BOX_W || hud_text_w(HF_B16, tr("BLU"), 4.0f) > 2.0f * BOX_W) return bad("nome della squadra largo", tr("ROSSI"));
  if (hud_text_w(HF_S14, tr("l'altra squadra è al completo"), 0.5f) > 440.0f) return bad("avviso della squadra largo", tr("l'altra squadra è al completo"));
  return true;
}

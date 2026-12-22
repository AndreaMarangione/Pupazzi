// Contro (0.15), two against two: the nine arenas, the teams, what hits whom, the match (countdown, score, falls, returns, extra time),
// the computers, the menus, the picture; nothing of it stays in the saved game.
//   make build/native/test_contro && ./build/native/test_contro [--immagini DIR]
#define BT_WORLD WORLD_TERRA
#define BT_BOSS BOSS_GLADIATORE
#define BT_ACTS 9
#define BT_BASE "/tmp/pupazzi_test_contro_XXXXXX"
#include "boss_test.h"
#include "engine/ui.h"

#define NEED(ok) do { if (!(ok)) { EXPECT(false, "la prova non parte: " #ok); return; } } while (0)

// The arena of planet w with heroes `chars` (a digit each) all driven from here; past the countdown if `play`.
static bool match(int w, const char* chars, bool play = true) {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  const int m = duel_map(w);
  if (m < 0) return false;
  game_quick_start(g, m, (int)strlen(chars), chars);
  if (!g.duel.on || g.screen != SC_PLAY) return false;
  if (play) step(DUEL_READY + 2);
  return !play || g.duel.state == DU_PLAY;
}
static void stand(int i, int cx, int cz) {
  Player& p = g.pl[i];
  p.pos = cell_center(&g.L, cx, cz);
  p.pos.y = level_ground(&g.L, p.pos.x, p.pos.z, 0.0f, PL_STEP);
  p.vx = p.vz = p.vy = p.kx = p.kz = 0.0f;
  p.grounded = true;
}
static void press(int i, int b, bool on) {
  if (on) g_pads[i].btn |= (uint16_t)(1u << b);
  else g_pads[i].btn &= (uint16_t)~(1u << b);
}
// A tap in the menus.
static void tap(int i, int b) {
  press(i, b, true);
  step(2);
  press(i, b, false);
  step(3);
}
static void start(int i) {               // a short START, as the core tells the game
  g.start_tap[i] = true;
  step(2);
}
static int cpus(void) {
  int n = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) n += g.duel.cpu[i];
  return n;
}
static void open_all(void) {
  SaveData* sd = save_data();
  for (int i = 0; i < NWORLDS; ++i) sd->maps_open[i] = 4;
  for (int i = 0; i < maps_count(); ++i)
    if (maps_is_boss(i)) save_add_stars(maps_id(i), SAVE_STAR_DONE);
}

TEST_CASE("1) nove arene, una per pianeta, dopo le mappe della campagna: specchiate, senza mostri, tutte pavimento tra le due basi") {
  open_game(save_dir("contro"));
  game_init(g);
  EXPECT(maps_total() - maps_count() == NWORLDS, "nove arene oltre alle mappe della campagna");
  int bad = 0;
  for (int w = 0; w < NWORLDS; ++w) {
    if (!match(w, "0123", false)) {
      snprintf(buf, sizeof(buf), "l'arena di %s non parte: %s", WORLD_NAMES[w], g.map_note);
      EXPECT(false, buf);
      continue;
    }
    const Level& L = g.L;
    int odd = 0, solid_odd = 0;
    for (int z = 0; z < L.H; ++z)
      for (int x = 0; x < L.W; ++x) {
        odd += L.cell[z][x] != L.cell[z][L.W - 1 - x];
        solid_odd += fabsf(level_solid_top(&L, x, z) - level_solid_top(&L, L.W - 1 - x, z)) > 0.01f;
      }
    int items_odd = 0;
    for (int a = 0; a < L.nitems; ++a) {
      bool twin = false;
      for (int b = 0; b < L.nitems; ++b) twin |= L.items[b].kind == L.items[a].kind && L.items[b].cx == L.W - 1 - L.items[a].cx && L.items[b].cz == L.items[a].cz;
      items_odd += !twin;
    }
    const ZoneDef& z = L.zones[0];
    const float mid = 0.5f * (z.wx0 + z.wx1);
    bool starts = true;
    for (int k = 0; k < 2; ++k) starts &= fabsf((z.start[k].x - mid) + (z.start[k + 2].x - mid)) < 0.01f && z.start[k].x < mid - 7.0f && z.start[k].z == z.start[k + 2].z;
    int foes = 0;
    for (int k = MAX_PLAYERS; k < MAX_MONSTERS; ++k) foes += g.mo[k].alive;
    const bool ok = odd == 0 && solid_odd == 0 && items_odd == 0 && starts && foes == 0 && z.nspawn == 0 && L.nzones == 1 && L.boss == BOSS_NONE && maps_world(g.map_idx) == w;
    snprintf(buf, sizeof(buf), "%s, %s: %d x %d, %d caselle e %d oggetti senza gemello, %d mostri", WORLD_NAMES[w], L.name, L.W - 2, L.H - 2, odd, items_odd, foes);
    EXPECT(ok, buf);
    bad += !ok;
  }
  char err[300];
  static Level t;
  EXPECT(!level_parse(&t, "nome: x\nmondo: terra\nstile: piramidi\ncontro: si\n---\n#######\n#1.2..#\n#.....#\n#######\n", err, sizeof(err)), "un'arena senza le quattro partenze non si carica");
}

TEST_CASE("2) il conto alla rovescia: tre secondi fermi e intoccabili, poi VIA!; i posti vuoti sono del computer, due per squadra") {
  NEED(match(WORLD_LUNA, "01", false));
  int red = 0;
  for (int i = 0; i < MAX_PLAYERS; ++i) red += g.duel.team[i] == 0;
  EXPECT(red == 2 && g.duel.team[0] != g.duel.team[1], "due rossi e due blu; il primo e il secondo giocatore uno contro l'altro");
  EXPECT(!g.duel.cpu[0] && !g.duel.cpu[1] && g.duel.cpu[2] && g.duel.cpu[3] && g.pl[2].active && g.pl[3].active, "i due posti vuoti al computer");
  bool twice = false;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < i; ++j) twice |= g.pl[i].ch == g.pl[j].ch;
  EXPECT(!twice, "quattro eroi diversi");
  g_pads[0].lx = 1.0f;
  const Vec3 at = g.pl[0].pos;
  float moved = 0.0f;
  for (int f = 0; f < DUEL_READY - 2; ++f) {
    step();
    for (int i = 0; i < 4; ++i) moved = fmaxf(moved, dist2d(g.pl[i].pos, duel_spot(g, i)));
  }
  EXPECT(moved < 0.05f && dist2d(at, g.pl[0].pos) < 0.05f && g.duel.state == DU_READY, "nessuno si muove prima del VIA!");
  step(40);
  EXPECT(g.duel.state == DU_PLAY && g.pl[0].pos.x > at.x + 1.0f, "poi si gioca");
}

TEST_CASE("3) nessuno colpisce i compagni; ogni eroe, col colpo e con lo speciale, colpisce gli avversari") {
  open_all();
  for (int ch = 0; ch < NCHARS; ++ch) {
    float took[2][2] = { { 0, 0 }, { 0, 0 } };
    for (int foe = 0; foe < 2; ++foe)
      for (int sp = 0; sp < 2; ++sp) {
        char cs[5] = { (char)('0' + ch), '0', '0', '0', 0 };
        for (int k = 1, c = 0; k < 4; ++c)
          if (c != ch) cs[k++] = (char)('0' + c);
        NEED(match(WORLD_LUNA, cs));
        const int t = foe ? 1 : 2;                     // the teams of a quick start: 0 and 2 the reds, 1 and 3 the blues
        for (int i = 1; i < 4; ++i)
          if (i != t) stand(i, i == 1 ? 21 : (i == 2 ? 1 : 21), i == 3 ? 15 : 1);
        stand(0, 6, 5);
        // (a special that is thrown lands at the end of its range with the stick all the way: there; the others from close by)
        stand(t, !sp ? 9 : (CHARS[ch].aim_sp == AIM_LOB ? 6 + (int)(CHARS[ch].sp_range + 0.5f) : 8), 5);
        g.pl[t].invuln = 0;
        g.pl[t].hp = g.pl[t].hp_max = 100000.0f;
        g.pl[0].charge = sp ? 100000.0f : 0.0f;
        g_pads[0].rx = 1.0f;
        step(4);
        press(0, sp ? PAD_L : PAD_R, true);
        const Vec3 home = g.pl[t].pos;
        for (int f = 0; f < 150; ++f) {
          step();
          if (f == 6 && sp) press(0, PAD_L, false);
          if (dist2d(g.pl[t].pos, home) > 1.0f) g.pl[t].pos = home;
        }
        took[foe][sp] = 100000.0f - g.pl[t].hp;
      }
    snprintf(buf, sizeof(buf), "%s: al compagno %.0f e %.0f, all'avversario %.0f col colpo e %.0f con lo speciale", CHARS[ch].name, (double)took[0][0], (double)took[0][1],
             (double)took[1][0], (double)took[1][1]);
    EXPECT(took[0][0] == 0.0f && took[0][1] == 0.0f && took[1][0] > 5.0f && took[1][1] > 5.0f, buf);
  }
}

TEST_CASE("4) Marea cura i compagni e non gli avversari; Anello con i suoi anelli para i colpi degli avversari") {
  NEED(match(WORLD_LUNA, "8123"));
  for (int foe = 0; foe < 2; ++foe) {
    const int t = foe ? 1 : 2;
    stand(0, 6, 5);
    stand(t, 8, 5);
    stand(foe ? 2 : 1, 1, 1);
    stand(3, 21, 15);
    g.pl[t].hp = 50.0f;
    g.pl[t].invuln = 0;
    g.pl[0].charge = 100000.0f;
    press(0, PAD_L, true);
    step(6);
    press(0, PAD_L, false);
    step(80);
    snprintf(buf, sizeof(buf), "l'onda di Marea: %s da 50 a %.0f", foe ? "l'avversario" : "il compagno", (double)g.pl[t].hp);
    EXPECT(foe ? g.pl[t].hp < 50.0f : g.pl[t].hp > 50.0f, buf);
    step(200);
  }
  // Astro (blue, player 2) fires at Anello, first without and then with his rings round him.
  float took[2];
  for (int r = 0; r < 2; ++r) {
    NEED(match(WORLD_LUNA, "6012"));
    stand(0, 6, 5);
    stand(1, 11, 5);
    stand(2, 1, 1);
    stand(3, 21, 15);
    g.pl[0].hp = g.pl[0].hp_max = 10000.0f;
    g_pads[1].rx = -1.0f;
    if (r) {
      g.pl[0].charge = 100000.0f;
      press(0, PAD_L, true);
      step(4);
      press(0, PAD_L, false);
    }
    press(1, PAD_R, true);
    step(100);
    took[r] = 10000.0f - g.pl[0].hp;
  }
  snprintf(buf, sizeof(buf), "Astro contro Anello: %.0f, con gli anelli %.0f", (double)took[0], (double)took[1]);
  EXPECT(took[0] > 20.0f && took[1] < took[0] * 0.5f, buf);
}

TEST_CASE("4b) le bombe fanno danno agli avversari, non ai compagni ne' a chi le lascia; una spinta puo' buttare di sotto un avversario") {
  NEED(match(WORLD_LUNA, "0123"));
  stand(0, 6, 5);
  stand(1, 7, 5);
  stand(2, 5, 5);
  stand(3, 21, 15);
  for (int i = 0; i < 3; ++i) g.pl[i].hp = g.pl[i].hp_max = 1000.0f;
  g.pl[1].invuln = 0;
  g.pl[0].bombs = 1;
  tap(0, PAD_L2);
  step(200);
  snprintf(buf, sizeof(buf), "la bomba: avversario %.0f, compagno %.0f, chi l'ha lasciata %.0f", (double)(1000.0f - g.pl[1].hp), (double)(1000.0f - g.pl[2].hp),
           (double)(1000.0f - g.pl[0].hp));
  EXPECT(g.pl[1].hp < 990.0f && g.pl[2].hp == 1000.0f && g.pl[0].hp == 1000.0f, buf);
  NEED(match(WORLD_TERRA, "0123"));
  int px = -1, pz = -1;
  for (int z = 0; z < g.L.H && px < 0; ++z)
    for (int x = 0; x < g.L.W && px < 0; ++x)
      if (g.L.cell[z][x] == C_PIT) { px = x; pz = z + 1; }
  NEED(px > 0);
  stand(1, px - 1, pz);
  g.pl[1].pos.x += 0.3f;
  g.pl[1].invuln = 0;
  hurt_player(g, 1, 1.0f, g.pl[1].pos - v3(3.0f, 0.0f, 0.0f), 9.0f);
  for (int f = 0; f < 120 && g.pl[1].alive; ++f) step();
  EXPECT(!g.pl[1].alive && g.duel.score[0] == 1, "spinto nel cenote: giu', e un punto agli altri");
}

TEST_CASE("5) chi elimina prende il punto e un po' di vita; chi e' a terra rientra dopo 3 secondi nella sua base, pieno e intoccabile finche' non colpisce") {
  NEED(match(WORLD_LUNA, "0123"));
  stand(0, 6, 5);
  stand(1, 9, 5);
  stand(2, 1, 1);
  stand(3, 21, 15);
  g.pl[1].hp = 3.0f;
  g.pl[0].hp = 50.0f;
  g_pads[0].rx = 1.0f;
  press(0, PAD_R, true);
  int f = 0;
  for (; f < 200 && g.pl[1].alive; ++f) step();
  press(0, PAD_R, false);
  EXPECT(!g.pl[1].alive && g.duel.score[0] == 1 && g.duel.score[1] == 0 && g.pl[0].kills == 1 && g.pl[0].hp > 50.0f, "Astro elimina Mochi: un punto ai rossi, e un po' di vita ad Astro");
  g_pads[0].rx = 0.0f;
  int back = 0;
  for (; back < 400 && !g.pl[1].alive; ++back) step();
  snprintf(buf, sizeof(buf), "rientra dopo %d fotogrammi, a %.2f m dal suo posto", back, (double)dist2d(g.pl[1].pos, duel_spot(g, 1)));
  EXPECT(back >= DUEL_BACK - 2 && back <= DUEL_BACK + 2 && dist2d(g.pl[1].pos, duel_spot(g, 1)) < 0.3f && g.pl[1].hp == g.pl[1].hp_max, buf);
  EXPECT(!hurt_player(g, 1, 10.0f, g.pl[0].pos, 1.0f), "appena rientrato non si puo' colpire");
  g_pads[1].rx = 1.0f;
  press(1, PAD_R, true);
  step(12);
  press(1, PAD_R, false);
  EXPECT(g.pl[1].invuln == 0, "appena colpisce si'");
}

TEST_CASE("6) chi cade in un buco da solo da' un punto agli altri; se qualcuno l'aveva appena colpito il punto e' suo") {
  NEED(match(WORLD_TERRA, "0123"));
  int px = -1, pz = -1;
  for (int z = 0; z < g.L.H && px < 0; ++z)
    for (int x = 0; x < g.L.W && px < 0; ++x)
      if (g.L.cell[z][x] == C_PIT) { px = x + 1; pz = z + 1; }
  NEED(px > 0);
  stand(1, px, pz);
  for (int f = 0; f < 200 && g.pl[1].alive; ++f) step();
  EXPECT(!g.pl[1].alive && g.duel.score[0] == 1 && g.pl[0].kills + g.pl[2].kills == 0, "un blu nel cenote: un punto ai rossi, a nessuno in particolare");
  for (int f = 0; f < 400 && !g.pl[1].alive; ++f) step();
  g.pl[1].invuln = 0;
  duel_view(g, 0);
  damage_monster(g, 1, 10.0f, 0, v3(1, 0, 0), 0.0f, true);
  duel_view(g, -1);
  stand(1, px, pz);
  for (int f = 0; f < 200 && g.pl[1].alive; ++f) step();
  EXPECT(g.duel.score[0] == 2 && g.pl[0].kills == 1, "colpito e poi caduto: il punto e' di chi l'aveva colpito");
}

TEST_CASE("7) due minuti, poi vince chi ha di piu'; in parita' si va avanti fino alla prima eliminazione; poi la classifica e la rivincita") {
  NEED(match(WORLD_LUNA, "0123"));
  g.duel.score[1] = 4;
  int f = 0;
  for (; f < DUEL_TIME + 100 && g.duel.state != DU_END; ++f) step();
  snprintf(buf, sizeof(buf), "finisce dopo %d fotogrammi", f);
  EXPECT(g.duel.state == DU_END && g.duel.winner == 1 && f > DUEL_TIME - 10 && f <= DUEL_TIME, buf);
  EXPECT(g.phase == PH_MAP_DONE && g.msg_t > 0 && !strcmp(g.msg, tr("VINCONO I BLU!")), "VINCONO I BLU!");
  step(250);
  EXPECT(g.screen == SC_DUEL && g.duel.on, "la classifica");
  tap(0, PAD_A);
  step(30);
  EXPECT(g.screen == SC_DUEL || g.screen == SC_PLAY, "(A subito dopo)");
  for (int k = 0; k < 40 && g.screen != SC_PLAY; ++k) tap(0, PAD_A);
  EXPECT(g.screen == SC_PLAY && g.duel.on && g.duel.state == DU_READY && g.duel.score[1] == 0 && cpus() == 0, "A: la rivincita, da zero, con gli stessi giocatori");
  NEED(match(WORLD_LUNA, "0123"));
  for (f = 0; f < DUEL_TIME + 100 && g.duel.state == DU_PLAY; ++f) step();
  EXPECT(g.duel.state == DU_OVER && g.phase != PH_MAP_DONE, "0 a 0: i supplementari");
  step(600);
  EXPECT(g.duel.state == DU_OVER, "si gioca finche' serve");
  stand(0, 6, 5);
  stand(1, 9, 5);
  g.pl[1].hp = 1.0f;
  g_pads[0].rx = 1.0f;
  press(0, PAD_R, true);
  for (f = 0; f < 200 && g.duel.state == DU_OVER; ++f) step();
  EXPECT(g.duel.state == DU_END && g.duel.winner == 0 && g.duel.score[0] == 1, "la prima eliminazione decide");
}

TEST_CASE("8) talismani, bombe e casse tornano; una cassa non rispunta sotto i piedi di nessuno") {
  NEED(match(WORLD_LUNA, "0123"));
  int it = -1, box = -1;
  for (int k = 0; k < g.L.nitems; ++k)
    if (g.L.items[k].crate < 0 && g.L.items[k].kind == IT_BOMB) it = k;
  for (int k = 0; k < g.L.ndyn; ++k)
    if (g.L.dyn[k].type == C_BREAK) box = k;
  NEED(it >= 0 && box >= 0);
  stand(0, g.L.items[it].cx, g.L.items[it].cz);
  step(3);
  EXPECT(!g.item_on[it] && g.pl[0].bombs == 1, "la bomba raccolta");
  crate_damage(g, box, 1000.0f, v3(0, 0, 0));
  EXPECT(g.L.dyn[box].hp <= 0.0f, "la cassa rotta");
  stand(0, g.L.dyn[box].cx, g.L.dyn[box].cz);
  int bomb_at = 0;
  for (int f = 1; f < DUEL_CRATE_BACK + 200; ++f) {
    step();
    if (g.item_on[it] && !bomb_at) bomb_at = f;
  }
  snprintf(buf, sizeof(buf), "la bomba torna dopo %d fotogrammi", bomb_at);
  EXPECT(bomb_at > DUEL_ITEM_BACK - 10 && bomb_at < DUEL_ITEM_BACK + 10, buf);
  EXPECT(g.L.dyn[box].hp <= 0.0f, "sulle macerie c'e' un eroe: la cassa aspetta");
  stand(0, 6, 5);
  step(60);
  EXPECT(g.L.dyn[box].hp > 0.0f, "se ne va: la cassa e' di nuovo intera");
}

TEST_CASE("9) i menu: COME SI GIOCA? > CONTRO > l'arena > CHI GIOCA? con le squadre > la partita, e indietro") {
  game_init(g);
  memset(g_pads, 0, sizeof(g_pads));
  go_screen(g, SC_MODE);
  step(3);
  tap(0, PAD_RIGHT);
  tap(0, PAD_A);
  EXPECT(g.screen == SC_ARENA && g.L.duel && g.duel.menu && !g.duel.on, "CONTRO apre la scelta dell'arena");
  for (int k = 0; k < 12; ++k) tap(0, PAD_RIGHT);
  EXPECT(g.duel.arena == NWORLDS - 1, "si arriva fino a Nettuno e ci si ferma");
  tap(0, PAD_LEFT);
  step(20);
  EXPECT(g.L.world == WORLD_URANO, "dietro c'e' l'arena scelta");
  tap(0, PAD_A);
  EXPECT(g.screen == SC_CHARS, "CHI GIOCA?");
  tap(0, PAD_A);
  tap(1, PAD_A);
  EXPECT(g.joined[0] && g.joined[1] && g.duel.team[0] != g.duel.team[1], "i primi due: uno per squadra");
  tap(1, PAD_UP);
  int red = 0;
  for (int i = 0; i < 4; ++i) red += g.duel.team[i] == 0;
  EXPECT(g.duel.team[0] == g.duel.team[1] && red == 2, "su: nella stessa squadra, e le squadre restano di due");
  tap(2, PAD_A);
  tap(3, PAD_A);
  EXPECT(g.duel.team[2] == g.duel.team[3] && g.duel.team[2] != g.duel.team[0], "il terzo e il quarto sono gli altri due");
  tap(2, PAD_A);                  // ready
  tap(3, PAD_A);
  tap(1, PAD_DOWN);
  EXPECT(g.duel.team[0] == g.duel.team[1] && g.session.info_t > 0, "gli avversari sono pronti: non si puo' cambiare, e lo dice");
  tap(3, PAD_B);
  tap(1, PAD_DOWN);
  EXPECT(g.duel.team[1] == g.duel.team[2] && g.duel.team[3] == g.duel.team[0], "uno non e' piu' pronto: si scambiano");
  int place[4], seen = 0;
  for (int i = 0; i < 4; ++i) { place[i] = duel_place(g, i); seen |= 1 << place[i]; }
  EXPECT(seen == 15 && (place[0] < 2) == (g.duel.team[0] == 0), "ognuno al suo posto: i rossi a sinistra");
  tap(3, PAD_B);                  // leaves: its place to the computer
  tap(2, PAD_B);
  tap(2, PAD_B);
  const uint8_t t0 = g.duel.team[0], t1 = g.duel.team[1];
  tap(0, PAD_A);
  tap(1, PAD_A);
  step(70);
  EXPECT(g.screen == SC_PLAY && g.duel.on && cpus() == 2 && g.duel.team[0] == t0 && g.duel.team[1] == t1 && g.L.world == WORLD_URANO, "si parte, con due computer e le squadre scelte");
  // The pause: back to the arenas; nothing of the computers stays.
  step(200);
  start(0);
  EXPECT(g.paused, "la pausa");
  for (int k = 0; k < PS_MENU; ++k) tap(0, PAD_DOWN);
  tap(0, PAD_A);
  EXPECT(g.screen == SC_ARENA && !g.duel.on && cpus() == 0 && !g.pl[2].active && !g.pl[3].active && g.pl[0].active, "TORNA AL MENU: alla scelta dell'arena, senza computer");
  tap(0, PAD_B);
  EXPECT(g.screen == SC_MODE && !g.duel.menu && g.menu_sel == 1, "B: COME SI GIOCA?");
  tap(0, PAD_LEFT);
  tap(0, PAD_A);
  EXPECT(g.screen == SC_MAPS && g.map_sel < maps_count() && maps_world(g.map_sel) == g.planet_sel, "INSIEME: le mappe della campagna");
}

TEST_CASE("10) durante la partita: chi lascia passa il suo eroe al computer, chi arriva prende quello del suo posto; senza giocatori si torna al titolo") {
  NEED(match(WORLD_LUNA, "01"));
  const int was = g.pl[2].ch;
  tap(2, PAD_A);
  EXPECT(!g.duel.cpu[2] && g.pl[2].active && g.pl[2].ch == was && g.pl[2].alive, "A dal terzo posto: il suo eroe non e' piu' del computer");
  start(1);
  for (int k = 0; k < PS_LEAVE; ++k) tap(1, PAD_DOWN);
  tap(1, PAD_A);
  EXPECT(g.screen == SC_PLAY && !g.paused && g.duel.cpu[1] && g.pl[1].active, "LASCIA LA PARTITA: lo prende il computer");
  start(2);
  for (int k = 0; k < PS_LEAVE; ++k) tap(2, PAD_DOWN);
  tap(2, PAD_A);
  EXPECT(g.screen == SC_PLAY && g.duel.cpu[2], "anche il terzo");
  start(0);
  for (int k = 0; k < PS_LEAVE; ++k) tap(0, PAD_DOWN);
  tap(0, PAD_A);
  EXPECT(g.screen == SC_TITLE && !g.duel.on && !g.duel.menu && cpus() == 0, "l'ultimo: si torna al titolo");
}

TEST_CASE("11) quattro computer: partite intere in tutte le arene, sempre uguali con gli stessi numeri, e nessuna delle due basi e' favorita") {
  open_all();
  int red = 0, all = 0;
  for (int w = 0; w < NWORLDS; ++w) {
    int s[2] = { 0, 0 }, longest = 0;
    uint64_t h[2] = { 0, 0 };
    for (int q = 0; q < 4; ++q) {                      // (the first twice)
      game_init(g);
      g.rng = 1000003u * (unsigned)(q > 0 ? q : 1) + 7919u * (unsigned)w;
      memset(g_pads, 0, sizeof(g_pads));
      const char c[2] = { (char)('0' + (w + (q > 0 ? q : 1)) % NHEROES_START), 0 };
      game_quick_start(g, duel_map(w), 1, c);
      g.duel.cpu[0] = true;
      int f = 0;
      for (; f < 60000 && g.screen == SC_PLAY; ++f) step();
      if (q < 2) h[q] = game_state_hash(g);
      if (q == 0) continue;
      s[0] += g.duel.score[0];
      s[1] += g.duel.score[1];
      red += g.duel.winner == 0;
      all++;
      longest = f > longest ? f : longest;
    }
    snprintf(buf, sizeof(buf), "%s: in tre partite %d a %d, la piu' lunga %.1f minuti", g.L.name, s[0], s[1], longest / 3600.0);
    EXPECT(g.screen == SC_DUEL && s[0] >= 6 && s[1] >= 6 && s[0] + s[1] <= 120 && h[0] == h[1], buf);
  }
  snprintf(buf, sizeof(buf), "vincono i rossi %d volte su %d", red, all);
  EXPECT(red >= 6 && red <= all - 6, buf);
}

TEST_CASE("12) di una partita di Contro non resta niente: esperienza, stelle, mappe aperte, livelli in campagna") {
  open_game(save_dir("niente"));
  const SaveData before = *save_data();
  NEED(match(WORLD_GIOVE, "0"));
  for (int i = 0; i < MAX_PLAYERS; ++i) EXPECT(g.hero_lv[g.pl[i].ch] == 1 && g.pl[i].cards == 0, "tutti al livello 1, senza carte");
  g.duel.cpu[0] = true;
  for (int f = 0; f < 60000 && g.screen == SC_PLAY; ++f) step();
  step(40);
  tap(0, PAD_B);
  EXPECT(g.screen == SC_ARENA, "B: un'altra arena");
  tap(0, PAD_B);
  const SaveData& now = *save_data();
  EXPECT(!memcmp(before.xp, now.xp, sizeof(now.xp)) && !memcmp(before.maps_open, now.maps_open, sizeof(now.maps_open)) && !memcmp(before.giro, now.giro, sizeof(now.giro)), "l'esperienza e i pianeti come prima");
  int stars = 0;
  for (int i = 0; i < maps_total(); ++i) stars += save_stars(maps_id(i)) != 0;
  EXPECT(stars == 0, "nessuna stella");
}

TEST_CASE("13) l'arena intera nell'immagine a ogni inclinazione, gli eroi negli angoli visibili sotto il tabellone; i testi in ogni lingua") {
  int out = 0;
  for (int w = 0; w < NWORLDS; ++w)
    for (int pitch = -2; pitch <= 2; pitch += 2) {
      NEED(match(w, "0123", false));
      view_set_gfx(v, 0, pitch, false);
      stand(0, 1, 1);
      stand(1, g.L.W - 2, 1);
      stand(2, 1, g.L.H - 2);
      stand(3, g.L.W - 2, g.L.H - 2);
      static Hud hud;
      FrameDesc fd{};
      view_camera(v, g, CAM_CUT_PLAY);
      view_build_frame(v, g, &fd, 640, 480, &hud);
      for (int i = 0; i < 4; ++i) {
        int fx = -1, fy = -1, hx = -1, hy = -1;
        const Vec3 p = g.pl[i].pos;
        const bool ok = to_screen(fd.cam, v3(p.x, 0, p.z), &fx, &fy) && to_screen(fd.cam, v3(p.x, 1.5f, p.z), &hx, &hy) && fx > 14 && fx < 306 && fy < 232 && hy > 30;
        if (!ok && !out++) printf("  (%s, inclinazione %d, eroe %d: piedi %d,%d testa %d,%d)\n", g.L.name, pitch, i + 1, fx, fy, hx, hy);
      }
    }
  view_set_gfx(v, 0, 0, false);
  snprintf(buf, sizeof(buf), "%d eroi fuori dall'immagine o sotto il tabellone", out);
  EXPECT(out == 0, buf);
  char why[400];
  int bad = 0;
  for (int l = 0; l < NLANGS; ++l) {
    lang_set(l);
    bool ok = duel_layout_ok(why, sizeof(why));
    ok = ok && contro_layout_ok(why, sizeof(why));
    game_init(g);
    g.duel.menu = true;
    load_map_preview(g, duel_map(0));
    for (int k = 0; k + 4 <= NCHARS + 3 && ok; k += 4) {
      for (int i = 0; i < 4; ++i) {
        g.joined[i] = true;
        g.hero_cur[i] = (k + i) % NCHARS;
      }
      ok = chars_layout_ok(g, why, sizeof(why));
    }
    if (!ok) printf("  (lingua %d: %s)\n", l, why);
    bad += !ok;
  }
  lang_set(LANG_IT);
  EXPECT(bad == 0, "niente di tagliato in nessuna delle sette lingue");
}

int main(int argc, char** argv) {
  if (!mkdtemp(g_base)) return 2;
  plat_log_open("/dev/null");
  swr_init(64, 48);
  return run_tests(argc, argv);
}

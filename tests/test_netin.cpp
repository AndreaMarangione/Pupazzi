// Tests of the commands that reach the host of a LAN game (0.5.4, review): wrong or absurd command
// numbers (a message crafted on purpose, or corrupted) must not block the game or make it use old
// commands; the right ones are used in order, even with gaps, duplicates and after a long stop.
// Since 0.6 also the START message: it carries the experience of the host's heroes, and the console
// that joins plays with the same levels.
// Tests the part of src/net/net.cpp that reads them, without a network.
//   make build/native/test_netin && ./build/native/test_netin
#include "net/net.cpp"
#include <signal.h>
#include "test.h"

// From game/sim/game_int.h (not included here: this test sees the game as net.cpp does).
int hero_level(const Game& g, int ch);

static void on_alarm(int) {
  printf("  ERRORE bloccato: host_take non finisce\n");
  fflush(stdout);
  _exit(3);
}

// An INPUT message from player 2 with the commands first..first+n-1 (buttons = command number).
static void input(uint32_t first, int n) {
  Wr w;
  w.head(T_INPUT);
  w.u32(S.session);
  w.u32(0xABCDu);
  w.u32(0);
  w.u32(1234);
  w.u16(0);
  w.u32(first);
  w.u8((uint32_t)n);
  for (int k = 0; k < n; ++k) {
    NetPad p = neutral();
    p.btn = (uint16_t)(first + (uint32_t)k);
    w.pad(p);
  }
  sockaddr_in from;
  memset(&from, 0, sizeof(from));
  from.sin_family = AF_INET;
  handle(w.b, w.n, from);
}

static Peer& fresh_peer(void) {
  memset(&S, 0, sizeof(S));
  S.fd = -1;
  g_inited = true;
  S.role = R_HOST_PLAY;
  S.session = 0x1111u;
  Peer& p = S.peer[1];
  p.used = true;
  p.id = 0xABCDu;
  p.player = 1;
  p.acked = true;
  return p;
}

static char buf[200];

TEST_CASE("1) numeri assurdi scartati, gli altri in ordine") {
  Peer& p = fresh_peer();
  input(0xFFFFFFFFu, 1);
  EXPECT(!p.any, "primo comando con un numero assurdo (2^32-1): scartato");
  // One per frame, as they usually arrive (with two or more waiting, two are used together).
  input(0, 1);
  const NetPad a = host_take(p);
  input(0, 2);
  const NetPad b = host_take(p);
  input(0, 3);
  snprintf(buf, sizeof(buf), "poi i comandi 0, 1 in ordine, ripetuti nei messaggi dopo (presi %u e %u)", a.btn, b.btn);
  EXPECT(p.any && a.btn == 0 && b.btn == 1, buf);
  input(0xFFFFFFF0u, 4);
  input(1u << 30, 2);
  input(0, 2);
  const uint32_t top = p.top;
  const NetPad c = host_take(p);
  snprintf(buf, sizeof(buf), "numeri indietro (anche dopo il giro), troppo avanti e doppioni: scartati (preso %u, il piu' alto %u)", c.btn, top);
  EXPECT(c.btn == 2 && top == 2, buf);
  for (int f = 0; f < 20; ++f) host_take(p);
  EXPECT(true, "ripete l'ultimo senza bloccarsi quando non arriva nulla");
}

TEST_CASE("2) dopo un lungo stop i comandi arrivano molto avanti") {
  // The host had stopped: the commands arrive far ahead (but possible).
  Peer& p = fresh_peer();
  input(0, 2);
  host_take(p);
  host_take(p);
  input(200, 3);
  uint32_t got = 0;
  for (int f = 0; f < 10; ++f) {
    const NetPad x = host_take(p);
    if (x.btn > got) got = x.btn;
  }
  snprintf(buf, sizeof(buf), "molto avanti (da 2 a 200): si va li' e si usano (ultimo usato %u, saltati %u)", got, p.skips);
  EXPECT(got == 202 && p.next == 203u, buf);
}

TEST_CASE("3) numeri vicini al giro dei 32 bit") {
  // Numbers close to the 32-bit wraparound (after years of play): it goes on in order.
  Peer& p = fresh_peer();
  input(0, 1);
  host_take(p);
  p.next = p.top = 0xFFFFFFFEu;
  uint16_t seq[4];
  for (int k = 0; k < 4; ++k) {
    input(0xFFFFFFFEu + (uint32_t)k, 1);
    seq[k] = host_take(p).btn;
  }
  snprintf(buf, sizeof(buf), "attraverso il giro dei numeri: %04x %04x %04x %04x", seq[0], seq[1], seq[2], seq[3]);
  EXPECT(seq[0] == 0xFFFE && seq[1] == 0xFFFF && seq[2] == 0x0000 && seq[3] == 0x0001, buf);
}

TEST_CASE("4) (0.6) START porta l'esperienza degli eroi: chi si unisce gioca con gli stessi livelli") {
  Game* game = game_create();
  game_init(*game);
  save_open(NULL);
  // The console that creates the game: its progress goes into START, as host_start prepares it.
  Peer& p = fresh_peer();
  g_game = game;
  // Astro level 3, Mochi 1, Marzio 10, Zolfo 1, (0.10) Lesto 4, (0.11) Nembo 6
  static const uint32_t XP[SAVE_HEROES] = { 520, 199, 5400, 0, 1000, 2100, 600, 5400, 1000 };
  static const int LV[SAVE_HEROES] = { 3, 1, 10, 1, 4, 6, 3, 10, 4 };
  S.start.seed = 0x1234567u;
  S.start.consoles = 3;
  S.start.map_sel = 0;
  for (int k = 0; k < SAVE_WORLDS; ++k) {
    S.st_open[k] = k == 0 ? 2 : 0;
    S.st_giro[k] = k == 0 ? 2 : 1;
  }
  S.st_nm = maps_count();
  for (int h = 0; h < SAVE_HEROES; ++h) S.st_xp[h] = XP[h];
  snprintf(S.summary.name, sizeof(S.summary.name), "CASA");
  Wr w;
  start_write(w, p);
  EXPECT(!w.bad && w.n > 60 && w.n < PKT, "il messaggio START con i progressi e l'esperienza dei nove eroi sta in un pacchetto");
  // The console that joins has other experience in its own game: what counts is the host's.
  sockaddr_in from;
  memset(&from, 0, sizeof(from));
  from.sin_family = AF_INET;
  auto joined = [&](void) {
    save_open(NULL);
    save_data()->xp[CH_ZOLFO] = 2000;
    save_data()->xp[CH_ASTRO] = 0;
    S.role = R_JOINED;
    S.my_id = 0xABCDu;
    S.join_save = -1;
    S.host = from;
  };
  joined();
  // Cut in the middle of the experience: a broken message, the game does not start with half of it.
  handle(w.b, w.n - 6, from);
  EXPECT(S.role == R_JOINED && save_data()->xp[CH_ZOLFO] == 2000, "START tagliato a meta' dell'esperienza: ignorato (chi crea lo rimanda)");
  handle(w.b, w.n, from);
  const SaveData* sd = save_data();
  bool ok = S.role == R_CLIENT_PLAY && sd->giro[0] == 2 && sd->maps_open[0] == 2;
  for (int h = 0; h < SAVE_HEROES; ++h) ok &= sd->xp[h] == XP[h] && hero_level(*game, h) == LV[h];
  snprintf(buf, sizeof(buf), "arrivato START: livelli di chi ha creato la partita (Astro %d, Mochi %d, Marzio %d, Zolfo %d), non i propri",
           hero_level(*game, CH_ASTRO), hero_level(*game, CH_MOCHI), hero_level(*game, CH_MARZIO), hero_level(*game, CH_ZOLFO));
  EXPECT(ok && game_net_local(*game) == 1, buf);
  // A map started now reads those levels (the same on every console).
  game_quick_start(*game, 0, 2, "02");
  EXPECT(hero_level(*game, CH_ASTRO) == 3 && hero_level(*game, CH_MARZIO) == 10 && hero_level(*game, CH_MOCHI) == 1,
         "la mappa comincia con quei livelli");
  // The hash of the two consoles' games is the same only with the same levels: with its own
  // experience this console would be playing another game.
  const uint64_t h_host = game_state_hash(*game);
  save_data()->xp[CH_ASTRO] = 0;
  game_quick_start(*game, 0, 2, "02");
  EXPECT(game_state_hash(*game) != h_host, "con un'altra esperienza sarebbe un'altra partita (impronta diversa)");
  // A START of before 0.6 (no experience at the end): everyone at level 1.
  game_net_end(*game, NE_CLOSED, false);
  joined();
  handle(w.b, w.n - 1 - 4 * SAVE_HEROES, from);
  ok = S.role == R_CLIENT_PLAY;
  for (int h = 0; h < SAVE_HEROES; ++h) ok &= save_data()->xp[h] == 0 && hero_level(*game, h) == 1;
  EXPECT(ok, "START senza esperienza (com'era prima): tutti al livello 1");
  // Absurd values are brought back into range.
  game_net_end(*game, NE_CLOSED, false);
  for (int h = 0; h < SAVE_HEROES; ++h) S.st_xp[h] = 0xFFFFFFFFu;
  S.role = R_HOST_PLAY;
  start_write(w, p);
  joined();
  handle(w.b, w.n, from);
  EXPECT(S.role == R_CLIENT_PLAY && save_data()->xp[CH_ASTRO] == SAVE_XP_MAX && hero_level(*game, CH_ZOLFO) == 10, "esperienza assurda nel messaggio: al massimo 999999");
  game_net_end(*game, NE_CLOSED, false);
  S.role = R_OFF;
  g_game = NULL;
  game_destroy(game);
}

int main(int argc, char** argv) {
  plat_log_open("/dev/null");
  signal(SIGALRM, on_alarm);
  alarm(10);
  const int failed = run_tests(argc, argv);
  return failed;
}

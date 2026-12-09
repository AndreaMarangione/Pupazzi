// Save tests: since 0.5.3 the settings in pupazzi.sav and the games in partita1..4.sav. Missing
// files, round trip, damaged files (truncated, binary, with invalid lines), unknown keys kept,
// read-only or missing directory, many writes in a row, rounds and unlocked maps of every planet,
// the 0.4 and 0.5.2 saves (which become game 1), the games: new, load, copy, delete; files that
// cannot be read in full (SD card error, too big) that are set aside, the 0.5.2 game 1 that cannot
// be written.
// Uses only save.cpp and plat.cpp, in a temporary directory.
//   make build/native/test_save && ./build/native/test_save
#include "game/save.h"
#include "platform/plat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "test.h"

static const int CH_LESTO_SAVE = 4;   // (0.10) Lesto's place among the heroes of the save (save.h: HERO_ID)
static const int CH_NEMBO_SAVE = 5;   // (0.11) Nembo's

static int g_logs = 0;
static char g_lastlog[512];
static char g_base[64] = "/tmp/pupazzi_test_save_XXXXXX";

static void sink(const char* line) {
  g_logs++;
  snprintf(g_lastlog, sizeof(g_lastlog), "%s", line);
}

// Test directory name inside the temporary one (created if create).
static const char* dir_of(const char* name, bool create) {
  static char path[8][200];
  static int k = 0;
  char* p = path[k++ & 7];
  snprintf(p, 200, "%s/%s", g_base, name);
  if (create) mkdir(p, 0755);
  return p;
}

static const char* file_in(const char* dir, const char* name) {
  static char path[4][300];
  static int k = 0;
  char* p = path[k++ & 3];
  snprintf(p, 300, "%s/%s", dir, name);
  return p;
}

static void put_file(const char* path, const void* data, size_t n) {
  FILE* f = fopen(path, "wb");
  if (!f) { printf("  (non riesco a scrivere %s)\n", path); return; }
  fwrite(data, 1, n, f);
  fclose(f);
}
static void put_text(const char* path, const char* s) { put_file(path, s, strlen(s)); }

static int get_file(const char* path, char* buf, int cap) {
  FILE* f = fopen(path, "rb");
  if (!f) return -1;
  const int n = (int)fread(buf, 1, (size_t)cap - 1, f);
  fclose(f);
  buf[n < 0 ? 0 : n] = 0;
  return n;
}

static bool exists(const char* path) {
  struct stat st;
  return stat(path, &st) == 0;
}

// Where the link path points ("" if it is not a link).
static const char* link_of(const char* path) {
  static char buf[256];
  const ssize_t n = readlink(path, buf, sizeof(buf) - 1);
  buf[n > 0 ? n : 0] = 0;
  return buf;
}

static int count_of(const char* hay, const char* needle) {
  int n = 0;
  for (const char* p = strstr(hay, needle); p; p = strstr(p + 1, needle)) n++;
  return n;
}

// Planets: Earth with the first map unlocked, the others locked; all at round 1.
static bool worlds_default(const SaveData* d) {
  bool ok = d->maps_open[0] == 1;
  for (int w = 0; w < SAVE_WORLDS; ++w) ok &= d->giro[w] == 1 && (w == 0 || d->maps_open[w] == 0);
  return ok;
}

static bool settings_default(const SaveData* d) {
  bool ok = d->antialias && d->music_vol == 6 && d->sfx_vol == 8 && d->lang == 0;
  ok &= d->cam_dist == 0 && d->cam_pitch == 0 && d->res == 640 && d->detail == 1 && d->margin == 0;
  for (int i = 0; i < SAVE_PLAYERS; ++i) ok &= d->aim[i] == 1;
  return ok;
}

static bool no_xp(const SaveData* d) {
  bool ok = true;
  for (int h = 0; h < SAVE_HEROES; ++h) ok &= d->xp[h] == 0;
  return ok;
}
static bool game_default(const SaveData* d) { return worlds_default(d) && !d->name[0] && d->nmaps == 0 && d->seconds == 0 && no_xp(d); }
static bool is_default(const SaveData* d) { return settings_default(d) && game_default(d); }

static const char* const FULL_SET =
    "# Pupazzi: impostazioni di questa console. Le partite sono in partita1.sav ... partita4.sav\n"
    "# (si duplicano e si eliminano dal gioco: prima schermata, Gestisci salvataggi).\n"
    "versione=2\n"
    "mira.1=0\n"
    "mira.2=2\n"
    "mira.3=3\n"
    "mira.4=1\n"
    "antialias=0\n"
    "volume_musica=0\n"
    "volume_effetti=10\n"
    "lingua=ja\n"
    "telecamera_distanza=-1\n"
    "telecamera_inclinazione=2\n"
    "risoluzione=1280\n"
    "dettagli=0\n"
    "margine_tv=3\n"
    "salvataggi=1\n";

static const char* const FULL_GAME =
    "# Pupazzi: una partita. Cancella il file (o eliminala dal gioco) per liberare il posto.\n"
    "# giro.PIANETA: giro del pianeta; mappe.PIANETA: sue mappe aperte, in ordine; tempo: secondi di gioco\n"
    "# stelle.MAPPA: stelle del giro in corso, somma di 1 (finita), 2 (esploratore salvato), 4 (senza ricominciare la mappa)\n"
    "versione=2\n"
    "nome=SQUADRA 1\n"
    "mappe.terra=3\n"
    "giro.terra=2\n"
    "mappe.luna=1\n"
    "giro.luna=1\n"
    "stelle.terra1=3\n"
    "stelle.terra_boss=4\n"
    "tempo=3725\n";

static bool settings_full(const SaveData* d) {
  return d->aim[0] == 0 && d->aim[1] == 2 && d->aim[2] == 3 && d->aim[3] == 1 && !d->antialias && d->music_vol == 0 &&
         d->sfx_vol == 10 && d->lang == 5 && d->cam_dist == -1 && d->cam_pitch == 2 && d->res == 1280 && d->detail == 0 && d->margin == 3;
}

static bool game_full(const SaveData* d) {
  bool ok = d->maps_open[0] == 3 && d->giro[0] == 2 && d->maps_open[1] == 1 && d->giro[1] == 1;
  for (int w = 2; w < SAVE_WORLDS; ++w) ok &= d->maps_open[w] == 0 && d->giro[w] == 1;
  return ok && !strcmp(d->name, "SQUADRA 1") && d->seconds == 3725 && save_stars_in(d, "terra1") == 3 && save_stars_in(d, "terra_boss") == 4;
}

// The game 1 file with these bytes, then it is loaded starting from scratch: a game already active
// before would be written over the file just put there (as in the game, where nobody changes the
// files while it runs).
static bool load_bytes(const char* dir, const void* data, size_t n) {
  put_file(file_in(dir, "partita1.sav"), data, n);
  save_open(dir);
  return save_slot_load(0);
}
static bool load_text(const char* dir, const char* s) { return load_bytes(dir, s, strlen(s)); }

static char buf[64 * 1024];
static const char* A;   // the folder of the first test cases (set in 1)

TEST_CASE("0) prima di save_open") {
  EXPECT(!strcmp(save_path(), "") && !save_write(), "nessun percorso, save_write non fa nulla");
  EXPECT(is_default(save_data()) && save_stars("terra1") == 0 && save_slot() == -1, "valori predefiniti, nessuna partita");
  EXPECT(!save_slot_new(0) && !save_slot_load(0) && !strcmp(save_slot_path(0), ""), "senza cartella niente partite");
}

TEST_CASE("1) file che mancano") {
  A = dir_of("a", true);
  const int st = save_open(A);
  EXPECT(st == SAVE_NUOVO && !strcmp(save_status(), "nuovo"), "esito: nuovo");
  EXPECT(is_default(save_data()) && save_stars("terra1") == 0,
         "valori predefiniti (Terra con 1 mappa aperta, giro 1 ovunque, mira 1, antialias, volumi 6 e 8, italiano)");
  EXPECT(!strcmp(save_path(), file_in(A, "pupazzi.sav")) && !exists(save_path()), "percorso giusto; aprire non crea il file");
  EXPECT(!strcmp(save_slot_path(0), file_in(A, "partita1.sav")) && !strcmp(save_slot_path(3), file_in(A, "partita4.sav")) &&
             !strcmp(save_slot_path(4), "") && !strcmp(save_slot_path(-1), ""),
         "percorsi delle partite");
  SaveData d;
  bool none = save_slot() == -1 && !save_slot_load(0);
  for (int i = 0; i < SAVE_SLOTS; ++i) none &= save_slot_peek(i, &d) == SAVE_NUOVO && game_default(&d);
  EXPECT(none && save_slot_peek(9, &d) == SAVE_NUOVO, "nessuna partita: posti liberi, caricare non riesce");
}

TEST_CASE("2) andata e ritorno") {
  EXPECT(save_slot_new(0) && save_slot() == 0 && exists(save_slot_path(0)), "partita nuova al posto 1, subito scritta");
  SaveData* d = save_data();
  d->maps_open[0] = 3;
  d->giro[0] = 2;
  d->maps_open[1] = 1;          // Moon reached: it is written too
  snprintf(d->name, sizeof(d->name), "Squadra 1");   // the game writes it as is: upper case in the file
  d->seconds = 3725;
  d->aim[0] = 0; d->aim[1] = 2; d->aim[2] = 3; d->aim[3] = 1;
  d->antialias = false;
  d->music_vol = 0;
  d->sfx_vol = 10;
  d->lang = 5;
  d->cam_dist = -1;
  d->cam_pitch = 2;
  d->res = 1280;
  d->detail = 0;
  d->margin = 3;
  save_add_stars("terra1", SAVE_STAR_DONE);
  save_add_stars("terra1", SAVE_STAR_EXPLORER);
  save_add_stars("terra_boss", SAVE_STAR_NO_WIPE);
  save_add_stars("terra1", SAVE_STAR_DONE);
  EXPECT(save_stars("terra1") == 3 && save_stars("terra_boss") == 4 && save_stars("terra2") == 0, "le stelle si sommano (OR)");
  const int logs = g_logs;
  EXPECT(save_write() && g_logs == logs, "scritto, niente nel registro");
  get_file(save_path(), buf, sizeof(buf));
  EXPECT(!strcmp(buf, FULL_SET), "impostazioni come previsto");
  if (strcmp(buf, FULL_SET)) printf("--- scritto:\n%s---\n", buf);
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(!strcmp(buf, FULL_GAME), "partita come previsto");
  if (strcmp(buf, FULL_GAME)) printf("--- scritto:\n%s---\n", buf);
  EXPECT(!exists(file_in(A, "pupazzi.sav.tmp")) && !exists(file_in(A, "partita1.sav.tmp")), "nessun file .tmp rimasto");
  const int st = save_open(A);
  EXPECT(st == SAVE_LETTO && !strcmp(save_status(), "letto") && settings_full(save_data()) && game_default(save_data()) && save_slot() == -1,
         "riletto: impostazioni uguali, nessuna partita attiva");
  SaveData peek;
  EXPECT(save_slot_peek(0, &peek) == SAVE_LETTO && game_full(&peek) && settings_default(&peek), "la partita 1 si legge a parte");
  EXPECT(save_slot_load(0) && save_slot() == 0 && game_full(save_data()) && settings_full(save_data()) &&
             !strcmp(save_slot_status(), "letto"),
         "caricata: tutto come prima");
}

TEST_CASE("3) se nulla cambia i file non si riscrivono") {
  struct stat s0, s1, s2, g0, g1, g2;
  stat(save_path(), &s0);
  stat(save_slot_path(0), &g0);
  const bool w1 = save_write();
  stat(save_path(), &s1);
  stat(save_slot_path(0), &g1);
  save_data()->music_vol = 4;
  const bool w2 = save_write();
  stat(save_path(), &s2);
  stat(save_slot_path(0), &g2);
  EXPECT(w1 && s0.st_ino == s1.st_ino && g0.st_ino == g1.st_ino, "dopo la lettura: nessuna scrittura");
  EXPECT(w2 && s2.st_ino != s1.st_ino && g2.st_ino == g1.st_ino, "cambiata un'impostazione: solo pupazzi.sav");
  save_data()->seconds++;
  save_write();
  struct stat g3;
  stat(save_slot_path(0), &g3);
  EXPECT(g3.st_ino != g2.st_ino && save_open(A) == SAVE_LETTO && save_data()->music_vol == 4 && save_slot_load(0) &&
             save_data()->seconds == 3726,
         "cambiata la partita: il suo file");
}

TEST_CASE("4) valori fuori dai limiti e righe non valide") {
  const char* B = dir_of("b", true);
  char text[2048];
  char longline[700];
  memset(longline, 'a', 600);
  memcpy(longline + 600, "=1\n", 4);
  snprintf(text, sizeof(text), "mira.1=9\nmira.2=-3\nvolume_musica=99999999999999999999\nvolume_effetti=abc\nantialias=7\nlingua=fr\n"
                               "ciao\n=5\nmira.3=\n%slingua=pt\n  mira.4 =2  \r\n",
           longline);
  put_text(file_in(B, "pupazzi.sav"), text);
  const int st = save_open(B);
  const SaveData* d = save_data();
  EXPECT(st == SAVE_LETTO && strstr(save_status(), "righe non valide ignorate: 6"), save_status());
  EXPECT(d->aim[0] == 3 && d->aim[1] == 0 && d->music_vol == 10 && d->sfx_vol == 8 && d->antialias && d->lang == 3 && d->aim[3] == 2 &&
             d->aim[2] == 1,
         "riportati nei limiti; volume_effetti=abc e lingua=fr ignorati; spazi attorno e \\r finale");
  snprintf(text, sizeof(text), "mappe.terra=0\nciao\nstelle.prateria2=12\nstelle.prateria2=1\n  storia_pianeti = 1  \r\ntempo=-5\ngiro.luna=x\n");
  EXPECT(load_text(B, text) && strstr(save_slot_status(), "righe non valide ignorate: 2"), save_slot_status());
  EXPECT(d->maps_open[0] == 1 && save_stars("prateria2") == 7 && d->seconds == 0, "partita: mappe.terra=0 -> 1, stelle 12 -> 7, tempo negativo -> 0");
}

TEST_CASE("5) file troncato in ogni punto") {
  const char* C = dir_of("c", true);
  const int len = (int)strlen(FULL_GAME);
  const int ver = (int)(strstr(FULL_GAME, "versione=2\n") - FULL_GAME), unl = (int)(strstr(FULL_GAME, "mappe.terra=3\n") - FULL_GAME);
  bool ok = true, kept = true;
  for (int cut = 0; cut <= len; ++cut) {
    const bool loaded = load_bytes(C, FULL_GAME, (size_t)cut);
    const SaveData* d = save_data();
    if (cut == 0) { ok &= loaded && strstr(save_slot_status(), "vuoto") != 0 && game_default(d); continue; }
    if (cut < ver + 10) { ok &= loaded && (strstr(save_slot_status(), "letto") || game_default(d)); continue; }
    ok &= loaded && !strncmp(save_slot_status(), "letto", 5);
    // Every value is the one written, the default one or (number cut short) a prefix of it.
    ok &= save_stars("terra_boss") == 0 || save_stars("terra_boss") == 4;
    ok &= d->giro[0] == 1 || d->giro[0] == 2;
    ok &= d->seconds == 0 || d->seconds == 3 || d->seconds == 37 || d->seconds == 372 || d->seconds == 3725;
    kept &= d->maps_open[0] == (cut >= unl + 13 ? 3 : 1);
  }
  EXPECT(ok, "mai valori strani; vuoto = illeggibile (si riparte dall'inizio)");
  EXPECT(kept, "le righe intere prima del taglio restano");
  EXPECT(load_bytes(C, FULL_GAME, (size_t)len - 1) && game_full(save_data()) && !strcmp(save_slot_status(), "letto"),
         "ultima riga senza a capo: valida");
}

TEST_CASE("6) file binario o rovinato") {
  const char* D = dir_of("d", true);
  static unsigned char junk[8192];
  uint32_t x = 2463534242u;
  for (unsigned i = 0; i < sizeof(junk); ++i) {
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    junk[i] = (unsigned char)(x >> 24);
  }
  put_file(file_in(D, "pupazzi.sav"), junk, sizeof(junk));
  put_file(file_in(D, "partita1.sav"), junk, sizeof(junk));
  int st = save_open(D);
  EXPECT(st == SAVE_ILLEGGIBILE && strstr(save_status(), "non e' un file di testo") && is_default(save_data()), save_status());
  SaveData peek;
  EXPECT(save_slot_peek(0, &peek) == SAVE_ILLEGGIBILE, "la partita rovinata si vede come illeggibile");
  EXPECT(save_slot_load(0) && strstr(save_slot_status(), "non e' un file di testo") && game_default(save_data()), save_slot_status());
  save_data()->maps_open[0] = 2;
  save_data()->music_vol = 5;
  EXPECT(save_write(), "si scrive lo stesso");
  char back[sizeof(junk) + 16];
  int nb = get_file(file_in(D, "pupazzi.sav.illeggibile"), back, sizeof(back));
  bool same = nb == (int)sizeof(junk) && !memcmp(back, junk, sizeof(junk));
  nb = get_file(file_in(D, "partita1.sav.illeggibile"), back, sizeof(back));
  same &= nb == (int)sizeof(junk) && !memcmp(back, junk, sizeof(junk));
  EXPECT(same, "i file rovinati restano come .illeggibile");
  EXPECT(save_open(D) == SAVE_LETTO && save_data()->music_vol == 5 && save_slot_load(0) && save_data()->maps_open[0] == 2,
         "i file nuovi si rileggono");
  static char zeros[4096];
  EXPECT(load_bytes(D, zeros, sizeof(zeros)) && strstr(save_slot_status(), "illeggibile") && game_default(save_data()),
         "tutto zeri (spegnimento sulla FAT): illeggibile");
  // Good content followed by zeros: what is there is kept.
  char mixed[8192];
  const int lf = (int)strlen(FULL_GAME);
  memcpy(mixed, FULL_GAME, (size_t)lf);
  memset(mixed + lf, 0, 2000);
  EXPECT(load_bytes(D, mixed, (size_t)lf + 2000) && game_full(save_data()) && strstr(save_slot_status(), "caratteri non di testo"),
         save_slot_status());
  EXPECT(load_text(D, "solo testo\nsenza uguali\n") && strstr(save_slot_status(), "nessuna riga valida"), "solo righe senza '=': illeggibile");
  EXPECT(load_text(D, "# solo commenti\n\n   \n") && !strcmp(save_slot_status(), "letto") && game_default(save_data()),
         "solo commenti: letto, valori predefiniti");
  EXPECT(load_text(D, "\xEF\xBB\xBFmappe.terra=2\r\ntempo=7\r\n") && save_data()->maps_open[0] == 2 && save_data()->seconds == 7 &&
             !strcmp(save_slot_status(), "letto"),
         "BOM e a capo di Windows");
}

TEST_CASE("7) chiavi sconosciute conservate") {
  const char* E = dir_of("e", true);
  put_text(file_in(E, "pupazzi.sav"), "versione=7\nmonete=12\nmira.5=2\nnome.giocatore.1 = Andrea Rossi\nvuota=\n");
  put_text(file_in(E, "partita1.sav"),
           "versione=7\nmonete=12\nstelle.mappa_dal_nome_davvero_troppo_lungo=3\nstelle.prateria1=1\nvuota=\nstelle.a.b=2\nmira.1=3\n");
  const int st = save_open(E);
  EXPECT(st == SAVE_LETTO && strstr(save_status(), "versione piu' nuova"), save_status());
  EXPECT(save_slot_load(0) && strstr(save_slot_status(), "versione piu' nuova") && save_stars("prateria1") == 1 && save_data()->aim[0] == 1,
         "partita letta; mira.1 in una partita non conta");
  save_data()->sfx_vol = 2;
  save_data()->seconds = 1;
  EXPECT(save_write(), "scritto");
  get_file(save_path(), buf, sizeof(buf));
  static const char* const KEEP_SET[4] = { "\nmonete=12\n", "\nmira.5=2\n", "\nnome.giocatore.1=Andrea Rossi\n", "\nvuota=\n" };
  bool ok = true;
  for (const char* k : KEEP_SET) ok &= count_of(buf, k) == 1;
  ok &= strstr(buf, "\nmonete=12\n") < strstr(buf, "\nmira.5=2\n") && strstr(buf, "\nvolume_effetti=2\n") && strstr(buf, "\nversione=2\n");
  get_file(save_slot_path(0), buf, sizeof(buf));
  static const char* const KEEP_GAME[4] = { "\nmonete=12\n", "\nstelle.mappa_dal_nome_davvero_troppo_lungo=3\n", "\nvuota=\n",
                                            "\nstelle.a.b=2\n" };
  for (const char* k : KEEP_GAME) ok &= count_of(buf, k) == 1;
  ok &= strstr(buf, "\nvuota=\n") < strstr(buf, "\nstelle.a.b=2\n") && count_of(buf, "mira.1") == 0 && strstr(buf, "\ntempo=1\n");
  EXPECT(ok, "ogni chiave sconosciuta una volta, nello stesso ordine, dopo quelle note; le impostazioni non finiscono nella partita");
  save_open(E);
  save_slot_load(0);
  save_data()->sfx_vol = 3;
  save_data()->seconds = 2;
  save_write();
  get_file(save_path(), buf, sizeof(buf));
  ok = save_data()->music_vol == 6;
  for (const char* k : KEEP_SET) ok &= count_of(buf, k) == 1;
  get_file(save_slot_path(0), buf, sizeof(buf));
  for (const char* k : KEEP_GAME) ok &= count_of(buf, k) == 1;
  EXPECT(ok, "e restano anche alla seconda scrittura");
  // Too many: 64 are kept and the log says so.
  static char many[400 * 1024];
  int n = 0;
  for (int i = 0; n < (int)sizeof(many) - 64; ++i) n += snprintf(many + n, sizeof(many) - (size_t)n, "futura.chiave%d=%d\n", i, i);
  EXPECT(load_text(E, many) && strstr(save_slot_status(), "voci sconosciute di troppo") && strstr(save_slot_status(), "letto solo l'inizio"),
         save_slot_status());
  save_data()->seconds = 4;     // without changes it would not be rewritten
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nfutura.chiave") == 64 && strstr(buf, "\nfutura.chiave63=63\n"), "se ne tengono le prime 64");
}

TEST_CASE("8) cartella in sola lettura, che non c'e' o che non e' una cartella") {
  const char* F = dir_of("manca/ancora", false);
  EXPECT(save_open(F) == SAVE_NUOVO, "cartella (e madre) che non c'e': nuovo");
  int logs = g_logs;
  const bool w1 = save_write(), w2 = save_write();
  EXPECT(!w1 && !w2 && g_logs == logs + 1 && strstr(g_lastlog, "non riuscito"), g_lastlog);
  logs = g_logs;
  const bool n1 = save_slot_new(0);
  EXPECT(!n1 && save_slot() == 0 && g_logs == logs + 2 && strstr(g_lastlog, "partita1.sav.tmp"),
         "partita nuova che non si puo' scrivere: resta in memoria; nel registro la partita nuova e l'errore");
  const char* G = dir_of("nuova", false);
  save_open(G);
  EXPECT(save_write() && exists(file_in(G, "pupazzi.sav")), "manca solo l'ultima cartella: si crea");
  const char* plain = file_in(g_base, "un_file.txt");
  put_text(plain, "x\n");
  char sub[300];
  snprintf(sub, sizeof(sub), "%s/sotto", plain);
  const int st = save_open(sub);
  logs = g_logs;
  const bool w3 = save_write(), w4 = save_write();
  EXPECT(st == SAVE_ILLEGGIBILE && strstr(save_status(), "non e' una cartella") && !w3 && !w4 && g_logs == logs + 1, save_status());
  const char* H = dir_of("h", true);
  mkdir(file_in(H, "pupazzi.sav"), 0755);
  const int st2 = save_open(H);
  logs = g_logs;
  const bool w5 = save_write();
  EXPECT(st2 == SAVE_ILLEGGIBILE && strstr(save_status(), "c'e' una cartella") && !w5 && g_logs == logs + 1, save_status());
  if (geteuid() != 0) {
    const char* R = dir_of("r", true);
    put_text(file_in(R, "pupazzi.sav"), FULL_SET);
    chmod(R, 0555);
    const int st3 = save_open(R);
    save_data()->music_vol = 9;
    logs = g_logs;
    const bool w6 = save_write(), w7 = save_write();
    EXPECT(st3 == SAVE_LETTO && !w6 && !w7 && g_logs == logs + 1, g_lastlog);
    chmod(R, 0755);
    logs = g_logs;
    const bool w8 = save_write();
    EXPECT(w8 && g_logs == logs + 1 && strstr(g_lastlog, "di nuovo riuscito"), "tornata scrivibile: si salva e il registro lo dice");
  } else {
    printf("  (si gira come root: la prova con chmod 555 non avrebbe senso)\n");
  }
  if (exists("/proc/self")) {
    save_open("/proc");
    logs = g_logs;
    const bool w9 = save_write();
    EXPECT(!w9 && g_logs == logs + 1, "/proc (non si puo' scrivere nemmeno da root): false, una riga nel registro");
  }
  save_open(dir_of("barra/", false));
  EXPECT(!strcmp(save_path(), file_in(dir_of("barra", false), "pupazzi.sav")), "la / finale della cartella non raddoppia");
  save_open(NULL);
  EXPECT(!strcmp(save_path(), "") && !save_write() && !save_slot_new(0), "cartella NULL: niente file");
}

TEST_CASE("9) tante scritture di fila") {
  const char* M = dir_of("m", true);
  save_open(M);
  save_slot_new(2);
  const int logs = g_logs;
  bool ok = true;
  const int N = 300;
  struct timespec w0, w1;
  clock_gettime(CLOCK_MONOTONIC, &w0);
  for (int i = 0; i < N; ++i) {
    SaveData* d = save_data();
    d->music_vol = (uint8_t)(i % 11);
    d->maps_open[0] = (uint8_t)(1 + i % 20);
    d->giro[i % SAVE_WORLDS] = (uint8_t)(1 + i % 7);
    char id[16];
    snprintf(id, sizeof(id), "m%02d", i % 50);
    save_add_stars(id, (uint8_t)(1u << (i % 3)));
    ok &= save_write();
  }
  clock_gettime(CLOCK_MONOTONIC, &w1);
  const double ms = (double)(w1.tv_sec - w0.tv_sec) * 1000.0 + (double)(w1.tv_nsec - w0.tv_nsec) * 1e-6;
  EXPECT(ok && g_logs == logs && !exists(file_in(M, "pupazzi.sav.tmp")) && !exists(file_in(M, "partita3.sav.tmp")),
         "300 scritture riuscite, nessun file .tmp rimasto");
  printf("  (%.2f ms per scrittura su questa macchina)\n", ms / N);
  const int st = save_open(M);
  const SaveData* d = save_data();
  bool same = st == SAVE_LETTO && d->music_vol == (N - 1) % 11 && save_slot_load(2) && d->maps_open[0] == 1 + (N - 1) % 20 && d->nmaps == 50;
  for (int w = 0; w < SAVE_WORLDS; ++w) {
    int last = 1;                     // the last write of planet w
    for (int i = 0; i < N; ++i)
      if (i % SAVE_WORLDS == w) last = 1 + i % 7;
    same &= d->giro[w] == last;
  }
  for (int k = 0; k < 50; ++k) {
    char id[16];
    snprintf(id, sizeof(id), "m%02d", k);
    same &= save_stars(id) == 7;      // every map got 1, 2 and 4 in different iterations
  }
  EXPECT(same, "i file finali hanno gli ultimi valori");
}

TEST_CASE("10) nomi di mappa non validi e dati cambiati male dal gioco") {
  const char* P = dir_of("p", true);
  save_open(P);
  save_slot_new(1);
  const int logs = g_logs;
  save_add_stars(NULL, 1);
  save_add_stars("", 1);
  save_add_stars("con spazio", 1);
  save_add_stars("a=b", 1);
  save_add_stars("nome_di_mappa_lungo_24ch", 1);
  save_add_stars("nome_di_mappa_lungo_23c", 9);
  SaveData* d = save_data();
  EXPECT(d->nmaps == 1 && save_stars("nome_di_mappa_lungo_23c") == 1 && g_logs == logs + 5, "nomi non validi ignorati (e scritti nel registro)");
  d->aim[2] = 200;
  d->music_vol = 77;
  d->lang = 200;
  d->maps_open[0] = 0;
  d->maps_open[3] = 250;
  d->giro[1] = 0;
  d->giro[2] = 200;
  d->nmaps = 1000;
  d->seconds = 4000000000u;
  EXPECT(save_write() && d->aim[2] == 3 && d->music_vol == 10 && d->lang == 0 && d->maps_open[0] == 1 && d->maps_open[3] == 99 &&
             d->giro[1] == 1 && d->giro[2] == SAVE_GIRO_MAX && d->nmaps == SAVE_MAX_MAPS && d->seconds == 999999999u,
         "riportati nei limiti");
  EXPECT(save_open(P) == SAVE_LETTO && !strcmp(save_status(), "letto") && save_slot_load(1) && !strcmp(save_slot_status(), "letto"),
         "e i file si rileggono senza righe non valide");
  for (int i = 0; i < SAVE_MAX_MAPS + 5; ++i) {
    char id[16];
    snprintf(id, sizeof(id), "x%d", i);
    save_add_stars(id, 1);
  }
  EXPECT(save_data()->nmaps == SAVE_MAX_MAPS && save_stars("x62") == 1 && save_stars("x63") == 0,
         "oltre 64 mappe le altre non si salvano (detto una volta)");
}

TEST_CASE("11) il salvataggio della 0.4 (la prateria tutta finita) diventa la partita 1") {
  // Andrea's file after 0.4: 4 maps unlocked and 12 stars of the prairie. Earth is new: it starts
  // again from the first map, at round 1, with no stars; the old data stays in the files.
  const char* Q = dir_of("q", true);
  put_text(file_in(Q, "pupazzi.sav"),
           "# Pupazzi: salvataggio. Cancellalo per ricominciare da capo.\n"
           "# stelle.MAPPA: somma di 1 (finita), 2 (esploratore salvato), 4 (senza mai finire tutti a terra)\n"
           "versione=1\nmappe_sbloccate=4\nstoria_vista=1\nmira.1=1\nmira.2=1\nmira.3=1\nmira.4=1\nantialias=1\n"
           "volume_musica=1\nvolume_effetti=7\nstelle.prateria1=7\nstelle.prateria2=7\nstelle.prateria3=7\nstelle.prateria_boss=7\n");
  const int logs = g_logs;
  const int st = save_open(Q);
  const SaveData* d = save_data();
  EXPECT(st == SAVE_LETTO && !strcmp(save_status(), "letto") && d->music_vol == 1 && d->sfx_vol == 7 && save_slot() == -1,
         "letto senza errori; impostazioni tenute");
  EXPECT(exists(file_in(Q, "partita1.sav")) && g_logs == logs + 1 && strstr(g_lastlog, "partita 1"), "i progressi sono diventati la partita 1");
  EXPECT(save_slot_load(0) && worlds_default(d) && !d->name[0] && save_stars("terra1") == 0 && save_stars("prateria1") == 7,
         "partita 1: Terra con la sola prima mappa aperta, giro 1, senza nome; le stelle della prateria restano");
  save_data()->maps_open[0] = 2;
  save_add_stars("terra1", SAVE_STAR_DONE);
  EXPECT(save_write(), "scritto");
  get_file(save_slot_path(0), buf, sizeof(buf));
  bool ok = count_of(buf, "\nmappe_sbloccate=4\n") == 1 && count_of(buf, "\nstelle.prateria_boss=7\n") == 1;
  ok &= count_of(buf, "\nstoria_vista=1\n") == 1 && count_of(buf, "storia_pianeti") == 0 && count_of(buf, "nome=") == 0;
  ok &= count_of(buf, "\nmappe.terra=2\n") == 1 && count_of(buf, "\ngiro.terra=1\n") == 1 && count_of(buf, "\nstelle.terra1=1\n") == 1;
  ok &= count_of(buf, "mappe.luna") == 0 && count_of(buf, "mira.") == 0 && count_of(buf, "volume_") == 0;
  EXPECT(ok, "nella partita: mappe_sbloccate, storia_vista e la prateria accanto alle chiavi nuove; niente impostazioni");
  get_file(save_path(), buf, sizeof(buf));
  ok = count_of(buf, "\nmappe_sbloccate=4\n") == 1 && count_of(buf, "\nstelle.prateria1=7\n") == 1 && count_of(buf, "\nsalvataggi=1\n") == 1 &&
       count_of(buf, "\nversione=2\n") == 1;
  EXPECT(ok, "in pupazzi.sav i dati vecchi restano (per una versione di prima) e salvataggi=1");
  EXPECT(save_slot_delete(0) && !exists(file_in(Q, "partita1.sav")) && save_slot() == -1, "eliminata la partita 1");
  save_open(Q);
  EXPECT(!exists(file_in(Q, "partita1.sav")), "riaprendo non torna: i progressi vecchi si prendono una volta sola");
}

TEST_CASE("12) il salvataggio della 0.5.2 diventa la partita 1") {
  const char* U = dir_of("u", true);
  put_text(file_in(U, "pupazzi.sav"),
           "# Pupazzi: salvataggio. Cancellalo per ricominciare da capo.\nversione=1\nstoria_pianeti=1\nmira.1=0\nmira.2=1\nmira.3=1\n"
           "mira.4=1\nantialias=1\nvolume_musica=4\nvolume_effetti=7\nmappe.terra=4\ngiro.terra=2\nmappe.luna=1\ngiro.luna=1\n"
           "stelle.terra1=7\nstelle.terra2=3\nstelle.terra3=0\nstelle.terra_boss=0\n");
  save_open(U);
  const SaveData* d = save_data();
  EXPECT(d->aim[0] == 0 && d->music_vol == 4 && d->lang == 0 && save_slot() == -1, "impostazioni lette, italiano");
  SaveData peek;
  const bool p = save_slot_peek(0, &peek) == SAVE_LETTO;
  EXPECT(p && peek.maps_open[0] == 4 && peek.giro[0] == 2 && peek.maps_open[1] == 1 && save_stars_in(&peek, "terra1") == 7 &&
             save_stars_in(&peek, "terra2") == 3 && peek.seconds == 0,
         "la partita 1 ha tutti i progressi");
  EXPECT(save_slot_peek(1, &peek) == SAVE_NUOVO && save_slot_peek(3, &peek) == SAVE_NUOVO, "gli altri posti sono liberi");
}

TEST_CASE("13) partite: nuova, carica, copia, elimina") {
  const char* V = dir_of("v", true);
  save_open(V);
  EXPECT(save_slot_new(0) && save_slot() == 0, "nuova al posto 1");
  save_data()->maps_open[0] = 3;
  save_data()->seconds = 100;
  save_add_stars("terra1", 7);
  EXPECT(save_slot_new(2) && save_slot() == 2 && game_default(save_data()), "nuova al posto 3: si parte da zero");
  SaveData peek;
  EXPECT(save_slot_peek(0, &peek) == SAVE_LETTO && peek.maps_open[0] == 3 && peek.seconds == 100 && save_stars_in(&peek, "terra1") == 7,
         "passando a un'altra, quella di prima e' stata scritta");
  save_data()->giro[0] = 5;
  EXPECT(save_slot_copy(0, 1) && save_slot_peek(1, &peek) == SAVE_LETTO && peek.maps_open[0] == 3 && save_stars_in(&peek, "terra1") == 7,
         "copia della 1 nella 2");
  EXPECT(save_slot() == 2 && save_data()->giro[0] == 5, "la partita attiva non cambia copiando");
  EXPECT(save_slot_copy(2, 3) && save_slot_peek(3, &peek) == SAVE_LETTO && peek.giro[0] == 5, "copiando quella attiva prima la si scrive");
  EXPECT(!save_slot_copy(0, 0) && !save_slot_copy(-1, 1) && !save_slot_copy(0, 4) && !save_slot_copy(0, 5), "copie impossibili: false");
  remove(save_slot_path(1));
  EXPECT(!save_slot_copy(1, 0) && save_slot_peek(0, &peek) == SAVE_LETTO, "da un posto vuoto non si copia nulla");
  EXPECT(save_slot_load(0) && save_slot() == 0 && save_data()->maps_open[0] == 3 && save_data()->giro[0] == 1, "caricata la 1");
  EXPECT(save_slot_peek(2, &peek) == SAVE_LETTO && peek.giro[0] == 5, "e la 3 era stata scritta prima");
  EXPECT(save_slot_copy(3, 0) && save_slot() == 0 && save_data()->giro[0] == 5, "copia sopra quella attiva: si ricarica la copia");
  EXPECT(save_slot_delete(0) && save_slot() == -1 && game_default(save_data()) && save_slot_peek(0, &peek) == SAVE_NUOVO,
         "eliminata quella attiva: nessuna partita attiva");
  EXPECT(save_slot_delete(1) && !save_slot_delete(7), "eliminare un posto vuoto va bene; fuori dai limiti no");
  EXPECT(!save_slot_load(0) && save_slot() == -1, "caricare un posto vuoto non riesce");
  EXPECT(save_write(), "senza partita attiva si scrivono le impostazioni");
  EXPECT(!strcmp(save_lang_id(0), "it") && !strcmp(save_lang_id(6), "hi") && !strcmp(save_lang_id(7), ""), "codici delle lingue");
}

TEST_CASE("14) giri e mappe di ogni pianeta") {
  const char* T = dir_of("t", true);
  save_open(T);
  const bool l = load_text(T, "giro.terra=3\nmappe.terra=4\nmappe.luna=2\ngiro.marte=7\ngiro.nettuno=500\nmappe.venere=-4\ngiro.mercurio=0\n"
                              "giro.plutone=2\nmappe.Terra=3\ngiro.terra.1=4\ngiro.luna=due\nstelle.terra1=5\nstelle.terra2=0\n");
  const SaveData* d = save_data();
  bool ok = l && d->giro[0] == 3 && d->maps_open[0] == 4 && d->maps_open[1] == 2 && d->giro[1] == 1;
  ok &= d->giro[2] == 7 && d->giro[8] == SAVE_GIRO_MAX && d->maps_open[3] == 0 && d->giro[4] == 1;
  EXPECT(ok && strstr(save_slot_status(), "righe non valide ignorate: 1"), save_slot_status());
  save_data()->seconds = 5;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  ok = count_of(buf, "\ngiro.plutone=2\n") == 1 && count_of(buf, "\nmappe.Terra=3\n") == 1 && count_of(buf, "\ngiro.terra.1=4\n") == 1;
  ok &= count_of(buf, "\ngiro.marte=7\nmappe.venere") == 0 && count_of(buf, "\nmappe.marte=0\ngiro.marte=7\n") == 1;
  ok &= count_of(buf, "\nmappe.nettuno=0\ngiro.nettuno=99\n") == 1 && count_of(buf, "venere") == 0 && count_of(buf, "mercurio") == 0;
  EXPECT(ok, "pianeti sconosciuti o scritti male restano come chiavi sconosciute; si scrivono i pianeti raggiunti");
  // New round: the planet's stars go back to zero (the map stays in the file with 0).
  save_set_stars("terra1", 0);
  save_set_stars("terra3", 0);          // it was not there: no line
  save_set_stars("terra2", 6);
  save_set_stars("a b", 3);             // invalid name: nothing
  EXPECT(save_stars("terra1") == 0 && save_stars("terra2") == 6 && save_stars("terra3") == 0 && save_write(), "save_set_stars");
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nstelle.terra1=0\n") == 1 && count_of(buf, "\nstelle.terra2=6\n") == 1 && count_of(buf, "terra3") == 0,
         "le stelle azzerate si scrivono come 0");
  EXPECT(!strcmp(save_world_id(0), "terra") && !strcmp(save_world_id(8), "nettuno") && !strcmp(save_world_id(9), "") &&
             !strcmp(save_world_id(-1), ""),
         "nomi dei pianeti nel file");
}

TEST_CASE("15) file che non si leggono tutti: restano da parte") {
  SaveData peek;
  // SD card error: /proc/self/mem cannot be read from the start (EIO; even as root).
  const char* X = dir_of("x", true);
  if (exists("/proc/self/mem") && symlink("/proc/self/mem", file_in(X, "pupazzi.sav")) == 0 &&
      symlink("/proc/self/mem", file_in(X, "partita1.sav")) == 0) {
    const int st = save_open(X);
    EXPECT(st == SAVE_ILLEGGIBILE && strstr(save_status(), "errore della scheda") && strstr(save_status(), "pupazzi.sav.illeggibile") &&
               is_default(save_data()),
           save_status());
    EXPECT(save_slot_peek(0, &peek) == SAVE_ILLEGGIBILE, "partita con l'errore della scheda: illeggibile");
    EXPECT(save_slot_load(0) && strstr(save_slot_status(), "partita1.sav.illeggibile") && game_default(save_data()), save_slot_status());
    save_data()->maps_open[0] = 2;
    save_data()->music_vol = 3;
    EXPECT(save_write(), "si scrive lo stesso");
    EXPECT(!strcmp(link_of(file_in(X, "pupazzi.sav.illeggibile")), "/proc/self/mem") &&
               !strcmp(link_of(file_in(X, "partita1.sav.illeggibile")), "/proc/self/mem"),
           "i file che non si leggevano restano da parte come .illeggibile");
    EXPECT(save_open(X) == SAVE_LETTO && save_data()->music_vol == 3 && save_slot_load(0) && save_data()->maps_open[0] == 2,
           "i file nuovi si rileggono");
    // A directory with the name of the game file is not moved.
    mkdir(file_in(X, "partita2.sav"), 0755);
    EXPECT(save_slot_peek(1, &peek) == SAVE_ILLEGGIBILE && save_slot_load(1) && strstr(save_slot_status(), "c'e' una cartella") &&
               !strstr(save_slot_status(), ".illeggibile"),
           save_slot_status());
    struct stat sd;
    EXPECT(!save_write() && stat(file_in(X, "partita2.sav"), &sd) == 0 && S_ISDIR(sd.st_mode) && !exists(file_in(X, "partita2.sav.illeggibile")),
           "la cartella resta dov'e' (la partita non si scrive)");
  } else {
    printf("  (niente /proc/self/mem: prova dell'errore della scheda saltata)\n");
  }
  // More than 256 KB (not a real save): the beginning is read, the whole file is set aside.
  const char* X2 = dir_of("x2", true);
  static char big[300 * 1024];
  int nb = snprintf(big, sizeof(big), "%s", FULL_GAME);
  while (nb < (int)sizeof(big) - 100) nb += snprintf(big + nb, sizeof(big) - (size_t)nb, "# riga di commento per riempire il file\n");
  EXPECT(load_bytes(X2, big, (size_t)nb) && game_full(save_data()) && strstr(save_slot_status(), "troppo grande") &&
             strstr(save_slot_status(), "partita1.sav.illeggibile"),
         save_slot_status());
  save_data()->seconds++;
  EXPECT(save_write(), "scritto");
  struct stat sb;
  EXPECT(stat(file_in(X2, "partita1.sav.illeggibile"), &sb) == 0 && sb.st_size == nb && save_slot_peek(0, &peek) == SAVE_LETTO &&
             peek.seconds == 3726 && peek.maps_open[0] == 3 && peek.giro[0] == 2,
         "il file intero resta da parte; la partita scritta si rilegge");
  // The unreadable file cannot be set aside (there is a directory with that name): it is not replaced.
  const char* Y = dir_of("y", true);
  mkdir(file_in(Y, "partita1.sav.illeggibile"), 0755);
  EXPECT(load_text(Y, "solo testo\n") && strstr(save_slot_status(), "nessuna riga valida"), save_slot_status());
  save_data()->maps_open[0] = 2;
  int logs = g_logs;
  const bool w1 = save_write();
  get_file(file_in(Y, "partita1.sav"), buf, sizeof(buf));
  EXPECT(!w1 && !strcmp(buf, "solo testo\n") && g_logs == logs + 1 && strstr(g_lastlog, "mettere da parte"), g_lastlog);
  rmdir(file_in(Y, "partita1.sav.illeggibile"));
  const bool w2 = save_write();
  get_file(file_in(Y, "partita1.sav.illeggibile"), buf, sizeof(buf));
  EXPECT(w2 && !strcmp(buf, "solo testo\n") && save_slot_peek(0, &peek) == SAVE_LETTO && peek.maps_open[0] == 2,
         "tolta la cartella: il file va da parte e la partita si scrive");
}

TEST_CASE("16) la partita 1 dalla 0.5.2 non si riesce a scrivere: si riprova al prossimo avvio") {
  const char* Z = dir_of("z", true);
  put_text(file_in(Z, "pupazzi.sav"), "versione=1\nmira.1=1\nvolume_musica=4\nmappe.terra=4\ngiro.terra=2\nstelle.terra1=7\n");
  mkdir(file_in(Z, "partita1.sav.tmp"), 0755);         // game 1 cannot be created
  int logs = g_logs;
  EXPECT(save_open(Z) == SAVE_LETTO && !exists(file_in(Z, "partita1.sav")) && g_logs == logs + 1 && strstr(g_lastlog, "non riuscito"), g_lastlog);
  save_data()->music_vol = 3;
  EXPECT(save_write(), "le impostazioni si scrivono");
  get_file(file_in(Z, "pupazzi.sav"), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nsalvataggi=0\n") == 1 && count_of(buf, "\nmappe.terra=4\n") == 1, "salvataggi=0 e i progressi restano");
  rmdir(file_in(Z, "partita1.sav.tmp"));
  SaveData peek;
  EXPECT(save_open(Z) == SAVE_LETTO && save_data()->music_vol == 3 && save_slot_peek(0, &peek) == SAVE_LETTO && peek.maps_open[0] == 4 &&
             peek.giro[0] == 2 && save_stars_in(&peek, "terra1") == 7,
         "al prossimo avvio la partita 1 c'e'");
  get_file(file_in(Z, "pupazzi.sav"), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nsalvataggi=1\n") == 1 && count_of(buf, "salvataggi=0") == 0, "e salvataggi=1");
  // There is already a game: the old progress is not taken, not even after deleting it.
  const char* Z2 = dir_of("z2", true);
  put_text(file_in(Z2, "pupazzi.sav"), "versione=1\nmappe.terra=4\n");
  put_text(file_in(Z2, "partita3.sav"), "mappe.terra=2\n");
  save_open(Z2);
  EXPECT(!exists(file_in(Z2, "partita1.sav")) && save_write(), "c'e' gia' una partita: niente partita 1");
  get_file(file_in(Z2, "pupazzi.sav"), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nsalvataggi=1\n") == 1 && count_of(buf, "\nmappe.terra=4\n") == 1, "salvataggi=1, i progressi restano nel file");
  remove(file_in(Z2, "partita3.sav"));
  save_open(Z2);
  EXPECT(!exists(file_in(Z2, "partita1.sav")), "eliminata la partita: i progressi vecchi non tornano");
}

TEST_CASE("17) antialias: 0, 1 (il migliore), 4 o 8") {
  const char* W = dir_of("w", true);
  static const char* const IN[9] = { "0", "1", "2", "4", "5", "6", "8", "99", "-3" };
  static const int OUT[9] = { 0, 1, 4, 4, 4, 8, 8, 8, 0 };
  bool ok = true;
  for (int k = 0; k < 9; ++k) {
    char t[64];
    snprintf(t, sizeof(t), "antialias=%s\n", IN[k]);
    put_text(file_in(W, "pupazzi.sav"), t);
    save_open(W);
    ok &= save_data()->antialias == OUT[k];
  }
  EXPECT(ok, "0 -> 0, 1 -> 1, da 2 a 5 -> 4, da 6 in su -> 8, negativi -> 0");
  put_text(file_in(W, "pupazzi.sav"), "antialias=si\n");
  EXPECT(save_open(W) == SAVE_ILLEGGIBILE && save_data()->antialias == 1, "antialias=si: riga non valida, resta il migliore");
  save_open(W);
  save_data()->antialias = 8;
  save_write();
  get_file(file_in(W, "pupazzi.sav"), buf, sizeof(buf));
  ok = count_of(buf, "\nantialias=8\n") == 1;
  save_data()->antialias = 3;          // the game does not do this: the best one is written
  save_write();
  get_file(file_in(W, "pupazzi.sav"), buf, sizeof(buf));
  EXPECT(ok && count_of(buf, "\nantialias=1\n") == 1, "scritto 8; un valore che non va diventa 1");
}

TEST_CASE("17b) grafica (0.5.6): telecamera, risoluzione, dettagli, margine") {
  const char* W = dir_of("gr", true);
  put_text(file_in(W, "pupazzi.sav"), "versione=2\nlingua=en\n");
  save_open(W);
  const SaveData* d = save_data();
  EXPECT(d->cam_dist == 0 && d->cam_pitch == 0 && d->res == 640 && d->detail == 1 && d->margin == 0 && d->lang == 1,
         "file della 0.5.5 (senza le chiavi): come prima, 640x480, dettagli alti, senza margine");
  static const char* const IN[8] = { "100", "320", "479", "480", "799", "960", "1119", "5000" };
  static const int OUT[8] = { 320, 320, 320, 640, 640, 960, 960, 1280 };
  bool ok = true;
  for (int k = 0; k < 8; ++k) {
    char t[64];
    snprintf(t, sizeof(t), "risoluzione=%s\n", IN[k]);
    put_text(file_in(W, "pupazzi.sav"), t);
    save_open(W);
    ok &= d->res == OUT[k];
  }
  EXPECT(ok, "risoluzione: alla piu' vicina tra 320, 640, 960 e 1280");
  put_text(file_in(W, "pupazzi.sav"), "telecamera_distanza=-7\ntelecamera_inclinazione=9\ndettagli=5\nmargine_tv=12\nrisoluzione=alta\n");
  save_open(W);
  EXPECT(d->cam_dist == -2 && d->cam_pitch == 2 && d->detail == 1 && d->margin == 4 && d->res == 640 && strstr(save_status(), "righe non valide ignorate: 1"),
         "fuori dai limiti: riportati dentro (-2..2, 0..1, 0..4); risoluzione=alta ignorata");
  save_data()->res = 700;               // the game does not do this: the nearest one is written
  save_data()->margin = 9;
  save_write();
  get_file(file_in(W, "pupazzi.sav"), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nrisoluzione=640\n") == 1 && count_of(buf, "\nmargine_tv=4\n") == 1, "scritti nei limiti");
  put_text(file_in(W, "partita1.sav"), "risoluzione=320\nmargine_tv=2\ngiro.terra=2\n");
  save_open(W);
  EXPECT(save_slot_load(0) && d->res == 640 && d->margin == 4 && d->giro[0] == 2, "in una partita la grafica non conta");
}

TEST_CASE("18) nome delle partite") {
  const char* N = dir_of("n", true);
  save_open(N);
  EXPECT(save_slot_new(0, "  andrea rossi ") && !strcmp(save_data()->name, "ANDREA ROSSI"), "partita nuova col nome: in maiuscolo, spazi attorno tolti");
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nnome=ANDREA ROSSI\n") == 1 && strstr(buf, "\nversione=2\nnome=ANDREA ROSSI\n"), "nel file subito dopo versione");
  EXPECT(save_slot_new(1, "TROPPO LUNGO 13") && !save_data()->name[0] && save_slot_new(2, "SÌ") && !save_data()->name[0] &&
             save_slot_new(3) && !save_data()->name[0],
         "nome troppo lungo, con caratteri che non vanno o nessuno: senza nome");
  get_file(save_slot_path(1), buf, sizeof(buf));
  EXPECT(count_of(buf, "nome=") == 0, "senza nome nessuna riga nome=");
  bool chars = true;
  for (int c = 1; c < 256; ++c) {
    const bool want = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '\'' || c == '!' || c == '?' || c == '.';
    chars &= save_name_char((char)c) == want;
  }
  EXPECT(chars, "caratteri del nome: A-Z 0-9 spazio - ' ! ? .");
  // Renaming a game that is not the active one: the rest of the file stays (unknown keys too).
  put_text(save_slot_path(1), "versione=2\nnome=VECCHIO\nmappe.terra=3\nfutura=7\nstelle.terra1=5\ntempo=99\n");
  EXPECT(save_slot() == 3 && save_slot_rename(1, "Nuovo Nome!") && save_slot() == 3, "rinominata la 2 (attiva la 4)");
  SaveData peek;
  EXPECT(save_slot_peek(1, &peek) == SAVE_LETTO && !strcmp(peek.name, "NUOVO NOME!") && peek.maps_open[0] == 3 && peek.seconds == 99 &&
             save_stars_in(&peek, "terra1") == 5,
         "la 2 ha il nome nuovo e tutto il resto");
  get_file(save_slot_path(1), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nfutura=7\n") == 1 && count_of(buf, "nome=") == 1 && count_of(buf, "VECCHIO") == 0, "chiave sconosciuta conservata, un solo nome");
  // The active one: it also changes in memory; the empty name goes back to "PARTITA N".
  EXPECT(save_slot_rename(3, "zeta") && !strcmp(save_data()->name, "ZETA") && save_slot_peek(3, &peek) == SAVE_LETTO && !strcmp(peek.name, "ZETA"),
         "rinominata quella attiva");
  EXPECT(save_slot_rename(3, "") && !save_data()->name[0] && save_slot_peek(3, &peek) == SAVE_LETTO && !peek.name[0], "nome vuoto: torna senza nome");
  EXPECT(!save_slot_rename(3, "àèì") && !save_slot_rename(3, "ABCDEFGHIJKLM") && !save_slot_rename(-1, "A") && !save_slot_rename(4, "A"),
         "nomi non validi e posti fuori dai limiti: false");
  save_slot_delete(2);
  EXPECT(!save_slot_rename(2, "X") && !exists(save_slot_path(2)), "posto libero: non si rinomina e non si crea");
  put_text(save_slot_path(2), "solo testo senza uguali\n");
  EXPECT(!save_slot_rename(2, "X"), "file illeggibile: non si rinomina");
  get_file(save_slot_path(2), buf, sizeof(buf));
  EXPECT(!strcmp(buf, "solo testo senza uguali\n"), "e resta com'era");
  // Reading: lower case and surrounding spaces are fine; too long or odd characters: invalid line.
  EXPECT(load_text(N, "nome=   Mario  \nmappe.terra=2\n") && !strcmp(save_data()->name, "MARIO") && !strcmp(save_slot_status(), "letto"),
         "nome=   Mario  : MARIO");
  EXPECT(load_text(N, "nome=ABCDEFGHIJKLM\nmappe.terra=2\n") && !save_data()->name[0] && strstr(save_slot_status(), "righe non valide ignorate: 1"),
         "nome di 13 caratteri: riga non valida");
  EXPECT(load_text(N, "nome=G\xC3\xB2\nmappe.terra=2\n") && !save_data()->name[0] && strstr(save_slot_status(), "righe non valide ignorate: 1"),
         "nome con una lettera accentata: riga non valida");
  EXPECT(load_text(N, "nome=ABCDEFGHIJKL\nnome=\n") && !save_data()->name[0] && !strcmp(save_slot_status(), "letto"), "nome= vuoto: valido, senza nome");
  // A copy has the same name.
  EXPECT(load_text(N, "nome=COPIA\nmappe.terra=2\n") && save_slot_copy(0, 2) && save_slot_peek(2, &peek) == SAVE_LETTO && !strcmp(peek.name, "COPIA"),
         "la copia ha lo stesso nome");
}

// Planet of a map, as the game says it (here from the name: terra..., luna...).
static int world_of(const char* id) {
  if (!strncmp(id, "terra", 5)) return 0;
  if (!strncmp(id, "luna", 4)) return 1;
  return -1;
}

// The host's progress, as the game puts it in memory on the console that joins.
static void host_progress(int terra_open, int terra_giro, const char* name) {
  SaveData* d = save_data();
  d->maps_open[0] = (uint8_t)terra_open;
  d->giro[0] = (uint8_t)terra_giro;
  snprintf(d->name, sizeof(d->name), "%s", name);
}

TEST_CASE("19) partita in rete salvata anche su chi si unisce (0.5.6)") {
  const char* J = dir_of("j", true);
  save_open(J);
  save_slot_new(0, "mia");
  save_write();
  const uint64_t ID = 0x0123456789abcdefull;
  EXPECT(save_slot_with_id(ID) == -1, "nessun posto con quella partita");
  // First time: a free slot (the 2nd), with the host's progress and identity.
  save_guest_slot_begin(1, ID, world_of);
  host_progress(3, 1, "CASA");
  save_set_stars("terra1", 3);
  save_write();
  save_add_stars("terra2", 1);              // a map finished during the game: saved like on the host
  save_write();
  save_guest_end();
  get_file(save_slot_path(1), buf, sizeof(buf));
  bool ok = strstr(buf, "\nnome=CASA\n") && strstr(buf, "\nid=0123456789abcdef\n") && strstr(buf, "\nmappe.terra=3\n") &&
            strstr(buf, "\nstelle.terra1=3\n") && strstr(buf, "\nstelle.terra2=1\n");
  EXPECT(ok && save_slot() == -1 && save_slot_with_id(ID) == 1, "posto libero: la partita in rete con nome e identita', aggiornata durante il gioco");
  SaveData peek;
  EXPECT(save_slot_peek(0, &peek) == SAVE_LETTO && !strcmp(peek.name, "MIA") && peek.id == 0, "la partita che c'era resta com'era");
  // Then played here alone: the Moon reached, Earth at round 2.
  save_slot_load(1);
  save_data()->maps_open[1] = 2;
  save_data()->giro[0] = 2;
  save_set_stars("terra1", 1);
  save_set_stars("terra2", 0);
  save_set_stars("luna1", 3);
  save_data()->seconds = 500;
  save_write();
  // Next time, with the same host (Earth at round 1, more maps): what this console had more stays.
  save_guest_slot_begin(1, ID, world_of);
  host_progress(4, 1, "CASA");
  save_set_stars("terra1", 3);
  save_set_stars("terra2", 1);
  save_set_stars("terra3", 7);
  ok = save_data()->giro[0] == 1 && save_data()->maps_open[1] == 0 && save_data()->seconds == 500;   // the game plays with the host's
  save_write();
  save_guest_end();
  get_file(save_slot_path(1), buf, sizeof(buf));
  ok &= strstr(buf, "\ngiro.terra=2\n") && strstr(buf, "\nstelle.terra1=1\n") && !strstr(buf, "\nstelle.terra3=7\n") &&
        strstr(buf, "\nmappe.luna=2\n") && strstr(buf, "\nstelle.luna1=3\n") && strstr(buf, "\ntempo=500\n");
  EXPECT(ok, "la stessa partita: in memoria i progressi di chi la crea; nel file la Terra al giro 2 e la Luna di questa console restano");
  if (!ok) printf("--- scritto:\n%s---\n", buf);
  // In the same round both count: the open maps are the most, the stars add up.
  save_slot_load(1);
  save_data()->giro[0] = 1;
  save_data()->maps_open[0] = 2;
  save_set_stars("terra1", 4);
  save_set_stars("terra2", 0);
  save_write();
  save_guest_slot_begin(1, ID, world_of);
  host_progress(3, 1, "CASA");
  save_set_stars("terra1", 3);
  save_set_stars("terra2", 1);
  save_write();
  save_guest_end();
  get_file(save_slot_path(1), buf, sizeof(buf));
  EXPECT(strstr(buf, "\nmappe.terra=3\n") && strstr(buf, "\nstelle.terra1=7\n") && strstr(buf, "\nstelle.terra2=1\n"),
         "stesso giro: mappe aperte le piu', stelle sommate");
  // Another game in the same slot (chosen to be overwritten): it replaces it.
  save_guest_slot_begin(1, 0x1111222233334444ull, world_of);
  host_progress(1, 1, "ALTRA");
  save_write();
  save_guest_end();
  get_file(save_slot_path(1), buf, sizeof(buf));
  EXPECT(strstr(buf, "\nnome=ALTRA\n") && strstr(buf, "\nid=1111222233334444\n") && !strstr(buf, "luna") && save_slot_with_id(ID) == -1,
         "un'altra partita al posto di quella: la sostituisce");
  // A copy is a game of its own: a new identity.
  EXPECT(save_slot_copy(1, 2) && save_slot_peek(2, &peek) == SAVE_LETTO && peek.id && peek.id != 0x1111222233334444ull &&
             save_slot_with_id(0x1111222233334444ull) == 1,
         "DUPLICA: la copia ha un'identita' nuova");
  // The host: the game gets an identity the first time (and keeps it).
  save_slot_load(0);
  const uint64_t a = save_game_id();
  get_file(save_slot_path(0), buf, sizeof(buf));
  char line[64];
  snprintf(line, sizeof(line), "\nid=%016llx\n", (unsigned long long)a);
  save_open(J);
  save_slot_load(0);
  EXPECT(a && strstr(buf, line) && save_game_id() == a, "chi crea: la partita prende un'identita' e la tiene");
  put_text(file_in(J, "partita4.sav"), "id=12345\nnome=X\n");
  EXPECT(save_slot_peek(3, &peek) == SAVE_LETTO && peek.id == 0 && !strcmp(peek.name, "X"), "id non valido: riga ignorata");
}

TEST_CASE("20) esperienza degli eroi (0.6)") {
  const char* X = dir_of("esp", true);
  // A save of before 0.6: no experience, and written back without those lines (the file of 0.5.6).
  EXPECT(load_text(X, FULL_GAME) && game_full(save_data()) && no_xp(save_data()), "salvataggio di prima: nessuna esperienza (livello 1)");
  save_data()->seconds++;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(!strstr(buf, "esperienza") && strstr(buf, "\ntempo=3726\n"), "senza esperienza il file resta quello di prima: nessuna riga esperienza.*");
  EXPECT(!strcmp(save_hero_id(0), "astro") && !strcmp(save_hero_id(1), "mochi") && !strcmp(save_hero_id(2), "marzio") &&
             !strcmp(save_hero_id(3), "zolfo") && !strcmp(save_hero_id(4), "lesto") && !strcmp(save_hero_id(5), "nembo") &&
             !strcmp(save_hero_id(SAVE_HEROES), "") && !strcmp(save_hero_id(-1), ""),
         "eroi nel file: astro, mochi, marzio, zolfo, (0.10) lesto e (0.11) nembo");
  // Written and read back.
  save_data()->xp[0] = 1234;
  save_data()->xp[2] = 5;
  save_data()->xp[3] = SAVE_XP_MAX;
  EXPECT(save_write(), "scritto");
  get_file(save_slot_path(0), buf, sizeof(buf));
  bool ok = strstr(buf, "\nesperienza.astro=1234\n") && strstr(buf, "\nesperienza.marzio=5\n") && strstr(buf, "\nesperienza.zolfo=999999\n") &&
            !strstr(buf, "esperienza.mochi") && strstr(buf, "\ntempo=3726\n") < strstr(buf, "\nesperienza.astro=");
  EXPECT(ok, "esperienza.astro=1234, esperienza.marzio=5, esperienza.zolfo=999999 dopo il resto; chi non ne ha non ha la riga");
  save_open(X);
  const SaveData* d = save_data();
  EXPECT(save_slot_load(0) && d->xp[0] == 1234 && d->xp[1] == 0 && d->xp[2] == 5 && d->xp[3] == SAVE_XP_MAX && game_full(d) == false && d->seconds == 3726,
         "riletta uguale");
  SaveData peek;
  EXPECT(save_slot_peek(0, &peek) == SAVE_LETTO && peek.xp[0] == 1234 && peek.xp[3] == SAVE_XP_MAX, "anche letta a parte (save_slot_peek)");
  // Numbers around what 32 bits hold (the console's core has a 32-bit long, and the reader counts
  // in 32 bits everywhere): from a billion up they all read as a billion, then each value goes
  // back into its own range. Never zero or a number at random, as the 32-bit core read them.
  const char* big[5] = { "999999999", "1000000000", "2147483648", "4000000000", "99999999999999999999" };
  bool big_ok = true;
  for (int k = 0; k < 5; ++k) {
    char t[96];
    snprintf(t, sizeof(t), "versione=2\ntempo=%s\n", big[k]);
    if (!load_text(X, t) || save_data()->seconds != 999999999u) big_ok = false;
  }
  const bool neg_ok = load_text(X, "versione=2\ntempo=-4294967297\n") && save_data()->seconds == 0;
  EXPECT(big_ok && neg_ok, "tempo=999999999, un miliardo, 2^31, quattro miliardi, venti cifre: 999999999; -(2^32+1): 0");
  ok = load_text(X, "versione=2\nesperienza.astro=3000000000\nesperienza.mochi=4294967301\ntempo=4000000000\n");
  d = save_data();
  EXPECT(ok && d->xp[0] == SAVE_XP_MAX && d->xp[1] == SAVE_XP_MAX && d->seconds == 999999999u,
         "esperienza e tempo oltre i 32 bit: al massimo, non zero o un numero a caso (come li leggeva il core a 32 bit)");
  // Out of range, not a number, a hero of a later version, spaces, twice.
  ok = load_text(X, "versione=2\nesperienza.astro=-5\nesperienza.mochi=1000000\nesperienza.marzio=99999999999999\nesperienza.zolfo=tanta\n"
                    "esperienza.anello=77\nesperienza.=3\nesperienza.ASTRO=9\n");
  d = save_data();
  EXPECT(ok && d->xp[0] == 0 && d->xp[1] == SAVE_XP_MAX && d->xp[2] == SAVE_XP_MAX && d->xp[3] == 0 && strstr(save_slot_status(), "righe non valide ignorate: 1"),
         "valori fuori dai limiti riportati tra 0 e 999999; un valore che non e' un numero: riga ignorata");
  save_data()->seconds = 9;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nesperienza.anello=77\n") == 1 && count_of(buf, "\nesperienza.=3\n") == 1 && count_of(buf, "\nesperienza.ASTRO=9\n") == 1 &&
             strstr(buf, "\nesperienza.mochi=999999\n") && !strstr(buf, "esperienza.astro") && !strstr(buf, "esperienza.zolfo"),
         "un eroe che questa versione non conosce (esperienza.anello) resta nel file com'era");
  // (0.10) Lesto: his experience is read and written like the others'; a save of 0.9 (without the line) has him at 0.
  ok = load_text(X, "versione=2\nesperienza.zolfo=40\nesperienza.lesto=2100\n");
  EXPECT(ok && save_data()->xp[CH_LESTO_SAVE] == 2100 && save_data()->xp[3] == 40, "esperienza.lesto=2100 letta (Lesto, 0.10)");
  save_data()->seconds = 11;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nesperienza.lesto=2100\n") == 1 && strstr(buf, "\nesperienza.zolfo=40\n") < strstr(buf, "\nesperienza.lesto="),
         "e riscritta dopo quella di Zolfo");
  ok = load_text(X, "versione=2\nesperienza.zolfo=40\n");
  EXPECT(ok && save_data()->xp[CH_LESTO_SAVE] == 0, "un salvataggio della 0.9 (senza la riga di Lesto): Lesto a zero, livello 1");
  // (0.11) Nembo: the same, after Lesto; a save of 0.10 (without the line) has him at 0. A save of 0.10 that has his line from a
  // later version, written by hand, is read now: it was kept in the file as it was.
  ok = load_text(X, "versione=2\nesperienza.lesto=2100\nesperienza.nembo=5400\n");
  EXPECT(ok && save_data()->xp[CH_NEMBO_SAVE] == 5400 && save_data()->xp[CH_LESTO_SAVE] == 2100, "esperienza.nembo=5400 letta (Nembo, 0.11)");
  save_data()->seconds = 13;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(count_of(buf, "\nesperienza.nembo=5400\n") == 1 && strstr(buf, "\nesperienza.lesto=2100\n") < strstr(buf, "\nesperienza.nembo="),
         "e riscritta dopo quella di Lesto");
  ok = load_text(X, "versione=2\nesperienza.zolfo=40\nesperienza.lesto=2100\n");
  EXPECT(ok && save_data()->xp[CH_NEMBO_SAVE] == 0 && save_data()->xp[CH_LESTO_SAVE] == 2100,
         "un salvataggio della 0.10 (senza la riga di Nembo): Nembo a zero, livello 1");
  ok = load_text(X, "esperienza.mochi = 300 \nesperienza.mochi=40\n");
  EXPECT(ok && save_data()->xp[1] == 40, "con gli spazi va bene; due volte: vale l'ultima");
  // The game changes the data by hand: brought back into range when written.
  save_data()->xp[1] = 0xFFFFFFFFu;
  save_write();
  get_file(save_slot_path(0), buf, sizeof(buf));
  EXPECT(save_data()->xp[1] == SAVE_XP_MAX && strstr(buf, "\nesperienza.mochi=999999\n"), "oltre il massimo in memoria: scritto 999999");
  // In the settings file it is somebody else's key: kept, not read.
  put_text(file_in(X, "pupazzi.sav"), "versione=2\nesperienza.astro=700\n");
  save_open(X);
  save_data()->sfx_vol = 3;
  save_write();
  get_file(save_path(), buf, sizeof(buf));
  EXPECT(no_xp(save_data()) && count_of(buf, "\nesperienza.astro=700\n") == 1, "nelle impostazioni non conta (resta li' com'era)");
  // A new game starts without; loading another game does not keep the experience of the one before.
  save_slot_load(0);
  save_data()->xp[0] = 321;
  EXPECT(save_slot_new(1) && no_xp(save_data()), "partita nuova: nessuna esperienza");
  EXPECT(save_slot_load(0) && save_data()->xp[0] == 321 && save_data()->xp[1] == SAVE_XP_MAX, "ricaricata la prima: la sua");
  // DUPLICA: the copy has the same experience.
  EXPECT(save_slot_copy(0, 2) && save_slot_peek(2, &peek) == SAVE_LETTO && peek.xp[0] == 321 && peek.xp[1] == SAVE_XP_MAX && peek.xp[2] == 0,
         "DUPLICA: la copia ha la stessa esperienza");
  save_game_id();                 // with an identity (played on the network) the copy gets a new one: the experience stays
  EXPECT(save_slot_copy(0, 3) && save_slot_peek(3, &peek) == SAVE_LETTO && peek.xp[0] == 321 && peek.id && peek.id != save_data()->id,
         "... anche la copia di una partita giocata in rete (identita' nuova, stessa esperienza)");
  EXPECT(save_slot_delete(0) && no_xp(save_data()), "eliminata la partita attiva: di nuovo nessuna esperienza in memoria");

  // LAN game saved also on the console that joins: every hero keeps the larger experience.
  const char* J = dir_of("espj", true);
  save_open(J);
  const uint64_t ID = 0x0badc0de12345678ull;
  save_guest_slot_begin(1, ID, world_of);
  host_progress(2, 1, "CASA");
  save_data()->xp[0] = 300;                   // the host's, arrived with START
  save_data()->xp[1] = 50;
  save_write();
  save_data()->xp[0] += 120;                  // a map played together
  save_data()->xp[1] += 120;
  save_write();
  save_guest_end();
  EXPECT(save_slot_peek(1, &peek) == SAVE_LETTO && peek.xp[0] == 420 && peek.xp[1] == 170 && peek.xp[2] == 0 && no_xp(save_data()),
         "prima volta: l'esperienza di chi ha creato la partita, con quella guadagnata insieme");
  // Then played here alone: Mochi and Marzio grow.
  save_slot_load(1);
  save_data()->xp[1] = 900;
  save_data()->xp[2] = 250;
  save_write();
  // Next time with the same host, who meanwhile has more of Astro and less of the others.
  save_guest_slot_begin(1, ID, world_of);
  host_progress(2, 1, "CASA");
  save_data()->xp[0] = 1000;
  save_data()->xp[1] = 170;
  save_data()->xp[3] = 60;
  ok = save_data()->xp[2] == 0;               // the game is played with the host's (Marzio at zero)
  save_write();
  EXPECT(ok && save_slot_peek(1, &peek) == SAVE_LETTO && peek.xp[0] == 1000 && peek.xp[1] == 900 && peek.xp[2] == 250 && peek.xp[3] == 60,
         "la stessa partita di nuovo: si gioca con quella di chi crea; nel file ogni eroe tiene la piu' grande");
  save_data()->xp[1] += 800;                  // Mochi earns enough to pass what this console had
  save_data()->xp[2] += 100;                  // Marzio not yet
  save_write();
  save_guest_end();
  EXPECT(save_slot_peek(1, &peek) == SAVE_LETTO && peek.xp[0] == 1000 && peek.xp[1] == 970 && peek.xp[2] == 250 && peek.xp[3] == 60,
         "durante la partita: chi supera quella che c'era la porta avanti, gli altri restano com'erano");
  // Another game in the same slot: nothing of the old one stays.
  save_guest_slot_begin(1, 0x1111222233334444ull, world_of);
  host_progress(1, 1, "ALTRA");
  save_data()->xp[3] = 10;
  save_write();
  save_guest_end();
  EXPECT(save_slot_peek(1, &peek) == SAVE_LETTO && peek.xp[0] == 0 && peek.xp[1] == 0 && peek.xp[2] == 0 && peek.xp[3] == 10,
         "un'altra partita al suo posto: l'esperienza di prima non resta");
  // Joining without saving: the experience of the game of this console is not touched.
  save_slot_load(0) || save_slot_new(0);
  save_data()->xp[0] = 44;
  save_write();
  save_guest_begin();
  const bool empty = no_xp(save_data());
  save_data()->xp[0] = 5000;
  save_write();
  save_guest_end();
  EXPECT(empty && no_xp(save_data()) && save_slot_peek(0, &peek) == SAVE_LETTO && peek.xp[0] == 44, "chi si unisce senza salvare: la sua partita resta com'era");
}

int main(int argc, char** argv) {
  plat_set_sink(sink);
  if (!mkdtemp(g_base)) { printf("mkdtemp non riuscita\n"); return 1; }
  const int failed = run_tests(argc, argv);
  char cmd[256];
  snprintf(cmd, sizeof(cmd), "chmod -R u+w %s 2>/dev/null; rm -rf %s", g_base, g_base);
  if (system(cmd) != 0) printf("  (non riesco a cancellare %s)\n", g_base);
  return failed;
}

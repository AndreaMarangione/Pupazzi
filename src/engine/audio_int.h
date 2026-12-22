// Inside the synthesizer: what a content file (src/engine/sounds/*.cpp) needs to define sound
// effects, instruments and tunes. Only audio.cpp and the content files include it.
//
// A content file defines its sounds with defsnd + lay (one SDef per SoundId, up to MAXL layers),
// its tunes as SongSrc texts (src_defaults, tcfg) and keeps the calibration of its sounds (CalEntry,
// written by make test-audio). It hands everything over in its entry function (SoundFile), which
// audio.cpp calls in the fixed order of SOUND_FILES. Rules: every SoundId and every MusicId is
// defined by exactly one file (audio_init reports the others as errors, like the tune texts).
#pragma once
#include "engine/audio.h"
#include <stdint.h>

#define MAXL 10           // layers per sound
#define ND 7              // drum instruments

enum { W_SINE, W_TRI, W_PULSE, W_SAW, W_NOISE, W_SNOISE, W_FM, W_CRACK, W_GRAIN };
enum { F_NONE, F_LP, F_BP, F_HP };
enum { P_LOG, P_OUT, P_IN, P_FAST };   // curves: linear in octaves, fast then slow, slow then fast, very fast
// LF_REL: pitch in multiples of the note (instruments); LF_CENV: the cutoff follows the envelope ("wah");
// LF_VIBENV: the vibrato drops with the envelope; LF_ONESHOT: the layer ignores the gate, ends by itself.
enum { LF_REL = 1, LF_CENV = 2, LF_VIBENV = 4, LF_ONESHOT = 8 };
// SF_LOOP: voice that stays on as long as requests keep coming; SF_STEP: close repetitions step up in pitch.
enum { SF_LOOP = 1, SF_STEP = 2 };
enum { PR_LOW, PR_MID, PR_HIGH, PR_TOP };
enum { I_LEAD, I_LEAD_SOFT, I_LEAD_BOSS, I_HARM, I_BASS, I_BASS_BOSS, I_STAB, I_PAD, I_ARP,
       I_KICK, I_SNARE, I_HAT, I_OHAT, I_CRASH, I_TOM, I_CLAP,
       // 0.5, Earth. Egypt: lute, reed flute, zither, drone, goblet drum (low stroke, rim stroke,
       // light stroke), tambourine with jingles, finger cymbals, frame drum
       I_OUD, I_OUD_BASS, I_NEY, I_QANUN, I_DRONE, I_DOUM, I_TEK, I_KA, I_RIQ, I_ZILLS, I_BENDIR,
       // wooden rim stroke (title and Muraglia; in 0.5 it belonged to the big drum of the Andes)
       I_BOMBO_RIM,
       // 0.5.1, Chichen Itza (in place of the Andes): terracotta ocarina, marimba (melody, arpeggios and chords), low
       // marimba, deep drum, turtle shell, rattle, conch, rain stick, slit drum (the tunkul: two wooden tongues),
       // handclaps with the echo of the Castillo staircase
       I_OCARINA, I_MARIMBA, I_MARIMBA_BASS, I_HUEHUETL, I_TURTLE, I_SONAJA, I_CONCH, I_RAINSTICK, I_TUNKUL, I_CLAP_ECO,
       // China: flute, two-string fiddle, zither, wood blocks, small and big gong, cymbals, drum
       I_DIZI, I_ERHU, I_GUZHENG, I_BLOCK, I_GONG, I_GONG_BIG, I_BO, I_TANGGU,
       // Rome: horn, low horns, tuba, staccato strings, choir, war drum, snare drum, timpani, anvil, cymbal
       I_BUCCINA, I_HORN, I_TUBA, I_STRINGS, I_CHOIR, I_WARDRUM, I_SNARE_MIL, I_TIMPANI, I_ANVIL, I_CYMBAL,
       // title and victory: bell, soft pad, glass arpeggio, soft bass
       I_BELL, I_WARM, I_GLASS, I_BASS_SOFT,
       NINST };
enum { DK_KICK, DK_SNARE, DK_HAT, DK_OHAT, DK_CRASH, DK_TOM, DK_CLAP };
enum { T_LEAD, T_HARM, T_BASS, T_CHORD, T_PAD, T_ARP, NTRACK };
// modes: major, mixolydian, minor, hijaz (phrygian with the major third), dorian, harmonic minor, phrygian
enum { M_MAJ, M_MIX, M_MIN, M_HIJAZ, M_DOR, M_HMIN, M_PHR, NMODES };

// --- sound definitions ---------------------------------------------------------------------------

struct LDef {
  uint8_t wave, filt, pc, cc, dc, fl;   // waveform, filter, pitch and cutoff curves, decay curve (1-4), LF_* options
  float t0, a, h, d, s, r;              // start; attack, hold, decay (s); sustain level (0 = ends by itself); release
  float f0, f1, pt;                     // pitch from f0 to f1 (Hz, or multiples of the note with LF_REL) in pt s (0 = whole duration)
  float c0, c1, ct, q, kt;              // cutoff from c0 to c1 in ct s (LF_CENV: c0 at envelope 0, c1 at 1); resonance; key tracking
  float pw, m0, m1;                     // pulse width / FM ratio / grains per second; FM index (or grain duration)
  float vr, vd, vdel;                   // vibrato: rate, depth (semitones), delay
  float g;                              // gain
  float len, ia, idd, ir, ipt, ict, lf, lc, k, gdec, gatk;   // derived (finish)
  LDef& at(float t) { t0 = t; return *this; }
  LDef& env(float a_, float h_, float d_, int k_ = 2) { a = a_; h = h_; d = d_; dc = (uint8_t)k_; return *this; }
  LDef& sus(float s_, float r_) { s = s_; r = r_; return *this; }
  LDef& hz(float x) { f0 = f1 = x; return *this; }
  LDef& hz(float x, float y, float t = 0.0f, int sh = P_LOG) { f0 = x; f1 = y; pt = t; pc = (uint8_t)sh; return *this; }
  LDef& filter(int ty, float x, float y, float q_, float t) { filt = (uint8_t)ty; c0 = x; c1 = y; q = q_; ct = t; return *this; }
  LDef& lp(float x, float y, float q_ = 0.707f, float t = 0.0f) { return filter(F_LP, x, y, q_, t); }
  LDef& bp(float x, float y, float q_ = 1.0f, float t = 0.0f) { return filter(F_BP, x, y, q_, t); }
  LDef& hp(float x, float y, float q_ = 0.707f, float t = 0.0f) { return filter(F_HP, x, y, q_, t); }
  LDef& ccurve(int sh) { cc = (uint8_t)sh; return *this; }
  LDef& fm(float ratio, float i0, float i1) { pw = ratio; m0 = i0; m1 = i1; return *this; }
  LDef& width(float w) { pw = w; return *this; }
  LDef& grain(float per_s, float dur) { pw = per_s; m0 = dur; return *this; }
  LDef& vib(float rate, float depth, float delay = 0.0f) { vr = rate; vd = depth; vdel = delay; return *this; }
  LDef& key(float x) { kt = x; return *this; }
  LDef& gain(float x) { g = x; return *this; }
  LDef& opt(int f) { fl = (uint8_t)(fl | f); return *this; }
};

struct SDef {
  const char* name;
  uint8_t nl, prio, maxi, flags;
  float peak_db;          // target peak per channel, centered, with sound effects at 8 and vol = 1
  float norm;             // gain that achieves it (audio_init)
  float jitter;           // random pitch variation at each request (fraction)
  float merge;            // s: requests closer than this merge into one voice
  float keep;             // SF_LOOP: s of silence after the last request before the release
  float duck;             // the music drops to this factor while the sound is on
  float step[3];          // SF_STEP: pitch of the first, second and third close repetition
  LDef L[MAXL];
};

// lo: lowest note of the track; for the second voice the interval in semitones below the melody when the
// scheme says 'x' (0 = harmonized). strum: s between the notes of a strummed chord. glide: s in which a
// legato note glides from the previous note (and the scoop from below). ring: chords and arpeggio on two
// voices that take turns, the old note fades out in its release (always so with strum). pedal: the pad is
// a drone on the tonic and the fifth of the tune, held under the chords.
struct TrackCfg { uint8_t inst; float vol, pan, send, gate; int lo; float strum, glide; uint8_t ring, pedal; };

// A tune as text (see the tunes in sounds/*.cpp): read by audio_init.
struct SongSrc {
  const char* name;
  float bpm, swing, gain, dly_fb, dly_mix;
  int loop, key, mode;
  const char* chords;
  const char* lead;
  const char* pat[4][6];
  const char* arr[4];
  const char* harm;
  const char* larr;
  const char* drum[8][ND];
  const char* darr;
  TrackCfg tc[NTRACK], tl2;
  float dvol[ND], dpan[ND], tom[3];
  int dk[ND];
  bool choke;
};

// --- builders (audio.cpp) ---------------------------------------------------------------------------

// Starts the definition of a sound (or of an instrument, with zeros for the sound-only values): the
// layers that follow with lay() go into it. peak_db: target peak; prio PR_*; maxi: copies at most;
// jitter: random pitch variation; merge: s within which close requests merge into one voice.
SDef& defsnd(SDef& s, const char* name, float peak_db, int prio, int maxi, float jitter, float merge);
LDef& lay(int wave);                                       // a new layer of the sound being defined
TrackCfg tcfg(int inst, float vol, float pan, float send, float gate, int lo);
void src_defaults(SongSrc& s);                             // a tune with the default tracks and drums

// --- calibration ------------------------------------------------------------------------------------

// Calibration already measured for a sound at 48 kHz: the hash of its definition and its peak; with the
// hash unchanged audio_init takes the peak from here instead of synthesizing the sound. skip: where the
// measurement takes its random values from (the generator, from the start, after skip draws): so each
// sound is measured on its own, and changing or adding one never changes the measure of another. The
// sounds of 0.6 keep the values they had when they were measured all in a row; a new sound has 0. Each
// content file keeps the rows of its own sounds, by name; tests/test_audio.cpp writes them again
// (build/wav/taratura.txt, one table per file) when a sound changes.
struct CalEntry { const char* name; uint32_t hash; float peak; uint16_t skip; };

// --- content files ----------------------------------------------------------------------------------

typedef void (*SongFn)(SongSrc& s);
// What audio.cpp hands to a content file, and what the file gives back.
struct SoundFile {
  SDef* snd;              // in: the sound effects, by SoundId (the file defines its own with defsnd)
  SDef* ins;              // in: the instruments, by I_*
  SongFn* song;           // in: the tunes, by MusicId (the file sets its own)
  const char* name;       // out: the file, for the messages ("sounds/terra.cpp")
  const CalEntry* cal;    // out: the calibration of its sounds
  int ncal;
};
#define CAL_COUNT(t) ((int)(sizeof(t) / sizeof((t)[0])))

// The content files, called in this order by audio_init (SOUND_FILES in audio.cpp).
void sounds_comune(SoundFile& f);     // heroes, shots, objects, interface, tasks; instruments; title and victory
void sounds_terra(SoundFile& f);      // the Earth: monsters, mini-bosses, the Gladiator, its four tunes
void sounds_luna(SoundFile& f);       // (0.7) the Moon: monsters, mini-bosses, the crater worm, crevasses, its four tunes
void sounds_marte(SoundFile& f);      // (0.8) Mars: monsters, mini-bosses, Phobos and Deimos, the storms, its four tunes
void sounds_venere(SoundFile& f);     // (0.9) Venus: monsters, mini-bosses, the lava dragon, the lava, its four tunes
void sounds_mercurio(SoundFile& f);   // (0.10) Mercury: the sun, monsters, mini-bosses, the winged messenger, Lesto, its four tunes
void sounds_giove(SoundFile& f);      // (0.11) Jupiter: the gusts, the updrafts, monsters, mini-bosses, the Great Red Spot, Nembo, its four tunes
void sounds_saturno(SoundFile& f);    // (0.12) Saturn: the blocks that slide, monsters, mini-bosses, the Guardian of the Rings, Anello, its four tunes
void sounds_urano(SoundFile& f);      // (0.13) Uranus: the ice that closes a hero, monsters, mini-bosses, the methane yeti, Rotolo, its four tunes
void sounds_nettuno(SoundFile& f);    // (0.14) Neptune: the tide, monsters, mini-bosses, the Kraken, Marea, its four tunes
void sounds_contro(SoundFile& f);     // (0.15) Contro: the countdown, the start, the end, its tune

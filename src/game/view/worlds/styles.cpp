// (0.7) The table of the map styles: one row per STYLE_* id (game/sim/level.h), in the same order.
// Each planet writes its styles in its own file (worlds/<planet>_styles.cpp, see level_look.h and
// docs/pianeti/mappe.md); a new style is an id in level.h, a declaration and a row here.
#include "game/view/level_look.h"

namespace mapstyle {

extern const Style LOOK_PIRAMIDI, LOOK_CHICHENITZA, LOOK_MURAGLIA, LOOK_COLOSSEO;   // worlds/terra_styles.cpp
extern const Style LOOK_TRANQUILLITA, LOOK_CRATERI, LOOK_LATO_NASCOSTO, LOOK_TANA;  // worlds/luna_styles.cpp (0.7)
extern const Style LOOK_DUNE, LOOK_CANYON, LOOK_POLO, LOOK_OLIMPO;                  // worlds/marte_styles.cpp (0.8)
extern const Style LOOK_CUPOLE, LOOK_VALLIS, LOOK_MAXWELL, LOOK_MAAT;               // worlds/venere_styles.cpp (0.9)
extern const Style LOOK_RUPI, LOOK_TERMINATORE, LOOK_CAVITA, LOOK_CALORIS;          // worlds/mercurio_styles.cpp (0.10)
extern const Style LOOK_FASCE, LOOK_AURORE, LOOK_OVALE, LOOK_MACCHIA;               // worlds/giove_styles.cpp (0.11)
extern const Style LOOK_ANELLI, LOOK_ENCELADO, LOOK_ESAGONO, LOOK_CASSINI;           // worlds/saturno_styles.cpp (0.12)
extern const Style LOOK_ARIEL, LOOK_TITANIA, LOOK_MIRANDA, LOOK_VERONA;                // worlds/urano_styles.cpp (0.13)
extern const Style LOOK_DIAMANTI, LOOK_TRITONE, LOOK_MACCHIA_SCURA, LOOK_ABISSO;       // worlds/nettuno_styles.cpp (0.14)

namespace {

const Style* const STYLES[] = {
  &LOOK_PIRAMIDI,      // STYLE_PIRAMIDI
  &LOOK_CHICHENITZA,   // STYLE_CHICHENITZA
  &LOOK_MURAGLIA,      // STYLE_MURAGLIA
  &LOOK_COLOSSEO,      // STYLE_COLOSSEO
  &LOOK_TRANQUILLITA,  // STYLE_TRANQUILLITA
  &LOOK_CRATERI,       // STYLE_CRATERI
  &LOOK_LATO_NASCOSTO, // STYLE_LATO_NASCOSTO
  &LOOK_TANA,          // STYLE_TANA
  &LOOK_DUNE,          // STYLE_DUNE
  &LOOK_CANYON,        // STYLE_CANYON
  &LOOK_POLO,          // STYLE_POLO
  &LOOK_OLIMPO,        // STYLE_OLIMPO
  &LOOK_CUPOLE,        // STYLE_CUPOLE
  &LOOK_VALLIS,        // STYLE_VALLIS
  &LOOK_MAXWELL,       // STYLE_MAXWELL
  &LOOK_MAAT,          // STYLE_MAAT
  &LOOK_RUPI,          // STYLE_RUPI
  &LOOK_TERMINATORE,   // STYLE_TERMINATORE
  &LOOK_CAVITA,        // STYLE_CAVITA
  &LOOK_CALORIS,       // STYLE_CALORIS
  &LOOK_FASCE,         // STYLE_FASCE
  &LOOK_AURORE,        // STYLE_AURORE
  &LOOK_OVALE,         // STYLE_OVALE
  &LOOK_MACCHIA,       // STYLE_MACCHIA
  &LOOK_ANELLI,        // STYLE_ANELLI
  &LOOK_ENCELADO,      // STYLE_ENCELADO
  &LOOK_ESAGONO,       // STYLE_ESAGONO
  &LOOK_CASSINI,       // STYLE_CASSINI
  &LOOK_ARIEL,         // STYLE_ARIEL
  &LOOK_TITANIA,       // STYLE_TITANIA
  &LOOK_MIRANDA,       // STYLE_MIRANDA
  &LOOK_VERONA,        // STYLE_VERONA
  &LOOK_DIAMANTI,      // STYLE_DIAMANTI
  &LOOK_TRITONE,       // STYLE_TRITONE
  &LOOK_MACCHIA_SCURA, // STYLE_MACCHIA_SCURA
  &LOOK_ABISSO,        // STYLE_ABISSO
};
static_assert(sizeof(STYLES) / sizeof(STYLES[0]) == NSTYLES, "a row for every STYLE_* id of game/sim/level.h");

}  // namespace

const Style& style_of(int s) { return *STYLES[s >= 0 && s < NSTYLES ? s : 0]; }

}  // namespace mapstyle

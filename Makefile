# Pupazzi - libretro core
#
#   make             core for this PC with the system compiler, the test frontend and the tests
#   make test        automatic tests without a console
#   make test-gl     GPU renderer tests on a software OpenGL ES (Mesa)
#   make test-audio  sound tests (every effect and every tune in build/wav)
#   make test-net    LAN play tests (0.5.4): several copies of the game on this machine
#   make test-remote remote controller tests (Remote RetroPad messages to the game)
#   make console    cores for the console: ARM 32 bit (stock RetroArch) and ARM 64 bit
#   make pc         core for 64-bit Linux PCs that does not depend on this machine's glibc
#   make dist       everything deploy.sh needs: dist/APPS (console) and dist/pc
#
# console, pc and dist use zig as cross compiler:  pip install ziglang==0.16.0
#
# Sources (paths relative to src/, which is also the include root):
#   platform/     libretro glue (core.cpp), log and clock, battery and CPU load
#   engine/       maths, meshes, software and GPU renderers, sound synthesizer, interface, texts
#   game/         public game API (game.h) and save files
#   game/sim/     the deterministic game: rules, heroes, monsters, boss, cards, levels, bots
#   game/sim/worlds/   ...the monsters, mini-bosses and boss of each planet (one file per planet)
#   game/view/    drawing of the game: scene, models, level geometry
#   game/view/worlds/  ...the creatures and the map styles of each planet
#   engine/sounds/     the sound effects and the tunes of each planet
#   game/screens/ menus and screens
#   net/          LAN play
# Tests in tests/ (doctest, from third_party/doctest), tools in tools/ (test frontend, generators).

SRC := src/platform/core.cpp src/game/sim/game.cpp src/game/view/game_draw.cpp src/game/view/view.cpp src/game/view/camera.cpp src/game/sim/player.cpp \
       src/game/sim/combat.cpp src/game/sim/monsters.cpp src/game/sim/flow.cpp src/game/sim/tasks.cpp \
       src/game/screens/screens.cpp src/game/screens/common.cpp src/game/screens/title.cpp \
       src/game/screens/slots.cpp src/game/screens/name.cpp src/game/screens/language.cpp src/game/screens/lan.cpp \
       src/game/screens/mode.cpp src/game/screens/map_select.cpp src/game/screens/chars.cpp src/game/screens/contro.cpp src/game/screens/finale.cpp src/game/screens/stats.cpp \
       src/game/screens/pause.cpp src/game/screens/cards.cpp \
       src/game/sim/bot.cpp src/game/sim/duel.cpp src/game/sim/cards.cpp src/game/sim/levels.cpp src/game/sim/level.cpp src/game/view/level_mesh.cpp \
       src/game/sim/maps.cpp src/game/view/models.cpp src/engine/swr.cpp src/engine/glr.cpp src/engine/hud.cpp \
       src/engine/ui.cpp src/engine/lang.cpp src/engine/mesh.cpp src/platform/plat.cpp src/game/save.cpp \
       src/engine/audio.cpp src/platform/sysinfo.cpp src/net/net.cpp src/game/sim/storm.cpp src/game/sim/lava.cpp src/game/sim/sun.cpp src/game/sim/slide.cpp
# One file per planet (0.7): its rules, its look and its sounds are picked up from these folders.
SRC += $(sort $(wildcard src/game/sim/worlds/*.cpp src/game/view/worlds/*.cpp src/engine/sounds/*.cpp))
# Campaign maps, in order: embedded in the core and copied into the mappe/ folder on the console.
MAPS := maps/terra1.txt maps/terra2.txt maps/terra3.txt maps/terra_boss.txt \
        maps/luna1.txt maps/luna2.txt maps/luna3.txt maps/luna_boss.txt \
        maps/marte1.txt maps/marte2.txt maps/marte3.txt maps/marte_boss.txt \
        maps/venere1.txt maps/venere2.txt maps/venere3.txt maps/venere_boss.txt \
        maps/mercurio1.txt maps/mercurio2.txt maps/mercurio3.txt maps/mercurio_boss.txt \
        maps/giove1.txt maps/giove2.txt maps/giove3.txt maps/giove_boss.txt \
        maps/saturno1.txt maps/saturno2.txt maps/saturno3.txt maps/saturno_boss.txt \
        maps/urano1.txt maps/urano2.txt maps/urano3.txt maps/urano_boss.txt \
        maps/nettuno1.txt maps/nettuno2.txt maps/nettuno3.txt maps/nettuno_boss.txt \
        maps/contro_terra.txt maps/contro_luna.txt maps/contro_marte.txt maps/contro_venere.txt maps/contro_mercurio.txt \
        maps/contro_giove.txt maps/contro_saturno.txt maps/contro_urano.txt maps/contro_nettuno.txt
GEN := build/gen/maps_data.cpp

# -ffp-contract=off: the same arithmetic on every platform (see src/engine/dmath.h and src/engine/swr.cpp).
# No stack unwinding tables and no 64-bit integers converted to floating point: on ARM 32 bit they
# would pull in the compiler support routines, which with zig bring a slow memset instead of
# glibc's (the arm32 rule checks it).
CXXFLAGS := -std=c++17 -O2 -fPIC -fno-exceptions -fno-rtti -fno-threadsafe-statics -fno-math-errno \
            -fno-unwind-tables -fno-asynchronous-unwind-tables \
            -ffp-contract=off -fvisibility=hidden -Wall -Wextra -Wno-unused-parameter -Isrc
LDLIBS := -lm -lpthread -ldl
# Tools and tests: the same flags, built as programs.
TOOLFLAGS = $(filter-out -fPIC -fvisibility=hidden,$(CXXFLAGS))
TESTFLAGS = $(TOOLFLAGS) -Itests -Ithird_party

# Build identifier, written in the core's log and in the results.
VERSION := $(shell sed -n 's/^\#define PUPAZZI_VERSION "\([^"]*\)".*/\1/p' src/game/game.h)
BUILD_ID ?= $(shell date +%Y%m%d)
CXXFLAGS += -DPUPAZZI_BUILD='"$(BUILD_ID)"'

ZIG ?= python3 -m ziglang
# glibc 2.28 as baseline: the console has 2.35, so there is room.
ARM32 := -target arm-linux-gnueabihf.2.28 -mcpu=cortex_a53
ARM64 := -target aarch64-linux-gnu.2.28 -mcpu=cortex_a53
PC64  := -target x86_64-linux-gnu.2.28

# The 32-bit build must take memset and memcpy from glibc (see above).
CHECK_ARM32 = @if command -v readelf >/dev/null 2>&1; then \
	  for f in memset memcpy; do \
	    readelf --dyn-syms -W $@ | grep -q " UND $$f@" || { echo "ERRORE: $@ non importa $$f da glibc"; rm -f $@; exit 1; }; \
	  done; fi

TESTS := build/native/test_lang build/native/test_sys build/native/test_netin build/native/test_raster build/native/test_aim \
         build/native/test_save build/native/test_rules build/native/test_maps build/native/test_boss build/native/test_menus build/native/test_tasks build/native/test_levels \
         build/native/test_luna_mostri build/native/test_luna_boss build/native/test_marte_mostri build/native/test_marte_boss \
         build/native/test_venere_mostri build/native/test_venere_boss build/native/test_mercurio_mostri build/native/test_mercurio_boss \
         build/native/test_giove_mostri build/native/test_giove_boss \
         build/native/test_blocchi build/native/test_contro build/native/test_saturno_mostri build/native/test_saturno_boss \
         build/native/test_urano_mostri build/native/test_urano_boss \
         build/native/test_nettuno_mostri build/native/test_nettuno_boss

.PHONY: all native tools tests console arm32 arm64 pc clang hosts-arm dist test test-gl test-audio test-net test-remote clean
all: native tools tests
native: build/native/pupazzi_libretro.so
tools: build/native/host
tests: $(TESTS)
console: arm32 arm64
arm32: build/arm32/pupazzi_libretro.so
arm64: build/arm64/pupazzi_libretro.so
pc: build/pc/pupazzi_libretro.so

# The headers each object and each test was built from (-MMD), written next to them.
-include $(shell find build -name '*.d' 2>/dev/null)

# $(1) folder, $(2) C++ compiler, $(3) linker, $(4) link options, $(5) final check
define TARGET
build/$(1)/%.o: src/%.cpp
	@mkdir -p $$(@D)
	$(2) $$(CXXFLAGS) -MMD -MP -c -o $$@ $$<
build/$(1)/maps_data.o: $$(GEN)
	@mkdir -p build/$(1)
	$(2) $$(CXXFLAGS) -MMD -MP -c -o $$@ $$<
build/$(1)/pupazzi_libretro.so: $$(patsubst src/%.cpp,build/$(1)/%.o,$$(SRC)) build/$(1)/maps_data.o
	$(3) -shared -o $$@ $$^ $(4) $$(LDLIBS)
	$(5)
endef

$(GEN): $(MAPS) tools/embed_maps.sh
	@mkdir -p build/gen
	sh tools/embed_maps.sh $(MAPS) > $@

$(eval $(call TARGET,native,$(CXX),$(CC),,))
$(eval $(call TARGET,arm32,$(ZIG) c++ $(ARM32),$(ZIG) cc $(ARM32),-s,$$(CHECK_ARM32)))
$(eval $(call TARGET,arm64,$(ZIG) c++ $(ARM64),$(ZIG) cc $(ARM64),-s,))
$(eval $(call TARGET,pc,$(ZIG) c++ $(PC64),$(ZIG) cc $(PC64),-s,))
# For tools/verifica: the core built by clang and the test frontend for the console's processors
# (run with qemu), to check that the game is the same with every compiler and on every processor.
$(eval $(call TARGET,clang,clang++,clang,,))
clang: build/clang/pupazzi_libretro.so
hosts-arm: build/arm32/host build/arm64/host
build/arm32/host: tools/host.cpp src/platform/libretro.h
	@mkdir -p build/arm32
	$(ZIG) c++ $(ARM32) -std=c++17 -O2 -w -Isrc -o $@ $< -ldl
build/arm64/host: tools/host.cpp src/platform/libretro.h
	@mkdir -p build/arm64
	$(ZIG) c++ $(ARM64) -std=c++17 -O2 -w -Isrc -o $@ $< -ldl

# Test frontend: loads the core like RetroArch (optionally with an OpenGL ES context from Mesa).
build/native/host: tools/host.cpp src/platform/libretro.h
	@mkdir -p build/native
	$(CXX) -std=c++17 -O2 -Wall -DHOST_GL -Isrc -o $@ $< -ldl

# The doctest runner (tests/test_main.cpp), built once and linked into every test program.
TEST_MAIN := build/native/test_main.o
$(TEST_MAIN): tests/test_main.cpp tests/test.h third_party/doctest/doctest.h
	@mkdir -p build/native
	$(CXX) $(TESTFLAGS) -c -o $@ $<

# The tests link the objects of the native core (0.12: until then each of them compiled the whole game again).
OBJ = $(patsubst src/%.cpp,build/native/%.o,$(1))
LINK_TEST = $(CXX) $(TESTFLAGS) -MMD -MP -MF $@.d -MT $@ -o $@ $< $(filter %.o,$^) -lm -lpthread

# The game without a frontend (no core.cpp, no network and no renderers).
GAME_SRC := $(filter-out src/platform/core.cpp src/engine/swr.cpp src/engine/glr.cpp src/net/net.cpp,$(SRC))
GAME_OBJ := $(call OBJ,$(GAME_SRC))
MAPS_OBJ := build/native/maps_data.o

# Aim; no way out of the zones of the maps (0.5.1: fixed checks, random players, targeted cases); the commands that reach the host
# of a LAN game (0.5.4: src/net/net.cpp, included by the test, without a network).
build/native/test_aim build/native/test_maps build/native/test_netin: build/native/%: tests/%.cpp $(GAME_OBJ) $(MAPS_OBJ) $(TEST_MAIN)
	$(LINK_TEST)

# With the software renderer too (--immagini writes the screens of the test):
#   rules   lives, maps from the start, rounds                         boss    the Giant Gladiator (--lotte whole fights with the bots)
#   tasks   zone tasks and mini-bosses (0.6)                           levels  hero levels, level cards, power-ups (0.6)
#   blocchi the blocks of the rings that slide (0.12)                  contro  two against two (0.15)
#   and for each planet its monsters and mini-bosses (_mostri) and its boss (_boss), each in a program of its own.
PLANET_TESTS := $(foreach p,luna marte venere mercurio giove saturno urano nettuno,test_$(p)_mostri test_$(p)_boss)
$(patsubst %,build/native/%,test_rules test_boss test_tasks test_levels test_blocchi test_contro $(PLANET_TESTS)): build/native/%: tests/%.cpp \
    $(GAME_OBJ) build/native/engine/swr.o $(MAPS_OBJ) $(TEST_MAIN)
	$(LINK_TEST)

# Menus (0.6): the nine planets of the map menu and the heroes still to unlock, with the campaign maps (until 0.12 with a planet more,
# made of copies of the Earth's, to try one that has maps but is closed: now every planet but Neptune has its own).
build/native/test_menus: tests/test_menus.cpp $(GAME_OBJ) build/native/engine/swr.o $(MAPS_OBJ) $(TEST_MAIN)
	$(LINK_TEST)

# Rasterizer: a closed room seen from inside, every pixel exactly once.
build/native/test_raster: tests/test_raster.cpp $(call OBJ,src/engine/swr.cpp src/engine/mesh.cpp src/engine/hud.cpp src/platform/plat.cpp) $(TEST_MAIN)
	$(LINK_TEST)

# Languages (0.5.3): texts, glyphs, line breaks.
build/native/test_lang: tests/test_lang.cpp \
    $(call OBJ,src/engine/lang.cpp src/engine/hud.cpp src/engine/ui.cpp src/game/save.cpp src/platform/plat.cpp) $(TEST_MAIN)
	$(LINK_TEST)

# Saves: only save.cpp (and plat.cpp for the log), in a temporary folder.
build/native/test_save: tests/test_save.cpp $(call OBJ,src/game/save.cpp src/platform/plat.cpp) $(TEST_MAIN)
	$(LINK_TEST)

# Battery and CPU (0.5.4) with a fake /sys and /proc.
build/native/test_sys: tests/test_sys.cpp $(call OBJ,src/platform/sysinfo.cpp) $(TEST_MAIN)
	$(LINK_TEST)

test: native tools tests
	python3 tools/make_lang.py --controlla
	./build/native/test_lang
	./build/native/test_sys
	./build/native/test_netin
	./build/native/test_raster 300
	./build/native/test_aim
	./build/native/test_save
	./build/native/test_rules
	./build/native/test_maps
	./build/native/test_boss
	./build/native/test_menus
	./build/native/test_tasks
	./build/native/test_levels
	./build/native/test_luna_mostri
	./build/native/test_luna_boss
	./build/native/test_marte_mostri
	./build/native/test_marte_boss
	./build/native/test_venere_mostri
	./build/native/test_venere_boss
	./build/native/test_mercurio_mostri
	./build/native/test_mercurio_boss
	./build/native/test_giove_mostri
	./build/native/test_giove_boss
	./build/native/test_blocchi
	./build/native/test_contro
	./build/native/test_saturno_mostri
	./build/native/test_saturno_boss
	./build/native/test_urano_mostri
	./build/native/test_urano_boss
	./build/native/test_nettuno_mostri
	./build/native/test_nettuno_boss
	./build/native/host build/native/pupazzi_libretro.so --frames 120 --quiet

# Sound tests: every effect and every tune in build/wav (levels, peaks, time per frame). The synthesizer
# with the sounds and tunes of every planet (engine/sounds/).
AUDIO_SRC := src/engine/audio.cpp $(sort $(wildcard src/engine/sounds/*.cpp))
build/native/test_audio: tests/test_audio.cpp $(call OBJ,$(AUDIO_SRC)) $(TEST_MAIN)
	$(LINK_TEST)

test-audio: build/native/test_audio
	@mkdir -p build/wav
	./build/native/test_audio build/wav

# GPU renderer tests on a software OpenGL ES: they need the Mesa libraries (usually already there).
test-gl: native tools
	sh tests/test_gl.sh

# LAN play: 2, 3 and 4 copies of the game playing together with UDP messages on the same machine
# (lost and late messages, consoles that leave or switch off, different version...): the games must
# stay the same frame by frame. A few minutes.
test-net: native tools
	sh tests/test_net.sh

# Remote controller (Remote RetroPad): messages from tools/remote_send.py to a running game, mixed with
# its own pads.
test-remote: native tools
	python3 tests/test_remote.py

# Folder ready for the console (to be copied into Roms/APPS) and core for the PC.
dist: console pc
	rm -rf dist
	mkdir -p dist/APPS/pupazzi/arm32 dist/APPS/pupazzi/arm64 dist/APPS/pupazzi/mappe/originali dist/APPS/Imgs dist/pc
	cp console/Pupazzi.sh dist/APPS/
	cp maps/LEGGIMI.txt dist/APPS/pupazzi/mappe/
	cp $(MAPS) dist/APPS/pupazzi/mappe/originali/
	cp console/pupazzi/run.sh dist/APPS/pupazzi/
	cp console/Imgs/Pupazzi.png dist/APPS/Imgs/
	cp build/arm32/pupazzi_libretro.so dist/APPS/pupazzi/arm32/
	cp build/arm64/pupazzi_libretro.so dist/APPS/pupazzi/arm64/
	cp build/pc/pupazzi_libretro.so dist/pc/
	echo "$(VERSION) build $(BUILD_ID)" > dist/APPS/pupazzi/VERSIONE

clean:
	rm -rf build dist

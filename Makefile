CXX ?= c++
PYTHON ?= python3
M68K := m68k-neogeo-elf
NG = $(shell pkg-config --variable=sharedir ngdevkit)
CFLAGS = -O2 -Wall -Wextra -Werror -m68000 $(shell pkg-config --cflags ngdevkit)
LDFLAGS = -Wl,--defsym=rom_NGH_ID=0x6a54,--defsym=rom_eye_catcher_mode=2 $(shell pkg-config --libs ngdevkit)
ROM_DIR ?= roms
export ROM_DIR
export AE_DIR
SRC := src/ae.c src/tour.c src/scenery.c src/objects.c src/route.c src/assets.S
ifneq ($(strip $(AE_DIR)),)
SRC := src/ae.c src/checks.c $(filter-out src/ae.c,$(SRC)) build/ae68k.s
CFLAGS += -DSIXTH_AE
endif

.PHONY: all cart test play verify verify-regions verify-mame capture
ifneq ($(wildcard $(ROM_DIR)/ffight.zip),)
all: game-cart
else
all: cart
endif
cart: build/p1.bin build/m1.bin tools/pack.py
	$(PYTHON) tools/pack.py
build:
	mkdir -p build
build/tiles: tools/tiles.cpp src/route.h src/objects.h | build
	$(CXX) -std=c++17 -Wall -Wextra -O3 -Isrc $< $$(pkg-config --cflags --libs libpng) -o $@
# Rebuild all chip inputs if any member disappears.
ifneq ($(words $(wildcard build/map.bin build/palettes.bin build/c1.bin build/c2.bin)),4)
.PHONY: build/assets.ok
endif
build/assets.ok: build/tiles art/west.png art/market.png art/congress.png art/east.png art/avenues.png
	build/tiles
	touch $@
# Regenerate when switching between the standalone and external AE configurations.
.PHONY: FORCE
FORCE:
build/ae68k.s: FORCE tools/ae68k.py | build
	$(PYTHON) tools/ae68k.py > $@.tmp && mv $@.tmp $@
build/sixth.elf: FORCE $(SRC) src/ae.h src/route.h src/objects.h build/assets.ok
	$(M68K)-gcc $(CFLAGS) $(SRC) $(LDFLAGS) -o $@
	$(M68K)-size $@
build/p1.bin: build/sixth.elf
	$(M68K)-objcopy -O binary $< $@
build/m1.bin: | build
	z80-neogeo-ihx-makebin -s 131072 "$(NG)/nullsound_driver.ihx" $@
build/route_test: tests/route_test.c src/route.c src/route.h | build
	$(CC) -Wall -Wextra -Werror -std=c11 -Isrc tests/route_test.c src/route.c -o $@
test: cart build/route_test
	build/route_test
	$(PYTHON) tests/check.py
verify: test
	./tests/goneo.sh
verify-regions: test
	@set -e; for region in us japan euro; do SIXTH_REGION=$$region ./tests/goneo.sh; done
verify-mame: test
	./tests/mame.sh
play: game-cart
	./Play.command
capture: test
	./tools/capture.sh
	./tools/contact.sh

# World program and data stay in ignored local output directories.
W := build/world
.PHONY: game-cart game-test game-verify game-scenes game-capture game-compare play-scenery
$(W): | build
	mkdir -p $@
$(W)/code.bin: game/inputs.py FORCE | $(W)
	$(PYTHON) game/inputs.py
$(W)/tiles: game/tiles.cpp | $(W)
	$(CXX) -std=c++17 -Wall -Wextra -O3 $< -o $@
$(W)/fix.bin: $(W)/tiles $(W)/code.bin
	$(W)/tiles
$(W)/menus-gen: game/menus.cpp tools/tiles.cpp src/route.h src/objects.h | $(W)
	$(CXX) -Isrc -std=c++17 -O3 $< $$(pkg-config --cflags --libs libpng) -o $@
$(W)/menus.ok: game/menus.lua game/menus.sh $(W)/code.bin
	./game/menus.sh
	touch $@
$(W)/screens.bin: $(W)/menus-gen $(W)/menus.ok
	$(W)/menus-gen
$(W)/audio/v.bin: game/sound.py game/sound.lua $(W)/code.bin
	$(PYTHON) game/sound.py
$(W)/sound.bin.z80: game/sound.s | $(W)
	z80-neogeo-ihx-sdasz80 -o $(W)/sound.rel $<
	z80-neogeo-ihx-sdldz80 -n -i $(W)/sound.ihx $(W)/sound.rel
	z80-neogeo-ihx-makebin -s 32768 $(W)/sound.ihx $@
$(W)/m1.bin: build/m1.bin $(W)/sound.bin.z80 $(W)/audio/v.bin game/m1.py
	$(PYTHON) game/m1.py
game-cart: build/assets.ok $(W)/fix.bin $(W)/screens.bin $(W)/m1.bin
	$(PYTHON) game/build.py
	$(PYTHON) game/check.py
game-test: game-cart
	./game/test.sh
game-scenes: game-cart
	./game/test.sh scenes
game-compare: game-cart
	./game/compare.sh
game-verify: game-test game-scenes game-compare game-route game-resume
	./game/mame.sh
game-capture: game-cart
	./game/capture.sh
play-scenery: cart
	./Play\ Scenery.command
.PHONY: game-route game-resume
game-route: game-cart
	TRANSITIONS=1 ./game/run.sh
game-resume: game-cart
	LONG=1 RESUME=1 FIGHTER=cody ./game/run.sh

# Host tools only. This target does not need a ROM, BIOS or cross compiler.
.PHONY: check source
check: build/route_test build/assets.ok $(W)/tiles $(W)/menus-gen
	build/route_test
	$(PYTHON) -m compileall -q game tests tools
	$(PYTHON) tests/host.py
source:
	$(PYTHON) tools/release.py

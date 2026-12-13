include make/common.mk

.DEFAULT_GOAL := all

N64PS3_HOST_MK := $(N64PS3_DIR)/make/n64ps3_host.mk
ifneq ($(wildcard $(N64PS3_HOST_MK)),)
include $(N64PS3_DIR)/make/n64ps3_host.mk
endif

HOST_CC ?= cc
PYTHON ?= python3
HOST_BUILD_DIR := $(BUILD_ROOT)/host
HOST_TARGET := $(HOST_BUILD_DIR)/$(SF64_HOST_TARGET)
HOST_ARWING_PROBE_TARGET := $(HOST_BUILD_DIR)/sf64_ps3_arwing_probe
HOST_ARWING_OBJECT := $(HOST_BUILD_DIR)/sf64_arwing.o
HOST_DISPLAY_OBJECT := $(HOST_BUILD_DIR)/sf64_display.o
HOST_TITLE_STARFIELD_OBJECT := $(HOST_BUILD_DIR)/sf64_title_starfield.o
HOST_ORIGINAL_STARFIELD_C := $(HOST_BUILD_DIR)/original_title_starfield.c
HOST_ORIGINAL_STARFIELD_OBJECT := $(HOST_BUILD_DIR)/original_title_starfield.o
HOST_ORIGINAL_TITLE_SOURCE_FILES := \
	$(SF64_SOURCE_DIR)/src/engine/fox_bg.c \
	$(SF64_SOURCE_DIR)/src/engine/fox_play.c \
	$(SF64_SOURCE_DIR)/src/libc_math64.c \
	$(SF64_SOURCE_DIR)/src/sys/sys_math.c \
	$(SF64_SOURCE_DIR)/src/sys/sys_memory.c
HOST_ORIGINAL_TITLE_CPPFLAGS := \
	-I$(SF64_ASSET_HEADERS) \
	-I$(SF64_SOURCE_DIR)/include \
	-I$(SF64_SOURCE_DIR) \
	-I$(SF64_SOURCE_DIR)/src \
	-D_LANGUAGE_C -D_MIPS_SZLONG=32
HOST_ORIGINAL_TITLE_CFLAGS ?= -std=gnu99 -O2 -ffunction-sections -fdata-sections -w
HOST_OBJECTS := $(patsubst src/%.c,$(HOST_BUILD_DIR)/%.o,$(SF64_COMMON_C_FILES))

HOST_N64PS3_OBJECTS := $(patsubst $(N64PS3_DIR)/%.c,$(HOST_BUILD_DIR)/n64ps3/%.o,$(N64PS3_C_FILES))
HOST_DEPENDENCIES := $(HOST_OBJECTS:.o=.d) $(HOST_N64PS3_OBJECTS:.o=.d)
HOST_DEPENDENCIES += $(HOST_TITLE_STARFIELD_OBJECT:.o=.d) $(HOST_ORIGINAL_STARFIELD_OBJECT:.o=.d)

HOST_CPPFLAGS := \
	$(addprefix -I,$(SF64_INCLUDE_DIRS)) \
	$(N64PS3_HOST_CPPFLAGS) \
	-DSF64_PS3_HOST=1

HOST_CFLAGS ?= -std=c99 -Wall -Wextra -Werror -pedantic -g
HOST_CFLAGS += -MMD -MP
HOST_LDFLAGS ?=
N64PS3_LDLIBS ?= -lm

include make/sf64_assets.mk

-include $(HOST_DEPENDENCIES)

.PHONY: all boot-probe arwing-probe option-probe controller-probe frame-raster check-n64ps3 check-original-title-source

all: check-n64ps3 $(HOST_TARGET)

boot-probe: $(HOST_BUILD_DIR)/sf64_boot_probe
	$<

$(HOST_BUILD_DIR)/ast_logo.c: $(SF64_ASSET_ROM) tools/extract_logo_bank.py tools/extract_title_bank.py
	$(PYTHON) -B tools/extract_logo_bank.py $< $@

$(HOST_BUILD_DIR)/ast_title.c: $(SF64_ASSET_ROM) tools/extract_title_bank.py
	@mkdir -p $(dir $@)
	$(PYTHON) -B tools/extract_title_bank.py $< $@

$(HOST_BUILD_DIR)/ast_great_fox.c: $(SF64_ASSET_ROM) tools/extract_great_fox_bank.py tools/extract_title_bank.py
	@mkdir -p $(dir $@)
	$(PYTHON) -B tools/extract_great_fox_bank.py $< $@

$(HOST_BUILD_DIR)/ast_arwing.c: $(SF64_ASSET_ROM) tools/extract_arwing_bank.py
	@mkdir -p $(dir $@)
	$(PYTHON) -B tools/extract_arwing_bank.py $< $@

$(HOST_BUILD_DIR)/original_opening.c: $(SF64_SOURCE_DIR)/src/overlays/ovl_menu/fox_title.c $(SF64_SOURCE_DIR)/src/overlays/ovl_menu/fox_map.c $(SF64_SOURCE_DIR)/src/engine/fox_std_lib.c tools/extract_opening_logic.py tools/extract_title_starfield_source.py
	@mkdir -p $(dir $@)
	$(PYTHON) -B tools/extract_opening_logic.py --source $(SF64_SOURCE_DIR) --output $@

$(HOST_BUILD_DIR)/sf64_boot_probe: tools/boot_probe.c src/sf64_boot.c src/sf64_display.c src/sf64_arwing.c $(HOST_BUILD_DIR)/ast_logo.c $(HOST_BUILD_DIR)/ast_title.c $(HOST_BUILD_DIR)/ast_great_fox.c $(HOST_BUILD_DIR)/original_opening.c $(HOST_TITLE_STARFIELD_OBJECT) $(HOST_ORIGINAL_STARFIELD_OBJECT) $(HOST_BUILD_DIR)/n64ps3/src/gfx/gfx_f3dex1.o
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

arwing-probe: check-n64ps3 $(HOST_ARWING_PROBE_TARGET)

frame-raster: check-n64ps3 $(HOST_BUILD_DIR)/sf64_frame_raster
	@printf '%s\n' "usage: $(HOST_BUILD_DIR)/sf64_frame_raster <space|takeoff|team> <frame> [out.png]"

$(HOST_BUILD_DIR)/sf64_frame_raster: tools/frame_raster.c src/sf64_boot.c src/sf64_display.c src/sf64_arwing.c src/sf64_takeoff.c $(HOST_BUILD_DIR)/ast_arwing.c $(HOST_BUILD_DIR)/ast_title.c $(HOST_BUILD_DIR)/ast_great_fox.c $(HOST_BUILD_DIR)/original_opening.c $(HOST_TITLE_STARFIELD_OBJECT) $(HOST_ORIGINAL_STARFIELD_OBJECT) $(HOST_BUILD_DIR)/n64ps3/src/gfx/gfx_f3dex1.o
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

controller-probe: $(HOST_BUILD_DIR)/sf64_controller_probe
	$<

option-probe: check-n64ps3 $(HOST_BUILD_DIR)/sf64_option_probe $(HOST_BUILD_DIR)/ast_option.bin
	$(HOST_BUILD_DIR)/sf64_option_probe $(HOST_BUILD_DIR)/ast_option.bin

$(HOST_BUILD_DIR)/ast_option.bin: $(SF64_ASSET_ROM) tools/extract_option_bank.py tools/extract_title_bank.py
	$(PYTHON) -B tools/extract_option_bank.py $(SF64_ASSET_ROM) $@

$(HOST_BUILD_DIR)/sf64_option_probe: tools/option_probe.c $(HOST_BUILD_DIR)/n64ps3/src/gfx/gfx_f3dex1.o
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

$(HOST_BUILD_DIR)/sf64_controller_probe: tools/controller_probe.c src/sf64_controller.c include/sf64_ps3/controller.h
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ tools/controller_probe.c src/sf64_controller.c

check-n64ps3:
	@if [ ! -d "$(N64PS3_DIR)" ]; then \
		printf '%s\n' "error: $(N64PS3_DIR) is missing."; \
		printf '%s\n' "setup: git submodule add https://github.com/TheMrIron2/n64ps3 $(N64PS3_DIR)"; \
		exit 2; \
	fi
	@if [ ! -d "$(N64PS3_DIR)/include" ]; then \
		printf '%s\n' "error: $(N64PS3_DIR) exists but has no include/ directory."; \
		printf '%s\n' "n64ps3 is not buildable/consumable by this smoke target yet."; \
		exit 2; \
	fi
	@if [ ! -f "$(N64PS3_HOST_MK)" ]; then \
		printf '%s\n' "error: $(N64PS3_HOST_MK) is missing."; \
		printf '%s\n' "update extern/n64ps3 to a revision with Makefile exports."; \
		exit 2; \
	fi

$(HOST_TARGET): $(HOST_OBJECTS) $(HOST_N64PS3_OBJECTS)
	$(HOST_CC) $(HOST_LDFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

$(HOST_ARWING_PROBE_TARGET): tools/arwing_probe.c $(HOST_ARWING_OBJECT) $(HOST_DISPLAY_OBJECT) $(HOST_TITLE_STARFIELD_OBJECT) $(HOST_ORIGINAL_STARFIELD_OBJECT) $(HOST_N64PS3_OBJECTS)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) $(HOST_LDFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

check-original-title-source:
	@if [ ! -f "$(SF64_SOURCE_DIR)/src/engine/fox_bg.c" ] || \
	   [ ! -f "$(SF64_SOURCE_DIR)/src/engine/fox_play.c" ] || \
	   [ ! -f "$(SF64_SOURCE_DIR)/src/libc_math64.c" ] || \
	   [ ! -f "$(SF64_SOURCE_DIR)/src/sys/sys_math.c" ] || \
	   [ ! -f "$(SF64_SOURCE_DIR)/src/sys/sys_memory.c" ]; then \
		printf '%s\n' "error: original SF64 source not found under $(SF64_SOURCE_DIR)."; \
		printf '%s\n' "restore game/ or set SF64_SOURCE_DIR to an SF64 source checkout."; \
		exit 2; \
	fi

$(HOST_TITLE_STARFIELD_OBJECT): src/sf64_title_starfield.c $(SF64_ASSET_STAMP) | check-original-title-source
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_ORIGINAL_TITLE_CPPFLAGS) $(HOST_ORIGINAL_TITLE_CFLAGS) -MMD -MP -c -o $@ $<

$(HOST_ORIGINAL_STARFIELD_C): $(HOST_ORIGINAL_TITLE_SOURCE_FILES) tools/extract_title_starfield_source.py | check-original-title-source
	@mkdir -p $(dir $@)
	$(PYTHON) -B tools/extract_title_starfield_source.py --sf64-source-dir $(SF64_SOURCE_DIR) --output $@

$(HOST_ORIGINAL_STARFIELD_OBJECT): $(HOST_ORIGINAL_STARFIELD_C) $(SF64_ASSET_STAMP)
	$(HOST_CC) $(HOST_ORIGINAL_TITLE_CPPFLAGS) -D__cosf=cosf -D__sinf=sinf $(HOST_ORIGINAL_TITLE_CFLAGS) -MMD -MP -c -o $@ $<

$(HOST_BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -c -o $@ $<

$(HOST_BUILD_DIR)/n64ps3/%.o: $(N64PS3_DIR)/%.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -c -o $@ $<

.PHONY: runtime-probe
runtime-probe: $(HOST_BUILD_DIR)/sf64_frame_clock_probe $(HOST_BUILD_DIR)/sf64_decoder_state_probe $(HOST_BUILD_DIR)/sf64_address_space_probe
	$(HOST_BUILD_DIR)/sf64_frame_clock_probe
	$(HOST_BUILD_DIR)/sf64_decoder_state_probe
	$(HOST_BUILD_DIR)/sf64_address_space_probe

$(HOST_BUILD_DIR)/sf64_frame_clock_probe: tools/frame_clock_probe.c src/sf64_frame_clock.c include/sf64_ps3/frame_clock.h
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ tools/frame_clock_probe.c src/sf64_frame_clock.c

$(HOST_BUILD_DIR)/sf64_decoder_state_probe: tools/decoder_state_probe.c src/sf64_address_space.c $(HOST_BUILD_DIR)/n64ps3/src/gfx/gfx_f3dex1.o
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ $^ $(N64PS3_LDLIBS)

$(HOST_BUILD_DIR)/sf64_address_space_probe: tools/address_space_probe.c src/sf64_address_space.c include/sf64_ps3/address_space.h
	$(HOST_CC) $(HOST_CPPFLAGS) $(HOST_CFLAGS) -o $@ tools/address_space_probe.c src/sf64_address_space.c

HOST_RELOC_DIR := $(HOST_BUILD_DIR)/game-reloc
HOST_RELOC_SOURCES := fox_edisplay fox_hud fox_shapes fox_wheels
HOST_RELOC_OBJECTS := $(addprefix $(HOST_RELOC_DIR)/,$(addsuffix .o,$(HOST_RELOC_SOURCES)))
HOST_RELOC_CPPFLAGS := -I$(HOST_RELOC_DIR)/include -Iinclude -I$(SF64_ASSET_HEADERS) \
    -I$(SF64_SOURCE_DIR)/include -I$(SF64_SOURCE_DIR) -I$(SF64_SOURCE_DIR)/src \
    -D_LANGUAGE_C -D_MIPS_SZLONG=32 -DAVOID_UB -DF3DEX_GBI -DSF64_PS3_TARGET=1 \
    -include sf64_ps3/game_types.h -include sf64_ps3/game_macros.h -include $(SF64_SOURCE_DIR)/src/psp/command_source.h

$(HOST_RELOC_DIR)/include/PR/gbi.h: $(SF64_SOURCE_DIR)/include/PR/gbi.h tools/prepare_game_headers.py
	$(PYTHON) -B tools/prepare_game_headers.py --source $(SF64_SOURCE_DIR) --output $(HOST_RELOC_DIR)/include

$(HOST_RELOC_DIR)/%.c: $(SF64_SOURCE_DIR)/src/engine/%.c tools/prepare_static_gfx.py
	$(PYTHON) -B tools/prepare_static_gfx.py --source $< --output $@

$(HOST_RELOC_DIR)/%.o: $(HOST_RELOC_DIR)/%.c include/sf64_ps3/game_macros.h $(HOST_RELOC_DIR)/include/PR/gbi.h $(SF64_ASSET_STAMP)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -std=gnu99 -w -Wno-error=incompatible-pointer-types -O1 -ffunction-sections -fdata-sections -c $< -o $@

$(HOST_RELOC_DIR)/reloc_probe: tools/game_gfx_reloc_probe.c src/sf64_address_space.c src/sf64_gfx_address.c src/sf64_gfx_reloc.c src/sf64_game_gfx_reloc.c $(HOST_RELOC_OBJECTS) $(HOST_BUILD_DIR)/n64ps3/src/gfx/gfx_f3dex1.o
	$(HOST_CC) $(HOST_CPPFLAGS) -std=c99 -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections -o $@ $^ -lm

.PHONY: game-reloc-probe
game-reloc-probe: $(HOST_RELOC_DIR)/reloc_probe $(HOST_RELOC_DIR)/gbi_dynamic_probe
	$(HOST_RELOC_DIR)/reloc_probe
	$(HOST_RELOC_DIR)/gbi_dynamic_probe

$(HOST_RELOC_DIR)/gbi_dynamic_probe: tools/game_gbi_dynamic_probe.c src/sf64_address_space.c src/sf64_gfx_address.c include/sf64_ps3/game_macros.h $(HOST_RELOC_DIR)/include/PR/gbi.h
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -std=gnu99 -ffreestanding -Wall -Wextra -Werror -o $@ tools/game_gbi_dynamic_probe.c src/sf64_address_space.c src/sf64_gfx_address.c

.PHONY: game-io-probe
game-io-probe: $(HOST_BUILD_DIR)/sf64_game_io_probe $(SF64_ASSET_ROM)
	$< $(SF64_ASSET_ROM)

$(HOST_BUILD_DIR)/sf64_game_io_probe: tools/game_io_probe.c src/sf64_game_io.c include/sf64_ps3/game_io.h include/sf64_ps3/game_types.h
	@mkdir -p $(dir $@)
	$(HOST_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -include sf64_ps3/game_types.h -std=gnu99 -ffreestanding -Wall -Wextra -Werror -pthread -o $@ tools/game_io_probe.c src/sf64_game_io.c

$(HOST_BUILD_DIR)/sf64_dma_expected.bin: $(SF64_ASSET_ROM) tools/generate_dma_expectations.py tools/extract_title_bank.py
	$(PYTHON) -B tools/generate_dma_expectations.py $< $@

$(HOST_BUILD_DIR)/sf64_game_dma_probe: tools/game_dma_probe.c src/sf64_game_dma.c src/sf64_game_io.c include/sf64_ps3/game_dma.h include/sf64_ps3/game_io.h
	@mkdir -p $(dir $@)
	$(HOST_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -include sf64_ps3/game_types.h -std=gnu99 -ffreestanding -Wall -Wextra -Werror -pthread -o $@ tools/game_dma_probe.c src/sf64_game_dma.c src/sf64_game_io.c

.PHONY: game-dma-probe
game-dma-probe: $(HOST_BUILD_DIR)/sf64_game_dma_probe $(HOST_BUILD_DIR)/sf64_dma_expected.bin
	$(HOST_BUILD_DIR)/sf64_game_dma_probe $(SF64_ASSET_ROM) $(HOST_BUILD_DIR)/sf64_dma_expected.bin

HOST_ENGINE_DIR := $(HOST_BUILD_DIR)/original-engine
HOST_ENGINE_INPUTS := $(HOST_ENGINE_DIR)/fox_game.o $(HOST_ENGINE_DIR)/fox_context.o \
    $(HOST_ENGINE_DIR)/fox_load.o $(HOST_ENGINE_DIR)/sys_math.o $(HOST_ENGINE_DIR)/sys_memory.o

$(HOST_ENGINE_DIR)/fox_load.c: $(SF64_SOURCE_DIR)/src/engine/fox_load.c tools/prepare_game_loader.py tools/extract_title_starfield_source.py
	$(PYTHON) -B tools/prepare_game_loader.py --source $< --output $@

$(HOST_ENGINE_DIR)/fox_load.o: $(HOST_ENGINE_DIR)/fox_load.c $(HOST_RELOC_DIR)/include/PR/gbi.h $(SF64_ASSET_STAMP)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -I$(SF64_SOURCE_DIR)/src/engine -std=gnu99 -w -O1 -ffunction-sections -fdata-sections -c $< -o $@

$(HOST_ENGINE_DIR)/fox_%.o: $(SF64_SOURCE_DIR)/src/engine/fox_%.c $(HOST_RELOC_DIR)/include/PR/gbi.h $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -std=gnu99 -w -Wno-error=incompatible-pointer-types -O1 -ffunction-sections -fdata-sections -c $< -o $@

$(HOST_ENGINE_DIR)/sys_%.o: $(SF64_SOURCE_DIR)/src/sys/sys_%.c $(HOST_RELOC_DIR)/include/PR/gbi.h $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -std=gnu99 -w -Wno-error=incompatible-pointer-types -O1 -ffunction-sections -fdata-sections -c $< -o $@

$(HOST_ENGINE_DIR)/initialize_probe: tools/game_initialize_probe.c src/sf64_game_io.c src/sf64_game_dma.c src/sf64_game_loader.c src/sf64_game_clock.c $(HOST_ENGINE_INPUTS)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -USF64_PS3_TARGET -D_POSIX_C_SOURCE=200809L -std=gnu99 -w -O1 -ffunction-sections -fdata-sections -pthread -Wl,--gc-sections -o $@ $^ -lm

.PHONY: game-initialize-probe
game-initialize-probe: $(HOST_ENGINE_DIR)/initialize_probe $(HOST_BUILD_DIR)/sf64_dma_expected.bin
	$(HOST_ENGINE_DIR)/initialize_probe $(SF64_ASSET_ROM) $(HOST_BUILD_DIR)/sf64_dma_expected.bin

$(HOST_ENGINE_DIR)/buffers.o: $(SF64_SOURCE_DIR)/src/buffers.c $(HOST_RELOC_DIR)/include/PR/gbi.h $(SF64_ASSET_STAMP)
	$(HOST_CC) $(HOST_RELOC_CPPFLAGS) -std=gnu99 -w -Wno-error=incompatible-pointer-types -O1 -ffunction-sections -fdata-sections -c $< -o $@

$(HOST_ENGINE_DIR)/initialize_probe: $(HOST_ENGINE_DIR)/sys_main.o $(HOST_ENGINE_DIR)/sys_matrix.o $(HOST_ENGINE_DIR)/fox_rcp.o $(HOST_ENGINE_DIR)/buffers.o $(HOST_RELOC_OBJECTS) src/sf64_game_frame.c src/sf64_address_space.c src/sf64_gfx_address.c src/sf64_gfx_reloc.c src/sf64_game_gfx_reloc.c

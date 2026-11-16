include make/ps3.mk

# Compile original engine code independently while its platform bindings develop.
GAME_BUILD_DIR := $(BUILD_ROOT)/game-objects
GAME_SOURCE_FILES := \
    src/engine/fox_game.c \
    src/engine/fox_play.c \
    src/engine/fox_context.c \
    src/engine/fox_load.c \
    src/engine/fox_col1.c \
    src/engine/fox_col2.c \
    src/engine/fox_display.c \
    src/engine/fox_std_lib.c \
    src/engine/fox_fade.c \
    src/engine/fox_save.c \
    src/sys/sys_lib.c \
    src/sys/sys_main.c \
    src/overlays/ovl_i1/fox_co.c \
    src/sys/sys_math.c \
    src/sys/sys_memory.c
# Compile the original shared engine sources used by the PSP port.
include $(SF64_SOURCE_DIR)/src/psp/sources.mk
GAME_STATIC_DL_SOURCES := src/engine/fox_edisplay.c src/engine/fox_hud.c \
    src/engine/fox_shapes.c src/engine/fox_wheels.c
GAME_SOURCE_FILES += $(filter-out $(GAME_STATIC_DL_SOURCES),$(filter src/engine/%,$(PSP_GAME_C_FILES)))
GAME_SOURCE_FILES := $(sort $(GAME_SOURCE_FILES))
GAME_OBJECTS := $(addprefix $(GAME_BUILD_DIR)/,$(GAME_SOURCE_FILES:.c=.o))
GAME_GBI_HEADER := $(GAME_BUILD_DIR)/include/PR/gbi.h
GAME_CPPFLAGS := -I$(GAME_BUILD_DIR)/include -Iinclude -I$(SF64_ASSET_HEADERS) -I$(SF64_SOURCE_DIR)/include \
    -I$(SF64_SOURCE_DIR) -I$(SF64_SOURCE_DIR)/src \
    -D_LANGUAGE_C -D_MIPS_SZLONG=32 -DAVOID_UB -DF3DEX_GBI -DSF64_PS3_TARGET=1 \
    -include sf64_ps3/game_types.h -include $(SF64_SOURCE_DIR)/src/psp/command_source.h

.PHONY: game-objects
game-objects: check-ps3-env $(GAME_BUILD_DIR)/abi.o $(GAME_BUILD_DIR)/address_space.o $(GAME_OBJECTS)
	@printf '%s\n' 'Engine subset compiled; four static display-list sources and the final game link remain outstanding.'

$(GAME_BUILD_DIR)/abi.o: tools/game_abi_probe.c include/sf64_ps3/game_types.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/src/sys/sys_lib.o: $(GAME_BUILD_DIR)/generated/sys_lib.c include/sf64_ps3/game_types.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/generated/sys_lib.c: $(SF64_SOURCE_DIR)/src/sys/sys_lib.c tools/prepare_game_sys_lib.py
	$(PYTHON) -B tools/prepare_game_sys_lib.py --source $< --output $@

$(GAME_BUILD_DIR)/%.o: $(SF64_SOURCE_DIR)/%.c include/sf64_ps3/game_types.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

-include $(GAME_OBJECTS:.o=.d) $(GAME_BUILD_DIR)/abi.d

$(GAME_GBI_HEADER): $(SF64_SOURCE_DIR)/include/PR/gbi.h tools/prepare_game_headers.py
	$(PYTHON) -B tools/prepare_game_headers.py --source $(SF64_SOURCE_DIR) --output $(GAME_BUILD_DIR)/include

PPU_LD ?= $(PS3DEV)/ppu/bin/ppu-ld
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_OBJECTS)
	$(PPU_LD) -r -o $@ $^

game-objects: $(GAME_BUILD_DIR)/game-engine.o

.PHONY: game-static-dl-objects
game-static-dl-objects: $(addprefix $(GAME_BUILD_DIR)/,$(GAME_STATIC_DL_SOURCES:.c=.o))

$(GAME_BUILD_DIR)/address_space.o: src/sf64_address_space.c include/sf64_ps3/address_space.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

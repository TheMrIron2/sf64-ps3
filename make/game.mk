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
GAME_SOURCE_FILES += $(filter src/engine/%,$(PSP_GAME_C_FILES))
GAME_SOURCE_FILES := $(sort $(GAME_SOURCE_FILES))
GAME_OBJECTS := $(addprefix $(GAME_BUILD_DIR)/,$(GAME_SOURCE_FILES:.c=.o))
GAME_GBI_HEADER := $(GAME_BUILD_DIR)/include/PR/gbi.h
GAME_CPPFLAGS := -I$(GAME_BUILD_DIR)/include -Iinclude -I$(SF64_ASSET_HEADERS) -I$(SF64_SOURCE_DIR)/include \
    -I$(SF64_SOURCE_DIR) -I$(SF64_SOURCE_DIR)/src \
    -D_LANGUAGE_C -D_MIPS_SZLONG=32 -DAVOID_UB -DF3DEX_GBI -DSF64_PS3_TARGET=1 \
    -include sf64_ps3/game_types.h -include sf64_ps3/game_macros.h -include $(SF64_SOURCE_DIR)/src/psp/command_source.h

.PHONY: game-objects
game-objects: check-ps3-env $(GAME_BUILD_DIR)/abi.o $(GAME_BUILD_DIR)/address_space.o $(GAME_OBJECTS)
	@printf '%s\n' 'Original engine objects compiled; final game link and platform integration remain outstanding.'

$(GAME_BUILD_DIR)/abi.o: tools/game_abi_probe.c include/sf64_ps3/game_types.h include/sf64_ps3/game_macros.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/src/engine/fox_load.o: $(GAME_BUILD_DIR)/generated/fox_load.c include/sf64_ps3/game_types.h include/sf64_ps3/game_macros.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -I$(SF64_SOURCE_DIR)/src/engine -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/generated/fox_load.c: $(SF64_SOURCE_DIR)/src/engine/fox_load.c tools/prepare_game_loader.py tools/extract_title_starfield_source.py
	$(PYTHON) -B tools/prepare_game_loader.py --source $< --output $@

$(GAME_BUILD_DIR)/src/sys/sys_lib.o: $(GAME_BUILD_DIR)/generated/sys_lib.c include/sf64_ps3/game_types.h include/sf64_ps3/game_macros.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/generated/sys_lib.c: $(SF64_SOURCE_DIR)/src/sys/sys_lib.c tools/prepare_game_sys_lib.py
	$(PYTHON) -B tools/prepare_game_sys_lib.py --source $< --output $@

$(addprefix $(GAME_BUILD_DIR)/,$(GAME_STATIC_DL_SOURCES:.c=.o)): $(GAME_BUILD_DIR)/%.o: $(GAME_BUILD_DIR)/generated/%.c include/sf64_ps3/game_types.h include/sf64_ps3/game_macros.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

$(GAME_BUILD_DIR)/generated/src/engine/%.c: $(SF64_SOURCE_DIR)/src/engine/%.c tools/prepare_static_gfx.py
	$(PYTHON) -B tools/prepare_static_gfx.py --source $< --output $@

$(GAME_BUILD_DIR)/%.o: $(SF64_SOURCE_DIR)/%.c include/sf64_ps3/game_types.h include/sf64_ps3/game_macros.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -O2 -w -ffunction-sections -fdata-sections -MMD -MP -c $< -o $@

-include $(GAME_OBJECTS:.o=.d) $(GAME_BUILD_DIR)/abi.d

$(GAME_GBI_HEADER): $(SF64_SOURCE_DIR)/include/PR/gbi.h tools/prepare_game_headers.py
	$(PYTHON) -B tools/prepare_game_headers.py --source $(SF64_SOURCE_DIR) --output $(GAME_BUILD_DIR)/include

PPU_LD ?= $(PS3DEV)/ppu/bin/ppu-ld
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_OBJECTS) $(GAME_BUILD_DIR)/address_space.o $(GAME_BUILD_DIR)/gfx_reloc.o $(GAME_BUILD_DIR)/gfx_address.o $(GAME_BUILD_DIR)/game_gfx_reloc.o
	$(PPU_LD) -r -o $@ $^

game-objects: $(GAME_BUILD_DIR)/game-engine.o

.PHONY: game-static-dl-objects
game-static-dl-objects: $(addprefix $(GAME_BUILD_DIR)/,$(GAME_STATIC_DL_SOURCES:.c=.o))

$(GAME_BUILD_DIR)/address_space.o: src/sf64_address_space.c include/sf64_ps3/address_space.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

$(GAME_BUILD_DIR)/gfx_reloc.o: src/sf64_gfx_reloc.c include/sf64_ps3/gfx_reloc.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/gfx_reloc.o

$(GAME_BUILD_DIR)/gfx_address.o: src/sf64_gfx_address.c include/sf64_ps3/gfx_address.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/gfx_address.o

$(GAME_BUILD_DIR)/game_gfx_reloc.o: src/sf64_game_gfx_reloc.c include/sf64_ps3/game_gfx_reloc.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/game_gfx_reloc.o

$(GAME_BUILD_DIR)/game_io.o: src/sf64_game_io.c include/sf64_ps3/game_io.h include/sf64_ps3/game_types.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -I$(PSL1GHT)/ppu/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -include sf64_ps3/game_types.h -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/game_io.o
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_BUILD_DIR)/game_io.o

$(GAME_BUILD_DIR)/game_dma.o: src/sf64_game_dma.c include/sf64_ps3/game_dma.h include/sf64_ps3/game_types.h
	@mkdir -p $(dir $@)
	$(PPU_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -I$(PSL1GHT)/ppu/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -include sf64_ps3/game_types.h -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/game_dma.o
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_BUILD_DIR)/game_dma.o

$(GAME_BUILD_DIR)/game_loader.o: src/sf64_game_loader.c include/sf64_ps3/game_loader.h include/sf64_ps3/game_dma.h
	$(PPU_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -I$(PSL1GHT)/ppu/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -include sf64_ps3/game_types.h -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

$(GAME_BUILD_DIR)/game_clock.o: src/sf64_game_clock.c include/sf64_ps3/game_types.h
	$(PPU_CC) -Iinclude -I$(SF64_SOURCE_DIR)/include -I$(PSL1GHT)/ppu/include -D_LANGUAGE_C -D_MIPS_SZLONG=32 -DSF64_PS3_TARGET=1 -include sf64_ps3/game_types.h -std=gnu99 -Wall -Wextra -Werror -O2 -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/game_loader.o $(GAME_BUILD_DIR)/game_clock.o
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_BUILD_DIR)/game_loader.o $(GAME_BUILD_DIR)/game_clock.o

GAME_INIT_ELF := $(GAME_BUILD_DIR)/sf64_game_init.elf
GAME_INIT_LINK_ELF := $(GAME_BUILD_DIR)/self/sf64_game_init.elf
GAME_INIT_SELF := $(GAME_BUILD_DIR)/sf64_game_init.self
GAME_INIT_OBJECTS := $(GAME_BUILD_DIR)/game_init_main.o \
    $(GAME_BUILD_DIR)/init/fox_game.o $(GAME_BUILD_DIR)/init/fox_context.o \
    $(GAME_BUILD_DIR)/init/fox_load.o $(GAME_BUILD_DIR)/init/sys_math.o \
    $(GAME_BUILD_DIR)/init/sys_memory.o $(GAME_BUILD_DIR)/game_io.o \
    $(GAME_BUILD_DIR)/game_dma.o $(GAME_BUILD_DIR)/game_loader.o $(GAME_BUILD_DIR)/game_clock.o

$(GAME_BUILD_DIR)/game_init_main.o: src/sf64_game_init_main.c include/sf64_ps3/game_types.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	$(PPU_CC) $(GAME_CPPFLAGS) -I$(PSL1GHT)/ppu/include -std=gnu99 -w -O2 -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_INIT_ELF): $(GAME_INIT_OBJECTS)
	$(PPU_CC) $(PS3_LDFLAGS) -O2 -flto -Wl,--gc-sections -o $@ $^ -lpthread -lsysutil -lrt -llv2 -lm

$(GAME_INIT_LINK_ELF): $(GAME_INIT_ELF)
	@mkdir -p $(dir $@)
	$(PPU_STRIP) $< -o $@
	$(SPRX_LINKER) $@

$(GAME_INIT_SELF): $(GAME_INIT_LINK_ELF)
	$(MAKE_SELF) $< $@

.PHONY: game-init-self
game-init-self: check-ps3-env check-self-tools $(GAME_INIT_SELF)
	@printf '%s\n' 'Built original Game_Initialize PS3 probe: $(GAME_INIT_SELF)'

$(GAME_BUILD_DIR)/init/fox_load.o: $(GAME_BUILD_DIR)/generated/fox_load.c $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -I$(SF64_SOURCE_DIR)/src/engine -std=gnu99 -w -O2 -flto -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_BUILD_DIR)/init/fox_%.o: $(SF64_SOURCE_DIR)/src/engine/fox_%.c $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -O2 -flto -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_BUILD_DIR)/init/sys_%.o: $(SF64_SOURCE_DIR)/src/sys/sys_%.c $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -O2 -flto -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_BUILD_DIR)/game_frame.o: src/sf64_game_frame.c include/sf64_ps3/game_frame.h $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -O2 -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_BUILD_DIR)/init/buffers.o: $(SF64_SOURCE_DIR)/src/buffers.c $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -O2 -flto -ffunction-sections -fdata-sections -c $< -o $@

$(GAME_BUILD_DIR)/init/fox_edisplay.o $(GAME_BUILD_DIR)/init/fox_hud.o $(GAME_BUILD_DIR)/init/fox_shapes.o $(GAME_BUILD_DIR)/init/fox_wheels.o: $(GAME_BUILD_DIR)/init/%.o: $(GAME_BUILD_DIR)/generated/src/engine/%.c $(GAME_GBI_HEADER) $(SF64_ASSET_STAMP)
	@mkdir -p $(dir $@)
	$(PPU_CC) $(GAME_CPPFLAGS) -std=gnu99 -w -O2 -flto -ffunction-sections -fdata-sections -c $< -o $@

game-objects: $(GAME_BUILD_DIR)/game_frame.o
$(GAME_BUILD_DIR)/game-engine.o: $(GAME_BUILD_DIR)/game_frame.o
GAME_INIT_OBJECTS += $(GAME_BUILD_DIR)/init/sys_main.o $(GAME_BUILD_DIR)/init/sys_matrix.o \
    $(GAME_BUILD_DIR)/init/fox_rcp.o $(GAME_BUILD_DIR)/init/buffers.o \
    $(GAME_BUILD_DIR)/init/fox_edisplay.o $(GAME_BUILD_DIR)/init/fox_hud.o \
    $(GAME_BUILD_DIR)/init/fox_shapes.o $(GAME_BUILD_DIR)/init/fox_wheels.o \
    $(GAME_BUILD_DIR)/game_frame.o $(GAME_BUILD_DIR)/address_space.o \
    $(GAME_BUILD_DIR)/gfx_reloc.o $(GAME_BUILD_DIR)/gfx_address.o $(GAME_BUILD_DIR)/game_gfx_reloc.o

$(GAME_INIT_ELF): $(GAME_INIT_OBJECTS)

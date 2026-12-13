include make/common.mk

.PHONY: runtime-probe host boot-probe arwing-probe option-probe controller-probe frame-raster title-tools ps3 ps3-self ps3-fake-self ps3-boot-self ps3-arwing-self ps3-arwing-nodepth-self ps3-arwing-static-self ps3-audio-tone-self clean

title-tools:
	@test -f game/tools/Torch/CMakeLists.txt || { \
		printf '%s\n' 'Initialize Torch: git submodule update --init game/tools/Torch'; exit 1; }
	cmake -S game/tools/Torch -B build/tools/torch -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_POLICY_VERSION_MINIMUM=3.5 -Wno-dev
	cmake --build build/tools/torch --parallel 4

host:
	$(MAKE) -f make/host.mk

boot-probe:
	$(MAKE) -f make/host.mk boot-probe

arwing-probe:
	$(MAKE) -f make/host.mk arwing-probe

runtime-probe:
	$(MAKE) -f make/host.mk runtime-probe

controller-probe:
	$(MAKE) -f make/host.mk controller-probe

option-probe:
	$(MAKE) -f make/host.mk option-probe

frame-raster:
	$(MAKE) -f make/host.mk frame-raster

ps3:
	$(MAKE) -f make/ps3.mk

ps3-self:
	$(MAKE) -f make/ps3.mk self

ps3-fake-self:
	$(MAKE) -f make/ps3.mk fake-self

ps3-boot-self:
	$(MAKE) -f make/ps3.mk self BUILD_ROOT=build/boot \
		SF64_PS3_TARGET=sf64_ps3_boot SF64_PS3_ARWING=1 SF64_PS3_BOOT=1

ps3-arwing-self:
	$(MAKE) -f make/ps3.mk self \
		BUILD_ROOT=build/arwing \
		SF64_PS3_TARGET=sf64_ps3_arwing \
		SF64_PS3_ARWING=1 \
		SF64_PS3_ARWING_ROM=baserom.us.rev1.z64

ps3-arwing-nodepth-self:
	$(MAKE) -f make/ps3.mk self \
		BUILD_ROOT=build/arwing-nodepth \
		SF64_PS3_TARGET=sf64_ps3_arwing_nodepth \
		SF64_PS3_ARWING=1 \
		SF64_PS3_ARWING_ROM=baserom.us.rev1.z64 \
		PS3_SHADER_CACHE_DIR=build/arwing/ps3/n64ps3/src/backends/ps3 \
		PS3_EXTRA_CPPFLAGS=-DN64PS3_RSX_DISABLE_DEPTH=1

ps3-arwing-static-self:
	$(MAKE) -f make/ps3.mk self \
		BUILD_ROOT=build/arwing-static \
		SF64_PS3_TARGET=sf64_ps3_arwing_static \
		SF64_PS3_ARWING=1 \
		SF64_PS3_ARWING_ROM=baserom.us.rev1.z64 \
		PS3_SHADER_CACHE_DIR=build/arwing/ps3/n64ps3/src/backends/ps3 \
		PS3_EXTRA_CPPFLAGS="-DSF64_PS3_STATIC_ARWING_POSE=1 -DN64PS3_RSX_TEXTURE_DIAGNOSTICS=1"

ps3-audio-tone-self:
	$(MAKE) -f make/ps3.mk self \
		BUILD_ROOT=build/audio-tone \
		SF64_PS3_TARGET=sf64_ps3_audio_tone \
		SF64_PS3_ARWING_ROM=baserom.us.rev1.z64 \
		PS3_EXTRA_CPPFLAGS=-DSF64_PS3_AUDIO_TONE=1

clean:
	rm -rf $(BUILD_ROOT)

.PHONY: ps3-game-objects
ps3-game-objects:
	$(MAKE) -f make/game.mk game-objects

.PHONY: game-reloc-probe
game-reloc-probe:
	$(MAKE) -f make/host.mk game-reloc-probe

.PHONY: game-io-probe
game-io-probe:
	$(MAKE) -f make/host.mk game-io-probe

.PHONY: game-dma-probe
game-dma-probe:
	$(MAKE) -f make/host.mk game-dma-probe

.PHONY: game-initialize-probe
game-initialize-probe:
	$(MAKE) -f make/host.mk game-initialize-probe

.PHONY: ps3-game-init-self
ps3-game-init-self:
	$(MAKE) -f make/game.mk game-init-self

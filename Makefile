DEVKITPRO ?= /opt/devkitpro
ARM := $(DEVKITPRO)/devkitARM/bin/arm-none-eabi-
CTR := $(DEVKITPRO)/libctru
TOOLS := $(DEVKITPRO)/tools/bin
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft -mword-relocations
SRC := $(wildcard source/*.cpp source/*/*.cpp)
RUNTIME_ART := $(addprefix assets/native/,body.metrics body.png heading.metrics heading.png record.png Manrope-OFL.txt)
OBJ := $(patsubst source/%.cpp,build/%.o,$(SRC))
INCLUDE := -Isource -Ithird_party/dr_libs
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -ffunction-sections -fdata-sections
.PHONY: all test
all: RetroMusic.3dsx

build/%.o: source/%.cpp Makefile
	@mkdir -p $(@D)
	$(ARM)g++ $(ARCH) $(CXXFLAGS) $(INCLUDE) -isystem $(CTR)/include -D__3DS__ -fno-exceptions -fno-rtti -MMD -MP -c $< -o $@

RetroMusic.elf: $(OBJ) tools/armv6k.specs
	$(ARM)g++ $(ARCH) -specs=tools/armv6k.specs $(OBJ) -L$(CTR)/lib -lcitro2d -lcitro3d -lctru -lm -o $@

RetroMusic.smdh: assets/branding/icon.png
	$(TOOLS)/smdhtool --create RetroMusic 'Midnight Edition | Offline MP3 player' PolloDEV $< $@

RetroMusic.3dsx: RetroMusic.elf RetroMusic.smdh tools/scrub_sdk_paths.py $(RUNTIME_ART)
	@mkdir -p build/romfs-beta
	cp $(RUNTIME_ART) build/romfs-beta/
	$(TOOLS)/3dsxtool $< $@ --smdh=RetroMusic.smdh --romfs=build/romfs-beta
	python3 tools/scrub_sdk_paths.py $@

test:
	python3 tests/host.py
	python3 tests/audio_matrix.py
	python3 tests/studio.py
	python3 tests/media.py
	python3 tests/state.py

-include $(OBJ:.o=.d)


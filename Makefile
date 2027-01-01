
TARGET := gtav_menu

OO  := $(OO_PS4_TOOLCHAIN)
SDK := $(GOLDHEN_SDK)

CXX := clang++
CC  := clang
LD  := ld.lld

BUILD := build
BIN   := bin

ELF := $(BUILD)/$(TARGET).elf
PRX := $(BIN)/$(TARGET).prx

COMMON := \
    --target=x86_64-pc-freebsd12-elf \
    -fPIC \
    -funwind-tables \
    -isysroot $(OO) \
    -isystem $(OO)/include \
    -I$(SDK)/include \
    -Isrc

CXXFLAGS := $(COMMON) \
    -isystem $(OO)/include/c++/v1 \
    -D_GNU_SOURCE \
    -std=c++20 \
    -fno-exceptions \
    -fno-rtti \
    -Wall \
    -Wextra \
    -O2

CFLAGS := $(COMMON) \
    -D_GNU_SOURCE \
    -std=c11 \
    -Wall \
    -Wextra \
    -O2

SDK_SOURCES := $(wildcard $(SDK)/source/*.c)

SDK_OBJECTS := $(patsubst $(SDK)/source/%.c,$(BUILD)/sdk_%.o,$(SDK_SOURCES))

CPP_SOURCES := $(wildcard src/*.cpp)

CPP_OBJECTS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(CPP_SOURCES))

OBJS := $(CPP_OBJECTS) $(SDK_OBJECTS)

.PHONY: all check test clean

.DEFAULT_GOAL := all

all: check $(PRX)

check:
	@test -n "$(OO)" || (echo "ERROR: OO_PS4_TOOLCHAIN missing"; exit 1)
	@test -n "$(SDK)" || (echo "ERROR: GOLDHEN_SDK missing"; exit 1)
	@test -d "$(OO)/include" || (echo "ERROR: OpenOrbis headers missing"; exit 1)
	@test -f "$(OO)/link.x" || (echo "ERROR: OpenOrbis linker script missing"; exit 1)
	@test -f "$(OO)/bin/linux/create-fself" || (echo "ERROR: create-fself missing"; exit 1)
	@test -d "$(SDK)/include" || (echo "ERROR: GoldHEN headers missing"; exit 1)
	@test -f "$(OO)/include/c++/v1/array" || (echo "ERROR: libc++ missing"; exit 1)
	@test -n "$(CPP_SOURCES)" || (echo "ERROR: No C++ source files"; exit 1)

$(BUILD):
	mkdir -p $(BUILD)

$(BIN):
	mkdir -p $(BIN)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/sdk_%.o: $(SDK)/source/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) | $(BUILD)
	$(LD) \
	    -m elf_x86_64 \
	    -pie \
	    --shared \
	    --eh-frame-hdr \
	    --script $(OO)/link.x \
	    -L$(OO)/lib \
	    $(OBJS) \
	    -lc \
	    -lc++ \
	    -lkernel \
	    -o $@

$(PRX): $(ELF) | $(BIN)
	$(OO)/bin/linux/create-fself \
	    -in=$(ELF) \
	    -out=$@ \
	    --lib=$@ \
	    --paid 0x3800000000000011

	@test -s "$@" || (echo "ERROR: PRX generation failed"; exit 1)

test: | $(BUILD)
	@if [ -f tests/model_test.cpp ]; then \
	    g++ -std=c++20 -Wall -Wextra -Isrc \
	        tests/model_test.cpp -o $(BUILD)/model_test && \
	    $(BUILD)/model_test; \
	else \
	    echo "No host tests found; skipping."; \
	fi

clean:
	rm -rf $(BUILD) $(BIN)

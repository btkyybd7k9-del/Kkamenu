
TARGET := gtav_menu

OO  := $(OO_PS4_TOOLCHAIN)
SDK := $(GOLDHEN_SDK)

CC  := clang-18
CXX := clang++-18
LD  := ld.lld-18
AR  := llvm-ar-18

BUILD := build
BIN   := bin

ELF  := $(BUILD)/$(TARGET).elf
OELF := $(BUILD)/$(TARGET).oelf
PRX  := $(BIN)/$(TARGET).prx

SDK_LIB := $(SDK)/libGoldHEN_Hook.a
SDK_CRT := $(SDK)/build/crtprx.o

CPP_SOURCES := $(wildcard src/*.cpp)
C_SOURCES   := $(wildcard src/*.c)

CPP_OBJECTS := $(patsubst src/%.cpp,$(BUILD)/%.o,$(CPP_SOURCES))
C_OBJECTS   := $(patsubst src/%.c,$(BUILD)/%.o,$(C_SOURCES))

OBJS := $(CPP_OBJECTS) $(C_OBJECTS)

COMMON_FLAGS := \
    --target=x86_64-pc-freebsd12-elf \
    -fPIC \
    -funwind-tables \
    -isysroot $(OO) \
    -isystem $(OO)/include \
    -I$(SDK)/include \
    -Isrc

CXXFLAGS := $(COMMON_FLAGS) \
    -isystem $(OO)/include/c++/v1 \
    -std=c++20 \
    -fno-exceptions \
    -fno-rtti \
    -Wall \
    -Wextra \
    -O2

CFLAGS := $(COMMON_FLAGS) \
    -std=c11 \
    -Wall \
    -Wextra \
    -O2

LDFLAGS := \
    -m elf_x86_64 \
    -pie \
    --script $(OO)/link.x \
    -e _init \
    --eh-frame-hdr \
    -L$(OO)/lib \
    -L$(SDK)

LIBS := \
    -lGoldHEN_Hook \
    -lSceLibcInternal \
    -lkernel \
    -lSceSysmodule

.PHONY: all check sdk test clean

.DEFAULT_GOAL := all

all: check $(PRX)

check:
	@test -n "$(OO)" || (echo "ERROR: OO_PS4_TOOLCHAIN missing"; exit 1)
	@test -n "$(SDK)" || (echo "ERROR: GOLDHEN_SDK missing"; exit 1)
	@test -f "$(OO)/link.x" || (echo "ERROR: link.x missing"; exit 1)
	@test -f "$(OO)/bin/linux/create-fself" || (echo "ERROR: create-fself missing"; exit 1)
	@test -f "$(OO)/include/c++/v1/array" || (echo "ERROR: libc++ array header missing"; exit 1)
	@test -f "$(SDK)/Makefile" || (echo "ERROR: GoldHEN SDK Makefile missing"; exit 1)
	@test -f "$(SDK)/include/GoldHEN.h" || (echo "ERROR: GoldHEN.h missing"; exit 1)
	@test -n "$(OBJS)" || (echo "ERROR: No source files in src/"; exit 1)

$(BUILD):
	mkdir -p $(BUILD)

$(BIN):
	mkdir -p $(BIN)

sdk: check
	$(MAKE) -C $(SDK) \
	    OO_PS4_TOOLCHAIN="$(OO)" \
	    CC="$(CC)" \
	    CCX="$(CXX)" \
	    LD="$(LD)" \
	    AR="$(AR)"

	@test -f "$(SDK_LIB)" || (echo "ERROR: GoldHEN static library missing"; exit 1)
	@test -f "$(SDK_CRT)" || (echo "ERROR: GoldHEN CRT missing"; exit 1)

$(BUILD)/%.o: src/%.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) sdk
	$(LD) $(LDFLAGS) \
	    $(SDK_CRT) \
	    $(OBJS) \
	    -o $(ELF) \
	    $(LIBS)

$(PRX): $(ELF) | $(BIN)
	$(OO)/bin/linux/create-fself \
	    -in=$(ELF) \
	    -out=$(OELF) \
	    --lib=$(abspath $(PRX)) \
	    --paid 0x3800000000000011

	@test -s "$(PRX)" || (echo "ERROR: PRX was not generated"; exit 1)

test: | $(BUILD)
	@if [ -f tests/model_test.cpp ]; then \
	    g++ -std=c++20 -Wall -Wextra -Isrc \
	        tests/model_test.cpp -o $(BUILD)/model_test && \
	    $(BUILD)/model_test; \
	else \
	    echo "No host model tests found; skipping."; \
	fi

clean:
	rm -rf $(BUILD) $(BIN)
	@if [ -f "$(SDK)/Makefile" ]; then \
	    $(MAKE) -C "$(SDK)" clean OO_PS4_TOOLCHAIN="$(OO)" || true; \
	fi

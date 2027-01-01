
PROJECT := gtav_menu

OO ?= $(OO_PS4_TOOLCHAIN)
GH_SDK ?= $(GOLDHEN_SDK)
GH_PLUGINS ?= third_party/GoldHEN_Plugins_Repository

CC := clang
CXX := clang++
LD := ld.lld

SRC_DIR := src
BUILD_DIR := build
COMMON_DIR := $(GH_PLUGINS)/common

TARGET_ELF := $(BUILD_DIR)/$(PROJECT).elf
TARGET_PRX := $(BUILD_DIR)/$(PROJECT).prx
TARGET_OELF := $(BUILD_DIR)/$(PROJECT).oelf

C_SOURCES := $(wildcard $(SRC_DIR)/*.c)
CPP_SOURCES := $(wildcard $(SRC_DIR)/*.cpp)

C_OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
CPP_OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CPP_SOURCES))

COMMON_OBJECT := $(BUILD_DIR)/plugin_common.o

OBJECTS := $(C_OBJECTS) $(CPP_OBJECTS) $(COMMON_OBJECT)

INCLUDES := \
	-I$(GH_SDK)/include \
	-I$(COMMON_DIR) \
	-I$(SRC_DIR)

COMMON_FLAGS := \
	--target=x86_64-pc-freebsd12-elf \
	-fPIC \
	-funwind-tables \
	-isysroot $(OO) \
	-isystem $(OO)/include \
	-D_GNU_SOURCE \
	-Wall \
	-Wextra \
	-O2

CFLAGS := $(COMMON_FLAGS) $(INCLUDES)

CXXFLAGS := $(COMMON_FLAGS) \
	$(INCLUDES) \
	-isystem $(OO)/include/c++/v1 \
	-std=c++20 \
	-fno-exceptions \
	-fno-rtti

LIBS := \
	-lSceLibcInternal \
	-lGoldHEN_Hook \
	-lkernel \
	-lSceSysmodule

LDFLAGS := \
	-m elf_x86_64 \
	-pie \
	--script $(OO)/link.x \
	-e _init \
	--eh-frame-hdr \
	-L$(OO)/lib \
	-L$(GH_SDK) \
	$(LIBS)

CREATE_FSELF := $(OO)/bin/linux/create-fself
CRT := $(GH_SDK)/build/crtprx.o

.PHONY: all clean check

.DEFAULT_GOAL := all

all: check $(TARGET_PRX) $(TARGET_OELF)

check:
	@test -n "$(OO)" || (echo "ERROR: OO_PS4_TOOLCHAIN is not set"; exit 1)
	@test -d "$(OO)/include" || (echo "ERROR: OpenOrbis headers missing"; exit 1)
	@test -d "$(GH_SDK)/include" || (echo "ERROR: GoldHEN SDK headers missing"; exit 1)
	@test -f "$(GH_PLUGINS)/common/plugin_common.h" || (echo "ERROR: plugin_common.h missing"; exit 1)
	@test -f "$(GH_PLUGINS)/common/plugin_common.c" || (echo "ERROR: plugin_common.c missing"; exit 1)
	@test -f "$(CRT)" || (echo "ERROR: GoldHEN crtprx.o missing"; exit 1)
	@test -f "$(CREATE_FSELF)" || (echo "ERROR: create-fself missing"; exit 1)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(COMMON_OBJECT): $(COMMON_DIR)/plugin_common.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET_ELF): $(OBJECTS) $(CRT)
	$(LD) $(CRT) $(OBJECTS) -o $@ $(LDFLAGS)

$(TARGET_OELF): $(TARGET_ELF)
	$(CREATE_FSELF) \
		-in=$(TARGET_ELF) \
		-out=$(TARGET_OELF) \
		--lib=$(TARGET_PRX) \
		--paid 0x3800000000000011

$(TARGET_PRX): $(TARGET_OELF)
	@test -f $@

clean:
	rm -rf $(BUILD_DIR)

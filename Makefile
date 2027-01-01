
TARGET := gtav_menu

OO  := $(OO_PS4_TOOLCHAIN)
SDK := $(GOLDHEN_SDK)

CXX := clang++
CC  := clang++

CXXSTD := -std=c++20

CPPFLAGS := \
    --target=x86_64-pc-freebsd12-elf \
    --sysroot=$(OO) \
    -isystem $(OO)/include \
    -isystem $(OO)/include/c++/v1 \
    -I$(SDK)/include \
    -Isrc

COMMON := -fPIC -funwind-tables

CXXFLAGS := $(COMMON) $(CXXSTD) \
    -fno-exceptions -fno-rtti \
    -Wall -Wextra

CFLAGS := $(COMMON) -std=c11 -Wall -Wextra

LDFLAGS := -m elf_x86_64 -pie --shared --eh-frame-hdr \
    -L$(OO)/lib

LIBS := -lc -lc++ -lkernel

SDK_OBJS := $(patsubst $(SDK)/source/%.c,build/sdk_%.o,$(wildcard $(SDK)/source/*.c))

OBJS := \
    build/Runtime.o \
    build/Platform.o \
    $(SDK_OBJS)

.PHONY: all clean test check

all: check bin/$(TARGET).prx

check:
	@test -n "$(OO)" || (echo "ERROR: OO_PS4_TOOLCHAIN is missing"; exit 1)
	@test -n "$(SDK)" || (echo "ERROR: GOLDHEN_SDK is missing"; exit 1)
	@test -d "$(OO)/include" || (echo "ERROR: OpenOrbis include directory missing"; exit 1)
	@test -d "$(SDK)/include" || (echo "ERROR: GoldHEN SDK include directory missing"; exit 1)

build:
	mkdir -p build

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

build/sdk_%.o: $(SDK)/source/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

bin:
	mkdir -p bin

bin/$(TARGET).prx: $(OBJS) | bin
	ld.lld $(LDFLAGS) $(OBJS) $(LIBS) -o build/$(TARGET).elf
	$(OO)/bin/linux/create-fself \
	    -in=build/$(TARGET).elf \
	    -out=$@ \
	    --lib=$(TARGET) \
	    --paid 0x3800000000000011

test: | build
	g++ -std=c++20 -Wall -Wextra -Isrc tests/model_test.cpp -o build/model_test
	./build/model_test

clean:
	rm -rf build bin

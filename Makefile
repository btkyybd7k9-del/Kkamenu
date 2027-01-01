TARGET := gtav_menu
OO  := $(OO_PS4_TOOLCHAIN)
SDK := $(GOLDHEN_SDK)
CXX := clang++
CC  := clang
COMMON := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -isysroot $(OO) \
          -isystem $(OO)/include -isystem $(OO)/include/c++/v1 -I$(SDK)/include -Isrc -c
CXXFLAGS := $(COMMON) -std=c++20 -fno-exceptions -fno-rtti -Wall -Wextra
CFLAGS   := $(COMMON) -std=c11
OBJS := build/Runtime.o build/Platform.o $(patsubst $(SDK)/source/%.c,build/sdk_%.o,$(wildcard $(SDK)/source/*.c))

all: bin/$(TARGET).prx
bin/$(TARGET).prx: $(OBJS)
	mkdir -p bin
	ld.lld -m elf_x86_64 -pie --shared --eh-frame-hdr -L$(OO)/lib $(OBJS) -lc -lc++ -lkernel -o build/$(TARGET).elf
	$(OO)/bin/linux/create-fself -in=build/$(TARGET).elf -out=build/$(TARGET).oelf --lib=$@ --paid 0x3800000000000011
build/%.o: src/%.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) $< -o $@
build/sdk_%.o: $(SDK)/source/%.c
	mkdir -p build
	$(CC) $(CFLAGS) $< -o $@
test:
	mkdir -p build
	g++ -std=c++20 -Wall -Wextra -Isrc tests/model_test.cpp -o build/model_test && ./build/model_test
.PHONY: all test

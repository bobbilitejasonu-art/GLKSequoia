KEXT_NAME := GLKSequoia
BUILD_DIR := build
KEXT_DIR  := $(BUILD_DIR)/$(KEXT_NAME).kext
KEXT_BIN  := $(KEXT_DIR)/Contents/MacOS/$(KEXT_NAME)

SDK       := $(shell xcrun --sdk macosx --show-sdk-path)
KH        := $(SDK)/System/Library/Frameworks/Kernel.framework/Headers
KPH       := $(SDK)/System/Library/Frameworks/Kernel.framework/PrivateHeaders

COMMON_FLAGS := -arch x86_64 -mmacosx-version-min=12.0 -isysroot $(SDK) \
	-I$(KH) -I$(KPH) \
	-DKERNEL -DKERNEL_PRIVATE -DDRIVER_PRIVATE -DAPPLE -DNeXT \
	-fno-builtin -fno-common -mkernel -fno-stack-protector -O2

CXXFLAGS := $(COMMON_FLAGS) -fapple-kext -std=c++17 -fno-rtti -fno-exceptions \
	-Wall -Wextra -Wno-unused-parameter

CFLAGS := $(COMMON_FLAGS) -Wall -Wextra

LDFLAGS := -arch x86_64 -mmacosx-version-min=12.0 -isysroot $(SDK) \
	-nostdlib -fapple-kext -Xlinker -kext \
	-lkmod -lkmodc++ -lcc_kext

.PHONY: all clean verify

all: $(KEXT_BIN)

$(BUILD_DIR):
	mkdir -p $(KEXT_DIR)/Contents/MacOS

$(BUILD_DIR)/GLKSequoia.o: src/GLKSequoia.cpp src/GLKSequoia.hpp src/GLKRegs.h | $(BUILD_DIR)
	xcrun clang++ $(CXXFLAGS) -c src/GLKSequoia.cpp -o $@

$(BUILD_DIR)/kmod_info.o: src/kmod_info.c | $(BUILD_DIR)
	xcrun clang $(CFLAGS) -c src/kmod_info.c -o $@

$(KEXT_BIN): $(BUILD_DIR)/GLKSequoia.o $(BUILD_DIR)/kmod_info.o Info.plist
	xcrun clang++ $(LDFLAGS) $(BUILD_DIR)/GLKSequoia.o $(BUILD_DIR)/kmod_info.o -o $@
	cp Info.plist $(KEXT_DIR)/Contents/Info.plist
	chmod 755 $@
	chmod 644 $(KEXT_DIR)/Contents/Info.plist
	codesign --force --sign - $(KEXT_DIR)

verify: $(KEXT_BIN)
	plutil -lint $(KEXT_DIR)/Contents/Info.plist
	file $(KEXT_BIN)
	otool -hv $(KEXT_BIN)
	nm -u $(KEXT_BIN)

clean:
	rm -rf $(BUILD_DIR)

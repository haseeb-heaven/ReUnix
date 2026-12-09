# ReUnix project code; not part of original Research Unix V7.

CC ?= clang
QEMU_MEM ?= 1024M
BUILD_DIR ?= build-make
CFLAGS ?= -O2
CPPFLAGS ?=
LDFLAGS ?=

override CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -Werror
override CPPFLAGS += -Iinclude -Itests/common
override CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_DARWIN_C_SOURCE=1
override CPPFLAGS += -DREUNIX_VERSION_FILE=\"$(CURDIR)/VERSION\"
override CPPFLAGS += -DREUNIX_SOURCE_ROOT=\"$(CURDIR)\"


VENDOR_TEST_SOURCES := \
	tests/common/test_harness.c \
	tests/vendor/sha256.c \
	tests/vendor/test_sha256.c \
	tests/vendor/test_v7_sources.c

VENDOR_TEST_OBJECTS := $(VENDOR_TEST_SOURCES:%.c=$(BUILD_DIR)/%.o)

REUNIX_VERSION := $(shell sed -n '1s/-[^-]*$$//p' VERSION)

.PHONY: all test clean x86-image x86-iso run-x86

all: $(BUILD_DIR)/vendor-tests $(BUILD_DIR)/reunix-info

x86-image:
	./tools/build-reunix-image.sh

x86-iso: x86-image
	./tools/build-reunix-iso.sh

run-x86: x86-image
	qemu-system-i386 -M pc -m 128M -rtc base=utc -drive file=build-x86/reunix-$(REUNIX_VERSION)-x86.img,format=raw,media=disk -vga std -display cocoa,zoom-to-fit=on -full-screen -serial stdio

$(BUILD_DIR)/vendor-tests: $(VENDOR_TEST_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/reunix-info: $(BUILD_DIR)/src/reunix_info.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

test: $(BUILD_DIR)/vendor-tests
	@mkdir -p $(BUILD_DIR)/tests
	$(BUILD_DIR)/vendor-tests

clean:
	rm -rf $(BUILD_DIR)

-include $(VENDOR_TEST_OBJECTS:.o=.d) $(BUILD_DIR)/src/reunix_info.d

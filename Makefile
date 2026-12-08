# ReUnix project code; not part of original Research Unix V7.

CC ?= clang
BUILD_DIR ?= build-make
CFLAGS ?= -O2
CPPFLAGS ?=
LDFLAGS ?=

override CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -Werror
override CPPFLAGS += -Igui/ude/include -Iinclude -Itests/ude
override CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_DARWIN_C_SOURCE=1
override CPPFLAGS += -DUDE_TEST_OUTPUT_DIR=\"$(CURDIR)/$(BUILD_DIR)/tests\"
override CPPFLAGS += -DREUNIX_VERSION_FILE=\"$(CURDIR)/VERSION\"
override CPPFLAGS += -DREUNIX_SOURCE_ROOT=\"$(CURDIR)\"

UDE_CORE_SOURCES := \
	gui/ude/apps.c \
	gui/ude/compositor.c \
	gui/ude/desktop.c \
	gui/ude/editor_window.c \
	gui/ude/fb.c \
	gui/ude/fileman.c \
	gui/ude/fileman_window.c \
	gui/ude/font.c \
	gui/ude/input.c \
	gui/ude/platform_host.c \
	gui/ude/terminal.c \
	gui/ude/terminal_window.c \
	gui/ude/theme.c \
	gui/ude/wm.c

UDE_CORE_OBJECTS := $(UDE_CORE_SOURCES:%.c=$(BUILD_DIR)/%.o)

UDE_TEST_SOURCES := \
	tests/ude/test_compositor.c \
	tests/ude/test_desktop.c \
	tests/ude/test_end_to_end.c \
	tests/ude/test_framebuffer.c \
	tests/ude/test_harness.c \
	tests/ude/test_main.c \
	tests/ude/test_platform.c \
	tests/ude/test_terminal.c \
	tests/ude/test_version.c \
	tests/ude/test_windows.c \
	tests/ude/test_wm.c

UDE_TEST_OBJECTS := $(UDE_TEST_SOURCES:%.c=$(BUILD_DIR)/%.o)

VENDOR_TEST_SOURCES := \
	tests/ude/test_harness.c \
	tests/vendor/sha256.c \
	tests/vendor/test_sha256.c \
	tests/vendor/test_v7_sources.c

VENDOR_TEST_OBJECTS := $(VENDOR_TEST_SOURCES:%.c=$(BUILD_DIR)/%.o)

.PHONY: all test clean x86-image run-x86

all: $(BUILD_DIR)/ude-tests $(BUILD_DIR)/vendor-tests $(BUILD_DIR)/reunix-info

x86-image:
	./tools/build-reunix-image.sh

run-x86: x86-image
	qemu-system-i386 -M pc -m 32M -drive file=build-x86/reunix-0.0.2-x86.img,format=raw,media=disk -vga std -display cocoa,zoom-to-fit=on -full-screen -serial stdio

$(BUILD_DIR)/ude-tests: $(UDE_CORE_OBJECTS) $(UDE_TEST_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(UDE_CORE_OBJECTS) $(UDE_TEST_OBJECTS)

$(BUILD_DIR)/vendor-tests: $(VENDOR_TEST_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/reunix-info: $(BUILD_DIR)/src/reunix_info.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

test: $(BUILD_DIR)/ude-tests $(BUILD_DIR)/vendor-tests
	@mkdir -p $(BUILD_DIR)/tests
	$(BUILD_DIR)/ude-tests all
	$(BUILD_DIR)/vendor-tests

clean:
	rm -rf $(BUILD_DIR)

-include $(UDE_CORE_OBJECTS:.o=.d) $(UDE_TEST_OBJECTS:.o=.d) \
	$(VENDOR_TEST_OBJECTS:.o=.d) $(BUILD_DIR)/src/reunix_info.d

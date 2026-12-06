# user-update-block -- two freestanding payloads: one puts the lock on, the
# other takes it off.
#
#   make                                        -> both .bin files
#   make UG_PATHS='/user/patch;/user/appmeta'   -> extra folders
#
# A bin loader on port 9090 takes the .bin: it is an ELF laid out by src/bin.ld
# at address 0 with nothing to relocate. It is linked with -s: a loader never
# looks at symbols, and the table was a quarter of the file.

CC ?= gcc
UG_PATHS ?= /user/patch

GCC_INCLUDE := $(shell $(CC) -print-file-name=include)
RUNTIME := src/ps4

SRCS := $(sort $(wildcard src/*.c)) \
        $(sort $(wildcard $(RUNTIME)/*.c))
HDRS := $(sort $(wildcard src/*.h)) \
        $(sort $(wildcard $(RUNTIME)/*.h)) \
        $(sort $(wildcard $(RUNTIME)/include/*.h)) \
        $(sort $(wildcard $(RUNTIME)/include/sys/*.h)) \
        $(sort $(wildcard $(RUNTIME)/include/ps4/*.h))

BUILD := build
BLOCK := $(BUILD)/user-update-block.bin
UNBLOCK := $(BUILD)/user-update-unblock.bin
SCRIPT := src/bin.ld

CFLAGS := -std=c99 -Os -Wall -Wextra \
          -ffreestanding -fno-stack-protector \
          -fno-asynchronous-unwind-tables -fno-unwind-tables -fPIE \
          -nostdinc -isystem $(GCC_INCLUDE) \
          -Isrc -I$(RUNTIME)/include -I$(RUNTIME) \
          -DUG_PATHS='"$(UG_PATHS)"' -DUG_BINLOADER=1

LDFLAGS := -nostdlib -nostartfiles -static \
           -Wl,-e,_start -Wl,--build-id=none -Wl,-s \
           -Wl,-T,$(SCRIPT) \
           -Wl,-z,max-page-size=0x1000 -Wl,-z,noexecstack \
           -Wl,--no-warn-rwx-segments

all: $(BLOCK) $(UNBLOCK)

$(BLOCK): $(SRCS) $(HDRS) $(SCRIPT)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DUG_MODE_LOCK=1 $(SRCS) $(LDFLAGS) -o $@
	@echo "==> $@ ($$(ls -lh $@ | awk '{print $$5}'))"

$(UNBLOCK): $(SRCS) $(HDRS) $(SCRIPT)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -DUG_MODE_UNLOCK=1 $(SRCS) $(LDFLAGS) -o $@
	@echo "==> $@ ($$(ls -lh $@ | awk '{print $$5}'))"

clean:
	rm -rf $(BUILD)

.PHONY: all clean

# minimum build [supplied]. Student code lives in kernel/ and user/prog/;
# nothing here needs editing. Every .c and .S under them is compiled
# automatically. Until HW5, programs (user/prog/ and user/lib/) are linked
# into the kernel image.
#
#   make                  build build/kernel.elf
#   make image            package build/minimum.img
#   make run              boot it in the minemu TUI
#   make test TEST=hw1/echo   run one public test
#   make test-all HW=hw1      run every test for a homework
#   make doctest              compile-check C docstring examples in headers/docs
#   make doctest-run          compile-check and execute runnable doctests in minemu
#   make clean

ARM_PREFIX ?= arm-none-eabi-
CC := $(ARM_PREFIX)gcc
MINEMU ?= minemu

BUILD ?= build
# A test build swaps in its own selftest() definition.
SELFTEST ?= lib/selftest.c

SOURCES := $(sort $(shell find platform kernel user -name '*.c' -o -name '*.S') \
	$(filter-out lib/selftest.c,$(shell find lib -name '*.c' -o -name '*.S')) \
	$(SELFTEST))
OBJECTS := $(patsubst %,$(BUILD)/obj/%.o,$(SOURCES))
DEPENDENCIES := $(OBJECTS:.o=.d)
ELF := $(BUILD)/kernel.elf
IMAGE := $(BUILD)/minimum.img
BOOT_ROM := bootloader/bootloader.bin

ARCH_FLAGS := -mcpu=cortex-a9 -marm -mfloat-abi=soft
CPPFLAGS := -Iinclude -Iuser/include
CFLAGS := $(ARCH_FLAGS) -std=c11 -ffreestanding -fno-builtin -fno-stack-protector \
	-fdata-sections -ffunction-sections -O1 -g -Wall -Wextra -Werror -MMD -MP
ASFLAGS := $(ARCH_FLAGS) -ffreestanding -MMD -MP
LDFLAGS := $(ARCH_FLAGS) -nostdlib -Wl,-T,platform/kernel.ld -Wl,--gc-sections \
	-Wl,-u,_start -Wl,-u,vectors -Wl,-Map,$(BUILD)/kernel.map
LIBGCC := $(shell $(CC) $(ARCH_FLAGS) -print-libgcc-file-name)

.PHONY: all image run test test-all doctest doctest-run clean

all: $(ELF)

image: $(IMAGE)

$(ELF): $(OBJECTS) platform/kernel.ld
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(OBJECTS) $(LIBGCC) -o $@

$(BUILD)/obj/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/obj/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/image.toml:
	@mkdir -p $(dir $@)
	printf 'kernel = "kernel.elf"\n' > $@

$(IMAGE): $(ELF) $(BUILD)/image.toml
	$(MINEMU) image $(BUILD)/image.toml --output $@

run: $(IMAGE)
	$(MINEMU) run $(IMAGE) --boot-rom $(BOOT_ROM)

# A test NAME under tests/HW/ is NAME.toml, plus NAME.c when it is a selftest.
# Selftest images are built separately, under build/tests/HW/NAME/.
test:
	@test -n "$(TEST)" || { echo "usage: make test TEST=hw1/NAME" >&2; exit 2; }
	@if [ -f tests/$(TEST).c ]; then \
	  $(MAKE) --no-print-directory BUILD=build/tests/$(TEST) SELFTEST=tests/$(TEST).c image; \
	else \
	  $(MAKE) --no-print-directory image; \
	fi
	$(MINEMU) test tests/$(TEST).toml

test-all:
	@test -n "$(HW)" || { echo "usage: make test-all HW=hw1" >&2; exit 2; }
	@status=0; for manifest in tests/$(HW)/*.toml; do \
	  name=$${manifest#tests/}; name=$${name%.toml}; \
	  printf '==> %s\n' "$$name"; \
	  $(MAKE) --no-print-directory -s test TEST=$$name || status=1; \
	done; exit $$status

doctest:
	python3 scripts/doctest.py --cc $(CC)

doctest-run:
	python3 scripts/doctest.py --cc $(CC) --minemu $(MINEMU) --run

clean:
	rm -rf build
	$(MAKE) -C bootloader clean

-include $(DEPENDENCIES)

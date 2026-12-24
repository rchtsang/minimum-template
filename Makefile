# minimum build [supplied]. Student code lives in kernel/ and user/prog/;
# nothing here needs editing. Every .c and .S under kernel/ is compiled into
# kernel.elf, and from HW5 every .c under user/prog/ is compiled as a
# standalone user-mode ELF packaged into build/minimum.img as a System ROM
# module.
#
#   make                  build build/kernel.elf and user ELFs
#   make image            package build/minimum.img
#   make run              boot it in the minemu TUI
#   make test TEST=hw5/as-unit  run one public test
#   make test-all HW=hw5        run every test for a homework
#   make doctest                compile-check C docstring examples in headers/docs
#   make doctest-run            compile-check and execute runnable doctests in minemu
#   make clean

ARM_PREFIX ?= arm-none-eabi-
CC := $(ARM_PREFIX)gcc
MINEMU ?= minemu

BUILD ?= build
# A test build swaps in its own selftest() definition and optional user modules.
SELFTEST ?= lib/selftest.c
EXTRA_USER_PROGS ?=

KERNEL_SOURCES := $(sort \
	$(shell find platform kernel -name '*.c' -o -name '*.S') \
	$(filter-out lib/selftest.c,$(shell find lib -name '*.c' -o -name '*.S')) \
	user/lib/syscalls.c user/lib/pthread.c \
	$(SELFTEST))
KERNEL_OBJECTS := $(patsubst %,$(BUILD)/obj/%.o,$(KERNEL_SOURCES))

USER_RUNTIME_SOURCES := user/lib/crt0.S user/lib/svc.S \
	user/lib/syscalls.c user/lib/pthread.c lib/util/string.c
USER_RUNTIME_OBJECTS := $(patsubst %,$(BUILD)/user/obj/%.o,$(USER_RUNTIME_SOURCES))
USER_PROG_SOURCES := $(sort $(shell find user/prog -name '*.c') $(EXTRA_USER_PROGS))
USER_PROG_OBJECTS := $(patsubst %,$(BUILD)/user/obj/%.o,$(USER_PROG_SOURCES))
USER_ELFS := $(foreach src,$(USER_PROG_SOURCES),$(BUILD)/user/$(basename $(notdir $(src))).elf)

DEPENDENCIES := $(KERNEL_OBJECTS:.o=.d) $(USER_RUNTIME_OBJECTS:.o=.d) $(USER_PROG_OBJECTS:.o=.d)
ELF := $(BUILD)/kernel.elf
IMAGE := $(BUILD)/minimum.img
SWAP := $(BUILD)/swap.img
FS_IMG := $(BUILD)/fs.img
BOOT_ROM := bootloader/bootloader.bin

ARCH_FLAGS := -mcpu=cortex-a9 -marm -mfloat-abi=soft
CPPFLAGS := -Iinclude -Iuser/include
CFLAGS := $(ARCH_FLAGS) -std=c11 -ffreestanding -fno-builtin -fno-stack-protector \
	-fdata-sections -ffunction-sections -O1 -g -Wall -Wextra -Werror -MMD -MP
ASFLAGS := $(ARCH_FLAGS) -ffreestanding -MMD -MP
LDFLAGS := $(ARCH_FLAGS) -nostdlib -Wl,-T,platform/kernel.ld -Wl,--gc-sections \
	-Wl,-u,_start -Wl,-u,vectors -Wl,-Map,$(BUILD)/kernel.map
USER_CPPFLAGS := $(CPPFLAGS) -DMINIMUM_USER_MODULE
USER_LDFLAGS := $(ARCH_FLAGS) -nostdlib -Wl,-T,user/linker/user.ld -Wl,--gc-sections \
	-Wl,-u,_start
LIBGCC := $(shell $(CC) $(ARCH_FLAGS) -print-libgcc-file-name)

.PHONY: all image run test test-all doctest doctest-run clean

all: $(ELF) $(USER_ELFS)

image: $(IMAGE) $(SWAP) $(FS_IMG)

$(ELF): $(KERNEL_OBJECTS) platform/kernel.ld
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $(KERNEL_OBJECTS) $(LIBGCC) -o $@

$(BUILD)/obj/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/obj/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/user/obj/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(USER_CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/user/obj/%.S.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(USER_CPPFLAGS) $(ASFLAGS) -c $< -o $@

define USER_PROG_RULE
$(BUILD)/user/$(basename $(notdir $(1))).elf: $(BUILD)/user/obj/$(1).o $(USER_RUNTIME_OBJECTS) user/linker/user.ld
	@mkdir -p $$(dir $$@)
	$(CC) $(USER_LDFLAGS) $$< $(USER_RUNTIME_OBJECTS) $(LIBGCC) -o $$@
endef
$(foreach src,$(USER_PROG_SOURCES),$(eval $(call USER_PROG_RULE,$(src))))

$(IMAGE): $(ELF) $(USER_ELFS)
	@mkdir -p $(dir $@)
	@{ \
	  printf 'kernel = "kernel.elf"\n'; \
	  for elf in $(USER_ELFS); do \
	    name=$${elf##*/}; name=$${name%.elf}; \
	    printf '\n[[modules]]\nname = "%s"\nelf = "user/%s.elf"\n' "$$name" "$$name"; \
	  done; \
	} > $(BUILD)/image.toml
	$(MINEMU) image $(BUILD)/image.toml --output $@

$(SWAP):
	@mkdir -p $(dir $@)
	dd if=/dev/zero of=$@ bs=4096 count=256 status=none

$(FS_IMG): scripts/mkfs.py
	@mkdir -p $(dir $@)
	python3 scripts/mkfs.py $@

run: $(IMAGE) $(SWAP) $(FS_IMG)
	$(MINEMU) run $(IMAGE) --boot-rom $(BOOT_ROM) --block0-media $(FS_IMG) --block1-media $(SWAP)

# A test NAME under tests/HW/ is NAME.toml, plus NAME.c when it is a selftest
# and optional NAME.progs listing extra user module sources (from HW5).
test:
	@test -n "$(TEST)" || { echo "usage: make test TEST=hw1/NAME" >&2; exit 2; }
	@progs=""; if [ -f tests/$(TEST).progs ]; then progs="$$(tr '\n' ' ' < tests/$(TEST).progs)"; fi; \
	if [ -f tests/$(TEST).c ]; then \
	  rm -f build/tests/$(TEST)/fs.img; \
	  $(MAKE) --no-print-directory BUILD=build/tests/$(TEST) SELFTEST=tests/$(TEST).c EXTRA_USER_PROGS="$$progs" image; \
	else \
	  rm -f $(FS_IMG); \
	  $(MAKE) --no-print-directory EXTRA_USER_PROGS="$$progs" image; \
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

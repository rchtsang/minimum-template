# Contract

This is what the supplied code and the tests rely on. Everything else about
your kernel is up to you. Each homework adds a section here; nothing in an
earlier section changes.

## Who owns what

| Path | Owner | Notes |
|---|---|---|
| `kernel/` | **you** | Your kernel. Add any files and subdirectories. |
| `bootloader/` | supplied | Boot ROM (`bootloader.bin`) |
| `platform/` | supplied | Startup, exception vectors, linker script, block driver, `panic` |
| `lib/` | supplied | Support code (`util/`), default `selftest()`, weak hook stubs (`stubs.c`) |
| `include/` | supplied | Every interface header, grouped by role (below) |
| `tests/` | supplied | Public tests |
| `Makefile`, `docs/` | supplied | |

New homework material arrives by `git pull upstream hwN`. Those updates never
change a file that already exists under `kernel/` (and weak default stubs live
in `lib/stubs.c` rather than `kernel/`), so they merge without conflicts as
long as you leave the supplied paths alone. If you need different behavior from
a supplied file, ask; don't edit it.

Headers are included by their layer:

| Include | Contents |
|---|---|
| `<platform/...>` | The machine, one header per device: `uart.h`, `intc.h` (interrupt controller), `systick.h`, `block.h`, `rng.h`, `trace.h`, plus `memmap.h` (physical map), `memory.h` (`pa_to_kva`), `mmu.h`, `trap.h`, `boot.h` |
| `<kernel/...>` | Kernel interfaces, e.g. `panic.h`. Each function is marked *[student]* (you implement it) or *[supplied]* |
| `<util/...>` | General helpers: `string.h` |

## Build

- `make` compiles every `.c` and `.S` under `kernel/`, plus the supplied code,
  into `build/kernel.elf`. Do not edit the `Makefile`.
- `make image` packages `build/minimum.img`; `make run` boots it in the minemu
  TUI.
- Code is C11, freestanding, built with `-Wall -Wextra -Werror`. There is no C
  library; use `<util/string.h>`.
- Each test has a budget of 2,000,000 instructions, of which booting takes
  about 50,000 plus roughly half an instruction per byte of your kernel's
  code, data, and zero-initialized data (`.bss`, which the Boot ROM clears on
  every boot). Large static arrays therefore cost boot time; a 64 KiB array
  costs about 25,000 instructions.
- `make test TEST=hw1/echo` runs one public test; `make test-all HW=hw1` runs
  them all.
- `make doctest` compile-checks the fenced C examples inside `include/` and
  `docs/`; `make doctest-run` also executes runnable (` ```c run `) header
  examples in `minemu` against your kernel.

## Boot and hooks

The platform calls two functions that you must define (the starter files
define them as panicking stubs):

| Hook | Called | Declared in |
|---|---|---|
| `kernel_main(boot_info)` | once at boot: SVC mode, MMU on, IRQs masked; must not return | `<kernel/main.h>` |
| `irq_handler()` | on every interrupt: SVC mode, IRQs masked, interrupted context already saved | `<kernel/irq.h>` |

`kernel_main` must call, in order: `console_init()`, `irq_enable_all()`,
`selftest()`, then start the shell. `selftest()` does nothing in a normal
build; a test build replaces it with a test (see below).

Any other exception (undefined instruction, SVC, abort) saves a
`struct trap_frame` (`<platform/trap.h>`) on the current SVC kernel stack and
by default is reported on the console as `panic: unexpected ...` and halts. So
does `panic()`, which also writes TRACE value `0xdead0000`. Later homeworks
override the weak `svc_handler`, `abort_handler`, and `sched_preempt_pending`
hooks.

## Tests

Each public test is `tests/hwN/NAME.toml`, run with `minemu test`:

- **Shell tests** boot your normal image, type into UART0 (`[[inputs]]`), and
  check what your kernel prints.
- **Selftests** also have a `tests/hwN/NAME.c` that defines `selftest()`. It
  is linked into a separate image (under `build/tests/`) in place of the
  default, and runs inside your kernel, using only the declared interfaces. It
  reports with `TEST_PASS(code)` (TRACE `0x2.......`) or `TEST_FAIL(code)`
  (`0xf.......`), and the manifest checks for the pass value.

A failing test prints every failed check plus the end of your UART output and
the trace values. The autograder runs these tests plus hidden tests of the
same two kinds.

## HW1: console and interrupts

**Interfaces you implement:** `<kernel/console.h>` (`console_init`,
`console_putc`, `console_write`, `console_getc`, `console_read`, `console_irq`)
and `irq_handler`.

- Output to UART0 is polled.
- Input is interrupt-driven: `irq_handler` claims each pending source, calls
  `console_irq()` for UART0, and writes EOI, until CLAIM reports
  `IRQ_NONE`. `console_irq()` moves received bytes into a ring buffer
  of at least 64 bytes, `console_getc()` takes one byte out in order (waiting
  while the buffer is empty), and `console_read(buf, len)` waits for at least
  one byte (if `len > 0`) and drains up to `len` buffered bytes without
  blocking further.

**Shell behavior the tests check:**

| Behavior | Requirement |
|---|---|
| Prompt | `msh> ` (with a trailing space), printed at startup and after each command |
| Echo | Every accepted input character is echoed |
| Enter | `\r` or `\n` ends the line and prints `\n` |
| Backspace | DEL (`0x7f`) or BS (`0x08`) removes the last character and prints `\b \b`; ignored on an empty line |
| Line length | At least 127 characters; further characters are ignored (not echoed) |
| Words | A line is split into words at runs of spaces |
| Empty line | Prints a new prompt |
| `echo ARGS...` | Prints the words after `echo`, separated by single spaces, then `\n` |
| `help` | Lists the commands |
| Unknown command | Prints `NAME: command not found\n`, where `NAME` is the first word |

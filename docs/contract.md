# Contract

This is what the supplied code and the tests rely on. Everything else about
your kernel is up to you. Each homework adds a section here; nothing in an
earlier section changes.

## Who owns what

| Path | Owner | Notes |
|---|---|---|
| `kernel/` | **you** | Your kernel. Add any files and subdirectories. |
| `user/prog/` | **you** | Your programs (from HW2). |
| `user/include/`, `user/lib/` | supplied | The program API and its library (from HW2) |
| `bootloader/` | supplied | Boot ROM (`bootloader.bin`) |
| `platform/` | supplied | Startup, exception vectors, linker script, block driver, `panic` |
| `lib/` | supplied | Support code (`util/`), default `selftest()` |
| `include/` | supplied | Every interface header, grouped by role (below) |
| `tests/` | supplied | Public tests |
| `Makefile`, `docs/` | supplied | |

New homework material arrives by `git pull upstream hwN`. Those updates only
ever **add** files under `kernel/` and `user/prog/` (starter skeletons and
stubs, named so they won't collide with yours, e.g. `kernel/hw2_stubs.c`) and
never change a file that already exists there, so they merge without conflicts as long as you
leave the supplied paths alone. If you need different behavior from a
supplied file, ask; don't edit it.

Headers are included by their layer:

| Include | Contents |
|---|---|
| `<platform/...>` | The machine, one header per device: `uart.h`, `intc.h` (interrupt controller), `systick.h`, `block.h`, `rng.h`, `trace.h`, plus `memmap.h` (physical map), `memory.h` (`pa_to_kva`), `mmu.h`, `trap.h`, `boot.h` |
| `<kernel/...>` | Kernel interfaces, e.g. `panic.h`. Each function is marked *[student]* (you implement it) or *[supplied]* |
| `<util/...>` | General helpers: `string.h` |

## Build

- `make` compiles every `.c` and `.S` under `kernel/` and `user/`, plus the
  supplied code, into `build/kernel.elf`. Do not edit the `Makefile`.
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

## Boot and hooks

The platform calls two functions that you must define (the starter files
define them as panicking stubs):

| Hook | Called | Declared in |
|---|---|---|
| `kernel_main(boot_info)` | once at boot: SVC mode, MMU on, IRQs masked; must not return | `<kernel/main.h>` |
| `irq_handler()` | on every interrupt: SVC mode, IRQs masked, interrupted context already saved | `<kernel/irq.h>` |

`kernel_main` must call, in order: `console_init()`, `irq_enable_all()`,
`proc_init()` (from HW2), `selftest()`, then start the shell. `selftest()`
does nothing in a normal build; a test build replaces it with a test (see below).

Any other exception (undefined instruction, SVC, abort) is reported on the
console as `panic: unexpected ...` and halts. So does `panic()`, which also
writes TRACE value `0xdead0000`.

## Tests

Each public test is `tests/hwN/NAME.toml`, run with `minemu test`:

- **Shell tests** boot your normal image, type into UART0 (`[[inputs]]`), and
  check what your kernel prints.
- **Selftests** also have a `tests/hwN/NAME.c` that defines `selftest()` (and
  may define test programs). It is linked into a separate image (under
  `build/tests/`) in place of the default, and runs inside your kernel, using
  only the declared interfaces. From HW2 it runs as process 1 and drives your
  kernel through the program API. It
  reports with `TEST_PASS(code)` (TRACE `0x2.......`) or `TEST_FAIL(code)`
  (`0xf.......`), and the manifest checks for the pass value.

A failing test prints every failed check plus the end of your UART output and
the trace values. The autograder runs these tests plus hidden tests of the
same two kinds.

## HW1: console and interrupts

**Interfaces you implement:** `<kernel/console.h>` (`console_init`,
`console_putc`, `console_write`, `console_getc`, `console_irq`) and
`irq_handler`.

- Output to UART0 is polled.
- Input is interrupt-driven: `irq_handler` claims each pending source, calls
  `console_irq()` for UART0, and writes EOI, until CLAIM reports
  `IRQ_NONE`. `console_irq()` moves received bytes into a ring buffer
  of at least 64 bytes, and `console_getc()` takes them out in order, waiting
  while the buffer is empty.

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

## HW2: system calls and processes

**Interfaces you implement:**

- `<kernel/syscall.h>`: `syscall_dispatch` and the `copy_*_user` helpers.
- `<kernel/proc.h>`: `proc_init`, `proc_spawn`, `proc_exit`, `proc_waitpid`,
  `proc_current_pid`.
- `<kernel/sched.h>`: `sched_yield`.
- The HW1 `console_getc()` must now yield to other ready processes while it
  waits.

**Supplied:**

- `<kernel/context.h>`: `context_switch` and `context_init`.
- `<kernel/kstack.h>`: a pool of 8 KiB kernel stacks
  (`kstack_alloc`/`kstack_free`).
- `<kernel/program.h>`: the program registry.
- The program library in `user/lib/`, which calls your `syscall_dispatch`.

**Programs** live in `user/prog/` and register with `PROGRAM(name, main)`,
where `main` is `int main(int argc, char *argv[])`. They may use only the
program API (`<unistd.h>`, `<spawn.h>`, `<sys/wait.h>`, `<errno.h>`) and
`<util/string.h>`, never kernel internals. That is what lets the same
programs run as user processes from HW5. Until then they run as kernel-mode
processes inside your kernel.

**System calls** (numbers in `<uapi/syscall.h>`; every call returns a negative
errno on failure):

| Call | Requirement |
|---|---|
| `write(fd, buf, len)` | fds 1 and 2 write to the console and return `len`; other fds return `-EBADF` |
| `read(fd, buf, len)` | fd 0 waits for console input and returns 1 to `len` bytes; other fds return `-EBADF` |
| `spawn(name, argv)` | Creates a child running the program, with a copy of `argv` (`argv` may be `NULL`: the child gets `{name, NULL}`). Errors: `-ENOENT`, `-EAGAIN` (16 processes including zombies and process 1), `-E2BIG` |
| `exit(status)` | Ends the caller. Returning from `main` does the same. |
| `waitpid(pid, &status, 0)` | Waits for and reaps a child (`pid -1`: any child); returns its pid and stores its exit status. Error: `-ECHILD` if no matching child |
| `getpid()` | The boot thread is process 1; children get 2, 3, ... |
| `yield()` | Lets other ready processes run |

**Scheduling** is cooperative and first-in, first-out. `spawn` puts the child
at the tail of the ready queue and returns without switching. `yield` (and a
waiting `waitpid` or `read`) moves the caller to the tail and runs the head.
When a process exits, its children are re-parented to process 1.

**Shell:** `run NAME ARGS...` spawns `NAME` with `argv = {NAME, ARGS..., NULL}`
and waits for it.

| Case | Prints |
|---|---|
| No such program | `run: NAME: no such program\n` |
| Exit status not 0 | `NAME: exit status N\n` |
| Exit status 0 | nothing extra |


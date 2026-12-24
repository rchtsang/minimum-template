# Contract

This is what the supplied code and the tests rely on. Everything else about
your kernel is up to you. Each homework adds a section here; nothing in an
earlier section changes.

## Who owns what

| Path | Owner | Notes |
|---|---|---|
| `kernel/` | **you** | Your kernel. Add any files and subdirectories. |
| `user/prog/` | **you** | Your programs (from HW2), including `msh`. |
| `user/include/`, `user/lib/` | supplied | The program API and its library (from HW2) |
| `bootloader/` | supplied | Boot ROM (`bootloader.bin`) |
| `platform/` | supplied | Startup, exception vectors, linker script, block driver, `panic` |
| `lib/` | supplied | Support code (`util/`), default `selftest()`, weak hook stubs (`stubs.c`) |
| `include/` | supplied | Every interface header, grouped by role (below) |
| `tests/` | supplied | Public tests |
| `Makefile`, `docs/` | supplied | |

New homework material arrives by `git pull upstream hwN`. Those updates never
change a file that already exists under `kernel/` or `user/prog/` (and weak
default stubs live in `lib/stubs.c` rather than `kernel/`), so they merge
without conflicts as long as you leave the supplied paths alone. If you need
different behavior from a supplied file, ask; don't edit it.

Headers are included by their layer:

| Include | Contents |
|---|---|
| `<platform/...>` | The machine, one header per device: `uart.h`, `intc.h` (interrupt controller), `systick.h`, `block.h`, `rng.h`, `trace.h`, plus `memmap.h` (physical map & high-half bases), `memory.h` (`pa_to_kva`), `mmu.h`, `trap.h`, `boot.h` |
| `<kernel/...>` | Kernel interfaces, e.g. `panic.h`, `task.h`. Each function is marked *[student]* (you implement it) or *[supplied]* |
| `<util/...>` | General helpers: `string.h` |
| `<uapi/...>` | ABI shared between kernel and programs: `syscall.h`, `errno.h`, `limits.h`, `types.h` |

## Build

- `make` compiles every `.c` and `.S` under `kernel/` and `user/`, plus the
  supplied code, into `build/kernel.elf`. Do not edit the `Makefile`.
- `make image` packages `build/minimum.img`; `make run` boots it in the minemu
  TUI.
- Code is C11, freestanding, built with `-Wall -Wextra -Werror`. There is no C
  library; use `<util/string.h>`.
- Each test has a budget of 2,000,000 instructions, of which booting takes
  about 60,000 plus roughly half an instruction per byte of your kernel's
  code, data, and zero-initialized data (`.bss`, which the Boot ROM clears on
  every boot). Large static arrays therefore cost boot time; a 64 KiB array
  costs about 25,000 instructions.
- `make test TEST=hw1/echo` runs one public test; `make test-all HW=hw1` runs
  them all.
- `make doctest` compile-checks the fenced C examples inside `include/` and
  `docs/`; `make doctest-run` also executes runnable (` ```c run `) header
  examples in `minemu` against your kernel.

## Boot and hooks

The platform calls two functions that you must define (weak panicking defaults
live in `lib/stubs.c`):

| Hook | Called | Declared in |
|---|---|---|
| `kernel_main(boot_info)` | once at boot: SVC mode, MMU on, IRQs masked; must not return | `<kernel/main.h>` |
| `irq_handler()` | on every interrupt: SVC mode, IRQs masked, interrupted context already saved | `<kernel/irq.h>` |

`kernel_main` must call, in order: `console_init()`, `irq_enable_all()`,
`task_init()` (from HW2), `timer_init()` (from HW3), `selftest()`, then start
the shell (in HW1 directly; from HW2 by spawning `"msh"` and reaping children
in an init loop). `selftest()` does nothing in a normal build; a test build
replaces it with a test (see below).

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
- **Selftests** also have a `tests/hwN/NAME.c` that defines `selftest()` (and
  may define test programs). It is linked into a separate image (under
  `build/tests/`) in place of the default, and runs inside your kernel, using
  only the declared interfaces. Kernel selftests report via `<kernel/selftest.h>`
  (`TEST_PASS`/`TEST_FAIL`); program-API tests report via `<test.h>`
  (`USER_TEST_PASS`/`USER_TEST_FAIL`, backed by `SYS_TRACE`). Both emit TRACE
  `0x2.......` (pass) or `0xf.......` (fail).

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

## HW2: system calls and unified tasks

**Interfaces you implement:**

- `<kernel/syscall.h>`: `syscall_dispatch` (fixed 4-word register convention
  matching ARM `svc #0` from HW5).
- `<kernel/uaccess.h>`: dedicated user-memory copy module (`copy_from_user`,
  `copy_to_user`, `copy_string_from_user`), kept separate from `syscall.c` so
  HW5 only upgrades `uaccess.c` for page-table validation.
- `<kernel/task.h>`: `task_init`, `task_spawn`, `task_exit`, `task_waitpid`,
  `task_current_pid`.
- `<kernel/sched.h>`: `sched_yield`.
- The HW1 `console_getc()` / `console_read()` must now yield to other ready
  tasks while waiting.

**Supplied:**

- `<kernel/context.h>`: `context_switch` and `context_init` (including banked
  user `sp`/`lr`).
- `<kernel/kstack.h>`: a pool of 8 KiB kernel stacks
  (`kstack_alloc`/`kstack_free`).
- `<kernel/program.h>`: the program registry.
- The program library in `user/lib/`, which calls your `syscall_dispatch`.

**Unified task model:** Design a single `struct task` table (`TASK_MAX = 32`
slots) where every schedulable entity is a task. Later homeworks reuse the same
table for internal kernel threads (HW3) and POSIX-style user threads sharing a
process's `tgid`, file table, and address space (HW4–HW5).

**Programs** live in `user/prog/` and register with `PROGRAM(name, main)`,
where `main` is `int main(int argc, char *argv[])`. They may use only the
program API (`<unistd.h>`, `<spawn.h>`, `<sys/wait.h>`, `<errno.h>`, `<test.h>`)
and `<util/string.h>`, never kernel internals. That is what lets the same
programs run as user processes from HW5. Until then they run linked inside your
kernel image.

**System calls** (numbers in `<uapi/syscall.h>`; every call returns a negative
errno on failure):

| Call | Requirement |
|---|---|
| `write(fd, buf, len)` | fds 1 and 2 write to the console and return `len`; other fds return `-EBADF` |
| `read(fd, buf, len)` | fd 0 waits for console input and returns 1 to `len` bytes; other fds return `-EBADF` |
| `spawn(name, argv)` | Creates a child running the program, with a copy of `argv` (`argv` may be `NULL`: the child gets `{name, NULL}`). Errors: `-ENOENT`, `-EAGAIN` (`TASK_MAX` = 32 tasks including zombies and task 1), `-E2BIG` |
| `exit(status)` | Ends the caller. Returning from `main` does the same. |
| `waitpid(pid, &status, 0)` | Waits for and reaps a child (`pid -1`: any child); returns its pid and stores its POSIX wait status (`W_EXITCODE(code)` for normal exit, decoded via `WIFEXITED`/`WEXITSTATUS`; `W_TERMSIGCODE(sig)` for fault termination from HW5+, decoded via `WIFSIGNALED`/`WTERMSIG`). Error: `-ECHILD` if no matching child |
| `getpid()` | The boot task (`init`) is process 1; children get 2, 3, ... |
| `yield()` | Lets other ready tasks run |
| `trace(value)` | Emits `value` to the host-visible TRACE device (`trace_event(value)`) |

**Scheduling** is cooperative and first-in, first-out. `spawn` puts the child
at the tail of the ready queue and returns without switching. `yield` (and a
waiting `waitpid` or `read`) moves the caller to the tail and runs the head.
When a process exits, its children are re-parented to process 1.

**Shell (`user/prog/msh.c`):** Move `msh` into `user/prog/msh.c` (`PROGRAM(msh,
msh_main)`) using only the program API (`read`, `write`, `spawn`, `waitpid`).
`kernel_main` (process 1 / `init`) calls `selftest()`, then spawns `"msh"` and
loops reaping children. Add `run NAME ARGS...`, which spawns `NAME` with
`argv = {NAME, ARGS..., NULL}` and waits for it:

| Case | Prints |
|---|---|
| No such program | `run: NAME: no such program\n` |
| Normal exit `WEXITSTATUS(status) != 0` | `NAME: exit status N\n` |
| Fault/signal `WIFSIGNALED(status)` | `NAME: exit status N\n` (where `N = 128 + WTERMSIG(status)`) |
| Exit status 0 | nothing extra |

## HW3: preemptive scheduling and kernel threads

**Interfaces you implement:**

- `<kernel/sched.h>`: preemptive `sched_yield`, `sched_tick`,
  `sched_preempt_pending`, `sched_sleep`, `sched_block`, `sched_wake_one`,
  `sched_wake_all`.
- `<kernel/kthread.h>`: `kthread_create`, `kthread_join`, `kthread_exit`.
- `<kernel/irq.h>`: `irq_handler()` must now dispatch `IRQ_SYSTICK` by calling
  `timer_ack()` followed by `sched_tick()`, then writing EOI.
- `<kernel/syscall.h>`: handle `SYS_SLEEP_TICKS` and `SYS_TICKS`.
- Blocking I/O and waits: `console_getc()`, `task_waitpid()`, and
  `kthread_join()` must block on wait queues (`sched_block`/`sched_wake_*`)
  rather than busy-yielding.

**Supplied:**

- `<kernel/timer.h>` (`platform/timer.c`): `timer_init()`, `timer_ack()`,
  `timer_now()` (`TIMER_PERIOD_TICKS = 1000`).
- `<util/list.h>` (`lib/util/list.c`): intrusive doubly linked list.
- `waitq_init()` (`lib/waitq.c`) for `struct waitq`.
- `sleep_ticks()` and `ticks()` wrappers in `user/include/spawn.h` and
  `user/lib/syscalls.c`.

**Preemptive round-robin scheduling:**

- Each runnable task gets a quantum of `SCHED_QUANTUM_TICKS` (4) scheduler
  ticks. When a task runs out of quantum in `sched_tick()`, mark preemption
  pending so `sched_preempt_pending()` (called by `platform/vectors.S` right
  after `irq_handler()`) moves the task to the tail of the ready queue and
  switches to the head.
- Keep an **idle kernel thread** (outside the `TASK_MAX` capacity so `TASK_MAX`
  user/kthread tasks can still exist) that runs `wfi` whenever the ready queue
  is empty and yields immediately when any task becomes ready.

**System calls (new in HW3):**

| Call | Requirement |
|---|---|
| `sleep_ticks(n)` | Blocks the caller for at least `n` scheduler ticks (`n == 0` returns `0` immediately); returns `0` |
| `ticks()` | Returns `timer_now()` (scheduler ticks elapsed since `timer_init()`) |

**Wait queues:**

- `sched_block(wq)` is called with IRQs masked, appends the current task to
  `wq->waiters`, marks it blocked, switches away, and returns with IRQs still
  masked after a wake.
- `sched_wake_one(wq)` wakes the first waiter (FIFO); `sched_wake_all(wq)`
  wakes every waiter. Both are safe from thread and IRQ context.

**Internal kernel threads (`<kernel/kthread.h>`):**

- Linux-style kernel threads live in the unified `struct task` table, run in
  SVC mode (`mm == NULL`), and are internal to the kernel.
- `kthread_create(fn, arg)` allocates a task slot and kernel stack, enqueues
  the thread at the tail of the ready queue, and returns its `tid` (or
  `-EAGAIN` if full).
- `kthread_exit(retval)` (or returning from `fn`) ends the thread and wakes any
  joiner.
- `kthread_join(tid, &retval)` blocks until `tid` exits, reaps its slot and
  kernel stack, stores `retval` if non-NULL, and returns `0` (or `-EINVAL` for
  self or a non-kthread, `-ESRCH` if no such joinable kthread exists).

## HW4: synchronization, files, pipes, and user pthreads

**Interfaces you implement:**

- `<kernel/sync.h>`: `mutex_init`, `mutex_lock`, `mutex_unlock`,
  `semaphore_init`, `semaphore_down`, `semaphore_up`, `cond_init`, `cond_wait`,
  `cond_signal`, `cond_broadcast`.
- `<kernel/file.h>`: `task_fd_table`, `console_file`, `pipe_create`.
- `<kernel/pthread.h>`: `task_pthread_create`, `task_pthread_join`,
  `task_pthread_exit`, `task_current_tid`.
- `<kernel/syscall.h>`: route `SYS_READ`/`SYS_WRITE` through `task_fd_table()`
  and add `SYS_CLOSE`, `SYS_PIPE`, `SYS_DUP2`, `SYS_SEM_CREATE`,
  `SYS_SEM_WAIT`, `SYS_SEM_POST`, `SYS_SEM_DESTROY`, `SYS_PTHREAD_CREATE`,
  `SYS_PTHREAD_JOIN`, `SYS_PTHREAD_EXIT`, and `SYS_GETTID`.

**Supplied:**

- `<kernel/file.h>` (`lib/file.c`): pooled, reference-counted `struct file`
  and `struct fd_table` (`file_create`, `file_get`, `file_put`,
  `fd_table_create`, `fd_table_get`, `fd_table_put`, `fd_table_clone`,
  `fd_alloc`, `fd_get`, `fd_close`, `fd_dup2`).
- User headers `<pthread.h>`, `<semaphore.h>`, and `close`/`pipe`/`dup2` in
  `<unistd.h>`, plus `user/lib/pthread.c` (user return trampoline) and
  `user/lib/syscalls.c`.

**Synchronization (`<kernel/sync.h>`):**

- Built on HW3 wait queues (`sched_block` / `sched_wake_*`) using `irq_save` /
  `irq_restore` around state checks so no wakeups are lost.
- `mutex_unlock` must be called only by the owning task.
- `cond_wait(c, m)` uses Mesa semantics: atomically releases `m` and blocks on
  `c->waiters`, then re-acquires `m` before returning.

**File descriptors and console file:**

- Process 1 (`init`) starts with fds 0, 1, and 2 referencing `console_file()`.
- `task_spawn()` clones the parent's `fd_table` (`fd_table_clone`), so children
  inherit open fds (including redirected pipes). Sibling pthreads share the
  same `fd_table` (`fd_table_get`). Exiting drops the reference
  (`fd_table_put`), closing all fds when the last thread in the process exits.

**Pipes (`pipe_create` / `pipe(int fds[2])`):**

- Bounded buffer (at least 128 bytes) synchronized with a mutex and condition
  variables (`not_empty` / `not_full`).
- `fds[0]` is read-only (writing returns `-EBADF`); `fds[1]` is write-only
  (reading returns `-EBADF`).
- Reading blocks while empty and writers remain, and returns `0` (EOF) once
  empty with no open writers.
- Writing blocks while full and readers remain, and returns `-EPIPE` (or
  partial bytes already written) once no open readers remain.

**User semaphores (`<semaphore.h>`) and pthreads (`<pthread.h>`):**

- `sem_init` requires `pshared == 0` (`-EINVAL` otherwise); handles are scoped
  to the owning process (`tgid`) and cleaned up on process exit.
  `sem_destroy` returns `-EBUSY` if waiters are blocked on the semaphore.
- `pthread_create` creates a sibling task sharing the caller's `tgid` and
  refcounted `fd_table` (up to `PTHREADS_PER_PROC_MAX` = 4 live/unjoined
  threads per process, returning `-EAGAIN` beyond that).
- `pthread_join(tid, &retval)` joins only sibling pthreads in the same process
  (`-EDEADLK` for self, `-EINVAL` for non-pthread or different process,
  `-ESRCH` if absent). `pthread_self()` returns the calling task's `tid`.

## HW5: virtual memory and user mode

**Interfaces you implement:**

- `<kernel/vm.h>` (guided fill-in-the-blank skeleton in `kernel/vm/aspace.c`):
  `as_create`, `as_destroy`, `as_get`, `as_put`, `as_walk`, `as_map`,
  `as_unmap`, `as_activate`, `as_clone`, `as_load_program`.
- `<kernel/uaccess.h>` (`kernel/uaccess.c`): upgrade `copy_from_user`,
  `copy_to_user`, and `copy_string_from_user` to walk the current process's
  user address space, enforce `va < USER_LIMIT`, `PTE_USER`, and read/write
  permissions across every touched page, and return `-EFAULT` on invalid
  addresses (falling back to plain copies when `mm == NULL`, e.g., kernel
  tasks and HW2–HW4 inline selftests).
- `<platform/trap.h>`: override `svc_handler(struct trap_frame *tf)` (enable
  IRQs so blocking syscalls work, dispatch `syscall_dispatch(tf->r[7],
  tf->r[0], tf->r[1], tf->r[2], tf->r[3])`, store the return value in
  `tf->r[0]`) and `abort_handler(struct trap_frame *tf)` (if the fault came
  from User mode, terminate the faulting process with
  `W_TERMSIGCODE(SIGSEGV)` rather than panicking; kernel-mode aborts still
  call `platform_exception(tf)`).
- `<kernel/task.h>` & `<kernel/syscall.h>`:
  - Switch `TTBR0` via `as_activate()` when switching into a task whose user
    address space differs from the currently active one; always switch away
    from an address space (`as_activate(NULL)`) before `as_put()` can destroy
    it.
  - `task_spawn`: check `module_find(name)` first to launch a standalone
    user-mode ELF process (`as_create`, `as_load_program`, copy `argc`/`argv`
    onto the user stack, enter User mode via `trap_return` with `CPSR = 0x10`);
    fall back to `program_find(name)` when no packaged module exists.
  - Add `SYS_FORK` (`fork()`) and `SYS_EXECV` (`execv(name, argv)`).
  - Allocate a dedicated user stack slot (`THREAD_STACK_STRIDE` below
    `USER_STACK_TOP`) per sibling pthread in `task_pthread_create()`, and free
    that slot's pages in `task_pthread_exit()`.

**Supplied:**

- `<kernel/frame.h>` (`lib/frame.c`): `frame_alloc`, `frame_free`,
  `frame_free_count`, `kmalloc`, `kfree`.
- `<kernel/vm.h>` helpers: `pte_*` (`lib/pte.c`).
- `<kernel/module.h>` (`lib/module.c`): packaged System ROM user-module
  lookup (`module_find`, `module_segment`, `module_rom_ptr`).
- Standalone user ELF runtime: `user/linker/user.ld`, `user/lib/crt0.S`,
  `user/lib/svc.S`, `#ifdef MINIMUM_USER_MODULE` wrappers in `user/lib/`, and
  `Makefile` packaging of `user/prog/*.c` as `[[modules]]` in `build/image.toml`.

**System calls (new in HW5):**

| Call | Requirement |
|---|---|
| `fork()` | Clones the calling user process (`as_clone`, `fd_table_clone`, duplicated user `trap_frame`), returning the child's pid to the parent and `0` to the child. Returns `-EINVAL` if called from a kernel task or a multi-threaded process (`mm->refs > 1`), `-EAGAIN` if the task table is full, `-ENOMEM` on OOM. |
| `execv(name, argv)` | Replaces the calling user process's address space with packaged module `name` and new `argv` (preserving `pid` and open fds). Does not return on success. Returns `-ENOENT` if `name` is not found, `-EFAULT` on invalid pointers, `-EINVAL` if called from a multi-threaded process, `-ENOMEM` on OOM — leaving the caller intact on error. |

## HW6: demand paging, `sbrk`, and page replacement

**Interfaces you implement:**

- `<kernel/vm.h>` (guided fill-in-the-blank skeleton in `kernel/vm/pager.c`):
  `vm_fault`, `vm_set_policy`, `vm_set_frame_limit`, `vm_get_stats`,
  `vm_track_page`, `vm_untrack_page`, `vm_enforce_limit`.
- `kernel/trap.c`: route user translation faults (`FAULT_TRANSLATION`) in
  `abort_handler()` to `vm_fault()`. Keep permission faults (writing `.rodata`,
  executing the stack, touching kernel VAs) and unresolvable faults as
  immediate `SIGSEGV`.
- `kernel/uaccess.c`: when `copy_from_user`, `copy_to_user`, or
  `copy_string_from_user` encounters a non-present user page, invoke
  `vm_fault()` to demand-allocate or swap it in before failing with `-EFAULT`.
  Set `PTE_ACCESSED` (and `PTE_DIRTY` on writes) on pages touched by uaccess.
- `kernel/vm/aspace.c` & `kernel/task.c`:
  - `as_load_program()` (and `task_pthread_create()`) pre-maps only the top
    page of a stack slot (`[slot_top - PAGE_SIZE, slot_top)`) so deeper stack
    pages grow lazily on demand while the unmapped guard page still faults.
  - Track evictable anonymous RW user pages (`.data`/`.bss`, heap, stack) via
    `vm_track_page()` (keeping read-only `.text`/`.rodata` pinned).
  - Update `as_unmap()`, `as_destroy()`, and `as_clone()` (`fork()`) to untrack
    freed resident frames and free or deep-copy swapped-out PTEs.
- `<kernel/syscall.h>`: handle `SYS_SBRK`.

**Supplied:**

- `<kernel/swap.h>` (`lib/swap.c`): `swap_alloc`, `swap_free`,
  `swap_free_count`, `swap_write`, `swap_read` over `BLOCK_UNIT_SWAP` (unit 1,
  256 × 4 KiB slots = 1 MiB).
- `<kernel/vm.h>` (`lib/pte.c`) additions: `pte_accessed`, `pte_dirty`,
  `pte_clear_accessed`, `pte_make_swap`, `pte_is_swapped`, `pte_swap_slot`.
- `sbrk()` wrapper in `user/include/unistd.h` and `user/lib/syscalls.c`.
- `Makefile` builds a 1 MiB zeroed `$(BUILD)/swap.img` alongside `minimum.img`
  and attaches it via `--block1-media` in `make run`.

**Understanding `sbrk(intptr_t increment)`:**

A Unix process's **program break** (`as->brk`) marks the upper boundary of its
contiguous heap region, initialized by `as_load_program()` to the page-aligned
address right above the program's loaded ELF segments (`as->brk_base`):

| Call | Requirement |
|---|---|
| `sbrk(0)` | Returns the current break without modifying it. |
| `sbrk(+n)` | Advances `as->brk` by `n` bytes **lazily** (allocates **0** physical frames immediately) and returns the previous break. Rejects requests that would overflow or exceed `USER_HEAP_LIMIT` (`-ENOMEM`, wrapper returns `(void *)-1`). Each page in `[brk_base, brk)` is zero-filled on first read or write via `vm_fault()`. |
| `sbrk(-n)` | Lowers `as->brk` by `n` bytes (rejecting drops below `brk_base` with `-EINVAL`, wrapper returns `(void *)-1`), immediately unmapping and freeing any resident frames or swap slots for pages `[align_up(new_brk), align_up(old_brk))`, and flushing the TLB. Returns the previous break. |

**Page replacement policy:**

- **Clock (second-chance, `VM_CLOCK`)** is required and the default: when
  `frame_limit > 0` and the global count of resident evictable user pages hits
  `frame_limit`, advance the clock hand through tracked resident pages. If
  `pte_accessed(*pte)` is set, clear it with `pte_clear_accessed()`, flush the
  TLB (`mmu_tlb_flush_all()`), and give the page a second chance. If clear,
  evict the page to swap (`swap_alloc` + `swap_write`), replace its PTE with
  `pte_make_swap(slot, access, true)`, flush the TLB, and free its frame.
- **Aging (`VM_AGING`)** is an optional extension; kernels that do not
  implement it must return `-EINVAL` from `vm_set_policy(VM_AGING)`.

## HW7: filesystem (`MINF` on block unit 0)

**Interfaces you implement:**

- `<kernel/fs.h>` (guided fill-in-the-blank skeleton in `kernel/fs/fs.c`):
  `fs_mount`, `fs_open`, `fs_unlink`, `fs_mkdir`, `fs_rmdir`, `fs_chdir`,
  `fs_getcwd`, `fs_stat`.
- `<kernel/task.h>`: `task_current_cwd`, `task_set_cwd` (per-process working
  directory inode, initialized to `FS_ROOT_INODE = 1` in `task_init()`,
  inherited across `spawn`/`fork`, preserved across `execv`, isolated between
  parent and forked child, and shared across sibling pthreads of the same
  process).
- `kernel/main.c`: call `fs_mount()` at boot before `selftest()`. If no disk
  is attached on unit 0 (as in HW1–HW6 tests), `fs_mount()` returns `-EIO` and
  `kernel_main()` continues normally.
- `<kernel/syscall.h>`: handle `SYS_OPEN`, `SYS_UNLINK`, `SYS_STAT`,
  `SYS_MKDIR`, `SYS_RMDIR`, `SYS_CHDIR`, and `SYS_GETCWD`.
- `user/prog/msh.c`: add filesystem shell commands (`ls`, `cat`, `write`,
  `mkdir`, `rm`, `rmdir`, `cd`, `pwd`) built strictly on the program API.

**Supplied:**

- `<kernel/fs.h>` (`lib/bcache.c`): 16-slot pinned 512-byte write-back LRU
  block cache (`bcache_get`, `bcache_dirty`, `bcache_put`, `bcache_flush`,
  `bcache_reset`) over `BLOCK_UNIT_FS` (unit 0).
- `scripts/mkfs.py`: formats a `MINF` disk image (default 1024 blocks = 512 KiB,
  64 inodes, root `/` with `.` and `..`). `Makefile` builds `$(BUILD)/fs.img`
  and attaches `--block0-media $(BUILD)/fs.img` in `make run`.
- User headers `<fcntl.h>`, `<dirent.h>`, `<sys/stat.h>`, plus `unlink`,
  `rmdir`, `chdir`, `getcwd` in `<unistd.h>` and wrappers in `user/lib/syscalls.c`.

**System calls, semantics, and required edge cases:**

- **Path rules (all path-taking syscalls):**
  - Paths starting with `/` resolve from `FS_ROOT_INODE`; relative paths resolve
    from the calling process's working directory. Consecutive `/` are collapsed;
    `.` and `..` traverse self and parent (`..` at `/` stays at `/`).
  - Empty path `""` returns `-ENOENT`. Any path component longer than
    `NAME_MAX` (27) or total path `>= PATH_MAX` (256) returns `-ENAMETOOLONG`.
    A non-directory intermediate component returns `-ENOTDIR`; a missing
    component returns `-ENOENT`. Invalid user pointers return `-EFAULT`.

| Call | Requirement & required edge cases |
|---|---|
| `open(path, flags)` | Opens an existing file/directory or creates a regular file when `O_CREAT` is set. `O_TRUNC` truncates an existing writable regular file to size 0 (freeing its blocks). Opening a directory with `O_WRONLY`, `O_RDWR`, or `O_TRUNC` returns `-EISDIR`. Writing to `O_RDONLY` or reading from `O_WRONLY` returns `-EBADF`. Each `open()` creates an independent file description starting at offset 0; `dup2()` and `fork()` share the same open file description and offset. Reading a directory fd returns whole `struct dirent` records (skipping `d_ino == 0` slots; `len < sizeof(struct dirent)` returns `-EINVAL`; returns `0` at end of directory). Regular files support 12 direct blocks + 1 single-indirect block (128 pointers, 70 KiB max); exceeding capacity or running out of blocks/inodes returns `-ENOSPC`. |
| `unlink(path)` | Removes regular file `path` (unlinking a directory returns `-EISDIR`; `.`/`..` returns `-EINVAL`/`-EISDIR`). **POSIX deferred reclaim:** removes the directory entry immediately (so subsequent `open`/`stat` by path return `-ENOENT`), while keeping the inode and its data/indirect blocks alive if any open file descriptor still references it; when the final open fd closes, all data/indirect blocks and the inode are freed. |
| `stat(path, &st)` | Populates `st_ino`, `st_size`, and `st_mode` (`S_IFREG` or `S_IFDIR`). |
| `mkdir(path, mode)` | Creates a directory containing `.` and `..` (`mode` ignored). Existing target returns `-EEXIST`; missing parent returns `-ENOENT`; non-directory parent returns `-ENOTDIR`. |
| `rmdir(path)` | Removes an empty directory (only `.` and `..`). Non-directory returns `-ENOTDIR`; non-empty returns `-ENOTEMPTY`; root `/`, `.`, `..`, or an active `cwd`/open directory returns `-EBUSY` (or `-EINVAL`). |
| `chdir(path)` | Sets the calling process's working directory (shared across sibling pthreads, inherited by `spawn`/`fork`, preserved by `execv`, isolated between parent and forked child). Non-directory returns `-ENOTDIR`; missing returns `-ENOENT`. |
| `getcwd(buf, len)` | Writes the canonical NUL-terminated absolute path (`"/"` or `"/a/b"`, built by walking `..`) into `buf` and returns its length (excluding NUL). Returns `-ERANGE` if `len` is too small for the path plus NUL, or `-EFAULT` on invalid user pointers. |

**Shell commands (new in HW7, `user/prog/msh.c`):**

| Command | Behavior |
|---|---|
| `pwd` | Prints the current working directory followed by `\n`. |
| `cd DIR` | Changes working directory via `chdir(DIR)`; prints an error line on failure. |
| `ls [PATH]` | Opens `PATH` (default `"."`) and prints each entry's `d_name` followed by `\n`, skipping `"."` and `".."`. |
| `cat FILE` | Opens `FILE` (`O_RDONLY`) and writes its contents to fd 1; prints an error line on failure. |
| `write FILE WORDS...` | Opens `FILE` (`O_WRONLY \| O_CREAT \| O_TRUNC`), writes `WORDS...` separated by single spaces plus `\n`, and closes it. |
| `mkdir DIR` | Creates directory `DIR` via `mkdir(DIR, 0)`. |
| `rm FILE` | Removes regular file `FILE` via `unlink(FILE)`. |
| `rmdir DIR` | Removes empty directory `DIR` via `rmdir(DIR)`. |




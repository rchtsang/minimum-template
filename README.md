# minimum

A small operating system you build over the semester, for the A32 `minemu`
emulator. You write the kernel in `kernel/`; the supplied platform code boots
the machine and calls into it.

## Setup

1. Fork this repository (keep your fork private) and clone your fork. The
   default branch starts at HW1.
2. Track the template so you can pull each subsequent homework (`hw2`, `hw3`,
   ...):

   ```sh
   git remote add upstream https://github.com/rchtsang/minimum-template.git
   ```

3. Use the course container, which has `minemu` 0.2.5 or later, the
   `arm-none-eabi` toolchain, and `make`. Check with `minemu --version`.

## Everyday commands

```sh
make image                 # build build/minimum.img
make run                   # boot it in the minemu TUI
make test TEST=hw1/echo    # run one public test
make test-all HW=hw1       # run every HW1 test
make doctest               # compile-check header/doc code examples
make doctest-run           # also run runnable header examples in minemu
make clean
```

## Where things are

- `kernel/`: your kernel. Start with `kernel/main.c` and `kernel/irq.c`.
- `user/prog/`: your programs (from HW2); `user/include/` is the program API.
- `include/`: every kernel interface, grouped as `platform/`, `kernel/`, `util/`
  and `uapi/` (shared with programs).
- `docs/contract.md`: what the platform and the tests expect, per homework.
  Read it before starting each homework.
- `tests/hwN/`: public tests.

## Getting a new homework

```sh
git pull upstream hwN
```

Homework updates never modify files you already own under `kernel/` or
`user/prog/` (and supplied weak stubs live in `lib/stubs.c`), so this merges
cleanly as long as you don't edit supplied files (anything outside `kernel/`
and `user/prog/`).

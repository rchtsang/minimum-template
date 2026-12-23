/*
 * Program registry: named entry points started by spawn(). Since HW2.
 *
 * Programs live in user/prog/ (and test files) and may include only the
 * program API (user/include/) and <util/string.h>. Each program registers
 * itself at link time with PROGRAM(name, main):
 *
 * ```c
 * #include <unistd.h>
 *
 * static int hello_main(int argc, char *argv[]) {
 *     (void)argc;
 *     (void)argv;
 *     write(1, "hello\n", 6);
 *     return 0;
 * }
 * PROGRAM(hello, hello_main);
 * ```
 *
 * HW2-HW4: the linker collects all PROGRAM() entries into the `programs`
 * section, and task_spawn() looks them up with program_find(name).
 * HW5+: each program is packaged as a standalone user ELF module instead.
 */
#ifndef KERNEL_PROGRAM_H
#define KERNEL_PROGRAM_H

/* argv[0] is the program name; argv[argc] is NULL. Return value is exit status. */
typedef int (*program_main_t)(int argc, char *argv[]);

struct program {
    const char *name;
    program_main_t main;
};

/* Registers `entry` under string name `#prog_name` in the `programs` section. */
#define PROGRAM(prog_name, entry) \
    static const struct program program_entry_##prog_name \
        __attribute__((used, section("programs"))) = { #prog_name, entry }

/* [supplied] Looks up a registered program by name; returns NULL if absent. */
const struct program *program_find(const char *name);

#endif

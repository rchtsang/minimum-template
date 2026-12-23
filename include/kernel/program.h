/*
 * Program registry: named entry points started by spawn()/execv(). Since HW2.
 *
 * Programs live in user/prog/ (and test files) and may include only the
 * program API (user/include/) and <util/string.h>. Each program registers
 * itself with:
 *
 * ```c compile
 * static int hello_main(int argc, char *argv[]) {
 *     (void)argc;
 *     (void)argv;
 *     return 0;
 * }
 * PROGRAM(hello, hello_main);
 * ```
 *
 * HW2-HW4: the linker collects all PROGRAM() entries into the `programs`
 * section, and task_spawn() looks them up with program_find(name).
 * HW5+: files under user/prog/ are compiled with -DMINIMUM_USER_MODULE as
 * standalone user ELFs where PROGRAM() exports main() for crt0.S.
 */
#ifndef KERNEL_PROGRAM_H
#define KERNEL_PROGRAM_H

/* argv[0] is the program name; argv[argc] is NULL. Return value is exit status. */
typedef int (*program_main_t)(int argc, char *argv[]);

struct program {
    const char *name;
    program_main_t main;
};

#ifdef MINIMUM_USER_MODULE
/* Standalone user ELF build (HW5+): crt0.S calls main(argc, argv) then exit(). */
#define PROGRAM(prog_name, entry) \
    int main(int argc, char *argv[]) { return entry(argc, argv); }
#else
/* Kernel-linked build (HW2-HW4 and kernel selftests). */
#define PROGRAM(prog_name, entry) \
    static const struct program program_entry_##prog_name \
        __attribute__((used, section("programs"))) = { #prog_name, entry }
#endif

/* [supplied] Looks up a kernel-registered program by name; returns NULL if absent. */
const struct program *program_find(const char *name);

#endif

/*
 * Programs: named entry points started by spawn(). Since HW2.
 *
 * Programs live in user/prog/ (and in test files) and use only the program
 * API in user/include/. Each one registers itself with PROGRAM(name, main).
 * HW2-HW4: programs are linked into the kernel and run as kernel-mode
 * processes. HW5+: the same source is packaged as a user module instead.
 */
#ifndef KERNEL_PROGRAM_H
#define KERNEL_PROGRAM_H

/* argv[0] is the program name; argv[argc] is NULL. The return value is the exit status. */
typedef int (*program_main_t)(int argc, char *argv[]);

struct program {
    const char *name;
    program_main_t main;
};

/* Registers `entry` as the program `prog_name` (an identifier, used as a string). */
#define PROGRAM(prog_name, entry) \
    static const struct program program_entry_##prog_name \
        __attribute__((used, section("programs"))) = { #prog_name, entry }

/* [supplied] Looks a registered program up by name; NULL if absent. */
const struct program *program_find(const char *name);

#endif

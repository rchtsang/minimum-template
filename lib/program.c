/* Program registry [supplied]. See include/kernel/program.h. */
#include <kernel/program.h>
#include <util/string.h>

/* Bounds of the "programs" section, provided by the linker. */
extern const struct program __start_programs[];
extern const struct program __stop_programs[];

const struct program *program_find(const char *name) {
    for (const struct program *p = __start_programs; p < __stop_programs; ++p) {
        if (strcmp(p->name, name) == 0) {
            return p;
        }
    }
    return NULL;
}

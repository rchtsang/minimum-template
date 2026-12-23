/*
 * Packaged user-mode program modules in System ROM. Since HW5. All [supplied]
 * in lib/module.c.
 *
 * These are standalone user-mode ELF executables (such as `msh` and `hello`,
 * built from user/prog/ and packed into System ROM by `minemu image`), NOT
 * loadable kernel modules. This header is the HW5+ kernel-side counterpart of
 * <kernel/program.h>.
 *
 * ```c run
 * #include <stddef.h>
 * const struct module_record *mod = module_find("hello");
 * TEST_REQUIRE(mod != NULL, 1);
 * TEST_REQUIRE(mod->segment_count >= 1u, 2);
 * const struct module_segment *seg = module_segment(mod, 0u);
 * TEST_REQUIRE(seg != NULL && module_rom_ptr(seg->data_offset) != NULL, 3);
 * TEST_REQUIRE(module_find("no-such-program") == NULL, 4);
 * ```
 */
#ifndef KERNEL_MODULE_H
#define KERNEL_MODULE_H

#include <stdint.h>

#include <platform/boot.h>

/* Looks up a packaged user ELF program in System ROM by name; NULL if absent. */
const struct module_record *module_find(const char *name);

/* Returns the `index`-th PT_LOAD segment descriptor of `mod`, or NULL. */
const struct module_segment *module_segment(const struct module_record *mod,
                                            uint32_t index);

/* Translates a System ROM byte offset into its read-only kernel VA. */
const void *module_rom_ptr(uint32_t rom_offset);

#endif

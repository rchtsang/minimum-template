/* Packaged System ROM user-module parser [supplied]. See <kernel/module.h>. */
#include <stddef.h>
#include <stdint.h>

#include <kernel/module.h>
#include <platform/boot.h>
#include <platform/memmap.h>
#include <util/string.h>

static const struct boot_info *get_boot_info(void) {
    const struct boot_info *info =
        (const struct boot_info *)(uintptr_t)BOOT_INFO_VADDR;
    if (info->magic != BOOT_INFO_MAGIC || info->version != BOOT_ABI_VERSION) {
        return NULL;
    }
    return info;
}

const void *module_rom_ptr(uint32_t rom_offset) {
    const struct boot_info *info = get_boot_info();
    if (info == NULL || rom_offset > info->image_size) {
        return NULL;
    }
    return (const void *)(uintptr_t)(SYSTEM_ROM_VBASE + rom_offset);
}

const struct module_record *module_find(const char *name) {
    if (name == NULL) {
        return NULL;
    }
    const struct boot_info *info = get_boot_info();
    if (info == NULL || info->module_count == 0u) {
        return NULL;
    }
    size_t target_len = strlen(name);
    const struct module_record *table =
        (const struct module_record *)(uintptr_t)(SYSTEM_ROM_VBASE +
                                                  info->module_table_offset);
    for (uint32_t i = 0; i < info->module_count; ++i) {
        const struct module_record *mod = &table[i];
        if (mod->name_length != target_len) {
            continue;
        }
        const char *mod_name = module_rom_ptr(mod->name_offset);
        if (mod_name != NULL && memcmp(mod_name, name, target_len) == 0) {
            return mod;
        }
    }
    return NULL;
}

const struct module_segment *module_segment(const struct module_record *mod,
                                            uint32_t index) {
    if (mod == NULL || index >= mod->segment_count) {
        return NULL;
    }
    const struct module_segment *segs =
        (const struct module_segment *)(uintptr_t)(SYSTEM_ROM_VBASE +
                                                   mod->segment_table_offset);
    return &segs[index];
}

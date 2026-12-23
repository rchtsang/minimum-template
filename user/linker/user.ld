/*
 * Linker script for standalone user-mode ELF modules [supplied, HW5].
 *
 * Places executable/read-only sections (.text, .rodata) in a dedicated R+X
 * PT_LOAD segment starting at USER_BASE (0x00400000), and mutable sections
 * (.data, .bss) in a page-aligned R+W PT_LOAD segment so the kernel can map
 * code/rodata read-only and data/bss non-executable without page overlap.
 */
OUTPUT_ARCH(arm)
ENTRY(_start)

PHDRS {
    text PT_LOAD FLAGS(5); /* PF_R | PF_X */
    data PT_LOAD FLAGS(6); /* PF_R | PF_W */
}

SECTIONS {
    . = 0x00400000;

    .text : {
        KEEP(*(.text.start))
        *(.text .text.*)
    } :text

    .rodata : {
        *(.rodata .rodata.*)
    } :text

    . = ALIGN(4096);

    .data : {
        *(.data .data.*)
    } :data

    .bss (NOLOAD) : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    /DISCARD/ : {
        *(.ARM.exidx* .ARM.extab* .comment .note*)
    }
}

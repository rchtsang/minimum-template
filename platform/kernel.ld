OUTPUT_ARCH(arm)
ENTRY(memu_bootstrap_high)

PHDRS
{
  bootstrap PT_LOAD FLAGS(5);
  kernel PT_LOAD FLAGS(7);
}

SECTIONS
{
  . = 0x40008000;
  .bootstrap :
  {
    KEEP(*(.bootstrap.text))
  } :bootstrap

  . = 0xc0030000;
  .vectors : AT(0x40030000)
  {
    KEEP(*(.vectors))
  } :kernel

  .text : AT(ADDR(.text) - 0x80000000)
  {
    *(.text.startup)
    *(.text*)
  } :kernel

  .rodata : AT(ADDR(.rodata) - 0x80000000)
  {
    *(.rodata*)
  } :kernel

  .data : AT(ADDR(.data) - 0x80000000)
  {
    *(.data*)
  } :kernel

  .bss (NOLOAD) :
  {
    *(.bss*)
    *(COMMON)
  } :kernel

  . = ALIGN(8);
  .stacks (NOLOAD) :
  {
    . += 4096;
    __memu_svc_stack_top = .;
    . += 4096;
    __memu_irq_stack_top = .;
    . += 4096;
    __memu_abt_stack_top = .;
    . += 4096;
    __memu_und_stack_top = .;
  } :kernel

  __memu_svc_stack_top_paddr = __memu_svc_stack_top - 0x80000000;
  __memu_irq_stack_top_paddr = __memu_irq_stack_top - 0x80000000;
  __memu_abt_stack_top_paddr = __memu_abt_stack_top - 0x80000000;
  __memu_und_stack_top_paddr = __memu_und_stack_top - 0x80000000;
}

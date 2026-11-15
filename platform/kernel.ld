OUTPUT_ARCH(arm)
ENTRY(bootstrap_high)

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
    __svc_stack_top = .;
    . += 4096;
    __irq_stack_top = .;
    . += 4096;
    __abt_stack_top = .;
    . += 4096;
    __und_stack_top = .;
  } :kernel

  __svc_stack_top_paddr = __svc_stack_top - 0x80000000;
  __irq_stack_top_paddr = __irq_stack_top - 0x80000000;
  __abt_stack_top_paddr = __abt_stack_top - 0x80000000;
  __und_stack_top_paddr = __und_stack_top - 0x80000000;
}

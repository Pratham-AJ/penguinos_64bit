ENTRY(start)

SECTIONS
{
    . = 0x00100000;             /* Start at 1MB (low physical address for boot code) */

    .multiboot_header ALIGN(8) :
    {
        *(.multiboot_header)
    }

    .text ALIGN(4K) :
    {
        *(.text*)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        *(.data*)
    }

    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }
}

/* Minimal placeholder eSRAM linker script for m2s090_eval - replace with Microchip LD script */
MEMORY
{
    esram (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}
_estack = ORIGIN(esram) + LENGTH(esram);
SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > esram
    .text : { *(.text*) *(.rodata*) } > esram
    .data : { *(.data*) } > esram
    .bss  : { *(.bss*) *(COMMON) } > esram
}

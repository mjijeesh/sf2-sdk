/* Minimal placeholder eNVM linker script for m2s090_eval - replace with Microchip LD script */
MEMORY
{
    envm  (rx)  : ORIGIN = 0x00000000, LENGTH = 512K
    esram (rwx) : ORIGIN = 0x20000000, LENGTH = 64K
}
_estack = ORIGIN(esram) + LENGTH(esram);
SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > envm
    .text : { *(.text*) *(.rodata*) } > envm
    .data : { *(.data*) } > esram AT > envm
    .bss  : { *(.bss*) *(COMMON) } > esram
}

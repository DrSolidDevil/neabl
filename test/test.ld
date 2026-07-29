ENTRY(_start)
OUTPUT_FORMAT(elf32-littlearm)

MEMORY
{
    rom (rx) : ORIGIN = 0x40004000, LENGTH = 4k
    ram (rw) : ORIGIN = 0x40005000, LENGTH = 4k
}
SECTIONS
{
    .rodata : {
        KEEP(*(.text.rodata));
    } > rom
    .text : {
        KEEP(*(.text.start));
    } > rom
    .text : {
        *(.text*);
    } > rom
    .rodata : {
        *(.rodata*);
    } > rom
    .data : {
        *(.data*);
    } > ram
    .bss : {
        *(.bss*);
    } > ram
}

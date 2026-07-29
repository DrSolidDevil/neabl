ENTRY(_start)
OUTPUT_FORMAT(elf32-littlearm)

MEMORY
{
    rom (rx) : ORIGIN = 0x0, LENGTH = 20k
    ram (rw) : ORIGIN = 0x5000, LENGTH = 12k
}
SECTIONS
{
    .text : {
        KEEP(*(.text.start));
    } > rom
    .rodata : {
        KEEP(*(.rodata.start));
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

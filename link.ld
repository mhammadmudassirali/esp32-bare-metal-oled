ENTRY(call_start_cpu0)

MEMORY {
    iram : org = 0x40080000, len = 0x20000
    dram : org = 0x3FFB0000, len = 0x20000
}

SECTIONS {
    .vectors 0x40080000 : ALIGN(256) {
        KEEP(*(.vectors))
    } > iram

    .text : ALIGN(4) {
        *(.literal*)
        *(.text*)
        . = ALIGN(4);
    } > iram

    .rodata : ALIGN(4) {
        *(.rodata*)
        . = ALIGN(4);
    } > dram

    .data : ALIGN(4) {
        *(.data*)
        . = ALIGN(4);
    } > dram

    .bss : ALIGN(4) {
        *(.bss*)
        . = ALIGN(4);
    } > dram
}

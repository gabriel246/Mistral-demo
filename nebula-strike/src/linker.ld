OUTPUT_ARCH(arm)
ENTRY(_start)

MEMORY {
    rom   : ORIGIN = 0x08000000, LENGTH = 32M
    ewram : ORIGIN = 0x02000000, LENGTH = 256K
    iwram : ORIGIN = 0x03000000, LENGTH = 32K
}

SECTIONS {
    .text : {
        *(.text.boot)
        *(.text*)
        *(.rodata*)
        *(.glue_7)
        *(.glue_7t)
    } > rom

    .data : {
        __data_start = .;
        *(.data*)
        __data_end = .;
    } > ewram AT > rom
    __data_load = LOADADDR(.data);

    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    } > ewram

    .iwram : {
        __iwram_start = .;
        *(.iwram*)
        __iwram_end = .;
    } > iwram AT > rom
    __iwram_load = LOADADDR(.iwram);

    /DISCARD/ : {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}

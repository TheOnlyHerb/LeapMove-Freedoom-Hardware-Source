
ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x00900000, LENGTH = 0x00870000
}

STACK_SIZE = 0x40000;

SECTIONS
{
    . = ORIGIN(RAM);

    .text :
    {
        KEEP(*(.text.start))
        *(.text .text.*)
        *(.rodata .rodata.*)
        *(.glue_7t) *(.glue_7)
    } > RAM

    .ARM.extab :
    {
        *(.ARM.extab* .gnu.linkonce.armextab.*)
    } > RAM

    .ARM.exidx :
    {
        __exidx_start = .;
        *(.ARM.exidx* .gnu.linkonce.armexidx.*)
        __exidx_end = .;
    } > RAM

    .init_array :
    {
        __init_array_start = .;
        KEEP(*(.init_array .init_array.*))
        __init_array_end = .;
    } > RAM

    .fini_array :
    {
        __fini_array_start = .;
        *(.fini_array .fini_array.*)
        __fini_array_end = .;
    } > RAM

    .data :
    {
        __data_start = .;
        *(.data .data.*)
        __data_end = .;
    } > RAM

    .bss (NOLOAD) :
    {
        . = ALIGN(8);
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM

    .noinit (NOLOAD) :
    {
        *(.noinit .noinit.*)
    } > RAM

    . = ALIGN(8);
    __image_end = .;
    end = .;
    _end = .;

    __stack_bottom = ORIGIN(RAM) + LENGTH(RAM) - STACK_SIZE;
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);

    ASSERT(__image_end <= __stack_bottom, "Image overlaps reserved stack")

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
    }
}

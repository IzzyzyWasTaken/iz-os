OUTPUT_FORMAT(elf64-littleriscv)
ENTRY(kmain)

PHDRS
{
    limine_requests PT_LOAD FLAGS(0x06); /* Read, write */
    text PT_LOAD FLAGS(0x05); /* Read, execute */
    rodata PT_LOAD FLAGS(0x04); /* Read */
    data PT_LOAD FLAGS(0x06); /* Read, write */
}

SECTIONS
{
    . = 0xffffffff80000000;

    .limine_requests : {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
    } :limine_requests

    . = ALIGN(CONSTANT(MAXPAGESIZE));
    .text: {
        *(.text .text.*)
    } :text

    /* Move to the next memory page for .rodata */
    . = ALIGN(CONSTANT(MAXPAGESIZE));
    .rodata : {
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
        *(.sdata2 .sdata2.*)
    } :rodata

    /* Add a .note.gnu.build-id output section in case a build ID flag is added to the */
    /* linker command. */
    .note.gnu.build-id : {
        *(.note.gnu.build-id)
    } :rodata

    /* Move to the next memory page for .data */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .got : {
        *(.got)
    } :data

    .got.plt : {
        *(.got.plt)
    } :data

    .data : {
        *(.data .data.*)
        *(.sdata .sdata.*)
    } :data

    /* NOTE: .bss needs to be the last thing mapped to :data, otherwise lots of */
    /* unnecessary zeros will be written to the binary. */
    .bss : {
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
    } :data

    /* Discard .note.* and .eh_frame* since they may cause issues on some hosts, */
    /* and .riscv.attributes, as linkers add a program header for it. */
    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
        *(.riscv.attributes)
    }
}

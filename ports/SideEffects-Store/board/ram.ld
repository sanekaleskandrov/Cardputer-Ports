ENTRY(start)
SECTIONS {
  .iram0.text 0x40374000 : {
    KEEP(*(.entry))
    *(.literal .literal.* .text .text.* .iram1 .iram1.*)
    . = ALIGN(16);
    . += 16;
  }
  /* Small programs can end before the loader's first usable DRAM address. */
  .dram0.data MAX(0x3fc88000, ADDR(.iram0.text) + SIZEOF(.iram0.text) - 0x6f0000) : {
    *(.rodata .rodata.* .data .data.* .sdata .sdata.*)
    . = ALIGN(4);
    init_start = .;
    KEEP(*(.ctors .ctors.* .init_array .init_array.*))
    init_end = .;
    . = ALIGN(16);
  }
  .bss (NOLOAD) : ALIGN(16) {
    bss_start = .;
    *(.bss .bss.* .sbss .sbss.* COMMON)
    . = ALIGN(16);
    bss_end = .;
  }
  /DISCARD/ : { *(.comment .note.* .xtensa.info .eh_frame .xt.*) }
}
ASSERT(bss_end <= 0x3fcec000, "Insufficient SRAM for stack")


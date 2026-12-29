/* The ROM and the usual second-stage bootloader each have scratch space in
   high SRAM. Only move BinDeck there after the original loader has finished. */
ENTRY(start)
SECTIONS {
  .dram0.data 0x3fc90000 : {
    KEEP(*(.description))
    *(.rodata .rodata.* .data .data.*)
    . = ALIGN(4);
  }
  .dram0.bss (NOLOAD) : ALIGN(4) {
    *(.bss .bss.* .sbss .sbss.* COMMON)
  }
  .iram0.text 0x40378000 : {
    *(.literal .literal.* .text .text.*)
    . = ALIGN(16);
    . += 16;
  }
  /DISCARD/ : { *(.comment .note.* .xtensa.info .eh_frame .xt.*) }
}
ASSERT(SIZEOF(.iram0.text) <= 0x8000, "Stage overlaps embedded loader")

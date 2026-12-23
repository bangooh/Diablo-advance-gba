OUTPUT_ARCH(arm)
ENTRY(open_hook)
SECTIONS {
 .text 0x0845c000 : { *(.entry) entry.o(.text*) *(.text*) *(.rodata*) }
 .bss 0x0202f700 (NOLOAD) : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) }
 ASSERT(SIZEOF(.text)<=0xe08,"old region exhausted")
 ASSERT(SIZEOF(.bss)<=256,"state overflow")
}

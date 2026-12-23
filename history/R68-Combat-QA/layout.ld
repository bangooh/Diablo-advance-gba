OUTPUT_ARCH(arm)
ENTRY(open_hook)
SECTIONS {
 .text 0x09aab600 : { entry.o(.text*) lobby.o(.text*) lobby.o(.rodata*) *(.glue_7*) }
 .sync 0x0845c000 : { combat.o(.text*) combat.o(.rodata*) *(.text*) *(.rodata*) }
 .bss 0x0203ffe0 (NOLOAD) : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) }
 ASSERT(SIZEOF(.text)<=0x1300,"gate overlap")
 ASSERT(SIZEOF(.sync)<=0xe08,"sync overflow")
 ASSERT(SIZEOF(.bss)<=32,"state overflow")
}

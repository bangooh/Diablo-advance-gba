OUTPUT_ARCH(arm)
SECTIONS {
 .text 0x08457d70 : { *(.text*) *(.rodata*) *(.leaf) }
 /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) }
 ASSERT(SIZEOF(.text)<=0x5290,"payload overlaps R51 graphics")
}

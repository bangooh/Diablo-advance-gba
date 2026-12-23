OUTPUT_ARCH(arm)
SECTIONS {
 .text 0x0845c000 : { *(.text*) *(.rodata*) *(.leaf) }
 /DISCARD/ : { *(.comment*) *(.ARM.attributes*) }
 ASSERT(SIZEOF(.text)<0x2f00,"code overflow")
}

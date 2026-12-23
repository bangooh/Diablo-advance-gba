SECTIONS {
 . = 0x09ff0500;
 .text : { *(.text.tick) *(.text.hit) *(.text.gate) *(.text*) *(.rodata*) }
}

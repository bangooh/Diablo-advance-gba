EXTERN(drop hero monster plan npc) ENTRY(drop)
SECTIONS { . = 0x086fd278; .text : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }

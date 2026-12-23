EXTERN(check transfer)
SECTIONS { . = 0x086fbe78; .text : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }

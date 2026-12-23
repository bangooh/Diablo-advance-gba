EXTERN(town) ENTRY(town)
SECTIONS { . = 0x09aaccb4; .text : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }

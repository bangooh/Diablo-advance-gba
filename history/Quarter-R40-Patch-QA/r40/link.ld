EXTERN(step keys draw names icon stash restore row) ENTRY(step)
SECTIONS { . = 0x086fc678; .text : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }

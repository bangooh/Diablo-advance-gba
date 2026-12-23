ENTRY(_start)
SECTIONS { . = 0x0871b494; .text : { *(.text.gate) *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) } }

SECTIONS {
.extra 0x823b040 : {  gate.o(.async) extra.o(.text* .rodata*) radio.o(.text.setup98) }
.pump 0x819cf28 : { radio.o(.text.pump) fx.o(.flare) }
.work 0x823bbac : { *(.text*) *(.rodata*) *(.data*) }
.bss 0x203fbc0 (NOLOAD) : { begin = .; *(.bss*) finish = .; }
 /DISCARD/ : { *(.ARM.exidx*) *(.comment*) }
}

OUTPUT_ARCH(arm)
ENTRY(cursor_gate)
SECTIONS {
 .fan 0x0806764c : { *(.fan) }
 ASSERT(SIZEOF(.fan)<=112,"spare")
 .map 0x08067120 : { *(.map) minimap.o(.text* .rodata*) }
 ASSERT(SIZEOF(.map)<=1084,"map")
 .gate 0x0802b558 : { *(.gate) }
 .world 0x08030230 : { world.o(.text* .rodata* .aim) *(.cost) *(.worldfan) }
 .bag 0x0803a7e4 : { *(.bag) }
 .alloc 0x0803bbe8 : { *(.alloc) drops.o(.text* .rodata*) skills.o(.text* .rodata*) *(.extra) }
 .named 0x0803ef14 : { *(.named) ui.o(.text* .rodata*) }
 .random 0x08041fe8 : { *(.random) *(.queue) }
 .coins 0x08458714 : { gold.o(.text* .rodata*) *(.glue_7*) }
 .nav 0x09aac978 : { cursor.o(.text* .rodata*) }
 /DISCARD/ : { *(.ARM.attributes*) *(.comment*) *(.ARM.exidx*) }
 ASSERT(SIZEOF(.alloc)<=1256,"allocator")
 ASSERT(SIZEOF(.random)<=412,"queue")
 ASSERT(SIZEOF(.bag)<=300,"bag")
 ASSERT(SIZEOF(.named)<=300,"named")
 ASSERT(SIZEOF(.gate)<=160,"gate")
 ASSERT(SIZEOF(.world)<=668,"world")
 ASSERT(SIZEOF(.coins)<=492,"gold")
 ASSERT(SIZEOF(.nav)<=828,"cursor")
}

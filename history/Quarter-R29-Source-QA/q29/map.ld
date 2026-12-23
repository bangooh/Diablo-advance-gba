project = 0x806eecc;
original = 0x805e408;
resume = 0x8029268;
nextmove = 0x802a588;
nextframe = 0x8024520;
SECTIONS {
 .one 0x9ffb540 : { *(.hooks) *(.text*) *(.rodata*) }
 .two 0x9ffbc80 : { *(.walk) }
}

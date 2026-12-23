.syntax unified
.arm
.section .text
.global sector,init,limit,checked
@ Original function owns a 20-byte frame. Slot zero holds the squared radius.
init:
 str lr,[sp]
 cmp r3,#0
 movne lr,#0x00c00000
 ldr pc,=0x0803b848
limit:
 ldr r2,[sp,#16]
 cmp r2,#0
 ldrne r2,[sp]
 moveq r2,lr
 cmp r8,r2
 ldr pc,=0x0803b878
sector:
 @ Forward = r2. Derive absolute lateral distance in the same fixed point.
 mul r5,r4,r3
 mul r3,r0,r6
 subs r0,r3,r5
 rsbmi r0,r0,#0
 mov r6,#106
 mul r3,r6,r0
 cmp r2,#0
 bge forward
 rsb r5,r2,#0
 cmp r3,r5,lsl #8
 blo skip
 b side
forward:
 mul r5,r6,r2
 cmp r5,r0,lsl #8
 movhs r5,r8
 bhs test
 cmp r3,r2,lsl #8
 addls r5,r8,#0x400000
 bls test
side:
 add r5,r8,#0x800000
test:
 cmp r5,lr
 ldrlo pc,=0x0803b8dc
skip:
 ldr pc,=0x0803b838
checked:
 @ playerCanTarget saw raw distance in r8. Commit only on success.
 mov r8,r5
 ldr pc,=0x0803b934
.ltorg

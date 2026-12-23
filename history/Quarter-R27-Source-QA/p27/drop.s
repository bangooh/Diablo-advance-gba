.arm
@ The engine already distinguishes random unique leaders from their packs.
@ Reserve a regular item slot, with a tagged level argument local to this call.
sub r0,r6,#105
cmp r0,#71
eorhi r0,r4,#33
bhi normal
orr r5,r5,r8,lsl #8
orr r5,r5,#0x10000
mov r6,#4
mov r9,#1
b place
.org 48
ldr r4,[sp,#136]
tst r4,#0x10000
beq common
add r6,sp,#84
mov r0,r6
mov r1,#0
ldr r2,[sp,#32]
mov r3,r4,lsr #8
and r3,r3,#255
and r4,r4,#255
sub sp,sp,#8
str r4,[sp]
bl quality
add sp,sp,#8
b validate

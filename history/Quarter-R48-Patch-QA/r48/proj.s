.syntax unified
.arm
.text
@ r0 is destination, r6 is town flag. No rounding changes in dungeon.
cmp r6,#0
bne fallback
push {r0-r11,lr}
ldr r1,=0x03007100
ldmia r1,{r2-r4}
cmp r4,#0
blt miss
ldr r5,[sp,#(52+0x60)]
cmp r2,r5
bne miss
ldr r1,=0x0203c350
ldr r1,[r1]
ldr r5,[sp,#(52+0x74)]
eor r5,r5,#1
cmp r1,r5
bne miss
ldr r5,=0x0202664c
add r1,r1,r1,lsl #2
add r1,r5,r1,lsl #9
ldr r8,[sp,#(52+0x90)]
ldr r9,[sp,#(52+0x8c)]
sub r8,r8,r4,lsl #5
sub r9,r9,r3,lsl #5
mov r10,#28
loop:
.rept 4
ldmia r1!,{r2-r5}
add r4,r4,r8
add r5,r5,r9
stmia r0!,{r2-r5}
.endr
subs r10,r10,#1
bne loop
pop {r0-r11,lr}
ldr pc,=0x08022ebc
miss:
pop {r0-r11,lr}
fallback:
add r0,r0,#12
ldr pc,=0x08022d9c
.ltorg

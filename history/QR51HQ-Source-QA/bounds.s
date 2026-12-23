.syntax unified
.arm
.cpu arm7tdmi
.text
@ r1 base, r2 output, r5 width, r6 rows. Return via original veneer.
row:
add r8,r1,r5
mov r0,r1
@ Skip transparent words, counting only bytes inside this row.
bic r9,r1,#3
front:
ldr r7,[r9],#4
cmn r7,#1
bne check
cmp r9,r8
movlo r0,r9
blo front
b empty
check:
cmp r0,r8
beq empty
ldrb r7,[r0]
cmp r7,#255
addeq r0,r0,#1
beq check
right:
mov r3,r8
sub r9,r3,#1
bic r9,r9,#3
back:
ldr r7,[r9]
cmn r7,#1
moveq r3,r9
subeq r9,r9,#4
beq back
last:
ldrb r7,[r3,#-1]!
@ Handle unaligned right edge.
cmp r7,#255
bne found
b last
b back
empty:
mov r0,r8
sub r3,r8,#1
found:
sub r0,r0,r1
sub r3,r3,r1
add r3,r3,#1
orr r0,r0,r3,lsl #8
strh r0,[r2],#2
mov r1,r8
subs r6,r6,#1
bne row
mov r0,#0
bx lr

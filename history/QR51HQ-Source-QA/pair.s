.syntax unified
.arm
.cpu arm7tdmi
.text
@ Same ABI as poseSymbols. r10: low-bit-first stream, r6: valid bits.
push {r4-r11,lr}
add r1,r0,r1
ldr r9,[sp,#36]
ldr r11,[sp,#40]
sub r11,r11,#2
ldr r8,=0x0845d000
mov r6,#0
mov r10,#0
mov r12,#255
orr r12,r12,#768
mvn lr,#0
next:
cmp r0,r1
bhs ok
cmp r6,#10
blo refill
lookup:
and r7,r10,r12
add r7,r8,r7,lsl #1
ldrh r7,[r7]
and r4,r7,#15
sub r6,r6,r4
lsr r10,r10,r4
cmp r7,#0x8000
bhs pair
lsr r4,r7,#4
cmp r4,r3
ldrblo r7,[r2,r4]
strblo r7,[r0],#1
blo next
subs r4,r4,#64
blo bad
cmp r6,r4
blo more
run:
bic r5,r10,lr,lsl r4
sub r5,r5,lr,lsl r4
add r5,r0,r5
cmp r5,r1
bhi bad
sub r6,r6,r4
lsr r10,r10,r4
sub r7,r5,r0
cmp r7,#6
blo tail
align:
tst r0,#3
strbne lr,[r0],#1
bne align
sub r7,r5,#4
fill:
cmp r0,r7
strls lr,[r0],#4
cmpls r0,r7
strls lr,[r0],#4
bls fill
tail:
cmp r0,r5
strblo lr,[r0],#1
blo tail
b next
pair:
and r4,r7,#0x3f0
ldrb r4,[r2,r4,lsr #4]
strb r4,[r0],#1
bic r7,r7,#0x8000
cmp r0,r1
ldrblo r4,[r2,r7,lsr #10]
strblo r4,[r0],#1
b next
refill:
mov r4,#0
more:
cmp r9,r11
bhi bad
tst r9,#1
ldrheq r5,[r9],#2
ldrbne r5,[r9],#1
ldrbne r7,[r9],#1
orrne r5,r5,r7,lsl #8
orr r10,r10,r5,lsl r6
add r6,r6,#16
cmp r4,#0
bne run
b lookup
bad:
mvn r0,#0
pop {r4-r11,pc}
ok:
mov r0,#0
pop {r4-r11,pc}
.ltorg

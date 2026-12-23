.arm
push {r4-r8,lr}
again:
ldr r0,=0x2028a54
ldr r1,=0x203aa28
ldrh r2,[r1],#2
mov r3,#80
mov r4,#0
mov r5,#0
mov r6,#0
loop:
ldrh r7,[r1],#2
ldrb r8,[r0,#38]
cmp r8,#0
beq next
add r4,r4,#1
ldrb r8,[r0,#28]
cmp r8,#96
beq next
@ Shorter lifetime wins. Break ties with wrapping sequence age.
sub r7,r2,r7
mov r7,r7,lsl #16
mov r7,r7,lsr #16
ldrh r8,[r0,#18]
sub r8,r8,#1
cmp r8,#1200
movhs r8,#1200
subhs r8,r8,#1
rsb r8,r8,#1200
orr r7,r7,r8,lsl #16
cmp r7,r5
movhi r5,r7
movhi r6,r0
next:
add r0,r0,#40
subs r3,r3,#1
bne loop
cmp r4,#8
bls done
cmp r6,#0
beq done
str r3,[r6]
str r3,[r6,#4]
strb r3,[r6,#38]
strb r3,[r6,#29]
strh r3,[r6,#18]
ldr r0,=0x20376f4
mov r1,#1
strb r1,[r0]
b again
done:
pop {r4-r8,lr}
bx lr

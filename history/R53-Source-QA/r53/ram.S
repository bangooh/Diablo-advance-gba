.syntax unified
.cpu arm7tdmi
.section .leaf,"ax",%progbits
.balign 4
.global kimage
.thumb
kimage:
 ldrb r0,[r0]
 bx lr
.org kimage+4
 cmp r2,#0
 beq 2f
1: ldrb r3,[r0]
 strb r3,[r1]
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
2: bx lr
.org kimage+24
 push {r4}
1: ldrb r3,[r0]
 ldrb r4,[r1]
 cmp r3,r4
 bne 2f
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
 movs r0,#0
 pop {r4}
 bx lr
2: lsls r0,r2,#8
 orrs r0,r3
 pop {r4}
 bx lr
.org kimage+56
 push {r4}
 ldr r4,3f
 cmp r1,#0
 beq 2f
1: ldrb r3,[r0]
 eors r2,r3
 muls r2,r4
 adds r0,#1
 subs r1,#1
 bne 1b
2: movs r0,r2
 pop {r4}
 bx lr
.balign 4
3: .word 16777619
.org kimage+92

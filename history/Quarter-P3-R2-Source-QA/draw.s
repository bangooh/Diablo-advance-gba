.syntax unified
.arm
@ Share the existing unsigned quotient routine and reconstruct the remainder.
.org 0x6e2c
quotient:
.org 0x6f3c
 push {r0-r2,lr}
 bl quotient
 pop {r1-r3,lr}
 mul ip,r0,r2
 sub r1,r1,ip
 str r1,[r3]
 bx lr
.org 0x6f5c
loop:
 ldrb r7,[r4,r1,asr #16]
 add r1,r1,r9
 ldrb r8,[r4,r1,asr #16]
 add r1,r1,r9
 ldrb r7,[r3,r7]
 ldrb r8,[r3,r8]
 orrs r5,r7,r8
 beq skip
 cmp lr,#0
 beq blend
 ldr r6,[sp,#52]
 ldrh r2,[r0]
 ldrh r5,[r0,#2]
 cmp r6,r2
 movge r7,#0
 cmp r6,r5
 movge r8,#0
 orrs r5,r7,r8
 beq skip
blend:
 ldrh r5,[fp]
 ldr r6,pal
 and r2,r5,#255
 mov r5,r5,lsr #8
 cmp r7,#0
 addne r7,r6,r7,lsl #8
 ldrbne r2,[r7,r2]
 cmp r8,#0
 addne r8,r6,r8,lsl #8
 ldrbne r5,[r8,r5]
 orr r5,r2,r5,lsl #8
 strh r5,[fp]
skip:
 add fp,fp,#2
 add r0,r0,#4
 subs ip,ip,#2
 cmp ip,#2
 bge loop
 ldr pc,finish
pal: .word 0x081922a6
finish: .word 0x0805dee8

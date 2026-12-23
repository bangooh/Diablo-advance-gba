.syntax unified
.arm
@ r1=out r2=distance r0=length. Sequential byte loads preserve overlapping matches.
.org 0x1a60c
 sub r2,r1,r2
 cmp r0,#8
 bhs widecopy
 add r3,r1,r0
copy:
 ldrb r6,[r2],#1
 strb r6,[r1],#1
 cmp r1,r3
 blo copy
 b copied
.org 0x1a7f8
 bl zero
 b 0x1a80c
.org 0x1a88c
 ldr r4,reverse
 add r4,r4,sl,lsl #1
 ldrh ip,[r4]
 rsb r4,r9,#9
 mov ip,ip,lsr r4
 ldr r3,[sp,#8]
 add r0,r3,ip,lsl #1
 ldr r4,[sp,#4]
 add r3,r2,r5
 add r3,r4,r3,lsl #1
 ldrh r3,[r3]
 orr r3,r3,r9,lsl #9
 cmp r7,#64
 bls fill8
 strh r3,[r0],r1
 cmp r7,#256
 strhls r3,[r0],r1
 strhlo r3,[r0],r1
 strhlo r3,[r0],r1
 ldrh lr,[r6]
 b 0x1a870
reverse: .word 0x09a2e000
.org 0x5de54
 sub ip,r2,ip
 sub r4,r4,sl
 ldr r3,[sp,#68]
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
 sub ip,ip,#2
 cmp ip,#2
 bge loop
 ldr r2,[sp,#56]
 sub r3,r0,r2
 mov r3,r3,lsr #1
 ldr r2,[sp,#72]
 sub r5,r2,ip
 add r4,r4,sl
 b 0x5df1c
pal: .word 0x081922a6
.org 0x1a2d400
zero:
 cmp r6,#0
 beq mustclear
 .irp off,20,22,24,26,28,30
 ldrh r3,[r9,#\off]
 cmp r3,#0
 bne mustclear
 .endr
 bx lr
mustclear:
 tst r8,#3
 bne narrow
 mov r2,#0
 mov r3,#0
 mov r4,#0
 mov r5,#0
 mov r6,#0
 mov r7,#0
 mov ip,#0
 mov r1,r8
 add r0,r8,#1024
wide:
 stmia r1!,{r2-r7}
 stmia r1!,{r2,r3}
 cmp r1,r0
 blo wide
 bx lr
narrow:
 add r2,r8,r1
 add r1,r1,#2
 cmp r1,#1024
 strh r0,[r2]
 bne narrow
 bx lr

widecopy:
 add r3,r1,r0
 sub ip,r3,#8
many:
 .rept 8
 ldrb r6,[r2],#1
 strb r6,[r1],#1
 .endr
 cmp r1,ip
 bls many
 cmp r1,r3
 blo copy
copied:
 sub r1,r1,r0
 b 0x1a634

fill8:
 .rept 8
 strh r3,[r0],r1
 .endr
 add ip,ip,r7,lsl #3
 cmp ip,#512
 blo fill8
 ldrh lr,[r6]
 b 0x1a870

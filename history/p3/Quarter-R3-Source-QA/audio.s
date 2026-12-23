.syntax unified
.arm
@ Replace the inner loop, leaving block headers and wrap logic untouched.
 sub r1,r1,#8
 ldr r6,[sp,#8]
byte:
 ldrb ip,[r2],#1
 mov r7,#4
sample:
 mul r0,lr,r8
 mla r0,r3,sl,r0
 and r4,ip,#3
 mov r4,r4,lsl #1
 sub r4,r4,#3
 mul lr,r9,r4
 add r0,r0,#128
 add r0,lr,r0,asr #8
 cmp r0,r5
 movlt r0,r5
 cmp r0,fp
 movgt r0,fp
 mov lr,r3
 mov r3,r0
 add r4,r0,lr
 add r4,r4,#64
 mov r4,r4,lsr #7
 and r4,r4,#255
 add r0,r0,#32
 mov r0,r0,lsr #6
 orr r4,r4,r0,lsl #8
 strh r4,[r1],#2
 mov ip,ip,lsr #2
 subs r7,r7,#1
 bne sample
 cmp r2,r6
 bne byte
 b resume
.org 0xb0
resume:

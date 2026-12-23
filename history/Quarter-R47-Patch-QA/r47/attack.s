.syntax unified
.arm
.include "table.inc"
.text
.global advance, mix, play, damage
advance:
 strb r1,[r7,#30]
 cmp r0,#2
 bne resume
 push {r0-r3,r12,lr}
 ldrb r2,[r5,#7]
 add r1,r1,#1
 cmp r12,#18
 moveq r2,#2
 cmp r1,r2
 ldrbeq r0,[r7,#28]
 moveq lr,pc
 beq 1f
 pop {r0-r3,r12,lr}
resume:
 cmp r0,#1
 ldr pc,=0x080403b8

@ Type selects a pair of MPQ clips. Do not touch the gameplay RNG.
play:
1:
 mov r1,#0
damage:
 mov r12,r1
 cmp r0,#248
 bxhi lr
 ldr r1,=0x03007118
 ldr r1,[r1]
 cmp r1,#0
 bxeq lr
 ldr r1,=0x02025fac
 ldr r1,[r1]
 cmp r1,#0
 bxne lr
 push {r4-r7,lr}
 cmp r12,#0
 ldreq r1,=clips
 addeq r1,r1,r0,lsl #4
 ldrne r1,=events
 addne r1,r1,r0,lsl #5
 cmp r12,#2
 addeq r1,r1,#16
 ldr r2,=0x04000100
 ldrh r3,[r2]
 eor r3,r3,r3,lsr #5
 tst r3,#8
 addne r1,r1,#8
 ldr r4,[r1]
 ldrh r5,[r1,#4]
 ldrh r6,[r1,#6]
 ldr r2,=0x04000208
 ldrh r7,[r2]
 mov r0,#0
 strh r0,[r2]
 ldr r1,=0x0203ff28
 ldr r3,[r1,#8]
 cmp r3,#0
 beq store
 ldr r0,[r1,#20]
 cmp r0,#0
 addeq r1,r1,#12
 beq store
 @ Prioritize death over hit over attack. Preserve the dedicated spell voice.
 ldr r0,[r1]
 ldr r3,[r1,#12]
 mov r0,r0,lsr #8
 mov r3,r3,lsr #8
 cmp r3,#0
 beq first
 cmp r0,r3
 bhi second
 blo first
 ldr r0,[r1,#8]
 ldr r3,[r1,#20]
 cmp r0,r3
 bhi second
first:
 ldr r0,[r1]
 cmp r0,#256
 blo done
 mov r0,r0,lsr #8
 cmp r0,r6,lsr #8
 bhi done
 b store
second:
 ldr r0,[r1,#12]
 mov r0,r0,lsr #8
 cmp r0,r6,lsr #8
 bhi done
 add r1,r1,#12
store:
 str r6,[r1]
 str r4,[r1,#4]
 str r5,[r1,#8]
done:
 strh r7,[r2]
 pop {r4-r7,pc}

@ Keep stock mixer for packed effects. The new clips use signed 8-bit 6144 Hz.
mix:
 push {r4-r11,lr}
 ldr r4,[r1]
 cmp r4,#256
 ldrlo pc,=0x09a2c434
 cmp r4,#512
 bhs ima
 ldr r4,[r1,#4]
 ldr r5,=0x03007118
 ldr r5,[r5]
 cmp r5,#8
 movhi r5,#8
 add r6,r0,#256
loop:
 ldrsb r7,[r4],#1
 ldrsb r8,[r0]
 mul r9,r7,r5
 add r8,r8,r9,asr #3
 cmp r8,#127
 movgt r8,#127
 cmn r8,#128
 mvnlt r8,#127
 and r10,r8,#255
 ldrsb r7,[r4],#1
 ldrsb r8,[r0,#1]
 mul r9,r7,r5
 add r8,r8,r9,asr #3
 cmp r8,#127
 movgt r8,#127
 cmn r8,#128
 mvnlt r8,#127
 orr r10,r10,r8,lsl #8
 strh r10,[r0],#2
 cmp r0,r6
 blo loop
 str r4,[r1,#4]
 ldr r4,[r1,#8]
 sub r4,r4,#1
 str r4,[r1,#8]
 pop {r4-r11,pc}


@ One 132-byte ADPCM block yields 256 samples. Table contains signed delta
@ and next index * 16, so no decoder state is kept between IRQs.
ima:
 ldr r4,[r1,#4]
 ldr r5,=0x03007118
 ldr r5,[r5]
 cmp r5,#8
 movhi r5,#8
 ldrsh r6,[r4]
 ldrh r7,[r4,#2]
 lsl r7,r7,#4
 add r4,r4,#4
 add r8,r4,#128
 ldr r9,=steps
 push {r2,r3}
.macro nibble off
 add r7,r7,r2
 ldr r2,[r9,r7,lsl #2]
 add r6,r6,r2,asr #12
 mov r7,r2,lsl #20
 mov r7,r7,lsr #20
 cmp r6,#32768
 movge r6,#32768
 subge r6,r6,#1
 cmn r6,#32768
 mvnlt r6,#32768
 addlt r6,r6,#1
 mul r2,r6,r5
 ldrsb r3,[r0,#\off]
 add r3,r3,r2,asr #11
 cmp r3,#127
 movgt r3,#127
 cmn r3,#128
 mvnlt r3,#127
.endm
imaLoop:
 ldrb r10,[r4],#1
 mov r2,r10,lsr #4
 nibble 0
 and r11,r3,#255
 and r2,r10,#15
 nibble 1
 orr r11,r11,r3,lsl #8
 strh r11,[r0],#2
 cmp r4,r8
 blo imaLoop
 pop {r2,r3}
 str r4,[r1,#4]
 ldr r4,[r1,#8]
 sub r4,r4,#1
 str r4,[r1,#8]
 pop {r4-r11,pc}
.ltorg

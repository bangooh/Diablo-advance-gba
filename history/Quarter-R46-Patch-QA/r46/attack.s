.syntax unified
.arm
.include "table.inc"
.text
.global advance, mix, play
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
 ldr r1,=clips
 add r1,r1,r0,lsl #4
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
 @ Keep active spell / damage effects. Replace the older attack tail.
 ldr r0,[r1]
 cmp r0,#256
 blo second
 ldr r0,[r1,#12]
 cmp r0,#256
 blo store
 ldr r0,[r1,#20]
 cmp r3,r0
 bls store
second:
 ldr r0,[r1,#12]
 cmp r0,#256
 blo done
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
.ltorg

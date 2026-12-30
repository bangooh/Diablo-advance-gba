.syntax unified
.thumb
.macro entry name
.global \name
.thumb_func
\name:
.endm
entry setupGate
 bl setup98
 movs r0,#5
 pop {r4,r5,r6}
 pop {r1}
 bx r1
entry stopGate
 push {lr}
 bl stop98
 pop {r3}
 mov lr,r3
 movs r2,#1
 negs r2,r2
 ldr r3,=0x400012a
 strh r2,[r3]
 ldr r3,=0x9aab905
 bx r3
entry titleGate
 bl title
 cmp r0,#0
 beq normal
 ldr r3,=0x9aac3a9
 bx r3
normal:
 ldr r3,=0x9aac317
 bx r3
entry pumpGate
 push {r4-r7,lr}
 ldr r4,=0x203ffe0
 bl pump
 movs r5,r0
 adds r0,#2
 beq cable
 cmp r0,#1
 beq done
 sub sp,#20
 ldrb r3,[r4,#12]
 ldr r2,=0x9aabb03
 bx r2
done:
 pop {r4-r7}
 pop {r0}
 bx r0
cable:
 movs r0,#128
 ldrh r3,[r4,#8]
 ldr r2,=0x9aabad5
 bx r2
entry postGate
 ldr r3,=mode
 ldrb r3,[r3]
 cmp r3,#0
 bne skip
 ldr r3,=0x9aab961
 bl call3
 ldr r3,=0x400012a
 strh r0,[r3]
 ldr r3,=0x9aabbc3
 bx r3
skip:
 bl next98
 cmp r0,#0
 blt empty
 movs r5,r0
 ldr r4,=0x203ffe0
 ldrb r3,[r4,#12]
 ldr r2,=0x9aabb03
 bx r2
empty:
 ldr r3,=0x9aabbf1
call3:
 bx r3
entry __aeabi_uidiv
 ldr r3,=0x8239dd8
 bx r3
entry __aeabi_uidivmod
 ldr r3,=0x8239ed4
 bx r3
.ltorg
entry memset
 ldr r3,=0x8239c79
 bx r3
entry memcpy
 ldr r3,=0x823946d
 bx r3
.ltorg
@ The RFU does not produce the cable completion interrupt.
entry waitGate
 ldr r3,=waiting
 ldrb r3,[r3]
 cmp r3,#0
 bne exitWait
 ldr r3,=mode
 ldrb r3,[r3]
 cmp r3,#0
 beq cableWait
 ldrb r3,[r4,#22]
 cmp r3,#0
 bne exitWait
 ldrb r3,[r4,#19]
 cmp r3,#0
 beq exitWait
 ldr r3,=0x2025fac
 ldr r3,[r3]
 cmp r3,#0
 bne exitWait
 cmp r6,#2
 bhs exitWait
 ldr r0,=0x9aac571
 bx r0
cableWait:
 @ Keep map negotiation and full monster snapshots at legacy burst size.
 ldrb r3,[r4,#22]
 cmp r3,#0
 bne bulkWait
 ldrb r3,[r4,#19]
 cmp r3,#0
 bne bulkWait
 @ Reserve one position or pose word per three regular cable sends.
 ldrb r3,[r4,#29]
 cmp r3,#0
 bne pacingDone
 movs r3,#3
 strb r3,[r4,#29]
pacingDone:
 cmp r6,#0
 bhs exitWait
bulkWait:
 ldrh r3,[r4,#26]
 cmp r3,#0
 bne exitWait
 ldr r3,=1500
 ldr r2,=0x4000202
 ldr r0,=0x9aac537
 bx r0
exitWait:
 ldr r0,=0x9aac545
 bx r0
.ltorg
.section .async,"ax"
.arm
.align 2
.macro point name, dest
.global \name
\name:
 push {r0-r3,r12,lr}
 bl service
 pop {r0-r3,r12,lr}
 ldr pc,=\dest
.endm
point scene,0x80507e8
point floorA,0x80532fc
point floorB,0x80537c4
point floorC,0x8053e44
point floorD,0x806eebc
point floorE,0x8054978
point hudA,0x805104c
point hudB,0x8051574
point endRender,0x806eec4
service:
 ldr r0,=0x203ffe0
 ldr r1,[r0]
 ldr r2,=0x66334d50
 cmp r1,r2
 bxne lr
 ldr r1,=mode
 ldrb r1,[r1]
 cmp r1,#0
 ldrbeq r1,[r0,#22]
 cmpeq r1,#0
 ldrbeq r1,[r0,#19]
 cmpeq r1,#0
 ldrheq r1,[r0,#26]
 cmpeq r1,#0
 bxne lr
 ldr r1,=waiting
 ldrb r1,[r1]
 cmp r1,#0
 ldreq r1,=0x2025fac
 ldreq r1,[r1]
 cmpeq r1,#0
 bxne lr
 ldr r1,=0x4000202
 ldrh r1,[r1]
 tst r1,#128
 bxeq lr
 ldrb r1,[r0,#29]
 cmp r1,#0
 moveq r1,#3
 strbeq r1,[r0,#29]
 ldr r1,=0x9aabacd
 bx r1
.ltorg
.align 2
.global quad
quad:
 mov r6,r0
 add r4,sp,#428
 push {r4-r11}
 ldr r0,=0x2025f94
 ldm r0,{r9,r10}
 ldr r0,=0x2028a4c
 ldr r0,[r0]
 ldr r1,=0x80942d0
 add r2,r1,r0,lsl #1
 ldrsh r7,[r2]
 add r0,r0,#64
 and r0,r0,#255
 add r1,r1,r0,lsl #1
 ldrsh r8,[r1]
 ldr r11,=0x10624dd3
 mov r5,#4
vertex:
 ldmia r6!,{r0-r3,r12}
 sub r0,r0,r10
 sub r2,r2,r9
 mov r3,r3,lsl #5
 mov r12,r12,lsl #5
 str r3,[r4,#12]
 str r12,[r4,#16]
 mul r3,r2,r7
 mul r12,r0,r8
 sub r12,r12,r3
 mov r12,r12,asr #8
 str r12,[r4]
 mul r3,r0,r7
 mla r0,r2,r8,r3
 mov r12,#231
 orr r12,r12,#512
 movs r0,r0,asr #8
 mul r3,r0,r12
 mvn r2,#230
 sub r2,r2,#768
 addmi r3,r3,r2
 smull r14,r3,r11,r3
 mov r14,r3,asr #6
 add r14,r14,r3,lsr #31
 add r14,r14,#174
 add r14,r14,#512
 str r14,[r4,#8]
 mul r3,r1,r12
 mov r1,#157
 orr r1,r1,#512
 mlas r3,r0,r1,r3
 addmi r3,r3,r2
 smull r14,r3,r11,r3
 mov r14,r3,asr #6
 add r14,r14,r3,lsr #31
 str r14,[r4,#4]
 add r4,r4,#20
 subs r5,r5,#1
 bne vertex
 pop {r4-r11}
 add r7,sp,#328
 ldr r0,=0x805ecff
 bx r0
.ltorg
.space 76

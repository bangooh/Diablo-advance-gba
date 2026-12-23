@ Opaque wall span, one byte per pixel into an EWRAM terrain row.
@ int wallSpanAsm(u8*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count)
@ uv packs u (5.11) in the high half and v (7.9) in the low half of one
@ register, so a single add steps both and u wraps every 32 texels; z is
@ 16.16. Writes texel and depth
@ where z is nearer than the stored depth. Returns nonzero if it wrote.
.syntax unified
.cpu arm7tdmi
.arm
.section .text
.balign 4
.global wallSpanAsm
wallSpanAsm:
 push {r4-r11,lr}
 ldr lr,=wallRawShadeLut
 ldr lr,[lr]
 ldr r4,[sp,#36]
 ldr r5,[sp,#40]
 ldr r6,[sp,#44]
 ldr r7,[sp,#48]
 mov r8,#127
 mov r12,#0
 cmp lr,#0
 beq 4f
1:
 ldrh r9,[r1],#2
 mov r10,r5,lsr #16
 cmp r9,r10
 bls 2f
 strh r10,[r1,#-2]
 and r10,r8,r3,lsr #9
 mov r11,r3,lsr #27
 add r10,r11,r10,lsl #5
 ldrb r10,[r2,r10]
 cmp lr,#0
 ldrbne r10,[lr,r10]
 strb r10,[r0]
 mov r12,#1
2:
 add r0,r0,#1
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne 1b
 mov r0,r12
 pop {r4-r11,lr}
 bx lr

4:
 ldrh r9,[r1],#2
 mov r10,r5,lsr #16
 cmp r9,r10
 bls 5f
 strh r10,[r1,#-2]
 and r10,r8,r3,lsr #9
 mov r11,r3,lsr #27
 add r10,r11,r10,lsl #5
 ldrb r10,[r2,r10]
 strb r10,[r0]
 mov r12,#1
5:
 add r0,r0,#1
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne 4b
 mov r0,r12
 pop {r4-r11,lr}
 bx lr

@ Same span for faces with transparent texels (255): those keep both the
@ pixel and the depth behind them.
.balign 4
.global wallSpanAsmKeyed
wallSpanAsmKeyed:
 push {r4-r11,lr}
 ldr r4,[sp,#36]
 ldr r5,[sp,#40]
 ldr r6,[sp,#44]
 ldr r7,[sp,#48]
 mov r8,#127
 mov r12,#0
.LwallKeyedLoop:
1:
 ldrh r9,[r1],#2
 mov r10,r5,lsr #16
 cmp r9,r10
 bls 2f
 and r9,r8,r3,lsr #9
 mov r11,r3,lsr #27
 add r9,r11,r9,lsl #5
 ldrb r9,[r2,r9]
 cmp r9,#255
 beq 2f
 strh r10,[r1,#-2]
 strb r9,[r0]
 mov r12,#1
2:
 add r0,r0,#1
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne 1b
 mov r0,r12
 pop {r4-r11,lr}
 bx lr

@ Exact packed-UV empty-rectangle rejection for the native door frame.
@ The lower opening is u=[8,24), v=[35,80). Boundary/arch blocks use the
@ unchanged keyed loop; an empty block never reads/writes depth or color.
.balign 4
.global wallFrameSpanAsm
wallFrameSpanAsm:
 push {r4-r11,lr}
 ldr r4,[sp,#36]
 ldr r5,[sp,#40]
 ldr r6,[sp,#44]
 ldr r7,[sp,#48]
 mov r8,#127
 mov r12,#0
 sub r9,r7,#1
 mla r9,r4,r9,r3
 and r10,r8,r3,lsr #9
 sub r10,r10,#35
 cmp r10,#45
 bhs .LwallKeyedLoop
 and r10,r8,r9,lsr #9
 sub r10,r10,#35
 cmp r10,#45
 bhs .LwallKeyedLoop
 mov r10,r3,lsr #27
 sub r10,r10,#8
 cmp r10,#16
 bhs .LwallKeyedLoop
 mov r10,r9,lsr #27
 sub r10,r10,#8
 cmp r10,#16
 bhs .LwallKeyedLoop
 mov r0,#0
 pop {r4-r11,lr}
 bx lr

@ Near faces at half resolution: one sample per pixel pair fills that pair
@ in this row and the row below, each behind its own depth test.
@ int wallDualSpanAsm(u16*out,u16*depth,const u8*tex,unsigned uv,int duv,int z,int dz,int count)
@ out: halfword per sample (texel in both bytes), the row below at +240;
@ depth: word per sample (z in both halves), the row below at +480.
@ The keyed entry skips texel 255 (nothing written there).
.macro DUALSPAN keyed
 push {r4-r11,lr}
 ldr r4,[sp,#36]
 ldr r5,[sp,#40]
 ldr r6,[sp,#44]
 ldr r7,[sp,#48]
 mov r8,#480
 mov r12,#0
.if !\keyed
 ldr r9,=wallRawShadeLut
 ldr r9,[r9]
 cmp r9,#0
 beq wallDualRawLoop
.endif
1:
 mov r10,r5,lsr #16
 ldrh r9,[r1]
 ldrh lr,[r1,r8]
 cmp r9,r10
 movls r9,#0
 cmp lr,r10
 movls lr,#0
 orrs r11,r9,lr
 beq 3f
 and r11,r3,#0xFE00
 mov r11,r11,lsr #4
 add r11,r11,r3,lsr #27
 ldrb r11,[r2,r11]
 ldr r8,=wallRawShadeLut
 ldr r8,[r8]
 cmp r8,#0
 ldrbne r11,[r8,r11]
 mov r8,#480
.if \keyed
 cmp r11,#255
 beq 3f
.endif
 orr r10,r10,r10,lsl #16
 orr r11,r11,r11,lsl #8
 cmp r9,#0
 strne r10,[r1]
 strhne r11,[r0]
 cmp lr,#0
 strne r10,[r1,r8]
 strhne r11,[r0,#240]
 mov r12,#1
3:
 add r0,r0,#2
 add r1,r1,#4
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne 1b
 mov r0,r12
 pop {r4-r11,lr}
 bx lr
.endm
.balign 4
.global wallDualSpanAsm
wallDualSpanAsm:
 DUALSPAN 0
.balign 4
.global wallDualSpanAsmKeyed
wallDualSpanAsmKeyed:
 DUALSPAN 1

.balign 4
wallDualRawLoop:
 mov r10,r5,lsr #16
 ldrh r9,[r1]
 ldrh lr,[r1,r8]
 cmp r9,r10
 movls r9,#0
 cmp lr,r10
 movls lr,#0
 orrs r11,r9,lr
 beq 3f
 and r11,r3,#0xFE00
 mov r11,r11,lsr #4
 add r11,r11,r3,lsr #27
 ldrb r11,[r2,r11]
 orr r10,r10,r10,lsl #16
 orr r11,r11,r11,lsl #8
 cmp r9,#0
 strne r10,[r1]
 strhne r11,[r0]
 cmp lr,#0
 strne r10,[r1,r8]
 strhne r11,[r0,#240]
 mov r12,#1
3:
 add r0,r0,#2
 add r1,r1,#4
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne wallDualRawLoop
 mov r0,r12
 pop {r4-r11,lr}
 bx lr

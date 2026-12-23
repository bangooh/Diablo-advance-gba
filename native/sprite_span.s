.syntax unified
.cpu arm7tdmi
.arm
.section .text,"ax",%progbits
.align 2
/* Painter-ordered EWRAM byte spans. Both callers use the same Q16
 * sampling and colour key. Terrain depth is optional and read-only.
 * r0 destination, r1 depth or NULL, r2 source row, r3 palette
 * stack source coordinate, step, positive pixel count, actor depth. */
.macro SPRITE_PIXEL depth, off
.if \depth
 ldrh ip,[r1],#2
 cmp r7,ip
 /* If the signed depth test fails, r7 >= a zero-extended halfword,
  * so carry stays set and LO below cannot write a hidden pixel. */
 ldrblt ip,[r2,r4,lsr #16]
 cmplt ip,#255
.else
 ldrb ip,[r2,r4,lsr #16]
 cmp ip,#255
.endif
 ldrblo ip,[r3,ip]
 strblo ip,[r0,#\off]
 add r4,r4,r5
.endm

.global spriteSpanAsm
.global spriteActorSpanAsm
.type spriteSpanAsm,%function
.type spriteActorSpanAsm,%function
spriteActorSpanAsm:
spriteSpanAsm:
 push {r4-r7}
 add ip,sp,#16
 ldmia ip,{r4-r7}
 cmp r1,#0
 beq .Lplain
 /* Enter the last 1..4 pixels first. Bias the base back by the
  * skipped offsets so the first store still targets the exact start. */
 rsb ip,r6,#0
 and ip,ip,#3
 sub r0,r0,ip
 rsb ip,ip,ip,lsl #3
 add pc,pc,ip,lsl #2
 nop
.Ldepth:
 .irp off,0,1,2,3
 SPRITE_PIXEL 1,\off
 .endr
 .if (. - .Ldepth) != 112
 .error "Depth pixel stride changed"
 .endif
 add r0,r0,#4
 subs r6,r6,#4
 bgt .Ldepth
 pop {r4-r7}
 bx lr
.Lplain:
 cmp r3,#1
 blo .Lidentity
 beq .Lsolid
 rsb ip,r6,#0
 and ip,ip,#3
 sub r0,r0,ip
 add ip,ip,ip,lsl #2
 add pc,pc,ip,lsl #2
 nop
.Lunclipped:
 .irp off,0,1,2,3
 SPRITE_PIXEL 0,\off
 .endr
 .if (. - .Lunclipped) != 80
 .error "Plain pixel stride changed"
 .endif
 add r0,r0,#4
 subs r6,r6,#4
 bgt .Lunclipped
 pop {r4-r7}
 bx lr
/* Unshaded, unoccluded spell row. The build verifies that every visible
 * texel is already a hardware palette index. Key 255 is clear. */
.Lidentity:
 rsb ip,r6,#0
 and ip,ip,#3
 sub r0,r0,ip
 add pc,pc,ip,lsl #4
 nop
.Ldirect:
 .irp off,0,1,2,3
 ldrb ip,[r2,r4,lsr #16]
 cmp ip,#255
 strbne ip,[r0,#\off]
 add r4,r4,r5
 .endr
 .if (. - .Ldirect) != 64
 .error "Identity pixel stride changed"
 .endif
 add r0,r0,#4
 subs r6,r6,#4
 bgt .Ldirect
 pop {r4-r7}
 bx lr
.Lsolid:
 rsb ip,r6,#0
 and ip,ip,#3
 sub r0,r0,ip
 add ip,ip,ip,lsl #1
 add pc,pc,ip,lsl #2
 nop
.Lopaque:
 .irp off,0,1,2,3
 ldrb ip,[r2,r4,lsr #16]
 strb ip,[r0,#\off]
 add r4,r4,r5
 .endr
 add r0,r0,#4
 subs r6,r6,#4
 bgt .Lopaque
 pop {r4-r7}
 bx lr
.size spriteActorSpanAsm,.-spriteActorSpanAsm
.size spriteSpanAsm,.-spriteSpanAsm

/* Minimum unsigned Z in each 16 by 16 block of one 240 by 16 band.
 * Both inputs point to regular RAM. Each depth sample is consumed once. */
.section .romtext,"ax",%progbits
.global spriteDepthMinBand
.type spriteDepthMinBand,%function
spriteDepthMinBand:
 push {r4,r5,r7}
 mov r2,#15
1:
 mov r3,#16
 mvn r4,#0
2:
 mov r7,#8
3:
 .rept 2
 ldrh r5,[r0],#2
 cmp r5,r4
 movlo r4,r5
 .endr
 subs r7,r7,#1
 bne 3b
 add r0,r0,#448
 subs r3,r3,#1
 bne 2b
 strh r4,[r1],#2
 sub r0,r0,#7680
 add r0,r0,#32
 subs r2,r2,#1
 bne 1b
 pop {r4,r5,r7}
 bx lr
.size spriteDepthMinBand,.-spriteDepthMinBand


/* Duplicate one opaque index into two adjacent pixels on two rows. */
.syntax unified
.cpu arm7tdmi
.arm
.section .text,"ax",%progbits
.balign 4
.global flamePairs
.type flamePairs,%function
flamePairs:
 push {r4}
 ldr r4,[sp,#4]
1:
 ldrb ip,[r1,r2,lsr #16]
 cmp ip,#255
 orrne ip,ip,ip,lsl #8
 strhne ip,[r0,#240]
 strhne ip,[r0]
 add r0,r0,#2
 add r2,r2,r3
 subs r4,r4,#1
 bne 1b
 pop {r4}
 bx lr
.size flamePairs,.-flamePairs

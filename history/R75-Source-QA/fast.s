.syntax unified
.arm
.section .speed,"ax"
.global reset,blit
reset:
 ldr r1,=0x2024f58
 ldrb r1,[r1]
 cmp r1,#1
 bne full
 ldr r1,=0x203af64
 ldr r2,[r1]
 cmp r2,#0
 ldreq r2,[r1,#4]
 cmpeq r2,#0
 ldreq r2,[r1,#8]
 cmpeq r2,#0
 ldreq r2,[r1,#12]
 cmpeq r2,#0
 bne full
 ldr r1,=0x2025fac
 ldr r1,[r1]
 cmp r1,#0
 bne full
 ldr r0,=0x80532bc
 mov lr,pc
 bx r0
 ldr pc,=0x8020dbc
full:
 ldr r0,=0x202ba3c
 bl zero
 ldr r0,=0x80532bc
 mov lr,pc
 bx r0
 ldr r0,=0x2000010
 push {r4-r11,lr}
 mvn r1,#0
 mvn r2,#0
 mvn r3,#0
 mvn r4,#0
 mvn r5,#0
 mvn r6,#0
 mvn r7,#0
 mvn r8,#0
 mvn r9,#0
 mvn r10,#0
 mvn r11,#0
 mvn r12,#0
 mov lr,#56
 b clear
blit:
 ldr r0,=0x203af64
 ldr r1,[r0]
 ldr r2,[r0,#4]
 orrs r1,r1,r2
 ldreq r1,[r0,#8]
 cmpeq r1,#0
 ldreq r1,[r0,#12]
 cmpeq r1,#0
 ldreq r1,=0x2025fac
 ldreq r1,[r1]
 cmpeq r1,#0
 ldr r0,=0x2025f6c
 ldr r0,[r0]
 bne copy
 bl zero
 ldr pc,=0x8020f10
zero:
 push {r4-r11,lr}
 mov r1,#0
 mov r2,#0
 mov r3,#0
 mov r4,#0
 mov r5,#0
 mov r6,#0
 mov r7,#0
 mov r8,#0
 mov r9,#0
 mov r10,#0
 mov r11,#0
 mov r12,#0
 mov lr,#28
clear:
 .rept 20
 stmia r0!,{r1-r12}
 .endr
 subs lr,lr,#1
 bne clear
 cmp r1,#0
 pop {r4-r11,lr}
 bxeq lr
 ldr pc,=0x8020dbc
copy:
 ldr r3,=0x202ba3c
 mvn r1,#255
 mov r2,#6720
 ldr pc,=0x8020edc
.ltorg
@ The existing Thumb code finds the exact circle endpoints. Consume the
@ remaining tiles of this row in ARM state, keeping sub-tile dither and fog.
.global lighting
lighting:
 push {r8-r11,lr}
 ldr r8,[sp,#108]
 ldr r9,=0x2027a50
 ldr r10,[sp,#116]
 ldrh r10,[r10]
 ldr r11,[sp,#104]
tile:
 ldr r0,[sp,#88]
 ldrb r2,[r0,r7]
 cmp r2,#2
 moveq r2,#0
 beq draw
 cmp r2,#0
 bne fog
 ldr r0,[sp,#76]
 cmp r0,#3
 bgt fog
 ldr r0,[sp,#64]
 add r0,r0,r7,lsl #1
 ldrh r0,[r0]
 sub r0,r0,#256
 cmp r0,#14
 beq fog
 ldr r0,[sp,#72]
 add r0,r0,r7
 ldr r1,=0x203b02c
 ldrb r2,[r1,r0,lsr #3]
 and r1,r7,#7
 mov r2,r2,lsr r1
 tst r2,#1
 beq skip
 b draw
fog:
 ldr r0,[sp,#72]
 add r0,r0,r7
 ldr r1,=0x203b02c
 ldrb r2,[r1,r0,lsr #3]
 and r1,r7,#7
 mov r2,r2,lsr r1
draw:
 and r2,r2,#1
 ldr r3,=0x82571c2
 rsbs r2,r2,#0
 and r2,r2,r3
 ldr r3,[sp,#92]
 cmp r3,r7,lsl #2
 movlt r3,r7,lsl #2
 add r0,r7,#1
 lsl r0,r0,#2
 ldr r1,[sp,#84]
 add r1,r1,#1
 cmp r1,r0
 movgt r1,r0
pixel:
 mla r0,r6,r6,r4
 ldrb r0,[r9,r0,lsr #12]
 cmp r2,#0
 ldrbne r0,[r2,r0]
 tst r3,#1
 andeq r5,r10,#255
 movne r5,r10,lsr #8
 add r5,r5,r0
 cmp r5,#60
 bhs advance
 and r5,r5,#60
 and r0,r3,#3
 orr r0,r0,r11
 orr r0,r0,r5,lsl #2
 and r5,r3,#63
 strb r0,[r8,r5]
advance:
 add r6,r6,#64
 add r3,r3,#1
 cmp r3,r1
 blt pixel
 b step
skip:
 ldr r0,[sp,#92]
 cmp r0,r7,lsl #2
 movlt r0,r7,lsl #2
 add r1,r7,#1
 rsb r0,r0,r1,lsl #2
 add r6,r6,r0,lsl #6
step:
 ldr r0,[sp,#80]
 cmp r7,r0
 add r7,r7,#1
 blt tile
 pop {r8-r11,lr}
 ldr r0,=0x806324b
 bx r0
.ltorg
end_light:
.global setup
setup:
 push {r4-r8,lr}
 sub sp,sp,#400
 adr r2,lighting
 mov r3,sp
 .rept 20
 ldmia r2!,{r4-r8}
 stmia r3!,{r4-r8}
 .endr
 adr lr,done_light
 push {r4-r7,lr}
 sub sp,sp,#100
 mov r3,#63
 mov r2,r0
 ldr ip,=0x80631f9
 bx ip
done_light:
 add sp,sp,#400
 pop {r4-r8,lr}
 bx lr
.ltorg
.global map_run,map_return,map_blob
map_run:
 sub sp,sp,#768
 adr r0,map_blob
 mov r1,sp
 mov r11,#24
loadmap:
 ldmia r0!,{r2-r4,r6,r7,r9,ip,lr}
 stmia r1!,{r2-r4,r6,r7,r9,ip,lr}
 subs r11,r11,#1
 bne loadmap
 mov pc,sp
map_return:
 add sp,sp,#768
 ldr pc,=0x8063fb4
.ltorg
map_blob:
 .space 768

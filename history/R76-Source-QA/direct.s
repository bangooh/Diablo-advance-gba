.syntax unified
.arm
.section .speed,"ax"
.global route,finish,present
route:
 ldr r0,=0x2025fac
 ldr r0,[r0]
 cmp r0,#0
 bne cached
 ldr r1,=0x203af64
 ldrb r0,[r1]
 cmp r0,#0
 beq cached
 ldr r1,=0x203afa0
 ldr r0,=0x2025f94
 ldr r2,[r1]
 ldr r3,[r0,#4]
 cmp r2,r3
 ldreq r2,[r1,#4]
 ldreq r3,[r0]
 cmpeq r2,r3
 beq cached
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
fill:
 .rept 20
 stmia r0!,{r1-r12}
 .endr
 subs lr,lr,#1
 bne fill
 pop {r4-r11,lr}
 ldr r1,=0x2025fb2
wait:
 ldrh r0,[r1]
 cmp r0,#0
 ldr r0,=0x2025f6c
 streq r10,[r0]
 ldr r0,[r0]
 ldr r1,=0x9a3c60c
 mov lr,pc
 bx r1
 ldr r0,=0x80532bc
 mov lr,pc
 bx r0
 ldr pc,=0x8020dbc
cached:
 ldr pc,=0x9a3c520
finish:
 ldr r2,[r0]
 cmp r2,r10
 str r10,[r0]
 movne r0,#1
 moveq r0,#0
 ldr pc,=0x8020e84
present:
 ldr r1,=0x2024f58
 ldrb r1,[r1]
 cmp r1,#0
 ldreq pc,=0x8020f10
 ldr r1,=0x2025fb2
 ldrh r0,[r1]
 cmp r0,#0
 beq normal
 ldr r0,=0x2025fac
 ldr r0,[r0]
 cmp r0,#0
 bne normal
 ldr r2,=0x2025f94
 ldr r0,[r2,#4]
 ldr r1,[r2]
 bic r0,r0,#31
 bic r1,r1,#31
 orr r0,r0,#16
 orr r1,r1,#16
 ldr r2,=0x3007144
 ldr r3,[r2]
 cmp r0,r3
 ldreq r3,[r2,#-8]
 cmpeq r1,r3
 beq normal
 ldr r3,[r2,#4]
 cmp r0,r3
 ldreq r3,[r2,#-4]
 cmpeq r1,r3
 beq normal
 ldr r2,[sp,#88]
 orr r2,r2,#1
 str r2,[sp,#88]
 ldr r2,=0xf0f0f0f0
 str r2,[sp,#212]
 ldr r2,=0x203c3d4
 ldr r3,=0x85000100
 .rept 4
 str r5,[r6]
 str r2,[r6,#4]
 str r3,[r6,#8]
 add r2,r2,#1024
 .endr
 ldr ip,=0x805f488
 mov lr,pc
 bx ip
normal:
 bl premap
 bl project
earlyret:
 ldr r1,=0x2025fb2
 ldr pc,=0x8020ebc
.global checkmap,frame
frame:
 ldr r0,[sp,#88]
 bic r0,r0,#7
 str r0,[sp,#88]
 ldr pc,=0x8020a94
checkmap:
 ldr r0,[sp,#88]
 tst r0,#1
 ldreq r0,=0xf0f0f0f0
 ldreq pc,=0x80230c4
 ldr r2,=0x203c3d4
 add r2,r2,#1024
 str r2,[sp,#92]
 add r2,r2,#1024
 str r2,[sp,#128]
 add r2,r2,#1024
 str r2,[sp,#96]
 str r10,[sp,#144]
 str r7,[sp,#132]
 ldr pc,=0x80232dc
.ltorg
premap:
 ldr r1,=0x2025fb2
 ldrh r0,[r1]
 cmp r0,#0
 bxeq lr
 ldr r1,=0x2025fa0
 ldr r1,[r1]
 cmp r1,#0
 bxeq lr
 ldr r1,[sp,#88]
 orr r1,r1,#2
 str r1,[sp,#88]
 ldr ip,=0x8067241
 bx ip
.global mapcheck
mapcheck:
 ldr r0,[sp,#224]
 tst r0,#2
 ldreq pc,=0x8067120
 ldr r2,[r4]
 ldr r3,[r5]
 ldr pc,=0x8063c4c
.ltorg
.global dispatch,earlydone
project:
 ldr r1,[sp,#88]
 tst r1,#2
 bxeq lr
 ldr r1,=0x2025fb2
 ldrh r0,[r1]
 cmp r0,#0

 bxeq lr
 ldr r1,=0x203af64
 ldmia r1,{r0,r1,r2,r3}
 orr r0,r0,r1
 orr r0,r0,r2
 orrs r0,r0,r3
 bxne lr
 ldr r1,=0x2025fac
 ldr r0,[r1]
 cmp r0,#0
 bxne lr
 ldr r0,[sp,#88]
 orr r0,r0,#4
 str r0,[sp,#88]
 push {r4-r11,lr}
 sub sp,sp,#68
 ldr r4,=0x2025f94
 ldr r5,=0x2025f98
 ldr pc,=0x8063c44
dispatch:
 ldr r0,[sp,#100]
 ldr r1,=earlyret
 cmp r0,r1
 beq record
 ldr r0,[sp,#224]
 tst r0,#4
 ldreq pc,=0x9a3c920
 ldr r0,=0x202ba3c
 ldrh r1,[r0]
 mov r3,#0
 strh r3,[r0]
 ldr r2,=0x45c4
 cmp r1,r2
 beq overflow
 ldr r2,[sp,#24]
 mov r4,#23
play:
 subs r1,r1,#2
 ble played
 ldrsh r6,[r0,r1]
 strh r3,[r0,r1]
 strb r4,[r2,r6]
 b play
played:
 ldr pc,=0x8063fb4
overflow:
 subs r1,r1,#4
 str r3,[r0,r1]
 bne overflow
 ldr pc,=0x9a3c920
record:
 ldr r0,=0x202ba3c
 str r0,[sp,#24]
 sub sp,sp,#768
 ldr r0,=blob
 mov r1,sp
 mov r11,#24
load:
 ldmia r0!,{r2-r4,r6,r7,r9,ip,lr}
 stmia r1!,{r2-r4,r6,r7,r9,ip,lr}
 subs r11,r11,#1
 bne load
 ldr r0,=0x202ba3e
 mov pc,sp
earlydone:
 add sp,sp,#768
 ldr r1,=0x202ba3c
 sub r0,r0,r1
 strh r0,[r1]
 ldr pc,=0x80642f4
.ltorg
.global empty
empty:
 ldr r0,[sp,#100]
 ldr r1,=earlyret
 cmp r0,r1
 ldreq pc,=0x80642f4
 ldr r0,[sp,#224]
 tst r0,#4
 ldreq pc,=0x8063fb4
 ldr r0,=0x202ba3c
 ldrh r1,[r0]
 mov r3,#0
wipe:
 subs r1,r1,#2
 strhpl r3,[r0,r1]
 bgt wipe
 ldr pc,=0x8063fb4
.ltorg
.global blob
blob:
 .space 768

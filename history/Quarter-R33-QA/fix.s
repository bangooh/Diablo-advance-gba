.syntax unified
.arm
.text
@ Only the dungeon A-button travel call. Preserve automatic and town travel.
travel:
 push {r4,lr}
 mov r0,#0
 ldr r4,=0x08048308 @ findRangedTarget, any visible enemy
 mov lr,pc
 bx r4
 cmp r0,#0
 pop {r4,lr}
 movge r0,#0
 bxge lr
 ldr pc,=0x08028e70
.ltorg
.org 48
@ Do not restart a recovery or cancel an active attack. Keep damage calculation.
recovery:
 ldr r1,=0x02028a20
 ldm r1,{r2,r3}
 orrs r2,r2,r3
 bxne lr
 push {r4,lr}
 ldr pc,=0x0803f62c
.ltorg
.org 80
@ Inventory full. Reuse original prop distance, line of sight and state changes.
full:
 push {r4,lr}
 ldr r0,=0x02025fac
 ldr r0,[r0]
 cmp r0,#0
 bne notice
 mov lr,pc
 b lever
 cmp r0,#0
 popne {r4,lr}
 ldrne pc,=0x080282ac
notice:
 pop {r4,lr}
 ldr r0,noticePtr
 ldr pc,=0x08028244
noticePtr: .word 0x02025fa4
lever:
 push {r4-r11,lr}
 sub sp,sp,#28
 ldr r0,=0x020375c0
 ldr lr,[r0]
 cmp lr,#1
 ldrlt pc,=0x08028944
 mov r4,lr
 mvn r5,#0
 mov r6,#0
 add r7,r0,#10
 ldr r8,=87025
 ldr r9,[r0,#4]
 b loop
.ltorg
.org 0x618
loop:
 tst r9,#1
 bne next
 ldrb r0,[r7,#4]
 cmp r0,#5
 cmpne r0,#9
 cmpne r0,#10
 bne next
 ldr r0,=0x02025f94
 ldr r1,[r0]
 ldr r0,[r0,#4]
 ldrsh r2,[r7]
 ldrsh r3,[r7,#2]
 sub r10,r0,r2
 sub r11,r1,r3
 mul r12,r10,r10
 mla r10,r11,r11,r12
 cmp r10,r8
 bge next
 ldr r12,=0x0806eec4
 mov lr,pc
 bx r12
 cmp r0,#0
 movne r5,r6
 movne r8,r10
next:
 lsr r9,r9,#1
 add r7,r7,#8
 add r6,r6,#1
 cmp r6,r4
 blt loop
 cmp r5,#0
 ldrmi pc,=0x08028944
 str r5,[sp]
 ldr r7,=0x020375c4
 mov r9,#1
 ldr pc,=0x08028920
.ltorg

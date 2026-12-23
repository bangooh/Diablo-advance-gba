.syntax unified
.arm
.global stash,restore,icon,row
stash:
 push {r0,r3}
 ldr r0,=0x0203fb80
 ldr r0,[r0]
 ldr r3,=0x504f54
 cmp r3,r0,lsr #8
 movne r0,#0x23
 and r1,r1,#15
 orr r1,r1,#0xa0
 orr r1,r1,r0,lsl #8
 strh r1,[r9,r2]
 pop {r0,r3}
 bx lr
restore:
 ldrh r0,[r10,r0]
 push {r1,r2}
 and r1,r0,#0xf0
 cmp r1,#0xa0
 lsreq r1,r0,#8
 movne r1,#0x23
 ldr r2,=0x504f5400
 orr r1,r1,r2
 ldr r2,=0x0203fb80
 str r1,[r2]
 mov r1,#0
 str r1,[r2,#4]
 pop {r1,r2}
 bx lr
icon:
 ldr r7,=icons
 add r0,r0,r0,lsl #3
 add r7,r7,r0,lsl #6
 mov r0,#0
 bx lr
row:
 add r9,r8,r8,lsl #1
 lsl r9,r9,#2
 bx lr
.section .rodata
icons:
.incbin "r40/icons.bin"

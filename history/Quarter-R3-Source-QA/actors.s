.syntax unified
.arm
.org 0x0
blocked:
.org 0xc4
@ Keep actor order and reservation coordinates. Discard by x distance first.
 ldr r0,actors
 ldr r1,[sp,#16]
 ldr ip,[sp,#40]
 add lr,r0,#3200
loop:
 cmp r0,r1
 beq advance
 ldrsh r2,[r0,#24]
 cmp r2,#1
 blt advance
 ldrb r2,[r0,#29]
 cmp r2,#1
 mov r2,r0
 addeq r2,r0,#16
 ldr r3,[r2]
 sub r3,ip,r3
 mul r7,r3,r3
 cmp r7,#16384
 bhs advance
 ldr r3,[r2,#4]
 ldr r2,[sp,#36]
 sub r2,r2,r3
 mla r3,r2,r2,r7
 cmp r3,#16384
 blo blocked
advance:
 add r0,r0,#40
 cmp r0,lr
 blo loop
 b resume
.org 0x140
resume:
.org 0x2a0
actors:

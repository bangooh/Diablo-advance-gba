.arm
.section .hooks,"ax"
.global movement,frame
movement:
 push {r0-r3,ip,lr}
 mov r0,r4
 mov r1,fp
 bl walk
 pop {r0-r3,ip,lr}
 ldr r0,[r0]
 b nextmove
frame:
 push {r0-r3,ip,lr}
 bl update
 pop {r0-r3,ip,lr}
 ldr r6,=0x2028a00
 b nextframe
.ltorg
.global exitcheck
exitcheck:
 cmp r1,#18
 beq ordinary
 cmp r1,#16
 bhs special
ordinary:
 cmp r0,ip
 bcc resume
 @ The return stair is rendered one tile west and 1.5 tiles north of spawn.
 ldr r0,=0x3007124
 ldr r0,[r0]
 sub r0,r7,r0
 add r0,r0,#256
 add r3,r3,#384
 mul ip,r0,r0
 mla r0,r3,r3,ip
 cmp r1,#4
 movlo ip,#225280
 movhs ip,#159744
 cmp r1,#18
 moveq ip,#225280
 cmp r0,ip
 b resume
special:
 cmp r0,#129024
 b resume
.ltorg
.global raised
raised:
 push {r0-r3,ip,lr}
 sub sp,sp,#16
 mov r3,r1
 mov r1,r0
 mov r2,#0
 mov r0,sp
 bl project
 ldr r0,[sp,#8]
 ldr r1,[sp]
 ldr r2,=886
 cmp r0,r2
 bgt draw
 @ Compare lateral offset in world space at the current yaw.
 ldr r3,=0x2025f94
 ldr r0,[sp,#16]
 ldr r1,[sp,#20]
 ldr ip,[r3,#4]
 ldr r3,[r3]
 sub r0,r0,ip
 sub r1,r1,r3
 mul ip,r0,r0
 mla r2,r1,r1,ip
 cmp r2,#409600
 bhi draw
 ldr r3,=0x2028a4c
 ldrb r3,[r3]
 ldr r2,=0x80942d0
 add ip,r2,r3,lsl #1
 ldrsh ip,[ip]
 add r3,r3,#64
 and r3,r3,#255
 add r2,r2,r3,lsl #1
 ldrsh r2,[r2]
 mul r3,r0,r2
 mla r2,r1,ip,r3
 cmp r2,#0
 rsblt r2,r2,#0
 cmp r2,#114688
 bhi draw
 add sp,sp,#16
 pop {r0-r3,ip,lr}
 bx lr
draw:
 add sp,sp,#16
 pop {r0-r3,ip,lr}
 b original
.ltorg

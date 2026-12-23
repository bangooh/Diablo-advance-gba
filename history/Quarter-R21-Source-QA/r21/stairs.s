.syntax unified
.arm
.global down,box,face,cap,frames,up
down:
 push {r0-r2,lr}
 bl landing
 pop {r0-r2,lr}
 push {r4,lr}
 sub sp,sp,#8
 strh r0,[sp]
 strh r1,[sp,#2]
 mov r3,#0
 str r3,[sp,#4]
 ldr r1,=0x02029a98
 ldrb r1,[r1]
 cmp r1,#16
 movhs r1,#0
 mov r1,r1,lsr #2
 add r1,r1,r1,lsl #1
 adr r2,frames
 add r1,r2,r1,lsl #2
 ldr r2,[r1]
 mov r0,sp
 bl stair_sprite
 add sp,sp,#8
 pop {r4,lr}
 bx lr
frames:
 .space 48
cap:
 mov r1,r1,lsr #1
 b polygon
box:
 push {r0-r4,lr}
 sub sp,sp,#8
 ldr r4,[sp,#36]
 str r4,[sp]
 mov r4,r0
 sub r0,r0,r2
 add r2,r4,r2
 mov r4,r1
 sub r1,r1,r3
 add r3,r4,r3
 b check
face:
 push {r0-r4,lr}
 sub sp,sp,#8
 ldr r4,[sp,#36]
 str r4,[sp]
 sub r1,r1,#8
 add r3,r3,#8
check:
 bl occluded
 cmp r0,#0
 add sp,sp,#8
 pop {r0-r4,lr}
 bxne lr
 ldr ip,=0x0805e9d4
 cmp lr,ip
 beq panel
 sub ip,ip,#64
 cmp lr,ip
 beq panel
 sub ip,ip,#76
 cmp lr,ip
 beq panel
 b cuboid
up:
 b ascent
.ltorg
landing:
 ldr r3,=0x02029a98
 ldr r3,[r3]
 cmp r3,#14
 bxhs lr
 push {r4-r6,lr}
 sub sp,sp,#8
 mov r4,#1
 str r4,[sp]
 mov r4,r0
 mov r5,r1
 cmp r2,#9
 movlo r6,#8
 movhs r6,#9
 str r6,[sp,#4]
 cmp r3,#4
 blo church
 cmp r3,#8
 blo cats
 cmp r3,#12
 blo end
 add r0,r4,#128
 sub r1,r5,#384
 add r2,r4,#640
 add r3,r5,#128
 bl ground
 sub r0,r4,#384
 add r1,r5,#128
 add r2,r4,#128
 add r3,r5,#640
 b paint
cats:
 add r0,r4,#128
 sub r1,r5,#128
 add r2,r4,#640
 add r3,r5,#640
 b paint
church:
 add r2,r0,#384
 sub r0,r0,#384
 sub r3,r1,#128
 sub r1,r1,#896
paint:
 bl ground
end:
 add sp,sp,#8
 pop {r4-r6,lr}
 bx lr
.ltorg
.org 0x880
stair_sprite:
 push {r4-r11,lr}
 sub sp,sp,#60
 mov r8,r3
 mov r6,r0
 ldrsh r3,[r0,#2]
 ldr r0,=0x02025f94
 mov fp,r1
 mov r9,r2
 ldrsh r2,[r6]
 ldr r1,[r0]
 ldr r0,[r0,#4]
 sub r5,r1,r3
 sub r4,r0,r2
 mul r7,r4,r4
 mla r4,r5,r5,r7
 mov r7,r4,lsr #16
 cmp r7,#24
 bhi finish
 bl sight
 cmp r0,#0
 beq finish
 ldrsh r3,[r6,#2]
 ldrsh r1,[r6]
 add r0,sp,#48
 mov r2,#0
 bl project
 ldr r5,[sp,#56]
 cmp r5,#64
 blt finish
 add r0,r5,r5,lsl #2
 mov r1,r0,lsl #3
 ldr r0,=0xf18e00
 svc 0x60000
 b scaled
.ltorg

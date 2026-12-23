.syntax unified
.arm
.global check,transfer
check:
 push {r1-r3,lr}
 bl changed
 pop {r1-r3,pc}
transfer:
 ldr r0,=0x02025f6c
 ldr r1,=0x0203afa0
 ldr r2,=0x02025f98
 ldr r3,[r1]
 ldr r12,[r2]
 cmp r3,r12
 ldreq r3,[r1,#4]
 ldreq r12,[r2,#-4]
 cmpeq r3,r12
 bxeq lr
 push {r0-r3,r12,lr}
 bl restore
 pop {r0-r3,r12,lr}
 ldr pc,=0x8020f10
.global spark
spark:
 cmp r4,#32
 add r0,r5,r0
 and r0,r0,#7
 add sp,sp,#104
 pop {r4-r7,r11,lr}
 blo arc
 ldr pc,=0x8062228
.global flame
flame:
 cmp r6,#8
 cmpne r6,#9
 cmpne r6,#11
 addeq r1,r1,r1,lsr #1
 str r1,[sp,#0x2c]
 ldr pc,=0x805c634

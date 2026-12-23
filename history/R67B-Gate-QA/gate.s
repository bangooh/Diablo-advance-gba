.syntax unified
.arm
.global gate
gate:
 push {r4,lr}
 bl limit
 ldr ip,=0x09aab650
 mov lr,pc
 bx ip
 bl limit
 pop {r4,lr}
 bx lr
limit:
 ldr ip,=0x02025000
 ldr r2,[ip,#0xfac]
 cmp r2,#1
 bxne lr
 ldr r2,[ip,#0xf94]
 ldr r3,=0x3880
 cmp r2,r3
 bxls lr
 cmp r2,#0x3b00
 bxhs lr
 ldr r2,[ip,#0xf98]
 sub r2,r2,#0x1000
 cmp r2,#0x300
 bxhs lr
 str r3,[ip,#0xf94]
 ldr ip,=0x02032344
 lsl r3,r3,#8
 str r3,[ip]
 bx lr
.ltorg

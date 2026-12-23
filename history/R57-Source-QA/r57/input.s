.syntax unified
.arm
.global direct,via_menu,cancel,help,restore
direct:
 tst r0,#8
 ldrne pc,=0x08026e9c
 orrs ip,r1,r3
 ldrne pc,=0x08026dd4
 mov r0,#0
 ldr ip,=0x08023e98
 mov lr,pc
 bx ip
 ldr ip,=0x0802b434
 mov lr,pc
 bx ip
 ldr ip,=0x0203ffc0
 mov r0,#1
 strb r0,[ip]
 ldr pc,=0x08026ebc
via_menu:
 ldr ip,=0x0203ffc0
 mov r0,#0
 strb r0,[ip]
 ldr pc,=0x0802b434
cancel:
 ldr ip,=0x0203ffc0
 ldrb r1,[ip]
 cmp r1,#1
 moveq r1,#0
 movne r1,#1
 bx lr
restore:
 ldrh r0,[r10,r0]
 push {r1,r2}
 and r1,r0,#0xf0
 cmp r1,#0xa0
 lsreq r1,r0,#8
 movne r1,#3
 and r1,r1,#15
 cmp r1,#8
 movhi r1,#3
 orr r1,r1,r1,lsl #4
 ldr r2,=0x504f5400
 orr r1,r1,r2
 ldr r2,=0x0203fb80
 str r1,[r2]
 mov r1,#0
 str r1,[r2,#4]
 pop {r1,r2}
 bx lr
.ltorg
help: .asciz "SELECT: QUICK SKILL"

.syntax unified
.arm
.global cycle
cycle:
 ldr r0,=0x02028a3c
 ldrb r1,[r0,#4]
 and r1,r1,#3
 mov r2,#3
next:
 add r1,r1,#1
 and r1,r1,#3
 ldrb r3,[r0,r1]
 cmp r3,#255
 bne select_slot
 subs r2,r2,#1
 bne next
 b finish
select_slot:
 strb r1,[r0,#4]
 str r3,[r0,#8]
 ldr r0,=0x02039f88
 mov r1,#0
 str r1,[r0]
finish:
 ldr pc,=0x08026ebc
.ltorg

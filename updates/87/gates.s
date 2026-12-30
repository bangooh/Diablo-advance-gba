.syntax unified
.cpu arm7tdmi
.arm
.text
.global tableGate,townGate,tickGate,effectGate
tableGate:
 cmp r9,#576
 addlt r0,r0,r9,lsl #1
 ldrhlt r1,[r0]
 ldr pc,=0x8006788
townGate:
 cmp r4,#2
 bne 1f
 ldr r1,=0x202660a
 ldrb r1,[r1]
 sub r1,r1,#1
 cmp r1,#1
 ldrhi pc,=0x8458450
1: ldrb r1,[r9,#1]
 ldr pc,=0x84582ec
tickGate:
 push {r0-r3,ip,lr}
 ldr ip,=tick
 mov lr,pc
 bx ip
 pop {r0-r3,ip,lr}
 ldr pc,=0x845b978
effectGate:
 mov r0,r4
 mov r1,r7
 ldr ip,=effect
 mov lr,pc
 bx ip
 ldr pc,=0x804a55c
.ltorg
.section .link,"ax"
.thumb
.global tx,rx
.thumb_func
tx:
 ldr r2,=0x2037712
 ldrb r3,[r2]
 cmp r3,#0
 beq 1f
 movs r0,#0
 strb r0,[r2]
 ldr r0,=0x119f
 adds r0,r0,r3
 ldr r2,=0x9aab98b
 bx r2
1: ldrb r3,[r4,#22]
 cmp r3,#0
 bx lr
.thumb_func
rx:
 cmp r6,r2
 bne 1f
 ldr r0,=0x119f
 subs r0,r5,r0
 subs r0,#1
 cmp r0,#4
 bhi 1f
 adds r0,#1
 ldr r1,=0x2037713
 strb r0,[r1]
 ldr r0,=0x9aabdaf
 bx r0
1: movs r0,r5
 lsls r1,r5,#16
 bx lr
.ltorg

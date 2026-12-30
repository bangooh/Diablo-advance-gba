.syntax unified
.cpu arm7tdmi
.arm
.text
.global nameGate,seedGate,tickGate,effectGate,artGate,openGate
nameGate:
 push {r0-r3,ip,lr}
 mov r0,r5
 ldr ip,=label
 mov lr,pc
 bx ip
 mov r4,r0
 pop {r0-r3,ip,lr}
 ldr pc,=0x8458244
seedGate:
 cmp r6,#1
 ldreq r1,=0x20375c4
 ldreq r1,[r1]
 eoreq r2,r2,r1,ror #13
 str r2,[sp,#12]
 cmp r6,#1
 ldr pc,=0x804a6cc
artGate:
 ldrb r0,[r9,#4]
 cmp r0,#3
 beq 1f
 cmp r0,#27
 ldrlo pc,=0x80538b0
 cmp r0,#28
 blo 1f
 cmp r0,#33
 ldrlo pc,=0x80538b0
1:
 push {r0-r3,ip,lr}
 mov r0,r9
 mov r1,r8
 ldr ip,=paint
 mov lr,pc
 bx ip
 cmp r0,#0
 pop {r0-r3,ip,lr}
 ldrne pc,=0x8053884
 ldr pc,=0x9ff0904
openGate:
 ldr ip,=interact
 bx ip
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
.global hudGate
hudGate:
 ldrb r1,[fp,r5,lsl #3]
 cmp r0,#3
 cmpeq r1,#64
 moveq r1,#0
 cmp r1,#0
 ldr pc,=0x84581fc
.global trapGate
trapGate:
 mov r1,r5
 ldr ip,=fireTrap
 bx ip

.syntax unified
.arm
.section .entry,"ax"
.global actorGate,drawGate,ignore
actorGate:
 push {r0-r3,ip,lr}
 ldr ip,=guards
 mov lr,pc
 bx ip
 pop {r0-r3,ip,lr}
 ldr pc,=0x803837c
drawGate:
 ldrb r0,[r9,#4]
 cmp r0,#39
 ldrlo pc,=0x9a2d80c
 mov r0,r9
 ldr ip,=draw
 mov lr,pc
 bx ip
 ldr pc,=0x8053884
ignore:
 cmp r0,#39
 ldrhs pc,=0x8028890
 cmp r0,#18
 ldr pc,=0x80288a8
.ltorg

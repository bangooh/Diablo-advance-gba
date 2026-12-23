.syntax unified
.arm
.text
push {r0-r12,lr}
ldr r0,=0x02028a54
cmp r7,r0
bne out
ldr r1,[r7,#12]
cmp r1,#128
bne out
mov r0,#0
str r0,[r7,#12]
ldr r2,[r7,#8]
strb r2,[r7,#28]
ldr r3,=0x08040e10
mov lr,pc
bx r3
out:
pop {r0-r12,lr}
ldr pc,=0x086fbf08
.ltorg

.arm
push {r0-r4,lr}
ldr r4,=0x203fea0
ldr r0,[r4]
cmp r0,#0
beq done
mov r1,#0
mov r2,#0
mov r3,#0
str r1,[r4]
ldr ip,=0x802a038
mov lr,pc
bx ip
done:
pop {r0-r4,lr}
ldr pc,=0x9ff0500

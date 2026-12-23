.syntax unified
.arm
.text
.global advance, mix, queue
@ r7 = enemy. Normal melee and ranged attacks use frame 1.
advance:
 strb r1,[r7,#30]
 cmp r0,#2
 cmpeq r1,#1
 bne resume
 push {r0-r3,r12,lr}
 ldrb r0,[r7,#28]
 ldr r3,=0x09a2c898
 mov lr,pc
 bx r3
 pop {r0-r3,r12,lr}
resume:
 cmp r0,#1
 ldr pc,=0x080403b8

@ Each AI group has ten blocks. Slots 0..2 in that group are the attack.
mix:
 push {r2,lr}
 adr lr,after
 push {r4-r11,lr}
 ldr r4,[r1]
 cmp r4,#66
 bhs original
 mov r5,#171
 mul r6,r4,r5
 lsr r6,r6,#9
 add r6,r6,r6,lsl #1
 cmp r6,r4
 bne original
 ldr r5,=0x03007118
 ldr r5,[r5]
 cmp r5,#0
 beq original
 add r2,r5,r5,lsl #1
 add r2,r2,#2
 lsr r2,r2,#2
 cmp r2,#5
 movhi r2,#5
original:
 ldr pc,=0x09a2c434
after:
 pop {r2,pc}

@ Use the second mixer voice if a monster sound would otherwise mask a new attack.
queue:
 ldr r4,[r2,#8]
 cmp r4,#0
 beq go
 cmp r3,#0
 bne go
 ldr r4,[r2]
 cmp r4,r0
 beq go
 ldr r4,[r2,#20]
 cmp r4,#0
 addeq r2,r2,#12
go:
 ldr r4,[r2,#8]
 ldr pc,=0x09a2c7ac
.ltorg

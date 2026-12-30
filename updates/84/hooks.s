.syntax unified
.arm
.section .gateway,"ax"
.global stage, gen, paintgate, usegate, namegate, labels
stage:
 bcs 2f
 cmp r0,#0
 bne 3f
 push {r0-r4}
 ldr r0,=0x2008e2c
 ldr r1,=0x2000010
 mov r2,#72
1:
 ldr r3,[r0],#4
 str r3,[r1],#4
 subs r2,r2,#1
 bne 1b
 pop {r0-r4}
3: ldr pc,=0x8020344
2: ldr pc,=0x8020378
gen:
 ldr ip,=0x202664a
 ldrb ip,[ip]
 tst ip,#4
 ldreq r8,[r7]
 ldreq pc,=0x803545c
 ldr ip,=generate
 mov lr,pc
 bx ip
 add sp,sp,#116
 ldr pc,=0x80353d4
paintgate:
 ldrb r0,[r9,#4]
 cmp r0,#35
 ldrlo pc,=0x80538b0
 mov r0,r9
 mov r1,r8
 ldr ip,=paint
 mov lr,pc
 bx ip
 ldr pc,=0x8053884
usegate:
 cmp r6,#35
 sublo r0,r6,#28
 ldrlo pc,=0x804a2ec
 mov r0,r4
 ldr ip,=bless
 mov lr,pc
 bx ip
 ldr pc,=0x804a55c
namegate:
 ldr r1,=labels
 ldr r2,[sp,#8]
 ldr r4,[r1,r2,lsl #2]
 ldr pc,=0x8458244
.ltorg
labels: .space 156
.global loadgate
loadgate:
 lsr r0,r0,#2
 ands r0,r0,#7
 ldr pc,=0x802c518

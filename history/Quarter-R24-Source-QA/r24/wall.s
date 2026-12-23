.syntax unified
.arm
.global filter
filter:
 ldr ip,=0x2025fac
 ldr ip,[ip]
 cmp ip,#0
 bne keep
 ldr ip,=0x2029a98
 ldr ip,[ip]
 sub ip,ip,#4
 cmp ip,#3
 bls cats
 sub ip,ip,#8
 cmp ip,#1
 bhi keep
 adr ip,hell
 b check
cats:
 adr ip,crypt
check:
 push {r0-r3,lr}
 ldr r2,=0x3007134
 ldr r3,[r2,#4]
 ldr r2,[r2]
 sub r0,r0,r2
 sub r1,r1,r3
 add r2,r1,#1
 cmp r2,#4
 bhi miss
 add r1,r1,r1,lsl #2
 add r0,r0,r1,lsl #4
loop:
 ldrsh r2,[ip],#2
 cmp r2,#0
 beq miss
 cmp r2,r0
 bne loop
 pop {r0-r3,lr}
 bx lr
miss:
 pop {r0-r3,lr}
keep:
 push {r4-r11,lr}
 b next
crypt: .short 2,81,82,162,0,0
hell: .short -79,1,2,79,80,159,160,240,241,242,0,0
.ltorg

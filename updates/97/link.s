.syntax unified
.cpu arm7tdmi
.section .link,"ax"
.thumb
.global tx,rx
@ Three transmissions spaced by 8 updates. Use codes above the 28-byte floor data.
@ Hero padding is reserved for retries, sequence bit and receive suppression.
.thumb_func
tx:
 ldr r2,=0x2037712
 ldrb r3,[r2]
 cmp r3,#0
 beq retry
 movs r1,#0
 strb r1,[r2]
 ldrb r1,[r2,#19]
 movs r0,#8
 eors r1,r0
 strb r1,[r2,#19]
 adds r3,r1,r3
 strb r3,[r2,#20]
 movs r1,#16
 strb r1,[r2,#21]
 b send
retry:
 ldrb r1,[r2,#21]
 cmp r1,#0
 beq normal
 subs r1,#1
 strb r1,[r2,#21]
 movs r0,#7
 tst r0,r1
 bne normal
 ldrb r3,[r2,#20]
send:
 ldr r0,=0x119f
 adds r0,r0,r3
 ldr r2,=0x9aab98b
 bx r2
normal:
 ldrb r3,[r4,#22]
 cmp r3,#0
 bx lr
.thumb_func
rx:
 cmp r6,r2
 bne pass
 ldr r0,=0x11a0
 subs r0,r5,r0
 cmp r0,#12
 bhi pass
 movs r1,#7
 ands r1,r0
 cmp r1,#4
 bhi pass
 ldr r1,=0x2037713
 adds r0,#1
 push {r2,r3}
 ldr r3,=0x2037739
 ldrb r2,[r3]
 cmp r0,r2
 beq duplicate
 strb r0,[r3]
 movs r3,#7
 ands r0,r3
 strb r0,[r1]
duplicate:
 pop {r2,r3}
 ldr r0,=0x9aabdaf
 bx r0
pass:
 movs r0,r5
 lsls r1,r5,#16
 bx lr
.ltorg

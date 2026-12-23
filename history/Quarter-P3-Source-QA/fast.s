.syntax unified
.arm
.org 0x1a63c
 b fast
.org 0x1a2d540
@ r4 input, r5 output, r6 bit reservoir, r8 bit count
.macro sync
 str r4,[r7]
 str r5,[r7,#24]
 str r6,[r7,#8]
 str r8,[r7,#12]
.endm
.macro refill count
 cmp r8,\count
 ldrblo r2,[r4],#1
 orrlo r6,r6,r2,lsl r8
 addlo r8,r8,#8
.endm
.macro decode tree,miss
 refill #9
 refill #9
 mov r0,r6,lsl #23
 add r0,\tree,r0,lsr #22
 bic r0,r0,#1
 ldrh r0,[r0]
 cmp r0,#0
 beq \miss
 mov r2,r0,lsr #9
 sub r8,r8,r2
 mov r6,r6,lsr r2
 bic r0,r0,#0xfe00
.endm
fast:
 ldr r4,[r7]
 ldr r5,[r7,#24]
 ldr r6,[r7,#8]
 ldr r8,[r7,#12]
 ldr r3,[r7,#4]
 sub r3,r3,#5
next:
 cmp r4,r3
 bhi slow
 decode r9,slow
 cmp r0,#256
 bhs match
 ldr r1,[r7,#28]
 cmp r5,r1
 bhs full
 strb r0,[r5],#1
 b next
slow:
 sync
 mov r0,r7
 b 0x1a640
full:
 sync
 b 0x1a65c
bad:
 sync
 b 0x1a418
done:
 sync
 b 0x1a664
match:
 beq done
 ldr r1,[r9,#1632]
 cmp r0,r1
 bhi bad
 sub r0,r0,#256
 sub r0,r0,#1
 cmp r0,#28
 bhi bad
 ldr r1,[sl,#1632]
 cmn r1,#1
 beq bad
 ldr r1,=0x0807acfc
 ldrb ip,[r1,r0]
 add r1,r1,#140
 add r1,r1,r0,lsl #1
 ldrh lr,[r1]
 refill ip
 mvn r1,#0
 bic r1,r6,r1,lsl ip
 add lr,lr,r1
 sub r8,r8,ip
 mov r6,r6,lsr ip
 decode sl,distmiss
 cmp r0,#29
 bhi bad
 ldr r1,[sl,#1632]
 cmp r0,r1
 bgt bad
 ldr r1,=0x0807ad1a
 ldrb ip,[r1,r0]
 add r1,r1,#30
 add r1,r1,r0,lsl #1
 ldrh r0,[r1]
 refill ip
 refill ip
 mvn r1,#0
 bic r1,r6,r1,lsl ip
 add r0,r0,r1
 sub r8,r8,ip
 mov r6,r6,lsr ip
 ldr r1,[r7,#20]
 sub r0,r5,r0
 cmp r0,r1
 blo bad
 ldr r1,[r7,#28]
 add lr,r5,lr
 cmp lr,r1
 bhi full
 sub ip,lr,#4
four:
 cmp r5,ip
 bhi tail
 .rept 4
 ldrb r1,[r0],#1
 strb r1,[r5],#1
 .endr
 b four
tail:
 cmp r5,lr
 ldrblo r1,[r0],#1
 strblo r1,[r5],#1
 blo tail
 b next
distmiss:
 sync
 str lr,[sp]
 mov r8,#0
 b 0x1a524
.ltorg

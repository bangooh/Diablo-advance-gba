.syntax unified
.arm
.text
normal:
.org 0x12c
start:
@ At blitBounded's row call. Other callers retain exact single-row behavior.

 ldr r12,=0x0871ba00
 cmp r2,r12
 blo normal
 ldr r12,=0x0948a730
 cmp r2,r12
 bhs normal

 ldr r12,[sp,#0x34]
 sub r12,r12,#1
 cmp r8,r12
 bge normal
 add r8,r8,#1
 ldr r12,[sp,#0x44]
 add r10,r10,r12
 tst r0,#1
 subne r6,r6,#1
 addne r0,r0,#1
 addne r4,r4,r5


 cmpne r1,#0
 addne r1,r1,#2
 cmp r6,#1
 blt done
loop:
 cmp r1,#0
 beq sample
 ldrh r12,[r1],#4
 cmp r7,r12
 bge next
sample:
 ldrb r12,[r2,r4,lsr #16]
 cmp r12,#255
 ldrblo r12,[r3,r12]
 orrlo r12,r12,r12,lsl #8
 strhlo r12,[r0]
 strhlo r12,[r0,#240]
next:
 add r0,r0,#2
 add r4,r4,r5,lsl #1
 subs r6,r6,#2
 bgt loop
 b done
raw:
 ldrb r12,[r2,r4,lsr #16]
 cmp r12,#255
 cmpeq r3,#0
 strbne r12,[r0]
 add r0,r0,#1
 add r4,r4,r5
 subs r6,r6,#1
 bgt raw
done:
 pop {r4-r7}
 bx lr
.ltorg

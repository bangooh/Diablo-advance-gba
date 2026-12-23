.syntax unified
.arm
@ r1=source, r2=span table, r5=width, r6=rows. Caller saved r4-r9, fp, lr.
row:
 add r8,r1,r5
 mov r0,r1
left:
 tst r0,#3
 bne lbyte
 sub r9,r8,#4
lword:
 cmp r0,r9
 bhi lbyte
 ldr r7,[r0]
 cmn r7,#1
 addeq r0,r0,#4
 beq lword
lbyte:
 cmp r0,r8
 beq empty
 ldrb r7,[r0],#1
 cmp r7,#255
 beq left
 sub r0,r0,#1
 mov r3,r8
right:
 tst r3,#3
 bne rbyte
 add r9,r0,#4
rword:
 cmp r3,r9
 blo rbyte
 ldr r7,[r3,#-4]
 cmn r7,#1
 subeq r3,r3,#4
 beq rword
rbyte:
 ldrb r7,[r3,#-1]!
 cmp r7,#255
 beq right
 add r3,r3,#1
 sub r3,r3,r1
 sub r0,r0,r1
 b store
empty:
 mov r0,r5
 mov r3,r5
store:
 strb r0,[r2],#1
 strb r3,[r2],#1
 mov r1,r8
 subs r6,r6,#1
 bne row
 mov r0,#0
 bx lr

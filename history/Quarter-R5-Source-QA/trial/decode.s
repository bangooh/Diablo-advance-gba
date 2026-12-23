.syntax unified
.arm
.org 0xec8
@ r0 write cursor, r1 end, r2 colour map, r3 map count
@ r9 stream, fp last valid halfword, sl reservoir, r6 count
 push {r4-r11,lr}
 cmp r1,#0
 beq done
 add r1,r0,r1
 ldr r9,[sp,#36]
 ldr fp,[sp,#40]
 sub fp,fp,#2
 ldr r8,table
 cmp r3,#64
 movhi r3,#64
 mov r6,#0
 mov sl,#0
 mov ip,#255
 orr ip,ip,#768
 mvn lr,#0
next:
 cmp r6,#10
 blo refill
token:
 and r7,sl,ip
 add r7,r8,r7,lsl #1
 ldrh r7,[r7]
 and r4,r7,#15
 sub r6,r6,r4
 mov sl,sl,lsr r4
 mov r4,r7,lsr #4
 cmp r4,r3
 ldrblo r7,[r2,r4]
 strblo r7,[r0],#1
 bhs run
 cmp r0,r1
 blo next
done:
 mov r0,#0
 pop {r4-r11,lr}
 bx lr
bad:
 mvn r0,#0
 pop {r4-r11,lr}
 bx lr
refill:
 cmp r9,fp
 bhi bad
 tst r9,#1
 ldrheq r5,[r9],#2
 ldrbne r5,[r9],#1
 ldrbne r7,[r9],#1
 orrne r5,r5,r7,lsl #8
 orr sl,sl,r5,lsl r6
 add r6,r6,#16
 b token
run:
 subs r4,r4,#64
 blo bad
 cmp r6,r4
 bhs enough
 cmp r9,fp
 bhi bad
 ldrb r5,[r9],#1
 ldrb r7,[r9],#1
 orr r5,r5,r7,lsl #8
 orr sl,sl,r5,lsl r6
 add r6,r6,#16
enough:
 bic r5,sl,lr,lsl r4
 sub r5,r5,lr,lsl r4
 add r5,r0,r5
 cmp r5,r1
 bhi bad
 sub r6,r6,r4
 mov sl,sl,lsr r4
 sub r7,r5,r0
 cmp r7,#6
 blo tail
align:
 tst r0,#3
 strbne lr,[r0],#1
 bne align
 sub r7,r5,#4
words:
 cmp r0,r7
 strls lr,[r0],#4
 cmpls r0,r7
 strls lr,[r0],#4
 bls words
tail:
 cmp r0,r5
 strblo lr,[r0],#1
 blo tail
 cmp r0,r1
 blo next
 b done
table: .word 0x081042b4
.syntax unified
.arm
@ r1=source, r2=span table, r5=width, r6=rows. Caller saved r4-r9, fp, lr.
 .org 0x1014
row:
 add r8,r1,r5
 mov r0,r1
left:
 tst r0,#3
 bne lbyte
 sub r9,r8,#4
lword:
 cmp r0,r9
 ldrls r7,[r0]
 cmnls r7,#1
 addeq r0,r0,#4
 beq lword
lbyte:
 cmp r0,r8
 beq empty
 ldrb r7,[r0]
 cmp r7,#255
 addeq r0,r0,#1
 beq left
 mov r3,r8
right:
 tst r3,#3
 bne rbyte
 add r9,r0,#4
rword:
 cmp r3,r9
 ldrhs r7,[r3,#-4]
 cmnhs r7,#1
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

@ ARM7TDMI counterpart of fast_decode.c. All input alignments are legal.
@ r0/r1: output cursor/end, r2/r3: input cursor/end, r4: flags + stop bit.
.syntax unified
.cpu arm7tdmi
.arm
.text
.balign 4
.global campaignFastDecode
.type campaignFastDecode,%function
campaignFastDecode:
 push {r4-r10,lr}
 cmp r3,#4
 blo .Lbad
 add r3,r2,r3
 ldrb r5,[r2],#1
 sub r6,r5,#16
 cmp r6,#1
 bhi .Lbad
 ldrb r6,[r2],#1
 ldrb r7,[r2],#1
 ldrb r8,[r2],#1
 orr r6,r6,r7,lsl #8
 orr r6,r6,r8,lsl #16
 cmp r1,r6
 bne .Lbad
 mov r10,r0
 adds r1,r0,r1
 cmp r1,r0
 beq .Lok
.Lgroup:
 cmp r2,r3
 bhs .Lbad
 ldrb r4,[r2],#1
 mov r4,r4,lsl #24
 orr r4,r4,#0x800000
.Ltoken:
 movs r4,r4,lsl #1
 beq .Lgroup
 bcs .Lmatch
 cmp r2,r3
 bhs .Lbad
 ldrb r6,[r2],#1
 strb r6,[r0],#1
 cmp r0,r1
 blo .Ltoken
.Lok:
 mov r0,#0
 pop {r4-r10,pc}
.Lbad:
 mvn r0,#0
 pop {r4-r10,pc}
.Lmatch:
 add r6,r2,#2
 cmp r6,r3
 bhi .Lbad
 ldrb r7,[r2],#1
 ldrb r8,[r2],#1
 mov r6,r7,lsr #4
 cmp r5,#16
 addeq r6,r6,#3
 beq .Ldist
 cmp r6,#2
 addhs r6,r6,#1
 bhs .Ldist
 cmp r6,#1
 beq .Lbad
 cmp r2,r3
 bhs .Lbad
 mov r6,r7,lsl #4
 orr r6,r6,r8,lsr #4
 add r6,r6,#17
 mov r7,r8
 ldrb r8,[r2],#1
.Ldist:
 and r7,r7,#15
 orr r8,r8,r7,lsl #8
 sub r7,r0,r8
 subs r7,r7,#1
 cmp r7,r10
 blo .Lbad
 add r9,r0,r6
 cmp r9,r1
 bhi .Lbad
 cmp r8,#0
 bne .Lcopy4
 ldrb r8,[r7]
 cmp r6,#8
 blo .Lfilltail
 orr r8,r8,r8,lsl #8
 orr r8,r8,r8,lsl #16
.Lalign:
 tst r0,#3
 strbne r8,[r0],#1
 bne .Lalign
 sub r6,r9,#3
.Lfill:
 str r8,[r0],#4
 cmp r0,r6
 blo .Lfill
 cmp r0,r9
 beq .Ldone
.Lfilltail:
 strb r8,[r0],#1
 cmp r0,r9
 blo .Lfilltail
 b .Ldone
@ Byte pairs are safe even when the match overlaps at distance two.
.Lcopy4:
 cmp r6,#4
 blo .Ltail
 ldrb r8,[r7],#1
 ldrb r12,[r7],#1
 strb r8,[r0],#1
 strb r12,[r0],#1
 ldrb r8,[r7],#1
 ldrb r12,[r7],#1
 strb r8,[r0],#1
 strb r12,[r0],#1
 subs r6,r6,#4
 bne .Lcopy4
 b .Ldone
.Ltail:
 ldrb r8,[r7],#1
 strb r8,[r0],#1
 cmp r0,r9
 blo .Ltail
.Ldone:
 cmp r0,r1
 blo .Ltoken
 b .Lok
.size campaignFastDecode,.-campaignFastDecode

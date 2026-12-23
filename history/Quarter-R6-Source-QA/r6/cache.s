.syntax unified
.arm
.org 0x30cb0
 ldrh r2,[r2]
.org 0x38ce4
 ldr r0,cursor
 ldrh r0,[r0,#2]
 add r4,sl,r0,lsl #4
search:
 ldr r3,[r4]
 cmp r3,r6
 beq match
more:
 add r4,r4,#16
 add r0,r0,#1
 cmp r0,#64
 blo search
 b miss
match:
 ldrh r3,[r4,#6]
 cmp r9,r3
 ldrheq r3,[r4,#8]
 cmpeq r5,r3
 ldrheq r3,[r4,#10]
 cmpeq r7,r3
 ldrheq r3,[r4,#12]
 cmpeq r8,r3
 bne more
.org 0x38d38
.org 0x38d68
miss:
.org 0x38dfc
 ldrh r0,[r0]
.org 0x38f0c
 ldr r7,[sp,#8]
 ldr r2,overflow
 add r0,r0,#1
 str r0,[r2]
 b pressure
.org 0x38f24
begin:
 add fp,r7,r1
 ldr r4,cursor
 ldr r5,[r4]
 cmp r5,#0
 mov r5,r5,lsr #16
 moveq r5,#63
 subs r8,r5,#1
 movmi r8,#64
 add r4,sl,r5,lsl #4
scan:
 ldr r0,[r4]
 cmp r0,#0
 beq vacant
 ldrh r1,[r4,#4]
 cmp fp,r1
 bls advance
 ldrh r2,[r4,#14]
 add r2,r2,r1
 cmp r7,r2
 bhs advance
 ldr r0,active
 ldrb r0,[r0]
 cmp r0,#1
 moveq r0,r5
 bleq unpin
 mov r0,#0
 str r0,[r4]
vacant:
 mov r8,r5
advance:
 add r4,r4,#16
 add r5,r5,#1
 cmp r5,#64
 blo scan
 b storebound
.org 0x38fb0
after:
.org 0x390d8
 ldr r0,cursor
 strh fp,[r0]
.org 0x39138
cursor:
.org 0x39140
active:
.org 0x39144
overflow:
.org 0x3926c
unpin:
.org 0x39828
pressure:
 cmp r1,#8192
 movls r7,#38400
 b begin
storebound:
 ldr r0,cursor
 ldr r1,[r0]
 cmp r1,#0
 mov r1,r1,lsr #16
 moveq r1,#63
 cmp r8,r1
 movlo r1,r8
 strh r1,[r0,#2]
 b after
.org 0x3a37c
 ldrh r0,[r0]

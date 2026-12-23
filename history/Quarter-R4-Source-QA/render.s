.syntax unified
.arm
.org 0x440
column:
 ldrh sl,[r1]
 cmp r5,sl
 bge advance
 movs sl,r3,asr #16
 movmi sl,#0
 cmp sl,#79
 movhi sl,#79
 ldrb fp,[r2,sl,lsl #5]
 cmp r9,#0
 ldrbne fp,[r9,fp]
 cmp fp,#255
 beq clear
 strh r5,[r1]
 tst r8,#1
 strhne r5,[r1,#2]
 strbeq fp,[r0]
 orrne fp,fp,fp,lsl #8
 strhne fp,[r0]
 mov ip,#1
advance:
 add r0,r0,r7
 add r1,r1,r7,lsl #1
 add r3,r3,r4
 subs r6,r6,#1
 bgt column
 b finish
clear:
 tst r8,#2
 beq advance
 strh r5,[r1]
 tst r8,#1
 strhne r5,[r1,#2]
 b advance
.org 0x4c0
 orr r7,r5,r5,lsl #16
pair:
 ldrh sl,[r1]
 add fp,r1,#480
 ldrh fp,[fp]
 cmp r5,sl
 cmpge r5,fp
 bge step
 movs lr,r3,asr #16
 movmi lr,#0
 cmp lr,#79
 movhi lr,#79
 ldrb lr,[r2,lr,lsl #5]
 cmp r9,#0
 ldrbne lr,[r9,lr]
 cmp lr,#255
 beq blank
 orr lr,lr,lr,lsl #8
 mov ip,#1
 cmp r5,sl
 strlt r7,[r1]
 strhlt lr,[r0]
 cmp r5,fp
 strlt r7,[r1,#480]
 strhlt lr,[r0,#240]
step:
 add r0,r0,#480
 add r1,r1,#960
 add r3,r3,r4
 subs r6,r6,#1
 bgt pair
 b finish
blank:
 tst r8,#2
 beq step
 cmp r5,sl
 strlt r7,[r1]
 cmp r5,fp
 strlt r7,[r1,#480]
 b step
.org 0x554
finish:
.org 0x6978
 mov r8,r9
solid:
 mov sl,r5,lsr #16
 ldrh r9,[r1]
 add fp,r1,#480
 ldrh lr,[fp]
 cmp r9,sl
 cmpls lr,sl
 bls more
 and fp,r3,#0xfe00
 mov fp,fp,lsr #4
 add fp,fp,r3,lsr #27
 ldrb fp,[r2,fp]
 ldrb fp,[r8,fp]
 orr fp,fp,fp,lsl #8
 cmp r9,sl
 orr r9,sl,sl,lsl #16
 strhi r9,[r1]
 strhhi fp,[r0]
 cmp lr,sl
 strhi r9,[r1,#480]
 strhhi fp,[r0,#240]
 mov ip,#1
more:
 add r0,r0,#2
 add r1,r1,#4
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne solid
 mov r0,ip
 pop {r4-r9,sl,fp,lr}
 bx lr
.org 0x6a1c
 ldr r8,palette
 ldr r8,[r8]
 mov ip,#0
tile:
 mov sl,r5,lsr #16
 ldrh r9,[r1]
 add fp,r1,#480
 ldrh lr,[fp]
 cmp r9,sl
 cmpls lr,sl
 bls next
 and fp,r3,#0xfe00
 mov fp,fp,lsr #4
 add fp,fp,r3,lsr #27
 ldrb fp,[r2,fp]
 cmp r8,#0
 ldrbne fp,[r8,fp]
 cmp fp,#255
 beq next
 orr fp,fp,fp,lsl #8
 cmp r9,sl
 orr r9,sl,sl,lsl #16
 strhi r9,[r1]
 strhhi fp,[r0]
 cmp lr,sl
 strhi r9,[r1,#480]
 strhhi fp,[r0,#240]
 mov ip,#1
next:
 add r0,r0,#2
 add r1,r1,#4
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne tile
 mov r0,ip
 pop {r4-r9,sl,fp,lr}
 bx lr
.org 0x6abc
opaque:
 mov sl,r5,lsr #16
 ldrh r9,[r1]
 ldrh lr,[r1,r8]
 cmp r9,sl
 cmpls lr,sl
 bls skip
 and fp,r3,#0xfe00
 mov fp,fp,lsr #4
 add fp,fp,r3,lsr #27
 ldrb fp,[r2,fp]
 orr fp,fp,fp,lsl #8
 cmp r9,sl
 orr r9,sl,sl,lsl #16
 strhi r9,[r1]
 strhhi fp,[r0]
 cmp lr,sl
 strhi r9,[r1,r8]
 strhhi fp,[r0,#240]
 mov ip,#1
skip:
 add r0,r0,#2
 add r1,r1,#4
 add r3,r3,r4
 add r5,r5,r6
 subs r7,r7,#1
 bne opaque
 mov r0,ip
 pop {r4-r9,sl,fp,lr}
 bx lr
.org 0x6b38
palette:

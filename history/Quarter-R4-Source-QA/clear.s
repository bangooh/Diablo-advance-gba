.syntax unified
.arm
.macro fill
 mov r3,#0x85000000
 orr r3,r3,#256
again\@:
 cmp r1,#256
 addlo r3,r1,#0x85000000
 str r5,[r6]
 str r2,[r6,#4]
 add r2,r2,#1024
 subs r1,r1,#256
 str r3,[r6,#8]
 bhi again\@
 nop
 nop
.endm
.org 0x20d3c
 str r9,[sp,#212]
 fill
 mov r0,#6656
.org 0x20d88
 fill
 mov r0,#13312
.org 0x20dbc

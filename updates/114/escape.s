.syntax unified
.thumb
.section .escape,"ax"
.thumb_func
.global escape
escape:
 movs r0,r5
 lsls r1,r5,#16
 ldr r1,=8191
 cmp r5,r1
 bne normal
 movs r1,#1
 negs r1,r1
 bx lr
normal:
 lsls r1,r5,#16
 bx lr
.ltorg

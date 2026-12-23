.syntax unified
.arm
.section .text.gate,"ax"
.global _start
_start:
 push {r1,r2,r3,lr}
 mov r0,r9
 bl blocked
 cmp r0,#0
 pop {r1,r2,r3,lr}
 subeq r7,r9,#13952
 bxeq lr
 mov r0,#0
 ldr pc,=0x0804c5e0

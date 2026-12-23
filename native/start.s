.syntax unified
.cpu arm7tdmi
.arm
.section .start,"ax"
.global _start
_start:
b boot
.space 188
boot:
mov r0,#0x12
msr cpsr_c,r0
ldr sp,=0x03007fa0
mov r0,#0x1f
msr cpsr_c,r0
ldr sp,=0x03007f00
ldr r0,=__bss_start
ldr r1,=__bss_end
mov r2,#0
1: cmp r0,r1
strlo r2,[r0],#4
blo 1b
ldr r0,=__iwram_load
ldr r1,=__iwram_start
ldr r3,=__iwram_end
2: cmp r1,r3
ldrlo r2,[r0],#4
strlo r2,[r1],#4
blo 2b
ldr r0,=main
bx r0
b .

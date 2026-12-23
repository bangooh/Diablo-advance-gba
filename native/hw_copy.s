@ Hardware-floor build: one bitmap row (240 bytes, EWRAM) into its eight-byte
@ slots in 30 consecutive 8bpp tiles (64-byte stride, VRAM).
@ void hwCopyRowAsm(const void*src,void*dst)
.syntax unified
.cpu arm7tdmi
.arm
.section .text
.balign 4
.global hwCopyRowAsm
hwCopyRowAsm:
 push {r4-r9}
 mov r12,#7
1:
 ldmia r0!,{r2-r9}
 str r2,[r1]
 str r3,[r1,#4]
 str r4,[r1,#64]
 str r5,[r1,#68]
 str r6,[r1,#128]
 str r7,[r1,#132]
 str r8,[r1,#192]
 str r9,[r1,#196]
 add r1,r1,#256
 subs r12,r12,#1
 bne 1b
 ldmia r0!,{r2-r5}
 str r2,[r1]
 str r3,[r1,#4]
 str r4,[r1,#64]
 str r5,[r1,#68]
 pop {r4-r9}
 bx lr

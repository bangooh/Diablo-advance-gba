.syntax unified
.arm
.section .text
.global sector,distance
@ R74 has already rejected the rear three sectors. ip = forward projection,
@ r0 = unsigned lateral projection. Use its same tan(22.5 deg) approximation.
sector:
 mov r2,#106
 mul r3,r2,r12
 cmp r3,r0,lsl #8
 bge distance
 mul r3,r2,r0
 cmp r3,r12,lsl #8
 addle r2,r7,#0x200000
 addgt r2,r7,#0x400000
 b compare
distance:
 mov r2,r7
compare:
 @ Keep squared distance in r7 for visibility and line-of-sight testing.
 @ The original frame leaves [sp] unused. Commit the score only on success.
 cmp r2,r11
 strlt r2,[sp]
 ldrlt pc,=0x08027e3c
 ldr pc,=0x08027e5c
.ltorg

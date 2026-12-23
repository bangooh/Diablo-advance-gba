.syntax unified
.arm
.global dispatch,loadtiles,animate,cell,texel
dispatch:
 ldr ip,=0x2029a98
 ldr ip,[ip]
 cmp ip,#16
 subne ip,ip,#8
 cmpne ip,#3
 bhi normal
 ldr ip,=copy+1
 bx ip
normal:
 b old
loadtiles:
 cmp lr,#0
 ldr r0,=0x80a87f6
 cmp lr,r0
 bne resume
 cmp r8,#5
 blo resume
 ldr r0,=compressed
 ldr r1,=0x2029a98
 ldr r1,[r1]
 cmp r1,#16
 ldreq r1,=decode
 ldrne r1,=emission
 ldr r2,=0x6001800
 ldr r3,=0x6003c00
 ldr r7,=0x6003300
loop:
 cmp r2,r7
 addeq r1,r1,#16
 addeq r7,r7,#768
 ldrb r4,[r0],#1
 and r5,r4,#15
 ldrb r5,[r1,r5]
 ldrb r6,[r1,r4,lsr #4]
 orr r5,r5,r6,lsl #8
 strh r5,[r2],#2
 cmp r2,r3
 blo loop
 b finish
resume:
 add r0,r8,#1
 b next
animate:
 ldr r0,=0x2025fac
 ldr r0,[r0]
 cmp r0,#0
 bne skip
 ldr r0,=0x2029a98
 ldr r0,[r0]
 ldr r1,=colors
 ldr ip,=dim
 cmp r0,#16
 beq water
 sub r0,r0,#8
 cmp r0,#3
 bhi skip
 b cycle
water:
 ldr r0,=0x2026611
 ldrb r0,[r0]
 add r1,r1,#64
 add ip,ip,#24
 cmp r0,#3
 addhs r1,r1,#64
 addhs ip,ip,#24
cycle:
 ldr r0,=0x2025fb4
 ldr r0,[r0]
 and r0,r0,#60
 add r1,r1,r0,lsr #1
 ldr r0,=0x50001d0
 mov r2,#16
pal:
 ldrh r3,[r1],#2
 strh r3,[r0],#2
 subs r2,r2,#1
 bne pal
 ldr r0,=0x50001c4
 mov r2,#12
dark:
 cmp r2,#6
 addeq r0,r0,#32
 ldrh r3,[ip],#2
 strh r3,[r0],#2
 subs r2,r2,#1
 bne dark
skip:
 b original
.ltorg
.thumb
.thumb_func
cell:
 ldr r0,[sp,#44]
 lsls r2,r7,#1
 ldrh r2,[r0,r2]
 subs r2,#55
 cmp r2,#105
 bhi plain
 ldr r0,=lookup
 lsls r2,r2,#4
 adds r0,r0,r2
 ldrb r2,[r0]
 cmp r2,#0
 beq plain
 str r0,[sp,#100]
 movs r2,#1
 bx lr
plain:
 movs r0,#0
 str r0,[sp,#100]
 ldr r0,[sp,#68]
 ldrb r2,[r0,r7]
 bx lr
.thumb_func
texel:
 ldr r3,[sp,#100]
 cmp r3,#0
 beq ground
 ldrb r0,[r3,r0]
 cmp r5,#144
 blo out
 subs r0,#96
 cmp r5,#176
 blo rem
 adds r0,#108
 cmp r5,#208
 blo rem
 adds r0,#108
rem:
 ldr r3,=remap
 ldrb r0,[r3,r0]
out:
 movs r5,r1
 bx lr
ground:
 lsrs r5,r5,#4
 ldr r3,=shades
 ldrb r5,[r3,r5]
 adds r0,r0,r5
 movs r5,r1
 bx lr
.align 2
shades: .byte 0,0,16,16,16,32,32,32,48,48,48,64,64,80,80,80
.ltorg
.arm
.global wall
wall:
 ldr r0,=0x2025fac
 ldr r0,[r0]
 cmp r0,#0
 bne keep
 sub r1,r7,#55
 cmp r1,#105
 bhi keep
 ldr r2,=0x2029a98
 ldr r2,[r2]
 cmp r2,#16
 subne r2,r2,#8
 cmpne r2,#3
 bhi keep
 ldr r2,=lookup
 ldrb r2,[r2,r1,lsl #4]
 cmp r2,#0
 bne omit
keep:
 b continuewall
.ltorg

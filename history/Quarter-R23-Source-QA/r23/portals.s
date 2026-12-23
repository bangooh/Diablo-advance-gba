.syntax unified
.arm
.global floor,select,side,cap,frames,scale
floor:
 ldr ip,=0x2025fac
 ldr ip,[ip]
 cmp ip,#0
 bne old
 ldr ip,=0x2029a98
 ldr ip,[ip]
 cmp ip,#14
 bhs old
 push {r4-r10,lr}
 mov r9,#0
 b early
.global test_sight
test_sight:
 ldr ip,=0x2029a98
 ldr ip,[ip]
 cmp ip,#14
 bhs sight
 push {r4-r10,lr}
 mov r9,#1
early:
 sub sp,sp,#16
 ldr r4,=0x3007134
 ldr r5,[r4,#4]
 ldr r4,[r4]
 sub r6,r4,#2
 cmp r6,#74
 bhi skip
 sub r6,r5,#3
 cmp r6,#73
 bhi skip
 add r5,r5,r5,lsl #2
 add r4,r4,r5,lsl #4
 ldr r5,=0x2020455
 add r4,r4,r5
 adr r5,l1
 cmp ip,#4
 adrge r5,l2
 cmp ip,#8
 adrge r5,l3
 cmp ip,#12
 adrge r5,l4
 mov r6,#0
 mov r8,#1
cover:
 ldrsh r7,[r5],#2
 cmp r7,#0
 beq draw
 ldrb ip,[r4,r7]
 strb ip,[sp,r6]
 cmp ip,#0
 strbeq r8,[r4,r7]
 add r6,r6,#1
 b cover
draw:
 cmp r9,#0
 bne see
 bl old
 b reset
see:
 bl sight
reset:
 sub r5,r5,#2
restore:
 ldrsh r7,[r5,#-2]!
 subs r6,r6,#1
 ldrb ip,[sp,r6]
 strb ip,[r4,r7]
 bne restore
 add sp,sp,#16
 pop {r4-r10,lr}
 bx lr
skip:
 add sp,sp,#16
 cmp r9,#0
 pop {r4-r10,lr}
 bne sight
 b old
l1: .short -241,-240,-239,-161,-160,-159,-81,-79,0,0
l2: .short 2,81,82,162,0,0
l3: .short -241,-161,-81,-1,79,159,160,161,0,0
l4: .short -79,1,2,79,80,159,160,240,241,242,0,0
.ltorg
select:
 sub r0,r1,r2
 cmp r0,#0
 moveq r0,#0
 cmp r0,#12
 moveq r0,#1
 cmp r0,#24
 moveq r0,#2
 cmp r0,#36
 moveq r0,#3
 adr r2,angles
 ldrb r2,[r2,r0]
 ldr r1,=0x2028a4c
 ldrb r1,[r1]
 add r1,r1,r2
 and r1,r1,#224
 mov r1,r1,lsr #5
 add r1,r1,r0,lsl #3
 add r1,r1,r1,lsl #1
 adr r2,frames
 add r1,r2,r1,lsl #2
 ldr r2,[r1]
 b resume
angles: .byte 144,208,80,16
scale:
 ldr ip,=0x2029a98
 ldr ip,[ip]
 cmp ip,#4
 addhs r0,r0,r0,lsr #1
 ldrh r1,[fp,#4]
 b size_next
side:
 cmp r2,#17
 bne poly
cap:
 add r1,r1,r1,lsl #2
 mov r1,r1,lsr #4
 b poly
.ltorg
frames:
 .space 384

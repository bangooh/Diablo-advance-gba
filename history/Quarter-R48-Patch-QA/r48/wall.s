.syntax unified
.arm
.text
push {r4-r11,lr}
add lr,sp,#36
ldmia lr,{r4-r8}
ldr r9,shade
ldr r9,[r9]
mov r12,#0
cmp r6,#0
ble done
tst r8,#4
bne dual
tst r8,#1
bne generic
cmp r3,#5242880
bhs generic
sub r10,r6,#1
mla r11,r4,r10,r3
cmp r11,#5242880
bhs generic
tst r8,#2
beq generic
mov lr,#480
sub r1,r1,lr
cmp r9,#0
bne tinted
tst r6,#1
bne odd
.macro pixel mask=0, tint=0
ldrh r10,[r1,lr]!
cmp r5,r10
lsrlt r10,r3,#16
ldrblt r11,[r2,r10,lsl #5]
.if \tint
ldrblt r11,[r9,r11]
.endif
.if \mask
cmplt r11,#255
strhlt r5,[r1]
.else
strhlt r5,[r1]
cmplt r11,#255
.endif
strblt r11,[r0]
movlt r12,#1
add r0,r0,#240
add r3,r3,r4
.endm
pair:
pixel
odd:
pixel
subs r6,r6,#2
bgt pair
b done
tinted:
tintloop:
pixel 0,1
subs r6,r6,#1
bgt tintloop
b done
.org 0x118
generic:
.space 128
dual:
.space 148
done:
.space 8
shade:

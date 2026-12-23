.syntax unified
.arm
.section .gate,"ax"
.global cursor_gate,close_gate,wounded,gold_gate,collect
cursor_gate:
 mov r5,r0
 ldr r8,=0x20289cc
 add fp,r8,#4
 ldr ip,=move
 mov lr,pc
 bx ip
 ldr pc,=0x802b5f8
close_gate:
 mov r0,#0
 cmp r1,#5
 moveq r0,#1
 ldr pc,=0x8026eb8
wounded:
 cmp r4,#2
 ldreq ip,=0x202660a
 ldrbeq ip,[ip]
 cmpeq ip,#2
 moveq r1,#0
 cmp r4,#9
 ldr pc,=0x805123c
gold_gate:
 ldr ip,=update
 mov lr,pc
 bx ip
 mov r0,r4
 ldr pc,=0x8024a8c
.type collect,%function
collect:
 push {r4-r11,lr}
 sub sp,sp,#4
 mov r5,r0
 mov r4,#1
 ldr pc,=0x802800c
.ltorg
.macro thumbcall target
 ldr ip,=\target
 mov lr,pc
 bx ip
.endm
.section .alloc,"ax"
.global new_pool
new_pool:
 ldr ip,=pool
 bx ip
.ltorg
.section .bag,"ax"
.global dropped,rolled,created,book,hud_gate
bag:
 thumbcall slot
 cmp r0,#0
 ldreq pc,=0x803a9a4
 ldr r7,=0x2039fb0
 add r7,r7,r0,lsl #3
 ldr pc,=0x803a910
dropped:
 mov r0,r7
 thumbcall commit
 mov ip,#0
 cmp r4,#46
 ldr pc,=0x803a974
rolled:
 mov r0,r3
 thumbcall commit
 ldr pc,=0x80426b4
created:
 mov r0,r1
 thumbcall commit
 mov r0,#1
 ldr pc,=0x803f2d8
book:
 mov r0,r7
 mov r1,r4
 thumbcall detail
 ldr r9,=0x20289e8
 ldr r1,[sp,#8]
 ldr pc,=0x8065e04
hud_gate:
 push {r4,lr}
 ldr ip,=0x845b560
 mov lr,pc
 bx ip
 thumbcall icon
 pop {r4,lr}
 bx lr
.ltorg
.section .random,"ax"
random:
 thumbcall slot
 cmp r0,#0
 moveq r0,#0
 ldreq pc,=0x80426b8
 mvn r7,#0
 mov r5,#2
 mov r2,r0
 ldr pc,=0x8042184
.ltorg
.section .named,"ax"
named:
 thumbcall slot
 cmp r0,#0
 ldreq pc,=0x803f2d4
 mov r5,r0
 ldr pc,=0x803f040
.ltorg
.section .random,"ax"
.section .extra,"ax"
.global class_info,pinned
class_info:
 ldr r0,=0x2028a2c
 ldr r0,[r0]
 adr r2,classes
 ldr r2,[r2,r0,lsl #2]
 mov r0,#37
 mov r1,r4
 mov r3,#33
 ldr pc,=0x8067fcc
classes:
 .word warrior,rogue,sorc
warrior: .asciz "CLASS  MP 30%  ATTACK SPEED"
rogue: .asciz "CLASS  MP 30%  MULTI SHOT"
sorc: .asciz "CLASS  RESTORE MANA"
.align 2
pinned:
 push {r4,lr}
 ldr ip,=0x80267d4
 mov lr,pc
 bx ip
 mov r0,#38
 mov r1,#19
 mov r2,#22
 mov r3,#24
 ldr ip,=0x8067e7c
 mov lr,pc
 bx ip
 mov r0,#18
 mov r1,#12
 ldr r2,=class_label
 mov r3,#36
 pop {r4,lr}
 ldr pc,=0x8067fcc
class_label: .asciz "CLASS"
.align 2
.ltorg
.section .random,"ax"
.global shrines,aim
shrines:
 thumbcall shrine
 add sp,sp,#116
 ldr pc,=0x80353d4
aim:
 push {r0-r3,ip,lr}
 mov r0,r5
 thumbcall travel
 mov r6,r0
 pop {r0-r3,ip,lr}
 ldr pc,=0x80528c0
.ltorg
.section .cost,"ax"
.global charge_check
charge_check:
 push {r4,lr}
 bl maxmp
 add r0,r0,r0,lsl #1
 add r0,r0,#5
 mov r1,#10
 svc 0x60000
 cmp r0,#0
 moveq r0,#1
 mov ip,r0
 ldr r0,=0x2039f80
 ldr r1,[r0]
 cmp r1,ip
 pop {r4,lr}
 bx lr
maxmp:
 ldr pc,=0x80398e0
.ltorg
.section .map,"ax"
.global map_entry,first_node,next_node
map_entry:
 push {r4,lr}
 thumbcall map_tick
 pop {r4,lr}
 ldr r2,[r4]
 ldr r3,[r5]
 ldr pc,=0x8063c4c
first_node:
 mov r1,#0
 str r1,[sp,#40]
 str r1,[sp,#36]
 b next_mask
next_node:
 mov r8,r3
 mov r5,ip
 ldr r1,[sp,#40]
 cmp r1,#0
 bne decode
 ldr r1,[sp,#36]
 add r1,r1,#1
next_mask:
 ldr r4,=0x203d54c
scan:
 cmp r1,#243
 ldreq pc,=0x8063fb4
 ldr r6,[r4,r1,lsl #2]
 cmp r6,#0
 addeq r1,r1,#1
 beq scan
 str r1,[sp,#36]
 ldr r6,=21846
 mul r7,r1,r6
 lsr r7,r7,#16
 str r7,[sp,#32]
 ldr r1,[r4,r1,lsl #2]
decode:
 sub r2,r1,#1
 and r2,r2,r1
 str r2,[sp,#40]
 eor r1,r1,r2
 ldr r4,=0x077cb531
 mul r7,r1,r4
 adr r4,bits
 lsr r7,r7,#27
 ldrb r7,[r4,r7]
 ldr r4,[sp,#36]
 add r7,r7,r4,lsl #5
 ldr r4,=0x203d918
 ldrb lr,[r4,r7]
 lsl lr,lr,#8
 lsl r6,lr,#16
 asr r6,r6,#16
 ldr r4,[sp,#32]
 add r2,r4,r4,lsl #1
 sub r7,r7,r2,lsl #5
 sub r2,r7,r4
 add r4,r7,r4
 mov r3,r8
 mov ip,r5
 ldr pc,=0x8063db8
bits: .byte 0,1,28,2,29,14,24,3,30,22,20,15,25,17,4,8,31,27,13,23,21,19,16,7,26,12,18,6,11,5,10,9
.ltorg
.section .worldfan,"ax"
.global bow_a,fan
bow_a:
 push {fp,lr}
 mov r0,#1
 mov r1,#0
 mov r2,#80
 ldr ip,=0x8027e04
 mov lr,pc
 bx ip
 cmp r0,#0
 ldrlt pc,=0x8029d04
 mov fp,r0
 ldr r1,=0x2028a54
 add r0,r0,r0,lsl #2
 add r1,r1,r0,lsl #3
 ldm r1,{r0,r1}
 ldr r2,=0x2025f94
 ldm r2,{r2,r3}
 sub r0,r0,r3
 sub r1,r1,r2
 ldr ip,=0x806ef00
 mov lr,pc
 bx ip
 ldr r1,=0x2028a50
 str r0,[r1]
 mov r0,fp
 ldr pc,=0x8029d04
.ltorg
.section .map,"ax"
.section .fan,"ax"
fan:
 mul lr,r0,r3
 mul r0,r1,r2
 subs r0,r0,lr
 rsbmi r0,r0,#0
 mov r1,#106
 mul r2,r1,r0
 adds r2,r2,ip,lsl #8
 ldrpl pc,=0x8027e3c
 ldr pc,=0x8027e5c
.ltorg

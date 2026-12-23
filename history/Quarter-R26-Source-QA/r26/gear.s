.arm
@ R4 is the affected item, R5 holds remaining durability.
cmp r5,#5
bhi finish
cmp r5,#0
beq show
cmp r5,#1
cmpne r5,#5
bne finish
show:
ldrb r1,[r4,#6]
sub r1,r1,#40
cmp r1,#6
bhi finish
adr r2,messages
ldr r2,[r2,r1,lsl #2]
cmp r5,#0
addeq r2,r2,#16
ldr r1,=0x203aa20
str r2,[r1]
ldr r1,=0x2025fa4
mov r2,#32768
str r2,[r1]
finish:
cmp r5,#0
bne ok
b broken
ok: b return_ok
.ltorg
messages: .word head,other,other,other,hand,guard,body
.macro msg title
1: .asciz "\title LOW"
.space 16-(.-1b)
.asciz "\title BROKEN"
.align 2
.endm
head: msg "HELM"
hand: msg "WEAPON"
guard: msg "SHIELD"
body: msg "ARMOR"
other: msg "GEAR"

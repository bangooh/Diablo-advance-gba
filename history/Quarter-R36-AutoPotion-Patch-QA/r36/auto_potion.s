.syntax unified
.arm
.text
.balign 4
/* Exact R35 binary-only hooks; addresses are offsets from 0x08000000. */
.equ ORIGIN,0x71b494
.equ STATE,0x0203ff40
.equ BELT,0x0203a0b3
.equ HP,0x02028a48
.equ MP,0x02039f80
.equ PAGE,0x02025f70
.equ MAGIC,0x02025f74
.equ CURSOR,0x020289e0
.equ PAD,0x106e
.macro CALL dest
 .word 0xeb000000 | (((\dest-ORIGIN-(.-base)-8)/4)&0xffffff)
.endm
.macro JUMP dest
 .word 0xea000000 | (((\dest-ORIGIN-(.-base)-8)/4)&0xffffff)
.endm
base:
.global frame_hook
frame_hook:
 push {r4,lr}
 mov r4,r0
 CALL 0x1a2b484 /* existing update/audio wrapper */
 mov r0,r4
 .word 0xeb000000 | (((.Lauto_tick-(.+8))/4)&0xffffff)
 pop {r4,lr}
 bx lr
.global auto_tick
.Lauto_tick:
auto_tick:
 push {r4-r10,lr}
 ldr r4,=STATE
 ldrb r5,[r4]
 ldrb r6,[r4,#1]
 orrs r1,r5,r6
 beq .Lreturn
 ldr r1,=PAGE
 ldr r2,[r1]
 cmp r2,#0
 ldrbeq r2,[r1,#4]
 cmpeq r2,#0
 bne .Lreturn
 ldr r1,=HP
 ldr r7,[r1]
 cmp r7,#0
 ble .Lreturn
 ldr r1,[r4,#4]
 subs r1,r1,r0
 movls r1,#0
 str r1,[r4,#4]
 bhi .Lreturn
 /* Compare actual HP and MP with dynamically recalculated maxima. */
 cmp r5,#0
 beq .Lmp
 CALL 0x3763c /* current maximum HP */
 mul r0,r5,r0
 add r7,r7,r7,lsl #2
 mov r7,r7,lsl #1
 cmp r7,r0
 movlo r5,#1
 movhs r5,#0
.Lmp:
 cmp r6,#0
 beq .Lscan_check
 CALL 0x398e0 /* current maximum MP (Q6) */
 mul r0,r6,r0
 ldr r1,=MP
 ldr r1,[r1]
 add r1,r1,r1,lsl #2
 mov r1,r1,lsl #1
 cmp r1,r0
 movlo r6,#1
 movhs r6,#0
.Lscan_check:
 orrs r0,r5,r6
 beq .Lreturn
 ldr r1,=BELT
 mov r7,#10 /* red absent */
 mov r8,#10 /* blue absent */
 mov r9,#10 /* yellow absent */
 mov r10,#0
.Lscan:
 ldrb r2,[r1,r10]
 cmp r2,#1
 cmpne r2,#78
 beq .Lred
 cmp r2,#2
 cmpne r2,#79
 beq .Lblue
 cmp r2,#3
 cmpne r2,#80
 bne .Lnext
 cmp r9,#10
 moveq r9,r10
 b .Lnext
.Lred:
 cmp r7,#10
 moveq r7,r10
 b .Lnext
.Lblue:
 cmp r8,#10
 moveq r8,r10
.Lnext:
 add r10,r10,#1
 cmp r10,#10
 blo .Lscan
 cmp r5,#0
 cmpne r7,#10
 movlo r0,r7
 blo .Luse
 cmp r6,#0
 cmpne r8,#10
 movlo r0,r8
 blo .Luse
 cmp r7,#10
 cmpeq r8,#10
 cmpeq r9,#10
 beq .Lreturn
 /* Yellow only if both other colors are absent. */
 cmp r7,#10
 cmpeq r8,#10
 bne .Lreturn
 mov r0,r9
.Luse:
 CALL 0x3aa18 /* townUseBelt(slot) */
 cmp r0,#0
 movne r0,#16384
 strne r0,[r4,#4]
.Lreturn:
 pop {r4-r10,lr}
 bx lr
.ltorg

.global options_input_hook
options_input_hook:
 /* Preserve original stack convention and reuse old rows 0..3. */
 push {r4,lr}
 ldr r12,=CURSOR
 ldr r1,[r12]
 tst r0,#64
 subne r1,r1,#1
 cmp r1,#0
 movlt r1,#6
 tst r0,#128
 addne r1,r1,#1
 cmp r1,#7
 movge r1,#0
 str r1,[r12]
 cmp r1,#4
 beq .Ladjust
 cmp r1,#5
 beq .Ladjust
 mov r3,r0,lsl #26
 mov r2,#1
 JUMP 0x2be68 /* original left/right and A handling; row 6 back patch */
.Ladjust:
 ldr r12,=STATE
 sub r1,r1,#4
 ldrb r2,[r12,r1]
 tst r0,#16
 bne .Lraise
 tst r0,#32
 beq .Lopt_done
 cmp r2,#0
 subhi r2,r2,#1
 b .Lopt_store
.Lraise:
 cmp r2,#8
 addlo r2,r2,#1
.Lopt_store:
 strb r2,[r12,r1]
.Lopt_done:
 pop {r4,lr}
 bx lr
.ltorg

.global draw_extra_hook
draw_extra_hook:
 /* Branch here from i != 3 after normal menu labels and cursor. */
 cmp r8,#4
 beq .Ldraw_percent
 cmp r8,#5
 beq .Ldraw_percent
 JUMP 0x666d4
.Ldraw_percent:
 ldr r2,=STATE
 sub r0,r8,#4
 ldrb r0,[r2,r0]
 cmp r0,#8
 movhi r0,#0
 adr r2,.Lpercent
 add r2,r2,r0,lsl #2
 mov r0,#181
 mov r1,r6
 mov r3,#34
 CALL 0x68740 /* original uiText */
 JUMP 0x666d4
.ltorg
.balign 4
.Lpercent:
 .ascii "Off\0" "10%\0" "20%\0" "30%\0" "40%\0" "50%\0" "60%\0" "70%\0" "80%\0"
.balign 4
.global option_names
option_names:
 .word 0x08077090,0x08076e1a,0x0807505f,0x08075acf
 .word (0x08000000+ORIGIN+(.Lhp_label-base))
 .word (0x08000000+ORIGIN+(.Lmp_label-base))
 .word 0x08074d62
.Lhp_label: .asciz "HP Potion Below"
.Lmp_label: .asciz "MP Potion Below"
.balign 4

.global revision_hook
revision_hook:
 ldr r1,=STATE
 ldrh r1,[r1]
 eor r0,r0,r1,lsl #16
 add sp,sp,#160 /* displaced instruction */
 JUMP 0x63aec
.ltorg

.global save_hook
save_hook:
 /* saveCurrentGame: r9 = snapshot, r0 = active quick slot */
 strb r0,[r9,#4077] /* displaced store */
 push {r0-r3}
 ldr r0,=STATE
 ldrb r1,[r0]
 ldrb r2,[r0,#1]
 orr r1,r1,r2,lsl #4
 add r2,r9,#4096
 strb r1,[r2,#110] /* padding between drops and dropCount */
 mov r1,#0xa6
 strb r1,[r2,#111]
 pop {r0-r3}
 JUMP 0x3c660
.ltorg

.global load_hook
load_hook:
 /* loadCurrentGame: r10 = validated snapshot, r0 = active quick slot. */
 strb r0,[r1] /* displaced store */
 push {r0-r3}
 ldr r0,=STATE
 add r2,r10,#4096
 ldrb r1,[r2,#111]
 cmp r1,#0xa6
 ldrbeq r1,[r2,#110]
 movne r1,#0
 and r3,r1,#15
 mov r1,r1,lsr #4
 cmp r3,#8
 movhi r3,#0
 cmp r1,#8
 movhi r1,#0
 strb r3,[r0]
 strb r1,[r0,#1]
 mov r1,#0
 str r1,[r0,#4]
 pop {r0-r3}
 JUMP 0x2cbe0
.ltorg

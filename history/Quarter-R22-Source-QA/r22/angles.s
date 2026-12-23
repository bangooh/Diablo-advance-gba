.syntax unified
.global nearby
nearby:
 ldr ip,=0x02029a98
 ldr ip,[ip]
 cmp ip,#4
 bhs blocked
 sub ip,r0,r2
 add ip,ip,#608
 cmp ip,#1216
 bhi blocked
 sub ip,r3,r1
 cmp ip,#1088
 bhi blocked
 mov r0,#1
 bx lr
blocked:
 b sight
.ltorg
.org 0xd8
.arm
.global select_frame,table,shade
select_frame:
 cmp r1,r2
 bne done
 ldr r0,=0x2028a4c
 ldrb r0,[r0]
 add r0,r0,#144
 and r0,r0,#224
 mov r0,r0,lsr #5
 add r0,r0,r0,lsl #1
 adr r1,table
 add r1,r1,r0,lsl #2
done:
 ldr r2,[r1]
 b resume
shade:
 cmp r2,#17
 moveq r1,r1,lsr #1
 b poly
.ltorg
table:
 .space 96

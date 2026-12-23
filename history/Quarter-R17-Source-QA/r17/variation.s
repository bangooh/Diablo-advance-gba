.syntax unified
.arm
.global _start
_start:
 push {r0-r6,ip,lr}
 ldr r0,=0x02025fac
 ldr r0,[r0]
 cmp r0,#0
 bne done
 ldr r0,=0x02029a98
 ldr r0,[r0]
 cmp r0,#16
 bhs done
 cmp lr,#0
 moveq r2,r1
 movne r2,r5
 moveq r3,r5
 movne r3,r1
 moveq ip,#160
 movne ip,#2
 movs r0,r0,lsr #2
 beq cathedral
 cmp r2,#2
 blo done
 ldr r6,=0x03007130
 ldr r6,[r6]
 add r1,r1,r1,lsl #2
 add r6,r6,r1,lsl #5
 add r6,r6,r5,lsl #1
 adr r4,tables
 ldr r4,[r4,r0,lsl #2]
 cmp lr,#0
 addne r4,r4,#2
 adr r1,limits
 ldr r1,[r1,r0,lsl #2]
 cmp r7,r1
 bhs done
 add r5,r4,r7,lsl #2
 ldrh r5,[r5]
 cmp r0,#3
 bne prior
 cmp r5,#788
 blo prior
 cmp r5,#800
 blo done
prior:
 ldrh r3,[r6,-ip]!
 cmp r3,r1
 addlo r3,r4,r3,lsl #2
 ldrhlo r3,[r3]
 cmp r3,r5
 beq replace
 ldrh r3,[r6,-ip]
 cmp r3,r1
 bhs done
 add r3,r4,r3,lsl #2
 ldrh r3,[r3]
 cmp r3,r5
 bne done
replace:
 cmp lr,#0
 ldreq r3,[sp,#20]
 ldrne r3,[sp,#4]
 add r3,r3,r3,lsl #2
 add r2,r2,r3
 and r2,r2,#15
 add r2,r2,r0,lsl #4
 ldr r3,=0x81f6128
 add r3,r3,r2,lsl #1
 ldrh r7,[r3]
 b done
cathedral:
 cmp r4,#0
 bne done
 add r2,r2,r3
 and r2,r2,#7
 ldr r3,=0x81f61a8
 ldrb r2,[r3,r2]
 str r2,[sp,#16]
done:
 pop {r0-r6,ip,lr}
 str r7,[sp,#48]
 b resume
tables:
 .word 0,0x813ed80,0x813f63c,0x813fefc
limits:
 .word 0,559,560,456
.ltorg

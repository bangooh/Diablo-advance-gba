.syntax unified
.arm
.org 0x5e0c
@ Width and source coordinate are already live. Save registers for the
@ original inner loop epilogue and bypass the second argument load.
 ldr ip,frame
 ldr ip,[ip]
 rsb r6,r6,r6,lsl #4
 add ip,ip,r6,lsl #4
 add ip,ip,r5
 ldr lr,[sp,#20]
 tst lr,#1
 push {r4-r7}
 mov r4,r1
 addeq r1,r5,r6,lsl #4
 sub r6,r0,r3
 mov r5,r7
 ldr r3,[sp,#32]
 ldrEq r7,depth
 ldreq r7,[r7]
 ldreq r0,zbuf
 addeq r1,r0,r1,lsl #1
 movne r1,#0
 mov r0,ip
 bl entry
.org 0x5e5c
.org 0x60a8
depth:
.org 0x60e4
frame:
.org 0x60e8
zbuf:
.org 0x6b9c
entry:

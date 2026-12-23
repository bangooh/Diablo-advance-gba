.syntax unified
.arm
.global player
player:
 cmp r0,#0
 bne normal
 ldr r1,=0x02028a14
 ldr r1,[r1]
 cmp r1,#0
 ble normal
 ldr r1,=0x02028a48
 ldr r1,[r1]
 cmp r1,#0
 beq normal
 b localHit
normal:
 ldr r1,=0x020296d4
 ldr pc,=0x08052070

@ Reserve a native floor-light slot only in the tomb and only while the
@ king is alive. The existing loop builds all fifteen lighting levels.
.global kingLight
kingLight:
 ldr ip,=0x02029a98
 ldr ip,[ip]
 cmp ip,#18
 bne done
 ldrb ip,[r4,#54]
 cmp ip,#0
 movne ip,#81
 strbne ip,[r4,#54]
done:
 ldr ip,=0x08104ab4
 ldr pc,=0x08039fa8

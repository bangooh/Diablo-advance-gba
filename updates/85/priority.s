.syntax unified
.arm
.text
.global priority
priority:
 @ Called only when the native selector has already found a door.
 @ lr holds its cell. ip holds squared distance plus the open-door penalty.
 ldr r0,=0x02029a98
 ldr r1,[r0]
 cmp r1,#14
 bhi door
 ldr r0,=0x02025f94
 ldr r1,[r0,#24]
 cmp r1,#0
 bne door
 ldr r1,=0x03007134
 ldr r2,[r0,#4]
 ldr r3,[r1]
 sub r2,r2,r3,lsl #8
 sub r2,r2,#128
 mul r3,r2,r2
 ldr r0,[r0]
 ldr r1,[r1,#4]
 sub r0,r0,r1,lsl #8
 sub r0,r0,#128
 mla r2,r0,r0,r3
 cmp r2,#129024
 bhi door
 bic r1,ip,#1048576
 cmp r2,r1
 @ Return zero to continue through normal prop, combat and stair checks.
 ldrlo pc,=0x08028734
door:
 ldr r0,=0x02028a18
 ldr pc,=0x080286ec
.ltorg

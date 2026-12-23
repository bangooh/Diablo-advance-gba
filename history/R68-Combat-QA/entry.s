.syntax unified
.arm
.global open_hook,update_hook,draw_hook
open_hook:
 ldr ip,=enter
 bx ip
update_hook:
 ldr ip,=0x02025f60
 ldr ip,[ip]
 cmp ip,#5
 ldrne pc,=0x0845bd00
 mov r1,r4
 ldr ip,=poll
 bx ip
draw_hook:
 ldrne pc,=0x0806cf44
 add sp,sp,#20
 pop {r4-r11,lr}
 ldr ip,=draw
 bx ip
.ltorg
.global game_hook,body_hook,save_guard
game_hook:
 ldr ip,=0x0203ffe0
 ldr ip,[ip]
 ldr r2,=0x66334d50
 cmp ip,r2
 ldrne pc,=0x09a2b484
 ldr ip,=game
 bx ip
body_hook:
 ldr ip,=0x0203ffe0
 ldr ip,[ip]
 ldr r2,=0x66334d50
 cmp ip,r2
 ldrne pc,=0x09aaccb4
 ldr ip,=body
 bx ip
save_guard:
 ldr ip,=0x0203ffe0
 ldr ip,[ip]
 ldr r2,=0x66334d50
 cmp ip,r2
 moveq r0,#1
 bxeq lr
 push {r4-r11,lr}
 ldr pc,=0x0803c0d8
.ltorg
.global dungeon_hook,travel
dungeon_hook:
 ldr ip,=0x0203ffe0
 ldr ip,[ip]
 ldr r2,=0x66334d50
 cmp ip,r2
 ldrne pc,=0x0805206c
 ldr ip,=body
 bx ip
@ Enter native map construction past the single player save step
.type travel,%function
travel:
 push {r4-r11,lr}
 sub sp,sp,#12
 mov r7,r0
 mov r8,#0
 mov r9,#0
 ldr fp,=0x02025fac
 ldr fp,[fp]
 ldr pc,=0x080293e4
.ltorg
.global ai_gate,hit_gate,stairs_gate
.macro client
 ldr ip,=0x203ffe0
 ldr r2,[ip]
 ldr r3,=0x66334d50
 cmp r2,r3
 ldrbeq r2,[ip,#12]
 cmpeq r2,#1
.endm
ai_gate:
 client
 ldreq pc,=0x08040950
 ldr r0,[sp,#20]
 ldr pc,=0x080401a4
stairs_gate:
 client
 moveq r0,#0
 bxeq lr
 push {r4-r11,lr}
 ldr pc,=0x08028e74
hit_gate:
 ldr ip,=0x203ffe0
 ldr ip,[ip]
 ldr r2,=0x66334d50
 cmp ip,r2
 bne vanilla
 push {r0-r2,lr}
 ldr ip,=submit
 mov lr,pc
 bx ip
 pop {r0-r2,lr}
 client
 bxeq lr
vanilla:
 push {r4-r11,lr}
 ldr pc,=0x08040e14
.ltorg

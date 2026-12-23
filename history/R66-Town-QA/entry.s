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
 moveq r0,#0
 bxeq lr
 push {r4-r11,lr}
 ldr pc,=0x0803c0d8
.ltorg

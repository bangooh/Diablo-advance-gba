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

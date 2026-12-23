.syntax unified
.arm
.global tick,select
tick:
 b wrap
 nop
select:
 ldr ip,=lookup
 bx ip
wrap:
 push {r5,lr}
 mov r1,r4
 ldr ip,=menu
 mov lr,pc
 bx ip
 mov r4,r0
 pop {r5,lr}
 bx lr

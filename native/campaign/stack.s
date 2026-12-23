.syntax unified
.cpu arm7tdmi
.arm
.section .romtext,"ax"
.global campaignWithStack
.type campaignWithStack,%function
/* fn(arg) on an explicitly reserved, eight-byte aligned scratch stack.
 * IRQs may remain enabled when the scratch memory is not IRQ-owned.
 * IRQ mode uses its banked IWRAM sp. Callee preserves r4 under AAPCS. */
campaignWithStack:
 stmdb sp!,{r4,lr}
 mov r4,sp
 mov ip,r0
 mov r0,r1
 bic sp,r2,#7
 adr lr,1f
 bx ip
1:
 mov sp,r4
 ldmia sp!,{r4,lr}
 bx lr
.size campaignWithStack,.-campaignWithStack

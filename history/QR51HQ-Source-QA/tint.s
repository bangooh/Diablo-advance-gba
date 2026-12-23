.syntax unified
.arm
.cpu arm7tdmi
.text
@ Only aligned, mapped palettes. Leave raw/transparent sentinels untouched.
cmp r10,#1
bls done
tst r10,#3
bne done
cmp lr,#20
blt done
ldr r5,[sp,#120+256]
cmp r5,#20
blt done
add r12,sp,#76
.rept 16
ldmia r10!,{r0-r3}
stmia r12!,{r0-r3}
.endr
add r10,sp,#76
done:
ldr r5,[sp,#36]
cmp lr,#149
ldr pc,=0x03005c34

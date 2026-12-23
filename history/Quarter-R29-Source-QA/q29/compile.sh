set -eu
cd q29
arm-none-eabi-gcc -c -mcpu=arm7tdmi -marm -Os -ffreestanding gate.c
arm-none-eabi-as -mcpu=arm7tdmi hooks.s -o hooks.o
arm-none-eabi-ld -T map.ld gate.o hooks.o -o app.elf
arm-none-eabi-size -A app.elf
arm-none-eabi-nm app.elf
for v in one two; do arm-none-eabi-objcopy -O binary -j .$v app.elf $v.bin;done

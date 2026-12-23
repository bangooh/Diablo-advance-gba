set -eu
arm-none-eabi-as -mcpu=arm7tdmi hook.s -o hook.o
arm-none-eabi-gcc -mthumb -mcpu=arm7tdmi -Os -fno-jump-tables -ffreestanding -fno-builtin -c minimap.c cursor.c gold.c world.c ui.c skills.c drops.c
arm-none-eabi-gcc -mthumb -mcpu=arm7tdmi -nostdlib -Wl,-T,layout.ld hook.o minimap.o gold.o cursor.o world.o ui.o skills.o drops.o -o code.elf
arm-none-eabi-size -A code.elf
python3 patch.py

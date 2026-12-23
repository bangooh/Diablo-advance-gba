set -eu
arm-none-eabi-as -mcpu=arm7tdmi entry.s -o entry.o
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-builtin -c combat.c hero.c lobby.c
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -nostdlib -Wl,-T,layout.ld entry.o lobby.o combat.o hero.o -lgcc -o lobby.elf
arm-none-eabi-objcopy -O binary -j .text lobby.elf lobby.bin
arm-none-eabi-objcopy -O binary -j .sync lobby.elf sync.bin
arm-none-eabi-nm -n lobby.elf >sym
arm-none-eabi-size lobby.elf
python3 patch.py

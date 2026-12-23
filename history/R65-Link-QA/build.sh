set -eu
arm-none-eabi-as -mcpu=arm7tdmi entry.s -o entry.o
arm-none-eabi-gcc -mcpu=arm7tdmi -mthumb -Os -ffreestanding -fno-builtin -nostdlib -Wl,-T,layout.ld entry.o lobby.c link.c -lgcc -o lobby.elf
arm-none-eabi-objcopy -O binary -j .text lobby.elf lobby.bin
arm-none-eabi-nm -n lobby.elf >sym
arm-none-eabi-size lobby.elf
python3 patch.py

set -eu
cd "$(dirname "$0")"
flags="-mthumb-interwork -mcpu=arm7tdmi -ffreestanding -fno-builtin -fno-strict-aliasing -fno-unwind-tables -fomit-frame-pointer -fstack-usage -Os -Wall -Wextra -Werror"
arm-none-eabi-gcc $flags -marm -c quarter.c ram.S
arm-none-eabi-gcc $flags -mthumb -c transport.c
arm-none-eabi-ld -T link.ld -o q.elf quarter.o transport.o ram.o
arm-none-eabi-objcopy -O binary -j .text q.elf code.bin
arm-none-eabi-nm -n q.elf >q.sym
python3 patch.py

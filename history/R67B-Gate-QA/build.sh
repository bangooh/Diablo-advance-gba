set -eu
arm-none-eabi-as -mcpu=arm7tdmi gate.s -o gate.o
arm-none-eabi-objcopy -O binary -j .text gate.o gate.bin
python3 patch.py

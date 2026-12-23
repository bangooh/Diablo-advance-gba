set -e
for test in test fx;do
arm-none-eabi-as -mcpu=arm7tdmi $test.s -o $test.o
arm-none-eabi-objcopy -O binary $test.o test.bin
python test.py
if [ "$test" = test ];then
python verify.py >hero.log
python simple.py >npc.log
else
python fx.py >effects.log
fi
done

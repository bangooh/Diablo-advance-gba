def run(args):return sp.check_output(('arm-none-eabi-'+args).split()).decode()
run('gcc -mcpu=arm7tdmi -marm -Os -ffreestanding -fno-builtin -nostdlib -Wl,-Ttext=0x0845b500,-e,hud hud.c -o hud.elf')
run('objcopy -O binary -j .text -j .rodata hud.elf hud.bin')
code=Path('hud.bin').read_bytes()
print(len(code))
assert len(code)<=0x300
b[0x45b500:0x45b500+len(code)]=code
fn=next(int(l.split()[0],16) for l in run('nm hud.elf').splitlines() if l.endswith(' T hud'))
put32(0x233b8,0xeb000000|((fn-0x80233c0)//4))

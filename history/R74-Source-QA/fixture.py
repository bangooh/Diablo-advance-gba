from pathlib import Path
import struct,subprocess
def simulate(name,items,func):
 b=bytearray(Path('QR74.gba').read_bytes())
 addr=0x30230+480
 # Test once at the end of a game tick, using the live item in the first equipment position.
 src=f'''.syntax unified
 .arm
 push {{r0-r12,lr}}
 ldr r4,=0x203ff9c
 ldr r1,[r4]
 cmp r1,#0
 bne done
 mov r0,#1
 str r0,[r4]
 sub sp,sp,#8
 mov r3,#0
 str r3,[sp]
 str r3,[sp,#4]
 {func}
 str r0,[r4]
 add sp,sp,#8
done:
 pop {{r0-r12,lr}}
 ldr pc,=0x{gate:x}
 .ltorg'''
 Path('fixture.s').write_text(src)
 subprocess.run('arm-none-eabi-as -mcpu=arm7tdmi fixture.s -o fixture.o && arm-none-eabi-objcopy -O binary fixture.o fixture.bin',shell=True,check=True)
 t=Path('fixture.bin').read_bytes();assert len(t)<188
 b[addr:addr+len(t)]=t
 struct.pack_into('<I',b,0x24a88,0xea000000+((addr-0x24a90)//4))
 Path('fixture.gba').write_bytes(b)
 a=['./sim','fixture.gba','-en72','clear','b20375c0=0','w203ff9c=0','w203ff9e=0','w203a0c0='+format(len(items),'x'),'b203a0fc=57']
 for i,k in items:
  p=0x2039fb0+8*i
  a.extend([f'w{p:x}=880',f'w{p+2:x}=980',f'w{p+4:x}={i:x}',f'w{p+6:x}=c{k:02x}'])
 subprocess.run(a+['@base','30','@result'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,timeout=5,check=True)
 d=Path('result').read_bytes()
 drops=[(d[i+6],d[i+4]) for i in range(0x39fb0,0x3a030,8)]
 print(name,d[0x3ff9c],d[0x3a0c0],drops)
gate=int(subprocess.check_output("arm-none-eabi-nm code.elf|grep ' gold_gate$'",shell=True).split()[0],16)
for label,code in [('item','ldr r0,=0x2029790;ldr r1,=0x1880;ldr r2,=0xd80;ldr ip,=0x803eefc;mov lr,pc;bx ip'),('loot','ldr r0,=0x1880;ldr r1,=0xd80;mov r2,#1;mov r3,#1;ldr ip,=0x8041fcc;mov lr,pc;bx ip')]:
 for n in [3,15]:
  simulate(label+str(n),[(i,8 if i==1 else 2) for i in range(1,n+1)],code)

from pathlib import Path
import hashlib,struct,subprocess,tempfile,sys
b=bytearray(Path('Diablo-Advance-R82.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='bc0b63c0dc58369dfdecb371e1d1d29c82e8a9c3d3bcbeeb9a314477dead88bf'
def write(a,v):struct.pack_into('<I',b,a,v)
def jump(a,d,link=False):
 assert abs(d-a-8)<33554432 and not (d-a)%4
 write(a,(0xeb000000 if link else 0xea000000)|(((d-a-8)//4)&0xffffff))
def asm(a,end,s,free=False):
 with tempfile.TemporaryDirectory() as t:
  subprocess.run(['arm-none-eabi-as','-mcpu=arm7tdmi','-o','o','-'],input=('.syntax unified\n.arm\n'+s+'\n.ltorg\n').encode(),cwd=t,check=True)
  subprocess.run(['arm-none-eabi-objcopy','-O','binary','o','bin'],cwd=t,check=True)
  data=Path(t,'bin').read_bytes()
 assert a+len(data)<=end,(hex(a),len(data),end-a)
 if free: assert not any(b[a:a+len(data)])
 b[a:a+len(data)]=data
def out(f):
 if '--stages' in sys.argv or f=='P1235':
  Path('R83-'+f+'.gba').write_bytes(b)
# P1 dirty flags, menu and transition full copies preserved.
asm(0x1c18,0x1c1c,'mov r1,#14')
jump(0x1c1c,0x1c60)
# Keep r4-r9 saved for the entire transfer. Advance the tile pointer by
# 8 each row plus 1856 at each eighth line, accounting for 1792 consumed.
asm(0x79ac,0x7a08,'''
 push {r4-r10,lr}
 mov r10,r1,lsl #3
 mov r1,#0x4000
 orr r1,r1,#0x6000000
loop:
 .word 0
 subs r10,r10,#1
 beq done
 sub r1,r1,#1792
 add r1,r1,#8
 tst r10,#7
 addeq r1,r1,#1856
 b loop
done:
 pop {r4-r10,lr}
 bx lr''')
jump(0x79bc,0x7da8,True)
write(0x7df0,0xe12fff1e)
out('P1')
# P2 lighting image is 352 bytes. Leave stack-relative offsets unchanged.
asm(0x1a3c8dc,0x1a3c8e4,'ldmia r2!,{r4-r6}\nstmia r3!,{r4-r6}')
jump(0x1a3c8e4,0x1a3c8f4)
# Resident ARM map transfer loop in the retired clean-HUD counter.
# Literal after each 768-byte image restores its expected r0.
asm(0x1c20,0x1c38,'''
copy:
 ldmia r0!,{r2-r4,r6,r7,r9,ip,lr}
 stmia r1!,{r2-r4,r6,r7,r9,ip,lr}
 subs r11,r11,#1
 bne copy
 ldr r0,[r0]
 mov pc,sp''')
for a,end,v in [(0x1a3c930,0x1a3cc50,0x9a3cc50),(0x1a3d128,0x1a3d4d4,0x202ba3e)]:
 assert not any(b[end:end+4])
 write(end,v)
 asm(a,a+8,'ldr pc,=0x30009b8')
out('P12')
# P3 exact rounded zoom with original integer fallback.
for start,stop,addr,width in [(300,1152,0x71c3c0,2),(1152,2816,0x1a3dd54,1)]:
 data=b''.join(((686*256+d//2)//d).to_bytes(width,'little') for d in range(start,stop))
 assert not any(b[addr:addr+len(data)])
 b[addr:addr+len(data)]=data
z=0x1a3e4d4
asm(z,0x1a3e510,'''
 cmp r1,#1152
 ldrlo ip,=0x871c3c0-600
 addlo ip,ip,r1,lsl #1
 ldrhlo r0,[ip]
 bxlo lr
 cmp r1,#2816
 ldrlo ip,=0x9a3dd54-1152
 ldrblo r0,[ip,r1]
 bxlo lr
 ldr pc,=0x871c274''',True)
for a in (0x71bcd8,0x71c080):jump(a,z,True)
out('P123')
# P5 preserve all secondary checks for size, palette and bounds.
asm(0x79e4,0x7a08,'''
scan:
 ldr r3,[r4]
 cmp r3,r6
 bxeq ip
 add r4,r4,#16
 add r0,r0,#1
 cmp r0,#64
 blo scan
 ldr pc,=0x8038d68''')
asm(0x38cf0,0x38cfc,'adr ip,.+32\nldr pc,=0x300677c')

# R82 poses include row extents. Cap warm data at 32 KiB of the shared
# 38400-byte pool. Stop before clip end or repeated pose.
limits=[]
for a in range(6):
 first,count=struct.unpack_from('<HB',b,0xb6476+54*38+14+4*a)
 assert first==10224+len(limits)
 for d in range(8):
  for f in range(count):
   used=0; keys=set()
   for j in range(f,min(f+4,count)):
    at=first+d*count+j
    key,w,h=struct.unpack_from('<IHH',b,0xb89e4+16*at)
    used+=(w*h+2*h+3)&~3
    if used>32768 or key in keys:break
    keys.add(key)
   assert 1<=len(keys)<=4
   limits.append(len(keys)-1)
assert len(limits)==464
table=0x1a3e3d4
assert not any(b[table:table+116])
b[table:table+116]=bytes(sum(limits[i+j]<<(2*j) for j in range(4)) for i in range(0,464,4))
jump(0x71c1a4,0x1a3e448,True)
asm(0x1a3e448,0x1a3e4d4,'''
 add ip,r3,r4
 ldr r7,=0x9a3e3d4-2556
 ldrb r7,[r7,ip,lsr #2]
 and ip,ip,#3
 add ip,ip,ip
 lsr r7,r7,ip
 and r7,r7,#3
 add r7,r7,#1
 add r7,r7,r4
 bx lr''',True)
out('P1235')

from assets import *
import subprocess,os,hashlib,functools
assert hashlib.sha256(rom).hexdigest()=='f673b8069bfc98222293467c11f817f94518ecf6a90de3b01e32fea1634749d9'
r=bytearray(rom)
def put(a,v):struct.pack_into('<I',r,a,v)
def get(a):return struct.unpack_from('<I',r,a)[0]
@functools.lru_cache(None)
def near(c,t=False):
 p=tc if t else dc
 return min(range(1,168),key=lambda i:sum((a-b)**2 for a,b in zip(c,p[i])))
def arr(name,l):return 'static const u8 '+name+'[]={'+','.join(map(str,l))+'};\n'
h=''
for n,a,shadow in [('townTint',0x13350c,152),('heroTint',0x8f2d0,134)]:
 h+=arr(n,[shadow if i in (0,167) or (n=="townTint" and i==142) else x for i,x in enumerate(r[a:a+256])])
h+=arr("mobShade",[145 if i%256 in (0,167) else (167 if v==0 else v) for i,v in enumerate(rom[0x8f3d0:0x8fbd0])])
h+=arr('hit',[134 if i in (0,167) else near(tuple(min(255,int(a*1.28)+b) for a,b in zip(c,(55,24,12)))) if i<168 else i for i,c in enumerate(dc)])
ids=[3]*105
def setid(v,*nums):
 for i in nums:ids[i]=v
setid(0,0);setid(1,1,78);setid(2,2,79);setid(4,8,9,10,*range(64,69));setid(5,11,*range(69,73));setid(6,85)
setid('mace',6,7,*range(59,64));setid('axe',*range(53,59));setid('helmut',12,13,23,24,26,94,97);setid('crownf',25,98)
setid('larmor',*range(14,19),27,28,29);setid('armor2',30,31,32,34);setid('fplatear',33,35,36,37,38,92)
setid('wshield',19,20);setid('shield',39,40,41,42);setid('fbook',21,22,103);setid('ring',*range(73,78),88,93,99)
setid('fbttlewh',3,80,104);setid('fbttlebr',81);setid('fbttlebb',82);setid('fbttleby',83,95);setid('fbttleor',84)
for i,n in zip([86,87,89,91,96,100,101,102],'cleaver rock fanvil bldstn innsign flazstaf fmush fbrain'.split()):setid(n,i)
frames=bytearray(r[0x206e40:0x207130]);pixels=bytearray()
clips={i:struct.unpack_from('<HH',r,0x11e1ba+4*i) for i in range(7)}
lut=bytes([255]+[near(tuple(pal[i:i+3])) for i in range(3,768,3)])
for n in dict.fromkeys(ids):
 if n in clips:continue
 fs=art(n);clips[n]=(len(frames)//8,len(fs))
 x,_,z,y=fs[-1].getbbox();cx=(x+z)//2
 for i in range(max(16,len(fs))):
  if i>=len(fs) or (i%2 and i<len(fs)-1 and n in 'armor2 larmor fplatear wshield cleaver axe mace shield innsign fanvil flazstaf'.split()):
   frames+=frames[-8:];continue
  f=fs[i];bb=f.getbbox();im=f.crop(bb)
  frames+=struct.pack('<IBBbB',len(pixels),*im.size,cx-bb[0],max(0,y+6-bb[1]))
  pixels+=im.tobytes().translate(lut)
h+='static const Clip clips[]={'+','.join('{%d,%d}'%clips[n] for n in ids)+'};\n'
Path('r35/tables.h').write_text(h)
os.environ.update(ZIG_GLOBAL_CACHE_DIR='/tmp/quarter-zig-cache',ZIG_LOCAL_CACHE_DIR='/tmp/quarter-zig-local')
def zig(args):subprocess.check_call([sys.executable,'-m','ziglang']+args.split())
zig('cc -target arm-freestanding-eabi -mcpu=arm7tdmi -marm -O2 -fno-builtin -nostdlib -Wl,-T,r35/link.ld r35/fix.c -o r35/fix.elf')
zig('objcopy -O binary r35/fix.elf r35/fix.bin')
sy={s[2]:int(s[0],16) for l in subprocess.check_output(['xcrun','nm','r35/fix.elf']).decode().splitlines() if len(s:=l.split())==3}
print(sy)
for s in '30e0 3590 3a2c 3c2c 3e28 4418 4814 49b4 5528 559c 58fc 5ac4 56c4c 57078 5716c 577b8'.split():
 a=int(s,16);assert r[a]==248;r[a]=126
assert r[0x31b0]==249;r[0x31b0]=127
for a,n in [(0x47a44,'drop'),(0x511b8,'npc'),(0x523fc,'hero'),(0x60d64,'hero'),(0x52c34,'hero')]:
 put(a,(0xea000000 if n=='drop' else 0xeb000000)|(((sy[n]-0x8000008-a)//4)&0xffffff))
put(0x82fc,sy['monster']);put(0x835c,sy['plan'])
for a in [0x5145c,0x51488,0x5149c,0x522fc,0x52324,0x5256c,0x52580,0x52594,0x60aa0,0x60ac0,0x60ad4,0x29d0,0x29f8,0x2a0c]:
 assert r[a]==167;r[a]=152 if 0x51000<a<0x52000 else 145
pos=0x6fd278
def append(v):
 global pos
 start=pos;r[pos:pos+len(v)]=v;pos+=(len(v)+3)&~3;return start
append(Path('r35/fix.bin').read_bytes())
base=append(pixels)-0x207130
for i in range(94*8,len(frames),8):struct.pack_into('<I',frames,i,struct.unpack_from('<I',frames,i)[0]+base)
put(0x5103c,0x8000000+append(frames))
print('remaining',0x71ba78-pos)
exec(Path('r35/stone.py').read_text())
print('free',0x71ba78-pos)
assert pos<=0x71ba78
Path('r35/r35.gba').write_bytes(r)

"""Build a verified P2 ROM from P1 R2 and the user's DIABDAT.MPQ."""
import hashlib,struct,sys,io,subprocess,wave
from pathlib import Path
import numpy as np,mpyq
from scipy.signal import resample_poly
from paths import groups
BASE='3ae78aba7c967a2c689930a5efb029e4b1a5d8e9c58b416573a9b869dfc6fb2b'
def require(ok,msg):
    if not ok:raise ValueError(msg)
def extract(a,path):
    name=path.replace('/','\\')+'.wav'
    h=a.get_hash_table_entry(name)
    require(h is not None,name)
    block=a.block_table[h.block_table_index]
    require(not block.flags&0x300,'Needs an uncompressed WAV entry: '+name)
    a.file.seek(a.header['offset']+block.offset)
    data=a.file.read(block.size)
    if block.flags&0x10000:
        key=a._hash(name.split('\\')[-1],'TABLE')
        if block.flags&0x20000:key=((key+block.offset)^block.size)&0xffffffff
        size=512<<a.header['sector_size_shift']
        def part(d,n):
            end=len(d)&~3
            return a._decrypt(d[:end],(key+n)&0xffffffff)+d[end:]
        data=b''.join(part(data[i:i+size],i//size) for i in range(0,len(data),size))
    return data
def encode(data,blocks):
    with wave.open(io.BytesIO(data)) as f:
        w=f.getsampwidth()
        require(w in (1,2),'Unsupported sample format')
        x=np.frombuffer(f.readframes(f.getnframes()),'u1' if w==1 else '<i2').reshape(-1,f.getnchannels()).mean(axis=1)
        x=resample_poly(x-x.mean(),3072,f.getframerate())
    n=blocks*128
    x=np.pad(x,(0,max(n-len(x),0)))
    # Retain the strongest transient and a little of its lead-in.
    energy=np.convolve(x*x,np.ones(n),'valid')
    start=max(0,int(energy.argmax())-n//12)
    x=x[start:start+n].copy()
    x-=x.mean()
    require(x.std()>0.01,'Silent clip')
    x*=27/x.std()
    x[:16]*=np.linspace(0,1,16);x[-64:]*=np.linspace(1,0,64)
    levels=np.array([-70,-50,-36,-25,-17,-10,-5,0,4,8,13,19,27,38,52,70])
    q=np.abs(x[:,None]-levels).argmin(axis=1).astype('uint8')
    return (q[::2]|(q[1::2]<<4)).tobytes()
def pack(mpq):
    a=mpyq.MPQArchive(mpq,listfile=False)
    clips=[('Monsters/'+g+s+'1',n) for g in groups for s,n in zip('ahd',[3,3,4])]
    clips[65]=("Sfx/Monsters/DiabloD",4)
    clips += [('Sfx/'+s,5)for s in ['Misc/Cast2','Misc/Fball','Misc/Cast6','Misc/Cast4','Misc/Portal','Misc/Guard','Items/Magic','Items/Chest']]
    bank=bytearray()
    for path,n in clips:
        bank.extend(encode(extract(a,path),n))
    require(len(bank)==260*64,'Bank size')
    return bank
def compile_code():
    subprocess.run('arm-none-eabi-gcc -Os -mcpu=arm7tdmi -marm -ffreestanding -nostdlib -Wl,-Ttext=0x09a2c400,-e,fill audio.c -o audio.elf'.split(),check=True)
    subprocess.run('arm-none-eabi-objcopy -O binary audio.elf audio.bin'.split(),check=True)
    return {s[2]:int(s[0],16)-0x8000000 for row in subprocess.check_output(['arm-none-eabi-nm','audio.elf'],text=True).splitlines() if len(s:=row.split())==3}
def build(base,mpq):
    b=Path(base).read_bytes()
    require(hashlib.sha256(b).hexdigest()==BASE,'Expected v0.8.1 P1 R2')
    rom=bytearray(b)
    def put(p,v):struct.pack_into('<I',rom,p,v)
    def insert(p,data):
        require(not any(b[p:p+len(data)]),'Region occupied')
        rom[p:p+len(data)]=data
    bank=pack(mpq)
    sym=compile_code()
    code=Path('audio.bin').read_bytes()
    require(len(code)<=0xc00,'Overlay exceeds free space')
    insert(0x1a2c400,code)
    insert(0x1a2e400,bank[:7168])
    insert(0x1ffc200,bank[7168:])
    put(0x124,0x203ff40)
    for p,name in [(0x40e8c,'impact'),(0x44570,'attack'),(0x29fd0,'spell'),(0x4a594,'shrine'),(0x28d50,'container')]+[(p,'fill')for p in [0x1a2a26c,0x1a2a274,0x1a2a370,0x1a2a430]]:
        delta=sym[name]-p-8
        require(delta%4==0 and -33554432<=delta<33554432,'Branch out of range')
        put(p,(0xea000000 if name=='spell' else 0xeb000000)|((delta//4)&0xffffff))
    put(0x29fb8,0xe1a00005)
    for p in (0x29fbc,0x29fc0,0x29fc4):put(p,0xe1a00000)
    require(len(rom)==33554432 and rom[0x787ee:0x787f5]==b'V0.8.1\0','ROM size/version')
    require((sum(rom[0xa0:0xbe])+0x19)&255==0,'Header checksum')
    require(rom[0x18ebf98:0x1a2a000]==b[0x18ebf98:0x1a2a000] and rom[0x1a30198:0x1a3c51a]==b[0x1a30198:0x1a3c51a],'Audio data changed')
    require(not any(rom[0x1ffec00:]),'QA hook area in use')
    print(len(code),len(bank),hashlib.sha256(rom).hexdigest())
    return rom
if __name__=='__main__':
    Path('Diablo-Quarter-v0.8.1-P2.gba').write_bytes(build(*sys.argv[1:]))

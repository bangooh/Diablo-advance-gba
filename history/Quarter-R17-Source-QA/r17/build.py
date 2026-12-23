from pathlib import Path
import subprocess,struct,hashlib
banks=[[26,531,303,284,30,303,531,276,30,26,284,531,303,30,276,284],[3,22,40,8,183,7,19,41,31,6,21,11,33,48,43,53],[212,179,308,195,205,33,176,227,210,189,215,197,203,314,187,199]]
stone=[1,2,1,3,2,3,1,3]
if __name__=='__main__':
 b=bytearray(Path('base.gba').read_bytes())
 assert hashlib.sha256(b).hexdigest()=='554d8b43feec2b35a420d8a8f7bce83dcd202562091c5890ee79199d12d0f075'
 for c in ['as -mcpu=arm7tdmi variation.s -o v.o','ld -Ttext=0x81d58e0 --defsym=resume=0x805a070 v.o -o v.elf','objcopy -O binary v.elf v.bin']:subprocess.run(('arm-none-eabi-'+c).split(),check=True)
 a=Path('v.bin').read_bytes();print(len(a));assert len(a)<=352
 b[0x1d58e0:0x1d58e0+len(a)]=a
 struct.pack_into('<48H8B',b,0x1f6148,*sum(banks,[]),*stone)
 struct.pack_into('<I',b,0x5a06c,0xea000000+((0x1d58e0-0x5a074)//4))
 Path('Diablo-Quarter-v0.8.1-P3-R17.gba').write_bytes(b)
 print(hashlib.sha256(b).hexdigest())

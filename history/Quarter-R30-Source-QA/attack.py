from pathlib import Path
import struct
def apply(b):
 def word(x,w):struct.pack_into('<I',b,x,w)
 def branch(x,y,link=True):
  d=(y-x-8)//4
  assert -8388608<=d<8388608
  word(x,(0xeb000000 if link else 0xea000000)|(d&0xffffff))
 for i,(addr,tail) in enumerate([(0x406c4,0x444a8),(0x40824,0x42f28)]):
  a=0x1ffc100+32*i
  assert len(set(b[a:a+20]))==1
  branch(addr,a)
  word(a,0xe92d500f)
  word(a+4,0xe5d7001c)
  branch(a+8,0x1a2c898)
  word(a+12,0xe8bd500f)
  branch(a+16,tail,False)
if __name__=='__main__':
 b=bytearray(Path('r30.gba').read_bytes());apply(b);Path('attack.gba').write_bytes(b)

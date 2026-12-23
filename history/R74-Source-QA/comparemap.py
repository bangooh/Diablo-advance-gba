import struct,subprocess as sp
from pathlib import Path
for move in ['0','10','20','40','80']:
 def run(r,*seq):
  sp.run(['./sim','QR%d.gba'%r,*seq],stdout=sp.DEVNULL,stderr=sp.DEVNULL,check=True)
 run(74,'-raw','360:'+move,'120','@u74','+here','4')
 a=Path('shots/07.rgb').read_bytes()
 run(73,'-here','b20296f4=0','60','@u73','4')
 b=Path('shots/06.rgb').read_bytes()
 n=sum(a[i:i+3]!=b[i:i+3] for y in range(3,67) for i in range((y*240+174)*4,(y*240+238)*4,4))
 print(move,n,flush=True)
 assert n==0
 exec(open('match.py').read())

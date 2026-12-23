from pathlib import Path
import hashlib,sys,subprocess,struct
original,base=map(Path,sys.argv[1:3])
d=original.read_bytes()
b=bytearray(base.read_bytes())
assert hashlib.sha256(d).hexdigest()=='0986a66c9a03fe7d3c976cdf462f687c73d7df27a50a40318ac538bff25f0d4d'
assert hashlib.sha256(b).hexdigest()=='3e2561bf6c0346f2f82b0f510fdbc922122aced859cee6ad52a7cfff009bb0a9'
subprocess.run(['gcc','-O2','project.c','-lm','-o','project'],check=True)
raw=subprocess.check_output(['./project',original])
j=48
for i in range(4):
 pos=0x1d0630+12*i
 o,w,h,x,y=struct.unpack_from('<IHHhh',raw,12*i)
 a,W,H=struct.unpack_from('<IHH',b,pos)
 assert a==o and w==W and h<=H
 old,ow,oh=struct.unpack_from('<IHH',d,pos)
 pixels=raw[j:j+w*h]
 assert len(pixels)==w*h and set(pixels)<=set(d[0x1d0660+old:0x1d0660+old+ow*oh])
 b[0x1d0660+o:0x1d0660+o+w*h]=pixels
 j+=w*h
assert j==len(raw)
b[0x1d0630:0x1d0660]=raw[:48]
Path('Diablo-Quarter-v0.8.1-P3-R8.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())

"""Compile transparent indexed game sprites from the supplied retail data."""
import mpyq,struct,hashlib
from extract_mpq134 import read_mpq
from pathlib import Path
archive=mpyq.MPQArchive('DIABDAT.MPQ',listfile=False)
def read(s):return read_mpq(archive,s)
pal=read('levels\\l1data\\l1.pal')
output=struct.unpack_from('<168H',Path('R87.gba').read_bytes(),0x8f0d0)
def dist(i,j):
 return sum((pal[i*3+c]-((output[j]>>(5*c))&31)*8)**2 for c in range(3))
lookup=[min(range(1,168),key=lambda j:dist(i,j)) for i in range(256)]
def cel(name,frame,w,scale):
 d=read('objects\\'+name+'.cel')
 a,b=struct.unpack_from('<II',d,4*frame)
 p=a+10;rows=[]
 assert d[a:a+2]==b'\x0a\0'
 while p<b:
  r=[]
  while len(r)<w:
   k=d[p];p+=1
   if k>=128:r.extend([None]*(256-k))
   else:r.extend(d[p:p+k]);p+=k
  assert len(r)==w,(name,p,len(r))
  rows.append(r)
 assert p==b
 xs=[x for r in rows for x,i in enumerate(r) if i!=None]
 left,right=min(xs),max(xs)
 while not any(i!=None for i in rows[-1]):rows.pop()
 while not any(i!=None for i in rows[0]):rows.pop(0)
 out=[]
 for y in range(0,len(rows),scale):
  row=[]
  for x in range(left,right+1,scale):
   pix=[k for rr in rows[y:y+scale] for k in rr[x:x+scale] if k!=None]
   row.append(255 if len(pix)<scale//2 else lookup[max(pix,key=lambda k:sum(pal[3*k:3*k+3]))] if name in ['Skulfire','Burncros','Candle2'] and max(pal[3*k] for k in pix)>210 else lookup[pix[len(pix)//2]])
  out.append(bytes(row))
 assert len(out)*len(row)<=1152
 return bytes([len(row),len(out)])+b''.join(reversed(out))
sprites=[('Skulfire',1,96,3),('TNudeM',2,128,4),('Decap',1,96,3),('Burncros',1,160,5),('Banner',1,96,4),('Candle2',1,96,3),('Skulfire',5,96,3),('Burncros',5,160,5),('Candle2',3,96,3),('Decap',4,96,3),('Barrelex',1,96,3),('Barrelex',5,96,4),('Barrelex',8,96,4),('Bcase',3,96,4),('Armstand',2,96,3),('WeapStnd',2,96,4),('Goatshrn',1,96,4),('Cauldren',1,96,4),('Cauldren',3,96,4)]
with open('assets.h','w') as f:
 for j,x in enumerate(sprites):
  data=cel(*x)
  print(j,x[0],*data[:2],len(data))
  print('static const B img%d[]={%s};'%(j,','.join(map(str,data))),file=f)
 print('static const B*const art[]={%s};'%','.join('img%d'%j for j in range(len(sprites))),file=f)

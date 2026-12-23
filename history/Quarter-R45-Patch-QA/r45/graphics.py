# Offline cleanup. Leave the 88 panel colors and separate UI banks intact.
def clean_world(off):
 colors=[]
 for i,v in enumerate(struct.unpack_from('<168H',b,off)):
  r,g,h=((v>>k)&31 for k in (0,5,10))
  if h>max(r,g):
   # Preserve the strongly saturated authored water / mana shades.
   if h>=18 and h-max(r,g)>=8:
    g=h=(g+h)//2
   elif h>=min(r,g)+2 or h<=4:
    r=g=h=(r*3+g*6+h+5)//10
  colors.append((r,g,h))
  struct.pack_into('<H',b,off+i*2,r+32*g+1024*h)
 return colors
world=clean_world(0x8f0d0)
town=clean_world(0x29eb02)
# Refit the additive LUT with a per-channel lower bound.
lut=0x1922a6
assert b[lut:lut+256]==bytes(range(256))
for d,(dr,dg,db) in enumerate(world):
 candidates=[d]+[i for i,(r,g,h) in enumerate(world) if i!=d and r>=dr and g>=dg and h>=db]
 for s,(sr,sg,sb) in enumerate(world):
  R,G,B=min(31,dr+sr),min(31,dg+sg),min(31,db+sb)
  def err(i):
   r,g,h=world[i]
   return (R-r)**2+(G-g)**2+(B-h)**2
  k=min(candidates,key=err)
  if not s:assert k==d
  b[lut+256*s+d]=k
for s in range(168):assert b[lut+256*s+168:lut+256*s+256]==bytes(range(168,256))

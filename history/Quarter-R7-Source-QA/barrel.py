import struct
def fallback(b):
 # The old 32-angle barrel has no live call in the R6 prop dispatch.
 # Keep its references valid with a single indexed copy of the current barrel.
 o,_,w,h,ax,ay=struct.unpack_from('<IH4B',b,0x206d98+13*12)
 src=b[0x1d58dd+o:0x1d58dd+o+w*h]
 pix=0x1f96b0
 start=20986+98*71
 b[pix+start:pix+30446]=bytes(30446-start)
 addr=3902
 pos=0
 for y in range(h):
  row=src[y*w:y*w+w]
  span=[j for j,k in enumerate(row) if k<254]
  l,r=(min(span),max(span)+1) if span else (0,0)
  struct.pack_into('<BB',b,0x1f7648+addr+2*y,l,r)
  struct.pack_into('<H',b,0x204d30+addr+2*y,pos)
  for j in range(l,r):
   c=row[j]
   v=15 if c>=254 else 5 if c in (0,2,105,129) else 4 if c in (38,52,64,114,142) else 1 if c in (28,58,101,155) else 3
   b[pix+start+pos+(j-l)//2]|=v<<(4*((j-l)%2))
  pos+=(r-l+1)//2
 assert start+pos<=30446
 for frame in range(192,224):
  struct.pack_into('<IIHHhh',b,0x1f6148+16*frame,start,addr,w,h,ax,ay)

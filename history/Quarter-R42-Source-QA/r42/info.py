import struct,collections,glob
b=open('r41/Quarter-R41-NPC-Lamp.gba',"rb").read()
def get(a):return struct.unpack_from('<I',b,a)[0]
frame,size,pix=[get(i)-0x8000000 for i in [0x38cb8,0x38cbc,0x38cc0]]
N=(size-frame)//16
def info(i):
 a,w,h=struct.unpack_from('<IHH',b,frame+16*i)
 n=struct.unpack_from('<H',b,size+2*i)[0]
 return pix+a,w,h,n
if __name__=='__main__':
 print(hex(frame),hex(size),hex(pix),N)
 print(collections.Counter((n>>15,b[a] if n else -1) for a,w,h,n in map(info,range(N))).most_common(15))
 for i in [0,500,1000,2000,5000,8000,12000,15000]:
  a,w,h,n=info(i);print(i,hex(a),w,h,n,b[a:a+10].hex())
 print([hex(get(i)) for i in range(0x615dc,0x615fc,4)])

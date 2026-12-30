import struct,hashlib,sys,pathlib
d=bytearray(pathlib.Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(d).hexdigest()=='a8b6bbfdd7288d573b87657c4bbcd0a718fcedf4fa1909cfd0e54cda400b6f91'
sym={l[2]:int(l[0],16)-0x8000000 for l in map(str.split,open('symbols')) if len(l)==3}
def word(a,v):struct.pack_into('<I',d,a,v)
for a,b,f in [(0x1a2a614,0x1a2b000,'core'),(0x1a2d7a8,0x1a2dffc,'gates')]:
 data=open(f+'.bin','rb').read()
 assert not any(d[a:a+len(data)]) and a+len(data)<=b
 d[a:a+len(data)]=data
cur=a+len(data)
for i,addr in enumerate(struct.unpack_from('<35I',d,0x45a9e8)+(0,)*4):
 name={7:'ANCIENT TOME',8:'BONE TOME',14:'VILE TOME',16:'ALTAR',17:'LAZARUS STAND',18:'PORTAL',19:'BLACK MUSHROOM',21:'BOOK OF THE BLIND',22:'BOOK OF BLOOD',23:'BLOOD STONE PEDESTAL',24:'STEEL TOME',25:'ARMOR STAND',26:'WEAPON RACK',32:'BOOKSTAND',33:'ARMOR STAND',34:'WEAPON RACK',35:'SHRINE',36:'SHRINE',37:'GOAT SHRINE',38:'CAULDRON'}.get(i)
 if name:
  addr=0x8000000+cur
  data=name.encode()+b'\0'
  assert cur+len(data)<=b and not any(d[cur:cur+len(data)])
  d[cur:cur+len(data)]=data
  cur+=len(data)
 word(sym['labels']+i*4,addr)
for a,key in [(0x2c514,"loadgate"),(0x20374,'stage'),(0x35458,'gen'),(0x538ac,'paintgate'),(0x458234,'namegate'),(0x4a2e8,'usegate')]:
 off=sym[key]-a-8
 assert -33554432<=off<33554432 and off%4==0
 word(a,0xea000000|((off//4)&0xffffff))
word(0x353d0,0xe28dd074)
word(0x2d7ac,0xe3a01007)
word(0x4581d8,0xe3500026)
word(0x53d94,0xe59f007c)
assert struct.unpack_from('<I',d,0x53e18)[0]==0x2029a98
pathlib.Path('game.gba').write_bytes(d)

from pathlib import Path
import hashlib,struct,sys
b=bytearray(Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(b).hexdigest()=='ab2e1d0b767dfaf56f44acdc7b8500e75cb72431a876c955e2a233a174e534f0'
sym={p[2]:int(p[0],16) for p in map(str.split,open('sym')) if len(p)==3}
for name,a,end in [('sync',0x45c000,0x45c690),('start',0x1a2dd7c,0x1a2de40),('queue',0x1a2d2ac,0x1a2d400),('hit',0x1a2cf4c,0x1a2d000),('escape',0x1a2c350,0x1a2c400)]:
 data=Path(name+'.bin').read_bytes()
 assert a+len(data)<=end and (name=='sync' or not any(b[a:a+len(data)]))
 b[a:a+len(data)]=data
for a,key,old in [(0x1aab7c4,'submit',0x845c091),(0x1aac790,'restart',0x845c001),(0x23b468,'restart',0x845c001),(0x1aac7b0,'recvMob',0x845c435),(0x1aac7e0,'sendMob',0x845c10d)]:
 assert struct.unpack_from('<I',b,a)[0]==old
 struct.pack_into('<I',b,a,sym[key]|1)
# Relay escaped 0xffff as 0x1fff with unchanged phase and payload bits.
struct.pack_into('<H',b,0x1a2c32e,0xe000|((0x1a2c350-0x1a2c332)//2))
# Town retains 0x3f0. Dungeon gets 0x3f3.
struct.pack_into('<HH',b,0x1aac5ec,0x3b01,0x0f9b)
# Fold two increments into one to fit bounds check in the relocated IWRAM routine.
def arm(a,*v):struct.pack_into('<'+'I'*len(v),b,a,*v)
arm(0x6718,0xe2811001,0x059f0368)
b[0x6744:0x6778]=b[0x6748:0x677c]
arm(0x6744,0xe59f1344)
arm(0x6778,0x03590d09,0x359f0310,0x30800089,0x31d010b0)
assert b.count(b'R112')==1
b=b.replace(b'R112',b'R113')
Path('game.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())

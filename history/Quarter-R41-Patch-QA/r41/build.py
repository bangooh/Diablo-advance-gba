from pathlib import Path
import hashlib,struct,sys
b=bytearray(Path(sys.argv[1]).read_bytes())
assert hashlib.sha256(b).hexdigest()=='5069ef51e08259a0dfbf46d5e55c8a2a8bba4506eac28ad6c6fd9ff4dae4b889'
# R34 direct NPC call. No yaw-based mirror or width adjustment.
npc=struct.unpack_from('<I',b,0x511b8)[0]
struct.pack_into('<I',b,0x511b8,0xeb007747)
# Reuse now unreachable R35 NPC wrapper entry. r8 points at WorldProp.
# ldrb ip,[r8,#4]; cmp ip,#4; bxeq lr; b cameraHideMark
def branch(a,t,link=False):
 assert abs(t-a)<0x2000000
 return (0xeb000000 if link else 0xea000000)|(((t-a-8)//4)&0xffffff)
old=npc
a=0x511c0+4*(old&0xffffff)
assert 0x6fd278<=a<0x71b494
assert struct.unpack_from('<I',b,0x5c07c)[0]==branch(0x5c07c,0x58c50,True)
struct.pack_into('<4I',b,a,0xe5d8c004,0xe35c0004,0x012fff1e,branch(a+12,0x58c50))
struct.pack_into('<I',b,0x5c07c,branch(0x5c07c,a,True))
print(hex(a))
Path('r41/Quarter-R41-NPC-Lamp.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())

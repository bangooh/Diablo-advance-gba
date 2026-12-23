from pathlib import Path
import hashlib,struct
def read(f,h):
 b=Path(f).read_bytes()
 assert hashlib.sha256(b).hexdigest()==h
 return b
b=bytearray(read('QR49RED6.gba','206b2ee6a5676a8a28a2ac9b0c88cc486a8885646101443882d5d6dad5f263ec'))
orig=read('Quarter-R41-NPC-Lamp.gba','0e5b17464cb769efa785c2d59a34984235f43ce6bf2bf7ddc74d002ef14680d1')
# R42 monster frame table, lengths, compressed pixels. No change to sound or saves.
for a,e in [(0xb89e4,0xfbc64+17192*2),(0x71ba78,0x148a730)]:
 b[a:e]=orig[a:e]
# Quarantine legacy turntable 192..223 only. Zero width fails draw guard at 080606f0.
for i in range(192,224):
 a=0x1f6148+i*16
 assert struct.unpack_from('<II4h',b,a)==(27944,3902,34,45,20,38)
 b[a:a+16]=bytes(16)
# Keep R49 title text length and identifier for the save chip.
assert b[0x45ef00:0x45ef0a]==b'V0.8.1 R49'
b[0x45ef08:0x45ef0a]=b'50'
Path('QR50HQ.gba').write_bytes(b)
print(hashlib.sha256(b).hexdigest())

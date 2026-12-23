from pathlib import Path as P
import hashlib,subprocess as sp,struct
b=bytearray(P('QR71Font.gba').read_bytes())
assert hashlib.sha256(b).hexdigest()=='10cd8c0cf2201b38e353de1773f3761519a3e56ce9116223dd0933d4d4864524'
sym={a[2]:int(a[0],16)-0x8000000 for l in sp.check_output(['arm-none-eabi-nm','code.elf']).splitlines() if len(a:=l.decode().split())==3}
for name,off in [('fan',0x6764c),('map',0x67120),('alloc',0x3bbe8),('random',0x41fe8),('named',0x3ef14),('bag',0x3a7e4),('gate',0x2b558),('world',0x30230),('coins',0x458714),('nav',0x1aac978)]:
 sp.run(['arm-none-eabi-objcopy','-O','binary','-j','.'+name,'code.elf',name+'.bin'],check=True)
 v=P(name+'.bin').read_bytes()
 if name=='nav':assert not any(b[off:off+len(v)])
 b[off:off+len(v)]=v
def put(a,v):struct.pack_into('<I',b,a,v)
for a,n in [(0x26f4c,'close_gate'),(0x24a88,'gold_gate'),(0x51238,'wounded')]:
 put(a,0xea000000|(((sym[n]-a-8)//4)&0xffffff))
# Bypass the first-floor tutorial props. Keep other object generation.
put(0x3022c,0xea000000|((0x304cc-0x30234)//4))
for a in [0x5e990,0x5e9d0]:put(a,0xe1a00000)
b[0x45ef08:0x45ef0a]=b'74'
for a,n in [(0x353d0,'shrines'),(0x528bc,'aim'),(0x3a964,'dropped'),(0x426a4,'rolled'),(0x3f2c0,'created'),(0x65d18,'book'),(0x65cd8,'class_info'),(0x643a8,'pinned'),(0x233b8,'hud_gate')]:
 put(a,(0xeb000000 if n in ('class_info','pinned','hud_gate') else 0xea000000)|(((sym[n]-a-8)//4)&0xffffff))
# Q6 MP. Use the low mana notice and debit only on acceptance.
for a,v in {
0x2430c:0xe59f0000,0x24310:0xea000000,0x24314:0x2039f80,0x24318:0xe5901000,0x2431c:0xe3510d05,0x24320:0x2a000005,0x24328:0xe3a01001,
0x24344:0xe2411d05,0x24348:0xe5801000,
0x27b58:0x2039f80,0x27aa8:0xe3540d06,0x27aac:0x3a000021,0x27ab0:0xea000006,
0x27b18:0xe5950000,0x27b1c:0xe2400d06,0x27b20:0xe5850000,0x27b24:0xea000001,0x27b3c:0xe3a01001}.items():put(a,v)
# MP cost in Q6, rounded to nearest 1/64 MP. Carry set when affordable.
for a in (0x2430c,0x27aa8):put(a,0xeb000000|(((sym["charge_check"]-a-8)//4)&0xffffff))
put(0x24310,0xea000002) # preserve flags to bcs
put(0x24344,0xe041100c) # sub r1,r1,ip
put(0x27ab0,0xe1a0600c) # save cost across targeting
put(0x27ab4,0xea000005)
put(0x27b1c,0xe0400006)
put(0x40a44,0xe3a01000) # no recovery after final arrow
def branch(a,to,op=0xea000000):
 put(a,op|(((to-a-8)//4)&0xffffff))
# map_entry needs the player pointers loaded by the prologue
branch(0x63be4,sym['map_entry'])
put(0x63ce0,0xe3a00001)
branch(0x63d54,sym['first_node'])
branch(0x63d5c,sym['next_node'])
put(0x24fe0,0xe3a00002)
# Only A button acquisition. Leave the B spell selector unchanged.
put(0x2488c,0xe3a00001)
branch(0x27f00,sym['fan'])
for a,op in [(0x249d0,0x0b000000),(0x24a04,0xeb000000),(0x2481c,0x0b000000)]:branch(a,sym['bow_a'],op)
P('QR74.gba').write_bytes(b)

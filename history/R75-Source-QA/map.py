hook(0x63d54,'map_run')
o=sym['map_blob']
b[o:o+256]=b[0x67140:0x67240]
b[o+256:o+764]=b[0x63db8:0x63fb4]
for offset in range(0,764,4):
 if 192<=offset<256:continue
 a=o+offset;v=struct.unpack_from('<I',b,a)[0]
 if v&0xffff0000 in (0xe59d0000,0xe58d0000): put(a,v+768)
 if v&0x0e000000==0x0a000000:
  target=offset+8+((v&0xffffff)-(0x1000000 if v&0x800000 else 0))*4
  if target==256+0x63d5c-0x63db8:put(a,(v&0xff000000)|(((16-offset-8)//4)&0xffffff))
  else:assert 0<=target<764
put(o+0xbc,0xea00000f)
put(o+0xec,0x8000000+sym['map_return'])

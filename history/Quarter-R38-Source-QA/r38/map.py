exec(open('visual/cap.py').read().split("save('town')")[0])
a=BusRead32(0x300712c)
v=bytes(BusRead8(a+i) for i in range(6400));Path('r38/cells').write_bytes(v)
r=Path(rom).read_bytes()
for x,y,w,h in [(60,13,10,11),(49,22,17,9),(10,54,16,18)]:
 for j in range(y,y+h):
  print(j,''.join(('X' if r[0x9fcf6+k] else '#') if v[k]==0 else '.' if not r[0x9fcf6+k] else '+' for k in range(j*80+x,j*80+x+w)))
for i in range(179):
 f=struct.unpack_from('<9h',r,0x131a46+i*18)
 if r[0x131992+i] in [7,4] or (r[0x131992+i]==10 and abs(f[1]-4480)<540 and f[2]<15500):print(r[0x131992+i],f[0],f[1:5])

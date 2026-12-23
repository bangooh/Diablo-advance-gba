import struct,glob
b=open(glob.glob('r43/*.gba')[0],'rb').read()
pal=[tuple(((p>>s)&31)*8+((p>>s)&31)//4 for s in (0,5,10)) for p in struct.unpack_from('<256H',b,0x8f0d0)]
shades=[0x8f2d0+256*j for j in range(16)]+[0x6fda9c]+[0x6fdc9c+256*j for j in range(8)]
def blue(c):r,g,v=c;return v>r+9 and v>g+8
def safe(i):return all(not blue(pal[b[a+i]]) for a in shades)
if __name__=='__main__':
 print([(i,v) for i,v in enumerate(pal[:168]) if safe(i) and max(v)-min(v)<=17 and v[0]>=v[-1]])
 for t in (14,15,16,17,26,27,28,29,30,31,32,33,54):
  print(t,[(i,v) for i,v in enumerate(b[0x104ab4+256*t:0x104ab4+256*t+256]) if not safe(v)][:20])
 print([t for t in range(253) if struct.unpack_from('<H',b,746628+38*t)[0] in (4648,6392,6952,struct.unpack_from('<H',b,746628+38*54)[0])])

import struct
for n in range(1,13):
 b=open('map%d'%n,'rb').read()
 print(n,b[0x29a98],b[0x375c0],end=' ')
 for i in range(b[0x375c0]):
  x,z,k,f=struct.unpack_from('<HHBB',b,0x375ca+i*8)
  if k in [7,8,14,32]:
   x>>=8;z>>=8
   p=0x20455+z*80+x
   print((k,x,z, ''.join(str(b[p+d]) for d in [-81,-80,-79,-1,0,1,79,80,81])),end=' ')
 print()

import struct
a=open('u73','rb').read();b=open('u74','rb').read()
x,y,n=struct.unpack_from('<iiI',a,0x3d540);orig={}
for e in struct.unpack_from('<%dH'%n,a,0x3d54c):
 v=y+((e>>6)&127);u=x+2*(e&63)+((x+v)&1);orig[((v+u)//2,(v-u)//2)]=1+((e>>12)&14)
new={(i,j):b[0x3d918+j*96+i]>>4 for j in range(81) for i in range(81) if b[0x3d918+j*96+i]>15}
print("vertices",len(orig),"cached",len(new),"missing or changed",len(orig.items()-new.items()))
assert not orig.items()-new.items()

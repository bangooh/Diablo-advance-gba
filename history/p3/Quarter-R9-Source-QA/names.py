import struct
d=open('base.gba','rb').read()
def name(a):
 p=struct.unpack_from('<I',d,a)[0]-0x8000000
 return d[p:p+36].split(b'\0')[0].decode()
items=[name(0x7c678+i*20) for i in range(106)]
legacy=[name(0x1201d8+i*8) for i in range(8)]
if __name__=='__main__':print(legacy,list(enumerate(items[:35])))

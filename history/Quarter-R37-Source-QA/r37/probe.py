import struct,ctypes,zlib
from pathlib import Path
root=Path('../diablo-quarter-gba-campaign-completion')
rom=Path('r35/r35.gba').read_bytes()
lib=ctypes.CDLL(str(root/'build/armor-codec.so'))
enc=lib.campaign_lz11;out=ctypes.create_string_buffer(65536)
def encode(data):
 n=enc(data,len(data),out)
 return bytes(out.raw[:n])
def unpack(i):
 a,b,w,h,x,y=struct.unpack_from('<IHBBhh',rom,0x1244fc+i*12)
 s=rom[0x1aaccb4+a:0x1aaccb4+a+16000]
 if b:
  d=ctypes.create_string_buffer(w*h)
  if True:
   assert not lib.campaignFastDecode(d,w*h,s,b&32767)
   return d.raw
  return None
 data=bytearray([255])*w*h
 for j in range(h):
  u,v=s[2*j:2*j+2];p=struct.unpack_from('<H',s,h*2+j*2)[0]
  data[j*w+u:j*w+v]=s[p:p+v-u]
 return bytes(data)
if __name__=='__main__':
 print('WLS',struct.unpack_from('<I',rom,0x1244fc+272*12),sum(len(encode(unpack(i))) for i in range(272)))
 for i in range(272,4080,64):
  a,b=struct.unpack_from('<IH',rom,0x1244fc+i*12);s=unpack(i)
  if s:print(i,b&32767,len(zlib.compress(s,9)))

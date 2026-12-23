import glob,struct,re
b=open(glob.glob('*P3-R2.gba')[0],'rb').read()
def msg(p):
 p-=0x8000000
 return b[p:p+65].split(b'\0')[0].decode('ascii','ignore') if 0x73000<p<0x95000 else ''
def u(i):return struct.unpack_from('<I',b,i)[0]
if __name__=='__main__':
 for m in re.finditer(struct.pack('<I',0x807573a),b):
  p=m.start();print(hex(p),[(j,msg(u(p+j))) for j in range(-64,72,4) if msg(u(p+j))])

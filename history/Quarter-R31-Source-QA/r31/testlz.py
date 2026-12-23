from scan import *
lz=ct.CDLL('./lz.so').encode
lz.argtypes=[ct.c_char_p,ct.c_int,ct.c_void_p]
def pack11(p):
 out=ct.create_string_buffer(2*p.size+8)
 size=lz(p.tobytes(),p.size,out)
 return b'\x11'+p.size.to_bytes(3,'little')+out.raw[:size]
if __name__=='__main__':
 for t,i,a,l,r,p in blocks(d):
  if d[a]!=17:continue
  m=strict(p)
  if not m.any():continue
  q=p.copy();q[m]=255
  x=pack11(q);print(i,(l&32767)-len(x))

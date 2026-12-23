from play import *
def copy(n):
 b=ew(n)
 return ' '+' '.join(f'b{0x2000000+k:x}={b[k]:x}' for k in [*range(0x297a0,0x297b0),*range(0x26604,0x26628)])+' '
def kill(k,x,y):
 return isolate(k)+tp(x-1,y)+weak(k)+' 2 90:1 30 120:1 60 160:1 80 '

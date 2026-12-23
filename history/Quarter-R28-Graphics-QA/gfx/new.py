from views import *
def work(i):
 x,y=struct.unpack_from('<II',(root/f's{i}').read_bytes(),0x19000+0x7134)
 for p,cmd in [('fixed','down '),('near',tp(x,y+2))]:
  b=capture(p+str(i),i,'clear 30 clear '+cmd,'r28.gba')
  assert b[0x20455:0x21d55]==f(i)[0x20455:0x21d55]
pool(work,range(1,16))

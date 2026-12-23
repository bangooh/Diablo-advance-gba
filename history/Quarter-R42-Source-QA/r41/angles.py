exec(open('r41/lamp.py').read().split('b=snap()')[0])
b=snap()
for i,j in enumerate(lamps):
 x,z=j%80*256+128,j//80*256+128
 print('kind',i,BusRead8(a+j))
 for ang,(dx,dz) in enumerate([(0,100),(71,71),(100,0),(71,-71),(0,-100),(-71,-71),(-100,0),(-71,71)]):
  for step in [-1,3]:
   LoadState(b);place(x-dx*step,z-dz*step);wr(0x28a4c,ang*32);wr(0x28a50,ang*32);press(35);save('a%d_%d_%d'%(i,ang,step))
   print(i,ang,step,(BusRead8(0x203b02c+(j>>3))>>(j&7))&1,BusRead8(0x203b1c4+i))

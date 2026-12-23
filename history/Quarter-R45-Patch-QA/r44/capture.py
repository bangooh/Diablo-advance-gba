exec(open('visual/cap.py').read().split("save('town')")[0])
place(4480,14976);press(18);press(12,1);press(200)
assert rd(0x25fac)==0
for i in range(80):wr(0x28a6c+40*i,0)
wr(0x375c0,0);wr(0x3a0c0,0)
wr(0x28a4c,0);wr(0x28a50,0)
place(11904,7808);press(40)
b=snap()
for t in [14,26,30,54]:
 LoadState(b);x,z=rd(0x25f98),rd(0x25f94)
 for i,(dx,dz) in enumerate([(-395,270),(-190,380),(100,350),(380,230)]):
  a=0x28a54+i*40
  for k in (0,8,16):wr(a+k,x+dx);wr(a+k+4,z+dz)
  wr(a+24,20000*65537);wr(a+28,t);wr(a+32,128);wr(a+36,0)
 for j in range(5):
  press(12);save('sk%d-%d'%(t,j))

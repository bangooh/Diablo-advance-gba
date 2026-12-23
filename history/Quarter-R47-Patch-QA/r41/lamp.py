exec(open('visual/cap.py').read().split("save('town')")[0])
place(4480,14976);press(18);press(12,1);press(180)
for i in range(80):wr(0x28a6c+40*i,0)
a=BusRead32(0x300712c);p=BusRead32(0x3007130)
lamps=[i for i in range(6400) if BusRead16(p+i*2)==270]
print(hex(a),hex(p),rd(0x375c0),lamps)
for i in range(rd(0x375c0)):
 k=0x20375ca+i*8
 x,z=BusRead16(k),BusRead16(k+2)
 if x//256+80*(z//256) in lamps:print('lamp',i,x,z,BusRead8(k+4))
b=snap()
for i in [0,1,2,3]:
 j=lamps[i];x,z=j%80*256+128,j//80*256+128
 for step in [420,220,-150,-210,-285]:
  LoadState(b);place(x,z-step);wr(0x28a4c,0);wr(0x28a50,0);press(35);save('lamp%d_%d'%(i,step))

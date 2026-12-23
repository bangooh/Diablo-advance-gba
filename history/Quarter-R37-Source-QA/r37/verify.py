exec(open('visual/cap.py').read().split("save('town')")[0])
place(17*256+128,58*256+128);press(12);press(12,1);press(180)
assert rd(0x25fac)==0
for i in range(80):wr(0x28a6c+i*40,0)
a=BusRead32(0x300712c)
for z in range(10,69):
 for x in range(10,69):
  if all(BusRead8(a+80*(z+v)+x+u)==1 for v in range(-3,5) for u in range(-4,5)):break
 else:continue
 break
place(x*256+128,z*256+128)
wr(0x375c0,0);clear();press(45);b=snap()
for cl in range(3):
 for tier in range(3):
  LoadState(b);wr(0x28a2c,cl);BusWrite8(0x2025f7c,tier)
  for j,k in enumerate([0,64,16,32,128,1,0,1,0,256]):
   press(32,k);save('dung%d%d-%d'%(cl,tier,j))
   assert rd(0x25fac)==0 and rd(0x3777c)==0,(cl,tier,j,hex(rd(0x3980c)))
  print(cl,tier,rd(0x25fac),rd(0x3777c),rd(0x37778))

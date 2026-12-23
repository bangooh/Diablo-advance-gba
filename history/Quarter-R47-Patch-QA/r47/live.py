exec(open('r45/sound.py').read().split('a=0x28a54;')[0])
import csv
a=0x28a54;x,z=rd(0x25f98),rd(0x25f94)
for k in (0,8,16):wr(a+k,x);wr(a+k+4,z+165)
wr(a+32,128);wr(a+36,0)
state=snap()
for t in [14,6,26,84,54,92,96,55]:
 for hp in [20000,1]:
  LoadState(state);read();wr(a+24,hp*65537);wr(a+28,t)
  clips=[];data=bytearray();last=0
  for i in range(320):
   wr(0x28a48,70);press(1,int(i%23<12));data.extend(read())
   for ptr in [0x3ff28,0x3ff34]:
    if rd(ptr+8) and rd(ptr)>=512 and rd(ptr)!=last:
     clips.append((i,rd(ptr),BusRead16(0x2028a6c)));last=rd(ptr)
  print(t,hp,clips,BusRead16(0x2028a6c),max(map(abs,memoryview(data).cast('h'))))
  with wave.open(str(out/('live%d-%d.wav'%(t,hp))),'wb') as w:
   w.setparams((1,2,32768,0,'NONE',''));w.writeframes(data)

exec(open('r45/sound.py').read().split('t=int(sys.argv')[0])
import csv
romdata=Path(rom).read_bytes()
for k in (0,8,16):wr(a+k,x);wr(a+k+4,z+180)
wr(a+24,20000*65537);wr(a+28,14);wr(a+32,128);wr(a+36,0)
for i in range(50):
 press(1);read()
 if BusRead8(0x2028a71)==2:break
state=snap()
with open('r45/roster.csv','w') as f:
 w=csv.writer(f);w.writerow(['type','group','trigger','peak'])
 for t in range(6,249):
  LoadState(state);read();BusWrite8(0x2028a70,t)
  ai=romdata[746614+38*t]
  if ai>21:ai=9
  if ai==16:BusWrite8(0x2028a78,1) # awake gargoyle
  peak=0;tr=-1
  for j in range(24):
   press(1);data=read()
   if tr<0 and rd(0x3ff30) and rd(0x3ff28)==ai*3:tr=j
   peak=max(peak,max(map(abs,memoryview(data).cast('h')),default=0))
   if j==6:save('actor%d'%t)
  w.writerow([t,ai,tr,peak])

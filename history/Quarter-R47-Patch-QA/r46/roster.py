exec(open('r45/sound.py').read().split('t=int(sys.argv')[0])
import csv
romdata=Path(rom).read_bytes()
for k in (0,8,16):wr(a+k,x);wr(a+k+4,z+180)
wr(a+24,20000*65537);wr(a+28,14);wr(a+32,128);wr(a+36,0)
for i in range(50):
 press(1);read()
 if BusRead8(0x2028a71)==2:break
state=snap()
with open('r46/roster.csv','w') as f:
 w=csv.writer(f);w.writerow(['type','ai','expected','attack_frame','clip','peak'])
 clips=list(csv.DictReader(open('r46/clips.csv')))
 fail=[]
 for t in range(6,249):
  LoadState(state);read();BusWrite8(0x2028a70,t)
  ai=romdata[746614+38*t]
  if ai==16:BusWrite8(0x2028a78,1)
  target=1 if ai==18 else romdata[746621+38*t]-1
  peak=0;tr=-1;clip=-1
  for j in range(85):
   press(1);data=read()
   if tr<0 and rd(0x3ff30) and rd(0x3ff28)>=256:
    tr=BusRead8(0x2028a72);clip=rd(0x3ff28)-256
   if tr>=0:
    peak=max(peak,max(map(abs,memoryview(data).cast('h')),default=0))
    if peak>150:break
  row=[t,ai,target,tr,clip,peak];w.writerow(row)
  if tr!=target or clip not in [int(x['clip']) for x in clips[t*2:t*2+2]] or peak==0:fail.append(row)
 print('failures',len(fail),fail[:15])

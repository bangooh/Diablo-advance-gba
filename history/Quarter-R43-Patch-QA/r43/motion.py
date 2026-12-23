from fresh import *
import json,math
folder=sys.argv[2]
for s,n in [(0,0),(0,1),(123457,5),(789013,11),(123457,13)]:
 ref=json.load(open(f'bench41/{s}/{n:02}-walk.json'))
 x,z=ref['start'];dx=ref['data'][80][1]-x;dz=ref['data'][80][2]-z
 yaw=(64 if dx>0 else 192) if abs(dx)>abs(dz) else (0 if dz>0 else 128)
 LoadState(ct.create_string_buffer(Path(f'{folder}/s{s}-{n}.bin').read_bytes()))
 place(x,z);wr(0x28a4c,yaw);wr(0x28a50,yaw)
 for i in range(80):wr(0x28a54+40*i+24,0)
 press(25)
 def terrain():return rd(0x3afa0),rd(0x3afa4)
 last=terrain();steps=[];k=rd(0x25fb4)
 for i in range(360):
  wr(0x28a48,70);press(1,64 if i<180 else 128)
  cur=terrain()
  if last!=cur:steps.append(math.dist(cur,last));last=cur
 print(n,rd(0x25fb4)-k,len(steps),round(max(steps,default=0)/256,3))

exec(open('visual/cap.py').read().split("save('town')")[0])
for i,(u,v) in enumerate([(54,24),(47,25),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3),(50,71)]):
 place(u*256+128-295,v*256+128);wr(0x28a4c,0);wr(0x28a50,64);press(32);save('npc'+str(i))
 for j in range(3):
  press(9,256);save('pan%d-%d'%(i,j))

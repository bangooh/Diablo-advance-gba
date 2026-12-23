exec(open('visual/cap.py').read().split("save('town')")[0])
b=snap()
for i,(u,v) in enumerate([(54,24),(47,25),(72,67),(35,21),(3,34),(47,8),(54,16),(63,3),(50,71)]):
 for j in range(8):
  LoadState(b);place(u*256+128-295,v*256+128);wr(0x28a4c,j*32);wr(0x28a50,64);press(32);save('n%d_%d'%(i,j))

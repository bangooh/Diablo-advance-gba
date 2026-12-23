exec(open('visual/check.py').read().split("for k in range(8):")[0])
for j,items in enumerate([[54,23,35,74],[19,21,6,18],[30,89,25,86],[96,100,101,102],[3,78,82,103]]):
 LoadState(b)
 for i,(k,dx) in enumerate(zip(items,[-408,-204,204,408])):
  wr(0x3a0fc+16*i,k)
  wr(0x39fb0+8*i,x+dx+(y<<16));wr(0x39fb4+8*i,1+((8+i)<<16))
 wr(0x3a0c0,4)
 press(100);save('gear'+str(j))
 print(j,[rd(0x39fb4+8*i)>>24 for i in range(4)])

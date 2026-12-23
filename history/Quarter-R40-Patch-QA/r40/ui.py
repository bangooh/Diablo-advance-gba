exec(open('visual/cap.py').read().split("save('town')")[0])
def key(k):
 press(10,k);press(18)
 print('key',k,rd(0x25f70),rd(0x25f74),rd(0x289e0))
b=snap()
for cl in range(3):
 LoadState(b);wr(0x28a2c,cl);key(8);key(4);save('picker'+str(cl))
 if cl==0:
  for i in range(33,89):
   p=BusRead16(0x5000000+2*i);print(i,''.join('%02x'%(((p>>s)&31)*255//31) for s in (0,5,10)))
LoadState(b)
for k in [8,64,128,1]:key(k)
save('options')

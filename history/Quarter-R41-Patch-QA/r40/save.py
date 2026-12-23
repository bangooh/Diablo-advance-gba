exec(open('visual/cap.py').read().split("save('town')")[0])
def key(k):press(12,k);press(20)
def belt():return [BusRead8(0x203a0b3+i) for i in range(10)]
def setbelt(l):
 for i,v in enumerate(l+[0]*(10-len(l))):BusWrite8(0x203a0b3+i,v)
b=snap()
for k in [8,64,128,1,128,128,128,128,16,128,16]:key(k)
save('settings');print('settings',hex(rd(0x3fb80)),rd(0x289e0))
for k in [128,1]:key(k)
save('menu');print('menu',rd(0x25f70),rd(0x289e0))
key(1);press(260);save('saved')
Reset();press(200);save('title');print('after reset',hex(rd(0x3fb80)))
for i,k in enumerate([8,1,1,1]):
 key(k);press(110);save('reload'+str(i));print(i,rd(0x25f70),rd(0x25fac),hex(rd(0x3fb80)))
assert rd(0x3fb80)==0x504f5434 and rd(0x25fac)==1
for k in [8,64,128,1]:key(k)
save('restored')
for _ in range(4):key(128)
for i in range(10):key(32)
assert rd(0x3fb80)&255==0x30
for i in range(10):key(16)
assert rd(0x3fb80)&255==0x38
print('limits OK')

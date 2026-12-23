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
LoadState(b)
place(4480,14976);press(18);press(12,1);press(180)
for i in range(80):wr(0x28a6c+40*i,0)
press(20);print('dungeon',rd(0x25fac),rd(0x28a48),rd(0x39f80),rd(0x39f98),hex(rd(0x3fb80)))
d=snap()
for label,h,m,l,s in [('hp',21,640,[78,1],35),('above',22,640,[1],35),('mana',70,1,[79,2],35),('both',1,1,[3,2,1],35),('hold',1,640,[3,2],35),('hold2',70,1,[80,1],35),('yellow',1,1,[80,3],35),('fullY',1,1,[80],35),('off',1,1,[1,2,3],0),('empty',1,1,[],35),('noMana',70,1,[2],35),('elixir',1,1,[81,82,83,84],35),('dead',0,1,[1,2,3],35)]:
 LoadState(d);wr(0x3fb80,0x504f5400+s);wr(0x3fb84,0);setbelt(l);wr(0x28a48,h);wr(0x39f80,m)
 if label=='noMana':BusWrite8(0x203776f,2)
 press(22);print(label,rd(0x28a48),rd(0x39f80),belt()[:4],rd(0x3fb84))
LoadState(d);setbelt([78,79,80]);wr(0x28a48,1);wr(0x39f80,1)
last=belt()
for i in range(100):
 press(1)
 if belt()!=last:print('consume',i,rd(0x39f98),belt());last=belt()

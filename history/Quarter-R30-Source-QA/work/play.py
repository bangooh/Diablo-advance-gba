from pad import *
begin('hero30','work/p.sav');seq(load);pic('start');core.snap()
for j,s in enumerate(['14:1 12 960:1','14:20 12 960:1','16:20 14:1 12 100:10 720:1','14:1 12 14:200 12 960:1','14:1 12 14:100 12 960:1','14:1 12 160:10 720:1','14:1 12 90:10 16:2 720:1','14:1 12 960:21','14:1 12 960:11']):
 core.restore();seq(s);pic(j); print(j,s,info(),rd(0x37700),[word(0x28a6c+i*40)for i in [33,44,50]])
core.stop()

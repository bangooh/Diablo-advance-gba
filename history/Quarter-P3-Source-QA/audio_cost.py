from bench import *
def scenes():
 for n,args in jobs():
  if n in ('mob8','mob10','mob12','mob16'):
   for label,setting in [('musicOff',' w3007114=0'),('allOff',' w3007114=0 w3007118=0')]:
    yield label+n,args.replace(' 600:1',setting+' 600:1')
many(scenes())
for k in (8,10,12,16):
 print(k,[measure(t+'mob'+str(k),600) for t in ('','musicOff','allOff')])

from views import *
import numpy as np,csv
def test(i):
 capture('absent'+str(i),i,'clear 30 clear down','mute.gba')
 def views(k):
  a=np.asarray(Image.open('gfx/'+k+str(i)+'.png')).reshape(2,160,4,240,3).transpose(0,2,1,3,4).reshape(8,160,240,3)
  return a[:,42:94,109:131].astype(int)
 z=views('absent')
 def dif(k):return (np.abs(views(k)-z).max(axis=-1)>25).sum(axis=(1,2))
 return [[i,j*45,int(v),int(w)] for j,(v,w)in enumerate(zip(dif('down'),dif('fixed')))]
with open('gfx/center.csv','w')as f:
 w=csv.writer(f);w.writerow(['level','yaw','R27','R28'])
 for rows in pool(test,range(1,16)):w.writerows(rows)

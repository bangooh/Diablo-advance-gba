import numpy as np
for i in (6,7):
 a=np.fromfile('out'+str(i),'<i2')
 print(len(a),[(j,int(np.max(abs(a[int(len(a)*j/930):int(len(a)*(j+10)/930)]))))for j in (100,140,150,180,420)])
 t=np.array([list(map(int,l.split()[1:]))for l in open('m'+str(i)) if l.startswith('M ')])
 print('cues',sum(np.diff(t[:,4])>0),'hp',sum(np.diff(t[:,5])<0),t[-1])

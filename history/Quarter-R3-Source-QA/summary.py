from run import *
import numpy as np,csv
def stat(p,i):
 a=np.array([list(map(int,l.split()))for l in p.open() if l[0].isdigit() or l[0]=='-'],dtype=np.int64)
 assert np.diff(a[:,2]).any() and len(a)==1801 and not a[:,5:7].any() and (a[:,7]==i-1).all() and a[:,8].min()>0 and not a[:,11].any() and (a[:,9:11]==5).all(),p
 v=np.diff(a[:,1])!=0
 return v.sum(),max(np.diff(np.r_[0,np.where(v)[0]+1,1800])),(np.diff(a[:,2])!=0).sum(),a[:,1]
def compare(i,s,m):
 prev=work/f"seed{s}/old{i}-{m}"
 x=stat(prev if prev.exists() else root/f'seed{s}/{i}-{m}{"fix" if m==2 else ""}',i)
 y=stat(work/f'seed{s}/{i}-{m}',i)
 return [*x[:3],*y[:3]]
if __name__=='__main__':
 for i in (7,12,8,4,16):
  for s in (17,0,7):print(i,s,*compare(i,s,2))

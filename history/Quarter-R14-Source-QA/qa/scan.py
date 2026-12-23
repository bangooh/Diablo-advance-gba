import numpy as np,struct
def get(i,s=0):return np.fromfile(f'/dev/shm/r310/cold/seed{s}/f{i}','u1')
def props(b):return [(x>>8,y>>8) for x,y,k,v,t in struct.iter_unpack('<hhBBH',b[0x375ca:0x375ca+8*int(b[0x375c0])])]
if __name__=='__main__':
 b=get(1);print(props(b))
 for p in [0x8000,0xc000,0x20000,0x21000,0x39000]:
  a=b[p:p+2048];print(hex(p),sorted([(np.mean(a[:-i]==a[i:]),i) for i in range(62,172)],reverse=True)[:4],np.unique(a,return_counts=True)[0][:10])

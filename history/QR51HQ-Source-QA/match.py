s=open('perf.py').read().replace('[6,22,30,54,92,14,26,40]','[26,92]').split("  args+=['12'")[0]
exec(s+"""
  args+=['12','24','20']+['1']*22
  sp.run(args,stdout=sp.DEVNULL,stderr=sp.DEVNULL,check=True)
  for k in range(0,23):
   D(f'cmp/{r}-{typ}-{k}.rgb').write_bytes(D(f'shots/{k+29:02}.rgb').read_bytes())
""")
import numpy as np
for typ in [26,92]:
 def read(r,k):return np.fromfile(f'cmp/{r}-{typ}-{k}.rgb','<u4').reshape(160,240)
 a=read('QR50HQ',10)
 print(typ, 'R51 differences at offsets -10..+12',[(k-10,int((read('QR51HQ',k)!=a).sum())) for k in range(23)])

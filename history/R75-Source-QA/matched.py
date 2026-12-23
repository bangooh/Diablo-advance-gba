from pathlib import Path as P
import subprocess
for key in [0,16,32,64,128]:
 for frames in [60,120,200,300,400]:
  subprocess.run(['./lock','QR74.gba','-warm',f'{frames}:{key:x}','pc8020bbc','+scene'],stdout=-3,stderr=-3,check=True)
  def get(r):
   subprocess.run(['./lock',f'QR{r}.gba','-scene','pc80233bc'],stdout=-3,stderr=-3,check=True)
   a=P('ew').read_bytes()
   off=int.from_bytes(a[0x25f6c:0x25f70],"little")-0x2000000;assert 0<=off<0x40000
   return [a[0x25f94:0x25f9c],a[16:0xd210],a[0x2ba3c:0x3233c],a[0x3c3d4:0x3d3d4],a[off:off+26880]]
  print(key,frames,*[sum(i!=j for i,j in zip(a,b)) for a,b in zip(get(74),get(75))],flush=True)

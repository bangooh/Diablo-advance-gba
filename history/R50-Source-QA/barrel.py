from pathlib import Path
import subprocess,re
for rom in ['QR49RED6','QR50HQ']:
 subprocess.run(['bash','-c',Path('scene').read_text().replace('QR49RED6',rom)],check=True)
 for typ in [3,6]:
  args=['./meas',rom+'.gba','-prop',f'b20375ce={typ}']
  for z in [0x2d80,0x2c80,0x2b80,0x2a80]:
   args.append(f'w20375cc={z:x}')
   for angle in range(0,256,32):args+=[f'w2028a4c={angle:x}','b20376f4=1','14']
  s=subprocess.run(args,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True).stderr.decode()
  addrs=sorted(set(int(a,16)for a in re.findall('frame (\\w+) pc',s) if int(a,16)>=0x81f6d48))
  print(rom,typ,'32 poses',list(map(hex,addrs)))
  assert not any(0x81f6d48<=a<0x81f6f48 for a in addrs)
  if typ==3:assert 0x8206e38 in addrs and min(addrs)>=0x8206d98

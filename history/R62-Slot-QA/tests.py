from pathlib import Path
import subprocess,sys
for scene in ('town52','prop'):
 for slots,expected in [([28,0,1,2],[1,2,3,0]),([28,255,0,255],[2,0,2,0]),([28,255,255,255],[0]*4),([255]*4,[0]*4)]:
  args=['./sim',sys.argv[1],'-'+scene,'30','b2028a40=0','w2039f80=0']+[f'b2028a3{i+12:x}={v:x}' for i,v in enumerate(slots)]
  for i in range(4):args+=['42:4','18',f'@p{i}']
  subprocess.run(args,check=True,capture_output=True)
  for i,s in enumerate(expected):
   e=Path('p'+str(i)).read_bytes()
   assert e[0x28a40]==s and not e[0x25f74] and not e[0x25f70] and not e[0x28a2c]
   assert list(e[0x28a3c:0x28a40])==slots
   if slots[s]!=255:assert e[0x28a44]==slots[s]
  print('PASS',scene,slots,expected)

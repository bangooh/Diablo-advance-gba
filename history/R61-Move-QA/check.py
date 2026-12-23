import subprocess, math
def test(rom,scene,key):
 cmd=['./move',rom,'-'+scene]+(['b20375c0=0'] if scene=='prop' else [])+['30','96:%x'%key,'12']
 p=subprocess.run(cmd,check=True,capture_output=True)
 lines=[list(map(int,s.split()[1:])) for s in p.stderr.decode().splitlines() if s.startswith('M ')]
 w=[s for s in lines if s[0]==key]
 a,z=w[0],w[-1]
 return math.dist(z[5:7],a[5:7])/65536
for scene in ['town52','prop']:
 for key in [64,80,128,16,32,96,144,160]:
  x,y=[test(r,scene,key) for r in ['QR60Auto.gba','QR61Move.gba']]
  print(scene,key,round(x,4),round(y,4),round(y*100/x,2) if x else '-',flush=True)

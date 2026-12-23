import subprocess as sp,math
def measure(tag,key,cmd,frames=240):
 s=sp.run(['./move','QR53Info.gba',*cmd.split(),f'{frames}:{key:x}', '12'],capture_output=True,check=True)
 open(tag,'wb').write(s.stderr)
 l=[list(map(int,x.split()[1:])) for x in s.stderr.decode().splitlines() if x.startswith('M ')]
 from stat53 import report
 report(tag,l,key)
for env,state in [('town','-town52'),('empty','-prop b20375c0=0')]:
 for key in [64,80,128,16,32,96,144,160]:
  measure(env+str(key),key,state+' 30')

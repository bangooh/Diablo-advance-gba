import subprocess,os,pathlib,shutil,re
from pathlib import Path
for test,rom,state,yaw,key in [('before','QR67World','start','0','40'),('after','QR67B','new','0','40'),('left','QR67B','new','fd','40'),('right','QR67B','new','3','40'),('side','QR67B','new','40','20')]:
 shutil.copyfile('g.sav','a.sav')
 args=['./sim',rom+'.gba','-'+state,'w2025f98=1180','w2025f94=3480','w2032340=8000','w2032342=11','w2032344=8000','w2032346=34','w2028a4c='+yaw,'20']+['20:'+key]*18+['18','12:1','430']
 r=subprocess.run(args,env=dict(os.environ,SAVE='a.sav'),stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,check=True)
 log=r.stderr.decode()
 Path(test+'.log').write_text(log)
 shutil.copyfile('shots/29.rgb',test+'.rgb')
 print(test, *[s for s in log.splitlines() if s.startswith(('29 ','31 '))],flush=True)

import subprocess as sp,os,pathlib,sys
P=pathlib.Path
for title,wait in [(160,40),(90,8)]:
 for save in ['empty','saved']:
  for rom in ['QR63Move','QR64Title']:
   env=dict(os.environ)
   if save=='saved':
    P('test.sav').write_bytes(P('demo.sav').read_bytes())
    env['SAVE']='test.sav'
   r=sp.run(['./time',rom+'.gba',str(title),'12:8',str(wait),'14:1','90'],env=env,stdout=sp.DEVNULL,stderr=sp.PIPE,check=True)
   tag=f'{rom}-{title}-{save}'
   P(tag+'.log').write_bytes(r.stderr)
   t=[s.split() for s in r.stderr.decode().splitlines() if s.startswith('T ')]
   a=title+12+wait
   frame=next(int(x[1]) for x in t[a:] if x[4]==t[-1][4])
   page=next(int(x[1]) for x in t[a:] if x[6]=='1')
   key=next(int(x.split()[1]) for x in r.stderr.decode().splitlines() if x.startswith('KEY ') and x.endswith('8020a24') and int(x.split()[1])>page)
   print(tag,'page',page-a,'input',key-a,'screen',frame-a,'hash',t[-1][4], 'valid',t[-1][7],flush=True)
   assert t[-1][7]==str(int(save=='saved'))

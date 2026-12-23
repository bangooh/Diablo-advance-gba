exec(open('run.py').read().split('for env')[0])
for t in [40,6,22,30]:
 args=['-prop','b20375c0=0','b20376f4=1','30']
 def add(a,v):
  args.extend([f'w{a:x}={v&65535:x}',f'w{a+2:x}={v>>16:x}'])
 for k,(dx,dy) in enumerate([(180,-160),(0,-220),(300,-50),(-280,-100),(-160,-190)]):
  a=0x2028a54+k*40
  for u in (0,8,16):add(a+u,0x980+dx);add(a+4+u,0x2e80+dy)
  add(a+24,0x40004000);add(a+28,t);add(a+32,128);add(a+36,0)
 measure('crowd'+str(t),64,' '.join(args))

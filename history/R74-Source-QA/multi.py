from pathlib import Path
s=Path('targets.py').read_text().split('if __name__')[0]
s=s.replace('args+=[\'@pre\'','''for i,(u,v) in enumerate([(0,205),(-215,0)],1):
  for a,b in [(0,x+u),(4,z+v),(16,x+u),(20,z+v),(24,0x4fff),(26,0x4fff),(28,6),(30,0xff),(34,0),(36,0),(38,0)]:args.append('w%x=%x'%(0x2028a54+i*40+a,b))
 args+=['@pre\'''' ).split(" if rom==")[0]
exec(s)
for h in ['en72','rogue','sorc']:
 test('QR74',h,0,315)
 assert read('press')[3 if h=='rogue' else 2]==2
print('PASS')

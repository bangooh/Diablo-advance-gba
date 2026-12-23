from bench import *
def run_tests():
 for tag,r in [('P3',Path('base.gba').resolve()),('R2',rom)]:
  yield tag+'guard','-../../p1/map/s16 w2028a48=7000'+pos(55,60)+' 1800:1',r
 for n,args in jobs():
  if n in ['mob12','mob16']:yield n+'stress',args.replace('600:1','36000:1'),rom
if __name__=='__main__':
 os.environ['HOLDHP']='1'
 many(run_tests())
 for n,args,r in run_tests():
  lines=Path(n+'/log').read_text().splitlines()
  s=[int(l.split()[1],16) for l in lines if l.startswith('SP ')]
  print(n,measure(n,int(args.split()[-1].split(':')[0])),[hex(min([q for q in s if q>>24==k]or[0]))for k in (2,3)],max(int(l.split()[8]) for l in lines if l.startswith('S ')))

from quest import *
def state(n):return 'tests/'+n+'/s'
def ew(n):return Path('tests/'+n+'/ew').read_bytes()
def isolate(k):return ' '+' '.join(f'w{0x2028a54+40*j+24:x}=0 w{0x2028a54+40*j+26:x}=0' for j in range(80) if j!=k)+' w2028a48=7000 '
def weak(k):return f' w{0x2028a54+40*k+24:x}=1 w{0x2028a54+40*k+26:x}=1 '
def act(x,y):return tp(x,y)+a
def test(job):
 n,i,c=job
 b=run(n,i,c+' +s')
 print(n,b[0x29a98]+1,''.join('%x'%v for v in b[0x26604:0x26624]),b[0x297a4:0x297d4:16].hex(),[r for r in enemies(b) if 96<=r[3]<=108][:2])
def play(jobs):
 pool(test,jobs);scene([x[0]for x in jobs])
if __name__=='__main__':
 jobs=[('final',16,reset+'b2026609=2 b2026623=7 b2026613=3 '+isolate(48)+''.join(act(x-1,y)+' @l%d '%n for n,x,y,k,t in props(f(16)))+' boss 20 boss 240:1 360'),('laz',state('enter'),isolate(36)+''.join(act(x,y)+' @l%d '%j for j,(x,y) in enumerate([(10,29),(11,13),(29,30),(27,13),(19,20),(19,30)]))),('lake',2,reset+act(65,38)+'ready 60'),('oss',state('bone'),act(30,69)+'ready 60'),('staff2',state('staff'),a),('wounded',state('town'),act(17,55)),('sign',4,reset+'clear b202660b=2 b202661b=1 '+act(38,31)+a),('val',state('blood'),act(63,48)),('tome',13,reset+'clear '+act(13,53))]
 for n,i,m in [('butcher',2,108),('warlord',13,104),('knight',14,103),('goat',4,97),('mage',8,98),('snot',4,99)]:
  k,x,y,_=next(t for t in enemies(f(i))if t[3]==m)
  jobs.append((n,i,reset+isolate(k)+(' b202660a=2 'if m==108 else '')+tp(x-1,y)+weak(k)+' 10 180:1 60'))
 play(jobs)

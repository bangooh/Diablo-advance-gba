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

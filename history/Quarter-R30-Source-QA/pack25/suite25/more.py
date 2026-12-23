from cases import *
def drops(m):
 return [(j,m[0x3a07c+16*j],x>>8,y>>8) for i in range(1,32) if (p:=0x39fb0+i*8) and (j:=m[p+6]) and m[p+7]==12 for x,y in [struct.unpack_from('<HH',m,p)]]
def town(i):return load(0)+' w2026624=ffff '+q(7,0)+q(0,0)+q(12,0)+q(13,0)+q(15,0)
def check():
 for i,t,n,it in [(0,1,0,87),(10,1,0,89),(7,2,1,96),(13,2,6,0),(1,1,3,103),(1,3,3,101),(1,5,6,102),(1,6,3,104),(15,1,7,100),(12,2,1,0)]:
  yield 'hand%d_%d'%(i,t),town(n)+q(i,3 if i in (12,13) else 2,t)+(item(it)if it else '')+npc(n)
 yield 'kill11b',load(13)+q(11,2,2)+kill(78,104)
 yield 'elixir',load(14)+q(4,2,1)+item(95)+pos(49,14)+a
 yield 'blind',load(7)+' clear'+pos(55,57)+a
 yield 'valor',load(5)+' clear'+pos(63,56)+a+item(91)+item(91,2)+item(91,3)+pos(63,48)+a*4
 yield 'zhar',load(8)+q(3,2,2)+pos(16,11)+a
 yield 'gharb',load(4)+q(2,2,6)+pos(73,11)+a
 yield 'snot',load(4)+q(7,2,1)+pos(35,40)+a
 yield 'water',town(6)+q(13,1,0)+npc(6)
 yield 'king',town(1)+q(12,1,0)+npc(1)
if __name__=='__main__':batch(check())

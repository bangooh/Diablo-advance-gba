from play import *
base=load(5)+' clear'+take(63,56)+take(63,49)+take(63,48)
def seq():
 yield 'order1',base+take(57,42)+take(63,48)+take(69,42)+take(63,48)
 yield 'order2',base+take(69,42)+take(63,48)+take(57,42)+take(63,48)
 yield 'chamber',load(6)+' clear'+take(8,8)+' 400'
 yield 'sign2',load(4)+' clear'+q(7,2,2)+' b2026626=1'+pos(38,31)+a*2
 yield 'spell',load(9)+' clear'+q(1,2,2)+take(10,11)+a
 yield 'braindrop',load(9)+q(1,2,4)+kill(5,11)
 yield 'altar2',load(15)+' clear'+q(15,2,2)+take(57,13)+' 300'
 yield 'war',load(13)+' clear'+q(11,1)+pos(14,53)+a*2
 yield 'anvil2',town(0)+' b202660e=1'+npc(0)
 yield 'newrock',town(0)+q(0,1)+npc(0)
if __name__=='__main__':batch(seq())

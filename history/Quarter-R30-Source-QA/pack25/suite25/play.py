from more import *
def take(x,y):return pos(x,y)+a
def play():
 yield 'stones',load(5)+' clear'+take(63,56)+take(57,42)+take(69,42)+take(63,49)+pos(63,48)+a*3
 yield 'optic',load(7)+' clear'+take(55,57)+take(57,31)
 yield 'ogden',town(1)+q(7,2,2)+' b2026626=1'+item(96)+npc(1)
 yield 'sign',load(4)+' clear'+q(7,2,2)+take(38,31)
 yield 'anvil',load(10)+' clear'+take(37,35)
 yield 'rock',load(5)+' clear'+take(14,71)
 yield 'book',load(9)+' clear'+take(10,19)+take(10,11)
 yield 'altar',load(15)+' clear'+q(15,2,2)+take(57,13)
 yield 'blood',load(13)+' clear'+q(11,1)+take(14,53)
 yield 'supply',load(2)+' clear'+q(13,2,1)+take(38,42)
 yield 'gold',load(15)+' clear'+q(4,2,1)+' 100'
 yield 'staff',load(15)+' clear'+q(15,1)+take(52,65)
if __name__=='__main__':batch(play())

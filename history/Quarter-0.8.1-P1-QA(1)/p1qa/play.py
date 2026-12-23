from more import *
def take(x,y):return pos(x,y)+a
def play():
 yield 'stones',load(5)+' clear'+take(57,44)+take(51,30)+take(63,30)+take(57,37)+pos(57,36)+a*3
 yield 'optic',load(7)+' clear'+take(53,16)+take(33,57)
 yield 'ogden',town(1)+q(7,2,2)+' b2026626=1'+item(96)+npc(1)
 yield 'sign',load(4)+' clear'+q(7,2,2)+take(42,7)
 yield 'anvil',load(10)+' clear'+take(47,31)
 yield 'rock',load(5)+' clear'+take(25,43)
 yield 'book',load(9)+' clear'+take(10,19)+take(11,19)
 yield 'altar',load(15)+' clear'+q(15,2,2)+take(23,23)
 yield 'blood',load(13)+' clear'+q(11,1)+take(50,31)
 yield 'supply',load(2)+' clear'+q(13,2,1)+take(32,32)
 yield 'gold',load(15)+' clear'+q(4,2,1)+' 100'
 yield 'staff',load(15)+' clear'+q(15,1)+take(52,65)
if __name__=='__main__':batch(play())

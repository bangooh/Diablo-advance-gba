from special import *
def probe():
 yield 'guardian',load(6)+' clear'+take(8,8)+' 360'+' b203ab14=12 down 20'+a+' 300 clear'+take(7,21)
 yield 'final',load(15)+' clear'+q(15,2,2)+take(57,13)+' 350 clear'+take(10,29)+take(29,30)+take(17,30)+take(19,20)+' 120'+kill(36,100)
 yield 'anvilstart',town(0)+q(0,3,2)+q(10,1)+npc(0)
 yield 'warstart',load(13)+' clear w20375c4=0'+q(11,1)+take(14,53)+' w20291ec=0 b20296a0=68 w202969c=64'+pos(19,25)+' 90'
 yield 'ogdenstart',town(1)+q(7,1)+npc(1)
 yield 'gharb1',load(4)+q(2,1)+pos(73,11)+a
 yield 'spells',load(8)+q(3,1)+pos(16,11)+a+take(20,26)+take(19,27)
 yield 'wound',start+q(6,1)+pos(16,55)+a
 yield 'gfull',town(0)+q(0,2,1)+item(87)+npc(0)+back*2+pos(52,24)+pos(54,24)+a
if __name__=='__main__':batch(probe())

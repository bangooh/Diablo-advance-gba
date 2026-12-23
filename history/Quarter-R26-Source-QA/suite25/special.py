from last import *
def special():
 yield 'bone',load(6)+' clear'+take(8,8)+' b203ab14=12 down 20'+a+' 300'
 yield 'lair',load(3)+q(12,2,1)+' b203ab14=13 clear down 20'+a+' 420'+kill(79,50)
 yield 'cleanwater',load(2)+q(13,2,1)+' b203ab14=11 clear down 20'+a+' 420'+kill(5,10)
 yield 'unholy',load(15)+' clear'+q(15,2,2)+take(57,13)+' 300'+take(10,29)+take(29,30)+take(17,30)+kill(36,100)
 yield 'read',load(13)+' w20375c4=0 '+q(11,1)+take(14,53)+pos(19,25)+' 100'+kill(78,104)
 yield 'scroll2',load(4)+q(7,2,1)+pos(35,40)+a+' clear w20375c4=0'+take(38,31)+a
 yield 'mushroom',load(9)+' clear'+q(1,2,2)+take(10,11)+a*2
 yield 'buyanvil',town(0)+q(10,1)+npc(0)
 yield 'mage',load(8)+q(3,1)+pos(16,11)+a+take(19,27)+kill(78,98)
if __name__=='__main__':
 batch(special())
 for f,_ in special():
  m=Path(f+'/ew').read_bytes();print(f,m[0x29a98],drops(m),info(m)[2][:5],m[0x2662e])

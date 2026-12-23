from play import *
def copy(n):
 b=ew(n)
 return ' '+' '.join(f'b{0x2000000+k:x}={b[k]:x}' for k in [*range(0x297a0,0x297b0),*range(0x26604,0x26628)])+' '
def kill(k,x,y):
 return isolate(k)+tp(x-1,y)+weak(k)+' 2 90:1 30 120:1 60 160:1 80 '
if __name__=='__main__':
 jobs=[('cain',state('town'),copy('staff2')+act(55,16)),('adria',state('town'),copy('mush')+act(73,67)),('water',state('lake'),kill(4,23,15)),('lazkill',state('laz'),kill(36,18,27)),('stone',state('val'),a*4),('flag',state('snot'),'clear '+act(38,31)+a),('steel2',state('tome'),a*2),('g2',state('goat'),act(40,40)+act(73,11)+a*3),('z2',state('mage'),act(15,11)+act(16,11)+a*3)]
 for m in range(4):
  x,y=[(55,63),(34,45),(18,63),(24,20)][m]
  jobs.append(('d%d'%m,state('final'),tp(x,y)+(' boss 60:1 25 '*6)+' 380'))
  jobs.append(('b%d'%m,2,reset+' b202660a=2 '+isolate(60)+tp(*[(29,73),(31,73),(30,72),(30,74)][m])+weak(60)+' 2 180:1 80 180:1 100'))
 play(jobs)

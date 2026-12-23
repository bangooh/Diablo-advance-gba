from rewards import *
if __name__=='__main__':
 jobs=[('ark',state('valor'),act(63,35)),('ring',state('pepin'),' 12:2 60 '+act(48,8)),('spells',state('spell'),' 12:80 20 '*12),('gh5',state('ghar'),act(40,40)+act(73,11)+a*4),('war2',state('war'),act(14,53)+act(19,25)+a*4),('sign2',state('town'),item(96)+deliver(7,3,96)+act(48,25))]
 for n,x,y,q,v in [('rock',55,24,0,87),('anvil',55,24,10,89),('mushroom',73,67,1,101),('brain',48,8,1,102),('pot',73,67,1,104)]:
  for t in ([1]if q!=1 else range(1,9)):
   jobs.append((n+str(t),state('town'),item(v)+deliver(q,t,v)+' b2026611=0 '+act(x,y)))
 play(jobs)
